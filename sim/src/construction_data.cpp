// Loader of data/construccion.json (ADR 0043). The system is in construction.cpp.

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

#include "galsim/construction.hpp"

namespace galsim {

namespace {

using namespace build_code;

ConstructionLoadResult fail(std::string message) {
    ConstructionLoadResult result;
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

// "meses": a non-empty list of months 1-12 without repeats -> mask (bit 0 = January).
bool month_mask(const json::Value* value, std::uint16_t& out) {
    if (value == nullptr || !value->is_array() || value->size() == 0) return false;
    std::uint16_t mask = 0;
    for (const json::Value& m : value->items()) {
        std::int32_t month = 0;
        if (!int_in(&m, 1, 12, month)) return false;
        const auto bit = static_cast<std::uint16_t>(1U << static_cast<unsigned>(month - 1));
        if ((mask & bit) != 0) return false;
        mask = static_cast<std::uint16_t>(mask | bit);
    }
    out = mask;
    return true;
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

// Metres with one decimal at most -> decimetres.
bool metres_to_dm(const json::Value* value, std::int32_t& out) {
    Fixed m;
    if (!fixed_in(value, Fixed::lit(0.1), Fixed::from_int(50), m)) return false;
    const Fixed dm = m * Fixed::from_int(10);
    out = static_cast<std::int32_t>(dm.round_int());
    return true;
}

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t BuildParams::*integer;
    Fixed BuildParams::*fixed;
    std::int32_t lo;
    std::int32_t hi;
};

constexpr ParamSlot ip(std::string_view id, std::string_view unit, std::int32_t BuildParams::*f, std::int32_t lo,
                       std::int32_t hi) {
    return {id, unit, f, nullptr, lo, hi};
}
constexpr ParamSlot fp(std::string_view id, std::string_view unit, Fixed BuildParams::*f, std::int32_t lo,
                       std::int32_t hi) {
    return {id, unit, nullptr, f, lo, hi};
}

using BP = BuildParams;
// Twin of CONSTRUCTION_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kBuildParameters[] = {
    ip("horas_jornada", "horas", &BP::hours_per_day, 1, 16),
    ip("nivel_referencia", "nivel", &BP::reference_level, 0, 10),
    fp("cubierta_gotea", "proporcion", &BP::roof_leaking, 0, 1),
    fp("cubierta_sin_techo", "proporcion", &BP::roof_gone, 0, 1),
    fp("cubierta_reparar", "proporcion", &BP::roof_repair, 0, 1),
    fp("cubierta_reparar_urgente", "proporcion", &BP::roof_repair_urgent, 0, 1),
    fp("cubierta_aceptar_reparacion", "proporcion", &BP::roof_accept_repair, 0, 1),
    fp("postes_torcidos", "proporcion", &BP::posts_twisted, 0, 1),
    fp("temporal_dano_minimo", "proporcion", &BP::storm_min, 0, 1),
    fp("temporal_dano_maximo", "proporcion", &BP::storm_max, 0, 1),
    fp("temporal_dano_buena", "factor", &BP::storm_good, 0, 1),
    ip("castro_viejo_semanas", "semanas", &BP::old_castro_weeks, 0, 52),
    fp("apretura_tolerada", "factor", &BP::crowding, 1, 4),
    ip("prisa_baja_calidad", "grados", &BP::haste_grades, 0, 4),
    ip("ayuda_parentesco_max", "generaciones", &BP::max_kinship, 1, 8),
    fp("siembra_coste_norma", "factor", &BP::sowing_cost, 0, 1),
    ip("ventana_siembra_dias", "dias", &BP::sowing_window_days, 1, 120),
    fp("inicial_minimo", "proporcion", &BP::initial_min, 0, 1),
    fp("inicial_maximo", "proporcion", &BP::initial_max, 0, 1),
    ip("calidad_corriente", "nivel", &BP::quality_ordinary, 0, 10),
    ip("calidad_grado", "niveles", &BP::quality_grade, 1, 5),
    ip("calidad_corriente_desde", "nivel", &BP::grade_from_ordinary, 0, 10),
    ip("calidad_buena_desde", "nivel", &BP::grade_from_good, 0, 10),
    ip("calidad_fina_desde", "nivel", &BP::grade_from_fine, 0, 10),
    ip("calidad_recordada_desde", "nivel", &BP::grade_from_memorable, 0, 10),
    ip("separacion_obras_dm", "dm", &BP::gap_dm, 0, 1000),
    ip("croa_semieje_x_dm", "dm", &BP::croa_x_dm, 10, 100000),
    ip("croa_semieje_y_dm", "dm", &BP::croa_y_dm, 10, 100000),
    ip("obra_parada_dias", "dias", &BP::stall_days, 1, 120),
    fp("sitio_llano_pct", "porcentaje", &BP::site_flat_pct, 0, 100),
    fp("sitio_cuesta_pct", "porcentaje", &BP::site_steep_pct, 0, 100),
    fp("sitio_agua_cerca_min", "minutos", &BP::site_water_near_min, 0, 60),
    fp("sitio_agua_lejos_min", "minutos", &BP::site_water_far_min, 0, 60),
    fp("sitio_piedra_cerca_min", "minutos", &BP::site_stone_near_min, 0, 60),
    fp("sitio_piedra_lejos_min", "minutos", &BP::site_stone_far_min, 0, 60),
    ip("sitio_muchas_bocas", "personas", &BP::site_many_mouths, 1, 100),
    ip("sitio_pocas_bocas", "personas", &BP::site_few_mouths, 0, 100),
    ip("sitio_bueno_nota", "nota", &BP::site_good_value, -10, 10),
    ip("sitio_malo_nota", "nota", &BP::site_bad_value, -10, 10),
    fp("sitio_allanar_jornadas", "jornadas", &BP::site_level_days, 0, 20),
    fp("sitio_acarreo_jornadas", "jornadas", &BP::site_haul_days, 0, 100),
    ip("sitio_lena_abrigo_pct", "porcentaje", &BP::site_wood_pct, 0, 40),
    fp("sitio_agua_turno_pct", "porcentaje", &BP::site_water_turn_pct, 0, 20),
    ip("sitio_elegir_dias", "dias", &BP::site_choose_days, 1, 30),
    ip("sitio_mover_vuelve_pct", "porcentaje", &BP::site_move_keep_pct, 0, 100),
};

struct Rec {
    const json::Value* value = nullptr;
    std::string where;
    std::string id;
};

template <typename T>
std::size_t index_of(const std::vector<T>& items, std::string_view id) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].id == id) return i;
    }
    return SIZE_MAX;
}

