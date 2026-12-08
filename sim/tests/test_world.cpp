#include <doctest.h>

#include <memory>

#include "galsim/world.hpp"

using namespace galsim;

namespace {

// Minimal system used to check the scheduling and determinism guarantees.
class RandomWalkSystem final : public System {
public:
    explicit RandomWalkSystem(const World& world) : rng_(world.stream(1)) {}
    std::string_view name() const noexcept override { return "random_walk"; }
    void on_day(World& /*world*/) override {
        ++days_seen_;
        position_ += rng_.uniform_int(-1, 1);
    }
    std::uint64_t state_hash() const noexcept override {
        return hash_mix(hash_mix(kHashSeed, static_cast<std::uint64_t>(position_)),
                        static_cast<std::uint64_t>(days_seen_));
    }
    std::int64_t days_seen() const noexcept { return days_seen_; }

private:
    Rng rng_;
    std::int64_t position_ = 0;
    std::int64_t days_seen_ = 0;
};

World make_world(std::uint64_t seed) {
    WorldConfig config;
    config.seed = seed;
    config.start_year = from_bce(500);
    World world(config);
    world.add_system(std::make_unique<RandomWalkSystem>(world));
    return world;
}

}  // namespace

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
    World a = make_world(42);
    World b = make_world(42);
    World c = make_world(43);
    a.step_days(10 * kDaysPerYear);
    b.step_days(10 * kDaysPerYear);
    c.step_days(10 * kDaysPerYear);
    CHECK(a.state_hash() == b.state_hash());
    CHECK(a.state_hash() != c.state_hash());
}

TEST_CASE("Stepping in chunks equals stepping all at once") {
    World a = make_world(9);
    World b = make_world(9);
    a.step_days(1000);
    for (int i = 0; i < 10; ++i) {
        b.step_days(100);
    }
    CHECK(a.state_hash() == b.state_hash());
}
