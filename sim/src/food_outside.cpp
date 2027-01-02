// What the castro gives out, E4a of the economy (design docs/diseno/economia.md
// §18-§19, P1421-P1425 and P1497-P1503; ADR 0092). The proposal 115 «lo que se
// pone para fuera» with its classes 1 (a gift to a neighbour, §19.4) and 2 (a
// feast here, «convidar», §19.5).
//
// - What a house may give is what it has above its margin (A1, §18.3): the
//   floors of the barter (food_trade_detail.hpp), one definition. A house in
//   escasez, justo or suficiente of that thing puts nothing, without shame.
// - The reparto asks each house in proportion to what it may give, never more
//   than aporte_tope of it; the house that heads (A3: the most cattle a mouth
//   among those that trust you 50 or more) is asked x encabeza_parte of its
//   proportional share first, and covers what the others leave short.
// - Each house puts what it is asked x its head's character (aporte_generosa,
//   aporte_celosa), never above its cap. It is taken on the morning of the
//   departure (aporte_salida_dias after the assembly; P1498) with the state of
//   that morning: whoever no longer can, does not put; less goes out (105).
// - The arms (P1497): carriers (a load of aporte_carga_kg, a cow, or
//   aporte_cabezas_portador smaller heads; at least aporte_portadores_min) are
//   asked first of the houses that put no things. E4a only names them (the way
//   and the agenda's `llevar_fuera` come with the E4b).
// - The neighbour (§19.4): the value in days of food of their castro moves
//   their distrust, fame and kinship (event 106; the neighbours apply it the
//   same day). A gift obliges: on the first day of a season with their hunger
//   below regalo_vuelta_hambre they give back regalo_vuelta_min-max of it, to
//   the houses that put, in proportion (107); a year without it, the other
//   castros distrust them and our next gift to them counts half.
// - The prestige (modos-de-juego §4.10.2 bis): 13 by the value against what
//   the castro keeps (a gain), 15 if anything goes out while a house is in
//   escasez of food.
//
// Nothing is kept but the switch, the count and what came back (section 6 of
// the block): what each gift was, who put and whether it came back are in the
// log (104-107), read back on the first day of a season.
//
// Determinism: integers and Fixed only; the only draw is the share given back
// (stream OUTS: order, day); houses in id order.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "food_trade_detail.hpp"
#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/prestige.hpp"
#include "galsim/trade.hpp"
#include "galsim/world.hpp"

