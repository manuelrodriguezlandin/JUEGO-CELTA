#pragma once

// What the castro gives out, E4a of the economy (design docs/diseno/economia.md
// §18-§19, P1421-P1425 and P1497-P1503; decisions 0085 §1 and 0089 §1; ADR
// 0092): the codes of the proposal 115 «lo que se pone para fuera», the values
// of the events 104-107 and the pure rules of the words of a share. The food
// carries it out (food_outside.cpp): the houses put by what they have above
// their margin (A1), the house that heads puts more (A3), on the morning of
// the departure (P1498); the neighbours read the events of the day (their
// distrust, fame and kinship).
//
// Determinism: integers and Fixed only.

#include <cstdint>

#include "galsim/fixed.hpp"
#include "galsim/trade.hpp"

namespace galsim {

namespace outside_code {
// The classes of the 115 (p0; §19.3; fixed, only appended). E4a carries out 1 and 2.
inline constexpr std::uint8_t kGift = 1;     // regalo a un vecino (§19.4)
inline constexpr std::uint8_t kFeast = 2;    // banquete de alianza, «convidar» (§19.5)
inline constexpr std::uint8_t kDeal = 3;     // trato con un vecino (E4c)
inline constexpr std::uint8_t kPayAll = 4;   // pago de algo de todos (A2; with the conflicts)
inline constexpr std::uint8_t kWedding = 5;  // regalo de una boda de alianza (A4; Fase 5)
inline constexpr std::uint8_t kLastClass = 5;
// The word of a house's share (P1499; Iria §19.16).
inline constexpr std::uint8_t kNothing = 0;  // «nada: van justos»
inline constexpr std::uint8_t kLittle = 1;   // «poco» (< aporte_algo of what it may give)
inline constexpr std::uint8_t kSome = 2;     // «algo»
inline constexpr std::uint8_t kMuch = 3;     // «mucho» (>= aporte_mucho)
inline constexpr std::uint8_t kArms = 4;     // «brazos»: people, not things
// Event 105 kGiveOutShort: what kind.
inline constexpr std::uint8_t kShortAtVote = 1;  // the assembly passed it and what is spare does not reach
inline constexpr std::uint8_t kLessOut = 2;      // the day of the departure, less than agreed goes out
inline constexpr std::uint8_t kNoneOut = 3;      // nothing goes out: nobody could put
// Event 106 kDelivery: the outcome (E4a: it arrives the same day; E4b adds the way).
inline constexpr std::uint8_t kArrived = 1;
// Event 107 kNeighbourGives: what.
inline constexpr std::uint8_t kReturned = 1;  // the return of a gift (§19.4)
inline constexpr std::uint8_t kNoReturn = 2;  // a year went by without it
}  // namespace outside_code

namespace outside_value {
inline constexpr std::int64_t kMaxQty = (std::int64_t{1} << 26) - 1;
constexpr std::uint64_t clip(std::int64_t v, std::int64_t max) noexcept {
    return static_cast<std::uint64_t>(v < 0 ? 0 : v > max ? max : v);
}
// The basket of a 115 (p2): the good (trade_good) and how much (kg of a food
// class, whole heads; 0 for a feast, whose basket the food reckons).
inline constexpr std::int64_t kMaxBasket = (std::int64_t{1} << 24) - 1;
constexpr std::int64_t basket(std::uint8_t good, std::int64_t qty) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{good & 0xFU} | (clip(qty, kMaxBasket) << 4));
}
constexpr std::uint8_t basket_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>(static_cast<std::uint64_t>(v) & 0xFU); }
constexpr std::int64_t basket_qty(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 4) & static_cast<std::uint64_t>(kMaxBasket));
}
// Event 104 kGiveOutShare (subject = the house, its lowest member; object =
// the 115's order): bits 0-3 the good, 4-6 the word, 7 the house that heads
// (A3), 8-11 arms it puts, 12-35 what it put, 36-59 what it was asked (kcal of
// a food good, whole heads; capped at kMaxShare), 60-62 its state of the
// thing that morning (larder_code).
inline constexpr std::int64_t kMaxShare = (std::int64_t{1} << 24) - 1;
constexpr std::int64_t share(std::uint8_t good, std::uint8_t word, bool leader, std::int32_t arms, std::int64_t put,
                             std::int64_t asked, std::uint8_t state = 0) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{good & 0xFU} | (std::uint64_t{word & 0x7U} << 4) |
                                     (std::uint64_t{leader ? 1U : 0U} << 7) | (clip(arms, 15) << 8) | (clip(put, kMaxShare) << 12) |
                                     (clip(asked, kMaxShare) << 36) | (std::uint64_t{state & 0x7U} << 60));
}
constexpr std::uint8_t share_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>(static_cast<std::uint64_t>(v) & 0xFU); }
constexpr std::uint8_t share_word(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 4) & 0x7U); }
constexpr bool share_leader(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 7) & 1U) != 0; }
constexpr std::int32_t share_arms(std::int64_t v) noexcept { return static_cast<std::int32_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFU); }
constexpr std::int64_t share_put(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 12) & static_cast<std::uint64_t>(kMaxShare));
}
constexpr std::int64_t share_asked(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 36) & static_cast<std::uint64_t>(kMaxShare));
}
constexpr std::uint8_t share_state(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 60) & 0x7U); }
// Event 105 kGiveOutShort (subject = settlement, object = the order): bits
// 0-3 what kind, 4-7 the good, 8-33 what is missing.
constexpr std::int64_t short_by(std::uint8_t kind, std::uint8_t good, std::int64_t missing) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{kind & 0xFU} | (std::uint64_t{good & 0xFU} << 4) | (clip(missing, kMaxQty) << 8));
}
constexpr std::uint8_t short_kind(std::int64_t v) noexcept { return static_cast<std::uint8_t>(static_cast<std::uint64_t>(v) & 0xFU); }
constexpr std::uint8_t short_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 4) & 0xFU); }
constexpr std::int64_t short_missing(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 8) & static_cast<std::uint64_t>(kMaxQty));
}
// Event 106 kDelivery (subject = settlement, object = the order): bits 0-3
// the class, 4-7 the neighbour, 8-11 the outcome, 12-27 the value in days of
// food of their castro x 10, 28-35 the distrust it takes off, 36-43 the fame
// it adds, 44-51 the kinship it adds, 52-55 the halvings applied.
struct Delivery {
    std::uint8_t cls = 0;
    std::uint8_t neighbour = 0;
    std::uint8_t outcome = 0;
    std::int64_t days_x10 = 0;
    std::int32_t distrust = 0;  // taken off (>= 0)
    std::int32_t fame = 0;      // added (>= 0)
    std::int32_t kinship = 0;   // added (>= 0)
    std::int32_t halves = 0;
};
constexpr std::int64_t delivery(const Delivery& d) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{d.cls & 0xFU} | (std::uint64_t{d.neighbour & 0xFU} << 4) |
                                     (std::uint64_t{d.outcome & 0xFU} << 8) | (clip(d.days_x10, 0xFFFF) << 12) |
                                     (clip(d.distrust, 0xFF) << 28) | (clip(d.fame, 0xFF) << 36) | (clip(d.kinship, 0xFF) << 44) |
                                     (clip(d.halves, 0xF) << 52));
}
constexpr Delivery delivery_of(std::int64_t value) noexcept {
    const auto v = static_cast<std::uint64_t>(value);
    Delivery d;
    d.cls = static_cast<std::uint8_t>(v & 0xFU);
    d.neighbour = static_cast<std::uint8_t>((v >> 4) & 0xFU);
    d.outcome = static_cast<std::uint8_t>((v >> 8) & 0xFU);
    d.days_x10 = static_cast<std::int64_t>((v >> 12) & 0xFFFFU);
    d.distrust = static_cast<std::int32_t>((v >> 28) & 0xFFU);
    d.fame = static_cast<std::int32_t>((v >> 36) & 0xFFU);
    d.kinship = static_cast<std::int32_t>((v >> 44) & 0xFFU);
    d.halves = static_cast<std::int32_t>((v >> 52) & 0xFU);
    return d;
}
// Event 107 kNeighbourGives (subject = settlement, object = the order of the
// gift it answers): bits 0-3 what, 4-7 the neighbour, 8-11 the good, 12-37
// how much (kcal of a food good, whole heads), 38-45 the distrust every other
// castro takes towards it (a gift not returned, §19.4).
constexpr std::int64_t gives(std::uint8_t what, std::uint8_t neighbour, std::uint8_t good, std::int64_t qty,
                             std::int32_t others_distrust) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{what & 0xFU} | (std::uint64_t{neighbour & 0xFU} << 4) |
                                     (std::uint64_t{good & 0xFU} << 8) | (clip(qty, kMaxQty) << 12) | (clip(others_distrust, 0xFF) << 38));
}
constexpr std::uint8_t gives_what(std::int64_t v) noexcept { return static_cast<std::uint8_t>(static_cast<std::uint64_t>(v) & 0xFU); }
constexpr std::uint8_t gives_neighbour(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 4) & 0xFU); }
constexpr std::uint8_t gives_good(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFU); }
constexpr std::int64_t gives_qty(std::int64_t v) noexcept {
    return static_cast<std::int64_t>((static_cast<std::uint64_t>(v) >> 12) & static_cast<std::uint64_t>(kMaxQty));
}
constexpr std::int32_t gives_distrust(std::int64_t v) noexcept { return static_cast<std::int32_t>((static_cast<std::uint64_t>(v) >> 38) & 0xFFU); }
}  // namespace outside_value

