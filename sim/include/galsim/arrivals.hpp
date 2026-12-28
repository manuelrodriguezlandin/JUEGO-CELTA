#pragma once

// The people from outside (decision 0087 §1, 49 b; design
// docs/diseno/gente-de-fuera.md, P1554-P1579; ADR 0091).
//
// Now and then someone of a neighbouring castro asks to stay in the player's
// castro. The push is their castro's (hunger, a house ruined by a theft
// between neighbours or by a fire of the mountain, a quarrel inside it); the
// choice of coming here is ours (kinship, fame, food, concord): a draw per
// neighbour on the first day of each month, with its own stream (tag ARRV).
// Alto do Castro is simulated person by person: its real people move here
// with World::move_person (move_reason::kArrival, back with kReturn). The
// others are records: their people are new (World::add_founder, then a move
// from nowhere), without kin here, and when they go back they leave the
// simulated world (World::leave_world; the demography lets them be).
//
// Whoever arrives sleeps and eats as a guest in a house (the house of their
// nearest kin here, or the one that takes a guest in): the provisional
// households read lodgers() (through the demography, which every caller
// passes) and join the guests to their host's house. The next assembly that
// leaves them 15 days votes «darle sitio» (proposal 116) without the player
// unless the player spoke (order 940): AssemblySystem::vote_take_in, with the
// reasons of §4.2 (take_in_points) on the houses of that day. Yes: they stay
// (a person alone or a mother with children stays lodged in that house; a
// couple or a whole house becomes its own house). No: they go the next day.
//
// An orphan of Alto do Castro whose nearest kin heading a house lives here
// comes with them without any vote (0018 §9; move_reason::kOrphan).
//
// Whoever came is «de fuera» (no vote in the assembly in their first year:
// AssemblySystem::head_of skips them) until 3 years have passed, they pair
// with someone of here or they came under 7.
//
// Everything that adds or moves people happens in on_dawn (before the
// demography, the naming and the food run that day, so they track, name and
// feed the newcomers the same day as anyone who arrives). Nobody writes in
// another system: the food reads brought_days() (what they bring), the
// demography arriving_partner() and away(), the neighbours the events of the
// day (their size, distrust and kinship), the prestige its causes of today.
//
// Off and stateless until enabled (FoundingOptions::arrivals): worlds without
// it keep their hashes. Registered the very last (saves are positional).
// Determinism: integers and Fixed; draws from World::stream keyed by
// (purpose, neighbour or arrival, day); people and houses in id order.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaSystem;
class WeddingsSystem;
class AssemblySystem;
class DemographySystem;
class FoodSystem;
class LifeSystem;
class NeighbourSystem;
class PrestigeSystem;

