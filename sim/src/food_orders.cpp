// The economy's orders (E2d, economia.md §16.5-§16.7; ADR 0079). El común:
// 900 «ask house A to lend to house B», 901 «open the reserve to house B» and
// 902 «ask house A to forgive house B». Una vida (§16.6): 903 her house asks
// another, 904 her house gives back now, 905 her answer to a house that asks
// hers (kept for the lending of the day) and 906 her house forgives. Applied
// when their day begins, before any system's day: what they move is what the
// shares hold at the end of yesterday.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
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
    const SownFloor floor = sown_floor(world, sid, house.members, house.area_m2, &house.heads, nullptr, 0, nullptr, today);
    return std::max(need * to_harvest - floor.kcal - floor.milk - floor.meat, need * min_days);
}

bool FoodSystem::reaches_harvest(const World& world, SettlementId sid, const HouseFood& house) const {
    if (house.need_day <= 0) return true;
    const std::int64_t today = world.days_elapsed();
    const std::int64_t days = next_harvest_day(world, today) - today;
    const std::int32_t min_days = larder_ != nullptr ? larder_->params.min_food_days : 14;
    const SownFloor floor = sown_floor(world, sid, house.members, house.area_m2, &house.heads, nullptr);
    const std::int64_t to_harvest = house.need_day * days - floor.kcal - floor.milk - floor.meat;
    const std::int64_t reach = days < min_days ? std::max<std::int64_t>(0, to_harvest) : std::max(to_harvest, house.need_day * min_days);
    return house.food + house.acorns >= reach;
}

bool FoodSystem::house_short(const World& world, PersonId person, PersonId* house) const {
    const std::span<const Person> all = world.people().all();
    if (person == kNobody || person > all.size() || agenda_ == nullptr) return false;
    const SettlementId sid = all[person - 1].home;
    if (!enabled_for(sid)) return false;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> house_of = provisional_households(world, agenda_->data().params, demography_, today);
    const PersonId h = person <= house_of.size() ? house_of[person - 1] : kNobody;
    if (h == kNobody) return false;
    std::vector<PersonId> members;
    for (const PersonId id : world.people().living()) {
        if (id <= house_of.size() && house_of[id - 1] == h && all[id - 1].home == sid) members.push_back(id);
    }
    if (members.empty()) return false;
    const HouseFood food = group(world, members, today);
    if (house != nullptr) *house = h;
    return !reaches_harvest(world, sid, food);
}

std::int64_t FoodSystem::lend_can(const World& world, SettlementId sid, const HouseFood& a, const HouseFood& b, std::size_t crop) const {
    if (&a == &b || a.house == b.house || house_bond(world, a.members, b.members) == 0) return 0;  // P1281: only between kin
    const std::int64_t above = a.food + a.acorns - just_kcal(world, sid, a, world.days_elapsed());
    if (crop < kCrops) {
        // P1538: the grain of that crop above its own seed and margin (P1067), never below its lo justo.
        const std::int64_t want = seed_lack(world, sid, b, crop);
        return want <= 0 ? 0 : std::max<std::int64_t>(0, std::min({above, seed_lack_spare(world, sid, a, crop).second, want}));
    }
    std::int64_t store = 0;
    for (std::size_t k = 0; k < kClasses; ++k) {
        if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) store += std::max<std::int64_t>(0, a.classes[k]);
    }
    return std::max<std::int64_t>(0, std::min(above, store));
}

PersonId FoodSystem::lend_suggestion(const World& world, SettlementId sid, std::span<const HouseFood> hs, PersonId b, std::size_t crop) const {
    const HouseFood* to = nullptr;
    for (const HouseFood& h : hs) to = h.house == b ? &h : to;
    if (to == nullptr) return kNobody;
    PersonId best = kNobody;
    std::int64_t most = 0;
    for (const HouseFood& h : hs) {
        if (&h == to) continue;
        const std::int64_t can = lend_can(world, sid, h, *to, crop);
        if (can > most) {
            most = can;
            best = h.house;
        }
    }
    return best;
}

bool FoodSystem::in_seed_ask_window(const World& world, std::size_t crop) const {
    return seed_ask_until(crop, world.date().day_of_year) >= 0;  // as lend_week's step 3
}

