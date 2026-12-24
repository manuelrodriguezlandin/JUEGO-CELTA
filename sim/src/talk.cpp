#include "galsim/talk.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/random.hpp"

namespace galsim {
namespace {

TalkLoadResult fail(std::string message) {
    TalkLoadResult r;
    r.error = "charla: " + std::move(message);
    return r;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const std::optional<std::string_view> s = value->as_string();
    return s ? std::string(*s) : std::string();
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    for (const char c : text) h = hash_mix(h, static_cast<unsigned char>(c));
    return hash_mix(h, 0xFF);
}

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t TalkParams::*integer;
    Fixed TalkParams::*fixed;
    Fixed lo;
    Fixed hi;
};
using TP = TalkParams;
// Twin of TALK_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kTalkParameters[] = {
    {"p_charla_sin_tema", "probabilidad", nullptr, &TP::p_no_topic, Fixed::lit(0), Fixed::lit(1)},
    {"p_compania", "probabilidad", nullptr, &TP::p_company, Fixed::lit(0), Fixed::lit(1)},
    {"max_peticiones_dia", "peticiones", &TP::max_requests_day, nullptr, Fixed::lit(0), Fixed::lit(3)},
    {"mult_casa", "factor", nullptr, &TP::mult_house, Fixed::lit(0), Fixed::lit(10)},
    {"mult_pariente", "factor", nullptr, &TP::mult_kin, Fixed::lit(0), Fixed::lit(10)},
    {"mult_ya_sabido", "factor", nullptr, &TP::mult_known, Fixed::lit(0), Fixed::lit(1)},
    {"mult_mayor", "factor", nullptr, &TP::mult_elder, Fixed::lit(0), Fixed::lit(10)},
    {"mult_afectado", "factor", nullptr, &TP::mult_affected, Fixed::lit(0), Fixed::lit(10)},
    {"mult_confianza", "factor", nullptr, &TP::mult_trust, Fixed::lit(0), Fixed::lit(10)},
    {"mult_faena", "factor", nullptr, &TP::mult_chore, Fixed::lit(0), Fixed::lit(1)},
    {"mult_obra_sin_suceso", "factor", nullptr, &TP::mult_open_work, Fixed::lit(0), Fixed::lit(1)},
    {"dias_sin_repetir", "dias", &TP::days_no_repeat, nullptr, Fixed::lit(1), Fixed::lit(60)},
    {"voces_por_hecho", "voces", &TP::voices_per_fact, nullptr, Fixed::lit(1), Fixed::lit(3)},
    {"tope_confianza_charla", "puntos", &TP::trust_cap, nullptr, Fixed::lit(0), Fixed::lit(20)},
    {"max_sabido", "cosas", &TP::max_known, nullptr, Fixed::lit(1), Fixed::lit(256)},
    {"dias_memoria", "dias", &TP::memory_days, nullptr, Fixed::lit(1), Fixed::lit(3650)},
    {"dias_memoria_agravio", "dias", &TP::grievance_memory_days, nullptr, Fixed::lit(1), Fixed::lit(3650)},
    {"max_compromisos", "compromisos", &TP::max_promises, nullptr, Fixed::lit(0), Fixed::lit(10)},
    {"confianza_cumplir", "puntos", &TP::trust_kept, nullptr, Fixed::lit(0), Fixed::lit(20)},
    {"confianza_incumplir", "puntos", &TP::trust_broken, nullptr, Fixed::lit(-20), Fixed::lit(0)},
    {"dias_perdon", "dias", &TP::pardon_days, nullptr, Fixed::lit(0), Fixed::lit(365)},
    {"dias_misma_frase", "dias", &TP::same_phrase_days, nullptr, Fixed::lit(0), Fixed::lit(60)},
    {"umbral_habladora", "caracter", nullptr, &TP::talkative_threshold, Fixed::lit(0), Fixed::lit(1)},
    {"umbral_audacia", "caracter", nullptr, &TP::boldness_threshold, Fixed::lit(0), Fixed::lit(1)},
    {"peso_texto_caracter", "factor", nullptr, &TP::character_text_weight, Fixed::lit(0), Fixed::lit(20)},
    {"dias_tras_siembra", "dias", &TP::days_after_sowing, nullptr, Fixed::lit(0), Fixed::lit(120)},
    {"cosecha_buena", "proporcion", nullptr, &TP::harvest_good, Fixed::lit(0), Fixed::lit(5)},
    {"cosecha_mala", "proporcion", nullptr, &TP::harvest_bad, Fixed::lit(0), Fixed::lit(5)},
    {"bellota_buena", "factor", nullptr, &TP::acorn_good, Fixed::lit(0), Fixed::lit(5)},
    {"bellota_mala", "factor", nullptr, &TP::acorn_bad, Fixed::lit(0), Fixed::lit(5)},
    {"comida_margen", "proporcion", nullptr, &TP::food_margin, Fixed::lit(0), Fixed::lit(5)},
    {"bellota_casa_semanas", "semanas", &TP::acorn_house_weeks, nullptr, Fixed::lit(0), Fixed::lit(52)},
    {"simiente_dias", "dias", &TP::seed_days, nullptr, Fixed::lit(0), Fixed::lit(365)},
    {"obra_a_medias", "milesimas", &TP::work_half, nullptr, Fixed::lit(0), Fixed::lit(1000)},
    {"obra_casi", "milesimas", &TP::work_almost, nullptr, Fixed::lit(0), Fixed::lit(1000)},
    {"no_comida_dias", "dias", &TP::no_food_days, nullptr, Fixed::lit(0), Fixed::lit(365)},
    {"lluvia_franjas", "franjas", &TP::rain_slots, nullptr, Fixed::lit(1), Fixed::lit(3)},
    {"faena_dias", "dias", &TP::chore_days, nullptr, Fixed::lit(0), Fixed::lit(60)},
    {"hambre_baja_dias", "dias", &TP::hunger_low_days, nullptr, Fixed::lit(1), Fixed::lit(120)},
    {"hambre_media_dias", "dias", &TP::hunger_mid_days, nullptr, Fixed::lit(1), Fixed::lit(365)},
    {"escasez_sin_ayuda_dias", "dias", &TP::shortage_no_help_days, nullptr, Fixed::lit(0), Fixed::lit(365)},
    {"fiesta_parte_min", "proporcion", nullptr, &TP::feast_share_min, Fixed::lit(0), Fixed::lit(1)},
    {"pocos_brazos", "personas", &TP::few_hands, nullptr, Fixed::lit(0), Fixed::lit(10)},
    {"dias_chisme_persona", "dias", &TP::days_gossip_person, nullptr, Fixed::lit(0), Fixed::lit(365)},
    {"herencia_dias_respeto", "dias", &TP::inherit_respect_days, nullptr, Fixed::lit(0), Fixed::lit(60)},
    {"mult_fuera_castro", "factor", nullptr, &TP::mult_out_castro, Fixed::lit(0), Fixed::lit(10)},
    {"dias_misma_frase_hecho", "dias", &TP::same_phrase_fact_days, nullptr, Fixed::lit(0), Fixed::lit(60)},
    {"rumor_dias_min", "dias", &TP::rumor_days_min, nullptr, Fixed::lit(0), Fixed::lit(30)},
    {"rumor_dias_max", "dias", &TP::rumor_days_max, nullptr, Fixed::lit(0), Fixed::lit(30)},
};

