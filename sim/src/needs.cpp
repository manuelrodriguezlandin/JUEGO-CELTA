// Needs of every person, stage 1 (ADR 0047). See needs.hpp.

#include "galsim/needs.hpp"

#include <algorithm>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"

namespace galsim {

namespace {

using namespace needs_code;

NeedsLoadResult fail(std::string message) {
    NeedsLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    if (value == nullptr) return false;
    const std::optional<Fixed> parsed = value->as_fixed();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int32_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> parsed = value->as_int();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = static_cast<std::int32_t>(*parsed);
    return true;
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t NeedsParams::*integer;
    Fixed NeedsParams::*fixed;
    Fixed lo;
    Fixed hi;
};

constexpr ParamSlot ip(std::string_view id, std::string_view unit, std::int32_t NeedsParams::*f, std::int32_t lo,
                       std::int32_t hi) {
    return {id, unit, f, nullptr, Fixed::from_int(lo), Fixed::from_int(hi)};
}
constexpr ParamSlot fp(std::string_view id, std::string_view unit, Fixed NeedsParams::*f, Fixed lo, Fixed hi) {
    return {id, unit, nullptr, f, lo, hi};
}

using NP = NeedsParams;
// Twin of NEEDS_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kNeedsParameters[] = {
    fp("nivel_inicial", "puntos", &NP::initial_level, Fixed::lit(50), Fixed::lit(100)),
    fp("coste_hora", "puntos", &NP::cost_per_hour, Fixed::lit(1), Fixed::lit(6)),
    fp("recuperacion_noche", "proporcion", &NP::night_recovery, Fixed::lit(0.2), Fixed::lit(0.9)),
    fp("recuperacion_descanso_hora", "proporcion", &NP::rest_recovery, Fixed::lit(0), Fixed::lit(0.1)),
    fp("coste_menores", "factor", &NP::minor_cost, Fixed::lit(0), Fixed::lit(1)),
    ip("edad_coste_completo", "anios", &NP::full_cost_age, 6, 16),
    fp("umbral_algo", "puntos", &NP::level_some, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_cansada", "puntos", &NP::level_tired, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_muy", "puntos", &NP::level_very, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_agotada", "puntos", &NP::level_exhausted, Fixed::lit(0), Fixed::lit(100)),
    fp("umbral_rinde", "puntos", &NP::level_full_work, Fixed::lit(0), Fixed::lit(100)),
    fp("factor_cansada", "factor", &NP::factor_tired, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_muy", "factor", &NP::factor_very, Fixed::lit(0), Fixed::lit(1)),
    fp("factor_agotada", "factor", &NP::factor_exhausted, Fixed::lit(0), Fixed::lit(1)),
    ip("calidad_menos_muy", "grados", &NP::grades_very, 0, 4),
    ip("calidad_menos_agotada", "grados", &NP::grades_exhausted, 0, 4),
    fp("descanso_peso_cansada", "factor", &NP::rest_weight_tired, Fixed::lit(1), Fixed::lit(10)),
    fp("parte_almuerzo", "proporcion", &NP::breakfast_share, Fixed::lit(0), Fixed::lit(1)),
    fp("noche_bajo_media", "grados", &NP::night_below_mean, Fixed::lit(2), Fixed::lit(8)),
    fp("correccion_epoca", "grados", &NP::epoch_correction, Fixed::lit(-1.5), Fixed::lit(0.5)),
    fp("ola_frio_c", "grados", &NP::cold_spell_c, Fixed::lit(0), Fixed::lit(10)),
    ip("ola_frio_dias", "dias", &NP::cold_spell_days, 1, 30),
    fp("ropa_c", "grados", &NP::clothes_c, Fixed::lit(0), Fixed::lit(8)),
    fp("lecho_c", "grados", &NP::bed_c, Fixed::lit(0), Fixed::lit(5)),
    fp("confort_c", "grados", &NP::comfort_c, Fixed::lit(10), Fixed::lit(20)),
    fp("frio_calidad_k", "factor", &NP::cold_quality_k, Fixed::lit(0), Fixed::lit(0.2)),
    fp("frio_calidad_min", "proporcion", &NP::cold_quality_min, Fixed::lit(0), Fixed::lit(1)),
    ip("umbral_noche_fria", "grados", &NP::cold_night, 1, 15),
    fp("riesgo_muy", "factor", &NP::risk_very, Fixed::lit(1), Fixed::lit(10)),
    fp("riesgo_agotada", "factor", &NP::risk_exhausted, Fixed::lit(1), Fixed::lit(10)),
    fp("riesgo_hambre", "factor", &NP::risk_hunger, Fixed::lit(1), Fixed::lit(10)),
};

constexpr std::string_view kSiteIds[kSites] = {"cabana_acabada", "cabana_habitable", "con_parientes",
                                               "castro_viejo",   "abrigo",           "al_raso"};
constexpr std::string_view kReapActivity = "segar_trillar";

std::string parse(const json::Value& document, const AgendaData& agenda, NeedsData& data) {
    if (text_of(document.find("esquema")) != "necesidades") return "necesidades: expected \"esquema\": \"necesidades\"";
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return "necesidades: missing \"registros\" array";
    std::array<bool, std::size(kNeedsParameters)> seen_param{};
    std::vector<bool> seen_hardness(agenda.activities.size(), false);
    std::array<bool, kSites> seen_site{};
    std::array<bool, 12> seen_month{};
    data.hardness.assign(agenda.activities.size(), Fixed::zero());
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "necesidades: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string type = text_of(r.find("tipo"));
        if (id.empty()) return where + ": missing \"id\"";
        if (type == "parametro") {
            std::size_t slot = std::size(kNeedsParameters);
            for (std::size_t p = 0; p < std::size(kNeedsParameters); ++p) {
                if (kNeedsParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kNeedsParameters)) return where + ": unknown parameter";
            if (seen_param[slot]) return where + ": repeated parameter";
            seen_param[slot] = true;
            const ParamSlot& s = kNeedsParameters[slot];
            if (text_of(r.find("unidad")) != s.unit) return where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"";
            if (s.integer != nullptr) {
                if (!int_in(r.find("valor"), s.lo.floor_int(), s.hi.floor_int(), data.params.*(s.integer))) {
                    return where + ": \"valor\" must be an integer in its range";
                }
            } else if (!fixed_in(r.find("valor"), s.lo, s.hi, data.params.*(s.fixed))) {
                return where + ": \"valor\" must be a number in its range";
            }
        } else if (type == "dureza") {
            const Activity* a = agenda.find_activity(id);
            if (a == nullptr) return where + ": unknown activity";
            const auto code = static_cast<std::size_t>(a - agenda.activities.data());
            if (seen_hardness[code]) return where + ": repeated activity";
            seen_hardness[code] = true;
            if (!fixed_in(r.find("valor"), Fixed::zero(), Fixed::lit(1.5), data.hardness[code])) {
                return where + ": \"valor\" must be in 0..1.5";
            }
        } else if (type == "dormir") {
            std::size_t site = kSites;
            for (std::size_t k = 0; k < kSites; ++k) {
                if (kSiteIds[k] == id) site = k;
            }
            if (site == kSites) return where + ": unknown place to sleep";
            if (seen_site[site]) return where + ": repeated place to sleep";
            seen_site[site] = true;
            SleepSite& s = data.sites[site];
            s.id = id;
            if (!fixed_in(r.find("calidad"), Fixed::zero(), Fixed::one(), s.quality)) {
                return where + ": \"calidad\" must be in 0..1";
            }
            if (!fixed_in(r.find("abrigo_c"), Fixed::zero(), Fixed::from_int(20), s.shelter_c)) {
                return where + ": \"abrigo_c\" must be in 0..20";
            }
            const json::Value* bed = r.find("lecho");
            if (bed == nullptr || !bed->as_bool()) return where + ": \"lecho\" must be true or false";
            s.bed = *bed->as_bool();
            if (!int_in(r.find("camino_min"), 0, 240, s.walk_minutes)) return where + ": \"camino_min\" must be 0..240";
            if (!fixed_in(r.find("camino_dureza"), Fixed::zero(), Fixed::lit(1.5), s.walk_hardness)) {
                return where + ": \"camino_dureza\" must be in 0..1.5";
            }
        } else if (type == "temperatura") {
            std::int32_t month = 0;
            if (!int_in(r.find("mes"), 1, 12, month)) return where + ": \"mes\" must be 1-12";
            const auto m = static_cast<std::size_t>(month - 1);
            if (seen_month[m]) return where + ": repeated month";
            seen_month[m] = true;
            if (!fixed_in(r.find("media_c"), Fixed::from_int(-20), Fixed::from_int(40), data.month_mean_c[m])) {
                return where + ": \"media_c\" must be in -20..40";
            }
        } else {
            return where + ": unknown \"tipo\"";
        }
    }
    for (std::size_t p = 0; p < std::size(kNeedsParameters); ++p) {
        if (!seen_param[p]) return "necesidades: missing parameter " + std::string(kNeedsParameters[p].id);
    }
    for (std::size_t a = 0; a < seen_hardness.size(); ++a) {
        if (!seen_hardness[a]) return "necesidades: missing \"dureza\" of " + agenda.activities[a].id;
    }
    for (std::size_t k = 0; k < kSites; ++k) {
        if (!seen_site[k]) return "necesidades: missing \"dormir\" " + std::string(kSiteIds[k]);
    }
    for (std::size_t m = 0; m < 12; ++m) {
        if (!seen_month[m]) return "necesidades: missing \"temperatura\" of month " + std::to_string(m + 1);
    }
    if (data.hardness[agenda_code::kRest] != Fixed::zero()) return "necesidades: resting must cost nothing";
    const NeedsParams& p = data.params;
    if (!(p.level_some > p.level_tired && p.level_tired > p.level_very && p.level_very > p.level_exhausted)) {
        return "necesidades: umbral_algo > umbral_cansada > umbral_muy > umbral_agotada";
    }
    if (!(p.level_full_work >= p.level_very)) return "necesidades: umbral_rinde must be >= umbral_muy";
    if (!(p.factor_tired >= p.factor_very && p.factor_very >= p.factor_exhausted)) {
        return "necesidades: factor_cansada >= factor_muy >= factor_agotada";
    }
    if (p.grades_very > p.grades_exhausted) return "necesidades: calidad_menos_muy <= calidad_menos_agotada";

    std::uint64_t h = hash_mix(kHashSeed, data.hardness.size());
    for (const Activity& a : agenda.activities) h = mix_text(h, a.id);
    for (const std::string_view id : kSiteIds) h = mix_text(h, id);
    data.fingerprint = h;
    return {};
}

}  // namespace

Fixed NeedsData::night_c(std::int32_t month) const noexcept {
    if (month < 0 || month >= 12) return Fixed::zero();
    return month_mean_c[static_cast<std::size_t>(month)] - params.night_below_mean + params.epoch_correction;
}

NeedsLoadResult needs_from_json(const json::Value& document, const AgendaData& agenda) {
    NeedsData data;
    std::string error = parse(document, agenda, data);
    if (!error.empty()) return fail(std::move(error));
    NeedsLoadResult result;
    result.data = std::move(data);
    return result;
}

NeedsLoadResult load_needs(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    NeedsLoadResult result = needs_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

NeedsSystem::NeedsSystem(NeedsData data, const AgendaSystem* agenda, const FoodSystem* food,
                         const ConstructionSystem* construction)
    : data_(std::move(data)), agenda_(agenda), food_(food), construction_(construction) {
    if (agenda_ != nullptr) {
        const Activity* reap = agenda_->data().find_activity(kReapActivity);
        if (reap != nullptr) reap_activity_ = static_cast<std::uint8_t>(reap - agenda_->data().activities.data());
    }
}

bool NeedsSystem::enabled_for(SettlementId settlement) const noexcept {
    return std::binary_search(settlements_.begin(), settlements_.end(), settlement);
}

void NeedsSystem::seed(PersonId id) {
    if (people_.size() < id) people_.resize(id);
    PersonNeeds& n = people_[id - 1];
    n = PersonNeeds{};
    n.rest = data_.params.initial_level;
    n.evening_level = n.rest;
    n.sleep_quality = Fixed::one();
    n.flags = kTracked;
}

bool NeedsSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement) || enabled_for(settlement)) return false;
    settlements_.insert(std::upper_bound(settlements_.begin(), settlements_.end(), settlement), settlement);
    const People& people = world.people();
    for (const PersonId id : people.living()) {
        if (people.all()[id - 1].home != settlement) continue;
        if (person(id) == nullptr) seed(id);
    }
    return true;
}

