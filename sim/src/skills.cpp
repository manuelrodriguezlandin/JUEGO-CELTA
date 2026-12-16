#include "galsim/skills.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <tuple>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"

namespace galsim {

namespace {

using namespace skill_code;

// ------------------------------------------------------------------ loader

SkillsLoadResult fail(std::string message) {
    SkillsLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int32_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> parsed = value->as_int();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = static_cast<std::int32_t>(*parsed);
    return true;
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    if (value == nullptr) return false;
    const std::optional<Fixed> parsed = value->as_fixed();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

const json::Value* object(const json::Value& record, std::string_view key) {
    const json::Value* value = record.find(key);
    return value != nullptr && value->is_object() ? value : nullptr;
}

constexpr std::string_view kSkillIds[kFixedSkills] = {
    "campo", "ganado", "molienda_cocina", "recoleccion", "hilar_tejer", "cesteria_cuerda", "piel", "alfareria",
    "madera", "construccion", "metal", "caza", "pesca", "curar", "palabra"};
constexpr std::string_view kAptitudeIds[kAptitudes] = {"manos", "fuerza_oficio", "monte", "gente"};
constexpr std::string_view kGroupKeys[4] = {"nina", "nino", "mujer", "hombre"};
constexpr std::string_view kSlotIds[agenda_code::kSlots] = {"manana", "tarde", "velada"};
constexpr std::size_t kMaxSkills = 64;
constexpr std::size_t kMaxTasks = 32;
constexpr std::size_t kMaxRules = 256;
// Shares of a mix must add up to 1 within this many raw units (decimal shares
// such as 0.3 are not exact in Q32.32).
constexpr std::int64_t kShareTolerance = 1 << 12;

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

std::string parse_curve(const json::Value& r, const std::string& where, SkillCurve& c) {
    const Fixed zero = Fixed::zero();
    const Fixed one = Fixed::one();
    const Fixed five = Fixed::from_int(5);
    if (!fixed_in(r.find("razon_coste"), Fixed::lit(1.01), Fixed::from_int(3), c.cost_ratio)) {
        return where + ": \"razon_coste\" must be in 1.01..3";
    }
    const json::Value* slots = r.find("horas_franja");
    if (slots == nullptr || !slots->is_array() || slots->size() != agenda_code::kSlots) {
        return where + ": \"horas_franja\" needs 3 numbers";
    }
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        if (!fixed_in(&slots->items()[s], Fixed::from_raw(1), Fixed::from_int(24), c.slot_hours[s])) {
            return where + ": \"horas_franja\" must be in (0, 24]";
        }
    }
    if (!fixed_in(r.find("parte_secundaria"), zero, one, c.secondary_share)) {
        return where + ": \"parte_secundaria\" must be in 0..1";
    }
    const json::Value* age = r.find("edad_aprendizaje");
    if (age == nullptr || !age->is_array() || age->size() == 0 || age->size() > 32) {
        return where + ": \"edad_aprendizaje\" needs bands";
    }
    for (const json::Value& band : age->items()) {
        AgeLearning a;
        if (!int_in(band.find("desde"), 0, 120, a.from_age) ||
            !fixed_in(band.find("factor"), Fixed::lit(0.01), five, a.factor)) {
            return where + ": bad \"edad_aprendizaje\" band";
        }
        if ((c.age.empty() && a.from_age != 0) || (!c.age.empty() && a.from_age <= c.age.back().from_age)) {
            return where + ": \"edad_aprendizaje\" must start at 0 and go up";
        }
        c.age.push_back(a);
    }
    const json::Value* routine = object(r, "rutina");
    if (routine == nullptr || !int_in(routine->find("hasta_dificultad_mas"), 0, 10, c.routine_above) ||
        !fixed_in(routine->find("siguiente"), zero, one, c.routine_next) ||
        !fixed_in(routine->find("resto"), zero, one, c.routine_rest) || c.routine_rest > c.routine_next) {
        return where + ": bad \"rutina\"";
    }
    const json::Value* forget = object(r, "olvido");
    if (forget == nullptr || !int_in(forget->find("gracia_dias"), 0, 36500, c.grace_days) ||
        !int_in(forget->find("dias_por_nivel"), 1, 36500, c.days_per_level) ||
        !int_in(forget->find("max_niveles"), 0, kMaxLevel, c.max_forgotten) ||
        !fixed_in(forget->find("recuperar"), one, five, c.recover)) {
        return where + ": bad \"olvido\"";
    }
    const json::Value* master = object(r, "maestro");
    if (master == nullptr || !fixed_in(master->find("familia"), one, five, c.master_family) ||
        !fixed_in(master->find("comunidad"), one, five, c.master_community) ||
        !int_in(master->find("nivel_min"), 1, kMaxLevel, c.master_min_level) ||
        !int_in(master->find("diferencia_min"), 1, kMaxLevel, c.master_min_gap) ||
        !int_in(master->find("aprendices_max"), 1, 10, c.master_max_apprentices) ||
        !fixed_in(master->find("coste_rendimiento"), zero, one, c.master_cost)) {
        return where + ": bad \"maestro\"";
    }
    const json::Value* talent = object(r, "talento");
    if (talent == nullptr || !fixed_in(talent->find("minimo"), Fixed::lit(0.1), one, c.talent_min) ||
        !fixed_in(talent->find("maximo"), one, Fixed::from_int(3), c.talent_max) ||
        !fixed_in(talent->find("herencia"), zero, one, c.talent_heritage)) {
        return where + ": bad \"talento\"";
    }
    const json::Value* constancy = object(r, "constancia");
    if (constancy == nullptr || !fixed_in(constancy->find("minimo"), Fixed::lit(0.1), one, c.constancy_min) ||
        !fixed_in(constancy->find("maximo"), one, Fixed::from_int(3), c.constancy_max)) {
        return where + ": bad \"constancia\"";
    }
    const json::Value* weights = object(r, "agenda");
    if (weights == nullptr || !fixed_in(weights->find("base"), Fixed::lit(0.01), five, c.agenda_base) ||
        !fixed_in(weights->find("por_nivel"), zero, one, c.agenda_per_level)) {
        return where + ": bad \"agenda\"";
    }
    const json::Value* start = object(r, "inicio");
    if (start == nullptr || !fixed_in(start->find("dedicacion_minima"), zero, five, c.start_dedication_min) ||
        !fixed_in(start->find("dedicacion_maxima"), c.start_dedication_min, five, c.start_dedication_max) ||
        !fixed_in(start->find("maestro"), one, five, c.start_master) ||
        !int_in(start->find("edad_maestro"), 0, 120, c.start_master_age) ||
        !int_in(start->find("curar_minimo"), 0, kMaxLevel, c.start_min_healing)) {
        return where + ": bad \"inicio\"";
    }
    return {};
}

std::string parse_levels(const json::Value& r, std::string_view key, bool down, Fixed hi,
                         std::array<Fixed, kLevels>& out) {
    const json::Value* list = r.find(key);
    if (list == nullptr || !list->is_array() || list->size() != kLevels) {
        return "\"" + std::string(key) + "\" needs 11 values";
    }
    for (std::size_t i = 0; i < kLevels; ++i) {
        if (!fixed_in(&list->items()[i], Fixed::zero(), hi, out[i])) {
            return "\"" + std::string(key) + "\" out of range";
        }
        if (i > 0 && (down ? out[i] > out[i - 1] : out[i] < out[i - 1])) {
            return "\"" + std::string(key) + "\" must be monotonic";
        }
    }
    return {};
}

std::string parse_effects(const json::Value& r, const std::string& where, LevelEffects& e) {
    const Fixed big = Fixed::from_int(100);
    const Fixed one = Fixed::one();
    std::string error = parse_levels(r, "rendimiento", false, big, e.yield);
    if (error.empty()) error = parse_levels(r, "desperdicio", true, one, e.waste);
    if (error.empty()) error = parse_levels(r, "duracion", false, big, e.durability);
    if (error.empty()) error = parse_levels(r, "riesgo", true, big, e.risk);
    if (error.empty()) error = parse_levels(r, "combinar", false, one, e.combine);
    if (error.empty()) error = parse_levels(r, "margen_destreza", false, one, e.dexterity_margin);
    if (!error.empty()) return where + ": " + error;
    if (e.yield[7] != one) return where + ": the yield of level 7 is the reference (1)";
    const json::Value* quality = object(r, "calidad_pesos");
    if (quality == nullptr || !fixed_in(quality->find("nivel"), Fixed::zero(), one, e.quality_level) ||
        !fixed_in(quality->find("materia"), Fixed::zero(), one, e.quality_material) ||
        !fixed_in(quality->find("herramienta"), Fixed::zero(), one, e.quality_tool) ||
        !fixed_in(quality->find("tiempo"), Fixed::zero(), one, e.quality_time)) {
        return where + ": bad \"calidad_pesos\"";
    }
    const Fixed sum = e.quality_level + e.quality_material + e.quality_tool + e.quality_time;
    if (sum.raw() < one.raw() - kShareTolerance || sum.raw() > one.raw() + kShareTolerance) {
        return where + ": \"calidad_pesos\" must add up to 1";
    }
    if (!fixed_in(r.find("tope_ventajas"), Fixed::zero(), one, e.perk_cap)) return where + ": bad \"tope_ventajas\"";
    return {};
}

std::string parse_skill(const json::Value& r, const std::string& where, SkillsData& data) {
    SkillDef s;
    s.id = text_of(r.find("id"));
    s.name = text_of(r.find("nombre"));
    std::int32_t code = -1;
    if (!int_in(r.find("codigo"), 0, kMaxSkills - 1, code) || static_cast<std::size_t>(code) != data.skills.size()) {
        return where + ": \"codigo\" must be " + std::to_string(data.skills.size()) + " (dense, in file order)";
    }
    if (data.skills.size() < kFixedSkills && s.id != kSkillIds[data.skills.size()]) {
        return where + ": code " + std::to_string(code) + " is fixed for " + std::string(kSkillIds[data.skills.size()]);
    }
    if (s.name.empty()) return where + ": missing \"nombre\"";
    const std::string aptitude = text_of(r.find("aptitud"));
    const auto apt = std::find(std::begin(kAptitudeIds), std::end(kAptitudeIds), aptitude);
    if (apt == std::end(kAptitudeIds)) return where + ": unknown \"aptitud\"";
    s.aptitude = static_cast<std::uint8_t>(apt - std::begin(kAptitudeIds));
    if (!int_in(r.find("horas_nivel_1"), 1, 10000, s.h1) || !int_in(r.find("edad_inicio"), 0, 30, s.start_age) ||
        !fixed_in(r.find("peso_maestria"), Fixed::zero(), Fixed::one(), s.weight)) {
        return where + ": bad \"horas_nivel_1\", \"edad_inicio\" or \"peso_maestria\"";
    }
    const json::Value* tasks = r.find("tareas");
    if (tasks == nullptr || !tasks->is_array() || tasks->size() == 0 || tasks->size() > kMaxTasks) {
        return where + ": \"tareas\" needs 1-32 tasks";
    }
    for (const json::Value& t : tasks->items()) {
        SkillTask task;
        task.id = text_of(t.find("id"));
        if (task.id.empty() || !int_in(t.find("dificultad"), 1, kMaxLevel, task.difficulty)) {
            return where + ": a task needs an \"id\" and a \"dificultad\" 1-10";
        }
        for (const SkillTask& other : s.tasks) {
            if (other.id == task.id) return where + ": repeated task " + task.id;
        }
        s.tasks.push_back(std::move(task));
    }
    if (const json::Value* forgets = r.find("olvida"); forgets != nullptr) {
        const std::optional<bool> value = forgets->as_bool();
        if (!value) return where + ": \"olvida\" must be true or false";
        s.forgets = *value;
    }
    const json::Value* start = object(r, "inicio");
    const json::Value* hours = start != nullptr ? object(*start, "horas_anio") : nullptr;
    if (hours == nullptr) return where + ": missing \"inicio\".\"horas_anio\"";
    for (std::size_t g = 0; g < 4; ++g) {
        if (!fixed_in(hours->find(kGroupKeys[g]), Fixed::zero(), Fixed::from_int(5000), s.start_hours[g])) {
            return where + ": bad \"horas_anio\"." + std::string(kGroupKeys[g]);
        }
    }
    if (const json::Value* spec = start->find("especialistas"); spec != nullptr) {
        const json::Value* share = spec->is_object() ? object(*spec, "proporcion") : nullptr;
        if (share == nullptr || !fixed_in(share->find("mujer"), Fixed::zero(), Fixed::one(), s.specialist_share_woman) ||
            !fixed_in(share->find("hombre"), Fixed::zero(), Fixed::one(), s.specialist_share_man) ||
            !fixed_in(spec->find("horas_anio"), Fixed::one(), Fixed::from_int(5000), s.specialist_hours)) {
            return where + ": bad \"especialistas\"";
        }
        s.has_specialists = true;
    }
    data.skills.push_back(std::move(s));
    return {};
}

std::string parse_practice(const json::Value& r, const std::string& where, const AgendaData& agenda,
                           SkillsData& data) {
    PracticeRule rule;
    rule.id = text_of(r.find("id"));
    const Activity* activity = agenda.find_activity(text_of(r.find("actividad")));
    if (activity == nullptr) return where + ": unknown \"actividad\"";
    rule.activity = static_cast<std::uint8_t>(activity - agenda.activities.data());
    if (const json::Value* place = r.find("lugar"); place != nullptr) {
        const AgendaPlace* p = agenda.find_place(text_of(place));
        if (p == nullptr) return where + ": unknown \"lugar\"";
        rule.place = static_cast<std::int32_t>(p - agenda.places.data());
    }
    rule.slot_mask = static_cast<std::uint8_t>((1U << agenda_code::kSlots) - 1U);
    if (const json::Value* slots = r.find("franjas"); slots != nullptr) {
        if (!slots->is_array() || slots->size() == 0) return where + ": bad \"franjas\"";
        rule.slot_mask = 0;
        for (const json::Value& item : slots->items()) {
            const std::string id = text_of(&item);
            const auto it = std::find(std::begin(kSlotIds), std::end(kSlotIds), id);
            if (it == std::end(kSlotIds)) return where + ": unknown slot " + id;
            const auto bit = static_cast<unsigned>(it - std::begin(kSlotIds));
            const unsigned mask = rule.slot_mask;
            if (((mask >> bit) & 1U) != 0) return where + ": repeated slot " + id;
            rule.slot_mask = static_cast<std::uint8_t>(mask | (1U << bit));
        }
    }
    const std::uint8_t skill = data.find(text_of(r.find("habilidad")));
    if (skill == kNone) return where + ": unknown \"habilidad\"";
    rule.skill = skill;
    if (!fixed_in(r.find("parte"), Fixed::lit(0.01), Fixed::one(), rule.share)) return where + ": bad \"parte\"";
    const json::Value* mix = r.find("tareas");
    if (mix == nullptr || !mix->is_object() || mix->size() == 0) return where + ": \"tareas\" needs task: share";
    Fixed total;
    const SkillDef& def = data.skills[skill];
    for (const json::Value::Member& m : mix->members()) {
        const auto task = std::find_if(def.tasks.begin(), def.tasks.end(), [&](const SkillTask& t) { return t.id == m.first; });
        if (task == def.tasks.end()) return where + ": task " + m.first + " is not of " + def.id;
        TaskShare ts;
        ts.difficulty = task->difficulty;
        if (!fixed_in(&m.second, Fixed::from_raw(1), Fixed::one(), ts.share)) return where + ": bad share of " + m.first;
        total += ts.share;
        rule.mix.push_back(ts);
    }
    if (total.raw() < Fixed::one().raw() - kShareTolerance || total.raw() > Fixed::one().raw() + kShareTolerance) {
        return where + ": the shares of \"tareas\" must add up to 1";
    }
    for (const PracticeRule& other : data.practice) {
        if (other.activity == rule.activity && other.place == rule.place && other.slot_mask == rule.slot_mask &&
            other.skill == rule.skill) {
            return where + ": repeated practice";
        }
    }
    data.practice.push_back(std::move(rule));
    return {};
}

}  // namespace

Fixed SkillsData::age_factor(std::int64_t age_years) const noexcept {
    Fixed factor = Fixed::one();
    for (const AgeLearning& band : curve.age) {
        if (age_years >= band.from_age) factor = band.factor;
    }
    return factor;
}

Fixed SkillsData::routine(const std::vector<TaskShare>& mix, std::int32_t level) const noexcept {
    if (level >= kMaxLevel) return Fixed::zero();
    const std::int32_t target = level + 1;
    Fixed f;
    for (const TaskShare& t : mix) {
        const std::int32_t full = t.difficulty + curve.routine_above;
        const Fixed part = target <= full ? Fixed::one() : (target == full + 1 ? curve.routine_next : curve.routine_rest);
        f += t.share * part;
    }
    return f;
}

std::uint8_t SkillsData::main_skill(std::size_t slot, std::uint8_t activity, std::uint8_t place) const noexcept {
    if (slot >= agenda_code::kSlots || activity >= activities || place >= places) return kNone;
    return main_[(slot * activities + activity) * places + place];
}

std::uint8_t SkillsData::find(std::string_view id) const noexcept {
    for (std::size_t i = 0; i < skills.size(); ++i) {
        if (skills[i].id == id) return static_cast<std::uint8_t>(i);
    }
    return kNone;
}

SkillsLoadResult skills_from_json(const json::Value& document, const AgendaData& agenda) {
    if (text_of(document.find("esquema")) != "habilidades") return fail("expected \"esquema\": \"habilidades\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");
    constexpr std::string_view kOrder[] = {"curva", "efectos_nivel", "habilidad", "practica"};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const std::string type = text_of(records->items()[i].find("tipo"));
        if (std::find(std::begin(kOrder), std::end(kOrder), type) == std::end(kOrder)) {
            return fail("registros[" + std::to_string(i) + "]: unknown \"tipo\" " + type);
        }
    }
    SkillsData data;
    std::size_t curves = 0;
    std::size_t effects = 0;
    for (const std::string_view type : kOrder) {
        for (std::size_t i = 0; i < records->size(); ++i) {
            const json::Value& record = records->items()[i];
            if (text_of(record.find("tipo")) != type) continue;
            const std::string where = "registros[" + std::to_string(i) + "] (" + text_of(record.find("id")) + ")";
            std::string error;
            if (type == "curva") {
                error = ++curves > 1 ? where + ": only one \"curva\"" : parse_curve(record, where, data.curve);
            } else if (type == "efectos_nivel") {
                error = ++effects > 1 ? where + ": only one \"efectos_nivel\"" : parse_effects(record, where, data.effects);
            } else if (type == "habilidad") {
                error = data.skills.size() >= kMaxSkills ? where + ": too many skills" : parse_skill(record, where, data);
            } else {
                error = data.practice.size() >= kMaxRules ? where + ": too many rules"
                                                          : parse_practice(record, where, agenda, data);
            }
            if (!error.empty()) return fail(error);
        }
    }
    if (curves != 1 || effects != 1) return fail("needs one \"curva\" and one \"efectos_nivel\"");
    if (data.skills.size() < kFixedSkills) return fail("missing skills of fixed code");
    if (agenda.activities.size() >= agenda_code::kNone || agenda.places.size() >= agenda_code::kNone) {
        return fail("agenda too large");
    }

