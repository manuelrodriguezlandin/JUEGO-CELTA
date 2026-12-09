#include "galsim/epochs.hpp"

#include <limits>
#include <utility>

namespace galsim {

const Epoch* EpochTable::find(std::string_view id) const noexcept {
    for (const Epoch& epoch : epochs_) {
        if (epoch.id == id) return &epoch;
    }
    return nullptr;
}

std::vector<const Epoch*> EpochTable::at_year(std::int32_t year) const {
    std::vector<const Epoch*> out;
    for (const Epoch& epoch : epochs_) {
        if (epoch.contains(year)) out.push_back(&epoch);
    }
    return out;
}

namespace {

EpochLoadResult fail(std::string message) {
    EpochLoadResult result;
    result.error = std::move(message);
    return result;
}

std::optional<std::int32_t> year_of(const json::Value* value) {
    if (value == nullptr) return std::nullopt;
    const auto year = value->as_int();
    if (!year || *year < std::numeric_limits<std::int32_t>::min() ||
        *year > std::numeric_limits<std::int32_t>::max()) {
        return std::nullopt;
    }
    return static_cast<std::int32_t>(*year);
}

std::optional<std::string> string_of(const json::Value* value) {
    if (value == nullptr) return std::nullopt;
    const auto text = value->as_string();
    if (!text || text->empty()) return std::nullopt;
    return std::string(*text);
}

}  // namespace

EpochLoadResult epochs_from_json(const json::Value& document) {
    const json::Value* schema = document.find("esquema");
    if (schema == nullptr || schema->as_string() != std::optional<std::string_view>("epoca")) {
        return fail("expected \"esquema\": \"epoca\"");
    }
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    std::vector<Epoch> epochs;
    epochs.reserve(records->size());
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string where = "registros[" + std::to_string(i) + "]";
        const auto id = string_of(record.find("id"));
        const auto name = string_of(record.find("nombre"));
        const auto first = year_of(record.find("desde"));
        const auto last = year_of(record.find("hasta"));
        if (!id) return fail(where + ": missing \"id\"");
        if (!name) return fail(where + " (" + *id + "): missing \"nombre\"");
        if (!first || !last) return fail(where + " (" + *id + "): \"desde\"/\"hasta\" must be integer years");
        if (*first >= *last) return fail(where + " (" + *id + "): \"desde\" must be before \"hasta\"");
        for (const Epoch& previous : epochs) {
            if (previous.id == *id) return fail(where + ": duplicate id \"" + *id + "\"");
        }
        if (!epochs.empty() && *first < epochs.back().first_year) {
            return fail(where + " (" + *id + "): epochs must be sorted by \"desde\"");
        }
        epochs.push_back(Epoch{*id, *name, *first, *last});
    }
    if (epochs.empty()) return fail("no epochs defined");

    EpochLoadResult result;
    result.table = EpochTable(std::move(epochs));
    return result;
}

EpochLoadResult load_epochs(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    EpochLoadResult result = epochs_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
