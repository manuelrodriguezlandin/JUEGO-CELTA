#include <doctest.h>

#include <memory>
#include <string>
#include <vector>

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

TEST_CASE("An observer of the daily loop sees every system and changes nothing (ADR 0041)") {
    struct Counter final : SystemObserver {
        std::vector<int> before_calls;
        std::vector<int> after_calls;
        void before(std::size_t index) override {
            if (index >= before_calls.size()) before_calls.resize(index + 1, 0);
            ++before_calls[index];
        }
        void after(std::size_t index) override {
            if (index >= after_calls.size()) after_calls.resize(index + 1, 0);
            ++after_calls[index];
        }
    };
    World watched = make_test_world(7);
    World plain = make_test_world(7);
    Counter counter;
    watched.set_observer(&counter);
    watched.step_days(400);
    plain.step_days(400);
    watched.set_observer(nullptr);
    watched.step_days(10);
    plain.step_days(10);
    CHECK(watched.state_hash() == plain.state_hash());
    REQUIRE(counter.before_calls.size() == watched.system_count() + 1);
    CHECK(counter.before_calls == counter.after_calls);
    for (const int calls : counter.before_calls) CHECK(calls == 400);
    CHECK(std::string(watched.system_name(0)) == "random_walk");
    CHECK(std::string(watched.system_name(watched.system_count())) == "orders");
    CHECK(watched.system_name(watched.system_count() + 1).empty());
}