    // Derived: costs, mixes for the starting life, the main skill of each slot,
    // activity and place, and the fingerprint.
    data.activities = agenda.activities.size();
    data.places = agenda.places.size();
    std::uint64_t h = hash_mix(kHashSeed, data.skills.size());
    for (SkillDef& s : data.skills) {
        s.cost[0] = Fixed::zero();
        s.cost[1] = Fixed::from_int(s.h1);
        for (std::size_t n = 2; n < kLevels; ++n) s.cost[n] = s.cost[n - 1] * data.curve.cost_ratio;
        Fixed total;
        std::vector<Fixed> by_task(s.tasks.size());
        for (const PracticeRule& rule : data.practice) {
            if (&data.skills[rule.skill] != &s) continue;
            s.practised = true;
            for (const TaskShare& t : rule.mix) {
                for (std::size_t k = 0; k < s.tasks.size(); ++k) {
                    if (s.tasks[k].difficulty == t.difficulty) {
                        by_task[k] += rule.share * t.share;
                        total += rule.share * t.share;
                        break;
                    }
                }
            }
        }
        for (std::size_t k = 0; k < s.tasks.size(); ++k) {
            const Fixed share = total > Fixed::zero() ? by_task[k] / total
                                                      : Fixed::ratio(1, static_cast<std::int64_t>(s.tasks.size()));
            if (share > Fixed::zero()) s.start_mix.push_back(TaskShare{s.tasks[k].difficulty, share});
        }
        h = mix_text(h, s.id);
        h = hash_mix(h, static_cast<std::uint64_t>(s.h1));
        h = hash_mix(h, static_cast<std::uint64_t>(s.start_age));
        h = hash_mix(h, s.aptitude);
        for (const SkillTask& t : s.tasks) h = hash_mix(h, static_cast<std::uint64_t>(t.difficulty));
    }
    data.main_.assign(agenda_code::kSlots * data.activities * data.places, kNone);
    for (std::size_t slot = 0; slot < agenda_code::kSlots; ++slot) {
        for (std::size_t a = 0; a < data.activities; ++a) {
            for (std::size_t p = 0; p < data.places; ++p) {
                Fixed best;
                std::uint8_t skill = kNone;
                for (const PracticeRule& rule : data.practice) {
                    if (rule.activity != a || (rule.place >= 0 && static_cast<std::size_t>(rule.place) != p) ||
                        !agenda_code::has_slot(rule.slot_mask, slot)) {
                        continue;
                    }
                    if (rule.share > best) {
                        best = rule.share;
                        skill = rule.skill;
                    }
                }
                if (best * Fixed::from_int(2) >= Fixed::one()) data.main_[(slot * data.activities + a) * data.places + p] = skill;
            }
        }
    }
    h = hash_mix(h, data.practice.size());
    for (const PracticeRule& rule : data.practice) {
        h = hash_mix(h, rule.activity);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(rule.place)));
        h = hash_mix(h, rule.slot_mask);
        h = hash_mix(h, rule.skill);
    }
    data.fingerprint = h;

    SkillsLoadResult result;
    result.data = std::move(data);
    return result;
}

