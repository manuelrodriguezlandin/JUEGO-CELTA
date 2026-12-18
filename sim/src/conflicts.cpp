#include "galsim/conflicts.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/neighbours.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL"
constexpr std::uint64_t kPurposeOpen = 1;  // the first due day of a conflict
constexpr std::uint64_t kPurposeStep = 2;  // a moment of a conflict on a day
constexpr std::uint32_t kMaxConflicts = 1'000'000;  // a save refuses more
constexpr std::uint32_t kMaxClaims = 64;
// P715: without cattle, a cow of a revenge is paid with this many small heads.
constexpr std::int32_t kSmallPerCow = 2;
// P721: a payment nobody could finish leaves this much more distrust.
constexpr std::int32_t kUnpaidDistrust = 10;

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::int32_t whole(Fixed heads) {
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(heads.floor_int(), 0, 1 << 20));
}

// First day of the year of the harvest (1 July, month 6): «hasta la siega» (P717).
std::int32_t harvest_day_of_year() {
    for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
        if (month_of(d) == 6) return d;
    }
    return 0;
}

bool winter(std::int32_t month) { return month == 11 || month <= 1; }  // December to February

bool any(const std::array<std::int32_t, food_code::kSpecies>& heads) {
    return std::any_of(heads.begin(), heads.end(), [](std::int32_t n) { return n > 0; });
}

}  // namespace

ConflictSystem::ConflictSystem(ConflictData data, const FoodSystem* food, const NeighbourSystem* neighbours,
                               const AssemblySystem* assembly, const DemographySystem* demography)
    : data_(std::move(data)), food_(food), neighbours_(neighbours), assembly_(assembly), demography_(demography) {
    robbed_until_.fill(-1);
}

