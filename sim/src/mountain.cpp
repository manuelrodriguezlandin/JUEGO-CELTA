// The mountain that comes back, M1a (ADR 0075). See mountain.hpp.

#include "galsim/mountain.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <iterator>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/prestige.hpp"
#include "galsim/serialization.hpp"

namespace galsim {

using namespace mountain_code;

namespace {

MountainLoadResult fail(std::string message) {
    MountainLoadResult result;
    result.error = "monte: " + std::move(message);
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

using MP = MountainParams;
struct ParamDef {
    std::string_view id;
    std::string_view unit;
    std::int32_t lo;
    std::int32_t hi;
    bool integer;
    void (*set)(MP&, Fixed);
};

// Twin of MOUNTAIN_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamDef kParameters[] = {
    {"etapa1_dias", "dias", 1, 3650, true, [](MP& p, Fixed v) { p.stage1_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa2_dias", "dias", 1, 7300, true, [](MP& p, Fixed v) { p.stage2_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa3_anios_min", "anios", 1, 40, true, [](MP& p, Fixed v) { p.stage3_years_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa3_anios_max", "anios", 1, 40, true, [](MP& p, Fixed v) { p.stage3_years_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"acelera_factor", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.accelerate = v; }},
    {"trozo_ha", "hectareas", 1, 1000, false, [](MP& p, Fixed v) { p.patch_ha = v; }},
    {"trozos_max", "trozos", 1, 6, true, [](MP& p, Fixed v) { p.patches_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"carga_freno", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.brake_load = v; }},
    {"carga_freno_cabras", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.brake_goats = v; }},
    {"carga_vecino", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.neighbour_load = v; }},
    {"rozadores", "personas", 1, 8, true, [](MP& p, Fixed v) { p.clearers = static_cast<std::int32_t>(v.floor_int()); }},
    {"rozar_edad_min", "anios", 6, 40, true, [](MP& p, Fixed v) { p.clear_age_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"rozar_edad_max", "anios", 30, 100, true, [](MP& p, Fixed v) { p.clear_age_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"jornadas_ha_1", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[1] = v; }},
    {"jornadas_ha_2", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[2] = v; }},
    {"jornadas_ha_3", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[3] = v; }},
    {"jornadas_ha_4", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[4] = v; }},
    {"cosecha_etapa1", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.first_harvest = v; }},
    {"pasto_etapa_0", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[0] = v; }},
    {"pasto_etapa_1", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[1] = v; }},
    {"pasto_etapa_2", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[2] = v; }},
    {"pasto_etapa_3", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[3] = v; }},
    {"pasto_castro_min", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture_min = v; }},
    {"pasto_castro_max", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture_max = v; }},
    {"senda_abierta_dias", "dias", 1, 31, true, [](MP& p, Fixed v) { p.path_open_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_tapada_dias", "dias", 31, 3650, true, [](MP& p, Fixed v) { p.path_covered_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_cerrada_dias", "dias", 31, 7300, true, [](MP& p, Fixed v) { p.path_closed_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_bosque_factor", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_wood_factor = v; }},
    {"senda_factor_estrecha", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kNarrow] = v; }},
    {"senda_factor_tapada", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kCovered] = v; }},
    {"senda_factor_cerrada", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kClosed] = v; }},
    // M1b, the burn (monte.md §10.6-§10.7)
    {"quema_mes_desde", "mes", 1, 12, true, [](MP& p, Fixed v) { p.burn_month_from = static_cast<std::int32_t>(v.floor_int()); }},
    {"quema_mes_hasta", "mes", 1, 12, true, [](MP& p, Fixed v) { p.burn_month_to = static_cast<std::int32_t>(v.floor_int()); }},
    {"dias_secos_min", "dias", 0, 30, true, [](MP& p, Fixed v) { p.dry_days_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"sequia_dias", "dias", 1, 60, true, [](MP& p, Fixed v) { p.drought_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"gente_min", "personas", 1, 12, true, [](MP& p, Fixed v) { p.crew_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"gente_buena", "personas", 1, 12, true, [](MP& p, Fixed v) { p.crew_good = static_cast<std::int32_t>(v.floor_int()); }},
    {"gente_max", "personas", 1, 12, true, [](MP& p, Fixed v) { p.crew_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"gente_casa", "personas", 1, 12, true, [](MP& p, Fixed v) { p.crew_house = static_cast<std::int32_t>(v.floor_int()); }},
    {"pasto_quemado", "proporcion", 1, 3, false, [](MP& p, Fixed v) { p.burnt_pasture = v; }},
    {"pasto_desde_dia", "dias", 0, 120, true, [](MP& p, Fixed v) { p.pasture_from_day = static_cast<std::int32_t>(v.floor_int()); }},
    {"pasto_hasta_mes", "mes", 1, 12, true, [](MP& p, Fixed v) { p.pasture_until_month = static_cast<std::int32_t>(v.floor_int()); }},
    {"pasto_hasta_dia", "dia", 1, 31, true, [](MP& p, Fixed v) { p.pasture_until_day = static_cast<std::int32_t>(v.floor_int()); }},
    {"caza_factor", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.hunt_factor = v; }},
    {"caza_dias", "dias", 0, 365, true, [](MP& p, Fixed v) { p.hunt_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"campo_monte_reabrir", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.field_reopen = v; }},
    {"suelo_quemas", "quemas", 2, 3, true, [](MP& p, Fixed v) { p.soil_burns = static_cast<std::int32_t>(v.floor_int()); }},
    {"suelo_dias", "dias", 1, 7300, true, [](MP& p, Fixed v) { p.soil_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"suelo_perdida", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.soil_loss = v; }},
    {"suelo_tope", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.soil_cap = v; }},
    {"costumbre_anios_min", "anios", 1, 40, true, [](MP& p, Fixed v) { p.custom_years_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"vecino_quema_prob", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.neighbour_burn = v; }},
    {"senda_jornadas_10min", "jornadas", 0, 50, false, [](MP& p, Fixed v) { p.path_days_10min = v; }},
    {"rozadores_orden", "personas", 1, 8, true, [](MP& p, Fixed v) { p.clearers_order = static_cast<std::int32_t>(v.floor_int()); }},
    // M1c, the fire that escapes (monte.md §10.6-§10.7)
    {"escape_base", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.escape_base = v; }},
    {"escape_combustible_0", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_fuel[0] = v; }},
    {"escape_combustible_1", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_fuel[1] = v; }},
    {"escape_combustible_2", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_fuel[2] = v; }},
    {"escape_combustible_3", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_fuel[3] = v; }},
    {"escape_bosque", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_wood = v; }},
    {"escape_tejado", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_roof = v; }},
    {"escape_vecino", "factor", 0, 5, false, [](MP& p, Fixed v) { p.escape_neighbour = v; }},
    {"escape_viento", "factor", 1, 10, false, [](MP& p, Fixed v) { p.escape_wind = v; }},
    {"escape_sequia", "factor", 1, 10, false, [](MP& p, Fixed v) { p.escape_drought = v; }},
    {"escape_poca_gente", "factor", 1, 10, false, [](MP& p, Fixed v) { p.escape_few = v; }},
    {"escape_mucha_gente", "factor", 0, 1, false, [](MP& p, Fixed v) { p.escape_many = v; }},
    {"escape_sin_cortafuegos", "factor", 1, 10, false, [](MP& p, Fixed v) { p.escape_no_firebreak = v; }},
    {"escape_segunda_vuelta", "factor", 0, 1, false, [](MP& p, Fixed v) { p.escape_second = v; }},
    {"escape_por_rio", "factor", 0, 1, false, [](MP& p, Fixed v) { p.escape_river = v; }},
    {"gente_poca", "personas", 1, 12, true, [](MP& p, Fixed v) { p.crew_few = static_cast<std::int32_t>(v.floor_int()); }},
    {"siembra_perdida_min", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.sown_loss_min = v; }},
    {"siembra_perdida_max", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.sown_loss_max = v; }},
    {"bosque_lena_perdida", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.wood_loss = v; }},
    {"prestigio_escape", "puntos", -100, 0, true, [](MP& p, Fixed v) { p.prestige_escape = static_cast<std::int32_t>(v.floor_int()); }},
    {"confianza_escape", "puntos", -100, 0, true, [](MP& p, Fixed v) { p.trust_escape = static_cast<std::int32_t>(v.floor_int()); }},
    {"peso_campo_sembrado", "peso", 1, 4, true, [](MP& p, Fixed v) { p.weight_sown = static_cast<std::int32_t>(v.floor_int()); }},
    {"peso_campo", "peso", 1, 4, true, [](MP& p, Fixed v) { p.weight_field = static_cast<std::int32_t>(v.floor_int()); }},
    {"peso_tejado", "peso", 1, 4, true, [](MP& p, Fixed v) { p.weight_roof = static_cast<std::int32_t>(v.floor_int()); }},
    {"peso_vecino_monte", "peso", 1, 4, true, [](MP& p, Fixed v) { p.weight_mountain = static_cast<std::int32_t>(v.floor_int()); }},
    {"peso_vecino_campo", "peso", 1, 4, true, [](MP& p, Fixed v) { p.weight_land = static_cast<std::int32_t>(v.floor_int()); }},
};

constexpr std::uint64_t kStreamTag = 0x4D4F4E5400000000ULL;  // "MONT"
constexpr std::uint64_t kPurposeScrub = 1;                   // the stage-3 threshold of a node
constexpr std::uint64_t kPurposeNeighbour = 2;               // whether the neighbour burns in its year (M1b)
constexpr std::uint64_t kPurposeAsk = 3;                     // the answer of a house to the order 721 (M1b)
constexpr std::uint64_t kPurposeFire = 4;                    // the fire that escapes, per burnt node and day (M1c)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::uint64_t node_key(std::uint8_t kind, std::uint8_t site, std::uint8_t index) {
    return std::uint64_t{kind} << 16 | std::uint64_t{site} << 8 | index;
}

bool lives_in(std::span<const Person> all, PersonId id, SettlementId home) {
    return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == home;
}

}  // namespace

// ------------------------------------------------------------------ data

std::string MountainData::patch_name(std::size_t index, std::size_t count) const {
    if (count <= 1) return {};
    if (count == 2) return index < 2 ? names_two[index] : std::string();
    if (count == 3) return index < 3 ? names_three[index] : std::string();
    if (index + 1 == count) return names_many[5];  // "de arriba", always the last
    return index < 5 ? names_many[index] : std::string();
}

