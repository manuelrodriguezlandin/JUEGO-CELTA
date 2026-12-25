#include "galsim/zones.hpp"

#include <algorithm>
#include <bit>
#include <optional>
#include <utility>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/prestige.hpp"
#include "galsim/serialization.hpp"
#include "galsim/skills.hpp"

namespace galsim {

namespace {

using namespace zone_code;

ZonesLoadResult fail(std::string message) {
    ZonesLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const std::optional<std::string_view> s = value->as_string();
    return s ? std::string(*s) : std::string();
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int64_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> v = value->as_int();
    if (!v || *v < lo || *v > hi) return false;
    out = *v;
    return true;
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    if (value == nullptr) return false;
    const std::optional<Fixed> v = value->as_fixed();
    if (!v || *v < lo || *v > hi) return false;
    out = *v;
    return true;
}

std::vector<std::string> words_of(const json::Value* list) {
    std::vector<std::string> words;
    if (list == nullptr || !list->is_array()) return words;
    for (const json::Value& w : list->items()) {
        const std::optional<std::string_view> s = w.as_string();
        if (s && !s->empty()) words.emplace_back(*s);
    }
    return words;
}

// Months 1-12 as a mask (bit 0 = January); 0 on any error.
std::uint16_t month_mask_of(const json::Value* list) {
    if (list == nullptr || !list->is_array() || list->size() == 0) return 0;
    std::uint16_t mask = 0;
    for (const json::Value& m : list->items()) {
        const std::optional<std::int64_t> v = m.as_int();
        if (!v || *v < 1 || *v > 12) return 0;
        mask = static_cast<std::uint16_t>(mask | (1U << (*v - 1)));
    }
    return mask;
}

std::optional<std::uint8_t> place_code(const AgendaData& agenda, std::string_view id) {
    for (std::size_t p = 0; p < agenda.places.size(); ++p) {
        if (agenda.places[p].id == id) return static_cast<std::uint8_t>(p);
    }
    return std::nullopt;
}

std::optional<std::uint8_t> activity_code(const AgendaData& agenda, std::string_view id) {
    for (std::size_t a = 0; a < agenda.activities.size(); ++a) {
        if (agenda.activities[a].id == id) return static_cast<std::uint8_t>(a);
    }
    return std::nullopt;
}

const Fixed kMaxRate = Fixed::from_int(100000);
const Fixed kMaxStockHa = Fixed::from_int(10000000);
const Fixed kMaxHa = Fixed::from_int(100000);

struct ParamDef {
    const char* id;
    const char* unit;
    bool fixed;
    std::int64_t lo;
    std::int64_t hi;
    std::int32_t ZonesParams::*int_member;
    Fixed ZonesParams::*fixed_member;
};

// Twin list: ZONES_PARAMETERS in tools/validar_datos.py.
const ParamDef kParameters[] = {
    {"max_zonas", "zonas", false, 1, 64, &ZonesParams::max_zones, nullptr},
    {"dias_max_encargo", "dias", false, 1, 30, &ZonesParams::max_errand_days, nullptr},
    {"edad_min_encargo", "anios", false, 6, 30, &ZonesParams::errand_min_age, nullptr},
    {"edad_max_encargo", "anios", false, 30, 100, &ZonesParams::errand_max_age, nullptr},
    {"si_mucha_confianza", "proporcion", true, 0, 1, nullptr, &ZonesParams::yes_much},
    {"si_bastante_confianza", "proporcion", true, 0, 1, nullptr, &ZonesParams::yes_enough},
    {"si_poca_confianza", "proporcion", true, 0, 1, nullptr, &ZonesParams::yes_little},
    {"si_sin_confianza", "proporcion", true, 0, 1, nullptr, &ZonesParams::yes_none},
    {"dias_encargo_casa_estacion", "dias", false, 1, 92, &ZonesParams::house_errand_days, nullptr},
    {"dias_despues_max", "dias", false, 0, 90, &ZonesParams::later_max_days, nullptr},
    {"minutos_lejos", "minutos", false, 1, 240, &ZonesParams::far_minutes, nullptr},
    {"minutos_campo_lejos", "minutos", false, 1, 240, &ZonesParams::field_far_minutes, nullptr},
    {"minutos_zona_lejos", "minutos", false, 1, 240, &ZonesParams::zone_far_minutes, nullptr},
    {"no_campo_lejos", "proporcion", true, 0, 1, nullptr, &ZonesParams::field_far_no},
    {"hectareas_campo_casa", "hectareas", true, 0, 20, nullptr, &ZonesParams::field_ha},
    {"meses_siega_desde", "mes", false, 1, 12, &ZonesParams::harvest_from, nullptr},
    {"meses_siega_hasta", "mes", false, 1, 12, &ZonesParams::harvest_to, nullptr},
    {"lena_aviso_dias", "dias", false, 0, 60, &ZonesParams::wood_alert_days, nullptr},
    {"lena_reaccion_casas", "casas", false, 1, 20, &ZonesParams::wood_run_houses, nullptr},
    {"lena_inicial_dias", "dias", false, 0, 60, &ZonesParams::wood_start_days, nullptr},
    {"monton_sobra_cargas", "cargas", false, 50, 200, &ZonesParams::pile_plenty_loads, nullptr},
    {"lena_sobra_dias", "dias", false, 300, 450, &ZonesParams::wood_plenty_days, nullptr},
    {"acopio_vuelve_pct", "porcentaje", false, 50, 95, &ZonesParams::stock_back_pct, nullptr},
};

std::string parse_kind(const json::Value& r, const std::string& where, const AgendaData& agenda, ZonesData& data) {
    std::int64_t code = 0;
    if (!int_in(r.find("codigo"), 0, 255, code) || code != static_cast<std::int64_t>(data.kinds.size())) {
        return where + ": 'codigo' debe seguir el orden del archivo desde 0";
    }
    ZoneKind k;
    k.id = text_of(r.find("id"));
    k.name = text_of(r.find("nombre"));
    if (k.name.empty()) return where + ": falta 'nombre'";
    k.words = words_of(r.find("palabras"));
    const json::Value* places = r.find("lugares");
    if (places == nullptr || !places->is_array() || places->size() == 0) return where + ": faltan 'lugares'";
    for (const json::Value& p : places->items()) {
        const std::optional<std::uint8_t> c = place_code(agenda, p.as_string().value_or(""));
        if (!c) return where + ": lugar desconocido";
        k.places.push_back(*c);
    }
    const json::Value* acts = r.find("actividades");
    if (acts == nullptr || !acts->is_array() || acts->size() == 0) return where + ": faltan 'actividades'";
    for (const json::Value& a : acts->items()) {
        const std::optional<std::uint8_t> c = activity_code(agenda, a.as_string().value_or(""));
        if (!c) return where + ": actividad desconocida";
        k.activities.push_back(*c);
    }
    const std::string command = text_of(r.find("mando"));
    if (command == "directo") {
        k.command = kDirect;
    } else if (command == "casa") {
        k.command = kHouse;
    } else {
        return where + ": 'mando' debe ser directo o casa";
    }
    k.month_mask = month_mask_of(r.find("meses"));
    if (k.month_mask == 0) return where + ": 'meses' debe ser una lista de meses 1-12";
    const json::Value* slots = r.find("franjas");
    if (slots == nullptr || !slots->is_array() || slots->size() == 0) return where + ": faltan 'franjas'";
    for (const json::Value& s : slots->items()) {
        const std::string_view id = s.as_string().value_or("");
        if (id == "manana") {
            k.slot_mask = static_cast<std::uint8_t>(k.slot_mask | 1U);
        } else if (id == "tarde") {
            k.slot_mask = static_cast<std::uint8_t>(k.slot_mask | 2U);
        } else {
            return where + ": las franjas de una zona son manana y tarde";
        }
    }
    std::int64_t v = 0;
    if (!int_in(r.find("gente_max"), 0, 20, v)) return where + ": 'gente_max' debe ser un entero 0-20";
    k.max_people = static_cast<std::int32_t>(v);
    if (!int_in(r.find("gente"), 0, k.max_people, v)) return where + ": 'gente' debe ser un entero 0-gente_max";
    k.people = static_cast<std::int32_t>(v);
    if (!int_in(r.find("edad_min"), 0, 40, v)) return where + ": 'edad_min' debe ser un entero 0-40";
    k.min_age = static_cast<std::int32_t>(v);
    const std::string unit = text_of(r.find("unidad"));
    k.unit = unit == "kcal" ? kKcal : unit == "cargas" ? kLoads : unit == "jornadas" ? kDays : 0xFF;
    if (k.unit == 0xFF) return where + ": 'unidad' debe ser kcal, cargas o jornadas";
    if (k.unit != kDays) {
        const json::Value* rate = r.find("por_hora");
        if (rate == nullptr || !rate->is_array() || rate->size() != 2 ||
            !fixed_in(&rate->items()[0], Fixed::zero(), kMaxRate, k.rate_min) ||
            !fixed_in(&rate->items()[1], k.rate_min, kMaxRate, k.rate_max) || k.rate_max <= Fixed::zero()) {
            return where + ": 'por_hora' debe ser [mínimo, máximo] con 0 <= mínimo <= máximo y máximo > 0";
        }
    }
    k.month_factor.fill(Fixed::one());
    if (const json::Value* f = r.find("factor_mes")) {
        if (!f->is_array() || f->size() != 12) return where + ": 'factor_mes' debe tener 12 números";
        for (std::size_t m = 0; m < 12; ++m) {
            if (!fixed_in(&f->items()[m], Fixed::zero(), Fixed::from_int(10), k.month_factor[m])) {
                return where + ": 'factor_mes' fuera de 0-10";
            }
        }
    }
    const std::string model = text_of(r.find("modelo"));
    if (model.empty()) {
        k.model = kNoStock;
    } else if (model == "logistico" || model == "rebrote") {
        k.model = model == "logistico" ? kLogistic : kRegrowth;
        if (k.unit == kDays) return where + ": un modelo de reserva necesita kcal o cargas";
        if (!fixed_in(r.find("reserva_ha"), Fixed::zero(), kMaxStockHa, k.stock_per_ha) ||
            k.stock_per_ha <= Fixed::zero() || !fixed_in(r.find("inicio"), Fixed::zero(), Fixed::one(), k.start_share) ||
            k.start_share <= Fixed::zero() || !fixed_in(r.find("crecimiento"), Fixed::zero(), Fixed::from_int(2), k.growth) ||
            !fixed_in(r.find("cupo"), Fixed::zero(), Fixed::one(), k.quota) ||
            !fixed_in(r.find("umbral_resiente"), Fixed::zero(), Fixed::one(), k.strained_share)) {
            return where + ": reserva_ha > 0, inicio 0-1, crecimiento 0-2, cupo 0-1 y umbral_resiente 0-1";
        }
    } else {
        return where + ": 'modelo' debe ser logistico o rebrote";
    }
    if (const json::Value* h = r.find("hectareas_utiles")) {
        if (!fixed_in(h, Fixed::zero(), kMaxHa, k.useful_ha)) return where + ": 'hectareas_utiles' fuera de rango";
    }
    if (const json::Value* h = r.find("cabezas_ha")) {
        if (!fixed_in(h, Fixed::zero(), Fixed::from_int(100), k.heads_per_ha)) return where + ": 'cabezas_ha' fuera de rango";
    }
    if (const json::Value* sites = r.find("bellota_sitios")) {
        const auto range = [&](const char* key, Fixed hi, Fixed& lo_out, Fixed& hi_out) {
            const json::Value* pair = r.find(key);
            return pair != nullptr && pair->is_array() && pair->size() == 2 &&
                   fixed_in(&pair->items()[0], Fixed::zero(), hi, lo_out) && fixed_in(&pair->items()[1], lo_out, hi, hi_out);
        };
        std::int64_t weeks = 0;
        if (!sites->is_array() || sites->size() == 0 || (k.acorn_month_mask = month_mask_of(r.find("bellota_meses"))) == 0 ||
            !range("bellota_por_hora", Fixed::from_int(100000), k.acorn_rate_min, k.acorn_rate_max) ||
            !range("bellota_anio", Fixed::from_int(5), k.acorn_year_min, k.acorn_year_max) ||
            !int_in(r.find("bellota_max_semanas"), 0, 52, weeks)) {
            return where + ": bellota (P512): bellota_sitios, bellota_meses, bellota_por_hora y bellota_anio [mín, máx], bellota_max_semanas 0-52";
        }
        k.acorn_max_weeks = static_cast<std::int32_t>(weeks);
        for (const json::Value& s : sites->items()) k.acorn_site_ids.emplace_back(s.as_string().value_or(""));
    }
    if (const json::Value* m = r.find("meses_consumo_alto")) {
        k.high_use_mask = month_mask_of(m);
        if (k.high_use_mask == 0 || !fixed_in(r.find("consumo_casa_alto"), Fixed::zero(), Fixed::from_int(100), k.use_high) ||
            !fixed_in(r.find("consumo_casa_bajo"), Fixed::zero(), Fixed::from_int(100), k.use_low)) {
            return where + ": consumo de leña: meses_consumo_alto, consumo_casa_alto y consumo_casa_bajo";
        }
    }
    data.kinds.push_back(std::move(k));
    return {};
}

std::string parse_site(const json::Value& r, const std::string& where, const AgendaData& agenda, ZonesData& data) {
    std::int64_t code = 0;
    if (!int_in(r.find("codigo"), 0, 255, code) || code != static_cast<std::int64_t>(data.sites.size())) {
        return where + ": 'codigo' debe seguir el orden de los sitios desde 0";
    }
    ZoneSite s;
    s.id = text_of(r.find("id"));
    s.name = text_of(r.find("nombre"));
    if (s.name.empty()) return where + ": falta 'nombre'";
    s.words = words_of(r.find("palabras"));
    const std::optional<std::uint8_t> place = place_code(agenda, text_of(r.find("lugar")));
    if (!place) return where + ": lugar desconocido";
    s.place = *place;
    std::int64_t minutes = 0;
    if (!int_in(r.find("minutos"), 0, 240, minutes)) return where + ": 'minutos' debe ser un entero 0-240";
    s.minutes = static_cast<std::int32_t>(minutes);
    if (!fixed_in(r.find("hectareas"), Fixed::zero(), kMaxHa, s.hectares) || s.hectares <= Fixed::zero() ||
        !fixed_in(r.find("calidad"), Fixed::zero(), Fixed::from_int(5), s.quality) || s.quality <= Fixed::zero()) {
        return where + ": 'hectareas' > 0 y 'calidad' en (0, 5]";
    }
    const json::Value* kinds = r.find("tipos");
    if (kinds == nullptr || !kinds->is_array() || kinds->size() == 0) return where + ": faltan 'tipos'";
    for (const json::Value& k : kinds->items()) {
        const std::string_view id = k.as_string().value_or("");
        bool found = false;
        for (std::size_t i = 0; i < data.kinds.size(); ++i) {
            if (data.kinds[i].id != id) continue;
            if (std::find(data.kinds[i].places.begin(), data.kinds[i].places.end(), s.place) == data.kinds[i].places.end()) {
                return where + ": el tipo " + std::string(id) + " no se hace en ese lugar";
            }
            s.kinds |= 1U << i;
            found = true;
        }
        if (!found) return where + ": tipo de zona desconocido (los tipos van antes que los sitios)";
    }
    // ADR 0063 §12.3: neighbour codes of vecinos.json, all three lists required.
    const auto neighbours = [&](const char* key, std::uint16_t& mask) -> std::string {
        const json::Value* list = r.find(key);
        if (list == nullptr || !list->is_array()) return where + ": falta '" + key + "' (lista de vecinos)";
        for (const json::Value& v : list->items()) {
            const std::string_view id = v.as_string().value_or("");
            const auto it = std::find(kNeighbourIds.begin(), kNeighbourIds.end(), id);
            if (it == kNeighbourIds.end()) return where + ": vecino desconocido en '" + key + "'";
            const auto bit = static_cast<std::uint16_t>(1U << static_cast<unsigned>(it - kNeighbourIds.begin()));
            if ((mask & bit) != 0) return where + ": vecino repetido en '" + key + "'";
            mask = static_cast<std::uint16_t>(mask | bit);
        }
        return {};
    };
    for (const auto& [key, mask] : {std::pair<const char*, std::uint16_t*>{"compartido_con", &s.shared_with},
                                    {"linda_castro", &s.borders}, {"por_rio", &s.across_river}}) {
        if (std::string e = neighbours(key, *mask); !e.empty()) return e;
    }
    if ((s.across_river & ~s.borders) != 0) return where + ": 'por_rio' solo con vecinos de 'linda_castro'";
    // The mountain (ADR 0075), all optional.
    if (const json::Value* list = r.find("linda_con")) {
        if (!list->is_array()) return where + ": 'linda_con' debe ser una lista de sitios";
        for (const json::Value& v : list->items()) {
            const std::string id(v.as_string().value_or(""));
            if (id.empty() || id == s.id || std::find(s.border_ids.begin(), s.border_ids.end(), id) != s.border_ids.end()) {
                return where + ": 'linda_con' con un sitio vacío, repetido o el mismo";
            }
            s.border_ids.push_back(id);
        }
    }
    for (const auto& [key, flag] : {std::pair<const char*, bool*>{"junto_casas", &s.near_houses}, {"ladera", &s.slope},
                                    {"acelera", &s.accelerates}}) {
        if (const json::Value* v = r.find(key)) {
            const std::optional<bool> b = v->as_bool();
            if (!b) return where + ": '" + key + "' debe ser true o false";
            *flag = *b;
        }
    }
    std::int64_t n = 0;
    if (r.find("cortafuegos_m") != nullptr) {
        if (!int_in(r.find("cortafuegos_m"), 0, 600, n)) return where + ": 'cortafuegos_m' debe ser un entero 0-600";
        s.firebreak_m = static_cast<std::int32_t>(n);
    }
    if (r.find("anios_sin_trabajo") != nullptr) {
        if (!int_in(r.find("anios_sin_trabajo"), 0, 100, n)) return where + ": 'anios_sin_trabajo' debe ser un entero 0-100";
        s.idle_years = static_cast<std::int32_t>(n);
    }
    data.sites.push_back(std::move(s));
    return {};
}

std::string parse_place(const json::Value& r, const std::string& where, const AgendaData& agenda, ZonesData& data) {
    ZonePlace p;
    const std::optional<std::uint8_t> place = place_code(agenda, text_of(r.find("lugar")));
    if (!place) return where + ": lugar desconocido";
    p.place = *place;
    for (const ZonePlace& other : data.places) {
        if (other.place == p.place) return where + ": lugar repetido";
    }
    std::int64_t minutes = 0;
    if (!int_in(r.find("minutos"), 0, 240, minutes)) return where + ": 'minutos' debe ser un entero 0-240";
    p.minutes = static_cast<std::int32_t>(minutes);
    if (!fixed_in(r.find("calidad"), Fixed::zero(), Fixed::from_int(5), p.quality) || p.quality <= Fixed::zero() ||
        !fixed_in(r.find("hectareas"), Fixed::zero(), kMaxHa, p.hectares)) {
        return where + ": 'calidad' en (0, 5] y 'hectareas' >= 0";
    }
    p.words = words_of(r.find("palabras"));
    p.in = text_of(r.find("en"));
    if (p.in.empty()) return where + ": falta 'en' (\"en el río\")";
    data.places.push_back(std::move(p));
    return {};
}

std::string parse_errand(const json::Value& r, const std::string& where, const AgendaData& agenda, ZonesData& data) {
    std::int64_t code = 0;
    if (!int_in(r.find("codigo"), 0, 255, code) || code != static_cast<std::int64_t>(data.errands.size())) {
        return where + ": 'codigo' debe seguir el orden de los encargos desde 0";
    }
    ErrandKind e;
    e.id = text_of(r.find("id"));
    e.name = text_of(r.find("nombre"));
    if (e.name.empty()) return where + ": falta 'nombre'";
    e.words = words_of(r.find("palabras"));
    const std::optional<std::uint8_t> act = activity_code(agenda, text_of(r.find("actividad")));
    if (!act) return where + ": actividad desconocida";
    e.activity = *act;
    if (const json::Value* kind = r.find("tipo_zona")) {
        const std::string_view id = kind->as_string().value_or("");
        for (std::size_t i = 0; i < data.kinds.size(); ++i) {
            if (data.kinds[i].id == id) e.zone_kind = static_cast<std::uint8_t>(i);
        }
        if (e.zone_kind == kNoKind) return where + ": tipo_zona desconocido";
    }
    const json::Value* places = r.find("lugares");
    if (places == nullptr || !places->is_array() || places->size() == 0) return where + ": faltan 'lugares'";
    for (const json::Value& p : places->items()) {
        const std::optional<std::uint8_t> c = place_code(agenda, p.as_string().value_or(""));
        if (!c || *c >= 32) return where + ": lugar desconocido";
        e.places |= 1U << *c;
    }
    std::int64_t age = 0;
    if (!int_in(r.find("edad_min"), 0, 40, age)) return where + ": 'edad_min' debe ser un entero 0-40";
    e.min_age = static_cast<std::int32_t>(age);
    data.errands.push_back(std::move(e));
    return {};
}

std::string parse_seen(const json::Value& r, const std::string& where, const AgendaData& agenda, ZonesData& data) {
    SeenLine line;
    const std::optional<std::uint8_t> place = place_code(agenda, text_of(r.find("lugar")));
    if (!place) return where + ": lugar desconocido";
    line.place = *place;
    line.text = text_of(r.find("texto"));
    if (line.text.empty()) return where + ": falta 'texto'";
    if (const json::Value* errand = r.find("encargo")) {
        const std::string_view id = errand->as_string().value_or("");
        for (std::size_t i = 0; i < data.errands.size(); ++i) {
            if (data.errands[i].id == id) line.errand = static_cast<std::uint8_t>(i);
        }
        if (line.errand == 0xFF) return where + ": encargo desconocido (los encargos van antes que las vistas)";
    }
    if (const json::Value* months = r.find("meses")) {
        line.month_mask = month_mask_of(months);
        if (line.month_mask == 0) return where + ": 'meses' debe ser una lista de meses 1-12";
    }
    data.seen.push_back(std::move(line));
    return {};
}

std::string parse_movable(const json::Value& r, const std::string& where, const AgendaData& agenda,
                          std::vector<std::uint8_t>& movable, std::vector<std::pair<std::uint8_t, std::uint16_t>>& fixed) {
    if (const json::Value* list = r.find("fijas")) {
        if (!list->is_array()) return where + ": 'fijas' debe ser una lista";
        for (const json::Value& f : list->items()) {
            const std::optional<std::uint8_t> c = activity_code(agenda, text_of(f.find("actividad")));
            if (!c || *c >= 32) return where + ": actividad fija desconocida";
            const std::uint16_t months = month_mask_of(f.find("meses"));
            if (months == 0) return where + ": 'meses' de una actividad fija debe ser una lista de meses 1-12";
            fixed.emplace_back(*c, months);
        }
    }
    const json::Value* acts = r.find("actividades");
    if (acts == nullptr || !acts->is_array() || acts->size() == 0) return where + ": faltan 'actividades'";
    for (const json::Value& a : acts->items()) {
        const std::optional<std::uint8_t> c = activity_code(agenda, a.as_string().value_or(""));
        if (!c) return where + ": actividad desconocida";
        movable.push_back(*c);
    }
    return {};
}

constexpr std::uint64_t kStreamTag = 0x5A4F4E4500000000ULL;  // "ZONE"
constexpr std::uint64_t kPurposeRate = 1;
constexpr std::uint64_t kPurposeAnswer = 2;
constexpr std::uint64_t kPurposeSeen = 3;
constexpr std::uint64_t kPurposeOffer = 4;
constexpr std::uint64_t kPurposeAcorn = 5;      // the acorn factor of the year (by castro and year)
constexpr std::uint64_t kPurposeAcornRate = 6;  // the acorn rate of a zone today

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

// sqrt(x) for a Fixed x >= 0 (Newton; rare: once per zone and day).
Fixed fixed_sqrt(Fixed x) {
    if (x <= Fixed::zero()) return Fixed::zero();
    Fixed r = x > Fixed::one() ? x : Fixed::one();
    for (int i = 0; i < 40; ++i) {
        const Fixed next = Fixed::from_raw((r + x / r).raw() / 2);
        if (next == r) break;
        r = next;
    }
    return r;
}

// Fixed a / Fixed b, 0 for b <= 0.
Fixed fixed_div(Fixed a, Fixed b) { return b > Fixed::zero() ? a / b : Fixed::zero(); }

constexpr Fixed kPerMinute = Fixed::lit(1.0 / 60.0);

bool same_home_alive(const std::span<const Person> all, PersonId id, SettlementId home) {
    return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == home;
}

}  // namespace

// ------------------------------------------------------------------ data

std::uint8_t ZonesData::kind_for(std::uint8_t activity, std::uint8_t place) const noexcept {
    const std::size_t i = std::size_t{activity} * agenda_places + place;
    return place < agenda_places && i < kind_of.size() ? kind_of[i] : kNoKind;
}

const ZonePlace* ZonesData::place(std::uint8_t agenda_place) const noexcept {
    for (const ZonePlace& p : places) {
        if (p.place == agenda_place) return &p;
    }
    return nullptr;
}

ZonesLoadResult zones_from_json(const json::Value& document, const AgendaData& agenda) {
    const json::Value* schema = document.find("esquema");
    if (schema == nullptr || schema->as_string().value_or("") != "zonas") return fail("'esquema' debe ser \"zonas\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("faltan 'registros'");
    ZonesData data;
    std::vector<std::uint8_t> movable;
    std::vector<std::pair<std::uint8_t, std::uint16_t>> fixed;
    std::vector<std::uint8_t> seen_params(std::size(kParameters), 0);
    std::size_t index = 0;
    for (const json::Value& r : records->items()) {
        const std::string where = "registro " + std::to_string(index++) + " (" + text_of(r.find("id")) + ")";
        if (!r.is_object()) return fail(where + ": debe ser un objeto");
        const std::string kind = text_of(r.find("tipo"));
        std::string error;
        if (kind == "tipo_zona") {
            error = parse_kind(r, where, agenda, data);
        } else if (kind == "sitio") {
            error = parse_site(r, where, agenda, data);
        } else if (kind == "lugar_zona") {
            error = parse_place(r, where, agenda, data);
        } else if (kind == "encargo") {
            error = parse_errand(r, where, agenda, data);
        } else if (kind == "vista") {
            error = parse_seen(r, where, agenda, data);
        } else if (kind == "movibles") {
            error = parse_movable(r, where, agenda, movable, fixed);
        } else if (kind == "parametro") {
            const std::string id = text_of(r.find("id"));
            bool found = false;
            for (std::size_t p = 0; p < std::size(kParameters); ++p) {
                const ParamDef& def = kParameters[p];
                if (id != def.id) continue;
                found = true;
                if (seen_params[p] != 0) return fail(where + ": parámetro repetido");
                seen_params[p] = 1;
                if (text_of(r.find("unidad")) != def.unit) return fail(where + ": 'unidad' debe ser " + def.unit);
                if (def.fixed) {
                    Fixed v;
                    if (!fixed_in(r.find("valor"), Fixed::from_int(static_cast<std::int32_t>(def.lo)),
                                  Fixed::from_int(static_cast<std::int32_t>(def.hi)), v)) {
                        return fail(where + ": 'valor' fuera de rango");
                    }
                    data.params.*(def.fixed_member) = v;
                } else {
                    std::int64_t v = 0;
                    if (!int_in(r.find("valor"), def.lo, def.hi, v)) return fail(where + ": 'valor' fuera de rango");
                    data.params.*(def.int_member) = static_cast<std::int32_t>(v);
                }
            }
            if (!found) return fail(where + ": parámetro desconocido");
        } else {
            return fail(where + ": tipo desconocido");
        }
        if (!error.empty()) return fail(error);
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (seen_params[p] == 0) return fail(std::string("falta el parámetro ") + kParameters[p].id);
    }
    if (data.kinds.size() != kKinds) return fail("deben ser 7 tipos de zona");
    if (data.errands.size() != kErrands) return fail("deben ser 6 encargos");
    if (data.kinds[kField].command != kHouse) return fail("el campo se ofrece a una casa (mando casa)");
    if (data.params.harvest_from > data.params.harvest_to) return fail("meses_siega_desde > meses_siega_hasta");
    // Months 1-12 in the file, 0-11 in the core.
    data.params.harvest_from -= 1;
    data.params.harvest_to -= 1;
    // The mountain's borders between sites (ADR 0075): known and symmetric.
    if (data.sites.size() > 32) return fail("como mucho 32 sitios");
    for (ZoneSite& s : data.sites) {
        for (const std::string& id : s.border_ids) {
            const auto it = std::find_if(data.sites.begin(), data.sites.end(), [&](const ZoneSite& o) { return o.id == id; });
            if (it == data.sites.end()) return fail("linda_con: sitio desconocido " + id);
            s.border_sites |= 1U << static_cast<std::uint32_t>(it - data.sites.begin());
        }
    }
    for (std::size_t a = 0; a < data.sites.size(); ++a) {
        for (std::size_t b = 0; b < data.sites.size(); ++b) {
            if (((data.sites[a].border_sites >> b) & 1U) != ((data.sites[b].border_sites >> a) & 1U)) {
                return fail("linda_con no es simétrico: " + data.sites[a].id + " y " + data.sites[b].id);
            }
        }
    }
    for (ZoneKind& k : data.kinds) {
        for (const std::string& id : k.acorn_site_ids) {
            const auto it = std::find_if(data.sites.begin(), data.sites.end(), [&](const ZoneSite& s) { return s.id == id; });
            if (it == data.sites.end() || it - data.sites.begin() >= 32) return fail("bellota_sitios: sitio desconocido " + id);
            k.acorn_sites |= 1U << static_cast<std::uint32_t>(it - data.sites.begin());
        }
    }
    data.agenda_places = agenda.places.size();
    data.kind_of.assign(agenda.activities.size() * agenda.places.size(), kNoKind);
    for (std::size_t k = 0; k < data.kinds.size(); ++k) {
        for (const std::uint8_t a : data.kinds[k].activities) {
            for (const std::uint8_t p : data.kinds[k].places) {
                std::uint8_t& slot = data.kind_of[std::size_t{a} * agenda.places.size() + p];
                if (slot != kNoKind) return fail("dos tipos de zona para la misma actividad y lugar: " + data.kinds[k].id);
                slot = static_cast<std::uint8_t>(k);
            }
        }
    }
    for (const ErrandKind& e : data.errands) {
        if (e.zone_kind == kNoKind) continue;
        for (std::uint8_t p = 0; p < 32; ++p) {
            if (((e.places >> p) & 1U) != 0 && data.kind_for(e.activity, p) != e.zone_kind) {
                return fail("el encargo " + e.id + " no hace el trabajo de su tipo_zona en todos sus lugares");
            }
        }
    }
    for (const ZoneKind& k : data.kinds) {
        for (const std::uint8_t p : k.places) {
            if (data.place(p) == nullptr) return fail("falta el lugar_zona de un lugar del tipo " + k.id);
        }
    }
    // The movable activities go into the agenda's view through the kinds:
    // stored as a mask on the data (activities < 32).
    if (movable.empty()) return fail("falta el registro 'movibles'");
    for (const std::uint8_t a : movable) {
        if (a >= 32) return fail("actividad movible con código >= 32");
    }
    std::uint32_t mask = 0;
    for (const std::uint8_t a : movable) mask |= 1U << a;
    data.movable = mask;
    for (std::size_t m = 0; m < 12; ++m) {
        std::uint32_t month_mask = mask;
        for (const auto& [activity, months] : fixed) {
            if (((static_cast<std::uint32_t>(months) >> m) & 1U) != 0) month_mask &= ~(1U << activity);
        }
        data.movable_by_month[m] = month_mask;
    }
    ZonesLoadResult result;
    result.data = std::move(data);
    return result;
}

ZonesLoadResult load_zones(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    ZonesLoadResult result = zones_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

ZonesSystem::ZonesSystem(ZonesData data, const AgendaSystem* agenda, const DemographySystem* demography)
    : data_(std::move(data)), agenda_(agenda), demography_(demography) {}

bool ZonesSystem::enabled_for(SettlementId settlement) const noexcept { return castro(settlement) != nullptr; }

const CastroZones* ZonesSystem::castro(SettlementId id) const noexcept {
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), id,
                                     [](const CastroZones& c, SettlementId s) { return c.id < s; });
    return it != castros_.end() && it->id == id ? &*it : nullptr;
}

CastroZones* ZonesSystem::castro_mut(SettlementId id) noexcept {
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), id,
                                     [](const CastroZones& c, SettlementId s) { return c.id < s; });
    return it != castros_.end() && it->id == id ? &*it : nullptr;
}

