// The weddings with the neighbours of records, CF18-a (ADR 0094). See weddings.hpp.

#include "galsim/weddings.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/outside.hpp"

namespace galsim {

namespace {

using namespace wedding_code;

constexpr std::uint64_t kWeddingStreamTag = 0x57454444ULL << 32;  // "WEDD"
constexpr std::uint64_t kPurposeDraw = 1;     // the month's draw of a person
constexpr std::uint64_t kPurposePick = 2;     // which of those who hit
constexpr std::uint64_t kPurposeMarry = 3;    // the neighbour, the residence and the age (person)
constexpr std::uint64_t kPurposeBetween = 4;  // a pair of neighbours
// Purpose 5 is kept for the test hook (never reuse it).

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kWeddingStreamTag | purpose), a), b);
}

std::int64_t years_days(Fixed years) { return (years * Fixed::from_int(kDaysPerYear)).floor_int(); }

}  // namespace

WeddingsSystem::WeddingsSystem(const AgendaSystem* agenda, const DemographySystem* demography,
                               const AssemblySystem* assembly, const NeighbourSystem* neighbours)
    : agenda_(agenda), demography_(demography), assembly_(assembly), neighbours_(neighbours) {}

bool WeddingsSystem::enable(World& world, SettlementId settlement, SettlementId mother) {
    if (enabled_ || !world.settlements().contains(settlement) || neighbours_ == nullptr || !neighbours_->enabled()) {
        return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    enabled_day_ = world.days_elapsed();
    return true;
}

const Wedding* WeddingsSystem::wedding_of(PersonId person) const noexcept {
    if (person == kNobody) return nullptr;
    for (const Wedding& w : weddings_) {
        if (w.person == person || w.partner == person) return &w;
    }
    return nullptr;
}

PersonId WeddingsSystem::wedding_partner(PersonId newcomer) const noexcept {
    const auto it = std::lower_bound(came_.begin(), came_.end(), std::pair<PersonId, PersonId>{newcomer, kNobody});
    return it != came_.end() && it->first == newcomer ? it->second : kNobody;
}

bool WeddingsSystem::away(PersonId person) const noexcept {
    return std::binary_search(away_.begin(), away_.end(), person);
}

void WeddingsSystem::rebuild_derived() {
    away_.clear();
    came_.clear();
    for (const Wedding& w : weddings_) {
        if (w.comes && w.partner != kNobody) came_.emplace_back(w.partner, w.person);
        if (!w.comes) away_.push_back(w.person);
    }
    std::sort(away_.begin(), away_.end());
    std::sort(came_.begin(), came_.end());
}

std::int32_t WeddingsSystem::distrust_of(std::uint8_t code) const noexcept {
    if (code >= neighbour_code::kCount) return 100;
    if (conflicts_ != nullptr && conflicts_->enabled()) return conflicts_->distrust_us(code);
    return neighbours_ != nullptr ? neighbours_->state(code).distrust : 0;
}

bool WeddingsSystem::life_open(std::uint8_t code) const noexcept {
    if (conflicts_ == nullptr || !conflicts_->enabled()) return false;
    for (const Conflict& c : conflicts_->conflicts()) {
        if (c.open() && !c.inside() && c.house != kNobody && c.neighbour == code && (c.life || c.weight >= 4)) return true;
    }
    return false;
}

std::array<std::int64_t, neighbour_code::kCount> WeddingsSystem::feast_days(const World& world) const {
    std::array<std::int64_t, neighbour_code::kCount> out{};
    out.fill(-1);
    if (neighbours_ == nullptr) return out;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t span = neighbours_->neighbours().params.wedding_feast_days;
    if (span <= 0) return out;
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - span), today)) {
        if (e.kind != event_kind::kDelivery || e.subject != settlement_) continue;
        const outside_value::Delivery d = outside_value::delivery_of(e.value);
        if (d.cls == outside_code::kFeast && d.neighbour < neighbour_code::kCount) out[d.neighbour] = e.day;
    }
    return out;
}

