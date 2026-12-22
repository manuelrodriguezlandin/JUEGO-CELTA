// Una vida in words after the QA 2 of M2 (conversacion.md §12.13-§12.14; frases §14):
// a name said with whose it is (P978), the visit of the evening (P1046-P1050), the work
// of another house without a task (P1051) and the request for food with its answers (P972).

#include <algorithm>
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
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/talk.hpp"
#include "text_game.hpp"

namespace galsim::text {
namespace {

void put(std::string& text, std::string_view from, std::string_view to) {
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
}

// The kin of the led person in one word (P978: «tu prima Comea»), from the generations up
// from her (a) and from the other (b) to the nearest common ancestor; empty if none of these.
std::string_view kin_word(const Kinship& k, bool female) {
    if (k.up_a == 1 && k.up_b == 0) return female ? "madre" : "padre";
    if (k.up_a == 0 && k.up_b == 1) return female ? "hija" : "hijo";
    if (k.up_a == 1 && k.up_b == 1) return female ? "hermana" : "hermano";
    if (k.up_a == 2 && k.up_b == 0) return female ? "abuela" : "abuelo";
    if (k.up_a == 0 && k.up_b == 2) return female ? "nieta" : "nieto";
    if (k.up_a == 2 && k.up_b == 1) return female ? "tía" : "tío";
    if (k.up_a == 1 && k.up_b == 2) return female ? "sobrina" : "sobrino";
    if (k.up_a == 2 && k.up_b == 2) return female ? "prima" : "primo";
    return {};
}

}  // namespace

// P1286 (Iria §13.3, with P1172): {quien}, the woman who stays with her at the birth: her kin
// from her («tu madre», «tu hermana Albura»), or the name and «la de tu casa», or the name.
std::string TextGame::attendant_words(PersonId id) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    if (id == kNobody || id > w.people().size() || led_ == kNobody) return plain_name(id);
    const bool female = w.people().all()[id - 1].sex == Sex::Female;
    if (const std::optional<Kinship> k = kinship(w.people(), led_, id, 3); k) {
        const std::string_view word = kin_word(*k, female);
        if (word == "madre" || word == "padre") return "tu " + std::string(word);
        if (!word.empty()) return "tu " + std::string(word) + " " + plain_name(id);
    }
    if (house_head(id) != kNobody && house_head(id) == house_head(led_)) return plain_name(id) + (female ? ", la de tu casa," : ", el de tu casa,");
    return plain_name(id);
}

