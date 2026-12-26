#pragma once

// The topics of the chats of "Una vida" (M2; design docs/diseno/conversacion.md
// §3-§7, §12, §13; phrases conversacion-frases.md; P530-P538, P695-P701,
// P785-P795). Data of data/charla.json: parameters, the ten topics (0-9) with
// their three answers, and the templates with their texts. Each text may carry
// one condition of a closed list (talk_cond, twin of TALK_CONDITIONS in
// tools/validar_datos.py). The logic lives in LifeSystem (life.hpp).

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaData;

// Topic codes (conversacion.md §4; fixed, only append).
namespace talk_topic {
inline constexpr std::uint8_t kNone = 0;       // "charlar de..." without content
inline constexpr std::uint8_t kHarvest = 1;    // the harvest and the weather
inline constexpr std::uint8_t kIllHungry = 2;  // hunger or someone ill
inline constexpr std::uint8_t kLifeEvent = 3;  // a union, a birth or a death
inline constexpr std::uint8_t kWork = 4;       // the hut being built
inline constexpr std::uint8_t kAssembly = 5;   // what comes when the houses meet
inline constexpr std::uint8_t kErrand = 6;     // what someone saw on an errand
inline constexpr std::uint8_t kGrievance = 7;  // a complaint
inline constexpr std::uint8_t kGossip = 8;     // gossip
inline constexpr std::uint8_t kRequest = 9;    // a small request
inline constexpr std::uint8_t kDispute = 10;   // M2b (§13.3): a dispute between houses
inline constexpr std::uint8_t kTopics = 11;
}  // namespace talk_topic

// The closed list of conditions (conversacion-frases.md §12, conversacion.md
// §13): code = index. Fixed, only append. Twin of TALK_CONDITIONS in
// tools/validar_datos.py. The core evaluates the M2 ones it has data for; the
// rest (M2b, "sin dato aún", derived data not yet there) are always false.
inline constexpr std::string_view kTalkConditions[] = {
    "callada", "habladora", "audaz", "timida", "en_siega", "en_siembra", "tras_siembra", "en_primavera",
    "en_otono", "otono_invierno", "helada_tardia", "mijo_sembrado", "panizo_sembrado", "cultivo_escanda",
    "cosecha_buena", "cosecha_mala", "bellota_buena", "bellota_mala", "comida_va_bien", "comida_va_justa",
    "comida_no_llega", "mal_de_pecho", "catarro_sin_mal_de_pecho", "alguien_cuida", "se_saltan_comidas",
    "casa_con_bellota", "hay_menores_en_casa", "tras_simiente_comida", "tu_casa_encabezas", "criatura_vive",
    "union_con_otro_castro", "hablas_con_la_pareja", "tiene_pariente_en_castro", "mayor_60", "menor_de_un_ano",
    "causa_fondo_mayor", "causa_fondo_menor", "causa_parto_criatura_vive", "causa_parto_criatura_muere",
    "causa_hambre", "causa_mal_de_pecho", "causa_violencia", "casa_habitable", "casa_acabada",
    "obra_casi_acabada", "obra_a_medias", "obra_empezada", "propone_tu_persona", "zona_lena", "zona_pasto",
    "zona_caza", "zona_pesca", "zona_recoleccion", "zona_piedra_barro", "tras_un_no", "casa_sin_escasez",
    "pariente_con_menos_nivel", "no_palabra", "contagiado_adulto", "lo_vio", "se_dice", "actividad_con_haz",
    // P695: the phase of the moon
    "luna_nueva", "luna_llena",
    // M2b (P850-P853): known to the validator, false until the core reads them
    "con_queja", "sin_queja", "pariente_ofendida", "pastor_nino", "con_dote", "con_pago", "deslinde",
    "arreglo_herencia", "se_apaga", "juramento", "ruptura", "herencia_pariente", "herencia_castro",
    "apartada_con_ninos", "lado_propio", "sin_lado",
    // the replies of the topic 3 default answer: the mother after a birth
    "nace_vivo",
    // P957: who speaks is not of the house and worked on that work that day
    "echo_una_mano",
    // Iria (§12.11): who speaks is / is not of the fact's house; and not of it, told as heard
    "de_la_casa", "ajena", "ajena_de_oidas",
    // QA 2 of M2 (Q2-3): who speaks is of her own house (topic 1, «¿Llegaremos?»)
    "de_tu_casa",
    // M2b (Iria, 19-12-2026): a dispute of scale B with a house of ours; the house would go to
    // the old castro; the wounded of 2g is kin of the led person
    "con_fuera", "castro_viejo", "herido_pariente",
    // Iria (QA 4 of the food, 2c-3): the fact's house does not reach the harvest, by the core's
    // own count (FoodSystem::just_kcal, pure): never the larder's light, which lives in memory
    // that is not saved (a template drawn by the core cannot read it)
    "casa_no_llega",
};
inline constexpr std::size_t kTalkConditionCount = std::size(kTalkConditions);
inline constexpr std::uint8_t kNoCondition = 0xFF;
// Code of a condition name, or kNoCondition.
std::uint8_t talk_condition_code(std::string_view name) noexcept;
namespace talk_cond {
inline constexpr std::uint8_t kQuiet = 0;
inline constexpr std::uint8_t kTalkative = 1;
inline constexpr std::uint8_t kBold = 2;
inline constexpr std::uint8_t kShy = 3;
inline constexpr std::uint8_t kCharacterLast = kShy;  // 0..3 are of character
}  // namespace talk_cond

