// Player orders (orders.hpp, ADR 0022): queue, dispatch to systems, event log,
// determinism, save/load and the order scripts of the command line.

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "test_systems.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

constexpr std::uint32_t kAdd = order_kind::kTestFirst;         // applied: adds params[0]
constexpr std::uint32_t kRefuse = order_kind::kTestFirst + 1;  // rejected: invalid params
constexpr std::uint32_t kShrug = order_kind::kTestFirst + 2;   // rejected without a reason
constexpr std::uint32_t kCancel = order_kind::kTestFirst + 3;  // cancels order params[0]

// Handles the test kinds; remembers on which of its own days each order came.
class OrderTakerSystem final : public System {
public:
    std::string_view name() const noexcept override { return "order_taker"; }
    void on_day(World& /*world*/) override { ++days_seen_; }
    OrderResult on_order(World& world, const Order& order) override {
        if (order.kind == kAdd) {
            total_ += order.params[0];
            applied_.push_back(order.id);
            days_seen_at_order_.push_back(days_seen_);
            world.record_event(event_kind::kTestFirst, order.id);
            return OrderResult::applied();
        }
        if (order.kind == kRefuse) return OrderResult::rejected(order_reason::kInvalidParams);
        if (order.kind == kShrug) return OrderResult::rejected(order_reason::kNone);
        if (order.kind == kCancel) {
            return world.cancel_order(static_cast<OrderId>(order.params[0]))
                       ? OrderResult::applied()
                       : OrderResult::rejected(order_reason::kNotPossible);
        }
        return OrderResult::not_mine();
    }
    std::uint64_t state_hash() const noexcept override {
        std::uint64_t h = hash_mix(kHashSeed, static_cast<std::uint64_t>(total_));
        h = hash_mix(h, static_cast<std::uint64_t>(days_seen_));
        for (const OrderId id : applied_) h = hash_mix(h, id);
        return h;
    }
    void save(Writer& out) const override {
        out.i64(total_);
        out.i64(days_seen_);
        out.u32(static_cast<std::uint32_t>(applied_.size()));
        for (const OrderId id : applied_) out.u32(id);
    }
    bool load(Reader& in) override {
        total_ = in.i64();
        days_seen_ = in.i64();
        const std::uint32_t n = in.u32();
        if (!in.ok() || n > in.remaining() / 4) return false;
        applied_.assign(n, kNoOrder);
        for (OrderId& id : applied_) id = in.u32();
        days_seen_at_order_.clear();
        return in.ok();
    }

    std::int64_t total() const noexcept { return total_; }
    const std::vector<OrderId>& applied() const noexcept { return applied_; }
    const std::vector<std::int64_t>& days_seen_at_order() const noexcept { return days_seen_at_order_; }

private:
    std::int64_t total_ = 0;
    std::int64_t days_seen_ = 0;
    std::vector<OrderId> applied_;
    std::vector<std::int64_t> days_seen_at_order_;  // Not saved: only for the timing test.
};

// Claims every order (to prove that only the first system that claims one sees it).
class GreedySystem final : public System {
public:
    std::string_view name() const noexcept override { return "greedy"; }
    void on_day(World& /*world*/) override {}
    OrderResult on_order(World& /*world*/, const Order& /*order*/) override {
        ++offered_;
        return OrderResult::applied();
    }
    int offered() const noexcept { return offered_; }

private:
    int offered_ = 0;
};

OrderRequest request(std::int64_t day, std::uint32_t kind, std::int64_t param = 0, std::uint32_t target = 0) {
    OrderRequest r;
    r.day = day;
    r.kind = kind;
    r.target = target;
    r.params[0] = param;
    return r;
}

std::vector<Event> order_events(const World& world) {
    std::vector<Event> out;
    for (const Event& e : world.events().events()) {
        if (e.kind == event_kind::kOrderApplied || e.kind == event_kind::kOrderRejected ||
            e.kind == event_kind::kOrderCancelled) {
            out.push_back(e);
        }
    }
    return out;
}