constexpr std::uint64_t kTalkStreamTag = 0x54414C4BULL << 32;  // "TALK"

// Reads one text: a string, or {"texto": ..., "si": ...}.
std::optional<TalkText> read_text(const json::Value& v, std::string& error) {
    TalkText t;
    if (v.as_string()) {
        t.text = text_of(&v);
    } else {
        t.text = text_of(v.find("texto"));
        const std::string cond = text_of(v.find("si"));
        if (!cond.empty()) {
            t.condition = talk_condition_code(cond);
            if (t.condition == kNoCondition) {
                error = "unknown condition \"" + cond + "\"";
                return std::nullopt;
            }
        }
        if (const json::Value* first = v.find("primera_vez")) {
            const std::optional<bool> b = first->as_bool();
            if (!b || !*b) {
                error = "primera_vez must be true";
                return std::nullopt;
            }
            t.first_time = true;
        }
        if (const json::Value* later = v.find("despues")) {
            t.later = text_of(later);
            if (!later->as_string() || t.later.empty()) {
                error = "despues must be a non-empty string";
                return std::nullopt;
            }
        }
        if (const json::Value* only = v.find("solo_hoy")) {
            const std::optional<bool> b = only->as_bool();
            if (!b || !*b) {
                error = "solo_hoy must be true";
                return std::nullopt;
            }
            t.today_only = true;
        }
        if (const json::Value* face = v.find("no_a_tu_casa")) {
            const std::optional<bool> b = face->as_bool();
            if (!b || !*b) {
                error = "no_a_tu_casa must be true";
                return std::nullopt;
            }
            t.not_to_face = true;
        }
        if (const json::Value* none = v.find("sin_respuesta")) {
            const std::optional<bool> b = none->as_bool();
            if (!b || !*b) {
                error = "sin_respuesta must be true";
                return std::nullopt;
            }
            t.no_answer = true;
        }
        // P1355: the marks of who can say it after the evening's «de oídas».
        for (const auto& [key, flag] : {std::pair<const char*, bool*>{"testigo", &t.witness}, {"oidas", &t.hearsay},
                                        {"sin_sujeto", &t.no_subject}}) {
            if (const json::Value* mark = v.find(key)) {
                const std::optional<bool> b = mark->as_bool();
                if (!b || !*b) {
                    error = std::string(key) + " must be true";
                    return std::nullopt;
                }
                *flag = true;
            }
        }
        if (t.witness && t.hearsay) {
            error = "testigo and oidas cannot go together";
            return std::nullopt;
        }
    }
    if (t.text.empty()) {
        error = "empty text";
        return std::nullopt;
    }
    return t;
}

