#pragma once

// Personal names, loaded from data/nombres.json.
//
// Only attested names (Roman-era Latin inscriptions of the north-west) are listed.
// Using them for Iron Age people is an extrapolation, so every name records the
// epochs it may be used in; for earlier epochs no personal name is known and the
// table offers none. NamingSystem (naming.hpp) gives each simulated person one
// of these names; how names are chosen culturally (after a grandparent, by
// lineage...) waits for the director's design of person identity.

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/random.hpp"

namespace galsim {

struct PersonalName {
    std::string id;                   // Stable identifier, e.g. "reburrus".
    std::string name;                 // Attested Latin form, e.g. "Reburrus".
    Sex sex = Sex::Female;
    std::uint32_t weight = 1;         // Relative frequency (>= 1).
    std::vector<std::string> epochs;  // Epoch ids (data/epocas.json) it may be used in.
    bool reconstructed = false;       // certeza == "reconstruccion": show as such.

    bool usable_in(std::string_view epoch_id) const noexcept;
};

class NameTable {
public:
    NameTable() = default;
    explicit NameTable(std::vector<PersonalName> names) : names_(std::move(names)) {}

    const std::vector<PersonalName>& all() const noexcept { return names_; }
    const PersonalName* find(std::string_view id) const noexcept;
    // Names of `sex` usable in `epoch_id`, in file order.
    std::vector<const PersonalName*> candidates(Sex sex, std::string_view epoch_id) const;
    // Weighted draw among candidates(sex, epoch_id); nullptr when there is none.
    // Consumes exactly one draw from `rng` when there are candidates.
    const PersonalName* pick(Sex sex, std::string_view epoch_id, Rng& rng) const;
    // The same draw leaving out the names in `avoid` (unless that leaves none:
    // then it draws among all candidates). Also consumes exactly one draw.
    const PersonalName* pick(Sex sex, std::string_view epoch_id, Rng& rng,
                             std::span<const PersonalName* const> avoid) const;

private:
    std::vector<PersonalName> names_;
};

struct NameLoadResult {
    std::optional<NameTable> table;  // Set on success.
    std::string error;               // Human-readable reason on failure.
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Builds the table from a parsed data document ({"esquema": "nombre", ...}).
// Mirrors the structural rules of tools/validar_datos.py that the core relies on:
// unique ids, a name, "sexo" hombre | mujer, a positive integer "peso", a
// non-empty "epocas" list and at least one name per sex. Epoch ids are checked
// against data/epocas.json by the validator, not here.
NameLoadResult names_from_json(const json::Value& document);

// Reads and parses data/nombres.json (or any file with the same schema).
NameLoadResult load_names(const std::string& path);

}  // namespace galsim
