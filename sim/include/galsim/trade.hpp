#pragma once

// The barter inside the castro, E3 of the economy (design docs/diseno/economia.md
// §17, P1121-P1137; ADR 0080: houses with close kin lend, the others trade).
// The codes of the goods, the values of the events 100 and 101, and the pure
// rules of what a thing is worth to a house (trade_rules): one definition for
// the weekly trade of the food (food_trade.cpp), for what the larder says «se
// suele dar» (E3b) and for the table of Una vida (E3c).
//
// Determinism: integers and Fixed only.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "galsim/fixed.hpp"

namespace galsim {

// The things a house trades (§17.1; fixed codes, only appended).
namespace trade_good {
inline constexpr std::uint8_t kSpelt = 0;    // the classes 0-4 of the food (kg)
inline constexpr std::uint8_t kBarley = 1;
inline constexpr std::uint8_t kMillet = 2;
inline constexpr std::uint8_t kFoxtail = 3;
inline constexpr std::uint8_t kBean = 4;
inline constexpr std::uint8_t kMeat = 5;     // only in the offers of Una vida
inline constexpr std::uint8_t kCattle = 6;   // whole heads of each species
inline constexpr std::uint8_t kSheep = 7;
inline constexpr std::uint8_t kGoat = 8;
inline constexpr std::uint8_t kPig = 9;
inline constexpr std::uint8_t kGoods = 10;   // 10- reserved (salt, iron, ornaments, cloth: E4, E5)
inline constexpr std::uint8_t kNone = 0xF;   // in an event: nothing (an offer without a thing)
constexpr bool is_head(std::uint8_t g) noexcept { return g >= kCattle && g <= kPig; }
constexpr bool is_food(std::uint8_t g) noexcept { return g <= kMeat; }
constexpr std::size_t species_of(std::uint8_t g) noexcept { return static_cast<std::size_t>(g - kCattle); }
constexpr std::uint8_t of_species(std::size_t k) noexcept { return static_cast<std::uint8_t>(kCattle + k); }
}  // namespace trade_good

// What a house lacks when it looks for a trade (§17.5, P1127), by urgency.
namespace trade_lack {
inline constexpr std::uint8_t kHunger = 1;  // food in red and hunger this week
inline constexpr std::uint8_t kFood = 2;    // food in red (below lo justo)
inline constexpr std::uint8_t kSeed = 3;    // seed of a crop in red before its sowing
inline constexpr std::uint8_t kHerd = 4;    // a species in red, with food above el margen
}  // namespace trade_lack

// Who started a trade (§17.8).
namespace trade_origin {
inline constexpr std::uint8_t kRule = 0;    // the houses alone, the day of the trade
inline constexpr std::uint8_t kErrand = 1;  // your errand 910 (El común)
inline constexpr std::uint8_t kOffer = 2;   // your offer 912/913 (Una vida)
inline constexpr std::uint8_t kAnswer = 3;  // your answer 914 (Una vida)
}  // namespace trade_origin

// Why there was no trade (event 101; §17.8; fixed codes, only appended).
namespace trade_reason {
inline constexpr std::uint8_t kNoSpare = 0;       // nobody (or that house) has it above its floor
inline constexpr std::uint8_t kNotInterested = 1; // Xmín > Xmáx
inline constexpr std::uint8_t kOffended = 2;      // E3c
inline constexpr std::uint8_t kDispute = 3;       // an open conflict inside between them
inline constexpr std::uint8_t kOverdue = 4;       // an overdue debt between them
inline constexpr std::uint8_t kKin = 5;           // grade 1: they lend, they do not trade
inline constexpr std::uint8_t kTradedWeek = 6;    // it already traded this week
inline constexpr std::uint8_t kNotHeard = 7;      // 910: A did not listen to you
inline constexpr std::uint8_t kNotWorth = 8;      // the midpoint is under trueque_minimo_dias of its need
}  // namespace trade_reason

// The value of the events 100 (kTrade) and 101 (kTradeRefused).
namespace trade_value {
inline constexpr std::int64_t kMaxQty = (std::int64_t{1} << 25) - 1;
// kTrade: what the asking house (subject) gave and what it got (kcal of the
// food goods, whole heads of the head goods), the origin and the lack.
// Bits 0-24 qty given, 25-49 qty got, 50-53 good given, 54-57 good got,
// 58-60 origin, 61-63 lack.
constexpr std::int64_t pack(std::uint8_t gave, std::int64_t gave_qty, std::uint8_t got, std::int64_t got_qty,
                            std::uint8_t origin, std::uint8_t lack) noexcept {
    const auto q = [](std::int64_t v) { return static_cast<std::uint64_t>(v < 0 ? 0 : v > kMaxQty ? kMaxQty : v); };
    return static_cast<std::int64_t>(q(gave_qty) | (q(got_qty) << 25) | (std::uint64_t{gave & 0xFU} << 50) |
                                     (std::uint64_t{got & 0xFU} << 54) | (std::uint64_t{origin & 0x7U} << 58) |
                                     (std::uint64_t{lack & 0x7U} << 61));
}
constexpr std::int64_t gave_qty(std::int64_t v) noexcept { return static_cast<std::int64_t>(static_cast<std::uint64_t>(v) & kMaxQty); }
constexpr std::int64_t got_qty(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 25) & static_cast<std::uint64_t>(kMaxQty));
}
constexpr std::uint8_t gave_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 50) & 0xFU); }
constexpr std::uint8_t got_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 54) & 0xFU); }
constexpr std::uint8_t origin_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 58) & 0x7U); }
constexpr std::uint8_t lack_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 61) & 0x7U); }
// kTradeRefused: bits 0-24 what was asked (kcal or heads), 25-28 the good
// offered (kNone: none yet), 29-32 the good asked, 33-36 the reason, 37-39 the lack.
constexpr std::int64_t refused(std::uint8_t reason, std::uint8_t lack, std::uint8_t asked, std::int64_t asked_qty,
                               std::uint8_t offered) noexcept {
    const std::uint64_t q = static_cast<std::uint64_t>(asked_qty < 0 ? 0 : asked_qty > kMaxQty ? kMaxQty : asked_qty);
    return static_cast<std::int64_t>(q | (std::uint64_t{offered & 0xFU} << 25) | (std::uint64_t{asked & 0xFU} << 29) |
                                     (std::uint64_t{reason & 0xFU} << 33) | (std::uint64_t{lack & 0x7U} << 37));
}
constexpr std::int64_t asked_qty(std::int64_t v) noexcept { return gave_qty(v); }
constexpr std::uint8_t offered_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 25) & 0xFU); }
constexpr std::uint8_t asked_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 29) & 0xFU); }
constexpr std::uint8_t reason_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 33) & 0xFU); }
constexpr std::uint8_t refused_lack(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 37) & 0x7U); }
}  // namespace trade_value