World castro(std::uint64_t seed, std::size_t founders) {
    WorldConfig config;
    config.seed = seed;
    config.start_year = from_bce(300);
    World world(config);
    const CastroSetup setup = setup_castro(world, founders, GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    return world;
}

}  // namespace

TEST_CASE("Orders are refused at submission when they cannot be applied") {
    World world = testing::make_test_world(1);
    world.step_days(10);
    CHECK(world.submit_order(request(10, order_kind::kMarker)) == kNoOrder);  // today: already begun
    CHECK(world.submit_order(request(3, order_kind::kMarker)) == kNoOrder);   // the past
    CHECK(world.submit_order(request(20, order_kind::kNone)) == kNoOrder);    // no kind
    CHECK(world.orders().empty());
    CHECK(world.submit_order(request(11, order_kind::kMarker)) == 1);
    CHECK(world.submit_order(request(11, order_kind::kMarker)) == 2);
    CHECK(world.orders().pending_count() == 2);
    CHECK(world.orders().find(0) == nullptr);
    CHECK(world.orders().find(3) == nullptr);
    CHECK(world.orders().find(2)->submitted_day == 10);
}

TEST_CASE("Test kinds only come through the tests' own door") {
    World world = testing::make_test_world(11);
    CHECK(world.submit_order(request(5, kAdd)) == kNoOrder);
    CHECK(world.submit_order(request(5, order_kind::kTestLast)) == kNoOrder);
    CHECK(world.submit_test_order(request(5, kAdd)) == 1);
    CHECK(world.submit_order(request(5, order_kind::kTestFirst - 1)) == 2);  // an ordinary kind
}

TEST_CASE("A system applying an order can cancel a later one of the same day") {
    World world = testing::make_test_world(12);
    auto* taker = static_cast<OrderTakerSystem*>(world.add_system(std::make_unique<OrderTakerSystem>()));
    const OrderId canceller = world.submit_test_order(request(3, kCancel, 3));
    const OrderId self = world.submit_test_order(request(3, kCancel, 2));  // itself: already taken
    const OrderId victim = world.submit_test_order(request(3, kAdd, 50));
    world.step_days(3);
    CHECK(taker->total() == 0);
    CHECK(world.orders().find(canceller)->status == OrderStatus::kApplied);
    CHECK(world.orders().find(victim)->status == OrderStatus::kCancelled);
    CHECK(world.orders().find(self)->status == OrderStatus::kRejected);
    const std::vector<Event> log = order_events(world);
    REQUIRE(log.size() == 3);
    CHECK(log[0].kind == event_kind::kOrderCancelled);  // recorded while order 1 was applied
    CHECK(log[0].subject == victim);
    CHECK(log[1].kind == event_kind::kOrderApplied);
    CHECK(log[2].kind == event_kind::kOrderRejected);
}

TEST_CASE("Orders are applied at the start of their day, in (day, id) order, before the systems") {
    World world = testing::make_test_world(2);
    auto* taker = static_cast<OrderTakerSystem*>(world.add_system(std::make_unique<OrderTakerSystem>()));
    const OrderId late = world.submit_test_order(request(9, kAdd, 100));
    const OrderId early = world.submit_test_order(request(4, kAdd, 10));
    const OrderId same_day = world.submit_test_order(request(4, kAdd, 1));
    const OrderId marker = world.submit_order(request(6, order_kind::kMarker, 5, 33));

    world.step_days(5);
    CHECK(taker->total() == 11);
    CHECK(taker->applied() == std::vector<OrderId>{early, same_day});
    // Day 4 began with the orders: the system had run on days 1..3 only.
    CHECK(taker->days_seen_at_order() == std::vector<std::int64_t>{3, 3});
    CHECK(world.orders().find(late)->status == OrderStatus::kPending);

    world.step_days(5);
    CHECK(taker->total() == 111);
    CHECK(taker->applied() == std::vector<OrderId>{early, same_day, late});
    for (const OrderId id : {late, early, same_day, marker}) {
        CHECK(world.orders().find(id)->status == OrderStatus::kApplied);
    }
    CHECK(world.orders().pending_count() == 0);

    // The log: the system's own event first, then the world's kOrderApplied.
    const std::vector<Event> log(world.events().events().begin(), world.events().events().end());
    REQUIRE(log.size() == 7);
    CHECK(log[0] == Event{4, 0, event_kind::kTestFirst, early, 0});
    CHECK(log[1] == Event{4, kAdd, event_kind::kOrderApplied, early, 0});
    CHECK(log[3] == Event{4, kAdd, event_kind::kOrderApplied, same_day, 0});
    CHECK(log[4] == Event{6, order_kind::kMarker, event_kind::kOrderApplied, marker, 33});
    CHECK(log[6] == Event{9, kAdd, event_kind::kOrderApplied, late, 0});
}

