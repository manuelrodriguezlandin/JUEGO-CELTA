// The mourning of a house in Una vida (demo-unreal.md §17.8, P1589-P1594; the words of
// Iria, ADR 0026 «Frases del duelo tras la QA 5» and §17.9): the death of her own told at
// dawn, the morning of the rite, the gathering at the door, the eve and the night she did
// not go, and `casa`. All read the lived copy (the day being lived) when there is one.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/death_causes.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

// «tu pequeña» only under about 7 years (Iria, §17.9).
constexpr std::int64_t kLittleAge = 7;

}  // namespace

bool TextGame::own_kin(PersonId dead) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::span<const Person> all = w.people().all();
    if (led_ == kNobody || dead == kNobody || dead > all.size() || led_ > all.size() || dead == led_) return false;
    const Person& d = all[dead - 1];
    const Person& me = all[led_ - 1];
    if (d.mother == led_ || d.father == led_ || me.mother == dead || me.father == dead) return true;
    if ((d.mother != kNobody && d.mother == me.mother) || (d.father != kNobody && d.father == me.father)) return true;
    if (demography_ != nullptr) {
        const std::span<const PersonId> partners = demography_->partners_of(led_);
        if (std::find(partners.begin(), partners.end(), dead) != partners.end()) return true;
    }
    // Of her house: she mourns him (the agenda's mourning of the house of the death).
    const AgendaSystem* agenda = copy_ != nullptr ? copy_systems_.agenda : agenda_;
    if (agenda != nullptr) {
        for (const AgendaSystem::Mourner& m : agenda->mourners()) {
            if (m.person == led_ && m.dead == dead) return true;
        }
    }
    return false;
}

std::string TextGame::mourned_name(PersonId dead) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::span<const Person> all = w.people().all();
    if (dead == kNobody || dead > all.size()) return {};
    const Person& d = all[dead - 1];
    const std::int64_t age = People::age_years(d, d.is_dead() ? d.death_day : w.days_elapsed());
    if (led_ != kNobody && (d.mother == led_ || d.father == led_) && age < kLittleAge) {
        return d.sex == Sex::Female ? "tu pequeña" : "tu pequeño";
    }
    if (own_kin(dead)) return plain_name(dead);  // P1594: her own, never with the number
    const std::int64_t days_old = (d.is_dead() ? d.death_day : w.days_elapsed()) - d.birth_day;
    if (agenda_ != nullptr && days_old < agenda_->data().params.nursing_days && d.mother != kNobody) {
        return "la criatura de " + name_of(d.mother);
    }
    return name_of(dead);
}

bool TextGame::death_told_at_dawn(const Event& e) const {
    // The deaths of the demography come at the start of the day (the night or the dawn);
    // only the hunger kills during the day (the food). P1589: of hers, told at dawn.
    const World& w = copy_ != nullptr ? *copy_ : world_;
    if (!vida() || e.kind != event_kind::kDeath || e.day != w.days_elapsed() || e.value == death_cause::kHunger) return false;
    // P1628 (Roi): of another castro it is not known at dawn (the night says it, far_kin_death_line).
    const std::span<const Person> all = w.people().all();
    if (led_ == kNobody || e.subject < 1 || e.subject > all.size() || all[e.subject - 1].home != all[led_ - 1].home) return false;
    return own_kin(static_cast<PersonId>(e.subject));
}

// P1628 (Roi; Iria's words, claude/iria-frases-28): a first-degree kin of hers who lived in another castro died
// today: «Ha venido alguien de Alto do Castro: ha muerto tu madre, Fulana.» (empty: not so).
std::string TextGame::far_kin_death_line(const Event& e) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const std::span<const Person> all = w.people().all();
    if (!vida() || led_ == kNobody || e.kind != event_kind::kDeath || e.subject < 1 || e.subject > all.size()) return {};
    const auto dead = static_cast<PersonId>(e.subject);
    const Person& d = all[dead - 1];
    const Person& me = all[led_ - 1];
    if (dead == led_ || d.home == me.home) return {};
    const bool female = d.sex == Sex::Female;
    std::string who;
    if (me.mother == dead) {
        who = "tu madre";
    } else if (me.father == dead) {
        who = "tu padre";
    } else if (d.mother == led_ || d.father == led_) {
        who = female ? "tu hija" : "tu hijo";
    } else if ((d.mother != kNobody && d.mother == me.mother) || (d.father != kNobody && d.father == me.father)) {
        who = female ? "tu hermana" : "tu hermano";
    } else if (demography_ != nullptr && demography_->partner_of(led_) == dead) {
        who = female ? "tu mujer" : "tu marido";  // Iria (P1628): never «tu pareja»
    } else {
        return {};
    }
    // Iria (P1628): a child under 7, without the name («ha muerto tu pequeña»).
    const std::string little = mourned_name(dead);
    if (little.rfind("tu pequeñ", 0) == 0) return "Ha venido alguien de " + settlement_name(d.home) + ": ha muerto " + little + ".";
    return "Ha venido alguien de " + settlement_name(d.home) + ": ha muerto " + who + ", " + plain_name(dead) + ".";
}

