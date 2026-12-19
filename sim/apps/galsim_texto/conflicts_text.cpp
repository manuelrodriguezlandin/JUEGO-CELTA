// The conflicts of the thefts in the text prototype (ADR 0063 §11.4, P718):
// one line in the parte when a conflict opens and one when it closes, with
// Iria's phrases (18-12-2026), and the «cuentas» block of --pruebas with the
// exact numbers. The neighbours stay off in the normal text until stage 4
// (P684): this is seen with --vecinos --pruebas. The causes inside (3b, ADR
// 0063 §12.5, P722) are on in the normal text: Iria's phrases of §12.5.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using Heads = std::array<std::int32_t, food_code::kSpecies>;

constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};
constexpr const char* kMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr bool kFeminine[food_code::kSpecies] = {true, true, true, false};

// Numbers in words, with the gender of what they count (2-12; digits above).
std::string number_word(std::int32_t n, bool feminine) {
    static constexpr const char* kWords[] = {"cero", "", "dos", "tres", "cuatro", "cinco", "seis",
                                             "siete", "ocho", "nueve", "diez", "once", "doce"};
    if (n == 1) return feminine ? "una" : "uno";
    if (n >= 0 && n <= 12) return kWords[n];
    return std::to_string(n);
}

std::string join(const std::vector<std::string>& parts) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " y " : ", ") + parts[i];
    return out;
}

// {lo}: "la vaca", "las dos vacas", "las dos vacas y las tres ovejas".
std::string the_heads(const Heads& heads) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::int32_t n = heads[k];
        if (n <= 0) continue;
        const std::string article = kFeminine[k] ? (n == 1 ? "la" : "las") : (n == 1 ? "el" : "los");
        parts.push_back(n == 1 ? article + " " + kOne[k] : article + " " + number_word(n, kFeminine[k]) + " " + kMany[k]);
    }
    return join(parts);
}

// {menor}, {pago}: "una oveja", "dos ovejas y una cabra".
std::string some_heads(const Heads& heads) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::int32_t n = heads[k];
        if (n > 0) parts.push_back(number_word(n, kFeminine[k]) + " " + (n == 1 ? kOne[k] : kMany[k]));
    }
    return join(parts);
}

std::int32_t count(const Heads& heads) {
    std::int32_t n = 0;
    for (const std::int32_t h : heads) n += h;
    return n;
}

bool all_feminine(const Heads& heads) {
    for (std::size_t k = 0; k < heads.size(); ++k) {
        if (heads[k] > 0 && !kFeminine[k]) return false;
    }
    return true;
}

// "de" and "a" before «el castro viejo»: «del castro viejo», «al castro viejo».
std::string de(const std::string& who) { return who.starts_with("el ") ? "del " + who.substr(3) : "de " + who; }
std::string to(const std::string& who) { return who.starts_with("el ") ? "al " + who.substr(3) : "a " + who; }

// The people of a place named in the singular, so the plural verbs agree:
// «el castro viejo» -> «los del castro viejo» (Iria, 18-12-2026).
std::string people(const std::string& who) { return who.starts_with("los ") ? who : "los " + de(who); }

std::string capital(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}

// A neighbour in the parte (QA 1 of 3b, C11; Iria §18.4.1): Alto do Castro by
// its name, not «el castro viejo», which stays in the people's mouths.
std::string told_speech(const NeighbourData& data, std::uint8_t n) {
    if (n >= data.neighbours.size()) return "los de fuera";
    if (kNeighbourIds[n] == "alto_do_castro") return "Alto do Castro";
    if (kNeighbourIds[n] == "xinzo") return "los de más allá de Alto do Castro";
    return data.neighbours[n].speech;
}

}  // namespace

// {casa} of a house of ours (QA 1 of 3b, C2 and C6): «la casa de» + who heads
// it today as the assembly says, with the number when the name repeats in the
// castro; «tu casa» in Una vida (ADR 0063 §12.5).
std::string TextGame::conflict_house(PersonId house) const {
    if (vida() && agenda_ != nullptr && life_->led() != kNobody && house != kNobody) {
        const PersonId mine = agenda_->household_of(life_->led());
        if (house == mine || (mine != kNobody && agenda_->household_of(house) == mine)) return "tu casa";
    }
    const PersonId head = house_head(house);
    return "la casa de " + unique_name(head != kNobody ? head : house);
}