// Fixed codes (events, saves, data). Only append.
namespace arrival_code {
// Causes (llegadas.json "causa").
inline constexpr std::uint8_t kHunger = 0;      // hambre
inline constexpr std::uint8_t kRuinedTheft = 1; // arruinada, por un robo
inline constexpr std::uint8_t kRuinedFire = 2;  // arruinada, por el fuego del monte
inline constexpr std::uint8_t kDispute = 3;     // pleito de dentro (H1 a)
inline constexpr std::uint8_t kKin = 4;         // parentesco
inline constexpr std::uint8_t kNone = 5;        // busca sitio (sin causa sabida)
inline constexpr std::uint8_t kOrphan = 6;      // huérfano (never voted)
inline constexpr std::uint8_t kCauses = 7;
// The group (llegadas.json "grupo").
inline constexpr std::uint8_t kAlone = 0;   // una persona sola
inline constexpr std::uint8_t kCouple = 1;  // una pareja (con críos pequeños o sin ellos)
inline constexpr std::uint8_t kMother = 2;  // una madre con críos
inline constexpr std::uint8_t kHouse = 3;   // una casa entera (4 o más)
inline constexpr std::uint8_t kGroups = 4;
inline constexpr std::uint8_t kOrphans = 4; // el huérfano y sus hermanos
// Where an arrival stands.
inline constexpr std::uint8_t kWaiting = 0;  // a guest until the assembly
inline constexpr std::uint8_t kStays = 1;    // the assembly gave them a place (or an orphan)
inline constexpr std::uint8_t kLeaving = 2;  // the assembly said no: they go tomorrow at dawn
inline constexpr std::uint8_t kGone = 3;     // left without a place
inline constexpr std::uint8_t kEarly = 4;    // left before the assembly (every house short)
inline constexpr std::uint8_t kBack = 5;     // came by hunger and went back to their castro
// The player's word on a 116 (order 940 p1).
inline constexpr std::uint8_t kStanceNone = 0;
inline constexpr std::uint8_t kStanceFor = 1;
inline constexpr std::uint8_t kStanceAgainst = 2;
// The reasons of a house's vote on a 116 (§4.2; ShownReason::reason of its
// decision, from kFirstReason; the phrases are llegadas.json "razon").
inline constexpr std::uint8_t kFirstReason = 32;
inline constexpr std::uint8_t kReasonHost = 0;       // the house that takes them in
inline constexpr std::uint8_t kReasonKin = 1;        // kin of whoever comes, or of the host in the first degree
inline constexpr std::uint8_t kReasonLarder = 2;     // its food (which = the state, larder_code::kScarce..kSpare)
inline constexpr std::uint8_t kReasonArms = 3;       // the castro needs arms
inline constexpr std::uint8_t kReasonCharacter = 4;  // the head's generosity (which: assembly_code::kGenerous/kJealous)
inline constexpr std::uint8_t kReasonCause = 5;      // hunger with kin here (+), a quarrel behind (-)
inline constexpr std::uint8_t kReasonDistrust = 6;   // distrust of their castro
inline constexpr std::uint8_t kReasonMany = 7;       // 4 or more
inline constexpr std::uint8_t kReasons = 8;
// Event values: the outcome of kArrivalDecided (161).
inline constexpr std::uint8_t kDecidedYes = 1;
inline constexpr std::uint8_t kDecidedNo = 2;
inline constexpr std::uint8_t kDecidedEarly = 3;  // goes before the assembly (P1575: no house left)
inline constexpr std::uint8_t kDecidedMoved = 4;  // passes to another house (P1575, H5)
// kArrivalLeft (162): why.
inline constexpr std::uint8_t kLeftNoPlace = 1;
inline constexpr std::uint8_t kLeftEarly = 2;
inline constexpr std::uint8_t kLeftBack = 3;  // back to their castro when the hunger is over
// kArrivalLocal (163): why.
inline constexpr std::uint8_t kLocalYears = 1;
inline constexpr std::uint8_t kLocalUnion = 2;
// The motive of «Busca dónde quedarse» (P1688, P1741; ArrivalsSystem::motive).
inline constexpr std::uint8_t kMotiveNone = 0;      // «Busca dónde quedarse.»
inline constexpr std::uint8_t kMotiveWidowed = 1;   // «Se quedó viuda y allí no tiene casa.»
inline constexpr std::uint8_t kMotiveSiblings = 2;  // «Son muchos hermanos y allí no hay tierra para todos.»
inline constexpr std::uint8_t kMotiveNobody = 3;    // «Ya no le queda nadie allí.»
inline constexpr std::uint8_t kMotivePair = 4;      // «Allí no hay tierra para una casa más.» (P1762, of records only)
inline constexpr std::uint8_t kMotives = 5;
}  // namespace arrival_code