// P978 (Iria, banco §15.5): only when another living person of the castro has the same name.
// First the kinship with her («tu prima Comea»), then the father («Comea, la hija de Arquius»)
// if the two fathers are not named alike, then the house («Comea, la de casa de Toutonus»),
// and last the age («Comea, la mayor»). Never the number in what is said.
std::string TextGame::said_name(PersonId id) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::span<const Person> all = w.people().all();
    const std::string mine = plain_name(id);
    if (id == kNobody || id > all.size()) return mine;
    PersonId twin = kNobody;
    for (const PersonId other : w.people().living()) {
        if (other != id && all[other - 1].home == all[id - 1].home && plain_name(other) == mine) twin = other;
    }
    if (twin == kNobody) return mine;
    const Person& p = all[id - 1];
    const bool female = p.sex == Sex::Female;
    if (led_ != kNobody && led_ != id) {
        if (const std::optional<Kinship> k = kinship(w.people(), led_, id, 3); k) {
            const std::string_view word = kin_word(*k, female);
            // Iria (§18.3): there is only one mother and one father: «tu madre», without the name.
            if (word == "madre" || word == "padre") return "tu " + std::string(word);
            if (!word.empty()) return "tu " + std::string(word) + " " + mine;
        }
        // P1172 (Iria, §19.2): of her own house without kin, the name and «la de tu casa»; never
        // «la de casa de» herself nor «la de tu casa» alone.
        if (house_head(id) != kNobody && house_head(id) == house_head(led_)) return mine + (female ? ", la de tu casa," : ", el de tu casa,");
    }
    // TP1 (QA 4): in the mouth of its father or mother, «mi hija Corollea»; said to them, «tu hija
    // Corollea»; and never a form that names who speaks or who listens.
    if (speaker_ != kNobody && speaker_ != id && (p.father == speaker_ || p.mother == speaker_)) {
        return std::string(female ? "mi hija " : "mi hijo ") + mine;
    }
    if (listener_ != kNobody && listener_ != id && (p.father == listener_ || p.mother == listener_)) {
        return std::string(female ? "tu hija " : "tu hijo ") + mine;
    }
    const auto said_by = [&](PersonId other) {
        return other != kNobody && ((speaker_ != kNobody && plain_name(other) == plain_name(speaker_)) ||
                                    (listener_ != kNobody && plain_name(other) == plain_name(listener_)));
    };
    const PersonId twin_father = all[twin - 1].father;
    if (p.father != kNobody && p.father <= all.size() && !said_by(p.father) &&
        (twin_father == kNobody || plain_name(twin_father) != plain_name(p.father))) {
        return mine + (female ? ", la hija de " : ", el hijo de ") + plain_name(p.father) + ",";
    }
    const PersonId head = house_head(id);
    if (head != kNobody && head != id && head != house_head(twin) && !said_by(head)) {
        return mine + (female ? ", la de casa de " : ", el de casa de ") + plain_name(head) + ",";
    }
    const bool older = p.birth_day < all[twin - 1].birth_day || (p.birth_day == all[twin - 1].birth_day && id < twin);
    return mine + (female ? (older ? ", la mayor," : ", la joven,") : (older ? ", el mayor," : ", el joven,"));
}

// P978: the closing comma of «Comea, la hija de Arquius,» before a stop or another comma goes.
std::string TextGame::tidy_commas(std::string text) {
    for (const std::string_view bad : {",.", ",?", ",!", ",:", ",;", ",»", ",)", ",,"}) {
        for (std::size_t at = text.find(bad); at != std::string::npos; at = text.find(bad, at)) text.erase(at, 1);
    }
    while (!text.empty() && text.back() == ',') text.pop_back();
    return text;
}

namespace {
// What fills {los_de}: «los de Camalus».
std::string los_de(const std::string& head) { return "los de " + head; }
std::string lower(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}
std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}
}  // namespace

// P1050: the morning line of the plan of the day, if a visit is due this evening.
std::string TextGame::visit_plan_line() const {
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk || led_ == kNobody) return {};
    const LifeSystem::VisitDay& v = life->visit_today();
    const std::vector<std::string>& plan = life->data().talk->rhythm.visit_plan;
    if (v.day != copy_->days_elapsed() || v.target == kNobody || plan.size() < 3) return {};
    const PersonId head = house_head(v.target);
    const bool female = copy_->people().all()[v.target - 1].sex == Sex::Female;
    std::string line;
    if (v.words == visit_words::kOne) {
        line = head == v.target ? plan[1] : plan[0];
    } else {
        line = plan[2];
    }
    if (head == kNobody) put(line, "a casa de {los_de}", "a otra casa");  // Iria (§18.2)
    put(line, "{los_de}", los_de(head != kNobody ? said_name(head) : std::string("otra casa")));
    put(line, "{persona}", said_name(v.target));
    put(line, "{lo|la}", female ? "la" : "lo");
    return tidy_commas(line);
}

// P1050: where the visited person is this evening, by her plan ({donde}, banco §14 visita_donde).
namespace {
std::size_t where_of(const AgendaData& ad, const SlotPlan* p, bool assembly_day, bool feast_day) {
    if (p == nullptr) return 4;
    const std::string_view act = p->activity < ad.activities.size() ? std::string_view(ad.activities[p->activity].id) : "";
    const std::string_view place = p->place < ad.places.size() ? std::string_view(ad.places[p->place].id) : "";
    if (act == "vigilar_noche") return 0;
    if (act == "perseguir" || place == "fuera") return 1;
    // Iria (§18.2): «está en {fiesta}» only on a feast day; any other gathering is the 5.
    if (act == "reunirse" && place == "croa" && (assembly_day || feast_day)) return assembly_day ? 3 : 2;
    if (place == "campos") return 5;
    if (place == "pasto_monte") return 6;
    if (place == "bosque") return 7;
    if (place == "rio_fuente") return 8;
    if (place == "barrero") return 9;
    return 4;
}
}  // namespace

