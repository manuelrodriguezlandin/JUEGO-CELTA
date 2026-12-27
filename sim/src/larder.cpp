// The larder in sight, E1 of the economy (ADR 0076). See larder.hpp.

#include "galsim/larder.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/random.hpp"
#include "galsim/trade.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

using namespace larder_code;

LarderLoadResult fail(std::string message) {
    LarderLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

constexpr std::uint64_t kLarderHashSeed = 0x6C61726465720001ULL;
constexpr std::uint64_t kStreamTag = 0x4C52445200000000ULL;  // "LRDR"

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t LarderParams::*whole;  // integer parameter, or
    Fixed LarderParams::*fixed;         // decimal parameter
    std::int32_t lo;
    Fixed hi;
};

using LP = LarderParams;
// Twin of LARDER_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
const ParamSlot kLarderParameters[] = {
    {"dias_minimos_comida", "dias", &LP::min_food_days, nullptr, 0, Fixed::lit(365)},
    {"parte_de_fuera", "proporcion", nullptr, &LP::outside_share, 0, Fixed::lit(0.9)},
    {"margen_comida", "proporcion", nullptr, &LP::food_margin, 0, Fixed::lit(2)},
    {"margen_simiente", "proporcion", nullptr, &LP::seed_margin, 0, Fixed::lit(2)},
    {"ganado_rojo", "proporcion", nullptr, &LP::herd_red, 0, Fixed::lit(2)},
    {"ganado_ambar", "proporcion", nullptr, &LP::herd_amber, 0, Fixed::lit(2)},
    {"lena_margen_invierno", "dias", &LP::wood_margin_winter, nullptr, 0, Fixed::lit(120)},
    {"lena_margen_resto", "dias", &LP::wood_margin_rest, nullptr, 0, Fixed::lit(120)},
    {"histeresis", "proporcion", nullptr, &LP::hysteresis, 0, Fixed::lit(0.5)},
    {"horquilla_desvio", "proporcion", nullptr, &LP::range_shift, 0, Fixed::lit(0.5)},
    {"casi_nada_kg", "kg", &LP::almost_nothing_kg, nullptr, 0, Fixed::lit(1000)},
    {"casi_nada_simiente_kg", "kg", &LP::almost_nothing_seed_kg, nullptr, 0, Fixed::lit(1000)},
    {"flecha_dias", "dias", &LP::arrow_days, nullptr, 1, Fixed::lit(28)},
    {"flecha_minimo_dias", "dias", &LP::arrow_min_days, nullptr, 1, Fixed::lit(28)},
    {"historia_dias", "dias", &LP::history_days, nullptr, 7, Fixed::lit(365)},
    {"aviso_dias", "dias", &LP::warn_days, nullptr, 0, Fixed::lit(365)},
    {"kcal_por_kg_escanda", "kcal", &LP::kcal_kg_spelt, nullptr, 1000, Fixed::lit(9000)},
    {"kcal_por_kg_cebada", "kcal", &LP::kcal_kg_barley, nullptr, 1000, Fixed::lit(9000)},
    {"kcal_por_kg_mijo", "kcal", &LP::kcal_kg_millet, nullptr, 1000, Fixed::lit(9000)},
    {"kcal_por_kg_panizo", "kcal", &LP::kcal_kg_foxtail, nullptr, 1000, Fixed::lit(9000)},
    {"kcal_por_kg_habas", "kcal", &LP::kcal_kg_bean, nullptr, 1000, Fixed::lit(9000)},
    {"kcal_por_kg_bellota", "kcal", &LP::kcal_kg_acorn, nullptr, 1000, Fixed::lit(9000)},
    {"equivalencia_semanas", "semanas", &LP::quote_weeks, nullptr, 1, Fixed::lit(52)},
    {"equivalencia_flecha", "proporcion", nullptr, &LP::quote_arrow, 0, Fixed::lit(1)},
    {"equivalencia_kg", "kg", &LP::quote_kg, nullptr, 1, Fixed::lit(100)},
    {"mesa_horquilla", "proporcion", nullptr, &LP::table_range, 0, Fixed::lit(0.9)},
    {"corto_plazo_dias", "dias", &LP::short_days, nullptr, 1, Fixed::lit(365)},
    {"ganado_escasez", "proporcion", nullptr, &LP::herd_scarce, 0, Fixed::lit(2)},
    {"lena_escasez_dias", "dias", &LP::wood_scarce_days, nullptr, 0, Fixed::lit(120)},
    {"racion_entera_dias", "dias", &LP::full_ration_days, nullptr, 1, Fixed::lit(60)},
    {"aviso_escasez_dias", "dias", &LP::scarce_warn_days, nullptr, 0, Fixed::lit(365)},
    {"simiente_subir_dias", "dias", &LP::seed_up_days, nullptr, 1, Fixed::lit(60)},
    {"comida_permanencia_dias", "dias", &LP::food_hold_days, nullptr, 1, Fixed::lit(30)},
    {"histeresis_max_dias", "dias", &LP::hysteresis_max_days, nullptr, 1, Fixed::lit(365)},
    {"prevision_holgura", "proporcion", nullptr, &LP::forecast_slack, 0, Fixed::lit(0.5)},
    {"historia_diaria_dias", "dias", &LP::daily_days, nullptr, 7, Fixed::lit(120)},
    {"historia_semanas", "semanas", &LP::weekly_weeks, nullptr, 4, Fixed::lit(260)},
};

// The categories of the larder (P1373): fixed codes, twin of LARDER_CATEGORIES
// in tools/validar_datos.py (a new one goes in both, at the end).
constexpr std::string_view kCategoryIds[] = {"comida", "simiente", "ganado", "lena", "obra", "herramientas",
                                             "sal", "tejidos", "ceramica", "metal", "oro"};

constexpr std::string_view kStepIds[kSteps] = {"mas_llevadero", "realista", "sin_ayudas"};

// floor(value * f) for non-negative values: larder_rules::times (one definition).
std::int64_t times(std::int64_t value, Fixed f) noexcept { return larder_rules::times(value, f); }

std::int64_t pow10(std::int32_t n) noexcept {
    std::int64_t p = 1;
    for (std::int32_t i = 0; i < n; ++i) p *= 10;
    return p;
}

std::int32_t digits_of(std::int64_t value) noexcept {
    std::int32_t d = 0;
    while (value > 0) {
        value /= 10;
        ++d;
    }
    return d;
}

FoodLedger minus(const FoodLedger& a, const FoodLedger& b) noexcept {
    FoodLedger d;
    d.initial = a.initial - b.initial;
    d.harvested = a.harvested - b.harvested;
    d.milk = a.milk - b.milk;
    d.meat = a.meat - b.meat;
    d.acorns_gathered = a.acorns_gathered - b.acorns_gathered;
    d.seed_to_food = a.seed_to_food - b.seed_to_food;
    d.eaten = a.eaten - b.eaten;
    d.eaten_acorns = a.eaten_acorns - b.eaten_acorns;
    d.eaten_seed = a.eaten_seed - b.eaten_seed;
    d.lost_storage = a.lost_storage - b.lost_storage;
    d.feasts = a.feasts - b.feasts;
    d.seed_from_food = a.seed_from_food - b.seed_from_food;
    d.departed = a.departed - b.departed;
    d.need = a.need - b.need;
    d.person_days = a.person_days - b.person_days;
    d.hunger_deaths = a.hunger_deaths - b.hunger_deaths;
    d.arrived = a.arrived - b.arrived;
    d.wild = a.wild - b.wild;
    return d;
}

// The window of a crop's seed light: from its harvest (included) to its sowing.
bool in_seed_window(const FoodParams& p, std::size_t crop, std::int32_t doy) noexcept {
    std::int32_t harvest = p.day_harvest_winter;
    std::int32_t sow = p.day_sow_winter;
    if (crop == food_code::kBean) {
        harvest = p.day_harvest_beans;
        sow = p.day_sow_beans;
    } else if (crop == food_code::kMillet || crop == food_code::kFoxtail) {
        harvest = p.day_harvest_millets;
        sow = p.day_sow_millets;
    }
    const std::int32_t span = (sow - harvest + kDaysPerYear) % kDaysPerYear;
    const std::int32_t d = (doy - harvest + kDaysPerYear) % kDaysPerYear;
    return d < span;
}

}  // namespace

// ------------------------------------------------------------------ data

