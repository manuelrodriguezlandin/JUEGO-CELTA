#pragma once

// Construction, stage 1 (contract docs/diseno/construccion-contrato.md, P306-P320;
// ADR 0043): the perishable hut of posts, wattle and daub with its thirteen
// tasks, the provisional shelter, the repair of the roof, the ageing of roofs
// and posts, where each house sleeps, the help of kin and the norm 100.
//
// Data: data/construccion.json ({"esquema": "construccion"}): works ("obra"),
// tasks, materials, sources, tools, building plots ("solar"), the months of the
// building season and of winter, the activities the norm 100 moves and the
// named parameters. Codes are dense from 1 in file order and only appended.
// Months are 1-12 in the file (as in actividades.json and calendario.json) and
// 0 = January in the core (month masks, as month_of()).
//
// The registry of works: dense ids from 1 that are never reused; finished,
// abandoned and ruined works are kept (the chronicle and Unreal cite "hut 7"
// years later). A house work becomes a dwelling once its "habitable" tasks are
// done: from then on its roof and posts age (P312).
//
// How a day goes, for each castro with construction (only the player's):
//  1. Owners: a work belongs to its reference person (who headed the house when
//     it was opened, P313); if they died or left, to their heir in the castro
//     (partner, eldest child, nearest kin), else the work is left (building)
//     or the dwelling is vacant. Each day a work belongs to the provisional
//     household of the agenda that contains its owner.
//  2. Dwellings: a house uses its best habitable dwelling; another one, or a
//     vacant one, goes to the first house without a roof of the owner's kin
//     (or any house, if vacant).
//  3. Work: everyone whose morning or afternoon slot says "construir" takes, in
//     id order, a task of their house's work, else of a roofless kin house's
//     hut (kinship of the heads, P310), else loses the slot. The foreman takes
//     the hardest available task; the others the first they can do (level >=
//     difficulty - 2), else the easiest. Effective hours = slot hours x work
//     factor (food) x yield of the level / yield of the reference level (P309).
//     Requirements are those done at the start of the day.
//  4. Quality (P312): level 50 %, material 20 %, tool 15 %, time 15 % (one grade
//     down with haste: urgent priority or the norm 100 at 100 %); the foreman
//     keeps tasks of difficulty >= 5 at his level - 2 on the days he works.
//  5. Ageing (P312): each component loses 1 / (life in days) a day, the life
//     being its years x durability of its quality (P132, with the weight of
//     Construction) x durability of the roof material, within its range;
//     storms (food weather T) take 15-30 % of a roof with the chance
//     storm_house_share of the climate. Below cubierta_reparar a repair is
//     opened for the repair months of the calendar (at once below the urgent
//     threshold); posts below postes_torcidos twist and the house opens a new
//     hut in season; posts at 0 ruin the dwelling.
//  6. Where each house sleeps (P314): own dwelling; else a kin house's with
//     room; else the old castro or a shelter (bold houses at once, prudent ones
//     after castro_viejo_semanas out of winter). New houses open a hut in the
//     building season (P313).
//  7. The norm 100 (P315): the agenda moves reassignable slots of roofless
//     houses with a hut to build; the construction counts, per person, the
//     field slots moved in the ventana_siembra_dias before each spring sowing,
//     and the food sows x (1 - siembra_coste_norma x L) (field_share_lost).
//
// What the others read (no one else writes here, and this system writes in no
// other one): the agenda reads plan_view() of the state at the start of the
// day (the day before, P318) and task_of() is the place of a slot (P311); the
// food reads field_share_lost(); the assembly reads roofless() for sin_techo.
//
// Determinism: integers and Fixed only; draws from World::stream keyed by
// (purpose, entity, day or year) with the tag "BILD"; works, houses and people
// in id order. The system is registered in every castro switched off (no state,
// out of the hash, ADR 0026) and the founding switches it on for the new castro.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/epochs.hpp"
#include "galsim/farming.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/settlements.hpp"
#include "galsim/skills.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConflictSystem;
class DemographySystem;
class FoodSystem;
class LifeSystem;
class NeedsSystem;
class MountainSystem;
class ZonesSystem;

using WorkId = std::uint32_t;
inline constexpr WorkId kNoWork = 0;

