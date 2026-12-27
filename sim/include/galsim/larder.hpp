#pragma once

// The larder in sight, E1 of the economy (design docs/diseno/economia.md §15,
// P900-P915; ADR 0076): for each house of the player's castro and each thing
// the core already counts (food with the acorns, the reserve, the seed of
// each crop, the heads of each species) and for the castro's commons (the
// woodpile, the pile of stone and clay), what is "just enough" (lo justo),
// the safety margin (el margen) and the traffic light (red, amber, green)
// with hysteresis; the 7-day arrow, "for how many days" and the day the
// castro's food runs out against the harvest; the warnings when a house goes
// red; and the rounding of what the player knows of each house by its trust
// in them (decided, 37a), with the draw of the range (stream LRDR).
//
// Read-only: the larder sends no orders, records no events and draws from
// nobody's stream. It has no state of the game (has_state() == false): what it
// keeps (the last historia_dias days of each house, the castro's ledger of the
// last days, yesterday's colours and the warnings) is derived memory, out of
// the hash and of the save; it starts empty after loading (the arrow says
// nothing until it has flecha_minimo_dias days). It is registered the last,
// after the mountain, and only switched on for the player's castro when the
// food is on there (FoundingOptions::larder; the text game and galsim
// --agenda), so that the batch tools do not pay for it.
//
// Units: the core counts kcal; the larder turns them into "kilos of grain or
// its equivalent" (kcal_por_kg of comida.json) until E2 splits the food by
// kind. Logic in integers and Fixed only.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/trade.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConstructionSystem;
class ZonesSystem;

namespace larder_code {
// Colours (a light per thing).
inline constexpr std::uint8_t kRed = 0;
inline constexpr std::uint8_t kAmber = 1;
inline constexpr std::uint8_t kGreen = 2;
inline constexpr std::uint8_t kNoColour = 3;  // no light: nobody asks for it, out of its window...
// Things of a house: index in LarderHouse::colour.
inline constexpr std::size_t kFood = 0;
inline constexpr std::size_t kSeedFirst = 1;                                // + crop (food_code::kSpelt...)
inline constexpr std::size_t kHerdFirst = kSeedFirst + food_code::kCrops;   // + species (food_code::kCattle...)
inline constexpr std::size_t kThings = kHerdFirst + food_code::kSpecies;
// Difficulty steps of the rounding (§3.3, P908): index of LarderData::steps.
inline constexpr std::size_t kEasier = 0;     // mas_llevadero
inline constexpr std::size_t kRealistic = 1;  // realista (the one of E1)
inline constexpr std::size_t kNoHelp = 2;     // sin_ayudas
inline constexpr std::size_t kSteps = 3;
// How a quantity is seen (§15.4).
inline constexpr std::uint8_t kExact = 0;
inline constexpr std::uint8_t kTwoDigits = 1;
inline constexpr std::uint8_t kOneDigit = 2;
inline constexpr std::uint8_t kRange = 3;
inline constexpr std::uint8_t kAlmostNothing = 4;
// Warnings (P913).
inline constexpr std::uint8_t kWarnFood = 1;    // a house goes red in food
inline constexpr std::uint8_t kWarnSeed = 2;    // a house goes red in the seed of a crop
inline constexpr std::uint8_t kWarnCastro = 3;  // the castro's food no longer lasts until the harvest
inline constexpr std::uint8_t kWarnBoth = 4;    // a house goes red in food and seed the same day (P1018)
inline constexpr std::uint8_t kWarnScarce = 5;  // despensa v2 (§2.6): a house enters «escasez» of food
// Despensa v2 (P1361): the five states of a thing, from its four rayas
// C (short term), J (lo justo), M (el margen) and S (sobra).
inline constexpr std::uint8_t kNoState = 0;  // no lo justo: nobody asks for it, out of its window...
inline constexpr std::uint8_t kScarce = 1;   // escasez: below C
inline constexpr std::uint8_t kTight = 2;    // justo por ahora: C-J
inline constexpr std::uint8_t kEnough = 3;   // suficiente: J-M
inline constexpr std::uint8_t kBadYear = 4;  // para un año malo: M-S
inline constexpr std::uint8_t kSpare = 5;    // sobra: S and above
inline constexpr std::size_t kStates = 6;    // with kNoState
// The categories (despensa.json, «categoria»: fixed codes, only appended; P1373).
inline constexpr std::uint8_t kCatFood = 0;
inline constexpr std::uint8_t kCatSeed = 1;
inline constexpr std::uint8_t kCatHerd = 2;
inline constexpr std::uint8_t kCatWood = 3;
inline constexpr std::uint8_t kCatWorks = 4;
}  // namespace larder_code

// Named parameters (kLarderParameters in larder.cpp, LARDER_PARAMETERS in
// tools/validar_datos.py).
struct LarderParams {
    std::int32_t min_food_days = 14;   // dias_minimos_comida
    Fixed outside_share;               // parte_de_fuera
    Fixed food_margin;                 // margen_comida
    Fixed seed_margin;                 // margen_simiente
    Fixed herd_red;                    // ganado_rojo
    Fixed herd_amber;                  // ganado_ambar
    std::int32_t wood_margin_winter = 14;  // lena_margen_invierno
    std::int32_t wood_margin_rest = 10;    // lena_margen_resto
    Fixed hysteresis;                  // histeresis
    Fixed range_shift;                 // horquilla_desvio
    std::int32_t almost_nothing_kg = 10;       // casi_nada_kg
    std::int32_t almost_nothing_seed_kg = 1;   // casi_nada_simiente_kg
    std::int32_t arrow_days = 7;       // flecha_dias
    std::int32_t arrow_min_days = 3;   // flecha_minimo_dias
    std::int32_t history_days = 56;    // historia_dias
    std::int32_t warn_days = 30;       // aviso_dias
    // E2a (economia.md §16.2): kilos of each class and of the acorns, only to show them.
    std::int32_t kcal_kg_spelt = 3380;    // kcal_por_kg_escanda
    std::int32_t kcal_kg_barley = 3540;   // kcal_por_kg_cebada
    std::int32_t kcal_kg_millet = 3780;   // kcal_por_kg_mijo
    std::int32_t kcal_kg_foxtail = 3310;  // kcal_por_kg_panizo
    std::int32_t kcal_kg_bean = 3410;     // kcal_por_kg_habas
    std::int32_t kcal_kg_acorn = 3300;    // kcal_por_kg_bellota
    // E3b (economia.md §17.6, P1129): what is usually given.
    std::int32_t quote_weeks = 8;         // equivalencia_semanas: the trades read for «o 3 cabras»
    Fixed quote_arrow;                    // equivalencia_flecha: the arrow moves above this share
    std::int32_t quote_kg = 10;           // equivalencia_kg: the unit of a food good in the table
    Fixed table_range;                    // mesa_horquilla (E3c): the range of what a thing is worth to the other house
    // Despensa v2 (P1362-P1365, P1368, §2.6).
    std::int32_t short_days = 30;         // corto_plazo_dias: the horizon of the raya C of the food
    Fixed herd_scarce;                    // ganado_escasez: the raya C of the herd (x the castro's level)
    std::int32_t wood_scarce_days = 3;    // lena_escasez_dias: the raya C of the woodpile
    std::int32_t full_ration_days = 7;    // racion_entera_dias: days at full ration to leave «escasez» by ration
    std::int32_t scarce_warn_days = 14;   // aviso_escasez_dias: no warning of «escasez» after a food warning
    std::int32_t seed_up_days = 14;       // simiente_subir_dias: days in a row above before the seed's state rises (P1402)
    std::int32_t food_hold_days = 5;      // comida_permanencia_dias: days a food state lasts before going back (P1404)
    std::int32_t hysteresis_max_days = 30;  // histeresis_max_dias: days the food may sit above its state (P1458)
    // Despensa v2, D3 (§4.6, P1379): the month that comes.
    Fixed forecast_slack;                 // prevision_holgura: the band opens by this share of the need a day
    // Despensa v2, D2 (§4.7, P1380): the history.
    std::int32_t daily_days = 35;         // historia_diaria_dias
    std::int32_t weekly_weeks = 104;      // historia_semanas
};