// The pure rules (§17.2-§17.3). A good of a house has a position (kcal of
// food, Fixed raw heads...) and a need that changes at three ascending
// breaks (lo justo, el margen, twice el margen): need[0] below breaks[0] ...
// need[3] above breaks[2]. Receiving fills upwards from the position, giving
// empties downwards: the value of a stretch is the integral of the need over
// it (each piece floored), so a trade never turns round to win (E-M5).
namespace trade_rules {
// The break above which a house has it spare («le sobra», §17.2, P1123): twice
// el margen. One definition for the barter and the larder's «sobra» (despensa
// v2, P1361: the raya S).
constexpr std::int64_t spare_line(std::int64_t margin) noexcept { return 2 * margin; }
struct Tiers {
    std::array<std::int64_t, 3> breaks{};
    std::array<Fixed, 4> need{};
};
// The value of [from, to] (0 if to <= from), in position units x need.
std::int64_t stretch(const Tiers& t, std::int64_t from, std::int64_t to) noexcept;
// The least q >= 0 with stretch(x, x + q) >= value (receiving); kNever if unreachable.
std::int64_t fill_for(const Tiers& t, std::int64_t x, std::int64_t value) noexcept;
// The most q >= 0 with stretch(x - q, x) <= value (giving); kNever if unbounded.
std::int64_t empty_for(const Tiers& t, std::int64_t x, std::int64_t value) noexcept;
inline constexpr std::int64_t kNever = std::int64_t{1} << 60;
// floor(sqrt(v)).
std::uint64_t isqrt(std::uint64_t v) noexcept;
// The midpoint of [lo, hi] (P1125): the geometric mean, moved by `shift`
// (the Palabra; + towards hi) and kept in [lo, hi]. lo <= hi, both >= 1.
std::int64_t midpoint(std::int64_t lo, std::int64_t hi, Fixed shift) noexcept;
// The Palabra (§17.3): palabra_paso per level of difference, at most palabra_max.
Fixed speech_shift(std::int32_t level_diff, Fixed step, Fixed max) noexcept;
// floor(a x r / 2^32) and floor(v x 2^32 / r), exact, for a, v in [0, 2^56)
// and r in (0, 2^40) (the general mul_div of the food is a 64-step long
// division: too slow for the weekly reckoning, E-M9).
constexpr std::int64_t mul_q32(std::int64_t a, std::int64_t r) noexcept {
    if (a <= 0 || r <= 0) return 0;
    const auto ua = static_cast<std::uint64_t>(a);
    const auto ur = static_cast<std::uint64_t>(r);
    const std::uint64_t whole = ur >> 32;
    const std::uint64_t frac = ur & 0xFFFFFFFFU;
    return static_cast<std::int64_t>(ua * whole + (ua >> 32) * frac + (((ua & 0xFFFFFFFFU) * frac) >> 32));
}
constexpr std::int64_t div_q32(std::int64_t v, std::int64_t r) noexcept {
    if (v <= 0 || r <= 0) return 0;
    const auto uv = static_cast<std::uint64_t>(v);
    const auto ur = static_cast<std::uint64_t>(r);
    std::uint64_t q = uv / ur;
    if (q >= (std::uint64_t{1} << 30)) return std::int64_t{1} << 62;  // it would not fit: «never»
    std::uint64_t rem = uv % ur;
    for (int i = 0; i < 2; ++i) {  // two base-2^16 digits
        rem <<= 16;
        q = (q << 16) | (rem / ur);
        rem %= ur;
    }
    return static_cast<std::int64_t>(q);
}
// value / e (e > 0), floor; and value x e.
std::int64_t div_fixed(std::int64_t value, Fixed e) noexcept;
std::int64_t mul_fixed(std::int64_t value, Fixed e) noexcept;

// What is usually given (§17.6, P1129; E3b). A house's rate is the units of a
// reference good (x1000) worth one unit of a good, by its own aprecio of one
// unit of each: what it would ask to give it (its aprecio of giving the good
// over that of receiving the reference) or what it would give to get it
// (receiving the good over giving the reference). 0 if the divisor is 0.
std::int64_t rate_x1000(std::int64_t value, std::int64_t per_unit) noexcept;
// The median of `v` (the lower middle one of an even count; 0 if empty). Sorts it.
std::int64_t median(std::span<std::int64_t> v) noexcept;
// The usual rate: the midpoint (geometric mean) of the medians of the offer
// and of the demand; if a side is empty, the median of all (`all_median`).
std::int64_t usual_rate(std::int64_t offer_median, std::int64_t demand_median, std::int64_t all_median) noexcept;
// The arrow (P1129): +1 / -1 if `now` is more / less than `before` by more
// than `share` of `before`, else 0 (both in the same unit; before > 0).
std::int8_t arrow(std::int64_t now, std::int64_t before, Fixed share) noexcept;
}  // namespace trade_rules

}  // namespace galsim