MountainLoadResult mountain_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "monte") return fail("expected \"esquema\": \"monte\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");
    MountainData data;
    data.params.path_factor[kOpen] = Fixed::one();
    std::array<bool, std::size(kParameters)> seen{};
    std::array<bool, kSpeciesIds.size()> species{};
    bool months = false;
    bool names = false;
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string kind = text_of(r.find("tipo"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        h = mix_text(mix_text(h, id), kind);
        if (kind == "parametro") {
            std::size_t slot = std::size(kParameters);
            for (std::size_t p = 0; p < std::size(kParameters); ++p) {
                if (kParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kParameters)) return fail(where + ": unknown parameter");
            if (seen[slot]) return fail(where + ": repeated parameter");
            seen[slot] = true;
            const ParamDef& def = kParameters[slot];
            if (text_of(r.find("unidad")) != def.unit) return fail(where + ": \"unidad\" must be \"" + std::string(def.unit) + "\"");
            const json::Value* value = r.find("valor");
            std::optional<Fixed> v;
            if (value != nullptr && def.integer) {
                const std::optional<std::int64_t> n = value->as_int();
                if (n && *n >= def.lo && *n <= def.hi) v = Fixed::from_int(static_cast<std::int32_t>(*n));
            } else if (value != nullptr) {
                v = value->as_fixed();
                if (v && (*v < Fixed::from_int(def.lo) || *v > Fixed::from_int(def.hi))) v.reset();
            }
            if (!v) return fail(where + ": \"valor\" must be " + (def.integer ? "an integer" : "a number") + " in its range");
            def.set(data.params, *v);
            h = hash_mix(h, static_cast<std::uint64_t>(v->raw()));
        } else if (kind == "meses") {
            if (id != "meses_rozar" || months) return fail(where + ": only one \"meses\" record, meses_rozar");
            months = true;
            const json::Value* list = r.find("meses");
            if (list == nullptr || !list->is_array() || list->size() == 0) return fail(where + ": \"meses\" must be a list of months 1-12");
            for (const json::Value& m : list->items()) {
                const std::optional<std::int64_t> n = m.as_int();
                if (!n || *n < 1 || *n > 12) return fail(where + ": \"meses\" must be a list of months 1-12");
                data.clear_months = static_cast<std::uint16_t>(data.clear_months | (1U << (*n - 1)));
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
        } else if (kind == "especie_monte") {
            const auto it = std::find(kSpeciesIds.begin(), kSpeciesIds.end(), id);
            if (it == kSpeciesIds.end()) return fail(where + ": unknown species");
            const auto k = static_cast<std::size_t>(it - kSpeciesIds.begin());
            if (species[k]) return fail(where + ": repeated species");
            species[k] = true;
            const json::Value* head = r.find("cabeza");
            const json::Value* brake = r.find("freno");
            const std::optional<Fixed> hv = head != nullptr ? head->as_fixed() : std::nullopt;
            const std::optional<Fixed> bv = brake != nullptr ? brake->as_fixed() : std::nullopt;
            if (!hv || !bv || *hv < Fixed::zero() || *hv > Fixed::from_int(5) || *bv < Fixed::zero() ||
                *bv > Fixed::from_int(5)) {
                return fail(where + ": \"cabeza\" and \"freno\" must be numbers 0-5");
            }
            if (k < food_code::kSpecies) {
                data.head[k] = *hv;
                data.brake[k] = *bv;
            } else {
                data.horse_head = *hv;
                data.horse_brake = *bv;
            }
            h = hash_mix(hash_mix(h, static_cast<std::uint64_t>(hv->raw())), static_cast<std::uint64_t>(bv->raw()));
        } else if (kind == "nombres_trozo") {
            if (id != "nombres_trozo" || names) return fail(where + ": only one \"nombres_trozo\" record");
            names = true;
            const auto read = [&](const char* key, auto& out) {
                const json::Value* list = r.find(key);
                if (list == nullptr || !list->is_array() || list->size() != out.size()) return false;
                for (std::size_t k = 0; k < out.size(); ++k) {
                    out[k] = text_of(&list->items()[k]);
                    if (out[k].empty() || out[k].size() > 64) return false;
                    h = mix_text(h, out[k]);
                }
                return true;
            };
            if (!read("dos", data.names_two) || !read("tres", data.names_three) || !read("muchos", data.names_many)) {
                return fail(where + ": \"dos\", \"tres\" and \"muchos\" must have 2, 3 and 6 names");
            }
        } else {
            return fail(where + ": unknown \"tipo\"");
        }
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter " + std::string(kParameters[p].id));
    }
    for (std::size_t k = 0; k < species.size(); ++k) {
        if (!species[k]) return fail("missing species " + std::string(kSpeciesIds[k]));
    }
    if (!months) return fail("missing meses_rozar");
    if (!names) return fail("missing nombres_trozo");
    const MountainParams& p = data.params;
    if (p.stage1_days >= p.stage2_days) return fail("etapa1_dias must be < etapa2_dias");
    if (p.stage3_years_min > p.stage3_years_max) return fail("etapa3_anios_min must be <= etapa3_anios_max");
    if (p.stage3_years_min * kDaysPerYear <= p.stage2_days) return fail("etapa 3 must come after etapa 2");
    if (p.accelerate <= Fixed::zero()) return fail("acelera_factor must be > 0");
    if (p.clear_age_min > p.clear_age_max) return fail("rozar_edad_min must be <= rozar_edad_max");
    if (p.pasture_min > p.pasture_max) return fail("pasto_castro_min must be <= pasto_castro_max");
    if (p.path_covered_days >= p.path_closed_days) return fail("senda_tapada_dias must be < senda_cerrada_dias");
    if (p.path_factor[kNarrow] > p.path_factor[kCovered] || p.path_factor[kCovered] > p.path_factor[kClosed]) {
        return fail("senda_factor_* must go up");
    }
    if (p.brake_goats > p.brake_load) return fail("carga_freno_cabras must be <= carga_freno");
    if (p.burn_month_from > p.burn_month_to) return fail("quema_mes_desde must be <= quema_mes_hasta");
    if (p.crew_min > p.crew_good || p.crew_good > p.crew_max) return fail("gente_min <= gente_buena <= gente_max");
    if (p.crew_house < p.crew_min || p.crew_house > p.crew_max) return fail("gente_casa must be within gente_min-gente_max");
    if (p.dry_days_min >= p.drought_days) return fail("dias_secos_min must be < sequia_dias");
    {
        constexpr std::int32_t kMonthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (p.pasture_until_day > kMonthDays[p.pasture_until_month - 1]) return fail("pasto_hasta_dia does not fit its month");
    }
    if (p.soil_loss > p.soil_cap) return fail("suelo_perdida must be <= suelo_tope");
    if (p.sown_loss_min > p.sown_loss_max) return fail("siembra_perdida_min must be <= siembra_perdida_max");
    if (p.crew_few < p.crew_min || p.crew_few > p.crew_good) return fail("gente_poca must be within gente_min-gente_buena");
    data.fingerprint = h;
    MountainLoadResult result;
    result.data = std::move(data);
    return result;
}

MountainLoadResult load_mountain(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        MountainLoadResult r;
        r.error = path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                  parsed.error.message;
        return r;
    }
    MountainLoadResult result = mountain_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

MountainSystem::MountainSystem(MountainData data, const ZonesSystem* zones, const AgendaSystem* agenda,
                               const FoodSystem* food, const NeedsSystem* needs, const DemographySystem* demography)
    : data_(std::move(data)), zones_(zones), agenda_(agenda), food_(food), needs_(needs), demography_(demography) {
    if (agenda_ != nullptr) {
        const Activity* clear = agenda_->data().find_activity("rozar");
        if (clear != nullptr) clear_activity_ = static_cast<std::uint8_t>(clear - agenda_->data().activities.data());
        const Activity* burn = agenda_->data().find_activity("quemar");
        if (burn != nullptr) burn_activity_ = static_cast<std::uint8_t>(burn - agenda_->data().activities.data());
    }
    const MountainParams& p = data_.params;
    window_from_ = kDaysPerYear;
    for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
        const std::int32_t m = month_of(d);
        if (m == 9 && day_of_month(d) == 1) october_doy_ = d;
        if (m + 1 >= p.burn_month_from && m + 1 <= p.burn_month_to) {
            window_from_ = std::min(window_from_, d);
            window_to_ = d;
        }
        if (m + 1 == p.pasture_until_month && day_of_month(d) == p.pasture_until_day) pasture_until_ = d;
        if (d > 0 && season_of(d) == Season::Winter && season_of(d - 1) != Season::Winter) winter_doy_ = d;
    }
    build_nodes();
}

void MountainSystem::build_nodes() {
    patches_.clear();
    fields_.clear();
    paths_.clear();
    sites_.clear();
    if (zones_ == nullptr || agenda_ == nullptr) return;
    const ZonesData& zd = zones_->data();
    const AgendaPlace* mountain = agenda_->data().find_place("pasto_monte");
    const AgendaPlace* wood = agenda_->data().find_place("bosque");
    const auto place_code = [&](const AgendaPlace* p) {
        return p != nullptr ? static_cast<std::int32_t>(p - agenda_->data().places.data()) : -1;
    };
    const std::int32_t mountain_place = place_code(mountain);
    const std::int32_t wood_place = place_code(wood);
    wood_place_ = wood_place >= 0 ? static_cast<std::uint8_t>(wood_place) : 0xFF;
    const MountainParams& p = data_.params;
    for (std::size_t s = 0; s < zd.sites.size() && s < 255; ++s) {
        const ZoneSite& site = zd.sites[s];
        const auto code = static_cast<std::uint8_t>(s);
        if (site.place == mountain_place || site.place == wood_place) {
            // min(trozos_max, ceil(hectares / trozo_ha)), at least one.
            std::int64_t n = p.patch_ha > Fixed::zero() ? (site.hectares / p.patch_ha).floor_int() : 1;
            if (p.patch_ha > Fixed::zero() && Fixed::from_int(static_cast<std::int32_t>(n)) * p.patch_ha < site.hectares) ++n;
            n = std::clamp<std::int64_t>(n, 1, p.patches_max);
            for (std::int64_t i = 0; i < n; ++i) {
                MountainPatch patch;
                patch.kind = site.place == mountain_place ? kPatch : kWood;
                patch.site = code;
                patch.index = static_cast<std::uint8_t>(i);
                patch.count = static_cast<std::uint8_t>(n);
                patches_.push_back(patch);
            }
        }
        if (((site.kinds >> zone_code::kField) & 1U) != 0) {
            const std::int32_t n = zones_->fields_fit(code);
            for (std::int32_t i = 0; i < n && i < 255; ++i) {
                MountainField f;
                f.site = code;
                f.index = static_cast<std::uint8_t>(i);
                fields_.push_back(f);
            }
        }
        MountainPath path;
        path.site = code;
        paths_.push_back(path);
        sites_.emplace_back();
    }
    site_burnt_.assign(sites_.size(), MountainPatch::kNeverBurnt);
}

std::int32_t MountainSystem::scrub_days(const World& world, std::uint8_t kind, std::uint8_t site, std::uint8_t index) const {
    const MountainParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeScrub, node_key(kind, site, index), 0));
    std::int64_t days = rng.uniform_int(std::int64_t{p.stage3_years_min} * kDaysPerYear,
                                        std::int64_t{p.stage3_years_max} * kDaysPerYear);
    const ZonesData& zd = zones_->data();
    if (site < zd.sites.size() && zd.sites[site].accelerates) {
        days = (Fixed::from_int(static_cast<std::int32_t>(days)) * p.accelerate).floor_int();
    }
    // Never before stage 2 ends (a very fast site still goes through it).
    return static_cast<std::int32_t>(std::max<std::int64_t>(days, p.stage2_days + 1));
}

void MountainSystem::ensure_thresholds(const World& world) {
    if (patch_scrub_.size() == patches_.size() && field_scrub_.size() == fields_.size()) return;
    patch_scrub_.clear();
    field_scrub_.clear();
    for (const MountainPatch& p : patches_) patch_scrub_.push_back(scrub_days(world, p.kind, p.site, p.index));
    for (const MountainField& f : fields_) field_scrub_.push_back(scrub_days(world, kField, f.site, f.index));
}

std::int32_t MountainSystem::field_scrub(std::size_t i) const noexcept {
    return i < field_scrub_.size() ? field_scrub_[i] : data_.params.stage3_years_max * kDaysPerYear;
}

std::int32_t MountainSystem::patch_scrub(std::size_t i) const noexcept {
    return i < patch_scrub_.size() ? patch_scrub_[i] : data_.params.stage3_years_max * kDaysPerYear;
}

std::uint8_t MountainSystem::stage(std::int32_t days, std::int32_t scrub) const noexcept {
    if (days >= scrub) return kScrub;
    if (days >= data_.params.stage2_days) return kGorse;
    if (days >= data_.params.stage1_days) return kBramble;
    return kWorked;
}

std::uint8_t MountainSystem::patch_stage(const World& world, const MountainPatch& p) const {
    if (p.kind == kWood) return kWorked;  // fixed in M1 («monte 2»)
    return stage(p.days, scrub_days(world, p.kind, p.site, p.index));
}

std::uint8_t MountainSystem::field_stage(const World& world, const MountainField& f) const {
    return stage(f.days, scrub_days(world, kField, f.site, f.index));
}

std::uint8_t MountainSystem::path_state(const MountainPath& p, std::int64_t today) const noexcept {
    const MountainParams& m = data_.params;
    if (p.this_month >= m.path_open_days || p.last_month >= m.path_open_days) return kOpen;
    const std::int64_t idle = today - p.last_walked;
    if (idle < m.path_covered_days) return kNarrow;
    std::int64_t closed = m.path_closed_days;
    const ZonesData& zd = zones_->data();
    if (p.site < zd.sites.size() && zd.sites[p.site].place == wood_place_) {
        closed = (Fixed::from_int(static_cast<std::int32_t>(closed)) * m.path_wood_factor).floor_int();
    }
    return idle < closed ? kCovered : kClosed;
}

Fixed MountainSystem::path_factor(std::uint8_t site) const noexcept {
    if (!enabled_ || site >= paths_.size()) return Fixed::one();
    return data_.params.path_factor[path_state(paths_[site], last_day_)];
}

std::int32_t MountainSystem::path_minutes(SettlementId settlement, std::uint8_t site, std::int32_t minutes) const noexcept {
    if (!enabled_for(settlement) || site >= paths_.size()) return minutes;
    const std::uint8_t state = path_state(paths_[site], last_day_);
    if (state == kOpen) return minutes;
    return static_cast<std::int32_t>((Fixed::from_int(minutes) * data_.params.path_factor[state]).round_int());
}

Fixed MountainSystem::patch_pasture(const World& world, const MountainPatch& p, std::int64_t day) const {
    const MountainParams& m = data_.params;
    Fixed value = m.pasture[patch_stage(world, p)];
    // The tender pasture after a burn (M1b): from pasto_desde_dia to the 30 September of its year.
    if (p.burns[0] != MountainPatch::kNeverBurnt && day - p.burns[0] >= m.pasture_from_day) {
        const std::int32_t burnt_doy = date_from_days(world.config().start_year, p.burns[0]).day_of_year;
        if (burnt_doy <= pasture_until_ && day <= p.burns[0] + (pasture_until_ - burnt_doy)) value = value * m.burnt_pasture;
    }
    if (p.soil > 0) value = std::max(Fixed::zero(), value - std::min(m.soil_cap, m.soil_loss * Fixed::from_int(p.soil)));
    return value;
}

Fixed MountainSystem::site_pasture(const World& world, std::uint8_t site) const {
    Fixed sum;
    std::int32_t n = 0;
    const std::int64_t today = world.days_elapsed();
    for (const MountainPatch& p : patches_) {
        if (p.site != site || p.kind != kPatch) continue;
        sum += patch_pasture(world, p, today);
        ++n;
    }
    return n > 0 ? sum / Fixed::from_int(n) : data_.params.pasture[kWorked];
}

