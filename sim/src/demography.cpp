#include "galsim/demography.hpp"

#include "galsim/arrivals.hpp"
#include "galsim/weddings.hpp"
#include "galsim/needs.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/food.hpp"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <limits>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"

namespace galsim {

// ---------------------------------------------------------------- parameters

Fixed DemographyParams::annual_q(std::int64_t age_years) const noexcept {
    for (const MortalityBand& band : mortality) {
        if (age_years >= band.first_age && age_years < band.end_age) return band.annual_q;
    }
    return Fixed::one();
}

std::int32_t DemographyParams::max_age() const noexcept {
    return mortality.empty() ? 0 : mortality.back().end_age;
}

Fixed DemographyParams::girl_share() const noexcept {
    const Fixed hundred = Fixed::from_int(100);
    return hundred / (hundred + boys_per_100_girls);
}

namespace {

DemographyLoadResult fail(std::string message) {
    DemographyLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the member is missing or not a string (keeps optionals local: GCC
// at -O3 warns about maybe-uninitialized optional<string_view> otherwise).
std::string_view text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? *text : std::string_view{};
}

std::optional<std::int32_t> small_int(const json::Value* value) {
    if (value == nullptr) return std::nullopt;
    const auto number = value->as_int();
    if (!number || *number < 0 || *number > 1000) return std::nullopt;
    return static_cast<std::int32_t>(*number);
}

struct ParameterSlot {
    std::string_view id;
    Fixed DemographyParams::*field;
    bool probability;
};

constexpr ParameterSlot kParameters[] = {
    {"edad_union_mujer", &DemographyParams::women_union_age, false},
    {"margen_edad_union_mujer", &DemographyParams::women_union_spread, false},
    {"edad_minima_union_mujer", &DemographyParams::women_min_union_age, false},
    {"edad_union_hombre", &DemographyParams::men_union_age, false},
    {"edad_minima_union_hombre", &DemographyParams::men_min_union_age, false},
    {"espera_primer_hijo", &DemographyParams::first_birth_wait, false},
    {"intervalo_nacimientos", &DemographyParams::birth_interval, false},
    {"intervalo_si_muere_lactante", &DemographyParams::birth_interval_infant_died, false},
    {"margen_intervalos", &DemographyParams::interval_spread, false},
    {"muerte_por_parto", &DemographyParams::maternal_death, true},
    {"segundas_nupcias", &DemographyParams::remarriage, true},
    {"espera_segundas_nupcias", &DemographyParams::remarriage_wait, false},
    {"varones_por_100_mujeres_al_nacer", &DemographyParams::boys_per_100_girls, false},
    {"penalizacion_pareja_otro_asentamiento", &DemographyParams::other_settlement_penalty, false},
    {"residencia_con_la_mujer", &DemographyParams::residence_with_woman, true},
    {"edad_dependencia", &DemographyParams::dependent_age, false},
    {"limite_diferencia_edad", &DemographyParams::age_gap_limit, false},
    {"limite_diferencia_edad_viudos", &DemographyParams::age_gap_limit_widowed, false},
    {"penalizacion_pareja_hermanastros", &DemographyParams::step_sibling_penalty, false},
    {"concepcion_hambre_falla", &DemographyParams::conception_hunger_fail, true},
    {"concepcion_hambre_espera", &DemographyParams::conception_hunger_wait, false},
    {"boda_hambre_aplaza", &DemographyParams::wedding_hunger_delay, true},
    {"boda_hambre_espera", &DemographyParams::wedding_hunger_wait, false},
};

}  // namespace

DemographyLoadResult demography_from_json(const json::Value& document) {
    const json::Value* schema = document.find("esquema");
    if (schema == nullptr || schema->as_string() != std::optional<std::string_view>("demografia")) {
        return fail("expected \"esquema\": \"demografia\"");
    }
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    DemographyParams params;
    bool seen[std::size(kParameters)] = {};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string_view id = text_of(record.find("id"));
        const std::string_view kind = text_of(record.find("tipo"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + std::string(id) + ")";
        if (id.empty() || kind.empty()) return fail(where + ": missing \"id\" or \"tipo\"");
        const json::Value* raw = record.find("valor");
        const std::optional<Fixed> parsed = raw ? raw->as_fixed() : std::nullopt;
        if (!parsed || *parsed < Fixed::zero()) return fail(where + ": \"valor\" must be a non-negative number");
        const Fixed value = *parsed;

        if (kind == "mortalidad") {
            const auto first = small_int(record.find("edad_desde"));
            const auto end = small_int(record.find("edad_hasta"));
            if (!first || !end || *first >= *end) return fail(where + ": bad \"edad_desde\"/\"edad_hasta\"");
            if (*first != params.max_age()) return fail(where + ": mortality bands must be contiguous from age 0");
            if (value > Fixed::one()) return fail(where + ": annual probability above 1");
            params.mortality.push_back({*first, *end, value});
        } else if (kind == "esterilidad") {
            const auto age = small_int(record.find("edad"));
            if (!age || value > Fixed::one()) return fail(where + ": bad \"edad\" or share");
            if (!params.sterility.empty() &&
                (*age <= params.sterility.back().age || value < params.sterility.back().share)) {
                return fail(where + ": the sterility curve must increase with age");
            }
            params.sterility.push_back({*age, value});
        } else if (kind == "parametro") {
            bool known = false;
            for (std::size_t p = 0; p < std::size(kParameters); ++p) {
                if (kParameters[p].id != id) continue;
                if (kParameters[p].probability && value > Fixed::one()) {
                    return fail(where + ": probability above 1");
                }
                params.*(kParameters[p].field) = value;
                seen[p] = known = true;
            }
            if (!known) return fail(where + ": unknown parameter");
        } else {
            return fail(where + ": \"tipo\" must be mortalidad, esterilidad or parametro");
        }
    }
    if (params.mortality.empty()) return fail("no mortality bands");
    if (params.sterility.empty() || params.sterility.back().share != Fixed::one()) {
        return fail("the sterility curve must end at 1");
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter \"" + std::string(kParameters[p].id) + "\"");
    }
    if (params.boys_per_100_girls == Fixed::zero()) return fail("sex ratio at birth must be positive");
    // Project content rule: couples and reproduction only between adults.
    if (params.women_min_union_age < Fixed::from_int(kAdultAge) ||
        params.men_min_union_age < Fixed::from_int(kAdultAge)) {
        return fail("minimum union ages must be at least " + std::to_string(kAdultAge) + " (adults only)");
    }
    // Second unions are more tolerant of age differences, never less.
    if (params.age_gap_limit_widowed < params.age_gap_limit) {
        return fail("limite_diferencia_edad_viudos must not be below limite_diferencia_edad");
    }

    DemographyLoadResult result;
    result.params = std::move(params);
    return result;
}

DemographyLoadResult load_demography(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    DemographyLoadResult result = demography_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// -------------------------------------------------------------------- system

namespace {

// Purposes of the random streams (never renumber: they change every result).
constexpr std::uint64_t kTagLife = 1;        // background death date
constexpr std::uint64_t kTagUnion = 2;       // union age and sterility
constexpr std::uint64_t kTagBirth = 3;       // sex, maternal death, next interval
constexpr std::uint64_t kTagPopulation = 4;  // founders
constexpr std::uint64_t kTagWidow = 5;       // remarriage
constexpr std::uint64_t kTagCouple = 6;      // first birth of a new couple
constexpr std::uint64_t kTagInfant = 7;      // interval after an infant death
constexpr std::uint64_t kTagResidence = 8;   // where a couple from two settlements lives
constexpr std::uint64_t kTagRespiratory = 9; // P403: a background death let off (ADR 0049)
constexpr std::uint64_t kTagViolence = 10;   // stage 4a of C1: a background death let off (P770)
constexpr std::uint64_t kTagConception = 11; // P1854: a conception that fails with hunger
constexpr std::uint64_t kTagWedding = 12;    // P1855: a union put off for want of food

constexpr std::int64_t kYear = kDaysPerYear;
constexpr std::int64_t kPregnancyDays = 270;
constexpr std::int64_t kFertileLimitDays = 50 * kYear;

std::uint64_t stream_key(std::uint64_t tag, std::uint64_t a, std::uint64_t b = 0) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, tag), a), b);
}

