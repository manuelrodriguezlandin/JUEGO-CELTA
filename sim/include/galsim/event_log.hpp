#pragma once

// Chronological record of everything notable that happens in the world
// (births, deaths, unions, quarrels, harvests...).
//
// It serves three purposes:
//  - traceability: every outcome (a conflict, a death) can be explained by
//    reading the events that led to it;
//  - reports and biographies for the director and, later, the in-game codex;
//  - determinism: the log is part of the world hash, so two runs that diverge
//    in what happened (not only in the final numbers) are detected.
//
// Events are small fixed-size records. Their meaning is given by `kind`
// (allocated centrally in event_kinds.hpp to avoid collisions between systems)
// and by the kind-specific `value`.

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "galsim/serialization.hpp"

namespace galsim {

struct Event {
    std::int64_t day = 0;        // World::days_elapsed() when it happened.
    std::int64_t value = 0;      // Kind-specific payload (amount, Fixed raw, id...).
    std::uint32_t kind = 0;      // See event_kinds.hpp.
    std::uint32_t subject = 0;   // Main entity involved (0 = none).
    std::uint32_t object = 0;    // Secondary entity involved (0 = none).

    friend bool operator==(const Event&, const Event&) = default;
};

class EventLog {
public:
    // Appends an event. Days must not go backwards; an event dated before the
    // last recorded one is rejected (returns false) so the log stays sorted.
    bool record(const Event& event);

    std::span<const Event> events() const noexcept { return events_; }
    std::size_t size() const noexcept { return events_.size(); }
    bool empty() const noexcept { return events_.empty(); }

    // Events whose day lies in [first_day, last_day] (binary search).
    std::span<const Event> between(std::int64_t first_day, std::int64_t last_day) const noexcept;

    // Events in which `entity` is the subject or the object, in order.
    std::vector<Event> about(std::uint32_t entity) const;

    // Running hash of every recorded event, in order.
    std::uint64_t hash() const noexcept { return hash_; }

    void save(Writer& out) const;
    // Rejects malformed input or events after `max_day`; on failure the log is
    // left unchanged.
    bool load(Reader& in, std::int64_t max_day);

private:
    static std::uint64_t mix(std::uint64_t h, const Event& event) noexcept;

    std::vector<Event> events_;
    std::uint64_t hash_ = kEmptyHash;

    static constexpr std::uint64_t kEmptyHash = 0x6A09E667F3BCC908ULL;
};

}  // namespace galsim
