#pragma once

// Minimal food of H1.5 (design docs/diseno/un-ano-en-castrolandin.md §3.7 and
// the criteria of §3.7.1; ADR 0031): what each house has to eat, what it
// harvests, what it loses in the store, what it eats under the rationing norms
// of the assembly, and the hunger that follows, hooked to the background
// mortality of the demography.
//
// What a house holds is kept PER PERSON, as that person's share of the house
// (ADR 0031): food (grain, legumes, milk and meat already in the store, kcal),
// acorns (kcal), a reserve for a bad year (kcal), seed per crop (g), sown area
// per crop (m2) and livestock per species (expected heads, Fixed raw). Every
// day the shares of the members of each provisional household (P93) are pooled,
// the house acts on its totals, and the totals are split again among the
// members in proportion to their consumption units (the remainder to the
// lowest id), so houses may split, merge and change members without losing or
// creating a single unit. The share of someone who dies or leaves the castro
// goes to the lowest living member of their household of the day before.
//
// What runs (dates and amounts in data/comida.json, weather in data/clima.json,
// energy, yields and losses in data/economia.json):
//  - weather: one draw per agricultural year (1 October) for the whole
//    district (P5): normal or wet year with persistence (P6) and the events
//    A-G; the storm T and the noise of each crop are local (castro, house);
//  - consumption: units by age and sex, plus pregnancy and nursing; the unit is
//    fixed when the food is switched on so that the castro eats
//    energia_persona_dia per person on average;
//  - harvests on their dates: area x yield x weather x noise (x the part reaped
//    in time, for the rain at the harvest, event E); the seed for the next
//    sowing is kept and the rest goes to the store;
//  - sowing on its dates, with the seed kept (short seed comes out of the food;
//    spare seed goes back to it);
//  - livestock in counts: milk from April to August, meat at the autumn
//    selection and at the pig slaughter, replacement in spring;
//  - acorns gathered in autumn, in weeks of the house's food;
//  - storage losses every day;
//  - the ration: the house eats its need, or the share of the rationing norm,
//    or, in the spring gap when the food will not last until the harvest, the
//    share it takes on its own (what the houses do without the player); every
//    member eats the same share of their need (P112);
//  - hunger counter per person (P106) and its effects: work factor and, with
//    long hunger, the extra mortality of under-5s and over-60s;
//  - the norms of the assembly on food (kinds 101, 102, 104, 106-109, 112)
//    are carried out; without a norm, the default option of the catalogue.
//
// Determinism: integers and Fixed only; draws from World::stream keyed by
// (purpose, entity, day or year); settlements, houses and people in id order.

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/economy.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/outside.hpp"
#include "galsim/trade.hpp"
#include "galsim/world.hpp"

namespace galsim {

class PrestigeSystem;

class AgendaSystem;
class AssemblySystem;
class ConstructionSystem;
class DemographySystem;
class NeedsSystem;
class NeighbourSystem;
class ConflictSystem;
class LifeSystem;
class MountainSystem;
class ArrivalsSystem;
class SkillsSystem;
class ZonesSystem;
struct LarderData;

namespace food_code {
// Crops of the food (fixed codes; data/clima.json has one response per crop).
inline constexpr std::size_t kSpelt = 0;    // espelta (winter)
inline constexpr std::size_t kBarley = 1;   // cebada (winter)
inline constexpr std::size_t kMillet = 2;   // mijo (spring)
inline constexpr std::size_t kFoxtail = 3;  // panizo (spring)
inline constexpr std::size_t kBean = 4;     // haba (spring)
inline constexpr std::size_t kCrops = 5;
inline constexpr std::array<std::string_view, kCrops> kCropNames = {"espelta", "cebada", "mijo", "panizo", "haba"};  // data/cultivos.json
// Classes of the food (E2 of the economy, economia.md §16.2; fixed codes, only
// added): the five crops keep their codes (class c = crop c), then meat, milk
// and what the zones gather (without the acorns, kept apart).
inline constexpr std::size_t kClassMeat = 5;
inline constexpr std::size_t kClassMilk = 6;
inline constexpr std::size_t kClassWild = 7;
inline constexpr std::size_t kClasses = 8;
// The order in which a house eats its classes (P1062, P1197): what spoils
// first, first; then grain and beans together, in proportion to what there is.
inline constexpr std::array<std::size_t, 3> kEatFirst = {kClassMilk, kClassMeat, kClassWild};
inline constexpr std::uint8_t kGrainMask = 0x0F;   // classes 0-3 (spelt, barley, millet, foxtail)
inline constexpr std::uint8_t kStoreMask = 0x1F;   // grain and beans: what is lent and given (§16.4)
// Species (fixed codes; "especie" records of data/comida.json).
inline constexpr std::size_t kCattle = 0;
inline constexpr std::size_t kSheep = 1;
inline constexpr std::size_t kGoat = 2;
inline constexpr std::size_t kPig = 3;
inline constexpr std::size_t kSpecies = 4;
// Weather events (codes of data/clima.json, letters of tiempo-anual-y-cosechas.md).
inline constexpr std::size_t kAutumnRain = 0;  // A
inline constexpr std::size_t kColdSpell = 1;   // B
inline constexpr std::size_t kLateFrost = 2;   // C
inline constexpr std::size_t kSpringRain = 3;  // D
inline constexpr std::size_t kHarvestRain = 4; // E
inline constexpr std::size_t kDrySummer = 5;   // F
inline constexpr std::size_t kLateRain = 6;    // G
inline constexpr std::size_t kStorm = 7;       // T (local)
inline constexpr std::size_t kEvents = 8;
// Year class by the joint harvest (P105).
inline constexpr std::uint8_t kNormalYear = 0;
inline constexpr std::uint8_t kScarceYear = 1;
inline constexpr std::uint8_t kBadYear = 2;
inline constexpr std::uint8_t kAnyYear = 0xFF;  // not forced
// Feasts (object of event_kind::kFeast).
inline constexpr std::uint32_t kHarvestFeast = 1;
inline constexpr std::uint32_t kSolsticeFeast = 2;
// The feast of the first pastures (20 March, §3.6 bis): value 0 = held "with
// what there is every day" (the house is rationing or in the dilemma 1).
inline constexpr std::uint32_t kFirstPasturesFeast = 3;
}  // namespace food_code

// The test order that forces a food norm without a vote (criteria tools):
// target = settlement, params = {proposal kind, p0, p1, p2}.
inline constexpr std::uint32_t kTestFoodNorm = order_kind::kTestFirst + 0x0F00U;

struct ConsumptionBand {
    std::int32_t from_age = 0;
    Fixed woman;
    Fixed man;
};

// Share of the hunger excess mortality by age (P106, Iria: weighted mean 1).
struct HungerWeight {
    std::int32_t from_age = 0;
    Fixed weight;
};

struct SpeciesFood {
    Fixed births_per_head;       // births a year per head
    Fixed milk_litres_per_birth;
    Fixed kcal_per_litre;
    Fixed slaughter_share;       // share of the herd slaughtered a year by default
    Fixed meat_kg_per_head;
    Fixed kcal_per_kg_meat;
    // Growth a year without slaughtering females (crecimiento_maximo, P694):
    // the ceiling of a house that rebuilds its herd.
    Fixed max_growth;
};

// Named parameters (kFoodParameters in food.cpp, FOOD_PARAMETERS in
// tools/validar_datos.py). Dates are days of the year (0 = 1 January).
struct FoodParams {
    Fixed pregnancy_nursing_units;
    std::int32_t nursing_days = 365;
    Fixed initial_weeks;
    Fixed initial_weeks_spread;
    std::int32_t initial_acorn_weeks_min = 2;
    std::int32_t initial_acorn_weeks_max = 4;
    Fixed initial_sown_share;
    Fixed initial_herd_min;
    Fixed initial_herd_max;
    Fixed sheep_share;
    Fixed winter_area_per_person;  // ha
    Fixed spring_area_per_person;  // ha
    Fixed millet_share;
    Fixed kcal_per_kg;
    std::int32_t day_births = 59;
    std::int32_t day_sow_beans = 90;
    std::int32_t day_sow_millets = 139;
    std::int32_t day_harvest_winter = 211;
    std::int32_t day_harvest_beans = 221;
    std::int32_t day_harvest_millets = 272;
    std::int32_t day_selection = 287;
    std::int32_t day_sow_winter = 297;
    std::int32_t day_acorns = 318;
    std::int32_t day_pig_slaughter = 323;
    std::int32_t day_solstice_feast = 354;
    std::int32_t day_first_pastures = 78;  // 20 March (P148)
    Fixed first_pastures_days;             // days of house food eaten at that feast
    std::int32_t day_milk_from = 90;
    std::int32_t day_milk_to = 242;
    std::int32_t day_shortage_from = 90;
    std::int32_t day_shortage_to = 211;
    Fixed hunger_threshold;
    std::int32_t hunger_low_days = 7;
    std::int32_t hunger_mid_days = 21;
    std::int32_t hunger_long_days = 42;
    Fixed work_hunger_low;
    Fixed work_hunger_mid;
    Fixed work_short_ration;
    Fixed short_ration;
    // With long hunger, background mortality x (1 + k x the weight of the age).
    Fixed hunger_mortality_k;      // long hunger (mortalidad_hambre_k)
    Fixed hunger_mortality_low_k;  // P1853: low hunger (mortalidad_hambre_baja_k)
    Fixed hunger_mortality_mid_k;  // P1853: middle hunger (mortalidad_hambre_media_k)
    std::int32_t hunger_child_age = 5;
    std::int32_t hunger_elder_age = 60;
    Fixed own_ration;
    Fixed own_ration_min;
    std::int32_t shortage_margin_weeks = 2;
    std::int32_t days_between_shortages = 60;
    Fixed edible_seed_share;
    Fixed acorn_ration_share;
    std::int32_t harvest_feast_days = 2;
    std::int32_t newcomer_weeks = 17;
    std::int32_t help_days = 7;
    std::int32_t help_min_weeks = 8;
    Fixed harvest_loss_all_days;
    Fixed harvest_loss_no_effort;
    // The herd of the house (P693, P694; economia.md §7.4).
    Fixed dowry_share;              // dote_ganado
    Fixed rebuild_threshold;        // umbral_rehacer_rebano
    std::int32_t rebuild_want_days = 30;  // dias_falta_rebano
    Fixed surplus_threshold;        // umbral_excedente_rebano (P704)
    Fixed limit_margin;             // margen_limite_rebano (P754)
    // The forecast of the harvest (E2b, economia.md §16.3).
    std::int32_t forecast_low_pct = 10;   // prevision_percentil_bajo
    std::int32_t forecast_high_pct = 90;  // prevision_percentil_alto
    Fixed forecast_good;                  // prevision_buena
    Fixed forecast_herd_low;              // prevision_ganado_bajo
    // Help and debt between kin (E2c-2, economia.md §16.4).
    std::int32_t loan_weeks = 4;       // prestamo_semanas
    std::int32_t debt_max_weeks = 8;   // deuda_max_semanas
    std::int32_t ask_houses = 2;       // pedir_casas
    std::int32_t ask_wait_days = 28;   // espera_pedir_dias (P1254)
    std::int32_t seed_ask_days = 21;   // pedir_simiente_dias (P1067): asks for seed this many days before sowing
    std::int32_t debt_conflict_days = 30;  // deuda_conflicto_dias (P1073, E-M20): weight 2 above it
    // E2d (§16.5, P1076): the errands 900 and 902 and what they give or cost.
    Fixed forgive_yes;                 // perdon_si: x the trust of the house owed (902)
    std::int32_t share_prestige = 2;        // prestigio_repartir (cause 12): it leaves the house at its line for 4 weeks
    std::int32_t share_prestige_short = 1;  // prestigio_repartir_corto: it falls short
    std::int32_t share_prestige_cap = 6;    // prestigio_repartir_tope: per season
    std::int32_t trust_loan_unpaid = 2;     // confianza_encargo_no_vuelve: lost with the house that lent on your errand (trust cause 12)
    std::int32_t trust_forgive = 1;         // confianza_perdon_pedido: won with the house forgiven (trust cause 13)
    std::int32_t reserve_cost = 5;          // coste_abrir_reserva: prestige to open the reserve (901; P1317)
    // E2d, Una vida (§16.6, P1279): the word of the led person to the head of her house (905, when she
    // does not head it) multiplies its «yes»; a house your house said no to says no to yours this long (903).
    Fixed advice_yes;                       // consejo_si (x1.3)
    Fixed advice_no;                        // consejo_no (x0.7)
    std::int32_t refused_days = 365;        // reciprocidad_dias
    std::int32_t life_ask_wait_days = 61;   // espera_pedir_vida_dias (E-M21): the same house asks hers again after this
    Fixed yes_grade1;                  // si_grado1
    Fixed yes_grade2;                  // si_grado2
    Fixed yes_overdue;                 // si_con_deuda_vencida
    Fixed generous_factor;             // factor_generosa
    Fixed jealous_factor;              // factor_celosa
    Fixed jealous_defers;              // no_devuelve_celosa
    std::int32_t loan_term_days = 365; // plazo_dias
    std::int32_t forgive_years = 2;    // perdon_anios
    std::int32_t bond_years = 3;       // lazo_ayuda_anios
    std::int32_t kin_grade2 = 4;       // parentesco_lazo2
    // E3 (economia.md §17, P1121-P1128): the barter inside the castro.
    std::int32_t trade_weekday = 5;    // trueque_dia_semana
    std::int32_t milk_value_years = 2; // anios_leche_valor
    Fixed seed_factor;                 // factor_simiente
    Fixed need_red;                    // necesidad_rojo (below lo justo)
    Fixed need_amber;                  // necesidad_ambar (lo justo to el margen)
    Fixed need_green;                  // necesidad_verde (el margen to twice it)
    Fixed need_spare;                  // necesidad_sobra (above twice el margen)
    Fixed herd_spare;                  // ganado_sobra
    Fixed ask_base;                    // exigencia_base
    Fixed ask_hunger;                  // exigencia_hambre (P1358: the house with hunger, without character nor mood)
    Fixed ask_generous;                // exigencia_generosa
    Fixed ask_jealous;                 // exigencia_celosa
    Fixed ask_grade2;                  // exigencia_grado2
    Fixed ask_dispute;                 // exigencia_pleito
    Fixed ask_overdue;                 // exigencia_vencida
    Fixed ask_noise;                   // exigencia_ruido
    std::int32_t trade_weeks = 3;      // trueque_semanas
    std::int32_t trade_min_days = 3;   // trueque_minimo_dias
    std::int32_t trade_houses = 2;     // trueque_casas
    std::int32_t trades_per_week = 1;  // trueque_por_semana
    Fixed trade_herd_floor;            // trueque_suelo_ganado: the heads a house in red keeps (x the level)
    Fixed speech_step;                 // palabra_paso
    Fixed speech_max;                  // palabra_max
    // E3c (§5.1, §17.6-§17.7): the table.
    Fixed trade_offence;                    // ofensa: what she gets worth less than this of what she gives
    std::int32_t trade_offence_trust = 1;   // confianza_ofensa (trust cause 14)
    std::int32_t patience_base = 3;         // paciencia_base: rounds a house holds a week
    std::int32_t patience_min = 2;          // paciencia_min
    std::int32_t patience_max = 4;          // paciencia_max
    std::int32_t speech_patience_level = 5; // palabra_paciencia_nivel: her Palabra from here, one more round
    std::int32_t trade_life_wait_days = 0;  // espera_trueque_vida_dias (E-M27 lever; 0: off): no other offer to hers before this
    // E4a (economia.md §18-§19, ADR 0092): what the castro gives out (115).
    Fixed give_cap;                          // aporte_tope: never more than this of what a house may give
    Fixed give_leader;                       // encabeza_parte: the house that heads, x its proportional share
    Fixed give_generous;                     // aporte_generosa: what a generous head puts of what is asked
    Fixed give_jealous;                      // aporte_celosa
    Fixed give_some;                         // aporte_algo: «algo» from this of what it may give
    Fixed give_much;                         // aporte_mucho: «mucho» from this
    std::int32_t give_departure_days = 1;    // aporte_salida_dias: from the assembly to the departure
    std::int32_t give_scarce_days = 30;      // aporte_escasez_dias: C of the core's state of the food
    std::int32_t give_load_kg = 30;          // aporte_carga_kg: a carrier a load
    std::int32_t give_small_heads = 4;       // aporte_cabezas_portador: sheep, goats or pigs a carrier
    std::int32_t give_carriers_min = 2;      // aporte_portadores_min
    std::int32_t gift_kcal_person = 2000;    // regalo_kcal_persona: a day of food of their castro, a head
    std::int32_t gift_days_small = 1;        // regalo_dias_pequeno: below, «pequeño»
    std::int32_t gift_days_big = 3;          // regalo_dias_grande: above, «grande»
    std::int32_t gift_distrust_small = 5;    // regalo_recelo_pequeno
    std::int32_t gift_distrust_good = 10;    // regalo_recelo_bueno
    std::int32_t gift_distrust_big = 15;     // regalo_recelo_grande
    std::int32_t gift_distrust_high = 50;    // regalo_recelo_alto: from here, half
    Fixed gift_back_min;                     // regalo_vuelta_min
    Fixed gift_back_max;                     // regalo_vuelta_max
    std::int32_t gift_back_hunger = 50;      // regalo_vuelta_hambre: their hunger below this on a first day of a season
    std::int32_t gift_back_days = 365;       // regalo_vuelta_dias
    std::int32_t gift_unreturned_distrust = 5;  // regalo_sin_vuelta_recelo: the other castros towards who did not return it
    std::int32_t feast_guest_days = 2;       // banquete_dias: days of food a guest
    std::int32_t feast_castro_days = 1;      // banquete_dias_castro: for every one of the castro
    std::int32_t feast_guests_max = 30;      // banquete_convidados_max (half their castro, at most this)
    Fixed feast_factor;                      // banquete_factor: the distrust, x the gift's
    std::int32_t feast_kinship = 5;          // banquete_parentesco
    std::int32_t feast_month_from = 9;       // banquete_mes_desde (1-12)
    std::int32_t feast_month_to = 12;        // banquete_mes_hasta
    Fixed gift_prestige_share1;              // prestigio_regalo_parte_1: of what the castro keeps
    Fixed gift_prestige_share2;              // prestigio_regalo_parte_2
    Fixed gift_prestige_share3;              // prestigio_regalo_parte_3
    std::int32_t gift_prestige1 = 2;         // prestigio_regalo_1
    std::int32_t gift_prestige2 = 4;         // prestigio_regalo_2
    std::int32_t gift_prestige3 = 6;         // prestigio_regalo_3
    std::int32_t gift_prestige_cap = 10;     // prestigio_regalo_tope: in 365 days
    std::int32_t gift_hoard = 3;             // prestigio_regalo_acaparar: out while a house is in escasez (cause 15)
};

struct ClimateParams {
    Fixed p_normal_to_wet;
    Fixed p_wet_stays;
    Fixed p_wet_event_wet_year;
    Fixed p_wet_event_normal_year;
    Fixed p_late_frost;
    Fixed p_cold_spell;
    Fixed p_dry_normal;
    Fixed p_dry_wet;
    Fixed p_storm;
    Fixed storm_house_share;
    Fixed crop_noise;
    // P1194 (economia.md §16.15), the looks at the field: the house's noise
    // of each crop comes in four parts with these shares of its variance; the
    // first three are seen look_days days before the crop's harvest, the
    // last one at the harvest ("prevision_miradas" of clima.json).
    std::array<std::int32_t, 3> look_days{45, 21, 7};
    std::array<Fixed, 3> look_weight{};
    // Derived when loading: the standard deviation of each part (x crop
    // noise is the draw's) and of what is left after k looks (k = 0..3).
    std::array<Fixed, 4> look_sd{};
    std::array<Fixed, 4> rest_sd{};
    std::int32_t year_start_day = 273;  // 1 October
    Fixed scarce_threshold;
    Fixed bad_threshold;
    Fixed terrible_prob;  // P1856: anio_terrible_prob, a cold and rainy year (0016 §2)
    // The weather of each day (contract §23, P394; weather.hpp). Not used by
    // the food: the harvests come only from the weather of the year.
    Fixed rain_persistence;    // persistencia_lluvia: p11 = max(this, p)
    Fixed rain_wet_year;       // lluvia_anio_lluvioso: p x this in a wet year
    Fixed rain_wet_event;      // lluvia_suceso_humedo: p x this in the months of a wet event
    Fixed rain_dry_summer;     // lluvia_verano_seco: p x this in the months of the dry summer
    Fixed rain_max;            // lluvia_maxima: p never above this
    Fixed drizzle_cold;        // orballo_frio: share of drizzle days, October-March
    Fixed storm_cold;          // temporal_frio
    Fixed drizzle_warm;        // orballo_calido: April-September
    Fixed storm_warm;          // temporal_calido
    Fixed period_drizzle;      // tramo_orballo: chance that a period of a drizzle day rains
    Fixed period_rain;         // tramo_lluvia
    Fixed period_storm;        // tramo_temporal
};

// Days of rain, frost and heat of each month ("dia_mes" records of clima.json).
struct DayClimate {
    Fixed rain_days;
    Fixed frost_days;
    Fixed heat_days;
    Fixed wind;  // chance of a windy day (weather.hpp; M1b of the mountain)
};

struct WeatherEventDef {
    std::string id;
    char letter = '?';
    std::int32_t day = 0;  // day of the year it shows (and is logged)
    bool wet = false;
    // Months (bit m, 0 = January) where it changes the rain of each day
    // ("meses_lluvia", optional; weather.hpp): a wet event multiplies it, a
    // dry one (F) too, by its own factor.
    std::uint16_t rain_months = 0;
};

class FoodData {
public:
    FoodParams params;
    std::vector<ConsumptionBand> bands;  // ascending from age 0
    std::vector<HungerWeight> hunger_weights;  // ascending from age 0
    std::array<SpeciesFood, food_code::kSpecies> species{};
    ClimateParams climate;
    std::array<WeatherEventDef, food_code::kEvents> events{};
    std::array<std::array<Fixed, food_code::kEvents>, food_code::kCrops> response{};
    std::array<DayClimate, 12> day_climate{};  // 0 = January
    EconomyParams economy;

