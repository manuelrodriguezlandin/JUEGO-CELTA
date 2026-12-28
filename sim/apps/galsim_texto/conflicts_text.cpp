// The conflicts of the thefts in the text prototype (ADR 0063 §11.4, P718):
// one line in the parte when a conflict opens and one when it closes, with
// Iria's phrases (18-12-2026), and the «cuentas» block of --pruebas with the
// exact numbers. The causes inside (3b, ADR 0063 §12.5, P722): Iria's
// phrases of §12.5. Since stage 4b (§16.2.4, §19.2) the neighbours are on in
// galsim_texto (--sin-vecinos turns them off): the theft, its chase and its
// stop, the stance, the plan by roles, the wounds and the sequels, below.

#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <map>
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
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using Heads = std::array<std::int32_t, food_code::kSpecies>;
Heads case_heads(const World& w, const TheftCase& k);  // below: what a case is of (P1460)

constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};
constexpr const char* kMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr bool kFeminine[food_code::kSpecies] = {true, true, true, false};
// P1462 (Iria §21.12.2): the note of the stop, when one would talk.
constexpr const char* kKinNote = "Si resultan ser parientes, al reconoceros se hablará: ni golpes ni carreras.";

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
        // «un cerdo», not «uno cerdo» (Q7: the number before a noun).
        if (n > 0) parts.push_back((n == 1 ? std::string(kFeminine[k] ? "una" : "un") : number_word(n, kFeminine[k])) + " " + (n == 1 ? kOne[k] : kMany[k]));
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

std::string lower_first(std::string s) {
    if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = static_cast<char>(s[0] - 'A' + 'a');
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
std::string TextGame::conflict_house(PersonId house, const World* lived) const {
    // P1666: the houses of the day the line tells. In Una vida the night tells the copy's day,
    // one day ahead of the real world: a house that split that day (a death) is one house in
    // the real agenda and two in the copy's, so «tu casa» could stand on both sides.
    const bool copy = vida() && lived != nullptr && lived == copy_.get() && copy_systems_.agenda != nullptr;
    const AgendaSystem* agenda = copy ? copy_systems_.agenda : agenda_;
    // The person lived by the text first: the order 606 reaches the core the
    // day after the first day lived (QA 1 of the 4b, Q4).
    const PersonId me = led_ != kNobody ? led_ : life_ != nullptr ? life_->led() : kNobody;
    if (vida() && agenda != nullptr && me != kNobody && house != kNobody) {
        const PersonId mine = agenda->household_of(me);
        if (house == mine || (mine != kNobody && agenda->household_of(house) == mine)) return "tu casa";
    }
    PersonId head = kNobody;
    if (copy && house != kNobody) {
        const PersonId key = agenda->household_of(house);
        if (key != kNobody && copy_systems_.assembly != nullptr) {
            std::vector<PersonId> members;
            for (const PersonId id : lived->people().living()) {
                if (agenda->household_of(id) == key) members.push_back(id);
            }
            head = copy_systems_.assembly->head_of(*lived, members, lived->days_elapsed());
        }
        if (head == kNobody) head = key;
    } else {
        head = house_head(house);
    }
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
        case kCauseWork: return c.site == conflict_value::kSiteDebt ? "lo que no devolvió" : "lo de los días que no dio";
        case kCauseInsults:
            if (!c.inside() && c.parent == 0) return "lo de haberlos llamado ladrones";  // 0085: an accusation in false
            if (c.who == kNobody || c.whom == kNobody) return "lo que se dijeron en la pelea";
            return "lo que se dijo en " + feast_name(c.site);
        case kCauseInheritance: return c.who != kNobody ? "lo del ganado de " + unique_name(c.who) : "lo del ganado del difunto";
        case kCauseTrespass: return "lo de la leña";
        case kCauseRevenge:
            // Stage 4a: the account of a life inside (P771), by its dead.
            if (c.life) {
                const std::string dead = life_dead_name(c, world_);
                return dead.empty() ? "lo de la muerte" : "lo de la muerte de " + dead;
            }
            return "aquello";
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
        return capital(conflict_house(static_cast<PersonId>(e.subject), lived)) + " vuelve a contar para todos.";
    }
    if (e.kind == event_kind::kLeaveWarning) return warning_line(e, *source, lived != nullptr ? *lived : world_);
    if (e.kind == event_kind::kIntervention) {  // ADR 0104: your word in a dispute between houses
        const Conflict* plea = source->get(e.subject);
        return plea != nullptr ? plea_event_line(e, *plea, lived != nullptr ? *lived : world_) : std::string();
    }
    const Conflict* c = source->get(id);
    if (c == nullptr) return {};
    // Stage 4a (§16.5): the account of a life (P771, P784).
    if (c->life && e.kind != event_kind::kNeighbourMediation) {
        if (std::string line = life_conflict_line(e, *c, *source, lived != nullptr ? *lived : world_); !line.empty()) return line;
    }
    if (c->cause != conflict_code::kCauseTheft && c->cause != conflict_code::kCauseRevenge) {
        return inside_conflict_line(e, *c, *source, lived != nullptr ? *lived : world_);
    }
    // 0085 (P1413): the claim of a theft nobody knows the author of is not
    // told with a name: the theft's lines and «robos» say what is known.
    if (c->cause == conflict_code::kCauseTheft && c->house != kNobody && c->ours_complain &&
        !theft_known_on(*source, lived != nullptr ? *lived : world_, c->id, e.day)) {
        return {};
    }
    const std::string fuera = people(speech(c->neighbour));
    // {casa}: «la casa de» + who heads it today (its own name if it is gone).
    std::string casa;
    if (c->house != kNobody) casa = conflict_house(c->house, lived);
    // What was stolen: this conflict's, or, for a revenge, the theft it comes from.
    Heads stolen = c->stolen();
    if (c->cause == conflict_code::kCauseRevenge && c->parent != 0) {
        // E5 (Uxía's QA 2): from the same source (the copy of the day lived, in Una vida).
        if (const Conflict* origin = source->get(c->parent); origin != nullptr) stolen = origin->stolen();
    }
    const std::string lo = count(stolen) > 0 ? the_heads(stolen) : std::string("el ganado");  // E5: never «a por .»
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
        if (e.kind == event_kind::kConflictOpened) {
            // QA 2 of the theft, point 10: a claim of what came back that same day is not told.
            if (c->closed == e.day && count(c->returned) > 0) return {};
            // P1790 (Iria): «Y eso que les llevasteis un regalo.», once a theft (its claim names them), if it fell in the bond.
            const World& lw = lived != nullptr ? *lived : world_;
            const std::span<const Event> lg = lw.events().events();
            const std::int64_t theft_day = c->origin >= 0 && static_cast<std::size_t>(c->origin) < lg.size()
                                               ? lg[static_cast<std::size_t>(c->origin)].day
                                               : e.day - 1;
            return capital(casa) + " reclama " + to(fuera) + " " + lo + " que se llevaron." + bond_theft_tail(c->neighbour, theft_day);
        }
        // P1534: the beast seen and the claim closed the same day: the clue's line tells both.
        if (e.kind == event_kind::kConflictClosed && c->ours_complain) {
            const World& lw = lived != nullptr ? *lived : world_;
            for (const Event& f : lw.events().between(e.day, e.day)) {
                if (f.kind != event_kind::kTheftClue || theft_code::clue_of(f.value) != theft_code::kClueHerd) continue;
                const TheftCase* k = source->theft_case(static_cast<std::uint32_t>(static_cast<std::uint64_t>(f.value) >> 32));
                if (k != nullptr && k->conflict == c->id) return {};
            }
        }
        const std::string back = n == 1 ? "no ha vuelto" : "no han vuelto";
        switch (conflict_value::outcome_of(e.value)) {
            case conflict_code::kFadeAway: return "Lo de " + lo + " de " + casa + " se queda así: " + back + ".";
            case conflict_code::kAgreement: {
                // Q15: «hablar» in the chase closed it; its line says it (one line).
                const World& lw = lived != nullptr ? *lived : world_;
                for (const Event& f : lw.events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kChase && chase_code::chase_caught_of(f.value) &&
                        chase_code::chase_encounter_of(f.value) == chase_code::kTalk &&
                        static_cast<std::uint32_t>(static_cast<std::uint64_t>(f.value) >> 32) == c->id) {
                        return {};
                    }
                }
                return capital(fuera) + " devolvieron a " + casa + " " + lo + "; lo hablaron los parientes.";
            }
            case conflict_code::kRecovered:
                // Q15 (Iria §20.11.9): the chase brought it all back.
                return "Con " + lo + " de vuelta, " + casa + " deja la reclamación.";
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
    // Iria (20-12, E5): «fuisteis» if the person you live went with the party that day.
    bool went = false;
    if (lived != nullptr && vida() && led_ != kNobody && copy_systems_.agenda != nullptr && lived->days_elapsed() == e.day) {
        for (std::size_t sl = 0; sl < agenda_code::kSlots; ++sl) {
            const SlotPlan* plan = copy_systems_.agenda->plan(led_, sl);
            went = went || (plan != nullptr && plan->activity == chase_activity());
        }
    }
    const std::string blows = std::string("por los golpes de cuando ") + (went ? "fuisteis" : "fueron") + " a por " + lo;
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
            // Q16 (Iria §20.11.9): the fight first, then its wounds, then this
            // (after «\n»: the parte puts it after the wounds of the fight).
            return "Hubo golpes entre " + casa + " y " + fuera + ": la reclamación acabó en pelea.\n" + capital(fuera) +
                   " no se dan por pagados de los golpes: vendrán a por ganado.";
        case conflict_code::kBreak: return "Con " + fuera + " ya no hay trato desde lo de los golpes.";
        default: return {};
    }
}

std::string TextGame::inside_conflict_line(const Event& e, const Conflict& c, const ConflictSystem& source,
                                           const World& lived) const {
    using namespace conflict_code;
    const auto house_name = [&](PersonId house) { return conflict_house(house, &lived); };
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
            case kCauseWork:
                if (c.site == conflict_value::kSiteDebt) {
                    return capital(casa) + " se queja de que " + casa2 + " no le ha devuelto lo que le prestó.";
                }
                return capital(casa) + " se queja de que " + casa2 + " no ha dado sus días esta estación.";
            case kCauseInsults: {
                if (!a) {
                    // 0085 (Iria): an accusation in false is told in the
                    // accusation's own line, the same as a guilty denial, so
                    // its opening says nothing (P1415: nobody knows which);
                    // after a fight (P727), what was said in it.
                    if (c.parent == 0) return {};
                    return capital(fuera) + " no dejan pasar lo que se dijo en la pelea con " + casa2 + ".";
                }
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
        if (outcome == kFadeAway && c.cause == kCauseInsults && c.parent == 0) {
            if (std::string sworn = sworn_close_line(e, c, source, lived); !sworn.empty()) return sworn;
        }
        switch (outcome) {
            case kFadeAway: return "Lo de " + casa2 + " con " + fuera + " se ha quedado en nada.";
            case kAgreement: return capital(casa2) + " y " + fuera + " lo arreglaron, con parientes de por medio.";
            case kCompensation:
                if (c.cause == kCauseBorders) {
                    return capital(casa2) + " y " + fuera + " volvieron a marcar con piedras la linde " + de(sitio) +
                           ", con los mayores delante.";
                }
                return capital(casa2) + " dio " + pay() + " " + to(fuera) + ", y quedaron en paz.";
            case kOath:
                // 0085 (Iria): the offence of accusing in false is not denied, it is sworn without ill will.
                if (c.cause == kCauseInsults && c.parent == 0) {
                    return "Los de " + casa2 + " juraron ante " + fuera + " que no los llamaron ladrones por ofenderlos.";
                }
                return "Los de " + casa2 + " juraron ante " + fuera + " que no fue así.";
            case kFight: return "Lo de " + casa2 + " con " + fuera + " acabó a golpes; los separaron los parientes.";
            case kBreak:
                // «lo del collado» only when the quarrel was about a place; else, the house (Iria, 18-12).
                if ((c.cause == kCauseBorders || c.cause == kCauseTrespass) && sitio != "el sitio") {
                    return "Con " + fuera + " ya no hay trato desde lo " + de(sitio) + ".";
                }
                if (c.cause == kCauseInsults && c.parent == 0) return "Con " + fuera + " ya no hay trato desde " + conflict_matter(c) + ".";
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
        return "Los de " + gone_name + " se van " + to(where) + ", con los suyos: con " + conflict_house(stays, &lived) +
               " ya no se hablaban, y no quieren seguir aquí.";
    }
    return "Los de " + gone_name + " se van " + to(where) + ", con los suyos: después de todo lo de " + conflict_house(stays, &lived) +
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
    return "En " + conflict_house(house, &lived) + " hablan de irse " + to(where) + ": con " + conflict_house(other, &lived) +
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

// ======================================================================
// Stage 4 of C1 in the text (ADR 0063 §16.2.4, §16.5, §19; second delivery
// of 4b). Iria's phrases of §16.5 where there are; the rest are Antía's,
// provisional and marked «for Iria».

namespace {

// «ayer», «anteayer», «hace cinco días» ({cuándo} of §16.5).
std::string days_ago(std::int64_t days) {
    if (days <= 1) return "ayer";
    if (days == 2) return "anteayer";
    return "hace " + number_word(static_cast<std::int32_t>(days), false) + " días";
}

Heads theft_heads(const TheftValue& v) {
    Heads h{};
    h[food_code::kCattle] = v.cattle;
    h[food_code::kSheep] = v.sheep;
    h[food_code::kGoat] = v.goats;
    return h;
}

constexpr const char* kStanceWords[war_code::kStances] = {"Tranquilos", "Atentos", "En peligro", "Cercados"};
// The roles in the plan, as `plan` shows them (Antía's words, for Iria).
constexpr const char* kRoleWords[war_code::kRoles] = {"Los que salen",     "Puerta",     "Vigías",
                                                      "Guarda del ganado", "Refugio",    "Quien cura",
                                                      "Quien avisa a los parientes", "Quien encabeza"};
// What the player types for each role (folded), and «defecto» to go back.
constexpr const char* kRoleTyped[war_code::kRoles] = {"salen", "puerta", "vigia", "ganado", "refugio", "cura", "avisa", "encabeza"};
// The role in a sentence: «será de los que salen», «será quien cura».
constexpr const char* kRoleSentence[war_code::kRoles] = {"de los que salen",  "de la puerta",
                                                         "de los vigías",     "quien guarde el ganado",
                                                         "quien lleve a los pequeños al refugio",
                                                         "quien cure",        "quien avise a los parientes",
                                                         "quien encabece"};

std::optional<std::int64_t> number_of(std::string_view text) {
    std::int64_t v = 0;
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), v);
    if (ec != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return v;
}

}  // namespace

bool TextGame::war_on() const noexcept {
    return !vida() && neighbours_ != nullptr && neighbours_->enabled() && conflicts_ != nullptr && conflicts_->defence_on();
}

// The dead of an account of a life of ours (its origin is the death's event).
std::string TextGame::life_dead_name(const Conflict& c, const World& lived) const {
    const std::span<const Event> all = lived.events().events();
    if (c.origin < 0 || static_cast<std::size_t>(c.origin) >= all.size()) return {};
    const Event& d = all[static_cast<std::size_t>(c.origin)];
    if (d.kind != event_kind::kDeath || d.subject < 1) return {};
    return unique_name(static_cast<PersonId>(d.subject));
}

// P771, P784: the account of a life. Theirs: Iria's phrases (§16.5); ours and
// inside: Antía's, for Iria.
std::string TextGame::life_conflict_line(const Event& e, const Conflict& c, const ConflictSystem& source,
                                         const World& lived) const {
    if (c.inside()) {
        if (e.kind != event_kind::kConflictOpened) return inside_conflict_line(e, c, source, lived);
        const std::string dead = life_dead_name(c, lived);
        return capital(conflict_house(c.house, &lived)) + " reclama a " + conflict_house(c.accused, &lived) + " por la vida de " +
               (dead.empty() ? std::string("uno de los suyos") : dead) + ".";
    }
    const std::string fuera = people(told_speech(neighbours_->neighbours(), c.neighbour));
    const std::string casa = conflict_house(c.house, &lived);
    const std::string dead = c.ours_complain ? life_dead_name(c, lived) : std::string();
    const std::string whose = c.ours_complain ? (dead.empty() ? std::string("uno de los nuestros") : dead) : "uno de los suyos";
    if (e.kind == event_kind::kConflictOpened) {
        if (c.ours_complain) {
            // P1601 (Iria §21.32): the house he lived in, and why it is that one.
            if (!dead.empty()) return capital(casa) + ", donde vivía " + dead + ", reclama " + to(fuera) + " por su vida.";
            return capital(casa) + " reclama " + to(fuera) + " por la vida de " + whose + ".";
        }
        return capital(fuera) + " reclaman a " + casa + " por la vida de uno de los suyos" +
               (c.thieves != 0 ? ", aunque venía a robar." : ".");
    }
    if (e.kind != event_kind::kConflictClosed) return {};
    const std::string matter = "la muerte de " + whose;
    switch (conflict_value::outcome_of(e.value)) {
        case conflict_code::kCompensation:
            if (c.ours_complain) return capital(fuera) + " pagaron a " + casa + " por " + matter + ", y quedaron en paz.";
            if (count(c.paid) == 0) return "Los de " + casa + " no tenían con qué pagar " + to(fuera) + " por " + matter + ".";
            return "Los de " + casa + " dieron " + some_heads(c.paid) + " " + to(fuera) + " por " + matter +
                   (c.missing > 0 ? "; no tenían con qué pagarlo todo." : ".");
        case conflict_code::kAgreement: return capital(casa) + " y " + fuera + " hablaron lo de " + matter + "; queda arreglado.";
        case conflict_code::kFight: return "Lo de " + matter + " acabó a golpes con " + fuera + ".";
        case conflict_code::kBreak: return "Con " + fuera + " ya no hay trato desde " + matter + ".";
        default: return "Lo de " + matter + " con " + fuera + " se queda así.";
    }
}

// The party that went out after the theft of the night `theft_day`, as the
// text saw it (note_parties): the leader first.
const TextGame::PartySeen* TextGame::party_seen(std::int64_t theft_day, PersonId leader) const {
    for (const PartySeen& p : parties_) {
        if (p.theft_day == theft_day && (leader == kNobody || p.leader == leader)) return &p;
    }
    return nullptr;
}

// Who did «perseguir» in the day planned by `agenda` (of `w`): the leader
// first, then in the order of `hint` (the party prepared at the stop), then by
// id. One definition for the parte (note_parties) and the night of the day
// lived (the copy), so both name the same people (QA 1 of the 4b, Q1 and Q8).
std::vector<PersonId> TextGame::party_went(const World& w, const AgendaSystem& agenda, PersonId leader,
                                           const std::vector<PersonId>& hint) const {
    std::vector<PersonId> went;
    const AgendaData& data = agenda.data();
    const Activity* chase = data.find_activity("perseguir");
    if (chase == nullptr) return went;
    const auto code = static_cast<std::uint8_t>(chase - data.activities.data());
    for (const PersonId id : w.people().living()) {
        if (w.people().all()[id - 1].home != castro_) continue;
        for (std::size_t slot = 0; slot < agenda_code::kEvening; ++slot) {
            const SlotPlan* plan = agenda.plan(id, slot);
            if (plan != nullptr && plan->activity == code) {
                went.push_back(id);
                break;
            }
        }
    }
    std::vector<PersonId> ordered;
    if (std::find(went.begin(), went.end(), leader) != went.end()) ordered.push_back(leader);
    for (const PersonId id : hint) {
        if (id != leader && std::find(went.begin(), went.end(), id) != went.end()) ordered.push_back(id);
    }
    for (const PersonId id : went) {
        if (std::find(ordered.begin(), ordered.end(), id) == ordered.end()) ordered.push_back(id);
    }
    return ordered;
}

// After every day stepped with the war on: the parties prepared tonight (the
// default ones) and, the day they are out, who really went (the agenda's
// perseguir, which an order 802 or a «sí» to asking to go may have changed).
// A party is kept until its parte was shown (a «seguir» of months shows it late).
void TextGame::note_parties() {
    if (conflicts_ == nullptr || !conflicts_->defence_on() || agenda_ == nullptr) return;
    const std::int64_t today = world_.days_elapsed();
    std::erase_if(parties_, [this](const PartySeen& p) { return p.theft_day + 1 < reported_until_; });
    for (const Chase& c : conflicts_->chases()) {
        if (c.theft_day != today) continue;
        PartySeen p;
        p.theft_day = c.theft_day;
        p.leader = c.leader;
        p.members = c.members;
        p.house = c.house;
        parties_.push_back(std::move(p));
    }
    // The day after: who did «perseguir» today (one party that day: else the plan stays).
    std::size_t out_today = 0;
    PartySeen* seen = nullptr;
    for (PartySeen& p : parties_) {
        if (p.theft_day == today - 1) {
            ++out_today;
            seen = &p;
        }
    }
    if (out_today != 1) return;
    // The leader (of the event 63, recorded tonight) first, then in the order chosen.
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kChase && e.subject != 0) seen->leader = static_cast<PersonId>(e.subject);
    }
    std::vector<PersonId> went = party_went(world_, *agenda_, seen->leader, seen->members);
    if (!went.empty()) seen->members = std::move(went);
}

// W15 (§16.2.4): a theft against us tonight with a party to prepare stops
// the time of El común at the end of the day (one stop per night). A theft
// nobody can go after (a forced «dejar») stops only «seguir» and «seguir
// hasta aviso» (`forced`; P1084): nothing to decide, a loss to see.
std::int32_t TextGame::theft_stop(bool forced) const { return static_cast<std::int32_t>(stop_chases(forced).size()); }

// P1476: the thefts of tonight's stop (P1411: nothing left the enclosure, none),
// by their number in `robos`.
std::vector<const Chase*> TextGame::stop_chases(bool forced) const {
    std::vector<const Chase*> found;
    if (!war_on()) return found;
    const std::int64_t today = world_.days_elapsed();
    bool any = false;
    for (const Chase& c : conflicts_->chases()) {
        if (c.theft_day == today && count(c.heads) > 0 && (c.can || forced)) found.push_back(&c);
        any = any || (c.theft_day == today && count(c.heads) > 0 && c.can);
    }
    // P1533: with another theft tonight to decide, the one left without two goes in the same stop.
    if (any && !forced) {
        for (const Chase& c : conflicts_->chases()) {
            if (c.theft_day == today && count(c.heads) > 0 && !c.can) found.push_back(&c);
        }
    }
    std::stable_sort(found.begin(), found.end(), [this](const Chase* a, const Chase* b) { return chase_number(*a) < chase_number(*b); });
    return found;
}

std::uint32_t TextGame::chase_number(const Chase& c) const {
    if (conflicts_ == nullptr) return 0;
    for (const TheftCase& k : conflicts_->theft_cases()) {
        if (k.origin == c.origin) return k.number;
    }
    return 0;
}

// P1476 (Iria §21.19.4): «perseguir 3 ya (la casa de Caturo) · perseguir 4 ya (la casa de Veroblius)».
std::string TextGame::theft_list_words(const std::vector<const Chase*>& chases, const std::string& command, const std::string& word) const {
    std::string text;
    for (const Chase* c : chases) {
        text += (text.empty() ? "" : " · ") + command + " " + std::to_string(chase_number(*c)) + " " + word + " (" +
                conflict_house(c->house) + ")";
    }
    return text;
}

void TextGame::count_stop(const Warning& w) {
    if (w.theft) stats_.theft_stops += std::max<std::int32_t>(1, w.thefts);
    if (w.cause == kWarningTheftCase) ++stats_.case_stops;
    if (w.cause == kWarningFight) ++stats_.fight_stops;
    if (w.cause == kWarningRaid) ++stats_.raid_stops;
}

std::int64_t TextGame::step_checked(std::int64_t days) {
    if (!war_on()) {
        world_.step_days(days);
        return days;
    }
    last_stop_why_.clear();
    for (std::int64_t d = 0; d < days; ++d) {
        world_.step_days(1);
        note_parties();
        const std::vector<Warning> found = war_warnings(false);
        if (found.empty()) continue;
        for (const Warning& w : found) {
            last_stop_why_ += (last_stop_why_.empty() ? "" : "; ") + w.words;
            count_stop(w);
        }
        return d + 1;
    }
    return days;
}

// P1095 (Iria §20.11.2): the chance to catch them, in five symmetric steps.
// The five steps (the stop and its card, ADR 0099: one definition).
std::uint8_t TextGame::reach_step(Fixed reach) {
    const std::int64_t permille = (reach * Fixed::from_int(1000)).round_int();
    if (permille >= 800) return 0;
    if (permille >= 600) return 1;
    if (permille >= 400) return 2;
    if (permille >= 200) return 3;
    return 4;
}

std::string TextGame::reach_words(Fixed reach, bool we) {
    // P1541 (Iria §17.15.7): in the stop of her own theft she leads, first person plural.
    switch (reach_step(reach)) {
        case 0: return we ? "casi seguro que los alcanzáis" : "casi seguro que los alcanzan";
        case 1: return we ? "lo más probable es que los alcancéis" : "lo más probable es que los alcancen";
        case 2: return we ? "tanto podéis alcanzarlos como llegar tarde" : "tanto pueden alcanzarlos como llegar tarde";
        case 3: return we ? "lo más probable es que lleguéis tarde" : "lo más probable es que lleguen tarde";
        default: return we ? "casi seguro que llegáis tarde" : "casi seguro que llegan tarde";
    }
}

// The strength ours / theirs with the cuts of the core (asustar_ventaja, pelear_minimo).
std::uint8_t TextGame::strength_step(Fixed ratio) const {
    const WarParams& w = neighbours_->war().params;
    if (ratio >= w.scare_ratio) return 0;
    if (ratio >= w.fight_minimum) return 1;
    return 2;
}

std::string TextGame::strength_words(Fixed ratio) const {
    switch (strength_step(ratio)) {
        case 0: return "bastante más fuertes que ellos (podrían asustarlos)";
        case 1: return "igualados";
        default: return "más débiles que ellos";
    }
}

// Why a given leader cannot go today (Iria §20.11.3).
std::string TextGame::go_block_words(PersonId id, std::uint8_t block) const {
    const bool woman = id != kNobody && world_.people().all()[id - 1].sex == Sex::Female;
    switch (block) {
        case chase_code::kGoWounded: return "tiene una herida";
        case chase_code::kGoBed: return "guarda cama";
        case chase_code::kGoTired: return woman ? "está rendida" : "está rendido";
        case chase_code::kGoNotParty: return "no es de los que pueden salir";
        default: return {};
    }
}

// The lines of the stop of a theft about the leader and what happens if you
// say nothing (P1091, P1094; Iria §20.11.2-3). `you`: the person you live is
// the leader (P1100), in second person.
std::string TextGame::stop_default_lines(const Chase& c, bool you, const World& w, const ConflictSystem& cs,
                                         const AgendaSystem* ag, bool night) const {
    std::string text;
    const std::string casa = conflict_house(c.house);
    // {dado} no puede ir ({razón}): encabeza {otro}.
    const PersonId given = cs.given_leader(w);
    if (given != kNobody && given != c.leader && c.leader != kNobody) {
        const std::string why = go_block_words(given, cs.go_block(w, given));
        text += "  " + unique_name(given) + " no puede ir" + (why.empty() ? "" : " (" + why + ")") + ": encabeza " +
                (you ? std::string("tú") : unique_name(c.leader)) + ".\n";
    }
    if (c.mode == chase_code::kLeave || c.members.size() < 2) {
        if (!c.can) {
            text += "  Si no dices nada: nadie sale tras ellos (no hay dos que puedan ir); " + casa + " lo reclamará.\n";
        } else if (you) {
            text += "  Si no dices nada: no sales; " + casa + " lo reclamará.\n";
        } else {
            text += "  Si no dices nada: nadie sale tras ellos. " + unique_name(c.leader) + " es prudente" +
                    " y no arriesga a nadie por " + the_heads(c.heads) + "; " + casa + " lo reclamará.\n";
        }
        return text;
    }
    const bool woman = w.people().all()[c.leader - 1].sex == Sex::Female;
    const std::uint8_t character = cs.character(w, c.leader);
    const bool his = ag != nullptr && ag->household_of(c.leader) != kNobody &&
                     ag->household_of(c.leader) == ag->household_of(c.house);
    std::vector<std::string> names;
    for (const PersonId id : c.members) {
        if (id != c.leader) names.push_back(unique_name(id));
    }
    // P1186: a theft heard whose stop comes at dawn (the night passed with «dias»).
    const std::string when = c.heard ? (night ? "esta noche" : "de noche, en cuanto se oyó") : "al alba";
    if (c.mode == chase_code::kNow) {
        std::string why;
        const std::string bold = you ? (woman ? "eres atrevida" : "eres atrevido") : woman ? "es atrevida" : "es atrevido";
        const std::string own = you ? "la casa robada es la tuya" : "la casa robada es la suya";
        if (character == 1 && his) {
            why = bold + " y " + own;
        } else if (character == 1) {
            why = bold;
        } else if (his) {
            why = own;
        }
        text += "  Si no dices nada: " + (you ? std::string("sales") : unique_name(c.leader) + " sale") + " tras ellos " + when +
                (c.heard && !night ? ", con " : " con ") + join(names) + (why.empty() ? "" : ": " + why) + ".\n";
        return text;
    }
    const std::string slot = c.delay >= 2 ? "por la tarde" : "a media mañana";
    const std::string total = number_word(static_cast<std::int32_t>(c.members.size()), false) + " en total";
    std::string why;
    if (character == 2) {
        why = you ? "eres prudente y la casa robada no es la tuya" : "es prudente y la casa robada no es la suya";
    } else {
        why = you ? "la casa robada no es la tuya y no saldrás sin más gente" : "la casa robada no es la suya y no saldrá sin más gente";
    }
    text += "  Si no dices nada: " + (you ? std::string("juntas") : unique_name(c.leader) + " junta") + " gente para salir " + slot +
            " (" + total + "): " + why + ".\n";
    return text;
}

// P1095: what each option risks, with the core's own reach and strength.
std::string TextGame::stop_risk_lines(const Chase& c, const World& world, const ConflictSystem& cs, bool we) const {
    const WarParams& w = neighbours_->war().params;
    std::string text = "  Lo que arriesga cada opción:\n";
    const auto option = [&](const std::string& label, std::uint8_t mode, const std::string& how_many) {
        const Chase p = cs.preview(world, c, mode, 0);
        if (!p.can || p.members.size() < 2) return;
        const Fixed reach = cs.reach_of(p);
        const Fixed ratio = cs.strength_of(p);
        const bool unsure = reach < Fixed::lit(0.6);
        text += "  " + label + ": " + reach_words(reach, we) + "; " + (unsure ? (we ? "si los alcanzáis, " : "si los alcanzan, ") : "") +
                (we ? "iríais " : "irían ") +
                (how_many.empty() ? number_word(static_cast<std::int32_t>(p.members.size()), false) : how_many) + ", " +
                (c.heard ? "" : "seguramente ") + strength_words(ratio) + ".";
        if (options_.details) {
            text += " [alcance " + std::to_string((reach * Fixed::from_int(100)).round_int()) + " %, fuerza " +
                    std::to_string((ratio * Fixed::from_int(100)).round_int()) + " %]";
        }
        text += "\n";
    };
    const std::string now = w.chase_now_min == w.chase_now_max
                                ? number_word(w.chase_now_min, false)
                                : number_word(w.chase_now_min, false) + " o " + number_word(w.chase_now_max, false);
    option("ya", chase_code::kNow, now);
    const Chase gather = cs.preview(world, c, chase_code::kGather, 0);
    option("juntar " + std::to_string(gather.members.size()), chase_code::kGather, {});
    text += (we ? "  dejar: no salís; " : "  dejar: nadie sale; ") + conflict_house(c.house) + " lo reclamará.\n";
    return text;
}

