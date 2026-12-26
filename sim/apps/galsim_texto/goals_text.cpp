// The goals of the year and the concord in the text prototype (calidad 0082
// e, §16.2: P1304, P1305, P1349, P1350): the two lines under the prestige in
// the header, the question of the spring assembly, the order «meta» and the
// lines of the parte. Every number is the core's (PrestigeSystem::concord,
// goal_progress): the text only writes it.

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

// «1 de noviembre»: as the rest of the parte writes a day (herd_text.cpp).
std::string day_words(std::int32_t start_year, std::int64_t day) {
    constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                         "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
    const std::int32_t doy = date_from_days(start_year, day).day_of_year;
    return std::to_string(day_of_month(doy)) + " de " + kMonths[month_of(doy)];
}

// Iria's scale (calidad-0082.md §13.4), as `oficios` says it.
std::string level_word(std::int64_t level) {
    if (level <= 0) return "no sabe";
    if (level <= 2) return "empieza";
    if (level <= 4) return "se defiende";
    if (level <= 6) return "se va soltando";
    if (level == 7) return "sabe hacerlo";
    return "de lo mejor del castro";
}

bool is_none(std::string_view word) {
    std::string w(word);
    for (char& ch : w) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return w == "ninguna" || w == "ninguno";
}

}  // namespace

std::string goal_name(std::uint8_t goal) {
    switch (goal) {
        case goal_code::kRoof: return "techo para todas las casas";
        case goal_code::kHarvest: return "llegar a la siega";
        case goal_code::kWood: return "leña para el invierno";
        case goal_code::kPeace: return "paz entre las casas";
        case goal_code::kBadYear: return "apartar para un año malo";
        case goal_code::kHerd: return "más ganado";
        case goal_code::kKnow: return "que alguien joven aprenda a curar o a construir";
        default: return "ninguna";
    }
}

// P1539: the houses living in their own hut not finished yet (habitable: under a roof).
std::int64_t TextGame::roof_unfinished() const {
    if (construction_ == nullptr || agenda_ == nullptr) return 0;
    std::vector<PersonId> counted;
    for (const PersonId id : world_.people().living()) {
        if (world_.people().all()[id - 1].home != castro_) continue;
        const ConstructionSystem::PersonState* s = construction_->person(id);
        if (s == nullptr || s->housing != build_code::kOwnHabitable) continue;
        const PersonId house = agenda_->household_of(id);
        if (std::find(counted.begin(), counted.end(), house) == counted.end()) counted.push_back(house);
    }
    return static_cast<std::int64_t>(counted.size());
}

// What the goal asks, with its number today: «64 de 120 días».
std::string TextGame::goal_measure(const GoalProgress& g) const {
    const PrestigeParams& p = prestige_->data().params;
    const auto n = [](std::int64_t v) { return std::to_string(v); };
    switch (g.goal) {
        case goal_code::kRoof: {
            // P1539 (Iria, §17.15 4): «bajo techo» is habitable; those still to finish, beside it.
            const std::int64_t unfinished = roof_unfinished();
            return n(g.now) + " de " + n(g.target) + (g.target == 1 ? " casa" : " casas") + " bajo techo" +
                   (unfinished > 0 ? " (" + n(unfinished) + " sin acabar)" : std::string());
        }
        case goal_code::kHarvest:
            return g.now == 0 ? std::string("hoy ninguna casa por debajo de lo justo")
                              : "hoy " + n(g.now) + (g.now == 1 ? " casa" : " casas") + " por debajo de lo justo";
        case goal_code::kWood: return n(g.now) + " de " + n(g.target) + " días de leña";
        case goal_code::kPeace:
            // Iria's words (P718): no «pleito» on screen; two houses «andan a malas».
            return g.now == 0 ? std::string("hoy, ninguna cuenta pendiente entre casas ni nadie que hable de irse")
                              : "hoy, " + n(g.now) + (g.now == 1 ? " cuenta pendiente entre casas o aviso de irse"
                                                                 : " cuentas pendientes entre casas o avisos de irse");
        case goal_code::kBadYear: return n(g.now) + " de " + n(g.target) + " días apartados";
        case goal_code::kHerd:
            // P1544: the % compares heads a mouth after the slaughter with last autumn's; before this
            // year's slaughter the spring births are in it and it looks met: the target only.
            if (food_ != nullptr && world_.date().day_of_year < food_->data().params.day_selection) {
                return "se cuenta tras la matanza (la meta: +" + n(g.target) + " % de cabezas por boca sobre el otoño pasado)";  // [→ IRIA]
            }
            return (g.now >= 0 ? "+" : "−") + n(g.now < 0 ? -g.now : g.now) + " % de cabezas por boca sobre el otoño pasado (cuenta tras la matanza; la meta: +" +
                   n(g.target) + " %)";
        case goal_code::kKnow:
            return "lo mejor entre los de " + n(p.goal_skill_age_min) + " a " + n(p.goal_skill_age_max) + " años: «" +
                   level_word(g.now) + "», de «" + level_word(g.target) + "»";
        default: return {};
    }
}