namespace galsim {

static_assert(larder_code::kScarce == 1 && larder_code::kTight == 2 && larder_code::kSpare == 5, "outside_rules::nothing_why reads them as numbers");

using namespace food_code;

namespace {

constexpr std::uint64_t kOutsideStreamTag = 0x4F555453ULL << 32;  // "OUTS"
constexpr std::uint64_t kPurposeBack = 1;                          // (order, day of the gift)
constexpr std::int64_t kOne = Fixed::kOneRaw;

// Splits `total` among the houses by `weight`, none above its `cap`: the
// floors first, what the caps leave over to the others again, and the last
// units one by one to the largest remainders (ties to the lowest index).
std::vector<std::int64_t> apportion(std::int64_t total, std::span<const std::int64_t> weight, std::span<const std::int64_t> cap) {
    const std::size_t n = weight.size();
    std::vector<std::int64_t> out(n, 0);
    std::int64_t left = total;
    for (std::size_t round = 0; round <= n && left > 0; ++round) {
        std::int64_t w = 0;
        for (std::size_t i = 0; i < n; ++i) w += out[i] < cap[i] ? std::max<std::int64_t>(0, weight[i]) : 0;
        if (w <= 0) break;
        std::int64_t given = 0;
        std::vector<std::int64_t> rest(n, -1);
        for (std::size_t i = 0; i < n; ++i) {
            if (out[i] >= cap[i] || weight[i] <= 0) continue;
            const std::int64_t want = food_classes::mul_div(left, weight[i], w);
            const std::int64_t add = std::min(want, cap[i] - out[i]);
            out[i] += add;
            given += add;
            rest[i] = want > add ? -1 : left * weight[i] % w;  // the remainder, only for those still below their cap
        }
        left -= given;
        if (given == 0 || left < static_cast<std::int64_t>(n)) {
            // The last units: one each to the largest remainders.
            while (left > 0) {
                std::size_t best = n;
                for (std::size_t i = 0; i < n; ++i) {
                    if (out[i] >= cap[i] || weight[i] <= 0) continue;
                    if (best == n || rest[i] > rest[best]) best = i;
                }
                if (best == n) break;
                ++out[best];
                --left;
                rest[best] = -1;
                bool any = false;
                for (std::size_t i = 0; i < n; ++i) any = any || (rest[i] >= 0 && out[i] < cap[i]);
                if (!any) {
                    for (std::size_t i = 0; i < n; ++i) rest[i] = out[i] < cap[i] && weight[i] > 0 ? weight[i] : -1;
                }
            }
            break;
        }
    }
    return out;
}

std::int64_t times(std::int64_t v, Fixed f) { return trade_rules::mul_fixed(v, f); }

}  // namespace

std::uint32_t FoodSystem::give_out_reason(const World& world, SettlementId settlement, std::int64_t day, std::uint8_t cls,
                                          std::int64_t neighbour, std::int64_t basket) const {
    if (!outside_ || !enabled_for(settlement) || neighbours_ == nullptr || !neighbours_->enabled()) {
        return order_reason::kNoSystemYet;
    }
    if (cls < outside_code::kGift || cls > outside_code::kLastClass) return order_reason::kInvalidParams;
    if (cls != outside_code::kGift && cls != outside_code::kFeast) return order_reason::kNoSystemYet;  // E4c, the conflicts, Fase 5
    if (neighbour < 0 || neighbour >= static_cast<std::int64_t>(neighbour_code::kCount)) return order_reason::kInvalidTarget;
    const auto code = static_cast<std::uint8_t>(neighbour);
    const std::int32_t year = date_from_days(world.config().start_year, day).year;
    if (neighbours_->neighbours().neighbours[code].kind != neighbour_code::kCastro || !neighbours_->exists(world, code, year)) {
        return order_reason::kInvalidTarget;
    }
    if (cls == outside_code::kGift) {
        const std::uint8_t good = outside_value::basket_good(basket);
        if ((good > trade_good::kBean && !trade_good::is_head(good)) || outside_value::basket_qty(basket) <= 0 ||
            basket != outside_value::basket(good, outside_value::basket_qty(basket))) {
            return order_reason::kInvalidParams;
        }
    } else {
        if (basket != 0) return order_reason::kInvalidParams;
        // §19.5 (Iria §19.15, 2): only from September to December, after the harvest.
        const std::int32_t month = month_of(date_from_days(world.config().start_year, give_out_day(day)).day_of_year) + 1;
        if (month < data_.params.feast_month_from || month > data_.params.feast_month_to) return order_reason::kNotPossible;
    }
    return order_reason::kNone;
}

FoodSystem::GiveOutPlan FoodSystem::give_out_plan(const World& world, SettlementId settlement, std::uint8_t cls,
                                                  std::int64_t neighbour, std::int64_t basket, std::int64_t day) const {
    using namespace trade_rules;
    GiveOutPlan plan;
    plan.cls = cls;
    // QA regalo R4: the day of the plan (the probe of the eve, the day of the vote).
    const std::int64_t today = day < 0 ? world.days_elapsed() : day;
    plan.reason = give_out_reason(world, settlement, today, cls, neighbour, basket);
    // The month of a feast is the vote's business: the plan is the houses'.
    if (plan.reason == order_reason::kNotPossible) plan.reason = order_reason::kNone;
    if (plan.reason != order_reason::kNone) return plan;
    plan.neighbour = static_cast<std::uint8_t>(neighbour);
    const CastroFood* castro = nullptr;
    for (const CastroFood& c : settlements_) castro = c.id == settlement ? &c : castro;
    if (castro == nullptr) {
        plan.reason = order_reason::kNoSystemYet;
        return plan;
    }
    const FoodParams& p = data_.params;
    const std::vector<HouseFood> hs = houses(world, settlement, today);
    std::vector<std::vector<PersonId>> groups;
    std::vector<PersonId> ids;
    std::int64_t people = 0;
    for (const HouseFood& h : hs) {
        groups.push_back(h.members);
        ids.push_back(h.house);
        people += static_cast<std::int64_t>(h.members.size());
    }
    detail::TradeWeek tw;
    trade_houses(world, *castro, groups, ids, tw, true, hs, today);
    // Lo justo of a vote or a probe (the houses of that time) must not reach the day's barter (as table_week).
    trade_just_.clear();
    trade_just_day_ = -1;
    const NeighbourState& their = neighbours_->state(plan.neighbour);
    const bool heads = cls == outside_code::kGift && trade_good::is_head(outside_value::basket_good(basket));
    const std::size_t species = heads ? trade_good::species_of(outside_value::basket_good(basket)) : 0;
    if (cls == outside_code::kGift) {
        plan.good = outside_value::basket_good(basket);
        const std::int64_t qty = outside_value::basket_qty(basket);
        plan.target = heads ? qty : qty * good_kcal_per_kg(plan.good);
    } else {
        plan.good = trade_good::kGrain;
        plan.guests = std::clamp<std::int32_t>(their.size / 2, 1, std::max(1, p.feast_guests_max));
        plan.target = castro->unit_kcal * (static_cast<std::int64_t>(p.feast_guest_days) * plan.guests +
                                           static_cast<std::int64_t>(p.feast_castro_days) * people);
    }
    const Fixed herd_scarce = larder_ != nullptr ? larder_->params.herd_scarce : Fixed::lit(0.25);
    const Fixed min_strength = assembly_ != nullptr ? assembly_->data().params.arms_min_strength : Fixed::lit(0.5);
    const std::int32_t trust_line = assembly_ != nullptr ? assembly_->data().params.trust_enough : 50;
    const std::span<const Person> all = world.people().all();
    std::vector<std::int64_t> herd_per_unit(hs.size(), -1);
    plan.houses.resize(hs.size());
    for (std::size_t g = 0; g < hs.size(); ++g) {
        const HouseFood& hf = hs[g];
        const detail::TradeHouse& t = tw.h[g];
        GiveOutHouse& gh = plan.houses[g];
        gh.house = hf.house;
        gh.members = hf.members;
        gh.head = assembly_ != nullptr ? assembly_->head_of(world, hf.members, today) : kNobody;
        if (gh.head == kNobody) gh.head = hf.members.front();
        larder_rules::Lines food_lines;
        food_lines.at = {std::min(hf.need_day * p.give_scarce_days, t.just()), t.just(), t.margin(), t.food.breaks[2]};
        const std::uint8_t food_state = larder_rules::state(t.free, food_lines, larder_code::kNoState, Fixed::zero());
        gh.food_scarce = food_state == larder_code::kScarce;
        plan.any_scarce = plan.any_scarce || gh.food_scarce;
        if (heads) {
            const std::int64_t level = castro->level[species];
            const std::int64_t at_level = level > 0 && hf.units_x100 > 0 ? std::min<std::int64_t>(level, std::int64_t{1} << 44) * hf.units_x100 / 100 : 0;
            larder_rules::Lines herd_lines;
            herd_lines.at = {mul_q32(at_level, herd_scarce.raw()), t.herd[species].breaks[0], t.herd[species].breaks[1],
                             t.herd[species].breaks[2]};
            gh.state = at_level > 0 ? larder_rules::state(t.heads[species], herd_lines, larder_code::kNoState, Fixed::zero())
                                    : larder_code::kNoState;
            gh.can = detail::spare_heads(t, species, 0);
            gh.cap = times(gh.can * kOne, p.give_cap) / kOne;
        } else {
            gh.state = food_state;
            gh.mask = plan.good <= kBean ? static_cast<std::uint8_t>(1U << plan.good) : detail::store_mask(t);
            gh.can = std::max<std::int64_t>(0, detail::spare_food(t, plan.good));
            gh.cap = times(gh.can, p.give_cap);
        }
        for (const PersonId id : hf.members) {
            const std::int64_t age = People::age_years(all[id - 1], today);
            if (agenda_ != nullptr && agenda_->data().capacity_for(age, Effort::Strength) >= min_strength) ++gh.arms;
        }
        // A3: the house that heads, the most cattle a mouth (by its meat and milk) among those that trust you 50 or more.
        if (assembly_ != nullptr && hf.units_x100 > 0 && assembly_->house_trust(world, gh.head, hf.members) >= trust_line) {
            std::int64_t value = 0;
            for (std::size_t k = 0; k < kSpecies; ++k) value += food_classes::mul_div(std::max<std::int64_t>(0, t.heads[k]), head_kcal(k), kOne);
            herd_per_unit[g] = food_classes::mul_div(value, 100, hf.units_x100);
        }
        plan.can_total += gh.cap;
    }
    std::size_t lead = hs.size();
    for (std::size_t g = 0; g < hs.size(); ++g) {
        if (herd_per_unit[g] > 0 && (lead == hs.size() || herd_per_unit[g] > herd_per_unit[lead])) lead = g;
    }
    // The reparto (§18.3, §18.5).
    std::int64_t can_sum = 0;
    for (const GiveOutHouse& gh : plan.houses) can_sum += gh.can;
    std::int64_t rest = plan.target;
    if (lead < hs.size()) {
        GiveOutHouse& L = plan.houses[lead];
        L.leader = true;
        if (can_sum > 0 && L.can > 0) {
            const std::int64_t proportional = food_classes::mul_div(plan.target, L.can, can_sum);
            L.asked = std::min(L.cap, heads ? (times(proportional * kOne, p.give_leader) + kOne / 2) / kOne : times(proportional, p.give_leader));
            rest -= L.asked;
        }
    }
    {
        std::vector<std::int64_t> w(hs.size()), cap(hs.size());
        for (std::size_t g = 0; g < hs.size(); ++g) {
            w[g] = g == lead ? 0 : plan.houses[g].can;
            cap[g] = g == lead ? 0 : plan.houses[g].cap;
        }
        const std::vector<std::int64_t> asked = apportion(std::max<std::int64_t>(0, rest), w, cap);
        for (std::size_t g = 0; g < hs.size(); ++g) {
            if (g != lead) plan.houses[g].asked = asked[g];
        }
    }
    for (const GiveOutHouse& gh : plan.houses) plan.asked_total += gh.asked;
    if (lead < hs.size() && plan.asked_total < plan.target) {  // the house that heads covers what is left, if it can
        GiveOutHouse& L = plan.houses[lead];
        const std::int64_t more = std::min(plan.target - plan.asked_total, L.cap - L.asked);
        L.asked += std::max<std::int64_t>(0, more);
        plan.asked_total += std::max<std::int64_t>(0, more);
    }
    // What each house says it puts («por su cuenta y uno a uno»): its character, within its cap.
    for (GiveOutHouse& gh : plan.houses) {
        if (gh.asked <= 0) continue;
        const bool generous = assembly_ == nullptr || assembly_->generosity_of(world, gh.head) >= Fixed::zero();
        const Fixed f = generous ? p.give_generous : p.give_jealous;
        const std::int64_t puts = heads ? (Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(gh.asked, 1 << 20))) * f).round_int()
                                        : times(gh.asked, f);
        gh.puts = std::clamp<std::int64_t>(puts, 0, gh.cap);
        plan.put_total += gh.puts;
    }
    // Never more than what is needed: the excess of the generous back to what they were asked.
    for (std::size_t g = 0; g < hs.size() && plan.put_total > plan.target; ++g) {
        GiveOutHouse& gh = plan.houses[g];
        const std::int64_t back = std::min(plan.put_total - plan.target, std::max<std::int64_t>(0, gh.puts - gh.asked));
        gh.puts -= back;
        plan.put_total -= back;
    }
    if (lead < hs.size() && plan.put_total < plan.target) {
        GiveOutHouse& L = plan.houses[lead];
        const std::int64_t more = std::max<std::int64_t>(0, std::min(plan.target - plan.put_total, L.cap - L.puts));
        L.puts += more;
        plan.put_total += more;
    }
    plan.missing = std::max<std::int64_t>(0, plan.target - plan.put_total);
    // AP2: the state once it has put.
    for (std::size_t g = 0; g < hs.size(); ++g) {
        GiveOutHouse& gh = plan.houses[g];
        const detail::TradeHouse& t = tw.h[g];
        if (gh.puts <= 0) {
            gh.state_after = gh.state;
        } else if (heads) {
            const std::int64_t level = castro->level[species];
            const std::int64_t at_level = std::min<std::int64_t>(level, std::int64_t{1} << 44) * hs[g].units_x100 / 100;
            larder_rules::Lines herd_lines;
            herd_lines.at = {mul_q32(at_level, herd_scarce.raw()), t.herd[species].breaks[0], t.herd[species].breaks[1],
                             t.herd[species].breaks[2]};
            gh.state_after = larder_rules::state(t.heads[species] - gh.puts * kOne, herd_lines, larder_code::kNoState, Fixed::zero());
        } else {
            larder_rules::Lines food_lines;
            food_lines.at = {std::min(hs[g].need_day * p.give_scarce_days, t.just()), t.just(), t.margin(), t.food.breaks[2]};
            gh.state_after = larder_rules::state(t.free - gh.puts, food_lines, larder_code::kNoState, Fixed::zero());
        }
    }
    // The arms (P1497): first the houses that put no things.
    {
        std::int64_t loads = 0;
        if (heads) {
            loads = species == kCattle ? plan.put_total : (plan.put_total + p.give_small_heads - 1) / std::max(1, p.give_small_heads);
        } else {
            const std::int64_t per_kg = plan.good <= trade_good::kBean ? good_kcal_per_kg(plan.good) : std::max<std::int64_t>(1, p.kcal_per_kg.floor_int());
            const std::int64_t kg = plan.put_total / std::max<std::int64_t>(1, per_kg);
            loads = (kg + p.give_load_kg - 1) / std::max(1, p.give_load_kg);
        }
        std::int32_t wanted = static_cast<std::int32_t>(std::clamp<std::int64_t>(loads, p.give_carriers_min, 40));
        if (plan.put_total <= 0) wanted = 0;
        plan.carriers = wanted;
        for (const bool putting : {false, true}) {
            bool any = true;
            while (wanted > 0 && any) {
                any = false;
                for (GiveOutHouse& gh : plan.houses) {
                    if (wanted <= 0) break;
                    if ((gh.puts > 0) != putting || gh.carries >= gh.arms) continue;
                    ++gh.carries;
                    --wanted;
                    any = true;
                }
            }
        }
        plan.carriers -= wanted;
    }
    for (GiveOutHouse& gh : plan.houses) {
        gh.word = gh.puts > 0      ? outside_rules::word(gh.puts, gh.can, p.give_some, p.give_much)
                  : gh.carries > 0 ? outside_code::kArms
                                   : outside_code::kNothing;
    }
    plan.use_kcal = heads ? plan.put_total * head_kcal(species) : plan.put_total;
    const std::int64_t per_day = std::max<std::int64_t>(1, static_cast<std::int64_t>(std::max(1, their.size)) * p.gift_kcal_person);
    plan.days_x10 = food_classes::mul_div(plan.use_kcal, 10, per_day);
    plan.target_days_x10 = food_classes::mul_div(heads ? plan.target * head_kcal(species) : plan.target, 10, per_day);
    return plan;
}