// P1050: at the start of the evening of a visit, who is there, or where she is and what she does.
std::vector<std::string> TextGame::visit_evening_lines() const {
    std::vector<std::string> lines;
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk || led_ == kNobody) return lines;
    const LifeSystem::VisitDay& v = life->visit_today();
    const TalkRhythm& r = life->data().talk->rhythm;
    if (v.day != copy_->days_elapsed() || !v.went || v.target == kNobody || r.visit_arrival.size() < 3 || r.visit_in_vain.size() < 4 ||
        r.visit_where.size() < 10) {
        return lines;
    }
    const PersonId head = house_head(v.target);
    const std::string their = los_de(head != kNobody ? said_name(head) : std::string("otra casa"));
    const auto fill = [&](std::string text) {
        put(text, "{los_de}", their);
        put(text, "{persona}", said_name(v.target));
        return tidy_commas(text);
    };
    if (v.state == promise_state::kKept) {
        const bool one = v.words == visit_words::kOne;
        const bool in_bed = copy_systems_.needs != nullptr && copy_systems_.needs->bedridden(v.target);
        lines.push_back(fill(one || v.host == v.target ? (in_bed ? r.visit_arrival[0] : r.visit_arrival[1]) : r.visit_arrival[2]));
        lines.back() = capital(lines.back());
        return lines;
    }
    if (v.state != promise_state::kInVain) return lines;
    if (v.words != visit_words::kOne && v.host == kNobody) {
        lines.push_back(capital(fill(r.visit_in_vain[2])));
        return lines;
    }
    const bool assembly_day = assembly_ != nullptr && assembly_->is_assembly_day(*copy_, castro_, copy_->days_elapsed());
    // The feast of today (the calendar of actividades.json), by its name.
    const AgendaData& ad = agenda_->data();
    const std::int32_t doy = copy_->date().day_of_year;
    std::string feast;
    for (const Feast& f : ad.feasts) {
        if (f.month != month_of(doy) || f.day != day_of_month(doy)) continue;
        static constexpr std::pair<std::string_view, std::string_view> kNames[] = {
            {"solsticio_de_invierno", "la fiesta del solsticio de invierno"}, {"solsticio_de_verano", "la fiesta del solsticio de verano"},
            {"fin_de_la_siega", "la fiesta del fin de la siega"},           {"fiesta_de_la_matanza", "la fiesta de la matanza"},
            {"primeros_pastos", "la fiesta de los primeros pastos"}};
        feast = "la fiesta";
        for (const auto& [id, name] : kNames) {
            if (f.id == id) feast = std::string(name);
        }
    }
    std::string where = r.visit_where[where_of(ad, copy_systems_.agenda->plan(v.target, agenda_code::kEvening), assembly_day, !feast.empty())];
    put(where, "{fiesta}", feast.empty() ? std::string("la fiesta") : feast);
    std::string line = v.host != kNobody ? r.visit_in_vain[1] : r.visit_in_vain[0];
    put(line, "{donde}", where);
    lines.push_back(capital(fill(line)));
    if (v.host == kNobody) lines.push_back(fill(r.visit_in_vain[3]));
    return lines;
}

