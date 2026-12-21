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
#include "galsim/conflict_data.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/settlements.hpp"
#include "galsim/weather.hpp"
#include "galsim/world.hpp"

namespace galsim {

class ConflictSystem;
class ConstructionSystem;
class DemographySystem;
class FoodSystem;
class SkillsSystem;
class ZonesSystem;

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
inline constexpr std::uint8_t kDying = 4;      // the mal de pecho killed them: the demography records it next day
// Health of a person (stage A2a, contract §27-§28).
inline constexpr std::uint8_t kHealthy = 0;
inline constexpr std::uint8_t kCough = 1;         // catarro without fever: works x factor_tos
inline constexpr std::uint8_t kFever = 2;         // catarro with fever: stays home, resting
inline constexpr std::uint8_t kChest = 3;         // mal de pecho: in bed, may die
inline constexpr std::uint8_t kConvalescent = 4;  // after the mal de pecho: x convalecencia_factor
inline constexpr std::uint8_t kHealthStates = 5;
// Cause of a catarro (the largest of the three parts of its chance, §27.2).
inline constexpr std::uint8_t kCauseSeason = 0;
inline constexpr std::uint8_t kCauseWet = 1;
inline constexpr std::uint8_t kCauseContagion = 2;
// What a task does with rain ("lluvia" and "orballo" of each "dureza", §25.1).
inline constexpr std::uint8_t kCovered = 0;   // a_cubierto: already under a roof (the croa goes home)
inline constexpr std::uint8_t kPostpone = 1;  // aplaza: the agenda redoes the slot at home
inline constexpr std::uint8_t kReturn = 2;    // vuelve: out until soaked vuelta_min, then home
inline constexpr std::uint8_t kKeepOn = 3;    // sigue: the cattle and the harvest do not wait
// The needs in words (one definition for the text and the C interface;
// NeedsSystem::rest_word and NeedsSystem::words). Never renumber.
inline constexpr std::uint8_t kWordRested = 0;       // descansada
inline constexpr std::uint8_t kWordBitTired = 1;     // algo cansada (below kBitTiredLevel)
inline constexpr std::uint8_t kWordTired = 2;        // cansada (below umbral_cansada)
inline constexpr std::uint8_t kWordVeryTired = 3;    // muy cansada (below umbral_muy)
inline constexpr std::uint8_t kWordExhausted = 4;    // agotada (below umbral_agotada)
inline constexpr std::int32_t kBitTiredLevel = 75;
inline constexpr std::uint8_t kWordNoCold = 0;
inline constexpr std::uint8_t kWordMuchCold = 1;     // «pasa mucho frío por la noche» (cold above kMuchColdDegrees)
inline constexpr std::uint8_t kWordFrozen = 2;       // «aterida de frío por la noche» (above kFrozenDegrees)
inline constexpr std::int32_t kMuchColdDegrees = 6;
inline constexpr std::int32_t kFrozenDegrees = 10;
inline constexpr std::uint8_t kWordDry = 0;
inline constexpr std::uint8_t kWordWet = 1;   // went to sleep with a wet episode still open
inline constexpr std::uint8_t kWordSoaked = 2;       // soaked beyond the tolerance on the last day («empapada»)
// Health season of a month ("salud" of each "temperatura").
inline constexpr std::uint8_t kSeasonCold = 0;
inline constexpr std::uint8_t kSeasonMild = 1;
inline constexpr std::uint8_t kSeasonWarm = 2;
// Version of the saved block (after the "on" byte). 1: stage A1, with the
// reserved wet and health fields (always 0); 2: stage A2a. Version 1 still loads.
inline constexpr std::uint8_t kBlockVersion = 2;
inline constexpr std::uint8_t kOldestBlockVersion = 1;
}  // namespace needs_code