Fixed WeddingsSystem::weight_of(const World& world, std::uint8_t code, std::int64_t feast_day) const {
    if (neighbours_ == nullptr || code >= neighbour_code::kCount) return Fixed::zero();
    const NeighbourData& data = neighbours_->neighbours();
    const Neighbour& n = data.neighbours[code];
    const NeighbourParams& p = data.params;
    // peso_boda 0 is Alto do Castro (the demography's) and «los de fuera».
    if (n.kind != neighbour_code::kCastro || n.marriage_weight <= Fixed::zero()) return Fixed::zero();
    if (!neighbours_->exists(world, code, world.date().year)) return Fixed::zero();
    if (distrust_of(code) >= p.marriage_distrust_max || life_open(code)) return Fixed::zero();
    Fixed w = n.marriage_weight * (Fixed::one() + Fixed::ratio(neighbours_->state(code).kinship, 100));
    if (feast_day >= 0 && world.days_elapsed() - feast_day <= p.wedding_feast_days) w = w * p.wedding_feast;
    return w;
}

std::uint8_t WeddingsSystem::reason_to_stay(const World& world, PersonId id, std::span<const PersonId> houses,
                                            std::uint8_t& cares) const {
    cares = kCaresNone;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    if (id == kNobody || id > houses.size() || houses[id - 1] == kNobody) return kReasonNone;
    const PersonId house = houses[id - 1];
    std::vector<PersonId> members;
    for (const PersonId q : people.living()) {
        if (q <= houses.size() && houses[q - 1] == house) members.push_back(q);
    }
    if (assembly_ != nullptr && assembly_->head_of(world, members, today) == id) return kReasonHead;
    const std::int64_t dependent = years_days(demography_->params().dependent_age);
    for (const PersonId c : people.children_of(id)) {
        const Person& child = all[c - 1];
        if (!child.is_dead() && child.home == settlement_ && today - child.birth_day < dependent) return kReasonChildren;
    }
    // P1735: the only adult child left in the house of a widowed parent.
    const Person& me = all[id - 1];
    for (const PersonId parent : {me.mother, me.father}) {
        if (parent == kNobody || all[parent - 1].is_dead() || houses[parent - 1] != house) continue;
        if (demography_->partner_of(parent) != kNobody || demography_->partners_of(parent).empty()) continue;
        std::int32_t adults = 0;
        for (const PersonId c : people.children_of(parent)) {
            const Person& child = all[c - 1];
            if (!child.is_dead() && houses[c - 1] == house && People::age_years(child, today) >= kAdultAge) ++adults;
        }
        if (adults != 1) continue;
        cares = static_cast<std::uint8_t>(cares | (all[parent - 1].sex == Sex::Female ? kCaresMother : kCaresFather));
    }
    return cares != kCaresNone ? kReasonParents : kReasonNone;
}

bool WeddingsSystem::house_lost(const World& world, PersonId id, std::span<const PersonId> houses) const {
    const std::span<const Person> all = world.people().all();
    const Person& p = all[id - 1];
    const std::int64_t today = world.days_elapsed();
    const PersonId house = id <= houses.size() ? houses[id - 1] : kNobody;
    for (const Wedding& w : weddings_) {
        if (w.comes || today - w.day >= kDaysPerYear) continue;
        const Person& gone = all[w.person - 1];
        const bool kin = gone.mother == id || gone.father == id || p.mother == w.person || p.father == w.person ||
                         (p.mother != kNobody && p.mother == gone.mother) || (p.father != kNobody && p.father == gone.father);
        if ((house != kNobody && w.house == house) || kin) return true;
    }
    return false;
}

