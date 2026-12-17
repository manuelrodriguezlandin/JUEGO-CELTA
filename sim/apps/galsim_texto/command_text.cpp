// The command of El común in the text prototype (ADR 0062; modos-de-juego.md
// §4.10, P444-P447): the prestige and the rank in the parte, the choices of
// every "no" to an errand (Dejarlo, Pedírselo a otra casa, Mandar · N) and
// the orders «mandar <persona>» and «imponer <n.º>».

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

std::string signed_text(std::int64_t n) { return (n > 0 ? "+" : n < 0 ? "−" : "") + std::to_string(n < 0 ? -n : n); }

}  // namespace

std::string rank_words(std::uint8_t rank) {
    switch (rank) {
        case prestige_code::kHeard: return "Te oyen";
        case prestige_code::kListened: return "Te escuchan";
        case prestige_code::kFollowed: return "Te siguen";
        case prestige_code::kCommand: return "Mandas";
        default: return "";
    }
}

std::string TextGame::prestige_bar() const {
    if (prestige_ == nullptr) return {};
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr) return {};
    std::string line = "Prestigio: " + std::to_string(c->prestige) + " · " + rank_words(c->rank);
    if (c->rival != kNobody) line += " · voz rival: " + plain_name(c->rival);
    return line;
}

std::string TextGame::command_event_line(const Event& e) const {
    if (prestige_ == nullptr) return {};
    switch (e.kind) {
        case event_kind::kPrestigeSeason: {
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            const std::int32_t amount = event_kind::prestige_amount(e.value);
            const std::uint32_t houses = e.object;
            if (event_kind::prestige_cause(e.value) == prestige_code::kHousesWell) {
                return "al cerrar la estación, " + std::to_string(houses) + (houses == 1 ? " casa está bien" : " casas están bien") +
                       " (comen, duermen bajo techo, sin cargar de más): " + signed_text(amount) + " de prestigio.";
            }
            return "al cerrar la estación, " + std::to_string(houses) + (houses == 1 ? " casa lo pasa mal" : " casas lo pasan mal") +
                   " (hambre, sin techo en invierno o la más cargada de encargos): " + signed_text(amount) + " de prestigio.";
        }
        case event_kind::kRankChange: {
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            const auto rank = static_cast<std::uint8_t>(e.object);
            const auto old = static_cast<std::uint8_t>(e.value & 0xFF);
            const std::int64_t trust = e.value >> 8;
            std::string line = rank > old ? "las casas confían más en ti (confianza media " + std::to_string(trust) + "): «" +
                                                rank_words(rank) + "»."
                                          : "las casas confían menos en ti (confianza media " + std::to_string(trust) + "): «" +
                                                rank_words(rank) + "».";
            switch (rank) {
                case prestige_code::kHeard: line += " Ya no puedes mandar lo que te rechazan."; break;
                case prestige_code::kListened:
                    line += rank > old ? " Puedes mandar un encargo rechazado, pagando prestigio." : " Ya no puedes zanjar.";
                    break;
                case prestige_code::kFollowed:
                    line += rank > old ? " Tu palabra pesa más: podrás zanjar las disputas entre casas con un arreglo, salvo que una no se fíe de ti." : " Ya no puedes imponer.";
                    break;
                case prestige_code::kCommand: line += " Puedes imponer una votación perdida, pagando mucho."; break;
                default: break;
            }
            return line;
        }
        case event_kind::kRivalVoice: {
            if (static_cast<SettlementId>(e.object) != castro_ || e.subject == kNobody) return {};
            if (e.value == 1) {
                return "las casas ya no te hacen caso: " + name_of(e.subject) + " habla por ellas («Eso que lo diga " +
                       plain_name(e.subject) + "»).";
            }
            return plain_name(e.subject) + " ya no habla por las casas.";
        }
        case event_kind::kPrestigeSpent: {
            if (static_cast<SettlementId>(e.subject) != castro_ ||
                event_kind::prestige_cause(e.value) != prestige_code::kImposed) {
                return {};  // the commanded errands are told with their answer
            }
            const Order* o = world_.orders().find(e.object);
            const Proposal* p = o != nullptr && assembly_ != nullptr ? assembly_->data().find(o->kind) : nullptr;
            return "impones «" + (p != nullptr ? p->name : std::string("la propuesta")) + "»: " +
                   signed_text(-event_kind::prestige_amount(e.value)) +
                   " de prestigio; las casas que votaron en contra te escuchan menos.";
        }
        default: return {};
    }
}

