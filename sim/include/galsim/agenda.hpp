#pragma once

// The daily agenda (design P38, docs/diseno/un-ano-en-castrolandin.md §3.5-§3.6,
// ADR 0026): for every living person with a home, each day, an activity and a
// place in each of the three slots of the day (morning, afternoon and the
// evening by the hearth), plus an optional secondary activity done at the same
// time (spinning while herding). It is what Unreal shows and what the text
// prototype tells.
//
// Data: data/actividades.json ({"esquema": "agenda"}), which refers to the
// seasonal tasks of data/calendario.json. Activity, place and slot codes are
// fixed: they are only ever appended, never renumbered (Unreal maps each code to
// an animation and a sound).
//
// How a day is planned (provisional, until houses, hours and fields exist):
//  1. Families: a couple with their unmarried children; an unmarried person
//     stays in the family of their mother (or father) while they live in the
//     same settlement. Following ADR 0012 §2, a couple without children of
//     their own here lives with his parents (or else hers), an elder without
//     a living partner (or a couple where both are elders) lives with their
//     eldest adult child, someone never in a union with no parent here lives
//     with their eldest sibling, and an orphan child with no adult among those
//     (alone or with siblings under age) lives with the nearest adult relative (kinship), or else with the
//     family with the most adults. This is the household of the agenda until
//     the houses of ADR 0012 reach the core.
//  2. Fixed tasks ("demanda" records, in file order): per family (grinding,
//     water and firewood, minding small children, cooking) and per settlement
//     (herding by turns of houses, one person all day for every N families,
//     chosen inside the house on duty). A house task with "personas_por_turno"
//     falls on a given day with probability family size / that number. Minding
//     children is skipped when someone of the minding age is already near home
//     in that slot. Who does a task is drawn weighted by (custom x capacity)
//     raised to "exponente_tareas_fijas"; nobody below "capacidad_minima_fija"
//     gets it while someone in the pool reaches it.
//     A family without a woman or girl to keep the hearth, or without anyone
//     strong enough for water and firewood, is helped by another family of
//     the settlement (the nearest kinswoman's, or else the one with the fewest
//     mouths): its "hogar" and "brazos" tasks are drawn in that family, which
//     counts the guests in "personas_por_turno" (P83).
//  3. Feast days: only the tasks the feast keeps ("mantiene") run; everyone
//     else gathers where the feast says, in every slot, with no secondary.
//  4. Everyone else, in each daytime slot, picks among the seasonal activities
//     active this month (calendar tasks) and rest, weighted by the variant's
//     weight, the custom of their sex and age group (a tendency, never a rule:
//     ADR 0008) and their strength or dexterity for their age.
//  5. Evening: only activities near home (spinning, grinding, caring,
//     gathering, resting).
//  6. Secondary activities: a combination applies when the person's tendency
//     times capacity in the secondary activity reaches a threshold.
//  7. Children below the working age rest wherever their mother is.
// Restrictions: the last stretch of a pregnancy and the days after a birth, no
// strength tasks and only near home; with a baby under a year, only near home.
//
// Mourning (P854-P856, un-ano-en-castrolandin.md §3.6 ter): the members of
// edad_trabajo or more of the house of someone who died in the player's
// castro (the house the dead had in the last plan) are in mourning dias_duelo
// days from the day after the death (dias_duelo_faena in the harvest). After
// the fixed tasks, every slot still free is "duelo" at home; the morning of
// the first day "fuera" (the rite, without a place). A feast does not take
// them. The evening of the first day the dead's kin of other houses and one
// person of every other house gather at its door (P1546, "reunirse" at home,
// house_at gives the dead's house).
//
// Determinism: draws come from streams keyed by (purpose, settlement or person,
// day); people, families and settlements are visited in id order.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/farming.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConflictSystem;
class ConstructionSystem;
class DemographySystem;
class NeedsSystem;
class LifeSystem;
class MountainSystem;
class SkillsSystem;
class ConflictSystem;
class ZonesSystem;

// What the agenda counted for a zone in a day slot (ADR 0055; derived, not
// saved): people asked, people sent and, if fewer, why (zone_code::kWhy...)
// and the protected activity behind kWhyBusy.
struct ZoneSlotDay {
    std::uint8_t asked = 0;
    std::uint8_t got = 0;
    std::uint8_t why = 0;
    std::uint8_t busy = 0xFF;
};

