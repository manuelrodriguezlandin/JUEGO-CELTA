// The mountain that comes back, M1a (ADR 0075). See mountain.hpp.

#include "galsim/mountain.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <iterator>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/serialization.hpp"

namespace galsim {

using namespace mountain_code;

namespace {

MountainLoadResult fail(std::string message) {
    MountainLoadResult result;
    result.error = "monte: " + std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

using MP = MountainParams;
struct ParamDef {
    std::string_view id;
    std::string_view unit;
    std::int32_t lo;
    std::int32_t hi;
    bool integer;
    void (*set)(MP&, Fixed);
};

// Twin of MOUNTAIN_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamDef kParameters[] = {
    {"etapa1_dias", "dias", 1, 3650, true, [](MP& p, Fixed v) { p.stage1_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa2_dias", "dias", 1, 7300, true, [](MP& p, Fixed v) { p.stage2_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa3_anios_min", "anios", 1, 40, true, [](MP& p, Fixed v) { p.stage3_years_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"etapa3_anios_max", "anios", 1, 40, true, [](MP& p, Fixed v) { p.stage3_years_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"acelera_factor", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.accelerate = v; }},
    {"trozo_ha", "hectareas", 1, 1000, false, [](MP& p, Fixed v) { p.patch_ha = v; }},
    {"trozos_max", "trozos", 1, 6, true, [](MP& p, Fixed v) { p.patches_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"carga_freno", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.brake_load = v; }},
    {"carga_freno_cabras", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.brake_goats = v; }},
    {"carga_vecino", "cabezas_ha", 0, 10, false, [](MP& p, Fixed v) { p.neighbour_load = v; }},
    {"rozadores", "personas", 1, 8, true, [](MP& p, Fixed v) { p.clearers = static_cast<std::int32_t>(v.floor_int()); }},
    {"rozar_edad_min", "anios", 6, 40, true, [](MP& p, Fixed v) { p.clear_age_min = static_cast<std::int32_t>(v.floor_int()); }},
    {"rozar_edad_max", "anios", 30, 100, true, [](MP& p, Fixed v) { p.clear_age_max = static_cast<std::int32_t>(v.floor_int()); }},
    {"jornadas_ha_1", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[1] = v; }},
    {"jornadas_ha_2", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[2] = v; }},
    {"jornadas_ha_3", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[3] = v; }},
    {"jornadas_ha_4", "jornadas", 0, 500, false, [](MP& p, Fixed v) { p.days_per_ha[4] = v; }},
    {"cosecha_etapa1", "proporcion", 0, 1, false, [](MP& p, Fixed v) { p.first_harvest = v; }},
    {"pasto_etapa_0", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[0] = v; }},
    {"pasto_etapa_1", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[1] = v; }},
    {"pasto_etapa_2", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[2] = v; }},
    {"pasto_etapa_3", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture[3] = v; }},
    {"pasto_castro_min", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture_min = v; }},
    {"pasto_castro_max", "proporcion", 0, 2, false, [](MP& p, Fixed v) { p.pasture_max = v; }},
    {"senda_abierta_dias", "dias", 1, 31, true, [](MP& p, Fixed v) { p.path_open_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_tapada_dias", "dias", 31, 3650, true, [](MP& p, Fixed v) { p.path_covered_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_cerrada_dias", "dias", 31, 7300, true, [](MP& p, Fixed v) { p.path_closed_days = static_cast<std::int32_t>(v.floor_int()); }},
    {"senda_bosque_factor", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_wood_factor = v; }},
    {"senda_factor_estrecha", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kNarrow] = v; }},
    {"senda_factor_tapada", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kCovered] = v; }},
    {"senda_factor_cerrada", "proporcion", 1, 5, false, [](MP& p, Fixed v) { p.path_factor[kClosed] = v; }},
};

constexpr std::uint64_t kStreamTag = 0x4D4F4E5400000000ULL;  // "MONT"
constexpr std::uint64_t kPurposeScrub = 1;                   // the stage-3 threshold of a node

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::uint64_t node_key(std::uint8_t kind, std::uint8_t site, std::uint8_t index) {
    return std::uint64_t{kind} << 16 | std::uint64_t{site} << 8 | index;
}

bool lives_in(std::span<const Person> all, PersonId id, SettlementId home) {
    return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == home;
}

}  // namespace

// ------------------------------------------------------------------ data

std::string MountainData::patch_name(std::size_t index, std::size_t count) const {
    if (count <= 1) return {};
    if (count == 2) return index < 2 ? names_two[index] : std::string();
    if (count == 3) return index < 3 ? names_three[index] : std::string();
    if (index + 1 == count) return names_many[5];  // "de arriba", always the last
    return index < 5 ? names_many[index] : std::string();
}

