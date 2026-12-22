#pragma once

// The command of El común: prestige, ranks and the rival voice (decision 0058
// §4, answer 27a; design modos-de-juego.md §4.10; provisional P444-P446 and
// P650-P655; ADR 0062).
//
// - Prestige: 0-100 per castro (the "voice that guides"), starting at
//   prestigio_inicial. When a season closes (the first day of the next one),
//   +prestigio_casa_bien for every house that is well (no hunger in the
//   season, under a roof, not loaded with more errands than the mean) and
//   -prestigio_casa_mal for every house that is badly off (hunger, without a
//   roof when winter closes, or loaded: >= encargos_casa_cargada errands and above the mean, P657).
// - Spending: whoever carries out the command records a kPrestigeSpent event
//   (subject = settlement, object = the person, order or thing, value =
//   prestige_value(amount, cause)) after checking can_spend(); this system
//   subtracts it in its own on_day the same day (it runs last). So nobody
//   writes in another system: the zones carry out "Mandar" an errand (order
//   750), the assembly "Imponer" a lost vote (751), and the conflicts will
//   carry out "Zanjar" (P597) the same way (cause kSettle).
// - Trust: the houses' trust is the assembly's (0028); this system keeps a
//   per-person offset (written in every member of the house, like the
//   assembly does) that the assembly adds to its own: +confianza_casa_bien /
//   -confianza_casa_mal at each close, -confianza_mandar for the house of
//   whoever is commanded, -confianza_imponer for each house that voted
//   against an imposed norm. Without this system on, every offset is 0 and
//   the assembly and the zones behave bit for bit as before.
// - Ranks: from the weighted mean trust of the houses (as in the vote), at
//   each close: Te oyen, Te escuchan (may command), Te siguen (may settle,
//   P597), Mandas (may impose).
// - Rival voice (P446, P689): after estaciones_voz_rival closes in a row in
//   "Te oyen", the head of the house with most weight in the assembly speaks
//   for the houses (event kRivalVoice); also after as many closes in a row
//   with a resentful house (trust below voz_rival_rencor), the head of the
//   heaviest of them, whatever the rank, with a warning at the first. It fades
//   after as many closes out of "Te oyen" and without resentful houses, or
//   when that person dies or leaves. While it speaks, every close records
//   that it goes on and how many calm closes already count (P702). Its effects in the assembly and the
//   errands wait for Roi's design (P655, P668).
// - The tyrant (P689): a house commanded in the season is not well at the
//   close (neutral; twice or more, badly off), and commanding also takes
//   confianza_mandar_parientes % of the house's loss from each kin house.
// - Every close records kSeasonClose and one kHouseSeason per house (P687).
//
// Off and stateless until enabled for a castro (FoundingOptions::prestige,
// on in the text game and in `galsim --agenda`; never in "Una vida"): worlds
// without command keep their hashes and saves without the block still load.
// Determinism: no draws; houses and people in id order; integers only.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaSystem;
class AssemblySystem;
class DemographySystem;
class FoodSystem;
class MountainSystem;

