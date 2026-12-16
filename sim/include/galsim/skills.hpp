#pragma once

// Skills and mastery, first stage (design docs/diseno/habilidades.md §3-§5,
// §8.1, §8.2 and §8.7; decision 0034; ADR 0037).
//
// Every tracked person has, for each of the fifteen skills, a level 0-10, the
// best level they ever had and the practice hours gathered toward the next
// level. Level n costs h1 x razon_coste^(n-1) hours (P126).
//
// Practice comes from the daily agenda (ADR 0026), as the provisional
// substitute of P126: each slot in which a person does an activity that
// teaches a skill ("practica" records of data/habilidades.json) counts the
// hours of the slot (horas_franja) times the share of the record, and half of
// that for a secondary activity done at the same time. Those hours become
// effective hours multiplied by:
//  - the age factor (P128), and nothing before the skill's starting age;
//  - the talent of the skill's aptitude and the constancy (P130), drawn when
//    the person is first tracked: half the mean of the tracked parents and half
//    at random;
//  - a master (P129): someone of level >= nivel_min and >= diferencia_min
//    above, doing the same activity in the same slot, place and settlement,
//    with at most aprendices_max apprentices; x familia when they are family
//    (same provisional household, parent, grandparent, sibling, uncle or
//    aunt), else x comunidad;
//  - the routine (P127): each task of the record's mix teaches fully up to
//    one level above its difficulty, half the next level and 10 % beyond;
//  - recovering (P131): x recuperar while below the best level ever.
// Forgetting (P131): after gracia_dias without practice, one level every
// dias_por_nivel, never more than max_niveles below the best. Skills that no
// activity of this version teaches (basketry, leather, pottery, metal) neither
// gain nor lose: they keep the level the person arrived with (P176); healing
// is not forgotten either ("olvida": false, P179).
//
// Effects in this stage (ADR 0037): the agenda weighs who does a task by
// base + por_nivel x level of its main skill (P136), and the food uses the
// field yield of each adult in the reaping under rain (design §8.2). The
// level-effects table (P132) is loaded whole for the systems to come.
//
// Starting situation (P139, simple version P177): when the skills are switched
// on for a settlement, and whenever someone untracked comes to live there,
// the person gets the levels of a typical life: "inicio" hours a year by age
// group from the skill's starting age, times a dedication drawn at random,
// age, talent, constancy, a flat master factor while young and the routine of
// the skill's tasks. Specialised crafts (pottery, metal, healing) draw who is
// a specialist. If nobody in the settlement heals at curar_minimo or more, the
// adult with most healing gets that level.
//
// Determinism: integers and Fixed only; draws from World::stream keyed by
// (purpose, person) with the tag "SKIL"; people, slots and rules in order.
// The system is registered in every castro switched off (no state, out of the
// hash, ADR 0026) and the founding switches it on for the new castro.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/settlements.hpp"
#include "galsim/world.hpp"