MountainLoadResult mountain_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "monte") return fail("expected \"esquema\": \"monte\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");
    MountainData data;
    data.params.path_factor[kOpen] = Fixed::one();
    std::array<bool, std::size(kParameters)> seen{};
    std::array<bool, kSpeciesIds.size()> species{};
    bool months = false;
    bool names = false;
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string kind = text_of(r.find("tipo"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        h = mix_text(mix_text(h, id), kind);
        if (kind == "parametro") {
            std::size_t slot = std::size(kParameters);
            for (std::size_t p = 0; p < std::size(kParameters); ++p) {
                if (kParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kParameters)) return fail(where + ": unknown parameter");
            if (seen[slot]) return fail(where + ": repeated parameter");
            seen[slot] = true;
            const ParamDef& def = kParameters[slot];
            if (text_of(r.find("unidad")) != def.unit) return fail(where + ": \"unidad\" must be \"" + std::string(def.unit) + "\"");
            const json::Value* value = r.find("valor");
            std::optional<Fixed> v;
            if (value != nullptr && def.integer) {
                const std::optional<std::int64_t> n = value->as_int();
                if (n && *n >= def.lo && *n <= def.hi) v = Fixed::from_int(static_cast<std::int32_t>(*n));
            } else if (value != nullptr) {
                v = value->as_fixed();
                if (v && (*v < Fixed::from_int(def.lo) || *v > Fixed::from_int(def.hi))) v.reset();
            }
            if (!v) return fail(where + ": \"valor\" must be " + (def.integer ? "an integer" : "a number") + " in its range");
            def.set(data.params, *v);
            h = hash_mix(h, static_cast<std::uint64_t>(v->raw()));
        } else if (kind == "meses") {
            if (id != "meses_rozar" || months) return fail(where + ": only one \"meses\" record, meses_rozar");
            months = true;
            const json::Value* list = r.find("meses");
            if (list == nullptr || !list->is_array() || list->size() == 0) return fail(where + ": \"meses\" must be a list of months 1-12");
            for (const json::Value& m : list->items()) {
                const std::optional<std::int64_t> n = m.as_int();
                if (!n || *n < 1 || *n > 12) return fail(where + ": \"meses\" must be a list of months 1-12");
                data.clear_months = static_cast<std::uint16_t>(data.clear_months | (1U << (*n - 1)));
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
        } else if (kind == "especie_monte") {
            const auto it = std::find(kSpeciesIds.begin(), kSpeciesIds.end(), id);
            if (it == kSpeciesIds.end()) return fail(where + ": unknown species");
            const auto k = static_cast<std::size_t>(it - kSpeciesIds.begin());
            if (species[k]) return fail(where + ": repeated species");
            species[k] = true;
            const json::Value* head = r.find("cabeza");
            const json::Value* brake = r.find("freno");
            const std::optional<Fixed> hv = head != nullptr ? head->as_fixed() : std::nullopt;
            const std::optional<Fixed> bv = brake != nullptr ? brake->as_fixed() : std::nullopt;
            if (!hv || !bv || *hv < Fixed::zero() || *hv > Fixed::from_int(5) || *bv < Fixed::zero() ||
                *bv > Fixed::from_int(5)) {
                return fail(where + ": \"cabeza\" and \"freno\" must be numbers 0-5");
            }
            if (k < food_code::kSpecies) {
                data.head[k] = *hv;
                data.brake[k] = *bv;
            } else {
                data.horse_head = *hv;
                data.horse_brake = *bv;
            }
            h = hash_mix(hash_mix(h, static_cast<std::uint64_t>(hv->raw())), static_cast<std::uint64_t>(bv->raw()));
        } else if (kind == "nombres_trozo") {
            if (id != "nombres_trozo" || names) return fail(where + ": only one \"nombres_trozo\" record");
            names = true;
            const auto read = [&](const char* key, auto& out) {
                const json::Value* list = r.find(key);
                if (list == nullptr || !list->is_array() || list->size() != out.size()) return false;
                for (std::size_t k = 0; k < out.size(); ++k) {
                    out[k] = text_of(&list->items()[k]);
                    if (out[k].empty() || out[k].size() > 64) return false;
                    h = mix_text(h, out[k]);
                }
                return true;
            };
            if (!read("dos", data.names_two) || !read("tres", data.names_three) || !read("muchos", data.names_many)) {
                return fail(where + ": \"dos\", \"tres\" and \"muchos\" must have 2, 3 and 6 names");
            }
        } else {
            return fail(where + ": unknown \"tipo\"");
        }
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter " + std::string(kParameters[p].id));
    }
    for (std::size_t k = 0; k < species.size(); ++k) {
        if (!species[k]) return fail("missing species " + std::string(kSpeciesIds[k]));
    }
    if (!months) return fail("missing meses_rozar");
    if (!names) return fail("missing nombres_trozo");
    const MountainParams& p = data.params;
    if (p.stage1_days >= p.stage2_days) return fail("etapa1_dias must be < etapa2_dias");
    if (p.stage3_years_min > p.stage3_years_max) return fail("etapa3_anios_min must be <= etapa3_anios_max");
    if (p.stage3_years_min * kDaysPerYear <= p.stage2_days) return fail("etapa 3 must come after etapa 2");
    if (p.accelerate <= Fixed::zero()) return fail("acelera_factor must be > 0");
    if (p.clear_age_min > p.clear_age_max) return fail("rozar_edad_min must be <= rozar_edad_max");
    if (p.pasture_min > p.pasture_max) return fail("pasto_castro_min must be <= pasto_castro_max");
    if (p.path_covered_days >= p.path_closed_days) return fail("senda_tapada_dias must be < senda_cerrada_dias");
    if (p.path_factor[kNarrow] > p.path_factor[kCovered] || p.path_factor[kCovered] > p.path_factor[kClosed]) {
        return fail("senda_factor_* must go up");
    }
    if (p.brake_goats > p.brake_load) return fail("carga_freno_cabras must be <= carga_freno");
    data.fingerprint = h;
    MountainLoadResult result;
    result.data = std::move(data);
    return result;
}

MountainLoadResult load_mountain(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        MountainLoadResult r;
        r.error = path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                  parsed.error.message;
        return r;
    }
    MountainLoadResult result = mountain_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

MountainSystem::MountainSystem(MountainData data, const ZonesSystem* zones, const AgendaSystem* agenda,
                               const FoodSystem* food, const NeedsSystem* needs, const DemographySystem* demography)
    : data_(std::move(data)), zones_(zones), agenda_(agenda), food_(food), needs_(needs), demography_(demography) {
    if (agenda_ != nullptr) {
        const Activity* clear = agenda_->data().find_activity("rozar");
        if (clear != nullptr) clear_activity_ = static_cast<std::uint8_t>(clear - agenda_->data().activities.data());
    }
    for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
        if (month_of(d) == 9 && day_of_month(d) == 1) october_doy_ = d;
    }
    build_nodes();
}