std::uint8_t WeddingsSystem::why_not(const World& world, PersonId id, std::span<const PersonId> houses) const {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || id > all.size()) return kWhyAge;
    const Person& p = all[id - 1];
    const std::int64_t today = world.days_elapsed();
    const DemographyParams& dp = demography_->params();
    const NeighbourParams& np = neighbours_->neighbours().params;
    const bool woman = p.sex == Sex::Female;
    // Never under 18 (content rule), whatever the data say.
    const std::int64_t from =
        std::max<std::int64_t>(kAdultAge, (woman ? dp.women_union_age : dp.men_union_age).floor_int() + np.wedding_wait_years);
    const std::int64_t to = woman ? np.wedding_age_max_woman : np.wedding_age_max_man;
    const std::int64_t age = People::age_years(p, today);
    if (age < from || age > to) return kWhyAge;
    if (demography_->partner_of(id) != kNobody) return kWhyPaired;
    if (life_ != nullptr && life_->mode() == play_mode::kLife && life_->led() == id) return kWhyLed;
    // ADR 0094: whoever came asking to stay never marries by this way (nobody in both counts, 0093).
    if (arrivals_ != nullptr && arrivals_->arrival_of(id) != nullptr) return kWhyForeign;
    if (woman && !demography_->seeks_partner(world, id)) return kWhyNotSeeking;
    if (needs_ != nullptr && (needs_->bedridden(id) || needs_->wounded(id))) return kWhyBed;
    if (agenda_ != nullptr && agenda_->mourning(id, today) != nullptr) return kWhyMourning;
    if (!demography_->no_candidates(world, id)) return kWhyCandidate;
    // No one of their house (or their first degree) gone by a wedding in the last year. Last: the
    // houses cost a pass over the world, so the draw asks for them only for whoever is left (empty: not yet).
    if (!houses.empty() && house_lost(world, id, houses)) return kWhyHouseLost;
    // P1855 (economia.md §20.2): the same rule as the unions of the demography, with the same count.
    if (!houses.empty() && demography_->wedding_put_off(world, id, id)) return kWhyNoFood;
    return kMay;
}