TEST_CASE("Rejected orders say why") {
    World world = testing::make_test_world(3);
    world.add_system(std::make_unique<OrderTakerSystem>());
    const OrderId refused = world.submit_test_order(request(2, kRefuse, 0, 7));
    const OrderId shrugged = world.submit_test_order(request(2, kShrug));
    const OrderId unknown = world.submit_test_order(request(2, order_kind::kTestFirst + 99));
    world.step_days(2);
    const auto reason = [&](OrderId id) {
        const Order* o = world.orders().find(id);
        REQUIRE(o != nullptr);
        CHECK(o->status == OrderStatus::kRejected);
        return o->reason;
    };
    CHECK(reason(refused) == order_reason::kInvalidParams);
    CHECK(reason(shrugged) == order_reason::kNotPossible);  // a reason is always given
    CHECK(reason(unknown) == order_reason::kUnknownKind);
    const std::vector<Event> log = order_events(world);
    REQUIRE(log.size() == 3);
    CHECK(log[0].kind == event_kind::kOrderRejected);
    CHECK(log[0].subject == refused);
    CHECK(log[0].object == 7);
    CHECK(event_kind::order_kind_of(log[0].value) == kRefuse);
    CHECK(event_kind::order_reason_of(log[0].value) == order_reason::kInvalidParams);
    CHECK(event_kind::order_reason_of(log[2].value) == order_reason::kUnknownKind);
}

TEST_CASE("Only the first system that claims an order sees it") {
    World world = testing::make_test_world(4);
    auto* taker = static_cast<OrderTakerSystem*>(world.add_system(std::make_unique<OrderTakerSystem>()));
    auto* greedy = static_cast<GreedySystem*>(world.add_system(std::make_unique<GreedySystem>()));
    world.submit_test_order(request(1, kAdd, 5));
    world.submit_test_order(request(1, kRefuse));
    world.submit_test_order(request(1, order_kind::kTestFirst + 50));
    world.submit_order(request(1, order_kind::kMarker));  // the world's own: no system sees it
    world.step_days(1);
    CHECK(taker->total() == 5);
    CHECK(greedy->offered() == 1);
    CHECK(world.orders().find(3)->status == OrderStatus::kApplied);
}

TEST_CASE("Pending orders can be cancelled, once") {
    World world = testing::make_test_world(5);
    auto* taker = static_cast<OrderTakerSystem*>(world.add_system(std::make_unique<OrderTakerSystem>()));
    const OrderId kept = world.submit_test_order(request(8, kAdd, 1));
    const OrderId dropped = world.submit_test_order(request(8, kAdd, 1000, 4));
    world.step_days(3);
    CHECK(world.cancel_order(dropped));
    CHECK_FALSE(world.cancel_order(dropped));
    CHECK_FALSE(world.cancel_order(99));
    CHECK_FALSE(world.cancel_order(kNoOrder));
    world.step_days(10);
    CHECK(taker->total() == 1);
    CHECK_FALSE(world.cancel_order(kept));  // already applied
    CHECK(world.orders().find(dropped)->status == OrderStatus::kCancelled);
    const std::vector<Event> log = order_events(world);
    REQUIRE(log.size() == 2);
    CHECK(log[0] == Event{3, kAdd, event_kind::kOrderCancelled, dropped, 4});
    CHECK(log[1].subject == kept);
}

