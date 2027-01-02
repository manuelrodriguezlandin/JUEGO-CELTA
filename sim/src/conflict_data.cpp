// Data of the conflicts, the neighbours and the war (ADR 0063, stage 1). See conflict_data.hpp.

#include "galsim/conflict_data.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <span>
#include <utility>

#include "galsim/world.hpp"

namespace galsim {

namespace {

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

std::uint64_t mix_fixed(std::uint64_t h, Fixed v) { return hash_mix(h, static_cast<std::uint64_t>(v.raw())); }
std::uint64_t mix_int(std::uint64_t h, std::int64_t v) { return hash_mix(h, static_cast<std::uint64_t>(v)); }

// Shares read from decimal text carry a rounding of 2^-33 each: a sum is "one"
// within this many raw units.
constexpr std::int64_t kShareTolerance = 1 << 12;

bool is_one(Fixed sum) noexcept { return std::llabs(sum.raw() - Fixed::one().raw()) <= kShareTolerance; }

std::optional<std::int32_t> int_in(const json::Value* v, std::int64_t lo, std::int64_t hi) {
    const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
    if (!n || *n < lo || *n > hi) return std::nullopt;
    return static_cast<std::int32_t>(*n);
}

std::optional<Fixed> fixed_in(const json::Value* v, std::int32_t lo, std::int32_t hi) {
    const std::optional<Fixed> f = v != nullptr ? v->as_fixed() : std::nullopt;
    if (!f || *f < Fixed::from_int(lo) || *f > Fixed::from_int(hi)) return std::nullopt;
    return f;
}

std::optional<bool> bool_of(const json::Value* v) { return v != nullptr ? v->as_bool() : std::nullopt; }

// A named parameter: an integer or a Fixed member, with its unit and range.
template <class P>
struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t P::*integer;
    Fixed P::*fixed;
    std::int32_t lo;
    std::int32_t hi;
};

// Reads one "parametro" record into `params`; returns an error or "".
template <class P, std::size_t N>
std::string read_param(const json::Value& r, const std::string& where, const ParamSlot<P> (&table)[N], P& params,
                       std::array<bool, N>& seen, std::uint64_t& h) {
    const std::string id = text_of(r.find("id"));
    std::size_t slot = N;
    for (std::size_t p = 0; p < N; ++p) {
        if (table[p].id == id) slot = p;
    }
    if (slot == N) return where + ": unknown parameter";
    if (seen[slot]) return where + ": repeated parameter";
    seen[slot] = true;
    const ParamSlot<P>& s = table[slot];
    if (text_of(r.find("unidad")) != s.unit) return where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"";
    h = mix_text(h, id);
    if (s.integer != nullptr) {
        const std::optional<std::int32_t> n = int_in(r.find("valor"), s.lo, s.hi);
        if (!n) return where + ": \"valor\" must be an integer in its range";
        params.*(s.integer) = *n;
        h = mix_int(h, *n);
    } else {
        const std::optional<Fixed> f = fixed_in(r.find("valor"), s.lo, s.hi);
        if (!f) return where + ": \"valor\" must be a number in its range";
        params.*(s.fixed) = *f;
        h = mix_fixed(h, *f);
    }
    return {};
}

template <std::size_t N>
std::string missing_param(const std::array<bool, N>& seen, std::span<const std::string_view> ids,
                          std::string_view file) {
    for (std::size_t p = 0; p < N; ++p) {
        if (!seen[p]) return std::string(file) + ": missing parameter " + std::string(ids[p]);
    }
    return {};
}

// Checks "codigo" == the running count of records of this kind and the id at
// that code; returns the code or nullopt.
template <std::size_t N>
std::optional<std::uint8_t> code_of(const json::Value& r, const std::array<std::string_view, N>& ids,
                                    std::size_t count) {
    const std::optional<std::int32_t> code = int_in(r.find("codigo"), 0, 255);
    if (!code || static_cast<std::size_t>(*code) != count || count >= N) return std::nullopt;
    if (text_of(r.find("id")) != ids[count]) return std::nullopt;
    return static_cast<std::uint8_t>(*code);
}

std::optional<std::uint8_t> scale_of(std::string_view text) {
    if (text == "A") return conflict_scale::kA;
    if (text == "B") return conflict_scale::kB;
    if (text == "C") return conflict_scale::kC;
    return std::nullopt;
}

// {"A": share, "B": share, "C": share}, every key optional.
std::optional<ScaleShares> shares_of(const json::Value* v) {
    if (v == nullptr || !v->is_object()) return std::nullopt;
    ScaleShares s;
    for (const json::Value::Member& m : v->members()) {
        const std::optional<std::uint8_t> scale = scale_of(m.first);
        if (!scale || s.present[*scale]) return std::nullopt;
        const std::optional<Fixed> f = fixed_in(&m.second, 0, 1);
        if (!f) return std::nullopt;
        s.present[*scale] = true;
        s.share[*scale] = *f;
    }
    return s;
}

std::uint64_t mix_shares(std::uint64_t h, const ScaleShares& s) {
    for (std::size_t i = 0; i < conflict_scale::kCount; ++i) {
        h = mix_int(h, s.present[i] ? 1 : 0);
        h = mix_fixed(h, s.share[i]);
    }
    return h;
}

// The shares of every scale add up to one over the records that have it.
template <class T, std::size_t N>
bool shares_add_up(const std::array<T, N>& records) {
    for (std::size_t scale = 0; scale < conflict_scale::kCount; ++scale) {
        Fixed sum;
        bool any = false;
        for (const T& r : records) {
            if (r.shares.present[scale]) {
                sum += r.shares.share[scale];
                any = true;
            }
        }
        if (any && !is_one(sum)) return false;
    }
    return true;
}

std::optional<std::uint8_t> delivery_of(std::string_view text, std::string_view one, std::uint8_t one_code,
                                        std::string_view two, std::uint8_t two_code) {
    if (text == one) return one_code;
    if (text == two) return two_code;
    return std::nullopt;
}

constexpr ParamSlot<NeighbourParams> kNeighbourParameters[] = {
    {"hambre_umbral", "hambre", &NeighbourParams::hunger_threshold, nullptr, 0, 100},
    {"hambre_variacion", "hambre", &NeighbourParams::hunger_spread, nullptr, 0, 100},
    {"robo_anio_emparentado", "robos_anio", nullptr, &NeighbourParams::theft_year_kin, 0, 20},
    {"robo_anio_comarca", "robos_anio", nullptr, &NeighbourParams::theft_year_district, 0, 20},
    {"robo_anio_comarca_tope", "robos_anio", nullptr, &NeighbourParams::theft_year_district_cap, 0, 20},
    {"robo_anio_fuera", "robos_anio", nullptr, &NeighbourParams::theft_year_outside, 0, 20},
    {"robo_hambre", "multiplicador", nullptr, &NeighbourParams::theft_hunger, 0, 5},
    {"robo_cuentas", "multiplicador", nullptr, &NeighbourParams::theft_grievance, 0, 5},
    {"robo_estacion", "multiplicador", nullptr, &NeighbourParams::theft_season, 0, 5},
    {"robo_parentesco", "multiplicador", nullptr, &NeighbourParams::theft_kinship, 0, 5},
    {"parentesco_alto", "parentesco", &NeighbourParams::kinship_high, nullptr, 0, 100},
    {"robo_fama_alta", "multiplicador", nullptr, &NeighbourParams::theft_fame_high, 0, 5},
    {"fama_alta", "fama", &NeighbourParams::fame_high, nullptr, 0, 100},
    {"robo_fama_baja", "multiplicador", nullptr, &NeighbourParams::theft_fame_low, 0, 5},
    {"fama_baja", "fama", &NeighbourParams::fame_low, nullptr, 0, 100},
    {"robo_regalo", "multiplicador", nullptr, &NeighbourParams::theft_gift, 0, 5},
    {"robo_convite", "multiplicador", nullptr, &NeighbourParams::theft_feast, 0, 5},
    {"robo_regalo_pequeno", "multiplicador", nullptr, &NeighbourParams::theft_gift_small, 0, 5},
    {"robo_regalo_grande", "multiplicador", nullptr, &NeighbourParams::theft_gift_big, 0, 5},
    {"robo_dias_entre", "dias", &NeighbourParams::theft_gap_days, nullptr, 0, 3650},
    {"fama_inicial", "fama", &NeighbourParams::fame_initial, nullptr, 0, 100},
    {"fama_subir", "fama", &NeighbourParams::fame_up, nullptr, 0, 100},
    {"fama_bajar", "fama", &NeighbourParams::fame_down, nullptr, 0, 100},
    {"fama_vuelta_mes", "fama", &NeighbourParams::fame_return_month, nullptr, 0, 100},
    {"parentesco_boda", "parentesco", &NeighbourParams::kinship_marriage, nullptr, 0, 100},
    {"parentesco_olvido_anios", "anios", &NeighbourParams::kinship_fade_years, nullptr, 0, 100},
    {"boda_anio", "bodas_anio", nullptr, &NeighbourParams::marriages_year, 0, 20},
    {"boda_recelo_max", "recelo", &NeighbourParams::marriage_distrust_max, nullptr, 0, 100},
    // CF18 (conflictos.md §18, ADR 0094). Never an age under 18 (content rule): the ranges start there.
    {"boda_fuera_anio", "bodas_anio", nullptr, &NeighbourParams::wedding_year, 0, 1},
    {"boda_fuera_espera_anios", "anios", &NeighbourParams::wedding_wait_years, nullptr, 0, 10},
    {"boda_fuera_edad_max_mujer", "anios", &NeighbourParams::wedding_age_max_woman, nullptr, 18, 60},
    {"boda_fuera_edad_max_hombre", "anios", &NeighbourParams::wedding_age_max_man, nullptr, 18, 70},
    {"boda_entre_vecinos_anio", "bodas_anio", nullptr, &NeighbourParams::wedding_between_year, 0, 1},
    {"lazo_edad_max", "anios", &NeighbourParams::tie_age_max, nullptr, 18, 100},
    {"banquete_boda", "multiplicador", nullptr, &NeighbourParams::wedding_feast, 1, 5},
    {"banquete_boda_dias", "dias", &NeighbourParams::wedding_feast_days, nullptr, 0, 3650},
    {"conflictos_abiertos_max", "conflictos", &NeighbourParams::open_conflicts_max, nullptr, 1, 10},
    {"tamano_hambre_anio", "parte", nullptr, &NeighbourParams::size_change_year, 0, 1},
    {"hambre_anio_normal", "hambre", &NeighbourParams::hunger_normal, nullptr, 0, 100},
    {"hambre_anio_escaso", "hambre", &NeighbourParams::hunger_scarce, nullptr, 0, 100},
    {"hambre_anio_malo", "hambre", &NeighbourParams::hunger_bad, nullptr, 0, 100},
    {"hambre_primavera", "hambre", &NeighbourParams::hunger_spring, nullptr, 0, 100},
    {"hambre_siega", "hambre", &NeighbourParams::hunger_harvest, nullptr, 0, 100},
    {"robo_entre_vecinos", "robos_anio", nullptr, &NeighbourParams::theft_between, 0, 20},
};

constexpr ParamSlot<ConflictParams> kConflictParameters[] = {
    {"objetivo_anio_a", "conflictos_anio", nullptr, &ConflictParams::target_year_a, 0, 20},
    {"objetivo_anio_b", "conflictos_anio", nullptr, &ConflictParams::target_year_b, 0, 20},
    {"objetivo_anio_c", "conflictos_anio", nullptr, &ConflictParams::target_year_c, 0, 20},
    {"m1_dias_min", "dias", &ConflictParams::m1_days_min, nullptr, 0, 3650},
    {"m1_dias_max", "dias", &ConflictParams::m1_days_max, nullptr, 0, 3650},
    {"m2_dias_min", "dias", &ConflictParams::m2_days_min, nullptr, 0, 3650},
    {"m2_dias_max", "dias", &ConflictParams::m2_days_max, nullptr, 0, 3650},
    {"m3_dias_min", "dias", &ConflictParams::m3_days_min, nullptr, 0, 3650},
    {"m3_dias_max", "dias", &ConflictParams::m3_days_max, nullptr, 0, 3650},
    {"olvido_leve_anios_min", "anios", &ConflictParams::forget_light_years_min, nullptr, 0, 100},
    {"olvido_leve_anios_max", "anios", &ConflictParams::forget_light_years_max, nullptr, 0, 100},
    {"olvido_grave_anios_min", "anios", &ConflictParams::forget_grave_years_min, nullptr, 0, 100},
    {"olvido_grave_anios_max", "anios", &ConflictParams::forget_grave_years_max, nullptr, 0, 100},
    {"reincidencia_anios", "anios", &ConflictParams::repeat_years, nullptr, 0, 100},
    {"mediar_te_oyen", "multiplicador", nullptr, &ConflictParams::mediate_heard, 0, 5},
    {"mediar_te_escuchan", "multiplicador", nullptr, &ConflictParams::mediate_listened, 0, 5},
    {"mediar_te_siguen", "multiplicador", nullptr, &ConflictParams::mediate_followed, 0, 5},
    {"mediar_mandas", "multiplicador", nullptr, &ConflictParams::mediate_command, 0, 5},
    {"mediar_pelea", "multiplicador", nullptr, &ConflictParams::mediate_fight, 0, 5},
    {"mediar_prestigio_bien", "prestigio", &ConflictParams::mediate_prestige_won, nullptr, 0, 100},
    {"mediar_prestigio_mal", "prestigio", &ConflictParams::mediate_prestige_lost, nullptr, 0, 100},
    {"razon_confianza_min", "confianza", &ConflictParams::side_trust_min, nullptr, 0, 100},
    {"razon_confianza_max", "confianza", &ConflictParams::side_trust_max, nullptr, 0, 100},
    {"razon_confianza_testigos", "confianza", &ConflictParams::side_trust_witnesses, nullptr, 0, 100},
    {"razon_error_prestigio", "prestigio", &ConflictParams::side_wrong_prestige, nullptr, 0, 100},
    {"razon_queja_compensacion", "multiplicador", nullptr, &ConflictParams::side_complainant_compensation, 0, 5},
    {"razon_senalada_arreglo", "multiplicador", nullptr, &ConflictParams::side_accused_peace, 0, 5},
    {"razon_senalada_compensacion", "multiplicador", nullptr, &ConflictParams::side_accused_compensation, 0, 5},
    {"zanjar_precio_leve", "prestigio", &ConflictParams::settle_price_light, nullptr, 0, 100},
    {"zanjar_precio_medio", "prestigio", &ConflictParams::settle_price_medium, nullptr, 0, 100},
    {"zanjar_precio_grave", "prestigio", &ConflictParams::settle_price_grave, nullptr, 0, 100},
    {"zanjar_precio_vida", "prestigio", &ConflictParams::settle_price_life, nullptr, 0, 100},
    {"zanjar_confianza_acata", "confianza", &ConflictParams::settle_trust_accept, nullptr, 0, 100},
    {"zanjar_confianza_dificil", "confianza", &ConflictParams::settle_trust_hard, nullptr, 0, 100},
    {"zanjar_negativa_media", "parte", nullptr, &ConflictParams::settle_refuse_medium, 0, 1},
    {"zanjar_negativa_dificil", "parte", nullptr, &ConflictParams::settle_refuse_hard, 0, 1},
    {"zanjar_confianza_negativa", "confianza", &ConflictParams::settle_trust_refused, nullptr, 0, 100},
    {"zanjar_paga_si_niega", "parte", nullptr, &ConflictParams::settle_paid_if_refused, 0, 1},
    {"convidar_prestigio_min", "prestigio", &ConflictParams::feast_prestige_min, nullptr, 0, 100},
    {"convidar_prestigio_max", "prestigio", &ConflictParams::feast_prestige_max, nullptr, 0, 100},
    {"muerto_orden_prestigio", "prestigio", &ConflictParams::death_order_prestige, nullptr, 0, 100},
    {"asamblea_parte_postura", "postura", nullptr, &ConflictParams::vote_party_stance, 0, 1},
    {"asamblea_pariente_postura", "postura", nullptr, &ConflictParams::vote_kin_stance, 0, 1},
    {"asamblea_parte_confianza", "factor", nullptr, &ConflictParams::vote_party_trust, 0, 1},
    {"asamblea_parte_arrastre", "factor", nullptr, &ConflictParams::vote_party_pull, 0, 1},
    {"venganza_mes", "parte", nullptr, &ConflictParams::revenge_month, 0, 1},
    {"venganza_fuerte", "multiplicador", nullptr, &ConflictParams::revenge_strong, 0, 5},
    {"venganza_mediacion", "multiplicador", nullptr, &ConflictParams::revenge_mediation, 0, 5},
    {"irse_plazo_dias", "dias", &ConflictParams::leave_deadline_days, nullptr, 0, 3650},
    {"vecino_media_prob", "parte", nullptr, &ConflictParams::neighbour_mediates, 0, 1},
    {"vecino_media_mult", "multiplicador", nullptr, &ConflictParams::neighbour_mediation, 0, 5},
    {"vecino_media_recelo_max", "recelo", &ConflictParams::neighbour_mediation_distrust_max, nullptr, 0, 100},
    {"hambre_frecuencia", "multiplicador", nullptr, &ConflictParams::hunger_frequency, 0, 5},
    {"herido_edad_min", "anios", &ConflictParams::wounded_age_min, nullptr, 0, 100},
    {"herido_edad_max", "anios", &ConflictParams::wounded_age_max, nullptr, 0, 100},
    {"muertes_violentas_permil", "por_mil_anio", nullptr, &ConflictParams::violent_deaths_permille, 0, 10},
    {"devolucion_pelea", "parte", nullptr, &ConflictParams::fight_returned, 0, 1},
    {"compensacion_robo_menores", "cabezas", &ConflictParams::offence_small_heads, nullptr, 0, 10},
    {"regalo_mediador_dias", "dias", &ConflictParams::mediator_gift_days, nullptr, 0, 30},
    {"hambre_robado", "hambre", &ConflictParams::robbed_hunger, nullptr, 0, 100},
    {"venganza_pago_menores", "cabezas", &ConflictParams::revenge_small_heads, nullptr, 0, 10},
    {"queja_leve_base", "parte", nullptr, &ConflictParams::light_complaint_base, 0, 1},
    {"queja_leve_audacia", "parte", nullptr, &ConflictParams::light_complaint_boldness, 0, 1},
    {"pastor_nino_edad", "anios", &ConflictParams::herder_child_age, nullptr, 0, 100},
    {"ganado_ajeno_prob", "parte", nullptr, &ConflictParams::stray_prob, 0, 1},
    {"ganado_ajeno_nino", "multiplicador", nullptr, &ConflictParams::stray_child, 0, 10},
    {"ganado_ajeno_linde", "parte", nullptr, &ConflictParams::stray_border, 0, 1},
    {"dano_ganado_dias", "dias", &ConflictParams::stray_damage_days, nullptr, 0, 365},
    {"lindes_prob", "parte", nullptr, &ConflictParams::borders_prob, 0, 1},
    {"lindes_vecino_prob", "parte", nullptr, &ConflictParams::borders_neighbour_prob, 0, 1},
    {"deslinde_anios", "anios", &ConflictParams::boundary_years, nullptr, 0, 100},
    {"trabajo_parte_min", "parte", nullptr, &ConflictParams::work_share_min, 0, 1},
    {"trabajo_prob", "parte", nullptr, &ConflictParams::work_prob, 0, 1},
    {"injurias_fiesta_prob", "parte", nullptr, &ConflictParams::insults_feast_prob, 0, 1},
    {"herencia_prob", "parte", nullptr, &ConflictParams::inheritance_prob, 0, 1},
    {"lena_exceso", "multiplicador", nullptr, &ConflictParams::wood_excess, 0, 10},
    {"lena_prob", "parte", nullptr, &ConflictParams::wood_prob, 0, 1},
    {"caza_vecino_prob", "parte", nullptr, &ConflictParams::trespass_prob, 0, 1},
    {"regalo_leve_dias", "dias", &ConflictParams::light_gift_days, nullptr, 0, 365},
    {"compensacion_2_dias", "dias", &ConflictParams::compensation_2_days, nullptr, 0, 365},
    {"apartar_dias", "dias", &ConflictParams::shunning_days, nullptr, 1, 3650},
    {"abiertos_castro_max", "conflictos", &ConflictParams::inside_open_max, nullptr, 1, 20},
    {"fama_fuerza", "multiplicador", nullptr, &ConflictParams::fame_strength, 0, 5},
    {"fuerza_ventaja", "multiplicador", nullptr, &ConflictParams::strength_advantage, 1, 10},
    {"fuerza_fuerte_a", "personas", nullptr, &ConflictParams::strong_a, 0, 100},
    {"fuerza_fuerte_bc", "personas", nullptr, &ConflictParams::strong_bc, 0, 1000},
    {"violencia_fondo_hombres", "parte", nullptr, &ConflictParams::violence_men, 0, 1},
    {"violencia_fondo_resto", "parte", nullptr, &ConflictParams::violence_rest, 0, 1},
    {"se_va_desde_dias", "dias", &ConflictParams::leave_from_days, nullptr, 0, 3650},
    {"se_va_escalera_mult", "multiplicador", nullptr, &ConflictParams::leave_ladder_mult, 0, 10},
    {"pelea_par_dias", "dias", &ConflictParams::pair_fight_days, nullptr, 0, 3650},
    {"injuria_persona_dias", "dias", &ConflictParams::offender_days, nullptr, 0, 3650},
    {"ganado_ajeno_rearme", "multiplicador", nullptr, &ConflictParams::stray_rearm, 0, 1},
    {"ganado_ajeno_rearme_dias", "dias", &ConflictParams::stray_rearm_days, nullptr, 0, 365},
    {"se_va_escalera_anios", "anios", &ConflictParams::ladder_years, nullptr, 0, 50},
    {"se_va_escalera_dias_min", "dias", &ConflictParams::ladder_min_days, nullptr, 0, 3650},
    {"se_va_aviso_prob", "parte", nullptr, &ConflictParams::warning_prob, 0, 1},
    {"se_va_aviso_marcha", "parte", nullptr, &ConflictParams::warning_leave, 0, 1},
    {"rastro_seguir", "parte", nullptr, &ConflictParams::trail_follow, 0, 1},
    {"rastro_caza_nivel", "nivel", &ConflictParams::trail_hunting_level, nullptr, 0, 10},
    {"rastro_caza", "multiplicador", nullptr, &ConflictParams::trail_hunting, 0, 5},
    {"rastro_lluvia", "parte", nullptr, &ConflictParams::trail_rain, 0, 1},
    {"rastro_roca", "multiplicador", nullptr, &ConflictParams::trail_river, 0, 1},
    {"testigo_noche_habla", "parte", nullptr, &ConflictParams::night_speech, 0, 1},
    {"testigo_dias", "dias", &ConflictParams::witness_days, nullptr, 0, 365},
    {"testigo_dia", "parte", nullptr, &ConflictParams::witness_day, 0, 1},
    {"testigo_nombre", "parte", nullptr, &ConflictParams::witness_name, 0, 1},
    {"res_vista_semana", "parte", nullptr, &ConflictParams::herd_seen_week, 0, 1},
    {"contacto_max", "multiplicador", &ConflictParams::contacts_max, nullptr, 1, 10},
    {"rumor_dias_min", "dias", &ConflictParams::rumour_days_min, nullptr, 0, 3650},
    {"rumor_dias_max", "dias", &ConflictParams::rumour_days_max, nullptr, 0, 3650},
    {"rumor_dia", "parte", nullptr, &ConflictParams::rumour_day, 0, 1},
    {"rumor_cierto", "parte", nullptr, &ConflictParams::rumour_true, 0, 1},
    {"preguntar_dias", "dias", &ConflictParams::ask_days, nullptr, 1, 365},
    {"preguntar_mult", "multiplicador", nullptr, &ConflictParams::ask_mult, 1, 10},
    {"investigacion_dias", "dias", &ConflictParams::case_days, nullptr, 30, 3650},
    {"cede_sin_prueba", "parte", nullptr, &ConflictParams::cede_unproven, 0, 1},
    {"cede_fuerza_ventaja", "multiplicador", nullptr, &ConflictParams::cede_strength, 1, 10},
    {"cede_fuerza_mult", "multiplicador", nullptr, &ConflictParams::cede_strength_mult, 1, 10},
    {"acusar_niega_recelo", "recelo", &ConflictParams::deny_distrust, nullptr, 0, 100},
    {"acusar_falso_peso", "peso", &ConflictParams::false_weight, nullptr, 1, 4},
    {"acusar_falso_recelo", "recelo", &ConflictParams::false_distrust, nullptr, 0, 100},
    {"acepta_ver_inocente", "parte", nullptr, &ConflictParams::show_innocent, 0, 1},
    {"acepta_ver_culpable", "parte", nullptr, &ConflictParams::show_guilty, 0, 1},
    {"ver_limpio_recelo", "recelo", &ConflictParams::clean_distrust, nullptr, -100, 0},
    {"negarse_sospecha", "peso", &ConflictParams::refuse_suspicion, nullptr, 0, 10},
    {"dejarlo_recelo", "recelo", &ConflictParams::let_be_distrust, nullptr, 0, 100},
    {"sin_jugador_acusar", "peso", &ConflictParams::auto_accuse, nullptr, 1, 50},
    {"sin_jugador_dejar_dias", "dias", &ConflictParams::auto_let_be_days, nullptr, 1, 3650},
    {"acusar_falso_fama", "fama", &ConflictParams::false_fame, nullptr, 0, 100},
    {"testigo_noche_falla", "parte", nullptr, &ConflictParams::night_speech_wrong, 0, 1},
    {"preguntar_res", "parte", nullptr, &ConflictParams::ask_seen, 0, 1},
    {"preguntar_limpio", "parte", nullptr, &ConflictParams::ask_clean, 0, 1},
    {"preguntar_limpio_falso", "parte", nullptr, &ConflictParams::ask_clean_false, 0, 1},
    {"acusar_sin_nada_peso", "peso", &ConflictParams::unpointed_weight, nullptr, 1, 4},
    {"cede_pronto_dias", "dias", &ConflictParams::cede_early_days, nullptr, 0, 365},
    {"cede_pronto", "parte", nullptr, &ConflictParams::cede_early, 0, 1},
    {"ver_pedir_recelo", "recelo", &ConflictParams::show_ask_distrust, nullptr, 0, 100},
    {"cede_negado_mult", "multiplicador", nullptr, &ConflictParams::cede_refused_mult, 1, 10},
    {"cede_tope", "parte", nullptr, &ConflictParams::cede_cap, 0, 1},
};

constexpr ParamSlot<WarParams> kWarParameters[] = {
    {"ladrones_min", "personas", &WarParams::thieves_min, nullptr, 0, 50},
    {"ladrones_max", "personas", &WarParams::thieves_max, nullptr, 0, 50},
    {"robo_vacas_min", "cabezas", &WarParams::stolen_cattle_min, nullptr, 0, 50},
    {"robo_vacas_max", "cabezas", &WarParams::stolen_cattle_max, nullptr, 0, 50},
    {"robo_menores_min", "cabezas", &WarParams::stolen_small_min, nullptr, 0, 50},
    {"robo_menores_max", "cabezas", &WarParams::stolen_small_max, nullptr, 0, 50},
    {"robo_peso_vaca", "peso", &WarParams::target_weight_cattle, nullptr, 0, 10},
    {"robo_peso_menor", "peso", &WarParams::target_weight_small, nullptr, 0, 10},
    {"deteccion_base", "parte", nullptr, &WarParams::detect_base, 0, 1},
    {"deteccion_pastor", "parte", nullptr, &WarParams::detect_herder, 0, 1},
    {"deteccion_perro", "multiplicador", nullptr, &WarParams::detect_dog, 0, 5},
    {"deteccion_recinto", "parte", nullptr, &WarParams::detect_enclosure, 0, 1},
    {"exito_recinto", "multiplicador", nullptr, &WarParams::success_enclosure, 0, 5},
    {"oidos_se_llevan", "parte", nullptr, &WarParams::heard_taken, 0, 1},
    {"jovenes_parte", "parte", nullptr, &WarParams::young_men_share, 0, 1},
    {"alcance_base", "parte", nullptr, &WarParams::reach_base, 0, 1},
    {"alcance_franja", "parte", nullptr, &WarParams::reach_slot, 0, 1},
    {"alcance_minutos_punto", "minutos", &WarParams::reach_minutes_point, nullptr, 1, 60},
    {"alcance_min", "parte", nullptr, &WarParams::reach_min, 0, 1},
    {"alcance_max", "parte", nullptr, &WarParams::reach_max, 0, 1},
    {"partida_max", "personas", &WarParams::party_max, nullptr, 0, 50},
    {"salir_ya_min", "personas", &WarParams::chase_now_min, nullptr, 0, 50},
    {"salir_ya_max", "personas", &WarParams::chase_now_max, nullptr, 0, 50},
    {"asustar_ventaja", "multiplicador", nullptr, &WarParams::scare_ratio, 0, 5},
    {"asustar_huyen", "parte", nullptr, &WarParams::scare_flee, 0, 1},
    {"hablar_devuelven", "parte", nullptr, &WarParams::talk_returned, 0, 1},
    {"asaltos_max", "asaltos", &WarParams::rounds_max, nullptr, 1, 10},
    {"sorpresa", "multiplicador", nullptr, &WarParams::surprise, 0, 5},
    {"caza_divisor", "niveles", &WarParams::hunting_divisor, nullptr, 1, 20},
    {"caza_vecino_min", "nivel", &WarParams::neighbour_hunting_min, nullptr, 0, 10},
    {"caza_vecino_max", "nivel", &WarParams::neighbour_hunting_max, nullptr, 0, 10},
    {"huida_animo", "parte", nullptr, &WarParams::flee_morale, 0, 1},
    {"huida_heridos", "parte", nullptr, &WarParams::flee_wounded, 0, 1},
    {"defensa_prestigio_min", "prestigio", &WarParams::defence_prestige_min, nullptr, 0, 100},
    {"defensa_prestigio_max", "prestigio", &WarParams::defence_prestige_max, nullptr, 0, 100},
    {"pedir_base_mujer", "parte", nullptr, &WarParams::ask_woman, 0, 1},
    {"pedir_base_chico", "parte", nullptr, &WarParams::ask_boy, 0, 1},
    {"pedir_base_chica", "parte", nullptr, &WarParams::ask_girl, 0, 1},
    {"pedir_tope", "parte", nullptr, &WarParams::ask_cap, 0, 1},
    {"pedir_caza_media", "nivel", &WarParams::ask_hunting_mid, nullptr, 0, 10},
    {"pedir_caza_media_mult", "multiplicador", nullptr, &WarParams::ask_hunting_mid_mult, 0, 5},
    {"pedir_caza_alta", "nivel", &WarParams::ask_hunting_high, nullptr, 0, 10},
    {"pedir_caza_alta_mult", "multiplicador", nullptr, &WarParams::ask_hunting_high_mult, 0, 5},
    {"pedir_prestigio_medio", "prestigio", &WarParams::ask_prestige_mid, nullptr, 0, 100},
    {"pedir_prestigio_medio_mult", "multiplicador", nullptr, &WarParams::ask_prestige_mid_mult, 0, 5},
    {"pedir_prestigio_alto", "prestigio", &WarParams::ask_prestige_high, nullptr, 0, 100},
    {"pedir_prestigio_alto_mult", "multiplicador", nullptr, &WarParams::ask_prestige_high_mult, 0, 5},
    {"pedir_casa_agraviada", "multiplicador", nullptr, &WarParams::ask_wronged_house, 0, 5},
    {"pedir_pariente", "multiplicador", nullptr, &WarParams::ask_kin, 0, 5},
    {"pedir_pariente_generaciones", "generaciones", &WarParams::ask_kin_generations, nullptr, 1, 10},
    {"pedir_audaz", "multiplicador", nullptr, &WarParams::ask_bold, 0, 5},
    {"pedir_prudente", "multiplicador", nullptr, &WarParams::ask_cautious, 0, 5},
    {"pedir_edad_min", "anios", &WarParams::ask_age_min, nullptr, 14, 100},  // <contenido>: never a child (Iria, E14)
    {"pedir_joven_max", "anios", &WarParams::ask_young_max, nullptr, 0, 100},
    {"pedir_mujer_max", "anios", &WarParams::ask_woman_max, nullptr, 0, 100},
    {"vigias_mayores_edad", "anios", &WarParams::watch_old_age, nullptr, 14, 120},
    {"pedir_descanso_min", "descanso", &WarParams::ask_rest_min, nullptr, 0, 100},
    {"pedir_criatura_dias", "dias", &WarParams::ask_baby_days, nullptr, 0, 3650},
    {"pedir_repetir_dias", "dias", &WarParams::ask_repeat_days, nullptr, 0, 3650},
    {"pedir_sin_jugador", "parte", nullptr, &WarParams::ask_unplayed, 0, 1},
    {"pedir_sin_jugador_caza", "nivel", &WarParams::ask_unplayed_hunting, nullptr, 0, 10},
    {"pedir_comentario_dias", "dias", &WarParams::ask_talk_days, nullptr, 0, 3650},
    {"pedir_prestigio_vuelta", "prestigio", &WarParams::ask_prestige_back, nullptr, 0, 100},
    {"alcance_lejos", "parte", nullptr, &WarParams::reach_far, 0, 1},
    {"alcance_lejos_minutos", "minutos", &WarParams::reach_far_minutes, nullptr, 1, 1440},
    {"juntar_retraso", "franjas", &WarParams::gather_delay, nullptr, 0, 3},
    {"juntar_defecto", "personas", &WarParams::gather_default, nullptr, 2, 50},
    {"peligro_lejos_minutos", "minutos", &WarParams::danger_far_minutes, nullptr, 0, 1440},
    {"pelear_minimo", "multiplicador", nullptr, &WarParams::fight_minimum, 0, 10},
    {"animo_asalto", "parte", nullptr, &WarParams::morale_round, 0, 1},
    {"animo_azar", "parte", nullptr, &WarParams::morale_noise, 0, 1},
    {"herida_asalto", "parte", nullptr, &WarParams::wound_round, 0, 1},
    {"herida_asalto_tope", "multiplicador", nullptr, &WarParams::wound_round_cap, 0, 10},
    {"atentos_auto_dias", "dias", &WarParams::alert_auto_days, nullptr, 0, 3650},
    {"infeccion_curar_nivel", "nivel", &WarParams::infection_heal_level, nullptr, 0, 10},
    {"infeccion_curar_mult", "multiplicador", nullptr, &WarParams::infection_heal_mult, 0, 1},
    {"muerte_dias_min", "dias", &WarParams::death_days_min, nullptr, 1, 365},
    {"muerte_dias_max", "dias", &WarParams::death_days_max, nullptr, 1, 365},
    {"muerte_camino", "parte", nullptr, &WarParams::death_on_way, 0, 1},
    {"alcance_cerca_minutos", "minutos", &WarParams::reach_near_minutes, nullptr, 0, 1440},
    {"alcance_cerca_mult", "multiplicador", nullptr, &WarParams::reach_near_mult, 0, 1},
    {"soltar_base", "parte", nullptr, &WarParams::drop_base, 0, 1},
    {"plantarse_fuerza", "multiplicador", nullptr, &WarParams::stand_strength, 0, 10},
    {"plantarse_mult", "multiplicador", nullptr, &WarParams::stand_mult, 0, 1},
    {"soltar_mucho_vacas", "cabezas", &WarParams::drop_many_cattle, nullptr, 1, 50},
    {"soltar_menores_vaca", "cabezas", &WarParams::drop_small_per_cow, nullptr, 1, 20},
    {"soltar_mucho", "multiplicador", nullptr, &WarParams::drop_many, 0, 1},
    {"soltar_fama_max", "fama", &WarParams::drop_fame_max, nullptr, 0, 100},
    {"soltar_fama", "multiplicador", nullptr, &WarParams::drop_fame, 0, 1},
    {"ir_tras_animo", "multiplicador", nullptr, &WarParams::after_morale, 0, 1},
    {"ir_tras_recelo", "recelo", &WarParams::after_distrust, nullptr, 0, 100},
    {"ir_tras_alcance", "parte", nullptr, &WarParams::after_reach, 0, 1},
    {"rastro_alcance", "multiplicador", nullptr, &WarParams::trail_lost_reach, 0, 1},
    {"herida_ya", "multiplicador", nullptr, &WarParams::wound_hasty, 1, 5},
    {"cercado_vigia", "parte", nullptr, &WarParams::pen_lookout, 0, 1},
    {"cercado_sin_vigia", "parte", nullptr, &WarParams::pen_no_lookout, 0, 1},
    {"cercado_huyen_todo", "parte", nullptr, &WarParams::pen_flee_all, 0, 1},
    {"cercado_huyen_parte", "parte", nullptr, &WarParams::pen_flee_part, 0, 1},
    {"cercado_pelea_fuerza", "multiplicador", nullptr, &WarParams::pen_fight_strength, 1, 10},
    {"cercado_pelea_mas", "multiplicador", nullptr, &WarParams::pen_fight_more, 1, 5},
    {"cercado_pelea_gente", "multiplicador", nullptr, &WarParams::pen_fight_many, 0, 1},
    {"cercado_edad_min", "anios", &WarParams::pen_age_min, nullptr, 10, 30},
    {"cercado_edad_max", "anios", &WarParams::pen_age_max, nullptr, 30, 90},
    {"cercado_animo", "multiplicador", nullptr, &WarParams::pen_morale, 0, 1},
    {"ir_su_castro_dias", "dias", &WarParams::raid_days, nullptr, 0, 365},
    {"su_castro_choque", "parte", nullptr, &WarParams::raid_clash, 0, 1},
    {"su_castro_defensa", "multiplicador", nullptr, &WarParams::raid_defence, 1, 5},
    {"su_castro_recelo", "recelo", &WarParams::raid_distrust, nullptr, 0, 100},
    {"ir_sin_jugador", "parte", nullptr, &WarParams::raid_alone, 0, 1},
    {"su_castro_si_audaz", "multiplicador", nullptr, &WarParams::raid_yes_bold, 0, 5},
    {"su_castro_si_prudente", "multiplicador", nullptr, &WarParams::raid_yes_cautious, 0, 5},
    {"su_castro_si_debil", "multiplicador", nullptr, &WarParams::raid_yes_weak, 0, 5},
    {"su_castro_acuden", "parte", nullptr, &WarParams::raid_turnout, 0, 1},
    {"su_castro_confianza_vuelve", "confianza", &WarParams::raid_trust_back, nullptr, 0, 100},
    {"su_castro_confianza_heridos", "confianza", &WarParams::raid_trust_wounded, nullptr, 0, 100},
    {"su_castro_confianza_fracaso", "confianza", &WarParams::raid_trust_failed, nullptr, 0, 100},
};

template <class P, std::size_t N>
std::array<std::string_view, N> ids_of(const ParamSlot<P> (&table)[N]) {
    std::array<std::string_view, N> ids{};
    for (std::size_t i = 0; i < N; ++i) ids[i] = table[i].id;
    return ids;
}

template <class R>
R fail(std::string message) {
    R result;
    result.error = std::move(message);
    return result;
}

template <class R, class F>
R load_file(const std::string& path, F&& from_json) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail<R>(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                       ": " + parsed.error.message);
    }
    R result = from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace

// ------------------------------------------------------------------ neighbours

NeighbourLoadResult neighbours_from_json(const json::Value& document, const SiteTable& sites) {
    using R = NeighbourLoadResult;
    if (text_of(document.find("esquema")) != "vecinos") return fail<R>("vecinos: expected \"esquema\": \"vecinos\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail<R>("vecinos: missing \"registros\" array");
    NeighbourData data;
    std::array<bool, std::size(kNeighbourParameters)> seen{};
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "vecinos: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string kind = text_of(r.find("tipo"));
        if (kind == "parametro") {
            const std::string error = read_param(r, where, kNeighbourParameters, data.params, seen, h);
            if (!error.empty()) return fail<R>(error);
            continue;
        }
        if (kind != "vecino" && kind != "ruina") return fail<R>(where + ": unknown \"tipo\"");
        const std::string map_name = text_of(r.find("nombre_mapa"));
        const std::string speech = text_of(r.find("habla"));
        const std::string bearing = text_of(r.find("rumbo"));
        if (map_name.empty() || speech.empty() || bearing.empty() || bearing.size() > 3) {
            return fail<R>(where + ": needs \"nombre_mapa\", \"habla\" and a compass \"rumbo\"");
        }
        const std::optional<std::int32_t> distance = int_in(r.find("distancia_m"), 1, 200000);
        if (!distance) return fail<R>(where + ": \"distancia_m\" must be 1-200000");
        std::int32_t degrees = -1;
        if (const json::Value* deg = r.find("rumbo_grados"); deg != nullptr) {
            const std::optional<std::int32_t> d = int_in(deg, 0, 359);
            if (!d) return fail<R>(where + ": \"rumbo_grados\" must be 0-359");
            degrees = *d;
        }
        std::string site;
        if (const json::Value* s = r.find("yacimiento"); s != nullptr) {
            site = text_of(s);
            if (sites.find(site) == nullptr) return fail<R>(where + ": unknown \"yacimiento\"");
        }
        h = mix_text(h, id);
        h = mix_int(h, *distance);
        h = mix_int(h, degrees);
        if (kind == "ruina") {
            Ruin ruin{id, map_name, speech, *distance, bearing, degrees, site};
            data.ruins.push_back(std::move(ruin));
            continue;
        }
        const std::optional<std::uint8_t> code = code_of(r, kNeighbourIds, data.neighbours.size());
        if (!code) return fail<R>(where + ": \"codigo\" and \"id\" must follow neighbour_code");
        Neighbour n;
        n.id = id;
        n.code = *code;
        n.map_name = map_name;
        n.speech = speech;
        n.bearing = bearing;
        n.bearing_deg = degrees;
        n.site = site;
        n.distance_m = n.distance_min_m = n.distance_max_m = *distance;
        const std::string cls = text_of(r.find("clase"));
        if (cls == "simulado") n.kind = neighbour_code::kSimulated;
        else if (cls == "castro") n.kind = neighbour_code::kCastro;
        else if (cls == "grupo") n.kind = neighbour_code::kGroup;
        else return fail<R>(where + ": \"clase\" must be simulado, castro or grupo");
        const std::optional<std::uint8_t> scale = scale_of(text_of(r.find("escala")));
        if (!scale || *scale == conflict_scale::kA) return fail<R>(where + ": \"escala\" must be B or C");
        n.scale = *scale;
        const std::string theft = text_of(r.find("robo"));
        if (theft == "emparentado") n.theft = neighbour_code::kTheftKin;
        else if (theft == "comarca") n.theft = neighbour_code::kTheftDistrict;
        else if (theft == "fuera") n.theft = neighbour_code::kTheftOutside;
        else return fail<R>(where + ": \"robo\" must be emparentado, comarca or fuera");
        if (const json::Value* range = r.find("distancia_rango_m"); range != nullptr) {
            if (!range->is_array() || range->size() != 2) return fail<R>(where + ": \"distancia_rango_m\" needs 2");
            const std::optional<std::int32_t> lo = int_in(&range->items()[0], 1, 200000);
            const std::optional<std::int32_t> hi = int_in(&range->items()[1], 1, 200000);
            if (!lo || !hi || *lo > *distance || *distance > *hi) {
                return fail<R>(where + ": \"distancia_rango_m\" must hold distancia_m");
            }
            n.distance_min_m = *lo;
            n.distance_max_m = *hi;
        }
        const json::Value* walk = r.find("minutos");
        if (walk == nullptr || !walk->is_array() || walk->size() != 2) return fail<R>(where + ": \"minutos\" needs 2");
        const std::optional<std::int32_t> wlo = int_in(&walk->items()[0], 1, 2000);
        const std::optional<std::int32_t> whi = int_in(&walk->items()[1], 1, 2000);
        if (!wlo || !whi || *wlo > *whi) return fail<R>(where + ": \"minutos\" must be [min, max] in 1-2000");
        n.walk_min = *wlo;
        n.walk_max = *whi;
        const json::Value* size = r.find("tamano");
        if ((size != nullptr) != (n.kind == neighbour_code::kCastro)) {
            return fail<R>(where + ": \"tamano\" is needed by a castro and only by it");
        }
        if (size != nullptr) {
            const std::optional<std::int32_t> v = int_in(size->find("valor"), 1, 5000);
            const std::optional<std::int32_t> lo = int_in(size->find("minimo"), 1, 5000);
            const std::optional<std::int32_t> hi = int_in(size->find("maximo"), 1, 5000);
            if (!v || !lo || !hi || *lo > *v || *v > *hi) return fail<R>(where + ": \"tamano\" needs minimo <= valor <= maximo");
            n.size = *v;
            n.size_min = *lo;
            n.size_max = *hi;
        }
        if (const json::Value* phases = r.find("fases"); phases != nullptr) {
            if (!phases->is_array() || phases->size() == 0) return fail<R>(where + ": \"fases\" must be a list");
            for (const json::Value& p : phases->items()) {
                const std::optional<std::int32_t> from = int_in(p.find("desde"), -10000, 2000);
                const std::optional<std::int32_t> to = int_in(p.find("hasta"), -10000, 2000);
                const std::optional<Certainty> c = certainty_from_text(text_of(p.find("certeza")));
                if (!from || !to || *from > *to || !c) return fail<R>(where + ": a phase needs desde <= hasta and certeza");
                if (!n.phases.empty() && n.phases.back().to_year >= *from) return fail<R>(where + ": phases out of order");
                n.phases.push_back({*from, *to, *c});
                h = mix_int(h, *from);
                h = mix_int(h, *to);
            }
        }
        if (n.kind == neighbour_code::kCastro && n.phases.empty()) return fail<R>(where + ": a castro needs \"fases\"");
        if (n.kind == neighbour_code::kSimulated && n.site.empty()) {
            return fail<R>(where + ": a simulated neighbour takes its phases from its \"yacimiento\"");
        }
        const std::optional<std::int32_t> kin = int_in(r.find("parentesco_inicial"), 0, 100);
        const std::optional<bool> borders = bool_of(r.find("lindes"));
        if (!kin || !borders) return fail<R>(where + ": needs \"parentesco_inicial\" 0-100 and \"lindes\"");
        n.kinship = *kin;
        n.shares_borders = *borders;
        const std::string fire = text_of(r.find("fuego"));
        if (fire == "no") n.fire = neighbour_code::kFireNo;
        else if (fire == "si") n.fire = neighbour_code::kFireYes;
        else if (fire == "por_rio") n.fire = neighbour_code::kFireAcrossRiver;
        else return fail<R>(where + ": \"fuego\" must be si, no or por_rio");
        const std::optional<Fixed> mediate = fixed_in(r.find("peso_mediar"), 0, 10);
        const std::optional<Fixed> marriage = fixed_in(r.find("peso_boda"), 0, 10);
        if (!mediate || !marriage) return fail<R>(where + ": \"peso_mediar\" and \"peso_boda\" must be 0-10");
        n.mediate_weight = *mediate;
        n.marriage_weight = *marriage;
        if (n.scale == conflict_scale::kC && n.mediate_weight > Fixed::zero()) {
            return fail<R>(where + ": nobody of scale C mediates (P602)");
        }
        const std::optional<Certainty> c = certainty_from_text(text_of(r.find("certeza")));
        if (!c) return fail<R>(where + ": unknown \"certeza\"");
        n.certainty = *c;
        h = mix_int(h, n.kind);
        h = mix_int(h, n.scale);
        h = mix_int(h, n.theft);
        h = mix_int(h, n.distance_min_m);
        h = mix_int(h, n.distance_max_m);
        h = mix_int(h, n.walk_min);
        h = mix_int(h, n.walk_max);
        h = mix_int(h, n.size);
        h = mix_int(h, n.size_min);
        h = mix_int(h, n.size_max);
        h = mix_int(h, n.kinship);
        h = mix_int(h, n.shares_borders ? 1 : 0);
        h = mix_int(h, n.fire);
        h = mix_fixed(h, n.mediate_weight);
        h = mix_fixed(h, n.marriage_weight);
        data.neighbours.push_back(std::move(n));
    }
    if (data.neighbours.size() != neighbour_code::kCount) return fail<R>("vecinos: expected the ten neighbours");
    const std::string missing = missing_param(seen, ids_of(kNeighbourParameters), "vecinos");
    if (!missing.empty()) return fail<R>(missing);
    const NeighbourParams& p = data.params;
    if (p.fame_low >= p.fame_high) return fail<R>("vecinos: fama_baja must be below fama_alta");
    if (p.theft_year_district > p.theft_year_district_cap) {
        return fail<R>("vecinos: robo_anio_comarca must not exceed robo_anio_comarca_tope");
    }
    data.fingerprint = h;
    R result;
    result.data = std::move(data);
    return result;
}