Fixed ZonesSystem::unzoned_cap(const CastroZones& c, std::uint8_t kind) const noexcept {
    (void)c;
    const ZoneKind& k = data_.kinds[kind];
    Fixed ha;
    for (const std::uint8_t p : k.places) {
        if (const ZonePlace* zp = data_.place(p)) ha += zp->hectares;
    }
    return ha * k.stock_per_ha;
}

bool ZonesSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement) || enabled_for(settlement)) return false;
    CastroZones c;
    c.id = settlement;
    c.season = static_cast<std::int32_t>(season_of(world.date().day_of_year));
    c.year = world.date().year;
    for (std::size_t k = 0; k < kKinds; ++k) {
        const ZoneKind& kind = data_.kinds[k];
        if (kind.model != kNoStock) c.stock[k] = unzoned_cap(c, static_cast<std::uint8_t>(k)) * kind.start_share;
    }
    // The woodpile starts with lena_inicial_dias of the month's use (P510).
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        const PersonId h = agenda_ != nullptr ? agenda_->household_of(id) : kNobody;
        if (all[id - 1].home == settlement && (h == id || h == kNobody)) ++c.houses;
    }
    c.winter_houses = Fixed::from_int(c.houses);
    const ZoneKind& wood = data_.kinds[kWood];
    const std::int32_t month = month_of(world.date().day_of_year);
    const bool high = ((static_cast<unsigned>(wood.high_use_mask) >> month) & 1U) != 0;
    c.wood = (high ? wood.use_high : wood.use_low) * Fixed::from_int(c.houses * data_.params.wood_start_days);
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), settlement,
                                     [](const CastroZones& a, SettlementId s) { return a.id < s; });
    castros_.insert(it, c);
    return true;
}