LarderLoadResult larder_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "despensa") return fail("despensa: expected \"esquema\": \"despensa\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("despensa: missing \"registros\" array");
    LarderData data;
    std::array<bool, std::size(kLarderParameters)> seen{};
    std::array<bool, kSteps> steps{};
    bool months = false;
    std::uint64_t h = kLarderHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string kind = text_of(r.find("tipo"));
        const std::string where = "despensa: registros[" + std::to_string(i) + "] (" + id + ")";
        h = mix_text(h, id);
        if (kind == "parametro") {
            std::size_t slot = std::size(kLarderParameters);
            for (std::size_t p = 0; p < std::size(kLarderParameters); ++p) {
                if (kLarderParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kLarderParameters)) return fail(where + ": unknown parameter");
            if (seen[slot]) return fail(where + ": repeated parameter");
            seen[slot] = true;
            const ParamSlot& s = kLarderParameters[slot];
            if (text_of(r.find("unidad")) != s.unit) return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
            const json::Value* value = r.find("valor");
            if (s.whole != nullptr) {
                const std::optional<std::int64_t> n = value != nullptr ? value->as_int() : std::nullopt;
                if (!n || *n < s.lo || *n > s.hi.floor_int()) return fail(where + ": \"valor\" must be an integer in its range");
                data.params.*(s.whole) = static_cast<std::int32_t>(*n);
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            } else {
                const std::optional<Fixed> f = value != nullptr ? value->as_fixed() : std::nullopt;
                if (!f || *f < Fixed::from_int(s.lo) || *f > s.hi) return fail(where + ": \"valor\" must be a number in its range");
                data.params.*(s.fixed) = *f;
                h = hash_mix(h, static_cast<std::uint64_t>(f->raw()));
            }
        } else if (kind == "meses") {
            if (id != "meses_invierno_lena" || months) return fail(where + ": one \"meses\" record, meses_invierno_lena");
            months = true;
            const json::Value* list = r.find("meses");
            if (list == nullptr || !list->is_array() || list->size() == 0) return fail(where + ": \"meses\" must be a list of months 1-12");
            for (const json::Value& m : list->items()) {
                const std::optional<std::int64_t> n = m.as_int();
                if (!n || *n < 1 || *n > 12) return fail(where + ": \"meses\" must be a list of months 1-12");
                const auto bit = static_cast<std::uint16_t>(1U << (*n - 1));
                if ((data.wood_winter_months & bit) != 0) return fail(where + ": repeated month");
                data.wood_winter_months = static_cast<std::uint16_t>(data.wood_winter_months | bit);
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
        } else if (kind == "escalon") {
            std::size_t step = kSteps;
            for (std::size_t k = 0; k < kSteps; ++k) {
                if (kStepIds[k] == id) step = k;
            }
            if (step == kSteps || steps[step]) return fail(where + ": unknown or repeated step");
            steps[step] = true;
            LarderStep& s = data.steps[step];
            std::array<std::int32_t*, 3> ints = {&s.two_digits, &s.one_digit, &s.low};
            constexpr std::array<std::string_view, 3> kInts = {"dos_cifras", "una_cifra", "bajo"};
            for (std::size_t k = 0; k < ints.size(); ++k) {
                const json::Value* v = r.find(kInts[k]);
                const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
                if (!n || *n < 0 || *n > 101) return fail(where + ": \"" + std::string(kInts[k]) + "\" must be a trust 0-101");
                *ints[k] = static_cast<std::int32_t>(*n);
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
            std::array<Fixed*, 2> widths = {&s.width, &s.width_low};
            constexpr std::array<std::string_view, 2> kWidths = {"ancho", "ancho_bajo"};
            for (std::size_t k = 0; k < widths.size(); ++k) {
                const json::Value* v = r.find(kWidths[k]);
                const std::optional<Fixed> f = v != nullptr ? v->as_fixed() : std::nullopt;
                if (!f || *f <= Fixed::zero() || *f > Fixed::lit(0.9)) {
                    return fail(where + ": \"" + std::string(kWidths[k]) + "\" must be a number in (0, 0.9]");
                }
                *widths[k] = *f;
                h = hash_mix(h, static_cast<std::uint64_t>(f->raw()));
            }
            if (!(s.two_digits >= s.one_digit && s.one_digit >= s.low)) return fail(where + ": dos_cifras >= una_cifra >= bajo");
        } else if (kind == "categoria") {
            const json::Value* code = r.find("codigo");
            const std::optional<std::int64_t> n = code != nullptr ? code->as_int() : std::nullopt;
            if (!n || *n < 0 || *n >= static_cast<std::int64_t>(std::size(kCategoryIds)) ||
                kCategoryIds[static_cast<std::size_t>(*n)] != id) {
                return fail(where + ": \"codigo\" must be the fixed code of the category");
            }
            if (static_cast<std::size_t>(*n) != data.categories.size()) return fail(where + ": categories in the order of their codes");
            const json::Value* exists = r.find("existe");
            const std::string label = text_of(r.find("rotulo"));
            if (exists == nullptr || !exists->as_bool().has_value() || label.empty()) {
                return fail(where + ": \"rotulo\" (text) and \"existe\" (true or false) are required");
            }
            LarderCategory c;
            c.code = static_cast<std::uint8_t>(*n);
            c.id = id;
            c.label = label;
            c.exists = *exists->as_bool();
            h = mix_text(hash_mix(h, c.exists ? 1U : 0U), label);
            data.categories.push_back(std::move(c));
        } else {
            return fail(where + ": \"tipo\" must be parametro, meses, escalon or categoria");
        }
    }
    for (std::size_t p = 0; p < std::size(kLarderParameters); ++p) {
        if (!seen[p]) return fail("despensa: missing parameter " + std::string(kLarderParameters[p].id));
    }
    if (!months) return fail("despensa: missing meses_invierno_lena");
    for (std::size_t k = 0; k < kSteps; ++k) {
        if (!steps[k]) return fail("despensa: missing step " + std::string(kStepIds[k]));
    }
    const LarderParams& p = data.params;
    if (p.herd_red > p.herd_amber) return fail("despensa: ganado_rojo must be <= ganado_ambar");
    if (p.herd_scarce > p.herd_red) return fail("despensa: ganado_escasez must be <= ganado_rojo");
    if (data.categories.size() <= kCatWorks) return fail("despensa: the categories comida, simiente, ganado, lena and obra are required");
    for (std::size_t k = 0; k <= kCatWorks; ++k) {
        if (!data.categories[k].exists) return fail("despensa: the category " + data.categories[k].id + " exists in the core");
    }
    if (p.arrow_min_days > p.arrow_days || p.arrow_days > p.history_days) {
        return fail("despensa: flecha_minimo_dias <= flecha_dias <= historia_dias");
    }
    data.fingerprint = h;
    LarderLoadResult result;
    result.data = std::move(data);
    return result;
}

LarderLoadResult load_larder(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    LarderLoadResult result = larder_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ rules

namespace larder_rules {

std::int64_t round_digits(std::int64_t value, std::int32_t digits) noexcept {
    if (value <= 0 || digits <= 0) return value < 0 ? 0 : value;
    const std::int32_t d = digits_of(value);
    if (d <= digits) return value;
    const std::int64_t unit = pow10(d - digits);
    return (value + unit / 2) / unit * unit;
}

std::int64_t floor_one_digit(std::int64_t value) noexcept {
    if (value <= 0) return 0;
    const std::int64_t unit = pow10(digits_of(value) - 1);
    return value / unit * unit;
}

std::int64_t ceil_one_digit(std::int64_t value) noexcept {
    if (value <= 0) return 0;
    const std::int64_t unit = pow10(digits_of(value) - 1);
    return (value + unit - 1) / unit * unit;
}

void line_above(Seen& line, const Seen& amount) noexcept {
    const auto figure = [](std::uint8_t how) { return how == kExact || how == kTwoDigits || how == kOneDigit; };
    if (!figure(line.how) || !figure(amount.how) || line.value > amount.value) return;
    const std::int32_t digits = amount.how == kTwoDigits ? 2 : amount.how == kOneDigit ? 1 : 0;
    const std::int64_t unit = digits == 0 ? 1 : std::max<std::int64_t>(1, pow10(digits_of(amount.value) - digits));
    line.how = amount.how;
    line.value = amount.value + unit;
}

void line_in_order(Seen& line, const Seen& amount, bool passes) noexcept {
    const auto figure = [](std::uint8_t how) { return how == kExact || how == kTwoDigits || how == kOneDigit; };
    if (!figure(line.how) || !figure(amount.how)) return;
    if (!passes) {
        line_above(line, amount);
    } else if (line.value > amount.value) {
        line.how = amount.how;
        line.value = amount.value;
    }
}

std::uint8_t hint(std::uint8_t shown, std::uint8_t plain) noexcept {
    if (shown == kRed && plain != kRed && plain != kNoColour) return 1;
    if (shown == kAmber && plain == kGreen) return 2;
    return 0;
}

const char* hint_text(std::uint8_t h) noexcept { return h == 1 ? " (aún justo)" : h == 2 ? " (aún al margen)" : ""; }

Range see_range(const LarderData& data, std::size_t step, std::int64_t lo, std::int64_t hi, std::int32_t trust) noexcept {
    Range r;
    const LarderStep& s = data.steps[step];
    if (trust < s.one_digit) {
        // §16.3: with little trust the range opens a 35 % each side, and «?».
        r.lo = floor_one_digit(lo * 65 / 100);
        r.hi = ceil_one_digit(hi * 135 / 100);
        r.known_word = false;
    } else {
        // P1203: the low end down and the high end up, so that it holds the real one.
        r.lo = floor_one_digit(lo);
        r.hi = ceil_one_digit(hi);
    }
    r.single = r.lo == r.hi;
    return r;
}

Seen see_amount(const LarderData& data, std::size_t step, std::int64_t amount, std::int32_t trust, Fixed shift,
                std::int64_t almost_nothing) noexcept {
    Seen seen;
    amount = std::max<std::int64_t>(0, amount);
    const LarderStep& s = data.steps[std::min(step, kSteps - 1)];
    if (amount < almost_nothing) {
        seen.how = kAlmostNothing;
        seen.value = amount;
        seen.lo = 0;
        seen.hi = almost_nothing;
        return seen;
    }
    if (trust >= s.two_digits) {
        seen.how = kTwoDigits;
        seen.value = round_digits(amount, 2);
        return seen;
    }
    if (trust >= s.one_digit) {
        seen.how = kOneDigit;
        seen.value = round_digits(amount, 1);
        return seen;
    }
    seen.how = kRange;
    const Fixed width = trust < s.low ? s.width_low : s.width;
    const Fixed move = data.params.range_shift * shift;  // in [-shift, +shift)
    std::int64_t centre = amount;
    if (move > Fixed::zero()) centre = amount + times(amount, move);
    if (move < Fixed::zero()) centre = amount - times(amount, Fixed::zero() - move);
    seen.lo = floor_one_digit(centre - times(centre, width));
    seen.hi = ceil_one_digit(centre + times(centre, width));
    // The range always holds the real amount (§15.4).
    if (seen.lo > amount) seen.lo = floor_one_digit(amount);
    if (seen.hi < amount) seen.hi = ceil_one_digit(amount);
    seen.value = seen.shown();
    return seen;
}

Seen see_heads(const LarderData& data, std::size_t step, std::int64_t heads, std::int32_t trust) noexcept {
    Seen seen;
    heads = std::max<std::int64_t>(0, heads);
    const LarderStep& s = data.steps[std::min(step, kSteps - 1)];
    if (trust >= s.one_digit) {
        seen.how = kExact;
        seen.value = heads;
        return seen;
    }
    seen.how = kRange;
    if (heads < 5) {
        seen.lo = std::max<std::int64_t>(0, heads - 1);
        seen.hi = heads + 1;
    } else {
        seen.lo = heads * 7 / 10;
        seen.hi = (heads * 13 + 9) / 10;
    }
    seen.value = seen.shown();
    return seen;
}

std::uint8_t seen_colour(Seen& seen, std::int64_t just, std::int64_t margin, std::uint8_t previous,
                         Fixed hysteresis) noexcept {
    seen.known_colour = true;
    if (seen.how == kRange) {
        if (seen.hi < just) return kRed;
        if (seen.lo > margin) return kGreen;
        seen.known_colour = false;
        return kAmber;
    }
    return colour(seen.how == kAlmostNothing ? 0 : seen.value, just, margin, previous, hysteresis);
}

std::uint8_t seen_state(Seen& seen, const Lines& lines, std::uint8_t previous, Fixed hysteresis) noexcept {
    if (seen.how == kRange) {
        const std::uint8_t lo = state(seen.lo, lines, kNoState, hysteresis);
        const std::uint8_t hi = state(seen.hi, lines, kNoState, hysteresis);
        seen.known_colour = lo == hi;
        return state(seen.shown(), lines, kNoState, hysteresis);
    }
    seen.known_colour = true;
    return state(seen.how == kAlmostNothing ? 0 : seen.value, lines, previous, hysteresis);
}

}  // namespace larder_rules

// ------------------------------------------------------------------ system

LarderSystem::LarderSystem(LarderData data, const FoodSystem* food, const ZonesSystem* zones,
                           const ConstructionSystem* construction, const AssemblySystem* assembly)
    : data_(std::move(data)), food_(food), zones_(zones), construction_(construction), assembly_(assembly) {
    const auto per_mille = [](Fixed f) { return (f * Fixed::from_int(1000)).floor_int(); };
    const LarderParams& lp = data_.params;
    k_.herd_red = per_mille(lp.herd_red);
    k_.herd_amber = per_mille(lp.herd_amber);
    if (food_ == nullptr) return;
    const FoodData& fd = food_->data();
    for (std::size_t c = 0; c < food_code::kCrops; ++c) k_.seed_g_per_ha[c] = fd.seed_kg_per_ha(c) * Fixed::from_int(1000);
    k_.kcal_per_g = fd.params.kcal_per_kg / Fixed::from_int(1000);
    k_.hunger_pct = (fd.params.hunger_threshold * Fixed::from_int(100)).floor_int();
    k_.herd_lines = {{per_mille(lp.herd_scarce), k_.herd_red, k_.herd_amber, per_mille(fd.params.herd_spare)}};
}

void LarderSystem::enable(SettlementId settlement) {
    if (enabled_for(settlement)) return;
    Castro c;
    c.view.id = settlement;
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), settlement,
                                     [](const Castro& a, SettlementId s) { return a.view.id < s; });
    castros_.insert(it, std::move(c));
}

