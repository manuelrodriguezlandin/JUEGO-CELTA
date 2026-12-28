// Help and debt between kin, E2c-2 of the economy (design docs/diseno/economia.md
// §16.4, P1066-P1074, P1138; ADR 0079). Once a week (the day % 7 == 0) every
// castro with food reviews its debts (paid back, due, forgiven) and then the
// houses short of food ask their kin for grain and beans. Food moves between
// the shares of the houses: the castro's ledger never changes.
//
// Determinism: integers and Fixed only; the only draws come from the stream
// LEND (house that asks or pays back, day); houses in id order.

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/trade.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/prestige.hpp"

namespace galsim {

using namespace food_code;

namespace {

constexpr std::uint64_t kLendStreamTag = 0x4C454E44ULL << 32;  // "LEND"
constexpr std::uint64_t kPurposeAsk = 1;     // (house that asks, day)
constexpr std::uint64_t kPurposeRepay = 2;   // (debt id, day)
constexpr std::uint64_t kPurposeSeed = 3;    // (house that asks + crop << 40, day)

std::uint64_t lend_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kLendStreamTag | purpose), a), b);
}

bool shares_member(std::span<const PersonId> a, std::span<const PersonId> b) {
    for (const PersonId x : a) {
        if (std::find(b.begin(), b.end(), x) != b.end()) return true;
    }
    return false;
}

}  // namespace

std::uint8_t FoodSystem::house_bond(const World& world, std::span<const PersonId> a, std::span<const PersonId> b) const {
    if (a.empty() || b.empty() || assembly_ == nullptr) return 0;
    const std::int64_t today = world.days_elapsed();
    const PersonId head_a = assembly_->head_of(world, a, today);
    const PersonId head_b = assembly_->head_of(world, b, today);
    if (head_a == kNobody || head_b == kNobody) return 0;
    if (assembly_->related_houses(world, head_a, head_b)) return 1;
    const auto pair_of = [&](PersonId head) {
        return std::array<PersonId, 2>{head, demography_ != nullptr ? demography_->partner_of(head) : kNobody};
    };
    const std::array<PersonId, 2> pa = pair_of(head_a);
    const std::array<PersonId, 2> pb = pair_of(head_b);
    const int generations = data_.params.kin_grade2;
    for (const PersonId x : pa) {
        for (const PersonId y : pb) {
            if (x == kNobody || y == kNobody) continue;
            const std::optional<Kinship> link = kinship(world.people(), x, y, generations);
            if (link && link->up_a + link->up_b <= generations) return 2;
        }
    }
    // P1138: consuegros, a child of one head (or partner) partnered with a
    // child of the other. Only the castro's living people (a few dozen).
    if (demography_ != nullptr) {
        const std::span<const Person> all = world.people().all();
        const SettlementId home = all[a.front() - 1].home;
        const auto child_of = [&](const Person& q, const std::array<PersonId, 2>& parents) {
            return (q.mother != kNobody && (q.mother == parents[0] || q.mother == parents[1])) ||
                   (q.father != kNobody && (q.father == parents[0] || q.father == parents[1]));
        };
        // The living children of the head and partner (the same set as the
        // living people with a parent in pa), from the derived index (ADR 0029).
        const auto in_law = [&](PersonId x) {
            const Person& q = all[x - 1];
            if (q.is_dead() || q.home != home || !child_of(q, pa)) return false;
            const PersonId partner = demography_->partner_of(x);
            return partner != kNobody && partner <= all.size() && child_of(all[partner - 1], pb);
        };
        refresh_children(world);
        bool found = false;
        for (const PersonId parent : pa) {
            if (found || parent == kNobody || parent > children_.size()) continue;
            for (const PersonId x : children_[parent - 1]) {
                if (in_law(x)) {
                    found = true;
                    break;
                }
            }
        }
#ifndef NDEBUG
        // ADR 0029: in debug, the index gives what the walk over the living gives.
        bool walked = false;
        for (const PersonId x : world.people().living()) walked = walked || in_law(x);
        assert(walked == found);
#endif
        if (found) return 2;
    }
    // A loan paid back within lazo_ayuda_anios.
    for (const RepaidBond& r : repaid_) {
        if (today - r.day > static_cast<std::int64_t>(data_.params.bond_years) * kDaysPerYear) continue;
        if ((shares_member(r.a, a) && shares_member(r.b, b)) || (shares_member(r.a, b) && shares_member(r.b, a))) return 2;
    }
    return 0;
}

std::uint8_t FoodSystem::lend_grade(const World& world, std::span<const PersonId> a, std::span<const PersonId> b) const {
    if (a.empty() || b.empty()) return 0;
    const std::uint8_t g = house_bond(world, a, b);
    return g != 0 || !no_bond_lending_ ? g : std::uint8_t{3};
}

Fixed FoodSystem::lend_yes(std::uint8_t grade, Fixed generosity) const noexcept {
    const FoodParams& p = data_.params;
    if (grade == 3) return p.yes_no_bond * (generosity >= Fixed::zero() ? p.generous_no_bond : p.jealous_no_bond);
    return (grade == 1 ? p.yes_grade1 : p.yes_grade2) * (generosity >= Fixed::zero() ? p.generous_factor : p.jealous_factor);
}

