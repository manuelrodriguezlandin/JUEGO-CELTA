#include <doctest.h>

#include <cstdint>
#include <limits>

#include "galsim/fixed.hpp"
#include "galsim/random.hpp"

using galsim::Fixed;

TEST_CASE("Construction, literals and conversions") {
    CHECK(Fixed::from_int(3).raw() == 3 * Fixed::kOneRaw);
    CHECK(Fixed::lit(0.25).raw() == Fixed::kOneRaw / 4);
    CHECK(Fixed::lit(-1.5) == -Fixed::lit(1.5));
    CHECK(Fixed::ratio(1, 4) == Fixed::lit(0.25));
    CHECK(Fixed::ratio(-7, 2) == Fixed::lit(-3.5));
    CHECK(Fixed::lit(2.75).floor_int() == 2);
    CHECK(Fixed::lit(-2.25).floor_int() == -3);
    CHECK(Fixed::lit(2.5).round_int() == 3);
    CHECK(Fixed::lit(2.49).round_int() == 2);
    CHECK(Fixed::lit(-2.5).round_int() == -2);
    CHECK(Fixed::max().round_int() == (std::numeric_limits<std::int64_t>::max() >> 32));
    CHECK(Fixed::lit(1.5).to_double() == 1.5);
}

TEST_CASE("Arithmetic") {
    const Fixed a = Fixed::lit(1.5);
    const Fixed b = Fixed::lit(-0.25);
    CHECK(a + b == Fixed::lit(1.25));
    CHECK(a - b == Fixed::lit(1.75));
    CHECK(a * b == Fixed::lit(-0.375));
    CHECK(a / b == Fixed::from_int(-6));
    CHECK(Fixed::from_int(1) / Fixed::from_int(3) == Fixed::ratio(1, 3));
    CHECK(Fixed::from_int(46340) * Fixed::from_int(46340) == Fixed::from_int(2147395600));
    Fixed c = Fixed::from_int(10);
    c += Fixed::one();
    c *= Fixed::lit(0.5);
    c -= Fixed::lit(0.5);
    c /= Fixed::from_int(5);
    CHECK(c == Fixed::one());
    CHECK(galsim::abs(Fixed::lit(-4.5)) == Fixed::lit(4.5));
}

TEST_CASE("Saturation instead of undefined behaviour") {
    CHECK(Fixed::from_int(100000) * Fixed::from_int(100000) == Fixed::max());
    CHECK(Fixed::from_int(-100000) * Fixed::from_int(100000) == Fixed::min());
    CHECK(Fixed::one() / Fixed::zero() == Fixed::max());
    CHECK(-Fixed::one() / Fixed::zero() == Fixed::min());
    CHECK(Fixed::zero() / Fixed::zero() == Fixed::zero());
    CHECK(Fixed::from_int(2000000000) / Fixed::lit(0.001) == Fixed::max());
}

TEST_CASE("Parsing decimals without floating point") {
    CHECK(Fixed::parse("0.25") == Fixed::lit(0.25));
    CHECK(Fixed::parse("-12.375") == Fixed::lit(-12.375));
    CHECK(Fixed::parse("+7") == Fixed::from_int(7));
    CHECK(Fixed::parse(".5") == Fixed::lit(0.5));
    CHECK(Fixed::parse("3.") == Fixed::from_int(3));
    CHECK(Fixed::parse("0.1") == Fixed::ratio(1, 10));
    CHECK(Fixed::parse("0.000027") == Fixed::ratio(27, 1000000));
    CHECK(Fixed::parse("-2147483648") == Fixed::from_int(std::numeric_limits<std::int32_t>::min()));
    CHECK_FALSE(Fixed::parse("2147483648").has_value());
    CHECK_FALSE(Fixed::parse("").has_value());
    CHECK_FALSE(Fixed::parse("-").has_value());
    CHECK_FALSE(Fixed::parse(".").has_value());
    CHECK_FALSE(Fixed::parse("1.2.3").has_value());
    CHECK_FALSE(Fixed::parse("1e5").has_value());
    CHECK_FALSE(Fixed::parse(" 1").has_value());
}

TEST_CASE("Exact decimal formatting") {
    CHECK(Fixed::lit(1.5).to_string(2) == "1.50");
    CHECK(Fixed::lit(-0.375).to_string(3) == "-0.375");
    CHECK(Fixed::from_int(42).to_string(0) == "42");
    CHECK(Fixed::ratio(1, 3).to_string(6) == "0.333333");
}

