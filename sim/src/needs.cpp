// Needs of every person, stage 1 (ADR 0047). See needs.hpp.

#include "galsim/needs.hpp"

#include <algorithm>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

using namespace needs_code;

NeedsLoadResult fail(std::string message) {
    NeedsLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    if (value == nullptr) return false;
    const std::optional<Fixed> parsed = value->as_fixed();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int32_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> parsed = value->as_int();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = static_cast<std::int32_t>(*parsed);
    return true;
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t NeedsParams::*integer;
    Fixed NeedsParams::*fixed;
    Fixed lo;
    Fixed hi;
};

constexpr ParamSlot ip(std::string_view id, std::string_view unit, std::int32_t NeedsParams::*f, std::int32_t lo,
                       std::int32_t hi) {
    return {id, unit, f, nullptr, Fixed::from_int(lo), Fixed::from_int(hi)};
}
constexpr ParamSlot fp(std::string_view id, std::string_view unit, Fixed NeedsParams::*f, Fixed lo, Fixed hi) {
    return {id, unit, nullptr, f, lo, hi};
}

using NP = NeedsParams;
// Twin of NEEDS_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kNeedsParameters[] = {
    fp("nivel_inicial", "puntos", &NP::initial_level, Fixed::lit(50), Fixed::lit(100)),
    fp("coste_hora", "puntos", &NP::cost_per_hour, Fixed::lit(1), Fixed::lit(6)),
    fp("recuperacion_noche", "proporcion", &NP::night_recovery, Fixed::lit(0.2), Fixed::lit(0.9)),
    fp("recuperacion_descanso_hora", "proporcion", &NP::rest_recovery, Fixed::lit(0), Fixed::lit(0.1)),
    fp("recuperacion_hambre_baja", "proporcion", &NP::hunger_low_recovery, Fixed::lit(0.3), Fixed::lit(1)),
    fp("recuperacion_hambre_media", "proporcion", &NP::hunger_mid_recovery, Fixed::lit(0.3), Fixed::lit(1)),
    fp("coste_menores", "factor", &NP::minor_cost, Fixed::lit(0), Fixed::lit(1)),
    ip("edad_coste_completo", "anios", &NP::full_cost_age, 6, 16),
    fp("umbral_algo", "puntos", &NP::level_some, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_cansada", "puntos", &NP::level_tired, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_muy", "puntos", &NP::level_very, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_agotada", "puntos", &NP::level_exhausted, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_rinde", "puntos", &NP::level_full_work, Fixed::lit(0), Fixed::lit(100)),
    fp("factor_cansada", "factor", &NP::factor_tired, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_muy", "factor", &NP::factor_very, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_agotada", "factor", &NP::factor_exhausted, Fixed::lit(0), Fixed::lit(1)),
    ip("calidad_menos_muy", "grados", &NP::grades_very, 0, 4),
    ip("calidad_menos_agotada", "grados", &NP::grades_exhausted, 0, 4),
    fp("descanso_peso_cansada", "factor", &NP::rest_weight_tired, Fixed::lit(1), Fixed::lit(10)),
    fp("parte_almuerzo", "proporcion", &NP::breakfast_share, Fixed::lit(0), Fixed::lit(1)),
    fp("noche_bajo_media", "grados", &NP::night_below_mean, Fixed::lit(2), Fixed::lit(8)),
    fp("correccion_epoca", "grados", &NP::epoch_correction, Fixed::lit(-1.5), Fixed::lit(0.5)),
    fp("ola_frio_c", "grados", &NP::cold_spell_c, Fixed::lit(0), Fixed::lit(10)),
    ip("ola_frio_dias", "dias", &NP::cold_spell_days, 1, 30),
    fp("ropa_c", "grados", &NP::clothes_c, Fixed::lit(0), Fixed::lit(8)),
    fp("lecho_c", "grados", &NP::bed_c, Fixed::lit(0), Fixed::lit(5)),
    fp("confort_c", "grados", &NP::comfort_c, Fixed::lit(10), Fixed::lit(20)),
    fp("frio_calidad_k", "factor", &NP::cold_quality_k, Fixed::lit(0), Fixed::lit(0.2)),
    fp("frio_calidad_min", "proporcion", &NP::cold_quality_min, Fixed::lit(0), Fixed::lit(1)),
    ip("umbral_noche_fria", "grados", &NP::cold_night, 1, 15),
    fp("riesgo_muy", "factor", &NP::risk_very, Fixed::lit(1), Fixed::lit(10)),
    fp("riesgo_agotada", "factor", &NP::risk_exhausted, Fixed::lit(1), Fixed::lit(10)),
    fp("riesgo_hambre", "factor", &NP::risk_hunger, Fixed::lit(1), Fixed::lit(10)),
    // Stage A2a (ADR 0049).
    ip("empapar_orballo_min", "minutos", &NP::soak_drizzle_min, 1, 600),
    ip("empapar_lluvia_min", "minutos", &NP::soak_rain_min, 1, 600),
    ip("empapar_temporal_min", "minutos", &NP::soak_storm_min, 1, 600),
    ip("bosque_empapar_factor", "factor", &NP::forest_soak_factor, 1, 10),
    ip("abrigo_empapar_factor", "factor", &NP::shelter_soak_factor, 1, 20),
    ip("secar_hogar_min", "minutos", &NP::dry_hearth_min, 1, 600),
    ip("secar_abrigo_min", "minutos", &NP::dry_shelter_min, 1, 600),
    ip("secar_raso_min", "minutos", &NP::dry_open_min, 1, 1440),
    fp("mojado_frio_c", "grados", &NP::wet_night_c, Fixed::lit(0), Fixed::lit(10)),
    ip("aguante_mojado_min", "minutos", &NP::wet_tolerance_min, 1, 1440),
    ip("exceso_max_h", "horas", &NP::excess_max_h, 1, 24),
    ip("vuelta_min", "minutos", &NP::return_min, 0, 600),
    fp("factor_orballo", "factor", &NP::factor_drizzle, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_lluvia", "factor", &NP::factor_rain, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_temporal", "factor", &NP::factor_storm, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_helada", "factor", &NP::factor_frost, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_calor", "factor", &NP::factor_heat, Fixed::lit(0), Fixed::lit(1)),
    fp("calor_dureza_min", "factor", &NP::heat_hardness_min, Fixed::lit(0), Fixed::lit(1.5)),
    fp("calor_dureza_factor", "factor", &NP::heat_cost, Fixed::lit(1), Fixed::lit(3)),
    fp("catarro_base_fria", "probabilidad", &NP::cold_base_cold, Fixed::lit(0), Fixed::lit(0.1)),
    fp("catarro_base_templada", "probabilidad", &NP::cold_base_mild, Fixed::lit(0), Fixed::lit(0.1)),
    fp("catarro_base_calida", "probabilidad", &NP::cold_base_warm, Fixed::lit(0), Fixed::lit(0.1)),
    fp("k_mojado", "probabilidad", &NP::wet_k, Fixed::lit(0), Fixed::lit(1)),
    fp("mojado_templada", "factor", &NP::wet_season_mild, Fixed::lit(0), Fixed::lit(1)),
    fp("mojado_calida", "factor", &NP::wet_season_warm, Fixed::lit(0), Fixed::lit(1)),
    fp("p_contagio", "probabilidad", &NP::contagion_p, Fixed::lit(0), Fixed::lit(1)),
    fp("contagio_apretados", "factor", &NP::crowded, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_hambre_baja", "factor", &NP::vuln_hunger_low, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_hambre_media", "factor", &NP::vuln_hunger_mid, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_hambre_larga", "factor", &NP::vuln_hunger_long, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_muy_cansada", "factor", &NP::vuln_very_tired, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_agotada", "factor", &NP::vuln_exhausted, Fixed::lit(1), Fixed::lit(5)),
    fp("vulnerable_menor", "factor", &NP::vuln_small_child, Fixed::lit(1), Fixed::lit(5)),
    ip("edad_menor", "anios", &NP::small_child_age, 1, 10),
    ip("edad_madura", "anios", &NP::mature_age, 30, 70),
    ip("edad_vieja", "anios", &NP::elder_age, 40, 90),
    fp("frio_catarro", "factor", &NP::cold_mult, Fixed::lit(1), Fixed::lit(5)),
    fp("frio_catarro_mucho", "factor", &NP::cold_mult_much, Fixed::lit(1), Fixed::lit(5)),
    fp("fuego_pobre_c", "grados", &NP::poor_fire_c, Fixed::lit(0), Fixed::lit(10)),
    fp("fuego_pobre_catarro", "factor", &NP::poor_fire_cold, Fixed::lit(1), Fixed::lit(5)),
    fp("fuego_pobre_secar", "factor", &NP::poor_fire_dry, Fixed::lit(1), Fixed::lit(10)),
    fp("sin_lena_c", "grados", &NP::no_fire_c, Fixed::lit(0), Fixed::lit(15)),
    ip("umbral_noche_muy_fria", "grados", &NP::very_cold_night, 1, 20),
    ip("catarro_dias_min", "dias", &NP::cold_days_min, 1, 30),
    ip("catarro_dias_max", "dias", &NP::cold_days_max, 1, 30),
    ip("dias_contagio", "dias", &NP::contagious_days, 0, 30),
    ip("dias_inmunidad", "dias", &NP::immune_days, 0, 365),
    fp("p_calentura", "probabilidad", &NP::fever_p, Fixed::lit(0), Fixed::lit(1)),
    fp("calentura_vulnerable", "factor", &NP::fever_vulnerable, Fixed::lit(1), Fixed::lit(5)),
    fp("calentura_vieja", "factor", &NP::fever_elder, Fixed::lit(1), Fixed::lit(5)),
    ip("calentura_dias_min", "dias", &NP::fever_days_min, 1, 10),
    ip("calentura_dias_max", "dias", &NP::fever_days_max, 1, 10),
    fp("factor_tos", "factor", &NP::cough_factor, Fixed::lit(0), Fixed::lit(1)),
    fp("p_complicacion", "probabilidad", &NP::complication_p, Fixed::lit(0), Fixed::lit(1)),
    fp("complicacion_bebe", "factor", &NP::comp_infant, Fixed::lit(1), Fixed::lit(20)),
    fp("complicacion_nino", "factor", &NP::comp_child, Fixed::lit(1), Fixed::lit(20)),
    fp("complicacion_madura", "factor", &NP::comp_mature, Fixed::lit(1), Fixed::lit(20)),
    fp("complicacion_vieja", "factor", &NP::comp_elder, Fixed::lit(1), Fixed::lit(20)),
    fp("complicacion_hambre_media", "factor", &NP::comp_hunger_mid, Fixed::lit(1), Fixed::lit(10)),
    fp("complicacion_hambre_larga", "factor", &NP::comp_hunger_long, Fixed::lit(1), Fixed::lit(10)),
    fp("complicacion_agotada", "factor", &NP::comp_exhausted, Fixed::lit(1), Fixed::lit(10)),
    fp("complicacion_frio_mojada", "factor", &NP::comp_cold_wet, Fixed::lit(1), Fixed::lit(10)),
    fp("complicacion_sin_cuidado", "factor", &NP::comp_uncared, Fixed::lit(1), Fixed::lit(10)),
    fp("complicacion_salir", "factor", &NP::comp_out, Fixed::lit(1), Fixed::lit(10)),
    fp("coste_velar", "puntos", &NP::watch_cost, Fixed::lit(0), Fixed::lit(50)),
    ip("pecho_dias_min", "dias", &NP::chest_days_min, 1, 60),
    ip("pecho_dias_max", "dias", &NP::chest_days_max, 1, 60),
    ip("convalecencia_dias", "dias", &NP::convalescent_days, 0, 90),
    fp("convalecencia_factor", "factor", &NP::convalescent_factor, Fixed::lit(0), Fixed::lit(1)),
    fp("letal_menor", "probabilidad", &NP::lethal_small, Fixed::lit(0), Fixed::lit(1)),
    fp("letal_adulta", "probabilidad", &NP::lethal_adult, Fixed::lit(0), Fixed::lit(1)),
    fp("letal_madura", "probabilidad", &NP::lethal_mature, Fixed::lit(0), Fixed::lit(1)),
    fp("letal_vieja", "probabilidad", &NP::lethal_elder, Fixed::lit(0), Fixed::lit(1)),
    fp("letal_sin_cuidado", "factor", &NP::lethal_uncared, Fixed::lit(1), Fixed::lit(5)),
    fp("letal_frio_mojada", "factor", &NP::lethal_cold_wet, Fixed::lit(1), Fixed::lit(5)),
    fp("curar_maximo", "proporcion", &NP::healing_max, Fixed::lit(0), Fixed::lit(1)),
    fp("parte_respiratoria_0", "proporcion", &NP::resp_share_infant, Fixed::lit(0), Fixed::lit(1)),
    fp("parte_respiratoria_1", "proporcion", &NP::resp_share_child, Fixed::lit(0), Fixed::lit(1)),
    fp("parte_respiratoria_5", "proporcion", &NP::resp_share_adult, Fixed::lit(0), Fixed::lit(1)),
    fp("parte_respiratoria_50", "proporcion", &NP::resp_share_mature, Fixed::lit(0), Fixed::lit(1)),
    fp("parte_respiratoria_65", "proporcion", &NP::resp_share_elder, Fixed::lit(0), Fixed::lit(1)),
    ip("animo_racha_desde", "dias", &NP::mood_streak_from, 0, 30),
    ip("animo_racha_max", "puntos", &NP::mood_streak_max, 0, 10),
    ip("animo_harta", "dias", &NP::mood_fed_up, 1, 60),
    ip("animo_mojada", "puntos", &NP::mood_wet, -10, 0),
    ip("animo_empapada", "puntos", &NP::mood_soaked, -10, 0),
    ip("animo_noche_fria", "puntos", &NP::mood_cold_night, -10, 0),
    ip("animo_noche_muy_fria", "puntos", &NP::mood_very_cold, -10, 0),
    ip("animo_helada", "puntos", &NP::mood_frost, -10, 0),
    ip("animo_calor", "puntos", &NP::mood_heat, -10, 0),
    ip("animo_sol", "puntos", &NP::mood_sun, 0, 5),
    ip("animo_sol_racha", "dias", &NP::mood_sun_streak, 1, 30),
    ip("animo_templado", "puntos", &NP::mood_mild, 0, 5),
    ip("animo_calentura", "puntos", &NP::mood_fever, -10, 0),
    ip("animo_pecho", "puntos", &NP::mood_chest, -10, 0),
};