std::string TextGame::goal_deadline_words(const GoalProgress& g) const {
    if (g.deadline < 0) return {};
    if (g.goal == goal_code::kPeace || g.goal == goal_code::kKnow) return "hasta la asamblea de primavera";
    if (g.goal == goal_code::kBadYear || g.goal == goal_code::kHerd) return "al cerrar el otoño";
    return "hasta el " + day_words(world_.config().start_year, g.deadline);
}

// The header's two lines (P1349, P1350).
std::string TextGame::concord_bar() const {
    if (prestige_ == nullptr || prestige_->castro(castro_) == nullptr) return {};
    const Concord k = prestige_->concord(world_, castro_);
    std::string line = "Concordia: " + concord_words(k);
    if (options_.details) line += " [" + std::to_string(k.points) + " puntos]";
    return line;
}

std::string TextGame::concord_words(const Concord& k, std::int64_t day) const {
    const char* level = k.level == concord_code::kBad ? "mala" : k.level == concord_code::kTense ? "tensa" : "buena";
    std::vector<std::string> causes;
    for (std::size_t i = 0; i < k.causes.size() && causes.size() < 2 && k.level != concord_code::kGood; ++i) {
        causes.push_back(concord_cause_words(k.causes[i].kind, k.causes[i].a, k.causes[i].b, day));
    }
    std::string text = level;
    if (!causes.empty()) {
        text += " (";
        for (std::size_t i = 0; i < causes.size(); ++i) text += (i == 0 ? "" : " · ") + causes[i];
        text += ")";
    }
    return text;
}

std::string TextGame::concord_cause_words(std::uint8_t kind, PersonId a, PersonId b, std::int64_t day) const {
    // N1 (Iria, 26-12): the incise closed with a comma in the middle of the sentence (tidy_commas drops it at the end).
    const auto house = [&](PersonId id) { return head_name_mid(house_head(id)); };
    const auto words = [&]() -> std::string {
    switch (kind) {
        case concord_code::kDispute: return "los de " + house(a) + " y los de " + house(b) + " andan a malas";
        case concord_code::kLeaving: return "los de " + house(a) + " hablan de irse";
        case concord_code::kDebt:
            return b == kNobody ? "la casa de " + house(a) + " no devuelve lo que le dieron de lo apartado"
                                : "la casa de " + house(a) + " no devuelve lo que le prestaron los de " + house(b);
        case concord_code::kUnevenHunger: {
            // P1535 (Iria, calidad-0082 §17.15 1): the state of the larder and rule 2.
            const LarderHouse* low = nullptr;
            if (day >= 0 && day != world_.days_elapsed()) {
                return "los de " + house(a) + " andan cortos de comida y los de " + house(b) + " tienen de sobra";  // a past day ([→ IRIA])
            }
            if (larder_ != nullptr && larder_->enabled_for(castro_)) {
                for (const LarderHouse& h : larder_->houses(castro_)) {
                    if (std::find(h.members.begin(), h.members.end(), a) != h.members.end()) low = &h;
                }
            }
            if (low != nullptr && !low->reaches_harvest()) {
                return "a los de " + house(a) + " no les llega hasta " + harvest_words(world_.days_elapsed()) + " y los de " + house(b) +
                       " tienen de sobra";
            }
            const bool scarce = low != nullptr && low->state[larder_code::kFood] == larder_code::kScarce;
            return "los de " + house(a) + (scarce ? " van en escasez" : " van justos por ahora") + " y los de " + house(b) + " tienen de sobra";
        }
        case concord_code::kLowTrust: return "las casas se fían poco de ti (confianza " + std::to_string(a) + ")";
        default: return {};
    }
    };
    return tidy_commas(words());
}

std::string TextGame::goal_bar() const {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr || c->offer_day < 0) return {};
    if (c->goal == goal_code::kUnchosen && world_.days_elapsed() + 1 > c->choose_until) return {};  // not chosen in time
    if (c->goal == goal_code::kUnchosen) {
        return "Meta del año: sin elegir (la asamblea de primavera ofrece " + std::to_string(std::count_if(c->offer.begin(), c->offer.end(), [](std::uint8_t g) {
                   return g != goal_code::kNone;
               })) + "; «meta» las enseña)";
    }
    if (c->goal >= goal_code::kGoals) return {};
    if (c->goal_done == goal_code::kMet) return "Meta del año: " + goal_name(c->goal) + " · cumplida";
    if (c->goal_done == goal_code::kExpired) return "Meta del año: " + goal_name(c->goal) + " · no se cumplió";
    const GoalProgress g = prestige_->goal_progress(world_, castro_, c->goal);
    return "Meta del año: " + goal_name(c->goal) + " · " + goal_measure(g) + ", " + goal_deadline_words(g);
}

