// The help and the debts between kin in the text (E2d of the economy, ADR 0079;
// economia.md §16.5): the lines of the events 90-94 in the report, and the
// command `deudas`. Words of the organizer (P1090: «deuda» and «plazo» are
// fine here, never in the mouth of the people). Always what was lent (grain,
// beans; Iria, §16.21), never interest.

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

// «grano», «habas» or the crop for the seed (a loan of the class it gave most of).
std::string_view lent_what(std::uint8_t food_class, bool seed) {
    using namespace food_code;
    if (seed) {
        switch (food_class) {
            case kSpelt: return "escanda";
            case kBarley: return "cebada";
            case kMillet: return "mijo";
            case kFoxtail: return "panizo";
            case kBean: return "habas";
            default: break;
        }
    }
    return food_class == kBean ? "habas" : "grano";
}

// «la primavera», «el invierno»…
std::string season_with_article(std::int32_t start_year, std::int64_t day) {
    const Season s = season_of(date_from_days(start_year, day).day_of_year);
    return std::string(s == Season::Spring ? "la " : "el ") + season_name_es(s);
}

// The kin of b to a in one word (male/female), for «(Burnus es primo de Boutius)».
std::string_view kin_of(const Kinship& k, bool female) {
    if (k.up_a == 1 && k.up_b == 0) return female ? "madre" : "padre";
    if (k.up_a == 0 && k.up_b == 1) return female ? "hija" : "hijo";
    if (k.up_a == 2 && k.up_b == 0) return female ? "abuela" : "abuelo";
    if (k.up_a == 0 && k.up_b == 2) return female ? "nieta" : "nieto";
    if (k.up_a == 2 && k.up_b == 1) return female ? "tía" : "tío";
    if (k.up_a == 1 && k.up_b == 2) return female ? "sobrina" : "sobrino";
    if (k.up_a == 2 && k.up_b == 2) return female ? "prima" : "primo";
    return {};
}

// «La casa…» at the start of a line.
std::string capital(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}

}  // namespace

// The heads of the two houses and how they are kin: « (son hermanos)», « (Burnus
// es primo de Boutius)», or nothing (consuegros, a repaid loan: no word yet).
std::string TextGame::debt_kin_words(PersonId giver_head, PersonId taker_head) const {
    if (giver_head == kNobody || taker_head == kNobody || giver_head == taker_head) return {};
    const std::span<const Person> all = world_.people().all();
    // The heads first, then their partners (the bond of the assembly, related_houses).
    const auto pair_of = [&](PersonId head) {
        return std::array<PersonId, 2>{head, demography_ != nullptr ? demography_->partner_of(head) : kNobody};
    };
    for (const PersonId a : pair_of(giver_head)) {
        for (const PersonId b : pair_of(taker_head)) {
            if (a == kNobody || b == kNobody || a == b) continue;
            const std::optional<Kinship> k = kinship(world_.people(), a, b, 3);
            if (!k) continue;
            if (k->up_a == 1 && k->up_b == 1 && a == giver_head && b == taker_head) {
                const bool both_f = all[a - 1].sex == Sex::Female && all[b - 1].sex == Sex::Female;
                return both_f ? " (son hermanas)" : " (son hermanos)";
            }
            const std::string_view word = k->up_a == 1 && k->up_b == 1 ? (all[b - 1].sex == Sex::Female ? "hermana" : "hermano")
                                                                        : kin_of(*k, all[b - 1].sex == Sex::Female);
            if (word.empty()) continue;
            // [→ IRIA] through a partner: «Dovaecia, la mujer de Reburrus, es hermana de Caturo».
            const auto who = [&](PersonId x, PersonId head) {
                if (x == head) return plain_name(x);
                return plain_name(x) + (all[x - 1].sex == Sex::Female ? ", la mujer de " : ", el marido de ") + plain_name(head);
            };
            return " (" + who(b, taker_head) + (b == taker_head ? "" : ",") + " es " + std::string(word) + " de " + who(a, giver_head) + ")";
        }
    }
    return {};
}