    // Consumption units of a person of `age` (without pregnancy or nursing).
    Fixed units_for(std::int64_t age_years, Sex sex) const noexcept;
    // Weight of `age_years` in the hunger excess mortality.
    Fixed hunger_weight(std::int64_t age_years) const noexcept;
    // Seed needed per hectare (kg): yield per hectare / yield per seed (the
    // common 1:5 of economia.json).
    Fixed seed_kg_per_ha() const noexcept;
    // E2s (economia.md §16.3 bis, P1089): the dose of `crop` (simiente_kg_ha
    // of cultivos.json, Columela II 9-10 as an analogy), or the common 1:5
    // without it. One definition for the sowing, the seed kept at the harvest,
    // the founding and the larder's lo justo.
    Fixed seed_kg_per_ha(std::size_t crop) const noexcept;
    std::array<Fixed, food_code::kCrops> seed_dose{};  // filled by the loaders (zero: the common 1:5)
};

struct FoodLoadResult {
    std::optional<FoodData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/comida.json ({"esquema": "comida"}) and
// data/clima.json ({"esquema": "clima"}), with the economy already loaded.
// Mirrors tools/validar_datos.py: every named parameter once, with its unit and
// range; dates "MM-DD"; contiguous consumption bands from age 0; the four
// species; the eight weather events with their codes; one response per crop,
// with the eight multipliers in 0..1.
FoodLoadResult food_from_json(const json::Value& food, const json::Value& climate, const EconomyParams& economy);

// E2s: reads the "simiente_kg_ha" of the crops of the food from cultivos.json
// ({"esquema": "cultivo"}; ids espelta, cebada, mijo, panizo, haba) into
// `data`. Mirrors check_crops of tools/validar_datos.py: an object with
// "valor" (kg, more than 0 and at most 1000) and "rango" [lo, hi] around it.
// Returns an error message, or empty.
std::string seed_doses_from_json(const json::Value& crops, FoodData& data);

// Reads comida.json, clima.json, economia.json and (E2s) cultivos.json from `data_dir`.
FoodLoadResult load_food(const std::string& data_dir);

// The weather of an agricultural year (1 October to 30 September).
struct YearWeather {
    std::int32_t year = 0;        // astronomical year of its 1 October
    bool wet = false;             // wet type of year (P6)
    std::uint32_t events = 0;     // bit e = event e (food_code::kAutumnRain...), district-wide
    Fixed joint;                  // joint harvest of the default mix, without noise (P105)
    std::uint8_t year_class = food_code::kNormalYear;
    bool has(std::size_t event) const noexcept { return event < 32 && ((events >> event) & 1U) != 0; }
    friend bool operator==(const YearWeather&, const YearWeather&) = default;
};

// What a castro has eaten, produced and lost since the food was switched on
// (kcal unless noted). The food in the stores (food + acorns + reserve of every
// share) always equals initial + harvested + milk + meat + acorns_gathered +
// seed_to_food + arrived - eaten - lost_storage - feasts - seed_from_food - departed.
struct FoodLedger {
    std::int64_t initial = 0;
    std::int64_t harvested = 0;       // to the store, after keeping the seed
    std::int64_t milk = 0;
    std::int64_t meat = 0;
    std::int64_t acorns_gathered = 0;
    std::int64_t seed_to_food = 0;    // spare seed eaten as food
    std::int64_t eaten = 0;           // from the stores
    std::int64_t eaten_acorns = 0;    // part of eaten
    std::int64_t eaten_seed = 0;      // from the seed (not part of eaten)
    std::int64_t lost_storage = 0;
    std::int64_t feasts = 0;
    std::int64_t seed_from_food = 0;  // food turned into seed
    std::int64_t departed = 0;        // shares lost with a house that died out or left
    std::int64_t need = 0;            // sum of daily needs at full ration
    std::int64_t person_days = 0;
    std::int64_t hunger_deaths = 0;
    std::int64_t arrived = 0;         // brought by people who came to live here
    std::int64_t wild = 0;            // hunted, fished and gathered (zones, ADR 0055)
    // E4a (ADR 0092): what neighbours gave back for a gift (what the castro
    // gives out goes with the feasts).
    std::int64_t received = 0;
    std::int64_t stores() const noexcept {
        return initial + arrived + harvested + milk + meat + acorns_gathered + seed_to_food + wild + received - eaten -
               lost_storage - feasts - seed_from_food - departed;
    }
    friend bool operator==(const FoodLedger&, const FoodLedger&) = default;
};

// Heads that changed hands outside the replacement and the selection (P692,
// P693; Fixed raw expected heads per species), since the food was switched on.
// G4 and G5 of galsim_herd_criteria read it.
struct HerdLedger {
    using Heads = std::array<std::int64_t, food_code::kSpecies>;
    Heads died_lost{};   // left with a dead person: only if nobody is left in the castro (G4)
    Heads moved_lost{};  // left with someone who moved out, beyond the dowry: only if nobody is left
    Heads to_kin{};      // a dead or departed person's share to the nearest kin in the castro (P692)
    Heads to_castro{};   // ... or, without kin, to the house with fewest heads per mouth (P692)
    Heads dowry_out{};   // taken by whoever left to live with a partner elsewhere (P693)
    Heads dowry_in{};    // brought by whoever came to live with a partner from a castro without food (P693)
    friend bool operator==(const HerdLedger&, const HerdLedger&) = default;
};

// The value of the herd events (kHerdInherited, kHerdDowry): whole heads per
// species (rounded, 12 bits each, capped at 4095) and how (bits 48-55).
namespace herd_value {
inline constexpr std::uint8_t kToKin = 1;     // kHerdInherited: the nearest kin in the castro
inline constexpr std::uint8_t kToCastro = 2;  // kHerdInherited: the castro gives it to the poorest house
inline constexpr std::uint8_t kOut = 1;       // kHerdDowry: taken out
inline constexpr std::uint8_t kIn = 2;        // kHerdDowry: brought in
inline constexpr std::uint8_t kLeft = 3;      // kHerdDowry: a house that left by a conflict took it all (ADR 0063 §12.1.7)
// kHerdInherited (P742): the usual chain (partner, parents, children,
// siblings), only for an adult with a whole head or more.
inline constexpr std::uint8_t kToFamily = 3;
// kHerdInherited with kToFamily: the heir lived in the same house (P742).
inline constexpr std::int64_t kSameHouse = std::int64_t{1} << 56;
constexpr std::int64_t pack(const std::array<std::int64_t, food_code::kSpecies>& whole, std::uint8_t how) noexcept {
    std::uint64_t v = std::uint64_t{how} << 48;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::int64_t n = whole[k] < 0 ? 0 : whole[k] > 4095 ? 4095 : whole[k];
        v |= static_cast<std::uint64_t>(n) << (12 * k);
    }
    return static_cast<std::int64_t>(v);
}
constexpr std::int64_t heads(std::int64_t value, std::size_t species) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(value) >> (12 * species)) & 0xFFFU);
}
constexpr std::uint8_t how(std::int64_t value) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(value) >> 48) & 0xFFU);
}
// kHerdRebuild: bits 0-3 the species a house keeps to rebuild, bits 8-11
// those below the level it slaughters as always because it went short.
constexpr std::int64_t rebuild(std::uint8_t kept, std::uint8_t short_of_food) noexcept {
    return static_cast<std::int64_t>(kept) | (static_cast<std::int64_t>(short_of_food) << 8);
}
constexpr std::uint8_t kept_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>(value & 0xF); }
constexpr std::uint8_t short_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>((value >> 8) & 0xF); }
// The castro's events of a slaughter day (kHerdRebuild and kHerdSurplus with
// subject 0; P741, P744): bits 0-3 the species (kept or surplus), bits 4-7
// those whose rate, with the norm 109 in force, is above the usual share s,
// bit 12 set (the fields below exist), bits 16-23 the norm 109 in points +
// 128, bits 24-63 the whole heads of each species left after the slaughter
// (10 bits each, capped at 1023). Events recorded before P741 have only the
// species: has_detail() is false.
inline constexpr std::int64_t kDetail = std::int64_t{1} << 12;
constexpr std::int64_t castro_day(std::uint8_t species, std::uint8_t above_usual, std::int64_t norm109,
                                  const std::array<std::int64_t, food_code::kSpecies>& whole_left) noexcept {
    const std::int64_t n = norm109 < -128 ? -128 : norm109 > 127 ? 127 : norm109;
    std::uint64_t v = static_cast<std::uint64_t>(species & 0xFU) | (static_cast<std::uint64_t>(above_usual & 0xFU) << 4) |
                      static_cast<std::uint64_t>(kDetail) | (static_cast<std::uint64_t>(n + 128) << 16);
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::int64_t h = whole_left[k] < 0 ? 0 : whole_left[k] > 1023 ? 1023 : whole_left[k];
        v |= static_cast<std::uint64_t>(h) << (24 + 10 * k);
    }
    return static_cast<std::int64_t>(v);
}
constexpr std::uint8_t species_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>(value & 0xF); }
constexpr std::uint8_t above_usual_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>((value >> 4) & 0xF); }
constexpr bool has_detail(std::int64_t value) noexcept { return (value & kDetail) != 0; }
constexpr std::int64_t norm_of(std::int64_t value) noexcept {
    return has_detail(value) ? static_cast<std::int64_t>((static_cast<std::uint64_t>(value) >> 16) & 0xFFU) - 128 : 0;
}
constexpr std::int64_t left_of(std::int64_t value, std::size_t species) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(value) >> (24 + 10 * species)) & 0x3FFU);
}
}  // namespace herd_value