// P1049: the thanks of the visited (or of who receives her) that same evening; in a house in
// mourning (a death of it told within the last 14 days), Iria's own words.
std::string TextGame::visit_thanks_words(const LifeSystem::Approach& a) const {
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk) return {};
    const TalkRhythm& r = life->data().talk->rhythm;
    const LifeSystem::VisitDay& v = life->visit_today();
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + a.who;
    bool mourning = false;
    for (const LifeSystem::TalkFact& f : life->facts()) {
        mourning = mourning || (f.source == talk_source::kDeath && f.house != kNobody && house_head(f.house) == house_head(a.who));
    }
    std::string words;
    if (mourning && !r.mourning_thanks.empty()) {
        words = r.mourning_thanks[turn % r.mourning_thanks.size()];
    } else if (r.visit_thanks.size() >= 5) {
        const bool in_bed = a.who == v.target && copy_systems_.needs != nullptr && copy_systems_.needs->bedridden(a.who);
        LifeSystem::TalkLine probe;
        probe.who = a.who;
        const bool quiet = life->talk_holds(*copy_, talk_condition_code("callada"), probe);
        words = in_bed ? r.visit_thanks[3] : quiet ? r.visit_thanks[4] : r.visit_thanks[turn % 3];
    }
    if (words.empty()) return {};
    return name_of(a.who) + " te dice: «" + words + "»";
}

// --pruebas: «visita: cumplida / en balde (no estaba: …) / rota».
std::string TextGame::visit_state_words() const {
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr) return {};
    const LifeSystem::VisitDay& v = life->visit_today();
    if (v.day != copy_->days_elapsed() || v.target == kNobody) return {};
    std::string out = "[pruebas: visita a " + name_of(v.target) + ": ";
    switch (v.state) {
        case promise_state::kKept: out += "cumplida, recibe " + name_of(v.host); break;
        case promise_state::kInVain: {
            const SlotPlan* p = copy_systems_.agenda->plan(v.target, agenda_code::kEvening);
            out += "en balde (no estaba: " +
                   (p != nullptr && p->place < agenda_->data().places.size() ? agenda_->data().places[p->place].id : std::string("?")) + ")" +
                   (v.host != kNobody ? ", la recibe " + name_of(v.host) : std::string(", vuelve a casa"));
            break;
        }
        case promise_state::kBroken: out += "rota"; break;
        default: out += "anulada"; break;
    }
    return out + "]";
}

// P1051: the morning a hand promised in another house's work found no task she could do.
std::vector<std::string> TextGame::work_no_task_lines() const {
    std::vector<std::string> lines;
    const LifeSystem* life = copy_systems_.life;
    const ConstructionSystem* cs = copy_systems_.construction;
    if (copy_ == nullptr || life == nullptr || cs == nullptr || !life->data().talk || led_ == kNobody) return lines;
    const TalkRhythm& r = life->data().talk->rhythm;
    if (r.work_no_task.size() < 2 || r.work_why.size() < 4) return lines;
    const std::int64_t today = copy_->days_elapsed();
    for (const Event& e : copy_->events().between(today, today)) {
        if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_ || (e.value & 0xFF) != promise_kind::kWork ||
            ((e.value >> 8) & 0xFF) != promise_state::kInVain) {
            continue;
        }
        // P1164: in vain by her body goes with the dawn or the night (dawn_lines, show_night).
        const std::uint8_t vain = promise_vain_why(e.value);
        if (vain != 0 && vain != promise_vain::kWork && vain != promise_vain::kWorkDone && vain != promise_vain::kWorkMaterial) continue;
        const bool dawn = promise_vain_at_dawn(e.value);  // P1164: she did not go: no «Vuelves a lo tuyo»
        const auto with = static_cast<PersonId>(e.object);
        const PersonId head = house_head(with);
        // Q4-2 (P1226): the reason the core gave (done, short of a material, not worked today); a
        // promise of before without it, read from the works as before.
        std::uint8_t reason = vain;
        if (reason == 0) {
            const bool open = std::any_of(cs->works().begin(), cs->works().end(), [&](const ConstructionSystem::Work& w) {
                return w.owner != kNobody && w.closed_day < 0 && house_head(w.owner) == head;
            });
            reason = !open ? promise_vain::kWorkDone : life->work_short_material(*copy_, with) ? promise_vain::kWorkMaterial : promise_vain::kWork;
        }
        std::string why = r.work_why[3];
        if (reason == promise_vain::kWorkDone) {
            why = r.work_why[1];
        } else if (reason == promise_vain::kWorkMaterial) {
            why = r.work_why[0];
            const ConstructionData& cd = cs->data();
            const std::optional<std::uint8_t> m = life->work_short_material(*copy_, with);
            // Iria (§18.2): the name up to its explanation («barro», not «barro (xabre y …)»).
            std::string material = m && *m < cd.materials.size() ? lower(cd.materials[*m].name) : std::string("material");
            material = material.substr(0, material.find(" ("));
            put(why, "{material}", material);
        }
        std::string line = r.work_no_task[0];
        put(line, "{los_de}", los_de(head != kNobody ? said_name(head) : std::string("otra casa")));
        put(line, "{motivo_obra}", why);
        lines.push_back(tidy_commas(line));
        if (!dawn) lines.push_back(r.work_no_task[1]);
    }
    return lines;
}