constexpr std::size_t kMaxItems = 200;
constexpr std::size_t kMaxWorkTasks = 16;
constexpr std::string_view kCover = "@cubierta";

std::string parse_component(const json::Value* comp, std::string_view key, const std::string& where,
                            const BuildWorkDef& work, const ConstructionData& data, Component& out) {
    const json::Value* c = comp != nullptr ? comp->find(key) : nullptr;
    const std::string w = where + ": component \"" + std::string(key) + "\"";
    if (c == nullptr || !c->is_object()) return w + " is missing";
    const Fixed lo = Fixed::one();
    const Fixed hi = Fixed::from_int(200);
    if (!fixed_in(c->find("anios"), lo, hi, out.years) || !fixed_in(c->find("minimo"), lo, hi, out.min_years) ||
        !fixed_in(c->find("maximo"), lo, hi, out.max_years) || out.min_years > out.years || out.years > out.max_years) {
        return w + " needs minimo <= anios <= maximo in 1..200";
    }
    const json::Value* tasks = c->find("tareas");
    if (tasks == nullptr || !tasks->is_array() || tasks->size() == 0) return w + " needs \"tareas\"";
    for (const json::Value& t : tasks->items()) {
        const std::size_t task = index_of(data.tasks, text_of(&t));
        const auto pos = std::find(work.tasks.begin(), work.tasks.end(), task);
        if (task == SIZE_MAX || pos == work.tasks.end()) return w + ": its tasks must be tasks of the work";
        out.task_mask |= 1U << static_cast<unsigned>(pos - work.tasks.begin());
    }
    return {};
}