bool LarderSystem::enabled_for(SettlementId settlement) const noexcept { return find(settlement) != nullptr; }

const LarderSystem::Castro* LarderSystem::find(SettlementId settlement) const noexcept {
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), settlement,
                                     [](const Castro& a, SettlementId s) { return a.view.id < s; });
    return it != castros_.end() && it->view.id == settlement ? &*it : nullptr;
}

void LarderSystem::on_day(World& world) { observe(world); }

void LarderSystem::observe(const World& world) {
    if (food_ == nullptr) return;
    for (Castro& c : castros_) {
        if (c.view.day == world.days_elapsed() || !food_->enabled_for(c.view.id)) continue;
        process(world, c);
        // E3b: what is usually given, at the end of each trade day (and the
        // first day after switching on or loading).
        const FoodParams& fp = food_->data().params;
        if (world.days_elapsed() % 7 == fp.trade_weekday || c.table.day < 0) quote(world, c);
        record(c, world.days_elapsed());  // D2: after the table, which the castro's point keeps
    }
}

std::int64_t LarderPoint::food() const noexcept {
    std::int64_t total = acorns;
    for (const std::int64_t v : classes) total += v;
    return total;
}

void LarderSystem::record(Castro& castro, std::int64_t today) {
    const LarderParams& lp = data_.params;
    const auto daily_cap = static_cast<std::size_t>(lp.daily_days);
    const auto weekly_cap = static_cast<std::size_t>(lp.weekly_weeks);
    const bool week = today % 7 == 0;
    std::vector<LarderLine>& lines = castro.lines;
    const std::vector<LarderHouse>& houses = castro.houses;
    // The lines that go on from yesterday.
    std::vector<std::size_t>& open = scratch_open_;  // scratch, kept to spare the allocations
    open.clear();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].alive && lines[i].last == today - 1) open.push_back(i);
        else lines[i].alive = false;
    }
    constexpr std::size_t kFree = SIZE_MAX;
    std::vector<std::size_t>& line_of_house = scratch_line_;
    line_of_house.assign(houses.size(), kFree);
    std::vector<std::uint8_t>& taken = scratch_taken_;
    taken.assign(open.size(), 0);
    // Most days: the same house with the same people.
    for (std::size_t h = 0; h < houses.size(); ++h) {
        for (std::size_t k = 0; k < open.size(); ++k) {
            const LarderLine& l = lines[open[k]];
            if (!taken[k] && l.house == houses[h].house && l.members == houses[h].members) {
                line_of_house[h] = open[k];
                taken[k] = 1;
                break;
            }
        }
    }
    const auto overlap = [](const std::vector<PersonId>& a, const std::vector<PersonId>& b) {
        std::size_t n = 0;
        for (auto i = a.begin(), j = b.begin(); i != a.end() && j != b.end();) {
            if (*i < *j) ++i;
            else if (*j < *i) ++j;
            else {
                ++n;
                ++i;
                ++j;
            }
        }
        return n;
    };
    // The rest: the most people of a line kept (ties: the older line, then the lower house).
    for (;;) {
        std::size_t best = 0;
        std::size_t best_k = kFree;
        std::size_t best_h = kFree;
        for (std::size_t k = 0; k < open.size(); ++k) {
            if (taken[k]) continue;
            for (std::size_t h = 0; h < houses.size(); ++h) {
                if (line_of_house[h] != kFree) continue;
                const std::size_t n = overlap(lines[open[k]].members, houses[h].members);
                if (n > best) {
                    best = n;
                    best_k = k;
                    best_h = h;
                }
            }
        }
        if (best_k == kFree) break;
        line_of_house[best_h] = open[best_k];
        taken[best_k] = 1;
    }
    for (std::size_t k = 0; k < open.size(); ++k) {
        if (!taken[k]) lines[open[k]].alive = false;
    }
    // A house that goes on with no line starts one, from the line that held most of its people.
    for (std::size_t h = 0; h < houses.size(); ++h) {
        if (line_of_house[h] != kFree) continue;
        LarderLine fresh;
        fresh.id = castro.next_line++;
        std::size_t best = 0;
        for (const std::size_t i : open) {
            const std::size_t n = overlap(lines[i].members, houses[h].members);
            if (n > best) {
                best = n;
                fresh.parent = lines[i].id;
            }
        }
        fresh.from = today;
        fresh.daily.reset(daily_cap);
        fresh.weekly.reset(weekly_cap);
        line_of_house[h] = lines.size();
        lines.push_back(std::move(fresh));
    }
    const std::span<const FoodSystem::Harvested> harvested = food_->harvested_today();
    for (std::size_t h = 0; h < houses.size(); ++h) {
        const LarderHouse& v = houses[h];
        LarderLine& l = lines[line_of_house[h]];
        l.house = v.house;
        if (l.members != v.members) l.members = v.members;
        l.last = today;
        l.alive = true;
        LarderPoint p;
        p.day = today;
        p.people = static_cast<std::int32_t>(v.members.size());
        constexpr std::int64_t kK = LarderPoint::kKcal;
        p.need_day = v.need_day / kK;
        for (std::size_t k = 0; k < food_code::kClasses; ++k) p.classes[k] = v.classes[k] / kK;
        p.acorns = v.acorns / kK;
        p.reserve = v.reserve / kK;
        p.seed_g = v.seed_g;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) p.heads_256[k] = v.heads[k].raw() >> 24;
        p.state = v.state;
        for (std::size_t i = 0; i < p.food_lines.at.size(); ++i) {
            const std::int64_t line = v.lines[kFood].at[i];
            p.food_lines.at[i] = line == larder_rules::kNoLine ? line : line / kK;
        }
        for (std::size_t c = 0; c < food_code::kCrops; ++c) {
            if (((static_cast<unsigned>(v.seed_window) >> c) & 1U) != 0) p.seed_just_g[c] = v.seed_just_g[c];
        }
        p.seed_covered = v.seed_covered;
        for (const FoodSystem::Harvested& hv : harvested) p.harvest = p.harvest || hv.house == v.house;
        l.daily.push(p);
        if (week) l.weekly.push(p);
    }
    // An ended line is kept while its last day is within the weekly history.
    const std::int64_t keep = static_cast<std::int64_t>(lp.weekly_weeks) * 7;
    std::erase_if(lines, [&](const LarderLine& l) { return !l.alive && l.last + keep < today; });
    // The castro's point.
    const LarderCastro& view = castro.view;
    LarderCastroHistory& hist = castro.history;
    if (hist.daily.capacity() != daily_cap) hist.daily.reset(daily_cap);
    if (hist.weekly.capacity() != weekly_cap) hist.weekly.reset(weekly_cap);
    LarderCastroPoint c;
    c.day = today;
    c.wood_days = view.wood_days;
    c.wood_state = view.wood_state;
    c.stone = view.stone;
    c.stone_just = view.stone_just;
    c.stone_margin = view.stone_margin;
    c.stone_state = view.stone_state;
    c.state = view.state;
    c.food = view.food;
    c.food_lines = view.lines[kFood];
    if (const FoodLedger* ledger = food_->ledger(view.id); ledger != nullptr) c.ledger = *ledger;
    if (castro.table.day >= 0) {
        c.quote_ref = castro.table.ref;
        for (std::size_t g = 0; g < trade_good::kGoods; ++g) {
            const LarderQuote& q = castro.table.quotes[g];
            if (!q.known) continue;
            c.quoted = static_cast<std::uint16_t>(c.quoted | (1U << g));
            c.rate[g] = q.rate;
        }
    }
    hist.daily.push(c);
    if (week) hist.weekly.push(c);
}

std::span<const LarderLine> LarderSystem::lines(SettlementId settlement) const noexcept {
    const Castro* c = find(settlement);
    return c != nullptr ? std::span<const LarderLine>(c->lines) : std::span<const LarderLine>{};
}

const LarderLine* LarderSystem::line_of(SettlementId settlement, PersonId house) const noexcept {
    const Castro* c = find(settlement);
    if (c == nullptr) return nullptr;
    for (const LarderLine& l : c->lines) {
        if (l.alive && l.house == house && l.last == c->view.day) return &l;
    }
    return nullptr;
}

