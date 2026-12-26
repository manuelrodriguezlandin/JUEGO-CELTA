// The barter inside the castro, E3a of the economy (design docs/diseno/economia.md
// §17.1-§17.5, P1121-P1128; ADR 0080). Once a week (the day % 7 ==
// trueque_dia_semana) the houses with a lack look for a trade with the houses
// they may trade with (no close kin, no open conflict, no overdue debt between
// them) that have what they lack above their floor. A trade is done if each
// house values what it gets more than what it gives, by its demand, and it
// settles at the midpoint of the two bounds (the geometric mean). Goods move
// between the shares of the houses: the castro's ledger never changes, and a
// trade leaves no debt, bond nor trust.
//
// Determinism: integers and Fixed only; the only draw is the mood of each
// house a week (stream TRDE: house, week); houses in id order.

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/prestige.hpp"
#include "galsim/skills.hpp"
#include "galsim/trade.hpp"
#include "galsim/world.hpp"

namespace galsim {

using namespace food_code;

// ------------------------------------------------------------ the pure rules

namespace trade_rules {

namespace {
constexpr std::int64_t kInf = std::int64_t{1} << 61;

// The value of a length at a need (floor), never negative.
std::int64_t piece(std::int64_t len, Fixed need) noexcept {
    return len > 0 && need > Fixed::zero() ? mul_q32(len, need.raw()) : 0;
}
// The least L with piece(L, need) >= value (value > 0, need > 0).
std::int64_t least_len(std::int64_t value, Fixed need) noexcept {
    std::int64_t l = div_q32(value, need.raw());
    while (l > 0 && piece(l - 1, need) >= value) --l;
    while (piece(l, need) < value) ++l;
    return l;
}
// The most L with piece(L, need) <= value (value >= 0, need > 0).
std::int64_t most_len(std::int64_t value, Fixed need) noexcept {
    std::int64_t l = div_q32(value, need.raw());
    while (l > 0 && piece(l, need) > value) --l;
    while (piece(l + 1, need) <= value) ++l;
    return l;
}
// Segment i: [start(i), end(i)): (-inf, b0), [b0, b1), [b1, b2), [b2, inf).
std::array<std::int64_t, 5> bounds(const Tiers& t) noexcept {
    const std::int64_t b0 = t.breaks[0];
    const std::int64_t b1 = std::max(t.breaks[1], b0);
    const std::int64_t b2 = std::max(t.breaks[2], b1);
    return {-kInf, b0, b1, b2, kInf};
}
}  // namespace

std::int64_t stretch(const Tiers& t, std::int64_t from, std::int64_t to) noexcept {
    if (to <= from) return 0;
    const std::array<std::int64_t, 5> b = bounds(t);
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const std::int64_t lo = std::max(from, b[i]);
        const std::int64_t hi = std::min(to, b[i + 1]);
        if (hi > lo) sum += piece(hi - lo, t.need[i]);
    }
    return sum;
}

std::int64_t fill_for(const Tiers& t, std::int64_t x, std::int64_t value) noexcept {
    if (value <= 0) return 0;
    const std::array<std::int64_t, 5> b = bounds(t);
    std::int64_t q = 0;
    std::int64_t pos = x;
    for (std::size_t i = 0; i < 4; ++i) {
        if (pos >= b[i + 1]) continue;
        const bool last = i == 3;
        const std::int64_t len = last ? kInf : b[i + 1] - pos;
        const std::int64_t full = last ? kInf : piece(len, t.need[i]);
        if (value <= full) {
            if (t.need[i] <= Fixed::zero()) return kNever;
            return std::min(kNever, q + least_len(value, t.need[i]));
        }
        value -= full;
        q += len;
        pos = b[i + 1];
    }
    return kNever;
}

std::int64_t empty_for(const Tiers& t, std::int64_t x, std::int64_t value) noexcept {
    if (value < 0) return 0;
    const std::array<std::int64_t, 5> b = bounds(t);
    std::int64_t q = 0;
    std::int64_t pos = x;
    for (std::size_t k = 4; k-- > 0;) {
        if (pos <= b[k]) continue;  // segment k starts at b[k]
        const bool first = k == 0;
        const std::int64_t len = first ? kInf : pos - b[k];
        const std::int64_t full = first ? kInf : piece(len, t.need[k]);
        if (full <= value) {
            value -= full;
            q += len;
            pos = b[k];
            continue;
        }
        if (t.need[k] <= Fixed::zero()) return kNever;
        return std::min(kNever, q + most_len(value, t.need[k]));
    }
    return kNever;
}

std::uint64_t isqrt(std::uint64_t v) noexcept {
    if (v < 2) return v;
    std::uint64_t r = 0;
    std::uint64_t bit = std::uint64_t{1} << 62;
    while (bit > v) bit >>= 2;
    while (bit != 0) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

std::int64_t div_fixed(std::int64_t value, Fixed e) noexcept {
    if (value <= 0) return 0;
    return e > Fixed::zero() ? div_q32(value, e.raw()) : kNever;
}

std::int64_t mul_fixed(std::int64_t value, Fixed e) noexcept {
    return value > 0 && e > Fixed::zero() ? mul_q32(value, e.raw()) : 0;
}

std::int64_t midpoint(std::int64_t lo, std::int64_t hi, Fixed shift) noexcept {
    lo = std::max<std::int64_t>(lo, 1);
    hi = std::max(hi, lo);
    const auto ulo = static_cast<std::uint64_t>(lo);
    const auto uhi = static_cast<std::uint64_t>(hi);
    std::int64_t m = uhi <= UINT64_MAX / ulo ? static_cast<std::int64_t>(isqrt(ulo * uhi))
                                              : static_cast<std::int64_t>(isqrt(ulo) * isqrt(uhi));
    m = std::clamp(m, lo, hi);
    if (shift > Fixed::zero()) m += mul_fixed(m, shift);
    else if (shift < Fixed::zero()) m -= mul_fixed(m, -shift);
    return std::clamp(m, lo, hi);
}

Fixed speech_shift(std::int32_t level_diff, Fixed step, Fixed max) noexcept {
    const Fixed s = step * Fixed::from_int(level_diff);
    return std::clamp(s, -max, max);
}

std::int64_t rate_x1000(std::int64_t value, std::int64_t per_unit) noexcept {
    if (value <= 0 || per_unit <= 0) return 0;
    // value x 1000 / per_unit without overflow (value < 2^53 by far).
    return value >= (std::int64_t{1} << 53) ? value / per_unit * 1000 : value * 1000 / per_unit;
}

std::int64_t median(std::span<std::int64_t> v) noexcept {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[(v.size() - 1) / 2];
}

std::int64_t usual_rate(std::int64_t offer_median, std::int64_t demand_median, std::int64_t all_median) noexcept {
    if (offer_median > 0 && demand_median > 0) {
        return midpoint(std::min(offer_median, demand_median), std::max(offer_median, demand_median), Fixed::zero());
    }
    return all_median;
}

std::int8_t arrow(std::int64_t now, std::int64_t before, Fixed share) noexcept {
    if (before <= 0) return 0;
    const std::int64_t band = mul_fixed(before, share);
    if (now > before + band) return 1;
    if (now < before - band) return -1;
    return 0;
}

}  // namespace trade_rules

// ------------------------------------------------------------ the food's side

std::int64_t FoodSystem::head_kcal(std::size_t species) const noexcept {
    if (species >= kSpecies) return 0;
    const SpeciesFood& f = data_.species[species];
    const Fixed meat = f.meat_kg_per_head * f.kcal_per_kg_meat;
    const Fixed milk = f.births_per_head * f.milk_litres_per_birth * f.kcal_per_litre *
                       Fixed::from_int(data_.params.milk_value_years);
    return std::max<std::int64_t>(0, (meat + milk).floor_int());
}

namespace {

constexpr std::uint64_t kTradeStreamTag = 0x54524445ULL << 32;  // "TRDE"
constexpr std::uint64_t kPurposeMood = 1;                       // (house, week)

std::uint64_t trade_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kTradeStreamTag | purpose), a), b);
}

constexpr std::uint8_t kStoreGood = trade_good::kGrain;  // grain and beans in proportion (what a short house asks)

}  // namespace

namespace detail {

// A house as the trade sees it this week.
struct TradeHouse {
    PersonId id = kNobody;    // lowest member
    PersonId head = kNobody;
    std::int64_t need = 0;    // kcal a day
    std::int64_t free = 0;    // food + acorns: the position of the food (§15.3)
    trade_rules::Tiers food;  // lo justo, el margen, twice el margen
    food_classes::Classes classes{};
    std::array<std::int64_t, kSpecies> heads{};  // Fixed raw
    std::array<trade_rules::Tiers, kSpecies> herd{};
    std::array<std::int64_t, kSpecies> red_line{};  // ganado_rojo of the castro's level (raw heads)
    std::array<std::int64_t, kSpecies> red_floor{}; // trueque_suelo_ganado: what the house in red keeps
    std::uint8_t herd_known = 0;                    // bit k: the castro's level of k is known
    std::uint8_t window = 0;                        // bit c: within pedir_simiente_dias of the sowing of c
    std::array<std::int64_t, kCrops> seed_pos{};    // kcal: seed kept + grain of the crop
    std::array<std::int64_t, kCrops> seed_kcal{};   // kcal: the seed kept
    std::array<trade_rules::Tiers, kCrops> seed{};  // lo justo and el margen of the seed (kcal)
    bool hungry = false;
    bool overdue = false;  // owes an overdue debt to someone
    Fixed demand;          // its own demand this week (character and mood)
    std::int32_t speech = 0;
    std::int32_t asked = 0;  // trades as the one who asks this week
    std::int32_t gave = 0;   // ... as the one who gives

    std::int64_t just() const noexcept { return food.breaks[0]; }
    std::int64_t margin() const noexcept { return food.breaks[1]; }
    bool in_window(std::size_t crop) const noexcept { return crop < kCrops && ((window >> crop) & 1U) != 0; }
    // Grain of `crop` it keeps for its seed (never given): up to el margen of the seed.
    std::int64_t kept_grain(std::size_t crop) const noexcept {
        if (!in_window(crop)) return 0;
        return std::clamp<std::int64_t>(seed[crop].breaks[1] - seed_kcal[crop], 0, std::max<std::int64_t>(0, classes[crop]));
    }
};

// The castro this week: the houses, who is in which, and the days to each sowing.
struct TradeWeek {
    std::vector<TradeHouse> h;
    std::vector<std::pair<PersonId, std::size_t>> member_of;  // sorted
    std::array<std::int32_t, kCrops> until{};                 // -1: out of the window
    std::size_t group_of(PersonId id) const {
        const auto it = std::lower_bound(member_of.begin(), member_of.end(), std::make_pair(id, std::size_t{0}));
        return it != member_of.end() && it->first == id ? it->second : h.size();
    }
    std::size_t group_of_list(std::span<const PersonId> list) const {
        for (const PersonId id : list) {
            const std::size_t g = group_of(id);
            if (g < h.size()) return g;
        }
        return h.size();
    }
};

}  // namespace detail

namespace {

using detail::TradeHouse;

// What a thing is worth to a house (§17.2): one definition for the weekly
// barter and for what the larder says «se suele dar» (E3b).
struct Valuer {
    const FoodParams& p;
    std::array<std::int64_t, kSpecies> head_value{};
    static constexpr std::int64_t kOne = Fixed::kOneRaw;