namespace build_code {
// Classes of work ("clase").
inline constexpr std::uint8_t kHouse = 0;
inline constexpr std::uint8_t kShelter = 1;
inline constexpr std::uint8_t kRepair = 2;
inline constexpr std::uint8_t kCommon = 3;
// Scale of a task with the diameter ("escala").
inline constexpr std::uint8_t kFixed = 0;
inline constexpr std::uint8_t kPerimeter = 1;
inline constexpr std::uint8_t kSurface = 2;
// The material chosen by the plan ("@cubierta") and a place taken from it.
inline constexpr std::uint8_t kChosenCover = 0xFE;
inline constexpr std::int32_t kCoverPlace = -2;
// Status of a work.
inline constexpr std::uint8_t kBuilding = 0;   // not habitable yet (or a repair in progress)
inline constexpr std::uint8_t kHabitable = 1;  // a dwelling with tasks left
inline constexpr std::uint8_t kFinished = 2;   // a dwelling with every task done
inline constexpr std::uint8_t kClosed = 3;     // finished repair, left, ruined or undone shelter
// Housing of a house (value of event_kind::kHousing; 0 = none yet).
inline constexpr std::uint8_t kNoHousing = 0;
inline constexpr std::uint8_t kOldCastro = 1;
inline constexpr std::uint8_t kInShelter = 2;
inline constexpr std::uint8_t kWithKin = 3;
inline constexpr std::uint8_t kOwnHabitable = 4;
inline constexpr std::uint8_t kOwnFinished = 5;
// Condition of a dwelling (value of event_kind::kWorkCondition).
inline constexpr std::uint8_t kSound = 0;
inline constexpr std::uint8_t kLeaking = 1;
inline constexpr std::uint8_t kRoofless = 2;
inline constexpr std::uint8_t kTwisted = 3;
// Priority (order 401).
inline constexpr std::uint8_t kUrgent = 1;
inline constexpr std::uint8_t kNormal = 2;
inline constexpr std::uint8_t kCalm = 3;
// Quality grades (P132): tosca, corriente, buena, fina, de las que se recuerdan.
inline constexpr std::size_t kGrades = 5;
// Flags of plan_view.
inline constexpr std::uint8_t kViewActive = 1;      // construction is on in the person's castro
inline constexpr std::uint8_t kViewHouseWork = 2;   // own house's hut or shelter, or a roofless kin's hut
inline constexpr std::uint8_t kViewRepair = 4;      // own house's repair
inline constexpr std::uint8_t kViewAnyWork = 8;     // any of them
inline constexpr std::uint8_t kViewNorm = 16;       // the norm 100 moves this person's slots (norm_pct)
inline constexpr std::uint8_t kViewNearHome = 32;   // a task near home is available (for those who must stay)
}  // namespace build_code

// Why a work is not advancing (P1353, calidad-0082.md §16.3): ConstructionSystem::stall_reason,
// the one definition `obras`, the report and the criteria read. Never renumber.
namespace stall_code {
inline constexpr std::uint8_t kNone = 0;       // advancing (or nothing left to do)
inline constexpr std::uint8_t kPaused = 1;     // paused by order 403
inline constexpr std::uint8_t kMaterial = 2;   // the pile was short today (Stall::material, Stall::loads)
inline constexpr std::uint8_t kDeclined = 3;   // the house said no to an order on it since (Stall::detail: work_decline)
inline constexpr std::uint8_t kSeason = 4;     // no task in its months (Stall::material, kNoMaterial: the repair months)
inline constexpr std::uint8_t kPeople = 5;     // nobody of the house on a work today (Stall::activity, activity2)
inline constexpr std::uint8_t kOtherWork = 6;  // the house is on another work today (Stall::other)
// Whether the player can mend it (block 2 of the report; else block 4).
constexpr bool fixable(std::uint8_t why) noexcept { return why == kMaterial || why == kPeople; }
}  // namespace stall_code

// The site of a hut (construccion.md §5.8, P1480-P1489; ADR 0043 «Colocar»): the
// four criteria of a solar, its state for a house and why. Never renumber.
namespace solar_code {
// Criteria, in the order of the table of §5.8 (the tie of the main reason, P1486).
inline constexpr std::uint8_t kNoteSlope = 0;    // «llano»
inline constexpr std::uint8_t kNoteShelter = 1;  // «abrigo»
inline constexpr std::uint8_t kNoteWater = 2;    // «agua»
inline constexpr std::uint8_t kNoteStone = 3;    // «piedra»
inline constexpr std::size_t kCriteria = 4;
inline constexpr std::uint8_t kNoReason = 0xFF;  // nothing in favour: «lo que queda»
// State of a solar for a house (P1485): ramo, madeja, aspa.
inline constexpr std::uint8_t kGood = 0;  // «bueno»
inline constexpr std::uint8_t kFair = 1;  // «sirve»
inline constexpr std::uint8_t kBad = 2;   // «malo»
// Whether a solar can take the hut (§4.2): the hatching, not a state.
inline constexpr std::uint8_t kFree = 0;
inline constexpr std::uint8_t kTooSmall = 1;  // «Aquí no cabe la cabaña.»
inline constexpr std::uint8_t kTaken = 2;     // «Aquí ya se va a levantar otra.» (or a hut stands)
// Where the shelter of a solar comes from ("abrigo_por", paleoambiente.md §1.3).
inline constexpr std::uint8_t kByNone = 0;
inline constexpr std::uint8_t kBySun = 1;    // against the north parapet: out of the cold wind, the sun on the door
inline constexpr std::uint8_t kByWall = 2;   // against the east parapet
inline constexpr std::uint8_t kByRain = 3;   // the east half: the croa between it and the rain wind
inline constexpr std::uint8_t kByEdge = 4;   // the west edge without parapet
inline constexpr std::uint8_t kByShade = 5;  // the shade of the south parapet in midwinter
inline constexpr std::size_t kNoSite = SIZE_MAX;
}  // namespace solar_code