// Where a template's topic comes from (its "fuente"; fixed names the core
// knows, conversacion.md §8.1). Fixed codes: only append.
namespace talk_source {
inline constexpr std::uint8_t kNone = 0;  // sin_tema
inline constexpr std::uint8_t kWeatherDay = 1;
inline constexpr std::uint8_t kHarvest = 2;
inline constexpr std::uint8_t kWeatherYear = 3;
inline constexpr std::uint8_t kChore = 4;      // faena
inline constexpr std::uint8_t kAcornYear = 5;
inline constexpr std::uint8_t kCatarro = 6;
inline constexpr std::uint8_t kInBed = 7;
inline constexpr std::uint8_t kShortage = 8;
inline constexpr std::uint8_t kHungerDays = 9;
inline constexpr std::uint8_t kExhaustion = 10;
inline constexpr std::uint8_t kBirth = 11;
inline constexpr std::uint8_t kUnion = 12;
inline constexpr std::uint8_t kDeath = 13;
inline constexpr std::uint8_t kTaskDone = 14;
inline constexpr std::uint8_t kDamage = 15;
inline constexpr std::uint8_t kCondition = 16;
inline constexpr std::uint8_t kHousing = 17;
inline constexpr std::uint8_t kNoMaterial = 18;
inline constexpr std::uint8_t kAssembly = 19;
inline constexpr std::uint8_t kErrandSeen = 20;
inline constexpr std::uint8_t kZoneChanged = 21;
inline constexpr std::uint8_t kWhatHappened = 22;
inline constexpr std::uint8_t kNoFood = 23;
inline constexpr std::uint8_t kNoHelp = 24;
inline constexpr std::uint8_t kFeast = 25;
inline constexpr std::uint8_t kNeglected = 26;
inline constexpr std::uint8_t kBrokenPromise = 27;
inline constexpr std::uint8_t kNoToRequest = 28;
inline constexpr std::uint8_t kSkill = 29;
inline constexpr std::uint8_t kContagion = 30;
inline constexpr std::uint8_t kSeed = 31;
inline constexpr std::uint8_t kExhaustedAgain = 32;
inline constexpr std::uint8_t kWorkDeclined = 33;
inline constexpr std::uint8_t kErrandNo = 34;
inline constexpr std::uint8_t kMindChild = 35;
inline constexpr std::uint8_t kAskWork = 36;
inline constexpr std::uint8_t kWood = 37;
inline constexpr std::uint8_t kHelp = 38;
// M2b (§13.5, P1149-P1163).
inline constexpr std::uint8_t kDisputeOpen = 39;    // 52 (10a)
inline constexpr std::uint8_t kDisputeClosed = 40;  // 54 (10b-10d)
inline constexpr std::uint8_t kSetAside = 41;       // 68 when it starts (10e)
inline constexpr std::uint8_t kLeaves = 42;         // 54 kLeaves, 69 kWarnLeft (10f)
inline constexpr std::uint8_t kLeaveTalk = 43;      // 69 kWarned (10i)
inline constexpr std::uint8_t kNeighbourTheft = 44; // 62 between neighbours (10h)
inline constexpr std::uint8_t kWounded = 45;        // 57 wound phase (2g)
inline constexpr std::uint8_t kSlaughter = 46;      // 75/76 of the castro (1k, 1l)
inline constexpr std::uint8_t kHerdHeir = 47;       // 73 kToKin/kToCastro (8g)
inline constexpr std::uint8_t kHouseTheft = 48;     // P1464: the steps of a theft case against another house (10g)
inline constexpr std::uint8_t kSources = 49;
}  // namespace talk_source
inline constexpr std::string_view kTalkSourceNames[] = {
    "sin_tema", "tiempo_dia", "cosecha", "tiempo_anio", "faena", "anio_bellota", "catarro", "en_cama", "escasez",
    "hambre_dias", "agotamiento", "nacimiento", "union", "muerte", "obra_tarea_hecha", "obra_dano", "obra_estado",
    "casa_bajo_techo", "obra_sin_material", "asamblea", "encargo_visto", "zona_cambia", "lo_que_ha_pasado",
    "no_comida", "no_ayuda", "fiesta", "tarea_dejada", "compromiso_roto", "no_a_peticion", "habilidad", "contagio",
    "simiente", "agotamiento_repetido", "no_obra", "no_encargo", "pedir_cuidar", "pedir_obra", "lena", "ayuda",
    "pleito", "pleito_cerrado", "apartada", "se_va", "hablan_de_irse", "robo_vecinos", "herido", "matanza",
    "herencia_ganado", "robo_casa",
};
static_assert(std::size(kTalkSourceNames) == talk_source::kSources);

