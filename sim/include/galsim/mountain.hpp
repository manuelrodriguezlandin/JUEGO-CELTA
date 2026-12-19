#pragma once

// The mountain that comes back, stages M1a, M1b and M1c (design monte.md §10,
// P810-P830, P860-P867; decisions 0057 §4 and 0060; ADR 0075).
//
// Every piece of the castro's land that people stop working closes, slowly:
// a field left gets brambles (stage 1), gorse (stage 2) and closed scrub
// (stage 3, drawn once per piece between 4 and 8 years); a path nobody walks
// gets covered and then closed. What people use keeps itself open: a field
// sown or reaped, a path walked, a pasture with its load of cattle. What they
// leave is what closes, and opening it again costs work («rozar»).
//
// Nodes of the castro (ids by kind, site and index; only data decides them):
//  - patches (trozos): every site of the place pasto_monte in pieces of about
//    trozo_ha (at most trozos_max); the woods (place bosque) have patches too,
//    fixed in M1 (only the fire of M1c reaches them);
//  - fields: fields_fit(site) on every site that allows the field kind;
//  - paths: one per site.
//
// Counter: days without work. A field goes back to 0 when its house sows or
// reaps it or finishes clearing it; a patch only with the fire (M1b). A patch
// pastured above carga_freno (cattle equivalents per hectare, last month)
// does not pass the last day of stage 2; with goats (and horses) above
// carga_freno_cabras, of stage 1. A path counts the days walked
// (ZonesSystem::site_days, and whoever clears there).
//
// The field of each house: a house with a field zone has its field on that
// zone's site; a house without one gets the best free field every 1 October
// and keeps it while the house exists (the owner is one member; on their
// death or departure their partner, else a child in the castro). A field
// taken in stage 2 or more has to be cleared first: jornadas_ha[stage] x
// hectareas_campo_casa; its house clears it the free mornings of meses_rozar
// (the agenda reads clear_jobs at the start of the day; activity «rozar»),
// and the food sows it x the part open (field_open_share). A field taken in
// stage 1 yields cosecha_etapa1 its first harvest; one taken in stage 2 or 3
// on 1 October sows that autumn's winter cereal as a house without a field
// (P983, winter_grace).
//
// Pasture: each pasture site yields x the mean of pasto_etapa of its patches;
// the castro's factor, weighted by last month's herding slots, multiplies the
// milk from April to August (pasture_factor). Paths: open, narrow, covered or
// closed, x senda_factor on the walk of the zones (path_minutes).
//
// The burn (M1b, §10.6): in the window (quema_mes_desde-hasta) a patch of
// mountain or a closed field is burnt in one day: the firebreak in the
// morning, the fire in the afternoon («quemar»). At the end of each day D the
// mountain decides whether tomorrow burns what is pending, with what is known
// on D: «the first good day» (tomorrow without wind, today dry for
// dias_secos_min days, no drought, tomorrow no feast) or «tomorrow» (whatever
// the weather). At the end of the day of the burn it catches unless it rained
// in the morning or the afternoon or the eve was not dry enough, and with
// fewer than gente_min in the afternoon it is put off. What is pending comes
// from the custom (the common patch, the field of a house, the shared
// mountain by turns with the neighbour through the winter assembly's 114),
// the orders 720 and 721 and the proposal 114. What it leaves: the patch at
// 0, tender pasture (x pasto_quemado from pasto_desde_dia to 30 September),
// half the hunting for caza_dias, the wood zones of the site lose the
// patch's share, a field burnt needs campo_monte_reabrir of its clearing,
// and the third burn in suelo_dias of a patch on a slope loses soil for good.
//
// The fire that escapes (M1c, §10.6, P825-P826): once, at the end of the day
// of a burn that caught, in a fixed order of nodes and with its own stream
// (MONT, the node and the day), the fire jumps to each node linked to the
// node burnt with escape_base x the fuel of that node x the wind (today) x
// the drought x the crew (fewer than gente_poca, or gente_buena or more in the
// afternoon) x escape_sin_cortafuegos towards a patch of our own mountain x
// escape_por_rio across the river; then, from each node caught, one round
// more at escape_segunda_vuelta (without the firebreak factor), never twice
// the same node. The links (fire_links): the patches of a site in a row; the
// fields of a site among themselves; between the sites of linda_con, their
// patch 0 and all their fields; the roofs with the patch 0 of a site
// junto_casas; each castro of linda_castro with every node of the site. What
// it does: a patch of ours burns as if burnt; a wood loses bosque_lena_perdida
// of its wood zones and half the hunting; the field of a house with winter
// sowing loses siembra_perdida of it (the food, the next morning); a roof (a
// house drawn among those sleeping under their own) loses its cover (the
// construction, the next morning); another castro's land, the conflict B.
// Event 81 for each node; with the order 720, the prestige and the trust of
// the house hurt (event 48, read the next morning by the prestige).
//
// Who writes what: nobody writes in another system. The zones read the paths
// of yesterday (path_minutes); the agenda the clearing jobs of yesterday; the
// food the open part, the first harvest and the pasture factor of yesterday.
// The mountain reads today's plan, the zones' site days, the food's harvests
// and herd, after everyone (it is registered the last). M1b: the agenda reads
// the burn of today (burn_job) and the clearing of fields and paths
// (clear_jobs); the zones the hunting and the wood of a burnt site; the
// assembly whether a 114 can be voted and the custom's patch (custom_shared).
//
// Off and stateless until enabled (FoundingOptions::mountain): worlds without
// the mountain keep their hashes. Determinism: integers and Fixed; the
// threshold of stage 3 is a pure function of the seed and the node (stream
// MONT, never stored); nodes in data order.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/weather.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"