constexpr std::string_view kRainIds[] = {"a_cubierto", "aplaza", "vuelve", "sigue"};  // kCovered...
constexpr std::string_view kSeasonIds[] = {"fria", "templada", "calida"};           // kSeasonCold...

template <std::size_t N>
std::optional<std::uint8_t> code_of(const json::Value* value, const std::string_view (&ids)[N]) {
    const std::string text = text_of(value);
    for (std::size_t i = 0; i < N; ++i) {
        if (ids[i] == text) return static_cast<std::uint8_t>(i);
    }
    return std::nullopt;
}

constexpr std::string_view kSiteIds[kSites] = {"cabana_acabada", "cabana_habitable", "con_parientes",
                                               "castro_viejo",   "abrigo",           "al_raso"};
constexpr std::string_view kReapActivity = "segar_trillar";

std::string parse(const json::Value& document, const AgendaData& agenda, NeedsData& data) {
    if (text_of(document.find("esquema")) != "necesidades") return "necesidades: expected \"esquema\": \"necesidades\"";
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return "necesidades: missing \"registros\" array";
    std::array<bool, std::size(kNeedsParameters)> seen_param{};
    std::vector<bool> seen_hardness(agenda.activities.size(), false);
    std::array<bool, kSites> seen_site{};
    std::array<bool, 12> seen_month{};
    data.hardness.assign(agenda.activities.size(), Fixed::zero());
    data.rain.assign(agenda.activities.size(), kCovered);
    data.drizzle.assign(agenda.activities.size(), kCovered);
    data.storm.assign(agenda.activities.size(), kCovered);
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "necesidades: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string type = text_of(r.find("tipo"));
        if (id.empty()) return where + ": missing \"id\"";
        if (type == "parametro") {
            std::size_t slot = std::size(kNeedsParameters);
            for (std::size_t p = 0; p < std::size(kNeedsParameters); ++p) {
                if (kNeedsParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kNeedsParameters)) return where + ": unknown parameter";
            if (seen_param[slot]) return where + ": repeated parameter";
            seen_param[slot] = true;
            const ParamSlot& s = kNeedsParameters[slot];
            if (text_of(r.find("unidad")) != s.unit) return where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"";
            if (s.integer != nullptr) {
                if (!int_in(r.find("valor"), s.lo.floor_int(), s.hi.floor_int(), data.params.*(s.integer))) {
                    return where + ": \"valor\" must be an integer in its range";
                }
            } else if (!fixed_in(r.find("valor"), s.lo, s.hi, data.params.*(s.fixed))) {
                return where + ": \"valor\" must be a number in its range";
            }
        } else if (type == "dureza") {
            const Activity* a = agenda.find_activity(id);
            if (a == nullptr) return where + ": unknown activity";
            const auto code = static_cast<std::size_t>(a - agenda.activities.data());
            if (seen_hardness[code]) return where + ": repeated activity";
            seen_hardness[code] = true;
            if (!fixed_in(r.find("valor"), Fixed::zero(), Fixed::lit(1.5), data.hardness[code])) {
                return where + ": \"valor\" must be in 0..1.5";
            }
            const std::optional<std::uint8_t> rain = code_of(r.find("lluvia"), kRainIds);
            const std::optional<std::uint8_t> drizzle = code_of(r.find("orballo"), kRainIds);
            if (!rain || !drizzle) return where + ": \"lluvia\" and \"orballo\" must be a_cubierto, aplaza, vuelve or sigue";
            data.rain[code] = *rain;
            data.drizzle[code] = *drizzle;
            data.storm[code] = *rain;
            if (r.find("temporal") != nullptr) {
                const std::optional<std::uint8_t> storm = code_of(r.find("temporal"), kRainIds);
                if (!storm) return where + ": \"temporal\" must be a_cubierto, aplaza, vuelve or sigue";
                data.storm[code] = *storm;
            }
        } else if (type == "dormir") {
            std::size_t site = kSites;
            for (std::size_t k = 0; k < kSites; ++k) {
                if (kSiteIds[k] == id) site = k;
            }
            if (site == kSites) return where + ": unknown place to sleep";
            if (seen_site[site]) return where + ": repeated place to sleep";
            seen_site[site] = true;
            SleepSite& s = data.sites[site];
            s.id = id;
            if (!fixed_in(r.find("calidad"), Fixed::zero(), Fixed::one(), s.quality)) {
                return where + ": \"calidad\" must be in 0..1";
            }
            if (!fixed_in(r.find("abrigo_c"), Fixed::zero(), Fixed::from_int(20), s.shelter_c)) {
                return where + ": \"abrigo_c\" must be in 0..20";
            }
            const json::Value* bed = r.find("lecho");
            if (bed == nullptr || !bed->as_bool()) return where + ": \"lecho\" must be true or false";
            s.bed = *bed->as_bool();
            if (!int_in(r.find("camino_min"), 0, 240, s.walk_minutes)) return where + ": \"camino_min\" must be 0..240";
            if (!fixed_in(r.find("camino_dureza"), Fixed::zero(), Fixed::lit(1.5), s.walk_hardness)) {
                return where + ": \"camino_dureza\" must be in 0..1.5";
            }
        } else if (type == "temperatura") {
            std::int32_t month = 0;
            if (!int_in(r.find("mes"), 1, 12, month)) return where + ": \"mes\" must be 1-12";
            const auto m = static_cast<std::size_t>(month - 1);
            if (seen_month[m]) return where + ": repeated month";
            seen_month[m] = true;
            if (!fixed_in(r.find("media_c"), Fixed::from_int(-20), Fixed::from_int(40), data.month_mean_c[m])) {
                return where + ": \"media_c\" must be in -20..40";
            }
            const std::optional<std::uint8_t> season = code_of(r.find("salud"), kSeasonIds);
            if (!season) return where + ": \"salud\" must be fria, templada or calida";
            data.health_season[m] = *season;
        } else {
            return where + ": unknown \"tipo\"";
        }
    }
    for (std::size_t p = 0; p < std::size(kNeedsParameters); ++p) {
        if (!seen_param[p]) return "necesidades: missing parameter " + std::string(kNeedsParameters[p].id);
    }
    for (std::size_t a = 0; a < seen_hardness.size(); ++a) {
        if (!seen_hardness[a]) return "necesidades: missing \"dureza\" of " + agenda.activities[a].id;
    }
    for (std::size_t k = 0; k < kSites; ++k) {
        if (!seen_site[k]) return "necesidades: missing \"dormir\" " + std::string(kSiteIds[k]);
    }
    for (std::size_t m = 0; m < 12; ++m) {
        if (!seen_month[m]) return "necesidades: missing \"temperatura\" of month " + std::to_string(m + 1);
    }
    if (data.hardness[agenda_code::kRest] != Fixed::zero()) return "necesidades: resting must cost nothing";
    const NeedsParams& p = data.params;
    if (!(p.level_some > p.level_tired && p.level_tired > p.level_very && p.level_very > p.level_exhausted)) {
        return "necesidades: umbral_algo > umbral_cansada > umbral_muy > umbral_agotada";
    }
    if (!(p.level_full_work >= p.level_very)) return "necesidades: umbral_rinde must be >= umbral_muy";
    if (!(p.factor_tired >= p.factor_very && p.factor_very >= p.factor_exhausted)) {
        return "necesidades: factor_cansada >= factor_muy >= factor_agotada";
    }
    if (p.grades_very > p.grades_exhausted) return "necesidades: calidad_menos_muy <= calidad_menos_agotada";
    const std::pair<std::int32_t, std::int32_t> ordered[] = {
        {p.cold_days_min, p.cold_days_max},   {p.fever_days_min, p.fever_days_max}, {p.chest_days_min, p.chest_days_max},
        {p.small_child_age, p.mature_age},    {p.mature_age, p.elder_age},          {p.cold_night, p.very_cold_night}};
    for (const auto& [low, high] : ordered) {
        if (low > high) return "necesidades: a minimum above its maximum (days, ages or cold nights)";
    }
    if (p.contagious_days > p.cold_days_min || p.fever_days_max > p.cold_days_min) {
        return "necesidades: dias_contagio and calentura_dias_max must not pass catarro_dias_min";
    }
    if (data.rain[agenda_code::kRest] != kCovered) return "necesidades: resting is always a_cubierto";

    std::uint64_t h = hash_mix(kHashSeed, data.hardness.size());
    for (const Activity& a : agenda.activities) h = mix_text(h, a.id);
    for (const std::string_view id : kSiteIds) h = mix_text(h, id);
    data.fingerprint = h;
    return {};
}

}  // namespace