std::optional<std::size_t> MountainSystem::field_of(PersonId member) const noexcept {
    if (agenda_ == nullptr || member == kNobody) return std::nullopt;
    const PersonId house = agenda_->household_of(member);
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        if (fields_[i].owner == kNobody) continue;
        if (fields_[i].owner == member || (house != kNobody && agenda_->household_of(fields_[i].owner) == house)) return i;
    }
    return std::nullopt;
}

void MountainSystem::clear_jobs(std::int32_t month, std::vector<ClearJob>& out) const {
    out.clear();
    if (!enabled_ || month < 0 || month > 11) return;
    const bool season = ((data_.clear_months >> month) & 1U) != 0;
    const ZonesData& zd = zones_->data();
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        const MountainField& f = fields_[i];
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.done >= f.need || (!season && !f.rush)) continue;
        ClearJob job;
        job.owner = f.owner;
        job.place = zd.sites[f.site].place;
        job.field = static_cast<std::uint8_t>(i);
        job.people = static_cast<std::uint8_t>(f.rush ? data_.params.clearers_order : data_.params.clearers);
        job.afternoon = f.rush;
        out.push_back(job);
    }
    // The paths to open (order 722): adults of the castro, the free mornings.
    for (const MountainPath& path : paths_) {
        if (path.open_need <= Fixed::zero() || path.open_done >= path.open_need) continue;
        ClearJob job;
        job.place = zd.sites[path.site].place;
        job.field = path.site;
        job.people = static_cast<std::uint8_t>(data_.params.clearers);
        job.path = true;
        out.push_back(job);
    }
}

Fixed MountainSystem::field_open_share(SettlementId settlement, std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return Fixed::one();
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || f.need <= Fixed::zero()) continue;
        if (std::find(members.begin(), members.end(), f.owner) == members.end()) continue;
        return std::clamp(f.done / f.need, Fixed::zero(), Fixed::one());
    }
    return Fixed::one();
}

bool MountainSystem::winter_grace(const World& world, SettlementId settlement,
                                  std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return false;
    // From 1 October to 31 December (the winter sowing of this autumn), a
    // field taken since this year's 1 October.
    const std::int32_t doy = world.date().day_of_year;
    if (doy < october_doy_) return false;
    const std::int64_t october = world.days_elapsed() - (doy - october_doy_);
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.taken_stage < kGorse || f.taken_day < october) continue;
        if (std::find(members.begin(), members.end(), f.owner) != members.end()) return true;
    }
    return false;
}

Fixed MountainSystem::harvest_factor(SettlementId settlement, std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return Fixed::one();
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || !f.first_short) continue;
        if (std::find(members.begin(), members.end(), f.owner) != members.end()) return data_.params.first_harvest;
    }
    return Fixed::one();
}

Fixed MountainSystem::pasture_factor(SettlementId settlement) const noexcept {
    return enabled_for(settlement) ? pasture_ : Fixed::one();
}

void MountainSystem::take(MountainField& f, std::size_t i, PersonId owner) {
    f.owner = owner;
    f.done = Fixed::zero();
    f.need = Fixed::zero();
    f.burnt = false;
    f.rush = false;
    const std::uint8_t st = stage(f.days, field_scrub(i));
    f.first_short = st == kBramble;
    f.taken_day = last_day_;
    f.taken_stage = st;
    if (st >= kGorse) f.need = data_.params.days_per_ha[st] * zones_->data().params.field_ha;
}

void MountainSystem::release(MountainField& f) {
    f.owner = kNobody;
    f.need = Fixed::zero();
    f.done = Fixed::zero();
    f.first_short = false;
    f.burnt = false;
    f.rush = false;
    f.taken_day = -1;
    f.taken_stage = 0;
}

std::optional<std::size_t> MountainSystem::best_free(const World& /*world*/, std::optional<std::uint8_t> site) const {
    // The field with the lowest counter; a tie, the nearest site, then the lowest index.
    const ZonesData& zd = zones_->data();
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        const MountainField& f = fields_[i];
        if (f.owner != kNobody || (site && f.site != *site)) continue;
        if (!best) {
            best = i;
            continue;
        }
        const MountainField& b = fields_[*best];
        if (f.days < b.days || (f.days == b.days && zd.sites[f.site].minutes < zd.sites[b.site].minutes)) best = i;
    }
    return best;
}

bool MountainSystem::enable(World& world, SettlementId settlement) {
    if (enabled_ || zones_ == nullptr || agenda_ == nullptr || !zones_->enabled_for(settlement) ||
        world.settlements().find(settlement) == nullptr) {
        return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = world.days_elapsed();
    last_day_ = enabled_day_;
    pasture_ = Fixed::one();
    grazed_ = 0;
    pending_.clear();
    next_.reset();
    neighbour_next_.reset();
    next_day_ = -1;
    next_dry_ = 0;
    blocks_.clear();
    burns_done_ = 0;
    ensure_thresholds(world);
    for (MountainPatch& p : patches_) {
        p.days = founding_days(p);
        p.burns.fill(MountainPatch::kNeverBurnt);
        p.soil = 0;
    }
    derive_burnt();
    for (MountainField& f : fields_) {
        release(f);
        f.days = 3 * kDaysPerYear;  // P816: the free fields, mountain to open (stage 2)
    }
    for (MountainPath& p : paths_) {
        // Open at the founding: the group walked them from Alto do Castro (ADR 0075).
        p.open_need = Fixed::zero();
        p.open_done = Fixed::zero();
        p.last_walked = enabled_day_;
        p.this_month = static_cast<std::uint8_t>(std::min(255, data_.params.path_open_days));
        p.last_month = p.this_month;
    }
    // The founding houses' fields (P816): cleared with the history before, at 0.
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement || agenda_->household_of(id) != id) continue;
        std::optional<std::uint8_t> zone_site;
        for (const Zone& z : zones_->zones()) {
            if (z.open && z.kind == zone_code::kField && z.settlement == settlement && z.owner != kNobody &&
                agenda_->household_of(z.owner) == id) {
                zone_site = z.site;
                break;
            }
        }
        std::optional<std::size_t> i = zone_site ? best_free(world, zone_site) : std::nullopt;
        if (!i) i = best_free(world, std::nullopt);
        if (!i) break;
        fields_[*i].days = 0;
        take(fields_[*i], *i, id);
    }
    return true;
}

void MountainSystem::set_field_for_test(World& world, std::size_t field, PersonId owner, std::int32_t days) {
    if (!enabled_ || field >= fields_.size() || owner == kNobody || days < 0) return;
    ensure_thresholds(world);
    if (const std::optional<std::size_t> have = field_of(owner)) release(fields_[*have]);
    fields_[field].days = days;
    take(fields_[field], field, owner);
}

// Owners that died or left: their partner in the castro, else their child in
// the castro with the lowest id whose house has no field; else the field is
// free. Then a house with two fields keeps the more open one (the lower counter).
void MountainSystem::keep_owners(World& world) {
    const std::span<const Person> all = world.people().all();
    for (MountainField& f : fields_) {
        if (f.owner == kNobody || lives_in(all, f.owner, settlement_)) continue;
        PersonId heir = demography_ != nullptr ? demography_->partner_of(f.owner) : kNobody;
        if (!lives_in(all, heir, settlement_)) {
            heir = kNobody;
            for (const PersonId id : world.people().living()) {
                const Person& p = all[id - 1];
                if (p.home != settlement_ || (p.mother != f.owner && p.father != f.owner)) continue;
                if (field_of(id)) continue;
                heir = id;
                break;
            }
        }
        if (heir == kNobody) {
            release(f);
        } else {
            f.owner = heir;
        }
    }
    std::array<PersonId, 64> houses{};
    const std::size_t n = std::min<std::size_t>(fields_.size(), houses.size());
    for (std::size_t a = 0; a < n; ++a) {
        houses[a] = fields_[a].owner != kNobody ? agenda_->household_of(fields_[a].owner) : kNobody;
    }
    for (std::size_t a = 0; a < n; ++a) {
        if (houses[a] == kNobody || fields_[a].owner == kNobody) continue;
        for (std::size_t b = a + 1; b < n; ++b) {
            if (fields_[b].owner == kNobody || houses[b] != houses[a]) continue;
            const bool keep_a = fields_[a].days <= fields_[b].days;
            release(fields_[keep_a ? b : a]);
            if (!keep_a) break;
        }
    }
}

// The first day of a month: last month's load of each pasture site, its
// brake, and the castro's pasture factor (P814, P818).
void MountainSystem::monthly(World& world) {
    const ZonesData& zd = zones_->data();
    const MountainParams& p = data_.params;
    Fixed heads_eq;
    Fixed goats_eq;
    if (food_ != nullptr && food_->enabled_for(settlement_)) {
        const HerdView view = food_->herd_view(world, settlement_);
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            heads_eq += view.heads[k] * data_.head[k];
            goats_eq += view.heads[k] * data_.brake[k];
        }
    }
    std::int64_t total = 0;
    for (const MountainSite& s : sites_) total += s.herd;
    // The month that ended (0 = January). The mean is that of the months of
    // the last 12 with the herd out (anywhere): stabled, the brake holds.
    const auto ended = static_cast<std::size_t>((month_of(world.date().day_of_year) + 11) % 12);
    if (total > 0) {
        grazed_ = static_cast<std::uint16_t>(grazed_ | (1U << ended));
    } else {
        grazed_ = static_cast<std::uint16_t>(grazed_ & ~(1U << ended));
    }
    const auto grazed = static_cast<std::int32_t>(std::popcount(static_cast<unsigned>(grazed_)));
    Fixed weighted;
    for (std::size_t s = 0; s < sites_.size(); ++s) {
        MountainSite& site = sites_[s];
        const ZoneSite& z = zd.sites[s];
        const Fixed share = total > 0 ? Fixed::ratio(site.herd, total) : Fixed::zero();
        site.month_load[ended] = z.hectares > Fixed::zero() ? heads_eq * share / z.hectares : Fixed::zero();
        site.month_goats[ended] = z.hectares > Fixed::zero() ? goats_eq * share / z.hectares : Fixed::zero();
        Fixed load;
        Fixed goats;
        for (std::size_t m = 0; m < 12; ++m) {
            if (((static_cast<unsigned>(grazed_) >> m) & 1U) == 0) continue;
            load += site.month_load[m];
            goats += site.month_goats[m];
        }
        site.load = grazed > 0 ? load / Fixed::from_int(grazed) : Fixed::zero();
        site.goats = grazed > 0 ? goats / Fixed::from_int(grazed) : Fixed::zero();
        if (z.shared_with != 0) site.load += p.neighbour_load;
        site.brake = site.load >= p.brake_load ? (site.goats >= p.brake_goats ? kBrakeStage1 : kBrakeStage2) : kNoBrake;
        if (site.herd > 0) weighted += site_pasture(world, static_cast<std::uint8_t>(s)) * Fixed::ratio(site.herd, total);
        site.herd_last = site.herd;
        site.herd = 0;
    }
    if (total > 0) pasture_ = std::clamp(weighted, p.pasture_min, p.pasture_max);
}