struct TalkText {
    std::string text;
    std::uint8_t condition = kNoCondition;
    bool first_time = false;  // "primera_vez" (P925): only if she did not know it; never in a second voice
    // Iria (§12.11): a «Hoy» with «he/hemos + participio» told a day or more after the fact
    // takes its pair with the preterite («despues», «Ayer dejamos listo…»; the front-end says
    // «El otro día» from two days on); without a pair it is «solo_hoy»: never told later.
    std::string later;
    bool today_only = false;
    // M2b (P1153, P1179): not said to the face (the house pointed at is the led person's).
    bool not_to_face = false;
    // P1290: «sin_respuesta», a line that asks for nothing (heard as a company line: no answers, no cut).
    bool no_answer = false;
    // P1355 (Q2-12, §15.1 of the bank): «testigo», a detail only who saw it has (only with the grade
    // «lo vio»); «oidas», it already says it was heard (never after «velada_entrada»); «sin_sujeto»,
    // it names nobody (marked by the generator; never after «velada_entrada»).
    bool witness = false;
    bool hearsay = false;
    bool no_subject = false;
};

struct TalkReply {
    std::uint8_t condition = kNoCondition;  // kNoCondition: always
    std::vector<std::string> texts;
};

struct TalkAnswer {
    std::string id;
    std::vector<TalkText> texts;  // the words, by context (the front-end picks)
    std::vector<TalkReply> replies;
    // P1289: «cerrada_si», the answer is not offered while this condition holds (kNoCondition: never).
    std::uint8_t closed_if = kNoCondition;
};

// P1289: a group of answers of a topic («grupos»), for the templates whose «grupo_respuesta» names it.
struct TalkAnswerGroup {
    std::string id;
    std::array<TalkAnswer, 3> answers;
    std::uint8_t default_answer = 2;  // index 0-2
};