SkillsLoadResult load_skills(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    SkillsLoadResult result = skills_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

namespace {

// Stream ids: a fixed tag and a purpose, then the person. Never renumber.
constexpr std::uint64_t kSkillsStreamTag = 0x534B494CULL << 32;  // "SKIL"
constexpr std::uint64_t kPurposeTraits = 1;                      // talent and constancy
constexpr std::uint64_t kPurposeLife = 2;                        // the life before (P139)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a) {
    return hash_mix(hash_mix(kHashSeed, kSkillsStreamTag | purpose), a);
}

std::uint16_t per_mille(Fixed value) {
    return static_cast<std::uint16_t>(std::clamp<std::int64_t>((value * Fixed::from_int(1000)).floor_int(), 0, 65535));
}

// A per mille value as Fixed (talent and constancy), with an integer division.
Fixed from_per_mille(std::int64_t value) { return Fixed::from_raw(value * Fixed::kOneRaw / 1000); }

std::uint64_t level_value(std::int32_t level, std::uint32_t cause) {
    return (std::uint64_t{cause} << 32) | static_cast<std::uint32_t>(level);
}

}  // namespace

SkillsSystem::SkillsSystem(SkillsData data, const AgendaSystem* agenda)
    : data_(std::move(data)), agenda_(agenda) {}