// Test order that forces the norm 100 without a vote (criteria tools):
// target = settlement, params = {p0, p1}.
inline constexpr std::uint32_t kTestBuildNorm = order_kind::kTestFirst + 0x0B00U;
// Test order that hands a work to another person of its castro (tests only:
// builds by hand a house with two huts, P367). target = work, p0 = person.
inline constexpr std::uint32_t kTestBuildOwner = order_kind::kTestFirst + 0x0B01U;

struct BuildMaterial {
    std::string id;
    std::string name;
    std::uint8_t source = 0;
    std::string unit;
    Fixed carry_kg;
    std::uint16_t month_mask = 0;  // bit m = month m (0 = January)
    Fixed durability;              // of a roof of this material
    // "del_monton" (P511): taken from the castro's pile of stone and clay that
    // the zones gather (ZonesSystem, CastroZones::stone), when it has it.
    bool from_pile = false;
};

struct BuildSource {
    std::string id;
    std::string name;
    std::uint8_t place = 0;  // agenda place
    std::vector<std::pair<std::string, std::int32_t>> distance_m;  // castro -> metres
};

struct BuildTool {
    std::string id;
    std::string name;
    std::uint8_t skill = 0;
};

struct BuildTaskDef {
    std::string id;
    std::string name;
    Fixed days;  // workdays at the default diameter
    std::uint8_t scale = build_code::kFixed;
    std::vector<std::uint8_t> needs;  // task indices it requires
    std::uint8_t skill = 0;
    std::int32_t difficulty = 1;
    Effort effort = Effort::None;
    std::int32_t min_age = 12;
    std::int32_t max_people = 4;
    std::int32_t place = 0;  // agenda place, or kCoverPlace
    std::vector<std::uint8_t> tools;
    std::vector<std::pair<std::uint8_t, Fixed>> materials;  // material index or kChosenCover, amount
    Fixed haul_share;
};

struct Component {
    Fixed years;
    Fixed min_years;
    Fixed max_years;
    std::uint32_t task_mask = 0;  // positions in the work's task list
};

struct BuildWorkDef {
    std::string id;
    std::string name;
    std::uint8_t cls = build_code::kHouse;
    std::vector<std::string> epochs;
    std::vector<std::pair<std::int32_t, std::int32_t>> epoch_years;  // first and last year of each
    std::int32_t diameter_min_dm = 0;
    std::int32_t diameter_max_dm = 0;
    std::int32_t diameter_default_dm = 0;
    std::vector<std::uint8_t> covers;  // material indices
    std::uint8_t default_cover = 0xFF;
    std::vector<std::uint8_t> tasks;   // task indices, in order
    std::vector<std::uint32_t> requires_mask;  // per position: positions it needs done
    std::uint32_t roof_mask = 0;       // positions
    std::uint32_t habitable_mask = 0;  // positions
    std::uint32_t habitable_closure = 0;  // positions needed for habitable, requirements included
    Component roof;
    Component posts;
    std::int32_t life_min_days = 0;  // shelter
    std::int32_t life_max_days = 0;
    Fixed m2_per_person;
    bool uses_cover = false;
    // A house (P1484, §5.8): the positions of the tasks that take the site's extra
    // workdays: levelling a slope ("sitio_allanar") and hauling stone ("sitio_acarreo").
    std::uint8_t level_task = 0xFF;
    std::uint8_t haul_task = 0xFF;
    // P1604: positions of the tasks whose gathered material (the wood and the clay) a moved hut
    // keeps at sitio_mover_vuelve_pct ("sitio_mover_guarda"); the rest starts from zero.
    std::uint32_t move_keep_mask = 0;
};

struct BuildSite {
    std::string id;
    std::string castro;
    std::int32_t x_dm = 0;
    std::int32_t y_dm = 0;
    std::int32_t max_diameter_dm = 0;
    // "desde_anio" (P1603): the year of the castro from which it is offered (1 = the founding
    // year; the first enclosure). Before, it is not a solar at all (site_values leaves it out).
    std::int32_t from_year = 1;
    // "sitio" (P1488): baked from the relief by tools/render/lugares_terreno.py --hornear-sitios.
    Fixed slope_pct;                                // rise across the circle / its diameter, %
    std::int32_t shelter = 0;                       // -2..+2
    std::uint8_t shelter_by = solar_code::kByNone;   // where it comes from
    Fixed water_min;                                // minutes on foot from the water, loaded
    Fixed stone_min;                                // minutes on foot from the stone, loaded
};

