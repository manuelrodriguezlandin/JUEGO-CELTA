// The chats with a topic of "Una vida" in words (M2, conversacion.md §2, §12.4):
// the phrase of the bank with its gaps filled from the simulation, the three
// answers, the replies, and what the led person knows and has promised.

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/skills.hpp"
#include "galsim/talk.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {
namespace {

void replace_all(std::string& text, std::string_view from, std::string_view to) {
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
}

// {parte} and {falta} are nouns («el armazón»), not the task's verb (conversacion-frases.md §0).
std::string task_noun(std::string_view id, const std::string& name) {
    struct Noun {
        std::string_view id;
        std::string_view noun;
    };
    static constexpr Noun kNouns[] = {
        {"replanteo", "el replanteo"}, {"desbroce", "el desbroce"}, {"agujeros_zanja", "los agujeros de los postes"},
        {"cortar_postes", "los postes"}, {"levantar_armazon", "el armazón"}, {"recoger_cubierta", "el brezo de la cubierta"},
        {"atar_cubierta", "la cubierta"}, {"cortar_varas", "las varas"}, {"tejer_paredes", "las paredes"},
        {"sacar_barro", "el barro"}, {"mantear", "el barro de las paredes"}, {"suelo_hogar", "el suelo y el hogar"},
        {"puerta", "la puerta"}, {"abrigo_ramas", "las ramas"}, {"abrigo_armar", "el armazón del abrigo"},
        {"abrigo_cubrir", "la cubierta del abrigo"},
    };
    for (const Noun& n : kNouns)
        if (n.id == id) return std::string(n.noun);
    return name.empty() ? std::string("una parte") : name;
}

std::string lower1(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}

std::string upper_first(std::string text) {
    if (text.empty()) return text;
    // The phrases are UTF-8: the accented capitals the bank can start with.
    static const std::pair<std::string_view, std::string_view> kAccents[] = {
        {"á", "Á"}, {"é", "É"}, {"í", "Í"}, {"ó", "Ó"}, {"ú", "Ú"}, {"¿", "¿"}};
    for (const auto& [lo, up] : kAccents) {
        if (text.rfind(lo, 0) == 0) return std::string(up) + text.substr(lo.size());
    }
    if (text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    if (text.rfind("¿", 0) == 0 && text.size() > 2 && text[2] >= 'a' && text[2] <= 'z') {
        text[2] = static_cast<char>(text[2] - 'a' + 'A');
    }
    return text;
}

// Capital after a full stop inside a phrase («hace unos días. un niño», «dilo. ayer»,
// QA 1 of M2 Q11): the bank's gaps can start a sentence in lower case.
std::string sentence_case(std::string text) {
    for (std::size_t at = text.find(". "); at != std::string::npos; at = text.find(". ", at + 2)) {
        const std::size_t c = at + 2;
        if (c < text.size() && text[c] >= 'a' && text[c] <= 'z') text[c] = static_cast<char>(text[c] - 'a' + 'A');
    }
    return text;
}

// A promise in words (QA 1 of M2, Q6: the M2 kinds fell into «leña»). `theirs`:
// as the house that waited says it («Quedamos en que ibas a …»); else as she has it.
std::string promise_words(std::int64_t kind, bool theirs) {
    switch (kind) {
        case promise_kind::kVisit: return theirs ? "venir a vernos" : "ir a verlos";
        case promise_kind::kWork: return theirs ? "echarnos una mano en la obra" : "echar una mano en la obra";
        case promise_kind::kReap: return theirs ? "ayudarnos a segar" : "ayudar a segar";
        case promise_kind::kWood: return theirs ? "traernos leña" : "llevar leña";
        case promise_kind::kLoad: return theirs ? "traernos una carga para la obra" : "llevar una carga del montón para su obra";
        case promise_kind::kMind: return theirs ? "quedarte con el niño" : "quedarte con su niño";
        default: return theirs ? "lo que dijiste" : "lo que dijiste";
    }
}

// A promise as she has it (`sabes`). Q2-11: a visit as her answer said it: «ir a verla» with the
// gender of whom she visits, «pasar por su casa», «ir a verlos».
std::string promise_words(const LifeSystem::Promise& p, std::span<const Person> all) {
    if (p.kind != promise_kind::kVisit) return promise_words(p.kind, false);
    if (p.visit_words == visit_words::kByHouse) return "pasar por su casa";
    if (p.visit_words == visit_words::kOne && p.visit != kNobody && p.visit <= all.size()) {
        return all[p.visit - 1].sex == Sex::Female ? "ir a verla" : "ir a verlo";
    }
    return "ir a verlos";
}


// What someone does better, as a verb (Q12: «sabe de curar» → «cura»).
std::string_view skill_words(std::string_view id) {
    static constexpr std::pair<std::string_view, std::string_view> kVerbs[] = {
        {"campo", "trabaja el campo"},
        {"ganado", "lleva el ganado"},
        {"molienda_cocina", "muele y cocina"},
        {"recoleccion", "recoge en el monte"},
        {"hilar_tejer", "hila y teje"},
        {"cesteria_cuerda", "hace cestos y cuerda"},
        {"piel", "trabaja la piel y el hueso"},
        {"alfareria", "hace cacharros"},
        {"madera", "trabaja la madera"},
        {"construccion", "construye"},
        {"metal", "trabaja el metal"},
        {"caza", "caza"},
        {"pesca", "pesca"},
        {"curar", "cura"},
        {"palabra", "habla delante de todos"},
    };
    for (const auto& [key, verb] : kVerbs)
        if (key == id) return verb;
    return {};
}

// The words of a task (agenda code) on a day, for P950: the table of Q12, or «lo tuyo».
// «Mañana iré a verla» + « (dejarás la guardia)»: the stop goes.
std::string join_warning(std::string words, const std::string& warning) {
    if (warning.empty()) return words;
    if (!words.empty() && words.back() == '.') words.pop_back();
    return words + warning;
}


constexpr std::string_view kCrops[] = {"la escanda", "la cebada", "el mijo", "el panizo", "las habas"};
constexpr std::string_view kChores[] = {"", "la siembra", "la siembra del mijo", "la siega", "la cosecha del mijo",
                                        "la bellota", "la matanza"};

}  // namespace

// A task as the house names it in a reproach («faltabas con la siega»): the table of
// conversacion.md §12.9 (Iria, Q12 of QA 1 of M2), by activity id and the month of
// the fact (0 = January). Empty: not in the table (the caller says «la faena").
std::string chore_words(std::string_view id, std::int32_t month) {
    if (id == "sembrar_escardar") return (month >= 2 && month <= 5) || month == 9 || month == 10 ? "la siembra" : "la escarda";
    if (id == "segar_trillar") return month == 8 ? "la trilla" : "la siega";
    static constexpr std::pair<std::string_view, std::string_view> kNouns[] = {
        {"labrar", "la labranza"},       {"pastorear", "el ganado"},
        {"turno_de_pastoreo", "el ganado"}, {"hilar_pastoreando", "el ganado"},
        {"moler", "la molienda"},        {"molienda_diaria", "la molienda"},
        {"hilar_tejer", "el hilado"},    {"hilar_en_la_velada", "el hilado"},
        {"hilar_cuidando", "el hilado"}, {"acarrear", "el acarreo"},
        {"agua_y_lena", "el agua y la leña"}, {"recolectar", "la recogida"},
        {"cazar_pescar", "la caza"},     {"construir", "la obra"},
        {"cocina", "la comida"},         {"vigilar_noche", "la guardia"},
    };
    for (const auto& [key, noun] : kNouns)
        if (key == id) return std::string(noun);
    return {};
}

// A task of her house as it is named (Q12), or empty if not in the table. Iria (banco §18.1-3):
// «cuidar» is the care of whoever needs it in her house: someone in bed first («el cuidado de la
// enferma»), else the small children, else the house; all masculine and singular («lo»).
std::string TextGame::task_words(std::size_t act, std::int32_t month) const {
    const AgendaData& ad = agenda_->data();
    if (act >= ad.activities.size()) return {};
    const std::string& id = ad.activities[act].id;
    if (id != "cuidar" && id != "cuidado_de_los_ninos") return chore_words(id, month);
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const AgendaSystem* agenda = copy_systems_.agenda != nullptr ? copy_systems_.agenda : agenda_;
    const PersonId house = led_ != kNobody ? agenda->household_of(led_) : kNobody;
    bool small = false;
    for (const PersonId id2 : w.people().living()) {
        if (id2 == led_ || house == kNobody || agenda->household_of(id2) != house) continue;
        if (id != "cuidado_de_los_ninos" && copy_systems_.needs != nullptr && copy_systems_.needs->bedridden(id2)) {
            return w.people().all()[id2 - 1].sex == Sex::Female ? "el cuidado de la enferma" : "el cuidado del enfermo";
        }
        small = small || People::age_years(w.people().all()[id2 - 1], w.days_elapsed()) < ad.params.work_age;
    }
    // A small child she minds today (P505), of her house or another.
    for (const PersonId c : w.people().living()) {
        for (std::size_t sl = 0; sl < agenda_code::kSlots && !small; ++sl) small = agenda->minder_of(c, sl) == led_ && led_ != kNobody;
    }
    return small || id == "cuidado_de_los_ninos" ? "el cuidado de los pequeños" : "el cuidado de la casa";
}

std::string TextGame::task_or_yours(std::size_t act, std::int32_t month) const {
    const std::string words = task_words(act, month);
    return words.empty() ? std::string("lo tuyo") : words;
}

namespace {
// TP1 (QA 4): while the words of a chat are made, the names are said from who speaks (said_name).
struct SpeakerScope {
    PersonId& at;
    PersonId before;
    SpeakerScope(PersonId& slot, PersonId who) : at(slot), before(slot) { at = who; }
    SpeakerScope(const SpeakerScope&) = delete;
    SpeakerScope& operator=(const SpeakerScope&) = delete;
    ~SpeakerScope() { at = before; }
};
}  // namespace

std::string TextGame::talk_fill(const LifeSystem::TalkLine& line, std::string text) const {
    // TP1 (QA 4): the names said in a chat are said from who speaks (said_name: «mi hija Corollea»,
    // never «Corollea, la hija de Adronus» in Adronus's mouth).
    // (unless the caller set who speaks: the answers are hers, talk_answer_words).
    const SpeakerScope speaking(speaker_, speaker_ != kNobody ? speaker_ : line.who);
    text = m2b_fill(line, std::move(text));  // M2b first: its {los_de} and {casa} are not the fact's house
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::span<const Person> all = w.people().all();
    const LifeSystem::TalkFact& f = line.fact;
    const auto person = [&](PersonId id) -> const Person* { return id != kNobody && id <= all.size() ? &all[id - 1] : nullptr; };
    const Person* about = person(f.about);
    const bool female = about != nullptr && about->sex == Sex::Female;
    const auto house_words = [&](PersonId member) {
        const PersonId head = member != kNobody ? house_head(member) : kNobody;
        return head != kNobody ? plain_name(head) : std::string("otra casa");
    };
    const PersonId house = f.house != kNobody ? f.house : f.about;
    // QA 1 of M2 (Q4): her own house is not «los de <her head>» to her.
    const PersonId her_head = led_ != kNobody ? house_head(led_) : kNobody;
    const bool her_house = house != kNobody && her_head != kNobody && house_head(house) == her_head;
    const bool speaker_hers = her_head != kNobody && line.who != kNobody && house_head(line.who) == her_head;
    if (her_house) {
        replace_all(text, "{los_de}", speaker_hers ? "los de casa" : "los de tu casa");
        replace_all(text, "{casa}", speaker_hers ? "nuestra casa" : "tu casa");
    }
    replace_all(text, "{los_de}", "los de " + house_words(house));
    replace_all(text, "{casa}", "la casa de " + house_words(house));
    // P978: a name said with whose it is when two living people share it (said_name).
    if (f.source == talk_source::kNeglected && f.other != kNobody) replace_all(text, "{persona}", said_name(f.other));
    replace_all(text, "{persona}", about != nullptr ? said_name(f.about) : std::string("alguien"));
    replace_all(text, "{otra_persona}", f.other != kNobody ? said_name(f.other) : std::string("otra persona"));
    replace_all(text, "{madre}", f.other != kNobody ? said_name(f.other) : std::string("la madre"));
    replace_all(text, "{pareja}", f.other != kNobody ? said_name(f.other) : std::string("su pareja"));
    replace_all(text, "{o|a}", female ? "a" : "o");
    replace_all(text, "{el|ella}", female ? "ella" : "él");
    replace_all(text, "{lo|la}", female ? "la" : "lo");
    replace_all(text, "{el|la}", female ? "la" : "el");
    replace_all(text, "{criatura}", female ? "una niña" : "un niño");
    replace_all(text, "{fuera}", "los de otro castro");
    if (text.find("{pariente_suyo}") != std::string::npos && about != nullptr) {
        const Person* mother = person(about->mother);
        const bool m = mother != nullptr && !mother->is_dead();
        replace_all(text, "{pariente_suyo}", m ? "madre" : "padre");
    }
    replace_all(text, "{pariente}", "tu pariente");
    if (f.source == talk_source::kHarvest && f.value >= 0 && (f.value & 0xFF) < static_cast<std::int64_t>(std::size(kCrops))) {
        replace_all(text, "{cultivo}", std::string(kCrops[static_cast<std::size_t>(f.value & 0xFF)]));
        // {como}: r in permille (P923), with the thresholds of cosecha_buena / cosecha_mala.
        if (copy_systems_.life != nullptr && copy_systems_.life->data().talk) {
            const TalkParams& tp = copy_systems_.life->data().talk->params;
            const std::int64_t permille = f.value >> 8;
            replace_all(text, "{como}", permille >= (tp.harvest_good * Fixed::from_int(1000)).floor_int() ? "bien" : permille <= (tp.harvest_bad * Fixed::from_int(1000)).floor_int() ? "poco" : "justo");
        }
    }
    replace_all(text, "{como}", "lo suyo");
    if (f.source == talk_source::kChore && f.value > 0 && f.value < static_cast<std::int64_t>(std::size(kChores))) {
        replace_all(text, "{faena}", std::string(kChores[static_cast<std::size_t>(f.value)]));
    }
    const std::int64_t days = w.days_elapsed() - f.day;
    // P957: who lent a hand says «hoy» (Iria); told a day or more later, «ayer» or «el otro día».
    if (line.helped && days >= 1) {
        replace_all(text, "Hoy he estado", days == 1 ? "Ayer estuve" : "El otro día estuve");
        replace_all(text, "Hoy ", days == 1 ? "Ayer " : "El otro día ");
    }
    replace_all(text, "{cuando_dia}", days <= 0 ? "hoy" : days == 1 ? "ayer" : "hace unos días");
    replace_all(text, "{cuando}", "mañana");
    replace_all(text, "{dias}", days <= 2 ? "dos días" : days == 3 ? "tres días" : days <= 7 ? "unos días" : "muchos días");
    // Zones: the place and the seen line.
    const ZonesSystem* zones = copy_systems_.zones;
    if (zones != nullptr) {
        const ZonesData& zd = zones->data();
        if (f.source == talk_source::kErrandSeen) {
            const auto line_code = static_cast<std::size_t>((static_cast<std::uint64_t>(f.value) >> 16) & 0xFFFFU);
            if (line_code < zd.seen.size()) replace_all(text, "{visto}", zd.seen[line_code].text);
            const auto place = static_cast<std::size_t>((static_cast<std::uint64_t>(f.value) >> 8) & 0xFFU);
            if (place < agenda_->data().places.size()) replace_all(text, "{lugar}", lower1(agenda_->data().places[place].name));
        }
        if (f.source == talk_source::kZoneChanged) {
            const Zone* z = zones->zone(static_cast<ZoneId>(f.value & 0xFFFFFFFF));
            if (z != nullptr && z->site < zd.sites.size()) replace_all(text, "{lugar}", lower1(zd.sites[z->site].name));
        }
        if (f.source == talk_source::kErrandNo) {
            const auto errand = static_cast<std::size_t>(f.value & 0xFF);
            replace_all(text, "{a_encargo}", errand < zd.errands.size() ? "a " + lower1(zd.errands[errand].name) : std::string("al encargo"));
        }
    }
    replace_all(text, "{lugar}", "el monte");
    replace_all(text, "{visto}", "algo en el monte.");
    replace_all(text, "{a_encargo}", "al encargo");
    // The work: what was done and what is missing; the roof lost.
    if (copy_systems_.construction != nullptr) {
        const ConstructionData& cd = copy_systems_.construction->data();
        // Event 18 and 9b carry the task index + 1.
        if (f.source == talk_source::kAskWork && f.value >= 1 && static_cast<std::size_t>(f.value) <= cd.tasks.size()) {
            const auto open = static_cast<std::size_t>(f.value - 1);
            replace_all(text, "{falta}", task_noun(cd.tasks[open].id, cd.tasks[open].name));
        }
        if (f.source == talk_source::kTaskDone && f.value >= 1 && static_cast<std::size_t>(f.value) <= cd.tasks.size()) {
            const auto done = static_cast<std::size_t>(f.value - 1);
            const std::string part = task_noun(cd.tasks[done].id, cd.tasks[done].name);
            // «Ya están {parte}» agrees with a singular part.
            if (part.rfind("el ", 0) == 0 || part.rfind("la ", 0) == 0) replace_all(text, "están {parte}", "está {parte}");
            replace_all(text, "{parte}", part);
            // What is missing: the first later task that needs this one (same building).
            std::string missing = "lo último";
            for (std::size_t j = done + 1; j < cd.tasks.size(); ++j) {
                const std::vector<std::uint8_t>& needs = cd.tasks[j].needs;
                if (std::find(needs.begin(), needs.end(), static_cast<std::uint8_t>(done)) != needs.end()) {
                    missing = task_noun(cd.tasks[j].id, cd.tasks[j].name);
                    break;
                }
            }
            replace_all(text, "{falta}", missing);
        }
    }
    replace_all(text, "{parte}", "una parte");
    replace_all(text, "{falta}", "lo que queda");
    if (f.source == talk_source::kDamage) {
        const std::int64_t pm = f.value & 0xFFFFFFFF;
        replace_all(text, "{cuanto_techo}", pm < 300 ? "un trozo de techo" : pm < 700 ? "medio techo" : "casi todo el techo");
    }
    replace_all(text, "{material}", "brezo");
    if (f.source == talk_source::kSkill && skills_ != nullptr) {
        const std::vector<SkillDef>& defs = skills_->data().skills;
        if (f.value >= 0 && static_cast<std::size_t>(f.value) < defs.size()) {
            const SkillDef& def = defs[static_cast<std::size_t>(f.value)];
            const std::string_view verb = skill_words(def.id);
            replace_all(text, "{oficio}", verb.empty() ? "sabe de " + lower1(def.name) : std::string(verb));
        }
    }
    if (f.source == talk_source::kWorkDeclined) {
        static constexpr std::string_view kWhy[] = {"", "Ya tenemos casa", "Ya estamos con la nuestra", "Nuestra cubierta aguanta",
                                                    "No vemos la prisa", "No sabe lo bastante",
                                                    "Sin techo y con el invierno encima, no paramos", "Ya dormimos bajo techo"};
        const auto why = static_cast<std::size_t>(f.value);
        replace_all(text, "{motivo}", why < std::size(kWhy) ? std::string(kWhy[why]) : std::string("No podemos"));
    }
    if (f.source == talk_source::kNeglected) {
        const auto slot = static_cast<std::size_t>(static_cast<std::uint64_t>(f.value) >> 32);
        // QA 1 of M2 (Q8): «ayer» only if it was yesterday.
        const std::string when = days <= 1 ? "ayer" : days == 2 ? "anteayer" : "el otro día";
        replace_all(text, "{franja_pasada}", when + (slot == 0 ? " por la mañana" : slot == 1 ? " por la tarde" : " por la noche"));
        const auto act = static_cast<std::size_t>(f.value & 0xFF);
        const std::string chore = task_words(act, month_of(date_from_days(w.config().start_year, f.day).day_of_year));
        replace_all(text, "{tarea}", chore.empty() ? std::string("la faena") : chore);
    }
    if (f.source == talk_source::kBrokenPromise) {
        replace_all(text, "{compromiso}", promise_words(f.value, true));
    }
    replace_all(text, "{tarea}", "la faena");
    // QA 1 of M2 (Q3): the gaps no source fills yet. 9a: the child is `about`; where
    // the minder must go is not known, so a plain «al monte». 5a-5c, 7a and 7d have
    // no fact source yet: plain words so a gap never reaches the player.
    replace_all(text, "{nino}", about != nullptr ? said_name(f.about) : std::string("el niño"));  // P1172
    replace_all(text, "{a_zona}", "al monte");
    replace_all(text, "{fiesta}", "la fiesta");
    replace_all(text, "Lo de {propuesta}", "Lo que se propone");
    replace_all(text, "¿{propuesta}?", "¿Eso?");
    replace_all(text, "{propuesta}", "eso");
    replace_all(text, " {razon}", "");
    replace_all(text, "{razon}", "");
    // The rest of the bank's gaps, when the fact did not carry what fills them.
    replace_all(text, "{cultivo}", "el grano");
    replace_all(text, "{faena}", "la faena");
    replace_all(text, "{cuanto_techo}", "un trozo de techo");
    replace_all(text, "{oficio}", "trabaja");
    replace_all(text, "{motivo}", "No podemos");
    replace_all(text, "{franja_pasada}", "el otro día");
    replace_all(text, "{compromiso}", "lo que dijiste");
    replace_all(text, "{pariente_suyo}", "madre");
    // M2b (m2b_fill fills them from the fact; here, never a hole left in sight).
    replace_all(text, "{los_de_ofendida}", "los de otra casa");
    replace_all(text, "{los_de2}", "los de otra casa");
    replace_all(text, "{sitio}", "el sitio");
    replace_all(text, "{pastor}", "quien llevaba el ganado");
    replace_all(text, "{muerto}", "el difunto");
    replace_all(text, "{por_que}", "por lo que pasó");
    replace_all(text, "{lado}", "los de otra casa");
    replace_all(text, "{fuera2}", "los de otro castro");
    replace_all(text, "{especie}", "los animales");
    replace_all(text, "{ganado_dote}", "unas cabezas");
    // E2d (§20 of the bank; lend_fill fills them from the request): never a hole left in sight.
    replace_all(text, "{cosa}", "grano");
    replace_all(text, "{cantidad}", "algo");
    replace_all(text, "{estacion}", "su día");
    if (text.find("{cabeza}") != std::string::npos) {
        const PersonId head = led_ != kNobody ? house_head(led_) : kNobody;
        replace_all(text, "{cabeza}", head != kNobody && head != led_ ? said_name(head) : std::string("quien encabeza tu casa"));
    }
    replace_all(text, " de el ", " del ");  // §12.9 (P955): «lo del otro día»; «lo del brezo» (4a told later)
    replace_all(text, " a el ", " al ");
    return upper_first(sentence_case(tidy_commas(text)));
}

// The answer words of a chat (§2), by its context: the topic's three, with
// the variant each template needs (conversacion-frases.md, «Respuestas»).
std::string TextGame::talk_answer_words(const LifeSystem::TalkLine& line, std::size_t answer) const {
    return talk_answer_words(line, answer, true);
}

std::string TextGame::talk_answer(const LifeSystem::TalkLine& line, std::size_t answer) const {
    return talk_answer_words(line, answer, true);
}

std::uint8_t TextGame::answer_role(const LifeSystem::TalkLine& line) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr) return kNoCondition;
    if (line.topic != talk_topic::kIllHungry && line.topic != talk_topic::kLifeEvent && line.topic != talk_topic::kWork) return kNoCondition;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const PersonId fact_house = line.fact.house != kNobody ? line.fact.house : line.fact.about;
    const bool her_fact = led_ != kNobody && fact_house != kNobody && house_head(fact_house) == house_head(led_);
    if (her_fact) return talk_condition_code("de_tu_casa");
    return life->talk_holds(w, talk_condition_code("ajena"), line) ? talk_condition_code("ajena") : talk_condition_code("de_la_casa");
}

