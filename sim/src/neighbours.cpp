#include "galsim/neighbours.hpp"

#include "galsim/arrivals.hpp"
#include "galsim/weddings.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/outside.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x4E47484200000000ULL;  // "NGHB"
constexpr std::uint64_t kPurposeDay = 1;     // the attempts of the day, neighbours in code order
constexpr std::uint64_t kPurposeTheft = 2;   // the theft of one neighbour on one night (P660)
constexpr std::uint64_t kPurposeHunger = 3;  // the hunger offsets of an agricultural year
constexpr std::uint64_t kPurposeBetween = 4; // a theft between neighbours (matiz 1a)
constexpr std::uint64_t kPurposeForced = 5;  // a theft a revenge's fight brings between neighbours (P715)
constexpr std::uint64_t kPurposeTest = 6;    // the forced theft of the test view and the demo (P1438)

constexpr std::int32_t kYearStartDay = 273;  // 1 October (the food's agricultural year)
constexpr std::int32_t kMaxStolen = 4096;    // stolen herds kept (a save refuses more)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::int32_t clamp100(std::int64_t v) { return static_cast<std::int32_t>(std::clamp<std::int64_t>(v, 0, 100)); }

// A yearly rate as a daily probability (exact integer division of the raw value).
Fixed per_day(Fixed rate) { return Fixed::from_raw(rate.raw() / kDaysPerYear); }

bool autumn_winter(std::int32_t month) { return month >= 9 || month <= 2; }  // October to March

// Floor of a Fixed count of heads, never negative.
std::int32_t whole(Fixed heads) {
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(heads.floor_int(), 0, 1 << 20));
}

}  // namespace

NeighbourSystem::NeighbourSystem(NeighbourData neighbours, WarData war, const FoodSystem* food)
    : data_(std::move(neighbours)), war_(std::move(war)), food_(food) {}

std::int32_t NeighbourSystem::count_living(const World& world, SettlementId s) const {
    if (s == kNoSettlement) return 0;
    const std::span<const Person> all = world.people().all();
    std::int32_t n = 0;
    for (const PersonId id : world.people().living()) n += all[id - 1].home == s ? 1 : 0;
    return n;
}

bool NeighbourSystem::exists(const World& world, std::uint8_t code, std::int32_t year) const noexcept {
    if (code >= data_.neighbours.size()) return false;
    const Neighbour& n = data_.neighbours[code];
    if (n.kind == neighbour_code::kSimulated) {
        return mother_ != kNoSettlement && world.settlements().contains(mother_);
    }
    if (n.phases.empty()) return true;
    for (const NeighbourPhase& p : n.phases) {
        if (year >= p.from_year && year <= p.to_year) return true;
    }
    return false;
}

bool NeighbourSystem::enable(World& world, SettlementId settlement, SettlementId mother) {
    if (enabled_ || !world.settlements().contains(settlement)) return false;
    if (mother != kNoSettlement && !world.settlements().contains(mother)) return false;
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    stance_ = war_code::kCalm;
    stance_day_ = world.days_elapsed();
    by_player_ = false;
    auto_until_ = -1;
    last_motive_ = -1;
    keep_after_ = false;
    enabled_day_ = world.days_elapsed();
    kin_year_ = world.date().year;
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        const Neighbour& n = data_.neighbours[c];
        NeighbourState& s = state_[c];
        s = NeighbourState{};
        s.size = n.kind == neighbour_code::kSimulated ? count_living(world, mother_) : n.size;
        s.kinship = n.kinship;
        s.fame = data_.params.fame_initial;
    }
    // Kinship and distrust between near castros (P667): no figures from Iria
    // yet; the kinship of a pair starts at the lower of their kinships with
    // us (provisional), the distrust at 0.
    for (std::size_t a = 0; a < neighbour_code::kCount; ++a) {
        for (std::size_t b = 0; b < neighbour_code::kCount; ++b) {
            pair_kinship_[a][b] = a == b ? 0 : static_cast<std::uint8_t>(std::min(state_[a].kinship, state_[b].kinship));
            pair_distrust_[a][b] = 0;
        }
    }
    const Date d = world.date();
    new_year(world, d.day_of_year >= kYearStartDay ? d.year : d.year - 1, true);
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        state_[c].hunger = hunger_of(static_cast<std::uint8_t>(c), month_of(d.day_of_year));
    }
    return true;
}

bool NeighbourSystem::set_test_stance(World& world, std::uint8_t stance) {
    if (!enabled_ || stance > war_code::kDanger) return false;
    if (stance == stance_) return true;
    change_stance(world, stance, stance_reason::kTest);
    by_player_ = false;
    auto_until_ = -1;
    keep_after_ = false;
    return true;
}

void NeighbourSystem::change_stance(World& world, std::uint8_t stance, std::uint8_t reason) {
    if (stance == stance_) return;
    world.record_event(event_kind::kStanceChange, settlement_, stance, stance_reason::value(stance_, reason));
    stance_ = stance;
    stance_day_ = world.days_elapsed();
}