// Packs of the event values (event_kinds.hpp 160-164).
namespace arrival_value {
// kArrival: number | origin << 16 | cause << 24 | group << 32 | people << 40 | blood << 48.
constexpr std::int64_t arrival(std::uint32_t number, std::uint8_t origin, std::uint8_t cause, std::uint8_t group,
                               std::uint8_t people, bool blood) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{number & 0xFFFFU} | std::uint64_t{origin} << 16 |
                                     std::uint64_t{cause} << 24 | std::uint64_t{group} << 32 |
                                     std::uint64_t{people} << 40 | std::uint64_t{blood ? 1U : 0U} << 48);
}
constexpr std::uint32_t number_of(std::int64_t v) noexcept { return static_cast<std::uint32_t>(v & 0xFFFF); }
constexpr std::uint8_t origin_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr std::uint8_t cause_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 24) & 0xFF); }
constexpr std::uint8_t group_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 32) & 0xFF); }
constexpr std::uint8_t people_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 40) & 0xFF); }
constexpr bool blood_of(std::int64_t v) noexcept { return ((v >> 48) & 1) != 0; }
// kArrivalDecided, kArrivalLeft, kArrivalLocal: number | what << 16 | origin << 24 | distrust << 32 |
// kinship << 40 | people << 48.
constexpr std::int64_t outcome(std::uint32_t number, std::uint8_t what, std::uint8_t origin, std::uint8_t distrust = 0,
                               std::uint8_t kinship = 0, std::uint8_t people = 0) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{number & 0xFFFFU} | std::uint64_t{what} << 16 |
                                     std::uint64_t{origin} << 24 | std::uint64_t{distrust} << 32 |
                                     std::uint64_t{kinship} << 40 | std::uint64_t{people} << 48);
}
constexpr std::uint8_t left_people_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 48) & 0xFF); }
constexpr std::uint8_t what_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr std::uint8_t distrust_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 32) & 0xFF); }
constexpr std::uint8_t kinship_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 40) & 0xFF); }
// kArrivalProvision (P1658): number | days of their food given (what they
// brought and is left, and the gift; capped 255) << 16 | reaches the harvest
// << 24 | some seed << 25 | the gift alone, in days (capped 255) << 32.
constexpr std::int64_t provision(std::uint32_t number, std::int64_t days, bool full, bool seed, std::int64_t gift_days) noexcept {
    const auto cap = [](std::int64_t d) { return static_cast<std::uint64_t>(d < 0 ? 0 : d > 255 ? 255 : d); };
    return static_cast<std::int64_t>(std::uint64_t{number & 0xFFFFU} | cap(days) << 16 | std::uint64_t{full ? 1U : 0U} << 24 |
                                     std::uint64_t{seed ? 1U : 0U} << 25 | cap(gift_days) << 32);
}
constexpr std::uint8_t provision_days_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr bool provision_full_of(std::int64_t v) noexcept { return ((v >> 24) & 1) != 0; }
constexpr bool provision_seed_of(std::int64_t v) noexcept { return ((v >> 25) & 1) != 0; }
constexpr std::uint8_t provision_gift_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 32) & 0xFF); }
}  // namespace arrival_value

