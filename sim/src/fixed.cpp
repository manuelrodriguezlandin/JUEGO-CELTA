#include "galsim/fixed.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kLow32 = 0xFFFFFFFFULL;
constexpr std::uint64_t kInt64Max = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());

struct U128 {
    std::uint64_t hi;
    std::uint64_t lo;
};

// The product is fixed_detail::mul_raw (fixed.hpp), inline for the hot loops.

// (hi:lo) / divisor, requires hi < divisor so the quotient fits in 64 bits.
// Restoring binary long division (portable, no intrinsics).
constexpr std::uint64_t div_u128(U128 n, std::uint64_t divisor) noexcept {
    std::uint64_t rem = n.hi;
    std::uint64_t q = 0;
    for (int i = 63; i >= 0; --i) {
        const bool carry = (rem >> 63) != 0;
        rem = (rem << 1) | ((n.lo >> i) & 1U);
        q <<= 1;
        if (carry || rem >= divisor) {
            rem -= divisor;
            q |= 1U;
        }
    }
    return q;
}

constexpr std::uint64_t magnitude(std::int64_t v) noexcept {
    return v < 0 ? 0 - static_cast<std::uint64_t>(v) : static_cast<std::uint64_t>(v);
}

// Applies the sign to a magnitude, saturating if it does not fit.
constexpr std::int64_t signed_saturate(std::uint64_t mag, bool negative, bool overflow) noexcept {
    if (negative) {
        if (overflow || mag > kInt64Max + 1) {
            return std::numeric_limits<std::int64_t>::min();
        }
        return static_cast<std::int64_t>(0 - mag);
    }
    if (overflow || mag > kInt64Max) {
        return std::numeric_limits<std::int64_t>::max();
    }
    return static_cast<std::int64_t>(mag);
}

// (a << 32) / b with truncation toward zero and saturation.
std::int64_t shift_div(std::int64_t a, std::int64_t b) noexcept {
    const bool negative = (a < 0) != (b < 0);
    if (b == 0) {
        if (a == 0) {
            return 0;
        }
        return a < 0 ? std::numeric_limits<std::int64_t>::min()
                     : std::numeric_limits<std::int64_t>::max();
    }
    const std::uint64_t ua = magnitude(a);
    const std::uint64_t ub = magnitude(b);
    const U128 num{ua >> 32, ua << 32};
    if (num.hi >= ub) {
        return signed_saturate(0, negative, true);
    }
    // The same quotient without the bit-by-bit division when it fits (P1213,
    // DV8): a below 2^32 (the numerator fits in 64 bits), or a divisor below
    // 2^32 (two 64-bit steps of 32 bits each; the low half of num is zero).
    if (num.hi == 0) {
        return signed_saturate(num.lo / ub, negative, false);
    }
    if (ub <= kLow32) {
        const std::uint64_t x1 = (num.hi << 32) | (num.lo >> 32);
        const std::uint64_t q1 = x1 / ub;
        const std::uint64_t x2 = (x1 % ub) << 32;
        return signed_saturate((q1 << 32) | (x2 / ub), negative, false);
    }
    return signed_saturate(div_u128(num, ub), negative, false);
}

}  // namespace

Fixed operator/(Fixed a, Fixed b) noexcept {
    return Fixed::from_raw(shift_div(a.raw_, b.raw_));
}

Fixed Fixed::ratio(std::int64_t num, std::int64_t den) noexcept {
    return from_raw(shift_div(num, den));
}

std::int64_t Fixed::round_int() const noexcept {
    // Done in unsigned space so that values near max() do not overflow.
    const std::uint64_t biased = static_cast<std::uint64_t>(raw_) + (std::uint64_t{1} << 31);
    const auto shifted = static_cast<std::int64_t>(biased) >> kFracBits;
    return raw_ > 0 && shifted < 0 ? std::numeric_limits<std::int64_t>::max() >> kFracBits
                                   : shifted;
}

std::optional<Fixed> Fixed::parse(std::string_view text) noexcept {
    std::size_t i = 0;
    bool negative = false;
    if (i < text.size() && (text[i] == '+' || text[i] == '-')) {
        negative = text[i] == '-';
        ++i;
    }
    std::uint64_t int_part = 0;
    int digits = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        int_part = int_part * 10 + static_cast<std::uint64_t>(text[i] - '0');
        if (int_part > (std::uint64_t{1} << 31)) {
            return std::nullopt;  // out of range
        }
        ++digits;
        ++i;
    }
    std::uint64_t frac_digits = 0;
    std::uint64_t frac_scale = 1;
    if (i < text.size() && text[i] == '.') {
        ++i;
        int used = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            if (used < 18) {
                frac_digits = frac_digits * 10 + static_cast<std::uint64_t>(text[i] - '0');
                frac_scale *= 10;
                ++used;
            }
            ++digits;
            ++i;
        }
    }
    if (digits == 0 || i != text.size()) {
        return std::nullopt;
    }
    // frac_digits < frac_scale, so (frac_digits << 32) / frac_scale fits in 32 bits.
    const std::uint64_t frac_raw =
        frac_scale == 1 ? 0 : div_u128(U128{frac_digits >> 32, frac_digits << 32}, frac_scale);
    const std::uint64_t mag = (int_part << kFracBits) + frac_raw;
    if ((!negative && mag > kInt64Max) || (negative && mag > kInt64Max + 1)) {
        return std::nullopt;
    }
    return from_raw(signed_saturate(mag, negative, false));
}

std::string Fixed::to_string(int decimals) const {
    if (decimals < 0) {
        decimals = 0;
    }
    if (decimals > 18) {
        decimals = 18;
    }
    const std::uint64_t mag = magnitude(raw_);
    std::string text = (raw_ < 0 ? "-" : "") + std::to_string(mag >> kFracBits);
    if (decimals > 0) {
        text.push_back('.');
        std::uint64_t frac = mag & kLow32;
        for (int d = 0; d < decimals; ++d) {
            frac *= 10;
            text.push_back(static_cast<char>('0' + (frac >> kFracBits)));
            frac &= kLow32;
        }
    }
    return text;
}

}  // namespace galsim