// {lo} of «apartar» and of what is left after a fight (P807; Iria §18.4.5).
std::string TextGame::conflict_matter(const Conflict& c) const {
    using namespace conflict_code;
    switch (c.cause) {
        case kCauseStrayCattle: return "lo del ganado";
        case kCauseBorders: {
            std::string sitio = "el sitio";
            if (zones_ != nullptr && c.site < zones_->data().sites.size()) sitio = zones_->data().sites[c.site].name;
            return "lo de la linde " + de(sitio);
        }
        case kCauseWork: return "lo de los días que no dio";
        case kCauseInsults:
            if (c.who == kNobody || c.whom == kNobody) return "lo que se dijeron en la pelea";
            return "lo que se dijo en " + feast_name(c.site);
        case kCauseInheritance: return c.who != kNobody ? "lo del ganado de " + unique_name(c.who) : "lo del ganado del difunto";
        case kCauseTrespass: return "lo de la leña";
        default: return "aquello";
    }
}

std::string TextGame::conflict_event_line(const Event& e, const ConflictSystem* from, const World* lived) const {
    const ConflictSystem* source = from != nullptr ? from : conflicts_;
    if (source == nullptr || neighbours_ == nullptr || !source->enabled()) return {};
    const std::uint32_t id = e.kind == event_kind::kNeighbourMediation || e.kind == event_kind::kConflictOpened ||
                                     e.kind == event_kind::kConflictClosed
                                 ? conflict_value::id_of(e.value)
                                 : 0;
    const NeighbourData& nd = neighbours_->neighbours();
    const auto speech = [&](std::uint8_t n) { return told_speech(nd, n); };
    if (e.kind == event_kind::kSetAside) {
        // The start is the line of the outcome; this is the way back.
        if (e.value != 0 || e.subject < 1) return {};
        return capital(conflict_house(static_cast<PersonId>(e.subject))) + " vuelve a contar para todos.";
    }
    if (e.kind == event_kind::kLeaveWarning) return warning_line(e, *source, lived != nullptr ? *lived : world_);
    const Conflict* c = source->get(id);
    if (c == nullptr) return {};
    if (c->cause != conflict_code::kCauseTheft && c->cause != conflict_code::kCauseRevenge) {
        return inside_conflict_line(e, *c, *source, lived != nullptr ? *lived : world_);
    }
    const std::string fuera = people(speech(c->neighbour));
    // {casa}: «la casa de» + who heads it today (its own name if it is gone).
    std::string casa;
    if (c->house != kNobody) casa = conflict_house(c->house);
    // What was stolen: this conflict's, or, for a revenge, the theft it comes from.
    Heads stolen = c->stolen();
    if (c->cause == conflict_code::kCauseRevenge && c->parent != 0) {
        if (const Conflict* origin = conflicts_->get(c->parent); origin != nullptr) stolen = origin->stolen();
    }
    const std::string lo = the_heads(stolen);
    const std::int32_t n = count(stolen);
    if (c->house == kNobody) {
        // Between neighbours: only the news when it opens (no house names).
        if (e.kind != event_kind::kConflictOpened || c->cause != conflict_code::kCauseTheft) return {};
        return "Dicen que " + fuera + " se llevaron ganado " + de(speech(c->complainant)) + ".";
    }
    if (e.kind == event_kind::kNeighbourMediation) {
        return capital(people(speech(static_cast<std::uint8_t>(e.object)))) + " se ofrecen a hablar entre " + casa + " y " + fuera + ".";
    }
    if (c->cause == conflict_code::kCauseTheft) {
        if (e.kind == event_kind::kConflictOpened) return capital(casa) + " reclama " + to(fuera) + " " + lo + " que se llevaron.";
        const std::string back = n == 1 ? "no ha vuelto" : "no han vuelto";
        switch (conflict_value::outcome_of(e.value)) {
            case conflict_code::kFadeAway: return "Lo de " + lo + " de " + casa + " se queda así: " + back + ".";
            case conflict_code::kAgreement:
                return capital(fuera) + " devolvieron a " + casa + " " + lo + "; lo hablaron los parientes.";
            case conflict_code::kCompensation: {
                std::string line = capital(fuera) + " devolvieron " + lo + " a " + casa + " y dieron " + some_heads(c->offence) +
                                   " por la ofensa";
                if (c->mediator != conflict_value::kNoNeighbour) line += ", con " + people(speech(c->mediator)) + " de por medio";
                return line + ".";
            }
            case conflict_code::kOath:
                return capital(fuera) + " juraron que no fueron ellos; " + lo + " " + back + ".";
            case conflict_code::kFight: {
                const std::string them = all_feminine(stolen) ? "ellas" : "ellos";
                if (n == 1) {
                    return "Los de " + casa + " y sus parientes fueron a por " + (all_feminine(stolen) ? "ella" : "él") +
                           " y " + (all_feminine(stolen) ? "la" : "lo") + " trajeron. " + capital(fuera) + " no lo olvidarán.";
                }
                return "Los de " + casa + " y sus parientes fueron a por " + them + " y trajeron " +
                       number_word(count(c->returned), all_feminine(stolen)) + " de " + number_word(n, all_feminine(stolen)) +
                       ". " + capital(fuera) + " no lo olvidarán.";
            }
            case conflict_code::kBreak: return "Con " + fuera + " ya no hay trato: no devolvieron " + lo + ".";
            default: return {};
        }
    }
    // A revenge against a house of ours.
    const std::string blows = "por los golpes de cuando fueron a por " + lo;
    if (e.kind == event_kind::kConflictOpened) return capital(fuera) + " reclaman a " + casa + " " + blows + ".";
    switch (conflict_value::outcome_of(e.value)) {
        case conflict_code::kCompensation: {
            // P750: two small heads, never a cow; the people pay, not the house (Iria's style).
            if (count(c->paid) == 0) return "Los de " + casa + " no tenían con qué pagar " + to(fuera) + " " + blows + ".";
            return "Los de " + casa + " dieron " + some_heads(c->paid) + " " + to(fuera) + " " + blows +
                   (c->missing > 0 ? "; no tenían con qué pagarlo todo." : ".");
        }
        // Antía's lines, reviewed by Iria (18-12-2026).
        case conflict_code::kFadeAway: return "Lo de los golpes con " + fuera + " se queda así.";
        case conflict_code::kAgreement: return capital(casa) + " y " + fuera + " hablaron lo de los golpes; queda arreglado.";
        case conflict_code::kOath: return "Los de " + casa + " juraron ante " + fuera + " que no hubo más golpes de la cuenta.";
        case conflict_code::kFight:
            return capital(fuera) + " no se dan por pagados de los golpes: vendrán a por ganado.";
        case conflict_code::kBreak: return "Con " + fuera + " ya no hay trato desde lo de los golpes.";
        default: return {};
    }
}