std::int64_t years_to_days(Fixed years) { return (years * Fixed::from_int(kDaysPerYear)).floor_int(); }

// Uniform in [-1, 1).
Fixed signed_unit(Rng& rng) {
    const Fixed u = rng.uniform_fixed();
    return u + u - Fixed::one();
}

Fixed sterility_age(const DemographyParams& params, Fixed u) {
    const auto& curve = params.sterility;
    for (std::size_t i = 1; i < curve.size(); ++i) {
        const auto& p0 = curve[i - 1];
        const auto& p1 = curve[i];
        if (u > p1.share) continue;
        if (p1.share == p0.share) return Fixed::from_int(p0.age);
        const Fixed above = u > p0.share ? u - p0.share : Fixed::zero();
        return Fixed::from_int(p0.age) + Fixed::from_int(p1.age - p0.age) * above / (p1.share - p0.share);
    }
    return Fixed::from_int(curve.back().age);
}

std::int64_t abs_days(std::int64_t days) { return days < 0 ? -days : days; }

}  // namespace

KinPairing kin_pairing(const std::optional<Kinship>& link) noexcept {
    if (!link) return KinPairing::kAllowed;
    const int generations = link->up_a + link->up_b;
    if (link->lineal() || generations <= 3) return KinPairing::kForbidden;
    return generations == 4 ? KinPairing::kLastResort : KinPairing::kAllowed;
}

DemographySystem::DemographySystem(DemographyParams params) : params_(std::move(params)) {}

std::int64_t DemographySystem::months_to_days(Fixed months) const noexcept {
    return (months * Fixed::from_int(kDaysPerYear) / Fixed::from_int(12)).floor_int();
}

std::int64_t DemographySystem::spread_days(World& world, std::uint64_t tag, PersonId id, Fixed months) const {
    Rng rng = world.stream(stream_key(tag, id, static_cast<std::uint64_t>(world.days_elapsed())));
    return months_to_days(months + signed_unit(rng) * params_.interval_spread);
}

PersonId DemographySystem::partner_of(PersonId id) const noexcept {
    if (id == kNobody || id > tracks_.size()) return kNobody;
    return tracks_[id - 1].partner;
}

std::int64_t DemographySystem::days_to_birth(PersonId id, std::int64_t today) const noexcept {
    if (id == kNobody || id > tracks_.size()) return -1;
    const Track& track = tracks_[id - 1];
    if (track.next_birth_day == kNever || track.expected_father == kNobody) return -1;
    if (track.next_birth_day >= track.sterile_day) return -1;
    const std::int64_t due = track.next_birth_day - today;
    return due >= 0 && due <= kPregnancyDays ? due : -1;
}

std::span<const PersonId> DemographySystem::partners_of(PersonId id) const noexcept {
    if (id == kNobody || id > partners_.size()) return {};
    return partners_[id - 1];
}

void DemographySystem::add_union(PersonId woman, PersonId man) {
    unions_.push_back({woman, man});
    partners_[woman - 1].push_back(man);
    partners_[man - 1].push_back(woman);
}

void DemographySystem::add_population(World& world, std::size_t count, SettlementId home) {
    // Stationary population: ages are proportional to the person-years L(x).
    const std::int32_t max_age = params_.max_age();
    std::vector<Fixed> person_years;
    person_years.reserve(static_cast<std::size_t>(max_age));
    Fixed alive = Fixed::one();
    Fixed total = Fixed::zero();
    for (std::int32_t age = 0; age < max_age; ++age) {
        const Fixed next = alive * (Fixed::one() - params_.annual_q(age));
        person_years.push_back((alive + next) / Fixed::from_int(2));
        total += person_years.back();
        alive = next;
    }
    const std::int64_t today = world.days_elapsed();
    Rng rng = world.stream(stream_key(kTagPopulation, static_cast<std::uint64_t>(today), world.people().size()));
    for (std::size_t i = 0; i < count; ++i) {
        Fixed u = rng.uniform_fixed() * total;
        std::int32_t age = 0;
        while (age + 1 < max_age && u >= person_years[static_cast<std::size_t>(age)]) {
            u -= person_years[static_cast<std::size_t>(age)];
            ++age;
        }
        const std::int64_t birth = today - (age * kYear + rng.uniform_int(0, kYear - 1));
        const Sex sex = rng.chance(params_.girl_share()) ? Sex::Female : Sex::Male;
        (void)world.add_founder(birth, sex, kNobody, kNobody, home);
    }
    track_new_people(world);
}

