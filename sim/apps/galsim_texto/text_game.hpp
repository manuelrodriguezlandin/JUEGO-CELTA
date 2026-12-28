#pragma once

// Text prototype of "Un año en Castrolandín", stages 1 to 4 (ADR 0027, 0028,
// 0031, 0033: saving and loading from the game) and the construction of ADR
// 0043 (obras, obra N, the build orders, where each house sleeps).
//
// A thin front-end over the public API of the core: it builds the founding of
// Castrolandín (create_founding, with the daily agenda on), advances days on
// request, tells what happens in plain Spanish (date and season, population,
// today's agenda, events) and sends the player's orders through the order
// queue (ADR 0022): the proposals of the seasonal assembly (proponer, after a
// read-only probe with sondear) and, for tests, raw orders. It stops on the eve
// of each assembly (seguir). It never sets up systems by hand nor changes the world
// other than by World::step_days and World::submit_order, so a game is repeated
// exactly by the same seed and its order script (play_order_script).
//
// Commands are lines of text (Spanish, ASCII; see TextGame::help), read from the
// keyboard or from a script, so that the tests and the CI do not need a
// keyboard. Output is in Spanish because the director reads it.

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/card_data.hpp"
#include "galsim/death_causes.hpp"
#include "galsim/larder.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"

namespace galsim {
struct Conflict;
}

namespace galsim::text {

// P1298: the kinds of news lines that join when 3 or more come in a report (blocks 3 and 4).
namespace news_group {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kBirth = 1;
inline constexpr std::uint8_t kDeathAway = 2;
inline constexpr std::uint8_t kUnion = 3;
inline constexpr std::uint8_t kMove = 4;
inline constexpr std::uint8_t kWorkOpened = 5;
inline constexpr std::uint8_t kHousingOld = 6;
inline constexpr std::uint8_t kHousingShelter = 7;
inline constexpr std::uint8_t kHousingKin = 8;
inline constexpr std::uint8_t kHousingOwn = 9;
inline constexpr std::uint8_t kCold = 10;
inline constexpr std::uint8_t kExhausted = 11;
inline constexpr std::uint8_t kRation = 12;
inline constexpr std::uint8_t kAcornFull = 13;
inline constexpr std::uint8_t kFoodHelp = 14;
inline constexpr std::uint8_t kSeedEaten = 15;
inline constexpr std::uint8_t kPlainFeast = 16;
inline constexpr std::uint8_t kTheftAway = 17;
inline constexpr std::uint8_t kSownLess = 18;
inline constexpr std::uint8_t kLoan = 19;
inline constexpr std::uint8_t kWoundCured = 20;  // P1622: «ya está bien de la herida», with the health lines
inline constexpr std::uint8_t kHutOpened = 21;   // P1616: «va a levantar su cabaña»
// P1643: block 2. The concord that gets worse (only the last of a report) and four lines joined
// in 3 or more houses, or the same house once with «(dos veces)» (calidad-0082, Iria).
inline constexpr std::uint8_t kConcord = 22;
inline constexpr std::uint8_t kScarceShort = 23;  // «está en escasez y no le llega la comida hasta …»
inline constexpr std::uint8_t kSeedShort = 24;    // «no le llega la simiente de … para la siembra»
inline constexpr std::uint8_t kGrainRefused = 25;  // «buscó quien le diera grano…» (variant 1 nobody had, 2 nobody wanted)
inline constexpr std::uint8_t kKinRefused = 26;   // «pidió grano a sus parientes y nadie le dio»
inline constexpr std::uint8_t kWedding = 27;      // P1798: a wedding of ours, the first of block 3 and never joined
}  // namespace news_group

// P1297, P1298: what the report knows of a news line while it writes it.
struct NewsInfo {
    NewsInfo() = default;
    explicit NewsInfo(std::uint8_t b, std::uint8_t g = 0, PersonId w = kNobody, bool h = false) : block(b), group(g), who(w), house(h) {}
    std::uint8_t block = 3;  // 1 grave, 2 to decide, 3 what changes, 4 the usual
    std::uint8_t group = news_group::kNone;
    PersonId who = kNobody;  // a person, or a house (its household id) if `house`
    bool house = false;
    std::vector<PersonId> people;  // the colds of a house: each ill person (else just `who`)
    std::uint32_t fevers = 0;      // the colds: with fever
    // P1643: what a joined line of block 2 needs: the harvest or the crops said, and the variant
    // (the crops' mask, or how the search for grain ended).
    std::string words{};
    std::uint32_t variant = 0;
    std::vector<PersonId> fevered;  // the colds: who has fever (the joined line names them apart; Iria §2.16)
    // The Crónica (decision 0102), set from the event that wrote the line (news_origin): its kind
    // (event_kinds.hpp, for the icon), whether it came of an order of yours, whether it is about the
    // neighbours or other castros, and the zone site it is about (+1; 0 none).
    std::uint32_t kind = 0;
    bool yours = false;
    bool outside = false;
    std::uint8_t site = 0;
};

// The measures of the guide §4.2 (economia.md §17.13, debts_text.cpp): «un poco», «medio cesto»,
// «un cesto», «cesto y medio», «dos cestos», «una carga», «carga y media», «dos cargas»… (no kilos
// in the mouth of the people).
std::string measure_words(std::int64_t kg);

struct GameOptions {
    std::uint64_t seed = 42;
    std::int32_t start_year = from_bce(300);
    // The agenda is on by default; the text game also plays the command of El
    // común (prestige and ranks, ADR 0062) and, from stage 3b, the conflicts
    // inside the castro (ADR 0063 §12.5, P722; the neighbours stay off, P684).
    FoundingOptions founding = [] {
        FoundingOptions f;
        f.prestige = true;
        f.conflicts = true;
        f.mountain = true;  // the mountain that comes back (ADR 0075)
        f.larder = true;    // the larder in sight (ADR 0076), read-only
        f.trade = true;     // the barter inside the castro (E3 of the economy, §17)
        f.outside = true;   // what the castro gives out (E4a, ADR 0092): only with the neighbours on
        f.arrivals = true;  // the people from outside (ADR 0091): only with the neighbours on
        f.neighbour_weddings = true;  // the weddings with the neighbours of records (ADR 0094): only with them on
        return f;
    }();
    std::string data_dir;
    // Where the order script is (re)written after every order; empty = nowhere.
    std::string record_path;
    // Test view (--pruebas): exact probes, with every house's reasons and the
    // numbers of the vote (P98, P99).
    bool details = false;
    // The card view of galsim_texto (ADR 0099): a new game of El común opens with the queue of
    // cards and «Lo que toca», the day's report folded behind «parte». Off in the library (the
    // tests of before and Unreal, which reads the cards through the C interface); galsim_texto
    // turns it on (--sin-tarjetas, off).
    bool cards = false;
};

// The kinds of decision card (interfaz-decidir.md §4.2), their sources, the icons of their
// chips (P1808, a closed list) and why an option cannot be. Fixed codes, only add.
namespace card_type {
inline constexpr std::uint8_t kChoose = 0;
inline constexpr std::uint8_t kMap = 1;       // many options with a place (the huts)
inline constexpr std::uint8_t kSequence = 2;  // one of several in a row (the assembly)
inline constexpr std::uint8_t kKnow = 3;      // nothing to decide
}  // namespace card_type
namespace card_source {
inline constexpr std::uint8_t kSites = 1;      // the huts to place (P1480)
inline constexpr std::uint8_t kSiteHouse = 2;  // the hut of one house (subject: the house)
inline constexpr std::uint8_t kGoal = 3;       // the goal of the year (P1349)
inline constexpr std::uint8_t kProposal = 4;   // a proposal for tomorrow's assembly (subject: its kind)
inline constexpr std::uint8_t kAssembly = 5;   // tomorrow's assembly, that opens its proposals (subject: how many)
inline constexpr std::uint8_t kSiteMove = 6;   // T1.3: the chosen site displaces a begun hut (subject: the house)
inline constexpr std::uint8_t kStep = 7;       // P1816: the second step of a proposal (subject: its kind)
inline constexpr std::uint8_t kNotPassed = 8;  // T2.20: a proposal of yours that did not pass (subject: its order)
inline constexpr std::uint8_t kFood = 9;       // T3.1: a house the food does not reach the harvest (subject: the house)
inline constexpr std::uint8_t kSeed = 10;      // T3.2: a house without the seed of a crop (subject: the house | crop << 21)
inline constexpr std::uint8_t kLifeLend = 11;  // T3.3, Una vida: they ask your house for food (subject: who asks)
// ADR 0099, third part: the theft of tonight (T4) and the errands (T5).
inline constexpr std::uint8_t kTheft = 12;      // T4.1: do you go after them? (subject: the house robbed)
inline constexpr std::uint8_t kTheftMet = 13;   // T4.2: if you catch them and they stand (subject: the house robbed)
inline constexpr std::uint8_t kTheftDrop = 14;  // T4.3: if they drop the cattle, folded inside T4.2 (P1815)
inline constexpr std::uint8_t kErrandNo = 15;   // T5.2: the «no» to an errand (subject: the person)
inline constexpr std::uint8_t kFieldNo = 16;    // T5.3: the «no» to a field (subject: the zone)
inline constexpr std::uint8_t kErrandAsk = 17;  // T5.1: whom to ask an errand (subject: errand | place << 4 | days << 10)
inline constexpr std::uint8_t kErrandList = 18; // T5.1, «Otra persona»: the list (the same subject | page << 16)
// ADR 0104: the disputes inside (dominar-el-castro.md §3.2; subject: the conflict id).
inline constexpr std::uint8_t kPlea = 19;        // Mediar · Zanjar · Dejarlo
inline constexpr std::uint8_t kPleaSide = 20;    // Mediar's step: «¿Das la razón a alguna?»
inline constexpr std::uint8_t kPleaSettle = 21;  // Zanjar's step: the arrangement
}  // namespace card_source
namespace card_icon {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kFood = 1;
inline constexpr std::uint8_t kSeed = 2;
inline constexpr std::uint8_t kPeople = 3;
inline constexpr std::uint8_t kChild = 4;
inline constexpr std::uint8_t kHut = 5;
inline constexpr std::uint8_t kHerd = 6;
inline constexpr std::uint8_t kWood = 7;
inline constexpr std::uint8_t kTrust = 8;
inline constexpr std::uint8_t kPrestige = 9;
inline constexpr std::uint8_t kDays = 10;
inline constexpr std::uint8_t kDanger = 11;
inline constexpr std::uint8_t kTrack = 12;
inline constexpr std::uint8_t kSite = 13;      // a solar for a hut
inline constexpr std::uint8_t kAssembly = 14;
inline constexpr std::uint8_t kZone = 15;      // a zone or a field (ic_zona)
}  // namespace card_icon
namespace card_reason {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kProposalsFull = 1;  // the assembly takes no more proposals of yours
inline constexpr std::uint8_t kNoRank = 2;         // imposing needs «Mandas»
inline constexpr std::uint8_t kNoPrestige = 3;     // not enough prestige (to impose, to open the reserve)
inline constexpr std::uint8_t kNobodySpare = 4;    // no kin house has anything above what it needs
inline constexpr std::uint8_t kNoReserve = 5;      // the other houses have nothing set aside
inline constexpr std::uint8_t kNotNow = 6;         // the proposal cannot be taken to this assembly (114, 115)
inline constexpr std::uint8_t kNobodyElse = 7;     // nobody else can go, or wants the field
inline constexpr std::uint8_t kNotCommanded = 8;   // that «no» is not commanded (P651)
inline constexpr std::uint8_t kFar = 9;            // they are from far: one does not talk
inline constexpr std::uint8_t kSureNo = 10;        // a «no» already known (zones_->foreseen_no)
inline constexpr std::uint8_t kTooFew = 11;        // there are not two who can go
}  // namespace card_reason

class TextGame {
public:
    // A counter-offer of `good` in the people's words, never the same words as what she said
    // (`said_qty`; 0: nothing said): «algo menos de un cesto de cebada» (Iria, 26-12; E3c table).
    static std::string counter_amount(std::uint8_t good, std::int64_t qty, std::int64_t said_qty);
    // The command's bar shows the rank's threshold below within this distance (P703).
    static constexpr std::int32_t kNearThreshold = 10;
    // Builds the founding; nullptr (and the reason in `error`) on failure.
    static std::unique_ptr<TextGame> create(const GameOptions& options, std::string& error);

    // Welcome text and the first report (the day of the arrival, or the day a
    // loaded game was saved).
    void intro(std::ostream& out);
    // The sentence of the departure as intro writes it, without the seed nor the tries of
    // --pruebas (demo-unreal.md §17.3, 4: the opening's title card); empty for a loaded game.
    std::string departure_line() const;
    // P1552: «marcad dónde va la leña» while El común has no wood zone (open or for tomorrow); empty with one.
    std::string wood_hint() const;