Fixed NeedsData::night_c(std::int32_t month) const noexcept {
    if (month < 0 || month >= 12) return Fixed::zero();
    return month_mean_c[static_cast<std::size_t>(month)] - params.night_below_mean + params.epoch_correction;
}

std::uint8_t NeedsData::rain_behaviour(std::uint8_t activity, std::uint8_t intensity) const noexcept {
    if (intensity == weather_code::kDry || activity >= rain.size()) return kCovered;
    if (intensity == weather_code::kDrizzle) return drizzle[activity];
    return intensity == weather_code::kStorm ? storm[activity] : rain[activity];
}

std::int32_t NeedsData::soak_minutes(std::uint8_t intensity, bool forest) const noexcept {
    const std::int32_t m = intensity == weather_code::kDrizzle ? params.soak_drizzle_min
                           : intensity == weather_code::kRain  ? params.soak_rain_min
                           : intensity == weather_code::kStorm ? params.soak_storm_min
                                                               : 0;
    return forest ? m * params.forest_soak_factor : m;
}

NeedsLoadResult needs_from_json(const json::Value& document, const AgendaData& agenda) {
    NeedsData data;
    std::string error = parse(document, agenda, data);
    if (!error.empty()) return fail(std::move(error));
    NeedsLoadResult result;
    result.data = std::move(data);
    return result;
}

NeedsLoadResult load_needs(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    NeedsLoadResult result = needs_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

namespace {

// ---- being wet (§24): one person's state along the day.
// Shares of being soaked or of drying are integers out of kWhole (exact and
// cheap: no Fixed division in the daily loop).
constexpr std::int64_t kWhole = std::int64_t{1} << 20;

struct Wet {
    bool soaked = false;
    bool ever = false;            // soaked at some time today
    std::int64_t soak = 0;        // way to being soaked (0..kWhole) while not soaked
    std::int64_t dry_left = 0;    // share still to dry (0..kWhole) while soaked
    std::int32_t episode = 0;     // minutes of the open episode
    std::int32_t excess = 0;      // beyond the tolerance, episodes closed today
    std::int32_t longest = 0;
};

// Minutes to dry at home without any fire (P510): far beyond a day, nothing dries.
constexpr std::int32_t kNoDrying = std::int32_t{1} << 20;

// Minutes to cover `share` of kWhole at `minutes_for_whole`, rounded up.
std::int32_t minutes_for(std::int64_t share, std::int32_t minutes_for_whole) noexcept {
    return static_cast<std::int32_t>((share * minutes_for_whole + kWhole - 1) / kWhole);
}

// Minutes at the open until soaked (0 if already soaked).
std::int32_t to_soak(const Wet& w, std::int32_t soak_min) noexcept {
    return w.soaked ? 0 : minutes_for(kWhole - w.soak, soak_min);
}

void expose(Wet& w, std::int32_t minutes, std::int32_t soak_min) noexcept {
    if (minutes <= 0 || soak_min <= 0) return;
    if (!w.soaked) {
        const std::int32_t need = to_soak(w, soak_min);
        if (need > minutes) {
            w.soak = std::min(kWhole - 1, w.soak + minutes * kWhole / soak_min);
            return;
        }
        w.soaked = true;
        w.ever = true;
        w.soak = 0;
        w.episode = minutes - need;
    } else {
        w.episode += minutes;
    }
    w.dry_left = kWhole;
}

void close_episode(Wet& w, std::int32_t tolerance) noexcept {
    w.excess += std::max(0, w.episode - tolerance);
    w.longest = std::max(w.longest, w.episode);
    w.soaked = false;
    w.episode = 0;
    w.dry_left = 0;
}

// Dries for up to `minutes` where it takes dry_min to dry from soaked; the
// minutes of drying count in the episode (§24.2). Returns the minutes it took
// (all of them if still wet). Someone not soaked loses the way to being soaked.
std::int32_t dry(Wet& w, std::int32_t minutes, std::int32_t dry_min, std::int32_t tolerance) noexcept {
    if (!w.soaked) {
        w.soak = 0;
        return 0;
    }
    if (minutes <= 0) return 0;
    const std::int32_t need = std::max(1, minutes_for(w.dry_left, dry_min));
    if (need <= minutes) {
        w.episode += need;
        close_episode(w, tolerance);
        return need;
    }
    w.dry_left = std::max<std::int64_t>(1, w.dry_left - minutes * kWhole / dry_min);
    w.episode += minutes;
    return minutes;
}

// Daily risk h with (1 - h)^days = 1 - total (§28.2), by bisection.
Fixed daily_hazard(Fixed total, std::int32_t days) noexcept {
    if (days <= 1 || total >= Fixed::one()) return std::min(total, Fixed::one());
    const Fixed target = Fixed::one() - total;
    Fixed lo;
    Fixed hi = total;
    for (int i = 0; i < 40; ++i) {
        const Fixed mid = Fixed::from_raw((lo.raw() + hi.raw()) / 2);
        Fixed survive = Fixed::one();
        for (std::int32_t d = 0; d < days; ++d) survive = survive * (Fixed::one() - mid);
        if (survive > target) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return hi;
}

// Stream ids of the health: a fixed tag, the person and the day. Never renumber.
constexpr std::uint64_t kHealthTag = 0x484C5448ULL;  // "HLTH"
constexpr std::uint64_t kSequelTag = 0x5345514CULL;  // "SEQL": the sequel of a wound when it heals (stage 4b)

constexpr std::string_view kForestPlace = "bosque";

}  // namespace

// ------------------------------------------------------------------ system

NeedsSystem::NeedsSystem(NeedsData data, const AgendaSystem* agenda, const FoodSystem* food,
                         const ConstructionSystem* construction)
    : data_(std::move(data)), agenda_(agenda), food_(food), construction_(construction) {
    if (agenda_ != nullptr) {
        const Activity* reap = agenda_->data().find_activity(kReapActivity);
        if (reap != nullptr) reap_activity_ = static_cast<std::uint8_t>(reap - agenda_->data().activities.data());
        const Activity* watch = agenda_->data().find_activity("vigilar_noche");
        if (watch != nullptr) watch_activity_ = static_cast<std::uint8_t>(watch - agenda_->data().activities.data());
        const AgendaPlace* forest = agenda_->data().find_place(kForestPlace);
        if (forest != nullptr) forest_place_ = static_cast<std::uint8_t>(forest - agenda_->data().places.data());
    }
    const NeedsParams& p = data_.params;
    for (std::size_t k = 0; k < kSites; ++k) {
        const SleepSite& site = data_.sites[k];
        walk_[k] = Fixed::ratio(site.walk_minutes, 60) * site.walk_hardness * p.cost_per_hour;
    }
    for (std::int32_t month = 0; month < 12; ++month) {
        DayCosts& c = costs_[static_cast<std::size_t>(month)];
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            const Fixed hours = Fixed::ratio(agenda_ != nullptr ? agenda_->slot_minutes(s, month) : 0, 60);
            c.cost[s] = hours * p.cost_per_hour;
            c.rest[s] = p.rest_recovery * hours;
        }
    }
}

bool NeedsSystem::enabled_for(SettlementId settlement) const noexcept {
    return std::binary_search(settlements_.begin(), settlements_.end(), settlement);
}

void NeedsSystem::seed(PersonId id) {
    if (people_.size() < id) people_.resize(id);
    PersonNeeds& n = people_[id - 1];
    n = PersonNeeds{};
    n.rest = data_.params.initial_level;
    n.evening_level = n.rest;
    n.sleep_quality = Fixed::one();
    n.flags = kTracked;
}

bool NeedsSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement) || enabled_for(settlement)) return false;
    settlements_.insert(std::upper_bound(settlements_.begin(), settlements_.end(), settlement), settlement);
    const People& people = world.people();
    for (const PersonId id : people.living()) {
        if (people.all()[id - 1].home != settlement) continue;
        if (person(id) == nullptr) seed(id);
    }
    return true;
}

const NeedsSystem::PersonNeeds* NeedsSystem::person(PersonId id) const noexcept {
    if (id == kNobody || id > people_.size() || (people_[id - 1].flags & kTracked) == 0) return nullptr;
    return &people_[id - 1];
}

std::optional<Fixed> NeedsSystem::morning_level(PersonId id) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return std::nullopt;
    return n->rest;
}

bool NeedsSystem::slept_away(PersonId id) const noexcept {
    const PersonNeeds* n = person(id);
    return n != nullptr && (n->flags & kSleptAway) != 0;
}

bool NeedsSystem::out_of_bed(PersonId id) const noexcept {
    if (agenda_ == nullptr) return false;
    for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
        const SlotPlan* plan = agenda_->plan(id, s);
        if (plan != nullptr && (plan->activity != agenda_code::kRest || plan->place != agenda_code::kHome)) return true;
    }
    return false;
}

bool NeedsSystem::bedridden(PersonId id) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return false;
    if (n->health == kFever || n->health == kChest) return true;
    return wound_in_bed(id);
}

std::uint8_t NeedsSystem::rest_word(Fixed level) const noexcept {
    const NeedsParams& p = data_.params;
    if (level < p.level_exhausted) return kWordExhausted;
    if (level < p.level_very) return kWordVeryTired;
    if (level < p.level_tired) return kWordTired;
    if (level < Fixed::from_int(kBitTiredLevel)) return kWordBitTired;
    return kWordRested;
}

NeedsSystem::Words NeedsSystem::words(PersonId id) const noexcept {
    Words w;
    const PersonNeeds* n = person(id);
    if (n == nullptr) return w;
    w.tired = rest_word(n->evening_level);
    w.cold = n->cold > kFrozenDegrees ? kWordFrozen : n->cold > kMuchColdDegrees ? kWordMuchCold : kWordNoCold;
    w.wet = n->wet_excess_min > 0 ? kWordSoaked : n->wet_min > 0 ? kWordWet : kWordDry;
    w.hungry = food_ != nullptr && food_->hunger_of(id) >= food_->data().params.hunger_low_days;
    return w;
}

const NeedsSystem::WoundState* NeedsSystem::wound(PersonId id) const noexcept {
    const auto it = std::lower_bound(wounds_.begin(), wounds_.end(), id,
                                     [](const WoundState& w, PersonId p) { return w.person < p; });
    return it != wounds_.end() && it->person == id ? &*it : nullptr;
}

bool NeedsSystem::wounded(PersonId id) const noexcept {
    if (wound(id) != nullptr) return true;
    if (conflicts_ == nullptr) return false;
    for (const WoundOut& w : conflicts_->wounds()) {
        if (w.person == id) return true;
    }
    for (const MortalWound& m : conflicts_->mortal()) {
        if (m.person == id) return true;
    }
    return false;
}

bool NeedsSystem::wound_in_bed(PersonId id) const noexcept {
    if (const WoundState* w = wound(id); w != nullptr && w->bed_days > 0) return true;
    if (conflicts_ == nullptr) return false;
    for (const WoundOut& w : conflicts_->wounds()) {
        if (w.person == id && (w.bed_days > 0 || w.die_day >= 0)) return true;
    }
    for (const MortalWound& m : conflicts_->mortal()) {
        if (m.person == id) return true;
    }
    return false;
}