namespace galsim {

class AgendaSystem;
class ConstructionSystem;
class DemographySystem;
class FoodSystem;
class NeedsSystem;

namespace mountain_code {
// Node kinds (event values; never renumber).
inline constexpr std::uint8_t kPatch = 0;  // a patch of mountain (trozo de monte)
inline constexpr std::uint8_t kField = 1;
inline constexpr std::uint8_t kPath = 2;
inline constexpr std::uint8_t kWood = 3;   // a patch of wood: fixed in M1
// Nodes only of the fire that escapes (M1c, event 81).
inline constexpr std::uint8_t kRoof = 4;       // the roofs of the castro (site: the one by the houses)
inline constexpr std::uint8_t kNeighbour = 5;  // another castro's land (site: ours it borders; index: its code)
// Stages (§3.1; M1 stops at 3).
inline constexpr std::uint8_t kWorked = 0;
inline constexpr std::uint8_t kBramble = 1;  // «se le mete la zarza»
inline constexpr std::uint8_t kGorse = 2;    // «se cierra de tojo»
inline constexpr std::uint8_t kScrub = 3;    // «matorral cerrado»
inline constexpr std::size_t kStages = 4;
// Paths (§10.5).
inline constexpr std::uint8_t kOpen = 0;
inline constexpr std::uint8_t kNarrow = 1;
inline constexpr std::uint8_t kCovered = 2;
inline constexpr std::uint8_t kClosed = 3;
// The brake of a pasture site (last month's load).
inline constexpr std::uint8_t kNoBrake = 0;
inline constexpr std::uint8_t kBrakeStage1 = 1;  // goats and horses: no further than stage 1
inline constexpr std::uint8_t kBrakeStage2 = 2;  // cattle: no further than stage 2
// Where a burn comes from (event 80; never renumber).
inline constexpr std::uint8_t kOriginOrder = 1;      // order 720
inline constexpr std::uint8_t kOriginAssembly = 2;   // proposal 114 (the player's or the custom's)
inline constexpr std::uint8_t kOriginCustom = 3;     // the custom of the common patch
inline constexpr std::uint8_t kOriginHouse = 4;      // the custom of a house with its field
inline constexpr std::uint8_t kOriginAsked = 5;      // order 721
inline constexpr std::uint8_t kOriginNeighbour = 6;  // the neighbour of a shared mountain (event 84)
// What a burn did (event 80; never renumber).
inline constexpr std::uint8_t kBurnt = 1;       // burnt
inline constexpr std::uint8_t kNoCatch = 2;     // it rained, or the mountain was wet: it did not catch
inline constexpr std::uint8_t kWindowOver = 3;  // the window ended without a good day
inline constexpr std::uint8_t kNoCrew = 4;      // fewer than gente_min: put off
// Why the eve of a pending burn of the common warns (event 86; never renumber; P1004).
inline constexpr std::uint8_t kWarnWind = 1;  // tomorrow comes wind (the first windy eve of the burn)
inline constexpr std::uint8_t kWarnLate = 2;  // still pending 7 days before the window ends
// What cuts the time in El común (MountainSystem::cut_of; P1004, P1005).
inline constexpr std::uint8_t kCutNone = 0;
inline constexpr std::uint8_t kCutEscape = 1;  // the fire reached a field, a roof or a neighbour
inline constexpr std::uint8_t kCutSoil = 2;    // a patch lost soil
inline constexpr std::uint8_t kCutWind = 3;    // the eve of a common burn with wind
inline constexpr std::uint8_t kCutLate = 4;    // a common burn still pending 7 days before the end
// When a pending burn goes (order 720 p2).
inline constexpr std::uint8_t kFirstGoodDay = 0;
inline constexpr std::uint8_t kTomorrow = 1;
inline constexpr std::uint8_t kNotThisYear = 2;
inline constexpr std::uint8_t kMostClosed = 0xFF;  // a patch to pick when it burns
// The species of especie_monte (twin of MOUNTAIN_SPECIES in tools/validar_datos.py):
// the four of the food in food_code order, and the horse (no species in the core yet).
inline constexpr std::array<std::string_view, 5> kSpeciesIds = {"vacuno", "ovino", "caprino", "porcino", "caballo"};
}  // namespace mountain_code

// Values of the events kMountainStage and kCleared (event_kinds.hpp).
namespace mountain_value {
constexpr std::int64_t pack(std::uint8_t kind, std::uint8_t site, std::uint8_t index, std::uint8_t stage) noexcept {
    return static_cast<std::int64_t>(kind) | static_cast<std::int64_t>(site) << 8 |
           static_cast<std::int64_t>(index) << 16 | static_cast<std::int64_t>(stage) << 24;
}
constexpr std::uint8_t kind_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t site_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 8) & 0xFF); }
constexpr std::uint8_t index_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr std::uint8_t stage_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 24) & 0xFF); }
// Event 80: the node and the result (pack, stage = result), where it came from and the people.
constexpr std::int64_t burn(std::uint8_t kind, std::uint8_t site, std::uint8_t index, std::uint8_t result,
                            std::uint8_t origin, std::uint8_t people) noexcept {
    return pack(kind, site, index, result) | static_cast<std::int64_t>(origin) << 32 |
           static_cast<std::int64_t>(people) << 40;
}
constexpr std::uint8_t origin_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 32) & 0xFF); }
constexpr std::uint8_t people_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 40) & 0xFF); }
// Event 81 (M1c): the node the fire reached (kind, site, index, as pack: a
// field's index is its index in its site), the weight of the conflict it can
// open (0: none), the origin of the burn, the loss of the winter sowing per
// mille and the site and index of the node it jumped from.
constexpr std::int64_t fire(std::uint8_t kind, std::uint8_t site, std::uint8_t index, std::uint8_t weight,
                            std::uint8_t origin, std::uint16_t loss, std::uint8_t from_site, std::uint8_t from_index) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{kind} | std::uint64_t{site} << 8 | std::uint64_t{index} << 16 |
                                     std::uint64_t{static_cast<std::uint8_t>(weight & 0x0F)} << 24 |
                                     std::uint64_t{static_cast<std::uint8_t>(origin & 0x0F)} << 28 | std::uint64_t{loss} << 32 |
                                     std::uint64_t{from_site} << 48 | std::uint64_t{static_cast<std::uint8_t>(from_index & 0x7F)} << 56);
}
constexpr std::uint8_t fire_weight(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 24) & 0x0F); }
constexpr std::uint8_t fire_origin(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 28) & 0x0F); }
constexpr std::uint16_t fire_loss(std::int64_t v) noexcept { return static_cast<std::uint16_t>((static_cast<std::uint64_t>(v) >> 32) & 0xFFFF); }
constexpr std::uint8_t fire_from_site(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 48) & 0xFF); }
constexpr std::uint8_t fire_from_index(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 56) & 0x7F); }
}  // namespace mountain_value