OrderResult NeighbourSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kStance) return OrderResult::not_mine();
    if (!enabled_) return OrderResult::rejected(order_reason::kNotPossible);
    if (order.target != 0 && order.target != settlement_) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (q[0] < war_code::kCalm || q[0] > war_code::kDanger || q[1] != 0 || q[2] != 0 || q[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const auto stance = static_cast<std::uint8_t>(q[0]);
    // P1190: «Atentos» said during «Atentos sola» keeps its term, free; at
    // its end it stays, the player's, with the trust counted from then.
    if (stance == war_code::kAlert && stance_ == war_code::kAlert && !by_player_ && auto_until_ >= 0) {
        keep_after_ = true;
        return OrderResult::applied();
    }
    keep_after_ = false;
    // P768: quitting «Atentos sola» ends its term; setting a stance makes it the player's.
    by_player_ = stance != war_code::kCalm;
    auto_until_ = -1;
    if (stance == stance_) {
        stance_day_ = world.days_elapsed();  // the player's from today (the trust counts from here)
    } else {
        change_stance(world, stance, stance_reason::kOrder);
    }
    return OrderResult::applied();
}

std::int32_t NeighbourSystem::stance_trust_cost(std::int64_t today) const noexcept {
    if (!enabled_ || !by_player_ || stance_ >= war_code::kStances) return 0;
    const Stance& s = war_.stances[stance_];
    if (s.trust_week <= 0) return 0;
    const std::int64_t since = today - std::max(last_motive_, stance_day_);
    if (since <= s.idle_days) return 0;
    // Day idle_days + 1 costs the first week, idle_days + 8 the second... (AT2).
    const std::int64_t weeks = (since - s.idle_days + 6) / 7;
    return static_cast<std::int32_t>(std::min<std::int64_t>(100, weeks * s.trust_week));
}

Fixed NeighbourSystem::pasture() const noexcept {
    if (!enabled_ || stance_ >= war_code::kStances) return Fixed::one();
    return war_.stances[stance_].pasture;
}

// P768: a motive puts the castro «Atentos» from the next day, or lengthens
// the term of «Atentos sola»; a stance the player set stays the player's (the
// motive only restarts its trust count).
void NeighbourSystem::auto_alert(World& world, std::int64_t today) {
    last_motive_ = today;
    const std::int64_t until = today + 1 + war_.params.alert_auto_days;
    if (stance_ == war_code::kCalm) {
        change_stance(world, war_code::kAlert, stance_reason::kAuto);
        stance_day_ = today + 1;
        by_player_ = false;
        auto_until_ = until;
    } else if (!by_player_ && auto_until_ >= 0) {
        auto_until_ = std::max(auto_until_, until);
    }
}

void NeighbourSystem::new_year(World& world, std::int32_t year, bool first) {
    const NeighbourParams& p = data_.params;
    // The size of the castros moves with the year that closes (§8.1).
    if (!first) {
        for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
            const Neighbour& n = data_.neighbours[c];
            if (n.kind != neighbour_code::kCastro) continue;
            NeighbourState& s = state_[c];
            const std::int32_t step = static_cast<std::int32_t>(
                std::max<std::int64_t>(1, (Fixed::from_int(s.size) * p.size_change_year).round_int()));
            if (year_class_ == food_code::kBadYear) s.size -= step;
            if (year_class_ == food_code::kNormalYear) s.size += step;
            s.size = std::clamp(s.size, n.size_min, n.size_max);
        }
    }
    agri_year_ = year;
    year_class_ = food_ != nullptr && food_->enabled_for(settlement_) && food_->weather().year == year
                      ? food_->weather().year_class
                      : food_code::kNormalYear;
    Rng rng = world.stream(stream_key(kPurposeHunger, static_cast<std::uint64_t>(static_cast<std::int64_t>(year)), 0));
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        state_[c].hunger_offset =
            static_cast<std::int32_t>(rng.uniform_int(-p.hunger_spread, p.hunger_spread));
    }
}

std::int32_t NeighbourSystem::hunger_of(std::uint8_t code, std::int32_t month) const noexcept {
    const NeighbourParams& p = data_.params;
    std::int32_t base = year_class_ == food_code::kBadYear      ? p.hunger_bad
                        : year_class_ == food_code::kScarceYear ? p.hunger_scarce
                                                                : p.hunger_normal;
    if (month >= 1 && month <= 5) base += p.hunger_spring;  // February to June
    if (month >= 6 && month <= 8) base = p.hunger_harvest;  // after the harvest
    return clamp100(static_cast<std::int64_t>(base) + state_[code].hunger_offset);
}

bool NeighbourSystem::grievance(std::uint8_t code) const noexcept {
    if (conflicts_ != nullptr && conflicts_->enabled()) return conflicts_->open_with(code) > 0;
    return state_[code].open_conflicts > 0;
}

Fixed NeighbourSystem::theft_chance(const World& world, std::uint8_t code) const noexcept {
    if (!enabled_ || code >= neighbour_code::kCount) return Fixed::zero();
    const std::int32_t year = world.date().year;
    if (!exists(world, code, year)) return Fixed::zero();
    const NeighbourState& s = state_[code];
    const NeighbourParams& p = data_.params;
    if (s.last_theft >= 0 && world.days_elapsed() - s.last_theft < p.theft_gap_days) return Fixed::zero();
    const Neighbour& n = data_.neighbours[code];
    Fixed rate;
    if (n.theft == neighbour_code::kTheftKin) {
        rate = p.theft_year_kin;
    } else {
        // Shared rates: the near ones up to their cap together, «los de
        // fuera» (Castrovite included) one rate for all of them (§8.1).
        std::int32_t sharing = 0;
        for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
            if (data_.neighbours[c].theft == n.theft && exists(world, c, year)) ++sharing;
        }
        if (sharing == 0) return Fixed::zero();
        if (n.theft == neighbour_code::kTheftDistrict) {
            rate = std::min(p.theft_year_district, Fixed::from_raw(p.theft_year_district_cap.raw() / sharing));
        } else {
            rate = Fixed::from_raw(p.theft_year_outside.raw() / sharing);
        }
    }
    if (s.kinship >= p.kinship_high) rate = rate * p.theft_kinship;
    if (s.hunger >= p.hunger_threshold) rate = rate * p.theft_hunger;
    if (grievance(code)) rate = rate * p.theft_grievance;
    if (autumn_winter(month_of(world.date().day_of_year))) rate = rate * p.theft_season;
    if (s.fame >= p.fame_high) rate = rate * p.theft_fame_high;
    if (s.fame <= p.fame_low) rate = rate * p.theft_fame_low;
    // P1700: the bond of a gift, not while a conflict with them is open.
    if (!grievance(code)) rate = rate * bond_factor(code, world.days_elapsed());
    rate = rate * war_.stances[stance_].theft;
    return per_day(rate);
}

