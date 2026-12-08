#pragma once

// Deterministic pseudo-random number generation for the simulation core.
//
// Why not <random>? The standard *engines* are portable, but the standard
// *distributions* are implementation-defined, so the same seed produces
// different results on MSVC (Unreal on Windows) and libstdc++ (cloud/CI).
// Every distribution used by the simulation is therefore implemented here.
//
// Guarantees:
//  - Integer outputs (next_u64, uniform_int, chance with integer odds) are
//    bit-identical on every platform for the same seed and call sequence.
//  - Floating-point outputs that use transcendental functions (normal) are
//    deterministic per platform/build, but may differ in the last bits
//    across standard libraries.

#include <array>
#include <cstdint>

namespace galsim {

// SplitMix64 (Steele, Lea & Flood 2014). Used only to expand a single 64-bit
// seed into the 256-bit state of the main generator.
class SplitMix64 {
public:
    explicit SplitMix64(std::uint64_t seed) noexcept : state_(seed) {}
    std::uint64_t next() noexcept;

private:
    std::uint64_t state_;
};

// xoshiro256** 1.0 (Blackman & Vigna 2018, public domain reference algorithm).
class Rng {
public:
    using State = std::array<std::uint64_t, 4>;

    explicit Rng(std::uint64_t seed) noexcept;

    // Builds a generator from an explicit state. The state must not be all zeros.
    static Rng from_state(const State& state) noexcept;

    // Independent, order-free stream for a given entity/system. Two calls with the
    // same (world_seed, stream_id) always give the same stream, regardless of what
    // other streams have been used. This keeps the simulation reproducible when
    // entities are processed in a different order or at a different level of detail.
    static Rng for_stream(std::uint64_t world_seed, std::uint64_t stream_id) noexcept;

    std::uint64_t next_u64() noexcept;

    // Uniform integer in [lo, hi] (both inclusive). Unbiased (bitmask rejection).
    std::int64_t uniform_int(std::int64_t lo, std::int64_t hi) noexcept;

    // Uniform double in [0, 1) with 53 bits of randomness.
    double uniform01() noexcept;

    // Uniform double in [lo, hi).
    double uniform_real(double lo, double hi) noexcept;

    // True with probability p (p is clamped to [0, 1]).
    bool chance(double p) noexcept;

    // Normally distributed value (Box-Muller, one value per call, no cached state).
    double normal(double mean, double stddev) noexcept;

    const State& state() const noexcept { return s_; }

private:
    Rng() noexcept = default;
    State s_{};
};

}  // namespace galsim