// Three answers, exactly one "por_defecto".
bool read_answers(const json::Value* list, std::array<TalkAnswer, 3>& out, std::uint8_t& default_index,
                  std::string& error, std::uint64_t& h) {
    if (list == nullptr || !list->is_array() || list->size() != 3) {
        error = "\"respuestas\" must have exactly 3 answers";
        return false;
    }
    int defaults = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        const json::Value& a = list->items()[i];
        out[i].id = text_of(a.find("id"));
        if (out[i].id.empty()) {
            error = "answer without \"id\"";
            return false;
        }
        h = mix_text(h, out[i].id);
        if (const std::string closed = text_of(a.find("cerrada_si")); !closed.empty()) {
            out[i].closed_if = talk_condition_code(closed);
            if (out[i].closed_if == kNoCondition) {
                error = "unknown condition \"" + closed + "\"";
                return false;
            }
            h = hash_mix(h, 0x4345ULL + out[i].closed_if);  // "CE" (cerrada)
        }
        const json::Value* def = a.find("por_defecto");
        if (def != nullptr && def->as_bool().value_or(false)) {
            ++defaults;
            default_index = static_cast<std::uint8_t>(i);
        }
        const json::Value* texts = a.find("textos");
        if (texts == nullptr || !texts->is_array() || texts->size() == 0) {
            error = "answer " + out[i].id + " without \"textos\"";
            return false;
        }
        for (const json::Value& t : texts->items()) {
            std::optional<TalkText> text = read_text(t, error);
            if (!text) return false;
            if (text->no_answer) {
                error = "sin_respuesta only in the texts of a template";
                return false;
            }
            out[i].texts.push_back(std::move(*text));
        }
        if (const json::Value* replies = a.find("replicas"); replies != nullptr) {
            if (!replies->is_array()) {
                error = "\"replicas\" must be an array";
                return false;
            }
            for (const json::Value& r : replies->items()) {
                TalkReply reply;
                const std::string cond = text_of(r.find("si"));
                if (!cond.empty()) {
                    reply.condition = talk_condition_code(cond);
                    if (reply.condition == kNoCondition) {
                        error = "unknown condition \"" + cond + "\"";
                        return false;
                    }
                }
                const json::Value* rt = r.find("textos");
                if (rt == nullptr || !rt->is_array() || rt->size() == 0) {
                    error = "reply without \"textos\"";
                    return false;
                }
                for (const json::Value& t : rt->items()) reply.texts.push_back(text_of(&t));
                out[i].replies.push_back(std::move(reply));
            }
        }
    }
    if (defaults != 1) {
        error = "exactly one answer must be \"por_defecto\"";
        return false;
    }
    return true;
}

}  // namespace