namespace prestige_code {
// Ranks (fixed: the text and the interface turn them into words).
inline constexpr std::uint8_t kHeard = 0;      // «Te oyen»
inline constexpr std::uint8_t kListened = 1;   // «Te escuchan»: may command an errand
inline constexpr std::uint8_t kFollowed = 2;   // «Te siguen»: may settle a conflict (P597)
inline constexpr std::uint8_t kCommand = 3;    // «Mandas»: may impose a lost vote
inline constexpr std::uint8_t kRanks = 4;
// Causes of a change of prestige (high half of the value of kPrestigeSpent and
// kPrestigeSeason). Fixed: only append.
inline constexpr std::uint32_t kHousesWell = 1;   // season close: houses well (object = how many)
inline constexpr std::uint32_t kHousesBad = 2;    // season close: houses badly off
inline constexpr std::uint32_t kCommanded = 3;    // an errand commanded (order 750)
inline constexpr std::uint32_t kImposed = 4;      // a lost vote imposed (order 751)
inline constexpr std::uint32_t kSettle = 5;       // a conflict settled ("Zanjar", P597; with C1)
// Causes of C1 + G1 (P662; ADR 0063), reserved: nothing records them yet.
inline constexpr std::uint32_t kMediate = 6;      // mediating: +4 if it works, -3 if it fails
inline constexpr std::uint32_t kDefence = 7;      // a defence won or cattle recovered: +5 to +15
inline constexpr std::uint32_t kFeast = 8;        // a feast to make peace ("convidar"): +4 to +8
inline constexpr std::uint32_t kOrderedDeath = 9; // a death caused by an order of yours: -5
inline constexpr std::uint32_t kEmptyWords = 10;  // empty words, or siding with who was wrong: -5
// The mountain (M1c, ADR 0075): a burn you ordered (720) escaped to what is
// not ours. Recorded by the mountain at the end of the day, after the
// prestige ran: the prestige applies it the next morning (and the trust of the
// house hurt, the event's object, with trust_cause::kFireOnYours).
inline constexpr std::uint32_t kBurnEscaped = 20;
// The economy (E2d, modos-de-juego §4.10.2 bis; ADR 0079). 12: sharing to a
// house in need on your errand (a gain: the event's amount is negative). 21
// and 22 move only the trust of the house in the event's object (amount 0):
// a loan you asked for that did not come back (trust cause 12) and a debt
// forgiven on your errand (trust cause 13). Recorded by the food when it
// applies the order (902, 900) or the debt falls due; the prestige applies
// them the same day.
inline constexpr std::uint32_t kShare = 12;
inline constexpr std::uint32_t kLoanUnpaid = 21;
inline constexpr std::uint32_t kForgiveAsked = 22;
// Opening the castro's reserve to a house (901): a spending like a command.
inline constexpr std::uint32_t kOpenReserve = 23;
// The economy at the close of a season (P671, modos-de-juego §4.10.2 bis;
// recorded by the prestige as kPrestigeSeason): 11 the houses that reach the
// winter with their food above lo justo (object = how many); 15 a house that
// spent reservas_acaparar_dias below lo justo while the castro could have
// covered it (one event a house, object = its head). 16, the hunger that
// could be avoided: a death by hunger with food in the castro for four weeks
// of its house (kPrestigeSpent recorded by the food, object = the dead), or
// entering the winter below lo justo without having proposed the reserve
// (106) or the ration (102) in the year (kPrestigeSeason, object 0).
inline constexpr std::uint32_t kWinterStores = 11;
inline constexpr std::uint32_t kHoarding = 15;
inline constexpr std::uint32_t kAvoidableHunger = 16;
// Causes with a slot in the first part of the saved account (a block of
// before carries these six only).
inline constexpr std::uint32_t kCauses = 6;
// Causes with a slot in the season's account (saved and hashed): 0 to 23; the
// slots from kCauses on go in the fourth part of the block (E2e).
inline constexpr std::uint32_t kAccountCauses = 24;
// How a house closed a season (kHouseSeason, P687, P689). Fixed.
inline constexpr std::uint32_t kVerdictWell = 0;
inline constexpr std::uint32_t kVerdictNeutral = 1;
inline constexpr std::uint32_t kVerdictBad = 2;
// Why (bits). Badly off: hunger, roofless when winter closes, loaded, commanded twice or more.
inline constexpr std::uint32_t kWhyHungry = 1U << 0;
inline constexpr std::uint32_t kWhyRoofWinter = 1U << 1;
inline constexpr std::uint32_t kWhyLoaded = 1U << 2;
inline constexpr std::uint32_t kWhyCommandedTwice = 1U << 3;
// Neither well nor badly off: still roofless, more errands than the mean, commanded once.
inline constexpr std::uint32_t kWhyRoofless = 1U << 4;
inline constexpr std::uint32_t kWhyAboveMean = 1U << 5;
inline constexpr std::uint32_t kWhyCommanded = 1U << 6;
}  // namespace prestige_code