std::string TextGame::inside_conflict_line(const Event& e, const Conflict& c, const ConflictSystem& source,
                                           const World& lived) const {
    using namespace conflict_code;
    const auto house_name = [&](PersonId house) { return conflict_house(house); };
    // Scale A: {casa} complains about {casa2}. Scale B inside: {fuera} about {casa2}.
    const bool a = c.inside();
    const std::string casa = a ? house_name(c.house) : std::string{};
    const std::string casa2 = house_name(a ? c.accused : c.house);
    const std::string fuera = a ? std::string{} : people(told_speech(neighbours_->neighbours(), c.neighbour));
    const std::string them = a ? casa : fuera;  // the one who complains
    std::string sitio = "el sitio";
    if (zones_ != nullptr && c.site < zones_->data().sites.size()) sitio = zones_->data().sites[c.site].name;
    const auto pay = [&]() {
        if (count(c.paid) > 0) return some_heads(c.paid);
        const ConflictParams& p = conflicts_->data().params;
        const std::int32_t days = c.weight <= 1 ? p.light_gift_days : p.compensation_2_days;
        return std::string("comida para ") + (days == 1 ? std::string("un día") : number_word(days, false) + " días");
    };
    if (e.kind == event_kind::kConflictOpened) {
        // With the number when the name repeats in the castro (C6).
        const std::string person = c.who != kNobody ? unique_name(c.who) : std::string("alguien");
        switch (c.cause) {
            case kCauseStrayCattle:
                return capital(them) + (a ? " se queja a " : " se quejan a ") + casa2 + ": el ganado que llevaba " + person +
                       " se les metió en el sembrado.";
            case kCauseBorders:
                if (!a) return capital(fuera) + " dicen que tienen tanta parte como nosotros en " + sitio + ".";
                return capital(casa) + " y " + casa2 + " discuten por la linde de sus campos " + de(sitio) + ".";
            case kCauseWork: return capital(casa) + " se queja de que " + casa2 + " no ha dado sus días esta estación.";
            case kCauseInsults: {
                if (c.who == kNobody || c.whom == kNobody) {
                    return capital(casa) + " no deja pasar lo que le dijeron los de " + casa2 + ".";
                }
                // C9 (Iria §18.4.2): who offends heads {casa2}, or has its name.
                const PersonId head = house_head(c.accused);
                const bool heads = head == c.who || (head != kNobody && plain_name(head) == plain_name(c.who));
                // Iria §18.7.3: in Una vida, «tú» when the led person offends or is offended.
                const PersonId led = vida() ? life_->led() : kNobody;
                if (led != kNobody && c.who == led) {
                    return "En " + feast_name(c.site) + ", ofendiste a " + unique_name(c.whom) + "; " + casa +
                           " no lo deja pasar.";
                }
                if (led != kNobody && c.whom == led) {
                    return "En " + feast_name(c.site) + ", " + unique_name(c.who) +
                           (heads ? std::string() : ", " + de(casa2) + ",") + " te ofendió; tu casa no lo deja pasar.";
                }
                if (heads) {
                    return "En " + feast_name(c.site) + ", " + unique_name(c.who) + " ofendió a " + unique_name(c.whom) + "; " +
                           casa + " no lo deja pasar.";
                }
                return "En " + feast_name(c.site) + ", " + unique_name(c.who) + ", " + de(casa2) + ", ofendió a " +
                       unique_name(c.whom) + "; " + casa + " no lo deja pasar.";
            }
            case kCauseInheritance:
                // The core always names the dead (c.who); only a hand-edited
                // save could leave it empty: never «de alguien» (Iria).
                return capital(casa) + " dice que del ganado " + (c.who != kNobody ? "de " + person : std::string("del difunto")) + " también le toca una parte, y se lo ha quedado " +
                       casa2 + ".";
            case kCauseTrespass:
                if (!a) return capital(fuera) + " se quejan de que " + casa2 + " saca " + de(sitio) + " más de lo que le toca.";
                return capital(casa) + " se queja de que " + casa2 + " quema más leña de la que trae.";
            default: return {};
        }
    }
    if (e.kind != event_kind::kConflictClosed) return {};
    const std::uint8_t outcome = conflict_value::outcome_of(e.value);
    if (!a) {
        // Scale B inside (only with the neighbours, --vecinos until stage 4): Antía's lines, for Iria.
        switch (outcome) {
            case kFadeAway: return "Lo de " + casa2 + " con " + fuera + " se ha quedado en nada.";
            case kAgreement: return capital(casa2) + " y " + fuera + " lo arreglaron, con parientes de por medio.";
            case kCompensation:
                if (c.cause == kCauseBorders) {
                    return capital(casa2) + " y " + fuera + " volvieron a marcar con piedras la linde " + de(sitio) +
                           ", con los mayores delante.";
                }
                return capital(casa2) + " dio " + pay() + " " + to(fuera) + ", y quedaron en paz.";
            case kOath: return "Los de " + casa2 + " juraron ante " + fuera + " que no fue así.";
            case kFight: return "Lo de " + casa2 + " con " + fuera + " acabó a golpes; los separaron los parientes.";
            case kBreak:
                // «lo del collado» only when the quarrel was about a place; else, the house (Iria, 18-12).
                if ((c.cause == kCauseBorders || c.cause == kCauseTrespass) && sitio != "el sitio") {
                    return "Con " + fuera + " ya no hay trato desde lo " + de(sitio) + ".";
                }
                return "Con " + fuera + " ya no hay trato desde lo " + de(casa2) + ".";
            default: return {};
        }
    }
    // An insult born of a fight (P727): the conflict of the fight is its parent.
    const Conflict* parent = c.parent != 0 ? source.get(c.parent) : nullptr;
    const bool after_fight = c.cause == kCauseInsults && parent != nullptr && parent->outcome == kFight;
    switch (outcome) {
        case kFadeAway:
            // P802 and C10 (Iria §18.4.3).
            if (c.quelled && after_fight) {
                return capital(casa) + " y " + casa2 + " dejaron estar lo que se dijeron en la pelea: nadie quiere más golpes.";
            }
            if (c.quelled) {
                return capital(casa) + " y " + casa2 + " dejaron estar " + conflict_matter(c) +
                       ": después de la pelea, nadie quiere más golpes.";
            }
            if (after_fight) return "Lo que se dijeron " + casa + " y " + casa2 + " en la pelea se ha quedado en nada.";
            return "Lo de " + casa + " y " + casa2 + " se ha quedado en nada.";
        case kAgreement: {
            std::string line = capital(casa) + " y " + casa2 + " lo arreglaron entre ellas, con parientes de las dos";
            if (c.cause == kCauseInheritance && count(c.paid) > 0) line += "; " + casa2 + " le dio " + some_heads(c.paid);
            return line + ".";
        }
        case kCompensation:
            if (c.cause == kCauseBorders) {
                return capital(casa) + " y " + casa2 + " volvieron a marcar con piedras la linde " + de(sitio) +
                       ", con los mayores delante.";
            }
            return capital(casa2) + " dio " + pay() + " a " + casa + ", y quedaron en paz.";
        case kOath: return "Los de " + casa2 + " juraron delante de todos que no fue así; " + casa + " no se lo cree.";
        case kShunning:
            // P807 (Iria §18.4.5).
            return "Como " + casa2 + " no quiso arreglar " + conflict_matter(c) + " con " + casa +
                   ", las demás casas la dejan aparte: nadie le echa una mano.";
        case kFight: return "Lo de " + casa + " y " + casa2 + " acabó a golpes; los separaron los parientes.";
        case kBreak: return capital(casa) + " y " + casa2 + " ya no se hablan.";
        case kLeaves: {
            // The one of the two that went (P729): the house whose people live elsewhere now.
            const Person* first = lived.people().find(c.house);
            const bool house_left = first != nullptr && first->home != castro_;
            // P800, P938 (Iria §18.4.4): the ladder, read from the same
            // definition as the core: a break before, or the two steps (all
            // that counts on that day, also what the draw did not wait for).
            const Ladder ladder = source.ladder_of(c.house, c.accused, c.closed, false, c.id);
            return leaving_line(e.day, house_left ? c.house : c.accused, house_left ? c.accused : c.house, ladder.kind, lived);
        }
        default: return {};
    }
}