std::string TextGame::talk_answer_words(const LifeSystem::TalkLine& line, std::size_t answer, bool with_warning) const {
    const SpeakerScope speaking(speaker_, led_);  // TP1: the answers are hers
    const SpeakerScope hearing(listener_, line.who);
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || answer >= 3) return {};
    const TalkData& talk = *life->data().talk;
    // P1289: the answers of the template's group (topic 7 "contigo", its own).
    const TalkAnswer& a = talk.answers_of(line.topic, line.tmpl, line.fact.with_you)[answer];
    const std::string& key = talk.templates[line.tmpl].key;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    // Q2-3, P1165: an answer not open is not shown (nor taken by the core).
    if (!life->answer_open(w, line, static_cast<std::uint8_t>(answer + 1))) return {};
    // P1168: in the puerperium, what would promise going out is «Cuando pueda, iré.» (no promise,
    // no warning); without the words, not shown (the core takes the default's effect anyway).
    // P1220, P1221 a: the same words when that slot of tomorrow is already promised or is the
    // assembly's evening, with the hint below that says why (Iria, 20-12-2026).
    if (const std::uint8_t soon_why = life->answer_soon(w, line, static_cast<std::uint8_t>(answer + 1)); soon_why != answer_soon_code::kNone) {
        const std::vector<std::string>& soon = talk.rhythm.puerperium_answer;
        if (soon.empty()) return {};
        std::string hint;
        const TalkRhythm& r = talk.rhythm;
        if (soon_why == answer_soon_code::kAssembly && !r.evening_assembly_hint.empty()) {
            hint = r.evening_assembly_hint[0];
        } else if (soon_why == answer_soon_code::kTaken && r.evening_taken_hint.size() == 2) {
            const std::optional<LifeSystem::Promise> pr = life->promise_for(w, line, static_cast<std::uint8_t>(answer + 1));
            const LifeSystem::Promise* taken = pr ? life->promise_taken(pr->day, pr->slot, pr->key) : nullptr;
            const PersonId target = taken == nullptr ? kNobody : taken->visit != kNobody ? taken->visit : taken->with;
            const PersonId head = target != kNobody ? house_head(target) : kNobody;
            if (taken != nullptr && head != kNobody && (taken->kind == promise_kind::kVisit || taken->kind == promise_kind::kWork)) {
                hint = r.evening_taken_hint[taken->kind == promise_kind::kVisit ? 0 : 1];
                replace_all(hint, "{cabeza}", said_name(head));
                replace_all(hint, "{los_de}", "los de " + said_name(head));
            }
        }
        return tidy_commas(soon[0] + (hint.empty() || !with_warning ? std::string() : " " + hint));
    }
    // Q4-8 (Iria, 20-12-2026): «Pasaré por su casa» said to someone of that very house is «Pasaré a
    // veros.» or «Iré a veros esta noche.» (drawn).
    const auto to_house = [&](std::string text) {
        const PersonId fact_house = line.fact.house != kNobody ? line.fact.house : line.fact.about;
        if (text.find("por su casa") == std::string::npos || talk.rhythm.same_house_answer.empty() || fact_house == kNobody ||
            house_head(line.who) != house_head(fact_house)) {
            return text;
        }
        const std::size_t turn = static_cast<std::size_t>(w.days_elapsed()) + line.who;
        return talk.rhythm.same_house_answer[turn % talk.rhythm.same_house_answer.size()];
    };
    // P1239 (§12.20): 10h, a theft between neighbours, has its own two answers.
    if (line.topic == talk_topic::kDispute && talk.templates[line.tmpl].id == "robo_vecinos" && talk.rhythm.theft_answers.size() == 2) {
        return answer < 2 ? talk.rhythm.theft_answers[answer] : std::string();
    }
    // P1464 (10g): two answers by the step of the case (1; 2-3; 4-5).
    if (line.fact.source == talk_source::kHouseTheft && talk.rhythm.house_theft_answers.size() == 6) {
        const auto step = static_cast<std::size_t>(line.fact.value & 0xFF);
        const std::size_t pair = step <= 1 ? 0 : step <= 3 ? 2 : 4;
        // P1477: once the castro knows who it was, steps 1, 4, 5 and 6 ask how it went.
        if (answer == 0 && pair != 2 && talk.rhythm.house_theft_how_answer.size() == 1 && known_line_case(line) != nullptr) {
            return talk.rhythm.house_theft_how_answer[0];
        }
        return answer < 2 ? talk.rhythm.house_theft_answers[pair + answer] : std::string();
    }
    // P1242 (§12.21): the rest of topic 10 by its case (LifeSystem::dispute_case); E, the topic's three.
    if (const std::vector<std::string>* list = dispute_answer_list(line); list != nullptr) {
        return answer < list->size() ? talk_fill(line, (*list)[answer]) : std::string();
    }
    std::size_t pick = 0;
    const auto holds = [&](std::string_view c) { return life->talk_holds(w, talk_condition_code(c), line); };
    // P951: an offer to her own house is not a promise («Mañana os ayudo» would say one).
    const bool own = led_ != kNobody && house_head(line.who) == house_head(led_);
    // P971 (topics 2-4): who speaks is not of the house of the fact («ajena»), or the fact is of
    // her own house told by who did it (P973, «de_tu_casa»), or of the house of who speaks
    // («de_la_casa», topic 3: «Mañana iré a veros»). The texts of that role, if the answer has
    // them; inside them, by place, as the base ones.
    const std::uint8_t role = answer_role(line);
    std::vector<std::size_t> group;
    for (std::size_t i = 0; i < a.texts.size(); ++i) {
        if (role != kNoCondition && a.texts[i].condition == role) group.push_back(i);
    }
    if (!group.empty()) {
        std::size_t at = 0;
        const bool hunger = line.fact.source == talk_source::kShortage || line.fact.source == talk_source::kHungerDays;
        if (line.topic == talk_topic::kIllHungry && answer == 0) at = hunger ? 1 : 0;
        // «¿Y nosotros qué podemos hacer?» if who speaks heads your house; «Veré qué podemos
        // hacer» if you head yours; else «Habrá que decirlo en casa».
        if (line.topic == talk_topic::kIllHungry && answer == 1) at = house_head(led_) == line.who ? 0 : holds("tu_casa_encabezas") ? 1 : 2;
        if (line.topic == talk_topic::kLifeEvent && answer == 0 && key != "3c" && key != "3d") group.clear();  // only the death
        if (line.topic == talk_topic::kWork && answer == 2) at = key != "4a" && key != "4f" ? 1 : 0;
        if (!group.empty()) {
            return join_warning(to_house(talk_fill(line, a.texts[group[std::min(at, group.size() - 1)]].text)),
                                with_warning ? promise_warning(line, answer) : std::string());
        }
    }
    if (line.topic == talk_topic::kHarvest && talk.templates[line.tmpl].answer_group != 0) {
        // P1289: a group of its own: the first text, or to her own house its «de_tu_casa» one
        // («Allí estaré.», «¿Y nosotros? ¿Llegaremos a la siega?»).
        const std::uint8_t mine = talk_condition_code("de_tu_casa");
        for (std::size_t i = 0; i < a.texts.size(); ++i) {
            if (own && a.texts[i].condition == mine) pick = i;
        }
        return join_warning(to_house(talk_fill(line, a.texts[pick].text)), with_warning ? promise_warning(line, answer) : std::string());
    }
    switch (line.topic) {
        case talk_topic::kHarvest:
            pick = answer == 1 && (key != "1b" || own) ? 1 : 0;
            if (answer == 0 && own) {
                // Q2-3: to her own house, only the bank's text for it («¿Llegaremos?»); none, no answer 1.
                if (!life->answer_open(w, line, 1)) return {};
                const std::uint8_t mine = talk_condition_code("de_tu_casa");
                for (std::size_t i = 0; i < a.texts.size(); ++i) {
                    if (a.texts[i].condition == mine) pick = i;
                }
            }
            break;
        case talk_topic::kIllHungry: {
            const bool hunger = line.fact.source == talk_source::kShortage || line.fact.source == talk_source::kHungerDays;
            pick = answer == 0 ? (hunger ? 1 : 0) : answer == 1 ? (holds("tu_casa_encabezas") ? 0 : 1) : (hunger ? 1 : 0);
            break;
        }
        case talk_topic::kLifeEvent:
            if (answer == 0) pick = key == "3a" ? 0 : key == "3b" ? (holds("hablas_con_la_pareja") ? 2 : 1) : 3;
            if (answer == 2) pick = key == "3a" ? 0 : key == "3b" ? 1 : 2;
            break;
        case talk_topic::kWork: pick = answer == 2 && key != "4a" && key != "4f" ? 1 : 0; break;
        case talk_topic::kErrand: pick = answer == 2 && key == "6b" ? 1 : 0; break;
        default: break;
    }
    pick = std::min(pick, a.texts.size() - 1);
    // The base texts are those of no role (the role ones go after them in the bank).
    return join_warning(to_house(talk_fill(line, a.texts[pick].text)), with_warning ? promise_warning(line, answer) : std::string());
}