TEST_CASE("Same seed and same orders give the same game; other orders do not") {
    const auto play = [](std::int64_t amount, bool cancel) {
        World world = testing::make_test_world(6);
        world.add_system(std::make_unique<OrderTakerSystem>());
        world.submit_test_order(request(30, kAdd, amount));
        world.step_days(10);
        const OrderId id = world.submit_test_order(request(40, kAdd, 2));
        world.submit_order(request(40, order_kind::kMarker));
        if (cancel) world.cancel_order(id);
        world.step_days(100);
        return world.state_hash();
    };
    CHECK(play(3, false) == play(3, false));
    CHECK(play(3, false) != play(4, false));
    CHECK(play(3, false) != play(3, true));
}

TEST_CASE("Order queue state is in the hash, but an empty queue adds nothing") {
    World a = testing::make_test_world(7);
    World b = testing::make_test_world(7);
    CHECK(a.state_hash() == b.state_hash());
    b.submit_order(request(50, order_kind::kMarker));
    CHECK(a.state_hash() != b.state_hash());  // a pending order is state
}

TEST_CASE("Marker orders leave the castro's people and life events untouched") {
    World plain = castro(31, 80);
    World marked = castro(31, 80);
    for (std::int64_t day = 20; day < 5 * kDaysPerYear; day += 97) {
        REQUIRE(marked.submit_order(request(day, order_kind::kMarker, day)) != kNoOrder);
    }
    plain.step_days(5 * kDaysPerYear);
    marked.step_days(5 * kDaysPerYear);
    CHECK(marked.people().hash() == plain.people().hash());
    std::vector<Event> others;
    for (const Event& e : marked.events().events()) {
        if (e.kind != event_kind::kOrderApplied) others.push_back(e);
    }
    const std::span<const Event> expected = plain.events().events();
    CHECK(std::equal(others.begin(), others.end(), expected.begin(), expected.end()));
    CHECK(order_events(marked).size() == marked.orders().size());
}

TEST_CASE("Save, load and continue with pending orders is identical") {
    World original = testing::make_test_world(8);
    original.add_system(std::make_unique<OrderTakerSystem>());
    original.submit_test_order(request(5, kAdd, 7));
    original.submit_test_order(request(300, kAdd, 11));
    original.submit_test_order(request(200, kRefuse));
    original.submit_order(request(250, order_kind::kMarker));
    const OrderId cancelled = original.submit_test_order(request(260, kAdd, 1000));
    original.step_days(100);
    original.cancel_order(cancelled);
    const std::vector<std::byte> save = original.save();

    World resumed = testing::make_test_world(1);
    auto* taker = static_cast<OrderTakerSystem*>(resumed.add_system(std::make_unique<OrderTakerSystem>()));
    REQUIRE(resumed.load(save));
    CHECK(resumed.state_hash() == original.state_hash());
    CHECK(resumed.orders().pending_count() == 3);
    original.step_days(400);
    resumed.step_days(400);
    CHECK(resumed.state_hash() == original.state_hash());
    CHECK(taker->total() == 18);
    // New orders keep numbering after the loaded ones.
    CHECK(resumed.submit_order(request(1000, order_kind::kMarker)) == 6);
}

TEST_CASE("A castro saved with pending orders continues identically") {
    World original = castro(32, 60);
    original.step_days(kDaysPerYear);
    original.submit_order(request(kDaysPerYear + 10, order_kind::kMarker, 1, 1));
    original.submit_test_order(request(3 * kDaysPerYear, order_kind::kTestFirst + 7));  // no system takes it
    const std::vector<std::byte> save = original.save();
    World resumed = castro(1, 0);
    REQUIRE(resumed.load(save));
    original.step_days(3 * kDaysPerYear);
    resumed.step_days(3 * kDaysPerYear);
    CHECK(resumed.state_hash() == original.state_hash());
    CHECK(resumed.orders().find(1)->status == OrderStatus::kApplied);
    CHECK(resumed.orders().find(2)->status == OrderStatus::kRejected);
}