void MountainSystem::build_nodes() {
    patches_.clear();
    fields_.clear();
    paths_.clear();
    sites_.clear();
    if (zones_ == nullptr || agenda_ == nullptr) return;
    const ZonesData& zd = zones_->data();
    const AgendaPlace* mountain = agenda_->data().find_place("pasto_monte");
    const AgendaPlace* wood = agenda_->data().find_place("bosque");
    const auto place_code = [&](const AgendaPlace* p) {
        return p != nullptr ? static_cast<std::int32_t>(p - agenda_->data().places.data()) : -1;
    };
    const std::int32_t mountain_place = place_code(mountain);
    const std::int32_t wood_place = place_code(wood);
    wood_place_ = wood_place >= 0 ? static_cast<std::uint8_t>(wood_place) : 0xFF;
    const MountainParams& p = data_.params;
    for (std::size_t s = 0; s < zd.sites.size() && s < 255; ++s) {
        const ZoneSite& site = zd.sites[s];
        const auto code = static_cast<std::uint8_t>(s);
        if (site.place == mountain_place || site.place == wood_place) {
            // min(trozos_max, ceil(hectares / trozo_ha)), at least one.
            std::int64_t n = p.patch_ha > Fixed::zero() ? (site.hectares / p.patch_ha).floor_int() : 1;
            if (p.patch_ha > Fixed::zero() && Fixed::from_int(static_cast<std::int32_t>(n)) * p.patch_ha < site.hectares) ++n;
            n = std::clamp<std::int64_t>(n, 1, p.patches_max);
            for (std::int64_t i = 0; i < n; ++i) {
                MountainPatch patch;
                patch.kind = site.place == mountain_place ? kPatch : kWood;
                patch.site = code;
                patch.index = static_cast<std::uint8_t>(i);
                patch.count = static_cast<std::uint8_t>(n);
                patches_.push_back(patch);
            }
        }
        if (((site.kinds >> zone_code::kField) & 1U) != 0) {
            const std::int32_t n = zones_->fields_fit(code);
            for (std::int32_t i = 0; i < n && i < 255; ++i) {
                MountainField f;
                f.site = code;
                f.index = static_cast<std::uint8_t>(i);
                fields_.push_back(f);
            }
        }
        MountainPath path;
        path.site = code;
        paths_.push_back(path);
        sites_.emplace_back();
    }
}

std::int32_t MountainSystem::scrub_days(const World& world, std::uint8_t kind, std::uint8_t site, std::uint8_t index) const {
    const MountainParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeScrub, node_key(kind, site, index), 0));
    std::int64_t days = rng.uniform_int(std::int64_t{p.stage3_years_min} * kDaysPerYear,
                                        std::int64_t{p.stage3_years_max} * kDaysPerYear);
    const ZonesData& zd = zones_->data();
    if (site < zd.sites.size() && zd.sites[site].accelerates) {
        days = (Fixed::from_int(static_cast<std::int32_t>(days)) * p.accelerate).floor_int();
    }
    // Never before stage 2 ends (a very fast site still goes through it).
    return static_cast<std::int32_t>(std::max<std::int64_t>(days, p.stage2_days + 1));
}

void MountainSystem::ensure_thresholds(const World& world) {
    if (patch_scrub_.size() == patches_.size() && field_scrub_.size() == fields_.size()) return;
    patch_scrub_.clear();
    field_scrub_.clear();
    for (const MountainPatch& p : patches_) patch_scrub_.push_back(scrub_days(world, p.kind, p.site, p.index));
    for (const MountainField& f : fields_) field_scrub_.push_back(scrub_days(world, kField, f.site, f.index));
}

std::int32_t MountainSystem::field_scrub(std::size_t i) const noexcept {
    return i < field_scrub_.size() ? field_scrub_[i] : data_.params.stage3_years_max * kDaysPerYear;
}

std::int32_t MountainSystem::patch_scrub(std::size_t i) const noexcept {
    return i < patch_scrub_.size() ? patch_scrub_[i] : data_.params.stage3_years_max * kDaysPerYear;
}

