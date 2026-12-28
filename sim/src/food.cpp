#include "galsim/food.hpp"

#include "galsim/arrivals.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <utility>

#include "galsim/construction.hpp"
#include "galsim/agenda.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/skills.hpp"
#include "galsim/assembly.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "galsim/weddings.hpp"

namespace galsim {

using namespace food_code;

namespace {

FoodLoadResult fail(std::string message) {
    FoodLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

// "MM-DD" -> day of the year (0 = 1 January), or -1.
std::int32_t parse_date(std::string_view text) {
    static constexpr std::int32_t kMonthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (text.size() != 5 || text[2] != '-') return -1;
    for (const std::size_t i : {0U, 1U, 3U, 4U}) {
        if (text[i] < '0' || text[i] > '9') return -1;
    }
    const std::int32_t month = (text[0] - '0') * 10 + (text[1] - '0');
    const std::int32_t day = (text[3] - '0') * 10 + (text[4] - '0');
    if (month < 1 || month > 12 || day < 1 || day > kMonthDays[month - 1]) return -1;
    std::int32_t doy = 0;
    for (std::int32_t m = 0; m < month - 1; ++m) doy += kMonthDays[m];
    return doy + day - 1;
}

enum class SlotKind : std::uint8_t { kFixed, kInt, kDate };

template <typename Params>
struct Slot {
    std::string_view id;
    std::string_view unit;
    SlotKind kind;
    Fixed Params::*fixed;
    std::int32_t Params::*integer;
    Fixed lo;
    Fixed hi;
};

template <typename Params>
constexpr Slot<Params> fslot(std::string_view id, std::string_view unit, Fixed Params::*f, Fixed lo, Fixed hi) {
    return {id, unit, SlotKind::kFixed, f, nullptr, lo, hi};
}
template <typename Params>
constexpr Slot<Params> islot(std::string_view id, std::string_view unit, std::int32_t Params::*f, std::int32_t lo,
                             std::int32_t hi) {
    return {id, unit, SlotKind::kInt, nullptr, f, Fixed::from_int(lo), Fixed::from_int(hi)};
}
template <typename Params>
constexpr Slot<Params> dslot(std::string_view id, std::int32_t Params::*f) {
    return {id, "fecha", SlotKind::kDate, nullptr, f, Fixed::zero(), Fixed::zero()};
}

using FP = FoodParams;
using CP = ClimateParams;

// Twin of FOOD_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr Slot<FP> kFoodParameters[] = {
    fslot<FP>("uc_embarazo_lactancia", "unidades", &FP::pregnancy_nursing_units, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("dias_lactancia", "dias", &FP::nursing_days, 0, 1095),
    fslot<FP>("semanas_iniciales", "semanas", &FP::initial_weeks, Fixed::lit(0), Fixed::lit(52)),
    fslot<FP>("semanas_iniciales_variacion", "proporcion", &FP::initial_weeks_spread, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("bellota_inicial_minima", "semanas", &FP::initial_acorn_weeks_min, 0, 52),
    islot<FP>("bellota_inicial_maxima", "semanas", &FP::initial_acorn_weeks_max, 0, 52),
    fslot<FP>("parte_sembrada_inicial", "proporcion", &FP::initial_sown_share, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("ganado_inicial_minimo", "proporcion", &FP::initial_herd_min, Fixed::lit(0), Fixed::lit(2)),
    fslot<FP>("ganado_inicial_maximo", "proporcion", &FP::initial_herd_max, Fixed::lit(0), Fixed::lit(2)),
    fslot<FP>("parte_ovino", "proporcion", &FP::sheep_share, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("superficie_invierno_persona", "ha", &FP::winter_area_per_person, Fixed::lit(0), Fixed::lit(5)),
    fslot<FP>("superficie_primavera_persona", "ha", &FP::spring_area_per_person, Fixed::lit(0), Fixed::lit(5)),
    fslot<FP>("parte_mijo", "proporcion", &FP::millet_share, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("kcal_por_kg", "kcal", &FP::kcal_per_kg, Fixed::lit(1000), Fixed::lit(6000)),
    dslot<FP>("fecha_partos", &FP::day_births),
    dslot<FP>("fecha_siembra_haba", &FP::day_sow_beans),
    dslot<FP>("fecha_siembra_mijos", &FP::day_sow_millets),
    dslot<FP>("fecha_cosecha_invierno", &FP::day_harvest_winter),
    dslot<FP>("fecha_cosecha_haba", &FP::day_harvest_beans),
    dslot<FP>("fecha_cosecha_mijos", &FP::day_harvest_millets),
    dslot<FP>("fecha_seleccion_ganado", &FP::day_selection),
    dslot<FP>("fecha_siembra_invierno", &FP::day_sow_winter),
    dslot<FP>("fecha_bellota", &FP::day_acorns),
    dslot<FP>("fecha_matanza", &FP::day_pig_slaughter),
    dslot<FP>("fecha_banquete_solsticio", &FP::day_solstice_feast),
    dslot<FP>("fecha_primeros_pastos", &FP::day_first_pastures),
    dslot<FP>("fecha_leche_desde", &FP::day_milk_from),
    dslot<FP>("fecha_leche_hasta", &FP::day_milk_to),
    dslot<FP>("fecha_escasez_desde", &FP::day_shortage_from),
    dslot<FP>("fecha_escasez_hasta", &FP::day_shortage_to),
    fslot<FP>("umbral_hambre", "proporcion", &FP::hunger_threshold, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("hambre_baja_dias", "dias", &FP::hunger_low_days, 1, 365),
    islot<FP>("hambre_media_dias", "dias", &FP::hunger_mid_days, 1, 365),
    islot<FP>("hambre_larga_dias", "dias", &FP::hunger_long_days, 1, 365),
    fslot<FP>("trabajo_hambre_baja", "factor", &FP::work_hunger_low, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("trabajo_hambre_media", "factor", &FP::work_hunger_mid, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("trabajo_racion_corta", "factor", &FP::work_short_ration, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("racion_corta", "proporcion", &FP::short_ration, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("mortalidad_hambre_k", "factor", &FP::hunger_mortality_k, Fixed::lit(0), Fixed::lit(20)),
    fslot<FP>("mortalidad_hambre_baja_k", "factor", &FP::hunger_mortality_low_k, Fixed::lit(0), Fixed::lit(20)),
    fslot<FP>("mortalidad_hambre_media_k", "factor", &FP::hunger_mortality_mid_k, Fixed::lit(0), Fixed::lit(20)),
    islot<FP>("edad_hambre_nino", "anios", &FP::hunger_child_age, 0, 18),
    islot<FP>("edad_hambre_mayor", "anios", &FP::hunger_elder_age, 30, 120),
    fslot<FP>("racion_propia", "proporcion", &FP::own_ration, Fixed::lit(0.5), Fixed::lit(1)),
    fslot<FP>("racion_propia_minima", "proporcion", &FP::own_ration_min, Fixed::lit(0.5), Fixed::lit(1)),
    islot<FP>("margen_escasez_semanas", "semanas", &FP::shortage_margin_weeks, 0, 26),
    islot<FP>("dias_entre_escaseces", "dias", &FP::days_between_shortages, 1, 365),
    fslot<FP>("simiente_comestible", "proporcion", &FP::edible_seed_share, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("bellota_parte_racion", "proporcion", &FP::acorn_ration_share, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("banquete_fin_siega_dias", "dias", &FP::harvest_feast_days, 0, 10),
    fslot<FP>("comida_primeros_pastos_dias", "dias", &FP::first_pastures_days, Fixed::lit(0), Fixed::lit(5)),
    islot<FP>("semanas_recien_llegado", "semanas", &FP::newcomer_weeks, 0, 52),
    islot<FP>("ayuda_dias", "dias", &FP::help_days, 0, 60),
    islot<FP>("ayuda_semanas_minimas", "semanas", &FP::help_min_weeks, 0, 52),
    fslot<FP>("perdida_siega_todos", "factor", &FP::harvest_loss_all_days, Fixed::lit(0), Fixed::lit(3)),
    fslot<FP>("perdida_siega_sin_esfuerzo", "factor", &FP::harvest_loss_no_effort, Fixed::lit(0), Fixed::lit(3)),
    fslot<FP>("dote_ganado", "proporcion", &FP::dowry_share, Fixed::lit(0.10), Fixed::lit(0.20)),
    fslot<FP>("umbral_rehacer_rebano", "proporcion", &FP::rebuild_threshold, Fixed::lit(0.5), Fixed::lit(1)),
    islot<FP>("dias_falta_rebano", "dias", &FP::rebuild_want_days, 0, 365),
    fslot<FP>("umbral_excedente_rebano", "proporcion", &FP::surplus_threshold, Fixed::lit(1), Fixed::lit(3)),
    fslot<FP>("margen_limite_rebano", "proporcion", &FP::limit_margin, Fixed::lit(0), Fixed::lit(0.1)),
    islot<FP>("prevision_percentil_bajo", "percentil", &FP::forecast_low_pct, 1, 49),
    islot<FP>("prevision_percentil_alto", "percentil", &FP::forecast_high_pct, 51, 99),
    fslot<FP>("prevision_buena", "proporcion", &FP::forecast_good, Fixed::lit(1), Fixed::lit(2)),
    fslot<FP>("prevision_ganado_bajo", "proporcion", &FP::forecast_herd_low, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("prestamo_semanas", "semanas", &FP::loan_weeks, 1, 52),
    islot<FP>("deuda_max_semanas", "semanas", &FP::debt_max_weeks, 0, 104),
    islot<FP>("pedir_casas", "casas", &FP::ask_houses, 0, 20),
    islot<FP>("espera_pedir_dias", "dias", &FP::ask_wait_days, 0, 365),
    islot<FP>("pedir_simiente_dias", "dias", &FP::seed_ask_days, 0, 120),
    islot<FP>("deuda_conflicto_dias", "dias", &FP::debt_conflict_days, 1, 365),
    fslot<FP>("perdon_si", "proporcion", &FP::forgive_yes, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("prestigio_repartir", "prestigio", &FP::share_prestige, 0, 20),
    islot<FP>("prestigio_repartir_corto", "prestigio", &FP::share_prestige_short, 0, 20),
    islot<FP>("prestigio_repartir_tope", "prestigio", &FP::share_prestige_cap, 0, 50),
    islot<FP>("confianza_encargo_no_vuelve", "confianza", &FP::trust_loan_unpaid, 0, 20),
    islot<FP>("confianza_perdon_pedido", "confianza", &FP::trust_forgive, 0, 20),
    islot<FP>("coste_abrir_reserva", "prestigio", &FP::reserve_cost, 0, 50),
    fslot<FP>("consejo_si", "factor", &FP::advice_yes, Fixed::lit(1), Fixed::lit(3)),
    fslot<FP>("consejo_no", "factor", &FP::advice_no, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("reciprocidad_dias", "dias", &FP::refused_days, 0, 3650),
    islot<FP>("espera_pedir_vida_dias", "dias", &FP::life_ask_wait_days, 0, 365),
    fslot<FP>("si_grado1", "proporcion", &FP::yes_grade1, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("si_grado2", "proporcion", &FP::yes_grade2, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("si_con_deuda_vencida", "proporcion", &FP::yes_overdue, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("factor_generosa", "proporcion", &FP::generous_factor, Fixed::lit(0), Fixed::lit(2)),
    fslot<FP>("factor_celosa", "proporcion", &FP::jealous_factor, Fixed::lit(0), Fixed::lit(2)),
    fslot<FP>("no_devuelve_celosa", "proporcion", &FP::jealous_defers, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("plazo_dias", "dias", &FP::loan_term_days, 1, 3650),
    islot<FP>("perdon_anios", "anios", &FP::forgive_years, 0, 20),
    islot<FP>("lazo_ayuda_anios", "anios", &FP::bond_years, 0, 20),
    islot<FP>("parentesco_lazo2", "generaciones", &FP::kin_grade2, 2, 8),
    // E3 (economia.md §17.8): the barter inside the castro.
    islot<FP>("trueque_dia_semana", "dia", &FP::trade_weekday, 0, 6),
    islot<FP>("anios_leche_valor", "anios", &FP::milk_value_years, 0, 10),
    fslot<FP>("factor_simiente", "factor", &FP::seed_factor, Fixed::lit(1), Fixed::lit(5)),
    fslot<FP>("necesidad_rojo", "factor", &FP::need_red, Fixed::lit(0), Fixed::lit(10)),
    fslot<FP>("necesidad_ambar", "factor", &FP::need_amber, Fixed::lit(0), Fixed::lit(10)),
    fslot<FP>("necesidad_verde", "factor", &FP::need_green, Fixed::lit(0), Fixed::lit(10)),
    fslot<FP>("necesidad_sobra", "factor", &FP::need_spare, Fixed::lit(0), Fixed::lit(10)),
    fslot<FP>("ganado_sobra", "proporcion", &FP::herd_spare, Fixed::lit(1), Fixed::lit(5)),
    fslot<FP>("exigencia_base", "factor", &FP::ask_base, Fixed::lit(0.5), Fixed::lit(3)),
    fslot<FP>("exigencia_hambre", "factor", &FP::ask_hunger, Fixed::lit(1), Fixed::lit(3)),
    fslot<FP>("exigencia_generosa", "factor", &FP::ask_generous, Fixed::lit(0.5), Fixed::lit(3)),
    fslot<FP>("exigencia_celosa", "factor", &FP::ask_jealous, Fixed::lit(0.5), Fixed::lit(3)),
    fslot<FP>("exigencia_grado2", "factor", &FP::ask_grade2, Fixed::lit(-1), Fixed::lit(1)),
    fslot<FP>("exigencia_pleito", "factor", &FP::ask_dispute, Fixed::lit(-1), Fixed::lit(1)),
    fslot<FP>("exigencia_vencida", "factor", &FP::ask_overdue, Fixed::lit(-1), Fixed::lit(1)),
    fslot<FP>("exigencia_ruido", "factor", &FP::ask_noise, Fixed::lit(0), Fixed::lit(0.5)),
    islot<FP>("trueque_semanas", "semanas", &FP::trade_weeks, 1, 26),
    islot<FP>("trueque_minimo_dias", "dias", &FP::trade_min_days, 0, 60),
    islot<FP>("trueque_casas", "casas", &FP::trade_houses, 0, 20),
    islot<FP>("trueque_por_semana", "tratos", &FP::trades_per_week, 0, 10),
    fslot<FP>("trueque_suelo_ganado", "proporcion", &FP::trade_herd_floor, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("palabra_paso", "proporcion", &FP::speech_step, Fixed::lit(0), Fixed::lit(0.2)),
    fslot<FP>("palabra_max", "proporcion", &FP::speech_max, Fixed::lit(0), Fixed::lit(0.5)),
    fslot<FP>("ofensa", "proporcion", &FP::trade_offence, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("confianza_ofensa", "confianza", &FP::trade_offence_trust, 0, 20),
    islot<FP>("paciencia_base", "vueltas", &FP::patience_base, 1, 10),
    islot<FP>("paciencia_min", "vueltas", &FP::patience_min, 1, 10),
    islot<FP>("paciencia_max", "vueltas", &FP::patience_max, 1, 10),
    islot<FP>("palabra_paciencia_nivel", "nivel", &FP::speech_patience_level, 0, 10),
    islot<FP>("espera_trueque_vida_dias", "dias", &FP::trade_life_wait_days, 0, 365),
    // E4a (economia.md §18-§19, ADR 0092): what the castro gives out.
    fslot<FP>("aporte_tope", "proporcion", &FP::give_cap, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("encabeza_parte", "factor", &FP::give_leader, Fixed::lit(1), Fixed::lit(2)),
    fslot<FP>("aporte_generosa", "factor", &FP::give_generous, Fixed::lit(0.5), Fixed::lit(2)),
    fslot<FP>("aporte_celosa", "factor", &FP::give_jealous, Fixed::lit(0.5), Fixed::lit(2)),
    fslot<FP>("aporte_algo", "proporcion", &FP::give_some, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("aporte_mucho", "proporcion", &FP::give_much, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("aporte_salida_dias", "dias", &FP::give_departure_days, 1, 30),
    islot<FP>("aporte_escasez_dias", "dias", &FP::give_scarce_days, 0, 120),
    islot<FP>("aporte_carga_kg", "kg", &FP::give_load_kg, 5, 100),
    islot<FP>("aporte_cabezas_portador", "cabezas", &FP::give_small_heads, 1, 20),
    islot<FP>("aporte_portadores_min", "personas", &FP::give_carriers_min, 1, 10),
    islot<FP>("regalo_kcal_persona", "kcal", &FP::gift_kcal_person, 500, 5000),
    islot<FP>("regalo_dias_pequeno", "dias", &FP::gift_days_small, 0, 30),
    islot<FP>("regalo_dias_grande", "dias", &FP::gift_days_big, 0, 60),
    islot<FP>("regalo_recelo_pequeno", "recelo", &FP::gift_distrust_small, 0, 50),
    islot<FP>("regalo_recelo_bueno", "recelo", &FP::gift_distrust_good, 0, 50),
    islot<FP>("regalo_recelo_grande", "recelo", &FP::gift_distrust_big, 0, 50),
    islot<FP>("regalo_recelo_alto", "recelo", &FP::gift_distrust_high, 0, 100),
    fslot<FP>("regalo_vuelta_min", "proporcion", &FP::gift_back_min, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("regalo_vuelta_max", "proporcion", &FP::gift_back_max, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("regalo_vuelta_hambre", "hambre", &FP::gift_back_hunger, 0, 100),
    islot<FP>("regalo_vuelta_dias", "dias", &FP::gift_back_days, 30, 730),
    islot<FP>("regalo_sin_vuelta_recelo", "recelo", &FP::gift_unreturned_distrust, 0, 50),
    islot<FP>("banquete_dias", "dias", &FP::feast_guest_days, 0, 10),
    islot<FP>("banquete_dias_castro", "dias", &FP::feast_castro_days, 0, 10),
    islot<FP>("banquete_convidados_max", "personas", &FP::feast_guests_max, 1, 100),
    fslot<FP>("banquete_factor", "factor", &FP::feast_factor, Fixed::lit(1), Fixed::lit(3)),
    islot<FP>("banquete_parentesco", "parentesco", &FP::feast_kinship, 0, 20),
    islot<FP>("banquete_mes_desde", "mes", &FP::feast_month_from, 1, 12),
    islot<FP>("banquete_mes_hasta", "mes", &FP::feast_month_to, 1, 12),
    fslot<FP>("prestigio_regalo_parte_1", "proporcion", &FP::gift_prestige_share1, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("prestigio_regalo_parte_2", "proporcion", &FP::gift_prestige_share2, Fixed::lit(0), Fixed::lit(1)),
    fslot<FP>("prestigio_regalo_parte_3", "proporcion", &FP::gift_prestige_share3, Fixed::lit(0), Fixed::lit(1)),
    islot<FP>("prestigio_regalo_1", "prestigio", &FP::gift_prestige1, 0, 20),
    islot<FP>("prestigio_regalo_2", "prestigio", &FP::gift_prestige2, 0, 20),
    islot<FP>("prestigio_regalo_3", "prestigio", &FP::gift_prestige3, 0, 20),
    islot<FP>("prestigio_regalo_tope", "prestigio", &FP::gift_prestige_cap, 0, 50),
    islot<FP>("prestigio_regalo_acaparar", "prestigio", &FP::gift_hoard, 0, 20),
};

// Twin of CLIMATE_PARAMETERS in tools/validar_datos.py.
constexpr Slot<CP> kClimateParameters[] = {
    fslot<CP>("p_normal_a_lluvioso", "probabilidad", &CP::p_normal_to_wet, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_lluvioso_sigue", "probabilidad", &CP::p_wet_stays, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_humedo_lluvioso", "probabilidad", &CP::p_wet_event_wet_year, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_humedo_normal", "probabilidad", &CP::p_wet_event_normal_year, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_helada_tardia", "probabilidad", &CP::p_late_frost, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_ola_frio", "probabilidad", &CP::p_cold_spell, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_seco_normal", "probabilidad", &CP::p_dry_normal, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_seco_lluvioso", "probabilidad", &CP::p_dry_wet, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("p_tormenta", "probabilidad", &CP::p_storm, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("parte_parcelas_tormenta", "probabilidad", &CP::storm_house_share, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("ruido_cultivo", "desviacion", &CP::crop_noise, Fixed::lit(0), Fixed::lit(0.5)),
    dslot<CP>("fecha_inicio_anio", &CP::year_start_day),
    fslot<CP>("umbral_escasez", "proporcion", &CP::scarce_threshold, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("umbral_anio_malo", "proporcion", &CP::bad_threshold, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("anio_terrible_prob", "probabilidad", &CP::terrible_prob, Fixed::lit(0), Fixed::lit(0.1)),
    fslot<CP>("persistencia_lluvia", "probabilidad", &CP::rain_persistence, Fixed::lit(0), Fixed::lit(0.95)),
    fslot<CP>("lluvia_anio_lluvioso", "factor", &CP::rain_wet_year, Fixed::lit(0), Fixed::lit(3)),
    fslot<CP>("lluvia_suceso_humedo", "factor", &CP::rain_wet_event, Fixed::lit(0), Fixed::lit(3)),
    fslot<CP>("lluvia_verano_seco", "factor", &CP::rain_dry_summer, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("lluvia_maxima", "probabilidad", &CP::rain_max, Fixed::lit(0), Fixed::lit(0.95)),
    fslot<CP>("orballo_frio", "proporcion", &CP::drizzle_cold, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("temporal_frio", "proporcion", &CP::storm_cold, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("orballo_calido", "proporcion", &CP::drizzle_warm, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("temporal_calido", "proporcion", &CP::storm_warm, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("tramo_orballo", "probabilidad", &CP::period_drizzle, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("tramo_lluvia", "probabilidad", &CP::period_rain, Fixed::lit(0), Fixed::lit(1)),
    fslot<CP>("tramo_temporal", "probabilidad", &CP::period_storm, Fixed::lit(0), Fixed::lit(1)),
};

template <typename Params, std::size_t N>
std::string read_parameter(const json::Value& record, const std::string& id, const std::string& where,
                           const Slot<Params> (&slots)[N], bool (&seen)[N], Params& out) {
    std::size_t slot = N;
    for (std::size_t p = 0; p < N; ++p) {
        if (slots[p].id == id) slot = p;
    }
    if (slot == N) return where + ": unknown parameter";
    if (seen[slot]) return where + ": repeated parameter";
    seen[slot] = true;
    const Slot<Params>& s = slots[slot];
    if (text_of(record.find("unidad")) != s.unit) return where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"";
    const json::Value* value = record.find("valor");
    switch (s.kind) {
        case SlotKind::kDate: {
            const std::int32_t day = parse_date(text_of(value));
            if (day < 0) return where + ": \"valor\" must be a date \"MM-DD\"";
            out.*(s.integer) = day;
            break;
        }
        case SlotKind::kInt: {
            const std::optional<std::int64_t> v = value != nullptr ? value->as_int() : std::nullopt;
            if (!v || *v < s.lo.floor_int() || *v > s.hi.floor_int()) {
                return where + ": \"valor\" must be an integer in its range";
            }
            out.*(s.integer) = static_cast<std::int32_t>(*v);
            break;
        }
        case SlotKind::kFixed: {
            const std::optional<Fixed> v = value != nullptr ? value->as_fixed() : std::nullopt;
            if (!v || *v < s.lo || *v > s.hi) return where + ": \"valor\" must be a number in its range";
            out.*(s.fixed) = *v;
            break;
        }
    }
    return {};
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    const std::optional<Fixed> parsed = value != nullptr ? value->as_fixed() : std::nullopt;
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

constexpr std::string_view kSpeciesIds[kSpecies] = {"vacuno", "ovino", "caprino", "porcino"};
constexpr const std::array<std::string_view, kCrops>& kCropIds = kCropNames;
constexpr std::string_view kEventIds[kEvents] = {"otono_lluvioso",      "ola_de_frio",  "helada_tardia",
                                                 "primavera_lluviosa",  "siega_lluviosa", "verano_seco",
                                                 "fin_verano_lluvioso", "tormenta"};
constexpr char kLetters[kEvents + 1] = "ABCDEFGT";

std::string parse_food(const json::Value& document, FoodData& data) {
    if (text_of(document.find("esquema")) != "comida") return "comida: expected \"esquema\": \"comida\"";
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return "comida: missing \"registros\" array";
    bool seen[std::size(kFoodParameters)] = {};
    bool species_seen[kSpecies] = {};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string id = text_of(record.find("id"));
        const std::string where = "comida: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string type = text_of(record.find("tipo"));
        if (type == "parametro") {
            const std::string error = read_parameter(record, id, where, kFoodParameters, seen, data.params);
            if (!error.empty()) return error;
        } else if (type == "unidad_consumo") {
            ConsumptionBand band;
            const std::optional<std::int64_t> from =
                record.find("desde") != nullptr ? record.find("desde")->as_int() : std::nullopt;
            if (!from || *from < 0 || *from > 120) return where + ": \"desde\" must be an age 0-120";
            band.from_age = static_cast<std::int32_t>(*from);
            if (!fixed_in(record.find("mujer"), Fixed::lit(0.1), Fixed::lit(2), band.woman) ||
                !fixed_in(record.find("hombre"), Fixed::lit(0.1), Fixed::lit(2), band.man)) {
                return where + ": \"mujer\" and \"hombre\" must be units in 0.1-2";
            }
            const std::int32_t expected = data.bands.empty() ? 0 : data.bands.back().from_age + 1;
            if (data.bands.empty() ? band.from_age != 0 : band.from_age < expected) {
                return where + ": the bands must start at 0 and go up";
            }
            data.bands.push_back(band);
        } else if (type == "peso_hambre") {
            HungerWeight w;
            const std::optional<std::int64_t> from =
                record.find("desde") != nullptr ? record.find("desde")->as_int() : std::nullopt;
            if (!from || *from < 0 || *from > 120) return where + ": \"desde\" must be an age 0-120";
            w.from_age = static_cast<std::int32_t>(*from);
            if (!fixed_in(record.find("peso"), Fixed::lit(0), Fixed::lit(5), w.weight)) {
                return where + ": \"peso\" must be a number in 0-5";
            }
            if (data.hunger_weights.empty() ? w.from_age != 0 : w.from_age <= data.hunger_weights.back().from_age) {
                return where + ": the hunger weights must start at 0 and go up";
            }
            data.hunger_weights.push_back(w);
        } else if (type == "especie") {
            std::size_t code = kSpecies;
            for (std::size_t s = 0; s < kSpecies; ++s) {
                if (kSpeciesIds[s] == id) code = s;
            }
            if (code == kSpecies) return where + ": the species are vacuno, ovino, caprino and porcino";
            if (species_seen[code]) return where + ": repeated species";
            species_seen[code] = true;
            SpeciesFood& s = data.species[code];
            if (!fixed_in(record.find("partos_por_cabeza"), Fixed::lit(0), Fixed::lit(20), s.births_per_head) ||
                !fixed_in(record.find("leche_litros_por_parto"), Fixed::lit(0), Fixed::lit(5000),
                          s.milk_litres_per_birth) ||
                !fixed_in(record.find("kcal_por_litro"), Fixed::lit(0), Fixed::lit(3000), s.kcal_per_litre) ||
                !fixed_in(record.find("sacrificio_anual"), Fixed::lit(0), Fixed::lit(1), s.slaughter_share) ||
                !fixed_in(record.find("kg_carne_por_cabeza"), Fixed::lit(0), Fixed::lit(1000), s.meat_kg_per_head) ||
                !fixed_in(record.find("kcal_por_kg_carne"), Fixed::lit(0), Fixed::lit(9000), s.kcal_per_kg_meat) ||
                !fixed_in(record.find("crecimiento_maximo"), Fixed::lit(0), Fixed::lit(1), s.max_growth)) {
                return where + ": every species needs partos_por_cabeza, leche_litros_por_parto, kcal_por_litro, "
                               "sacrificio_anual, kg_carne_por_cabeza, kcal_por_kg_carne and crecimiento_maximo in range";
            }
        } else {
            return where + ": unknown \"tipo\"";
        }
    }
    for (std::size_t p = 0; p < std::size(kFoodParameters); ++p) {
        if (!seen[p]) return "comida: missing parameter \"" + std::string(kFoodParameters[p].id) + "\"";
    }
    for (std::size_t s = 0; s < kSpecies; ++s) {
        if (!species_seen[s]) return "comida: missing species \"" + std::string(kSpeciesIds[s]) + "\"";
    }
    if (data.bands.empty()) return "comida: missing \"unidad_consumo\" records";
    if (data.hunger_weights.empty()) return "comida: missing \"peso_hambre\" records";
    const FoodParams& p = data.params;
    if (p.initial_acorn_weeks_min > p.initial_acorn_weeks_max || p.initial_herd_min > p.initial_herd_max) {
        return "comida: a minimum above its maximum";
    }
    if (!(p.hunger_low_days <= p.hunger_mid_days && p.hunger_mid_days <= p.hunger_long_days)) {
        return "comida: hambre_baja_dias <= hambre_media_dias <= hambre_larga_dias";
    }
    if (!(p.hunger_mortality_low_k <= p.hunger_mortality_mid_k && p.hunger_mortality_mid_k <= p.hunger_mortality_k)) {
        return "comida: mortalidad_hambre_baja_k <= mortalidad_hambre_media_k <= mortalidad_hambre_k";
    }
    if (p.own_ration_min > p.own_ration) return "comida: racion_propia_minima > racion_propia";
    if (!(p.need_spare <= p.need_green && p.need_green <= p.need_amber && p.need_amber <= p.need_red)) {
        return "comida: necesidad_sobra <= necesidad_verde <= necesidad_ambar <= necesidad_rojo";
    }
    if (p.day_milk_from > p.day_milk_to || p.day_shortage_from > p.day_shortage_to) {
        return "comida: a window ends before it starts";
    }
    // E4a (ADR 0092): twins of the pairs of check_food.
    if (p.give_some > p.give_much || p.gift_days_small > p.gift_days_big || p.gift_distrust_small > p.gift_distrust_good ||
        p.gift_distrust_good > p.gift_distrust_big || p.gift_back_min > p.gift_back_max || p.feast_month_from > p.feast_month_to ||
        p.gift_prestige_share1 > p.gift_prestige_share2 || p.gift_prestige_share2 > p.gift_prestige_share3) {
        return "comida: a low value of the E4 above its high one";
    }
    return {};
}

// The square root of a Fixed in [0, 1] (load time only: bisection on the raw value).
Fixed fixed_sqrt(Fixed x) {
    if (x <= Fixed::zero()) return Fixed::zero();
    std::int64_t lo = 0;
    std::int64_t hi = Fixed::one().raw() + 1;
    while (hi - lo > 1) {
        const std::int64_t mid = lo + (hi - lo) / 2;
        const Fixed m = Fixed::from_raw(mid);
        if (m * m <= x) lo = mid;
        else hi = mid;
    }
    return Fixed::from_raw(lo);
}

std::string parse_climate(const json::Value& document, FoodData& data) {
    if (text_of(document.find("esquema")) != "clima") return "clima: expected \"esquema\": \"clima\"";
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return "clima: missing \"registros\" array";
    bool seen[std::size(kClimateParameters)] = {};
    bool event_seen[kEvents] = {};
    bool crop_seen[kCrops] = {};
    bool month_seen[12] = {};
    bool looks_seen = false;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string id = text_of(record.find("id"));
        const std::string where = "clima: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string type = text_of(record.find("tipo"));
        if (type == "parametro") {
            const std::string error = read_parameter(record, id, where, kClimateParameters, seen, data.climate);
            if (!error.empty()) return error;
        } else if (type == "suceso") {
            std::size_t code = kEvents;
            for (std::size_t e = 0; e < kEvents; ++e) {
                if (kEventIds[e] == id) code = e;
            }
            const json::Value* c = record.find("codigo");
            if (code == kEvents || c == nullptr || c->as_int() != std::optional<std::int64_t>(code)) {
                return where + ": unknown event or wrong \"codigo\"";
            }
            if (event_seen[code]) return where + ": repeated event";
            event_seen[code] = true;
            WeatherEventDef& def = data.events[code];
            def.id = id;
            def.letter = kLetters[code];
            if (text_of(record.find("letra")) != std::string(1, def.letter)) return where + ": wrong \"letra\"";
            def.day = parse_date(text_of(record.find("fecha")));
            if (def.day < 0) return where + ": \"fecha\" must be \"MM-DD\"";
            const json::Value* wet = record.find("humedo");
            const std::optional<bool> w = wet != nullptr ? wet->as_bool() : std::nullopt;
            if (!w) return where + ": \"humedo\" must be true or false";
            def.wet = *w;
            if (const json::Value* months = record.find("meses_lluvia"); months != nullptr) {
                if (!months->is_array() || months->size() == 0) return where + ": \"meses_lluvia\" must be a list of months";
                for (const json::Value& m : months->items()) {
                    const std::optional<std::int64_t> month = m.as_int();
                    if (!month || *month < 1 || *month > 12) return where + ": \"meses_lluvia\" must hold months 1-12";
                    def.rain_months = static_cast<std::uint16_t>(def.rain_months | (1U << (*month - 1)));
                }
            }
        } else if (type == "dia_mes") {
            const std::optional<std::int64_t> month = record.find("mes") != nullptr ? record.find("mes")->as_int() : std::nullopt;
            if (!month || *month < 1 || *month > 12) return where + ": \"mes\" must be 1-12";
            const auto m = static_cast<std::size_t>(*month - 1);
            if (month_seen[m]) return where + ": repeated month";
            month_seen[m] = true;
            DayClimate& d = data.day_climate[m];
            const Fixed days = Fixed::from_int(31);
            if (!fixed_in(record.find("dias_lluvia"), Fixed::zero(), days, d.rain_days) ||
                !fixed_in(record.find("dias_helada"), Fixed::zero(), days, d.frost_days) ||
                !fixed_in(record.find("dias_calor"), Fixed::zero(), days, d.heat_days)) {
                return where + ": \"dias_lluvia\", \"dias_helada\" and \"dias_calor\" must be in 0..31";
            }
            // The wind of the day (M1b of the mountain, ADR 0075): the chance of a windy day.
            if (!fixed_in(record.find("viento"), Fixed::zero(), Fixed::one(), d.wind)) {
                return where + ": \"viento\" must be in 0..1";
            }
        } else if (type == "miradas") {
            // P1194: the looks at the field (one record, prevision_miradas).
            if (id != "prevision_miradas" || looks_seen) return where + ": one \"miradas\" record, prevision_miradas";
            looks_seen = true;
            const json::Value* days = record.find("dias");
            const json::Value* weights = record.find("peso");
            if (days == nullptr || !days->is_array() || days->size() != 3 || weights == nullptr || !weights->is_array() ||
                weights->size() != 3) {
                return where + ": \"dias\" and \"peso\" must be lists of three";
            }
            Fixed sum;
            for (std::size_t k = 0; k < 3; ++k) {
                const std::optional<std::int64_t> d = days->items()[k].as_int();
                if (!d || *d < 1 || *d > 300 || (k > 0 && *d >= data.climate.look_days[k - 1])) {
                    return where + ": \"dias\" must be 1-300 and decreasing";
                }
                data.climate.look_days[k] = static_cast<std::int32_t>(*d);
                if (!fixed_in(&weights->items()[k], Fixed::zero(), Fixed::one(), data.climate.look_weight[k])) {
                    return where + ": \"peso\" must be in 0..1";
                }
                sum += data.climate.look_weight[k];
            }
            if (sum > Fixed::one()) return where + ": the \"peso\" must not pass 1";
        } else if (type == "respuesta") {
            const std::string crop = text_of(record.find("cultivo"));
            std::size_t code = kCrops;
            for (std::size_t c = 0; c < kCrops; ++c) {
                if (kCropIds[c] == crop) code = c;
            }
            if (code == kCrops) return where + ": \"cultivo\" must be espelta, cebada, mijo, panizo or haba";
            if (crop_seen[code]) return where + ": repeated crop";
            crop_seen[code] = true;
            const json::Value* m = record.find("multiplicadores");
            if (m == nullptr || !m->is_object()) return where + ": missing \"multiplicadores\"";
            for (std::size_t e = 0; e < kEvents; ++e) {
                if (!fixed_in(m->find(std::string_view(&kLetters[e], 1)), Fixed::lit(0), Fixed::lit(1),
                              data.response[code][e])) {
                    return where + ": every letter A-G and T needs a multiplier in 0..1";
                }
            }
        } else {
            return where + ": unknown \"tipo\"";
        }
    }
    for (std::size_t p = 0; p < std::size(kClimateParameters); ++p) {
        if (!seen[p]) return "clima: missing parameter \"" + std::string(kClimateParameters[p].id) + "\"";
    }
    for (std::size_t e = 0; e < kEvents; ++e) {
        if (!event_seen[e]) return "clima: missing event \"" + std::string(kEventIds[e]) + "\"";
    }
    for (std::size_t c = 0; c < kCrops; ++c) {
        if (!crop_seen[c]) return "clima: missing response of \"" + std::string(kCropIds[c]) + "\"";
    }
    for (std::size_t m = 0; m < 12; ++m) {
        if (!month_seen[m]) return "clima: missing \"dia_mes\" of month " + std::to_string(m + 1);
    }
    if (!looks_seen) return "clima: missing \"prevision_miradas\"";
    {
        // The share of the variance of each part and of what is left after k looks.
        ClimateParams& c = data.climate;
        Fixed rest = Fixed::one();
        for (std::size_t k = 0; k < 3; ++k) rest -= c.look_weight[k];
        const std::array<Fixed, 4> share = {c.look_weight[0], c.look_weight[1], c.look_weight[2], rest};
        Fixed left = Fixed::one();
        for (std::size_t k = 0; k < 4; ++k) {
            c.look_sd[k] = fixed_sqrt(share[k]);
            c.rest_sd[k] = fixed_sqrt(left);
            left -= share[k];
        }
    }
    if (data.climate.drizzle_cold + data.climate.storm_cold > Fixed::one() ||
        data.climate.drizzle_warm + data.climate.storm_warm > Fixed::one()) {
        return "clima: orballo + temporal must not pass 1";
    }
    if (data.climate.bad_threshold > data.climate.scarce_threshold) return "clima: umbral_anio_malo > umbral_escasez";
    return {};
}

}  // namespace

Fixed FoodData::units_for(std::int64_t age_years, Sex sex) const noexcept {
    Fixed units = Fixed::one();
    for (const ConsumptionBand& band : bands) {
        if (age_years >= band.from_age) units = sex == Sex::Female ? band.woman : band.man;
    }
    return units;
}

Fixed FoodData::hunger_weight(std::int64_t age_years) const noexcept {
    Fixed weight = Fixed::zero();
    for (const HungerWeight& w : hunger_weights) {
        if (age_years >= w.from_age) weight = w.weight;
    }
    return weight;
}

Fixed FoodData::seed_kg_per_ha() const noexcept {
    return economy.yield_per_seed.value > Fixed::zero() ? economy.yield_per_hectare.value / economy.yield_per_seed.value
                                                        : Fixed::zero();
}

Fixed FoodData::seed_kg_per_ha(std::size_t crop) const noexcept {
    return crop < kCrops && seed_dose[crop] > Fixed::zero() ? seed_dose[crop] : seed_kg_per_ha();
}

std::string seed_doses_from_json(const json::Value& crops, FoodData& data) {
    if (text_of(crops.find("esquema")) != "cultivo") return "cultivos: expected \"esquema\": \"cultivo\"";
    const json::Value* records = crops.find("registros");
    if (records == nullptr || !records->is_array()) return "cultivos: missing \"registros\" array";
    static constexpr const std::array<std::string_view, kCrops>& kIds = kCropNames;
    std::array<Fixed, kCrops> dose{};
    dose.fill(data.seed_kg_per_ha());
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const json::Value* d = r.find("simiente_kg_ha");
        if (d == nullptr) continue;
        const std::string id = text_of(r.find("id"));
        const std::string where = "cultivos[" + std::to_string(i) + "] (" + id + ")";
        std::size_t crop = kCrops;
        for (std::size_t c = 0; c < kCrops; ++c) {
            if (kIds[c] == id) crop = c;
        }
        if (crop == kCrops) return where + ": \"simiente_kg_ha\" only for the crops of the food";
        const json::Value* value = d->find("valor");
        const std::optional<Fixed> v = value != nullptr ? value->as_fixed() : std::nullopt;
        if (!v || *v <= Fixed::zero() || *v > Fixed::from_int(1000)) return where + ": \"simiente_kg_ha.valor\" must be in (0, 1000]";
        const json::Value* range = d->find("rango");
        if (range == nullptr || !range->is_array() || range->size() != 2) return where + ": \"simiente_kg_ha.rango\" must be [lo, hi]";
        const std::optional<Fixed> lo = range->items()[0].as_fixed();
        const std::optional<Fixed> hi = range->items()[1].as_fixed();
        if (!lo || !hi || *lo > *v || *v > *hi || *lo <= Fixed::zero()) return where + ": \"simiente_kg_ha.rango\" must hold the value";
        dose[crop] = *v;
    }
    data.seed_dose = dose;
    return {};
}

FoodLoadResult food_from_json(const json::Value& food, const json::Value& climate, const EconomyParams& economy) {
    FoodData data;
    data.economy = economy;
    std::string error = parse_food(food, data);
    if (error.empty()) error = parse_climate(climate, data);
    if (!error.empty()) return fail(error);
    // The common 1:5 for every crop until cultivos.json says otherwise (E2s);
    // kept here so that the dose is never a division in a daily loop.
    data.seed_dose.fill(data.seed_kg_per_ha());
    FoodLoadResult result;
    result.data = std::move(data);
    return result;
}

FoodLoadResult load_food(const std::string& data_dir) {
    const EconomyLoadResult economy = load_economy(data_dir + "/economia.json");
    if (!economy) return fail(economy.error);
    const json::ParseResult food = json::parse_file(data_dir + "/comida.json");
    if (!food) return fail("comida.json: " + food.error.message);
    const json::ParseResult climate = json::parse_file(data_dir + "/clima.json");
    if (!climate) return fail("clima.json: " + climate.error.message);
    FoodLoadResult result = food_from_json(*food.value, *climate.value, *economy.params);
    if (!result) return result;
    const json::ParseResult crops = json::parse_file(data_dir + "/cultivos.json");
    if (!crops) return fail("cultivos.json: " + crops.error.message);
    if (const std::string error = seed_doses_from_json(*crops.value, *result.data); !error.empty()) return fail(error);
    return result;
}

std::int64_t HouseFood::weeks_x10() const noexcept {
    const std::int64_t weekly = need_day * 7;
    if (weekly <= 0) return 0;
    return (food + acorns + reserve) * 10 / weekly;
}

// ---------------------------------------------------------------- system

namespace {

// Stream ids: never renumber, it would change every saved world.
constexpr std::uint64_t kFoodStreamTag = 0x464F4F44ULL << 32;  // "FOOD"
constexpr std::uint64_t kPurposeWeather = 1;   // (year, attempt)
constexpr std::uint64_t kPurposeStorm = 2;     // (settlement, year)
constexpr std::uint64_t kPurposeStormHouse = 3;  // (house, year)
constexpr std::uint64_t kPurposeNoise = 4;     // (house, year * kCrops + crop)
constexpr std::uint64_t kPurposeInitial = 5;   // (house, 0)
constexpr std::uint64_t kPurposeHunger = 6;    // (person, day)
constexpr std::uint64_t kPurposeTerrible = 7;  // (year, 0): P1856, the cold and rainy year

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kFoodStreamTag | purpose), a), b);
}

constexpr std::int64_t kM2PerHa = 10000;

// floor(value * f) for non-negative values, without overflow while the result fits:
// the whole part of f multiplies directly; the fraction goes in two halves.
std::int64_t mul(std::int64_t value, Fixed f) {
    if (value <= 0 || f <= Fixed::zero()) return 0;
    const std::int64_t whole = f.floor_int();
    const std::int64_t frac = f.raw() - (whole << Fixed::kFracBits);  // < 2^32
    const std::int64_t hi = value >> 20;
    const std::int64_t lo = value & ((std::int64_t{1} << 20) - 1);
    // value * frac / 2^32 = hi * frac / 2^12 + lo * frac / 2^32.
    return value * whole + ((hi * frac) >> 12) + ((lo * frac) >> 32);
}

std::int64_t days_until(std::int32_t from_doy, std::int32_t to_doy) {
    return (static_cast<std::int64_t>(to_doy) - from_doy + kDaysPerYear) % kDaysPerYear;
}

bool in_window(std::int32_t doy, std::int32_t from, std::int32_t to) { return doy >= from && doy <= to; }

// Whether `heads_raw` (Fixed raw) for `units_x100` consumption units (x100)
// is below `threshold` of `level_raw` heads per unit (P694). Never with an
// unknown level.
bool below_level(std::int64_t heads_raw, std::int64_t units_x100, std::int64_t level_raw, Fixed threshold) {
    if (level_raw <= 0 || units_x100 <= 0) return false;
    return heads_raw * 100 < mul(level_raw * units_x100, threshold);
}

bool above_level(std::int64_t heads_raw, std::int64_t units_x100, std::int64_t level_raw, Fixed threshold) {
    if (level_raw <= 0 || units_x100 <= 0) return false;
    return heads_raw * 100 > mul(level_raw * units_x100, threshold);
}

// Whole heads of a Fixed raw count, rounded (for the reports of the events).
std::int64_t whole_heads(std::int64_t raw) { return (raw + (std::int64_t{1} << (Fixed::kFracBits - 1))) >> Fixed::kFracBits; }

// P704, P708: what the castro decides at a slaughter day from its heads and
// consumption units (one definition for the slaughter and herd_view). `rate`
// is the base rate of a house that did not go short, before the norm 109.
struct CastroHerdPlan {
    std::uint8_t below = 0;
    std::uint8_t above = 0;
    std::array<Fixed, kSpecies> rate{};
};

CastroHerdPlan plan_castro_herd(const FoodData& data, const std::array<std::int64_t, kSpecies>& castro_heads,
                                std::int64_t castro_units, const std::array<std::int64_t, kSpecies>& level) {
    const FoodParams& p = data.params;
    CastroHerdPlan plan;
    for (std::size_t k = 0; k < kSpecies; ++k) {
        const SpeciesFood& sp = data.species[k];
        const auto bit = static_cast<std::uint8_t>(1U << k);
        const Fixed keep = Fixed::one() - sp.slaughter_share;
        plan.rate[k] = sp.slaughter_share;
        if (below_level(castro_heads[k], castro_units, level[k], p.rebuild_threshold)) {
            plan.below = static_cast<std::uint8_t>(plan.below | bit);
            // P708: up to the level and no further: the greater of the rate
            // that grows crecimiento_maximo, 1 - (1 + g)(1 - s), and the one
            // that leaves the castro at 100 % of its level after the births,
            // 1 - (level / heads)(1 - s).
            Fixed rate = Fixed::one() - (Fixed::one() + sp.max_growth) * keep;
            if (castro_heads[k] > 0) {
                const std::int64_t at_level = level[k] * castro_units / 100;
                rate = std::max(rate, Fixed::one() - Fixed::ratio(at_level, castro_heads[k]) * keep);
            }
            plan.rate[k] = rate;
        } else if (above_level(castro_heads[k], castro_units, level[k], p.surplus_threshold)) {
            // 1 - (top / heads)(1 - s): what leaves the castro at the top after the selection.
            const std::int64_t top = mul(level[k] * castro_units, p.surplus_threshold) / 100;
            plan.rate[k] = Fixed::one() - Fixed::ratio(top, castro_heads[k]) * keep;
            plan.above = static_cast<std::uint8_t>(plan.above | bit);
        }
    }
    return plan;
}

// The rate a house slaughters: the base plus the norm 109, in [0, 1].
Fixed with_norm109(Fixed base, std::int64_t norm109) {
    return std::clamp(base + Fixed::ratio(norm109, 100), Fixed::zero(), Fixed::one());
}

// P692: kin inherit up to this many generations summed to the common
// ancestor (first cousins, great-aunts, grand-nephews).
constexpr int kMaxInheritanceGenerations = 4;

// Cattle x3, the rest x1 (P692: "cabezas por boca").
std::int64_t weighted_heads(const std::array<std::int64_t, kSpecies>& heads) {
    return 3 * heads[kCattle] + heads[kSheep] + heads[kGoat] + heads[kPig];
}

Fixed default_mix(const AssemblySystem* assembly, std::uint32_t kind, std::size_t param, std::int64_t fallback) {
    const Proposal* proposal = assembly != nullptr ? assembly->data().find(kind) : nullptr;
    if (proposal == nullptr || proposal->options.empty()) return Fixed::ratio(fallback, 100);
    const ProposalOption& option = proposal->options[proposal->default_option];
    return Fixed::ratio(option.has_params ? option.params[param] : fallback, 100);
}

}  // namespace

std::int64_t food_classes::mul_div(std::int64_t a, std::int64_t b, std::int64_t c) noexcept {
    if (a <= 0 || b <= 0 || c <= 0) return 0;
    const auto ua = static_cast<std::uint64_t>(a);
    const auto ub = static_cast<std::uint64_t>(b);
    const auto uc = static_cast<std::uint64_t>(c);
    // The usual case: amounts of a house fit in 31 bits.
    if (ua < (std::uint64_t{1} << 31) && ub < (std::uint64_t{1} << 32)) return static_cast<std::int64_t>(ua * ub / uc);
    // Any product that fits in 64 bits: the same quotient without the long division.
    if (ua <= UINT64_MAX / ub) {
        const std::uint64_t q = ua * ub / uc;
        return q > static_cast<std::uint64_t>(INT64_MAX) ? INT64_MAX : static_cast<std::int64_t>(q);
    }
    // 64 x 64 -> 128 bits, then a long division by c (rare: big or corrupt amounts).
    const std::uint64_t a_lo = ua & 0xFFFFFFFFU, a_hi = ua >> 32, b_lo = ub & 0xFFFFFFFFU, b_hi = ub >> 32;
    const std::uint64_t ll = a_lo * b_lo, lh = a_lo * b_hi, hl = a_hi * b_lo, hh = a_hi * b_hi;
    const std::uint64_t mid = (ll >> 32) + (lh & 0xFFFFFFFFU) + (hl & 0xFFFFFFFFU);
    std::uint64_t hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    std::uint64_t lo = (mid << 32) | (ll & 0xFFFFFFFFU);
    if (hi >= uc) return INT64_MAX;  // the quotient would not fit
    std::uint64_t q = 0;
    for (int i = 0; i < 64; ++i) {
        const bool carry = (hi >> 63) != 0;
        hi = (hi << 1) | (lo >> 63);
        lo <<= 1;
        q <<= 1;
        if (carry || hi >= uc) {
            hi -= uc;
            q |= 1U;
        }
    }
    return q > static_cast<std::uint64_t>(INT64_MAX) ? INT64_MAX : static_cast<std::int64_t>(q);
}

std::int64_t food_classes::total(const Classes& classes) noexcept {
    std::int64_t sum = 0;
    for (const std::int64_t v : classes) sum += v;
    return sum;
}

std::int64_t food_classes::take_share(Classes& classes, std::int64_t amount, std::uint8_t mask, Classes* out) noexcept {
    std::int64_t have = 0;
    for (std::size_t c = 0; c < kClasses; ++c) {
        if (((static_cast<unsigned>(mask) >> c) & 1U) != 0 && classes[c] > 0) have += classes[c];
    }
    amount = std::min(amount, have);
    if (amount <= 0) return 0;
    Classes taken{};
    std::int64_t given = 0;
    for (std::size_t c = 0; c < kClasses; ++c) {
        if (((static_cast<unsigned>(mask) >> c) & 1U) == 0 || classes[c] <= 0) continue;
        taken[c] = mul_div(amount, classes[c], have);
        given += taken[c];
    }
    for (std::size_t c = 0; c < kClasses && given < amount; ++c) {
        if (((static_cast<unsigned>(mask) >> c) & 1U) == 0 || classes[c] <= 0) continue;
        const std::int64_t more = std::min(amount - given, classes[c] - taken[c]);
        taken[c] += more;
        given += more;
    }
    for (std::size_t c = 0; c < kClasses; ++c) {
        classes[c] -= taken[c];
        if (out != nullptr) (*out)[c] += taken[c];
    }
    return given;
}

std::int64_t food_classes::take_eat(Classes& classes, std::int64_t amount, std::size_t first, Classes* out) noexcept {
    std::int64_t taken = 0;
    const auto from = [&](std::size_t c) {
        const std::int64_t t = std::clamp<std::int64_t>(amount - taken, 0, std::max<std::int64_t>(0, classes[c]));
        classes[c] -= t;
        if (out != nullptr) (*out)[c] += t;
        taken += t;
    };
    if (first < kClasses) from(first);
    for (const std::size_t c : kEatFirst) from(c);
    if (taken < amount) taken += take_share(classes, amount - taken, kStoreMask, out);
    return taken;
}

std::int64_t food_classes::take_give(Classes& classes, std::int64_t amount, Classes* out) noexcept {
    std::int64_t taken = take_share(classes, amount, kStoreMask, out);
    if (taken < amount) taken += take_eat(classes, amount - taken, kClasses, out);
    return taken;
}

void food_classes::add_mix(Classes& classes, std::int64_t amount, const Classes& mix, std::size_t fallback) noexcept {
    if (amount <= 0) return;
    const std::int64_t weight = total(mix);
    if (weight <= 0) {
        classes[fallback] += amount;
        return;
    }
    std::int64_t given = 0;
    std::size_t lowest = kClasses;
    for (std::size_t c = 0; c < kClasses; ++c) {
        if (mix[c] <= 0) continue;
        if (lowest == kClasses) lowest = c;
        const std::int64_t part = mul_div(amount, mix[c], weight);
        classes[c] += part;
        given += part;
    }
    classes[lowest] += amount - given;
}

FoodSystem::FoodSystem(FoodData data, const AgendaSystem* agenda, DemographySystem* demography,
                       const AssemblySystem* assembly)
    : data_(std::move(data)), agenda_(agenda), demography_(demography), assembly_(assembly) {}

food_classes::Classes FoodSystem::founding_mix() const {
    const FoodParams& p = data_.params;
    const Fixed spelt = default_mix(assembly_, order_kind::kWinterSowing, 1, 60);
    const Fixed millets = default_mix(assembly_, order_kind::kSpringSowing, 0, 76);
    const Fixed beans = default_mix(assembly_, order_kind::kSpringSowing, 1, 24);
    // One yield for every crop (economia.json): the area is the weight.
    std::array<Fixed, kClasses> w{};
    w[kSpelt] = p.winter_area_per_person * spelt;
    w[kBarley] = p.winter_area_per_person * (Fixed::one() - spelt);
    w[kMillet] = p.spring_area_per_person * millets * p.millet_share;
    w[kFoxtail] = p.spring_area_per_person * millets * (Fixed::one() - p.millet_share);
    // P1197: the beans with their whole part (P1088 halved them while they
    // were eaten before the grain).
    w[kBean] = p.spring_area_per_person * beans;
    Fixed sum;
    for (const Fixed v : w) sum += v;
    food_classes::Classes mix{};
    if (sum <= Fixed::zero()) {
        mix[kSpelt] = 1'000'000;
        return mix;
    }
    for (std::size_t c = 0; c < kClasses; ++c) mix[c] = mul(1'000'000, w[c] / sum);
    return mix;
}

bool FoodSystem::executes(std::uint32_t kind) noexcept {
    switch (kind) {
        case order_kind::kSpringSowing:
        case order_kind::kRationing:
        case order_kind::kHarvestEffort:
        case order_kind::kHarvestStore:
        case order_kind::kWinterSowing:
        case order_kind::kAcornStore:
        case order_kind::kWinteringStock:
        case order_kind::kSolsticeFeast:
            return true;
        default:
            return false;
    }
}

bool FoodSystem::enabled_for(SettlementId settlement) const noexcept {
    for (const CastroFood& c : settlements_) {
        if (c.id == settlement) return true;
    }
    return false;
}

const FoodLedger* FoodSystem::ledger(SettlementId settlement) const noexcept {
    for (const CastroFood& c : settlements_) {
        if (c.id == settlement) return &c.ledger;
    }
    return nullptr;
}

const HerdLedger* FoodSystem::herd_ledger(SettlementId settlement) const noexcept {
    for (const CastroFood& c : settlements_) {
        if (c.id == settlement) return &c.herd;
    }
    return nullptr;
}

std::array<Fixed, kSpecies> FoodSystem::herd_level(SettlementId settlement) const noexcept {
    std::array<Fixed, kSpecies> out{};
    for (const CastroFood& c : settlements_) {
        if (c.id != settlement) continue;
        for (std::size_t k = 0; k < kSpecies; ++k) out[k] = Fixed::from_raw(c.level[k]);
    }
    return out;
}

void FoodSystem::scale_herds_for_test(const World& world, SettlementId settlement, Fixed factor) {
    if (!enabled_for(settlement)) return;
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement || id > shares_.size()) continue;
        for (std::int64_t& h : shares_[id - 1].heads) h = mul(h, factor);
    }
}

std::int64_t FoodSystem::unit_kcal(SettlementId settlement) const noexcept {
    for (const CastroFood& c : settlements_) {
        if (c.id == settlement) return c.unit_kcal;
    }
    return 0;
}

FoodSystem::Share& FoodSystem::share(PersonId id) {
    if (shares_.size() < id) shares_.resize(id);
    return shares_[id - 1];
}

void FoodSystem::put_classes(std::span<const PersonId> members, const food_classes::Classes& whole) {
    std::vector<std::int64_t> parts(members.size());
    for (std::size_t i = 0; i < members.size(); ++i) parts[i] = share(members[i]).food;
    food_classes::split(whole, parts, [&](std::size_t i, const food_classes::Classes& part) { share(members[i]).classes = part; });
}

std::int32_t FoodSystem::hunger_of(PersonId id) const noexcept {
    return id >= 1 && id <= shares_.size() ? shares_[id - 1].hunger : 0;
}

Fixed FoodSystem::work_factor(PersonId id) const noexcept {
    if (id < 1 || id > shares_.size()) return Fixed::one();
    const Share& s = shares_[id - 1];
    const FoodParams& p = data_.params;
    if (s.hunger >= p.hunger_mid_days) return p.work_hunger_mid;
    if (s.hunger >= p.hunger_low_days) return p.work_hunger_low;
    if (Fixed::ratio(s.ration_pct, 100) <= p.short_ration) return p.work_short_ration;
    return Fixed::one();
}

std::uint8_t FoodSystem::ate_pct(PersonId id) const noexcept {
    return id >= 1 && id <= ate_.size() ? ate_[id - 1] : 100;
}

std::optional<std::array<std::int64_t, 3>> FoodSystem::norm_in_force(std::uint32_t kind, SettlementId settlement,
                                                                     std::int64_t day) const {
    const Norm n = norm(kind, settlement, day);
    if (!n.found) return std::nullopt;
    return n.params;
}

FoodSystem::Norm FoodSystem::norm(std::uint32_t kind, SettlementId settlement, std::int64_t day) const {
    Norm best;
    std::int64_t best_day = INT64_MIN;
    const auto consider = [&](std::int64_t when, const std::array<std::int64_t, 3>& params) {
        if (when > day || day - when >= kDaysPerYear || when < best_day) return;
        best_day = when;
        best.found = true;
        best.day = when;
        best.params = params;
    };
    if (assembly_ != nullptr) {
        for (const AssemblyDecision& d : assembly_->decisions()) {
            if (d.kind != kind || d.settlement != settlement) continue;
            if (d.outcome != assembly_outcome::kPassed && d.outcome != assembly_outcome::kReduced) continue;
            consider(d.day, d.approved);
        }
    }
    for (const ForcedNorm& f : forced_) {
        if (f.kind == kind && f.settlement == settlement) consider(f.day, f.params);
    }
    if (best.found) return best;
    // What the houses do without the player: the default option.
    const Proposal* proposal = assembly_ != nullptr ? assembly_->data().find(kind) : nullptr;
    if (proposal != nullptr && !proposal->options.empty()) {
        const ProposalOption& option = proposal->options[proposal->default_option];
        if (option.has_params) {
            best.found = true;
            best.day = INT64_MIN / 2;
            best.params = option.params;
        }
    }
    return best;
}

FoodSystem::NormEnd FoodSystem::norm_end(const World& world, std::uint32_t kind, SettlementId settlement, std::int64_t day,
                                         const std::array<std::int64_t, 3>& approved) const {
    NormEnd end;
    if (kind == order_kind::kGiveOut && outside_) {  // E4a: it is carried out the day it goes out
        end.day = give_out_day(day);
        end.why = 3;
        return end;
    }
    if (!executes(kind)) return end;
    const auto sooner = [&](std::int64_t when, std::uint8_t why) {
        if (when < end.day) {
            end.day = when;
            end.why = why;
        }
    };
    sooner(day + kDaysPerYear, 2);  // norm(): a decision counts a year
    if (assembly_ != nullptr) {
        for (const AssemblyDecision& d : assembly_->decisions()) {
            if (d.kind != kind || d.settlement != settlement || d.day <= day) continue;
            if (d.outcome == assembly_outcome::kPassed || d.outcome == assembly_outcome::kReduced) sooner(d.day, 1);
        }
    }
    for (const ForcedNorm& f : forced_) {
        if (f.kind == kind && f.settlement == settlement && f.day > day) sooner(f.day, 1);
    }
    if (kind == order_kind::kRationing) {  // as on_day: its days, or until the first winter harvest
        const std::int32_t vote_doy = date_from_days(world.config().start_year, day).day_of_year;
        std::int64_t until = approved[2] > 0 ? day + approved[2] : day + days_until(vote_doy, data_.params.day_harvest_winter);
        if (until == day) until += kDaysPerYear;
        sooner(until, 3);
    }
    return end;
}

OrderResult FoodSystem::on_order(World& world, const Order& order) {
    if (order_kind::is_economy(order.kind)) return economy_order(world, order);
    if (order.kind == order_kind::kPersonMeal) {
        const std::span<const Person> all = world.people().all();
        if (order.target == kNobody || order.target > all.size() || all[order.target - 1].is_dead() ||
            !enabled_for(all[order.target - 1].home)) {
            return OrderResult::rejected(order_reason::kInvalidTarget);
        }
        const std::int64_t meal = order.params[0];
        const std::int64_t pct = order.params[1];
        if ((meal != 0 && meal != 1) || (pct != 0 && pct != 50 && pct != 100) || order.params[2] != 0 ||
            order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        if (meals_day_ != world.days_elapsed()) {
            meals_.clear();
            meals_day_ = world.days_elapsed();
        }
        std::erase_if(meals_, [&](const PersonMeal& m) { return m.id == order.target && m.meal == meal; });
        meals_.push_back(PersonMeal{order.target, static_cast<std::uint8_t>(meal), static_cast<std::uint8_t>(pct)});
        return OrderResult::applied();
    }
    if (order.kind != kTestFoodNorm) return OrderResult::not_mine();
    const auto kind = static_cast<std::uint32_t>(order.params[0]);
    if (!executes(kind) || !enabled_for(order.target)) return OrderResult::rejected(order_reason::kInvalidParams);
    for (std::size_t i = 1; i < 4; ++i) {
        if (order.params[i] < -1000 || order.params[i] > 1000) return OrderResult::rejected(order_reason::kInvalidParams);
    }
    ForcedNorm f;
    f.day = world.days_elapsed();
    f.settlement = order.target;
    f.kind = kind;
    f.params = {order.params[1], order.params[2], order.params[3]};
    forced_.push_back(f);
    return OrderResult::applied();
}

void FoodSystem::draw_year(World& world, std::int32_t year) {
    const ClimateParams& c = data_.climate;
    const Fixed stationary = c.p_normal_to_wet / (Fixed::one() - c.p_wet_stays + c.p_normal_to_wet);
    const Fixed prev = has_weather_ ? (weather_.wet ? c.p_wet_stays : c.p_normal_to_wet) : stationary;
    // Weights of the default mix (P105: the joint harvest of a year without events = 1).
    std::array<Fixed, kCrops> weight{};
    const Fixed spelt = default_mix(assembly_, order_kind::kWinterSowing, 1, 60);
    const Fixed millets = default_mix(assembly_, order_kind::kSpringSowing, 0, 76);
    const Fixed beans = default_mix(assembly_, order_kind::kSpringSowing, 1, 24);
    const FoodParams& p = data_.params;
    weight[kSpelt] = p.winter_area_per_person * spelt;
    weight[kBarley] = p.winter_area_per_person * (Fixed::one() - spelt);
    weight[kMillet] = p.spring_area_per_person * millets * p.millet_share;
    weight[kFoxtail] = p.spring_area_per_person * millets * (Fixed::one() - p.millet_share);
    weight[kBean] = p.spring_area_per_person * beans;
    Fixed total;
    for (const Fixed w : weight) total += w;

    // P1856 (0016 §2): a rare cold and rainy year, drawn apart (its own stream, so that no other
    // year changes), by the way of the forced year: late frost and rain in the harvest, under
    // umbral_anio_malo. Never on a year a test forces.
    const bool terrible = forced_year_ == kAnyYear && forced_events_ == 0 && terrible_draw(world, year);
    const std::uint32_t terrible_events = terrible ? (1U << kLateFrost) | (1U << kHarvestRain) : 0U;
    const std::uint8_t wanted = terrible ? kBadYear : forced_year_;
    YearWeather w;
    for (std::uint32_t attempt = 0; attempt < 4096; ++attempt) {
        Rng rng = world.stream(stream_key(kPurposeWeather, static_cast<std::uint64_t>(static_cast<std::int64_t>(year)),
                                          attempt));
        w = YearWeather{};
        w.year = year;
        w.wet = rng.chance(prev);
        const Fixed wet_event = w.wet ? c.p_wet_event_wet_year : c.p_wet_event_normal_year;
        const auto set = [&](std::size_t e, Fixed chance) {
            if (rng.chance(chance)) w.events |= 1U << e;
        };
        set(kAutumnRain, wet_event);
        set(kColdSpell, c.p_cold_spell);
        set(kLateFrost, c.p_late_frost);
        set(kSpringRain, wet_event);
        set(kHarvestRain, wet_event);
        set(kDrySummer, w.wet ? c.p_dry_wet : c.p_dry_normal);
        set(kLateRain, wet_event);
        w.events |= (forced_events_ | terrible_events) & ~(1U << kStorm);
        Fixed joint;
        for (std::size_t crop = 0; crop < kCrops; ++crop) {
            Fixed m = Fixed::one();
            for (std::size_t e = 0; e < kStorm; ++e) {
                if (w.has(e)) m = m * data_.response[crop][e];
            }
            joint += weight[crop] * m;
        }
        w.joint = total > Fixed::zero() ? joint / total : Fixed::one();
        w.year_class = w.joint < c.bad_threshold ? kBadYear : w.joint < c.scarce_threshold ? kScarceYear : kNormalYear;
        if (wanted == kAnyYear || w.year_class == wanted) break;
    }
    weather_ = w;
    has_weather_ = true;
    if (w.year_class != kNormalYear) {
        world.record_event(event_kind::kYearClass, 0, w.year_class, event_kind::year_class_value(year, w.events, terrible));
    }
    forced_year_ = kAnyYear;
    forced_events_ = 0;
}

bool FoodSystem::terrible_draw(const World& world, std::int32_t year) const {
    const Fixed prob = data_.climate.terrible_prob;
    if (prob <= Fixed::zero()) return false;
    return world.stream(stream_key(kPurposeTerrible, static_cast<std::uint64_t>(static_cast<std::int64_t>(year)), 0)).chance(prob);
}

bool FoodSystem::terrible_year(const World& world) const {
    return has_weather_ && weather_.year_class == kBadYear && weather_.has(kLateFrost) && weather_.has(kHarvestRain) &&
           terrible_draw(world, weather_.year);
}

FoodSystem::YearLoss FoodSystem::year_loss(std::uint32_t events) const {
    const FoodParams& p = data_.params;
    // The default mix of draw_year without the assembly (60 % spelt, 76 % millets, 24 % beans).
    std::array<Fixed, kCrops> weight{};
    weight[kSpelt] = p.winter_area_per_person * Fixed::lit(0.6);
    weight[kBarley] = p.winter_area_per_person * Fixed::lit(0.4);
    weight[kMillet] = p.spring_area_per_person * Fixed::lit(0.76) * p.millet_share;
    weight[kFoxtail] = p.spring_area_per_person * Fixed::lit(0.76) * (Fixed::one() - p.millet_share);
    weight[kBean] = p.spring_area_per_person * Fixed::lit(0.24);
    YearLoss out;
    Fixed most;
    for (std::size_t crop = 0; crop < kCrops; ++crop) {
        Fixed m = Fixed::one();
        Fixed worst = Fixed::one();
        std::size_t worst_event = kEvents;
        for (std::size_t e = 0; e < kStorm; ++e) {
            if (((events >> e) & 1U) == 0) continue;
            m = m * data_.response[crop][e];
            if (data_.response[crop][e] < worst) {
                worst = data_.response[crop][e];
                worst_event = e;
            }
        }
        const Fixed lost = weight[crop] * (Fixed::one() - m);
        if (lost > most) {
            most = lost;
            out = YearLoss{crop, m, worst_event};
        }
    }
    return out;
}

Fixed FoodSystem::hunger_k(std::int32_t counter) const noexcept {
    const FoodParams& p = data_.params;
    if (counter >= p.hunger_long_days) return p.hunger_mortality_k;
    if (counter >= p.hunger_mid_days) return p.hunger_mortality_mid_k;
    if (counter >= p.hunger_low_days) return p.hunger_mortality_low_k;
    return Fixed::zero();
}

std::int64_t FoodSystem::units_x100(const World& world, PersonId id, std::int64_t day) const {
    const Person& person = world.people().all()[id - 1];
    return mul(100, data_.units_for(People::age_years(person, day), person.sex) + Fixed::lit(0.000001));
}

namespace {

// Consumption units (x100) of each member, with pregnancy and nursing (a
// living child of hers under dias_lactancia days among the members).
std::vector<std::int64_t> member_units(const World& world, const FoodData& data, const DemographySystem* demography,
                                       std::span<const PersonId> members, std::int64_t day) {
    const std::span<const Person> all = world.people().all();
    std::vector<std::int64_t> units(members.size(), 0);
    std::vector<bool> extra(members.size(), false);
    for (std::size_t i = 0; i < members.size(); ++i) {
        const Person& q = all[members[i] - 1];
        units[i] = mul(100, data.units_for(People::age_years(q, day), q.sex) + Fixed::from_raw(1));
        if (q.sex == Sex::Female && demography != nullptr && demography->days_to_birth(members[i], day) >= 0) {
            extra[i] = true;
        }
        if (q.mother != kNobody && day - q.birth_day < data.params.nursing_days) {
            for (std::size_t j = 0; j < members.size(); ++j) {
                if (members[j] == q.mother) extra[j] = true;
            }
        }
    }
    const std::int64_t bonus = mul(100, data.params.pregnancy_nursing_units + Fixed::from_raw(1));
    for (std::size_t i = 0; i < members.size(); ++i) {
        if (extra[i]) units[i] += bonus;
    }
    return units;
}

// Splits `total` among weights (all positive), the remainder to the first.
template <typename Fn>
void split(std::int64_t total, std::span<const std::int64_t> weights, std::int64_t weight_sum, Fn&& assign) {
    std::int64_t given = 0;
    for (std::size_t i = 1; i < weights.size(); ++i) {
        // total * w / sum without overflow for totals below 2^62 / weights.
        const std::int64_t q = total / weight_sum;
        const std::int64_t r = total % weight_sum;
        const std::int64_t part = q * weights[i] + r * weights[i] / weight_sum;
        assign(i, part);
        given += part;
    }
    if (!weights.empty()) assign(0, total - given);
}

}  // namespace

HouseFood FoodSystem::group(const World& world, std::span<const PersonId> members, std::int64_t day) const {
    HouseFood house;
    if (members.empty()) return house;
    house.house = members.front();
    house.settlement = world.people().all()[members.front() - 1].home;
    house.members.assign(members.begin(), members.end());
    const std::int64_t unit = unit_kcal(house.settlement);
    const std::vector<std::int64_t> units = member_units(world, data_, demography_, members, day);
    for (std::size_t i = 0; i < members.size(); ++i) {
        house.need_day += units[i] * unit / 100;
        if (members[i] > shares_.size()) continue;
        const Share& s = shares_[members[i] - 1];
        house.food += s.food;
        for (std::size_t c = 0; c < kClasses; ++c) house.classes[c] += s.classes[c];
        house.acorns += s.acorns;
        house.reserve += s.reserve;
        for (std::size_t c = 0; c < kCrops; ++c) {
            house.seed_g[c] += s.seed_g[c];
            house.area_m2[c] += s.area_m2[c];
        }
        for (std::size_t k = 0; k < kSpecies; ++k) house.heads[k] += Fixed::from_raw(s.heads[k]);
        house.max_hunger = std::max(house.max_hunger, s.hunger);
        if (i == 0) house.ration_pct = s.ration_pct;
        if (world.days_elapsed() - s.last_shortage < data_.params.days_between_shortages) house.shortage = true;
    }
    for (const std::int64_t u : units) house.units_x100 += u;
    return house;
}

std::vector<HouseFood> FoodSystem::houses_processed(const World& world, SettlementId settlement) const {
    std::vector<HouseFood> out;
    houses_processed(world, settlement, out);
    return out;
}

void FoodSystem::houses_processed(const World& world, SettlementId settlement, std::vector<HouseFood>& out) const {
    const std::int64_t today = world.days_elapsed();
    bool found = false;
    for (const Processed& c : processed_) found = found || (c.settlement == settlement && c.day == today);
    if (!found) out.clear();
    for (const Processed& c : processed_) {
        if (c.settlement != settlement || c.day != today) continue;
        out.resize(c.groups.size());
        for (std::size_t g = 0; g < c.groups.size(); ++g) {
            HouseFood& house = out[g];
            const std::vector<PersonId>& members = c.groups[g];
            std::vector<PersonId> kept = std::move(house.members);  // its memory, not its ids
            house = HouseFood{};
            kept.assign(members.begin(), members.end());
            house.members = std::move(kept);
            house.house = members.front();
            house.settlement = settlement;
            house.need_day = c.need[g];
            house.units_x100 = c.units_x100[g];
            for (std::size_t i = 0; i < members.size(); ++i) {
                if (members[i] > shares_.size()) continue;
                const Share& s = shares_[members[i] - 1];
                house.food += s.food;
                for (std::size_t k = 0; k < kClasses; ++k) house.classes[k] += s.classes[k];
                house.acorns += s.acorns;
                house.reserve += s.reserve;
                for (std::size_t k = 0; k < kCrops; ++k) {
                    house.seed_g[k] += s.seed_g[k];
                    house.area_m2[k] += s.area_m2[k];
                }
                for (std::size_t k = 0; k < kSpecies; ++k) house.heads[k] += Fixed::from_raw(s.heads[k]);
                house.max_hunger = std::max(house.max_hunger, s.hunger);
                if (i == 0) house.ration_pct = s.ration_pct;
                if (today - s.last_shortage < data_.params.days_between_shortages) house.shortage = true;
            }
        }
    }
}

std::vector<HouseFood> FoodSystem::houses(const World& world, SettlementId settlement, std::int64_t day) const {
    std::vector<HouseFood> out;
    if (!enabled_for(settlement) || agenda_ == nullptr) return out;
    const std::int64_t today = day < 0 ? world.days_elapsed() : day;
    const std::vector<PersonId> house_of = provisional_households(world, agenda_->data().params, demography_, today);
    const std::span<const Person> all = world.people().all();
    std::vector<PersonId> ids;
    std::vector<std::vector<PersonId>> groups;
    for (const PersonId id : world.people().living()) {
        const PersonId h = house_of[id - 1];
        if (h == kNobody || all[id - 1].home != settlement) continue;
        const auto it = std::lower_bound(ids.begin(), ids.end(), h);
        const auto at = static_cast<std::size_t>(it - ids.begin());
        if (it == ids.end() || *it != h) {
            ids.insert(it, h);
            groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
        }
        groups[at].push_back(id);
    }
    for (const std::vector<PersonId>& g : groups) out.push_back(group(world, g, today));
    // P704: where the castro stands, the same for every house.
    std::array<std::int64_t, kSpecies> heads{};
    std::int64_t units = 0;
    for (const HouseFood& h : out) {
        units += h.units_x100;
        for (std::size_t k = 0; k < kSpecies; ++k) heads[k] += h.heads[k].raw();
    }
    std::uint8_t below = 0;
    std::uint8_t above = 0;
    for (const CastroFood& c : settlements_) {
        if (c.id != settlement) continue;
        for (std::size_t k = 0; k < kSpecies; ++k) {
            if (below_level(heads[k], units, c.level[k], data_.params.rebuild_threshold)) below = static_cast<std::uint8_t>(below | (1U << k));
            if (above_level(heads[k], units, c.level[k], data_.params.surplus_threshold)) above = static_cast<std::uint8_t>(above | (1U << k));
        }
    }
    for (HouseFood& h : out) {
        h.rebuilding = below;
        h.surplus = above;
    }
    return out;
}

HerdView FoodSystem::herd_view(const World& world, SettlementId settlement) const {
    HerdView view;
    const CastroFood* castro = nullptr;
    for (const CastroFood& c : settlements_) {
        if (c.id == settlement) castro = &c;
    }
    if (castro == nullptr || agenda_ == nullptr) return view;
    view.on = true;
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::vector<HouseFood> houses_now = houses(world, settlement);
    std::array<std::int64_t, kSpecies> heads{};
    for (const HouseFood& h : houses_now) {
        HerdView::House house;
        house.house = h.house;
        house.members = h.members;
        house.heads = h.heads;
        house.units_x100 = h.units_x100;
        std::int64_t last_short_meal = INT64_MIN / 2;
        for (const PersonId id : h.members) {
            if (id <= shares_.size()) last_short_meal = std::max(last_short_meal, shares_[id - 1].last_short_meal);
        }
        // The slaughter reads the house the next morning: as the process does.
        house.short_of_food = today - last_short_meal < p.rebuild_want_days;
        view.units_x100 += h.units_x100;
        for (std::size_t k = 0; k < kSpecies; ++k) heads[k] += h.heads[k].raw();
        view.houses.push_back(std::move(house));
    }
    const CastroHerdPlan plan = plan_castro_herd(data_, heads, view.units_x100, castro->level);
    view.rebuilding = plan.below;
    view.surplus = plan.above;
    const std::int32_t doy = world.date().day_of_year;
    const auto next = [&](std::int32_t day) {
        const std::int64_t d = days_until(doy, day);
        return today + (d == 0 ? kDaysPerYear : d);
    };
    std::int64_t first = INT64_MAX;
    for (std::size_t k = 0; k < kSpecies; ++k) {
        view.heads[k] = Fixed::from_raw(heads[k]);
        view.level[k] = Fixed::from_raw(castro->level[k]);
        view.per_mille[k] = castro->level[k] > 0 && view.units_x100 > 0
                                ? heads[k] * 100 * 1000 / (castro->level[k] * view.units_x100)
                                : -1;
        view.usual[k] = data_.species[k].slaughter_share;
        const auto near = [&](Fixed threshold) {
            return castro->level[k] > 0 && view.units_x100 > 0 &&
                   !below_level(heads[k], view.units_x100, castro->level[k], threshold - p.limit_margin) &&
                   !above_level(heads[k], view.units_x100, castro->level[k], threshold + p.limit_margin);
        };
        const auto bit = static_cast<std::uint8_t>(1U << k);
        if (near(p.rebuild_threshold)) view.near_rebuild = static_cast<std::uint8_t>(view.near_rebuild | bit);
        if (near(p.surplus_threshold)) view.near_surplus = static_cast<std::uint8_t>(view.near_surplus | bit);
        view.next_day[k] = next(k == kPig ? p.day_pig_slaughter : p.day_selection);
        first = std::min(first, view.next_day[k]);
        const Norm n = norm(order_kind::kWinteringStock, settlement, view.next_day[k]);
        view.base[k] = plan.rate[k];
        view.rate[k] = with_norm109(plan.rate[k], n.found ? n.params[0] : 0);
        if (view.rate[k] > view.usual[k]) view.above_usual = static_cast<std::uint8_t>(view.above_usual | (1U << k));
    }
    const Norm n = norm(order_kind::kWinteringStock, settlement, first);
    view.norm109 = n.found ? n.params[0] : 0;
    return view;
}

bool FoodSystem::enable(World& world, SettlementId settlement) {
    if (enabled_for(settlement) || !world.settlements().contains(settlement) || agenda_ == nullptr) return false;
    const std::int64_t today = world.days_elapsed();
    const FoodParams& p = data_.params;
    CastroFood castro;
    castro.id = settlement;

    const std::vector<PersonId> house_of = provisional_households(world, agenda_->data().params, demography_, today);
    const std::span<const Person> all = world.people().all();
    std::vector<PersonId> residents;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == settlement && house_of[id - 1] != kNobody) residents.push_back(id);
    }
    if (residents.empty()) return false;
    // The unit: the castro eats energia_persona_dia per person on average.
    const std::vector<std::int64_t> all_units = member_units(world, data_, demography_, residents, today);
    std::int64_t unit_sum = 0;
    for (const std::int64_t u : all_units) unit_sum += u;
    const std::int64_t energy = mul(1, data_.economy.energy_per_person_day.value + Fixed::from_raw(1));
    castro.unit_kcal = unit_sum > 0 ? (energy * static_cast<std::int64_t>(residents.size()) * 100 + unit_sum / 2) / unit_sum
                                    : energy;
    settlements_.insert(std::lower_bound(settlements_.begin(), settlements_.end(), castro,
                                         [](const CastroFood& a, const CastroFood& b) { return a.id < b.id; }),
                        castro);
    CastroFood& c = *std::find_if(settlements_.begin(), settlements_.end(),
                                  [&](const CastroFood& x) { return x.id == settlement; });
    if (shares_.size() < all.size()) shares_.resize(all.size());
    if (!has_weather_ || forced_year_ != kAnyYear) {
        const Date date = world.date();
        draw_year(world, date.day_of_year >= data_.climate.year_start_day ? date.year : date.year - 1);
    }

    // Houses of §3.1.
    std::vector<PersonId> ids;
    std::vector<std::vector<PersonId>> groups;
    for (const PersonId id : residents) {
        const PersonId h = house_of[id - 1];
        const auto it = std::lower_bound(ids.begin(), ids.end(), h);
        const auto at = static_cast<std::size_t>(it - ids.begin());
        if (it == ids.end() || *it != h) {
            ids.insert(it, h);
            groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
        }
        groups[at].push_back(id);
    }
    const auto seed_g_per_ha = [&](std::size_t crop) { return data_.seed_kg_per_ha(crop) * Fixed::from_int(1000); };
    const food_classes::Classes mix = founding_mix();
    const Fixed spelt = default_mix(assembly_, order_kind::kWinterSowing, 1, 60);
    const Fixed millets = default_mix(assembly_, order_kind::kSpringSowing, 0, 76);
    const Fixed beans = default_mix(assembly_, order_kind::kSpringSowing, 1, 24);
    std::array<std::int64_t, kSpecies> herd_total{};
    for (std::size_t g = 0; g < groups.size(); ++g) {
        const std::vector<PersonId>& members = groups[g];
        const auto n = static_cast<std::int32_t>(members.size());
        const std::vector<std::int64_t> units = member_units(world, data_, demography_, members, today);
        std::int64_t need = 0;
        std::int64_t weight_sum = 0;
        for (const std::int64_t u : units) {
            need += u * c.unit_kcal / 100;
            weight_sum += u;
        }
        Rng rng = world.stream(stream_key(kPurposeInitial, ids[g], 0));
        const Fixed weeks_factor =
            Fixed::one() + p.initial_weeks_spread * (rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one());
        const std::int64_t acorn_weeks = rng.uniform_int(p.initial_acorn_weeks_min, p.initial_acorn_weeks_max);
        const Fixed herd = p.initial_herd_min + (p.initial_herd_max - p.initial_herd_min) * rng.uniform_fixed();
        Share total;
        total.food = mul(need * 7, p.initial_weeks * weeks_factor);
        food_classes::add_mix(total.classes, total.food, mix);
        total.acorns = need * 7 * acorn_weeks;
        const Fixed persons = Fixed::from_int(n);
        const Fixed winter_ha = persons * p.winter_area_per_person * p.initial_sown_share;
        total.area_m2[kSpelt] = mul(kM2PerHa, winter_ha * spelt);
        total.area_m2[kBarley] = mul(kM2PerHa, winter_ha) - total.area_m2[kSpelt];
        const Fixed spring_ha = persons * p.spring_area_per_person;
        total.seed_g[kMillet] = mul(1, spring_ha * millets * p.millet_share * seed_g_per_ha(kMillet));
        total.seed_g[kFoxtail] = mul(1, spring_ha * millets * (Fixed::one() - p.millet_share) * seed_g_per_ha(kFoxtail));
        total.seed_g[kBean] = mul(1, spring_ha * beans * seed_g_per_ha(kBean));
        const EconomyParams& e = data_.economy;
        total.heads[kCattle] = (e.cattle_per_household.value * herd).raw();
        total.heads[kSheep] = (e.sheep_goats_per_household.value * herd * p.sheep_share).raw();
        total.heads[kGoat] = (e.sheep_goats_per_household.value * herd * (Fixed::one() - p.sheep_share)).raw();
        total.heads[kPig] = (e.pigs_per_household.value * herd).raw();
        for (std::size_t k = 0; k < kSpecies; ++k) herd_total[k] += total.heads[k];
        c.ledger.initial += total.food + total.acorns;
        // Split by units.
        const auto put = [&](auto field_of) {
            const std::int64_t t = field_of(total);
            split(t, units, weight_sum, [&](std::size_t i, std::int64_t part) { field_of(share(members[i])) = part; });
        };
        put([](Share& s) -> std::int64_t& { return s.food; });
        put_classes(members, total.classes);
        put([](Share& s) -> std::int64_t& { return s.acorns; });
        put([](Share& s) -> std::int64_t& { return s.reserve; });
        for (std::size_t k = 0; k < kCrops; ++k) {
            put([k](Share& s) -> std::int64_t& { return s.seed_g[k]; });
            put([k](Share& s) -> std::int64_t& { return s.area_m2[k]; });
        }
        for (std::size_t k = 0; k < kSpecies; ++k) put([k](Share& s) -> std::int64_t& { return s.heads[k]; });
        for (const PersonId id : members) share(id).house = ids[g];
    }
    // The castro's level (P694): heads per consumption unit today.
    if (unit_sum > 0) {
        for (std::size_t k = 0; k < kSpecies; ++k) c.level[k] = herd_total[k] * 100 / unit_sum;
    }
    // The events of this agricultural year already seen (the crops in the field felt them).
    const std::int32_t doy = world.date().day_of_year;
    for (std::size_t e = 0; e < kStorm; ++e) {
        if (!weather_.has(e)) continue;
        const std::int64_t since_event = days_until(data_.events[e].day, doy);
        const std::int64_t since_start = days_until(data_.climate.year_start_day, doy);
        if (since_event <= since_start) world.record_event(event_kind::kWeather, 0, static_cast<std::uint32_t>(e), weather_.year);
    }
    return true;
}

std::size_t FoodSystem::settle_departures(World& world, std::size_t skip, std::int64_t day, bool conflict_only) {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Event> events = world.events().between(day < 0 ? today : day, day < 0 ? today : day);
    if (events.size() <= skip || settlements_.empty()) return events.size();
    // Copy: the herd events recorded below may move the log. The first `skip`
    // events of today were already settled (a newcomer brings food once).
    const std::vector<Event> todays(events.begin() + static_cast<std::ptrdiff_t>(skip), events.end());
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const FoodParams& p = data_.params;
    // Today's houses, built on first need (P692: rare, so the O(people)
    // searches below are fine; they never run on a quiet day).
    std::vector<PersonId> house_of;
    const auto houses_today = [&]() -> const std::vector<PersonId>& {
        if (house_of.empty()) house_of = provisional_households(world, agenda_->data().params, demography_, today);
        return house_of;
    };
    struct HouseWeight {
        PersonId house = kNobody;
        std::int64_t weighted = 0;  // cattle x3, the rest x1 (Fixed raw)
        std::int64_t units = 0;     // x100
    };
    // The houses of `castro` with their heads per mouth, in house-id order.
    const auto weights_of = [&](SettlementId castro) {
        const std::vector<PersonId>& hof = houses_today();
        std::vector<PersonId> ids;
        std::vector<std::vector<PersonId>> groups;
        for (const PersonId q : people.living()) {
            const PersonId h = q <= hof.size() ? hof[q - 1] : kNobody;
            if (h == kNobody || all[q - 1].home != castro) continue;
            const auto it = std::lower_bound(ids.begin(), ids.end(), h);
            const auto at = static_cast<std::size_t>(it - ids.begin());
            if (it == ids.end() || *it != h) {
                ids.insert(it, h);
                groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
            }
            groups[at].push_back(q);
        }
        std::vector<HouseWeight> out(ids.size());
        for (std::size_t g = 0; g < ids.size(); ++g) {
            out[g].house = ids[g];
            const std::vector<std::int64_t> u = member_units(world, data_, demography_, groups[g], today);
            for (std::size_t i = 0; i < groups[g].size(); ++i) {
                out[g].units += u[i];
                if (groups[g][i] <= shares_.size()) out[g].weighted += weighted_heads(shares_[groups[g][i] - 1].heads);
            }
        }
        return out;
    };
    // Fewer heads per mouth first; on a tie, the lower house id.
    const auto poorer = [](const HouseWeight& a, const HouseWeight& b) {
        const std::int64_t l = a.weighted * std::max<std::int64_t>(1, b.units);
        const std::int64_t r = b.weighted * std::max<std::int64_t>(1, a.units);
        return l != r ? l < r : a.house < b.house;
    };
    const auto castro_of = [&](SettlementId id) -> CastroFood* {
        for (CastroFood& c : settlements_) {
            if (c.id == id) return &c;
        }
        return nullptr;
    };
    const auto rounded = [](const std::array<std::int64_t, kSpecies>& heads) {
        std::array<std::int64_t, kSpecies> out{};
        for (std::size_t k = 0; k < kSpecies; ++k) out[k] = whole_heads(heads[k]);
        return out;
    };
    const auto any_heads = [](const std::array<std::int64_t, kSpecies>& heads) {
        return std::any_of(heads.begin(), heads.end(), [](std::int64_t h) { return h > 0; });
    };

    // P747: "menor de la edad de unirse" (Iria, residencia-y-herencia.md
    // §4.6). P756: the demography's minimum union age (the lower of
    // edad_minima_union_mujer/_hombre, 18), not the agenda's adult age (16):
    // children got their part when they married and no one marries before
    // that. Without demography, the agenda's adult age.
    std::int32_t child_age = agenda_->data().params.adult_age;
    if (demography_ != nullptr) {
        const DemographyParams& dp = demography_->params();
        const Fixed union_age = dp.women_min_union_age < dp.men_min_union_age ? dp.women_min_union_age : dp.men_min_union_age;
        // Ages are whole years: 18.5 means a person of 18 is still a minor.
        const std::int64_t whole = union_age.floor_int();
        child_age = static_cast<std::int32_t>(Fixed::from_int(static_cast<std::int32_t>(whole)) < union_age ? whole + 1 : whole);
    }
    const auto by_conflict = [](const Event& f) {
        return f.kind == event_kind::kMove && event_kind::move_reason_of(f.value) == event_kind::move_reason::kConflict;
    };
    // P729 with P747: a house that leaves by a conflict takes its herd with
    // the parts of its minors inside: each minor's part goes first to a parent
    // who leaves with it (mother, else father) and is told only in theirs.
    for (const Event& f : todays) {
        if (!by_conflict(f)) continue;
        const PersonId child = f.subject;
        if (child < 1 || child > people.size() || child > shares_.size()) continue;
        const Person& c = all[child - 1];
        if (People::age_years(c, today) >= child_age) continue;
        const auto origin = event_kind::move_origin(f.value);
        for (const PersonId parent : {c.mother, c.father}) {
            if (parent == kNobody || parent > shares_.size()) continue;
            const bool leaves = std::any_of(todays.begin(), todays.end(), [&](const Event& g) {
                return by_conflict(g) && g.subject == parent && event_kind::move_origin(g.value) == origin;
            });
            if (!leaves) continue;
            for (std::size_t k = 0; k < kSpecies; ++k) {
                shares_[parent - 1].heads[k] += shares_[child - 1].heads[k];
                shares_[child - 1].heads[k] = 0;
            }
            break;
        }
    }
    for (std::size_t ei = 0; ei < todays.size(); ++ei) {
        const Event& e = todays[ei];
        if (conflict_only && !by_conflict(e)) continue;
        SettlementId castro = kNoSettlement;
        const PersonId id = e.subject;
        if (id < 1 || id > people.size() || id > shares_.size()) continue;
        const Person& person = all[id - 1];
        std::uint32_t reason = 0;
        if (e.kind == event_kind::kDeath) {
            castro = person.home;
        } else if (e.kind == event_kind::kMove) {
            castro = static_cast<SettlementId>(event_kind::move_origin(e.value));
            reason = event_kind::move_reason_of(e.value);
            // Someone who comes to live here from a castro without food brings
            // their part (semanas_recien_llegado weeks of their own need) and,
            // coming to live with a partner, the dowry of the mean house of
            // this castro (P693).
            if (!enabled_for(castro) && enabled_for(person.home) && !person.is_dead()) {
                CastroFood& c = *castro_of(person.home);
                const PersonId one[1] = {id};
                const std::int64_t need = member_units(world, data_, demography_, one, today)[0] * c.unit_kcal / 100;
                // ADR 0091: who comes asking to stay (or an orphan) brings what
                // their cause says (llegadas.json "trae"), not a newcomer's weeks.
                const bool asked = arrivals_ != nullptr && (reason == event_kind::move_reason::kArrival ||
                                                            reason == event_kind::move_reason::kOrphan);
                const std::int64_t brought = asked ? need * arrivals_->brought_days(id) : need * 7 * p.newcomer_weeks;
                share(id).food += brought;
                food_classes::add_mix(share(id).classes, brought, founding_mix());
                c.ledger.arrived += brought;
                // CF18 (P1736): whoever comes by a wedding from a neighbour with
                // hunger that year brings no heads (the event 60 of the dawn says it).
                const bool hungry_castro = reason == event_kind::move_reason::kUnion &&
                                           std::any_of(todays.begin(), todays.end(), [&](const Event& g) {
                                               return g.kind == event_kind::kNeighbourMarriage && g.object == id &&
                                                      wedding_value::hungry_of(g.value);
                                           });
                if (reason == event_kind::move_reason::kUnion && !hungry_castro) {
                    std::array<std::int64_t, kSpecies> herd{};
                    std::vector<PersonId> houses;
                    for (const PersonId q : people.living()) {
                        if (q == id || all[q - 1].home != person.home || q > shares_.size()) continue;
                        const Share& s = shares_[q - 1];
                        for (std::size_t k = 0; k < kSpecies; ++k) herd[k] += s.heads[k];
                        if (s.house != kNobody) houses.push_back(s.house);
                    }
                    std::sort(houses.begin(), houses.end());
                    const auto n = static_cast<std::int64_t>(std::unique(houses.begin(), houses.end()) - houses.begin());
                    if (n > 0) {
                        std::array<std::int64_t, kSpecies> dowry{};
                        for (std::size_t k = 0; k < kSpecies; ++k) {
                            dowry[k] = mul(herd[k] / n, p.dowry_share);
                            share(id).heads[k] += dowry[k];
                            c.herd.dowry_in[k] += dowry[k];
                        }
                        if (any_heads(dowry)) {
                            world.record_event(event_kind::kHerdDowry, id, castro,
                                               herd_value::pack(rounded(dowry), herd_value::kIn));
                        }
                    }
                }
            }
        } else {
            continue;
        }
        CastroFood* from = castro_of(castro);
        if (from == nullptr) continue;
        Share& s = shares_[id - 1];
        // P747: the herd is the house's. A child under the adult age that leaves
        // today with this parent goes with the parent's part and its rule.
        const bool minor = People::age_years(person, today) < child_age;
        // P760: the dowry is capped by this person's own part, counted before
        // the parts of their minors are joined to it (those stay with the heir).
        const std::array<std::int64_t, kSpecies> own = s.heads;
        if (e.kind == event_kind::kMove) {
            for (std::size_t later = ei + 1; later < todays.size(); ++later) {
                const Event& f = todays[later];
                if (f.kind != event_kind::kMove || event_kind::move_reason_of(f.value) != event_kind::move_reason::kFollowsParent ||
                    static_cast<SettlementId>(event_kind::move_origin(f.value)) != castro) {
                    continue;
                }
                const PersonId child = f.subject;
                if (child < 1 || child > people.size() || child > shares_.size()) continue;
                const Person& c = all[child - 1];
                if ((c.mother != id && c.father != id) || People::age_years(c, today) >= child_age) continue;
                for (std::size_t k = 0; k < kSpecies; ++k) {
                    s.heads[k] += shares_[child - 1].heads[k];
                    shares_[child - 1].heads[k] = 0;
                }
            }
        }
        if (s.food == 0 && s.acorns == 0 && s.reserve == 0 && s.seed_g == decltype(s.seed_g){} &&
            s.area_m2 == decltype(s.area_m2){} && s.heads == decltype(s.heads){}) {
            continue;
        }
        // P693: whoever leaves to live with a partner takes dote_ganado of the
        // herd of the house they leave, species by species, never more than
        // their own share (P760: without the parts of their minors, which go
        // to the heir with the rest of theirs, in one line).
        std::array<std::int64_t, kSpecies> dowry{};
        const bool moved = e.kind == event_kind::kMove;
        if (moved && reason == event_kind::move_reason::kConflict) {
            // ADR 0063 §12.1.7: a house that leaves by a conflict takes its
            // herd (counted as a dowry out, G4); the rest goes as always.
            for (std::size_t k = 0; k < kSpecies; ++k) from->herd.dowry_out[k] += s.heads[k];
            if (!minor && any_heads(rounded(s.heads))) {
                world.record_event(event_kind::kHerdDowry, id, person.home, herd_value::pack(rounded(s.heads), herd_value::kLeft));
            }
            s.heads = {};
        }
        if (moved && reason == event_kind::move_reason::kUnion) {
            std::array<std::int64_t, kSpecies> herd = s.heads;
            if (s.house != kNobody) {
                for (const PersonId q : people.living()) {
                    if (q == id || all[q - 1].home != castro || q > shares_.size() || shares_[q - 1].house != s.house) {
                        continue;
                    }
                    for (std::size_t k = 0; k < kSpecies; ++k) herd[k] += shares_[q - 1].heads[k];
                }
            }
            for (std::size_t k = 0; k < kSpecies; ++k) {
                dowry[k] = std::min(own[k], mul(herd[k], p.dowry_share));
                s.heads[k] -= dowry[k];
                from->herd.dowry_out[k] += dowry[k];
            }
            if (any_heads(dowry)) {
                PersonId partner = kNobody;
                if (demography_ != nullptr) {
                    const std::span<const PersonId> partners = demography_->partners_of(id);
                    if (!partners.empty()) partner = partners.back();
                }
                world.record_event(event_kind::kHerdDowry, id, partner, herd_value::pack(rounded(dowry), herd_value::kOut));
            }
        }
        // Heir: the last partner, a parent, a child or a sibling, alive in that castro.
        const auto here = [&](PersonId q) {
            return q != kNobody && q != id && q <= people.size() && !all[q - 1].is_dead() && all[q - 1].home == castro;
        };
        PersonId heir = kNobody;
        // ADR 0091 (P1574, H4): who came asking to stay and goes leaves what is theirs with the
        // house that took them in (they take nothing of its larder; what they brought was eaten there).
        if (arrivals_ != nullptr && moved && reason == event_kind::move_reason::kReturn) {
            const PersonId host = arrivals_->host_of(id);
            if (here(host)) heir = host;
        }
        if (heir == kNobody && demography_ != nullptr) {
            const std::span<const PersonId> partners = demography_->partners_of(id);
            if (!partners.empty() && here(partners.back())) heir = partners.back();
        }
        if (heir == kNobody && here(person.mother)) heir = person.mother;
        if (heir == kNobody && here(person.father)) heir = person.father;
        if (heir == kNobody) {
            for (const PersonId child : people.children_of(id)) {
                if (here(child)) {
                    heir = child;
                    break;
                }
            }
        }
        if (heir == kNobody && person.mother != kNobody) {
            for (const PersonId sibling : people.children_of(person.mother)) {
                if (here(sibling)) {
                    heir = sibling;
                    break;
                }
            }
        }
        // P747: a child's part goes back to its house (whoever is left of it)
        // and is never told.
        if (heir == kNobody && minor && s.house != kNobody) {
            for (const PersonId q : people.living()) {
                if (here(q) && q <= shares_.size() && shares_[q - 1].house == s.house) {
                    heir = q;
                    break;
                }
            }
        }
        const bool chain = heir != kNobody;
        // P692: without that chain, the nearest living kin of the castro
        // (generations up to the common ancestor summed, at most
        // herencia: 4; on a tie, the house with fewest heads per mouth); without
        // kin, the castro gives it to the house with fewest heads per mouth.
        std::uint8_t how = 0;
        if (heir == kNobody) {
            const std::vector<HouseWeight> weights = weights_of(castro);
            const std::vector<PersonId>& hof = houses_today();
            const auto weight_of = [&](PersonId q) -> const HouseWeight* {
                const PersonId h = q <= hof.size() ? hof[q - 1] : kNobody;
                const auto it = std::lower_bound(weights.begin(), weights.end(), h,
                                                 [](const HouseWeight& w, PersonId x) { return w.house < x; });
                return it != weights.end() && it->house == h ? &*it : nullptr;
            };
            const Ancestry mine(people, id, Ancestry::kMaxDepth);
            int best_sum = kMaxInheritanceGenerations + 1;
            PersonId best = kNobody;
            for (const PersonId q : people.living()) {
                if (!here(q)) continue;
                const HouseWeight* w = weight_of(q);
                if (w == nullptr) continue;
                const std::optional<Kinship> k = kinship(mine, Ancestry(people, q, Ancestry::kMaxDepth));
                if (!k) continue;
                const int sum = k->up_a + k->up_b;
                if (sum > kMaxInheritanceGenerations) continue;
                const HouseWeight* bw = best != kNobody ? weight_of(best) : nullptr;
                if (sum < best_sum || (sum == best_sum && bw != nullptr && poorer(*w, *bw))) {
                    best_sum = sum;
                    best = q;
                }
            }
            if (best != kNobody) {
                heir = best;
                how = herd_value::kToKin;
            } else if (!weights.empty()) {
                heir = std::min_element(weights.begin(), weights.end(), poorer)->house;
                how = herd_value::kToCastro;
            }
        }
        if (heir == kNobody) {
            // Nobody is left in the castro.
            from->ledger.departed += s.food + s.acorns + s.reserve;
            for (std::size_t k = 0; k < kSpecies; ++k) (moved ? from->herd.moved_lost : from->herd.died_lost)[k] += s.heads[k];
        } else {
            if (how != 0) {
                for (std::size_t k = 0; k < kSpecies; ++k) {
                    (how == herd_value::kToKin ? from->herd.to_kin : from->herd.to_castro)[k] += s.heads[k];
                }
                if (any_heads(s.heads) && !minor) {
                    world.record_event(event_kind::kHerdInherited, id, heir, herd_value::pack(rounded(s.heads), how));
                }
            } else if (chain && !minor && any_heads(rounded(s.heads))) {
                // P742: the usual inheritance is told too, from a whole head.
                const std::int64_t same = s.house != kNobody && heir <= shares_.size() && shares_[heir - 1].house == s.house ? herd_value::kSameHouse : 0;
                world.record_event(event_kind::kHerdInherited, id, heir,
                                   herd_value::pack(rounded(s.heads), herd_value::kToFamily) | same);
            }
            Share& h = share(heir);
            h.food += s.food;
            for (std::size_t k = 0; k < kClasses; ++k) h.classes[k] += s.classes[k];
            h.acorns += s.acorns;
            h.reserve += s.reserve;
            for (std::size_t k = 0; k < kCrops; ++k) {
                h.seed_g[k] += s.seed_g[k];
                h.area_m2[k] += s.area_m2[k];
            }
            for (std::size_t k = 0; k < kSpecies; ++k) h.heads[k] += s.heads[k];
            // At least one whole head in all (ADR 0063 §12.2, the inheritance).
            std::int64_t total = 0;
            for (const std::int64_t n : s.heads) total += std::max<std::int64_t>(0, n);
            // P747: never a child's part.
            if (e.kind == event_kind::kDeath && !minor && total >= Fixed::one().raw()) {
                inherited_.push_back(Inherited{id, heir, rounded(s.heads)});
                inherited_day_ = today;
            }
        }
        const std::int32_t hunger = s.hunger;
        const std::int32_t ration = s.ration_pct;
        const std::int64_t last = s.last_shortage;
        const std::int64_t last_meal = s.last_short_meal;
        s = Share{};
        s.hunger = hunger;  // a moved person keeps their state
        s.ration_pct = ration;
        s.last_shortage = last;
        s.last_short_meal = last_meal;
        // The dowry goes with them to a castro with food (none today but the player's).
        if (moved && any_heads(dowry)) {
            if (CastroFood* to = castro_of(person.home); to != nullptr && !person.is_dead()) {
                s.heads = dowry;
                for (std::size_t k = 0; k < kSpecies; ++k) to->herd.dowry_in[k] += dowry[k];
            }
        }
    }
    return events.size();
}

void FoodSystem::give_place(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups) {
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const auto group_with = [&](PersonId id) {
        for (std::size_t g = 0; g < groups.size(); ++g) {
            if (std::find(groups[g].begin(), groups[g].end(), id) != groups[g].end()) return g;
        }
        return groups.size();
    };
    for (const Arrival& a : arrivals_->arrivals()) {
        if (a.end_day != today || a.state != arrival_code::kStays || !a.decision ||
            (a.group != arrival_code::kCouple && a.group != arrival_code::kHouse)) {
            continue;
        }
        std::size_t mine = groups.size();
        for (const PersonId m : a.members) {
            mine = group_with(m);
            if (mine < groups.size()) break;
        }
        const std::size_t host = group_with(a.host);
        if (mine >= groups.size() || host >= groups.size() || mine == host) continue;
        // 1. What they hold was the host's house's (shared by units while they
        //    were guests): it goes back to the host, the herd included (H-F2:
        //    only their own cattle would go with them; they bring none yet, P1559).
        Share& to_host = share(a.host);
        for (const PersonId id : groups[mine]) {
            Share& s = share(id);
            to_host.food += s.food;
            for (std::size_t k = 0; k < kClasses; ++k) to_host.classes[k] += s.classes[k];
            to_host.acorns += s.acorns;
            to_host.reserve += s.reserve;
            for (std::size_t k = 0; k < kCrops; ++k) {
                to_host.seed_g[k] += s.seed_g[k];
                to_host.area_m2[k] += s.area_m2[k];
            }
            for (std::size_t k = 0; k < kSpecies; ++k) to_host.heads[k] += s.heads[k];
            s.food = 0;
            s.classes = {};
            s.acorns = 0;
            s.reserve = 0;
            s.seed_g = {};
            s.area_m2 = {};
            s.heads = {};
        }
        // 2. Their food: what they brought and is left (their need for the days
        //    it was meant for, less the days they ate in the host's house), and
        //    lo justo until the harvest, up to sitio_comida_dias_max days, only from
        //    what the host's house has above its margin and never below C.
        const HouseFood theirs = group(world, groups[mine], today);
        const HouseFood hosts = group(world, groups[host], today);
        const std::int64_t need = theirs.need_day;
        if (need <= 0) continue;
        const ArrivalParams& ap = arrivals_->data().params;
        const std::int64_t brought_days = arrivals_->brought_days(a.members.front());
        const std::int64_t left = need * std::max<std::int64_t>(0, brought_days - (today - a.day));
        const std::int64_t want = std::min(just_kcal(world, sid, theirs, today), need * ap.place_food_days);
        const std::int64_t host_food = hosts.food + hosts.acorns;
        const std::int64_t floor_c = hosts.need_day * ap.scarce_days;
        const std::int64_t over = host_food - margin_line(just_kcal(world, sid, hosts, today), hosts.need_day, 0);
        const std::int64_t back = std::clamp<std::int64_t>(std::min(left, host_food - floor_c), 0, hosts.food);
        const std::int64_t gift = std::clamp<std::int64_t>(std::min(want - back, over - back), 0, hosts.food - back);
        const std::int64_t food_out = back + gift;
        Share& to_new = share(groups[mine].front());
        std::int64_t rest = food_out;
        for (const PersonId id : groups[host]) {
            if (rest <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = std::min(s.food, rest);
            if (taken <= 0) continue;
            s.food -= taken;
            food_classes::Classes moved{};
            food_classes::take_give(s.classes, taken, &moved);
            for (std::size_t k = 0; k < kClasses; ++k) to_new.classes[k] += moved[k];
            to_new.food += taken;
            rest -= taken;
        }
        // 3. The seed of their first field, crop by crop, with the same rule:
        //    the host's grain of that crop above its own seed and margin, out of
        //    what is left above the host's margin.
        std::int64_t budget = std::max<std::int64_t>(0, over - food_out);
        bool seed = false;
        for (std::size_t crop = 0; crop < kCrops && budget > 0; ++crop) {
            const HouseFood now_theirs = group(world, groups[mine], today);
            const HouseFood now_hosts = group(world, groups[host], today);
            const std::int64_t lack = seed_lack(world, sid, now_theirs, crop);
            if (lack <= 0) continue;
            std::int64_t amount = std::min({lack, seed_lack_spare(world, sid, now_hosts, crop).second, budget});
            const std::uint8_t mask = static_cast<std::uint8_t>(1U << crop);
            for (const PersonId id : groups[host]) {
                if (amount <= 0) break;
                Share& s = share(id);
                food_classes::Classes moved{};
                const std::int64_t taken = food_classes::take_share(s.classes, std::min(amount, s.food), mask, &moved);
                if (taken <= 0) continue;
                s.food -= taken;
                for (std::size_t k = 0; k < kClasses; ++k) to_new.classes[k] += moved[k];
                to_new.food += taken;
                amount -= taken;
                budget -= taken;
                seed = true;
            }
        }
        world.record_event(event_kind::kArrivalProvision, a.members.front(), a.host,
                           arrival_value::provision(a.number, food_out / need, food_out >= want && want > 0, seed, gift / need));
    }
}

void FoodSystem::on_day(World& world) {
    acorns_filled_.clear();
    harvested_today_.clear();
    milk_spare_today_ = 0;
    eaten_today_ = {};
    inherited_.clear();
    inherited_day_ = -1;
    if (settlements_.empty()) return;
    const Date date = world.date();
    if (date.day_of_year == data_.climate.year_start_day) draw_year(world, date.year);
    for (std::size_t e = 0; e < kStorm; ++e) {
        if (weather_.has(e) && data_.events[e].day == date.day_of_year) {
            world.record_event(event_kind::kWeather, 0, static_cast<std::uint32_t>(e), weather_.year);
        }
    }
    if (shares_.size() < world.people().size()) shares_.resize(world.people().size());
    // Last night's thefts (ADR 0063 stage 2).
    if (neighbours_ != nullptr && neighbours_->thefts_day() == world.days_elapsed() - 1) {
        for (const NeighbourSystem::NightTheft& t : neighbours_->thefts()) {
            if (t.house == kNobody || t.house > shares_.size() ||
                !enabled_for(world.people().all()[t.house - 1].home)) {
                continue;
            }
            Share& s = share(t.house);
            for (std::size_t k = 0; k < kSpecies; ++k) s.heads[k] -= Fixed::from_int(t.heads[k]).raw();
        }
    }
    // What the conflicts moved yesterday (ADR 0063 §11.1, §12.1.5).
    if (conflicts_ != nullptr && conflicts_->outputs_day() == world.days_elapsed() - 1) {
        const std::span<const Person> all = world.people().all();
        const auto holder_of = [&](PersonId house) {
            if (house != kNobody && house <= shares_.size() && !all[house - 1].is_dead() && enabled_for(all[house - 1].home)) {
                return house;
            }
            for (const PersonId q : world.people().living()) {
                if (q <= shares_.size() && shares_[q - 1].house == house && enabled_for(all[q - 1].home)) return q;
            }
            return kNobody;
        };
        for (const ConflictSystem::Transfer& t : conflicts_->transfers()) {
            if (t.debt_paid() || t.debt_forgiven()) {
                settle_debt_claim(world, t.house, t.to, t.debt_forgiven());
                continue;
            }
            const PersonId holder = holder_of(t.house);
            if (holder == kNobody) continue;
            Share& s = share(holder);
            for (std::size_t k = 0; k < kSpecies; ++k) s.heads[k] += Fixed::from_int(t.heads[k]).raw();
            if (t.kcal < 0) {
                const std::int64_t gift = std::min(-t.kcal, s.food);
                if (gift <= 0) continue;
                // Between two houses of the castro (`to`, a compensation inside):
                // it changes hands; else it leaves (the mediator's gift).
                const PersonId receiver = t.to != kNobody ? holder_of(t.to) : kNobody;
                s.food -= gift;
                food_classes::Classes moved{};
                food_classes::take_give(s.classes, gift, &moved);
                if (receiver != kNobody && all[receiver - 1].home == all[holder - 1].home) {
                    Share& r = share(receiver);
                    r.food += gift;
                    for (std::size_t k = 0; k < kClasses; ++k) r.classes[k] += moved[k];
                    continue;
                }
                // A sown field trampled by cattle (ADR 0063 §12.2) is a loss, not a gift.
                for (CastroFood& c : settlements_) {
                    if (c.id == all[holder - 1].home) (t.damage ? c.ledger.lost_storage : c.ledger.feasts) += gift;
                }
            }
        }
    }
    // The houses that left by a conflict yesterday, after the food ran
    // (ADR 0063 §12.1.7): their herd goes with them, the rest as always.
    if (conflicts_ != nullptr && conflicts_->enabled()) {
        (void)settle_departures(world, 0, world.days_elapsed() - 1, true);
    }
    const std::size_t settled = settle_departures(world, 0);
    std::vector<PersonId> deaths;
    for (CastroFood& castro : settlements_) process(world, castro, deaths);
    for (const PersonId id : deaths) {
        // E2e (P671, cause 16): a death that could be avoided, with food in
        // the castro for prestamo_semanas of its house (the reserve of the
        // others and what they have above their margin). Only with command.
        const SettlementId home = world.people().all()[id - 1].home;
        bool avoidable = false;
        if (prestige_ != nullptr && prestige_->enabled_for(home)) {
            const CastroCover cover = cover_today(world, home);
            for (std::size_t g = 0; g < cover.size(); ++g) {
                if (std::find(cover.members[g].begin(), cover.members[g].end(), id) == cover.members[g].end()) continue;
                const std::int64_t weeks = static_cast<std::int64_t>(data_.params.loan_weeks) * 7 * cover.need_day[g];
                avoidable = weeks > 0 && cover.could_for(g) >= weeks;
            }
        }
        if (demography_ != nullptr && demography_->kill(world, id, death_cause::kHunger)) {
            for (CastroFood& castro : settlements_) {
                if (castro.id == home) ++castro.ledger.hunger_deaths;
            }
            if (avoidable) {
                world.record_event(event_kind::kPrestigeSpent, home, id,
                                   event_kind::prestige_value(prestige_->data().params.avoidable_death,
                                                              prestige_code::kAvoidableHunger));
            }
        }
    }
    if (!deaths.empty()) settle_departures(world, settled);
}

Fixed FoodSystem::sowing_area(const World& world, SettlementId sid, std::span<const PersonId> members, std::size_t crop,
                              const Norm& n101, const Norm& n106, const Norm& n107) const {
    if (crop >= kCrops) return Fixed::zero();
    return sowing_areas(world, sid, members, static_cast<std::uint8_t>(1U << crop), n101, n106, n107)[crop];
}

std::array<Fixed, kCrops> FoodSystem::sowing_areas(const World& world, SettlementId sid, std::span<const PersonId> members,
                                                   std::uint8_t crops, const Norm& n101, const Norm& n106,
                                                   const Norm& n107) const {
    std::array<Fixed, kCrops> out{};
    const auto wants = [&](std::size_t crop) { return ((static_cast<unsigned>(crops) >> crop) & 1U) != 0; };
    const FoodParams& p = data_.params;
    const Fixed persons = Fixed::from_int(static_cast<std::int32_t>(members.size()));
    const auto pct = [](const Norm& n, std::size_t i, std::int64_t fallback) {
        return Fixed::ratio(n.found ? n.params[i] : fallback, 100);
    };
    // The norm 100 (P315; ADR 0043): the spring sowing x (1 - cost x L), L
    // being the share of the house's field slots that went to the huts.
    const auto field_cost = [&](std::size_t sowing, Fixed hectares) {
        if (construction_ == nullptr || !construction_->enabled_for(sid)) return hectares;
        const Fixed lost = construction_->field_share_lost(members, sowing);
        return lost > Fixed::zero() ? hectares * (Fixed::one() - construction_->data().params.sowing_cost * lost)
                                    : hectares;
    };
    // The mountain (ADR 0075, P817): the house's field sows x its part open.
    const auto field_open = [&](Fixed hectares) {
        if (mountain_ == nullptr || !mountain_->enabled_for(sid)) return hectares;
        const Fixed open = mountain_->field_open_share(sid, members);
        return open < Fixed::one() ? hectares * open : hectares;
    };
    if (wants(kBean)) {
        out[kBean] = field_open(field_cost(0, persons * p.spring_area_per_person * pct(n101, 1, 24) * pct(n101, 2, 100)));
    }
    if (wants(kMillet) || wants(kFoxtail)) {
        const Fixed ha = field_open(field_cost(1, persons * p.spring_area_per_person * pct(n101, 0, 76) * pct(n101, 2, 100)));
        if (wants(kMillet)) out[kMillet] = ha * p.millet_share;
        if (wants(kFoxtail)) out[kFoxtail] = ha * (Fixed::one() - p.millet_share);
    }
    if (wants(kSpelt) || wants(kBarley)) {
        // The seed kept to widen the fields (proposal 106, p1) is sown on top
        // of the area of proposal 107 (P119).
        // P983: a house that took a closed field this October sows the
        // winter cereal as a house without one (on its old ground).
        const Fixed full = persons * p.winter_area_per_person * pct(n107, 0, 100) * (Fixed::one() + pct(n106, 1, 0));
        const bool grace = mountain_ != nullptr && mountain_->winter_grace(world, sid, members);
        const Fixed ha = grace ? full : field_open(full);
        const Fixed spelt = pct(n107, 1, 60);
        if (wants(kSpelt)) out[kSpelt] = ha * spelt;
        if (wants(kBarley)) out[kBarley] = ha * (Fixed::one() - spelt);
    }
    return out;
}

Fixed FoodSystem::planned_area(const World& world, SettlementId settlement, std::span<const PersonId> members,
                               std::size_t crop) const {
    if (crop >= kCrops) return Fixed::zero();
    return planned_areas(world, settlement, members, static_cast<std::uint8_t>(1U << crop))[crop];
}

std::array<Fixed, kCrops> FoodSystem::planned_areas(const World& world, SettlementId settlement,
                                                    std::span<const PersonId> members, std::uint8_t crops) const {
    if (!enabled_for(settlement) || members.empty() || crops == 0) return {};
    const std::int64_t today = world.days_elapsed();
    return sowing_areas(world, settlement, members, crops, norm(order_kind::kSpringSowing, settlement, today),
                        norm(order_kind::kHarvestStore, settlement, today), norm(order_kind::kWinterSowing, settlement, today));
}

FoodSystem::CropDays FoodSystem::crop_days(std::size_t crop) const noexcept {
    const FoodParams& p = data_.params;
    if (crop == kBean) return {p.day_sow_beans, p.day_harvest_beans};
    if (crop == kMillet || crop == kFoxtail) return {p.day_sow_millets, p.day_harvest_millets};
    return {p.day_sow_winter, p.day_harvest_winter};
}

std::int64_t FoodSystem::next_harvest_day(const World& world, std::int64_t day) const {
    const std::int32_t doy = date_from_days(world.config().start_year, day).day_of_year;
    const std::int64_t ahead = days_until(doy, data_.params.day_harvest_winter);
    return day + (ahead == 0 ? kDaysPerYear : ahead);
}

FoodSystem::CropYield FoodSystem::crop_yield(std::int64_t area_m2, Fixed m, Fixed noise, Fixed keep_ha, std::size_t crop) const {
    const Fixed seed_g_per_ha = data_.seed_kg_per_ha(crop) * Fixed::from_int(1000);
    const Fixed kcal_per_g = data_.params.kcal_per_kg / Fixed::from_int(1000);
    CropYield out;
    const Fixed ha = Fixed::ratio(area_m2, kM2PerHa);
    out.kg = ha * data_.economy.yield_per_hectare.value * m * noise;
    const std::int64_t grams = mul(1000, out.kg);
    out.keep_g = std::min(grams, mul(1, keep_ha * seed_g_per_ha));
    out.kcal = mul(grams - out.keep_g, kcal_per_g);
    return out;
}

namespace {
// The normal in 21 equal parts (quantiles (k + 1/2) / 21): with fewer, the
// percentiles jump between points (with 9, P12 gave 71 %).
constexpr std::array<Fixed, 21> kForecastZ = {
    Fixed::lit(-1.9808), Fixed::lit(-1.4652), Fixed::lit(-1.1798), Fixed::lit(-0.9674), Fixed::lit(-0.7916), Fixed::lit(-0.6375),
    Fixed::lit(-0.4972), Fixed::lit(-0.3661), Fixed::lit(-0.2410), Fixed::lit(-0.1196), Fixed::lit(0.0000),  Fixed::lit(0.1196),
    Fixed::lit(0.2410),  Fixed::lit(0.3661),  Fixed::lit(0.4972),  Fixed::lit(0.6375),  Fixed::lit(0.7916),  Fixed::lit(0.9674),
    Fixed::lit(1.1798),  Fixed::lit(1.4652),  Fixed::lit(1.9808)};
}  // namespace

const FoodSystem::ForecastCache& FoodSystem::forecast_state(const World& world, SettlementId settlement) const {
    const ClimateParams& c = data_.climate;
    const std::int32_t doy = world.date().day_of_year;
    const std::int64_t now = days_until(c.year_start_day, doy);
    const auto passed = [&](std::int32_t day) { return days_until(c.year_start_day, day) <= now; };
    std::uint32_t seen = 0;
    for (std::size_t e = 0; e < kStorm; ++e) {
        if (passed(data_.events[e].day)) seen |= 1U << e;
    }
    std::uint8_t storm = 0;
    if (passed(data_.events[kStorm].day)) {
        const bool hit = world.stream(stream_key(kPurposeStorm, settlement, static_cast<std::uint64_t>(static_cast<std::int64_t>(weather_.year))))
                             .chance(c.p_storm);
        storm = hit ? 1 : 2;
    }
    for (const ForecastCache& f : forecast_cache_) {
        if (f.settlement == settlement && f.year == weather_.year && f.seen == seen && f.happened == (weather_.events & seen) &&
            f.storm == storm) {
            return f;
        }
    }
    // The chance of each event in a normal (0) and a wet (1) year, as draw_year.
    std::array<std::array<Fixed, kStorm>, 2> chance{};
    for (std::size_t b = 0; b < 2; ++b) {
        const Fixed wet_event = b == 1 ? c.p_wet_event_wet_year : c.p_wet_event_normal_year;
        chance[b][kAutumnRain] = wet_event;
        chance[b][kColdSpell] = c.p_cold_spell;
        chance[b][kLateFrost] = c.p_late_frost;
        chance[b][kSpringRain] = wet_event;
        chance[b][kHarvestRain] = wet_event;
        chance[b][kDrySummer] = b == 1 ? c.p_dry_wet : c.p_dry_normal;
        chance[b][kLateRain] = wet_event;
    }
    // What was seen weighs the type of year (Bayes over the two branches).
    const Fixed stationary = c.p_normal_to_wet / (Fixed::one() - c.p_wet_stays + c.p_normal_to_wet);
    std::array<Fixed, 2> branch = {Fixed::one() - stationary, stationary};
    for (std::size_t b = 0; b < 2; ++b) {
        for (std::size_t e = 0; e < kStorm; ++e) {
            if (((seen >> e) & 1U) == 0) continue;
            branch[b] = branch[b] * (weather_.has(e) ? chance[b][e] : Fixed::one() - chance[b][e]);
        }
    }
    const Fixed storm_house = storm == 0 ? c.p_storm * c.storm_house_share : storm == 1 ? c.storm_house_share : Fixed::zero();
    ForecastCache fresh;
    fresh.settlement = settlement;
    fresh.year = weather_.year;
    fresh.seen = seen;
    fresh.happened = weather_.events & seen;
    fresh.storm = storm;
    for (std::size_t k = 0; k < kCrops; ++k) {
        std::vector<std::pair<Fixed, Fixed>>& points = fresh.events[k];
        Fixed known = Fixed::one();
        std::array<std::size_t, kStorm> open{};
        std::size_t n_open = 0;
        for (std::size_t e = 0; e < kStorm; ++e) {
            if (data_.response[k][e] == Fixed::one()) continue;
            if (((seen >> e) & 1U) != 0) {
                if (weather_.has(e)) known = known * data_.response[k][e];
            } else {
                open[n_open++] = e;
            }
        }
        Fixed total;
        for (std::size_t b = 0; b < 2; ++b) {
            if (branch[b] <= Fixed::zero()) continue;
            for (std::uint32_t subset = 0; subset < (1U << n_open); ++subset) {
                Fixed w = branch[b];
                Fixed m = known;
                for (std::size_t i = 0; i < n_open; ++i) {
                    const std::size_t e = open[i];
                    if (((subset >> i) & 1U) != 0) {
                        w = w * chance[b][e];
                        m = m * data_.response[k][e];
                    } else {
                        w = w * (Fixed::one() - chance[b][e]);
                    }
                }
                if (w <= Fixed::zero()) continue;
                for (std::size_t hit = 0; hit < 2; ++hit) {
                    const Fixed ws = w * (hit == 1 ? storm_house : Fixed::one() - storm_house);
                    if (ws <= Fixed::zero()) continue;
                    points.emplace_back(hit == 1 ? m * data_.response[k][kStorm] : m, ws);
                    total += ws;
                }
            }
        }
        // Distinct values, ascending, with their weights normalised.
        std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::size_t out = 0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            if (out > 0 && points[out - 1].first == points[i].first) {
                points[out - 1].second += points[i].second;
            } else {
                points[out++] = points[i];
            }
        }
        points.resize(out);
        if (total > Fixed::zero()) {
            for (auto& pt : points) pt.second = pt.second / total;
        }
        fresh.crops[k] = forecast_range(points, Fixed::zero(), c.rest_sd[0] * c.crop_noise);
    }
    // A few states a year: keep the cache short (the oldest out).
    if (forecast_cache_.size() >= 32) forecast_cache_.erase(forecast_cache_.begin());
    forecast_cache_.push_back(std::move(fresh));
    return forecast_cache_.back();
}

FoodSystem::ForecastFactor FoodSystem::forecast_range(const std::vector<std::pair<Fixed, Fixed>>& events, Fixed known,
                                                      Fixed sd) const {
    const FoodParams& p = data_.params;
    ForecastFactor f{Fixed::one(), Fixed::one(), Fixed::one()};
    if (events.empty()) return f;
    // The noise points, ascending (the clamp keeps the order).
    std::array<Fixed, kForecastZ.size()> noise{};
    for (std::size_t j = 0; j < kForecastZ.size(); ++j) {
        noise[j] = std::clamp(Fixed::one() + known + sd * kForecastZ[j], Fixed::lit(0.5), Fixed::lit(1.5));
    }
    // Each noise point weighs the same: the weights stay those of the events
    // (x 21 in the total), with no division in the loop.
    std::vector<std::pair<Fixed, Fixed>>& points = forecast_points_;
    points.clear();
    points.reserve(events.size() * noise.size());
    Fixed total;
    for (const auto& [m, w] : events) {
        for (const Fixed n : noise) points.emplace_back(m * n, w);
        total += w;
    }
    total = Fixed::from_raw(total.raw() * static_cast<std::int64_t>(noise.size()));
    std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const Fixed lo_at = Fixed::from_raw(total.raw() / 100 * p.forecast_low_pct);
    const Fixed hi_at = Fixed::from_raw(total.raw() / 100 * p.forecast_high_pct);
    Fixed run;
    bool lo_set = false;
    bool hi_set = false;
    for (const auto& [value, weight] : points) {
        run += weight;
        if (!lo_set && run >= lo_at) {
            f.lo = value;
            lo_set = true;
        }
        if (!hi_set && run >= hi_at) {
            f.hi = value;
            hi_set = true;
            break;
        }
    }
    if (!lo_set) f.lo = points.front().first;
    if (!hi_set) f.hi = points.back().first;
    f.centre = Fixed::from_raw((f.lo.raw() + f.hi.raw()) / 2);
    return f;
}

FoodSystem::ForecastFactor FoodSystem::forecast_factor(const World& world, SettlementId settlement, std::size_t crop) const {
    if (crop >= kCrops || !has_weather_) return ForecastFactor{Fixed::one(), Fixed::one(), Fixed::one()};
    return forecast_state(world, settlement).crops[crop];
}

std::array<Fixed, 4> FoodSystem::noise_parts(const World& world, PersonId house, std::int32_t year, std::size_t crop) const {
    const ClimateParams& c = data_.climate;
    Rng rng = world.stream(stream_key(kPurposeNoise, house, static_cast<std::uint64_t>(static_cast<std::int64_t>(year)) * kCrops + crop));
    std::array<Fixed, 4> parts{};
    for (std::size_t i = 0; i < parts.size(); ++i) parts[i] = rng.normal_fixed(Fixed::zero(), c.crop_noise * c.look_sd[i]);
    return parts;
}

std::size_t FoodSystem::looks_made(const World& world, std::size_t crop) const {
    const std::int32_t day = crop_days(crop).harvest;
    const std::int64_t ahead = days_until(world.date().day_of_year, day);
    std::size_t looks = 0;
    for (const std::int32_t d : data_.climate.look_days) {
        if (ahead > 0 && ahead <= d) ++looks;
    }
    return looks;
}

HarvestForecast FoodSystem::harvest_forecast(const World& world, SettlementId settlement, std::span<const PersonId> members,
                                             std::int64_t area_m2, std::size_t crop, bool with_high) const {
    HarvestForecast out;
    if (!enabled_for(settlement) || members.empty() || crop >= kCrops || area_m2 <= 0) return out;
    const FoodParams& p = data_.params;
    out.on = true;
    ForecastFactor f = forecast_factor(world, settlement, crop);
    // P1194: after a look at the field, the part of the house's noise seen
    // moves the centre and what is left of it keeps the doubt.
    if (const std::size_t looks = has_weather_ ? looks_made(world, crop) : 0; looks > 0) {
        const std::array<Fixed, 4> parts = noise_parts(world, members.front(), weather_.year, crop);
        Fixed known;
        for (std::size_t i = 0; i < looks; ++i) known += parts[i];
        const ClimateParams& cp = data_.climate;
        f = forecast_range(forecast_state(world, settlement).events[crop], known, cp.rest_sd[looks] * cp.crop_noise);
    }
    Fixed house = Fixed::one();
    if (mountain_ != nullptr && mountain_->enabled_for(settlement)) {
        const Fixed first = mountain_->harvest_factor(settlement, members);
        if (first < Fixed::one()) house = first;
    }
    const std::int32_t day = crop_days(crop).harvest;
    const std::int64_t ahead = days_until(world.date().day_of_year, day);
    out.harvest_day = world.days_elapsed() + (ahead == 0 ? kDaysPerYear : ahead);
    const Fixed base = Fixed::ratio(area_m2, kM2PerHa) * data_.economy.yield_per_hectare.value * house;
    out.kg_lo = (base * f.lo).floor_int();
    out.kg_hi = (base * f.hi).floor_int();
    const Fixed persons = Fixed::from_int(static_cast<std::int32_t>(members.size()));
    const Fixed keep = keep_hectares(persons, crop);
    out.kcal_lo = crop_yield(area_m2, f.lo * house, Fixed::one(), keep, crop).kcal;
    if (with_high) out.kcal_hi = crop_yield(area_m2, f.hi * house, Fixed::one(), keep, crop).kcal;
    const ClimateParams& c = data_.climate;
    out.word = f.centre >= p.forecast_good ? forecast_code::kGood
               : f.centre >= c.scarce_threshold ? forecast_code::kNormal
               : f.centre >= c.bad_threshold    ? forecast_code::kPoor
                                                : forecast_code::kBad;
    return out;
}

Fixed FoodSystem::keep_hectares(Fixed persons, std::size_t crop) const {
    const FoodParams& p = data_.params;
    switch (crop) {
        case kBean: return persons * p.spring_area_per_person * default_mix(assembly_, order_kind::kSpringSowing, 1, 24);
        case kMillet:
        case kFoxtail: {
            const Fixed ha = persons * p.spring_area_per_person * default_mix(assembly_, order_kind::kSpringSowing, 0, 76);
            return crop == kMillet ? ha * p.millet_share : ha * (Fixed::one() - p.millet_share);
        }
        default: {
            const Fixed ha = persons * p.winter_area_per_person;
            const Fixed spelt = default_mix(assembly_, order_kind::kWinterSowing, 1, 60);
            return crop == kSpelt ? ha * spelt : ha * (Fixed::one() - spelt);
        }
    }
}

std::int64_t FoodSystem::milk_floor(std::int64_t milk_day, std::int32_t doy, std::int64_t days) const noexcept {
    const FoodParams& p = data_.params;
    // Days of milk in (doy, doy + days]: the window [from, to] met on the
    // days ahead, at most once a year (days <= 365).
    std::int64_t milk_days = 0;
    for (const std::int64_t shift : {std::int64_t{0}, std::int64_t{kDaysPerYear}}) {
        const std::int64_t from = std::max<std::int64_t>(p.day_milk_from + shift, doy + 1);
        const std::int64_t to = std::min<std::int64_t>(p.day_milk_to + shift, doy + days);
        if (to >= from) milk_days += to - from + 1;
    }
    return mul(milk_day * milk_days, p.forecast_herd_low);
}

FoodSystem::SownFloor FoodSystem::sown_floor(const World& world, SettlementId settlement, std::span<const PersonId> members,
                                             const std::array<std::int64_t, kCrops>& area_m2,
                                             const std::array<Fixed, kSpecies>* heads, const HerdView* herd,
                                             std::int64_t horizon, std::array<std::int64_t, kCrops>* crop_low,
                                             std::int64_t at_day) const {
    SownFloor out;
    if (!enabled_for(settlement) || members.empty()) return out;
    const FoodParams& p = data_.params;
    const std::int32_t doy = at_day < 0 ? world.date().day_of_year : date_from_days(world.config().start_year, at_day).day_of_year;
    std::int64_t to_winter = days_until(doy, p.day_harvest_winter);
    if (to_winter == 0) to_winter = kDaysPerYear;
    // Despensa v2 (P1362): only what comes within the horizon (the raya C).
    if (horizon > 0 && horizon < to_winter) to_winter = horizon;
    // P1064: the low end of the forecast of the crops reaped before the big
    // harvest (beans and millets; never the winter cereal): one definition
    // with what the player sees.
    for (const std::size_t crop : {kBean, kMillet, kFoxtail}) {
        if (area_m2[crop] <= 0) continue;
        const std::int32_t day = crop == kBean ? p.day_harvest_beans : p.day_harvest_millets;
        const std::int64_t ahead = days_until(doy, day);
        if (ahead == 0 || ahead >= to_winter) continue;
        if (crop_low == nullptr) {
            out.kcal += harvest_forecast(world, settlement, members, area_m2[crop], crop).kcal_lo;
        } else {
            std::int64_t& low = (*crop_low)[crop];
            if (low < 0) low = harvest_forecast(world, settlement, members, area_m2[crop], crop).kcal_lo;
            out.kcal += low;
        }
        out.crops = static_cast<std::uint8_t>(out.crops | (1U << crop));
    }
    // P1065: the milk and the meat to come before the big harvest, by the low count.
    if (heads != nullptr) {
        Fixed litres_kcal;
        for (std::size_t k = 0; k < kSpecies; ++k) {
            const SpeciesFood& s = data_.species[k];
            litres_kcal += (*heads)[k] * s.births_per_head * s.milk_litres_per_birth * s.kcal_per_litre;
        }
        const std::int64_t window = p.day_milk_to - p.day_milk_from + 1;
        // As the process: kcal a day, floored, then the days.
        out.milk_day = window > 0 ? Fixed::from_raw(litres_kcal.raw() / window).floor_int() : 0;
        out.milk = milk_floor(out.milk_day, doy, to_winter);
        const auto meat_of = [&](std::size_t k) {
            const SpeciesFood& s = data_.species[k];
            const Fixed rate = herd != nullptr && herd->on ? herd->rate[k] : s.slaughter_share;
            return ((*heads)[k] * rate * s.meat_kg_per_head * s.kcal_per_kg_meat).floor_int();
        };
        std::int64_t meat = 0;
        const std::int64_t to_selection = days_until(doy, p.day_selection);
        if (to_selection > 0 && to_selection < to_winter) {
            for (const std::size_t k : {kCattle, kSheep, kGoat}) meat += meat_of(k);
        }
        const std::int64_t to_pig = days_until(doy, p.day_pig_slaughter);
        if (to_pig > 0 && to_pig < to_winter) meat += meat_of(kPig);
        out.meat = mul(meat, p.forecast_herd_low);
    }
    return out;
}

void FoodSystem::process(World& world, CastroFood& castro, std::vector<PersonId>& deaths) {
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    const FoodParams& p = data_.params;
    const SettlementId sid = castro.id;
    if (!world.settlements().contains(sid)) return;
    const std::span<const Person> all = world.people().all();
    const std::vector<PersonId> house_of = provisional_households(world, agenda_->data().params, demography_, today);
    std::vector<PersonId> ids;
    std::vector<std::vector<PersonId>> groups;
    for (const PersonId id : world.people().living()) {
        const PersonId h = house_of[id - 1];
        if (h == kNobody || all[id - 1].home != sid) continue;
        const auto it = std::lower_bound(ids.begin(), ids.end(), h);
        const auto at = static_cast<std::size_t>(it - ids.begin());
        if (it == ids.end() || *it != h) {
            ids.insert(it, h);
            groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
        }
        groups[at].push_back(id);
    }
    // Derived (not saved nor hashed): the groups of today, for the larder (ADR 0076).
    std::size_t processed_at = 0;
    while (processed_at < processed_.size() && processed_[processed_at].settlement != sid) ++processed_at;
    if (processed_at == processed_.size()) processed_.push_back(Processed{});
    processed_[processed_at].settlement = sid;
    processed_[processed_at].day = today;
    processed_[processed_at].groups = groups;
    processed_[processed_at].need.assign(groups.size(), 0);
    processed_[processed_at].units_x100.assign(groups.size(), 0);

    // Help to a house left with nothing (P118; 0016 §3, "la ayuda de parientes y
    // vecinos"): the house with most weeks of food, if it has more than
    // ayuda_semanas_minimas, gives it ayuda_dias days of its need. Moves food
    // between shares, so the ledger does not change.
    // P1658: a couple or a house given a place today, before anything moves food.
    if (arrivals_ != nullptr && arrivals_->enabled() && arrivals_->settlement() == sid) give_place(world, castro, groups);
    // E2c-2 (§16.4): the weekly help between kin, before P118 (the last resort).
    if (lending_ && p.ask_houses > 0 && today % 7 == 0) lend_week(world, castro, groups, ids);
    // E3 (§17.5): the weekly barter, after the help between kin, before P118.
    if (trade_ && p.trade_houses > 0 && p.trades_per_week > 0 && today % 7 == p.trade_weekday) {
        trade_week(world, castro, groups, ids);
    }
    // E4a (ADR 0092): the 115 of the day, after the barter (the state of the
    // morning of the departure, P1498), and a gift given back.
    if (outside_) {
        give_out_run(world, castro);
        give_back(world, castro);
    }
    if (p.help_days > 0) {
        std::vector<std::int64_t> stock(groups.size()), need_of_house(groups.size());
        for (std::size_t g = 0; g < groups.size(); ++g) {
            const std::vector<std::int64_t> u = member_units(world, data_, demography_, groups[g], today);
            for (std::size_t i = 0; i < groups[g].size(); ++i) {
                const Share& s = share(groups[g][i]);
                stock[g] += s.food + s.acorns + s.reserve;
                need_of_house[g] += u[i] * castro.unit_kcal / 100;
            }
        }
        for (std::size_t g = 0; g < groups.size(); ++g) {
            if (need_of_house[g] <= 0 || stock[g] >= need_of_house[g]) continue;
            std::size_t donor = groups.size();
            std::int64_t best = 0;  // weeks x 1000 above the minimum
            for (std::size_t d = 0; d < groups.size(); ++d) {
                if (d == g || need_of_house[d] <= 0) continue;
                const std::int64_t spare = stock[d] - need_of_house[d] * 7 * p.help_min_weeks;
                if (spare <= 0) continue;
                // spare * 1000 / week without the product (a corrupt save's stock overflowed it; the same integer).
                const std::int64_t week = need_of_house[d] * 7;
                const std::int64_t whole = std::min<std::int64_t>(spare / week, std::numeric_limits<std::int64_t>::max() / 2000);
                const std::int64_t weeks = whole * 1000 + (spare % week) * 1000 / week;
                if (weeks > best) {
                    best = weeks;
                    donor = d;
                }
            }
            if (donor == groups.size()) continue;
            const std::int64_t spare = stock[donor] - need_of_house[donor] * 7 * p.help_min_weeks;
            std::int64_t amount = std::min(spare, need_of_house[g] * p.help_days);
            stock[donor] -= amount;
            stock[g] += amount;
            world.record_event(event_kind::kFoodHelp, ids[donor], ids[g], amount);
            Share& to = share(groups[g].front());
            to.food += amount;
            // By class (E2a): what left the donor's food goes as it was; its
            // acorns as wild food and its reserve as grain of the founding mix.
            for (const PersonId id : groups[donor]) {
                Share& s = share(id);
                const std::int64_t taken = std::min(s.food, amount);
                s.food -= taken;
                food_classes::Classes moved{};
                food_classes::take_give(s.classes, taken, &moved);
                for (std::size_t k = 0; k < kClasses; ++k) to.classes[k] += moved[k];
                amount -= taken;
                if (amount == 0) break;
            }
            for (const PersonId id : groups[donor]) {
                Share& s = share(id);
                const std::int64_t taken = std::min(s.acorns, amount);
                s.acorns -= taken;
                to.classes[kClassWild] += taken;
                amount -= taken;
                if (amount == 0) break;
            }
            food_classes::Classes grain_mix = founding_mix();
            for (std::size_t k = 0; k < kClasses; ++k) {
                if (((static_cast<unsigned>(kGrainMask) >> k) & 1U) == 0) grain_mix[k] = 0;
            }
            for (const PersonId id : groups[donor]) {
                Share& s = share(id);
                const std::int64_t taken = std::min(s.reserve, amount);
                s.reserve -= taken;
                food_classes::add_mix(to.classes, taken, grain_mix);
                amount -= taken;
                if (amount == 0) break;
            }
        }
    }

    const auto seed_g_per_ha = [&](std::size_t crop) { return data_.seed_kg_per_ha(crop) * Fixed::from_int(1000); };
    const Fixed kcal_per_g = p.kcal_per_kg / Fixed::from_int(1000);
    const Fixed daily_loss = data_.economy.storage_loss_per_year.value / Fixed::from_int(kDaysPerYear);
    const std::int32_t year = weather_.year;
    FoodLedger& ledger = castro.ledger;
    const bool storm = world.stream(stream_key(kPurposeStorm, sid, static_cast<std::uint64_t>(static_cast<std::int64_t>(year))))
                           .chance(data_.climate.p_storm);
    if (storm && doy == data_.events[kStorm].day) world.record_event(event_kind::kWeather, sid, kStorm, year);

    const Norm n101 = norm(order_kind::kSpringSowing, sid, today);
    const Norm n102 = norm(order_kind::kRationing, sid, today);
    const Norm n104 = norm(order_kind::kHarvestEffort, sid, today);
    const Norm n106 = norm(order_kind::kHarvestStore, sid, today);
    const Norm n107 = norm(order_kind::kWinterSowing, sid, today);
    const Norm n108 = norm(order_kind::kAcornStore, sid, today);
    const Norm n109 = norm(order_kind::kWinteringStock, sid, today);
    const Norm n112 = norm(order_kind::kSolsticeFeast, sid, today);
    // The ration norm lasts its days, or until the first winter harvest after the vote.
    bool ration_norm = false;
    Fixed ration = Fixed::one();
    bool more_acorns = false;
    if (n102.found && n102.day > INT64_MIN / 2) {
        const std::int32_t vote_doy = date_from_days(world.config().start_year, n102.day).day_of_year;
        std::int64_t until = n102.params[2] > 0 ? n102.day + n102.params[2]
                                                : n102.day + days_until(vote_doy, p.day_harvest_winter);
        if (until == n102.day) until += kDaysPerYear;
        if (today < until) {
            ration_norm = n102.params[0] < 100 || n102.params[1] != 0;
            ration = Fixed::ratio(n102.params[0], 100);
            more_acorns = n102.params[1] != 0;
        }
    }
    const std::int64_t to_harvest = days_until(doy, p.day_harvest_winter);
    const bool shortage_window = in_window(doy, p.day_shortage_from, p.day_shortage_to);
    const Fixed spelt_default = default_mix(assembly_, order_kind::kWinterSowing, 1, 60);
    const Fixed millets_default = default_mix(assembly_, order_kind::kSpringSowing, 0, 76);
    const Fixed beans_default = default_mix(assembly_, order_kind::kSpringSowing, 1, 24);
    // The feast of the first pastures (§3.6 bis). The first day with food is
    // the arrival: the old castro sees the group off and the new houses spend
    // nothing (P149).
    const bool first_pastures = doy == p.day_first_pastures && ledger.person_days > 0;

    // P704: the castro's heads per mouth decide, for all its houses, at the
    // selection and the pig slaughter: below umbral_rehacer_rebano they
    // rebuild; above umbral_excedente_rebano they slaughter the same rate,
    // the one that leaves the castro there; in between, as always.
    std::array<std::int64_t, kSpecies> castro_heads{};
    std::int64_t castro_units = 0;
    CastroHerdPlan plan;
    const bool slaughter_day = doy == p.day_selection || doy == p.day_pig_slaughter;
    const std::int64_t norm109 = n109.found ? n109.params[0] : 0;
    if (slaughter_day) {
        for (std::size_t g = 0; g < groups.size(); ++g) {
            const std::vector<std::int64_t> u = member_units(world, data_, demography_, groups[g], today);
            for (std::size_t i = 0; i < groups[g].size(); ++i) {
                castro_units += u[i];
                for (std::size_t k = 0; k < kSpecies; ++k) castro_heads[k] += share(groups[g][i]).heads[k];
            }
        }
        plan = plan_castro_herd(data_, castro_heads, castro_units, castro.level);
    }
    const std::uint8_t castro_below = plan.below;
    const std::uint8_t castro_above = plan.above;
    std::array<std::int64_t, kSpecies> castro_left{};  // heads after today's slaughter (P744)
    std::uint8_t castro_kept = 0;
    std::uint8_t castro_surplus = 0;
    std::array<std::int64_t, kSpecies> castro_killed{};  // P1302: heads slaughtered today (Q32.32)
    std::vector<Fixed> eats;
    for (std::size_t g = 0; g < groups.size(); ++g) {
        const std::vector<PersonId>& members = groups[g];
        const PersonId house = ids[g];
        const std::vector<std::int64_t> units = member_units(world, data_, demography_, members, today);
        for (const std::int64_t u : units) {
            processed_[processed_at].need[g] += u * castro.unit_kcal / 100;
            processed_[processed_at].units_x100[g] += u;
        }
        std::int64_t need = 0;
        std::int64_t weight_sum = 0;
        for (const std::int64_t u : units) {
            need += u * castro.unit_kcal / 100;
            weight_sum += u;
        }
        Share t;
        std::int64_t last_shortage = INT64_MIN / 2;
        std::int64_t last_short_meal = INT64_MIN / 2;
        Fixed work_sum;
        std::int32_t workers = 0;
        for (const PersonId id : members) {
            const Share& s = share(id);
            t.food += s.food;
            for (std::size_t c = 0; c < kClasses; ++c) t.classes[c] += s.classes[c];
            t.acorns += s.acorns;
            t.reserve += s.reserve;
            for (std::size_t k = 0; k < kCrops; ++k) {
                t.seed_g[k] += s.seed_g[k];
                t.area_m2[k] += s.area_m2[k];
            }
            for (std::size_t k = 0; k < kSpecies; ++k) t.heads[k] += s.heads[k];
            last_shortage = std::max(last_shortage, s.last_shortage);
            last_short_meal = std::max(last_short_meal, s.last_short_meal);
            if (People::age_years(all[id - 1], today) >= agenda_->data().params.adult_age) {
                Fixed f = skills_ != nullptr ? work_factor(id) * skills_->yield_factor(id, skill_code::kField)
                                             : work_factor(id);
                // The rest of the morning (P379; 1 for whoever is rested).
                if (needs_ != nullptr) f = f * needs_->work_factor(world, id, agenda_code::kMorning);
                work_sum += f;
                ++workers;
            }
        }
        // What members brought yesterday from the zones (ADR 0055).
        if (zones_ != nullptr) {
            // P512, P592: the acorns go to the house's store up to
            // bellota_max_semanas of the house; what does not fit is eaten
            // fresh or roasted as the rest of the wild food, and the house is
            // full for this autumn (the zones read acorns_filled()).
            const std::int64_t acorn_cap = need * 7 * zones_->data().kinds[zone_code::kGather].acorn_max_weeks;
            bool filled = false;
            for (const PersonId id : members) {
                const std::int64_t kcal = zones_->delivered_kcal(id);
                t.food += kcal;
                t.classes[kClassWild] += kcal;
                ledger.wild += kcal;
                const std::int64_t acorns = zones_->delivered_acorns(id);
                if (acorns <= 0) continue;
                const std::int64_t stored = std::clamp<std::int64_t>(acorn_cap - t.acorns, 0, acorns);
                t.acorns += stored;
                ledger.acorns_gathered += stored;
                if (stored < acorns) {
                    t.food += acorns - stored;
                    t.classes[kClassWild] += acorns - stored;
                    ledger.wild += acorns - stored;
                    filled = true;
                }
            }
            if (filled) acorns_filled_.push_back(house);
        }
        // The meals of each member (P372-P373) and the need of those who eat:
        // with everyone at both meals, need_eaten == need and nothing changes.
        eats.clear();
        std::int64_t need_eaten = 0;
        for (std::size_t i = 0; i < members.size(); ++i) {
            const PersonId id = members[i];
            Fixed e = Fixed::one();
            if (needs_ != nullptr) {
                const Fixed dawn = needs_->data().params.breakfast_share;
                Fixed lunch = needs_->slept_away(id) ? Fixed::zero() : dawn;
                Fixed dinner = Fixed::one() - dawn;
                const SlotPlan* evening = agenda_->plan(id, agenda_code::kEvening);
                if (evening != nullptr && evening->place < agenda_->data().places.size() &&
                    !agenda_->data().places[evening->place].near_home) {
                    dinner = Fixed::zero();
                }
                // What the led person chose to eat of each meal (601).
                if (meals_day_ == today) {
                    for (const PersonMeal& m : meals_) {
                        if (m.id != id) continue;
                        Fixed& part = m.meal == 0 ? lunch : dinner;
                        part = part * Fixed::ratio(m.pct, 100);
                    }
                }
                e = lunch + dinner;
                e = std::clamp(e, Fixed::zero(), Fixed::one());
                // Away on an errand: they eat what they carried from the house.
                if (zones_ != nullptr && zones_->away(id, today)) e = Fixed::one();
            }
            eats.push_back(e);
            need_eaten += mul(units[i] * castro.unit_kcal / 100, e);
        }
        const Fixed persons = Fixed::from_int(static_cast<std::int32_t>(members.size()));
        // What leaves the food is counted on the total and taken from the
        // classes in the order of eating (E2a, P1061-P1062); `first`, a class
        // taken before the rest (the seed of a crop from its own grain).
        const auto from_food = [&](std::int64_t kcal, std::size_t first = kClasses, food_classes::Classes* out = nullptr) {
            const std::int64_t taken = std::min(kcal, t.food);
            t.food -= taken;
            food_classes::take_eat(t.classes, taken, first, out);
            return taken;
        };
        const auto heads = [&](std::size_t k) { return Fixed::from_raw(t.heads[k]); };
        // Grams of grain worth `kcal` (rounded down; the remainder is lost to the ledger
        // as seed_from_food, which counts kcal, so it stays exact).
        const auto grams_of = [&](std::int64_t kcal) -> std::int64_t {
            return p.kcal_per_kg > Fixed::zero() ? kcal * 1000 / p.kcal_per_kg.floor_int() : 0;
        };

        // Storage losses.
        for (std::int64_t* stock : {&t.food, &t.acorns, &t.reserve}) {
            const std::int64_t lost = mul(*stock, daily_loss);
            *stock -= lost;
            ledger.lost_storage += lost;
            // The same share for every class (P1087).
            if (stock == &t.food) food_classes::take_share(t.classes, lost, 0xFF);
        }
        // Livestock: replacement, milk, meat.
        // The births make up for what the default selection takes (P123: a
        // stationary replacement). The selection kills sacrificio_anual of the
        // herd it finds in autumn, births included, so the spring adds
        // s / (1 - s) of the herd: (1 + s / (1 - s)) x (1 - s) = 1. Adding s
        // (as until ADR 0067) left (1 + s)(1 - s) = 1 - s^2 a year: the sheep
        // and goats lost 9 % a year, the cattle 2 %, the pigs 64 %.
        if (doy == p.day_births) {
            for (std::size_t k = 0; k < kSpecies; ++k) {
                const Fixed s = data_.species[k].slaughter_share;
                if (s >= Fixed::one()) continue;  // a herd slaughtered whole every year is not replaced
                t.heads[k] += (heads(k) * s / (Fixed::one() - s)).raw();
            }
        }
        std::int64_t milk_day = 0;
        std::int64_t milk_in = 0;  // today's milk (P1086)
        {
            Fixed litres_kcal;
            for (std::size_t k = 0; k < kSpecies; ++k) {
                const SpeciesFood& s = data_.species[k];
                litres_kcal += heads(k) * s.births_per_head * s.milk_litres_per_birth * s.kcal_per_litre;
            }
            milk_day = (litres_kcal / Fixed::from_int(p.day_milk_to - p.day_milk_from + 1)).floor_int();
        }
        // Stage 4a of C1 (P779): «Atentos» gathers the herd earlier and lets
        // it out later: the milk of the castro with the defence × its pasto.
        if (conflicts_ != nullptr && conflicts_->defence_on() && conflicts_->settlement() == castro.id &&
            neighbours_ != nullptr && neighbours_->pasture() < Fixed::one()) {
            milk_day = mul(milk_day, neighbours_->pasture());
        }
        // The mountain (ADR 0075, P818): the pasture of last month.
        if (mountain_ != nullptr && mountain_->enabled_for(castro.id)) {
            const Fixed pasture = mountain_->pasture_factor(castro.id);
            if (pasture != Fixed::one()) milk_day = mul(milk_day, pasture);
        }
        if (in_window(doy, p.day_milk_from, p.day_milk_to)) {
            const std::int64_t milk = milk_day;
            t.food += milk;
            t.classes[kClassMilk] += milk;
            milk_in = milk;
            ledger.milk += milk;
        }
        // P694, P704: with the castro below umbral_rehacer_rebano of its level
        // of a species, every house slaughters only what lets that species
        // grow, this year, its crecimiento_maximo: 1 - (1 + g)(1 - s) (the
        // births of the spring added s / (1 - s)), or more if that would
        // take the castro past its level (P708); unless it went short of
        // food in the last dias_falta_rebano days: first it eats. Above
        // umbral_excedente_rebano, every house the castro's surplus rate. The
        // norm 109 adds as always.
        std::uint8_t short_of_food = 0;
        const auto slaughter = [&](std::size_t k) {
            const SpeciesFood& s = data_.species[k];
            Fixed base = s.slaughter_share;
            const auto bit = static_cast<std::uint8_t>(1U << k);
            if ((castro_below & bit) != 0) {
                if (today - last_short_meal < p.rebuild_want_days) {
                    short_of_food = static_cast<std::uint8_t>(short_of_food | bit);
                } else {
                    castro_kept = static_cast<std::uint8_t>(castro_kept | bit);
                    base = plan.rate[k];
                }
            } else if ((castro_above & bit) != 0) {
                castro_surplus = static_cast<std::uint8_t>(castro_surplus | bit);
                base = plan.rate[k];
            }
            const Fixed rate = with_norm109(base, norm109);
            const Fixed killed = heads(k) * rate;
            t.heads[k] -= killed.raw();
            castro_killed[k] += killed.raw();
            const std::int64_t meat = (killed * s.meat_kg_per_head * s.kcal_per_kg_meat).floor_int();
            t.food += meat;
            t.classes[kClassMeat] += meat;
            ledger.meat += meat;
        };
        if (doy == p.day_selection) {
            for (const std::size_t k : {kCattle, kSheep, kGoat}) slaughter(k);
        }
        if (doy == p.day_pig_slaughter) slaughter(kPig);
        if (slaughter_day) {
            for (std::size_t k = 0; k < kSpecies; ++k) castro_left[k] += t.heads[k];
        }
        if (short_of_food != 0) {
            world.record_event(event_kind::kHerdRebuild, house, sid, herd_value::rebuild(0, short_of_food));
        }

        // The fire that escaped yesterday (M1c, ADR 0075): a part of the winter
        // cereal in the ground of the house, chamuscado.
        if (mountain_ != nullptr && mountain_->enabled_for(sid)) {
            if (const std::int32_t lost = mountain_->burnt_sown(world, sid, members); lost > 0) {
                for (const std::size_t crop : {kSpelt, kBarley}) t.area_m2[crop] -= t.area_m2[crop] * lost / 1000;
            }
        }

        // Sowing: the seed kept; short seed out of the food, spare seed back to it.
        const auto sow = [&](std::size_t crop, Fixed hectares) {
            std::int64_t want = mul(1, hectares * seed_g_per_ha(crop));
            const std::int64_t seed_per_ha = seed_g_per_ha(crop).floor_int();
            if (t.seed_g[crop] < want) {
                // §16.2 (E2c): the seed of a crop comes only from the grain of
                // that crop; without enough, the house sows less (event 95).
                const std::int64_t short_g = want - t.seed_g[crop];
                const std::int64_t needed = mul(short_g, kcal_per_g);
                const std::int64_t kcal = std::min(needed, std::max<std::int64_t>(0, t.classes[crop]));
                t.food -= kcal;
                t.classes[crop] -= kcal;
                ledger.seed_from_food += kcal;
                t.seed_g[crop] += grams_of(kcal);
                if (kcal < needed && seed_per_ha > 0) {
                    const std::int64_t lost = (want - t.seed_g[crop]) * kM2PerHa / seed_per_ha;
                    if (lost > 0) world.record_event(event_kind::kSownLess, house, static_cast<std::uint32_t>(crop), lost);
                }
                want = std::min(want, t.seed_g[crop]);
            }
            t.area_m2[crop] += seed_per_ha > 0 ? want * kM2PerHa / seed_per_ha : 0;
            t.seed_g[crop] -= want;
            const std::int64_t spare_kcal = mul(t.seed_g[crop], kcal_per_g);
            t.seed_g[crop] = 0;
            t.food += spare_kcal;
            t.classes[crop] += spare_kcal;
            ledger.seed_to_food += spare_kcal;
        };
        const auto pct = [](const Norm& n, std::size_t i, std::int64_t fallback) {
            return Fixed::ratio(n.found ? n.params[i] : fallback, 100);
        };
        // One definition of the area sown (sowing_area; the larder reads it
        // through planned_area, E1 of the economy).
        if (doy == p.day_sow_beans) sow(kBean, sowing_area(world, sid, members, kBean, n101, n106, n107));
        if (doy == p.day_sow_millets) {
            sow(kMillet, sowing_area(world, sid, members, kMillet, n101, n106, n107));
            sow(kFoxtail, sowing_area(world, sid, members, kFoxtail, n101, n106, n107));
        }
        if (doy == p.day_sow_winter) {
            sow(kSpelt, sowing_area(world, sid, members, kSpelt, n101, n106, n107));
            sow(kBarley, sowing_area(world, sid, members, kBarley, n101, n106, n107));
        }

        // Harvests.
        const auto harvest = [&](std::size_t crop, Fixed keep_ha) {
            if (t.area_m2[crop] <= 0) return;
            Fixed m = Fixed::one();
            for (std::size_t e = 0; e < kStorm; ++e) {
                if (!weather_.has(e) || e == kHarvestRain) continue;
                m = m * data_.response[crop][e];
            }
            if (weather_.has(kHarvestRain)) {
                // The part reaped in time: effort (proposal 104) and the house's work factor.
                Fixed factor = Fixed::one();
                if (n104.found && n104.params[0] == 0) factor = p.harvest_loss_no_effort;
                else if (n104.found && n104.params[1] == 0) factor = p.harvest_loss_all_days;
                if (workers > 0 && work_sum > Fixed::zero()) factor = factor * Fixed::from_int(workers) / work_sum;
                const Fixed loss = std::clamp((Fixed::one() - data_.response[crop][kHarvestRain]) * factor,
                                              Fixed::zero(), Fixed::one());
                m = m * (Fixed::one() - loss);
            }
            if (storm && world.stream(stream_key(kPurposeStormHouse, house, static_cast<std::uint64_t>(static_cast<std::int64_t>(year))))
                             .chance(data_.climate.storm_house_share)) {
                m = m * data_.response[crop][kStorm];
            }
            // P1194: the noise in four parts (the looks at the field see the first three).
            Fixed noise = Fixed::one();
            for (const Fixed part : noise_parts(world, house, year, crop)) noise += part;
            noise = std::clamp(noise, Fixed::lit(0.5), Fixed::lit(1.5));
            // The first harvest of a field taken with brambles (ADR 0075, P817).
            if (mountain_ != nullptr && mountain_->enabled_for(sid)) {
                const Fixed first = mountain_->harvest_factor(sid, members);
                if (first < Fixed::one()) m = m * first;
            }
            const CropYield yield = crop_yield(t.area_m2[crop], m, noise, keep_ha, crop);
            const Fixed kg = yield.kg;
            t.area_m2[crop] = 0;
            t.seed_g[crop] += yield.keep_g;
            const std::int64_t kcal = yield.kcal;
            t.food += kcal;
            t.classes[crop] += kcal;
            ledger.harvested += kcal;
            world.record_event(event_kind::kHarvest, house, static_cast<std::uint32_t>(crop), kg.floor_int());
            harvested_today_.push_back(Harvested{house, static_cast<std::uint8_t>(crop), m * noise});
        };
        if (doy == p.day_harvest_winter) {
            const Fixed extra = Fixed::one() + pct(n106, 1, 0);
            const Fixed ha = persons * p.winter_area_per_person * extra;
            harvest(kSpelt, ha * spelt_default);
            harvest(kBarley, ha * (Fixed::one() - spelt_default));
            // A reserve for a bad year (proposal 106, p0 weeks), topped up from the food.
            // What is not set aside (106 b, "lo justo") stays in the house's food,
            // with its storage losses, and is eaten in its turn (P152); a reserve
            // already set aside is not undone.
            const std::int64_t target = need * 7 * (n106.found ? n106.params[0] : 0);
            if (t.reserve < target) {
                const std::int64_t moved = std::min(target - t.reserve, t.food);
                t.food -= moved;
                t.reserve += moved;
                // Set aside from the grain, in proportion (§16.2); the rest in
                // the order of eating.
                const std::int64_t grain = food_classes::take_share(t.classes, moved, kGrainMask);
                food_classes::take_eat(t.classes, moved - grain);
            }
            if (n106.found && n106.params[2] != 0 && p.harvest_feast_days > 0) {
                const std::int64_t eaten = from_food(need * p.harvest_feast_days);
                ledger.feasts += eaten;
                world.record_event(event_kind::kFeast, house, kHarvestFeast, eaten);
            }
        }
        if (doy == p.day_harvest_beans) harvest(kBean, persons * p.spring_area_per_person * beans_default);
        if (doy == p.day_harvest_millets) {
            const Fixed ha = persons * p.spring_area_per_person * millets_default;
            harvest(kMillet, ha * p.millet_share);
            harvest(kFoxtail, ha * (Fixed::one() - p.millet_share));
        }
        if (doy == p.day_acorns && n108.found) {
            const std::int64_t gathered = need * 7 * n108.params[0];
            t.acorns += gathered;
            ledger.acorns_gathered += gathered;
        }
        if (doy == p.day_solstice_feast && n112.found && n112.params[0] > 0) {
            const std::int64_t eaten = from_food(need * n112.params[0]);
            ledger.feasts += eaten;
            world.record_event(event_kind::kFeast, house, kSolsticeFeast, eaten);
        }

        // The ration of the day.
        std::int32_t max_hunger = 0;
        for (const PersonId id : members) max_hunger = std::max(max_hunger, share(id).hunger);
        const std::int64_t stock = t.food + t.acorns + t.reserve;
        // The reserve for a bad year does not count when the house decides to
        // ration itself or declares a shortage (P151): who sets one aside
        // tightens the belt earlier. It is still eaten, last.
        const std::int64_t free_stock = t.food + t.acorns;
        const Fixed planned = ration_norm ? ration : Fixed::one();
        const std::int64_t horizon = to_harvest + static_cast<std::int64_t>(p.shortage_margin_weeks) * 7;
        // The house counts on the milk still to come before the harvest.
        const std::int64_t milk_from = std::max<std::int64_t>(doy + 1, p.day_milk_from);
        const std::int64_t milk_to = std::min<std::int64_t>(doy + horizon, p.day_milk_to);
        const std::int64_t milk_ahead = milk_to >= milk_from ? milk_day * (milk_to - milk_from + 1) : 0;
        const bool short_stock = free_stock + milk_ahead < mul(need, planned) * horizon;
        Fixed r = planned;
        bool acorns_first = more_acorns;
        if (!ration_norm && short_stock && shortage_window) {
            // What the houses do on their own (dilemma 1, default): racion_propia,
            // or racion_propia_minima if even that will not last to the harvest.
            r = free_stock + milk_ahead < mul(need, p.own_ration) * horizon ? p.own_ration_min : p.own_ration;
            acorns_first = true;
        }
        if (shortage_window && (short_stock || max_hunger >= p.hunger_low_days) &&
            today - last_shortage >= p.days_between_shortages) {
            last_shortage = today;
            const std::int64_t weeks_x10 = need > 0 ? stock * 10 / (need * 7) : 0;
            world.record_event(event_kind::kFoodShortage, house, sid, weeks_x10);
        }
        if (first_pastures) {
            // Half a day of house food, only if the house is not rationing on
            // its own nor in the dilemma 1; otherwise "with what there is every day".
            const bool can = r >= Fixed::one() && today - last_shortage >= p.days_between_shortages;
            const std::int64_t eaten = can ? from_food(mul(need, p.first_pastures_days)) : 0;
            ledger.feasts += eaten;
            world.record_event(event_kind::kFeast, house, kFirstPasturesFeast, eaten);
        }
        // P1196 (E2c): the milk of the day is not rationed: the house eats the
        // greater of its ration and today's milk, never more than its need,
        // and the milk comes before the acorns; what is left of it spoils at
        // the end of the day (below).
        const std::int64_t target = std::max(mul(need_eaten, r), std::min(milk_in, need_eaten));
        const std::int64_t milk_first = std::min(std::max<std::int64_t>(0, t.classes[kClassMilk]), target);
        const Fixed acorn_share = acorns_first ? p.acorn_ration_share : data_.economy.acorn_energy_share.value;
        std::int64_t eaten_acorns = std::min(t.acorns, mul(target - milk_first, acorn_share));
        t.acorns -= eaten_acorns;
        std::int64_t eaten = eaten_acorns + from_food(target - eaten_acorns, kClasses, &eaten_today_);
        const std::int64_t more = std::min(t.acorns, target - eaten);
        t.acorns -= more;
        eaten_acorns += more;
        eaten += more;
        const std::int64_t from_reserve = std::min(t.reserve, target - eaten);
        t.reserve -= from_reserve;
        eaten += from_reserve;
        std::int64_t seed_kcal = 0;
        if (eaten < target && shortage_window && today - last_shortage < p.days_between_shortages) {
            // Part of the spring seed (dilemma 1, default): down to what the house would sow.
            const Fixed floor_share = Fixed::one() - p.edible_seed_share;
            const Fixed spring_ha = persons * p.spring_area_per_person;
            const std::array<std::pair<std::size_t, Fixed>, 3> crops = {
                std::pair{kMillet, spring_ha * millets_default * p.millet_share},
                std::pair{kFoxtail, spring_ha * millets_default * (Fixed::one() - p.millet_share)},
                std::pair{kBean, spring_ha * beans_default}};
            std::int64_t eaten_g = 0;
            for (const auto& [crop, ha] : crops) {
                const std::int64_t floor_g = mul(1, ha * seed_g_per_ha(crop) * floor_share);
                const std::int64_t spare_g = std::max<std::int64_t>(0, t.seed_g[crop] - floor_g);
                const std::int64_t want_g = grams_of(target - eaten - seed_kcal) + 1;
                const std::int64_t g_taken = std::min(spare_g, want_g);
                if (g_taken <= 0) continue;
                t.seed_g[crop] -= g_taken;
                eaten_g += g_taken;
                seed_kcal += std::min(mul(g_taken, kcal_per_g), target - eaten - seed_kcal);
            }
            if (eaten_g > 0) world.record_event(event_kind::kSeedEaten, house, sid, eaten_g);
        }
        // P694: the house went short today (it ate less than its need).
        if (eaten + seed_kcal < need_eaten) last_short_meal = today;
        ledger.eaten += eaten;
        ledger.eaten_acorns += eaten_acorns;
        ledger.eaten_seed += seed_kcal;
        ledger.need += need;
        ledger.person_days += static_cast<std::int64_t>(members.size());
        // Hunger and its deaths (P106, with the ration of each one, P374), then
        // the split of the totals by units.
        if (ate_.size() < all.size()) ate_.resize(all.size(), 100);
        std::int32_t hunger_after = 0;
        for (std::size_t i = 0; i < members.size(); ++i) {
            const PersonId id = members[i];
            const Fixed e = eats[i];
            bool hungry = false;
            if (need_eaten > 0) {
                hungry = need > 0 && mul(eaten + seed_kcal, e) < mul(need_eaten, p.hunger_threshold);
            } else {
                hungry = need > 0 && r * e < p.hunger_threshold;
            }
            const Fixed own = r * e;
            Share& s = share(id);
            s.hunger = hungry ? s.hunger + 1 : std::max(0, s.hunger - 1);
            hunger_after = std::max(hunger_after, s.hunger);
            s.ration_pct = static_cast<std::int32_t>(mul(100, own + Fixed::from_raw(1)));
            ate_[id - 1] = static_cast<std::uint8_t>(std::clamp<std::int64_t>(mul(100, own + Fixed::from_raw(1)), 0, 100));
            s.last_shortage = last_shortage;
            s.last_short_meal = last_short_meal;
            s.house = house;
            // P1853 (economia.md §20.2): the background mortality x (1 + k x weight of the age), k by the
            // stretch of the counter (low, middle, long); this adds the k x weight part.
            const Fixed k = hunger_k(s.hunger);
            if (k <= Fixed::zero() || demography_ == nullptr) continue;
            const std::int64_t age = People::age_years(all[id - 1], today);
            const Fixed q = demography_->params().annual_q(age);
            const Fixed chance = q * k * data_.hunger_weight(age) / Fixed::from_int(kDaysPerYear);
            if (world.stream(stream_key(kPurposeHunger, id, static_cast<std::uint64_t>(today))).chance(chance)) {
                deaths.push_back(id);
            }
        }
        // P1861: the house reaches the middle or the long hunger (nobody of it was there before).
        for (const auto& [days, stretch] : {std::pair{p.hunger_mid_days, 2}, std::pair{p.hunger_long_days, 3}}) {
            if (hunger_after >= days && max_hunger < days) world.record_event(event_kind::kHungerHouse, house, sid, stretch);
        }
        const auto put = [&](auto field_of) {
            const std::int64_t total = field_of(t);
            split(total, units, weight_sum, [&](std::size_t i, std::int64_t part) { field_of(share(members[i])) = part; });
        };
        // P1196: what is left of the milk at the end of the day spoils (in E2
        // there is no cheese nor butter); a loss of the store.
        if (t.classes[kClassMilk] > 0) {
            const std::int64_t spoilt = t.classes[kClassMilk];
            milk_spare_today_ += spoilt;
            t.classes[kClassMilk] = 0;
            t.food -= spoilt;
            ledger.lost_storage += spoilt;
        }
#ifndef NDEBUG
        assert(food_classes::total(t.classes) == t.food);
        for (const std::int64_t v : t.classes) assert(v >= 0);
#endif
        put([](Share& s) -> std::int64_t& { return s.food; });
        put_classes(members, t.classes);
        put([](Share& s) -> std::int64_t& { return s.acorns; });
        put([](Share& s) -> std::int64_t& { return s.reserve; });
        for (std::size_t k = 0; k < kCrops; ++k) {
            put([k](Share& s) -> std::int64_t& { return s.seed_g[k]; });
            put([k](Share& s) -> std::int64_t& { return s.area_m2[k]; });
        }
        for (std::size_t k = 0; k < kSpecies; ++k) put([k](Share& s) -> std::int64_t& { return s.heads[k]; });
    }
    // P1302 (calidad 0082 e): the heads slaughtered today, told every slaughter day.
    if (slaughter_day) {
        std::array<std::int64_t, kSpecies> killed{};
        std::int64_t any = 0;
        for (std::size_t k = 0; k < kSpecies; ++k) {
            killed[k] = whole_heads(castro_killed[k]);
            any += killed[k];
        }
        if (any > 0) world.record_event(event_kind::kHerdSlaughter, kNobody, sid, herd_value::pack(killed, 0));
    }
    // P704: one line for the castro per species (the houses that went short
    // have their own, above).
    // P741, P744: with the norm 109, whether the rate went above s, and the
    // heads left.
    if (castro_kept != 0 || castro_surplus != 0) {
        std::uint8_t above_usual = 0;
        std::array<std::int64_t, kSpecies> left{};
        for (std::size_t k = 0; k < kSpecies; ++k) {
            left[k] = whole_heads(castro_left[k]);
            if (with_norm109(plan.rate[k], norm109) > data_.species[k].slaughter_share) {
                above_usual = static_cast<std::uint8_t>(above_usual | (1U << k));
            }
        }
        if (castro_kept != 0) {
            world.record_event(event_kind::kHerdRebuild, kNobody, sid,
                               herd_value::castro_day(castro_kept, static_cast<std::uint8_t>(above_usual & castro_kept), norm109, left));
        }
        if (castro_surplus != 0) {
            world.record_event(event_kind::kHerdSurplus, kNobody, sid,
                               herd_value::castro_day(castro_surplus, static_cast<std::uint8_t>(above_usual & castro_surplus), norm109, left));
        }
    }
}

std::uint64_t FoodSystem::state_hash() const noexcept {
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, settlements_.size());
    for (const CastroFood& c : settlements_) {
        h = hash_mix(h, c.id);
        h = hash_mix(h, static_cast<std::uint64_t>(c.unit_kcal));
        const FoodLedger& l = c.ledger;
        for (const std::int64_t v : {l.initial, l.harvested, l.milk, l.meat, l.acorns_gathered, l.seed_to_food, l.eaten,
                                     l.eaten_acorns, l.eaten_seed, l.lost_storage, l.feasts, l.seed_from_food,
                                     l.departed, l.need, l.person_days, l.hunger_deaths, l.arrived}) {
            h = hash_mix(h, static_cast<std::uint64_t>(v));
        }
        // Only when there is some (ADR 0055): worlds without zones keep their hashes.
        if (l.wild != 0) h = hash_mix(h, static_cast<std::uint64_t>(l.wild));
        // The herd of the house (P692-P694).
        for (const std::int64_t v : c.level) h = hash_mix(h, static_cast<std::uint64_t>(v));
        for (const HerdLedger::Heads* a : {&c.herd.died_lost, &c.herd.moved_lost, &c.herd.to_kin, &c.herd.to_castro,
                                           &c.herd.dowry_out, &c.herd.dowry_in}) {
            for (const std::int64_t v : *a) h = hash_mix(h, static_cast<std::uint64_t>(v));
        }
    }
    h = hash_mix(h, has_weather_ ? 1U : 0U);
    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(weather_.year)));
    h = hash_mix(h, weather_.wet ? 1U : 0U);
    h = hash_mix(h, weather_.events);
    h = hash_mix(h, static_cast<std::uint64_t>(weather_.joint.raw()));
    h = hash_mix(h, weather_.year_class);
    h = hash_mix(h, forced_year_);
    h = hash_mix(h, forced_events_);
    h = hash_mix(h, shares_.size());
    for (const Share& s : shares_) {
        h = hash_mix(h, static_cast<std::uint64_t>(s.food));
        for (const std::int64_t v : s.classes) h = hash_mix(h, static_cast<std::uint64_t>(v));
        h = hash_mix(h, static_cast<std::uint64_t>(s.acorns));
        h = hash_mix(h, static_cast<std::uint64_t>(s.reserve));
        for (const std::int64_t v : s.seed_g) h = hash_mix(h, static_cast<std::uint64_t>(v));
        for (const std::int64_t v : s.area_m2) h = hash_mix(h, static_cast<std::uint64_t>(v));
        for (const std::int64_t v : s.heads) h = hash_mix(h, static_cast<std::uint64_t>(v));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(s.hunger)));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(s.ration_pct)));
        h = hash_mix(h, static_cast<std::uint64_t>(s.last_shortage));
        h = hash_mix(h, static_cast<std::uint64_t>(s.last_short_meal));
        h = hash_mix(h, s.house);
    }
    // E2c-2: only when there is some (worlds without loans keep their hashes).
    if (!debts_.empty() || !repaid_.empty() || next_debt_ > 1 || !told_.empty() || !waits_.empty()) {
        h = hash_mix(h, waits_.size());
        for (const AskWait& w : waits_) {
            h = hash_mix(h, w.asker);
            h = hash_mix(h, w.asked);
            h = hash_mix(h, static_cast<std::uint64_t>(w.day));
        }
        h = hash_mix(h, told_.size());
        for (const PersonId id : told_) h = hash_mix(h, id);
        if (!ordered_.empty()) {  // E2d: only with an errand 900 (the hashes of before keep)
            h = hash_mix(h, ordered_.size());
            for (const std::uint32_t id : ordered_) h = hash_mix(h, id);
        }
        h = hash_mix(h, next_debt_);
        h = hash_mix(h, debts_.size());
        for (const Debt& d : debts_) {
            for (const std::uint64_t v : {std::uint64_t{d.id}, std::uint64_t{d.settlement}, static_cast<std::uint64_t>(d.given),
                                          static_cast<std::uint64_t>(d.left), static_cast<std::uint64_t>(d.day), std::uint64_t{d.grade},
                                          std::uint64_t{d.food_class}, std::uint64_t{d.could ? 1U : 0U}, std::uint64_t{d.overdue ? 1U : 0U}}) {
                h = hash_mix(h, v);
            }
            for (const auto* list : {&d.lender, &d.borrower}) {
                h = hash_mix(h, list->size());
                for (const PersonId id : *list) h = hash_mix(h, id);
            }
        }
        h = hash_mix(h, repaid_.size());
        for (const RepaidBond& r : repaid_) {
            h = hash_mix(h, static_cast<std::uint64_t>(r.day));
            for (const auto* list : {&r.a, &r.b}) {
                h = hash_mix(h, list->size());
                for (const PersonId id : *list) h = hash_mix(h, id);
            }
        }
    }
    h = hash_mix(h, forced_.size());
    for (const ForcedNorm& f : forced_) {
        h = hash_mix(h, static_cast<std::uint64_t>(f.day));
        h = hash_mix(h, f.settlement);
        h = hash_mix(h, f.kind);
        for (const std::int64_t v : f.params) h = hash_mix(h, static_cast<std::uint64_t>(v));
    }
    if (trade_) h = hash_mix(h, 0x45335452U);  // E3 on (the hashes without it keep)
    // E4a: from the first 115 carried out (the hashes without one keep, E-M36).
    if (outside_ && give_outs_ > 0) {
        h = hash_mix(h, 0x45344120U);
        h = hash_mix(h, give_outs_);
        for (const CastroFood& c : settlements_) h = hash_mix(h, static_cast<std::uint64_t>(c.ledger.received));
    }
    return h;
}

void FoodSystem::save(Writer& out) const {
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    for (const CastroFood& c : settlements_) {
        out.u32(c.id);
        out.i64(c.unit_kcal);
        const FoodLedger& l = c.ledger;
        for (const std::int64_t v : {l.initial, l.harvested, l.milk, l.meat, l.acorns_gathered, l.seed_to_food, l.eaten,
                                     l.eaten_acorns, l.eaten_seed, l.lost_storage, l.feasts, l.seed_from_food,
                                     l.departed, l.need, l.person_days, l.hunger_deaths, l.arrived}) {
            out.i64(v);
        }
    }
    if (settlements_.empty()) return;  // a world without food: the block stays minimal
    out.boolean(has_weather_);
    out.i32(weather_.year);
    out.boolean(weather_.wet);
    out.u32(weather_.events);
    out.i64(weather_.joint.raw());
    out.u8(weather_.year_class);
    out.u8(forced_year_);
    out.u32(forced_events_);
    out.u32(static_cast<std::uint32_t>(shares_.size()));
    for (const Share& s : shares_) {
        out.i64(s.food);
        out.i64(s.acorns);
        out.i64(s.reserve);
        for (const std::int64_t v : s.seed_g) out.i64(v);
        for (const std::int64_t v : s.area_m2) out.i64(v);
        for (const std::int64_t v : s.heads) out.i64(v);
        out.i32(s.hunger);
        out.i32(s.ration_pct);
        out.i64(s.last_shortage);
    }
    out.u32(static_cast<std::uint32_t>(forced_.size()));
    for (const ForcedNorm& f : forced_) {
        out.i64(f.day);
        out.u32(f.settlement);
        out.u32(f.kind);
        for (const std::int64_t v : f.params) out.i64(v);
    }
    // At the end (a block of before ends earlier or with section 1, the wild
    // food of the zones, ADR 0055): section 2 = the wild food and the herd of
    // the house (P692-P694); section 3 = section 2 and the classes of each
    // share (E2a, §16.2).
    const bool lending_state = !debts_.empty() || !repaid_.empty() || next_debt_ > 1 || !told_.empty() || !waits_.empty();
    // Section 5 (E3): section 4 always written, then the barter's flags.
    // Section 6 (E4a): section 5 always written (its flags may be 0), then the E4's.
    out.u8(outside_ ? 6 : trade_ ? 5 : lending_state ? 4 : 3);
    for (const CastroFood& c : settlements_) {
        out.i64(c.ledger.wild);
        for (const std::int64_t v : c.level) out.i64(v);
        for (const HerdLedger::Heads* a : {&c.herd.died_lost, &c.herd.moved_lost, &c.herd.to_kin, &c.herd.to_castro,
                                           &c.herd.dowry_out, &c.herd.dowry_in}) {
            for (const std::int64_t v : *a) out.i64(v);
        }
    }
    for (const Share& s : shares_) {
        out.i64(s.last_short_meal);
        out.u32(s.house);
    }
    for (const Share& s : shares_) {
        for (const std::int64_t v : s.classes) out.i64(v);
    }
    // Section 4 (E2c-2): the debts and the loans paid back, only if any.
    if (lending_state || trade_ || outside_) {
        const auto list = [&](const std::vector<PersonId>& ids) {
            out.u32(static_cast<std::uint32_t>(ids.size()));
            for (const PersonId id : ids) out.u32(id);
        };
        out.u32(next_debt_);
        out.u32(static_cast<std::uint32_t>(debts_.size()));
        for (const Debt& d : debts_) {
            out.u32(d.id);
            out.u32(d.settlement);
            list(d.lender);
            list(d.borrower);
            out.i64(d.given);
            out.i64(d.left);
            out.i64(d.day);
            out.u8(d.grade);
            out.u8(d.food_class);
            out.boolean(d.could);
            out.boolean(d.overdue);
        }
        out.u32(static_cast<std::uint32_t>(repaid_.size()));
        for (const RepaidBond& r : repaid_) {
            list(r.a);
            list(r.b);
            out.i64(r.day);
        }
        // P1251, at the end of section 4 (a section 4 without it loads).
        out.u32(static_cast<std::uint32_t>(told_.size()));
        for (const PersonId id : told_) out.u32(id);
        // P1254, after it (a section 4 without it loads).
        out.u32(static_cast<std::uint32_t>(waits_.size()));
        for (const AskWait& w : waits_) {
            out.u32(w.asker);
            out.u32(w.asked);
            out.i64(w.day);
        }
        // E2d, after it (a section 4 without it loads): the debts of your errand 900.
        out.u32(static_cast<std::uint32_t>(ordered_.size()));
        for (const std::uint32_t id : ordered_) out.u32(id);
    }
    if (trade_ || outside_) out.u8(trade_ ? 1 : 0);  // section 5: bit 0, the barter on
    if (outside_) {  // section 6: the E4 on, the 115 carried out and what neighbours gave back
        out.u8(1);
        out.u32(give_outs_);
        for (const CastroFood& c : settlements_) out.i64(c.ledger.received);
    }
}

bool FoodSystem::load(Reader& in) {
    processed_.clear();  // derived: the groups of a day of the world before
    forecast_cache_.clear();
    children_.clear();  // derived: the children index of the world before
    children_seen_ = 0;
    // The meals of a led person belong to one day of this world (601).
    meals_.clear();
    meals_day_ = -1;
    // So do the answers of 905 and the request of the day (Una vida).
    lend_answers_.clear();
    lend_answers_day_ = -1;
    life_ask_ = LifeAsk{};
    life_ask_day_ = -1;
    // And the table of E3c (914, the offer to her house, the counter-offers of the day).
    trade_answers_.clear();
    trade_answers_day_ = -1;
    life_offer_ = LifeOffer{};
    life_offer_day_ = -1;
    counters_.clear();
    counter_day_ = -1;
    table_log_.clear();
    table_log_day_ = -1;
    constexpr std::uint32_t kMaxCount = 10'000'000;
    // Bounds that keep every sum of the system far from overflowing.
    constexpr std::int64_t kMaxLedger = std::int64_t{1} << 58;
    constexpr std::int64_t kMaxAmount = 1'000'000'000'000'000;  // kcal, g or m2
    // Fixed raw: 4096 heads a share (2^47 overflowed the classes of the milk;
    // found by the robustness of E3).
    constexpr std::int64_t kMaxHeads = std::int64_t{1} << 44;
    const std::uint32_t count = in.u32();
    if (!in.ok() || count > 100000) return false;
    std::vector<CastroFood> castros(count);
    for (CastroFood& c : castros) {
        c.id = in.u32();
        c.unit_kcal = in.i64();
        FoodLedger& l = c.ledger;
        for (std::int64_t* v : {&l.initial, &l.harvested, &l.milk, &l.meat, &l.acorns_gathered, &l.seed_to_food, &l.eaten,
                                &l.eaten_acorns, &l.eaten_seed, &l.lost_storage, &l.feasts, &l.seed_from_food,
                                &l.departed, &l.need, &l.person_days, &l.hunger_deaths, &l.arrived}) {
            *v = in.i64();
            if (*v < 0 || *v > kMaxLedger) return false;
        }
        if (!in.ok() || c.id == kNoSettlement || c.unit_kcal <= 0 || c.unit_kcal > 100000) return false;
    }
    for (std::size_t i = 1; i < castros.size(); ++i) {
        if (castros[i - 1].id >= castros[i].id) return false;
    }
    YearWeather weather;
    bool has_weather = false;
    std::uint8_t forced_year = kAnyYear;
    std::uint32_t forced_events = 0;
    std::vector<Share> shares;
    std::vector<ForcedNorm> forced;
    bool classes_read = false;
    std::vector<Debt> debts;
    std::vector<RepaidBond> repaid;
    std::vector<PersonId> told;
    std::vector<AskWait> waits;
    std::vector<std::uint32_t> ordered;
    std::uint32_t next_debt = 1;
    bool trade = false;
    bool outside = false;
    std::uint32_t give_outs = 0;
    if (count > 0) {
        has_weather = in.boolean();
        weather.year = in.i32();
        weather.wet = in.boolean();
        weather.events = in.u32();
        weather.joint = Fixed::from_raw(in.i64());
        weather.year_class = in.u8();
        forced_year = in.u8();
        forced_events = in.u32();
        if (!in.ok() || weather.events >= (1U << kEvents) || weather.year_class > kBadYear ||
            (forced_year > kBadYear && forced_year != kAnyYear) || forced_events >= (1U << kEvents) ||
            weather.joint < Fixed::zero() || weather.joint > Fixed::one()) {
            return false;
        }
        const std::uint32_t n = in.u32();
        if (!in.ok() || n > kMaxCount || n > in.remaining() / 8) return false;
        shares.resize(n);
        for (Share& s : shares) {
            s.food = in.i64();
            s.acorns = in.i64();
            s.reserve = in.i64();
            for (std::int64_t& v : s.seed_g) v = in.i64();
            for (std::int64_t& v : s.area_m2) v = in.i64();
            for (std::int64_t& v : s.heads) v = in.i64();
            s.hunger = in.i32();
            s.ration_pct = in.i32();
            s.last_shortage = in.i64();
            const auto amount_ok = [&](std::int64_t v) { return v >= 0 && v <= kMaxAmount; };
            if (!in.ok() || !amount_ok(s.food) || !amount_ok(s.acorns) || !amount_ok(s.reserve) || s.hunger < 0 ||
                s.hunger > 100000 || s.ration_pct < 0 || s.ration_pct > 100 || s.last_shortage < INT64_MIN / 2 ||
                s.last_shortage > (std::int64_t{1} << 40)) {
                return false;
            }
            for (const std::int64_t v : s.seed_g) {
                if (!amount_ok(v)) return false;
            }
            for (const std::int64_t v : s.area_m2) {
                if (!amount_ok(v)) return false;
            }
            for (const std::int64_t v : s.heads) {
                if (v < 0 || v > kMaxHeads) return false;
            }
        }
        const std::uint32_t f = in.u32();
        if (!in.ok() || f > kMaxCount || f > in.remaining() / 8) return false;
        forced.resize(f);
        for (ForcedNorm& norm_ : forced) {
            norm_.day = in.i64();
            norm_.settlement = in.u32();
            norm_.kind = in.u32();
            for (std::int64_t& v : norm_.params) v = in.i64();
            if (!in.ok() || !executes(norm_.kind) || norm_.day < 0 || norm_.day > (std::int64_t{1} << 40)) return false;
            for (const std::int64_t v : norm_.params) {
                if (v < -1000 || v > 1000) return false;
            }
        }
        if (!in.at_end()) {
            const std::uint8_t section = in.u8();
            if (section < 1 || section > 6) return false;
            for (CastroFood& c : castros) {
                c.ledger.wild = in.i64();
                if (c.ledger.wild < 0 || c.ledger.wild > kMaxLedger) return false;
                if (section < 2) continue;
                for (std::int64_t& v : c.level) {
                    v = in.i64();
                    if (v < 0 || v > kMaxHeads) return false;
                }
                for (HerdLedger::Heads* a : {&c.herd.died_lost, &c.herd.moved_lost, &c.herd.to_kin, &c.herd.to_castro,
                                             &c.herd.dowry_out, &c.herd.dowry_in}) {
                    for (std::int64_t& v : *a) {
                        v = in.i64();
                        if (v < 0 || v > kMaxLedger) return false;
                    }
                }
            }
            if (section >= 2) {
                for (Share& s : shares) {
                    s.last_short_meal = in.i64();
                    s.house = in.u32();
                    if (!in.ok() || s.last_short_meal < INT64_MIN / 2 || s.last_short_meal > (std::int64_t{1} << 40) ||
                        s.house > shares.size()) {
                        return false;
                    }
                }
            }
            if (section >= 3) {
                classes_read = true;
                for (Share& s : shares) {
                    for (std::int64_t& v : s.classes) {
                        v = in.i64();
                        if (v < 0 || v > kMaxAmount) return false;
                    }
                    if (!in.ok() || food_classes::total(s.classes) != s.food) return false;
                }
            }
            if (section >= 4) {
                const auto list = [&](std::vector<PersonId>& ids, bool may_be_empty = false) {
                    const std::uint32_t k = in.u32();
                    if (!in.ok() || (k == 0 && !may_be_empty) || k > 10000 || k > in.remaining() / 4) return false;
                    ids.resize(k);
                    for (PersonId& id : ids) {
                        id = in.u32();
                        if (id == kNobody || id > shares.size()) return false;
                    }
                    return in.ok();
                };
                next_debt = in.u32();
                const std::uint32_t nd = in.u32();
                if (!in.ok() || nd > kMaxCount || nd > in.remaining() / 16) return false;
                debts.resize(nd);
                std::uint32_t last = 0;
                for (Debt& d : debts) {
                    d.id = in.u32();
                    d.settlement = in.u32();
                    if (!in.ok() || d.id <= last || d.id >= next_debt || !list(d.lender, true) || !list(d.borrower)) return false;  // no lender: the castro's reserve (901)
                    last = d.id;
                    d.given = in.i64();
                    d.left = in.i64();
                    d.day = in.i64();
                    d.grade = in.u8();
                    d.food_class = in.u8();
                    d.could = in.boolean();
                    d.overdue = in.boolean();
                    if (!in.ok() || d.given <= 0 || d.given > kMaxAmount || d.left <= 0 || d.left > d.given || d.day < 0 ||
                        d.day > (std::int64_t{1} << 40) || d.grade > 2 || d.food_class >= kClasses) {  // grade 0: an errand 900 without bond of the branch before P1281 (P1282: it loads)
                        return false;
                    }
                }
                const std::uint32_t nr = in.u32();
                if (!in.ok() || nr > kMaxCount || nr > in.remaining() / 16) return false;
                repaid.resize(nr);
                for (RepaidBond& r : repaid) {
                    if (!list(r.a) || !list(r.b)) return false;
                    r.day = in.i64();
                    if (!in.ok() || r.day < 0 || r.day > (std::int64_t{1} << 40)) return false;
                }
                if (!in.at_end()) {
                    const std::uint32_t nt = in.u32();
                    if (!in.ok() || nt > kMaxCount || nt > in.remaining() / 4) return false;
                    told.resize(nt);
                    PersonId previous = kNobody;
                    for (PersonId& id : told) {
                        id = in.u32();
                        if (!in.ok() || id == kNobody || id > shares.size() || id <= previous) return false;
                        previous = id;
                    }
                }
                if (!in.at_end()) {
                    const std::uint32_t nw = in.u32();
                    if (!in.ok() || nw > kMaxCount || nw > in.remaining() / 16) return false;
                    waits.resize(nw);
                    for (AskWait& w : waits) {
                        w.asker = in.u32();
                        w.asked = in.u32();
                        w.day = in.i64();
                        if (!in.ok() || w.asker == kNobody || w.asked == kNobody || w.asker > shares.size() ||
                            w.asked > shares.size() || w.day < 0 || w.day > (std::int64_t{1} << 40)) {
                            return false;
                        }
                    }
                }
                if (!in.at_end()) {
                    const std::uint32_t no = in.u32();
                    if (!in.ok() || no > kMaxCount || no > in.remaining() / 4) return false;
                    ordered.resize(no);
                    for (std::uint32_t& id : ordered) {
                        id = in.u32();
                        if (!in.ok() || id == 0 || id >= next_debt) return false;
                    }
                }
            }
            if (section >= 5) {
                const std::uint8_t flags = in.u8();
                if (!in.ok() || flags > 1 || (flags != 1 && section == 5)) return false;
                trade = flags == 1;
            }
            if (section >= 6) {
                const std::uint8_t flags = in.u8();
                give_outs = in.u32();
                if (!in.ok() || flags != 1 || give_outs > 1000000) return false;
                outside = true;
                for (CastroFood& c : castros) {
                    c.ledger.received = in.i64();
                    if (!in.ok() || c.ledger.received < 0 || c.ledger.received > kMaxLedger) return false;
                }
            }
            if (!in.at_end()) return false;
        }
    }
    if (!in.ok()) return false;
    // A game saved before E2a: its food to the classes with the founding mix.
    if (!classes_read) {
        const food_classes::Classes mix = founding_mix();
        for (Share& s : shares) {
            s.classes = {};
            food_classes::add_mix(s.classes, s.food, mix);
        }
    }
    settlements_ = std::move(castros);
    shares_ = std::move(shares);
    debts_ = std::move(debts);
    repaid_ = std::move(repaid);
    told_ = std::move(told);
    waits_ = std::move(waits);
    ordered_ = std::move(ordered);
    next_debt_ = next_debt;
    trade_ = trade;
    outside_ = outside;
    give_outs_ = give_outs;
    gave_.clear();
    gave_day_ = -1;
    trades_.clear();
    trades_day_ = -1;
    trade_pending_.clear();
    trade_just_.clear();
    trade_just_day_ = -1;
    ate_.clear();
    forced_ = std::move(forced);
    weather_ = weather;
    has_weather_ = has_weather;
    forced_year_ = forced_year;
    forced_events_ = forced_events;
    return true;
}

}  // namespace galsim