// What the construction tells the agenda about a person for a day
// (ConstructionSystem::plan_view, ADR 0043): flags build_code::kView..., the
// priority of the work the person would go to (1 urgent, 2 normal, 3 calm)
// and the chance in % that the norm 100 moves a reassignable slot to the hut.
struct BuildPlanView {
    std::uint8_t flags = 0;
    std::uint8_t priority = 2;
    std::uint8_t norm_pct = 0;
};

namespace agenda_code {
// Slots (fixed by the design: the code relies on their meaning).
inline constexpr std::uint8_t kMorning = 0;
inline constexpr std::uint8_t kAfternoon = 1;
inline constexpr std::uint8_t kEvening = 2;
inline constexpr std::size_t kSlots = 3;
// Activity 0 is always "descansar" and place 0 always "casa".
inline constexpr std::uint8_t kRest = 0;
inline constexpr std::uint8_t kHome = 0;
// No activity: dead, without a home, or no plan yet.
inline constexpr std::uint8_t kNone = 0xFF;
// Whether bit `slot` of a slot mask is set.
constexpr bool has_slot(std::uint8_t mask, std::size_t slot) noexcept {
    return slot < 8 && ((static_cast<unsigned>(mask) >> slot) & 1U) != 0;
}
}  // namespace agenda_code

// Why a slot order (600) of the led person cannot be done (check_slot; contract
// §12, V9). Fixed codes: the text turns them into words.
namespace slot_check {
inline constexpr std::uint8_t kOk = 0;
inline constexpr std::uint8_t kNobody = 1;    // dead, without a home, or no agenda in the castro
inline constexpr std::uint8_t kSlot = 2;      // the activity is not done in that slot
inline constexpr std::uint8_t kAge = 3;       // too young for the activity
inline constexpr std::uint8_t kSeason = 4;    // not in that place this month
inline constexpr std::uint8_t kNearHome = 5;  // late pregnancy or a baby: only near home
inline constexpr std::uint8_t kStrength = 6;  // late pregnancy or just given birth: no strength tasks
inline constexpr std::uint8_t kPlace = 7;     // never done in that place (kSeason: not this month)
}  // namespace slot_check

// Conversations (order 603, §14). Fixed codes.
namespace talk_code {
inline constexpr std::uint8_t kHowAreYou = 1;
inline constexpr std::uint8_t kHelp = 2;
inline constexpr std::uint8_t kCareForMe = 5;
// Reactions to "how are you" (high byte of a kConversation value).
inline constexpr std::uint8_t kFine = 0;
inline constexpr std::uint8_t kTired = 1;
inline constexpr std::uint8_t kIll = 4;
inline constexpr std::uint8_t kAbsent = 5;  // not in the same slot and place: no conversation
// Why a request for help was turned down (high byte of a kHelpAsked value).
inline constexpr std::uint8_t kYes = 0;
inline constexpr std::uint8_t kFixedTask = 1;  // a fixed task of the house in the next slot
inline constexpr std::uint8_t kWornOut = 2;    // exhausted (or in bed)
inline constexpr std::uint8_t kTooYoung = 3;   // under 12
inline constexpr std::uint8_t kNotThere = 4;   // not in the same slot and place
inline constexpr std::uint8_t kRather = 5;     // could, but would rather not (the draw)
inline constexpr std::uint8_t kNoLater = 6;    // asked in the evening: no next slot
}  // namespace talk_code

// Conditions of a variant ("condicion"; ADR 0026, 0043). Fixed codes.
namespace variant_condition {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kNewSettlement = 1;  // "castro_nuevo": first dias_castro_nuevo days
// With the construction on in the person's castro (P318), the house (or a
// roofless kin house it helps) has a hut or shelter with a task available
// ("obra_casa"), a repair ("obra_reparacion") or any of them ("obra"), as the
// construction saw it at the start of the day. Without it, "obra_casa" is
// "castro_nuevo" and the other two always hold, so worlds without
// construction plan as before.
inline constexpr std::uint8_t kHouseWork = 2;
inline constexpr std::uint8_t kRepairWork = 3;
inline constexpr std::uint8_t kAnyWork = 4;
}  // namespace variant_condition

enum class Effort : std::uint8_t { None, Strength, Dexterity };
enum class Noise : std::uint8_t { None, Soft, Loud };
enum class DemandScope : std::uint8_t { House, Settlement };

