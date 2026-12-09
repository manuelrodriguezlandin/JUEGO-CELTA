#include "galsim/economy.hpp"

#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <string_view>
#include <utility>

namespace galsim {

namespace {

EconomyLoadResult fail(std::string message) {
    EconomyLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing or not a string (avoids optional<string_view>,
// which trips GCC -O3 -Wmaybe-uninitialized).
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

struct ParameterSlot {
    std::string_view id;
    RangedValue EconomyParams::*field;
};

constexpr ParameterSlot kParameters[] = {
    {"energia_persona_dia", &EconomyParams::energy_per_person_day},
    {"parte_energia_cereal", &EconomyParams::cereal_energy_share},
    {"parte_energia_bellota", &EconomyParams::acorn_energy_share},
    {"grano_consumido_persona_anio", &EconomyParams::grain_eaten_per_person_year},
    {"cosecha_bruta_persona_anio", &EconomyParams::gross_harvest_per_person_year},
    {"rendimiento_por_semilla", &EconomyParams::yield_per_seed},
    {"rendimiento_por_hectarea", &EconomyParams::yield_per_hectare},
    {"superficie_sembrada_persona", &EconomyParams::sown_area_per_person},
    {"perdidas_almacen_anio", &EconomyParams::storage_loss_per_year},
    {"vacuno_por_unidad_domestica", &EconomyParams::cattle_per_household},
    {"ovicaprinos_por_unidad_domestica", &EconomyParams::sheep_goats_per_household},
    {"cerdos_por_unidad_domestica", &EconomyParams::pigs_per_household},
};

}  // namespace

EconomyLoadResult economy_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "economia") return fail("expected \"esquema\": \"economia\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    EconomyParams params;
    bool seen[std::size(kParameters)] = {};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string id = text_of(record.find("id"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        std::size_t slot = std::size(kParameters);
        for (std::size_t p = 0; p < std::size(kParameters); ++p) {
            if (kParameters[p].id == id) slot = p;
        }
        if (slot == std::size(kParameters)) return fail(where + ": unknown parameter");
        if (seen[slot]) return fail(where + ": repeated parameter");
        seen[slot] = true;

        const std::string unit = text_of(record.find("unidad"));
        if (unit.empty()) return fail(where + ": missing \"unidad\"");
        const json::Value* raw = record.find("valor");
        const std::optional<Fixed> value = raw != nullptr ? raw->as_fixed() : std::nullopt;
        if (!value || *value < Fixed::zero()) return fail(where + ": \"valor\" must be a non-negative number");
        RangedValue ranged{*value, *value, *value};
        for (const auto& [key, target] : {std::pair{"minimo", &ranged.min}, std::pair{"maximo", &ranged.max}}) {
            const json::Value* bound = record.find(key);
            if (bound == nullptr) continue;
            const std::optional<Fixed> parsed = bound->as_fixed();
            if (!parsed || *parsed < Fixed::zero()) return fail(where + ": \"" + key + "\" must be a non-negative number");
            *target = *parsed;
        }
        if (ranged.min > ranged.value || ranged.value > ranged.max) {
            return fail(where + ": needs minimo <= valor <= maximo");
        }
        if (unit == "proporcion" && ranged.max > Fixed::one()) return fail(where + ": a share cannot exceed 1");
        params.*(kParameters[slot].field) = ranged;
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter \"" + std::string(kParameters[p].id) + "\"");
    }

    EconomyLoadResult result;
    result.params = params;
    return result;
}

EconomyLoadResult load_economy(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    EconomyLoadResult result = economy_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