// P950: the answer that promises says what of her house it leaves («(dejarás la siega)»); it
// goes after the answer's words (with its stop dropped by the caller's join). P975: only in the
// list of answers, never in what she says.
std::string TextGame::promise_warning(const LifeSystem::TalkLine& line, std::size_t answer) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk) return {};
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const TalkRhythm& r = life->data().talk->rhythm;
    if (const std::optional<LifeSystem::Promise> pr = life->promise_for(w, line, static_cast<std::uint8_t>(answer + 1));
        pr && !r.leave_warning.empty()) {
        const std::uint8_t left = life->promise_leaves(w, *pr);
        if (left != agenda_code::kNone) {
            std::string warning = r.leave_warning;
            replace_all(warning, "{tarea}",
                        task_or_yours(left, month_of(date_from_days(w.config().start_year, w.days_elapsed() + 1).day_of_year)));
            return warning;
        }
    }
    return {};
}

// P966, P976: the dawn of a promise of today with a task of her house in its slot: «Hoy te toca
// {tarea}, pero dijiste que irías {a_donde}.» (or «Al final hoy te toca…» if the task changed
// since she said yes), and the hint of the text below it, in grey: what happens if she does
// nothing and the order to stay. `{la}` (P966) is the pronoun of the task. Without the words of
// P976 in charla.json, the line of P966 for a changed task only.
std::vector<std::string> TextGame::dawn_lines() const {
    std::vector<std::string> lines;
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk || led_ == kNobody) return lines;
    const TalkRhythm& r = life->data().talk->rhythm;
    const World& w = *copy_;
    const std::int64_t today = w.days_elapsed();
    const std::int32_t month = month_of(date_from_days(w.config().start_year, today).day_of_year);
    const AgendaData& ad = agenda_->data();
    // The corrections of today (kRewarned), by slot.
    std::array<std::optional<std::uint8_t>, agenda_code::kSlots> changed{};
    for (const Event& e : w.events().between(today, today)) {
        if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_ || ((e.value >> 8) & 0xFF) != promise_state::kRewarned) {
            continue;
        }
        const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
        if (slot < agenda_code::kSlots) changed[slot] = static_cast<std::uint8_t>(promise_warned_of(e.value));
        if (r.dawn_promise.size() < 2 && !r.dawn_warning.empty() && promise_warned_of(e.value) != agenda_code::kNone) {
            // Before P976: only the changed task, with who she promised.
            const std::string task = task_or_yours(static_cast<std::size_t>(promise_warned_of(e.value)), month);
            std::string line = r.dawn_warning[(static_cast<std::size_t>(today) + static_cast<std::size_t>(e.object)) % r.dawn_warning.size()];
            replace_all(line, "{tarea}", task);
            replace_all(line, "{la}", task.starts_with("las ") ? "las" : task.starts_with("los ") ? "los" : task.starts_with("la ") ? "la" : "lo");
            replace_all(line, "{persona}", plain_name(static_cast<PersonId>(e.object)));
            lines.push_back(line);
        }
    }
    if (life_ == nullptr) return lines;
    // P1164: the promises of today the dawn closed in vain, with their reason (the work's goes
    // with work_no_task_lines, P1051).
    std::array<std::uint8_t, agenda_code::kSlots> vain{};
    for (const Event& e : w.events().between(today, today)) {
        if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_ || ((e.value >> 8) & 0xFF) != promise_state::kInVain) {
            continue;
        }
        const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
        if (slot >= agenda_code::kSlots) continue;
        if (promise_vain_at_dawn(e.value)) {
            vain[slot] = promise_vain_why(e.value);
        } else if ((e.value & 0xFF) == promise_kind::kWork && slot < agenda_code::kEvening) {
            // Q4-2: the work in vain of the morning is seen at dawn (work_no_task_lines): no «Vas…».
            vain[slot] = promise_vain::kWork;
        }
    }
    // The promises of today come from the world before today (the copy has closed them).
    for (const LifeSystem::Promise& pr : life_->promises()) {
        if (pr.day != today || pr.slot >= agenda_code::kSlots) continue;
        const std::size_t k = pr.kind == promise_kind::kMind ? 1 : 0;
        const PersonId head = pr.with != kNobody ? house_head(pr.with) : kNobody;
        const std::string theirs = head != kNobody ? "los de " + said_name(head) : std::string("otra casa");
        const bool known = head != kNobody;  // Iria (§18.2): «a otra casa», not «a casa de los de otra casa»
        const bool other_house = head != kNobody && head != house_head(led_);
        // QA 0082 (2): the child by its name, as the request said it (not «the child of» a house
        // whose head's disambiguation reads like the child's father).
        const std::string child = pr.kind == promise_kind::kMind && pr.visit != kNobody && pr.visit <= w.people().size()
                                      ? said_name(pr.visit)
                                      : "la criatura de " + theirs;
        std::string where;
        switch (pr.kind) {
            case promise_kind::kVisit:
                where = pr.visit_words == visit_words::kOne && pr.visit != kNobody ? "a ver a " + said_name(pr.visit)
                        : known                                                     ? "a casa de " + theirs
                                                                                    : std::string("a otra casa");
                break;
            case promise_kind::kWork: where = other_house ? "a la obra de " + theirs : std::string("a la obra"); break;
            case promise_kind::kReap: where = "a ayudar a segar a " + theirs; break;
            case promise_kind::kLoad: where = "a por una carga del montón para " + theirs; break;
            case promise_kind::kWood: where = "a llevar leña a " + theirs; break;
            default: where = "donde dijiste"; break;
        }
        if (const std::uint8_t why = vain[pr.slot]; why != 0) {
            // P1164: no «Vas…» nor hint: why she cannot (Iria, §19).
            if (why <= promise_vain::kWound && r.dawn_in_vain.size() == 6) {
                std::string line = r.dawn_in_vain[(why - 1U) * 2U + k];
                replace_all(line, "{a_donde}", where);
                replace_all(line, "{nino}", child);
                lines.push_back(tidy_commas(line));
            }
            // P1221 b (Iria, 20-12-2026): the visit of the assembly's evening, said at dawn.
            if (why == promise_vain::kAssembly && pr.kind == promise_kind::kVisit && r.dawn_assembly.size() == 2) {
                const bool one = pr.visit_words == visit_words::kOne && pr.visit != kNobody;
                std::string line = r.dawn_assembly[one ? 0 : 1];
                replace_all(line, "{persona}", one ? said_name(pr.visit) : std::string());
                replace_all(line, "a casa de {cabeza}", known ? "a casa de " + said_name(head) : std::string("a otra casa"));
                lines.push_back(tidy_commas(line));
            }
            continue;
        }
        const bool moved = changed[pr.slot].has_value();
        const std::uint8_t task = moved ? *changed[pr.slot] : pr.warned;
        if (task == agenda_code::kNone || task >= ad.activities.size()) continue;
        if (r.dawn_promise.size() < 2 || r.dawn_changed.size() < 2 || r.dawn_hint.size() < 2) continue;
        const std::string chore = task_or_yours(task, month);
        const Activity& act = ad.activities[task];
        // P1166: the hint of a visit says when she decides (the cut before leaving).
        const std::string& hint = pr.kind == promise_kind::kVisit && !r.visit_dawn_hint.empty() ? r.visit_dawn_hint[0] : r.dawn_hint[k];
        for (const std::string& text : {(moved ? r.dawn_changed : r.dawn_promise)[k], hint}) {
            std::string line = text;
            replace_all(line, "{tarea}", chore);
            replace_all(line, "{a_donde}", where);
            replace_all(line, "{nino}", child);
            replace_all(line, "{orden}", typed_word(act.id, act.name));
            // B4 (calidad 0082 d): a promise of the afternoon, said at dawn, says when; else
            // «Te quedas con Condisa» reads as now, beside the morning she is living.
            if (pr.slot == agenda_code::kAfternoon) {
                replace_all(line, "Hoy te toca", "Esta tarde te toca");
                replace_all(line, "hoy te toca", "esta tarde te toca");
                replace_all(line, "(Te quedas", "(Esta tarde te quedas");
                replace_all(line, "(Vas", "(Esta tarde vas");
                replace_all(line, "Para ir a lo tuyo: hacer", "Para ir a lo tuyo, por la tarde: hacer");
                replace_all(line, "Para quedarte: hacer", "Para quedarte, por la tarde: hacer");
            }
            lines.push_back(tidy_commas(line));
        }
    }
    return lines;
}