void MountainSystem::on_day(World& world) {
    if (!enabled_) return;
    ensure_thresholds(world);
    const std::int64_t today = world.days_elapsed();
    last_day_ = today;
    const std::int32_t doy = world.date().day_of_year;
    const std::int32_t month = month_of(doy);
    const bool first = day_of_month(doy) == 1;
    const MountainParams& p = data_.params;
    const std::span<const Person> all = world.people().all();
    const ZonesData& zd = zones_->data();

    // ---- the month that ends: loads, brakes, pasture; the paths' months
    if (first) {
        monthly(world);
        for (MountainPath& path : paths_) {
            path.last_month = path.this_month;
            path.this_month = 0;
        }
    }

    // ---- who was on each site today
    const std::span<const ZonesSystem::SiteDay> days = zones_->site_days(settlement_);
    std::uint32_t walked = 0;  // bit s: site s walked today
    for (std::size_t s = 0; s < days.size() && s < sites_.size() && s < 32; ++s) {
        if (days[s].slots > 0) walked |= 1U << s;
        sites_[s].herd += days[s].herd;
    }
    // Whoever cleared a field or a path today (the agenda's clearers, still at it).
    for (const AgendaSystem::Clearer& c : agenda_->clearers()) {
        const SlotPlan* plan = agenda_->plan(c.person, c.slot);
        if (plan == nullptr || plan->activity != clear_activity_) continue;
        Fixed* done = nullptr;
        std::uint8_t site = 0;
        if (c.path) {
            if (c.field >= paths_.size() || paths_[c.field].open_need <= Fixed::zero()) continue;
            done = &paths_[c.field].open_done;
            site = c.field;
        } else {
            if (c.field >= fields_.size()) continue;
            MountainField& f = fields_[c.field];
            if (f.owner == kNobody || f.need <= Fixed::zero()) continue;
            done = &f.done;
            site = f.site;
        }
        Fixed factor = food_ != nullptr ? food_->work_factor(c.person) : Fixed::one();
        if (needs_ != nullptr) factor = factor * needs_->work_factor(world, c.person, c.slot);
        const Fixed half = Fixed::from_raw(factor.raw() / 2);
        *done += half;
        if (!c.path) {
            cleared_total_ += half;
            ++clear_slots_;
        }
        if (site < 32) walked |= 1U << site;
    }
    // P1007: the crew of today's burn walks its site's path (§3.3), as whoever clears.
    if (next_ && next_day_ == today && next_->site < 32 && agenda_->planned_day() == today) {
        for (const PersonId id : agenda_->burners()) {
            bool burnt = false;
            for (const std::size_t slot : {agenda_code::kMorning, agenda_code::kAfternoon}) {
                const SlotPlan* plan = agenda_->plan(id, slot);
                burnt = burnt || (plan != nullptr && plan->activity == burn_activity_);
            }
            if (burnt) {
                walked |= 1U << next_->site;
                break;
            }
        }
    }
    // A path opened (order 722): open, and walked today (§10.5).
    for (MountainPath& path : paths_) {
        if (path.open_need <= Fixed::zero() || path.open_done < path.open_need) continue;
        path.open_need = Fixed::zero();
        path.open_done = Fixed::zero();
        path.this_month = static_cast<std::uint8_t>(std::max<std::int32_t>(path.this_month, std::min(255, p.path_open_days)));
        world.record_event(event_kind::kCleared, kNobody, settlement_, mountain_value::pack(kPath, path.site, 0, kOpen));
    }
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        MountainField& f = fields_[i];
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.done < f.need) continue;
        // Cleared: open, and worked today (P813).
        f.need = Fixed::zero();
        f.done = Fixed::zero();
        f.days = 0;
        f.first_short = false;
        f.burnt = false;
        f.rush = false;
        world.record_event(event_kind::kCleared, f.owner, settlement_, mountain_value::pack(kField, f.site, f.index, kWorked));
    }

    // ---- the fields' houses
    keep_owners(world);
    // A house with a field zone has its field on that zone's site.
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.kind != zone_code::kField || z.settlement != settlement_ || !lives_in(all, z.owner, settlement_)) continue;
        const std::optional<std::size_t> have = field_of(z.owner);
        if (have && fields_[*have].site == z.site) continue;
        const std::optional<std::size_t> i = best_free(world, z.site);
        if (!i) continue;
        if (have) release(fields_[*have]);
        take(fields_[*i], *i, z.owner);
    }
    // Every 1 October, a house without one takes the best free field (P815).
    if (month == 9 && first) {
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home != settlement_ || agenda_->household_of(id) != id || field_of(id)) continue;
            const std::optional<std::size_t> i = best_free(world, std::nullopt);
            if (!i) break;
            take(fields_[*i], *i, id);
        }
    }

    // ---- the counters
    const bool food_on = food_ != nullptr && food_->enabled_for(settlement_);
    const FoodParams* fp = food_on ? &food_->data().params : nullptr;
    const bool sowing = fp != nullptr && (doy == fp->day_sow_beans || doy == fp->day_sow_millets || doy == fp->day_sow_winter);
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        MountainField& f = fields_[i];
        bool worked = sowing && f.owner != kNobody && (f.need <= Fixed::zero() || f.done > Fixed::zero());
        if (food_on && f.owner != kNobody) {
            const PersonId house = agenda_->household_of(f.owner);
            for (const FoodSystem::Harvested& h : food_->harvested_today()) {
                if (h.house != house) continue;
                worked = true;
                f.first_short = false;  // the first harvest is in
            }
        }
        if (worked) {
            f.days = 0;
            continue;
        }
        if (f.days < INT32_MAX) ++f.days;
        const std::int32_t scrub = field_scrub(i);
        if (f.days == p.stage2_days || f.days == scrub) {
            const std::uint8_t st = stage(f.days, scrub);
            world.record_event(event_kind::kMountainStage, f.owner, settlement_, mountain_value::pack(kField, f.site, f.index, st));
            // A field of a house that closes: it has to be cleared again.
            if (f.owner != kNobody && f.need <= Fixed::zero()) {
                f.need = p.days_per_ha[st] * zd.params.field_ha;
                f.done = Fixed::zero();
            }
        }
    }
    for (std::size_t i = 0; i < patches_.size(); ++i) {
        MountainPatch& patch = patches_[i];
        if (patch.kind != kPatch) continue;
        const std::int32_t scrub = patch_scrub(i);
        const std::uint8_t brake = sites_[patch.site].brake;
        const std::int32_t cap = brake == kBrakeStage1 ? p.stage2_days - 1 : brake == kBrakeStage2 ? scrub - 1 : INT32_MAX;
        if (patch.days >= cap) continue;  // the cattle keep it (it never goes back)
        ++patch.days;
        if (patch.days == p.stage2_days || patch.days == scrub) {
            world.record_event(event_kind::kMountainStage, kNobody, settlement_,
                               mountain_value::pack(kPatch, patch.site, patch.index, stage(patch.days, scrub)));
        }
    }
    // ---- the paths
    for (MountainPath& path : paths_) {
        if (path.site < 32 && ((walked >> path.site) & 1U) != 0) {
            path.last_walked = today;
            if (path.this_month < 255) ++path.this_month;
            continue;
        }
        const std::uint8_t now = path_state(path, today);
        const std::uint8_t before = path_state(path, today - 1);
        if (now != before && (now == kCovered || now == kClosed)) {
            world.record_event(event_kind::kMountainStage, kNobody, settlement_, mountain_value::pack(kPath, path.site, 0, now));
        }
    }

    // ---- the burn (M1b): the winter assembly's 114, today's burn, tomorrow's
    read_assembly(world);
    resolve(world);
    decide(world);
}

// ------------------------------------------------------------------ the burn (M1b)

void MountainSystem::derive_burnt() {
    site_burnt_.assign(sites_.size(), MountainPatch::kNeverBurnt);
    for (const MountainPatch& p : patches_) {
        if (p.site < site_burnt_.size()) site_burnt_[p.site] = std::max(site_burnt_[p.site], p.burns[0]);
    }
}

Fixed MountainSystem::hunt_factor(std::uint8_t site, std::int64_t today) const noexcept {
    if (!enabled_ || site >= site_burnt_.size() || site_burnt_[site] == MountainPatch::kNeverBurnt) return Fixed::one();
    const std::int64_t since = today - site_burnt_[site];
    return since >= 1 && since <= data_.params.hunt_days ? data_.params.hunt_factor : Fixed::one();
}

Fixed MountainSystem::wood_kept(std::uint8_t site, std::int64_t today) const noexcept {
    if (!enabled_ || site >= site_burnt_.size() || site_burnt_[site] != today - 1) return Fixed::one();
    std::int32_t count = 0;
    bool wood = false;
    for (const MountainPatch& p : patches_) {
        count += p.site == site ? 1 : 0;
        wood = wood || (p.site == site && p.kind == kWood);
    }
    // A wood reached by the fire that escaped (M1c): bosque_lena_perdida.
    if (wood) return Fixed::one() - data_.params.wood_loss;
    return count > 0 ? Fixed::one() - Fixed::from_raw(Fixed::one().raw() / count) : Fixed::one();
}

std::int32_t MountainSystem::window_year(const World& world, std::int64_t day) const noexcept {
    const Date d = date_from_days(world.config().start_year, day);
    return d.day_of_year <= window_to_ ? d.year : d.year + 1;
}

bool MountainSystem::in_window(std::int32_t day_of_year) const noexcept {
    return day_of_year >= window_from_ && day_of_year <= window_to_;
}

bool MountainSystem::feast_on(std::int32_t day_of_year) const noexcept {
    if (agenda_ == nullptr) return false;
    const std::int32_t month = month_of(day_of_year);
    const std::int32_t mday = day_of_month(day_of_year);
    for (const Feast& f : agenda_->data().feasts) {
        if (f.month == month && f.day == mday) return true;
    }
    return false;
}

const DayWeather& MountainSystem::weather_on(const World& world, std::int64_t days_ahead) const {
    static const DayWeather kDryDay{};
    if (food_ == nullptr) return kDryDay;
    if (days_ahead == 0) return today_weather_.today(world, food_->data(), &food_->weather());
    return ahead_weather_.ahead(world, food_->data(), &food_->weather(), days_ahead);
}

std::int64_t MountainSystem::since_burn(const MountainPatch& p, std::int64_t day) const noexcept {
    if (p.burns[0] != MountainPatch::kNeverBurnt) return day - p.burns[0];
    return day - enabled_day_ + founding_days(p);
}

// P1011: patch k of n of a site, from the most closed («de arriba», the last
// index) down: anios_sin_trabajo x (n - k) / n, as if the custom had gone
// round them. Woods and sites of one patch keep anios_sin_trabajo.
std::int32_t MountainSystem::founding_days(const MountainPatch& p) const noexcept {
    const ZonesData& zd = zones_->data();
    if (p.site >= zd.sites.size()) return 0;
    const std::int64_t full = std::int64_t{zd.sites[p.site].idle_years} * kDaysPerYear;
    if (p.kind != kPatch || p.count <= 1) return static_cast<std::int32_t>(full);
    const std::int64_t n = p.count;
    const std::int64_t k = n - 1 - std::min<std::int64_t>(p.index, n - 1);
    return static_cast<std::int32_t>(full * (n - k) / n);
}

bool MountainSystem::custom_candidate(const World& world, std::size_t i, std::int64_t day) const {
    if (i >= patches_.size()) return false;
    const MountainPatch& p = patches_[i];
    if (p.kind != kPatch || stage(p.days, patch_scrub(i)) < kGorse) return false;
    if (since_burn(p, day) < std::int64_t{data_.params.custom_years_min} * kDaysPerYear) return false;
    // Grazed in the last year: its load (the mean of the months with the herd
    // out, plus the neighbour's cattle on a shared mountain, carga_vecino).
    (void)world;
    return sites_[p.site].load > Fixed::zero();
}

std::optional<std::size_t> MountainSystem::most_closed(const World& world, std::uint8_t site, bool custom,
                                                       std::int64_t day) const {
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < patches_.size(); ++i) {
        const MountainPatch& p = patches_[i];
        if (p.site != site || p.kind != kPatch || (custom && !custom_candidate(world, i, day))) continue;
        // P1000: what is black (stage 0) has nothing to burn.
        if (stage(p.days, patch_scrub(i)) == kWorked) continue;
        if (!best || p.days > patches_[*best].days) best = i;
    }
    return best;
}

std::optional<std::size_t> MountainSystem::burn_target(const World& world, std::uint8_t site, std::int64_t patch) const {
    if (!enabled_) return std::nullopt;
    if (patch == 0) return most_closed(world, site, false, world.days_elapsed());
    if (patch < 0 || patch > 255) return std::nullopt;
    const std::optional<std::size_t> i = patch_at(site, static_cast<std::uint8_t>(patch - 1));
    if (!i || stage(patches_[*i].days, patch_scrub(*i)) == kWorked) return std::nullopt;
    return i;
}

std::uint32_t MountainSystem::burn_reason(const World& world, std::int64_t site, std::int64_t patch) const {
    if (!enabled_) return order_reason::kNotPossible;
    const ZonesData& zd = zones_->data();
    if (site < 0 || site >= static_cast<std::int64_t>(zd.sites.size())) return order_reason::kInvalidParams;
    const auto s = static_cast<std::uint8_t>(site);
    std::int64_t count = 0;
    for (const MountainPatch& p : patches_) count += p.site == s && p.kind == kPatch ? 1 : 0;
    if (count == 0 || patch < 0 || patch > count) return order_reason::kInvalidParams;
    // The shared mountain goes through the assembly (P861).
    if (zd.sites[s].shared_with != 0) return order_reason::kNotPossible;
    return burn_target(world, s, patch) ? order_reason::kNone : order_reason::kNotPossible;
}

bool MountainSystem::soil_at_risk(std::size_t i, std::int64_t day) const {
    if (!enabled_ || i >= patches_.size()) return false;
    const MountainPatch& p = patches_[i];
    const MountainParams& m = data_.params;
    if (p.site >= zones_->data().sites.size() || !zones_->data().sites[p.site].slope || m.soil_burns < 2) return false;
    const std::int64_t oldest = p.burns[static_cast<std::size_t>(m.soil_burns - 2)];
    return oldest != MountainPatch::kNeverBurnt && day - oldest < m.soil_days;
}

std::uint8_t MountainSystem::cut_of(const Event& e) noexcept {
    if (e.kind == event_kind::kFireEscape) {
        const std::uint8_t kind = mountain_value::kind_of(e.value);
        return kind == kField || kind == kRoof || kind == kNeighbour ? kCutEscape : kCutNone;
    }
    if (e.kind == event_kind::kSoilLoss) return kCutSoil;
    if (e.kind == event_kind::kBurnWarning) {
        const std::uint8_t why = mountain_value::stage_of(e.value);
        return why == kWarnWind ? kCutWind : why == kWarnLate ? kCutLate : kCutNone;
    }
    return kCutNone;
}

std::optional<std::size_t> MountainSystem::patch_at(std::uint8_t site, std::uint8_t index) const noexcept {
    for (std::size_t i = 0; i < patches_.size(); ++i) {
        if (patches_[i].site == site && patches_[i].index == index && patches_[i].kind == kPatch) return i;
    }
    return std::nullopt;
}

