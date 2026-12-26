#include "galsim/world.hpp"

#include <limits>
#include <string>
#include <utility>

#include "galsim/event_kinds.hpp"

namespace galsim {

World::World(const WorldConfig& config) : config_(config) {}

World::~World() = default;

System* World::add_system(std::unique_ptr<System> system) {
    systems_.push_back(std::move(system));
    return systems_.back().get();
}

void World::step_days(std::int64_t days) {
    for (std::int64_t i = 0; i < days; ++i) {
        ++days_elapsed_;
        if (observer_ != nullptr) {
            observer_->before(systems_.size());
            if (orders_.pending_count() > 0) apply_due_orders();
            for (auto& system : systems_) system->on_dawn(*this);
            observer_->after(systems_.size());
            for (std::size_t s = 0; s < systems_.size(); ++s) {
                observer_->before(s);
                systems_[s]->on_day(*this);
                observer_->after(s);
            }
            continue;
        }
        if (orders_.pending_count() > 0) apply_due_orders();
        for (auto& system : systems_) system->on_dawn(*this);
        for (auto& system : systems_) {
            system->on_day(*this);
        }
    }
}

std::string_view World::system_name(std::size_t index) const noexcept {
    if (index < systems_.size()) return systems_[index]->name();
    return index == systems_.size() ? std::string_view("orders") : std::string_view();
}

void World::apply_due_orders() {
    for (OrderId id = orders_.take_next_due(days_elapsed_); id != kNoOrder;
         id = orders_.take_next_due(days_elapsed_)) {
        // A copy: a system may submit orders (for later days) while applying it.
        const Order order = *orders_.find(id);
        OrderResult result;
        std::uint32_t vetoed = order_reason::kNone;
        for (const auto& system : systems_) {
            vetoed = system->veto(*this, order);
            if (vetoed != order_reason::kNone) break;
        }
        if (vetoed != order_reason::kNone) {
            result = OrderResult::rejected(vetoed);
        } else if (order.kind == order_kind::kMarker) {
            result = OrderResult::applied();
        } else {
            for (auto& system : systems_) {
                result = system->on_order(*this, order);
                if (result.handling != OrderResult::Handling::kNotMine) break;
            }
        }
        if (result.handling == OrderResult::Handling::kApplied) {
            orders_.resolve(id, OrderStatus::kApplied, order_reason::kNone);
            record_event(event_kind::kOrderApplied, id, order.target, order.kind);
        } else {
            // Nobody claimed it: a kind of the design whose system is still to
            // be built, or a kind nobody knows (ADR 0027).
            const std::uint32_t unclaimed =
                order_kind::is_designed(order.kind) ? order_reason::kNoSystemYet : order_reason::kUnknownKind;
            const std::uint32_t reason = result.handling == OrderResult::Handling::kNotMine ? unclaimed
                                         : result.reason == order_reason::kNone            ? order_reason::kNotPossible
                                                                                           : result.reason;
            orders_.resolve(id, OrderStatus::kRejected, reason);
            record_event(event_kind::kOrderRejected, id, order.target, event_kind::order_value(order.kind, reason));
        }
    }
}

OrderId World::submit_order(const OrderRequest& request) { return orders_.submit(request, days_elapsed_); }

OrderId World::submit_test_order(const OrderRequest& request) {
    return orders_.submit(request, days_elapsed_, true);
}

bool World::cancel_order(OrderId id) {
    const Order* order = orders_.find(id);
    if (order == nullptr) return false;
    const std::uint32_t target = order->target;
    const std::uint32_t kind = order->kind;
    if (!orders_.cancel(id)) return false;
    record_event(event_kind::kOrderCancelled, id, target, kind);
    return true;
}

void World::record_event(std::uint32_t kind, std::uint32_t subject, std::uint32_t object,
                         std::int64_t value) {
    // Days never go backwards inside a running world, so this cannot be rejected.
    (void)events_.record(Event{days_elapsed_, value, kind, subject, object});
}

SettlementId World::add_settlement(std::string_view name, std::int64_t founded_day, SettlementId parent) {
    if (founded_day > days_elapsed_) return kNoSettlement;
    return settlements_.add(name, founded_day, parent);
}

SettlementId World::found_settlement(std::string_view name, SettlementId parent) {
    const SettlementId id = settlements_.add(name, days_elapsed_, parent);
    if (id != kNoSettlement) record_event(event_kind::kSettlementFounded, id, parent);
    return id;
}

PersonId World::add_founder(std::int64_t birth_day, Sex sex, PersonId mother, PersonId father,
                            SettlementId home) {
    if (birth_day > days_elapsed_) return kNobody;
    if (home != kNoSettlement && !settlements_.contains(home)) return kNobody;
    return people_.add(birth_day, sex, mother, father, home);
}

PersonId World::record_birth(Sex sex, PersonId mother, PersonId father) {
    const Person* m = people_.find(mother);
    const SettlementId home = m != nullptr ? m->home : kNoSettlement;
    const PersonId child = people_.add(days_elapsed_, sex, mother, father, home);
    if (child != kNobody) record_event(event_kind::kBirth, child, mother, father);
    return child;
}

bool World::move_person(PersonId person, SettlementId to, std::uint32_t reason) {
    const Person* p = people_.find(person);
    if (p == nullptr || p->is_dead() || !settlements_.contains(to) || p->home == to) return false;
    const SettlementId from = p->home;
    if (!people_.move(person, to)) return false;
    record_event(event_kind::kMove, person, to, event_kind::move_value(from, reason));
    return true;
}

bool World::leave_world(PersonId person, std::uint32_t reason) {
    const Person* p = people_.find(person);
    if (p == nullptr || p->is_dead() || p->home == kNoSettlement) return false;
    const SettlementId from = p->home;
    if (!people_.move(person, kNoSettlement)) return false;
    record_event(event_kind::kMove, person, kNoSettlement, event_kind::move_value(from, reason));
    return true;
}

bool World::record_death(PersonId person, std::int64_t cause) {
    if (!people_.kill(person, days_elapsed_)) return false;
    record_event(event_kind::kDeath, person, kNobody, cause);
    return true;
}

std::uint64_t World::state_hash() const noexcept {
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, config_.seed);
    h = hash_mix(h, static_cast<std::uint64_t>(config_.start_year));
    h = hash_mix(h, static_cast<std::uint64_t>(days_elapsed_));
    h = hash_mix(h, events_.hash());
    h = hash_mix(h, settlements_.hash());
    h = hash_mix(h, people_.hash());
    // Only worlds that ever received an order mix the queue in, so games
    // without orders keep their hashes (and the golden tests) unchanged.
    if (!orders_.empty()) h = hash_mix(h, orders_.hash());
    for (const auto& system : systems_) {
        if (system->has_state()) h = hash_mix(h, system->state_hash());
    }
    return h;
}

