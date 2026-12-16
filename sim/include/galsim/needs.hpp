#pragma once

// Needs of every person, stage 1 (contract docs/diseno/necesidades-y-persona-contrato.md
// §3-§10, P371-P383; ADR 0047, director's decision 0046): the rest (0-100) and
// the cold of the night, per person. The meals of each person are counted by
// the food (FoodSystem, §4); this system reads them only for the words.
//
// Data: data/necesidades.json ({"esquema": "necesidades"}): named parameters,
// the hardness of each agenda activity ("dureza", by activity id), the places
// to sleep ("dormir", one per housing of the construction and "al_raso") and
// the mean temperature of each month ("temperatura").
//
// How a day goes, for each castro with needs (only the player's), after the
// construction (the last system of the day):
//  1. The level of the morning is the state left by yesterday's night.
//  2. Each slot of today's agenda: a daytime slot of "descansar" recovers
//     recuperacion_descanso_hora x hours x (100 - level); any other slot costs
//     minutes / 60 x hardness x coste_hora (x coste_menores under
//     edad_coste_completo). The extra hours of the norm 104 cost with hardness 1
//     (none for whoever ended yesterday below umbral_agotada, P409)
//     for whoever reaps (P383); the walk from the old castro, its minutes with
//     its hardness. The level stays in 0..100.
//  3. The night (P378): temperature = mean of the month - noche_bajo_media +
//     correccion_epoca (- ola_frio_c during the cold spell B of the food's
//     weather), plus the shelter of where the house sleeps (P377, from the
//     construction), the clothes and the bed; cold = max(0, confort - felt);
//     quality = site x (1 - frio_calidad_k x cold), never below
//     frio_calidad_min. Morning = end + recuperacion_noche x quality x
//     (100 - end).
//  4. Counters for the health that is still to come: nights of cold in a row
//     (down by one, as the hunger) and days in a row that end exhausted.
//
// What the others read (P318: the state of the day before, plus today's
// agenda, never what this system writes today): the construction multiplies
// the hours by work_factor() and lowers the quality by quality_penalty(); the
// food multiplies the reaping under rain by the factor of the morning; the
// agenda weighs rest more for the very tired and leaves the exhausted to their
// fixed tasks (morning_level()). This system writes in no other one and draws
// nothing: everything is arithmetic, with integers and Fixed.
//
// Registered in every castro switched off (no state, out of the hash, ADR 0026)
// and switched on by the founding for the player's castro. Whoever arrives
// later (births, moves) gets nivel_inicial the first day they live in a castro
// with needs.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/settlements.hpp"
#include "galsim/world.hpp"