Fixed NeighbourSystem::bond_factor(std::uint8_t code, std::int64_t day) const noexcept {
    if (code >= neighbour_code::kCount || food_ == nullptr || !food_->outside()) return Fixed::one();
    const std::int64_t span = food_->data().params.gift_back_days;
    // Stored as the day + 1 (0: none), so that a zeroed table has no bond.
    const auto bound = [&](std::int64_t from1) { return from1 > 0 && day >= from1 - 1 && day - (from1 - 1) < span; };
    Fixed f = Fixed::one();
    if (bound(bond_gift_[code])) f = std::min(f, gift_factor(bond_size_[code]));
    if (bound(bond_feast_[code])) f = std::min(f, data_.params.theft_feast);
    return f;
}

// P1791: the bond of a gift by its size.
Fixed NeighbourSystem::gift_factor(std::uint8_t size) const noexcept {
    return size == outside_rules::kSmall ? data_.params.theft_gift_small
           : size == outside_rules::kBig ? data_.params.theft_gift_big
                                         : data_.params.theft_gift;
}

NeighbourSystem::Bond NeighbourSystem::bond_of(std::uint8_t code, std::int64_t day) const noexcept {
    Bond b;
    if (code >= neighbour_code::kCount || food_ == nullptr || !food_->outside()) return b;
    const std::int64_t span = food_->data().params.gift_back_days;
    const auto bound = [&](std::int64_t from1) { return from1 > 0 && day >= from1 - 1 && day - (from1 - 1) < span; };
    const bool gift = bound(bond_gift_[code]);
    const bool feast = bound(bond_feast_[code]);
    if (!gift && !feast) return b;
    const bool take_feast = feast && (!gift || data_.params.theft_feast <= gift_factor(bond_size_[code]));
    b.cls = take_feast ? outside_code::kFeast : outside_code::kGift;
    b.day = (take_feast ? bond_feast_[code] : bond_gift_[code]) - 1;
    b.size = take_feast ? outside_rules::kGood : bond_size_[code];
    b.last = b.day + span - 1;
    b.open = grievance(code);
    return b;
}

// The events 106 and 107 of our castro between `from` and `to` (inclusive),
// in the order of the log: the same in a day lived and after loading.
void NeighbourSystem::read_bonds(const World& world, std::int64_t from, std::int64_t to) {
    if (to < from) return;
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, from), to)) {
        if (e.subject != settlement_) continue;
        if (e.kind == event_kind::kDelivery) {
            const outside_value::Delivery d = outside_value::delivery_of(e.value);
            if (d.neighbour >= neighbour_code::kCount) continue;
            (d.cls == outside_code::kFeast ? bond_feast_ : bond_gift_)[d.neighbour] = e.day + 1;
            if (d.cls != outside_code::kFeast) {
                const FoodParams& fp = food_->data().params;
                bond_size_[d.neighbour] = outside_rules::size(d.days_x10, fp.gift_days_small, fp.gift_days_big);
            }
        } else if (e.kind == event_kind::kNeighbourGives && outside_value::gives_what(e.value) == outside_code::kNoReturn) {
            const std::uint8_t n = outside_value::gives_neighbour(e.value);
            if (n >= neighbour_code::kCount) continue;
            bond_gift_[n] = 0;
            bond_feast_[n] = 0;
        }
    }
}

void NeighbourSystem::after_load(const World& world) {
    bond_gift_.fill(0);
    bond_feast_.fill(0);
    bond_size_.fill(0);
    if (!enabled_ || food_ == nullptr || !food_->outside()) return;
    const std::int64_t today = world.days_elapsed();
    read_bonds(world, today - food_->data().params.gift_back_days - 1, today);
}

