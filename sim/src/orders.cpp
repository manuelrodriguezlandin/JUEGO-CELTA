#include "galsim/orders.hpp"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "galsim/json.hpp"
#include "galsim/world.hpp"

namespace galsim {

namespace {

bool comes_before(const Order& a, const Order& b) noexcept {
    return a.day != b.day ? a.day < b.day : a.id < b.id;
}

}  // namespace

OrderId OrderQueue::submit(const OrderRequest& request, std::int64_t today) {
    if (request.kind == order_kind::kNone || request.day <= today || today < 0 ||
        orders_.size() >= std::numeric_limits<OrderId>::max() - 1U) {
        return kNoOrder;
    }
    Order order;
    order.id = static_cast<OrderId>(orders_.size() + 1);
    order.day = request.day;
    order.kind = request.kind;
    order.target = request.target;
    order.params = request.params;
    order.submitted_day = today;
    orders_.push_back(order);
    // The new id is the largest, so it goes after every pending order of its day.
    const auto at = std::upper_bound(pending_.begin(), pending_.end(), order.day,
                                     [this](std::int64_t day, OrderId id) { return day < orders_[id - 1].day; });
    pending_.insert(at, order.id);
    return order.id;
}

bool OrderQueue::cancel(OrderId id) {
    const auto it = std::find(pending_.begin(), pending_.end(), id);
    if (it == pending_.end()) return false;
    pending_.erase(it);
    orders_[id - 1].status = OrderStatus::kCancelled;
    return true;
}

std::vector<OrderId> OrderQueue::take_due(std::int64_t day) {
    const auto end = std::find_if(pending_.begin(), pending_.end(),
                                  [&](OrderId id) { return orders_[id - 1].day > day; });
    std::vector<OrderId> due(pending_.begin(), end);
    pending_.erase(pending_.begin(), end);
    return due;
}

void OrderQueue::resolve(OrderId id, OrderStatus status, std::uint32_t reason) {
    if (id == kNoOrder || id > orders_.size()) return;
    Order& order = orders_[id - 1];
    order.status = status;
    order.reason = status == OrderStatus::kRejected ? reason : order_reason::kNone;
}

const Order* OrderQueue::find(OrderId id) const noexcept {
    if (id == kNoOrder || id > orders_.size()) return nullptr;
    return &orders_[id - 1];
}

std::uint64_t OrderQueue::hash() const noexcept {
    std::uint64_t h = kHashSeed;
    for (const Order& o : orders_) {
        h = hash_mix(h, o.id);
        h = hash_mix(h, static_cast<std::uint64_t>(o.day));
        h = hash_mix(h, o.kind);
        h = hash_mix(h, o.target);
        for (const std::int64_t p : o.params) h = hash_mix(h, static_cast<std::uint64_t>(p));
        h = hash_mix(h, static_cast<std::uint64_t>(o.submitted_day));
        h = hash_mix(h, static_cast<std::uint64_t>(o.status));
        h = hash_mix(h, o.reason);
    }
    return h;
}

void OrderQueue::save(Writer& out) const {
    out.u32(static_cast<std::uint32_t>(orders_.size()));
    for (const Order& o : orders_) {
        out.i64(o.day);
        out.u32(o.kind);
        out.u32(o.target);
        for (const std::int64_t p : o.params) out.i64(p);
        out.i64(o.submitted_day);
        out.u8(static_cast<std::uint8_t>(o.status));
        out.u32(o.reason);
    }
}

bool OrderQueue::load(Reader& in, std::int64_t today) {
    constexpr std::uint64_t kBytesPerOrder = 8 + 4 + 4 + 8 * kOrderParams + 8 + 1 + 4;
    const std::uint32_t count = in.u32();
    if (!in.ok() || count > in.remaining() / kBytesPerOrder || count >= std::numeric_limits<OrderId>::max()) {
        return false;
    }
    OrderQueue loaded;
    loaded.orders_.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        Order o;
        o.id = i + 1;
        o.day = in.i64();
        o.kind = in.u32();
        o.target = in.u32();
        for (std::int64_t& p : o.params) p = in.i64();
        o.submitted_day = in.i64();
        const std::uint8_t status = in.u8();
        o.reason = in.u32();
        if (!in.ok() || o.kind == order_kind::kNone || status > static_cast<std::uint8_t>(OrderStatus::kCancelled) ||
            o.submitted_day < 0 || o.submitted_day > today || o.day <= o.submitted_day) {
            return false;
        }
        o.status = static_cast<OrderStatus>(status);
        // Ids are given in submission order.
        if (!loaded.orders_.empty() && o.submitted_day < loaded.orders_.back().submitted_day) return false;
        switch (o.status) {
            case OrderStatus::kPending:
                if (o.day <= today || o.reason != order_reason::kNone) return false;
                break;
            case OrderStatus::kApplied:
                if (o.day > today || o.reason != order_reason::kNone) return false;
                break;
            case OrderStatus::kRejected:
                if (o.day > today || o.reason == order_reason::kNone) return false;
                break;
            case OrderStatus::kCancelled:
                if (o.reason != order_reason::kNone) return false;
                break;
        }
        loaded.orders_.push_back(o);
        if (o.status == OrderStatus::kPending) loaded.pending_.push_back(o.id);
    }
    std::stable_sort(loaded.pending_.begin(), loaded.pending_.end(), [&](OrderId a, OrderId b) {
        return comes_before(loaded.orders_[a - 1], loaded.orders_[b - 1]);
    });
    *this = std::move(loaded);
    return true;
}

