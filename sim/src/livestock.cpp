#include "galsim/livestock.hpp"

#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace galsim {

LifeHistoryTable::LifeHistoryTable(std::vector<LifeHistory> entries) : entries_(std::move(entries)) {}

const LifeHistory* LifeHistoryTable::find(std::string_view species) const noexcept {
    for (const LifeHistory& entry : entries_) {
        if (entry.species == species) return &entry;
    }
    return nullptr;
}

namespace {

LifeHistoryLoadResult fail(std::string message) {
    LifeHistoryLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing or not a string.
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

// Exactly one of `required` and `optional` is set.
struct ParameterSpec {
    std::string_view id;
    std::string_view unit;
    RangedValue LifeHistory::*required;
    std::optional<RangedValue> LifeHistory::*optional;
};

constexpr ParameterSpec kParameters[] = {
    {"gestacion", "dias", &LifeHistory::gestation_days, nullptr},
    {"primer_parto", "anios", &LifeHistory::first_birth_age_years, nullptr},
    {"partos_por_hembra_anio", "partos", &LifeHistory::births_per_female_year, nullptr},
    {"crias_por_parto", "crias", &LifeHistory::young_per_birth, nullptr},
    {"fin_cria", "anios", &LifeHistory::breeding_end_age_years, nullptr},
    {"destete", "meses", nullptr, &LifeHistory::weaning_months},
    {"edad_maxima", "anios", nullptr, &LifeHistory::max_age_years},
    {"mortalidad_primer_anio", "proporcion", nullptr, &LifeHistory::first_year_mortality},
    {"mortalidad_adulta_anio", "proporcion", nullptr, &LifeHistory::adult_mortality_year},
};
constexpr std::size_t kParameterCount = std::size(kParameters);

using Slots = std::array<std::optional<RangedValue>, kParameterCount>;

}  // namespace

LifeHistoryLoadResult life_history_from_json(const json::Value& document, const FarmingData& farming) {
    if (text_of(document.find("esquema")) != "ciclo_ganado") return fail("expected \"esquema\": \"ciclo_ganado\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    // One set of slots per species of data/ganado.json, in that order.
    const std::vector<Species>& species = farming.species();
    std::vector<Slots> slots(species.size());
    std::vector<bool> present(species.size(), false);

    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string id = text_of(record.find("id"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string species_id = text_of(record.find("especie"));
        const std::string parameter = text_of(record.find("parametro"));
        if (id != species_id + "." + parameter) return fail(where + ": \"id\" must be \"especie.parametro\"");

        std::size_t s = species.size();
        for (std::size_t k = 0; k < species.size(); ++k) {
            if (species[k].id == species_id) s = k;
        }
        if (s == species.size()) return fail(where + ": unknown species \"" + species_id + "\"");
        std::size_t p = kParameterCount;
        for (std::size_t k = 0; k < kParameterCount; ++k) {
            if (kParameters[k].id == parameter) p = k;
        }
        if (p == kParameterCount) return fail(where + ": unknown parameter");
        if (slots[s][p]) return fail(where + ": repeated parameter");

        const std::string unit = text_of(record.find("unidad"));
        if (unit != kParameters[p].unit) {
            return fail(where + ": \"unidad\" must be \"" + std::string(kParameters[p].unit) + "\"");
        }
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
        if (unit == "proporcion") {
            if (ranged.max > Fixed::one()) return fail(where + ": a share cannot exceed 1");
        } else if (ranged.min <= Fixed::zero()) {
            return fail(where + ": must be above zero");
        }
        slots[s][p] = ranged;
        present[s] = true;
    }

    std::vector<LifeHistory> entries;
    for (std::size_t s = 0; s < species.size(); ++s) {
        if (!present[s]) continue;
        LifeHistory entry;
        entry.species = species[s].id;
        for (std::size_t p = 0; p < kParameterCount; ++p) {
            const ParameterSpec& spec = kParameters[p];
            if (spec.required != nullptr) {
                if (!slots[s][p]) {
                    return fail("species \"" + entry.species + "\": missing parameter \"" + std::string(spec.id) + "\"");
                }
                entry.*(spec.required) = *slots[s][p];
            } else {
                entry.*(spec.optional) = slots[s][p];
            }
        }
        const std::string who = "species \"" + entry.species + "\": ";
        if (entry.first_birth_age_years.value >= entry.breeding_end_age_years.value) {
            return fail(who + "first birth must come before the end of breeding");
        }
        if (entry.max_age_years && entry.breeding_end_age_years.value > entry.max_age_years->value) {
            return fail(who + "breeding cannot end after the maximum age");
        }
        if (entry.births_per_female_year.max * entry.gestation_days.value > Fixed::from_int(365)) {
            return fail(who + "more births a year than gestation allows");
        }
        entries.push_back(std::move(entry));
    }

    LifeHistoryLoadResult result;
    result.table = LifeHistoryTable(std::move(entries));
    return result;
}

LifeHistoryLoadResult load_life_history(const std::string& path, const FarmingData& farming) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    LifeHistoryLoadResult result = life_history_from_json(*parsed.value, farming);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