LarderSystem::Heard LarderSystem::heard(const World& world, SettlementId settlement, PersonId house) const {
    using namespace larder_code;
    Heard out;
    const LarderLine* line = line_of(settlement, house);
    if (line == nullptr || food_ == nullptr || line->daily.empty()) return out;
    const std::int32_t weekday = food_->data().params.trade_weekday;
    const LarderPoint* at = nullptr;
    for (std::size_t i = line->daily.size(); i-- > 0;) {
        const LarderPoint& pt = line->daily[i];
        if (pt.day >= 0 && pt.day % 7 == weekday) {
            at = &pt;
            break;
        }
    }
    if (at == nullptr) return out;
    out.day = at->day;
    // P1761: the seed of a crop is heard lacking only as the barter lacks it that day (one
    // definition, trade_rules::seed_short in FoodSystem::seed_ask_until): its seed and the grain
    // of that crop below lo justo with its margin, within pedir_simiente_dias of the sowing.
    const std::int64_t back = std::max<std::int64_t>(0, world.days_elapsed() - at->day) % kDaysPerYear;
    const auto at_doy = static_cast<std::int32_t>((world.date().day_of_year - back + kDaysPerYear) % kDaysPerYear);
    const auto seed_lacks = [&](std::uint8_t c) {
        // P1772: and never once its sowing has come since (sown, nothing is lacking any more).
        if (food_->seed_ask_until(c, at_doy) < 0 || food_->seed_ask_until(c, world.date().day_of_year) < 0) return false;
        const std::int64_t keep = trade_rules::mul_q32(trade_rules::seed_keep_g(at->seed_just_g[c], data_.params.seed_margin),
                                                       k_.kcal_per_g.raw());
        const std::int64_t seed = trade_rules::mul_q32(at->seed_g[c], k_.kcal_per_g.raw());
        return trade_rules::seed_short(trade_rules::seed_held(seed, at->classes[c] * LarderPoint::kKcal), keep);
    };
    // Spare: the food first (as the crop it holds most of), then the species.
    if (at->state[kFood] == kSpare) {
        std::uint8_t most = 0;
        for (std::uint8_t c = 1; c < food_code::kCrops; ++c) most = at->classes[c] > at->classes[most] ? c : most;
        out.spare.push_back(HeardThing{most, false});
    }
    for (std::size_t k = 0; k < food_code::kSpecies && out.spare.size() < 2; ++k) {
        if (at->state[kHerdFirst + k] == kSpare) out.spare.push_back(HeardThing{trade_good::of_species(k), false});
    }
    // Lacking: escasez before justo por ahora; in each, the food, the species, the seed.
    for (const std::uint8_t st : {kScarce, kTight}) {
        if (at->state[kFood] == st && out.lack.size() < 2) out.lack.push_back(HeardThing{trade_good::kGrain, false});
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            if (at->state[kHerdFirst + k] == st && out.lack.size() < 2) out.lack.push_back(HeardThing{trade_good::of_species(k), false});
        }
        for (std::uint8_t c = 0; c < food_code::kCrops; ++c) {
            if (at->state[kSeedFirst + c] == st && out.lack.size() < 2 && seed_lacks(c)) out.lack.push_back(HeardThing{c, true});
        }
    }
    return out;
}

const LarderCastroHistory* LarderSystem::history(SettlementId settlement) const noexcept {
    const Castro* c = find(settlement);
    return c != nullptr ? &c->history : nullptr;
}

const LarderTradeTable* LarderSystem::trade_table(SettlementId settlement) const noexcept {
    const Castro* c = find(settlement);
    return c != nullptr && c->table.day >= 0 ? &c->table : nullptr;
}

std::int64_t LarderSystem::quote_unit_kcal(std::uint8_t good) const noexcept {
    return trade_good::is_food(good) ? kcal_per_kg(good) * data_.params.quote_kg : 0;
}

// What is usually given (§17.6, P1129): for each good and the grain the castro
// has most of, the houses that may give it (offer) and those short of it
// (demand), each with its rate by its own aprecio (the food's, one
// definition); the midpoint of the two medians. Once a trade day: the houses
// of the castro and the trades of the last equivalencia_semanas weeks.
void LarderSystem::quote(const World& world, Castro& castro) {
    const SettlementId sid = castro.view.id;
    std::array<std::int64_t, food_code::kClasses> unit{};
    for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) unit[g] = quote_unit_kcal(g);
    const std::vector<TradeAppraisal> houses = food_->trade_appraisals(world, sid, unit,
                                                                           scratch_processed_ ? std::span<const HouseFood>(scratch_food_)
                                                                                              : std::span<const HouseFood>());
    if (houses.empty()) return;
    const std::int64_t today = world.days_elapsed();
    LarderTradeTable table;
    table.day = today;
    // The reference: the grain (0-3) the castro has most of, in kilos.
    std::array<std::int64_t, food_code::kCrops> grain{};
    for (const TradeAppraisal& a : houses) {
        for (std::size_t c = 0; c < food_code::kCrops; ++c) grain[c] += a.amount[c];
    }
    const auto ref_of = [&](std::uint8_t good) {
        std::uint8_t best = trade_good::kNone;
        for (std::uint8_t c = 0; c <= trade_good::kFoxtail; ++c) {
            if (c == good) continue;
            const std::int64_t kg = kg_of_class(c, grain[c]);
            if (best == trade_good::kNone || kg > kg_of_class(best, grain[best])) best = c;
        }
        return best;
    };
    table.ref = ref_of(trade_good::kNone);
    // The thing most traded for each good in the last weeks (events 100 of the castro).
    std::array<std::array<std::int32_t, trade_good::kGoods>, trade_good::kGoods> traded{};
    const std::span<const Person> all = world.people().all();
    const std::int64_t from = std::max<std::int64_t>(0, today - 7 * static_cast<std::int64_t>(data_.params.quote_weeks) + 1);
    for (const Event& e : world.events().between(from, today)) {
        if (e.kind != event_kind::kTrade || e.subject < 1 || e.subject > all.size() || all[e.subject - 1].home != sid) continue;
        const std::uint8_t a = trade_value::gave_good(e.value);
        const std::uint8_t b = trade_value::got_good(e.value);
        if (a >= trade_good::kGoods || b >= trade_good::kGoods) continue;
        ++traded[a][b];
        ++traded[b][a];
    }
    std::vector<std::int64_t> offer, demand, everyone;
    // The rate of every house for (good, other): offer and demand as §17.6.
    const auto rates = [&](std::uint8_t good, std::uint8_t other, LarderQuote* q) {
        offer.clear();
        demand.clear();
        everyone.clear();
        for (const TradeAppraisal& a : houses) {
            const bool gives = ((a.spare >> good) & 1U) != 0;
            const bool short_of = ((a.short_of >> good) & 1U) != 0;
            const std::int64_t asks = trade_rules::rate_x1000(a.give[good], a.get[other]);  // to give it
            const std::int64_t pays = trade_rules::rate_x1000(a.get[good], a.give[other]);  // to get it
            if (gives && asks > 0) offer.push_back(asks);
            if (short_of && pays > 0) demand.push_back(pays);
            const std::int64_t r = short_of ? pays : asks;
            if (r > 0) everyone.push_back(r);
        }
        if (q != nullptr) {
            q->offer = static_cast<std::int32_t>(offer.size());
            q->demand = static_cast<std::int32_t>(demand.size());
        }
        const std::int64_t om = trade_rules::median(offer);
        const std::int64_t dm = trade_rules::median(demand);
        if (q != nullptr) {
            q->offer_median = om;
            q->demand_median = dm;
        }
        return trade_rules::usual_rate(om, dm, trade_rules::median(everyone));
    };
    const auto kcal_of_rate = [&](std::uint8_t other, std::int64_t rate) {
        return trade_good::is_food(other) ? food_classes::mul_div(rate, quote_unit_kcal(other), 1000) : 0;
    };
    const bool harvest = castro.table_harvest >= 0 && castro.view.harvest_day != castro.table_harvest;
    for (std::uint8_t g = 0; g < trade_good::kGoods; ++g) {
        if (g == trade_good::kMeat) continue;
        LarderQuote& q = table.quotes[g];
        q.good = g;
        for (const TradeAppraisal& a : houses) {
            const bool holds = trade_good::is_head(g) ? a.amount[g] >= Fixed::kOneRaw : kg_of_class(g, a.amount[g]) >= 1;
            q.holders += holds ? 1 : 0;
            q.seed_demand += ((a.seed_short >> g) & 1U) != 0 ? 1 : 0;
        }
        q.ref = g == table.ref ? ref_of(g) : table.ref;
        if (q.holders < 2 || q.ref == trade_good::kNone) continue;
        q.rate = rates(g, q.ref, &q);
        q.rate_kcal = kcal_of_rate(q.ref, q.rate);
        q.known = q.rate > 0;
        // The thing most traded for it (not the reference itself).
        std::int32_t most = 0;
        for (std::uint8_t o = 0; o < trade_good::kGoods; ++o) {
            if (o == g || o == q.ref || traded[g][o] <= most) continue;
            most = traded[g][o];
            q.also = o;
        }
        if (q.also != trade_good::kNone) q.also_rate = rates(g, q.also, nullptr);
        if (q.also_rate <= 0) q.also = trade_good::kNone;
        // The arrow against the table of the trade day before (in kcal of grain).
        const LarderQuote& before = castro.table.quotes[g];
        if (castro.table.day >= 0 && before.known && q.known) {
            q.arrow_known = true;
            q.arrow = trade_rules::arrow(q.rate_kcal, before.rate_kcal, data_.params.quote_arrow);
            // P1683: never against the figure said (the same reference grain): if it changed, the
            // arrow goes its way, even below equivalencia_flecha.
            if (before.ref == q.ref) {
                const bool food_good = trade_good::is_food(g);
                const bool head_ref = trade_good::is_head(q.ref);
                const std::int64_t now = larder_rules::said_rate(food_good, head_ref, q.rate, data_.params.quote_kg);
                const std::int64_t was = larder_rules::said_rate(food_good, head_ref, before.rate, data_.params.quote_kg);
                if (now >= 0 && was >= 0 && now != was) q.arrow = static_cast<std::int8_t>(now > was ? 1 : -1);
            }
            if (q.arrow != 0) {
                std::int64_t grain_now = 0, grain_before = 0;
                for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                    grain_now += grain[c];
                    grain_before += castro.table_grain[c];
                }
                // The reason that moves it (P1129): the harvest; more houses
                // short of it (dearer); the grain scarcer (a head buys less grain).
                if (harvest) q.why = larder_code::kWhyHarvest;
                else if (q.demand > before.demand && q.arrow > 0) q.why = larder_code::kWhyShort;
                else if (grain_now < grain_before && trade_good::is_head(g) && q.arrow < 0) q.why = larder_code::kWhyGrainScarce;
            }
        }
    }
    castro.previous_table = castro.table;
    castro.table = table;
    castro.table_harvest = castro.view.harvest_day;
    castro.table_grain = grain;
}

std::span<const LarderHouse> LarderSystem::houses(SettlementId settlement) const noexcept {
    const Castro* c = find(settlement);
    return c != nullptr ? std::span<const LarderHouse>(c->houses) : std::span<const LarderHouse>();
}