const Zone* ZonesSystem::zone(ZoneId id) const noexcept {
    return id != kNoZone && id <= zones_.size() ? &zones_[id - 1] : nullptr;
}

std::optional<ZonesSystem::OpenRefusal> ZonesSystem::open_refusal(const World& world, PersonId person,
                                                                   std::int64_t until) const {
    for (const Errand& e : errands_) {
        if (e.person == person) return std::nullopt;  // already on an errand, or waiting to leave
    }
    std::optional<OpenRefusal> found;
    for (const Event& ev : world.events().between(until - 6, until)) {
        if (ev.kind != event_kind::kErrandAnswer || ev.subject != person) continue;
        if ((ev.value & 0xFF) == kNo) {
            found = OpenRefusal{ev.day, ev.object, static_cast<std::uint8_t>((ev.value >> 8) & 0xFF)};
        } else {
            found.reset();  // a later yes, "later" or command clears it
        }
    }
    return found;
}

const Errand* ZonesSystem::errand_today(PersonId id, std::int64_t today) const noexcept {
    for (const Errand& e : errands_) {
        if (e.person == id && today >= e.start_day && today < e.start_day + e.days) return &e;
    }
    return nullptr;
}

ZonesSystem::PersonZones& ZonesSystem::person(PersonId id) {
    if (people_.size() < id) people_.resize(id);
    return people_[id - 1];
}

std::int32_t ZonesSystem::turns(PersonId id) const noexcept {
    return id != kNobody && id <= people_.size() ? people_[id - 1].turns : 0;
}

std::int64_t ZonesSystem::delivered_kcal(PersonId id) const noexcept {
    return id != kNobody && id <= people_.size() ? people_[id - 1].pending : 0;
}

bool ZonesSystem::acorns_full(SettlementId settlement, PersonId house) const noexcept {
    const CastroZones* c = castro(settlement);
    return c != nullptr && std::binary_search(c->acorn_full.begin(), c->acorn_full.end(), house);
}

std::int64_t ZonesSystem::delivered_acorns(PersonId id) const noexcept {
    return id != kNobody && id <= people_.size() ? people_[id - 1].pending_acorns : 0;
}

ZoneId ZonesSystem::worked_zone(PersonId id, std::size_t slot) const noexcept {
    return id != kNobody && id <= worked_.size() && slot < 2 ? worked_[id - 1][slot] : kNoZone;
}

std::uint8_t ZonesSystem::site_of_slot(PersonId id, std::size_t slot) const noexcept {
    return id != kNobody && id <= slot_site_.size() && slot < 2 ? slot_site_[id - 1][slot] : std::uint8_t{0xFF};
}

std::span<const ZonesSystem::SiteDay> ZonesSystem::site_days(SettlementId settlement) const noexcept {
    const CastroZones* c = castro(settlement);
    const std::size_t n = data_.sites.size();
    if (c == nullptr) return {};
    const auto ci = static_cast<std::size_t>(c - castros_.data());
    if ((ci + 1) * n > site_days_.size()) return {};
    return std::span<const SiteDay>(site_days_).subspan(ci * n, n);
}

std::uint8_t ZonesSystem::default_site(std::uint8_t place, std::uint8_t kind) const noexcept {
    std::uint8_t best = 0xFF;
    for (std::size_t s = 0; s < data_.sites.size(); ++s) {
        const ZoneSite& site = data_.sites[s];
        if (site.place != place || kind >= kKinds || ((site.kinds >> kind) & 1U) == 0) continue;
        if (best == 0xFF || site.minutes < data_.sites[best].minutes) best = static_cast<std::uint8_t>(s);
    }
    return best;
}

std::int32_t ZonesSystem::walk_minutes(const Zone& zone) const noexcept {
    return zone.site < data_.sites.size() ? data_.sites[zone.site].minutes : 0;
}

Fixed ZonesSystem::cap_of(const Zone& zone) const noexcept {
    const ZoneKind& k = data_.kinds[zone.kind];
    return data_.sites[zone.site].hectares * k.stock_per_ha * data_.sites[zone.site].quality;
}

void ZonesSystem::grow(Fixed& stock, const ZoneKind& kind, Fixed cap) const {
    if (cap <= Fixed::zero()) return;
    if (kind.model == kRegrowth) {
        stock = std::min(cap, stock + cap * kind.growth * Fixed::lit(1.0 / 365.0));
    } else if (kind.model == kLogistic) {
        const Fixed share = std::min(Fixed::one(), fixed_div(stock, cap));
        const Fixed g = stock * kind.growth * Fixed::lit(1.0 / 365.0) * (Fixed::one() - share * share);
        stock = std::clamp(stock + g, Fixed::zero(), cap);
    }
}

std::uint8_t ZonesSystem::word_of(const ZoneKind& kind, Fixed stock, Fixed cap, Fixed taken) const noexcept {
    if (kind.model == kNoStock || cap <= Fixed::zero()) return kHolds;
    const Fixed share = fixed_div(stock, cap);
    if (kind.model == kRegrowth) {
        if (share < kind.strained_share) return kCleared;
        return share < kind.strained_share + kind.strained_share ? kStrained : kHolds;
    }
    if (share < Fixed::from_raw(kind.strained_share.raw() / 2)) return kCleared;
    // "Se resiente" only when the stock really falls (P515); the quota taken
    // with the stock fine is "ya está lo de este año".
    if (share < kind.strained_share) return kStrained;
    return taken >= (stock + taken) * kind.quota && taken > Fixed::zero() ? kQuotaDone : kHolds;
}

std::uint8_t ZonesSystem::limit(const Zone& zone) const noexcept {
    const ZoneKind& k = data_.kinds[zone.kind];
    if ((zone.kind == kWood || zone.kind == kStone) && plenty(zone.settlement, zone.kind)) return kWhyPlenty;
    if (k.model == kNoStock) return kWhyOk;
    const Fixed cap = cap_of(zone);
    if (k.model == kRegrowth) return zone.stock < cap * k.strained_share ? kWhyCleared : kWhyOk;
    // The prudent quota: the share of the stock at the start of the year (taken + left).
    return zone.year_taken >= (zone.stock + zone.year_taken) * k.quota ? kWhyQuota : kWhyOk;
}

void ZonesSystem::new_season(World& world, CastroZones& c, std::int32_t season, std::int32_t year) {
    c.season = season;
    c.minutes.fill(0);
    c.walk.fill(0);
    c.slots.fill(0);
    c.yield.fill(Fixed::zero());
    c.wood_burnt = Fixed::zero();
    for (Zone& z : zones_) {
        if (z.settlement != c.id) continue;
        z.season_minutes = 0;
        z.season_walk = 0;
        z.season_slots = 0;
        z.season_yield = Fixed::zero();
    }
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != c.id || id > people_.size()) continue;
        people_[id - 1].turns = 0;
        people_[id - 1].errand_days = 0;
    }
    c.year = year;
}