namespace galsim {

namespace skill_code {
// Fixed codes of data/habilidades.json ("codigo"): only appended, never renumbered.
inline constexpr std::uint8_t kField = 0;
inline constexpr std::uint8_t kHerding = 1;
inline constexpr std::uint8_t kCooking = 2;
inline constexpr std::uint8_t kGathering = 3;
inline constexpr std::uint8_t kSpinning = 4;
inline constexpr std::uint8_t kBasketry = 5;
inline constexpr std::uint8_t kLeather = 6;
inline constexpr std::uint8_t kPottery = 7;
inline constexpr std::uint8_t kWood = 8;
inline constexpr std::uint8_t kBuilding = 9;
inline constexpr std::uint8_t kMetal = 10;
inline constexpr std::uint8_t kHunting = 11;
inline constexpr std::uint8_t kFishing = 12;
inline constexpr std::uint8_t kHealing = 13;
inline constexpr std::uint8_t kSpeech = 14;
inline constexpr std::size_t kFixedSkills = 15;
inline constexpr std::uint8_t kNone = 0xFF;
inline constexpr std::int32_t kMaxLevel = 10;
inline constexpr std::size_t kLevels = 11;  // 0..10
// Aptitudes (talent families, P130).
inline constexpr std::uint8_t kHands = 0;
inline constexpr std::uint8_t kStrengthCraft = 1;
inline constexpr std::uint8_t kWild = 2;
inline constexpr std::uint8_t kPeople = 3;
inline constexpr std::size_t kAptitudes = 4;
}  // namespace skill_code

struct SkillTask {
    std::string id;
    std::int32_t difficulty = 1;
};

// A task of a mix with its share of the hours.
struct TaskShare {
    std::int32_t difficulty = 1;
    Fixed share;
};

struct SkillDef {
    std::string id;
    std::string name;
    std::uint8_t aptitude = skill_code::kHands;
    std::int32_t h1 = 1;         // hours of level 1
    std::int32_t start_age = 0;  // years: no practice counts before
    Fixed weight;                // how much mastery weighs in this skill (0..1)
    std::vector<SkillTask> tasks;
    // Typical hours a year of a life, by AgeGroup (P177).
    std::array<Fixed, 4> start_hours{};
    bool has_specialists = false;
    Fixed specialist_share_woman;
    Fixed specialist_share_man;
    Fixed specialist_hours;
    // "olvida": false keeps the level without practice (P179: healing, until
    // the core has sick people to tend).
    bool forgets = true;
    // Derived at load.
    std::array<Fixed, skill_code::kLevels> cost{};  // cost[n] = hours of level n (cost[0] = 0)
    std::vector<TaskShare> start_mix;  // the practice mixes weighted by share; all tasks alike if none
    bool practised = false;            // some "practica" record teaches it
};

struct PracticeRule {
    std::string id;
    std::uint8_t activity = 0;
    std::int32_t place = -1;     // -1: any place
    std::uint8_t slot_mask = 0;  // bit s = slot s
    std::uint8_t skill = 0;
    Fixed share;                 // part of the slot's hours that teaches the skill
    std::vector<TaskShare> mix;  // tasks practised, shares adding up to 1
};

struct AgeLearning {
    std::int32_t from_age = 0;
    Fixed factor;
};

struct SkillCurve {
    Fixed cost_ratio;
    std::array<Fixed, agenda_code::kSlots> slot_hours{};
    Fixed secondary_share;
    std::vector<AgeLearning> age;  // ascending from 0
    std::int32_t routine_above = 1;
    Fixed routine_next;
    Fixed routine_rest;
    std::int32_t grace_days = 365;
    std::int32_t days_per_level = 1095;
    std::int32_t max_forgotten = 2;
    Fixed recover;
    Fixed master_family;
    Fixed master_community;
    std::int32_t master_min_level = 5;
    std::int32_t master_min_gap = 3;
    std::int32_t master_max_apprentices = 2;
    Fixed master_cost;
    Fixed talent_min;
    Fixed talent_max;
    Fixed talent_heritage;
    Fixed constancy_min;
    Fixed constancy_max;
    Fixed agenda_base;
    Fixed agenda_per_level;
    Fixed start_dedication_min;
    Fixed start_dedication_max;
    Fixed start_master;
    std::int32_t start_master_age = 25;
    std::int32_t start_min_healing = 4;
};

struct LevelEffects {
    std::array<Fixed, skill_code::kLevels> yield{};
    std::array<Fixed, skill_code::kLevels> waste{};
    std::array<Fixed, skill_code::kLevels> durability{};
    std::array<Fixed, skill_code::kLevels> risk{};
    std::array<Fixed, skill_code::kLevels> combine{};
    std::array<Fixed, skill_code::kLevels> dexterity_margin{};
    Fixed quality_level;
    Fixed quality_material;
    Fixed quality_tool;
    Fixed quality_time;
    Fixed perk_cap;
};

class SkillsData {
public:
    std::vector<SkillDef> skills;  // index = code
    std::vector<PracticeRule> practice;
    SkillCurve curve;
    LevelEffects effects;
    std::size_t activities = 0;  // of the agenda the rules were resolved against
    std::size_t places = 0;
    std::uint64_t fingerprint = 0;  // of the skills and rules; a save of other data is rejected

    // Age factor of learning (P128).
    Fixed age_factor(std::int64_t age_years) const noexcept;
    // Routine factor of a mix for someone at `level` (P127): 0 at level 10.
    Fixed routine(const std::vector<TaskShare>& mix, std::int32_t level) const noexcept;
    // The main skill of an activity in a slot and place (the first rule with
    // the largest share, if that share is at least one half), or kNone.
    std::uint8_t main_skill(std::size_t slot, std::uint8_t activity, std::uint8_t place) const noexcept;
    // Index of a skill by id, or kNone.
    std::uint8_t find(std::string_view id) const noexcept;