void NeighbourSystem::try_theft(World& world, std::uint8_t code) {
    if (food_ == nullptr || !food_->enabled_for(settlement_)) return;
    const WarParams& w = war_.params;
    const std::int64_t today = world.days_elapsed();
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    // P660: the house by its heads (cattle x3, sheep and goats x1).
    std::int64_t total = 0;
    for (const HouseFood& h : houses) {
        total += static_cast<std::int64_t>(w.target_weight_cattle) * whole(h.heads[food_code::kCattle]) +
                 static_cast<std::int64_t>(w.target_weight_small) *
                     (whole(h.heads[food_code::kSheep]) + whole(h.heads[food_code::kGoat]));
    }
    if (total <= 0) return;  // nothing to take: no theft
    Rng rng = world.stream(stream_key(kPurposeTheft, code, static_cast<std::uint64_t>(today)));
    std::int64_t pick = rng.uniform_int(0, total - 1);
    const HouseFood* target = nullptr;
    for (const HouseFood& h : houses) {
        const std::int64_t weight =
            static_cast<std::int64_t>(w.target_weight_cattle) * whole(h.heads[food_code::kCattle]) +
            static_cast<std::int64_t>(w.target_weight_small) *
                (whole(h.heads[food_code::kSheep]) + whole(h.heads[food_code::kGoat]));
        if (pick < weight) {
            target = &h;
            break;
        }
        pick -= weight;
    }
    if (target == nullptr) return;
    NeighbourState& s = state_[code];
    s.last_theft = today;
    // Thieves: 2-6 young men, never more than the castro has.
    std::int32_t thieves = static_cast<std::int32_t>(rng.uniform_int(w.thieves_min, w.thieves_max));
    if (data_.neighbours[code].kind != neighbour_code::kGroup && s.size > 0) {
        const std::int32_t young = static_cast<std::int32_t>((Fixed::from_int(s.size) * w.young_men_share).floor_int());
        thieves = std::clamp(young, w.thieves_min, thieves);
    }
    const Fixed detect = std::clamp(w.detect_base + Fixed::ratio(war_.stances[stance_].detection, 100),
                                    Fixed::zero(), Fixed::one());
    const bool heard = rng.chance(detect);
    // P1434 (0063 §21.3.1): with the defence on, a theft heard goes to the
    // fold, which takes its own count of what they carry off; oidos_se_llevan
    // is only for the thefts without a fold (between neighbours, no defence).
    const bool halve = heard && !(conflicts_ != nullptr && conflicts_->defence_on());
    TheftValue v;
    v.heard = heard;
    v.thieves = static_cast<std::uint8_t>(std::clamp(thieves, 0, 255));
    v.victim = 0;
    const std::int32_t cattle = whole(target->heads[food_code::kCattle]);
    std::array<std::int32_t, food_code::kSpecies> taken{};
    if (cattle >= 1) {
        std::int32_t n = std::min(cattle, static_cast<std::int32_t>(rng.uniform_int(w.stolen_cattle_min, w.stolen_cattle_max)));
        if (halve) n = static_cast<std::int32_t>((Fixed::from_int(n) * w.heard_taken).floor_int());
        taken[food_code::kCattle] = n;
    } else {
        std::int32_t sheep = whole(target->heads[food_code::kSheep]);
        std::int32_t goats = whole(target->heads[food_code::kGoat]);
        std::int32_t n = std::min(sheep + goats,
                                  static_cast<std::int32_t>(rng.uniform_int(w.stolen_small_min, w.stolen_small_max)));
        if (halve) n = static_cast<std::int32_t>((Fixed::from_int(n) * w.heard_taken).floor_int());
        for (std::int32_t i = 0; i < n; ++i) {
            if (rng.uniform_int(0, sheep + goats - 1) < sheep) {
                --sheep;
                ++taken[food_code::kSheep];
            } else {
                --goats;
                ++taken[food_code::kGoat];
            }
        }
    }
    v.cattle = static_cast<std::uint8_t>(taken[food_code::kCattle]);
    v.sheep = static_cast<std::uint8_t>(taken[food_code::kSheep]);
    v.goats = static_cast<std::uint8_t>(taken[food_code::kGoat]);
    world.record_event(event_kind::kCattleTheft, target->house, code, v.pack());
    if (v.heads() == 0) return;
    tonight_.push_back(NightTheft{target->house, code, taken});
    if (stolen_.size() < static_cast<std::size_t>(kMaxStolen)) stolen_.push_back(StolenHerd{today, target->house, code, taken});
}

void NeighbourSystem::forced_theft(World& world, PersonId house, bool to_pen, std::uint8_t wanted) {
    if (food_ == nullptr || !food_->enabled_for(settlement_)) return;
    const WarParams& w = war_.params;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t year = world.date().year;
    // The nearest neighbour that exists (a castro, not a group of «los de fuera»),
    // or the one asked for (P1462).
    std::uint8_t code = wanted < neighbour_code::kCount && exists(world, wanted, year) ? wanted : neighbour_code::kCount;
    for (std::uint8_t c = 0; c < neighbour_code::kCount && wanted >= neighbour_code::kCount; ++c) {
        const Neighbour& n = data_.neighbours[c];
        if (n.kind == neighbour_code::kGroup || !exists(world, c, year)) continue;
        if (code == neighbour_code::kCount || n.distance_m < data_.neighbours[code].distance_m) code = c;
    }
    if (code == neighbour_code::kCount) return;
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    const HouseFood* target = nullptr;
    for (const HouseFood& h : houses) {
        if (h.house == house) target = &h;
    }
    if (target == nullptr) return;
    std::array<std::int32_t, food_code::kSpecies> taken{};
    if (whole(target->heads[food_code::kCattle]) >= 1) {
        taken[food_code::kCattle] = 1;
    } else {
        std::int32_t goats = std::min(2, whole(target->heads[food_code::kGoat]));
        const std::int32_t sheep = std::min(2 - goats, whole(target->heads[food_code::kSheep]));
        taken[food_code::kGoat] = goats;
        taken[food_code::kSheep] = sheep;
    }
    NeighbourState& s = state_[code];
    s.last_theft = today;
    Rng rng = world.stream(stream_key(kPurposeTest, static_cast<std::uint64_t>(house), static_cast<std::uint64_t>(today)));
    std::int32_t thieves = static_cast<std::int32_t>(rng.uniform_int(w.thieves_min, w.thieves_max));
    if (s.size > 0) {
        const std::int32_t young = static_cast<std::int32_t>((Fixed::from_int(s.size) * w.young_men_share).floor_int());
        thieves = std::clamp(young, w.thieves_min, thieves);
    }
    TheftValue v;
    v.heard = to_pen;
    v.thieves = static_cast<std::uint8_t>(std::clamp(thieves, 0, 255));
    v.victim = 0;
    v.cattle = static_cast<std::uint8_t>(taken[food_code::kCattle]);
    v.sheep = static_cast<std::uint8_t>(taken[food_code::kSheep]);
    v.goats = static_cast<std::uint8_t>(taken[food_code::kGoat]);
    world.record_event(event_kind::kCattleTheft, target->house, code, v.pack());
    if (v.heads() == 0) return;
    if (to_pen) {
        if (forced_pen_day_ != today) forced_pen_houses_.clear();
        forced_pen_houses_.push_back(target->house);
        forced_pen_day_ = today;
    }
    tonight_.push_back(NightTheft{target->house, code, taken});
    if (stolen_.size() < static_cast<std::size_t>(kMaxStolen)) stolen_.push_back(StolenHerd{today, target->house, code, taken});
}