// Age groups for the custom weights.
enum class AgeGroup : std::uint8_t { Girl = 0, Boy = 1, Woman = 2, Man = 3 };

struct AgendaSlotDef {
    std::string id;
    std::string name;
    std::array<std::int32_t, 12> minutes{};  // by month, 0 = January
};

struct AgendaPlace {
    std::string id;
    std::string name;
    bool near_home = false;
};

struct ActivityVariant {
    std::uint8_t place = agenda_code::kHome;
    std::uint16_t month_mask = 0x0FFF;  // bit m = active in month m (0 = January)
    Fixed weight;                        // free-choice weight; 0 = only as a fixed task
    std::uint8_t condition = variant_condition::kNone;  // "condicion"
    bool active_in(std::int32_t month) const noexcept {
        return month >= 0 && month < 12 && ((static_cast<unsigned>(month_mask) >> month) & 1U) != 0;
    }
};

struct Activity {
    std::string id;
    std::string name;
    Effort effort = Effort::None;
    std::int32_t min_age = 0;
    std::array<Fixed, 4> tendency{};  // indexed by AgeGroup
    std::uint8_t slot_mask = 0;       // bit s = allowed in slot s
    Fixed evening_weight;             // weight in the evening (slot kEvening)
    std::vector<ActivityVariant> variants;
    Noise noise = Noise::None;
    bool allowed_in(std::size_t slot) const noexcept { return agenda_code::has_slot(slot_mask, slot); }
};

struct ActivityCombination {
    std::uint8_t primary = 0;
    std::uint8_t secondary = 0;
    std::uint8_t slot_mask = 0;
    Fixed yield;  // share of the secondary's normal output
};

struct AgendaDemand {
    std::string id;
    std::uint8_t activity = 0;
    DemandScope scope = DemandScope::House;
    std::uint8_t slot_mask = 0;
    bool only_with_children = false;    // house: only if it has a child under the working age
    std::int32_t per_house = 1;         // house: people per family
    std::int32_t houses_per_person = 1; // settlement: one person per this many families (rounded up)
    std::int32_t people_per_turn = 0;   // house: falls with chance size / this (capped at 1); 0 = every day
    bool needs_hearth = false;          // house: "hogar" (done by the host for a family with no hearth)
    bool needs_arms = false;            // house: "brazos" (done by the host for a family with no arms)
    bool water = false;                 // "agua_y_lena": the construction adds a turn for a solar far from the water
};

struct CapacityBand {
    std::int32_t from_age = 0;
    Fixed strength;
    Fixed dexterity;
};

struct Feast {
    std::string id;
    std::int32_t month = 0;  // 0 = January
    std::int32_t day = 1;    // 1-based day of the month
    std::uint8_t activity = 0;
    std::uint8_t place = 0;
    std::uint32_t kept_demands = 0;  // bit d = demand d still runs on the feast day
    // Optional slots with their own activity and place ("franjas"; the first
    // pastures take the cattle out in the morning, §3.6 bis): bit s of
    // slot_mask, then slot_activity[s] and slot_place[s].
    std::uint8_t slot_mask = 0;
    std::array<std::uint8_t, agenda_code::kSlots> slot_activity{};
    std::array<std::uint8_t, agenda_code::kSlots> slot_place{};
};

// Named parameters ("parametro" records; kParameters in agenda.cpp and its twin
// AGENDA_PARAMETERS in tools/validar_datos.py).
struct AgendaParams {
    std::int32_t work_age = 6;             // years
    std::int32_t adult_age = 16;           // years
    std::int32_t late_pregnancy_days = 60;
    std::int32_t postpartum_days = 40;
    std::int32_t lying_in_days = 10;       // dias_parida (P1287): the first days after a birth, no work at all, with one other adult woman in her house
    std::int32_t lying_in_alone_days = 6;  // dias_parida_sola (P1637): the same with no other adult woman
    std::int32_t lying_in_two_days = 14;   // dias_parida_dos (P1637): with two or more
    std::int32_t nursing_days = 365;
    std::int32_t elder_with_children_age = 60;  // years
    std::int32_t minding_age = 8;               // years: can mind small children
    std::int32_t sibling_minding_age = 14;      // years: up to this age a sibling is put to mind first (P505)
    std::int32_t fixed_task_exponent = 2;       // 1..2
    Fixed min_fixed_capacity;                   // 0..1
    std::int32_t new_settlement_days = 365;
    std::int32_t hearth_age = 12;               // years: a woman or girl keeps the hearth (P83)
    std::int32_t max_host_kinship = 4;          // generations up_a + up_b to a host kinswoman (P83)
    Fixed combine_threshold;               // 0..1
    std::int32_t mourning_days = 0;             // dias_duelo (P854): 0 = no mourning at all
    std::int32_t mourning_harvest_days = 0;     // dias_duelo_faena: in the harvest
    std::int32_t wake_age = 14;                 // edad_reunion_duelo (P1546): kin at the door from this age
    std::int32_t wake_kinship = 4;              // parentesco_reunion_duelo: up_a + up_b to the dead
};