// Named parameters ("parametro" records; kNeedsParameters in needs.cpp and its
// twin NEEDS_PARAMETERS in tools/validar_datos.py).
struct NeedsParams {
    Fixed initial_level;     // nivel_inicial
    Fixed cost_per_hour;     // coste_hora: points per hour of hardness 1
    Fixed night_recovery;    // recuperacion_noche
    Fixed rest_recovery;     // recuperacion_descanso_hora
    Fixed hunger_low_recovery;  // recuperacion_hambre_baja: night recovery x this from hambre_baja_dias (P502)
    Fixed hunger_mid_recovery;  // recuperacion_hambre_media: ... from hambre_media_dias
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
    // Stage A2a (ADR 0049; contract §24-§29).
    std::int32_t soak_drizzle_min = 150;  // empapar_orballo_min
    std::int32_t soak_rain_min = 60;  // empapar_lluvia_min
    std::int32_t soak_storm_min = 20;  // empapar_temporal_min
    std::int32_t forest_soak_factor = 2;  // bosque_empapar_factor
    std::int32_t shelter_soak_factor = 4;  // abrigo_empapar_factor
    std::int32_t dry_hearth_min = 60;  // secar_hogar_min
    std::int32_t dry_shelter_min = 90;  // secar_abrigo_min
    std::int32_t dry_open_min = 240;  // secar_raso_min
    Fixed wet_night_c;  // mojado_frio_c
    std::int32_t wet_tolerance_min = 180;  // aguante_mojado_min
    std::int32_t excess_max_h = 6;  // exceso_max_h
    std::int32_t return_min = 60;  // vuelta_min
    Fixed factor_drizzle;  // factor_orballo
    Fixed factor_rain;  // factor_lluvia
    Fixed factor_storm;  // factor_temporal
    Fixed factor_frost;  // factor_helada
    Fixed factor_heat;  // factor_calor
    Fixed heat_hardness_min;  // calor_dureza_min
    Fixed heat_cost;  // calor_dureza_factor
    Fixed cold_base_cold;  // catarro_base_fria
    Fixed cold_base_mild;  // catarro_base_templada
    Fixed cold_base_warm;  // catarro_base_calida
    Fixed wet_k;  // k_mojado
    Fixed wet_season_mild;  // mojado_templada
    Fixed wet_season_warm;  // mojado_calida
    Fixed contagion_p;  // p_contagio
    Fixed crowded;  // contagio_apretados
    Fixed vuln_hunger_low;  // vulnerable_hambre_baja
    Fixed vuln_hunger_mid;  // vulnerable_hambre_media
    Fixed vuln_hunger_long;  // vulnerable_hambre_larga
    Fixed vuln_very_tired;  // vulnerable_muy_cansada
    Fixed vuln_exhausted;  // vulnerable_agotada
    Fixed vuln_small_child;  // vulnerable_menor
    std::int32_t small_child_age = 5;  // edad_menor
    std::int32_t mature_age = 50;  // edad_madura
    std::int32_t elder_age = 65;  // edad_vieja
    Fixed cold_mult;  // frio_catarro
    Fixed cold_mult_much;  // frio_catarro_mucho
    // The hearth of the night (P510): a poor fire (wet wood, gorse) and none.
    Fixed poor_fire_c;       // fuego_pobre_c: degrees lost
    Fixed poor_fire_cold;    // fuego_pobre_catarro: catarro and mal de pecho x this
    Fixed poor_fire_dry;     // fuego_pobre_secar: drying at home takes this times longer
    Fixed no_fire_c;         // sin_lena_c: degrees lost (and nothing dries at home)
    std::int32_t very_cold_night = 8;  // umbral_noche_muy_fria
    std::int32_t cold_days_min = 5;  // catarro_dias_min
    std::int32_t cold_days_max = 9;  // catarro_dias_max
    std::int32_t contagious_days = 4;  // dias_contagio
    std::int32_t immune_days = 30;  // dias_inmunidad
    Fixed fever_p;  // p_calentura
    Fixed fever_vulnerable;  // calentura_vulnerable
    Fixed fever_elder;  // calentura_vieja
    std::int32_t fever_days_min = 2;  // calentura_dias_min
    std::int32_t fever_days_max = 4;  // calentura_dias_max
    Fixed cough_factor;  // factor_tos
    Fixed complication_p;  // p_complicacion
    Fixed comp_infant;  // complicacion_bebe
    Fixed comp_child;  // complicacion_nino
    Fixed comp_mature;  // complicacion_madura
    Fixed comp_elder;  // complicacion_vieja
    Fixed comp_hunger_mid;  // complicacion_hambre_media
    Fixed comp_hunger_long;  // complicacion_hambre_larga
    Fixed comp_exhausted;  // complicacion_agotada
    Fixed comp_cold_wet;  // complicacion_frio_mojada
    Fixed comp_uncared;  // complicacion_sin_cuidado
    Fixed comp_out;      // complicacion_salir (P419: the led person out with fever)
    Fixed watch_cost;    // coste_velar (P418: points lost in a night awake)
    std::int32_t chest_days_min = 14;  // pecho_dias_min
    std::int32_t chest_days_max = 21;  // pecho_dias_max
    std::int32_t convalescent_days = 14;  // convalecencia_dias
    Fixed convalescent_factor;  // convalecencia_factor
    Fixed lethal_small;  // letal_menor
    Fixed lethal_adult;  // letal_adulta
    Fixed lethal_mature;  // letal_madura
    Fixed lethal_elder;  // letal_vieja
    Fixed lethal_uncared;  // letal_sin_cuidado
    Fixed lethal_cold_wet;  // letal_frio_mojada
    Fixed healing_max;  // curar_maximo
    Fixed resp_share_infant;  // parte_respiratoria_0
    Fixed resp_share_child;  // parte_respiratoria_1
    Fixed resp_share_adult;  // parte_respiratoria_5
    Fixed resp_share_mature;  // parte_respiratoria_50
    Fixed resp_share_elder;  // parte_respiratoria_65
    std::int32_t mood_streak_from = 3;  // animo_racha_desde
    std::int32_t mood_streak_max = 4;  // animo_racha_max
    std::int32_t mood_fed_up = 6;  // animo_harta
    std::int32_t mood_wet = -1;  // animo_mojada
    std::int32_t mood_soaked = -3;  // animo_empapada
    std::int32_t mood_cold_night = -1;  // animo_noche_fria
    std::int32_t mood_very_cold = -2;  // animo_noche_muy_fria
    std::int32_t mood_frost = -1;  // animo_helada
    std::int32_t mood_heat = -1;  // animo_calor
    std::int32_t mood_sun = 3;  // animo_sol
    std::int32_t mood_sun_streak = 5;  // animo_sol_racha
    std::int32_t mood_mild = 1;  // animo_templado
    std::int32_t mood_fever = -2;  // animo_calentura
    std::int32_t mood_chest = -4;  // animo_pecho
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
    std::array<std::uint8_t, 12> health_season{};  // needs_code::kSeasonCold...
    std::vector<std::uint8_t> rain;        // by activity code: needs_code::kCovered... with rain or storm
    std::vector<std::uint8_t> drizzle;     // by activity code: with drizzle
    std::vector<std::uint8_t> storm;       // by activity code: with storm ("temporal"; default, as with rain; P412)
    std::uint64_t fingerprint = 0;         // a save of other data is rejected