// Named parameters (kArrivalParameters in arrivals.cpp, ARRIVAL_PARAMETERS in
// tools/validar_datos.py).
struct ArrivalParams {
    Fixed leave_base;          // llegada_salida_base: leavings a year per 50 people
    Fixed push_hunger;         // llegada_empuje_hambre
    Fixed push_ruined;         // llegada_empuje_arruinada
    Fixed dispute_base;        // llegada_pleito_base
    Fixed dispute_blood;       // llegada_pleito_sangre
    Fixed share_kinship;       // llegada_cuota_parentesco (x kinship / 100)
    Fixed share_min;           // llegada_cuota_min
    Fixed share_max;           // llegada_cuota_max
    Fixed share_fame_high;     // llegada_cuota_fama_alta
    Fixed share_fame_low;      // llegada_cuota_fama_baja
    std::array<Fixed, 5> share_food{};    // llegada_cuota_comida_escasez .. _sobra (by state - 1)
    std::array<Fixed, 3> share_concord{}; // llegada_cuota_concordia_buena, _tensa, _mala
    Fixed share_our_raid;      // llegada_cuota_robo_nuestro
    std::int32_t our_raid_days = 365;     // llegada_cuota_robo_nuestro_dias
    std::int32_t ruined_days = 365;       // llegada_arruinada_dias
    std::int32_t cap_year = 2;            // llegada_tope_anio
    std::int32_t house_years = 5;         // llegada_casa_anios
    std::int32_t vote_min_days = 15;      // llegada_votar_min_dias
    std::int32_t scarce_days = 30;        // llegada_escasez_dias: C of the core's food state
    std::int32_t kin_total = 4;           // llegada_pariente_suma: up_a + up_b of «kin here»
    std::int32_t kin_age_min = 30;        // llegada_parentesco_edad: the cause «parentesco» (Alto do Castro)
    std::int32_t alone_age_min = 16;      // llegada_sola_edad_min
    std::int32_t alone_age_max = 45;      // llegada_sola_edad_max
    Fixed dispute_man;                    // llegada_pleito_hombre: a man alone, for a quarrel
    // Ages of the people of a castro of records (§3.5; years).
    std::int32_t couple_age_min = 18;     // llegada_pareja_edad_min (her age)
    std::int32_t couple_age_max = 40;     // llegada_pareja_edad_max
    std::int32_t couple_gap_max = 8;      // llegada_pareja_diferencia_max (he is older by 0 to this)
    std::int32_t mother_age_min = 22;     // llegada_madre_edad_min
    std::int32_t mother_age_max = 40;     // llegada_madre_edad_max
    std::int32_t house_age_min = 30;      // llegada_casa_edad_min (her age)
    std::int32_t house_age_max = 45;      // llegada_casa_edad_max
    std::int32_t elder_age_min = 55;      // llegada_viejo_edad_min (his mother)
    std::int32_t elder_age_max = 65;      // llegada_viejo_edad_max
    std::int32_t child_age_max = 12;      // llegada_crio_edad_max
    std::int32_t mother_gap_min = 18;     // llegada_madre_hijo_min: a mother is this much older than her children at least
    Fixed take_in_scale;                  // acoger_escala: posture = points x scale
    std::array<std::int32_t, arrival_code::kReasons> points{};  // acoger_puntos_*: the size of each reason (not the larder's)
    std::int32_t dispute_points = 2;      // acoger_puntos_causa_pleito (the cause's «against»)
    std::array<std::int32_t, 5> larder_points{};                 // acoger_puntos_despensa_escasez .. _sobra
    std::int32_t arms_people = 40;        // acoger_brazos_personas
    std::int32_t distrust_line = 50;      // acoger_recelo_umbral
    std::int32_t many_people = 4;         // acoger_muchos
    Fixed claim_dispute;                  // acoger_reclama_pleito
    std::int32_t distrust_yes_blood = 5;  // acoger_recelo
    std::int32_t distrust_no = 5;         // rechazar_recelo (with the player against)
    std::int32_t distrust_no_alone = 3;   // rechazar_recelo_sin_jugador
    std::int32_t prestige_yes = 2;        // acoger_prestigio
    std::int32_t prestige_no = 2;         // rechazar_prestigio
    std::int32_t trust_yes = 2;           // acoger_confianza
    std::int32_t trust_no = 2;            // rechazar_confianza
    std::int32_t local_years = 3;         // de_aqui_anios
    std::int32_t local_age = 7;           // de_aqui_edad
    std::int32_t back_hunger = 30;        // vuelta_hambre
    Fixed back_chance;                    // vuelta_prob
    std::int32_t back_month = 9;          // vuelta_mes: the first day of this month, after the harvest
    std::int32_t place_food_days = 90;    // sitio_comida_dias_max: the most the host gives a new house (P1658)
};

// Words of a neighbour in the phrases (Iria §15: «de abajo», «abajo»).
struct ArrivalPlace {
    std::string from;  // {de_donde}
    std::string to;    // {a_donde}
};

// A phrase of a reason of the vote (§15.1).
struct ArrivalReasonPhrase {
    std::uint8_t reason = 0;
    std::int8_t which = -1;  // -1 any
    std::int8_t sign = 0;
    std::string text;
};

struct ArrivalData {
    ArrivalParams params;
    // Shares of each group by cause (percent, summing to 100): [cause][group].
    std::array<std::array<std::int32_t, arrival_code::kGroups>, arrival_code::kCauses> groups{};
    // Days of food a person brings, by cause.
    std::array<std::int32_t, arrival_code::kCauses> brings_days{};
    std::array<ArrivalPlace, neighbour_code::kCount> places{};
    std::vector<ArrivalReasonPhrase> phrases;
    // P1741: the motive told by whoever comes from a castro of records
    // (llegadas.json "llegada_motivo_registro"): the weights by motive code
    // (kMotiveNone is «Busca dónde quedarse») and the ages each one fits.
    struct RecordMotive {
        std::array<std::int32_t, arrival_code::kMotives> weights{};
        std::int32_t widowed_age_min = 25;   // alone or with her children
        std::int32_t siblings_age_min = 16;  // alone
        std::int32_t siblings_age_max = 35;
        std::int32_t nobody_age_min = 35;    // alone
    } record_motive;
    std::uint64_t fingerprint = 0;
    // The phrase of a reason; nullptr if none.
    const ArrivalReasonPhrase* phrase(std::uint8_t reason, std::int8_t which, std::int8_t sign) const noexcept;
};