// The stop of a theft: what will happen if you say nothing, what each option
// risks and what you can say (Iria §20.11.2; P1091, P1094, P1095).
void TextGame::show_theft_stop(std::ostream& out) const {
    const std::vector<const Chase*> chases = stop_chases(forced_stop_);
    if (chases.empty()) return;
    // P1476 (Iria §21.19.4): two thefts tonight, one stop with a block for each, by its number.
    const bool several = chases.size() > 1;
    if (several) {
        std::string n = number_word(static_cast<std::int32_t>(chases.size()), false);
        for (char& ch : n) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        out << "\nESTA NOCHE, " << n << " ROBOS\n";
    }
    for (const Chase* cp : chases) {
        const Chase& c = *cp;
        const std::string fuera = people(told_speech(neighbours_->neighbours(), c.neighbour));
        const std::string number = several ? std::to_string(chase_number(c)) + " " : std::string();
        // P1450 (Iria §21.6.7), P1479 (§21.19.6): the theft nobody hears, in the present as the parte.
        const std::string title = (several ? "\nROBO " + number : std::string("\nROBO DE ESTA NOCHE ")) + "· " +
                                  capital(conflict_house(c.house)) + " · " + the_heads(c.heads) + " · " +
                                  (c.heard ? std::string() : std::string("nadie lo oye; al alba: ")) + stop_trail_words(c, *conflicts_, world_);
        // P1447 (Iria §21.6.6): without a trail, after it.
        const std::string no_trail =
            conflicts_->trail_lost(c) ? "  Sin huellas que seguir, solo los alcanzarán si aciertan por dónde se fueron.\n" : "";
        if (!c.can) {
            // P1084: a forced «dejar», without the options of the chase. P1533 (Iria §21.26.1):
            // with two thefts, those who could go are in the other party.
            out << title << "\n"
                << (several ? "  Para el robo " + std::to_string(chase_number(c)) + " no quedan dos que puedan ir."
                            : std::string("  No hay dos que puedan ir tras ellos."))
                << " Nadie sale; " << conflict_house(c.house) << " lo reclamará.\n"
                << "  Para la próxima: postura atentos|peligro | papel <persona> vigia\n";
            continue;
        }
        out << title << (c.heard ? " (se oyó: aún se puede salir tras ellos esta noche)" : "") << "\n" << no_trail;
        out << stop_default_lines(c, false, world_, *conflicts_, agenda_);
        // P1092 (Iria §20.11.3): quien cura stays.
        const PersonId cure = conflicts_->healer(world_);
        if (cure != kNobody && c.mode != chase_code::kLeave && conflicts_->go_block(world_, cure) == chase_code::kGoes &&
            std::find(c.members.begin(), c.members.end(), cure) == c.members.end()) {
            out << "  " << unique_name(cure) << " se queda para curar a los que vuelvan.\n";
        }
        out << stop_risk_lines(c, world_, *conflicts_);
        const bool near = !talk_closed(c, *conflicts_, world_);  // 0085: far only if the trail says who
        out << "  perseguir " << number << "ya | perseguir " << number << "juntar <n> " << gather_hint(ya_count(world_, *conflicts_, c), false)
            << " | perseguir " << number << "dejar\n"
            << "  encuentro " << number << "pelear | " << (near ? "hablar | " : "") << "asustar | dejar   (qué hacer si los alcanzáis; si no dices nada, "
            << (c.leader != kNobody ? "decide " + unique_name(c.leader) : std::string("decide quien encabece")) << ")\n"
            << "  encuentro " << number << "dejarlos-ir | ir-tras-ellos   (si al veros sueltan el ganado y echan a correr; si no dices nada, los dejan ir)\n";
        // P1462 (Iria §21.12.2): only when one would talk.
        if (near) out << "  " << kKinNote << "\n";
        if (!near) out << "  Con " << fuera << " no se habla: son de lejos.\n";
    }
}

// The line of the parte for events 57, 62-66 (empty: nothing to say, or said
// by another event). `from` and `lived`: as conflict_event_line.
std::string TextGame::war_event_line(const Event& e, const ConflictSystem* from, const World* lived) const {
    const ConflictSystem* source = from != nullptr ? from : conflicts_;
    const World& w = lived != nullptr ? *lived : world_;
    if (source == nullptr || neighbours_ == nullptr || !source->defence_on()) return {};
    const NeighbourData& nd = neighbours_->neighbours();
    const std::span<const Person> all = w.people().all();
    const auto person = [&](std::int64_t id) -> std::string {
        if (id < 1 || static_cast<std::size_t>(id) > all.size()) return "alguien";
        return unique_name(static_cast<PersonId>(id));
    };
    switch (e.kind) {
        case event_kind::kCattleTheft: {
            if (e.subject == 0 || e.object >= nd.neighbours.size()) return {};  // between neighbours: the conflict's news
            const TheftValue v = TheftValue::unpack(e.value);
            const Heads heads = theft_heads(v);
            const std::string casa = conflict_house(static_cast<PersonId>(e.subject));
            const std::string fuera = people(told_speech(nd, static_cast<std::uint8_t>(e.object)));
            if (!v.heard) {
                // Iria §19.4.1: the night of the theft, nobody knows it yet (the
                // dawn line, «Al alba…», is theft_dawn_lines, in Una vida).
                // 0085 (P1413): what the dawn will show, as the castro will know it.
                (void)fuera;
                return "Esta noche, sin que nadie lo oiga, se llevan " + the_heads(heads) + " de " + casa + "; " +
                       dawn_trail_words(*source, w, static_cast<std::int64_t>(&e - w.events().events().data()), true) + ".";
            }
            // P1411: cut in the enclosure: its own line (126) tells it.
            for (const Event& f : w.events().between(e.day, e.day)) {
                if (f.kind == event_kind::kPenTheft && f.subject == e.subject && f.object == e.object) return {};
            }
            if (count(heads) == 0) {
                // Antía's line, for Iria: heard and nothing taken.
                return "De noche se oyó al ganado de " + casa + ": alguien quiso llevárselo, pero huyó sin nada.";
            }
            // {n} with an error of one either way, never under two (Iria §16.7.5).
            const std::uint64_t h = hash_mix(hash_mix(kHashSeed, static_cast<std::uint64_t>(e.day)), e.subject);
            const std::int32_t n = std::max(2, static_cast<std::int32_t>(v.thieves) + static_cast<std::int32_t>(h % 3) - 1);
            // Iria (20-12, E17): never «unos dos».
            return "De noche se oyó al ganado de " + casa + ": se llevaban " + the_heads(heads) + ". " +
                   (n == 2 ? std::string("Serían dos o tres.") : "Serían unos " + number_word(n, false) + ".");
        }
        case event_kind::kThievesChoice: return {};  // told with the chase (63)
        case event_kind::kPenTheft: {
            // P1411 (Iria §17.12): heard at the enclosure; people came.
            if (e.object >= nd.neighbours.size()) return {};
            const std::string casa = conflict_house(static_cast<PersonId>(e.subject));
            Heads carried{};
            for (std::size_t k = 0; k < carried.size(); ++k) carried[k] = chase_code::pen_carried_of(e.value, k);
            const std::string head = "De noche, en " + casa + " oyeron a los ladrones en el cercado. Salieron dando voces y acudió la gente: ";
            switch (chase_code::pen_outcome_of(e.value)) {
                case chase_code::kPenFled: return head + "huyeron sin el ganado.";
                case chase_code::kPenPart: return head + "huyeron con " + some_heads(carried) + ".";
                default: break;
            }
            // The fight: its clash (64) right after says who gave way; the wounds follow in their lines.
            const std::span<const Event> log = w.events().events();
            for (std::size_t i = static_cast<std::size_t>(&e - log.data()) + 1; i < log.size() && log[i].day == e.day; ++i) {
                if (log[i].kind != event_kind::kClash || log[i].object != e.object) continue;
                if (chase_code::clash_yielded_of(log[i].value) == chase_code::kTheirsYield) {
                    return head + "hubo golpes a oscuras y huyeron sin el ganado.";
                }
                return head + "hubo golpes a oscuras y se llevaron " + the_heads(carried) + ".";
            }
            return head + "hubo golpes a oscuras.";
        }
        case event_kind::kTheftKnowledge:
        case event_kind::kTheftClue:
        case event_kind::kAccusation:
        case event_kind::kShowHerd:
        case event_kind::kCaseClosed:
        case event_kind::kAskBack:
        case event_kind::kRaidAnswer:  // P1412
        case event_kind::kRaid: return theft_case_line(e, *source, w);
        case event_kind::kStanceChange: {
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            const auto stance = static_cast<std::uint8_t>(e.object);
            const auto old = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            // P1094: «En peligro» of a theft heard is told the day after, with the
            // chase and only if they went (chase_line).
            if (reason == stance_reason::kWarning) return {};
            if (reason == stance_reason::kEnd) {
                if (old == war_code::kAlert && stance == war_code::kAlert) {  // P1190 (Iria, 20-12)
                    return "Se acaba el plazo de Atentos por el robo; el castro sigue atento porque lo dijiste tú.";
                }
                // R4 (P1623): never on a day of a theft, a raid or a fight with the neighbours (it changes in silence).
                if (old == war_code::kAlert && stance == war_code::kCalm && war_step_on(w, *source, e.day)) return {};
                return old == war_code::kAlert && stance == war_code::kCalm ? "El castro vuelve a dormir tranquilo." : std::string();
            }
            if (stance == old) return {};
            if (reason == stance_reason::kOrder) {
                // Q14 (P1102): two stances said the same day: only the last is told.
                for (const Event& later : w.events().between(e.day, e.day)) {
                    if (&later > &e && later.kind == event_kind::kStanceChange && later.subject == e.subject &&
                        ((later.value >> 8) & 0xFF) == stance_reason::kOrder) {
                        return {};
                    }
                }
            }
            if (reason == stance_reason::kAuto) {
                std::string casa;
                bool unknown = false;  // a theft of tonight nobody heard (Iria §19.4.1)
                for (const Event& t : w.events().between(e.day - 1, e.day)) {
                    if (t.kind == event_kind::kCattleTheft && t.subject != 0) {
                        casa = conflict_house(static_cast<PersonId>(t.subject));
                        unknown = t.day == e.day && !TheftValue::unpack(t.value).heard;
                    }
                    if (casa.empty() && t.kind == event_kind::kConflictOpened) {
                        const Conflict* c = source->get(conflict_value::id_of(t.value));
                        if (c != nullptr && c->cause == conflict_code::kCauseRevenge && !c->ours_complain && c->house != kNobody) {
                            casa = conflict_house(c->house);
                        }
                    }
                }
                if (unknown) {
                    return "Después de lo de " + casa + ", el castro se pondrá atento: desde mañana alguien velará cada noche.";
                }
                return "Después de lo de " + (casa.empty() ? std::string("los robos") : casa) +
                       ", el castro se pone atento: alguien vela cada noche.";
            }
            if (stance == war_code::kCalm) return "El castro vuelve a dormir tranquilo.";
            if (stance == war_code::kAlert) return "Desde hoy alguien vela de noche y el ganado se recoge antes y sale más tarde.";
            // Antía's line, for Iria (the player's «En peligro»).
            if (stance == war_code::kDanger) return "Desde hoy el castro está en peligro: el ganado no sale y nadie va a trabajar lejos.";
            return {};
        }
        case event_kind::kAskToGo: {
            // P1542: in the parte, told with the party going out (the night of the theft you can still change who goes).
            if (lived == nullptr) return {};
            const std::string leader = person(e.object);
            return person(e.subject) + " pidió ir con los que salían y " + leader +
                   (chase_code::ask_answer_of(e.value) == chase_code::kAskYes ? " dijo que sí. La gente lo comenta." : " dijo que no.");
        }
        case event_kind::kChase: {
            std::string asked;
            const Conflict* c = source->get(static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32));
            if (lived == nullptr && e.subject != kNobody && c != nullptr && e.day > 0) {
                for (const Event& f : w.events().between(e.day - 1, e.day - 1)) {
                    if (f.kind != event_kind::kAskToGo || static_cast<std::int64_t>(static_cast<std::uint64_t>(f.value) >> 32) != c->origin) continue;
                    asked += person(f.subject) + " pidió ir con los que salían y " + person(f.object) +
                             (chase_code::ask_answer_of(f.value) == chase_code::kAskYes ? " dijo que sí. La gente lo comenta. " : " dijo que no. ");
                }
            }
            const std::string line = chase_line(e, *source, w, lived != nullptr);
            return line.empty() ? line : asked + line;
        }
        case event_kind::kWound: {
            const std::uint8_t type = chase_code::wound_type_of(e.value);
            const std::uint8_t phase = chase_code::wound_phase_of(e.value);
            if (e.subject == 0) {
                // Theirs (Iria §16.5): a mortal wound is told as their death, the next news.
                if (e.object >= nd.neighbours.size()) return {};
                const std::string fuera = people(told_speech(nd, static_cast<std::uint8_t>(e.object)));
                if (phase == chase_code::kPhaseMortal) {
                    return "Llega la noticia de que uno de " + fuera + " murió de la herida. Esto no lo olvidarán.";
                }
                if (type == war_code::kBlow) return {};
                return "Uno de " + fuera + " quedó malherido.";
            }
            const std::string who = person(e.subject);
            // A fight of M3 inside (no neighbour on the other side): Antía's words, for Iria.
            const Conflict* c = source->get(chase_code::wound_conflict_of(e.value));
            // P1438: a wound of the fight at the enclosure (no conflict yet that
            // night) is said as a fight too: nobody «volvió», it was at home.
            bool pen_fight = false;
            if (chase_code::wound_conflict_of(e.value) == 0) {
                for (const Event& f : w.events().between(e.day, e.day)) {
                    pen_fight = pen_fight || (f.kind == event_kind::kPenTheft && chase_code::pen_outcome_of(f.value) == chase_code::kPenFight);
                }
            }
            const bool fight = (c != nullptr && c->inside()) || pen_fight;
            if (lived != nullptr && vida() && led_ != kNobody && static_cast<PersonId>(e.subject) == led_) {
                // P1099 (Iria §20.11.10): her own wounds, in second person.
                switch (phase) {
                    case chase_code::kPhaseWound: {
                        std::string line = type == war_code::kBlow ? (fight ? "Sales de la pelea con un golpe; unos días rendirás menos."
                                                                            : "Vuelves con un golpe; unos días rendirás menos.")
                                           : type == war_code::kCut ? std::string("Traes un corte; tardará en curarse.")
                                                                    : std::string("Tienes una herida honda y guardas cama.");
                        if (wound_infected(led_, e.day, source)) line += " Se te ha puesto mala la herida: te arde el cuerpo y guardas cama.";
                        return line;
                    }
                    case chase_code::kPhaseMortal: return "Tienes una herida honda y guardas cama.";
                    case chase_code::kPhaseCured: return "Ya estás bien de la herida.";
                    case chase_code::kPhaseSequel: {
                        const std::uint8_t mask = chase_code::wound_sequels_of(e.value);
                        if ((mask & (1U << war_code::kLame)) != 0) return "Te curaste, pero cojeas desde entonces.";
                        if ((mask & (1U << war_code::kClumsyHand)) != 0) return "Te curaste, pero no has vuelto a mover bien la mano.";
                        if ((mask & (1U << war_code::kWeakChest)) != 0) return "Te curaste, pero te ha quedado el pecho flojo: te cansas y toses.";
                        return "Ya estás bien de la herida.";
                    }
                    default: return {};
                }
            }
            switch (phase) {
                case chase_code::kPhaseWound: {
                    std::string line;
                    if (type == war_code::kBlow) {
                        line = who + (fight ? " salió de la pelea con un golpe" : " volvió con un golpe") + "; unos días rendirá menos.";
                    } else if (type == war_code::kCut) {
                        line = who + (fight ? " salió de la pelea con un corte" : " trae un corte") + "; tardará en curarse.";
                    } else {
                        line = who + " tiene una herida honda y guarda cama.";
                    }
                    if (wound_infected(static_cast<PersonId>(e.subject), e.day, source)) {
                        line += " A " + who + " se le ha puesto mala la herida: le arde el cuerpo y guarda cama.";
                    }
                    return line;
                }
                case chase_code::kPhaseMortal: return who + " tiene una herida honda y guarda cama.";
                case chase_code::kPhaseCured: return who + " ya está bien de la herida.";
                case chase_code::kPhaseSequel: {
                    const std::uint8_t mask = chase_code::wound_sequels_of(e.value);
                    if ((mask & (1U << war_code::kLame)) != 0) return who + " se curó, pero cojea desde entonces.";
                    if ((mask & (1U << war_code::kClumsyHand)) != 0) return who + " se curó, pero no ha vuelto a mover bien la mano.";
                    if ((mask & (1U << war_code::kWeakChest)) != 0) {
                        return who + " se curó, pero le ha quedado el pecho flojo: se cansa y tose.";
                    }
                    return who + " ya está bien de la herida.";
                }
                default: return {};
            }
        }
        default: return {};
    }
}

// The line of a chase (event 63), in the past (Iria §19.4.5, §20.11.4-5,
// §20.11.10): who went, why they came late, what happened; with «En peligro»
// after it when the theft was heard and they went (P1094). In Una vida, in
// second person when the person lived went (`lived`, P1099).
std::string TextGame::chase_line(const Event& e, const ConflictSystem& source, const World& w, bool lived) const {
    const NeighbourData& nd = neighbours_->neighbours();
    if (e.object >= nd.neighbours.size()) return {};
    last_line_yours_ = false;
    const std::span<const Person> all = w.people().all();
    const auto person = [&](std::int64_t id) -> std::string {
        if (id < 1 || static_cast<std::size_t>(id) > all.size()) return "alguien";
        return unique_name(static_cast<PersonId>(id));
    };
    const std::string fuera = people(told_speech(nd, static_cast<std::uint8_t>(e.object)));
    const std::uint32_t cid = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
    const Conflict* c = source.get(cid);
    Heads stolen{};
    const std::span<const Event> log = w.events().events();
    const Event* theft = nullptr;
    if (c != nullptr) {
        stolen = c->stolen();
        if (c->origin >= 0 && static_cast<std::size_t>(c->origin) < log.size() &&
            log[static_cast<std::size_t>(c->origin)].kind == event_kind::kCattleTheft) {
            theft = &log[static_cast<std::size_t>(c->origin)];
            stolen = theft_heads(TheftValue::unpack(theft->value));
        }
    }
    const std::string lo = count(stolen) > 0 ? the_heads(stolen) : std::string("el ganado");
    const std::uint8_t went = chase_code::chase_went_of(e.value);
    if (e.subject == 0 || went == 0) {
        // P1450: after your own «perseguir dejar» it was said by the order.
        if (!vida() && chase_code::chase_ordered_of(e.value)) return {};
        const std::string casa = c != nullptr && c->house != kNobody ? conflict_house(c->house) : std::string("la casa robada");
        last_line_yours_ = casa == "tu casa";
        return "Nadie sale tras ellos: " + casa + " lo reclamará.";
    }
    const PersonId leader_id = static_cast<PersonId>(e.subject);
    const std::string leader = person(e.subject);
    // Who went: in the day lived, the copy's agenda; else what the text saw (note_parties).
    std::vector<PersonId> party;
    if (lived && copy_systems_.agenda != nullptr && w.days_elapsed() == e.day) {
        const PartySeen* p = party_seen(e.day - 1, kNobody);
        party = party_went(w, *copy_systems_.agenda, leader_id, p != nullptr ? p->members : std::vector<PersonId>{});
    } else if (const PartySeen* p = party_seen(e.day - 1, leader_id); p != nullptr) {
        party = p->members;
    }
    // Second person only in Una vida (P1099): in El común, «llevar» tells the parte's words (RB1).
    const bool you_lead = lived && vida() && led_ != kNobody && led_ == leader_id;
    const bool you = you_lead || (lived && vida() && led_ != kNobody && std::find(party.begin(), party.end(), led_) != party.end());
    last_line_yours_ = you;
    std::vector<std::string> names;
    for (const PersonId id : party) {
        if (id != leader_id && !(you && id == led_)) names.push_back(unique_name(id));
    }
    const bool gather = chase_code::chase_mode_of(e.value) == chase_code::kGather;
    const std::uint8_t delay = chase_code::chase_delay_of(e.value);
    const bool heard = chase_code::chase_heard_of(e.value);
    const std::string slot = delay >= 2 ? "por la tarde" : "a media mañana";
    // P1476 (Iria §21.19.4): with more than one chase that day, the house robbed, at the end.
    std::int32_t chases_today = 0;
    for (const Event& f : w.events().between(e.day, e.day)) chases_today += f.kind == event_kind::kChase ? 1 : 0;
    const std::string robbed = chases_today > 1 && c != nullptr && c->house != kNobody
                                   ? " tras los que robaron a " + conflict_house(c->house)
                                   : std::string();
    // In the past, as the outcome that follows (Iria §19.4.5, §20.11.10).
    std::string line;
    if (gather) {
        line = you_lead ? "Juntaste gente y salisteis " + slot + robbed + ". "
               : you    ? leader + " juntó gente y salisteis " + slot + robbed + ". "
                        : leader + " juntó gente y salieron " + slot + robbed + ". ";
    } else if (!robbed.empty()) {
        std::vector<std::string> with;
        if (you && !you_lead) with.push_back(leader);
        with.insert(with.end(), names.begin(), names.end());
        const std::string company = with.empty() ? (you ? std::string() : std::string(" con los suyos")) : " con " + join(with);
        line = (you ? "Saliste" : leader + " salió") + company + robbed + ". ";
    } else if (you_lead) {
        line = "Saliste tras ellos" + (names.empty() ? std::string() : " con " + join(names)) + ". ";
    } else if (you) {
        std::vector<std::string> with{leader};
        with.insert(with.end(), names.begin(), names.end());
        line = "Saliste tras ellos con " + join(with) + ". ";
    } else {
        line = leader + " salió tras ellos con " + (names.empty() ? std::string("los suyos") : join(names)) + ". ";
    }
    // P1094 (Iria §20.11.4, §20.11.10): «En peligro» while they were out, if the theft was heard.
    const std::string danger = !heard ? std::string()
                               : you  ? " Mientras estuviste fuera con los demás, el ganado se quedó dentro y nadie fue a trabajar lejos."
                                      : " Mientras " + leader + " y los que salieron estuvieron fuera, el ganado se quedó dentro y nadie fue a trabajar lejos.";
    const std::string they = you ? "Los alcanzasteis" : "Los alcanzaron";
    // P1474 (Iria §21.19.2): with them in front (they talk, stand or are caught), who they were.
    const std::string faced = (you ? "Alcanzasteis a " : "Alcanzaron a ") + fuera;
    if (!chase_code::chase_caught_of(e.value)) {
        // P1096 (Iria §20.11.5), without the name (QA 2 of the theft, point 1;
        // Iria §21.12.1): if they were not reached, nobody knows who they were.
        const Neighbour& n = nd.neighbours[e.object];
        const std::int32_t minutes = (n.walk_min + n.walk_max) / 2;
        const std::string late = you ? "Llegasteis tarde: " : "Llegaron tarde: ";
        const std::string back = you ? "volvisteis sin " + lo + "." : "volvieron sin " + lo + ".";
        // P1447: the rain wiped the trail, as the core knows it (the case's dawn).
        bool rain = false;
        if (c != nullptr && !heard) {
            for (const TheftCase& k : source.theft_cases()) {
                if (k.origin == c->origin) rain = k.dawn == theft_code::kHowRain;
            }
        }
        std::string why;
        if (delay >= 1 && minutes < neighbours_->war().params.reach_near_minutes) {
            why = late + "con lo que " + (you ? "tardasteis" : "tardaron") + " en salir, ya no había a quién alcanzar, y " + back;
        } else if (!heard && rain) {
            why = late + "con la lluvia no quedaba rastro que seguir, y " + back;
        } else if (!heard && gather) {
            why = late + "con una noche de ventaja y " + (you ? "lo que tardasteis en juntaros, " : "lo que tardaron en juntarse, ") +
                  "ya no había a quién alcanzar, y " + back;
        } else if (!heard) {
            why = late + "con una noche de ventaja, ya no había a quién alcanzar, y " + back;
        } else if (gather) {
            why = late + "mientras se juntaba gente, se alejaron demasiado, y " + back;
        } else {
            why = std::string(you ? "Salisteis de noche, pero no disteis con ellos, y " : "Salieron de noche, pero no dieron con ellos, y ") + back;
        }
        return line + why + danger;
    }
    // What followed, from the events of the same day: the clash (64)
    // and the heads back (55) of this conflict.
    const Event* clash = nullptr;
    Heads back{};
    for (const Event& f : w.events().between(e.day, e.day)) {
        if (f.kind == event_kind::kClash && f.subject == e.subject && f.object == e.object) clash = &f;
        if (f.kind == event_kind::kCompensationPaid && static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) == conflict_value::kReturned &&
            f.object == e.object && (static_cast<std::uint64_t>(f.value) >> 48) == (cid & 0xFFFF)) {
            for (std::size_t k = 0; k < back.size(); ++k) {
                back[k] += static_cast<std::int32_t>((static_cast<std::uint64_t>(f.value) >> (8 * k)) & 0xFF);
            }
        }
    }
    // 0085 (P1410): they dropped the cattle and ran (Iria, conflictos.md §17.12).
    const std::uint8_t met = chase_code::chase_encounter_of(e.value);
    if (met == chase_code::kLetRun || met == chase_code::kGoAfter) {
        const std::string dropped = line + they + ": al ver" + (you ? "os" : "los") + ", soltaron " + lo +
                                    " y echaron a correr monte arriba.";
        if (met == chase_code::kLetRun) {
            return dropped + (you ? " Los dejasteis ir: " : " Los dejaron ir: ") + lo + (count(stolen) == 1 ? " volvió" : " volvieron") +
                   " a casa." + danger;
        }
        // Iria §21.4 (4): the cattle dropped always comes back (return_heads
        // before the reach), so the three endings say it, as «dejarlos ir».
        const std::string home = " " + capital(lo) + (count(stolen) == 1 ? " volvió" : " volvieron") + " a casa.";
        if (clash == nullptr) {
            // P1430: without the cattle they ran faster; not reached, no blows.
            return dropped + (you ? " Fuisteis tras ellos, pero sin el ganado corrían más que vosotros y no los alcanzasteis."
                                  : " Fueron tras ellos, pero sin el ganado corrían más y no los alcanzaron.") +
                   home + danger;
        }
        if (chase_code::clash_yielded_of(clash->value) == chase_code::kTheirsYield) {
            return dropped + (you ? " Fuisteis tras ellos y hubo golpes; los cogisteis: eran " : " Fueron tras ellos y hubo golpes; los cogieron: eran ") +
                   fuera + "." + home + danger;
        }
        return dropped + (you ? " Fuisteis tras ellos y hubo golpes, pero se os escaparon." : " Fueron tras ellos y hubo golpes, pero se les escaparon.") +
               home + danger;
    }
    if (clash != nullptr) {
        if (chase_code::clash_yielded_of(clash->value) == chase_code::kTheirsYield) {
            return line + they + " y hubo golpes; " + fuera + " huyeron y dejaron " + lo + "." + danger;
        }
        return line + faced + (you ? " y hubo golpes, pero tuvisteis que volveros sin el ganado."
                                   : " y hubo golpes, pero los nuestros tuvieron que volverse sin el ganado.") + danger;
    }
    switch (chase_code::chase_encounter_of(e.value)) {
        case chase_code::kScare:
            return line + they + "; al ver que " + (you ? "erais" : "eran") + " tantos, " + fuera + " huyeron y dejaron " + lo + "." + danger;
        case chase_code::kTalk: {
            const std::int32_t n = count(stolen);
            const std::int32_t b = count(back);
            const std::string talked = you_lead ? "hablaste" : leader + " habló";
            if (n == 1) {
                return line + faced + "; " + talked + " con ellos y " +
                       (b == 0 ? std::string("no lo devolvieron.") : all_feminine(stolen) ? "la devolvieron." : "lo devolvieron.") + danger;
            }
            std::string rest;
            if (b > 0 && b < n && c != nullptr && c->house != kNobody && c->open()) {
                rest = " " + capital(conflict_house(c->house)) + " sigue reclamando lo que falta.";  // Q15
            }
            return line + faced + "; " + talked + " con ellos y devolvieron " + number_word(b, all_feminine(stolen)) + " de " +
                   number_word(n, all_feminine(stolen)) + "." + rest + danger;
        }
        case chase_code::kLetGo: {
            // «Eran más» when the thieves outnumbered the party (P1082, a rule of
            // the text): both numbers from the log, the thieves of the event 62
            // (the conflict's origin or, without it, the only theft of that
            // neighbour the night before) and who went of this event 63, so it
            // reads the same after loading. Without the thieves, nothing is said.
            std::int32_t thieves = theft != nullptr ? TheftValue::unpack(theft->value).thieves : 0;
            if (theft == nullptr) {
                std::int32_t found = 0;
                for (const Event& t : w.events().between(e.day - 1, e.day - 1)) {
                    if (t.kind != event_kind::kCattleTheft || t.subject == 0 || t.object != e.object) continue;
                    ++found;
                    thieves = TheftValue::unpack(t.value).thieves;
                }
                if (found != 1) thieves = 0;
            }
            const std::string back_home = you_lead ? "mandaste volver" : leader + " mandó volver";
            if (thieves == 0) return line + faced + ", pero " + back_home + "." + danger;
            if (thieves > went) return line + faced + ", pero eran más; " + back_home + "." + danger;
            return line + faced + ", pero " +
                   (you_lead ? std::string("no quisiste arriesgar a los demás y mandaste volver")
                    : you    ? leader + " no quiso arriesgar a los demás y mandó volver"
                             : leader + " no quiso arriesgar a los suyos y mandó volver") +
                   "." + danger;
        }
        default: return line + danger;
    }
}

// Whether the wound of `id` of `day` got infected: today's wounds of the
// conflicts, or the needs' while it heals.
bool TextGame::wound_infected(PersonId id, std::int64_t day, const ConflictSystem* source) const {
    if (source != nullptr && source->outputs_day() == day) {
        for (const WoundOut& o : source->wounds()) {
            if (o.person == id) return o.infected;
        }
    }
    if (needs_ != nullptr) {
        for (const NeedsSystem::WoundState& w : needs_->wounds()) {
            if (w.person == id) return w.infected;
        }
    }
    return false;
}

// «X murió de la herida que le hicieron ayer.», «X venía malherido y murió de camino.» (§16.5, P783).
std::string TextGame::violent_death_line(const Event& death) const {
    const std::string who = name_of(static_cast<PersonId>(death.subject));
    for (std::int64_t d = death.day; d >= std::max<std::int64_t>(0, death.day - 30); --d) {
        for (const Event& e : world_.events().between(d, d)) {
            if (e.kind != event_kind::kWound || e.subject != death.subject ||
                chase_code::wound_phase_of(e.value) != chase_code::kPhaseMortal) {
                continue;
            }
            if (chase_code::wound_on_way_of(e.value)) {
                const Person& p = world_.people().all()[death.subject - 1];
                return who + " venía " + (p.sex == Sex::Female ? "malherida" : "malherido") + " y murió de camino.";
            }
            return who + " murió de la herida que le hicieron " + days_ago(death.day - e.day) + ".";
        }
    }
    return who + " murió de una herida.";
}

// P1097 (Iria §20.11.6): the complaints for watching without a motive, for
// the days of the report: the first on day idle_days + 1, then every 28 days
// with what was lost. (day, line), never cut (P1098).
std::vector<std::pair<std::int64_t, std::string>> TextGame::stance_cost_lines(std::int64_t from, std::int64_t to) const {
    std::vector<std::pair<std::int64_t, std::string>> out;
    if (!war_on() || !neighbours_->stance_by_player()) return out;
    const std::uint8_t stance = neighbours_->stance();
    if (stance >= war_code::kStances || neighbours_->war().stances[stance].trust_week <= 0) return out;
    const std::int64_t idle = neighbours_->war().stances[stance].idle_days;
    const std::int64_t base = std::max(neighbours_->last_motive(), neighbours_->stance_day());
    for (std::int64_t d = std::max(from, base + idle + 1); d <= to; ++d) {
        const std::int64_t since = d - base;
        if (since == idle + 1) {
            out.emplace_back(d, "Las casas empiezan a quejarse: llevan " + days_words(idle) +
                                    " días velando sin que pase nada. Mientras siga así, confiarán un poco menos cada siete días.");
        } else if ((since - idle - 1) % 28 == 0) {
            out.emplace_back(d, "Siguen las quejas por velar sin motivo: la confianza de cada casa ha bajado " +
                                    std::to_string(neighbours_->stance_trust_cost(d)) + " desde que empezaron.");
        }
    }
    return out;
}

// «; velar sin motivo: −{n}» for the close of a season (P1097).
std::string TextGame::watch_cost_note(std::int64_t day) const {
    if (!war_on()) return {};
    const std::int32_t n = neighbours_->stance_trust_cost(day);
    return n > 0 ? "; velar sin motivo: −" + std::to_string(n) : std::string();
}

