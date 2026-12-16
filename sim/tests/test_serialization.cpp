#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "galsim/serialization.hpp"
#include "galsim/world.hpp"
#include "test_systems.hpp"

using namespace galsim;
using galsim::testing::make_test_world;

TEST_CASE("Writer output is little-endian and independent of the host") {
    Writer w;
    w.u32(0x01020304U);
    const auto& b = w.bytes();
    REQUIRE(b.size() == 4);
    CHECK(std::to_integer<int>(b[0]) == 0x04);
    CHECK(std::to_integer<int>(b[3]) == 0x01);
}

TEST_CASE("Every value type round-trips") {
    Writer w;
    w.u8(200);
    w.u16(65000);
    w.u32(4000000000U);
    w.u64(std::numeric_limits<std::uint64_t>::max());
    w.i32(-123456);
    w.i64(std::numeric_limits<std::int64_t>::min());
    w.f64(-3.25);
    w.f64(std::numeric_limits<double>::infinity());
    w.boolean(true);
    w.str("Brigantium");
    w.str("");

    Reader r(w.bytes());
    CHECK(r.u8() == 200);
    CHECK(r.u16() == 65000);
    CHECK(r.u32() == 4000000000U);
    CHECK(r.u64() == std::numeric_limits<std::uint64_t>::max());
    CHECK(r.i32() == -123456);
    CHECK(r.i64() == std::numeric_limits<std::int64_t>::min());
    CHECK(r.f64() == -3.25);
    CHECK(std::isinf(r.f64()));
    CHECK(r.boolean());
    CHECK(r.str() == "Brigantium");
    CHECK(r.str().empty());
    CHECK(r.ok());
    CHECK(r.at_end());
}

TEST_CASE("Reader fails safely on truncated or corrupt input") {
    Writer w;
    w.u32(7);
    Reader r(w.bytes());
    CHECK(r.u64() == 0);  // asks for more bytes than available
    CHECK_FALSE(r.ok());
    CHECK(r.u8() == 0);   // stays failed

    Writer bad_string;
    bad_string.u32(1000);  // length prefix larger than the data
    Reader rs(bad_string.bytes());
    CHECK(rs.str().empty());
    CHECK_FALSE(rs.ok());

    Writer bad_bool;
    bad_bool.u8(7);
    Reader rb(bad_bool.bytes());
    rb.boolean();
    CHECK_FALSE(rb.ok());
}

TEST_CASE("RNG state round-trips and continues the same sequence") {
    Rng a(77);
    a.next_u64();
    Writer w;
    write_rng(w, a);
    Reader r(w.bytes());
    Rng b = read_rng(r);
    for (int i = 0; i < 100; ++i) {
        CHECK(a.next_u64() == b.next_u64());
    }
}

TEST_CASE("A loaded world continues exactly like the original") {
    World original = make_test_world(42);
    original.step_days(1234);
    const std::vector<std::byte> save = original.save();

    World restored = make_test_world(999);  // different seed: load must overwrite it
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(restored.date() == original.date());

    original.step_days(5000);
    restored.step_days(5000);
    CHECK(restored.state_hash() == original.state_hash());
}

TEST_CASE("Loading invalid data fails and leaves the world unchanged") {
    World world = make_test_world(5);
    world.step_days(100);
    const std::uint64_t before = world.state_hash();
    std::vector<std::byte> save = world.save();

    SUBCASE("empty input") { CHECK_FALSE(world.load({})); }
    SUBCASE("wrong magic") {
        save[0] = std::byte{0};
        CHECK_FALSE(world.load(save));
    }
    SUBCASE("truncated") {
        save.resize(save.size() - 3);
        CHECK_FALSE(world.load(save));
    }
    SUBCASE("trailing garbage") {
        save.push_back(std::byte{1});
        CHECK_FALSE(world.load(save));
    }
    SUBCASE("absurd number of days (header: magic, version, seed, start year, days)") {
        constexpr std::size_t kDaysOffset = 4 + 4 + 8 + 4;
        const auto put_days = [&](std::int64_t days) {
            for (std::size_t i = 0; i < 8; ++i) {
                save[kDaysOffset + i] = static_cast<std::byte>((static_cast<std::uint64_t>(days) >> (8 * i)) & 0xFFU);
            }
        };
        put_days(World::kMaxDaysElapsed + 1);
        CHECK_FALSE(world.load(save));
        put_days(std::numeric_limits<std::int64_t>::max());
        CHECK_FALSE(world.load(save));
        put_days(-1);
        CHECK_FALSE(world.load(save));
    }
    SUBCASE("a start year whose last year overflows") {
        constexpr std::size_t kYearOffset = 4 + 4 + 8;
        const std::uint32_t year = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max() - 1);
        for (std::size_t i = 0; i < 4; ++i) save[kYearOffset + i] = static_cast<std::byte>((year >> (8 * i)) & 0xFFU);
        constexpr std::int64_t kDays = 3 * kDaysPerYear;
        for (std::size_t i = 0; i < 8; ++i) {
            save[kYearOffset + 4 + i] = static_cast<std::byte>((static_cast<std::uint64_t>(kDays) >> (8 * i)) & 0xFFU);
        }
        CHECK_FALSE(world.load(save));
    }
    SUBCASE("different systems") {
        World other(WorldConfig{});
        CHECK_FALSE(world.load(other.save()));
    }
    CHECK(world.state_hash() == before);
    CHECK(world.days_elapsed() == 100);
}