// P1224: the task expected of her in `slot` today, before her decisions and her promises (the
// agenda's expected plan); kNone if it is no task (resting, meeting: P1147).
std::uint8_t TextGame::expected_task(std::size_t slot) const {
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || copy_systems_.agenda == nullptr || led_ == kNobody) return agenda_code::kNone;
    const SlotPlan* p = copy_systems_.agenda->expected(led_, slot);
    return p != nullptr && life->counts_as_task(p->activity) ? p->activity : agenda_code::kNone;
}

// P1166: at the start of the evening of a visit, before leaving: where she goes and how to stay.
std::vector<std::string> TextGame::visit_leaving_lines() const {
    std::vector<std::string> lines;
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk || led_ == kNobody) return lines;
    const LifeSystem::VisitDay& v = life->visit_today();
    if (v.day != copy_->days_elapsed() || v.target == kNobody) return lines;
    const TalkRhythm& r = life->data().talk->rhythm;
    const PersonId head = house_head(v.target);
    const std::string their = los_de(head != kNobody ? said_name(head) : std::string("otra casa"));
    if (r.visit_cut.size() < 2) {
        lines.push_back("(Se corta el tiempo: vas a casa de " + their + ".)");
        return lines;
    }
    std::string line = v.words == visit_words::kOne && head != v.target ? r.visit_cut[0] : r.visit_cut[1];
    put(line, "{los_de}", their);
    put(line, "{persona}", said_name(v.target));
    lines.push_back(tidy_commas(line));
    if (!r.visit_cut_hint.empty()) {
        // P1224 (Q4-16): what she would do at home is always the task expected of her in that slot
        // (expected_task, the same for the dawn and «dormir»); «descansar» only if that was resting.
        std::string hint = r.visit_cut_hint[0];
        const std::uint8_t task = expected_task(agenda_code::kEvening);
        const AgendaData& ad = agenda_->data();
        if (task != agenda_code::kNone && task < ad.activities.size()) {
            put(hint, "{orden}", typed_word(ad.activities[task].id, ad.activities[task].name));
        } else {
            put(hint, "hacer {orden}", "descansar");
        }
        lines.push_back(hint);
    }
    return lines;
}