class AgendaData {
public:
    std::vector<AgendaSlotDef> slots;
    std::vector<AgendaPlace> places;
    std::vector<Activity> activities;
    std::vector<ActivityCombination> combinations;
    std::vector<AgendaDemand> demands;
    std::vector<CapacityBand> capacity;  // ascending from age 0
    std::vector<Feast> feasts;
    AgendaParams params;

    // Strength or dexterity for an age (1 for Effort::None).
    Fixed capacity_for(std::int64_t age_years, Effort effort) const noexcept;
    const Activity* find_activity(std::string_view id) const noexcept;
    const AgendaPlace* find_place(std::string_view id) const noexcept;
};

struct AgendaLoadResult {
    std::optional<AgendaData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/actividades.json. Mirrors the structural rules of
// tools/validar_datos.py the core relies on: exactly the slots manana, tarde and
// velada with codes 0-2; dense codes in file order for places and activities
// (activity 0 "descansar", place 0 "casa"); known efforts, noises, age groups,
// slots, places and calendar tasks (from `farming`); months 1-12; non-negative
// weights and tendencies above zero; evening activities with a near-home
// variant and an evening weight; combinations, demands and feasts that refer to
// existing activities and places; a contiguous capacity curve from age 0; and
// every named parameter.
AgendaLoadResult agenda_from_json(const json::Value& document, const FarmingData& farming);

// Reads `path` (normally data_dir + "/actividades.json").
AgendaLoadResult load_agenda(const std::string& path, const FarmingData& farming);

// Provisional households on day `today` (step 1 above; ages are taken on that
// day): for every person (index id - 1), the id of their household, which is
// its lowest member, or kNobody for the dead and those without a home. The one
// definition of a house for the agenda, the text prototype and the assembly
// until the houses of ADR 0012 reach the core (P93).
std::vector<PersonId> provisional_households(const World& world, const AgendaParams& params,
                                             const DemographySystem* demography, std::int64_t today);

// What a person does in one slot of the day.
struct SlotPlan {
    std::uint8_t activity = agenda_code::kNone;
    std::uint8_t place = agenda_code::kHome;
    std::uint8_t secondary = agenda_code::kRest;  // kRest (0) = no secondary activity
    friend bool operator==(const SlotPlan&, const SlotPlan&) = default;
};

using DayPlan = std::array<SlotPlan, agenda_code::kSlots>;

class AgendaSystem final : public System {
public:
    // `demography` (owned by the same world, may be null) gives partners and
    // pregnancies; without it everyone is single and nobody is pregnant.
    AgendaSystem(AgendaData data, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "agenda"; }
    void on_day(World& world) override;
    // The orders of the led person (contract §12, B1; ADR 0050): 600 (a slot)
    // and 603 (talk). They are put on top of the plan after everyone is planned
    // (P385): nobody else moves, and the task left is not done that day.
    OrderResult on_order(World& world, const Order& order) override;
    // Whether `id` could do `activity` at `place` in `slot` today
    // (slot_check::kOk) or why not: the same checks as for anyone (§12, V9).
    std::uint8_t check_slot(const World& world, PersonId id, std::size_t slot, std::uint8_t activity,
                            std::uint8_t place) const;
    // What the agenda expected of a person in a slot today before the orders
    // of the led person and the help asked (§13; derived, not saved): the plan
    // itself for everyone else.
    const SlotPlan* expected(PersonId id, std::size_t slot) const noexcept;