// The parte's line of an order of the war (800-803) applied or rejected
// (empty: the event's own line says it).
std::string TextGame::war_order_line(const Event& e) const {
    const bool applied = e.kind == event_kind::kOrderApplied;
    const std::uint32_t kind = applied ? static_cast<std::uint32_t>(e.value) : event_kind::order_kind_of(e.value);
    const Order* o = world_.orders().find(static_cast<OrderId>(e.subject));
    if (kind == order_kind::kRole) {
        if (o == nullptr || o->target < 1 || o->target > world_.people().size()) return {};
        const auto role = static_cast<std::uint8_t>(o->params[0]);
        const std::string who = unique_name(o->target);
        if (applied) {
            // Q12 (P1102): the last said for a person that day is the one told.
            for (const Order& later : world_.orders().all()) {
                if (later.id > o->id && later.day == o->day && later.kind == order_kind::kRole && later.target == o->target &&
                    later.status == OrderStatus::kApplied) {
                    return {};
                }
            }
            if (role >= war_code::kRoles) return who + " vuelve a lo de por defecto en el plan.";
            return who + " será " + kRoleSentence[role] + ": " +
                   (followed() ? std::string("lo pones tú.") : conflict_house(o->target) + " dijo que sí.");
        }
        const std::uint32_t reason = event_kind::order_reason_of(e.value);
        if (reason == order_reason::kDeclined && conflicts_ != nullptr && role < war_code::kRoles) {
            return capital(conflict_house(o->target)) + " dice que no: " + who + " no será " + kRoleSentence[role] + " (" +
                   role_no_words(o->target, conflicts_->role_answer(world_, o->target, role)) + ").";
        }
        if (reason == order_reason::kNotPossible) {
            return "orden " + std::to_string(e.subject) + " («" + order_kind_name(kind) + "»): rechazada; " + not_party_words(o->target) + ".";
        }
        return {};
    }
    if (applied) return {};  // 800, 802 and 803: the stance's and the chase's own lines
    const std::uint32_t reason = event_kind::order_reason_of(e.value);
    std::string why = order_reason_text(reason);
    if (reason == order_reason::kNotPossible) {
        why = kind == order_kind::kChase       ? "no hay robo de anoche que perseguir, o no hay dos que puedan salir."
              : kind == order_kind::kEncounter ? "no hay robo de anoche que perseguir, o con los de lejos no se habla."
                                               : why;
    }
    return "orden " + std::to_string(e.subject) + " («" + order_kind_name(kind) + "»): rechazada; " + why;
}

bool TextGame::followed() const {
    return prestige_ != nullptr && prestige_->enabled_for(castro_) && prestige_->rank(castro_) >= prestige_code::kFollowed;
}

// The house's «no» to an order 801 (§16.2.2, P445): Antía's words, for Iria.
std::string TextGame::role_no_words(PersonId id, std::uint8_t answer) const {
    (void)id;
    switch (answer) {
        case chase_code::kRoleIll: return "está en cama";
        case chase_code::kRoleBaby: return "tiene una criatura de pecho";  // Iria §20.11.1 (Q13: only the reason that applies)
        case chase_code::kRoleExpecting: return "espera una criatura";
        case chase_code::kRoleBirth: return "acaba de parir";
        case chase_code::kRoleNoArms: return "no queda nadie más en casa para los pequeños";
        default: return "no quiere";
    }
}

// 30 -> «treinta» (the days of the stance; number_word stops at twelve).
std::string TextGame::days_words(std::int64_t n) {
    if (n == 30) return "treinta";
    return number_word(static_cast<std::int32_t>(n), false);
}

// `postura` (P1097, P1102; Iria §20.11.6): who put it, the days without a
// motive and what it costs; with an order for tomorrow, the stance that
// order puts, its motive if it is a theft against us, and «(desde mañana,
// porque lo dices tú)» (Iria, tablón 19-12).
std::string TextGame::stance_words(std::uint8_t pending) const {
    const std::uint8_t now = neighbours_->stance();
    std::string text = kStanceWords[now];
    const std::int64_t today = world_.days_elapsed();
    const auto date = [&](std::int64_t day) { return format_date_es(date_from_days(world_.config().start_year, day)); };
    const bool alone = now == war_code::kAlert && !neighbours_->stance_by_player() && neighbours_->alert_until() >= today;
    if (alone && (neighbours_->keeps_alert() || pending == war_code::kAlert)) {
        // P1190 (Iria, 20-12): confirmed during «Atentos sola».
        return text + " (se puso sola por el robo, no cuesta confianza; hasta el " + date(neighbours_->alert_until()) +
               ", y después sigue porque lo dices tú)";
    }
    if (now == war_code::kAlert && neighbours_->stance_by_player() && pending >= war_code::kStances &&
        neighbours_->stance_trust_cost(today) == 0) {  // once it costs, the words with the cost (below)
        // P1190: kept when the term of «Atentos sola» ended (event 65 Atentos → Atentos, kEnd, that day).
        const std::int64_t since = neighbours_->stance_day();
        for (const Event& e : world_.events().between(since, since)) {
            if (e.kind == event_kind::kStanceChange && static_cast<SettlementId>(e.subject) == castro_ && e.object == war_code::kAlert &&
                (e.value & 0xFF) == war_code::kAlert && ((e.value >> 8) & 0xFF) == stance_reason::kEnd) {
                return text + ", por el robo (desde el " + date(since) + ", porque lo dices tú)";
            }
        }
    }
    if (pending < war_code::kStances) {
        text = kStanceWords[pending];
        if (pending != war_code::kCalm && neighbours_->last_motive() >= 0) {
            bool theft = false;
            for (const Event& e : world_.events().between(std::max<std::int64_t>(0, neighbours_->last_motive() - 1), today)) {
                theft = theft || (e.kind == event_kind::kCattleTheft && e.subject != 0);
            }
            if (theft) text += ", por el robo";
        }
        return text + " (desde mañana, porque lo dices tú)";
    }
    if (neighbours_->stance_by_player() && now != war_code::kCalm) {
        const Stance& s = neighbours_->war().stances[now];
        const std::int64_t days = today - std::max(neighbours_->last_motive(), neighbours_->stance_day());
        text += " (la pusiste tú";
        if (s.trust_week > 0) {
            const std::int32_t cost = neighbours_->stance_trust_cost(today);
            text += "; " + std::to_string(days) + (days == 1 ? " día" : " días") + " sin motivo: " +
                    (cost > 0 ? "−" + std::to_string(cost) + " por casa, y −" + std::to_string(s.trust_week) + " más cada siete días"
                              : "a los " + days_words(s.idle_days) + " empezará a costar confianza");
        }
        return text + ")";
    }
    if (now == war_code::kAlert && !neighbours_->stance_by_player()) {
        // The house of the last theft against us (the motive of «Atentos sola»).
        std::string casa;
        for (const Event& e : world_.events().between(std::max<std::int64_t>(0, neighbours_->last_motive() - 1), today)) {
            if (e.kind == event_kind::kCattleTheft && e.subject != 0) casa = conflict_house(static_cast<PersonId>(e.subject));
        }
        text += " (se puso sola" + (casa.empty() ? std::string() : " tras lo de " + casa) + "; no cuesta confianza";
        if (neighbours_->alert_until() >= today) {
            text += "; hasta el " + format_date_es(date_from_days(world_.config().start_year, neighbours_->alert_until()));
        }
        return text + ")";
    }
    return text;
}

// Q13: the one reason why someone cannot be of los que salen (or encabeza).
std::string TextGame::not_party_words(PersonId id) const {
    const Person& p = world_.people().all()[id - 1];
    const std::int64_t age = People::age_years(p, world_.days_elapsed());
    // Iria (20-12, E14): under the age to ask (pedir_edad_min, 14), a child;
    // up to pedir_joven_max, a «moza» or a «mozo» who may ask.
    const WarParams& wp = neighbours_->war().params;
    const bool woman = p.sex != Sex::Male;
    if (age < wp.ask_age_min) return woman ? "es una niña" : "es un niño";
    if (age <= wp.ask_young_max) return std::string(woman ? "a una moza de " : "a un mozo de ") + std::to_string(age) + " años solo si lo pide";
    if (woman) return "a una mujer solo si lo pide";
    if (needs_ != nullptr && !needs_->goes_out(id)) return "quien cojea no sale";
    return "no es de los que pueden salir";
}

// Q11 (Iria §20.11.8): «papel: Corollea [67], vigía», «perseguir: juntar cinco»…
std::string TextGame::war_order_words(const Order& o) const {
    static constexpr const char* kStances[] = {"tranquilos", "atentos", "en peligro", "cercados"};
    static constexpr const char* kRoles[war_code::kRoles] = {"sale", "puerta", "vigía", "guarda del ganado", "refugio",
                                                             "cura", "avisa", "encabeza"};
    const auto p0 = o.params[0];
    switch (o.kind) {
        case order_kind::kStance: return std::string("postura: ") + (p0 >= 0 && p0 < 4 ? kStances[p0] : "?");
        case order_kind::kRole: {
            const std::string who = o.target >= 1 && o.target <= world_.people().size() ? unique_name(o.target) : "?";
            return "papel: " + who + ", " + (p0 >= 0 && p0 < war_code::kRoles ? kRoles[p0] : "lo de por defecto");
        }
        case order_kind::kChase:
            return p0 == chase_code::kNow      ? "perseguir: ya"
                   : p0 == chase_code::kLeave  ? "perseguir: dejarlo"
                   : o.params[1] > 0           ? "perseguir: juntar " + number_word(static_cast<std::int32_t>(o.params[1]), false)
                                               : std::string("perseguir: juntar");
        case order_kind::kEncounter:
            return p0 == chase_code::kFight      ? "encuentro: pelear"
                   : p0 == chase_code::kTalk     ? "encuentro: hablar"
                   : p0 == chase_code::kScare    ? "encuentro: asustar"
                   : p0 == chase_code::kLetRun   ? "encuentro: dejarlos ir"
                   : p0 == chase_code::kGoAfter  ? "encuentro: ir tras ellos"
                                                 : "encuentro: dejarlo";
        default: return order_kind_name(o.kind);
    }
}

// postura, perseguir, encuentro, plan and papel (§16.2.4).
void TextGame::war_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (!war_on()) {
        out << "Sin los vecinos no hay robos que perseguir (la partida se empezó con --sin-vecinos).\n";
        return;
    }
    const WarData& war = neighbours_->war();
    const std::int64_t today = world_.days_elapsed();
    const auto send = [&](const OrderRequest& request) {
        const OrderId id = world_.submit_order(request);
        if (id == kNoOrder) {
            out << "La cola no admite esa orden.\n";
            return false;
        }
        record_order(request);
        (void)write_record(out);
        return true;
    };
    OrderRequest request;
    request.day = today + 1;
    if (command == "plan") {
        show_plan(out);
        return;
    }
    if (command == "postura") {
        // An order 800 already given for tomorrow (Q14, P1102).
        std::uint8_t pending = war_code::kStances;
        for (const Order& o : world_.orders().all()) {
            if (o.kind == order_kind::kStance && o.day == today + 1 && o.status == OrderStatus::kPending) {
                pending = static_cast<std::uint8_t>(o.params[0]);
            }
        }
        if (words.empty()) {
            out << "Postura: " << stance_words(pending) << ".\n  postura tranquilos | atentos | peligro\n";
            // P1596 (Iria §21.32): below ours, the relation with each neighbour, with its cause.
            const NeighbourData& nd = neighbours_->neighbours();
            std::string rows;
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                if (nd.neighbours[n].kind == neighbour_code::kGroup || !neighbours_->exists(world_, n, world_.date().year)) continue;
                const std::string kin = wedding_kin_line(n);  // CF18-b (Iria §18.12)
                const std::string bond = bond_line(n);        // P1790 (QA regalo R1)
                rows += "  " + capital(people(told_speech(nd, n))) + ": " + relation_words(n, true) + "." +
                        (bond.empty() ? std::string() : " " + bond) + (kin.empty() ? std::string() : " " + kin) + "\n";
            }
            if (!rows.empty()) out << "Con los vecinos:\n" << rows;
            return;
        }
        const std::string word = folded(words[0]);
        std::uint8_t stance = war_code::kStances;
        if (word == "tranquilos") stance = war_code::kCalm;
        if (word == "atentos") stance = war_code::kAlert;
        if (word == "peligro" || word == "en_peligro") stance = war_code::kDanger;
        if (stance == war_code::kStances) {
            out << "Di tranquilos, atentos o peligro.\n";
            return;
        }
        request.kind = order_kind::kStance;
        request.params[0] = stance;
        // P1190 (Iria, 20-12): «Atentos» during «Atentos sola» keeps it free until its term.
        const bool alone = neighbours_->stance() == war_code::kAlert && !neighbours_->stance_by_player() &&
                           neighbours_->alert_until() >= today;
        if (alone && stance == war_code::kAlert) {
            const std::string until = format_date_es(date_from_days(world_.config().start_year, neighbours_->alert_until()));
            if (neighbours_->keeps_alert() || pending == stance) {
                out << "Ya está dicho: Atentos seguirá después del " << until << ", porque lo dices tú.\n";
                return;
            }
            if (!send(request)) return;
            out << "Atentos sigue. Hasta el " << until << " sigue por el robo, sin coste; desde ese día seguirá porque lo dices tú, "
                << "y si pasan " << days_words(war.stances[war_code::kAlert].idle_days)
                << " días sin un robo, las casas te escucharán menos.\n";
            return;
        }
        if (pending == stance) {
            out << "Ya lo dijiste: desde mañana, " << kStanceWords[stance] << ".\n";
            return;
        }
        if (!send(request)) return;
        if (pending < war_code::kStances) {
            // Iria §20.11.7.
            out << "Cambias lo dicho: desde mañana, " << kStanceWords[stance] << " (no " << kStanceWords[pending] << ").\n";
            return;
        }
        const Stance& s = war.stances[stance];
        // Antía's words, for Iria.
        if (stance == war_code::kCalm) {
            out << "Desde mañana, Tranquilos: nadie vela y el ganado sale como siempre.\n";
        } else {
            out << "Desde mañana, " << kStanceWords[stance] << ": "
                << (stance == war_code::kAlert ? "alguien vela cada noche junto al encierro y el ganado se recoge antes y sale más tarde (algo menos de leche)."
                                               : "el ganado no sale y nadie va a trabajar lejos del castro.")
                << "\n";
            if (s.trust_week > 0) {
                out << "Si pasan " << days_words(s.idle_days) << " días sin un robo ni una cuenta abierta con los de fuera, las casas se quejan: "
                    << "cada siete días te escuchan " << s.trust_week << " menos.\n";
            }
        }
        return;
    }
    // perseguir and encuentro: the theft of tonight. P1476: with two thefts tonight,
    // the theft goes first by its number («perseguir 3 ya»), and an order never
    // falls on another theft.
    if (command == "perseguir" || command == "encuentro") {
        std::vector<const Chase*> chases = stop_chases(false);
        if (chases.empty()) chases = stop_chases(true);  // P1084: a forced «dejar»
        if (chases.empty()) {
            out << "No hay robo de esta noche que perseguir: se decide en la parada del robo, para el día siguiente.\n";
            return;
        }
        const Chase* chase = chases.size() == 1 ? chases.front() : nullptr;
        std::span<const std::string_view> rest = words;
        const std::string first = rest.empty() ? std::string() : folded(rest[0]);
        const bool order_word = first == "ya" || first == "juntar" || first == "dejar" || first == "pelear" || first == "hablar" ||
                                first == "asustar" || first == "dejarlos_ir" || first == "ir_tras_ellos";
        const std::string example = order_word ? first : command == "perseguir" ? std::string("ya") : std::string("pelear");
        const std::string count_words = number_word(static_cast<std::int32_t>(chases.size()), false);
        if (!rest.empty() && !order_word) {
            const std::optional<std::int64_t> n = number_of(rest[0]);
            const Chase* named = nullptr;
            for (const Chase* c : chases) {
                if (n && chase_number(*c) == *n) named = c;
            }
            if (named == nullptr) {
                const std::string list = theft_list_words(chases, command, example);
                if (!n) {
                    out << "«" << rest[0] << "» no es el número de ningún robo de esta noche." << (chases.size() > 1 ? " " + list : std::string()) << "\n";
                } else {
                    out << "Esta noche no hay ningún robo con el número " << *n << "." << (chases.size() > 1 ? " " + list : std::string()) << "\n";
                }
                return;
            }
            chase = named;
            rest = rest.subspan(1);
        }
        if (chase == nullptr) {
            out << "Esta noche hay " << count_words << " robos; di cuál con su número: " << theft_list_words(chases, command, example) << "\n";
            return;
        }
        const bool several = chases.size() > 1;
        request.target = several ? chase->house : 0;
        const std::string number = several ? std::to_string(chase_number(*chase)) + " " : std::string();
        if (rest.empty()) {
            out << (command == "perseguir" ? "perseguir " + number + "ya | juntar <n> | dejar\n" : "encuentro " + number + "pelear | hablar | asustar | dejar\n");
            return;
        }
        const std::string word = folded(rest[0]);
        if (command == "perseguir") {
            request.kind = order_kind::kChase;
            if (word == "ya") {
                request.params[0] = chase_code::kNow;
            } else if (word == "dejar") {
                request.params[0] = chase_code::kLeave;
            } else if (word == "juntar") {
                request.params[0] = chase_code::kGather;
                if (rest.size() >= 2) {
                    const std::optional<std::int64_t> n = number_of(rest[1]);
                    if (!n || *n < 2 || *n > war.params.party_max) {
                        out << "Juntar: de 2 a " << war.params.party_max << ".\n";
                        return;
                    }
                    request.params[1] = *n;
                }
            } else {
                out << "perseguir " << number << "ya | juntar <n> | dejar\n";
                return;
            }
            // P1533 (Iria §21.26.1): who moves from one theft to the other with this order.
            std::string moved;
            if (several) {
                for (const Chase& after : conflicts_->preview_night(world_, *chase, static_cast<std::uint8_t>(request.params[0]),
                                                                    static_cast<std::uint8_t>(request.params[1]))) {
                    for (const PersonId id : after.members) {
                        for (const Chase* before : chases) {
                            if (before->origin == after.origin ||
                                std::find(before->members.begin(), before->members.end(), id) == before->members.end()) {
                                continue;
                            }
                            moved += unique_name(id) + " va ahora tras el robo " + std::to_string(chase_number(after)) + ", no tras el " +
                                     std::to_string(chase_number(*before)) + ".\n";
                        }
                    }
                }
            }
            if (!send(request)) return;
            out << moved;
            // Antía's words, for Iria.
            // P1476 (Iria §21.19.4): with more than one theft tonight, the house robbed.
            const std::string them = several ? "los que robaron a " + conflict_house(chase->house) : std::string("ellos");
            if (word == "dejar") {
                out << (several ? "Nadie saldrá tras " + them + ": esa casa lo reclamará.\n"
                                : "Nadie saldrá tras ellos: " + conflict_house(chase->house) + " lo reclamará.\n");
            } else if (word == "ya") {  // Iria (20-12, E15)
                out << "Salen tras " << them << (chase->heard ? " esta noche, en cuanto se oyó" : " al alba")
                    << " (si hay dos que puedan ir; si no, nadie sale).\n";
            } else {
                // P1189 (Iria, 20-12).
                const Chase p = conflicts_->preview(world_, *chase, chase_code::kGather, static_cast<std::uint8_t>(request.params[1]));
                out << (several ? "Para lo de " + conflict_house(chase->house) + ": " : std::string()) << gather_answer(static_cast<std::int32_t>(p.members.size()), ya_count(world_, *conflicts_, *chase), p.delay,
                                     chase->neighbour, false)
                    << "\n";
            }
            return;
        }
        request.kind = order_kind::kEncounter;
        const bool near = !talk_closed(*chase, *conflicts_, world_);  // 0085: far only if the trail says who
        if (word == "pelear") {
            request.params[0] = chase_code::kFight;
        } else if (word == "hablar") {
            if (!near) {
                out << "Con " << people(told_speech(neighbours_->neighbours(), chase->neighbour)) << " no se habla: son de lejos.\n";
                return;
            }
            request.params[0] = chase_code::kTalk;
        } else if (word == "asustar") {
            request.params[0] = chase_code::kScare;
        } else if (word == "dejar") {
            request.params[0] = chase_code::kLetGo;
        } else if (word == "dejarlos_ir") {  // 0085 (P1410): if they drop the cattle and run
            request.params[0] = chase_code::kLetRun;
        } else if (word == "ir_tras_ellos") {
            request.params[0] = chase_code::kGoAfter;
        } else {
            out << "encuentro pelear | hablar | asustar | dejar   (si se plantan)\n"
                << "encuentro dejarlos-ir | ir-tras-ellos   (si sueltan el ganado y echan a correr)\n";
            return;
        }
        if (!send(request)) return;
        if (word == "dejarlos_ir" || word == "ir_tras_ellos") {
            out << (word == "dejarlos_ir" ? "Si los alcanzan y sueltan el ganado, los dejarán ir: el ganado vuelve a casa.\n"
                                          : "Si los alcanzan y sueltan el ganado, irán tras ellos para ver quiénes son (puede haber golpes).\n");
            return;
        }
        out << (word == "pelear"    ? "Si los alcanzan, van a por el ganado aunque haya golpes.\n"
                : word == "hablar"  ? "Si los alcanzan, se habla con ellos: devolverán al menos la mitad, y lo demás se reclamará.\n"
                : word == "asustar" ? "Si los alcanzan y son bastantes más, intentarán asustarlos para que suelten el ganado (pueden plantarse, y entonces habrá golpes); si no son bastantes más, decide quien encabeza.\n"
                                    : "Si los alcanzan, se vuelven sin pelear.\n");
        return;
    }
    // papel <persona> <papel>
    if (words.size() < 2) {
        out << role_usage() << "\n";
        return;
    }
    const std::vector<PersonId> found = find_people(words[0]);
    if (found.size() != 1) {
        out << (found.empty() ? "No encuentro a «" : "Hay varias personas que se llaman «") << words[0]
            << (found.empty() ? "»." : "»: di su número.") << "\n";
        return;
    }
    const PersonId id = found.front();
    const std::string role_word = folded(words[1]);
    std::uint8_t role = war_code::kRoles + 1;
    for (std::uint8_t r = 0; r < war_code::kRoles; ++r) {
        if (role_word == kRoleTyped[r] || (r == war_code::kRoleLookout && role_word == "vigias")) role = r;
    }
    if (role_word == "defecto") role = war_code::kRoles;
    if (role < war_code::kRoles && role_idle(role) && !options_.details) role = war_code::kRoles + 1;  // P1326: not offered yet
    if (role > war_code::kRoles) {
        out << (options_.details ? "Los papeles: salen, vigia, cura, avisa, encabeza, puerta, ganado, refugio; «defecto» lo devuelve a lo de por defecto.\n"
                                 : "Los papeles: salen, vigia, cura, avisa, encabeza; «defecto» lo devuelve a lo de por defecto.\n");
        return;
    }
    const std::uint32_t fits = conflicts_->role_fits(world_, id, role);
    if (fits == order_reason::kInvalidTarget) {
        const Person& p = world_.people().all()[id - 1];
        if (p.is_dead() || p.home != castro_ || role >= war_code::kRoles) {
            out << unique_name(id) << (p.is_dead() ? " ha muerto" : " no vive en " + settlement_name(castro_)) << ".\n";
        } else {
            out << unique_name(id) << " no puede ser " << kRoleSentence[role] << ": no tiene la edad.\n";
        }
        return;
    }
    if (fits == order_reason::kNotPossible) {
        out << unique_name(id) << " no puede ser " << kRoleSentence[role] << ": " << not_party_words(id) << ".\n";
        return;
    }
    if (role < war_code::kRoles && !followed()) {
        // The sure «no» of the house (§16.2.2): the same definition as the core.
        const std::uint8_t answer = conflicts_->role_answer(world_, id, role);
        if (answer == chase_code::kRoleIll || answer == chase_code::kRoleBaby || answer == chase_code::kRoleNoArms ||
            answer == chase_code::kRoleExpecting || answer == chase_code::kRoleBirth) {
            out << capital(conflict_house(id)) << " dirá que no: " << role_no_words(id, answer) << ".\n";
            return;
        }
    }
    request.kind = order_kind::kRole;
    request.target = id;
    request.params[0] = role;
    // Q12 (P1102; Iria §20.11.7): a second role for the same person tomorrow replaces the first.
    std::uint8_t before = war_code::kRoles + 1;
    for (const Order& o : world_.orders().all()) {
        if (o.kind == order_kind::kRole && o.target == id && o.day == today + 1 && o.status == OrderStatus::kPending) {
            before = static_cast<std::uint8_t>(o.params[0]);
        }
    }
    if (before == role) {
        out << "Ya se lo has pedido para mañana.\n";
        return;
    }
    if (!send(request)) return;
    if (before < war_code::kRoles && role < war_code::kRoles) {
        static constexpr const char* kStop[war_code::kRoles] = {"ser de los que salen", "ser de la puerta", "ser vigía",
                                                                 "guardar el ganado", "llevar a los pequeños al refugio",
                                                                 "ser quien cura", "ser quien avisa a los parientes", "encabezar"};
        static constexpr const char* kNow[war_code::kRoles] = {"es de los que salen", "es de la puerta", "es vigía",
                                                                "guarda el ganado", "lleva a los pequeños al refugio",
                                                                "es quien cura", "es quien avisa a los parientes", "encabeza"};
        out << unique_name(id) << " deja de " << kStop[before] << ": ahora " << kNow[role] << ".\n";
    }
    if (role == war_code::kRoles) {
        out << "Mañana " << unique_name(id) << " vuelve a lo de por defecto en el plan.\n";
    } else if (followed()) {
        out << "Mañana " << unique_name(id) << " será " << kRoleSentence[role] << ": te siguen, no hace falta pedírselo.\n";
    } else {
        out << "Se lo pides a " << conflict_house(id) << ": mañana dirá si " << unique_name(id) << " será " << kRoleSentence[role] << ".\n";
    }
}

// plan (P1042): each role with its people; what the core puts by default
// carries «(por defecto)», what the player gave does not.
void TextGame::show_plan(std::ostream& out) const {
    const auto plan = conflicts_->plan(world_);
    out << "EL PLAN SI VIENEN · " << settlement_name(castro_) << " · postura: " << kStanceWords[neighbours_->stance()] << "\n";
    for (const std::uint8_t r : {war_code::kRoleLeader, war_code::kRoleParty, war_code::kRoleLookout, war_code::kRoleHealer,
                                 war_code::kRoleRunner, war_code::kRoleGate, war_code::kRoleHerd, war_code::kRoleRefuge}) {
        // P1326: the roles that do not count yet are not shown (in --pruebas, «(sin efecto aún)»).
        const bool idle = role_idle(r);
        if (idle && !options_.details) continue;
        std::vector<std::string> given;
        std::vector<std::string> by_default;
        for (const PersonId id : plan[r]) {
            (conflicts_->role_given(id) == r ? given : by_default).push_back(unique_name(id));
        }
        std::string line = std::string("  ") + kRoleWords[r] + ": ";
        if (r == war_code::kRoleLeader && !plan[r].empty()) {
            // P1091 (Iria §20.11.3): how the leader is, in words.
            const std::uint8_t ch = conflicts_->character(world_, plan[r].front());
            const bool woman = world_.people().all()[plan[r].front() - 1].sex == Sex::Female;
            const std::string how = ch == 1 ? (woman ? " (atrevida)" : " (atrevido)") : ch == 2 ? " (prudente)" : "";
            (conflicts_->role_given(plan[r].front()) == r ? given : by_default).back() += how;
        }
        if (given.empty() && by_default.empty()) {
            line += "nadie";
        } else {
            line += join(given);
            if (!by_default.empty()) {
                // QA 0082 (17): «Vecius (prudente, por defecto)», not two brackets in a row.
                std::string names = join(by_default);
                if (by_default.size() == 1 && !names.empty() && names.back() == ')') names.insert(names.size() - 1, ", por defecto");
                else names += " (por defecto)";
                line += std::string(given.empty() ? "" : "; ") + names;
            }
        }
        out << line << (idle ? " (sin efecto aún)" : "") << "\n";
    }
    out << "  " << role_usage() << "\n";
    if (options_.details) out << "  Hoy solo cuentan quien encabeza, los que salen, los vigías y quien cura; los demás, cuando haya asaltos.\n";
}

// P1326: the gate, the herd's guard and the refuge have no effect until there are assaults.
bool TextGame::role_idle(std::uint8_t role) {
    return role == war_code::kRoleGate || role == war_code::kRoleHerd || role == war_code::kRoleRefuge;
}

std::string TextGame::role_usage() const {
    return options_.details ? "papel <persona> salen|vigia|cura|avisa|encabeza|puerta|ganado|refugio|defecto"
                            : "papel <persona> salen|vigia|cura|avisa|encabeza|defecto";
}

// The war of --pruebas (§16.5): the stance with its reason and days, the
// watch, the parties with the chance to catch them, the wounds and the sequels.
void TextGame::war_test_view(std::ostream& out) const {
    if (!war_on()) return;
    const std::int64_t today = world_.days_elapsed();
    out << "Guerra (pruebas, ADR 0063 §16): postura " << kStanceWords[neighbours_->stance()]
        << (neighbours_->stance_by_player() ? " (orden)" : " (sola o de partida)") << " desde el día " << neighbours_->stance_day()
        << " · sola hasta " << neighbours_->alert_until() << " · último motivo " << neighbours_->last_motive()
        << " · confianza que cuesta hoy " << neighbours_->stance_trust_cost(today) << "\n";
    if (agenda_ != nullptr && agenda_->watcher() != kNobody) out << "  vigía de esta noche: " << name_of(agenda_->watcher()) << "\n";
    for (const Chase& c : conflicts_->chases()) {
        out << "  partida del robo del día " << c.theft_day << " (" << kNeighbourIds[c.neighbour] << "): modo " << int{c.mode}
            << (c.ordered ? " (orden)" : "") << " · encuentro " << int{c.encounter} << " · retraso " << int{c.delay}
            << " · franjas " << int{c.slots} << " · ladrones " << int{c.thieves} << " · encabeza "
            << (c.leader != kNobody ? name_of(c.leader) : std::string("nadie")) << " ·";
        for (const PersonId id : c.members) out << " " << id;
        out << "\n";
    }
    for (const ConflictSystem::PartyAsk& a : conflicts_->party_asks()) {
        out << "  va por pedirlo: " << name_of(a.who) << " (robo del día " << a.theft_day << ")\n";
    }
    if (needs_ != nullptr) {
        for (const NeedsSystem::WoundState& w : needs_->wounds()) {
            out << "  herida: " << name_of(w.person) << " · " << kWoundIds[w.type] << (w.infected ? " infectada" : "") << " · "
                << w.days << " días (" << w.bed_days << " en cama)\n";
        }
        for (const NeedsSystem::SequelState& q : needs_->sequels()) {
            out << "  secuela: " << name_of(q.person) << " ·";
            for (std::uint8_t k = 0; k < war_code::kSequels; ++k) {
                if ((q.mask & (1U << k)) != 0) out << " " << kSequelIds[k];
            }
            out << "\n";
        }
    }
}

// «cojea», «mano torpe», «pecho flojo» for «gente» (empty if none).
std::string TextGame::sequel_words(PersonId id) const {
    if (needs_ == nullptr) return {};
    const std::uint8_t mask = needs_->sequels_of(id);
    std::vector<std::string> parts;
    if ((mask & (1U << war_code::kLame)) != 0) parts.emplace_back("cojea");
    if ((mask & (1U << war_code::kClumsyHand)) != 0) parts.emplace_back("mano torpe");
    if ((mask & (1U << war_code::kWeakChest)) != 0) parts.emplace_back("pecho flojo");
    return join(parts);
}

std::uint8_t TextGame::chase_activity() const {
    if (agenda_ == nullptr) return agenda_code::kNone;
    const Activity* a = agenda_->data().find_activity("perseguir");
    return a == nullptr ? agenda_code::kNone : static_cast<std::uint8_t>(a - agenda_->data().activities.data());
}

bool TextGame::in_party(std::size_t slot) const {
    if (led_ == kNobody || conflicts_ == nullptr || !conflicts_->defence_on()) return false;
    for (const Chase& raw : conflicts_->chases()) {
        if (raw.theft_day != world_.days_elapsed()) continue;
        // QA 2 of the theft, point 2: the party as her decisions leave it («perseguir dejar»: nobody goes).
        const Chase c = decided_chase(raw);
        if (((c.slots >> slot) & 1U) == 0) continue;
        if (std::find(c.members.begin(), c.members.end(), led_) != c.members.end()) return true;
    }
    return false;
}