    // What `activity` does with the rain `intensity` of a period (weather_code).
    std::uint8_t rain_behaviour(std::uint8_t activity, std::uint8_t intensity) const noexcept;
    // Minutes at the open with `intensity` until soaked (x bosque_empapar_factor
    // in the forest); 0 without rain.
    std::int32_t soak_minutes(std::uint8_t intensity, bool forest) const noexcept;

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
        // Wet (§24.4; in version 1 of the block only wet_min existed, always 0).
        std::int32_t wet_min = 0;         // episode still open at the end of the night (at most the tolerance)
        std::int32_t wet_excess_min = 0;  // excess of the episodes closed on the last day (at most exceso_max_h)
        std::int32_t wet_days = 0;        // days in a row with excess
        // Health (§27-§28; in version 1, health and health_days existed, always 0).
        std::uint8_t health = needs_code::kHealthy;
        std::int32_t health_days = 0;     // days left of the catarro, the mal de pecho or the convalescence
        std::int32_t fever_days = 0;      // days left of fever (catarro)
        std::int32_t contagious_days = 0; // days left contagious
        std::int32_t immune_days = 0;     // days left without catching another catarro
        std::int32_t chest_length = 0;    // days of the mal de pecho (its daily risk spreads over them)
        std::uint8_t cause = needs_code::kCauseSeason;  // of the current catarro (words, S10)
        PersonId source = kNobody;        // who passed it on (contagion)
        std::uint8_t cared = 0;           // someone of the house cared for them on the last day
        std::int32_t weather_mood = 0;    // §29: -10..5, nobody reads it yet but the words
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
    // P1188 (ADR 0063 §20.17): whoever goes out the night of a theft (the
    // chase of today, after its 802) starts today as after a night awake:
    // the rest of last night is undone and coste_velar paid. Tonight they
    // sleep as anyone else (never two nights for one outing).
    void on_dawn(World& world) override;
    // That dawn was a night out (derived, not saved: the text's card and NV1).
    bool night_out_at_dawn(PersonId id, std::int64_t day) const noexcept {
        return id >= 1 && id <= night_out_day_.size() && night_out_day_[id - 1] == day;
    }
    bool has_state() const noexcept override { return !settlements_.empty(); }
    // The orders of the led person (contract §12, §31, B1; ADR 0050): 602 (the
    // night: where the house sleeps, at the open where she is, or awake) and
    // 604 (dry first or endure in a slot). Used the same day; never saved.
    OrderResult on_order(World& world, const Order& order) override;
    // Where a person sleeps tonight (needs_code::kFinishedHut...), with the
    // order 602 of today if any.
    std::size_t night_site(const World& world, PersonId id) const noexcept;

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
    // The same, also valid after today's on_day (which leaves tomorrow's
    // morning in the state): the systems that run after the needs (the
    // "Una vida" approaches, P546, P547) read it. The dawn level of the day
    // is kept as derived data (never saved nor hashed).
    Fixed level_today(const World& world, PersonId id, std::size_t slot) const noexcept;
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