// The arithmetic of the classes (E2a, economia.md §16.2, P1061): what goes
// out is counted on the total, as before, and then taken from the classes with
// exact integer division, so that the classes always sum to the total. Pure
// functions (also for the tests).
namespace food_classes {
using Classes = std::array<std::int64_t, food_code::kClasses>;
// floor(a x b / c) for a, b >= 0 and c > 0, without overflow.
std::int64_t mul_div(std::int64_t a, std::int64_t b, std::int64_t c) noexcept;
std::int64_t total(const Classes& classes) noexcept;
// Takes `amount` from the classes of `mask` in proportion to what each has
// (floor, the remainder one by one to the lowest codes that still have some);
// returns what was taken (at most the sum of the mask). `out` (may be null)
// adds what left each class.
std::int64_t take_share(Classes& classes, std::int64_t amount, std::uint8_t mask, Classes* out = nullptr) noexcept;
// Takes `amount` in the order of eating (P1062): `first` before anything
// (kClasses: none), then milk, meat, the wild food, and grain and beans in
// proportion (P1197). Returns what was taken.
std::int64_t take_eat(Classes& classes, std::int64_t amount, std::size_t first = food_code::kClasses,
                      Classes* out = nullptr) noexcept;
// What a house gives or lends (P118, the conflicts, §16.4): grain and beans in
// proportion first, then in the order of eating.
std::int64_t take_give(Classes& classes, std::int64_t amount, Classes* out = nullptr) noexcept;
// Adds `amount` to the classes with the weights `mix` (the remainder to the
// lowest code with weight; all to `fallback` if every weight is zero).
void add_mix(Classes& classes, std::int64_t amount, const Classes& mix, std::size_t fallback = food_code::kSpelt) noexcept;
// Splits `whole` among parts that sum to total(whole): part i gets classes
// summing to parts[i], each class in proportion; every class is given out.
// `assign(i, classes)`.
template <typename Fn>
void split(const Classes& whole, std::span<const std::int64_t> parts, Fn&& assign);
}  // namespace food_classes

// The words of the forecast (E2b, §16.3): the centre of the range against a
// normal year.
namespace forecast_code {
inline constexpr std::uint8_t kGood = 0;    // buena (>= prevision_buena)
inline constexpr std::uint8_t kNormal = 1;  // normal
inline constexpr std::uint8_t kPoor = 2;    // floja (below umbral_escasez)
inline constexpr std::uint8_t kBad = 3;     // mala (below umbral_anio_malo)
}  // namespace forecast_code

// What a crop in the ground of a house will give (E2b, §16.3, P1063): the
// range of the kilos reaped (percentiles prevision_percentil_bajo and _alto of
// the weather still to come, the house's noise and the local storm), "if it is
// reaped in time" (the rain at the harvest with every hand at work).
struct HarvestForecast {
    bool on = false;            // the crop is in the ground
    std::int64_t kg_lo = 0;     // kilos reaped
    std::int64_t kg_hi = 0;
    std::int64_t kcal_lo = 0;   // the low end to the food, after keeping the seed (P1064)
    std::int64_t kcal_hi = 0;   // the high end the same way, only `with_high` (the larder's month that comes, §4.6)
    std::uint8_t word = forecast_code::kNormal;
    std::int64_t harvest_day = 0;  // world day of its harvest
};

// The values of the events 90-94 (E2c-2, §16.7): kcal in bits 0-39, then
// 4-bit fields (class, grade, cause or reason, flags).
namespace loan_value {
// Causes of a loan (kLoan).
inline constexpr std::uint8_t kAsked = 0;      // pedido
inline constexpr std::uint8_t kOrdered = 1;    // encargo tuyo (900)
inline constexpr std::uint8_t kReserve = 2;    // la reserva del castro abierta (901): lender 0
inline constexpr std::uint8_t kSeed = 3;       // simiente (P1067)
inline constexpr std::uint8_t kLife = 4;       // Una vida: your house asked (903)
inline constexpr std::uint8_t kNoReturn = 5;   // sin devolver (P1074: a house that cannot work)
inline constexpr std::uint8_t kOrderedSeed = 6;  // encargo tuyo de simiente (900 with a crop, P1538)
// Reasons of a refusal (kLoanRefused).
inline constexpr std::uint8_t kNoSpare = 0;    // no le sobra
inline constexpr std::uint8_t kSaidNo = 1;     // dijo que no
inline constexpr std::uint8_t kOverdueHere = 2;  // deuda vencida con esa casa
inline constexpr std::uint8_t kErrandNo = 3;     // no a tu encargo de prestar (900)
inline constexpr std::uint8_t kWontForgive = 4;  // no a tu encargo de perdonar (902)
inline constexpr std::uint8_t kNothingAbove = 5; // 900: nada por encima de su lo justo (the sure «no»)
inline constexpr std::uint8_t kYouSaidNo = 6;    // Una vida: your house said no (905), kept for the reciprocity
inline constexpr std::uint8_t kRefusedBefore = 7;  // Una vida (903): «cuando os pedimos nosotros, no hubo nada»
// kRepaid flags: bit 0 in time, bit 1 all of it, bit 2 given back by your word (904, Una vida).
inline constexpr std::uint8_t kInTime = 1;
inline constexpr std::uint8_t kAll = 2;
inline constexpr std::uint8_t kByYou = 4;
// kDebtForgiven reasons.
inline constexpr std::uint8_t kCouldNot = 0;    // no pudo
inline constexpr std::uint8_t kNobodyLeft = 1;  // no queda nadie de la casa que debía
inline constexpr std::uint8_t kNoHeir = 2;      // no queda nadie de la casa que prestó
inline constexpr std::uint8_t kForgiven = 3;    // perdonada por quien dio (Una vida, E2d)
inline constexpr std::uint8_t kAskedForgive = 4;  // encargo 902 (E2d)
constexpr std::int64_t pack(std::int64_t kcal, std::uint8_t a, std::uint8_t b = 0, std::uint8_t c = 0, std::uint8_t d = 0) noexcept {
    const std::uint64_t k = static_cast<std::uint64_t>(kcal < 0 ? 0 : kcal) & ((std::uint64_t{1} << 40) - 1);
    return static_cast<std::int64_t>(k | (std::uint64_t{a & 0xFU} << 40) | (std::uint64_t{b & 0xFU} << 44) |
                                     (std::uint64_t{c & 0xFU} << 48) | (std::uint64_t{d & 0xFU} << 52));
}
constexpr std::int64_t kcal_of(std::int64_t v) noexcept { return static_cast<std::int64_t>(static_cast<std::uint64_t>(v) & ((std::uint64_t{1} << 40) - 1)); }
constexpr std::uint8_t field(std::int64_t v, int i) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> (40 + 4 * i)) & 0xFU);
}
}  // namespace loan_value

