#pragma once

// Registry of every person who has lived in the simulated world.
//
// This is the technical base of the population, deliberately limited to vital
// facts that no design decision changes: when someone was born, their sex, their
// parents and, eventually, when they died. Needs, personality, skills and the
// rules of the life cycle are separate systems built on top (Phase 1, H1.1+).
//
// Guarantees:
//  - ids are dense and never reused: id N is the N-th person ever registered
//    (id 0 means "nobody"). Lookup is O(1) and iteration order is the id order,
//    so nothing depends on pointers or hash-table order;
//  - the dead stay in the registry, so genealogies and biographies can be built;
//  - every record is checked on insertion and on load (no parent younger than a
//    child, no death before birth...), so impossible states cannot be created.
//
// Days are world day indices (World::days_elapsed()); founders of the initial
// population are born before the simulation starts, i.e. on negative days.
//
// Each person also has a home settlement (0 = none, e.g. in tests). The registry
// stores it but cannot check it: World validates it against its settlements.
// The dead keep the home where they died.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "galsim/serialization.hpp"
#include "galsim/settlements.hpp"

namespace galsim {

using PersonId = std::uint32_t;
inline constexpr PersonId kNobody = 0;

enum class Sex : std::uint8_t { Female = 0, Male = 1 };

struct Person {
    static constexpr std::int64_t kAlive = std::numeric_limits<std::int64_t>::max();

    PersonId id = kNobody;
    Sex sex = Sex::Female;
    std::int64_t birth_day = 0;
    std::int64_t death_day = kAlive;
    PersonId mother = kNobody;
    PersonId father = kNobody;
    SettlementId home = kNoSettlement;

    bool alive_on(std::int64_t day) const noexcept { return day >= birth_day && day < death_day; }
    bool is_dead() const noexcept { return death_day != kAlive; }

    friend bool operator==(const Person&, const Person&) = default;
};

class People {
public:
    // A father may die before the birth (pregnancy lasts about nine months).
    static constexpr std::int64_t kMaxPosthumousDays = 300;

    // Registers a person and returns the new id, or kNobody if the record would
    // be impossible: unknown parent, mother not female or father not male, a
    // parent not yet born at the child's birth, the mother dead before it, the
    // father dead more than kMaxPosthumousDays before it, or the same person as
    // both parents. Parents are optional (founders, unknown fathers).
    PersonId add(std::int64_t birth_day, Sex sex, PersonId mother = kNobody, PersonId father = kNobody,
                 SettlementId home = kNoSettlement);

    // Changes the home of a living person. Returns false for an unknown or dead
    // person.
    bool move(PersonId id, SettlementId home);

    // Records a death on `day`. Returns false (and changes nothing) for an
    // unknown or already dead person, a day before their birth, a mother dying
    // before one of her children is born or a father dying more than
    // kMaxPosthumousDays before it.
    bool kill(PersonId id, std::int64_t day);

    const Person* find(PersonId id) const noexcept;
    std::span<const Person> all() const noexcept { return people_; }
    std::size_t size() const noexcept { return people_.size(); }

    // Living people, in id order.
    std::span<const PersonId> living() const noexcept { return living_; }

    // Children of `id` in id order (linear scan; fine for a community).
    std::vector<PersonId> children_of(PersonId id) const;

    // Completed years of age on `day` (negative before birth). Uses 365-day
    // years, like the simulation calendar.
    static std::int64_t age_years(const Person& person, std::int64_t day) noexcept;

    // Summary of every record, computed from the records themselves (births in
    // id order, each with its death day), so a loaded registry hashes exactly
    // like the one that was saved. O(size()).
    std::uint64_t hash() const noexcept;

    void save(Writer& out) const;
    // Validates every record as add()/kill() would. On failure returns false
    // and leaves this registry unchanged.
    bool load(Reader& in);

private:
    bool valid_parents(std::int64_t birth_day, PersonId mother, PersonId father) const noexcept;
    bool can_die_on(const Person& person, std::int64_t day) const noexcept;
    void mark_dead(Person& person, std::int64_t day);

    std::vector<Person> people_;    // people_[id - 1]
    std::vector<PersonId> living_;  // sorted ascending
    // Latest birth day of any record: a death on or after it cannot precede the
    // birth of a child, so kill() skips the scan of the children (ADR 0029).
    std::int64_t latest_birth_ = std::numeric_limits<std::int64_t>::min();

    static constexpr std::uint64_t kEmptyHash = 0xBB67AE8584CAA73BULL;
};

}  // namespace galsim
