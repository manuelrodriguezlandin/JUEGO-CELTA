#pragma once

// Historical epochs of north-west Iberia, loaded from data/epocas.json.
//
// Epochs are a coarse frame for the event director, the start-year choice and
// reports. Their boundaries are approximate and may overlap on purpose (castros
// form during the Late Bronze Age, so it overlaps Iron Age I): a year can belong
// to more than one epoch. Years use astronomical numbering (from_bce()).

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/json.hpp"

namespace galsim {

struct Epoch {
    std::string id;           // Stable identifier, e.g. "hierro_ii".
    std::string name;         // Display name in Spanish.
    std::int32_t first_year;  // Inclusive, astronomical numbering.
    std::int32_t last_year;   // Inclusive, astronomical numbering.

    bool contains(std::int32_t year) const noexcept { return year >= first_year && year <= last_year; }
};

class EpochTable {
public:
    EpochTable() = default;
    explicit EpochTable(std::vector<Epoch> epochs) : epochs_(std::move(epochs)) {}

    const std::vector<Epoch>& all() const noexcept { return epochs_; }
    const Epoch* find(std::string_view id) const noexcept;
    // Epochs that contain `year`, in file order (oldest first).
    std::vector<const Epoch*> at_year(std::int32_t year) const;

private:
    std::vector<Epoch> epochs_;
};

struct EpochLoadResult {
    std::optional<EpochTable> table;  // Set on success.
    std::string error;                // Human-readable reason on failure.
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Builds the table from a parsed data document ({"esquema": "epoca", ...}).
// Checks the same structural rules as tools/validar_datos.py that the core relies
// on: unique ids, a name, integer years with first < last, sorted by first year.
EpochLoadResult epochs_from_json(const json::Value& document);

// Reads and parses data/epocas.json (or any file with the same schema).
EpochLoadResult load_epochs(const std::string& path);

}  // namespace galsim