std::vector<std::string> TextGame::dawn_death_lines() const {
    std::vector<std::string> lines;
    if (!vida() || copy_ == nullptr || led_ == kNobody) return lines;
    const World& w = *copy_;
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
        if (!death_told_at_dawn(e)) continue;
        const Person& d = w.people().all()[e.subject - 1];
        // Iria (§17.9): how, in plain words, with the told cause (ADR 0030); never a medical word.
        // [→ IRIA] the variants other than the fever's.
        std::string how = "se durmió y ya no despertó";
        if (e.value == death_cause::kBackground && causes_) {
            const DeathCause* cause = causes_->told_cause(w, d);
            if (cause != nullptr && cause->id == "fiebres") how = "tuvo fiebre por la noche y ya no despertó";
            if (cause != nullptr && (cause->id == "diarreas" || cause->id == "pecho")) how = "se quedó sin fuerzas por la noche y ya no despertó";
        } else if (e.value == death_cause::kRespiratory) {
            how = "se quedó sin fuerzas por la noche y ya no despertó";
        } else if (e.value == death_cause::kChildbirth) {
            how = "no salió del parto";
        } else if (e.value == death_cause::kViolence) {
            how = "no pasó la noche con sus heridas";
        }
        std::string who = mourned_name(static_cast<PersonId>(e.subject));
        if (!who.empty() && who[0] >= 'a' && who[0] <= 'z') who[0] = static_cast<char>(who[0] - 'a' + 'A');
        if (who.rfind("tu ", 0) == 0) who[0] = 'T';
        lines.push_back(who + " " + how + ".");
    }
    return lines;
}

std::string TextGame::dawn_death_cut() {
    if (!vida() || led_ == kNobody || !rebuild_copy()) return {};
    for (const TimeCut& c : cuts_in(0)) {
        if (c.slot != 0 || c.kind != cut_code::kHouse || (c.detail != cut_house::kDeath && c.detail != cut_house::kKinDeath)) continue;
        for (const Event& e : copy_->events().between(copy_->days_elapsed(), copy_->days_elapsed())) {
            if (e.kind == event_kind::kDeath && e.subject == c.who && death_told_at_dawn(e)) return cut_words(c);
        }
    }
    return {};
}

std::string TextGame::rite_dawn_line() const {
    if (!vida() || copy_ == nullptr || led_ == kNobody || copy_systems_.agenda == nullptr) return {};
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const std::int64_t today = copy_->days_elapsed();
    const AgendaSystem::Mourner* m = agenda.mourning(led_, today);
    if (m == nullptr || m->first != today) return {};
    const SlotPlan* morning = agenda.expected(led_, agenda_code::kMorning);
    if (morning == nullptr) morning = agenda.plan(led_, agenda_code::kMorning);
    const AgendaData& data = agenda.data();
    const bool goes = morning != nullptr && data.activities[morning->activity].id == "duelo" && data.places[morning->place].id == "fuera";
    const std::string who = mourned_name(m->dead);
    return goes ? "Hoy los tuyos salen del castro con la primera luz, por " + who + "."
                : "Los tuyos sacan a " + who + " del castro. Tú te quedas en casa.";
}