std::uint8_t MountainSystem::stage(std::int32_t days, std::int32_t scrub) const noexcept {
    if (days >= scrub) return kScrub;
    if (days >= data_.params.stage2_days) return kGorse;
    if (days >= data_.params.stage1_days) return kBramble;
    return kWorked;
}

std::uint8_t MountainSystem::patch_stage(const World& world, const MountainPatch& p) const {
    if (p.kind == kWood) return kWorked;  // fixed in M1 («monte 2»)
    return stage(p.days, scrub_days(world, p.kind, p.site, p.index));
}

std::uint8_t MountainSystem::field_stage(const World& world, const MountainField& f) const {
    return stage(f.days, scrub_days(world, kField, f.site, f.index));
}

std::uint8_t MountainSystem::path_state(const MountainPath& p, std::int64_t today) const noexcept {
    const MountainParams& m = data_.params;
    if (p.this_month >= m.path_open_days || p.last_month >= m.path_open_days) return kOpen;
    const std::int64_t idle = today - p.last_walked;
    if (idle < m.path_covered_days) return kNarrow;
    std::int64_t closed = m.path_closed_days;
    const ZonesData& zd = zones_->data();
    if (p.site < zd.sites.size() && zd.sites[p.site].place == wood_place_) {
        closed = (Fixed::from_int(static_cast<std::int32_t>(closed)) * m.path_wood_factor).floor_int();
    }
    return idle < closed ? kCovered : kClosed;
}

Fixed MountainSystem::path_factor(std::uint8_t site) const noexcept {
    if (!enabled_ || site >= paths_.size()) return Fixed::one();
    return data_.params.path_factor[path_state(paths_[site], last_day_)];
}

std::int32_t MountainSystem::path_minutes(SettlementId settlement, std::uint8_t site, std::int32_t minutes) const noexcept {
    if (!enabled_for(settlement) || site >= paths_.size()) return minutes;
    const std::uint8_t state = path_state(paths_[site], last_day_);
    if (state == kOpen) return minutes;
    return static_cast<std::int32_t>((Fixed::from_int(minutes) * data_.params.path_factor[state]).round_int());
}

Fixed MountainSystem::site_pasture(const World& world, std::uint8_t site) const {
    Fixed sum;
    std::int32_t n = 0;
    for (const MountainPatch& p : patches_) {
        if (p.site != site || p.kind != kPatch) continue;
        sum += data_.params.pasture[patch_stage(world, p)];
        ++n;
    }
    return n > 0 ? sum / Fixed::from_int(n) : data_.params.pasture[kWorked];
}

std::optional<std::size_t> MountainSystem::field_of(PersonId member) const noexcept {
    if (agenda_ == nullptr || member == kNobody) return std::nullopt;
    const PersonId house = agenda_->household_of(member);
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        if (fields_[i].owner == kNobody) continue;
        if (fields_[i].owner == member || (house != kNobody && agenda_->household_of(fields_[i].owner) == house)) return i;
    }
    return std::nullopt;
}

void MountainSystem::clear_jobs(std::int32_t month, std::vector<ClearJob>& out) const {
    out.clear();
    if (!enabled_ || month < 0 || month > 11 || ((data_.clear_months >> month) & 1U) == 0) return;
    const ZonesData& zd = zones_->data();
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        const MountainField& f = fields_[i];
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.done >= f.need) continue;
        ClearJob job;
        job.owner = f.owner;
        job.place = zd.sites[f.site].place;
        job.field = static_cast<std::uint8_t>(i);
        job.people = static_cast<std::uint8_t>(data_.params.clearers);
        out.push_back(job);
    }
}

Fixed MountainSystem::field_open_share(SettlementId settlement, std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return Fixed::one();
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || f.need <= Fixed::zero()) continue;
        if (std::find(members.begin(), members.end(), f.owner) == members.end()) continue;
        return std::clamp(f.done / f.need, Fixed::zero(), Fixed::one());
    }
    return Fixed::one();
}

bool MountainSystem::winter_grace(const World& world, SettlementId settlement,
                                  std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return false;
    // From 1 October to 31 December (the winter sowing of this autumn), a
    // field taken since this year's 1 October.
    const std::int32_t doy = world.date().day_of_year;
    if (doy < october_doy_) return false;
    const std::int64_t october = world.days_elapsed() - (doy - october_doy_);
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.taken_stage < kGorse || f.taken_day < october) continue;
        if (std::find(members.begin(), members.end(), f.owner) != members.end()) return true;
    }
    return false;
}

Fixed MountainSystem::harvest_factor(SettlementId settlement, std::span<const PersonId> members) const noexcept {
    if (!enabled_for(settlement)) return Fixed::one();
    for (const MountainField& f : fields_) {
        if (f.owner == kNobody || !f.first_short) continue;
        if (std::find(members.begin(), members.end(), f.owner) != members.end()) return data_.params.first_harvest;
    }
    return Fixed::one();
}

Fixed MountainSystem::pasture_factor(SettlementId settlement) const noexcept {
    return enabled_for(settlement) ? pasture_ : Fixed::one();
}

void MountainSystem::take(MountainField& f, std::size_t i, PersonId owner) {
    f.owner = owner;
    f.done = Fixed::zero();
    f.need = Fixed::zero();
    const std::uint8_t st = stage(f.days, field_scrub(i));
    f.first_short = st == kBramble;
    f.taken_day = last_day_;
    f.taken_stage = st;
    if (st >= kGorse) f.need = data_.params.days_per_ha[st] * zones_->data().params.field_ha;
}

