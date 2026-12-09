#include "galsim/farming.hpp"

#include <utility>

namespace galsim {

FarmingData::FarmingData(std::vector<Crop> crops, std::vector<Species> species, std::vector<SeasonalTask> calendar)
    : crops_(std::move(crops)), species_(std::move(species)), calendar_(std::move(calendar)) {}

namespace {

template <typename T>
const T* find_by_id(const std::vector<T>& items, std::string_view id) noexcept {
    for (const T& item : items) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

}  // namespace

const Crop* FarmingData::find_crop(std::string_view id) const noexcept { return find_by_id(crops_, id); }
const Species* FarmingData::find_species(std::string_view id) const noexcept { return find_by_id(species_, id); }
const SeasonalTask* FarmingData::find_task(std::string_view id) const noexcept { return find_by_id(calendar_, id); }

std::vector<const SeasonalTask*> FarmingData::tasks_in(std::int32_t month) const {
    std::vector<const SeasonalTask*> out;
    for (const SeasonalTask& task : calendar_) {
        if (task.active_in(month)) out.push_back(&task);
    }
    return out;
}

namespace {

FarmingLoadResult fail(std::string message) {
    FarmingLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing, not a string or empty (avoids optional<> of
// string_view, which trips GCC -O3 -Wmaybe-uninitialized).
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

// Reads a list of non-empty strings. Returns false when the key is present but
// malformed, or missing while `required`.
bool read_text_list(const json::Value& record, const char* key, bool required, std::vector<std::string>& out) {
    const json::Value* list = record.find(key);
    if (list == nullptr) return !required;
    if (!list->is_array() || list->size() == 0) return false;
    for (const json::Value& item : list->items()) {
        std::string text = text_of(&item);
        if (text.empty()) return false;
        out.push_back(std::move(text));
    }
    return true;
}

// Checks the schema and returns the records array, or nullptr with `error` set.
const json::Value* records_of(const json::Value& document, std::string_view schema, std::string& error) {
    if (text_of(document.find("esquema")) != schema) {
        error = "expected \"esquema\": \"" + std::string(schema) + "\"";
        return nullptr;
    }
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array() || records->size() == 0) {
        error = std::string(schema) + ": missing or empty \"registros\" array";
        return nullptr;
    }
    return records;
}

// Common head of every record: unique id and a display name. Returns the
// location prefix for messages, or an empty string with `error` set.
template <typename T>
std::string read_head(const json::Value& record, std::string_view schema, std::size_t index,
                      const std::vector<T>& previous, T& item, std::string& error) {
    const std::string where = std::string(schema) + " registros[" + std::to_string(index) + "]";
    item.id = text_of(record.find("id"));
    if (item.id.empty()) {
        error = where + ": missing \"id\"";
        return {};
    }
    if (find_by_id(previous, item.id) != nullptr) {
        error = where + ": duplicate id \"" + item.id + "\"";
        return {};
    }
    const std::string at = where + " (" + item.id + ")";
    item.name = text_of(record.find("nombre"));
    if (item.name.empty()) {
        error = at + ": missing \"nombre\"";
        return {};
    }
    return at;
}

}  // namespace

FarmingLoadResult farming_from_json(const json::Value& crops_doc, const json::Value& species_doc,
                                    const json::Value& calendar_doc) {
    std::string error;

    std::vector<Crop> crops;
    const json::Value* records = records_of(crops_doc, "cultivo", error);
    if (records == nullptr) return fail(error);
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        Crop crop;
        const std::string at = read_head(record, "cultivo", i, crops, crop, error);
        if (at.empty()) return fail(error);
        crop.scientific = text_of(record.find("cientifico"));
        if (crop.scientific.empty()) return fail(at + ": missing \"cientifico\"");
        const std::string cycle = text_of(record.find("ciclo"));
        if (cycle == "invierno") {
            crop.cycle = CropCycle::Winter;
        } else if (cycle == "primavera") {
            crop.cycle = CropCycle::Spring;
        } else if (cycle == "ambos") {
            crop.cycle = CropCycle::Both;
        } else {
            return fail(at + ": \"ciclo\" must be invierno, primavera or ambos");
        }
        if (!read_text_list(record, "epocas", true, crop.epochs)) return fail(at + ": bad \"epocas\" list");
        crops.push_back(std::move(crop));
    }