bool SkillsSystem::enabled_for(SettlementId settlement) const noexcept {
    return std::binary_search(settlements_.begin(), settlements_.end(), settlement);
}

bool SkillsSystem::tracked(PersonId id) const noexcept {
    return id >= 1 && id <= tracked_.size() && tracked_[id - 1] != 0;
}

const SkillsSystem::SkillState* SkillsSystem::state(PersonId id, std::size_t skill) const noexcept {
    if (!tracked(id) || skill >= data_.skills.size()) return nullptr;
    return &skills_[(id - 1) * data_.skills.size() + skill];
}

std::int32_t SkillsSystem::level(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    return s != nullptr ? s->level : 0;
}

std::int32_t SkillsSystem::best_level(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    return s != nullptr ? s->best : 0;
}

Fixed SkillsSystem::hours(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    return s != nullptr ? s->hours : Fixed::zero();
}

Fixed SkillsSystem::hours_to_next(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    if (s == nullptr || s->level >= kMaxLevel) return Fixed::zero();
    return data_.skills[skill].cost[s->level + 1U];
}

std::int64_t SkillsSystem::last_practice(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    return s != nullptr ? s->last : -1;
}

Fixed SkillsSystem::talent(PersonId id, std::size_t aptitude) const noexcept {
    if (!tracked(id) || aptitude >= kAptitudes) return Fixed::one();
    return from_per_mille(traits_[id - 1].talent[aptitude]);
}