// The night's line of a promise closed today (P952 and after): kept (the visit, another house's
// work, the rest), in vain after dawn (P1164) or a broken visit (P1167); empty if none.
std::string TextGame::promise_night_line(const Event& e) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || copy_ == nullptr) return {};
    const TalkRhythm& r = life->data().talk->rhythm;
    const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
    const auto kind = static_cast<std::uint8_t>(e.value & 0xFF);
    const auto with = static_cast<PersonId>(e.object);
    const LifeSystem::VisitDay& v = life->visit_today();
    const bool visit = kind == promise_kind::kVisit && v.day == e.day && v.target != kNobody;
    const PersonId target = visit ? v.target : with;
    const PersonId head = target != kNobody ? house_head(target) : kNobody;
    const std::string their = los_de(head != kNobody ? said_name(head) : std::string("otra casa"));
    std::string line;
    if (state == promise_state::kKept) {
        if (r.kept.empty()) return {};
        line = r.kept[(static_cast<std::size_t>(e.day) + e.object) % r.kept.size()];
        // P971: «lo que le dijiste» to who told her, if not the house it was with.
        const PersonId told = promise_told_of(e.value) != kNobody ? promise_told_of(e.value) : with;
        put(line, "{persona}", said_name(told));
        // Iria (§18.1-1): a visit kept says where she went («Has ido a ver a …, como dijiste.»).
        if (visit && r.visit_kept.size() >= 2 && (v.words == visit_words::kOne || head != kNobody)) {
            line = v.words == visit_words::kOne ? r.visit_kept[0] : r.visit_kept[1];
            put(line, "{persona}", said_name(v.target));
            put(line, "{los_de}", their);
        }
        // P1171: a hand in another house's work names that house.
        if (kind == promise_kind::kWork && !r.work_kept.empty() && head != kNobody && head != house_head(led_)) {
            line = r.work_kept[0];
            put(line, "{los_de}", their);
        }
    } else if (state == promise_state::kBroken && kind == promise_kind::kVisit && r.visit_broken.size() >= 2) {
        // P1167: the visit she did not make.
        const bool one = visit ? v.words == visit_words::kOne : true;
        line = one ? r.visit_broken[0] : r.visit_broken[1];
        put(line, "{persona}", said_name(target));
        put(line, "{los_de}", their);
    } else if (state == promise_state::kInVain && !promise_vain_at_dawn(e.value)) {
        // P1164: it went wrong after dawn (the work's in vain goes with work_no_task_lines).
        const std::uint8_t why = promise_vain_why(e.value);
        if (why == 0 || why > promise_vain::kWound || r.night_in_vain.size() < 2 || r.vain_why.size() < 3) return {};
        line = r.night_in_vain[kind == promise_kind::kMind ? 1 : 0];
        std::string where;
        switch (kind) {
            case promise_kind::kVisit:
                where = visit && v.words == visit_words::kOne ? "a ver a " + said_name(v.target)
                        : head != kNobody                     ? "a casa de " + their
                                                              : std::string("a otra casa");
                break;
            case promise_kind::kWork: where = "a la obra de " + their; break;
            case promise_kind::kReap: where = "a ayudar a segar a " + their; break;
            case promise_kind::kLoad: where = "a por una carga del montón para " + their; break;
            case promise_kind::kWood: where = "a llevar leña a " + their; break;
            default: where = "donde dijiste"; break;
        }
        put(line, "{a_donde}", where);
        put(line, "{nino}", "la criatura de " + their);
        put(line, "{motivo_balde}", r.vain_why[why - 1U]);
    }
    return tidy_commas(line);
}