bool ConflictSystem::enable(World& world, SettlementId settlement) {
    if (enabled_ || neighbours_ == nullptr || food_ == nullptr || !neighbours_->enabled() ||
        neighbours_->settlement() != settlement) {
        return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = world.days_elapsed();
    conflicts_.clear();
    open_.clear();
    grudges_.clear();
    accounts_.clear();
    links_.clear();
    robbed_until_.fill(-1);
    outputs_day_ = -1;
    transfers_.clear();
    fame_.fill(0);
    forced_.clear();
    recompute_distrust(world.days_elapsed());
    refresh_open(world.days_elapsed());
    return true;
}

std::int32_t ConflictSystem::extra_hunger(std::uint8_t neighbour, std::int64_t day) const noexcept {
    if (neighbour >= neighbour_code::kCount || robbed_until_[neighbour] <= day) return 0;
    return data_.params.robbed_hunger;
}

// ------------------------------------------------------------------ parties

namespace {

// Whether two conflicts are between the same two parties (either direction).
bool same_parties(const Conflict& a, const Conflict& b) {
    if ((a.house != kNobody) != (b.house != kNobody)) return false;
    if (a.house != kNobody) return a.neighbour == b.neighbour;
    return (a.neighbour == b.neighbour && a.complainant == b.complainant) ||
           (a.neighbour == b.complainant && a.complainant == b.neighbour);
}

// The pair of a conflict for the distrust: (kNoNeighbour, neighbour) with our
// castro, (lower, higher) between neighbours.
std::pair<std::uint8_t, std::uint8_t> pair_of(const Conflict& c) {
    if (c.house != kNobody) return {conflict_value::kNoNeighbour, c.neighbour};
    return {std::min(c.neighbour, c.complainant), std::max(c.neighbour, c.complainant)};
}

}  // namespace

std::int32_t ConflictSystem::open_between(const Conflict& like) const noexcept {
    std::int32_t n = 0;
    for (const std::uint32_t id : open_) n += same_parties(conflicts_[id - 1], like) ? 1 : 0;
    return n;
}

PersonId ConflictSystem::current_house(const World& world, PersonId house) const {
    if (food_ == nullptr) return kNobody;
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    if (houses.empty()) return kNobody;
    const auto house_with = [&](PersonId q) -> PersonId {
        if (q == kNobody) return kNobody;
        for (const HouseFood& h : houses) {
            if (std::find(h.members.begin(), h.members.end(), q) != h.members.end()) return h.house;
        }
        return kNobody;
    };
    if (const PersonId h = house_with(house); h != kNobody) return h;
    // Gone (dead or moved): the house of the heir's chain of the food (P692):
    // last partner, mother, father, a child, a sibling.
    const People& people = world.people();
    if (house >= 1 && house <= people.size()) {
        const Person& p = people.all()[house - 1];
        if (demography_ != nullptr) {
            const std::span<const PersonId> partners = demography_->partners_of(house);
            if (!partners.empty()) {
                if (const PersonId h = house_with(partners.back()); h != kNobody) return h;
            }
        }
        for (const PersonId q : {p.mother, p.father}) {
            if (const PersonId h = house_with(q); h != kNobody) return h;
        }
        for (const PersonId q : people.children_of(house)) {
            if (const PersonId h = house_with(q); h != kNobody) return h;
        }
        if (p.mother != kNobody) {
            for (const PersonId q : people.children_of(p.mother)) {
                if (const PersonId h = house_with(q); h != kNobody) return h;
            }
        }
    }
    // Nobody: the house with fewest heads per member (cattle x3; P692).
    const HouseFood* best = nullptr;
    std::int64_t best_l = 0;
    std::int64_t best_m = 1;
    for (const HouseFood& h : houses) {
        const std::int64_t w = 3 * static_cast<std::int64_t>(whole(h.heads[food_code::kCattle])) +
                               whole(h.heads[food_code::kSheep]) + whole(h.heads[food_code::kGoat]) +
                               whole(h.heads[food_code::kPig]);
        const std::int64_t m = std::max<std::int64_t>(1, static_cast<std::int64_t>(h.members.size()));
        if (best == nullptr || w * best_m < best_l * m) {
            best = &h;
            best_l = w;
            best_m = m;
        }
    }
    return best != nullptr ? best->house : kNobody;
}

// 1 bold, 2 cautious, 0 neither: the head of the house (ADR 0030) by the
// character the assembly gives (P103), in thirds.
std::uint8_t ConflictSystem::house_character(const World& world, PersonId house) const {
    if (assembly_ == nullptr || food_ == nullptr || house == kNobody) return 0;
    for (const HouseFood& h : food_->houses(world, settlement_)) {
        if (std::find(h.members.begin(), h.members.end(), house) == h.members.end()) continue;
        const PersonId head = assembly_->head_of(world, h.members, world.days_elapsed());
        if (head == kNobody) return 0;
        const Fixed b = assembly_->boldness_of(world, head);
        const Fixed third = Fixed::from_raw(Fixed::one().raw() / 3);
        if (b >= third) return 1;
        if (b <= -third) return 2;
        return 0;
    }
    return 0;
}

// ------------------------------------------------------------------ weights

std::array<Fixed, conflict_code::kOutcomes> ConflictSystem::step_weights(const World& world, const Conflict& c) const {
    std::array<Fixed, conflict_code::kOutcomes> w{};
    if (!c.open() || c.scale >= conflict_scale::kCount) return w;
    using namespace conflict_code;
    for (std::uint8_t o = 0; o < kOutcomes; ++o) {
        const ConflictOutcome& out = data_.outcomes[o];
        if (!out.shares.present[c.scale]) continue;
        w[o] = out.shares.share[c.scale];
    }
    // P709: what is not delivered yet (the challenge, C2) goes to «se apaga».
    for (std::uint8_t o = 0; o < kOutcomes; ++o) {
        if (data_.outcomes[o].delivery != kC1 && o != kFadeAway) {
            w[kFadeAway] += w[o];
            w[o] = Fixed::zero();
        }
    }
    // Only B and C here: what A has alone (shunning, leaving) waits for 3b.
    w[kShunning] = Fixed::zero();
    w[kLeaves] = Fixed::zero();
    w[kSettled] = Fixed::zero();
    for (std::uint8_t o = 0; o < kOutcomes; ++o) w[o] = w[o] * data_.outcomes[o].adjust[c.scale];
    const auto apply = [&](std::uint8_t factor) {
        for (std::uint8_t o = 0; o < kOutcomes; ++o) w[o] = w[o] * data_.factors[factor].multiplier[o];
    };
    const NeighbourParams& np = neighbours_->neighbours().params;
    const std::int32_t kin = c.house != kNobody ? neighbours_->state(c.neighbour).kinship
                                                : neighbours_->pair_kinship(c.neighbour, c.complainant);
    if (kin >= np.kinship_high) apply(kFactorKinship);
    apply(c.witnesses ? kFactorWitnesses : kFactorNoWitnesses);
    if (neighbours_->state(c.neighbour).hunger >= np.hunger_threshold) apply(kFactorHunger);
    if (c.repeat >= 2) {
        apply(kFactorThirdTime);
    } else if (c.repeat == 1) {
        apply(kFactorRepeat);
    }
    if (c.house != kNobody) {
        const std::uint8_t character = house_character(world, c.house);
        if (character == 1) apply(kFactorBold);
        if (character == 2) apply(kFactorCautious);
    }
    if (c.scale != conflict_scale::kA && winter(month_of(world.date().day_of_year))) apply(kFactorWinterFar);
    if (c.mediator != conflict_value::kNoNeighbour) {
        w[kCompensation] = w[kCompensation] * data_.params.neighbour_mediation;
        w[kAgreement] = w[kAgreement] * data_.params.neighbour_mediation;
    }
    // The outcomes of the moments already passed are gone.
    if (c.moment >= conflict_value::kM2) {
        w[kFadeAway] = Fixed::zero();
        w[kAgreement] = Fixed::zero();
    }
    if (c.moment >= conflict_value::kM3) {
        w[kCompensation] = Fixed::zero();
        w[kOath] = Fixed::zero();
    }
    return w;
}

// ------------------------------------------------------------------ opening

std::uint32_t ConflictSystem::open_conflict(World& world, Conflict c) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    // P714: at most conflictos_abiertos_max open between the same parties; one
    // more joins the oldest (its heads and the higher weight), without opening.
    if (open_between(c) >= neighbours_->neighbours().params.open_conflicts_max) {
        for (const std::uint32_t id : open_) {
            Conflict& old = conflicts_[id - 1];
            if (!same_parties(old, c)) continue;
            old.weight = std::max(old.weight, c.weight);
            old.witnesses = old.witnesses || c.witnesses;
            for (const ConflictClaim& claim : c.claims) {
                auto it = std::find_if(old.claims.begin(), old.claims.end(),
                                       [&](const ConflictClaim& k) { return k.house == claim.house; });
                if (it == old.claims.end()) {
                    if (old.claims.size() < kMaxClaims) old.claims.push_back(claim);
                } else {
                    for (std::size_t k = 0; k < claim.heads.size(); ++k) it->heads[k] += claim.heads[k];
                }
            }
            return 0;
        }
    }
    std::int32_t repeat = 0;
    const std::int64_t window = static_cast<std::int64_t>(p.repeat_years) * kDaysPerYear;
    for (auto it = conflicts_.rbegin(); it != conflicts_.rend() && today - it->opened <= window; ++it) {
        repeat += same_parties(*it, c) ? 1 : 0;
    }
    c.repeat = static_cast<std::uint8_t>(std::min(repeat, 2));
    c.id = static_cast<std::uint32_t>(conflicts_.size() + 1);
    if (c.root == 0) c.root = c.id;
    c.opened = today;
    c.moment = conflict_value::kM1;
    c.outcome = conflict_code::kOutcomes;
    c.closed = -1;
    Rng rng = world.stream(stream_key(kPurposeOpen, c.id, static_cast<std::uint64_t>(today)));
    c.due = today + rng.uniform_int(p.m1_days_min, p.m1_days_max);
    const std::uint32_t subject = c.house != kNobody && c.ours_complain ? c.house : 0;
    const std::uint32_t object = c.house == kNobody ? c.neighbour : c.ours_complain ? c.neighbour : c.house;
    const std::uint8_t from = c.house == kNobody   ? static_cast<std::uint8_t>(c.complainant + 1)
                              : c.ours_complain    ? std::uint8_t{0}
                                                   : static_cast<std::uint8_t>(c.neighbour + 1);
    world.record_event(event_kind::kConflictOpened, subject, object,
                       conflict_value::pack(c.id, c.cause, c.weight, c.scale, from, 0));
    open_.push_back(c.id);
    conflicts_.push_back(std::move(c));
    return conflicts_.back().id;
}