void NeighbourSystem::neighbours_rob(World& world, Rng& rng) {
    // Matiz 1a of 0058 (P667): every ordered pair of near castros (scale B,
    // Alto do Castro included) robs with the usual rules: robo_entre_vecinos a
    // year, x robo_parentesco between kin, x robo_hambre when the thief is
    // hungry, x robo_estacion in autumn and winter, never twice within
    // robo_dias_entre on the same victim. No chase: the outcome is stage 3's.
    const NeighbourParams& p = data_.params;
    const WarParams& w = war_.params;
    const std::int32_t year = world.date().year;
    const std::int64_t today = world.days_elapsed();
    const bool season = autumn_winter(month_of(world.date().day_of_year));
    // One draw per victim with the sum of the pairs' rates, then the thief
    // weighted by its own rate (the same chances as one draw per pair).
    std::array<bool, neighbour_code::kCount> near{};
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        near[c] = data_.neighbours[c].scale == conflict_scale::kB && exists(world, c, year);
    }
    for (std::uint8_t v = 0; v < neighbour_code::kCount; ++v) {
        if (!near[v]) continue;
        std::array<std::int64_t, neighbour_code::kCount> rates{};
        std::int64_t total = 0;
        for (std::uint8_t t = 0; t < neighbour_code::kCount; ++t) {
            if (t == v || !near[t]) continue;
            Fixed rate = p.theft_between;
            if (pair_kinship_[t][v] >= p.kinship_high) rate = rate * p.theft_kinship;
            if (state_[t].hunger >= p.hunger_threshold) rate = rate * p.theft_hunger;
            if (season) rate = rate * p.theft_season;
            if (conflicts_ != nullptr && conflicts_->pair_open(t, v)) rate = rate * p.theft_grievance;  // P717
            rates[t] = rate.raw();
            total += rate.raw();
        }
        if (total <= 0 || !rng.chance(per_day(Fixed::from_raw(total)))) continue;
        NeighbourState& vs = state_[v];
        if (vs.last_robbed >= 0 && today - vs.last_robbed < p.theft_gap_days) continue;
        Rng theft = world.stream(stream_key(kPurposeBetween, v, static_cast<std::uint64_t>(today)));
        std::int64_t pick = theft.uniform_int(0, total - 1);
        std::uint8_t t = v;
        for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
            if (pick < rates[c]) {
                t = c;
                break;
            }
            pick -= rates[c];
        }
        if (t == v) continue;
        vs.last_robbed = today;
        TheftValue tv;
        tv.heard = theft.chance(w.detect_base);
        std::int32_t n = static_cast<std::int32_t>(theft.uniform_int(w.stolen_cattle_min, w.stolen_cattle_max));
        if (tv.heard) n = static_cast<std::int32_t>((Fixed::from_int(n) * w.heard_taken).floor_int());
        tv.cattle = static_cast<std::uint8_t>(n);
        tv.thieves = static_cast<std::uint8_t>(theft.uniform_int(w.thieves_min, w.thieves_max));
        tv.victim = static_cast<std::uint8_t>(v + 1);
        world.record_event(event_kind::kCattleTheft, 0, t, tv.pack());
    }
}

void NeighbourSystem::rob_between(World& world, std::uint8_t thief, std::uint8_t victim) {
    // A revenge's fight between two neighbours (P715, P717): one theft out of
    // the daily draw, with the rules of neighbours_rob.
    const WarParams& w = war_.params;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t year = world.date().year;
    if (thief == victim || !exists(world, thief, year) || !exists(world, victim, year)) return;
    NeighbourState& vs = state_[victim];
    if (vs.last_robbed >= 0 && today - vs.last_robbed < data_.params.theft_gap_days) return;
    Rng theft = world.stream(stream_key(kPurposeForced, victim, static_cast<std::uint64_t>(today)));
    vs.last_robbed = today;
    TheftValue tv;
    tv.heard = theft.chance(w.detect_base);
    std::int32_t n = static_cast<std::int32_t>(theft.uniform_int(w.stolen_cattle_min, w.stolen_cattle_max));
    if (tv.heard) n = static_cast<std::int32_t>((Fixed::from_int(n) * w.heard_taken).floor_int());
    tv.cattle = static_cast<std::uint8_t>(n);
    tv.thieves = static_cast<std::uint8_t>(theft.uniform_int(w.thieves_min, w.thieves_max));
    tv.victim = static_cast<std::uint8_t>(victim + 1);
    world.record_event(event_kind::kCattleTheft, 0, thief, tv.pack());
}