const LarderHouse* LarderSystem::house(SettlementId settlement, PersonId id) const noexcept {
    for (const LarderHouse& h : houses(settlement)) {
        if (h.house == id) return &h;
    }
    return nullptr;
}

LarderSystem::Timeline LarderSystem::timeline(SettlementId settlement, PersonId id) const {
    Timeline out;
    const Castro* c = find(settlement);
    if (c == nullptr) return out;
    const auto it = std::lower_bound(c->memory.begin(), c->memory.end(), id,
                                     [](const Memory& a, PersonId h) { return a.house < h; });
    if (it == c->memory.end() || it->house != id || it->last < 0 || it->food.empty()) return out;
    const Memory& m = *it;
    const auto history = static_cast<std::int64_t>(m.food.size());
    const auto at = [&](std::int64_t day) { return static_cast<std::size_t>(day % history); };
    const std::int64_t span = std::min<std::int64_t>(m.last - m.since, history - 1);
    for (std::int64_t d = m.last - span + 1; d <= m.last; ++d) {
        if (m.harvest[at(d)] != 0) out.harvest_in += m.food[at(d)] - m.food[at(d - 1)];
    }
    for (std::int64_t w = span / 7; w >= 0; --w) out.weeks.push_back(m.food[at(m.last - 7 * w)]);
    return out;
}

std::vector<LarderSystem::DailyFood> LarderSystem::daily(SettlementId settlement, PersonId id) const {
    std::vector<DailyFood> out;
    const Castro* c = find(settlement);
    if (c == nullptr) return out;
    const auto it = std::lower_bound(c->memory.begin(), c->memory.end(), id,
                                     [](const Memory& a, PersonId h) { return a.house < h; });
    if (it == c->memory.end() || it->house != id || it->last < 0 || it->food.empty()) return out;
    const Memory& m = *it;
    const auto history = static_cast<std::int64_t>(m.food.size());
    const std::int64_t span = std::min<std::int64_t>(m.last - m.since, history - 1);
    for (std::int64_t d = m.last - span; d <= m.last; ++d) {
        const auto at = static_cast<std::size_t>(d % history);
        out.push_back(DailyFood{d, m.food[at], m.harvest[at] != 0});
    }
    return out;
}

const LarderCastro* LarderSystem::castro(SettlementId settlement) const noexcept {
    const Castro* c = find(settlement);
    return c != nullptr && c->view.day >= 0 ? &c->view : nullptr;
}

std::vector<LarderWarning> LarderSystem::warnings(SettlementId settlement, std::int64_t from, std::int64_t to) const {
    std::vector<LarderWarning> out;
    const Castro* c = find(settlement);
    if (c == nullptr) return out;
    for (const LarderWarning& w : c->warnings) {
        if (w.day >= from && w.day <= to) out.push_back(w);
    }
    return out;
}

std::vector<std::pair<PersonId, std::int32_t>> LarderSystem::trusts(const World& world) const {
    std::vector<std::pair<PersonId, std::int32_t>> out;
    if (assembly_ == nullptr) return out;
    for (const AssemblyHouse& h : assembly_->houses(world, world.days_elapsed())) out.emplace_back(h.house, std::clamp(h.trust, 0, 100));
    std::sort(out.begin(), out.end());
    return out;
}

Fixed LarderSystem::range_draw(const World& world, PersonId house) const noexcept {
    const auto week = static_cast<std::uint64_t>(world.days_elapsed() / 7);
    Rng rng = world.stream(hash_mix(hash_mix(kStreamTag, house), week));
    return rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
}

std::int64_t larder_rules::class_kcal_per_kg(const LarderParams& p, const FoodData& food, std::size_t food_class) noexcept {
    switch (food_class) {
        case food_code::kSpelt: return p.kcal_kg_spelt;
        case food_code::kBarley: return p.kcal_kg_barley;
        case food_code::kMillet: return p.kcal_kg_millet;
        case food_code::kFoxtail: return p.kcal_kg_foxtail;
        case food_code::kBean: return p.kcal_kg_bean;
        case food_code::kClassMeat: {
            // The mean of kcal_por_kg_carne of the species (one source: comida.json).
            Fixed sum;
            for (const SpeciesFood& sp : food.species) sum += sp.kcal_per_kg_meat;
            return (sum / Fixed::from_int(static_cast<std::int32_t>(food_code::kSpecies))).floor_int();
        }
        default: return 0;  // milk and the wild food are shown in days of the house
    }
}

std::int64_t LarderSystem::kcal_per_kg(std::size_t food_class) const noexcept {
    if (food_ != nullptr) return larder_rules::class_kcal_per_kg(data_.params, food_->data(), food_class);
    return food_class == food_code::kClassMeat ? 0 : larder_rules::class_kcal_per_kg(data_.params, FoodData{}, food_class);
}

std::int64_t LarderSystem::kg_of_class(std::size_t food_class, std::int64_t kcal) const noexcept {
    const std::int64_t per = kcal_per_kg(food_class);
    return per > 0 ? kcal / per : 0;
}

std::int64_t LarderSystem::class_grams(const LarderHouse& house, std::size_t food_class) const noexcept {
    const std::int64_t per = kcal_per_kg(food_class);
    return per > 0 && house.classes[food_class] > 0 ? house.classes[food_class] * 1000 / per : 0;
}

std::int64_t LarderSystem::class_kg(const LarderHouse& house, std::size_t food_class) const noexcept {
    return (class_grams(house, food_class) + 500) / 1000;
}

std::int64_t LarderSystem::grain_kg(const LarderHouse& house) const noexcept {
    std::int64_t grams = 0;
    for (std::size_t c = 0; c <= food_code::kClassMeat; ++c) grams += class_grams(house, c);
    return (grams + 500) / 1000;
}

namespace {
// The grams and kcal of «Comida» (P1537: grain, beans, meat and the acorns).
std::pair<std::int64_t, std::int64_t> comida_grams_kcal(const LarderSystem& l, const LarderHouse& house) {
    std::int64_t grams = 0;
    std::int64_t kcal = 0;
    for (std::size_t c = 0; c <= food_code::kClassMeat; ++c) {
        grams += l.class_grams(house, c);
        kcal += std::max<std::int64_t>(0, house.classes[c]);
    }
    if (house.acorns > 0 && l.data().params.kcal_kg_acorn > 0) {
        grams += house.acorns * 1000 / l.data().params.kcal_kg_acorn;
        kcal += house.acorns;
    }
    return {grams, kcal};
}
}  // namespace

std::int64_t LarderSystem::food_kg(const LarderHouse& house) const noexcept {
    return (comida_grams_kcal(*this, house).first + 500) / 1000;
}

std::int64_t LarderSystem::real_kg(const LarderHouse& house, std::int64_t kcal) const noexcept {
    if (kcal <= 0) return 0;
    const auto [grams, food_kcal] = comida_grams_kcal(*this, house);
    if (grams <= 0 || food_kcal <= 0) return kg_of(kcal + (food_ != nullptr ? food_->data().params.kcal_per_kg.floor_int() / 2 : 0));
    return (food_classes::mul_div(kcal, grams, food_kcal) + 500) / 1000;
}

// What covers lo justo outside «Comida»: the milk and the wild food in the
// house (shown in days, not in kilos); the acorns are in «Comida» (P1537).
std::int64_t LarderSystem::outside_comida(const LarderHouse& house) const noexcept {
    return std::max<std::int64_t>(0, house.classes[food_code::kClassMilk]) + std::max<std::int64_t>(0, house.classes[food_code::kClassWild]);
}

std::int64_t LarderSystem::just_kg(const LarderHouse& house) const noexcept {
    return real_kg(house, house.food_just - outside_comida(house));
}

std::int64_t LarderSystem::margin_kg(const LarderHouse& house) const noexcept {
    return real_kg(house, house.food_margin - outside_comida(house));
}

larder_rules::Lines LarderSystem::food_lines_kg(const LarderHouse& house) const noexcept {
    const std::int64_t outside = outside_comida(house);
    return {{house.ration_short ? larder_rules::kNoLine : real_kg(house, house.food_short - outside), just_kg(house), margin_kg(house),
             real_kg(house, house.food_spare - outside)}};
}

LarderSystem::SaidFood LarderSystem::said_food(const World& world, const LarderHouse& house, std::int32_t trust, bool exact) const {
    using namespace larder_code;
    const LarderParams& p = data_.params;
    const Fixed shift = range_draw(world, house.house);
    const auto see = [&](std::int64_t kg, std::int64_t almost) {
        Seen s = larder_rules::see_amount(data_, kRealistic, kg, trust, shift, almost);
        if (exact) {
            s.how = kg < almost ? kAlmostNothing : kExact;
            s.value = kg;
        }
        return s;
    };
    SaidFood out;
    out.amount = see(food_kg(house), p.almost_nothing_kg);
    const larder_rules::Lines exact_lines = food_lines_kg(house);
    // The exact state without hysteresis says which rayas the amount reaches;
    // a word held above it (P1404, a state that does not go back within
    // comida_permanencia_dias) also reaches its own: the figures said adjust
    // so as never to contradict the word (§2.5).
    const std::uint8_t plain = std::max(larder_rules::state(house.food, house.lines[kFood], kNoState, p.hysteresis),
                                        house.state[kFood]);
    for (std::size_t i = 0; i < out.lines.size(); ++i) {
        if (exact_lines.at[i] == larder_rules::kNoLine) {
            out.lines[i].value = larder_rules::kNoLine;
            continue;
        }
        out.lines[i] = see(std::max<std::int64_t>(0, exact_lines.at[i]), 0);
        larder_rules::line_in_order(out.lines[i], out.amount, plain >= kScarce + 1 + i);
    }
    Seen old = out.amount;
    out.old_state = larder_rules::seen_state(old, exact_lines, house.previous_state[kFood], p.hysteresis);
    if (exact || house.food_held) out.old_state = house.state[kFood];
    if (out.amount.how == kRange) {
        out.state = larder_rules::seen_state(out.amount, exact_lines, house.previous_state[kFood], p.hysteresis);
        return out;
    }
    out.amount.known_colour = true;
    out.state = house.state[kFood];
    if (out.amount.how != kAlmostNothing) {
        larder_rules::Lines said{};
        for (std::size_t i = 0; i < said.at.size(); ++i) said.at[i] = out.lines[i].value;
        out.said = larder_rules::state(out.amount.value, said, kNoState, p.hysteresis);
        out.still = out.said > out.state;
    }
    return out;
}

std::int64_t LarderSystem::kg_of_acorns(std::int64_t kcal) const noexcept {
    return data_.params.kcal_kg_acorn > 0 ? kcal / data_.params.kcal_kg_acorn : 0;
}