    // ---- stage A2a (ADR 0049; contract §23-§29)
    // The skills (owned by the same world, may be null): the curar of whoever
    // cares lowers the daily risk of the mal de pecho (§28.2).
    void set_skills(const SkillsSystem* skills) noexcept { skills_ = skills; }
    // The zones (P510, may be null): the hearth each house has tonight, from
    // the woodpile as the zones left it yesterday (zone_code::kFire...): a
    // poor fire loses fuego_pobre_c, dries slower and its smoke raises the
    // catarro; no fire loses sin_lena_c and dries nothing at home.
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    // The hearth of a person's house tonight (zone_code::kFireFull without zones).
    std::uint8_t hearth_of(const World& world, PersonId id) const noexcept;
    // Whom the mal de pecho killed at the end of yesterday (ascending ids):
    // the demography records each death first thing today, before the food
    // and the others read the day (death_cause::kRespiratory), so every
    // system sees it as any other death of the morning.
    std::span<const PersonId> dying() const noexcept { return dying_; }
    // Today's weather (weather.hpp), the same for every castro of the district;
    // a dry day without the food. Known before the agenda plans.
    const DayWeather& weather_today(const World& world) const;
    // Tomorrow's weather (for the text's warnings; the modifiers of the year
    // as the food has them today). Derived, outside the hash.
    const DayWeather& weather_tomorrow(const World& world) const;
    // In bed or at home with fever (yesterday's state): the agenda leaves them
    // resting at home, without fixed tasks (§27.1, §28.1).
    bool bedridden(PersonId id) const noexcept;
    // The needs in words (needs_code::kWordRested...; the text and the C
    // interface, ADR 0045): the tiredness of a level, and a person's state at
    // the end of the last day simulated (tired: the evening level; hungry:
    // the food's hunger at hambre_baja_dias or more; cold: last night's).
    std::uint8_t rest_word(Fixed level) const noexcept;
    struct Words {
        std::uint8_t tired = needs_code::kWordRested;
        std::uint8_t cold = needs_code::kWordNoCold;
        std::uint8_t wet = needs_code::kWordDry;
        bool hungry = false;
    };
    Words words(PersonId id) const noexcept;  // all quiet for someone without needs
    // Whether today's plan takes the person out of bed (only the led person
    // can be, with an order 600 against the advice, §31).
    bool out_of_bed(PersonId id) const noexcept;
    // What a person's day under today's weather is, slot by slot (§24-§26): a
    // pure function of yesterday's state, today's plan and today's weather.
    struct Exposure {
        std::array<Fixed, agenda_code::kSlots> worked{};   // share of the slot at its task (drying, back home: not)
        std::array<Fixed, agenda_code::kSlots> climate{};  // factor of the weather at the open (1 under a roof)
        std::array<std::int32_t, agenda_code::kSlots> dried{};  // minutes drying or back home in the slot
        std::int32_t excess_min = 0;   // beyond the tolerance, episodes closed today (at most exceso_max_h)
        // Words for the led person (ADR 0053, QA of 0050): soaked at the start
        // of each slot, and rained on in it (at the open, or under a shelter
        // that lets a storm through).
        std::array<bool, agenda_code::kSlots> wet_start{};
        std::array<bool, agenda_code::kSlots> rained_on{};
        std::int32_t carried_min = 0;  // episode open at the end of the night (at most the tolerance), 0 if dry
        std::int32_t longest_min = 0;  // longest episode that ended today (or still open)
        bool soaked = false;           // soaked at some time today
        bool wet_night = false;        // went to sleep wet (a shelter with storm, the open air)
        bool heat_work = false;        // worked at the open in the afternoon heat
        bool hard_work = false;        // some daytime task of hardness >= calor_dureza_min
    };
    Exposure exposure(const World& world, PersonId id) const;
    // Counterfactuals for galsim_needs_criteria (§32: S5, S6, S8). Not saved,
    // out of the hash: a world under a test option is only for measuring.
    struct TestOptions {
        bool no_rain_rule = false;   // nobody changes task with rain nor goes home to dry (S5)
        bool no_health = false;      // nobody falls ill, and no P403 (S8: "sin salud")
        std::int32_t site = -1;      // everyone sleeps (and lives) in this place (S6)
        std::int32_t hunger_days = -1;  // the hunger counter the health reads (S6)
    };
    void set_test(const TestOptions& options) noexcept { test_ = options; }
    const TestOptions& test() const noexcept { return test_; }
    // Level factor of the rest alone (P379: 1, 0.9, 0.75, 0.5), without the
    // weather nor the illness that work_factor adds (N9).
    Fixed rest_factor(const World& world, PersonId id, std::size_t slot) const noexcept;
    // P403: the share of the background mortality of a person of `age_years`
    // that the mal de pecho already gives in a castro with health, 0 elsewhere.
    Fixed respiratory_share(SettlementId settlement, std::int64_t age_years) const noexcept;