void NeighbourSystem::on_day(World& world) {
    if (!enabled_) return;
    const Date date = world.date();
    const std::int32_t month = month_of(date.day_of_year);
    const std::int64_t today = world.days_elapsed();
    const NeighbourParams& p = data_.params;
    if (date.day_of_year == kYearStartDay) new_year(world, date.year, false);
    if (day_of_month(date.day_of_year) == 1) {
        // Fame back towards where it started, and Alto do Castro's size.
        for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
            NeighbourState& s = state_[c];
            if (s.fame < p.fame_initial) s.fame = std::min(p.fame_initial, s.fame + p.fame_return_month);
            if (s.fame > p.fame_initial) s.fame = std::max(p.fame_initial, s.fame - p.fame_return_month);
            if (data_.neighbours[c].kind == neighbour_code::kSimulated) s.size = count_living(world, mother_);
        }
        // Kinship fades without marriages: -1 every parentesco_olvido_anios.
        if (date.day_of_year == 0 && p.kinship_fade_years > 0 && date.year > kin_year_ &&
            (date.year - kin_year_) % p.kinship_fade_years == 0) {
            for (NeighbourState& s : state_) s.kinship = std::max(0, s.kinship - 1);
        }
    }
    // What the conflicts left yesterday (ADR 0063 §11.1): the fame (P712).
    const bool conflicts = conflicts_ != nullptr && conflicts_->enabled() && conflicts_->outputs_day() == today - 1;
    if (conflicts) {
        const std::span<const std::int32_t> fame = conflicts_->fame_changes();
        for (std::size_t c = 0; c < neighbour_code::kCount && c < fame.size(); ++c) {
            state_[c].fame = clamp100(static_cast<std::int64_t>(state_[c].fame) + fame[c]);
        }
        // Stage 4a: each of theirs dead of a wound takes one off their size (§16.1.8).
        const std::span<const std::int32_t> dead = conflicts_->neighbour_deaths();
        for (std::size_t c = 0; c < neighbour_code::kCount && c < dead.size(); ++c) {
            const Neighbour& n = data_.neighbours[c];
            if (dead[c] > 0 && n.kind == neighbour_code::kCastro) {
                state_[c].size = std::clamp(state_[c].size - dead[c], n.size_min, n.size_max);
            }
        }
        // P768: a revenge opened against us yesterday is a motive (from today).
        if (conflicts_->revenge_against_us_on(world, today - 1)) auto_alert(world, today - 1);
    }
    // ADR 0091: the people from outside of today's dawn (the arrivals record
    // them before any system's day): who left a castro of records takes one
    // off its size and who went back adds one; a «no» with an offence or a
    // quarrel taken in, distrust; one of theirs become «de aquí» by pairing, kinship.
    if (arrivals_ != nullptr && arrivals_->enabled()) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind < event_kind::kArrival || e.kind > event_kind::kArrivalLocal) continue;
            const std::uint8_t origin = arrival_value::origin_of(e.value);
            if (origin >= neighbour_code::kCount) continue;
            NeighbourState& s = state_[origin];
            const Neighbour& n = data_.neighbours[origin];
            if (e.kind == event_kind::kArrival && n.kind == neighbour_code::kCastro) {
                s.size = std::clamp(s.size - arrival_value::people_of(e.value), n.size_min, n.size_max);
            } else if (e.kind == event_kind::kArrivalLeft && n.kind == neighbour_code::kCastro) {
                s.size = std::clamp(s.size + arrival_value::left_people_of(e.value), n.size_min, n.size_max);
            } else if (e.kind == event_kind::kArrivalDecided) {
                s.distrust = clamp100(static_cast<std::int64_t>(s.distrust) + arrival_value::distrust_of(e.value));
            } else if (e.kind == event_kind::kArrivalLocal && arrival_value::kinship_of(e.value) > 0) {
                s.kinship = clamp100(static_cast<std::int64_t>(s.kinship) + arrival_value::kinship_of(e.value));
                kin_year_ = date.year;
            }
        }
    }
    // CF18 (ADR 0094): the weddings of today's dawn. One of ours: kinship
    // (the fading counts from it) and the size; between two: their pair's.
    if (weddings_ != nullptr && weddings_->enabled() && weddings_->recorded_day() == today) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kNeighbourMarriage) continue;
            if (wedding_value::between_of(e.value)) {
                const std::uint8_t a = wedding_value::neighbour_of(e.value);
                const std::uint8_t b = wedding_value::groom_of(e.value);
                if (a >= neighbour_code::kCount || b >= neighbour_code::kCount) continue;
                const auto k = static_cast<std::uint8_t>(std::min(100, pair_kinship_[a][b] + p.kinship_marriage));
                pair_kinship_[a][b] = k;
                pair_kinship_[b][a] = k;
                continue;
            }
            const std::uint8_t code = wedding_value::neighbour_of(e.value);
            if (code >= neighbour_code::kCount) continue;
            NeighbourState& s = state_[code];
            const Neighbour& n = data_.neighbours[code];
            s.kinship = clamp100(static_cast<std::int64_t>(s.kinship) + p.kinship_marriage);
            kin_year_ = date.year;
            if (n.kind == neighbour_code::kCastro) {
                s.size = std::clamp(s.size + (wedding_value::comes_of(e.value) ? -1 : 1), n.size_min, n.size_max);
            }
        }
    }
    // E4a (ADR 0092): what the castro gave out today (the food records it
    // before this day): the distrust, fame and kinship of the delivery, and
    // the distrust of the other castros towards one that did not return a gift.
    if (food_ != nullptr && food_->outside()) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.subject != settlement_) continue;
            if (e.kind == event_kind::kDelivery) {
                const outside_value::Delivery d = outside_value::delivery_of(e.value);
                if (d.neighbour >= neighbour_code::kCount) continue;
                NeighbourState& s = state_[d.neighbour];
                // P1701: the gift lowers the distrust the player sees (the
                // conflicts' grudges); without conflicts, this one.
                if (conflicts_ == nullptr || !conflicts_->enabled()) {
                    s.distrust = clamp100(static_cast<std::int64_t>(s.distrust) - d.distrust);
                }
                s.fame = clamp100(static_cast<std::int64_t>(s.fame) + d.fame);
                if (d.kinship > 0) {
                    s.kinship = clamp100(static_cast<std::int64_t>(s.kinship) + d.kinship);
                    kin_year_ = date.year;
                }
            } else if (e.kind == event_kind::kNeighbourGives && outside_value::gives_what(e.value) == outside_code::kNoReturn) {
                const std::uint8_t n = outside_value::gives_neighbour(e.value);
                // P1704: with the conflicts, their pair grudges (read by who mediates).
                if (n >= neighbour_code::kCount || (conflicts_ != nullptr && conflicts_->enabled())) continue;
                for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
                    if (c == n || data_.neighbours[c].kind != neighbour_code::kCastro) continue;
                    pair_distrust_[c][n] = static_cast<std::uint8_t>(
                        std::min<std::int32_t>(100, pair_distrust_[c][n] + outside_value::gives_distrust(e.value)));
                }
            }
        }
        read_bonds(world, today, today);  // P1700
    }
    // P767: an open revenge against us or an open account of a break is a motive.
    if (conflicts_ != nullptr && conflicts_->enabled() && conflicts_->motive_open()) last_motive_ = today;
    // P768: the term of «Atentos sola» is over.
    if (!by_player_ && stance_ == war_code::kAlert && auto_until_ >= 0 && today >= auto_until_) {
        if (keep_after_) {
            // P1190: it stays «Atentos», now the player's (event 65 Atentos → Atentos, kEnd).
            world.record_event(event_kind::kStanceChange, settlement_, war_code::kAlert,
                               stance_reason::value(war_code::kAlert, stance_reason::kEnd));
            by_player_ = true;
            stance_day_ = today;
            keep_after_ = false;
        } else {
            change_stance(world, war_code::kCalm, stance_reason::kEnd);
        }
        auto_until_ = -1;
    }
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        state_[c].hunger = hunger_of(static_cast<std::uint8_t>(c), month);
        if (conflicts_ != nullptr && conflicts_->enabled()) {
            state_[c].hunger = clamp100(static_cast<std::int64_t>(state_[c].hunger) +
                                        conflicts_->extra_hunger(static_cast<std::uint8_t>(c), today));
        }
    }
    tonight_.clear();
    thefts_day_ = today;
    Rng rng = world.stream(stream_key(kPurposeDay, static_cast<std::uint64_t>(today), 0));
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        const Fixed chance = theft_chance(world, c);
        if (chance > Fixed::zero() && rng.chance(chance)) try_theft(world, c);
    }
    neighbours_rob(world, rng);
    if (!forced_.empty()) {  // P1438: the test hook, after the daily draw (P1473: in the order asked)
        const std::vector<Forced> forced = std::move(forced_);
        forced_.clear();
        for (const Forced& f : forced) forced_theft(world, f.house, f.pen, f.neighbour);
    }
    // The thefts a revenge's fight brought (P715), after the daily draw.
    if (conflicts) {
        for (const ConflictSystem::ForcedTheft& f : conflicts_->forced_thefts()) {
            if (f.victim == conflict_value::kNoNeighbour) {
                NeighbourState& s = state_[f.thief];
                if (f.thief >= neighbour_code::kCount || !exists(world, f.thief, date.year)) continue;
                if (s.last_theft >= 0 && today - s.last_theft < p.theft_gap_days) continue;
                try_theft(world, f.thief);
            } else if (f.thief < neighbour_code::kCount && f.victim < neighbour_code::kCount) {
                rob_between(world, f.thief, f.victim);
            }
        }
    }
    // P768: a theft against us tonight (any attempt with a house) is a motive:
    // «Atentos» from tomorrow. Only with the conflicts (stage 4a); without
    // them the stance is the test hook's, as in stage 2.
    if (conflicts_ != nullptr && conflicts_->enabled()) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind == event_kind::kCattleTheft && e.subject != 0) {
                auto_alert(world, today);
                break;
            }
        }
    }
}

