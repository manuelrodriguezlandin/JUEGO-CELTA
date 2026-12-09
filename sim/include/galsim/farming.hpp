#pragma once

// Crops, livestock and the seasonal work calendar, loaded from data/cultivos.json,
// data/ganado.json and data/calendario.json.
//
// Data only: what was grown and raised in the Iron Age north-west and when each
// task falls in the year. How work, food and storage are simulated is decided in
// H1.1/H1.5; nothing here acts on the world yet.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/json.hpp"

namespace galsim {

// When a cereal is sown: in autumn and reaped in summer (Winter), in spring
// (Spring), or either (Both).
enum class CropCycle : std::uint8_t { Winter, Spring, Both };

struct Crop {
    std::string id;                   // e.g. "espelta".
    std::string name;                 // Spanish display name.
    std::string scientific;           // e.g. "Triticum spelta".
    CropCycle cycle = CropCycle::Winter;
    std::vector<std::string> epochs;  // Epoch ids (data/epocas.json) where attested.
};

struct Species {
    std::string id;                   // e.g. "vacuno".
    std::string name;
    std::string scientific;
    std::vector<std::string> uses;    // Main products and services, e.g. "traccion".
    std::vector<std::string> epochs;
};

enum class TaskScope : std::uint8_t { Field, Livestock, Woodland, Coast, Home };
// Where a task can happen: anywhere, or only on the coast / inland.
enum class TaskZone : std::uint8_t { Any, Coast, Inland };

struct SeasonalTask {
    std::string id;
    std::string name;
    std::uint16_t month_mask = 0;     // Bit m set = active in month m (0 = January, as month_of()).
    TaskScope scope = TaskScope::Field;
    TaskZone zone = TaskZone::Any;
    std::vector<std::string> crops;   // Crop ids the task works on (may be empty).
    std::vector<std::string> species; // Species ids the task works on (may be empty).

    bool active_in(std::int32_t month) const noexcept {
        return month >= 0 && month < 12 && ((month_mask >> month) & 1U) != 0;
    }
};

class FarmingData {
public:
    FarmingData() = default;
    FarmingData(std::vector<Crop> crops, std::vector<Species> species, std::vector<SeasonalTask> calendar);

    const std::vector<Crop>& crops() const noexcept { return crops_; }
    const std::vector<Species>& species() const noexcept { return species_; }
    const std::vector<SeasonalTask>& calendar() const noexcept { return calendar_; }

    const Crop* find_crop(std::string_view id) const noexcept;
    const Species* find_species(std::string_view id) const noexcept;
    const SeasonalTask* find_task(std::string_view id) const noexcept;
    // Tasks active in `month` (0 = January), in file order.
    std::vector<const SeasonalTask*> tasks_in(std::int32_t month) const;

private:
    std::vector<Crop> crops_;
    std::vector<Species> species_;
    std::vector<SeasonalTask> calendar_;
};

struct FarmingLoadResult {
    std::optional<FarmingData> data;  // Set on success.
    std::string error;                // Human-readable reason on failure.
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from the three parsed documents ({"esquema": "cultivo"},
// {"esquema": "especie"} and {"esquema": "tarea_estacional"}). Mirrors the
// structural rules of tools/validar_datos.py that the core relies on: unique ids,
// names, known cycles, scopes and zones, months 1-12 without repeats, every month
// covered by some task, and task references to crops and species that exist.
FarmingLoadResult farming_from_json(const json::Value& crops, const json::Value& species,
                                    const json::Value& calendar);

// Reads cultivos.json, ganado.json and calendario.json from `data_dir`.
FarmingLoadResult load_farming(const std::string& data_dir);

}  // namespace galsim