    // ---- stage 4a of C1 (ADR 0063 §16.1.8, P780-P783)
    // The conflicts (may be null): the wounds of yesterday's clash or fight
    // are taken this morning; a wound lowers the work (war_code wounds'
    // trabajo) and keeps in bed its first days; a mortal one keeps in bed
    // until the demography records the death (ConflictSystem::mortal()).
    // «vigilar_noche» costs half a night; whoever went out at night with a
    // party has their night as awake (the night before the party's day).
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    struct WoundState {
        PersonId person = kNobody;
        std::uint8_t type = 0;       // war_code::kBlow...
        std::int32_t days = 0;       // left until healed
        std::int32_t bed_days = 0;   // left in bed
        bool infected = false;
        std::uint32_t conflict = 0;
        friend bool operator==(const WoundState&, const WoundState&) = default;
    };
    // The wounds being healed (ascending persons).
    std::span<const WoundState> wounds() const noexcept { return wounds_; }
    const WoundState* wound(PersonId id) const noexcept;
    // Wounded (healing, or taken this morning, or mortal).
    bool wounded(PersonId id) const noexcept;
    // In bed by a wound (the agenda puts someone to care, like the mal de pecho).
    bool wound_in_bed(PersonId id) const noexcept;
    // The work factor of the level at `slot` of today, also after today's
    // on_day (level_today), times the wound's: the strength of a party.
    Fixed work_factor_today(const World& world, PersonId id, std::size_t slot) const noexcept;