// ------------------------------------------------------------------ save

std::uint64_t NeighbourSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, enabled_ ? 1 : 0);
    h = hash_mix(h, settlement_);
    h = hash_mix(h, mother_);
    h = hash_mix(h, stance_);
    h = hash_mix(h, static_cast<std::uint64_t>(stance_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(agri_year_)));
    h = hash_mix(h, year_class_);
    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(kin_year_)));
    for (const NeighbourState& s : state_) {
        for (const std::int64_t v : {std::int64_t{s.size}, std::int64_t{s.hunger}, std::int64_t{s.hunger_offset},
                                     std::int64_t{s.kinship}, std::int64_t{s.fame}, std::int64_t{s.distrust},
                                     std::int64_t{s.open_conflicts}, s.last_theft, s.last_robbed}) {
            h = hash_mix(h, static_cast<std::uint64_t>(v));
        }
    }
    for (std::size_t a = 0; a < neighbour_code::kCount; ++a) {
        for (std::size_t b = 0; b < neighbour_code::kCount; ++b) {
            h = hash_mix(h, pair_kinship_[a][b]);
            h = hash_mix(h, pair_distrust_[a][b]);
        }
    }
    h = hash_mix(h, stolen_.size());
    for (const StolenHerd& st : stolen_) {
        h = hash_mix(h, static_cast<std::uint64_t>(st.day));
        h = hash_mix(h, st.house);
        h = hash_mix(h, st.neighbour);
        for (const std::int32_t n : st.heads) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n)));
    }
    if (by_player_ || auto_until_ != -1 || last_motive_ != -1) {
        h = hash_mix(h, by_player_ ? 1U : 0U);
        h = hash_mix(h, static_cast<std::uint64_t>(auto_until_));
        h = hash_mix(h, static_cast<std::uint64_t>(last_motive_));
    }
    if (keep_after_) h = hash_mix(h, 0x4B454550U);  // P1190, only when used
    h = hash_mix(h, static_cast<std::uint64_t>(thefts_day_));
    h = hash_mix(h, tonight_.size());
    for (const NightTheft& t : tonight_) {
        h = hash_mix(h, t.house);
        h = hash_mix(h, t.neighbour);
        for (const std::int32_t n : t.heads) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n)));
    }
    return h;
}

void NeighbourSystem::save(Writer& out) const {
    if (!enabled_) return;  // an empty block, as before this system existed
    out.u64(data_.fingerprint);
    out.u64(war_.fingerprint);
    out.u32(settlement_);
    out.u32(mother_);
    out.u8(stance_);
    out.i64(stance_day_);
    out.i64(enabled_day_);
    out.i32(agri_year_);
    out.u8(year_class_);
    out.i32(kin_year_);
    for (const NeighbourState& s : state_) {
        out.i32(s.size);
        out.i32(s.hunger);
        out.i32(s.hunger_offset);
        out.i32(s.kinship);
        out.i32(s.fame);
        out.i32(s.distrust);
        out.i32(s.open_conflicts);
        out.i64(s.last_theft);
        out.i64(s.last_robbed);
    }
    for (std::size_t a = 0; a < neighbour_code::kCount; ++a) {
        for (std::size_t b = 0; b < neighbour_code::kCount; ++b) {
            out.u8(pair_kinship_[a][b]);
            out.u8(pair_distrust_[a][b]);
        }
    }
    out.u32(static_cast<std::uint32_t>(stolen_.size()));
    for (const StolenHerd& st : stolen_) {
        out.i64(st.day);
        out.u32(st.house);
        out.u8(st.neighbour);
        for (const std::int32_t n : st.heads) out.i32(n);
    }
    out.i64(thefts_day_);
    out.u32(static_cast<std::uint32_t>(tonight_.size()));
    for (const NightTheft& t : tonight_) {
        out.u32(t.house);
        out.u8(t.neighbour);
        for (const std::int32_t n : t.heads) out.i32(n);
    }
    // The second part (stage 4a): only when it says something.
    if (by_player_ || auto_until_ != -1 || last_motive_ != -1) {
        out.boolean(by_player_);
        out.i64(auto_until_);
        out.i64(last_motive_);
        if (keep_after_) out.boolean(true);  // P1190: a third part, only when used
    }
}