    // A disabled agenda plans nothing and has no state, so it stays out of the
    // world hash: worlds that never enable it keep their hashes (ADR 0026).
    // Enabling it does not plan today: call plan_today() for that.
    void set_enabled(bool enabled);
    bool enabled() const noexcept { return enabled_; }
    // The skills (owned by the same world, may be null): who knows a task is
    // more likely to do it, x (base + por_nivel x level) of its main skill
    // (P136, ADR 0037). The agenda only reads the levels: it writes nothing
    // and draws from its own streams, so it is still pure output.
    void set_skills(const SkillsSystem* skills) noexcept { skills_ = skills; }
    // The construction (owned by the same world, may be null): the variants
    // with a work condition weigh only where the house has a work, times its
    // priority, and the norm 100 moves reassignable slots of roofless houses
    // to "construir" with its own stream (P315, P318; ADR 0043). The agenda
    // reads the state of the construction at the start of the day (the day
    // before) and still writes nothing.
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    // The needs (owned by the same world, may be null; P380, ADR 0047): with a
    // rest below umbral_muy at the start of the day, the weight of resting in
    // the free choice x descanso_peso_cansada; below umbral_agotada, only the
    // fixed tasks and rest. The agenda reads the level left by last night.
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    // The way of playing (owned by the same world, may be null; ADR 0053):
    // the led person's routines (order 605) go on top of her plan every day
    // they fit, like an order 600 of that day that does not come.
    void set_life(const LifeSystem* life) noexcept { life_ = life; }
    // The zones (owned by the same world, may be null; ADR 0055): people on an
    // errand are planned first at its place all day (their house has one pair
    // of arms less); after the free choice, each open common zone in its
    // season takes the people it asks from the free slots of rest and chores
    // that can wait (houses with fewer turns first, then a draw from its own
    // stream), and a field zone takes one of its house. The agenda reads the
    // zones as they were at the start of the day and still writes nothing.
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    // Stage 4a of C1, through set_conflicts below: the party out (perseguir,
    // «fuera»), the slots «En peligro» (nobody works away from the castro)
    // and the night watch of «Atentos» (vigilar_noche at the croa, a house's turn).
    // Who watches tonight (kNobody: nobody). Derived, never saved.
    PersonId watcher() const noexcept { return watcher_; }
    // The conflicts (owned by the same world, may be null; ADR 0063 §12.1.6,
    // P728): a house set aside gets no kin of another house to mind its small
    // children unless nobody of the house can (Iria), and its people go last
    // to the turns of the zones. Read as they were at the end of yesterday.
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // Derived from the day's planning like moved_from (not saved): the zone a
    // day slot (0 morning, 1 afternoon) was sent to (0 if none), and what the
    // agenda counted for a zone in a slot (nullptr if no such zone today).
    std::uint32_t zone_tag(PersonId id, std::size_t slot) const noexcept;
    const ZoneSlotDay* zone_day(std::uint32_t zone, std::size_t slot) const noexcept;
    // Who went for wood on their own today because the woodpile was short
    // (P510; derived, ascending ids).
    std::span<const PersonId> wood_runners() const noexcept { return wood_runners_; }
    // The mountain (owned by the same world, may be null; ADR 0075): the
    // fields to clear (MountainSystem::clear_jobs, as at the end of
    // yesterday) take, each free morning of their months, up to `people`
    // adults of the house (rozar_edad_min-max, from what can wait, as the
    // wood runners) to «rozar» at the field's place (purpose 10). Derived,
    // not saved: who and for which field (field order, then person).
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }
    // The assembly (owned by the same world, may be null): the player's castro
    // (mourning is only kept there) and who heads a house (head_of, the one
    // who goes to the door of a house in mourning, P1546). Read only.
    void set_assembly(const AssemblySystem* assembly) noexcept { assembly_ = assembly; }
    // M1b: a field with «rozar ya» (721) also in the afternoon, and the paths
    // to open (722; `path`, field = the site) with adults of the castro.
    struct Clearer {
        PersonId person = kNobody;
        std::uint8_t field = 0;  // index into MountainSystem::fields(), or the site of a path
        std::uint8_t slot = agenda_code::kMorning;
        bool path = false;
    };
    std::span<const Clearer> clearers() const noexcept { return clearers_; }
    // The crew of today's burn (MountainSystem::burn_job, M1b; purpose 11):
    // «quemar» at the site's place in the afternoon and, if free, the morning
    // (the firebreak); adults of the houses with most free arms, or of the
    // field's house and its kin (two generations). Derived, ascending ids.
    std::span<const PersonId> burners() const noexcept { return burners_; }
    bool wood_runner(PersonId id) const noexcept;
    bool has_state() const noexcept override { return enabled_; }

