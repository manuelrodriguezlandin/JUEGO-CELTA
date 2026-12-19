#pragma once

// The mountain that comes back, stage M1a (design monte.md §10, P810-P830;
// decisions 0057 §4 and 0060; ADR 0075).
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
// Who writes what: nobody writes in another system. The zones read the paths
// of yesterday (path_minutes); the agenda the clearing jobs of yesterday; the
// food the open part, the first harvest and the pasture factor of yesterday.
// The mountain reads today's plan, the zones' site days, the food's harvests
// and herd, after everyone (it is registered the last).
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
#include "galsim/world.hpp"
#include "galsim/zones.hpp"

namespace galsim {

class AgendaSystem;
class DemographySystem;
class FoodSystem;
class NeedsSystem;

namespace mountain_code {
// Node kinds (event values; never renumber).
inline constexpr std::uint8_t kPatch = 0;  // a patch of mountain (trozo de monte)
inline constexpr std::uint8_t kField = 1;
inline constexpr std::uint8_t kPath = 2;
inline constexpr std::uint8_t kWood = 3;   // a patch of wood: fixed in M1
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
    friend bool operator==(const MountainField&, const MountainField&) = default;
};

struct MountainPath {
    std::uint8_t site = 0;
    std::int64_t last_walked = 0;  // world day
    std::uint8_t this_month = 0;   // days walked this month (capped at 255)
    std::uint8_t last_month = 0;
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

class MountainSystem final : public System {
public:
    // All owned by the same world; `zones` and `agenda` may not be null (the
    // mountain does not switch on without them), the others may.
    MountainSystem(MountainData data, const ZonesSystem* zones, const AgendaSystem* agenda, const FoodSystem* food,
                   const NeedsSystem* needs, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "mountain"; }
    void on_day(World& world) override;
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
    };
    // The fields to clear in `month` (0 = January), in field order.
    void clear_jobs(std::int32_t month, std::vector<ClearJob>& out) const;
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

    MountainData data_;
    const ZonesSystem* zones_ = nullptr;
    const AgendaSystem* agenda_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    std::uint8_t clear_activity_ = 0xFF;  // "rozar"
    std::uint8_t wood_place_ = 0xFF;      // "bosque"
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    std::int64_t enabled_day_ = 0;
    std::int64_t last_day_ = 0;  // the last day processed (the paths as the zones read them)
    Fixed pasture_ = Fixed::one();
    Fixed cleared_total_;
    std::int64_t clear_slots_ = 0;
    std::int32_t october_doy_ = 0;  // day of the year of 1 October (derived)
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