Fixed NeedsSystem::wound_factor(PersonId id) const noexcept {
    const WoundState* w = wound(id);
    if (w == nullptr || conflicts_ == nullptr || conflicts_->war() == nullptr) return Fixed::one();
    return conflicts_->war()->wounds[w->type].work;
}

// ------------------------------------------------------------------ sequels (stage 4b)

void NeedsSystem::add_sequels(PersonId id, std::uint8_t mask) {
    auto it = std::lower_bound(sequels_.begin(), sequels_.end(), id,
                               [](const SequelState& q, PersonId p) { return q.person < p; });
    if (it != sequels_.end() && it->person == id) {
        it->mask = static_cast<std::uint8_t>(it->mask | mask);
    } else {
        sequels_.insert(it, SequelState{id, mask});
    }
}

void NeedsSystem::add_sequel_for_test(PersonId id, std::uint8_t code) {
    if (id != kNobody && code < war_code::kSequels) add_sequels(id, static_cast<std::uint8_t>(1U << code));
}

std::uint8_t NeedsSystem::sequels_of(PersonId id) const noexcept {
    if (sequels_.empty()) return 0;
    const auto it = std::lower_bound(sequels_.begin(), sequels_.end(), id,
                                     [](const SequelState& q, PersonId p) { return q.person < p; });
    return it != sequels_.end() && it->person == id ? it->mask : 0;
}

const NeedsSystem::SequelTable& NeedsSystem::sequel_table() const noexcept {
    if (sequel_table_.ready) return sequel_table_;
    const WarData* war = conflicts_ != nullptr ? conflicts_->war() : nullptr;
    if (war == nullptr || agenda_ == nullptr) return sequel_table_;  // stays not ready: every factor is 1
    const AgendaData& ad = agenda_->data();
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        for (const std::string& id : war->sequels[k].activities) {
            for (std::size_t a = 0; a < ad.activities.size() && a < 64; ++a) {
                if (ad.activities[a].id == id) sequel_table_.activities[k] |= std::uint64_t{1} << a;
            }
        }
    }
    sequel_table_.war = war;
    sequel_table_.ready = true;
    return sequel_table_;
}

Fixed NeedsSystem::sequel_work(PersonId id, std::uint8_t activity) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0 || activity >= 64) return Fixed::one();
    const SequelTable& t = sequel_table();
    if (!t.ready) return Fixed::one();
    Fixed f = Fixed::one();
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0 && (t.activities[k] >> activity & 1U) != 0) f = f * t.war->sequels[k].work;
    }
    return f;
}

std::int32_t NeedsSystem::sequel_quality(PersonId id, std::uint8_t activity) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0 || activity >= 64) return 0;
    const SequelTable& t = sequel_table();
    if (!t.ready) return 0;
    std::int32_t grades = 0;
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0 && (t.activities[k] >> activity & 1U) != 0) grades += t.war->sequels[k].quality;
    }
    return grades;
}

Fixed NeedsSystem::sequel_agenda(PersonId id, std::uint8_t activity) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0 || activity >= 64) return Fixed::one();
    const SequelTable& t = sequel_table();
    if (!t.ready) return Fixed::one();
    Fixed f = Fixed::one();
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0 && (t.activities[k] >> activity & 1U) != 0) f = f * t.war->sequels[k].agenda_weight;
    }
    return f;
}

Fixed NeedsSystem::sequel_walk(PersonId id) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0) return Fixed::one();
    const SequelTable& t = sequel_table();
    if (!t.ready) return Fixed::one();
    Fixed f = Fixed::one();
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0) f = f * t.war->sequels[k].walk;
    }
    return f;
}

Fixed NeedsSystem::sequel_scalar(PersonId id, bool chest) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0) return Fixed::one();
    const SequelTable& t = sequel_table();
    if (!t.ready) return Fixed::one();
    Fixed f = Fixed::one();
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0) f = f * (chest ? t.war->sequels[k].chest : t.war->sequels[k].rest_cost);
    }
    return f;
}

bool NeedsSystem::goes_out(PersonId id) const noexcept {
    const std::uint8_t mask = sequels_of(id);
    if (mask == 0) return true;
    const SequelTable& t = sequel_table();
    if (!t.ready) return true;
    for (std::size_t k = 0; k < war_code::kSequels; ++k) {
        if ((mask >> k & 1U) != 0 && !t.war->sequels[k].goes_out) return false;
    }
    return true;
}

Fixed NeedsSystem::work_factor_today(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return wound_factor(id);
    return factor_for(level_today(world, id, slot)) * wound_factor(id);
}

// The wounds of yesterday (the conflicts ran after us) are taken this morning;
// those being healed count one day down (P780-P782).
void NeedsSystem::take_wounds(World& world) {
    if (wounds_.empty() && (conflicts_ == nullptr || conflicts_->wounds().empty())) return;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const WarData* war = conflicts_ != nullptr ? conflicts_->war() : nullptr;
    for (WoundState& w : wounds_) {
        --w.days;
        w.bed_days = std::max(0, w.bed_days - 1);
        if (w.days <= 0 && !all[w.person - 1].is_dead()) {
            // Stage 4b (P666, P773): the sequel is drawn when it heals, for
            // ever; a cut or a stab always leaves its scar.
            std::uint8_t gained = 0;
            if (war != nullptr) {
                const Wound& kind = war->wounds[w.type];
                const Fixed share = w.infected ? kind.sequel_infected : kind.sequel;
                if (share > Fixed::zero() && kind.sequel_count > 0) {
                    Rng rng = world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kSequelTag), w.person),
                                                    static_cast<std::uint64_t>(today)));
                    if (rng.chance(share)) {
                        const std::int64_t pick = rng.uniform_int(0, kind.sequel_count - 1);
                        gained = static_cast<std::uint8_t>(1U << kind.sequels[static_cast<std::size_t>(pick)]);
                    }
                }
                if (kind.scar) gained = static_cast<std::uint8_t>(gained | (1U << war_code::kScar));
            }
            const bool lasting = (gained & ~(1U << war_code::kScar)) != 0;
            world.record_event(event_kind::kWound, w.person, 0,
                               chase_code::wound_value(w.type, lasting ? chase_code::kPhaseSequel : chase_code::kPhaseCured,
                                                       w.conflict, false, gained));
            if (gained != 0) add_sequels(w.person, gained);
        }
    }
    std::erase_if(wounds_, [&](const WoundState& w) { return w.days <= 0 || all[w.person - 1].is_dead(); });
    if (conflicts_ == nullptr || conflicts_->outputs_day() != today - 1) return;
    for (const WoundOut& o : conflicts_->wounds()) {
        if (o.die_day >= 0 || o.person == kNobody || o.person > all.size() || all[o.person - 1].is_dead()) continue;
        if (!enabled_for(all[o.person - 1].home)) continue;
        WoundState in;
        in.person = o.person;
        in.type = o.type;
        in.days = o.days;
        in.bed_days = o.bed_days;
        in.infected = o.infected;
        in.conflict = o.conflict;
        auto it = std::lower_bound(wounds_.begin(), wounds_.end(), o.person,
                                   [](const WoundState& w, PersonId p) { return w.person < p; });
        if (it != wounds_.end() && it->person == o.person) {
            // Two wounds: the worse type, the longer healing and bed.
            it->type = std::max(it->type, in.type);
            it->days = std::max(it->days, in.days);
            it->bed_days = std::max(it->bed_days, in.bed_days);
            it->infected = it->infected || in.infected;
        } else {
            wounds_.insert(it, in);
        }
    }
}

const DayWeather& NeedsSystem::weather_today(const World& world) const {
    static const DayWeather kDryDay{};
    if (food_ == nullptr) return kDryDay;
    return weather_.today(world, food_->data(), &food_->weather());
}

const DayWeather& NeedsSystem::weather_tomorrow(const World& world) const {
    static const DayWeather kDryDay{};
    if (food_ == nullptr) return kDryDay;
    return tomorrow_.ahead(world, food_->data(), &food_->weather(), 1);
}

Fixed NeedsSystem::respiratory_share(SettlementId settlement, std::int64_t age_years) const noexcept {
    if (test_.no_health || !enabled_for(settlement)) return Fixed::zero();
    const NeedsParams& p = data_.params;
    if (age_years < 1) return p.resp_share_infant;
    if (age_years < p.small_child_age) return p.resp_share_child;
    if (age_years < p.mature_age) return p.resp_share_adult;
    if (age_years < p.elder_age) return p.resp_share_mature;
    return p.resp_share_elder;
}

const NeedsSystem::DayCosts& NeedsSystem::day_costs(std::int32_t month) const noexcept {
    return costs_[static_cast<std::size_t>(std::clamp(month, 0, 11))];
}

Fixed NeedsSystem::run_day(const World& world, PersonId id, Fixed level, std::size_t until, const DayCosts& costs,
                           const Extras* extras, bool heat_today) const noexcept {
    if (agenda_ == nullptr || !agenda_->enabled() || agenda_->planned_day() != world.days_elapsed()) return level;
    const NeedsParams& p = data_.params;
    const Person& who = world.people().all()[id - 1];
    const bool minor = People::age_years(who, world.days_elapsed()) < p.full_cost_age;
    const Fixed hundred = Fixed::from_int(100);
    const bool heat = until > agenda_code::kAfternoon && heat_today;
    bool reaps = false;
    // Stage 4b: a weak chest tires more in the hard tasks.
    const Fixed chest_cost = sequels_.empty() ? Fixed::one() : sequel_scalar(id, false);
    for (std::size_t s = 0; s < until && s < agenda_code::kSlots; ++s) {
        const SlotPlan* plan = agenda_->plan(id, s);
        if (plan == nullptr || plan->activity >= data_.hardness.size()) continue;
        if (plan->activity == agenda_code::kRest && s != agenda_code::kEvening) {
            level = level + costs.rest[s] * (hundred - level);
        } else {
            Fixed cost = data_.hardness[plan->activity] * costs.cost[s];
            // The afternoon heat at the open, for a hard task (§26).
            if (heat && s == agenda_code::kAfternoon && plan->place != agenda_code::kHome &&
                data_.hardness[plan->activity] >= p.heat_hardness_min) {
                cost = cost * p.heat_cost;
            }
            if (chest_cost != Fixed::one() && data_.hardness[plan->activity] >= p.heat_hardness_min) cost = cost * chest_cost;
            level = level - (minor ? cost * p.minor_cost : cost);
            reaps = reaps || (s != agenda_code::kEvening && plan->activity == reap_activity_);
        }
        level = std::clamp(level, Fixed::zero(), hundred);
    }
    if (extras != nullptr) {
        Fixed cost;
        if (reaps) cost = extras->reap_cost;  // hardness 1 (P383)
        cost = cost + extras->walk_cost;
        level = std::clamp(level - (minor ? cost * p.minor_cost : cost), Fixed::zero(), hundred);
    }
    return level;
}

Fixed NeedsSystem::level_at(const World& world, PersonId id, std::size_t slot) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return Fixed::from_int(100);
    return run_day(world, id, n->rest, slot, day_costs(month_of(world.date().day_of_year)), nullptr,
                   slot > agenda_code::kAfternoon && weather_today(world).heat);
}