// A category of the larder (P1373): a fixed code, its id and label, and whether
// the core keeps it yet (a category that does not exist is not shown, 0084 §2).
struct LarderCategory {
    std::uint8_t code = 0;
    std::string id;
    std::string label;
    bool exists = false;
};

// A difficulty step of the rounding ("escalon"): two digits from `two_digits`
// of trust, one digit from `one_digit`, a range below; the range is ±`width`,
// or ±`width_low` below `low`.
struct LarderStep {
    std::int32_t two_digits = 60;
    std::int32_t one_digit = 30;
    std::int32_t low = 0;
    Fixed width;
    Fixed width_low;
};

struct LarderData {
    LarderParams params;
    std::array<LarderStep, larder_code::kSteps> steps{};
    std::uint16_t wood_winter_months = 0;  // bit m = month m (0 = January)
    std::vector<LarderCategory> categories;  // by code
    std::uint64_t fingerprint = 0;
};

struct LarderLoadResult {
    std::optional<LarderData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/despensa.json ({"esquema": "despensa"}). Mirrors
// check_larder of tools/validar_datos.py.
LarderLoadResult larder_from_json(const json::Value& document);
LarderLoadResult load_larder(const std::string& path);

// What the one who looks knows of a quantity (§15.4).
struct Seen {
    std::uint8_t how = larder_code::kExact;
    std::int64_t value = 0;  // exact or rounded (kExact, kTwoDigits, kOneDigit)
    std::int64_t lo = 0;     // the range (kRange): always contains the real amount
    std::int64_t hi = 0;
    bool known_colour = true;  // false: the range touches two colours («?»)
    // What the castro's total adds: the value, or the middle of the range.
    std::int64_t shown() const noexcept { return how == larder_code::kRange ? (lo + hi) / 2 : value; }
};

// Pure rules of §15.3-§15.4 (also for the criteria and the tests).
namespace larder_rules {
// `value` to `digits` significant digits, halves up (value >= 0).
std::int64_t round_digits(std::int64_t value, std::int32_t digits) noexcept;
// QA 0082 (9): the loads of the pile as every screen says them (zonas, despensa, lo común):
// two significant digits, never 3 loads in one and 0 in another.
inline std::int64_t pile_loads(Fixed stone) noexcept { return stone > Fixed::zero() ? round_digits(stone.floor_int(), 2) : 0; }
// One significant digit, down and up.
std::int64_t floor_one_digit(std::int64_t value) noexcept;
std::int64_t ceil_one_digit(std::int64_t value) noexcept;
// The traffic light with hysteresis (P906): red below `just`, amber up to
// `margin`, green above; to leave red takes just x (1 + h), to leave amber
// upwards margin x (1 + h). `previous` kNoColour: no hysteresis.
// floor(value x f) for non-negative values (as the food's mul); 0 otherwise.
inline std::int64_t times(std::int64_t value, Fixed f) noexcept {
    if (value <= 0 || f <= Fixed::zero()) return 0;
    const std::int64_t whole = f.floor_int();
    const std::int64_t frac = f.raw() - (whole << Fixed::kFracBits);
    const std::int64_t hi = value >> 20;
    const std::int64_t lo = value & ((std::int64_t{1} << 20) - 1);
    return value * whole + ((hi * frac) >> 12) + ((lo * frac) >> 32);
}
// Despensa v2 (DV2, P1401): every how many days the larder works out again
// the floor of what is sown, the milk and the meat (lo justo, J): weekly, and
// daily in the last `short_days` (corto_plazo_dias) before the winter harvest,
// so that J does not drop for a week and jump back (the saw of DV2).
constexpr std::int64_t floor_every(std::int64_t days_to_harvest, std::int64_t short_days) noexcept {
    return days_to_harvest <= short_days ? 1 : 7;
}
// Inline (DV8: called for every house and thing each day). The rayas raised
// by the hysteresis are worked out only when they decide.
inline std::uint8_t colour(std::int64_t amount, std::int64_t just, std::int64_t margin, std::uint8_t previous,
                           Fixed hysteresis) noexcept {
    using namespace larder_code;
    if (amount < just) return kRed;
    if (previous == kRed && amount < just + times(just, hysteresis)) return kRed;
    if (amount < margin) return kAmber;
    if ((previous == kAmber || previous == kRed) && amount < margin + times(margin, hysteresis)) return kAmber;
    return kGreen;
}
// The range of a forecast seen without exact figures (P1203): one digit, the
// low end down and the high end up (it always holds the exact range); with
// trust below the one-digit step, open a 35 % each side and the word «?».
// `single`: both ends the same round figure («unos N kg»).
struct Range {
    std::int64_t lo = 0;
    std::int64_t hi = 0;
    bool single = false;
    bool known_word = true;
};
// P1228: the hint of a light the hysteresis keeps (the shown colour against
// the colour of today's figure without hysteresis): 0 none, 1 «(aún justo)»
// (red above lo justo), 2 «(aún al margen)» (amber above the margin).
std::uint8_t hint(std::uint8_t shown, std::uint8_t plain) noexcept;
const char* hint_text(std::uint8_t hint) noexcept;
Range see_range(const LarderData& data, std::size_t step, std::int64_t lo, std::int64_t hi, std::int32_t trust) noexcept;
// An amount in kg seen with `trust` (0-100) at `step`; `shift` in [-1, 1) is
// the house's draw of the week (centre = amount x (1 + horquilla_desvio x shift)).
Seen see_amount(const LarderData& data, std::size_t step, std::int64_t amount, std::int32_t trust, Fixed shift,
                std::int64_t almost_nothing) noexcept;
// Whole heads seen with `trust` (§15.4: exact with 30 or more of trust; a
// range below: ±1 under 5 heads, ±30 % above).
Seen see_heads(const LarderData& data, std::size_t step, std::int64_t heads, std::int32_t trust) noexcept;
// The colour of what is seen (§15.4): of the rounded figure, with the
// hysteresis of the exact colour of yesterday; with a range, red if its top
// is below `just`, green if its bottom is above `margin`, amber with «?» if not.
std::uint8_t seen_colour(Seen& seen, std::int64_t just, std::int64_t margin, std::uint8_t previous,
                         Fixed hysteresis) noexcept;
// Despensa v2 (P1361, P1368): the four rayas of a thing (C, J, M, S), ascending;
// kNoLine: that raya does not exist (the seed has no S) or is never reached
// (a C of kNoLine is «escasez» whatever there is: an
// eating house below umbral_hambre, a work stopped for want of material).
inline constexpr std::int64_t kNoLine = INT64_MAX;
struct Lines {
    std::array<std::int64_t, 4> at{};
};
// The state (larder_code::kScarce..kSpare): one more for each raya reached in
// order. To rise above `previous` a raya must be passed by x (1 + hysteresis);
// to fall, crossing it is enough. `previous` kNoState: no hysteresis.
inline std::uint8_t state(std::int64_t amount, const Lines& lines, std::uint8_t previous, Fixed hysteresis) noexcept {
    using namespace larder_code;
    std::uint8_t plain = kScarce;
    for (const std::int64_t line : lines.at) {
        if (line == kNoLine || amount < line) break;
        ++plain;
    }
    if (previous == kNoState || previous > kSpare || plain <= previous) return plain;
    std::uint8_t up = kScarce;
    for (const std::int64_t line : lines.at) {
        if (line == kNoLine || amount < line + std::max<std::int64_t>(0, times(line, hysteresis))) break;
        ++up;
    }
    return std::max(previous, up);
}
// P1402 (DV2b): a state that falls does so at once; one that rises (the
// `candidate` above `previous`, the hysteresis already in it) does so only on
// the `days`-th day in a row above. `run` counts those days (0 otherwise).
inline std::uint8_t rise_after(std::uint8_t candidate, std::uint8_t previous, std::int32_t& run, std::int32_t days) noexcept {
    if (previous == larder_code::kNoState || candidate <= previous) {
        run = 0;
        return candidate;
    }
    if (++run < days) return previous;
    run = 0;
    return candidate;
}
// The state of what is seen (P1370): of the rounded figure with the hysteresis
// of yesterday's exact state; with a range, of its centre without it, and
// `seen.known_colour` false («?»). «casi nada» counts as 0.
std::uint8_t seen_state(Seen& seen, const Lines& lines, std::uint8_t previous, Fixed hysteresis) noexcept;
// Iria (despensa v2, D1): a raya said beside an amount that is below it is
// never the same figure («unos 90 kg … ESCASEZ (lo justo: unos 90 kg)»): if
// the raya as said is not above the amount as said, it is said one unit of the
// amount's precision above it. Ranges and «casi nada» are left as they are.
void line_above(Seen& line, const Seen& amount) noexcept;
// P1440 (despensa-v2 §2.5, 2): a raya said beside an amount keeps the order of
// the exact ones. `passes`: the exact amount reaches the raya. If it does, the
// raya said is never above the amount said (it becomes the amount's figure);
// if not, it is said above it (line_above). Ranges and «casi nada», as they are.
void line_in_order(Seen& line, const Seen& amount, bool passes) noexcept;
// The old light of a state (E1: the warnings, the criteria of E1-E3): red below
// J, amber J-M, green above.
constexpr std::uint8_t colour_of(std::uint8_t state) noexcept {
    return state == larder_code::kNoState                                         ? larder_code::kNoColour
           : state <= larder_code::kTight                                         ? larder_code::kRed
           : state == larder_code::kEnough                                        ? larder_code::kAmber
                                                                                  : larder_code::kGreen;
}
// Kcal of a kg of a food class (grain, beans: kcal_kg_*; the meat: the mean of
// kcal_por_kg_carne of the species; 0 for the milk and the wild food). One
// definition for the larder's kilos and the table of the barter (E3c).
std::int64_t class_kcal_per_kg(const LarderParams& p, const FoodData& food, std::size_t food_class) noexcept;
// P1683 (economia.md §17.19): the figure `trueque` says for a rate (units x1000
// of `other` for one unit of `good`, a unit of food being `quote_kg` kg), as a
// number that rises with what is said: whole heads (-1 below 0,75: nothing
// said), «más o menos lo mismo» of a grain for a grain (0,8-1,25) as quote_kg,
// «casi nada» as 0, kilos to one digit below 100 and to tens above. One
// definition for the words and the arrow, that never contradicts them.
inline std::int64_t said_rate(bool good_food, bool other_head, std::int64_t rate, std::int64_t quote_kg) noexcept {
    if (other_head) return rate < 750 ? -1 : (rate + 500) / 1000;
    if (good_food && rate >= 800 && rate <= 1250) return quote_kg;
    const std::int64_t kg = rate * quote_kg / 1000;
    if (kg < 1) return 0;
    return kg < 100 ? round_digits(kg, 1) : (kg + 5) / 10 * 10;
}
}  // namespace larder_rules

// A house as the larder sees it at the end of the last day processed (exact
// figures; the text rounds them with larder_rules).
struct LarderHouse {
    PersonId house = kNobody;  // lowest member (FoodSystem::houses)
    std::vector<PersonId> members;
    std::int64_t need_day = 0;   // kcal
    std::int64_t units_x100 = 0;
    std::int32_t ration_pct = 100;
    std::int32_t max_hunger = 0;  // the food's hunger days of its hungriest member (P106)
    // Food (food + acorns of the house, kcal), acorns and the reserve.
    std::int64_t food = 0;
    // The food by class without the acorns (E2a, §16.2; kcal).
    std::array<std::int64_t, food_code::kClasses> classes{};
    std::int64_t acorns = 0;
    std::int64_t reserve = 0;
    std::int64_t food_just = 0;    // kcal: lo justo (§15.3, P902; less the sown floor, P1015)
    std::int64_t food_margin = 0;  // kcal: el margen
    // QA 4 (calidad-0082 §17.3, P1535): J0, lo justo to the harvest without the
    // floor of dias_minimos_comida in its last days (= food_just further off).
    // Never shown as a figure: it only decides «llega / no llega» (reaches_harvest).
    std::int64_t food_reach = 0;
    std::int64_t days_to_harvest = 0;
    // E1c (P1015): the floor of what the beans and millets in the ground give
    // before the harvest (kcal, FoodSystem::sown_floor), taken off lo justo,
    // and those crops (bit c).
    std::int64_t sown_floor = 0;
    std::uint8_t sown_crops = 0;
    // E2b (P1065): the milk and the meat expected before the harvest by the
    // low count (kcal), also taken off lo justo; and the area of each crop in
    // the ground (m2, for the forecast).
    std::int64_t expected_milk = 0;
    std::int64_t expected_meat = 0;
    std::array<std::int64_t, food_code::kCrops> area_m2{};
    // Weeks of the norm 108 in force (-1: none) and of the norm 106 (0: none).
    std::int64_t acorn_weeks = -1;
    std::int64_t reserve_weeks = 0;
    // Seed per crop (g), lo justo and el margen (g) and the planned hectares.
    std::array<std::int64_t, food_code::kCrops> seed_g{};
    std::array<std::int64_t, food_code::kCrops> seed_just_g{};
    std::array<std::int64_t, food_code::kCrops> seed_margin_g{};
    std::array<Fixed, food_code::kCrops> planned_ha{};
    std::uint8_t seed_window = 0;   // bit c: between its harvest and its sowing (light on)
    std::uint8_t seed_planned = 0;  // bit c: the house sows it this year (in the table)
    // P1772 (despensa-v2 §14): what it holds to sow in its window, the seed kept and the
    // grain of that crop (g; trade_rules::seed_held; out of it, the seed kept), the amount of the seed's state;
    // seed_margin_g is trade_rules::seed_keep_g. Bit c of seed_covered: the seed kept is
    // short of lo justo and its grain of that crop covers it («saldrá de su grano», a
    // detail of the line, not a state); and what the seed kept is short of lo justo (g).
    std::array<std::int64_t, food_code::kCrops> seed_have_g{};
    std::uint8_t seed_covered = 0;
    std::array<std::int64_t, food_code::kCrops> seed_short_g{};
    // Heads per species and per consumption unit over the castro's level, in
    // thousandths (-1: unknown level or no heads at all: «—»).
    std::array<Fixed, food_code::kSpecies> heads{};
    std::array<std::int64_t, food_code::kSpecies> herd_per_mille{};
    // The lights of today with hysteresis (exact).
    std::array<std::uint8_t, larder_code::kThings> colour{};
    // Yesterday's exact lights (the hysteresis of what is seen, §15.4).
    std::array<std::uint8_t, larder_code::kThings> previous{};
    // Despensa v2 (P1361-P1364): the rayas C and S of the food (kcal; J and M
    // are food_just and food_margin), whether the house eats below
    // umbral_hambre lately (P1362: «escasez» until racion_entera_dias at full
    // ration), the four rayas of each thing as the state counts them (the food
    // in kcal, the seed in g (C and J only, P1772), the herd in thousandths of the castro's level),
    // and the states today (with hysteresis) and yesterday.
    std::int64_t food_short = 0;
    std::int64_t food_spare = 0;
    bool ration_short = false;
    std::array<larder_rules::Lines, larder_code::kThings> lines{};
    std::array<std::uint8_t, larder_code::kThings> state{};
    std::array<std::uint8_t, larder_code::kThings> previous_state{};
    // P1402: bit c, the seed of crop c stays below the state its figure gives
    // (it has not been above long enough to rise): what is seen never shows more.
    std::uint8_t seed_held = 0;
    // P1404: the food stays in its state (it has not lasted comida_permanencia_dias to go
    // back to the one before): what is seen shows that state.
    bool food_held = false;
    // The arrow (§15.5): kcal over `arrow_days` days without the harvest
    // days (0 days: no arrow yet), and the days of history since it started.
    std::int64_t arrow_kcal = 0;
    std::int32_t arrow_days = 0;
    std::int32_t history = 0;
    // P1535 (rule 2): the one definition of «llega a la siega» on every screen,
    // the cut (P1536), the concord's words and the replies of the chats: what
    // the state counts (food with the acorns) covers J0.
    bool reaches_harvest() const noexcept { return need_day <= 0 || food >= food_reach; }
    // P1535, P1536: the days its food lasts, one count for the date said and the second cut: the
    // amount over the falling arrow (P1296), or at full ration with no falling arrow.
    std::int64_t days_left() const noexcept {
        const std::int64_t falls = arrow_days > 0 && arrow_kcal < 0 ? -arrow_kcal / arrow_days : 0;
        const std::int64_t per_day = falls > 0 ? falls : need_day;
        return per_day > 0 ? std::max<std::int64_t>(0, food) / per_day : 0;
    }
};

// Despensa v2, D2 (§4.7, P1380): the history. A point is what the core
// counted that day (hundreds of kcal, grams, 256ths of a head): the kilos are made from it on
// demand with that day's classes, so a past week shows the kilos seen then
// (P1212) and observe pays no division (P1213).
struct LarderPoint {
    // The kcal of a point are hundreds of kcal (floor; ~30 g of grain): the
    // history keeps what a chart draws, small in the save (DV8).
    static constexpr std::int64_t kKcal = 100;
    std::int64_t day = -1;
    std::int32_t people = 0;
    std::int64_t need_day = 0;  // x kKcal
    std::array<std::int64_t, food_code::kClasses> classes{};  // x kKcal (LarderHouse::classes)
    std::int64_t acorns = 0;   // x kKcal
    std::int64_t reserve = 0;  // x kKcal
    std::array<std::int64_t, food_code::kCrops> seed_g{};
    std::array<std::int64_t, food_code::kSpecies> heads_256{};  // heads in 256ths (floor)
    std::array<std::uint8_t, larder_code::kThings> state{};
    larder_rules::Lines food_lines;  // C, J, M, S of the food (x kKcal; C kNoLine: «escasez» by ration)
    // The seed's lo justo of each crop in its window (g; 0 out of it): C is 0
    // with seed_covered, M is J x (1 + margen_simiente); no S.
    std::array<std::int64_t, food_code::kCrops> seed_just_g{};
    std::uint8_t seed_covered = 0;
    bool harvest = false;  // the house reaped that day
    std::int64_t food() const noexcept;  // the classes and the acorns (x kKcal)
};

struct LarderCastroPoint {
    std::int64_t day = -1;
    std::int64_t wood_days = -1;
    std::uint8_t wood_state = larder_code::kNoState;
    Fixed stone;
    Fixed stone_just;
    Fixed stone_margin;
    std::uint8_t stone_state = larder_code::kNoState;
    std::array<std::uint8_t, larder_code::kThings> state{};
    std::int64_t food = 0;           // the houses' food with their acorns (kcal)
    larder_rules::Lines food_lines;  // the sum of the houses' rayas (LarderCastro::lines[kFood])
    FoodLedger ledger;               // the castro's ledger that day (cumulative: a week is a difference)
    // What is usually given that day (E3b): the reference grain and the rate of
    // each good (units x1000), bit g of `quoted` if known; 0 before the first table.
    std::uint8_t quote_ref = 0;
    std::uint16_t quoted = 0;
    std::array<std::int64_t, trade_good::kGoods> rate{};
};

// A fixed-size ring, oldest first (the history; no allocation once full).
template <class T>
class LarderRing {
public:
    void reset(std::size_t capacity) {
        items_.assign(capacity, T{});
        head_ = 0;
        size_ = 0;
    }
    void push(const T& item) {
        if (items_.empty()) return;
        items_[(head_ + size_) % items_.size()] = item;
        if (size_ < items_.size()) ++size_;
        else head_ = (head_ + 1) % items_.size();
    }
    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return items_.size(); }
    bool empty() const noexcept { return size_ == 0; }
    const T& operator[](std::size_t i) const noexcept { return items_[(head_ + i) % items_.size()]; }
    const T& back() const noexcept { return (*this)[size_ - 1]; }

private:
    std::vector<T> items_;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
};