// Named parameters ("parametro"; kParameters in mountain.cpp, MOUNTAIN_PARAMETERS in tools/validar_datos.py).
struct MountainParams {
    std::int32_t stage1_days = 240;
    std::int32_t stage2_days = 730;
    std::int32_t stage3_years_min = 4;
    std::int32_t stage3_years_max = 8;
    Fixed accelerate;              // acelera_factor
    Fixed patch_ha;                // trozo_ha
    std::int32_t patches_max = 6;
    Fixed brake_load;              // carga_freno
    Fixed brake_goats;             // carga_freno_cabras
    Fixed neighbour_load;          // carga_vecino
    std::int32_t clearers = 2;     // rozadores
    std::int32_t clear_age_min = 14;
    std::int32_t clear_age_max = 65;
    std::array<Fixed, 5> days_per_ha{};  // jornadas_ha by stage (index 0 unused: 0)
    Fixed first_harvest;           // cosecha_etapa1
    std::array<Fixed, mountain_code::kStages> pasture{};  // pasto_etapa
    Fixed pasture_min;
    Fixed pasture_max;
    std::int32_t path_open_days = 12;
    std::int32_t path_covered_days = 270;
    std::int32_t path_closed_days = 1095;
    Fixed path_wood_factor;        // senda_bosque_factor
    std::array<Fixed, 4> path_factor{};  // by path state (open = 1)
    // M1b, the burn (§10.6-§10.7)
    std::int32_t burn_month_from = 2;  // quema_mes_desde (1-12)
    std::int32_t burn_month_to = 3;    // quema_mes_hasta
    std::int32_t dry_days_min = 2;     // dias_secos_min
    std::int32_t drought_days = 10;    // sequia_dias
    std::int32_t crew_min = 2;         // gente_min
    std::int32_t crew_good = 6;        // gente_buena
    std::int32_t crew_max = 8;         // gente_max
    std::int32_t crew_house = 6;       // gente_casa
    Fixed burnt_pasture;               // pasto_quemado
    std::int32_t pasture_from_day = 20;
    std::int32_t pasture_until_month = 9;  // 1-12
    std::int32_t pasture_until_day = 30;
    Fixed hunt_factor;                 // caza_factor
    std::int32_t hunt_days = 60;
    Fixed field_reopen;                // campo_monte_reabrir
    std::int32_t soil_burns = 3;       // suelo_quemas (2-3)
    std::int32_t soil_days = 3650;
    Fixed soil_loss;                   // suelo_perdida
    Fixed soil_cap;                    // suelo_tope
    std::int32_t custom_years_min = 5; // costumbre_anios_min
    Fixed neighbour_burn;              // vecino_quema_prob
    Fixed path_days_10min;             // senda_jornadas_10min
    std::int32_t clearers_order = 3;   // rozadores_orden
    // M1c, the fire that escapes (§10.6, P825-P826)
    Fixed escape_base;                 // escape_base
    std::array<Fixed, mountain_code::kStages> escape_fuel{};  // escape_combustible by stage (fields and patches)
    Fixed escape_wood;                 // escape_bosque
    Fixed escape_roof;                 // escape_tejado
    Fixed escape_neighbour;            // escape_vecino
    Fixed escape_wind;                 // escape_viento
    Fixed escape_drought;              // escape_sequia
    Fixed escape_few;                  // escape_poca_gente (fewer than gente_poca)
    Fixed escape_many;                 // escape_mucha_gente (gente_buena or more)
    Fixed escape_no_firebreak;         // escape_sin_cortafuegos (to a patch of our own mountain, first round)
    Fixed escape_second;               // escape_segunda_vuelta
    Fixed escape_river;                // escape_por_rio
    std::int32_t crew_few = 4;         // gente_poca
    Fixed sown_loss_min;               // siembra_perdida_min
    Fixed sown_loss_max;               // siembra_perdida_max
    Fixed wood_loss;                   // bosque_lena_perdida
    std::int32_t prestige_escape = -5; // prestigio_escape (order 720)
    std::int32_t trust_escape = -5;    // confianza_escape (order 720; the house hurt)
    std::int32_t weight_sown = 2;      // peso_campo_sembrado (conflict A)
    std::int32_t weight_field = 1;     // peso_campo
    std::int32_t weight_roof = 3;      // peso_tejado
    std::int32_t weight_mountain = 1;  // peso_vecino_monte (conflict B)
    std::int32_t weight_land = 2;      // peso_vecino_campo
};