// The line of a house of ours that leaves (Iria §18.4.4), by «se va» of M3 or
// after its warning (§18.9): `gone` and `stays` as the conflicts name them,
// `kind` the ladder of that day.
std::string TextGame::leaving_line(std::int64_t day, PersonId gone, PersonId stays, std::uint8_t kind, const World& lived) const {
    // The house that went is no longer a house of ours: named by the head
    // the assembly gave it that day (C2), among those who went with it.
    std::vector<PersonId> went;
    for (const Event& m : lived.events().between(day, day)) {
        if (m.kind == event_kind::kMove && event_kind::move_reason_of(m.value) == event_kind::move_reason::kConflict) {
            went.push_back(static_cast<PersonId>(m.subject));
        }
    }
    const Person* g = lived.people().find(went.empty() ? gone : went.front());
    const std::string where = g != nullptr && g->home != castro_ ? settlement_name(g->home) : std::string("Alto do Castro");
    PersonId head = gone;
    if (assembly_ != nullptr && !went.empty()) {
        const PersonId h = assembly_->head_of(lived, went, day);
        if (h != kNobody) head = h;
    }
    const std::string gone_name = "la casa de " + unique_name(head);
    if (kind == ladder_kind::kBreak) {
        return "Los de " + gone_name + " se van " + to(where) + ", con los suyos: con " + conflict_house(stays) +
               " ya no se hablaban, y no quieren seguir aquí.";
    }
    return "Los de " + gone_name + " se van " + to(where) + ", con los suyos: después de todo lo de " + conflict_house(stays) +
           ", ya no quieren seguir aquí.";
}