TEST_CASE("Saves of format 5 (before orders) still load") {
    World original = testing::make_test_world(9);
    original.step_days(50);
    std::vector<std::byte> save = original.save();
    const std::vector<std::byte> with_order = [&] {
        World other = testing::make_test_world(9);
        other.step_days(50);
        other.submit_order(request(60, order_kind::kMarker));
        return other.save();
    }();
    // The order section is where the two saves first differ: a u32 count.
    const auto at = static_cast<std::size_t>(
        std::mismatch(save.begin(), save.end(), with_order.begin()).first - save.begin());
    REQUIRE(at + 4 <= save.size());
    save.erase(save.begin() + static_cast<std::ptrdiff_t>(at), save.begin() + static_cast<std::ptrdiff_t>(at + 4));
    save[4] = std::byte{5};
    World resumed = testing::make_test_world(1);
    REQUIRE(resumed.load(save));
    CHECK(resumed.state_hash() == original.state_hash());
    CHECK(resumed.orders().empty());
}

TEST_CASE("Order scripts are read strictly") {
    const OrderScript good = parse_order_script(
        R"({"formato": 1, "ordenes": [{"dia": 10, "tipo": 1}, {"dia": 3, "tipo": 4294901760, "sujeto": 2, "parametros": [-1, 2, 3, 4]}]})");
    REQUIRE_MESSAGE(good, good.error);
    REQUIRE(good.orders.size() == 2);
    CHECK(good.orders[0].day == 10);
    CHECK(good.orders[0].kind == order_kind::kMarker);
    CHECK(good.orders[1].kind == order_kind::kTestFirst);
    CHECK(good.orders[1].target == 2);
    CHECK(good.orders[1].params[0] == -1);
    CHECK(good.orders[1].params[3] == 4);

    for (const char* bad : {
             R"({"ordenes": []})",
             R"({"formato": 2, "ordenes": []})",
             R"({"formato": 1})",
             R"({"formato": 1, "ordenes": [{"tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 0, "tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1.5, "tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 0}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 4294967296}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1, "sujeto": -1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1, "parametros": [1, 2, 3, 4, 5]}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1, "parametros": [0.5]}]})",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1)",
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1, "parametro": [5]}]})",  // misspelt key
             R"({"formato": 1, "ordenes": [{"dia": 1, "tipo": 1, "objetivo": 2}]})",
             R"({"formato": 1, "ordenes": [], "extra": true})",
             R"({"formato": 1, "ordenes": [1]})",
             R"([{"formato": 1, "ordenes": []}])",
         }) {
        INFO(bad);
        CHECK_FALSE(parse_order_script(bad));
    }
    CHECK_FALSE(load_order_script("/nonexistent/ordenes.json"));
}

TEST_CASE("Designed kinds without a system are rejected as such, unknown kinds as unknown") {
    World world = testing::make_test_world(1);
    const OrderId sowing = world.submit_order(request(2, order_kind::kSpringSowing, 1, 76));
    const OrderId dilemma = world.submit_order(request(2, order_kind::kDilemmaMarriage, 1, 1));
    const OrderId unknown = world.submit_order(request(2, 999));
    REQUIRE(sowing != kNoOrder);
    REQUIRE(dilemma != kNoOrder);
    REQUIRE(unknown != kNoOrder);
    world.step_days(2);
    CHECK(world.orders().find(sowing)->reason == order_reason::kNoSystemYet);
    CHECK(world.orders().find(dilemma)->reason == order_reason::kNoSystemYet);
    CHECK(world.orders().find(unknown)->reason == order_reason::kUnknownKind);
    for (std::uint32_t kind = 0; kind < 500; ++kind) {
        INFO(kind);
        const bool designed = kind == order_kind::kMarker || (kind >= 100 && kind <= 112) || kind == 114 || kind == 115 ||
                              (kind >= 200 && kind <= 203) || (kind >= 400 && kind <= 404);  // 404: colocar (P1487)
        CHECK(order_kind::is_designed(kind) == designed);
    }
}