bool MountainSystem::blocked(std::uint8_t site, std::int32_t year) const noexcept {
    return std::find(blocks_.begin(), blocks_.end(), std::pair<std::uint8_t, std::int32_t>{site, year}) != blocks_.end();
}

std::optional<MountainBurn> MountainSystem::scheduled(std::int64_t day) const noexcept {
    if (day != next_day_) return std::nullopt;
    return next_;
}

std::optional<MountainSystem::BurnJob> MountainSystem::burn_job(const World& world, std::int64_t today) const {
    if (!enabled_ || today != next_day_ || !next_) return std::nullopt;
    // P1009: with rain in the morning the crew does not go up (it does not catch).
    if (today == world.days_elapsed() && weather_on(world, 0).rain[agenda_code::kMorning] != weather_code::kDry) return std::nullopt;
    BurnJob job;
    job.site = next_->site;
    job.place = zones_->data().sites[next_->site].place;
    job.house = next_->kind == kField ? next_->house : kNobody;
    const std::int32_t wanted = job.house != kNobody ? data_.params.crew_house
                                : crew_test_ > 0      ? crew_test_
                                                      : data_.params.crew_good;
    job.people = static_cast<std::uint8_t>(std::clamp(wanted, 1, data_.params.crew_max));
    return job;
}

std::uint32_t MountainSystem::proposal_reason(const World& world, std::int64_t day, std::int64_t site,
                                              std::int64_t patch) const {
    if (!enabled_) return order_reason::kNotPossible;
    const ZonesData& zd = zones_->data();
    if (site < 0 || site >= static_cast<std::int64_t>(zd.sites.size()) || zd.sites[static_cast<std::size_t>(site)].shared_with == 0) {
        return order_reason::kInvalidParams;
    }
    std::int64_t count = 0;
    for (const MountainPatch& p : patches_) count += p.site == site && p.kind == kPatch ? 1 : 0;
    if (count == 0 || patch < 0 || patch > count) return order_reason::kInvalidParams;
    // In the neighbour's years the shared mountain is theirs (P862).
    if (!ours(window_year(world, day))) return order_reason::kNotPossible;
    return order_reason::kNone;
}

std::optional<std::uint8_t> MountainSystem::custom_shared(const World& world, std::int64_t day, std::uint8_t site) const {
    if (!enabled_ || site >= zones_->data().sites.size() || zones_->data().sites[site].shared_with == 0) return std::nullopt;
    const std::int32_t year = window_year(world, day);
    if (!ours(year) || blocked(site, year)) return std::nullopt;
    const std::optional<std::size_t> i = most_closed(world, site, true, day);
    if (!i) return std::nullopt;
    return patches_[*i].index;
}

void MountainSystem::add_pending(MountainBurn burn) {
    std::erase_if(pending_, [&](const MountainBurn& b) {
        return b.kind == burn.kind && b.site == burn.site && b.year == burn.year && b.origin != kOriginNeighbour &&
               (b.kind == kPatch || b.index == burn.index);
    });
    pending_.push_back(burn);
}

void MountainSystem::record_burn(World& world, const MountainBurn& b, std::uint8_t result, std::int32_t people) {
    const std::uint8_t index = b.kind == kField && b.index < fields_.size() ? fields_[b.index].index : b.index;
    world.record_event(event_kind::kBurn, b.house, settlement_,
                       mountain_value::burn(b.kind, b.site, index, result, b.origin,
                                            static_cast<std::uint8_t>(std::clamp(people, 0, 255))));
}

void MountainSystem::burn_patch(World& world, std::size_t i, std::int64_t day) {
    MountainPatch& p = patches_[i];
    const MountainParams& m = data_.params;
    p.days = 0;
    p.burns = {day, p.burns[0], p.burns[1]};
    // The soil (§3.6, P574): the third burn in suelo_dias of a patch on a slope.
    const ZoneSite& site = zones_->data().sites[p.site];
    const std::int64_t oldest = p.burns[static_cast<std::size_t>(m.soil_burns - 1)];
    if (site.slope && oldest != MountainPatch::kNeverBurnt && day - oldest < m.soil_days &&
        m.soil_loss * Fixed::from_int(p.soil) < m.soil_cap) {
        ++p.soil;
        const Fixed lost = std::min(m.soil_cap, m.soil_loss * Fixed::from_int(p.soil));
        world.record_event(event_kind::kSoilLoss, kNobody, settlement_,
                           mountain_value::pack(kPatch, p.site, p.index,
                                                static_cast<std::uint8_t>((lost * Fixed::from_int(100)).round_int())));
    }
    if (p.site < site_burnt_.size()) site_burnt_[p.site] = std::max(site_burnt_[p.site], day);
}

// The proposals 114 of today (P860-P862). At the winter assembly of our
// turn the custom's patch burns unless the assembly said no; a 114 of the
// player replaces the custom's vote (passed: its patch, or none with «no»;
// lost: the custom stands). A 114 imposed later (order 751) counts the day
// it is imposed.
void MountainSystem::read_assembly(World& world) {
    if (assembly_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const bool winter = world.date().day_of_year == winter_doy_;
    const std::span<const AssemblyDecision> all = assembly_->decisions();
    std::size_t from = all.size();
    while (from > 0 && all[from - 1].day == today) --from;
    if (from == all.size() && !winter) return;
    const std::int32_t year = window_year(world, today);
    const ZonesData& zd = zones_->data();
    for (std::size_t s = 0; s < zd.sites.size() && s < 255; ++s) {
        const auto site = static_cast<std::uint8_t>(s);
        if (zd.sites[s].shared_with == 0) continue;
        const std::optional<std::uint8_t> custom = custom_shared(world, today, site);
        bool any = false;
        bool custom_vote = false;
        std::optional<std::uint8_t> burn;
        bool stopped = false;
        for (std::size_t k = from; k < all.size(); ++k) {
            const AssemblyDecision& d = all[k];
            if (d.kind != order_kind::kBurnShared || d.settlement != settlement_) continue;
            // Passed (and the custom's vote): the site is in `approved`; a lost
            // vote approves nothing, so its order says where.
            const bool passed = d.outcome == assembly_outcome::kPassed || d.outcome == assembly_outcome::kReduced;
            std::int64_t at = d.approved[0];
            if (!passed && d.order != kNoOrder) {
                const Order* o = world.orders().find(d.order);
                at = o != nullptr ? o->params[0] : -1;
            }
            if (at != site) continue;
            any = true;
            custom_vote = custom_vote || d.order == kNoOrder;
            if (!passed) continue;
            if (d.approved[2] == 1) {
                burn = d.approved[1] == 0 ? custom : std::optional<std::uint8_t>(static_cast<std::uint8_t>(d.approved[1] - 1));
                stopped = false;
            } else {
                stopped = true;
                burn.reset();
            }
        }
        if (!any) continue;
        if (winter && !burn && !stopped && !custom_vote) burn = custom;  // the player's 114 lost: the custom stands
        if (stopped) {
            blocks_.emplace_back(site, year);
            std::erase_if(pending_, [&](const MountainBurn& b) { return b.site == site && b.year == year; });
        } else if (burn) {
            std::erase_if(blocks_, [&](const std::pair<std::uint8_t, std::int32_t>& b) { return b.first == site && b.second == year; });
            MountainBurn b;
            b.kind = kPatch;
            b.site = site;
            b.index = *burn;
            b.origin = kOriginAssembly;
            b.year = year;
            add_pending(b);
        }
    }
}

// The custom of a window (§10.6), the evening before its first day: the
// common patch of each site not shared, the neighbour in its years and the
// field of each house that has to be opened.
void MountainSystem::custom_window(World& world, std::int32_t year) {
    const std::int64_t today = world.days_elapsed();
    const ZonesData& zd = zones_->data();
    std::erase_if(blocks_, [&](const std::pair<std::uint8_t, std::int32_t>& b) { return b.second < year; });
    for (std::size_t s = 0; s < zd.sites.size() && s < 255; ++s) {
        const auto site = static_cast<std::uint8_t>(s);
        const ZoneSite& z = zd.sites[s];
        if (z.shared_with != 0) {
            if (ours(year)) continue;  // ours goes through the winter assembly
            Rng rng = world.stream(stream_key(kPurposeNeighbour, site, static_cast<std::uint64_t>(static_cast<std::int64_t>(year))));
            if (!rng.chance(data_.params.neighbour_burn)) continue;
            const std::optional<std::size_t> i = most_closed(world, site, true, today);
            if (!i) continue;
            MountainBurn b;
            b.site = site;
            b.index = patches_[*i].index;
            b.origin = kOriginNeighbour;
            b.year = year;
            pending_.push_back(b);
            continue;
        }
        if (blocked(site, year)) continue;
        if (std::any_of(pending_.begin(), pending_.end(), [&](const MountainBurn& b) { return b.kind == kPatch && b.site == site && b.year == year; })) continue;
        // Never where the castro cuts its wood (the people do not burn their own wood).
        const bool wood = std::any_of(zones_->zones().begin(), zones_->zones().end(), [&](const Zone& zone) {
            return zone.open && zone.settlement == settlement_ && zone.kind == zone_code::kWood && zone.site == site;
        });
        if (wood) continue;
        const std::optional<std::size_t> i = most_closed(world, site, true, today);
        if (!i) continue;
        MountainBurn b;
        b.site = site;
        b.index = patches_[*i].index;
        b.origin = kOriginCustom;
        b.year = year;
        pending_.push_back(b);
    }
    // Each house with its field in stage 2 or more, not cleared yet.
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        const MountainField& f = fields_[i];
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.done >= f.need || f.burnt) continue;
        if (std::any_of(pending_.begin(), pending_.end(), [&](const MountainBurn& b) { return b.kind == kField && b.index == i && b.year == year; })) continue;
        MountainBurn b;
        b.kind = kField;
        b.site = f.site;
        b.index = static_cast<std::uint8_t>(i);
        b.origin = kOriginHouse;
        b.year = year;
        b.house = f.owner;
        pending_.push_back(b);
    }
}

bool MountainSystem::good_tomorrow(const World& world) const {
    const MountainParams& m = data_.params;
    const DayWeather& today = weather_on(world, 0);
    if (today.dry_run < m.dry_days_min || today.dry_run >= m.drought_days || today.heat) return false;
    return !weather_on(world, 1).wind;
}

std::int32_t MountainSystem::crew_count(std::int64_t today) const {
    std::int32_t n = 0;
    for (const PersonId id : agenda_->burners()) {
        const SlotPlan* plan = agenda_->plan(id, agenda_code::kAfternoon);
        n += plan != nullptr && plan->activity == burn_activity_ && agenda_->planned_day() == today ? 1 : 0;
    }
    return n;
}

// The end of the day of a burn: it catches, it does not, or nobody came.
void MountainSystem::resolve(World& world) {
    const std::int64_t today = world.days_elapsed();
    if (next_day_ != today) return;
    const DayWeather& w = weather_on(world, 0);
    const bool wet = w.rain[agenda_code::kMorning] != weather_code::kDry || w.rain[agenda_code::kAfternoon] != weather_code::kDry;
    if (next_) {
        const MountainBurn b = *next_;
        const std::int32_t crew = crew_count(today);
        bool valid = true;
        if (b.kind == kField) {
            const MountainField& f = fields_[b.index];
            valid = f.owner != kNobody && f.need > Fixed::zero() && f.done < f.need && !f.burnt;
        }
        if (!valid) {
            // The field changed hands or was opened meanwhile: nothing to burn.
        } else if (b.kind == kPatch && !burn_target(world, b.site, std::int64_t{b.index} + 1)) {
            // P1000: the patch went black meanwhile (the fire of another burn): nothing to burn.
        } else if (wet || next_dry_ < data_.params.dry_days_min) {
            record_burn(world, b, kNoCatch, crew);
            MountainBurn again = b;
            again.when = kFirstGoodDay;  // P1001: «mañana» is spent in one try
            pending_.insert(pending_.begin(), again);
        } else if (crew < data_.params.crew_min) {
            record_burn(world, b, kNoCrew, crew);
            MountainBurn again = b;
            again.when = kFirstGoodDay;
            pending_.insert(pending_.begin(), again);
        } else {
            if (b.kind == kPatch) {
                if (const std::optional<std::size_t> i = patch_at(b.site, b.index)) burn_patch(world, *i, today);
            } else {
                // Campo de monte (§10.4): a quarter of its clearing left.
                MountainField& f = fields_[b.index];
                f.burnt = true;
                f.need = f.need * data_.params.field_reopen;
            }
            record_burn(world, b, kBurnt, crew);
            ++burns_done_;
            // M1c: the fire that escapes, from the node burnt.
            if (b.kind == kPatch) {
                if (const std::optional<std::size_t> i = patch_at(b.site, b.index)) escape(world, b, kPatch, *i, crew);
            } else {
                escape(world, b, kField, b.index, crew);
            }
        }
    }
    if (neighbour_next_) {
        const MountainBurn b = *neighbour_next_;
        if (wet) {
            pending_.insert(pending_.begin(), b);
        } else if (const std::optional<std::size_t> i = patch_at(b.site, b.index)) {
            burn_patch(world, *i, today);
            const std::uint16_t with = zones_->data().sites[b.site].shared_with;
            const std::uint32_t code = with != 0 ? static_cast<std::uint32_t>(std::countr_zero(static_cast<unsigned>(with))) : 0;
            world.record_event(event_kind::kNeighbourBurn, kNobody, code, mountain_value::pack(kPatch, b.site, b.index, 0));
        }
    }
    next_.reset();
    neighbour_next_.reset();
    next_day_ = -1;
}