const NeedsSystem::PersonNeeds* NeedsSystem::person(PersonId id) const noexcept {
    if (id == kNobody || id > people_.size() || (people_[id - 1].flags & kTracked) == 0) return nullptr;
    return &people_[id - 1];
}

std::optional<Fixed> NeedsSystem::morning_level(PersonId id) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return std::nullopt;
    return n->rest;
}

bool NeedsSystem::slept_away(PersonId id) const noexcept {
    const PersonNeeds* n = person(id);
    return n != nullptr && (n->flags & kSleptAway) != 0;
}

NeedsSystem::DayCosts NeedsSystem::day_costs(std::int32_t month) const noexcept {
    DayCosts c;
    const NeedsParams& p = data_.params;
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        const Fixed hours = Fixed::ratio(agenda_ != nullptr ? agenda_->slot_minutes(s, month) : 0, 60);
        c.cost[s] = hours * p.cost_per_hour;
        c.rest[s] = p.rest_recovery * hours;
    }
    return c;
}

Fixed NeedsSystem::run_day(const World& world, PersonId id, Fixed level, std::size_t until, const DayCosts& costs,
                           const Extras* extras) const noexcept {
    if (agenda_ == nullptr || !agenda_->enabled() || agenda_->planned_day() != world.days_elapsed()) return level;
    const NeedsParams& p = data_.params;
    const Person& who = world.people().all()[id - 1];
    const bool minor = People::age_years(who, world.days_elapsed()) < p.full_cost_age;
    const Fixed hundred = Fixed::from_int(100);
    bool reaps = false;
    for (std::size_t s = 0; s < until && s < agenda_code::kSlots; ++s) {
        const SlotPlan* plan = agenda_->plan(id, s);
        if (plan == nullptr || plan->activity >= data_.hardness.size()) continue;
        if (plan->activity == agenda_code::kRest && s != agenda_code::kEvening) {
            level = level + costs.rest[s] * (hundred - level);
        } else {
            const Fixed cost = data_.hardness[plan->activity] * costs.cost[s];
            level = level - (minor ? cost * p.minor_cost : cost);
            reaps = reaps || (s != agenda_code::kEvening && plan->activity == reap_activity_);
        }
        level = std::clamp(level, Fixed::zero(), hundred);
    }
    if (extras != nullptr) {
        Fixed cost;
        if (reaps) cost = extras->reap_cost;  // hardness 1 (P383)
        cost = cost + extras->walk_cost;
        level = std::clamp(level - (minor ? cost * p.minor_cost : cost), Fixed::zero(), hundred);
    }
    return level;
}