namespace galsim {

class ConstructionSystem;
class FoodSystem;

namespace needs_code {
// Places to sleep ("dormir" records, fixed ids; P377). The first five are the
// housings of the construction (build_code::kOldCastro...), shifted.
inline constexpr std::size_t kFinishedHut = 0;   // cabana_acabada
inline constexpr std::size_t kHabitableHut = 1;  // cabana_habitable
inline constexpr std::size_t kWithKin = 2;       // con_parientes
inline constexpr std::size_t kOldCastro = 3;     // castro_viejo
inline constexpr std::size_t kShelter = 4;       // abrigo (also: no housing yet)
inline constexpr std::size_t kOpenAir = 5;       // al_raso (only the person the player leads, B1)
inline constexpr std::size_t kSites = 6;
// Flags of a person.
inline constexpr std::uint8_t kTracked = 1;
inline constexpr std::uint8_t kSleptAway = 2;  // last night out of where the house sleeps (no meal at dawn)
// Health of a person (reserved, decision 0048: no rules yet).
inline constexpr std::uint8_t kHealthy = 0;
inline constexpr std::uint8_t kIll = 1;
// Version of the saved block (after the "on" byte). 1: stage A1, with the
// reserved wet and health fields.
inline constexpr std::uint8_t kBlockVersion = 1;
}  // namespace needs_code

// Named parameters ("parametro" records; kNeedsParameters in needs.cpp and its
// twin NEEDS_PARAMETERS in tools/validar_datos.py).
struct NeedsParams {
    Fixed initial_level;     // nivel_inicial
    Fixed cost_per_hour;     // coste_hora: points per hour of hardness 1
    Fixed night_recovery;    // recuperacion_noche
    Fixed rest_recovery;     // recuperacion_descanso_hora
    Fixed minor_cost;        // coste_menores
    std::int32_t full_cost_age = 12;  // edad_coste_completo
    Fixed level_some;        // umbral_algo (words)
    Fixed level_tired;       // umbral_cansada (words)
    Fixed level_very;        // umbral_muy (words, factor, agenda)
    Fixed level_exhausted;   // umbral_agotada (words, factor, agenda, counters)
    Fixed level_full_work;   // umbral_rinde: factor 1 from here
    Fixed factor_tired;      // factor_cansada: between umbral_muy and umbral_rinde
    Fixed factor_very;       // factor_muy: between umbral_agotada and umbral_muy
    Fixed factor_exhausted;  // factor_agotada: below umbral_agotada
    std::int32_t grades_very = 1;       // calidad_menos_muy
    std::int32_t grades_exhausted = 2;  // calidad_menos_agotada
    Fixed rest_weight_tired;  // descanso_peso_cansada
    Fixed breakfast_share;    // parte_almuerzo (the supper is the rest)
    Fixed night_below_mean;   // noche_bajo_media (°C)
    Fixed epoch_correction;   // correccion_epoca (°C)
    Fixed cold_spell_c;       // ola_frio_c
    std::int32_t cold_spell_days = 10;  // ola_frio_dias
    Fixed clothes_c;          // ropa_c
    Fixed bed_c;              // lecho_c
    Fixed comfort_c;          // confort_c
    Fixed cold_quality_k;     // frio_calidad_k
    Fixed cold_quality_min;   // frio_calidad_min
    std::int32_t cold_night = 4;  // umbral_noche_fria (degrees)
    Fixed risk_very;          // riesgo_muy (accident hook)
    Fixed risk_exhausted;     // riesgo_agotada
    Fixed risk_hunger;        // riesgo_hambre (21 days of hunger or more)
};

struct SleepSite {
    std::string id;
    Fixed quality;   // 0..1
    Fixed shelter_c; // degrees over the night
    bool bed = false;
    std::int32_t walk_minutes = 0;  // a day, to and from (the old castro)
    Fixed walk_hardness;
};

class NeedsData {
public:
    NeedsParams params;
    std::vector<Fixed> hardness;           // by agenda activity code
    std::array<SleepSite, needs_code::kSites> sites{};
    std::array<Fixed, 12> month_mean_c{};  // 0 = January
    std::uint64_t fingerprint = 0;         // a save of other data is rejected

    // Temperature of a night of `month` (0 = January), without the cold spell.
    Fixed night_c(std::int32_t month) const noexcept;
};

struct NeedsLoadResult {
    std::optional<NeedsData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/necesidades.json: every named parameter once with
// its unit and range, the word thresholds going down, one hardness for every
// activity of the agenda (by id, 0..1.5), the six places to sleep with their
// fixed ids, and the twelve months. Mirrors check_needs of tools/validar_datos.py.
NeedsLoadResult needs_from_json(const json::Value& document, const AgendaData& agenda);
NeedsLoadResult load_needs(const std::string& path, const AgendaData& agenda);

class NeedsSystem final : public System {
public:
    struct PersonNeeds {
        Fixed rest;                       // level at the start of the next day (0..100)
        std::int32_t cold = 0;            // cold of last night, whole degrees
        std::int32_t cold_nights = 0;     // nights in a row with cold >= umbral_noche_fria
        std::int32_t exhausted_days = 0;  // days in a row that ended below umbral_agotada
        std::uint8_t ate_pct = 100;       // share of the day's food eaten yesterday (words)
        std::uint8_t site = needs_code::kFinishedHut;  // where they slept last night
        std::uint8_t flags = 0;           // needs_code::kTracked...
        Fixed sleep_quality;              // of last night (words, tests)
        Fixed evening_level;              // at the end of the last day, before the night
        // Reserved for the extension of the contract after decision 0048 (wet
        // and illness; rules pending Roi and Iria): always 0 in stage A1, but
        // saved and hashed so that the block does not change format again.
        std::int32_t wet_minutes = 0;     // minutes wet on the last day
        std::uint8_t health = 0;          // needs_code::kHealthy (0) or kIll (1)
        std::int32_t health_days = 0;     // days in the current health state
        friend bool operator==(const PersonNeeds&, const PersonNeeds&) = default;
    };