// Iria §19.4.1: in Una vida a theft nobody heard is told at dawn, not in its
// night (from the log of the real world, last night = its today): one line per
// theft of her castro, unless she goes with its party (party_dawn_line says it).
std::string TextGame::theft_dawn_line() const {
    if (led_ == kNobody || conflicts_ == nullptr || neighbours_ == nullptr || !conflicts_->defence_on()) return {};
    const NeighbourData& nd = neighbours_->neighbours();
    const std::span<const Person> all = world_.people().all();
    const std::int64_t night = world_.days_elapsed();
    std::string lines;
    for (const Event& e : world_.events().between(night, night)) {
        if (e.kind != event_kind::kCattleTheft || e.subject == 0 || e.object >= nd.neighbours.size()) continue;
        if (e.subject > all.size() || all[e.subject - 1].home != castro_) continue;
        const TheftValue v = TheftValue::unpack(e.value);
        const Heads heads = theft_heads(v);
        if (v.heard || count(heads) == 0) continue;
        bool going = false;
        for (const Chase& c : conflicts_->chases()) {
            going = going || (c.theft_day == night && c.house == static_cast<PersonId>(e.subject) &&
                              std::find(c.members.begin(), c.members.end(), led_) != c.members.end());
        }
        if (going) continue;
        // 0085 (P1413): the trail as the castro knows it.
        lines += (lines.empty() ? "" : "\n") + std::string("Al alba, a ") + conflict_house(static_cast<PersonId>(e.subject)) + " le " +
                 (count(heads) == 1 ? "falta " : "faltan ") + the_heads(heads) + "; " +
                 dawn_trail_words(*conflicts_, world_, static_cast<std::int64_t>(&e - world_.events().events().data()), false) + ".";
    }
    return lines;
}

// Antía's words, for Iria.
std::string TextGame::party_dawn_line() const {
    if (led_ == kNobody || conflicts_ == nullptr || !conflicts_->defence_on()) return {};
    const Chase* deciding = lead_stop().chase;  // P1100: the stop says it
    for (const Chase& raw : conflicts_->chases()) {
        if (&raw == deciding) continue;
        const Chase c = decided_chase(raw);  // P1100: what she said the night before
        if (c.theft_day != world_.days_elapsed() || std::find(c.members.begin(), c.members.end(), led_) == c.members.end()) continue;
        const std::string fuera = people(told_speech(neighbours_->neighbours(), c.neighbour));
        // Iria (20-12, E3): at dawn, «anoche», in the past.
        const std::string what = "Anoche " + fuera + " se llevaron " + the_heads(c.heads) + " de " + conflict_house(c.house);
        if (c.heard && c.mode == chase_code::kNow) {
            // Iria (20-12, E9): they went out the night of the theft.
            std::vector<std::string> with;
            if (c.leader == led_) {
                for (const PersonId id : c.members) {
                    if (id != led_) with.push_back(unique_name(id));
                }
            } else {
                with.push_back(unique_name(c.leader));
            }
            return what + ": en cuanto se oyó, saliste tras ellos" + (with.empty() ? std::string() : " con " + join(with)) +
                   ", y al alba seguís el rastro.";
        }
        if (c.leader == led_) {
            // Iria §20.11.10: «Sales tras ellos con {nombres}.»
            std::vector<std::string> names;
            for (const PersonId id : c.members) {
                if (id != led_) names.push_back(unique_name(id));
            }
            if (c.mode == chase_code::kGather) {  // P1100, said the night before (Antía's words, for Iria)
                return what + ": juntas gente para salir " + (c.delay >= 2 ? "por la tarde" : "a media mañana") +
                       (names.empty() ? std::string() : " con " + join(names)) + ".";
            }
            return what + ": sales tras ellos" + (names.empty() ? std::string() : " con " + join(names)) + ".";
        }
        if (c.mode == chase_code::kGather) {  // Iria (tablón 19-12)
            return what + ": " + unique_name(c.leader) + " junta gente para salir " + (c.delay >= 2 ? "por la tarde" : "a media mañana") +
                   "; vas con ellos.";
        }
        return what + ": sales tras ellos con " + unique_name(c.leader) + ".";
    }
    return {};
}


// P1189: how many would go with «ya» (0 when «ya» is not possible: nobody
// heard the theft); one definition, the core's preview, for both modes.
std::int32_t TextGame::ya_count(const World& w, const ConflictSystem& cs, const Chase& c) {
    if (!c.heard) return 0;
    const Chase p = cs.preview(w, c, chase_code::kNow, 0);
    return p.can ? static_cast<std::int32_t>(p.members.size()) : 0;
}

// P1189 (Iria, 20-12): the stop's «juntar» with the number worth asking for.
std::string TextGame::gather_hint(std::int32_t m, bool you) const {
    const std::int32_t most = neighbours_->war().params.party_max;
    if (m == 0) return std::string("(de dos a ") + number_word(most, false) + (you ? "; salís más tarde)" : "; salen más tarde)");
    if (m >= most) return std::string("(no da más gente: con «ya» ya ") + (you ? "vais " : "van ") + number_word(most, false) + ")";
    return "(para ir más, de " + number_word(m + 1, false) + " a " + number_word(most, false) +
           (you ? "; salís más tarde)" : "; salen más tarde)");
}

// P1189 (Iria, 20-12): what «juntar N» answers.
std::string TextGame::gather_answer(std::int32_t n, std::int32_t m, std::uint8_t delay, std::uint8_t neighbour, bool you) const {
    const std::int32_t most = neighbours_->war().params.party_max;
    const std::string nn = number_word(n, false);
    if (m > 0 && n <= m) {
        const std::string mm = number_word(m, false);
        if (m + 1 > most) {
            return you ? "Juntas a " + nn + ", pero con «ya» ya vais " + mm + ": juntar no os da más gente, solo salís más tarde."
                       : "Juntarán a " + nn + ", pero con «ya» ya van " + mm + ": juntar no les da más gente, solo salen más tarde.";
        }
        const std::string more = number_word(m + 1, false);
        return you ? "Juntas a " + nn + ", pero con «ya» saldríais ahora " + mm + ": no ganáis gente, solo salís más tarde. Para ir más, juntar " +
                         more + " o más."
                   : "Juntarán a " + nn + ", pero con «ya» saldrían ahora " + mm + ": no ganan gente, solo salen más tarde. Para ir más, juntar " +
                         more + " o más.";
    }
    if (you) {
        return "Juntas a " + nn + " y salís " + (delay >= 2 ? "por la tarde" : "a media mañana") + ": vais más, pero os sacan más ventaja.";
    }
    // QA 2 of the theft, point 1 (Iria §21.12.1): without the name.
    (void)neighbour;
    return "Se junta a " + nn + " y salen más tarde: van más, pero les sacan más ventaja.";
}

// Iria (20-12, E9): the night of a theft heard, she goes with a party she
// does not lead (or her house is robbed and nobody goes): from the copy.
std::string TextGame::party_night_line() const {
    if (!vida() || led_ == kNobody || copy_ == nullptr || copy_systems_.conflicts == nullptr ||
        !copy_systems_.conflicts->defence_on()) {
        return {};
    }
    for (const Chase& c : copy_systems_.conflicts->chases()) {
        if (c.theft_day != copy_->days_elapsed() || !c.heard || !c.can || c.leader == kNobody || c.leader == led_) continue;
        const bool goes = std::find(c.members.begin(), c.members.end(), led_) != c.members.end();
        const std::string leader = unique_name(c.leader);
        const bool she = copy_->people().all()[c.leader - 1].sex == Sex::Female;
        if (c.mode == chase_code::kNow && goes) {
            return leader + " sale tras ellos ahora mismo, sin esperar al alba; vas con " + (she ? "ella." : "él.");
        }
        if (c.mode == chase_code::kGather && goes) {
            return leader + " juntará gente al alba para salir " + (c.delay >= 2 ? "por la tarde" : "a media mañana") + "; irás con ellos.";
        }
        if (c.mode == chase_code::kLeave && conflict_house(c.house) == "tu casa") {
            return leader + " dice que no se sale tras ellos: tu casa lo reclamará.";
        }
    }
    return {};
}

// Iria (20-12, E17): «Nadie sale tras ellos: X lo reclamará.» and «X reclama
// a … que se llevaron.» in the same parte become one line.
void TextGame::merge_claim_lines(std::vector<std::string>& lines) {
    const std::string head = "Nadie sale tras ellos: ";
    const std::string tail = " lo reclamará.";
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& l = lines[i];
        if (l.rfind(head, 0) != 0 || l.size() < head.size() + tail.size() || l.compare(l.size() - tail.size(), tail.size(), tail) != 0) {
            continue;
        }
        const std::string casa = l.substr(head.size(), l.size() - head.size() - tail.size());
        const std::string claim = capital(casa) + " reclama a ";
        for (std::size_t j = 0; j < lines.size(); ++j) {
            if (j == i || lines[j].rfind(claim, 0) != 0) continue;
            lines[i] = head + casa + lines[j].substr(capital(casa).size());
            lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(j));
            return;
        }
    }
}

// ---- P1100 (P1183; Iria §20.11.10): in Una vida, deciding the chase you lead.

TextGame::LeadStop TextGame::lead_stop() const {
    LeadStop s;
    if (!vida() || led_ == kNobody || neighbours_ == nullptr || !neighbours_->enabled()) return s;
    if (slot_ >= agenda_code::kSlots) {
        // The night of the day lived: a theft heard can be chased tonight.
        const ConflictSystem* cs = copy_systems_.conflicts;
        if (copy_ == nullptr || cs == nullptr || !cs->defence_on()) return s;
        for (const Chase& c : cs->chases()) {
            if (c.theft_day != copy_->days_elapsed() || !c.can || !c.heard || c.leader != led_) continue;
            s.chase = &c;
            s.world = copy_.get();
            s.conflicts = cs;
            s.agenda = copy_systems_.agenda;
            s.order_day = copy_->days_elapsed() + 1;
            s.night = true;
            return s;
        }
        return s;
    }
    // At dawn, before living anything: last night's theft, from the real world.
    if (slot_ != agenda_code::kMorning || conflicts_ == nullptr || !conflicts_->defence_on()) return s;
    for (const Chase& c : conflicts_->chases()) {
        if (c.theft_day != world_.days_elapsed() || !c.can || c.leader != led_) continue;
        if (c.heard && lead_night_seen_ == c.theft_day) continue;  // decided (or not) the night it was heard
        s.chase = &c;
        s.world = &world_;
        s.conflicts = conflicts_;
        s.agenda = agenda_;
        s.order_day = world_.days_elapsed() + 1;
        return s;
    }
    return s;
}

bool TextGame::lead_stop_today() const {
    if (!vida() || led_ == kNobody || conflicts_ == nullptr || !conflicts_->defence_on()) return false;
    for (const Chase& c : conflicts_->chases()) {
        // E4 (Uxía's QA 2): a stop already seen the night of the theft does not cut again.
        if (c.heard && lead_night_seen_ == c.theft_day) continue;
        if (c.theft_day == world_.days_elapsed() && c.can && c.leader == led_) return true;
    }
    return false;
}

// E3 (Uxía's QA 2; P1186): at dawn the theft was last night. Words until Iria fixes them.
std::string TextGame::lead_cut_words() const {
    bool heard = false;
    if (conflicts_ != nullptr) {
        for (const Chase& c : conflicts_->chases()) {
            if (c.theft_day == world_.days_elapsed() && c.can && c.leader == led_) heard = heard || c.heard;
        }
    }
    return heard ? "(Se corta el tiempo: anoche se oyó que se llevaban ganado, y encabezas tú.)"
                 : "(Se corta el tiempo: al alba se ve que anoche se llevaron ganado, y encabezas tú.)";
}

std::string TextGame::lead_prompt() const { return lead_stop().chase != nullptr ? "perseguir · encuentro · " : ""; }

Chase TextGame::decided_chase(const Chase& c) const {
    if (!vida() || conflicts_ == nullptr) return c;
    const auto preview = [&](const std::array<std::int64_t, kOrderParams>& q) {
        return conflicts_->preview(world_, c, static_cast<std::uint8_t>(q[0]), static_cast<std::uint8_t>(q[1]));
    };
    // Said at dawn (her decisions of today), or the night before (already in the queue).
    for (auto it = decisions_.rbegin(); it != decisions_.rend(); ++it) {
        if (it->kind == order_kind::kChase && it->day == c.theft_day + 1 && it->target == c.house) return preview(it->params);
    }
    const std::span<const Order> all = world_.orders().all();
    for (auto it = all.rbegin(); it != all.rend(); ++it) {
        if (it->kind == order_kind::kChase && it->day == c.theft_day + 1 && it->target == c.house &&
            it->status == OrderStatus::kPending) {
            return preview(it->params);
        }
    }
    return c;
}

void TextGame::show_lead_stop(std::ostream& out) {
    const LeadStop s = lead_stop();
    if (s.chase == nullptr) return;
    if (s.night) lead_night_seen_ = s.chase->theft_day;
    lead_stop_text(s, out);
}

void TextGame::lead_stop_text(const LeadStop& s, std::ostream& out) const {
    if (s.chase == nullptr) return;
    const Chase& c = *s.chase;
    const std::string fuera = people(told_speech(neighbours_->neighbours(), c.neighbour));
    // E3 (P1186): at dawn, «anoche» (words until Iria fixes them).
    // QA 2 of the theft, point 11: the theft nobody heard, titled as in El común (P1450).
    out << (s.night ? "\nROBO DE ESTA NOCHE · " : "\nROBO DE ANOCHE · ") << capital(conflict_house(c.house)) << " · " << the_heads(c.heads)
        << " · " << (s.night || c.heard ? "" : "nadie lo oyó; al alba: ") << stop_trail_words(c, *s.conflicts, *s.world)
        << (s.night ? " (se oyó: aún se puede salir tras ellos esta noche)"
            : c.heard ? " (se oyó de noche)"
                      : "")
        << " · Encabezas tú.\n";
    out << stop_default_lines(c, true, *s.world, *s.conflicts, s.agenda, s.night);
    const PersonId cure = s.conflicts->healer(*s.world);
    if (cure != kNobody && cure != led_ && c.mode != chase_code::kLeave &&
        s.conflicts->go_block(*s.world, cure) == chase_code::kGoes &&
        std::find(c.members.begin(), c.members.end(), cure) == c.members.end()) {
        out << "  " << unique_name(cure) << " se queda para curar a los que vuelvan.\n";
    }
    out << stop_risk_lines(c, *s.world, *s.conflicts, true);
    // What she has said already (the last one counts, Q12): from tonight's or today's decisions.
    for (const OrderRequest& r : decisions_) {
        if ((r.kind != order_kind::kChase && r.kind != order_kind::kEncounter) || r.day != s.order_day) continue;
        Order o;
        o.kind = r.kind;
        o.target = r.target;
        o.params = r.params;
        out << "  Ya has dicho «" << war_order_words(o) << "».\n";
    }
    const bool near = !talk_closed(c, *s.conflicts, *s.world);  // 0085: far only if the trail says who
    out << "  perseguir ya | perseguir juntar <n> " << gather_hint(ya_count(*s.world, *s.conflicts, c), true) << " | perseguir dejar\n"
        << "  encuentro pelear | " << (near ? "hablar | " : "") << "asustar | dejar   (qué harás si los alcanzáis; si no dices nada, "
        << "lo decide tu carácter)\n"
        << "  encuentro dejarlos-ir | ir-tras-ellos   (si al veros sueltan el ganado y echan a correr; si no dices nada, los dejáis ir)\n";
    if (near) out << "  " << kKinNote << "\n";  // P1462 (Iria §21.12.2)
    if (!near) out << "  Con " << fuera << " no se habla: son de lejos.\n";
}

void TextGame::lead_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    const LeadStop s = lead_stop();
    if (s.chase == nullptr) {
        // Someone else leads the party of tonight's theft (or of last night's, at dawn).
        const ConflictSystem* cs = slot_ >= agenda_code::kSlots ? copy_systems_.conflicts : conflicts_;
        const std::int64_t night = slot_ >= agenda_code::kSlots && copy_ != nullptr ? copy_->days_elapsed() : world_.days_elapsed();
        PersonId other = kNobody;
        if (cs != nullptr && cs->defence_on()) {
            for (const Chase& c : cs->chases()) {
                // E6 (Uxía's QA 2): at night, a theft nobody heard is not known yet.
                if (slot_ >= agenda_code::kSlots && !c.heard) continue;
                if (c.theft_day == night && c.can && c.leader != kNobody && c.leader != led_) other = c.leader;
            }
        }
        // Antía's words, for Iria.
        if (other != kNobody) {
            out << "Eso lo decide " << unique_name(other) << ", que encabeza.\n";
        } else {
            out << "No hay ningún robo que perseguir ahora.\n";
        }
        return;
    }
    const Chase& c = *s.chase;
    const WarParams& w = neighbours_->war().params;
    const bool near = !talk_closed(c, *s.conflicts, *s.world);  // 0085: far only if the trail says who
    if (words.empty()) {
        out << (command == "perseguir" ? "perseguir ya | juntar <n> | dejar\n"
                                       : std::string("encuentro pelear | ") + (near ? "hablar | " : "") + "asustar | dejar\n");
        return;
    }
    // E12 (Uxía's QA 2): no word of more («perseguir ya Vecius»): here there is only one party.
    const std::size_t most = command == "perseguir" && folded(words[0]) == "juntar" ? 2 : 1;
    if (words.size() > most) {
        out << (command == "perseguir" ? "perseguir ya | juntar <n> | dejar\n"
                                       : std::string("encuentro pelear | ") + (near ? "hablar | " : "") + "asustar | dejar\n");
        return;
    }
    OrderRequest request;
    request.day = s.order_day;
    request.target = c.house;
    const std::string word = folded(words[0]);
    std::string said;  // Antía's words, for Iria
    if (command == "perseguir") {
        request.kind = order_kind::kChase;
        if (word == "ya") {
            request.params[0] = chase_code::kNow;
            said = std::string("Sales tras ellos ") + (c.heard ? (s.night ? "esta noche" : "de noche, en cuanto se oyó") : "al alba") + ".";
        } else if (word == "dejar") {
            request.params[0] = chase_code::kLeave;
            said = "Nadie sale tras ellos: " + conflict_house(c.house) + " lo reclamará.";
        } else if (word == "juntar") {
            request.params[0] = chase_code::kGather;
            if (words.size() >= 2) {
                const std::optional<std::int64_t> n = number_of(words[1]);
                if (!n || *n < 2 || *n > w.party_max) {
                    out << "Juntar: de 2 a " << w.party_max << ".\n";
                    return;
                }
                request.params[1] = *n;
            }
            said = "Juntas gente y salís más tarde: más gente, pero con más ventaja para ellos.";  // E12: how many, below
        } else {
            out << "perseguir ya | juntar <n> | dejar\n";
            return;
        }
        if (request.params[0] != chase_code::kLeave) {
            // The same check as the core's (fewer than two who can go: nobody goes).
            const Chase p = s.conflicts->preview(*s.world, c, static_cast<std::uint8_t>(request.params[0]),
                                                 static_cast<std::uint8_t>(request.params[1]));
            if (!p.can || p.members.size() < 2) {
                out << "No puede ser: no hay otro que pueda ir contigo.\n";
                return;
            }
            if (request.params[0] == chase_code::kGather) {
                // Iria (20-12, E15, E12, P1189).
                said = gather_answer(static_cast<std::int32_t>(p.members.size()), ya_count(*s.world, *s.conflicts, c), p.delay,
                                     c.neighbour, true);
            }
        }
    } else {
        request.kind = order_kind::kEncounter;
        if (word == "pelear") {
            request.params[0] = chase_code::kFight;
            said = "Si los alcanzáis, iréis a por el ganado aunque haya golpes.";
        } else if (word == "hablar" && near) {
            request.params[0] = chase_code::kTalk;
            said = "Si los alcanzáis, hablarás con ellos: devolverán al menos la mitad, y lo demás se reclamará.";
        } else if (word == "hablar") {
            out << "Con " << people(told_speech(neighbours_->neighbours(), c.neighbour)) << " no se habla: son de lejos.\n";
            return;
        } else if (word == "asustar") {
            request.params[0] = chase_code::kScare;
            said = "Si los alcanzáis y sois bastantes más, intentaréis asustarlos para que suelten el ganado (pueden plantarse, y entonces habrá golpes); si no sois bastantes más, lo decide tu carácter.";
        } else if (word == "dejar") {
            request.params[0] = chase_code::kLetGo;
            said = "Si los alcanzáis, os volveréis sin pelear.";
        } else if (word == "dejarlos_ir") {  // 0085 (P1410)
            request.params[0] = chase_code::kLetRun;
            said = "Si los alcanzáis y sueltan el ganado, los dejaréis ir: el ganado vuelve a casa.";
        } else if (word == "ir_tras_ellos") {
            request.params[0] = chase_code::kGoAfter;
            said = "Si los alcanzáis y sueltan el ganado, iréis tras ellos para ver quiénes son (puede haber golpes).";
        } else {
            out << "encuentro pelear | " << (near ? "hablar | " : "") << "asustar | dejar   (si se plantan)\n"
                << "encuentro dejarlos-ir | ir-tras-ellos   (si sueltan el ganado y echan a correr)\n";
            return;
        }
    }
    // The last one said counts (Q12): one of each kind (the answer if they
    // drop the cattle apart from the one if they stand, 0085).
    const auto drop_answer = [](const OrderRequest& r) {
        return r.kind == order_kind::kEncounter && (r.params[0] == chase_code::kLetRun || r.params[0] == chase_code::kGoAfter);
    };
    const std::vector<OrderRequest> before = decisions_;
    std::erase_if(decisions_, [&](const OrderRequest& r) {
        return r.kind == request.kind && r.day == request.day && drop_answer(r) == drop_answer(request);
    });
    decisions_.push_back(request);
    if (!s.night) {
        // At dawn the copy lives the day of the party: it says whether the core took it.
        if (!rebuild_copy()) {
            decisions_ = before;
            (void)rebuild_copy();
            out << "No puedo rehacer el día.\n";
            return;
        }
        for (const Order& o : copy_->orders().all()) {
            if (o.day != request.day || o.kind != request.kind || o.status != OrderStatus::kRejected) continue;
            const std::uint32_t reason = o.reason;
            decisions_ = before;
            (void)rebuild_copy();
            std::string why = order_reason_text(reason);
            if (!why.empty() && why.back() == '.') why.pop_back();
            out << "No puede ser: " << why << ".\n";
            return;
        }
    }
    out << said << "\n";
    if (!s.night && copy_systems_.agenda != nullptr) {
        // E10 (Uxía's QA 2): at dawn the morning she was shown may change (Antía's words, for Iria).
        if (const SlotPlan* p = copy_systems_.agenda->plan(led_, agenda_code::kMorning); p != nullptr) {
            out << "Esta mañana: " << lower_first(slot_activity_name(led_, agenda_code::kMorning, p->activity)) << " "
                << slot_place_words(led_, agenda_code::kMorning, *p) << ".\n";
        }
    }
}


// ---- P1191 (ADR 0063 §20.17; modos-de-juego.md §5.8, P439; Iria, 20-12):
// the person you live dies or leaves the castro: who your life goes on in.

std::string TextGame::relay_kin(PersonId gone, PersonId heir, bool house) const {
    const bool woman = world_.people().all()[heir - 1].sex == Sex::Female;
    const Person& h = world_.people().all()[heir - 1];
    if (h.mother == gone || h.father == gone) return woman ? "su hija" : "su hijo";
    const std::string word = herd_kin(gone, heir);  // the partner first, then the blood
    if (word != "pariente" && word != "parienta") return "su " + word;
    if (house) return "que vivía en su casa";
    return woman ? "pariente suya" : "pariente suyo";
}

void TextGame::life_relay(std::ostream& out, PersonId gone, const std::vector<PersonId>& housemates) {
    const std::span<const Person> all = world_.people().all();
    const Person& g = all[gone - 1];
    const bool she = g.sex == Sex::Female;
    const std::string name = plain_name(gone);
    const std::string castro = settlement_name(castro_);
    const std::int64_t today = world_.days_elapsed();
    if (g.is_dead()) {
        std::int64_t cause = 0;
        std::int64_t day = today;
        for (const Event& e : world_.events().between(std::max<std::int64_t>(0, today - 1), today)) {
            if (e.kind == event_kind::kDeath && e.subject == gone) {
                cause = e.value;
                day = e.day;
            }
        }
        const std::int64_t age = People::age_years(g, day);
        std::string why;
        if (cause == death_cause::kBackground && age >= 60) why = she ? ", de vieja" : ", de viejo";
        if (cause == death_cause::kChildbirth) why = ", al dar a luz";
        if (cause == death_cause::kHunger) why = ", de hambre";
        if (cause == death_cause::kRespiratory) why = ", del mal de pecho";
        if (cause == death_cause::kViolence) {
            why = ", de una herida";
            for (std::int64_t d = day; d >= std::max<std::int64_t>(0, day - 30) && why == ", de una herida"; --d) {
                for (const Event& e : world_.events().between(d, d)) {
                    if (e.kind != event_kind::kWound || e.subject != gone || chase_code::wound_phase_of(e.value) != chase_code::kPhaseMortal) {
                        continue;
                    }
                    why = chase_code::wound_on_way_of(e.value)
                              ? std::string(": venía ") + (she ? "malherida" : "malherido") + " y murió de camino"
                              : ", de la herida que le hicieron " + days_ago(day - e.day);
                }
            }
        }
        out << "\nHa muerto " << name << ", a los " << age << " años" << why << ".\n";
    } else {
        // Gone from the castro: why, from today's move.
        std::uint32_t reason = 0;
        SettlementId to = kNoSettlement;
        for (const Event& e : world_.events().between(std::max<std::int64_t>(0, today - 1), today)) {
            if (e.kind == event_kind::kMove && e.subject == gone) {
                reason = event_kind::move_reason_of(e.value);
                to = static_cast<SettlementId>(e.object);
            }
        }
        if (reason == event_kind::move_reason::kUnion && to != kNoSettlement) {
            out << "\n" << name << " se fue a vivir con su pareja a " << settlement_name(to) << ": ya no vive en " << castro << ".\n";
        } else if (reason == event_kind::move_reason::kConflict) {
            out << "\n" << name << " se fue de " << castro << " con su casa.\n";
        } else {
            out << "\n" << name << " ya no vive en " << castro << ".\n";
        }
        out << "(Seguir su vida fuera del castro, como " << (she ? "forastera" : "forastero") << ", aún no se puede.)\n";
    }
    // §5.8: children of 12 or more; else her house; else her nearest blood.
    const auto can = [&](PersonId id) { return id != gone && life_->can_lead(world_, id); };
    std::vector<PersonId> circle;
    std::uint8_t which = 0;
    for (const PersonId id : world_.people().living()) {
        if (can(id) && (all[id - 1].mother == gone || all[id - 1].father == gone)) circle.push_back(id);
    }
    if (circle.empty()) {
        which = 1;
        for (const PersonId id : housemates) {
            if (can(id)) circle.push_back(id);
        }
    }
    if (circle.empty()) {
        which = 2;
        std::int32_t best = 1 << 20;
        for (const PersonId id : world_.people().living()) {
            if (!can(id)) continue;
            const std::optional<Kinship> k = kinship(world_.people(), gone, id, Ancestry::kMaxDepth);
            if (!k) continue;
            const std::int32_t d = static_cast<std::int32_t>(k->up_a) + static_cast<std::int32_t>(k->up_b);
            if (d < best) {
                best = d;
                circle.clear();
            }
            if (d == best) circle.push_back(id);
        }
    }
    relay_ = circle;
    relay_circle_ = which;
    ++stats_.relays;
    if (circle.size() == 1) {
        const PersonId heir = circle.front();
        out << "Sigues como " << plain_name(heir) << ", " << relay_kin(gone, heir, which == 1) << ", de "
            << People::age_years(all[heir - 1], today) << " años.\n";
        relay_.clear();
        const std::string word = std::to_string(heir);
        const std::string_view view = word;
        take_person(std::span<const std::string_view>(&view, 1), out);
        return;
    }
    if (!circle.empty()) {
        static constexpr const char* kWho[] = {"sus hijos", "los de su casa", "sus parientes más cercanos"};
        out << "Su vida puede seguir en " << kWho[which] << ". Elige a quién llevar.\n";
        show_cards(out, false);
        return;
    }
    // Nobody of her house nor her blood: the end of this life.
    ++stats_.relay_ends;
    relay_circle_ = 3;
    if (g.is_dead()) {
        std::int32_t born = 0;
        std::int32_t alive = 0;
        for (const Person& p : all) {
            if (p.mother != gone && p.father != gone) continue;
            ++born;
            alive += p.is_dead() ? 0 : 1;
        }
        std::string kids;
        if (born == 0) {
            kids = "sin hijos";
        } else if (born == 1) {
            const Person* only = nullptr;
            for (const Person& p : all) {
                if (p.mother == gone || p.father == gone) only = &p;
            }
            kids = only != nullptr && only->sex == Sex::Female ? "una hija" : "un hijo";
        } else {
            kids = number_word(born, false) + " hijos, " + (alive == 0 ? "ninguno vivo" : number_word(alive, false) + " aún vivos");
            if (alive == 1) kids = number_word(born, false) + " hijos, uno aún vivo";
        }
        std::int64_t cause = 0;
        std::int64_t day = today;
        for (const Event& e : world_.events().between(std::max<std::int64_t>(0, today - 1), today)) {
            if (e.kind == event_kind::kDeath && e.subject == gone) {
                cause = e.value;
                day = e.day;
            }
        }
        const std::int64_t age = People::age_years(g, day);
        const std::string dead = she ? ", muerta" : ", muerto";
        std::string why;
        if (cause == death_cause::kBackground && age >= 60) why = dead + (she ? " de vieja" : " de viejo");
        if (cause == death_cause::kChildbirth) why = dead + " al dar a luz";
        if (cause == death_cause::kHunger) why = dead + " de hambre";
        if (cause == death_cause::kRespiratory) why = dead + " del mal de pecho";
        if (cause == death_cause::kViolence) why = dead + " de una herida";
        out << "Aquí termina la vida de " << name << ": " << age << " años, " << kids << why << ". No queda nadie de su casa ni de su sangre en "
            << castro << ".\n";
    }
    out << "Puedes empezar otra vida en el mismo castro: elige a una persona.\n";
    relay_.clear();
    show_cards(out, false);
}

// ---- M2b (conversacion.md §13.5; banco §0 y §13): the holes of the chats about the other
// houses' own life. Called by talk_fill before its general holes.
namespace {
void put(std::string& text, std::string_view from, const std::string& to) {
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
}
std::string head_words(std::uint8_t species, std::int64_t n) {
    const bool one = n == 1;
    switch (species) {
        case food_code::kCattle: return one ? "una vaca" : "unas vacas";
        case food_code::kSheep: return one ? "una oveja" : "unas ovejas";
        case food_code::kGoat: return one ? "una cabra" : "unas cabras";
        default: return one ? "un cerdo" : "unos cerdos";
    }
}
}  // namespace

// P1151: the events of another house the night no longer tells in Una vida, because a chat of
// M2b tells them: 52 opened and 54 closed by fading, agreement, compensation, oath or a break
// (of the causes inside, scale A or a neighbour complaining of a house of ours), 61, 69 warned
// and 62 between neighbours. One definition for the night and the criteria (CB2).
bool TextGame::night_by_chat(const Event& e) {
    switch (e.kind) {
        case event_kind::kConflictOpened:
        case event_kind::kConflictClosed: {
            const auto v = static_cast<std::uint64_t>(e.value);
            const auto cause = static_cast<std::uint8_t>((v >> 32) & 0xFF);
            if (cause == conflict_code::kCauseTheft || cause == conflict_code::kCauseRevenge) return false;
            const auto scale = static_cast<std::uint8_t>((v >> 44) & 0xF);
            if (scale != conflict_scale::kA && !(scale == conflict_scale::kB && e.subject == 0 && ((v >> 48) & 0xFF) != 0)) return false;
            if (e.kind == event_kind::kConflictOpened) return true;
            const std::uint8_t out = conflict_value::outcome_of(e.value);
            return out == conflict_code::kFadeAway || out == conflict_code::kAgreement || out == conflict_code::kCompensation ||
                   out == conflict_code::kOath || out == conflict_code::kBreak || out == conflict_code::kSettled;
        }
        case event_kind::kNeighbourMediation: return true;
        case event_kind::kLeaveWarning: return conflict_value::warning_phase(e.value) == conflict_value::kWarned;
        case event_kind::kCattleTheft: return e.subject == 0;
        // P1449: the clues and steps of a case of another house come by chatting.
        case event_kind::kTheftKnowledge:
        case event_kind::kTheftClue:
        case event_kind::kAccusation:
        case event_kind::kShowHerd:
        case event_kind::kCaseClosed:
        case event_kind::kAskBack: return true;
        default: return false;
    }
}