    // ---- the decision cards (decision 0098, interfaz-decidir.md §4, ADR 0099; cards_text.cpp).
    // A card is a view of the text, never another text: its long text («¿Por qué?») is the
    // text of today as the stop writes it, and each option carries the text's command that
    // does it (composed here, never by Unreal). Derived each time from the world and from
    // what was chosen today (not saved, not in any hash): presentation only.
    struct CardChip {
        std::uint8_t icon = 0;  // card_icon
        std::string text;
    };
    struct CardOption {
        std::string verb;
        std::string then;
        std::string command;   // the text's command it runs; empty: none (the default, or one that opens)
        bool is_default = false;  // «lo que harán»
        bool possible = true;
        bool opens = false;    // it opens other cards (the huts house by house)
        std::uint8_t reason = 0;  // card_reason when not possible
        std::string why_not;      // its words
        // What it opens, when not the card itself (a step of a proposal, T1.3): its key and what it carries.
        std::uint64_t opens_key = 0;
        std::uint32_t opens_arg = 0;
        // P1804: «Insistir», the small link inside the option (its command; empty: none) and the probe of
        // the option in chips (the card's chips are those of the option shown first; Unreal swaps them).
        std::string insist;
        std::vector<CardChip> chips;
    };
    struct Card {
        std::uint64_t key = 0;   // stable in the day: day << 32 | source << 24 | subject
        std::uint8_t source = 0; // card_source
        std::uint8_t type = 0;   // card_type
        bool stops = false;      // it stops the time (0078)
        std::uint32_t subject = 0;  // the house (household id) of a hut, the proposal's kind, 0
        std::string title;
        std::string situation;
        std::vector<CardChip> chips;      // ≤ 3
        std::vector<CardOption> options;  // 2–4
        std::string if_not;               // «si no decides», without its label
        std::string why;                  // the long text of today, as it is
        // P1815: a card folded inside the one before it (T4.3 inside T4.2): one line with its buttons, unfolded on
        // demand; it does not stop the time again. `parent`: the card it goes in (alone if that one left the queue).
        bool folded = false;
        std::uint64_t parent = 0;
        // P1814: the only card without «lo que harán» (T4.2: the one who leads decides when they see them).
        bool no_default = false;
    };
    // «Lo que toca» (P1810): ≤ 3 things the castro has pending, of what the core knows.
    struct TodoItem {
        std::uint8_t icon = 0;
        std::string text;
        std::uint64_t card = 0;  // the card its «Cómo» opens; 0 none
    };
    // The queue, in its order (P1803): what stops the time first; the first is the open one.
    std::vector<Card> cards() const;
    std::vector<TodoItem> todo() const;
    // Chooses option `option` (1-based) of card `key`: runs its command through execute (the
    // same path as typing it) or, for the default, gives no order. False, with its words in
    // `out` and nothing done, for a key that is no longer on the queue or an option that cannot.
    // With `insist`, the option's «Insistir» (P1804), if it has one.
    bool choose_card(std::uint64_t key, std::size_t option, std::ostream& out, bool insist = false);
    bool last_choice_ok() const noexcept { return last_choice_ok_; }
    // The visible words of a card (TJ1): title, situation, chips, verbs, consequences,
    // «Si no decides:» with its text and «¿Por qué?»; counted as tools/render/interfaz_kit/decidir.py.
    std::size_t card_words(const Card& card) const;
    static std::size_t count_words(std::string_view text);
    // The phrases of data/tarjetas.json (nullptr if the game has none).
    const CardData* card_data() const noexcept { return card_data_ ? &*card_data_ : nullptr; }
    // The zones on the ground (Unreal, galsim_game_zones; zones_text.cpp): the open ones and what tomorrow's orders
    // mark (id 0), the kinds that can still be marked on a site (bit k = kind k) and what is said of a site.
    struct ZoneMark {
        std::uint32_t id = 0;
        PersonId house = kNobody;  // a field: the household that has it (or that it is offered to)
        std::uint8_t kind = 0;
        std::uint8_t site = 0;
        std::uint8_t people = 0;
        bool stopped = false;      // over its line («parada: sobra»)
    };
    std::vector<ZoneMark> zone_marks() const;
    std::uint32_t zone_kinds_open(std::uint8_t site) const;
    // The errands of a site (any other number: of every place), errand | place << 8, and their words
    // (GALSIM_ERRAND_TEXT_...): the name, the words of the command and the sure «no» of a person.
    std::vector<std::uint32_t> errand_codes(std::uint32_t site) const;
    std::string errand_words(std::uint32_t what, std::uint32_t code, PersonId person) const;
    std::string zone_site_sheet(std::uint8_t site) const;
    std::string zone_house_words(PersonId house) const;  // «la casa de Vecius»: whom a field can be offered to
    // The mourning in words (Iria): «por Ambatus» or «por la criatura de Clutamo»; «hasta el 15 de
    // junio»; «tres días» or «un día, por la siega» of a kMourning event.
    std::string mourned_words(PersonId dead) const;
    std::string mourning_until_words(std::int64_t last) const;
    std::string mourning_days_words(const Event& e) const;
    // Una vida (mourning_text.cpp, §17.8): her house or first-degree family; how the dead is
    // named to her («tu pequeña», her own without the number); the dawn of a death of hers
    // (P1589) and of the rite (P1590); the night's lines; `casa`; the gathering at the door.
    bool own_kin(PersonId dead) const;
    std::string mourned_name(PersonId dead) const;
    bool death_told_at_dawn(const Event& e) const;
    std::string far_kin_death_line(const Event& e) const;
    std::vector<std::string> dawn_death_lines() const;
    // P1627: «dias» stops at the dawn of a death of her house or close kin (life_cuts,
    // slot 0, told at dawn): the words of the cut, or empty. Rebuilds the copy.
    std::string dawn_death_cut();
    std::string rite_dawn_line() const;
    std::vector<std::string> mourning_night_lines() const;
    std::string own_mourning_line() const;
    std::string wake_scene_line(bool night = false) const;
    std::string own_death_cut_words(PersonId dead) const;
    // Runs one command line. Returns false when the player ends the game.
    bool execute(std::string_view line, std::ostream& out);
    // Closing lines: final date, state hash, where the orders are and how to
    // repeat the game.
    void finish(std::ostream& out);
    // Plays `days` days of an order script, as galsim --ordenes does, and
    // writes the closing lines. False (and the reason in `error`) if the
    // world refuses an order.
    bool replay(const OrderScript& script, std::int64_t days, std::ostream& out, std::string& error);

    // Save file of the text game (ADR 0033): the core save (World::save) inside
    // a small envelope with what only the front-end knows (the options of the
    // founding, which castros are the player's, the day play started) and a
    // checksum. The orders given are not stored
    // twice: they are rebuilt from the world's order queue.
    std::vector<std::byte> save() const;
    // Restores a game from save(); nullptr and the reason (Spanish, for the
    // player) in `error` if the file is not a save, is of another version, is
    // damaged or does not fit the data in options.data_dir. Only data_dir,
    // record_path and details are taken from `options`; the rest comes from
    // the save.
    static std::unique_ptr<TextGame> load(const GameOptions& options, std::span<const std::byte> data,
                                          std::string& error);
    // load() of a file on disk (with "no existe"/"no se puede leer" errors).
    static std::unique_ptr<TextGame> load_file(const GameOptions& options, const std::string& path,
                                               std::string& error);
    // The file of "guardar <name>" and "cargar <name>" (P160): the name as
    // given, with ".partida" added if it has no extension; empty name =
    // "castrolandin.partida".
    static std::string save_path(std::string_view name);
    // FNV-1a 64 of the bytes: the checksum at the end of a save file.
    static std::uint64_t checksum(std::span<const std::byte> bytes) noexcept;

    static constexpr std::uint32_t kSaveMagic = 0x54585447U;  // "GTXT"
    // 2: the led person, the slot being lived and the decisions of the day (B1, P390).
    // 3: whether she is at the cut before leaving for a visit (P1166).
    // 4: the day «el castro viejo» was first named (P1316).
    // 5: the larder's memory after the world (despensa v2, D2).
    // 6: whether colocar is on (FoundingOptions::sites, P1487).
    // 7: the last day as the text read it (DU12a): the food's groups, the
    // construction's day and the zone of each person and slot, and where the last report started and the table it compared with.
    // 8: what was chosen on the cards today (ADR 0099: cards_done_, cards_open_), so that loading halfway through a day keeps it.
    static constexpr std::uint32_t kSaveVersion = 8;
    static constexpr std::uint32_t kOldestSaveVersion = 1;

    const World& world() const noexcept { return world_; }
    // Days since the start of play (0 = the day of the arrival).
    std::int64_t day() const noexcept { return world_.days_elapsed() - start_day_; }
    // Orders the world accepted, in submission order, as they go to the script.
    std::span<const ScriptedOrder> recorded() const noexcept { return recorded_; }

    // ---- the person mode (contract §11-§15, B1; ADR 0050)
    // The person the player leads (kNobody in the organizer) and the slot
    // being lived (0 morning, 1 afternoon, 2 evening, 3 the night).
    PersonId led() const noexcept { return led_; }
    std::size_t living_slot() const noexcept { return slot_; }
    // The decisions of the day being lived, not yet in the world's queue.
    std::span<const OrderRequest> decisions() const noexcept { return decisions_; }
    // Hash of every plan of the day lived in the copy for the slots before
    // `slots` (everyone's), and of the led person's levels at their start:
    // V4 checks that a decision never changes what was already lived.
    std::uint64_t lived_hash(std::size_t slots);
    // Time of the last view (the copy loaded and its day lived), seconds (V10).
    double last_view_seconds() const noexcept { return view_seconds_; }
    // What galsim_life_criteria --texto measures of the person's play (P589, P591).
    struct Stats {
        std::int64_t waits = 0;              // esperar and dormir by day
        std::int64_t chat_cuts_waiting = 0;  // CH11: the time cut by a chat while waiting or sleeping
        std::int64_t left_unshown = 0;       // PA1: a task left that was never shown as expected
        std::int64_t theft_stops = 0;        // W15: the time of El común stopped by a theft (ADR 0063 §16.2.4)
        std::int64_t case_stops = 0;         // P1441: ... by what is known of a theft
        std::int64_t fight_stops = 0;        // P1448 (CT-W1): ... by a revenge announced or one of ours hurt in a fight
        std::int64_t raid_stops = 0;         // P1532: ... by a party gone to their castro (with fight_stops in CT-W1)
        std::int64_t relays = 0;             // P1191: lives that ended (death or leaving) in Una vida
        std::int64_t relay_ends = 0;         // ... with nobody of her house nor her blood (VM2, shown)
        std::int64_t third_person = 0;       // TP1 (Iria, QA 4): a chat naming her, its speaker or her house as another's
    };
    const Stats& stats() const noexcept { return stats_; }
    std::uint8_t relay_circle() const noexcept { return relay_circle_; }  // P1191 (VM2): 0 children, 1 house, 2 blood, 3 nobody
    // The systems of the real world (tests).
    const NeedsSystem* needs() const noexcept { return needs_; }
    const FoodSystem* food() const noexcept { return food_; }
    const AgendaSystem* agenda() const noexcept { return agenda_; }
    // Tests only: the real world and its conflicts, to stage a conflict with
    // the hooks of ConflictSystem (ADR 0063 §18; the text never writes in them).
    World& world_for_test() noexcept { return world_; }
    ConflictSystem* conflicts_for_test() const noexcept { return conflicts_; }
    // Tests only: the needs of the real world, to give sequels (add_sequel_for_test).
    NeedsSystem* needs_for_test() noexcept { return const_cast<NeedsSystem*>(needs_); }
    // Tests only: the line of the parte for an event of the real world.
    std::string conflict_line_for_test(const Event& event) const { return conflict_event_line(event); }
    // Tests only: the gaps of a chat's phrase filled as the player reads them (QA 1 of M2, Q3),
    // and the life system of the copy (the day lived).
    std::string talk_fill_for_test(const LifeSystem::TalkLine& line, std::string text) const {
        return talk_fill(line, std::move(text));
    }
    const LifeSystem* life_for_test() const noexcept { return copy_systems_.life; }

