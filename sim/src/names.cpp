#include "galsim/names.hpp"

#include <algorithm>

#include <limits>
#include <utility>

namespace galsim {

bool PersonalName::usable_in(std::string_view epoch_id) const noexcept {
    for (const std::string& epoch : epochs) {
        if (epoch == epoch_id) return true;
    }
    return false;
}

const PersonalName* NameTable::find(std::string_view id) const noexcept {
    for (const PersonalName& name : names_) {
        if (name.id == id) return &name;
    }
    return nullptr;
}

std::vector<const PersonalName*> NameTable::candidates(Sex sex, std::string_view epoch_id) const {
    std::vector<const PersonalName*> out;
    for (const PersonalName& name : names_) {
        if (name.sex == sex && name.usable_in(epoch_id)) out.push_back(&name);
    }
    return out;
}

const PersonalName* NameTable::pick(Sex sex, std::string_view epoch_id, Rng& rng) const {
    return pick(sex, epoch_id, rng, {});
}

const PersonalName* NameTable::pick(Sex sex, std::string_view epoch_id, Rng& rng,
                                    std::span<const PersonalName* const> avoid) const {
    std::vector<const PersonalName*> pool = candidates(sex, epoch_id);
    if (pool.empty()) return nullptr;
    std::vector<const PersonalName*> allowed;
    for (const PersonalName* name : pool) {
        if (std::find(avoid.begin(), avoid.end(), name) == avoid.end()) allowed.push_back(name);
    }
    if (!allowed.empty()) pool = std::move(allowed);
    std::int64_t total = 0;
    for (const PersonalName* name : pool) total += name->weight;
    if (total == 0) return nullptr;
    std::int64_t ticket = rng.uniform_int(0, total - 1);
    for (const PersonalName* name : pool) {
        if (ticket < name->weight) return name;
        ticket -= name->weight;
    }
    return pool.back();  // Unreachable: ticket < total.
}

namespace {

NameLoadResult fail(std::string message) {
    NameLoadResult result;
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

}  // namespace

NameLoadResult names_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "nombre") return fail("expected \"esquema\": \"nombre\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");
    // People store a name as a 16-bit index plus one (NamingSystem), 0 meaning none.
    if (records->size() >= std::numeric_limits<std::uint16_t>::max()) return fail("too many names (max 65534)");

    std::vector<PersonalName> names;
    names.reserve(records->size());
    bool has_female = false;
    bool has_male = false;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string where = "registros[" + std::to_string(i) + "]";
        PersonalName name;
        name.id = text_of(record.find("id"));
        if (name.id.empty()) return fail(where + ": missing \"id\"");
        const std::string at = where + " (" + name.id + ")";
        for (const PersonalName& previous : names) {
            if (previous.id == name.id) return fail(where + ": duplicate id \"" + name.id + "\"");
        }
        name.name = text_of(record.find("nombre"));
        if (name.name.empty()) return fail(at + ": missing \"nombre\"");
        const std::string sex = text_of(record.find("sexo"));
        if (sex == "mujer") {
            name.sex = Sex::Female;
            has_female = true;
        } else if (sex == "hombre") {
            name.sex = Sex::Male;
            has_male = true;
        } else {
            return fail(at + ": \"sexo\" must be \"hombre\" or \"mujer\"");
        }
        const json::Value* weight = record.find("peso");
        const std::int64_t weight_value = weight != nullptr ? weight->as_int().value_or(0) : 0;
        if (weight_value < 1 || weight_value > std::numeric_limits<std::uint16_t>::max()) {
            return fail(at + ": \"peso\" must be a positive integer");
        }
        name.weight = static_cast<std::uint32_t>(weight_value);
        const json::Value* epochs = record.find("epocas");
        if (epochs == nullptr || !epochs->is_array() || epochs->size() == 0) {
            return fail(at + ": \"epocas\" must be a non-empty list");
        }
        for (const json::Value& epoch : epochs->items()) {
            std::string epoch_id = text_of(&epoch);
            if (epoch_id.empty()) return fail(at + ": \"epocas\" must list epoch ids");
            name.epochs.push_back(std::move(epoch_id));
        }
        name.reconstructed = text_of(record.find("certeza")) == "reconstruccion";
        names.push_back(std::move(name));
    }
    if (!has_female || !has_male) return fail("needs at least one name of each sex");

    NameLoadResult result;
    result.table = NameTable(std::move(names));
    return result;
}

NameLoadResult load_names(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    NameLoadResult result = names_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