// QA of M2b (M5): the two sides of a dispute in `sabes` («los de Vecius», «los de la otra ladera»);
// empty if the conflict is not known.
std::pair<std::string, std::string> TextGame::dispute_sides_words(std::uint32_t id) const {
    const Conflict* c = conflicts_ != nullptr && id != 0 ? conflicts_->get(id) : nullptr;
    if (c == nullptr) return {};
    const auto los_de = [&](PersonId member) {
        const PersonId head = member != kNobody ? house_head(member) : kNobody;
        return "los de " + unique_name(head != kNobody ? head : member);
    };
    if (c->scale == conflict_scale::kA) return {los_de(c->house), los_de(c->accused)};
    const NeighbourData* nd = neighbours_ != nullptr ? &neighbours_->neighbours() : nullptr;
    const std::string them = nd != nullptr && c->neighbour < nd->neighbours.size() ? people(nd->neighbours[c->neighbour].speech) : std::string("los de fuera");
    return {los_de(c->house), them};
}

const Conflict* TextGame::debt_conflict(const LifeSystem::TalkLine& line) const {
    const std::uint8_t src = line.fact.source;
    if (conflicts_ == nullptr || (src != talk_source::kDisputeOpen && src != talk_source::kDisputeClosed)) return nullptr;
    const Conflict* c = conflicts_->get(conflict_value::id_of(line.fact.value));
    return c != nullptr && c->cause == conflict_code::kCauseWork && c->site == conflict_value::kSiteDebt ? c : nullptr;
}

// P1267: closing a debt dispute pays the debt (92 late, all or not and the rest 94 «no pudo») or
// forgives it (94 «perdonada»); the food does it the morning after the close.
std::size_t TextGame::debt_close_how(const Conflict& c, std::int64_t day) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const auto house_of = [&](std::int64_t id) { return agenda_ != nullptr && id > 0 ? agenda_->household_of(static_cast<PersonId>(id)) : kNobody; };
    const PersonId lender = house_of(c.house);
    const PersonId borrower = house_of(c.accused);
    bool paid = false, all = false, dropped = false, forgiven = false;
    for (const Event& e : w.events().between(day, std::min(day + 2, w.days_elapsed()))) {
        if (e.kind == event_kind::kRepaid && house_of(e.subject) == borrower && house_of(e.object) == lender) {
            paid = true;
            all = all || (loan_value::field(e.value, 0) & loan_value::kAll) != 0;
        } else if (e.kind == event_kind::kDebtForgiven && house_of(e.subject) == lender && house_of(e.object) == borrower) {
            dropped = dropped || loan_value::field(e.value, 0) == loan_value::kCouldNot;
            forgiven = forgiven || loan_value::field(e.value, 0) == loan_value::kForgiven;
        }
    }
    if (forgiven && !paid) return 2;
    if (paid && all && !dropped) return 0;
    if (paid || dropped) return 1;
    return 3;
}

std::string TextGame::debt_dispute_text(const LifeSystem::TalkLine& line, std::string text) const {
    const LifeSystem* life = copy_systems_.life;
    const Conflict* c = debt_conflict(line);
    if (c == nullptr || life == nullptr || !life->data().talk || line.tmpl >= life->data().talk->templates.size()) return text;
    const TalkTemplate& t = life->data().talk->templates[line.tmpl];
    if (line.text >= t.texts.size() || t.texts[line.text].text != text) return text;  // only the line itself, never its answers
    const TalkRhythm& r = life->data().talk->rhythm;
    const std::size_t turn = static_cast<std::size_t>(line.text) + c->id;
    // Drawn with the generic texts [from, from + n) of the template.
    const auto drawn = [&](std::size_t from, std::size_t n, const std::vector<std::string>& debt, std::size_t debt_n) {
        if (debt_n == 0 || t.texts.size() < from + n) return text;
        const std::size_t k = turn % (n + debt_n);
        return k < n ? t.texts[from + k].text : debt[k - n];
    };
    if (t.id == "pleito_abierto") return drawn(0, 4, r.debt_open, r.debt_open.size());
    if (t.id == "pleito_a_golpes") return drawn(1, 3, r.debt_fight, r.debt_fight.size());
    if (t.id == "pleito_sin_arreglo") {
        // The third only after a break (*ruptura*).
        const bool broke = conflict_value::outcome_of(line.fact.value) == conflict_code::kBreak;
        return drawn(0, 4, r.debt_unsettled, std::min<std::size_t>(r.debt_unsettled.size(), broke ? 3 : 2));
    }
    if (t.id == "pleito_arreglado" && r.debt_closed.size() == 3) {
        const std::size_t how = debt_close_how(*c, line.fact.day);
        return how < 3 ? r.debt_closed[how] : text;
    }
    return text;
}

std::string TextGame::m2b_fill(const LifeSystem::TalkLine& line, std::string text) const {
    text = debt_dispute_text(line, std::move(text));  // P1268: before its holes
    const World& w = copy_ != nullptr ? *copy_ : world_;
    const LifeSystem::TalkFact& f = line.fact;
    const PersonId me = led_ != kNobody ? led_ : life_ != nullptr ? life_->led() : kNobody;
    const auto house_of = [&](PersonId id) { return agenda_ != nullptr && id != kNobody ? agenda_->household_of(id) : kNobody; };
    const PersonId mine = house_of(me);
    const PersonId speakers = house_of(line.who);
    const auto same = [&](PersonId a, PersonId b) { return a != kNobody && b != kNobody && house_of(a) != kNobody && house_of(a) == house_of(b); };
    // QA of M2b (M4): nobody says a number aloud: a name, with whose it is when two share it (said_name).
    const auto los_de = [&](PersonId house) {
        const PersonId head = house_head(house);
        return "los de " + said_name(head != kNobody ? head : house);
    };
    const NeighbourData* nd = neighbours_ != nullptr ? &neighbours_->neighbours() : nullptr;
    const auto fuera = [&](std::uint8_t n) {
        if (nd == nullptr || n >= nd->neighbours.size()) return std::string("los de fuera");
        return people(nd->neighbours[n].speech);  // Alto do Castro is «los del castro viejo» in the people's mouths
    };
    const auto site = [&](std::uint8_t s) {
        return zones_ != nullptr && s < zones_->data().sites.size() ? lower_first(zones_->data().sites[s].name) : std::string("el sitio");
    };
    const std::uint8_t src = f.source;
    if (src == talk_source::kWhatHappened) {
        // 7a, 7h-7l: {los_de}/{casa} the house pointed at («los de tu casa», «tu casa» to her face, P1179).
        const bool face = same(f.other, me);
        put(text, "{los_de_ofendida}", los_de(f.house));
        put(text, "{los_de}", face ? "los de tu casa" : los_de(f.other));
        put(text, "{casa}", face ? "tu casa" : "la casa de " + said_name(house_head(f.other) != kNobody ? house_head(f.other) : f.other));
        const std::string who = f.about != kNobody ? said_name(f.about) : std::string("alguien");
        put(text, "{pastor}", who);
        put(text, "{muerto}", who);
        put(text, "{persona}", who);
        const std::uint8_t s = conflict_value::grievance_site(f.value);
        if (conflict_value::grievance_cause(f.value) == conflict_code::kCauseInsults) {
            put(text, "{fiesta}", feast_name(s));
        } else {
            put(text, "{sitio}", site(s));
        }
        return text;
    }
    if (src == talk_source::kHerdHeir) {
        put(text, "{muerto}", f.about != kNobody ? said_name(f.about) : std::string("el difunto"));
        return text;  // {los_de}, {casa}: the house that takes it (talk_fill)
    }
    if (src == talk_source::kSlaughter) {
        std::vector<std::string> kinds;
        const std::uint8_t mask = herd_value::species_of(f.value);
        if ((mask & 1U) != 0) kinds.emplace_back("las vacas");
        if ((mask & 6U) == 6U) {
            kinds.emplace_back("las ovejas y las cabras");
        } else {
            if ((mask & 2U) != 0) kinds.emplace_back("las ovejas");
            if ((mask & 4U) != 0) kinds.emplace_back("las cabras");
        }
        if ((mask & 8U) != 0) kinds.emplace_back("los cerdos");
        put(text, "{especie}", kinds.empty() ? std::string("los animales") : join(kinds));
        return text;
    }
    if (src == talk_source::kHouseTheft) {
        // P1464 (10g): {fuera} only when the castro knows it (the core puts it in the fact then);
        // {los_de}, the house robbed (talk_fill).
        const auto n = static_cast<std::uint8_t>((f.value >> 8) & 0xFF);
        if (n != conflict_value::kNoNeighbour) put(text, "{fuera}", fuera(n));
        // P1477 (Iria §21.19.5): the partial step says what came back, the heads of that case.
        if (text.find("{lo}") != std::string::npos) {
            const ConflictSystem* cs = copy_systems_.conflicts != nullptr ? copy_systems_.conflicts : conflicts_;
            const TheftCase* k = cs != nullptr ? cs->theft_case(static_cast<std::uint32_t>((f.value >> 16) & 0xFFFFFF)) : nullptr;
            put(text, "{lo}", k != nullptr ? the_heads(case_heads(w, *k)) : std::string("el ganado"));
        }
        return text;
    }
    if (src == talk_source::kNeighbourTheft) {
        put(text, "{fuera2}", fuera(static_cast<std::uint8_t>(((f.value >> 8) & 0xFF) - 1)));
        put(text, "{fuera}", fuera(static_cast<std::uint8_t>(f.value & 0xFF)));
        return text;
    }
    if (src == talk_source::kUnion && phrase_fill_ && (f.value & 0x100) != 0 && life_ != nullptr && life_->data().talk) {
        // P1155: the coletilla con_dote (1-3 taken out, 4 brought in), concord with who takes it.
        const std::vector<std::string>& tags = life_->data().talk->rhythm.dowry_tag;
        const PersonId carrier = (f.value & 0x400) != 0 ? f.other : f.about;
        std::int64_t value = 0;
        for (const Event& e : w.events().between(f.day, f.day)) {
            if (e.kind == event_kind::kHerdDowry && static_cast<PersonId>(e.subject) == carrier) value = e.value;
        }
        std::vector<std::string> parts;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            const std::int64_t n = herd_value::heads(value, k);
            if (n > 0) parts.push_back(head_words(static_cast<std::uint8_t>(k), n));
        }
        if (tags.size() == 4 && !parts.empty()) {
            const bool in = (f.value & 0x200) != 0;
            std::string tag = tags[in ? 3 : static_cast<std::size_t>((line.who + static_cast<std::uint64_t>(f.day)) % 3)];
            const std::span<const Person> all = w.people().all();
            const bool female = carrier != kNobody && carrier <= all.size() && all[carrier - 1].sex == Sex::Female;
            put(tag, "{Él|Ella}", female ? "Ella" : "Él");
            put(tag, "{ganado_dote}", join(parts));
            put(tag, "{fuera}", "otro castro");
            text += " " + tag;
        }
        return text;
    }
    if (!LifeSystem::is_dispute_source(src)) return text;
    // Topic 10: {los_de} the house that complains, {los_de2} the other («los nuestros» from one of
    // them; «los tuyos» if it is hers and who speaks is not of it, banco §0).
    const auto who_words = [&](PersonId house) {
        if (house == kNobody) return std::string();
        if (speakers != kNobody && house_of(house) == speakers) return std::string("los nuestros");
        if (mine != kNobody && house_of(house) == mine) return std::string("los tuyos");
        return los_de(house);
    };
    const bool scale_event = src == talk_source::kDisputeOpen || src == talk_source::kDisputeClosed ||
                             (src == talk_source::kLeaves && f.value != 0);  // 0: from a 69 (the warning that left)
    std::uint8_t cause = 0xFF;
    std::uint32_t id = 0;
    if (scale_event) {
        cause = static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF);
        id = conflict_value::id_of(f.value);
        const auto from = static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 48) & 0xFF);
        if (from != 0) put(text, "{fuera}", fuera(static_cast<std::uint8_t>(from - 1)));
    } else if (src == talk_source::kSetAside) {
        id = static_cast<std::uint32_t>(f.value);
    }
    const Conflict* c = conflicts_ != nullptr && id != 0 ? conflicts_->get(id) : nullptr;
    if (c != nullptr && cause == 0xFF) cause = c->cause;
    std::string why;
    switch (cause) {
        case conflict_code::kCauseStrayCattle: why = "por el ganado que se les metió en el sembrado"; break;
        case conflict_code::kCauseBorders: why = "por la linde " + de(c != nullptr ? site(c->site) : std::string("del sitio")); break;
        case conflict_code::kCauseWork:
            // §20 of the bank (Iria): the value of {por_que} for a debt.
            why = c != nullptr && c->site == conflict_value::kSiteDebt ? "por lo que les prestaron y no han devuelto" : "por los días de trabajo";
            break;
        case conflict_code::kCauseInsults:
            // 0085: an accusation in false (scale B without a fight before it).
            why = c != nullptr && !c->inside() && c->parent == 0
                      ? std::string("por haberlos llamado ladrones")
                      : "por lo que pasó en " + (c != nullptr ? feast_name(c->site) : std::string("la fiesta"));
            break;
        case conflict_code::kCauseInheritance:
            why = c != nullptr && c->who != kNobody ? "por el ganado de " + said_name(c->who) : std::string("por el ganado del difunto");
            break;
        case conflict_code::kCauseTrespass: why = "por la leña"; break;
        case conflict_code::kCauseFire: why = "por el fuego que se escapó de la quema"; break;
        default: why = "por la pelea"; break;
    }
    put(text, "{por_que}", why);
    put(text, "{sitio}", c != nullptr ? site(c->site) : std::string("el sitio"));
    put(text, "{muerto}", c != nullptr && c->who != kNobody ? said_name(c->who) : std::string("el difunto"));
    put(text, "{los_de2}", who_words(f.other));
    put(text, "{los_de}", f.house != kNobody ? who_words(f.house) : std::string("los de fuera"));
    if (text.find("{lado}") != std::string::npos && life_ != nullptr) {
        const PersonId side = life_->side_of(w, line.who, f);
        put(text, "{lado}", side != kNobody ? los_de(side) : std::string("nadie"));
    }
    return text;
}

// ------------------------------------------------------------------ 0085: what the castro knows

namespace {

const TheftCase* case_of_theft(const ConflictSystem& cs, std::int64_t origin) {
    for (const TheftCase& k : cs.theft_cases()) {
        if (k.origin == origin) return &k;
    }
    return nullptr;
}

// «los de abajo o hacia los de la otra ladera» (Iria, conflictos.md §17.12).
std::string towards(const NeighbourData& nd, std::uint16_t mask) {
    std::vector<std::string> parts;
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if ((mask & (1U << n)) != 0) parts.push_back(people(told_speech(nd, n)));
    }
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += i + 1 == parts.size() ? " o hacia " : ", hacia ";
        out += parts[i];
    }
    return out;
}

// The how of the first event 121 of a case (the night), and its suspects then.
bool first_knowledge(const World& w, const TheftCase& k, std::uint8_t& how, std::uint8_t& state, std::uint16_t& suspects) {
    for (const Event& e : w.events().between(k.day, k.day)) {
        if (e.kind != event_kind::kTheftKnowledge || theft_code::number_of(e.value) != k.number) continue;
        how = theft_code::how_of(e.value);
        state = theft_code::state_of(e.value);
        suspects = theft_code::suspects_of(e.value);
        return true;
    }
    return false;
}

std::string one_beast(const Heads& heads) {
    static constexpr const char* kThis[food_code::kSpecies] = {"esa vaca", "esa oveja", "esa cabra", "ese cerdo"};
    for (std::size_t k = 0; k < heads.size(); ++k) {
        if (heads[k] > 0) return kThis[k];
    }
    return "esa res";
}

// «Esa vaca es nuestra.» / «Ese cerdo es nuestro.» (Iria, 0085): the beast
// recognised, with its own gender, capitalised as the start of what is said.
std::string ours_said(const Heads& heads) {
    std::string beast = one_beast(heads);
    beast[0] = static_cast<char>(beast[0] - 'a' + 'A');
    return beast + (beast.starts_with("Ese ") ? " es nuestro." : " es nuestra.");
}

// «La han visto» / «Lo han visto» for the beast of `one_beast`.
std::string seen_pronoun(const Heads& heads) { return one_beast(heads).starts_with("ese ") ? "Lo" : "La"; }

// P1534 (§21.25.2): how the claim of a case seen on `day` ended that same day
// («, y la devolvieron.»…); empty if it was still open at its end.
std::string seen_end_words(const TheftCase& k, const Heads& seen, const ConflictSystem& cs, std::int64_t day) {
    const Conflict* c = k.conflict != 0 ? cs.get(k.conflict) : nullptr;
    if (c == nullptr || c->open() || c->closed != day) return {};
    const bool male = seen_pronoun(seen) == "Lo";
    const std::int32_t back = count(c->returned);
    if (back > 0) {
        const bool many = back > 1;
        return std::string(", y ") + (male ? (many ? "los" : "lo") : (many ? "las" : "la")) + " devolvieron.";
    }
    if (c->outcome == conflict_code::kCompensation) return std::string(", y dieron algo por ") + (male ? "él." : "ella.");
    return std::string(", pero no ") + (male ? "lo" : "la") + " devuelven: se queda así.";
}


constexpr const char* kMonthWords[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                         "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};

// «16 de abril» (as `robos`).
std::string day_month(std::int32_t start_year, std::int64_t day) {
    const Date d = date_from_days(start_year, day);
    return std::to_string(day_of_month(d.day_of_year)) + " de " + kMonthWords[month_of(d.day_of_year)];
}

// {la_res}: the beast seen, one only: «la vaca», «el cerdo»; of several of the species, «una de las ovejas».
std::string the_beast(const Heads& heads) {
    for (std::size_t k = 0; k < heads.size(); ++k) {
        if (heads[k] <= 0) continue;
        if (heads[k] == 1) return std::string(kFeminine[k] ? "la " : "el ") + kOne[k];
        return std::string(kFeminine[k] ? "una de las " : "uno de los ") + kMany[k];
    }
    return "la res";
}

// {suya} of a beast: «Es nuestra.» / «Es nuestro.»
std::string ours_word(const Heads& heads) {
    for (std::size_t k = 0; k < heads.size(); ++k) {
        if (heads[k] > 0) return kFeminine[k] ? "nuestra" : "nuestro";
    }
    return "nuestra";
}

// {verlo}: «verla», «verlo», «verlas», «verlos» for {lo}.
std::string see_it(const Heads& heads) {
    const bool many = count(heads) > 1;
    return std::string(all_feminine(heads) ? (many ? "verlas" : "verla") : (many ? "verlos" : "verlo"));
}

// P1460: one definition in the core (the C interface reads it too).
Heads case_heads(const World& w, const TheftCase& k) { return ConflictSystem::case_heads(w, k); }

// {buscarla}: «buscarla», «buscarlo», «buscarlas», «buscarlos» for {lo} (P1412).
std::string fetch_it(const Heads& heads) {
    const bool many = count(heads) > 1;
    return std::string(all_feminine(heads) ? (many ? "buscarlas" : "buscarla") : (many ? "buscarlos" : "buscarlo"));
}

std::uint32_t number_in(const Event& e) { return static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32); }

// QA 2 of the theft, point 8: the day a case was given up (-1: never).
std::int64_t case_let_be_day(const TheftCase& k, const World& w) {
    for (const Event& e : w.events().between(k.day, w.days_elapsed())) {
        if (e.kind == event_kind::kCaseClosed && number_in(e) == k.number && theft_code::act_of(e.value) == theft_code::kEndLetBe) {
            return e.day;
        }
    }
    return -1;
}
bool case_let_be(const TheftCase& k, const World& w) { return case_let_be_day(k, w) >= 0; }


bool case_event(const Event& e) {
    return e.kind == event_kind::kTheftKnowledge || e.kind == event_kind::kTheftClue || e.kind == event_kind::kAccusation ||
           e.kind == event_kind::kShowHerd || e.kind == event_kind::kCaseClosed || e.kind == event_kind::kAskBack;
}

// P1479 (Iria §21.19.6): a clue of the same kind came before in the same case («Otra…»).
bool earlier_clue(const Event& e, const World& w, std::int64_t from) {
    const std::uint8_t kind = theft_code::clue_of(e.value);
    for (const Event& f : w.events().between(from, e.day)) {
        if (&f >= &e) break;
        if (f.kind == event_kind::kTheftClue && number_in(f) == number_in(e) && theft_code::clue_of(f.value) == kind) return true;
    }
    return false;
}

// P1441: an event that cuts the time of a case: the core's mark (RI6), or what
// leaves it known after its night by the clues or the proof.
bool cutting(const Event& e, const TheftCase& k) {
    if (e.day <= k.day) return false;  // the night of the theft is its own stop (W15)
    if (e.kind == event_kind::kTheftClue) return theft_code::clue_cuts_of(e.value);
    if (e.kind != event_kind::kTheftKnowledge || e.day <= k.day || theft_code::state_of(e.value) != theft_code::kKnown) return false;
    const std::uint8_t how = theft_code::how_of(e.value);
    return how == theft_code::kHowNarrowed || how == theft_code::kHowProof;
}


// {lo} of what comes back: «la vaca»; of fewer than were taken, «una de las dos ovejas» (Iria §21.6).
std::string back_words(const Heads& back, const Heads& stolen) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < back.size(); ++k) {
        const std::int32_t n = back[k];
        if (n <= 0) continue;
        const std::int32_t of = std::max(stolen[k], n);
        if (n == of) {
            Heads one{};
            one[k] = n;
            parts.push_back(the_heads(one));
            continue;
        }
        const std::string article = kFeminine[k] ? "las " : "los ";
        parts.push_back(number_word(n, kFeminine[k]) + " de " + article + number_word(of, kFeminine[k]) + " " + kMany[k]);
    }
    return join(parts);
}

std::string a_beast(const Heads& heads) {
    static constexpr const char* kA[food_code::kSpecies] = {"una vaca", "una oveja", "una cabra", "un cerdo"};
    for (std::size_t k = 0; k < heads.size(); ++k) {
        if (heads[k] > 0) return kA[k];
    }
    return "una res";
}

}  // namespace

namespace {

// What they gave back when they ceded (the 55 «returned» right after the 123).
std::string ceded_words(const Event& e, const World& w, const Heads& stolen) {
    const std::span<const Event> all = w.events().events();
    const auto at = static_cast<std::size_t>(&e - all.data());
    Heads back{};
    for (std::size_t i = at + 1; i < all.size() && all[i].day == e.day; ++i) {
        const Event& f = all[i];
        if (f.kind == event_kind::kAccusation || f.kind == event_kind::kCaseClosed) break;
        if (f.kind != event_kind::kCompensationPaid || ((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) != conflict_value::kReturned) {
            continue;
        }
        for (std::size_t k = 0; k < back.size(); ++k) back[k] += static_cast<std::int32_t>((static_cast<std::uint64_t>(f.value) >> (8 * k)) & 0xFF);
    }
    return count(back) > 0 ? back_words(back, stolen) : std::string("algo");
}

}  // namespace

// The trail of the theft whose event 62 is `origin`, as the castro will know it at
// dawn: in the night line (`night`) or in the dawn line of Una vida.
std::string TextGame::dawn_trail_words(const ConflictSystem& cs, const World& w, std::int64_t origin, bool night) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const TheftCase* k = case_of_theft(cs, origin);
    std::uint8_t how = 0;
    std::uint8_t state = 0;
    std::uint16_t suspects = 0;
    if (k == nullptr || !first_knowledge(w, *k, how, state, suspects)) {
        return night ? "al alba verán las huellas" : "se ven las huellas";
    }
    switch (how) {
        case theft_code::kHowTrail:
            return (night ? "al alba verán las huellas hacia donde viven " : "las huellas van hacia donde viven ") +
                   people(told_speech(nd, k->thief));
        case theft_code::kHowRain: return night ? "al alba, con la lluvia, no habrá huellas que seguir" : "llovió de madrugada: no hay huellas que seguir";
        case theft_code::kHowRiver: return night ? "al alba verán que las huellas se pierden en el río" : "las huellas se pierden en el río";
        case theft_code::kHowNoTrail: return night ? "al alba nadie seguirá las huellas" : "nadie ha seguido las huellas";
        default:
            return (night ? "al alba verán que las huellas van hacia " : "las huellas van hacia ") + towards(nd, suspects);
    }
}

// 0085: whether the castro knew who did the theft of the claim `conflict` on
// `day` (true when it has no case: before 0085, or a joined theft).
bool TextGame::theft_known_on(const ConflictSystem& cs, const World& w, std::uint32_t conflict, std::int64_t day) const {
    const TheftCase* k = nullptr;
    for (const TheftCase& t : cs.theft_cases()) {
        if (t.conflict == conflict) k = &t;
    }
    if (k == nullptr) {
        // P1460 (QA 2 of the theft, point 4): an attempt at the enclosure that took
        // nothing has no case, and its claim (all back that night) is not told.
        const Conflict* c = cs.get(conflict);
        const std::span<const Event> log = w.events().events();
        if (c == nullptr || c->origin < 0 || static_cast<std::size_t>(c->origin) >= log.size()) return true;
        const Event& theft = log[static_cast<std::size_t>(c->origin)];
        for (const Event& e : w.events().between(theft.day, theft.day)) {
            if (e.kind == event_kind::kPenTheft && e.subject == theft.subject) return false;
        }
        return true;
    }
    for (const Event& e : w.events().between(k->day, day)) {
        if (e.kind == event_kind::kTheftKnowledge && theft_code::number_of(e.value) == k->number &&
            theft_code::state_of(e.value) == theft_code::kKnown) {
            return true;
        }
    }
    return false;
}

// 0085: «hablar» is closed only when the trail says they are from far away (if
// it is not known, the core falls back on the leader when they are, P1410).
bool TextGame::talk_closed(const Chase& c, const ConflictSystem& cs, const World& w) const {
    if (neighbours_->neighbours().neighbours[c.neighbour].scale == conflict_scale::kB) return false;
    const TheftCase* k = case_of_theft(cs, c.origin);
    std::uint8_t how = theft_code::kHowTrail;
    std::uint8_t state = 0;
    std::uint16_t suspects = 0;
    return k == nullptr || !first_knowledge(w, *k, how, state, suspects) || how == theft_code::kHowTrail;
}

// The stop of a theft (El común at night, Una vida at night or at dawn): who it was only if the trail says it.
// ADR 0099, third part: what the card of a theft says of it, from the same words as its stop.
TextGame::ChaseCardWords TextGame::chase_card_words(const Chase& c, const ConflictSystem& cs, const World& w) const {
    const NeighbourData& nd = neighbours_->neighbours();
    ChaseCardWords out;
    out.heads = the_heads(c.heads);
    out.house = conflict_house(c.house);
    out.neighbour = people(told_speech(nd, c.neighbour));
    const TheftCase* k = case_of_theft(cs, c.origin);
    std::uint8_t state = 0;
    std::uint16_t suspects = 0;
    out.how = theft_code::kHowTrail;
    if (k == nullptr || !first_knowledge(w, *k, out.how, state, suspects)) out.how = theft_code::kHowTrail;
    out.towards = out.how == theft_code::kHowTrail ? out.neighbour : towards(nd, suspects);
    return out;
}

std::string TextGame::stop_trail_words(const Chase& c, const ConflictSystem& cs, const World& w) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const TheftCase* k = case_of_theft(cs, c.origin);
    std::uint8_t how = theft_code::kHowTrail;
    std::uint8_t state = 0;
    std::uint16_t suspects = 0;
    if (k == nullptr || !first_knowledge(w, *k, how, state, suspects)) {
        return "se fueron hacia donde viven " + people(told_speech(nd, c.neighbour));
    }
    switch (how) {
        case theft_code::kHowTrail: return "se fueron hacia donde viven " + people(told_speech(nd, c.neighbour));
        case theft_code::kHowRain: return "la lluvia borra las huellas";
        case theft_code::kHowRiver: return "las huellas se pierden en el río";
        case theft_code::kHowNoTrail: return "nadie ha seguido las huellas";
        default: return "las huellas van hacia " + towards(nd, suspects);
    }
}

