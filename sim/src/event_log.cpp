#include "galsim/event_log.hpp"

#include <algorithm>
#include <utility>

#include "galsim/world.hpp"

namespace galsim {

std::uint64_t EventLog::mix(std::uint64_t h, const Event& event) noexcept {
    h = hash_mix(h, static_cast<std::uint64_t>(event.day));
    h = hash_mix(h, event.kind);
    h = hash_mix(h, event.subject);
    h = hash_mix(h, event.object);
    return hash_mix(h, static_cast<std::uint64_t>(event.value));
}

bool EventLog::record(const Event& event) {
    if (!events_.empty() && event.day < events_.back().day) {
        return false;
    }
    events_.push_back(event);
    hash_ = mix(hash_, event);
    return true;
}

std::span<const Event> EventLog::between(std::int64_t first_day,
                                         std::int64_t last_day) const noexcept {
    if (first_day > last_day) {
        return {};
    }
    const auto lo = std::lower_bound(events_.begin(), events_.end(), first_day,
                                     [](const Event& e, std::int64_t day) { return e.day < day; });
    const auto hi = std::upper_bound(lo, events_.end(), last_day,
                                     [](std::int64_t day, const Event& e) { return day < e.day; });
    return {lo, hi};
}

std::vector<Event> EventLog::about(std::uint32_t entity) const {
    std::vector<Event> out;
    for (const Event& e : events_) {
        if (e.subject == entity || e.object == entity) {
            out.push_back(e);
        }
    }
    return out;
}

void EventLog::save(Writer& out) const {
    out.u64(events_.size());
    for (const Event& e : events_) {
        out.i64(e.day);
        out.i64(e.value);
        out.u32(e.kind);
        out.u32(e.subject);
        out.u32(e.object);
    }
}

bool EventLog::load(Reader& in, std::int64_t max_day) {
    constexpr std::uint64_t kBytesPerEvent = 8 + 8 + 4 + 4 + 4;
    const std::uint64_t count = in.u64();
    if (!in.ok() || count > in.remaining() / kBytesPerEvent) {
        return false;
    }
    EventLog loaded;
    loaded.events_.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t i = 0; i < count; ++i) {
        Event e;
        e.day = in.i64();
        e.value = in.i64();
        e.kind = in.u32();
        e.subject = in.u32();
        e.object = in.u32();
        if (!in.ok() || e.day < 0 || e.day > max_day || !loaded.record(e)) {
            return false;
        }
    }
    *this = std::move(loaded);
    return true;
}

}  // namespace galsim