void ConflictSystem::read_thefts(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::int64_t yesterday = today - 1;
    if (yesterday < enabled_day_ || yesterday < 0) return;
    const std::span<const Event> all = world.events().events();
    const std::span<const Event> day = world.events().between(yesterday, yesterday);
    if (day.empty()) return;
    const std::size_t base = static_cast<std::size_t>(day.data() - all.data());
    std::vector<std::pair<std::size_t, Event>> thefts;
    for (std::size_t i = 0; i < day.size(); ++i) {
        if (day[i].kind == event_kind::kCattleTheft) thefts.emplace_back(base + i, day[i]);
    }
    const ConflictCause& theft = data_.causes[conflict_code::kCauseTheft];
    for (const auto& [index, e] : thefts) {
        const TheftValue v = TheftValue::unpack(e.value);
        if (v.heads() <= 0 || e.object >= neighbour_code::kCount) continue;
        Conflict c;
        c.cause = conflict_code::kCauseTheft;
        c.neighbour = static_cast<std::uint8_t>(e.object);
        c.witnesses = v.heard;
        c.origin = static_cast<std::int64_t>(index);
        // P665: 2 for a single small head, 3 with a cow or several heads.
        c.weight = v.heads() == 1 && v.cattle == 0 && theft.weight_small != 0 ? theft.weight_small : theft.weight;
        std::uint8_t victim = conflict_value::kNoNeighbour;
        if (e.subject != 0) {
            c.house = e.subject;
            c.ours_complain = true;
            c.scale = neighbours_->neighbours().neighbours[c.neighbour].scale;
            ConflictClaim claim;
            claim.house = e.subject;
            claim.heads[food_code::kCattle] = v.cattle;
            claim.heads[food_code::kSheep] = v.sheep;
            claim.heads[food_code::kGoat] = v.goats;
            c.claims.push_back(claim);
        } else {
            if (v.victim == 0 || v.victim > neighbour_code::kCount) continue;
            victim = static_cast<std::uint8_t>(v.victim - 1);
            c.house = kNobody;
            c.complainant = victim;
            c.scale = conflict_scale::kB;
        }
        // A theft a revenge's fight brought continues its chain (CF8).
        for (const Link& l : links_) {
            if (l.thief == c.neighbour && l.victim == victim && l.day == e.day) {
                const Conflict& parent = conflicts_[l.parent - 1];
                c.parent = parent.id;
                c.chain = static_cast<std::uint8_t>(std::min(255, parent.chain + 1));
                c.root = parent.root;
                break;
            }
        }
        open_conflict(world, std::move(c));
    }
}

std::uint32_t ConflictSystem::open_test_conflict(World& world, std::uint8_t cause, PersonId house,
                                                 std::uint8_t neighbour, std::uint8_t complainant, bool ours_complain,
                                                 std::uint8_t weight,
                                                 const std::array<std::int32_t, food_code::kSpecies>& heads,
                                                 bool witnesses) {
    if (!enabled_ || (cause != conflict_code::kCauseTheft && cause != conflict_code::kCauseRevenge) ||
        neighbour >= neighbour_code::kCount || weight < 1 || weight > conflict_code::kWeights) {
        return 0;
    }
    if (house == kNobody && (complainant >= neighbour_code::kCount || complainant == neighbour)) return 0;
    Conflict c;
    c.cause = cause;
    c.house = house;
    c.neighbour = neighbour;
    c.complainant = house == kNobody ? complainant : conflict_value::kNoNeighbour;
    c.ours_complain = house == kNobody || ours_complain;
    c.weight = weight;
    c.witnesses = witnesses;
    c.scale = house == kNobody ? conflict_scale::kB : neighbours_->neighbours().neighbours[neighbour].scale;
    if (house != kNobody && cause == conflict_code::kCauseTheft && any(heads)) {
        ConflictClaim claim;
        claim.house = house;
        for (std::size_t k = 0; k < heads.size(); ++k) claim.heads[k] = std::clamp(heads[k], 0, 255);
        c.claims.push_back(claim);
    }
    const std::uint32_t id = open_conflict(world, std::move(c));
    refresh_open(world.days_elapsed());
    return id;
}

// ------------------------------------------------------------------ moments

void ConflictSystem::offer_mediation(World& world, Conflict& c, Rng& rng) {
    const ConflictParams& p = data_.params;
    if (!rng.chance(p.neighbour_mediates)) return;
    const std::int32_t year = world.date().year;
    std::array<std::int64_t, neighbour_code::kCount> weights{};
    std::int64_t total = 0;
    for (std::uint8_t m = 0; m < neighbour_code::kCount; ++m) {
        const Neighbour& n = neighbours_->neighbours().neighbours[m];
        if (n.scale != conflict_scale::kB || n.mediate_weight <= Fixed::zero() || m == c.neighbour ||
            m == c.complainant || !neighbours_->exists(world, m, year)) {
            continue;
        }
        const std::int32_t with_accused = distrust_pair_[m][c.neighbour];
        const std::int32_t with_other = c.house != kNobody ? distrust_us_[m] : distrust_pair_[m][c.complainant];
        if (with_accused >= p.neighbour_mediation_distrust_max || with_other >= p.neighbour_mediation_distrust_max) {
            continue;
        }
        weights[m] = n.mediate_weight.raw();
        total += weights[m];
    }
    if (total <= 0) return;
    std::int64_t pick = rng.uniform_int(0, total - 1);
    std::uint8_t chosen = 0;
    for (std::uint8_t m = 0; m < neighbour_code::kCount; ++m) {
        if (pick < weights[m]) {
            chosen = m;
            break;
        }
        pick -= weights[m];
    }
    c.mediator = chosen;
    // P716: a day of food of the house that complains, out of the castro.
    std::int64_t gift = 0;
    PersonId giver = kNobody;
    if (c.house != kNobody && c.ours_complain && p.mediator_gift_days > 0) {
        giver = current_house(world, c.house);
        for (const HouseFood& h : food_->houses(world, settlement_)) {
            if (h.house != giver) continue;
            gift = std::min(h.food, h.need_day * p.mediator_gift_days);
        }
        if (giver != kNobody && gift > 0) {
            Transfer t;
            t.house = giver;
            t.kcal = -gift;
            transfers_.push_back(t);
        }
    }
    world.record_event(event_kind::kNeighbourMediation, c.house != kNobody && c.ours_complain ? c.house : 0, chosen,
                       static_cast<std::int64_t>(std::uint64_t{c.id} | static_cast<std::uint64_t>(gift) << 32));
}