namespace {

OrderScript script_from_json(const json::Value& root) {
    OrderScript script;
    const json::Value* format = root.find("formato");
    if (format == nullptr || format->as_int() != std::optional<std::int64_t>(1)) {
        script.error = "\"formato\" must be 1";
        return script;
    }
    const json::Value* list = root.find("ordenes");
    if (list == nullptr || !list->is_array()) {
        script.error = "\"ordenes\" must be an array";
        return script;
    }
    constexpr std::int64_t kMaxDay = std::int64_t{1} << 40;  // Far beyond any game; avoids overflow.
    for (std::size_t i = 0; i < list->items().size(); ++i) {
        const json::Value& item = list->items()[i];
        const std::string where = "order " + std::to_string(i) + ": ";
        const json::Value* day = item.find("dia");
        const json::Value* kind = item.find("tipo");
        const std::optional<std::int64_t> day_value = day != nullptr ? day->as_int() : std::nullopt;
        const std::optional<std::int64_t> kind_value = kind != nullptr ? kind->as_int() : std::nullopt;
        if (!day_value || *day_value < 1 || *day_value > kMaxDay) {
            script.error = where + "\"dia\" must be an integer from 1";
            return script;
        }
        if (!kind_value || *kind_value <= 0 || *kind_value > std::numeric_limits<std::uint32_t>::max()) {
            script.error = where + "\"tipo\" must be a positive 32-bit integer";
            return script;
        }
        OrderRequest request;
        request.day = *day_value;
        request.kind = static_cast<std::uint32_t>(*kind_value);
        if (const json::Value* target = item.find("sujeto")) {
            const std::optional<std::int64_t> value = target->as_int();
            if (!value || *value < 0 || *value > std::numeric_limits<std::uint32_t>::max()) {
                script.error = where + "\"sujeto\" must be a 32-bit id";
                return script;
            }
            request.target = static_cast<std::uint32_t>(*value);
        }
        if (const json::Value* params = item.find("parametros")) {
            if (!params->is_array() || params->items().size() > kOrderParams) {
                script.error = where + "\"parametros\" must be an array of up to " + std::to_string(kOrderParams) +
                               " integers";
                return script;
            }
            for (std::size_t k = 0; k < params->items().size(); ++k) {
                const std::optional<std::int64_t> value = params->items()[k].as_int();
                if (!value) {
                    script.error = where + "\"parametros\" must be integers";
                    return script;
                }
                request.params[k] = *value;
            }
        }
        script.orders.push_back(request);
    }
    return script;
}

}  // namespace

OrderScript parse_order_script(std::string_view text) {
    const json::ParseResult parsed = json::parse(text);
    if (!parsed) {
        OrderScript script;
        script.error = std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                       parsed.error.message;
        return script;
    }
    return script_from_json(*parsed.value);
}

OrderScript load_order_script(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    OrderScript script;
    if (!parsed) {
        script.error = path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                       ": " + parsed.error.message;
        return script;
    }
    script = script_from_json(*parsed.value);
    if (!script) script.error = path + ": " + script.error;
    return script;
}

}  // namespace galsim
