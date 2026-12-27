#pragma once

// Internal to the food (not a public header): a house as the barter sees it
// this week (food_trade.cpp) and what it may give above its floors, the one
// definition for the barter (§17.2) and for the aportes of the E4 (§18.3, A1:
// «lo que puede dar una casa es lo que tiene por encima de su margen»;
// food_outside.cpp).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/food.hpp"
#include "galsim/trade.hpp"

namespace galsim {

namespace detail {

inline constexpr std::size_t kTradeCrops = food_code::kCrops;
inline constexpr std::size_t kTradeSpecies = food_code::kSpecies;
inline constexpr std::int64_t kTradeOne = Fixed::kOneRaw;

// A house as the trade sees it this week.
struct TradeHouse {
    PersonId id = kNobody;    // lowest member
    PersonId head = kNobody;
    std::int64_t need = 0;    // kcal a day
    std::int64_t free = 0;    // food + acorns: the position of the food (§15.3)
    trade_rules::Tiers food;  // lo justo, el margen, twice el margen
    food_classes::Classes classes{};
    std::array<std::int64_t, kTradeSpecies> heads{};  // Fixed raw
    std::array<trade_rules::Tiers, kTradeSpecies> herd{};
    std::array<std::int64_t, kTradeSpecies> red_line{};  // ganado_rojo of the castro's level (raw heads)
    std::array<std::int64_t, kTradeSpecies> red_floor{}; // trueque_suelo_ganado: what the house in red keeps
    std::uint8_t herd_known = 0;                    // bit k: the castro's level of k is known
    std::uint8_t window = 0;                        // bit c: within pedir_simiente_dias of the sowing of c
    std::array<std::int64_t, kTradeCrops> seed_pos{};    // kcal: seed kept + grain of the crop
    std::array<std::int64_t, kTradeCrops> seed_kcal{};   // kcal: the seed kept
    std::array<trade_rules::Tiers, kTradeCrops> seed{};  // lo justo and el margen of the seed (kcal)
    bool hungry = false;
    bool overdue = false;  // owes an overdue debt to someone
    Fixed demand;          // its own demand this week (character and mood)
    std::int32_t speech = 0;
    std::int32_t asked = 0;  // trades as the one who asks this week
    std::int32_t gave = 0;   // ... as the one who gives

    std::int64_t just() const noexcept { return food.breaks[0]; }
    std::int64_t margin() const noexcept { return food.breaks[1]; }
    bool in_window(std::size_t crop) const noexcept { return crop < kTradeCrops && ((window >> crop) & 1U) != 0; }
    // Grain of `crop` it keeps for its seed (never given): up to el margen of the seed.
    std::int64_t kept_grain(std::size_t crop) const noexcept {
        if (!in_window(crop)) return 0;
        return std::clamp<std::int64_t>(seed[crop].breaks[1] - seed_kcal[crop], 0, std::max<std::int64_t>(0, classes[crop]));
    }
};

// «Ovejas tenemos.» (§17.7): the house's need of `good` is that of «le sobra» (x need_spare), and
// of a grain, never while it lacks that seed (P1761, trade_rules::seed_short). One definition for
// the 912 and 915 and FoodSystem::table_worth.
inline bool has_it(const TradeHouse& t, std::uint8_t good) noexcept {
    if (trade_good::is_head(good)) {
        const std::size_t k = trade_good::species_of(good);
        return ((t.herd_known >> k) & 1U) != 0 && t.heads[k] >= t.herd[k].breaks[2];
    }
    return t.free >= t.food.breaks[2] && !(good < kTradeCrops && t.in_window(good) && trade_rules::seed_short(t.seed_pos[good], t.seed[good].breaks[1]));
}

// The castro this week: the houses, who is in which, and the days to each sowing.
struct TradeWeek {
    std::vector<TradeHouse> h;
    std::vector<std::pair<PersonId, std::size_t>> member_of;  // sorted
    std::array<std::int32_t, kTradeCrops> until{};                 // -1: out of the window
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

constexpr std::uint8_t kStoreGood = trade_good::kGrain;  // grain and beans in proportion (what a short house asks)

// What a house may give (§17.2, its floors): food above el margen (never
// the grain it keeps for its seed); heads above ganado_ambar, or, for the
// house that asks with the food in red, above ganado_rojo, and with
// hunger, to the last one (P1139: never the last cow without hunger).
inline std::uint8_t store_mask(const TradeHouse& t) {
    std::uint8_t mask = food_code::kStoreMask;
    for (std::size_t c = 0; c < kTradeCrops; ++c) {
        if (t.kept_grain(c) > 0) mask = static_cast<std::uint8_t>(mask & ~(1U << c));
    }
    return mask;
}
inline std::int64_t spare_food(const TradeHouse& t, std::uint8_t good) {
    const std::int64_t above = t.free - t.margin();
    if (above <= 0) return 0;
    if (good == kStoreGood) {
        const std::uint8_t mask = store_mask(t);
        std::int64_t store = 0;
        for (std::size_t c = 0; c < kTradeCrops; ++c) {
            if (((static_cast<unsigned>(mask) >> c) & 1U) != 0) store += std::max<std::int64_t>(0, t.classes[c]);
        }
        return std::min(above, store);
    }
    if (good >= kTradeCrops) return 0;
    return std::min(above, std::max<std::int64_t>(0, t.classes[good]) - t.kept_grain(good));
}
inline std::int64_t spare_heads(const TradeHouse& t, std::size_t k, std::uint8_t lack) {
    if (((t.herd_known >> k) & 1U) == 0 || t.heads[k] < kTradeOne) return 0;
    const std::int64_t whole = t.heads[k] / kTradeOne;
    std::int64_t line = t.herd[k].breaks[1];
    if (lack == trade_lack::kHunger) line = 0;
    else if (lack == trade_lack::kFood) line = t.red_floor[k];
    std::int64_t above = t.heads[k] > line ? (t.heads[k] - line) / kTradeOne : 0;
    above = std::min(above, whole);
    if (k == food_code::kCattle && lack == trade_lack::kFood) above = std::min(above, whole - 1);
    return std::max<std::int64_t>(0, above);
}

}  // namespace detail

}  // namespace galsim