Fixed NeedsSystem::level_today(const World& world, PersonId id, std::size_t slot) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return Fixed::from_int(100);
    const std::int64_t today = world.days_elapsed();
    const Fixed dawn = id <= dawn_.size() && dawn_[id - 1].day == today ? dawn_[id - 1].level : n->rest;
    return run_day(world, id, dawn, slot, day_costs(month_of(world.date().day_of_year)), nullptr,
                   slot > agenda_code::kAfternoon && weather_today(world).heat);
}

Fixed NeedsSystem::factor_for(Fixed level) const noexcept {
    const NeedsParams& p = data_.params;
    if (level >= p.level_full_work) return Fixed::one();
    if (level >= p.level_very) return p.factor_tired;
    if (level >= p.level_exhausted) return p.factor_very;
    return p.factor_exhausted;
}

OrderResult NeedsSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kPersonNight && order.kind != order_kind::kPersonWet) return OrderResult::not_mine();
    const std::span<const Person> all = world.people().all();
    if (order.target == kNobody || order.target > all.size() || all[order.target - 1].is_dead() ||
        !enabled_for(all[order.target - 1].home)) {
        return OrderResult::rejected(order_reason::kInvalidTarget);
    }
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (order.kind == order_kind::kPersonNight ? (q[0] < 0 || q[0] > 2 || q[1] != 0)
                                               : (q[0] < 0 || q[0] >= static_cast<std::int64_t>(agenda_code::kSlots) ||
                                                  q[1] < 0 || q[1] > 1)) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    if (q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
    if (orders_day_ != world.days_elapsed()) {
        day_orders_.clear();
        orders_day_ = world.days_elapsed();
    }
    DayOrders* d = nullptr;
    for (DayOrders& o : day_orders_) {
        if (o.id == order.target) d = &o;
    }
    if (d == nullptr) {
        day_orders_.push_back(DayOrders{});
        d = &day_orders_.back();
        d->id = order.target;
    }
    if (order.kind == order_kind::kPersonNight) {
        d->night = static_cast<std::uint8_t>(q[0]);
    } else {
        const auto bit = static_cast<std::uint8_t>(1U << q[0]);
        d->dry_mask = static_cast<std::uint8_t>(q[1] == 0 ? d->dry_mask | bit : d->dry_mask & ~bit);
        d->endure_mask = static_cast<std::uint8_t>(q[1] == 1 ? d->endure_mask | bit : d->endure_mask & ~bit);
    }
    return OrderResult::applied();
}

const NeedsSystem::DayOrders* NeedsSystem::orders_of(const World& world, PersonId id) const noexcept {
    if (orders_day_ != world.days_elapsed()) return nullptr;
    for (const DayOrders& o : day_orders_) {
        if (o.id == id) return &o;
    }
    return nullptr;
}

std::size_t NeedsSystem::night_site(const World& world, PersonId id) const noexcept {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || id > all.size()) return kFinishedHut;
    const std::size_t home = site_of(id, all[id - 1].home);
    const DayOrders* o = orders_of(world, id);
    if (o == nullptr || o->night != 1 || agenda_ == nullptr) return home;
    const SlotPlan* evening = agenda_->plan(id, agenda_code::kEvening);
    return evening != nullptr && evening->place != agenda_code::kHome ? kOpenAir : home;
}

NeedsSystem::Exposure NeedsSystem::exposure(const World& world, PersonId id) const {
    const PersonNeeds* n = person(id);
    if (n == nullptr || agenda_ == nullptr || !agenda_->enabled() || agenda_->planned_day() != world.days_elapsed()) {
        Exposure e;
        e.worked.fill(Fixed::one());
        e.climate.fill(Fixed::one());
        return e;
    }
    return exposure_with(world, id, *n, weather_today(world), month_of(world.date().day_of_year),
                         site_of(id, world.people().all()[id - 1].home), orders_of(world, id), night_site(world, id));
}

NeedsSystem::Exposure NeedsSystem::exposure_with(const World& world, PersonId id, const PersonNeeds& person_needs,
                                                 const DayWeather& w, std::int32_t month, std::size_t site,
                                                 const DayOrders* orders, std::size_t night_place) const {
    if (night_place >= kSites) night_place = site;
    Exposure e;
    e.worked.fill(Fixed::one());
    e.climate.fill(Fixed::one());
    const PersonNeeds* n = &person_needs;
    const NeedsParams& p = data_.params;
    if (!w.rains() && !w.frost && !w.heat && n->wet_min == 0 && night_place == site) {
        // A dry, mild day for someone dry: nothing to soak or dry (the most common case).
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* plan = agenda_->plan(id, s);
            if (plan != nullptr && plan->place != agenda_code::kHome && plan->activity < data_.hardness.size() &&
                data_.hardness[plan->activity] >= p.heat_hardness_min) {
                e.hard_work = true;
            }
        }
        return e;
    }
    // Home is the shelter (or nothing) for a house without a hut: it leaks with a storm.
    const bool shelter_home = site == kShelter || site == kOpenAir;
    std::int32_t home_dry = shelter_home ? p.dry_shelter_min : p.dry_hearth_min;
    // The hearth of tonight (P510): a poor fire dries slower; without fire nothing dries at home.
    const std::uint8_t hearth = hearth_of(world, id);
    if (hearth == zone_code::kFirePoor) {
        home_dry = static_cast<std::int32_t>(std::max<std::int64_t>(1, (Fixed::from_int(home_dry) * p.poor_fire_dry).round_int()));
    } else if (hearth == zone_code::kFireNone) {
        home_dry = kNoDrying;
    }
    const std::int32_t tolerance = p.wet_tolerance_min;
    Wet wet;
    if (n->wet_min > 0) {
        wet.soaked = true;
        wet.ever = true;
        wet.dry_left = kWhole;
        wet.episode = n->wet_min;
    }
    std::size_t current = agenda_code::kSlots;  // the slot being walked (kSlots: the night)
    const auto at_home = [&](std::int32_t minutes, std::uint8_t rain) {
        if (shelter_home && rain == weather_code::kStorm) {
            if (current < agenda_code::kSlots && minutes > 0) e.rained_on[current] = true;
            expose(wet, minutes, p.soak_storm_min * p.shelter_soak_factor);
        } else {
            dry(wet, minutes, home_dry, tolerance);
        }
    };
    std::int32_t day_minutes = 0;
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        const std::int32_t minutes = agenda_->slot_minutes(s, month);
        day_minutes += minutes;
        const std::uint8_t rain = w.rain[s];
        current = s;
        e.wet_start[s] = wet.soaked;
        const SlotPlan* plan = agenda_->plan(id, s);
        if (plan == nullptr || plan->activity >= data_.hardness.size() || plan->place == agenda_code::kHome ||
            minutes <= 0) {
            at_home(minutes, rain);
            continue;
        }
        const Fixed hardness = data_.hardness[plan->activity];
        if (s != agenda_code::kEvening && hardness >= p.heat_hardness_min) e.hard_work = true;
        const bool forest = plan->place == forest_place_;
        const std::uint8_t behaviour = data_.rain_behaviour(plan->activity, rain);
        std::int32_t worked = minutes;
        // §25.2: whoever starts the slot wet goes home to dry first, unless the task does not wait.
        // The led person may endure (604 p1 = 1) or dry even in a task that does not wait (p1 = 0).
        const bool endure = orders != nullptr && agenda_code::has_slot(orders->endure_mask, s);
        const bool dries = orders != nullptr && agenda_code::has_slot(orders->dry_mask, s);
        if (wet.soaked && (behaviour != kKeepOn || dries) && !endure && !test_.no_rain_rule &&
            !(shelter_home && rain == weather_code::kStorm)) {
            const std::int32_t took = dry(wet, minutes, home_dry, tolerance);
            e.dried[s] = took;
            worked -= took;
        }
        if (rain != weather_code::kDry) {
            if (worked > 0) e.rained_on[s] = true;
            const std::int32_t soak = data_.soak_minutes(rain, forest);
            if (behaviour == kReturn && !test_.no_rain_rule && !endure) {
                const std::int32_t out = std::min(worked, to_soak(wet, soak) + p.return_min);
                expose(wet, out, soak);
                const std::int32_t back = worked - out;
                at_home(back, rain);
                e.dried[s] += back;
                worked = out;
            } else {
                expose(wet, worked, soak);
            }
            e.climate[s] = rain == weather_code::kDrizzle ? p.factor_drizzle
                           : rain == weather_code::kRain  ? p.factor_rain
                                                          : p.factor_storm;
        } else {
            dry(wet, worked, p.dry_open_min, tolerance);
        }
        if (s == agenda_code::kMorning && w.frost) e.climate[s] = e.climate[s] * p.factor_frost;
        if (s == agenda_code::kAfternoon && w.heat && hardness >= p.heat_hardness_min) {
            e.climate[s] = e.climate[s] * p.factor_heat;
            e.heat_work = true;
        }
        if (worked != minutes) e.worked[s] = Fixed::from_raw((std::int64_t{worked} << 32) / minutes);
    }
    // The night where the house sleeps (§24.3).
    current = agenda_code::kSlots;
    const std::int32_t night = std::max(0, 24 * 60 - day_minutes);
    const std::uint8_t rain = w.rain[weather_code::kNight];
    if (night_place == kOpenAir && rain != weather_code::kDry) {
        expose(wet, night, data_.soak_minutes(rain, false));
    } else {
        at_home(night, rain);
    }
    e.wet_night = wet.soaked;
    e.soaked = wet.ever;
    e.longest_min = std::max(wet.longest, wet.episode);
    if (wet.soaked) {
        // Counted today; tomorrow goes on from the tolerance at most.
        wet.excess += std::max(0, wet.episode - tolerance);
        e.carried_min = std::max(1, std::min(wet.episode, tolerance));
    }
    e.excess_min = std::min(wet.excess, p.excess_max_h * 60);
    return e;
}

Fixed NeedsSystem::rest_factor(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return Fixed::one();
    return factor_for(level_at(world, id, slot));
}

Fixed NeedsSystem::work_factor(const World& world, PersonId id, std::size_t slot) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return Fixed::one();
    Fixed f = factor_for(level_at(world, id, slot));
    if (slot < agenda_code::kSlots) {
        const Exposure e = exposure(world, id);
        f = f * e.climate[slot] * e.worked[slot];
    }
    if (n->health == kCough) f = f * data_.params.cough_factor;
    if (n->health == kConvalescent) f = f * data_.params.convalescent_factor;
    if (!wounds_.empty()) f = f * wound_factor(id);
    // Stage 4b: a lasting sequel in the activities it touches.
    if (!sequels_.empty() && slot < agenda_code::kSlots && agenda_ != nullptr) {
        if (const SlotPlan* plan = agenda_->plan(id, slot); plan != nullptr) f = f * sequel_work(id, plan->activity);
    }
    // Out with fever or the mal de pecho, against the advice (§31): half.
    if (slot < agenda_code::kSlots && bedridden(id) && out_of_bed(id)) f = f * Fixed::lit(0.5);
    return f;
}

std::int32_t NeedsSystem::quality_penalty(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return 0;
    const Fixed level = level_at(world, id, slot);
    std::int32_t grades = 0;
    if (level < data_.params.level_exhausted) {
        grades = data_.params.grades_exhausted;
    } else if (level < data_.params.level_very) {
        grades = data_.params.grades_very;
    }
    // Stage 4b: a clumsy hand loses a grade more in the crafts of the hand.
    if (!sequels_.empty() && slot < agenda_code::kSlots && agenda_ != nullptr) {
        if (const SlotPlan* plan = agenda_->plan(id, slot); plan != nullptr) grades += sequel_quality(id, plan->activity);
    }
    return grades;
}

