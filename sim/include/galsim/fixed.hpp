#pragma once

// Deterministic fixed-point number for simulation logic (see docs/decisiones/0005).
//
// Format Q32.32 stored in a signed 64-bit integer: range about +-2.1e9 with a
// resolution of 2^-32 (~2.3e-10). Every operation is implemented with integer
// arithmetic only, through a single portable code path, so results are
// bit-identical on every compiler and platform.
//
// Rounding: multiplication and division truncate toward zero. Results that do
// not fit (and division by zero) saturate to max()/min() instead of invoking
// undefined behaviour. Addition and subtraction wrap around on overflow (well
// defined, but a bug: keep values inside the documented range).
//
// double is only produced by to_double(), for presentation and reports.

#include <compare>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace galsim {

namespace fixed_detail {

// The product of two raw Q32.32 values, truncated toward zero and saturated:
// a 64x64 -> 128-bit product of the magnitudes with 32-bit limbs (the one
// portable path), shifted by 32. Inline in the header so that the hot loops
// do not pay a call for it (ADR 0041, DV8); the result is the same bits.
constexpr std::int64_t mul_raw(std::int64_t a, std::int64_t b) noexcept {
    constexpr std::uint64_t kLow32 = 0xFFFFFFFFULL;
    constexpr std::uint64_t kMax = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    const bool negative = (a < 0) != (b < 0);
    const std::uint64_t ua = a < 0 ? 0 - static_cast<std::uint64_t>(a) : static_cast<std::uint64_t>(a);
    const std::uint64_t ub = b < 0 ? 0 - static_cast<std::uint64_t>(b) : static_cast<std::uint64_t>(b);
    const std::uint64_t a_lo = ua & kLow32;
    const std::uint64_t a_hi = ua >> 32;
    const std::uint64_t b_lo = ub & kLow32;
    const std::uint64_t b_hi = ub >> 32;
    const std::uint64_t p0 = a_lo * b_lo;
    const std::uint64_t p1 = a_lo * b_hi;
    const std::uint64_t p2 = a_hi * b_lo;
    const std::uint64_t p3 = a_hi * b_hi;
    const std::uint64_t mid = (p0 >> 32) + (p1 & kLow32) + (p2 & kLow32);
    const std::uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
    const std::uint64_t lo = (p0 & kLow32) | (mid << 32);
    // Drop the 32 fractional bits of the product: result = p >> 32.
    const bool overflow = (hi >> 32) != 0;
    const std::uint64_t mag = (hi << 32) | (lo >> 32);
    if (negative) {
        if (overflow || mag > kMax + 1) return std::numeric_limits<std::int64_t>::min();
        return static_cast<std::int64_t>(0 - mag);
    }
    if (overflow || mag > kMax) return std::numeric_limits<std::int64_t>::max();
    return static_cast<std::int64_t>(mag);
}

}  // namespace fixed_detail

class Fixed {
public:
    static constexpr int kFracBits = 32;
    static constexpr std::int64_t kOneRaw = std::int64_t{1} << kFracBits;

    constexpr Fixed() noexcept = default;

    static constexpr Fixed from_raw(std::int64_t raw) noexcept {
        Fixed f;
        f.raw_ = raw;
        return f;
    }
    static constexpr Fixed from_int(std::int32_t value) noexcept {
        return from_raw(static_cast<std::int64_t>(value) * kOneRaw);
    }
    // num / den, exact to 2^-32 (truncated toward zero).
    static Fixed ratio(std::int64_t num, std::int64_t den) noexcept;

    // Compile-time literal: Fixed::lit(0.25). consteval guarantees that no
    // floating point is evaluated at run time.
    static consteval Fixed lit(double value) {
        return from_raw(static_cast<std::int64_t>(value * static_cast<double>(kOneRaw)));
    }

    // Parses a decimal string such as "-12.375" without using floating point.
    // Up to 18 fractional digits are used (further digits are truncated).
    static std::optional<Fixed> parse(std::string_view text) noexcept;

    static constexpr Fixed zero() noexcept { return from_raw(0); }
    static constexpr Fixed one() noexcept { return from_raw(kOneRaw); }
    static constexpr Fixed max() noexcept {
        return from_raw(std::numeric_limits<std::int64_t>::max());
    }
    static constexpr Fixed min() noexcept {
        return from_raw(std::numeric_limits<std::int64_t>::min());
    }

    constexpr std::int64_t raw() const noexcept { return raw_; }
    // Largest integer <= value.
    constexpr std::int64_t floor_int() const noexcept { return raw_ >> kFracBits; }
    // Nearest integer, halves rounded up.
    std::int64_t round_int() const noexcept;
    // Presentation and reports only: never feed the result back into the logic.
    double to_double() const noexcept {
        return static_cast<double>(raw_) / static_cast<double>(kOneRaw);
    }
    // Exact decimal text, truncated to `decimals` digits (0..18).
    std::string to_string(int decimals = 6) const;

    friend constexpr auto operator<=>(Fixed, Fixed) noexcept = default;

    friend constexpr Fixed operator+(Fixed a, Fixed b) noexcept {
        return from_raw(static_cast<std::int64_t>(static_cast<std::uint64_t>(a.raw_) +
                                                  static_cast<std::uint64_t>(b.raw_)));
    }
    friend constexpr Fixed operator-(Fixed a, Fixed b) noexcept {
        return from_raw(static_cast<std::int64_t>(static_cast<std::uint64_t>(a.raw_) -
                                                  static_cast<std::uint64_t>(b.raw_)));
    }
    friend constexpr Fixed operator-(Fixed a) noexcept { return zero() - a; }
    friend constexpr Fixed operator*(Fixed a, Fixed b) noexcept { return from_raw(fixed_detail::mul_raw(a.raw_, b.raw_)); }
    friend Fixed operator/(Fixed a, Fixed b) noexcept;

    Fixed& operator+=(Fixed o) noexcept { return *this = *this + o; }
    Fixed& operator-=(Fixed o) noexcept { return *this = *this - o; }
    Fixed& operator*=(Fixed o) noexcept { return *this = *this * o; }
    Fixed& operator/=(Fixed o) noexcept { return *this = *this / o; }

private:
    std::int64_t raw_ = 0;
};

inline Fixed abs(Fixed f) noexcept { return f < Fixed::zero() ? -f : f; }

}  // namespace galsim
