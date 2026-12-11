#include "galsim/sites.hpp"

#include <utility>

namespace galsim {

std::optional<Certainty> certainty_from_text(std::string_view text) noexcept {
    if (text == "consenso") return Certainty::Consensus;
    if (text == "debatido") return Certainty::Debated;
    if (text == "reconstruccion") return Certainty::Reconstruction;
    if (text == "equilibrio") return Certainty::Balance;
    return std::nullopt;
}

const SitePhase* Site::phase_at(std::int32_t year) const noexcept {
    for (const SitePhase& phase : phases) {
        if (phase.contains(year)) return &phase;
    }
    return nullptr;
}

namespace {

// floor(sqrt(n)) without floating point, so that every platform agrees.
std::uint64_t isqrt(std::uint64_t n) noexcept {
    if (n < 2) return n;
    std::uint64_t x = n;
    std::uint64_t y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    return x;
}

}  // namespace

std::optional<std::int64_t> distance_m(const Site& a, const Site& b) noexcept {
    if (a.utm_zone != b.utm_zone) return std::nullopt;
    // Coordinates are bounded by the loader, so the squares fit comfortably.
    const std::int64_t dx = static_cast<std::int64_t>(a.utm_x) - b.utm_x;
    const std::int64_t dy = static_cast<std::int64_t>(a.utm_y) - b.utm_y;
    const auto squared = static_cast<std::uint64_t>(dx * dx) + static_cast<std::uint64_t>(dy * dy);
    return static_cast<std::int64_t>(isqrt(squared));
}

SiteTable::SiteTable(std::vector<Site> sites) : sites_(std::move(sites)) {}

const Site* SiteTable::find(std::string_view id) const noexcept {
    for (const Site& site : sites_) {
        if (site.id == id) return &site;
    }
    return nullptr;
}

std::vector<const Site*> SiteTable::occupied_in(std::int32_t year) const {
    std::vector<const Site*> out;
    for (const Site& site : sites_) {
        if (site.phase_at(year) != nullptr) out.push_back(&site);
    }
    return out;
}

namespace {

// Plausible bounds for Galicia and its surroundings in UTM zones 29 and 30.
constexpr std::int64_t kMinUtmX = 100000;
constexpr std::int64_t kMaxUtmX = 900000;
constexpr std::int64_t kMinUtmY = 4400000;
constexpr std::int64_t kMaxUtmY = 4900000;
constexpr std::int64_t kMaxAltitude = 2200;  // Highest point of Galicia: about 2127 m.
constexpr std::int64_t kMaxCroa = 5000;
constexpr std::int64_t kMinYear = -12000;
constexpr std::int64_t kMaxYear = 2100;

SiteLoadResult fail(std::string message) {
    SiteLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing, not a string or empty.
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int32_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> number = value->as_int();
    if (!number || *number < lo || *number > hi) return false;
    out = static_cast<std::int32_t>(*number);
    return true;
}

std::optional<Datum> datum_from_text(std::string_view text) {
    if (text == "ETRS89") return Datum::Etrs89;
    if (text == "ED50") return Datum::Ed50;
    if (text == "sin_declarar") return Datum::Undeclared;
    return std::nullopt;
}

}  // namespace

SiteLoadResult sites_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "yacimiento") return fail("expected \"esquema\": \"yacimiento\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array() || records->size() == 0) {
        return fail("yacimiento: missing or empty \"registros\" array");
    }

    std::vector<Site> sites;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string where = "yacimiento registros[" + std::to_string(i) + "]";
        Site site;
        site.id = text_of(record.find("id"));
        if (site.id.empty()) return fail(where + ": missing \"id\"");
        for (const Site& previous : sites) {
            if (previous.id == site.id) return fail(where + ": duplicate id \"" + site.id + "\"");
        }
        const std::string at = where + " (" + site.id + ")";
        site.name = text_of(record.find("nombre"));
        if (site.name.empty()) return fail(at + ": missing \"nombre\"");
        site.municipality = text_of(record.find("municipio"));
        if (site.municipality.empty()) return fail(at + ": missing \"municipio\"");
        const std::optional<Certainty> certainty = certainty_from_text(text_of(record.find("certeza")));
        if (!certainty) return fail(at + ": unknown \"certeza\"");
        site.certainty = *certainty;

        if (const json::Value* others = record.find("otros_nombres")) {
            if (!others->is_array()) return fail(at + ": \"otros_nombres\" must be a list");
            for (const json::Value& other : others->items()) {
                std::string name = text_of(&other);
                if (name.empty()) return fail(at + ": empty name in \"otros_nombres\"");
                site.other_names.push_back(std::move(name));
            }
        }

        const json::Value* utm = record.find("utm");
        if (utm == nullptr || !utm->is_object()) return fail(at + ": \"utm\" must be an object");
        if (!int_in(utm->find("x"), kMinUtmX, kMaxUtmX, site.utm_x) ||
            !int_in(utm->find("y"), kMinUtmY, kMaxUtmY, site.utm_y)) {
            return fail(at + ": UTM \"x\" and \"y\" must be whole metres inside Galicia's range");
        }
        std::int32_t zone = 0;
        if (!int_in(utm->find("huso"), 29, 30, zone)) return fail(at + ": UTM \"huso\" must be 29 or 30");
        site.utm_zone = static_cast<std::uint8_t>(zone);
        const std::optional<Datum> datum = datum_from_text(text_of(utm->find("datum")));
        if (!datum) return fail(at + ": UTM \"datum\" must be ETRS89, ED50 or sin_declarar");
        site.datum = *datum;

        if (const json::Value* altitude = record.find("altitud_m")) {
            std::int32_t metres = 0;
            if (!int_in(altitude, 0, kMaxAltitude, metres)) return fail(at + ": bad \"altitud_m\"");
            site.altitude_m = metres;
        }
        if (const json::Value* croa = record.find("croa_m")) {
            if (!croa->is_array() || croa->size() != 2) return fail(at + ": \"croa_m\" must be [long, short]");
            std::array<std::int32_t, 2> axes{};
            for (std::size_t k = 0; k < 2; ++k) {
                if (!int_in(&croa->items()[k], 1, kMaxCroa, axes[k])) return fail(at + ": bad \"croa_m\"");
            }
            site.croa_m = axes;
        }

        if (const json::Value* phases = record.find("fases")) {
            if (!phases->is_array()) return fail(at + ": \"fases\" must be a list");
            for (std::size_t k = 0; k < phases->size(); ++k) {
                const json::Value& item = phases->items()[k];
                const std::string phase_at = at + " fases[" + std::to_string(k) + "]";
                if (!item.is_object()) return fail(phase_at + ": must be an object");
                SitePhase phase;
                if (!int_in(item.find("desde"), kMinYear, kMaxYear, phase.from_year) ||
                    !int_in(item.find("hasta"), kMinYear, kMaxYear, phase.to_year) ||
                    phase.from_year > phase.to_year) {
                    return fail(phase_at + ": needs whole years \"desde\" <= \"hasta\"");
                }
                const std::optional<Certainty> phase_certainty = certainty_from_text(text_of(item.find("certeza")));
                if (!phase_certainty) return fail(phase_at + ": unknown \"certeza\"");
                phase.certainty = *phase_certainty;
                if (!site.phases.empty() && phase.from_year < site.phases.back().from_year) {
                    return fail(phase_at + ": phases must be in chronological order");
                }
                site.phases.push_back(phase);
            }
        }
        sites.push_back(std::move(site));
    }

    SiteLoadResult result;
    result.table = SiteTable(std::move(sites));
    return result;
}

SiteLoadResult load_sites(const std::string& data_dir) {
    const std::string path = data_dir + "/yacimientos.json";
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    SiteLoadResult result = sites_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