// ------------------------------------------------------------------ the fire that escapes (M1c)

void MountainSystem::fire_links(const World& world, std::uint8_t kind, std::size_t node, bool wind, bool drought,
                                std::int32_t crew, bool second, std::vector<FireLink>& out) const {
    out.clear();
    if (!enabled_) return;
    const MountainParams& p = data_.params;
    const ZonesData& zd = zones_->data();
    std::uint8_t site = 0;
    bool border = false;  // a node that links with the other sites: a patch 0 or a field
    if (kind == kPatch || kind == kWood) {
        if (node >= patches_.size()) return;
        site = patches_[node].site;
        border = patches_[node].index == 0;
    } else if (kind == kField) {
        if (node >= fields_.size()) return;
        site = fields_[node].site;
        border = true;
    } else {
        return;
    }
    Fixed common = p.escape_base;
    if (wind) common = common * p.escape_wind;
    if (drought) common = common * p.escape_drought;
    if (crew < p.crew_few) common = common * p.escape_few;
    else if (crew >= p.crew_good) common = common * p.escape_many;
    if (second) common = common * p.escape_second;
    if (fire_test_ != 1) common = common * Fixed::from_int(fire_test_);
    const bool from_own = kind == kPatch;
    const auto add = [&](std::uint8_t k, std::uint8_t s, std::uint8_t index, std::size_t n, Fixed fuel, bool own, bool river) {
        FireLink l;
        l.kind = k;
        l.site = s;
        l.index = index;
        l.node = static_cast<std::uint16_t>(n);
        l.own = own;
        l.chance = common * fuel;
        if (own && !second) l.chance = l.chance * p.escape_no_firebreak;
        if (river) l.chance = l.chance * p.escape_river;
        out.push_back(l);
    };
    // The stages with the cached thresholds (a stream per node otherwise; MV16).
    const auto patch_stage_of = [&](std::size_t i) {
        const MountainPatch& q = patches_[i];
        return stage(q.days, i < patch_scrub_.size() ? patch_scrub_[i] : scrub_days(world, q.kind, q.site, q.index));
    };
    const auto field_stage_of = [&](std::size_t i) {
        const MountainField& f = fields_[i];
        return stage(f.days, i < field_scrub_.size() ? field_scrub_[i] : scrub_days(world, kField, f.site, f.index));
    };
    const auto add_patch = [&](std::size_t i) {
        const MountainPatch& q = patches_[i];
        // P1000: what is black (a patch in stage 0) does not burn: a firebreak.
        const std::uint8_t st = patch_stage_of(i);
        const Fixed fuel = q.kind == kWood ? p.escape_wood : st == kWorked ? Fixed::zero() : p.escape_fuel[st];
        add(q.kind, q.site, q.index, i, fuel, from_own && q.kind == kPatch, false);
    };
    const auto add_fields = [&](std::uint8_t s) {
        for (std::size_t i = 0; i < fields_.size(); ++i) {
            const MountainField& f = fields_[i];
            if (f.site != s || f.owner == kNobody || (kind == kField && i == node)) continue;
            add(kField, f.site, f.index, i, p.escape_fuel[field_stage_of(i)], false, false);
        }
    };
    // 1. Within the site: the patches in a row (data order: by site, then index), the fields among themselves.
    if (kind == kPatch || kind == kWood) {
        if (node > 0 && patches_[node - 1].site == site) add_patch(node - 1);
        if (node + 1 < patches_.size() && patches_[node + 1].site == site) add_patch(node + 1);
    } else {
        add_fields(site);
    }
    // 2. The sites of linda_con: their patch 0 and all their fields.
    if (border) {
        const std::uint32_t with = zd.sites[site].border_sites;
        for (std::size_t t = 0; t < zd.sites.size() && t < 32; ++t) {
            if (((with >> t) & 1U) == 0 || t == site) continue;
            for (std::size_t i = 0; i < patches_.size(); ++i) {
                if (patches_[i].site == t && patches_[i].index == 0) add_patch(i);
            }
            add_fields(static_cast<std::uint8_t>(t));
        }
    }
    // 3. The roofs, from the patch 0 of a site by the houses.
    if ((kind == kPatch || kind == kWood) && border && zd.sites[site].near_houses) add(kRoof, site, 0, 0, p.escape_roof, false, false);
    // 4. The castros of linda_castro, from every node of the site.
    const std::uint16_t borders = zd.sites[site].borders;
    for (std::uint8_t n = 0; n < 16; ++n) {
        if (((static_cast<unsigned>(borders) >> n) & 1U) == 0) continue;
        add(kNeighbour, site, n, 0, p.escape_neighbour, false, ((static_cast<unsigned>(zd.sites[site].across_river) >> n) & 1U) != 0);
    }
}

// The house that answers for a burn of the common: the one with most people
// in the afternoon's crew (ties: the lowest house).
PersonId MountainSystem::crew_house(std::int64_t today, std::span<const PersonId> hurt) const {
    std::vector<std::pair<PersonId, std::int32_t>> houses;
    for (const PersonId id : agenda_->burners()) {
        const SlotPlan* plan = agenda_->plan(id, agenda_code::kAfternoon);
        if (plan == nullptr || plan->activity != burn_activity_ || agenda_->planned_day() != today) continue;
        const PersonId h = agenda_->household_of(id);
        if (h == kNobody) continue;
        auto it = std::find_if(houses.begin(), houses.end(), [&](const auto& x) { return x.first == h; });
        if (it == houses.end()) houses.emplace_back(h, 1);
        else ++it->second;
    }
    const auto is_hurt = [&](PersonId h) {
        return std::any_of(hurt.begin(), hurt.end(), [&](PersonId m) { return m != kNobody && agenda_->household_of(m) == h; });
    };
    PersonId best = kNobody;
    PersonId any = kNobody;  // the house with most people, hurt or not
    std::int32_t most = 0;
    std::int32_t most_any = 0;
    for (const auto& [h, n] : houses) {
        if (n > most_any || (n == most_any && h < any)) {
            any = h;
            most_any = n;
        }
        if (is_hurt(h)) continue;
        if (n > most || (n == most && h < best)) {
            best = h;
            most = n;
        }
    }
    return best != kNobody ? best : any;
}

std::vector<PersonId> MountainSystem::house_members(const World& world, PersonId member) const {
    std::vector<PersonId> out;
    const std::span<const Person> all = world.people().all();
    if (!lives_in(all, member, settlement_)) return out;
    const PersonId h = agenda_->household_of(member);
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == settlement_ && agenda_->household_of(id) == h) out.push_back(id);
    }
    return out;
}

// A house whose roof catches (§10.6): drawn among the houses that sleep
// under their own roof (the construction), kNobody without any.
PersonId MountainSystem::roof_house(const World& world, Rng& rng) const {
    if (construction_ == nullptr || !construction_->enabled_for(settlement_)) return kNobody;
    const std::span<const Person> all = world.people().all();
    std::vector<PersonId> houses;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_ || agenda_->household_of(id) != id) continue;
        const ConstructionSystem::PersonState* ps = construction_->person(id);
        if (ps == nullptr || (ps->housing != build_code::kOwnHabitable && ps->housing != build_code::kOwnFinished)) continue;
        const ConstructionSystem::Work* w = construction_->find(ps->sleeps_in);
        if (w == nullptr || w->condition == build_code::kRoofless || w->status == build_code::kClosed) continue;
        houses.push_back(id);
    }
    if (houses.empty()) return kNobody;
    return houses[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(houses.size()) - 1))];
}

void MountainSystem::escape(World& world, const MountainBurn& b, std::uint8_t kind, std::size_t node, std::int32_t crew) {
    const MountainParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const DayWeather& w = weather_on(world, 0);
    const bool wind = w.wind;
    const bool drought = w.dry_run >= p.drought_days || w.heat;
    const std::uint8_t src_site = kind == kField ? fields_[node].site : patches_[node].site;
    const std::uint8_t src_index = kind == kField ? fields_[node].index : patches_[node].index;
    Rng rng = world.stream(stream_key(kPurposeFire, node_key(kind, src_site, src_index), static_cast<std::uint64_t>(today)));
    std::vector<FireCaught>& caught = fire_caught_;
    caught.clear();
    const auto seen = [&](const FireLink& l) {
        if (l.kind == kind && l.site == src_site && l.index == src_index) return true;
        return std::any_of(caught.begin(), caught.end(), [&](const FireCaught& c) {
            return c.link.kind == l.kind && c.link.site == l.site && c.link.index == l.index;
        });
    };
    const auto chance = [](Fixed c) { return std::min(c, Fixed::one()); };
    std::vector<FireLink>& links = fire_scratch_;
    fire_links(world, kind, node, wind, drought, crew, false, links);
    for (const FireLink& l : links) {
        if (!seen(l) && rng.chance(chance(l.chance))) caught.push_back(FireCaught{l, src_site, src_index});
    }
    const std::size_t first = caught.size();
    for (std::size_t k = 0; k < first; ++k) {
        const FireLink from = caught[k].link;
        if (from.kind != kPatch && from.kind != kWood && from.kind != kField) continue;
        fire_links(world, from.kind, from.node, wind, drought, crew, true, links);
        for (const FireLink& l : links) {
            if (!seen(l) && rng.chance(chance(l.chance))) caught.push_back(FireCaught{l, from.site, from.index});
        }
    }
    if (caught.empty()) return;
    // What each node does, in order (the stream draws as before), then who answers.
    struct Hit {
        std::uint32_t object = 0;
        std::uint8_t weight = 0;
        std::uint16_t loss = 0;
        PersonId house = kNobody;
        bool skip = false;
    };
    std::vector<Hit> hits(caught.size());
    const ZonesData& zd = zones_->data();
    for (std::size_t k = 0; k < caught.size(); ++k) {
        const FireLink& l = caught[k].link;
        Hit& h = hits[k];
        h.object = settlement_;
        if (l.kind == kPatch) {
            burn_patch(world, l.node, today);
        } else if (l.kind == kWood) {
            MountainPatch& q = patches_[l.node];
            q.burns = {today, q.burns[0], q.burns[1]};
            if (q.site < site_burnt_.size()) site_burnt_[q.site] = std::max(site_burnt_[q.site], today);
        } else if (l.kind == kField) {
            const MountainField& f = fields_[l.node];
            h.house = f.owner;
            h.object = f.owner;
            bool sown = false;
            if (food_ != nullptr && food_->enabled_for(settlement_)) {
                const std::vector<PersonId> members = house_members(world, f.owner);
                const HouseFood food = food_->group(world, members, today);
                sown = food.area_m2[food_code::kSpelt] + food.area_m2[food_code::kBarley] > 0;
            }
            h.weight = static_cast<std::uint8_t>(sown ? p.weight_sown : p.weight_field);
            if (sown) {
                const Fixed part = p.sown_loss_min + rng.uniform_fixed() * (p.sown_loss_max - p.sown_loss_min);
                h.loss = static_cast<std::uint16_t>(std::clamp<std::int64_t>((part * Fixed::from_int(1000)).round_int(), 0, 1000));
            }
        } else if (l.kind == kRoof) {
            h.house = roof_house(world, rng);
            h.skip = h.house == kNobody;  // nobody sleeps under a roof of their own: nothing catches
            h.object = h.house;
            h.weight = static_cast<std::uint8_t>(p.weight_roof);
        } else {
            h.object = l.index;
            const bool land = ((zd.sites[l.site].kinds >> zone_code::kField) & 1U) != 0;
            h.weight = static_cast<std::uint8_t>(land ? p.weight_land : p.weight_mountain);
        }
    }
    // Who answers: the house of the field, or of the crew for the common;
    // P1006: never a house hurt by the fire of a burn of the common in this
    // window (today's included), unless every house of the crew was.
    PersonId answers = b.house;
    if (b.kind != kField) {
        std::vector<PersonId> hurt;
        const auto common = [](std::uint8_t origin) {
            return origin == kOriginOrder || origin == kOriginAssembly || origin == kOriginCustom;
        };
        if (common(b.origin)) {
            for (const Hit& h : hits) {
                if (!h.skip && h.house != kNobody) hurt.push_back(h.house);
            }
        }
        const std::int32_t doy = world.date().day_of_year;
        const std::int64_t from = today - std::max(0, doy - window_from_);
        for (const Event& e : world.events().between(from, today)) {
            if (e.kind != event_kind::kFireEscape || !common(mountain_value::fire_origin(e.value))) continue;
            const std::uint8_t hit = mountain_value::kind_of(e.value);
            if (hit == kField || hit == kRoof) hurt.push_back(static_cast<PersonId>(e.object));
        }
        answers = crew_house(today, hurt);
    }
    bool spent = false;
    std::vector<PersonId> told;  // houses already told to the prestige
    for (std::size_t k = 0; k < caught.size(); ++k) {
        const FireLink& l = caught[k].link;
        const Hit& h = hits[k];
        if (h.skip) continue;
        const std::uint8_t index = l.kind == kField ? fields_[l.node].index : l.index;
        world.record_event(event_kind::kFireEscape, answers, h.object,
                           mountain_value::fire(l.kind, l.site, index, h.weight, b.origin, h.loss, caught[k].from_site,
                                                caught[k].from_index));
        ++escapes_;
        last_fire_ = today;
        // The order 720 (§10.6): the prestige, once, and the trust of each house hurt.
        const bool not_ours = l.kind == kField || l.kind == kRoof || l.kind == kNeighbour;
        if (b.origin != kOriginOrder || !not_ours) continue;
        const PersonId house = h.house;
        if (house != kNobody && std::find(told.begin(), told.end(), agenda_->household_of(house)) != told.end()) continue;
        if (house == kNobody && spent) continue;
        if (house != kNobody) told.push_back(agenda_->household_of(house));
        world.record_event(event_kind::kPrestigeSpent, settlement_, house,
                           event_kind::prestige_value(spent ? 0 : -p.prestige_escape, prestige_code::kBurnEscaped));
        spent = true;
    }
}