outside_value::Delivery FoodSystem::delivery_effect(const World& world, SettlementId settlement, std::uint8_t cls,
                                                    std::uint8_t neighbour, std::int64_t days_x10) const {
    const FoodParams& p = data_.params;
    outside_value::Delivery d;
    d.cls = cls;
    d.neighbour = neighbour;
    d.outcome = outside_code::kArrived;
    d.days_x10 = days_x10;
    const std::uint8_t size = outside_rules::size(days_x10, p.gift_days_small, p.gift_days_big);
    std::int32_t distrust = size == outside_rules::kSmall ? p.gift_distrust_small
                            : size == outside_rules::kGood ? p.gift_distrust_good
                                                           : p.gift_distrust_big;
    if (cls == outside_code::kFeast) distrust = static_cast<std::int32_t>(times(distrust, p.feast_factor));
    // The halvings (§19.4): a second gift to them in the year; their distrust
    // high; the last gift not returned (before any other gift to them).
    const std::int64_t today = world.days_elapsed();
    bool second = false;
    bool unreturned = false;
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - 2 * p.gift_back_days), today)) {
        if (e.subject != settlement) continue;
        if (e.kind == event_kind::kDelivery && outside_value::delivery_of(e.value).neighbour == neighbour) {
            if (today - e.day < p.gift_back_days) second = true;
            unreturned = false;
        } else if (e.kind == event_kind::kNeighbourGives && outside_value::gives_neighbour(e.value) == neighbour) {
            unreturned = outside_value::gives_what(e.value) == outside_code::kNoReturn;
        }
    }
    if (second) ++d.halves;
    // P1701: the distrust the player sees (the conflicts' grudges); without conflicts, the neighbours'.
    const std::int32_t seen = conflicts_ != nullptr && conflicts_->enabled() ? conflicts_->distrust_us(neighbour)
                              : neighbours_ != nullptr                    ? neighbours_->state(neighbour).distrust
                                                                          : 0;
    if (seen >= p.gift_distrust_high) ++d.halves;
    if (unreturned) ++d.halves;
    d.distrust = distrust >> d.halves;
    d.fame = d.distrust / 2;
    d.kinship = cls == outside_code::kFeast ? p.feast_kinship : 0;
    return d;
}