    // Receiving fills upwards, giving empties downwards; the grain of a crop
    // in its window first fills the seed (x factor_simiente), then the food.
    std::int64_t seed_value(const TradeHouse& t, std::size_t c, std::int64_t q) const {
        return trade_rules::mul_fixed(trade_rules::stretch(t.seed[c], t.seed_pos[c], t.seed_pos[c] + q), p.seed_factor);
    }
    std::int64_t seed_room(const TradeHouse& t, std::size_t c) const {
        return t.in_window(c) ? std::max<std::int64_t>(0, t.seed[c].breaks[1] - t.seed_pos[c]) : 0;
    }
    std::int64_t get_food(const TradeHouse& t, std::uint8_t good, std::int64_t q) const {
        if (good < kCrops && t.in_window(good)) {
            const std::int64_t layer = std::min(q, seed_room(t, good));
            return seed_value(t, good, layer) + trade_rules::stretch(t.food, t.free + layer, t.free + q);
        }
        return trade_rules::stretch(t.food, t.free, t.free + q);
    }
    // The least food of `good` whose value to `t` reaches `value`.
    std::int64_t food_for(const TradeHouse& t, std::uint8_t good, std::int64_t value) const {
        using namespace trade_rules;
        if (value <= 0) return 0;
        if (good < kCrops && t.in_window(good)) {
            const std::int64_t room = seed_room(t, good);
            const std::int64_t full = seed_value(t, good, room);
            if (value <= full) {
                std::int64_t target = div_fixed(value, p.seed_factor);
                while (mul_fixed(target, p.seed_factor) < value) ++target;
                return std::min(room, fill_for(t.seed[good], t.seed_pos[good], target));
            }
            const std::int64_t rest = fill_for(t.food, t.free + room, value - full);
            return rest >= kNever ? kNever : room + rest;
        }
        return fill_for(t.food, t.free, value);
    }
    std::int64_t give_food(const TradeHouse& t, std::int64_t q) const { return trade_rules::stretch(t.food, t.free - q, t.free); }
    std::int64_t heads_value(const TradeHouse& t, std::size_t k, std::int64_t raw_from, std::int64_t raw_to) const {
        return trade_rules::mul_q32(trade_rules::stretch(t.herd[k], raw_from, raw_to), head_value[k]);
    }
    std::int64_t get_heads(const TradeHouse& t, std::size_t k, std::int64_t whole) const {
        return heads_value(t, k, t.heads[k], t.heads[k] + whole * kOne);
    }
    std::int64_t give_heads(const TradeHouse& t, std::size_t k, std::int64_t whole) const {
        return heads_value(t, k, t.heads[k] - whole * kOne, t.heads[k]);
    }
    // What a house may give (§17.2, its floors): food above el margen (never
    // the grain it keeps for its seed); heads above ganado_ambar, or, for the
    // house that asks with the food in red, above ganado_rojo, and with
    // hunger, to the last one (P1139: never the last cow without hunger).
    static std::uint8_t store_mask(const TradeHouse& t) {
        std::uint8_t mask = kStoreMask;
        for (std::size_t c = 0; c < kCrops; ++c) {
            if (t.kept_grain(c) > 0) mask = static_cast<std::uint8_t>(mask & ~(1U << c));
        }
        return mask;
    }
    static std::int64_t spare_food(const TradeHouse& t, std::uint8_t good) {
        const std::int64_t above = t.free - t.margin();
        if (above <= 0) return 0;
        if (good == kStoreGood) {
            const std::uint8_t mask = store_mask(t);
            std::int64_t store = 0;
            for (std::size_t c = 0; c < kCrops; ++c) {
                if (((static_cast<unsigned>(mask) >> c) & 1U) != 0) store += std::max<std::int64_t>(0, t.classes[c]);
            }
            return std::min(above, store);
        }
        if (good >= kCrops) return 0;
        return std::min(above, std::max<std::int64_t>(0, t.classes[good]) - t.kept_grain(good));
    }
    static std::int64_t spare_heads(const TradeHouse& t, std::size_t k, std::uint8_t lack) {
        if (((t.herd_known >> k) & 1U) == 0 || t.heads[k] < kOne) return 0;
        const std::int64_t whole = t.heads[k] / kOne;
        std::int64_t line = t.herd[k].breaks[1];
        if (lack == trade_lack::kHunger) line = 0;
        else if (lack == trade_lack::kFood) line = t.red_floor[k];
        std::int64_t above = t.heads[k] > line ? (t.heads[k] - line) / kOne : 0;
        above = std::min(above, whole);
        if (k == kCattle && lack == trade_lack::kFood) above = std::min(above, whole - 1);
        return std::max<std::int64_t>(0, above);
    }
};

}  // namespace

void FoodSystem::trade_houses(const World& world, const CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                              std::span<const PersonId> ids, detail::TradeWeek& out, bool appraise_only,
                              std::span<const HouseFood> given) const {
    using namespace trade_rules;
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const std::size_t n = groups.size();
    const std::array<Fixed, 4> needs = {p.need_red, p.need_amber, p.need_green, p.need_spare};
    const Fixed herd_red = larder_ != nullptr ? larder_->params.herd_red : Fixed::lit(0.5);
    const Fixed herd_amber = larder_ != nullptr ? larder_->params.herd_amber : Fixed::lit(0.9);
    const Fixed seed_margin = larder_ != nullptr ? larder_->params.seed_margin : Fixed::lit(0.10);
    const Fixed kcal_per_g = p.kcal_per_kg / Fixed::from_int(1000);
    const auto kcal_of_g = [&](std::int64_t g) {
        return mul_q32(std::max<std::int64_t>(0, g), kcal_per_g.raw());
    };
    const std::optional<std::array<std::int64_t, 3>> n106 = norm_in_force(order_kind::kHarvestStore, sid, today);
    const std::int64_t reserve_weeks = n106 ? (*n106)[0] : 0;

    // The seed windows (as the help between kin, P1067): days to each sowing.
    const std::int32_t doy = world.date().day_of_year;
    std::array<std::int32_t, kCrops>& until = out.until;
    until.fill(-1);
    {
        std::array<std::int32_t, kCrops> sow{};
        sow[kBean] = p.day_sow_beans;
        sow[kMillet] = p.day_sow_millets;
        sow[kFoxtail] = p.day_sow_millets;
        sow[kSpelt] = p.day_sow_winter;
        sow[kBarley] = p.day_sow_winter;
        for (std::size_t c = 0; c < kCrops; ++c) {
            const std::int32_t u = (sow[c] - doy + kDaysPerYear) % kDaysPerYear;
            if (p.seed_ask_days > 0 && u > 0 && u <= p.seed_ask_days) until[c] = u;
        }
    }

    // Who is in which house (small: the castro's living people).
    out.member_of.clear();
    for (std::size_t g = 0; g < n; ++g) {
        for (const PersonId id : groups[g]) out.member_of.emplace_back(id, g);
    }
    std::sort(out.member_of.begin(), out.member_of.end());

    // Each house this week.
    std::vector<TradeHouse>& h = out.h;
    h.assign(n, TradeHouse{});
    // Lo justo depends on the house and the day, not on what it holds: the
    // larder reads it again after the barter the same day (E-M9).
    if (trade_just_day_ != today) {
        trade_just_.clear();
        trade_just_day_ = today;
    }
    const auto just_of = [&](const HouseFood& hf, PersonId first) {
        for (const auto& [who, just] : trade_just_) {
            if (who == first) return just;
        }
        const std::int64_t just = just_kcal(world, sid, hf, today);
        trade_just_.emplace_back(first, just);
        return just;
    };
    const std::int64_t week = today / 7;
    for (std::size_t g = 0; g < n; ++g) {
        TradeHouse& t = h[g];
        // The houses of today already summed (houses_processed, the same sums
        // as group: DV8), or summed here.
        const bool have = given.size() == n && given[g].house == groups[g].front();
        HouseFood made;
        if (!have) made = group(world, groups[g], today);
        const HouseFood& hf = have ? given[g] : made;
#ifndef NDEBUG
        if (have) {
            const HouseFood check = group(world, groups[g], today);
            assert(check.members == hf.members && check.need_day == hf.need_day && check.food == hf.food &&
                   check.classes == hf.classes && check.acorns == hf.acorns && check.heads == hf.heads &&
                   check.seed_g == hf.seed_g && check.units_x100 == hf.units_x100);
        }
#endif
        t.id = ids[g];
        t.need = hf.need_day;
        t.free = hf.food + hf.acorns;
        const std::int64_t just = just_of(hf, groups[g].front());
        const std::int64_t margin = margin_line(just, hf.need_day, reserve_weeks);
        t.food.breaks = {just, margin, trade_rules::spare_line(margin)};
        t.food.need = needs;
        t.classes = hf.classes;
        for (std::size_t k = 0; k < kSpecies; ++k) {
            t.heads[k] = hf.heads[k].raw();
            const std::int64_t level = castro.level[k];
            if (level <= 0 || hf.units_x100 <= 0) continue;
            const std::int64_t at_level = std::min<std::int64_t>(level, std::int64_t{1} << 44) * hf.units_x100 / 100;  // raw heads at 100 %
            t.herd[k].breaks = {mul_q32(at_level, herd_red.raw()), mul_q32(at_level, herd_amber.raw()),
                                mul_q32(at_level, p.herd_spare.raw())};
            t.herd[k].need = needs;
            t.red_line[k] = t.herd[k].breaks[0];
            t.red_floor[k] = mul_q32(at_level, p.trade_herd_floor.raw());
            t.herd_known = static_cast<std::uint8_t>(t.herd_known | (1U << k));
        }
        for (std::size_t c = 0; c < kCrops; ++c) {
            if (until[c] < 0) continue;
            const Fixed seed_g_per_ha = data_.seed_kg_per_ha(c) * Fixed::from_int(1000);
            const std::int64_t want_g = std::max<std::int64_t>(0, (planned_area(world, sid, groups[g], c) * seed_g_per_ha).floor_int());
            if (want_g <= 0) continue;
            const std::int64_t keep_g = want_g + mul_q32(want_g, seed_margin.raw());
            t.window = static_cast<std::uint8_t>(t.window | (1U << c));
            t.seed_kcal[c] = kcal_of_g(hf.seed_g[c]);
            t.seed_pos[c] = t.seed_kcal[c] + std::max<std::int64_t>(0, hf.classes[c]);
            t.seed[c].breaks = {kcal_of_g(want_g), kcal_of_g(keep_g), kcal_of_g(keep_g)};
            t.seed[c].need = needs;
        }
        if (appraise_only) continue;  // the larder: no head, demand nor speech (E-M9)
        t.head = assembly_ != nullptr ? assembly_->head_of(world, groups[g], today) : kNobody;
        if (t.head == kNobody) t.head = groups[g].front();
        if (t.free < just) {
            for (const PersonId id : groups[g]) t.hungry = t.hungry || hunger_of(id) > 0;
        }
        t.demand = p.ask_base;
        if (assembly_ != nullptr) {
            t.demand = assembly_->generosity_of(world, t.head) >= Fixed::zero() ? p.ask_generous : p.ask_jealous;
        }
        Rng mood = world.stream(trade_key(kPurposeMood, ids[g], static_cast<std::uint64_t>(week)));
        t.demand = t.demand + (mood.uniform_fixed() * Fixed::from_int(2) - Fixed::one()) * p.ask_noise;
        // P1358: the house with hunger does not haggle (demand 1, without character nor mood).
        if (t.hungry) t.demand = p.ask_hunger;
        if (skills_ != nullptr) t.speech = std::max(0, skills_->level(t.head, skill_code::kSpeech));
    }
    if (appraise_only) return;
    for (const Debt& d : debts_) {
        if (d.settlement != sid || !d.overdue) continue;
        const std::size_t b = out.group_of_list(d.borrower);
        if (b < n) h[b].overdue = true;
    }
}