    // `agenda` gives the day's slots, `food` the meals, the weather and the
    // norm 104, `construction` where each house sleeps. All owned by the same
    // world; food and construction may be null (no cold spell, no norm 104,
    // everyone in a finished hut).
    NeedsSystem(NeedsData data, const AgendaSystem* agenda, const FoodSystem* food,
                const ConstructionSystem* construction);

    std::string_view name() const noexcept override { return "needs"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return !settlements_.empty(); }

    // Switches the needs on for `settlement` today: everyone living there starts
    // at nivel_inicial. False if already on or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;

    const PersonNeeds* person(PersonId id) const noexcept;
    // Level at the start of today (the state left by last night), or nullopt
    // for someone without needs.
    std::optional<Fixed> morning_level(PersonId id) const noexcept;
    // Level at the start of `slot` today: the morning minus the cost of the
    // slots before it in today's agenda (P379). A pure function of yesterday's
    // state and today's plan. 100 for someone without needs.
    Fixed level_at(const World& world, PersonId id, std::size_t slot) const noexcept;
    // Work factor (1, 0.9, 0.75, 0.5) and quality grades lost (0, 1, 2) by the
    // level at the start of `slot`.
    Fixed work_factor(const World& world, PersonId id, std::size_t slot) const noexcept;
    std::int32_t quality_penalty(const World& world, PersonId id, std::size_t slot) const noexcept;
    // Accident risk multiplier of a strength slot (P381, a hook: nothing uses it yet).
    Fixed accident_risk(const World& world, PersonId id, std::size_t slot) const noexcept;
    // Whether the person slept out of where the house sleeps last night (the
    // food gives no meal at dawn then, P373). Always false in stage A1.
    bool slept_away(PersonId id) const noexcept;
    const NeedsData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    struct DayCosts {
        std::array<Fixed, agenda_code::kSlots> cost{};  // hours x coste_hora
        std::array<Fixed, agenda_code::kSlots> rest{};  // recuperacion_descanso_hora x hours
    };
    struct Extras {
        Fixed reap_cost;  // the norm 104 for whoever reaps (P383)
        Fixed walk_cost;  // the walk from the old castro
    };
    DayCosts day_costs(std::int32_t month) const noexcept;
    // The level after the slots before `until` of today's agenda (the whole
    // day with until == kSlots), plus the extras of the end of the day.
    Fixed run_day(const World& world, PersonId id, Fixed level, std::size_t until, const DayCosts& costs,
                  const Extras* extras) const noexcept;
    std::size_t site_of(PersonId id, SettlementId settlement) const noexcept;
    Fixed factor_for(Fixed level) const noexcept;
    void seed(PersonId id);

    NeedsData data_;
    const AgendaSystem* agenda_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    std::vector<SettlementId> settlements_;  // sorted
    std::vector<PersonNeeds> people_;        // index = PersonId - 1
    std::uint8_t reap_activity_ = agenda_code::kNone;  // "segar_trillar"
    std::vector<Fixed> extras_;  // scratch of on_day: the norm 104 cost by settlement
};

}  // namespace galsim