// A house as a line in time (P1380): it goes on while the household goes on
// (a wedding that takes someone away, a death, a birth: the same line). Today's
// house continues the line of yesterday whose members it holds most of (ties:
// the line first made, then the lowest house); a house that continues none
// (one split off, or new) starts a line that day, with `parent` the line that
// held most of its people. A line that no house continues ends.
struct LarderLine {
    std::uint32_t id = 0;       // dense from 1, never reused
    std::uint32_t parent = 0;   // 0: none
    PersonId house = kNobody;   // its house (lowest member) on its last day
    std::vector<PersonId> members;  // on its last day
    std::int64_t from = 0;      // its first day
    std::int64_t last = -1;     // its last day
    bool alive = true;
    LarderRing<LarderPoint> daily;
    LarderRing<LarderPoint> weekly;  // the days % 7 == 0
};

struct LarderCastroHistory {
    LarderRing<LarderCastroPoint> daily;
    LarderRing<LarderCastroPoint> weekly;
};

// The castro as the larder sees it (commons exact, §3.3).
struct LarderCastro {
    SettlementId id = kNoSettlement;
    std::int64_t day = -1;  // the day processed
    std::int64_t harvest_day = 0;          // world day of the next winter harvest
    std::int64_t wood_days = -1;           // -1: no woodpile
    std::int64_t wood_just = 0;
    std::int64_t wood_margin = 0;
    std::uint8_t wood_colour = larder_code::kNoColour;
    Fixed stone;                           // loads in the pile
    Fixed stone_just;                      // pile_demand: in progress
    Fixed stone_margin;                    // + the next work
    std::uint8_t stone_colour = larder_code::kNoColour;
    std::int64_t stores = 0;               // FoodLedger::stores()
    // P1292, P1296: what runs out, the houses' food with their acorns (kcal),
    // as their lights count it (without the reserve for a bad year), and what
    // their lights count on before the harvest: the floor of what is sown and
    // the milk and the meat expected (kcal).
    std::int64_t food = 0;
    std::int64_t expected = 0;
    std::int64_t reserve = 0;              // sum of the houses' reserves
    std::int64_t need_day = 0;             // sum of the houses' needs
    // The arrow of the castro from the ledger (§15.5), over `arrow_days` days:
    // what entered without the harvest (milk, meat, wild, acorns, arrived) and
    // what left (eaten, lost, feasts, departed), and its parts.
    std::int32_t arrow_days = 0;
    std::int64_t in_kcal = 0;
    std::int64_t out_kcal = 0;
    FoodLedger week;                       // the differences of the ledger over those days
    // The day `food` and `expected` run out at full ration (the need of the
    // houses), the same count as the houses' lights (P1292; -1: no need).
    std::int64_t runs_out = -1;
    bool reaches_harvest = true;
    // Despensa v2 (P1365, P1366, P1369): the state of each thing of the castro
    // (the food, the seed of each crop and the herd of each species: of the sum
    // of the houses against the sum of their rayas; the herd's, its worst
    // species), with its rayas (the herd in thousandths of the level); the
    // houses in each state, by thing (index kNoState..kSpare); the commons.
    std::array<std::uint8_t, larder_code::kThings> state{};
    std::array<larder_rules::Lines, larder_code::kThings> lines{};
    std::array<std::int64_t, larder_code::kThings> amount{};
    std::array<std::array<std::int32_t, larder_code::kStates>, larder_code::kThings> houses_in{};
    std::uint8_t herd_state = larder_code::kNoState;  // the worst species
    larder_rules::Lines wood_lines;
    std::uint8_t wood_state = larder_code::kNoState;
    larder_rules::Lines stone_lines;  // raw loads (Fixed)
    std::uint8_t stone_state = larder_code::kNoState;
    bool stone_stopped = false;       // a work stopped today for want of material (pile_short)
};