Fixed SkillsSystem::constancy(PersonId id) const noexcept {
    if (!tracked(id)) return Fixed::one();
    return from_per_mille(traits_[id - 1].constancy);
}

Fixed SkillsSystem::yield_factor(PersonId id, std::size_t skill) const noexcept {
    const SkillState* s = state(id, skill);
    if (s == nullptr) return Fixed::one();
    return Fixed::one() + data_.skills[skill].weight * (data_.effects.yield[s->level] - Fixed::one());
}

Fixed SkillsSystem::agenda_factor(PersonId id, std::size_t slot, std::uint8_t activity,
                                  std::uint8_t place) const noexcept {
    if (!enabled_ || !tracked(id)) return Fixed::one();
    const std::uint8_t skill = data_.main_skill(slot, activity, place);
    if (skill == kNone) return Fixed::one();
    const SkillState& s = skills_[(id - 1) * data_.skills.size() + skill];
    return data_.curve.agenda_base + data_.curve.agenda_per_level * Fixed::from_int(s.level);
}

bool SkillsSystem::is_family(const People& people, PersonId a, PersonId b) const noexcept {
    if (a == b) return false;
    if (agenda_ != nullptr) {
        const PersonId ha = agenda_->household_of(a);
        if (ha != kNobody && ha == agenda_->household_of(b)) return true;
    }
    const Person* pa = people.find(a);
    const Person* pb = people.find(b);
    if (pa == nullptr || pb == nullptr) return false;
    const auto parent_of = [&](PersonId child, PersonId parent) {
        const Person* c = people.find(child);
        return c != nullptr && parent != kNobody && (c->mother == parent || c->father == parent);
    };
    const auto siblings = [&](const Person& x, const Person& y) {
        return x.id != y.id && ((x.mother != kNobody && x.mother == y.mother) || (x.father != kNobody && x.father == y.father));
    };
    if (parent_of(a, b)) return true;                                                 // parent
    for (const PersonId parent : {pa->mother, pa->father}) {
        if (parent == kNobody) continue;
        if (parent_of(parent, b)) return true;                                        // grandparent
        const Person* pp = people.find(parent);
        if (pp != nullptr && siblings(*pp, *pb)) return true;                         // uncle or aunt
    }
    return siblings(*pa, *pb);                                                        // sibling
}

void SkillsSystem::add_hours(World& world, PersonId id, std::size_t skill, Fixed effective, bool record) {
    SkillState& s = skills_[(id - 1) * data_.skills.size() + skill];
    if (s.level >= kMaxLevel || effective <= Fixed::zero()) return;
    const SkillDef& def = data_.skills[skill];
    s.hours += effective;
    while (s.level < kMaxLevel && s.hours >= def.cost[s.level + 1U]) {
        s.hours -= def.cost[s.level + 1U];
        ++s.level;
        if (record) world.record_event(event_kind::kSkillLevel, id, static_cast<std::uint32_t>(skill),
                                       static_cast<std::int64_t>(level_value(s.level, event_kind::skill_cause::kPractice)));
    }
    if (s.level >= kMaxLevel) s.hours = Fixed::zero();
    s.best = std::max(s.best, s.level);
}

void SkillsSystem::seed_person(World& world, PersonId id) {
    const People& people = world.people();
    const Person& p = people.all()[id - 1];
    const std::int64_t today = world.days_elapsed();
    const std::int64_t age = People::age_years(p, today);
    const SkillCurve& c = data_.curve;
    tracked_[id - 1] = 1;

    // Talent and constancy (P130).
    Traits& t = traits_[id - 1];
    Rng traits = world.stream(stream_key(kPurposeTraits, id));
    const std::int64_t lo = per_mille(c.talent_min);
    const std::int64_t hi = per_mille(c.talent_max);
    const std::int64_t heritage = per_mille(c.talent_heritage);
    for (std::size_t a = 0; a < kAptitudes; ++a) {
        const std::int64_t own = traits.uniform_int(lo, hi);
        std::int64_t sum = 0;
        std::int64_t parents = 0;
        for (const PersonId parent : {p.mother, p.father}) {
            if (!tracked(parent)) continue;
            sum += traits_[parent - 1].talent[a];
            ++parents;
        }
        const std::int64_t value = parents == 0 ? own : (heritage * (sum / parents) + (1000 - heritage) * own) / 1000;
        t.talent[a] = static_cast<std::uint16_t>(std::clamp(value, lo, hi));
    }
    t.constancy = static_cast<std::uint16_t>(traits.uniform_int(per_mille(c.constancy_min), per_mille(c.constancy_max)));

    // The life before (P139, P177).
    Rng life = world.stream(stream_key(kPurposeLife, id));
    const std::int32_t adult_age = agenda_ != nullptr ? agenda_->data().params.adult_age : 16;
    const Fixed constancy_f = from_per_mille(t.constancy);
    for (std::size_t k = 0; k < data_.skills.size(); ++k) {
        const SkillDef& def = data_.skills[k];
        SkillState& s = skills_[(id - 1) * data_.skills.size() + k];
        s = SkillState{};
        const bool specialist =
            def.has_specialists && life.chance(p.sex == Sex::Female ? def.specialist_share_woman : def.specialist_share_man);
        const Fixed dedication =
            c.start_dedication_min + (c.start_dedication_max - c.start_dedication_min) * life.uniform_fixed();
        const Fixed talent_f = from_per_mille(t.talent[def.aptitude]);
        for (std::int64_t y = def.start_age; y < age && s.level < kMaxLevel; ++y) {
            const bool adult = y >= adult_age;
            const std::size_t group = p.sex == Sex::Female ? (adult ? 2U : 0U) : (adult ? 3U : 1U);
            Fixed h = def.start_hours[group];
            if (specialist && h < def.specialist_hours) h = def.specialist_hours;
            if (h <= Fixed::zero()) continue;
            Fixed eff = h * dedication * data_.age_factor(y) * talent_f * constancy_f * data_.routine(def.start_mix, s.level);
            if (y < c.start_master_age) eff = eff * c.start_master;
            add_hours(world, id, k, eff, false);
        }
        s.last = today;
        s.forget_from = today;
    }
}

void SkillsSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement)) return;
    if (!enabled_for(settlement)) {
        settlements_.insert(std::upper_bound(settlements_.begin(), settlements_.end(), settlement), settlement);
    }
    enabled_ = true;
    const People& people = world.people();
    const std::size_t n = people.size();
    tracked_.resize(n, 0);
    traits_.resize(n);
    skills_.resize(n * data_.skills.size());
    std::vector<PersonId> residents;
    for (const PersonId id : people.living()) {
        if (people.all()[id - 1].home != settlement) continue;
        residents.push_back(id);
        if (!tracked(id)) seed_person(world, id);
    }
    // Someone who heals (P139).
    const std::size_t healing = kHealing;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t adult_age = agenda_ != nullptr ? agenda_->data().params.adult_age : 16;
    const auto heals = [&](PersonId id) { return level(id, healing) >= data_.curve.start_min_healing; };
    if (data_.curve.start_min_healing > 0 && !residents.empty() && std::none_of(residents.begin(), residents.end(), heals)) {
        PersonId best = kNobody;
        const auto better = [&](PersonId id) {
            if (best == kNobody) return true;
            const Person& a = people.all()[id - 1];
            const Person& b = people.all()[best - 1];
            if ((a.sex == Sex::Female) != (b.sex == Sex::Female)) return a.sex == Sex::Female;
            if (level(id, healing) != level(best, healing)) return level(id, healing) > level(best, healing);
            return hours(id, healing) > hours(best, healing);
        };
        for (const PersonId id : residents) {
            if (People::age_years(people.all()[id - 1], today) >= adult_age && better(id)) best = id;
        }
        if (best != kNobody) {
            SkillState& s = skills_[(best - 1) * data_.skills.size() + healing];
            s.level = static_cast<std::uint8_t>(data_.curve.start_min_healing);
            s.best = std::max(s.best, s.level);
            s.hours = Fixed::zero();
        }
    }
}

