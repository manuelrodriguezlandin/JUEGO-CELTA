#include "galsim/death_causes.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

#include "galsim/random.hpp"

namespace galsim {

namespace {

// Stream ids of the told causes: a fixed tag in the high half, the person id
// in the low half. Never renumber: it would change the cause of every death.
constexpr std::uint64_t kCauseStreamTag = 0x44544843ULL << 32;  // "DTHC"

constexpr std::string_view kSeasonIds[4] = {"invierno", "primavera", "verano", "otono"};  // = Season
constexpr std::int64_t kMaxAgeDays = 150 * kDaysPerYear;

DeathCauseLoadResult fail(std::string message) {
    DeathCauseLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

}  // namespace

DeathCauseTable::DeathCauseTable(std::vector<DeathCause> causes, std::vector<DeathCauseRule> rules,
                                 std::size_t unknown)
    : causes_(std::move(causes)), rules_(std::move(rules)), unknown_(unknown) {
    first_day_ = rules_.empty() ? 0 : rules_.front().min_days;
    last_day_ = rules_.empty() ? -1 : rules_.front().max_days;
    for (const DeathCauseRule& rule : rules_) {
        first_day_ = std::min(first_day_, rule.min_days);
        last_day_ = std::max(last_day_, rule.max_days);
    }
}

const DeathCause* DeathCauseTable::find(std::string_view id) const noexcept {
    for (const DeathCause& cause : causes_) {
        if (cause.id == id) return &cause;
    }
    return nullptr;
}

std::vector<const DeathCause*> DeathCauseTable::possible(std::int64_t age_days, Season season) const {
    std::vector<const DeathCause*> out;
    if (age_days < first_day_ || age_days > last_day_) return out;
    std::vector<std::uint8_t> chosen(causes_.size(), 0);
    const auto bit = static_cast<unsigned>(1U << static_cast<unsigned>(season));
    for (const DeathCauseRule& rule : rules_) {
        if (age_days < rule.min_days || age_days > rule.max_days || (rule.season_mask & bit) == 0U) continue;
        for (const std::size_t c : rule.causes) chosen[c] = 1;
    }
    for (std::size_t c = 0; c < causes_.size(); ++c) {
        if (chosen[c] != 0) out.push_back(&causes_[c]);
    }
    if (out.empty()) out.push_back(&causes_[unknown_]);
    return out;
}

const DeathCause* DeathCauseTable::told_cause(const World& world, const Person& person) const {
    if (!person.is_dead()) return nullptr;
    const Season season = season_of(date_from_days(world.config().start_year, person.death_day).day_of_year);
    const std::vector<const DeathCause*> causes = possible(person.death_day - person.birth_day, season);
    if (causes.empty()) return nullptr;
    if (causes.size() == 1) return causes.front();
    Rng rng = world.stream(kCauseStreamTag | person.id);
    const auto pick = rng.uniform_int(0, static_cast<std::int64_t>(causes.size()) - 1);
    return causes[static_cast<std::size_t>(pick)];
}

DeathCauseLoadResult death_causes_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "causa_muerte") return fail("expected \"esquema\": \"causa_muerte\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array() || records->size() == 0) {
        return fail("causa_muerte: missing or empty \"registros\" array");
    }
    std::vector<DeathCause> causes;
    std::vector<DeathCauseRule> rules;
    std::vector<std::string> ids;
    // Causes first (rules may name any cause of the file).
    for (const bool reading_rules : {false, true}) {
        for (std::size_t i = 0; i < records->size(); ++i) {
            const json::Value& record = records->items()[i];
            const std::string where = "causa_muerte registros[" + std::to_string(i) + "]";
            const std::string kind = text_of(record.find("tipo"));
            const std::string id = text_of(record.find("id"));
            if (!reading_rules) {
                if (id.empty()) return fail(where + ": missing \"id\"");
                if (std::find(ids.begin(), ids.end(), id) != ids.end()) return fail(where + ": repeated id");
                ids.push_back(id);
                if (kind != "causa" && kind != "regla") return fail(where + ": \"tipo\" must be causa or regla");
                if (kind != "causa") continue;
                const json::Value* phrase = record.find("frase");
                if (phrase == nullptr) return fail(where + ": missing \"frase\" (null if none)");
                DeathCause cause;
                cause.id = id;
                if (!phrase->is_null()) {
                    cause.phrase = text_of(phrase);
                    if (cause.phrase.empty()) return fail(where + ": \"frase\" must be a text or null");
                }
                causes.push_back(std::move(cause));
                continue;
            }
            if (kind != "regla") continue;
            DeathCauseRule rule;
            rule.id = id;
            const json::Value* min = record.find("edad_minima_dias");
            const json::Value* max = record.find("edad_maxima_dias");
            const std::optional<std::int64_t> lo = min != nullptr ? min->as_int() : std::nullopt;
            const std::optional<std::int64_t> hi = max != nullptr ? max->as_int() : std::nullopt;
            if (!lo || !hi || *lo < 0 || *lo > *hi || *hi > kMaxAgeDays) {
                return fail(where + ": needs 0 <= \"edad_minima_dias\" <= \"edad_maxima_dias\" <= 150 years");
            }
            rule.min_days = *lo;
            rule.max_days = *hi;
            if (const json::Value* seasons = record.find("estaciones")) {
                if (!seasons->is_array() || seasons->size() == 0) {
                    return fail(where + ": \"estaciones\" must be a non-empty list");
                }
                rule.season_mask = 0;
                for (const json::Value& s : seasons->items()) {
                    const std::string name = text_of(&s);
                    std::size_t found = std::size(kSeasonIds);
                    for (std::size_t k = 0; k < std::size(kSeasonIds); ++k) {
                        if (kSeasonIds[k] == name) found = k;
                    }
                    if (found == std::size(kSeasonIds)) return fail(where + ": unknown season \"" + name + "\"");
                    const auto bit = static_cast<std::uint8_t>(1U << found);
                    if ((rule.season_mask & bit) != 0) return fail(where + ": repeated season");
                    rule.season_mask = static_cast<std::uint8_t>(rule.season_mask | bit);
                }
            }
            const json::Value* list = record.find("causas");
            if (list == nullptr || !list->is_array() || list->size() == 0) {
                return fail(where + ": \"causas\" must be a non-empty list");
            }
            for (const json::Value& c : list->items()) {
                const std::string name = text_of(&c);
                std::size_t found = causes.size();
                for (std::size_t k = 0; k < causes.size(); ++k) {
                    if (causes[k].id == name) found = k;
                }
                if (found == causes.size()) return fail(where + ": unknown cause \"" + name + "\"");
                if (std::find(rule.causes.begin(), rule.causes.end(), found) != rule.causes.end()) {
                    return fail(where + ": repeated cause");
                }
                rule.causes.push_back(found);
            }
            rules.push_back(std::move(rule));
        }
    }
    std::size_t unknown = causes.size();
    for (std::size_t k = 0; k < causes.size(); ++k) {
        if (causes[k].id == "desconocida") unknown = k;
    }
    if (unknown == causes.size() || causes[unknown].phrase.empty()) {
        return fail("causa_muerte: needs a cause \"desconocida\" with its \"frase\"");
    }
    if (rules.empty()) return fail("causa_muerte: needs at least one \"regla\"");
    DeathCauseLoadResult result;
    result.table = DeathCauseTable(std::move(causes), std::move(rules), unknown);
    return result;
}

DeathCauseLoadResult load_death_causes(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    DeathCauseLoadResult result = death_causes_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