// The parte of the events 121-125 (empty: told elsewhere, or nothing to say).
std::string TextGame::theft_case_line(const Event& e, const ConflictSystem& cs, const World& w) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const auto number = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
    const TheftCase* k = cs.theft_case(number);
    if (k == nullptr) return {};
    const std::span<const Event> log = w.events().events();
    Heads heads{};
    if (k->origin >= 0 && static_cast<std::size_t>(k->origin) < log.size()) {
        heads = theft_heads(TheftValue::unpack(log[static_cast<std::size_t>(k->origin)].value));
    }
    const std::string casa = conflict_house(k->house);
    const std::string lo = count(heads) > 0 ? the_heads(heads) : std::string("el ganado");
    const auto them = [&](std::int64_t code) {
        return code >= 0 && code < neighbour_code::kCount ? people(told_speech(nd, static_cast<std::uint8_t>(code))) : std::string("los de fuera");
    };
    switch (e.kind) {
        case event_kind::kTheftKnowledge: {
            // The night's is in the theft's line (and at dawn in Una vida); caught, in the chase's.
            if (e.day == k->day || theft_code::state_of(e.value) != theft_code::kKnown) return {};
            const std::uint8_t how = theft_code::how_of(e.value);
            if (how == theft_code::kHowCaught || how == theft_code::kHowProof) return {};  // the chase, the beast seen or the herd shown
            // By the clues (one neighbour left): what the house is sure of, not what was seen (Iria, 0085).
            if (how == theft_code::kHowNarrowed) {
                return "Con lo que se ha ido sabiendo, en " + casa + " ya no dudan de quién se llevó " + lo + ": fueron " +
                       them(e.object) + ".";
            }
            return "Ya se sabe quién se llevó " + lo + " de " + casa + ": fueron " + them(e.object) + ".";
        }
        case event_kind::kTheftClue: {
            switch (theft_code::clue_of(e.value)) {
                case theft_code::kClueNight:
                    return "De los ladrones que oyeron aquella noche, en " + casa + " dicen: «No hablaban como los de aquí.»";
                case theft_code::kClueNightLocal:  // P1432, the contrary (it can be wrong too)
                    return "De los ladrones que oyeron aquella noche, en " + casa + " dicen: «Hablaban como los de aquí.»";
                case theft_code::kClueDay: {
                    // P1479 (Iria §21.19.6): another of the same kind before, «Otra persona…».
                    const std::string who = earlier_clue(e, w, k->day) ? "Otra persona" : "Alguien";
                    if (e.object < neighbour_code::kCount) {
                        return who + " vio pasar ganado al alba después del robo de " + casa + ": iba con " + them(e.object) + ".";
                    }
                    return who + " vio pasar ganado al alba después del robo de " + casa + ": iba hacia " +
                           towards(nd, theft_code::suspects_of(e.value)) + ".";
                }
                case theft_code::kClueHerd: {
                    // P1534 (Iria §21.26.2): closed that same day, with how it ended.
                    if (const std::string end = seen_end_words(*k, heads, cs, e.day); !end.empty()) {
                        return "En " + casa + " lo dicen claro: «" + ours_said(heads) + "» " + seen_pronoun(heads) +
                               " vieron entre el ganado de " + them(e.object) + end;
                    }
                    return "En " + casa + " lo dicen claro: «" + ours_said(heads) + "» " + seen_pronoun(heads) +
                           " han visto entre el ganado de " + them(e.object) + ".";
                }
                case theft_code::kClueRumour:
                    if (earlier_clue(e, w, k->day)) {
                        return "Corre otra voz: en casa de uno de " + them(e.object) + " hay " + a_beast(heads) + " que antes no tenían.";
                    }
                    return "Dicen que en casa de uno de " + them(e.object) + " hay " + a_beast(heads) + " que antes no tenían.";
                default: return {};  // the trail: the theft's line says it
            }
        }
        case event_kind::kAccusation: {
            const std::string fuera = them(e.object);
            const std::string head = capital(casa) + " acusa a " + fuera + ": «Vuestros jóvenes se llevaron lo nuestro. Devolvedlo.» ";
            if (theft_code::act_of(e.value) == theft_code::kCeded) {
                // P1445 (Iria §21.6.4): what comes back, with its heads.
                return head + capital(fuera) + " no reconocen nada, pero devuelven " + ceded_words(e, w, heads) +
                       ": «Tomad, y que no se hable más.»";
            }
            // kDenied and kFalse read the same: nobody in the castro knows which
            // (P1415); both take it as an offence (Iria §17.12), so the
            // opening of the conflict of an accusation in false says nothing.
            return head + capital(fuera) + " lo niegan: «No hemos tocado vuestro ganado.» Uno tras otro, lo juran delante de todos, y se van ofendidos.";
        }
        case event_kind::kShowHerd: {
            const std::string fuera = them(e.object);
            const std::string head = "Un mediador de otro castro pide a " + fuera +
                                     ": «Sacad vuestro ganado al prado, que lo vean. Si no tenéis nada que esconder, nada perdéis.» ";
            switch (theft_code::act_of(e.value)) {
                case theft_code::kRefused: return head + capital(fuera) + ": «Nadie viene a mirar lo nuestro.»";
                case theft_code::kFound:
                    return head + capital(fuera) + ": «Que lo vean.» Y en el prado, los de " + casa + ": «" + ours_said(heads) + "»";
                default: {
                    static constexpr const char* kThe[food_code::kSpecies] = {"La vaca", "La oveja", "La cabra", "El cerdo"};
                    std::string beast = "La res";
                    for (std::size_t s = 0; s < heads.size(); ++s) {
                        if (heads[s] > 0) {
                            beast = kThe[s];
                            break;
                        }
                    }
                    return head + capital(fuera) + ": «Que lo vean.» " + beast + " no estaba entre su ganado. " + capital(fuera) + " quedan limpios de sospecha.";
                }
            }
        }
        case event_kind::kAskBack: {
            // P1443 (Iria §21.6.3): who went to ask comes back; two the same day, one line.
            const std::uint8_t answer = theft_code::act_of(e.value);
            std::vector<std::string> names;
            for (const Event& f : w.events().between(e.day, e.day)) {
                if (f.kind == event_kind::kAskBack && number_in(f) == k->number && f.object == e.object &&
                    theft_code::act_of(f.value) == answer) {
                    names.push_back(unique_name(static_cast<PersonId>(f.subject)));
                }
            }
            if (names.empty()) names.push_back(unique_name(static_cast<PersonId>(e.subject)));
            const bool two = names.size() > 1;
            std::string head = join(names) + (two ? " volvieron" : " volvió") + " de donde viven " + them(e.object) + ": «";
            // QA 2 of the theft, point 14: in Una vida, she went (the 829 is always hers there).
            if (vida() && led_ != kNobody && static_cast<PersonId>(e.subject) == led_ && !two) {
                head = "Vuelves de donde viven " + them(e.object) + ": «";
            }
            if (answer == theft_code::kAskSeen) {
                std::string beast = the_beast(heads);
                return head + (two ? "Hemos visto " : "He visto ") + beast + " entre su ganado. Es " + ours_word(heads) + ".»";
            }
            if (answer == theft_code::kAskNoNew) return head + "Allí dicen que no ha entrado ganado nuevo.»";
            return head + "Allí nadie sabe nada.»";
        }
        case event_kind::kRaidAnswer: {
            // P1412 (Antía's words, for Iria; «Vamos a por lo nuestro» is Iria's, §17.12).
            const std::string fuera = them(e.object);
            const std::string taken = the_heads(case_heads(w, *k));
            switch (theft_code::raid_what_of(e.value)) {
                case theft_code::kRaidYes:
                    if (theft_code::raid_ordered_of(e.value)) return {};  // the raid of the same day tells it
                    return "En " + casa + " no quieren esperar a la reclamación: «Vamos a por lo nuestro.» Mañana irán a buscar " +
                           taken + " al castro de " + fuera + ".";
                case theft_code::kRaidWeak:
                    return capital(casa) + " no quiere ir a buscar " + taken + " al castro de " + fuera +
                           ": «Son más que nosotros, y en su casa.»";
                case theft_code::kRaidCautious:
                    return capital(casa) + " no quiere ir a buscar " + taken + " al castro de " + fuera +
                           ": «No vamos a arriesgar a los nuestros por esto.»";
                default:
                    return capital(casa) + " no quiere ir a buscar " + taken + " al castro de " + fuera + ": prefiere esperar a la reclamación.";
            }
        }
        case event_kind::kRaid: {
            // P1412 (Antía's words, for Iria; the last sentence is Iria's, §17.12).
            const std::string fuera = them(e.object);
            const std::string taken = the_heads(case_heads(w, *k));
            const std::uint8_t what = theft_code::raid_what_of(e.value);
            if (what == theft_code::kRaidNobody) {
                return capital(casa) + " quería ir a buscar " + taken + " al castro de " + fuera + ", pero no quedaban dos que pudieran ir.";
            }
            if (what == theft_code::kRaidNothing) return {};
            const std::int32_t others = std::max(0, theft_code::raid_went_of(e.value) - 1);
            const std::string leader = e.subject >= 1 && e.subject <= w.people().size() ? unique_name(static_cast<PersonId>(e.subject))
                                                                                         : std::string("Alguien");
            // P1595 (Iria §21.32): who went, by name (up to four; «y otros {m}» only with more).
            std::string went = others > 0 ? " fue con otros " + number_word(others, false) : std::string(" fue");
            for (const Raid& r : cs.raids()) {
                if (r.day != e.day || r.number != k->number || static_cast<std::int32_t>(r.members.size()) != others + 1) continue;
                std::vector<PersonId> rest;
                for (const PersonId id : r.members) {
                    if (id != static_cast<PersonId>(e.subject)) rest.push_back(id);
                }
                if (!rest.empty()) went = " fue con " + some_names(rest, 4, true);
            }
            const std::string head = (theft_code::raid_ordered_of(e.value) ? std::string("«Vamos a por lo nuestro.» ") : std::string()) +
                                     leader + went + " a buscar " + taken + " al castro de " + fuera + ". ";
            const std::string never = " Eso no lo van a olvidar.";
            if (what == theft_code::kRaidGaveBack) return head + "Al ver que iban en serio, devolvieron " + taken + "." + never;
            for (std::size_t i = static_cast<std::size_t>(&e - log.data()) + 1; i < log.size() && log[i].day == e.day; ++i) {
                if (log[i].kind != event_kind::kClash || log[i].object != e.object) continue;
                // P1597 (Iria §21.32): «a golpes» only with someone wounded.
                const bool blows = chase_code::clash_ours_of(log[i].value) + chase_code::clash_theirs_of(log[i].value) > 0;
                if (chase_code::clash_yielded_of(log[i].value) == chase_code::kTheirsYield) {
                    return head + (blows ? "Los recibieron a golpes, pero al final cedieron: " : "Les plantaron cara, pero al final cedieron: ") +
                           taken + (count(case_heads(w, *k)) > 1 ? " vuelven" : " vuelve") + " a casa." + never;
                }
                return head + (blows ? "Los recibieron a golpes y tuvieron que volverse sin nada." : "Les plantaron cara y tuvieron que volverse sin nada.") +
                       never;
            }
            return head + "Hubo golpes." + never;
        }
        case event_kind::kCaseClosed: {
            const std::uint8_t why = theft_code::act_of(e.value);
            if (why == theft_code::kEndLetBe) return "En " + casa + ", de " + lo + ": «Lo damos por perdido.»";
            if (why == theft_code::kEndExpired && k->state != theft_code::kKnown && !case_let_be(*k, w)) {
                // A house knows its beasts one by one (Iria §3.4): a year is
                // a convention of the game, not the beast forgotten.
                return "Pasado un año, en " + casa + " ya no cuentan con volver a ver " + lo + ".";
            }
            return {};
        }
        default: return {};
    }
}

std::vector<std::uint32_t> TextGame::thefts_to_decide() const {
    std::vector<std::uint32_t> numbers;
    if (!theft_cases_on() || !vida() || led_ == kNobody) return numbers;
    const std::span<const Person> all = world_.people().all();
    for (const TheftCase& k : conflicts_->theft_cases()) {
        if (k.phase != theft_code::kOpen || k.state == theft_code::kKnown || k.house < 1 || k.house > all.size()) continue;
        if (all[k.house - 1].home == castro_ && house_head(k.house) == led_) numbers.push_back(k.number);
    }
    return numbers;
}

bool TextGame::thefts_sheet(std::ostream& out) const {
    if (!theft_cases_on()) return false;
    const bool said = relation_hint_said_;
    show_thefts(out);
    relation_hint_said_ = said;
    return true;
}

// robos, acusar, ver-ganado, preguntar, dejarlo (0085, P1413-P1417).
void TextGame::theft_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (!theft_cases_on()) {
        out << "Sin los vecinos no hay robos que averiguar (la partida se empezó con --sin-vecinos).\n";
        return;
    }
    const NeighbourData& nd = neighbours_->neighbours();
    const std::int64_t today = world_.days_elapsed();
    // The castros one can name: «vecino» is its number here.
    std::vector<std::uint8_t> castros;
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (nd.neighbours[n].kind != neighbour_code::kGroup && neighbours_->exists(world_, n, world_.date().year)) castros.push_back(n);
    }
    const auto castro_list = [&]() {
        std::string list;
        for (std::size_t i = 0; i < castros.size(); ++i) {
            list += (i == 0 ? "" : " · ") + std::to_string(i + 1) + " " + people(told_speech(nd, castros[i]));
        }
        return list;
    };
    const auto open_case = [&](std::int64_t number) -> const TheftCase* {
        const TheftCase* k = conflicts_->theft_case(static_cast<std::uint32_t>(number));
        if (k == nullptr || k->phase != theft_code::kOpen || k->state == theft_code::kKnown) return nullptr;
        const std::span<const Person> all = world_.people().all();
        if (k->house > all.size() || all[k->house - 1].home != castro_) return nullptr;
        return k;
    };
    if (command == "robos") {
        show_thefts(out);
        return;
    }
    const auto number_of = [](std::string_view w) -> std::int64_t {
        std::int64_t n = 0;
        if (w.empty() || w.size() > 6) return -1;
        for (const char ch : w) {
            if (ch < '0' || ch > '9') return -1;
            n = n * 10 + (ch - '0');
        }
        return n;
    };
    // P1449: in Una vida, «preguntar» is going yourself (no person).
    const bool self = vida() && command == "preguntar";
    const std::size_t need = command == "dejarlo" ? 1 : command == "preguntar" && !self ? 3 : 2;
    const std::string usage = command == "dejarlo"     ? "dejarlo <robo>"
                              : self                   ? "preguntar <robo> <vecino>"
                              : command == "preguntar" ? "preguntar <persona> <robo> <vecino>"
                              : command == "acusar"    ? "acusar <robo> <vecino>"
                                                       : "ver-ganado <robo> <vecino>";
    if (words.size() < need || (command == "dejarlo" && words.size() != need)) {
        out << usage << "   (los robos y los vecinos, con «robos»)\n";
        return;
    }
    // QA 2 of the theft, point 3: the El común form in Una vida.
    if (self && words.size() == 3 && number_of(words[0]) < 0) {
        out << "En Una vida vas tú: preguntar <robo> <vecino>   (los robos y los vecinos, con «robos»)\n";
        return;
    }
    PersonId who = self ? led_ : kNobody;
    std::size_t at = 0;
    if (command == "preguntar" && !self) {
        const std::vector<PersonId> found = find_people(words[0]);
        if (found.size() != 1) {
            out << (found.empty() ? "No encuentro a «" : "Hay varias personas que se llaman «") << words[0]
                << (found.empty() ? "»." : "»: di su número.") << "\n";
            return;
        }
        who = found.front();
        at = 1;
    }
    const TheftCase* k = open_case(number_of(words[at]));
    // P1442: a group of outsiders is said why not before the case (also once the case is known).
    const TheftCase* named = k != nullptr ? k : conflicts_->theft_case(static_cast<std::uint32_t>(std::max<std::int64_t>(0, number_of(words[at]))));
    const auto no_case = [&]() { out << "No hay ningún robo sin averiguar con ese número («robos» los enseña).\n"; };
    if (named == nullptr || (k == nullptr && command == "dejarlo")) {
        no_case();
        return;
    }
    std::int64_t neighbour = -1;
    if (command != "dejarlo") {
        // P1442 (Iria §21.6.2): by its number in the list, or by its name (the
        // whole «habla» or its last word); a group of outsiders is said why not.
        std::string typed;
        for (std::size_t i = at + 1; i < words.size(); ++i) typed += (typed.empty() ? "" : " ") + std::string(words[i]);
        const std::int64_t pick = number_of(typed);
        if (pick >= 0) {
            if (pick < 1 || pick > static_cast<std::int64_t>(castros.size())) {
                out << "No hay ningún vecino con ese número.\nVecinos: " << castro_list() << "\n";
                return;
            }
            neighbour = castros[static_cast<std::size_t>(pick - 1)];
        } else {
            const std::string want = folded(typed);
            const auto stripped = [](std::string f) {
                for (const char* lead : {"los_del_", "los_de_", "el_", "los_"}) {
                    if (f.starts_with(lead)) return f.substr(std::string_view(lead).size());
                }
                return f;
            };
            std::vector<std::uint8_t> exact;
            std::vector<std::uint8_t> last;
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                const bool group = nd.neighbours[n].kind == neighbour_code::kGroup;
                if (!group && std::find(castros.begin(), castros.end(), n) == castros.end()) continue;
                const std::string name = folded(people(told_speech(nd, n)));
                if (name == want || stripped(name) == want || stripped(name) == stripped(want)) exact.push_back(n);
                const std::size_t cut = name.rfind('_');
                if ((cut == std::string::npos ? name : name.substr(cut + 1)) == want) last.push_back(n);
            }
            // A loose word («monte») is the whole name of one or the last word of another: in doubt, the list.
            std::vector<std::uint8_t> found = exact;
            if (want.find('_') == std::string::npos || exact.empty()) {
                for (const std::uint8_t n : last) {
                    if (std::find(found.begin(), found.end(), n) == found.end()) found.push_back(n);
                }
            }
            if (found.size() != 1) {  // unknown, or in doubt: the list (Iria §21.6.2)
                out << "Vecinos: " << castro_list() << "\n";
                return;
            }
            const std::uint8_t n = found.front();
            if (nd.neighbours[n].kind == neighbour_code::kGroup) {
                const std::string fuera = people(told_speech(nd, n));
                if (command == "acusar") {
                    out << "A " << fuera << " no se les puede acusar: viven lejos, fuera de la comarca, y no hay a quién llevarles la"
                        << " queja. Si se sabe que fueron ellos, " << conflict_house(named->house)
                        << " lo reclamará por medio de quien trata con ellos.\nVecinos: " << castro_list() << "\n";
                } else if (command == "preguntar") {
                    out << "A la tierra de " << fuera << " no se va a preguntar: está lejos y allí no hay nadie con quien tengáis trato.\n";
                } else {
                    out << "A " << fuera << " no se les puede pedir que saquen su ganado: viven lejos y ningún mediador de la comarca"
                        << " tiene trato con ellos.\n";
                }
                return;
            }
            neighbour = n;
        }
    }
    if (k == nullptr) {
        no_case();
        return;
    }
    // P1449: in Una vida, only if the person you live heads the house robbed.
    if (vida() && (led_ == kNobody || house_head(k->house) != led_)) {
        out << "En Una vida eso lo decide quien encabeza la casa robada.\n";
        return;
    }
    OrderRequest request;
    request.day = today + (vida() ? 2 : 1);  // Una vida: the day after the one she lives
    if (command == "acusar") {
        request.kind = order_kind::kAccuse;
        request.target = k->house;
        request.params[0] = neighbour;
        request.params[1] = k->number;
    } else if (command == "dejarlo") {
        request.kind = order_kind::kLetBe;
        request.target = k->house;
        request.params[0] = theft_code::kLetBeCase;
        request.params[1] = k->number;
    } else if (command == "preguntar") {
        request.kind = order_kind::kAskAround;
        request.target = who;
        request.params[0] = neighbour;
        request.params[1] = k->number;
    } else {
        request.kind = order_kind::kAskNeighbour;
        request.target = k->house;
        request.params[0] = theft_code::kAskShowHerd;
        request.params[1] = neighbour;
        request.params[2] = k->number;
    }
    if (vida()) {
        // With her decisions (close_day sends them), one of each kind and case.
        std::erase_if(decisions_, [&](const OrderRequest& r) { return r.kind == request.kind && r.day == request.day && r.params == request.params; });
        decisions_.push_back(request);
    } else {
        if (world_.submit_order(request) == kNoOrder) {
            out << "La cola no admite esa orden.\n";
            return;
        }
        record_order(request);
        (void)write_record(out);
    }
    const std::string fuera = neighbour >= 0 ? people(told_speech(nd, static_cast<std::uint8_t>(neighbour))) : std::string();
    if (command == "acusar" && k->weight[static_cast<std::size_t>(neighbour)] == 0) {
        // P1446 (Iria §21.6.5): accusing whom nobody pointed at.
        out << "Mañana " << conflict_house(k->house) << " acusará a " << fuera
            << ", aunque nadie ha dicho nada de ellos en este robo. Acusarlos así es buscar pelea: si no fueron ellos, la ofensa"
               " será mayor.\n";
    } else if (command == "acusar" && ConflictSystem::refused_to_show(*k, static_cast<std::uint8_t>(neighbour))) {
        // P1461 (Iria §21.12.4): they refused to show their herd in this theft.
        out << "Mañana " << conflict_house(k->house) << " acusará a " << fuera
            << ", que se negaron a sacar su ganado. Si fueron ellos, ahora les costará más negarlo; si no, es otra ofensa, y de las"
               " que no se olvidan.\n";
    } else if (command == "acusar") {
        out << "Mañana " << conflict_house(k->house) << " acusará a " << fuera
            << ". Si no fueron ellos, es otra ofensa, y de las que no se olvidan.\n";
    }
    if (command == "acusar") {
        // P1456 (Iria §21.9.1): groups never get here (they cannot be accused).
        if (conflicts_->early_accusation(*k, world_.days_elapsed() + 1)) {
            out << "Es pronto: si fueron ellos, aún tienen " << the_heads(case_heads(world_, *k))
                << " entre su ganado, y les cuesta menos devolver algo que esconderlo todo.\n";
        }
    } else if (command == "dejarlo") {
        out << "Mañana " << conflict_house(k->house) << " lo dará por perdido (si aparece la res, aún se podrá reclamar).\n";
    } else if (command == "preguntar") {
        // Iria §21.9.3: in Una vida the 829 always goes with the person you lead.
        if (vida()) {
            out << "Mañana irás a preguntar donde viven " << fuera << ": pasarás el día fuera.\n";
        } else {
            out << "Mañana " << unique_name(who) << " irá a preguntar donde viven " << fuera << ": pasará el día fuera.\n";
        }
    } else {
        // P1461 (Iria §21.12.4): asking costs, and the player knows it before.
        out << "Mañana se pedirá, por un mediador de otro castro, que " << fuera << " saquen su ganado al prado. Nadie puede obligarlos,"
            << " y pedirlo ya es decirles que " << (vida() ? conflict_house(k->house) + " sospecha" : std::string("sospecháis"))
            << " de ellos: lo tomarán a mal, hayan sido o no.\n";
    }
}


void TextGame::theft_test_hook(std::span<const std::string_view> words, std::ostream& out) {
    if (conflicts_ == nullptr || neighbours_ == nullptr || !conflicts_->defence_on() || agenda_ == nullptr) {
        out << "(pruebas) En esta partida no hay vecinos que roben.\n";
        return;
    }
    const auto usage = [&]() {
        out << "(pruebas) «robo-forzado <persona> [cercado] [vecino <n.º>|fuera]»: esta noche el vecino más cercano (o el"
               " de ese número de «robos», o los de fuera más cercanos) roba a su casa una vaca (o dos cabezas pequeñas);"
               " con «cercado», lo oyen y los cogen en el cercado; sin cercado, nadie lo oye (ni con vigía: el robo forzado no"
               " sortea quién lo oye). Dos veces el mismo día, dos robos esa noche.\n";
    };
    if (words.empty()) {
        usage();
        return;
    }
    // QA 2 of the theft, point 9 and P1462: every failure says why.
    const std::vector<PersonId> who = find_people(words[0]);
    if (who.size() != 1) {
        out << "(pruebas) " << (who.empty() ? "No hay nadie que se llame «" : "Hay varias personas que se llaman «") << words[0]
            << (who.empty() ? "»." : "»: di su número.") << "\n";
        return;
    }
    bool pen = false;
    std::uint8_t neighbour = neighbour_code::kCount;
    const NeighbourData& nd = neighbours_->neighbours();
    const std::int32_t year = world_.date().year;
    for (std::size_t i = 1; i < words.size(); ++i) {
        if (words[i] == "cercado" && !pen) {
            pen = true;
        } else if (words[i] == "fuera" && neighbour == neighbour_code::kCount) {
            for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
                if (nd.neighbours[c].kind != neighbour_code::kGroup || !neighbours_->exists(world_, c, year)) continue;
                if (neighbour == neighbour_code::kCount || nd.neighbours[c].distance_m < nd.neighbours[neighbour].distance_m) neighbour = c;
            }
            if (neighbour == neighbour_code::kCount) {
                out << "(pruebas) Este año no hay gente de fuera que robe.\n";
                return;
            }
        } else if (words[i] == "vecino" && i + 1 < words.size() && neighbour == neighbour_code::kCount) {
            std::vector<std::uint8_t> castros;
            for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
                if (nd.neighbours[c].kind != neighbour_code::kGroup && neighbours_->exists(world_, c, year)) castros.push_back(c);
            }
            const std::string_view n = words[++i];
            const std::size_t pick = n.size() == 1 && n[0] >= '1' && n[0] <= '9' ? static_cast<std::size_t>(n[0] - '0') : 0;
            if (pick < 1 || pick > castros.size()) {
                out << "(pruebas) No hay ningún vecino con ese número (los de «robos»).\n";
                return;
            }
            neighbour = castros[pick - 1];
        } else {
            usage();
            return;
        }
    }
    const std::span<const Person> all = world_.people().all();
    if (all[who[0] - 1].home != castro_) {
        out << "(pruebas) " << name_of(who[0]) << " no vive en " << world_.settlements().find(castro_)->name << ".\n";
        return;
    }
    const PersonId house = agenda_->household_of(who[0]);
    if (house == kNobody) {
        out << "(pruebas) " << name_of(who[0]) << " no tiene casa en el castro.\n";
        return;
    }
    // The same heads the core takes (NeighbourSystem::forced_theft): a cow, or two small ones.
    bool heads = false;
    if (food_ != nullptr) {
        for (const HouseFood& h : food_->houses(world_, castro_)) {
            if (h.house != house) continue;
            heads = h.heads[food_code::kCattle].floor_int() >= 1 || h.heads[food_code::kGoat].floor_int() >= 1 ||
                    h.heads[food_code::kSheep].floor_int() >= 1;
        }
    }
    if (!heads) {
        out << "(pruebas) La casa de " << head_name(house_head(house)) << " no tiene vacas, ovejas ni cabras que robar.\n";
        return;
    }
    // P1476: a second one the same day is one more theft that night (in the order asked).
    const bool again = forced_theft_day_ == world_.days_elapsed();
    if (again) {
        neighbours_->add_forced_theft_for_test(house, pen, neighbour);
    } else {
        neighbours_->force_theft_for_test(house, pen, neighbour);
    }
    forced_theft_day_ = world_.days_elapsed();
    out << (again ? "(pruebas) Además, esta noche " : "(pruebas) Esta noche ") << (neighbour < neighbour_code::kCount ? people(told_speech(nd, neighbour)) + " roban" : std::string("roban"))
        << " a la casa de " << head_name(house_head(house)) << (pen ? ", y los cogen en el cercado" : "")
        << " (no se guarda ni se repite).\n";
}

// ======================================================================
// After the QA 1 of the theft (ADR 0063 §21.5, P1441-P1453); Iria's phrases of §21.6.


std::vector<TextGame::CaseStop> TextGame::case_stops(const ConflictSystem& cs, const World& w, std::int64_t day) const {
    std::vector<CaseStop> stops;
    const std::span<const Event> today = w.events().between(day, day);
    const Event* base = w.events().events().data();
    for (const Event& e : today) {
        if ((e.kind != event_kind::kTheftClue && e.kind != event_kind::kTheftKnowledge)) continue;
        const TheftCase* k = cs.theft_case(number_in(e));
        if (k == nullptr || !cutting(e, *k)) continue;
        // P1534 (§21.25.2): closed that day (given back, ceded, lost), nothing to decide:
        // what was known and how it ended go together in the Novedades.
        if (day == w.days_elapsed() && !cs.case_open(*k)) continue;
        if (std::any_of(stops.begin(), stops.end(), [&](const CaseStop& s) { return s.number == k->number; })) continue;
        // Once a case: not if an earlier day cut it.
        bool before = false;
        if (day - 1 > k->day) {
            for (const Event& f : w.events().between(k->day + 1, day - 1)) {
                if (case_event(f) && number_in(f) == k->number && cutting(f, *k)) {
                    before = true;
                    break;
                }
            }
        }
        if (before) continue;
        CaseStop stop;
        stop.number = k->number;
        for (const Event& f : today) {
            if (case_event(f) && number_in(f) == k->number) stop.events.push_back(static_cast<std::size_t>(&f - base));
        }
        stops.push_back(std::move(stop));
    }
    return stops;
}

// What will happen (Iria §21.6.1).
std::string TextGame::case_future_line(const TheftCase& k, const ConflictSystem& /*cs*/, const World& w, std::int64_t day) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const Heads heads = case_heads(w, k);
    const std::string casa = vida() && agenda_ != nullptr && led_ != kNobody &&
                                     agenda_->household_of(k.house) == agenda_->household_of(led_)
                                 ? std::string("tu casa")
                                 : conflict_house(k.house);
    const std::string fuera = people(told_speech(nd, k.thief));
    const std::string beast = the_beast(heads);
    if (nd.neighbours[k.thief].kind == neighbour_code::kGroup) {
        return capital(fuera) + " viven lejos, fuera de la comarca: " +
               (k.proof ? "aunque " + beast + " se ha visto, " : std::string()) + casa +
               " lo reclamará por medio de quien trata con ellos, y puede quedar en nada.";
    }
    if (!k.proof) return capital(casa) + " lo reclamará a " + fuera + ", ahora que ya no duda de quién fue.";
    // P1534 (Iria §21.26.2): given up, and then the beast seen (the claim opens again, P1444).
    const std::int64_t let_be = case_let_be_day(k, w);
    if (let_be >= 0 && let_be < day) {
        return "Lo dabais por perdido, pero " + std::string(seen_pronoun(heads) == "Lo" ? "lo" : "la") + " han visto entre el ganado de " +
               fuera + ": " + casa + " se lo reclama.";
    }
    // «vuelve a reclamárselo» only with a claim before (known before today); else «se lo reclama».
    bool before = false;
    for (const Event& e : w.events().between(k.day, day - 1)) {
        before = before || (e.kind == event_kind::kTheftKnowledge && number_in(e) == k.number && theft_code::state_of(e.value) == theft_code::kKnown);
    }
    return capital(casa) + (before ? " vuelve a reclamárselo a " : " se lo reclama a ") + fuera + ", ahora con " + beast + " vista.";
}


void TextGame::show_case_stop(std::ostream& out) const {
    if (!war_on()) return;
    const std::int64_t today = world_.days_elapsed();
    const std::span<const Event> log = world_.events().events();
    for (const CaseStop& stop : case_stops(*conflicts_, world_, today)) {
        const TheftCase* k = conflicts_->theft_case(stop.number);
        if (k == nullptr) continue;
        const Heads heads = case_heads(world_, *k);
        out << "\nLO QUE SE SABE DEL ROBO · " << capital(conflict_house(k->house)) << " · " << the_heads(heads)
            << " · la noche del " << day_month(world_.config().start_year, k->day) << "\n";
        for (const std::size_t i : stop.events) {
            // P1479 (Iria §21.19.6): a clue with its day in front, as in Novedades.
            const std::string when = log[i].kind == event_kind::kTheftClue ? day_month(world_.config().start_year, log[i].day) + ": " : std::string();
            if (const std::string line = theft_case_line(log[i], *conflicts_, world_); !line.empty()) out << "  " << when << line << "\n";
        }
        out << "  " << case_future_line(*k, *conflicts_, world_, today) << "\n";
        // P1412: «ir a por ella», while it still fits in its days.
        if (const std::string line = raid_until_line(*k, today + 1); !line.empty()) out << "  " << line << "\n";
        // P1456 (Iria §21.9.1): while an accusation would still be early, nobody is accused and it is
        // not known yet (a known theft is claimed, not accused).
        bool castro = false;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            castro = castro || ((k->suspects & (1U << n)) != 0 && neighbours_->neighbours().neighbours[n].kind != neighbour_code::kGroup);
        }
        if (castro && k->state != theft_code::kKnown && k->accused == 0 && conflicts_->early_accusation(*k, today + 1)) {
            out << "  Aún es pronto: quien se lo llevó tiene todavía " << the_heads(heads)
                << " entre su ganado, y si se le acusa ahora le costará menos devolver algo que esconderlo todo.\n";
        }
    }
}

std::string TextGame::raid_result_words(const Event& e, const TheftCase& k, const World& w, bool& blows) const {
    blows = false;
    const Heads heads = case_heads(w, k);
    const bool many = count(heads) > 1;
    const bool fem = all_feminine(heads);
    const std::span<const Event> log = w.events().events();
    switch (theft_code::raid_what_of(e.value)) {
        case theft_code::kRaidGaveBack:
            return std::string("se ") + (fem ? (many ? "las" : "la") : (many ? "los" : "lo")) + " devolvieron al ver que iban en serio";
        case theft_code::kRaidNobody: return "no quedaban dos que pudieran ir";
        case theft_code::kRaidClash: break;
        default: return {};
    }
    for (std::size_t i = static_cast<std::size_t>(&e - log.data()) + 1; i < log.size() && log[i].day == e.day; ++i) {
        if (log[i].kind != event_kind::kClash || log[i].object != e.object) continue;
        blows = chase_code::clash_ours_of(log[i].value) + chase_code::clash_theirs_of(log[i].value) > 0;
        // P1597 (Iria §21.32): «a golpes» only with someone wounded, of either side.
        if (chase_code::clash_yielded_of(log[i].value) == chase_code::kTheirsYield) {
            return blows ? "hubo golpes, pero al final cedieron" : "les plantaron cara, pero al final cedieron";
        }
        return blows ? "los recibieron a golpes y volvieron sin nada" : "les plantaron cara y tuvieron que volverse sin nada";
    }
    return "hubo golpes";
}

std::vector<TextGame::RaidStop> TextGame::raid_stops(const World& w, std::int64_t day) const {
    std::vector<RaidStop> found;
    if (!war_on() || vida()) return found;
    for (const Event& e : w.events().between(day, day)) {
        if (e.kind != event_kind::kRaid) continue;
        const TheftCase* k = conflicts_->theft_case(number_in(e));
        if (k == nullptr) continue;
        RaidStop r;
        r.number = k->number;
        const std::string result = raid_result_words(e, *k, w, r.blows);
        if (result.empty() || (!theft_code::raid_ordered_of(e.value) && !r.blows)) continue;
        // Iria §21.26.3.
        r.line = "Fueron a por " + the_heads(case_heads(w, *k)) + " de " + conflict_house(k->house) + " al castro de " +
                 people(told_speech(neighbours_->neighbours(), static_cast<std::uint8_t>(e.object))) + ": " + result + ".";
        found.push_back(std::move(r));
    }
    return found;
}

void TextGame::show_raid_stop(std::ostream& out) const {
    for (const RaidStop& r : raid_stops(world_, world_.days_elapsed())) {
        const TheftCase* k = conflicts_->theft_case(r.number);
        if (k == nullptr) continue;
        out << "\nFUERON A POR EL GANADO · " << capital(conflict_house(k->house)) << " · " << the_heads(case_heads(world_, *k)) << "\n"
            << "  " << r.line << "\n";
        if (r.blows) out << "  Pueden venir a vengarse: «postura atentos».\n";
    }
}