// P1242: the answers of a chat of topic 10 by its case (A-D), or nullptr (E, 10h, another topic, or
// the words not in charla.json: then the topic's three).
const std::vector<std::string>* TextGame::dispute_answer_list(const LifeSystem::TalkLine& line) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || line.topic != talk_topic::kDispute) return nullptr;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::uint8_t c = life->dispute_case(w, line);
    const TalkData& talk = *life->data().talk;
    const TalkRhythm& r = talk.rhythm;
    const std::vector<std::string>* list = nullptr;
    switch (c) {
        case dispute_case::kClosed: list = talk.templates[line.tmpl].id == "pleito_arreglado" ? &r.closed_answers : &r.unsettled_answers; break;
        case dispute_case::kOutside: list = &r.outside_answers; break;
        case dispute_case::kParty: list = &r.party_answers; break;
        case dispute_case::kYourHouse: list = &r.your_house_answers; break;
        default: return nullptr;
    }
    return list->size() == LifeSystem::dispute_answers(c) ? list : nullptr;
}

// P1239, P1242: a reply drawn with the TALK stream, never the one said last of the same list (the
// same chat always gets the same reply). `which`: the list's memory (not saved).
const std::string& TextGame::drawn_reply(std::size_t which, const std::vector<std::string>& replies, const LifeSystem::TalkLine& line,
                                         const World& w) const {
    TheftReply& last = drawn_reply_[which];
    const std::int64_t day = w.days_elapsed();
    if (last.day != day || last.who != line.who) {
        constexpr std::uint64_t kTheftReplyPurpose = 12;  // TALK purposes 0-4, 8, 11 and 13 are the core's
        Rng rng = w.stream(talk_stream_key(kTheftReplyPurpose + which * 0x100U, line.who, day));
        const auto n = static_cast<std::int64_t>(replies.size());
        const bool avoid = last.index < replies.size() && n > 1;
        auto pick = static_cast<std::size_t>(rng.uniform_int(0, avoid ? n - 2 : n - 1));
        if (avoid && pick >= last.index) ++pick;
        last = {day, line.who, pick};
    }
    return replies[std::min(last.index, replies.size() - 1)];
}