    // Mourning (P854-P856). State, saved after the plans only when there is
    // some (worlds without a death keep their saves and hashes): one entry per
    // person in mourning, ascending ids, kept until its last day has passed.
    struct Mourner {
        PersonId person = kNobody;
        PersonId dead = kNobody;  // the last death mourned
        std::int64_t first = 0;   // the day after the death: the rite in the morning, the gathering in the evening
        std::int64_t last = 0;    // the last day (shortened by the harvest: dias_duelo_faena)
        friend bool operator==(const Mourner&, const Mourner&) = default;
    };
    std::span<const Mourner> mourners() const noexcept { return mourners_; }
    // P1601 (ADR 0063 §21.31.5): the house of someone who died since the last
    // plan, the one he lived in (his provisional house in that plan): one
    // definition for the mourning, the wake and the claim for his life.
    // Derived, not saved (filled at the start of each plan from the saved
    // houses); kNobody if he did not die in that window.
    PersonId house_at_death(PersonId dead) const noexcept;
    // The person's mourning if `day` lies in it (first <= day <= last), else nullptr.
    const Mourner* mourning(PersonId id, std::int64_t day) const noexcept;
    // A house in mourning on the planned day (derived from the plan, not
    // saved; household id of the planned day): its first and last days and the
    // dead. nullptr if it is not in mourning.
    struct MourningHouse {
        PersonId house = kNobody;
        PersonId dead = kNobody;
        std::int64_t first = 0;
        std::int64_t last = 0;
    };
    const MourningHouse* house_mourning(PersonId house) const noexcept;
    std::span<const MourningHouse> mourning_houses() const noexcept { return mourning_houses_; }
    // P1546: the house in mourning at whose door `id` gathers this evening
    // (household id of the planned day), or kNobody. Derived, not saved;
    // house_at gives it for the evening.
    PersonId wake_of(PersonId id) const noexcept;
    // P1548: the house of a child born yesterday where `id` (its kin of
    // edad_reunion_duelo or more, of another house) is this evening, or
    // kNobody. Derived like wake_of; house_at gives it for the evening.
    PersonId birth_visit_of(PersonId id) const noexcept;
    // ADR 0104 (P1840): the house at whose door `id` meets this evening for a dispute you
    // mediated or settled today (its household id; in the croa, its own), or kNobody.
    // Derived like wake_of; house_at gives it for the evening (kNobody there in the croa).
    PersonId plea_meet_of(PersonId id) const noexcept;
    // ADR 0104 (P505): a small child that goes along to that meeting, nobody of its house staying home (kNobody: no).
    PersonId plea_along_of(PersonId id) const noexcept;
    // Whether `slot` of `id` was left to free choice in the last plan (scratch of
    // plan_today, not saved; the gathering at the door takes it: J1, P1625).
    bool slot_free(PersonId id, std::size_t slot) const noexcept;
    // Whether `day` is a harvest day for the mourning (month VII-IX with
    // segar_trillar in season): mourning lasts dias_duelo_faena there.
    bool harvest_day(std::int32_t day_of_year) const noexcept;

    // Plans today for every living person with a home (replaces the plan).
    void plan_today(const World& world);

