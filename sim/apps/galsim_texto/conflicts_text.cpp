// The conflicts of the thefts in the text prototype (ADR 0063 §11.4, P718):
// one line in the parte when a conflict opens and one when it closes, with
// Iria's phrases (18-12-2026), and the «cuentas» block of --pruebas with the
// exact numbers. The neighbours stay off in the normal text until stage 4
// (P684): this is seen with --vecinos --pruebas. The causes inside (3b, ADR
// 0063 §12.5, P722) are on in the normal text: Iria's phrases of §12.5.

#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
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

}  // namespace

std::string TextGame::conflict_event_line(const Event& e) const {
    if (conflicts_ == nullptr || neighbours_ == nullptr || !conflicts_->enabled()) return {};
    const std::uint32_t id = e.kind == event_kind::kNeighbourMediation || e.kind == event_kind::kConflictOpened ||
                                     e.kind == event_kind::kConflictClosed
                                 ? conflict_value::id_of(e.value)
                                 : 0;
    const auto& who = neighbours_->neighbours().neighbours;
    // {casa} of a house of ours: «tu casa» in Una vida (ADR 0063 §12.5).
    const auto house_name = [&](PersonId house) {
        if (vida() && agenda_ != nullptr && life_->led() != kNobody && agenda_->household_of(life_->led()) == house) {
            return std::string("tu casa");
        }
        const PersonId head = house_head(house);
        return "la casa de " + plain_name(head != kNobody ? head : house);
    };
    if (e.kind == event_kind::kSetAside) {
        // The start is the line of the outcome; this is the way back.
        if (e.value != 0 || e.subject < 1) return {};
        return capital(house_name(static_cast<PersonId>(e.subject))) + " vuelve a contar para todos.";
    }
    const Conflict* c = conflicts_->get(id);
    if (c == nullptr) return {};
    if (c->cause != conflict_code::kCauseTheft && c->cause != conflict_code::kCauseRevenge) {
        return inside_conflict_line(e, *c);
    }
    const std::string fuera = people(who[c->neighbour].speech);
    // {casa}: «la casa de» + who heads it today (its own name if it is gone).
    std::string casa;
    if (c->house != kNobody) {
        const PersonId head = house_head(c->house);
        casa = "la casa de " + plain_name(head != kNobody ? head : c->house);
    }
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
        return "Dicen que " + fuera + " se llevaron ganado " + de(who[c->complainant].speech) + ".";
    }
    if (e.kind == event_kind::kNeighbourMediation) {
        return capital(people(who[e.object].speech)) + " se ofrecen a hablar entre " + casa + " y " + fuera + ".";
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
                if (c->mediator != conflict_value::kNoNeighbour) line += ", con " + people(who[c->mediator].speech) + " de por medio";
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

std::string TextGame::inside_conflict_line(const Event& e, const Conflict& c) const {
    using namespace conflict_code;
    const auto& who = neighbours_->neighbours().neighbours;
    const auto house_name = [&](PersonId house) {
        if (vida() && agenda_ != nullptr && life_->led() != kNobody && agenda_->household_of(life_->led()) == house) {
            return std::string("tu casa");
        }
        const PersonId head = house_head(house);
        return "la casa de " + plain_name(head != kNobody ? head : house);
    };
    // Scale A: {casa} complains about {casa2}. Scale B inside: {fuera} about {casa2}.
    const bool a = c.inside();
    const std::string casa = a ? house_name(c.house) : std::string{};
    const std::string casa2 = house_name(a ? c.accused : c.house);
    const std::string fuera = a ? std::string{} : people(who[c.neighbour].speech);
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
        std::string person = c.who != kNobody ? plain_name(c.who) : std::string("alguien");
        // Two people of the same name (a child of another house): say whose it is.
        if (c.cause == kCauseStrayCattle && c.who != kNobody && a && casa == "la casa de " + person && house_head(c.house) != c.who) {
            person += ", de " + casa2 + ",";
        }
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
                return "En " + feast_name(c.site) + ", " + plain_name(c.who) + ", " + de(casa2) + ", ofendió a " +
                       plain_name(c.whom) + "; " + casa + " no lo deja pasar.";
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
    switch (outcome) {
        case kFadeAway: return "Lo de " + casa + " y " + casa2 + " se ha quedado en nada.";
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
            return "Como " + casa2 + " no quiso arreglarlo, las demás casas la dejan aparte: nadie le echa una mano.";
        case kFight: return "Lo de " + casa + " y " + casa2 + " acabó a golpes; los separaron los parientes.";
        case kBreak: return capital(casa) + " y " + casa2 + " ya no se hablan.";
        case kLeaves: {
            // The one of the two that went (P729): the house whose people live elsewhere now.
            const Person* first = world_.people().find(c.house);
            const bool house_left = first != nullptr && first->home != castro_;
            const PersonId gone = house_left ? c.house : c.accused;
            const PersonId stays = house_left ? c.accused : c.house;
            const Person* g = world_.people().find(gone);
            const std::string where = g != nullptr ? settlement_name(g->home) : std::string("Alto do Castro");
            // The house that went is no longer a house of ours: its name, not its head of today.
            const std::string gone_name = "la casa de " + plain_name(gone);
            return "Los de " + gone_name + " se van " + to(where) + ", con los suyos: después de lo de " + house_name(stays) +
                   ", no quieren seguir aquí.";
        }
        default: return {};
    }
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
    out << "Cuentas (pruebas, ADR 0063 §11.4):\n";
    bool any = false;
    for (const Conflict& c : conflicts_->conflicts()) {
        if (!c.open()) continue;
        any = true;
        out << "  conflicto " << c.id << ": ";
        if (c.inside()) {
            out << "casa " << c.house << " contra casa " << c.accused;
        } else if (c.house == kNobody) {
            out << kNeighbourIds[c.complainant] << " contra " << kNeighbourIds[c.neighbour];
        } else if (c.ours_complain) {
            out << "casa " << c.house << " contra " << kNeighbourIds[c.neighbour];
        } else {
            out << kNeighbourIds[c.neighbour] << " contra casa " << c.house;
        }
        out << " · " << kConflictCauseIds[c.cause] << " · escala " << (c.inside() ? "A" : c.scale == conflict_scale::kB ? "B" : "C")
            << " · peso " << int{c.weight} << " · M" << int{c.moment} << " el día " << c.due
            << (c.witnesses ? " · con testigos" : " · sin testigos") << " · eslabón " << int{c.chain};
        if (c.mediator != conflict_value::kNoNeighbour) out << " · media " << kNeighbourIds[c.mediator];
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
        out << "  recelo entre las casas " << g.a << " y " << g.b << ": " << conflicts_->distrust_houses(g.a, g.b, today)
            << " (parte del conflicto " << g.conflict << ", hasta el día " << g.until << ")\n";
    }
    for (const SetAside& a : conflicts_->set_aside_houses()) {
        out << "  casa " << a.house << " apartada (conflicto " << a.conflict << ", " << a.members.size()
            << " personas) hasta el día " << a.until << "\n";
    }
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (!neighbours_->exists(world_, n, world_.date().year)) continue;
        out << "  " << kNeighbourIds[n] << " («" << who[n].speech << "»): fama " << neighbours_->state(n).fame
            << " · recelo " << conflicts_->distrust_us(n) << " · cuentas abiertas " << conflicts_->open_with(n)
            << " · hambre " << neighbours_->state(n).hunger << "\n";
    }
}

}  // namespace galsim::text