Fixed NeedsSystem::accident_risk(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return Fixed::one();
    const NeedsParams& p = data_.params;
    const Fixed level = level_at(world, id, slot);
    Fixed risk = level < p.level_exhausted ? p.risk_exhausted : level < p.level_very ? p.risk_very : Fixed::one();
    if (food_ != nullptr && food_->hunger_of(id) >= food_->data().params.hunger_mid_days) risk = risk * p.risk_hunger;
    return risk;
}

std::size_t NeedsSystem::site_of(PersonId id, SettlementId settlement) const noexcept {
    if (test_.site >= 0 && test_.site < static_cast<std::int32_t>(kSites)) return static_cast<std::size_t>(test_.site);
    if (construction_ == nullptr || !construction_->enabled_for(settlement)) return kFinishedHut;
    const ConstructionSystem::PersonState* s = construction_->person(id);
    switch (s != nullptr ? s->housing : build_code::kNoHousing) {
        case build_code::kOwnFinished: return kFinishedHut;
        case build_code::kOwnHabitable: return kHabitableHut;
        case build_code::kWithKin: return kWithKin;
        case build_code::kOldCastro: return kOldCastro;
        default: return kShelter;  // in a shelter, or no housing yet (contract §5.3)
    }
}

Fixed NeedsSystem::vulnerability(const World& world, PersonId id, const PersonNeeds& n,
                                 std::int64_t age_years) const noexcept {
    (void)world;
    const NeedsParams& p = data_.params;
    Fixed v = Fixed::one();
    if (food_ != nullptr) {
        const std::int32_t hunger = test_.hunger_days >= 0 ? test_.hunger_days : food_->hunger_of(id);
        const FoodParams& fp = food_->data().params;
        if (hunger >= fp.hunger_long_days) {
            v = v * p.vuln_hunger_long;
        } else if (hunger >= fp.hunger_mid_days) {
            v = v * p.vuln_hunger_mid;
        } else if (hunger >= fp.hunger_low_days) {
            v = v * p.vuln_hunger_low;
        }
    }
    // The rest of this morning (the state of last night: n.rest before the update).
    if (n.rest < p.level_exhausted) {
        v = v * p.vuln_exhausted;
    } else if (n.rest < p.level_very) {
        v = v * p.vuln_very_tired;
    }
    if (age_years < p.small_child_age) v = v * p.vuln_small_child;
    return v;
}

bool NeedsSystem::run_health(World& world, PersonId id, PersonNeeds& n, const Exposure& e, const HouseHealth& house,
                             std::int64_t age_years, std::uint8_t season) {
    const NeedsParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    // Drawn only by whoever can fall ill or die today (its own stream per person and day).
    const auto stream = [&] {
        return world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kHealthTag), id), static_cast<std::uint64_t>(today)));
    };
    const bool cold_or_wet = n.cold >= p.cold_night || e.excess_min > 0 || e.wet_night;
    // The smoke of a poor fire (P510), for whoever sleeps at home tonight.
    const bool smoke = house.hearth == zone_code::kFirePoor && (n.flags & kSleptAway) == 0;
    const bool cared = n.cared != 0;
    if (n.contagious_days > 0) --n.contagious_days;
    switch (n.health) {
        case kChest: {
            const Fixed total = age_years < p.small_child_age ? p.lethal_small
                                : age_years < p.mature_age    ? p.lethal_adult
                                : age_years < p.elder_age     ? p.lethal_mature
                                                              : p.lethal_elder;
            Fixed h = daily_hazard(total, n.chest_length);
            if (!cared) h = h * p.lethal_uncared;
            if (cold_or_wet) h = h * p.lethal_cold_wet;
            if (cared && skills_ != nullptr && agenda_ != nullptr) {
                const std::int32_t level = std::max(0, skills_->level(agenda_->carer_of(id), skill_code::kHealing));
                h = h * (Fixed::one() - p.healing_max * Fixed::ratio(std::min(level, 10), 10));
            }
            Rng rng = stream();
            if (rng.chance(std::min(h, Fixed::one()))) return true;
            if (--n.health_days <= 0) {
                n.health = p.convalescent_days > 0 ? kConvalescent : kHealthy;
                n.health_days = p.convalescent_days;
                if (n.health == kHealthy) n.immune_days = p.immune_days;
            }
            return false;
        }
        case kConvalescent:
            if (--n.health_days <= 0) {
                n.health = kHealthy;
                n.health_days = 0;
                n.immune_days = p.immune_days;
            }
            return false;
        case kFever:
        case kCough:
            // P419: the mal de pecho can come at the end of each day of fever, with
            // its total chance spread over the days and the factors of the day.
            if (n.health == kFever) {
                Fixed comp = complication(world, id, n, age_years);
                if (cold_or_wet) comp = comp * p.comp_cold_wet;
                if (smoke) comp = comp * p.poor_fire_cold;
                if (!cared) comp = comp * p.comp_uncared;
                if (agenda_ != nullptr && agenda_->planned_day() == today && out_of_bed(id)) comp = comp * p.comp_out;
                Rng rng = stream();
                if (rng.chance(std::min(comp, Fixed::one()))) {
                    n.health = kChest;
                    n.fever_days = 0;
                    n.chest_length = static_cast<std::int32_t>(rng.uniform_int(p.chest_days_min, p.chest_days_max));
                    n.health_days = n.chest_length;
                    world.record_event(event_kind::kChestIllness, id, 0, n.chest_length);
                    return false;
                }
            }
            if (n.fever_days > 0) --n.fever_days;
            if (--n.health_days <= 0) {
                n.health = kHealthy;
                n.health_days = 0;
                n.fever_days = 0;
                n.immune_days = p.immune_days;
            } else if (n.health == kFever && n.fever_days == 0) {
                n.health = kCough;
            }
            return false;
        default: break;
    }
    if (n.immune_days > 0) {
        --n.immune_days;
        return false;
    }
    // A new catarro (§27.2): season, wet and contagion.
    const Fixed vuln = vulnerability(world, id, n, age_years);
    Fixed base = season == kSeasonCold ? p.cold_base_cold : season == kSeasonMild ? p.cold_base_mild : p.cold_base_warm;
    if (n.cold >= p.very_cold_night) {
        base = base * p.cold_mult_much;
    } else if (n.cold >= p.cold_night) {
        base = base * p.cold_mult;
    }
    if (smoke) base = base * p.poor_fire_cold;
    const Fixed p_season = std::min(Fixed::one(), vuln == Fixed::one() ? base : base * vuln);
    const Fixed wet_season = season == kSeasonCold ? Fixed::one() : season == kSeasonMild ? p.wet_season_mild : p.wet_season_warm;
    const Fixed p_wet = e.excess_min > 0 ? std::min(Fixed::one(), Fixed::from_raw(p.wet_k.raw() * e.excess_min / 60) * wet_season * vuln)
                                         : Fixed::zero();
    Fixed p_contagion;
    if (house.contagious > 0) {
        Fixed each = p.contagion_p * vuln;
        if (n.site == kShelter || n.site == kWithKin) each = each * p.crowded;
        each = std::min(each, Fixed::one());
        Fixed escape = Fixed::one();
        for (std::int32_t k = 0; k < house.contagious; ++k) escape = escape * (Fixed::one() - each);
        p_contagion = Fixed::one() - escape;
    }
    Rng rng = stream();
    const Fixed chance = p_wet == Fixed::zero() && p_contagion == Fixed::zero()
                             ? p_season
                             : Fixed::one() - (Fixed::one() - p_season) * (Fixed::one() - p_wet) * (Fixed::one() - p_contagion);
    if (!rng.chance(chance)) return false;
    n.cause = p_contagion > p_wet && p_contagion > p_season ? kCauseContagion : p_wet > p_season ? kCauseWet : kCauseSeason;
    n.source = n.cause == kCauseContagion ? house.first : kNobody;
    n.health = kCough;
    n.health_days = static_cast<std::int32_t>(rng.uniform_int(p.cold_days_min, p.cold_days_max));
    n.contagious_days = p.contagious_days;
    Fixed fever = p.fever_p;
    if (vuln > Fixed::one()) fever = fever * p.fever_vulnerable;
    if (age_years >= p.elder_age) fever = fever * p.fever_elder;
    const bool has_fever = rng.chance(std::min(fever, Fixed::one()));
    world.record_event(event_kind::kCatarro, id, n.source, static_cast<std::int64_t>(n.cause) + (has_fever ? 4 : 0));
    if (!has_fever) return false;
    n.health = kFever;
    n.fever_days = static_cast<std::int32_t>(rng.uniform_int(p.fever_days_min, p.fever_days_max));
    return false;
}

// The daily chance of the mal de pecho on a day of fever (P419): the total of
// §28.1 by age, hunger and exhaustion, spread over the mean days of fever (as
// the lethality over the days in bed); the factors of the day go on top.
Fixed NeedsSystem::complication(const World& world, PersonId id, const PersonNeeds& n,
                                std::int64_t age_years) const noexcept {
    (void)world;
    const NeedsParams& p = data_.params;
    Fixed comp = p.complication_p;
    if (age_years < 1) {
        comp = comp * p.comp_infant;
    } else if (age_years < p.small_child_age) {
        comp = comp * p.comp_child;
    } else if (age_years >= p.elder_age) {
        comp = comp * p.comp_elder;
    } else if (age_years >= p.mature_age) {
        comp = comp * p.comp_mature;
    }
    if (food_ != nullptr) {
        const std::int32_t hunger = test_.hunger_days >= 0 ? test_.hunger_days : food_->hunger_of(id);
        if (hunger >= food_->data().params.hunger_long_days) {
            comp = comp * p.comp_hunger_long;
        } else if (hunger >= food_->data().params.hunger_mid_days) {
            comp = comp * p.comp_hunger_mid;
        }
    }
    if (n.evening_level < p.level_exhausted) comp = comp * p.comp_exhausted;
    if (!sequels_.empty()) comp = comp * sequel_scalar(id, true);  // stage 4b: a weak chest
    const std::int32_t mean_days = std::max(1, (p.fever_days_min + p.fever_days_max) / 2);
    return daily_hazard(std::min(comp, Fixed::one()), mean_days);
}

std::int32_t NeedsSystem::mood(const PersonNeeds& n, const Exposure& e, const DayWeather& w,
                               std::int32_t month) const noexcept {
    const NeedsParams& p = data_.params;
    std::int32_t m = 0;
    if (w.streak > p.mood_streak_from) m -= std::min(w.streak - p.mood_streak_from, p.mood_streak_max);
    if (e.excess_min > 0 || e.longest_min > p.wet_tolerance_min) {
        m += p.mood_soaked;
    } else if (e.soaked) {
        m += p.mood_wet;
    }
    if (n.cold >= p.very_cold_night) {
        m += p.mood_very_cold;
    } else if (n.cold >= p.cold_night) {
        m += p.mood_cold_night;
    }
    if (w.frost) m += p.mood_frost;
    if (e.heat_work) m += p.mood_heat;
    if (w.ended_streak >= p.mood_sun_streak) m += p.mood_sun;
    if (!w.rains() && month >= 3 && month <= 8 && !e.hard_work && !w.heat) m += p.mood_mild;
    if (n.health == kFever) m += p.mood_fever;
    if (n.health == kChest) m += p.mood_chest;
    return std::clamp(m, -10, 5);
}