// Event 69 (ADR 0063 §18.9, P946; Iria §18.10): the news of the warning and,
// if it ends in a leaving, the line of «se va». Nothing when it ends without
// one (it would be noise) or a peace cuts it (the peace has its own line).
std::string TextGame::warning_line(const Event& e, const ConflictSystem& source, const World& lived) const {
    const std::uint8_t phase = conflict_value::warning_phase(e.value);
    const auto gone = static_cast<PersonId>(e.subject);
    const auto stays = static_cast<PersonId>(e.object);
    if (phase == conflict_value::kWarnLeft) return leaving_line(e.day, gone, stays, conflict_value::warning_kind(e.value), lived);
    if (phase != conflict_value::kWarned) return {};
    // Named by today's members while the warning lives (who named the pair may be gone).
    PersonId house = gone;
    PersonId other = stays;
    for (const LeaveWarning& w : source.leave_warnings()) {
        if ((w.number & 0xFFFFU) != conflict_value::warning_number(e.value) || w.house != gone) continue;
        house = w.members.front();
        other = w.others.front();
    }
    const std::string where =
        source.old_castro() != kNoSettlement ? settlement_name(source.old_castro()) : std::string("Alto do Castro");
    // «En la casa de X», never «En casa de la casa de X» (Iria §18.10).
    return "En " + conflict_house(house) + " hablan de irse " + to(where) + ": con " + conflict_house(other) +
           " ya no hay quien viva.";
}

