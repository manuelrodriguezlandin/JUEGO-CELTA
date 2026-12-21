// The economy's orders of El común (E2d, economia.md §16.5 and §16.7; ADR
// 0079): 900 «ask house A to lend to house B» and 902 «ask house A to forgive
// house B». Applied when their day begins, before any system's day: what they
// move is what the shares hold at the end of yesterday. 901 (the reserve) and
// Una vida's 903-906 are not handled yet (the world rejects them with
// kNoSystemYet).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/prestige.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"

namespace galsim {

using namespace food_code;

namespace {

constexpr std::uint64_t kLendStreamTag = 0x4C454E44ULL << 32;  // "LEND" (food_lending.cpp)
constexpr std::uint64_t kPurposeOrder = 4;                     // (order id, day)

std::uint64_t order_key(std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kLendStreamTag | kPurposeOrder), a), b);
}

}  // namespace

std::int64_t FoodSystem::just_kcal(const World& world, SettlementId sid, const HouseFood& house, std::int64_t today) const {
    const std::int64_t to_harvest = next_harvest_day(world, today) - today;
    const std::int32_t min_days = larder_ != nullptr ? larder_->params.min_food_days : 14;
    const std::int64_t need = house.need_day;
    const SownFloor floor = sown_floor(world, sid, house.members, house.area_m2, &house.heads, nullptr);
    return std::max(need * to_harvest - floor.kcal - floor.milk - floor.meat, need * min_days);
}

std::pair<std::int64_t, std::uint8_t> FoodSystem::give_store(std::span<const PersonId> from, PersonId to, std::int64_t amount,
                                                             std::uint8_t mask) {
    food_classes::Classes moved{};
    std::int64_t left = amount;
    for (const PersonId id : from) {
        if (left <= 0) break;
        Share& s = share(id);
        const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), mask, &moved);
        s.food -= taken;
        left -= taken;
    }
    const std::int64_t done = amount - left;
    Share& r = share(to);
    r.food += done;
    for (std::size_t k = 0; k < kClasses; ++k) r.classes[k] += moved[k];
    std::size_t main = 0;
    for (std::size_t k = 1; k < kClasses; ++k) main = moved[k] > moved[main] ? k : main;
    return {done, static_cast<std::uint8_t>(main)};
}

// The trust of house A's head in you (the zones' yes_chance, one definition
// for the errands); 1 without zones.
Fixed FoodSystem::errand_trust(const World& world, std::span<const PersonId> members, std::int64_t today) const {
    if (zones_ == nullptr) return Fixed::one();
    const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, members, today) : members.front();
    return zones_->yes_chance(head == kNobody ? members.front() : head);
}