// A debt between two houses (E2c-2, §16.4, P1071): the members of each house
// the day of the loan (the house is found again by any of them still living
// in the castro; without one, the debt goes with whoever is left).
struct Debt {
    std::uint32_t id = 0;
    SettlementId settlement = kNoSettlement;
    std::vector<PersonId> lender;
    std::vector<PersonId> borrower;
    std::int64_t given = 0;  // kcal lent
    std::int64_t left = 0;   // kcal still owed
    std::int64_t day = 0;
    std::uint8_t grade = 0;
    std::uint8_t food_class = 0;  // the class most given
    bool could = false;           // the borrower could pay back at some review
    bool overdue = false;         // told overdue (event 93)
    friend bool operator==(const Debt&, const Debt&) = default;
};

// A loan paid back: the two houses keep a bond of grade 2 lazo_ayuda_anios.
struct RepaidBond {
    std::vector<PersonId> a;
    std::vector<PersonId> b;
    std::int64_t day = 0;
    friend bool operator==(const RepaidBond&, const RepaidBond&) = default;
};

// A house as the food sees it (the last day processed).
struct HouseFood {
    PersonId house = kNobody;  // provisional household id (lowest member)
    SettlementId settlement = kNoSettlement;
    std::vector<PersonId> members;
    std::int64_t need_day = 0;  // kcal at full ration
    std::int64_t food = 0;
    // The food by class (kcal; food_code::kClass..., E2 §16.2): sums to `food`.
    std::array<std::int64_t, food_code::kClasses> classes{};
    std::int64_t acorns = 0;
    std::int64_t reserve = 0;
    std::array<std::int64_t, food_code::kCrops> seed_g{};
    std::array<std::int64_t, food_code::kCrops> area_m2{};
    std::array<Fixed, food_code::kSpecies> heads{};
    std::int32_t ration_pct = 100;  // share of the need eaten on the last day
    std::int32_t max_hunger = 0;
    bool shortage = false;          // in the spring gap (dilemma 1 trigger) within the last 60 days
    // Bit k: the castro below umbral_rehacer_rebano of its level of species k
    // per consumption unit (P694, P704: "rehaciéndose" in the house's card;
    // the same for every house of the castro). Only in houses().
    std::uint8_t rebuilding = 0;
    // Bit k: the castro above umbral_excedente_rebano ("sobra", P704).
    std::uint8_t surplus = 0;
    std::int64_t units_x100 = 0;  // consumption units of the house x 100
    // Weeks of food (P109): stores without seed / weekly need at full ration, in tenths.
    std::int64_t weeks_x10() const noexcept;
};

// E2e (P671, causes 15 and 16 of the prestige; economia.md §16.5): the houses
// of a castro as the loans see them today (one definition of lo justo and el
// margen, FoodSystem::margin_line) and what the castro could give each one:
// the reserve set aside by the other houses plus what they have above their
// margin (grain and beans, as a loan gives).
struct CastroCover {
    std::vector<PersonId> house;  // lowest member of each house, in house-id order
    std::vector<std::vector<PersonId>> members;
    std::vector<std::int64_t> need_day;
    std::vector<std::int64_t> free;     // food + acorns (what counts against lo justo)
    std::vector<std::int64_t> reserve;  // set aside for a bad year (norm 106)
    std::vector<std::int64_t> just;
    std::vector<std::int64_t> margin;
    std::vector<std::int64_t> spare;    // max(0, min(food - margin, grain and beans))
    // What house g lacks, as a loan would ask it: min(lo justo - free,
    // prestamo_semanas of its need); 0 if it is not below lo justo.
    std::vector<std::int64_t> gap;
    // A member of house g went hungry (hunger_of >= dias_hambre_bajo).
    std::vector<std::uint8_t> hungry;
    // What the castro could give house g: the spare of its kin houses (900
    // only between kin, P1281) and, if the house goes hungry, the reserve of
    // the other houses (901 opens it to any house; the reserve is for hunger,
    // «pasó hambre con la reserva llena», modos-de-juego §4.10.5).
    std::vector<std::int64_t> could;
    std::size_t size() const noexcept { return house.size(); }
    std::int64_t could_for(std::size_t g) const noexcept { return could[g]; }
};

// The herd of a castro as the food would decide it at its next slaughter day
// (P740, P745; FoodSystem::herd_view): the same reckoning as the selection
// and the pig slaughter, read-only, for the text's card, `gente`, the
// assembly and the test view.
struct HerdView {
    bool on = false;
    std::int64_t units_x100 = 0;                // consumption units of the castro x 100
    std::array<Fixed, food_code::kSpecies> heads{};  // the castro's heads
    std::array<Fixed, food_code::kSpecies> level{};  // heads per consumption unit (P694)
    // Heads per unit over the level, in tenths of a percent (-1: unknown level).
    std::array<std::int64_t, food_code::kSpecies> per_mille{};
    std::uint8_t rebuilding = 0;   // bit k: below umbral_rehacer_rebano (P704)
    std::uint8_t surplus = 0;      // bit k: above umbral_excedente_rebano
    std::uint8_t above_usual = 0;  // bit k: the next rate, 109 summed, above s (P741)
    // P754: bit k within margen_limite_rebano of umbral_rehacer_rebano
    // (near_rebuild) or of umbral_excedente_rebano (near_surplus), both ends
    // included. The autumn assembly calls these «al límite» and announces
    // neither «pocas» nor «sobran» for them: a birth, a wedding or a death
    // before the slaughter day may tip them either way.
    std::uint8_t near_rebuild = 0;
    std::uint8_t near_surplus = 0;
    std::uint8_t at_limit() const noexcept { return static_cast<std::uint8_t>(near_rebuild | near_surplus); }
    // What the assembly announces (P745, P754): the plan without the species at the limit.
    std::uint8_t said_rebuilding() const noexcept { return static_cast<std::uint8_t>(rebuilding & ~at_limit()); }
    std::uint8_t said_surplus() const noexcept { return static_cast<std::uint8_t>(surplus & ~at_limit()); }
    std::int64_t norm109 = 0;      // points of the norm 109 in force (0 without it)
    std::array<Fixed, food_code::kSpecies> base{};   // next rate of a house that did not go short, before the 109
    std::array<Fixed, food_code::kSpecies> rate{};   // the same, 109 summed and kept in [0, 1]
    std::array<Fixed, food_code::kSpecies> usual{};  // s of comida.json
    std::array<std::int64_t, food_code::kSpecies> next_day{};  // world day of the next slaughter of each species
    struct House {
        PersonId house = kNobody;  // lowest member
        std::vector<PersonId> members;
        std::array<Fixed, food_code::kSpecies> heads{};
        std::int64_t units_x100 = 0;
        bool short_of_food = false;  // went short in dias_falta_rebano: slaughters as always
    };
    std::vector<House> houses;  // in house-id order
};

namespace detail {
struct TradeHouse;  // food_trade.cpp: a house as the barter sees it this week
struct TradeWeek;
// Two houses as the barter sees them (§17.3-§17.4): their bond, an open
// conflict inside between them, one closed within the ladder's window, and
// an overdue debt between them.
struct TradePair {
    std::uint8_t grade = 0;
    bool open = false;
    bool closed = false;
    bool overdue = false;
};
}  // namespace detail

// E3b (economia.md §17.6, P1129): what a house of the castro would give and
// ask, now, for one unit of each good (a cesto of each food class, in the kcal
// the caller says; one head). The same appraisal as the weekly barter.
struct TradeAppraisal {
    PersonId house = kNobody;  // lowest member
    // Aprecio (§17.2) of receiving and of giving one unit (0: no unit).
    std::array<std::int64_t, trade_good::kGoods> get{};
    std::array<std::int64_t, trade_good::kGoods> give{};
    // What it holds: kcal of each food class, raw heads of each species.
    std::array<std::int64_t, trade_good::kGoods> amount{};
    // Bit g: it may give one unit above its floor (§17.2; the offer of §17.6).
    std::uint16_t spare = 0;
    // Bit g: it is short of g, red or amber (the food for the food goods, also
    // the seed of g in its window; the species under ganado_ambar): the demand.
    std::uint16_t short_of = 0;
    // Bit c: the seed of crop c in red or amber in its window (the reason «les falta simiente»).
    std::uint16_t seed_short = 0;
};

class FoodSystem final : public System {
public:
    // `agenda` gives the households and capacities, `demography` the partners,
    // pregnancies, the life table and the deaths; `assembly` the norms. All
    // owned by the same world; none may be null.
    FoodSystem(FoodData data, const AgendaSystem* agenda, DemographySystem* demography,
               const AssemblySystem* assembly);

    std::string_view name() const noexcept override { return "food"; }
    void on_day(World& world) override;
    OrderResult on_order(World& world, const Order& order) override;
    // No state until switched on for a settlement: worlds without food keep
    // their hashes (ADR 0026 pattern).
    bool has_state() const noexcept override { return !settlements_.empty(); }

    // Switches the food on for `settlement` today (the situation of §3.1 for
    // each house) and draws the weather of the current agricultural year (the
    // first time). False if already on or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;
    // Test option (criteria tools, P105): the next agricultural year drawn
    // (including the one drawn by enable) is redrawn until its class is
    // `year_class`. Cleared once used. Part of the state.
    void force_next_year(std::uint8_t year_class) noexcept { forced_year_ = year_class; }
    // Test option (C6-style experiments): force a weather event in the next
    // drawn year (bit mask added to the draw). Cleared once used.
    void force_next_events(std::uint32_t mask) noexcept { forced_events_ = mask; }

    // Whether a proposal kind is carried out by the food (P92: the others are
    // still kept without effect).
    static bool executes(std::uint32_t kind) noexcept;
    // P1311 (calidad 0082 d): when a passed decision of a kind the food carries out stops
    // counting, as norm() reads it: replaced by a later one of its kind, a year after the vote,
    // or (102) after its days or at the first winter harvest. `why`: 0 it never ends (not the
    // food's), 1 replaced, 2 the year, 3 the harvest (or its days). Read-only.
    struct NormEnd {
        std::int64_t day = INT64_MAX;
        std::uint8_t why = 0;
    };
    NormEnd norm_end(const World& world, std::uint32_t kind, SettlementId settlement, std::int64_t day,
                     const std::array<std::int64_t, 3>& approved) const;