// Named parameters ("parametro" records; kBuildParameters in construction.cpp and
// its twin CONSTRUCTION_PARAMETERS in tools/validar_datos.py).
struct BuildParams {
    std::int32_t hours_per_day = 9;
    std::int32_t reference_level = 4;
    Fixed roof_leaking;
    Fixed roof_gone;
    Fixed roof_repair;
    Fixed roof_repair_urgent;
    Fixed roof_accept_repair;
    Fixed posts_twisted;
    Fixed storm_min;
    Fixed storm_max;
    Fixed storm_good;
    std::int32_t old_castro_weeks = 6;
    Fixed crowding;
    std::int32_t haste_grades = 1;
    std::int32_t max_kinship = 4;
    Fixed sowing_cost;
    std::int32_t sowing_window_days = 30;
    Fixed initial_min;
    Fixed initial_max;
    std::int32_t quality_ordinary = 4;
    std::int32_t quality_grade = 2;
    std::int32_t grade_from_ordinary = 3;  // corriente from this effective level (tosca below)
    std::int32_t grade_from_good = 5;
    std::int32_t grade_from_fine = 7;
    std::int32_t grade_from_memorable = 9;
    std::int32_t gap_dm = 10;
    std::int32_t croa_x_dm = 465;
    std::int32_t croa_y_dm = 275;
    std::int32_t stall_days = 14;  // P1353: days without advance before the report says why
    // The site of a hut (§5.8, P1484-P1487; equilibrio, sin medir).
    Fixed site_flat_pct;        // slope <= this: «llano», +1
    Fixed site_steep_pct;       // slope > this: «hay que allanar», -1
    Fixed site_water_near_min;  // minutes over the castro's nearest solar <= this: +1
    Fixed site_water_far_min;   // >= this: -1
    Fixed site_stone_near_min;
    Fixed site_stone_far_min;
    std::int32_t site_many_mouths = 7;  // people: the water counts double
    std::int32_t site_few_mouths = 0;   // P1614: below these people the water does not count (CL6)
    std::int32_t site_good_value = 2;   // value >= this and no note at -2: bueno
    std::int32_t site_bad_value = -1;   // value <= this, or a note at -2: malo
    Fixed site_level_days;              // workdays to level, per point of slope over site_flat_pct
    Fixed site_haul_days;               // workdays of hauling, per minute over the castro's nearest stone
    std::int32_t site_wood_pct = 6;     // % less (more) wood in the high-use months per point of shelter
    Fixed site_water_turn_pct;          // % of a turn of «agua y leña» per person and minute over the nearest water
    std::int32_t site_choose_days = 1;  // a hut can be sited by order 404 until opened + this
    std::int32_t site_move_keep_pct = 50;  // P1604: what a moved hut keeps of its tasks of move_keep_mask
};

class ConstructionData {
public:
    std::vector<BuildWorkDef> works;
    std::vector<BuildTaskDef> tasks;
    std::vector<BuildMaterial> materials;
    std::vector<BuildSource> sources;
    std::vector<BuildTool> tools;
    std::vector<BuildSite> sites;
    BuildParams params;
    std::uint16_t season_mask = 0;  // months a house without a dwelling opens a hut
    std::uint16_t winter_mask = 0;  // months a prudent house does not open a shelter
    std::uint16_t repair_mask = 0;  // months of the calendar task reparacion_casas
    std::uint32_t reassignable = 0;  // bit a = agenda activity a (norm 100)
    std::uint32_t field = 0;         // bit a = agenda activity a counted as field
    std::uint8_t build_activity = 0;  // agenda activity "construir"
    std::size_t agenda_places = 0;
    // From habilidades.json (P132): yield and durability by level, the weight of
    // each skill, the quality weights and the skill "construccion".
    std::array<Fixed, skill_code::kLevels> yield{};
    std::array<Fixed, skill_code::kLevels> durability{};
    std::vector<Fixed> skill_weight;
    Fixed quality_level;
    Fixed quality_material;
    Fixed quality_tool;
    Fixed quality_time;
    std::uint8_t building_skill = 0;
    std::uint64_t fingerprint = 0;  // a save of other data is rejected

    // Work definitions by class (the first one), or nullptr.
    const BuildWorkDef* first_of_class(std::uint8_t cls) const noexcept;
    std::uint8_t work_index(const BuildWorkDef* def) const noexcept;
    // Quality grade (0..4) of an effective level.
    std::size_t grade_of(Fixed quality) const noexcept;
};