    std::vector<Species> species;
    records = records_of(species_doc, "especie", error);
    if (records == nullptr) return fail(error);
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        Species animal;
        const std::string at = read_head(record, "especie", i, species, animal, error);
        if (at.empty()) return fail(error);
        animal.scientific = text_of(record.find("cientifico"));
        if (animal.scientific.empty()) return fail(at + ": missing \"cientifico\"");
        if (!read_text_list(record, "usos", true, animal.uses)) return fail(at + ": bad \"usos\" list");
        if (!read_text_list(record, "epocas", true, animal.epochs)) return fail(at + ": bad \"epocas\" list");
        species.push_back(std::move(animal));
    }

    std::vector<SeasonalTask> calendar;
    records = records_of(calendar_doc, "tarea_estacional", error);
    if (records == nullptr) return fail(error);
    std::uint16_t covered = 0;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        SeasonalTask task;
        const std::string at = read_head(record, "tarea_estacional", i, calendar, task, error);
        if (at.empty()) return fail(error);

        const json::Value* months = record.find("meses");
        if (months == nullptr || !months->is_array() || months->size() == 0) {
            return fail(at + ": \"meses\" must be a non-empty list");
        }
        for (const json::Value& month : months->items()) {
            const std::int64_t value = month.as_int().value_or(0);
            if (value < 1 || value > 12) return fail(at + ": months go from 1 to 12");
            const auto bit = static_cast<std::uint16_t>(1U << (value - 1));
            if ((task.month_mask & bit) != 0) return fail(at + ": repeated month");
            task.month_mask = static_cast<std::uint16_t>(task.month_mask | bit);
        }
        covered = static_cast<std::uint16_t>(covered | task.month_mask);

        const std::string scope = text_of(record.find("ambito"));
        if (scope == "campo") {
            task.scope = TaskScope::Field;
        } else if (scope == "ganado") {
            task.scope = TaskScope::Livestock;
        } else if (scope == "monte") {
            task.scope = TaskScope::Woodland;
        } else if (scope == "costa") {
            task.scope = TaskScope::Coast;
        } else if (scope == "casa") {
            task.scope = TaskScope::Home;
        } else {
            return fail(at + ": unknown \"ambito\"");
        }

        if (record.find("zona") != nullptr) {
            const std::string zone = text_of(record.find("zona"));
            if (zone == "costa") {
                task.zone = TaskZone::Coast;
            } else if (zone == "interior") {
                task.zone = TaskZone::Inland;
            } else {
                return fail(at + ": \"zona\" must be costa or interior");
            }
        }

        if (!read_text_list(record, "cultivos", false, task.crops)) return fail(at + ": bad \"cultivos\" list");
        for (const std::string& id : task.crops) {
            if (find_by_id(crops, id) == nullptr) return fail(at + ": unknown crop \"" + id + "\"");
        }
        if (!read_text_list(record, "especies", false, task.species)) return fail(at + ": bad \"especies\" list");
        for (const std::string& id : task.species) {
            if (find_by_id(species, id) == nullptr) return fail(at + ": unknown species \"" + id + "\"");
        }
        calendar.push_back(std::move(task));
    }
    if (covered != 0x0FFF) return fail("tarea_estacional: some month has no task");

    FarmingLoadResult result;
    result.data = FarmingData(std::move(crops), std::move(species), std::move(calendar));
    return result;
}

FarmingLoadResult load_farming(const std::string& data_dir) {
    const std::string names[3] = {data_dir + "/cultivos.json", data_dir + "/ganado.json",
                                  data_dir + "/calendario.json"};
    json::ParseResult parsed[3];
    for (int i = 0; i < 3; ++i) {
        parsed[i] = json::parse_file(names[i]);
        if (!parsed[i]) {
            return fail(names[i] + ":" + std::to_string(parsed[i].error.line) + ":" +
                        std::to_string(parsed[i].error.column) + ": " + parsed[i].error.message);
        }
    }
    FarmingLoadResult result = farming_from_json(*parsed[0].value, *parsed[1].value, *parsed[2].value);
    if (!result) result.error = data_dir + ": " + result.error;
    return result;
}

}  // namespace galsim