    // ---- the C bridge of block 3 (c_game.cpp; ADR 0045, P1034): Unreal shows
    // what the text writes, never its own copy of a phrase or a rule.
    // The parts of a report, in the order it writes them.
    enum class ReportPart : std::uint8_t { kHeader, kPopulation, kBar, kToday, kAssembly, kNews, kEve, kTheft };
    static constexpr std::size_t kReportParts = 8;
    struct NewsLine {
        std::int64_t day = 0;  // the day it tells of (days elapsed)
        std::string text;      // as after «  - », with its date
        bool shown = true;     // false: cut by «… y N más»
        bool kept = false;     // never cut (the war and the deaths of the castro, P1098)
        // P1297: 1 the grave, 2 what asks you to decide, 3 what changes, 4 the usual (the order of the news).
        std::uint8_t block = 3;
        // Who it is about, to take the camera there: a person or a house (its household id); kNobody, none.
        // A line that joins several (P1298) carries the first of them.
        PersonId who = kNobody;
        bool house = false;
        std::uint32_t joined = 1;  // lines it joins (P1298; 1, a line of its own)
        std::vector<std::string> parts;  // the lines it joins, as they were (shown by «novedades»)
        std::uint32_t story = 0;         // P1451: the theft case it belongs to (0: none); its lines go together
        // QA 2 of the theft, point 10: inside a day, the order of the story (the theft,
        // the chase, the wounds, then what follows); 0 for all that is not of a theft.
        std::uint8_t step = 0;
        // P1620: a line of a conflict born of the case's claim (the revenge «por los golpes», by `root`):
        // it goes apart, with its own heading, when the entry passes kStoryLines.
        bool child = false;
        // P1622: the same voice told again (the rumour of the beast): one key per kind of step (0: none).
        std::uint64_t same = 0;
        bool lead = false;  // P1798: the first of its block (a wedding of ours)
        // The Crónica (decision 0102; c_game.h, galsim_news): what the interface needs beyond the text.
        std::uint8_t group = 0;          // news_group of its first line (news_important)
        std::uint32_t kind = 0;          // the event kind of its first line (0: none, the founders...)
        bool yours = false;              // one of its lines came of an order of yours
        bool outside = false;            // about the neighbours or other castros
        std::uint8_t site = 0;           // the zone site it is about, + 1 (0: none)
        std::int64_t first_day = 0;      // the days it tells of (a joined line or a story: all of them)
        std::int64_t last_day = 0;
        std::vector<PersonId> houses{};  // the castro's houses it touches (household ids), in order
        // A story (P1607): each step as the text writes it, without its date, and its day.
        std::vector<std::pair<std::int64_t, std::string>> steps{};
    };
    // The Crónica (decision 0102): «Lo importante», what stays on top until it is looked at: the grave
    // block, and a house of ours that rations or does not reach the harvest (the one definition).
    static bool news_important(const NewsLine& n) noexcept;
    // The theft case of a story (its number in «robos»); 0 none, or a fight between houses of ours.
    static std::uint32_t news_case(const NewsLine& n) noexcept;
    // The words of a news line without its date in front (as the text writes it, «14 de abril de 300 a. C.: »),
    // and its days, short («14 de abril», «26–29 de marzo», «30 de marzo – 2 de abril»; with the year if it is
    // not the year of the report).
    std::string news_words(const NewsLine& n) const;
    std::string news_when(std::int64_t first, std::int64_t last) const;
    // A story's title (what it is about, the heading of the text without its colon) and how it is (robos).
    std::string news_story_title(const NewsLine& n) const;
    std::string news_story_state(const NewsLine& n) const;
    struct ReportText {
        std::int64_t day = 0;       // days elapsed when it was written
        std::int64_t from_day = 0;  // the first day whose news it tells
        std::string text;           // all it wrote, as it went to the stream
        std::array<std::size_t, kReportParts> ends{};  // where each part ends in `text`
        std::vector<NewsLine> news;
    };
    // The last report written (by «dia», «seguir», «parte», «cargar»...), and how many so far.
    const ReportText& last_report() const noexcept { return last_report_; }
    std::uint64_t reports() const noexcept { return reports_; }
    // What would cut «seguir hasta aviso» on the day just lived: the cuts of El
    // común and a theft, with their words (one definition with
    // follow_until_warning; `mountain_only`: those of «seguir», follow_to).
    struct Warning {
        TimeCut cut;
        bool theft = false;
        std::string words;
        std::int32_t thefts = 0;  // W15 (P1476): the thefts the stop carries (a joint stop counts one per theft)
        std::uint32_t cause = 0;  // a stop of the text alone (kWarning...; 0: the cut's kind, or the theft)
    };
    static constexpr std::uint32_t kWarningTheftCase = 101;  // P1441: more is known of a theft (who: the case)
    static constexpr std::uint32_t kWarningFight = 102;      // P1448: a revenge announced, one of ours in bed or dead of a fight
    static constexpr std::uint32_t kWarningSite = 103;       // P1480: a house will raise its hut (who: the house)
    static constexpr std::uint32_t kWarningRaid = 104;       // P1532: a party went to their castro (who: the case)
    static constexpr std::uint32_t kWarningPlea = 105;       // ADR 0104: a grave dispute between houses opened or passed of moment (who: the conflict)
    std::vector<Warning> warnings(bool mountain_only) const;
    // ---- block 5, Una vida (c_game.cpp, bridge_text.cpp): the last view of a slot or
    // of the night, as show_slot and show_night wrote it, with the end of each part
    // marked as the report's (a part may be empty).
    enum class ViewPart : std::uint8_t { kHeader, kScene, kExpected, kDawn, kState, kPeople, kPrompt };
    static constexpr std::size_t kViewParts = 7;
    struct ViewText {
        std::int64_t day = 0;    // the day lived (days elapsed of the copy)
        std::size_t slot = 0;    // the slot shown, or agenda_code::kSlots: the night
        std::string text;        // all it wrote
        std::array<std::size_t, kViewParts> ends{};
        bool cut = false;        // the time stopped here: why, in `cut_words` («(Se corta el tiempo: …)»)
        TimeCut why;
        std::string cut_words;
        bool lead_stop = false;  // it shows the stop of a theft she leads (P1100)
    };
    const ViewText& last_view() const noexcept { return last_view_; }
    std::uint64_t views() const noexcept { return views_; }
    // What Unreal paints of the day lived (never a phrase of its own): the day and the
    // led person's slot in the copy, the cards of «¿Quién eres?» with their lines, who
    // came up and their line as the slot says it, and the chats with their answers.
    const World* life_copy() const noexcept { return copy_.get(); }
    const CastroSetup& life_systems() const noexcept { return copy_systems_; }
    std::vector<PersonId> life_cards() const { return who_cards(); }
    std::string card_text(std::size_t index) const;            // the two lines of a card, as «¿QUIÉN ERES?»
    std::string approach_line(const LifeSystem::Approach& a) const;  // as the slot writes it
    // P53: whom she looks at from her own eyes: «Camalus, tu tío»; without kin, the name alone.
    std::string looked_at(PersonId id) const;
    std::string talk_said(const LifeSystem::TalkLine& line) const;   // the words, without who nor quotes
    std::string talk_answer(const LifeSystem::TalkLine& line, std::size_t answer) const;  // as listed; empty: not open
    std::string food_answer(std::size_t answer) const;  // P972, as listed; empty: none
    // E2d (§16.6): the answers to a kin house's request of today (as listed; empty: none) and that
    // request (approach kLend) up to this slot.
    std::string lend_answer(std::size_t answer) const;
    // The trade of the week offered to her house (E3c, §17.7) and its two answers.
    const LifeSystem::Approach* trade_offered() const;
    std::string trade_offer_answer(std::size_t answer) const;
    const LifeSystem::Approach* lend_asked() const;
    bool lead_stop_now() const { return lead_stop_today(); }
    // The thefts of her house not known yet, by number, that the person lived decides on in Una vida (P1449).
    std::vector<std::uint32_t> thefts_to_decide() const;
    // «robos» for a panel: reading it does not use up what the text says only the first time (P1608).
    bool thefts_sheet(std::ostream& out) const;
    bool visit_leaving() const noexcept { return visit_leaving_; }
    // The sheets of the gestor: a person (her line of «gente», her agenda of
    // today and «oficios <n.º>») and a house (its line of «gente», its people
    // and «despensa <casa>»). False (nothing written) if there is none.
    bool person_sheet(PersonId id, std::ostream& out) const;
    bool house_sheet(PersonId house, std::ostream& out) const;
    bool larder_sheet(PersonId house, std::ostream& out) const;  // «despensa <casa>» by household id
    bool herd_sheet(PersonId house, std::ostream& out) const;    // «ganado» of one house, by household id
    // ---- Colocar (construccion.md §5.8, P1480-P1489; sites_text.cpp). The huts that an order
    // given today can still site (ConstructionSystem::in_site_window of tomorrow), in work order:
    // the card of the report, «sitios» and Unreal read this one list.
    struct SiteCardLine {
        PersonId house = kNobody;          // household id
        WorkId work = kNoWork;
        std::int32_t members = 0;
        std::int32_t children = 0;         // under work_age
        std::size_t prefers = solar_code::kNoSite;  // its first marked, without the choices sent today
        std::size_t next = solar_code::kNoSite;     // its first marked once another house chose that one
        PersonId taken_by = kNobody;       // the house that was given its favourite today
        std::size_t second = solar_code::kNoSite;   // P1613: its second marked one, with today's choices
        bool rebuild = false;              // P1617: its old hut is twisted (it has to raise it again)
        std::size_t chosen = solar_code::kNoSite;   // given today (order 404 for tomorrow)
        std::uint8_t chosen_state = solar_code::kFair;
        std::uint8_t chosen_reason = solar_code::kNoReason;
        PersonId displaces = kNobody;      // P1612: the house whose begun hut stands on its favourite
    };
    std::vector<SiteCardLine> site_card() const;
    // ADR 0099: a solar of the card as the long card names it in a sentence («el llano», «el
    // sitio 11», «donde estaba la vieja», C10) or, with `button`, its short name for a button
    // (data/tarjetas.json; Uxía, point 4: the button says the name, not the number).
    std::string card_site_name(const std::vector<SiteCardLine>& card, PersonId house, std::size_t site, bool button) const;
    // P1613: a solar that two or more houses of the card still without a choice want first
    // (with today's choices), most wanted first and two at most: the lines over the houses.
    struct SiteDispute {
        std::size_t site = solar_code::kNoSite;
        std::uint8_t reason = solar_code::kNoReason;  // its main reason for the first house that wants it
        std::int32_t houses = 0;
        bool all = false;  // every house of the card still without a choice
    };
    std::vector<SiteDispute> site_disputes(const std::vector<SiteCardLine>& card) const;
    // C10: the name of each solar of the card (solar, reason code; kNoReason: «el sitio N»).
    std::vector<std::pair<std::size_t, std::uint8_t>> card_site_names(const std::vector<SiteCardLine>& card) const;
    // P1615, P1616: «Su cabaña: sitio 3, malo · en cuesta; en el borde, de cara a la lluvia.» for a
    // house whose hut already has its solar (out of its window); empty if none or colocar is off.
    std::string hut_site_line(PersonId house) const;
    // P1615: «La casa de Clutosus gasta más leña: está en el borde, de cara a la lluvia.» for a house
    // that sleeps in a hut on a solar against the wind; empty if none.
    std::string wood_site_line(PersonId house) const;
    std::string wood_site_why(PersonId house) const;
    // C13: the same reason of several houses in one line («Las casas de X e Y gastan más leña: …»).
    struct WoodSiteLine {
        PersonId house = kNobody;  // the first house of the line
        std::string text;
    };
    std::vector<WoodSiteLine> wood_site_lines(const std::vector<PersonId>& houses) const;
    // P1616: the news line(s) of the day after a card: where each hut of `day - 1` went.
    std::vector<std::string> sited_lines(std::int64_t day) const;
    // P1615: «allanar el sitio (en cuesta)» / «acarrear la piedra (queda lejos)» for the task in
    // `pos` of a hut on a solar that adds it; empty otherwise.
    std::string site_task_words(const ConstructionSystem::Work& w, std::size_t pos) const;
    // P1612: the other house whose begun hut stands on `site` and would have to start again elsewhere
    // if `house` were given it (its hut not sent elsewhere today); kNobody if none.
    PersonId site_begun_by(PersonId house, std::size_t site) const;
    std::string site_begun_words(PersonId other) const;  // Iria's words for it (ADR 0043, P1612)
    std::string site_taken_words(const ConstructionSystem::SiteValue& v) const;  // QA 6 C6
    std::string site_order_line(OrderId number) const;  // QA 6 C4: the applied order 404 in the report
    bool site_card_founding() const;  // the huts of the card are those of the arrival (the card of the year 1)
    // A house's solars as the text says them: provisional (the other huts of the card do not take
    // their place) and with the choices sent today for other houses taken (`chosen_by`, the house).
    std::vector<ConstructionSystem::SiteValue> site_view(PersonId house, std::vector<PersonId>* chosen_by = nullptr) const;
    // The sheet of a solar for a house (the ficha on hover; Iria §5.8.2, 4). False if none.
    bool site_sheet(PersonId house, std::size_t site, std::ostream& out) const;
    // The words on a stake: the main reason («llano», «abrigo», «agua», «piedra», «lo que queda»)
    // and the state («bueno», «sirve», «malo»).
    static std::string site_reason_word(std::uint8_t reason);
    static std::string site_state_word(std::uint8_t state);
    // The world and its systems, for the read-only view of galsim_game_world.
    World& bridge_world() noexcept { return world_; }
    CastroSetup bridge_systems() const;
    SettlementId castro() const noexcept { return castro_; }
    bool life_mode() const noexcept { return vida(); }  // «Una vida» (ADR 0053)
    // DS1-DS3 of the criteria (calidad 0082): the food lines of the report,
    // the larder's bar, the table and the warnings of days [from, to], as written.
    std::string food_header_text() const;
    std::string larder_bar_text() const { return larder_bar(); }
    const LarderSystem* larder_view() const noexcept { return larder_; }  // despensa v2: the tests and the criteria
    std::string larder_table_text() const;
    std::vector<std::pair<std::int64_t, std::string>> larder_lines_text(std::int64_t from, std::int64_t to) const {
        return larder_lines(from, to);
    }
    // ---- Despensa v2, D5 (larder_text.cpp; despensa-v2.md §3-§5, ADR 0045
    // «Bloque 4»): what the screens of the larder show, as data. One definition:
    // the text prints these views (the cards, «despensa <categoría>», «grafica
    // comida», «grafica castro») and the C interface copies them, so Unreal
    // gets the text's figures and words, byte for byte. Empty without a larder
    // of today (or in Una vida).
    struct LarderCardView {
        std::uint8_t category = 0;   // larder_code::kCatFood...
        std::uint8_t state = 0;
        std::uint8_t unit = 0;       // kUnit...
        bool approx = false;         // «unos»
        bool counts = false;         // `houses` counts
        bool arrow = false;          // food: `per_day` is said
        bool stopped = false;        // works: a work stopped for want of material
        std::int64_t amount = 0;     // as said
        std::int64_t per_day = 0;    // food: kg a day as said, signed
        std::int64_t runs_out = -1;  // food: the day it runs out (-1: it reaches the harvest)
        std::array<std::int32_t, larder_code::kStates> houses{};
        std::string label;           // «Comida»
        std::string word;            // as printed: «SUFICIENTE», «—»
        std::string text;            // the rest of the line
        std::string houses_text;     // food: «casas: escasez 0 · …»
    };
    // The units of the views (the C interface's GALSIM_LARDER_UNIT_...).
    static constexpr std::uint8_t kUnitKg = 0;
    static constexpr std::uint8_t kUnitDays = 1;
    static constexpr std::uint8_t kUnitWeeks = 2;
    static constexpr std::uint8_t kUnitHeads = 3;
    static constexpr std::uint8_t kUnitLoads = 4;
    static constexpr std::uint8_t kUnitPerson = 5;
    std::vector<LarderCardView> larder_card_views() const;
    // «Qué hay» of a category, one item per row (milk and wild share a row in the text).
    struct LarderItemView {
        std::uint8_t item = 0;  // GALSIM_LARDER_ITEM_... (kItem...)
        std::uint8_t unit = 0;
        std::uint8_t state = 0;
        bool approx = false;
        bool arrow = false;
        bool sown = false;
        bool stopped = false;
        std::int64_t amount = 0;
        std::int64_t exact = 0;
        std::int64_t per_day = 0;
        std::array<std::int64_t, 4> line{};
        std::string name;
        std::string amount_text;
        std::string goes_text;
    };
    static constexpr std::uint8_t kItemClass = 0;
    static constexpr std::uint8_t kItemAcorns = 8;
    static constexpr std::uint8_t kItemReserve = 9;
    static constexpr std::uint8_t kItemSeed = 10;
    static constexpr std::uint8_t kItemSpecies = 15;
    static constexpr std::uint8_t kItemWood = 19;
    static constexpr std::uint8_t kItemPile = 20;
    std::vector<LarderItemView> larder_items(std::uint8_t category) const;
    // «Por casa» of a category (chart B), in the order the text prints them.
    static constexpr std::size_t kBarParts = 8;
    static constexpr std::uint8_t kPartKnown = 0x1;
    static constexpr std::uint8_t kPartSown = 0x2;
    static constexpr std::uint8_t kPartNone = 0x4;
    struct LarderBarView {
        PersonId house = kNobody;
        std::uint32_t members = 0;
        std::uint8_t state = 0;
        bool known = true;
        bool drawn = false;
        bool almost = false;
        std::int64_t amount = 0;
        std::int64_t just = 0;
        std::int64_t margin = 0;
        std::int64_t slack = 0;
        std::array<std::int64_t, kBarParts> part{};
        std::array<std::int64_t, kBarParts> part_hi{};
        std::array<std::uint8_t, kBarParts> part_state{};
        std::array<std::uint8_t, kBarParts> part_flags{};
        std::string name;        // «Burnus (4)»
        std::string cell;        // food: the table's cell; seed: its crops; herd: its heads
        std::string slack_text;  // food: holgura_visto (P1440)
    };
    std::vector<LarderBarView> larder_bars(std::uint8_t category) const;
    // A point of chart A of the food (`house` kNobody: the castro), with the
    // value in a unit (kUnitKg, kUnitPerson, kUnitDays) as «grafica comida» counts it.
    struct LarderPointView {
        std::int64_t day = 0;
        std::int64_t value = 0;
        std::int64_t seen = 0;
        std::int64_t seen_hi = 0;
        bool range = false;  // said «seen–seen_hi»
        std::array<std::int64_t, 4> line{};
        std::int64_t kcal = 0;
        std::array<std::int64_t, 4> line_kcal{};
        std::int64_t need_kcal = 0;
        std::int32_t people = 0;
        std::uint8_t state = 0;
        bool harvest = false;
        std::uint8_t wood_state = 0;
        std::uint8_t stone_state = 0;
        std::int32_t wood_days = -1;
        std::int32_t stone_loads = 0;
    };
    std::vector<LarderPointView> larder_series(PersonId house, bool weekly, std::uint8_t unit) const;
    // Chart D: the houses (and people) in each state of a category on each point.
    struct LarderCountView {
        std::int64_t day = 0;
        std::array<std::int32_t, larder_code::kStates> houses{};
        std::array<std::int32_t, larder_code::kStates> people{};
        std::uint8_t castro_state = 0;
    };
    std::vector<LarderCountView> larder_counts(std::uint8_t category, bool weekly) const;
    // Chart D, «Quién tira del total», over the last `span` days.
    struct LarderPullView {
        PersonId house = kNobody;
        std::uint32_t line = 0;
        std::int64_t from_day = 0;
        std::int64_t change = 0;
        std::int64_t slack_from = 0;
        std::int64_t slack_to = 0;
        std::string name;
    };
    std::vector<LarderPullView> larder_pulls(std::uint8_t category, std::int64_t span) const;
    // The month that comes of the food of a house (kNobody: the castro), in a unit.
    struct LarderAheadView {
        bool on = false;
        std::int64_t day = 0;
        std::vector<std::int64_t> lo, hi, seen_lo, seen_hi;
        larder_rules::Lines lines;
        std::uint8_t state_lo = 0;
        std::uint8_t state_hi = 0;
        std::uint32_t known = 0;  // bit k: day k said without «?»
        std::string words;  // «en un mes: entre … y …»
    };
    LarderAheadView larder_ahead(PersonId house, std::uint8_t unit) const;
    // The words of the larder for the C interface (GALSIM_LARDER_TEXT_...).
    std::string larder_state_word(std::uint8_t state, bool known) const;
    std::string larder_state_lower(std::uint8_t state) const;
    std::string larder_category_label(std::uint8_t category) const;
    std::string larder_harvest_text() const;   // «la siega: a finales de julio»
    std::string larder_day_label(std::int64_t day) const;  // «7-III»
    std::string larder_house_label(PersonId house) const;  // the name of a house today («casa N» if none)
    std::string larder_rayas_text(PersonId house) const;   // «lo justo hoy: unos … kg · el margen: … · sobra desde …»
    // P1440 (§2.5, 4): the holgura of a house as the player sees it, with the sign of
    // its state («unos 40 kg por encima de lo justo», «faltan unos 20 kg»; empty with a range).
    std::string larder_slack_seen(const LarderHouse& house, std::int32_t trust) const;
    static std::string larder_ahead_note();                // «sin contar robos, fuegos, tratos ni lo que decida la asamblea»