TEST_CASE("Order scripts keep the day each order was given") {
    const OrderScript script = parse_order_script(
        R"({"formato": 1, "ordenes": [{"dia": 3, "tipo": 1}, {"dia": 10, "enviada": 4, "tipo": 101, "sujeto": 2, "parametros": [85, 15, 100, 0]}, {"dia": 5, "enviada": 4, "tipo": 1}]})");
    REQUIRE_MESSAGE(script, script.error);
    REQUIRE(script.orders.size() == 3);
    CHECK(script.orders[0].sent == 0);
    CHECK(script.orders[1].sent == 4);
    CHECK(script.orders[2].day == 5);

    // format_order_script writes what parse_order_script reads.
    const OrderScript again = parse_order_script(format_order_script(script.orders));
    REQUIRE_MESSAGE(again, again.error);
    REQUIRE(again.orders.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(again.orders[i].day == script.orders[i].day);
        CHECK(again.orders[i].sent == script.orders[i].sent);
        CHECK(again.orders[i].kind == script.orders[i].kind);
        CHECK(again.orders[i].target == script.orders[i].target);
        CHECK(again.orders[i].params == script.orders[i].params);
    }
    CHECK(parse_order_script(format_order_script({})));

    for (const char* bad : {
             R"({"formato": 1, "ordenes": [{"dia": 3, "enviada": 3, "tipo": 1}]})",   // given on its own day
             R"({"formato": 1, "ordenes": [{"dia": 3, "enviada": -1, "tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 3, "enviada": 1.5, "tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 9, "enviada": 5, "tipo": 1}, {"dia": 9, "enviada": 4, "tipo": 1}]})",
             R"({"formato": 1, "ordenes": [{"dia": 9, "enviada": 5, "tipo": 1}, {"dia": 9, "tipo": 1}]})",
         }) {
        INFO(bad);
        CHECK_FALSE(parse_order_script(bad));
    }
}

TEST_CASE("Playing a script submits each order on the day it was given") {
    const OrderScript script = parse_order_script(
        R"({"formato": 1, "ordenes": [{"dia": 3, "tipo": 1}, {"dia": 9, "enviada": 4, "tipo": 1, "parametros": [7]}, {"dia": 30, "enviada": 25, "tipo": 1}]})");
    REQUIRE(script);
    World by_hand = testing::make_test_world(1);
    by_hand.step_days(5);  // the game starts on day 5
    World scripted = testing::make_test_world(1);
    scripted.step_days(5);

    REQUIRE(by_hand.submit_order(request(5 + 3, order_kind::kMarker)) != kNoOrder);
    by_hand.step_days(4);
    REQUIRE(by_hand.submit_order(request(5 + 9, order_kind::kMarker, 7)) != kNoOrder);
    by_hand.step_days(16);  // the third order would be given on day 25: after the end

    std::string error;
    REQUIRE_MESSAGE(play_order_script(scripted, script, 20, error), error);
    CHECK(scripted.days_elapsed() == 25);
    CHECK(scripted.orders().size() == 2);
    CHECK(scripted.orders().find(2)->submitted_day == 9);
    CHECK(scripted.state_hash() == by_hand.state_hash());

    // An order the world refuses stops the play with a reason.
    OrderScript refused = script;
    refused.orders[1].kind = order_kind::kTestFirst;
    World stopped = testing::make_test_world(1);
    CHECK_FALSE(play_order_script(stopped, refused, 20, error));
    CHECK(error.find("order 1") != std::string::npos);
}