std::string TextGame::commanded_line(const Event& e) const {
    // The price: the spending recorded the same day for this person.
    std::int32_t price = 0;
    for (const Event& s : world_.events().between(e.day, e.day)) {
        if (s.kind == event_kind::kPrestigeSpent && s.object == e.subject &&
            event_kind::prestige_cause(s.value) == prestige_code::kCommanded) {
            price = event_kind::prestige_amount(s.value);
        }
    }
    const bool woman = e.subject <= world_.people().size() && world_.people().all()[e.subject - 1].sex == Sex::Female;
    return std::string(woman ? " porque la mandas (" : " porque lo mandas (") + signed_text(-price) +
           " de prestigio; su casa te escucha menos)";
}

std::string TextGame::refusal_options(PersonId id, std::uint8_t errand, std::uint8_t place, std::int64_t days,
                                      std::uint8_t reason) const {
    if (prestige_ == nullptr || zones_ == nullptr || agenda_ == nullptr) return {};
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr) return {};
    const ZonesData& d = zones_->data();
    const std::int64_t today = world_.days_elapsed();
    // Someone of another house, not asked today, who would not surely say no:
    // the one whose house trusts you most.
    const std::vector<PersonId> houses = provisional_households(world_, agenda_->data().params, demography_, today);
    const PersonId own = id <= houses.size() ? houses[id - 1] : kNobody;
    std::vector<PersonId> asked;
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kErrandAnswer) asked.push_back(e.subject);
    }
    PersonId other = kNobody;
    std::int32_t best = -1;
    for (const PersonId p : world_.people().living()) {
        const Person& q = world_.people().all()[p - 1];
        const std::int64_t age = People::age_years(q, today);
        if (q.home != castro_ || p > houses.size() || houses[p - 1] == own || age < 16 || age > 55) continue;
        if (std::find(asked.begin(), asked.end(), p) != asked.end()) continue;
        if (zones_->foreseen_no(world_, p, errand, place) != zone_code::kOk) continue;
        const std::int32_t trust = assembly_ != nullptr ? assembly_->trust_of(p).value_or(50) : 50;
        if (trust > best) {
            best = trust;
            other = p;
        }
    }
    const ZonePlace* zp = d.place(place);
    const std::string place_word = zp != nullptr && !zp->words.empty() ? zp->words.front() : agenda_->data().places[place].id;
    std::string text = "\n      Dejarlo";
    if (other != kNobody) {
        text += " · Pedírselo a otra casa: «encargo " + std::to_string(other) + " " + d.errands[errand].id + " " + place_word +
                " " + std::to_string(days) + "» (" + plain_name(other) + ")";
    }
    const std::int32_t price = prestige_->command_price(world_, id, reason);
    if (price < 0) return other != kNobody ? text : std::string();  // a "no" that is not commanded (P651)
    if (c->rank < prestige_code::kListened) return text + " · Mandar: no, con «Te oyen» no te escuchan";
    const std::int32_t have = prestige_->available(world_, castro_);
    if (have < price) {
        return text + " · Mandar · " + std::to_string(price) + ": te falta prestigio (tienes " + std::to_string(have) + ")";
    }
    return text + " · Mandar · " + std::to_string(price) + ": «mandar " + std::to_string(id) +
           "» (mañana va porque lo mandas; su casa te escuchará menos)";
}

