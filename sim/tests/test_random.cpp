#include <doctest.h>

#include <array>
#include <cmath>
#include <cstdint>

#include "galsim/random.hpp"

using galsim::Rng;
using galsim::SplitMix64;

TEST_CASE("SplitMix64 matches the reference sequence for seed 0") {
    SplitMix64 sm(0);
    CHECK(sm.next() == 0xE220A8397B1DCDAFULL);
    CHECK(sm.next() == 0x6E789E6AA1B965F4ULL);
    CHECK(sm.next() == 0x06C45D188009454FULL);
}

TEST_CASE("xoshiro256** matches the reference algorithm for state {1,2,3,4}") {
    Rng rng = Rng::from_state({1, 2, 3, 4});
    const std::array<std::uint64_t, 6> expected = {
        11520ULL, 0ULL, 1509978240ULL, 1215971899390074240ULL,
        1216172134540287360ULL, 607988272756665600ULL};
    for (auto value : expected) {
        CHECK(rng.next_u64() == value);
    }
}

TEST_CASE("Same seed gives the same sequence; different seeds differ") {
    Rng a(42);
    Rng b(42);
    Rng c(43);
    bool any_difference = false;
    for (int i = 0; i < 1000; ++i) {
        const auto va = a.next_u64();
        CHECK(va == b.next_u64());
        any_difference = any_difference || (va != c.next_u64());
    }
    CHECK(any_difference);
}

TEST_CASE("Streams are independent of call order") {
    const Rng s1_first = Rng::for_stream(7, 1);
    Rng other = Rng::for_stream(7, 2);
    other.next_u64();
    const Rng s1_again = Rng::for_stream(7, 1);
    CHECK(s1_first.state() == s1_again.state());
    CHECK(Rng::for_stream(7, 1).state() != Rng::for_stream(7, 2).state());
    CHECK(Rng::for_stream(7, 1).state() != Rng::for_stream(8, 1).state());
}

TEST_CASE("uniform_int stays in range and covers it") {
    Rng rng(123);
    std::array<int, 6> counts{};
    for (int i = 0; i < 60000; ++i) {
        const auto v = rng.uniform_int(1, 6);
        REQUIRE(v >= 1);
        REQUIRE(v <= 6);
        counts[static_cast<std::size_t>(v - 1)]++;
    }
    for (int count : counts) {
        CHECK(count > 9000);   // expected 10000 each
        CHECK(count < 11000);
    }
    CHECK(rng.uniform_int(5, 5) == 5);
    CHECK(rng.uniform_int(9, 3) == 9);  // degenerate range returns lo
    const auto full = rng.uniform_int(INT64_MIN, INT64_MAX);
    (void)full;  // must not hang or overflow
}

TEST_CASE("uniform01 is in [0,1) with mean close to 0.5") {
    Rng rng(99);
    double sum = 0.0;
    const int n = 100000;
    for (int i = 0; i < n; ++i) {
        const double u = rng.uniform01();
        REQUIRE(u >= 0.0);
        REQUIRE(u < 1.0);
        sum += u;
    }
    CHECK(std::abs(sum / n - 0.5) < 0.01);
}

TEST_CASE("chance respects its probability and the edges") {
    Rng rng(5);
    CHECK_FALSE(rng.chance(0.0));
    CHECK(rng.chance(1.0));
    int hits = 0;
    const int n = 100000;
    for (int i = 0; i < n; ++i) {
        hits += rng.chance(0.3) ? 1 : 0;
    }
    CHECK(std::abs(static_cast<double>(hits) / n - 0.3) < 0.01);
}

TEST_CASE("normal has the requested mean and standard deviation") {
    Rng rng(2024);
    const int n = 200000;
    double sum = 0.0;
    double sum_sq = 0.0;
    for (int i = 0; i < n; ++i) {
        const double x = rng.normal(10.0, 2.0);
        REQUIRE(std::isfinite(x));
        sum += x;
        sum_sq += x * x;
    }
    const double mean = sum / n;
    const double stddev = std::sqrt(sum_sq / n - mean * mean);
    CHECK(std::abs(mean - 10.0) < 0.05);
    CHECK(std::abs(stddev - 2.0) < 0.05);
}