void DemographySystem::track_new_people(World& world) {
    const std::size_t first = tracks_.size();
    while (tracks_.size() < world.people().size()) {
        tracks_.emplace_back();
        partners_.emplace_back();
        const auto id = static_cast<PersonId>(tracks_.size());
        if (!world.people().all()[id - 1].is_dead()) start_tracking(world, id);
    }
    // CF18 (ADR 0094): who came by a wedding with a neighbour marries today.
    if (weddings_ != nullptr && first < tracks_.size()) {
        for (std::size_t i = first; i < tracks_.size(); ++i) {
            const auto id = static_cast<PersonId>(i + 1);
            const PersonId mate = weddings_->wedding_partner(id);
            if (mate != kNobody && mate <= tracks_.size()) pair_wedding(world, id, mate);
        }
    }
    // ADR 0091: a couple that came from a castro of records is already one.
    if (arrivals_ == nullptr) return;
    for (std::size_t i = first; i < tracks_.size(); ++i) {
        const auto id = static_cast<PersonId>(i + 1);
        const PersonId man = arrivals_->arriving_partner(id);
        if (man != kNobody && man <= tracks_.size()) pair_arrived(world, id, man);
    }
}

bool DemographySystem::gone(PersonId id) const noexcept {
    return (arrivals_ != nullptr && arrivals_->any_away() && arrivals_->away(id)) ||
           (weddings_ != nullptr && weddings_->any_away() && weddings_->away(id));
}

// CF18: a new union of one of ours with whoever came from a neighbour by a
// wedding, as seek_partner makes one (the union event, the first birth wait),
// in the castro where both live.
void DemographySystem::pair_wedding(World& world, PersonId a, PersonId b) {
    const People& people = world.people();
    const PersonId woman_id = people.all()[a - 1].sex == Sex::Female ? a : b;
    const PersonId man_id = woman_id == a ? b : a;
    const Person& woman = people.all()[woman_id - 1];
    const Person& man = people.all()[man_id - 1];
    if (woman.is_dead() || man.is_dead() || woman.sex != Sex::Female || man.sex != Sex::Male) return;
    Track& track = tracks_[woman_id - 1];
    if (track.partner != kNobody || tracks_[man_id - 1].partner != kNobody) return;
    const std::int64_t today = world.days_elapsed();
    track.partner = man_id;
    tracks_[man_id - 1].partner = woman_id;
    set_single(woman, false);
    set_single(man, false);
    track.union_day = kNever;
    track.expected_father = man_id;
    track.flags = static_cast<std::uint8_t>(track.flags & ~kSettled);
    add_union(woman_id, man_id);
    world.record_event(event_kind::kUnion, woman_id, man_id, static_cast<std::int64_t>(woman.home));
    track.next_birth_day = today + spread_days(world, kTagCouple, woman_id, params_.first_birth_wait);
    schedule(woman_id, kDueBirth);
}

bool DemographySystem::seeks_partner(const World& world, PersonId id) const {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || id > tracks_.size() || id > all.size()) return false;
    const Person& woman = all[id - 1];
    const Track& track = tracks_[id - 1];
    const std::int64_t today = world.days_elapsed();
    if (woman.is_dead() || woman.sex != Sex::Female || track.partner != kNobody || gone(id)) return false;
    if (track.union_day == kNever || today >= track.sterile_day || today - woman.birth_day >= kFertileLimitDays) return false;
    const std::span<const PersonId> past = partners_[id - 1];
    if (!past.empty()) {
        const Person& last = all[past.back() - 1];
        if (!last.is_dead() || last.death_day + months_to_days(params_.remarriage_wait) > today) return false;
    }
    return true;
}

bool DemographySystem::seeks_soon(const World& world, PersonId id) const {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || id > tracks_.size() || id > all.size()) return false;
    const Person& woman = all[id - 1];
    const Track& t = tracks_[id - 1];
    const std::int64_t today = world.days_elapsed();
    return !woman.is_dead() && woman.sex == Sex::Female && t.partner == kNobody && !gone(id) && t.union_day != kNever &&
           t.union_day <= today + kYear && today < t.sterile_day && today - woman.birth_day < kFertileLimitDays;
}

bool DemographySystem::no_candidates(const World& world, PersonId id) const {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    if (id == kNobody || id > tracks_.size() || id > all.size()) return false;
    const Person& me = all[id - 1];
    const std::int64_t today = world.days_elapsed();
    const std::int64_t first_limit = years_to_days(params_.age_gap_limit);
    const std::int64_t second_limit = years_to_days(params_.age_gap_limit_widowed);
    const std::int64_t men_min = years_to_days(params_.men_min_union_age);
    const bool widowed = !partners_[id - 1].empty();
    const Ancestry line(people, id, Ancestry::kMaxDepth);
    const bool she = me.sex == Sex::Female;
    for (const PersonId other : people.living()) {
        if (other == id || other > tracks_.size()) continue;
        const Person& q = all[other - 1];
        const Track& t = tracks_[other - 1];
        if (q.sex == me.sex || t.partner != kNobody || gone(other)) continue;
        if (she) {
            if (today - q.birth_day < men_min) continue;
        } else if (!seeks_soon(world, other)) {
            continue;  // a woman who does not seek, nor will within a year
        }
        const bool second = widowed || !partners_[other - 1].empty();
        if (abs_days(q.birth_day - me.birth_day) > (second ? second_limit : first_limit)) continue;
        if (she ? forbidden_in_law(people, id, other) : forbidden_in_law(people, other, id)) continue;
        if (kin_pairing(kinship(line, Ancestry(people, other, Ancestry::kMaxDepth))) == KinPairing::kAllowed) return false;
    }
    return true;
}