    // ---- stage 4b of C1 (ADR 0063 §16.2.1, P666, P773): lasting sequels.
    // Drawn when a wound heals (secuela / secuela_infectada of its wound,
    // one of its "secuelas" at equal shares; a cut or a stab always leaves
    // its scar), for ever: a mask of war_code::kLame... by person (saved
    // after the wounds, only when there are). The others read the effects:
    // the work (work_factor, here) and quality (quality_penalty) in the
    // activities of each sequel, the walk of the zones (sequel_walk), the
    // agenda's weight (sequel_agenda), the rest of the hard tasks and the mal
    // de pecho (here) and the party (goes_out). All 1 (or 0, true) without
    // sequels.
    struct SequelState {
        PersonId person = kNobody;
        std::uint8_t mask = 0;
        friend bool operator==(const SequelState&, const SequelState&) = default;
    };
    std::span<const SequelState> sequels() const noexcept { return sequels_; }
    std::uint8_t sequels_of(PersonId id) const noexcept;
    Fixed sequel_work(PersonId id, std::uint8_t activity) const noexcept;
    std::int32_t sequel_quality(PersonId id, std::uint8_t activity) const noexcept;
    Fixed sequel_agenda(PersonId id, std::uint8_t activity) const noexcept;
    Fixed sequel_walk(PersonId id) const noexcept;
    bool goes_out(PersonId id) const noexcept;
    // Test hook: a sequel for ever, as if a wound had left it.
    void add_sequel_for_test(PersonId id, std::uint8_t code);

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
    const DayCosts& day_costs(std::int32_t month) const noexcept;
    // The level after the slots before `until` of today's agenda (the whole
    // day with until == kSlots), plus the extras of the end of the day.
    Fixed run_day(const World& world, PersonId id, Fixed level, std::size_t until, const DayCosts& costs,
                  const Extras* extras, bool heat) const noexcept;
    std::size_t site_of(PersonId id, SettlementId settlement) const noexcept;
    Fixed factor_for(Fixed level) const noexcept;
    void seed(PersonId id);
    // The catarro and the mal de pecho of one person at the end of a day
    // (§27-§28); returns whether the mal de pecho killed them.
    struct HouseHealth {
        PersonId id = kNobody;          // the household (agenda), or the person alone
        std::int32_t contagious = 0;    // contagious people who sleep in the house (yesterday's state)
        PersonId first = kNobody;       // the lowest of them
        std::int32_t able_carers = 0;   // of the minding age and not in bed
        std::uint8_t hearth = 0;        // tonight's fire (zone_code::kFire...; P510)
    };
    // Today's orders of a led person (602, 604), or nullptr.
    struct DayOrders {
        PersonId id = kNobody;
        std::uint8_t night = 0;      // 0 where the house sleeps, 1 at the open where she is, 2 awake
        std::uint8_t dry_mask = 0;   // slots where she dries first (604 p1 = 0)
        std::uint8_t endure_mask = 0;  // slots where she endures wet (604 p1 = 1)
    };
    const DayOrders* orders_of(const World& world, PersonId id) const noexcept;
    Exposure exposure_with(const World& world, PersonId id, const PersonNeeds& n, const DayWeather& w,
                           std::int32_t month, std::size_t site, const DayOrders* orders = nullptr,
                           std::size_t night = needs_code::kSites) const;
    bool run_health(World& world, PersonId id, PersonNeeds& n, const Exposure& e, const HouseHealth& house,
                    std::int64_t age_years, std::uint8_t season);
    Fixed vulnerability(const World& world, PersonId id, const PersonNeeds& n, std::int64_t age_years) const noexcept;
    Fixed complication(const World& world, PersonId id, const PersonNeeds& n, std::int64_t age_years) const noexcept;
    std::int32_t mood(const PersonNeeds& n, const Exposure& e, const DayWeather& w, std::int32_t month) const noexcept;