Fixed NeedsSystem::level_at(const World& world, PersonId id, std::size_t slot) const noexcept {
    const PersonNeeds* n = person(id);
    if (n == nullptr) return Fixed::from_int(100);
    return run_day(world, id, n->rest, slot, day_costs(month_of(world.date().day_of_year)), nullptr);
}

Fixed NeedsSystem::factor_for(Fixed level) const noexcept {
    const NeedsParams& p = data_.params;
    if (level >= p.level_full_work) return Fixed::one();
    if (level >= p.level_very) return p.factor_tired;
    if (level >= p.level_exhausted) return p.factor_very;
    return p.factor_exhausted;
}

Fixed NeedsSystem::work_factor(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return Fixed::one();
    return factor_for(level_at(world, id, slot));
}

std::int32_t NeedsSystem::quality_penalty(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return 0;
    const Fixed level = level_at(world, id, slot);
    if (level < data_.params.level_exhausted) return data_.params.grades_exhausted;
    if (level < data_.params.level_very) return data_.params.grades_very;
    return 0;
}

Fixed NeedsSystem::accident_risk(const World& world, PersonId id, std::size_t slot) const noexcept {
    if (person(id) == nullptr) return Fixed::one();
    const NeedsParams& p = data_.params;
    const Fixed level = level_at(world, id, slot);
    Fixed risk = level < p.level_exhausted ? p.risk_exhausted : level < p.level_very ? p.risk_very : Fixed::one();
    if (food_ != nullptr && food_->hunger_of(id) >= food_->data().params.hunger_mid_days) risk = risk * p.risk_hunger;
    return risk;
}