struct ConstructionLoadResult {
    std::optional<ConstructionData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/construccion.json, resolving agenda places and
// activities, skills and their tasks, epochs and the calendar task
// "reparacion_casas". Mirrors check_construction of tools/validar_datos.py.
ConstructionLoadResult construction_from_json(const json::Value& document, const AgendaData& agenda,
                                              const SkillsData& skills, const FarmingData& farming,
                                              const EpochTable& epochs);
ConstructionLoadResult load_construction(const std::string& path, const AgendaData& agenda, const SkillsData& skills,
                                         const FarmingData& farming, const EpochTable& epochs);

class ConstructionSystem final : public System {
public:
    struct TaskState {
        Fixed required;  // effective hours
        Fixed done;      // effective hours (<= required)
        Fixed hours;     // real hours of the people who did it
        Fixed quality;   // sum of real hours x quality
        friend bool operator==(const TaskState&, const TaskState&) = default;
    };
    struct Work {
        WorkId id = kNoWork;
        std::uint8_t type = 0;  // index in ConstructionData::works
        SettlementId settlement = kNoSettlement;
        PersonId owner = kNobody;  // reference person (kNobody: vacant or common)
        WorkId target = kNoWork;   // repair: the dwelling
        std::int64_t opened = 0;
        std::int64_t habitable_day = -1;
        std::int64_t finished_day = -1;
        std::int64_t closed_day = -1;
        std::uint8_t status = build_code::kBuilding;
        std::uint8_t close_reason = 0;  // event_kind::work_close
        std::uint8_t priority = build_code::kNormal;
        bool paused = false;
        bool urgent_repair = false;  // repair outside its months
        PersonId foreman = kNobody;  // chosen by order 402 (kNobody: the default)
        std::int32_t x_dm = 0;
        std::int32_t y_dm = 0;
        std::int32_t diameter_dm = 0;
        std::int32_t door_deg = 0;
        std::uint8_t cover = 0xFF;  // material index
        Fixed initial;              // share done at the start (P37)
        Fixed real_hours;           // real hours of everybody
        Fixed repair_share;         // repair: the part of the roof it restores
        std::vector<TaskState> tasks;
        // Dwelling.
        Fixed roof;
        Fixed posts;
        Fixed roof_quality;   // effective level
        Fixed posts_quality;  // effective level
        std::int64_t expires = -1;  // shelter
        std::uint8_t condition = build_code::kSound;
        // P1353: the last day a task advanced (the day it opened, at first); -1 unknown (a save
        // made before it: the next day processed sets it). Only read to say why a work stalls.
        std::int64_t advanced = -1;
        friend bool operator==(const Work&, const Work&) = default;
    };
    // Per person (house state written in every member, as the assembly does).
    struct PersonState {
        std::uint8_t housing = build_code::kNoHousing;
        WorkId sleeps_in = kNoWork;
        std::int64_t old_since = -1;  // first day in the old castro of the current stretch
        std::array<std::uint16_t, 2> field_slots{};  // beans, millets windows: field slots planned
        std::array<std::uint16_t, 2> field_moved{};  // of them, moved to the hut by the norm 100
        friend bool operator==(const PersonState&, const PersonState&) = default;
    };
    // A slot of today (derived, not saved): who worked on what.
    struct Assignment {
        PersonId person = kNobody;
        std::uint8_t slot = 0;
        WorkId work = kNoWork;
        std::uint8_t task = 0;  // position in the work's task list
        std::uint8_t place = 0;
        Fixed hours;
        Fixed effective;
    };
    // Diagnostics for the criteria tool (derived, not saved nor hashed).
    struct Stats {
        std::int64_t build_slots = 0;  // morning and afternoon slots of "construir"
        std::int64_t lost_slots = 0;   // of them, without a task
        std::int64_t pile_slots = 0;   // of them, with the loads taken from the pile (P511)
        Fixed pile_hours_saved;        // effective hours the pile saved (the hauling skipped)
        Fixed pile_loads;              // loads taken from the pile
        std::int64_t minors = 0;       // under a task's minimum age assigned (must stay 0)
        std::array<Fixed, 12> repair_hours{};  // real hours of repairs by month
        Fixed hard_hours;                       // difficulty >= 5 when someone of the house could
        Fixed hard_hours_able;                  // of them, done by someone at difficulty - 2 or more
        Fixed roof_restored;                    // sum of the roof restored by repairs (roofs)
        std::int64_t dwelling_days = 0;         // days of standing dwellings
    };

    ConstructionSystem(ConstructionData data, const AgendaSystem* agenda, const DemographySystem* demography,
                       const AssemblySystem* assembly, const FoodSystem* food, const SkillsSystem* skills);