std::vector<std::byte> World::save() const {
    Writer out;
    out.u32(kSaveMagic);
    out.u32(kSaveFormatVersion);
    out.u64(config_.seed);
    out.i32(config_.start_year);
    out.i64(days_elapsed_);
    events_.save(out);
    settlements_.save(out);
    people_.save(out);
    orders_.save(out);
    out.u32(static_cast<std::uint32_t>(systems_.size()));
    for (const auto& system : systems_) {
        Writer blob;
        system->save(blob);
        out.str(system->name());
        out.u64(blob.bytes().size());
        out.raw(blob.bytes());
    }
    return out.take();
}

bool World::load(std::span<const std::byte> data) {
    const std::vector<std::byte> backup = save();
    if (load_unchecked(data)) {
        return true;
    }
    // Restoring our own save cannot fail; the result is ignored on purpose.
    (void)load_unchecked(backup);
    return false;
}

bool World::load_unchecked(std::span<const std::byte> data) {
    Reader in(data);
    if (in.u32() != kSaveMagic) {
        return false;
    }
    const std::uint32_t version = in.u32();
    if (version < kOldestSaveFormatVersion || version > kSaveFormatVersion) {
        return false;
    }
    WorldConfig config;
    config.seed = in.u64();
    config.start_year = in.i32();
    const std::int64_t days = in.i64();
    EventLog events;
    if (!in.ok() || days < 0 || days > kMaxDaysElapsed) {
        return false;
    }
    const std::int64_t last_year = std::int64_t{config.start_year} + days / kDaysPerYear;
    if (last_year > std::numeric_limits<std::int32_t>::max()) {
        return false;
    }
    if (!events.load(in, days)) {
        return false;
    }
    Settlements settlements;
    if (!settlements.load(in)) {
        return false;
    }
    for (const Settlement& settlement : settlements.all()) {
        if (settlement.founded_day > days) {
            return false;
        }
    }
    People people;
    if (!people.load(in)) {
        return false;
    }
    for (const Person& person : people.all()) {
        if (person.birth_day > days || (person.is_dead() && person.death_day > days)) {
            return false;
        }
        if (person.home != kNoSettlement && !settlements.contains(person.home)) {
            return false;
        }
    }
    OrderQueue orders;
    if (version >= 6 && !orders.load(in, days)) {
        return false;
    }
    // A save may lack systems registered last that have no state here (an
    // add-on that was off or did not exist yet, ADR 0026): they stay as they are.
    const std::uint32_t count = in.u32();
    if (!in.ok() || count > systems_.size()) {
        return false;
    }
    for (std::size_t i = count; i < systems_.size(); ++i) {
        if (systems_[i]->has_state()) {
            return false;
        }
    }
    // Validate the layout before touching any system.
    std::vector<std::span<const std::byte>> blobs;
    blobs.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& system = systems_[i];
        const std::string name = in.str();
        const std::uint64_t size = in.u64();
        if (!in.ok() || name != system->name() || size > in.remaining()) {
            return false;
        }
        blobs.push_back(in.raw(static_cast<std::size_t>(size)));
    }
    if (!in.ok() || !in.at_end()) {
        return false;
    }
    config_ = config;
    days_elapsed_ = days;
    events_ = std::move(events);
    settlements_ = std::move(settlements);
    people_ = std::move(people);
    orders_ = std::move(orders);
    for (std::size_t i = 0; i < count; ++i) {
        Reader blob(blobs[i]);
        if (!systems_[i]->load(blob) || !blob.ok() || !blob.at_end()) {
            return false;
        }
    }
    for (const auto& system : systems_) system->after_load(*this);
    return true;
}

}  // namespace galsim