// The question of the spring assembly (P1349): three goals and «ninguna».
void TextGame::show_goal_offer(std::ostream& out) const {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr || c->goal != goal_code::kUnchosen || world_.days_elapsed() + 1 > c->choose_until) return;
    const PrestigeParams& p = prestige_->data().params;
    out << "  META DEL AÑO · elige una, o ninguna (cumplida: +" << p.goal_prestige << " de prestigio y +" << p.goal_trust
        << " de confianza en cada casa, por encima de lo que llega solo):\n";
    std::size_t n = 0;
    for (const std::uint8_t goal : c->offer) {
        if (goal == goal_code::kNone) continue;
        const GoalProgress g = prestige_->goal_progress(world_, castro_, goal);
        out << "      " << ++n << ") " << goal_name(goal) << " · " << goal_measure(g) << ", " << goal_deadline_words(g) << "\n";
    }
    out << "      ninguna) sin meta este año\n";
    out << "  Escribe «meta <n.º>» o «meta ninguna» (hasta el "
        << day_words(world_.config().start_year, c->choose_until) << ").\n";
}

void TextGame::goal_command(std::span<const std::string_view> words, std::ostream& out) {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr) {
        out << "En esta partida no hay mando (prestigio y metas).\n";
        return;
    }
    if (words.empty()) {
        if (c->goal == goal_code::kUnchosen && world_.days_elapsed() + 1 <= c->choose_until) {
            out << "Ofrecidas este año:\n";
            show_goal_offer(out);
        } else if (const std::string bar = goal_bar(); !bar.empty()) {
            out << bar << "\n";
        } else {
            out << "Este año no hay meta; la asamblea de primavera ofrecerá otras.\n";
        }
        return;
    }
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.kind == order_kind::kChooseGoal) {
            out << "Ya has elegido la meta del año: se resuelve mañana.\n";
            return;
        }
    }
    std::uint8_t goal = goal_code::kNone;
    if (!is_none(words[0])) {
        const std::string w(words[0]);
        const bool digits = !w.empty() && std::all_of(w.begin(), w.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        std::size_t index = digits && w.size() < 3 ? static_cast<std::size_t>(std::stoi(w)) : 0;
        std::size_t n = 0;
        goal = goal_code::kUnchosen;
        for (const std::uint8_t g : c->offer) {
            if (g != goal_code::kNone && ++n == index) goal = g;
        }
        if (goal == goal_code::kUnchosen) {
            out << "Di el número de una de las metas ofrecidas («meta» las enseña) o «meta ninguna».\n";
            return;
        }
    }
    if (prestige_->goal_reason(castro_, goal, tomorrow) != order_reason::kNone) {
        out << (c->goal == goal_code::kUnchosen ? "Ya no se puede elegir: la meta se elige de la asamblea de primavera a la siguiente.\n"
                                                : "La meta de este año ya está elegida.\n");
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kChooseGoal;
    r.target = castro_;
    r.params[0] = goal;
    send_build(r, out, goal == goal_code::kNone ? std::string("ninguna meta este año") : "meta del año: " + goal_name(goal));
}

std::string TextGame::goal_event_line(const Event& e) const {
    if (prestige_ == nullptr || static_cast<SettlementId>(e.subject) != castro_) return {};
    const auto goal = static_cast<std::uint8_t>(e.object);
    const PrestigeParams& p = prestige_->data().params;
    GoalProgress g;
    g.goal = goal;
    g.now = goal_value::progress_of(e.value);
    g.target = goal_value::target_of(e.value);
    switch (goal_value::outcome_of(e.value)) {
        case goal_code::kChosen:
            return goal == goal_code::kNone ? "este año no hay meta." : "la meta del año es " + goal_name(goal) + ".";
        case goal_code::kMet:
            return "meta del año cumplida: " + goal_name(goal) + ". +" + std::to_string(p.goal_prestige) + " de prestigio y +" +
                   std::to_string(p.goal_trust) + " de confianza en cada casa.";
        case goal_code::kExpired:
            return "la meta del año no se cumplió: " + goal_name(goal) +
                   (goal == goal_code::kHerd ? std::string() : " (" + goal_measure(g) + ")") + ".";
        default: return {};
    }
}

std::string TextGame::concord_event_line(const Event& e) const {
    if (prestige_ == nullptr || static_cast<SettlementId>(e.subject) != castro_) return {};
    // The level and the cause that weighs most (PrestigeSystem::look_concord).
    Concord k;
    k.level = static_cast<std::uint8_t>(e.object);
    const auto kind = static_cast<std::uint8_t>(e.value & 0xFF);
    if (kind != 0) {
        k.causes.push_back({kind, 0, static_cast<PersonId>((e.value >> 8) & 0xFFFFFF), static_cast<PersonId>((e.value >> 32) & 0xFFFFFF)});
    }
    return "la concordia del castro empeora: " + concord_words(k, e.day) + ".";
}

}  // namespace galsim::text