    std::string_view name() const noexcept override { return "construction"; }
    void on_day(World& world) override;
    OrderResult on_order(World& world, const Order& order) override;
    bool has_state() const noexcept override { return !settlements_.empty(); }
    // The needs (owned by the same world, may be null; ADR 0047): the hours of
    // a slot x the work factor of the rest at its start, and the quality of
    // the tired one or two grades lower (P379).
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    // The zones (P511, may be null): a task whose materials come from the pile
    // ("del_monton") takes its loads from the castro's pile of stone and clay
    // as the zones left it yesterday, if it has them, and skips its hauling
    // part ("parte_acarreo"): each effective hour does 1 / (1 - share). The
    // zones take today's loads out of the pile at the end of the day
    // (pile_taken). Nothing is written in the zones.
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    // The mountain (owned by the same world, may be null; M1c, ADR 0075): a
    // roof caught by the fire of a burn yesterday loses its cover this morning
    // (kWorkDamage with work_damage::kFire); the repair opens as after a storm.
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }
    // The conflicts (may be null; ADR 0063 §12.1.6, P728): the hut of a house
    // set aside gets no help of its kin houses.
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // Una vida (P1051, conversacion.md §12.14): the led person with a promise of a hand in the
    // work of another house takes a task of that house's work first, if any she can do (read
    // from LifeSystem::promised_work_house, as the agenda reads promise_in). Only in Una vida.
    void set_life(const LifeSystem* life) noexcept { life_ = life; }
    // Loads taken from a settlement's pile today (derived, not saved).
    Fixed pile_taken(SettlementId settlement) const noexcept;
    // E1 of the economy (economia.md §15.2; ADR 0076), derived and read-only:
    // the loads of the pile the open works of `settlement` still want for
    // their tasks with materials "del_monton" (the reckoning of the hauling,
    // what is left of each task): `in_progress` for the works already begun,
    // `next` for the first one approved and not begun that wants
    // loads (lowest id).
    struct PileDemand {
        Fixed in_progress;
        Fixed next;
    };
    PileDemand pile_demand(SettlementId settlement) const noexcept;
    // The works that needed loads of the pile today and did not find them (derived, not
    // saved nor hashed; conversacion.md §12.3, P923): the work, its task (index in
    // ConstructionData::tasks) and the first material of the pile it needed.
    struct PileShort {
        WorkId work = kNoWork;
        std::uint8_t task = 0;
        std::uint8_t material = 0;
    };
    std::span<const PileShort> pile_short() const noexcept { return pile_short_; }
    // P1353 (calidad-0082.md §16.3): why `work` has not advanced since Work::advanced, read from
    // the state and the plan of the last day processed. Causes, in this order: paused by order,
    // the pile short today, a «no» of the house to an order on it since, no task in its months,
    // nobody of the house on a work today (what the adults of the house do), the house on another
    // work. kNone if it advanced that day, or it is not being built nor lived in with tasks left. Read only.
    struct Stall {
        std::uint8_t why = stall_code::kNone;
        std::int64_t days = 0;                      // days since the last advance
        std::uint8_t material = 0xFF;               // kMaterial, kSeason: the material (0xFF none)
        Fixed loads;                                // kMaterial: loads the work still wants beyond the pile
        std::uint8_t detail = 0;                    // kDeclined: work_decline
        std::uint8_t activity = 0xFF;               // kPeople: what most of the house's adults do (agenda code)
        std::uint8_t activity2 = 0xFF;              // kPeople: the second, if any
        std::uint8_t adults = 0;                    // kPeople: adults of the house
        bool all_same = false;                      // kPeople: every slot of every adult is `activity`
        PersonId adult = kNobody;                   // kPeople: the adult, if only one
        WorkId other = kNoWork;                     // kOtherWork
    };
    Stall stall_reason(const World& world, const Work& work) const;
    // The loads of the pile `work` still wants beyond what the pile has (0 if it has
    // them): the «unas N cargas» of a stall for material and of P1407's «va despacio».
    Fixed loads_beyond_pile(const Work& work) const noexcept;

    // Switches the construction on for `settlement` today: every house opens its
    // hut with part of it done (P37) and sleeps as P314 says. Call it after the
    // people are there and before the agenda plans the day. False if already on
    // or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;
    // Whether a proposal kind is carried out here (100).
    static bool executes(std::uint32_t kind) noexcept;

    // For the agenda (P318): flags of each person (index id - 1) from the state
    // at the start of `day`, with the agenda's households of that day.
    void plan_view(const World& world, std::int64_t day, std::span<const PersonId> household,
                   std::vector<BuildPlanView>& out) const;
    // For the food (P315): share L of the field slots of `members` moved to the
    // huts by the norm 100 in the window before a spring sowing (0 beans, 1
    // millets), 0..1.
    Fixed field_share_lost(std::span<const PersonId> members, std::size_t sowing) const noexcept;
    // For the assembly (sin_techo, contract §5.2): 1 - progress of the house's
    // hut toward habitable, 0 if it sleeps under its own roof or with kin.
    Fixed roofless(std::span<const PersonId> members) const noexcept;
    // Houses of `settlement` that do not sleep under their own roof nor with
    // kin (campaign P267), on the last day processed.
    std::int32_t houses_without_roof(const World& world, SettlementId settlement) const;