// The reply to an answer, if it has one (the first whose condition holds).
std::string TextGame::talk_reply(const LifeSystem::TalkLine& line, std::size_t answer) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || answer >= 3 || line.fact.with_you) return {};
    const TalkAnswer& a = life->data().talk->answers_of(line.topic, line.tmpl, false)[answer];  // P1289
    const World& w = copy_ != nullptr ? *copy_ : world_;
    // P1239 (Iria, 20-12-2026): the reply to «¿Y si vienen a por lo nuestro?», drawn with the TALK
    // stream and never the one said last (the same chat always gets the same reply); «Allá ellos.», none.
    const TalkData& talk = *life->data().talk;
    if (line.topic == talk_topic::kDispute && talk.templates[line.tmpl].id == "robo_vecinos" && talk.rhythm.theft_answers.size() == 2) {
        const std::vector<std::string>& replies = talk.rhythm.theft_replies;
        if (answer != 0 || replies.empty()) return {};
        return drawn_reply(0, replies, line, w);
    }
    // P1464 (10g, bank §23): the reply to the question of the step; the name only if the castro knows it.
    if (line.fact.source == talk_source::kHouseTheft) {
        const TalkRhythm& r = talk.rhythm;
        if (answer != 0 || r.house_theft_who.size() != 7 || r.house_theft_now.size() != 6) return {};
        const auto step = static_cast<std::uint8_t>(line.fact.value & 0xFF);
        const auto thief = static_cast<std::uint8_t>((line.fact.value >> 8) & 0xFF);
        // P1477: «¿Y en qué ha quedado?» (the same known_line_case as the answer), by the case's state.
        if (step != 2 && step != 3) {
            if (const TheftCase* k = known_line_case(line); k != nullptr) {
                const ConflictSystem* cs = copy_systems_.conflicts != nullptr ? copy_systems_.conflicts : conflicts_;
                if (std::string reply = case_state_reply(line, *k, *cs, w); !reply.empty()) return reply;
            }
        }
        std::vector<std::string> pick;
        if (step == 2 || step == 3) {
            const bool outsiders = neighbours_ != nullptr && thief < neighbours_->neighbours().neighbours.size() &&
                                   neighbours_->neighbours().neighbours[thief].kind == neighbour_code::kGroup;
            const bool of_house = house_head(line.who) != kNobody && house_head(line.who) == house_head(line.fact.house);
            pick = outsiders ? std::vector<std::string>{r.house_theft_now[5], r.house_theft_now[2]}
                             : std::vector<std::string>{r.house_theft_now[0], r.house_theft_now[1], r.house_theft_now[2],
                                                        r.house_theft_now[of_house ? 4 : 3]};
            return talk_fill(line, drawn_reply(5, pick, line, w));
        }
        if (thief != conflict_value::kNoNeighbour) {
            pick = {r.house_theft_who[0], r.house_theft_who[1], r.house_theft_who[2]};
        } else if (step <= 1) {
            pick = {r.house_theft_who[3], r.house_theft_who[4], r.house_theft_who[5]};
        } else {
            pick = {r.house_theft_who[3], r.house_theft_who[5], r.house_theft_who[6]};
        }
        return talk_fill(line, drawn_reply(4, pick, line, w));
    }
    // P1242 (Iria, 20-12-2026): the replies of the cases A-D, only to the question (the 1). A of 10b,
    // by how it closed; D, by the side of the speaker's house; the rest drawn.
    if (dispute_answer_list(line) != nullptr) {
        if (answer != 0) return {};
        const TalkRhythm& r = talk.rhythm;
        const std::uint8_t c = life->dispute_case(w, line);
        const bool settled = talk.templates[line.tmpl].id == "pleito_arreglado";
        // P1268 (§20 of the bank): a debt, by how it was paid (not «dieron una res»).
        if (c == dispute_case::kClosed && settled && r.debt_closed_how.size() == 3) {
            if (const Conflict* debt = debt_conflict(line); debt != nullptr) {
                const std::size_t how = debt_close_how(*debt, line.fact.day);
                if (how < 3) return talk_fill(line, r.debt_closed_how[how]);
            }
        }
        if (c == dispute_case::kClosed && settled && r.closed_how_replies.size() == 3) {
            const std::uint8_t out = conflict_value::outcome_of(line.fact.value);
            const auto cause = static_cast<std::uint8_t>((static_cast<std::uint64_t>(line.fact.value) >> 32) & 0xFF);
            // P1265 (Iria): compensation, agreement, or what is not known (a boundary, what another settled).
            const std::size_t how = out == conflict_code::kCompensation && cause != conflict_code::kCauseBorders ? 0
                                    : out == conflict_code::kAgreement                                         ? 1
                                                                                                               : 2;
            return talk_fill(line, r.closed_how_replies[how]);
        }
        if (c == dispute_case::kYourHouse && r.your_side_replies.size() == 3) {
            const PersonId side = life->side_of(w, line.who, line.fact);
            const std::size_t k = side == kNobody ? 0 : (led_ != kNobody && house_head(side) == house_head(led_)) ? 1 : 2;
            return talk_fill(line, r.your_side_replies[k]);
        }
        const std::vector<std::string>& drawn = c == dispute_case::kClosed ? r.unsettled_replies : c == dispute_case::kOutside ? r.outside_replies
                                                                                                                              : r.party_replies;
        if (drawn.empty() || c == dispute_case::kYourHouse || (c == dispute_case::kClosed && settled)) return {};
        return talk_fill(line, drawn_reply(c == dispute_case::kClosed ? 1 : c == dispute_case::kOutside ? 2 : 3, drawn, line, w));
    }
    // Q2-3: «¿Y nosotros? ¿Llegaremos…?» to her own house has its own replies, listed after the
    // others in the bank: then the last one that holds.
    // Iria (§18.1-4): the replies of the work said of another house go after the others too, with
    // the role of the question («¿Cuánto les falta?» → «Están con…»).
    // P1354: only the question of the reserves has its own replies («¿Ha dado bien?» has one list).
    const bool reserves = std::any_of(a.replies.begin(), a.replies.end(),
                                      [](const TalkReply& r) { return r.condition == talk_condition_code("comida_va_bien"); });
    const bool own = (line.topic == talk_topic::kHarvest && answer == 0 && reserves &&
                      life->talk_holds(w, talk_condition_code("de_tu_casa"), line)) ||
                     (line.topic == talk_topic::kWork && answer == 1 && answer_role(line) == talk_condition_code("ajena")) ||
                     line.topic == talk_topic::kDispute;  // M2b (P851): lado_propio, else sin_lado, else with a side
    const TalkReply* chosen = nullptr;
    for (const TalkReply& r : a.replies) {
        if (r.texts.empty() || !life->talk_holds(w, r.condition, line)) continue;
        chosen = &r;
        if (!own) break;
    }
    if (chosen == nullptr) return {};
    // The death of a child: the told cause of causas_muerte.json (ADR 0030) goes elsewhere; the replies are for adults.
    const std::string reply = chosen->texts[(static_cast<std::size_t>(w.days_elapsed()) + line.who) % chosen->texts.size()];
    return talk_fill(line, reply);
}

bool TextGame::third_person_slip(const LifeSystem::TalkLine& line, const std::string& said, const std::string& answers) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    if (led_ == kNobody || line.who == kNobody) return false;
    // A name only when nobody else of the castro, living or dead, bears it (else it may be the other one).
    const auto unique = [&](PersonId id) {
        if (id == kNobody || id > w.people().all().size()) return false;
        const std::string mine = plain_name(id);
        if (mine.rfind("Sin nombre", 0) == 0) return false;
        for (std::size_t k = 0; k < w.people().all().size(); ++k) {
            const auto other = static_cast<PersonId>(k + 1);
            if (other != id && w.people().all()[k].home == castro_ && plain_name(other) == mine) return false;
        }
        return true;
    };
    const auto has_word = [](const std::string& text, const std::string& word) {
        for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
            const auto letter = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || static_cast<unsigned char>(c) >= 0x80; };
            const bool before = at == 0 || !letter(text[at - 1]);
            const bool after = at + word.size() >= text.size() || !letter(text[at + word.size()]);
            if (before && after) return true;
        }
        return false;
    };
    if (unique(led_) && has_word(said, plain_name(led_))) return true;                                 // of her, to her
    if (unique(line.who) && (has_word(said, plain_name(line.who)) || has_word(answers, plain_name(line.who)))) return true;  // of herself
    const PersonId head = house_head(led_);
    if (head != kNobody && unique(head)) {
        const std::string name = plain_name(head);
        if (has_word(said, "casa de " + name) || has_word(said, "los de " + name) || has_word(answers, "casa de " + name) ||
            has_word(answers, "los de " + name)) {
            return true;  // her own house as another's
        }
    }
    return false;
}