void ZonesSystem::on_day(World& world) {
    if (castros_.empty()) return;
    const std::int64_t today = world.days_elapsed();
    const Date date = world.date();
    const std::int32_t month = month_of(date.day_of_year);
    const std::int32_t season = static_cast<std::int32_t>(season_of(date.day_of_year));
    const std::span<const Person> all = world.people().all();

    // What the food took this morning.
    for (const PersonId id : pending_ids_) {
        if (id <= people_.size()) {
            people_[id - 1].pending = 0;
            people_[id - 1].pending_acorns = 0;
        }
    }
    pending_ids_.clear();
    const auto bring = [&](PersonId id, std::int64_t kcal, bool acorns) {
        if (kcal <= 0) return;
        PersonZones& p = person(id);
        if (p.pending == 0 && p.pending_acorns == 0) pending_ids_.push_back(id);
        (acorns ? p.pending_acorns : p.pending) += kcal;
    };
    worked_.assign(all.size(), {kNoZone, kNoZone});
    slot_site_.assign(all.size(), {0xFF, 0xFF});
    site_days_.assign(castros_.size() * data_.sites.size(), SiteDay{});

    for (CastroZones& c : castros_) {
        if (c.season != season || c.year != date.year) {
            if (c.season != season) {
                new_season(world, c, season, date.year);
            } else {
                c.year = date.year;
            }
        }
        // The quota counts per season of each kind, from the first day of its
        // opening month (hunting from September, fishing from November).
        if (day_of_month(date.day_of_year) == 1) {
            for (std::size_t k = 0; k < kKinds; ++k) {
                if (data_.kinds[k].opening_month() != month) continue;
                c.year_taken[k] = Fixed::zero();
                for (Zone& z : zones_) {
                    if (z.settlement == c.id && z.kind == k) z.year_taken = Fixed::zero();
                }
            }
        }
        // The mountain (M1b, §10.2, P827): the wood zones of a site burnt
        // yesterday lose the patch's share (the unzoned stock is not touched).
        if (mountain_ != nullptr && mountain_->enabled_for(c.id)) {
            for (Zone& z : zones_) {
                if (!z.open || z.settlement != c.id || z.kind != kWood) continue;
                const Fixed kept = mountain_->wood_kept(z.site, today);
                if (kept < Fixed::one()) z.stock = z.stock * kept;
            }
        }
        // The acorns of the year (P512), drawn on 1 September.
        const ZoneKind& gather = data_.kinds[kGather];
        if (gather.acorn_sites != 0 && month == 8 && day_of_month(date.day_of_year) == 1 && c.acorn_year != date.year) {
            Rng rng = world.stream(stream_key(kPurposeAcorn, c.id, static_cast<std::uint64_t>(static_cast<std::int64_t>(date.year))));
            c.acorn_factor = gather.acorn_year_min + (gather.acorn_year_max - gather.acorn_year_min) * rng.uniform_fixed();
            c.acorn_year = date.year;
            c.acorn_full.clear();
            world.record_event(event_kind::kAcornYear, c.id, 0, (c.acorn_factor * Fixed::from_int(100)).round_int());
        }
        // Houses whose acorn store the food filled today (P592).
        if (food_ != nullptr) {
            for (const PersonId h : food_->acorns_filled()) {
                if (h == kNobody || h > all.size() || all[h - 1].home != c.id) continue;
                const auto it = std::lower_bound(c.acorn_full.begin(), c.acorn_full.end(), h);
                if (it != c.acorn_full.end() && *it == h) continue;
                c.acorn_full.insert(it, h);
                world.record_event(event_kind::kAcornFull, h, c.id, 0);
            }
        }
        // Growth of the stocks.
        for (std::size_t k = 0; k < kKinds; ++k) {
            if (data_.kinds[k].model != kNoStock) grow(c.stock[k], data_.kinds[k], unzoned_cap(c, static_cast<std::uint8_t>(k)));
        }
        for (Zone& z : zones_) {
            if (z.settlement == c.id && z.open && data_.kinds[z.kind].model != kNoStock) grow(z.stock, data_.kinds[z.kind], cap_of(z));
        }
    }

    // Today's rate and stock factor of each zone and of each unzoned kind (lazy).
    struct Today {
        bool set = false;
        Fixed per_minute;  // rate x quality x month factor x stock factor / 60
    };
    std::vector<Today> zone_today(zones_.size());
    std::vector<Today> unzoned_today(castros_.size() * kKinds);
    std::vector<Today> acorn_today(zones_.size());
    const auto rate_for = [&](std::uint64_t key, const ZoneKind& kind, Fixed quality, Fixed stock, Fixed cap) {
        Rng rng = world.stream(stream_key(kPurposeRate, key, static_cast<std::uint64_t>(today)));
        Fixed rate = kind.rate_min + (kind.rate_max - kind.rate_min) * rng.uniform_fixed();
        rate = rate * quality * kind.month_factor[static_cast<std::size_t>(month)];
        if (kind.model == kLogistic && cap > Fixed::zero() && kind.start_share > Fixed::zero()) {
            // Hyperstability: the catch falls as the square root of the stock (§4.1).
            const Fixed rel = fixed_div(fixed_div(stock, cap), kind.start_share);
            rate = rate * std::min(Fixed::lit(1.2), fixed_sqrt(rel));
        } else if (kind.model == kRegrowth && cap > Fixed::zero()) {
            // A cleared wood: the loads get scarce below twice the threshold.
            const Fixed share = fixed_div(stock, cap);
            const Fixed full = kind.strained_share + kind.strained_share;
            if (share < full && full > Fixed::zero()) rate = rate * fixed_div(share, full);
        }
        return rate * kPerMinute;
    };

    // Index of today's errands by person (few).
    std::vector<std::pair<PersonId, std::size_t>> away;
    for (std::size_t i = 0; i < errands_.size(); ++i) {
        const Errand& e = errands_[i];
        if (today >= e.start_day && today < e.start_day + e.days) away.emplace_back(e.person, i);
    }
    std::sort(away.begin(), away.end());

    // ---- the work of the day, person by person
    for (const PersonId id : world.people().living()) {
        const Person& p = all[id - 1];
        CastroZones* c = p.home != kNoSettlement ? castro_mut(p.home) : nullptr;
        if (c == nullptr || agenda_ == nullptr) continue;
        const std::size_t ci = static_cast<std::size_t>(c - castros_.data());
        Errand* errand = nullptr;
        const auto it = std::lower_bound(away.begin(), away.end(), std::make_pair(id, std::size_t{0}));
        if (it != away.end() && it->first == id) errand = &errands_[it->second];
        const SlotPlan* plans[2] = {agenda_->plan(id, 0), agenda_->plan(id, 1)};
        if (plans[0] == nullptr || plans[1] == nullptr) continue;
        if (errand != nullptr) ++person(id).errand_days;
        const std::int64_t age = People::age_years(p, today);
        for (std::size_t s = 0; s < 2; ++s) {
            const SlotPlan& plan = *plans[s];
            std::uint8_t kind = data_.kind_for(plan.activity, plan.place);
            if (errand != nullptr) {
                if (plan.place != errand->place) continue;
                kind = data_.errands[errand->kind].zone_kind;
            }
            if (kind == kNoKind && errand == nullptr) continue;
            // Which zone: the agenda's turn, the house's field, the first open
            // zone of the kind there; else where it falls.
            Zone* z = nullptr;
            if (kind != kNoKind) {
                const ZoneId tag = errand == nullptr ? agenda_->zone_tag(id, s) : kNoZone;
                if (tag != kNoZone && tag <= zones_.size() && zones_[tag - 1].open && zones_[tag - 1].kind == kind) {
                    z = &zones_[tag - 1];
                } else {
                    const PersonId house = agenda_->household_of(id);
                    for (Zone& candidate : zones_) {
                        if (!candidate.open || candidate.settlement != c->id || candidate.kind != kind ||
                            data_.sites[candidate.site].place != plan.place) {
                            continue;
                        }
                        if (kind == kField && (candidate.owner == kNobody || house == kNobody ||
                                               agenda_->household_of(candidate.owner) != house)) {
                            continue;
                        }
                        // P592: a house with its acorn store full gathers where it falls.
                        if (kind == kGather && data_.kinds[kGather].acorns_at(candidate.site, month) &&
                            house != kNobody && acorns_full(c->id, house)) {
                            continue;
                        }
                        // Past its quota (or cleared) a stock zone takes nobody
                        // else: whoever goes on their own works the rest of the
                        // place, so the quota holds for everyone, not only for
                        // those the agenda sends.
                        // P1352: a store over its line takes nobody either.
                        const std::uint8_t lim = limit(candidate);
                        if (lim == kWhyPlenty || (data_.kinds[kind].model != kNoStock && lim != kWhyOk)) continue;
                        z = &candidate;
                        break;
                    }
                }
            }
            const ZonePlace* zp = data_.place(plan.place);
            const bool acorns = kind == kGather && errand == nullptr && z != nullptr && data_.kinds[kGather].acorns_at(z->site, month);
            std::int32_t walk = z != nullptr ? walk_minutes(*z) : zp != nullptr ? zp->minutes : 0;
            // The site of the slot (ADR 0075): its zone's, or the default one
            // of its place and kind; the mountain's path and the site days.
            std::uint8_t site_here = z != nullptr ? z->site : kind != kNoKind ? default_site(plan.place, kind) : 0xFF;
            // Field work without a zone goes to the house's field, if the mountain gave it one.
            if (z == nullptr && kind == kField && mountain_ != nullptr && mountain_->enabled_for(c->id)) {
                if (const std::optional<std::size_t> f = mountain_->field_of(id)) site_here = mountain_->fields()[*f].site;
            }
            if (site_here < data_.sites.size()) {
                slot_site_[id - 1][s] = site_here;
                if (mountain_ != nullptr) walk = mountain_->path_minutes(c->id, site_here, walk);
                SiteDay& sd = site_days_[ci * data_.sites.size() + site_here];
                if (sd.slots < 255) ++sd.slots;
                if (kind == kPasture && sd.herd < 0xFFFF) ++sd.herd;
            }
            const std::size_t other = 1 - s;
            const bool same = plans[other]->place == plan.place;
            const std::int32_t trips = s == 0 ? (same ? 1 : 2) : (same ? 1 : 2);
            const std::int32_t minutes = agenda_->slot_minutes(s, month);
            // Stage 4b (P773): a limp walks slower and works less where it is
            // on its feet and carrying (needs' sequels; 1 without them).
            const bool sequel = needs_ != nullptr && !needs_->sequels().empty() && needs_->sequels_of(id) != 0;
            if (sequel) walk = static_cast<std::int32_t>((Fixed::from_int(walk) * needs_->sequel_walk(id)).round_int());
            const std::int32_t walked = std::min(minutes, walk * trips);
            std::int32_t effective = minutes - walked;
            if (sequel) effective = static_cast<std::int32_t>((Fixed::from_int(effective) * needs_->sequel_work(id, plan.activity)).floor_int());
            if (kind == kWood && errand == nullptr && agenda_->wood_runner(id)) {
                c->run_minutes += minutes;
                ++c->run_slots;
            }
            Fixed got;
            if (kind != kNoKind) {
                const ZoneKind& k = data_.kinds[kind];
                if (k.unit != kDays && effective > 0) {
                    Fixed* stock = nullptr;
                    Fixed cap;
                    Today* t = nullptr;
                    if (z != nullptr) {
                        t = &zone_today[z->id - 1];
                        stock = &z->stock;
                        cap = cap_of(*z);
                        if (!t->set) {
                            t->per_minute = rate_for(z->id, k, data_.sites[z->site].quality, z->stock, cap);
                            t->set = true;
                        }
                    } else {
                        t = &unzoned_today[ci * kKinds + kind];
                        stock = &c->stock[kind];
                        cap = unzoned_cap(*c, kind);
                        if (!t->set) {
                            const std::uint64_t key = (std::uint64_t{c->id} << 8) | kind | (std::uint64_t{1} << 63);
                            t->per_minute = rate_for(key, k, zp != nullptr ? zp->quality : Fixed::one(), *stock, cap);
                            t->set = true;
                        }
                    }
                    const Effort effort = agenda_->data().activities[plan.activity].effort;
                    Fixed per_minute = t->per_minute;
                    if (acorns) {
                        // P512: an oak wood zone in October and November brings acorns, net of all their work.
                        Today& at = acorn_today[z->id - 1];
                        if (!at.set) {
                            Rng rng = world.stream(stream_key(kPurposeAcornRate, z->id, static_cast<std::uint64_t>(today)));
                            at.per_minute = (k.acorn_rate_min + (k.acorn_rate_max - k.acorn_rate_min) * rng.uniform_fixed()) *
                                            c->acorn_factor * kPerMinute;
                            at.set = true;
                        }
                        per_minute = at.per_minute;
                    }
                    got = Fixed::from_int(effective) * per_minute * agenda_->data().capacity_for(age, effort);
                    if (skills_ != nullptr) {
                        const std::size_t skill = kind == kHunt ? skill_code::kHunting
                                                  : kind == kFish ? skill_code::kFishing
                                                  : kind == kGather ? skill_code::kGathering
                                                  : kind == kWood ? skill_code::kWood
                                                                  : skill_code::kBuilding;
                        got = got * skills_->yield_factor(id, skill);
                    }
                    // The mountain (M1b): the hunting of a burnt site is short for a while.
                    if (kind == kHunt && mountain_ != nullptr && site_here < data_.sites.size()) {
                        const Fixed hunt = mountain_->hunt_factor(site_here, today);
                        if (hunt < Fixed::one()) got = got * hunt;
                    }
                    if (k.model != kNoStock) {
                        got = std::min(got, *stock);
                        *stock -= got;
                    }
                }
                if (z != nullptr) {
                    z->season_minutes += effective;
                    z->season_walk += walked;
                    ++z->season_slots;
                    z->season_yield += got;
                    z->year_taken += got;
                    worked_[id - 1][s] = z->id;
                    if (agenda_->zone_tag(id, s) == z->id) ++person(id).turns;
                } else {
                    c->minutes[kind] += effective;
                    c->walk[kind] += walked;
                    ++c->slots[kind];
                    c->yield[kind] += got;
                    c->year_taken[kind] += got;
                }
                if (got > Fixed::zero()) {
                    if (errand != nullptr) {
                        errand->carried += got;
                    } else if (k.unit == kKcal) {
                        bring(id, got.floor_int(), acorns);
                    } else if (kind == kWood) {
                        c->wood += got;
                    } else {
                        c->stone += got;
                    }
                }
            }
            if (errand != nullptr) errand->minutes += effective;
        }
    }

    // ---- the castros: the woodpile (P510), the zones' day as the agenda saw it, words
    // Whoever went for wood on their own today (the agenda's reaction).
    if (agenda_ != nullptr && !agenda_->wood_runners().empty()) {
        const std::span<const PersonId> runners = agenda_->wood_runners();
        for (CastroZones& c : castros_) {
            std::vector<PersonId> here;
            for (const PersonId id : runners) {
                if (id <= all.size() && all[id - 1].home == c.id) here.push_back(id);
            }
            if (here.empty()) continue;
            world.record_event(event_kind::kFirewood, here[0], here.size() > 1 ? here[1] : kNobody,
                               kWoodRun | (static_cast<std::int64_t>(here.size()) << 8));
        }
    }
    for (CastroZones& c : castros_) {
        burn_wood(world, c, month);
        // What the works took from the pile today (P511).
        if (construction_ != nullptr) c.stone -= std::min(c.stone, construction_->pile_taken(c.id));
        update_plenty(world, c, month);
    }
    for (Zone& z : zones_) {
        if (!z.open) continue;
        for (std::size_t s = 0; s < 2; ++s) {
            const ZoneSlotDay* d = agenda_ != nullptr ? agenda_->zone_day(z.id, s) : nullptr;
            z.asked[s] = d != nullptr ? d->asked : 0;
            z.got[s] = d != nullptr ? d->got : 0;
            z.why[s] = d != nullptr ? d->why : kWhyOk;
            z.busy[s] = d != nullptr ? d->busy : agenda_code::kNone;
        }
        const ZoneKind& k = data_.kinds[z.kind];
        if (k.model != kNoStock) {
            std::uint8_t w = word_of(k, z.stock, cap_of(z), z.year_taken);
            // The quota taken stays taken until the year ends (the stock regrows
            // a little every day; the word does not flicker).
            if (z.word == kQuotaDone && w == kHolds && z.year_taken > Fixed::zero()) w = kQuotaDone;
            if (w != z.word) {
                // The new year after a quota taken is no news.
                const bool news = !(z.word == kQuotaDone && w == kHolds);
                z.word = w;
                if (news) world.record_event(event_kind::kZoneChanged, z.id, 0, kChangeWord | (std::int64_t{w} << 8));
            }
        }
        if (z.owner != kNobody && !same_home_alive(all, z.owner, z.settlement)) {
            z.owner = kNobody;
            world.record_event(event_kind::kZoneChanged, z.id, 0, kChangeOwnerGone);
        }
    }

    // ---- errands that end today (or must end)
    for (std::size_t i = 0; i < errands_.size();) {
        Errand& e = errands_[i];
        std::uint8_t how = 0xFF;
        const bool alive = e.person <= all.size() && !all[e.person - 1].is_dead() && all[e.person - 1].home != kNoSettlement &&
                           enabled_for(all[e.person - 1].home);
        if (!alive) {
            how = kBackGone;
        } else if (today >= e.start_day && needs_ != nullptr && needs_->bedridden(e.person)) {
            how = kBackIll;
        } else if (today >= e.start_day + e.days - 1 && today >= e.start_day) {
            how = e.recalled ? kBackRecalled : kBackDone;
        }
        if (how == 0xFF) {
            ++i;
            continue;
        }
        std::uint32_t line = 0xFFFF;
        if (how != kBackGone && today >= e.start_day) {
            std::vector<std::uint32_t> options;
            const std::uint32_t month_bit = 1U << month_of(world.date().day_of_year);
            for (std::size_t l = 0; l < data_.seen.size() && l < 0xFFFF; ++l) {
                const SeenLine& s = data_.seen[l];
                if (s.place == e.place && (s.errand == 0xFF || s.errand == e.kind) && (s.month_mask & month_bit) != 0) {
                    options.push_back(static_cast<std::uint32_t>(l));
                }
            }
            if (!options.empty()) {
                Rng rng = world.stream(stream_key(kPurposeSeen, e.person, static_cast<std::uint64_t>(today)));
                line = options[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(options.size()) - 1))];
            }
        }
        const std::uint8_t zk = data_.errands[e.kind].zone_kind;
        std::int64_t amount = 0;
        if (zk != kNoKind && how != kBackGone) {
            const ZoneKind& k = data_.kinds[zk];
            if (k.unit == kKcal) {
                amount = e.carried.floor_int();
                bring(e.person, amount, false);
            } else if (k.unit == kLoads) {
                amount = (e.carried * Fixed::from_int(100)).floor_int();
                if (CastroZones* c = castro_mut(all[e.person - 1].home)) {
                    (zk == kWood ? c->wood : c->stone) += e.carried;
                }
            }
        }
        world.record_event(event_kind::kErrandBack, e.person, e.kind | (std::uint32_t{e.place} << 8) | (line << 16),
                           amount * 4 + how);
        errands_.erase(errands_.begin() + static_cast<std::ptrdiff_t>(i));
    }
    for (const PersonId id : pending_ids_) {
        if (CastroZones* c = all[id - 1].home != kNoSettlement ? castro_mut(all[id - 1].home) : nullptr) {
            c->kcal_brought += people_[id - 1].pending;
            c->acorn_kcal += people_[id - 1].pending_acorns;
        }
    }
}

