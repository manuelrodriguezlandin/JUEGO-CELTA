#pragma once

// Registry of the settlements of the world (castros, hamlets...).
//
// Like the people registry, it only holds facts that no design decision changes:
// a settlement's name, the day it was founded and the settlement its founders
// came from. Where each person lives is Person::home (people.hpp). Land, houses,
// stores and relations between settlements are separate systems built on top.
//
// Guarantees (same as People):
//  - ids are dense and never reused: id N is the N-th settlement registered
//    (id 0 means "no settlement"); iteration order is the id order;
//  - abandoned settlements stay in the registry (history, biographies);
//  - every record is checked on insertion and on load.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/serialization.hpp"

namespace galsim {

using SettlementId = std::uint32_t;
inline constexpr SettlementId kNoSettlement = 0;

struct Settlement {
    SettlementId id = kNoSettlement;
    std::string name;          // UTF-8, as shown to the player
    std::int64_t founded_day;  // world day index; negative = before the start
    SettlementId parent = kNoSettlement;  // where the founders came from (0: unknown)

    friend bool operator==(const Settlement&, const Settlement&) = default;
};

class Settlements {
public:
    static constexpr std::size_t kMaxNameBytes = 64;
    static constexpr std::size_t kMaxSettlements = 65535;

    // Registers a settlement and returns its id, or kNoSettlement if the record
    // would be impossible: empty or overlong name, unknown parent, a parent
    // founded after the new settlement, or the registry full.
    SettlementId add(std::string_view name, std::int64_t founded_day, SettlementId parent = kNoSettlement);

    const Settlement* find(SettlementId id) const noexcept;
    std::span<const Settlement> all() const noexcept { return settlements_; }
    std::size_t size() const noexcept { return settlements_.size(); }
    bool contains(SettlementId id) const noexcept { return id != kNoSettlement && id <= settlements_.size(); }

    std::uint64_t hash() const noexcept;
    void save(Writer& out) const;
    // Validates every record as add() would. On failure returns false and leaves
    // this registry unchanged.
    bool load(Reader& in);

private:
    std::vector<Settlement> settlements_;  // settlements_[id - 1]
};

}  // namespace galsim