std::vector<std::string> TextGame::mourning_night_lines() const {
    std::vector<std::string> lines;
    if (!vida() || copy_ == nullptr || led_ == kNobody || copy_systems_.agenda == nullptr) return lines;
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const std::int64_t today = copy_->days_elapsed();
    const AgendaData& data = agenda.data();
    const auto rite = [&](const SlotPlan* p) {
        return p != nullptr && data.activities[p->activity].id == "duelo" && data.places[p->place].id == "fuera";
    };
    // P1590: she worked the morning of the rite instead of going: someone of hers noticed.
    if (const AgendaSystem::Mourner* m = agenda.mourning(led_, today); m != nullptr && m->first == today) {
        if (rite(agenda.expected(led_, agenda_code::kMorning)) && !rite(agenda.plan(led_, agenda_code::kMorning))) {
            lines.emplace_back("Nadie te ha dicho nada, pero te han echado en falta.");
        }
        // P1626 (Roi's ask): who of hers stayed with the children of the house that morning,
        // because nobody of another house could mind them. [→ IRIA] Antía's words.
        for (const AgendaSystem::Mourner& o : agenda.mourners()) {
            if (o.person == led_ || o.dead != m->dead || o.first != today || rite(agenda.plan(o.person, agenda_code::kMorning))) continue;
            std::vector<PersonId> minded;
            for (const PersonId c : copy_->people().living()) {
                if (agenda.minder_of(c, agenda_code::kMorning) == o.person && agenda.household_of(c) == agenda.household_of(o.person)) {
                    minded.push_back(c);
                }
            }
            if (minded.empty()) continue;
            lines.push_back(plain_name(o.person) + " se quedó en casa con " +
                            (minded.size() == 1 ? plain_name(minded.front()) : std::string("los pequeños")) + ".");
        }
    }
    // The eve of the rite.
    for (const AgendaSystem::Mourner& m : agenda.mourners()) {
        // Iria (26-12): «sacará a», never «sale con» (as if alive).
        if (m.person == led_ && m.first == today + 1) {
            lines.push_back("Mañana, con la primera luz, la casa sacará a " + mourned_name(m.dead) + " del castro.");
        }
    }
    return lines;
}

std::string TextGame::own_mourning_line() const {
    if (!vida() || led_ == kNobody) return {};
    const AgendaSystem* agenda = copy_ != nullptr ? copy_systems_.agenda : agenda_;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    if (agenda == nullptr) return {};
    const AgendaSystem::Mourner* m = agenda->mourning(led_, w.days_elapsed());
    if (m == nullptr) return {};
    return "En tu casa guardáis duelo por " + mourned_name(m->dead) + " " + mourning_until_words(m->last) + ".";
}

// The cut of a death in her house (Iria, 26-12): «ha muerto tu pequeña», or «ha muerto {X}, de tu casa».
std::string TextGame::own_death_cut_words(PersonId dead) const {
    const std::string who = mourned_name(dead);
    return who.rfind("tu ", 0) == 0 ? "ha muerto " + who : "ha muerto " + who + ", de tu casa";
}

std::string TextGame::wake_scene_line(bool night) const {
    if (!vida() || copy_ == nullptr || led_ == kNobody || copy_systems_.agenda == nullptr) return {};
    if (!night && slot_ != agenda_code::kEvening) return {};
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const World& w = *copy_;
    // At the door of another house in mourning.
    if (const PersonId door = agenda.wake_of(led_); door != kNobody && !night) {
        const AgendaSystem::MourningHouse* mh = agenda.house_mourning(door);
        return "Estás ante la casa de " + said_name(house_head(door)) + ", con los demás" +
               (mh != nullptr ? ", por " + mourned_name(mh->dead) : std::string());
    }
    // The people at her own door, the first evening.
    const PersonId mine = agenda.household_of(led_);
    const AgendaSystem::MourningHouse* mh = agenda.house_mourning(mine);
    if (mh == nullptr || mh->first != w.days_elapsed()) return {};
    std::vector<PersonId> came;
    for (const PersonId id : w.people().living()) {
        const SlotPlan* p = agenda.plan(id, agenda_code::kEvening);
        if (agenda.wake_of(id) == mine && p != nullptr && agenda.data().activities[p->activity].id == "reunirse") came.push_back(id);
    }
    if (came.empty()) return {};
    std::string names;
    const std::size_t shown = std::min<std::size_t>(came.size(), 2);
    for (std::size_t i = 0; i < shown; ++i) names += (i == 0 ? "" : came.size() == 2 ? " y " : ", ") + name_of(came[i]);
    static const char* const kMore[] = {"", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};
    if (came.size() > 2) {
        const std::size_t more = came.size() - 2;
        names += " y " + (more < std::size(kMore) ? std::string(kMore[more]) : std::to_string(more)) + " más";
    }
    const std::string dead = mourned_name(mh->dead);
    // D1 (QA of Uxía): the night says it if the evening was not seen. [→ IRIA]
    if (night) {
        return came.size() == 1 ? "Ante vuestra puerta estuvo " + names + ": vino por " + dead + "."
                                : "Ante vuestra puerta estuvieron " + names + ": vinieron por " + dead + ".";
    }
    return came.size() == 1 ? "Ante vuestra puerta está " + names + ": ha venido por " + dead
                            : "Ante vuestra puerta están " + names + ": han venido por " + dead;
}

}  // namespace galsim::text
