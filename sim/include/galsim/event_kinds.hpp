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

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;

}  // namespace galsim::event_kind