bool WeddingsSystem::marry(World& world, PersonId id, std::uint8_t code, std::span<const PersonId> houses,
                           const std::array<std::int64_t, neighbour_code::kCount>& feasts, std::uint8_t force_comes) {
    const std::int64_t today = world.days_elapsed();
    const DemographyParams& dp = demography_->params();
    const NeighbourParams& np = neighbours_->neighbours().params;
    const Person me = world.people().all()[id - 1];
    Rng rng = world.stream(stream_key(kPurposeMarry, id, static_cast<std::uint64_t>(today)));
    // The rule of 0012: the couple lives in hers with residencia_con_la_mujer.
    const bool in_hers = rng.chance(dp.residence_with_woman);
    bool goes = me.sex == Sex::Male ? in_hers : !in_hers;
    std::uint8_t cares = kCaresNone;
    const std::uint8_t reason = reason_to_stay(world, id, houses, cares);
    const bool overrode = goes && reason != kReasonNone;
    if (overrode) goes = false;  // the practical reason goes before the rule: the other comes
    if (force_comes == 1) goes = false;
    if (force_comes == 2) goes = true;
    const NeighbourState& s = neighbours_->state(code);
    const bool hungry = s.hunger >= np.hunger_threshold;
    const bool feast = feasts[code] >= 0 && today - feasts[code] <= np.wedding_feast_days;
    PersonId partner = kNobody;
    if (!goes) {
        // Who comes: the age the demography would look for (he older by the
        // gap of the union ages, ± margen_edad_union_mujer), inside the age
        // limit of 0018 (of the widowed if ours was), never under 18.
        const bool she_comes = me.sex == Sex::Male;
        const std::int64_t gap = years_days(dp.men_union_age - dp.women_union_age);
        const std::int64_t spread = years_days(dp.women_union_spread);
        std::int64_t born = me.birth_day + (she_comes ? gap : -gap) + rng.uniform_int(-spread, spread);
        const bool widowed = !demography_->partners_of(id).empty();
        const std::int64_t limit = years_days(widowed ? dp.age_gap_limit_widowed : dp.age_gap_limit);
        born = std::clamp(born, me.birth_day - limit, me.birth_day + limit);
        const std::int64_t min_age = std::max<std::int64_t>(
            kAdultAge * kDaysPerYear, years_days(she_comes ? dp.women_min_union_age : dp.men_min_union_age));
        born = std::min(born, today - min_age - 1);
        if (she_comes) born = std::max(born, today - (static_cast<std::int64_t>(np.wedding_age_max_woman) + 1) * kDaysPerYear + 1);
        if (born > today - kAdultAge * kDaysPerYear - 1) return false;  // never under 18
        partner = world.add_founder(born, she_comes ? Sex::Female : Sex::Male, kNobody, kNobody, kNoSettlement);
        if (partner == kNobody) return false;
        if (!world.move_person(partner, settlement_, event_kind::move_reason::kUnion)) return false;
    } else if (!world.leave_world(id, event_kind::move_reason::kUnion)) {
        return false;
    }
    Wedding w;
    w.day = today;
    w.person = id;
    w.partner = partner;
    w.house = id <= houses.size() ? houses[id - 1] : kNobody;
    w.neighbour = code;
    w.comes = !goes;
    w.reason = reason;
    w.cares = cares;
    w.overrode = overrode && w.comes;
    w.feast = feast;
    w.hungry = hungry;
    const std::int32_t kin_after = std::min(100, s.kinship + np.kinship_marriage);
    world.record_event(event_kind::kNeighbourMarriage, id, partner,
                       wedding_value::ours(code, w.comes, reason, cares, kin_after, feast, hungry, w.overrode));
    recorded_day_ = today;
    weddings_.push_back(w);
    rebuild_derived();
    return true;
}

void WeddingsSystem::monthly(World& world) {
    const std::int64_t today = world.days_elapsed();
    ++stats_.months;
    // Who may, in id order (living() is sorted). The houses (a pass over the
    // world) only if someone passes everything else (CF18j, ADR 0041).
    std::vector<PersonId> may;
    std::vector<PersonId> houses;
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_) continue;
        std::uint8_t why = why_not(world, id, {});
        if (why == kMay) {
            if (houses.empty()) houses = provisional_households(world, agenda_->data().params, demography_, today);
            if (house_lost(world, id, houses)) why = kWhyHouseLost;
        }
        if (why != kWhyAge && why != kWhyPaired) ++stats_.why[why];
        if (why == kMay) may.push_back(id);
    }
    stats_.may += static_cast<std::int64_t>(may.size());
    if (may.empty()) return;
    const NeighbourParams& np = neighbours_->neighbours().params;
    const Fixed month = np.wedding_year / Fixed::from_int(12);
    std::vector<PersonId> hits;
    for (const PersonId id : may) {
        Rng rng = world.stream(stream_key(kPurposeDraw, id, static_cast<std::uint64_t>(today)));
        if (rng.chance(month)) hits.push_back(id);
    }
    if (hits.empty()) return;
    stats_.hits += static_cast<std::int64_t>(hits.size());
    // At most one a month: one of those who hit.
    Rng pick = world.stream(stream_key(kPurposePick, 0, static_cast<std::uint64_t>(today)));
    const PersonId chosen = hits[static_cast<std::size_t>(pick.uniform_int(0, static_cast<std::int64_t>(hits.size()) - 1))];
    const std::array<std::int64_t, neighbour_code::kCount> feasts = feast_days(world);
    std::array<Fixed, neighbour_code::kCount> weights{};
    Fixed total;
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        weights[c] = weight_of(world, c, feasts[c]);
        total += weights[c];
    }
    if (total <= Fixed::zero()) {
        ++stats_.no_neighbour;
        return;
    }
    Rng who = world.stream(stream_key(kPurposePick, chosen, static_cast<std::uint64_t>(today)));
    Fixed x = who.uniform_fixed() * total;
    std::uint8_t code = neighbour_code::kCount;
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        if (weights[c] <= Fixed::zero()) continue;
        code = c;  // the last with a weight takes what rounding leaves
        if (x < weights[c]) break;
        x = x - weights[c];
    }
    if (code < neighbour_code::kCount) (void)marry(world, chosen, code, houses, feasts, 0);
}