    // The houses of a settlement on the last day processed, in house-id order.
    // `day` < 0: today. Another day (the vote of a probe, QA regalo R4): the
    // holdings of now with the households, ages and lines of that day.
    std::vector<HouseFood> houses(const World& world, SettlementId settlement, std::int64_t day = -1) const;
    // The houses as the food grouped them today, with their shares at the end
    // of its day (derived: empty if the food did not process `settlement`
    // today, e.g. after loading). Without the castro's herd marks (rebuilding,
    // surplus). For the larder (ADR 0076), which reads them once a day: it
    // saves a second pass over the provisional households.
    std::vector<HouseFood> houses_processed(const World& world, SettlementId settlement) const;
    // The same into `out`, keeping the memory of its vectors (the larder, every day; DV8).
    void houses_processed(const World& world, SettlementId settlement, std::vector<HouseFood>& out) const;
    // DU12a (ADR 0033): those groups as bytes, out of the world's save and hash,
    // for the text's envelope, so that a loaded game reads the day it was saved
    // as without cutting (the concord, the larder's cover). load_day rejects
    // bytes that do not fit the loaded `world` and then keeps nothing (day_memory.cpp).
    std::vector<std::byte> save_day() const;
    bool load_day(const World& world, std::span<const std::byte> bytes);
    // E2e: the houses as the food grouped them today with their lo justo, el
    // margen and what the castro could give each one (empty if the food did not
    // process `settlement` today). For the prestige's causes 15 and 16; read only.
    // Without `with_could`, `hungry` and `could` stay empty (the concord, P1350: no kinship per pair).
    CastroCover cover_today(const World& world, SettlementId settlement, bool with_could = true) const;
    // Iria (QA 4 of the food, 2c-3): «no les llega hasta la siega» of a house by the core's own count,
    // the larder's J0 (larder.cpp: lo justo without the floor of dias_minimos_comida in its last days)
    // with just_kcal's floor; pure, for the talk condition casa_no_llega (a template drawn by the core
    // never reads the larder, whose memory is not saved).
    bool reaches_harvest(const World& world, SettlementId sid, const HouseFood& house) const;
    // The house food of an arbitrary group of living people (their shares
    // summed), with the need of `day`. For the assembly, whose houses are those
    // of its own day.
    HouseFood group(const World& world, std::span<const PersonId> members, std::int64_t day) const;
    std::int32_t hunger_of(PersonId id) const noexcept;
    // P1853: the k of a hunger counter (0 below hambre_baja_dias; the low, middle or long k).
    Fixed hunger_k(std::int32_t counter) const noexcept;
    // P1855: the house of `person` (in a castro with the food) does not reach the harvest by
    // reaches_harvest; `house` gets its head. False without the food there. A pass over the world.
    bool house_short(const World& world, PersonId person, PersonId* house = nullptr) const;
    // Work factor of a person from hunger and ration (1, 0.9, 0.75...).
    Fixed work_factor(PersonId id) const noexcept;
    // The skills (owned by the same world, may be null): in the reaping under
    // rain (event E) each adult's work factor is multiplied by their field
    // yield (design habilidades.md §8.2; ADR 0037). 1 without skills.
    void set_skills(const SkillsSystem* skills) noexcept { skills_ = skills; }
    // The construction (owned by the same world, may be null): the spring
    // sowing of a house shrinks with the field slots the norm 100 moved to the
    // huts (field_share_lost, P315; ADR 0043).
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    // The needs (owned by the same world, may be null; ADR 0047): the meals of
    // each person (P372-P374: a share parte_almuerzo at dawn for whoever slept
    // where the house sleeps, the rest at supper for whoever spends the evening
    // near home), the hunger of each one with their own ration, and the factor
    // of the morning's rest in the reaping under rain. With everyone at both
    // meals, the food is exactly as without needs (N7).
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    // The zones (owned by the same world, may be null; ADR 0055): the kcal a
    // member brought yesterday from the hunting, fishing and gathering go to
    // the house's food (ledger "wild"), and whoever is away on an errand eats
    // what they carried (both meals, from the house).
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    // The neighbours (owned by the same world, may be null; ADR 0063 stage 2):
    // the heads stolen last night leave the house this morning, taken from
    // the share of the house's lowest member of yesterday before the day's
    // departures are settled (the house's total never goes below zero).
    void set_neighbours(const NeighbourSystem* neighbours) noexcept { neighbours_ = neighbours; }
    // The conflicts (owned by the same world, may be null; ADR 0063 §11.1):
    // what they moved yesterday arrives this morning, after the thefts: heads
    // back to a house or paid out of it, and the food of the gift to a
    // mediator (it leaves the castro: counted with the feasts). To the share
    // of the house's lowest member of that day; if it is gone, to a member of
    // its house; heads out are what the house had the day they were decided.
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // The mountain (owned by the same world, may be null; ADR 0075): the
    // sowing of a house with a field to clear x its part open, its first
    // harvest of a field taken in stage 1 x cosecha_etapa1, and the milk x the
    // castro's pasture; all as the mountain left them yesterday.
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }
    // The houses (lowest member) whose acorn store filled today with what the
    // zones brought (P592; derived, read by the zones the same day).
    std::span<const PersonId> acorns_filled() const noexcept { return acorns_filled_; }
    // Today's harvests (derived, not saved nor hashed; conversacion.md §12.3, P923): the house,
    // the crop and r = kg / (hectares x yield per hectare), the weather and the noise of that field.
    struct Harvested {
        PersonId house = kNobody;
        std::uint8_t crop = 0;
        Fixed ratio;
    };
    std::span<const Harvested> harvested_today() const noexcept { return harvested_today_; }
    // P1196 (E2c), derived: the kcal of milk that spoilt at the end of the
    // day in every castro (more than the houses' need). For the criteria (E-M23).
    std::int64_t milk_spare_today() const noexcept { return milk_spare_today_; }
    // Derived, for the criteria (Iria, P1197): the kcal eaten today from
    // each class in every castro (the day's ration, without the feasts).
    const food_classes::Classes& eaten_today() const noexcept { return eaten_today_; }
    // The herds of today's dead that went to an heir of the castro (ADR 0063
    // §12.2, the inheritance; derived, not saved, empty after loading): read
    // the same day by the conflicts, which run later. Whole heads.
    struct Inherited {
        PersonId dead = kNobody;
        PersonId heir = kNobody;
        std::array<std::int64_t, food_code::kSpecies> heads{};
    };
    std::span<const Inherited> inherited(std::int64_t day) const noexcept {
        return day == inherited_day_ ? std::span<const Inherited>(inherited_) : std::span<const Inherited>();
    }
    // Share in % of their need a person ate on the last day processed (derived,
    // not saved): their meals x the house's ration. 100 for someone the food
    // did not process.
    std::uint8_t ate_pct(PersonId id) const noexcept;
    // The parameters of a food norm in force (an approved or forced one, or
    // the default option of the catalogue), or nullopt.
    std::optional<std::array<std::int64_t, 3>> norm_in_force(std::uint32_t kind, SettlementId settlement,
                                                             std::int64_t day) const;
    const FoodLedger* ledger(SettlementId settlement) const noexcept;
    // The heads that changed hands by deaths, moves and weddings (P692, P693).
    const HerdLedger* herd_ledger(SettlementId settlement) const noexcept;
    // The castro's level (P694): heads of each species per consumption unit
    // the day the food was switched on (zero: unknown, a game saved before
    // P694; the houses then never rebuild).
    std::array<Fixed, food_code::kSpecies> herd_level(SettlementId settlement) const noexcept;
    // P740: the castro's herd and what its next slaughter day would do (empty
    // `on` if the food is off there). Only on demand: O(people).
    HerdView herd_view(const World& world, SettlementId settlement) const;
    // Test hook (G6 of galsim_herd_criteria): every share of `settlement`
    // keeps `factor` of its heads of every species (the rest just vanishes).
    void scale_herds_for_test(const World& world, SettlementId settlement, Fixed factor);
    // E1 of the economy (economia.md §15.2; ADR 0076), derived and read-only:
    // the hectares of `crop` the house of `members` would sow today with the
    // sowing rule (the same function the sowing uses: one definition), and the
    // world day of the next winter harvest strictly after `day` (fecha_cosecha_invierno).
    Fixed planned_area(const World& world, SettlementId settlement, std::span<const PersonId> members,
                       std::size_t crop) const;
    // The same for the crops of bit mask `crops` at once (the norms read once,
    // the field shared by the crops sown together: DV8); 0 for the others.
    std::array<Fixed, food_code::kCrops> planned_areas(const World& world, SettlementId settlement,
                                                       std::span<const PersonId> members, std::uint8_t crops) const;
    std::int64_t next_harvest_day(const World& world, std::int64_t day) const;
    // The day of the year each crop is sown and reaped (the one definition: the harvest, the forecast, Unreal).
    struct CropDays {
        std::int32_t sow = 0;
        std::int32_t harvest = 0;
    };
    CropDays crop_days(std::size_t crop) const noexcept;
    // What a crop gives at its harvest (one definition with the harvest): the
    // kg reaped from `area_m2` with the weather factor `m` and the noise, the
    // grams kept as seed for `keep_ha` hectares and the kcal that go to the food.
    struct CropYield {
        Fixed kg;
        std::int64_t keep_g = 0;
        std::int64_t kcal = 0;
    };
    // `crop`: its seed dose (E2s, FoodData::seed_kg_per_ha(crop)).
    CropYield crop_yield(std::int64_t area_m2, Fixed m, Fixed noise, Fixed keep_ha, std::size_t crop) const;
    // E1c of the economy (economia.md §15.15, P1015), derived and read-only:
    // the floor of what the crops in the ground of the house of `members`
    // (`area_m2`, from houses()) give to the food before the next winter
    // harvest (beans and millets; never the winter cereal), with crop_yield,
    // the weather factor umbral_anio_malo and no noise. `crops`: bit c, the
    // crops counted.
    struct SownFloor {
        std::int64_t kcal = 0;
        std::uint8_t crops = 0;
        // E2b (P1065): the milk of the house's females and the meat of the
        // slaughter days before the next winter harvest, x prevision_ganado_bajo
        // (kcal; counted apart from `kcal`, which is the crops).
        std::int64_t milk = 0;
        std::int64_t meat = 0;
        // The milk of one day of the window (kcal, before prevision_ganado_bajo):
        // with it, milk_floor gives `milk` for any later day with the same heads.
        std::int64_t milk_day = 0;
    };
    // The milk of `milk_day` a day on the days of the milk window in
    // (doy, doy + days], x prevision_ganado_bajo: the `milk` of sown_floor
    // (one definition; DV2: the larder takes off the days gone each day).
    std::int64_t milk_floor(std::int64_t milk_day, std::int32_t doy, std::int64_t days) const noexcept;
    // E2b (P1064, P1065): the floor of the crops is the low end of their
    // forecast (harvest_forecast), and with `heads` the expected milk and meat
    // of the house are added (the rate of the selection from `herd`, the
    // castro's plan, P1065; null: the usual rate).
    SownFloor sown_floor(const World& world, SettlementId settlement, std::span<const PersonId> members,
                         const std::array<std::int64_t, food_code::kCrops>& area_m2,
                         const std::array<Fixed, food_code::kSpecies>* heads = nullptr, const HerdView* herd = nullptr,
                         std::int64_t horizon = 0, std::array<std::int64_t, food_code::kCrops>* crop_low = nullptr,
                         std::int64_t day = -1) const;  // `day` < 0: today
    // Despensa v2 (P1362): `horizon` > 0 counts only what comes in the next
    // `horizon` days (if before the big harvest): the raya C of the larder.
    // `crop_low` (DV8): the low end of each crop's forecast, -1 not worked out
    // yet; two floors of the same house and day (the full one and the raya C)
    // share it, so the forecast is worked out once.
    // E2b (§16.3, P1063): the forecast of `crop` in the ground of the house of
    // `members` (`area_m2` of it, from houses()) on the last day processed. A
    // pure function of the weather seen so far this agricultural year (an
    // event whose day has passed is known; the rest weigh with their chance
    // given what was seen: wet or normal year), without the draws to come;
    // cached per castro until something is seen (derived, never saved).
    // `with_high`: also kcal_hi (one more crop_yield; only on demand, DV8).
    HarvestForecast harvest_forecast(const World& world, SettlementId settlement, std::span<const PersonId> members,
                                     std::int64_t area_m2, std::size_t crop, bool with_high = false) const;
    // The factor of `crop` the castro can expect (low, high and centre of the
    // range, on area x yield per hectare) before any look at the field, without
    // the house's own factors.
    struct ForecastFactor {
        Fixed lo;
        Fixed hi;
        Fixed centre;
    };
    ForecastFactor forecast_factor(const World& world, SettlementId settlement, std::size_t crop) const;
    // P1194: the four parts of the noise of `crop` of `house` in the
    // agricultural year `year` (one definition for the harvest and the looks:
    // drawn in order from the stream of the noise). The harvest's noise is
    // 1 + their sum, kept in [0.5, 1.5].
    std::array<Fixed, 4> noise_parts(const World& world, PersonId house, std::int32_t year, std::size_t crop) const;
    // How many looks at the field of `crop` have been made today (0-3).
    std::size_t looks_made(const World& world, std::size_t crop) const;
    // E2c-2 (§16.4, P1066, P1138): the bond between two houses (members):
    // 1 their heads (or partners) close kin (the assembly's related_houses),
    // 2 kin up to parentesco_lazo2, consuegros (a child of one head partnered
    // with a child of the other) or a loan paid back in lazo_ayuda_anios; 0 none.
    std::uint8_t house_bond(const World& world, std::span<const PersonId> a, std::span<const PersonId> b) const;
    // QA 4 (calidad-0082 §17.2, §17.6; P1531, P1538): what house `a` could
    // lend house `b` by the order 900 as the core checks it before its draw
    // (kcal; 0: the sure «no»: not kin, nothing above its lo justo or, for
    // the seed of `crop` (< kCrops), nothing of that grain above its own seed
    // and margin, or `b` lacks none of it). One definition for the order, the
    // text's checks (P686) and the suggestion beside a stop.
    std::int64_t lend_can(const World& world, SettlementId sid, const HouseFood& a, const HouseFood& b,
                          std::size_t crop = food_code::kCrops) const;
    // The house (lowest member) that could lend most to house `b` (lend_can),
    // or kNobody; `houses` as houses(world, sid) gives them.
    PersonId lend_suggestion(const World& world, SettlementId sid, std::span<const HouseFood> houses, PersonId b,
                             std::size_t crop = food_code::kCrops) const;
    // What house `b` lacks of the seed of `crop` for its sowing (kcal of that grain; 0 if none).
    std::int64_t seed_lack(const World& world, SettlementId sid, const HouseFood& b, std::size_t crop) const {
        return std::max<std::int64_t>(0, seed_lack_spare(world, sid, b, crop).first);
    }
    // P1538: today is within pedir_simiente_dias before the sowing of `crop`
    // (the window where the kin are asked for seed, lend_week step 3).
    bool in_seed_ask_window(const World& world, std::size_t crop) const;
    // P1761: the days to the sowing of `crop` on `day_of_year` while within
    // pedir_simiente_dias of it, else -1. The one window of the seed asked
    // for: between kin (lend_week step 3), in the barter (its seed lacks and
    // «… tenemos») and what is heard of a house (LarderSystem::heard).
    std::int32_t seed_ask_until(std::size_t crop, std::int32_t day_of_year) const noexcept;
    // P1536: the order 901 for house `b` would pass its checks today (something
    // set aside by the other houses and the prestige to open it).
    bool reserve_possible(const World& world, SettlementId sid, std::span<const HouseFood> houses, PersonId b) const;
    // The same bond for the pairs of a castro's houses (ADR 0041): the heads
    // once, and the kin of each house found once, going up to its ancestors and
    // down to their descendants, instead of a kinship per pair. grade(a, b) is
    // house_bond(world, groups[a], groups[b]) (debug builds check it). Valid
    // while the world, the groups and the loans paid back do not change.
    class Bonds {
    public:
        Bonds(const FoodSystem& food, const World& world, const std::vector<std::vector<PersonId>>& groups);
        std::uint8_t grade(std::size_t a, std::size_t b);

    private:
        void build_row(std::size_t a);
        void kin_within(PersonId x, int generations);
        void mark(PersonId person, std::vector<std::uint8_t>& row, std::uint8_t grade) const;

        const FoodSystem& food_;
        const World& world_;
        const std::vector<std::vector<PersonId>>& groups_;
        std::vector<std::array<PersonId, 2>> pairs_;              // head and partner (kNobody: no head)
        std::vector<std::pair<PersonId, std::uint32_t>> pair_at_;  // (head or partner, house), sorted
        std::vector<std::uint32_t> group_at_;                     // member -> house + 1
        std::vector<std::vector<std::uint8_t>> rows_;
        std::vector<std::uint8_t> built_;
        std::vector<PersonId> kin_;                               // scratch
        std::vector<PersonId> level_;                             // scratch
    };
    // The debts alive (all castros), in id order; and switching the help off
    // (on by default since P1258; the criteria's «before», only P118; not state).
    std::span<const Debt> debts() const noexcept { return debts_; }
    // P1267: a debt conflict closed yesterday: the house `owes` pays `owed`
    // its overdue debts with what it has (92 late; the rest forgiven, 94 «no
    // pudo»), or they are forgiven (94 «perdonada»).
    void settle_debt_claim(World& world, PersonId owes, PersonId owed, bool forgive);
    // Tests only: a debt as the lending would write it.
    void add_debt_for_test(Debt debt) {
        debt.id = next_debt_++;
        debts_.push_back(std::move(debt));
    }
    void set_lending(bool on) noexcept { lending_ = on; }
    // Derived counters for the criteria (P1232, P1236; never saved): requests
    // where some kin had something above its line, those that got something,
    // the said-no, and the houses whose kin had nothing («nadie de los suyos tenía»).
    struct LendingStats {
        std::int64_t requests = 0;
        std::int64_t served = 0;
        std::int64_t said_no = 0;
        std::int64_t none_could = 0;
        std::int64_t seed_short = 0;     // P1067: a house short of the seed of a crop on an asking day
        std::int64_t seed_kin_grain = 0; // ... with a kin that had grain of it above its own seed (P1067 diagnosis)
        std::int64_t seed_requests = 0;  // ... that asked (some kin had grain of it to spare)
        std::int64_t seed_loans = 0;     // ... and was lent some
    };
    const LendingStats& lending_stats() const noexcept { return lending_stats_; }
    bool lending() const noexcept { return lending_; }
    // E3 (economia.md §17, ADR 0080): the barter inside the castro, once a
    // week (trueque_dia_semana), after the help between kin and before P118.
    // Off by default (FoundingOptions::trade); part of the state (a game
    // saved with it keeps it), outside the hash and the block while off.
    void set_trade(bool on) noexcept { trade_ = on; }
    bool trade() const noexcept { return trade_; }
    // E4a (economia.md §18-§19, ADR 0092; food_outside.cpp): what the castro
    // gives out, the proposal 115. Off by default (FoundingOptions::outside);
    // state (section 6 of the block, only if on), outside the hash until a
    // 115 is carried out. Needs the neighbours. On the day of the assembly
    // that passes a 115 the food says if what is spare does not reach (105);
    // aporte_salida_dias later, in the morning (after the barter, before
    // P118), each house puts by what it has above its margin (A1, the house
    // that heads more, A3) with the state of that morning (P1498): events
    // 104-106, read by the neighbours the same day. On the first day of each
    // season a neighbour gives back a gift (107), to the houses that put.
    void set_outside(bool on) noexcept { outside_ = on; }
    bool outside() const noexcept { return outside_; }
    std::uint32_t give_outs() const noexcept { return give_outs_; }  // 115 carried out (gifts and feasts that went out)
    // A house in a plan (§18.3, §19.2): in house-id order.
    struct GiveOutHouse {
        PersonId house = kNobody;  // lowest member
        PersonId head = kNobody;
        std::vector<PersonId> members;
        std::uint8_t state = 0;       // larder_code state of the thing (the food for a feast)
        std::uint8_t state_after = 0; // ... once it has put (AP2)
        bool food_scarce = false;     // its food in escasez (prestige 15)
        std::int64_t can = 0;         // what it may give: above its margin (kcal; whole heads)
        std::int64_t cap = 0;         // aporte_tope of it
        std::int64_t asked = 0;       // what the reparto asks of it
        std::int64_t puts = 0;        // what it puts (its character, the house that heads covers)
        std::int32_t arms = 0;        // working adults
        std::int32_t carries = 0;     // of them, who carry or help (brazos)
        bool leader = false;          // the house that heads (A3)
        std::uint8_t word = 0;        // outside_code::kNothing..kArms
        std::uint8_t mask = 0;        // the food classes it gives from (never the grain kept for its seed)
    };
    struct GiveOutPlan {
        std::uint32_t reason = 0;     // order_reason why it cannot be (kNone: it can)
        std::uint8_t cls = 0;
        std::uint8_t neighbour = 0;
        std::uint8_t good = 0;        // trade_good (kGrain for a feast)
        std::int64_t target = 0;      // what is needed (kcal of a food good; whole heads)
        std::int64_t can_total = 0;   // sum of the caps: what is spare, at most
        std::int64_t asked_total = 0;
        std::int64_t put_total = 0;
        std::int64_t missing = 0;     // target - put_total
        std::int32_t carriers = 0;
        std::int32_t guests = 0;      // a feast: who comes
        std::int64_t use_kcal = 0;    // what goes, as food for them (heads by their meat and milk)
        std::int64_t days_x10 = 0;    // ... in days of food of their castro x 10
        std::int64_t target_days_x10 = 0;  // what is asked, in the same days x 10 (P1791: the size said in the probe)
        bool any_scarce = false;      // some house of the castro in escasez of food
        std::vector<GiveOutHouse> houses;
        bool reaches() const noexcept { return missing <= 0; }
    };
    // The plan of a 115 as it would go out with the state of now (the
    // assembly's vote and probe, the text, the departure): one definition.
    // `day` < 0: today; the probe of the eve passes the day of the vote, so
    // the table of the eve is the one the assembly votes with (QA regalo R4).
    GiveOutPlan give_out_plan(const World& world, SettlementId settlement, std::uint8_t cls, std::int64_t neighbour,
                              std::int64_t basket, std::int64_t day = -1) const;
    // Why a 115 cannot be voted on `day` (order_reason; kNone: it can).
    std::uint32_t give_out_reason(const World& world, SettlementId settlement, std::int64_t day, std::uint8_t cls,
                                  std::int64_t neighbour, std::int64_t basket) const;
    // The plans carried out today (derived, for the criteria; never saved).
    std::span<const GiveOutPlan> gave(std::int64_t day) const noexcept {
        return day == gave_day_ ? std::span<const GiveOutPlan>(gave_) : std::span<const GiveOutPlan>();
    }
    // The day a 115 voted on `assembly_day` goes out.
    std::int64_t give_out_day(std::int64_t assembly_day) const noexcept { return assembly_day + data_.params.give_departure_days; }
    // What a neighbour's gift is worth to the houses (the neighbours of the
    // E4, and the criteria): the effect a delivery of `days_x10` days of
    // food of their castro has on `neighbour` today (§19.4, §19.5).
    outside_value::Delivery delivery_effect(const World& world, SettlementId settlement, std::uint8_t cls, std::uint8_t neighbour,
                                            std::int64_t days_x10) const;
    // A trade done (derived, for the criteria and the test view; never saved):
    // the two houses (lowest members) and heads, what each gave, the value of
    // each side to each house before the trade (use value x need, kcal), the
    // demand of each, and the bounds and midpoint of the quantity that moved.
    struct TradeDone {
        std::int64_t day = 0;
        PersonId asker = kNobody;        // lowest member of the house that asked
        PersonId giver = kNobody;
        PersonId asker_head = kNobody;
        PersonId giver_head = kNobody;
        std::uint8_t lack = 0;           // trade_lack
        std::uint8_t origin = trade_origin::kRule;
        std::uint8_t asker_gave = 0;     // trade_good
        std::int64_t asker_gave_qty = 0; // kcal or whole heads
        std::uint8_t giver_gave = 0;
        std::int64_t giver_gave_qty = 0;
        std::int64_t asker_got_value = 0;   // to the asker, what it got
        std::int64_t asker_lost_value = 0;  // ... and what it gave
        std::int64_t giver_got_value = 0;
        std::int64_t giver_lost_value = 0;
        std::int64_t asker_gave_use = 0;    // use value (kcal, no need) of what the asker gave
        std::int64_t giver_gave_use = 0;
        std::int64_t asker_herd_use = 0;    // use value of all the heads of each house before
        std::int64_t giver_herd_use = 0;
        std::uint8_t bond = 0;              // house_bond of the two (0 or 2)
        Fixed asker_demand;
        Fixed giver_demand;
        std::int64_t lo = 0;   // the quantity that moved (kcal): Xmín, Xmáx and the midpoint
        std::int64_t hi = 0;
        std::int64_t mid = 0;
        bool asker_hungry = false;
        // The asker had no head of that species left after it (E-M25).
        bool asker_no_heads = false;
        // P1335: a house out of the red left under its floor by the trade (0 by construction).
        bool ruin = false;
        // DV4 (P1400): where each house stood, just before the trade, in what
        // it gave (kcal of food with its acorns, or raw heads of that species),
        // against the trade's own breaks (lo justo, el margen, «le sobra»; for
        // heads, ganado_rojo, ganado_ambar and «sobra» of the level), and the
        // floor of the asker's heads (§17.2: trueque_suelo_ganado with a lack of
        // food, 0 with hunger).
        std::int64_t asker_pos = 0;
        std::int64_t giver_pos = 0;
        std::array<std::int64_t, 3> asker_breaks{};
        std::array<std::int64_t, 3> giver_breaks{};
        std::int64_t asker_floor = 0;
        bool asker_food_red = false;  // the asker's food below lo justo (P1333: the seed paid with heads too)
    };
    // P1832 (dominar-el-castro.md §2.1): what passes from one house to another
    // on `day`, for the scene (who carries what to which house in the evening).
    // Read from the events of that day (90 loans, the seed among them; 92 paid
    // back; 100 trades, one handover each way) and the conflicts' transfers
    // decided that day (a compensation inside, moved by the food at the next dawn).
    // Derived and read-only: no state, no hash. A loan of the castro's reserve
    // (no single house gives) and a payment to it are left out.
    struct Handover {
        PersonId from = kNobody;  // a member of the house that gives (as the event names it)
        PersonId to = kNobody;    // a member of the house that receives
        std::uint8_t kind = 0;    // handover_kind
        std::uint8_t good = 0;    // trade_good: a food class (0-5; kGrain: mixed) or a species (kCattle...)
        std::int64_t amount = 0;  // kg of food, or whole heads
    };
    struct HandoverKind {
        static constexpr std::uint8_t kLoan = 1;
        static constexpr std::uint8_t kRepaid = 2;
        static constexpr std::uint8_t kCompensation = 3;
        static constexpr std::uint8_t kTrade = 4;
        static constexpr std::uint8_t kSeed = 5;
    };
    std::vector<Handover> handovers(const World& world, std::int64_t day) const;
    std::span<const TradeDone> trades(std::int64_t day) const noexcept {
        return day == trades_day_ ? std::span<const TradeDone>(trades_) : std::span<const TradeDone>();
    }
    // Derived counters for the criteria (never saved): asks by lack, trades by
    // lack, refusals by reason, and houses with a lack and nothing to give.
    struct TradeStats {
        std::array<std::int64_t, 5> asks{};
        std::array<std::int64_t, 5> done{};
        // P1331 with P1338: asks where the asker had something to give and some
        // house it may trade with had, above its floor, at least a week of the
        // lack (the food for min(lack, 7 days of its need); the seed, all the
        // missing seed; heads, all the heads asked) («hay de dónde»).
        std::array<std::int64_t, 5> sourced{};
        // ... of them, ended in a trade that week, or the following one (the
        // same house, a trade for food after a lack of food, or for seed).
        std::array<std::int64_t, 5> sourced_done{};
        std::array<std::int64_t, 5> sourced_next{};
        // ... of them without a trade that week, by lack and the reason of the first house asked.
        std::array<std::array<std::int64_t, 10>, 5> sourced_refused{};
        // P1357: «no le interesa» of those, split: the cap that cuts is what the
        // giver has to spare (a head does not split: «no le alcanza para una
        // cabeza»), or the demand of the giver («no le compensa»).
        std::array<std::int64_t, 5> sourced_short{};
        std::array<std::int64_t, 5> sourced_no_gain{};
        // P1338: «casi de dónde»: some house had between 1 kcal and that week.
        std::array<std::int64_t, 5> near_sourced{};
        std::array<std::int64_t, 10> refused{};
        std::int64_t nothing_to_give = 0;
        std::int64_t seed_short = 0;      // house-weeks with the seed of a crop in red (E-M19b diagnosis)
        std::int64_t seed_short_red = 0;  // ... with the food in red too (it asks for food first)
    };
    const TradeStats& trade_stats() const noexcept { return trade_stats_; }
    // E3b (§17.6): each house of `settlement` as the food grouped them today
    // (empty if it did not process it today, or the barter is off), with one
    // unit of each food class of `unit_kcal` kcal. On demand: the larder, once
    // a trade day (E-M9).
    // `houses` (DV8): today's houses as houses_processed gives them, if the
    // caller has them already (the larder); they are not summed again.
    std::vector<TradeAppraisal> trade_appraisals(const World& world, SettlementId settlement,
                                                 const std::array<std::int64_t, food_code::kClasses>& unit_kcal,
                                                 std::span<const HouseFood> houses = {}) const;
    // The use value (§17.2, P1122) of one head of `species`: its meat and
    // anios_leche_valor years of its milk (kcal).
    std::int64_t head_kcal(std::size_t species) const noexcept;
    // The larder's data (lo justo and el margen of E1 for the help: the
    // donor knows its own exactly; may be null: 14 days and 25 %).
    void set_larder_data(const LarderData* larder) noexcept { larder_ = larder; }
    // The people from outside (ADR 0091, may be null): what someone who comes
    // asking to stay brings (ArrivalsSystem::brought_days), at their move.
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    const LarderData* larder_data() const noexcept { return larder_; }
    // E2d (901): the prestige it costs to open the reserve (can_spend).
    void set_prestige(const PrestigeSystem* prestige) noexcept { prestige_ = prestige; }
    // E2d, Una vida (§16.6): who the player is (read only; null or El común: nothing changes).
    void set_life(const LifeSystem* life) noexcept { life_ = life; }
    // E2d, Una vida (§16.6, P1279): the first request of the day that reached the house of the led
    // person (derived of the day, never saved; the life reads it the same day, after the food).
    struct LifeAsk {
        PersonId asker = kNobody;     // the head of the house that asks (who comes)
        PersonId asked = kNobody;     // the house asked (lowest member), the led person's
        std::int64_t want = 0;        // kcal asked
        std::uint8_t crop = 0xFF;     // the crop of a request for seed; 0xFF: food
        bool decides = false;         // she heads her house or is the head's partner
        std::uint8_t answer = 1;      // 905's p1 used (0 no, 1 half, 2 yes; advice: 0 no, 1 nothing, 2 give)
        std::int64_t given = 0;       // kcal lent
    };
    const LifeAsk* life_ask(std::int64_t today) const noexcept {
        return life_ask_day_ == today && life_ask_.asker != kNobody ? &life_ask_ : nullptr;
    }
    // Whether `led` heads her house `members` or is the partner of who does (Una vida decides).
    bool heads_house(const World& world, PersonId led, std::span<const PersonId> members) const;
    // E3c (§17.7, P1133): the trade of the week that reached the house of the led person as the
    // house that gives (derived of the day, never saved; the life reads it the same day, after
    // the food). Quantities: kcal of food, whole heads.
    struct LifeOffer {
        PersonId asker = kNobody;                // the head of the house that offers (who comes)
        PersonId asked = kNobody;                // her house (lowest member)
        std::uint8_t lack = 0;                   // trade_lack of the house that offers
        std::uint8_t gives = trade_good::kNone;  // what that house gives
        std::int64_t gives_qty = 0;
        std::uint8_t wants = trade_good::kNone;  // what it asks of hers (trade_good::kGrain: grain and beans)
        std::int64_t wants_qty = 0;
        bool decides = false;                    // she heads her house or is the head's partner
        std::uint8_t answer = 2;                 // 914's p0 used (0 no, 1 yes; 2 none)
        bool done = false;                       // the trade was done
    };
    const LifeOffer* life_offer(std::int64_t today) const noexcept {
        return life_offer_day_ == today && life_offer_.asker != kNobody ? &life_offer_ : nullptr;
    }
    // E3c: the table of Una vida with the house `theirs` this week (read from the events 102 of the
    // week: no state): its patience in rounds (paciencia_base and its pieces), the rounds used
    // (an offence counts twice) and whether it said «Lo dejamos aquí».
    struct TablePatience {
        std::int32_t full = 0;
        std::int32_t used = 0;
        bool closed = false;
        std::int32_t left() const noexcept { return closed ? 0 : std::max(0, full - used); }
    };
    TablePatience table_patience(const World& world, PersonId led, std::span<const PersonId> theirs) const;
    // E3c: what `qty` of `good` (kg of grain, beans or meat; whole heads) is worth to the house of
    // `member` now, getting it and giving it (aprecio, kcal of use value x need; §17.2), and its
    // need of a day. One definition for the table, its view and the criteria.
    struct TableWorth {
        std::int64_t get = 0;
        std::int64_t give = 0;
        std::int64_t need_day = 0;
        bool spare = false;  // it may give that much above its floor (§17.2)
        std::int64_t holds = 0;  // what it has of `good` (kg of that class; whole heads)
        bool has_it = false;     // offered `good`, it answers «… tenemos» (the 912 and 915; P1761)
    };
    TableWorth table_worth(const World& world, PersonId member, std::uint8_t good, std::int64_t qty) const;
    // E3c: kcal of a kg of a food good (the larder's kcal_kg_* and the meat; the food's kcal_por_kg without the larder).
    std::int64_t good_kcal_per_kg(std::uint8_t good) const noexcept;
    // E3c (§17.6): the sure «no» of a 910 (one definition for the text and on_order):
    // trade_reason::kKin, kDispute, kOverdue, kNoSpare (A has nothing of `gives` above its floor,
    // or B has not `qty` of `gets` to spare), kTradedWeek (a 910 for this pair this week) or
    // 0xFF (it may go).
    std::uint8_t errand_trade_block(const World& world, PersonId a, PersonId b, std::uint8_t gives, std::uint8_t gets,
                                    std::int64_t qty) const;
    // E3c: today's counter-offer of the house of `member` to the led person's (derived of the day,
    // never saved: 913 takes it the same day), or null.
    const offer_value::Offer* table_counter(const World& world, PersonId member) const;
    // P1680 (TM1, TM2): every counter-offer of the table today (912, 915), with what it is worth to
    // her house by its own reckoning (demand 1,00): what it gets and what it gives, in kcal of use
    // value. Derived of the day, never saved (only the criteria read it).
    struct TableLog {
        PersonId other = kNobody;  // the head of the other house
        offer_value::Offer offer;
        std::int64_t her_get = 0;
        std::int64_t her_give = 0;
    };
    std::span<const TableLog> table_log(std::int64_t today) const noexcept {
        return table_log_day_ == today ? std::span<const TableLog>(table_log_) : std::span<const TableLog>();
    }
    // E2a (§16.2, P1197): the weights (millionths) of the classes in the food
    // of the founding, of a newcomer and of a game saved before E2: the
    // starting area of each crop x its yield (the beans with their whole part).
    food_classes::Classes founding_mix() const;
    // Kcal of one consumption unit a day in `settlement` (0 if off).
    std::int64_t unit_kcal(SettlementId settlement) const noexcept;
    const YearWeather& weather() const noexcept { return weather_; }
    // P1856: this agricultural year is a «terrible» one (cold and rainy, 0016 §2): a pure function
    // of the seed and the year, without state (its draw, the bad year and its two events).
    bool terrible_year(const World& world) const;
    // P1860: what took most of a year with these weather events (bit e = event e): the crop that
    // lost most of the default mix (its share of the joint harvest), what is left of it and the
    // event that took most of it. A pure function of the data, for the text.
    struct YearLoss {
        std::size_t crop = food_code::kCrops;  // kCrops: nothing lost
        Fixed left = Fixed::one();             // what is left of that crop (0.5: «a la mitad»)
        std::size_t event = food_code::kEvents;
    };
    YearLoss year_loss(std::uint32_t events) const;
    const FoodData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

    // A person's share of their house (see the header comment).
    struct Share {
        std::int64_t food = 0;
        // The food by class (E2a, §16.2): always sums to `food` exactly.
        std::array<std::int64_t, food_code::kClasses> classes{};
        std::int64_t acorns = 0;
        std::int64_t reserve = 0;
        std::array<std::int64_t, food_code::kCrops> seed_g{};
        std::array<std::int64_t, food_code::kCrops> area_m2{};
        std::array<std::int64_t, food_code::kSpecies> heads{};  // Fixed raw
        std::int32_t hunger = 0;
        std::int32_t ration_pct = 100;
        std::int64_t last_shortage = INT64_MIN / 2;
        // Last day the house ate less than its need (P694: who went short
        // slaughters as always).
        std::int64_t last_short_meal = INT64_MIN / 2;
        // The house of the last day processed (its lowest member): a dowry is
        // a share of the house the person leaves (P693).
        PersonId house = kNobody;
        friend bool operator==(const Share&, const Share&) = default;
    };

    struct ForcedNorm {
        std::int64_t day = 0;
        SettlementId settlement = kNoSettlement;
        std::uint32_t kind = 0;
        std::array<std::int64_t, 3> params{};
        friend bool operator==(const ForcedNorm&, const ForcedNorm&) = default;
    };

    struct CastroFood {
        SettlementId id = kNoSettlement;
        std::int64_t unit_kcal = 0;
        FoodLedger ledger;
        HerdLedger herd;
        // Heads per consumption unit the day the food was switched on (Fixed
        // raw; P694). Zero: unknown.
        std::array<std::int64_t, food_code::kSpecies> level{};
        friend bool operator==(const CastroFood&, const CastroFood&) = default;
    };