std::vector<TradeAppraisal> FoodSystem::trade_appraisals(const World& world, SettlementId settlement,
                                                         const std::array<std::int64_t, kClasses>& unit_kcal,
                                                         std::span<const HouseFood> houses) const {
    std::vector<TradeAppraisal> out;
    if (!trade_) return out;
    const std::int64_t today = world.days_elapsed();
    const CastroFood* castro = nullptr;
    for (const CastroFood& c : settlements_) castro = c.id == settlement ? &c : castro;
    const Processed* done = nullptr;
    for (const Processed& c : processed_) done = c.settlement == settlement && c.day == today ? &c : done;
    if (castro == nullptr || done == nullptr || done->groups.empty()) return out;
    std::vector<PersonId> ids;
    ids.reserve(done->groups.size());
    for (const std::vector<PersonId>& g : done->groups) ids.push_back(g.front());
    detail::TradeWeek week;
    trade_houses(world, *castro, done->groups, ids, week, true, houses);
    Valuer v{data_.params, {}};
    for (std::size_t k = 0; k < kSpecies; ++k) v.head_value[k] = head_kcal(k);
    constexpr std::int64_t kOne = Fixed::kOneRaw;
    out.resize(week.h.size());
    for (std::size_t g = 0; g < week.h.size(); ++g) {
        const TradeHouse& t = week.h[g];
        TradeAppraisal& a = out[g];
        a.house = done->groups[g].front();
        const bool food_short = t.free < t.margin();
        for (std::uint8_t c = 0; c <= kBean; ++c) {
            const std::int64_t unit = std::max<std::int64_t>(1, unit_kcal[c]);
            a.get[c] = v.get_food(t, c, unit);
            a.give[c] = v.give_food(t, unit);
            a.amount[c] = std::max<std::int64_t>(0, t.classes[c]);
            if (Valuer::spare_food(t, c) >= unit) a.spare = static_cast<std::uint16_t>(a.spare | (1U << c));
            const bool seed_short = c < kCrops && t.in_window(c) && t.seed_pos[c] < t.seed[c].breaks[1];
            if (food_short || seed_short) a.short_of = static_cast<std::uint16_t>(a.short_of | (1U << c));
            if (seed_short) a.seed_short = static_cast<std::uint16_t>(a.seed_short | (1U << c));
        }
        for (std::size_t k = 0; k < kSpecies; ++k) {
            const std::uint8_t good = trade_good::of_species(k);
            a.amount[good] = std::max<std::int64_t>(0, t.heads[k]);
            if (((t.herd_known >> k) & 1U) == 0) continue;
            a.get[good] = v.get_heads(t, k, 1);
            a.give[good] = t.heads[k] >= kOne ? v.give_heads(t, k, 1) : 0;
            if (Valuer::spare_heads(t, k, 0) >= 1) a.spare = static_cast<std::uint16_t>(a.spare | (1U << good));
            if (t.heads[k] < t.herd[k].breaks[1]) a.short_of = static_cast<std::uint16_t>(a.short_of | (1U << good));
        }
    }
    return out;
}

namespace {

// The demand of `self` towards `other` (§17.3, P1124): its own (character and
// mood), with the pieces of the pair. Never below 1: a house never accepts to
// lose by its own reckoning (E-M25 «por construcción»; with grade 2 and a
// generous head the pieces of P1124 could add up to 0,90).
Fixed trade_demand(const FoodParams& p, const TradeHouse& self, const TradeHouse& other, const detail::TradePair& pr) {
    Fixed e = self.demand;
    if (pr.grade == 2) e += p.ask_grade2;
    if (pr.closed) e += p.ask_dispute;
    if (other.overdue) e += p.ask_overdue;
    return std::max(e, Fixed::one());
}

}  // namespace

detail::TradePair FoodSystem::trade_pair(const World& world, SettlementId sid, const detail::TradeWeek& tw, Bonds& bonds,
                                         std::size_t a, std::size_t b) const {
    detail::TradePair pr;
    const std::int64_t today = world.days_elapsed();
    pr.grade = bonds.grade(a, b);
    if (conflicts_ != nullptr) {
        const std::int64_t window = static_cast<std::int64_t>(conflicts_->data().params.ladder_years) * kDaysPerYear;
        for (const Conflict& c : conflicts_->conflicts()) {
            if (!c.inside()) continue;
            const std::size_t x = tw.group_of(c.house);
            const std::size_t y = tw.group_of(c.accused);
            if (!((x == a && y == b) || (x == b && y == a))) continue;
            if (c.open()) pr.open = true;
            else if (c.closed <= today && today - c.closed <= window) pr.closed = true;
        }
    }
    for (const Debt& d : debts_) {
        if (d.settlement != sid || !d.overdue || d.lender.empty()) continue;
        const std::size_t x = tw.group_of_list(d.borrower);
        const std::size_t y = tw.group_of_list(d.lender);
        pr.overdue = pr.overdue || (x == a && y == b) || (x == b && y == a);
    }
    return pr;
}

