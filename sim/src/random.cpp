#include "galsim/random.hpp"

#include <cmath>
#include <limits>
#include <numbers>

namespace galsim {

namespace {

constexpr std::uint64_t rotl(std::uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}

constexpr std::uint64_t kGolden = 0x9E3779B97F4A7C15ULL;

}  // namespace

std::uint64_t SplitMix64::next() noexcept {
    state_ += kGolden;
    std::uint64_t z = state_;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

Rng::Rng(std::uint64_t seed) noexcept {
    SplitMix64 sm(seed);
    for (auto& word : s_) {
        word = sm.next();
    }
    // SplitMix64 never yields four consecutive zeros, so the state is valid.
}

Rng Rng::from_state(const State& state) noexcept {
    Rng rng;
    rng.s_ = state;
    if (state[0] == 0 && state[1] == 0 && state[2] == 0 && state[3] == 0) {
        rng.s_[0] = kGolden;  // An all-zero state would only ever produce zeros.
    }
    return rng;
}

Rng Rng::for_stream(std::uint64_t world_seed, std::uint64_t stream_id) noexcept {
    // Mix the stream id through SplitMix64 first so that consecutive ids give
    // unrelated seeds.
    SplitMix64 mixer(stream_id ^ 0xD1B54A32D192ED03ULL);
    return Rng(world_seed ^ mixer.next());
}

std::uint64_t Rng::next_u64() noexcept {
    const std::uint64_t result = rotl(s_[1] * 5, 7) * 9;
    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return result;
}

std::int64_t Rng::uniform_int(std::int64_t lo, std::int64_t hi) noexcept {
    if (hi <= lo) {
        return lo;
    }
    // Width of the range minus one, computed without signed overflow.
    const std::uint64_t span = static_cast<std::uint64_t>(hi) - static_cast<std::uint64_t>(lo);
    if (span == std::numeric_limits<std::uint64_t>::max()) {
        return static_cast<std::int64_t>(next_u64());
    }
    // Smallest all-ones mask covering span; reject values above span (unbiased).
    std::uint64_t mask = span;
    mask |= mask >> 1;
    mask |= mask >> 2;
    mask |= mask >> 4;
    mask |= mask >> 8;
    mask |= mask >> 16;
    mask |= mask >> 32;
    std::uint64_t value = 0;
    do {
        value = next_u64() & mask;
    } while (value > span);
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(lo) + value);
}

Fixed Rng::uniform_fixed() noexcept {
    return Fixed::from_raw(static_cast<std::int64_t>(next_u64() >> 32));
}

bool Rng::chance(Fixed p) noexcept {
    if (p <= Fixed::zero()) {
        return false;
    }
    if (p >= Fixed::one()) {
        return true;
    }
    return static_cast<std::int64_t>(next_u64() >> 32) < p.raw();
}

Fixed Rng::normal_fixed(Fixed mean, Fixed stddev) noexcept {
    // Sum of 12 uniforms in [0, 1) has mean 6 and variance 1.
    std::int64_t sum = 0;
    for (int i = 0; i < 12; ++i) {
        sum += static_cast<std::int64_t>(next_u64() >> 32);
    }
    const Fixed z = Fixed::from_raw(sum - 6 * Fixed::kOneRaw);
    return mean + stddev * z;
}

double Rng::uniform01() noexcept {
    // Top 53 bits -> exactly representable double in [0, 1).
    return static_cast<double>(next_u64() >> 11) * 0x1.0p-53;
}

double Rng::uniform_real(double lo, double hi) noexcept {
    return lo + (hi - lo) * uniform01();
}

bool Rng::chance(double p) noexcept {
    if (p <= 0.0) {
        return false;
    }
    if (p >= 1.0) {
        return true;
    }
    return uniform01() < p;
}

double Rng::normal(double mean, double stddev) noexcept {
    // u1 in (0, 1] so that log(u1) is finite.
    const double u1 = 1.0 - uniform01();
    const double u2 = uniform01();
    const double radius = std::sqrt(-2.0 * std::log(u1));
    return mean + stddev * radius * std::cos(2.0 * std::numbers::pi * u2);
}

}  // namespace galsim
