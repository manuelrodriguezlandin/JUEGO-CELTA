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
inline constexpr std::uint8_t kGrain = 0xE;  // in an event 102: grain and beans in proportion (a lack of food)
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
// offered (kNone: none yet), 29-32 the good asked, 33-36 the reason, 37-39 the
// lack, 40-42 the origin (E3c: kErrand for a 910; 0, the rule, before).
constexpr std::int64_t refused(std::uint8_t reason, std::uint8_t lack, std::uint8_t asked, std::int64_t asked_qty,
                               std::uint8_t offered, std::uint8_t origin = trade_origin::kRule) noexcept {
    const std::uint64_t q = static_cast<std::uint64_t>(asked_qty < 0 ? 0 : asked_qty > kMaxQty ? kMaxQty : asked_qty);
    return static_cast<std::int64_t>(q | (std::uint64_t{offered & 0xFU} << 25) | (std::uint64_t{asked & 0xFU} << 29) |
                                     (std::uint64_t{reason & 0xFU} << 33) | (std::uint64_t{lack & 0x7U} << 37) |
                                     (std::uint64_t{origin & 0x7U} << 40));
}
constexpr std::uint8_t refused_origin(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 40) & 0x7U); }
constexpr std::int64_t asked_qty(std::int64_t v) noexcept { return gave_qty(v); }
constexpr std::uint8_t offered_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 25) & 0xFU); }
constexpr std::uint8_t asked_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 29) & 0xFU); }
constexpr std::uint8_t reason_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 33) & 0xFU); }
constexpr std::uint8_t refused_lack(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 37) & 0x7U); }
}  // namespace trade_value

// E3c, the table of Una vida (§17.7, P1132-P1133): the answers of the event
// 102 (kTradeOffer; fixed codes, only appended).
namespace trade_reply {
inline constexpr std::uint8_t kAccept = 0;       // «Hecho. Mañana os llevamos …»: the trade is done
inline constexpr std::uint8_t kCounter = 1;      // a counter-offer (the midpoint, or a second thing of hers)
inline constexpr std::uint8_t kHaveIt = 2;       // «Ovejas tenemos.»: their need of what she gives is x0,5
inline constexpr std::uint8_t kNoSpare = 3;      // «Cebada no nos sobra.»: what she asks is not above their floor
inline constexpr std::uint8_t kOffended = 4;     // what she gives is worth less than ofensa of what she asks
inline constexpr std::uint8_t kEnough = 5;       // «Lo dejamos aquí.»: no patience left this week
inline constexpr std::uint8_t kKin = 6;          // grade 1: «Entre nosotros no se cambia…»
inline constexpr std::uint8_t kDispute = 7;      // an open conflict inside between the two houses
inline constexpr std::uint8_t kOverdue = 8;      // an overdue debt between the two houses
inline constexpr std::uint8_t kYes = 9;          // 914: «Trato hecho.» (the trade is done)
inline constexpr std::uint8_t kNo = 10;          // 914: «Por eso, no.»
inline constexpr std::uint8_t kUnanswered = 11;  // the trade of the week offered to her house, without an answer (no trade)
inline constexpr std::uint8_t kHeard = 12;       // her house lacks and heads it: what is heard (`sabes`, once a week)
inline constexpr std::uint8_t kTaken = 13;       // 913: she takes the counter-offer (the trade is done)
inline constexpr std::uint8_t kLeft = 14;        // 913: she leaves it
inline constexpr std::uint8_t kNothing = 15;     // 915: nothing they would give for it
}  // namespace trade_reply

// What a 102 is about (bits 4-6).
namespace trade_how {
inline constexpr std::uint8_t kOffer = 0;    // her 912
inline constexpr std::uint8_t kAsk = 1;      // her 915 («¿Qué nos daríais…?»)
inline constexpr std::uint8_t kCounter = 2;  // her 913
inline constexpr std::uint8_t kToYou = 3;    // the trade of the week offered to her house (914, she heads it)
inline constexpr std::uint8_t kAdvice = 4;   // the same, heard (she does not head it: her word to the head)
inline constexpr std::uint8_t kHeard = 5;    // what is heard when her house lacks
}  // namespace trade_how