#if defined(__SIZEOF_INT128__)
TEST_CASE("Portable 128-bit paths match native __int128 on random inputs") {
    galsim::Rng rng(31337);
    for (int i = 0; i < 20000; ++i) {
        // Values within +-2^40 raw so that most products/quotients fit.
        const auto a = rng.uniform_int(-(std::int64_t{1} << 40), std::int64_t{1} << 40);
        const auto b = rng.uniform_int(-(std::int64_t{1} << 40), std::int64_t{1} << 40);
        __extension__ using i128 = __int128;
        const i128 prod = static_cast<i128>(a) * b;
        const i128 expected_mul = prod < 0 ? -((-prod) >> 32) : (prod >> 32);  // toward zero
        CHECK((Fixed::from_raw(a) * Fixed::from_raw(b)).raw() ==
              static_cast<std::int64_t>(expected_mul));
        if (b != 0) {
            const i128 expected_div = (static_cast<i128>(a) * (i128{1} << 32)) / b;
            if (expected_div <= std::numeric_limits<std::int64_t>::max() &&
                expected_div >= std::numeric_limits<std::int64_t>::min()) {
                CHECK((Fixed::from_raw(a) / Fixed::from_raw(b)).raw() ==
                      static_cast<std::int64_t>(expected_div));
            }
        }
    }
}

TEST_CASE("Division: the 64-bit shortcuts give the long division's quotient (P1213, DV8)") {
    // Numerators and divisors of every width: below 2^32 (one 64-bit
    // division), divisor below 2^32 (two steps) and both wide (long division).
    galsim::Rng rng(4242);
    __extension__ using i128 = __int128;
    for (int i = 0; i < 60000; ++i) {
        const std::int64_t wa = rng.uniform_int(1, 62);
        const std::int64_t wb = rng.uniform_int(1, 62);
        std::int64_t a = rng.uniform_int(0, (std::int64_t{1} << wa) - 1);
        std::int64_t b = rng.uniform_int(1, (std::int64_t{1} << wb) - 1);
        if (rng.uniform_int(0, 1) == 1) a = -a;
        if (rng.uniform_int(0, 1) == 1) b = -b;
        const i128 expected = (static_cast<i128>(a) * (i128{1} << 32)) / b;  // toward zero
        if (expected > std::numeric_limits<std::int64_t>::max() || expected < std::numeric_limits<std::int64_t>::min()) continue;
        CHECK((Fixed::from_raw(a) / Fixed::from_raw(b)).raw() == static_cast<std::int64_t>(expected));
        CHECK(Fixed::ratio(a, b).raw() == static_cast<std::int64_t>(expected));
    }
}
#endif

TEST_CASE("Fixed random helpers") {
    galsim::Rng rng(8);
    CHECK_FALSE(rng.chance(Fixed::zero()));
    CHECK(rng.chance(Fixed::one()));
    int hits = 0;
    const int n = 100000;
    for (int i = 0; i < n; ++i) {
        const Fixed u = rng.uniform_fixed();
        REQUIRE(u >= Fixed::zero());
        REQUIRE(u < Fixed::one());
        hits += rng.chance(Fixed::lit(0.3)) ? 1 : 0;
    }
    CHECK(hits > 29000);
    CHECK(hits < 31000);

    std::int64_t sum = 0;
    std::int64_t sum_sq = 0;
    for (int i = 0; i < n; ++i) {
        const Fixed x = rng.normal_fixed(Fixed::from_int(10), Fixed::from_int(2));
        REQUIRE(x >= Fixed::from_int(-2));   // bounded at mean +- 6 sd
        REQUIRE(x <= Fixed::from_int(22));
        const std::int64_t milli = (x * Fixed::from_int(1000)).round_int();
        sum += milli;
        sum_sq += milli * milli / 1000;
    }
    const std::int64_t mean_milli = sum / n;                       // ~10000
    const std::int64_t var_milli = sum_sq / n - mean_milli * mean_milli / 1000;  // ~4000
    CHECK(mean_milli > 9970);
    CHECK(mean_milli < 10030);
    CHECK(var_milli > 3880);
    CHECK(var_milli < 4120);
}
