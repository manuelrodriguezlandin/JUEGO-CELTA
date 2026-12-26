#include "galsim/wild_foods.hpp"

#include <algorithm>
#include <utility>

namespace galsim {

WildFoodTable::WildFoodTable(std::vector<WildFood> foods) : foods_(std::move(foods)) {}

const WildFood* WildFoodTable::find(std::string_view id) const noexcept {
    for (const WildFood& food : foods_) {
        if (food.id == id) return &food;
    }
    return nullptr;
}

std::vector<const WildFood*> WildFoodTable::in_season(std::int32_t month, std::string_view epoch_id) const {
    std::vector<const WildFood*> out;
    for (const WildFood& food : foods_) {
        if (food.in_season(month) &&
            std::find(food.epochs.begin(), food.epochs.end(), epoch_id) != food.epochs.end()) {
            out.push_back(&food);
        }
    }
    return out;
}

namespace {

WildFoodLoadResult fail(std::string message) {
    WildFoodLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing, not a string or empty.
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool kind_of(const std::string& text, WildFoodKind& kind) {
    struct Entry {
        std::string_view text;
        WildFoodKind kind;
    };
    constexpr Entry kKinds[] = {{"fruto_seco", WildFoodKind::Nut},
                                {"fruto", WildFoodKind::Fruit},
                                {"verdura", WildFoodKind::Greens},
                                {"seta", WildFoodKind::Mushroom},
                                {"miel", WildFoodKind::Honey}};
    for (const Entry& entry : kKinds) {
        if (entry.text == text) {
            kind = entry.kind;
            return true;
        }
    }
    return false;
}

}  // namespace

WildFoodLoadResult wild_foods_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "alimento_silvestre") {
        return fail("expected \"esquema\": \"alimento_silvestre\"");
    }
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array() || records->size() == 0) {
        return fail("alimento_silvestre: missing or empty \"registros\" array");
    }

    std::vector<WildFood> foods;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string where = "alimento_silvestre registros[" + std::to_string(i) + "]";
        WildFood food;
        food.id = text_of(record.find("id"));
        if (food.id.empty()) return fail(where + ": missing \"id\"");
        for (const WildFood& previous : foods) {
            if (previous.id == food.id) return fail(where + ": duplicate id \"" + food.id + "\"");
        }
        const std::string at = where + " (" + food.id + ")";
        food.name = text_of(record.find("nombre"));
        if (food.name.empty()) return fail(at + ": missing \"nombre\"");
        food.scientific = text_of(record.find("cientifico"));
        if (!kind_of(text_of(record.find("tipo")), food.kind)) {
            return fail(at + ": \"tipo\" must be fruto_seco, fruto, verdura, seta or miel");
        }

        const json::Value* months = record.find("meses");
        if (months == nullptr || !months->is_array() || months->size() == 0) {
            return fail(at + ": \"meses\" must be a non-empty list");
        }
        for (const json::Value& month : months->items()) {
            const std::int64_t value = month.as_int().value_or(0);
            if (value < 1 || value > 12) return fail(at + ": months go from 1 to 12");
            const auto bit = static_cast<std::uint16_t>(1U << (value - 1));
            if ((food.month_mask & bit) != 0) return fail(at + ": repeated month");
            food.month_mask = static_cast<std::uint16_t>(food.month_mask | bit);
        }

        const json::Value* remains = record.find("restos_en_castros");
        const std::optional<bool> found = remains != nullptr ? remains->as_bool() : std::nullopt;
        if (!found) return fail(at + ": \"restos_en_castros\" must be true or false");
        food.remains_in_castros = *found;

        if (const json::Value* kcal = record.find("kcal_100g")) {
            const std::optional<Fixed> value = kcal->as_fixed();
            if (!value || *value <= Fixed::zero()) return fail(at + ": \"kcal_100g\" must be a positive number");
            food.kcal_per_100g = *value;
        }
        if (const json::Value* certainty = record.find("certeza_kcal")) {
            // The energy may be less certain than the gathering itself (P1634).
            const std::optional<Certainty> value = certainty_from_text(text_of(certainty));
            if (!value) return fail(at + ": bad \"certeza_kcal\"");
            if (!food.kcal_per_100g) return fail(at + ": \"certeza_kcal\" without \"kcal_100g\"");
            food.kcal_certainty = *value;
        }

        const json::Value* epochs = record.find("epocas");
        if (epochs == nullptr || !epochs->is_array() || epochs->size() == 0) {
            return fail(at + ": bad \"epocas\" list");
        }
        for (const json::Value& epoch : epochs->items()) {
            std::string id = text_of(&epoch);
            if (id.empty()) return fail(at + ": bad \"epocas\" list");
            food.epochs.push_back(std::move(id));
        }
        foods.push_back(std::move(food));
    }

    WildFoodLoadResult result;
    result.table = WildFoodTable(std::move(foods));
    return result;
}

WildFoodLoadResult load_wild_foods(const std::string& data_dir) {
    const std::string path = data_dir + "/silvestres.json";
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    WildFoodLoadResult result = wild_foods_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