void FoodSystem::refresh_children(const World& world) const {
    const std::span<const Person> all = world.people().all();
    if (children_seen_ > all.size()) {  // a smaller world than the one indexed: start again
        children_.clear();
        children_seen_ = 0;
    }
    children_.resize(all.size());
    for (; children_seen_ < all.size(); ++children_seen_) {
        const Person& c = all[children_seen_];
        if (c.mother != kNobody && c.mother <= all.size()) children_[c.mother - 1].push_back(c.id);
        if (c.father != kNobody && c.father <= all.size()) children_[c.father - 1].push_back(c.id);
    }
}

FoodSystem::Bonds::Bonds(const FoodSystem& food, const World& world, const std::vector<std::vector<PersonId>>& groups)
    : food_(food), world_(world), groups_(groups) {
    const std::size_t n = groups.size();
    const std::span<const Person> all = world.people().all();
    pairs_.assign(n, {kNobody, kNobody});
    group_at_.assign(all.size() + 1, 0);
    rows_.resize(n);
    built_.assign(n, 0);
    const std::int64_t today = world.days_elapsed();
    for (std::size_t g = 0; g < n; ++g) {
        for (const PersonId m : groups[g]) {
            if (m < group_at_.size()) group_at_[m] = static_cast<std::uint32_t>(g + 1);
        }
        if (groups[g].empty() || food.assembly_ == nullptr) continue;
        const PersonId head = food.assembly_->head_of(world, groups[g], today);
        if (head == kNobody) continue;
        pairs_[g] = {head, food.demography_ != nullptr ? food.demography_->partner_of(head) : kNobody};
        for (const PersonId q : pairs_[g]) {
            if (q != kNobody) pair_at_.emplace_back(q, static_cast<std::uint32_t>(g));
        }
    }
    std::sort(pair_at_.begin(), pair_at_.end());
}

void FoodSystem::Bonds::mark(PersonId person, std::vector<std::uint8_t>& row, std::uint8_t grade) const {
    auto it = std::lower_bound(pair_at_.begin(), pair_at_.end(), std::pair<PersonId, std::uint32_t>{person, 0U});
    for (; it != pair_at_.end() && it->first == person; ++it) {
        if (row[it->second] == 0) row[it->second] = grade;
    }
}

// Everyone with a common ancestor with `x` at up_x + up_y <= generations, each
// side within the depth of the Ancestry that kinship() builds: the ancestors of
// x (nearest generation u) and their descendants down to generations - u.
void FoodSystem::Bonds::kin_within(PersonId x, int generations) {
    if (x == kNobody || generations < 0) return;
    const People& people = world_.people();
    const int depth = std::clamp(generations, 0, Ancestry::kMaxDepth);
    const Ancestry mine(people, x, depth);
    const std::vector<std::vector<PersonId>>& children = food_.children_;
    for (const Ancestry::Entry& e : mine) {
        const int down = std::min(generations - static_cast<int>(e.generation), depth);
        level_.assign(1, e.id);
        kin_.push_back(e.id);
        for (int v = 1; v <= down && !level_.empty(); ++v) {
            std::vector<PersonId> next;
            for (const PersonId c : level_) {
                if (c == kNobody || c > children.size()) continue;
                for (const PersonId k : children[c - 1]) {
                    next.push_back(k);
                    kin_.push_back(k);
                }
            }
            level_ = std::move(next);
        }
    }
}

void FoodSystem::Bonds::build_row(std::size_t a) {
    const std::size_t n = groups_.size();
    std::vector<std::uint8_t>& row = rows_[a];
    row.assign(n, 0);
    built_[a] = 1;
    if (groups_[a].empty() || food_.assembly_ == nullptr || pairs_[a][0] == kNobody) return;
    food_.refresh_children(world_);
    const std::span<const Person> all = world_.people().all();
    const std::array<PersonId, 2>& pa = pairs_[a];
    // 1: the assembly's related_houses; 2: kin up to parentesco_lazo2.
    struct Level {
        int generations;
        std::uint8_t grade;
    };
    const std::array<Level, 2> levels{Level{food_.assembly_->data().params.kin_generations, std::uint8_t{1}},
                                      Level{food_.data_.params.kin_grade2, std::uint8_t{2}}};
    for (const auto& [generations, grade] : levels) {
        kin_.clear();
        for (const PersonId x : pa) kin_within(x, generations);
        std::sort(kin_.begin(), kin_.end());
        kin_.erase(std::unique(kin_.begin(), kin_.end()), kin_.end());
        for (const PersonId k : kin_) mark(k, row, grade);
    }
    // 2: consuegros (P1138), a living child at home of the head or partner
    // whose partner is a child of the other house's head or partner.
    if (food_.demography_ != nullptr) {
        const SettlementId home = all[groups_[a].front() - 1].home;
        for (const PersonId parent : pa) {
            if (parent == kNobody || parent > food_.children_.size()) continue;
            for (const PersonId x : food_.children_[parent - 1]) {
                const Person& q = all[x - 1];
                if (q.is_dead() || q.home != home) continue;
                const PersonId partner = food_.demography_->partner_of(x);
                if (partner == kNobody || partner > all.size()) continue;
                for (const PersonId pp : {all[partner - 1].mother, all[partner - 1].father}) {
                    if (pp != kNobody) mark(pp, row, 2);
                }
            }
        }
    }
    // 2: a loan paid back within lazo_ayuda_anios.
    const std::int64_t today = world_.days_elapsed();
    const auto shares = [](std::span<const PersonId> x, std::span<const PersonId> y) {
        return std::any_of(x.begin(), x.end(), [&](PersonId q) { return std::find(y.begin(), y.end(), q) != y.end(); });
    };
    const auto mark_houses_of = [&](std::span<const PersonId> members) {
        for (const PersonId m : members) {
            if (m < group_at_.size() && group_at_[m] != 0 && row[group_at_[m] - 1] == 0) row[group_at_[m] - 1] = 2;
        }
    };
    for (const RepaidBond& r : food_.repaid_) {
        if (today - r.day > static_cast<std::int64_t>(food_.data_.params.bond_years) * kDaysPerYear) continue;
        if (shares(r.a, groups_[a])) mark_houses_of(r.b);
        if (shares(r.b, groups_[a])) mark_houses_of(r.a);
    }
    // No bond with a house without members or without a head.
    for (std::size_t d = 0; d < n; ++d) {
        if (groups_[d].empty() || pairs_[d][0] == kNobody) row[d] = 0;
    }
}