// ------------------------------------------------------------------ the woodpile (P510)

std::vector<ZonesSystem::WoodHouse> ZonesSystem::wood_houses(const World& world, const CastroZones& c) const {
    const ZoneKind& wood = data_.kinds[kWood];
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    // The houses (named by their lowest member) and whether someone of
    // edad_min of the wood and not in bed is in each, to bring gorse.
    struct Member {
        PersonId house;
        PersonId id;
        bool arms;
    };
    std::vector<Member> members;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != c.id) continue;
        const PersonId h = agenda_ != nullptr && agenda_->household_of(id) != kNobody ? agenda_->household_of(id) : id;
        const bool arms = People::age_years(all[id - 1], today) >= wood.min_age && (needs_ == nullptr || !needs_->bedridden(id));
        members.push_back(Member{h, id, arms});
    }
    std::sort(members.begin(), members.end(), [](const Member& a, const Member& b) {
        return a.house != b.house ? a.house < b.house : a.id < b.id;
    });
    std::vector<WoodHouse> houses;
    std::vector<PersonId> ids;
    for (std::size_t i = 0; i < members.size(); ++i) {
        if (houses.empty() || houses.back().house != members[i].house) houses.push_back(WoodHouse{members[i].house, false, Fixed::one()});
        houses.back().arms = houses.back().arms || members[i].arms;
        ids.push_back(members[i].id);
        if (i + 1 == members.size() || members[i + 1].house != members[i].house) {
            if (construction_ != nullptr) houses.back().factor = construction_->winter_wood_factor(ids);  // P1484
            ids.clear();
        }
    }
    return houses;
}

void ZonesSystem::after_load(const World& world) {
    for (CastroZones& c : castros_) {
        c.winter_houses = Fixed::zero();
        for (const WoodHouse& h : wood_houses(world, c)) c.winter_houses += h.factor;
    }
}

void ZonesSystem::burn_wood(World& world, CastroZones& c, std::int32_t month) {
    const ZoneKind& wood = data_.kinds[kWood];
    c.hearths.clear();
    if (wood.high_use_mask == 0) return;
    const std::int64_t today = world.days_elapsed();
    const std::vector<WoodHouse> houses = wood_houses(world, c);
    c.houses = static_cast<std::int32_t>(houses.size());
    c.winter_houses = Fixed::zero();
    for (const WoodHouse& h : houses) c.winter_houses += h.factor;
    const bool high = ((static_cast<unsigned>(wood.high_use_mask) >> month) & 1U) != 0;
    const Fixed per_house = high ? wood.use_high : wood.use_low;
    if (houses.empty() || per_house <= Fixed::zero()) return;
    // In the high-use months each house burns as its solar asks (P1484; 1 without one).
    const auto use_of = [&](const WoodHouse& h) { return high ? per_house * h.factor : per_house; };
    Fixed use;
    for (const WoodHouse& h : houses) use += use_of(h);
    if (c.wood >= use) {
        c.wood -= use;
        c.wood_burnt += use;
        return;
    }
    // Short: the wood covers some houses fully (in turns, from a house that
    // changes every day); the others burn what they find (poor fire) or, with
    // a storm this afternoon or nobody to bring gorse, go without fire.
    const auto n = static_cast<std::int64_t>(houses.size());
    const std::int64_t start = today % n;
    std::int64_t covered = 0;
    for (Fixed taken; covered < n; ++covered) {
        const Fixed u = use_of(houses[static_cast<std::size_t>((start + covered) % n)]);
        if (taken + u > c.wood) break;
        taken += u;
    }
    c.wood_burnt += c.wood;
    c.wood = Fixed::zero();
    bool storm = false;
    if (needs_ != nullptr) {
        const DayWeather& w = needs_->weather_today(world);
        // A storm in the afternoon, when the gorse would be brought.
        storm = w.rain[agenda_code::kAfternoon] == weather_code::kStorm;
    }
    for (std::int64_t i = covered; i < n; ++i) {
        const WoodHouse& h = houses[static_cast<std::size_t>((start + i) % n)];
        const bool none = storm || !h.arms;
        c.hearths.emplace_back(h.house, none ? kFireNone : kFirePoor);
    }
    std::sort(c.hearths.begin(), c.hearths.end());
    for (const auto& [h, level] : c.hearths) {
        if (level == kFirePoor) {
            ++c.poor_nights;
            world.record_event(event_kind::kFirewood, h, c.id, kWoodPoor);
        } else {
            ++c.cold_nights;
            const std::int64_t cause = storm ? kNoFireStorm : kNoFireNoArms;
            world.record_event(event_kind::kFirewood, h, c.id, kWoodNone | (cause << 8));
        }
    }
}

std::uint8_t ZonesSystem::hearth(SettlementId settlement, PersonId house) const noexcept {
    const CastroZones* c = castro(settlement);
    if (c == nullptr || c->hearths.empty()) return kFireFull;
    const auto it = std::lower_bound(c->hearths.begin(), c->hearths.end(), std::make_pair(house, std::uint8_t{0}));
    return it != c->hearths.end() && it->first == house ? it->second : kFireFull;
}

std::int64_t ZonesSystem::wood_days(SettlementId settlement, std::int32_t month) const noexcept {
    const CastroZones* c = castro(settlement);
    const ZoneKind& wood = data_.kinds[kWood];
    if (c == nullptr || c->houses <= 0 || wood.high_use_mask == 0 || month < 0 || month > 11) return -1;
    const bool high = ((static_cast<unsigned>(wood.high_use_mask) >> month) & 1U) != 0;
    // The high-use months with each house's solar (P1484): the weight of the last burn.
    const Fixed houses = high && c->winter_houses > Fixed::zero() ? c->winter_houses : Fixed::from_int(c->houses);
    const Fixed per_day = (high ? wood.use_high : wood.use_low) * houses;
    if (per_day <= Fixed::zero()) return -1;
    return (c->wood / per_day).floor_int();
}

bool ZonesSystem::plenty(SettlementId settlement, std::uint8_t kind) const noexcept {
    const CastroZones* c = castro(settlement);
    return c != nullptr && kind < 8 && ((static_cast<unsigned>(c->plenty) >> kind) & 1U) != 0;
}

bool ZonesSystem::add_pile_for_test(SettlementId settlement, Fixed loads) noexcept {
    for (CastroZones& c : castros_) {
        if (c.id != settlement) continue;
        c.stone = std::max(Fixed::zero(), c.stone + loads);
        return true;
    }
    return false;
}

Fixed ZonesSystem::pile_asked(SettlementId settlement) const noexcept {
    if (construction_ == nullptr) return Fixed::zero();
    const ConstructionSystem::PileDemand d = construction_->pile_demand(settlement);
    return d.in_progress + d.next;
}

// P1403: the loads of the pile the dearest work of `year` asks at its largest
// diameter, all the materials "del_monton" together (there is one pile), with
// the same reckoning as ConstructionSystem::pile_demand for a work not begun.
Fixed ZonesSystem::pile_dearest(std::int32_t year) const noexcept {
    if (construction_ == nullptr) return Fixed::zero();
    const ConstructionData& cd = construction_->data();
    Fixed dearest;
    for (const BuildWorkDef& def : cd.works) {
        bool epoch = false;
        for (const auto& [first, last] : def.epoch_years) epoch = epoch || (year >= first && year <= last);
        if (!epoch) continue;
        const Fixed ratio = def.diameter_default_dm > 0 && def.diameter_max_dm > 0
                                ? Fixed::ratio(def.diameter_max_dm, def.diameter_default_dm)
                                : Fixed::one();
        Fixed loads;
        for (const std::uint8_t t : def.tasks) {
            const BuildTaskDef& task = cd.tasks[t];
            if (task.haul_share <= Fixed::zero() || task.haul_share >= Fixed::one() || task.days <= Fixed::zero()) continue;
            Fixed kg;
            for (const auto& [m, amount] : task.materials) {
                if (m < cd.materials.size() && cd.materials[m].from_pile) kg += amount * cd.materials[m].carry_kg;
            }
            if (kg <= Fixed::zero()) continue;
            const Fixed scale = task.scale == build_code::kPerimeter ? ratio
                                : task.scale == build_code::kSurface ? ratio * ratio
                                                                     : Fixed::one();
            loads += scale * kg / Fixed::from_int(zone_code::kLoadKg);
        }
        dearest = std::max(dearest, loads);
    }
    return dearest;
}

Fixed ZonesSystem::pile_line(SettlementId settlement) const noexcept {
    const Fixed floor = Fixed::from_int(data_.params.pile_plenty_loads);
    const Fixed asked = pile_asked(settlement);
    if (asked > Fixed::zero()) return asked + floor;
    // P1403: with no work asking, what the dearest work of the epoch would ask, at least the floor.
    const CastroZones* c = castro(settlement);
    return c != nullptr ? std::max(floor, pile_dearest(c->year)) : floor;
}

// P1306, P1352: at the end of the day, after the woodpile burnt and the works
// took from the pile. Only for a kind with an open zone in the castro (the
// bit clears without news when there is none), so a game without those zones
// keeps its state and its hash.
void ZonesSystem::update_plenty(World& world, CastroZones& c, std::int32_t month) {
    for (const std::uint8_t kind : {kWood, kStone}) {
        const unsigned bit = 1U << kind;
        bool open = false;
        for (const Zone& z : zones_) open = open || (z.open && z.settlement == c.id && z.kind == kind);
        if (!open) {
            c.plenty = static_cast<std::uint8_t>(c.plenty & ~bit);
            continue;
        }
        Fixed have;
        Fixed line;
        std::int64_t amount = 0;
        bool asked = false;
        if (kind == kWood) {
            const std::int64_t days = wood_days(c.id, month);
            if (days < 0) continue;
            have = Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(days, 1000000)));
            line = Fixed::from_int(data_.params.wood_plenty_days);
            amount = days;
        } else {
            have = c.stone;
            line = pile_line(c.id);
            amount = c.stone.floor_int();
            asked = pile_asked(c.id) > Fixed::zero();
        }
        const bool on = (c.plenty & bit) != 0U;
        const bool stops = !on && have >= line;
        const bool back = on && have * Fixed::from_int(100) < line * Fixed::from_int(data_.params.stock_back_pct);
        if (!stops && !back) continue;
        c.plenty = static_cast<std::uint8_t>(stops ? (c.plenty | bit) : (c.plenty & ~bit));
        world.record_event(event_kind::kStockpile, c.id, kind, event_kind::stockpile_value(stops, asked, amount));
    }
}