// The couple of an arrival (ADR 0091): paired as a founder already living in a
// couple (kSettled), without a union event (they came as one).
void DemographySystem::pair_arrived(World& world, PersonId woman_id, PersonId man_id) {
    const People& people = world.people();
    const Person& woman = people.all()[woman_id - 1];
    const Person& man = people.all()[man_id - 1];
    if (woman.is_dead() || man.is_dead() || woman.sex != Sex::Female || man.sex != Sex::Male) return;
    Track& track = tracks_[woman_id - 1];
    if (track.partner != kNobody || tracks_[man_id - 1].partner != kNobody) return;
    const std::int64_t today = world.days_elapsed();
    track.partner = man_id;
    tracks_[man_id - 1].partner = woman_id;
    set_single(woman, false);
    set_single(man, false);
    track.union_day = kNever;
    track.expected_father = man_id;
    add_union(woman_id, man_id);
    if (today >= track.sterile_day || today - woman.birth_day >= kFertileLimitDays) {
        track.flags = static_cast<std::uint8_t>(track.flags & ~kSettled);
        return;
    }
    Rng rng = world.stream(stream_key(kTagCouple, woman_id, static_cast<std::uint64_t>(today)));
    track.next_birth_day = today + 1 + rng.uniform_int(0, months_to_days(params_.birth_interval) - 1);
    const std::int64_t adult_from = std::max(woman.birth_day + years_to_days(params_.women_min_union_age),
                                             man.birth_day + years_to_days(params_.men_min_union_age));
    track.next_birth_day = std::max(track.next_birth_day, adult_from + kPregnancyDays);
    track.flags = static_cast<std::uint8_t>(track.flags & ~kSettled);
    schedule(woman_id, kDueBirth);
}

void DemographySystem::start_tracking(World& world, PersonId id) {
    const Person& person = world.people().all()[id - 1];
    const std::int64_t today = world.days_elapsed();
    Track& track = tracks_[id - 1];

    // Background death: walk the life table from the current age.
    Rng life = world.stream(stream_key(kTagLife, id));
    const std::int64_t age_now = (today - person.birth_day) / kYear;
    std::int64_t death = person.birth_day + params_.max_age() * kYear;
    for (std::int64_t year = age_now; year < params_.max_age(); ++year) {
        if (!life.chance(params_.annual_q(year))) continue;
        const std::int64_t year_start = person.birth_day + year * kYear;
        // Infant deaths cluster early in the first year (mean ~0.3 years).
        std::int64_t last = year == 0 ? 218 : kYear - 1;
        const std::int64_t first = std::max<std::int64_t>(0, today + 1 - year_start);
        if (first > last) last = kYear - 1;
        death = first > last ? today + 1 : year_start + life.uniform_int(first, last);
        break;
    }
    track.death_day = std::max(death, today + 1);
    schedule(id, kDueDeath);
    if (track.partner == kNobody) set_single(person, true);

    if (person.sex != Sex::Female) return;
    Rng fertility = world.stream(stream_key(kTagUnion, id));
    const Fixed union_age = std::max(params_.women_min_union_age,
                                     params_.women_union_age + signed_unit(fertility) * params_.women_union_spread);
    track.union_day = person.birth_day + years_to_days(union_age);
    track.sterile_day = person.birth_day + years_to_days(sterility_age(params_, fertility.uniform_fixed()));
    if (track.union_day <= today && arrivals_ != nullptr && arrivals_->arrival_of(id) != nullptr) {
        // ADR 0091: a woman who comes from outside asking to stay is not a founder
        // already in a couple (a couple that comes together is paired by
        // track_new_people): she looks for a partner after the wait of a widow.
        track.union_day = today + months_to_days(params_.remarriage_wait);
    } else if (track.union_day <= today) {
        // Entered the simulation as an adult: she is treated as already living
        // in a couple, so her first birth is not delayed by a new-union wait.
        track.union_day = today + 1;
        track.flags |= kSettled;
    }
    schedule(id, kDueUnion);
}

std::int64_t DemographySystem::due_day(const Track& track, Due kind) noexcept {
    switch (kind) {
        case kDueDeath: return track.death_day;
        case kDueBirth: return track.next_birth_day;
        case kDueUnion: return track.union_day;
        case kDueConception:
            return track.next_birth_day == kNever || track.expected_father == kNobody ? kNever
                                                                                      : track.next_birth_day - kPregnancyDays;
        case kDueKinds: break;
    }
    return kNever;
}

void DemographySystem::set_single(const Person& person, bool single) {
    if (person.sex != Sex::Male) return;
    if (single) {
        single_men_.emplace(person.birth_day, person.id);
    } else {
        single_men_.erase({person.birth_day, person.id});
    }
}

void DemographySystem::schedule(PersonId id, Due kind) {
    const std::int64_t day = due_day(tracks_[id - 1], kind);
    if (day != kNever) due_[kind].push(DueEntry{day, id});
    // P1854: every new birth day brings its day of conception (only with the food).
    if (kind == kDueBirth && food_ != nullptr) schedule(id, kDueConception);
}