struct TalkTopicData {
    std::uint8_t code = 0;
    Fixed weight;
    std::int32_t validity_days = 1;
    std::array<TalkAnswer, 3> answers;
    std::uint8_t default_answer = 2;  // index 0-2
    // Topic 7 "contigo": its own weight, validity and answers.
    bool has_with_you = false;
    Fixed with_you_weight;
    std::int32_t with_you_validity_days = 1;
    std::array<TalkAnswer, 3> with_you_answers;
    std::uint8_t with_you_default = 1;
    // P1289: the other groups of answers (the topic's own, above, is group 0).
    std::vector<TalkAnswerGroup> groups;
};

struct TalkTemplate {
    std::string id;
    std::string key;  // "1a", "2b"... (the phrase bank)
    std::uint8_t topic = 0;
    std::uint8_t source = 0;                     // talk_source
    std::uint8_t own_condition = kNoCondition;   // the template's own (1j: good or bad year)
    std::vector<TalkText> texts;
    bool reviewed = false;                       // revisado_iria
    std::uint8_t answer_group = 0;               // P1289: 0 the topic's answers, k its groups[k - 1]
};

struct TalkParams {
    Fixed p_no_topic = Fixed::lit(0.1);
    Fixed p_company = Fixed::lit(0.5);  // P926: the company line of M1 when there is no topic
    std::int32_t max_requests_day = 1;
    Fixed mult_house = Fixed::lit(2.0);
    Fixed mult_kin = Fixed::lit(1.5);
    Fixed mult_known = Fixed::lit(0.2);
    Fixed mult_elder = Fixed::lit(1.5);
    Fixed mult_affected = Fixed::lit(2.0);
    Fixed mult_trust = Fixed::lit(1.5);
    Fixed mult_chore = Fixed::lit(0.3);
    Fixed mult_open_work = Fixed::lit(0.3);
    std::int32_t days_no_repeat = 7;
    std::int32_t voices_per_fact = 2;  // P925
    std::int32_t trust_cap = 2;
    std::int32_t max_known = 32;
    std::int32_t memory_days = 60;
    std::int32_t grievance_memory_days = 180;
    std::int32_t max_promises = 3;
    std::int32_t trust_kept = 2;
    std::int32_t trust_broken = -2;
    std::int32_t pardon_days = 30;
    std::int32_t same_phrase_days = 10;
    Fixed talkative_threshold = Fixed::lit(0.4);
    Fixed boldness_threshold = Fixed::lit(0.4);
    Fixed character_text_weight = Fixed::lit(3.0);
    std::int32_t days_after_sowing = 30;
    Fixed harvest_good = Fixed::lit(1.05);
    Fixed harvest_bad = Fixed::lit(0.80);
    Fixed acorn_good = Fixed::lit(1.25);
    Fixed acorn_bad = Fixed::lit(0.60);
    Fixed food_margin = Fixed::lit(0.25);
    std::int32_t acorn_house_weeks = 1;
    std::int32_t seed_days = 60;
    std::int32_t work_half = 250;
    std::int32_t work_almost = 750;
    std::int32_t no_food_days = 30;
    std::int32_t rain_slots = 2;
    std::int32_t chore_days = 14;
    std::int32_t hunger_low_days = 7;
    std::int32_t hunger_mid_days = 21;
    std::int32_t shortage_no_help_days = 14;
    Fixed feast_share_min = Fixed::lit(0.6);
    std::int32_t few_hands = 1;
    std::int32_t days_gossip_person = 30;  // P953: the same person and trade, once in these days
    std::int32_t inherit_respect_days = 7;  // P852: 8g from the day after these, counted from the death
    Fixed mult_out_castro = Fixed::lit(1.5);  // P1159: 10h told by who went out of the castro today
    std::int32_t same_phrase_fact_days = 14;  // P1244 (CT9b): the same phrase of the same fact, not by another before
    std::int32_t rumor_days_min = 1;          // P1255: a dispute of others starts to be told these days later, at least
    std::int32_t rumor_days_max = 5;          // ... and at most (uniform, TALK, a pure function of the seed and the fact)
};