std::int32_t FoodSystem::seed_ask_until(std::size_t crop, std::int32_t day_of_year) const noexcept {
    const FoodParams& p = data_.params;
    if (p.seed_ask_days <= 0 || crop >= kCrops) return -1;
    const std::int32_t sow = crop == kBean ? p.day_sow_beans : crop == kMillet || crop == kFoxtail ? p.day_sow_millets : p.day_sow_winter;
    const std::int32_t until = (sow - day_of_year + kDaysPerYear) % kDaysPerYear;
    return until > 0 && until <= p.seed_ask_days ? until : -1;
}

bool FoodSystem::reserve_possible(const World& world, SettlementId sid, std::span<const HouseFood> hs, PersonId b) const {
    std::int64_t kept = 0;
    for (const HouseFood& h : hs) kept += h.house == b ? 0 : std::max<std::int64_t>(0, h.reserve);
    return kept > 0 && prestige_ != nullptr &&
           prestige_->can_spend(world, sid, data_.params.reserve_cost, prestige_code::kHeard) == order_reason::kNone;
}

std::int64_t FoodSystem::margin_line(std::int64_t just, std::int64_t need_day, std::int64_t reserve_weeks) const {
    const Fixed food_margin = larder_ != nullptr ? larder_->params.food_margin : Fixed::lit(0.25);
    return just + std::max(food_classes::mul_div(just, food_margin.raw(), std::int64_t{1} << Fixed::kFracBits),
                           reserve_weeks * 7 * need_day);
}

CastroCover FoodSystem::cover_today(const World& world, SettlementId settlement, bool with_could) const {
    CastroCover out;
    const std::vector<HouseFood> hs = houses_processed(world, settlement);
    if (hs.empty()) return out;
    const std::int64_t today = world.days_elapsed();
    const std::optional<std::array<std::int64_t, 3>> n106 = norm_in_force(order_kind::kHarvestStore, settlement, today);
    const std::int64_t reserve_weeks = n106 ? (*n106)[0] : 0;
    const std::int64_t loan = static_cast<std::int64_t>(data_.params.loan_weeks) * 7;
    const std::size_t n = hs.size();
    out.house.resize(n);
    out.members.resize(n);
    out.need_day.resize(n);
    out.free.resize(n);
    out.reserve.resize(n);
    out.just.resize(n);
    out.margin.resize(n);
    out.spare.resize(n);
    out.gap.resize(n);
    for (std::size_t g = 0; g < n; ++g) {
        const HouseFood& h = hs[g];
        out.house[g] = h.house;
        out.members[g] = h.members;
        out.need_day[g] = h.need_day;
        out.free[g] = h.food + h.acorns;
        out.reserve[g] = std::max<std::int64_t>(0, h.reserve);
        out.just[g] = just_kcal(world, settlement, h, today);
        out.margin[g] = margin_line(out.just[g], h.need_day, reserve_weeks);
        std::int64_t store = 0;
        for (std::size_t k = 0; k < kClasses; ++k) {
            if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) store += std::max<std::int64_t>(0, h.classes[k]);
        }
        out.spare[g] = std::max<std::int64_t>(0, std::min(h.food - out.margin[g], store));
        out.gap[g] = out.free[g] < out.just[g] ? std::min(out.just[g] - out.free[g], loan * h.need_day) : 0;
    }
    if (!with_could) return out;
    out.hungry.assign(n, 0);
    out.could.assign(n, 0);
    Bonds bonds(*this, world, out.members);
    for (std::size_t g = 0; g < n; ++g) {
        for (const PersonId id : out.members[g]) {
            if (hunger_of(id) >= data_.params.hunger_low_days) out.hungry[g] = 1;
        }
        for (std::size_t d = 0; d < n; ++d) {
            if (d == g) continue;
            if (out.hungry[g] != 0) out.could[g] += out.reserve[d];
            if (out.spare[d] > 0 && bonds.grade(g, d) != 0) out.could[g] += out.spare[d];
        }
    }
    return out;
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

// Prestige cause 12: +2 if the house has food for 4 weeks or more after it,
// +1 if not; at most prestigio_repartir_tope a season (counted from the log).
void FoodSystem::share_prestige(World& world, SettlementId sid, const HouseFood& to, std::int64_t given) {
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::int64_t after = to.food + to.acorns + given;
    std::int32_t gain = after >= 28 * to.need_day ? p.share_prestige : p.share_prestige_short;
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
        world.record_event(event_kind::kPrestigeSpent, sid, to.house, event_kind::prestige_value(-gain, prestige_code::kShare));
    }
}