std::int32_t MountainSystem::burnt_sown(const World& world, SettlementId settlement, std::span<const PersonId> members) const {
    const std::int64_t yesterday = world.days_elapsed() - 1;
    if (!enabled_ || settlement != settlement_ || !fire_on(yesterday) || members.empty()) return 0;
    std::int64_t kept = 1000;
    for (const Event& e : world.events().between(yesterday, yesterday)) {
        if (e.kind != event_kind::kFireEscape || mountain_value::kind_of(e.value) != kField) continue;
        if (std::find(members.begin(), members.end(), static_cast<PersonId>(e.object)) == members.end()) continue;
        kept = kept * (1000 - std::min<std::int64_t>(1000, mountain_value::fire_loss(e.value))) / 1000;
    }
    return static_cast<std::int32_t>(1000 - kept);
}

void MountainSystem::roof_fires(const World& world, SettlementId settlement, std::vector<PersonId>& out) const {
    out.clear();
    const std::int64_t yesterday = world.days_elapsed() - 1;
    if (!enabled_ || settlement != settlement_ || !fire_on(yesterday)) return;
    for (const Event& e : world.events().between(yesterday, yesterday)) {
        if (e.kind == event_kind::kFireEscape && mountain_value::kind_of(e.value) == kRoof) out.push_back(static_cast<PersonId>(e.object));
    }
}

// The evening of a day: whether tomorrow burns what is pending (§10.6, P821).
void MountainSystem::decide(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    // The window over: what did not burn stays as it is.
    if (doy == window_to_) {
        const std::int32_t year = world.date().year;
        for (const MountainBurn& b : pending_) {
            if (b.year == year && b.origin != kOriginNeighbour) record_burn(world, b, kWindowOver, 0);
        }
        std::erase_if(pending_, [&](const MountainBurn& b) { return b.year == year; });
    }
    const std::int32_t tomorrow = (doy + 1) % kDaysPerYear;
    if (!in_window(tomorrow) || next_day_ == today + 1) return;
    const std::int32_t year = window_year(world, today + 1);
    if (tomorrow == window_from_) custom_window(world, year);
    if (pending_.empty()) return;
    // P1000: a patch named that went black meanwhile has nothing to burn.
    std::erase_if(pending_, [&](const MountainBurn& b) {
        return b.year == year && b.kind == kPatch && b.origin != kOriginNeighbour && b.index != kMostClosed &&
               !burn_target(world, b.site, std::int64_t{b.index} + 1);
    });
    const bool wind = weather_on(world, 1).wind;
    const bool late = tomorrow == window_to_ - 6;  // the eve of the last 7 days
    if (feast_on(tomorrow)) {
        warn_eve(world, year, wind, late);
        return;
    }
    const bool good = good_tomorrow(world);
    for (std::size_t k = 0; k < pending_.size(); ++k) {
        MountainBurn& b = pending_[k];
        if (b.year != year || b.origin == kOriginNeighbour || (!good && b.when != kTomorrow)) continue;
        if (b.kind == kPatch && b.index == kMostClosed) {
            const std::optional<std::size_t> i = most_closed(world, b.site, false, today);
            if (!i) continue;
            b.index = patches_[*i].index;
        }
        next_ = b;
        pending_.erase(pending_.begin() + static_cast<std::ptrdiff_t>(k));
        break;
    }
    if (good) {
        for (std::size_t k = 0; k < pending_.size(); ++k) {
            if (pending_[k].year != year || pending_[k].origin != kOriginNeighbour) continue;
            neighbour_next_ = pending_[k];
            pending_.erase(pending_.begin() + static_cast<std::ptrdiff_t>(k));
            break;
        }
    }
    if (next_ || neighbour_next_) {
        next_day_ = today + 1;
        next_dry_ = weather_on(world, 0).dry_run;
    }
    warn_eve(world, year, wind, late);
}

// P1004: the eve of a burn of the common still waiting (720, 114, the custom
// of the common patch; not a house's) with wind tomorrow, the first windy eve
// of each burn (read from the log of the window), and once more on the eve of
// the last 7 days of the window. Event 86 (the text cuts the time with it).
void MountainSystem::warn_eve(World& world, std::int32_t year, bool wind, bool late) {
    if (!wind && !late) return;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    const std::int64_t eve = today - std::max(0, doy - (window_from_ - 1));  // the eve of the window
    const auto common = [&](const MountainBurn& b) {
        return b.year == year && b.kind == kPatch &&
               (b.origin == kOriginOrder || b.origin == kOriginAssembly || b.origin == kOriginCustom);
    };
    std::vector<std::uint8_t> sites;
    if (next_ && next_day_ == today + 1 && common(*next_)) sites.push_back(next_->site);
    for (const MountainBurn& b : pending_) {
        if (common(b) && std::find(sites.begin(), sites.end(), b.site) == sites.end()) sites.push_back(b.site);
    }
    for (const std::uint8_t site : sites) {
        bool warned = false;
        if (wind && !late) {
            for (const Event& e : world.events().between(eve, today)) {
                warned = warned || (e.kind == event_kind::kBurnWarning && mountain_value::site_of(e.value) == site &&
                                    mountain_value::stage_of(e.value) == kWarnWind);
            }
            if (warned) continue;
        }
        std::uint8_t index = kMostClosed;
        if (next_ && next_day_ == today + 1 && next_->site == site) index = next_->index;
        for (const MountainBurn& b : pending_) {
            if (common(b) && b.site == site) index = b.index;
        }
        world.record_event(event_kind::kBurnWarning, kNobody, settlement_,
                           mountain_value::pack(kPatch, site, index, late ? kWarnLate : kWarnWind));
    }
}

OrderResult MountainSystem::on_order(World& world, const Order& order) {
    if (!order_kind::is_mountain(order.kind)) return OrderResult::not_mine();
    if (!enabled_) return OrderResult::rejected(order_reason::kNotPossible);
    const ZonesData& zd = zones_->data();
    const std::int64_t today = world.days_elapsed();
    const std::int32_t year = window_year(world, today);
    if (order.kind == order_kind::kBurn || order.kind == order_kind::kOpenPath) {
        if (order.target != settlement_) return OrderResult::rejected(order_reason::kInvalidTarget);
        const std::int64_t site = order.params[0];
        if (site < 0 || site >= static_cast<std::int64_t>(zd.sites.size())) return OrderResult::rejected(order_reason::kInvalidParams);
        const auto s = static_cast<std::uint8_t>(site);
        if (order.kind == order_kind::kOpenPath) {
            if (order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
            MountainPath& path = paths_[s];
            // QM18: only a covered or closed path is opened (a narrow one opens with the walking).
            if (path_state(path, today) < kCovered || path.open_need > Fixed::zero()) return OrderResult::rejected(order_reason::kNotPossible);
            path.open_need = data_.params.path_days_10min * Fixed::ratio(zd.sites[s].minutes, 10);
            path.open_done = Fixed::zero();
            if (path.open_need <= Fixed::zero()) path.open_need = Fixed::from_raw(1);
            return OrderResult::applied();
        }
        std::int64_t count = 0;
        for (const MountainPatch& p : patches_) count += p.site == s && p.kind == kPatch ? 1 : 0;
        const std::int64_t patch = order.params[1];
        const std::int64_t when = order.params[2];
        if (count == 0 || patch < 0 || patch > count || when < kFirstGoodDay || when > kNotThisYear || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        // The shared mountain goes through the assembly (P861), «no» included.
        if (zd.sites[s].shared_with != 0) return OrderResult::rejected(order_reason::kNotPossible);
        // P1000: a black patch (stage 0) is not burnt again (the text asks the same).
        if (when != kNotThisYear && burn_reason(world, site, patch) != order_reason::kNone) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        // P1001: one burn waiting per site; the new one replaces the old one,
        // also today's if it was set for this site.
        const bool today_here = next_ && next_day_ == today && next_->kind == kPatch && next_->site == s;
        std::erase_if(pending_, [&](const MountainBurn& b) { return b.kind == kPatch && b.site == s && b.year == year; });
        std::erase_if(blocks_, [&](const std::pair<std::uint8_t, std::int32_t>& b) { return b.first == s && b.second == year; });
        if (when == kNotThisYear) {
            blocks_.emplace_back(s, year);
            if (today_here) next_.reset();
            return OrderResult::applied();
        }
        MountainBurn b;
        b.site = s;
        b.index = patch == 0 ? kMostClosed : static_cast<std::uint8_t>(patch - 1);
        b.when = static_cast<std::uint8_t>(when);
        b.origin = kOriginOrder;
        b.year = year;
        const std::int32_t doy = world.date().day_of_year;
        // P1008: out of the window «mañana» waits for the first good day.
        if (!in_window(doy)) b.when = kFirstGoodDay;
        // «Tomorrow» given yesterday burns today, if today is a day of the
        // window (the agenda reads it after the orders); a burn already set
        // for today on this site is replaced by this one.
        if ((b.when == kTomorrow || today_here) && in_window(doy) && !feast_on(doy) && (next_day_ != today || today_here)) {
            if (const std::optional<std::size_t> i = burn_target(world, s, patch)) {
                b.index = patches_[*i].index;
                next_ = b;
                if (next_day_ != today) next_dry_ = weather_on(world, -1).dry_run;
                next_day_ = today;
                return OrderResult::applied();
            }
        }
        if (today_here) next_.reset();
        add_pending(b);
        return OrderResult::applied();
    }
    // 721: a house with its field closed (stage 2 or more), asked to burn it or to clear it now.
    const std::span<const Person> all = world.people().all();
    if (!lives_in(all, order.target, settlement_)) return OrderResult::rejected(order_reason::kInvalidTarget);
    if ((order.params[0] != 0 && order.params[0] != 1) || order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const std::optional<std::size_t> field = field_of(order.target);
    if (!field) return OrderResult::rejected(order_reason::kNotPossible);
    MountainField& f = fields_[*field];
    if (f.need <= Fixed::zero() || f.done >= f.need || (order.params[0] == 0 && f.burnt)) {
        return OrderResult::rejected(order_reason::kNotPossible);
    }
    // The answer, like a field offer (P514): no arms, no; else yes by the house's trust.
    const PersonId house = agenda_->household_of(order.target);
    std::int32_t arms = 0;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_ || agenda_->household_of(id) != house) continue;
        const std::int64_t age = People::age_years(all[id - 1], today);
        if (age >= data_.params.clear_age_min && age <= data_.params.clear_age_max &&
            !(needs_ != nullptr && needs_->bedridden(id))) {
            ++arms;
        }
    }
    Rng rng = world.stream(stream_key(kPurposeAsk, order.target, static_cast<std::uint64_t>(today)));
    if (arms == 0 || !rng.chance(zones_->yes_chance(order.target))) return OrderResult::rejected(order_reason::kDeclined);
    if (order.params[0] == 1) {
        f.rush = true;
        return OrderResult::applied();
    }
    MountainBurn b;
    b.kind = kField;
    b.site = f.site;
    b.index = static_cast<std::uint8_t>(*field);
    b.origin = kOriginAsked;
    b.year = year;
    b.house = f.owner;
    add_pending(b);
    return OrderResult::applied();
}

// ------------------------------------------------------------------ hash and save

std::uint64_t MountainSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, data_.fingerprint);
    h = hash_mix(h, enabled_ ? 1 : 0);
    h = hash_mix(h, settlement_);
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(last_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(pasture_.raw()));
    h = hash_mix(h, static_cast<std::uint64_t>(cleared_total_.raw()));
    h = hash_mix(h, static_cast<std::uint64_t>(clear_slots_));
    for (const MountainPatch& p : patches_) h = hash_mix(h, static_cast<std::uint64_t>(p.days));
    for (const MountainField& f : fields_) {
        h = hash_mix(h, static_cast<std::uint64_t>(f.days));
        h = hash_mix(h, f.owner);
        h = hash_mix(h, static_cast<std::uint64_t>(f.need.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(f.done.raw()));
        h = hash_mix(h, f.first_short ? 1 : 0);
        h = hash_mix(h, static_cast<std::uint64_t>(f.taken_day));
        h = hash_mix(h, f.taken_stage);
    }
    for (const MountainPath& p : paths_) {
        h = hash_mix(h, static_cast<std::uint64_t>(p.last_walked));
        h = hash_mix(h, p.this_month);
        h = hash_mix(h, p.last_month);
    }
    for (const MountainSite& s : sites_) {
        h = hash_mix(h, static_cast<std::uint64_t>(s.herd));
        h = hash_mix(h, static_cast<std::uint64_t>(s.herd_last));
        h = hash_mix(h, s.brake);
        h = hash_mix(h, static_cast<std::uint64_t>(s.load.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(s.goats.raw()));
        for (std::size_t m = 0; m < 12; ++m) {
            h = hash_mix(h, static_cast<std::uint64_t>(s.month_load[m].raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(s.month_goats[m].raw()));
        }
    }
    h = hash_mix(h, grazed_);
    // M1b
    const auto mix_burn = [&](const MountainBurn& b) {
        h = hash_mix(h, b.kind);
        h = hash_mix(h, b.site);
        h = hash_mix(h, b.index);
        h = hash_mix(h, b.when);
        h = hash_mix(h, b.origin);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(b.year)));
        h = hash_mix(h, b.house);
    };
    for (const MountainPatch& p : patches_) {
        for (const std::int64_t d : p.burns) h = hash_mix(h, static_cast<std::uint64_t>(d));
        h = hash_mix(h, p.soil);
    }
    for (const MountainField& f : fields_) {
        h = hash_mix(h, f.burnt ? 1 : 0);
        h = hash_mix(h, f.rush ? 1 : 0);
    }
    for (const MountainPath& p : paths_) {
        h = hash_mix(h, static_cast<std::uint64_t>(p.open_need.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(p.open_done.raw()));
    }
    h = hash_mix(h, pending_.size());
    for (const MountainBurn& b : pending_) mix_burn(b);
    h = hash_mix(h, next_ ? 1 : 0);
    if (next_) mix_burn(*next_);
    h = hash_mix(h, neighbour_next_ ? 1 : 0);
    if (neighbour_next_) mix_burn(*neighbour_next_);
    h = hash_mix(h, static_cast<std::uint64_t>(next_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(next_dry_)));
    h = hash_mix(h, blocks_.size());
    for (const auto& [site, year] : blocks_) {
        h = hash_mix(h, site);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(year)));
    }
    h = hash_mix(h, static_cast<std::uint64_t>(burns_done_));
    // M1c (only after the first escape: the hashes of before keep).
    if (escapes_ > 0) {
        h = hash_mix(h, static_cast<std::uint64_t>(escapes_));
        h = hash_mix(h, static_cast<std::uint64_t>(last_fire_));
    }
    return h;
}

