#include <doctest.h>

#include <memory>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/event_log.hpp"
#include "galsim/world.hpp"
#include "test_systems.hpp"

using namespace galsim;

namespace {

constexpr std::uint32_t kStep = event_kind::kTestFirst;
constexpr std::uint32_t kMeet = event_kind::kTestFirst + 1;

// Records a step event most days and, now and then, a meeting between two
// entities chosen at random.
class ChattySystem final : public System {
public:
    explicit ChattySystem(const World& world) : rng_(world.stream(7)) {}
    std::string_view name() const noexcept override { return "chatty"; }
    void on_day(World& world) override {
        if (rng_.chance(Fixed::lit(0.5))) {
            world.record_event(kStep, 1, 0, rng_.uniform_int(-5, 5));
        }
        if (rng_.chance(Fixed::lit(0.1))) {
            const auto a = static_cast<std::uint32_t>(rng_.uniform_int(1, 9));
            const auto b = static_cast<std::uint32_t>(rng_.uniform_int(1, 9));
            world.record_event(kMeet, a, b);
        }
    }
    void save(Writer& out) const override { write_rng(out, rng_); }
    bool load(Reader& in) override {
        rng_ = read_rng(in);
        return in.ok();
    }

private:
    Rng rng_;
};

World make_chatty_world(std::uint64_t seed) {
    WorldConfig config;
    config.seed = seed;
    World world(config);
    world.add_system(std::make_unique<ChattySystem>(world));
    return world;
}

}  // namespace

TEST_CASE("EventLog keeps events in day order and rejects going back in time") {
    EventLog log;
    CHECK(log.record(Event{1, 0, kStep, 1, 0}));
    CHECK(log.record(Event{1, 0, kStep, 2, 0}));
    CHECK(log.record(Event{5, 0, kStep, 3, 0}));
    CHECK_FALSE(log.record(Event{4, 0, kStep, 4, 0}));
    CHECK(log.size() == 3);
}

TEST_CASE("EventLog queries by date range and by entity") {
    EventLog log;
    log.record(Event{1, 10, kStep, 1, 0});
    log.record(Event{3, 20, kMeet, 1, 2});
    log.record(Event{3, 30, kMeet, 3, 4});
    log.record(Event{8, 40, kMeet, 2, 1});

    CHECK(log.between(2, 3).size() == 2);
    CHECK(log.between(0, 100).size() == 4);
    CHECK(log.between(4, 7).empty());
    CHECK(log.between(9, 1).empty());

    const std::vector<Event> about_one = log.about(1);
    REQUIRE(about_one.size() == 3);
    CHECK(about_one[0].value == 10);
    CHECK(about_one[2].value == 40);
    CHECK(log.about(4).size() == 1);
    CHECK(log.about(99).empty());
}

TEST_CASE("EventLog hash depends on every field and on order") {
    EventLog a;
    EventLog b;
    CHECK(a.hash() == b.hash());
    a.record(Event{1, 5, kStep, 1, 2});
    b.record(Event{1, 5, kStep, 2, 1});
    CHECK(a.hash() != b.hash());
}

TEST_CASE("EventLog save/load round trip and validation") {
    EventLog log;
    log.record(Event{2, -7, kStep, 1, 0});
    log.record(Event{9, 123456789012LL, kMeet, 4, 5});

    Writer out;
    log.save(out);

    EventLog copy;
    Reader in(out.bytes());
    REQUIRE(copy.load(in, 9));
    CHECK(in.at_end());
    CHECK(copy.size() == 2);
    CHECK(copy.events()[1] == log.events()[1]);
    CHECK(copy.hash() == log.hash());

    // An event after the save's own date is rejected; the target stays unchanged.
    EventLog strict;
    strict.record(Event{0, 1, kStep, 1, 0});
    Reader again(out.bytes());
    CHECK_FALSE(strict.load(again, 8));
    CHECK(strict.size() == 1);

    // Truncated data is rejected.
    std::vector<std::byte> bytes = out.bytes();
    bytes.resize(bytes.size() - 3);
    Reader truncated(bytes);
    CHECK_FALSE(strict.load(truncated, 100));
    CHECK(strict.size() == 1);
}

TEST_CASE("Events are deterministic and part of the world hash") {
    World a = make_chatty_world(11);
    World b = make_chatty_world(11);
    World c = make_chatty_world(12);
    a.step_days(400);
    b.step_days(400);
    c.step_days(400);
    CHECK(a.events().size() > 100);
    CHECK(a.events().hash() == b.events().hash());
    CHECK(a.state_hash() == b.state_hash());
    CHECK(a.events().hash() != c.events().hash());
    CHECK(a.events().events().back().day <= a.days_elapsed());
}

TEST_CASE("World save -> load -> continue keeps the event log identical") {
    World original = make_chatty_world(21);
    original.step_days(300);
    const std::vector<std::byte> save = original.save();

    World restored = make_chatty_world(999);
    REQUIRE(restored.load(save));
    CHECK(restored.events().size() == original.events().size());
    CHECK(restored.state_hash() == original.state_hash());

    original.step_days(200);
    restored.step_days(200);
    CHECK(restored.events().hash() == original.events().hash());
    CHECK(restored.state_hash() == original.state_hash());
}
