// The danger of 0016 in the text (economia.md §20.4, P1860-P1862, with Iria's words of §20.9):
// the bad year said with its cause in the header, the houses that go hungry and the wedding put
// off in the news, the hunger death with its chain of causes and, at the next harvest, «De siega
// a siega: el año malo». Everything is read from the event log (kYearClass, kHungerHouse,
// kWeddingPostponed, the deaths, births and loans): no state of the text. Never a probability
// nor a factor. Phrases not in §20.9 carry [→ IRIA].
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/prestige.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace food_code;

constexpr const char* kCropArticle[kCrops] = {"la escanda", "la cebada", "el mijo", "el panizo", "las habas"};
constexpr const char* kCropBare[kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
// By food_code::kAutumnRain ... kLateRain (tiempo-anual-y-cosechas.md, A-G). [→ IRIA] but the harvest rain.
constexpr const char* kEventWords[kStorm] = {"por las lluvias del otoño", "por la ola de frío",  "por la helada tardía",
                                             "por la lluvia de la primavera", "por la lluvia en la siega", "por el verano seco",
                                             "por las lluvias de fin de verano"};
constexpr const char* kMonthNames[12] = {"enero", "febrero", "marzo",     "abril",   "mayo",      "junio",
                                         "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};

// What is left of a crop, in words (Iria §20.9: «a la mitad»; the others [→ IRIA]).
std::string left_words(Fixed left) {
    if (left < Fixed::lit(0.25)) return "a menos de la cuarta parte";
    if (left < Fixed::lit(0.42)) return "a un tercio";
    if (left < Fixed::lit(0.58)) return "a la mitad";
    if (left < Fixed::lit(0.71)) return "a dos tercios";
    return "a tres cuartos";
}

// «primeros de abril», «mediados de abril», «finales de abril» (§15.5 of the larder).
std::string month_words(const World& world, std::int64_t day) {
    const std::int32_t doy = date_from_days(world.config().start_year, day).day_of_year;
    const std::int32_t d = day_of_month(doy);
    return std::string(d <= 10 ? "primeros de " : d <= 20 ? "mediados de " : "finales de ") + kMonthNames[month_of(doy)];
}

std::string age_words(const Person& p, std::int64_t day) {
    const std::int64_t years = People::age_years(p, day);
    if (years < 1) return "de pocos meses";
    return years == 1 ? std::string("de 1 año") : "de " + std::to_string(years) + " años";
}

}  // namespace

TextGame::HarvestYear TextGame::harvest_year(std::int64_t day) const {
    HarvestYear y;
    if (food_ == nullptr || !food_->enabled_for(castro_)) return y;
    const Settlement* s = world_.settlements().find(castro_);
    const std::int32_t hw = food_->data().params.day_harvest_winter;
    const std::int32_t doy = date_from_days(world_.config().start_year, day).day_of_year;
    const std::int64_t harvest = day - (doy >= hw ? doy - hw : doy + kDaysPerYear - hw);
    if (s == nullptr || harvest < s->founded_day) return y;
    y.harvest = harvest;
    // The class of the agricultural year that harvest closes: its 1 October is in the year before.
    const std::int32_t agri = date_from_days(world_.config().start_year, harvest).year - 1;
    for (const Event& e : world_.events().between(harvest - kDaysPerYear, harvest)) {
        if (e.kind != event_kind::kYearClass || event_kind::year_class_year(e.value) != agri) continue;
        y.cls = static_cast<std::uint8_t>(e.object);
        y.events = event_kind::year_class_events(e.value);
        y.terrible = event_kind::year_class_terrible(e.value);
    }
    return y;
}

std::string TextGame::bad_year_cause(const HarvestYear& y, bool article) const {
    if (y.terrible) return article ? "un año frío y de lluvias" : "un año frío y de lluvias";
    const FoodSystem::YearLoss loss = food_->year_loss(y.events);
    if (loss.crop >= kCrops) return {};
    std::string out = article ? std::string(kCropArticle[loss.crop]) + " " + left_words(loss.left) : std::string(kCropBare[loss.crop]);
    if (loss.event < kStorm) out += std::string(article ? ", " : " ") + kEventWords[loss.event];
    return out;
}

bool TextGame::bad_year_now() const { return harvest_year(world_.days_elapsed()).cls == kBadYear; }

std::string TextGame::bad_year_line() const {
    if (vida()) return {};
    const HarvestYear y = harvest_year(world_.days_elapsed());
    if (y.cls == kScarceYear) return "Año flojo.";  // Iria §20.9
    if (y.cls != kBadYear) return {};
    const std::string cause = bad_year_cause(y, true);
    return cause.empty() ? std::string("Año malo.") : "Año malo: " + cause + ".";
}

std::string TextGame::hunger_house_line(const Event& e) const {
    if (e.kind != event_kind::kHungerHouse || static_cast<SettlementId>(e.object) != castro_ || e.value != 2) return {};
    const auto house = static_cast<PersonId>(e.subject);
    if (house == kNobody || house > world_.people().size()) return {};
    const PersonId head = house_head(house);
    // Who feels it: the children and the old of the house, if it has them (Iria §20.9; the variants [→ IRIA]).
    bool children = false, old = false;
    if (food_ != nullptr) {
        const FoodParams& p = food_->data().params;
        for (const HouseFood& h : food_->houses(world_, castro_)) {
            if (h.house != house) continue;
            for (const PersonId id : h.members) {
                const std::int64_t age = People::age_years(world_.people().all()[id - 1], e.day);
                children = children || age < p.hunger_child_age;
                old = old || age >= p.hunger_elder_age;
            }
        }
    }
    std::string line = "en casa de " + plain_name(head != kNobody ? head : house) + " comen poco desde hace veinte días";
    if (children && old) return line + ": las criaturas y los viejos lo notan.";
    if (children) return line + ": las criaturas lo notan.";
    if (old) return line + ": los viejos lo notan.";
    return line + ".";
}

std::string TextGame::hunger_cut_words(PersonId house) const {
    const PersonId head = house_head(house);
    const std::string hint = food_hint(house);
    // [→ IRIA] the long hunger (42 days): never «cuarenta días» (validar_datos.py, FORBIDDEN_TEXT).
    return "en casa de " + plain_name(head != kNobody ? head : house) +
           " hace ya mucho que comen poco: las criaturas y los viejos pueden no aguantar" + (hint.empty() ? std::string() : ": " + hint);
}

std::string TextGame::wedding_put_off_line(const Event& e) const {
    if (e.kind != event_kind::kWeddingPostponed) return {};
    const std::span<const Person> all = world_.people().all();
    const auto woman = static_cast<PersonId>(e.subject);
    const auto man = static_cast<PersonId>(e.object);
    if (woman == kNobody || man == kNobody || woman > all.size() || man > all.size()) return {};
    if (all[woman - 1].home != castro_ && all[man - 1].home != castro_) return {};
    // Once a couple and year: the next tries go untold.
    for (const Event& x : world_.events().between(e.day - kDaysPerYear, e.day - 1)) {
        if (x.kind == event_kind::kWeddingPostponed && x.subject == e.subject && x.object == e.object) return {};
    }
    const auto house = static_cast<PersonId>(e.value);
    const PersonId head = house != kNobody && house <= all.size() ? house_head(house) : kNobody;
    std::string line = name_of(woman) + " y " + name_of(man) + " dejan la boda para más adelante";  // Iria §20.9
    if (head != kNobody) line += ": en casa de " + plain_name(head) + " no hay con qué";
    return line + ".";
}

std::string TextGame::hunger_death_line(const Event& e, const std::string& age) const {
    const auto dead = static_cast<PersonId>(e.subject);
    std::string line = "murió " + name_of(dead) + ", " + age;  // Iria §20.9
    PersonId house = agenda_ != nullptr ? agenda_->house_at_death(dead) : kNobody;
    const PersonId head = house != kNobody ? house_head(house) : kNobody;
    if (head != kNobody && head != dead) line += ", de la casa de " + plain_name(head);
    std::vector<std::string> why;
    const std::int32_t counter = food_ != nullptr ? food_->hunger_of(dead) : 0;
    if (counter > 0) why.push_back("comían poco desde " + month_words(world_, e.day - counter + 1));
    const HarvestYear y = harvest_year(e.day);
    if (y.cls != kNormalYear && food_ != nullptr) {
        const std::string cause = bad_year_cause(y, false);
        if (y.terrible) {
            why.push_back("tras un año frío y de lluvias");
        } else if (!cause.empty()) {
            why.push_back(std::string(y.cls == kBadYear ? "tras la mala cosecha de " : "tras la cosecha floja de ") + cause);  // floja [→ IRIA]
        }
    }
    if (!why.empty()) line += ": " + why.front() + (why.size() > 1 ? ", " + why.back() : std::string());
    // The words of command_text.cpp (E2e, cause 16): in the castro there was enough to help.
    for (const Event& x : world_.events().between(e.day, e.day)) {
        if (x.kind == event_kind::kPrestigeSpent && event_kind::prestige_cause(x.value) == prestige_code::kAvoidableHunger &&
            static_cast<PersonId>(x.object) == dead) {
            line += "; y en el castro había con qué ayudar a su casa";
            break;
        }
    }
    return line + ".";
}

std::string TextGame::year_end_line(std::int64_t day) const {
    if (food_ == nullptr || !food_->enabled_for(castro_)) return {};
    const std::int32_t hw = food_->data().params.day_harvest_winter;
    if (date_from_days(world_.config().start_year, day).day_of_year != hw) return {};
    const HarvestYear y = harvest_year(day - 1);
    if (y.cls != kBadYear || y.harvest < 0) return {};
    const Settlement* s = world_.settlements().find(castro_);
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](std::uint64_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    // One pass from the founding: the deaths of each year of the castro and the classes of its years.
    const std::int64_t first = harvest_year(s->founded_day + kDaysPerYear).harvest;  // the first harvest after the founding
    std::map<std::int32_t, std::uint8_t> cls_of;                                    // agricultural year -> class
    std::vector<int> deaths;                                                          // by year of the castro, from `first`
    int dead = 0, born = 0, put_off = 0;
    bool reserve = false;
    std::set<PersonId> lent;
    std::vector<std::string> hungry;
    for (const Event& e : world_.events().between(s->founded_day, day - 1)) {
        if (e.kind == event_kind::kYearClass) cls_of[event_kind::year_class_year(e.value)] = static_cast<std::uint8_t>(e.object);
        const bool now = e.day >= y.harvest;
        if (e.kind == event_kind::kDeath && ours(e.subject)) {
            if (first >= 0 && e.day >= first) {
                const auto k = static_cast<std::size_t>((e.day - first) / kDaysPerYear);
                if (deaths.size() <= k) deaths.resize(k + 1, 0);
                ++deaths[k];
            }
            if (!now) continue;
            ++dead;
            if (e.value == death_cause::kHunger) hungry.push_back(plain_name(static_cast<PersonId>(e.subject)) + ", " + age_words(all[e.subject - 1], e.day));
        }
        if (!now) continue;
        if (e.kind == event_kind::kBirth && ours(e.subject)) ++born;
        if (e.kind == event_kind::kWeddingPostponed && (ours(e.subject) || ours(e.object))) ++put_off;
        if (e.kind == event_kind::kLoan && ours(e.object)) {
            if (e.subject == 0) reserve = true;
            else lent.insert(static_cast<PersonId>(e.object));
        }
    }
    // «cuando suelen morir N» (Iria §20.9): the mean of its ordinary years, with 5 years of history or more.
    std::string usual;
    if (first >= 0 && y.harvest > first) {
        const auto years = static_cast<std::size_t>((y.harvest - first) / kDaysPerYear);
        int sum = 0, n = 0;
        for (std::size_t k = 0; k < years; ++k) {
            const std::int32_t agri = date_from_days(world_.config().start_year, first + static_cast<std::int64_t>(k) * kDaysPerYear).year - 1;
            const auto it = cls_of.find(agri);
            if (it != cls_of.end() && it->second != kNormalYear) continue;
            sum += k < deaths.size() ? deaths[k] : 0;
            ++n;
        }
        if (years >= 5 && n > 0) {
            usual = ", cuando suelen morir " + std::to_string((sum + n / 2) / n);
        } else if (n > 0 && dead * n > sum) {
            usual = ", más que otros años";
        }
    }
    std::string line = "de siega a siega: el año malo. ";  // Iria §20.9 (the title)
    line += dead == 1 ? "Murió 1" + usual : "Murieron " + std::to_string(dead) + usual;
    if (!hungry.empty()) {
        line += "; de hambre, " + std::to_string(hungry.size()) + " (";
        for (std::size_t i = 0; i < hungry.size(); ++i) line += (i == 0 ? "" : "; ") + hungry[i];
        line += ")";
    }
    line += born == 1 ? "; nació 1" : "; nacieron " + std::to_string(born);
    if (put_off > 0) line += put_off == 1 ? "; una boda quedó para más adelante" : "; " + std::to_string(put_off) + " bodas quedaron para más adelante";
    std::vector<std::string> done;  // what was done [→ IRIA]
    if (reserve) done.emplace_back("se abrió la reserva");
    if (!lent.empty()) done.push_back(lent.size() == 1 ? std::string("se prestó a una casa") : "se prestó a " + std::to_string(lent.size()) + " casas");
    if (!done.empty()) line += "; " + done.front() + (done.size() > 1 ? " y " + done.back() : std::string());
    return line + ".";
}

}  // namespace galsim::text