std::int64_t LarderSystem::kg_of(std::int64_t kcal) const noexcept {
    const std::int64_t per = food_ != nullptr ? food_->data().params.kcal_per_kg.floor_int() : 0;
    return per > 0 ? kcal / per : 0;
}

void LarderSystem::warn(Castro& castro, Memory& memory, std::size_t thing, std::uint8_t colour, std::int64_t today,
                        PersonId house) {
    if (colour == kRed) {
        memory.out_since[thing] = -1;
        if (memory.warned[thing]) return;
        memory.warned[thing] = true;
        LarderWarning w;
        w.day = today;
        w.house = house;
        w.kind = thing == kFood ? kWarnFood : kWarnSeed;
        w.crop = thing == kFood ? 0 : static_cast<std::uint8_t>(thing - kSeedFirst);
        w.crops = static_cast<std::uint8_t>(thing == kFood ? 0U : 1U << w.crop);
        castro.warnings.push_back(w);
        return;
    }
    if (!memory.warned[thing]) return;
    if (memory.out_since[thing] < 0) memory.out_since[thing] = today;
    if (today - memory.out_since[thing] >= data_.params.warn_days) memory.warned[thing] = false;
}

void LarderSystem::process(const World& world, Castro& castro) {
    const LarderParams& lp = data_.params;
    const FoodParams& fp = food_->data().params;
    const SettlementId sid = castro.view.id;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    const auto history = static_cast<std::size_t>(lp.history_days);
    const std::int64_t harvest_day = food_->next_harvest_day(world, today);
    const std::int64_t days_to_harvest = harvest_day - today;
    const std::optional<std::array<std::int64_t, 3>> n106 = food_->norm_in_force(order_kind::kHarvestStore, sid, today);
    const std::optional<std::array<std::int64_t, 3>> n108 = food_->norm_in_force(order_kind::kAcornStore, sid, today);
    const std::array<Fixed, food_code::kSpecies> level = food_->herd_level(sid);
    const std::span<const FoodSystem::Harvested> harvested = food_->harvested_today();
    const Fixed outside = Fixed::one() - lp.outside_share;
    bool house_warned = false;
    // E2b: the days something of the weather is seen (the forecast moves), and
    // the castro's plan of the herd, read once on a day a floor is computed.
    bool weather_day = false;
    for (const WeatherEventDef& e : food_->data().events) weather_day = weather_day || e.day == doy;
    // P1194: and the days of a look at the field of a crop (the forecast moves).
    for (const std::int32_t harvest : {fp.day_harvest_beans, fp.day_harvest_millets, fp.day_harvest_winter}) {
        for (const std::int32_t d : food_->data().climate.look_days) {
            weather_day = weather_day || (harvest - doy + kDaysPerYear) % kDaysPerYear == d;
        }
    }
    HerdView& herd = castro.herd;
    std::int64_t& herd_day = castro.herd_day;
    // Despensa v2 (P1362): the horizon of the raya C, and whether something the
    // floor counts (a harvest before the big one, a slaughter, the milk) enters it today.
    const std::int64_t horizon = std::min<std::int64_t>(lp.short_days, days_to_harvest);
    bool entering = false;
    for (const std::int32_t d : {fp.day_harvest_beans, fp.day_harvest_millets, fp.day_selection, fp.day_pig_slaughter,
                                 fp.day_milk_from, fp.day_milk_to}) {
        entering = entering || (d - doy + kDaysPerYear) % kDaysPerYear == horizon;
    }
    const std::int64_t hunger_pct = k_.hunger_pct;

    // The crops in their seed window today (the same for every house).
    std::uint8_t seed_window_today = 0;
    for (std::size_t c = 0; c < food_code::kCrops; ++c) {
        if (in_seed_window(fp, c, doy)) seed_window_today = static_cast<std::uint8_t>(seed_window_today | (1U << c));
    }
    // P1772: in pedir_simiente_dias of a sowing the planned area is read every day, as the
    // barter reads it (FoodSystem::seed_ask_until): «le falta simiente» and the card, one count.
    std::uint8_t seed_asking_today = 0;
    for (std::size_t c = 0; c < food_code::kCrops; ++c) {
        if (food_->seed_ask_until(c, doy) >= 0) seed_asking_today = static_cast<std::uint8_t>(seed_asking_today | (1U << c));
    }
    seed_asking_today = static_cast<std::uint8_t>(seed_asking_today & seed_window_today);
    for (Memory& m : castro.memory) m.seen = false;
    std::int64_t reserve = 0;
    std::int64_t need = 0;
    std::int64_t food_sum = 0;
    std::int64_t expected_sum = 0;
    // The houses of today into yesterday's vectors, keeping their memory (DV8).
    std::vector<HouseFood>& food_houses = scratch_food_;
    food_->houses_processed(world, sid, food_houses);
    scratch_processed_ = !food_houses.empty();
    if (food_houses.empty()) food_houses = food_->houses(world, sid);  // after loading
    castro.houses.resize(food_houses.size());
    for (std::size_t house_at = 0; house_at < food_houses.size(); ++house_at) {
        HouseFood& h = food_houses[house_at];
        LarderHouse& v = castro.houses[house_at];
        {
            std::vector<PersonId> kept = std::move(v.members);  // its memory, not its ids
            v = LarderHouse{};
            v.members = std::move(kept);
        }
        v.house = h.house;
        v.need_day = h.need_day;
        v.units_x100 = h.units_x100;
        v.ration_pct = h.ration_pct;
        v.max_hunger = h.max_hunger;
        v.food = h.food + h.acorns;
        v.acorns = h.acorns;
        v.classes = h.classes;
        v.reserve = h.reserve;
        reserve += h.reserve;
        need += h.need_day;
        food_sum += v.food;
        v.days_to_harvest = days_to_harvest;
        v.reserve_weeks = n106 ? (*n106)[0] : 0;
        v.acorn_weeks = n108 ? (*n108)[0] : -1;
        // The memory of the house: same id and the same people (a birth does not count).
        auto it = std::lower_bound(castro.memory.begin(), castro.memory.end(), h.house,
                                   [](const Memory& a, PersonId id) { return a.house < id; });
        if (it == castro.memory.end() || it->house != h.house) {
            Memory fresh;
            fresh.house = h.house;
            fresh.colour.fill(kNoColour);
            fresh.out_since.fill(-1);
            fresh.last = -1;
            it = castro.memory.insert(it, std::move(fresh));
        }
        Memory& m = *it;
        m.seen = true;
        bool same = m.last == today - 1 && std::includes(h.members.begin(), h.members.end(), m.members.begin(), m.members.end());
        if (same && h.members.size() != m.members.size()) {
            for (const PersonId id : h.members) {
                if (!std::binary_search(m.members.begin(), m.members.end(), id) &&
                    world.people().all()[id - 1].birth_day < today) {
                    same = false;
                }
            }
        }
        // The planned areas are read again weekly, and whenever the people change (E-M9, §15.9).
        if (m.members != h.members || today - m.planned_day >= 7) m.planned_mask = 0;
        if (!same) {
            m.since = today;
            m.food.assign(history, 0);
            m.harvest.assign(history, 0);
        }
        // Food (P902): to the harvest at full ration less the floor of what is
        // sown and reaped before it (P1015), never below the minimum days.
        bool short_again = entering;
        std::array<std::int64_t, food_code::kCrops> crop_low;  // the forecast of each crop, once a day (DV8)
        crop_low.fill(-1);
        if (e1c_) {
            // E2b: again on a day something of the weather is seen (the
            // forecast changes) and when the herd changes.
            if (m.floor_area != h.area_m2 || m.floor_people != h.members.size() || m.floor_harvest != harvest_day ||
                today - m.floor_day >= larder_rules::floor_every(days_to_harvest, lp.short_days) || weather_day ||
                (e2b_ && m.floor_heads != h.heads)) {
                // The castro's plan only matters with a slaughter day before the harvest.
                const bool slaughter_ahead =
                    (fp.day_selection - doy + kDaysPerYear) % kDaysPerYear < days_to_harvest ||
                    (fp.day_pig_slaughter - doy + kDaysPerYear) % kDaysPerYear < days_to_harvest;
                if (e2b_ && slaughter_ahead && (herd_day < 0 || today - herd_day >= 7)) {
                    herd = food_->herd_view(world, sid);
                    herd_day = today;
                }
                m.floor = food_->sown_floor(world, sid, h.members, h.area_m2, e2b_ ? &h.heads : nullptr,
                                            e2b_ && slaughter_ahead && herd_day >= 0 ? &herd : nullptr, 0, &crop_low);
                short_again = true;  // the raya C with it
                m.floor_heads = h.heads;
                m.floor_area = h.area_m2;
                m.floor_people = h.members.size();
                m.floor_harvest = harvest_day;
                m.floor_day = today;
            }
            if (short_again) {
                m.floor_short = horizon < days_to_harvest
                                    ? food_->sown_floor(world, sid, h.members, h.area_m2, e2b_ ? &h.heads : nullptr,
                                                        e2b_ && herd_day >= 0 ? &herd : nullptr, horizon, &crop_low)
                                    : m.floor;
            }
            // DV2: the milk of the days gone since the floor was worked out
            // comes off each day (milk_floor, the same count as sown_floor:
            // on the day it is worked out it gives the same), so lo justo
            // does not fall for a week and jump back in the milk months.
            m.floor.milk = food_->milk_floor(m.floor.milk_day, doy, days_to_harvest);
            if (horizon < days_to_harvest) m.floor_short.milk = food_->milk_floor(m.floor_short.milk_day, doy, horizon);
            v.sown_floor = m.floor.kcal;
            v.sown_crops = m.floor.crops;
            v.expected_milk = m.floor.milk;
            v.expected_meat = m.floor.meat;
        }
        v.area_m2 = h.area_m2;
        const std::int64_t to_harvest =
            times(h.need_day * days_to_harvest, outside) - v.sown_floor - v.expected_milk - v.expected_meat;
        v.food_just = std::max(to_harvest, h.need_day * lp.min_food_days);
        // P1535: J0, without the floor of the last dias_minimos_comida days.
        v.food_reach = days_to_harvest < lp.min_food_days ? std::max<std::int64_t>(0, to_harvest) : v.food_just;
        v.food_margin = v.food_just + std::max(times(v.food_just, lp.food_margin), v.reserve_weeks * 7 * h.need_day);
        // Despensa v2 (P1361, P1362): the raya C, lo justo of the next
        // corto_plazo_dias days with the same count (never above J), and S,
        // the barter's «le sobra» (one definition).
        {
            const FoodSystem::SownFloor& f = horizon < days_to_harvest ? m.floor_short : m.floor;
            const std::int64_t to_short = times(h.need_day * horizon, outside) - (e1c_ ? f.kcal + f.milk + f.meat : 0);
            const std::int64_t short_line = std::max(to_short, h.need_day * std::min<std::int64_t>(lp.min_food_days, horizon));
            // P1389: near the harvest C is what is short until it, with its own
            // floor of min(dias_minimos_comida, days to the harvest), not J's 14 days.
            v.food_short = std::min(short_line, v.food_just);
            v.food_spare = trade_rules::spare_line(v.food_margin);
        }
        // P1362: eating below umbral_hambre is «escasez» until racion_entera_dias at full ration.
        if (h.ration_pct < hunger_pct) {
            m.ration_short = true;
            m.full_run = 0;
        } else if (h.ration_pct >= 100) {
            if (++m.full_run >= lp.full_ration_days) m.ration_short = false;
        } else {
            m.full_run = 0;
        }
        v.ration_short = m.ration_short;
        // Seed (P903): lit only from its harvest to its sowing.
        // The crops in their window not read yet, read together (DV8).
        if (const auto unread = static_cast<std::uint8_t>((seed_window_today & ~m.planned_mask) | seed_asking_today); unread != 0) {
            if (m.planned_mask == 0) m.planned_day = today;
            const std::array<Fixed, food_code::kCrops> read = food_->planned_areas(world, sid, h.members, unread);
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                if (((static_cast<unsigned>(unread) >> c) & 1U) != 0) m.planned[c] = read[c];
            }
            m.planned_mask = static_cast<std::uint8_t>(m.planned_mask | unread);
        }
        for (std::size_t c = 0; c < food_code::kCrops; ++c) {
            v.seed_g[c] = h.seed_g[c];
            const auto bit = static_cast<std::uint8_t>(1U << c);
            if (((static_cast<unsigned>(seed_window_today) >> c) & 1U) != 0) {
                v.planned_ha[c] = m.planned[c];
                if (v.planned_ha[c] > Fixed::zero()) {
                    v.seed_window = static_cast<std::uint8_t>(v.seed_window | bit);
                    v.seed_planned = static_cast<std::uint8_t>(v.seed_planned | bit);
                    v.seed_just_g[c] = (v.planned_ha[c] * k_.seed_g_per_ha[c]).floor_int();
                    v.seed_margin_g[c] = trade_rules::seed_keep_g(v.seed_just_g[c], lp.seed_margin);  // P1772: as the barter
                }
            } else if (h.area_m2[c] > 0) {
                v.seed_planned = static_cast<std::uint8_t>(v.seed_planned | bit);  // «sembrada»
            }
        }
        // Herd (P904): heads per unit over the castro's level.
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            v.heads[k] = h.heads[k];
            v.herd_per_mille[k] = -1;
            if (h.heads[k].raw() > 0 && level[k].raw() > 0 && h.units_x100 > 0) {
                const std::int64_t den = h.units_x100 * (level[k].raw() >> 8);
                if (den > 0) v.herd_per_mille[k] = (h.heads[k].raw() >> 8) * 100'000 / den;
            }
        }

        if (m.members != h.members) m.members = h.members;
        m.last = today;
        const auto at = [&](std::int64_t day) { return static_cast<std::size_t>(day % static_cast<std::int64_t>(history)); };
        m.food[at(today)] = v.food;
        bool harvest_today = false;
        for (const FoodSystem::Harvested& hv : harvested) harvest_today = harvest_today || hv.house == h.house;
        m.harvest[at(today)] = harvest_today ? 1 : 0;
        const std::int64_t span = std::min<std::int64_t>(today - m.since, static_cast<std::int64_t>(history) - 1);
        v.history = static_cast<std::int32_t>(span + 1);
        const std::int64_t n = std::min<std::int64_t>(lp.arrow_days, span);
        if (n >= lp.arrow_min_days) {
            for (std::int64_t d = today - n + 1; d <= today; ++d) {
                if (m.harvest[at(d)] == 0) v.arrow_kcal += m.food[at(d)] - m.food[at(d - 1)];
            }
            v.arrow_days = static_cast<std::int32_t>(n);
        }

        // The lights (P906), then the warnings (P913).
        v.previous = m.colour;
        v.colour.fill(kNoColour);
        const auto light = [&](std::size_t thing, std::int64_t amount, std::int64_t just, std::int64_t margin) {
            v.colour[thing] = larder_rules::colour(amount, just, margin, m.colour[thing], lp.hysteresis);
        };
        light(kFood, v.food, v.food_just, v.food_margin);
        // P1772 (despensa-v2 §14): the seed of a crop is what it holds to sow, the seed
        // kept and the grain of that crop (trade_rules::seed_held), against lo justo and
        // lo justo with its margin (seed_keep_g): the one definition of the barter's
        // «le falta simiente» (P1761). The states are counted in kcal as the barter
        // counts them; the grams are what is seen. Escasez only if casi_nada_simiente_kg
        // or more short (P1204); «saldrá de su grano» (seed_covered) is a detail, not a state.
        std::array<std::uint8_t, food_code::kCrops> seed_plain{};
        {
            const std::int64_t kpg = k_.kcal_per_g.raw();
            const std::int64_t almost = static_cast<std::int64_t>(lp.almost_nothing_seed_kg) * 1000;
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                v.seed_have_g[c] = v.seed_g[c];  // out of its window, the seed kept (sown)
                if (((static_cast<unsigned>(v.seed_window) >> c) & 1U) == 0) continue;
                const std::int64_t grain = std::max<std::int64_t>(0, h.classes[c]);
                v.seed_have_g[c] = v.seed_g[c] + trade_rules::div_fixed(grain, k_.kcal_per_g);
                v.seed_short_g[c] = std::max<std::int64_t>(0, v.seed_just_g[c] - v.seed_g[c]);
                const std::int64_t held = trade_rules::seed_held(trade_rules::mul_q32(std::max<std::int64_t>(0, v.seed_g[c]), kpg), grain);
                const std::int64_t scarce_g = std::max<std::int64_t>(0, v.seed_just_g[c] - almost);
                seed_plain[c] = held < trade_rules::mul_q32(scarce_g, kpg) ? kScarce
                                : trade_rules::seed_short(held, trade_rules::mul_q32(v.seed_margin_g[c], kpg)) ? kTight
                                                                                                                : kEnough;
                if (v.seed_short_g[c] > 0 && held >= trade_rules::mul_q32(v.seed_just_g[c], kpg)) {
                    v.seed_covered = static_cast<std::uint8_t>(v.seed_covered | (1U << c));
                }
            }
        }
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            if (v.herd_per_mille[k] >= 0) light(kHerdFirst + k, v.herd_per_mille[k], k_.herd_red, k_.herd_amber);
        }
        // Despensa v2 (P1361-P1364): the four rayas and the five states.
        {
            using larder_rules::kNoLine;
            v.previous_state = m.state;
            v.state.fill(kNoState);
            const auto set = [&](std::size_t thing, std::int64_t amount, larder_rules::Lines lines) {
                v.lines[thing] = lines;
                v.state[thing] = larder_rules::state(amount, lines, m.state[thing], lp.hysteresis);
            };
            set(kFood, v.food, {{v.ration_short ? kNoLine : v.food_short, v.food_just, v.food_margin, v.food_spare}});
            // P1404: a food state lasts comida_permanencia_dias before going back to the one
            // before it; «escasez» by the ration comes at once (the bad news is not delayed).
            {
                const std::uint8_t was = m.state[kFood];
                const std::uint8_t candidate = v.state[kFood];
                if (was != kNoState && candidate != was && candidate == m.food_before && today - m.food_since < lp.food_hold_days &&
                    !(v.ration_short && candidate == kScarce)) {
                    v.state[kFood] = was;
                    v.food_held = true;
                }
                // P1458: neither the hysteresis nor the hold keep it below a raya
                // it reaches for more than histeresis_max_dias in a row.
                const std::uint8_t reached = larder_rules::state(v.food, v.lines[kFood], kNoState, lp.hysteresis);
                m.food_up_run = reached > v.state[kFood] ? m.food_up_run + 1 : 0;
                if (m.food_up_run >= lp.hysteresis_max_days) {
                    v.state[kFood] = reached;
                    v.colour[kFood] = larder_rules::colour_of(reached);  // the old light follows (avisos, E1)
                    v.food_held = false;
                    m.food_up_run = 0;
                }
                if (v.state[kFood] != was) {
                    m.food_before = was;
                    m.food_since = today;
                }
            }
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                if (((static_cast<unsigned>(v.seed_window) >> c) & 1U) == 0) {
                    m.seed_up_run[c] = 0;
                    continue;
                }
                const std::size_t t = kSeedFirst + c;
                // P1772: C (casi_nada_simiente_kg below lo justo) and J (its margin), in grams
                // as seen; no M nor S. The state is the one counted in kcal (seed_plain), with
                // no hysteresis: what rises waits P1402's days, nothing more.
                v.lines[t] = {{std::max<std::int64_t>(0, v.seed_just_g[c] - static_cast<std::int64_t>(lp.almost_nothing_seed_kg) * 1000),
                               v.seed_margin_g[c], kNoLine, kNoLine}};
                // P1402: the seed falls at once and rises only after simiente_subir_dias in a row above.
                const std::uint8_t candidate = seed_plain[c];
                v.state[t] = larder_rules::rise_after(candidate, m.state[t], m.seed_up_run[c], lp.seed_up_days);
                v.colour[t] = v.state[t] == kScarce ? kRed : v.state[t] == kTight ? kAmber : kGreen;  // the warnings (E1)
                if (v.state[t] < candidate) v.seed_held = static_cast<std::uint8_t>(v.seed_held | (1U << c));
            }
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                if (v.herd_per_mille[k] < 0) continue;
                // P1364, P1390: «escasez» only below ganado_escasez of the level (less
                // than one whole head is the pig's normal cycle after the slaughter).
                set(kHerdFirst + k, v.herd_per_mille[k], k_.herd_lines);
            }
            m.state = v.state;
        }
        const std::size_t first_warning = castro.warnings.size();
        // warn() does nothing out of red with no warning standing (DV8: no call then).
        const auto warn_if = [&](std::size_t thing) {
            // P1535 (calidad-0082 §17.3): «no le llega la comida hasta la siega» only if it does not reach (rule 2).
            const std::uint8_t c = thing == kFood && v.colour[thing] == kRed && v.reaches_harvest() ? kAmber : v.colour[thing];
            if (c == kRed || m.warned[thing]) warn(castro, m, thing, c, today, h.house);
        };
        warn_if(kFood);
        for (std::size_t c = 0; c < food_code::kCrops; ++c) warn_if(kSeedFirst + c);
        // One warning per house and day (P1018): food and seed together, every crop in it.
        if (e1c_ && castro.warnings.size() > first_warning + 1) {
            LarderWarning joined = castro.warnings[first_warning];
            for (std::size_t i = first_warning; i < castro.warnings.size(); ++i) {
                const LarderWarning& w = castro.warnings[i];
                if (w.kind != kWarnSeed) continue;
                if (joined.crops == 0) joined.crop = w.crop;
                joined.crops = static_cast<std::uint8_t>(joined.crops | w.crops);
            }
            joined.kind = joined.kind == kWarnFood ? kWarnBoth : kWarnSeed;
            castro.warnings.resize(first_warning);
            castro.warnings.push_back(joined);
        }
        for (std::size_t i = first_warning; i < castro.warnings.size(); ++i) {
            if (castro.warnings[i].kind == kWarnFood || castro.warnings[i].kind == kWarnBoth) m.food_warned = today;
        }
        // Despensa v2 (§2.6): entering «escasez» of food, unless that house had
        // a food warning in the last aviso_escasez_dias days.
        if (v.state[kFood] == kScarce && v.previous_state[kFood] != kScarce && today - m.food_warned > lp.scarce_warn_days) {
            LarderWarning w;
            w.day = today;
            w.kind = kWarnScarce;
            w.house = h.house;
            w.runs_out = v.reaches_harvest() ? 1 : 0;
            castro.warnings.push_back(w);
            m.food_warned = today;
        }
        house_warned = house_warned || castro.warnings.size() > first_warning;
        m.colour = v.colour;
        expected_sum += v.sown_floor + v.expected_milk + v.expected_meat;
        v.members.assign(h.members.begin(), h.members.end());
    }
    std::erase_if(castro.memory, [](const Memory& m) { return !m.seen; });
    // The rumour (P1021): the trust is read only on the days a house warns,
    // as a session of the assembly would give it (AssemblySystem::house_trust).
    if (e1c_ && house_warned && assembly_ != nullptr) {
        const std::int32_t threshold = data_.steps[kRealistic].one_digit;
        for (LarderWarning& w : castro.warnings) {
            if (w.day != today || w.kind == kWarnCastro) continue;
            const auto at = std::find_if(castro.houses.begin(), castro.houses.end(),
                                         [&](const LarderHouse& v) { return v.house == w.house; });
            if (at == castro.houses.end()) continue;
            const PersonId head = assembly_->head_of(world, at->members, today);
            if (head != kNobody) w.rumour = assembly_->house_trust(world, head, at->members) < threshold;
        }
    }

    // The commons (exact, §3.3).
    LarderCastro& view = castro.view;
    view.day = today;
    view.harvest_day = harvest_day;
    view.reserve = reserve;
    view.need_day = need;
    view.food = food_sum;
    view.expected = expected_sum;
    const std::int32_t month = month_of(doy);
    view.wood_days = zones_ != nullptr ? zones_->wood_days(sid, month) : -1;
    view.wood_colour = kNoColour;
    if (view.wood_days >= 0) {
        view.wood_just = zones_->data().params.wood_alert_days;
        view.wood_margin = ((static_cast<unsigned>(data_.wood_winter_months) >> month) & 1U) != 0 ? lp.wood_margin_winter : lp.wood_margin_rest;
        view.wood_colour = larder_rules::colour(view.wood_days, view.wood_just, view.wood_margin, castro.wood_previous, lp.hysteresis);
    }
    castro.wood_previous = view.wood_colour;
    const CastroZones* cz = zones_ != nullptr ? zones_->castro(sid) : nullptr;
    view.stone = cz != nullptr ? cz->stone : Fixed::zero();
    view.stone_colour = kNoColour;
    view.stone_just = Fixed::zero();
    view.stone_margin = Fixed::zero();
    if (construction_ != nullptr) {
        const ConstructionSystem::PileDemand demand = construction_->pile_demand(sid);
        view.stone_just = demand.in_progress;
        view.stone_margin = demand.in_progress + demand.next;
        if (view.stone_margin > Fixed::zero() && cz != nullptr) {
            view.stone_colour = larder_rules::colour(view.stone.raw(), view.stone_just.raw(), view.stone_margin.raw(),
                                                     castro.stone_previous, lp.hysteresis);
        }
    }
    castro.stone_previous = view.stone_colour;

    // Despensa v2: the states of the castro (P1369: of the sum against the sum
    // of the rayas, and the houses in each state) and of the commons (P1365, P1366).
    {
        using larder_rules::kNoLine;
        using larder_rules::Lines;
        const auto add = [](Lines& sum, const Lines& one) {
            for (std::size_t i = 0; i < sum.at.size(); ++i) {
                sum.at[i] = sum.at[i] == kNoLine || one.at[i] == kNoLine ? kNoLine : sum.at[i] + one.at[i];
            }
        };
        std::array<Lines, kThings> lines{};
        std::array<std::int64_t, kThings> amount{};
        std::array<bool, kThings> any{};
        std::array<std::int64_t, food_code::kSpecies> heads_raw{};
        std::array<std::int64_t, food_code::kSpecies> level_raw{};
        view.houses_in = {};
        for (const LarderHouse& v : castro.houses) {
            for (std::size_t t = 0; t < kThings; ++t) ++view.houses_in[t][v.state[t]];
            Lines food_lines = v.lines[kFood];
            food_lines.at[0] = v.food_short;  // the sum counts the figure, not the ration's «escasez»
            if (!any[kFood]) lines[kFood] = food_lines;
            else add(lines[kFood], food_lines);
            any[kFood] = true;
            amount[kFood] += v.food;
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                const std::size_t t = kSeedFirst + c;
                if (v.state[t] == kNoState) continue;
                if (!any[t]) lines[t] = v.lines[t];
                else add(lines[t], v.lines[t]);
                any[t] = true;
                amount[t] += v.seed_have_g[c];  // P1772: what each house holds to sow
            }
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                if (v.state[kHerdFirst + k] == kNoState) continue;
                any[kHerdFirst + k] = true;
                heads_raw[k] += v.heads[k].raw();
                level_raw[k] += std::min<std::int64_t>(level[k].raw(), std::int64_t{1} << 44) * v.units_x100 / 100;
            }
        }
        view.state.fill(kNoState);
        view.herd_state = kNoState;
        for (std::size_t t = 0; t < kThings; ++t) {
            if (!any[t]) {
                view.lines[t] = Lines{};
                view.amount[t] = 0;
                continue;
            }
            if (t >= kHerdFirst) {
                const std::size_t k = t - kHerdFirst;
                amount[t] = level_raw[k] > 0 ? food_classes::mul_div(heads_raw[k], 1000, level_raw[k]) : 0;
                lines[t] = k_.herd_lines;
            }
            view.lines[t] = lines[t];
            view.amount[t] = amount[t];
            view.state[t] = larder_rules::state(amount[t], lines[t], castro.state[t], lp.hysteresis);
            if (t >= kHerdFirst && (view.herd_state == kNoState || view.state[t] < view.herd_state)) view.herd_state = view.state[t];
        }
        castro.state = view.state;
        view.wood_state = kNoState;
        if (view.wood_days >= 0) {
            view.wood_lines = {{lp.wood_scarce_days, view.wood_just, view.wood_margin, trade_rules::spare_line(view.wood_margin)}};
            view.wood_state = larder_rules::state(view.wood_days, view.wood_lines, castro.wood_state, lp.hysteresis);
        }
        castro.wood_state = view.wood_state;
        view.stone_stopped = construction_ != nullptr && !construction_->pile_short().empty();
        view.stone_state = kNoState;
        if (cz != nullptr && (view.stone_margin > Fixed::zero() || view.stone_stopped)) {
            view.stone_lines = {{view.stone_stopped ? kNoLine : 0, view.stone_just.raw(), view.stone_margin.raw(),
                                 trade_rules::spare_line(view.stone_margin.raw())}};
            view.stone_state = larder_rules::state(view.stone.raw(), view.stone_lines, castro.stone_state, lp.hysteresis);
        }
        castro.stone_state = view.stone_state;
    }

    // The castro's ledger and its arrow (§15.5).
    const FoodLedger* ledger = food_->ledger(sid);
    const std::size_t slots = static_cast<std::size_t>(lp.arrow_days) + 1;
    if (castro.ledger.size() != slots) {
        castro.ledger.assign(slots, FoodLedger{});
        castro.ledger_day.assign(slots, -1);
    }
    view.arrow_days = 0;
    view.in_kcal = 0;
    view.out_kcal = 0;
    view.week = FoodLedger{};
    view.runs_out = -1;
    view.reaches_harvest = true;
    if (ledger != nullptr) {
        view.stores = ledger->stores();
        const auto slot = [&](std::int64_t day) { return static_cast<std::size_t>(day % static_cast<std::int64_t>(slots)); };
        castro.ledger[slot(today)] = *ledger;
        castro.ledger_day[slot(today)] = today;
        std::int64_t n = 0;
        while (n < lp.arrow_days && today - n - 1 >= 0 && castro.ledger_day[slot(today - n - 1)] == today - n - 1) ++n;
        if (n >= lp.arrow_min_days) {
            const FoodLedger& d = view.week = minus(*ledger, castro.ledger[slot(today - n)]);
            view.arrow_days = static_cast<std::int32_t>(n);
            view.in_kcal = d.milk + d.meat + d.wild + d.acorns_gathered + d.arrived;
            view.out_kcal = d.eaten + d.lost_storage + d.feasts + d.departed;
        }
    }
    // P1292, P1296: the castro's date is the houses' count, at full ration
    // with what their lights count on, not the arrow of the last days (in
    // autumn the storage losses made it say February with the houses green).
    if (need > 0) {
        view.runs_out = today + (food_sum + expected_sum) / need;
        view.reaches_harvest = view.runs_out >= harvest_day;
    }
    if (!view.reaches_harvest) {
        castro.castro_out_since = -1;
        if (!castro.castro_warned) {
            castro.castro_warned = true;
            LarderWarning w;
            w.day = today;
            w.kind = kWarnCastro;
            w.runs_out = view.runs_out;
            castro.warnings.push_back(w);
        }
    } else if (castro.castro_warned) {
        if (castro.castro_out_since < 0) castro.castro_out_since = today;
        if (today - castro.castro_out_since >= lp.warn_days) castro.castro_warned = false;
    }
    std::erase_if(castro.warnings, [&](const LarderWarning& w) { return w.day + lp.history_days < today; });
}

}  // namespace galsim