class MountainData {
public:
    MountainParams params;
    // Cattle equivalents per head in the pasture's load and in the brake of
    // stage 1, by food species (food_code order); the horse apart.
    std::array<Fixed, food_code::kSpecies> head{};
    std::array<Fixed, food_code::kSpecies> brake{};
    Fixed horse_head;
    Fixed horse_brake;
    std::uint16_t clear_months = 0;  // bit m: clearing in month m (0 = January)
    // Names of the patches by count (P830): 2, 3, and 4-6 ("de arriba" last).
    std::array<std::string, 2> names_two;
    std::array<std::string, 3> names_three;
    std::array<std::string, 6> names_many;
    std::uint64_t fingerprint = 0;

    // The name of patch `index` of a site with `count` patches ("" with one).
    std::string patch_name(std::size_t index, std::size_t count) const;
};

struct MountainLoadResult {
    std::optional<MountainData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/monte.json. Mirrors tools/validar_datos.py: every
// named parameter once and in range; stage 3's years min <= max and after
// stage 2; the five species once; meses_rozar months 1-12; the patch names.
MountainLoadResult mountain_from_json(const json::Value& document);
MountainLoadResult load_mountain(const std::string& path);

struct MountainPatch {
    std::uint8_t kind = mountain_code::kPatch;  // kPatch or kWood (fixed)
    std::uint8_t site = 0;
    std::uint8_t index = 0;
    std::uint8_t count = 1;   // patches of its site
    std::int32_t days = 0;    // days without work
    // M1b: the days of its last three burns (the latest first; kNeverBurnt if
    // none) and the soil it lost (losses of suelo_perdida, up to suelo_tope).
    static constexpr std::int64_t kNeverBurnt = INT64_MIN / 4;
    std::array<std::int64_t, 3> burns{kNeverBurnt, kNeverBurnt, kNeverBurnt};
    std::uint8_t soil = 0;
    friend bool operator==(const MountainPatch&, const MountainPatch&) = default;
};

struct MountainField {
    std::uint8_t site = 0;
    std::uint8_t index = 0;
    std::int32_t days = 0;
    PersonId owner = kNobody;  // a member of the house that has it
    Fixed need;                // jornadas of clearing it needs (0: open)
    Fixed done;                // jornadas cleared
    bool first_short = false;  // taken in stage 1: its first harvest yields cosecha_etapa1
    // The day its house took it and the stage it had then (P983: the grace of
    // the first sowing). -1: free, or taken before the save had it (no grace).
    std::int64_t taken_day = -1;
    std::uint8_t taken_stage = 0;
    // M1b: burnt to open it (campo de monte: its clearing x campo_monte_reabrir)
    // and «rozar ya» (order 721 p0 1: rozadores_orden, also in the afternoon).
    bool burnt = false;
    bool rush = false;
    friend bool operator==(const MountainField&, const MountainField&) = default;
};

struct MountainPath {
    std::uint8_t site = 0;
    std::int64_t last_walked = 0;  // world day
    std::uint8_t this_month = 0;   // days walked this month (capped at 255)
    std::uint8_t last_month = 0;
    // Order 722 (M1b): the jornadas to open it and those done (0: no order).
    Fixed open_need;
    Fixed open_done;
    friend bool operator==(const MountainPath&, const MountainPath&) = default;
};

// A site's grazing. The brake reads the mean load of the months of the last
// 12 with the herd out (ADR 0075): with the cattle stabled in winter and on
// the stubble in August and September, last month's load alone switched the
// brake off five months a year and the cap held nothing.
struct MountainSite {
    std::int32_t herd = 0;       // herding slots this month
    std::int32_t herd_last = 0;  // last month
    std::uint8_t brake = mountain_code::kNoBrake;
    Fixed load;                  // mean load of the months kept (cattle equivalents per hectare)
    Fixed goats;                 // and of the brake of the goats
    std::array<Fixed, 12> month_load{};   // by month (0 = January), the last 12
    std::array<Fixed, 12> month_goats{};
    friend bool operator==(const MountainSite&, const MountainSite&) = default;
};

// A burn waiting for its day (M1b). Patches: `index` is the patch's index in
// its site or kMostClosed; fields: `index` is the index into fields().
struct MountainBurn {
    std::uint8_t kind = mountain_code::kPatch;  // kPatch or kField
    std::uint8_t site = 0;
    std::uint8_t index = mountain_code::kMostClosed;
    std::uint8_t when = mountain_code::kFirstGoodDay;
    std::uint8_t origin = mountain_code::kOriginCustom;
    std::int32_t year = 0;      // astronomical year of its window
    PersonId house = kNobody;   // the field's house (a member), or 0 for the common
    friend bool operator==(const MountainBurn&, const MountainBurn&) = default;
};

class AssemblySystem;

class MountainSystem final : public System {
public:
    // All owned by the same world; `zones` and `agenda` may not be null (the
    // mountain does not switch on without them), the others may.
    MountainSystem(MountainData data, const ZonesSystem* zones, const AgendaSystem* agenda, const FoodSystem* food,
                   const NeedsSystem* needs, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "mountain"; }
    void on_day(World& world) override;
    // Orders 720-722 (El común; Una vida vetoes them).
    OrderResult on_order(World& world, const Order& order) override;
    // The assembly of the same world (may be null): the proposals 114 voted
    // at the winter assembly, read the same day (it runs before).
    void set_assembly(const AssemblySystem* assembly) noexcept { assembly_ = assembly; }
    bool has_state() const noexcept override { return enabled_; }