// E3b (economia.md §17.6, P1129): what is usually given in the castro for one
// unit of a good (equivalencia_kg kg of a food class; one head), computed at
// the end of each trade day from the houses' appraisals of the food (the same
// appraisal as the barter) and the trades of the last equivalencia_semanas.
// Derived memory of the larder: never saved; after loading, the arrow says
// nothing until the next trade day.
namespace larder_code {
// Why the arrow moved (the reason shown; P1129).
inline constexpr std::uint8_t kWhyNone = 0;
inline constexpr std::uint8_t kWhyGrainScarce = 1;  // «el grano escasea antes de la siega»
inline constexpr std::uint8_t kWhyShort = 2;        // «a dos casas les falta…»
inline constexpr std::uint8_t kWhyHarvest = 3;      // «llega la siega»
}  // namespace larder_code

struct LarderQuote {
    std::uint8_t good = 0;     // trade_good (0-4 and 6-9)
    bool known = false;        // false: fewer than 2 houses hold it («no se sabe»)
    std::uint8_t ref = 0;      // the reference grain: the one the castro has most of (another one for itself)
    std::int64_t rate = 0;     // units of `ref` (x1000) usually given for one unit of `good`
    std::int64_t rate_kcal = 0;  // ... the same in kcal of `ref` (for the arrow and the criteria)
    std::uint8_t also = trade_good::kNone;  // the thing most traded for it lately (kNone: none, or the ref itself)
    std::int64_t also_rate = 0;             // units of `also` (x1000) for one unit of `good`
    std::int8_t arrow = 0;     // +1 up, -1 down, 0 the same (or not known)
    bool arrow_known = false;  // there was a table the week before
    std::uint8_t why = larder_code::kWhyNone;
    // The houses that hold it, that may give it (offer) and that are short of
    // it (demand), and the medians of their rates (units x1000; --pruebas).
    std::int32_t holders = 0;
    std::int32_t offer = 0;
    std::int32_t demand = 0;
    std::int32_t seed_demand = 0;  // ... of them, short of its seed (a crop in its window)
    std::int64_t offer_median = 0;
    std::int64_t demand_median = 0;
};