// What who speaks says in a chat (§2, P949, P957, P973): the words of talk_words, without
// the speaker nor the quotes (block 5 shows them as a subtitle).
std::string TextGame::talk_said(const LifeSystem::TalkLine& line) const {
    const SpeakerScope speaking(speaker_, line.who);  // TP1
    const SpeakerScope hearing(listener_, led_);
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || line.tmpl >= life->data().talk->templates.size()) return {};
    const TalkTemplate& t = life->data().talk->templates[line.tmpl];
    if (line.text >= t.texts.size()) return {};
    const TalkRhythm& rhythm = life->data().talk->rhythm;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::size_t turn = static_cast<std::size_t>(w.days_elapsed()) + line.who;
    std::string phrase = t.texts[line.text].text;
    // Iria (§12.11): a «Hoy … hemos …» told a day or more later takes its pair in the preterite
    // («Ayer dejamos listo…»; «El otro día…» from two days on).
    if (const std::int64_t days = w.days_elapsed() - line.fact.day; days >= 1 && !t.texts[line.text].later.empty()) {
        phrase = t.texts[line.text].later;
        if (days >= 2 && phrase.starts_with("Ayer ")) phrase = "El otro día " + phrase.substr(5);
    }
    // P950: her house's reproach names the promise she kept elsewhere (Iria's three; the
    // second only with a feminine task: «la siega … era nuestra»).
    if (line.fact.source == talk_source::kNeglected && line.fact.other != kNobody && !rhythm.reason_reproach.empty()) {
        const std::string probe = talk_fill(line, "{tarea}");
        // P1148: after a visit (to someone ill or a house in mourning), not «{persona} tendrá su
        // casa…»; only the 1 and the 2, or the reproach without a reason. The promise kept is read
        // from the log of the day of the fact (its slot and with whom).
        bool visit = false;
        const auto slot = static_cast<std::int64_t>((static_cast<std::uint64_t>(line.fact.value) >> 32) & 0xFF);
        for (const Event& e : w.events().between(line.fact.day, line.fact.day)) {
            visit = visit || (e.kind == event_kind::kPromise && static_cast<PersonId>(e.subject) == led_ &&
                              static_cast<PersonId>(e.object) == line.fact.other && ((e.value >> 8) & 0xFF) == promise_state::kKept &&
                              ((e.value >> 16) & 0xFF) == slot && (e.value & 0xFF) == promise_kind::kVisit);
        }
        std::vector<std::string> fit;
        for (const std::string& r : rhythm.reason_reproach) {
            if (visit && r.find("tendrá su casa") != std::string::npos) continue;
            // «era nuestra» and «no se hace sola» agree with a feminine task only («el acarreo no se hace sola»).
            if ((r.find("era nuestra") != std::string::npos || r.find(" sola.") != std::string::npos) && probe.rfind("La ", 0) != 0) {
                continue;
            }
            fit.push_back(r);
        }
        if (!fit.empty()) phrase = fit[turn % fit.size()];
    }
    // Q3-12 (Iria, §19.2): the death of a child, with the mother first («Ha muerto Reburra, la
    // pequeña de Albura.»), the father if she is dead; «la hija de» from work_age on.
    const bool child_death = line.fact.source == talk_source::kDeath && t.key == "3d";
    // P1225 a (Iria, 20-12-2026): the mother, father or a sibling tell it in the first person, with
    // their own words instead of any of the bank's («Se nos ha ido Cilenus.»).
    if (const std::uint8_t kin = child_death ? LifeSystem::child_death_kin(w, line.fact.about, line.who) : std::uint8_t{0};
        kin != 0 && rhythm.child_death_told_own.size() == 2) {
        phrase = rhythm.child_death_told_own[kin - 1U];
        const Person& dead = w.people().all()[line.fact.about - 1];
        const bool girl = dead.sex == Sex::Female;
        std::string name = plain_name(line.fact.about);
        // B2 (calidad 0082 d): the child bears the name of whom she leads: say whose it is
        // («Se nos ha ido Reburra, mi pequeña.»); a sibling already says «mi hermana».
        if (kin == 1 && led_ != kNobody && led_ != line.fact.about && name == plain_name(led_)) {
            const bool small = People::age_years(dead, dead.is_dead() ? dead.death_day : w.days_elapsed()) < agenda_->data().params.work_age;
            name += small ? (girl ? ", mi pequeña" : ", mi pequeño") : (girl ? ", mi hija" : ", mi hijo");
        }
        replace_all(phrase, "{persona}", name);
        replace_all(phrase, "{o|a}", girl ? "a" : "o");
    } else if (child_death && rhythm.child_death.size() == 2 && line.fact.about != kNobody && line.fact.about <= w.people().all().size() &&
               (phrase.find("pequeñ{o|a} de {madre}") != std::string::npos ||
                LifeSystem::child_death_kin(w, line.fact.about, led_) != 0)) {
        const Person& dead = w.people().all()[line.fact.about - 1];
        const std::int64_t age = People::age_years(dead, dead.is_dead() ? dead.death_day : w.days_elapsed());
        const PersonId mother = dead.mother != kNobody && !w.people().all()[dead.mother - 1].is_dead() ? dead.mother : dead.father;
        const bool small = age < agenda_->data().params.work_age;
        // Iria (20-12): told to its mother, father or a sibling (half too), «tu pequeña», «tu hermano».
        const Person* me = led_ != kNobody && led_ <= w.people().all().size() ? &w.people().all()[led_ - 1] : nullptr;
        const bool parent = led_ != kNobody && (dead.mother == led_ || dead.father == led_);
        const bool sibling = me != nullptr && led_ != line.fact.about &&
                             ((dead.mother != kNobody && dead.mother == me->mother) || (dead.father != kNobody && dead.father == me->father));
        // P1225 (Iria): to the family, in place of any of the seven texts of 3d.
        if ((parent || sibling) && rhythm.child_death_own.size() == 4) {
            phrase = rhythm.child_death_own[(parent ? 0U : 2U) + (small ? 0U : 1U)];
            replace_all(phrase, "{persona}", plain_name(line.fact.about));
        } else if (mother != kNobody && mother != line.who) {
            // Not in the mouth of that parent (it would name herself): the bank's text stays.
            phrase = rhythm.child_death[small ? 0 : 1];
            replace_all(phrase, "{madre}", said_name(mother));
            replace_all(phrase, "{persona}", plain_name(line.fact.about));
        }
    }
    // P1225 (Q4-8, Iria): the mother or the father tell their own birth in the first person.
    if (line.fact.source == talk_source::kBirth && rhythm.birth_own.size() == 2 && line.fact.about != kNobody &&
        line.fact.about <= w.people().all().size()) {
        const Person& baby = w.people().all()[line.fact.about - 1];
        if (line.who == baby.mother || line.who == baby.father) {
            phrase = rhythm.birth_own[line.who == baby.mother ? 0 : 1];
            replace_all(phrase, "{un niño|una niña}", baby.sex == Sex::Female ? "una niña" : "un niño");
        }
    }
    // P1257 (Iria, 20-12-2026): the coletilla of the dowry goes once, behind the news of the union (never
    // on the answers nor the replies).
    phrase_fill_ = true;
    std::string said = talk_fill(line, phrase);
    phrase_fill_ = false;
    // P949: the evening's news, as heard («Se dice por el castro que… …»); «la fuente» only
    // if who tells it went for water and wood today.
    if (line.evening && line.grade == 2 && !rhythm.evening_intro.empty()) {
        bool water = false;
        for (std::size_t s = 0; s < agenda_code::kSlots && copy_systems_.agenda != nullptr; ++s) {
            const SlotPlan* p = copy_systems_.agenda->plan(line.who, s);
            water = water || (p != nullptr && p->activity < agenda_->data().activities.size() &&
                              agenda_->data().activities[p->activity].id == "agua_y_lena");
        }
        std::vector<std::string> intros;
        for (const std::string& i : rhythm.evening_intro) {
            if (i.find("fuente") == std::string::npos || water) intros.push_back(i);
        }
        if (!intros.empty()) {
            // Iria (§18.2): after «…que…» the sentence goes on in lower case, unless it starts with a name.
            const std::size_t space = said.find(' ');
            const std::string first = said.substr(0, space);
            bool name = false;
            for (const PersonId id : w.people().living()) name = name || plain_name(id) == first;
            if (!name && !said.empty() && said[0] >= 'A' && said[0] <= 'Z') said[0] = static_cast<char>(said[0] - 'A' + 'a');
            said = intros[turn % intros.size()] + " " + said;
        }
    }
    // P973: the evening of her own house's work, told by who was there and she was not.
    if (line.evening && line.topic == talk_topic::kWork && !rhythm.evening_house_work.empty() && led_ != kNobody &&
        line.fact.house != kNobody && house_head(line.fact.house) == house_head(led_)) {
        said = rhythm.evening_house_work[turn % rhythm.evening_house_work.size()] + " " + said;
    }
    // P957: the evening of who worked on that work («Hoy he estado en la obra de los de …»),
    // unless the phrase already says she went to lend a hand.
    if (line.evening && line.helped && !rhythm.evening_work.empty() && said.find("echa") == std::string::npos) {
        said = talk_fill(line, rhythm.evening_work[turn % rhythm.evening_work.size()]) + " " + said;
    }
    return said;
}

// P1316 (Iria, calidad-0082.md §13.1, 1): the people say only «el castro viejo»; the first time it
// comes in a chat, the voice of the game names it outside the quotes: «…el castro viejo…» (Alto do
// Castro). «The first time» is the day it was first shown (any chat of that day that says it).
std::string TextGame::old_castro_note(const std::string& said) const {
    if (said.find("castro viejo") == std::string::npos || mother_ == kNoSettlement) return {};
    const std::int64_t today = copy_ != nullptr ? copy_->days_elapsed() : world_.days_elapsed();
    if (old_castro_day_ >= 0 && old_castro_day_ != today) return {};
    old_castro_day_ = today;
    return " (" + settlement_name(mother_) + ")";
}