    // ---- The site of a hut (construccion.md §5.8, P1480-P1489).
    // One solar for one house: whether it can take the hut, its four notes, value, state, the
    // main reason and its place among the house's marked ones (1-3, 0 none).
    struct SiteValue {
        std::size_t site = solar_code::kNoSite;  // index in ConstructionData::sites
        std::uint8_t free = solar_code::kFree;
        WorkId work = kNoWork;                   // kTaken: the work on it
        std::array<std::int32_t, solar_code::kCriteria> notes{};
        std::int32_t value = 0;
        std::uint8_t state = solar_code::kFair;
        std::uint8_t reason = solar_code::kNoReason;  // P1605: the note in favour most over the free ones' median
        std::uint8_t rank = 0;
        // P1618: the house's own old hut (a twisted dwelling of its house) stands here; for that house
        // the solar is free («Donde estaba la vieja: el suelo ya está hecho.»), `work` is the old hut,
        // and if it is not bad it is the first marked one.
        bool old = false;
    };
    // The one definition the house that chooses alone (find_site), the text and Unreal read:
    // the open solars (site_open) of `settlement`'s castro in list order, valued for the house of `member` (its
    // mouths: the water) and a hut of `diameter_dm`. The house's own hut never takes its
    // solar; with `provisional`, neither do the huts of other houses still in their window of
    // order 404 (the card of the year 1: «querían el mismo»). The solars of `also_taken` (the
    // choices of other houses the text has sent for tomorrow) count as taken. Read only.
    std::vector<SiteValue> site_values(const World& world, SettlementId settlement, PersonId member,
                                       std::int32_t diameter_dm, bool provisional,
                                       std::span<const std::size_t> also_taken = {}) const;
    // The solar (index in ConstructionData::sites) at a work's place, or solar_code::kNoSite.
    std::size_t site_of(const Work& work) const noexcept;
    // Whether a solar is offered in `settlement` today (P1603: "desde_anio" against the years since
    // the castro was founded). Always with colocar off (set_sites(false)): the list of before.
    bool site_open(const World& world, SettlementId settlement, std::size_t site) const noexcept;
    // Whether a work has any task begun (P1604: the hut of the founding, «Ya está empezada aquí»).
    static bool begun(const Work& work) noexcept;
    // Whether a hut can still be sited by order 404 on `day` (built, not begun before its
    // window: opened + sitio_elegir_dias).
    bool in_site_window(const Work& work, std::int64_t day) const noexcept;
    // The house's hut in its window on `day` (lowest id), or nullptr.
    const Work* window_hut(const World& world, PersonId member, std::int64_t day) const;
    // The extra workdays a solar puts on a hut (levelling and hauling, P1484), for the sheet
    // and the criteria.
    Fixed site_level_days(std::size_t site) const noexcept;
    Fixed site_haul_days(std::size_t site) const noexcept;
    // P1618: the old hut of `member`'s house standing on `site` (a twisted dwelling of the house, the
    // one it has to raise again), or nullptr; `except`, a work that does not count. Rebuilt there,
    // the hut has no levelling (the ground is made); the old one is taken down when the window of
    // the new one ends, and the house sleeps elsewhere until the new one is habitable.
    const Work* old_hut_on(PersonId member, std::size_t site, WorkId except = kNoWork) const;
    // The minutes of the castro's nearest solar to the water and to the stone.
    Fixed nearest_water(std::string_view castro) const noexcept;
    Fixed nearest_stone(std::string_view castro) const noexcept;
    // The consequences the others read, from the solar of the house's dwelling (where it sleeps,
    // PersonState::sleeps_in, if it is a hut on a solar): the factor of the wood of the
    // high-use months (the zones, burn_wood: 1 - shelter x sitio_lena_abrigo_pct) and the
    // chance of one more turn of «agua y leña» (the agenda). 1 and 0 without a solar.
    Fixed winter_wood_factor(std::span<const PersonId> members) const noexcept;
    Fixed water_turn_chance(std::span<const PersonId> members) const noexcept;

    // The «before» of colocar for the criteria (galsim_build_criteria --colocar): false, every hut
    // to the first free solar and no solar weighs. Not state (not saved): on by default.
    void set_sites(bool on) noexcept { sites_ = on; }
    bool sites() const noexcept { return sites_; }

    // Queries.
    std::span<const Work> works() const noexcept { return works_; }
    const Work* find(WorkId id) const noexcept;
    // P1164, P1165 (Una vida): whether some task of `work` can be worked in `month` (0 = January)
    // by the calendar: requirements done, work left, material in season, not paused. Read only.
    bool workable(const Work& work, std::int32_t month) const noexcept { return available(work, month) != 0; }
    const PersonState* person(PersonId id) const noexcept;
    // Today's task of a person in a slot (P311), or nullptr.
    const Assignment* task_of(PersonId id, std::size_t slot) const noexcept;
    std::span<const Assignment> today() const noexcept { return today_; }
    std::int64_t worked_day() const noexcept { return worked_day_; }
    // DU12a (ADR 0033): the last day processed (its day, tasks, pile taken and
    // pile short) as bytes, out of the world's save and hash, for the text's
    // envelope: a loaded game says why a work stalls as without cutting.
    // load_day rejects bytes that do not fit the loaded `world` and then keeps
    // nothing (day_memory.cpp).
    std::vector<std::byte> save_day() const;
    bool load_day(const World& world, std::span<const std::byte> bytes);
    // Progress of a work, 0..1000 (effective hours done / required).
    std::int32_t progress(const Work& work) const noexcept;
    // Progress toward habitable, 0..1000.
    std::int32_t habitable_progress(const Work& work) const noexcept;
    // Quality of a task (effective level) and its grade; 0 if not started.
    Fixed task_quality(const Work& work, std::size_t task) const noexcept;
    // Foreman of a work today (order 402 or the default), or kNobody.
    PersonId foreman_of(const World& world, const Work& work) const;
    // P1828: what order 402 (`person` leads `work`) gets on `day`, with the houses of that day:
    // order_reason::kNone (it passes), kInvalidTarget (no such work, or closed, finished or
    // common), kInvalidParams (not a living adult of the work's house) or kDeclined (the house
    // says no: `decline` = work_decline::kNotSkilled, `current` the one who knows more). The one
    // check of on_order and of the text when the order is written (P686).
    struct ForemanCheck {
        std::uint32_t reason = order_reason::kNone;
        std::uint32_t decline = 0;
        PersonId ref = kNobody;      // the head of the work's house
        PersonId current = kNobody;  // who leads it now, or would by default
        std::vector<PersonId> adults;  // the adults of the house, who may lead it
    };
    ForemanCheck foreman_check(const World& world, WorkId work, std::int64_t person, std::int64_t day) const;
    const Stats& stats() const noexcept { return stats_; }
    const ConstructionData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