struct LarderTradeTable {
    std::int64_t day = -1;  // the day it was computed (-1: never)
    std::uint8_t ref = 0;   // the grain the castro has most of
    std::array<LarderQuote, trade_good::kGoods> quotes{};  // by good (kMeat unused)
};

// Despensa v2, D3 (§4.6, P1379): the month that comes of a thing, a band that
// opens with the days. A pure function of the last day processed (no draw, no
// state): what there is, what is eaten at full ration (the high edge at the
// ration of today if lower), the storage losses, the milk and the meat expected
// (the low edge by prevision_ganado_bajo, the high one by the normal count),
// the harvests that fall inside (percentiles of the forecast, P1063) and the
// seed set apart or given back at the sowing (P1202). It does not count thefts,
// fires, trades, loans nor what the assembly decides (said under the chart).
struct LarderProjection {
    bool on = false;
    std::int64_t day = -1;            // the last day processed: point k is day + 1 + k
    std::vector<std::int64_t> lo;     // «si viene mal» (kcal of the food with its acorns)
    std::vector<std::int64_t> hi;     // «si el tiempo acompaña»
    larder_rules::Lines lines;        // the rayas at the end, as they would be (C, J, M, S)
    std::uint8_t state_lo = larder_code::kNoState;  // the state of each edge at the end
    std::uint8_t state_hi = larder_code::kNoState;
};

