#pragma once

// How people would tell the cause of a child's death (P104, ADR 0030; data in
// data/causas_muerte.json, {"esquema": "causa_muerte"}; history in
// docs/historia/04-hierro-castreno/sociedad-y-demografia.md §4.4).
//
// Not a diagnosis and not part of the simulation: the core only knows
// background mortality and death in childbirth. The table turns the age (in
// days) and the season of a child's death into one of a few causes "as they
// would tell it", drawn with equal weights (no data on proportions) from a
// stream of its own keyed by the person, so it changes no other draw and needs
// no state: the same world always tells the same cause.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

struct DeathCause {
    std::string id;
    std::string phrase;  // empty: no cause is said ("frase": null)
};

// The causes a rule adds for deaths at an age (days, inclusive) in its seasons.
struct DeathCauseRule {
    std::string id;
    std::int64_t min_days = 0;
    std::int64_t max_days = 0;
    std::uint8_t season_mask = 0x0F;  // bit static_cast<int>(Season)
    std::vector<std::size_t> causes;  // indexes into DeathCauseTable::causes()
};

class DeathCauseTable {
public:
    DeathCauseTable(std::vector<DeathCause> causes, std::vector<DeathCauseRule> rules, std::size_t unknown);

    const std::vector<DeathCause>& causes() const noexcept { return causes_; }
    const std::vector<DeathCauseRule>& rules() const noexcept { return rules_; }
    const DeathCause* find(std::string_view id) const noexcept;

    // The causes possible at `age_days` in `season`, in file order: the union
    // of every rule that fits, or "desconocida" if none does. Empty when the
    // age is outside the table (older than every rule): then nothing is said.
    std::vector<const DeathCause*> possible(std::int64_t age_days, Season season) const;

    // The cause told for the death of `person` (who must be dead), drawn among
    // the possible ones from the person's own stream (tag "DTHC"). nullptr if
    // the table says nothing at that age. Reads the world, changes nothing.
    const DeathCause* told_cause(const World& world, const Person& person) const;

private:
    std::vector<DeathCause> causes_;
    std::vector<DeathCauseRule> rules_;
    std::size_t unknown_ = 0;
    std::int64_t first_day_ = 0;
    std::int64_t last_day_ = 0;
};

struct DeathCauseLoadResult {
    std::optional<DeathCauseTable> table;
    std::string error;
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Mirrors tools/validar_datos.py: unique ids; causes with a non-empty "frase"
// or null; a cause "desconocida" with a phrase; rules with 0 <= minimum <=
// maximum days (at most 150 years), known seasons without repeats, and one or
// more known causes, none repeated.
DeathCauseLoadResult death_causes_from_json(const json::Value& document);

// Reads `path` (normally data_dir + "/causas_muerte.json").
DeathCauseLoadResult load_death_causes(const std::string& path);

}  // namespace galsim
