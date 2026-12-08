#pragma once

// Deterministic pseudo-random number generation for the simulation core.
//
// Why not <random>? The standard *engines* are portable, but the standard
// *distributions* are implementation-defined, so the same seed produces
// different results on MSVC (Unreal on Windows) and libstdc++ (cloud/CI).
// Every distribution used by the simulation is therefore implemented here.
//
// Guarantees (see docs/decisiones/0005-determinismo-estricto.md):
//  - Integer and Fixed outputs (next_u64, uniform_int, uniform_fixed,
//    chance(Fixed), normal_fixed) are bit-identical on every platform for the
//    same seed and call sequence. Simulation logic must only use these.
//  - double outputs are for tools, reports and presentation. normal() uses
//    log/cos, whose last bits differ between standard libraries.

#include <array>
#include <cstdint>

#include "galsim/fixed.hpp"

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

    // Uniform Fixed in [0, 1) (32 random fractional bits). Logic-safe.
    Fixed uniform_fixed() noexcept;

    // True with probability p (p <= 0 never, p >= 1 always). Exact; logic-safe.
    bool chance(Fixed p) noexcept;

    // Approximately normal value: mean + stddev * z, where z is the Irwin-Hall
    // sum of 12 uniforms minus 6 (bounded to +-6). Integer-only; logic-safe.
    Fixed normal_fixed(Fixed mean, Fixed stddev) noexcept;

    // --- double helpers: tools/reports/presentation only, not simulation logic ---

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