    NeedsData data_;
    const AgendaSystem* agenda_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    std::vector<SettlementId> settlements_;  // sorted
    std::vector<PersonNeeds> people_;        // index = PersonId - 1
    std::uint8_t reap_activity_ = agenda_code::kNone;  // "segar_trillar"
    std::vector<Fixed> extras_;  // scratch of on_day: the norm 104 cost by settlement
    const SkillsSystem* skills_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    std::uint8_t forest_place_ = agenda_code::kNone;  // "bosque"
    std::array<DayCosts, 12> costs_{};  // by month, from the agenda's slot minutes
    std::array<Fixed, needs_code::kSites> walk_{};  // the cost of the walk from each place to sleep
    TestOptions test_;
    mutable DailyWeather weather_;  // derived cache, never saved
    mutable DailyWeather tomorrow_;  // the same, for weather_tomorrow
    std::vector<HouseHealth> houses_;  // scratch of on_day
    std::vector<PersonId> locals_;     // scratch of on_day: the living of castros with needs
    struct Dawn {
        std::int64_t day = -1;
        Fixed level;
    };
    std::vector<Dawn> dawn_;  // derived: the level each one started today with (level_today)
    std::vector<std::int64_t> night_out_day_;  // derived: the day whose dawn followed a night out (P1188)
    std::vector<PersonId> dying_;      // derived from the kDying flags (rebuilt after a load)
    std::int64_t orders_day_ = -1;     // the day of day_orders_ (never saved: a world is saved between days)
    std::vector<DayOrders> day_orders_;
    // Stage 4a.
    Fixed wound_factor(PersonId id) const noexcept;
    void take_wounds(World& world);
    const ConflictSystem* conflicts_ = nullptr;
    std::vector<WoundState> wounds_;  // ascending persons; saved after the people only if not empty
    std::uint8_t watch_activity_ = agenda_code::kNone;  // "vigilar_noche"
    // Stage 4b.
    void add_sequels(PersonId id, std::uint8_t mask);
    // The rest cost of the hard tasks (chest = false) or the mal de pecho
    // multiplier (chest = true) of a person's sequels.
    Fixed sequel_scalar(PersonId id, bool chest) const noexcept;
    struct SequelTable {  // derived: the activities of each sequel as a mask of agenda codes
        bool ready = false;
        const WarData* war = nullptr;
        std::array<std::uint64_t, war_code::kSequels> activities{};
    };
    const SequelTable& sequel_table() const noexcept;
    mutable SequelTable sequel_table_;
    std::vector<SequelState> sequels_;  // ascending persons; saved after the wounds only if not empty
};

}  // namespace galsim