std::string parse(const json::Value& document, const AgendaData& agenda, const SkillsData& skills,
                  const FarmingData& farming, const EpochTable& epochs, ConstructionData& data) {
    if (text_of(document.find("esquema")) != "construccion") return "construccion: expected \"esquema\": \"construccion\"";
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return "construccion: missing \"registros\" array";
    std::vector<Rec> works, tasks, materials, sources, tools, sites, months, norms, params;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        Rec r{&record, "", text_of(record.find("id"))};
        r.where = "construccion: registros[" + std::to_string(i) + "] (" + r.id + ")";
        const std::string type = text_of(record.find("tipo"));
        std::vector<Rec>* list = type == "obra"          ? &works
                                 : type == "tarea"       ? &tasks
                                 : type == "material"    ? &materials
                                 : type == "fuente"      ? &sources
                                 : type == "herramienta" ? &tools
                                 : type == "solar"       ? &sites
                                 : type == "meses"       ? &months
                                 : type == "norma"       ? &norms
                                 : type == "parametro"   ? &params
                                                         : nullptr;
        if (list == nullptr) return r.where + ": unknown \"tipo\"";
        if (r.id.empty()) return r.where + ": missing \"id\"";
        list->push_back(std::move(r));
    }
    for (const std::vector<Rec>* list : {&works, &tasks, &materials, &sources, &tools}) {
        if (list->empty() || list->size() > kMaxItems) return "construccion: needs works, tasks, materials, sources and tools";
        for (std::size_t i = 0; i < list->size(); ++i) {
            const Rec& r = (*list)[i];
            std::int32_t code = 0;
            if (!int_in(r.value->find("codigo"), 1, 1000, code) || static_cast<std::size_t>(code) != i + 1) {
                return r.where + ": codes go from 1 in file order";
            }
            if (text_of(r.value->find("nombre")).empty()) return r.where + ": missing \"nombre\"";
        }
    }
    // Sources.
    for (const Rec& r : sources) {
        BuildSource s;
        s.id = r.id;
        s.name = text_of(r.value->find("nombre"));
        const AgendaPlace* place = agenda.find_place(text_of(r.value->find("lugar")));
        if (place == nullptr) return r.where + ": unknown \"lugar\"";
        s.place = static_cast<std::uint8_t>(place - agenda.places.data());
        const json::Value* dist = r.value->find("distancia_m");
        if (dist == nullptr || !dist->is_object() || dist->members().empty()) return r.where + ": bad \"distancia_m\"";
        for (const json::Value::Member& m : dist->members()) {
            std::int32_t metres = 0;
            if (!int_in(&m.second, 0, 100000, metres)) return r.where + ": \"distancia_m\" must be metres 0-100000";
            s.distance_m.emplace_back(m.first, metres);
        }
        data.sources.push_back(std::move(s));
    }
    // Materials.
    for (const Rec& r : materials) {
        BuildMaterial m;
        m.id = r.id;
        m.name = text_of(r.value->find("nombre"));
        const std::size_t source = index_of(data.sources, text_of(r.value->find("fuente")));
        if (source == SIZE_MAX) return r.where + ": unknown \"fuente\"";
        m.source = static_cast<std::uint8_t>(source);
        m.unit = text_of(r.value->find("unidad"));
        if (m.unit.empty()) return r.where + ": missing \"unidad\"";
        if (!fixed_in(r.value->find("carga_kg"), Fixed::one(), Fixed::from_int(200), m.carry_kg)) {
            return r.where + ": \"carga_kg\" must be in 1..200";
        }
        if (!month_mask(r.value->find("meses"), m.month_mask)) return r.where + ": \"meses\" must be months 1-12";
        if (const json::Value* pile = r.value->find("del_monton")) {
            if (!pile->is_bool()) return r.where + ": \"del_monton\" must be true or false";
            m.from_pile = *pile->as_bool();
        }
        if (!fixed_in(r.value->find("duracion"), Fixed::lit(0.1), Fixed::from_int(2), m.durability)) {
            return r.where + ": \"duracion\" must be in 0.1..2";
        }
        data.materials.push_back(std::move(m));
    }
    // Tools.
    for (const Rec& r : tools) {
        BuildTool t;
        t.id = r.id;
        t.name = text_of(r.value->find("nombre"));
        const std::uint8_t skill = skills.find(text_of(r.value->find("habilidad")));
        if (skill == skill_code::kNone) return r.where + ": unknown \"habilidad\"";
        t.skill = skill;
        data.tools.push_back(std::move(t));
    }
    // Tasks (requirements resolved once all are known).
    for (const Rec& r : tasks) {
        BuildTaskDef t;
        t.id = r.id;
        t.name = text_of(r.value->find("nombre"));
        data.tasks.push_back(std::move(t));
    }
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        const Rec& r = tasks[i];
        const json::Value& v = *r.value;
        BuildTaskDef& t = data.tasks[i];
        if (!fixed_in(v.find("jornadas"), Fixed::lit(0.01), Fixed::from_int(500), t.days)) {
            return r.where + ": \"jornadas\" must be in 0.01..500";
        }
        const std::string scale = text_of(v.find("escala"));
        if (scale == "fija") {
            t.scale = kFixed;
        } else if (scale == "perimetro") {
            t.scale = kPerimeter;
        } else if (scale == "superficie") {
            t.scale = kSurface;
        } else {
            return r.where + ": \"escala\" must be fija, perimetro or superficie";
        }
        const json::Value* req = v.find("requiere");
        if (req == nullptr || !req->is_array()) return r.where + ": \"requiere\" must be a list";
        for (const json::Value& q : req->items()) {
            const std::size_t k = index_of(data.tasks, text_of(&q));
            if (k == SIZE_MAX || k == i) return r.where + ": \"requiere\" must list other tasks";
            t.needs.push_back(static_cast<std::uint8_t>(k));
        }
        const std::uint8_t skill = skills.find(text_of(v.find("habilidad")));
        if (skill == skill_code::kNone) return r.where + ": unknown \"habilidad\"";
        t.skill = skill;
        const std::string task = text_of(v.find("tarea_habilidad"));
        bool found = false;
        for (const SkillTask& st : skills.skills[skill].tasks) {
            if (st.id == task) {
                t.difficulty = st.difficulty;
                found = true;
            }
        }
        if (!found) return r.where + ": \"tarea_habilidad\" is not a task of its skill";
        const std::string effort = text_of(v.find("esfuerzo"));
        if (effort == "ninguno") {
            t.effort = Effort::None;
        } else if (effort == "fuerza") {
            t.effort = Effort::Strength;
        } else if (effort == "destreza") {
            t.effort = Effort::Dexterity;
        } else {
            return r.where + ": \"esfuerzo\" must be ninguno, fuerza or destreza";
        }
        if (!int_in(v.find("edad_min"), 0, 120, t.min_age)) return r.where + ": \"edad_min\" must be an age";
        if (!int_in(v.find("max_personas"), 1, 50, t.max_people)) return r.where + ": \"max_personas\" must be 1-50";
        const std::string place = text_of(v.find("lugar"));
        if (place == kCover) {
            t.place = kCoverPlace;
        } else {
            const AgendaPlace* p = agenda.find_place(place);
            if (p == nullptr) return r.where + ": unknown \"lugar\"";
            t.place = static_cast<std::int32_t>(p - agenda.places.data());
        }
        const json::Value* tl = v.find("herramientas");
        if (tl == nullptr || !tl->is_array()) return r.where + ": \"herramientas\" must be a list";
        for (const json::Value& q : tl->items()) {
            const std::size_t k = index_of(data.tools, text_of(&q));
            if (k == SIZE_MAX) return r.where + ": unknown tool";
            t.tools.push_back(static_cast<std::uint8_t>(k));
        }
        const json::Value* ml = v.find("materiales");
        if (ml == nullptr || !ml->is_array()) return r.where + ": \"materiales\" must be a list";
        for (const json::Value& q : ml->items()) {
            const std::string id = text_of(q.find("material"));
            std::uint8_t m = kChosenCover;
            if (id != kCover) {
                const std::size_t k = index_of(data.materials, id);
                if (k == SIZE_MAX) return r.where + ": unknown material";
                m = static_cast<std::uint8_t>(k);
            }
            Fixed amount;
            if (!fixed_in(q.find("cantidad"), Fixed::lit(0.01), Fixed::from_int(100000), amount)) {
                return r.where + ": bad material \"cantidad\"";
            }
            t.materials.emplace_back(m, amount);
        }
        if (!fixed_in(v.find("parte_acarreo"), Fixed::zero(), Fixed::one(), t.haul_share)) {
            return r.where + ": \"parte_acarreo\" must be in 0..1";
        }
    }
    // Works.
    for (const Rec& r : works) {
        const json::Value& v = *r.value;
        BuildWorkDef w;
        w.id = r.id;
        w.name = text_of(v.find("nombre"));
        const std::string cls = text_of(v.find("clase"));
        if (cls == "casa") {
            w.cls = kHouse;
        } else if (cls == "abrigo") {
            w.cls = kShelter;
        } else if (cls == "reparacion") {
            w.cls = kRepair;
        } else if (cls == "comun") {
            w.cls = kCommon;
        } else {
            return r.where + ": \"clase\" must be casa, abrigo, reparacion or comun";
        }
        const json::Value* ep = v.find("epocas");
        if (ep == nullptr || !ep->is_array() || ep->size() == 0) return r.where + ": \"epocas\" must be a non-empty list";
        for (const json::Value& e : ep->items()) {
            const Epoch* epoch = epochs.find(text_of(&e));
            if (epoch == nullptr) return r.where + ": unknown epoch";
            w.epochs.push_back(text_of(&e));
            w.epoch_years.emplace_back(epoch->first_year, epoch->last_year);
        }
        const json::Value* tl = v.find("tareas");
        if (tl == nullptr || !tl->is_array() || tl->size() == 0 || tl->size() > kMaxWorkTasks) {
            return r.where + ": \"tareas\" must list 1 to 16 tasks";
        }
        for (const json::Value& q : tl->items()) {
            const std::size_t k = index_of(data.tasks, text_of(&q));
            if (k == SIZE_MAX) return r.where + ": unknown task";
            if (std::find(w.tasks.begin(), w.tasks.end(), k) != w.tasks.end()) return r.where + ": repeated task";
            w.tasks.push_back(static_cast<std::uint8_t>(k));
        }
        for (std::size_t p = 0; p < w.tasks.size(); ++p) {
            std::uint32_t mask = 0;
            for (const std::uint8_t q : data.tasks[w.tasks[p]].needs) {
                const auto pos = std::find(w.tasks.begin(), w.tasks.end(), q);
                if (pos == w.tasks.end()) continue;  // outside this work: taken as done
                const auto at = static_cast<std::size_t>(pos - w.tasks.begin());
                if (at > p) return r.where + ": a task goes before its requirement";
                mask |= 1U << at;
            }
            w.requires_mask.push_back(mask);
            const BuildTaskDef& t = data.tasks[w.tasks[p]];
            if (t.place == kCoverPlace) w.uses_cover = true;
            for (const auto& m : t.materials) w.uses_cover = w.uses_cover || m.first == kChosenCover;
        }
        const json::Value* covers = v.find("cubiertas");
        if (covers == nullptr || !covers->is_array()) return r.where + ": \"cubiertas\" must be a list";
        for (const json::Value& q : covers->items()) {
            const std::size_t k = index_of(data.materials, text_of(&q));
            if (k == SIZE_MAX) return r.where + ": unknown material in \"cubiertas\"";
            w.covers.push_back(static_cast<std::uint8_t>(k));
        }
        if (!w.covers.empty()) {
            const std::size_t k = index_of(data.materials, text_of(v.find("cubierta_defecto")));
            if (k == SIZE_MAX || std::find(w.covers.begin(), w.covers.end(), k) == w.covers.end()) {
                return r.where + ": \"cubierta_defecto\" must be one of \"cubiertas\"";
            }
            w.default_cover = static_cast<std::uint8_t>(k);
        } else if (w.uses_cover && w.cls != kRepair) {
            return r.where + ": a task uses \"@cubierta\" and the work has no \"cubiertas\"";
        }
        for (const auto& [key, mask] : {std::pair<std::string_view, std::uint32_t*>{"techo_tras", &w.roof_mask},
                                        std::pair<std::string_view, std::uint32_t*>{"habitable_tras", &w.habitable_mask}}) {
            const json::Value* list = v.find(key);
            if (list == nullptr || !list->is_array()) return r.where + ": \"" + std::string(key) + "\" must be a list";
            for (const json::Value& q : list->items()) {
                const std::size_t k = index_of(data.tasks, text_of(&q));
                const auto pos = std::find(w.tasks.begin(), w.tasks.end(), k);
                if (k == SIZE_MAX || pos == w.tasks.end()) return r.where + ": \"" + std::string(key) + "\" must list tasks of the work";
                *mask |= 1U << static_cast<unsigned>(pos - w.tasks.begin());
            }
        }
        w.habitable_closure = w.habitable_mask;
        for (bool grew = true; grew;) {
            grew = false;
            for (std::size_t p = 0; p < w.tasks.size(); ++p) {
                if (((w.habitable_closure >> p) & 1U) == 0) continue;
                const std::uint32_t more = w.habitable_closure | w.requires_mask[p];
                grew = grew || more != w.habitable_closure;
                w.habitable_closure = more;
            }
        }
        if (w.cls == kHouse || w.cls == kShelter) {
            if (w.habitable_mask == 0) return r.where + ": a house or shelter needs \"habitable_tras\"";
            const json::Value* medidas = v.find("medidas");
            const json::Value* d = medidas != nullptr ? medidas->find("diametro_interior_m") : nullptr;
            if (d == nullptr || !metres_to_dm(d->find("minimo"), w.diameter_min_dm) ||
                !metres_to_dm(d->find("maximo"), w.diameter_max_dm) ||
                !metres_to_dm(d->find("defecto"), w.diameter_default_dm) || w.diameter_min_dm > w.diameter_default_dm ||
                w.diameter_default_dm > w.diameter_max_dm) {
                return r.where + ": \"medidas\" needs minimo <= defecto <= maximo in metres";
            }
            if (!fixed_in(v.find("capacidad_m2_persona"), Fixed::lit(0.5), Fixed::from_int(20), w.m2_per_person)) {
                return r.where + ": \"capacidad_m2_persona\" must be in 0.5..20";
            }
        }
        // P1484 (§5.8): the tasks that take a solar's extra workdays (a house only).
        for (const auto& [key, slot] : {std::pair<std::string_view, std::uint8_t*>{"sitio_allanar", &w.level_task},
                                        std::pair<std::string_view, std::uint8_t*>{"sitio_acarreo", &w.haul_task}}) {
            const json::Value* named = v.find(key);
            if (named == nullptr) continue;
            const std::size_t k = index_of(data.tasks, text_of(named));
            const auto pos = std::find(w.tasks.begin(), w.tasks.end(), k);
            if (w.cls != kHouse || k == SIZE_MAX || pos == w.tasks.end()) {
                return r.where + ": \"" + std::string(key) + "\" must be a task of a house";
            }
            *slot = static_cast<std::uint8_t>(pos - w.tasks.begin());
        }
        // P1604: the tasks whose gathered material a moved hut keeps in part (a house only).
        if (const json::Value* keep = v.find("sitio_mover_guarda")) {
            if (w.cls != kHouse || !keep->is_array()) return r.where + ": \"sitio_mover_guarda\" must be a list of tasks of a house";
            for (const json::Value& named : keep->items()) {
                const std::size_t k = index_of(data.tasks, text_of(&named));
                const auto pos = std::find(w.tasks.begin(), w.tasks.end(), k);
                if (k == SIZE_MAX || pos == w.tasks.end()) {
                    return r.where + ": \"sitio_mover_guarda\" must be a list of tasks of a house";
                }
                w.move_keep_mask |= 1U << static_cast<unsigned>(pos - w.tasks.begin());
            }
        }
        if (w.cls == kHouse) {
            const json::Value* comp = v.find("componentes");
            std::string error = parse_component(comp, "cubierta", r.where, w, data, w.roof);
            if (error.empty()) error = parse_component(comp, "postes", r.where, w, data, w.posts);
            if (!error.empty()) return error;
        }
        if (w.cls == kShelter) {
            const json::Value* life = v.find("vida_dias");
            if (life == nullptr || !int_in(life->find("minimo"), 1, 3650, w.life_min_days) ||
                !int_in(life->find("maximo"), 1, 3650, w.life_max_days) || w.life_min_days > w.life_max_days) {
                return r.where + ": \"vida_dias\" needs minimo <= maximo in 1..3650";
            }
        }
        data.works.push_back(std::move(w));
    }
    for (const std::uint8_t cls : {kHouse, kShelter, kRepair}) {
        if (data.first_of_class(cls) == nullptr) return "construccion: needs a work of class casa, abrigo and reparacion";
    }
    // Sites.
    for (const Rec& r : sites) {
        BuildSite s;
        s.castro = text_of(r.value->find("castro"));
        if (s.castro.empty() || !int_in(r.value->find("x_dm"), -100000, 100000, s.x_dm) ||
            !int_in(r.value->find("y_dm"), -100000, 100000, s.y_dm) ||
            !int_in(r.value->find("diametro_max_dm"), 1, 1000, s.max_diameter_dm)) {
            return r.where + ": a site needs \"castro\", \"x_dm\", \"y_dm\" and \"diametro_max_dm\"";
        }
        s.id = r.id;
        // "desde_anio" (P1603): optional, 1 by default.
        if (const json::Value* from = r.value->find("desde_anio"); from != nullptr && !int_in(from, 1, 100, s.from_year)) {
            return r.where + ": \"desde_anio\" must be a year of the castro, 1-100";
        }
        // "sitio" (P1488): the four data baked from the relief.
        const json::Value* site = r.value->find("sitio");
        if (site == nullptr || !site->is_object() ||
            !fixed_in(site->find("pendiente_pct"), Fixed::zero(), Fixed::from_int(100), s.slope_pct) ||
            !int_in(site->find("abrigo"), -2, 2, s.shelter) ||
            !fixed_in(site->find("agua_min"), Fixed::zero(), Fixed::from_int(600), s.water_min) ||
            !fixed_in(site->find("piedra_min"), Fixed::zero(), Fixed::from_int(600), s.stone_min)) {
            return r.where + ": \"sitio\" needs pendiente_pct 0-100, abrigo -2..2, agua_min and piedra_min 0-600";
        }
        if (const json::Value* by = site->find("abrigo_por")) {
            const std::string why = text_of(by);
            s.shelter_by = why == "sol"       ? solar_code::kBySun
                           : why == "muralla" ? solar_code::kByWall
                           : why == "lluvia"  ? solar_code::kByRain
                           : why == "borde"   ? solar_code::kByEdge
                           : why == "sombra"  ? solar_code::kByShade
                                              : solar_code::kByNone;
            const bool favour = s.shelter_by == solar_code::kBySun || s.shelter_by == solar_code::kByWall || s.shelter_by == solar_code::kByRain;
            if (s.shelter_by == solar_code::kByNone || s.shelter == 0 || favour != (s.shelter > 0)) {
                return r.where + ": \"abrigo_por\" must be sol, muralla or lluvia (abrigo > 0) or borde or sombra (< 0)";
            }
        }
        data.sites.push_back(std::move(s));
    }
    // Months.
    bool season = false;
    bool winter = false;
    for (const Rec& r : months) {
        std::uint16_t mask = 0;
        if (!month_mask(r.value->find("meses"), mask)) return r.where + ": \"meses\" must be months 1-12";
        if (r.id == "temporada_obra" && !season) {
            data.season_mask = mask;
            season = true;
        } else if (r.id == "invierno" && !winter) {
            data.winter_mask = mask;
            winter = true;
        } else {
            return r.where + ": the months are temporada_obra and invierno, once each";
        }
    }
    if (!season || !winter) return "construccion: needs the months temporada_obra and invierno";
    // The norm 100.
    if (norms.size() != 1 || norms.front().id != "norma_techo") return "construccion: needs one \"norma\" norma_techo";
    for (const auto& [key, mask] : {std::pair<std::string_view, std::uint32_t*>{"reasignables", &data.reassignable},
                                    std::pair<std::string_view, std::uint32_t*>{"campo", &data.field}}) {
        const json::Value* list = norms.front().value->find(key);
        if (list == nullptr || !list->is_array() || list->size() == 0) return norms.front().where + ": bad \"" + std::string(key) + "\"";
        for (const json::Value& q : list->items()) {
            const Activity* a = agenda.find_activity(text_of(&q));
            const auto index = a != nullptr ? static_cast<std::size_t>(a - agenda.activities.data()) : SIZE_MAX;
            if (index >= 32) return norms.front().where + ": unknown activity";
            *mask |= 1U << index;
        }
    }
    if ((data.field & ~data.reassignable) != 0) return norms.front().where + ": \"campo\" must be reassignable";
    // Parameters.
    bool seen[std::size(kBuildParameters)] = {};
    for (const Rec& r : params) {
        std::size_t slot = std::size(kBuildParameters);
        for (std::size_t p = 0; p < std::size(kBuildParameters); ++p) {
            if (kBuildParameters[p].id == r.id) slot = p;
        }
        if (slot == std::size(kBuildParameters)) return r.where + ": unknown parameter";
        if (seen[slot]) return r.where + ": repeated parameter";
        seen[slot] = true;
        const ParamSlot& s = kBuildParameters[slot];
        if (text_of(r.value->find("unidad")) != s.unit) return r.where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"";
        if (s.integer != nullptr) {
            if (!int_in(r.value->find("valor"), s.lo, s.hi, data.params.*(s.integer))) {
                return r.where + ": \"valor\" must be an integer in its range";
            }
        } else if (!fixed_in(r.value->find("valor"), Fixed::from_int(s.lo), Fixed::from_int(s.hi), data.params.*(s.fixed))) {
            return r.where + ": \"valor\" must be a number in its range";
        }
    }
    for (std::size_t p = 0; p < std::size(kBuildParameters); ++p) {
        if (!seen[p]) return "construccion: missing parameter " + std::string(kBuildParameters[p].id);
    }
    const BuildParams& bp = data.params;
    if (bp.initial_min > bp.initial_max || bp.storm_min > bp.storm_max) return "construccion: minimums must not pass maximums";
    if (bp.site_flat_pct > bp.site_steep_pct || bp.site_water_near_min > bp.site_water_far_min ||
        bp.site_stone_near_min > bp.site_stone_far_min || bp.site_bad_value >= bp.site_good_value) {
        return "construccion: sitio_llano_pct <= sitio_cuesta_pct, cerca <= lejos and sitio_malo_nota < sitio_bueno_nota";
    }
    if (!(bp.roof_gone <= bp.roof_repair_urgent && bp.roof_repair_urgent <= bp.roof_repair)) {
        return "construccion: cubierta_sin_techo <= cubierta_reparar_urgente <= cubierta_reparar";
    }
    if (!(bp.grade_from_ordinary < bp.grade_from_good && bp.grade_from_good < bp.grade_from_fine &&
          bp.grade_from_fine < bp.grade_from_memorable)) {
        return "construccion: the quality thresholds must go up";
    }
    // From the agenda, the calendar and the skills.
    const Activity* build = agenda.find_activity("construir");
    if (build == nullptr) return "construccion: the agenda has no activity \"construir\"";
    data.build_activity = static_cast<std::uint8_t>(build - agenda.activities.data());
    data.agenda_places = agenda.places.size();
    const SeasonalTask* repair = farming.find_task("reparacion_casas");
    if (repair == nullptr) return "construccion: the calendar has no task \"reparacion_casas\"";
    data.repair_mask = repair->month_mask;
    data.yield = skills.effects.yield;
    data.durability = skills.effects.durability;
    data.quality_level = skills.effects.quality_level;
    data.quality_material = skills.effects.quality_material;
    data.quality_tool = skills.effects.quality_tool;
    data.quality_time = skills.effects.quality_time;
    for (const SkillDef& s : skills.skills) data.skill_weight.push_back(s.weight);
    data.building_skill = skills.find("construccion");
    if (data.building_skill == skill_code::kNone) return "construccion: the skills have no \"construccion\"";

    std::uint64_t h = hash_mix(kHashSeed, data.works.size());
    for (const BuildWorkDef& w : data.works) {
        h = mix_text(h, w.id);
        h = hash_mix(h, w.cls);
        h = hash_mix(h, w.tasks.size());
        for (const std::uint8_t t : w.tasks) h = hash_mix(h, t);
    }
    h = hash_mix(h, data.tasks.size());
    for (const BuildTaskDef& t : data.tasks) h = mix_text(h, t.id);
    h = hash_mix(h, data.materials.size());
    for (const BuildMaterial& m : data.materials) h = mix_text(h, m.id);
    data.fingerprint = h;
    return {};
}

}  // namespace