// P1448: the fights you do not decide stop too: the revenge announced against
// us («vendrán a por ganado») and one of ours in bed or dead of a fight with
// another castro that no stop showed (the chase of a theft stop, W15).
std::vector<std::string> TextGame::fight_stops(std::uint32_t& kinds) const {
    std::vector<std::string> why;
    kinds = 0;
    if (!war_on()) return why;
    const std::int64_t today = world_.days_elapsed();
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](std::uint64_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    bool chased = false;  // a theft stop shown yesterday or today: its party's wounds were decided there
    for (const Chase& c : conflicts_->chases()) {
        chased = chased || ((c.theft_day == today || c.theft_day == today - 1) && count(c.heads) > 0 && c.can);
    }
    const WarData& war = neighbours_->war();
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kConflictClosed && conflict_value::outcome_of(e.value) == conflict_code::kFight) {
            const Conflict* c = conflicts_->get(conflict_value::id_of(e.value));
            if (c != nullptr && c->cause == conflict_code::kCauseRevenge && c->house != kNobody && !c->ours_complain && !c->life &&
                (kinds & 1U) == 0) {
                kinds |= 1U;
                why.push_back(people(told_speech(neighbours_->neighbours(), c->neighbour)) + " no se dan por pagados de los golpes: vendrán a por ganado");
            }
        }
        if (e.kind == event_kind::kWound && ours(e.subject) && !chased && (kinds & 2U) == 0) {
            const std::uint8_t phase = chase_code::wound_phase_of(e.value);
            const std::uint8_t type = chase_code::wound_type_of(e.value);
            const bool bed = phase == chase_code::kPhaseMortal ||
                             (phase == chase_code::kPhaseWound && type < war.wounds.size() && war.wounds[type].bed);
            if (bed) {
                kinds |= 2U;
                why.push_back(name_of(static_cast<PersonId>(e.subject)) + " tiene una herida honda y guarda cama");
            }
        }
        if (e.kind == event_kind::kDeath && ours(e.subject) && e.value == death_cause::kViolence && (kinds & 4U) == 0) {
            kinds |= 4U;
            why.push_back("ha muerto " + name_of(static_cast<PersonId>(e.subject)));
        }
    }
    return why;
}

bool TextGame::violent_today(PersonId id) const {
    if (!war_on()) return false;
    for (const Event& e : world_.events().between(world_.days_elapsed(), world_.days_elapsed())) {
        if (e.kind == event_kind::kDeath && e.subject == id && e.value == death_cause::kViolence) return true;
    }
    return false;
}

// All the stops of the war of today (W15, P1441, P1448), in that order: what
// «dia», «semana», «seguir» and «seguir hasta aviso» stop on.
std::vector<TextGame::Warning> TextGame::war_warnings(bool forced) const {
    std::vector<Warning> found;
    if (const std::int32_t n = theft_stop(forced); n > 0) {
        Warning w{TimeCut{}, true, "esta noche se han llevado ganado"};
        w.thefts = n;
        found.push_back(std::move(w));
    }
    if (!war_on()) return found;
    for (const CaseStop& stop : case_stops(*conflicts_, world_, world_.days_elapsed())) {
        const TheftCase* k = conflicts_->theft_case(stop.number);
        if (k == nullptr) continue;
        // QA 4 of the theft: the cause by name (since Warning::thefts came before it, «{…, kWarning…}» filled thefts, not cause).
        Warning w{TimeCut{}, false, "se sabe más del robo de " + conflict_house(k->house)};
        w.cause = kWarningTheftCase;
        w.cut.who = stop.number;
        found.push_back(std::move(w));
    }
    for (const RaidStop& r : raid_stops(world_, world_.days_elapsed())) {
        std::string words = r.line;
        if (!words.empty()) words[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(words[0])));
        if (!words.empty() && words.back() == '.') words.pop_back();
        Warning w{TimeCut{}, false, words};
        w.cause = kWarningRaid;
        w.cut.who = r.number;
        found.push_back(std::move(w));
    }
    std::uint32_t kinds = 0;
    const std::vector<std::string> fights = fight_stops(kinds);
    for (std::size_t i = 0; i < fights.size(); ++i) {
        Warning w{TimeCut{}, false, fights[i]};
        w.cause = kWarningFight;
        found.push_back(std::move(w));
    }
    return found;
}

// P1449: the cases can be read in both modes (in Una vida, what is said in the castro).
bool TextGame::theft_cases_on() const noexcept {
    return neighbours_ != nullptr && neighbours_->enabled() && conflicts_ != nullptr && conflicts_->defence_on();
}

// The house of a case as the person you live says it (Una vida: «tu casa»).
std::string TextGame::case_house(PersonId house) const { return conflict_house(house); }

// Whether the player gave the order of an act of a case that day (P1450: «acusasteis» only then).
bool TextGame::act_ordered(std::int64_t day, std::uint32_t kind) const {
    if (vida()) return false;
    for (const Event& e : world_.events().between(day, day)) {
        if (e.kind == event_kind::kOrderApplied && static_cast<std::uint32_t>(e.value) == kind) return true;
    }
    return false;
}

// P1450 (Iria §21.6.7): the short line of an act of a case in `robos` (empty: none).
std::string TextGame::case_short_line(const Event& e, const TheftCase& k, const World* from) const {
    const World& ew = from != nullptr ? *from : world_;
    const NeighbourData& nd = neighbours_->neighbours();
    const Heads heads = case_heads(world_, k);
    const auto them = [&](std::int64_t code) {
        return code >= 0 && code < neighbour_code::kCount ? people(told_speech(nd, static_cast<std::uint8_t>(code))) : std::string("los de fuera");
    };
    const std::string beast = the_beast(heads);
    switch (e.kind) {
        case event_kind::kTheftClue:
            switch (theft_code::clue_of(e.value)) {
                case theft_code::kClueTrail: return dawn_trail_words(*conflicts_, world_, k.origin, false) + ".";
                case theft_code::kClueNight: return "dicen que no hablaban como los de aquí.";
                case theft_code::kClueNightLocal: return "dicen que hablaban como los de aquí.";
                case theft_code::kClueDay: {
                    const std::string saw = earlier_clue(e, world_, k.day) ? "otra persona vio" : "vieron";  // P1479
                    if (e.object < neighbour_code::kCount) return saw + " pasar ganado al alba con " + them(e.object) + ".";
                    return saw + " pasar ganado al alba hacia " + towards(nd, theft_code::suspects_of(e.value)) + ".";
                }
                case theft_code::kClueHerd: return beast + " vista entre el ganado de " + them(e.object) + ".";
                case theft_code::kClueRumour:
                    if (earlier_clue(e, world_, k.day)) return "corre otra voz: uno de " + them(e.object) + " tiene " + a_beast(heads) + " que antes no tenía.";
                    return "dicen que uno de " + them(e.object) + " tiene " + a_beast(heads) + " que antes no tenía.";
                default: return {};
            }
        case event_kind::kAccusation: {
            const std::string who = act_ordered(e.day, order_kind::kAccuse) ? std::string("acusasteis")
                                                                            : case_house(k.house) + " acusó";
            if (theft_code::act_of(e.value) == theft_code::kCeded) {
                return who + " a " + them(e.object) + "; sin reconocer nada, devolvieron " + ceded_words(e, world_, heads) + ".";
            }
            return who + " a " + them(e.object) + "; lo negaron y lo juraron.";
        }
        case event_kind::kShowHerd:
            switch (theft_code::act_of(e.value)) {
                case theft_code::kRefused: return "se pidió a " + them(e.object) + " que sacaran su ganado; se negaron.";
                case theft_code::kFound: return them(e.object) + " sacaron su ganado al prado; allí estaba " + beast + ".";
                default: return them(e.object) + " sacaron su ganado al prado; " + beast + " no estaba.";
            }
        case event_kind::kAskBack: {
            std::string head = unique_name(static_cast<PersonId>(e.subject)) + " fue a preguntar donde viven " + them(e.object) + ": ";
            // P1479 (Iria §21.19.6): in Una vida, what your person did in second person.
            if (vida() && led_ != kNobody && static_cast<PersonId>(e.subject) == led_) {
                std::vector<std::string> with;
                for (const Event& f : ew.events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kAskBack && &f != &e && number_in(f) == k.number && f.object == e.object) {
                        with.push_back(unique_name(static_cast<PersonId>(f.subject)));
                    }
                }
                head = "fuiste " + (with.empty() ? std::string() : "con " + join(with) + " ") + "a preguntar donde viven " + them(e.object) + ": ";
            } else if (vida() && led_ != kNobody) {
                // Who went with her: her own line says it.
                for (const Event& f : ew.events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kAskBack && static_cast<PersonId>(f.subject) == led_ && number_in(f) == k.number && f.object == e.object) {
                        return {};
                    }
                }
            }
            switch (theft_code::act_of(e.value)) {
                case theft_code::kAskSeen: return head + "vio " + beast + " entre su ganado.";
                case theft_code::kAskNoNew: return head + "allí dicen que no ha entrado ganado nuevo.";
                default: return head + "allí nadie sabía nada.";
            }
        }
        case event_kind::kCaseClosed:
            return theft_code::act_of(e.value) == theft_code::kEndLetBe ? std::string("lo dan por perdido.") : std::string();
        default: return {};
    }
}

// P1446 (Iria §21.6.5): the mark of the accusations of a case while their distrust lasts.
std::vector<std::string> TextGame::case_marks(const TheftCase& k, const Event* under) const {
    std::vector<std::string> marks;
    const NeighbourData& nd = neighbours_->neighbours();
    const std::int64_t today = world_.days_elapsed();
    // P1412 (Antía's words, for Iria): going to their castro (when it came
    // back from there, the end says it already).
    const bool raided = k.raid == theft_code::kRaidWent && case_state(k, *conflicts_, world_).end == CaseEnd::kRaided;
    for (const Event& e : world_.events().between(k.day, raided ? k.day - 1 : today)) {
        if (number_in(e) != k.number) continue;
        if (e.kind == event_kind::kRaidAnswer && theft_code::raid_what_of(e.value) != theft_code::kRaidYes) {
            marks.push_back(capital(case_house(k.house)) + " no quiso ir a " + fetch_it(case_heads(world_, k)) + " a su castro.");
        } else if (e.kind == event_kind::kRaid && theft_code::raid_what_of(e.value) != theft_code::kRaidNothing &&
                   theft_code::raid_what_of(e.value) != theft_code::kRaidNobody) {
            // P1532 (Iria §21.26.3): what came of it, and what they opened against us.
            bool blows = false;
            const std::string result = raid_result_words(e, k, world_, blows);
            std::string mark = "El " + day_month(world_.config().start_year, e.day) + " fueron a " + fetch_it(case_heads(world_, k)) +
                               " al castro de " + people(told_speech(nd, static_cast<std::uint8_t>(e.object))) + ": " + result + ".";
            bool theirs = false;
            for (const Event& f : world_.events().between(e.day, e.day)) {
                if (f.kind != event_kind::kConflictOpened) continue;
                const Conflict* c = conflicts_->get(conflict_value::id_of(f.value));
                theirs = theirs || (c != nullptr && !c->ours_complain && c->house != kNobody && c->neighbour == e.object);
            }
            if (theirs) mark += " Ahora son ellos los que reclaman, por los golpes.";
            if (conflicts_->case_open(k)) mark += " Ya no se puede volver a ir: queda esperar.";
            marks.push_back(std::move(mark));
        }
    }
    std::uint16_t told = 0;
    for (const Event& e : world_.events().between(k.day, today)) {
        if (e.kind != event_kind::kAccusation || number_in(e) != k.number || theft_code::act_of(e.value) == theft_code::kCeded ||
            e.object >= neighbour_code::kCount || (told & (1U << e.object)) != 0) {
            continue;
        }
        const bool lasts = std::any_of(conflicts_->grudges().begin(), conflicts_->grudges().end(), [&](const Grudge& g) {
            return g.a == conflict_value::kNoNeighbour && g.b == e.object && g.from == e.day && g.until > today;
        });
        if (!lasts) continue;
        told = static_cast<std::uint16_t>(told | (1U << e.object));
        const std::string fuera = people(told_speech(nd, static_cast<std::uint8_t>(e.object)));
        // QA 2 of the theft, point 13 (Iria §21.12.5): the insult closed in peace.
        const std::int64_t index = &e - world_.events().events().data();
        bool peace = false;
        for (const Conflict& c : conflicts_->conflicts()) {
            if (c.cause == conflict_code::kCauseInsults && c.origin == index && !c.open() &&
                (c.outcome == conflict_code::kAgreement || c.outcome == conflict_code::kCompensation)) {
                peace = true;
            }
        }
        if (peace) {
            if (!vida() && act_ordered(e.day, order_kind::kAccuse)) {
                marks.push_back("Quedasteis en paz con " + fuera + ", pero no olvidan que los acusasteis.");
            } else {
                marks.push_back(capital(case_house(k.house)) + " quedó en paz con " + fuera + ", pero no olvidan que los acusó.");
            }
            continue;
        }
        // P1623 (Iria §21.38): the state of the case, without «desde que» (the relation's cause is «postura»'s).
        const std::string on = " el " + day_month(world_.config().start_year, e.day) + "; no ha cedido nadie.";
        // Iria (26-12): right under the line of that accusation, «No ha cedido nadie.» alone.
        if (under == &e && marks.empty()) {
            marks.emplace_back("No ha cedido nadie.");
            continue;
        }
        if (!vida() && act_ordered(e.day, order_kind::kAccuse)) {
            marks.push_back("Acusasteis a " + fuera + on);
        } else {
            marks.push_back(capital(case_house(k.house)) + " acusó a " + fuera + on);
        }
    }
    return marks;
}

// P1474, P1477, P1478: how a case known or ended goes, one definition for `robos`
// and the reply of 10g. From the case, its claim and the log of `w`.
TextGame::CaseState TextGame::case_state(const TheftCase& k, const ConflictSystem& cs, const World& w) const {
    CaseState st;
    st.stolen = case_heads(w, k);
    st.lo = st.stolen;
    st.known = k.state == theft_code::kKnown;
    st.who = k.thief;
    // P1600: ours wounded in the case's chase or raid (its claim's wounds), and who died of them.
    if (k.conflict != 0) {
        std::vector<PersonId> hurt;
        for (const Event& e : w.events().between(k.day, w.days_elapsed())) {
            if (e.kind != event_kind::kWound || e.subject == 0 || chase_code::wound_conflict_of(e.value) != k.conflict) continue;
            const std::uint8_t phase = chase_code::wound_phase_of(e.value);
            if (phase != chase_code::kPhaseWound && phase != chase_code::kPhaseMortal) continue;
            const auto id = static_cast<PersonId>(e.subject);
            if (std::find(hurt.begin(), hurt.end(), id) == hurt.end()) hurt.push_back(id);
        }
        for (const PersonId id : hurt) {
            bool died = false;
            for (const Event& f : w.events().between(k.day, w.days_elapsed())) {
                died = died || (f.kind == event_kind::kDeath && f.subject == id && f.value == death_cause::kViolence);
            }
            if (died) {
                st.dead.push_back(id);
            } else {
                ++st.hurt;
            }
        }
    }
    if (k.phase == theft_code::kLetBe) {
        st.end = CaseEnd::kLetBe;
        return st;
    }
    // How it ended, from its last event 125.
    std::uint8_t end = theft_code::kEndKnown;
    for (const Event& e : w.events().between(k.day, w.days_elapsed())) {
        if (e.kind == event_kind::kCaseClosed && number_in(e) == k.number) end = theft_code::act_of(e.value);
    }
    if (k.phase == theft_code::kClosed && end == theft_code::kEndExpired && !st.known) {
        // QA 2 of the theft, point 8: given up before, it ended so (one closing only).
        st.end = case_let_be(k, w) ? CaseEnd::kLetBe : CaseEnd::kExpired;
        return st;
    }
    if (end == theft_code::kEndCeded) {
        for (const Event& e : w.events().between(k.day, w.days_elapsed())) {
            if (e.kind != event_kind::kAccusation || number_in(e) != k.number || theft_code::act_of(e.value) != theft_code::kCeded) continue;
            // What came back (the 55 «returned» right after the 123).
            const std::span<const Event> all = w.events().events();
            Heads back{};
            for (std::size_t i = static_cast<std::size_t>(&e - all.data()) + 1; i < all.size() && all[i].day == e.day; ++i) {
                const Event& f = all[i];
                if (f.kind == event_kind::kAccusation || f.kind == event_kind::kCaseClosed) break;
                if (f.kind != event_kind::kCompensationPaid || ((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) != conflict_value::kReturned) continue;
                for (std::size_t s = 0; s < back.size(); ++s) back[s] += static_cast<std::int32_t>((static_cast<std::uint64_t>(f.value) >> (8 * s)) & 0xFF);
            }
            st.end = CaseEnd::kCeded;
            st.who = static_cast<std::uint8_t>(e.object);
            if (count(back) > 0) {
                st.lo = back;
                st.back_part = count(back) < count(st.stolen);
            }
            return st;
        }
    }
    const Conflict* c = k.conflict != 0 ? cs.get(k.conflict) : nullptr;
    const bool returned = c != nullptr && count(c->returned) > 0;
    if (returned) {
        st.lo = c->returned;
        st.back_part = count(c->returned) < count(st.stolen);
    }
    // 0085 (P1410): they dropped the cattle and ran; caught going after them, or not.
    for (const Event& e : w.events().between(k.day + 1, std::min(k.day + 1, w.days_elapsed()))) {
        if (e.kind != event_kind::kChase || c == nullptr || static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32) != c->id) continue;
        const std::uint8_t met = chase_code::chase_encounter_of(e.value);
        if (chase_code::chase_caught_of(e.value) && (met == chase_code::kLetRun || met == chase_code::kGoAfter) && !c->open()) {
            st.end = st.known ? CaseEnd::kDroppedCaught : CaseEnd::kDropped;
            st.lo = st.stolen;
            st.back_part = false;
            return st;
        }
    }
    if (c != nullptr && !c->open() && c->outcome == conflict_code::kRecovered && k.raid == theft_code::kRaidWent) {
        // P1412: it came back from their castro (given back, or won).
        for (const Event& e : w.events().between(k.day, w.days_elapsed())) {
            if (e.kind == event_kind::kRaid && number_in(e) == k.number && e.day >= c->closed && e.day <= c->closed &&
                (theft_code::raid_what_of(e.value) == theft_code::kRaidGaveBack || theft_code::raid_what_of(e.value) == theft_code::kRaidClash)) {
                st.end = CaseEnd::kRaided;
                return st;
            }
        }
    }
    if (c != nullptr && !c->open()) {
        switch (c->outcome) {
            case conflict_code::kAgreement: st.end = CaseEnd::kBack; break;
            case conflict_code::kRecovered: st.end = CaseEnd::kRecovered; break;
            case conflict_code::kCompensation: st.end = CaseEnd::kCompensation; break;
            case conflict_code::kFight: st.end = returned ? CaseEnd::kBack : CaseEnd::kFight; break;
            case conflict_code::kFadeAway: st.end = CaseEnd::kFade; break;
            case conflict_code::kOath: st.end = CaseEnd::kOath; break;
            case conflict_code::kShunning: st.end = CaseEnd::kShunning; break;
            case conflict_code::kBreak: st.end = CaseEnd::kBreak; break;
            case conflict_code::kSettled: st.end = CaseEnd::kSettled; break;
            default: st.end = CaseEnd::kOther; break;
        }
        // Not known and all back: only when they dropped it (before the chase event was read).
        if (!st.known && (st.end == CaseEnd::kBack || st.end == CaseEnd::kRecovered)) st.end = CaseEnd::kDropped;
        return st;
    }
    if (c == nullptr && k.phase == theft_code::kClosed && !st.known) {
        st.end = CaseEnd::kDropped;
        return st;
    }
    if (k.phase == theft_code::kOpen && !st.known) {
        st.end = CaseEnd::kOpen;
        return st;
    }
    const bool group = neighbours_->neighbours().neighbours[k.thief].kind == neighbour_code::kGroup;
    st.end = group ? CaseEnd::kClaimOutsiders : returned ? CaseEnd::kClaimPart : CaseEnd::kClaim;
    return st;
}

// P1445, P1474, P1478 (Iria §21.6.4, §21.19.3): the words of `robos`.
std::string TextGame::case_state_words(const TheftCase& k) const {
    const CaseState st = case_state(k, *conflicts_, world_);
    return case_end_words(k, st) + case_toll_words(st);
}

std::string TextGame::some_names(const std::vector<PersonId>& ids, std::size_t most, bool others) const {
    std::vector<std::string> names;
    for (std::size_t i = 0; i < ids.size() && i < most; ++i) names.push_back(unique_name(ids[i]));
    if (ids.size() <= most) return join(names);
    std::string text;
    for (std::size_t i = 0; i < names.size(); ++i) text += (i == 0 ? "" : ", ") + names[i];
    const auto m = static_cast<std::int32_t>(ids.size() - most);
    return text + (others ? " y otros " + number_word(m, false) : " y " + number_word(m, false) + " más");
}

std::string TextGame::relation_words(std::uint8_t n, bool why) const {
    if (conflicts_ == nullptr || neighbours_ == nullptr || n >= neighbour_code::kCount) return {};
    const std::int32_t distrust = conflicts_->distrust_us(n);
    const std::int64_t today = world_.days_elapsed();
    std::string text = distrust >= neighbours_->neighbours().params.marriage_distrust_max ? "os guardan rencor: no habrá bodas con ellos"
                       : distrust >= conflicts_->data().params.neighbour_mediation_distrust_max ? "os miran con recelo: no mediarán"
                                                                                                : "os habláis";
    bool revenge = false;
    for (const Conflict& c : conflicts_->conflicts()) {
        revenge = revenge || (c.open() && c.cause == conflict_code::kCauseRevenge && !c.ours_complain && c.house != kNobody && c.neighbour == n);
    }
    if (revenge) text += "; pueden venir a vengarse";
    if (!why || distrust < conflicts_->data().params.neighbour_mediation_distrust_max) return text;
    // Its latest cause, and when it passes (Iria §21.32: years or «el tiempo»).
    const Grudge* last = nullptr;
    for (const Grudge& g : conflicts_->grudges()) {
        if (g.a == conflict_value::kNoNeighbour && g.b == n && g.amount > 0 && g.until > today && (last == nullptr || g.from >= last->from)) last = &g;
    }
    if (last == nullptr) return text;
    const std::string cause = relation_cause(n);
    if (cause.empty()) return text;
    // The longest grudge of theirs that still lasts says when it all passes.
    std::int64_t until = 0;
    for (const Grudge& g : conflicts_->grudges()) {
        if (g.a == conflict_value::kNoNeighbour && g.b == n && g.amount > 0) until = std::max(until, g.until);
    }
    return text + " (" + cause + (until - today > kDaysPerYear ? "; se pasará con los años)" : "; se pasará con el tiempo)");
}

// P1623: the latest cause of a neighbour's distrust (its latest grudge that still
// lasts; of that day, the latest act in the log), one definition for «postura».
std::string TextGame::relation_cause(std::uint8_t n) const {
    if (conflicts_ == nullptr || n >= neighbour_code::kCount) return {};
    const std::int64_t today = world_.days_elapsed();
    const Grudge* last = nullptr;
    for (const Grudge& g : conflicts_->grudges()) {
        if (g.a == conflict_value::kNoNeighbour && g.b == n && g.amount > 0 && g.until > today && (last == nullptr || g.from >= last->from)) last = &g;
    }
    if (last == nullptr) return {};
    std::string cause;
    for (const Event& e : world_.events().between(last->from, last->from)) {
        if (e.object != n) continue;
        if (e.kind == event_kind::kRaid) cause = "fuisteis a su castro el ";
        if (e.kind == event_kind::kAccusation) cause = "los acusasteis el ";
        if (e.kind == event_kind::kShowHerd) cause = "les pedisteis que sacaran su ganado el ";  // §21.34 (Iria)
    }
    if (!cause.empty()) {
        cause += day_month(world_.config().start_year, last->from);
    } else if (const Conflict* c = conflicts_->get(last->conflict); c != nullptr && c->life && c->ours_complain &&
                                                                    !life_dead_name(*c, world_).empty()) {
        cause = "por la muerte de " + life_dead_name(*c, world_);
    } else if (c != nullptr && c->life && !c->ours_complain) {
        cause = "por la muerte de uno de los suyos";
    } else if (c != nullptr && c->cause == conflict_code::kCauseTheft && c->house != kNobody) {
        cause = "por el robo a " + conflict_house(c->house);
    } else {
        cause = "por lo del " + day_month(world_.config().start_year, last->from);
    }
    return cause;
}

std::string TextGame::case_toll_words(const CaseState& st) const {
    if (st.end == CaseEnd::kOpen || st.end == CaseEnd::kClaim || st.end == CaseEnd::kClaimPart || st.end == CaseEnd::kClaimOutsiders) return {};
    std::string text;
    if (st.hurt == 1) text += " (volvió uno herido)";
    if (st.hurt > 1) text += " (volvieron " + number_word(st.hurt, false) + " heridos)";
    std::vector<std::string> names;
    for (const PersonId id : st.dead) names.push_back(unique_name(id));
    if (!names.empty()) text += (names.size() == 1 ? "; murió " : "; murieron ") + join(names);
    return text;
}

std::string TextGame::case_end_words(const TheftCase& k, const CaseState& st) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const std::string fuera = people(told_speech(nd, st.who));
    const std::string lo = st.back_part ? back_words(st.lo, st.stolen) : the_heads(st.lo);
    const std::string stolen = the_heads(st.stolen);
    const bool many = count(st.stolen) > 1;
    const std::string unknown = "; no se supo quién fue";
    switch (st.end) {
        case CaseEnd::kClaim:
        case CaseEnd::kClaimPart:
        case CaseEnd::kClaimOutsiders:
            return (k.proof ? "se sabe: " : "lo dan por sabido: ") + fuera +
                   (st.end == CaseEnd::kClaimOutsiders ? "; lo reclamarán por medio de quien trata con ellos" : "; la reclamación sigue");
        case CaseEnd::kBack: return "acabó: " + fuera + " devolvieron " + lo;
        case CaseEnd::kRecovered: return "acabó: los alcanzaron y " + fuera + " devolvieron " + lo;
        case CaseEnd::kRaided: {
            // P1412, P1532 (Iria §21.26.3): how it came back from their castro.
            std::string how;
            for (const Event& e : world_.events().between(k.day, world_.days_elapsed())) {
                if (e.kind == event_kind::kRaid && number_in(e) == k.number) {
                    bool blows = false;
                    how = raid_result_words(e, k, world_, blows);
                    break;
                }
            }
            return "acabó: fueron a " + fetch_it(st.stolen) + " al castro de " + fuera + ": " + (how.empty() ? fuera + " devolvieron " + lo : how);
        }
        case CaseEnd::kCompensation: return "acabó: " + fuera + " dieron algo por " + stolen;
        case CaseEnd::kCeded: return "acabó: " + fuera + ", sin reconocer nada, devolvieron " + lo;
        case CaseEnd::kFight: return "acabó: hubo golpes con " + fuera + ", y " + stolen + (many ? " no volvieron" : " no volvió");
        case CaseEnd::kFade: return "acabó: " + fuera + " no devolvieron " + stolen + ", y se dejó estar";
        case CaseEnd::kOath:
            return "acabó: " + fuera + " juraron que no fueron ellos, y " + stolen + (many ? " no volvieron" : " no volvió");
        case CaseEnd::kShunning: return "acabó: " + fuera + " no devolvieron " + stolen + ", y les retiraron el trato";
        case CaseEnd::kBreak: return "acabó: " + fuera + " no devolvieron " + stolen + "; con ellos ya no hay trato";
        case CaseEnd::kSettled: return "acabó: lo zanjasteis, y quedaron conformes";
        case CaseEnd::kLetBe: return st.known ? "acabó: se dio por perdido; fueron " + fuera : "acabó: se dio por perdido" + unknown;
        case CaseEnd::kDropped:
            return "acabó: soltaron " + stolen + " al verse seguidos, y " + (many ? "volvieron" : "volvió") + " a casa" + unknown;
        case CaseEnd::kDroppedCaught:  // Iria §21.21: say how it is known
            return "acabó: los alcanzaron, soltaron " + stolen + " y " + (many ? "volvieron" : "volvió") +
                   " a casa; los vieron de cerca: eran " + fuera;
        case CaseEnd::kExpired: return "pasado el año, ya no cuentan con " + see_it(st.stolen) + unknown;
        case CaseEnd::kOpen:
        case CaseEnd::kOther: break;
    }
    if (st.known) return "acabó: " + fuera + " no devolvieron " + stolen;
    return "acabó: " + stolen + (many ? " no volvieron" : " no volvió") + unknown;
}

// P1477: the case of a 10g line, if the castro knows today who it was.
const TheftCase* TextGame::known_line_case(const LifeSystem::TalkLine& line) const {
    if (line.fact.source != talk_source::kHouseTheft) return nullptr;
    const ConflictSystem* cs = copy_systems_.conflicts != nullptr ? copy_systems_.conflicts : conflicts_;
    if (cs == nullptr) return nullptr;
    const TheftCase* k = cs->theft_case(static_cast<std::uint32_t>((line.fact.value >> 16) & 0xFFFFFF));
    return k != nullptr && k->state == theft_code::kKnown ? k : nullptr;
}

// P1477 (Iria §21.19.5): the reply to «¿Y en qué ha quedado?», by the state of the case
// (the same case_state as `robos`); «casa»: who speaks is of the house robbed.
std::string TextGame::case_state_reply(const LifeSystem::TalkLine& line, const TheftCase& k, const ConflictSystem& cs, const World& w) const {
    const LifeSystem* life = copy_systems_.life != nullptr ? copy_systems_.life : life_;
    if (life == nullptr || !life->data().talk) return {};
    const std::vector<std::string>& r = life->data().talk->rhythm.house_theft_how;
    if (r.size() != 16) return {};
    const CaseState st = case_state(k, cs, w);
    const bool house = house_head(line.who) != kNobody && house_head(line.who) == house_head(line.fact.house);
    std::size_t i = 16;
    switch (st.end) {
        case CaseEnd::kClaim: i = house ? 1 : 0; break;
        case CaseEnd::kClaimOutsiders: i = house ? 3 : 2; break;
        case CaseEnd::kBack:
        case CaseEnd::kRecovered:
        case CaseEnd::kRaided: i = 4; break;
        case CaseEnd::kClaimPart: i = house ? 6 : 5; break;
        case CaseEnd::kCeded: i = 7; break;
        case CaseEnd::kCompensation: i = 8; break;
        case CaseEnd::kFight: i = 9; break;
        case CaseEnd::kFade:
        case CaseEnd::kOther: i = 10; break;
        case CaseEnd::kOath: i = 11; break;
        case CaseEnd::kShunning:
        case CaseEnd::kBreak: i = 12; break;
        case CaseEnd::kLetBe: i = house ? 15 : 13; break;
        case CaseEnd::kDroppedCaught: i = 14; break;
        default: break;
    }
    if (i >= r.size()) return {};
    std::string text = r[i];
    put(text, "{lo}", st.back_part ? back_words(st.lo, st.stolen) : the_heads(st.lo));
    // P1600: the same toll as «robos», before the reply's last stop.
    if (const std::string toll = case_toll_words(st); !toll.empty() && !text.empty() && (text.back() == '.' || text.back() == '!')) {
        const char end = text.back();
        text.pop_back();
        text += toll + end;
    }
    return talk_fill(line, text);
}

// P1475 (Iria §21.19.1): the three ways, with what each costs and gives, no figures.
std::string TextGame::theft_paths_words() const {
    return std::string("  Tres caminos para averiguar quién fue:\n"
                       "    acusar: lo más rápido; a veces ceden pronto; si no eran ellos, ofende\n"
                       "    ver-ganado: un día; ofende sean o no; negarse les pesa; si está, se ve\n") +
           (vida() ? "    preguntar: vas tú, un día fuera; no ofende; lo que oigas puede fallar\n"
                   : "    preguntar: uno pasa el día fuera; no ofende; lo que trae puede fallar\n");
}

// «ayuda robos» (P1475): the orders of the investigation and the three ways.
void TextGame::theft_help(std::ostream& out) const {
    if (!theft_cases_on()) {
        out << "Sin los vecinos no hay robos que averiguar (la partida se empezó con --sin-vecinos).\n";
        return;
    }
    out << "Los robos contra el castro:\n"
           "  robos          lo que se sabe de cada robo, con su número, y los vecinos con el suyo\n";
    if (vida()) {
        out << "  acusar <robo> <vecino> · ver-ganado <robo> <vecino> · preguntar <robo> <vecino> (vas tú) · dejarlo <robo>\n"
               "                 solo si encabezas la casa robada\n";
    } else {
        out << "  acusar <robo> <vecino> · ver-ganado <robo> <vecino> · preguntar <persona> <robo> <vecino> · dejarlo <robo>\n";
    }
    out << theft_paths_words();
    if (!vida()) {
        out << "  ir-a-por <robo> con el robo ya sabido, hasta un mes después: la casa robada va a buscarlo a su castro\n"
            << raid_paths_words();
    }
}

// P1412 (Antía's words, for Iria): until when it can still go (empty if it cannot).
std::string TextGame::raid_until_line(const TheftCase& k, std::int64_t day) const {
    if (vida() || conflicts_->raid_block(world_, k, day) != theft_code::kRaidCan) return {};
    const std::int64_t last = k.day + neighbours_->war().params.raid_days;
    return "Hasta el " + day_month(world_.config().start_year, last) + " aún se puede ir a " + fetch_it(case_heads(world_, k)) +
           " a su castro: ir-a-por " + std::to_string(k.number) + ". Es lo más rápido, pero lo tomarán como un ataque.";
}