namespace {
constexpr std::uint8_t kSaveVersion = 1;
}

void MountainSystem::save(Writer& out) const {
    if (!enabled_) return;  // off: an empty block, like the other add-ons
    out.u8(kSaveVersion);
    out.u64(data_.fingerprint);
    out.u32(settlement_);
    out.i64(enabled_day_);
    out.i64(last_day_);
    out.i64(pasture_.raw());
    out.i64(cleared_total_.raw());
    out.i64(clear_slots_);
    out.u16(grazed_);
    out.u32(static_cast<std::uint32_t>(patches_.size()));
    for (const MountainPatch& p : patches_) out.i32(p.days);
    out.u32(static_cast<std::uint32_t>(fields_.size()));
    for (const MountainField& f : fields_) {
        out.i32(f.days);
        out.u32(f.owner);
        out.i64(f.need.raw());
        out.i64(f.done.raw());
        out.boolean(f.first_short);
    }
    out.u32(static_cast<std::uint32_t>(paths_.size()));
    for (const MountainPath& p : paths_) {
        out.i64(p.last_walked);
        out.u8(p.this_month);
        out.u8(p.last_month);
    }
    out.u32(static_cast<std::uint32_t>(sites_.size()));
    for (const MountainSite& s : sites_) {
        out.i32(s.herd);
        out.i32(s.herd_last);
        out.u8(s.brake);
        out.i64(s.load.raw());
        out.i64(s.goats.raw());
        for (std::size_t m = 0; m < 12; ++m) {
            out.i64(s.month_load[m].raw());
            out.i64(s.month_goats[m].raw());
        }
    }
    // Part 2 (P983): the day each field was taken and its stage then. A block
    // without it (before P983) loads with no grace.
    out.u8(2);
    for (const MountainField& f : fields_) {
        out.i64(f.taken_day);
        out.u8(f.taken_stage);
    }
    // Part 3 (M1b): the burns. A block without it loads with nothing burnt or pending.
    out.u8(3);
    const auto write_burn = [&](const MountainBurn& b) {
        out.u8(b.kind);
        out.u8(b.site);
        out.u8(b.index);
        out.u8(b.when);
        out.u8(b.origin);
        out.i32(b.year);
        out.u32(b.house);
    };
    for (const MountainPatch& p : patches_) {
        for (const std::int64_t d : p.burns) out.i64(d);
        out.u8(p.soil);
    }
    for (const MountainField& f : fields_) {
        out.boolean(f.burnt);
        out.boolean(f.rush);
    }
    for (const MountainPath& p : paths_) {
        out.i64(p.open_need.raw());
        out.i64(p.open_done.raw());
    }
    out.u32(static_cast<std::uint32_t>(pending_.size()));
    for (const MountainBurn& b : pending_) write_burn(b);
    out.boolean(next_.has_value());
    if (next_) write_burn(*next_);
    out.boolean(neighbour_next_.has_value());
    if (neighbour_next_) write_burn(*neighbour_next_);
    out.i64(next_day_);
    out.i32(next_dry_);
    out.u32(static_cast<std::uint32_t>(blocks_.size()));
    for (const auto& [site, year] : blocks_) {
        out.u8(site);
        out.i32(year);
    }
    out.i64(burns_done_);
    // Part 4 (M1c): the fire that escaped, only after the first escape. A
    // block without it loads with none.
    if (escapes_ > 0) {
        out.u8(4);
        out.i64(escapes_);
        out.i64(last_fire_);
    }
}

bool MountainSystem::load(Reader& in) {
    build_nodes();
    patch_scrub_.clear();
    field_scrub_.clear();
    if (in.at_end()) {  // off
        enabled_ = false;
        settlement_ = kNoSettlement;
        return true;
    }
    if (in.u8() != kSaveVersion || in.u64() != data_.fingerprint) return false;
    const SettlementId settlement = in.u32();
    const std::int64_t enabled_day = in.i64();
    const std::int64_t last_day = in.i64();
    const Fixed pasture = Fixed::from_raw(in.i64());
    const Fixed cleared = Fixed::from_raw(in.i64());
    const std::int64_t slots = in.i64();
    const std::uint16_t grazed = in.u16();
    if (grazed >= 1U << 12) return false;
    if (!in.ok() || settlement == kNoSettlement || enabled_day < 0 || last_day < enabled_day || slots < 0 ||
        pasture < Fixed::zero() || pasture > Fixed::from_int(4) || cleared < Fixed::zero()) {
        return false;
    }
    if (in.u32() != patches_.size()) return false;
    for (MountainPatch& p : patches_) {
        p.days = in.i32();
        if (p.days < 0) return false;
    }
    if (in.u32() != fields_.size()) return false;
    for (MountainField& f : fields_) {
        f.days = in.i32();
        f.owner = in.u32();
        f.need = Fixed::from_raw(in.i64());
        f.done = Fixed::from_raw(in.i64());
        f.first_short = in.boolean();
        if (f.days < 0 || f.need < Fixed::zero() || f.done < Fixed::zero() || f.need > Fixed::from_int(100000) ||
            f.done > Fixed::from_int(100000)) {
            return false;
        }
    }
    if (in.u32() != paths_.size()) return false;
    for (MountainPath& p : paths_) {
        p.last_walked = in.i64();
        p.this_month = in.u8();
        p.last_month = in.u8();
        if (p.last_walked < 0 || p.last_walked > last_day) return false;
    }
    if (in.u32() != sites_.size()) return false;
    for (MountainSite& s : sites_) {
        s.herd = in.i32();
        s.herd_last = in.i32();
        s.brake = in.u8();
        s.load = Fixed::from_raw(in.i64());
        s.goats = Fixed::from_raw(in.i64());
        for (std::size_t m = 0; m < 12; ++m) {
            s.month_load[m] = Fixed::from_raw(in.i64());
            s.month_goats[m] = Fixed::from_raw(in.i64());
            if (s.month_load[m] < Fixed::zero() || s.month_goats[m] < Fixed::zero() ||
                s.month_load[m] > Fixed::from_int(1000) || s.month_goats[m] > Fixed::from_int(1000)) {
                return false;
            }
        }
        if (s.herd < 0 || s.herd_last < 0 || s.brake > kBrakeStage2) return false;
    }
    if (!in.ok()) return false;
    for (MountainField& f : fields_) {
        f.taken_day = -1;
        f.taken_stage = 0;
        f.burnt = false;
        f.rush = false;
    }
    for (MountainPatch& p : patches_) {
        p.burns.fill(MountainPatch::kNeverBurnt);
        p.soil = 0;
    }
    for (MountainPath& p : paths_) {
        p.open_need = Fixed::zero();
        p.open_done = Fixed::zero();
    }
    pending_.clear();
    next_.reset();
    neighbour_next_.reset();
    next_day_ = -1;
    next_dry_ = 0;
    blocks_.clear();
    burns_done_ = 0;
    escapes_ = 0;
    last_fire_ = MountainPatch::kNeverBurnt;
    if (!in.at_end()) {
        if (in.u8() != 2) return false;
        for (MountainField& f : fields_) {
            f.taken_day = in.i64();
            f.taken_stage = in.u8();
            if (f.taken_day < -1 || f.taken_day > last_day || f.taken_stage > kScrub ||
                (f.owner == kNobody && f.taken_day != -1)) {
                return false;
            }
        }
        if (!in.ok()) return false;
    }
    if (!in.at_end()) {
        if (in.u8() != 3) return false;
        const auto read_burn = [&](MountainBurn& b) {
            b.kind = in.u8();
            b.site = in.u8();
            b.index = in.u8();
            b.when = in.u8();
            b.origin = in.u8();
            b.year = in.i32();
            b.house = in.u32();
            if (!in.ok() || (b.kind != kPatch && b.kind != kField) || b.site >= sites_.size() || b.when > kTomorrow ||
                b.origin < kOriginOrder || b.origin > kOriginNeighbour) {
                return false;
            }
            if (b.kind == kField) return b.index < fields_.size() && b.house != kNobody;
            return b.index == kMostClosed || patch_at(b.site, b.index).has_value();
        };
        for (MountainPatch& p : patches_) {
            for (std::int64_t& d : p.burns) {
                d = in.i64();
                if (d != MountainPatch::kNeverBurnt && (d < 0 || d > last_day)) return false;
            }
            p.soil = in.u8();
            if (p.soil > 10 || p.burns[1] > p.burns[0] || p.burns[2] > p.burns[1]) return false;
        }
        for (MountainField& f : fields_) {
            f.burnt = in.boolean();
            f.rush = in.boolean();
            if (f.owner == kNobody && (f.burnt || f.rush)) return false;
        }
        for (MountainPath& p : paths_) {
            p.open_need = Fixed::from_raw(in.i64());
            p.open_done = Fixed::from_raw(in.i64());
            if (p.open_need < Fixed::zero() || p.open_done < Fixed::zero() || p.open_need > Fixed::from_int(100000) ||
                p.open_done > Fixed::from_int(100000)) {
                return false;
            }
        }
        const std::uint32_t pending = in.u32();
        if (!in.ok() || pending > 1024) return false;
        for (std::uint32_t k = 0; k < pending; ++k) {
            MountainBurn b;
            if (!read_burn(b)) return false;
            pending_.push_back(b);
        }
        if (in.boolean()) {
            MountainBurn b;
            if (!read_burn(b)) return false;
            next_ = b;
        }
        if (in.boolean()) {
            MountainBurn b;
            if (!read_burn(b) || b.origin != kOriginNeighbour) return false;
            neighbour_next_ = b;
        }
        next_day_ = in.i64();
        next_dry_ = in.i32();
        if (next_day_ < -1 || next_day_ > last_day + 1 || next_dry_ < 0 || ((next_ || neighbour_next_) && next_day_ < 0)) return false;
        const std::uint32_t blocks = in.u32();
        if (!in.ok() || blocks > 1024) return false;
        for (std::uint32_t k = 0; k < blocks; ++k) {
            const std::uint8_t site = in.u8();
            const std::int32_t year = in.i32();
            if (site >= sites_.size()) return false;
            blocks_.emplace_back(site, year);
        }
        burns_done_ = in.i64();
        if (!in.ok() || burns_done_ < 0) return false;
    }
    if (!in.at_end()) {
        if (in.u8() != 4) return false;
        escapes_ = in.i64();
        last_fire_ = in.i64();
        if (!in.ok() || escapes_ <= 0 || last_fire_ < 0 || last_fire_ > last_day) return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = enabled_day;
    last_day_ = last_day;
    pasture_ = pasture;
    cleared_total_ = cleared;
    clear_slots_ = slots;
    grazed_ = grazed;
    derive_burnt();
    today_weather_ = DailyWeather{};
    ahead_weather_ = DailyWeather{};
    return true;
}

}  // namespace galsim