    // Today's plan of a person in a slot, or nullptr (no plan: disabled, dead,
    // without a home, unknown id or slot).
    const SlotPlan* plan(PersonId id, std::size_t slot) const noexcept;
    // Day the current plan was made for (-1 if none).
    std::int64_t planned_day() const noexcept { return planned_day_; }
    // Provisional household of a person on the planned day, named by its
    // lowest member id, and the household that helps it (P83), or kNobody.
    // Derived from the day's planning, not saved: kNobody after a load until
    // the next day is planned.
    PersonId household_of(PersonId id) const noexcept;
    // P1637: the days `mother` lies in after a birth (dias_parida_sola, dias_parida
    // or dias_parida_dos) by the other adult women of her house in the last plan
    // (household_of; derived, never saved). The only definition: the agenda,
    // the life and the text read it.
    std::int32_t lying_in_days_of(const World& world, PersonId mother) const;
    PersonId host_of(PersonId id) const noexcept;
    // Derived from the day's planning like household_of (not saved): whether
    // the person must stay near home today, and the activity a slot had before
    // the norm 100 moved it to "construir" (agenda_code::kNone if not moved).
    bool near_home_only(PersonId id) const noexcept;
    std::uint8_t moved_from(PersonId id, std::size_t slot) const noexcept;
    // Derived like moved_from (ADR 0049; contract §25, §28.3): the activity a
    // slot had before the rain moved it (postponed, the relay of the cattle) or
    // before someone was put to care for the ill (agenda_code::kNone if not),
    // and who of the house cares today for a person with fever or the mal de
    // pecho (kNobody if nobody, or for the carer themself).
    std::uint8_t rain_moved(PersonId id, std::size_t slot) const noexcept;
    PersonId carer_of(PersonId id) const noexcept;
    // P1286: who stays with a mother the afternoon of the day she gives birth
    // (derived like carer_of; kNobody if no birth today or nobody to stay).
    PersonId birth_attendant(PersonId mother) const noexcept;
    // The house (household id) where `id` is in `slot` today when her plan is at home: the
    // mother's for who stays with her the afternoon of a birth from another house, and the evening
    // at home too (calidad 0082 and A4: «cuidar» at home is in the mother's house, not in hers,
    // from the pains until the night), her own otherwise; kNobody
    // when not at home in that slot or without a plan. Derived, like birth_attendant.
    PersonId house_at(PersonId id, std::size_t slot) const noexcept;
    // The demography it reads (may be null): the text and the life read the pregnancies.
    const DemographySystem* demography() const noexcept { return demography_; }
    // Who is with a small child in a slot today (P505; derived, not saved):
    // its mother for a baby, someone of the house, a kinswoman of another
    // house or whoever was put to "cuidar"; kNobody if nobody (or not a small child).
    PersonId minder_of(PersonId id, std::size_t slot) const noexcept;
    // The houses of the planned day after World::load (household_of is
    // derived and not saved): a front-end that reads them before the next
    // day calls it once after loading. Changes nothing else.
    void rebuild_households(const World& world);
    void after_load(const World& world) override { rebuild_households(world); }
    // Only for galsim_agenda_criteria --ninos (Q2 of P505): false puts small
    // children with their mother as before P505. Not saved, out of the hash.
    void set_minding(bool on) noexcept { minding_ = on; }
    // Minutes of a slot in a month (0 = January); 0 for invalid arguments.
    std::int32_t slot_minutes(std::size_t slot, std::int32_t month) const noexcept;
    const AgendaData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    // Rejects codes outside the current data, a plan with an impossible
    // secondary activity and malformed sizes.
    bool load(Reader& in) override;

private:
    AgendaData data_;
    const DemographySystem* demography_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const LifeSystem* life_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    std::vector<Mourner> mourners_;                 // state (P854): ascending person ids
    std::vector<std::pair<PersonId, PersonId>> dead_houses_;  // derived (P1601): who died since the last plan, and his house in it
    std::vector<MourningHouse> mourning_houses_;    // derived, not saved: ascending house ids
    std::vector<PersonId> wake_;                    // derived, not saved (P1546); index = PersonId - 1
    std::vector<PersonId> birth_visit_;             // derived, not saved (P1548); index = PersonId - 1
    std::vector<PersonId> plea_meet_;               // derived, not saved (ADR 0104); index = PersonId - 1
    std::vector<PersonId> plea_along_;              // derived, not saved (ADR 0104): the children who go along
    bool households_loaded_ = false;                // household_ came with the save (rebuild_households keeps it)
    void capture_deaths(const World& world, std::int64_t today);
    void rebuild_mourning_houses(const World& world);
    std::vector<Clearer> clearers_;  // derived, not saved (ADR 0075)
    std::vector<PersonId> burners_;  // derived, not saved (M1b)
    bool enabled_ = false;
    std::int64_t planned_day_ = -1;
    std::vector<DayPlan> plans_;  // index = PersonId - 1
    std::vector<PersonId> household_;  // derived, not saved; index = PersonId - 1
    std::vector<PersonId> host_;       // derived, not saved; index = PersonId - 1
    std::vector<std::uint8_t> near_home_;  // derived, not saved; index = PersonId - 1
    std::vector<std::array<std::uint8_t, agenda_code::kSlots>> moved_;  // derived, not saved
    std::vector<BuildPlanView> build_view_;  // scratch of plan_today
    std::vector<std::array<std::uint8_t, agenda_code::kSlots>> rain_moved_;  // derived, not saved
    std::vector<PersonId> carer_;            // derived, not saved; index = PersonId - 1
    std::vector<PersonId> attendant_;        // P1286: derived, not saved; index = PersonId - 1
    std::vector<PersonId> attending_;        // ... the other way: the mother of whom each attends
    std::vector<std::array<PersonId, agenda_code::kSlots>> minder_;  // derived, not saved (P505)
    bool minding_ = true;                    // test hook (set_minding)
    std::vector<std::uint8_t> free_;         // scratch of plan_today: slots of free choice
    std::vector<std::array<std::uint32_t, 2>> zone_tag_;   // derived, not saved (ADR 0055)
    std::vector<std::array<ZoneSlotDay, 2>> zone_day_;     // derived, not saved; index = zone id - 1
    std::vector<PersonId> wood_runners_;                   // derived, not saved (P510)
    std::uint8_t herd_activity_ = agenda_code::kNone;  // "pastorear"
    std::uint8_t care_activity_ = agenda_code::kNone;  // "cuidar"
    std::uint8_t watch_activity_ = agenda_code::kNone;  // "vigilar_noche"
    std::uint8_t chase_activity_ = agenda_code::kNone;  // "perseguir"
    std::uint8_t explore_activity_ = agenda_code::kNone;  // "explorar": asking in another castro (0085, order 829)
    std::uint8_t clear_activity_ = agenda_code::kNone;  // "rozar" (ADR 0075)
    std::uint8_t burn_activity_ = agenda_code::kNone;   // "quemar" (M1b)
    std::uint8_t mourn_activity_ = agenda_code::kNone;  // "duelo" (P855)
    std::uint8_t gather_activity_ = agenda_code::kNone; // "reunirse" (P1546)
    std::uint8_t reap_activity_ = agenda_code::kNone;   // "segar_trillar" (the harvest of P854)
    std::uint8_t croa_place_ = agenda_code::kNone;
    std::uint8_t out_place_ = agenda_code::kNone;      // "fuera"
    PersonId watcher_ = kNobody;