std::string TextGame::talk_words(const LifeSystem::TalkLine& line, std::size_t number, bool cuts) const {
    const SpeakerScope speaking(speaker_, line.who);  // TP1
    const SpeakerScope hearing(listener_, led_);
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || line.tmpl >= life->data().talk->templates.size()) return {};
    const TalkTemplate& t = life->data().talk->templates[line.tmpl];
    if (line.text >= t.texts.size()) return {};
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::string said = talk_said(line);
    const std::string note = old_castro_note(said);  // P1316
    std::string out;
    if (line.topic == talk_topic::kNone) return name_of(line.who) + ": «" + said + "»" + note;
    if (life->data().talk->no_answer(line.tmpl, line.text)) {
        // P1290: a line that asks for nothing, heard in passing like a company line.
        out = "Al pasar, " + name_of(line.who) + " te dice: «" + said + "»" + note;
    } else {
        // A3 (calidad 0082 d): the answers are always shown, also when the chat does not cut
        // (then it waits until bedtime); «Al pasar» is only for what asks for nothing (P1290).
        out = cuts ? (line.evening ? "Velada: junto al fuego, " : std::string()) + name_of(line.who) + ": «" + said + "»" + note + "\n "
                   : name_of(line.who) + " se para a hablarte: «" + said + "»" + note + "\n ";
        std::vector<std::size_t> shown;
        for (std::size_t a = 0; a < 3; ++a) {
            const std::string words = talk_answer_words(line, a);
            if (words.empty()) continue;  // Q2-3: an answer not open is not shown
            out += "  " + std::to_string(a + 1) + " " + words;
            shown.push_back(a + 1);
        }
        // Q4-18: the hint names the answers shown («<2-3>» when the 1 is not offered).
        std::string range = "<1-3>";
        if (shown.size() == 2) {
            range = "<" + std::to_string(shown[0]) + (shown[1] == shown[0] + 1 ? "-" : "|") + std::to_string(shown[1]) + ">";
        } else if (shown.size() == 1) {
            range = std::to_string(shown[0]);
        }
        out += "   (responder " + std::to_string(number + 1) + " " + range + (cuts ? ")" : ", antes de dormir)");
        if (cuts && third_person_slip(line, said, out.substr(std::min(out.find("»" + note + "\n "), out.size())))) ++stats_.third_person;
    }
    if (options_.details) {
        out += "\n  [pruebas: tema " + std::to_string(line.topic) + ", plantilla " + t.key + " " + t.id + ", texto " +
               std::to_string(line.text + 1);
        const std::uint8_t c = t.texts[line.text].condition;
        if (c != kNoCondition) out += ", si " + std::string(kTalkConditions[c]);
        out += line.grade == 1 ? ", lo vio" : ", se dice";
        if (line.evening) out += ", velada (día vacío)";
        if (life->data().talk->no_answer(line.tmpl, line.text)) out += ", sin respuesta";
        if (line.helped) out += ", echó una mano en esa obra";
        if (line.house_cut) out += ", lo inesperado de tu casa";
        // Q2-5: whom the fact is about (number and house), to tell two of the same name apart.
        const PersonId about = line.fact.about;
        if (line.fact.house != kNobody && about != kNobody && about <= w.people().all().size()) {  // not the castro's weather
            const PersonId head = house_head(about);
            out += ", de " + plain_name(about) + " [" + std::to_string(about) + "]" +
                   (head != kNobody ? ", casa de " + plain_name(head) + " [" + std::to_string(head) + "]" : std::string(", sin casa"));
        }
        // P1241 (§12.20): where the chat comes from: the fact's source (the event that made it), its
        // day and, for a dispute, the conflict (the same number as in the parte of El común).
        if (line.fact.source < talk_source::kSources) {
            out += ", origen " + std::string(kTalkSourceNames[line.fact.source]) + " del " +
                   format_date_es(date_from_days(w.config().start_year, line.fact.day));
            if (line.fact.source == talk_source::kDisputeOpen || line.fact.source == talk_source::kDisputeClosed) {
                out += " (conflicto " + std::to_string(conflict_value::id_of(line.fact.value)) + ")";
            }
            // QA of M2b (M6): the houses of a complaint or a dispute (the head of each, its number).
            if (line.fact.source == talk_source::kWhatHappened || LifeSystem::is_dispute_source(line.fact.source)) {
                const auto house = [&](PersonId member) {
                    const PersonId head = member != kNobody ? house_head(member) : kNobody;
                    return head != kNobody ? "casa de " + plain_name(head) + " [" + std::to_string(head) + "]" : std::string("de fuera");
                };
                out += ", entre " + house(line.fact.house) + " y " + house(line.fact.other);
            }
            // P1255: the days the rumour waited for who tells it.
            if (const LifeSystem* lsys = copy_systems_.life; lsys != nullptr) {
                if (const std::int64_t wait = lsys->rumor_wait(w, line.fact, line.who); wait > 0) {
                    out += ", rumor: " + std::to_string(wait) + (wait == 1 ? " día" : " días") + " de espera";
                }
            }
        }
        // P1242-P1243: the case of the answers of topic 10 (the same function as the answers).
        if (const LifeSystem* lsys = copy_systems_.life; lsys != nullptr) {
            if (const std::uint8_t dc = lsys->dispute_case(w, line); dc != dispute_case::kNone) {
                out += ", caso " + std::string(1, dispute_case::kLetter[dc]);
            }
        }
        out += "]";
    }
    return out;
}

// B1 (calidad 0082 d): whether she already answered that chat today (p0; p2 = 1, the request
// for food): what is said is said.
bool TextGame::answered(std::int64_t number, std::int64_t food) const {
    return std::any_of(decisions_.begin(), decisions_.end(), [&](const OrderRequest& r) {
        return r.kind == order_kind::kTalkAnswer && r.params[0] == number && r.params[2] == food;
    });
}

bool TextGame::talk_command(std::span<const std::string_view> rest, std::ostream& out) {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !vida()) {
        out << "Solo en Una vida.\n";
        return true;
    }
    const std::span<const LifeSystem::TalkLine> talks = life->talks();
    std::size_t number = 0;
    std::size_t answer = 0;
    // P972: «responder comida <1-3>», the request for food of today.
    if (rest.size() == 2 && rest[0] == "comida" && rest[1].size() == 1 && rest[1][0] >= '1' && rest[1][0] <= '3') {
        return food_answer_command(static_cast<std::size_t>(rest[1][0] - '1'), out);
    }
    if (rest.size() == 1 && rest[0].size() == 1 && rest[0][0] >= '1' && rest[0][0] <= '3') {
        // Only the answer: the chat of this slot (P954: an earlier one said in passing needs
        // its number, so a «No» never goes to a request she did not see).
        bool found = false;
        for (std::size_t i = 0; i < talks.size(); ++i) {
            if (talks[i].slot == slot_ && talks[i].topic != talk_topic::kNone) {
                number = i;
                found = true;
            }
        }
        if (!found) {
            // E2d (§16.6): in the slot of a kin house's request, the answer is to it (905).
            if (const LifeSystem::Approach* lend = lend_asked(); lend != nullptr && lend->slot == slot_) {
                return lend_answer_command(static_cast<std::size_t>(rest[0][0] - '1'), out);
            }
            // E3c (§17.7): in the slot of the trade of the week offered to her house, the answer is to it (914).
            if (const LifeSystem::Approach* offered = trade_offered(); offered != nullptr && offered->slot == slot_) {
                return trade_offer_answer_command(static_cast<std::size_t>(rest[0][0] - '1'), out);
            }
            // P972: in the slot of the request for food, the answer is to it.
            for (const LifeSystem::Approach& a : life->today()) {
                if (a.motive == approach_code::kFood && a.slot == slot_ && copy_ != nullptr && life->today_day() == copy_->days_elapsed()) {
                    return food_answer_command(static_cast<std::size_t>(rest[0][0] - '1'), out);
                }
            }
            out << "Nadie te ha hablado de nada ahora. Para una charla de antes: responder <n.º de la charla> <1-3>.\n";
            return true;
        }
        answer = static_cast<std::size_t>(rest[0][0] - '1');
    } else if (rest.size() == 2 && !rest[0].empty() && rest[0][0] >= '1' && rest[0][0] <= '9' && rest[1].size() == 1 &&
               rest[1][0] >= '1' && rest[1][0] <= '3') {
        number = static_cast<std::size_t>(rest[0][0] - '1');
        answer = static_cast<std::size_t>(rest[1][0] - '1');
    } else {
        out << "Así: responder [<n.º de la charla>] <1-3>.\n";
        return true;
    }
    if (number >= talks.size() || talks[number].topic == talk_topic::kNone || talks[number].slot > slot_) {
        out << (number < talks.size() && talks[number].topic != talk_topic::kNone ? "No hay esa charla todavía.\n"
                                                                                  : "No hay esa charla.\n");  // QA 0082 (17)
        return true;
    }
    OrderRequest r;
    r.day = world_.days_elapsed() + 1;
    r.kind = order_kind::kTalkAnswer;
    r.target = led_;
    r.params = {static_cast<std::int64_t>(number), static_cast<std::int64_t>(answer + 1), 0, 0};
    const LifeSystem::TalkLine line = talks[number];
    if (answered(static_cast<std::int64_t>(number), 0)) {
        out << "Ya le has contestado.\n";  // B1 (calidad 0082 d): one answer a chat
        return true;
    }
    if (!life->answer_open(copy_ != nullptr ? *copy_ : world_, line, static_cast<std::uint8_t>(answer + 1))) {
        out << "Esa respuesta no está.\n";  // Q2-3: the core would not take it
        return true;
    }
    if (!decide(r, out)) return true;
    out << "Le dices: «" << talk_answer_words(line, answer, false) << "»\n";  // P975: the warning is not said
    const std::string reply = talk_reply(line, answer);
    if (!reply.empty()) out << plain_name(line.who) << ": «" << reply << "»\n";
    return true;
}