// C5 (P808, P938): «apartada hasta la primavera del 297 a. C.», and «no se
// habla con la casa de X» or «a malas con la casa de X» (the ladder of «se
// va»); the short form for the assembly's table is «(apartada)».
std::string TextGame::house_conflict_marks(PersonId house, bool short_form) const {
    if (conflicts_ == nullptr || !conflicts_->enabled() || house == kNobody) return {};
    std::string marks;
    bool aside = false;
    for (const SetAside& a : conflicts_->set_aside_houses()) {
        if (!std::binary_search(a.members.begin(), a.members.end(), house) && a.house != house) continue;
        aside = true;
        const Date until = date_from_days(world_.config().start_year, a.until);
        const Season season = season_of(until.day_of_year);
        marks = std::string("apartada hasta ") + (season == Season::Spring ? "la " : "el ") + season_name_es(season) + " del " +
                format_year_es(until.year);
        break;
    }
    // P946: a house that talks of leaving, from the same definition as the
    // core (leave_warning_of); it takes the place of the ladder's mark.
    const bool warned = conflicts_->leave_warning_of(world_, house) != nullptr;
    if (short_form) {
        if (aside && warned) return "(apartada, habla de irse)";
        return aside ? "(apartada)" : warned ? "(habla de irse)" : std::string();
    }
    if (warned) return marks + (marks.empty() ? "" : " · ") + "habla de irse";
    // P938: «no se habla con {casa}» while a break counts in the ladder,
    // «a malas con {casa}» while two steps do (Roi's words, for Iria); from
    // the day of the step, one of the two at most, the break first.
    const std::int64_t today = world_.days_elapsed();
    const auto ours = [&](PersonId h) {
        return h == house || (agenda_ != nullptr && agenda_->household_of(h) == house);
    };
    std::vector<std::pair<PersonId, PersonId>> pairs;  // (ours, other) as the conflicts name them
    for (const Conflict& c : conflicts_->conflicts()) {
        if (!c.inside() || c.open()) continue;
        if (ours(c.house)) pairs.emplace_back(c.house, c.accused);
        else if (ours(c.accused)) pairs.emplace_back(c.accused, c.house);
    }
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
    PersonId broken = kNobody;
    PersonId at_odds = kNobody;
    for (const auto& [mine, other] : pairs) {
        const Ladder ladder = conflicts_->ladder_of(mine, other, today, false);
        if (ladder.kind == ladder_kind::kBreak && broken == kNobody) broken = other;
        if (ladder.kind == ladder_kind::kTwoSteps && at_odds == kNobody) at_odds = other;
    }
    if (broken != kNobody) {
        marks += std::string(marks.empty() ? "" : " · ") + "no se habla con " + conflict_house(broken);
    } else if (at_odds != kNobody) {
        marks += std::string(marks.empty() ? "" : " · ") + "a malas con " + conflict_house(at_odds);
    }
    return marks;
}

// The feast of a conflict of insults (its index in actividades.json): Antía's names, for Iria.
std::string TextGame::feast_name(std::uint8_t index) const {
    if (agenda_ == nullptr || index >= agenda_->data().feasts.size()) return "la fiesta";
    const std::string& id = agenda_->data().feasts[index].id;
    if (id == "solsticio_de_invierno") return "la fiesta del invierno";
    if (id == "solsticio_de_verano") return "la fiesta del verano";
    if (id == "fin_de_la_siega") return "la fiesta del fin de la siega";
    if (id == "fiesta_de_la_matanza") return "la fiesta de la matanza";
    if (id == "primeros_pastos") return "la fiesta de los primeros pastos";
    return "la fiesta";
}