void NeedsSystem::on_dawn(World& world) {
    if (settlements_.empty() || conflicts_ == nullptr || !conflicts_->defence_on()) return;
    const std::int64_t today = world.days_elapsed();
    const Fixed hundred = Fixed::from_int(100);
    for (const Chase& c : conflicts_->chases()) {
        if (c.theft_day != today - 1 || !c.heard || c.mode != chase_code::kNow || c.members.size() < 2) continue;
        for (const PersonId id : c.members) {
            if (id == kNobody || id > people_.size() || (people_[id - 1].flags & kTracked) == 0) continue;
            if (night_out_day_.size() < id) night_out_day_.resize(world.people().all().size(), -1);
            if (night_out_day_[id - 1] == today) continue;
            night_out_day_[id - 1] = today;
            PersonNeeds& n = people_[id - 1];
            n.rest = std::clamp(n.evening_level - data_.params.watch_cost, Fixed::zero(), hundred);
        }
    }
}

void NeedsSystem::on_day(World& world) {
    if (settlements_.empty()) return;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    const std::int32_t month = month_of(doy);
    const NeedsParams& p = data_.params;
    const Fixed hundred = Fixed::from_int(100);
    if (people_.size() < all.size()) people_.resize(all.size());
    take_wounds(world);

    // The cold spell (event B of the food's weather) from its date for ola_frio_dias.
    Fixed night = data_.night_c(month);
    if (food_ != nullptr && food_->weather().has(food_code::kColdSpell)) {
        const std::int32_t from = food_->data().events[food_code::kColdSpell].day;
        const std::int32_t since = (doy - from + kDaysPerYear) % kDaysPerYear;
        if (since < p.cold_spell_days) night = night - p.cold_spell_c;
    }

    // The extra hours of the norm 104 (P383): up to its day of p0 hours for
    // whoever reaps, every day or only in a year with rain at the harvest.
    const DayCosts& costs = day_costs(month);
    extras_.assign(settlements_.size(), Fixed::zero());
    for (std::size_t k = 0; k < settlements_.size(); ++k) {
        const SettlementId sid = settlements_[k];
        if (food_ == nullptr || !food_->enabled_for(sid)) continue;
        const std::optional<std::array<std::int64_t, 3>> n104 = food_->norm_in_force(order_kind::kHarvestEffort, sid, today);
        if (!n104 || (*n104)[0] <= 0 || ((*n104)[1] != 0 && !food_->weather().has(food_code::kHarvestRain))) continue;
        const std::int64_t day_minutes = std::int64_t{agenda_ != nullptr ? agenda_->slot_minutes(0, month) : 0} +
                                         (agenda_ != nullptr ? agenda_->slot_minutes(1, month) : 0);
        const auto minutes = std::clamp<std::int64_t>((*n104)[0] * 60 - day_minutes, 0, 24 * 60);
        extras_[k] = Fixed::ratio(minutes, 60) * p.cost_per_hour;
    }
    const std::array<Fixed, kSites>& walk = walk_;
    // The night of each place to sleep this day, dry and wet (§24.3).
    // By hearth (P510: full, poor, none; the open air has no hearth to lose).
    std::array<std::array<std::array<Fixed, kSites>, 2>, 3> night_quality{};
    std::array<std::array<std::array<std::int32_t, kSites>, 2>, 3> night_cold{};
    for (std::size_t fire = 0; fire < 3; ++fire) {
        const Fixed lost = fire == zone_code::kFirePoor ? p.poor_fire_c : fire == zone_code::kFireNone ? p.no_fire_c : Fixed::zero();
        for (std::size_t wet = 0; wet < 2; ++wet) {
            for (std::size_t k = 0; k < kSites; ++k) {
                const SleepSite& site = data_.sites[k];
                Fixed felt = night + site.shelter_c + p.clothes_c + (site.bed ? p.bed_c : Fixed::zero());
                if (k != kOpenAir) felt = felt - lost;
                if (wet != 0) felt = felt - p.wet_night_c;
                const Fixed cold = std::max(Fixed::zero(), p.comfort_c - felt);
                const Fixed factor = std::max(Fixed::zero(), Fixed::one() - p.cold_quality_k * cold);
                night_quality[fire][wet][k] = std::max(p.cold_quality_min, site.quality * factor);
                night_cold[fire][wet][k] = static_cast<std::int32_t>(cold.round_int());
            }
        }
    }
    const DayWeather& weather = weather_today(world);
    const std::uint8_t season = data_.health_season[static_cast<std::size_t>(month)];

    // Who is contagious in each house and who could care (yesterday's state, §27.3).
    // Found by the id of the house (ADR 0041: a big castro has a thousand houses).
    houses_.clear();
    locals_.clear();
    const std::int32_t minding_age = agenda_ != nullptr ? agenda_->data().params.minding_age : 8;
    std::vector<std::uint32_t> house_at(all.size() + 1, 0);  // house id -> index in houses_ + 1
    const auto house_of = [&](PersonId id) -> HouseHealth& {
        const PersonId household = agenda_ != nullptr ? agenda_->household_of(id) : kNobody;
        const PersonId h = household != kNobody ? household : id;
        if (h < house_at.size()) {
            if (house_at[h] != 0) return houses_[house_at[h] - 1];
            house_at[h] = static_cast<std::uint32_t>(houses_.size() + 1);
        } else {
            for (std::size_t i = houses_.size(); i > 0; --i) {
                if (houses_[i - 1].id == h) return houses_[i - 1];
            }
        }
        houses_.push_back(HouseHealth{});
        houses_.back().id = h;
        if (zones_ != nullptr) houses_.back().hearth = zones_->hearth(all[id - 1].home, h);
        return houses_.back();
    };
    for (const PersonId id : people.living()) {
        if (!enabled_for(all[id - 1].home)) continue;
        locals_.push_back(id);
        const PersonNeeds* n = person(id);
        if (n == nullptr) continue;
        HouseHealth& house = house_of(id);
        if (n->contagious_days > 0) {
            if (house.contagious == 0) house.first = id;
            ++house.contagious;
        }
        if (!bedridden(id) && People::age_years(all[id - 1], today) >= minding_age) ++house.able_carers;
    }

    for (const PersonId id : dying_) people_[id - 1].flags = static_cast<std::uint8_t>(people_[id - 1].flags & ~kDying);
    dying_.clear();
    for (const PersonId id : locals_) {
        const SettlementId sid = all[id - 1].home;
        const auto it = std::lower_bound(settlements_.begin(), settlements_.end(), sid);
        if (person(id) == nullptr) seed(id);  // newcomers and births
        PersonNeeds& n = people_[id - 1];
        const std::size_t site_code = site_of(id, sid);
        const bool planned = agenda_ != nullptr && agenda_->enabled() && agenda_->planned_day() == today;
        // The led person's orders (602, 604), if any today.
        const DayOrders* orders = orders_day_ == today && !day_orders_.empty() ? orders_of(world, id) : nullptr;
        const std::size_t night_code = orders != nullptr ? night_site(world, id) : site_code;
        Exposure e;
        if (planned) {
            e = exposure_with(world, id, n, weather, month, site_code, orders, night_code);
        } else {
            e.worked.fill(Fixed::one());
            e.climate.fill(Fixed::one());
        }
        const std::int64_t age = People::age_years(all[id - 1], today);
        // P409: whoever ended yesterday exhausted reaps their normal day, without the extra hours.
        const bool rested_enough = n.evening_level >= p.level_exhausted;
        const Extras extras{rested_enough ? extras_[static_cast<std::size_t>(it - settlements_.begin())] : Fixed::zero(),
                            walk[site_code]};
        const Fixed end = run_day(world, id, n.rest, agenda_code::kSlots, costs, &extras, weather.heat);
        if (dawn_.size() < id) dawn_.resize(all.size());
        dawn_[id - 1] = Dawn{today, n.rest};
        // The health reads the morning of today (n.rest) before the night.
        HouseHealth house = house_of(id);
        if (!bedridden(id) && age >= minding_age) --house.able_carers;  // someone else must care
        if (house.first == id) house.first = kNobody;
        // The night (awake with the order 602 p0 = 2: no rest at all).
        const std::size_t wet_night = e.wet_night ? 1 : 0;
        bool awake = orders != nullptr && orders->night == 2;
        // Stage 4a: out at night with a party (the night before its day,
        // counted the day it is out) is a night awake; the watch is half.
        bool half = false;
        if (conflicts_ != nullptr && conflicts_->defence_on()) {
            // P1188: the night out is paid at today's dawn (on_dawn), not tonight.
            const SlotPlan* evening = planned ? agenda_->plan(id, agenda_code::kEvening) : nullptr;
            half = !awake && evening != nullptr && evening->activity == watch_activity_;
        }
        // The house's hearth, unless sleeping out (602 p0 = 1: the open air or away).
        const std::size_t fire = night_code == site_code ? house.hearth : zone_code::kFireFull;
        const Fixed quality = awake ? Fixed::zero() : night_quality[fire][wet_night][night_code];
        n.evening_level = end;
        n.sleep_quality = quality;
        n.site = static_cast<std::uint8_t>(night_code);
        n.cold = night_cold[fire][wet_night][night_code];
        n.cold_nights = n.cold >= p.cold_night ? n.cold_nights + 1 : std::max(0, n.cold_nights - 1);
        n.flags = static_cast<std::uint8_t>(n.flags & ~kSleptAway);
        if (night_code != site_code) n.flags = static_cast<std::uint8_t>(n.flags | kSleptAway);
        if (orders != nullptr && planned) {
            for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                // Drying in a task that does not wait leaves it half done (§31, P389).
                const SlotPlan* plan = agenda_->plan(id, s);
                if (plan == nullptr || !agenda_code::has_slot(orders->dry_mask, s) || weather.rain[s] == weather_code::kDry ||
                    data_.rain_behaviour(plan->activity, weather.rain[s]) != kKeepOn || e.dried[s] == 0) {
                    continue;
                }
                world.record_event(event_kind::kSlotNeglected, id, static_cast<std::uint32_t>(s),
                                   plan->activity | (std::int64_t{agenda_code::kRest} << 8));
            }
        }
        // Out with fever, against the advice (§31): one more day of fever.
        if (n.health == kFever && planned && out_of_bed(id)) ++n.fever_days;
        if (end < p.level_exhausted) {
            if (n.exhausted_days == 0) world.record_event(event_kind::kExhaustion, id, 0, end.floor_int());
            ++n.exhausted_days;
        } else {
            n.exhausted_days = 0;
        }
        n.ate_pct = food_ != nullptr ? food_->ate_pct(id) : 100;
        // Wet (§24.4).
        n.wet_min = e.carried_min;
        n.wet_excess_min = e.excess_min;
        n.wet_days = e.excess_min > 0 ? n.wet_days + 1 : 0;
        // Health (§27-§28): who cared today, then the illness.
        n.cared = agenda_ != nullptr && agenda_->carer_of(id) != kNobody ? 1 : 0;
        if (!test_.no_health && run_health(world, id, n, e, house, age, season)) {
            n.flags = static_cast<std::uint8_t>(n.flags | kDying);
            dying_.push_back(id);
        }
        // Hunger of days tires, slowly (P502): the night recovers less from
        // hambre_baja_dias and less again from hambre_media_dias.
        Fixed recovery = p.night_recovery;
        if (food_ != nullptr) {
            const std::int32_t hunger = test_.hunger_days >= 0 ? test_.hunger_days : food_->hunger_of(id);
            if (hunger >= food_->data().params.hunger_mid_days) {
                recovery = recovery * p.hunger_mid_recovery;
            } else if (hunger >= food_->data().params.hunger_low_days) {
                recovery = recovery * p.hunger_low_recovery;
            }
        }
        // A night awake recovers nothing and costs coste_velar (P418).
        n.rest = awake ? std::clamp(end - p.watch_cost, Fixed::zero(), hundred)
                       : std::clamp(end + recovery * quality * (hundred - end), Fixed::zero(), hundred);
        if (half) {
            const Fixed watched = std::clamp(end - p.watch_cost, Fixed::zero(), hundred);
            n.rest = Fixed::from_raw((n.rest.raw() + watched.raw()) / 2);
        }
        n.weather_mood = mood(n, e, weather, month);
    }
}