void FoodSystem::trade_week(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                            const std::vector<PersonId>& ids) {
    using namespace trade_rules;
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const std::size_t n = groups.size();
    if (trades_day_ != today) {
        trades_.clear();
        trades_day_ = today;
    }
    if (n < 2) return;
    constexpr std::int64_t kOne = Fixed::kOneRaw;
    const std::int64_t kg_kcal = std::max<std::int64_t>(1, p.kcal_per_kg.floor_int());
    const std::int64_t week = today / 7;
    detail::TradeWeek tw;
    trade_houses(world, castro, groups, ids, tw);
    std::vector<TradeHouse>& h = tw.h;
    const std::array<std::int32_t, kCrops>& until = tw.until;
    Valuer v{p, {}};
    for (std::size_t k = 0; k < kSpecies; ++k) v.head_value[k] = head_kcal(k);
    const std::array<std::int64_t, kSpecies>& head_value = v.head_value;
    const auto get_food = [&](const TradeHouse& t, std::uint8_t good, std::int64_t q) { return v.get_food(t, good, q); };
    const auto food_for = [&](const TradeHouse& t, std::uint8_t good, std::int64_t value) { return v.food_for(t, good, value); };
    const auto give_food = [&](const TradeHouse& t, std::int64_t q) { return v.give_food(t, q); };
    const auto get_heads = [&](const TradeHouse& t, std::size_t k, std::int64_t whole) { return v.get_heads(t, k, whole); };
    const auto give_heads = [&](const TradeHouse& t, std::size_t k, std::int64_t whole) { return v.give_heads(t, k, whole); };
    const auto store_mask = [](const TradeHouse& t) { return Valuer::store_mask(t); };
    const auto spare_food = [](const TradeHouse& t, std::uint8_t good) { return Valuer::spare_food(t, good); };
    const auto spare_heads = [](const TradeHouse& t, std::size_t k, std::uint8_t lack) { return Valuer::spare_heads(t, k, lack); };

    // Each house's most urgent lack (§17.5, P1127).
    struct Ask {
        std::size_t g = 0;
        std::uint8_t lack = 0;
        std::uint8_t good = 0;     // what it asks (kStoreGood, a crop or a head good)
        std::int64_t want = 0;     // kcal, or whole heads
    };
    std::vector<Ask> asks;
    for (std::size_t g = 0; g < n; ++g) {
        const TradeHouse& t = h[g];
        if (t.need <= 0) continue;
        bool seed_short = false;
        for (std::size_t c = 0; c < kCrops; ++c) seed_short = seed_short || (t.in_window(c) && t.seed_pos[c] < t.seed[c].breaks[0]);
        trade_stats_.seed_short += seed_short ? 1 : 0;
        trade_stats_.seed_short_red += seed_short && t.free < t.just() ? 1 : 0;
        // P1333: the seed before the food in red (sowing less is next year's
        // hunger), never before the hunger.
        const bool red = t.free < t.just();
        const std::int64_t food_want = std::min(t.just() - t.free, static_cast<std::int64_t>(p.trade_weeks) * 7 * t.need);
        if (red && t.hungry) {
            asks.push_back(Ask{g, trade_lack::kHunger, kStoreGood, food_want});
            continue;
        }
        std::size_t crop = kCrops;
        for (std::size_t c = 0; c < kCrops; ++c) {
            if (!t.in_window(c) || t.seed_pos[c] >= t.seed[c].breaks[0]) continue;
            if (crop == kCrops || until[c] < until[crop]) crop = c;
        }
        if (crop < kCrops) {
            asks.push_back(Ask{g, trade_lack::kSeed, static_cast<std::uint8_t>(crop), t.seed[crop].breaks[0] - t.seed_pos[crop]});
            continue;
        }
        if (red) {
            asks.push_back(Ask{g, trade_lack::kFood, kStoreGood, food_want});
            continue;
        }
        if (t.free <= t.margin()) continue;
        std::size_t species = kSpecies;
        for (std::size_t k = 0; k < kSpecies; ++k) {
            if (((t.herd_known >> k) & 1U) == 0 || t.heads[k] >= t.red_line[k] || t.red_line[k] <= 0) continue;
            // The lowest heads / red line (cross-multiplied).
            if (species == kSpecies ||
                mul_q32(std::max<std::int64_t>(t.heads[k], 1), t.red_line[species]) <
                    mul_q32(std::max<std::int64_t>(t.heads[species], 1), t.red_line[k])) {
                species = k;
            }
        }
        if (species < kSpecies) {
            const std::int64_t short_by = t.red_line[species] - t.heads[species];
            const std::int64_t want = species != kCattle && short_by >= 2 * kOne ? 2 : 1;
            asks.push_back(Ask{g, trade_lack::kHerd, trade_good::of_species(species), want});
        }
    }
    // Urgency (P1127 with P1333): hunger, seed, food in red, herd.
    const auto rank = [](std::uint8_t lack) {
        return lack == trade_lack::kHunger ? 0 : lack == trade_lack::kSeed ? 1 : lack == trade_lack::kFood ? 2 : 3;
    };
    std::stable_sort(asks.begin(), asks.end(), [&](const Ask& a, const Ask& b) { return rank(a.lack) < rank(b.lack); });

    // The pair: never close kin, an open conflict inside or an overdue debt
    // between them; a conflict closed within the window of the ladder adds
    // exigencia_pleito (P1124).
    using Pair = detail::TradePair;
    // Once per pair and week (symmetric): the bond reads the castro's living people.
    std::vector<std::optional<Pair>> pairs(n * n);
    Bonds bonds(*this, world, groups);
    const auto pair_of = [&](std::size_t a, std::size_t b) {
        std::optional<Pair>& memo = pairs[std::min(a, b) * n + std::max(a, b)];
        if (!memo) memo = trade_pair(world, sid, tw, bonds, a, b);
        return *memo;
    };
    const auto demand_of = [&](std::size_t self, std::size_t other, const Pair& pr) { return trade_demand(p, h[self], h[other], pr); };

    // Moving the goods (shares of the members, in order, into the lowest member of the other).
    const auto move_food = [&](std::size_t from, std::size_t to, std::int64_t amount, std::uint8_t mask) {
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
        for (std::size_t k = 0; k < kClasses; ++k) {
            r.classes[k] += moved[k];
            h[from].classes[k] -= moved[k];
            h[to].classes[k] += moved[k];
        }
        h[from].free -= done;
        h[to].free += done;
        for (std::size_t c = 0; c < kCrops; ++c) {
            h[from].seed_pos[c] -= h[from].in_window(c) ? moved[c] : 0;
            h[to].seed_pos[c] += h[to].in_window(c) ? moved[c] : 0;
        }
        std::size_t main = 0;
        for (std::size_t k = 1; k < kClasses; ++k) main = moved[k] > moved[main] ? k : main;
        return std::pair<std::int64_t, std::uint8_t>{done, static_cast<std::uint8_t>(main)};
    };
    const auto move_heads = [&](std::size_t from, std::size_t to, std::size_t k, std::int64_t whole) {
        std::int64_t left = whole * kOne;
        for (const PersonId id : groups[from]) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = std::min(left, s.heads[k]);
            s.heads[k] -= taken;
            left -= taken;
        }
        const std::int64_t done = whole * kOne - left;
        share(groups[to].front()).heads[k] += done;
        h[from].heads[k] -= done;
        h[to].heads[k] += done;
    };

    // One deal (§17.3): the bounds of the quantity that moves and its midpoint.
    struct Deal {
        std::uint8_t reason = trade_reason::kNotInterested;
        bool ok = false;
        std::uint8_t offer = trade_good::kNone;  // what the asker gives
        std::int64_t offer_qty = 0;              // kcal or whole heads
        std::int64_t got_qty = 0;                // what the asker gets
        std::int64_t lo = 0, hi = 0, mid = 0;
        Fixed ea, eb;
        // P1357 (criteria only): with no deal, the demand allowed it but what
        // there was to spare did not («no le alcanza»).
        bool short_spare = false;
    };
    const auto pays_heads = [&](const Ask& ask) {
        return ask.lack == trade_lack::kHunger || ask.lack == trade_lack::kFood ||
               (ask.lack == trade_lack::kSeed && h[ask.g].free < h[ask.g].just());
    };
    // `b_factor` (E3c, §17.7): the word of the led person to the head of the house that gives (x
    // consejo_si / consejo_no on what it gets); 1 for every other house.
    const auto evaluate = [&](const Ask& ask, std::size_t b, const Pair& pr, std::int64_t spare_b, Fixed b_factor = Fixed::one()) {
        Deal d;
        const TradeHouse& A = h[ask.g];
        const TradeHouse& B = h[b];
        d.ea = demand_of(ask.g, b, pr);
        d.eb = demand_of(b, ask.g, pr);
        if (b_factor != Fixed::one()) d.eb = d.eb / b_factor;
        // A gives heads with the food in red (P1333: also for the seed), with
        // the floors and the order of the food.
        const std::uint8_t floor_lack = ask.lack == trade_lack::kHunger ? trade_lack::kHunger : trade_lack::kFood;
        if (pays_heads(ask)) {
            // A gives heads (P1139: sheep, goats and pigs before the cattle).
            std::size_t species = kSpecies;
            for (const std::size_t k : {kSheep, kGoat, kPig}) {
                if (spare_heads(A, k, floor_lack) < 1 || ((B.herd_known >> k) & 1U) == 0) continue;
                const std::int64_t cost = give_heads(A, k, 1);
                const std::int64_t worth = get_heads(B, k, 1);
                if (worth <= 0) continue;
                if (species == kSpecies) {
                    species = k;
                    continue;
                }
                const std::int64_t best_cost = give_heads(A, species, 1);
                const std::int64_t best_worth = get_heads(B, species, 1);
                // cost / worth < best_cost / best_worth
                if (food_classes::mul_div(cost, best_worth, 1) < food_classes::mul_div(best_cost, worth, 1)) species = k;
            }
            if (species == kSpecies && spare_heads(A, kCattle, floor_lack) >= 1 && ((B.herd_known >> kCattle) & 1U) != 0) species = kCattle;
            if (species == kSpecies) {
                d.reason = trade_reason::kNoSpare;
                return d;
            }
            d.offer = trade_good::of_species(species);
            const Fixed shift = speech_shift(A.speech - B.speech, p.speech_step, p.speech_max);  // A wants more
            const std::int64_t most = std::min<std::int64_t>(spare_heads(A, species, floor_lack), 12);
            // The fewest heads whose midpoint reaches what it asks; if none,
            // the number with the largest midpoint.
            std::int64_t best_n = 0;
            for (std::int64_t k = 1; k <= most; ++k) {
                const std::int64_t lo = food_for(A, ask.good, mul_fixed(give_heads(A, species, k), d.ea));
                const std::int64_t hi_demand = empty_for(B.food, B.free, div_fixed(get_heads(B, species, k), d.eb));
                const std::int64_t hi = std::min(hi_demand, spare_b);
                if (lo <= hi_demand && lo > spare_b && lo < kNever) d.short_spare = true;
                if (lo > hi || lo >= kNever) continue;
                const std::int64_t mid = midpoint(lo, hi, shift);
                if (best_n == 0 || mid > d.mid) {
                    best_n = k;
                    d.lo = lo;
                    d.hi = hi;
                    d.mid = mid;
                }
                if (mid >= ask.want) break;
            }
            if (best_n == 0) return d;
            if (d.mid < static_cast<std::int64_t>(p.trade_min_days) * A.need) {
                d.reason = trade_reason::kNotWorth;
                return d;
            }
            d.offer_qty = best_n;
            d.got_qty = d.mid;
            d.ok = true;
            return d;
        }
        // Seed or herd: A gives grain or beans of one class; it gets what it asks.
        const bool herd = trade_good::is_head(ask.good);
        const std::int64_t got = std::min(ask.want, spare_b);
        const std::int64_t got_use = herd ? got * head_value[trade_good::species_of(ask.good)] : got;
        if (got <= 0) {
            d.reason = trade_reason::kNoSpare;
            return d;
        }
        if (got_use < static_cast<std::int64_t>(p.trade_min_days) * A.need) {
            d.reason = trade_reason::kNotWorth;
            return d;
        }
        const std::int64_t a_gets = herd ? get_heads(A, trade_good::species_of(ask.good), got) : get_food(A, ask.good, got);
        const std::int64_t b_gives = herd ? give_heads(B, trade_good::species_of(ask.good), got) : give_food(B, got);
        std::uint8_t cls = trade_good::kNone;
        for (std::uint8_t c = 0; c < kCrops; ++c) {
            if (c == ask.good || spare_food(A, c) <= 0) continue;
            if (cls == trade_good::kNone) {
                cls = c;
                continue;
            }
            // The cost to A of a kilo is the same for every class (its food):
            // the least cost / worth is the class B values most (ties, the lower code).
            if (get_food(B, c, kg_kcal) > get_food(B, cls, kg_kcal)) cls = c;
        }
        if (cls == trade_good::kNone) {
            d.reason = trade_reason::kNoSpare;
            return d;
        }
        d.offer = cls;
        const std::int64_t hi_demand = empty_for(A.food, A.free, div_fixed(a_gets, d.ea));
        const std::int64_t hi = std::min(hi_demand, spare_food(A, cls));
        const std::int64_t lo = food_for(B, cls, mul_fixed(b_gives, d.eb));
        d.short_spare = lo <= hi_demand && lo > hi && lo < kNever;
        if (lo > hi || lo >= kNever) return d;
        d.lo = lo;
        d.hi = hi;
        d.mid = midpoint(lo, hi, speech_shift(B.speech - A.speech, p.speech_step, p.speech_max));  // B wants more
        d.offer_qty = d.mid;
        d.got_qty = got;
        d.ok = true;
        return d;
    };

    // The week (§17.5): the houses by urgency, then by number.
    // P1338 (criteria only): the sourced asks of last week without a trade,
    // and this week's.
    const auto lack_kind = [](std::uint8_t lack) -> std::uint8_t {
        return lack == trade_lack::kSeed ? 1 : lack == trade_lack::kHerd ? 2 : 0;
    };
    std::vector<TradePending> pending_now;
    for (const Ask& ask : asks) {
        TradeHouse& A = h[ask.g];
        if (A.asked >= p.trades_per_week) continue;
        ++trade_stats_.asks[ask.lack];
        // A needs something to give.
        bool can_give = false;
        if (pays_heads(ask)) {
            const std::uint8_t floor_lack = ask.lack == trade_lack::kHunger ? trade_lack::kHunger : trade_lack::kFood;
            for (std::size_t k = 0; k < kSpecies; ++k) can_give = can_give || spare_heads(A, k, floor_lack) > 0;
        } else {
            for (std::uint8_t c = 0; c < kCrops; ++c) can_give = can_give || (c != ask.good && spare_food(A, c) > 0);
        }
        if (!can_give) {
            ++trade_stats_.nothing_to_give;
            continue;
        }
        struct Candidate {
            std::size_t b;
            Pair pair;
            std::int64_t spare;
        };
        std::vector<Candidate> cands;
        bool traded_week = false;
        for (std::size_t b = 0; b < n; ++b) {
            if (b == ask.g) continue;
            const std::int64_t spare = trade_good::is_head(ask.good) ? spare_heads(h[b], trade_good::species_of(ask.good), 0)
                                                                     : spare_food(h[b], ask.good);
            if (spare <= 0 || (trade_good::is_head(ask.good) && spare < ask.want)) continue;
            const Pair pr = pair_of(ask.g, b);
            if (pr.grade == 1 || pr.open || pr.overdue) continue;
            if (h[b].gave >= p.trades_per_week) {
                traded_week = true;
                continue;
            }
            cands.push_back(Candidate{b, pr, spare});
        }
        std::stable_sort(cands.begin(), cands.end(), [](const Candidate& x, const Candidate& y) { return x.spare > y.spare; });
        // «Hay de dónde» (P1331, P1338): a week of the lack above the floor
        // (the food for min(lack, 7 days of its need); the seed or the heads, all of it).
        const std::int64_t week_of_lack = ask.good == kStoreGood ? std::min(ask.want, 7 * A.need) : ask.want;
        const bool sourced = !cands.empty() && cands.front().spare >= week_of_lack;
        if (sourced) ++trade_stats_.sourced[ask.lack];
        else if (!cands.empty()) ++trade_stats_.near_sourced[ask.lack];
        const std::uint8_t asked_good = ask.good == kStoreGood ? kSpelt : ask.good;
        // E3c (§17.7): her house lacks and she heads it: the trade of the week does not happen by
        // itself; what is heard of the house with most of it to spare (`sabes`, once a week).
        if (const PersonId led = led_in(world, groups[ask.g]); led != kNobody && heads_house(world, led, groups[ask.g])) {
            if (!cands.empty()) {
                const TradeHouse& B = h[cands.front().b];
                offer_value::Offer heard;
                heard.reply = trade_reply::kHeard;
                heard.how = trade_how::kHeard;
                heard.gets = ask.good;  // what they have to spare (kGrain: grain)
                // What they lack that hers could give (food below their margin: grain; a species below ganado_ambar).
                if (B.free < B.margin()) {
                    for (std::uint8_t c = 0; c < kCrops && heard.gives == trade_good::kNone; ++c) {
                        if (c != ask.good && spare_food(A, c) > 0) heard.gives = c;
                    }
                }
                for (std::size_t k = 0; k < kSpecies && heard.gives == trade_good::kNone; ++k) {
                    const std::uint8_t g = trade_good::of_species(k);
                    if (g != ask.good && ((B.herd_known >> k) & 1U) != 0 && B.heads[k] < B.herd[k].breaks[1] &&
                        spare_heads(A, k, ask.lack) > 0) {
                        heard.gives = g;
                    }
                }
                world.record_event(event_kind::kTradeOffer, B.head, led, offer_value::pack(heard));
            }
            continue;
        }
        if (cands.empty()) {
            const std::uint8_t why = traded_week ? trade_reason::kTradedWeek : trade_reason::kNoSpare;
            ++trade_stats_.refused[why];
            world.record_event(event_kind::kTradeRefused, 0, A.head, trade_value::refused(why, ask.lack, asked_good, ask.want, trade_good::kNone));
            continue;
        }
        std::int32_t asked = 0;
        bool done = false;
        std::uint8_t first_reason = trade_reason::kNotInterested;
        PersonId first_head = kNobody;
        bool first_short = false;
        std::uint8_t first_offer = trade_good::kNone;
        for (const Candidate& c : cands) {
            if (asked >= p.trade_houses) break;
            ++asked;
            TradeHouse& B = h[c.b];
            // E3c (§17.7, P1133): the trade of the week reaches the house of the led person as the
            // one that gives: if she heads it (or is the head's partner), it is done only with her
            // «Trato hecho.» (914; without an answer, no); if not, her word weighs on the head's rule.
            // One such offer a day (the life tells one).
            const PersonId led_b = led_in(world, groups[c.b]);
            bool to_her = false;
            bool decides_b = false;
            std::uint8_t answer_b = 2;
            Fixed b_factor = Fixed::one();
            if (led_b != kNobody) {
                if (life_offer_day_ == today) continue;
                // E-M27 lever (espera_trueque_vida_dias): after an offer to her house, no other one (of any
                // house) until it has passed (the houses then trade with the others).
                if (p.trade_life_wait_days > 0) {
                    bool waits = false;
                    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - p.trade_life_wait_days + 1), today)) {
                        waits = waits || (e.kind == event_kind::kTradeOffer && e.object == led_b &&
                                          (offer_value::unpack(e.value).how == trade_how::kToYou ||
                                           offer_value::unpack(e.value).how == trade_how::kAdvice));
                    }
                    if (waits) continue;
                }
                decides_b = heads_house(world, led_b, groups[c.b]);
                answer_b = trade_answer(world, groups[ask.g]);
                if (!decides_b && answer_b != 2) b_factor = answer_b == 1 ? p.advice_yes : p.advice_no;
                const Deal base = evaluate(ask, c.b, c.pair, c.spare);
                if (base.ok) {
                    to_her = true;
                    LifeOffer& told = life_offer_;
                    told = LifeOffer{};
                    told.asker = A.head;
                    told.asked = ids[c.b];
                    told.lack = ask.lack;
                    told.gives = base.offer;
                    told.gives_qty = base.offer_qty;
                    told.wants = ask.good;
                    told.wants_qty = base.got_qty;
                    told.decides = decides_b;
                    told.answer = answer_b;
                    life_offer_day_ = today;
                }
            }
            const auto tell_her = [&](std::uint8_t reply) {
                if (!to_her) return;
                offer_value::Offer o;
                o.reply = reply;
                o.how = decides_b ? trade_how::kToYou : trade_how::kAdvice;
                // Grain and beans in proportion: said as the grain her house holds most of.
                std::uint8_t shown = ask.good;
                if (ask.good == kStoreGood) {
                    const std::uint8_t mask = store_mask(B);
                    shown = kSpelt;
                    for (std::uint8_t k = 0; k < kCrops; ++k) {
                        if (((static_cast<unsigned>(mask) >> k) & 1U) != 0 && B.classes[k] > B.classes[shown]) shown = k;
                    }
                }
                o.gives = shown;
                o.gives_qty = trade_good::is_head(shown) ? life_offer_.wants_qty : life_offer_.wants_qty / good_kcal_per_kg(shown);
                o.gets = life_offer_.gives;
                o.gets_qty = trade_good::is_head(life_offer_.gives) ? life_offer_.gives_qty
                                                                    : life_offer_.gives_qty / good_kcal_per_kg(life_offer_.gives);
                world.record_event(event_kind::kTradeOffer, A.head, led_b, offer_value::pack(o));
            };
            if (to_her && decides_b && answer_b != 1) {
                tell_her(answer_b == 0 ? trade_reply::kNo : trade_reply::kUnanswered);
                if (first_head == kNobody) {
                    first_head = B.head;
                    first_reason = trade_reason::kNotInterested;
                }
                continue;
            }
            const Deal d = evaluate(ask, c.b, c.pair, c.spare, b_factor);
            if (!d.ok) {
                tell_her(trade_reply::kNo);
                if (first_head == kNobody) {
                    first_head = B.head;
                    first_reason = d.reason;
                    first_offer = d.offer;
                    first_short = d.short_spare;
                }
                continue;
            }
            const bool asker_red = A.free < A.just();
            TradeDone td;
            td.day = today;
            td.asker = A.id;
            td.giver = B.id;
            td.asker_head = A.head;
            td.giver_head = B.head;
            td.lack = ask.lack;
            td.asker_hungry = A.hungry;
            td.asker_demand = d.ea;
            td.giver_demand = d.eb;
            td.lo = d.lo;
            td.hi = d.hi;
            td.mid = d.mid;
            td.asker_gave = d.offer;
            td.bond = c.pair.grade;
            {
                // DV4 (P1400): the snapshot of what each one gives, before it moves.
                const auto stand = [](const TradeHouse& t, bool heads, std::size_t k, std::int64_t& pos,
                                      std::array<std::int64_t, 3>& breaks) {
                    pos = heads ? t.heads[k] : t.free;
                    breaks = heads ? t.herd[k].breaks : t.food.breaks;
                };
                const bool asker_heads = trade_good::is_head(d.offer);
                const std::size_t ka = asker_heads ? trade_good::species_of(d.offer) : 0;
                stand(A, asker_heads, ka, td.asker_pos, td.asker_breaks);
                if (asker_heads) td.asker_floor = ask.lack == trade_lack::kHunger ? 0 : A.red_floor[ka];
                td.asker_food_red = asker_red;
                const bool giver_heads = !asker_heads && trade_good::is_head(ask.good);
                stand(B, giver_heads, giver_heads ? trade_good::species_of(ask.good) : 0, td.giver_pos, td.giver_breaks);
            }
            for (std::size_t k = 0; k < kSpecies; ++k) {
                td.asker_herd_use += mul_q32(std::max<std::int64_t>(0, A.heads[k]), head_value[k]);
                td.giver_herd_use += mul_q32(std::max<std::int64_t>(0, B.heads[k]), head_value[k]);
            }
            if (trade_good::is_head(d.offer)) {
                // A gives heads, B gives grain and beans in proportion (or the
                // grain of the crop A lacks for its seed, P1333).
                const std::size_t k = trade_good::species_of(d.offer);
                td.asker_lost_value = give_heads(A, k, d.offer_qty);
                td.giver_got_value = get_heads(B, k, d.offer_qty);
                td.asker_got_value = get_food(A, ask.good, d.got_qty);
                td.giver_lost_value = give_food(B, d.got_qty);
                td.asker_gave_use = d.offer_qty * head_value[k];
                move_heads(ask.g, c.b, k, d.offer_qty);
                const std::uint8_t mask = ask.good == kStoreGood ? store_mask(B) : static_cast<std::uint8_t>(1U << ask.good);
                const auto [moved, cls] = move_food(c.b, ask.g, d.got_qty, mask);
                td.asker_gave_qty = d.offer_qty;
                td.giver_gave = cls;
                td.giver_gave_qty = moved;
                td.giver_gave_use = moved;
            } else {
                // A gives grain or beans of one class, B what A asked.
                td.asker_lost_value = give_food(A, d.offer_qty);
                td.giver_got_value = get_food(B, d.offer, d.offer_qty);
                td.asker_gave_use = d.offer_qty;
                if (trade_good::is_head(ask.good)) {
                    const std::size_t k = trade_good::species_of(ask.good);
                    td.asker_got_value = get_heads(A, k, d.got_qty);
                    td.giver_lost_value = give_heads(B, k, d.got_qty);
                    td.giver_gave_use = d.got_qty * head_value[k];
                    move_heads(c.b, ask.g, k, d.got_qty);
                    td.giver_gave_qty = d.got_qty;
                } else {
                    td.asker_got_value = get_food(A, ask.good, d.got_qty);
                    td.giver_lost_value = give_food(B, d.got_qty);
                    const auto moved = move_food(c.b, ask.g, d.got_qty, static_cast<std::uint8_t>(1U << ask.good)).first;
                    td.giver_gave_qty = moved;
                    td.giver_gave_use = moved;
                }
                td.giver_gave = ask.good;
                td.asker_gave_qty = move_food(ask.g, c.b, d.offer_qty, static_cast<std::uint8_t>(1U << d.offer)).first;
            }
            std::int64_t left = 0;
            for (std::size_t k = 0; k < kSpecies; ++k) left += A.heads[k];
            td.asker_no_heads = trade_good::is_head(d.offer) && left < kOne;
            // P1335 (E-M25): a house out of the red left under its floor.
            const auto under = [&](const TradeHouse& t, std::uint8_t gave) {
                return trade_good::is_head(gave) ? t.heads[trade_good::species_of(gave)] < t.herd[trade_good::species_of(gave)].breaks[1]
                                                 : t.free < t.margin();
            };
            td.ruin = under(B, td.giver_gave) || (!asker_red && under(A, td.asker_gave));
            ++A.asked;
            ++B.gave;
            ++trade_stats_.done[ask.lack];
            const std::uint8_t origin = to_her && (decides_b || answer_b != 2) ? trade_origin::kAnswer : trade_origin::kRule;
            td.origin = origin;
            world.record_event(event_kind::kTrade, A.head, B.head,
                               trade_value::pack(td.asker_gave, td.asker_gave_qty, td.giver_gave, td.giver_gave_qty, origin, ask.lack));
            if (to_her) {
                life_offer_.done = true;
                tell_her(decides_b ? trade_reply::kYes : trade_reply::kAccept);
            }
            trades_.push_back(td);
            done = true;
            break;
        }
        if (done) {
            if (sourced) ++trade_stats_.sourced_done[ask.lack];
            // Last week's sourced ask of this house, closed a week late.
            for (const TradePending& pd : trade_pending_) {
                if (pd.house == A.id && pd.week == week - 1 && pd.kind == lack_kind(ask.lack)) {
                    ++trade_stats_.sourced_next[ask.lack];
                    break;
                }
            }
        } else if (sourced) {
            ++trade_stats_.sourced_refused[ask.lack][first_reason];
            if (first_reason == trade_reason::kNotInterested) {
                ++(first_short ? trade_stats_.sourced_short : trade_stats_.sourced_no_gain)[ask.lack];
            }
            pending_now.push_back(TradePending{A.id, lack_kind(ask.lack), week});
        }
        if (!done) {
            ++trade_stats_.refused[first_reason];
            world.record_event(event_kind::kTradeRefused, first_head == kNobody ? 0 : first_head, A.head,
                               trade_value::refused(first_reason, ask.lack, asked_good, ask.want, first_offer));
        }
    }
    trade_pending_ = std::move(pending_now);
}

}  // namespace galsim