NeighbourLoadResult load_neighbours(const std::string& path, const SiteTable& sites) {
    return load_file<NeighbourLoadResult>(path, [&](const json::Value& v) { return neighbours_from_json(v, sites); });
}

// ------------------------------------------------------------------- conflicts

ConflictLoadResult conflicts_from_json(const json::Value& document) {
    using R = ConflictLoadResult;
    if (text_of(document.find("esquema")) != "conflictos") {
        return fail<R>("conflictos: expected \"esquema\": \"conflictos\"");
    }
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail<R>("conflictos: missing \"registros\" array");
    ConflictData data;
    std::array<bool, std::size(kConflictParameters)> seen{};
    std::size_t causes = 0;
    std::size_t outcomes = 0;
    std::size_t factors = 0;
    std::array<bool, conflict_code::kWeights> compensation{};
    std::array<bool, conflict_scale::kCount> violence{};
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "conflictos: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string kind = text_of(r.find("tipo"));
        h = mix_text(h, id);
        if (kind == "parametro") {
            const std::string error = read_param(r, where, kConflictParameters, data.params, seen, h);
            if (!error.empty()) return fail<R>(error);
        } else if (kind == "causa" || kind == "desenlace") {
            const bool cause = kind == "causa";
            const std::optional<std::uint8_t> code =
                cause ? code_of(r, kConflictCauseIds, causes) : code_of(r, kConflictOutcomeIds, outcomes);
            if (!code) return fail<R>(where + ": \"codigo\" and \"id\" must follow conflict_code");
            const std::optional<ScaleShares> shares = shares_of(r.find("reparto"));
            if (!shares) return fail<R>(where + ": \"reparto\" must be {A, B, C} shares in 0-1");
            const std::optional<std::uint8_t> delivery =
                delivery_of(text_of(r.find("entrega")), "C1", conflict_code::kC1, "C2", conflict_code::kC2);
            if (!delivery) return fail<R>(where + ": \"entrega\" must be C1 or C2");
            h = mix_shares(h, *shares);
            h = mix_int(h, *delivery);
            if (cause) {
                ConflictCause& c = data.causes[causes++];
                c.id = id;
                c.shares = *shares;
                c.delivery = *delivery;
                const std::optional<std::int32_t> weight = int_in(r.find("peso"), 1, 4);
                if (!weight) return fail<R>(where + ": \"peso\" must be 1-4");
                c.weight = static_cast<std::uint8_t>(*weight);
                if (const json::Value* small = r.find("peso_cabeza_menor"); small != nullptr) {
                    const std::optional<std::int32_t> w = int_in(small, 1, 4);
                    if (!w) return fail<R>(where + ": \"peso_cabeza_menor\" must be 1-4");
                    c.weight_small = static_cast<std::uint8_t>(*w);
                }
                if (const json::Value* origin = r.find("peso_del_origen"); origin != nullptr) {
                    const std::optional<bool> b = bool_of(origin);
                    if (!b) return fail<R>(where + ": \"peso_del_origen\" must be true or false");
                    c.weight_from_origin = *b;
                }
                const std::string trigger = text_of(r.find("disparador"));
                std::size_t t = 0;
                while (t < kConflictTriggerIds.size() && kConflictTriggerIds[t] != trigger) ++t;
                if (t == kConflictTriggerIds.size()) return fail<R>(where + ": unknown \"disparador\"");
                c.trigger = static_cast<std::uint8_t>(t);
                if (const json::Value* months = r.find("meses_mas"); months != nullptr) {
                    if (!months->is_array()) return fail<R>(where + ": \"meses_mas\" must be a list");
                    for (const json::Value& m : months->items()) {
                        const std::optional<std::int32_t> month = int_in(&m, 1, 12);
                        if (!month) return fail<R>(where + ": \"meses_mas\" holds months 1-12");
                        c.busy_months = static_cast<std::uint16_t>(c.busy_months | (1U << (*month - 1)));
                    }
                }
                h = mix_int(h, c.weight);
                h = mix_int(h, c.weight_small);
                h = mix_int(h, c.weight_from_origin ? 1 : 0);
                h = mix_int(h, c.trigger);
                h = mix_int(h, c.busy_months);
            } else {
                ConflictOutcome& o = data.outcomes[outcomes++];
                o.id = id;
                o.shares = *shares;
                o.delivery = *delivery;
                const std::optional<std::int32_t> distrust = int_in(r.find("recelo"), 0, 100);
                const std::optional<bool> opens = bool_of(r.find("abre_conflicto"));
                if (!distrust || !opens) return fail<R>(where + ": needs \"recelo\" 0-100 and \"abre_conflicto\"");
                o.distrust = *distrust;
                o.opens_conflict = *opens;
                h = mix_int(h, o.distrust);
                h = mix_int(h, o.opens_conflict ? 1 : 0);
                if (const json::Value* adjust = r.find("ajuste"); adjust != nullptr) {
                    if (!adjust->is_object()) return fail<R>(where + ": \"ajuste\" must be {A, B, C} multipliers 0-10");
                    for (const json::Value::Member& m : adjust->members()) {
                        const std::optional<std::uint8_t> scale = scale_of(m.first);
                        const std::optional<Fixed> f = fixed_in(&m.second, 0, 10);
                        if (!scale || !f) return fail<R>(where + ": \"ajuste\" must be {A, B, C} multipliers 0-10");
                        o.adjust[*scale] = *f;
                    }
                    for (const Fixed f : o.adjust) h = mix_fixed(h, f);
                }
            }
        } else if (kind == "factor") {
            const std::optional<std::uint8_t> code = code_of(r, kConflictFactorIds, factors);
            if (!code) return fail<R>(where + ": \"codigo\" and \"id\" must follow conflict_code");
            ConflictFactor& f = data.factors[factors++];
            f.id = id;
            f.multiplier.fill(Fixed::one());
            const json::Value* effects = r.find("efectos");
            if (effects == nullptr || !effects->is_object() || effects->size() == 0) {
                return fail<R>(where + ": \"efectos\" must be an object");
            }
            std::array<bool, conflict_code::kOutcomes> set{};
            for (const json::Value::Member& m : effects->members()) {
                std::size_t o = 0;
                while (o < kConflictOutcomeIds.size() && kConflictOutcomeIds[o] != m.first) ++o;
                if (o == kConflictOutcomeIds.size() || set[o]) return fail<R>(where + ": unknown or repeated outcome");
                const std::optional<Fixed> mult = fixed_in(&m.second, 0, 5);
                if (!mult) return fail<R>(where + ": a multiplier must be 0-5");
                set[o] = true;
                f.multiplier[o] = *mult;
                h = mix_int(h, static_cast<std::int64_t>(o));
                h = mix_fixed(h, *mult);
            }
        } else if (kind == "compensacion") {
            const std::optional<std::int32_t> weight = int_in(r.find("peso"), 1, 4);
            if (!weight || compensation[static_cast<std::size_t>(*weight - 1)]) {
                return fail<R>(where + ": \"peso\" must be 1-4, once each");
            }
            compensation[static_cast<std::size_t>(*weight - 1)] = true;
            Compensation& c = data.compensation[static_cast<std::size_t>(*weight - 1)];
            const std::string pays = text_of(r.find("especie"));
            if (pays == "comida") c.pays_in = conflict_code::kPayFood;
            else if (pays == "menor") c.pays_in = conflict_code::kPaySmall;
            else if (pays == "vaca") c.pays_in = conflict_code::kPayCattle;
            else return fail<R>(where + ": \"especie\" must be comida, menor or vaca");
            const std::optional<std::int32_t> lo = int_in(r.find("cabezas_min"), 0, 50);
            const std::optional<std::int32_t> hi = int_in(r.find("cabezas_max"), 0, 50);
            const std::optional<std::int32_t> tlo = int_in(r.find("tipico_min"), 0, 50);
            const std::optional<std::int32_t> thi = int_in(r.find("tipico_max"), 0, 50);
            if (!lo || !hi || !tlo || !thi || *lo > *tlo || *tlo > *thi || *thi > *hi) {
                return fail<R>(where + ": needs cabezas_min <= tipico_min <= tipico_max <= cabezas_max");
            }
            c.heads_min = *lo;
            c.heads_max = *hi;
            c.typical_min = *tlo;
            c.typical_max = *thi;
            const json::Value* wlo = r.find("jornadas_min");
            const json::Value* whi = r.find("jornadas_max");
            if ((wlo != nullptr) != (whi != nullptr)) return fail<R>(where + ": jornadas_min and jornadas_max go together");
            if (wlo != nullptr) {
                const std::optional<std::int32_t> a = int_in(wlo, 1, 60);
                const std::optional<std::int32_t> b = int_in(whi, 1, 60);
                if (!a || !b || *a > *b) return fail<R>(where + ": jornadas must be 1-60, min <= max");
                c.workdays_min = *a;
                c.workdays_max = *b;
            }
            for (const std::int32_t v : {c.heads_min, c.heads_max, c.typical_min, c.typical_max, c.workdays_min,
                                         c.workdays_max, static_cast<std::int32_t>(c.pays_in)}) {
                h = mix_int(h, v);
            }
        } else if (kind == "violencia") {
            const std::optional<std::uint8_t> scale = scale_of(text_of(r.find("escala")));
            if (!scale || violence[*scale]) return fail<R>(where + ": \"escala\" must be A, B or C, once each");
            violence[*scale] = true;
            Violence& v = data.violence[*scale];
            const std::optional<std::int32_t> lo = int_in(r.find("heridos_min"), 1, 20);
            const std::optional<std::int32_t> hi = int_in(r.find("heridos_max"), 1, 20);
            if (!lo || !hi || *lo > *hi) return fail<R>(where + ": needs 1 <= heridos_min <= heridos_max");
            v.wounded_min = *lo;
            v.wounded_max = *hi;
            const std::optional<Fixed> blow = fixed_in(r.find("golpe"), 0, 1);
            const std::optional<Fixed> cut = fixed_in(r.find("corte"), 0, 1);
            const std::optional<Fixed> stab = fixed_in(r.find("pinchazo"), 0, 1);
            const std::optional<Fixed> death = fixed_in(r.find("muerte"), 0, 1);
            const std::optional<Fixed> dlo = fixed_in(r.find("muerte_min"), 0, 1);
            const std::optional<Fixed> dhi = fixed_in(r.find("muerte_max"), 0, 1);
            if (!blow || !cut || !stab || !death || !dlo || !dhi) return fail<R>(where + ": shares must be 0-1");
            if (!is_one(*blow + *cut + *stab + *death)) return fail<R>(where + ": golpe + corte + pinchazo + muerte must be 1");
            if (*dlo > *death || *death > *dhi) return fail<R>(where + ": needs muerte_min <= muerte <= muerte_max");
            v.blow = *blow;
            v.cut = *cut;
            v.stab = *stab;
            v.death = *death;
            v.death_min = *dlo;
            v.death_max = *dhi;
            h = mix_int(h, v.wounded_min);
            h = mix_int(h, v.wounded_max);
            for (const Fixed f : {v.blow, v.cut, v.stab, v.death, v.death_min, v.death_max}) h = mix_fixed(h, f);
        } else {
            return fail<R>(where + ": unknown \"tipo\"");
        }
    }
    if (causes != conflict_code::kCauses || outcomes != conflict_code::kOutcomes ||
        factors != conflict_code::kFactors) {
        return fail<R>("conflictos: expected every cause, outcome and factor of conflict_code");
    }
    for (const bool c : compensation) {
        if (!c) return fail<R>("conflictos: expected a compensation for each weight 1-4");
    }
    for (const bool v : violence) {
        if (!v) return fail<R>("conflictos: expected a violence record for each scale");
    }
    if (!shares_add_up(data.causes) || !shares_add_up(data.outcomes)) {
        return fail<R>("conflictos: the shares of every scale must add up to 1");
    }
    const std::string missing = missing_param(seen, ids_of(kConflictParameters), "conflictos");
    if (!missing.empty()) return fail<R>(missing);
    const ConflictParams& p = data.params;
    const std::pair<std::int32_t, std::int32_t> ranges[] = {
        {p.m1_days_min, p.m1_days_max}, {p.m2_days_min, p.m2_days_max}, {p.m3_days_min, p.m3_days_max},
        {p.forget_light_years_min, p.forget_light_years_max}, {p.forget_grave_years_min, p.forget_grave_years_max},
        {p.side_trust_min, p.side_trust_max}, {p.feast_prestige_min, p.feast_prestige_max},
        {p.wounded_age_min, p.wounded_age_max}};
    for (const auto& [lo, hi] : ranges) {
        if (lo > hi) return fail<R>("conflictos: every _min must be <= its _max");
    }
    if (!(p.settle_price_light <= p.settle_price_medium && p.settle_price_medium <= p.settle_price_grave &&
          p.settle_price_grave <= p.settle_price_life)) {
        return fail<R>("conflictos: the prices of zanjar must go up with the weight");
    }
    if (p.settle_trust_hard >= p.settle_trust_accept) {
        return fail<R>("conflictos: zanjar_confianza_dificil must be below zanjar_confianza_acata");
    }
    data.fingerprint = h;
    R result;
    result.data = std::move(data);
    return result;
}