std::int32_t ZonesSystem::wood_runners_wanted(SettlementId settlement, std::int32_t month) const noexcept {
    const std::int64_t days = wood_days(settlement, month);
    if (days < 0 || days >= data_.params.wood_alert_days) return 0;
    const CastroZones* c = castro(settlement);
    const std::int32_t per = std::max(1, data_.params.wood_run_houses);
    return (c->houses + per - 1) / per;
}

// ------------------------------------------------------------------ answers

Fixed ZonesSystem::yes_chance(PersonId id) const noexcept {
    const ZonesParams& p = data_.params;
    if (assembly_ == nullptr) return p.yes_enough;
    const std::optional<std::int32_t> trust = assembly_->trust_of(id);
    if (!trust) return p.yes_enough;
    const AssemblyParams& ap = assembly_->data().params;
    if (*trust >= ap.trust_much) return p.yes_much;
    if (*trust >= ap.trust_enough) return p.yes_enough;
    if (*trust >= ap.trust_little) return p.yes_little;
    return p.yes_none;
}

std::uint8_t ZonesSystem::foreseen_no(const World& world, PersonId id, std::uint8_t errand, std::uint8_t place) const {
    if (id == kNobody || id > world.people().size() || errand >= data_.errands.size()) return kOk;
    const Answer a = errand_answer(world, id, errand, place);
    // Everything before the harvest and the draw is known to the organiser.
    return a.answer == kNo && a.reason != kRather && a.reason != kHarvest ? a.reason : kOk;
}

ZonesSystem::Answer ZonesSystem::errand_answer(const World& world, PersonId id, std::uint8_t errand,
                                               std::uint8_t place) const {
    (void)place;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const Person& p = all[id - 1];
    const std::int64_t age = People::age_years(p, today);
    const ZonesParams& zp = data_.params;
    const AgendaParams& ap = agenda_->data().params;
    Answer a;
    a.answer = kNo;
    if (age < data_.errands[errand].min_age) {
        a.reason = kTooYoung;
        return a;
    }
    if (age > zp.errand_max_age) {
        a.reason = kTooOld;
        return a;
    }
    if (const std::uint8_t zk = data_.errands[errand].zone_kind; zk != kNoKind) {
        // Out of its months nobody is sent, except to the river: fishing does not stop in summer, whoever
        // wants to fishes (Iria, QA 9); the zone only stops sending people.
        if (zk != kFish && !data_.kinds[zk].in_season(month_of(world.date().day_of_year))) {
            a.reason = kOutOfSeason;  // nothing to bring back in this month
            return a;
        }
    }
    for (const Errand& e : errands_) {
        if (e.person == id) {
            a.reason = kAlreadyOut;
            return a;
        }
    }
    if (needs_ != nullptr && needs_->bedridden(id)) {
        a.reason = kIll;
        return a;
    }
    // P855: in mourning today or tomorrow (the day the errand would start), a sure no.
    if (agenda_->mourning(id, today) != nullptr || agenda_->mourning(id, today + 1) != nullptr) {
        a.reason = kMourning;
        return a;
    }
    if (needs_ != nullptr && needs_->person(id) != nullptr && needs_->person(id)->rest < needs_->data().params.level_exhausted) {
        a.reason = kTired;
        return a;
    }
    if (p.sex == Sex::Female && demography_ != nullptr) {
        const std::int64_t due = demography_->days_to_birth(id, today);
        if (due >= 0 && due <= ap.late_pregnancy_days) {
            a.reason = kBaby;
            return a;
        }
    }
    const std::vector<PersonId> houses = provisional_households(world, ap, demography_, today);
    const PersonId house = id <= houses.size() ? houses[id - 1] : kNobody;
    std::int32_t arms = 0;
    std::int32_t small = 0;
    std::int32_t errand_days = 0;
    for (const PersonId m : world.people().living()) {
        if (m > houses.size() || houses[m - 1] != house || house == kNobody) continue;
        const Person& q = all[m - 1];
        const std::int64_t q_age = People::age_years(q, today);
        if (q.mother == id && today - q.birth_day < ap.nursing_days) {
            a.reason = kBaby;
            return a;
        }
        if (m != id && needs_ != nullptr && needs_->bedridden(m)) {
            a.reason = kIllAtHome;
            return a;
        }
        if (m != id) {
            for (const Errand& e : errands_) {
                if (e.person == m) {
                    a.reason = kHouseOut;
                    return a;
                }
            }
        }
        if (m <= people_.size()) errand_days += people_[m - 1].errand_days;
        if (m != id && q_age >= ap.adult_age) ++arms;
        if (q_age < ap.work_age) ++small;
    }
    if (errand_days >= zp.house_errand_days) {
        a.reason = kEnough;
        return a;
    }
    if (arms == 0 && small > 0) {
        a.reason = kNoArms;
        return a;
    }
    const std::int32_t month = month_of(world.date().day_of_year);
    if (age >= ap.adult_age && month >= zp.harvest_from && month <= zp.harvest_to) {
        std::int32_t days = 0;
        std::int32_t doy = world.date().day_of_year;
        while (month_of(doy) <= zp.harvest_to && month_of(doy) >= zp.harvest_from && days < 400) {
            ++days;
            doy = (doy + 1) % kDaysPerYear;
        }
        a.reason = kHarvest;
        if (days > zp.later_max_days) return a;
        a.answer = kLater;
        a.delay = days;
    }
    Rng rng = world.stream(stream_key(kPurposeAnswer, id, static_cast<std::uint64_t>(today)));
    if (!rng.chance(yes_chance(id))) {
        a.answer = kNo;
        a.reason = kRather;
        a.delay = 0;
        return a;
    }
    if (a.answer != kLater) {
        a.answer = kYes;
        a.reason = kOk;
    }
    return a;
}

ZonesSystem::Answer ZonesSystem::offer_answer(const World& world, PersonId id, const Zone& zone) const {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const AgendaParams& ap = agenda_->data().params;
    Answer a;
    a.answer = kNo;
    const std::vector<PersonId> houses = provisional_households(world, ap, demography_, today);
    const PersonId house = id <= houses.size() ? houses[id - 1] : kNobody;
    for (const Zone& z : zones_) {
        if (!z.open || z.kind != kField || z.owner == kNobody || z.id == zone.id || z.owner > houses.size()) continue;
        if (houses[z.owner - 1] == house) {
            a.reason = kHasField;
            return a;
        }
    }
    std::int32_t arms = 0;
    for (const PersonId m : world.people().living()) {
        if (m > houses.size() || houses[m - 1] != house) continue;
        if (People::age_years(all[m - 1], today) >= ap.adult_age && !(needs_ != nullptr && needs_->bedridden(m))) ++arms;
    }
    if (arms == 0) {
        a.reason = kNoArms;
        return a;
    }
    // A field near the castro is not turned down "because" (P514): the far
    // one may be, for being far or by the house's trust.
    if (data_.sites[zone.site].minutes > data_.params.field_far_minutes) {
        Rng rng = world.stream(stream_key(kPurposeOffer, id, static_cast<std::uint64_t>(today)));
        if (rng.chance(data_.params.field_far_no)) {
            a.reason = kFar;
            return a;
        }
        if (!rng.chance(yes_chance(id))) {
            a.reason = kRather;
            return a;
        }
    }
    a.answer = kYes;
    a.reason = kOk;
    return a;
}

PersonId ZonesSystem::house_to_offer(const World& world, const Zone& zone, PersonId refused) const {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const AgendaParams& ap = agenda_->data().params;
    const std::vector<PersonId> houses = provisional_households(world, ap, demography_, today);
    const PersonId refused_house = refused != kNobody && refused <= houses.size() ? houses[refused - 1] : kNobody;
    // Per house of the castro: its first living member (by id), its arms and whether it has a field.
    std::vector<std::pair<PersonId, std::int32_t>> candidates;  // (first member, arms)
    std::vector<PersonId> seen;
    for (const PersonId m : world.people().living()) {
        if (m > houses.size() || all[m - 1].home != zone.settlement) continue;
        const PersonId h = houses[m - 1];
        if (h == kNobody || h == refused_house) continue;
        const bool adult = People::age_years(all[m - 1], today) >= ap.adult_age && !(needs_ != nullptr && needs_->bedridden(m));
        auto it = std::find(seen.begin(), seen.end(), h);
        if (it == seen.end()) {
            seen.push_back(h);
            candidates.emplace_back(m, adult ? 1 : 0);
        } else {
            candidates[static_cast<std::size_t>(it - seen.begin())].second += adult ? 1 : 0;
        }
    }
    // P1540: the houses whose last answer to a field of this site was «no».
    std::vector<std::pair<PersonId, bool>> answered;  // (house, its last answer was «no»)
    for (const Event& e : world.events().events()) {
        if (e.kind != event_kind::kZoneOffered || e.object == kNobody || e.object > houses.size()) continue;
        const Zone* offered = this->zone(static_cast<ZoneId>(e.subject));
        if (offered == nullptr || offered->site != zone.site || offered->settlement != zone.settlement) continue;
        const PersonId h = houses[e.object - 1];
        const bool no = (e.value & 0xFF) != kYes;
        auto it = std::find_if(answered.begin(), answered.end(), [&](const auto& a) { return a.first == h; });
        if (it == answered.end()) answered.emplace_back(h, no);
        else it->second = no;
    }
    PersonId best = kNobody;
    Fixed best_chance = Fixed::zero();
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (candidates[i].second == 0) continue;
        if (std::any_of(answered.begin(), answered.end(), [&](const auto& a) { return a.first == seen[i] && a.second; })) continue;
        if (yes_chance(candidates[i].first) <= Fixed::zero()) continue;  // the sure «no»
        bool has_field = false;
        for (const Zone& z : zones_) {
            if (z.open && z.kind == kField && z.owner != kNobody && z.owner <= houses.size() && houses[z.owner - 1] == seen[i]) {
                has_field = true;
                break;
            }
        }
        if (has_field) continue;
        const Fixed chance = yes_chance(candidates[i].first);
        if (best == kNobody || chance > best_chance) {
            best = candidates[i].first;
            best_chance = chance;
        }
    }
    return best;
}

// ------------------------------------------------------------------ orders

