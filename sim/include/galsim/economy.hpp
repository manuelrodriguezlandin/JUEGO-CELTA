#pragma once

// Economic parameters of an Iron Age II castro, loaded from data/economia.json.
//
// Data only: energy needs, the share of cereal and acorns in the diet, harvests,
// yields, storage losses and herd sizes, each with a plausible range. How food
// is produced, stored and eaten is decided in H1.1/H1.5.

#include <optional>
#include <string>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"

namespace galsim {

// A value with its plausible range (min <= value <= max). Without a range in the
// data, min and max equal the value.
struct RangedValue {
    Fixed value;
    Fixed min;
    Fixed max;
};

struct EconomyParams {
    RangedValue energy_per_person_day;        // kcal, whole-population average.
    RangedValue cereal_energy_share;          // 0..1, millet included.
    RangedValue acorn_energy_share;           // 0..1.
    RangedValue grain_eaten_per_person_year;  // kg of clean grain.
    RangedValue gross_harvest_per_person_year;  // kg, with hulls, seed and losses.
    RangedValue yield_per_seed;               // Grains reaped per grain sown.
    RangedValue yield_per_hectare;            // kg/ha.
    RangedValue sown_area_per_person;         // ha.
    RangedValue storage_loss_per_year;        // 0..1.
    RangedValue cattle_per_household;         // Head.
    RangedValue sheep_goats_per_household;    // Head.
    RangedValue pigs_per_household;           // Head.
};

struct EconomyLoadResult {
    std::optional<EconomyParams> params;  // Set on success.
    std::string error;                    // Human-readable reason on failure.
    explicit operator bool() const noexcept { return params.has_value(); }
};

// Builds the parameters from a parsed data document ({"esquema": "economia"}).
// Mirrors tools/validar_datos.py: every known parameter exactly once, no unknown
// ones, non-negative numbers with min <= value <= max, shares at most 1.
EconomyLoadResult economy_from_json(const json::Value& document);

// Reads and parses data/economia.json (or any file with the same schema).
EconomyLoadResult load_economy(const std::string& path);

}  // namespace galsim