const BuildWorkDef* ConstructionData::first_of_class(std::uint8_t cls) const noexcept {
    for (const BuildWorkDef& w : works) {
        if (w.cls == cls) return &w;
    }
    return nullptr;
}

std::uint8_t ConstructionData::work_index(const BuildWorkDef* def) const noexcept {
    return def == nullptr ? 0xFF : static_cast<std::uint8_t>(def - works.data());
}

std::size_t ConstructionData::grade_of(Fixed quality) const noexcept {
    std::size_t grade = 0;
    for (const std::int32_t from : {params.grade_from_ordinary, params.grade_from_good, params.grade_from_fine,
                                    params.grade_from_memorable}) {
        if (quality >= Fixed::from_int(from)) ++grade;
    }
    return grade;
}

ConstructionLoadResult construction_from_json(const json::Value& document, const AgendaData& agenda,
                                              const SkillsData& skills, const FarmingData& farming,
                                              const EpochTable& epochs) {
    ConstructionData data;
    std::string error = parse(document, agenda, skills, farming, epochs, data);
    if (!error.empty()) return fail(std::move(error));
    ConstructionLoadResult result;
    result.data = std::move(data);
    return result;
}

ConstructionLoadResult load_construction(const std::string& path, const AgendaData& agenda, const SkillsData& skills,
                                         const FarmingData& farming, const EpochTable& epochs) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    ConstructionLoadResult result = construction_from_json(*parsed.value, agenda, skills, farming, epochs);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