OrderResult FoodSystem::economy_order(World& world, const Order& order) {
    if (order.kind != order_kind::kAskLend && order.kind != order_kind::kAskForgive) return OrderResult::not_mine();
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const auto valid = [&](std::int64_t id) {
        return id >= 1 && static_cast<std::size_t>(id) <= all.size() && !all[static_cast<std::size_t>(id) - 1].is_dead() &&
               enabled_for(all[static_cast<std::size_t>(id) - 1].home);
    };
    if (!valid(order.target) || !valid(order.params[0])) return OrderResult::rejected(order_reason::kInvalidTarget);
    const SettlementId sid = all[order.target - 1].home;
    if (all[static_cast<std::size_t>(order.params[0]) - 1].home != sid) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::vector<HouseFood> hs = houses(world, sid);
    const auto house_with = [&](PersonId id) -> const HouseFood* {
        for (const HouseFood& h : hs) {
            if (std::find(h.members.begin(), h.members.end(), id) != h.members.end()) return &h;
        }
        return nullptr;
    };
    const HouseFood* a = house_with(order.target);
    const HouseFood* b = house_with(static_cast<PersonId>(order.params[0]));
    if (a == nullptr || b == nullptr || a == b) return OrderResult::rejected(order_reason::kInvalidTarget);
    Rng rng = world.stream(order_key(order.id, static_cast<std::uint64_t>(today)));

    if (order.kind == order_kind::kAskForgive) {
        if (order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        const auto meets = [](std::span<const PersonId> v, std::span<const PersonId> m) {
            return std::any_of(v.begin(), v.end(), [&](PersonId q) { return std::find(m.begin(), m.end(), q) != m.end(); });
        };
        const bool owes = std::any_of(debts_.begin(), debts_.end(), [&](const Debt& d) {
            return d.settlement == sid && meets(d.borrower, b->members) && meets(d.lender, a->members);
        });
        if (!owes) return OrderResult::rejected(order_reason::kNotPossible);  // nothing to forgive
        const Fixed yes = std::min(p.forgive_yes * errand_trust(world, a->members, today), Fixed::one());
        if (!rng.chance(yes)) {
            world.record_event(event_kind::kLoanRefused, a->house, b->house, loan_value::pack(0, loan_value::kWontForgive));
            return OrderResult::applied();
        }
        std::erase_if(debts_, [&](const Debt& d) {
            if (d.settlement != sid || !meets(d.borrower, b->members) || !meets(d.lender, a->members)) return false;
            world.record_event(event_kind::kDebtForgiven, a->house, b->house, loan_value::pack(d.left, loan_value::kAskedForgive));
            return true;
        });
        // B thanks you (trust cause 13), applied by the prestige today.
        world.record_event(event_kind::kPrestigeSpent, sid, b->house, event_kind::prestige_value(0, prestige_code::kForgiveAsked));
        return OrderResult::applied();
    }

    // 900: A lends B up to A's lo justo (not only above its margin: the
    // player's lever and risk), as much as p1 weeks of B's need.
    const std::int64_t weeks = order.params[1];
    if (weeks < 1 || weeks > 8 || order.params[2] != 0 || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    std::int64_t store = 0;
    for (std::size_t k = 0; k < kClasses; ++k) {
        if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) store += std::max<std::int64_t>(0, a->classes[k]);
    }
    const std::int64_t can = std::min(a->food + a->acorns - just_kcal(world, sid, *a, today), store);
    if (can <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // the sure «no» (§16.5)
    const std::int64_t want = weeks * 7 * b->need_day;
    if (want <= 0) return OrderResult::rejected(order_reason::kNotPossible);
    // P1281 (ADR 0080): only between kin; the others trade (E3).
    const std::uint8_t grade = house_bond(world, a->members, b->members);
    if (grade == 0) return OrderResult::rejected(order_reason::kNoBond);
    const Fixed base = grade == 1 ? p.yes_grade1 : p.yes_grade2;
    const Fixed yes = std::min(base * errand_trust(world, a->members, today), Fixed::one());
    if (!rng.chance(yes)) {
        world.record_event(event_kind::kLoanRefused, a->house, b->house, loan_value::pack(want, loan_value::kErrandNo));
        return OrderResult::applied();
    }
    const auto [given, cls] = give_store(a->members, b->members.front(), std::min(can, want), kStoreMask);
    if (given <= 0) return OrderResult::rejected(order_reason::kNotPossible);
    world.record_event(event_kind::kLoan, a->house, b->house, loan_value::pack(given, cls, grade, loan_value::kOrdered));
    Debt debt;
    debt.id = next_debt_++;
    debt.settlement = sid;
    debt.lender = a->members;
    debt.borrower = b->members;
    debt.given = given;
    debt.left = given;
    debt.day = today;
    debt.grade = grade;
    debt.food_class = cls;
    ordered_.push_back(debt.id);
    debts_.push_back(std::move(debt));
    // Prestige cause 12: +2 if B has food for 4 weeks or more after it, +1 if
    // not; at most prestigio_repartir_tope a season (counted from the log).
    const std::int64_t after = b->food + b->acorns + given;
    std::int32_t gain = after >= 28 * b->need_day ? p.share_prestige : p.share_prestige_short;
    const std::int32_t start_year = world.config().start_year;
    const Season season = season_of(world.date().day_of_year);
    std::int64_t from = today;
    while (from > 0 && season_of(date_from_days(start_year, from - 1).day_of_year) == season) --from;
    std::int32_t this_season = 0;
    for (const Event& e : world.events().between(from, today)) {
        if (e.kind == event_kind::kPrestigeSpent && e.subject == sid && event_kind::prestige_cause(e.value) == prestige_code::kShare) {
            this_season -= event_kind::prestige_amount(e.value);
        }
    }
    gain = std::min(gain, std::max(0, p.share_prestige_cap - this_season));
    if (gain > 0) {
        world.record_event(event_kind::kPrestigeSpent, sid, b->house, event_kind::prestige_value(-gain, prestige_code::kShare));
    }
    return OrderResult::applied();
}

}  // namespace galsim
