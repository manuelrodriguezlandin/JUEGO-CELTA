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
#include "galsim/assembly.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/talk.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

std::string lower_ascii(std::string_view text) {
    std::string out(text);
    for (char& c : out) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return out;
}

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

// «desde el verano», «desde el verano pasado» (the season came back: the same
// season and more than 92 days, or 183 days or more), «desde la primavera de
// hace dos años» (two years or more). Iria, E2d-1.
std::string since_words(std::int32_t start_year, std::int64_t day, std::int64_t today) {
    const Season s = season_of(date_from_days(start_year, day).day_of_year);
    const Season now = season_of(date_from_days(start_year, today).day_of_year);
    const std::int64_t days = today - day;
    const bool spring = s == Season::Spring;
    std::string out = std::string("desde ") + (spring ? "la " : "el ") + season_name_es(s);
    const std::int64_t years = days / kDaysPerYear;
    if (years >= 2) {
        static constexpr const char* kNumber[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve"};
        return out + " de hace " + (years < 10 ? std::string(kNumber[years]) : std::to_string(years)) + " años";
    }
    if ((s == now && days > 92) || days >= 183) out += spring ? " pasada" : " pasado";
    return out;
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

void replace_in(std::string& text, std::string_view from, std::string_view to) {
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
}


// The crop typed by its name («escanda», «cebada», «mijo», «panizo», «habas»), or kCrops.
std::size_t crop_named(std::string_view word) {
    using namespace food_code;
    if (word == "escanda") return kSpelt;
    if (word == "cebada") return kBarley;
    if (word == "mijo") return kMillet;
    if (word == "panizo") return kFoxtail;
    if (word == "habas" || word == "haba") return kBean;
    return kCrops;
}

// «La casa…» at the start of a line.
std::string capital(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}

}  // namespace

// The measures of the guide §4.2 (Iria, economia.md §17.13, confirmed for the E3c table on 26-12):
// below 3 kg «un poco»; 3-7 «medio cesto»; by half cestos of 10 kg up to 22 («un cesto», «cesto y
// medio», «dos cestos»); by half cargas of 30 kg up to 52 («una carga», «carga y media»); then whole
// cargas («dos cargas», «tres cargas»…). One definition for the loans (E2d) and the table (E3c).
std::string measure_words(std::int64_t kg) {
    if (kg < 3) return "un poco";
    if (kg < 8) return "medio cesto";
    if (kg < 13) return "un cesto";
    if (kg < 18) return "cesto y medio";
    if (kg < 23) return "dos cestos";
    if (kg < 38) return "una carga";
    if (kg < 53) return "carga y media";
    if (kg >= 285) return "más de nueve cargas";  // Iria, 26-12
    static constexpr const char* kNumber[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve"};
    const std::int64_t loads = std::min<std::int64_t>((kg + 15) / 30, 9);
    return std::string(kNumber[std::max<std::int64_t>(loads, 2)]) + " cargas";
}

// The heads of the two houses and how they are kin: « (son hermanos)», « (Burnus
// es primo de Boutius)», or nothing (consuegros, a repaid loan: no word yet).
std::string TextGame::debt_kin_words(PersonId giver_head, PersonId taker_head) const {
    if (giver_head == kNobody || taker_head == kNobody || giver_head == taker_head) return {};
    const std::span<const Person> all = world_.people().all();
    // The heads first, then their partners (the bond of the assembly, related_houses).
    const auto pair_of = [&](PersonId head) {
        return std::array<PersonId, 2>{head, demography_ != nullptr ? demography_->partner_of(head) : kNobody};
    };
    // Iria (E2d-1): the pair with the fewest generations between them, not the first found.
    PersonId best_a = kNobody;
    PersonId best_b = kNobody;
    std::optional<Kinship> best;
    for (const PersonId a : pair_of(giver_head)) {
        for (const PersonId b : pair_of(taker_head)) {
            if (a == kNobody || b == kNobody || a == b) continue;
            const std::optional<Kinship> k = kinship(world_.people(), a, b, 3);
            if (!k) continue;
            const bool worded = (k->up_a == 1 && k->up_b == 1) || !kin_of(*k, false).empty();
            if (!worded) continue;
            if (!best || k->up_a + k->up_b < best->up_a + best->up_b) {
                best = k;
                best_a = a;
                best_b = b;
            }
        }
    }
    if (!best) return {};
    const PersonId a = best_a;
    const PersonId b = best_b;
    const Kinship* k = &*best;
    if (k->up_a == 1 && k->up_b == 1 && a == giver_head && b == taker_head) {
        const bool both_f = all[a - 1].sex == Sex::Female && all[b - 1].sex == Sex::Female;
        return both_f ? " (son hermanas)" : " (son hermanos)";
    }
    const std::string_view word = k->up_a == 1 && k->up_b == 1 ? (all[b - 1].sex == Sex::Female ? "hermana" : "hermano")
                                                                : kin_of(*k, all[b - 1].sex == Sex::Female);
    // Through a partner (Iria, E2d-1): «Dovaecia, la mujer de Reburrus, es hermana de Caturo».
    const auto who = [&](PersonId x, PersonId head) {
        if (x == head) return plain_name(x);
        return plain_name(x) + (all[x - 1].sex == Sex::Female ? ", la mujer de " : ", el marido de ") + plain_name(head);
    };
    return " (" + who(b, taker_head) + (b == taker_head ? "" : ",") + " es " + std::string(word) + " de " + who(a, giver_head) + ")";
}

std::string TextGame::head_name(PersonId head) const {
    const std::string name = plain_name(head);
    const std::span<const Person> all = world_.people().all();
    if (head == kNobody || head > all.size() || food_ == nullptr || assembly_ == nullptr) return name;
    const std::int64_t today = world_.days_elapsed();
    std::vector<PersonId> twins;  // the other heads of the castro named alike
    for (const HouseFood& h : food_->houses(world_, all[head - 1].home)) {
        const PersonId other = assembly_->head_of(world_, h.members, today);
        if (other != kNobody && other != head && plain_name(other) == name) twins.push_back(other);
    }
    if (twins.empty()) return name;
    const Person& p = all[head - 1];
    const std::string el = p.sex == Sex::Female ? ", la de " : ", el de ";
    const auto unique_parent = [&](PersonId Person::*parent) {
        const PersonId mine = p.*parent;
        if (mine == kNobody) return false;
        return std::none_of(twins.begin(), twins.end(), [&](PersonId t) {
            const PersonId theirs = all[t - 1].*parent;
            return theirs == mine || (theirs != kNobody && plain_name(theirs) == plain_name(mine));
        });
    };
    if (unique_parent(&Person::father)) return name + el + plain_name(p.father);
    if (unique_parent(&Person::mother)) return name + el + plain_name(p.mother);
    // [→ IRIA] the site of the house is not known to the text yet: the age.
    const bool eldest = std::all_of(twins.begin(), twins.end(), [&](PersonId t) { return p.birth_day <= all[t - 1].birth_day; });
    const bool youngest = std::all_of(twins.begin(), twins.end(), [&](PersonId t) { return p.birth_day >= all[t - 1].birth_day; });
    if (eldest) return name + (p.sex == Sex::Female ? ", la mayor" : ", el mayor");
    if (youngest) return name + (p.sex == Sex::Female ? ", la más joven" : ", el más joven");
    return name;
}

std::string TextGame::head_name_mid(PersonId head) const {
    std::string name = head_name(head);
    if (name.find(", ") != std::string::npos) name += ",";
    return name;
}

std::string TextGame::house_list(std::span<const std::string> names, bool de) {
    std::vector<std::string> plain;
    std::vector<std::string> incised;
    for (const std::string& n : names) (n.find(", ") != std::string::npos ? incised : plain).push_back(n);
    std::string out;
    for (std::size_t k = 0; k < plain.size(); ++k) {
        out += (k == 0 ? "" : k + 1 == plain.size() && incised.empty() ? " y " : ", ") + plain[k];
    }
    const std::string d = de ? "de " : "";
    for (std::size_t k = 0; k < incised.size(); ++k) {
        const bool first = out.empty();
        const bool last = k + 1 == incised.size();
        if (incised.size() == 1) out += (first ? "" : " y " + d) + incised[k];
        else out += (first ? "" : last ? "; y " + d : "; " + d) + incised[k];
    }
    return out;
}

bool TextGame::head_name_matches(PersonId head, std::string_view typed) const {
    const auto norm = [](std::string_view s) {
        std::string out;
        for (const char c : s) {
            if (c == ',') continue;
            if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
            out.push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c);
        }
        while (!out.empty() && out.back() == ' ') out.pop_back();
        return out;
    };
    return norm(head_name(head)) == norm(typed);
}

// The line of the report of an event 90-94, or empty (no line: a refusal that
// was not the last, a part paid back, a debt whose house is gone).
std::string TextGame::debt_event_line(const Event& e) const { return tidy_commas(debt_event_text(e)); }

std::string TextGame::debt_event_text(const Event& e) const {
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](std::uint32_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    const auto casa = [&](std::uint32_t id) { return "la casa de " + head_name_mid(house_head(id)); };
    const auto de_la = [&](std::uint32_t id) { return "la de " + head_name_mid(house_head(id)); };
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
            if (e.subject == 0 && ours(e.object) && loan_value::field(e.value, 2) == loan_value::kReserve) {
                // 901 (reviewed by Iria, 22-12).
                const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(loan_value::field(e.value, 0), kcal) : kcal / 3380;
                const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
                return "Se abre lo apartado de las casas para " + casa(e.object) + ": " + amount + " de grano, porque lo mandaste.";
            }
            if (!ours(e.subject) || !ours(e.object)) return {};
            if (loan_value::field(e.value, 2) == loan_value::kOrderedSeed) {
                // P1538 (Iria, calidad-0082 §17.15 3): the seed lent by your errand, always said (however small).
                return capital(casa(e.subject)) + " presta simiente de " + std::string(lent_what(loan_value::field(e.value, 0), true)) + " a " +
                       de_la(e.object) + ": la devolverá de la siega.";
            }
            if (small_loan(e)) {
                // P1278: only the first small one of the month between the two; the rest at the month's end.
                const Date date = date_from_days(start_year, e.day);
                const std::int64_t month_start = e.day - (day_of_month(date.day_of_year) - 1);
                for (const Event& o : world_.events().between(month_start, e.day)) {
                    if (&o == &e) break;
                    if (o.kind == event_kind::kLoan && o.subject == e.subject && o.object == e.object && small_loan(o)) return {};
                }
            }
            const std::uint8_t cls = loan_value::field(e.value, 0);
            const std::uint8_t cause = loan_value::field(e.value, 2);
            const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(cls, kcal) : kcal / 3380;
            const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
            const std::string kin = debt_kin_words(house_head(e.subject), house_head(e.object));
            if (cause == loan_value::kNoReturn) {
                // P1074: without debt (Iria, E2d-1).
                return capital(casa(e.subject)) + " da " + amount + " de " + std::string(lent_what(cls, false)) + " a " +
                       casa(e.object) + kin + ", donde no hay quien pueda trabajar.";
            }
            if (cause == loan_value::kSeed) {
                // [→ IRIA] P1067: the seed of a crop.
                return capital(casa(e.subject)) + " presta " + amount + " de " + std::string(lent_what(cls, true)) + " a " +
                       casa(e.object) + kin + " para la siembra.";
            }
            return capital(casa(e.subject)) + " presta " + amount + " de " + std::string(lent_what(cls, false)) + " a " +
                   casa(e.object) + kin + (cause == loan_value::kOrdered ? ", porque se lo pediste." : ".");
        }
        case event_kind::kLoanRefused:
            // E2d: the «no» to your errands ([→ IRIA]).
            if (e.subject != 0 && loan_value::field(e.value, 0) == loan_value::kErrandNo && ours(e.subject)) {
                return capital(casa(e.subject)) + " no quiere prestar a " + de_la(e.object) + ", aunque se lo pediste.";
            }
            if (e.subject != 0 && loan_value::field(e.value, 0) == loan_value::kWontForgive && ours(e.subject)) {
                return capital(casa(e.subject)) + " no quiere perdonar lo que le debe " + de_la(e.object) + ", aunque se lo pediste.";
            }
            // Only «nobody gave» (subject 0, once per streak; P1251): «no le sobra» and «dijo que no» alike.
            if (e.subject != 0 || !ours(e.object)) return {};
            return capital(casa(e.object)) + " pidió grano a sus parientes y nadie le dio.";
        case event_kind::kRepaid: {
            if ((loan_value::field(e.value, 0) & loan_value::kAll) != 0 && e.object == 0 && ours(e.subject)) {
                return capital(casa(e.subject)) + " devuelve a lo apartado lo que se le dio.";  // 901 (reviewed by Iria, 22-12)
            }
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
            if (e.object == 0 && ours(e.subject)) {
                return capital(casa(e.subject)) + " no ha devuelto a lo apartado lo que se le dio, y tenía con qué.";  // 901 (reviewed by Iria, 22-12)
            }
            if (!ours(e.subject) || !ours(e.object)) return {};
            const std::optional<std::int64_t> day = loan_day(e.object, e.subject);
            const std::string what = day ? "lo de " + season_with_article(start_year, *day) + (season_of(date_from_days(start_year, *day).day_of_year) == Season::Spring ? " pasada" : " pasado")
                                         : std::string("lo que le prestó");
            // Decision 0105 75 a (P1903, → Iria): without a bond the debt is claimed, could it pay or not.
            bool no_bond = false;
            for (const Debt& d : food_->debts()) {
                const auto has = [](const std::vector<PersonId>& m, std::uint32_t id) { return std::find(m.begin(), m.end(), static_cast<PersonId>(id)) != m.end(); };
                if (d.overdue && d.grade == 3 && has(d.borrower, e.subject) && has(d.lender, e.object)) no_bond = true;
            }
            if (no_bond) {
                const std::string grain = day ? "el grano que le prestó " + season_with_article(start_year, *day) + (season_of(date_from_days(start_year, *day).day_of_year) == Season::Spring ? " pasada" : " pasado")
                                              : std::string("el grano que le prestó");
                return capital(casa(e.object)) + " reclama a " + de_la(e.subject) + " " + grain + ": no son parientes, y lo llevará a pleito.";
            }
            return capital(casa(e.subject)) + " no ha devuelto a " + de_la(e.object) + " " + what + ", y tenía con qué.";
        }
        case event_kind::kDebtForgiven: {
            const std::uint8_t why = loan_value::field(e.value, 0);
            // 901 (reviewed by Iria, 22-12): what was owed to lo apartado, forgiven.
            if (e.subject == 0 && why == loan_value::kCouldNot && ours(e.object)) {
                return "Se perdona a " + casa(e.object) + " lo que debía a lo apartado: no tienen con qué.";
            }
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

// A loan shown as «algo»: below 10 kg of what was lent.
bool TextGame::small_loan(const Event& e) const {
    const std::int64_t kcal = loan_value::kcal_of(e.value);
    const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(loan_value::field(e.value, 0), kcal) : kcal / 3380;
    return kg < 10;
}

std::vector<std::pair<std::int64_t, std::string>> TextGame::debt_month_lines(std::int64_t from, std::int64_t to) const {
    std::vector<std::pair<std::int64_t, std::string>> out;
    const std::int32_t start_year = world_.config().start_year;
    const std::span<const Person> all = world_.people().all();
    for (std::int64_t day = std::max<std::int64_t>(from, 0); day <= to; ++day) {
        const std::int32_t doy = date_from_days(start_year, day).day_of_year;
        if (day_of_month(date_from_days(start_year, day + 1).day_of_year) != 1) continue;  // not the month's last day
        const std::int64_t month_start = day - (day_of_month(doy) - 1);
        // (giver, taker) -> small loans this month, in the order they came.
        std::vector<std::pair<std::pair<std::uint32_t, std::uint32_t>, std::int32_t>> pairs;
        for (const Event& e : world_.events().between(month_start, day)) {
            if (e.kind != event_kind::kLoan || !small_loan(e)) continue;
            if (e.subject < 1 || e.subject > all.size() || all[e.subject - 1].home != castro_) continue;
            const std::pair<std::uint32_t, std::uint32_t> key{e.subject, e.object};
            auto it = std::find_if(pairs.begin(), pairs.end(), [&](const auto& p) { return p.first == key; });
            if (it == pairs.end()) pairs.push_back({key, 1});
            else ++it->second;
        }
        for (const auto& [key, count] : pairs) {
            if (count < 2) continue;
            // [→ IRIA] P1278.
            static constexpr const char* kTimes[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve"};
            const std::int32_t more = count - 1;
            const std::string times = more == 1 ? "otra vez" : (more < 10 ? std::string(kTimes[more]) : std::to_string(more)) + " veces más";
            out.emplace_back(day, tidy_commas("este mes, la casa de " + head_name_mid(house_head(key.first)) + " ha prestado algo de grano " + times +
                                      " a la casa de " + head_name_mid(house_head(key.second)) + "."));
        }
    }
    return out;
}

std::vector<std::string> TextGame::debt_card_lines(std::span<const PersonId> members, std::int32_t trust) const {
    std::vector<std::string> out;
    if (food_ == nullptr) return out;
    const std::span<const Person> all = world_.people().all();
    const std::int32_t start_year = world_.config().start_year;
    const auto in_house = [&](std::span<const PersonId> v) {
        return std::any_of(v.begin(), v.end(), [&](PersonId q) { return std::find(members.begin(), members.end(), q) != members.end(); });
    };
    const auto alive_member = [&](std::span<const PersonId> v) -> PersonId {
        for (const PersonId id : v) {
            if (id >= 1 && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == castro_) return id;
        }
        return kNobody;
    };
    for (const Debt& d : food_->debts()) {
        if (d.settlement != castro_) continue;
        // The houses as `deudas` names them (the head of a living member of each).
        const PersonId me = members.empty() ? kNobody : house_head(members.front());
        const PersonId b_alive = alive_member(d.borrower);
        const PersonId l_alive = alive_member(d.lender);
        if (d.lender.empty() && me != kNobody && b_alive != kNobody && house_head(b_alive) == me) {
            // 901: owed to the castro's reserve.
            const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(d.food_class, d.left) : d.left / 3380;
            const std::string amount = kg < 10 || trust < 30 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
            out.push_back("Debe a lo apartado " + amount + " de grano, " + since_words(start_year, d.day, world_.days_elapsed()) + ".");
            continue;
        }
        if (me == kNobody || b_alive == kNobody || l_alive == kNobody) continue;
        const bool owes = house_head(b_alive) == me || in_house(d.borrower);
        const bool owed = !owes && (house_head(l_alive) == me || in_house(d.lender));
        if (!owes && !owed) continue;
        const PersonId other = owes ? l_alive : b_alive;
        const std::string since = since_words(start_year, d.day, world_.days_elapsed());
        const std::string house = "la casa de " + head_name(house_head(other));
        if (trust < 30) {
            out.push_back(owes ? "Debe algo a " + house + "." : "Le debe algo " + house + ".");
            continue;
        }
        const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(d.food_class, d.left) : d.left / 3380;
        const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
        out.push_back(owes ? "Debe a " + house + " " + amount + " de " + std::string(lent_what(d.food_class, false)) + ", " + since + "."
                           : "Le debe " + house + " " + amount + " de " + std::string(lent_what(d.food_class, false)) + ", " + since + ".");
    }
    return out;
}

void TextGame::debt_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out) {
    if (vida()) {
        out << "En «Una vida» no das encargos a las casas.\n";
        return;
    }
    if (larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr) {
        out << "Aún no se lleva la comida de las casas: avanza un día.\n";
        return;
    }
    if (command == "abrir-reserva") {
        reserve_command(words, out);
        return;
    }
    const bool lend = command == "prestar";
    // P1538: «prestar <da> <recibe> simiente <cultivo>».
    const bool seed = lend && words.size() == 4 && lower_ascii(words[2]) == "simiente";
    if (words.size() < 2 || (words.size() > (lend ? 3U : 2U) && !seed)) {
        out << (lend ? "Escribe «prestar <casa que da> <casa que recibe> [semanas]» o «prestar <casa que da> <casa que recibe> simiente <cultivo>».\n"
                     : "Escribe «perdonar <casa a la que se debe> <casa que debe>».\n");
        return;
    }
    std::size_t crop = food_code::kCrops;
    if (seed) {
        static constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        for (std::size_t c = 0; c < food_code::kCrops; ++c) crop = lower_ascii(words[3]) == kCropWord[c] ? c : crop;
        if (crop == food_code::kCrops) {
            out << "El cultivo: escanda, cebada, mijo, panizo o habas.\n";
            return;
        }
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    const auto find = [&](std::string_view word) -> const LarderHouse* {
        std::string wanted(word);
        for (char& c : wanted) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        for (const LarderHouse& h : houses) {
            std::string name = larder_house_name(h);
            for (char& c : name) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
            if (name == wanted) return &h;
        }
        for (const LarderHouse& h : houses) {
            for (const PersonId id : h.members) {
                if (std::to_string(id) == wanted) return &h;
            }
        }
        return nullptr;
    };
    const LarderHouse* a = find(words[0]);
    const LarderHouse* b = find(words[1]);
    if (a == nullptr || b == nullptr) {
        out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
        return;
    }
    if (a == b) {
        out << "Tienen que ser dos casas distintas.\n";
        return;
    }
    std::int64_t weeks = seed ? 0 : 4;
    if (lend && words.size() == 3) {
        const std::string w(words[2]);
        weeks = w.size() == 1 && w[0] >= '1' && w[0] <= '8' ? w[0] - '0' : 0;
        if (weeks == 0) {
            out << "Las semanas, de 1 a 8.\n";
            return;
        }
    }
    const std::string name_a = larder_house_name(*a);
    const std::string name_b = larder_house_name(*b);
    // P1281 (ADR 0080): between kin houses; decision 0105 75 a: any house while lending without a bond is on.
    if (lend && food_->lend_grade(world_, a->members, b->members) == 0) {
        out << "La casa de " << name_a << " y la de " << name_b << " no son parientes: entre ellas no se presta, se cambia.\n";
        return;
    }
    if (lend) {
        // The sure «no» as the core checks it (P686: FoodSystem::lend_can, one definition).
        const std::vector<HouseFood> hf = food_->houses(world_, castro_);
        const HouseFood* fa = nullptr;
        const HouseFood* fb = nullptr;
        for (const HouseFood& h : hf) {
            fa = h.house == a->house ? &h : fa;
            fb = h.house == b->house ? &h : fb;
        }
        if (fa == nullptr || fb == nullptr) {
            out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
            return;
        }
        static constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        if (seed && ((static_cast<unsigned>(b->seed_window) >> crop) & 1U) == 0) {
            out << "Ya no es tiempo de sembrar " << kCropWord[crop] << ".\n";  // Iria, §17.15 3
            return;
        }
        if (seed && food_->seed_lack(world_, castro_, *fb, crop) <= 0) {
            out << "A la casa de " << name_b << " no le falta simiente de " << kCropWord[crop] << ".\n";
            return;
        }
        if (food_->lend_can(world_, castro_, *fa, *fb, crop) <= 0) {
            if (seed && fa->classes[crop] <= 0) {
                out << "La casa de " << name_a << " no tiene simiente de " << kCropWord[crop] << " de sobra.\n";
            } else if (seed) {
                out << "Si la presta, la casa de " << name_a << " se queda corta para su propia siembra.\n";
            } else {
                out << "La casa de " << name_a << " no tiene nada por encima de lo justo: te dirá que no.\n";
            }
            return;
        }
    }
    if (!lend) {
        const auto meets = [](std::span<const PersonId> v, std::span<const PersonId> m) {
            return std::any_of(v.begin(), v.end(), [&](PersonId q) { return std::find(m.begin(), m.end(), q) != m.end(); });
        };
        const bool owes = std::any_of(food_->debts().begin(), food_->debts().end(), [&](const Debt& d) {
            return d.settlement == castro_ && meets(d.borrower, b->members) && meets(d.lender, a->members);
        });
        if (!owes) {
            out << "La casa de " << name_b << " no le debe nada a la de " << name_a << ".\n";
            return;
        }
    }
    OrderRequest request;
    request.kind = lend ? order_kind::kAskLend : order_kind::kAskForgive;
    request.target = a->house;
    request.params[0] = b->house;
    request.params[1] = lend ? weeks : 0;
    request.params[2] = seed ? static_cast<std::int64_t>(crop) + 1 : 0;
    request.day = world_.days_elapsed() + 1;
    if (world_.submit_order(request) == kNoOrder) {
        out << "Mañana ya no cabe otro encargo.\n";
        return;
    }
    record_order(request);
    if (seed) {
        static constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        out << "Mañana se lo pides a la casa de " << name_a << ": que preste simiente de " << kCropWord[crop] << " a la de " << name_b
            << ". Puede decir que no.\n";  // [→ IRIA]
    } else if (lend) {
        out << "Mañana se lo pides a la casa de " << name_a << ": que preste a la de " << name_b << " hasta " << weeks
            << (weeks == 1 ? " semana" : " semanas") << " de comida. Puede decir que no.\n";
    } else {
        out << "Mañana se lo pides a la casa de " << name_a << ": que perdone lo que le debe la de " << name_b << ". Puede decir que no.\n";
    }
    (void)write_record(out);
}

std::string TextGame::house_typed(PersonId house) const {
    std::string name = head_name(house_head(house));
    if (larder_ != nullptr && larder_->enabled_for(castro_)) {
        for (const LarderHouse& h : larder_->houses(castro_)) {
            if (h.house == house) name = larder_house_name(h);
        }
    }
    return name.find(' ') == std::string::npos ? name : std::to_string(house);
}

std::string TextGame::food_hint(PersonId house, std::size_t crop) const {
    if (food_ == nullptr || larder_ == nullptr || !food_->enabled_for(castro_) || !larder_->enabled_for(castro_)) return {};
    const std::vector<HouseFood> hs = food_->houses(world_, castro_);
    const PersonId lender = food_->lend_suggestion(world_, castro_, hs, house, crop);
    if (crop < food_code::kCrops) {
        static constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        if (lender == kNobody) return {};
        // Iria, calidad-0082 §17.15 3.
        return "La de " + head_name(house_head(lender)) + " tiene de sobra: «prestar " + house_typed(lender) + " " + house_typed(house) +
               " simiente " + kCropWord[crop] + "».";
    }
    std::string hint;
    if (lender != kNobody) hint = "«prestar " + house_typed(lender) + " " + house_typed(house) + "»";
    if (food_->reserve_possible(world_, castro_, hs, house)) hint += (hint.empty() ? "" : " o ") + std::string("«abrir-reserva ") + house_typed(house) + "»";
    return hint;
}

// «abrir-reserva <casa> [semanas]» (901): checked as the core will check it
// when its day comes (P686): the reserve set aside by the other houses and
// the prestige left after tomorrow's commands.
void TextGame::reserve_command(std::span<const std::string_view> words, std::ostream& out) {
    if (words.empty() || words.size() > 2) {
        out << "Escribe «abrir-reserva <casa> [semanas]» (de 1 a 8; 4 si no dices).\n";
        return;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    const LarderHouse* b = nullptr;
    for (const LarderHouse& h : houses) {
        const PersonId head = assembly_ != nullptr ? assembly_->head_of(world_, h.members, world_.days_elapsed()) : kNobody;
        if (head_name_matches(head != kNobody ? head : h.house, words[0]) || std::to_string(h.house) == words[0]) b = &h;
    }
    if (b == nullptr) {
        out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
        return;
    }
    std::int64_t weeks = 4;
    if (words.size() == 2) {
        const std::string w(words[1]);
        weeks = w.size() == 1 && w[0] >= '1' && w[0] <= '8' ? w[0] - '0' : 0;
        if (weeks == 0) {
            out << "Las semanas, de 1 a 8.\n";
            return;
        }
    }
    std::int64_t kept = 0;
    for (const LarderHouse& h : houses) kept += &h == b ? 0 : h.reserve;
    if (kept <= 0) {
        out << "Las demás casas no tienen nada apartado.\n";
        return;
    }
    const std::int32_t cost = food_->data().params.reserve_cost;
    const std::int32_t have = prestige_ == nullptr ? 0 : std::max(0, prestige_->available(world_, castro_) - pending_command_spend());
    if (prestige_ == nullptr || prestige_->castro(castro_) == nullptr || have < cost) {
        out << "Abrir lo apartado cuesta " << cost << " de prestigio y no te llega.\n";
        return;
    }
    OrderRequest request;
    request.kind = order_kind::kOpenReserve;
    request.target = castro_;
    request.params[0] = b->house;
    request.params[1] = weeks;
    request.day = world_.days_elapsed() + 1;
    if (world_.submit_order(request) == kNoOrder) {
        out << "Mañana ya no cabe otro encargo.\n";
        return;
    }
    record_order(request);
    out << "Mañana se abre lo apartado para la casa de " << larder_house_name(*b) << ": hasta " << weeks
        << (weeks == 1 ? " semana" : " semanas") << " de comida, de lo que han apartado las demás casas. Cuesta " << cost
        << " de prestigio; lo devolverá a la reserva.\n";
    (void)write_record(out);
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
        if (owes == kNobody || (owed == kNobody && !d.lender.empty())) continue;
        const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(d.food_class, d.left) : d.left / 3380;
        const std::string amount = kg < 10 ? "algo" : "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg";
        // 901: a debt with the castro's reserve has no house that lent.
        out << "  La casa de " << head_name(house_head(owes))
            << (d.lender.empty() ? std::string(" debe a lo apartado ") : " debe a la de " + head_name(house_head(owed)) + " ") << amount
            << " de " << lent_what(d.food_class, false) << ", " << since_words(start_year, d.day, world_.days_elapsed())
            << (d.overdue ? "; pasó el plazo, y tenía con qué" : "") << ".";
        if (options_.details) {
            out << " [" << d.left << " de " << d.given << " kcal, grado " << int{d.grade} << ", día " << d.day
                << (d.could ? ", pudo" : "") << "]";
        }
        out << "\n";
        ++shown;
    }
    if (shown == 0) out << "Ninguna casa del castro debe nada a otra.\n";
}

// ---- E2d, Una vida (§16.6, P1279; §20 of the bank) ----

// {cosa}, {cantidad} (kcal of grain in the measures of the guide), {estacion} (the season of `day`,
// «pasado/a» as `since_words`) and {cabeza} (who heads her house, if not she).
std::string TextGame::lend_fill(std::string text, std::string_view thing, std::int64_t kcal, std::int64_t day) const {
    const World& w = copy_ != nullptr ? *copy_ : world_;
    replace_in(text, "{cosa}", thing);
    if (text.find("{cantidad}") != std::string::npos && food_ != nullptr) {
        const Fixed per_kg = food_->data().params.kcal_per_kg;
        const std::int64_t kg = per_kg.raw() > 0 ? food_classes::mul_div(std::max<std::int64_t>(kcal, 0), std::int64_t{1} << Fixed::kFracBits, per_kg.raw()) : 0;
        replace_in(text, "{cantidad}", measure_words(kg));
    }
    if (text.find("{estacion}") != std::string::npos) {
        std::string when = since_words(w.config().start_year, day, w.days_elapsed());
        if (when.rfind("desde ", 0) == 0) when = when.substr(6);
        replace_in(text, "{estacion}", when);
    }
    if (text.find("{cabeza}") != std::string::npos) {
        const PersonId head = led_ != kNobody ? house_head(led_) : kNobody;
        replace_in(text, "{cabeza}", head != kNobody && head != led_ ? said_name(head) : std::string("quien encabeza tu casa"));
    }
    replace_in(text, "Lo de el ", "Lo del ");  // «Lo del verano»
    replace_in(text, " de el ", " del ");
    return text;
}

const LifeSystem::Approach* TextGame::lend_asked() const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || copy_ == nullptr || life->today_day() != copy_->days_elapsed()) return nullptr;
    const LifeSystem::Approach* asked = nullptr;
    for (const LifeSystem::Approach& a : life->today()) {
        if (a.motive == approach_code::kLend && a.slot <= slot_) asked = &a;
    }
    return asked;
}

// The request (approach kLend): who comes, from which house, the words of §20 and the three answers:
// hers if she heads her house or is the head's partner (respuesta_pide), else a word to the head
// (pide_no_encabezas).
std::string TextGame::lend_words(const LifeSystem::Approach& a) const {
    const LifeSystem* life = copy_systems_.life;
    const FoodSystem* food = copy_systems_.food;
    const FoodSystem::LifeAsk* ask = food != nullptr && copy_ != nullptr ? food->life_ask(copy_->days_elapsed()) : nullptr;
    // «de la casa de …» only when who comes does not head it.
    const PersonId their_head = house_head(a.who);
    std::string text = "Se te acerca " + name_of(a.who) + (their_head != a.who ? ", de la casa de " + plain_name(their_head) : std::string());
    if (life == nullptr || !life->data().talk || ask == nullptr) return text + ".";
    const TalkRhythm& r = life->data().talk->rhythm;
    const bool seed = ask->crop != 0xFF;
    const std::vector<std::string>& words = seed ? r.seed_ask : r.lend_ask;
    if (words.empty()) return text + ".";
    const std::string thing(seed ? lent_what(static_cast<std::uint8_t>(ask->crop), true) : std::string_view("grano"));
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + a.who;
    // Iria (§20): «el {cosa}» does not go with «habas».
    std::vector<std::string> fit;
    for (const std::string& w : words) {
        if (thing != "habas" || w.find("el {cosa}") == std::string::npos) fit.push_back(w);
    }
    if (fit.empty()) fit = words;
    text += ": «" + lend_fill(fit[turn % fit.size()], thing, ask->want, copy_->days_elapsed()) + "»";
    std::string answers;
    for (std::size_t k = 0; k < 3; ++k) {
        const std::string w = lend_answer(k);
        if (!w.empty()) answers += "  " + std::to_string(k + 1) + " " + w;
    }
    return answers.empty() ? text : text + "\n " + answers + "   (responder <1-3>)";
}

std::string TextGame::lend_answer(std::size_t answer) const {
    const LifeSystem* life = copy_systems_.life;
    const FoodSystem* food = copy_systems_.food;
    const FoodSystem::LifeAsk* ask = food != nullptr && copy_ != nullptr ? food->life_ask(copy_->days_elapsed()) : nullptr;
    if (life == nullptr || !life->data().talk || ask == nullptr || answer > 2 || lend_asked() == nullptr) return {};
    const TalkRhythm& r = life->data().talk->rhythm;
    const std::vector<std::string>& list = ask->decides ? r.lend_answers : r.lend_advice;
    return answer < list.size() ? lend_fill(list[answer], "grano", 0, copy_->days_elapsed()) : std::string();
}

// The answer to the request (905): hers (1 all, 2 the half, 3 no) or her word to the head (1 give,
// 2 do not, 3 nothing). The house that asks replies (replica_pide_*); after a word to the head,
// what the head did, seen in the day rebuilt with it.
bool TextGame::lend_answer_command(std::size_t answer, std::ostream& out) {
    const LifeSystem::Approach* asked = lend_asked();
    const FoodSystem::LifeAsk* ask = asked != nullptr ? copy_systems_.food->life_ask(copy_->days_elapsed()) : nullptr;
    if (asked == nullptr || ask == nullptr || answer > 2) {
        out << "Nadie te ha pedido nada hoy.\n";
        return true;
    }
    const PersonId who = asked->who;
    const bool decides = ask->decides;
    const std::string said = lend_answer(answer);
    // p1 of 905: 0 no / 1 the half / 2 yes (or «les dejaría algo»).
    static constexpr std::array<std::int64_t, 3> kHers{2, 1, 0};
    static constexpr std::array<std::int64_t, 3> kWord{2, 0, 1};
    OrderRequest r;
    r.day = world_.days_elapsed() + 1;
    r.kind = order_kind::kLifeLendAnswer;
    r.target = led_;
    r.params = {who, decides ? kHers[answer] : kWord[answer], 0, 0};
    if (!decide(r, out)) return true;
    if (decides || answer < 2) {
        out << "Le dices" << (decides ? "" : " a " + said_name(house_head(led_))) << ": «" << said << "»\n";
    } else {
        out << said << "\n";
    }
    const TalkRhythm* rhythm = copy_systems_.life->data().talk ? &copy_systems_.life->data().talk->rhythm : nullptr;
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + who;
    if (decides) {
        if (rhythm == nullptr) return true;
        const std::vector<std::string>& replies = rhythm->lend_replies[answer];
        const bool goes = answer == 2 && turn % 3 == 0;  // to the «no», one in three nothing: they go
        if (!replies.empty() && !goes) out << tidy_commas(said_name(who) + ":") << " «" << replies[turn % replies.size()] << "»\n";
        if (goes) out << tidy_commas(said_name(who)) << " se va.\n";
        return true;
    }
    // [→ IRIA] What the head of her house did (the day rebuilt with her word).
    const FoodSystem::LifeAsk* now = copy_systems_.food->life_ask(copy_->days_elapsed());
    const std::string head = said_name(house_head(led_));
    if (now != nullptr) out << (now->given > 0 ? head + " les deja algo." : head + " les dice que no.") << "\n";
    return true;
}

// «pedir <casa> [semanas | simiente <cultivo>]» (903), «devolver <casa> [porcentaje]» (904) and
// «perdonar <casa>» (906) in Una vida: checked first with what the text knows (P686), then the day
// rebuilt with the order says what the other house answered.
void TextGame::life_debt_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out) {
    if (larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr || copy_ == nullptr || led_ == kNobody) {
        out << "Aún no se lleva la comida de las casas: avanza un día.\n";
        return;
    }
    const bool ask = command == "pedir";
    const bool repay = command == "devolver";
    if (words.empty() || words.size() > 3) {
        out << (ask ? "Escribe «pedir <casa> [semanas]» o «pedir <casa> simiente <cultivo>».\n"
                    : repay ? "Escribe «devolver <casa> [porcentaje]».\n" : "Escribe «perdonar <casa>».\n");
        return;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    const auto lower = [](std::string w) {
        for (char& c : w) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        return w;
    };
    const LarderHouse* other = nullptr;
    const LarderHouse* mine = nullptr;
    for (const LarderHouse& h : houses) {
        if (std::find(h.members.begin(), h.members.end(), led_) != h.members.end()) mine = &h;
        if (lower(larder_house_name(h)) == lower(std::string(words[0]))) other = &h;
    }
    for (const LarderHouse& h : houses) {
        for (const PersonId id : h.members) {
            if (other == nullptr && std::to_string(id) == words[0]) other = &h;
        }
    }
    if (other == nullptr || mine == nullptr) {
        out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
        return;
    }
    if (other == mine) {
        out << "Es tu propia casa.\n";
        return;
    }
    const std::string name = larder_house_name(*other);
    const bool decides = food_->heads_house(world_, led_, mine->members);
    const PersonId head = house_head(led_);
    const auto meets = [](std::span<const PersonId> v, std::span<const PersonId> m) {
        return std::any_of(v.begin(), v.end(), [&](PersonId q) { return std::find(m.begin(), m.end(), q) != m.end(); });
    };
    OrderRequest r;
    r.day = world_.days_elapsed() + 1;
    r.target = led_;
    r.params = {other->house, 0, 0, 0};
    const TalkRhythm* rhythm = copy_systems_.life != nullptr && copy_systems_.life->data().talk ? &copy_systems_.life->data().talk->rhythm : nullptr;
    const PersonId other_head = house_head(other->house);
    const std::size_t turn = static_cast<std::size_t>(copy_->days_elapsed()) + other_head;
    const auto reply = [&](const std::vector<std::string>& list, std::int64_t day) {
        if (!list.empty()) out << tidy_commas(said_name(other_head) + ":") << " «" << lend_fill(list[turn % list.size()], "grano", 0, day) << "»\n";
    };
    if (ask) {
        // P1281 (ADR 0080): between kin; decision 0105 75 a: any house while lending without a bond is on.
        if (food_->lend_grade(world_, mine->members, other->members) == 0) {
            out << "La casa de " << name << " no es pariente de la tuya: entre vosotros no se presta, se cambia.\n";
            return;
        }
        std::int64_t weeks = 4;
        std::size_t crop = food_code::kCrops;
        if (words.size() == 3 && words[1] == "simiente") {
            crop = crop_named(lower(std::string(words[2])));
            if (crop == food_code::kCrops) {
                out << "Los cultivos: escanda, cebada, mijo, panizo o habas.\n";
                return;
            }
            weeks = 1;
        } else if (words.size() == 2) {
            const std::string w(words[1]);
            weeks = w.size() == 1 && w[0] >= '1' && w[0] <= '8' ? w[0] - '0' : 0;
            if (weeks == 0) {
                out << "Las semanas, de 1 a 8.\n";
                return;
            }
        } else if (words.size() != 1) {
            out << "Escribe «pedir <casa> [semanas]» o «pedir <casa> simiente <cultivo>».\n";
            return;
        }
        if (!decides && crop == food_code::kCrops && mine->food >= mine->food_just) {
            out << said_name(head) << " no ve que haga falta pedir: llegáis a " << harvest_words(world_.days_elapsed()) << ".\n";  // P1295
            return;
        }
        r.kind = order_kind::kLifeAskLoan;
        r.params[1] = weeks;
        r.params[2] = crop == food_code::kCrops ? 0 : static_cast<std::int64_t>(crop) + 1;
        if (!decide(r, out)) return;
        if (!decides) out << "Se lo dices a " << said_name(head) << ".\n";
        // What the other house answered, in the day rebuilt with the order (te_dan: 1 yes, 2 less, 3 no, 4 no
        // because hers said no to them).
        std::optional<std::size_t> line;
        for (const Event& e : copy_->events().between(copy_->days_elapsed(), copy_->days_elapsed())) {
            const auto subject = static_cast<PersonId>(e.subject);
            const auto object = static_cast<PersonId>(e.object);
            if (subject == kNobody || object == kNobody || house_head(object) != head || house_head(subject) != other_head) continue;
            if (e.kind == event_kind::kLoan && loan_value::field(e.value, 2) != loan_value::kAsked) {
                const std::int64_t want = r.params[2] != 0 ? 0 : weeks * 7 * mine->need_day;
                line = loan_value::kcal_of(e.value) >= want ? 0 : 1;
            } else if (e.kind == event_kind::kLoanRefused) {
                line = loan_value::field(e.value, 0) == loan_value::kRefusedBefore ? 3 : 2;
            }
        }
        if (line && rhythm != nullptr && *line < rhythm->lend_given.size()) {
            out << tidy_commas(said_name(other_head) + ":") << " «" << rhythm->lend_given[*line] << "»\n";
        }
        return;
    }
    // 904 and 906: what is owed between the two houses.
    std::int64_t first_day = -1;
    for (const Debt& d : food_->debts()) {
        const bool here = d.settlement == castro_ && !d.lender.empty() &&
                          (repay ? meets(d.borrower, mine->members) && meets(d.lender, other->members)
                                 : meets(d.borrower, other->members) && meets(d.lender, mine->members));
        if (here && first_day < 0) first_day = d.day;
    }
    if (first_day < 0) {
        out << (repay ? "Tu casa no le debe nada a la de " + name : "La casa de " + name + " no le debe nada a la tuya") << ".\n";
        return;
    }
    if (!decides) {
        out << "Eso lo decide " << said_name(head) << ".\n";
        return;
    }
    r.kind = repay ? order_kind::kLifeRepay : order_kind::kLifeForgive;
    if (repay) {
        std::int64_t pct = 100;
        if (words.size() == 2) {
            const std::string w(words[1]);
            pct = 0;
            for (const char c : w) pct = c >= '0' && c <= '9' && pct <= 100 ? pct * 10 + (c - '0') : 1000;
            if (pct < 1 || pct > 100) {
                out << "El porcentaje, de 1 a 100.\n";
                return;
            }
        }
        r.params[1] = pct;
    }
    if (!decide(r, out)) return;
    if (rhythm == nullptr) return;
    const std::vector<std::string>& said = repay ? rhythm->repay_now : rhythm->forgive;
    if (!said.empty()) out << "Le dices: «" << lend_fill(said.front(), "grano", 0, first_day) << "»\n";
    reply(repay ? rhythm->repay_now_replies : rhythm->forgive_replies, first_day);
}

// E2d (§20 of the bank): the head of a house that gave back to hers (devuelven, devuelven_parte, with
// gracias_devuelto one time in two) or of the house that forgave hers (te_perdonan). {estacion}: the
// season of the last loan between the two houses; {cantidad}: what was given back today.
std::string TextGame::debt_company_words(const LifeSystem::Approach& a) const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || !life->data().talk || copy_ == nullptr || copy_systems_.agenda == nullptr) return {};
    const TalkRhythm& r = life->data().talk->rhythm;
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const PersonId mine = agenda.household_of(led_);
    const PersonId theirs = agenda.household_of(a.who);
    const std::int64_t today = copy_->days_elapsed();
    const bool forgiven = a.detail == chat_code::kForgiven;
    // The last loan from the house that gave to the one that took.
    const PersonId giver = forgiven ? theirs : mine;
    const PersonId taker = forgiven ? mine : theirs;
    std::int64_t lent_day = today;
    std::int64_t back = 0;
    for (const Event& e : copy_->events().between(std::max<std::int64_t>(0, today - 3 * kDaysPerYear), today)) {
        if (e.subject == 0 || e.object == 0) continue;
        const PersonId sub = agenda.household_of(static_cast<PersonId>(e.subject));
        const PersonId obj = agenda.household_of(static_cast<PersonId>(e.object));
        if (e.kind == event_kind::kLoan && sub == giver && obj == taker) lent_day = e.day;
        if (e.kind == event_kind::kRepaid && e.day == today && sub == theirs && obj == mine) back += loan_value::kcal_of(e.value);
    }
    const std::vector<std::string>& list = a.detail == chat_code::kRepaid ? r.repaid : a.detail == chat_code::kRepaidPart ? r.repaid_part : r.forgiven;
    if (list.empty()) return {};
    const std::size_t turn = static_cast<std::size_t>(today) + a.who;
    std::string words = lend_fill(list[turn % list.size()], "grano", back, lent_day);
    if (a.detail == chat_code::kRepaid && !r.repaid_thanks.empty() && turn % 2 == 0) {
        words += " " + r.repaid_thanks[(turn / 2) % r.repaid_thanks.size()];
    }
    return name_of(a.who) + ": «" + words + "»";
}

}  // namespace galsim::text