    struct ForcedNorm {
        std::int64_t day = 0;
        SettlementId settlement = kNoSettlement;
        std::array<std::int64_t, 2> params{};
        friend bool operator==(const ForcedNorm&, const ForcedNorm&) = default;
    };

private:
    struct House {
        PersonId id = kNobody;   // household id
        PersonId ref = kNobody;  // head (or lowest member)
        std::vector<PersonId> members;
        WorkId dwelling = kNoWork;  // in use
        std::uint8_t housing = build_code::kNoHousing;
    };
    struct Norm {
        bool found = false;
        std::int64_t day = 0;
        std::array<std::int64_t, 2> params{};
    };

    // The houses of `settlement` with the given households (index id - 1).
    void collect_houses(const World& world, SettlementId settlement, std::span<const PersonId> household,
                        std::int64_t day, std::vector<House>& out, std::vector<std::uint32_t>& house_of) const;
    Norm norm(SettlementId settlement, std::int64_t day) const;
    std::int32_t norm_pct(const Norm& n, std::int64_t day) const noexcept;
    // Bit p = task position p is available today (requirements done, work left,
    // material in season, not paused, repair months).
    std::uint32_t available(const Work& work, std::int32_t month) const noexcept;
    std::uint32_t done_mask(const Work& work) const noexcept;
    bool is_dwelling(const Work& work) const noexcept;
    bool has_roof(const Work& work) const noexcept;
    std::optional<std::int32_t> kin_gens(const People& people, PersonId a, PersonId b) const;
    PersonId heir_of(const World& world, PersonId owner, SettlementId settlement) const;
    WorkId open_work(World& world, std::uint8_t type, SettlementId settlement, PersonId owner, std::int32_t x_dm,
                     std::int32_t y_dm, std::int32_t diameter_dm, std::int32_t door_deg, std::uint8_t cover);
    // The first free open solar of the list, else the rings. `spare_offer` (a shelter, P1603): first
    // the solars not offered yet to the huts (the second enclosure in the year 1), then the open ones.
    bool find_site(const World& world, SettlementId settlement, std::int32_t diameter_dm, std::int32_t& x,
                   std::int32_t& y, bool spare_offer = false) const;
    // P1487: the house's first marked solar (site_values), else the rings of find_site.
    bool find_house_site(const World& world, SettlementId settlement, PersonId member, std::int32_t diameter_dm,
                         std::int32_t& x, std::int32_t& y) const;
    // The castro of a settlement in the solars' list (by name, letters folded; else the first).
    std::string site_castro(const World& world, SettlementId settlement) const;
    // Moves the extra workdays of a hut from the solar `from` to the solar `to` (kNoSite: none).
    void move_site_hours(Work& work, std::size_t from, std::size_t to) const;
    // Order 404 (P1487): the hut in its window goes to the solar; a provisional hut there goes
    // to its next marked one.
    OrderResult site_order(World& world, const Order& order);
    bool site_free(SettlementId settlement, std::int32_t x, std::int32_t y, std::int32_t diameter_dm,
                   WorkId ignore) const;
    void update_housing(World& world, SettlementId settlement, std::int64_t today);
    Fixed level_yield(std::int32_t level, std::size_t skill) const noexcept;
    Fixed contribution_quality(std::int32_t level, bool haste) const noexcept;
    void close(World& world, Work& work, std::uint32_t reason);
    void process(World& world, SettlementId settlement);
    // The loads of the pile a work still wants for its tasks (pile_demand, by work).
    Fixed pile_loads_left(const Work& work) const noexcept;

    ConstructionData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const LifeSystem* life_ = nullptr;
    // Loads taken from the pile today, by settlement (derived, cleared each day).
    std::vector<std::pair<SettlementId, Fixed>> pile_today_;
    std::vector<PileShort> pile_short_;
    std::vector<SettlementId> settlements_;  // sorted
    std::vector<Work> works_;                // index = id - 1
    std::vector<PersonState> people_;        // index = PersonId - 1
    std::vector<ForcedNorm> forced_;
    // Derived (not saved).
    std::vector<Assignment> today_;
    std::int64_t worked_day_ = -1;
    Stats stats_;
    mutable std::vector<std::pair<std::uint64_t, std::int8_t>> kin_cache_;  // (a, b) -> gens or -1; sorted
    bool sites_ = true;  // set_sites (not state)
    // Order 404 (derived, only while the orders of one day apply): the huts sited today.
    std::int64_t sited_day_ = -1;
    std::vector<WorkId> sited_;
    // P1604 (derived, same day): each hut moved today as it was before its first move, so that the
    // last order of the day decides (back to its solar: as it was; elsewhere: from zero once).
    struct Moved {
        WorkId work = kNoWork;
        std::int32_t x_dm = 0;
        std::int32_t y_dm = 0;
        std::size_t from = solar_code::kNoSite;
        std::vector<TaskState> tasks;
        Fixed initial;
    };
    std::vector<Moved> moved_;
    // Puts `work` at (x, y) with the rule of P1604 (from its state before today's first move).
    void move_hut(Work& work, std::int32_t x_dm, std::int32_t y_dm);
    // Scratch buffers.
    std::vector<House> houses_;
    std::vector<std::uint32_t> house_of_;
};

}  // namespace galsim