void TextGame::conflict_test_view(std::ostream& out) const {
    if (conflicts_ == nullptr || neighbours_ == nullptr || !conflicts_->enabled()) return;
    const auto& who = neighbours_->neighbours().neighbours;
    // C12 (P809): houses by the name of their head and their number, days in the calendar.
    const auto house = [&](PersonId h) {
        const PersonId head = house_head(h);
        return "casa de " + plain_name(head != kNobody ? head : h) + " [" + std::to_string(h) + "]";
    };
    const auto day = [&](std::int64_t d) {
        return format_date_es(date_from_days(world_.config().start_year, d)) + " (día " + std::to_string(d) + ")";
    };
    // QM21 (Iria §10.19): each neighbour's id with its castro as on the map, as the mountain names it.
    const auto tag = [&](std::uint8_t n) {
        const std::string castro = neighbour_castro(n);
        return std::string(kNeighbourIds[n]) + (castro.empty() ? std::string() : " (" + castro + ")");
    };
    out << "Cuentas (pruebas, ADR 0063 §11.4):\n";
    bool any = false;
    for (const Conflict& c : conflicts_->conflicts()) {
        if (!c.open()) continue;
        any = true;
        out << "  conflicto " << c.id << ": ";
        if (c.inside()) {
            out << house(c.house) << " contra " << house(c.accused);
        } else if (c.house == kNobody) {
            out << tag(c.complainant) << " contra " << tag(c.neighbour);
        } else if (c.ours_complain) {
            out << house(c.house) << " contra " << tag(c.neighbour);
        } else {
            out << tag(c.neighbour) << " contra " << house(c.house);
        }
        out << " · " << kConflictCauseIds[c.cause] << " · escala " << (c.inside() ? "A" : c.scale == conflict_scale::kB ? "B" : "C")
            << " · peso " << int{c.weight} << " · M" << int{c.moment} << " el " << day(c.due)
            << (c.witnesses ? " · con testigos" : " · sin testigos") << " · eslabón " << int{c.chain};
        if (c.mediator != conflict_value::kNoNeighbour) out << " · media " << tag(c.mediator);
        out << "\n    pesos del paso:";
        const auto w = conflicts_->step_weights(world_, c);
        for (std::size_t o = 0; o < w.size(); ++o) {
            if (w[o] > Fixed::zero()) out << " " << kConflictOutcomeIds[o] << " " << w[o].to_string(3);
        }
        out << "\n";
    }
    if (!any) out << "  ningún conflicto abierto\n";
    // 3b (ADR 0063 §12.5): the distrust of each pair of houses with some, and the houses set aside.
    const std::int64_t today = world_.days_elapsed();
    for (const HouseGrudge& g : conflicts_->house_grudges()) {
        if (g.until <= today) continue;
        out << "  recelo entre la " << house(g.a) << " y la " << house(g.b) << ": " << conflicts_->distrust_houses(g.a, g.b, today)
            << " (parte del conflicto " << g.conflict << ", hasta el " << day(g.until) << ")\n";
    }
    for (const SetAside& a : conflicts_->set_aside_houses()) {
        out << "  " << house(a.house) << " apartada (conflicto " << a.conflict << ", " << a.members.size()
            << " personas) hasta el " << day(a.until) << "\n";
    }
    // QA 1 of 3b: the last fight of a pair (P802), who offended at a feast (P803), the careful herders (P804).
    for (const PairFight& f : conflicts_->pair_fights()) {
        if (today - f.day >= conflicts_->data().params.pair_fight_days) continue;
        out << "  pelea entre la " << house(f.a) << " y la " << house(f.b) << " el " << day(f.day) << ": no habrá otra en un año\n";
    }
    for (const DayMark& m : conflicts_->feast_offenders()) {
        if (m.until > today) out << "  " << name_of(m.who) << " no ofende en una fiesta hasta el " << day(m.until) << "\n";
    }
    for (const DayMark& m : conflicts_->careful_houses()) {
        if (m.until > today) out << "  la " << house(m.who) << " cuida a sus pastores hasta el " << day(m.until) << "\n";
    }
    // Without the neighbours, their list says nothing (C12).
    if (!neighbours_->enabled()) return;
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (!neighbours_->exists(world_, n, world_.date().year)) continue;
        out << "  " << tag(n) << " («" << who[n].speech << "»): fama " << neighbours_->state(n).fame
            << " · recelo " << conflicts_->distrust_us(n) << " · cuentas abiertas " << conflicts_->open_with(n)
            << " · hambre " << neighbours_->state(n).hunger << "\n";
    }
}

}  // namespace galsim::text