// A warning of the larder (P913), in the order they happened.
struct LarderWarning {
    std::int64_t day = 0;
    std::uint8_t kind = 0;      // larder_code::kWarn...
    PersonId house = kNobody;   // kWarnFood, kWarnSeed, kWarnBoth
    std::uint8_t crop = 0;      // kWarnSeed, kWarnBoth: the first crop
    std::uint8_t crops = 0;     // kWarnSeed, kWarnBoth: bit c, every crop that went red that day
    // P1021: the house trusts the player less than confianza_una_cifra (read
    // only when a warning comes out): the organizer hears it as a rumour.
    bool rumour = false;
    std::int64_t runs_out = 0;  // kWarnCastro: the world day the food runs out; kWarnScarce: 1 if it reaches the harvest (P1535)
};

class LarderSystem final : public System {
public:
    // `food` none may be null; `zones`, `construction` and `assembly` may be.
    LarderSystem(LarderData data, const FoodSystem* food, const ZonesSystem* zones,
                 const ConstructionSystem* construction, const AssemblySystem* assembly);

    std::string_view name() const noexcept override { return "larder"; }
    void on_day(World& world) override;
    // No state of the game ever (§15.2): out of the hash and of the blocks.
    bool has_state() const noexcept override { return false; }

    // Switches the larder on for `settlement` (the player's castro; the food
    // must be on there). Not saved: a front end switches it on again after
    // loading. Idempotent.
    void enable(SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;
    // Reads today's world into the memory if it has not been read yet (after
    // loading, so that the view is not empty until the next day). Only the
    // larder's derived memory changes.
    void observe(const World& world);

    // The view of the last day processed (empty if off or never processed).
    std::span<const LarderHouse> houses(SettlementId settlement) const noexcept;
    const LarderHouse* house(SettlementId settlement, PersonId house) const noexcept;
    const LarderCastro* castro(SettlementId settlement) const noexcept;
    // E3b: what is usually given (null if off or not computed yet).
    const LarderTradeTable* trade_table(SettlementId settlement) const noexcept;
    // The kcal of one unit of a good in the table (equivalencia_kg kg of a
    // food class; 0 for a head, counted whole).
    std::int64_t quote_unit_kcal(std::uint8_t good) const noexcept;
    // The food of a house at the end of each of the last weeks, oldest first
    // (§15.6, «Últimas 8 semanas»; only the weeks with history), and what
    // entered on the harvest days of its history (kcal; «Siega: +1450 kg»).
    // Only on demand.
    struct Timeline {
        std::vector<std::int64_t> weeks;
        std::int64_t harvest_in = 0;
    };
    Timeline timeline(SettlementId settlement, PersonId house) const;
    // Despensa v2, D0 (the export for the mock-up): the food of a house (kcal,
    // with its acorns) on each day of its history, oldest first, and whether
    // the house reaped that day. Only on demand.
    struct DailyFood {
        std::int64_t day = 0;
        std::int64_t food = 0;
        bool harvest = false;
    };
    std::vector<DailyFood> daily(SettlementId settlement, PersonId house) const;
    // Despensa v2, D2 (§4.7): the lines of the castro's houses (alive and
    // ended, while they have a weekly point within historia_semanas), in id
    // order; the line of a house today (null: none); the castro's history.
    std::span<const LarderLine> lines(SettlementId settlement) const noexcept;
    const LarderLine* line_of(SettlementId settlement, PersonId house) const noexcept;
    const LarderCastroHistory* history(SettlementId settlement) const noexcept;
    // P1684, P1686 (economia.md §17.19): what is heard of a house («Se dice que
    // les sobran …, y que les falta …»), one definition for `mesa`, `trueque`
    // and Unreal. Its states on the last day of barter (trueque_dia_semana) at
    // or before the last day processed, from the daily history: the delay is the
    // imperfection (no draw). Spare: the food (as the crop it holds most of) and
    // each species in «sobra»; lacking: escasez or justo por ahora of the food
    // (kGrain), of each species and of the seed of a crop in its window (`seed`),
    // the worst first; two at most a side. `day` -1: no barter day seen yet.
    struct HeardThing {
        std::uint8_t good = trade_good::kNone;
        bool seed = false;
    };
    struct Heard {
        std::int64_t day = -1;
        std::vector<HeardThing> spare;
        std::vector<HeardThing> lack;
    };
    // P1761: a seed is heard lacking only as the barter lacks it (trade_rules::seed_short,
    // FoodSystem::seed_ask_until), so that «… tenemos» never answers it; `world` gives the
    // day of the year of that barter day.
    Heard heard(const World& world, SettlementId settlement, PersonId house) const;
    // The derived memory (all of it: views, lights, rings, history) as bytes,
    // and back: the text game keeps it in its envelope (P1184, P1212), so that
    // a loaded game shows and goes on exactly as without cutting (DV7). Never
    // in the world's save nor its hash. load_memory rejects bytes of other
    // data (the fingerprint) or damaged ones and then leaves the memory empty.
    std::vector<std::byte> save_memory() const;
    bool load_memory(const World& world, std::span<const std::byte> bytes);  // `world`: the loaded one (its people, its day)

    // Despensa v2, D3 (§4.6): the month that comes of `thing` (only the food
    // for now) of a house, or of the castro with `house` kNobody (the sum of its
    // houses' bands and rayas), `days` days ahead of the last day processed.
    // Off (on false) if the larder has not processed today. Only on demand.
    LarderProjection projection(const World& world, SettlementId settlement, PersonId house, std::size_t thing,
                                std::int32_t days) const;

    // The warnings of days [from, to] (kept historia_dias days).
    std::vector<LarderWarning> warnings(SettlementId settlement, std::int64_t from, std::int64_t to) const;
    // The trust of each house in the player (0-100), from the assembly (with
    // the command's offset), as (house id, trust) in house order. Only on
    // demand (one session of the assembly). Empty without assembly.
    std::vector<std::pair<PersonId, std::int32_t>> trusts(const World& world) const;
    // The draw of the range of a house this week, in [-1, 1) (stream LRDR:
    // seed, house, week; no state, nobody else's stream).
    Fixed range_draw(const World& world, PersonId house) const noexcept;
    // Kilos of grain or its equivalent of `kcal` (kcal_por_kg of comida.json).
    std::int64_t kg_of(std::int64_t kcal) const noexcept;
    // E2a (§16.2): kcal per kg of a food class (0 for milk and the wild food,
    // shown in days of the house), kilos of a class and of the acorns.
    std::int64_t kcal_per_kg(std::size_t food_class) const noexcept;
    std::int64_t kg_of_class(std::size_t food_class, std::int64_t kcal) const noexcept;
    std::int64_t kg_of_acorns(std::int64_t kcal) const noexcept;
    // P1200: the food of a house in real kilos without acorns or seed (grain_kg:
    // the grams of each class of «de qué», grain, beans and meat, summed), and of
    // each class (rounded to the nearest kilo; ±1 kg each against the total).
    // QA 4 (calidad-0082 §17.5, P1537): food_kg is what the state counts, the
    // same with the acorns (their grams added): the one amount every screen
    // puts beside lo justo.
    std::int64_t class_grams(const LarderHouse& house, std::size_t food_class) const noexcept;
    std::int64_t class_kg(const LarderHouse& house, std::size_t food_class) const noexcept;
    std::int64_t grain_kg(const LarderHouse& house) const noexcept;
    std::int64_t food_kg(const LarderHouse& house) const noexcept;
    // P1211 (E2c): `kcal` of the house's food turned into real kilos with the
    // house's factor today (the grams of «Comida» over its kcal; the grain's
    // kcal_por_kg without food). Rounded to the nearest kilo. Only on demand
    // (the card, the criteria): never in observe (P1213).
    std::int64_t real_kg(const LarderHouse& house, std::int64_t kcal) const noexcept;
    // Lo justo and el margen of the food in real kilos: what the milk and the
    // wild food do not cover (P1537: the acorns are in «Comida»), with the factor
    // (so that «Comida ≥ lo justo» is exactly the kcal of the core, P1211), each
    // rounded once (P1214). The kcal outside «Comida» that cover lo justo: the
    // milk and the wild food (shown in days of the house).
    std::int64_t outside_comida(const LarderHouse& house) const noexcept;
    std::int64_t just_kg(const LarderHouse& house) const noexcept;
    std::int64_t margin_kg(const LarderHouse& house) const noexcept;
    // The four rayas of the food (C, J, M, S) in real kilos, as the card says
    // them (C kNoLine while the house eats below the hunger threshold).
    larder_rules::Lines food_lines_kg(const LarderHouse& house) const noexcept;
    // P1440 (despensa-v2 §2.5): the food of a house as it tells it with
    // `trust` (`exact`: as it is). The word is the exact state (with its
    // hysteresis and holds); with a range, the centre's with «?». The rayas
    // said keep the order of the exact ones, so the figures said never
    // contradict the word; `still` is the «(aún …)» of a word the figures
    // already pass. One definition for the text, the export and DV1b.
    struct SaidFood {
        Seen amount;
        std::array<Seen, 4> lines{};       // C, J, M, S as said (value kNoLine: no such raya)
        std::uint8_t state = larder_code::kNoState;      // the word
        std::uint8_t said = larder_code::kNoState;       // of the figures said, without hysteresis (kNoState: a range or «casi nada»)
        std::uint8_t old_state = larder_code::kNoState;  // the rule before P1440 (of the rounded figure), for DV1b's report
        bool still = false;
    };
    SaidFood said_food(const World& world, const LarderHouse& house, std::int32_t trust, bool exact) const;

    const LarderData& data() const noexcept { return data_; }
    // Only for the criteria (the «before» of E1c): without the sown floor
    // (P1015), the seed covered by the food (P1017), the joined warning
    // (P1018) and the rumour (P1021).
    void set_e1c_for_test(bool on) noexcept { e1c_ = on; }
    // Only for the criteria (the «before» of E2b): without the expected milk
    // and meat (P1065). The forecast itself is the food's.
    void set_e2b_for_test(bool on) noexcept { e2b_ = on; }
    // Only for the criteria (despensa v2, DV3): another corto_plazo_dias for the raya C.
    void set_short_days_for_test(std::int32_t days) noexcept { data_.params.short_days = days; }
    // Only for the criteria (DV2b): another simiente_subir_dias (P1402).
    void set_seed_up_days_for_test(std::int32_t days) noexcept { data_.params.seed_up_days = days; }
    // Only for the criteria (DV2): another comida_permanencia_dias (P1404).
    void set_food_hold_days_for_test(std::int32_t days) noexcept { data_.params.food_hold_days = days; }

private:
    struct Memory {
        PersonId house = kNobody;
        std::vector<PersonId> members;
        std::int64_t since = 0;     // first day of the current history
        std::int64_t last = -1;     // last day stored
        std::vector<std::int64_t> food;     // ring, index day % history_days
        std::vector<std::uint8_t> harvest;  // ring: a harvest day (out of the arrow)
        std::array<std::uint8_t, larder_code::kThings> colour{};
        std::array<bool, larder_code::kThings> warned{};
        std::array<std::int64_t, larder_code::kThings> out_since{};  // first day out of red since the last warning
        bool seen = false;
        // The planned hectares of the crops in their window (bit c read on planned_day).
        std::array<Fixed, food_code::kCrops> planned{};
        std::uint8_t planned_mask = 0;
        std::int64_t planned_day = 0;
        // The sown floor (P1015), read again when the area, the people or the
        // next harvest change, and weekly (Fixed::ratio is dear).
        std::array<std::int64_t, food_code::kCrops> floor_area{};
        std::size_t floor_people = 0;
        std::int64_t floor_harvest = -1;
        std::int64_t floor_day = 0;
        FoodSystem::SownFloor floor;
        std::array<Fixed, food_code::kSpecies> floor_heads{};
        // Despensa v2: the floor within corto_plazo_dias (the raya C, P1362),
        // read with `floor`; yesterday's states; the ration (P1362); the last
        // food warning (§2.6).
        FoodSystem::SownFloor floor_short;
        std::array<std::uint8_t, larder_code::kThings> state{};
        bool ration_short = false;
        std::int32_t full_run = 0;
        // P1402: the days in a row each crop's seed has been above its state.
        std::array<std::int32_t, food_code::kCrops> seed_up_run{};
        // P1404: the food's state before its last change, and the day of that change.
        std::uint8_t food_before = larder_code::kNoState;
        std::int64_t food_since = INT64_MIN / 2;
        std::int64_t food_warned = INT64_MIN / 2;
        // P1458: the days in a row the food has reached a raya above its state.
        std::int32_t food_up_run = 0;
    };
    struct Castro {
        LarderCastro view;
        std::vector<LarderHouse> houses;
        std::vector<Memory> memory;            // sorted by house
        std::vector<FoodLedger> ledger;        // ring of the castro's ledger, index day % (arrow_days + 1)
        std::vector<std::int64_t> ledger_day;  // the day of each slot (-1: empty)
        std::vector<LarderWarning> warnings;
        bool castro_warned = false;
        std::int64_t castro_out_since = 0;
        std::uint8_t wood_previous = larder_code::kNoColour;
        std::uint8_t stone_previous = larder_code::kNoColour;
        // Despensa v2: yesterday's states of the castro (P1369) and of the commons.
        std::array<std::uint8_t, larder_code::kThings> state{};
        std::uint8_t wood_state = larder_code::kNoState;
        std::uint8_t stone_state = larder_code::kNoState;
        // E2b: the castro's plan of the herd (P1065), read again weekly.
        HerdView herd;
        std::int64_t herd_day = -1;
        // E3b: what is usually given, this trade day and the one before; the
        // next harvest and the castro's grain when it was computed (the reason of the arrow).
        LarderTradeTable table;
        LarderTradeTable previous_table;
        std::int64_t table_harvest = -1;
        std::array<std::int64_t, food_code::kCrops> table_grain{};
        // Despensa v2, D2: the lines of the houses and the castro's history.
        std::vector<LarderLine> lines;  // id order
        std::uint32_t next_line = 1;
        LarderCastroHistory history;
    };
    LarderProjection house_projection(const World& world, const Castro& castro, const LarderHouse& house,
                                      std::int32_t days) const;
    void quote(const World& world, Castro& castro);
    void record(Castro& castro, std::int64_t today);
    // The memory to bytes and back (larder_memory.cpp): one list of fields for both ways.
    template <class A>
    static void io(A& a, Memory& m);
    template <class A>
    void io(A& a, Castro& c) const;
    void process(const World& world, Castro& castro);
    void warn(Castro& castro, Memory& memory, std::size_t thing, std::uint8_t colour, std::int64_t today,
              PersonId house);
    const Castro* find(SettlementId settlement) const noexcept;

    // Constants of the data, worked out once (P1213, DV8: observe pays no
    // Fixed product or division for what does not change).
    struct Constants {
        std::array<Fixed, food_code::kCrops> seed_g_per_ha{};  // seed_kg_per_ha x 1000
        Fixed kcal_per_g;                                      // kcal_por_kg / 1000
        std::int64_t hunger_pct = 0;                           // umbral_hambre x 100
        std::int64_t herd_red = 0;                             // ganado_rojo x 1000
        std::int64_t herd_amber = 0;                           // ganado_ambar x 1000
        larder_rules::Lines herd_lines{};                      // the four rayas of the herd, per mille
    };
    LarderData data_;
    Constants k_;
    const FoodSystem* food_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    std::vector<Castro> castros_;  // sorted by settlement
    bool e1c_ = true;
    bool e2b_ = true;
    // Scratch of record() (no meaning between days).
    std::vector<std::size_t> scratch_open_;
    std::vector<std::size_t> scratch_line_;
    std::vector<std::uint8_t> scratch_taken_;
    std::vector<HouseFood> scratch_food_;  // of process(): today's houses (the quote reads them too)
    bool scratch_processed_ = false;       // scratch_food_ is houses_processed of today
};

}  // namespace galsim