void MountainSystem::release(MountainField& f) {
    f.owner = kNobody;
    f.need = Fixed::zero();
    f.done = Fixed::zero();
    f.first_short = false;
    f.taken_day = -1;
    f.taken_stage = 0;
}

std::optional<std::size_t> MountainSystem::best_free(const World& /*world*/, std::optional<std::uint8_t> site) const {
    // The field with the lowest counter; a tie, the nearest site, then the lowest index.
    const ZonesData& zd = zones_->data();
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        const MountainField& f = fields_[i];
        if (f.owner != kNobody || (site && f.site != *site)) continue;
        if (!best) {
            best = i;
            continue;
        }
        const MountainField& b = fields_[*best];
        if (f.days < b.days || (f.days == b.days && zd.sites[f.site].minutes < zd.sites[b.site].minutes)) best = i;
    }
    return best;
}

bool MountainSystem::enable(World& world, SettlementId settlement) {
    if (enabled_ || zones_ == nullptr || agenda_ == nullptr || !zones_->enabled_for(settlement) ||
        world.settlements().find(settlement) == nullptr) {
        return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = world.days_elapsed();
    last_day_ = enabled_day_;
    pasture_ = Fixed::one();
    grazed_ = 0;
    ensure_thresholds(world);
    const ZonesData& zd = zones_->data();
    for (MountainPatch& p : patches_) p.days = zd.sites[p.site].idle_years * kDaysPerYear;
    for (MountainField& f : fields_) {
        release(f);
        f.days = 3 * kDaysPerYear;  // P816: the free fields, mountain to open (stage 2)
    }
    for (MountainPath& p : paths_) {
        // Open at the founding: the group walked them from Alto do Castro (ADR 0075).
        p.last_walked = enabled_day_;
        p.this_month = static_cast<std::uint8_t>(std::min(255, data_.params.path_open_days));
        p.last_month = p.this_month;
    }
    // The founding houses' fields (P816): cleared with the history before, at 0.
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement || agenda_->household_of(id) != id) continue;
        std::optional<std::uint8_t> zone_site;
        for (const Zone& z : zones_->zones()) {
            if (z.open && z.kind == zone_code::kField && z.settlement == settlement && z.owner != kNobody &&
                agenda_->household_of(z.owner) == id) {
                zone_site = z.site;
                break;
            }
        }
        std::optional<std::size_t> i = zone_site ? best_free(world, zone_site) : std::nullopt;
        if (!i) i = best_free(world, std::nullopt);
        if (!i) break;
        fields_[*i].days = 0;
        take(fields_[*i], *i, id);
    }
    return true;
}

void MountainSystem::set_field_for_test(World& world, std::size_t field, PersonId owner, std::int32_t days) {
    if (!enabled_ || field >= fields_.size() || owner == kNobody || days < 0) return;
    ensure_thresholds(world);
    if (const std::optional<std::size_t> have = field_of(owner)) release(fields_[*have]);
    fields_[field].days = days;
    take(fields_[field], field, owner);
}

// Owners that died or left: their partner in the castro, else their child in
// the castro with the lowest id whose house has no field; else the field is
// free. Then a house with two fields keeps the more open one (the lower counter).
void MountainSystem::keep_owners(World& world) {
    const std::span<const Person> all = world.people().all();
    for (MountainField& f : fields_) {
        if (f.owner == kNobody || lives_in(all, f.owner, settlement_)) continue;
        PersonId heir = demography_ != nullptr ? demography_->partner_of(f.owner) : kNobody;
        if (!lives_in(all, heir, settlement_)) {
            heir = kNobody;
            for (const PersonId id : world.people().living()) {
                const Person& p = all[id - 1];
                if (p.home != settlement_ || (p.mother != f.owner && p.father != f.owner)) continue;
                if (field_of(id)) continue;
                heir = id;
                break;
            }
        }
        if (heir == kNobody) {
            release(f);
        } else {
            f.owner = heir;
        }
    }
    std::array<PersonId, 64> houses{};
    const std::size_t n = std::min<std::size_t>(fields_.size(), houses.size());
    for (std::size_t a = 0; a < n; ++a) {
        houses[a] = fields_[a].owner != kNobody ? agenda_->household_of(fields_[a].owner) : kNobody;
    }
    for (std::size_t a = 0; a < n; ++a) {
        if (houses[a] == kNobody || fields_[a].owner == kNobody) continue;
        for (std::size_t b = a + 1; b < n; ++b) {
            if (fields_[b].owner == kNobody || houses[b] != houses[a]) continue;
            const bool keep_a = fields_[a].days <= fields_[b].days;
            release(fields_[keep_a ? b : a]);
            if (!keep_a) break;
        }
    }
}