private:
    // ADR 0091: the arrivals read lo justo and el margen of a house (just_kcal, margin_line).
    friend class ArrivalsSystem;
    struct Norm {
        bool found = false;  // false: no params (an option without an order)
        std::int64_t day = 0;
        std::array<std::int64_t, 3> params{};
    };
    Norm norm(std::uint32_t kind, SettlementId settlement, std::int64_t day) const;
    // Hectares of `crop` a house sows with the norms given (process and planned_area).
    Fixed sowing_area(const World& world, SettlementId sid, std::span<const PersonId> members, std::size_t crop,
                      const Norm& n101, const Norm& n106, const Norm& n107) const;
    // The same for the crops of bit mask `crops` (one definition: sowing_area is one bit of it).
    std::array<Fixed, food_code::kCrops> sowing_areas(const World& world, SettlementId sid, std::span<const PersonId> members,
                                                      std::uint8_t crops, const Norm& n101, const Norm& n106,
                                                      const Norm& n107) const;
    void draw_year(World& world, std::int32_t year);
    bool terrible_draw(const World& world, std::int32_t year) const;
    void process(World& world, CastroFood& castro, std::vector<PersonId>& hungry_deaths);
    // Hands the shares of today's dead and departed to an heir; returns the
    // number of today's events read. Deaths and moves are settled on the day
    // they are recorded by a system (front-ends only send orders, ADR 0022).
    // `day` and `conflict_only` (ADR 0063 §12.1.7): the next morning, the
    // houses that left by a conflict the day before, after the food had run.
    std::size_t settle_departures(World& world, std::size_t skip, std::int64_t day = -1, bool conflict_only = false);
    std::int64_t need_of(const World& world, PersonId id, std::int64_t day, std::int64_t unit) const;
    std::int64_t units_x100(const World& world, PersonId id, std::int64_t day) const;
    Share& share(PersonId id);
    // E2c-2: the weekly review of the help between houses of a castro
    // (food_lending.cpp): debts paid back, due and forgiven; then who asks
    // and who gives. Moves food between shares (the ledger does not change).
    // E2d (food_orders.cpp): the orders 900 and 902; lo justo of a house as
    // E1 counts it (one definition for the lending and the orders); grain and
    // beans of the shares of `from`, in order, to the share of `to`; the
    // trust of a house's head in you (the zones' yes_chance).
    OrderResult economy_order(World& world, const Order& order);
    OrderResult open_reserve(World& world, const Order& order);
    std::int64_t just_kcal(const World& world, SettlementId sid, const HouseFood& house, std::int64_t today) const;
    // El margen of a house over its lo justo: the larder's margen_comida, or
    // the weeks of the norm 106 in force if more (one definition for the
    // loans and CastroCover).
    std::int64_t margin_line(std::int64_t just, std::int64_t need_day, std::int64_t reserve_weeks) const;
    std::pair<std::int64_t, std::uint8_t> give_store(std::span<const PersonId> from, PersonId to, std::int64_t amount,
                                                     std::uint8_t mask);
    Fixed errand_trust(const World& world, std::span<const PersonId> members, std::int64_t today) const;
    // Prestige cause 12 for food that reaches a house in need on your word
    // (900, 901): +2 / +1, capped a season (recorded, applied by the prestige).
    void share_prestige(World& world, SettlementId sid, const HouseFood& to, std::int64_t given);
    // P1658 (ADR 0091): the day a couple or a house is given a place, what is
    // theirs and what the house that took them in gives them.
    void give_place(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups);
    // E4a (food_outside.cpp): the 115 of the day (the «no llega» of the
    // assembly day, the departure) and the gifts given back (first day of a season).
    void give_out_run(World& world, CastroFood& castro);
    void give_back(World& world, CastroFood& castro);
    void lend_week(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                   const std::vector<PersonId>& ids);
    // E3 (food_trade.cpp): each house as the barter sees it this week (one
    // definition for the barter and trade_appraisals), and the weekly barter.
    void trade_houses(const World& world, const CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                      std::span<const PersonId> ids, detail::TradeWeek& out, bool appraise_only = false,
                      std::span<const HouseFood> given = {}, std::int64_t day = -1) const;
    // E3 (food_trade.cpp): the weekly barter of a castro.
    void trade_week(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                    const std::vector<PersonId>& ids);
    // E3 (food_trade.cpp): two houses of the week (one definition for the barter and the table).
    detail::TradePair trade_pair(const World& world, SettlementId sid, const detail::TradeWeek& tw, Bonds& bonds, std::size_t a,
                                 std::size_t b) const;
    // Hectares whose seed the harvest keeps for the next sowing (the default
    // mix of the sowing proposals; one definition for the forecast and the floor).
    Fixed keep_hectares(Fixed persons, std::size_t crop) const;
    // Splits `whole` among the members by the food each already holds (E2a):
    // the classes of each share sum to its food.
    void put_classes(std::span<const PersonId> members, const food_classes::Classes& whole);

    FoodData data_;
    const AgendaSystem* agenda_ = nullptr;
    DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const PrestigeSystem* prestige_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    const NeighbourSystem* neighbours_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    std::vector<Harvested> harvested_today_;  // derived: today's harvests (P923)
    std::int64_t milk_spare_today_ = 0;       // derived: P1086
    food_classes::Classes eaten_today_{};     // derived: P1197 (criteria)
    // E2b: the forecast factors of a castro for a state of what was seen
    // (derived, not saved: a pure function of the key).
    struct ForecastCache {
        SettlementId settlement = kNoSettlement;
        std::int32_t year = 0;
        std::uint32_t seen = 0;    // bit e: the day of event e has passed
        std::uint32_t happened = 0;  // the events seen that happened
        std::uint8_t storm = 0;    // 0 unknown, 1 storm in the castro, 2 none
        std::array<ForecastFactor, food_code::kCrops> crops{};
        // The weather factor still possible of each crop and its weight
        // (distinct values, ascending; weights summing to about 1), without the noise.
        std::array<std::vector<std::pair<Fixed, Fixed>>, food_code::kCrops> events{};
    };
    mutable std::vector<ForecastCache> forecast_cache_;
    std::vector<Debt> debts_;          // E2c-2: in id order (state, section 4 of the block)
    std::vector<RepaidBond> repaid_;   // E2c-2: loans paid back (state, section 4)
    // P1251: the houses (lowest member) told «nadie le dio» in their current
    // streak of red (state, section 4; rearmed when the house leaves the red).
    std::vector<PersonId> told_;
    // P1254: after a loan or a «no», the house (lowest member) that asked
    // does not ask that same house again for espera_pedir_dias (state, section 4).
    struct AskWait {
        PersonId asker = kNobody;
        PersonId asked = kNobody;
        std::int64_t day = 0;
    };
    std::vector<AskWait> waits_;
    // E2d: the debts born of your errand 900 (their ids; state, at the end of
    // section 4): when one falls due, the house that lent loses trust in you.
    std::vector<std::uint32_t> ordered_;
    std::uint32_t next_debt_ = 1;
    LendingStats lending_stats_{};
    bool lending_ = true;              // not state: the criteria's switch (on since P1258, ADR 0079)
    bool trade_ = false;               // E3: state (section 5 of the block, only if on)
    bool outside_ = false;             // E4a: state (section 6 of the block, only if on)
    std::uint32_t give_outs_ = 0;      // E4a: 115 carried out (state; the hash marks the E4 from the first)
    std::vector<GiveOutPlan> gave_;    // derived: the plans carried out on gave_day_
    std::int64_t gave_day_ = -1;
    std::vector<TradeDone> trades_;    // derived: the trades of trades_day_
    std::int64_t trades_day_ = -1;
    TradeStats trade_stats_{};
    // Derived (criteria only, never saved): the sourced asks of the last trade
    // week without a trade (house, kind of lack: 0 food, 1 seed, 2 herd; week).
    struct TradePending {
        PersonId house = kNobody;
        std::uint8_t kind = 0;
        std::int64_t week = 0;
    };
    std::vector<TradePending> trade_pending_;
    // Derived (never saved): lo justo of each house of the trade day (first
    // member, kcal), read by the barter and again by the larder that day (E-M9).
    mutable std::vector<std::pair<PersonId, std::int64_t>> trade_just_;
    mutable std::int64_t trade_just_day_ = -1;
    const LarderData* larder_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    mutable std::vector<std::pair<Fixed, Fixed>> forecast_points_;  // scratch of forecast_range
    // Derived (ADR 0029; never saved, not in the fingerprint): the children of
    // each person, appended as people are added (ids are dense and parents come
    // first). house_bond reads it for the consuegros instead of walking every
    // living person for each pair of houses. Reset on load.
    mutable std::vector<std::vector<PersonId>> children_;
    mutable std::size_t children_seen_ = 0;
    void refresh_children(const World& world) const;
    const ForecastCache& forecast_state(const World& world, SettlementId settlement) const;
    // The percentiles of weather x (1 + known + sd x z), z the normal in 21 parts.
    ForecastFactor forecast_range(const std::vector<std::pair<Fixed, Fixed>>& events, Fixed known, Fixed sd) const;
    struct Processed {
        SettlementId settlement = kNoSettlement;
        std::int64_t day = -1;
        std::vector<std::vector<PersonId>> groups;
        std::vector<std::int64_t> need;        // kcal at full ration, as group() counts it
        std::vector<std::int64_t> units_x100;
    };
    std::vector<Processed> processed_;     // derived: today's groups of each castro (ADR 0076)
    std::vector<PersonId> acorns_filled_;  // derived: houses whose acorn store filled today (P592)
    std::vector<Inherited> inherited_;     // derived: today's herds of the dead (ADR 0063 §12.2)
    std::int64_t inherited_day_ = -1;
    std::vector<std::uint8_t> ate_;        // derived (not saved): index = PersonId - 1
    std::vector<CastroFood> settlements_;  // sorted by id
    std::vector<Share> shares_;            // index = PersonId - 1
    std::vector<ForcedNorm> forced_;       // in order of arrival
    // Order 601 of the led person (contract §12, B1): what she eats of a meal
    // today. Taken in on_order and used the same day; never saved.
    struct PersonMeal {
        PersonId id = kNobody;
        std::uint8_t meal = 0;  // 0 lunch, 1 dinner
        std::uint8_t pct = 100;
    };
    std::int64_t meals_day_ = -1;
    std::vector<PersonMeal> meals_;
    // Order 905 of the led person (Una vida, E2d): her answer to a house that asks hers today, by
    // the asker (a person of that house). Taken in on_order and used the same day; never saved.
    struct LendAnswer {
        PersonId asker = kNobody;
        std::uint8_t answer = 1;
    };
    std::int64_t lend_answers_day_ = -1;
    std::vector<LendAnswer> lend_answers_;
    LifeAsk life_ask_{};               // derived: today's request to her house (life_ask)
    std::int64_t life_ask_day_ = -1;
    const LifeSystem* life_ = nullptr;
    // Una vida (§16.6): 903, 904 and 906 (food_orders.cpp).
    OrderResult life_order(World& world, const Order& order);
    // E3c (food_trade.cpp): 910 (El común) and 912-915 (Una vida).
    OrderResult trade_order(World& world, const Order& order);
    // The castro as the trade sees it now (the time of an order): its houses (houses()) and their week.
    bool table_week(const World& world, SettlementId sid, std::vector<HouseFood>& hs, std::vector<std::vector<PersonId>>& groups,
                    detail::TradeWeek& tw) const;
    // Heads of `species` from the shares of `from`, in order, to the share of `to` (whole heads).
    std::int64_t give_heads(std::span<const PersonId> from, PersonId to, std::size_t species, std::int64_t whole);
    // The answer of 914 for the house `members` today (0 no, 1 yes; 2 none).
    std::uint8_t trade_answer(const World& world, std::span<const PersonId> members) const;
    struct TradeAnswer {
        PersonId from = kNobody;  // a person of the house that offers
        std::uint8_t answer = 2;
    };
    std::int64_t trade_answers_day_ = -1;
    std::vector<TradeAnswer> trade_answers_;  // 914 of today (never saved)
    LifeOffer life_offer_{};                  // derived: today's offer to her house (life_offer)
    std::int64_t life_offer_day_ = -1;
    // Today's counter-offer of a house to hers (913 takes it; never saved).
    struct TableCounter {
        std::vector<PersonId> theirs;
        offer_value::Offer offer;
    };
    std::int64_t counter_day_ = -1;
    std::vector<TableCounter> counters_;
    std::int64_t table_log_day_ = -1;  // derived: today's counter-offers (table_log)
    std::vector<TableLog> table_log_;
    // The led person of Una vida in `members`, or kNobody (El común, or not in that house).
    PersonId led_in(const World& world, std::span<const PersonId> members) const;
    // The answer of 905 for the house `asker_members` today (1, half, without one).
    std::uint8_t lend_answer(const World& world, std::span<const PersonId> asker_members) const;
    // A house's lack of the seed of `crop` for its sowing (kcal of its grain; negative: to spare) and
    // what it has of that grain above its own seed and margen_simiente (P1067; the lending and 903).
    std::pair<std::int64_t, std::int64_t> seed_lack_spare(const World& world, SettlementId sid, const HouseFood& h,
                                                          std::size_t crop) const;
    YearWeather weather_;
    bool has_weather_ = false;
    std::uint8_t forced_year_ = food_code::kAnyYear;
    std::uint32_t forced_events_ = 0;
};

template <typename Fn>
void food_classes::split(const Classes& whole, std::span<const std::int64_t> parts, Fn&& assign) {
    Classes left = whole;
    std::int64_t remaining = total(whole);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        Classes part{};
        if (i + 1 == parts.size()) {
            part = left;
        } else if (remaining > 0 && parts[i] > 0) {
            std::int64_t given = 0;
            for (std::size_t c = 0; c < food_code::kClasses; ++c) {
                part[c] = mul_div(left[c], parts[i], remaining);
                given += part[c];
            }
            for (std::size_t c = 0; c < food_code::kClasses && given < parts[i]; ++c) {
                const std::int64_t more = std::min(parts[i] - given, left[c] - part[c]);
                part[c] += more;
                given += more;
            }
        }
        for (std::size_t c = 0; c < food_code::kClasses; ++c) left[c] -= part[c];
        remaining -= total(part);
        assign(i, part);
    }
}

}  // namespace galsim