    // Switches the mountain on for `settlement` (the player's castro, with the
    // zones on): the founding houses' fields at 0, the free fields at 3 years,
    // each patch at its site's anios_sin_trabajo, the paths open. False if
    // already on, unknown or without zones there.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept { return enabled_ && settlement == settlement_; }
    SettlementId settlement() const noexcept { return settlement_; }

    // ---- read by the zones (yesterday's state)
    // The minutes of a walk to `site` of `settlement` through its path
    // (exactly `minutes` with the path open or the mountain off).
    std::int32_t path_minutes(SettlementId settlement, std::uint8_t site, std::int32_t minutes) const noexcept;
    Fixed path_factor(std::uint8_t site) const noexcept;
    // ---- read by the agenda at the start of the day
    struct ClearJob {
        PersonId owner = kNobody;  // a member of the house
        std::uint8_t place = 0;    // agenda place of the field
        std::uint8_t field = 0;    // index into fields()
        std::uint8_t people = 0;   // at most this many of the house
        bool afternoon = false;    // also in the afternoon («rozar ya», 721)
        bool path = false;         // a path to open (722): `field` is the site, people of the castro
    };
    // The fields to clear in `month` (0 = January), in field order, then the
    // paths to open (order 722; `path`, field = the site). A field with «rozar
    // ya» (721) in any month, with rozadores_orden and also in the afternoon.
    void clear_jobs(std::int32_t month, std::vector<ClearJob>& out) const;
    // The burn of `today` (decided at the end of yesterday, or by an order
    // 720 «tomorrow» applied today), if it needs people: the agenda sends up
    // to `people` adults (of the house and its kin for a field) to «quemar»
    // in the morning (the firebreak) and the afternoon (the fire).
    struct BurnJob {
        std::uint8_t place = 0;    // agenda place of the site
        std::uint8_t site = 0;
        std::uint8_t people = 0;
        PersonId house = kNobody;  // the field's house (a member), or 0: the houses with most free arms
    };
    // P1009: nobody goes up if it rains in the morning (it stays pending).
    std::optional<BurnJob> burn_job(const World& world, std::int64_t today) const;
    // ---- read by the food (yesterday's state)
    // The part of the house's field that is open (1 without a field or off).
    Fixed field_open_share(SettlementId settlement, std::span<const PersonId> members) const noexcept;
    // P983, the grace of the first sowing: the house took its field in stage 2
    // or 3 on or after this year's 1 October (asked from October to December)
    // and has not finished clearing it, so
    // its winter sowing of this autumn is that of a house without a field
    // (part 1). Not for a field of its own that closed (it was not taken).
    bool winter_grace(const World& world, SettlementId settlement, std::span<const PersonId> members) const noexcept;
    // cosecha_etapa1 for the first harvest of a field taken in stage 1, else 1.
    Fixed harvest_factor(SettlementId settlement, std::span<const PersonId> members) const noexcept;
    // The castro's pasture: multiplies the milk (1 off).
    Fixed pasture_factor(SettlementId settlement) const noexcept;
    // ---- read by the zones (M1b; yesterday's burns)
    // The hunting of a site: caza_factor the caza_dias after a burn, else 1.
    Fixed hunt_factor(std::uint8_t site, std::int64_t today) const noexcept;
    // What the wood zones of a site keep the day after one of its patches
    // burnt (1 - 1/patches of the site), else 1.
    Fixed wood_kept(std::uint8_t site, std::int64_t today) const noexcept;
    // ---- read by the assembly (M1b)
    // Whether a 114 for `site` (shared), `patch` (0 = the custom's, 1-n) can
    // be voted on `day`: kNone, or the order_reason (not our turn: kNotPossible).
    std::uint32_t proposal_reason(const World& world, std::int64_t day, std::int64_t site, std::int64_t patch) const;
    // The patch (index in the site) the custom would burn on the shared
    // `site` in the window after `day`, if that window is our turn.
    std::optional<std::uint8_t> custom_shared(const World& world, std::int64_t day, std::uint8_t site) const;