void WeddingsSystem::between(World& world) {
    const std::int64_t today = world.days_elapsed();
    const NeighbourData& data = neighbours_->neighbours();
    const NeighbourParams& np = data.params;
    if (np.wedding_between_year <= Fixed::zero()) return;
    const Fixed month = np.wedding_between_year / Fixed::from_int(12);
    const std::int32_t year = world.date().year;
    const bool conflicts = conflicts_ != nullptr && conflicts_->enabled();
    for (std::uint8_t a = 0; a < neighbour_code::kCount; ++a) {
        if (data.neighbours[a].kind != neighbour_code::kCastro || !neighbours_->exists(world, a, year)) continue;
        for (std::uint8_t b = static_cast<std::uint8_t>(a + 1); b < neighbour_code::kCount; ++b) {
            if (data.neighbours[b].kind != neighbour_code::kCastro || !neighbours_->exists(world, b, year)) continue;
            const std::int32_t distrust = conflicts ? conflicts_->distrust_pair(a, b) : neighbours_->pair_distrust(a, b);
            if (distrust >= np.marriage_distrust_max) continue;
            // P1797 (conflictos.md §18.15): each pair weighs the lesser of its two peso_boda (the near ones 1, Castrovite 0.2).
            const Fixed weight = std::min(data.neighbours[a].marriage_weight, data.neighbours[b].marriage_weight);
            if (weight <= Fixed::zero()) continue;
            Rng rng = world.stream(stream_key(kPurposeBetween, std::uint64_t{a} * 16 + b, static_cast<std::uint64_t>(today)));
            if (!rng.chance(month * weight)) continue;
            const bool hers_a = rng.chance(Fixed::ratio(1, 2));  // the sex, at random (Iria §18.12)
            const std::int32_t kin = std::min(100, neighbours_->pair_kinship(a, b) + np.kinship_marriage);
            world.record_event(event_kind::kNeighbourMarriage, 0, 0,
                               wedding_value::between(hers_a ? a : b, hers_a ? b : a, kin));
            recorded_day_ = today;
            ++stats_.between;
        }
    }
}

void WeddingsSystem::on_dawn(World& world) {
    if (!enabled_ || neighbours_ == nullptr || !neighbours_->enabled() || demography_ == nullptr || agenda_ == nullptr) {
        return;
    }
    const std::int64_t today = world.days_elapsed();
    if (forced_.person != kNobody) {
        const Forced f = std::exchange(forced_, Forced{});
        const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
        const std::array<std::int64_t, neighbour_code::kCount> feasts = feast_days(world);
        if (f.person <= world.people().size() && world.people().all()[f.person - 1].home == settlement_ &&
            why_not(world, f.person, houses) == kMay && weight_of(world, f.neighbour, feasts[f.neighbour < neighbour_code::kCount ? f.neighbour : 0]) > Fixed::zero()) {
            (void)marry(world, f.person, f.neighbour, houses, feasts, f.comes);
        }
        return;
    }
    if (day_of_month(world.date().day_of_year) != 1) return;
    monthly(world);
    between(world);
}

// ------------------------------------------------------------------ save

namespace {
constexpr std::uint32_t kBlockVersion = 1;
}