std::size_t NeedsSystem::site_of(PersonId id, SettlementId settlement) const noexcept {
    if (construction_ == nullptr || !construction_->enabled_for(settlement)) return kFinishedHut;
    const ConstructionSystem::PersonState* s = construction_->person(id);
    switch (s != nullptr ? s->housing : build_code::kNoHousing) {
        case build_code::kOwnFinished: return kFinishedHut;
        case build_code::kOwnHabitable: return kHabitableHut;
        case build_code::kWithKin: return kWithKin;
        case build_code::kOldCastro: return kOldCastro;
        default: return kShelter;  // in a shelter, or no housing yet (contract §5.3)
    }
}

void NeedsSystem::on_day(World& world) {
    if (settlements_.empty()) return;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    const std::int32_t month = month_of(doy);
    const NeedsParams& p = data_.params;
    const Fixed hundred = Fixed::from_int(100);
    if (people_.size() < all.size()) people_.resize(all.size());

    // The cold spell (event B of the food's weather) from its date for ola_frio_dias.
    Fixed night = data_.night_c(month);
    if (food_ != nullptr && food_->weather().has(food_code::kColdSpell)) {
        const std::int32_t from = food_->data().events[food_code::kColdSpell].day;
        const std::int32_t since = (doy - from + kDaysPerYear) % kDaysPerYear;
        if (since < p.cold_spell_days) night = night - p.cold_spell_c;
    }

    // The extra hours of the norm 104 (P383): up to its day of p0 hours for
    // whoever reaps, every day or only in a year with rain at the harvest.
    const DayCosts costs = day_costs(month);
    extras_.assign(settlements_.size(), Fixed::zero());
    for (std::size_t k = 0; k < settlements_.size(); ++k) {
        const SettlementId sid = settlements_[k];
        if (food_ == nullptr || !food_->enabled_for(sid)) continue;
        const std::optional<std::array<std::int64_t, 3>> n104 = food_->norm_in_force(order_kind::kHarvestEffort, sid, today);
        if (!n104 || (*n104)[0] <= 0 || ((*n104)[1] != 0 && !food_->weather().has(food_code::kHarvestRain))) continue;
        const std::int64_t day_minutes = std::int64_t{agenda_ != nullptr ? agenda_->slot_minutes(0, month) : 0} +
                                         (agenda_ != nullptr ? agenda_->slot_minutes(1, month) : 0);
        const auto minutes = std::clamp<std::int64_t>((*n104)[0] * 60 - day_minutes, 0, 24 * 60);
        extras_[k] = Fixed::ratio(minutes, 60) * p.cost_per_hour;
    }
    std::array<Fixed, kSites> walk{};
    for (std::size_t k = 0; k < kSites; ++k) {
        const SleepSite& site = data_.sites[k];
        walk[k] = Fixed::ratio(site.walk_minutes, 60) * site.walk_hardness * p.cost_per_hour;
    }
    // The night of each place to sleep this day.
    std::array<Fixed, kSites> night_quality{};
    std::array<std::int32_t, kSites> night_cold{};
    for (std::size_t k = 0; k < kSites; ++k) {
        const SleepSite& site = data_.sites[k];
        const Fixed felt = night + site.shelter_c + p.clothes_c + (site.bed ? p.bed_c : Fixed::zero());
        const Fixed cold = std::max(Fixed::zero(), p.comfort_c - felt);
        const Fixed factor = std::max(Fixed::zero(), Fixed::one() - p.cold_quality_k * cold);
        night_quality[k] = std::max(p.cold_quality_min, site.quality * factor);
        night_cold[k] = static_cast<std::int32_t>(cold.round_int());
    }

    for (const PersonId id : people.living()) {
        const SettlementId sid = all[id - 1].home;
        const auto it = std::lower_bound(settlements_.begin(), settlements_.end(), sid);
        if (it == settlements_.end() || *it != sid) continue;
        if (person(id) == nullptr) seed(id);  // newcomers and births
        PersonNeeds& n = people_[id - 1];
        const std::size_t site_code = site_of(id, sid);
        // P409: whoever ended yesterday exhausted reaps their normal day, without the extra hours.
        const bool rested_enough = n.evening_level >= p.level_exhausted;
        const Extras extras{rested_enough ? extras_[static_cast<std::size_t>(it - settlements_.begin())] : Fixed::zero(),
                            walk[site_code]};
        const Fixed end = run_day(world, id, n.rest, agenda_code::kSlots, costs, &extras);
        // The night.
        const Fixed quality = night_quality[site_code];
        n.evening_level = end;
        n.rest = std::clamp(end + p.night_recovery * quality * (hundred - end), Fixed::zero(), hundred);
        n.sleep_quality = quality;
        n.site = static_cast<std::uint8_t>(site_code);
        n.cold = night_cold[site_code];
        n.cold_nights = n.cold >= p.cold_night ? n.cold_nights + 1 : std::max(0, n.cold_nights - 1);
        n.flags = static_cast<std::uint8_t>(n.flags & ~kSleptAway);
        if (end < p.level_exhausted) {
            if (n.exhausted_days == 0) world.record_event(event_kind::kExhaustion, id, 0, end.floor_int());
            ++n.exhausted_days;
        } else {
            n.exhausted_days = 0;
        }
        n.ate_pct = food_ != nullptr ? food_->ate_pct(id) : 100;
    }
}

