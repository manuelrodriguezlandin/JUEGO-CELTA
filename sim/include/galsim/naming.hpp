#pragma once

// Gives every person in the registry a personal name from data/nombres.json.
//
// A person is named once, when the system first sees them: founders at setup and
// newborns on the day they are born. The name is drawn among the names of their
// sex usable in the epoch of that day (data/epocas.json; the most recent epoch
// containing the year that offers names), weighted by frequency, from a random
// stream of its own keyed by the person id. Naming therefore never changes the
// draws of any other system. The draw leaves out the names of living brothers and
// sisters and that of the parent of the same sex, alive or dead (only lifted if
// no other name of that sex and epoch is left; ADR 0030) and, while the list
// allows it, those of the living people of the same settlement and sex born less
// than 15 years apart (older namesakes, such as a grandparent, stay possible). In epochs without known names (before the Iron Age)
// people stay unnamed; the design of names for those epochs is still open
// (docs/historia/pueblos-y-onomastica.md §4.5 D, ADR 0008 §9).

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "galsim/epochs.hpp"
#include "galsim/names.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

class NamingSystem final : public System {
public:
    NamingSystem(NameTable names, EpochTable epochs);

    std::string_view name() const noexcept override { return "naming"; }
    void on_day(World& world) override { name_newcomers(world); }

    // Names every registered person the system has not seen yet, in id order.
    void name_newcomers(const World& world);

    // The person's name, or nullptr when they have none (unknown id, not yet
    // seen, or no name known for their epoch).
    const PersonalName* name_of(PersonId id) const noexcept;
    const NameTable& names() const noexcept { return names_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    // Rejects saves made with a different name table (data/nombres.json changed)
    // and any name index outside the table.
    bool load(Reader& in) override;

private:
    std::uint64_t table_fingerprint() const noexcept;

    NameTable names_;
    EpochTable epochs_;
    // assigned_[id - 1]: 0 = no name, otherwise index + 1 into names_.all().
    // Its size is the number of people already seen (ids are dense).
    std::vector<std::uint16_t> assigned_;

    // Derived indexes over the people already named (not saved, not hashed: they
    // are rebuilt from the registry after a load). They keep naming linear in the
    // size of the sibship and the cohort instead of the whole registry (ADR 0029).
    void index_person(const Person& person);
    std::size_t indexed_ = 0;                          // people[0, indexed_) are indexed
    std::vector<std::vector<PersonId>> children_of_;   // [parent id - 1] -> ids, ascending
    struct BirthKey {
        std::int64_t birth_day;
        PersonId id;
    };
    std::vector<BirthKey> by_birth_;                   // sorted by (birth_day, id)
    std::vector<std::uint8_t> mark_;                   // scratch, one per name
};

}  // namespace galsim