    static constexpr std::int64_t kMaxStep = 10 * kDaysPerYear;  // per command
    // Longest game a save may hold (as galsim_texto --dias): more is a damaged file.
    static constexpr std::int64_t kMaxGameDays = 1000 * kDaysPerYear;

    // P1095 (Iria §20.11.2): the five steps of the chance to catch the thieves (PR3).
    static std::string reach_words(Fixed reach, bool we = false);  // `we`: she leads (P1541, «llegáis»)

private:
    TextGame(const GameOptions& options, FoundingSetup&& setup);

    void report(std::ostream& out);
    void advance(std::int64_t days, std::ostream& out);
    // Day of the next stop after today: the eve of the next assembly (P94).
    std::int64_t next_stop() const;
    // Today's activities of the player's castro, by slot (P95): the whole
    // table if `full` or on the first report; otherwise what changed since
    // the last report (asamblea-datos.md §7.5).
    void show_today(std::ostream& out, bool full);
    void show_houses(std::ostream& out) const;
    void show_food(std::ostream& out) const;     // the food of the player's castro (ADR 0031)
    bool applied(std::uint32_t kind) const;      // whether a norm of this kind is carried out (P92)
    std::string house_label(const HouseFood& house) const;
    // E2d (ADR 0079, §16.5): the report lines of the help and the debts
    // (events 90-94; empty: no line) and the command `deudas` (debts_text.cpp).
    std::string debt_event_line(const Event& e) const;  // N1: through tidy_commas (the incise closed)
    std::string debt_event_text(const Event& e) const;
    // P1297, P1298 (news_text.cpp): the block, kind and subject of the lines of an event, a house's
    // subject (its household id), and the lines of a kind that come 3 or more, joined in one.
    NewsInfo news_info(const Event& e) const;
    // The Crónica (decision 0102): kind, «lo que pediste tú», «Vecinos» and the site of an event's lines
    // (the one definition; news_text.cpp), and the castro's house of a person (kNobody: none).
    void news_origin(const Event& e, NewsInfo& info) const;
    PersonId news_house_of(PersonId person) const;
    // P1326: a role of the plan with no effect yet (gate, herd, refuge), and the usage of «papel».
    static bool role_idle(std::uint8_t role);
    std::string role_usage() const;
    NewsInfo house_news(PersonId member, std::uint8_t block, std::uint8_t group) const;
    void join_news(std::vector<NewsLine>& news, const std::vector<NewsInfo>& info) const;
    void join_decide(std::vector<NewsLine>& news, const std::vector<NewsInfo>& info, const std::vector<PersonId>& castro_houses,
                     std::vector<char>& drop) const;  // P1643
    // P1607: a theft, one entry; P1621: from an older parte (its theft before `from_day`), with a heading.
    void join_stories(std::vector<NewsLine>& news, std::int64_t from_day) const;
    static constexpr std::size_t kStoryLines = 8;  // P1620: above, the claim «por los golpes» goes apart
    // The name of a house's head as the whole text says it (Iria, E2d-2): the
    // name, and only when another head of the castro is named alike, «Aucalus,
    // el de Clutamus» (the father, alive or dead), else the mother, else
    // «el mayor» / «el más joven». `lower_match` compares a typed name.
    std::string head_name(PersonId head) const;
    // N1 (QA mesa-fuera; Iria, 26-12): in the middle of a sentence the incise closes with a comma
    // («Aucalus, el de Burnus,»); tidy_commas drops it before a stop. And a list of houses with the
    // incised ones last, «de» repeated and «;» between two or more of them («Camala y de Vecius, el
    // de Reburrus»; «Vecius, el de Reburrus; y de Aucalus, el de Burnus»), with `de` for «las casas de».
    std::string head_name_mid(PersonId head) const;
    static std::string house_list(std::span<const std::string> names, bool de);
    bool head_name_matches(PersonId head, std::string_view typed) const;
    std::string debt_kin_words(PersonId giver_head, PersonId taker_head) const;
    void show_debts(std::ostream& out) const;
    // E2d-3: «prestar <casa que da> <casa que recibe> [semanas]» (900) and
    // «perdonar <casa a la que se debe> <casa que debe>» (902).
    void debt_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out);
    void reserve_command(std::span<const std::string_view> words, std::ostream& out);
    // QA 4 (calidad-0082 §17.2, P1531, P1538): the order beside a food stop, as it is typed and
    // passing the checks of `prestar` and `abrir-reserva` (FoodSystem::lend_suggestion,
    // reserve_possible): «prestar A B» / «abrir-reserva B»; with a crop, «La de A tiene de sobra:
    // «prestar A B simiente <cultivo>».» Empty if no order passes. `house_typed`: a house as
    // `prestar` finds it (the name; the number when two heads share it).
    std::string food_hint(PersonId house, std::size_t crop = food_code::kCrops) const;
    std::string house_typed(PersonId house) const;
    // E2d, Una vida (§16.6, P1279; §20 of the bank): the request of a kin house to hers (approach
    // kLend) and its three answers (905); «pedir <casa> [semanas | simiente <cultivo>]» (903),
    // «devolver <casa> [porcentaje]» (904) and «perdonar <casa>» (906). `lend_fill` fills {cosa},
    // {cantidad} (the measures of the guide §4.2), {estacion} and {cabeza}.
    std::string lend_words(const LifeSystem::Approach& a) const;
    bool lend_answer_command(std::size_t answer, std::ostream& out);
    void life_debt_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out);
    std::string lend_fill(std::string text, std::string_view thing, std::int64_t kcal, std::int64_t day) const;
    // P1278: (last day of a month, line) for the small loans (< 10 kg) of the
    // same house to the same house after the first of that month.
    std::vector<std::pair<std::int64_t, std::string>> debt_month_lines(std::int64_t from, std::int64_t to) const;
    bool small_loan(const Event& e) const;
    // The card's lines of the debts of a house (`trust` < 30: «algo», §15.4).
    std::vector<std::string> debt_card_lines(std::span<const PersonId> members, std::int32_t trust) const;
    // E3b (ADR 0083, §17.6): the barter in the text (trade_text.cpp): the
    // report lines of the events 100 and 101, the card's line of what a house
    // gave this year and the command `trueque`.
    std::string trade_amount(std::uint8_t good, std::int64_t qty, bool grain) const;
    std::string trade_event_line(const Event& e) const;  // N1: through tidy_commas
    std::string trade_event_text(const Event& e) const;
    struct TradeNews {
        std::int64_t day = 0;
        std::string text;
        PersonId house = kNobody;  // a member of the house it is about (Novedades, P1297)
        std::uint8_t block = 3;
        std::uint32_t variant = 0;  // P1643: a search for grain, 1 nobody had spare, 2 nobody wanted
        bool errand = false;        // what came of your errand 910 (never joined)
    };
    std::vector<TradeNews> trade_report_lines(std::int64_t from, std::int64_t to) const;
    // E4a (ADR 0092, outside_text.cpp): what the castro gives out, the 115.
    bool give_out_on() const;
    std::string give_out_menu_lines() const;
    void give_out_help(std::ostream& out) const;  // QA regalo R10
    std::string give_out_neighbour_list() const;
    std::optional<std::uint8_t> give_out_neighbour(std::string_view word) const;
    std::string give_out_speech(std::uint8_t neighbour, bool with_name) const;
    std::string give_out_amount(std::uint8_t good, std::int64_t qty, bool about) const;
    void show_give_out_plan(const FoodSystem::GiveOutPlan& plan, std::ostream& out) const;
    // «faltaría una vaca», «faltarían unos 30 kg de grano»: what is missing as the difference of
    // what is said (the target and what each house puts, rounded as they are shown; QA regalo R7, R11).
    std::string give_out_missing(std::uint8_t good, std::int64_t target, std::span<const std::int64_t> puts) const;
    // «Nadie puede poner una vaca: no hay de dónde.» when the plan puts nothing (QA regalo R2).
    std::string give_out_nobody(const FoodSystem::GiveOutPlan& plan) const;
    // P1790-P1794 (QA regalo R1): what the gift and the feast win, said.
    static std::string gift_size_words(std::uint8_t size);  // «un regalo pequeño» · «un buen regalo» · «un regalo grande»
    std::string bond_line(std::uint8_t neighbour) const;       // `postura` and `robos`, while the bond lasts (empty: none)
    std::string bond_theft_tail(std::uint8_t neighbour, std::int64_t theft_day) const;  // «Y eso que …» (empty: none)
    bool someone_may_marry_out() const;                        // WeddingsSystem::why_not == kMay for someone of the castro
    std::string open_conflict_words(std::uint8_t neighbour) const;  // «lo del robo a la casa de Burnus» (Iria: «mientras siga lo de {conflicto}»)
    // The words of a 115 (`words` from its id): the general ones in `rest`, the neighbour and the basket aside.
    bool parse_give_out(std::span<const std::string_view> words, std::vector<std::string_view>& rest, std::int64_t& neighbour,
                        std::int64_t& basket, std::ostream& out) const;
    std::vector<TradeNews> outside_report_lines(std::int64_t from, std::int64_t to) const;
    std::vector<std::string> trade_card_lines(std::span<const PersonId> members, std::int32_t trust) const;
    void show_trade(std::ostream& out) const;
    // E3c (ADR 0083, §17.6-§17.7): the table (table_text.cpp). El común: «cambiar <casa A> <casa B>
    // <cosa que da A> por <n> <cosa que recibe A>» (910). Una vida: «ofrecer <casa> <n> <cosa> por <n>
    // <cosa>» (912), «tantear <casa> <n> <cosa> por <cosa>» (915), «aceptar» / «rechazar» (913),
    // «mesa <casa>», the trade of the week offered to her house (approach kTrade, «responder <1-2>»,
    // 914) and what is heard of who has to spare what her house lacks (`sabes`).
    void errand_trade_command(std::span<const std::string_view> words, std::ostream& out);
    void table_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out);
    void show_table(std::span<const std::string_view> words, std::ostream& out) const;
    std::string trade_offer_words(const LifeSystem::Approach& a) const;
    bool trade_offer_answer_command(std::size_t answer, std::ostream& out);
    std::vector<std::string> trade_heard_lines() const;
    // P1684, P1686: what is heard of a house (LarderSystem::heard, one definition), as «les sobran
    // ovejas y cabras» / «les falta cebada» (`spare`); empty if nothing on that side.
    static std::string heard_side(std::span<const LarderSystem::HeardThing> things, bool spare);
    // Their words for a reply of the table (event 102), and a thing in the people's words
    // («dos ovejas», «un cesto de cebada»; with `article`, «la cebada», «las ovejas»).
    // `said`: her offer that the reply answers (a counter of the same thing never repeats its words).
    std::string table_reply_words(const offer_value::Offer& o, const offer_value::Offer* said = nullptr) const;
    static std::string people_amount(std::uint8_t good, std::int64_t qty, bool article = false);
    void show_assembly_menu(std::ostream& out) const;
    // One proposal of the eve's menu, as show_assembly_menu writes it (the long text of its card).
    std::string proposal_menu_text(const Proposal& p, std::int64_t day) const;
    // The cards (cards_text.cpp): the queue as galsim_texto prints it, with «Lo que toca»
    // (`todo`), the open card, the ones waiting and the hint; and each source's cards.
    void show_card_queue(std::ostream& out, bool todo) const;
    void card_command(std::string_view command, std::span<const std::string_view> rest, std::ostream& out);
    std::string card_phrase(std::uint16_t id) const;
    void add_site_cards(std::vector<Card>& out) const;
    void add_goal_card(std::vector<Card>& out) const;
    void add_proposal_cards(std::vector<Card>& out) const;
    // ADR 0099, second part (cards_more.cpp): the probe in the chips, the steps of a proposal with
    // more than words or more than 4 options (P1816), «no salió» (T2.20), the food (T3.1–T3.3).
    struct CardProbe {
        bool ok = false;
        std::string outlook;  // «Saldrá», «Va justo», «Pinta mal»
        std::size_t in_favour = 0, against = 0, doubt = 0;  // what the houses let you know (P99)
    };
    // The request of a proposal's option as «proponer» builds it; `extra`: the site and patch of a
    // 114, the neighbour and basket of a 115 (params 0–1 or 1–2), empty otherwise.
    OrderRequest card_request(const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra, bool insist = false) const;
    // The words a player types for a step's option («quema_compartida a braña»…), for its probe text.
    CardProbe card_probe(const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra) const;
    void card_option_probe(CardOption& option, const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra,
                           std::string& why) const;
    bool proposal_has_step(const Proposal& p) const;
    void add_step_cards(std::vector<Card>& out, const Proposal& p, const CardProposal& words, std::uint64_t key, std::uint32_t arg) const;
    void add_not_passed_cards(std::vector<Card>& out) const;
    void add_food_cards(std::vector<Card>& out) const;
    void add_life_lend_card(std::vector<Card>& out) const;
    // ADR 0099, third part (cards_theft.cpp): the theft of tonight (T4.1–T4.3; in Una vida, the one she leads)
    // and the errands (T5.1–T5.3).
    struct ChaseCardWords {
        std::string heads;      // «la vaca»
        std::string house;      // «la casa de Vecius»
        std::string neighbour;  // «los del otro lado del río», as the castro names them
        std::uint8_t how = 0;   // theft_code::kHow… of the trail, as the stop says it
        std::string towards;    // where the trail goes, when it says it
    };
    ChaseCardWords chase_card_words(const Chase& c, const ConflictSystem& cs, const World& w) const;
    static std::uint8_t reach_step(Fixed reach);   // 0 almost sure they catch them … 4 almost sure too late (reach_words)
    std::uint8_t strength_step(Fixed ratio) const;  // 0 stronger, 1 even, 2 weaker (strength_words)
    void add_theft_cards(std::vector<Card>& out) const;
    void add_lead_cards(std::vector<Card>& out) const;
    void add_chase_cards(std::vector<Card>& out, const Chase& c, const Chase& decided, const World& w, const ConflictSystem& cs,
                         bool first, bool several, bool you, bool night, const std::string& why) const;
    void add_errand_cards(std::vector<Card>& out) const;
    void add_errand_ask_cards(std::vector<Card>& out) const;
    // ADR 0104 (pleas_text.cpp): the disputes inside, their cards, commands, lines and stops.
    std::vector<const Conflict*> open_pleas() const;
    std::string plea_title(const Conflict& c) const;
    std::string plea_pay(const Conflict& c, bool settled = false) const;
    std::vector<PersonId> house_members(PersonId member) const;
    std::string plea_likely(const Conflict& c, const std::array<Fixed, conflict_code::kOutcomes>& w) const;
    std::string plea_why(const Conflict& c) const;
    bool plea_new_today(const Conflict& c) const;
    bool plea_order_pending(std::uint32_t conflict) const;
    bool plea_stops(const Conflict& c) const;
    void add_plea_cards(std::vector<Card>& out) const;
    std::string plea_todo(std::uint64_t& key) const;
    std::vector<Warning> plea_warnings() const;
    std::string plea_event_line(const Event& e, const Conflict& c, const World& lived) const;
    void plea_command(std::string_view command, std::span<const std::string_view> rest, std::ostream& out);
    void plea_test_hook(std::span<const std::string_view> words, std::ostream& out);
    void show_one_card(const Card& c, const Card* fold, std::ostream& out) const;
    // T5.1: «encargo <qué> <lugar> <días>» in the card view opens «¿A quién se lo pides?».
    bool open_errand_card(std::uint8_t errand, std::uint8_t place, std::int64_t days, std::ostream& out);
    // The person of another house refusal_options offers (kNobody: none).
    PersonId refusal_other(PersonId id, std::uint8_t errand, std::uint8_t place) const;
    void show_errand_who(std::uint8_t errand, std::uint8_t place, std::ostream& out) const;
    bool card_shows_after_report() const;
    std::uint64_t card_key(std::uint8_t source, std::uint32_t subject) const noexcept;
    bool card_done(std::uint64_t key) const;
    const std::uint32_t* card_opened(std::uint64_t key) const;
    void show_decision(const AssemblyDecision& decision, std::ostream& out) const;
    // What a house lets the player know (P99).
    enum class Heard { kAll, kPosture, kNothing };
    Heard heard(const HouseVote& vote, bool probe) const;
    // "Saldrá", "Va justo" or "Pinta mal" from what the houses told (P99).
    std::string outlook(const AssemblyDecision& decision) const;
    void show_votes(const AssemblyDecision& decision, bool probe, std::ostream& out) const;
    // The people from outside (ADR 0091; arrivals_text.cpp).
    const Arrival* arrival_of_person(PersonId id) const;
    std::string foreign_mark(PersonId id) const;  // « (de fuera)» or empty
    std::string arrival_from(const Arrival& a, bool game_voice) const;
    std::string arrival_house(PersonId host) const;
    std::string arrival_cause_words(const Arrival& a) const;
    std::string arrival_group_words(const Arrival& a) const;
    std::string arrival_who(const Arrival& a) const;
    std::string arrival_line(const Event& e) const;  // the news of the events 160-164 (empty: none)
    std::string arrival_seed_line(const Event& e) const;  // P1658: the seed given without food (Iria)
    std::string arrival_card_line(PersonId id) const;
    // QA mesa-fuera, segunda vuelta: who came, as a group («Aetura y sus dos hijos», «Triteus y Deocena»,
    // «Deocena y los suyos»; `count`: the number of the children) in the world `w` (the copy, for the
    // dawn of their day); P1688, the motive of «Busca dónde quedarse» read of their life (empty: none;
    // `past`: the card's words); P1687, «Come con ellos: …» of a house (empty: no guests); P1682, the
    // lines of Una vida at dawn and at night; F7, «…, que llegó pequeña, ya es de aquí.».
    std::string arrival_people(const Arrival& a, const World& w, bool count) const;
    std::string arrival_motive(const Arrival& a, bool past) const;
    std::string guests_line(std::span<const PersonId> members) const;
    std::vector<std::string> arrival_dawn_lines() const;
    std::vector<std::string> arrival_night_lines() const;
    void show_take_in(const AssemblyDecision& d, bool probe, std::ostream& out) const;
    void show_take_in_eve(std::int64_t day, std::ostream& out) const;
    void show_arrivals(std::ostream& out) const;
    void arrival_command(std::span<const std::string_view> words, std::ostream& out);
    // The weddings with the neighbours of records (CF18-b, ADR 0094; weddings_text.cpp).
    const Wedding* wedding_of_person(PersonId id) const;
    bool wedding_told(const Event& e) const;  // a move, union or heads of a wedding's day the 60 tells
    std::string wedding_place(std::uint8_t n, const Wedding* w, bool map) const;
    std::string wedding_reason_words(const Wedding& w, bool past) const;
    std::string wedding_heads(const Wedding& w) const;
    PersonId wedding_house_head(const Wedding& w) const;
    std::string wedding_line(const Event& e) const;  // the news of the event 60 (empty: none)
    std::string wedding_card_line(PersonId id) const;
    std::string wedding_kin_line(std::uint8_t n) const;  // «Tenemos parientes allí: …» (empty: none)
    std::vector<std::string> wedding_dawn_lines() const;    // of the copy (the day lived)
    std::vector<std::string> wedding_night_lines() const;
    std::vector<std::string> wedding_dawn_lines(const World& w, const WeddingsSystem* wd, const AgendaSystem* agenda, PersonId before) const;
    std::vector<std::string> wedding_night_lines(const World& w, const WeddingsSystem* wd, const AgendaSystem* agenda, PersonId before) const;
    std::string wedding_dawn_cut();  // QA regalo B3: «dias» stops at the dawn of a wedding of her house
    void show_weddings_test(std::ostream& out) const;
    // --pruebas: «boda-forzada <persona> <vecino> [viene|va]», the wedding of the next dawn (not saved nor
    // repeated, like «robo-forzado»); the day lived ahead of «llevar» has it too.
    void wedding_test_hook(std::span<const std::string_view> words, std::ostream& out);
    struct ForcedWedding {
        std::int64_t day = -1;  // the day it was asked (it happens the next dawn)
        PersonId person = kNobody;
        std::uint8_t neighbour = 0;
        std::uint8_t comes = 0;
    };
    ForcedWedding forced_wedding_;
    void show_norms(std::ostream& out) const;
    // proponer / sondear <propuesta> <letra> [insistir]
    void propose(std::span<const std::string_view> words, bool send, std::ostream& out);
    void show_agenda(std::string_view who, std::ostream& out) const;
    void show_people(std::ostream& out) const;
    // The lines of «gente»: a house (with its vote, herd and marks) and a person.
    std::string people_house_line(PersonId house, SettlementId settlement, std::span<const AssemblyHouse> voting) const;
    std::string people_person_line(PersonId id) const;
    // oficios [quién] (P140, ADR 0037): the castro's skills at a glance, or one person's sheet.
    void show_skills(std::string_view who, std::ostream& out) const;
    void show_skill_sheet(PersonId id, std::ostream& out) const;
    // People by number or name (living, for names); empty if nobody.
    std::vector<PersonId> find_people(std::string_view who) const;
    void show_orders(std::ostream& out) const;
    void show_catalog(std::ostream& out) const;
    void submit(std::span<const std::string_view> words, std::ostream& out);
    bool write_record(std::ostream& out);
    void save_game(std::span<const std::string_view> words, std::ostream& out);  // guardar [nombre]
    void load_game(std::span<const std::string_view> words, std::ostream& out);  // cargar [nombre]
    void record_order(const OrderRequest& request);

    // The construction (ADR 0043, P320): obras, obra N, the build orders and
    // where each house sleeps.
    void show_works(std::ostream& out) const;
    void show_work(std::string_view number, std::ostream& out) const;
    void build_order(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    // `label`: the order in words, if not its kind's title (QM13).
    void send_build(OrderRequest request, std::ostream& out, const std::string& label = {});
    // "bajo su techo", "en un abrigo"... from `from` (the lived copy at night) or the world's construction.
    std::string sleeps_text(PersonId member, const ConstructionSystem* from = nullptr) const;
    std::string house_state_text(PersonId member, const ConstructionSystem* from = nullptr) const;
    // The needs worth telling the organizer (P382): "muy cansada", "agotada",
    // "hambrienta", "mucho frío"; empty if none.
    std::string needs_note(PersonId id) const;
    std::string weather_line() const;         // "Tiempo: llueve fuerte por la tarde; helada al amanecer." (§30)  // "la cubierta aguanta", "cabaña a medias (40 %)"...
    std::string work_label(WorkId id) const;              // "la cabaña de Clutamus (obra 3)"
    // P1353: why a work stalls («falta gente: todos con la siega»), from ConstructionSystem::stall_reason.
    std::string stall_words(const ConstructionSystem::Stall& stall) const;
    // P1353: «14 días», «3 semanas», «9 meses».
    static std::string stall_span(std::int64_t days);

    // "Una vida" (ADR 0053, in person_mode.cpp): the game is one person's.
    bool vida() const noexcept { return life_ != nullptr && life_->mode() == play_mode::kLife; }
    // P1285-P1288 (calidad 0082 §13.2-§13.3, Iria's words): the pregnancy and
    // the birth in sight. Days to the birth of `id` on the day lived (-1: not
    // expecting); whether it shows to whoever looks (Una vida: her house and her
    // partner from embarazo_se_sabe_dias, everyone from embarazo_se_nota_dias;
    // El común, from embarazo_se_nota_dias); «la primavera»… of the birth.
    std::int64_t expecting_left(PersonId id) const;
    bool expecting_shows(PersonId id) const;
    std::string birth_season(PersonId id) const;
    std::string expecting_dawn_line() const;            // embarazo_alba, at most once in 7 days
    std::string expecting_how_line(const LifeSystem::Approach& a) const;  // como_esta_embarazo_casa / _fuera
    std::vector<std::string> birth_lines() const;       // parto_propio / parto_casa / parto_triste, the afternoon
    // A4 (calidad-0082.md §13.6): days since her own last birth within dias_parida (-1: none) and
    // the baby; whether a birth of her house was today or in the 3 days before (the quiet days);
    // her body in words those days («agotada, tras el parto», «dolorida…»; empty: as always);
    // the line of the father the day of her birth (parto_padre).
    std::int64_t own_birth_since(PersonId* baby = nullptr) const;
    bool birth_quiet() const;
    std::string birth_body_words() const;
    std::string father_line() const;
    std::string old_castro_note(const std::string& said) const;  // P1316: « (Alto do Castro)» the first time
    std::string pains_line(PersonId quien, bool others) const;  // P1286 and Iria's veto (22-12)
    std::vector<std::string> own_birth_death_lines() const;  // parto_propio + parto_triste 4: she dies at dawn of the day lived
    std::string attendant_words(PersonId id) const;     // {quien}: «tu madre», «Albura, la de tu casa»
    // The three cards of «¿Quién eres?» (P476) and «ver-todos».
    std::vector<PersonId> who_cards() const;
    void show_cards(std::ostream& out, bool all);
    bool execute_choose(const std::string& command, std::span<const std::string_view> rest, std::ostream& out);
    // The cuts of the day lived in the copy (life_cuts) in a slot, and their words.
    std::vector<TimeCut> cuts_in(std::size_t slot) const;
    std::string cut_words(const TimeCut& cut) const;
    std::string place_words(std::uint8_t place) const;
    std::string typed_word(std::string_view id, std::string_view name) const;
    std::string unique_name(PersonId id) const;
    std::string when_words() const;
    std::string kin_words(PersonId child, PersonId minder) const;
    std::string approach_words(const LifeSystem::Approach& a) const;
    std::string chat_phrase(const LifeSystem::Approach& a) const;  // P588
    std::int32_t house_ration_pct(const FoodSystem* food, const AgendaSystem* agenda, const World& world, PersonId member) const;
    // seguir (Una vida), hasta-que-acabe and esperar (§7.3, P477): slot after
    // slot until a cut, the night or what they wait for.
    enum class Run { kFollow, kUntilDone, kWaitPerson, kWaitRain, kWaitNight, kSleep };  // kSleep: «dormir» by day (P589)
    void run(Run how, PersonId whom, std::ostream& out);
    void routine_command(std::span<const std::string_view> rest, std::ostream& out);
    // El común: «seguir hasta aviso» (§7.2): days until something serious.
    void follow_until_warning(std::ostream& out);
    // «seguir» to `day`, stopping with the mountain's cuts (P1004, P1005).
    void follow_to(std::int64_t day, std::ostream& out);
    // Zones and errands of El común (zones_text.cpp; ADR 0055): zona, zonas, encargo.
    void zone_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    void show_zones(std::ostream& out) const;
    std::int64_t house_day_kcal() const;  // P1315: the mean kcal a day of a house of the castro
    std::string zone_label(const Zone& zone) const;
    std::string zone_site_line(std::size_t site) const;
    std::string zone_head_line(const Zone& zone) const;
    std::int32_t zones_coming(std::uint8_t kind, std::uint8_t site) const;  // marked for tomorrow
    std::vector<std::string> zones_coming_words(std::optional<std::uint8_t> site) const;
    std::string zone_why_words(std::uint8_t why, std::uint8_t busy) const;
    std::optional<std::uint8_t> zone_site(std::uint8_t kind, std::string_view word) const;
    std::optional<std::uint8_t> zone_place(std::string_view word) const;
    // The parte's line for a zone or errand event (40-44); empty if none.
    std::string zone_event_line(const Event& event) const;
    std::int64_t winter_left_days(std::uint16_t high_mask) const;
    // The woodpile (P510, P517): the bar line «Leña: para unos N días» (empty
    // when it does not matter) and the parte's lines of the kFirewood events
    // since the last report, gathered (day, line).
    std::string wood_bar() const;
    // The mountain (mountain_text.cpp; ADR 0075): «monte», the word of a
    // zone's row (its field, its pasture, its path; empty if nothing to say),
    // the pasture line of «ganado» and the parte's line of events 82-83.
    void show_mountain(std::ostream& out) const;
    std::string mountain_zone_word(const Zone& zone) const;
    std::string mountain_field_line(const MountainField& field) const;  // a field of «monte», without its margin
    std::string mountain_pasture_words(std::size_t site) const;
    std::string pasture_line() const;
    std::string mountain_event_line(const Event& event) const;
    // P986: the paths of `sites` that changed to `state` the same day (open:
    // cleared again), in one line; with one path, the line of its event.
    std::string mountain_paths_line(std::uint8_t state, std::span<const std::uint8_t> sites) const;
    std::string mountain_house(PersonId owner) const;  // «la casa de Camalus»
    // M1b, the burn: «quemar», «no-quemar», «abrir-senda», «encargo <persona>
    // quemar|rozar» (true if it was that), the eve's line, the custom's 114
    // in the assembly menu and the words of a 114 decision.
    void mountain_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    bool mountain_ask(std::span<const std::string_view> words, std::ostream& out);
    // P1013, only with --pruebas (the demo monte_casa.txt): «cerrar-campo <persona>
    // [días]» closes the field of a house, «fuego <factor>» multiplies every chance
    // of the fire. They change the world outside the orders: a game with them is
    // not repeated from its orders.
    void mountain_test_hook(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    // P1438 (--pruebas): «robo-forzado <casa> [cercado]», the forced theft of tonight.
    void theft_test_hook(std::span<const std::string_view> words, std::ostream& out);
    std::string mountain_eve_line() const;
    std::string mountain_assembly_lines(std::int64_t day) const;
    std::string mountain_decision_words(const AssemblyDecision& d) const;
    std::optional<std::uint8_t> mountain_site(std::string_view word) const;
    // QA 1 of the mountain: a word that names two sites (QM12), the patches
    // of a site by number or name (P1003) and the eve's pending burn (QM15).
    std::string mountain_site_doubt(std::string_view word) const;
    std::size_t mountain_patch_count(std::uint8_t site) const;
    std::int64_t mountain_patch_number(std::uint8_t site, std::span<const std::string_view> words) const;
    std::string mountain_patch_list(std::uint8_t site) const;
    bool mountain_eve_pending() const;
    // P1011: the patches of a site that reached closed scrub the same day, in one line.
    std::string mountain_scrub_line(std::uint8_t site, std::span<const std::uint8_t> indices) const;
    // QM9: the words of an approved 114 in the norms (empty: expired).
    std::string mountain_norm_words(const AssemblyDecision& d) const;
    std::string mountain_patch_place(std::uint8_t site, std::uint8_t index) const;  // «el trozo de arriba del collado»
    // M1c: a node the fire can reach, in words («el campo de la casa de Camalus»), and
    // the line of a burn you ordered that escaped (event 48, prestigio).
    std::string mountain_fire_node(std::uint8_t kind, std::uint8_t site, std::uint8_t index) const;
    std::string mountain_prestige_line(const Event& event) const;
    // M1c: «Linda con: …» of a burn waiting (and, with --pruebas, the chance of each link).
    std::string mountain_links_line(const MountainBurn& burn) const;
    // P1026 (Iria §10.19): the words of a cut of the mountain (the eve, the
    // fire that escapes, the soil), read from the log of the day of the cut.
    std::string mountain_cut_words(const TimeCut& cut) const;
    // QM21 (Iria §10.19): the people of a neighbour the fire can reach in the
    // voice of the game, the first time on each screen with its castro of the
    // map in brackets («los de abajo (Meira)»); then, only the people.
    std::string mountain_people(std::uint8_t code) const;
    // The castro of a neighbour as on the map: «nombre_mapa» before the comma
    // (empty without the neighbours' data).
    std::string neighbour_castro(std::uint8_t code) const;
    // The acorns (P512, P1023): «Bellota guardada: unas N semanas» from October
    // to March, and the words of the year's factor (kAcornYear).
    std::string acorn_bar() const;
    std::string acorn_year_line(const Event& event) const;
    std::string acorn_full_line(const Event& event) const;  // P592
    std::vector<std::pair<std::int64_t, std::string>> firewood_lines(std::span<const Event* const> events) const;
    // P1834 (dominar-el-castro.md §2.1): «Frío en la casa de X: <the cause> · <what to do>», block 2 of
    // Novedades, from last night's needs (who slept cold, where) and the house's fire tonight. Once a
    // house and week without state: the night its run of cold nights is 1, 8, 15... (cold_nights).
    // The houses that slept cold with a whole fire (nothing to do) go in one line of block 4.
    struct ColdLine {
        std::string text;
        bool decide = true;  // block 2 (with what to do) or 4
    };
    std::vector<ColdLine> cold_lines() const;
    // The command of El común (command_text.cpp; ADR 0062): «Prestigio: 46 ·
    // Te escuchan» for the parte, the lines of its events (48-51), the choices
    // after a "no" to an errand, the hint to impose a lost vote and the orders
    // «mandar <persona>» and «imponer <n.º>».
    std::string prestige_bar() const;
    std::string command_event_line(const Event& event) const;
    // Calidad 0082 e (goals_text.cpp): the goals of the year and the concord (P1349, P1350).
    std::string concord_bar() const;
    std::string goal_bar() const;
    std::string concord_words(const Concord& concord, std::int64_t day = -1) const;
    // `day`: of an event line (-1: today); P1535 reads the larder only for today.
    // P1540: «Ofréceselo a la casa de X: «zona ofrecer n X».», or «Nadie más quiere ese campo…».
    std::string field_offer_hint(const Zone& z, PersonId refused) const;
    std::int64_t roof_unfinished() const;  // P1539: houses under their own roof not finished yet
    std::string concord_cause_words(std::uint8_t kind, PersonId a, PersonId b, std::int64_t day = -1) const;
    std::string goal_measure(const GoalProgress& goal) const;
    std::string goal_deadline_words(const GoalProgress& goal) const;
    void show_goal_offer(std::ostream& out) const;
    void goal_command(std::span<const std::string_view> words, std::ostream& out);
    std::string goal_event_line(const Event& event) const;
    std::string concord_event_line(const Event& event) const;
    std::string season_close_text(const Event& close) const;
    // P703: the threshold below as well when the mean falls or is kNearThreshold near it.
    std::string rank_progress(std::uint8_t rank, std::int32_t mean, bool falling) const;
    const Event* last_close() const;  // the last kSeasonClose of the player's castro (≤ 100 days)
    // P688: «; resentida» below voz_rival_rencor (and the number in --pruebas),
    // the command's lines of «ayuda», and the test view's numbers.
    std::string trust_note(const AssemblyHouse& house) const;
    std::string command_help() const;
    void command_test_view(std::ostream& out) const;
    // The conflicts of the thefts (conflicts_text.cpp; ADR 0063 §11.4): the
    // parte's line of events 52, 54 and 61, and the «cuentas» block of --pruebas.
    // `from` and `lived`: the conflicts and the world the event happened in
    // (the copy of the day lived in Una vida; the real ones by default).
    std::string conflict_event_line(const Event& event, const ConflictSystem* from = nullptr,
                                    const World* lived = nullptr) const;
    // The causes inside (3b, ADR 0063 §12.5): Iria's phrases.
    std::string inside_conflict_line(const Event& event, const Conflict& conflict, const ConflictSystem& source,
                                     const World& lived) const;
    // QA 1 of 3b: {casa} (C2, C6) and the {lo} of a conflict inside (P807).
    // P1666: `lived`, the world whose day the line tells; in Una vida the copy is a day ahead of the
    // real world, and its houses are the ones of the event (a house that split today is two).
    std::string conflict_house(PersonId house, const World* lived = nullptr) const;
    std::string conflict_matter(const Conflict& conflict) const;
    // C5 (P808): the marks of a house in «gente» and the assembly («apartada
    // hasta …», «no se habla con …»); empty if none.
    std::string house_conflict_marks(PersonId house, bool short_form) const;
    // ADR 0063 §18.9: the line of a house that leaves, and of event 69.
    std::string leaving_line(std::int64_t day, PersonId gone, PersonId stays, std::uint8_t kind, const World& lived) const;
    std::string warning_line(const Event& e, const ConflictSystem& source, const World& lived) const;
    std::string feast_name(std::uint8_t index) const;
    // M2b (conversacion.md §13.5): the holes of the chats about the other houses (talk_fill).
    std::string m2b_fill(const LifeSystem::TalkLine& line, std::string text) const;
    // P1268 (§20 of the bank): a dispute of the tema 10 whose origin is a debt (cause 2, site
    // kSiteDebt) is told with deuda_10a-10d (drawn with the generic ones, or 10b by how it closed);
    // `debt_close_how`: 0 paid all, 1 paid part and the rest dropped, 2 forgiven, 3 not known.
    const Conflict* debt_conflict(const LifeSystem::TalkLine& line) const;
    std::size_t debt_close_how(const Conflict& c, std::int64_t day) const;
    std::string debt_dispute_text(const LifeSystem::TalkLine& line, std::string text) const;
    // E2d (§20): what a house gives back to hers or forgives her (chat_code kRepaid, kRepaidPart, kForgiven).
    std::string debt_company_words(const LifeSystem::Approach& a) const;
    std::pair<std::string, std::string> dispute_sides_words(std::uint32_t id) const;  // M5 of the QA of M2b
    // P1151: an event of another house the night of Una vida leaves to the chats (and CB2 counts).
    static bool night_by_chat(const Event& e);
    void conflict_test_view(std::ostream& out) const;
    // Stage 4 of C1 in the text (conflicts_text.cpp; ADR 0063 §16.2.4, §16.5,
    // §19): the war is on in El común with the neighbours (Una vida: only its
    // lines and the morning cut of a party she goes with).
    bool war_on() const noexcept;
    std::string life_dead_name(const Conflict& conflict, const World& lived) const;
    std::string life_conflict_line(const Event& event, const Conflict& conflict, const ConflictSystem& source,
                                   const World& lived) const;
    // The party of a theft as the text saw it (derived, not saved): the
    // default one the night of the theft, who really went the day after.
    struct PartySeen {
        std::int64_t theft_day = 0;
        PersonId leader = kNobody;
        PersonId house = kNobody;
        std::vector<PersonId> members;
    };
    const PartySeen* party_seen(std::int64_t theft_day, PersonId leader) const;
    void note_parties();
    std::vector<PersonId> party_went(const World& w, const AgendaSystem& agenda, PersonId leader,
                                     const std::vector<PersonId>& hint) const;
    // W15: the stop of a theft (a party to prepare for tomorrow; with
    // `forced`, also a theft nobody can go after, P1084: only «seguir» and
    // «seguir hasta aviso»), and the steps of El común that end on it: days
    // stepped (≤ days).
    std::int32_t theft_stop(bool forced = false) const;  // how many thefts the stop carries (0: none)
    std::int64_t step_checked(std::int64_t days);
    void show_theft_stop(std::ostream& out) const;
    // P1476: the thefts of tonight's stop, in the order of their numbers, and the
    // number of a theft (`robos`, TheftCase::number; 0 if it has no case).
    std::vector<const Chase*> stop_chases(bool forced) const;
    std::uint32_t chase_number(const Chase& c) const;
    std::string theft_list_words(const std::vector<const Chase*>& chases, const std::string& command, const std::string& word) const;
    // After the QA 1 of the theft (ADR 0063 §21.5): the stop of a case that is
    // known (P1441), the fights not decided (P1448) and all the war's stops of today.
    struct CaseStop {
        std::uint32_t number = 0;
        std::vector<std::size_t> events;  // the case's events of the day (told in the stop, not in the news)
    };
    std::vector<CaseStop> case_stops(const ConflictSystem& cs, const World& w, std::int64_t day) const;
    // P1532 (§21.25.3): the day a party went to their castro (event 128) stops,
    // always after an 804 of yours, after the house alone only with wounds; its
    // line (Iria §21.26.3), whether blows came (the coletilla) and the case.
    struct RaidStop {
        std::uint32_t number = 0;
        std::string line;
        bool blows = false;
    };
    std::vector<RaidStop> raid_stops(const World& w, std::int64_t day) const;
    void show_raid_stop(std::ostream& out) const;
    // «se la devolvieron al ver que iban en serio»…: what came of a raid (event 128), and the wounds of its clash.
    std::string raid_result_words(const Event& e, const TheftCase& k, const World& w, bool& blows) const;
    // `cs` and `w`: the copy of the day lived (Una vida's night); by default the real world.
    std::uint32_t story_of(const Event& e, std::size_t index, const ConflictSystem* cs = nullptr, const World* w = nullptr) const;
    // QA 2 of the theft, point 10: the place of an event's line in its day (NewsLine::step).
    // P1542: a fight between houses of ours is a story too (kInsideStory | conflict, its
    // closing and its wounds of that day); there «acabó a golpes» goes before the wounds.
    static constexpr std::uint32_t kInsideStory = 0x80000000U;
    static std::uint8_t story_step(std::uint32_t kind, std::uint32_t story = 0) noexcept;
    // P1620 (ADR 0063 §21.37): the place of a line in the story of a theft in the parte, cause
    // before effect: theft, chase or raid, its wounds, the claim, the fight, its wounds, the claim
    // «por los golpes», how it stays. `child`: of a conflict born of the case's claim.
    std::uint8_t story_place(const Event& e, std::uint32_t story, bool& child) const;
    static const Event* mortal_wound_of(const Event& death, const World& w);
    static constexpr std::uint8_t kPlaceDeferred = 64;  // Q16: the second part of a fight's line
    // P1621 (Iria §21.38): «Lo de la vaca de la casa de …, robada el 2 de abril:»; `blows`, the
    // claim «por los golpes» apart: «Lo de los golpes con los de la costa, por la vaca de …:».
    std::string story_heading(std::uint32_t story, bool blows) const;
    // P1622 (Iria §21.38): «(y otros dos dijeron lo mismo; el último, el 3 de mayo)».
    std::string same_voice_words(std::int32_t others, std::int64_t first_day, std::int64_t last_day) const;
    // R4 (P1623): a day with a step of a theft, a raid or a fight with the neighbours.
    bool war_step_on(const World& w, const ConflictSystem& cs, std::int64_t day) const;
    std::string asking_words(PersonId id) const;  // QA 2 of the theft, point 14
    std::string sworn_close_line(const Event& e, const Conflict& c, const ConflictSystem& source, const World& lived) const;
    std::string case_future_line(const TheftCase& k, const ConflictSystem& cs, const World& w, std::int64_t day) const;
    void show_case_stop(std::ostream& out) const;
    std::vector<std::string> fight_stops(std::uint32_t& kinds) const;
    std::vector<Warning> war_warnings(bool forced) const;
    std::string last_stop_why_;  // why step_checked stopped
    void count_stop(const Warning& w);
    bool violent_today(PersonId id) const;
    std::string slot_activity_name(PersonId id, std::size_t slot, std::uint8_t activity) const;
    std::string chase_line(const Event& e, const ConflictSystem& source, const World& w, bool lived) const;
    mutable bool last_line_yours_ = false;  // the last chase_line was in second person (Una vida, P1099)
    std::string strength_words(Fixed ratio) const;
    std::string go_block_words(PersonId id, std::uint8_t block) const;
    // `w`, `cs`, `ag`: the real world, or the copy of the day lived (the night
    // of a theft heard in Una vida, P1100).
    // `night`: told the night of the theft (false: at dawn, P1186; El común, true).
    std::string stop_default_lines(const Chase& c, bool you, const World& w, const ConflictSystem& cs,
                                   const AgendaSystem* ag, bool night = true) const;
    std::string stop_risk_lines(const Chase& c, const World& world, const ConflictSystem& cs, bool we = false) const;
    std::int64_t forced_theft_day_ = -1;  // the day of the last «robo-forzado» (P1476: a second one adds a theft)
    bool forced_stop_ = false;  // the report after a «seguir» stopped by a forced «dejar» (P1084)
    // The parte's line of events 57 and 62-66 (empty: nothing, or said elsewhere).
    std::string war_event_line(const Event& event, const ConflictSystem* from = nullptr, const World* lived = nullptr) const;
    // 0085 (P1413-P1417, conflictos_text.cpp): the trail as the castro knows it,
    // the parte of the events 121-125, and the commands of the investigation.
    std::string dawn_trail_words(const ConflictSystem& cs, const World& w, std::int64_t origin, bool night) const;
    std::string stop_trail_words(const Chase& c, const ConflictSystem& cs, const World& w) const;
    bool talk_closed(const Chase& c, const ConflictSystem& cs, const World& w) const;
    bool theft_known_on(const ConflictSystem& cs, const World& w, std::uint32_t conflict, std::int64_t day) const;
    std::string theft_case_line(const Event& e, const ConflictSystem& cs, const World& w) const;
    void theft_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    // P1412 (ADR 0063 §21.22): «ir-a-por <robo>», the order 804; the line that
    // says until when it can still go (empty if it cannot), and its two paths.
    void raid_command(std::span<const std::string_view> words, std::ostream& out);
    std::string raid_until_line(const TheftCase& k, std::int64_t day) const;
    std::string raid_paths_words() const;
    // --pruebas: «res-vista <robo>», the beast of an open case seen today in
    // the thieves' herd (ConflictSystem::clue_for_test; changes the world
    // outside the orders, like «robo-forzado»).
    void seen_test_hook(std::span<const std::string_view> words, std::ostream& out);
    bool theft_cases_on() const noexcept;
    std::string case_house(PersonId house) const;
    bool act_ordered(std::int64_t day, std::uint32_t kind) const;
    // `from`: the world of `e` (Una vida's night: the copy of the day lived, P1541); by default the real one.
    std::string case_short_line(const Event& e, const TheftCase& k, const World* from = nullptr) const;
    // `under`: the event of the last short line said just above (its accusation mark is then «No ha cedido nadie.»).
    std::vector<std::string> case_marks(const TheftCase& k, const Event* under = nullptr) const;
    std::string case_state_words(const TheftCase& k) const;
    // P1474, P1477, P1478 (Iria §21.19.3, §21.19.5): how a case known or ended goes, one
    // definition with two outputs: `robos` (case_state_words) and the reply to
    // «¿Y en qué ha quedado?» of 10g (case_state_reply).
    enum class CaseEnd : std::uint8_t {
        kOpen, kClaim, kClaimOutsiders, kClaimPart, kBack, kRecovered, kCeded, kCompensation, kFight, kFade, kOath,
        kShunning, kBreak, kSettled, kLetBe, kDropped, kDroppedCaught, kExpired, kOther,
        kRaided  // P1412: they went to their castro and it came back
    };
    struct CaseState {
        CaseEnd end = CaseEnd::kOpen;
        bool known = false;                          // the castro knows who (TheftCase::kKnown)
        std::uint8_t who = 0;                        // who they were (known, or the accused who ceded)
        std::array<std::int32_t, food_code::kSpecies> lo{};  // {lo}: what came back, or what was taken
        std::array<std::int32_t, food_code::kSpecies> stolen{};
        bool back_part = false;                      // `lo` is what came back, fewer than were taken
        std::int32_t hurt = 0;                       // P1600: ours wounded in the case (its chase or raid), alive
        std::vector<PersonId> dead;                  // ... and ours dead of a wound of the case
    };
    // P1600 (Iria §21.32): « (volvieron 2 heridos); murió Cloutius» of an ended case (empty: none).
    std::string case_toll_words(const CaseState& st) const;
    // P1596 (ADR 0063 §21.31.2, Iria §21.32): the relation with a neighbour in words (its
    // distrust against the data's thresholds, and a revenge open); `why`, with its latest
    // cause and when it passes.
    std::string relation_words(std::uint8_t neighbour, bool why) const;
    // P1623: the latest cause of a neighbour's distrust, one definition (empty: none to tell).
    std::string relation_cause(std::uint8_t neighbour) const;
    std::string case_end_words(const TheftCase& k, const CaseState& st) const;
    // P1595 (Iria §21.32): up to `most` names, then « y otros {m}» (`others`) or « y {m} más».
    std::string some_names(const std::vector<PersonId>& ids, std::size_t most, bool others) const;
    CaseState case_state(const TheftCase& k, const ConflictSystem& cs, const World& w) const;
    std::string case_state_reply(const LifeSystem::TalkLine& line, const TheftCase& k, const ConflictSystem& cs, const World& w) const;
    // P1477: the case of a 10g line, when the castro knows today who it was (nullptr otherwise).
    const TheftCase* known_line_case(const LifeSystem::TalkLine& line) const;
    void show_thefts(std::ostream& out) const;
    std::string theft_paths_words() const;  // P1475 (Iria §21.19.1): the three ways to find out who it was
    void theft_help(std::ostream& out) const;  // «ayuda robos»
    // Colocar (sites_text.cpp): the orders sent today of kind 404 (work, solar), the card in the
    // report, «sitios [<casa>] [<n.º>]», «sitio <casa> <n.º>», «ayuda sitios» and the stop of
    // «seguir hasta aviso» (a hut opened today after the year 1).
    bool sites_on() const noexcept;
    std::vector<std::pair<WorkId, std::size_t>> sites_sent() const;
    void show_site_card(std::ostream& out) const;
    void show_sites(std::span<const std::string_view> words, std::ostream& out) const;
    void site_command(std::span<const std::string_view> words, std::ostream& out);
    void sites_help(std::ostream& out) const;
    std::vector<Warning> site_warnings() const;
    std::string site_house_words(PersonId house) const;  // «Casa de Boutia»
    bool wound_infected(PersonId id, std::int64_t day, const ConflictSystem* source) const;
    std::string violent_death_line(const Event& death) const;
    std::vector<std::pair<std::int64_t, std::string>> stance_cost_lines(std::int64_t from, std::int64_t to) const;
    std::string watch_cost_note(std::int64_t day) const;
    static std::string days_words(std::int64_t n);
    std::string stance_words(std::uint8_t pending) const;
    std::string not_party_words(PersonId id) const;
    std::string war_order_words(const Order& o) const;
    std::string war_order_line(const Event& event) const;
    bool followed() const;  // «Te siguen» or more: a role without an errand
    std::string role_no_words(PersonId id, std::uint8_t answer) const;
    // postura, perseguir, encuentro, plan, papel.
    void war_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    void show_plan(std::ostream& out) const;
    void war_test_view(std::ostream& out) const;
    std::string sequel_words(PersonId id) const;  // «cojea», «mano torpe»... for «gente»
    // Una vida (§16.2.4): the agenda's «perseguir», whether the led person goes
    // with tomorrow's party in `slot` (the world's chase of tonight) and the
    // morning's line that says so.
    std::uint8_t chase_activity() const;
    bool in_party(std::size_t slot) const;
    std::string party_dawn_line() const;
    std::string theft_dawn_line() const;  // Iria §19.4.1: the theft nobody heard, at dawn in Una vida
    // P1100 (P1183; Iria §20.11.10): in Una vida, the theft whose party the
    // person you live leads, while it can still be decided: at night a theft
    // heard (from the copy of the day lived), at dawn one nobody heard or
    // whose night was not seen (from the real world). Its orders 802 and 803
    // go with her decisions, for the day of the party.
    struct LeadStop {
        const Chase* chase = nullptr;
        const World* world = nullptr;
        const ConflictSystem* conflicts = nullptr;
        const AgendaSystem* agenda = nullptr;
        std::int64_t order_day = 0;
        bool night = false;
    };
    LeadStop lead_stop() const;
    void show_lead_stop(std::ostream& out);
    void lead_stop_text(const LeadStop& s, std::ostream& out) const;  // its words (show_lead_stop also marks the night seen)
    // perseguir and encuentro in Una vida.
    void lead_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    // «dias»: tonight's theft in the real world has a party she leads.
    bool lead_stop_today() const;
    // E3, E8 of Uxía's QA 2: the cut of «dias» at that dawn, and «perseguir · encuentro · » for the prompt while she can decide.
    std::string lead_cut_words() const;
    std::string lead_prompt() const;
    std::string slot_place_words(PersonId id, std::size_t slot, const SlotPlan& plan) const;  // E17
    static std::int32_t ya_count(const World& w, const ConflictSystem& cs, const Chase& c);  // P1189
    std::string gather_hint(std::int32_t m, bool you) const;
    std::string gather_answer(std::int32_t n, std::int32_t m, std::uint8_t delay, std::uint8_t neighbour, bool you) const;
    // P1191: the relay of a life (modos-de-juego.md §5.8); relay_ are the cards to choose from (empty: as always).
    void life_relay(std::ostream& out, PersonId gone, const std::vector<PersonId>& housemates);
    std::string relay_kin(PersonId gone, PersonId heir, bool house) const;
    std::vector<PersonId> relay_;
    std::uint8_t relay_circle_ = 0;  // the circle of the last relay (0 children, 1 house, 2 blood, 3 nobody; VM2)
    std::string party_night_line() const;  // E9: she goes with a party she does not lead, said that night
    static void merge_claim_lines(std::vector<std::string>& lines);  // E17: the claim said once
    // The chase of the real world as her decisions of today leave it (a 802
    // said at dawn in Una vida, P1100); the same chase without them.
    Chase decided_chase(const Chase& c) const;
    std::int64_t lead_night_seen_ = -1;  // the night of a theft heard whose stop was shown (derived, not saved)
    std::string commanded_line(const Event& answer) const;
    std::string refusal_options(PersonId id, std::uint8_t errand, std::uint8_t place, std::int64_t days,
                                std::uint8_t reason) const;
    void impose_hint(const AssemblyDecision& decision, std::ostream& out) const;
    void command_order(const std::string& command, std::span<const std::string_view> words, std::ostream& out);
    // Prestige the pending orders 750 and 751 of tomorrow will spend, and
    // whether one of `kind` for `target` is already pending (P686).
    std::int32_t pending_command_spend() const;
    bool command_pending(std::uint32_t kind, std::uint32_t target) const;

    // The larder in sight (larder_text.cpp; E1 of the economy, ADR 0076):
    // «despensa» (the table), «despensa <casa>» (the house's card), «despensa
    // castro» (the commons and the week), the bar of the report and the
    // warnings of the parte, with the exact figures in --pruebas.
    void show_larder(std::span<const std::string_view> words, std::ostream& out) const;
    // Despensa v2, D0: «despensa exportar <archivo>», the larder of today as JSON (larder_export.cpp).
    void larder_export(std::span<const std::string_view> words, std::ostream& out) const;
    std::string larder_bar() const;
    std::vector<std::pair<std::int64_t, std::string>> larder_lines(std::int64_t from, std::int64_t to) const;
    // The same with the house each line is about (P1297; kNobody, the castro's); the houses with the
    // same warning the same day go in one line (P1298).
    struct LarderNews {
        std::int64_t day = 0;
        std::string text;
        PersonId house = kNobody;
        // P1643: the group that joins it (news_group::kScarceShort, kSeedShort; 0 none), the houses
        // it already joins, what it says of the harvest or the crops and the crops' mask.
        std::uint8_t group = 0;
        std::vector<PersonId> houses{};
        std::string words{};
        std::uint32_t variant = 0;
    };
    std::vector<LarderNews> larder_news(std::int64_t from, std::int64_t to) const;
    void larder_table(std::ostream& out) const;
    void larder_card(const LarderHouse& house, std::ostream& out) const;
    void larder_commons(std::ostream& out, bool food = true) const;
    std::string larder_commons_line(const LarderCastro& castro) const;
    std::string larder_house_name(const LarderHouse& house) const;
    // The house named at the head of `words` (the mesa and «cambiar»): the longest run of words
    // that spells larder_house_name («Reburrus, el de Caturo» is four words), or one word with
    // the number of a member. `used`, the words it took (0: none found).
    const LarderHouse* larder_house_words(std::span<const LarderHouse> houses, std::span<const std::string_view> words,
                                          std::size_t& used) const;
    // Calidad 0082 (P1292-P1296): one voice for «hasta cuándo llega». The
    // light of a house's food as the table sees it (with the house's trust),
    // and the verdict every screen says with it: it reaches the harvest, it
    // runs out on a day (red), it lives from day to day (almost nothing
    // stored, not red) or it runs out now.
    struct FoodVerdict {
        std::uint8_t colour = 3;   // larder_code::kRed... (kNoColour: none): the old light of `state`
        std::uint8_t state = 0;    // despensa v2: larder_code::kScarce... (kNoState: none)
        bool known = true;         // false: «¿SUFICIENTE?» (a range across two states)
        bool almost = false;       // «casi nada» stored (real kilos)
        bool still = false;        // P1440: the figures said already pass the word: «(aún …)» on the card
        bool reaches = true;       // P1535: LarderHouse::reaches_harvest (rule 2, «llega a la siega»)
        std::int64_t runs_out = -1;  // it does not reach: the world day it runs out (the amount over the arrow, P1296)
        bool tight = false;        // it does not reach, but that day falls after the harvest: «se acaba justo antes de la siega»
        std::string cell;          // the table's «Comida» cell, without the colour
        std::string covers;        // what keeps it going with almost nothing: «la leche», «la bellota»...
    };
    std::map<PersonId, std::int32_t> larder_trust() const;
    // `exact`: the figures of --pruebas or of Una vida. Despensa v2 (DV1): one
    // state for every screen, of the house's real kilos against its rayas in
    // the same kilos (P1211); `card` is kept for the callers and changes nothing.
    FoodVerdict food_verdict(const LarderHouse& house, std::int32_t trust, bool exact = false, bool card = false) const;
    // Despensa v2: the rayas C, J, M and S of a house's food in its real kilos (P1211).
    larder_rules::Lines food_lines_kg(const LarderHouse& house) const;
    std::string food_verdict_words(const FoodVerdict& verdict) const;  // «llega a la siega», «se acaba a mediados de mayo»...
    std::string harvest_words(std::int64_t day) const;                 // «la siega» or «la siega del año que viene» (P1295)
    bool larder_header(std::ostream& out) const;                        // the report's food line (P1292); false: no larder
    // The castro's row of the table and the bar (P1296): the food the houses
    // see in real kilos, their acorns, the arrow in the same kilos and the date.
    struct CastroFood {
        std::int64_t kg = 0;
        std::int64_t acorn_kg = 0;
        std::int64_t per_day = 0;
        bool arrow = false;
        std::int64_t runs_out = -1;
        bool reaches = true;
        std::string counts_on;  // «lo sembrado, la leche y la carne»: what the date counts on
    };
    CastroFood castro_food(const LarderCastro& castro) const;
    // The food of the castro's row of the table: the sum of what each house's cell
    // shows (seen with its trust), and whether every cell is exact (Iria, 23-12: the
    // card says the same kilos as the table).
    std::int64_t larder_seen_kg(bool& all_exact) const;
    // The seed of `crop` as the table sees it (P1363, P1370, P1402): the rounded kilos
    // with `trust` and the state of them; one definition for the table and the dump (DV1).
    struct SeedSeen {
        std::int64_t kg = 0;      // what is said («unos 70 kg»: 70)
        std::uint8_t state = 0;   // larder_code state of what is seen
        bool known = true;        // false: «?»
        std::string words;        // «unos 70 kg», «menos de 1 kg»
    };
    SeedSeen seed_seen(const LarderHouse& house, std::size_t crop, std::int32_t trust) const;
    // Despensa v2, D3-D4 (larder_text.cpp; despensa-v2.md §3-§5.1): «despensa»
    // as the cards of the castro, «despensa <categoría>», «grafica comida
    // [casa] [mes|estacion|anio] [sin-prevision] [por-persona|dias]» with the
    // month that comes, and «grafica castro [categoría] [periodo]».
    void larder_cards(std::ostream& out) const;
    bool larder_category(std::string_view word, std::ostream& out) const;  // false: not a category
    void larder_chart(std::span<const std::string_view> words, std::ostream& out) const;
    void larder_castro_chart(std::uint8_t category, std::int64_t from, const std::string& span_words, std::ostream& out) const;
    struct PointKg {
        std::int64_t grams = 0;  // the real kilos of «Comida» and the acorns, in grams
        std::int64_t kcal = 0;   // the kcal they stand for
    };
    PointKg point_kg(const LarderPoint& point) const;
    std::int64_t kg_by(std::int64_t kcal, const PointKg& factor) const;
    // D5: the kilos of today's point of a line (null: the castro's, the sum), the
    // factor every chart turns kcal into kilos with; and the trust of a house's chart.
    PointKg today_factor(const LarderLine* line) const;
    std::int32_t chart_trust(PersonId house) const;
    std::map<std::int64_t, std::vector<std::pair<const LarderLine*, const LarderPoint*>>> larder_points(std::int64_t from) const;

    // The herd (herd_text.cpp; P740-P746): «ganado», the line of «gente», the
    // test view, the parte of a slaughter day and the autumn assembly.
    void show_herd(std::ostream& out) const;
    void herd_castro_lines(const HerdView& v, std::ostream& out) const;
    void herd_house_line(const HerdView& v, const HerdView::House& h, std::ostream& out) const;
    std::string herd_people_line() const;
    std::string herd_house_heads(PersonId house) const;
    void herd_test_view(std::ostream& out) const;
    // One line for the castro's events (75 and 76 with subject 0) of a
    // slaughter day (0 if absent); short if it repeats last year's.
    std::string herd_day_line(std::int64_t day, std::int64_t kept, std::int64_t surplus) const;
    std::string herd_slaughter_line(const Event& event) const;  // P1302
    std::string herd_more_question() const;                     // P1302, the autumn assembly
    std::string herd_assembly_text() const;
    // What `heir` is to `dead` in a line of the herd (P743): «su hermana de padre»...
    std::string herd_kin(PersonId dead, PersonId heir) const;

    // The person mode (person_mode.cpp).
    bool execute_person(std::string_view command, std::span<const std::string_view> rest, std::ostream& out);
    void take_person(std::span<const std::string_view> words, std::ostream& out);  // llevar
    void release_person(std::ostream& out);                                         // soltar
    // Rebuilds the copy of the day being lived with the decisions so far
    // (World::load of the real world, the decisions as orders, one day).
    bool rebuild_copy();
    void show_slot(std::ostream& out);
    void show_night(std::ostream& out);
    void show_me(std::ostream& out);
    void show_home(std::ostream& out);
    // Adds a decision (replacing an earlier one of the same kind and slot or meal)
    // and rebuilds the copy; false (and why, in words) if the copy refused it.
    bool decide(const OrderRequest& request, std::ostream& out);
    // Closes the day: the decisions go to the queue, the world lives the day.
    void close_day(std::ostream& out, bool quiet);
    std::string slot_refusal_words(std::uint8_t why, std::uint8_t activity, std::uint8_t place) const;
    std::string rest_words(Fixed level, bool female) const;
    // The head of a person's house as the assembly and «gente» say it (QA 3 of 0050).
    PersonId house_head(PersonId member) const;
    // The hunger of the led person in words, from the first day (P473, provisional); empty if none.
    std::string hunger_words(bool female) const;
    // "Descansar, labrar, …" and "casa, castro, …" for the help and the errors (QA 4).
    std::string activity_list() const;
    std::string place_list() const;

    // M2 (talk_text.cpp): the chats with a topic in words, the answers and replies,
    // «responder» and «sabes».
    std::string talk_fill(const LifeSystem::TalkLine& line, std::string text) const;
    std::string talk_answer_words(const LifeSystem::TalkLine& line, std::size_t answer) const;
    std::uint8_t expected_task(std::size_t slot) const;  // P1224
    // TP1 (Iria, QA 4): whether a chat line speaks of who reads it in the third person, of who says it,
    // or of her own house as someone else's («la casa de Boutius» to one of Boutius's house).
    bool third_person_slip(const LifeSystem::TalkLine& line, const std::string& said, const std::string& answers) const;
    std::string talk_reply(const LifeSystem::TalkLine& line, std::size_t answer) const;
    std::string talk_words(const LifeSystem::TalkLine& line, std::size_t number, bool cuts) const;
    // P966, P976: the dawn lines of the day lived («Hoy te toca la siega, pero dijiste que irías a
    // ver a Condisa.» and the hint below it).
    std::vector<std::string> dawn_lines() const;
    // §12.13-§12.14 (visit_text.cpp): P978, a name as it is said, with whose it is when two
    // living people of the castro share it; the visit (P1046-P1050) and the work of another
    // house (P1051) in words; the request for food and its answers (P972).
    std::string said_name(PersonId id) const;
    std::string task_words(std::size_t act, std::int32_t month) const;     // Q12, §18.1-3: «el cuidado de…»
    std::string task_or_yours(std::size_t act, std::int32_t month) const;  // or «lo tuyo»
    std::uint8_t answer_role(const LifeSystem::TalkLine& line) const;  // P971: ajena, de_tu_casa, de_la_casa or none
    static std::string tidy_commas(std::string text);
    std::string visit_plan_line() const;
    std::vector<std::string> visit_evening_lines() const;
    std::string visit_thanks_words(const LifeSystem::Approach& a) const;
    std::string visit_state_words() const;  // --pruebas
    std::vector<std::string> work_no_task_lines() const;
    // QA 3 of M2 (§12.16): P1166, the cut before leaving for a visit (and its hint); P1164, P1167,
    // P1171, the lines of the night of a promise; P1175, the visit that comes to her house.
    std::vector<std::string> visit_leaving_lines() const;
    std::string promise_night_line(const Event& e) const;
    std::vector<std::string> visitor_lines() const;
    std::string food_answers_words() const;
    bool food_answer_command(std::size_t answer, std::ostream& out);
    // P971: the answers of a chat by who speaks; P975: «(dejarás …)» only in the list.
    std::string talk_answer_words(const LifeSystem::TalkLine& line, std::size_t answer, bool warning) const;
    std::string promise_warning(const LifeSystem::TalkLine& line, std::size_t answer) const;
    bool talk_command(std::span<const std::string_view> rest, std::ostream& out);
    bool answered(std::int64_t number, std::int64_t food) const;
    void show_known(std::ostream& out) const;
    std::string name_of(PersonId id) const;
    std::string plain_name(PersonId id) const;  // without the id
    std::string settlement_name(SettlementId id) const;
    std::string agenda_slot(PersonId id, std::size_t slot) const;

    GameOptions options_;
    World world_;
    const DemographySystem* demography_ = nullptr;
    const NamingSystem* naming_ = nullptr;
    const AgendaSystem* agenda_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;  // on in the player's castro (ADR 0043)
    const NeedsSystem* needs_ = nullptr;  // on in the player's castro (ADR 0047)
    const LifeSystem* life_ = nullptr;    // the way of playing (ADR 0053)
    const ZonesSystem* zones_ = nullptr;  // on from the first zone or errand order (ADR 0055)
    const PrestigeSystem* prestige_ = nullptr;  // the command of El común (ADR 0062)
    NeighbourSystem* neighbours_ = nullptr;        // on in galsim_texto since stage 4b (P684); off with --sin-vecinos; mutable only for «robo-forzado» (P1438)
    ConflictSystem* conflicts_ = nullptr;          // with the neighbours (ADR 0063 §11); mutable only for the tests' hooks
    mutable std::uint32_t neighbours_named_ = 0;    // QM21: neighbours already named with their castro on this screen
    MountainSystem* mountain_ = nullptr;           // the mountain that comes back (ADR 0075); mutable only for the --pruebas hooks (P1013)
    LarderSystem* larder_ = nullptr;               // the larder in sight (ADR 0076); only its derived memory changes
    const ArrivalsSystem* arrivals_ = nullptr;     // the people from outside (ADR 0091)
    WeddingsSystem* weddings_ = nullptr;  // mutable only for «boda-forzada» (--pruebas)     // the weddings with the neighbours of records (ADR 0094)
    std::optional<DeathCauseTable> causes_;  // P104; none: no cause is told
    std::optional<CardData> card_data_;  // ADR 0099: the cards' words (data/tarjetas.json)
    // ADR 0099: the cards chosen today (decided, or that opened others), by key; the key
    // carries the day, so yesterday's never match. Presentation only: not saved.
    std::vector<std::uint64_t> cards_done_;
    struct CardOpen {
        std::uint64_t key = 0;
        std::uint32_t arg = 0;  // what the option that opened it carries (the group of a work, the neighbour…)
    };
    std::vector<CardOpen> cards_open_;
    bool last_choice_ok_ = false;
    SettlementId mother_ = kNoSettlement;
    SettlementId castro_ = kNoSettlement;
    std::int64_t start_day_ = 0;
    std::uint32_t attempts_ = 0;
    std::string departure_history_;  // «Tras N años de historia de …» (constructor)
    std::string departure_rest_;     // «, N personas suben al cerro …; en … quedan N.»
    bool from_save_ = false;         // made by load(): no departure line
    std::int64_t reported_until_ = 0;  // last day whose events were reported
    std::vector<std::uint8_t> today_shown_;  // activities of the last report (empty: none yet)
    // DU12a (envelope version 6): the first day of the last report's news and the
    // table it compared «Hoy» with, so that a loaded game writes that report again.
    std::int64_t report_from_ = -1;
    std::vector<std::uint8_t> report_shown_before_;
    std::vector<ScriptedOrder> recorded_;
    bool record_failed_ = false;
    std::string loaded_from_;  // the save this game was loaded from (empty: a new game)

    // The person mode: the led person, the slot lived, the decisions of the day.
    PersonId led_ = kNobody;
    std::size_t slot_ = 0;
    // P1316: the day (of the day lived) «el castro viejo» was named «(Alto do Castro)» in a chat; -1 not yet.
    // Set while rendering (the first chat that says it), saved in the envelope (version 4).
    mutable std::int64_t old_castro_day_ = -1;
    mutable bool relation_hint_said_ = false;  // P1608: «(por qué: postura)» once in `robos` (not saved)
    // P1166: at the start of the evening of a visit, before leaving (the cut says where she goes;
    // the arrival comes with «seguir»; changing the slot then means she never left).
    bool visit_leaving_ = false;
    std::vector<OrderRequest> decisions_;
    bool watched_last_night_ = false;  // the led person stayed awake last night (not saved: only words)
    // The copy of the day (§11 c): a world with the same systems, loaded from
    // the real one, that lives the day ahead with the decisions so far.
    std::unique_ptr<World> copy_;
    CastroSetup copy_systems_;
    std::vector<std::byte> real_bytes_;   // World::save of the real world (cached for its day)
    std::int64_t real_bytes_day_ = -1;
    std::vector<PersonId> births_told_;   // P1286: babies whose birth the afternoon told (the night does not repeat «Nace …»)
    std::int64_t births_told_day_ = -1;
    std::int64_t larder_quiet_until_ = -1;  // the day of a load: the larder's lines start after it (Q9, Q10)
    std::size_t real_bytes_orders_ = 0;  // orders in the queue when real_bytes_ was taken (Q1)
    std::array<Fixed, 3> copy_levels_{};  // the led person's level at the start of each slot
    NeedsSystem::Exposure copy_exposure_{};
    std::size_t copy_events_from_ = 0;    // the copy's events of the day lived start here
    double view_seconds_ = 0;
    // The activities shown to her as expected today («Se espera de ti», the
    // warning of «dormir», «dejas …»): the night only calls left what is here (P591).
    std::vector<std::uint8_t> shown_expected_;
    std::int64_t door_seen_day_ = -1;  // D1: the day the evening at her mourning door was shown (derived, not saved)
    std::int64_t night_told_day_ = -1;
    std::int64_t sleep_warned_ = -1;  // day * 4 + slot of the last warning of «dormir» by day (P589)
    mutable Stats stats_;  // TP1 counts in the const words of a chat
    mutable PersonId speaker_ = kNobody;   // TP1: who says the chat being filled (said_name speaks from them)
    mutable PersonId listener_ = kNobody;  // TP1: ... and who hears it
    mutable bool phrase_fill_ = false;     // P1257: filling the words of the chat itself (the dowry's coletilla goes there only)
    // P1239: the last reply to 10h (its day, who said the chat, which one), never twice in a row (not saved);
    // P1242: the same for the drawn replies of topic 10 (0 10h, 1 A of 10c, 2 B, 3 C).
    struct TheftReply {
        std::int64_t day = -1;
        PersonId who = kNobody;
        std::size_t index = static_cast<std::size_t>(-1);
    };
    mutable std::array<TheftReply, 6> drawn_reply_{};  // 4 and 5: 10g (P1464)
    const std::vector<std::string>* dispute_answer_list(const LifeSystem::TalkLine& line) const;  // P1242
    const std::string& drawn_reply(std::size_t which, const std::vector<std::string>& replies, const LifeSystem::TalkLine& line,
                                   const World& w) const;
    std::vector<PartySeen> parties_;  // derived (note_parties): not saved
    ReportText last_report_;          // the C bridge (block 3): not saved
    std::uint64_t reports_ = 0;
    // Block 5: the last view of Una vida and the cut that led to it (not saved).
    void write_slot(std::ostream& out, ViewText& view);
    void write_night(std::ostream& out, ViewText& view);
    ViewText last_view_;
    std::uint64_t views_ = 0;
    bool view_cut_ = false;
    TimeCut view_why_;
    std::string view_cut_words_;
};

// «Te oyen», «Te escuchan», «Te siguen», «Mandas» (prestige_code ranks).
std::string rank_words(std::uint8_t rank);
std::string goal_name(std::uint8_t goal);  // goals_text.cpp (P1349)
// Why the rival voice speaks (event_kind::rival_code it rose with): the bar and the parte (QA 2, N1).
std::string rival_words(std::uint32_t cause);

// A task as the house names it («la siega», «la molienda»; talk_text.cpp, Q12 of QA 1 of M2), by
// activity id and month (0 = January); empty if not in the table.
std::string chore_words(std::string_view id, std::int32_t month);

// Words of an errand's or a field offer's reason (zone_code::k...).
std::string zone_reason_words(std::uint8_t reason, bool woman);
// The words of a "no" to an errand as the parte says them (out of season, in the kind's own words).
std::string errand_no_words(const ZonesData& d, std::uint8_t errand, std::uint8_t reason, bool woman);
// P1315: work said in jornadas, never in half-days (zones_text.cpp): «media jornada»,
// «una jornada y media», «4 jornadas»; from 10 jornadas, «unas N» with two significant figures.
std::string jornadas_words(std::int64_t halves);

// Lower case without accents, spaces and hyphens as '_' ("Río y fuente" ->
// "rio_y_fuente"): how the person mode and the zones match the player's words
// (person_mode.cpp).
std::string folded(std::string_view text);

// Spanish text of an order kind and of a rejection reason, for front-ends.
std::string order_kind_name(std::uint32_t kind);
std::string order_reason_text(std::uint32_t reason);

}  // namespace galsim::text