std::uint64_t NeedsSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, settlements_.size());
    for (const SettlementId s : settlements_) h = hash_mix(h, s);
    h = hash_mix(h, people_.size());
    for (const PersonNeeds& n : people_) {
        h = hash_mix(h, n.flags);
        if ((n.flags & kTracked) == 0) continue;
        h = hash_mix(h, static_cast<std::uint64_t>(n.rest.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(n.evening_level.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(n.sleep_quality.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n.cold)));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n.cold_nights)));
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n.exhausted_days)));
        h = hash_mix(h, n.ate_pct);
        h = hash_mix(h, n.site);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n.wet_minutes)));
        h = hash_mix(h, n.health);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n.health_days)));
    }
    return h;
}

void NeedsSystem::save(Writer& out) const {
    out.boolean(!settlements_.empty());
    if (settlements_.empty()) return;
    out.u8(kBlockVersion);
    out.u64(data_.fingerprint);
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    for (const SettlementId s : settlements_) out.u32(s);
    out.u32(static_cast<std::uint32_t>(people_.size()));
    for (const PersonNeeds& n : people_) {
        out.u8(n.flags);
        if ((n.flags & kTracked) == 0) continue;
        out.i64(n.rest.raw());
        out.i64(n.evening_level.raw());
        out.i64(n.sleep_quality.raw());
        out.i32(n.cold);
        out.i32(n.cold_nights);
        out.i32(n.exhausted_days);
        out.u8(n.ate_pct);
        out.u8(n.site);
        out.i32(n.wet_minutes);
        out.u8(n.health);
        out.i32(n.health_days);
    }
}