// 901 «Abre la reserva a la casa B» (§16.5): from the reserve set aside by
// the other houses (norm 106), in proportion to what each keeps, up to p1
// weeks of B's need; the debt is with the castro (no lender) and goes back to
// the reserves when B can pay it, with the same rules. Costs
// coste_abrir_reserva of prestige (P1317) and gives cause 12.
OrderResult FoodSystem::open_reserve(World& world, const Order& order) {
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const auto sid = static_cast<SettlementId>(order.target);
    if (!enabled_for(sid) || order.params[0] < 1 || static_cast<std::size_t>(order.params[0]) > all.size()) {
        return OrderResult::rejected(order_reason::kInvalidTarget);
    }
    const Person& who = all[static_cast<std::size_t>(order.params[0]) - 1];
    if (who.is_dead() || who.home != sid) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::int64_t weeks = order.params[1];
    if (weeks < 1 || weeks > 8 || order.params[2] != 0 || order.params[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
    if (prestige_ == nullptr) return OrderResult::rejected(order_reason::kNotPossible);
    if (const std::uint32_t why = prestige_->can_spend(world, sid, p.reserve_cost, prestige_code::kHeard); why != order_reason::kNone) {
        return OrderResult::rejected(why);
    }
    const std::vector<HouseFood> hs = houses(world, sid);
    const HouseFood* b = nullptr;
    for (const HouseFood& h : hs) {
        if (std::find(h.members.begin(), h.members.end(), static_cast<PersonId>(order.params[0])) != h.members.end()) b = &h;
    }
    if (b == nullptr) return OrderResult::rejected(order_reason::kInvalidTarget);
    std::int64_t total = 0;
    for (const HouseFood& h : hs) total += &h == b ? 0 : h.reserve;
    const std::int64_t want = weeks * 7 * b->need_day;
    if (total <= 0 || want <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // nothing set aside
    const std::int64_t take = std::min(want, total);
    // Each house its part (floor), the remainder from the first ones with something left.
    std::vector<std::int64_t> part(hs.size(), 0);
    std::int64_t placed = 0;
    for (std::size_t i = 0; i < hs.size(); ++i) {
        if (&hs[i] == b || hs[i].reserve <= 0) continue;
        part[i] = food_classes::mul_div(take, hs[i].reserve, total);
        placed += part[i];
    }
    for (std::size_t i = 0; i < hs.size() && placed < take; ++i) {
        if (&hs[i] == b) continue;
        const std::int64_t more = std::min(take - placed, hs[i].reserve - part[i]);
        if (more > 0) {
            part[i] += more;
            placed += more;
        }
    }
    food_classes::Classes grain_mix = founding_mix();
    for (std::size_t k = 0; k < kClasses; ++k) {
        if (((static_cast<unsigned>(kGrainMask) >> k) & 1U) == 0) grain_mix[k] = 0;
    }
    Share& r = share(b->members.front());
    for (std::size_t i = 0; i < hs.size(); ++i) {
        std::int64_t left = part[i];
        for (const PersonId id : hs[i].members) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = std::min(s.reserve, left);
            s.reserve -= taken;
            left -= taken;
        }
        part[i] -= left;
    }
    std::int64_t given = 0;
    for (const std::int64_t v : part) given += v;
    if (given <= 0) return OrderResult::rejected(order_reason::kNotPossible);
    r.food += given;
    food_classes::add_mix(r.classes, given, grain_mix);
    std::size_t main = 0;
    for (std::size_t k = 1; k < kClasses; ++k) main = grain_mix[k] > grain_mix[main] ? k : main;
    world.record_event(event_kind::kLoan, 0, b->house, loan_value::pack(given, static_cast<std::uint8_t>(main), 0, loan_value::kReserve));
    world.record_event(event_kind::kPrestigeSpent, sid, b->house, event_kind::prestige_value(p.reserve_cost, prestige_code::kOpenReserve));
    Debt debt;
    debt.id = next_debt_++;
    debt.settlement = sid;
    debt.borrower = b->members;  // no lender: the castro's reserve
    debt.given = given;
    debt.left = given;
    debt.day = today;
    debt.grade = 0;
    debt.food_class = static_cast<std::uint8_t>(main);
    debts_.push_back(std::move(debt));
    share_prestige(world, sid, *b, given);
    return OrderResult::applied();
}

// Una vida's orders (§16.6): only from the led person, in her castro.
OrderResult FoodSystem::life_order(World& world, const Order& order) {
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    if (life_ == nullptr || life_->mode() != play_mode::kLife || order.target == kNobody || order.target != life_->led()) {
        return OrderResult::rejected(order_reason::kNotInMode);
    }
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
    const HouseFood* mine = house_with(order.target);
    const HouseFood* other = house_with(static_cast<PersonId>(order.params[0]));
    if (mine == nullptr || other == nullptr || mine == other) return OrderResult::rejected(order_reason::kInvalidTarget);
    const bool decides = heads_house(world, order.target, mine->members);
    const auto meets = [](std::span<const PersonId> v, std::span<const PersonId> m) {
        return std::any_of(v.begin(), v.end(), [&](PersonId q) { return std::find(m.begin(), m.end(), q) != m.end(); });
    };
    const auto store_of = [&](const HouseFood& h) {
        std::int64_t sum = 0;
        for (std::size_t k = 0; k < kClasses; ++k) {
            if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) sum += std::max<std::int64_t>(0, h.classes[k]);
        }
        return sum;
    };

    if (order.kind == order_kind::kLifeLendAnswer) {
        // 905: p0 a person of the house that asks, p1 0 no / 1 the half / 2 yes (or, if she does not
        // head her house, 0 «no les daría» / 1 nothing / 2 «les dejaría algo»). For today's lending.
        if (order.params[1] < 0 || order.params[1] > 2 || order.params[2] != 0 || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        if (lend_answers_day_ != today) {
            lend_answers_.clear();
            lend_answers_day_ = today;
        }
        std::erase_if(lend_answers_, [&](const LendAnswer& a) {
            return std::find(other->members.begin(), other->members.end(), a.asker) != other->members.end();
        });
        lend_answers_.push_back(LendAnswer{static_cast<PersonId>(order.params[0]), static_cast<std::uint8_t>(order.params[1])});
        return OrderResult::applied();
    }

    if (order.kind == order_kind::kLifeForgive) {
        // 906: her house forgives all that the other owes it (94 «perdonada»).
        if (order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        if (!decides) return OrderResult::rejected(order_reason::kDeclined);  // the head of her house decides
        const std::size_t before = debts_.size();
        std::erase_if(debts_, [&](const Debt& d) {
            if (d.settlement != sid || d.lender.empty() || !meets(d.borrower, other->members) || !meets(d.lender, mine->members)) return false;
            world.record_event(event_kind::kDebtForgiven, mine->house, other->house, loan_value::pack(d.left, loan_value::kForgiven));
            return true;
        });
        if (debts_.size() == before) return OrderResult::rejected(order_reason::kNotPossible);  // nothing owed
        std::erase_if(ordered_, [&](std::uint32_t id) {
            return std::none_of(debts_.begin(), debts_.end(), [&](const Debt& d) { return d.id == id; });
        });
        return OrderResult::applied();
    }

    if (order.kind == order_kind::kLifeRepay) {
        // 904: her house gives back now p1 % of what it owes the other, as much as it has above
        // dias_minimos_comida days of its food; in grain and beans. 92 with kByYou (trust, §16.6).
        if (order.params[1] < 1 || order.params[1] > 100 || order.params[2] != 0 || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        if (!decides) return OrderResult::rejected(order_reason::kDeclined);
        std::int64_t owed = 0;
        for (const Debt& d : debts_) {
            if (d.settlement == sid && !d.lender.empty() && meets(d.borrower, mine->members) && meets(d.lender, other->members)) owed += d.left;
        }
        if (owed <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // owes nothing there
        const std::int32_t min_days = larder_ != nullptr ? larder_->params.min_food_days : 14;
        std::int64_t can = std::min(mine->food + mine->acorns - min_days * mine->need_day, store_of(*mine));
        can = std::min(can, food_classes::mul_div(owed, order.params[1], 100) + (order.params[1] == 100 ? 0 : 1));
        can = std::min(can, owed);
        if (can <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // nothing to give without going short
        std::vector<Debt> kept;
        kept.reserve(debts_.size());
        for (Debt& d : debts_) {
            if (can <= 0 || d.settlement != sid || d.lender.empty() || !meets(d.borrower, mine->members) || !meets(d.lender, other->members)) {
                kept.push_back(std::move(d));
                continue;
            }
            const std::int64_t paid = give_store(mine->members, other->members.front(), std::min(can, d.left), kStoreMask).first;
            can -= paid;
            d.left -= paid;
            if (paid > 0) {
                const bool in_time = today - d.day <= p.loan_term_days;
                const auto flags = static_cast<std::uint8_t>((in_time ? loan_value::kInTime : 0) | (d.left == 0 ? loan_value::kAll : 0) |
                                                             loan_value::kByYou);
                world.record_event(event_kind::kRepaid, mine->house, other->house, loan_value::pack(paid, flags));
            }
            if (d.left == 0) {
                repaid_.push_back(RepaidBond{other->members, mine->members, today});
                continue;
            }
            if (paid <= 0) can = 0;  // the shares are empty
            kept.push_back(std::move(d));
        }
        debts_ = std::move(kept);
        std::erase_if(ordered_, [&](std::uint32_t id) {
            return std::none_of(debts_.begin(), debts_.end(), [&](const Debt& d) { return d.id == id; });
        });
        return OrderResult::applied();
    }

    if (order.kind != order_kind::kLifeAskLoan) return OrderResult::not_mine();
    // 903: her house asks the other for p1 weeks of its need (p2 = 0), or for the seed of a crop
    // (p2 = crop + 1, what it lacks of it); the other answers with the rule of §16.4. If she does
    // not head her house, the head asks only if it is short (below lo justo, or of that seed).
    const std::int64_t weeks = order.params[1];
    const std::int64_t crop_p = order.params[2];
    if (weeks < 1 || weeks > 8 || crop_p < 0 || crop_p > static_cast<std::int64_t>(kCrops) || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const bool seed = crop_p > 0;
    const std::size_t crop = seed ? static_cast<std::size_t>(crop_p - 1) : 0;
    std::int64_t want = weeks * 7 * mine->need_day;
    if (seed) want = seed_lack_spare(world, sid, *mine, crop).first;
    if (want <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // no seed missing
    if (!decides && !seed && mine->food + mine->acorns >= just_kcal(world, sid, *mine, today)) {
        return OrderResult::rejected(order_reason::kDeclined);  // the head sees no need
    }
    // P1281 (ADR 0080): only between kin; the others trade (E3).
    const std::uint8_t grade = house_bond(world, mine->members, other->members);
    if (grade == 0) return OrderResult::rejected(order_reason::kNoBond);
    const auto refuse = [&](std::uint8_t why) {
        waits_.push_back(AskWait{mine->house, other->house, today});
        world.record_event(event_kind::kLoanRefused, other->house, mine->house, loan_value::pack(want, why));
        return OrderResult::applied();
    };
    // §16.6: a house hers said no to (905) says no to hers for reciprocidad_dias.
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - p.refused_days), today - 1)) {
        if (e.kind == event_kind::kLoanRefused && loan_value::field(e.value, 0) == loan_value::kYouSaidNo &&
            std::find(mine->members.begin(), mine->members.end(), static_cast<PersonId>(e.subject)) != mine->members.end() &&
            std::find(other->members.begin(), other->members.end(), static_cast<PersonId>(e.object)) != other->members.end()) {
            return refuse(loan_value::kRefusedBefore);
        }
    }
    bool overdue_any = false;
    for (const Debt& d : debts_) {
        if (d.settlement != sid || !d.overdue || !meets(d.borrower, mine->members)) continue;
        if (!d.lender.empty() && meets(d.lender, other->members)) return refuse(loan_value::kOverdueHere);
        overdue_any = true;
    }
    // What the other can give: grade 1 above lo justo x (1 + histeresis), grade 2 above its margin
    // (P1233, the lending's line); the seed, its grain of the crop above its own seed (P1067).
    const std::int64_t just_o = just_kcal(world, sid, *other, today);
    std::int64_t spare = 0;
    if (seed) {
        spare = std::min(other->food + other->acorns - just_o, seed_lack_spare(world, sid, *other, crop).second);
    } else {
        const Fixed hysteresis = larder_ != nullptr ? larder_->params.hysteresis : Fixed::lit(0.05);
        const std::optional<std::array<std::int64_t, 3>> n106 = norm_in_force(order_kind::kHarvestStore, sid, today);
        const std::int64_t line = grade == 1 ? just_o + food_classes::mul_div(just_o, hysteresis.raw(), std::int64_t{1} << Fixed::kFracBits)
                                             : margin_line(just_o, other->need_day, n106 ? (*n106)[0] : 0);
        spare = std::min(other->food - line, store_of(*other));
    }
    if (spare <= 0) return refuse(loan_value::kNoSpare);
    Fixed yes = grade == 1 ? p.yes_grade1 : p.yes_grade2;
    if (assembly_ != nullptr) {
        const Fixed generosity = assembly_->generosity_of(world, assembly_->head_of(world, other->members, today));
        yes = yes * (generosity >= Fixed::zero() ? p.generous_factor : p.jealous_factor);
    }
    if (overdue_any) yes = yes * p.yes_overdue;
    if (!world.stream(order_key(order.id, static_cast<std::uint64_t>(today))).chance(std::min(yes, Fixed::one()))) {
        return refuse(loan_value::kSaidNo);
    }
    const auto mask = seed ? static_cast<std::uint8_t>(1U << crop) : kStoreMask;
    const auto [given, cls] = give_store(other->members, mine->members.front(), std::min(spare, want), mask);
    if (given <= 0) return refuse(loan_value::kNoSpare);
    waits_.push_back(AskWait{mine->house, other->house, today});
    world.record_event(event_kind::kLoan, other->house, mine->house,
                       loan_value::pack(given, cls, grade, seed ? loan_value::kSeed : loan_value::kLife));
    Debt debt;
    debt.id = next_debt_++;
    debt.settlement = sid;
    debt.lender = other->members;
    debt.borrower = mine->members;
    debt.given = given;
    debt.left = given;
    debt.day = today;
    debt.grade = grade;
    debt.food_class = cls;
    debts_.push_back(std::move(debt));
    return OrderResult::applied();
}

OrderResult FoodSystem::economy_order(World& world, const Order& order) {
    if (order_kind::is_trade(order.kind)) return trade_order(world, order);  // E3c (food_trade.cpp)
    if (order.kind == order_kind::kOpenReserve) return open_reserve(world, order);
    if (order.kind >= order_kind::kLifeAskLoan && order.kind <= order_kind::kLifeForgive) return life_order(world, order);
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
    // player's lever and risk), as much as p1 weeks of B's need; with p2 =
    // crop + 1 (P1538), the seed of that crop B lacks (p1 is then 0).
    const std::int64_t weeks = order.params[1];
    const std::int64_t crop_p = order.params[2];
    if (crop_p < 0 || crop_p > static_cast<std::int64_t>(kCrops) || order.params[3] != 0 ||
        (crop_p == 0 ? weeks < 1 || weeks > 8 : weeks != 0)) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const bool seed = crop_p > 0;
    const std::size_t crop = seed ? static_cast<std::size_t>(crop_p - 1) : kCrops;
    // P1281 (ADR 0080): only between kin; the others trade (E3).
    const std::uint8_t grade = house_bond(world, a->members, b->members);
    if (grade == 0) return OrderResult::rejected(order_reason::kNoBond);
    const std::int64_t can = lend_can(world, sid, *a, *b, crop);
    if (can <= 0) return OrderResult::rejected(order_reason::kNotPossible);  // the sure «no» (§16.5)
    const std::int64_t want = seed ? can : weeks * 7 * b->need_day;
    if (want <= 0) return OrderResult::rejected(order_reason::kNotPossible);
    const Fixed base = grade == 1 ? p.yes_grade1 : p.yes_grade2;
    const Fixed yes = std::min(base * errand_trust(world, a->members, today), Fixed::one());
    if (!rng.chance(yes)) {
        world.record_event(event_kind::kLoanRefused, a->house, b->house, loan_value::pack(want, loan_value::kErrandNo));
        return OrderResult::applied();
    }
    const auto mask = seed ? static_cast<std::uint8_t>(1U << crop) : kStoreMask;
    const auto [given, cls] = give_store(a->members, b->members.front(), std::min(can, want), mask);
    if (given <= 0) return OrderResult::rejected(order_reason::kNotPossible);
    world.record_event(event_kind::kLoan, a->house, b->house,
                       loan_value::pack(given, cls, grade, seed ? loan_value::kOrderedSeed : loan_value::kOrdered));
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
    share_prestige(world, sid, *b, given);
    return OrderResult::applied();
}

}  // namespace galsim