// The value of the event 102 (subject = the head of the other house, object =
// the led person). Quantities in kg (grain, beans, meat) or whole heads.
// Bits 0-3 the reply, 4-6 what it is about, 7-10 the good hers gives, 11-26
// how much, 27-30 the good she gets, 31-46 how much, 47-50 a second good of
// hers (a counter-offer that adds one; kNone), 51-61 how much, 62 «Lo dejamos
// aquí» said after the reply (no patience left), 63 their cap (P1680: what
// they give does not reach what her house would take by its own reckoning; no
// midpoint, never said as a price; with it, the second good is theirs) or, on
// a «no nos sobra» / «… tenemos» of a 915, «Ya os hemos dicho lo que tenemos.»
// (the third of the day with that house, P1685).
namespace offer_value {
inline constexpr std::int64_t kMaxQty = 0xFFFF;
inline constexpr std::int64_t kMaxExtra = 0x7FF;
struct Offer {
    std::uint8_t reply = 0;
    std::uint8_t how = 0;
    std::uint8_t gives = trade_good::kNone;
    std::int64_t gives_qty = 0;
    std::uint8_t gets = trade_good::kNone;
    std::int64_t gets_qty = 0;
    std::uint8_t extra = trade_good::kNone;
    std::int64_t extra_qty = 0;
    bool enough = false;
    bool cap = false;  // P1680: their most, below her house's least (the extra, if any, is theirs)
};
constexpr std::int64_t pack(const Offer& o) noexcept {
    const auto q = [](std::int64_t v, std::int64_t max) { return static_cast<std::uint64_t>(v < 0 ? 0 : v > max ? max : v); };
    return static_cast<std::int64_t>(std::uint64_t{o.reply & 0xFU} | (std::uint64_t{o.how & 0x7U} << 4) |
                                     (std::uint64_t{o.gives & 0xFU} << 7) | (q(o.gives_qty, kMaxQty) << 11) |
                                     (std::uint64_t{o.gets & 0xFU} << 27) | (q(o.gets_qty, kMaxQty) << 31) |
                                     (std::uint64_t{o.extra & 0xFU} << 47) | (q(o.extra_qty, kMaxExtra) << 51) |
                                     (std::uint64_t{o.enough ? 1U : 0U} << 62) | (std::uint64_t{o.cap ? 1U : 0U} << 63));
}
constexpr Offer unpack(std::int64_t value) noexcept {
    const auto v = static_cast<std::uint64_t>(value);
    Offer o;
    o.reply = static_cast<std::uint8_t>(v & 0xFU);
    o.how = static_cast<std::uint8_t>((v >> 4) & 0x7U);
    o.gives = static_cast<std::uint8_t>((v >> 7) & 0xFU);
    o.gives_qty = static_cast<std::int64_t>((v >> 11) & static_cast<std::uint64_t>(kMaxQty));
    o.gets = static_cast<std::uint8_t>((v >> 27) & 0xFU);
    o.gets_qty = static_cast<std::int64_t>((v >> 31) & static_cast<std::uint64_t>(kMaxQty));
    o.extra = static_cast<std::uint8_t>((v >> 47) & 0xFU);
    o.extra_qty = static_cast<std::int64_t>((v >> 51) & static_cast<std::uint64_t>(kMaxExtra));
    o.enough = ((v >> 62) & 1U) != 0;
    o.cap = ((v >> 63) & 1U) != 0;
    return o;
}
// Whether the trade was done by this answer.
constexpr bool done(std::uint8_t reply) noexcept {
    return reply == trade_reply::kAccept || reply == trade_reply::kYes || reply == trade_reply::kTaken;
}
}  // namespace offer_value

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
// P1761 (economia.md §17.21): a house lacks the seed of a crop when, within
// pedir_simiente_dias of its sowing (FoodSystem::seed_ask_until), the seed it
// keeps and the grain of that crop (sown when the seed falls short, E2s) do not
// reach lo justo of the seed with margen_simiente. One definition for the
// barter (its «… tenemos» and its short_of) and what is heard of a house
// (LarderSystem::heard). In grams: the seed's margin (seed_keep_g); in kcal:
// what it holds against that margin.
constexpr std::int64_t seed_keep_g(std::int64_t just_g, Fixed seed_margin) noexcept {
    return just_g + mul_q32(just_g, seed_margin.raw());
}
constexpr std::int64_t seed_held(std::int64_t seed_kcal, std::int64_t grain_kcal) noexcept {
    return seed_kcal + (grain_kcal > 0 ? grain_kcal : 0);
}
constexpr bool seed_short(std::int64_t held_kcal, std::int64_t keep_kcal) noexcept { return held_kcal < keep_kcal; }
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