    // The orders of the led person for today (taken in on_order, used by the
    // plan of the same day; never saved: a world is saved between days).
    struct SlotOrder {
        PersonId id = kNobody;
        std::uint8_t slot = 0;
        std::uint8_t activity = 0;
        std::uint8_t place = 0;
    };
    struct TalkOrder {
        PersonId who = kNobody;
        PersonId with = kNobody;
        std::uint8_t topic = 0;
        std::uint8_t slot = 0;
    };
    struct PendingEvent {
        std::uint32_t kind = 0;
        PersonId subject = kNobody;
        std::uint32_t object = 0;
        std::int64_t value = 0;
    };
    struct Expected {
        PersonId id = kNobody;
        DayPlan plan{};
    };
    void apply_person_orders(const World& world);
    void remember_expected(PersonId id);
    void recount_carer(const World& world, PersonId member);
    std::int64_t orders_day_ = -1;
    std::vector<SlotOrder> slot_orders_;
    std::vector<TalkOrder> talk_orders_;
    std::vector<PendingEvent> pending_events_;  // recorded by on_day after the plan
    std::vector<Expected> expected_;            // derived, not saved
};

// Read per person and day by the systems after the agenda (inline: 0041).
inline const SlotPlan* AgendaSystem::plan(PersonId id, std::size_t slot) const noexcept {
    if (id == kNobody || id > plans_.size() || slot >= agenda_code::kSlots) return nullptr;
    const SlotPlan& entry = plans_[id - 1][slot];
    return entry.activity == agenda_code::kNone ? nullptr : &entry;
}

inline PersonId AgendaSystem::household_of(PersonId id) const noexcept {
    return id == kNobody || id > household_.size() ? kNobody : household_[id - 1];
}

inline std::uint32_t AgendaSystem::zone_tag(PersonId id, std::size_t slot) const noexcept {
    return id != kNobody && id <= zone_tag_.size() && slot < 2 ? zone_tag_[id - 1][slot] : 0;
}

}  // namespace galsim
