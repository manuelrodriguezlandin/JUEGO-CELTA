#pragma once

// Player orders: the only way a front-end (the text prototype, Unreal) changes
// the course of a game. ADR 0022.
//
// An order is input, not a decree: it says what the player proposes or asks
// for, dated to the day on which it takes effect, and the simulation decides
// what happens (ADR 0018 §10: the manager influences, people keep their own
// will). The queue makes that input reproducible:
//  - every order gets a dense id (1, 2, 3...) when it is submitted, never
//    reused; the id is the stable tie-break between orders of the same day;
//  - orders are applied at the start of their day, before any system runs that
//    day, in (day, id) order. The world offers each order to its systems in
//    registration order; the first system that claims it applies or rejects it;
//  - every outcome goes to the event log (event_kind::kOrderApplied,
//    kOrderRejected, kOrderCancelled), and the whole queue (pending and
//    resolved orders) goes into the state hash and the save game;
//  - same seed + same systems + same orders => same game.
//
// A world in which no order was ever submitted hashes and runs exactly as
// before the queue existed.
//
// While an order is being applied, a system may submit orders (for later days)
// or cancel any order still pending, including a later one of the same day;
// the order being applied can no longer be cancelled.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/serialization.hpp"

namespace galsim {

using OrderId = std::uint32_t;
inline constexpr OrderId kNoOrder = 0;

inline constexpr std::size_t kOrderParams = 4;

// What the player asks for. Values are part of the save format, of the C API
// and of order scripts: never renumber; only append new kinds.
namespace order_kind {
inline constexpr std::uint32_t kNone = 0;  // invalid
// No effect on the simulation: the world applies it and logs it. A bookmark in
// the chronicle for front-ends, and the test of the whole pipeline.
inline constexpr std::uint32_t kMarker = 1;
// The kinds of the seasonal assembly ("Un año en Castrolandín", ADR 0020 §1:
// what to sow, how much to store, which common work, extra effort) are added
// here when their design is approved; each one is handled by its system.

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;
// Test kinds; World::submit_order refuses them (tests use submit_test_order).
constexpr bool is_test(std::uint32_t kind) noexcept { return kind >= kTestFirst; }
}  // namespace order_kind

// Why an order was rejected on its day (high half of a kOrderRejected value).
// Never renumber; only append.
namespace order_reason {
inline constexpr std::uint32_t kNone = 0;
inline constexpr std::uint32_t kUnknownKind = 1;    // no system of this world handles the kind
inline constexpr std::uint32_t kInvalidTarget = 2;  // the person, house or settlement does not fit
inline constexpr std::uint32_t kInvalidParams = 3;  // parameters out of range for the kind
inline constexpr std::uint32_t kNotPossible = 4;    // valid, but cannot be done that day
inline constexpr std::uint32_t kDeclined = 5;       // the people concerned did not agree
}  // namespace order_reason

enum class OrderStatus : std::uint8_t { kPending = 0, kApplied = 1, kRejected = 2, kCancelled = 3 };

// What a front-end submits.
struct OrderRequest {
    std::int64_t day = 0;     // World::days_elapsed() of the day it applies; after today.
    std::uint32_t kind = order_kind::kNone;
    std::uint32_t target = 0;  // Person, house or settlement id, as the kind defines; 0 none.
    std::array<std::int64_t, kOrderParams> params{};  // Integers or Fixed::raw(), per kind.
};

struct Order {
    OrderId id = kNoOrder;
    std::int64_t day = 0;
    std::uint32_t kind = order_kind::kNone;
    std::uint32_t target = 0;
    std::array<std::int64_t, kOrderParams> params{};
    std::int64_t submitted_day = 0;  // World::days_elapsed() when it was submitted.
    OrderStatus status = OrderStatus::kPending;
    std::uint32_t reason = order_reason::kNone;  // Set only when rejected.

    friend bool operator==(const Order&, const Order&) = default;
};

// What a system answers when the world offers it an order (System::on_order).
struct OrderResult {
    enum class Handling : std::uint8_t { kNotMine, kApplied, kRejected };
    Handling handling = Handling::kNotMine;
    std::uint32_t reason = order_reason::kNone;

    static constexpr OrderResult not_mine() noexcept { return {}; }
    static constexpr OrderResult applied() noexcept { return {Handling::kApplied, order_reason::kNone}; }
    static constexpr OrderResult rejected(std::uint32_t why) noexcept { return {Handling::kRejected, why}; }
};

// Every order ever submitted to a world. World owns one; front-ends go through
// World::submit_order / cancel_order.
class OrderQueue {
public:
    // Adds an order for request.day, which must be after `today` (today's
    // orders were applied when the day began) and of a kind other than kNone
    // (nor a test kind, unless allow_test_kinds). Returns its id, or kNoOrder
    // if refused.
    OrderId submit(const OrderRequest& request, std::int64_t today, bool allow_test_kinds = false);
    // Cancels a pending order. Returns false for unknown or resolved orders.
    bool cancel(OrderId id);
    // Removes and returns the next pending order due on or before `day`, in
    // application order (day, then id); kNoOrder if none. One at a time, so
    // that a system applying an order can still cancel a later one of the
    // same day.
    OrderId take_next_due(std::int64_t day);
    // Marks a taken order as applied or rejected.
    void resolve(OrderId id, OrderStatus status, std::uint32_t reason);

    const Order* find(OrderId id) const noexcept;
    std::span<const Order> all() const noexcept { return orders_; }
    std::size_t size() const noexcept { return orders_.size(); }
    bool empty() const noexcept { return orders_.empty(); }
    std::size_t pending_count() const noexcept { return pending_.size(); }

    // Hash of every order and its status, in id order.
    std::uint64_t hash() const noexcept;

    void save(Writer& out) const;
    // Rejects malformed input or a state impossible on day `today` (a pending
    // order not after today, a resolved one after it...); on failure the queue
    // is left unchanged.
    bool load(Reader& in, std::int64_t today);

private:
    std::vector<Order> orders_;     // Index = id - 1.
    std::vector<OrderId> pending_;  // Sorted by (day, id).
};

// An order script for the command line and tests: a JSON file such as
//   {"formato": 1, "ordenes": [{"dia": 10, "tipo": 1, "sujeto": 0, "parametros": [3]}]}
// where "dia" counts from the first day of play (1 = the day after the game
// starts), "sujeto" and "parametros" (up to kOrderParams integers) are optional.
struct OrderScript {
    std::vector<OrderRequest> orders;  // Days relative to the start of play.
    std::string error;                 // Empty on success.
    explicit operator bool() const noexcept { return error.empty(); }
};
OrderScript load_order_script(const std::string& path);
OrderScript parse_order_script(std::string_view text);

}  // namespace galsim