std::uint64_t NeedsSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, settlements_.size());
    for (const SettlementId s : settlements_) h = hash_mix(h, s);
    h = hash_mix(h, people_.size());
    const auto i64 = [](std::int64_t v) { return static_cast<std::uint64_t>(v); };
    for (const PersonNeeds& n : people_) {
        h = hash_mix(h, n.flags);
        if ((n.flags & kTracked) == 0) continue;
        h = hash_mix(h, i64(n.rest.raw()));
        h = hash_mix(h, i64(n.evening_level.raw()));
        h = hash_mix(h, i64(n.sleep_quality.raw()));
        h = hash_mix(h, i64(n.cold));
        h = hash_mix(h, i64(n.cold_nights));
        h = hash_mix(h, i64(n.exhausted_days));
        h = hash_mix(h, n.ate_pct);
        h = hash_mix(h, n.site);
        h = hash_mix(h, i64(n.wet_min));
        h = hash_mix(h, i64(n.wet_excess_min));
        h = hash_mix(h, i64(n.wet_days));
        h = hash_mix(h, n.health);
        h = hash_mix(h, i64(n.health_days));
        h = hash_mix(h, i64(n.fever_days));
        h = hash_mix(h, i64(n.contagious_days));
        h = hash_mix(h, i64(n.immune_days));
        h = hash_mix(h, i64(n.chest_length));
        h = hash_mix(h, n.cause);
        h = hash_mix(h, n.source);
        h = hash_mix(h, n.cared);
        h = hash_mix(h, i64(n.weather_mood));
    }
    if (!wounds_.empty()) {
        h = hash_mix(h, wounds_.size());
        for (const WoundState& w : wounds_) {
            h = hash_mix(h, w.person);
            h = hash_mix(h, w.type);
            h = hash_mix(h, i64(w.days));
            h = hash_mix(h, i64(w.bed_days));
            h = hash_mix(h, w.infected ? 1U : 0U);
            h = hash_mix(h, w.conflict);
        }
    }
    // Stage 4b: the lasting sequels, only when there are.
    if (!sequels_.empty()) {
        h = hash_mix(h, sequels_.size());
        for (const SequelState& q : sequels_) {
            h = hash_mix(h, q.person);
            h = hash_mix(h, q.mask);
        }
    }
    return h;
}

void NeedsSystem::save(Writer& out) const {
    out.boolean(!settlements_.empty());
    if (settlements_.empty()) return;
    out.u8(kBlockVersion);
    out.u64(data_.fingerprint);
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    for (const SettlementId s : settlements_) out.u32(s);
    out.u32(static_cast<std::uint32_t>(people_.size()));
    for (const PersonNeeds& n : people_) {
        out.u8(n.flags);
        if ((n.flags & kTracked) == 0) continue;
        out.i64(n.rest.raw());
        out.i64(n.evening_level.raw());
        out.i64(n.sleep_quality.raw());
        out.i32(n.cold);
        out.i32(n.cold_nights);
        out.i32(n.exhausted_days);
        out.u8(n.ate_pct);
        out.u8(n.site);
        out.i32(n.wet_min);
        out.u8(n.health);
        out.i32(n.health_days);
        // Version 2.
        out.i32(n.wet_excess_min);
        out.i32(n.wet_days);
        out.i32(n.fever_days);
        out.i32(n.contagious_days);
        out.i32(n.immune_days);
        out.i32(n.chest_length);
        out.u8(n.cause);
        out.u32(n.source);
        out.u8(n.cared);
        out.i32(n.weather_mood);
    }
    // Stage 4a: the wounds, only when there are (a block of before ends
    // here); stage 4b: then the sequels, only when there are (with them, the
    // count of the wounds may be 0).
    if (wounds_.empty() && sequels_.empty()) return;
    out.u32(static_cast<std::uint32_t>(wounds_.size()));
    for (const WoundState& w : wounds_) {
        out.u32(w.person);
        out.u8(w.type);
        out.i32(w.days);
        out.i32(w.bed_days);
        out.boolean(w.infected);
        out.u32(w.conflict);
    }
    if (sequels_.empty()) return;
    out.u32(static_cast<std::uint32_t>(sequels_.size()));
    for (const SequelState& q : sequels_) {
        out.u32(q.person);
        out.u8(q.mask);
    }
}

bool NeedsSystem::load(Reader& in) {
    // The orders of a led person belong to one day of this world (602, 604).
    day_orders_.clear();
    orders_day_ = -1;
    // The weather cache is keyed by the year, not by the seed: a world loaded
    // over one of another seed would keep the old weather (ADR 0053).
    weather_ = DailyWeather{};
    night_out_day_.clear();  // derived (P1188)
    const std::uint8_t on = in.u8();
    if (!in.ok() || on > 1) return false;
    if (on == 0) {
        settlements_.clear();
        people_.clear();
        dying_.clear();
        wounds_.clear();
        sequels_.clear();
        return true;
    }
    const std::uint8_t version = in.u8();
    if (!in.ok() || version < kOldestBlockVersion || version > kBlockVersion) return false;
    if (in.u64() != data_.fingerprint || !in.ok()) return false;
    const std::uint32_t count = in.u32();
    if (!in.ok() || count == 0 || count > in.remaining() / 4) return false;
    std::vector<SettlementId> settlements;
    for (std::uint32_t i = 0; i < count; ++i) {
        const SettlementId s = in.u32();
        if (s == kNoSettlement || (!settlements.empty() && s <= settlements.back())) return false;
        settlements.push_back(s);
    }
    const std::uint32_t size = in.u32();
    if (!in.ok() || size > in.remaining()) return false;
    std::vector<PersonNeeds> people(size);
    const Fixed hundred = Fixed::from_int(100);
    const auto level_ok = [&](Fixed v) { return v >= Fixed::zero() && v <= hundred; };
    const auto days_ok = [](std::int32_t v) { return v >= 0 && v <= 1000000; };
    const NeedsParams& p = data_.params;
    for (PersonNeeds& n : people) {
        n.flags = in.u8();
        if (!in.ok() || (n.flags & ~(kTracked | kSleptAway | kDying)) != 0) return false;
        if ((n.flags & kTracked) == 0) {
            if (n.flags != 0) return false;
            continue;
        }
        n.rest = Fixed::from_raw(in.i64());
        n.evening_level = Fixed::from_raw(in.i64());
        n.sleep_quality = Fixed::from_raw(in.i64());
        n.cold = in.i32();
        n.cold_nights = in.i32();
        n.exhausted_days = in.i32();
        n.ate_pct = in.u8();
        n.site = in.u8();
        n.wet_min = in.i32();
        n.health = in.u8();
        n.health_days = in.i32();
        if (version >= 2) {
            n.wet_excess_min = in.i32();
            n.wet_days = in.i32();
            n.fever_days = in.i32();
            n.contagious_days = in.i32();
            n.immune_days = in.i32();
            n.chest_length = in.i32();
            n.cause = in.u8();
            n.source = in.u32();
            n.cared = in.u8();
            n.weather_mood = in.i32();
        } else if (n.wet_min != 0 || n.health != kHealthy || n.health_days != 0) {
            return false;  // reserved in version 1: always 0
        }
        if (!in.ok() || n.wet_min < 0 || n.wet_min > std::min(p.wet_tolerance_min, 24 * 60) || n.wet_excess_min < 0 ||
            n.wet_excess_min > 24 * 60 || !days_ok(n.wet_days) || n.health >= kHealthStates || !days_ok(n.health_days) ||
            !days_ok(n.fever_days) || !days_ok(n.contagious_days) || !days_ok(n.immune_days) ||
            !days_ok(n.chest_length) || n.cause > kCauseContagion || n.source > size || n.cared > 1 ||
            n.weather_mood < -10 || n.weather_mood > 5 || (n.health == kChest && n.chest_length < 1)) {
            return false;
        }
        if (!level_ok(n.rest) || !level_ok(n.evening_level) || n.sleep_quality < Fixed::zero() ||
            n.sleep_quality > Fixed::one() || n.cold < 0 || n.cold > 100 || !days_ok(n.cold_nights) ||
            !days_ok(n.exhausted_days) || n.ate_pct > 100 || n.site >= kSites) {
            return false;
        }
    }
    if (!in.ok()) return false;
    std::vector<WoundState> wounds;
    std::vector<SequelState> sequels;
    if (!in.at_end()) {
        const std::uint32_t n_wounds = in.u32();
        // 0 wounds only before the sequels (stage 4b).
        if (!in.ok() || (n_wounds == 0 && in.at_end()) || n_wounds > size || n_wounds > in.remaining() / 18) return false;
        wounds.resize(n_wounds);
        for (WoundState& w : wounds) {
            w.person = in.u32();
            w.type = in.u8();
            w.days = in.i32();
            w.bed_days = in.i32();
            w.infected = in.boolean();
            w.conflict = in.u32();
            if (!in.ok() || w.person == kNobody || w.person > size || (!wounds.empty() && &w != &wounds.front() &&
                (&w - 1)->person >= w.person) || w.type >= war_code::kWounds || w.days <= 0 || w.days > 3650 || w.bed_days < 0 ||
                w.bed_days > w.days) {
                return false;
            }
        }
        if (!in.at_end()) {
            const std::uint32_t n_sequels = in.u32();
            if (!in.ok() || n_sequels == 0 || n_sequels > size || n_sequels > in.remaining() / 5) return false;
            sequels.resize(n_sequels);
            for (SequelState& q : sequels) {
                q.person = in.u32();
                q.mask = in.u8();
                if (!in.ok() || q.person == kNobody || q.person > size || q.mask == 0 ||
                    q.mask >= (1U << war_code::kSequels) ||
                    (&q != &sequels.front() && (&q - 1)->person >= q.person)) {
                    return false;
                }
            }
            if (!in.at_end()) return false;
        }
    }
    settlements_ = std::move(settlements);
    people_ = std::move(people);
    wounds_ = std::move(wounds);
    sequels_ = std::move(sequels);
    dying_.clear();
    for (std::size_t i = 0; i < people_.size(); ++i) {
        if ((people_[i].flags & kDying) != 0) dying_.push_back(static_cast<PersonId>(i + 1));
    }
    return true;
}

std::uint8_t NeedsSystem::hearth_of(const World& world, PersonId id) const noexcept {
    if (zones_ == nullptr || agenda_ == nullptr || id == kNobody || id > world.people().size()) return zone_code::kFireFull;
    const PersonId house = agenda_->household_of(id);
    return zones_->hearth(world.people().all()[id - 1].home, house != kNobody ? house : id);
}

}  // namespace galsim