std::uint8_t talk_condition_code(std::string_view name) noexcept {
    for (std::size_t i = 0; i < kTalkConditionCount; ++i) {
        if (kTalkConditions[i] == name) return static_cast<std::uint8_t>(i);
    }
    return kNoCondition;
}

const TalkTemplate* TalkData::find(std::string_view id) const noexcept {
    for (const TalkTemplate& t : templates) {
        if (t.id == id) return &t;
    }
    return nullptr;
}

const std::array<TalkAnswer, 3>& TalkData::answers_of(std::uint8_t topic, std::uint8_t tmpl, bool with_you) const noexcept {
    const TalkTopicData& t = topics[topic < talk_topic::kTopics ? topic : 0];
    if (with_you) return t.with_you_answers;
    const std::uint8_t g = tmpl < templates.size() ? templates[tmpl].answer_group : std::uint8_t{0};
    return g != 0 && g <= t.groups.size() ? t.groups[g - 1U].answers : t.answers;
}

std::uint8_t TalkData::default_of(std::uint8_t topic, std::uint8_t tmpl, bool with_you) const noexcept {
    const TalkTopicData& t = topics[topic < talk_topic::kTopics ? topic : 0];
    if (with_you) return t.with_you_default;
    const std::uint8_t g = tmpl < templates.size() ? templates[tmpl].answer_group : std::uint8_t{0};
    return g != 0 && g <= t.groups.size() ? t.groups[g - 1U].default_answer : t.default_answer;
}

bool TalkData::no_answer(std::uint8_t tmpl, std::uint8_t text) const noexcept {
    return tmpl < templates.size() && text < templates[tmpl].texts.size() && templates[tmpl].texts[text].no_answer;
}