std::uint64_t WeddingsSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, settlement_);
    h = hash_mix(h, mother_);
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, weddings_.size());
    for (const Wedding& w : weddings_) {
        h = hash_mix(h, static_cast<std::uint64_t>(w.day));
        h = hash_mix(h, w.person);
        h = hash_mix(h, w.partner);
        h = hash_mix(h, w.house);
        h = hash_mix(h, w.neighbour);
        h = hash_mix(h, w.comes ? 1U : 0U);
        h = hash_mix(h, w.reason);
        h = hash_mix(h, w.cares);
        h = hash_mix(h, w.feast ? 1U : 0U);
        h = hash_mix(h, w.hungry ? 1U : 0U);
        h = hash_mix(h, w.overrode ? 1U : 0U);
    }
    return h;
}

void WeddingsSystem::save(Writer& out) const {
    if (!enabled_) return;  // an empty block: off
    out.u32(kBlockVersion);
    out.u32(settlement_);
    out.u32(mother_);
    out.i64(enabled_day_);
    out.u32(static_cast<std::uint32_t>(weddings_.size()));
    for (const Wedding& w : weddings_) {
        out.i64(w.day);
        out.u32(w.person);
        out.u32(w.partner);
        out.u32(w.house);
        out.u8(w.neighbour);
        out.boolean(w.comes);
        out.u8(w.reason);
        out.u8(w.cares);
        out.boolean(w.feast);
        out.boolean(w.hungry);
        out.boolean(w.overrode);
    }
}

bool WeddingsSystem::load(Reader& in) {
    if (in.at_end()) {
        // An empty block: off (or a save of before the weddings).
        enabled_ = false;
        settlement_ = kNoSettlement;
        mother_ = kNoSettlement;
        enabled_day_ = 0;
        weddings_.clear();
        rebuild_derived();
        return true;
    }
    if (in.u32() != kBlockVersion) return false;
    const SettlementId settlement = in.u32();
    const SettlementId mother = in.u32();
    const std::int64_t enabled_day = in.i64();
    const std::uint32_t count = in.u32();
    constexpr std::size_t kBytes = 8 + 3 * 4 + 7;
    if (!in.ok() || settlement == kNoSettlement || enabled_day < 0 || enabled_day > World::kMaxDaysElapsed ||
        count > in.remaining() / kBytes) {
        return false;
    }
    std::vector<Wedding> weddings;
    weddings.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        Wedding w;
        w.day = in.i64();
        w.person = in.u32();
        w.partner = in.u32();
        w.house = in.u32();
        w.neighbour = in.u8();
        w.comes = in.boolean();
        w.reason = in.u8();
        w.cares = in.u8();
        w.feast = in.boolean();
        w.hungry = in.boolean();
        w.overrode = in.boolean();
        if (!in.ok() || w.day < enabled_day || w.day > World::kMaxDaysElapsed || w.person == kNobody ||
            w.neighbour >= neighbour_code::kCount || w.reason > kReasonParents || w.cares > kCaresBoth || (w.overrode && (!w.comes || w.reason == kReasonNone)) ||
            (w.comes != (w.partner != kNobody)) || w.partner == w.person || (!weddings.empty() && w.day < weddings.back().day)) {
            return false;
        }
        weddings.push_back(w);
    }
    if (!in.ok() || !in.at_end()) return false;
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    enabled_day_ = enabled_day;
    weddings_ = std::move(weddings);
    rebuild_derived();
    return true;
}

void WeddingsSystem::after_load(const World& world) {
    // The ids must name people of this world (the save may be forged).
    const std::size_t n = world.people().size();
    const bool bad = std::any_of(weddings_.begin(), weddings_.end(), [n](const Wedding& w) {
        return w.person > n || w.partner > n || w.house > n;
    });
    if (bad) weddings_.clear();  // cannot fail here: forget what does not fit
    rebuild_derived();
    recorded_day_ = -1;
    forced_ = Forced{};
    stats_ = Stats{};
}

}  // namespace galsim