void ConflictSystem::step(World& world, Conflict& c) {
    using namespace conflict_code;
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeStep, c.id, static_cast<std::uint64_t>(today)));
    if (c.moment == conflict_value::kM2 && c.scale == conflict_scale::kB && c.mediator == conflict_value::kNoNeighbour) {
        offer_mediation(world, c, rng);
    }
    const std::array<Fixed, kOutcomes> w = step_weights(world, c);
    std::array<std::uint8_t, 2> here{};
    if (c.moment == conflict_value::kM1) here = {kFadeAway, kAgreement};
    if (c.moment == conflict_value::kM2) here = {kCompensation, kOath};
    if (c.moment == conflict_value::kM3) here = {kFight, kBreak};
    std::int64_t total = 0;
    for (const Fixed f : w) total += f.raw();
    if (total <= 0) {
        // Nothing can happen any more: it fades away.
        close(world, c, kFadeAway);
        return;
    }
    std::int64_t pick = rng.uniform_int(0, total - 1);
    for (const std::uint8_t o : here) {
        if (pick < w[o].raw()) {
            close(world, c, o);
            return;
        }
        pick -= w[o].raw();
    }
    // It goes on.
    if (c.moment == conflict_value::kM1) {
        c.moment = conflict_value::kM2;
        c.due = today + rng.uniform_int(p.m2_days_min, p.m2_days_max);
    } else {
        c.moment = conflict_value::kM3;
        c.due = today + rng.uniform_int(p.m3_days_min, p.m3_days_max);
    }
    world.record_event(event_kind::kConflictStep, c.id, c.moment, c.due);
}

void ConflictSystem::settle_theft(World& world, Conflict& c, std::uint8_t outcome, Rng& rng) {
    using namespace conflict_code;
    const ConflictParams& p = data_.params;
    const bool all = outcome == kAgreement || outcome == kCompensation;
    const bool half = outcome == kFight;
    for (const ConflictClaim& claim : c.claims) {
        std::array<std::int32_t, food_code::kSpecies> back{};
        for (std::size_t k = 0; k < back.size(); ++k) {
            if (all) back[k] = claim.heads[k];
            if (half) {
                // Half rounded up (P711): one head comes back whole.
                const Fixed share = Fixed::from_int(claim.heads[k]) * p.fight_returned;
                back[k] = static_cast<std::int32_t>(
                    std::min<std::int64_t>(claim.heads[k], (share.raw() + Fixed::one().raw() - 1) >> Fixed::kFracBits));
            }
        }
        if (!any(back)) continue;
        const PersonId to = current_house(world, claim.house);
        if (to != kNobody) {
            Transfer t;
            t.house = to;
            t.heads = back;
            transfers_.push_back(t);
        }
        for (std::size_t k = 0; k < back.size(); ++k) c.returned[k] += back[k];
        world.record_event(event_kind::kCompensationPaid, claim.house, c.neighbour,
                           conflict_value::pack_heads(back, conflict_value::kReturned, 0, c.id));
    }
    if (outcome == kCompensation && p.offence_small_heads > 0 && !c.claims.empty()) {
        // One small head more, always a fixed number (P711; Iria): of the
        // small species stolen the most, else drawn among sheep, goat and pig.
        const std::array<std::int32_t, food_code::kSpecies> stolen = c.stolen();
        std::size_t species = food_code::kSheep;
        if (stolen[food_code::kSheep] + stolen[food_code::kGoat] > 0) {
            species = stolen[food_code::kGoat] > stolen[food_code::kSheep] ? food_code::kGoat : food_code::kSheep;
        } else {
            const std::int64_t r = rng.uniform_int(0, 2);
            species = r == 0 ? food_code::kSheep : r == 1 ? food_code::kGoat : food_code::kPig;
        }
        std::array<std::int32_t, food_code::kSpecies> extra{};
        extra[species] = p.offence_small_heads;
        const PersonId to = current_house(world, c.claims.front().house);
        if (to != kNobody) {
            Transfer t;
            t.house = to;
            t.heads = extra;
            transfers_.push_back(t);
        }
        c.offence = extra;
        world.record_event(event_kind::kCompensationPaid, c.claims.front().house, c.neighbour,
                           conflict_value::pack_heads(extra, conflict_value::kOffence, 0, c.id));
    }
    // P712: the fame before that neighbour.
    const NeighbourParams& np = neighbours_->neighbours().params;
    if (outcome == kAgreement || outcome == kCompensation || outcome == kFight) fame_[c.neighbour] += np.fame_up;
    if (outcome == kFadeAway || outcome == kBreak) fame_[c.neighbour] -= np.fame_down;
}