// The first day of a month: last month's load of each pasture site, its
// brake, and the castro's pasture factor (P814, P818).
void MountainSystem::monthly(World& world) {
    const ZonesData& zd = zones_->data();
    const MountainParams& p = data_.params;
    Fixed heads_eq;
    Fixed goats_eq;
    if (food_ != nullptr && food_->enabled_for(settlement_)) {
        const HerdView view = food_->herd_view(world, settlement_);
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            heads_eq += view.heads[k] * data_.head[k];
            goats_eq += view.heads[k] * data_.brake[k];
        }
    }
    std::int64_t total = 0;
    for (const MountainSite& s : sites_) total += s.herd;
    // The month that ended (0 = January). The mean is that of the months of
    // the last 12 with the herd out (anywhere): stabled, the brake holds.
    const auto ended = static_cast<std::size_t>((month_of(world.date().day_of_year) + 11) % 12);
    if (total > 0) {
        grazed_ = static_cast<std::uint16_t>(grazed_ | (1U << ended));
    } else {
        grazed_ = static_cast<std::uint16_t>(grazed_ & ~(1U << ended));
    }
    const auto grazed = static_cast<std::int32_t>(std::popcount(static_cast<unsigned>(grazed_)));
    Fixed weighted;
    for (std::size_t s = 0; s < sites_.size(); ++s) {
        MountainSite& site = sites_[s];
        const ZoneSite& z = zd.sites[s];
        const Fixed share = total > 0 ? Fixed::ratio(site.herd, total) : Fixed::zero();
        site.month_load[ended] = z.hectares > Fixed::zero() ? heads_eq * share / z.hectares : Fixed::zero();
        site.month_goats[ended] = z.hectares > Fixed::zero() ? goats_eq * share / z.hectares : Fixed::zero();
        Fixed load;
        Fixed goats;
        for (std::size_t m = 0; m < 12; ++m) {
            if (((static_cast<unsigned>(grazed_) >> m) & 1U) == 0) continue;
            load += site.month_load[m];
            goats += site.month_goats[m];
        }
        site.load = grazed > 0 ? load / Fixed::from_int(grazed) : Fixed::zero();
        site.goats = grazed > 0 ? goats / Fixed::from_int(grazed) : Fixed::zero();
        if (z.shared_with != 0) site.load += p.neighbour_load;
        site.brake = site.load >= p.brake_load ? (site.goats >= p.brake_goats ? kBrakeStage1 : kBrakeStage2) : kNoBrake;
        if (site.herd > 0) weighted += site_pasture(world, static_cast<std::uint8_t>(s)) * Fixed::ratio(site.herd, total);
        site.herd_last = site.herd;
        site.herd = 0;
    }
    if (total > 0) pasture_ = std::clamp(weighted, p.pasture_min, p.pasture_max);
}