ConflictLoadResult load_conflicts(const std::string& path) {
    return load_file<ConflictLoadResult>(path, [](const json::Value& v) { return conflicts_from_json(v); });
}

// ------------------------------------------------------------------------- war

WarLoadResult war_from_json(const json::Value& document) {
    using R = WarLoadResult;
    if (text_of(document.find("esquema")) != "guerra") return fail<R>("guerra: expected \"esquema\": \"guerra\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail<R>("guerra: missing \"registros\" array");
    WarData data;
    std::array<bool, std::size(kWarParameters)> seen{};
    std::size_t stances = 0;
    std::size_t roles = 0;
    std::size_t wounds = 0;
    std::size_t sequels = 0;
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "guerra: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string kind = text_of(r.find("tipo"));
        h = mix_text(h, id);
        if (kind == "parametro") {
            const std::string error = read_param(r, where, kWarParameters, data.params, seen, h);
            if (!error.empty()) return fail<R>(error);
        } else if (kind == "postura") {
            if (!code_of(r, kStanceIds, stances)) return fail<R>(where + ": \"codigo\" and \"id\" must follow war_code");
            Stance& s = data.stances[stances++];
            const std::optional<std::int32_t> detection = int_in(r.find("deteccion"), 0, 100);
            const std::optional<Fixed> theft = fixed_in(r.find("robo"), 0, 5);
            const std::optional<Fixed> pasture = fixed_in(r.find("pasto"), 0, 2);
            const std::optional<std::int32_t> trust = int_in(r.find("confianza_semana"), 0, 20);
            const std::optional<std::int32_t> idle = int_in(r.find("dias_sin_motivo"), 0, 365);
            const std::optional<bool> lookout = bool_of(r.find("vigia"));
            const std::optional<bool> home = bool_of(r.find("ganado_casas"));
            const std::optional<bool> outside = bool_of(r.find("trabajo_fuera"));
            const std::optional<std::uint8_t> delivery =
                delivery_of(text_of(r.find("entrega")), "G1", war_code::kG1, "G3", war_code::kG3);
            if (!detection || !theft || !pasture || !trust || !idle || !lookout || !home || !outside || !delivery) {
                return fail<R>(where + ": a stance needs every field in range");
            }
            s = Stance{*detection, *theft, *pasture, *trust, *idle, *lookout, *home, *outside, *delivery};
            for (const std::int64_t v : {std::int64_t{s.detection}, std::int64_t{s.trust_week},
                                         std::int64_t{s.idle_days}, std::int64_t{s.lookout},
                                         std::int64_t{s.cattle_home}, std::int64_t{s.work_outside},
                                         std::int64_t{s.delivery}}) {
                h = mix_int(h, v);
            }
            h = mix_fixed(h, s.theft);
            h = mix_fixed(h, s.pasture);
        } else if (kind == "papel") {
            if (!code_of(r, kRoleIds, roles)) return fail<R>(where + ": \"codigo\" and \"id\" must follow war_code");
            Role& role = data.roles[roles++];
            const std::optional<std::int32_t> lo = int_in(r.find("edad_min"), 0, 100);
            const std::optional<std::int32_t> hi = int_in(r.find("edad_max"), 0, 100);
            const std::string sex = text_of(r.find("sexo"));
            const std::optional<bool> asked = bool_of(r.find("se_pide"));
            const std::optional<std::uint8_t> delivery =
                delivery_of(text_of(r.find("entrega")), "G1", war_code::kG1, "G3", war_code::kG3);
            if (!lo || !hi || (*hi != 0 && *hi < *lo) || !asked || !delivery ||
                (sex != "hombre" && sex != "cualquiera")) {
                return fail<R>(where + ": a role needs edad_min <= edad_max (0 = none), sexo, se_pide and entrega");
            }
            role = Role{*lo, *hi, sex == "hombre", *asked, *delivery};
            for (const std::int64_t v : {std::int64_t{role.age_min}, std::int64_t{role.age_max},
                                         std::int64_t{role.men_only}, std::int64_t{role.asked},
                                         std::int64_t{role.delivery}}) {
                h = mix_int(h, v);
            }
        } else if (kind == "herida") {
            if (!code_of(r, kWoundIds, wounds)) return fail<R>(where + ": \"codigo\" and \"id\" must follow war_code");
            Wound& w = data.wounds[wounds++];
            const std::optional<std::int32_t> lo = int_in(r.find("dias_min"), 1, 365);
            const std::optional<std::int32_t> hi = int_in(r.find("dias_max"), 1, 365);
            const std::optional<Fixed> work = fixed_in(r.find("rendimiento"), 0, 1);
            const std::optional<bool> bed = bool_of(r.find("cama"));
            const std::optional<Fixed> infection = fixed_in(r.find("infeccion"), 0, 1);
            const std::optional<Fixed> sequel = fixed_in(r.find("secuela"), 0, 1);
            const std::optional<Fixed> inf_days = fixed_in(r.find("infeccion_dias"), 1, 10);
            const std::optional<std::int32_t> inf_bed = int_in(r.find("infeccion_cama_dias"), 0, 365);
            const std::optional<Fixed> sequel_inf = fixed_in(r.find("secuela_infectada"), 0, 1);
            if (!lo || !hi || *lo > *hi || !work || !bed || !infection || !sequel || !inf_days || !inf_bed ||
                !sequel_inf) {
                return fail<R>(where + ": a wound needs dias_min <= dias_max, rendimiento, cama, infeccion, secuela, "
                                       "infeccion_dias, infeccion_cama_dias and secuela_infectada");
            }
            w = Wound{*lo, *hi, *work, *bed, *infection, *sequel, *inf_days, *inf_bed, *sequel_inf, {}, 0, false};
            // Stage 4b: which sequels it leaves (never the scar, that goes apart).
            const json::Value* drawn = r.find("secuelas");
            const std::optional<bool> scar = bool_of(r.find("cicatriz"));
            if (drawn == nullptr || !drawn->is_array() || drawn->size() > w.sequels.size() || !scar) {
                return fail<R>(where + ": a wound needs \"secuelas\" (at most 3) and \"cicatriz\"");
            }
            for (const json::Value& item : drawn->items()) {
                const std::string sid = text_of(&item);
                std::uint8_t code = war_code::kSequels;
                for (std::uint8_t k = 0; k < war_code::kScar; ++k) {
                    if (kSequelIds[k] == sid) code = k;
                }
                for (std::uint8_t k = 0; k < w.sequel_count; ++k) {
                    if (w.sequels[k] == code) code = war_code::kSequels;
                }
                if (code == war_code::kSequels) return fail<R>(where + ": unknown or repeated sequel (not \"cicatriz\")");
                w.sequels[w.sequel_count++] = code;
                h = mix_int(h, code);
            }
            if (w.sequel_count == 0 && w.sequel > Fixed::zero()) return fail<R>(where + ": a sequel share needs \"secuelas\"");
            w.scar = *scar;
            h = mix_int(h, w.scar ? 1 : 0);
            h = mix_int(h, w.days_min);
            h = mix_int(h, w.days_max);
            h = mix_fixed(h, w.work);
            h = mix_int(h, w.bed ? 1 : 0);
            h = mix_fixed(h, w.infection);
            h = mix_fixed(h, w.sequel);
            h = mix_fixed(h, w.infection_days);
            h = mix_int(h, w.infection_bed_days);
            h = mix_fixed(h, w.sequel_infected);
        } else if (kind == "secuela") {
            if (!code_of(r, kSequelIds, sequels)) return fail<R>(where + ": \"codigo\" and \"id\" must follow war_code");
            Sequel& q = data.sequels[sequels++];
            const std::optional<Fixed> work = fixed_in(r.find("rendimiento"), 0, 1);
            const std::optional<Fixed> walk = fixed_in(r.find("minutos"), 1, 3);
            const std::optional<std::int32_t> quality = int_in(r.find("calidad"), 0, 3);
            const std::optional<Fixed> rest = fixed_in(r.find("descanso"), 1, 3);
            const std::optional<Fixed> chest = fixed_in(r.find("mal_de_pecho"), 1, 5);
            const std::optional<bool> goes = bool_of(r.find("sale"));
            const std::optional<Fixed> weight = fixed_in(r.find("agenda_peso"), 0, 1);
            const json::Value* acts = r.find("actividades");
            if (!work || !walk || !quality || !rest || !chest || !goes || !weight || acts == nullptr || !acts->is_array() ||
                acts->size() > 32) {
                return fail<R>(where + ": a sequel needs rendimiento, actividades, minutos, calidad, descanso, "
                                       "mal_de_pecho, sale and agenda_peso in range");
            }
            q.work = *work;
            q.walk = *walk;
            q.quality = *quality;
            q.rest_cost = *rest;
            q.chest = *chest;
            q.goes_out = *goes;
            q.agenda_weight = *weight;
            for (const json::Value& item : acts->items()) {
                const std::string act = text_of(&item);
                if (act.empty()) return fail<R>(where + ": \"actividades\" are ids");
                if (std::find(q.activities.begin(), q.activities.end(), act) != q.activities.end()) {
                    return fail<R>(where + ": repeated activity");
                }
                q.activities.push_back(act);
                h = mix_text(h, act);
            }
            for (const Fixed f : {q.work, q.walk, q.rest_cost, q.chest, q.agenda_weight}) h = mix_fixed(h, f);
            h = mix_int(h, q.quality);
            h = mix_int(h, q.goes_out ? 1 : 0);
        } else {
            return fail<R>(where + ": unknown \"tipo\"");
        }
    }
    if (stances != war_code::kStances || roles != war_code::kRoles || wounds != war_code::kWounds ||
        sequels != war_code::kSequels) {
        return fail<R>("guerra: expected every stance, role, wound and sequel of war_code");
    }
    const std::string missing = missing_param(seen, ids_of(kWarParameters), "guerra");
    if (!missing.empty()) return fail<R>(missing);
    const WarParams& p = data.params;
    const std::pair<std::int32_t, std::int32_t> ranges[] = {
        {p.thieves_min, p.thieves_max}, {p.stolen_cattle_min, p.stolen_cattle_max},
        {p.stolen_small_min, p.stolen_small_max}, {p.chase_now_min, p.chase_now_max},
        {p.neighbour_hunting_min, p.neighbour_hunting_max}, {p.defence_prestige_min, p.defence_prestige_max},
        {p.ask_hunting_mid, p.ask_hunting_high}, {p.ask_prestige_mid, p.ask_prestige_high},
        {p.ask_age_min, p.ask_young_max}, {p.death_days_min, p.death_days_max}, {p.pen_age_min, p.pen_age_max}};
    for (const auto& [lo, hi] : ranges) {
        if (lo > hi) return fail<R>("guerra: every _min must be <= its _max");
    }
    if (p.reach_min > p.reach_max) return fail<R>("guerra: alcance_min must be <= alcance_max");
    if (p.pen_flee_all + p.pen_flee_part > Fixed::one()) return fail<R>("guerra: cercado_huyen_todo + cercado_huyen_parte must be <= 1");
    if (p.thieves_min < 1 || p.chase_now_max > p.party_max) {
        return fail<R>("guerra: at least one thief, and no more chasers than partida_max");
    }
    data.fingerprint = h;
    R result;
    result.data = std::move(data);
    return result;
}

WarLoadResult load_war(const std::string& path) {
    return load_file<WarLoadResult>(path, [](const json::Value& v) { return war_from_json(v); });
}

}  // namespace galsim