void ConflictSystem::pay_revenge(World& world, Conflict& c) {
    // P715, P721: §5.5 for its weight (3: one cow; without cows, two small
    // heads each), from the house that went, then its kin houses.
    const Compensation& comp = data_.compensation[std::clamp<std::size_t>(c.weight, 1, conflict_code::kWeights) - 1];
    std::int32_t owe_cattle = comp.pays_in == conflict_code::kPayCattle ? comp.typical_min : 0;
    std::int32_t owe_small = comp.pays_in == conflict_code::kPaySmall ? comp.typical_min : 0;
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    const PersonId payer = current_house(world, c.house);
    std::vector<const HouseFood*> order;
    const HouseFood* first = nullptr;
    for (const HouseFood& h : houses) {
        if (h.house == payer) first = &h;
    }
    if (first != nullptr) {
        order.push_back(first);
        const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, first->members, world.days_elapsed())
                                                   : kNobody;
        for (const HouseFood& h : houses) {
            if (&h == first || head == kNobody || assembly_ == nullptr) continue;
            const PersonId other = assembly_->head_of(world, h.members, world.days_elapsed());
            if (other != kNobody && assembly_->related_houses(world, head, other)) order.push_back(&h);
        }
    }
    // What each house still has today, after what it already gives today.
    const auto available = [&](const HouseFood& h, std::size_t k) {
        std::int32_t n = whole(h.heads[k]);
        for (const Transfer& t : transfers_) {
            if (t.house == h.house) n += t.heads[k];
        }
        return std::max(0, n);
    };
    std::vector<std::pair<PersonId, std::array<std::int32_t, food_code::kSpecies>>> paid;
    const auto take = [&](const HouseFood& h, std::size_t k, std::int32_t& owe) {
        const std::int32_t n = std::min(owe, available(h, k));
        if (n <= 0) return;
        owe -= n;
        auto it = std::find_if(paid.begin(), paid.end(), [&](const auto& e) { return e.first == h.house; });
        if (it == paid.end()) {
            paid.emplace_back(h.house, std::array<std::int32_t, food_code::kSpecies>{});
            it = paid.end() - 1;
        }
        it->second[k] += n;
    };
    for (const HouseFood* h : order) take(*h, food_code::kCattle, owe_cattle);
    owe_small += owe_cattle * kSmallPerCow;
    for (const HouseFood* h : order) {
        take(*h, food_code::kSheep, owe_small);
        take(*h, food_code::kGoat, owe_small);
    }
    c.missing = owe_small;
    for (const auto& [house, heads] : paid) {
        Transfer t;
        t.house = house;
        for (std::size_t k = 0; k < heads.size(); ++k) {
            t.heads[k] = -heads[k];
            c.paid[k] += heads[k];
        }
        transfers_.push_back(t);
    }
    if (paid.empty()) {
        world.record_event(event_kind::kCompensationPaid, c.house, c.neighbour,
                           conflict_value::pack_heads({}, conflict_value::kPaid, c.missing, c.id));
    }
    for (std::size_t i = 0; i < paid.size(); ++i) {
        world.record_event(event_kind::kCompensationPaid, paid[i].first, c.neighbour,
                           conflict_value::pack_heads(paid[i].second, conflict_value::kPaid,
                                                      i + 1 == paid.size() ? c.missing : 0, c.id));
    }
}

void ConflictSystem::close(World& world, Conflict& c, std::uint8_t outcome) {
    using namespace conflict_code;
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeStep, c.id, static_cast<std::uint64_t>(today) ^ 0x5A5A5A5AULL));
    c.outcome = outcome;
    c.moment = conflict_value::kClosed;
    c.closed = today;
    const std::size_t closing_event = world.events().size();
    const std::uint32_t subject = c.house != kNobody && c.ours_complain ? c.house : 0;
    const std::uint32_t object = c.house == kNobody ? c.neighbour : c.ours_complain ? c.neighbour : c.house;
    const std::uint8_t from = c.house == kNobody  ? static_cast<std::uint8_t>(c.complainant + 1)
                              : c.ours_complain   ? std::uint8_t{0}
                                                  : static_cast<std::uint8_t>(c.neighbour + 1);
    world.record_event(event_kind::kConflictClosed, subject, object,
                       conflict_value::pack(c.id, c.cause, c.weight, c.scale, from, outcome));
    const bool ours = c.house != kNobody;
    if (ours && c.ours_complain && c.cause == kCauseTheft) settle_theft(world, c, outcome, rng);
    if (ours && !c.ours_complain && outcome == kCompensation) pay_revenge(world, c);
    if (!ours && c.cause == kCauseTheft && (outcome == kFadeAway || outcome == kOath || outcome == kBreak)) {
        // P717: the robbed neighbour, without anything back, hungrier until the harvest.
        const std::int32_t doy = world.date().day_of_year;
        const std::int32_t harvest = harvest_day_of_year();
        const std::int32_t wait = harvest > doy ? harvest - doy : kDaysPerYear - doy + harvest;
        robbed_until_[c.complainant] = std::max(robbed_until_[c.complainant], today + wait);
    }
    // P713: the distrust of the outcome, with its forgetting.
    const auto [a, b] = pair_of(c);
    const bool grave = c.weight >= 3 && (outcome == kFadeAway || outcome == kOath || outcome == kBreak);
    const auto years = [&](bool g) {
        return static_cast<std::int32_t>(g ? rng.uniform_int(p.forget_grave_years_min, p.forget_grave_years_max)
                                           : rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max));
    };
    const std::int32_t distrust = data_.outcomes[outcome].distrust;
    if (distrust > 0) add_grudge(a, b, distrust, today, years(grave), c.id);
    if (c.missing > 0) add_grudge(a, b, kUnpaidDistrust, today, years(false), c.id);
    if (outcome == kBreak) {
        // P714: the account stays open for the light forgetting.
        accounts_.push_back(OpenAccount{a, b, today + static_cast<std::int64_t>(years(false)) * kDaysPerYear});
    }
    if (outcome == kFight) {
        if (c.cause == kCauseTheft) {
            // P715: those who went for their own are owed a revenge.
            Conflict r;
            r.cause = kCauseRevenge;
            r.scale = c.scale;
            const ConflictCause& revenge = data_.causes[kCauseRevenge];
            r.weight = revenge.weight_from_origin ? std::max(revenge.weight, c.weight) : revenge.weight;
            r.witnesses = true;
            r.origin = static_cast<std::int64_t>(closing_event);
            r.parent = c.id;
            r.chain = static_cast<std::uint8_t>(std::min(255, c.chain + 1));
            r.root = c.root;
            if (ours) {
                r.house = c.claims.empty() ? c.house : c.claims.front().house;
                r.neighbour = c.neighbour;
                r.ours_complain = false;
            } else {
                r.house = kNobody;
                r.neighbour = c.complainant;
                r.complainant = c.neighbour;
            }
            spawn_.push_back(std::move(r));
        } else {
            // A revenge's fight: one theft out of the daily draw, tomorrow night.
            ForcedTheft f;
            f.thief = ours ? c.neighbour : c.complainant;
            f.victim = ours ? conflict_value::kNoNeighbour : c.neighbour;
            forced_.push_back(f);
            links_.push_back(Link{f.thief, f.victim, today + 1, c.id});
        }
    }
    recompute_distrust(today);
}