void SkillsSystem::on_day(World& world) {
    if (!enabled_) return;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::size_t n_skills = data_.skills.size();
    const SkillCurve& c = data_.curve;
    tracked_.resize(all.size(), 0);
    traits_.resize(all.size());
    skills_.resize(all.size() * n_skills);
    today_.clear();
    practised_day_ = today;
    const auto at = [&](PersonId id, std::size_t skill) -> SkillState& { return skills_[(id - 1) * n_skills + skill]; };

    // 1. Who lives in a castro with skills (and newcomers get their life).
    active_.clear();
    for (const PersonId id : people.living()) {
        if (!enabled_for(all[id - 1].home)) continue;
        if (!tracked(id)) seed_person(world, id);
        active_.push_back(id);
    }

    // 2. What each one practised in each slot of today's agenda, in order of
    // person, slot, main or secondary activity and rule.
    entries_.clear();
    const bool planned = agenda_ != nullptr && agenda_->enabled() && agenda_->planned_day() == today;
    for (const PersonId id : active_) {
        if (!planned) break;
        const auto age = static_cast<std::int32_t>(People::age_years(all[id - 1], today));
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            const SlotPlan* plan = agenda_->plan(id, s);
            if (plan == nullptr || plan->activity == agenda_code::kNone) continue;
            for (int pass = 0; pass < 2; ++pass) {
                const std::uint8_t act = pass == 0 ? plan->activity : plan->secondary;
                if (pass == 1 && act == agenda_code::kRest) break;
                const Fixed part = pass == 0 ? c.slot_hours[s] : c.slot_hours[s] * c.secondary_share;
                for (std::size_t r = 0; r < data_.practice.size(); ++r) {
                    const PracticeRule& rule = data_.practice[r];
                    if (rule.activity != act || (rule.place >= 0 && rule.place != plan->place) ||
                        !agenda_code::has_slot(rule.slot_mask, s) || age < data_.skills[rule.skill].start_age) {
                        continue;
                    }
                    entries_.push_back(Entry{id, static_cast<std::uint8_t>(s), rule.skill, static_cast<std::uint16_t>(r),
                                             age, part * rule.share});
                }
            }
        }
    }

    // 3. Masters (P129): within each group doing the same activity in the
    // same slot, place and castro, the apprentices from the lowest level take
    // the best master with room, of their family first. Groups are found by
    // sorting a packed key: castro, slot, activity, place, skill, then the
    // level from the highest; ties in entry order.
    order_.clear();
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const Entry& e = entries_[i];
        const SlotPlan& plan = *agenda_->plan(e.id, e.slot);
        const PracticeRule& rule = data_.practice[e.rule];
        const std::uint64_t group = (std::uint64_t{all[e.id - 1].home} << 30) | (std::uint64_t{e.slot} << 28) |
                                    (std::uint64_t{rule.activity} << 20) | (std::uint64_t{plan.place} << 12) |
                                    (std::uint64_t{e.skill} << 4);
        order_.emplace_back(group | static_cast<std::uint64_t>(kMaxLevel - at(e.id, e.skill).level),
                            static_cast<std::uint32_t>(i));
    }
    std::sort(order_.begin(), order_.end());
    taking_.assign(entries_.size(), 0);
    constexpr std::uint64_t kGroupMask = ~std::uint64_t{0xF};
    // Who counts as family (is_family) is the household and a short list of
    // kin: parents, grandparents, uncles and aunts, brothers and sisters.
    // Looking them up in the group (the household by its own list of
    // positions, with a cursor past the masters already full), instead of
    // asking is_family of every master, gives the same choice without the
    // cost growing with the square of the group (ADR 0041). The children of
    // today's active people are indexed once.
    std::vector<std::uint32_t> kids_begin;  // by parent id
    std::vector<PersonId> kids_list;
    const auto build_indexes = [&] {
        const auto csr = [&](std::vector<std::uint32_t>& begin, std::vector<PersonId>& list, auto&& keys) {
            begin.assign(all.size() + 2, 0);
            for (const PersonId id : active_) keys(id, [&](PersonId k) { ++begin[k + 1]; });
            for (std::size_t i = 1; i < begin.size(); ++i) begin[i] += begin[i - 1];
            list.resize(begin.back());
            std::vector<std::uint32_t> fill(begin.begin(), begin.end() - 1);
            for (const PersonId id : active_) keys(id, [&](PersonId k) { list[fill[k]++] = id; });
        };
        csr(kids_begin, kids_list, [&](PersonId id, auto&& add) {
            const Person& p = all[id - 1];
            if (p.mother != kNobody) add(p.mother);
            if (p.father != kNobody) add(p.father);
        });
    };
    std::vector<PersonId> family_of;
    const auto gather_family = [&](PersonId a) {
        family_of.clear();
        const auto add_range = [&](const std::vector<std::uint32_t>& begin, const std::vector<PersonId>& list,
                                   PersonId key) {
            if (key == kNobody || key + 1 >= begin.size()) return;
            family_of.insert(family_of.end(), list.begin() + begin[key], list.begin() + begin[key + 1]);
        };
        const Person& pa = all[a - 1];
        for (const PersonId parent : {pa.mother, pa.father}) {
            if (parent == kNobody) continue;
            family_of.push_back(parent);                       // parent
            add_range(kids_begin, kids_list, parent);          // brothers and sisters
            const Person* pp = people.find(parent);
            if (pp == nullptr) continue;
            for (const PersonId grand : {pp->mother, pp->father}) {
                if (grand == kNobody) continue;
                family_of.push_back(grand);                    // grandparent
                add_range(kids_begin, kids_list, grand);       // uncles and aunts (and the parent)
            }
        }
    };
    std::vector<std::pair<PersonId, std::uint32_t>> in_group;  // (person, position j), sorted
    std::vector<std::pair<PersonId, std::uint32_t>> by_house;  // (household, position j), sorted
    std::vector<std::uint32_t> house_cursor;  // at the first entry of a household: masters skipped as full
    for (std::size_t begin = 0; begin < order_.size();) {
        std::size_t end = begin + 1;
        while (end < order_.size() && (order_[end].first & kGroupMask) == (order_[begin].first & kGroupMask)) ++end;
        const auto lvl = [&](std::size_t k) {
            return kMaxLevel - static_cast<std::int32_t>(order_[k].first & 0xF);
        };
        if (end - begin > 1 && lvl(begin) >= c.master_min_level) {
            if (kids_begin.empty()) build_indexes();
            in_group.clear();
            for (std::size_t j = begin; j < end; ++j) {
                in_group.emplace_back(entries_[order_[j].second].id, static_cast<std::uint32_t>(j));
            }
            std::sort(in_group.begin(), in_group.end());
            by_house.clear();
            for (std::size_t j = begin; j < end; ++j) {
                const PersonId h = agenda_->household_of(entries_[order_[j].second].id);
                if (h != kNobody) by_house.emplace_back(h, static_cast<std::uint32_t>(j));
            }
            std::sort(by_house.begin(), by_house.end());
            house_cursor.assign(by_house.size(), 0);
            std::size_t free_from = begin;  // masters before it have no room (taking_ only grows)
            // Apprentices from the lowest level (the end of the group).
            for (std::size_t i = end; i-- > begin;) {
                Entry& app = entries_[order_[i].second];
                const std::int32_t need = std::max(lvl(i) + c.master_min_gap, c.master_min_level);
                // Masters are in [begin, stop): levels do not go up along the group.
                std::size_t stop = begin;
                {
                    std::size_t lo = begin;
                    std::size_t hi = end;
                    while (lo < hi) {
                        const std::size_t mid = lo + (hi - lo) / 2;
                        if (lvl(mid) >= need) lo = mid + 1;
                        else hi = mid;
                    }
                    stop = lo;
                }
                const auto room = [&](std::size_t j) {
                    const std::uint32_t m = order_[j].second;
                    return entries_[m].id != app.id && taking_[m] < c.master_max_apprentices;
                };
                while (free_from < end && taking_[order_[free_from].second] >= c.master_max_apprentices) ++free_from;
                std::size_t first = free_from;
                while (first < stop && !room(first)) ++first;
                std::size_t kin = SIZE_MAX;
                const PersonId home_of_app = agenda_->household_of(app.id);
                if (home_of_app != kNobody) {
                    const auto first_of_house =
                        std::lower_bound(by_house.begin(), by_house.end(), std::make_pair(home_of_app, std::uint32_t{0}));
                    const auto at0 = static_cast<std::size_t>(first_of_house - by_house.begin());
                    std::uint32_t& cursor = house_cursor[at0];
                    for (std::size_t k = at0 + cursor; k < by_house.size() && by_house[k].first == home_of_app; ++k) {
                        const std::size_t j = by_house[k].second;
                        if (j >= stop) break;
                        if (taking_[order_[j].second] >= c.master_max_apprentices) {
                            if (k == at0 + cursor) ++cursor;  // full for good
                            continue;
                        }
                        if (room(j)) {
                            kin = j;
                            break;
                        }
                    }
                }
                gather_family(app.id);
                for (const PersonId f : family_of) {
                    if (f == app.id) continue;
                    auto it = std::lower_bound(in_group.begin(), in_group.end(), std::make_pair(f, std::uint32_t{0}));
                    for (; it != in_group.end() && it->first == f; ++it) {
                        if (it->second < stop && it->second < kin && room(it->second)) kin = it->second;
                    }
                }
                const bool family = kin != SIZE_MAX;
                const std::size_t pick = family ? kin : first;
#ifndef NDEBUG
                {
                    // Debug builds check the shortcut against asking is_family of every master.
                    std::size_t chosen = SIZE_MAX;
                    bool fam_seen = false;
                    for (std::size_t j = begin; j < end; ++j) {
                        if (lvl(j) < c.master_min_level || lvl(j) < lvl(i) + c.master_min_gap) break;
                        const std::uint32_t m = order_[j].second;
                        if (entries_[m].id == app.id || taking_[m] >= c.master_max_apprentices) continue;
                        const bool fam = is_family(people, app.id, entries_[m].id);
                        if (chosen == SIZE_MAX || (fam && !fam_seen)) {
                            chosen = j;
                            fam_seen = fam;
                        }
                        if (fam_seen) break;
                    }
                    assert(chosen == (pick < stop ? pick : SIZE_MAX) && (chosen == SIZE_MAX || fam_seen == family));
                }
#endif
                if (pick >= stop) continue;
                const std::uint32_t chosen = order_[pick].second;
                ++taking_[chosen];
                app.teacher = entries_[chosen].id;
                app.family = family;
            }
        }
        begin = end;
    }

    // 4. The hours, in entry order.
    today_.reserve(entries_.size());
    for (const Entry& e : entries_) {
        SkillState& s = at(e.id, e.skill);
        const SkillDef& def = data_.skills[e.skill];
        const Traits& t = traits_[e.id - 1];
        Fixed eff = e.hours * data_.age_factor(e.age) * from_per_mille(t.talent[def.aptitude]) *
                    from_per_mille(t.constancy) * data_.routine(data_.practice[e.rule].mix, s.level);
        if (e.teacher != kNobody) eff = eff * (e.family ? c.master_family : c.master_community);
        if (s.level < s.best) eff = eff * c.recover;
        s.last = today;
        s.forget_from = today;
        add_hours(world, e.id, e.skill, eff, true);
        today_.push_back(Practice{e.id, e.slot, e.skill, e.teacher, e.family, e.hours, eff});
    }

    // 5. Forgetting (P131), only for skills some activity teaches (P176) and
    // that are forgotten (P179).
    const std::int64_t first_loss = std::int64_t{c.grace_days} + c.days_per_level;
    for (const PersonId id : active_) {
        for (std::size_t k = 0; k < n_skills; ++k) {
            if (!data_.skills[k].practised || !data_.skills[k].forgets) continue;
            SkillState& s = at(id, k);
            if (s.level == 0 || s.level + c.max_forgotten <= s.best || today - s.forget_from < first_loss) continue;
            --s.level;
            s.hours = Fixed::zero();
            s.forget_from = today - c.grace_days;
            world.record_event(event_kind::kSkillLevel, id, static_cast<std::uint32_t>(k),
                               static_cast<std::int64_t>(level_value(s.level, event_kind::skill_cause::kForgotten)));
        }
    }
}