void TextGame::show_known(std::ostream& out) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk) {
        out << "Solo en Una vida.\n";
        return;
    }
    // What she knows, in words (QA 1 of M2, Q7: not the template's id). {p}: the
    // person; {c}: the house (by who heads it).
    static constexpr std::pair<std::string_view, std::string_view> kWhat[] = {
        {"cosecha_otra", "cómo les fue la cosecha a {c}"},
        {"cosecha_propia", "cómo nos fue la cosecha"},
        {"fiebre", "que {p} tiene fiebre"},
        {"en_cama", "que {p} está en cama"},
        {"hambre_casa_otra", "que a {c} les falta comida"},
        {"hambre_casa_propia", "que en casa nos falta comida"},
        {"hambre_persona", "que {p} pasa hambre"},
        {"agotamiento", "que {p} no puede más"},
        {"nacimiento", "que ha nacido una criatura en {c}"},
        {"union", "que {p} se ha juntado con su pareja"},
        {"muerte", "que ha muerto {p}"},
        {"muerte_criatura", "que ha muerto {p}, tan pequeño"},
        {"obra_tarea_hecha", "cómo va la obra de {c}"},
        {"obra_dano", "que la casa de {c} ha perdido parte del techo"},
        {"obra_gotea", "que a {c} les gotea la casa"},
        {"obra_sin_techo", "que {c} se han quedado sin techo"},
        {"obra_postes", "que a {c} les fallan los postes"},
        {"casa_bajo_techo", "que {c} siguen sin casa propia"},
        {"obra_falta_material", "que a la obra de {c} le falta material"},
        {"encargo_visto", "lo que vio {p} en el monte"},
        {"zona_resiente", "que el monte se resiente"},
        {"chisme_habilidad", "que {p} ha mejorado en su oficio"},
        {"chisme_contagio", "que a {p} le han pegado el catarro"},
        {"chisme_simiente", "que {c} se comen la simiente"},
        {"chisme_agotamiento", "que {p} anda agotado una y otra vez"},
        {"chisme_no_obra", "que {c} no quisieron ayudar en una obra"},
        {"chisme_no_encargo", "que {p} dijo que no a un encargo"},
        // M2b (§13.5).
        {"matanza_corta", "lo que se dice de la matanza"},
        {"matanza_larga", "lo que se dice de la matanza"},
        {"herido", "lo de {p}"},
        {"turnos_zona", "que una casa no pone sus días"},
        {"ganado_en_sembrado", "que el ganado de {c} se metió en un sembrado"},
        {"lindes", "lo de una linde"},
        {"rina_fiesta", "lo que dijo {p} en una fiesta"},
        {"herencia_reclamada", "lo del ganado de {p}"},
        {"lena_de_mas", "lo de la leña de una casa"},
        {"chisme_herencia", "a quién fue el ganado de {p}"},
        {"pleito_abierto", "que dos casas andan a malas"},
        {"pleito_arreglado", "que dos casas lo han arreglado"},
        {"pleito_sin_arreglo", "que lo de dos casas ha quedado sin arreglar"},
        {"pleito_a_golpes", "que dos casas llegaron a las manos"},
        {"casa_apartada", "que han dejado aparte a una casa"},
        {"casa_se_va", "que una casa se va"},
        {"robo_vecinos", "lo que se dice de un robo entre los de fuera"},
        {"hablan_de_irse", "que una casa habla de irse"},
        // P1464 (10g).
        {"robo_casa_alba", "lo del robo a {c}"},
        {"robo_casa_sabido", "lo del robo a {c}"},
        {"robo_casa_pista", "lo del robo a {c}"},
        {"robo_casa_devuelto", "lo del robo a {c}"},
        {"robo_casa_perdido", "lo del robo a {c}"},
        {"robo_casa_devuelto_parte", "lo del robo a {c}"},
    };
    // P1174: what is nobody's (the weather, the acorns, the chores) by its topic, without a name.
    static constexpr std::pair<std::string_view, std::string_view> kNobodys[] = {
        {"tiempo_lluvia", "lo que se dice del tiempo"}, {"siega_lluvia", "lo que se dice del tiempo"},
        {"helada", "lo que se dice del tiempo"},        {"verano_seco", "lo que se dice del tiempo"},
        {"lluvias_largas", "lo que se dice del tiempo"}, {"temporal", "lo que se dice del tiempo"},
        {"anio_bellota_buena", "lo que se dice de la bellota"}, {"anio_bellota_mala", "lo que se dice de la bellota"},
        {"faena", "lo que se dice de la faena que viene"},
    };
    const TalkData& talk = *life->data().talk;
    out << "Lo que sabes:\n";
    const std::vector<std::string> heard = trade_heard_lines();  // E3c (§17.7)
    if (life->known().empty() && heard.empty()) out << "  (nada todavía)\n";
    // P1174: one entry per fact as it is said (the most recent, if she heard it several times).
    std::vector<std::pair<std::string, std::string>> lines;  // (what, rest of the line)
    // QA of M2b (M5): the dispute of what she knows, by its key (the conflicts are few).
    const auto conflict_of = [&](std::uint64_t key) -> std::uint32_t {
        if (conflicts_ == nullptr) return 0;
        for (const Conflict& c : conflicts_->conflicts()) {
            for (const std::uint8_t src : {talk_source::kDisputeOpen, talk_source::kDisputeClosed, talk_source::kSetAside}) {
                if (LifeSystem::dispute_key(src, c.id) == key) return c.id;
            }
        }
        return 0;
    };
    // The two sides named: «que los de Vecius y los de Veroblius andan a malas».
    static constexpr std::pair<std::string_view, std::string_view> kTwo[] = {
        {"pleito_abierto", "que {a} y {b} andan a malas"},
        {"pleito_arreglado", "que {a} y {b} lo han arreglado"},
        {"pleito_sin_arreglo", "que lo de {a} y {b} ha quedado sin arreglar"},
        {"pleito_a_golpes", "que {a} y {b} llegaron a las manos"},
    };
    std::vector<std::uint32_t> known_conflicts;  // whose side may be shown
    for (const LifeSystem::Known& k : life->known()) {
        if (k.tmpl >= talk.templates.size()) continue;
        const TalkTemplate& t = talk.templates[k.tmpl];
        std::string what = "lo que se cuenta de {p}";
        for (const auto& [id, words] : kWhat)
            if (t.id == id) what = std::string(words);
        for (const auto& [id, words] : kNobodys)
            if (t.id == id) what = std::string(words);
        if (const std::uint32_t id = t.topic == talk_topic::kDispute || t.id == "ganado_en_sembrado" || t.id == "lindes" ||
                                             t.id == "rina_fiesta" || t.id == "herencia_reclamada" || t.id == "lena_de_mas"
                                         ? conflict_of(k.key)
                                         : 0;
            id != 0) {
            known_conflicts.push_back(id);
            if (const auto [a, b] = dispute_sides_words(id); !a.empty()) {
                for (const auto& [tid, words] : kTwo) {
                    if (t.id != tid) continue;
                    what = std::string(words);
                    replace_all(what, "{a}", a);
                    replace_all(what, "{b}", b);
                }
            }
        }
        const PersonId head = k.about != kNobody ? house_head(k.about) : kNobody;
        replace_all(what, "{p}", k.about != kNobody ? plain_name(k.about) : std::string("alguien"));
        replace_all(what, "{c}", head != kNobody ? "los de " + plain_name(head) : std::string("una casa"));
        std::string rest = (k.grade == 1 ? "te lo contó " + plain_name(k.teller) + ", que lo vio"
                            : k.grade == 2 ? "te lo dijo " + plain_name(k.teller) + ", de oídas"
                                           : "te lo dijo " + plain_name(k.teller)) +
                           (options_.details ? " [" + t.key + " " + t.id + "]" : std::string());
        std::erase_if(lines, [&](const auto& l) { return l.first == what; });
        lines.emplace_back(what, rest);
    }
    for (const auto& [what, rest] : lines) out << "  - " << upper_first(what) << "; " << rest << "\n";
    // P1156: the side of each house she asked about (topic 10, answer 1). QA of M2b (M5): of which
    // dispute, naming both sides, and only while she knows that dispute (none repeated).
    std::vector<std::string> side_lines;
    for (const LifeSystem::Side& x : life->sides()) {
        if (std::find(known_conflicts.begin(), known_conflicts.end(), x.conflict) == known_conflicts.end()) continue;
        const auto [a, b] = dispute_sides_words(x.conflict);
        const PersonId head = house_head(x.house);
        const std::string them = "los de " + (head != kNobody ? unique_name(head) : std::string("una casa"));
        const PersonId side_head = x.side != kNobody ? house_head(x.side) : kNobody;
        std::string line = a.empty() ? std::string("Lo de dos casas: ") : "Lo de " + a + " y " + b + ": ";
        if (x.side == kNobody) {
            line += them + (a.empty() ? std::string(" no están con ninguna") : " no están ni con " + a + " ni con " + b);
        } else if (side_head != kNobody && side_head == head) {
            line += them + " son parte: están con los suyos";
        } else {
            line += them + " están con los de " + (side_head != kNobody ? unique_name(side_head) : std::string("otra casa"));
        }
        if (std::find(side_lines.begin(), side_lines.end(), line) == side_lines.end()) side_lines.push_back(line);
    }
    for (const std::string& line : side_lines) out << "  - " << line << "\n";
    for (const std::string& line : heard) out << "  - " << line << "\n";
    out << "Lo que has prometido:\n";
    // Q2-1: the copy has lived today and closed today's promises; those of today whose slot
    // has not ended yet come from the world before today (life_), the rest from the copy.
    std::vector<LifeSystem::Promise> open;
    const std::int64_t today = world_.days_elapsed() + 1;
    if (life_ != nullptr) {
        for (const LifeSystem::Promise& p : life_->promises()) {
            if (p.day == today && p.slot >= slot_) open.push_back(p);
        }
    }
    for (const LifeSystem::Promise& p : life->promises()) {
        if (p.day > today) open.push_back(p);
    }
    if (open.empty()) out << "  (nada)\n";
    const World& w = copy_ != nullptr ? *copy_ : world_;
    for (const LifeSystem::Promise& p : open) {
        out << "  - " << promise_words(p, w.people().all()) << ", con " << plain_name(p.with)
            << (p.day == today ? ", hoy" : ", mañana")
            << (p.slot == 0 ? " por la mañana" : p.slot == 1 ? " por la tarde" : " por la noche") << "\n";
    }
}

}  // namespace galsim::text
