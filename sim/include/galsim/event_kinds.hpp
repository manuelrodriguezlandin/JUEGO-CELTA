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

// The seasonal assembly (assembly.hpp; ADR 0028).
// kProposalResult: a proposal voted at an assembly. subject = order id,
// object = settlement, value = proposal_value(order kind, assembly_outcome);
// see proposal_kind_of() and proposal_outcome_of(). The amounts approved are in
// AssemblySystem::decisions().
inline constexpr std::uint32_t kProposalResult = 9;
// kTrustChange: a house's trust in the player changes. subject = head of the
// house, object = what caused it (the order id for trust_cause::kInsisted),
// value = trust_value(delta, cause); see trust_delta() and trust_cause_of().
inline constexpr std::uint32_t kTrustChange = 10;

// The minimal food (food.hpp; ADR 0031).
// kWeather: a weather event of the agricultural year shows. subject = the
// settlement for a local event (the storm), 0 for the district; object = event
// code (food_code::kAutumnRain...); value = agricultural year.
inline constexpr std::uint32_t kWeather = 11;
// kHarvest: a house harvests a crop. subject = house (its lowest member),
// object = crop code (food_code::kSpelt...), value = kg harvested.
inline constexpr std::uint32_t kHarvest = 12;
// kFoodShortage: a house's food will not last until the harvest plus the
// margin, or someone in it is hungry, in the spring gap (dilemma 1 trigger).
// subject = house, object = settlement, value = weeks of food x 10.
inline constexpr std::uint32_t kFoodShortage = 13;
// kSeedEaten: a house in shortage eats part of its spring seed. subject =
// house, object = settlement, value = grams.
inline constexpr std::uint32_t kSeedEaten = 14;
// kFeast: a house gives its part of a feast. subject = house, object =
// food_code::kHarvestFeast or kSolsticeFeast, value = kcal.
inline constexpr std::uint32_t kFeast = 15;
// kFoodHelp: a house left with nothing gets food from the house with most
// weeks of food (P118). subject = giving house, object = receiving house,
// value = kcal.
inline constexpr std::uint32_t kFoodHelp = 16;
// kSkillLevel: a person's level of a skill changed (ADR 0037). subject =
// person, object = skill code (skill_code), value = new level in the low half
// and the cause (skill_cause) in the high half.
inline constexpr std::uint32_t kSkillLevel = 17;

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;

// Why a skill level changed (high half of a kSkillLevel value). Never renumber.
namespace skill_cause {
inline constexpr std::uint32_t kPractice = 1;   // went up with practice
inline constexpr std::uint32_t kForgotten = 2;  // went down without practice (P131)
}  // namespace skill_cause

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

// Why a house's trust changed (high half of a kTrustChange value). Never renumber.
namespace trust_cause {
inline constexpr std::uint32_t kInsisted = 1;  // the player insisted on a proposal the house was against
}  // namespace trust_cause

constexpr std::int64_t proposal_value(std::uint32_t kind, std::uint32_t outcome) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{outcome} << 32) | kind);
}
constexpr std::uint32_t proposal_kind_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t proposal_outcome_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}
// Low half: the change as a signed 32-bit integer; high half: the cause.
constexpr std::int64_t trust_value(std::int32_t delta, std::uint32_t cause) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{cause} << 32) | static_cast<std::uint32_t>(delta));
}
constexpr std::int32_t trust_delta(std::int64_t value) noexcept {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU));
}
constexpr std::uint32_t trust_cause_of(std::int64_t value) noexcept {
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