    std::vector<std::uint8_t> main_;  // [slot][activity][place], derived at load
};

struct SkillsLoadResult {
    std::optional<SkillsData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/habilidades.json, resolving the activities, places
// and slots of the "practica" records against `agenda`. Mirrors the rules of
// tools/validar_datos.py the core relies on (check_skills).
SkillsLoadResult skills_from_json(const json::Value& document, const AgendaData& agenda);
SkillsLoadResult load_skills(const std::string& path, const AgendaData& agenda);

class SkillsSystem final : public System {
public:
    // `agenda` (owned by the same world, may be null) gives what everyone did today.
    SkillsSystem(SkillsData data, const AgendaSystem* agenda);

    std::string_view name() const noexcept override { return "skills"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return enabled_; }

    // Switches the skills on for the people living in `settlement` and gives
    // them the levels of their life so far (P139). Call it after the people
    // are there and before the agenda plans the day.
    void enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;
    bool enabled() const noexcept { return enabled_; }

    // Queries (0, 1 or -1 for untracked people and unknown skills).
    bool tracked(PersonId id) const noexcept;
    std::int32_t level(PersonId id, std::size_t skill) const noexcept;
    std::int32_t best_level(PersonId id, std::size_t skill) const noexcept;
    Fixed hours(PersonId id, std::size_t skill) const noexcept;          // toward the next level
    Fixed hours_to_next(PersonId id, std::size_t skill) const noexcept;  // cost of the next level (0 at 10)
    std::int64_t last_practice(PersonId id, std::size_t skill) const noexcept;
    Fixed talent(PersonId id, std::size_t aptitude) const noexcept;
    Fixed constancy(PersonId id) const noexcept;
    // 1 + weight x (yield of the level - 1) (P132); 1 when untracked.
    Fixed yield_factor(PersonId id, std::size_t skill) const noexcept;
    // Weight of the agenda for an activity (P136); 1 without a main skill or untracked.
    Fixed agenda_factor(PersonId id, std::size_t slot, std::uint8_t activity, std::uint8_t place) const noexcept;
    // Family for teaching (P129): same provisional household of the agenda's
    // planned day, parent, grandparent, sibling, uncle or aunt.
    bool is_family(const People& people, PersonId a, PersonId b) const noexcept;

    // What was practised today (derived, not saved: empty after a load until
    // the next day), in order of person, slot and rule.
    struct Practice {
        PersonId person = kNobody;
        std::uint8_t slot = 0;
        std::uint8_t skill = 0;
        PersonId teacher = kNobody;
        bool family = false;
        Fixed hours;      // hours of the slot that taught the skill
        Fixed effective;  // what they added
    };
    const std::vector<Practice>& today() const noexcept { return today_; }
    std::int64_t practised_day() const noexcept { return practised_day_; }

    const SkillsData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    // Rejects other data (fingerprint), levels, hours and traits out of range.
    bool load(Reader& in) override;

private:
    struct SkillState {
        std::uint8_t level = 0;
        std::uint8_t best = 0;
        Fixed hours;
        std::int64_t last = -1;         // last day of practice
        std::int64_t forget_from = -1;  // the forgetting clock starts here
    };
    struct Traits {
        std::array<std::uint16_t, skill_code::kAptitudes> talent{};  // per mille
        std::uint16_t constancy = 1000;                                // per mille
    };

    const SkillState* state(PersonId id, std::size_t skill) const noexcept;
    void seed_person(World& world, PersonId id);
    void add_hours(World& world, PersonId id, std::size_t skill, Fixed effective, bool record);

    SkillsData data_;
    const AgendaSystem* agenda_ = nullptr;
    bool enabled_ = false;
    std::vector<SettlementId> settlements_;  // sorted
    std::vector<std::uint8_t> tracked_;      // index = PersonId - 1
    std::vector<Traits> traits_;             // index = PersonId - 1
    std::vector<SkillState> skills_;         // index = (PersonId - 1) x skills + skill
    std::vector<Practice> today_;            // derived
    std::int64_t practised_day_ = -1;        // derived

    // Scratch buffers of on_day, reused every day (no state).
    struct Entry {
        PersonId id = kNobody;
        std::uint8_t slot = 0;
        std::uint8_t skill = 0;
        std::uint16_t rule = 0;
        std::int32_t age = 0;
        Fixed hours;
        PersonId teacher = kNobody;
        bool family = false;
    };
    std::vector<PersonId> active_;
    std::vector<Entry> entries_;
    std::vector<std::pair<std::uint64_t, std::uint32_t>> order_;  // (group key, entry)
    std::vector<std::int32_t> taking_;
};

}  // namespace galsim