std::uint8_t FoodSystem::Bonds::grade(std::size_t a, std::size_t b) {
    if (built_[a] == 0) build_row(a);
    const std::uint8_t g = rows_[a][b];
    assert(g == food_.house_bond(world_, groups_[a], groups_[b]));  // ADR 0029: debug compares with the pair
    return g;
}

PersonId FoodSystem::led_in(const World& world, std::span<const PersonId> members) const {
    (void)world;
    if (life_ == nullptr || life_->mode() != play_mode::kLife) return kNobody;
    const PersonId led = life_->led();
    if (led == kNobody || std::find(members.begin(), members.end(), led) == members.end()) return kNobody;
    return led;
}

bool FoodSystem::heads_house(const World& world, PersonId led, std::span<const PersonId> members) const {
    if (assembly_ == nullptr) return true;
    const PersonId head = assembly_->head_of(world, members, world.days_elapsed());
    return head == led || (head != kNobody && demography_ != nullptr && demography_->partner_of(head) == led);
}

std::uint8_t FoodSystem::lend_answer(const World& world, std::span<const PersonId> asker_members) const {
    if (lend_answers_day_ != world.days_elapsed()) return 1;
    for (const LendAnswer& a : lend_answers_) {
        if (std::find(asker_members.begin(), asker_members.end(), a.asker) != asker_members.end()) return a.answer;
    }
    return 1;  // P1279: «la mitad» (or, if she does not head her house, she says nothing)
}

std::pair<std::int64_t, std::int64_t> FoodSystem::seed_lack_spare(const World& world, SettlementId sid, const HouseFood& h,
                                                                   std::size_t crop) const {
    const Fixed kcal_per_g = data_.params.kcal_per_kg / Fixed::from_int(1000);
    const Fixed seed_g_per_ha = data_.seed_kg_per_ha(crop) * Fixed::from_int(1000);
    const Fixed seed_margin = larder_ != nullptr ? larder_->params.seed_margin : Fixed::lit(0.10);
    const auto kcal_of_g = [&](std::int64_t g_) {
        return food_classes::mul_div(std::max<std::int64_t>(0, g_), kcal_per_g.raw(), std::int64_t{1} << Fixed::kFracBits);
    };
    const std::int64_t want_g = std::max<std::int64_t>(0, (planned_area(world, sid, h.members, crop) * seed_g_per_ha).floor_int());
    const std::int64_t grain = std::max<std::int64_t>(0, h.classes[crop]);
    const std::int64_t keep_g = want_g + food_classes::mul_div(want_g, seed_margin.raw(), std::int64_t{1} << Fixed::kFracBits);
    return {kcal_of_g(want_g - h.seed_g[crop]) - grain, std::max<std::int64_t>(0, grain - kcal_of_g(keep_g - h.seed_g[crop]))};
}

void FoodSystem::settle_debt_claim(World& world, PersonId owes, PersonId owed, bool forgive) {
    const std::span<const Person> all = world.people().all();
    if (owes == kNobody || owed == kNobody || owes > all.size() || owed > all.size()) return;
    const SettlementId sid = all[owes - 1].home;
    if (!enabled_for(sid) || all[owed - 1].home != sid) return;
    const std::vector<HouseFood> houses = this->houses(world, sid);
    const HouseFood* b = nullptr;
    const HouseFood* l = nullptr;
    for (const HouseFood& h : houses) {
        if (h.house == owes) b = &h;
        if (h.house == owed) l = &h;
    }
    if (b == nullptr || l == nullptr || b == l || b->members.empty() || l->members.empty()) return;
    const auto meets = [](std::span<const PersonId> a, std::span<const PersonId> m) {
        return std::any_of(a.begin(), a.end(), [&](PersonId q) { return std::find(m.begin(), m.end(), q) != m.end(); });
    };
    std::vector<Debt> kept;
    kept.reserve(debts_.size());
    for (Debt& d : debts_) {
        if (d.settlement != sid || !d.overdue || !meets(d.borrower, b->members) || !meets(d.lender, l->members)) {
            kept.push_back(std::move(d));
            continue;
        }
        if (forgive) {
            world.record_event(event_kind::kDebtForgiven, owed, owes, loan_value::pack(d.left, loan_value::kForgiven));
            continue;
        }
        // What it has of grain and beans, from its members in order, to the house owed.
        food_classes::Classes moved{};
        std::int64_t left = d.left;
        for (const PersonId id : b->members) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), kStoreMask, &moved);
            s.food -= taken;
            left -= taken;
        }
        const std::int64_t paid = d.left - left;
        Share& r = share(l->members.front());
        r.food += paid;
        for (std::size_t k = 0; k < kClasses; ++k) r.classes[k] += moved[k];
        if (paid > 0) {
            world.record_event(event_kind::kRepaid, owes, owed, loan_value::pack(paid, left == 0 ? loan_value::kAll : 0));
        }
        if (left > 0) world.record_event(event_kind::kDebtForgiven, owed, owes, loan_value::pack(left, loan_value::kCouldNot));
    }
    debts_ = std::move(kept);
}

