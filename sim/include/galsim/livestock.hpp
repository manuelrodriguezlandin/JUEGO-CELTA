#pragma once

// Life history of each livestock species, loaded from data/ganado_ciclo.json.
//
// Data only: gestation, age at first birth, births per female and year, young
// per birth, weaning, end of breeding, maximum age and natural mortality, each
// with its plausible range. Almost everything is reconstruction from Roman
// agronomists and modern traditional husbandry. How herds are simulated
// (individuals or age classes, forage, culling) is decided in H1.5.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/economy.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"

namespace galsim {

struct LifeHistory {
    std::string species;                  // Species id in data/ganado.json.
    // Required for every species that has a life history.
    RangedValue gestation_days;
    RangedValue first_birth_age_years;
    RangedValue births_per_female_year;   // Births per breeding female and year.
    RangedValue young_per_birth;          // For pigs: piglets weaned, suckling deaths already out.
    RangedValue breeding_end_age_years;
    // Missing where the sources give nothing yet.
    std::optional<RangedValue> weaning_months;
    std::optional<RangedValue> max_age_years;
    std::optional<RangedValue> first_year_mortality;  // 0..1.
    std::optional<RangedValue> adult_mortality_year;  // 0..1 a year, natural (no slaughter).
};

class LifeHistoryTable {
public:
    LifeHistoryTable() = default;
    explicit LifeHistoryTable(std::vector<LifeHistory> entries);

    // In the order of the species in data/ganado.json; species without data
    // (e.g. the dog) are absent.
    const std::vector<LifeHistory>& entries() const noexcept { return entries_; }
    const LifeHistory* find(std::string_view species) const noexcept;

private:
    std::vector<LifeHistory> entries_;
};

struct LifeHistoryLoadResult {
    std::optional<LifeHistoryTable> table;  // Set on success.
    std::string error;                      // Human-readable reason on failure.
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Builds the table from a parsed document ({"esquema": "ciclo_ganado"}) whose
// species must exist in `farming`. Mirrors tools/validar_datos.py: one record
// per species and known parameter with id "species.parameter", the parameter's
// unit, non-negative numbers with min <= value <= max, shares at most 1, other
// values above zero, the required parameters of every species present, first
// birth before the end of breeding, the end of breeding no later than the
// maximum age, and no more births a year than gestation allows.
LifeHistoryLoadResult life_history_from_json(const json::Value& document, const FarmingData& farming);

// Reads and parses data/ganado_ciclo.json (or any file with the same schema).
LifeHistoryLoadResult load_life_history(const std::string& path, const FarmingData& farming);

}  // namespace galsim