struct ArrivalLoadResult {
    std::optional<ArrivalData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/llegadas.json. Mirrors check_arrivals of
// tools/validar_datos.py: every named parameter once in its range, the group
// shares of every voted cause summing to 100, the food each cause brings, the
// words of every castro that can send people, and a phrase for every reason
// and sign the vote can show.
ArrivalLoadResult arrivals_from_json(const json::Value& document);
ArrivalLoadResult load_arrivals(const std::string& path);

// One arrival (a request to stay, or an orphan).
struct Arrival {
    std::uint32_t number = 0;       // 1, 2, ... in order of arrival
    std::int64_t day = 0;
    std::uint8_t origin = 0;        // neighbour code
    std::uint8_t cause = arrival_code::kNone;
    bool blood = false;             // a quarrel «con sangre» (P1572)
    std::uint8_t group = arrival_code::kAlone;
    std::uint8_t state = arrival_code::kWaiting;
    std::uint8_t stance = arrival_code::kStanceNone;  // the player's word (940)
    bool has_kin = false;           // kin here when they came (suma <= llegada_pariente_suma)
    std::vector<PersonId> members;  // the first one is who leads them
    // H-F1: the children who went with them when they left (born here, or
    // come under de_aqui_edad and so «de aquí»), not members. Saved.
    std::vector<PersonId> taken;
    PersonId woman = kNobody;       // a couple created here (records): the demography pairs them
    PersonId man = kNobody;
    PersonId host = kNobody;        // the person whose house takes them in (lodgers)
    std::int64_t vote_day = -1;
    std::int64_t end_day = -1;      // the day it was decided, they left or went back
    bool back_tried = false;        // came by hunger: the one chance of going back is spent (P1568)
    std::optional<AssemblyDecision> decision;  // the vote of the 116
    friend bool operator==(const Arrival&, const Arrival&) = default;
};

// Whoever came from outside, while they are «de fuera» or after.
struct Newcomer {
    PersonId person = kNobody;
    std::uint32_t arrival = 0;
    std::int64_t local_day = -1;  // the day they became «de aquí» (-1: still «de fuera»)
    friend bool operator==(const Newcomer&, const Newcomer&) = default;
};

// The month's draw of a neighbour (the text's test view and the criteria).
struct ArrivalDraw {
    std::uint8_t neighbour = 0;
    bool exists = false;
    std::uint8_t cause = arrival_code::kNone;  // the push that weighs most
    Fixed push;   // the multiplier of the push
    Fixed share;  // the share that comes here
    Fixed chance; // p_mes
};

class ArrivalsSystem final : public System {
public:
    ArrivalsSystem(ArrivalData data, const AgendaSystem* agenda, const DemographySystem* demography,
                   const AssemblySystem* assembly, const FoodSystem* food, const NeighbourSystem* neighbours);

    std::string_view name() const noexcept override { return "arrivals"; }
    void on_dawn(World& world) override;
    void on_day(World& world) override;
    OrderResult on_order(World& world, const Order& order) override;
    bool has_state() const noexcept override { return enabled_; }

    // Switches the arrivals on for `settlement` (the player's castro; `mother`
    // is Alto do Castro). Needs the neighbours on. False if already on.
    bool enable(World& world, SettlementId settlement, SettlementId mother);
    bool enabled() const noexcept { return enabled_; }
    SettlementId settlement() const noexcept { return settlement_; }
    SettlementId mother() const noexcept { return mother_; }
    void set_prestige(const PrestigeSystem* prestige) noexcept { prestige_ = prestige; }
    void set_life(const LifeSystem* life) noexcept { life_ = life; }
    // 0093: whoever married with a neighbour (who came, or ours) is never one who asks to stay.
    void set_weddings(const WeddingsSystem* weddings) noexcept { weddings_ = weddings; }