// The words of the rhythm of Una vida (conversacion.md §12.9, P949-P952; Iria's
// phrases in conversacion-frases.md §14): only for the front-end.
struct TalkRhythm {
    std::vector<std::string> evening_intro;   // P949: how the evening's news begins («Se dice por el castro que…»)
    std::vector<std::string> evening_work;    // P957: the evening's news of who worked on that work («Hoy he estado en…»)
    std::string leave_warning;                // P950: after the answer that promises («(dejarás {tarea})»)
    std::vector<std::string> reason_reproach; // P950: the house's reproach that names the promise ({persona}, {tarea})
    std::vector<std::string> kept;            // P952: the line of a promise kept ({persona})
    std::vector<std::string> thanks;          // P952: the thanks, a company line
    std::vector<std::string> dawn_warning;    // P966: the dawn of a promise whose task changed ({tarea}, {la}, {persona})
    // §12.13-§12.14 (P972-P976, P1046-P1051; bank §14). Those marked «fixed» are read by
    // position (the loader checks their size: kRhythmFixed in talk.cpp).
    std::vector<std::string> evening_house_work;  // P973: the evening of her house's work she did not see
    std::vector<std::string> visit_kept;          // P1049, fixed 2: a visit kept (1 to see someone, 2 the house)
    std::vector<std::string> dawn_promise;        // P976, fixed 2: the dawn of a promise (1 the rest, 2 minding)
    std::vector<std::string> dawn_changed;        // P976 (P966), fixed 2: the task of her house changed
    std::vector<std::string> dawn_hint;           // P976, fixed 2: the hint below, in grey
    std::vector<std::string> food_answers;        // P972, fixed 2: the answers to the request for food (3: silence)
    std::array<std::vector<std::string>, 3> food_replies;  // P972: the replies to each (the 3rd: to the silence)
    std::vector<std::string> visit_plan;          // P1050, fixed 3: the plan of the day
    std::vector<std::string> visit_arrival;       // P1050, fixed 3: who is there
    std::vector<std::string> visit_where;         // P1050, fixed 10: {donde}
    std::vector<std::string> visit_in_vain;       // P1050, fixed 4: not there
    std::vector<std::string> visit_thanks;        // P1049, fixed 5: the thanks that evening
    std::vector<std::string> mourning_thanks;     // P1049: the thanks in a house in mourning
    std::vector<std::string> work_no_task;        // P1051, fixed 2: the work of another house without a task
    std::vector<std::string> work_why;            // P1051, fixed 4: {motivo_obra}
    // QA 3 of M2 (§12.16, P1164-P1175, Q3-12; bank §14, passed from §19).
    std::vector<std::string> dawn_in_vain;        // P1164, fixed 6: at dawn, what she can no longer keep (fever, bed, wound × go, mind)
    std::vector<std::string> night_in_vain;       // P1164, fixed 2: it went wrong after dawn (go, mind)
    std::vector<std::string> vain_why;            // P1164, fixed 3: {motivo_balde} (fever, bed, wound)
    std::vector<std::string> visit_cut;           // P1166, fixed 2: the cut before leaving (to see someone, the house)
    std::vector<std::string> visit_cut_hint;      // P1166, fixed 1: below the cut, in grey
    std::vector<std::string> visit_dawn_hint;     // P1166, fixed 1: the hint of the dawn of a visit
    std::vector<std::string> visit_broken;        // P1167, fixed 2: at night, the visit she did not make
    std::vector<std::string> puerperium_answer;   // P1168, fixed 1: instead of promising to go out
    std::vector<std::string> baby_tag;            // P1168, fixed 1: «, con {nino} en brazos»
    std::vector<std::string> work_kept;           // P1171, fixed 1: a hand kept in another house's work
    std::vector<std::string> visitor_arrival;     // P1175, fixed 3: the visit that comes (ill, birth, mourning)
    std::vector<std::string> visitor_ill;         // P1175: the company line of who comes to see someone in bed
    std::vector<std::string> visitor_birth;       // P1175: ... for a birth
    std::vector<std::string> visitor_mourning;    // P1175: ... to a house in mourning
    std::vector<std::string> child_death;         // Q3-12, fixed 2: the news of the death of a child (under work_age, older)
    std::vector<std::string> child_death_own;     // Iria 20-12, fixed 4: told to its parent (under work_age, older) or sibling (idem)
    std::vector<std::string> visitor_you_arrival; // P1207: the visit that comes to see the led person in bed (drawn)
    std::vector<std::string> visitor_you_ill;     // P1207: the company line said to her (drawn)
    std::vector<std::string> dowry_tag;           // P1155, fixed 4: the coletilla con_dote of 3b (1-3 kOut, 4 kIn)
    // QA 4 (§12.19, P1220-P1225; Iria, 20-12-2026).
    std::vector<std::string> evening_taken_hint;     // P1220, fixed 2: tomorrow already promised (1 a visit, 2 a work)
    std::vector<std::string> evening_assembly_hint;  // P1221 a, fixed 1: tomorrow's evening is the assembly's
    std::vector<std::string> dawn_assembly;          // P1221 b, fixed 2: at dawn, the visit of the assembly's evening (1 to see someone, 2 the house)
    std::vector<std::string> child_death_told_own;   // P1225 a, fixed 2: the family tells its child's death (1 a parent, 2 a sibling)
    std::vector<std::string> birth_own;              // P1225 (Q4-8), fixed 2: the mother or the father tell their birth
    std::vector<std::string> same_house_answer;      // Q4-8: «Pasaré por su casa» said to that house (drawn)
    // M2b (§12.20, P1239): 10h, a theft between neighbours, has its own two answers (Roi) and replies (Iria).
    std::vector<std::string> theft_answers;          // fixed 2: 1 «¿Y si vienen a por lo nuestro?», 2 «Allá ellos.» (default)
    std::vector<std::string> theft_replies;          // the reply to the 1 (drawn with TALK, never the last one again)
    // P1464 (ADR 0063 §21.13; bank §23, passed to §14): 10g, a theft against another house of the castro.
    std::vector<std::string> house_theft_answers;    // fixed 6: by step, a pair (the question, the default): 1, 2-3, 4-5
    std::vector<std::string> house_theft_who;        // fixed 7: «¿Se sabe quién fue?»: 1-3 known, 4-7 not (5 step 1, 7 steps 4-5)
    std::vector<std::string> house_theft_now;        // fixed 6: «¿Y ahora qué?»: 1-3, 4 another house, 5 the house, 6 outsiders
    std::vector<std::string> house_theft_how_answer; // fixed 1: «¿Y en qué ha quedado?» (P1477: steps 1, 4, 5 and 6 once known)
    std::vector<std::string> house_theft_how;        // fixed 16: its reply by the state of the case (the text's case_state; «casa»: of the house)
    // P1242 (§12.21): topic 10 by case (LifeSystem::dispute_case); the last answer of each is the default.
    std::vector<std::string> closed_answers;         // A, 10b, fixed 2: «¿Y cómo quedó la cosa?», «Mejor así.»
    std::vector<std::string> closed_how_replies;     // A, 10b, fixed 3: by how it closed (compensation, agreement, other; P1265)
    std::vector<std::string> unsettled_answers;      // A, 10c, fixed 2: «Eso no está cerrado.», «Mejor dejarlo estar.»
    std::vector<std::string> unsettled_replies;      // A, 10c: drawn
    std::vector<std::string> outside_answers;        // B, fixed 2: «¿Y qué van a hacer {fuera}?», «Ya se calmarán.»
    std::vector<std::string> outside_replies;        // B: drawn
    std::vector<std::string> party_answers;          // C, fixed 3: the question, «A ver si se arregla pronto.» (+1), «No me meto.»
    std::vector<std::string> party_replies;          // C: drawn
    std::vector<std::string> your_house_answers;     // D, fixed 2: «¿Y tú de parte de quién estás?», «Ya lo arreglaremos nosotros.»
    std::vector<std::string> your_side_replies;      // D, fixed 3: by the side (none, your house, the other)
    // E2d (economia.md §16.6, P1279; §20 of the bank): the help between kin in Una vida. Holes
    // {cosa}, {cantidad}, {estacion}, {cabeza} (TalkFill).
    std::vector<std::string> lend_ask;               // pide_grano: a kin house asks hers for grain (drawn)
    std::vector<std::string> seed_ask;               // pide_simiente: ... for the seed of {cosa} (drawn)
    std::vector<std::string> lend_answers;           // respuesta_pide, fixed 3: all, the half, no (905)
    std::array<std::vector<std::string>, 3> lend_replies;  // replica_pide_si, _mitad, _no (drawn)
    std::vector<std::string> lend_advice;            // pide_no_encabezas, fixed 3: give, do not, nothing (905)
    std::vector<std::string> lend_given;             // te_dan, fixed 4: yes, less, no, no because hers refused (903)
    std::vector<std::string> repaid;                 // devuelven: 92 to her house, all (drawn)
    std::vector<std::string> repaid_part;            // devuelven_parte: 92 not all (drawn)
    std::vector<std::string> repaid_thanks;          // gracias_devuelto (drawn; one in two, none)
    std::vector<std::string> repay_now;              // devolver_ya, fixed 1 (904)
    std::vector<std::string> repay_now_replies;      // replica_devolver_ya (drawn)
    std::vector<std::string> forgive;                // perdonar, fixed 1 (906)
    std::vector<std::string> forgive_replies;        // replica_perdonar (drawn)
    std::vector<std::string> forgiven;               // te_perdonan: 94 to her house (drawn)
    std::vector<std::string> debt_open;              // deuda_10a: a dispute whose origin is a debt, open (drawn with 10a)
    std::vector<std::string> debt_closed;            // deuda_10b, fixed 3: paid all, paid part, forgiven
    std::vector<std::string> debt_unsettled;         // deuda_10c (drawn with 10c)
    std::vector<std::string> debt_fight;             // deuda_10d (drawn with 10d)
    std::vector<std::string> debt_closed_how;        // replica_cerrado_como_deuda, fixed 3 (as deuda_10b)
};