OrderResult ZonesSystem::on_order(World& world, const Order& order) {
    if (order.kind == order_kind::kCommandErrand && prestige_ == nullptr) return OrderResult::not_mine();
    if (!order_kind::is_zone(order.kind) && order.kind != order_kind::kCommandErrand) return OrderResult::not_mine();
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    const auto person_in = [&](std::int64_t id, SettlementId home) {
        return id > 0 && static_cast<std::uint64_t>(id) <= all.size() &&
               same_home_alive(all, static_cast<PersonId>(id), home);
    };
    const auto offer = [&](Zone& z, PersonId who) {
        const Answer a = offer_answer(world, who, z);
        world.record_event(event_kind::kZoneOffered, z.id, who, a.answer | (std::int64_t{a.reason} << 8));
        if (a.answer == kYes) z.owner = who;
    };
    switch (order.kind) {
        case order_kind::kZoneMark: {
            const SettlementId castro = order.target;
            if (!world.settlements().contains(castro) || agenda_ == nullptr || !agenda_->enabled()) {
                return OrderResult::rejected(order_reason::kInvalidTarget);
            }
            if (q[0] < 0 || q[0] >= static_cast<std::int64_t>(kKinds) || q[1] < 0 ||
                q[1] >= static_cast<std::int64_t>(data_.sites.size()) || q[3] < 0) {
                return OrderResult::rejected(order_reason::kInvalidParams);
            }
            const auto kind = static_cast<std::uint8_t>(q[0]);
            const auto site = static_cast<std::uint8_t>(q[1]);
            const ZoneKind& k = data_.kinds[kind];
            if (((static_cast<std::uint32_t>(data_.sites[site].kinds) >> kind) & 1U) == 0 || q[3] > k.max_people) {
                return OrderResult::rejected(order_reason::kInvalidParams);
            }
            if (q[2] != 0 && (kind != kField || !person_in(q[2], castro))) {
                return OrderResult::rejected(order_reason::kInvalidTarget);
            }
            std::int32_t open = 0;
            for (const Zone& z : zones_) {
                if (!z.open || z.settlement != castro) continue;
                ++open;
                if (kind != kField && z.kind == kind && z.site == site) return OrderResult::rejected(order_reason::kNotPossible);
            }
            if (kind == kField && fields_on(castro, site) >= fields_fit(site)) return OrderResult::rejected(order_reason::kNotPossible);
            if (open >= data_.params.max_zones) return OrderResult::rejected(order_reason::kNotPossible);
            enable(world, castro);
            Zone z;
            z.id = static_cast<ZoneId>(zones_.size() + 1);
            z.settlement = castro;
            z.kind = kind;
            z.site = site;
            z.people = static_cast<std::uint8_t>(q[3] > 0 ? q[3] : k.people);
            z.marked_day = today;
            if (k.model != kNoStock) z.stock = cap_of(z) * k.start_share;
            zones_.push_back(z);
            world.record_event(event_kind::kZoneMarked, z.id, castro,
                               kind | (std::int64_t{site} << 8) | (std::int64_t{z.people} << 16));
            if (q[2] != 0) offer(zones_.back(), static_cast<PersonId>(q[2]));
            return OrderResult::applied();
        }
        case order_kind::kZoneOffer:
        case order_kind::kZonePeople:
        case order_kind::kZoneRemove: {
            if (order.target == kNoZone || order.target > zones_.size() || !zones_[order.target - 1].open) {
                return OrderResult::rejected(order_reason::kInvalidTarget);
            }
            Zone& z = zones_[order.target - 1];
            if (order.kind == order_kind::kZoneOffer) {
                if (z.kind != kField) return OrderResult::rejected(order_reason::kNotPossible);
                if (!person_in(q[0], z.settlement)) return OrderResult::rejected(order_reason::kInvalidTarget);
                offer(z, static_cast<PersonId>(q[0]));
            } else if (order.kind == order_kind::kZonePeople) {
                if (q[0] < 0 || q[0] > data_.kinds[z.kind].max_people) return OrderResult::rejected(order_reason::kInvalidParams);
                z.people = static_cast<std::uint8_t>(q[0]);
                world.record_event(event_kind::kZoneChanged, z.id, 0, kChangePeople | (q[0] << 8));
            } else {
                z.open = false;
                world.record_event(event_kind::kZoneChanged, z.id, 0, kChangeRemoved);
            }
            return OrderResult::applied();
        }
        case order_kind::kErrand:
        case order_kind::kCommandErrand: {
            const PersonId id = order.target;
            if (id == kNobody || id > all.size() || all[id - 1].is_dead() || all[id - 1].home == kNoSettlement ||
                agenda_ == nullptr || !agenda_->enabled()) {
                return OrderResult::rejected(order_reason::kInvalidTarget);
            }
            if (q[0] < 0 || q[0] >= static_cast<std::int64_t>(kErrands) || q[1] < 0 || q[1] >= 32 || q[2] < 1 ||
                q[2] > data_.params.max_errand_days || q[3] != 0) {
                return OrderResult::rejected(order_reason::kInvalidParams);
            }
            const auto kind = static_cast<std::uint8_t>(q[0]);
            const auto place = static_cast<std::uint8_t>(q[1]);
            if (((data_.errands[kind].places >> place) & 1U) == 0) return OrderResult::rejected(order_reason::kInvalidParams);
            const SettlementId home = all[id - 1].home;
            if (order.kind == order_kind::kCommandErrand && !prestige_->enabled_for(home)) {
                return OrderResult::rejected(order_reason::kNotPossible);
            }
            enable(world, home);
            Answer a = errand_answer(world, id, kind, place);
            const std::uint32_t what = kind | (std::uint32_t{place} << 8) | (static_cast<std::uint32_t>(q[2]) << 16);
            // Mandar (order 750, ADR 0062): the person said no to this errand
            // in the last week for a reason of will (P651); unless something
            // that cannot be commanded happened since (in bed, a baby...), they
            // go because the player commands it, for its price in prestige.
            std::int32_t price = -1;
            if (order.kind == order_kind::kCommandErrand) {
                for (const Errand& e : errands_) {
                    if (e.person == id) {
                        world.record_event(event_kind::kCommandFailed, id, order.id, kAlreadyOut);
                        return OrderResult::rejected(order_reason::kDeclined);
                    }
                }
                const std::optional<OpenRefusal> refused = open_refusal(world, id, today - 1);
                if (!refused || (refused->what & 0xFFU) != kind) return OrderResult::rejected(order_reason::kNotPossible);
                // A command that fails is not a new answer (P685): no new "no"
                // is recorded, the text tells why from kCommandFailed.
                if (a.answer == kNo && !PrestigeSystem::commandable(a.reason)) {
                    world.record_event(event_kind::kCommandFailed, id, order.id, a.reason);
                    return OrderResult::rejected(order_reason::kDeclined);
                }
                price = prestige_->command_price(world, id, refused->reason);
                if (price < 0 || prestige_->can_spend(world, home, price, prestige_code::kListened) != order_reason::kNone) {
                    return OrderResult::rejected(order_reason::kNotPossible);
                }
                a.answer = kCommanded;
                a.reason = refused->reason;
                a.delay = 0;
            }
            world.record_event(event_kind::kErrandAnswer, id, what,
                               a.answer | (std::int64_t{a.reason} << 8) | (std::int64_t{a.delay} << 16));
            if (a.answer == kNo) return OrderResult::rejected(order_reason::kDeclined);
            if (a.answer == kCommanded) {
                world.record_event(event_kind::kPrestigeSpent, home, id,
                                   event_kind::prestige_value(price, prestige_code::kCommanded));
            }
            Errand e;
            e.person = id;
            e.kind = kind;
            e.place = place;
            e.start_day = today + a.delay;
            e.days = static_cast<std::int32_t>(q[2]);
            errands_.push_back(e);
            return OrderResult::applied();
        }
        case order_kind::kErrandRecall: {
            for (std::size_t i = 0; i < errands_.size(); ++i) {
                Errand& e = errands_[i];
                if (e.person != order.target) continue;
                if (e.start_day > today) {
                    errands_.erase(errands_.begin() + static_cast<std::ptrdiff_t>(i));
                } else {
                    e.days = static_cast<std::int32_t>(today - e.start_day + 1);
                    e.recalled = true;
                }
                return OrderResult::applied();
            }
            return OrderResult::rejected(order_reason::kInvalidTarget);
        }
        default:
            break;
    }
    return OrderResult::rejected(order_reason::kInvalidParams);
}

// ------------------------------------------------------------------ views

std::pair<Fixed, Fixed> ZonesSystem::season_range(const Zone& zone, std::int32_t month, const AgendaSystem& agenda) const {
    const ZoneKind& k = data_.kinds[zone.kind];
    const std::int32_t people = std::max<std::int32_t>(1, zone.people);
    const std::int32_t walk = walk_minutes(zone);
    const std::int32_t slots = std::popcount(static_cast<unsigned>(k.slot_mask));
    Fixed low;
    Fixed high;
    for (std::int32_t i = 0; i < 3; ++i) {
        const std::int32_t m = (month + i) % 12;
        if (!k.in_season(m)) continue;
        std::int32_t minutes = 0;
        for (std::size_t s = 0; s < 2; ++s) {
            if (((k.slot_mask >> s) & 1U) != 0) minutes += agenda.slot_minutes(s, m);
        }
        minutes = std::max(0, minutes - 2 * walk * (slots == 2 ? 1 : slots));
        const Fixed person_minutes = Fixed::from_int(30 * people * minutes);
        if (k.unit == kDays) {
            low += person_minutes * kPerMinute;
            high += person_minutes * kPerMinute;
            continue;
        }
        const Fixed f = data_.sites[zone.site].quality * k.month_factor[static_cast<std::size_t>(m)] * kPerMinute;
        low += person_minutes * k.rate_min * f;
        high += person_minutes * k.rate_max * f;
    }
    if (k.model == kLogistic) {
        const Fixed cap = cap_of(zone);
        if (cap > Fixed::zero() && k.start_share > Fixed::zero()) {
            const Fixed factor = std::min(Fixed::lit(1.2), fixed_sqrt(fixed_div(fixed_div(zone.stock, cap), k.start_share)));
            low = low * factor;
            high = high * factor;
        }
        // Never more than the prudent quota left this year... shown as the cap.
    }
    return {low, high};
}

std::vector<OrderRequest> ZonesSystem::suggested(const World& world, SettlementId settlement, std::int64_t day) const {
    std::vector<OrderRequest> orders;
    for (std::size_t kind = 0; kind < kKinds; ++kind) {
        const ZoneKind& k = data_.kinds[kind];
        if (k.command != kDirect || k.people == 0) continue;
        const std::optional<std::uint8_t> best = help_site(static_cast<std::uint8_t>(kind));
        if (!best) continue;
        bool marked = false;
        for (const Zone& z : zones_) marked = marked || (z.open && z.settlement == settlement && z.kind == kind);
        if (marked) continue;
        if (!best) continue;
        OrderRequest r;
        r.day = day;
        r.kind = order_kind::kZoneMark;
        r.target = settlement;
        r.params = {static_cast<std::int64_t>(kind), static_cast<std::int64_t>(*best), 0, 0};
        orders.push_back(r);
    }
    // A field for each house without one, the nearest sites first, as many as
    // fit on each (hectareas_campo_casa).
    if (agenda_ != nullptr) {
        std::vector<std::uint8_t> field_sites;
        for (std::size_t s = 0; s < data_.sites.size(); ++s) {
            if (((static_cast<std::uint32_t>(data_.sites[s].kinds) >> kField) & 1U) != 0) field_sites.push_back(static_cast<std::uint8_t>(s));
        }
        std::stable_sort(field_sites.begin(), field_sites.end(), [&](std::uint8_t a, std::uint8_t b) {
            return data_.sites[a].minutes < data_.sites[b].minutes;
        });
        std::vector<std::int32_t> room(data_.sites.size(), 0);
        for (const std::uint8_t s : field_sites) room[s] = fields_fit(s) - fields_on(settlement, s);
        const std::vector<PersonId> houses =
            provisional_households(world, agenda_->data().params, demography_, world.days_elapsed());
        const std::span<const Person> all = world.people().all();
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home != settlement || id > houses.size() || houses[id - 1] != id) continue;
            bool has_field = false;
            for (const Zone& z : zones_) {
                has_field = has_field || (z.open && z.kind == kField && z.owner != kNobody && z.owner <= houses.size() &&
                                          houses[z.owner - 1] == id);
            }
            if (has_field) continue;
            const auto site = std::find_if(field_sites.begin(), field_sites.end(), [&](std::uint8_t s) { return room[s] > 0; });
            if (site == field_sites.end()) break;
            --room[*site];
            OrderRequest r;
            r.day = day;
            r.kind = order_kind::kZoneMark;
            r.target = settlement;
            r.params = {kField, static_cast<std::int64_t>(*site), static_cast<std::int64_t>(id), 0};
            orders.push_back(r);
        }
    }
    return orders;
}

std::int32_t ZonesSystem::fields_fit(std::uint8_t site) const noexcept {
    if (site >= data_.sites.size() || data_.params.field_ha <= Fixed::zero()) return 0;
    return std::max<std::int32_t>(1, static_cast<std::int32_t>(std::min<std::int64_t>(64, fixed_div(data_.sites[site].hectares, data_.params.field_ha).floor_int())));
}

std::int32_t ZonesSystem::fields_on(SettlementId settlement, std::uint8_t site) const noexcept {
    std::int32_t n = 0;
    for (const Zone& z : zones_) n += z.open && z.settlement == settlement && z.kind == kField && z.site == site ? 1 : 0;
    return n;
}

std::optional<std::uint8_t> ZonesSystem::nearest_site(std::uint8_t kind, std::uint8_t place) const noexcept {
    std::optional<std::uint8_t> best;
    for (std::size_t s = 0; s < data_.sites.size(); ++s) {
        const ZoneSite& site = data_.sites[s];
        if (((static_cast<std::uint32_t>(site.kinds) >> kind) & 1U) == 0) continue;
        if (place != kNoPlace && site.place != place) continue;
        const auto id = static_cast<std::uint8_t>(s);
        if (!best) {
            best = id;
            continue;
        }
        // First a site with room for the kind (half the hectares it needs, for
        // kinds with a stock: a 15 ha wood is no hunting ground), then a near one.
        const bool room = site_has_room(kind, id);
        const bool best_room = site_has_room(kind, *best);
        if (room != best_room) {
            if (room) best = id;
            continue;
        }
        const bool near = site_near(id);
        const bool best_near = site_near(*best);
        if (near != best_near) {
            if (near) best = id;
            continue;
        }
        const Fixed a = site_score(kind, id);
        const Fixed b = site_score(kind, *best);
        if (a > b || (a == b && site.minutes < data_.sites[*best].minutes)) best = id;
    }
    return best;
}

std::optional<std::uint8_t> ZonesSystem::help_site(std::uint8_t kind) const noexcept {
    std::optional<std::uint8_t> best;     // best score among the near sites with room
    std::optional<std::uint8_t> nearest;  // fallback: the nearest site of the kind
    for (std::size_t s = 0; s < data_.sites.size(); ++s) {
        const ZoneSite& site = data_.sites[s];
        if (((static_cast<std::uint32_t>(site.kinds) >> kind) & 1U) == 0) continue;
        const auto id = static_cast<std::uint8_t>(s);
        if (!nearest || site.minutes < data_.sites[*nearest].minutes) nearest = id;
        if (site.minutes > data_.params.zone_far_minutes || !site_has_room(kind, id)) continue;
        if (!best) {
            best = id;
            continue;
        }
        const Fixed a = site_score(kind, id);
        const Fixed b = site_score(kind, *best);
        if (a > b || (a == b && site.minutes < data_.sites[*best].minutes)) best = id;
    }
    return best ? best : nearest;
}

bool ZonesSystem::site_has_room(std::uint8_t kind, std::uint8_t site) const noexcept {
    const ZoneKind& k = data_.kinds[kind];
    return k.model == kNoStock || data_.sites[site].hectares * Fixed::from_int(2) >= k.useful_ha;
}

Fixed ZonesSystem::site_score(std::uint8_t kind, std::uint8_t site) const noexcept {
    constexpr std::int32_t kHalfDay = 210;  // minutes of work in a slot, for the comparison only
    const ZoneSite& s = data_.sites[site];
    const ZoneKind& k = data_.kinds[kind];
    // The help counts the walk through the path as it is (ADR 0075): a closed path weighs.
    const std::int32_t minutes =
        mountain_ != nullptr ? mountain_->path_minutes(mountain_->settlement(), site, s.minutes) : s.minutes;
    Fixed score = fixed_div(s.quality * Fixed::from_int(kHalfDay), Fixed::from_int(kHalfDay + 2 * minutes));
    if (k.model != kNoStock && k.useful_ha > Fixed::zero()) score = score * std::min(Fixed::one(), fixed_div(s.hectares, k.useful_ha));
    return score;
}

// ------------------------------------------------------------------ state