namespace outside_rules {
// The word of what a house puts against what it may give (P1499): «mucho»
// from `much`, «algo» from `some`, else «poco»; nothing put is kNothing.
constexpr std::uint8_t word(std::int64_t put, std::int64_t can, Fixed some, Fixed much) noexcept {
    if (put <= 0) return outside_code::kNothing;
    if (can <= 0) return outside_code::kMuch;
    const auto ge = [&](Fixed share) { return put >= trade_rules::mul_q32(can, share.raw()); };
    if (ge(much)) return outside_code::kMuch;
    if (ge(some)) return outside_code::kSome;
    return outside_code::kLittle;
}
// The size of a gift (P1791, §19.4): against regalo_dias_pequeno and
// regalo_dias_grande, in days of their food x 10 (the event 106). The one
// rule for the distrust it takes off, the bond and the words.
inline constexpr std::uint8_t kSmall = 0;  // «un regalo pequeño»
inline constexpr std::uint8_t kGood = 1;   // «un buen regalo»
inline constexpr std::uint8_t kBig = 2;    // «un regalo grande»
constexpr std::uint8_t size(std::int64_t days_x10, std::int32_t days_small, std::int32_t days_big) noexcept {
    return days_x10 < 10 * std::int64_t{days_small} ? kSmall : days_x10 <= 10 * std::int64_t{days_big} ? kGood : kBig;
}
// Why a house puts nothing (P1792, Iria: «nada» always with its why). The one
// definition for the table of the text and the check of `--e4` (remate of the gift).
inline constexpr std::uint8_t kWhyScarce = 1;    // «van escasos»
inline constexpr std::uint8_t kWhyTight = 2;     // «van justos»
inline constexpr std::uint8_t kWhyNotSpare = 3;  // «no le sobra {cosa}»
inline constexpr std::uint8_t kWhyNoArms = 4;    // «no tiene brazos libres»
inline constexpr std::uint8_t kWhyEnough = 5;    // «con lo de las demás basta»
// Remate of the gift: «de sobra» (the cattle of that species, the food) and nothing of the
// thing asked to give: the whole heads above its margin or that crop are what count
// (spare_heads, spare_food), not the state. Never «no le sobra …» under «de sobra».
inline constexpr std::uint8_t kWhySpareOther = 6;  // «le sobra menos de un cerdo», «le sobra comida, pero no mijo»
constexpr std::uint8_t nothing_why(std::uint8_t state, std::int64_t can, std::int64_t asked, std::int32_t arms,
                                   std::int32_t carries) noexcept {
    // larder_code::kScarce and kTight (larder.hpp; static_assert in food_outside.cpp).
    if (state == 1) return kWhyScarce;
    if (state == 2) return kWhyTight;
    // larder_code::kSpare (5).
    if (can <= 0 || asked > 0) return state == 5 ? kWhySpareOther : kWhyNotSpare;
    if (arms <= carries) return kWhyNoArms;
    return kWhyEnough;
}
}  // namespace outside_rules

}  // namespace galsim