struct TalkData {
    TalkParams params;
    std::array<TalkTopicData, talk_topic::kTopics> topics;
    std::vector<TalkTemplate> templates;  // code = index (only append)
    std::vector<bool> with_bundle;        // con_haz, by agenda activity code
    TalkRhythm rhythm;                    // "ritmo" (optional: without it, those lines do not come)
    // Templates of each source, in code order (derived at load).
    std::array<std::vector<std::uint8_t>, talk_source::kSources> by_source;
    std::uint64_t fingerprint = 0;
    const TalkTemplate* find(std::string_view id) const noexcept;
    // P1289: the three answers of a chat (its template's group; topic 7 "contigo", its own) and the
    // default (0-2). One definition for the core, the text and the criteria.
    const std::array<TalkAnswer, 3>& answers_of(std::uint8_t topic, std::uint8_t tmpl, bool with_you) const noexcept;
    std::uint8_t default_of(std::uint8_t topic, std::uint8_t tmpl, bool with_you) const noexcept;
    // P1290: the text drawn asks for no answer.
    bool no_answer(std::uint8_t tmpl, std::uint8_t text) const noexcept;
};

struct TalkLoadResult {
    std::optional<TalkData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

TalkLoadResult talk_from_json(const json::Value& document, const AgendaData& agenda);
TalkLoadResult load_talk(const std::string& path, const AgendaData& agenda);

// How talkative a person is, -1..+1 (conversacion.md §3): a pure function of
// the world seed and the person (stream "TALK", purpose 0), no state.
Fixed talkativeness(const World& world, PersonId person) noexcept;
// Stream ids of the talk: the tag "TALK", a purpose, a person and a day.
std::uint64_t talk_stream_key(std::uint64_t purpose, std::uint64_t person, std::int64_t day) noexcept;
// Day of the moon's cycle, 0..29 (P695): a pure function of the day count,
// a cycle of 29.53 days; 0-2 new moon, 14-16 full moon.
std::int32_t moon_day(std::int64_t days_elapsed) noexcept;

}  // namespace galsim