bool NeedsSystem::load(Reader& in) {
    const std::uint8_t on = in.u8();
    if (!in.ok() || on > 1) return false;
    if (on == 0) {
        settlements_.clear();
        people_.clear();
        return true;
    }
    if (in.u8() != kBlockVersion || in.u64() != data_.fingerprint || !in.ok()) return false;
    const std::uint32_t count = in.u32();
    if (!in.ok() || count == 0 || count > in.remaining() / 4) return false;
    std::vector<SettlementId> settlements;
    for (std::uint32_t i = 0; i < count; ++i) {
        const SettlementId s = in.u32();
        if (s == kNoSettlement || (!settlements.empty() && s <= settlements.back())) return false;
        settlements.push_back(s);
    }
    const std::uint32_t size = in.u32();
    if (!in.ok() || size > in.remaining()) return false;
    std::vector<PersonNeeds> people(size);
    const Fixed hundred = Fixed::from_int(100);
    const auto level_ok = [&](Fixed v) { return v >= Fixed::zero() && v <= hundred; };
    for (PersonNeeds& n : people) {
        n.flags = in.u8();
        if (!in.ok() || (n.flags & ~(kTracked | kSleptAway)) != 0) return false;
        if ((n.flags & kTracked) == 0) {
            if (n.flags != 0) return false;
            continue;
        }
        n.rest = Fixed::from_raw(in.i64());
        n.evening_level = Fixed::from_raw(in.i64());
        n.sleep_quality = Fixed::from_raw(in.i64());
        n.cold = in.i32();
        n.cold_nights = in.i32();
        n.exhausted_days = in.i32();
        n.ate_pct = in.u8();
        n.site = in.u8();
        n.wet_minutes = in.i32();
        n.health = in.u8();
        n.health_days = in.i32();
        if (!in.ok() || n.wet_minutes < 0 || n.wet_minutes > 24 * 60 || n.health > kIll || n.health_days < 0 ||
            n.health_days > 1000000) {
            return false;
        }
        if (!in.ok() || !level_ok(n.rest) || !level_ok(n.evening_level) || n.sleep_quality < Fixed::zero() ||
            n.sleep_quality > Fixed::one() || n.cold < 0 || n.cold > 100 || n.cold_nights < 0 ||
            n.cold_nights > 1000000 || n.exhausted_days < 0 || n.exhausted_days > 1000000 || n.ate_pct > 100 ||
            n.site >= kSites) {
            return false;
        }
    }
    if (!in.ok()) return false;
    settlements_ = std::move(settlements);
    people_ = std::move(people);
    return true;
}

}  // namespace galsim