// ------------------------------------------------------------------ distrust

void ConflictSystem::add_grudge(std::uint8_t a, std::uint8_t b, std::int32_t amount, std::int64_t today,
                                std::int32_t years, std::uint32_t conflict) {
    Grudge g;
    g.a = a;
    g.b = b;
    g.amount = amount;
    g.from = today;
    g.until = today + std::max<std::int64_t>(1, static_cast<std::int64_t>(years) * kDaysPerYear);
    g.conflict = conflict;
    grudges_.push_back(g);
}

void ConflictSystem::recompute_distrust(std::int64_t today) {
    std::erase_if(grudges_, [today](const Grudge& g) { return g.until <= today; });
    distrust_us_.fill(0);
    for (auto& row : distrust_pair_) row.fill(0);
    for (const Grudge& g : grudges_) {
        const std::int64_t left = std::min(g.until - today, g.until - g.from);
        const std::int64_t part = static_cast<std::int64_t>(g.amount) * left / (g.until - g.from);
        if (g.a == conflict_value::kNoNeighbour) {
            if (g.b < neighbour_code::kCount) {
                distrust_us_[g.b] = static_cast<std::int32_t>(std::min<std::int64_t>(100, distrust_us_[g.b] + part));
            }
        } else if (g.a < neighbour_code::kCount && g.b < neighbour_code::kCount) {
            const std::int32_t v = static_cast<std::int32_t>(std::min<std::int64_t>(100, distrust_pair_[g.a][g.b] + part));
            distrust_pair_[g.a][g.b] = v;
            distrust_pair_[g.b][g.a] = v;
        }
    }
    distrust_day_ = today;
}

void ConflictSystem::refresh_open(std::int64_t today) {
    std::erase_if(accounts_, [today](const OpenAccount& a) { return a.until <= today; });
    open_us_.fill(0);
    for (auto& row : open_pair_) row.fill(false);
    const auto mark = [&](std::uint8_t a, std::uint8_t b) {
        if (a == conflict_value::kNoNeighbour) {
            if (b < neighbour_code::kCount) ++open_us_[b];
        } else if (a < neighbour_code::kCount && b < neighbour_code::kCount) {
            open_pair_[a][b] = true;
            open_pair_[b][a] = true;
        }
    };
    for (const std::uint32_t id : open_) {
        const auto [a, b] = pair_of(conflicts_[id - 1]);
        mark(a, b);
    }
    for (const OpenAccount& acc : accounts_) mark(acc.a, acc.b);
}

// ------------------------------------------------------------------ the day

void ConflictSystem::on_day(World& world) {
    if (!enabled_) return;
    const std::int64_t today = world.days_elapsed();
    transfers_.clear();
    fame_.fill(0);
    forced_.clear();
    outputs_day_ = today;
    if (day_of_month(world.date().day_of_year) == 1) recompute_distrust(today);
    std::erase_if(links_, [today](const Link& l) { return l.day < today - 1; });
    read_thefts(world);
    std::vector<std::uint32_t> due;
    for (const std::uint32_t id : open_) {
        if (conflicts_[id - 1].due <= today) due.push_back(id);
    }
    for (const std::uint32_t id : due) step(world, conflicts_[id - 1]);
    std::erase_if(open_, [this](std::uint32_t id) { return !conflicts_[id - 1].open(); });
    std::vector<Conflict> spawned = std::move(spawn_);
    spawn_.clear();
    for (Conflict& c : spawned) open_conflict(world, std::move(c));
    refresh_open(today);
}

// ------------------------------------------------------------------ save

std::uint64_t ConflictSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, enabled_ ? 1 : 0);
    h = hash_mix(h, settlement_);
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(distrust_day_));
    h = hash_mix(h, conflicts_.size());
    for (const Conflict& c : conflicts_) {
        for (const std::uint64_t v :
             {std::uint64_t{c.id}, std::uint64_t{c.cause}, std::uint64_t{c.scale}, std::uint64_t{c.weight},
              std::uint64_t{c.moment}, std::uint64_t{c.outcome}, std::uint64_t{c.house}, std::uint64_t{c.neighbour},
              std::uint64_t{c.complainant}, std::uint64_t{c.ours_complain ? 1U : 0U},
              std::uint64_t{c.witnesses ? 1U : 0U}, std::uint64_t{c.repeat}, std::uint64_t{c.mediator},
              std::uint64_t{c.chain}, std::uint64_t{c.root}, std::uint64_t{c.parent},
              static_cast<std::uint64_t>(c.origin), static_cast<std::uint64_t>(c.opened),
              static_cast<std::uint64_t>(c.due), static_cast<std::uint64_t>(c.closed),
              static_cast<std::uint64_t>(static_cast<std::int64_t>(c.missing))}) {
            h = hash_mix(h, v);
        }
        h = hash_mix(h, c.claims.size());
        for (const ConflictClaim& k : c.claims) {
            h = hash_mix(h, k.house);
            for (const std::int32_t n : k.heads) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n)));
        }
        for (const auto* a : {&c.returned, &c.offence, &c.paid}) {
            for (const std::int32_t n : *a) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n)));
        }
    }
    h = hash_mix(h, grudges_.size());
    for (const Grudge& g : grudges_) {
        h = hash_mix(h, g.a);
        h = hash_mix(h, g.b);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(g.amount)));
        h = hash_mix(h, static_cast<std::uint64_t>(g.from));
        h = hash_mix(h, static_cast<std::uint64_t>(g.until));
        h = hash_mix(h, g.conflict);
    }
    h = hash_mix(h, accounts_.size());
    for (const OpenAccount& a : accounts_) {
        h = hash_mix(h, a.a);
        h = hash_mix(h, a.b);
        h = hash_mix(h, static_cast<std::uint64_t>(a.until));
    }
    h = hash_mix(h, links_.size());
    for (const Link& l : links_) {
        h = hash_mix(h, l.thief);
        h = hash_mix(h, l.victim);
        h = hash_mix(h, static_cast<std::uint64_t>(l.day));
        h = hash_mix(h, l.parent);
    }
    for (const std::int64_t d : robbed_until_) h = hash_mix(h, static_cast<std::uint64_t>(d));
    h = hash_mix(h, static_cast<std::uint64_t>(outputs_day_));
    h = hash_mix(h, transfers_.size());
    for (const Transfer& t : transfers_) {
        h = hash_mix(h, t.house);
        for (const std::int32_t n : t.heads) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(n)));
        h = hash_mix(h, static_cast<std::uint64_t>(t.kcal));
    }
    for (const std::int32_t f : fame_) h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(f)));
    h = hash_mix(h, forced_.size());
    for (const ForcedTheft& f : forced_) {
        h = hash_mix(h, f.thief);
        h = hash_mix(h, f.victim);
    }
    return h;
}