void FoodSystem::give_out_run(World& world, CastroFood& castro) {
    if (!outside_ || assembly_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const FoodParams& p = data_.params;
    const std::int64_t voted = today - p.give_departure_days;
    const bool vote_day = assembly_->is_assembly_day(world, sid, today);
    const bool out_day = voted >= 0 && assembly_->is_assembly_day(world, sid, voted);
    if (gave_day_ != today) {
        gave_.clear();
        gave_day_ = today;
    }
    if (!vote_day && !out_day) return;
    std::vector<AssemblyDecision> due;
    for (const AssemblyDecision& d : assembly_->decisions()) {
        if (d.kind != order_kind::kGiveOut || d.settlement != sid) continue;
        if (d.outcome != assembly_outcome::kPassed && d.outcome != assembly_outcome::kReduced) continue;
        if (d.day == today || d.day == voted) due.push_back(d);
    }
    for (const AssemblyDecision& d : due) {
        const auto cls = static_cast<std::uint8_t>(d.approved[0]);
        const GiveOutPlan plan = give_out_plan(world, sid, cls, d.approved[1], d.approved[2]);
        if (d.day == today && d.day != voted) {
            // The assembly passed it: does what is spare reach? (§18.3, Iria §18.12.)
            // QA regalo R4, R7: what the houses put, as the table of the vote says.
            if (plan.reason == order_reason::kNone && plan.missing > 0) {
                world.record_event(event_kind::kGiveOutShort, sid, d.order,
                                   outside_value::short_by(outside_code::kShortAtVote, plan.good, plan.missing));
            }
            if (p.give_departure_days > 0) continue;
        }
        if (d.day != voted) continue;
        // The morning of the departure (P1498).
        if (plan.reason != order_reason::kNone || plan.put_total <= 0) {
            world.record_event(event_kind::kGiveOutShort, sid, d.order,
                               outside_value::short_by(outside_code::kNoneOut, plan.good, plan.target));
            continue;
        }
        const bool heads = trade_good::is_head(plan.good);
        const std::size_t species = heads ? trade_good::species_of(plan.good) : 0;
        std::int64_t taken_kcal = 0;
        for (const GiveOutHouse& gh : plan.houses) {
            std::int64_t left = gh.puts;
            if (heads) {
                std::int64_t raw = left * kOne;
                for (const PersonId id : gh.members) {
                    if (raw <= 0) break;
                    Share& s = share(id);
                    const std::int64_t take = std::min(raw, s.heads[species]);
                    s.heads[species] -= take;
                    raw -= take;
                }
                // P1826: the heads not found are what the house did not put (before, `left` stayed whole and
                // every house was said to put nothing: «han puesto: .»).
                left = raw > 0 ? (raw + kOne - 1) / kOne : 0;
            } else {
                // The grain of a crop, or (a feast) grain and beans without the seed kept for the sowing.
                const std::uint8_t mask = gh.mask;
                for (const PersonId id : gh.members) {
                    if (left <= 0) break;
                    Share& s = share(id);
                    const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), mask);
                    s.food -= taken;
                    left -= taken;
                    taken_kcal += taken;
                }
            }
            world.record_event(event_kind::kGiveOutShare, gh.house, d.order,
                               outside_value::share(plan.good, gh.word, gh.leader, gh.carries, gh.puts - std::max<std::int64_t>(0, left),
                                                    gh.asked, gh.state));
        }
        castro.ledger.feasts += taken_kcal;
        if (plan.missing > 0) {
            world.record_event(event_kind::kGiveOutShort, sid, d.order, outside_value::short_by(outside_code::kLessOut, plan.good, plan.missing));
        }
        const outside_value::Delivery effect = delivery_effect(world, sid, cls, plan.neighbour, plan.days_x10);
        // The prestige (modos-de-juego §4.10.2 bis): 13 a gain by what it is
        // worth against what the castro keeps; half for the second to them in
        // the year; prestigio_regalo_tope in 365 days. 15 if a house is in escasez.
        if (prestige_ != nullptr && prestige_->enabled_for(sid)) {
            const std::int64_t stores = std::max<std::int64_t>(1, castro.ledger.stores());
            const auto at_least = [&](Fixed share) { return plan.use_kcal >= times(stores, share); };
            std::int32_t gain = at_least(p.gift_prestige_share3)   ? p.gift_prestige3
                                : at_least(p.gift_prestige_share2) ? p.gift_prestige2
                                : at_least(p.gift_prestige_share1) ? p.gift_prestige1
                                                                   : 0;
            if (effect.halves > 0 && gain > 0) gain /= 2;  // [→ Roi] every halving of the distrust halves it once
            std::int32_t got = 0;
            for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - 364), today)) {
                if (e.kind == event_kind::kPrestigeSpent && e.subject == sid && event_kind::prestige_cause(e.value) == prestige_code::kGiftOut) {
                    got -= event_kind::prestige_amount(e.value);
                }
            }
            gain = std::min(gain, std::max(0, p.gift_prestige_cap - got));
            if (gain > 0) world.record_event(event_kind::kPrestigeSpent, sid, 0, event_kind::prestige_value(-gain, prestige_code::kGiftOut));
            if (plan.any_scarce && p.gift_hoard > 0) {
                world.record_event(event_kind::kPrestigeSpent, sid, 0, event_kind::prestige_value(p.gift_hoard, prestige_code::kHoarding));
            }
        }
        world.record_event(event_kind::kDelivery, sid, d.order, outside_value::delivery(effect));
        ++give_outs_;
        gave_.push_back(plan);
    }
}