// Named parameters of data/mando.json ("parametro"; kPrestigeParameters in
// prestige.cpp, PRESTIGE_PARAMETERS in tools/validar_datos.py).
struct PrestigeParams {
    std::int32_t initial = 30;
    std::int32_t house_well = 2;
    std::int32_t house_bad = 2;
    std::int32_t command_min = 5;
    std::int32_t command_max = 15;
    std::int32_t command_strong = 3;
    std::int32_t impose_min = 20;
    std::int32_t impose_max = 40;
    std::int32_t rank_listened = 30;
    std::int32_t rank_followed = 55;
    std::int32_t rank_command = 75;
    std::int32_t trust_well = 1;
    std::int32_t trust_bad = 2;
    std::int32_t trust_command = 3;
    std::int32_t trust_impose = 5;
    std::int32_t rival_seasons = 2;
    std::int32_t loaded_errands = 2;
    std::int32_t trust_command_kin = 50;  // % of the commanded house's loss for each kin house (P689)
    std::int32_t passive_cap = 60;        // techo_pasivo: houses well raise it only up to here (P1303)
    std::int32_t rival_resentment = 30;   // a house below this trust is resentful (P689)
    // The economy (P671; E2e): causes 11, 15 and 16.
    std::int32_t stores_house = 1;        // reservas_casa: a house above lo justo when the autumn closes
    std::int32_t stores_margin = 1;       // reservas_margen: one more above its margin
    std::int32_t stores_cap = 12;         // reservas_tope: at most, a year
    std::int32_t hoard = 3;               // acaparar: a house left below lo justo while it could be covered
    std::int32_t hoard_days = 14;         // acaparar_dias: days of the season below lo justo
    std::int32_t hoard_cap = 9;           // acaparar_tope: at most, a season
    std::int32_t avoidable_death = 8;     // hambre_evitable: a death by hunger that could be avoided
    std::int32_t unforeseen_winter = 5;   // invierno_sin_prever: below lo justo, without proposing 106 or 102
};

struct PrestigeData {
    PrestigeParams params;
    std::uint64_t fingerprint = 0;  // of the file's values: a save refuses other data
};

struct PrestigeLoadResult {
    std::optional<PrestigeData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/mando.json. Mirrors tools/validar_datos.py: every
// named parameter once, an integer in its range, min <= max for the prices
// and the rank thresholds in increasing order.
PrestigeLoadResult prestige_from_json(const json::Value& document);
PrestigeLoadResult load_prestige(const std::string& path);

// The command of one castro.
struct CastroPrestige {
    SettlementId id = kNoSettlement;
    std::int32_t prestige = 0;
    std::uint8_t rank = prestige_code::kListened;
    std::int32_t mean_trust = 0;      // at the last close (or at enabling)
    std::int32_t season = -1;         // year * 4 + season index of the open season
    std::int32_t heard_closes = 0;    // closes in a row in "Te oyen"
    std::int32_t other_closes = 0;    // closes in a row out of "Te oyen"
    std::int32_t resent_closes = 0;   // closes in a row with a resentful house (P689)
    std::int32_t calm_closes = 0;     // closes in a row out of "Te oyen" and without resentful houses (the rival fades)
    PersonId rival = kNobody;         // the rival voice, if any
    std::uint8_t rival_cause = 0;     // event_kind::rival_code it rose with (kRisesHeard or kRisesResentful; 0 without a rival)
    std::int64_t spent_day = -1;      // last day whose spending was subtracted
    std::int64_t enabled_day = 0;     // the rank does not go up in the first year (P652)
    // The account of the open season and of the last closed one, by cause.
    std::array<std::int32_t, prestige_code::kAccountCauses> account{};
    std::array<std::int32_t, prestige_code::kAccountCauses> last_account{};
    std::int32_t last_well = 0;       // houses well and badly off at the last close
    std::int32_t last_bad = 0;
    std::int64_t commands = 0;        // since enabled: errands commanded, votes imposed, spent in all
    std::int64_t impositions = 0;
    std::int64_t spent = 0;
    friend bool operator==(const CastroPrestige&, const CastroPrestige&) = default;
};

// How a house stands in a season (P687): what the close counts. trust is the
// house's trust in the player (the vote's, with the command's offset).
struct HouseSeasonView {
    PersonId house = kNobody;
    PersonId head = kNobody;
    std::uint32_t verdict = prestige_code::kVerdictWell;
    std::uint32_t why = 0;  // prestige_code::kWhy... bits
    std::int32_t trust = 0;
    std::int32_t base_trust = 0;
    std::int64_t errands = 0;    // accepted or commanded this season
    std::int32_t commanded = 0;  // commanded this season
    Fixed weight;
};

class PrestigeSystem final : public System {
public:
    PrestigeSystem(PrestigeData data, const AgendaSystem* agenda, const DemographySystem* demography,
                   const AssemblySystem* assembly);

    std::string_view name() const noexcept override { return "prestige"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return !castros_.empty(); }

    void set_food(const FoodSystem* food) noexcept { food_ = food; }
    // The mountain (owned by the same world, may be null; M1c, ADR 0075): the
    // burns you ordered that escaped (event 48 with kBurnEscaped, recorded at
    // the end of the day, after the prestige) are applied the next morning,
    // with confianza_escape of monte.json to each house hurt.
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }

    // Switches the command on for a castro (the rank from today's trust, the
    // prestige at prestigio_inicial). False if already on or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept { return castro(settlement) != nullptr; }
    const CastroPrestige* castro(SettlementId id) const noexcept;
    // Test hook (unit tests only, P658): puts an enabled castro in `rank` with
    // `prestige` (clamped 0-100) until the next close moves the rank again.
    // It changes saved state like any order would; never used by a game.
    bool set_test_rank(SettlementId settlement, std::uint8_t rank, std::int32_t prestige) noexcept;

    // ---- read by whoever spends (zones, assembly; the conflicts with C1)
    // Prestige that can still be spent today: what there is minus what was
    // already recorded today and not yet subtracted. 0 without command.
    std::int32_t available(const World& world, SettlementId settlement) const noexcept;
    std::uint8_t rank(SettlementId settlement) const noexcept;
    // Whether `amount` can be spent today with at least `min_rank`:
    // order_reason::kNone, or kNotPossible (rank too low, not enough prestige,
    // no command in the castro).
    std::uint32_t can_spend(const World& world, SettlementId settlement, std::int32_t amount,
                            std::uint8_t min_rank) const noexcept;
    // The price of commanding an errand that `person` refused with `reason`
    // (zone_code): mandar_min + (100 - trust) x (mandar_max - mandar_min) / 100,
    // plus mandar_razon_fuerte for a strong reason (enough given, the
    // harvest), up to mandar_max. -1 if that "no" cannot be commanded (in bed,
    // a baby, too young or old, already out...: P651).
    std::int32_t command_price(const World& world, PersonId person, std::uint8_t reason) const;
    static bool commandable(std::uint8_t reason) noexcept;
    // The price of imposing a lost vote with `against` (0-1) of the weight
    // against: imponer_min + against x (imponer_max - imponer_min).
    std::int32_t impose_price(Fixed against) const noexcept;

    // ---- read by the assembly (its trust is base + this offset, clamped 0-100)
    std::int32_t trust_offset(PersonId id) const noexcept {
        return id >= 1 && id <= offsets_.size() ? offsets_[id - 1] : 0;
    }

    // The houses of the player's castro as the close of `season` (a Season
    // index) would count them today: well, neutral or badly off and why (the
    // close of the open season and the text's test view use it). Read only.
    std::vector<HouseSeasonView> season_houses(const World& world, SettlementId settlement, std::int32_t season) const;
    // The open season's index of a castro (-1 without command).
    std::int32_t open_season(SettlementId settlement) const noexcept {
        const CastroPrestige* c = castro(settlement);
        return c != nullptr ? c->season : -1;
    }

    // The rank of a mean trust (the thresholds of data).
    std::uint8_t rank_of(std::int32_t mean_trust) const noexcept;
    const PrestigeData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    struct PersonSeason {
        std::uint8_t hungry = 0;   // went hungry this season (weekly sample)
        std::uint16_t errands = 0; // errands accepted or commanded this season
        std::uint8_t commanded = 0; // errands commanded this season
        // E2e (cause 15): days of this season the house was below lo justo
        // while the castro could have covered it (weekly look, 7 a look).
        std::uint8_t short_days = 0;
        bool old_part_empty() const noexcept { return hungry == 0 && errands == 0 && commanded == 0; }
        friend bool operator==(const PersonSeason&, const PersonSeason&) = default;
    };
    CastroPrestige* castro_mut(SettlementId id) noexcept;
    void apply_today(World& world);
    void close_season(World& world, CastroPrestige& c, std::int32_t closed_season);
    // E2e: the economy at the close (causes 11, 15 and 16), recorded as
    // kPrestigeSeason; returns the prestige it changes. `base` is the
    // prestige after the houses of the close: the stores (11) come alone and
    // raise it only up to techo_pasivo, as the houses well (P1303).
    std::int32_t close_economy(World& world, CastroPrestige& c, std::int32_t closed_season,
                               const std::vector<HouseSeasonView>& closes, const std::vector<PersonId>& houses,
                               std::int32_t base);
    void change_house_trust(World& world, std::span<const PersonId> houses, PersonId house, PersonId head,
                            std::int32_t base, std::int32_t delta, std::uint32_t cause);
    std::int32_t mean_trust(const World& world, SettlementId settlement) const;
    PersonSeason& person(PersonId id);

    PrestigeData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    std::vector<CastroPrestige> castros_;  // sorted by id
    std::vector<std::int32_t> offsets_;    // index = PersonId - 1 (trust offset)
    std::vector<PersonSeason> season_;     // index = PersonId - 1
};

}  // namespace galsim