std::uint64_t ZonesSystem::state_hash() const noexcept {
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, castros_.size());
    for (const CastroZones& c : castros_) {
        h = hash_mix(h, c.id);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.season)));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.year)));
        for (std::size_t k = 0; k < kKinds; ++k) {
            h = hash_mix(h, static_cast<std::uint64_t>(c.stock[k].raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(c.minutes[k]));
            h = hash_mix(h, static_cast<std::uint64_t>(c.walk[k]));
            h = hash_mix(h, static_cast<std::uint64_t>(c.slots[k]));
            h = hash_mix(h, static_cast<std::uint64_t>(c.yield[k].raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(c.year_taken[k].raw()));
        }
        h = hash_mix(h, static_cast<std::uint64_t>(c.wood.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(c.stone.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(c.wood_burnt.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(c.kcal_brought));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.houses)));
        h = hash_mix(h, c.hearths.size());
        for (const auto& [house, level] : c.hearths) {
            h = hash_mix(h, house);
            h = hash_mix(h, level);
        }
        h = hash_mix(h, static_cast<std::uint64_t>(c.run_minutes));
        h = hash_mix(h, static_cast<std::uint64_t>(c.run_slots));
        h = hash_mix(h, static_cast<std::uint64_t>(c.poor_nights));
        h = hash_mix(h, static_cast<std::uint64_t>(c.cold_nights));
        h = hash_mix(h, static_cast<std::uint64_t>(c.acorn_factor.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.acorn_year)));
        h = hash_mix(h, static_cast<std::uint64_t>(c.acorn_kcal));
        h = hash_mix(h, c.acorn_full.size());
        for (const PersonId house : c.acorn_full) h = hash_mix(h, house);
        if (c.plenty != 0) h = hash_mix(h, c.plenty);  // P1352: only while some store is over its line
    }
    h = hash_mix(h, zones_.size());
    for (const Zone& z : zones_) {
        h = hash_mix(h, z.settlement);
        h = hash_mix(h, z.kind);
        h = hash_mix(h, z.site);
        h = hash_mix(h, z.people);
        h = hash_mix(h, z.open ? 1U : 0U);
        h = hash_mix(h, z.owner);
        h = hash_mix(h, static_cast<std::uint64_t>(z.marked_day));
        h = hash_mix(h, static_cast<std::uint64_t>(z.stock.raw()));
        h = hash_mix(h, z.word);
        h = hash_mix(h, static_cast<std::uint64_t>(z.season_minutes));
        h = hash_mix(h, static_cast<std::uint64_t>(z.season_walk));
        h = hash_mix(h, static_cast<std::uint64_t>(z.season_slots));
        h = hash_mix(h, static_cast<std::uint64_t>(z.season_yield.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(z.year_taken.raw()));
        for (std::size_t s = 0; s < 2; ++s) {
            h = hash_mix(h, z.asked[s]);
            h = hash_mix(h, z.got[s]);
            h = hash_mix(h, z.why[s]);
            h = hash_mix(h, z.busy[s]);
        }
    }
    h = hash_mix(h, errands_.size());
    for (const Errand& e : errands_) {
        h = hash_mix(h, e.person);
        h = hash_mix(h, e.kind);
        h = hash_mix(h, e.place);
        h = hash_mix(h, static_cast<std::uint64_t>(e.start_day));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(e.days)));
        h = hash_mix(h, static_cast<std::uint64_t>(e.carried.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(e.minutes));
        h = hash_mix(h, e.recalled ? 1U : 0U);
    }
    h = hash_mix(h, people_.size());
    for (const PersonZones& p : people_) {
        h = hash_mix(h, static_cast<std::uint64_t>(p.pending));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(p.turns)));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(p.errand_days)));
        h = hash_mix(h, static_cast<std::uint64_t>(p.pending_acorns));
    }
    return h;
}

void ZonesSystem::save(Writer& out) const {
    out.u32(static_cast<std::uint32_t>(castros_.size()));
    if (castros_.empty()) return;
    for (const CastroZones& c : castros_) {
        out.u32(c.id);
        out.i32(c.season);
        out.i32(c.year);
        for (std::size_t k = 0; k < kKinds; ++k) {
            out.i64(c.stock[k].raw());
            out.i64(c.minutes[k]);
            out.i64(c.walk[k]);
            out.i64(c.slots[k]);
            out.i64(c.yield[k].raw());
            out.i64(c.year_taken[k].raw());
        }
        out.i64(c.wood.raw());
        out.i64(c.stone.raw());
        out.i64(c.wood_burnt.raw());
        out.i64(c.kcal_brought);
    }
    out.u32(static_cast<std::uint32_t>(zones_.size()));
    for (const Zone& z : zones_) {
        out.u32(z.settlement);
        out.u8(z.kind);
        out.u8(z.site);
        out.u8(z.people);
        out.boolean(z.open);
        out.u32(z.owner);
        out.i64(z.marked_day);
        out.i64(z.stock.raw());
        out.u8(z.word);
        out.i64(z.season_minutes);
        out.i64(z.season_walk);
        out.i64(z.season_slots);
        out.i64(z.season_yield.raw());
        out.i64(z.year_taken.raw());
        for (std::size_t s = 0; s < 2; ++s) {
            out.u8(z.asked[s]);
            out.u8(z.got[s]);
            out.u8(z.why[s]);
            out.u8(z.busy[s]);
        }
    }
    out.u32(static_cast<std::uint32_t>(errands_.size()));
    for (const Errand& e : errands_) {
        out.u32(e.person);
        out.u8(e.kind);
        out.u8(e.place);
        out.i64(e.start_day);
        out.i32(e.days);
        out.i64(e.carried.raw());
        out.i64(e.minutes);
        out.boolean(e.recalled);
    }
    out.u32(static_cast<std::uint32_t>(people_.size()));
    for (const PersonZones& p : people_) {
        out.i64(p.pending);
        out.i32(p.turns);
        out.i32(p.errand_days);
    }
    // Second part (P510): the woodpile's houses, hearths and counters. A block
    // of before it ends at the people and still loads.
    for (const CastroZones& c : castros_) {
        out.i32(c.houses);
        out.u32(static_cast<std::uint32_t>(c.hearths.size()));
        for (const auto& [house, level] : c.hearths) {
            out.u32(house);
            out.u8(level);
        }
        out.i64(c.run_minutes);
        out.i64(c.run_slots);
        out.i64(c.poor_nights);
        out.i64(c.cold_nights);
        out.i64(c.acorn_factor.raw());
        out.i32(c.acorn_year);
        out.i64(c.acorn_kcal);
        out.u32(static_cast<std::uint32_t>(c.acorn_full.size()));
        for (const PersonId house : c.acorn_full) out.u32(house);
    }
    // The acorns brought today, for the stores tomorrow (P512): (person, kcal).
    std::uint32_t with_acorns = 0;
    for (const PersonZones& p : people_) with_acorns += p.pending_acorns != 0 ? 1U : 0U;
    out.u32(with_acorns);
    for (std::size_t i = 0; i < people_.size(); ++i) {
        if (people_[i].pending_acorns == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.i64(people_[i].pending_acorns);
    }
    // Third part (P1352): the stores over their line, only if any (one of before loads).
    bool plenty = false;
    for (const CastroZones& c : castros_) plenty = plenty || c.plenty != 0;
    if (plenty) {
        for (const CastroZones& c : castros_) out.u8(c.plenty);
    }
}

bool ZonesSystem::load(Reader& in) {
    constexpr std::int64_t kMaxAmount = std::int64_t{1} << 56;  // raw or plain: far from overflowing
    constexpr std::uint32_t kMaxCount = 10'000'000;
    const auto amount_ok = [&](std::int64_t v) { return v >= 0 && v <= kMaxAmount; };
    const std::uint32_t count = in.u32();
    if (!in.ok() || count > kMaxCount || count > in.remaining() / 8 + 1) return false;
    std::vector<CastroZones> castros(count);
    std::vector<Zone> zones;
    std::vector<Errand> errands;
    std::vector<PersonZones> people;
    if (count > 0) {
        for (CastroZones& c : castros) {
            c.id = in.u32();
            c.season = in.i32();
            c.year = in.i32();
            for (std::size_t k = 0; k < kKinds; ++k) {
                c.stock[k] = Fixed::from_raw(in.i64());
                c.minutes[k] = in.i64();
                c.walk[k] = in.i64();
                c.slots[k] = in.i64();
                c.yield[k] = Fixed::from_raw(in.i64());
                c.year_taken[k] = Fixed::from_raw(in.i64());
                if (!amount_ok(c.stock[k].raw()) || !amount_ok(c.minutes[k]) || !amount_ok(c.walk[k]) ||
                    !amount_ok(c.slots[k]) || !amount_ok(c.yield[k].raw()) || !amount_ok(c.year_taken[k].raw())) {
                    return false;
                }
            }
            c.wood = Fixed::from_raw(in.i64());
            c.stone = Fixed::from_raw(in.i64());
            c.wood_burnt = Fixed::from_raw(in.i64());
            c.kcal_brought = in.i64();
            if (!in.ok() || c.id == kNoSettlement || c.season < 0 || c.season > 3 || !amount_ok(c.wood.raw()) ||
                !amount_ok(c.stone.raw()) || !amount_ok(c.wood_burnt.raw()) || !amount_ok(c.kcal_brought)) {
                return false;
            }
        }
        for (std::size_t i = 1; i < castros.size(); ++i) {
            if (castros[i - 1].id >= castros[i].id) return false;
        }
        const std::uint32_t nz = in.u32();
        if (!in.ok() || nz > in.remaining() / 64) return false;
        zones.resize(nz);
        for (std::size_t i = 0; i < zones.size(); ++i) {
            Zone& z = zones[i];
            z.id = static_cast<ZoneId>(i + 1);
            z.settlement = in.u32();
            z.kind = in.u8();
            z.site = in.u8();
            z.people = in.u8();
            z.open = in.boolean();
            z.owner = in.u32();
            z.marked_day = in.i64();
            z.stock = Fixed::from_raw(in.i64());
            z.word = in.u8();
            z.season_minutes = in.i64();
            z.season_walk = in.i64();
            z.season_slots = in.i64();
            z.season_yield = Fixed::from_raw(in.i64());
            z.year_taken = Fixed::from_raw(in.i64());
            for (std::size_t s = 0; s < 2; ++s) {
                z.asked[s] = in.u8();
                z.got[s] = in.u8();
                z.why[s] = in.u8();
                z.busy[s] = in.u8();
                if (z.why[s] > kWhyPlenty) return false;
            }
            if (!in.ok() || z.kind >= kKinds || z.site >= data_.sites.size() ||
                ((static_cast<std::uint32_t>(data_.sites[z.site].kinds) >> z.kind) & 1U) == 0 || z.people > data_.kinds[z.kind].max_people ||
                z.word > kQuotaDone || z.marked_day < 0 || z.marked_day > (std::int64_t{1} << 40) ||
                !amount_ok(z.stock.raw()) || !amount_ok(z.season_minutes) || !amount_ok(z.season_walk) ||
                !amount_ok(z.season_slots) || !amount_ok(z.season_yield.raw()) || !amount_ok(z.year_taken.raw()) ||
                (z.owner != kNobody && z.kind != kField)) {
                return false;
            }
            if (std::none_of(castros.begin(), castros.end(), [&](const CastroZones& c) { return c.id == z.settlement; })) {
                return false;
            }
        }
        const std::uint32_t ne = in.u32();
        if (!in.ok() || ne > in.remaining() / 32) return false;
        errands.resize(ne);
        for (Errand& e : errands) {
            e.person = in.u32();
            e.kind = in.u8();
            e.place = in.u8();
            e.start_day = in.i64();
            e.days = in.i32();
            e.carried = Fixed::from_raw(in.i64());
            e.minutes = in.i64();
            e.recalled = in.boolean();
            if (!in.ok() || e.person == kNobody || e.kind >= kErrands || e.place >= 32 ||
                ((data_.errands[e.kind].places >> e.place) & 1U) == 0 || e.days < 1 ||
                e.days > data_.params.max_errand_days || e.start_day < 0 || e.start_day > (std::int64_t{1} << 40) ||
                !amount_ok(e.carried.raw()) || !amount_ok(e.minutes)) {
                return false;
            }
        }
        const std::uint32_t np = in.u32();
        if (!in.ok() || np > in.remaining() / 16) return false;
        people.resize(np);
        for (PersonZones& p : people) {
            p.pending = in.i64();
            p.turns = in.i32();
            p.errand_days = in.i32();
            if (!in.ok() || !amount_ok(p.pending) || p.turns < 0 || p.errand_days < 0) return false;
        }
        if (in.ok() && !in.at_end()) {
            for (CastroZones& c : castros) {
                c.houses = in.i32();
                const std::uint32_t nh = in.u32();
                if (!in.ok() || c.houses < 0 || c.houses > 1'000'000 || nh > static_cast<std::uint32_t>(c.houses) ||
                    nh > in.remaining() / 5) {
                    return false;
                }
                c.hearths.resize(nh);
                for (auto& [house, level] : c.hearths) {
                    house = in.u32();
                    level = in.u8();
                    if (!in.ok() || house == kNobody || (level != kFirePoor && level != kFireNone)) return false;
                }
                for (std::size_t i = 1; i < c.hearths.size(); ++i) {
                    if (c.hearths[i - 1].first >= c.hearths[i].first) return false;
                }
                c.run_minutes = in.i64();
                c.run_slots = in.i64();
                c.poor_nights = in.i64();
                c.cold_nights = in.i64();
                c.acorn_factor = Fixed::from_raw(in.i64());
                c.acorn_year = in.i32();
                c.acorn_kcal = in.i64();
                const std::uint32_t full = in.u32();
                if (!in.ok() || full > static_cast<std::uint32_t>(c.houses) + 64 || full > in.remaining() / 4) return false;
                c.acorn_full.resize(full);
                for (PersonId& house : c.acorn_full) house = in.u32();
                for (std::size_t i = 0; i < c.acorn_full.size(); ++i) {
                    if (c.acorn_full[i] == kNobody || (i > 0 && c.acorn_full[i - 1] >= c.acorn_full[i])) return false;
                }
                if (!in.ok() || !amount_ok(c.run_minutes) || !amount_ok(c.run_slots) || !amount_ok(c.poor_nights) ||
                    !amount_ok(c.cold_nights) || c.acorn_factor < Fixed::zero() || c.acorn_factor > Fixed::from_int(5) ||
                    !amount_ok(c.acorn_kcal)) {
                    return false;
                }
            }
            const std::uint32_t with_acorns = in.u32();
            if (!in.ok() || with_acorns > people.size()) return false;
            PersonId last = kNobody;
            for (std::uint32_t i = 0; i < with_acorns; ++i) {
                const PersonId id = in.u32();
                const std::int64_t kcal = in.i64();
                if (!in.ok() || id <= last || id > people.size() || kcal <= 0 || !amount_ok(kcal)) return false;
                people[id - 1].pending_acorns = kcal;
                last = id;
            }
            if (in.ok() && !in.at_end()) {
                constexpr unsigned kBits = (1U << kWood) | (1U << kStone);
                for (CastroZones& c : castros) {
                    c.plenty = in.u8();
                    if (!in.ok() || (c.plenty & ~kBits) != 0U) return false;
                }
            }
        }
    }
    if (!in.ok()) return false;
    castros_ = std::move(castros);
    zones_ = std::move(zones);
    errands_ = std::move(errands);
    people_ = std::move(people);
    pending_ids_.clear();
    for (std::size_t i = 0; i < people_.size(); ++i) {
        if (people_[i].pending != 0 || people_[i].pending_acorns != 0) pending_ids_.push_back(static_cast<PersonId>(i + 1));
    }
    worked_.clear();
    slot_site_.clear();
    return true;
}

}  // namespace galsim