void FoodSystem::give_back(World& world, CastroFood& castro) {
    if (!outside_ || neighbours_ == nullptr || !neighbours_->enabled() || give_outs_ == 0) return;
    const std::int32_t doy = world.date().day_of_year;
    if (season_of(doy) == season_of((doy + kDaysPerYear - 1) % kDaysPerYear)) return;
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    struct Pending {
        OrderId order = kNoOrder;
        std::int64_t day = 0;
        std::uint8_t neighbour = 0;
    };
    std::vector<Pending> pending;
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - p.gift_back_days - 120), today - 1)) {
        if (e.subject != sid) continue;
        if (e.kind == event_kind::kDelivery) {
            const outside_value::Delivery d = outside_value::delivery_of(e.value);
            if (d.cls == outside_code::kGift && d.outcome == outside_code::kArrived) {
                pending.push_back(Pending{static_cast<OrderId>(e.object), e.day, d.neighbour});
            }
        } else if (e.kind == event_kind::kNeighbourGives) {
            std::erase_if(pending, [&](const Pending& g) { return g.order == e.object; });
        }
    }
    if (pending.empty()) return;
    const std::span<const Person> all = world.people().all();
    const auto holder_of = [&](PersonId house) {
        if (house != kNobody && house <= shares_.size() && !all[house - 1].is_dead() && all[house - 1].home == sid) return house;
        for (const PersonId q : world.people().living()) {
            if (q <= shares_.size() && shares_[q - 1].house == house && all[q - 1].home == sid) return q;
        }
        return kNobody;
    };
    for (const Pending& g : pending) {
        if (today - g.day > p.gift_back_days) {
            world.record_event(event_kind::kNeighbourGives, sid, g.order,
                               outside_value::gives(outside_code::kNoReturn, g.neighbour, trade_good::kNone, 0, p.gift_unreturned_distrust));
            continue;
        }
        if (neighbours_->state(g.neighbour).hunger >= p.gift_back_hunger) continue;
        // Who put, and how much (the 104 of the gift's day).
        std::vector<PersonId> who;
        std::vector<std::int64_t> put;
        std::uint8_t good = trade_good::kNone;
        for (const Event& e : world.events().between(g.day, g.day)) {
            if (e.kind != event_kind::kGiveOutShare || e.object != g.order || outside_value::share_put(e.value) <= 0) continue;
            who.push_back(static_cast<PersonId>(e.subject));
            put.push_back(outside_value::share_put(e.value));
            good = outside_value::share_good(e.value);
        }
        std::int64_t total = 0;
        for (const std::int64_t v : put) total += v;
        if (total <= 0) continue;
        Rng rng = world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kOutsideStreamTag | kPurposeBack), g.order), static_cast<std::uint64_t>(g.day)));
        const Fixed f = p.gift_back_min + rng.uniform_fixed() * (p.gift_back_max - p.gift_back_min);
        std::uint8_t back_good = good;
        std::int64_t back = 0;
        if (trade_good::is_head(good)) {
            back = times(total * kOne, f) / kOne;
            if (back <= 0) {  // a head does not split: its worth in grain
                back_good = trade_good::kGrain;
                back = times(total * head_kcal(trade_good::species_of(good)), f);
            }
        } else {
            back = times(total, f);
        }
        if (back <= 0) continue;
        const std::vector<std::int64_t> parts = apportion(back, put, std::vector<std::int64_t>(put.size(), back));
        // A house that put and is no longer here: its part to the house of the first one that is.
        std::vector<PersonId> holders(who.size(), kNobody);
        std::size_t first_here = who.size();
        for (std::size_t i = 0; i < who.size(); ++i) {
            holders[i] = holder_of(who[i]);
            if (holders[i] != kNobody && first_here == who.size()) first_here = i;
        }
        if (first_here == who.size()) continue;  // nobody of those who put is left: nothing comes back to anyone
        std::vector<std::int64_t> to(parts);
        for (std::size_t i = 0; i < who.size(); ++i) {
            if (holders[i] == kNobody && i != first_here) {
                to[first_here] += to[i];
                to[i] = 0;
            }
        }
        std::int64_t given = 0;
        for (std::size_t i = 0; i < who.size(); ++i) {
            const PersonId holder = holders[i];
            if (holder == kNobody || to[i] <= 0) continue;
            const std::int64_t part = to[i];
            Share& s = share(holder);
            if (trade_good::is_head(back_good)) {
                s.heads[trade_good::species_of(back_good)] += part * kOne;
            } else {
                s.food += part;
                if (back_good <= kBean) {
                    s.classes[back_good] += part;
                } else {
                    food_classes::add_mix(s.classes, part, founding_mix());
                }
                castro.ledger.received += part;
            }
            given += part;
        }
        if (given <= 0) continue;
        world.record_event(event_kind::kNeighbourGives, sid, g.order, outside_value::gives(outside_code::kReturned, g.neighbour, back_good, given, 0));
    }
}

}  // namespace galsim
