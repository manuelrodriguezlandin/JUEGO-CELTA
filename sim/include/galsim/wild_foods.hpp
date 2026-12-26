#pragma once

// Wild foods that a castro gathers (data/silvestres.json): nuts, fruits, greens,
// mushrooms and honey, with the months they can be gathered and whether remains
// have been found in castros.
//
// Data only: how gathering is simulated (work, yields, knowledge, risks) is
// decided in H1.5; nothing here acts on the world yet.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/sites.hpp"

namespace galsim {

enum class WildFoodKind : std::uint8_t { Nut, Fruit, Greens, Mushroom, Honey };

struct WildFood {
    std::string id;                   // e.g. "bellota".
    std::string name;                 // Spanish display name.
    std::string scientific;           // May be empty for groups (greens, mushrooms, honey).
    WildFoodKind kind = WildFoodKind::Fruit;
    std::uint16_t month_mask = 0;     // Bit m set = can be gathered in month m (0 = January).
    bool remains_in_castros = false;  // False: in the game as a reconstruction (ADR 0009).
    std::optional<Fixed> kcal_per_100g;  // Only where a source gives it.
    std::optional<Certainty> kcal_certainty;  // "certeza_kcal": when it differs from the record's.
    std::vector<std::string> epochs;  // Epoch ids (data/epocas.json).

    bool in_season(std::int32_t month) const noexcept {
        return month >= 0 && month < 12 && ((month_mask >> month) & 1U) != 0;
    }
};

class WildFoodTable {
public:
    WildFoodTable() = default;
    explicit WildFoodTable(std::vector<WildFood> foods);

    const std::vector<WildFood>& all() const noexcept { return foods_; }
    const WildFood* find(std::string_view id) const noexcept;
    // Foods that can be gathered in `month` (0 = January) and `epoch_id`, in file order.
    std::vector<const WildFood*> in_season(std::int32_t month, std::string_view epoch_id) const;

private:
    std::vector<WildFood> foods_;
};

struct WildFoodLoadResult {
    std::optional<WildFoodTable> table;  // Set on success.
    std::string error;                   // Human-readable reason on failure.
    explicit operator bool() const noexcept { return table.has_value(); }
};

// Builds the table from a parsed {"esquema": "alimento_silvestre"} document.
// Mirrors the structural rules of tools/validar_datos.py that the core relies
// on: unique ids, names, known kinds, months 1-12 without repeats, a boolean
// "restos_en_castros", a positive "kcal_100g" when present (with an optional
// "certeza_kcal") and an epoch list.
WildFoodLoadResult wild_foods_from_json(const json::Value& document);

// Reads silvestres.json from `data_dir`.
WildFoodLoadResult load_wild_foods(const std::string& data_dir);

}  // namespace galsim