void MountainSystem::on_day(World& world) {
    if (!enabled_) return;
    ensure_thresholds(world);
    const std::int64_t today = world.days_elapsed();
    last_day_ = today;
    const std::int32_t doy = world.date().day_of_year;
    const std::int32_t month = month_of(doy);
    const bool first = day_of_month(doy) == 1;
    const MountainParams& p = data_.params;
    const std::span<const Person> all = world.people().all();
    const ZonesData& zd = zones_->data();

    // ---- the month that ends: loads, brakes, pasture; the paths' months
    if (first) {
        monthly(world);
        for (MountainPath& path : paths_) {
            path.last_month = path.this_month;
            path.this_month = 0;
        }
    }

    // ---- who was on each site today
    const std::span<const ZonesSystem::SiteDay> days = zones_->site_days(settlement_);
    std::uint32_t walked = 0;  // bit s: site s walked today
    for (std::size_t s = 0; s < days.size() && s < sites_.size() && s < 32; ++s) {
        if (days[s].slots > 0) walked |= 1U << s;
        sites_[s].herd += days[s].herd;
    }
    // Whoever cleared a field today (the agenda's clearers, still at it).
    for (const AgendaSystem::Clearer& c : agenda_->clearers()) {
        const SlotPlan* plan = agenda_->plan(c.person, agenda_code::kMorning);
        if (plan == nullptr || plan->activity != clear_activity_ || c.field >= fields_.size()) continue;
        MountainField& f = fields_[c.field];
        if (f.owner == kNobody || f.need <= Fixed::zero()) continue;
        Fixed factor = food_ != nullptr ? food_->work_factor(c.person) : Fixed::one();
        if (needs_ != nullptr) factor = factor * needs_->work_factor(world, c.person, agenda_code::kMorning);
        const Fixed half = Fixed::from_raw(factor.raw() / 2);
        f.done += half;
        cleared_total_ += half;
        ++clear_slots_;
        if (f.site < 32) walked |= 1U << f.site;
    }
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        MountainField& f = fields_[i];
        if (f.owner == kNobody || f.need <= Fixed::zero() || f.done < f.need) continue;
        // Cleared: open, and worked today (P813).
        f.need = Fixed::zero();
        f.done = Fixed::zero();
        f.days = 0;
        f.first_short = false;
        world.record_event(event_kind::kCleared, f.owner, settlement_, mountain_value::pack(kField, f.site, f.index, kWorked));
    }

    // ---- the fields' houses
    keep_owners(world);
    // A house with a field zone has its field on that zone's site.
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.kind != zone_code::kField || z.settlement != settlement_ || !lives_in(all, z.owner, settlement_)) continue;
        const std::optional<std::size_t> have = field_of(z.owner);
        if (have && fields_[*have].site == z.site) continue;
        const std::optional<std::size_t> i = best_free(world, z.site);
        if (!i) continue;
        if (have) release(fields_[*have]);
        take(fields_[*i], *i, z.owner);
    }
    // Every 1 October, a house without one takes the best free field (P815).
    if (month == 9 && first) {
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home != settlement_ || agenda_->household_of(id) != id || field_of(id)) continue;
            const std::optional<std::size_t> i = best_free(world, std::nullopt);
            if (!i) break;
            take(fields_[*i], *i, id);
        }
    }

    // ---- the counters
    const bool food_on = food_ != nullptr && food_->enabled_for(settlement_);
    const FoodParams* fp = food_on ? &food_->data().params : nullptr;
    const bool sowing = fp != nullptr && (doy == fp->day_sow_beans || doy == fp->day_sow_millets || doy == fp->day_sow_winter);
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        MountainField& f = fields_[i];
        bool worked = sowing && f.owner != kNobody && (f.need <= Fixed::zero() || f.done > Fixed::zero());
        if (food_on && f.owner != kNobody) {
            const PersonId house = agenda_->household_of(f.owner);
            for (const FoodSystem::Harvested& h : food_->harvested_today()) {
                if (h.house != house) continue;
                worked = true;
                f.first_short = false;  // the first harvest is in
            }
        }
        if (worked) {
            f.days = 0;
            continue;
        }
        if (f.days < INT32_MAX) ++f.days;
        const std::int32_t scrub = field_scrub(i);
        if (f.days == p.stage2_days || f.days == scrub) {
            const std::uint8_t st = stage(f.days, scrub);
            world.record_event(event_kind::kMountainStage, f.owner, settlement_, mountain_value::pack(kField, f.site, f.index, st));
            // A field of a house that closes: it has to be cleared again.
            if (f.owner != kNobody && f.need <= Fixed::zero()) {
                f.need = p.days_per_ha[st] * zd.params.field_ha;
                f.done = Fixed::zero();
            }
        }
    }
    for (std::size_t i = 0; i < patches_.size(); ++i) {
        MountainPatch& patch = patches_[i];
        if (patch.kind != kPatch) continue;
        const std::int32_t scrub = patch_scrub(i);
        const std::uint8_t brake = sites_[patch.site].brake;
        const std::int32_t cap = brake == kBrakeStage1 ? p.stage2_days - 1 : brake == kBrakeStage2 ? scrub - 1 : INT32_MAX;
        if (patch.days >= cap) continue;  // the cattle keep it (it never goes back)
        ++patch.days;
        if (patch.days == p.stage2_days || patch.days == scrub) {
            world.record_event(event_kind::kMountainStage, kNobody, settlement_,
                               mountain_value::pack(kPatch, patch.site, patch.index, stage(patch.days, scrub)));
        }
    }
    // ---- the paths
    for (MountainPath& path : paths_) {
        if (path.site < 32 && ((walked >> path.site) & 1U) != 0) {
            path.last_walked = today;
            if (path.this_month < 255) ++path.this_month;
            continue;
        }
        const std::uint8_t now = path_state(path, today);
        const std::uint8_t before = path_state(path, today - 1);
        if (now != before && (now == kCovered || now == kClosed)) {
            world.record_event(event_kind::kMountainStage, kNobody, settlement_, mountain_value::pack(kPath, path.site, 0, now));
        }
    }
}

// ------------------------------------------------------------------ hash and save