void TextGame::impose_hint(const AssemblyDecision& d, std::ostream& out) const {
    if (prestige_ == nullptr || assembly_ == nullptr) return;
    if (d.outcome != assembly_outcome::kPostponed && d.outcome != assembly_outcome::kDeclined) return;
    if (assembly_->imposable(world_, d.order) == nullptr) return;
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr || c->rank < prestige_code::kCommand) return;
    const std::int32_t price =
        prestige_->impose_price(AssemblySystem::against_share(d, assembly_->data().params.neutral_band));
    out << "  Con «Mandas» puedes imponerla: Imponer · " << price << " («imponer " << d.order
        << "»); las casas que votaron en contra te escucharán menos.\n";
}

void TextGame::command_order(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr) {
        out << "En esta partida no hay mando (prestigio y rangos).\n";
        return;
    }
    if (command == "mandar") {
        const std::vector<PersonId> who = words.empty() ? std::vector<PersonId>{} : find_people(words[0]);
        if (who.size() != 1) {
            out << "Di a quién mandas (nombre o número): «mandar <persona>» repite el último encargo que te rechazó.\n";
            return;
        }
        // The last "no" of that person to an errand, in the last week (the core looks there too).
        const std::int64_t today = world_.days_elapsed();
        const Event* last = nullptr;
        for (const Event& e : world_.events().between(today - 6, today)) {
            if (e.kind == event_kind::kErrandAnswer && e.subject == who[0] && (e.value & 0xFF) == zone_code::kNo) last = &e;
        }
        if (last == nullptr) {
            out << plain_name(who[0]) << " no te ha dicho que no a ningún encargo estos días: pídeselo con «encargo».\n";
            return;
        }
        const auto reason = static_cast<std::uint8_t>((last->value >> 8) & 0xFF);
        const std::int32_t price = prestige_->command_price(world_, who[0], reason);
        if (price < 0) {
            out << "Eso no se manda: «" << zone_reason_words(reason, world_.people().all()[who[0] - 1].sex == Sex::Female)
                << "».\n";
            return;
        }
        if (c->rank < prestige_code::kListened) {
            out << "Con «Te oyen» no puedes mandar: cuida a las casas para que te escuchen.\n";
            return;
        }
        OrderRequest r;
        r.kind = order_kind::kCommandErrand;
        r.target = who[0];
        r.params = {static_cast<std::int64_t>(last->object & 0xFF), static_cast<std::int64_t>((last->object >> 8) & 0xFF),
                    static_cast<std::int64_t>(last->object >> 16), 0};
        send_build(r, out);
        out << "Mañana irá porque lo mandas: " << price << " de prestigio (tienes " << prestige_->available(world_, castro_)
            << "), salvo que algo se lo impida (en cama, un niño de pecho).\n";
        return;
    }
    // imponer <n.º de orden>
    const std::optional<std::int64_t> number =
        words.empty() ? std::nullopt : std::optional<std::int64_t>(std::atoll(std::string(words[0]).c_str()));
    if (!number || *number <= 0) {
        out << "Di el número de la propuesta perdida («imponer <n.º>»; lo ves en «mis-ordenes»).\n";
        return;
    }
    const AssemblyDecision* d = assembly_ != nullptr ? assembly_->imposable(world_, static_cast<OrderId>(*number)) : nullptr;
    if (d == nullptr) {
        out << "Esa no se puede imponer: solo una propuesta que perdió en la asamblea de esta estación, y una vez.\n";
        return;
    }
    if (c->rank < prestige_code::kCommand) {
        out << "Solo con «Mandas» se impone una votación (ahora: «" << rank_words(c->rank) << "»).\n";
        return;
    }
    const std::int32_t price = prestige_->impose_price(AssemblySystem::against_share(*d, assembly_->data().params.neutral_band));
    if (prestige_->available(world_, castro_) < price) {
        out << "Imponer · " << price << ": te falta prestigio (tienes " << prestige_->available(world_, castro_) << ").\n";
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kImpose;
    r.target = static_cast<std::uint32_t>(*number);
    send_build(r, out);
}

}  // namespace galsim::text
