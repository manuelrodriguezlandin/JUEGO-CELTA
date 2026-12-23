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
#include "galsim/skills.hpp"
#include "galsim/trade.hpp"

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

constexpr std::uint8_t kStoreGood = 0xE;  // internal: grain and beans in proportion (what a short house asks)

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
    const auto group_of = [&](PersonId id) { return tw.group_of(id); };
    const auto group_of_list = [&](std::span<const PersonId> list) { return tw.group_of_list(list); };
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
    struct Pair {
        std::uint8_t grade = 0;
        bool open = false;
        bool closed = false;
        bool overdue = false;
    };
    // Once per pair and week (symmetric): the bond reads the castro's living people.
    std::vector<std::optional<Pair>> pairs(n * n);
    Bonds bonds(*this, world, groups);
    const auto pair_of = [&](std::size_t a, std::size_t b) {
        std::optional<Pair>& memo = pairs[std::min(a, b) * n + std::max(a, b)];
        if (memo) return *memo;
        Pair pr;
        pr.grade = bonds.grade(a, b);
        if (conflicts_ != nullptr) {
            const std::int64_t window = static_cast<std::int64_t>(conflicts_->data().params.ladder_years) * kDaysPerYear;
            for (const Conflict& c : conflicts_->conflicts()) {
                if (!c.inside()) continue;
                const std::size_t x = group_of(c.house);
                const std::size_t y = group_of(c.accused);
                if (!((x == a && y == b) || (x == b && y == a))) continue;
                if (c.open()) pr.open = true;
                else if (c.closed <= today && today - c.closed <= window) pr.closed = true;
            }
        }
        for (const Debt& d : debts_) {
            if (d.settlement != sid || !d.overdue || d.lender.empty()) continue;
            const std::size_t x = group_of_list(d.borrower);
            const std::size_t y = group_of_list(d.lender);
            pr.overdue = pr.overdue || (x == a && y == b) || (x == b && y == a);
        }
        memo = pr;
        return pr;
    };
    const auto demand_of = [&](std::size_t self, std::size_t other, const Pair& pr) {
        Fixed e = h[self].demand;
        if (pr.grade == 2) e += p.ask_grade2;
        if (pr.closed) e += p.ask_dispute;
        if (h[other].overdue) e += p.ask_overdue;
        // Never below 1: a house never accepts to lose by its own reckoning
        // (E-M25 «por construcción»; with grade 2 and a generous head the
        // pieces of P1124 could add up to 0,90).
        return std::max(e, Fixed::one());
    };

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
    const auto evaluate = [&](const Ask& ask, std::size_t b, const Pair& pr, std::int64_t spare_b) {
        Deal d;
        const TradeHouse& A = h[ask.g];
        const TradeHouse& B = h[b];
        d.ea = demand_of(ask.g, b, pr);
        d.eb = demand_of(b, ask.g, pr);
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
            const Deal d = evaluate(ask, c.b, c.pair, c.spare);
            if (!d.ok) {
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
            world.record_event(event_kind::kTrade, A.head, B.head,
                               trade_value::pack(td.asker_gave, td.asker_gave_qty, td.giver_gave, td.giver_gave_qty,
                                                 trade_origin::kRule, ask.lack));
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
