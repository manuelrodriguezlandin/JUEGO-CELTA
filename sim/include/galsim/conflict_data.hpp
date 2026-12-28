#pragma once

// Data of the conflicts, the simplified neighbours and the war of C1 + G1
// (ADR 0063, stage 1): data/vecinos.json, data/conflictos.json and
// data/guerra.json. Data only: no system reads them yet, so nothing here
// changes any fingerprint.
//
// Every record kind with a "codigo" has fixed, dense codes in file order whose
// ids are the k...Ids tables below (twins of the lists in
// tools/validar_datos.py): only append. Named parameters follow the pattern of
// the other loaders (a table of member pointers in conflict_data.cpp and its
// twin dictionary in the validator).

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/sites.hpp"

namespace galsim {

// ------------------------------------------------------------------ neighbours

namespace neighbour_code {
inline constexpr std::uint8_t kAltoDoCastro = 0;
inline constexpr std::uint8_t kMeira = 1;
inline constexpr std::uint8_t kXinzo = 2;
inline constexpr std::uint8_t kMontesandeu = 3;
inline constexpr std::uint8_t kCastroloureiro = 4;
inline constexpr std::uint8_t kCastrovite = 5;
inline constexpr std::uint8_t kOutsideCoast = 6;
inline constexpr std::uint8_t kOutsideNorth = 7;
inline constexpr std::uint8_t kOutsideSouth = 8;
inline constexpr std::uint8_t kOutsideHighlands = 9;
inline constexpr std::uint8_t kCount = 10;
// What a neighbour is ("clase").
inline constexpr std::uint8_t kSimulated = 0;  // "simulado": people of its own (Alto do Castro)
inline constexpr std::uint8_t kCastro = 1;     // "castro": one aggregated record
inline constexpr std::uint8_t kGroup = 2;      // "grupo": «los de fuera», no size of its own
// Theft rate class ("robo").
inline constexpr std::uint8_t kTheftKin = 0;       // "emparentado"
inline constexpr std::uint8_t kTheftDistrict = 1;  // "comarca"
inline constexpr std::uint8_t kTheftOutside = 2;   // "fuera": shared by all of them
// Whether our escaped fire can reach it ("fuego").
inline constexpr std::uint8_t kFireNo = 0;
inline constexpr std::uint8_t kFireYes = 1;
inline constexpr std::uint8_t kFireAcrossRiver = 2;  // "por_rio"
}  // namespace neighbour_code

inline constexpr std::array<std::string_view, neighbour_code::kCount> kNeighbourIds = {
    "alto_do_castro", "meira", "xinzo", "montesandeu", "castroloureiro",
    "castrovite", "fuera_costa", "fuera_norte", "fuera_sur", "fuera_monte"};

// Conflict scales (conflictos.md §3): A within a castro, B between castros, C
// with «los de fuera».
namespace conflict_scale {
inline constexpr std::uint8_t kA = 0;
inline constexpr std::uint8_t kB = 1;
inline constexpr std::uint8_t kC = 2;
inline constexpr std::uint8_t kCount = 3;
}  // namespace conflict_scale

struct NeighbourPhase {
    std::int32_t from_year = 0;  // astronomical, inclusive
    std::int32_t to_year = 0;
    Certainty certainty = Certainty::Reconstruction;
};

struct Neighbour {
    std::string id;
    std::uint8_t code = 0;
    std::string map_name;  // "nombre_mapa": today's name, for the map and the codex
    std::string speech;    // "habla": what people call them
    std::uint8_t kind = neighbour_code::kCastro;
    std::uint8_t scale = conflict_scale::kB;
    std::uint8_t theft = neighbour_code::kTheftDistrict;
    std::int32_t distance_m = 0;
    std::int32_t distance_min_m = 0;  // = distance_m without "distancia_rango_m"
    std::int32_t distance_max_m = 0;
    std::string bearing;              // 16-point compass ("SSE")
    std::int32_t bearing_deg = -1;    // -1: not given
    std::int32_t walk_min = 0;        // minutes on foot
    std::int32_t walk_max = 0;
    std::int32_t size = 0;            // people; 0 for simulated and groups
    std::int32_t size_min = 0;
    std::int32_t size_max = 0;
    std::vector<NeighbourPhase> phases;  // empty: always (groups) or from its site (simulated)
    std::string site;                    // id in yacimientos.json, or empty
    std::int32_t kinship = 0;            // 0-100 at the start
    bool shares_borders = false;         // "lindes"
    std::uint8_t fire = neighbour_code::kFireNo;
    Fixed mediate_weight;                // 0: never mediates
    Fixed marriage_weight;               // share of the marriages with neighbours
    Certainty certainty = Certainty::Reconstruction;
};

// A visible ruin, not a neighbour (Sebil, P601).
struct Ruin {
    std::string id;
    std::string map_name;
    std::string speech;
    std::int32_t distance_m = 0;
    std::string bearing;
    std::int32_t bearing_deg = -1;
    std::string site;
};

struct NeighbourParams {
    std::int32_t hunger_threshold = 60;  // hambre_umbral
    std::int32_t hunger_spread = 15;  // hambre_variacion
    Fixed theft_year_kin;  // robo_anio_emparentado
    Fixed theft_year_district;  // robo_anio_comarca
    Fixed theft_year_district_cap;  // robo_anio_comarca_tope
    Fixed theft_year_outside;  // robo_anio_fuera
    Fixed theft_hunger;  // robo_hambre
    Fixed theft_grievance;  // robo_cuentas
    Fixed theft_season;  // robo_estacion
    Fixed theft_kinship;  // robo_parentesco
    std::int32_t kinship_high = 50;  // parentesco_alto
    Fixed theft_fame_high;  // robo_fama_alta
    std::int32_t fame_high = 70;  // fama_alta
    Fixed theft_fame_low;  // robo_fama_baja
    std::int32_t fame_low = 30;  // fama_baja
    Fixed theft_gift;  // robo_regalo (E4a, P1700: the bond of a gift, regalo_vuelta_dias of comida.json)
    Fixed theft_feast;  // robo_convite (P1700, the bond of a feast)
    Fixed theft_gift_small;  // robo_regalo_pequeno (P1791: the bond of «un regalo pequeño»)
    Fixed theft_gift_big;    // robo_regalo_grande (P1791: the bond of «un regalo grande»)
    std::int32_t theft_gap_days = 60;  // robo_dias_entre
    std::int32_t fame_initial = 50;  // fama_inicial
    std::int32_t fame_up = 10;  // fama_subir
    std::int32_t fame_down = 10;  // fama_bajar
    std::int32_t fame_return_month = 1;  // fama_vuelta_mes
    std::int32_t kinship_marriage = 5;  // parentesco_boda
    std::int32_t kinship_fade_years = 5;  // parentesco_olvido_anios
    Fixed marriages_year;  // boda_anio
    std::int32_t marriage_distrust_max = 50;  // boda_recelo_max
    // CF18 (conflictos.md §18, ADR 0094): the weddings with the neighbours of records.
    Fixed wedding_year;                       // boda_fuera_anio: a year, per person who may
    std::int32_t wedding_wait_years = 2;      // boda_fuera_espera_anios: over the union age
    std::int32_t wedding_age_max_woman = 40;  // boda_fuera_edad_max_mujer
    std::int32_t wedding_age_max_man = 50;    // boda_fuera_edad_max_hombre
    Fixed wedding_between_year;               // boda_entre_vecinos_anio: a year, per pair of castros
    std::int32_t tie_age_max = 55;            // lazo_edad_max: «Tenemos parientes allí»
    Fixed wedding_feast;                      // banquete_boda: x the weight after a feast (P1706)
    std::int32_t wedding_feast_days = 365;    // banquete_boda_dias
    std::int32_t open_conflicts_max = 2;  // conflictos_abiertos_max
    Fixed size_change_year;  // tamano_hambre_anio
    // Stage 2 (ADR 0063 §10): the hunger of a neighbour by the class of the
    // district's agricultural year, what spring adds and where the harvest
    // leaves it; the thefts between neighbours (matiz 1a of 0058).
    std::int32_t hunger_normal = 15;  // hambre_anio_normal
    std::int32_t hunger_scarce = 30;  // hambre_anio_escaso
    std::int32_t hunger_bad = 45;  // hambre_anio_malo
    std::int32_t hunger_spring = 25;  // hambre_primavera
    std::int32_t hunger_harvest = 10;  // hambre_siega
    Fixed theft_between;  // robo_entre_vecinos
};

struct NeighbourData {
    std::vector<Neighbour> neighbours;  // by code
    std::vector<Ruin> ruins;
    NeighbourParams params;
    std::uint64_t fingerprint = 0;
};

struct NeighbourLoadResult {
    std::optional<NeighbourData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/vecinos.json. Mirrors tools/validar_datos.py
// (check_neighbours): the ten neighbours with their fixed codes, known
// classes, scales and theft classes, sizes and phases where the class needs
// them, sites that exist in `sites`, and every named parameter once.
NeighbourLoadResult neighbours_from_json(const json::Value& document, const SiteTable& sites);
NeighbourLoadResult load_neighbours(const std::string& path, const SiteTable& sites);

// ------------------------------------------------------------------- conflicts

namespace conflict_code {
// Causes (conflictos.md §4.1).
inline constexpr std::uint8_t kCauseStrayCattle = 0;
inline constexpr std::uint8_t kCauseBorders = 1;
inline constexpr std::uint8_t kCauseWork = 2;
inline constexpr std::uint8_t kCauseInsults = 3;
inline constexpr std::uint8_t kCauseCouples = 4;  // C2
inline constexpr std::uint8_t kCauseInheritance = 5;
inline constexpr std::uint8_t kCauseTrespass = 6;
inline constexpr std::uint8_t kCauseFire = 7;
inline constexpr std::uint8_t kCauseTheft = 8;
inline constexpr std::uint8_t kCauseRevenge = 9;
inline constexpr std::uint8_t kCauses = 10;
// Outcomes (§5.2).
inline constexpr std::uint8_t kFadeAway = 0;
inline constexpr std::uint8_t kAgreement = 1;
inline constexpr std::uint8_t kCompensation = 2;
inline constexpr std::uint8_t kOath = 3;
inline constexpr std::uint8_t kShunning = 4;
inline constexpr std::uint8_t kFight = 5;
inline constexpr std::uint8_t kBreak = 6;
inline constexpr std::uint8_t kLeaves = 7;
inline constexpr std::uint8_t kChallenge = 8;  // C2
inline constexpr std::uint8_t kSettled = 9;    // by the player (P597)
inline constexpr std::uint8_t kRecovered = 10; // the chase brought everything back (stage 4a, §16.1.6)
inline constexpr std::uint8_t kOutcomes = 11;
// Factors (§5.3).
inline constexpr std::uint8_t kFactorKinship = 0;
inline constexpr std::uint8_t kFactorWitnesses = 1;
inline constexpr std::uint8_t kFactorNoWitnesses = 2;
inline constexpr std::uint8_t kFactorGift = 3;
inline constexpr std::uint8_t kFactorStrongerComplainant = 4;
inline constexpr std::uint8_t kFactorBothStrong = 5;
inline constexpr std::uint8_t kFactorHunger = 6;
inline constexpr std::uint8_t kFactorRepeat = 7;
inline constexpr std::uint8_t kFactorThirdTime = 8;
inline constexpr std::uint8_t kFactorBold = 9;
inline constexpr std::uint8_t kFactorCautious = 10;
inline constexpr std::uint8_t kFactorWinterFar = 11;
inline constexpr std::uint8_t kFactorTalked = 12;       // stage 4a (P765)
inline constexpr std::uint8_t kFactorThieves = 13;      // the dead came to rob, caught at night (P784)
inline constexpr std::uint8_t kFactorThievesLate = 14;  // ... caught at dawn or later
inline constexpr std::uint8_t kFactorProof = 15;        // 0085: the claim with proof (P1415)
inline constexpr std::uint8_t kFactorLied = 16;         // 0085: they denied and swore, then proof (P1415)
inline constexpr std::uint8_t kFactors = 17;
// Triggers of a cause ("disparador").
inline constexpr std::uint8_t kTriggers = 10;
// What a compensation is paid in ("especie").
inline constexpr std::uint8_t kPayFood = 0;
inline constexpr std::uint8_t kPaySmall = 1;   // sheep or goats
inline constexpr std::uint8_t kPayCattle = 2;
// Weights 1-4.
inline constexpr std::uint8_t kWeights = 4;
// Delivery ("entrega").
inline constexpr std::uint8_t kC1 = 1;
inline constexpr std::uint8_t kC2 = 2;
}  // namespace conflict_code

inline constexpr std::array<std::string_view, conflict_code::kCauses> kConflictCauseIds = {
    "ganado_ajeno", "lindes", "trabajo", "injurias", "parejas", "herencia", "caza_lena_pesca", "fuego", "robo",
    "venganza"};
inline constexpr std::array<std::string_view, conflict_code::kTriggers> kConflictTriggerIds = {
    "pastoreo_sembrado", "campos_mismo_sitio", "obra_eludida", "fiesta", "cortejo", "herencia", "zona_ajena",
    "quema_escapada", "robo_vecino", "conflicto_previo"};
inline constexpr std::array<std::string_view, conflict_code::kOutcomes> kConflictOutcomeIds = {
    "apagarse", "arreglo", "compensacion", "juramento", "apartar", "pelea", "ruptura", "se_va", "desafio", "zanjado",
    "recuperado"};
inline constexpr std::array<std::string_view, conflict_code::kFactors> kConflictFactorIds = {
    "parentesco", "testigos", "sin_testigos", "regalo", "fuerza_queja", "fuerza_ambas", "hambre", "reincidencia",
    "reincidencia_tercera", "audaz", "prudente", "invierno_lejos", "hablado", "robaban", "robaban_tarde",
    "prueba", "mintieron"};

// Target share by scale (A, B, C); `present` false is the design's «—».
struct ScaleShares {
    std::array<Fixed, conflict_scale::kCount> share{};
    std::array<bool, conflict_scale::kCount> present{};
};

struct ConflictCause {
    std::string id;
    ScaleShares shares;
    std::uint8_t weight = 1;           // typical weight 1-4 (a minimum if weight_from_origin)
    std::uint8_t weight_small = 0;     // "peso_cabeza_menor": the weight of one small head (P665); 0 = weight
    bool weight_from_origin = false;   // "peso_del_origen": the weight of the grievance it comes from (P665)
    std::uint8_t trigger = 0;          // kConflictTriggerIds
    std::uint16_t busy_months = 0;     // "meses_mas": bit 0 = January; 0 = no season
    std::uint8_t delivery = conflict_code::kC1;
};

struct ConflictOutcome {
    std::string id;
    ScaleShares shares;
    std::int32_t distrust = 0;  // 0-100 left between the two
    bool opens_conflict = false;
    // "ajuste" (stage 3a, ADR 0063 §11.1): calibration of the base weight of
    // the outcome by scale, so that with the factors on the total gives the
    // shares of §5.2 (CF3); 1 where the file says nothing.
    std::array<Fixed, conflict_scale::kCount> adjust{Fixed::one(), Fixed::one(), Fixed::one()};
    std::uint8_t delivery = conflict_code::kC1;
};

struct ConflictFactor {
    std::string id;
    std::array<Fixed, conflict_code::kOutcomes> multiplier{};  // 1 where the file says nothing
};

struct Compensation {  // by weight 1-4 (index weight - 1)
    std::uint8_t pays_in = conflict_code::kPayFood;
    std::int32_t heads_min = 0;
    std::int32_t heads_max = 0;
    std::int32_t typical_min = 0;
    std::int32_t typical_max = 0;
    std::int32_t workdays_min = 0;  // 0 if it cannot be paid in work
    std::int32_t workdays_max = 0;
};

struct Violence {  // by scale
    std::int32_t wounded_min = 1;
    std::int32_t wounded_max = 1;
    Fixed blow;
    Fixed cut;
    Fixed stab;
    Fixed death;  // the four add up to one
    Fixed death_min;
    Fixed death_max;
};

struct ConflictParams {
    Fixed target_year_a;  // objetivo_anio_a
    Fixed target_year_b;  // objetivo_anio_b
    Fixed target_year_c;  // objetivo_anio_c
    std::int32_t m1_days_min = 2;  // m1_dias_min
    std::int32_t m1_days_max = 7;  // m1_dias_max
    std::int32_t m2_days_min = 7;  // m2_dias_min
    std::int32_t m2_days_max = 30;  // m2_dias_max
    std::int32_t m3_days_min = 7;  // m3_dias_min
    std::int32_t m3_days_max = 60;  // m3_dias_max
    std::int32_t forget_light_years_min = 1;  // olvido_leve_anios_min
    std::int32_t forget_light_years_max = 3;  // olvido_leve_anios_max
    std::int32_t forget_grave_years_min = 20;  // olvido_grave_anios_min
    std::int32_t forget_grave_years_max = 30;  // olvido_grave_anios_max
    std::int32_t repeat_years = 3;  // reincidencia_anios
    Fixed mediate_heard;  // mediar_te_oyen
    Fixed mediate_listened;  // mediar_te_escuchan
    Fixed mediate_followed;  // mediar_te_siguen
    Fixed mediate_command;  // mediar_mandas
    Fixed mediate_fight;  // mediar_pelea
    std::int32_t mediate_prestige_won = 4;  // mediar_prestigio_bien
    std::int32_t mediate_prestige_lost = 3;  // mediar_prestigio_mal
    std::int32_t side_trust_min = 3;  // razon_confianza_min
    std::int32_t side_trust_max = 6;  // razon_confianza_max
    std::int32_t side_trust_witnesses = 1;  // razon_confianza_testigos
    std::int32_t side_wrong_prestige = 5;  // razon_error_prestigio
    Fixed side_complainant_compensation;  // razon_queja_compensacion (P1838)
    Fixed side_accused_peace;  // razon_senalada_arreglo
    Fixed side_accused_compensation;  // razon_senalada_compensacion
    std::int32_t settle_price_light = 10;  // zanjar_precio_leve
    std::int32_t settle_price_medium = 15;  // zanjar_precio_medio
    std::int32_t settle_price_grave = 20;  // zanjar_precio_grave
    std::int32_t settle_price_life = 25;  // zanjar_precio_vida
    std::int32_t settle_trust_accept = 35;  // zanjar_confianza_acata
    std::int32_t settle_trust_hard = 20;  // zanjar_confianza_dificil
    Fixed settle_refuse_medium;  // zanjar_negativa_media
    Fixed settle_refuse_hard;  // zanjar_negativa_dificil
    std::int32_t settle_trust_refused = 3;  // zanjar_confianza_negativa
    Fixed settle_paid_if_refused;  // zanjar_paga_si_niega
    std::int32_t feast_prestige_min = 4;  // convidar_prestigio_min
    std::int32_t feast_prestige_max = 8;  // convidar_prestigio_max
    std::int32_t death_order_prestige = 5;  // muerto_orden_prestigio
    Fixed vote_party_stance;  // asamblea_parte_postura
    Fixed vote_kin_stance;  // asamblea_pariente_postura
    Fixed vote_party_trust;  // asamblea_parte_confianza
    Fixed vote_party_pull;  // asamblea_parte_arrastre
    Fixed revenge_month;  // venganza_mes
    Fixed revenge_strong;  // venganza_fuerte
    Fixed revenge_mediation;  // venganza_mediacion
    std::int32_t leave_deadline_days = 60;  // irse_plazo_dias
    Fixed neighbour_mediates;  // vecino_media_prob
    Fixed neighbour_mediation;  // vecino_media_mult
    std::int32_t neighbour_mediation_distrust_max = 30;  // vecino_media_recelo_max
    Fixed hunger_frequency;  // hambre_frecuencia
    std::int32_t wounded_age_min = 16;  // herido_edad_min
    std::int32_t wounded_age_max = 45;  // herido_edad_max
    Fixed violent_deaths_permille;  // muertes_violentas_permil
    // Stage 3a (ADR 0063 §11.2; P711, P716, P717).
    Fixed fight_returned;  // devolucion_pelea
    std::int32_t offence_small_heads = 1;  // compensacion_robo_menores
    std::int32_t mediator_gift_days = 1;  // regalo_mediador_dias
    std::int32_t robbed_hunger = 5;  // hambre_robado
    std::int32_t revenge_small_heads = 2;  // venganza_pago_menores (P750)
    // Stage 3b, the causes inside (ADR 0063 §12.3).
    Fixed light_complaint_base;  // queja_leve_base
    Fixed light_complaint_boldness;  // queja_leve_audacia
    std::int32_t herder_child_age = 0;  // pastor_nino_edad
    Fixed stray_prob;  // ganado_ajeno_prob
    Fixed stray_child;  // ganado_ajeno_nino
    Fixed stray_border;  // ganado_ajeno_linde
    std::int32_t stray_damage_days = 0;  // dano_ganado_dias
    Fixed borders_prob;  // lindes_prob
    Fixed borders_neighbour_prob;  // lindes_vecino_prob
    std::int32_t boundary_years = 0;  // deslinde_anios
    Fixed work_share_min;  // trabajo_parte_min
    Fixed work_prob;  // trabajo_prob
    Fixed insults_feast_prob;  // injurias_fiesta_prob
    Fixed inheritance_prob;  // herencia_prob
    Fixed wood_excess;  // lena_exceso
    Fixed wood_prob;  // lena_prob
    Fixed trespass_prob;  // caza_vecino_prob
    std::int32_t light_gift_days = 0;  // regalo_leve_dias
    std::int32_t compensation_2_days = 0;  // compensacion_2_dias
    std::int32_t shunning_days = 0;  // apartar_dias
    std::int32_t inside_open_max = 0;  // abiertos_castro_max (CF12)
    // Stage 4a (ADR 0063 §16.3).
    Fixed fame_strength;  // fama_fuerza
    Fixed strength_advantage;  // fuerza_ventaja
    Fixed strong_a;  // fuerza_fuerte_a
    Fixed strong_bc;  // fuerza_fuerte_bc
    Fixed violence_men;  // violencia_fondo_hombres (a year)
    Fixed violence_rest;  // violencia_fondo_resto (a year)
    // QA 1 of 3b (ADR 0063 §18.1; P800-P804).
    std::int32_t leave_from_days = 365;    // se_va_desde_dias
    Fixed leave_ladder_mult;               // se_va_escalera_mult
    std::int32_t pair_fight_days = 365;    // pelea_par_dias
    std::int32_t offender_days = 365;      // injuria_persona_dias
    Fixed stray_rearm;                     // ganado_ajeno_rearme
    std::int32_t stray_rearm_days = 30;    // ganado_ajeno_rearme_dias
    // The ladder as a fact (ADR 0063 §18.6; P934-P937).
    std::int32_t ladder_years = 5;         // se_va_escalera_anios
    std::int32_t ladder_min_days = 60;     // se_va_escalera_dias_min
    // The leaving announced (ADR 0063 §18.9; P942-P943).
    Fixed warning_prob;                    // se_va_aviso_prob (a season and ripe ladder)
    Fixed warning_leave;                   // se_va_aviso_marcha
    // 0085 §3, the investigation (conflictos.md §17.4-§17.5; P1413-P1417).
    Fixed trail_follow;                    // rastro_seguir
    std::int32_t trail_hunting_level = 5;  // rastro_caza_nivel
    Fixed trail_hunting;                   // rastro_caza
    Fixed trail_rain;                      // rastro_lluvia
    Fixed trail_river;                     // rastro_roca
    Fixed night_speech;                    // testigo_noche_habla
    std::int32_t witness_days = 10;        // testigo_dias
    Fixed witness_day;                     // testigo_dia
    Fixed witness_name;                    // testigo_nombre
    Fixed herd_seen_week;                  // res_vista_semana
    std::int32_t contacts_max = 3;         // contacto_max
    std::int32_t rumour_days_min = 5;      // rumor_dias_min
    std::int32_t rumour_days_max = 60;     // rumor_dias_max
    Fixed rumour_day;                      // rumor_dia
    Fixed rumour_true;                     // rumor_cierto
    std::int32_t ask_days = 30;            // preguntar_dias
    Fixed ask_mult;                        // preguntar_mult
    std::int32_t case_days = 365;          // investigacion_dias
    Fixed cede_unproven;                   // cede_sin_prueba
    Fixed cede_strength;                   // cede_fuerza_ventaja
    Fixed cede_strength_mult;              // cede_fuerza_mult
    std::int32_t deny_distrust = 20;       // acusar_niega_recelo
    std::int32_t false_weight = 2;         // acusar_falso_peso
    std::int32_t false_distrust = 30;      // acusar_falso_recelo
    Fixed show_innocent;                   // acepta_ver_inocente
    Fixed show_guilty;                     // acepta_ver_culpable
    std::int32_t clean_distrust = -5;      // ver_limpio_recelo
    std::int32_t refuse_suspicion = 1;     // negarse_sospecha
    std::int32_t let_be_distrust = 5;      // dejarlo_recelo
    std::int32_t auto_accuse = 3;          // sin_jugador_acusar
    std::int32_t auto_let_be_days = 90;    // sin_jugador_dejar_dias
    // After the first measure (conflictos.md §17.13; P1429, P1432).
    std::int32_t false_fame = 20;          // acusar_falso_fama
    Fixed night_speech_wrong;              // testigo_noche_falla
    Fixed ask_seen;                        // preguntar_res (P1443)
    Fixed ask_clean;                       // preguntar_limpio (P1443)
    Fixed ask_clean_false;                 // preguntar_limpio_falso (P1443)
    std::int32_t unpointed_weight = 3;     // acusar_sin_nada_peso (P1446)
    std::int32_t cede_early_days = 10;     // cede_pronto_dias (P1456)
    Fixed cede_early;                      // cede_pronto (P1456)
    std::int32_t show_ask_distrust = 15;   // ver_pedir_recelo (P1461, P1470)
    Fixed cede_refused_mult;               // cede_negado_mult (P1461)
    Fixed cede_cap;                        // cede_tope (P1461)
};

struct ConflictData {
    std::array<ConflictCause, conflict_code::kCauses> causes{};
    std::array<ConflictOutcome, conflict_code::kOutcomes> outcomes{};
    std::array<ConflictFactor, conflict_code::kFactors> factors{};
    std::array<Compensation, conflict_code::kWeights> compensation{};
    std::array<Violence, conflict_scale::kCount> violence{};
    ConflictParams params;
    std::uint64_t fingerprint = 0;
};

struct ConflictLoadResult {
    std::optional<ConflictData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/conflictos.json. Mirrors check_conflicts in
// tools/validar_datos.py: causes, outcomes and factors with their fixed codes,
// shares by scale that add up to one, factors on known outcomes, the four
// compensations and three violence records, and every named parameter once
// with min <= max.
ConflictLoadResult conflicts_from_json(const json::Value& document);
ConflictLoadResult load_conflicts(const std::string& path);

// ------------------------------------------------------------------------- war

namespace war_code {
inline constexpr std::uint8_t kCalm = 0;      // «Tranquilos»
inline constexpr std::uint8_t kAlert = 1;     // «Atentos»
inline constexpr std::uint8_t kDanger = 2;    // «En peligro»
inline constexpr std::uint8_t kBesieged = 3;  // «Cercados» (G3)
inline constexpr std::uint8_t kStances = 4;
inline constexpr std::uint8_t kRoleParty = 0;  // «los que salen»
inline constexpr std::uint8_t kRoleGate = 1;   // G3
inline constexpr std::uint8_t kRoleLookout = 2;
inline constexpr std::uint8_t kRoleHerd = 3;
inline constexpr std::uint8_t kRoleRefuge = 4;
inline constexpr std::uint8_t kRoleHealer = 5;
inline constexpr std::uint8_t kRoleRunner = 6;
inline constexpr std::uint8_t kRoleLeader = 7;
inline constexpr std::uint8_t kRoles = 8;
inline constexpr std::uint8_t kBlow = 0;
inline constexpr std::uint8_t kCut = 1;
inline constexpr std::uint8_t kStab = 2;
inline constexpr std::uint8_t kWounds = 3;
// Lasting sequels (stage 4b; ADR 0063 §16.2.1, P666, P773): a mask by person.
inline constexpr std::uint8_t kLame = 0;
inline constexpr std::uint8_t kClumsyHand = 1;
inline constexpr std::uint8_t kWeakChest = 2;
inline constexpr std::uint8_t kScar = 3;
inline constexpr std::uint8_t kSequels = 4;
// Delivery ("entrega").
inline constexpr std::uint8_t kG1 = 1;
inline constexpr std::uint8_t kG3 = 3;
}  // namespace war_code

inline constexpr std::array<std::string_view, war_code::kStances> kStanceIds = {"tranquilos", "atentos", "en_peligro",
                                                                               "cercados"};
inline constexpr std::array<std::string_view, war_code::kRoles> kRoleIds = {
    "los_que_salen", "puerta", "vigias", "guarda_ganado", "refugio", "cura", "aviso", "encabeza"};
inline constexpr std::array<std::string_view, war_code::kWounds> kWoundIds = {"golpe", "corte", "pinchazo"};
inline constexpr std::array<std::string_view, war_code::kSequels> kSequelIds = {"cojera", "mano_torpe", "pecho_flojo",
                                                                               "cicatriz"};

struct Stance {
    std::int32_t detection = 0;  // points added to the detection of a theft
    Fixed theft;                 // multiplier of the neighbours' thefts
    Fixed pasture;               // multiplier of the pasture
    std::int32_t trust_week = 0; // trust lost by each house per week ...
    std::int32_t idle_days = 0;  // ... after these days without a reason
    bool lookout = false;
    bool cattle_home = false;
    bool work_outside = true;
    std::uint8_t delivery = war_code::kG1;
};

struct Role {
    std::int32_t age_min = 0;
    std::int32_t age_max = 0;  // 0: no limit
    bool men_only = false;     // "sexo": "hombre"
    bool asked = false;        // "se_pide": going is asked for (P596)
    std::uint8_t delivery = war_code::kG1;
};

struct Wound {
    std::int32_t days_min = 0;
    std::int32_t days_max = 0;
    Fixed work;  // work factor while it lasts
    bool bed = false;
    Fixed infection;
    Fixed sequel;  // share that leaves a lasting sequel (matiz 2a of 0058, P666; used in stage 4)
    // P665: an infected wound lasts infection_days x as long, in bed the first
    // infection_bed_days, and leaves a sequel with sequel_infected.
    Fixed infection_days = Fixed::one();  // stage 4a: 1.5 for the stab (P780)
    std::int32_t infection_bed_days = 0;
    Fixed sequel_infected;
    // Stage 4b: the sequels drawn at equal shares when one is left
    // ("secuelas"), and whether it always leaves a scar ("cicatriz").
    std::array<std::uint8_t, 3> sequels{};
    std::uint8_t sequel_count = 0;
    bool scar = false;
};

// A lasting sequel (stage 4b, guerra.md §7.1.1): its work factor in its
// activities (ids of actividades.json, resolved by whoever reads them), the
// walk multiplier, the quality grades lost, the rest cost multiplier of the
// hard tasks, the mal de pecho multiplier, whether the person can go with
// the party, and the weight the agenda gives to its activities.
struct Sequel {
    Fixed work = Fixed::one();
    std::vector<std::string> activities;
    Fixed walk = Fixed::one();
    std::int32_t quality = 0;
    Fixed rest_cost = Fixed::one();
    Fixed chest = Fixed::one();
    bool goes_out = true;
    Fixed agenda_weight = Fixed::one();
};

struct WarParams {
    std::int32_t thieves_min = 2;  // ladrones_min
    std::int32_t thieves_max = 6;  // ladrones_max
    std::int32_t stolen_cattle_min = 1;  // robo_vacas_min
    std::int32_t stolen_cattle_max = 4;  // robo_vacas_max
    std::int32_t stolen_small_min = 3;  // robo_menores_min
    std::int32_t stolen_small_max = 8;  // robo_menores_max
    std::int32_t target_weight_cattle = 3;  // robo_peso_vaca
    std::int32_t target_weight_small = 1;  // robo_peso_menor
    Fixed detect_base;  // deteccion_base
    Fixed detect_herder;  // deteccion_pastor
    Fixed detect_dog;  // deteccion_perro
    Fixed detect_enclosure;  // deteccion_recinto
    Fixed success_enclosure;  // exito_recinto
    Fixed heard_taken;  // oidos_se_llevan
    Fixed young_men_share;  // jovenes_parte
    Fixed reach_base;  // alcance_base
    Fixed reach_slot;  // alcance_franja
    std::int32_t reach_minutes_point = 3;  // alcance_minutos_punto
    Fixed reach_min;  // alcance_min
    Fixed reach_max;  // alcance_max
    std::int32_t party_max = 8;  // partida_max
    std::int32_t chase_now_min = 2;  // salir_ya_min
    std::int32_t chase_now_max = 3;  // salir_ya_max
    Fixed scare_ratio;  // asustar_ventaja
    Fixed scare_flee;  // asustar_huyen
    Fixed talk_returned;  // hablar_devuelven
    std::int32_t rounds_max = 3;  // asaltos_max
    Fixed surprise;  // sorpresa
    std::int32_t hunting_divisor = 10;  // caza_divisor
    std::int32_t neighbour_hunting_min = 2;  // caza_vecino_min
    std::int32_t neighbour_hunting_max = 5;  // caza_vecino_max
    Fixed flee_morale;  // huida_animo
    Fixed flee_wounded;  // huida_heridos
    std::int32_t defence_prestige_min = 5;  // defensa_prestigio_min
    std::int32_t defence_prestige_max = 15;  // defensa_prestigio_max
    Fixed ask_woman;  // pedir_base_mujer
    Fixed ask_boy;  // pedir_base_chico
    Fixed ask_girl;  // pedir_base_chica
    Fixed ask_cap;  // pedir_tope
    std::int32_t ask_hunting_mid = 5;  // pedir_caza_media
    Fixed ask_hunting_mid_mult;  // pedir_caza_media_mult
    std::int32_t ask_hunting_high = 8;  // pedir_caza_alta
    Fixed ask_hunting_high_mult;  // pedir_caza_alta_mult
    std::int32_t ask_prestige_mid = 40;  // pedir_prestigio_medio
    Fixed ask_prestige_mid_mult;  // pedir_prestigio_medio_mult
    std::int32_t ask_prestige_high = 60;  // pedir_prestigio_alto
    Fixed ask_prestige_high_mult;  // pedir_prestigio_alto_mult
    Fixed ask_wronged_house;  // pedir_casa_agraviada
    Fixed ask_kin;  // pedir_pariente
    std::int32_t ask_kin_generations = 3;  // pedir_pariente_generaciones
    Fixed ask_bold;  // pedir_audaz
    Fixed ask_cautious;  // pedir_prudente
    std::int32_t ask_age_min = 14;  // pedir_edad_min
    std::int32_t ask_young_max = 15;  // pedir_joven_max
    std::int32_t ask_woman_max = 45;  // pedir_mujer_max
    std::int32_t watch_old_age = 50;  // vigias_mayores_edad
    std::int32_t ask_rest_min = 35;  // pedir_descanso_min
    std::int32_t ask_baby_days = 365;  // pedir_criatura_dias
    std::int32_t ask_repeat_days = 30;  // pedir_repetir_dias
    Fixed ask_unplayed;  // pedir_sin_jugador
    std::int32_t ask_unplayed_hunting = 5;  // pedir_sin_jugador_caza
    std::int32_t ask_talk_days = 30;  // pedir_comentario_dias
    std::int32_t ask_prestige_back = 5;  // pedir_prestigio_vuelta
    // Stage 4a (ADR 0063 §16.3).
    Fixed reach_far;  // alcance_lejos
    std::int32_t reach_far_minutes = 120;  // alcance_lejos_minutos
    std::int32_t gather_delay = 1;  // juntar_retraso
    std::int32_t gather_default = 5;  // juntar_defecto
    std::int32_t danger_far_minutes = 90;  // peligro_lejos_minutos
    Fixed fight_minimum;  // pelear_minimo
    Fixed morale_round;  // animo_asalto
    Fixed morale_noise;  // animo_azar
    Fixed wound_round;  // herida_asalto
    Fixed wound_round_cap;  // herida_asalto_tope
    std::int32_t alert_auto_days = 45;  // atentos_auto_dias
    std::int32_t infection_heal_level = 5;  // infeccion_curar_nivel
    Fixed infection_heal_mult;  // infeccion_curar_mult
    std::int32_t death_days_min = 1;  // muerte_dias_min
    std::int32_t death_days_max = 7;  // muerte_dias_max
    Fixed death_on_way;  // muerte_camino
    std::int32_t reach_near_minutes = 45;  // alcance_cerca_minutos
    Fixed reach_near_mult;  // alcance_cerca_mult
    // 0085 §3, the theft by situation (conflictos.md §17.3.2, P1410): the
    // thieves caught choose first.
    Fixed drop_base;                       // soltar_base
    Fixed stand_strength;                  // plantarse_fuerza
    Fixed stand_mult;                      // plantarse_mult
    std::int32_t drop_many_cattle = 3;     // soltar_mucho_vacas
    std::int32_t drop_small_per_cow = 3;   // soltar_menores_vaca
    Fixed drop_many;                       // soltar_mucho
    std::int32_t drop_fame_max = 40;       // soltar_fama_max
    Fixed drop_fame;                       // soltar_fama
    Fixed after_morale;                    // ir_tras_animo
    std::int32_t after_distrust = 40;      // ir_tras_recelo
    Fixed after_reach;                     // ir_tras_alcance (P1430)
    Fixed trail_lost_reach;                // rastro_alcance (P1447)
    Fixed wound_hasty;                     // herida_ya (P1457)
    // The enclosure at night (conflictos.md §17.3.1, P1411).
    Fixed pen_lookout;                     // cercado_vigia
    Fixed pen_no_lookout;                  // cercado_sin_vigia
    Fixed pen_flee_all;                    // cercado_huyen_todo
    Fixed pen_flee_part;                   // cercado_huyen_parte
    Fixed pen_fight_strength;              // cercado_pelea_fuerza
    Fixed pen_fight_more;                  // cercado_pelea_mas
    Fixed pen_fight_many;                  // cercado_pelea_gente
    std::int32_t pen_age_min = 16;         // cercado_edad_min
    std::int32_t pen_age_max = 60;         // cercado_edad_max
    Fixed pen_morale;                      // cercado_animo (P1435)
    // Going to their castro (conflictos.md §17.3.3, P1412; order 804).
    std::int32_t raid_days = 30;           // ir_su_castro_dias
    Fixed raid_clash;                      // su_castro_choque
    Fixed raid_defence;                    // su_castro_defensa
    std::int32_t raid_distrust = 40;       // su_castro_recelo
    Fixed raid_alone;                      // ir_sin_jugador
    Fixed raid_yes_bold;                   // su_castro_si_audaz (Antía, technical)
    Fixed raid_yes_cautious;               // su_castro_si_prudente (Antía, technical)
    Fixed raid_yes_weak;                   // su_castro_si_debil (Antía, technical)
    Fixed raid_turnout;                    // su_castro_acuden (P1490)
    std::int32_t raid_trust_back = 5;      // su_castro_confianza_vuelve (P1495)
    std::int32_t raid_trust_wounded = 2;   // su_castro_confianza_heridos (P1495)
    std::int32_t raid_trust_failed = 2;    // su_castro_confianza_fracaso (P1598)
};

struct WarData {
    std::array<Stance, war_code::kStances> stances{};
    std::array<Role, war_code::kRoles> roles{};
    std::array<Wound, war_code::kWounds> wounds{};
    std::array<Sequel, war_code::kSequels> sequels{};
    WarParams params;
    std::uint64_t fingerprint = 0;
};

struct WarLoadResult {
    std::optional<WarData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/guerra.json. Mirrors check_war in
// tools/validar_datos.py.
WarLoadResult war_from_json(const json::Value& document);
WarLoadResult load_war(const std::string& path);

}  // namespace galsim