void ConflictSystem::save(Writer& out) const {
    if (!enabled_) return;  // an empty block, as before this system existed
    out.u64(data_.fingerprint);
    out.u32(settlement_);
    out.i64(enabled_day_);
    out.i64(distrust_day_);
    out.u32(static_cast<std::uint32_t>(conflicts_.size()));
    for (const Conflict& c : conflicts_) {
        out.u8(c.cause);
        out.u8(c.scale);
        out.u8(c.weight);
        out.u8(c.moment);
        out.u8(c.outcome);
        out.u32(c.house);
        out.u8(c.neighbour);
        out.u8(c.complainant);
        out.boolean(c.ours_complain);
        out.boolean(c.witnesses);
        out.u8(c.repeat);
        out.u8(c.mediator);
        out.u8(c.chain);
        out.u32(c.root);
        out.u32(c.parent);
        out.i64(c.origin);
        out.i64(c.opened);
        out.i64(c.due);
        out.i64(c.closed);
        out.i32(c.missing);
        out.u32(static_cast<std::uint32_t>(c.claims.size()));
        for (const ConflictClaim& k : c.claims) {
            out.u32(k.house);
            for (const std::int32_t n : k.heads) out.i32(n);
        }
        for (const auto* a : {&c.returned, &c.offence, &c.paid}) {
            for (const std::int32_t n : *a) out.i32(n);
        }
    }
    out.u32(static_cast<std::uint32_t>(grudges_.size()));
    for (const Grudge& g : grudges_) {
        out.u8(g.a);
        out.u8(g.b);
        out.i32(g.amount);
        out.i64(g.from);
        out.i64(g.until);
        out.u32(g.conflict);
    }
    out.u32(static_cast<std::uint32_t>(accounts_.size()));
    for (const OpenAccount& a : accounts_) {
        out.u8(a.a);
        out.u8(a.b);
        out.i64(a.until);
    }
    out.u32(static_cast<std::uint32_t>(links_.size()));
    for (const Link& l : links_) {
        out.u8(l.thief);
        out.u8(l.victim);
        out.i64(l.day);
        out.u32(l.parent);
    }
    for (const std::int64_t d : robbed_until_) out.i64(d);
    out.i64(outputs_day_);
    out.u32(static_cast<std::uint32_t>(transfers_.size()));
    for (const Transfer& t : transfers_) {
        out.u32(t.house);
        for (const std::int32_t n : t.heads) out.i32(n);
        out.i64(t.kcal);
    }
    for (const std::int32_t f : fame_) out.i32(f);
    out.u32(static_cast<std::uint32_t>(forced_.size()));
    for (const ForcedTheft& f : forced_) {
        out.u8(f.thief);
        out.u8(f.victim);
    }
}