    const ArrivalData& data() const noexcept { return data_; }
    std::span<const Arrival> arrivals() const noexcept { return arrivals_; }
    const Arrival* find(std::uint32_t number) const noexcept;
    std::span<const Newcomer> newcomers() const noexcept { return newcomers_; }
    // The arrival a person came with (nullptr: born here or a founder).
    const Arrival* arrival_of(PersonId person) const noexcept;
    // «De fuera» on `day` (arrived, not yet «de aquí», still here).
    bool foreign(PersonId person, std::int64_t day) const noexcept;
    // No vote in the assembly of `day`: «de fuera» and arrived less than a
    // year before (§5.2). The one rule for AssemblySystem::head_of.
    bool no_vote(PersonId person, std::int64_t day) const noexcept;

    // The guests and the lodged (guest, host): the provisional households
    // join each guest to its host's house (agenda.cpp). Derived from the
    // arrivals (rebuilt after loading).
    std::span<const std::pair<PersonId, PersonId>> lodgers() const noexcept { return lodgers_; }
    // People who went back to a neighbour of records: out of the simulated
    // world (home kNoSettlement); the demography lets them be. Sorted.
    bool away(PersonId person) const noexcept;
    bool any_away() const noexcept { return !away_.empty(); }
    // A woman created with her partner (a couple from a castro of records):
    // the demography pairs them when it first tracks her. kNobody if none.
    PersonId arriving_partner(PersonId woman) const noexcept;
    // Days of food a person who arrives brings (the food, at their move).
    std::int32_t brought_days(PersonId person) const noexcept;
    // The host of the arrival a person came with (kNobody: none): what is theirs
    // stays in that house when they go (the food, at their move; P1574).
    PersonId host_of(PersonId person) const noexcept;

    // The motive of an arrival «sin causa» (arrival_code::kMotive…; P1688,
    // P1741), the one rule for the text and the criteria. From Alto do Castro,
    // read of their life on the day they came (no draw): widowed in the last
    // 3 years; three or more living siblings of the same sex not here; 25 or
    // more, alone, with no partner and no living parent. From a castro of
    // records, drawn once among the motives that fit their age and group and
    // «Busca dónde quedarse» (record_motive), with the arrival's own stream
    // (number and day): a pure function, so it is what the save brings back
    // without a field of its own, and it touches no other draw.
    std::uint8_t motive(const World& world, const Arrival& arrival) const;
    // P1741 (GF7): the motives that fit an arrival from a castro of records
    // (bit per motive code; kMotiveNone always).
    std::uint8_t record_motives_fit(const World& world, const Arrival& arrival) const;

    // The month's draw of `code` as it would be today (read-only).
    ArrivalDraw draw_of(const World& world, std::uint8_t code) const;
    // What the draws of a day read once for every neighbour (one pass over the
    // log of the last year and one over the castro's houses).
    struct Facts {
        std::array<std::int64_t, neighbour_code::kCount> fire_day{};  // last fire of ours that reached them (-1)
        std::array<std::int64_t, neighbour_code::kCount> raid_day{};  // last time we went to their castro (804; -1)
        std::uint8_t food = 0;                                       // the castro's food state (larder_code)
        std::int32_t mother_size = 0;                                // living people of Alto do Castro
    };
    Facts facts_of(const World& world) const;
    ArrivalDraw draw_of(const World& world, std::uint8_t code, const Facts& facts) const;
    // The core's food state of a group of houses (larder_code::kScarce..kSpare):
    // the larder's rayas with what the core keeps (C = llegada_escasez_dias of
    // their need, J = lo justo, M = the margin, S = trade_rules::spare_line),
    // without the larder's memory (not saved). Empty: kEnough.
    std::uint8_t food_state(const World& world, std::span<const PersonId> house_ids) const;
    // The points of each reason of a house on a 116 (§4.2): the one rule for
    // the vote and the text.
    std::array<std::int32_t, arrival_code::kReasons> take_in_points(const World& world, const Arrival& arrival,
                                                                    std::span<const PersonId> members, PersonId head,
                                                                    Fixed generosity, std::int64_t day) const;
    // The which of a reason shown (the larder state, the pole of the character).
    std::int8_t reason_which(const World& world, const Arrival& arrival, std::uint8_t reason,
                             std::span<const PersonId> members, Fixed generosity) const;