    // ---- views (the text, the criteria)
    std::span<const MountainPatch> patches() const noexcept { return patches_; }
    std::span<const MountainField> fields() const noexcept { return fields_; }
    std::span<const MountainPath> paths() const noexcept { return paths_; }
    std::span<const MountainSite> sites() const noexcept { return sites_; }
    // Days without work from which a node is closed scrub (stage 3): a pure
    // function of the world's seed and the node.
    std::int32_t scrub_days(const World& world, std::uint8_t kind, std::uint8_t site, std::uint8_t index) const;
    std::uint8_t stage(std::int32_t days, std::int32_t scrub) const noexcept;
    std::uint8_t patch_stage(const World& world, const MountainPatch& p) const;
    std::uint8_t field_stage(const World& world, const MountainField& f) const;
    std::uint8_t path_state(const MountainPath& p, std::int64_t today) const noexcept;
    // The mean pasture of a site (pasto_etapa of its patches; 1 for a field site).
    Fixed site_pasture(const World& world, std::uint8_t site) const;
    // The field a person's house has (its index into fields()), if any.
    std::optional<std::size_t> field_of(PersonId member) const noexcept;
    // M1b: the burns waiting, the one of a day (if decided) and the sites
    // whose custom burn was stopped for a window (order 720 p2 2, a 114 «no»).
    std::span<const MountainBurn> pending() const noexcept { return pending_; }
    std::optional<MountainBurn> scheduled(std::int64_t day) const noexcept;
    bool blocked(std::uint8_t site, std::int32_t year) const noexcept;
    // The window of a day: its year if the day is in or before this year's
    // window, else next year's; and whether a day of the year is in it.
    std::int32_t window_year(const World& world, std::int64_t day) const noexcept;
    bool in_window(std::int32_t day_of_year) const noexcept;
    // Whether the window of `year` is the castro's turn on the shared mountain
    // (even astronomical years; the neighbour's, odd).
    static bool ours(std::int32_t year) noexcept { return ((year % 2) + 2) % 2 == 0; }
    // Pasture of a patch on a day (pasto_etapa, the tender pasture and the soil).
    Fixed patch_pasture(const World& world, const MountainPatch& p, std::int64_t day) const;
    // Whether a patch is a candidate of the custom (stage 2 or more, grazed in
    // the last year, custom_years_min since its last burn).
    bool custom_candidate(const World& world, std::size_t patch, std::int64_t day) const;
    // Days since a patch was last burnt (or since its site's anios_sin_trabajo
    // before the founding, if never).
    std::int64_t since_burn(const MountainPatch& p, std::int64_t day) const noexcept;
    // The weather the burn reads (`days_ahead` 0 today, 1 tomorrow; cached, derived).
    const DayWeather& weather_on(const World& world, std::int64_t days_ahead) const;
    // Whether a day of the year is a feast of the agenda (no burning).
    bool feast_on(std::int32_t day_of_year) const noexcept;
    // P1000: whether an order 720 to burn `patch` (0 = the most closed one,
    // 1-n) of `site` can be applied today: kNone, kInvalidParams, or
    // kNotPossible (a shared site, or the patch is black: stage 0; with 0, no
    // patch out of stage 0). The text asks the same before sending it.
    std::uint32_t burn_reason(const World& world, std::int64_t site, std::int64_t patch) const;
    // The patch (index into patches()) an order 720 with `patch` (0-n) would
    // burn today, if any (the most closed out of stage 0 for 0).
    std::optional<std::size_t> burn_target(const World& world, std::uint8_t site, std::int64_t patch) const;
    // P1002: burning patch `i` on `day` would be its soil_burns-th burn in
    // suelo_dias on a slope (it would lose soil).
    bool soil_at_risk(std::size_t i, std::int64_t day) const;
    // What an event cuts in El común (mountain_code::kCut…; P1004, P1005):
    // the fire that reached what is not our mountain, a soil loss and the
    // warnings of the eve (event 86). One definition for the text and CM1.
    static std::uint8_t cut_of(const Event& e) noexcept;
    // The days without work a patch had at the founding (P1011: the patches of
    // a site staggered, the last one, «de arriba», at anios_sin_trabajo).
    std::int32_t founding_days(const MountainPatch& p) const noexcept;
    // Burns done since enabled (MV9; the neighbour's are not counted).
    std::int64_t burns_done() const noexcept { return burns_done_; }
    // Test hook (the criteria only): every crew of a common burn asks for this many (0 = gente_buena).
    void set_crew_for_test(std::int32_t people) noexcept { crew_test_ = people; }