void FoodSystem::lend_week(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                           const std::vector<PersonId>& ids) {
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const std::span<const Person> all = world.people().all();
    const std::size_t n = groups.size();
    if (n == 0) return;

    // What each house has and needs today, and its lo justo and el margen as
    // E1 counts them (§15.3; the donor knows its own exactly).
    std::vector<HouseFood> house(n);
    std::vector<std::int64_t> just(n, 0);
    std::vector<std::int64_t> margin(n, 0);
    const Fixed hysteresis = larder_ != nullptr ? larder_->params.hysteresis : Fixed::lit(0.05);
    const std::optional<std::array<std::int64_t, 3>> n106 = norm_in_force(order_kind::kHarvestStore, sid, today);
    const std::int64_t reserve_weeks = n106 ? (*n106)[0] : 0;
    for (std::size_t g = 0; g < n; ++g) {
        house[g] = group(world, groups[g], today);
        just[g] = just_kcal(world, sid, house[g], today);
        margin[g] = margin_line(just[g], house[g].need_day, reserve_weeks);
    }
    const auto group_of = [&](std::span<const PersonId> members) -> std::size_t {
        for (const PersonId id : members) {
            if (id < 1 || id > all.size() || all[id - 1].is_dead() || all[id - 1].home != sid) continue;
            for (std::size_t g = 0; g < n; ++g) {
                if (std::find(groups[g].begin(), groups[g].end(), id) != groups[g].end()) return g;
            }
        }
        return n;
    };
    // Grain and beans out of a house (its members' shares, in order) into
    // another (its lowest member): what is lent and given back (P1070).
    const auto move = [&](std::size_t from, std::size_t to, std::int64_t amount, std::uint8_t mask) {
        food_classes::Classes moved{};
        std::int64_t left = amount;
        for (const PersonId id : groups[from]) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), mask, &moved);
            s.food -= taken;
            left -= taken;
        }
        const std::int64_t done = amount - left;
        Share& r = share(groups[to].front());
        r.food += done;
        for (std::size_t k = 0; k < kClasses; ++k) r.classes[k] += moved[k];
        house[from].food -= done;
        house[to].food += done;
        std::size_t main = 0;
        for (std::size_t k = 1; k < kClasses; ++k) main = moved[k] > moved[main] ? k : main;
        return std::pair<std::int64_t, std::uint8_t>{done, static_cast<std::uint8_t>(main)};
    };
    // E2d (901): what a house gives back to the castro's reserve: grain and
    // beans out of its shares, into the reserve of the other houses in
    // proportion to their need (the remainder to the first).
    const auto to_reserves = [&](std::size_t from, std::int64_t amount) {
        std::int64_t left = amount;
        for (const PersonId id : groups[from]) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), kStoreMask);
            s.food -= taken;
            left -= taken;
        }
        const std::int64_t done = amount - left;
        house[from].food -= done;
        std::int64_t needs = 0;
        for (std::size_t g = 0; g < n; ++g) needs += g == from ? 0 : house[g].need_day;
        std::int64_t placed = 0;
        std::size_t first = n;
        for (std::size_t g = 0; g < n; ++g) {
            if (g == from) continue;
            if (first == n) first = g;
            const std::int64_t part = needs > 0 ? food_classes::mul_div(done, house[g].need_day, needs) : 0;
            share(groups[g].front()).reserve += part;
            house[g].reserve += part;
            placed += part;
        }
        if (first != n) {
            share(groups[first].front()).reserve += done - placed;
            house[first].reserve += done - placed;
        } else {
            share(groups[from].front()).reserve += done;  // the only house left: into its own
            house[from].reserve += done;
        }
        return done;
    };
    const auto store_of = [&](std::size_t g) {
        std::int64_t sum = 0;
        for (std::size_t k = 0; k < kClasses; ++k) {
            if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) sum += std::max<std::int64_t>(0, house[g].classes[k]);
        }
        return sum;
    };

    // Una vida (§16.6, P1279): the first request of the day that reaches the house of the led
    // person is hers: she answers if she heads it or is the head's partner (905; without an answer,
    // «la mitad»), or she says a word to the head (x consejo_si, x consejo_no). Returns whether the
    // house gives and fills `amount` (half of what is asked, if she answered so); null `rng`: hers.
    const auto life_turn = [&](std::size_t g, std::size_t d, std::int64_t want, std::uint8_t crop, Fixed yes, Rng& rng,
                               std::int64_t& amount, std::uint8_t& refusal) {
        const PersonId led = life_ask_day_ == today ? kNobody : led_in(world, groups[d]);
        if (led == kNobody) return rng.chance(std::min(yes, Fixed::one()));
        LifeAsk ask;
        const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, groups[g], today) : kNobody;
        ask.asker = head != kNobody ? head : groups[g].front();
        ask.asked = ids[d];
        ask.want = want;
        ask.crop = crop;
        ask.decides = heads_house(world, led, groups[d]);
        ask.answer = lend_answer(world, groups[g]);
        life_ask_ = ask;
        life_ask_day_ = today;
        if (!ask.decides) {
            const Fixed advice = ask.answer == 2 ? p.advice_yes : ask.answer == 0 ? p.advice_no : Fixed::one();
            return rng.chance(std::min(yes * advice, Fixed::one()));
        }
        if (ask.answer == 0) {
            refusal = loan_value::kYouSaidNo;
            return false;
        }
        if (ask.answer == 1) amount = std::min(amount, (want + 1) / 2);
        return true;
    };

    // 1. The debts (P1072-P1073).
    const std::int64_t term = p.loan_term_days;
    std::vector<Debt> kept;
    kept.reserve(debts_.size());
    for (Debt& d : debts_) {
        if (d.settlement != sid) {
            kept.push_back(std::move(d));
            continue;
        }
        const std::size_t b = group_of(d.borrower);
        const bool reserve_debt = d.lender.empty();  // 901: owed to the castro's reserve
        const std::size_t l = reserve_debt ? n : group_of(d.lender);
        if (b == n || (!reserve_debt && (l == n || b == l))) {
            const std::uint8_t why = b == n ? loan_value::kNobodyLeft : loan_value::kNoHeir;
            world.record_event(event_kind::kDebtForgiven, l == n ? 0U : ids[l], b == n ? d.borrower.front() : ids[b],
                               loan_value::pack(d.left, why));
            continue;
        }
        // What the borrower can give back without going below its lo justo.
        const std::int64_t can = std::min(house[b].food + house[b].acorns - just[b], store_of(b));
        if (can > 0) {
            // P1235: «could pay back» is being able to give it all back.
            if (can >= d.left) d.could = true;
            bool defers = false;
            if (assembly_ != nullptr && assembly_->generosity_of(world, assembly_->head_of(world, groups[b], today)) < Fixed::zero()) {
                defers = world.stream(lend_key(kPurposeRepay, d.id, static_cast<std::uint64_t>(today))).chance(p.jealous_defers);
            }
            if (!defers) {
                const std::int64_t paid = reserve_debt ? to_reserves(b, std::min(can, d.left)) : move(b, l, std::min(can, d.left), kStoreMask).first;
                if (paid > 0) {
                    d.left -= paid;
                    const bool in_time = today - d.day <= term;
                    const std::uint8_t flags = static_cast<std::uint8_t>((in_time ? loan_value::kInTime : 0) | (d.left == 0 ? loan_value::kAll : 0));
                    world.record_event(event_kind::kRepaid, ids[b], reserve_debt ? 0U : ids[l], loan_value::pack(paid, flags));
                    if (d.left == 0) {
                        if (!reserve_debt) repaid_.push_back(RepaidBond{groups[l], groups[b], today});
                        continue;
                    }
                }
            }
        }
        if (today - d.day >= term && d.left > 0) {
            // P1903: without a bond the debt always reclaims (no kin to soften it), one weight more.
            const bool no_bond = d.grade == 3;
            if ((d.could || no_bond) && !d.overdue) {
                d.overdue = true;
                // P1073: the weight of the conflict it opens (E-M20; the
                // conflicts read it from yesterday's log).
                const std::uint8_t weight = static_cast<std::uint8_t>(
                    (d.left > static_cast<std::int64_t>(p.debt_conflict_days) * house[b].need_day ? 2 : 1) + (no_bond ? p.debt_no_bond_weight : 0));
                world.record_event(event_kind::kDebtOverdue, ids[b], reserve_debt ? 0U : ids[l], loan_value::pack(d.left, weight));
                // E2d: a loan of your errand (900) that did not come back: the house that lent loses trust in you.
                if (std::find(ordered_.begin(), ordered_.end(), d.id) != ordered_.end()) {
                    world.record_event(event_kind::kPrestigeSpent, sid, ids[l], event_kind::prestige_value(0, prestige_code::kLoanUnpaid));
                }
            } else if (!d.could && !no_bond && today - d.day >= static_cast<std::int64_t>(p.forgive_years) * kDaysPerYear) {
                world.record_event(event_kind::kDebtForgiven, reserve_debt ? 0U : ids[l], ids[b], loan_value::pack(d.left, loan_value::kCouldNot));
                continue;
            }
        }
        kept.push_back(std::move(d));
    }
    debts_ = std::move(kept);
    std::erase_if(ordered_, [&](std::uint32_t id) {
        return std::none_of(debts_.begin(), debts_.end(), [&](const Debt& d) { return d.id == id; });
    });
    // Old bonds out (they no longer count).
    std::erase_if(repaid_, [&](const RepaidBond& r) {
        return today - r.day > static_cast<std::int64_t>(p.bond_years) * kDaysPerYear;
    });

    // P1254: the waits still running.
    std::erase_if(waits_, [&](const AskWait& w) { return today - w.day >= p.ask_wait_days; });
    const auto waiting = [&](PersonId asker, PersonId asked) {
        return std::any_of(waits_.begin(), waits_.end(), [&](const AskWait& w) { return w.asker == asker && w.asked == asked; });
    };
    // E-M21 (Una vida, P1258): a house asks the led person's house again only after espera_pedir_vida_dias
    // from its last loan or «no» there (read from the log; only for her house, so only in Una vida).
    const auto life_waiting = [&](std::size_t g, std::size_t d) {
        if (p.life_ask_wait_days <= 0 || led_in(world, groups[d]) == kNobody) return false;
        for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - p.life_ask_wait_days + 1), today)) {
            if ((e.kind == event_kind::kLoan || e.kind == event_kind::kLoanRefused) &&
                std::find(groups[d].begin(), groups[d].end(), static_cast<PersonId>(e.subject)) != groups[d].end() &&
                std::find(groups[g].begin(), groups[g].end(), static_cast<PersonId>(e.object)) != groups[g].end()) {
                return true;
            }
        }
        return false;
    };
    // The bonds of the pairs of houses, once (ADR 0041): read from here on,
    // when the loans paid back of step 1 are already in.
    Bonds bonds(*this, world, groups);
    // 2. Who asks (P1067-P1070, P1074).
    const std::int32_t work_age = agenda_ != nullptr ? agenda_->data().params.work_age : 6;
    for (std::size_t g = 0; g < n; ++g) {
        const std::int64_t need = house[g].need_day;
        if (need <= 0) continue;
        // P1248: a house asks whenever it is red as E1 counts it (below lo
        // justo), whatever weeks it has left: the same line as the repayment.
        const std::int64_t free = house[g].food + house[g].acorns;
        if (free >= just[g]) {
            std::erase(told_, ids[g]);  // P1251: out of the red, the line is rearmed
            continue;
        }
        std::int64_t owed = 0;
        bool overdue_any = false;
        for (const Debt& d : debts_) {
            if (d.settlement != sid || group_of(d.borrower) != g) continue;
            owed += d.left;
            overdue_any = overdue_any || d.overdue;
        }
        if (owed > static_cast<std::int64_t>(p.debt_max_weeks) * 7 * need) continue;
        std::int64_t want = std::min(just[g] - free, static_cast<std::int64_t>(p.loan_weeks) * 7 * need);
        if (want <= 0) continue;
        // P1074: nobody of working age (work_age to 60) in the house: without debt.
        bool works = false;
        for (const PersonId id : groups[g]) {
            const std::int64_t age = People::age_years(all[id - 1], today);
            works = works || (age >= work_age && age < 60);
        }
        // P1233: what a house can give: grade 1 above lo justo x (1 + histeresis),
        // grade 2 above its margin; never the acorns, grain and beans only.
        const auto spare_of = [&](std::size_t d, std::uint8_t grade) {
            const std::int64_t line = grade == 1 ? just[d] + food_classes::mul_div(just[d], hysteresis.raw(), std::int64_t{1} << Fixed::kFracBits)
                                                 : margin[d];
            return std::min(house[d].food - line, store_of(d));
        };
        // The kin, grade 1 first and, within each grade, the one with most to
        // spare; then (decision 0105 75 a, P1902) any other house, grade 3.
        struct Candidate {
            std::size_t g;
            std::uint8_t grade;
            std::int64_t spare;
        };
        std::vector<Candidate> kin;
        bool any_kin = false;
        for (std::size_t d = 0; d < n; ++d) {
            if (d == g) continue;
            std::uint8_t grade = bonds.grade(g, d);
            if (grade == 0 && no_bond_lending_ && !groups[d].empty()) grade = 3;
            if (grade == 0 || waiting(ids[g], ids[d]) || life_waiting(g, d)) continue;
            // P1236: only the kin with something above their line is asked.
            const std::int64_t spare = spare_of(d, grade);
            if (spare > 0) kin.push_back(Candidate{d, grade, spare});
            else any_kin = true;
        }
        // P1251: «pidió y nadie le dio», once per streak of red (the counters stay weekly).
        const auto nobody_gave = [&]() {
            if (std::find(told_.begin(), told_.end(), ids[g]) != told_.end()) return;
            told_.push_back(ids[g]);
            std::sort(told_.begin(), told_.end());
            world.record_event(event_kind::kLoanRefused, 0, ids[g], loan_value::pack(want, loan_value::kNoSpare));
        };
        if (kin.empty()) {
            // P1236: «nadie de los suyos tenía», told apart (not a refusal).
            if (any_kin) {
                ++lending_stats_.none_could;
                nobody_gave();
            }
            continue;
        }
        ++lending_stats_.requests;
        const std::int64_t want_before = want;
        std::sort(kin.begin(), kin.end(), [](const Candidate& x, const Candidate& y) {
            if (x.grade != y.grade) return x.grade < y.grade;
            if (x.spare != y.spare) return x.spare > y.spare;
            return x.g < y.g;
        });
        Rng rng = world.stream(lend_key(kPurposeAsk, ids[g], static_cast<std::uint64_t>(today)));
        std::int32_t asked = 0;
        for (const Candidate& c : kin) {
            if (asked >= p.ask_houses || want <= 0) break;
            ++asked;
            bool overdue_here = false;
            for (const Debt& d : debts_) {
                overdue_here = overdue_here || (d.settlement == sid && d.overdue && group_of(d.borrower) == g && group_of(d.lender) == c.g);
            }
            if (overdue_here) {
                waits_.push_back(AskWait{ids[g], ids[c.g], today});  // P1254: a «no» too
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kOverdueHere));
                continue;
            }
            const std::int64_t spare = spare_of(c.g, c.grade);
            if (spare <= 0) {
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kNoSpare));
                continue;
            }
            const Fixed generosity =
                assembly_ != nullptr ? assembly_->generosity_of(world, assembly_->head_of(world, groups[c.g], today)) : Fixed::zero();
            Fixed yes = lend_yes(c.grade, generosity);
            if (overdue_any) yes = yes * p.yes_overdue;
            // P1902: a house without a bond lends less at once.
            std::int64_t amount = std::min(spare, want);
            if (c.grade == 3) amount = std::min(amount, static_cast<std::int64_t>(p.loan_weeks_no_bond) * 7 * need);
            if (c.grade == 3) ++lending_stats_.no_bond_asked;
            std::uint8_t refusal = loan_value::kSaidNo;
            if (!life_turn(g, c.g, want, 0xFF, yes, rng, amount, refusal)) {
                ++lending_stats_.said_no;
                waits_.push_back(AskWait{ids[g], ids[c.g], today});
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, refusal));
                continue;
            }
            const auto [given, cls] = move(c.g, g, amount, kStoreMask);
            if (life_ask_day_ == today && life_ask_.asked == ids[c.g] && life_ask_.crop == 0xFF && life_ask_.want == want) {
                life_ask_.given = given;
            }
            if (given <= 0) continue;
            if (c.grade == 3) ++lending_stats_.no_bond_yes;
            want -= given;
            waits_.push_back(AskWait{ids[g], ids[c.g], today});
            const std::uint8_t cause = works ? loan_value::kAsked : loan_value::kNoReturn;
            world.record_event(event_kind::kLoan, ids[c.g], ids[g], loan_value::pack(given, cls, c.grade, cause));
            if (works) {
                Debt debt;
                debt.id = next_debt_++;
                debt.settlement = sid;
                debt.lender = groups[c.g];
                debt.borrower = groups[g];
                debt.given = given;
                debt.left = given;
                debt.day = today;
                debt.grade = c.grade;
                debt.food_class = cls;
                debts_.push_back(std::move(debt));
            }
        }
        if (want < want_before) ++lending_stats_.served;
        else nobody_gave();
    }

    // 3. The seed (P1067, §16.4): pedir_simiente_dias before the sowing of a
    // crop, a house whose seed and grain of that crop do not reach asks its kin
    // for what is missing, in grain of that crop. A kin gives of that grain
    // what is above its own seed of the crop and above its line of food (P1233).
    if (p.seed_ask_days <= 0) return;
    const std::int32_t doy = world.date().day_of_year;
    for (std::size_t crop = 0; crop < kCrops; ++crop) {
        if (seed_ask_until(crop, doy) < 0) continue;
        // What each house lacks of the crop for its sowing, in kcal of its grain
        // (negative: what it has to spare of that grain above its seed).
        // `spare_grain`: what a kin has of that grain above its own seed and
        // its margin of seed (margen_simiente, E1), never below 0.
        std::vector<std::int64_t> lack(n, 0);
        std::vector<std::int64_t> spare_grain(n, 0);
        for (std::size_t g = 0; g < n; ++g) {
            std::tie(lack[g], spare_grain[g]) = seed_lack_spare(world, sid, house[g], crop);
        }
        const auto mask = static_cast<std::uint8_t>(1U << crop);
        for (std::size_t g = 0; g < n; ++g) {
            const std::int64_t need = house[g].need_day;
            std::int64_t want = lack[g];
            if (want <= 0 || need <= 0) continue;
            ++lending_stats_.seed_short;
            std::int64_t owed = 0;
            bool overdue_any = false;
            for (const Debt& d : debts_) {
                if (d.settlement != sid || group_of(d.borrower) != g) continue;
                owed += d.left;
                overdue_any = overdue_any || d.overdue;
            }
            if (owed > static_cast<std::int64_t>(p.debt_max_weeks) * 7 * need) continue;
            bool works = false;
            for (const PersonId id : groups[g]) {
                const std::int64_t age = People::age_years(all[id - 1], today);
                works = works || (age >= work_age && age < 60);
            }
            // P1067: the seed is lent from the grain of the crop above the kin's
            // own seed and its margin, while the kin stays out of the red (lo justo).
            const auto spare_of = [&](std::size_t d, std::uint8_t grade) {
                (void)grade;
                return std::min(house[d].food + house[d].acorns - just[d], spare_grain[d]);
            };
            struct Candidate {
                std::size_t g;
                std::uint8_t grade;
                std::int64_t spare;
            };
            std::vector<Candidate> kin;
            bool kin_grain = false;
            for (std::size_t d = 0; d < n; ++d) {
                if (d == g) continue;
                const std::uint8_t grade = bonds.grade(g, d);
                if (grade == 0 || waiting(ids[g], ids[d]) || life_waiting(g, d)) continue;
                kin_grain = kin_grain || spare_grain[d] > 0;
                const std::int64_t spare = spare_of(d, grade);
                if (spare > 0) kin.push_back(Candidate{d, grade, spare});
            }
            lending_stats_.seed_kin_grain += kin_grain ? 1 : 0;
            if (kin.empty()) continue;
            ++lending_stats_.seed_requests;
            std::sort(kin.begin(), kin.end(), [](const Candidate& x, const Candidate& y) {
                if (x.grade != y.grade) return x.grade < y.grade;
                if (x.spare != y.spare) return x.spare > y.spare;
                return x.g < y.g;
            });
            Rng rng = world.stream(lend_key(kPurposeSeed, ids[g] | std::uint64_t{crop} << 40, static_cast<std::uint64_t>(today)));
            std::int32_t asked = 0;
            for (const Candidate& c : kin) {
                if (asked >= p.ask_houses || want <= 0) break;
                ++asked;
                bool overdue_here = false;
                for (const Debt& d : debts_) {
                    overdue_here = overdue_here || (d.settlement == sid && d.overdue && group_of(d.borrower) == g && group_of(d.lender) == c.g);
                }
                if (overdue_here) {
                    waits_.push_back(AskWait{ids[g], ids[c.g], today});
                    world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kOverdueHere));
                    continue;
                }
                Fixed yes = c.grade == 1 ? p.yes_grade1 : p.yes_grade2;
                if (assembly_ != nullptr) {
                    const Fixed generosity = assembly_->generosity_of(world, assembly_->head_of(world, groups[c.g], today));
                    yes = yes * (generosity >= Fixed::zero() ? p.generous_factor : p.jealous_factor);
                }
                if (overdue_any) yes = yes * p.yes_overdue;
                std::int64_t amount = std::min(spare_of(c.g, c.grade), want);
                std::uint8_t refusal = loan_value::kSaidNo;
                if (!life_turn(g, c.g, want, static_cast<std::uint8_t>(crop), yes, rng, amount, refusal)) {
                    waits_.push_back(AskWait{ids[g], ids[c.g], today});
                    world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, refusal));
                    continue;
                }
                const auto [given, cls] = move(c.g, g, amount, mask);
                if (life_ask_day_ == today && life_ask_.asked == ids[c.g] && life_ask_.crop == crop && life_ask_.want == want) {
                    life_ask_.given = given;
                }
                if (given <= 0) continue;
                want -= given;
                lack[g] -= given;
                spare_grain[c.g] -= given;
                waits_.push_back(AskWait{ids[g], ids[c.g], today});
                ++lending_stats_.seed_loans;
                const std::uint8_t cause = works ? loan_value::kSeed : loan_value::kNoReturn;
                world.record_event(event_kind::kLoan, ids[c.g], ids[g], loan_value::pack(given, cls, c.grade, cause));
                if (works) {
                    Debt debt;
                    debt.id = next_debt_++;
                    debt.settlement = sid;
                    debt.lender = groups[c.g];
                    debt.borrower = groups[g];
                    debt.given = given;
                    debt.left = given;
                    debt.day = today;
                    debt.grade = c.grade;
                    debt.food_class = cls;
                    debts_.push_back(std::move(debt));
                }
            }
        }
    }
}

