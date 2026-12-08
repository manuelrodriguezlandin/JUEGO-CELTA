#include <doctest.h>

#include <memory>

#include "galsim/world.hpp"
#include "test_systems.hpp"

using namespace galsim;
using galsim::testing::make_test_world;
using galsim::testing::RandomWalkSystem;

TEST_CASE("World advances time and calls every system once per day") {
    WorldConfig config;
    config.start_year = from_bce(500);
    World world(config);
    auto* walk = static_cast<RandomWalkSystem*>(
        world.add_system(std::make_unique<RandomWalkSystem>(world)));
    world.step_days(3 * kDaysPerYear + 10);
    CHECK(world.days_elapsed() == 3 * kDaysPerYear + 10);
    CHECK(walk->days_seen() == world.days_elapsed());
    CHECK(world.date().year == from_bce(497));
    CHECK(world.date().day_of_year == 10);
}

TEST_CASE("Same seed reproduces the same state; another seed does not") {
    World a = make_test_world(42);
    World b = make_test_world(42);
    World c = make_test_world(43);
    a.step_days(10 * kDaysPerYear);
    b.step_days(10 * kDaysPerYear);
    c.step_days(10 * kDaysPerYear);
    CHECK(a.state_hash() == b.state_hash());
    CHECK(a.state_hash() != c.state_hash());
}

TEST_CASE("Stepping in chunks equals stepping all at once") {
    World a = make_test_world(9);
    World b = make_test_world(9);
    a.step_days(1000);
    for (int i = 0; i < 10; ++i) {
        b.step_days(100);
    }
    CHECK(a.state_hash() == b.state_hash());
}