bool NeighbourSystem::load(Reader& in) {
    if (in.at_end()) {
        enabled_ = false;
        settlement_ = kNoSettlement;
        mother_ = kNoSettlement;
        stance_ = war_code::kCalm;
        state_ = {};
        pair_kinship_ = {};
        pair_distrust_ = {};
        stolen_.clear();
        tonight_.clear();
        thefts_day_ = -1;
        by_player_ = false;
        auto_until_ = -1;
        last_motive_ = -1;
        keep_after_ = false;
        return true;
    }
    if (in.u64() != data_.fingerprint || in.u64() != war_.fingerprint) return false;
    const auto in_range = [](std::int64_t v, std::int64_t lo, std::int64_t hi) { return v >= lo && v <= hi; };
    const SettlementId settlement = in.u32();
    const SettlementId mother = in.u32();
    const std::uint8_t stance = in.u8();
    const std::int64_t stance_day = in.i64();
    const std::int64_t enabled_day = in.i64();
    const std::int32_t agri_year = in.i32();
    const std::uint8_t year_class = in.u8();
    const std::int32_t kin_year = in.i32();
    if (!in.ok() || settlement == kNoSettlement || stance > war_code::kDanger || stance_day < 0 || enabled_day < 0 ||
        year_class > food_code::kBadYear) {
        return false;
    }
    std::array<NeighbourState, neighbour_code::kCount> states{};
    for (NeighbourState& s : states) {
        s.size = in.i32();
        s.hunger = in.i32();
        s.hunger_offset = in.i32();
        s.kinship = in.i32();
        s.fame = in.i32();
        s.distrust = in.i32();
        s.open_conflicts = in.i32();
        s.last_theft = in.i64();
        s.last_robbed = in.i64();
        if (!in.ok() || !in_range(s.size, 0, 1000000) || !in_range(s.hunger, 0, 100) ||
            !in_range(s.hunger_offset, -100, 100) || !in_range(s.kinship, 0, 100) || !in_range(s.fame, 0, 100) ||
            !in_range(s.distrust, 0, 100) || !in_range(s.open_conflicts, 0, 1000) || s.last_theft < -1 ||
            s.last_robbed < -1) {
            return false;
        }
    }
    PairTable kin{};
    PairTable distrust{};
    for (std::size_t a = 0; a < neighbour_code::kCount; ++a) {
        for (std::size_t b = 0; b < neighbour_code::kCount; ++b) {
            kin[a][b] = in.u8();
            distrust[a][b] = in.u8();
            if (!in.ok() || kin[a][b] > 100 || distrust[a][b] > 100 || (a == b && (kin[a][b] | distrust[a][b]) != 0)) {
                return false;
            }
        }
    }
    const std::uint32_t herds = in.u32();
    if (!in.ok() || herds > static_cast<std::uint32_t>(kMaxStolen) || herds > in.remaining() / 29) return false;
    std::vector<StolenHerd> stolen(herds);
    for (StolenHerd& st : stolen) {
        st.day = in.i64();
        st.house = in.u32();
        st.neighbour = in.u8();
        for (std::int32_t& n : st.heads) {
            n = in.i32();
            if (!in_range(n, 0, 255)) return false;
        }
        if (!in.ok() || st.day < 0 || st.house == kNobody || st.neighbour >= neighbour_code::kCount) return false;
    }
    const std::int64_t thefts_day = in.i64();
    const std::uint32_t tonight = in.u32();
    if (!in.ok() || thefts_day < -1 || tonight > neighbour_code::kCount) return false;
    std::vector<NightTheft> night(tonight);
    for (NightTheft& t : night) {
        t.house = in.u32();
        t.neighbour = in.u8();
        for (std::int32_t& n : t.heads) {
            n = in.i32();
            if (!in_range(n, 0, 255)) return false;
        }
        if (!in.ok() || t.house == kNobody || t.neighbour >= neighbour_code::kCount) return false;
    }
    bool by_player = false;
    std::int64_t auto_until = -1;
    std::int64_t last_motive = -1;
    if (!in.at_end()) {
        by_player = in.boolean();
        auto_until = in.i64();
        last_motive = in.i64();
        if (!in.ok() || auto_until < -1 || last_motive < -1 || (by_player && stance == war_code::kCalm)) return false;
    }
    bool keep_after = false;
    if (!in.at_end()) {
        keep_after = in.boolean();
        if (!in.ok() || !keep_after || by_player || auto_until < 0 || stance != war_code::kAlert) return false;
    }
    if (!in.ok() || !in.at_end()) return false;
    by_player_ = by_player;
    auto_until_ = auto_until;
    last_motive_ = last_motive;
    keep_after_ = keep_after;
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    stance_ = stance;
    stance_day_ = stance_day;
    enabled_day_ = enabled_day;
    agri_year_ = agri_year;
    year_class_ = year_class;
    kin_year_ = kin_year;
    state_ = states;
    pair_kinship_ = kin;
    pair_distrust_ = distrust;
    stolen_ = std::move(stolen);
    thefts_day_ = thefts_day;
    tonight_ = std::move(night);
    return true;
}

}  // namespace galsim