std::uint64_t SkillsSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, enabled_ ? 1U : 0U);
    h = hash_mix(h, settlements_.size());
    for (const SettlementId s : settlements_) h = hash_mix(h, s);
    h = hash_mix(h, tracked_.size());
    const std::size_t n = data_.skills.size();
    for (std::size_t i = 0; i < tracked_.size(); ++i) {
        h = hash_mix(h, tracked_[i]);
        if (tracked_[i] == 0) continue;
        for (const std::uint16_t v : traits_[i].talent) h = hash_mix(h, v);
        h = hash_mix(h, traits_[i].constancy);
        for (std::size_t k = 0; k < n; ++k) {
            const SkillState& s = skills_[i * n + k];
            h = hash_mix(h, s.level);
            h = hash_mix(h, s.best);
            h = hash_mix(h, static_cast<std::uint64_t>(s.hours.raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(s.last));
            h = hash_mix(h, static_cast<std::uint64_t>(s.forget_from));
        }
    }
    return h;
}

void SkillsSystem::save(Writer& out) const {
    out.boolean(enabled_);
    if (!enabled_) return;
    out.u64(data_.fingerprint);
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    for (const SettlementId s : settlements_) out.u32(s);
    out.u32(static_cast<std::uint32_t>(tracked_.size()));
    const std::size_t n = data_.skills.size();
    for (std::size_t i = 0; i < tracked_.size(); ++i) {
        out.u8(tracked_[i]);
        if (tracked_[i] == 0) continue;
        for (const std::uint16_t v : traits_[i].talent) out.u16(v);
        out.u16(traits_[i].constancy);
        for (std::size_t k = 0; k < n; ++k) {
            const SkillState& s = skills_[i * n + k];
            out.u8(s.level);
            out.u8(s.best);
            out.i64(s.hours.raw());
            out.i64(s.last);
            out.i64(s.forget_from);
        }
    }
}

bool SkillsSystem::load(Reader& in) {
    const std::uint8_t enabled = in.u8();
    if (!in.ok() || enabled > 1) return false;
    std::vector<SettlementId> settlements;
    std::vector<std::uint8_t> tracked;
    std::vector<Traits> traits;
    std::vector<SkillState> skills;
    if (enabled == 1) {
        if (in.u64() != data_.fingerprint) return false;
        const std::uint32_t count = in.u32();
        if (!in.ok() || count > in.remaining() / 4) return false;
        for (std::uint32_t i = 0; i < count; ++i) {
            const SettlementId s = in.u32();
            if (s == kNoSettlement || (!settlements.empty() && s <= settlements.back())) return false;
            settlements.push_back(s);
        }
        const std::uint32_t people = in.u32();
        if (!in.ok() || people > in.remaining()) return false;
        const std::size_t n = data_.skills.size();
        const std::int64_t talent_lo = per_mille(data_.curve.talent_min);
        const std::int64_t talent_hi = per_mille(data_.curve.talent_max);
        const std::int64_t const_lo = per_mille(data_.curve.constancy_min);
        const std::int64_t const_hi = per_mille(data_.curve.constancy_max);
        tracked.resize(people, 0);
        traits.resize(people);
        skills.resize(std::size_t{people} * n);
        for (std::size_t i = 0; i < people; ++i) {
            tracked[i] = in.u8();
            if (!in.ok() || tracked[i] > 1) return false;
            if (tracked[i] == 0) continue;
            for (std::uint16_t& v : traits[i].talent) {
                v = in.u16();
                if (v < talent_lo || v > talent_hi) return false;
            }
            traits[i].constancy = in.u16();
            if (traits[i].constancy < const_lo || traits[i].constancy > const_hi) return false;
            for (std::size_t k = 0; k < n; ++k) {
                SkillState& s = skills[i * n + k];
                s.level = in.u8();
                s.best = in.u8();
                s.hours = Fixed::from_raw(in.i64());
                s.last = in.i64();
                s.forget_from = in.i64();
                if (!in.ok() || s.level > kMaxLevel || s.best > kMaxLevel || s.best < s.level || s.last < -1 ||
                    s.forget_from < -1 || s.hours < Fixed::zero()) {
                    return false;
                }
                if (s.level == kMaxLevel ? s.hours != Fixed::zero() : s.hours >= data_.skills[k].cost[s.level + 1U]) {
                    return false;
                }
            }
        }
        if (!in.ok()) return false;
    }
    enabled_ = enabled == 1;
    settlements_ = std::move(settlements);
    tracked_ = std::move(tracked);
    traits_ = std::move(traits);
    skills_ = std::move(skills);
    today_.clear();
    practised_day_ = -1;
    return true;
}

}  // namespace galsim
