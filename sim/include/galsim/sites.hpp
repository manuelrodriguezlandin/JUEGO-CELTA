#pragma once

// Documented archaeological sites (data/yacimientos.json): castros with their
// position, altitude, size and dated occupation phases, each with its certainty.
//
// Data only: the map and the simplified neighbours (ADR 0008) will place
// settlements from it; nothing here acts on the world yet.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/json.hpp"

namespace galsim {

// The certainty labels of data/README.md.
enum class Certainty : std::uint8_t { Consensus, Debated, Reconstruction, Balance };

// "consenso", "debatido", "reconstruccion" or "equilibrio"; nullopt otherwise.
std::optional<Certainty> certainty_from_text(std::string_view text) noexcept;

// Geodetic datum of the published coordinates. Old 1:25 000 sheets rarely say it.
enum class Datum : std::uint8_t { Etrs89, Ed50, Undeclared };

struct SitePhase {
    std::int32_t from_year = 0;  // Astronomical numbering (from_bce(137) == -136), inclusive.
    std::int32_t to_year = 0;    // Inclusive.
    Certainty certainty = Certainty::Consensus;

    bool contains(std::int32_t year) const noexcept { return year >= from_year && year <= to_year; }
};

struct Site {
    std::string id;                        // e.g. "alto_do_castro".
    std::string name;                      // Display name.
    std::vector<std::string> other_names;  // e.g. "Castro de Laxos".
    std::string municipality;
    std::int32_t utm_x = 0;                // Metres.
    std::int32_t utm_y = 0;                // Metres.
    std::uint8_t utm_zone = 29;            // 29 or 30 (Galicia straddles both).
    Datum datum = Datum::Undeclared;
    std::optional<std::int32_t> altitude_m;
    std::optional<std::array<std::int32_t, 2>> croa_m;  // Long and short axes of the enclosure.
    std::vector<SitePhase> phases;         // Chronological; empty when the site is undated.
    Certainty certainty = Certainty::Consensus;  // Of the site itself (existence and place).

    bool dated() const noexcept { return !phases.empty(); }
    // The first phase that contains `year`, or nullptr (always nullptr for undated sites).
    const SitePhase* phase_at(std::int32_t year) const noexcept;
};

// Straight-line distance in whole metres between two sites in the same UTM zone
// (integer arithmetic, rounded down); nullopt when the zones differ.
std::optional<std::int64_t> distance_m(const Site& a, const Site& b) noexcept;

class SiteTable {
public:
    SiteTable() = default;
    explicit SiteTable(std::vector<Site> sites);

    const std::vector<Site>& all() const noexcept { return sites_; }
    const Site* find(std::string_view id) const noexcept;
    // Dated sites with a phase that contains `year`, in file order.
    std::vector<const Site*> occupied_in(std::int32_t year) const;

private:
    std::vector<Site> sites_;
};

struct SiteLoadResult {
    std::optional<SiteTable> table;  // Set on success.
    std::string error;               // Human-readable reason on failure.
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Builds the table from a parsed {"esquema": "yacimiento"} document. Mirrors the
// structural rules of tools/validar_datos.py that the core relies on: unique ids,
// names and municipality, UTM coordinates in a plausible range with zone 29 or 30
// and a known datum, an optional altitude and enclosure size, and phases with
// "desde" <= "hasta", a known certainty and chronological order.
SiteLoadResult sites_from_json(const json::Value& document);

// Reads yacimientos.json from `data_dir`.
SiteLoadResult load_sites(const std::string& data_dir);

}  // namespace galsim