// P1412: the two paths once it is known (Antía's words, for Iria; <= 70 characters each).
std::string TextGame::raid_paths_words() const {
    return "  Dos caminos para lo que ya se sabe:\n"
           "    ir-a-por: a su castro, de día; rápido; a menudo hay golpes\n"
           "    esperar: la reclamación sigue sola, con mediador; lenta, sin golpes\n";
}

void TextGame::seen_test_hook(std::span<const std::string_view> words, std::ostream& out) {
    if (!theft_cases_on() || words.size() != 1) {
        out << "(pruebas) «res-vista <robo>»: hoy alguien de la casa robada ve la res entre el ganado de quien se la llevó"
               " (se sabe quién fue, con la res vista; no se guarda ni se repite).\n";
        return;
    }
    std::uint32_t number = 0;
    for (const char ch : words[0]) number = ch >= '0' && ch <= '9' && number < 99999 ? number * 10 + static_cast<std::uint32_t>(ch - '0') : 0;
    const TheftCase* k = conflicts_->theft_case(number);
    if (k == nullptr || k->phase == theft_code::kClosed) {
        out << "(pruebas) No hay ningún robo abierto con ese número («robos»).\n";
        return;
    }
    if (!conflicts_->clue_for_test(world_, number, theft_code::kClueHerd, k->thief)) {
        out << "(pruebas) Ese robo ya no se puede averiguar.\n";
        return;
    }
    out << "(pruebas) Hoy en " << conflict_house(k->house) << " han visto " << the_beast(case_heads(world_, *k)) << " entre el ganado de "
        << people(told_speech(neighbours_->neighbours(), k->thief)) << ".\n";
}

// «ir-a-por <robo>» (P1412, the order 804): an errand to the house robbed.
void TextGame::raid_command(std::span<const std::string_view> words, std::ostream& out) {
    if (!theft_cases_on()) {
        out << "Sin los vecinos no hay robos que averiguar (la partida se empezó con --sin-vecinos).\n";
        return;
    }
    if (vida()) {
        // P1599 (Iria §21.32): the rule is the house's when it goes on its own.
        std::string casa = "la casa robada";
        if (words.size() == 1) {
            if (const std::optional<std::int64_t> n = number_of(words[0]); n && *n > 0) {
                if (const TheftCase* k = conflicts_->theft_case(static_cast<std::uint32_t>(*n)); k != nullptr) casa = conflict_house(k->house);
            }
        }
        out << "Aquí no lo decides tú: " << casa
            << " solo irá por su cuenta si han visto la res entre su ganado y quien la encabeza no es de los que esperan.\n";
        return;
    }
    if (words.size() != 1) {
        out << "ir-a-por <robo>   (los robos, con «robos»)\n";
        return;
    }
    std::int64_t number = 0;
    for (const char ch : words[0]) {
        if (ch < '0' || ch > '9' || number > 99999) {
            number = -1;
            break;
        }
        number = number * 10 + (ch - '0');
    }
    const TheftCase* k = number > 0 ? conflicts_->theft_case(static_cast<std::uint32_t>(number)) : nullptr;
    if (k == nullptr) {
        out << "No hay ningún robo con ese número («robos» los enseña).\n";
        return;
    }
    const NeighbourData& nd = neighbours_->neighbours();
    const std::int64_t today = world_.days_elapsed();
    const std::string casa = conflict_house(k->house);
    const std::string fuera = people(told_speech(nd, k->thief));
    const Heads heads = case_heads(world_, *k);
    switch (conflicts_->raid_block(world_, *k, today + 1)) {
        case theft_code::kRaidCan: break;
        case theft_code::kRaidNotKnown:
            out << "Aún no se sabe quién fue: no se puede ir a " << fetch_it(heads)
                << " a ningún castro. Con una sospecha, se acusa («acusar»).\n";
            return;
        case theft_code::kRaidFar:
            out << capital(fuera) << " viven lejos, fuera de la comarca: nadie va a " << fetch_it(heads) << " a su tierra. "
                << capital(casa) << " lo reclamará por medio de quien trata con ellos.\n";
            return;
        case theft_code::kRaidLate:
            out << "Ha pasado más de un mes desde el robo: ir ahora a " << fetch_it(heads)
                << " por la fuerza ya no es recuperar lo robado, es atacar. Queda la reclamación.\n";
            return;
        case theft_code::kRaidNothingLeft:
            // QA 4 of the theft, point 3 (P686, Iria §21.26.4): the night of the theft the claim is not open
            // yet when the order is applied tomorrow.
            out << (k->conflict == 0 && k->day == today ? "Hasta mañana no se sabe a quién reclamárselo.\n"
                                                                       : "De ese robo ya no queda nada que reclamar.\n");
            return;
        case theft_code::kRaidDone:
            out << (k->raid == theft_code::kRaidRefused ? capital(casa) + " ya dijo que no quería ir."
                                                         : capital(casa) + " ya fue a " + fetch_it(heads) + " a su castro.")
                << "\n";
            return;
        default: out << "La casa robada ya no está en el castro.\n"; return;
    }
    const Chase party = conflicts_->raid_party(world_, *k);
    if (!party.can || party.members.size() < 2) {
        // Iria §21.23.3: the ages of los que salen, from guerra.json (as lookout_age).
        const Role& r = neighbours_->war().roles[war_code::kRoleParty];
        out << "No hay dos que puedan ir: los hombres de " << r.age_min << " a " << r.age_max << " están heridos, en cama o cansados.\n";
        return;
    }
    OrderRequest request;
    request.day = today + 1;
    request.kind = order_kind::kRaid;
    request.target = k->house;
    request.params[0] = k->number;
    if (world_.submit_order(request) == kNoOrder) {
        out << "La cola no admite esa orden.\n";
        return;
    }
    record_order(request);
    (void)write_record(out);
    // P1595 (Iria §21.32): who would go, with the same function as tomorrow's party (raid_party).
    const std::string who = number_word(static_cast<std::int32_t>(party.members.size()), false) + ": " + some_names(party.members, 4, false);
    if (followed()) {
        out << "Te siguen: mañana " << casa << " irá al castro de " << fuera << " a " << fetch_it(heads)
            << ", con sus parientes y gente de otras casas. Mañana irán " << who << ".";
    } else {
        out << "Mañana se le pedirá a " << casa << " que vaya al castro de " << fuera << " a " << fetch_it(heads)
            << ", con sus parientes y gente de otras casas. Irían, si nada cambia, " << who << ". Es su ganado: dirá sí o no.";
    }
    out << " Entrar en su tierra lo tomarán como un ataque: a menudo hay golpes, y aunque salga bien, no lo olvidarán.";
    if (conflicts_->raid_strength(world_, *k, party) < Fixed::one()) out << " Ellos son más, y defienden su castro.";
    out << "\nLa otra vía es esperar: la reclamación sigue sola, con un mediador; es lenta, pero sin golpes.\n";
}

// `robos` (0085; P1442, P1445, P1446, P1450): the cases not found out, with
// their short lines, and those known or ended in the last year.
void TextGame::show_thefts(std::ostream& out) const {
    const NeighbourData& nd = neighbours_->neighbours();
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t start = world_.config().start_year;
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](const TheftCase& k) { return k.house >= 1 && k.house <= all.size() && all[k.house - 1].home == castro_; };
    const auto head_line = [&](const TheftCase& k) {
        return "  " + std::to_string(k.number) + " · " + capital(case_house(k.house)) + " · " + the_heads(case_heads(world_, k)) +
               " · la noche del " + day_month(start, k.day) + " · ";
    };
    const auto names = [&](std::uint16_t mask, const std::string& sep_last) {
        std::vector<std::string> list;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((mask & (1U << n)) != 0) list.push_back(people(told_speech(nd, n)));
        }
        std::string text;
        for (std::size_t i = 0; i < list.size(); ++i) text += (i == 0 ? "" : i + 1 == list.size() ? sep_last : ", de ") + list[i];
        return text;
    };
    bool any = false;
    out << "ROBOS SIN AVERIGUAR · lo que se sabe en " << world_.settlements().find(castro_)->name << "\n";
    for (const TheftCase& k : conflicts_->theft_cases()) {
        if (!ours(k) || k.phase != theft_code::kOpen || k.state == theft_code::kKnown) continue;
        any = true;
        std::uint16_t castros = 0;
        std::uint16_t groups = 0;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((k.suspects & (1U << n)) == 0 || k.weight[n] == 0) continue;
            if (nd.neighbours[n].kind == neighbour_code::kGroup) {
                groups = static_cast<std::uint16_t>(groups | (1U << n));
            } else {
                castros = static_cast<std::uint16_t>(castros | (1U << n));
            }
        }
        out << head_line(k);
        if (k.state == theft_code::kSuspected && (castros | groups) != 0) {
            out << "se sospecha de ";
            // P1461 (Iria §21.12.4): who refused to show their herd in this theft, first and marked.
            std::uint16_t refused = 0;
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                if ((castros & (1U << n)) != 0 && ConflictSystem::refused_to_show(k, n)) refused = static_cast<std::uint16_t>(refused | (1U << n));
            }
            castros = static_cast<std::uint16_t>(castros & ~refused);
            if (refused != 0) {
                // QA 3 of the theft, point 4 (Iria §21.12.4): the mark after each one who refused.
                // «y» before the last one only when nobody else follows.
                const int total = std::popcount(static_cast<unsigned>(refused));
                const bool more = castros != 0 || groups != 0;
                int i = 0;
                for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                    if ((refused & (1U << n)) == 0) continue;
                    out << (i == 0 ? "" : i + 1 == total && !more ? ", y de " : ", de ") << people(told_speech(nd, n))
                        << " (se negaron a sacar su ganado)";
                    ++i;
                }
                if (castros != 0) out << ", de ";
            }
            if (castros != 0) out << names(castros, " o de ");
            if ((castros | refused) != 0 && groups != 0) out << ", y de ";
            if (groups != 0) {
                std::string g = names(groups, " o ");
                for (std::size_t at = g.find(", de "); at != std::string::npos; at = g.find(", de ")) g.replace(at, 5, ", ");
                out << "gente de fuera: " << g;
            }
        } else {
            out << "no se sabe quién fue";
        }
        if (options_.details) out << " [fue: " << people(told_speech(nd, k.thief)) << "]";
        out << "\n";
        if (groups != 0) {
            out << "    De los de fuera: viven lejos, sin trato ni parientes por medio, y no hay a quién acusar ni a quién pedir"
                   " que saque su ganado. Si fueron ellos, solo se sabrá por quien los vio o por el rastro.\n";
        }
        const Event* last = nullptr;  // the last short line said (Iria, 26-12: «No ha cedido nadie.» under it)
        for (const Event& e : world_.events().between(k.day, today)) {
            if (!case_event(e) || number_in(e) != k.number) continue;
            const std::string line = case_short_line(e, k);
            if (line.empty()) continue;
            out << "    " << day_month(start, e.day) << ": " << line << "\n";
            last = &e;
        }
        // P1541 (QA 4, point 9): in Una vida, the night of the day lived: what she heard today is
        // already in «robos» (the copy has lived the day; the real world, not yet).
        if (vida() && slot_ >= agenda_code::kSlots && copy_ != nullptr && copy_->days_elapsed() > today) {
            const std::int64_t lived = copy_->days_elapsed();
            for (const Event& e : copy_->events().between(lived, lived)) {
                if (e.kind != event_kind::kAskBack || number_in(e) != k.number) continue;
                const std::string line = case_short_line(e, k, copy_.get());
                if (!line.empty()) out << "    " << day_month(start, e.day) << ": " << line << "\n";
                if (!line.empty()) last = nullptr;
            }
        }
        for (const std::string& m : case_marks(k, last)) out << "    " << m << "\n";
    }
    if (!any) {
        out << "  Ninguno: de los robos contra el castro, o se sabe quién fue o ya no hay nada que reclamar.\n";
    } else {
        std::vector<std::uint8_t> castros;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if (nd.neighbours[n].kind != neighbour_code::kGroup && neighbours_->exists(world_, n, world_.date().year)) castros.push_back(n);
        }
        std::string list;
        // P1596: each neighbour with the relation in words (its cause, in «postura»).
        for (std::size_t i = 0; i < castros.size(); ++i) {
            list += (i == 0 ? "" : " · ") + std::to_string(i + 1) + " " + people(told_speech(nd, castros[i])) + " (" + relation_words(castros[i], false) + ")";
        }
        // QA 2 of the theft, point 3: in Una vida too, with her form of «preguntar».
        if (vida()) {
            out << "  acusar <robo> <vecino> | ver-ganado <robo> <vecino> | preguntar <robo> <vecino> (vas tú) | dejarlo <robo>"
                   "   solo si encabezas la casa robada\n";
        } else {
            out << "  acusar <robo> <vecino> | ver-ganado <robo> <vecino> | preguntar <persona> <robo> <vecino> | dejarlo <robo>\n";
        }
        out << theft_paths_words();
        // P1608: the cause is in «postura»; said the first time the line is seen (not
        // saved: a loaded game says it once more, ADR 0063 §21.36).
        out << "  vecinos: " << list << (relation_hint_said_ ? "" : " («postura» dice por qué)") << "\n";
        relation_hint_said_ = true;
    }
    // P1790 (QA regalo R1): the bond of a gift or a feast, while it lasts.
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (nd.neighbours[n].kind == neighbour_code::kGroup || !neighbours_->exists(world_, n, world_.date().year)) continue;
        if (std::string bond = bond_line(n); !bond.empty()) {
            bond[0] = static_cast<char>(bond[0] >= 'A' && bond[0] <= 'Z' ? bond[0] - 'A' + 'a' : bond[0]);
            out << "  " << capital(people(told_speech(nd, n))) << ": " << bond << "\n";
        }
    }
    // QA 2 of the theft, point 12: known with the claim going on, apart from the ended ones.
    const auto claim_goes_on = [&](const TheftCase& k) {
        const Conflict* c = k.conflict != 0 ? conflicts_->get(k.conflict) : nullptr;
        return k.state == theft_code::kKnown && k.phase != theft_code::kLetBe && c != nullptr && c->open();
    };
    bool known = false;
    bool raid = false;
    for (const TheftCase& k : conflicts_->theft_cases()) {
        if (!ours(k) || !claim_goes_on(k)) continue;
        if (!known) out << "ROBOS SABIDOS · la reclamación sigue\n";
        known = true;
        out << head_line(k) << case_state_words(k) << "\n";
        // P1412: until when it can still go to their castro.
        if (const std::string line = raid_until_line(k, today + 1); !line.empty()) {
            out << "    " << line << "\n";
            raid = true;
        }
        for (const std::string& m : case_marks(k)) out << "    " << m << "\n";
    }
    if (raid && !vida()) out << raid_paths_words();
    // Point 8: ended in the last year (by the day it ended, or was given up),
    // and P1460 the attempts at the enclosure (no case: nothing to recover),
    // in the order of their nights.
    std::vector<std::pair<std::int64_t, std::string>> ended;
    for (const TheftCase& k : conflicts_->theft_cases()) {
        if (!ours(k) || (k.phase == theft_code::kOpen && k.state != theft_code::kKnown) || claim_goes_on(k)) continue;
        const std::int64_t end = k.closed >= 0 ? k.closed : case_let_be_day(k, world_);
        if ((end >= 0 ? end : k.day) < today - kDaysPerYear) continue;
        std::string text = head_line(k) + case_state_words(k) + "\n";
        for (const std::string& m : case_marks(k)) text += "    " + m + "\n";
        ended.emplace_back(k.day, std::move(text));
    }
    const std::int64_t from = std::max<std::int64_t>(0, today - kDaysPerYear);
    for (const Event& e : world_.events().between(from, today)) {
        if (e.kind != event_kind::kPenTheft || e.subject < 1 || e.subject > all.size() || all[e.subject - 1].home != castro_) continue;
        const bool has_case = std::any_of(conflicts_->theft_cases().begin(), conflicts_->theft_cases().end(),
                                          [&](const TheftCase& k) { return k.day == e.day && k.house == e.subject; });
        if (has_case) continue;
        Heads wanted{};
        for (const Event& f : world_.events().between(e.day, e.day)) {
            if (f.kind == event_kind::kCattleTheft && f.subject == e.subject) wanted = theft_heads(TheftValue::unpack(f.value));
        }
        ended.emplace_back(e.day, "  " + capital(case_house(e.subject)) + " · " + the_heads(wanted) + " · la noche del " +
                                      day_month(start, e.day) + " · intento: no se llevaron nada del cercado\n");
    }
    std::stable_sort(ended.begin(), ended.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    if (!ended.empty()) out << "ROBOS ACABADOS · del último año\n";  // P1478 (Iria §21.19.3)
    for (const auto& [day, text] : ended) out << text;
}

// «Preguntar donde viven …» the day `id` goes to ask (empty: not today).
std::string TextGame::asking_words(PersonId id) const {
    if (!vida() || copy_ == nullptr || copy_systems_.conflicts == nullptr || neighbours_ == nullptr) return {};
    for (const AskAround& a : copy_systems_.conflicts->asking()) {
        if (a.person == id && a.day == copy_->days_elapsed() && a.neighbour < neighbour_code::kCount) {
            return "Preguntar donde viven " + people(told_speech(neighbours_->neighbours(), a.neighbour));
        }
    }
    return {};
}

// QA 2 of the theft, point 10: the theft, then the enclosure and the chase,
// the wounds and the deaths, and what follows (the claim, the stance).
std::uint8_t TextGame::story_step(std::uint32_t kind, std::uint32_t story) noexcept {
    if ((story & kInsideStory) != 0 && kind == event_kind::kConflictClosed) return 3;  // P1542: the fight, then its wounds
    if ((story & kInsideStory) != 0 && kind == event_kind::kConflictOpened) return 1;  // ADR 0104: a dispute you spoke in
    if (kind == event_kind::kIntervention) return 2;
    switch (kind) {
        case event_kind::kCattleTheft: return 1;
        case event_kind::kPenTheft: return 2;
        case event_kind::kChase:
        case event_kind::kThievesChoice:
        case event_kind::kRaidAnswer:  // P1412: going to their castro, as a chase
        case event_kind::kRaid:
        case event_kind::kClash: return 3;
        case event_kind::kWound: return 4;
        case event_kind::kConflictOpened:
        case event_kind::kConflictClosed:
        case event_kind::kCompensationPaid:
        case event_kind::kStanceChange: return 5;
        default: return 0;
    }
}

// P1451: the theft case an event of the parte belongs to (0: none).
std::uint32_t TextGame::story_of(const Event& e, std::size_t index, const ConflictSystem* source, const World* lived) const {
    const ConflictSystem* conflicts = source != nullptr ? source : conflicts_;
    const World& world = lived != nullptr ? *lived : world_;
    if (conflicts == nullptr) return 0;
    // ADR 0104: a dispute between houses you mediated or settled is one entry (its opening, your word, how it closed).
    const auto pleaded = [&](std::uint32_t id) -> std::uint32_t {
        const Conflict* c = conflicts->get(id);
        if (c == nullptr || !c->inside()) return 0;
        const std::span<const PleaAct> acts = conflicts->pleas();
        return std::any_of(acts.begin(), acts.end(), [&](const PleaAct& a) { return a.conflict == id; }) ? kInsideStory | id : 0;
    };
    if (e.kind == event_kind::kIntervention) return pleaded(e.subject);
    if (!conflicts->defence_on()) {
        if (e.kind == event_kind::kConflictOpened || e.kind == event_kind::kConflictClosed) return pleaded(conflict_value::id_of(e.value));
        return 0;
    }
    const std::span<const TheftCase> cases = conflicts->theft_cases();
    const auto by_conflict = [&](std::uint32_t id) -> std::uint32_t {
        if (id == 0) return 0;
        for (const TheftCase& k : cases) {
            if (k.conflict == id) return k.number;
        }
        // The insult of an accusation of a case (P1446).
        const Conflict* c = conflicts->get(id);
        // R6 (QA of Uxía, 26-12): a conflict born of a case's claim or of its raid («por la
        // vida», «por los golpes») goes with the nearest case up its parents. By the root
        // alone it went to the first case of the chain (a theft of revenge shares the root
        // of the one before, CF8), often a theft of the year before.
        for (const Conflict* up = c; up != nullptr && up->parent != 0; up = conflicts->get(up->parent)) {
            for (const TheftCase& k : cases) {
                if (k.conflict == up->parent) return k.number;
            }
        }
        // P1620: a conflict born of the case's claim (the revenge «por los golpes»), by its root.
        if (c != nullptr && c->root != 0 && c->root != id) {
            for (const TheftCase& k : cases) {
                const Conflict* kc = k.conflict != 0 ? conflicts->get(k.conflict) : nullptr;
                if (kc != nullptr && kc->root == c->root) return k.number;
            }
        }
        const std::span<const Event> log = world.events().events();
        if (c != nullptr && c->cause == conflict_code::kCauseInsults && c->origin >= 0 &&
            static_cast<std::size_t>(c->origin) < log.size() && log[static_cast<std::size_t>(c->origin)].kind == event_kind::kAccusation) {
            return number_in(log[static_cast<std::size_t>(c->origin)]);
        }
        return 0;
    };
    switch (e.kind) {
        case event_kind::kCattleTheft:
            for (const TheftCase& k : cases) {
                if (k.origin == static_cast<std::int64_t>(index)) return k.number;
            }
            return 0;
        case event_kind::kPenTheft:
            for (const TheftCase& k : cases) {
                if (k.day == e.day && k.house == e.subject) return k.number;
            }
            return 0;
        case event_kind::kTheftKnowledge:
        case event_kind::kTheftClue:
        case event_kind::kAccusation:
        case event_kind::kShowHerd:
        case event_kind::kCaseClosed:
        case event_kind::kAskBack:
        case event_kind::kRaidAnswer:
        case event_kind::kRaid: return number_in(e);
        case event_kind::kChase:
        case event_kind::kThievesChoice: return by_conflict(number_in(e));
        case event_kind::kWound: {
            const std::uint32_t id = chase_code::wound_conflict_of(e.value);
            if (const std::uint32_t n = by_conflict(id); n != 0) return n;
            const Conflict* c = id != 0 ? conflicts->get(id) : nullptr;
            return c != nullptr && c->inside() ? kInsideStory | id : 0;  // P1542
        }
        case event_kind::kDeath:  // P1622: a death of a wound of the case stays in its story
            if (e.value != death_cause::kViolence) return 0;
            if (const Event* f = mortal_wound_of(e, world); f != nullptr) return by_conflict(chase_code::wound_conflict_of(f->value));
            return 0;
        case event_kind::kStanceChange:  // point 10: «el castro se pone atento» after the theft of that night
            for (auto it = cases.rbegin(); it != cases.rend(); ++it) {
                if (it->day == e.day) return it->number;
            }
            return 0;
        case event_kind::kConflictOpened: {
            const std::uint32_t id = conflict_value::id_of(e.value);
            if (const std::uint32_t n = by_conflict(id); n != 0) return n;
            return pleaded(id);
        }
        case event_kind::kConflictClosed: {
            const std::uint32_t id = conflict_value::id_of(e.value);
            if (const std::uint32_t n = by_conflict(id); n != 0) return n;
            if (const std::uint32_t n = pleaded(id); n != 0) return n;
            const Conflict* c = conflicts->get(id);
            // P1542: a fight between houses of ours, with its wounds of that day.
            return c != nullptr && c->inside() && conflict_value::outcome_of(e.value) == conflict_code::kFight ? kInsideStory | id : 0;
        }
        default: return 0;
    }
}

// P1622: the mortal wound a violent death came of (the latest of that person up to its day; null: none).
const Event* TextGame::mortal_wound_of(const Event& death, const World& w) {
    const std::span<const Event> log = w.events().events();
    for (std::size_t i = log.size(); i-- > 0;) {
        const Event& f = log[i];
        if (f.day > death.day || f.kind != event_kind::kWound || f.subject != death.subject) continue;
        const std::uint8_t phase = chase_code::wound_phase_of(f.value);
        if (phase == chase_code::kPhaseMortal || phase == chase_code::kPhaseDead || phase == chase_code::kPhaseWound) return &f;
    }
    return nullptr;
}

// P1620 (ADR 0063 §21.37): cause before effect in the story of a theft. Each
// wound right under what caused it (the chase or the raid, or the fight of the
// claim that day); then the claim «por los golpes» born of it, and how it stays.
std::uint8_t TextGame::story_place(const Event& e, std::uint32_t story, bool& child) const {
    child = false;
    // Outside a case (the attempt at the enclosure, P1460) and a fight between houses (P1542): as it was.
    if (story == 0 || (story & kInsideStory) != 0 || conflicts_ == nullptr) return story_step(e.kind, story);
    const TheftCase* k = conflicts_->theft_case(story);
    const std::uint32_t own = k != nullptr ? k->conflict : 0;
    const auto born = [&](std::uint32_t id) { return id != 0 && id != own && conflicts_->get(id) != nullptr; };
    const auto fight_on = [&](std::uint32_t id) {
        for (const Event& f : world_.events().between(e.day, e.day)) {
            if (f.kind == event_kind::kConflictClosed && conflict_value::id_of(f.value) == id &&
                conflict_value::outcome_of(f.value) == conflict_code::kFight) {
                return true;
            }
        }
        return false;
    };
    // P1641: a death of a wound goes under the last wound of its day (36 under the
    // chase's, 63 under a fight's, 62), before the claim «por la vida» (70) and the
    // second part of a fight's line (kPlaceDeferred); on another day, among that day's lines.
    const auto death_place = [&]() -> std::uint8_t {
        // The wound it died of, if it was in a fight of that day (theirs is the death itself).
        const Event* own_wound = e.kind == event_kind::kWound ? &e : mortal_wound_of(e, world_);
        if (own_wound != nullptr && own_wound->day == e.day && fight_on(chase_code::wound_conflict_of(own_wound->value))) return 63;
        const Event* const base = world_.events().events().data();
        for (const Event& f : world_.events().between(e.day, e.day)) {
            if (f.kind != event_kind::kWound || &f == &e) continue;
            const std::uint8_t phase = chase_code::wound_phase_of(f.value);
            if (phase == chase_code::kPhaseCured || phase == chase_code::kPhaseSequel) continue;
            if (f.subject == 0 && phase == chase_code::kPhaseMortal) continue;
            const std::uint32_t id = chase_code::wound_conflict_of(f.value);
            if (id != 0 && fight_on(id) && story_of(f, static_cast<std::size_t>(&f - base)) == story) return 63;
        }
        return 36;
    };
    switch (e.kind) {
        case event_kind::kCattleTheft: return 10;
        case event_kind::kPenTheft: return 20;
        case event_kind::kChase:
        case event_kind::kThievesChoice:
        case event_kind::kRaidAnswer:
        case event_kind::kRaid:
        case event_kind::kClash: return 30;
        case event_kind::kWound: {
            const std::uint32_t id = chase_code::wound_conflict_of(e.value);
            child = born(id);
            // P1641: theirs that killed («Llega la noticia de que uno de … murió de la herida») is a death.
            if (e.subject == 0 && chase_code::wound_phase_of(e.value) == chase_code::kPhaseMortal) return death_place();
            return id != 0 && fight_on(id) ? 62 : 35;  // under the fight of that day, else under the chase
        }
        case event_kind::kDeath:
            if (const Event* f = mortal_wound_of(e, world_); f != nullptr) child = born(chase_code::wound_conflict_of(f->value));
            return death_place();
        case event_kind::kConflictOpened: {
            child = born(conflict_value::id_of(e.value));
            return child ? 70 : 50;  // the claim; the claim «por los golpes» after the fight
        }
        case event_kind::kConflictClosed:
            child = born(conflict_value::id_of(e.value));
            return conflict_value::outcome_of(e.value) == conflict_code::kFight ? 60 : 80;
        case event_kind::kCompensationPaid:
        case event_kind::kStanceChange: return 80;
        default: return 0;
    }
}

// P1621 (Iria §21.38): the heading of a story from an older parte, or of the claim «por los golpes» apart.
std::string TextGame::story_heading(std::uint32_t story, bool blows) const {
    const TheftCase* k = conflicts_ != nullptr ? conflicts_->theft_case(story) : nullptr;
    if (k == nullptr) return {};
    const Heads heads = case_heads(world_, *k);
    std::size_t species = 0;
    for (const std::int32_t h : heads) species += h > 0 ? 1 : 0;
    const bool many = count(heads) > 1;
    const std::string lo = species == 1 ? the_heads(heads) : std::string("el ganado");
    const std::string robbed = species == 1 && all_feminine(heads) ? (many ? "robadas" : "robada")
                               : species == 1 && many              ? "robados"
                                                                   : "robado";
    if (!blows) {
        // R7 (QA of Uxía): the year too if the theft is of a year before. [→ IRIA]
        const std::int32_t start = world_.config().start_year;
        const bool same_year = date_from_days(start, k->day).year == date_from_days(start, world_.days_elapsed()).year;
        return "Lo " + de(lo) + " de " + case_house(k->house) + ", " + robbed + " el " +
               (same_year ? day_month(start, k->day) : format_date_es(date_from_days(start, k->day))) + ":";
    }
    const Conflict* c = k->conflict != 0 ? conflicts_->get(k->conflict) : nullptr;
    const std::uint8_t n = c != nullptr ? c->neighbour : k->thief;
    return "Lo de los golpes con " + people(told_speech(neighbours_->neighbours(), n)) + ", por " + lo + " de " + case_house(k->house) + ":";
}

// P1622 (Iria §21.38): the same voice said again by `others`, the last on `last_day`.
std::string TextGame::same_voice_words(std::int32_t others, std::int64_t first_day, std::int64_t last_day) const {
    const std::string when = day_month(world_.config().start_year, last_day);
    if (others == 1) return last_day == first_day ? "(y otro dijo lo mismo)" : "(y otro dijo lo mismo el " + when + ")";
    const std::string text = "(y otros " + number_word(others, false) + " dijeron lo mismo";
    return last_day == first_day ? text + ")" : text + "; el último, el " + when + ")";
}

// R4 (P1623): a step of a theft of ours, a raid, a chase or a fight with the neighbours on `day`.
bool TextGame::war_step_on(const World& w, const ConflictSystem& cs, std::int64_t day) const {
    const auto outside = [&](std::uint32_t id) {
        const Conflict* c = cs.get(id);
        return c != nullptr && !c->inside();
    };
    for (const Event& f : w.events().between(day, day)) {
        switch (f.kind) {
            case event_kind::kCattleTheft:
                if (f.subject != 0) return true;
                break;
            case event_kind::kPenTheft:
            case event_kind::kChase:
            case event_kind::kClash:
            case event_kind::kRaid: return true;
            case event_kind::kWound:
                if (chase_code::wound_phase_of(f.value) == chase_code::kPhaseWound &&
                    (f.subject == 0 || outside(chase_code::wound_conflict_of(f.value)))) {
                    return true;
                }
                break;
            case event_kind::kConflictClosed:
                if (conflict_value::outcome_of(f.value) == conflict_code::kFight && outside(conflict_value::id_of(f.value))) return true;
                break;
            default: break;
        }
    }
    return false;
}

// P1446 (Iria §21.6.5): the insult of those who denied, closed by the proof seen.
std::string TextGame::sworn_close_line(const Event& e, const Conflict& c, const ConflictSystem& source, const World& lived) const {
    const std::span<const Event> log = lived.events().events();
    if (c.origin < 0 || static_cast<std::size_t>(c.origin) >= log.size()) return {};
    const Event& accusation = log[static_cast<std::size_t>(c.origin)];
    if (accusation.kind != event_kind::kAccusation || theft_code::act_of(accusation.value) != theft_code::kDenied) return {};
    const TheftCase* k = source.theft_case(number_in(accusation));
    if (k == nullptr || !k->proof) return {};
    std::uint8_t how = 0xFF;
    for (const Event& f : lived.events().between(e.day, e.day)) {
        if (f.kind == event_kind::kTheftKnowledge && number_in(f) == k->number && theft_code::state_of(f.value) == theft_code::kKnown) {
            how = theft_code::how_of(f.value);
        }
    }
    if (how != theft_code::kHowProof && how != theft_code::kHowCaught) return {};
    const std::string fuera = people(told_speech(neighbours_->neighbours(), c.neighbour));
    if (how == theft_code::kHowProof) {
        return "Con " + the_beast(case_heads(lived, *k)) + " vista entre su ganado, " + fuera +
               " ya no pueden decirse ofendidos: juraron en falso.";
    }
    return "Ahora que se sabe que fueron ellos, " + fuera + " ya no pueden decirse ofendidos: juraron en falso.";
}

}  // namespace galsim::text