std::vector<FoodSystem::Handover> FoodSystem::handovers(const World& world, std::int64_t day) const {
    std::vector<Handover> out;
    const auto generic_kg = [&](std::int64_t kcal) {
        const std::int64_t per = std::max<std::int64_t>(1, data_.params.kcal_per_kg.floor_int());
        return kcal <= 0 ? 0 : std::max<std::int64_t>(1, kcal / per);
    };
    const auto kg_of = [&](std::uint8_t good, std::int64_t kcal) {
        const std::int64_t per = good_kcal_per_kg(good);
        return per <= 0 ? generic_kg(kcal) : kcal <= 0 ? 0 : std::max<std::int64_t>(1, kcal / per);
    };
    for (const Event& e : world.events().between(day, day)) {
        if (e.subject == 0 || e.object == 0) continue;  // the castro's reserve (901)
        if (e.kind == event_kind::kLoan) {
            const std::uint8_t cause = loan_value::field(e.value, 2);
            const std::uint8_t cls = loan_value::field(e.value, 0);
            const bool seed = cause == loan_value::kSeed || cause == loan_value::kOrderedSeed;
            const std::uint8_t good = cls <= trade_good::kMeat ? cls : trade_good::kGrain;
            out.push_back({e.subject, e.object, seed ? HandoverKind::kSeed : HandoverKind::kLoan, good,
                           good == trade_good::kGrain ? generic_kg(loan_value::kcal_of(e.value)) : kg_of(good, loan_value::kcal_of(e.value))});
        } else if (e.kind == event_kind::kRepaid) {
            out.push_back({e.subject, e.object, HandoverKind::kRepaid, trade_good::kGrain, generic_kg(loan_value::kcal_of(e.value))});
        } else if (e.kind == event_kind::kTrade) {
            const auto amount = [&](std::uint8_t good, std::int64_t qty) { return trade_good::is_head(good) ? qty : kg_of(good, qty); };
            const std::uint8_t gave = trade_value::gave_good(e.value);
            const std::uint8_t got = trade_value::got_good(e.value);
            if (gave < trade_good::kGoods) out.push_back({e.subject, e.object, HandoverKind::kTrade, gave, amount(gave, trade_value::gave_qty(e.value))});
            if (got < trade_good::kGoods) out.push_back({e.object, e.subject, HandoverKind::kTrade, got, amount(got, trade_value::got_qty(e.value))});
        }
    }
    if (conflicts_ != nullptr && conflicts_->enabled() && conflicts_->outputs_day() == day) {
        for (const ConflictSystem::Transfer& t : conflicts_->transfers()) {
            if (t.kcal >= 0 || t.to == kNobody || t.damage || t.house == kNobody) continue;
            out.push_back({t.house, t.to, HandoverKind::kCompensation, trade_good::kGrain, generic_kg(-t.kcal)});
        }
    }
    std::erase_if(out, [](const Handover& h) { return h.amount <= 0 || h.from == h.to; });
    return out;
}

}  // namespace galsim