    // Test hook (the criteria, the text's test view and the guion): on the
    // next dawn an arrival from `origin` with that cause and group comes,
    // out of the draw (if the group can be formed). Not saved, not hashed.
    void force_arrival_for_test(std::uint8_t origin, std::uint8_t cause, std::uint8_t group) {
        forced_ = Forced{true, origin, cause, group};
    }
    // Test hook (H-F1): on the next dawn the arrival `number` goes back to its
    // castro (as kLeftBack, before anything else). Not saved, not hashed.
    void send_back_for_test(std::uint32_t number) noexcept { send_back_ = number; }
    // H-F1: who goes when the arrival leaves for `why`, sorted (the one rule):
    // its members still here (by hunger, only the «de fuera»), without whoever
    // has a partner here who stays; then every child under adult_age living
    // here of those who go, or of the arrival, unless a parent of it stays.
    std::vector<PersonId> who_leaves(const World& world, const Arrival& arrival, std::uint8_t why) const;
    // Test hook (criteria GF6): the share's food factor as if the castro were
    // in this state (larder_code; kNoState: the real one). Not saved.
    void set_food_state_for_test(std::uint8_t state) noexcept { forced_food_ = state; }
    // Counters for the criteria (derived, not saved).
    struct Stats {
        std::array<std::int64_t, neighbour_code::kCount> months{};  // draws made
        std::array<Fixed, neighbour_code::kCount> push_sum{};       // the push of each draw, summed
        std::array<std::int64_t, arrival_code::kCauses> causes{};    // draws by the push's cause
        // P1689 (GF3): the draws not made because one request was already waiting (one a time),
        // or because of the year's cap, and the months skipped so.
        std::int64_t skipped_waiting = 0;
        std::int64_t skipped_cap = 0;
        std::int64_t months_waiting = 0;
        // P1740: the requests expected of those draws (the sum of their chance; nothing drawn).
        Fixed lost_waiting;
        Fixed lost_cap;
    };
    const Stats& stats() const noexcept { return stats_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;
    void after_load(const World& world) override;

private:
    struct Forced {
        bool on = false;
        std::uint8_t origin = 0;
        std::uint8_t cause = 0;
        std::uint8_t group = 0;
    };
    void rebuild_derived();
    void monthly_draw(World& world);
    bool try_arrival(World& world, std::uint8_t origin, std::uint8_t cause, std::uint8_t group, bool blood, Rng& rng);
    std::vector<PersonId> pick_from_mother(World& world, std::uint8_t group, Rng& rng, PersonId& woman, PersonId& man) const;
    std::vector<PersonId> create_people(World& world, std::uint8_t group, std::uint8_t cause, Rng& rng, PersonId& woman,
                                        PersonId& man);
    PersonId choose_host(const World& world, std::span<const PersonId> members, bool& kin, PersonId exclude_house) const;
    void orphans(World& world);
    void vote(World& world);
    void depart(World& world);
    void check_hosts(World& world);
    void become_local(World& world);
    void go_back(World& world);
    void leave(World& world, Arrival& a, std::uint8_t why);
    std::uint8_t push_cause(const World& world, std::uint8_t code, const Facts& facts, Fixed& push) const;
    std::int64_t next_vote_day(const World& world, std::int64_t from) const;
    std::vector<PersonId> house_members_of(const World& world, PersonId person) const;

    ArrivalData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const WeddingsSystem* weddings_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const NeighbourSystem* neighbours_ = nullptr;
    const PrestigeSystem* prestige_ = nullptr;
    const LifeSystem* life_ = nullptr;
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    SettlementId mother_ = kNoSettlement;
    std::int64_t enabled_day_ = 0;
    std::int64_t last_house_day_ = -1;  // the last whole house that came
    std::vector<Arrival> arrivals_;
    std::vector<Newcomer> newcomers_;  // by person id
    // Derived (rebuilt after loading): not saved, not hashed.
    std::vector<std::pair<PersonId, PersonId>> lodgers_;
    std::vector<PersonId> away_;
    Forced forced_;
    std::uint32_t send_back_ = 0;
    std::uint8_t forced_food_ = 0;
    Stats stats_;
};

}  // namespace galsim