TalkLoadResult talk_from_json(const json::Value& document, const AgendaData& agenda) {
    if (text_of(document.find("esquema")) != "charla") return fail("expected \"esquema\": \"charla\"");
    TalkData data;
    std::uint64_t h = kHashSeed;
    // Parameters.
    const json::Value* params = document.find("registros");
    if (params == nullptr || !params->is_array()) return fail("missing \"registros\" array");
    std::array<bool, std::size(kTalkParameters)> seen{};
    for (std::size_t i = 0; i < params->size(); ++i) {
        const json::Value& r = params->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        std::size_t slot = std::size(kTalkParameters);
        for (std::size_t p = 0; p < std::size(kTalkParameters); ++p) {
            if (kTalkParameters[p].id == id) slot = p;
        }
        if (slot == std::size(kTalkParameters)) return fail(where + ": unknown parameter");
        if (seen[slot]) return fail(where + ": repeated parameter");
        seen[slot] = true;
        const ParamSlot& s = kTalkParameters[slot];
        if (text_of(r.find("unidad")) != s.unit) return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
        const json::Value* value = r.find("valor");
        const std::optional<Fixed> v = value != nullptr ? value->as_fixed() : std::nullopt;
        if (!v || *v < s.lo || *v > s.hi) return fail(where + ": \"valor\" out of its range");
        if (s.integer != nullptr) {
            const std::optional<std::int64_t> n = value->as_int();
            if (!n) return fail(where + ": \"valor\" must be an integer");
            data.params.*(s.integer) = static_cast<std::int32_t>(*n);
        } else {
            data.params.*(s.fixed) = *v;
        }
        h = mix_text(h, id);
        h = hash_mix(h, static_cast<std::uint64_t>(v->raw()));
    }
    for (std::size_t p = 0; p < std::size(kTalkParameters); ++p) {
        if (!seen[p]) return fail("missing parameter " + std::string(kTalkParameters[p].id));
    }
    if (data.params.work_almost < data.params.work_half) return fail("obra_casi must be >= obra_a_medias");
    if (data.params.rumor_days_max < data.params.rumor_days_min) return fail("rumor_dias_max must be >= rumor_dias_min");
    if (data.params.acorn_good < data.params.acorn_bad) return fail("bellota_buena must be >= bellota_mala");
    if (data.params.harvest_good < data.params.harvest_bad) return fail("cosecha_buena must be >= cosecha_mala");
    // con_haz.
    data.with_bundle.assign(agenda.activities.size(), false);
    if (const json::Value* bundle = document.find("con_haz"); bundle != nullptr) {
        if (!bundle->is_array()) return fail("\"con_haz\" must be an array");
        for (const json::Value& v : bundle->items()) {
            const std::string name = text_of(&v);
            const Activity* a = agenda.find_activity(name);
            if (a == nullptr) return fail("con_haz: unknown activity \"" + name + "\"");
            data.with_bundle[static_cast<std::size_t>(a - agenda.activities.data())] = true;
            h = mix_text(h, name);
        }
    }
    // The words of the rhythm (§12.9): all optional, strings only.
    if (const json::Value* rhythm = document.find("ritmo"); rhythm != nullptr) {
        if (!rhythm->is_object()) return fail("\"ritmo\" must be an object");
        const auto list = [&](std::string_view key, std::vector<std::string>& into) -> bool {
            const json::Value* v = rhythm->find(key);
            if (v == nullptr) return true;
            if (!v->is_array()) return false;
            for (const json::Value& t : v->items()) {
                if (!t.as_string() || text_of(&t).empty()) return false;
                into.push_back(text_of(&t));
                h = mix_text(h, into.back());
            }
            return true;
        };
        TalkRhythm& r = data.rhythm;
        if (!list("velada_entrada", r.evening_intro) || !list("reproche_motivo", r.reason_reproach) || !list("cumplido", r.kept) ||
            !list("gracias", r.thanks) || !list("velada_obra", r.evening_work) || !list("aviso_alba", r.dawn_warning)) {
            return fail("ritmo: each list must be an array of non-empty strings");
        }
        // §12.13-§12.14: the lists read by position have a fixed size (0: any; twin of RHYTHM_FIXED in
        // tools/charla_desde_frases.py and validar_datos.py). Absent: those lines do not come.
        const struct {
            std::string_view key;
            std::vector<std::string>* into;
            std::size_t size;
        } more[] = {{"velada_casa_obra", &r.evening_house_work, 0}, {"cumplido_visita", &r.visit_kept, 2}, {"aviso_alba_p976", &r.dawn_promise, 2},
                    {"aviso_alba_cambio", &r.dawn_changed, 2},      {"pista_alba", &r.dawn_hint, 2},
                    {"comida_respuesta", &r.food_answers, 2},       {"comida_replica_1", &r.food_replies[0], 0},
                    {"comida_replica_2", &r.food_replies[1], 0},    {"comida_replica_3", &r.food_replies[2], 0},
                    {"visita_plan", &r.visit_plan, 3},              {"visita_llegada", &r.visit_arrival, 3},
                    {"visita_donde", &r.visit_where, 10},           {"visita_balde", &r.visit_in_vain, 4},
                    {"gracias_visita", &r.visit_thanks, 5},         {"gracias_luto", &r.mourning_thanks, 0},
                    {"obra_sin_tarea", &r.work_no_task, 2},         {"motivo_obra", &r.work_why, 4},
                    {"alba_en_balde", &r.dawn_in_vain, 6},          {"noche_en_balde", &r.night_in_vain, 2},
                    {"motivo_balde", &r.vain_why, 3},               {"corte_visita", &r.visit_cut, 2},
                    {"pista_corte_visita", &r.visit_cut_hint, 1},   {"pista_alba_visita", &r.visit_dawn_hint, 1},
                    {"visita_rota", &r.visit_broken, 2},            {"respuesta_puerperio", &r.puerperium_answer, 1},
                    {"coletilla_lactante", &r.baby_tag, 1},         {"cumplido_obra", &r.work_kept, 1},
                    {"viene_llegada", &r.visitor_arrival, 3},       {"viene_enfermo", &r.visitor_ill, 0},
                    {"viene_nacimiento", &r.visitor_birth, 0},      {"viene_luto", &r.visitor_mourning, 0},
                    {"muerte_criatura_parte", &r.child_death, 2},    {"muerte_criatura_propia", &r.child_death_own, 4},
                    {"viene_ti_llegada", &r.visitor_you_arrival, 0}, {"viene_ti_enfermo", &r.visitor_you_ill, 0},
                    {"coletilla_dote", &r.dowry_tag, 4},
                    {"pista_velada_ocupada", &r.evening_taken_hint, 2}, {"pista_velada_asamblea", &r.evening_assembly_hint, 1},
                    {"alba_en_balde_asamblea", &r.dawn_assembly, 2}, {"muerte_criatura_cuenta_propia", &r.child_death_told_own, 2},
                    {"nacimiento_propio", &r.birth_own, 2},         {"respuesta_misma_casa", &r.same_house_answer, 0},
                    {"respuesta_robo_vecinos", &r.theft_answers, 2}, {"robo_vecino_replica", &r.theft_replies, 0},
                    {"respuesta_robo_casa", &r.house_theft_answers, 6}, {"replica_robo_sabe", &r.house_theft_who, 7},
                    {"replica_robo_ahora", &r.house_theft_now, 6},
                    {"respuesta_robo_quedado", &r.house_theft_how_answer, 1}, {"replica_robo_quedado", &r.house_theft_how, 16},
                    {"respuesta_cerrado", &r.closed_answers, 2},    {"replica_cerrado_como", &r.closed_how_replies, 3},
                    {"respuesta_no_cerrado", &r.unsettled_answers, 2}, {"replica_no_cerrado", &r.unsettled_replies, 0},
                    {"respuesta_con_fuera", &r.outside_answers, 2}, {"replica_con_fuera", &r.outside_replies, 0},
                    {"respuesta_parte", &r.party_answers, 3},       {"replica_parte", &r.party_replies, 0},
                    {"respuesta_tu_casa", &r.your_house_answers, 2}, {"replica_tu_lado", &r.your_side_replies, 3},
                    {"pide_grano", &r.lend_ask, 0},                 {"pide_simiente", &r.seed_ask, 0},
                    {"respuesta_pide", &r.lend_answers, 3},         {"replica_pide_si", &r.lend_replies[0], 0},
                    {"replica_pide_mitad", &r.lend_replies[1], 0},  {"replica_pide_no", &r.lend_replies[2], 0},
                    {"pide_no_encabezas", &r.lend_advice, 3},       {"te_dan", &r.lend_given, 4},
                    {"devuelven", &r.repaid, 0},                    {"devuelven_parte", &r.repaid_part, 0},
                    {"gracias_devuelto", &r.repaid_thanks, 0},      {"devolver_ya", &r.repay_now, 1},
                    {"replica_devolver_ya", &r.repay_now_replies, 0}, {"perdonar", &r.forgive, 1},
                    {"replica_perdonar", &r.forgive_replies, 0},    {"te_perdonan", &r.forgiven, 0},
                    {"deuda_10a", &r.debt_open, 0},                 {"deuda_10b", &r.debt_closed, 3},
                    {"deuda_10c", &r.debt_unsettled, 0},            {"deuda_10d", &r.debt_fight, 0},
                    {"replica_cerrado_como_deuda", &r.debt_closed_how, 3}};
        for (const auto& m : more) {
            if (!list(m.key, *m.into)) return fail("ritmo: each list must be an array of non-empty strings");
            if (m.size != 0 && !m.into->empty() && m.into->size() != m.size) {
                return fail("ritmo." + std::string(m.key) + " must have " + std::to_string(m.size) + " phrases");
            }
        }
        if (const json::Value* w = rhythm->find("aviso_dejaras"); w != nullptr) {
            if (!w->as_string()) return fail("ritmo.aviso_dejaras must be a string");
            r.leave_warning = text_of(w);
            h = mix_text(h, r.leave_warning);
        }
    }
    // Topics: the ten codes, once each.
    const json::Value* topics = document.find("temas");
    if (topics == nullptr || !topics->is_array()) return fail("missing \"temas\" array");
    std::array<bool, talk_topic::kTopics> topic_seen{};
    for (std::size_t i = 0; i < topics->size(); ++i) {
        const json::Value& t = topics->items()[i];
        const std::string where = "temas[" + std::to_string(i) + "]";
        const std::optional<std::int64_t> code = t.find("codigo") != nullptr ? t.find("codigo")->as_int() : std::nullopt;
        if (!code || *code < 0 || *code >= talk_topic::kTopics) return fail(where + ": \"codigo\" must be 0-10");
        const auto c = static_cast<std::size_t>(*code);
        if (topic_seen[c]) return fail(where + ": repeated code");
        topic_seen[c] = true;
        TalkTopicData& topic = data.topics[c];
        topic.code = static_cast<std::uint8_t>(c);
        const std::optional<Fixed> w = t.find("peso") != nullptr ? t.find("peso")->as_fixed() : std::nullopt;
        if (!w || *w < Fixed::zero() || *w > Fixed::from_int(10)) return fail(where + ": \"peso\" must be 0-10");
        topic.weight = *w;
        const std::optional<std::int64_t> days =
            t.find("vigencia_dias") != nullptr ? t.find("vigencia_dias")->as_int() : std::nullopt;
        if (!days || *days < 1 || *days > 365) return fail(where + ": \"vigencia_dias\" must be 1-365");
        topic.validity_days = static_cast<std::int32_t>(*days);
        h = hash_mix(hash_mix(hash_mix(h, c), static_cast<std::uint64_t>(w->raw())), static_cast<std::uint64_t>(*days));
        std::string error;
        if (!read_answers(t.find("respuestas"), topic.answers, topic.default_answer, error, h)) {
            return fail(where + ": " + error);
        }
        if (const json::Value* with_you = t.find("contigo"); with_you != nullptr) {
            if (c != talk_topic::kGrievance) return fail(where + ": only topic 7 has \"contigo\"");
            topic.has_with_you = true;
            const std::optional<Fixed> ww =
                with_you->find("peso") != nullptr ? with_you->find("peso")->as_fixed() : std::nullopt;
            const json::Value* wdv = with_you->find("vigencia_dias");
            const std::int64_t wd = wdv != nullptr ? wdv->as_int().value_or(0) : 0;
            const Fixed wwv = ww.value_or(Fixed::from_int(-1));
            if (wwv < Fixed::zero() || wwv > Fixed::from_int(10) || wd < 1 || wd > 365) {
                return fail(where + ": \"contigo\" needs \"peso\" 0-10 and \"vigencia_dias\" 1-365");
            }
            topic.with_you_weight = wwv;
            topic.with_you_validity_days = static_cast<std::int32_t>(wd);
            if (!read_answers(with_you->find("respuestas"), topic.with_you_answers, topic.with_you_default, error, h)) {
                return fail(where + ".contigo: " + error);
            }
        }
        // P1289: the other groups of answers, each with its id (unique in the topic) and its three.
        if (const json::Value* groups = t.find("grupos"); groups != nullptr) {
            if (!groups->is_array() || groups->size() > 16) return fail(where + ": \"grupos\" must be an array of at most 16");
            for (std::size_t g = 0; g < groups->size(); ++g) {
                const json::Value& gv = groups->items()[g];
                TalkAnswerGroup group;
                group.id = text_of(gv.find("id"));
                if (group.id.empty()) return fail(where + ".grupos[" + std::to_string(g) + "]: missing \"id\"");
                for (const TalkAnswerGroup& other : topic.groups) {
                    if (other.id == group.id) return fail(where + ": repeated group \"" + group.id + "\"");
                }
                h = mix_text(h, group.id);
                if (!read_answers(gv.find("respuestas"), group.answers, group.default_answer, error, h)) {
                    return fail(where + ".grupos[" + group.id + "]: " + error);
                }
                topic.groups.push_back(std::move(group));
            }
        }
    }
    for (std::size_t c = 0; c < talk_topic::kTopics; ++c) {
        if (!topic_seen[c]) return fail("missing topic " + std::to_string(c));
    }
    // Templates.
    const json::Value* templates = document.find("plantillas");
    if (templates == nullptr || !templates->is_array()) return fail("missing \"plantillas\" array");
    if (templates->size() > 250) return fail("too many templates (at most 250)");
    for (std::size_t i = 0; i < templates->size(); ++i) {
        const json::Value& t = templates->items()[i];
        TalkTemplate tpl;
        tpl.id = text_of(t.find("id"));
        tpl.key = text_of(t.find("clave"));
        const std::string where = "plantillas[" + std::to_string(i) + "] (" + tpl.id + ")";
        if (tpl.id.empty()) return fail(where + ": missing \"id\"");
        if (data.find(tpl.id) != nullptr) return fail(where + ": repeated id");
        const std::optional<std::int64_t> topic = t.find("tema") != nullptr ? t.find("tema")->as_int() : std::nullopt;
        if (!topic || *topic < 0 || *topic >= talk_topic::kTopics) return fail(where + ": \"tema\" must be 0-10");
        tpl.topic = static_cast<std::uint8_t>(*topic);
        const std::string source = text_of(t.find("fuente"));
        const auto* it = std::find(std::begin(kTalkSourceNames), std::end(kTalkSourceNames), source);
        if (it == std::end(kTalkSourceNames)) return fail(where + ": unknown \"fuente\" \"" + source + "\"");
        tpl.source = static_cast<std::uint8_t>(it - std::begin(kTalkSourceNames));
        const std::string own = text_of(t.find("si"));
        if (!own.empty()) {
            tpl.own_condition = talk_condition_code(own);
            if (tpl.own_condition == kNoCondition) return fail(where + ": unknown condition \"" + own + "\"");
        }
        const json::Value* texts = t.find("textos");
        if (texts == nullptr || !texts->is_array() || texts->size() == 0 || texts->size() > 64) {
            return fail(where + ": \"textos\" must have 1-64 texts");
        }
        for (const json::Value& v : texts->items()) {
            std::string error;
            std::optional<TalkText> text = read_text(v, error);
            if (!text) return fail(where + ": " + error);
            h = mix_text(h, text->text);
            h = hash_mix(h, text->condition);
            if (!text->later.empty()) h = mix_text(h, text->later);
            if (text->today_only) h = hash_mix(h, 0x484F59ULL);  // "HOY"
            if (text->not_to_face) h = hash_mix(h, 0x434152ULL);  // "CAR" (a la cara)
            if (text->no_answer) h = hash_mix(h, 0x534E52ULL);    // "SNR" (sin respuesta)
            if (text->witness) h = hash_mix(h, 0x545354ULL);      // "TST" (testigo)
            if (text->hearsay) h = hash_mix(h, 0x4F4944ULL);      // "OID" (oídas)
            if (text->no_subject) h = hash_mix(h, 0x53534AULL);   // "SSJ" (sin sujeto)
            tpl.texts.push_back(std::move(*text));
        }
        // P1289: the group of answers of the template (one of its topic's «grupos»); none, the topic's own.
        if (const std::string group = text_of(t.find("grupo_respuesta")); !group.empty()) {
            const std::vector<TalkAnswerGroup>& groups = data.topics[tpl.topic].groups;
            const auto g = std::find_if(groups.begin(), groups.end(), [&](const TalkAnswerGroup& x) { return x.id == group; });
            if (g == groups.end()) return fail(where + ": unknown \"grupo_respuesta\" \"" + group + "\"");
            tpl.answer_group = static_cast<std::uint8_t>(g - groups.begin() + 1);
            h = hash_mix(h, 0x475250ULL + tpl.answer_group);  // "GRP"
        }
        if (tpl.topic == talk_topic::kNone && std::any_of(tpl.texts.begin(), tpl.texts.end(), [](const TalkText& x) { return x.no_answer; })) {
            return fail(where + ": \"sin_respuesta\" in a template without topic");
        }
        const json::Value* reviewed = t.find("revisado_iria");
        tpl.reviewed = reviewed != nullptr && reviewed->as_bool().value_or(false);
        h = mix_text(mix_text(h, tpl.id), source);
        h = hash_mix(hash_mix(h, tpl.topic), tpl.own_condition);
        data.by_source[tpl.source].push_back(static_cast<std::uint8_t>(data.templates.size()));
        data.templates.push_back(std::move(tpl));
    }
    data.fingerprint = h;
    TalkLoadResult result;
    result.data = std::move(data);
    return result;
}

TalkLoadResult load_talk(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        TalkLoadResult r;
        r.error = path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                  parsed.error.message;
        return r;
    }
    TalkLoadResult result = talk_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

std::uint64_t talk_stream_key(std::uint64_t purpose, std::uint64_t person, std::int64_t day) noexcept {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kTalkStreamTag | purpose), person), static_cast<std::uint64_t>(day));
}

Fixed talkativeness(const World& world, PersonId person) noexcept {
    Rng rng = world.stream(talk_stream_key(0, person, 0));
    return rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
}

std::int32_t moon_day(std::int64_t days_elapsed) noexcept {
    // 29.53 days a cycle, in hundredths; the phase is anchored at day 0.
    const std::int64_t pos = (((days_elapsed * 100) % 2953) + 2953) % 2953;  // position in the cycle, hundredths of a day
    return static_cast<std::int32_t>(pos / 100);
}

}  // namespace galsim