// Pops every entry due by today and returns the people it names, ascending and
// without repeats. The caller keeps those still due after acting (rearm).
std::vector<PersonId> DemographySystem::take_due(const World& world, Due kind) {
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> ids;
    DueQueue& queue = due_[kind];
    while (!queue.empty() && queue.top().day <= today) {
        ids.push_back(queue.top().id);
        queue.pop();
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

void DemographySystem::on_day(World& world) {
    if (rebuild_due_) {
        for (DueQueue& queue : due_) queue = DueQueue{};
        single_men_.clear();
        for (const PersonId id : world.people().living()) {
            if (id > tracks_.size()) break;
            for (std::size_t kind = 0; kind < kDueKinds; ++kind) schedule(id, static_cast<Due>(kind));
            if (tracks_[id - 1].partner == kNobody) set_single(world.people().all()[id - 1], true);
        }
        rebuild_due_ = false;
    }
    track_new_people(world);
    const std::int64_t today = world.days_elapsed();
    // The mal de pecho of last night (P403, ADR 0049): recorded first thing.
    if (needs_ != nullptr) {
        for (const PersonId id : needs_->dying()) (void)kill(world, id, death_cause::kRespiratory);
    }
    // Stage 4a of C1 (P783): a mortal wound dies on its day (of yesterday's
    // clash «de camino», or 1-7 days later).
    if (conflicts_ != nullptr && conflicts_->defence_on() && !conflicts_->mortal().empty()) {
        std::vector<PersonId> mortal;
        for (const MortalWound& m : conflicts_->mortal()) {
            if (m.die_day == today) mortal.push_back(m.person);
        }
        for (const PersonId id : mortal) {
            if (id <= world.people().size() && !world.people().all()[id - 1].is_dead()) {
                (void)kill(world, id, death_cause::kViolence);
            }
        }
    }
    const auto is_due = [&](PersonId id, Due kind) {
        if (id > tracks_.size() || world.people().all()[id - 1].is_dead()) return false;
        // ADR 0091: gone back to a castro of records, out of the simulated world.
        if (gone(id)) return false;
        const Track& track = tracks_[id - 1];
        if (kind == kDueConception) return food_ != nullptr && due_day(track, kind) == today;
        return due_day(track, kind) <= today && (kind != kDueUnion || track.partner == kNobody);
    };
    // The people due today of a kind: those of the agenda that pass the same
    // test a scan of every living person would apply (checked in debug builds).
    const auto due_of = [&](const std::vector<PersonId>& popped, Due kind) {
        std::vector<PersonId> due;
        for (const PersonId id : popped) {
            if (is_due(id, kind)) due.push_back(id);
        }
#ifndef NDEBUG
        std::vector<PersonId> scanned;
        for (const PersonId id : world.people().living()) {
            if (is_due(id, kind)) scanned.push_back(id);
        }
        assert(scanned == due);
#endif
        return due;
    };
    // Whoever is still due after acting (nothing changed their day) keeps an entry.
    const auto rearm = [&](const std::vector<PersonId>& popped, Due kind) {
        for (const PersonId id : popped) {
            if (id <= tracks_.size() && !world.people().all()[id - 1].is_dead() &&
                due_day(tracks_[id - 1], kind) <= today) {
                schedule(id, kind);
            }
        }
    };

    std::vector<PersonId> popped = take_due(world, kDueDeath);
    for (const PersonId id : due_of(popped, kDueDeath)) {
        if (needs_ != nullptr) {
            const Person& person = world.people().all()[id - 1];
            const Fixed share = needs_->respiratory_share(person.home, (today - person.birth_day) / kYear);
            if (share > Fixed::zero()) {
                Rng rng = world.stream(stream_key(kTagRespiratory, id, static_cast<std::uint64_t>(today)));
                if (rng.chance(share)) {
                    redraw_death(world, id);
                    continue;
                }
            }
        }
        // Stage 4a of C1 (P770): the violence the conflicts now kill with is
        // let off the background mortality, by age and sex, as P403
        // (violencia_fondo_*, a year, over annual_q), in the castro with the defence.
        if (conflicts_ != nullptr && conflicts_->defence_on()) {
            const Person& person = world.people().all()[id - 1];
            if (person.home == conflicts_->settlement()) {
                const std::int64_t age = (today - person.birth_day) / kYear;
                const ConflictParams& cp = conflicts_->data().params;
                const Role& party = conflicts_->war()->roles[war_code::kRoleParty];  // los que salen (guerra.json)
                const bool man = person.sex == Sex::Male && age >= party.age_min && (party.age_max == 0 || age <= party.age_max);
                const Fixed rate = man ? cp.violence_men : cp.violence_rest;
                const Fixed q = params_.annual_q(age);
                if (rate > Fixed::zero() && q > Fixed::zero()) {
                    Rng rng = world.stream(stream_key(kTagViolence, id, static_cast<std::uint64_t>(today)));
                    if (rng.chance(std::min(Fixed::one(), rate / q))) {
                        redraw_death(world, id);
                        continue;
                    }
                }
            }
        }
        if (world.record_death(id, death_cause::kBackground)) on_death(world, id);
    }
    rearm(popped, kDueDeath);

    // P1854: the conceptions of today (exactly on their day: never re-armed).
    if (food_ != nullptr) {
        popped = take_due(world, kDueConception);
        for (const PersonId id : due_of(popped, kDueConception)) conceive(world, id);
    }

    popped = take_due(world, kDueBirth);
    for (const PersonId id : due_of(popped, kDueBirth)) {
        if (!world.people().all()[id - 1].is_dead()) give_birth(world, id);
    }
    rearm(popped, kDueBirth);

    popped = take_due(world, kDueUnion);
    for (const PersonId id : due_of(popped, kDueUnion)) {
        if (!world.people().all()[id - 1].is_dead()) seek_partner(world, id);
    }
    rearm(popped, kDueUnion);
}

// A new background death day for someone alive today, from the same life
// table conditional on being alive (P403): the rest of the current year of age
// with its share of the year's chance (the first year: deaths within its first
// 219 days, as start_tracking), then the following years as usual.
void DemographySystem::redraw_death(World& world, PersonId id) {
    const Person& person = world.people().all()[id - 1];
    const std::int64_t today = world.days_elapsed();
    Track& track = tracks_[id - 1];
    Rng life = world.stream(stream_key(kTagRespiratory, id, static_cast<std::uint64_t>(today) ^ 0x5245ULL));
    const std::int64_t year = (today - person.birth_day) / kYear;
    std::int64_t death = person.birth_day + params_.max_age() * kYear;
    bool found = false;
    if (year < params_.max_age()) {
        const std::int64_t year_start = person.birth_day + year * kYear;
        const std::int64_t last = year == 0 ? 218 : kYear - 1;
        const std::int64_t first = today + 1 - year_start;
        if (first <= last) {
            const Fixed q = params_.annual_q(year);
            const Fixed span = Fixed::from_int(static_cast<std::int32_t>(last + 1));
            const Fixed lived = q * Fixed::from_int(static_cast<std::int32_t>(first)) / span;
            const Fixed rest = q * Fixed::from_int(static_cast<std::int32_t>(last - first + 1)) / span;
            const Fixed chance = lived < Fixed::one() ? rest / (Fixed::one() - lived) : Fixed::one();
            if (life.chance(std::min(chance, Fixed::one()))) {
                death = year_start + life.uniform_int(first, last);
                found = true;
            }
        }
    }
    for (std::int64_t y = year + 1; !found && y < params_.max_age(); ++y) {
        if (!life.chance(params_.annual_q(y))) continue;
        death = person.birth_day + y * kYear + life.uniform_int(0, y == 0 ? 218 : kYear - 1);
        found = true;
    }
    track.death_day = std::max(death, today + 1);
    schedule(id, kDueDeath);
}

bool DemographySystem::kill(World& world, PersonId id, std::int64_t cause) {
    if (id < 1 || id > tracks_.size() || world.people().all()[id - 1].is_dead()) return false;
    if (!world.record_death(id, cause)) return false;
    on_death(world, id);
    return true;
}

void DemographySystem::on_death(World& world, PersonId id) {
    const std::int64_t today = world.days_elapsed();
    const Person person = world.people().all()[id - 1];
    Track& track = tracks_[id - 1];
    track.next_birth_day = kNever;
    track.union_day = kNever;
    set_single(person, false);

    if (track.partner != kNobody) {
        const PersonId survivor = track.partner;
        Track& other = tracks_[survivor - 1];
        other.partner = kNobody;
        track.partner = kNobody;
        if (person.sex == Sex::Male) {
            // A pregnancy already under way still ends in a (posthumous) birth.
            if (other.next_birth_day != kNever && other.next_birth_day - today > kPregnancyDays) {
                other.next_birth_day = kNever;
                other.expected_father = kNobody;
            }
            Rng rng = world.stream(stream_key(kTagWidow, survivor, static_cast<std::uint64_t>(today)));
            other.union_day = rng.chance(params_.remarriage) ? today + months_to_days(params_.remarriage_wait) : kNever;
        }
        schedule(survivor, kDueUnion);  // single again: their union day counts from now
        set_single(world.people().all()[survivor - 1], !world.people().all()[survivor - 1].is_dead());
    }

    // An infant's death ends breastfeeding: the mother's next birth comes sooner.
    if (person.mother != kNobody && today - person.birth_day < kYear) {
        Track& mother = tracks_[person.mother - 1];
        if (mother.partner != kNobody && mother.next_birth_day != kNever) {
            const std::int64_t sooner = std::max(
                today + 1, person.birth_day + spread_days(world, kTagInfant, person.mother,
                                                          params_.birth_interval_infant_died));
            mother.next_birth_day = std::min(mother.next_birth_day, sooner);
            schedule(person.mother, kDueBirth);
        }
    }
}

void DemographySystem::give_birth(World& world, PersonId mother_id) {
    const std::int64_t today = world.days_elapsed();
    const Person& mother = world.people().all()[mother_id - 1];
    {
        Track& track = tracks_[mother_id - 1];
        if (today >= track.sterile_day || today - mother.birth_day >= kFertileLimitDays) {
            track.next_birth_day = kNever;
            track.expected_father = kNobody;
            return;
        }
    }
    Rng rng = world.stream(stream_key(kTagBirth, mother_id, static_cast<std::uint64_t>(today)));
    const Sex sex = rng.chance(params_.girl_share()) ? Sex::Female : Sex::Male;
    const PersonId child = world.record_birth(sex, mother_id, tracks_[mother_id - 1].expected_father);
    if (child != kNobody) track_new_people(world);  // may reallocate tracks_

    Track& track = tracks_[mother_id - 1];
    if (child != kNobody && track.partner != kNobody) {
        track.next_birth_day = today + months_to_days(params_.birth_interval + signed_unit(rng) * params_.interval_spread);
        track.expected_father = track.partner;
    } else {
        track.next_birth_day = kNever;
        track.expected_father = kNobody;
    }
    schedule(mother_id, kDueBirth);
    if (child != kNobody && rng.chance(params_.maternal_death)) {
        if (world.record_death(mother_id, death_cause::kChildbirth)) on_death(world, mother_id);
    }
}

// P1854 (0016 §3): with hunger she conceives less; what is put off is not lost.
void DemographySystem::conceive(World& world, PersonId woman_id) {
    const std::int64_t today = world.days_elapsed();
    Track& track = tracks_[woman_id - 1];
    if (food_->hunger_of(woman_id) < food_->data().params.hunger_low_days) return;
    Rng rng = world.stream(stream_key(kTagConception, woman_id, static_cast<std::uint64_t>(today)));
    if (!rng.chance(params_.conception_hunger_fail)) return;
    track.next_birth_day += std::max<std::int64_t>(1, params_.conception_hunger_wait.floor_int());
    schedule(woman_id, kDueBirth);
}

bool DemographySystem::wedding_put_off(const World& world, PersonId a, PersonId b, PersonId* house) const {
    if (food_ == nullptr || params_.wedding_hunger_delay <= Fixed::zero()) return false;
    PersonId short_house = kNobody;
    if (!food_->house_short(world, a, &short_house) && !food_->house_short(world, b, &short_house)) return false;
    const std::span<const Person> all = world.people().all();
    const PersonId woman = all[a - 1].sex == Sex::Female ? a : b;
    Rng rng = world.stream(stream_key(kTagWedding, woman, static_cast<std::uint64_t>(world.days_elapsed())));
    if (!rng.chance(params_.wedding_hunger_delay)) return false;
    if (house != nullptr) *house = short_house;
    return true;
}

void DemographySystem::seek_partner(World& world, PersonId woman_id) {
    const std::int64_t today = world.days_elapsed();
    const People& people = world.people();
    const Person& woman = people.all()[woman_id - 1];
    Track& track = tracks_[woman_id - 1];
    if (today >= track.sterile_day || today - woman.birth_day >= kFertileLimitDays) {
        track.union_day = kNever;  // Irrelevant for the background demography.
        track.flags = static_cast<std::uint8_t>(track.flags & ~kSettled);
        return;
    }
    const std::int64_t target = today - woman.birth_day + years_to_days(params_.men_union_age - params_.women_union_age);
    const std::int64_t min_age = years_to_days(params_.men_min_union_age);
    const std::int64_t elsewhere = years_to_days(params_.other_settlement_penalty);
    const std::int64_t step_sibling = years_to_days(params_.step_sibling_penalty);
    const std::int64_t first_limit = years_to_days(params_.age_gap_limit);
    const std::int64_t second_limit = years_to_days(params_.age_gap_limit_widowed);
    // Unions end only with a death: anyone single with a past partner is widowed.
    const bool she_widowed = !partners_[woman_id - 1].empty();
    const Ancestry her_line(people, woman_id, Ancestry::kMaxDepth);
    const auto kin_with = [&](PersonId id) {
        return kin_pairing(kinship(her_line, Ancestry(people, id, Ancestry::kMaxDepth)));
    };
    // The choice: the ordinary candidate (no close kin) with the smallest gap,
    // ties to the lowest id; failing that, the close-kin one (last resort), but
    // only if no ordinary man was left out for the age limit (then she waits a
    // year rather than turn to close kin). Kinship is the costly part, so it is
    // worked out lazily (ADR 0029): first the age window over the single men, then
    // the in-law rule and kinship in order of (gap, id) until the first ordinary
    // candidate. Same choice as testing every living man in id order.
    struct Candidate {
        std::int64_t gap;
        PersonId id;
    };
    std::vector<Candidate> within;  // inside the age limit, before the in-law rule
    const auto inside_limit = [&](const Person& man) {
        const bool second_union = she_widowed || !partners_[man.id - 1].empty();
        return abs_days(man.birth_day - woman.birth_day) <= (second_union ? second_limit : first_limit);
    };
    // Single men old enough to pair, born within the widest age limit of her.
    const std::int64_t widest = std::max(first_limit, second_limit);
    const std::int64_t born_from = woman.birth_day - widest;
    const std::int64_t born_to = std::min(woman.birth_day + widest, today - min_age);
    for (auto it = single_men_.lower_bound({born_from, kNobody});
         it != single_men_.end() && it->first <= born_to; ++it) {
        const Person& man = people.all()[it->second - 1];
        if (!inside_limit(man)) continue;
        if (gone(man.id)) continue;  // ADR 0091, CF18
        std::int64_t gap = abs_days(today - man.birth_day - target);
        if (man.home != woman.home) gap += elsewhere;
        if (step_siblings(people, woman_id, man.id)) gap += step_sibling;
        within.push_back(Candidate{gap, man.id});
    }
#ifndef NDEBUG
    {  // The index gives the same pool as a scan of every living person.
        std::vector<PersonId> from_index;
        for (const Candidate& candidate : within) from_index.push_back(candidate.id);
        std::sort(from_index.begin(), from_index.end());
        std::vector<PersonId> scanned;
        for (const PersonId id : people.living()) {
            const Person& man = people.all()[id - 1];
            if (man.sex != Sex::Male || tracks_[id - 1].partner != kNobody) continue;
            if (today - man.birth_day < min_age || !inside_limit(man)) continue;
            if (gone(id)) continue;
            scanned.push_back(id);
        }
        assert(scanned == from_index);
    }
#endif
    std::sort(within.begin(), within.end(), [](const Candidate& a, const Candidate& b) {
        return a.gap != b.gap ? a.gap < b.gap : a.id < b.id;
    });
    PersonId ordinary = kNobody;
    PersonId last_resort = kNobody;
    for (const Candidate& candidate : within) {
        if (forbidden_in_law(people, woman_id, candidate.id)) continue;
        const KinPairing kin = kin_with(candidate.id);
        if (kin == KinPairing::kAllowed) {
            ordinary = candidate.id;
            break;
        }
        if (kin == KinPairing::kLastResort && last_resort == kNobody) last_resort = candidate.id;
    }
    PersonId best = ordinary;
    if (best == kNobody && last_resort != kNobody) {
        // Only now: is some ordinary man left out for the age limit?
        const bool ordinary_too_far = std::any_of(single_men_.begin(), single_men_.end(), [&](const auto& entry) {
            const Person& man = people.all()[entry.second - 1];
            return today - man.birth_day >= min_age && !inside_limit(man) &&
                   !forbidden_in_law(people, woman_id, man.id) && kin_with(man.id) == KinPairing::kAllowed;
        });
        if (!ordinary_too_far) best = last_resort;
    }
    if (best == kNobody) {
        track.union_day = today + kYear;  // Nobody suitable: try again next year.
        schedule(woman_id, kDueUnion);
        return;
    }
    // P1855: a house without enough to reach the harvest puts the wedding off.
    if (PersonId short_house = kNobody; wedding_put_off(world, woman_id, best, &short_house)) {
        track.union_day = today + std::max<std::int64_t>(1, params_.wedding_hunger_wait.floor_int());
        schedule(woman_id, kDueUnion);
        world.record_event(event_kind::kWeddingPostponed, woman_id, best, static_cast<std::int64_t>(short_house));
        return;
    }
    track.partner = best;
    tracks_[best - 1].partner = woman_id;
    set_single(woman, false);
    set_single(people.all()[best - 1], false);
    track.union_day = kNever;
    track.expected_father = best;
    add_union(woman_id, best);

    // A couple from two settlements lives in one of them (provisional rule,
    // ADR 0010); the other partner moves with their dependent children.
    SettlementId home = woman.home;
    const SettlementId his_home = world.people().all()[best - 1].home;
    if (his_home != home) {
        Rng residence = world.stream(stream_key(kTagResidence, woman_id, static_cast<std::uint64_t>(today)));
        if (residence.chance(params_.residence_with_woman)) {
            move_with_dependents(world, best, home);
        } else {
            move_with_dependents(world, woman_id, his_home);
            home = his_home;
        }
    }
    world.record_event(event_kind::kUnion, woman_id, best, static_cast<std::int64_t>(home));
    if ((track.flags & kSettled) != 0) {
        Rng rng = world.stream(stream_key(kTagCouple, woman_id, static_cast<std::uint64_t>(today)));
        track.next_birth_day = today + 1 + rng.uniform_int(0, months_to_days(params_.birth_interval) - 1);
        // She entered the world already in a couple; even so, the child is
        // never conceived before both parents are adults.
        const Person& man = world.people().all()[best - 1];
        const std::int64_t adult_from = std::max(woman.birth_day + years_to_days(params_.women_min_union_age),
                                                 man.birth_day + years_to_days(params_.men_min_union_age));
        track.next_birth_day = std::max(track.next_birth_day, adult_from + kPregnancyDays);
        track.flags = static_cast<std::uint8_t>(track.flags & ~kSettled);
    } else {
        track.next_birth_day = today + spread_days(world, kTagCouple, woman_id, params_.first_birth_wait);
    }
    schedule(woman_id, kDueBirth);
}

// Relatives by marriage who never pair (Gaius I 63): he has been the partner of
// her mother (stepfather) or of a daughter of hers (son-in-law), or she has been
// the partner of his father (stepmother) or of a son of his (daughter-in-law).
// Past unions count even when that partner has died.
bool DemographySystem::forbidden_in_law(const People& people, PersonId woman_id, PersonId man_id) const {
    const Person* woman = people.find(woman_id);
    const Person* man = people.find(man_id);
    if (woman == nullptr || man == nullptr) return true;
    for (const PersonId other : partners_of(man_id)) {
        const Person* partner = people.find(other);
        if (other == woman->mother || (partner != nullptr && partner->mother == woman_id)) return true;
    }
    for (const PersonId other : partners_of(woman_id)) {
        const Person* partner = people.find(other);
        if (other == man->father || (partner != nullptr && partner->father == man_id)) return true;
    }
    return false;
}

// A parent of hers and a parent of his have been a couple at some time. Blood
// siblings never get here (they are forbidden kin).
bool DemographySystem::step_siblings(const People& people, PersonId woman_id, PersonId man_id) const {
    const Person* woman = people.find(woman_id);
    const Person* man = people.find(man_id);
    if (woman == nullptr || man == nullptr) return false;
    for (const PersonId parent : {woman->mother, woman->father}) {
        for (const PersonId other : partners_of(parent)) {
            if (other == man->mother || other == man->father) return true;
        }
    }
    return false;
}

void DemographySystem::move_with_dependents(World& world, PersonId person, SettlementId to) {
    const SettlementId from = world.people().all()[person - 1].home;
    if (!world.move_person(person, to, event_kind::move_reason::kUnion)) return;
    const std::int64_t today = world.days_elapsed();
    const std::int64_t dependent = years_to_days(params_.dependent_age);
    // Children always have larger ids than their parents; living() is sorted.
    for (const PersonId id : world.people().living()) {
        if (id <= person) continue;
        const Person& child = world.people().all()[id - 1];
        if ((child.mother != person && child.father != person) || child.home != from) continue;
        if (today - child.birth_day >= dependent) continue;
        (void)world.move_person(id, to, event_kind::move_reason::kFollowsParent);
    }
}

std::uint64_t DemographySystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, tracks_.size());
    for (const Track& t : tracks_) {
        h = hash_mix(h, static_cast<std::uint64_t>(t.death_day));
        h = hash_mix(h, static_cast<std::uint64_t>(t.union_day));
        h = hash_mix(h, static_cast<std::uint64_t>(t.sterile_day));
        h = hash_mix(h, static_cast<std::uint64_t>(t.next_birth_day));
        h = hash_mix(h, (std::uint64_t{t.partner} << 32) | t.expected_father);
        h = hash_mix(h, t.flags);
    }
    h = hash_mix(h, unions_.size());
    for (const Union& u : unions_) h = hash_mix(h, (std::uint64_t{u.woman} << 32) | u.man);
    return h;
}