// ------------------------------------------------------------ E3c, the table

namespace galsim {

namespace {

using namespace food_code;
using detail::TradeHouse;

constexpr std::uint64_t kTableStreamTag = 0x54524445ULL << 32;  // "TRDE"
constexpr std::uint64_t kPurposeErrand = 2;                     // (order id, day): whether A listens (910)

// The replies that take a round of patience (§5.1): an answer to an offer or a question.
constexpr bool takes_round(std::uint8_t reply) noexcept {
    return reply == trade_reply::kAccept || reply == trade_reply::kCounter || reply == trade_reply::kHaveIt ||
           reply == trade_reply::kNoSpare || reply == trade_reply::kOffended || reply == trade_reply::kNothing;
}

bool member_of(std::span<const PersonId> members, PersonId id) {
    return std::find(members.begin(), members.end(), id) != members.end();
}

}  // namespace

std::int64_t FoodSystem::good_kcal_per_kg(std::uint8_t good) const noexcept {
    if (good > trade_good::kMeat) return 0;
    if (larder_ != nullptr) return std::max<std::int64_t>(1, larder_rules::class_kcal_per_kg(larder_->params, data_, good));
    return std::max<std::int64_t>(1, data_.params.kcal_per_kg.floor_int());
}

bool FoodSystem::table_week(const World& world, SettlementId sid, std::vector<HouseFood>& hs, std::vector<std::vector<PersonId>>& groups,
                            detail::TradeWeek& tw) const {
    const CastroFood* castro = nullptr;
    for (const CastroFood& c : settlements_) castro = c.id == sid ? &c : castro;
    if (castro == nullptr) return false;
    hs = houses(world, sid);
    groups.clear();
    std::vector<PersonId> ids;
    for (const HouseFood& h : hs) {
        groups.push_back(h.members);
        ids.push_back(h.house);
    }
    if (hs.size() < 2) return false;
    trade_houses(world, *castro, groups, ids, tw, false, hs);
    // Lo justo of an order's time (yesterday's houses) must not reach the day's barter.
    trade_just_.clear();
    trade_just_day_ = -1;
    return true;
}

std::int64_t FoodSystem::give_heads(std::span<const PersonId> from, PersonId to, std::size_t species, std::int64_t whole) {
    constexpr std::int64_t kOne = Fixed::kOneRaw;
    std::int64_t left = whole * kOne;
    for (const PersonId id : from) {
        if (left <= 0) break;
        Share& s = share(id);
        const std::int64_t taken = std::min(left, s.heads[species]);
        s.heads[species] -= taken;
        left -= taken;
    }
    const std::int64_t done = whole * kOne - left;
    share(to).heads[species] += done;
    return done / kOne;
}

std::uint8_t FoodSystem::trade_answer(const World& world, std::span<const PersonId> members) const {
    if (trade_answers_day_ != world.days_elapsed()) return 2;
    for (const TradeAnswer& a : trade_answers_) {
        if (member_of(members, a.from)) return a.answer;
    }
    return 2;
}

const offer_value::Offer* FoodSystem::table_counter(const World& world, PersonId member) const {
    if (counter_day_ != world.days_elapsed()) return nullptr;
    for (const TableCounter& c : counters_) {
        if (member_of(c.theirs, member)) return &c.offer;
    }
    return nullptr;
}

FoodSystem::TablePatience FoodSystem::table_patience(const World& world, PersonId led, std::span<const PersonId> theirs) const {
    TablePatience out;
    if (theirs.empty()) return out;
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    std::int32_t full = p.patience_base;
    PersonId head = assembly_ != nullptr ? assembly_->head_of(world, theirs, today) : kNobody;
    if (head == kNobody) head = theirs.front();
    if (assembly_ != nullptr && assembly_->generosity_of(world, head) < Fixed::zero()) --full;  // celosa
    // The bond with her house (grade 2: one more round).
    std::vector<PersonId> mine;
    for (const HouseFood& h : houses(world, world.people().all()[led - 1].home)) {
        if (member_of(h.members, led)) mine = h.members;
    }
    if (!mine.empty() && house_bond(world, mine, theirs) == 2) ++full;
    if (skills_ != nullptr && skills_->level(led, skill_code::kSpeech) >= p.speech_patience_level) ++full;
    out.full = std::max(p.patience_min, std::min(p.patience_max, full));
    // The rounds of this week (the events 102 of the week: no state).
    const std::int64_t from = today / 7 * 7;
    std::int64_t free_day = -1;  // P1685: the first «no nos sobra» of a question each day is free
    for (const Event& e : world.events().between(from, today)) {
        if (e.kind != event_kind::kTradeOffer || e.object != led || !member_of(theirs, static_cast<PersonId>(e.subject))) continue;
        const offer_value::Offer o = offer_value::unpack(e.value);
        if (o.how != trade_how::kOffer && o.how != trade_how::kAsk && o.how != trade_how::kCounter) continue;
        if (o.how == trade_how::kAsk && (o.reply == trade_reply::kNoSpare || o.reply == trade_reply::kHaveIt) && !o.cap &&
            e.day != free_day) {
            free_day = e.day;
            continue;
        }
        if (takes_round(o.reply)) ++out.used;
        if (o.reply == trade_reply::kOffended) ++out.used;  // §17.7: an offence takes one more
        if (o.enough || o.reply == trade_reply::kEnough) out.closed = true;
    }
    return out;
}

FoodSystem::TableWorth FoodSystem::table_worth(const World& world, PersonId member, std::uint8_t good, std::int64_t qty) const {
    TableWorth out;
    const std::span<const Person> all = world.people().all();
    if (member == kNobody || member > all.size() || all[member - 1].is_dead() || qty <= 0) return out;
    std::vector<HouseFood> hs;
    std::vector<std::vector<PersonId>> groups;
    detail::TradeWeek tw;
    if (!table_week(world, all[member - 1].home, hs, groups, tw)) return out;
    const std::size_t g = tw.group_of(member);
    if (g >= tw.h.size()) return out;
    const TradeHouse& t = tw.h[g];
    Valuer v{data_.params, {}};
    for (std::size_t k = 0; k < kSpecies; ++k) v.head_value[k] = head_kcal(k);
    out.need_day = t.need;
    if (trade_good::is_head(good)) {
        const std::size_t k = trade_good::species_of(good);
        if (((t.herd_known >> k) & 1U) == 0) return out;
        out.get = v.get_heads(t, k, qty);
        out.give = t.heads[k] >= qty * Fixed::kOneRaw ? v.give_heads(t, k, qty) : 0;
        out.spare = Valuer::spare_heads(t, k, 0) >= qty;
        out.holds = t.heads[k] / Fixed::kOneRaw;
    } else if (trade_good::is_food(good)) {
        const std::int64_t kcal = qty * good_kcal_per_kg(good);
        out.get = v.get_food(t, good, kcal);
        out.give = v.give_food(t, kcal);
        out.spare = Valuer::spare_food(t, good) >= kcal;
        out.holds = std::max<std::int64_t>(0, t.classes[good]) / good_kcal_per_kg(good);
    }
    return out;
}

std::uint8_t FoodSystem::errand_trade_block(const World& world, PersonId a, PersonId b, std::uint8_t gives, std::uint8_t gets,
                                            std::int64_t qty) const {
    const std::span<const Person> all = world.people().all();
    if (a == kNobody || b == kNobody || a > all.size() || b > all.size()) return trade_reason::kNoSpare;
    const SettlementId sid = all[a - 1].home;
    std::vector<HouseFood> hs;
    std::vector<std::vector<PersonId>> groups;
    detail::TradeWeek tw;
    if (!table_week(world, sid, hs, groups, tw)) return trade_reason::kNoSpare;
    const std::size_t ga = tw.group_of(a);
    const std::size_t gb = tw.group_of(b);
    if (ga >= tw.h.size() || gb >= tw.h.size() || ga == gb) return trade_reason::kNoSpare;
    Bonds bonds(*this, world, groups);
    const detail::TradePair pr = trade_pair(world, sid, tw, bonds, ga, gb);
    if (pr.grade == 1) return trade_reason::kKin;
    if (pr.open) return trade_reason::kDispute;
    if (pr.overdue) return trade_reason::kOverdue;
    const TradeHouse& A = tw.h[ga];
    const TradeHouse& B = tw.h[gb];
    const auto spare = [&](const TradeHouse& t, std::uint8_t good) -> std::int64_t {
        if (trade_good::is_head(good)) return Valuer::spare_heads(t, trade_good::species_of(good), 0);
        return Valuer::spare_food(t, good) / good_kcal_per_kg(good);  // kg
    };
    // One 910 a pair and week (the events 100 and 101 of your errands this week).
    const std::int64_t today = world.days_elapsed();
    for (const Event& e : world.events().between(today / 7 * 7, today)) {
        const bool errand = (e.kind == event_kind::kTrade && trade_value::origin_of(e.value) == trade_origin::kErrand) ||
                            (e.kind == event_kind::kTradeRefused && trade_value::refused_origin(e.value) == trade_origin::kErrand);
        if (!errand) continue;
        const std::size_t x = tw.group_of(static_cast<PersonId>(e.subject));
        const std::size_t y = tw.group_of(static_cast<PersonId>(e.object));
        if ((x == ga && y == gb) || (x == gb && y == ga)) return trade_reason::kTradedWeek;
    }
    if (spare(A, gives) < 1 || spare(B, gets) < std::max<std::int64_t>(1, qty)) return trade_reason::kNoSpare;
    return 0xFF;
}

OrderResult FoodSystem::trade_order(World& world, const Order& order) {
    using namespace trade_rules;
    constexpr std::int64_t kOne = Fixed::kOneRaw;
    const FoodParams& p = data_.params;
    const bool life = order_kind::is_life_trade(order.kind);
    const bool in_life = life_ != nullptr && life_->mode() == play_mode::kLife;
    if (life != in_life) return OrderResult::rejected(order_reason::kNotInMode);  // 910 only in El común, 912-915 only in Una vida
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const auto valid = [&](std::int64_t id) {
        return id >= 1 && static_cast<std::size_t>(id) <= all.size() && !all[static_cast<std::size_t>(id) - 1].is_dead() &&
               enabled_for(all[static_cast<std::size_t>(id) - 1].home);
    };
    const auto good_ok = [&](std::int64_t g, bool meat) {
        return (g >= 0 && g <= trade_good::kBean) || (meat && g == trade_good::kMeat) || trade_good::is_head(static_cast<std::uint8_t>(g));
    };
    if (!valid(order.target)) return OrderResult::rejected(order_reason::kInvalidTarget);
    if (!trade_) return OrderResult::rejected(order_reason::kNotPossible);
    const auto to_kcal = [&](std::uint8_t good, std::int64_t units) {
        return trade_good::is_head(good) ? units : units * good_kcal_per_kg(good);
    };
    const auto to_units = [&](std::uint8_t good, std::int64_t internal) {
        return trade_good::is_head(good) ? internal : internal / good_kcal_per_kg(good);
    };
    Valuer v{p, {}};
    for (std::size_t k = 0; k < kSpecies; ++k) v.head_value[k] = head_kcal(k);
    const auto val_get = [&](const TradeHouse& t, std::uint8_t g, std::int64_t q) {
        return trade_good::is_head(g) ? v.get_heads(t, trade_good::species_of(g), q) : v.get_food(t, g, q);
    };
    const auto val_give = [&](const TradeHouse& t, std::uint8_t g, std::int64_t q) {
        if (!trade_good::is_head(g)) return v.give_food(t, q);
        const std::size_t k = trade_good::species_of(g);
        return v.give_heads(t, k, std::min(q, t.heads[k] / kOne)) + (q > t.heads[k] / kOne ? kNever / 4 : 0);
    };
    const auto spare_of = [&](const TradeHouse& t, std::uint8_t g) {
        return trade_good::is_head(g) ? Valuer::spare_heads(t, trade_good::species_of(g), 0) : Valuer::spare_food(t, g);
    };
    const auto holds = [&](const TradeHouse& t, std::uint8_t g) {
        return trade_good::is_head(g) ? t.heads[trade_good::species_of(g)] / kOne : std::max<std::int64_t>(0, t.classes[g]);
    };
    // The least / most of `g` with a value reaching / not passing `value` (food: kcal; heads: whole).
    const auto least_get = [&](const TradeHouse& t, std::uint8_t g, std::int64_t value, std::int64_t cap) -> std::int64_t {
        if (!trade_good::is_head(g)) return v.food_for(t, g, value);
        for (std::int64_t n = 1; n <= cap; ++n) {
            if (val_get(t, g, n) >= value) return n;
        }
        return kNever;
    };
    const auto most_give = [&](const TradeHouse& t, std::uint8_t g, std::int64_t value, std::int64_t cap) -> std::int64_t {
        if (!trade_good::is_head(g)) return std::min(cap, empty_for(t.food, t.free, value));
        std::int64_t n = 0;
        while (n < cap && val_give(t, g, n + 1) <= value) ++n;
        return n;
    };
    // Moving a thing (food: kcal of that class; heads: whole) from one house to another's lowest member.
    const auto move = [&](std::span<const PersonId> from, std::span<const PersonId> to, std::uint8_t g, std::int64_t q) {
        if (q <= 0) return std::int64_t{0};
        if (trade_good::is_head(g)) return give_heads(from, to.front(), trade_good::species_of(g), q);
        return give_store(from, to.front(), q, static_cast<std::uint8_t>(1U << g)).first;
    };

    std::vector<HouseFood> hs;
    std::vector<std::vector<PersonId>> groups;
    detail::TradeWeek tw;
    const SettlementId sid = all[order.target - 1].home;

    // ---- 910 (§17.6, P1131): your errand, «propón a la casa A que cambie con la casa B».
    if (order.kind == order_kind::kAskTrade) {
        const std::uint8_t gives = static_cast<std::uint8_t>(order.params[1] & 0xF);
        const std::uint8_t gets = static_cast<std::uint8_t>(order.params[2] & 0xF);
        if (!valid(order.params[0]) || all[static_cast<std::size_t>(order.params[0]) - 1].home != sid) {
            return OrderResult::rejected(order_reason::kInvalidTarget);
        }
        if (!good_ok(order.params[1], false) || !good_ok(order.params[2], false) || gives == gets || order.params[3] < 1 ||
            order.params[3] > offer_value::kMaxQty) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        const auto b_id = static_cast<PersonId>(order.params[0]);
        if (errand_trade_block(world, order.target, b_id, gives, gets, order.params[3]) != 0xFF) {
            return OrderResult::rejected(order_reason::kNotPossible);  // the sure «no» (the text says it before)
        }
        if (!table_week(world, sid, hs, groups, tw)) return OrderResult::rejected(order_reason::kNotPossible);
        const std::size_t ga = tw.group_of(order.target);
        const std::size_t gb = tw.group_of(b_id);
        Bonds bonds(*this, world, groups);
        const detail::TradePair pr = trade_pair(world, sid, tw, bonds, ga, gb);
        const TradeHouse& A = tw.h[ga];
        const TradeHouse& B = tw.h[gb];
        const std::int64_t got = to_kcal(gets, order.params[3]);
        const auto refuse = [&](PersonId who, PersonId other, std::uint8_t why) {
            world.record_event(event_kind::kTradeRefused, who, other, trade_value::refused(why, 0, gets, got, gives, trade_origin::kErrand));
            return OrderResult::applied();
        };
        // A listens to you (the zones' yes_chance of its head, one definition for the errands).
        const Fixed yes = std::min(errand_trust(world, groups[ga], today), Fixed::one());
        if (!world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kTableStreamTag | kPurposeErrand), order.id), static_cast<std::uint64_t>(today)))
                 .chance(yes)) {
            return refuse(A.head, B.head, trade_reason::kNotHeard);
        }
        const Fixed ea = trade_demand(p, A, B, pr);
        const Fixed eb = trade_demand(p, B, A, pr);
        const std::int64_t a_gets = val_get(A, gets, got);
        const std::int64_t b_gives = val_give(B, gets, got);
        const std::int64_t cap = spare_of(A, gives);
        // Xmín: the least B takes; Xmáx: the most A gives (§17.3).
        const std::int64_t lo = least_get(B, gives, mul_fixed(b_gives, eb), trade_good::is_head(gives) ? cap : kNever);
        const std::int64_t hi = most_give(A, gives, div_fixed(a_gets, ea), cap);
        if (hi < 1) return refuse(A.head, B.head, trade_reason::kNotInterested);  // A would give nothing for it
        // The offence (§17.6): what one is given worth less than ofensa of what it gives.
        const bool b_offended = val_get(B, gives, hi) < mul_fixed(b_gives, p.trade_offence);
        const bool a_offended = lo < kNever && a_gets < mul_fixed(val_give(A, gives, lo), p.trade_offence);
        if (a_offended || b_offended) {
            for (const auto& [off, house] : {std::pair{a_offended, &A}, std::pair{b_offended, &B}}) {
                if (off) world.record_event(event_kind::kPrestigeSpent, sid, house->head, event_kind::prestige_value(0, prestige_code::kTradeOffended));
            }
            return refuse(b_offended ? B.head : A.head, b_offended ? A.head : B.head, trade_reason::kOffended);
        }
        if (lo >= kNever || lo > hi) return refuse(B.head, A.head, trade_reason::kNotInterested);
        const std::int64_t mid = midpoint(lo, hi, speech_shift(B.speech - A.speech, p.speech_step, p.speech_max));  // B wants more
        const std::int64_t gave = move(groups[ga], groups[gb], gives, mid);
        const std::int64_t received = move(groups[gb], groups[ga], gets, got);
        world.record_event(event_kind::kTrade, A.head, B.head,
                           trade_value::pack(gives, gave, gets, received, trade_origin::kErrand, 0));
        if (trades_day_ != today) {
            trades_.clear();
            trades_day_ = today;
        }
        TradeDone td;
        td.day = today;
        td.asker = A.id;
        td.giver = B.id;
        td.asker_head = A.head;
        td.giver_head = B.head;
        td.origin = trade_origin::kErrand;
        td.asker_gave = gives;
        td.asker_gave_qty = gave;
        td.giver_gave = gets;
        td.giver_gave_qty = received;
        td.asker_got_value = a_gets;
        td.asker_lost_value = val_give(A, gives, mid);
        td.giver_got_value = val_get(B, gives, mid);
        td.giver_lost_value = b_gives;
        td.asker_demand = ea;
        td.giver_demand = eb;
        td.lo = lo;
        td.hi = hi;
        td.mid = mid;
        td.bond = pr.grade;
        trades_.push_back(td);
        return OrderResult::applied();
    }

    // ---- Una vida (§17.7, P1132-P1133): only the led person, with a house of her castro.
    const PersonId led = life_->led();
    if (led == kNobody || !valid(led) || all[led - 1].home != sid) return OrderResult::rejected(order_reason::kNotInMode);
    if (!table_week(world, sid, hs, groups, tw)) return OrderResult::rejected(order_reason::kNotPossible);
    const std::size_t gm = tw.group_of(led);
    const std::size_t go = tw.group_of(order.target);
    if (gm >= tw.h.size() || go >= tw.h.size() || gm == go) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::vector<PersonId>& mine = groups[gm];
    const std::vector<PersonId>& theirs = groups[go];
    TradeHouse& M = tw.h[gm];
    const TradeHouse& O = tw.h[go];
    M.speech = skills_ != nullptr ? std::max(0, skills_->level(led, skill_code::kSpeech)) : 0;  // her own Palabra (§17.3)
    const bool decides = heads_house(world, led, mine);

    if (order.kind == order_kind::kLifeTradeAnswer) {
        // 914: for today's trade of the week to her house (taken by the barter, as 905).
        if (order.params[0] < 0 || order.params[0] > 1 || order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        if (trade_answers_day_ != today) {
            trade_answers_.clear();
            trade_answers_day_ = today;
        }
        std::erase_if(trade_answers_, [&](const TradeAnswer& a) { return member_of(theirs, a.from); });
        trade_answers_.push_back(TradeAnswer{order.target, static_cast<std::uint8_t>(order.params[0])});
        return OrderResult::applied();
    }

    Bonds bonds(*this, world, groups);
    const detail::TradePair pr = trade_pair(world, sid, tw, bonds, gm, go);
    const Fixed em = trade_demand(p, M, O, pr);
    const Fixed eo = trade_demand(p, O, M, pr);
    offer_value::Offer reply;
    const auto record = [&](offer_value::Offer& o) {
        world.record_event(event_kind::kTradeOffer, O.head, led, offer_value::pack(o));
        return OrderResult::applied();
    };
    // g3/q3: a second thing of hers, or of theirs with `theirs3` (P1680, their cap).
    const auto do_trade = [&](std::uint8_t g1, std::int64_t q1, std::uint8_t g2, std::int64_t q2, std::uint8_t g3, std::int64_t q3,
                              bool theirs3 = false) {
        const std::int64_t gave = move(mine, theirs, g1, q1);
        if (theirs3) move(theirs, mine, g3, q3);
        else move(mine, theirs, g3, q3);
        const std::int64_t got = move(theirs, mine, g2, q2);
        world.record_event(event_kind::kTrade, M.head, O.head, trade_value::pack(g1, gave, g2, got, trade_origin::kOffer, 0));
    };
    // Whether a counter-offer suits her house at `demand` (P1680: 1,00 is her own reckoning).
    const auto table_suits = [&](const TradeHouse& H, const offer_value::Offer& c, Fixed demand) {
        const bool extra = c.extra != trade_good::kNone && c.extra_qty > 0;
        const std::int64_t give = val_give(H, c.gives, to_kcal(c.gives, c.gives_qty)) +
                                  (extra && !c.cap ? val_give(H, c.extra, to_kcal(c.extra, c.extra_qty)) : 0);
        const std::int64_t get = val_get(H, c.gets, to_kcal(c.gets, c.gets_qty)) +
                                 (extra && c.cap ? val_get(H, c.extra, to_kcal(c.extra, c.extra_qty)) : 0);
        return get >= mul_fixed(give, demand);
    };
    const auto table_take = [&](const offer_value::Offer& c) {
        do_trade(c.gives, to_kcal(c.gives, c.gives_qty), c.gets, to_kcal(c.gets, c.gets_qty), c.extra,
                 c.extra == trade_good::kNone ? 0 : to_kcal(c.extra, c.extra_qty), c.cap);
    };

    if (order.kind == order_kind::kLifeCounterAnswer) {
        // 913: today's counter-offer of that house, taken (p0 = 1) or left (0).
        if (order.params[0] < 0 || order.params[0] > 1 || order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        if (!decides) return OrderResult::rejected(order_reason::kDeclined);  // the head of her house decides
        const offer_value::Offer* counter = table_counter(world, order.target);
        if (counter == nullptr) return OrderResult::rejected(order_reason::kNotPossible);  // nothing offered today
        reply = *counter;
        std::erase_if(counters_, [&](const TableCounter& c) { return member_of(c.theirs, order.target); });
        reply.how = trade_how::kCounter;
        reply.enough = false;
        if (order.params[0] == 0) {
            reply.reply = trade_reply::kLeft;
            return record(reply);
        }
        // They still stand by it (yesterday's houses, as they made it): she has it, they still give it.
        const std::int64_t q1 = to_kcal(reply.gives, reply.gives_qty);
        const std::int64_t q2 = to_kcal(reply.gets, reply.gets_qty);
        const std::int64_t q3 = reply.extra == trade_good::kNone ? 0 : to_kcal(reply.extra, reply.extra_qty);
        if (holds(M, reply.gives) < q1 || spare_of(O, reply.gets) < q2 ||
            (q3 > 0 && (reply.cap ? spare_of(O, reply.extra) : holds(M, reply.extra)) < q3)) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        reply.reply = trade_reply::kTaken;
        table_take(reply);
        return record(reply);
    }

    // 912 (an offer) and 915 (a question).
    const bool ask_only = order.kind == order_kind::kLifeAskOffer;
    const auto g1 = static_cast<std::uint8_t>(order.params[0] & 0xF);
    const auto g2 = static_cast<std::uint8_t>(order.params[2] & 0xF);
    if (!good_ok(order.params[0], true) || !good_ok(order.params[2], true) || g1 == g2 || order.params[1] < 1 ||
        order.params[1] > offer_value::kMaxQty || (ask_only ? order.params[3] != 0 : order.params[3] < 1 || order.params[3] > offer_value::kMaxQty)) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    // M5 (QA mesa-fuera): if she does not head her house, the head asks for her (the 915 too).
    const std::int64_t q1 = to_kcal(g1, order.params[1]);
    if (holds(M, g1) < q1) return OrderResult::rejected(order_reason::kNotPossible);  // her house has not that
    // M1 (QA mesa-fuera): a new round with that house supersedes its counter-offer of today (and after
    // «Lo dejamos aquí» nothing is left to take); a counter-offer of this round is set again below.
    if (counter_day_ == today) std::erase_if(counters_, [&](const TableCounter& c) { return member_of(c.theirs, order.target); });
    reply.how = ask_only ? trade_how::kAsk : trade_how::kOffer;
    reply.gives = g1;
    reply.gives_qty = order.params[1];
    reply.gets = g2;
    reply.gets_qty = ask_only ? 0 : order.params[3];
    if (pr.grade == 1 || pr.open || pr.overdue) {
        reply.reply = pr.grade == 1 ? trade_reply::kKin : pr.open ? trade_reply::kDispute : trade_reply::kOverdue;
        return record(reply);
    }
    const TablePatience patience = table_patience(world, led, theirs);
    if (patience.left() <= 0) {
        reply.reply = trade_reply::kEnough;
        return record(reply);
    }
    const std::int64_t m_gives = val_give(M, g1, q1);
    // If she does not head her house, the head offers it only if it suits her house (its rule).
    if (!decides && !ask_only) {
        const std::int64_t m_gets = val_get(M, g2, to_kcal(g2, order.params[3]));
        if (m_gets < mul_fixed(m_gives, em)) return OrderResult::rejected(order_reason::kDeclined);
    }
    std::int32_t rounds = 1;
    const auto finish = [&](offer_value::Offer& o) {
        o.enough = patience.used + rounds >= patience.full && !offer_value::done(o.reply);
        return record(o);
    };
    // P1685: a question answered «no nos sobra» / «… tenemos» takes no round the first time that
    // day with that house; the second takes one; from the third, «Ya os hemos dicho lo que tenemos.»
    // (the bit `cap` of such a reply) and one round.
    const auto told_today = [&]() {
        std::int32_t n = 0;
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kTradeOffer || e.object != led || !member_of(theirs, static_cast<PersonId>(e.subject))) continue;
            const offer_value::Offer o = offer_value::unpack(e.value);
            n += o.how == trade_how::kAsk && (o.reply == trade_reply::kNoSpare || o.reply == trade_reply::kHaveIt) ? 1 : 0;
        }
        return n;
    };
    const auto not_needed = [&](offer_value::Offer& o) {
        if (ask_only) {
            const std::int32_t n = told_today();
            rounds = n == 0 ? 0 : 1;
            o.cap = n >= 2;
        }
        return finish(o);
    };
    const std::int64_t spare = spare_of(O, g2);
    const std::int64_t unit = trade_good::is_head(g2) ? 1 : good_kcal_per_kg(g2);
    if (spare < unit) {
        reply.reply = trade_reply::kNoSpare;  // «Cebada no nos sobra.»
        return not_needed(reply);
    }
    // «Ovejas tenemos.»: their need of what she gives is that of «le sobra» (x need_spare).
    const bool have_it = trade_good::is_head(g1) ? (((O.herd_known >> trade_good::species_of(g1)) & 1U) != 0 &&
                                                    O.heads[trade_good::species_of(g1)] >= O.herd[trade_good::species_of(g1)].breaks[2])
                                                 : O.free >= O.food.breaks[2] && !(g1 < kCrops && O.in_window(g1) && O.seed_pos[g1] < O.seed[g1].breaks[1]);
    if (have_it) {
        reply.reply = trade_reply::kHaveIt;
        return not_needed(reply);
    }
    const std::int64_t o_gets = val_get(O, g1, q1);
    const std::int64_t asked = ask_only ? 0 : std::min(to_kcal(g2, order.params[3]), spare);
    if (!ask_only) {
        // The offence weighs all she asks («¿Todo eso por …?»), even beyond what they have to spare.
        const std::int64_t o_gives = val_give(O, g2, asked);
        if (o_gets < mul_fixed(val_give(O, g2, to_kcal(g2, order.params[3])), p.trade_offence)) {
            // §17.7: «¿Todo eso por…?»: −1 of that house's trust in her (cause 14) and one more round.
            reply.reply = trade_reply::kOffended;
            world.record_event(event_kind::kTrustChange, O.head, led,
                               event_kind::trust_value(-p.trade_offence_trust, event_kind::trust_cause::kTradeOffended));
            rounds = 2;
            return finish(reply);
        }
        if (asked == to_kcal(g2, order.params[3]) && o_gets >= mul_fixed(o_gives, eo)) {
            reply.reply = trade_reply::kAccept;  // «Hecho. Mañana os llevamos …»
            do_trade(g1, q1, g2, asked, trade_good::kNone, 0);
            return finish(reply);
        }
    }
    // The counter-offer (§17.7): the midpoint of what each side would do (§17.3). P1680: her
    // house's least (her own reckoning, demand 1,00) always enters; if their most does not reach
    // it there is no midpoint: a second thing of theirs that closes the gap, or their cap.
    const Fixed shift_m = speech_shift(M.speech - O.speech, p.speech_step, p.speech_max);  // + towards her
    offer_value::Offer counter = reply;
    counter.reply = trade_reply::kCounter;
    counter.extra = trade_good::kNone;
    counter.extra_qty = 0;
    bool found = false;
    bool short_of_her = false;  // P1680: what they give at most is below what her house would take
    if (!trade_good::is_head(g2)) {
        // They give less of their grain for what she gives: [her least, their most].
        const std::int64_t hi = most_give(O, g2, div_fixed(o_gets, eo), spare);
        const std::int64_t lo = v.food_for(M, g2, m_gives);
        // In whole kilos: her least rounded up, their most rounded down.
        const std::int64_t hi_u = to_units(g2, hi);
        const std::int64_t lo_u = lo >= kNever ? kNever : std::max<std::int64_t>(1, (lo + unit - 1) / unit);
        if (hi_u >= 1 && lo_u <= hi_u) {
            const std::int64_t x = midpoint(std::max<std::int64_t>(lo, 1), hi, shift_m);
            counter.gets_qty = std::clamp(to_units(g2, x), lo_u, hi_u);
            found = true;
        } else if (hi_u >= 1) {
            counter.gets_qty = hi_u;
            found = true;
            short_of_her = true;
        }
    } else {
        // Whole heads of theirs: as many as she asked (or they can), and more of hers.
        const std::int64_t n = ask_only ? std::min<std::int64_t>(spare, most_give(O, g2, div_fixed(o_gets, eo), spare)) : asked;
        if (ask_only && n >= 1) {
            counter.gets_qty = n;
            found = true;
        } else if (n >= 1) {
            const std::int64_t o_wants = mul_fixed(val_give(O, g2, n), eo);
            const std::int64_t m_has = holds(M, g1);
            const std::int64_t need = least_get(O, g1, o_wants, trade_good::is_head(g1) ? m_has : kNever);
            if (need < kNever && need <= m_has) {
                std::int64_t qty = need;
                if (!trade_good::is_head(g1)) {
                    // Her most for those heads by her own reckoning; the midpoint, never above what she has.
                    const std::int64_t m_most = std::min(m_has, empty_for(M.food, M.free, val_get(M, g2, n)));
                    qty = std::min(m_has, midpoint(need, std::max(need, m_most), -shift_m));
                }
                counter.gives_qty = std::max<std::int64_t>(1, to_units(g1, qty));
                counter.gets_qty = n;
                found = to_kcal(g1, counter.gives_qty) <= m_has && val_get(O, g1, to_kcal(g1, counter.gives_qty)) >= o_wants;
                if (!found && !trade_good::is_head(g1) && to_kcal(g1, counter.gives_qty + 1) <= m_has) {
                    ++counter.gives_qty;  // the kilo floored below what they take
                    found = true;
                }
            }
            if (!found) {
                // «Si añadís una cabra, sí.»: a second thing of hers that closes the gap (the one they value most a unit).
                const std::int64_t gap_base = val_get(O, g1, q1);
                std::uint8_t best = trade_good::kNone;
                std::int64_t best_qty = 0;
                std::int64_t best_unit_value = -1;
                for (std::uint8_t g3 = 0; g3 < trade_good::kGoods; ++g3) {
                    if (g3 == g1 || g3 == g2 || (!trade_good::is_head(g3) && (g3 > trade_good::kMeat || !trade_good::is_head(g1)))) continue;
                    const std::int64_t has3 = holds(M, g3);
                    if (has3 <= 0) continue;
                    const std::int64_t u3 = trade_good::is_head(g3) ? 1 : good_kcal_per_kg(g3);
                    const std::int64_t need3 = least_get(O, g3, std::max<std::int64_t>(1, o_wants - gap_base), trade_good::is_head(g3) ? has3 : kNever);
                    if (need3 >= kNever || need3 > has3) continue;
                    const std::int64_t per_unit = val_get(O, g3, u3);
                    if (per_unit > best_unit_value) {
                        best = g3;
                        best_qty = std::max<std::int64_t>(1, (need3 + u3 - 1) / u3);
                        best_unit_value = per_unit;
                    }
                }
                if (best != trade_good::kNone) {
                    counter.gives_qty = order.params[1];
                    counter.gets_qty = n;
                    counter.extra = best;
                    counter.extra_qty = best_qty;
                    found = true;
                }
            }
        }
        // P1680: the heads branch never looked at her side; it does now.
        if (found && !table_suits(M, counter, Fixed::one())) {
            if (counter.extra != trade_good::kNone || counter.gives_qty != order.params[1]) {
                // More of hers (a second thing, or more of what she offered) than her house would give
                // by its own reckoning: no counter-offer to say (the cap is only of what they give).
                found = false;
            } else {
                short_of_her = true;
            }
        }
    }
    if (found && short_of_her) {
        // P1680: no midpoint. A second thing of theirs above their floor that closes the gap
        // (within what they would give at most for hers), or their cap, never said as a price.
        counter.cap = true;
        const std::int64_t o_takes = val_get(O, g1, to_kcal(g1, counter.gives_qty));
        const std::int64_t o_most = div_fixed(o_takes, eo);
        const std::int64_t o_gives_now = val_give(O, g2, to_kcal(g2, counter.gets_qty));
        const std::int64_t m_lacks = val_give(M, g1, to_kcal(g1, counter.gives_qty)) - val_get(M, g2, to_kcal(g2, counter.gets_qty));
        std::uint8_t best = trade_good::kNone;
        std::int64_t best_qty = 0;
        std::int64_t best_cost = kNever;
        for (std::uint8_t g4 = 0; g4 < trade_good::kGoods && m_lacks > 0; ++g4) {
            if (g4 == g1 || g4 == g2 || (!trade_good::is_head(g4) && g4 > trade_good::kBean)) continue;
            const std::int64_t spare4 = spare_of(O, g4);
            const std::int64_t u4 = trade_good::is_head(g4) ? 1 : good_kcal_per_kg(g4);
            if (spare4 < u4) continue;
            // The least of it that makes it worth it to her house, in whole units.
            const std::int64_t need4 = least_get(M, g4, m_lacks, trade_good::is_head(g4) ? spare4 : kNever);
            if (need4 >= kNever) continue;
            const std::int64_t units = std::max<std::int64_t>(1, (need4 + u4 - 1) / u4);
            if (units > offer_value::kMaxExtra || units * u4 > spare4) continue;
            const std::int64_t cost = val_give(O, g4, units * u4);
            if (o_gives_now + cost > o_most || cost >= best_cost) continue;
            best = g4;
            best_qty = units;
            best_cost = cost;
        }
        if (best != trade_good::kNone) {
            counter.extra = best;
            counter.extra_qty = best_qty;
        }
    }
    if (!found) {
        reply.reply = trade_reply::kNothing;  // nothing they would do for that
        return finish(reply);
    }
    {
        // P1680: what it is worth to her house by its own reckoning (TM1, TM2).
        if (table_log_day_ != today) {
            table_log_.clear();
            table_log_day_ = today;
        }
        const bool extra = counter.extra != trade_good::kNone && counter.extra_qty > 0;
        TableLog l;
        l.other = O.head;
        l.offer = counter;
        l.her_give = val_give(M, counter.gives, to_kcal(counter.gives, counter.gives_qty)) +
                     (extra && !counter.cap ? val_give(M, counter.extra, to_kcal(counter.extra, counter.extra_qty)) : 0);
        l.her_get = val_get(M, counter.gets, to_kcal(counter.gets, counter.gets_qty)) +
                    (extra && counter.cap ? val_get(M, counter.extra, to_kcal(counter.extra, counter.extra_qty)) : 0);
        table_log_.push_back(l);
    }
    // If she does not head her house, the head takes it if it suits her house; else leaves it.
    if (!decides) {
        counter.reply = table_suits(M, counter, em) ? trade_reply::kTaken : trade_reply::kLeft;
        if (counter.reply == trade_reply::kTaken) table_take(counter);
        return finish(counter);
    }
    if (counter_day_ != today) {
        counters_.clear();
        counter_day_ = today;
    }
    std::erase_if(counters_, [&](const TableCounter& c) { return member_of(c.theirs, order.target); });
    counters_.push_back(TableCounter{theirs, counter});
    return finish(counter);
}

}  // namespace galsim
