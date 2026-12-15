#pragma once

// Central registry of event kinds (see event_log.hpp).
//
// Every system that records events takes its kinds from here, so values never
// collide and save games stay readable. Values are part of the save format and
// of the C API: never renumber an existing kind; only append new ones.

#include <cstdint>

namespace galsim::event_kind {

inline constexpr std::uint32_t kNone = 0;

// Life cycle (world.hpp: World::record_birth / record_death).
// kBirth: subject = child, object = mother, value = father (0 if unknown).
inline constexpr std::uint32_t kBirth = 1;
// kDeath: subject = person, value = cause code (defined by the system that kills).
inline constexpr std::uint32_t kDeath = 2;
// kUnion: a couple forms. subject = woman, object = man, value = settlement
// where the couple lives (0 if none).
inline constexpr std::uint32_t kUnion = 3;

// Settlements (world.hpp: World::found_settlement / move_person).
// kSettlementFounded: subject = new settlement, object = the settlement its
// founders came from (0 if none).
inline constexpr std::uint32_t kSettlementFounded = 4;
// kMove: a person changes home. subject = person, object = destination,
// value = move_value(origin, reason); see move_origin() and move_reason().
inline constexpr std::uint32_t kMove = 5;

// Player orders (world.hpp: World::submit_order, orders.hpp; ADR 0022).
// kOrderApplied: subject = order id, object = order target, value = order kind.
inline constexpr std::uint32_t kOrderApplied = 6;
// kOrderRejected: subject = order id, object = order target,
// value = order_value(order kind, order_reason); see order_kind_of() and
// order_reason_of().
inline constexpr std::uint32_t kOrderRejected = 7;
// kOrderCancelled: a pending order withdrawn by the player. subject = order id,
// object = order target, value = order kind.
inline constexpr std::uint32_t kOrderCancelled = 8;

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;

// Why a person moved (high half of a kMove value). Never renumber.
namespace move_reason {
inline constexpr std::uint32_t kUnion = 1;          // goes to live with a new partner
inline constexpr std::uint32_t kFollowsParent = 2;  // a dependent child goes with a parent
inline constexpr std::uint32_t kFounding = 3;       // joins the founders of a new settlement
}  // namespace move_reason

constexpr std::int64_t move_value(std::uint32_t origin, std::uint32_t reason) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{reason} << 32) | origin);
}
constexpr std::uint32_t move_origin(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t move_reason_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}

constexpr std::int64_t order_value(std::uint32_t kind, std::uint32_t reason) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{reason} << 32) | kind);
}
constexpr std::uint32_t order_kind_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t order_reason_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}

}  // namespace galsim::event_kind