// The line of the report of an event 90-94, or empty (no line: a refusal that
// was not the last, a part paid back, a debt whose house is gone).
std::string TextGame::debt_event_line(const Event& e) const {
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](std::uint32_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    const auto casa = [&](std::uint32_t id) { return "la casa de " + plain_name(house_head(id)); };
    const auto de_la = [&](std::uint32_t id) { return "la de " + plain_name(house_head(id)); };
    const std::int64_t kcal = loan_value::kcal_of(e.value);
    const std::int32_t start_year = world_.config().start_year;
    // The loan of a repayment or an overdue debt: the last 90 from the one to the other before it.
    const auto loan_day = [&](std::uint32_t lender, std::uint32_t borrower) -> std::optional<std::int64_t> {
        const std::span<const Event> log = world_.events().between(0, e.day);
        for (auto it = log.rbegin(); it != log.rend(); ++it) {
            if (it->kind == event_kind::kLoan && it->subject == lender && it->object == borrower) return it->day;
        }
        return std::nullopt;
    };
    switch (e.kind) {
        case event_kind::kLoan: {
            if (!ours(e.subject) || !ours(e.object)) return {};
            const std::uint8_t cls = loan_value::field(e.value, 0);
            const std::uint8_t cause = loan_value::field(e.value, 2);
            const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(cls, kcal) : kcal / 3380;
            const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
            const std::string kin = debt_kin_words(house_head(e.subject), house_head(e.object));
            if (cause == loan_value::kNoReturn) {
                // [→ IRIA] P1074: without debt.
                return capital(casa(e.subject)) + " da " + amount + " de " + std::string(lent_what(cls, false)) + " a " +
                       casa(e.object) + kin + ", donde no queda quien trabaje.";
            }
            if (cause == loan_value::kSeed) {
                // [→ IRIA] P1067: the seed of a crop.
                return capital(casa(e.subject)) + " presta " + amount + " de " + std::string(lent_what(cls, true)) + " a " +
                       casa(e.object) + kin + " para la siembra.";
            }
            return capital(casa(e.subject)) + " presta " + amount + " de " + std::string(lent_what(cls, false)) + " a " +
                   casa(e.object) + kin + ".";
        }
        case event_kind::kLoanRefused:
            // Only «nobody gave» (subject 0, once per streak; P1251): «no le sobra» and «dijo que no» alike.
            if (e.subject != 0 || !ours(e.object)) return {};
            return capital(casa(e.object)) + " pidió grano a sus parientes y nadie le dio.";
        case event_kind::kRepaid: {
            if ((loan_value::field(e.value, 0) & loan_value::kAll) == 0 || !ours(e.subject) || !ours(e.object)) return {};
            // Several debts paid off the same day between the two: one line, without the season.
            std::int32_t same_day = 0;
            for (const Event& o : world_.events().between(e.day, e.day)) {
                same_day += o.kind == event_kind::kRepaid && o.subject == e.subject && o.object == e.object &&
                                    (loan_value::field(o.value, 0) & loan_value::kAll) != 0
                                ? 1
                                : 0;
            }
            if (same_day > 1) return capital(casa(e.subject)) + " devuelve a " + de_la(e.object) + " lo que le había prestado.";
            const std::optional<std::int64_t> day = loan_day(e.object, e.subject);
            return capital(casa(e.subject)) + " devuelve a " + de_la(e.object) + " lo que le prestó" +
                   (day ? " en " + std::string(season_name_es(season_of(date_from_days(start_year, *day).day_of_year))) : std::string()) + ".";
        }
        case event_kind::kDebtOverdue: {
            if (!ours(e.subject) || !ours(e.object)) return {};
            const std::optional<std::int64_t> day = loan_day(e.object, e.subject);
            const std::string what = day ? "lo de " + season_with_article(start_year, *day) + (season_of(date_from_days(start_year, *day).day_of_year) == Season::Spring ? " pasada" : " pasado")
                                         : std::string("lo que le prestó");
            return capital(casa(e.subject)) + " no ha devuelto a " + de_la(e.object) + " " + what + ", y tenía con qué.";
        }
        case event_kind::kDebtForgiven: {
            const std::uint8_t why = loan_value::field(e.value, 0);
            if (!ours(e.subject) || !ours(e.object)) {
                // No line when the house owed is gone (kNoHeir) or neither is of the castro.
                if (why != loan_value::kNobodyLeft || !ours(e.subject)) return {};
            }
            switch (why) {
                case loan_value::kCouldNot:
                    return capital(casa(e.subject)) + " le perdona a " + de_la(e.object) + " lo que le debe: no tienen con qué.";
                case loan_value::kNobodyLeft:
                    return capital(casa(e.subject)) + " deja lo que le debía la casa de " + plain_name(e.object) +
                           ": no queda nadie de ella en el castro.";
                case loan_value::kForgiven:  // [→ IRIA] Una vida, 906
                    return capital(casa(e.subject)) + " le perdona a " + de_la(e.object) + " lo que le debe.";
                case loan_value::kAskedForgive:
                    return capital(casa(e.subject)) + " le perdona a " + de_la(e.object) + " lo que le debe, porque se lo pediste.";
                default: return {};
            }
        }
        default: return {};
    }
}

// `deudas`: the debts alive in the castro, one a line, with who, how much, since
// when and whether overdue; with --pruebas, the exact kcal, grade, cause and «pudo».
void TextGame::show_debts(std::ostream& out) const {
    if (food_ == nullptr) {
        out << "No hay comida en esta partida.\n";
        return;
    }
    const std::span<const Person> all = world_.people().all();
    const std::int32_t start_year = world_.config().start_year;
    const auto alive_member = [&](std::span<const PersonId> members) -> PersonId {
        for (const PersonId id : members) {
            if (id >= 1 && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == castro_) return id;
        }
        return kNobody;
    };
    std::int32_t shown = 0;
    for (const Debt& d : food_->debts()) {
        if (d.settlement != castro_) continue;
        const PersonId owes = alive_member(d.borrower);
        const PersonId owed = alive_member(d.lender);
        if (owes == kNobody || owed == kNobody) continue;
        const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(d.food_class, d.left) : d.left / 3380;
        const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
        const Season s = season_of(date_from_days(start_year, d.day).day_of_year);
        const std::int64_t years = (world_.days_elapsed() - d.day) / kDaysPerYear;
        out << "  La casa de " << plain_name(house_head(owes)) << " debe a la de " << plain_name(house_head(owed)) << " " << amount
            << " de " << lent_what(d.food_class, false) << ", desde " << (s == Season::Spring ? "la " : "el ") << season_name_es(s)
            << (years >= 1 ? (s == Season::Spring ? " pasada" : " pasado") : "") << (d.overdue ? "; vencida, y tenía con qué" : "") << ".";
        if (options_.details) {
            out << " [" << d.left << " de " << d.given << " kcal, grado " << int{d.grade} << ", día " << d.day
                << (d.could ? ", pudo" : "") << "]";
        }
        out << "\n";
        ++shown;
    }
    if (shown == 0) out << "Ninguna casa del castro debe nada a otra.\n";
}

}  // namespace galsim::text
