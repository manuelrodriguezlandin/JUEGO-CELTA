// The conflicts of the thefts in the text prototype (ADR 0063 §11.4, P718):
// one line in the parte when a conflict opens and one when it closes, with
// Iria's phrases (18-12-2026), and the «cuentas» block of --pruebas with the
// exact numbers. The neighbours stay off in the normal text until stage 4
// (P684): this is seen with --vecinos --pruebas.

#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/neighbours.hpp"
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
    const Conflict* c = conflicts_->get(id);
    if (c == nullptr) return {};
    const auto& who = neighbours_->neighbours().neighbours;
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

void TextGame::conflict_test_view(std::ostream& out) const {
    if (conflicts_ == nullptr || neighbours_ == nullptr || !conflicts_->enabled()) return;
    const auto& who = neighbours_->neighbours().neighbours;
    out << "Cuentas (pruebas, ADR 0063 §11.4):\n";
    bool any = false;
    for (const Conflict& c : conflicts_->conflicts()) {
        if (!c.open()) continue;
        any = true;
        out << "  conflicto " << c.id << ": ";
        if (c.house == kNobody) {
            out << kNeighbourIds[c.complainant] << " contra " << kNeighbourIds[c.neighbour];
        } else if (c.ours_complain) {
            out << "casa " << c.house << " contra " << kNeighbourIds[c.neighbour];
        } else {
            out << kNeighbourIds[c.neighbour] << " contra casa " << c.house;
        }
        out << " · " << kConflictCauseIds[c.cause] << " · escala " << (c.scale == conflict_scale::kB ? "B" : "C")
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
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (!neighbours_->exists(world_, n, world_.date().year)) continue;
        out << "  " << kNeighbourIds[n] << " («" << who[n].speech << "»): fama " << neighbours_->state(n).fame
            << " · recelo " << conflicts_->distrust_us(n) << " · cuentas abiertas " << conflicts_->open_with(n)
            << " · hambre " << neighbours_->state(n).hunger << "\n";
    }
}

}  // namespace galsim::text