bool ConflictSystem::load(Reader& in) {
    spawn_.clear();
    if (in.at_end()) {
        enabled_ = false;
        settlement_ = kNoSettlement;
        conflicts_.clear();
        open_.clear();
        grudges_.clear();
        accounts_.clear();
        links_.clear();
        robbed_until_.fill(-1);
        outputs_day_ = -1;
        transfers_.clear();
        fame_.fill(0);
        forced_.clear();
        distrust_day_ = -1;
        recompute_distrust(0);
        refresh_open(0);
        return true;
    }
    constexpr std::int64_t kMaxDay = std::int64_t{1} << 40;
    const auto day_ok = [](std::int64_t d) { return d >= -1 && d <= kMaxDay; };
    const auto heads_ok = [](std::int32_t n) { return n >= -255 * 64 && n <= 255 * 64; };
    const auto code_or_none = [](std::uint8_t c) { return c < neighbour_code::kCount || c == conflict_value::kNoNeighbour; };
    if (in.u64() != data_.fingerprint) return false;
    const SettlementId settlement = in.u32();
    const std::int64_t enabled_day = in.i64();
    const std::int64_t distrust_day = in.i64();
    const std::uint32_t count = in.u32();
    if (!in.ok() || settlement == kNoSettlement || enabled_day < 0 || enabled_day > kMaxDay || !day_ok(distrust_day) ||
        count > kMaxConflicts || count > in.remaining() / 40) {
        return false;
    }
    std::vector<Conflict> conflicts(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        Conflict& c = conflicts[i];
        c.id = i + 1;
        c.cause = in.u8();
        c.scale = in.u8();
        c.weight = in.u8();
        c.moment = in.u8();
        c.outcome = in.u8();
        c.house = in.u32();
        c.neighbour = in.u8();
        c.complainant = in.u8();
        c.ours_complain = in.boolean();
        c.witnesses = in.boolean();
        c.repeat = in.u8();
        c.mediator = in.u8();
        c.chain = in.u8();
        c.root = in.u32();
        c.parent = in.u32();
        c.origin = in.i64();
        c.opened = in.i64();
        c.due = in.i64();
        c.closed = in.i64();
        c.missing = in.i32();
        const std::uint32_t claims = in.u32();
        if (!in.ok() || c.cause >= conflict_code::kCauses || c.scale >= conflict_scale::kCount || c.weight < 1 ||
            c.weight > conflict_code::kWeights || c.moment < conflict_value::kM1 || c.moment > conflict_value::kClosed ||
            c.outcome > conflict_code::kOutcomes || (c.moment == conflict_value::kClosed) != (c.outcome < conflict_code::kOutcomes) ||
            c.neighbour >= neighbour_code::kCount || !code_or_none(c.complainant) || !code_or_none(c.mediator) ||
            (c.house == kNobody && (c.complainant >= neighbour_code::kCount || c.complainant == c.neighbour)) ||
            c.repeat > 2 || c.chain < 1 || c.root < 1 || c.root > c.id || c.parent >= c.id || c.origin < -1 ||
            c.opened < 0 || c.opened > kMaxDay || !day_ok(c.due) || !day_ok(c.closed) || c.missing < 0 ||
            c.missing > 255 || claims > kMaxClaims || claims > in.remaining() / 20) {
            return false;
        }
        c.claims.resize(claims);
        for (ConflictClaim& k : c.claims) {
            k.house = in.u32();
            for (std::int32_t& n : k.heads) {
                n = in.i32();
                if (!heads_ok(n) || n < 0) return false;
            }
            if (!in.ok() || k.house == kNobody) return false;
        }
        for (auto* a : {&c.returned, &c.offence, &c.paid}) {
            for (std::int32_t& n : *a) {
                n = in.i32();
                if (!in.ok() || n < 0 || !heads_ok(n)) return false;
            }
        }
    }
    const std::uint32_t grudges = in.u32();
    if (!in.ok() || grudges > kMaxConflicts * 2 || grudges > in.remaining() / 26) return false;
    std::vector<Grudge> grudge_list(grudges);
    for (Grudge& g : grudge_list) {
        g.a = in.u8();
        g.b = in.u8();
        g.amount = in.i32();
        g.from = in.i64();
        g.until = in.i64();
        g.conflict = in.u32();
        if (!in.ok() || !code_or_none(g.a) || g.b >= neighbour_code::kCount || g.amount < 0 || g.amount > 100 ||
            g.from < 0 || g.from > kMaxDay || g.until <= g.from || g.until > kMaxDay * 2 || g.conflict < 1 ||
            g.conflict > count) {
            return false;
        }
    }
    const std::uint32_t accounts = in.u32();
    if (!in.ok() || accounts > kMaxConflicts || accounts > in.remaining() / 10) return false;
    std::vector<OpenAccount> account_list(accounts);
    for (OpenAccount& a : account_list) {
        a.a = in.u8();
        a.b = in.u8();
        a.until = in.i64();
        if (!in.ok() || !code_or_none(a.a) || a.b >= neighbour_code::kCount || a.until < 0 || a.until > kMaxDay * 2) {
            return false;
        }
    }
    const std::uint32_t links = in.u32();
    if (!in.ok() || links > kMaxConflicts || links > in.remaining() / 14) return false;
    std::vector<Link> link_list(links);
    for (Link& l : link_list) {
        l.thief = in.u8();
        l.victim = in.u8();
        l.day = in.i64();
        l.parent = in.u32();
        if (!in.ok() || l.thief >= neighbour_code::kCount || !code_or_none(l.victim) || l.day < 0 || l.day > kMaxDay ||
            l.parent < 1 || l.parent > count) {
            return false;
        }
    }
    std::array<std::int64_t, neighbour_code::kCount> robbed{};
    for (std::int64_t& d : robbed) {
        d = in.i64();
        if (!in.ok() || !day_ok(d)) return false;
    }
    const std::int64_t outputs_day = in.i64();
    const std::uint32_t transfers = in.u32();
    if (!in.ok() || !day_ok(outputs_day) || transfers > kMaxConflicts || transfers > in.remaining() / 28) return false;
    std::vector<Transfer> transfer_list(transfers);
    for (Transfer& t : transfer_list) {
        t.house = in.u32();
        for (std::int32_t& n : t.heads) {
            n = in.i32();
            if (!heads_ok(n)) return false;
        }
        t.kcal = in.i64();
        if (!in.ok() || t.house == kNobody || t.kcal > 0 || t.kcal < -(std::int64_t{1} << 40)) return false;
    }
    std::array<std::int32_t, neighbour_code::kCount> fame{};
    for (std::int32_t& f : fame) {
        f = in.i32();
        if (!in.ok() || f < -1000 || f > 1000) return false;
    }
    const std::uint32_t forced = in.u32();
    if (!in.ok() || forced > kMaxConflicts || forced > in.remaining() / 2) return false;
    std::vector<ForcedTheft> forced_list(forced);
    for (ForcedTheft& f : forced_list) {
        f.thief = in.u8();
        f.victim = in.u8();
        if (!in.ok() || f.thief >= neighbour_code::kCount || !code_or_none(f.victim)) return false;
    }
    if (!in.ok() || !in.at_end()) return false;
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = enabled_day;
    conflicts_ = std::move(conflicts);
    open_.clear();
    for (const Conflict& c : conflicts_) {
        if (c.open()) open_.push_back(c.id);
    }
    grudges_ = std::move(grudge_list);
    accounts_ = std::move(account_list);
    links_ = std::move(link_list);
    robbed_until_ = robbed;
    outputs_day_ = outputs_day;
    transfers_ = std::move(transfer_list);
    fame_ = fame;
    forced_ = std::move(forced_list);
    // Derived: the distrust as last computed, the open accounts of the last day.
    recompute_distrust(distrust_day);
    refresh_open(outputs_day_);
    return true;
}

}  // namespace galsim