    // ---- M1c, the fire that escapes (§10.6)
    // The construction of the same world (may be null): the roofs the fire can reach.
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    // A link of the fire from a node: the node it can reach and its chance.
    struct FireLink {
        std::uint8_t kind = mountain_code::kPatch;  // kPatch, kWood, kField, kRoof or kNeighbour
        std::uint8_t site = 0;
        std::uint8_t index = 0;   // in its site (a neighbour: its code)
        std::uint16_t node = 0;   // index into patches() or fields() (patches, woods, fields)
        Fixed chance;
        bool own = false;         // a patch of our own mountain, without firebreak
    };
    // The links of a node (`kind` kPatch or kWood with `node` into patches(),
    // kField into fields()), in their fixed order, with the chance of each with
    // or without wind and drought and the crew of the afternoon; `second`, the
    // second round (x escape_segunda_vuelta, without the firebreak factor).
    void fire_links(const World& world, std::uint8_t kind, std::size_t node, bool wind, bool drought, std::int32_t crew,
                    bool second, std::vector<FireLink>& out) const;
    // The day of the last fire that escaped (event 81).
    bool fire_on(std::int64_t day) const noexcept { return enabled_ && day == last_fire_; }
    // Read by the food the next morning: the part (per mille) of the winter
    // sowing of the house (`members`) that the fire of yesterday took.
    std::int32_t burnt_sown(const World& world, SettlementId settlement, std::span<const PersonId> members) const;
    // Read by the construction the next morning: the houses (the event's
    // member) whose roof caught yesterday.
    void roof_fires(const World& world, SettlementId settlement, std::vector<PersonId>& out) const;
    // Nodes the fire reached since enabled (events 81).
    std::int64_t escapes() const noexcept { return escapes_; }
    // Test hook (the tests only): every chance of the fire x `factor` (not saved).
    void set_fire_for_test(std::int32_t factor) noexcept { fire_test_ = factor; }
    // Jornadas cleared since enabled (fields; MV7) and the half days spent.
    Fixed cleared_total() const noexcept { return cleared_total_; }
    std::int64_t clear_slots() const noexcept { return clear_slots_; }
    const MountainData& data() const noexcept { return data_; }
    const ZonesSystem* zones() const noexcept { return zones_; }
    // Test hook (the tests and the criteria tools only): field `field` goes to
    // the house of `owner` (its other field, if any, is let go) with `days`
    // without work, taken as on a 1 October. Changes saved state.
    void set_field_for_test(World& world, std::size_t field, PersonId owner, std::int32_t days);

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    void build_nodes();
    void ensure_thresholds(const World& world);
    std::int32_t field_scrub(std::size_t i) const noexcept;
    std::int32_t patch_scrub(std::size_t i) const noexcept;
    void take(MountainField& f, std::size_t i, PersonId owner);
    void release(MountainField& f);
    std::optional<std::size_t> best_free(const World& world, std::optional<std::uint8_t> site) const;
    void keep_owners(World& world);
    void monthly(World& world);
    // M1b
    void derive_burnt();
    void burn_patch(World& world, std::size_t patch, std::int64_t day);
    std::optional<std::size_t> most_closed(const World& world, std::uint8_t site, bool custom, std::int64_t day) const;
    std::optional<std::size_t> patch_at(std::uint8_t site, std::uint8_t index) const noexcept;
    bool good_tomorrow(const World& world) const;
    void add_pending(MountainBurn burn);
    void custom_window(World& world, std::int32_t year);
    void read_assembly(World& world);
    void resolve(World& world);
    void decide(World& world);
    void record_burn(World& world, const MountainBurn& b, std::uint8_t result, std::int32_t people);
    std::int32_t crew_count(std::int64_t today) const;
    // M1c
    void escape(World& world, const MountainBurn& b, std::uint8_t kind, std::size_t node, std::int32_t crew);
    // P1006: skipping the houses in `hurt` (members) unless all are.
    PersonId crew_house(std::int64_t today, std::span<const PersonId> hurt) const;
    void warn_eve(World& world, std::int32_t year, bool wind, bool late);
    PersonId roof_house(const World& world, Rng& rng) const;
    std::vector<PersonId> house_members(const World& world, PersonId member) const;