void DemographySystem::save(Writer& out) const {
    out.u64(tracks_.size());
    for (const Track& t : tracks_) {
        out.i64(t.death_day);
        out.i64(t.union_day);
        out.i64(t.sterile_day);
        out.i64(t.next_birth_day);
        out.u32(t.partner);
        out.u32(t.expected_father);
        out.u8(t.flags);
    }
    out.u64(unions_.size());
    for (const Union& u : unions_) {
        out.u32(u.woman);
        out.u32(u.man);
    }
}

bool DemographySystem::load(Reader& in) {
    constexpr std::size_t kTrackBytes = 4 * 8 + 2 * 4 + 1;
    constexpr std::size_t kUnionBytes = 2 * 4;
    const std::uint64_t count = in.u64();
    if (!in.ok() || count > in.remaining() / kTrackBytes) return false;
    std::vector<Track> tracks(static_cast<std::size_t>(count));
    for (Track& t : tracks) {
        t.death_day = in.i64();
        t.union_day = in.i64();
        t.sterile_day = in.i64();
        t.next_birth_day = in.i64();
        t.partner = in.u32();
        t.expected_father = in.u32();
        t.flags = in.u8();
        if (t.partner > count || t.expected_father > count || (t.flags & ~kSettled) != 0) return false;
    }
    const std::uint64_t union_count = in.u64();
    if (!in.ok() || union_count > in.remaining() / kUnionBytes) return false;
    std::vector<Union> unions(static_cast<std::size_t>(union_count));
    std::vector<std::vector<PersonId>> partners(static_cast<std::size_t>(count));
    for (Union& u : unions) {
        u.woman = in.u32();
        u.man = in.u32();
        if (u.woman == kNobody || u.man == kNobody || u.woman > count || u.man > count || u.woman == u.man) {
            return false;
        }
        partners[u.woman - 1].push_back(u.man);
        partners[u.man - 1].push_back(u.woman);
    }
    if (!in.ok()) return false;
    // Partnerships must be mutual and be the latest union of both.
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const PersonId partner = tracks[i].partner;
        if (partner == kNobody) continue;
        if (tracks[partner - 1].partner != static_cast<PersonId>(i + 1)) return false;
        if (partners[i].empty() || partners[i].back() != partner) return false;
    }
    tracks_ = std::move(tracks);
    unions_ = std::move(unions);
    partners_ = std::move(partners);
    rebuild_due_ = true;
    return true;
}

}  // namespace galsim