std::uint64_t MountainSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, data_.fingerprint);
    h = hash_mix(h, enabled_ ? 1 : 0);
    h = hash_mix(h, settlement_);
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(last_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(pasture_.raw()));
    h = hash_mix(h, static_cast<std::uint64_t>(cleared_total_.raw()));
    h = hash_mix(h, static_cast<std::uint64_t>(clear_slots_));
    for (const MountainPatch& p : patches_) h = hash_mix(h, static_cast<std::uint64_t>(p.days));
    for (const MountainField& f : fields_) {
        h = hash_mix(h, static_cast<std::uint64_t>(f.days));
        h = hash_mix(h, f.owner);
        h = hash_mix(h, static_cast<std::uint64_t>(f.need.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(f.done.raw()));
        h = hash_mix(h, f.first_short ? 1 : 0);
        h = hash_mix(h, static_cast<std::uint64_t>(f.taken_day));
        h = hash_mix(h, f.taken_stage);
    }
    for (const MountainPath& p : paths_) {
        h = hash_mix(h, static_cast<std::uint64_t>(p.last_walked));
        h = hash_mix(h, p.this_month);
        h = hash_mix(h, p.last_month);
    }
    for (const MountainSite& s : sites_) {
        h = hash_mix(h, static_cast<std::uint64_t>(s.herd));
        h = hash_mix(h, static_cast<std::uint64_t>(s.herd_last));
        h = hash_mix(h, s.brake);
        h = hash_mix(h, static_cast<std::uint64_t>(s.load.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(s.goats.raw()));
        for (std::size_t m = 0; m < 12; ++m) {
            h = hash_mix(h, static_cast<std::uint64_t>(s.month_load[m].raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(s.month_goats[m].raw()));
        }
    }
    h = hash_mix(h, grazed_);
    return h;
}

namespace {
constexpr std::uint8_t kSaveVersion = 1;
}

void MountainSystem::save(Writer& out) const {
    if (!enabled_) return;  // off: an empty block, like the other add-ons
    out.u8(kSaveVersion);
    out.u64(data_.fingerprint);
    out.u32(settlement_);
    out.i64(enabled_day_);
    out.i64(last_day_);
    out.i64(pasture_.raw());
    out.i64(cleared_total_.raw());
    out.i64(clear_slots_);
    out.u16(grazed_);
    out.u32(static_cast<std::uint32_t>(patches_.size()));
    for (const MountainPatch& p : patches_) out.i32(p.days);
    out.u32(static_cast<std::uint32_t>(fields_.size()));
    for (const MountainField& f : fields_) {
        out.i32(f.days);
        out.u32(f.owner);
        out.i64(f.need.raw());
        out.i64(f.done.raw());
        out.boolean(f.first_short);
    }
    out.u32(static_cast<std::uint32_t>(paths_.size()));
    for (const MountainPath& p : paths_) {
        out.i64(p.last_walked);
        out.u8(p.this_month);
        out.u8(p.last_month);
    }
    out.u32(static_cast<std::uint32_t>(sites_.size()));
    for (const MountainSite& s : sites_) {
        out.i32(s.herd);
        out.i32(s.herd_last);
        out.u8(s.brake);
        out.i64(s.load.raw());
        out.i64(s.goats.raw());
        for (std::size_t m = 0; m < 12; ++m) {
            out.i64(s.month_load[m].raw());
            out.i64(s.month_goats[m].raw());
        }
    }
    // Part 2 (P983): the day each field was taken and its stage then. A block
    // without it (before P983) loads with no grace.
    out.u8(2);
    for (const MountainField& f : fields_) {
        out.i64(f.taken_day);
        out.u8(f.taken_stage);
    }
}

bool MountainSystem::load(Reader& in) {
    build_nodes();
    patch_scrub_.clear();
    field_scrub_.clear();
    if (in.at_end()) {  // off
        enabled_ = false;
        settlement_ = kNoSettlement;
        return true;
    }
    if (in.u8() != kSaveVersion || in.u64() != data_.fingerprint) return false;
    const SettlementId settlement = in.u32();
    const std::int64_t enabled_day = in.i64();
    const std::int64_t last_day = in.i64();
    const Fixed pasture = Fixed::from_raw(in.i64());
    const Fixed cleared = Fixed::from_raw(in.i64());
    const std::int64_t slots = in.i64();
    const std::uint16_t grazed = in.u16();
    if (grazed >= 1U << 12) return false;
    if (!in.ok() || settlement == kNoSettlement || enabled_day < 0 || last_day < enabled_day || slots < 0 ||
        pasture < Fixed::zero() || pasture > Fixed::from_int(4) || cleared < Fixed::zero()) {
        return false;
    }
    if (in.u32() != patches_.size()) return false;
    for (MountainPatch& p : patches_) {
        p.days = in.i32();
        if (p.days < 0) return false;
    }
    if (in.u32() != fields_.size()) return false;
    for (MountainField& f : fields_) {
        f.days = in.i32();
        f.owner = in.u32();
        f.need = Fixed::from_raw(in.i64());
        f.done = Fixed::from_raw(in.i64());
        f.first_short = in.boolean();
        if (f.days < 0 || f.need < Fixed::zero() || f.done < Fixed::zero() || f.need > Fixed::from_int(100000) ||
            f.done > Fixed::from_int(100000)) {
            return false;
        }
    }
    if (in.u32() != paths_.size()) return false;
    for (MountainPath& p : paths_) {
        p.last_walked = in.i64();
        p.this_month = in.u8();
        p.last_month = in.u8();
        if (p.last_walked < 0 || p.last_walked > last_day) return false;
    }
    if (in.u32() != sites_.size()) return false;
    for (MountainSite& s : sites_) {
        s.herd = in.i32();
        s.herd_last = in.i32();
        s.brake = in.u8();
        s.load = Fixed::from_raw(in.i64());
        s.goats = Fixed::from_raw(in.i64());
        for (std::size_t m = 0; m < 12; ++m) {
            s.month_load[m] = Fixed::from_raw(in.i64());
            s.month_goats[m] = Fixed::from_raw(in.i64());
            if (s.month_load[m] < Fixed::zero() || s.month_goats[m] < Fixed::zero() ||
                s.month_load[m] > Fixed::from_int(1000) || s.month_goats[m] > Fixed::from_int(1000)) {
                return false;
            }
        }
        if (s.herd < 0 || s.herd_last < 0 || s.brake > kBrakeStage2) return false;
    }
    if (!in.ok()) return false;
    for (MountainField& f : fields_) {
        f.taken_day = -1;
        f.taken_stage = 0;
    }
    if (!in.at_end()) {
        if (in.u8() != 2) return false;
        for (MountainField& f : fields_) {
            f.taken_day = in.i64();
            f.taken_stage = in.u8();
            if (f.taken_day < -1 || f.taken_day > last_day || f.taken_stage > kScrub ||
                (f.owner == kNobody && f.taken_day != -1)) {
                return false;
            }
        }
        if (!in.ok()) return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = enabled_day;
    last_day_ = last_day;
    pasture_ = pasture;
    cleared_total_ = cleared;
    clear_slots_ = slots;
    grazed_ = grazed;
    return true;
}

}  // namespace galsim