    MountainData data_;
    const ZonesSystem* zones_ = nullptr;
    const AgendaSystem* agenda_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    std::uint8_t clear_activity_ = 0xFF;  // "rozar"
    std::uint8_t burn_activity_ = 0xFF;   // "quemar" (M1b)
    std::uint8_t wood_place_ = 0xFF;      // "bosque"
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    std::int64_t enabled_day_ = 0;
    std::int64_t last_day_ = 0;  // the last day processed (the paths as the zones read them)
    Fixed pasture_ = Fixed::one();
    Fixed cleared_total_;
    std::int64_t clear_slots_ = 0;
    std::int32_t october_doy_ = 0;  // day of the year of 1 October (derived)
    std::int32_t window_from_ = 0;  // M1b: first and last day of the year of the window, the end of the tender pasture (derived)
    std::int32_t window_to_ = 0;
    std::int32_t pasture_until_ = 0;
    std::int32_t winter_doy_ = 0;   // the winter assembly (first day of winter; derived)
    // M1b, saved: what waits for its day, the burn decided for a day (the
    // castro's and the neighbour's), the sites stopped for a window, the burns done.
    std::vector<MountainBurn> pending_;
    std::optional<MountainBurn> next_;            // the castro's burn of next_day_ (a patch's index resolved)
    std::optional<MountainBurn> neighbour_next_;  // the neighbour's of next_day_
    std::int64_t next_day_ = -1;
    std::int32_t next_dry_ = 0;                   // the eve's dry run
    std::vector<std::pair<std::uint8_t, std::int32_t>> blocks_;  // (site, window year)
    std::int64_t burns_done_ = 0;
    // M1c, saved (part 4, only after the first escape): nodes reached and the day of the last.
    std::int64_t escapes_ = 0;
    std::int64_t last_fire_ = MountainPatch::kNeverBurnt;
    std::int32_t crew_test_ = 0;  // test hook, not saved
    std::int32_t fire_test_ = 1;  // test hook, not saved
    // Scratch of the fire (M1c; not saved): no allocation on the day of a burn.
    struct FireCaught {
        FireLink link;
        std::uint8_t from_site = 0;
        std::uint8_t from_index = 0;
    };
    std::vector<FireLink> fire_scratch_;
    std::vector<FireCaught> fire_caught_;
    std::vector<std::int64_t> site_burnt_;  // derived: the last burn of each site
    mutable DailyWeather today_weather_;   // derived caches
    mutable DailyWeather ahead_weather_;
    std::uint16_t grazed_ = 0;  // bit m: month m of the last 12 had the herd out (the mean of the loads)
    std::vector<MountainPatch> patches_;  // data order: by site, then index
    std::vector<MountainField> fields_;
    std::vector<MountainPath> paths_;     // one per site, in site order
    std::vector<MountainSite> sites_;     // index = site code
    // Derived, never saved: the stage-3 threshold of each patch and field.
    std::vector<std::int32_t> patch_scrub_;
    std::vector<std::int32_t> field_scrub_;
};

}  // namespace galsim