// P1175: the visit that comes to her house: who, from which house and why, and their company line.
std::vector<std::string> TextGame::visitor_lines() const {
    std::vector<std::string> lines;
    const LifeSystem* life = copy_systems_.life;
    if (copy_ == nullptr || life == nullptr || !life->data().talk || led_ == kNobody) return lines;
    const LifeSystem::Visitor& v = life->visitor_today();
    if (v.day != copy_->days_elapsed() || v.who == kNobody || v.why == 0 || v.why > visitor_why::kLast) return lines;
    const TalkRhythm& r = life->data().talk->rhythm;
    // P1207: the convalescence is said as the bed («a ver a {persona}», the words for the ill).
    const std::uint8_t why = v.why == visitor_why::kConvalescence ? visitor_why::kBed : v.why;
    const bool you = v.about == led_;  // she is the one in bed: «a verte», and only the words not about a third
    const PersonId head = house_head(v.who);
    const std::string house = head != kNobody && head != v.who ? "casa de " + said_name(head) : std::string("su casa");
    // P1207 (Iria, 20-12-2026): to her in bed, her own words (drawn): the text no longer conjugates «a verte».
    const bool own_words = you && why == visitor_why::kBed && !r.visitor_you_arrival.empty();
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + v.who;
    if (r.visitor_arrival.size() == 3 || own_words) {
        std::string line = own_words ? r.visitor_you_arrival[turn % r.visitor_you_arrival.size()] : r.visitor_arrival[why - 1U];
        put(line, "{persona}", said_name(v.who));
        if (head == v.who || head == kNobody) put(line, ", de {casa},", "");  // who heads it: «Viene Camalus, a …»
        put(line, "{casa}", house);
        put(line, "{otra_persona}", said_name(v.about));
        lines.push_back(tidy_commas(line));
    }
    const std::vector<std::string>& all = you && why == visitor_why::kBed && !r.visitor_you_ill.empty() ? r.visitor_you_ill
                                          : why == visitor_why::kBed                                   ? r.visitor_ill
                                          : why == visitor_why::kBirth                                 ? r.visitor_birth
                                                                                                       : r.visitor_mourning;
    std::vector<std::string> words;
    for (const std::string& w : all) {
        // To her face, nothing that speaks of the ill in the third person («¿Cómo sigue…?», «Que se ponga…»).
        if (!you || (w.find("{otra_persona}") == std::string::npos && w.find("se ponga") == std::string::npos)) words.push_back(w);
    }
    if (!words.empty()) {
        std::string w = words[turn % words.size()];
        put(w, "{otra_persona}", said_name(v.about));
        lines.push_back(tidy_commas(name_of(v.who) + ": «" + w + "»"));
    }
    return lines;
}

// P972: the three answers to the request for food (the third, to say nothing).
std::string TextGame::food_answers_words() const {
    if (food_answer(0).empty()) return {};
    return "  1 " + food_answer(0) + "  2 " + food_answer(1) + "  3 " + food_answer(2) + "   (responder comida <1-3>)";
}

std::string TextGame::food_answer(std::size_t answer) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || life->data().talk->rhythm.food_answers.size() < 2 || answer > 2) return {};
    return answer < 2 ? life->data().talk->rhythm.food_answers[answer] : std::string("(No dices nada.)");
}

bool TextGame::food_answer_command(std::size_t answer, std::ostream& out) {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !vida() || copy_ == nullptr) {
        out << "Solo en Una vida.\n";
        return true;
    }
    const LifeSystem::Approach* asked = nullptr;
    for (const LifeSystem::Approach& a : life->today()) {
        if (a.motive == approach_code::kFood && a.slot <= slot_) asked = &a;
    }
    if (asked == nullptr || life->today_day() != copy_->days_elapsed()) {
        out << "Nadie te ha pedido comida hoy.\n";
        return true;
    }
    const PersonId who = asked->who;
    if (answered(0, 1)) {
        out << "Ya le has contestado.\n";  // B1 (calidad 0082 d)
        return true;
    }
    OrderRequest r;
    r.day = world_.days_elapsed() + 1;
    r.kind = order_kind::kTalkAnswer;
    r.target = led_;
    r.params = {0, static_cast<std::int64_t>(answer + 1), 1, 0};
    if (!decide(r, out)) return true;
    const TalkRhythm* rhythm = life->data().talk ? &life->data().talk->rhythm : nullptr;
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + who;
    if (answer < 2 && rhythm != nullptr && rhythm->food_answers.size() >= 2) {
        out << "Le dices: «" << rhythm->food_answers[answer] << "»\n";
    } else {
        out << "(No dices nada.)\n";
    }
    if (rhythm != nullptr) {
        const std::vector<std::string>& replies = rhythm->food_replies[std::min<std::size_t>(answer, 2)];
        // To the silence, one time in three nothing: they go.
        const bool goes = answer == 2 && turn % 3 == 0;
        if (!replies.empty() && !goes) out << tidy_commas(said_name(who) + ":") << " «" << replies[turn % replies.size()] << "»\n";
        if (goes) out << tidy_commas(said_name(who)) << " se va.\n";
    }
    return true;
}

}  // namespace galsim::text
