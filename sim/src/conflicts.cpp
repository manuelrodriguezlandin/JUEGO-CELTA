#include "galsim/conflicts.hpp"
#include "galsim/weddings.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/outside.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL"
constexpr std::uint64_t kPurposeOpen = 1;  // the first due day of a conflict
constexpr std::uint64_t kPurposeStep = 2;  // a moment of a conflict on a day
constexpr std::uint64_t kPurposeInside = 3;  // a trigger of 3b: (cause, who, day)
// 4-6: stage 4a (conflicts_defence.cpp).
constexpr std::uint64_t kPurposeWarning = 7;  // a warning of a pair: (pair, the season's first day)
constexpr std::uint64_t kPurposeWarnLeave = 8;  // its end: (warning number, the next season's first day)
constexpr std::uint32_t kMaxConflicts = 1'000'000;  // a save refuses more
constexpr std::uint32_t kMaxClaims = 64;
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

// Stage 4a: whether a conflict carries something of the block's third part.
bool marked(const Conflict& c) {
    return any(c.chased) || c.talked || c.thieves != 0 || c.life;
}

}  // namespace

ConflictSystem::ConflictSystem(ConflictData data, const FoodSystem* food, const NeighbourSystem* neighbours,
                               const AssemblySystem* assembly, const DemographySystem* demography)
    : data_(std::move(data)), food_(food), neighbours_(neighbours), assembly_(assembly), demography_(demography) {
    robbed_until_.fill(-1);
}

bool ConflictSystem::enable(World& world, SettlementId settlement, SettlementId old_castro) {
    // P722 (3b): the neighbours are optional; without them there is only scale A.
    if (enabled_ || food_ == nullptr || !food_->enabled_for(settlement) ||
        (neighbours_ != nullptr && neighbours_->enabled() && neighbours_->settlement() != settlement)) {
        return false;
    }
    enabled_ = true;
    settlement_ = settlement;
    old_castro_ = old_castro;
    house_grudges_.clear();
    aside_.clear();
    boundaries_.clear();
    season_ = static_cast<std::int32_t>(season_of(world.date().day_of_year));
    zone_slots_.clear();
    wood_slots_.clear();
    build_slots_.clear();
    pair_fights_.clear();
    offenders_.clear();
    rearm_.clear();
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
    chases_.clear();
    wounds_.clear();
    neighbour_deaths_.fill(0);
    mortal_.clear();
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
    if (a.inside() || b.inside()) {
        return a.inside() && b.inside() &&
               ((a.house == b.house && a.accused == b.accused) || (a.house == b.accused && a.accused == b.house));
    }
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
    return weights(world, c, nullptr);
}

bool ConflictSystem::leave_ladder(const World& world, const Conflict& c) const {
    if (!c.inside()) return false;
    const ConflictParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const Settlement* castro = world.settlements().find(settlement_);
    if (castro != nullptr && today - castro->founded_day < p.leave_from_days) return false;
    return ladder_of(c.house, c.accused, today, true, c.id).open();
}

Ladder ConflictSystem::ladder_of(PersonId a, PersonId b, std::int64_t today, bool ripe, std::uint32_t except) const noexcept {
    using namespace conflict_code;
    const ConflictParams& p = data_.params;
    const std::int64_t window = static_cast<std::int64_t>(p.ladder_years) * kDaysPerYear;
    const auto pair = [&](const Conflict& c) {
        return c.inside() && !c.open() && c.id != except && c.closed <= today &&
               ((c.house == a && c.accused == b) || (c.house == b && c.accused == a));
    };
    // The last peace between them up to today (P936).
    std::int64_t peace = -1;
    for (const Conflict& c : conflicts_) {
        if (!pair(c)) continue;
        if (c.outcome == kAgreement || c.outcome == kCompensation || c.outcome == kOath || c.outcome == kSettled) {
            peace = std::max(peace, c.closed);
        }
    }
    Ladder breaks;
    Ladder steps;
    std::int32_t grave = 0;
    for (const Conflict& c : conflicts_) {
        if (!pair(c) || c.closed <= peace || today - c.closed > window) continue;
        if (ripe && today - c.closed < p.ladder_min_days) continue;
        if (c.outcome == kBreak) {
            breaks.kind = ladder_kind::kBreak;
            breaks.last_step = std::max(breaks.last_step, c.closed);
        } else if (c.outcome == kFight || c.outcome == kShunning) {
            ++grave;
            steps.last_step = std::max(steps.last_step, c.closed);
        }
    }
    if (breaks.open()) {
        breaks.last_step = std::max(breaks.last_step, steps.last_step);
        return breaks;
    }
    if (grave >= 2) steps.kind = ladder_kind::kTwoSteps;
    return steps.open() ? steps : Ladder{};
}

bool ConflictSystem::pair_fought(PersonId a, PersonId b, std::int64_t today) const noexcept {
    const PersonId lo = std::min(a, b);
    const PersonId hi = std::max(a, b);
    for (const PairFight& f : pair_fights_) {
        if (f.a == lo && f.b == hi) return f.day <= today && today - f.day < data_.params.pair_fight_days;
    }
    return false;
}

std::array<Fixed, conflict_code::kOutcomes> ConflictSystem::weights(const World& world, const Conflict& c, Fixed* quelled) const {
    if (quelled != nullptr) *quelled = Fixed::zero();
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
    // What A has alone (shunning, leaving; 3b) never happens in B or C.
    if (!c.inside()) {
        w[kShunning] = Fixed::zero();
        w[kLeaves] = Fixed::zero();
    }
    w[kSettled] = Fixed::zero();
    for (std::uint8_t o = 0; o < kOutcomes; ++o) w[o] = w[o] * data_.outcomes[o].adjust[c.scale];
    const auto apply = [&](std::uint8_t factor) {
        for (std::uint8_t o = 0; o < kOutcomes; ++o) w[o] = w[o] * data_.factors[factor].multiplier[o];
    };
    if (c.inside()) {
        // 3b (§12.1.4): kinship between the heads of the two houses (almost
        // always), witnesses, hunger of the house offended, repetition and the
        // character of its head; no winter and far, no strength (stage 4).
        if (assembly_ != nullptr) {
            const std::int64_t today = world.days_elapsed();
            const std::vector<PersonId> a = members_of(world, c.house);
            const std::vector<PersonId> b = members_of(world, c.accused);
            const PersonId ha = a.empty() ? kNobody : assembly_->head_of(world, a, today);
            const PersonId hb = b.empty() ? kNobody : assembly_->head_of(world, b, today);
            if (ha != kNobody && hb != kNobody && assembly_->related_houses(world, ha, hb)) apply(kFactorKinship);
        }
        apply(c.witnesses ? kFactorWitnesses : kFactorNoWitnesses);
        if (house_hungry(world, c.house)) apply(kFactorHunger);
    } else {
        const NeighbourParams& np = neighbours_->neighbours().params;
        const std::int32_t kin = c.house != kNobody ? neighbours_->state(c.neighbour).kinship
                                                    : neighbours_->pair_kinship(c.neighbour, c.complainant);
        if (kin >= np.kinship_high) apply(kFactorKinship);
        apply(c.witnesses ? kFactorWitnesses : kFactorNoWitnesses);
        if (neighbours_->state(c.neighbour).hunger >= np.hunger_threshold) apply(kFactorHunger);
    }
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
    // Stage 4a (P765, P772, P784): talked in the encounter, a thief's death,
    // and the strength of the parties (only with the neighbours on).
    if (c.talked) apply(kFactorTalked);
    if (c.thieves == 1) apply(kFactorThieves);
    if (c.thieves == 2) apply(kFactorThievesLate);
    // 0085 (P1415): the claim with proof, and they had denied and sworn.
    bool seen = false;
    for (const TheftCase& k : cases_) {
        if (k.conflict != c.id || !k.proof) continue;
        apply(kFactorProof);
        if (k.lied) apply(kFactorLied);
        // P1465: P1444 only with the beast seen (kHowProof), not caught in the chase.
        seen = beast_seen(world, k);
        break;
    }
    if (defence_on() && c.house != kNobody) {
        const auto [complains, other] = strengths(world, c);
        const ConflictParams& p = data_.params;
        if (complains > Fixed::zero() && complains >= other * p.strength_advantage) apply(kFactorStrongerComplainant);
        const Fixed strong = c.inside() ? p.strong_a : p.strong_bc;
        if (complains >= strong && other >= strong) apply(kFactorBothStrong);
    }
    if (c.mediator != conflict_value::kNoNeighbour) {
        w[kCompensation] = w[kCompensation] * data_.params.neighbour_mediation;
        w[kAgreement] = w[kAgreement] * data_.params.neighbour_mediation;
    }
    // P802 (QA 1 of 3b): after a fight between the two houses, no other one
    // within pelea_par_dias: its weight fades away (kept apart for the text).
    Fixed capped = Fixed::zero();
    if (c.inside() && w[kFight] > Fixed::zero() && pair_fought(c.house, c.accused, world.days_elapsed())) {
        capped = w[kFight];
        w[kFight] = Fixed::zero();
    }
    // P1444: with its beast seen in another's herd, a house does not let it
    // pass in its first step (M1 never fades away; M2 and M3 as always).
    if (seen && c.moment == conflict_value::kM1) {
        if (quelled != nullptr) *quelled = Fixed::zero();
        w[kFadeAway] = Fixed::zero();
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
    w[kFadeAway] += capped;
    if (quelled != nullptr) *quelled = capped;
    // P800 (QA 1 of 3b): «se va» needs the ladder (not in the castro's first
    // year, and the pair's distrust before this conflict); else it is a break.
    if (c.inside() && w[kLeaves] > Fixed::zero()) {
        if (leave_ladder(world, c)) {
            w[kLeaves] = w[kLeaves] * data_.params.leave_ladder_mult;
        } else {
            w[kBreak] += w[kLeaves];
            w[kLeaves] = Fixed::zero();
        }
    }
    // 3b (P729): «se va» only where a house can leave; else its weight is a break.
    if (c.inside() && w[kLeaves] > Fixed::zero()) {
        PersonId leaver = kNobody;
        if (can_leave(world, c, leaver) == 0) {
            w[kBreak] += w[kLeaves];
            w[kLeaves] = Fixed::zero();
        }
    }
    return w;
}

// ------------------------------------------------------------------ opening

std::uint32_t ConflictSystem::open_conflict(World& world, Conflict c) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    // P731 (3b): one open conflict per pair and cause inside, A or B: a new
    // trigger joins it (it counts as a repetition), without opening.
    if (c.cause != conflict_code::kCauseTheft && c.cause != conflict_code::kCauseRevenge) {
        for (const std::uint32_t id : open_) {
            Conflict& old = conflicts_[id - 1];
            if (!same_parties(old, c) || old.cause != c.cause) continue;
            old.weight = std::max(old.weight, c.weight);
            old.witnesses = old.witnesses || c.witnesses;
            old.repeat = static_cast<std::uint8_t>(std::min(2, old.repeat + 1));
            return 0;
        }
        // CF12: a cause inside does not open beyond abiertos_castro_max open
        // with the castro (the few open ones; thefts and revenges still open).
        std::int32_t ours = 0;
        for (const std::uint32_t id : open_) ours += conflicts_[id - 1].house != kNobody ? 1 : 0;
        // 0085 (P1415): accusing falsely is an offence of ours that always opens.
        if (ours >= p.inside_open_max && !offence_open_) return 0;
    }
    // P714: at most conflictos_abiertos_max open between the same parties; one
    // more joins the oldest of a theft or revenge (its heads and the higher
    // weight), without opening; a cause inside beyond the cap opens nothing.
    if (!c.inside() && neighbours_ != nullptr &&
        open_between(c) >= neighbours_->neighbours().params.open_conflicts_max) {
        const bool stolen = c.cause == conflict_code::kCauseTheft || c.cause == conflict_code::kCauseRevenge;
        for (const std::uint32_t id : open_) {
            Conflict& old = conflicts_[id - 1];
            if (!stolen || !same_parties(old, c) ||
                (old.cause != conflict_code::kCauseTheft && old.cause != conflict_code::kCauseRevenge)) {
                continue;
            }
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
        return 0;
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
    const std::uint32_t object = c.inside()            ? c.accused
                                 : c.house == kNobody  ? c.neighbour
                                 : c.ours_complain     ? c.neighbour
                                                       : c.house;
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

// The fire of a burn that escaped yesterday (M1c; monte.md §10.6, P826; the
// trigger quema_escapada of the cause 7): the field or the roof of a house of
// ours burnt by a house's burn, conflict A (the common's has nobody to claim
// from); another castro's land, conflict B with the house that answers. The
// weight comes in the event; a light one (1) complains by the draw of P725.
void ConflictSystem::read_fires(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::int64_t yesterday = today - 1;
    if (yesterday < enabled_day_ || yesterday < 0 || agenda_ == nullptr || agenda_->planned_day() != today) return;
    const std::span<const Event> all = world.events().events();
    const std::span<const Event> day = world.events().between(yesterday, yesterday);
    if (day.empty()) return;
    const std::size_t base = static_cast<std::size_t>(day.data() - all.data());
    std::vector<std::pair<std::size_t, Event>> fires;  // a copy: opening conflicts writes in the log
    for (std::size_t i = 0; i < day.size(); ++i) {
        if (day[i].kind == event_kind::kFireEscape) fires.emplace_back(base + i, day[i]);
    }
    if (fires.empty()) return;
    const std::span<const Person> people = world.people().all();
    const auto house_here = [&](std::uint32_t m) -> PersonId {
        if (m == kNobody || m > people.size() || people[m - 1].is_dead() || people[m - 1].home != settlement_) return kNobody;
        return agenda_->household_of(m);
    };
    for (const auto& [index, e] : fires) {
        const std::uint8_t kind = mountain_value::kind_of(e.value);
        const std::uint8_t weight = mountain_value::fire_weight(e.value);
        const std::uint8_t origin = mountain_value::fire_origin(e.value);
        const PersonId burner = house_here(e.subject);
        if (weight == 0 || burner == kNobody) continue;
        Conflict c;
        c.cause = conflict_code::kCauseFire;
        c.weight = std::clamp<std::uint8_t>(weight, 1, conflict_code::kWeights);
        c.site = mountain_value::site_of(e.value);
        c.witnesses = true;  // the whole crew saw it
        if (kind == mountain_code::kNeighbour) {
            const auto n = static_cast<std::uint8_t>(e.object);
            if (neighbours_ == nullptr || !neighbours_->enabled() || n >= neighbour_code::kCount ||
                !neighbours_->exists(world, n, world.date().year)) {
                continue;
            }
            c.scale = neighbours_->neighbours().neighbours[n].scale;
            c.house = burner;
            c.neighbour = n;
            c.ours_complain = false;
        } else if (kind == mountain_code::kField || kind == mountain_code::kRoof) {
            if (origin != mountain_code::kOriginHouse && origin != mountain_code::kOriginAsked) continue;
            const PersonId hurt = house_here(e.object);
            if (hurt == kNobody || hurt == burner) continue;
            c.scale = conflict_scale::kA;
            c.house = hurt;
            c.accused = burner;
            c.neighbour = 0;
            c.ours_complain = true;
        } else {
            continue;
        }
        Rng rng = world.stream(stream_key(kPurposeInside, std::uint64_t{conflict_code::kCauseFire} << 40 ^ index,
                                          static_cast<std::uint64_t>(today)));
        grievance(world, std::move(c), rng, 0);
    }
}

// An overdue debt (E2c, economia.md §16.4, P1073): the house owed claims from
// the house that owes, cause 2 «trabajo» (work and debts), with the weight the
// food wrote in the event (1, or 2 above deuda_conflicto_dias of its need). A
// light one complains by the draw of P725, as every grievance.
void ConflictSystem::read_debts(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::int64_t yesterday = today - 1;
    if (yesterday < enabled_day_ || yesterday < 0 || agenda_ == nullptr || agenda_->planned_day() != today) return;
    const std::span<const Event> all = world.events().events();
    const std::span<const Event> day = world.events().between(yesterday, yesterday);
    if (day.empty()) return;
    const std::size_t base = static_cast<std::size_t>(day.data() - all.data());
    std::vector<std::pair<std::size_t, Event>> debts;  // a copy: opening conflicts writes in the log
    for (std::size_t i = 0; i < day.size(); ++i) {
        if (day[i].kind == event_kind::kDebtOverdue) debts.emplace_back(base + i, day[i]);
    }
    if (debts.empty()) return;
    const std::span<const Person> people = world.people().all();
    const auto house_here = [&](std::uint32_t m) -> PersonId {
        if (m == kNobody || m > people.size() || people[m - 1].is_dead() || people[m - 1].home != settlement_) return kNobody;
        return agenda_->household_of(m);
    };
    for (const auto& [index, e] : debts) {
        const PersonId owes = house_here(e.subject);
        const PersonId owed = house_here(e.object);
        if (owes == kNobody || owed == kNobody || owes == owed) continue;
        Conflict c;
        c.cause = conflict_code::kCauseWork;
        c.scale = conflict_scale::kA;
        c.weight = std::clamp<std::uint8_t>(loan_value::field(e.value, 0), 1, conflict_code::kWeights);
        c.house = owed;
        c.accused = owes;
        c.neighbour = 0;
        c.ours_complain = true;
        c.site = conflict_value::kSiteDebt;
        c.witnesses = true;  // the loan was given before the castro
        Rng rng = world.stream(stream_key(kPurposeInside, (std::uint64_t{conflict_code::kCauseWork} << 40 | std::uint64_t{1} << 39) ^ index,
                                          static_cast<std::uint64_t>(today)));
        grievance(world, std::move(c), rng, 0);
    }
}

std::uint32_t ConflictSystem::open_test_conflict(World& world, std::uint8_t cause, PersonId house,
                                                 std::uint8_t neighbour, std::uint8_t complainant, bool ours_complain,
                                                 std::uint8_t weight,
                                                 const std::array<std::int32_t, food_code::kSpecies>& heads,
                                                 bool witnesses) {
    if (!enabled_ || neighbours_ == nullptr || !neighbours_->enabled() ||
        (cause != conflict_code::kCauseTheft && cause != conflict_code::kCauseRevenge) ||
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

std::uint32_t ConflictSystem::open_test_house_conflict(World& world, std::uint8_t cause, PersonId house,
                                                       PersonId accused, std::uint8_t weight, bool witnesses,
                                                       PersonId who, PersonId whom, std::uint8_t site) {
    if (!enabled_ || cause >= conflict_code::kCauses || cause == conflict_code::kCauseTheft ||
        cause == conflict_code::kCauseRevenge || cause == conflict_code::kCauseFire || weight < 1 ||
        weight > conflict_code::kWeights || house == kNobody || accused == kNobody || house == accused) {
        return 0;
    }
    Conflict c;
    c.cause = cause;
    c.scale = conflict_scale::kA;
    c.house = house;
    c.accused = accused;
    c.neighbour = 0;
    c.weight = weight;
    c.witnesses = witnesses;
    c.who = who;
    c.whom = whom;
    c.site = site;
    const std::uint32_t id = open_conflict(world, std::move(c));
    refresh_open(world.days_elapsed());
    return id;
}

bool ConflictSystem::close_test_conflict(World& world, std::uint32_t id, std::uint8_t outcome, bool quelled) {
    if (!enabled_ || id < 1 || id > conflicts_.size() || !conflicts_[id - 1].open() || outcome >= conflict_code::kOutcomes) {
        return false;
    }
    if (quelled && outcome == conflict_code::kFadeAway && conflicts_[id - 1].inside()) conflicts_[id - 1].quelled = true;
    close(world, conflicts_[id - 1], outcome);
    std::erase_if(open_, [this](std::uint32_t k) { return !conflicts_[k - 1].open(); });
    std::vector<Conflict> spawned = std::move(spawn_);
    spawn_.clear();
    for (Conflict& c : spawned) open_conflict(world, std::move(c));
    flush_life(world);
    refresh_open(world.days_elapsed());
    refresh_aside(world);
    return true;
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

void ConflictSystem::step(World& world, Conflict& c, const std::uint8_t* side) {
    using namespace conflict_code;
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeStep, c.id, static_cast<std::uint64_t>(today)));
    if (c.moment == conflict_value::kM2 && c.scale == conflict_scale::kB && c.mediator == conflict_value::kNoNeighbour) {
        offer_mediation(world, c, rng);
    }
    Fixed quelled = Fixed::zero();
    const std::array<Fixed, kOutcomes> w = side != nullptr ? mediated(world, c, *side, &quelled) : weights(world, c, &quelled);
    // M3 of A also sets aside or sends a house away (3b; zero weight elsewhere),
    // and fades away by a fight it cannot have (P802; zero weight elsewhere).
    std::array<std::uint8_t, 5> here{kOutcomes, kOutcomes, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM1) here = {kFadeAway, kAgreement, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM2) here = {kCompensation, kOath, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM3) here = {kShunning, kFight, kBreak, kLeaves, kFadeAway};
    std::int64_t total = 0;
    for (const Fixed f : w) total += f.raw();
    if (total <= 0) {
        // Nothing can happen any more: it fades away.
        close(world, c, kFadeAway);
        return;
    }
    std::int64_t pick = rng.uniform_int(0, total - 1);
    for (const std::uint8_t o : here) {
        if (o >= kOutcomes) continue;
        if (pick < w[o].raw()) {
            // Its own «se apaga» first, then the fight's (P802).
            if (o == kFadeAway && pick >= (w[o] - quelled).raw()) c.quelled = true;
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
    // Ceded without proof (0085): what they gave back is counted already.
    const bool all = (outcome == kAgreement && !ceded_close_) || outcome == kCompensation || outcome == kRecovered;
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
    if (outcome == kAgreement || outcome == kCompensation || outcome == kFight || outcome == kRecovered) {
        fame_[c.neighbour] += np.fame_up;
    }
    if (outcome == kFadeAway || outcome == kBreak) fame_[c.neighbour] -= np.fame_down;
}

void ConflictSystem::pay_revenge(World& world, Conflict& c) {
    // P750 (was P715): venganza_pago_menores small heads, sheep and then
    // goats, never a cow; from the house that went, then its kin houses (P721).
    std::int32_t owe_small = data_.params.revenge_small_heads;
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
    // P729: a house that cannot leave today (the led one, someone in bed, no
    // Alto do Castro) breaks instead.
    PersonId leaver = kNobody;
    if (outcome == kLeaves && (!c.inside() || can_leave(world, c, leaver) == 0)) outcome = kBreak;
    c.outcome = outcome;
    c.moment = conflict_value::kClosed;
    c.closed = today;
    const std::size_t closing_event = world.events().size();
    const std::uint32_t subject = c.house != kNobody && c.ours_complain ? c.house : 0;
    const std::uint32_t object = c.inside()           ? c.accused
                                 : c.house == kNobody ? c.neighbour
                                 : c.ours_complain    ? c.neighbour
                                                      : c.house;
    const std::uint8_t from = c.house == kNobody  ? static_cast<std::uint8_t>(c.complainant + 1)
                              : c.ours_complain   ? std::uint8_t{0}
                                                  : static_cast<std::uint8_t>(c.neighbour + 1);
    world.record_event(event_kind::kConflictClosed, subject, object,
                       conflict_value::pack(c.id, c.cause, c.weight, c.scale, from, outcome));
    const bool ours = c.house != kNobody;
    const bool stolen = c.cause == kCauseTheft || c.cause == kCauseRevenge;
    if (ours && c.ours_complain && c.cause == kCauseTheft) settle_theft(world, c, outcome, rng);
    if (ours && c.life) settle_life(world, c, outcome);
    if (ours && !c.life && !c.ours_complain && c.cause == kCauseRevenge && outcome == kCompensation) pay_revenge(world, c);
    // Stage 4a: a fight of M3 brings wounds (§16.1.8).
    if (outcome == kFight) fight_wounds(world, c, rng);
    if (ours && !stolen) settle_inside(world, c, outcome);
    if (outcome == kLeaves) leave(world, c, leaver);
    // P944: a peace between two houses of ours cuts the warning of the pair.
    if (c.inside() && !warnings_.empty() &&
        (outcome == kAgreement || outcome == kCompensation || outcome == kOath || outcome == kSettled)) {
        peace_cuts_warning(world, c);
    }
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
    const std::int32_t distrust = data_.outcomes[after_clash_ && outcome == kRecovered ? kFight : outcome].distrust;
    if (c.inside()) {
        if (distrust > 0) add_house_grudge(c.house, c.accused, distrust, today, years(grave), c.id);
    } else {
        if (distrust > 0) add_grudge(a, b, distrust, today, years(grave), c.id);
        if (c.missing > 0) add_grudge(a, b, kUnpaidDistrust, today, years(false), c.id);
    }
    if (outcome == kBreak && !c.inside()) {
        // P714: the account stays open for the light forgetting.
        accounts_.push_back(OpenAccount{a, b, today + static_cast<std::int64_t>(years(false)) * kDaysPerYear});
    }
    if (outcome == kFight && c.inside()) {
        // P802: the last fight of the pair.
        const PersonId lo = std::min(c.house, c.accused);
        const PersonId hi = std::max(c.house, c.accused);
        auto it = std::lower_bound(pair_fights_.begin(), pair_fights_.end(), std::pair{lo, hi},
                                   [](const PairFight& f, const std::pair<PersonId, PersonId>& k) {
                                       return f.a != k.first ? f.a < k.first : f.b < k.second;
                                   });
        if (it != pair_fights_.end() && it->a == lo && it->b == hi) {
            it->day = today;
        } else {
            pair_fights_.insert(it, PairFight{lo, hi, today});
        }
    }
    if (outcome == kFight && (!stolen || c.inside())) {
        // P727: the other party opens one against the first, for insults,
        // honour and fights, with the same weight.
        Conflict r;
        r.cause = kCauseInsults;
        r.scale = c.scale;
        r.weight = c.weight;
        r.witnesses = true;
        r.origin = static_cast<std::int64_t>(closing_event);
        r.parent = c.id;
        r.chain = static_cast<std::uint8_t>(std::min(255, c.chain + 1));
        r.root = c.root;
        if (c.inside()) {
            r.house = c.accused;
            r.accused = c.house;
        } else if (ours) {
            r.house = c.house;
            r.neighbour = c.neighbour;
            r.ours_complain = !c.ours_complain;
        } else {
            r.house = kNobody;
            r.neighbour = c.complainant;
            r.complainant = c.neighbour;
        }
        spawn_.push_back(std::move(r));
    } else if (outcome == kFight) {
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

// P1701: what the gift takes off comes off the grudges of `neighbour`
// towards us that exist today (the longest-lasting first), never below 0 and
// never more than the distrust shown: a gift does not pay for future offences.
void ConflictSystem::ease_grudges(std::uint8_t neighbour, std::int32_t amount, std::int64_t today) {
    recompute_distrust(today);
    std::int64_t left = std::min<std::int64_t>(amount, distrust_us(neighbour));
    while (left > 0) {
        Grudge* best = nullptr;
        std::int64_t best_part = 0;
        for (Grudge& g : grudges_) {
            if (g.a != conflict_value::kNoNeighbour || g.b != neighbour || g.amount <= 0 || g.until <= today) continue;
            const std::int64_t span = g.until - g.from;
            const std::int64_t part = static_cast<std::int64_t>(g.amount) * std::min(g.until - today, span) / span;
            if (part <= 0) continue;
            if (best == nullptr || g.until > best->until) {
                best = &g;
                best_part = part;
            }
        }
        if (best == nullptr) break;
        const std::int64_t take = std::min(left, best_part);
        // The amount whose part today is best_part - take, exactly (rounded up).
        const std::int64_t span = best->until - best->from;
        const std::int64_t rest = std::min(best->until - today, span);
        const std::int64_t want = best_part - take;
        best->amount = static_cast<std::int32_t>(want <= 0 ? 0 : (want * span + rest - 1) / rest);
        left -= take;
    }
    recompute_distrust(today);
}

void ConflictSystem::read_outside(const World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Event> day = world.events().between(today, today);
    if (day.empty()) return;
    std::vector<Event> found;  // a copy: nothing here writes in the log, but stay safe
    for (const Event& e : day) {
        if (e.subject != settlement_) continue;
        if (e.kind == event_kind::kDelivery ||
            (e.kind == event_kind::kNeighbourGives && outside_value::gives_what(e.value) == outside_code::kNoReturn)) {
            found.push_back(e);
        }
    }
    for (const Event& e : found) {
        if (e.kind == event_kind::kDelivery) {
            const outside_value::Delivery d = outside_value::delivery_of(e.value);
            if (d.neighbour < neighbour_code::kCount && d.distrust > 0) ease_grudges(d.neighbour, d.distrust, today);
            continue;
        }
        const std::uint8_t n = outside_value::gives_neighbour(e.value);
        const std::int32_t amount = outside_value::gives_distrust(e.value);
        if (n >= neighbour_code::kCount || amount <= 0 || neighbours_ == nullptr) continue;
        const std::int32_t year = world.date().year;
        for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
            if (c == n || neighbours_->neighbours().neighbours[c].kind != neighbour_code::kCastro || !neighbours_->exists(world, c, year)) continue;
            add_grudge(c, n, amount, today, data_.params.forget_light_years_min, 0);
        }
        recompute_distrust(today);
    }
}

std::uint8_t ConflictSystem::grudge_weight(const Grudge& g) const noexcept {
    if (g.conflict == 0 || g.conflict > conflicts_.size()) return 1;
    const Conflict& c = conflicts_[g.conflict - 1];
    return c.life ? std::uint8_t{4} : c.weight;
}

// CF18 (ADR 0094, §18.4, P1725): a wedding of one of ours with a neighbour
// closes the greatest living grudge of weight <= 3 between us and it (an
// account of a life only closes with a compensation or the wedding of an
// alliance, Fase 5).
void ConflictSystem::read_weddings(World& world) {
    const std::int64_t today = world.days_elapsed();
    if (weddings_ == nullptr || !weddings_->enabled() || weddings_->recorded_day() != today) return;
    bool closed = false;
    for (const Event& e : world.events().between(today, today)) {
        if (e.kind != event_kind::kNeighbourMarriage || e.subject == 0 || wedding_value::between_of(e.value)) continue;
        const std::uint8_t n = wedding_value::neighbour_of(e.value);
        std::size_t best = grudges_.size();
        std::int64_t most = 0;
        for (std::size_t i = 0; i < grudges_.size(); ++i) {
            const Grudge& g = grudges_[i];
            if (g.a != conflict_value::kNoNeighbour || g.b != n || g.until <= today || grudge_weight(g) > 3) continue;
            const std::int64_t left = std::min(g.until - today, g.until - g.from);
            const std::int64_t part = static_cast<std::int64_t>(g.amount) * left / (g.until - g.from);
            if (part > most) {
                most = part;
                best = i;
            }
        }
        if (best < grudges_.size()) {
            grudges_.erase(grudges_.begin() + static_cast<std::ptrdiff_t>(best));
            closed = true;
        }
    }
    if (closed) recompute_distrust(today);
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
                // 0085 (P1416): a part may be negative (cleared after showing the herd).
                distrust_us_[g.b] = static_cast<std::int32_t>(std::clamp<std::int64_t>(distrust_us_[g.b] + part, 0, 100));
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
    motive_open_ = false;
    for (const std::uint32_t id : open_) {
        const Conflict& c = conflicts_[id - 1];
        if (c.inside()) continue;
        const auto [a, b] = pair_of(c);
        mark(a, b);
        if (c.cause == conflict_code::kCauseRevenge && c.house != kNobody && !c.ours_complain) motive_open_ = true;
    }
    for (const OpenAccount& acc : accounts_) {
        mark(acc.a, acc.b);
        if (acc.a == conflict_value::kNoNeighbour) motive_open_ = true;
    }
}

// ------------------------------------------------------------------ the day

void ConflictSystem::on_day(World& world) {
    if (!enabled_) return;
    const std::int64_t today = world.days_elapsed();
    transfers_.clear();
    fame_.fill(0);
    forced_.clear();
    wounds_.clear();
    neighbour_deaths_.fill(0);
    outputs_day_ = today;
    if (day_of_month(world.date().day_of_year) == 1) recompute_distrust(today);
    std::erase_if(links_, [today](const Link& l) { return l.day < today - 1; });
    if (neighbours_ != nullptr && neighbours_->enabled()) read_thefts(world);
    read_fires(world);
    read_debts(world);
    read_outside(world);
    read_weddings(world);
    // Stage 4a: yesterday's theft is chased today; today's deaths of a wound.
    // 0085: at dawn the trail (before the party), the clues of the day after it.
    if (defence_on()) {
        dawn_cases(world);
        resolve_chases(world);
        resolve_raids(world);  // P1412: the party gone to their castro today
        read_deaths(world);
        daily_cases(world);
        raids_alone(world);    // P1412: a bold house with proof goes tomorrow
    }
    inside_triggers(world);
    if (!pleas_.empty()) resolve_pleas(world);  // ADR 0104: the meetings of this evening, before the steps due
    std::vector<std::uint32_t> due;
    for (const std::uint32_t id : open_) {
        // 0085 (P1413): the claim waits while nobody knows who it was.
        // Closed today by the investigation (ceded, dropped, expired): not again (0085).
        if (conflicts_[id - 1].open() && conflicts_[id - 1].due <= today && (cases_.empty() || !claim_waits(id))) due.push_back(id);
    }
    for (const std::uint32_t id : due) step(world, conflicts_[id - 1]);
    std::erase_if(open_, [this](std::uint32_t id) { return !conflicts_[id - 1].open(); });
    std::vector<Conflict> spawned = std::move(spawn_);
    spawn_.clear();
    for (Conflict& c : spawned) open_conflict(world, std::move(c));
    flush_life(world);
    // §18.9: the leaving announced, on the first day of a season (after M3).
    season_warnings(world);
    // Stage 4a: tonight's thefts against us, the party of tomorrow.
    if (defence_on()) {
        prune_plan(world);  // stage 4b: the roles of whoever died or left
        plan_chases(world);
    }
    refresh_open(today);
    refresh_aside(world);
}

// ------------------------------------------------------------------ 3b: the causes inside

namespace {

constexpr std::int64_t kAdultYears = 16;
constexpr std::int64_t kMenMinYears = 16;  // §12.2: the men of 16-45 of the feasts
constexpr std::int64_t kMenMaxYears = 45;

std::uint8_t pick_bit(std::uint16_t mask, Rng& rng) {
    const int n = std::popcount(static_cast<unsigned>(mask));
    if (n <= 0) return conflict_value::kNoNeighbour;
    std::int64_t k = rng.uniform_int(0, n - 1);
    for (std::uint8_t b = 0; b < 16; ++b) {
        if (((static_cast<unsigned>(mask) >> b) & 1U) == 0) continue;
        if (k-- == 0) return b;
    }
    return conflict_value::kNoNeighbour;
}

}  // namespace

std::vector<PersonId> ConflictSystem::members_of(const World& world, PersonId house) const {
    std::vector<PersonId> out;
    const std::span<const Person> all = world.people().all();
    // Today's household of the agenda, when it planned today; else the food's houses.
    if (agenda_ != nullptr && agenda_->planned_day() == world.days_elapsed() && house >= 1 && house <= all.size() &&
        !all[house - 1].is_dead() && all[house - 1].home == settlement_) {
        const PersonId h = agenda_->household_of(house);
        if (h != kNobody) {
            for (const PersonId q : world.people().living()) {
                if (all[q - 1].home == settlement_ && agenda_->household_of(q) == h) out.push_back(q);
            }
            return out;
        }
    }
    const PersonId h = current_house(world, house);
    for (const HouseFood& f : food_->houses(world, settlement_)) {
        if (f.house == h) return f.members;
    }
    return out;
}

bool ConflictSystem::house_hungry(const World& world, PersonId house) const {
    for (const PersonId q : members_of(world, house)) {
        if (food_->hunger_of(q) > 0) return true;
    }
    return false;
}

std::int64_t ConflictSystem::need_day(const World& world, PersonId house) const {
    const PersonId h = current_house(world, house);
    for (const HouseFood& f : food_->houses(world, settlement_)) {
        if (f.house == h) return f.need_day;
    }
    return 0;
}

// One small head (a sheep, else a goat) from one house of ours to another
// (P726); false if the giver has none left today.
bool ConflictSystem::give_small_head(World& world, Conflict& c, PersonId from, PersonId to) {
    const PersonId giver = current_house(world, from);
    const PersonId taker = current_house(world, to);
    if (giver == kNobody || taker == kNobody || giver == taker) return false;
    for (const HouseFood& h : food_->houses(world, settlement_)) {
        if (h.house != giver) continue;
        for (const std::size_t k : {food_code::kSheep, food_code::kGoat}) {
            std::int32_t n = whole(h.heads[k]);
            for (const Transfer& t : transfers_) {
                if (t.house == giver) n += t.heads[k];
            }
            if (n < 1) continue;
            Transfer out;
            out.house = giver;
            out.heads[k] = -1;
            Transfer in;
            in.house = taker;
            in.heads[k] = 1;
            transfers_.push_back(out);
            transfers_.push_back(in);
            c.paid[k] += 1;
            world.record_event(event_kind::kCompensationPaid, giver, taker,
                               conflict_value::pack_heads(in.heads, conflict_value::kInside, 0, c.id));
            return true;
        }
        return false;
    }
    return false;
}

// What an outcome inside moves (P726, P728); the leaving is leave().
void ConflictSystem::settle_inside(World& world, Conflict& c, std::uint8_t outcome) {
    using namespace conflict_code;
    const ConflictParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const auto food_days = [&](PersonId from, PersonId to, std::int32_t days) {
        const PersonId giver = current_house(world, from);
        const std::int64_t kcal = need_day(world, to == kNobody ? from : to) * days;
        if (giver == kNobody || kcal <= 0) return;
        Transfer t;
        t.house = giver;
        t.kcal = -kcal;
        t.to = to == kNobody ? kNobody : current_house(world, to);
        transfers_.push_back(t);
    };
    const auto boundary = [&](PersonId a, PersonId b, std::uint8_t neighbour) {
        if (c.site == conflict_value::kNoSite) return;
        Boundary d;
        d.a = b == kNobody ? a : std::min(a, b);
        d.b = b == kNobody ? kNobody : std::max(a, b);
        d.neighbour = neighbour;
        d.site = c.site;
        d.until = today + static_cast<std::int64_t>(p.boundary_years) * kDaysPerYear;
        boundaries_.push_back(d);
    };
    if (c.inside()) {
        if (outcome == kAgreement && c.cause == kCauseInheritance) (void)give_small_head(world, c, c.accused, c.house);
        const bool debt = c.cause == kCauseWork && conflict_value::work_origin(c.site) == conflict_value::kWorkDebt;
        if (outcome == kSettled) {
            // ADR 0104 (P1839): the arrangement of «Zanjar». The compensation is the usual
            // one of the weight paid by the house pointed at (a small head, else food; a
            // debt is paid); the boundary is marked again; the pardon moves nothing (a
            // debt is forgiven).
            if (settling_ == plea_code::kArrangeBoundary) {
                boundary(c.house, c.accused, conflict_value::kNoNeighbour);
            } else if (debt) {
                Transfer t;
                t.house = current_house(world, c.accused);
                t.to = current_house(world, c.house);
                t.damage = settling_ == plea_code::kArrangePardon;
                if (t.house != kNobody && t.to != kNobody) transfers_.push_back(t);
            } else if (settling_ == plea_code::kArrangeCompensate) {
                if (c.weight <= 1) {
                    food_days(c.accused, c.house, p.light_gift_days);
                } else if (!give_small_head(world, c, c.accused, c.house)) {
                    food_days(c.accused, c.house, p.compensation_2_days);
                }
            }
            return;
        }
        if (debt && outcome == kCompensation) {
            // P1267: what is paid is the debt (instead of §5.5); a pardon will
            // forgive it (zanjar, kSettled, when its arrangement exists).
            Transfer t;
            t.house = current_house(world, c.accused);
            t.to = current_house(world, c.house);
            if (t.house != kNobody && t.to != kNobody) transfers_.push_back(t);
        } else if (outcome == kCompensation) {
            if (c.cause == kCauseBorders) {
                boundary(c.house, c.accused, conflict_value::kNoNeighbour);
            } else if (c.weight <= 1) {
                food_days(c.accused, c.house, p.light_gift_days);
            } else if (!give_small_head(world, c, c.accused, c.house)) {
                food_days(c.accused, c.house, p.compensation_2_days);
            }
        }
        if (outcome == kShunning) {
            const std::vector<PersonId> members = members_of(world, c.accused);
            if (members.empty()) return;
            const PersonId house = members.front();
            auto it = std::find_if(aside_.begin(), aside_.end(), [&](const SetAside& a) {
                return std::binary_search(a.members.begin(), a.members.end(), house);
            });
            if (it == aside_.end()) {
                aside_.push_back(SetAside{house, today + p.shunning_days, c.id, members});
                world.record_event(event_kind::kSetAside, house, c.id, 1);
            } else {
                it->until = std::max(it->until, today + p.shunning_days);  // already set aside: longer
                it->members = members;
            }
        }
        return;
    }
    // Scale B inside: a neighbour complains about a house of ours (or, after a
    // fight, the house about the neighbour). Nothing of theirs comes to us.
    if (outcome == kCompensation && !c.ours_complain) {
        if (c.cause == kCauseBorders) {
            boundary(c.house, kNobody, c.neighbour);
        } else {
            food_days(c.house, kNobody, c.weight <= 1 ? p.light_gift_days : p.compensation_2_days);
        }
    }
}

// 1 if a house can leave by this conflict (P729), with the one that leaves.
bool ConflictSystem::old_castro_alive(const World& world) const {
    if (old_castro_ == kNoSettlement) return false;
    const std::span<const Person> all = world.people().all();
    for (const PersonId q : world.people().living()) {
        if (all[q - 1].home == old_castro_) return true;
    }
    return false;
}

bool ConflictSystem::leave_blocked(const std::vector<PersonId>& goes) const {
    // Never the house of the person led in Una vida, nor one with someone in bed.
    if (life_ != nullptr && life_->mode() == play_mode::kLife && life_->led() != kNobody &&
        std::find(goes.begin(), goes.end(), life_->led()) != goes.end()) {
        return true;
    }
    return needs_ != nullptr && std::any_of(goes.begin(), goes.end(), [&](PersonId q) { return needs_->bedridden(q); });
}

std::uint8_t ConflictSystem::can_leave(const World& world, const Conflict& c, PersonId& leaver) const {
    leaver = kNobody;
    if (!c.inside() || old_castro_ == kNoSettlement || assembly_ == nullptr) return 0;
    if (!old_castro_alive(world)) return 0;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> a = members_of(world, c.house);
    const std::vector<PersonId> b = members_of(world, c.accused);
    if (a.empty() || b.empty() || a.front() == b.front()) return 0;
    // The one of the two with fewer kin houses in the castro; on a tie, the one pointed at.
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    const auto kin_houses = [&](const std::vector<PersonId>& members) {
        const PersonId head = assembly_->head_of(world, members, today);
        std::int32_t n = 0;
        if (head == kNobody) return n;
        for (const HouseFood& h : houses) {
            if (std::find(h.members.begin(), h.members.end(), head) != h.members.end()) continue;
            const PersonId other = assembly_->head_of(world, h.members, today);
            n += other != kNobody && assembly_->related_houses(world, head, other) ? 1 : 0;
        }
        return n;
    };
    const std::vector<PersonId>& goes = kin_houses(a) < kin_houses(b) ? a : b;
    if (leave_blocked(goes)) return 0;
    leaver = goes.front();
    return 1;
}

void ConflictSystem::leave(World& world, const Conflict& c, PersonId leaver) {
    (void)c;
    if (leaver == kNobody || old_castro_ == kNoSettlement) return;
    for (const PersonId q : members_of(world, leaver)) {
        (void)world.move_person(q, old_castro_, event_kind::move_reason::kConflict);
    }
}

// ------------------------------------------------------------------ §18.9: the leaving announced

namespace {

// The first day of a season (the assembly's): its season differs from yesterday's.
bool season_starts(std::int32_t day_of_year) {
    const std::int32_t before = day_of_year > 0 ? day_of_year - 1 : kDaysPerYear - 1;
    return season_of(day_of_year) != season_of(before);
}

bool contains(const std::vector<PersonId>& v, PersonId q) { return std::find(v.begin(), v.end(), q) != v.end(); }

}  // namespace

std::vector<PersonId> ConflictSystem::house_here(const World& world, PersonId id, const std::vector<PersonId>& members) const {
    const std::span<const Person> all = world.people().all();
    const auto here = [&](PersonId q) {
        return q >= 1 && q <= all.size() && !all[q - 1].is_dead() && all[q - 1].home == settlement_;
    };
    if (here(id)) return members_of(world, id);
    for (const PersonId q : members) {
        if (here(q)) return members_of(world, q);
    }
    return {};
}

const LeaveWarning* ConflictSystem::leave_warning_of(const World& world, PersonId person) const {
    if (person == kNobody) return nullptr;
    for (const LeaveWarning& w : warnings_) {
        if (w.house == person || contains(house_here(world, w.house, w.members), person)) return &w;
    }
    return nullptr;
}

bool ConflictSystem::start_warning(World& world, PersonId a, PersonId b, bool draw) {
    using namespace conflict_code;
    const ConflictParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    if (a == b || a == kNobody || b == kNobody) return false;
    // P942: never in the castro's first se_va_desde_dias (the test hook skips it).
    const Settlement* castro = world.settlements().find(settlement_);
    if (draw && castro != nullptr && today - castro->founded_day < p.leave_from_days) return false;
    const Ladder ladder = ladder_of(a, b, today, draw);
    if (!ladder.open()) return false;
    if (draw) {
        const std::uint64_t pair = std::uint64_t{std::min(a, b)} << 32 | std::max(a, b);
        Rng rng = world.stream(stream_key(kPurposeWarning, pair, static_cast<std::uint64_t>(today)));
        if (!rng.chance(p.warning_prob)) return false;
    }
    // Who would go (P729): the house with fewer kin houses; on a tie, the one
    // pointed at by the pair's last conflict. The same exclusions as M3.
    Conflict like;
    like.scale = conflict_scale::kA;
    like.house = a;
    like.accused = b;
    for (const Conflict& c : conflicts_) {
        if (!c.inside() || c.open()) continue;
        if ((c.house == a && c.accused == b) || (c.house == b && c.accused == a)) {
            like.house = c.house;
            like.accused = c.accused;
        }
    }
    PersonId leaver = kNobody;
    if (can_leave(world, like, leaver) == 0) return false;
    std::vector<PersonId> goes = members_of(world, leaver);
    const bool a_goes = contains(members_of(world, a), leaver);
    const PersonId house = a_goes ? a : b;
    const PersonId other = a_goes ? b : a;
    std::vector<PersonId> stays = members_of(world, other);
    if (goes.empty() || stays.empty() || contains(goes, stays.front())) return false;
    // At most one warning a house (either side of it).
    for (const LeaveWarning& w : warnings_) {
        const std::vector<PersonId> m = house_here(world, w.house, w.members);
        if (contains(m, leaver)) return false;
    }
    std::sort(goes.begin(), goes.end());
    std::sort(stays.begin(), stays.end());
    LeaveWarning w;
    w.number = ++warning_count_;
    w.house = house;
    w.other = other;
    w.day = today;
    w.last_step = ladder.last_step;
    w.kind = ladder.kind;
    w.members = std::move(goes);
    w.others = std::move(stays);
    world.record_event(event_kind::kLeaveWarning, house, other,
                       conflict_value::warning(conflict_value::kWarned, ladder.kind, w.number, today - ladder.last_step));
    warnings_.push_back(std::move(w));
    return true;
}

void ConflictSystem::end_warning(World& world, std::size_t index, std::uint8_t phase, std::uint8_t kind, std::int64_t days) {
    const LeaveWarning& w = warnings_[index];
    world.record_event(event_kind::kLeaveWarning, w.house, w.other, conflict_value::warning(phase, kind, w.number, days));
    warnings_.erase(warnings_.begin() + static_cast<std::ptrdiff_t>(index));
}

void ConflictSystem::resolve_warning(World& world, std::size_t index, const std::uint8_t* forced) {
    const std::int64_t today = world.days_elapsed();
    const LeaveWarning& w = warnings_[index];
    const std::int64_t days = today - w.last_step;
    const std::vector<PersonId> goes = house_here(world, w.house, w.members);
    const std::vector<PersonId> stays = house_here(world, w.other, w.others);
    if (goes.empty() || stays.empty() || contains(goes, stays.front())) {
        end_warning(world, index, conflict_value::kWarnGone, ladder_kind::kNone, days);
        return;
    }
    // P943: the ladder still open (ripe; the test hook, as it is) and nothing stops it.
    const Ladder ladder = ladder_of(w.house, w.other, today, forced == nullptr);
    if (!ladder.open() || !old_castro_alive(world) || leave_blocked(goes)) {
        end_warning(world, index, conflict_value::kWarnDropped, ladder.kind, days);
        return;
    }
    bool leave = false;
    if (forced != nullptr) {
        leave = *forced != 0;
    } else {
        Rng rng = world.stream(stream_key(kPurposeWarnLeave, w.number, static_cast<std::uint64_t>(today)));
        leave = rng.chance(data_.params.warning_leave);
    }
    if (!leave) {
        end_warning(world, index, conflict_value::kWarnDropped, ladder.kind, days);
        return;
    }
    // The same leaving as «se va» of M3 (P729): the whole house, to Alto do
    // Castro, with move_reason::kConflict; the phrase reads the ladder of today.
    const std::uint8_t kind = ladder_of(w.house, w.other, today, false).kind;
    end_warning(world, index, conflict_value::kWarnLeft, kind, days);
    for (const PersonId q : goes) (void)world.move_person(q, old_castro_, event_kind::move_reason::kConflict);
}

void ConflictSystem::peace_cuts_warning(World& world, const Conflict& c) {
    const std::int64_t today = world.days_elapsed();
    for (std::size_t i = 0; i < warnings_.size();) {
        const LeaveWarning& w = warnings_[i];
        if ((w.house == c.house && w.other == c.accused) || (w.house == c.accused && w.other == c.house)) {
            end_warning(world, i, conflict_value::kWarnPeace, ladder_kind::kNone, today - w.last_step);
            continue;
        }
        ++i;
    }
}

void ConflictSystem::season_warnings(World& world) {
    if (!season_starts(world.date().day_of_year)) return;
    const std::int64_t today = world.days_elapsed();
    // P943: the warnings of an earlier season end today (leaving or not).
    std::vector<std::pair<PersonId, PersonId>> ended;
    for (std::size_t i = 0; i < warnings_.size();) {
        if (warnings_[i].day >= today) {
            ++i;
            continue;
        }
        ended.emplace_back(std::min(warnings_[i].house, warnings_[i].other), std::max(warnings_[i].house, warnings_[i].other));
        resolve_warning(world, i, nullptr);  // always removes it
    }
    if (data_.params.warning_prob <= Fixed::zero()) return;
    // P942: the pairs with a conflict closed within se_va_escalera_anios (the
    // ladder's window), not the population; ascending.
    const std::int64_t window = static_cast<std::int64_t>(data_.params.ladder_years) * kDaysPerYear;
    std::vector<std::pair<PersonId, PersonId>> pairs;
    for (const Conflict& c : conflicts_) {
        if (!c.inside() || c.open() || today - c.closed > window || c.house == c.accused) continue;
        pairs.emplace_back(std::min(c.house, c.accused), std::max(c.house, c.accused));
    }
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
    for (const auto& [a, b] : pairs) {
        if (std::find(ended.begin(), ended.end(), std::pair{a, b}) != ended.end()) continue;
        (void)start_warning(world, a, b, true);
    }
}

bool ConflictSystem::warn_test(World& world, PersonId a, PersonId b) {
    if (!enabled_) return false;
    return start_warning(world, a, b, false);
}

bool ConflictSystem::end_warning_test(World& world, PersonId house, bool leave) {
    if (!enabled_) return false;
    for (std::size_t i = 0; i < warnings_.size(); ++i) {
        const LeaveWarning& w = warnings_[i];
        if (w.house != house && !contains(house_here(world, w.house, w.members), house)) continue;
        const std::uint8_t forced = leave ? 1 : 0;
        resolve_warning(world, i, &forced);
        return true;
    }
    return false;
}

void ConflictSystem::refresh_aside(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (std::size_t i = 0; i < aside_.size();) {
        SetAside& a = aside_[i];
        if (a.until <= today) {
            world.record_event(event_kind::kSetAside, a.house, a.conflict, 0);
            aside_.erase(aside_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        // Its members, once a week (births, weddings and deaths; 0041).
        if (today % 7 != 0) {
            ++i;
            continue;
        }
        std::vector<PersonId> members = members_of(world, a.house);
        if (members.empty()) {
            for (const PersonId q : a.members) {
                members = members_of(world, q);
                if (!members.empty()) break;
            }
        }
        if (!members.empty()) {
            a.members = std::move(members);
            a.house = a.members.front();
        }
        ++i;
    }
}

bool ConflictSystem::set_aside(PersonId person) const noexcept {
    for (const SetAside& a : aside_) {
        if (std::binary_search(a.members.begin(), a.members.end(), person)) return true;
    }
    return false;
}

void ConflictSystem::add_house_grudge(PersonId a, PersonId b, std::int32_t amount, std::int64_t today,
                                      std::int32_t years, std::uint32_t conflict) {
    HouseGrudge g;
    g.a = std::min(a, b);
    g.b = std::max(a, b);
    g.amount = amount;
    g.from = today;
    g.until = today + std::max<std::int64_t>(1, static_cast<std::int64_t>(years) * kDaysPerYear);
    g.conflict = conflict;
    house_grudges_.push_back(g);
}

std::int32_t ConflictSystem::distrust_houses(PersonId a, PersonId b, std::int64_t today) const noexcept {
    const PersonId lo = std::min(a, b);
    const PersonId hi = std::max(a, b);
    std::int64_t sum = 0;
    for (const HouseGrudge& g : house_grudges_) {
        if (g.a != lo || g.b != hi || g.until <= today) continue;
        const std::int64_t left = std::min(g.until - today, g.until - g.from);
        sum += static_cast<std::int64_t>(g.amount) * left / (g.until - g.from);
    }
    return static_cast<std::int32_t>(std::min<std::int64_t>(100, sum));
}

// «Lo que ha pasado» (event 67) and, if the house (or the neighbour) complains,
// the conflict (P725). `damage_kcal`: the sown field trampled.
void ConflictSystem::grievance(World& world, Conflict c, Rng& rng, std::int64_t damage_kcal) {
    const ConflictParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    bool complain = !c.inside() || c.weight >= 2;
    if (!complain && assembly_ != nullptr) {
        const std::vector<PersonId> members = members_of(world, c.house);
        const PersonId head = members.empty() ? kNobody : assembly_->head_of(world, members, today);
        const Fixed bold = head != kNobody ? assembly_->boldness_of(world, head) : Fixed::zero();
        const Fixed half = Fixed::from_raw(Fixed::one().raw() / 2);
        const Fixed chance = p.light_complaint_base + p.light_complaint_boldness * (half + bold * half);
        complain = rng.chance(chance);
    }
    if (c.cause == conflict_code::kCauseStrayCattle && c.who != kNobody) {
        // P804: the house whose herder it was is careful for a while.
        const PersonId house = c.inside() ? c.accused : c.house;
        auto it = std::lower_bound(rearm_.begin(), rearm_.end(), house,
                                   [](const DayMark& m, PersonId k) { return m.who < k; });
        const std::int64_t until = today + p.stray_rearm_days;
        if (it != rearm_.end() && it->who == house) {
            it->until = std::max(it->until, until);
        } else {
            rearm_.insert(it, DayMark{house, until});
        }
    }
    const std::size_t index = world.events().size();
    world.record_event(event_kind::kGrievance, c.inside() ? c.house : 0, c.inside() ? c.accused : c.house,
                       conflict_value::grievance(c.cause, c.site, complain,
                                                 c.inside() ? std::uint8_t{0} : static_cast<std::uint8_t>(c.neighbour + 1),
                                                 c.who));
    if (damage_kcal > 0) {
        Transfer t;
        t.house = c.house;
        t.kcal = -damage_kcal;
        t.damage = true;
        transfers_.push_back(t);
    }
    if (!complain) return;
    c.origin = static_cast<std::int64_t>(index);
    (void)open_conflict(world, std::move(c));
}

void ConflictSystem::inside_triggers(World& world) {
    using namespace conflict_code;
    if (agenda_ == nullptr || !agenda_->enabled()) return;
    const std::int64_t today = world.days_elapsed();
    if (agenda_->planned_day() != today) return;
    const ConflictParams& p = data_.params;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const AgendaData& ad = agenda_->data();
    const std::int32_t doy = world.date().day_of_year;
    const std::int32_t month = month_of(doy);
    const std::int32_t year = world.date().year;
    const bool with_zones = zones_ != nullptr && zones_->enabled_for(settlement_);
    const ZonesData* zd = with_zones ? &zones_->data() : nullptr;
    const auto place_of = [&](std::string_view id) -> std::uint8_t {
        const AgendaPlace* place = ad.find_place(id);
        return place != nullptr ? static_cast<std::uint8_t>(place - ad.places.data()) : 0xFF;
    };
    const auto activity_of = [&](std::string_view id) -> std::uint8_t {
        const Activity* a = ad.find_activity(id);
        return a != nullptr ? static_cast<std::uint8_t>(a - ad.activities.data()) : agenda_code::kNone;
    };
    if (!codes_ready_) {
        codes_ = {place_of("campos"), place_of("pasto_monte"), activity_of("pastorear"), activity_of("labrar"),
                  activity_of("sembrar_escardar")};
        codes_ready_ = true;
    }
    const std::uint8_t fields = codes_[0];
    const std::uint8_t pasture = codes_[1];
    const std::uint8_t herd = codes_[2];
    const std::uint8_t plough = codes_[3];
    const std::uint8_t sow = codes_[4];
    // The site of a place without a zone (§12.2): the first of that place.
    std::array<std::uint8_t, 32> default_site{};
    default_site.fill(conflict_value::kNoSite);
    if (zd != nullptr) {
        for (std::size_t i = zd->sites.size(); i-- > 0;) {
            if (zd->sites[i].place < default_site.size()) default_site[zd->sites[i].place] = static_cast<std::uint8_t>(i);
        }
    }
    // The castros that exist this year (looked up once a year).
    if (alive_year_ != year) {
        alive_year_ = year;
        alive_ = 0;
        if (neighbours_ != nullptr && neighbours_->enabled()) {
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                if (neighbours_->exists(world, n, year)) alive_ = static_cast<std::uint16_t>(alive_ | (1U << n));
            }
        }
    }
    const std::uint16_t alive = zd != nullptr ? alive_ : std::uint16_t{0};
    const auto site_of = [&](const ZoneSite*& out, std::uint8_t site) {
        out = zd != nullptr && site < zd->sites.size() ? &zd->sites[site] : nullptr;
    };
    if (zone_slots_.size() < all.size()) {
        zone_slots_.resize(all.size(), 0);
        wood_slots_.resize(all.size(), 0);
    }
    const auto bump = [](std::uint16_t& n) {
        if (n < 0xFFFF) ++n;
    };
    // ---- the day's pass: one look at each person of the castro (0041). The
    // lists are members (scratch, not saved) so a day allocates nothing.
    std::vector<Herder>& herders = scratch_herders_;
    std::vector<Worker>& workers = scratch_workers_;
    std::vector<Worker>& border_work = scratch_border_work_;  // B: a field bordering a castro, or a shared pasture
    std::vector<Visitor>& visitors = scratch_visitors_;
    herders.clear();
    workers.clear();
    border_work.clear();
    visitors.clear();
    for (const PersonId id : people.living()) {
        // The agenda's house first: a flat array, cheaper than the person (0041).
        const PersonId house = agenda_->household_of(id);
        if (house == kNobody || all[id - 1].home != settlement_) continue;
        bool herding = false;
        bool visiting = false;
        for (std::uint8_t s = 0; s < 2; ++s) {
            const SlotPlan* plan = agenda_->plan(id, s);
            if (plan == nullptr || plan->activity == agenda_code::kNone) continue;
            std::uint8_t site = plan->place < default_site.size() ? default_site[plan->place] : conflict_value::kNoSite;
            const Zone* z = nullptr;
            if (with_zones) {
                if (const std::uint32_t tag = agenda_->zone_tag(id, s); tag != 0) z = zones_->zone(tag);
            }
            if (z != nullptr) {
                site = z->site;
                if (zd->kinds[z->kind].command != zone_code::kHouse) bump(zone_slots_[id - 1]);
                if (z->kind == zone_code::kWood) bump(wood_slots_[id - 1]);
            }
            if (plan->activity == herd && !herding) {
                herding = true;
                herders.push_back(Herder{id, house, site, s});
            }
            const bool field_work = plan->place == fields && (plan->activity == plough || plan->activity == sow);
            if (field_work && std::none_of(workers.begin(), workers.end(), [&](const Worker& w) { return w.house == house; })) {
                workers.push_back(Worker{house, site, s});
            }
            if (alive == 0 || site == conflict_value::kNoSite) continue;
            const ZoneSite* zs = nullptr;
            site_of(zs, site);
            if (zs == nullptr) continue;
            const bool borders = field_work && (zs->borders & alive) != 0;
            const bool shared_pasture = plan->place == pasture && (zs->shared_with & alive) != 0;
            if ((borders || shared_pasture) &&
                std::none_of(border_work.begin(), border_work.end(), [&](const Worker& w) { return w.house == house; })) {
                border_work.push_back(Worker{house, site, s});
            }
            if ((zs->shared_with & alive) != 0 && !visiting) {
                visiting = true;
                visitors.push_back(Visitor{id, house, site, z != nullptr && zones_->limit(*z) == zone_code::kWhyQuota});
            }
        }
    }
    if (with_zones) {
        for (const PersonId id : agenda_->wood_runners()) {
            if (id >= 1 && id <= all.size() && all[id - 1].home == settlement_) bump(wood_slots_[id - 1]);
        }
        // P805 (b): a slot on the work of one's own house counts as a day given.
        if (construction_ != nullptr && construction_->worked_day() == today) {
            for (const ConstructionSystem::Assignment& t : construction_->today()) {
                if (t.person < 1 || t.person > all.size() || all[t.person - 1].home != settlement_) continue;
                const ConstructionSystem::Work* work = construction_->find(t.work);
                if (work == nullptr || work->owner == kNobody || work->owner > all.size()) continue;
                const PersonId house = agenda_->household_of(t.person);
                if (house == kNobody || agenda_->household_of(work->owner) != house) continue;
                if (build_slots_.size() < all.size()) build_slots_.resize(all.size(), 0);
                bump(build_slots_[t.person - 1]);
            }
        }
    }
    // ---- built only when a trigger needs them (rare).
    std::vector<HouseDay>& houses = scratch_houses_;
    houses.clear();
    const auto build_houses = [&]() {
        if (!houses.empty()) return;
        if (house_index_.size() < all.size()) house_index_.resize(all.size(), -1);
        for (const PersonId id : people.living()) {
            if (all[id - 1].home != settlement_) continue;
            const PersonId h = agenda_->household_of(id);
            if (h == kNobody || h > all.size()) continue;
            std::int32_t& k = house_index_[h - 1];
            if (k < 0 || static_cast<std::size_t>(k) >= houses.size() || houses[static_cast<std::size_t>(k)].house != h) {
                k = static_cast<std::int32_t>(houses.size());
                HouseDay d;
                d.house = h;
                d.field_site = fields < default_site.size() ? default_site[fields] : conflict_value::kNoSite;
                houses.push_back(d);
            }
            HouseDay& d = houses[static_cast<std::size_t>(k)];
            ++d.members;
            if (People::age_years(all[id - 1], today) >= kAdultYears && (needs_ == nullptr || !needs_->bedridden(id))) ++d.adults;
            d.zone += zone_slots_[id - 1];
            d.wood += wood_slots_[id - 1];
            if (id <= build_slots_.size()) d.build += build_slots_[id - 1];
        }
        // A field zone of a house puts its field in that site.
        if (with_zones) {
            for (const Zone& z : zones_->zones()) {
                if (!z.open || z.settlement != settlement_ || z.kind != zone_code::kField || z.owner == kNobody ||
                    z.owner > all.size() || all[z.owner - 1].is_dead()) {
                    continue;
                }
                const PersonId h = agenda_->household_of(z.owner);
                for (HouseDay& d : houses) {
                    if (d.house == h) d.field_site = z.site;
                }
            }
        }
    };
    // Whether someone of a third house was at the site (or place) in that slot (P730).
    const auto witnessed = [&](std::uint8_t slot, std::uint8_t site, PersonId a, PersonId b) {
        for (const PersonId id : people.living()) {
            if (all[id - 1].home != settlement_) continue;
            const PersonId h = agenda_->household_of(id);
            if (h == kNobody || h == a || h == b) continue;
            const SlotPlan* plan = agenda_->plan(id, slot);
            if (plan == nullptr || plan->activity == agenda_code::kNone) continue;
            std::uint8_t at = plan->place < default_site.size() ? default_site[plan->place] : conflict_value::kNoSite;
            if (with_zones) {
                if (const std::uint32_t tag = agenda_->zone_tag(id, slot); tag != 0) {
                    if (const Zone* z = zones_->zone(tag); z != nullptr) at = z->site;
                }
            }
            if (at == site) return true;
        }
        return false;
    };
    const auto draw = [&](std::uint8_t cause, std::uint64_t who) {
        return world.stream(stream_key(kPurposeInside, std::uint64_t{cause} << 40 ^ who, static_cast<std::uint64_t>(today)));
    };
    bool hunger_known = false;
    bool castro_hungry = false;
    const auto hungry_castro = [&]() {
        if (!hunger_known) {
            hunger_known = true;
            for (const PersonId id : people.living()) {
                if (all[id - 1].home == settlement_ && food_->hunger_of(id) > 0) {
                    castro_hungry = true;
                    break;
                }
            }
        }
        return castro_hungry;
    };
    const auto boundary_open = [&](PersonId a, PersonId b, std::uint8_t neighbour, std::uint8_t site) {
        const PersonId lo = b == kNobody ? a : std::min(a, b);
        const PersonId hi = b == kNobody ? kNobody : std::max(a, b);
        return std::any_of(boundaries_.begin(), boundaries_.end(), [&](const Boundary& d) {
            return d.until > today && d.a == lo && d.b == hi && d.neighbour == neighbour && d.site == site;
        });
    };
    const auto inside = [&](std::uint8_t cause, PersonId offended, PersonId accused) {
        Conflict c;
        c.cause = cause;
        c.scale = conflict_scale::kA;
        c.weight = std::clamp<std::uint8_t>(data_.causes[cause].weight, 1, conflict_code::kWeights);
        c.house = offended;
        c.accused = accused;
        c.neighbour = 0;
        c.ours_complain = true;
        return c;
    };
    const auto outside = [&](std::uint8_t cause, PersonId house, std::uint8_t neighbour) {
        Conflict c;
        c.cause = cause;
        c.scale = neighbours_->neighbours().neighbours[neighbour].scale;
        c.weight = std::clamp<std::uint8_t>(data_.causes[cause].weight, 1, conflict_code::kWeights);
        c.house = house;
        c.neighbour = neighbour;
        c.ours_complain = false;
        return c;
    };
    // ---- the cattle in what is not theirs (P724): each herder of the turn
    // in the months with sown fields.
    const ConflictCause& stray = data_.causes[kCauseStrayCattle];
    if (stray.busy_months == 0 || ((static_cast<unsigned>(stray.busy_months) >> month) & 1U) != 0) {
        // One stream a day for each loop (0041): the lists go in ascending ids.
        Rng rng = herders.empty() ? Rng(0) : draw(kCauseStrayCattle, 0);
        std::erase_if(rearm_, [today](const DayMark& m) { return m.until <= today; });
        for (const Herder& h : herders) {
            Fixed chance = p.stray_prob;
            if (People::age_years(all[h.id - 1], today) < p.herder_child_age) chance = chance * p.stray_child;
            // P804: a house already pointed at for its cattle takes care.
            if (!rearm_.empty()) {
                const auto it = std::lower_bound(rearm_.begin(), rearm_.end(), h.house,
                                                 [](const DayMark& m, PersonId k) { return m.who < k; });
                if (it != rearm_.end() && it->who == h.house && it->until > today) chance = chance * p.stray_rearm;
            }
            if (hungry_castro()) chance = chance * p.hunger_frequency;
            if (!rng.chance(chance)) continue;
            const ZoneSite* zs = nullptr;
            site_of(zs, h.site);
            const std::uint16_t borders = zs != nullptr ? static_cast<std::uint16_t>(zs->borders & alive) : 0;
            if (borders != 0 && rng.chance(p.stray_border)) {
                Conflict c = outside(kCauseStrayCattle, h.house, pick_bit(borders, rng));
                c.who = h.id;
                c.site = h.site;
                grievance(world, std::move(c), rng, 0);
                continue;
            }
            build_houses();
            std::vector<PersonId> owners;
            for (const HouseDay& d : houses) {
                if (d.house != h.house && d.field_site == h.site) owners.push_back(d.house);
            }
            if (owners.empty()) {
                for (const HouseDay& d : houses) {
                    if (d.house != h.house) owners.push_back(d.house);
                }
            }
            if (owners.empty()) continue;
            const PersonId offended = owners[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(owners.size()) - 1))];
            Conflict c = inside(kCauseStrayCattle, offended, h.house);
            c.who = h.id;
            c.site = h.site;
            c.witnesses = witnessed(h.slot, h.site, offended, h.house);
            grievance(world, std::move(c), rng, need_day(world, offended) * p.stray_damage_days);
        }
    }
    // ---- the borders (P724): a house that ploughs or sows where another
    // house also has its field; B, a field bordering a castro or a shared pasture.
    Rng borders_rng = workers.empty() ? Rng(0) : draw(kCauseBorders, 0);
    for (const Worker& w : workers) {
        Rng& rng = borders_rng;
        if (!rng.chance(p.borders_prob)) continue;
        build_houses();
        std::vector<PersonId> others;
        for (const HouseDay& d : houses) {
            if (d.house != w.house && d.field_site == w.site && !boundary_open(w.house, d.house, conflict_value::kNoNeighbour, w.site)) {
                others.push_back(d.house);
            }
        }
        if (others.empty()) continue;
        const PersonId other = others[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(others.size()) - 1))];
        Conflict c = inside(kCauseBorders, w.house, other);
        c.site = w.site;
        c.witnesses = std::any_of(workers.begin(), workers.end(), [&](const Worker& x) {
            return x.house != w.house && x.house != other && x.site == w.site;
        });
        grievance(world, std::move(c), rng, 0);
    }
    Rng border_work_rng = border_work.empty() ? Rng(0) : draw(kCauseBorders, std::uint64_t{1} << 32);
    for (const Worker& w : border_work) {
        Rng& rng = border_work_rng;
        if (!rng.chance(p.borders_neighbour_prob)) continue;
        const ZoneSite* zs = nullptr;
        site_of(zs, w.site);
        if (zs == nullptr) continue;
        const std::uint8_t n = pick_bit(static_cast<std::uint16_t>((zs->borders | zs->shared_with) & alive), rng);
        if (n >= neighbour_code::kCount || boundary_open(w.house, kNobody, n, w.site)) continue;
        Conflict c = outside(kCauseBorders, w.house, n);
        c.site = w.site;
        grievance(world, std::move(c), rng, 0);
    }
    // ---- hunting or fishing in what is shared (B).
    Rng visitors_rng = visitors.empty() ? Rng(0) : draw(kCauseTrespass, 0);
    for (const Visitor& v : visitors) {
        Rng& rng = visitors_rng;
        Fixed chance = p.trespass_prob;
        if (v.over) chance = chance * Fixed::from_int(3);
        if (!rng.chance(chance)) continue;
        const ZoneSite* zs = nullptr;
        site_of(zs, v.site);
        if (zs == nullptr) continue;
        const std::uint8_t n = pick_bit(static_cast<std::uint16_t>(zs->shared_with & alive), rng);
        if (n >= neighbour_code::kCount) continue;
        Conflict c = outside(kCauseTrespass, v.house, n);
        c.who = v.id;
        c.site = v.site;
        grievance(world, std::move(c), rng, 0);
    }
    // ---- insults, honour and fights at a feast (P724).
    for (std::size_t f = 0; f < ad.feasts.size(); ++f) {
        const Feast& feast = ad.feasts[f];
        if (feast.month != month || feast.day != day_of_month(doy)) continue;
        Rng rng = draw(kCauseInsults, f);
        if (!rng.chance(p.insults_feast_prob) || assembly_ == nullptr) continue;
        std::vector<std::pair<PersonId, PersonId>> men;  // (man, house)
        std::vector<std::int64_t> weights;
        std::vector<bool> may_offend;  // P803 (a): not again within injuria_persona_dias
        std::erase_if(offenders_, [today](const DayMark& m) { return m.until <= today; });
        for (const PersonId id : people.living()) {
            const Person& m = all[id - 1];
            if (m.home != settlement_ || m.sex != Sex::Male) continue;
            const std::int64_t age = People::age_years(m, today);
            const PersonId h = agenda_->household_of(id);
            if (age < kMenMinYears || age > kMenMaxYears || h == kNobody) continue;
            men.emplace_back(id, h);
            weights.push_back(std::max<std::int64_t>(0, (Fixed::one() + assembly_->boldness_of(world, id)).raw()));
            may_offend.push_back(std::none_of(offenders_.begin(), offenders_.end(),
                                              [&](const DayMark& o) { return o.who == id && o.until > today; }));
        }
        // P803 (b): two houses with something open between them, or a fight
        // within pelea_par_dias, are not a pair (the offended is drawn again).
        const auto blocked = [&](PersonId a, PersonId b) {
            if (pair_fought(a, b, today)) return true;
            for (const std::uint32_t id : open_) {
                const Conflict& o = conflicts_[id - 1];
                if (o.inside() && ((o.house == a && o.accused == b) || (o.house == b && o.accused == a))) return true;
            }
            return false;
        };
        const auto pick = [&](PersonId not_house) -> std::size_t {
            const auto fits = [&](std::size_t i) {
                if (not_house == kNobody) return static_cast<bool>(may_offend[i]);
                return men[i].second != not_house && !blocked(not_house, men[i].second);
            };
            std::int64_t total = 0;
            for (std::size_t i = 0; i < men.size(); ++i) total += fits(i) ? weights[i] : 0;
            if (total <= 0) return men.size();
            std::int64_t r = rng.uniform_int(0, total - 1);
            for (std::size_t i = 0; i < men.size(); ++i) {
                if (!fits(i)) continue;
                if (r < weights[i]) return i;
                r -= weights[i];
            }
            return men.size();
        };
        const std::size_t a = pick(kNobody);
        if (a >= men.size()) continue;
        const std::size_t b = pick(men[a].second);
        if (b >= men.size()) continue;
        {
            auto it = std::lower_bound(offenders_.begin(), offenders_.end(), men[a].first,
                                       [](const DayMark& m, PersonId k) { return m.who < k; });
            const DayMark mark{men[a].first, today + p.offender_days};
            if (it != offenders_.end() && it->who == mark.who) {
                *it = mark;
            } else {
                offenders_.insert(it, mark);
            }
        }
        Conflict c = inside(kCauseInsults, men[b].second, men[a].second);
        c.who = men[a].first;
        c.whom = men[b].first;
        c.site = static_cast<std::uint8_t>(std::min<std::size_t>(f, 0xFE));
        c.witnesses = true;
        grievance(world, std::move(c), rng, 0);
    }
    // ---- the inheritance (P724): today's dead whose herd went to an heir of
    // the castro while a child or sibling lives in another house.
    for (const FoodSystem::Inherited& in : food_->inherited(today)) {
        if (in.dead < 1 || in.dead > all.size() || in.heir < 1 || in.heir > all.size()) continue;
        const Person& dead = all[in.dead - 1];
        if (dead.home != settlement_ || all[in.heir - 1].is_dead() || all[in.heir - 1].home != settlement_) continue;
        const PersonId heir_house = agenda_->household_of(in.heir);
        if (heir_house == kNobody) continue;
        std::vector<PersonId> kin;
        for (const PersonId q : people.children_of(in.dead)) kin.push_back(q);
        for (const PersonId parent : {dead.mother, dead.father}) {
            if (parent == kNobody) continue;
            for (const PersonId q : people.children_of(parent)) kin.push_back(q);
        }
        std::sort(kin.begin(), kin.end());
        PersonId claimant = kNobody;
        for (const PersonId q : kin) {
            if (q == in.dead || q > all.size() || all[q - 1].is_dead() || all[q - 1].home != settlement_) continue;
            const PersonId h = agenda_->household_of(q);
            if (h == kNobody || h == heir_house) continue;
            claimant = h;
            break;
        }
        if (claimant == kNobody) continue;
        Rng rng = draw(kCauseInheritance, in.dead);
        if (!rng.chance(p.inheritance_prob)) continue;
        Conflict c = inside(kCauseInheritance, claimant, heir_house);
        c.who = in.dead;
        c.witnesses = true;
        grievance(world, std::move(c), rng, 0);
    }
    // ---- at the change of season: the work of the zones and the wood (P724).
    const auto season = static_cast<std::int32_t>(season_of(doy));
    if (season == season_) return;
    season_ = season;
    build_houses();
    std::int64_t turns = 0;
    std::int64_t adults = 0;
    std::int64_t mouths = 0;
    std::int64_t wood = 0;
    for (const HouseDay& d : houses) {
        turns += d.zone;
        adults += d.adults;
        mouths += d.members;
        wood += d.wood;
    }
    // P805 (a): the season that ends is the castro's first (its houses are
    // being built): nobody is asked for its days.
    bool first_season = false;
    if (const Settlement* castro = world.settlements().find(settlement_); castro != nullptr) {
        const std::int64_t founded = castro->founded_day;
        const std::int64_t last = today - 1;
        if (founded <= last && last - founded < 120) {
            const std::int32_t start_year = world.config().start_year;
            first_season = season_of(date_from_days(start_year, founded).day_of_year) ==
                           season_of(date_from_days(start_year, last).day_of_year);
        }
    }
    for (const HouseDay& d : houses) {
        // Work: less than trabajo_parte_min of its share of the turns, by adults,
        // counting its own work's slots as given (P805 b). Only a season with
        // turns to give (at least one per adult of the castro).
        if (!first_season && turns >= adults && adults > 0 && d.adults > 0 &&
            Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>((d.zone + d.build) * adults, 1 << 30))) <
                p.work_share_min * Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(turns * d.adults, 1 << 30)))) {
            Rng rng = draw(kCauseWork, d.house);
            ++work_stats_.occasions;
            if (rng.chance(p.work_prob)) {
                ++work_stats_.drawn;
                // The house that gave the most by adult complains.
                const HouseDay* best = nullptr;
                for (const HouseDay& x : houses) {
                    if (x.house == d.house || x.adults <= 0 || x.zone <= 0) continue;
                    if (best == nullptr || x.zone * best->adults > best->zone * x.adults) best = &x;
                }
                if (best != nullptr) {
                    Conflict c = inside(kCauseWork, best->house, d.house);
                    c.witnesses = true;
                    const std::size_t before = conflicts_.size();
                    grievance(world, std::move(c), rng, 0);
                    work_stats_.opened += conflicts_.size() > before ? 1 : 0;
                }
            }
        }
        // Wood: burns per mouth more than lena_exceso the castro's, and brings less.
        if (mouths > 0 && d.members > 0 &&
            p.wood_excess * Fixed::from_int(static_cast<std::int32_t>(houses.size()) * d.members) <
                Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(mouths, 1 << 30))) &&
            d.wood * mouths < wood * d.members) {
            Rng rng = draw(kCauseTrespass, d.house);
            if (rng.chance(hungry_castro() ? p.wood_prob * p.hunger_frequency : p.wood_prob)) {
                // The house that brought the most wood complains.
                const HouseDay* best = nullptr;
                for (const HouseDay& x : houses) {
                    if (x.house == d.house || x.wood <= 0) continue;
                    if (best == nullptr || x.wood > best->wood) best = &x;
                }
                if (best != nullptr) {
                    Conflict c = inside(kCauseTrespass, best->house, d.house);
                    c.witnesses = true;
                    grievance(world, std::move(c), rng, 0);
                }
            }
        }
    }
    std::fill(zone_slots_.begin(), zone_slots_.end(), std::uint16_t{0});
    std::fill(wood_slots_.begin(), wood_slots_.end(), std::uint16_t{0});
    build_slots_.clear();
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
    // 3b.
    h = hash_mix(h, old_castro_);
    for (const Conflict& c : conflicts_) {
        h = hash_mix(h, c.accused);
        h = hash_mix(h, c.who);
        h = hash_mix(h, c.whom);
        h = hash_mix(h, c.site);
    }
    for (const Transfer& t : transfers_) {
        h = hash_mix(h, t.to);
        h = hash_mix(h, t.damage ? 1U : 0U);
    }
    h = hash_mix(h, house_grudges_.size());
    for (const HouseGrudge& g : house_grudges_) {
        h = hash_mix(h, g.a);
        h = hash_mix(h, g.b);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(g.amount)));
        h = hash_mix(h, static_cast<std::uint64_t>(g.from));
        h = hash_mix(h, static_cast<std::uint64_t>(g.until));
        h = hash_mix(h, g.conflict);
    }
    h = hash_mix(h, aside_.size());
    for (const SetAside& a : aside_) {
        h = hash_mix(h, a.house);
        h = hash_mix(h, static_cast<std::uint64_t>(a.until));
        h = hash_mix(h, a.conflict);
        h = hash_mix(h, a.members.size());
        for (const PersonId q : a.members) h = hash_mix(h, q);
    }
    h = hash_mix(h, boundaries_.size());
    for (const Boundary& d : boundaries_) {
        h = hash_mix(h, d.a);
        h = hash_mix(h, d.b);
        h = hash_mix(h, d.neighbour);
        h = hash_mix(h, d.site);
        h = hash_mix(h, static_cast<std::uint64_t>(d.until));
    }
    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(season_)));
    for (std::size_t i = 0; i < zone_slots_.size(); ++i) {
        if (zone_slots_[i] == 0 && wood_slots_[i] == 0) continue;
        h = hash_mix(h, i);
        h = hash_mix(h, zone_slots_[i]);
        h = hash_mix(h, wood_slots_[i]);
    }
    // Stage 4a, only when there is something (the hashes without it do not change).
    if (defence_state()) {
        const auto i64 = [](std::int64_t v) { return static_cast<std::uint64_t>(v); };
        for (const Conflict& c : conflicts_) {
            if (!marked(c)) continue;
            h = hash_mix(h, c.id);
            for (const std::int32_t n : c.chased) h = hash_mix(h, i64(n));
            h = hash_mix(h, c.talked ? 1U : 0U);
            h = hash_mix(h, c.thieves);
            h = hash_mix(h, c.life ? 1U : 0U);
        }
        h = hash_mix(h, chases_.size());
        for (const Chase& c : chases_) {
            for (const std::int64_t v : {c.theft_day, c.origin, std::int64_t{c.house}, std::int64_t{c.neighbour},
                                         std::int64_t{c.thieves}, std::int64_t{c.heard}, std::int64_t{c.mode},
                                         std::int64_t{c.encounter}, std::int64_t{c.gather}, std::int64_t{c.ordered},
                                         std::int64_t{c.can}, std::int64_t{c.leader}, std::int64_t{c.delay},
                                         std::int64_t{c.slots}}) {
                h = hash_mix(h, i64(v));
            }
            for (const std::int32_t n : c.heads) h = hash_mix(h, i64(n));
            if (c.dropped != chase_code::kUnsaid) h = hash_mix(h, 0x0085ULL + c.dropped);  // 0085: only when given
            h = hash_mix(h, c.members.size());
            for (const PersonId q : c.members) h = hash_mix(h, q);
        }
        h = hash_mix(h, wounds_.size());
        for (const WoundOut& w : wounds_) {
            for (const std::int64_t v : {std::int64_t{w.person}, std::int64_t{w.type}, std::int64_t{w.days},
                                         std::int64_t{w.bed_days}, std::int64_t{w.infected}, w.die_day,
                                         std::int64_t{w.conflict}}) {
                h = hash_mix(h, i64(v));
            }
        }
        for (const std::int32_t n : neighbour_deaths_) h = hash_mix(h, i64(n));
        h = hash_mix(h, mortal_.size());
        for (const MortalWound& m : mortal_) {
            for (const std::int64_t v : {std::int64_t{m.person}, std::int64_t{m.neighbour}, std::int64_t{m.other}, m.die_day,
                                         std::int64_t{m.conflict}}) {
                h = hash_mix(h, i64(v));
            }
        }
    }
    // QA 1 of 3b, only when there is something (the hashes without it do not change).
    if (qa_state()) {
        for (const Conflict& c : conflicts_) {
            if (c.quelled) h = hash_mix(h, c.id);
        }
        for (std::size_t i = 0; i < build_slots_.size(); ++i) {
            if (build_slots_[i] == 0) continue;
            h = hash_mix(h, i);
            h = hash_mix(h, build_slots_[i]);
        }
        for (const PairFight& f : pair_fights_) {
            h = hash_mix(h, f.a);
            h = hash_mix(h, f.b);
            h = hash_mix(h, static_cast<std::uint64_t>(f.day));
        }
        h = hash_mix(h, 0xF00DULL);
        for (const auto* list : {&offenders_, &rearm_}) {
            h = hash_mix(h, list->size());
            for (const DayMark& m : *list) {
                h = hash_mix(h, m.who);
                h = hash_mix(h, static_cast<std::uint64_t>(m.until));
            }
        }
    }
    // §18.9, only once there was a warning (the hashes without one do not change).
    if (warning_count_ > 0) {
        h = hash_mix(h, 0xA715ULL);
        h = hash_mix(h, warning_count_);
        h = hash_mix(h, warnings_.size());
        for (const LeaveWarning& w : warnings_) {
            for (const std::uint64_t v : {std::uint64_t{w.number}, std::uint64_t{w.house}, std::uint64_t{w.other},
                                          static_cast<std::uint64_t>(w.day), static_cast<std::uint64_t>(w.last_step),
                                          std::uint64_t{w.kind}}) {
                h = hash_mix(h, v);
            }
            h = hash_mix(h, w.members.size());
            for (const PersonId q : w.members) h = hash_mix(h, q);
            h = hash_mix(h, w.others.size());
            for (const PersonId q : w.others) h = hash_mix(h, q);
        }
    }
    // 0085, only with a case (the hashes without one do not change).
    if (!cases_.empty() || !asking_.empty()) {
        h = hash_mix(h, 0x0085CA5EULL);
        h = hash_mix(h, cases_.size());
        for (const TheftCase& k : cases_) {
            for (const std::int64_t v : {k.origin, k.day, std::int64_t{k.house}, std::int64_t{k.thief}, std::int64_t{k.conflict},
                                         std::int64_t{k.state}, std::int64_t{k.phase}, std::int64_t{k.night_rain},
                                         std::int64_t{k.proof}, std::int64_t{k.lied}, std::int64_t{k.ordered},
                                         std::int64_t{k.suspects}, std::int64_t{k.accused}, std::int64_t{k.shown},
                                         std::int64_t{k.asked}, k.asked_until, k.closed}) {
                h = hash_mix(h, static_cast<std::uint64_t>(v));
            }
            for (const std::uint8_t w : k.weight) h = hash_mix(h, w);
        }
        h = hash_mix(h, asking_.size());
        for (const AskAround& a : asking_) {
            h = hash_mix(h, a.person);
            h = hash_mix(h, static_cast<std::uint64_t>(a.day));
            h = hash_mix(h, a.number);
            h = hash_mix(h, a.neighbour);
        }
        for (const TheftCase& k : cases_) h = hash_mix(h, k.dawn);
    }
    // P1412 and the rain apart (the ninth part), only when there is something.
    if (raid_state()) {
        h = hash_mix(h, 0x1412ULL);
        for (const TheftCase& k : cases_) {
            h = hash_mix(h, k.rain);
            h = hash_mix(h, k.raid);
        }
        h = hash_mix(h, raids_.size());
        for (const Raid& r : raids_) {
            h = hash_mix(h, static_cast<std::uint64_t>(r.day));
            h = hash_mix(h, r.number);
            h = hash_mix(h, r.leader);
            h = hash_mix(h, r.ordered ? 1U : 0U);
            h = hash_mix(h, r.members.size());
            for (const PersonId q : r.members) h = hash_mix(h, q);
        }
    }
    // ADR 0104, only once the player mediated or settled.
    if (!pleas_.empty()) {
        h = hash_mix(h, 0x504CULL);
        h = hash_mix(h, pleas_.size());
        for (const PleaAct& a : pleas_) {
            for (const std::uint64_t v : {std::uint64_t{a.conflict}, static_cast<std::uint64_t>(a.day), std::uint64_t{a.what},
                                          std::uint64_t{a.how}, std::uint64_t{a.moment}, std::uint64_t{a.result}, std::uint64_t{a.rank},
                                          std::uint64_t{a.host}, static_cast<std::uint64_t>(static_cast<std::int64_t>(a.prestige)),
                                          static_cast<std::uint64_t>(static_cast<std::int64_t>(a.trust)), std::uint64_t{a.lost}}) {
                h = hash_mix(h, v);
            }
        }
    }
    // Stage 4b, only with roles given or someone who asked to go.
    if (plan_state()) {
        h = hash_mix(h, 0x4B4BULL);
        h = hash_mix(h, roles_.size());
        for (const RoleSet& r : roles_) {
            h = hash_mix(h, r.person);
            h = hash_mix(h, r.role);
        }
        h = hash_mix(h, asks_.size());
        for (const PartyAsk& a : asks_) {
            h = hash_mix(h, static_cast<std::uint64_t>(a.theft_day));
            h = hash_mix(h, static_cast<std::uint64_t>(a.origin));
            h = hash_mix(h, a.who);
        }
    }
    return h;
}

bool ConflictSystem::qa_state() const noexcept {
    return !pair_fights_.empty() || !offenders_.empty() || !rearm_.empty() ||
           std::any_of(build_slots_.begin(), build_slots_.end(), [](std::uint16_t n) { return n != 0; }) ||
           std::any_of(conflicts_.begin(), conflicts_.end(), [](const Conflict& c) { return c.quelled; });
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
    // The second part (3b, ADR 0063 §12): a 3a block ends before it.
    out.u32(old_castro_);
    for (const Conflict& c : conflicts_) {
        out.u32(c.accused);
        out.u32(c.who);
        out.u32(c.whom);
        out.u8(c.site);
    }
    for (const Transfer& t : transfers_) {
        out.u32(t.to);
        out.boolean(t.damage);
    }
    out.u32(static_cast<std::uint32_t>(house_grudges_.size()));
    for (const HouseGrudge& g : house_grudges_) {
        out.u32(g.a);
        out.u32(g.b);
        out.i32(g.amount);
        out.i64(g.from);
        out.i64(g.until);
        out.u32(g.conflict);
    }
    out.u32(static_cast<std::uint32_t>(aside_.size()));
    for (const SetAside& a : aside_) {
        out.u32(a.house);
        out.i64(a.until);
        out.u32(a.conflict);
        out.u32(static_cast<std::uint32_t>(a.members.size()));
        for (const PersonId q : a.members) out.u32(q);
    }
    out.u32(static_cast<std::uint32_t>(boundaries_.size()));
    for (const Boundary& d : boundaries_) {
        out.u32(d.a);
        out.u32(d.b);
        out.u8(d.neighbour);
        out.u8(d.site);
        out.i64(d.until);
    }
    out.i32(season_);
    std::uint32_t counted = 0;
    for (std::size_t i = 0; i < zone_slots_.size(); ++i) counted += zone_slots_[i] != 0 || wood_slots_[i] != 0 ? 1U : 0U;
    out.u32(counted);
    for (std::size_t i = 0; i < zone_slots_.size(); ++i) {
        if (zone_slots_[i] == 0 && wood_slots_[i] == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.u16(zone_slots_[i]);
        out.u16(wood_slots_[i]);
    }
    // The third part (stage 4a, ADR 0063 §16): only when it says something
    // (or the fourth follows it).
    const bool pleaded = !pleas_.empty();  // the tenth part (ADR 0104) follows all the others
    const bool theft = theft_state() || pleaded;   // the seventh part (0085) follows all the others before it
    const bool planned = plan_state() || theft;  // the sixth part (4b) follows the third, the fourth and the fifth
    const bool warned = warning_count_ > 0 || planned;  // the fifth part follows the third and the fourth
    const bool qa = qa_state() || warned;
    if (!defence_state() && !qa) return;
    std::uint32_t n_marked = 0;
    for (const Conflict& c : conflicts_) n_marked += marked(c) ? 1U : 0U;
    out.u32(n_marked);
    for (const Conflict& c : conflicts_) {
        if (!marked(c)) continue;
        out.u32(c.id);
        for (const std::int32_t n : c.chased) out.i32(n);
        out.boolean(c.talked);
        out.u8(c.thieves);
        out.boolean(c.life);
    }
    out.u32(static_cast<std::uint32_t>(chases_.size()));
    for (const Chase& c : chases_) {
        out.i64(c.theft_day);
        out.i64(c.origin);
        out.u32(c.house);
        out.u8(c.neighbour);
        for (const std::int32_t n : c.heads) out.i32(n);
        out.u8(c.thieves);
        out.boolean(c.heard);
        out.u8(c.mode);
        out.u8(c.encounter);
        out.u8(c.gather);
        out.boolean(c.ordered);
        out.boolean(c.can);
        out.u32(c.leader);
        out.u32(static_cast<std::uint32_t>(c.members.size()));
        for (const PersonId q : c.members) out.u32(q);
        out.u8(c.delay);
        out.u8(c.slots);
    }
    out.u32(static_cast<std::uint32_t>(wounds_.size()));
    for (const WoundOut& w : wounds_) {
        out.u32(w.person);
        out.u8(w.type);
        out.i32(w.days);
        out.i32(w.bed_days);
        out.boolean(w.infected);
        out.i64(w.die_day);
        out.u32(w.conflict);
    }
    for (const std::int32_t n : neighbour_deaths_) out.i32(n);
    out.u32(static_cast<std::uint32_t>(mortal_.size()));
    for (const MortalWound& m : mortal_) {
        out.u32(m.person);
        out.u8(m.neighbour);
        out.u32(m.other);
        out.i64(m.die_day);
        out.u32(m.conflict);
    }
    // The fourth part (QA 1 of 3b, ADR 0063 §18): only when it says something.
    if (!qa) return;
    std::uint32_t n_quelled = 0;
    for (const Conflict& c : conflicts_) n_quelled += c.quelled ? 1U : 0U;
    out.u32(n_quelled);
    for (const Conflict& c : conflicts_) {
        if (c.quelled) out.u32(c.id);
    }
    std::uint32_t building = 0;
    for (const std::uint16_t n : build_slots_) building += n != 0 ? 1U : 0U;
    out.u32(building);
    for (std::size_t i = 0; i < build_slots_.size(); ++i) {
        if (build_slots_[i] == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.u16(build_slots_[i]);
    }
    out.u32(static_cast<std::uint32_t>(pair_fights_.size()));
    for (const PairFight& f : pair_fights_) {
        out.u32(f.a);
        out.u32(f.b);
        out.i64(f.day);
    }
    for (const auto* list : {&offenders_, &rearm_}) {
        out.u32(static_cast<std::uint32_t>(list->size()));
        for (const DayMark& m : *list) {
            out.u32(m.who);
            out.i64(m.until);
        }
    }
    // The fifth part (the leaving announced, ADR 0063 §18.9): once there was a warning.
    if (!warned) return;
    out.u32(warning_count_);
    out.u32(static_cast<std::uint32_t>(warnings_.size()));
    for (const LeaveWarning& w : warnings_) {
        out.u32(w.number);
        out.u32(w.house);
        out.u32(w.other);
        out.i64(w.day);
        out.i64(w.last_step);
        out.u8(w.kind);
        for (const auto* list : {&w.members, &w.others}) {
            out.u32(static_cast<std::uint32_t>(list->size()));
            for (const PersonId q : *list) out.u32(q);
        }
    }
    // The sixth part (stage 4b): the roles given and who asked to go.
    if (!planned) return;
    out.u32(static_cast<std::uint32_t>(roles_.size()));
    for (const RoleSet& r : roles_) {
        out.u32(r.person);
        out.u8(r.role);
    }
    out.u32(static_cast<std::uint32_t>(asks_.size()));
    for (const PartyAsk& a : asks_) {
        out.i64(a.theft_day);
        out.i64(a.origin);
        out.u32(a.who);
    }
    // The seventh part (0085, the theft by situation): only when there is something.
    if (!theft) return;
    std::uint32_t answered = 0;
    for (const Chase& c : chases_) answered += c.dropped != chase_code::kUnsaid ? 1U : 0U;
    out.u32(answered);
    for (std::size_t i = 0; i < chases_.size(); ++i) {
        if (chases_[i].dropped == chase_code::kUnsaid) continue;
        out.u32(static_cast<std::uint32_t>(i));
        out.u8(chases_[i].dropped);
    }
    out.u32(static_cast<std::uint32_t>(cases_.size()));
    for (const TheftCase& k : cases_) {
        out.i64(k.origin);
        out.i64(k.day);
        out.u32(k.house);
        out.u8(k.thief);
        out.u32(k.conflict);
        out.u8(k.state);
        out.u8(k.phase);
        out.u8(static_cast<std::uint8_t>((k.night_rain ? 1U : 0U) | (k.proof ? 2U : 0U) | (k.lied ? 4U : 0U) |
                                         (k.ordered ? 8U : 0U)));
        out.u16(k.suspects);
        out.u16(k.accused);
        out.u16(k.shown);
        for (const std::uint8_t w : k.weight) out.u8(w);
        out.u8(k.asked);
        out.i64(k.asked_until);
        out.i64(k.closed);
    }
    out.u32(static_cast<std::uint32_t>(asking_.size()));
    for (const AskAround& a : asking_) {
        out.u32(a.person);
        out.i64(a.day);
    }
    // The eighth part (ADR 0063 §21.5, P1443, P1447): the trail at dawn of each
    // case and what each order 829 asks; a block of before ends before it.
    if (cases_.empty() && asking_.empty() && !pleaded) return;
    for (const TheftCase& k : cases_) out.u8(k.dawn);
    for (const AskAround& a : asking_) {
        out.u32(a.number);
        out.u8(a.neighbour);
    }
    // The ninth part (P1412; ADR 0063 §21.22): the rain apart and going to
    // their castro; only when there is something (it needs a case).
    if (!raid_state() && !pleaded) return;
    for (const TheftCase& k : cases_) {
        out.u8(k.rain);
        out.u8(k.raid);
    }
    out.u32(static_cast<std::uint32_t>(raids_.size()));
    for (const Raid& r : raids_) {
        out.i64(r.day);
        out.u32(r.number);
        out.u32(r.leader);
        out.boolean(r.ordered);
        out.u32(static_cast<std::uint32_t>(r.members.size()));
        for (const PersonId q : r.members) out.u32(q);
    }
    // The tenth part (ADR 0104): the orders 820 and 824 applied.
    if (!pleaded) return;
    out.u32(static_cast<std::uint32_t>(pleas_.size()));
    for (const PleaAct& a : pleas_) {
        out.u32(a.conflict);
        out.i64(a.day);
        out.u8(a.what);
        out.u8(a.how);
        out.u8(a.moment);
        out.u8(a.result);
        out.u8(a.rank);
        out.u32(a.host);
        out.i32(a.prestige);
        out.i32(a.trust);
        out.u32(a.lost);
    }
}

bool ConflictSystem::theft_state() const noexcept {
    return !cases_.empty() || !asking_.empty() ||
           std::any_of(chases_.begin(), chases_.end(), [](const Chase& c) { return c.dropped != chase_code::kUnsaid; });
}

bool ConflictSystem::defence_state() const noexcept {
    return !chases_.empty() || !wounds_.empty() || !mortal_.empty() ||
           std::any_of(neighbour_deaths_.begin(), neighbour_deaths_.end(), [](std::int32_t n) { return n != 0; }) ||
           std::any_of(conflicts_.begin(), conflicts_.end(), [](const Conflict& c) { return marked(c); });
}

bool ConflictSystem::load(Reader& in) {
    spawn_.clear();
    if (in.at_end()) {
        enabled_ = false;
        settlement_ = kNoSettlement;
        old_castro_ = kNoSettlement;
        house_grudges_.clear();
        aside_.clear();
        boundaries_.clear();
        season_ = -1;
        zone_slots_.clear();
        wood_slots_.clear();
        build_slots_.clear();
        pair_fights_.clear();
        offenders_.clear();
        rearm_.clear();
        warnings_.clear();
        warning_count_ = 0;
        roles_.clear();
        asks_.clear();
        cases_.clear();
        asking_.clear();
        raids_.clear();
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
        chases_.clear();
        wounds_.clear();
        neighbour_deaths_.fill(0);
        mortal_.clear();
        life_spawn_.clear();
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
        // 0085 (P1416): a part may be negative (cleared after showing the herd).
        if (!in.ok() || !code_or_none(g.a) || g.b >= neighbour_code::kCount || g.amount < -100 || g.amount > 100 ||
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
    // The second part (3b); a 3a block ends here.
    SettlementId old_castro = kNoSettlement;
    std::vector<HouseGrudge> house_grudges;
    std::vector<SetAside> aside;
    std::vector<Boundary> boundaries;
    std::int32_t season = -1;
    std::vector<std::uint16_t> zone_slots;
    std::vector<std::uint16_t> wood_slots;
    constexpr std::uint32_t kMaxPeople = 1U << 24;
    if (!in.at_end()) {
        old_castro = in.u32();
        for (Conflict& c : conflicts) {
            c.accused = in.u32();
            c.who = in.u32();
            c.whom = in.u32();
            c.site = in.u8();
            if (!in.ok() || c.accused > kMaxPeople || c.who > kMaxPeople || c.whom > kMaxPeople ||
                (c.scale == conflict_scale::kA) != (c.accused != kNobody) ||
                (c.scale == conflict_scale::kA && (c.house == kNobody || c.house == c.accused))) {
                return false;
            }
        }
        for (Transfer& t : transfer_list) {
            t.to = in.u32();
            t.damage = in.boolean();
            if (!in.ok() || t.to > kMaxPeople) return false;
        }
        const std::uint32_t n_grudges = in.u32();
        if (!in.ok() || n_grudges > kMaxConflicts || n_grudges > in.remaining() / 32) return false;
        house_grudges.resize(n_grudges);
        for (HouseGrudge& g : house_grudges) {
            g.a = in.u32();
            g.b = in.u32();
            g.amount = in.i32();
            g.from = in.i64();
            g.until = in.i64();
            g.conflict = in.u32();
            if (!in.ok() || g.a == kNobody || g.b == kNobody || g.a > g.b || g.amount < 0 || g.amount > 100 || g.from < 0 ||
                g.from > kMaxDay || g.until <= g.from || g.until > kMaxDay * 2 || g.conflict < 1 || g.conflict > count) {
                return false;
            }
        }
        const std::uint32_t n_aside = in.u32();
        if (!in.ok() || n_aside > 1024 || n_aside > in.remaining() / 20) return false;
        aside.resize(n_aside);
        for (SetAside& a : aside) {
            a.house = in.u32();
            a.until = in.i64();
            a.conflict = in.u32();
            const std::uint32_t members = in.u32();
            if (!in.ok() || a.house == kNobody || a.house > kMaxPeople || a.until < 0 || a.until > kMaxDay * 2 ||
                a.conflict < 1 || a.conflict > count || members > 4096 || members > in.remaining() / 4) {
                return false;
            }
            a.members.resize(members);
            for (PersonId& q : a.members) {
                q = in.u32();
                if (!in.ok() || q == kNobody || q > kMaxPeople) return false;
            }
            if (!std::is_sorted(a.members.begin(), a.members.end())) return false;
        }
        const std::uint32_t n_bounds = in.u32();
        if (!in.ok() || n_bounds > kMaxConflicts || n_bounds > in.remaining() / 18) return false;
        boundaries.resize(n_bounds);
        for (Boundary& d : boundaries) {
            d.a = in.u32();
            d.b = in.u32();
            d.neighbour = in.u8();
            d.site = in.u8();
            d.until = in.i64();
            if (!in.ok() || d.a == kNobody || !code_or_none(d.neighbour) || (d.b == kNobody) == (d.neighbour == conflict_value::kNoNeighbour) ||
                d.site == conflict_value::kNoSite || d.until < 0 || d.until > kMaxDay * 2) {
                return false;
            }
        }
        season = in.i32();
        const std::uint32_t counted = in.u32();
        if (!in.ok() || season < 0 || season > 3 || counted > kMaxPeople || counted > in.remaining() / 8) return false;
        for (std::uint32_t i = 0; i < counted; ++i) {
            const std::uint32_t id = in.u32();
            const std::uint16_t z = in.u16();
            const std::uint16_t w = in.u16();
            if (!in.ok() || id == 0 || id > kMaxPeople || id <= zone_slots.size()) return false;  // ascending
            zone_slots.resize(id, 0);
            wood_slots.resize(id, 0);
            zone_slots[id - 1] = z;
            wood_slots[id - 1] = w;
        }
    }
    // The third part (stage 4a); a 3b block ends before it.
    std::vector<Chase> chases;
    std::vector<WoundOut> wounds;
    std::array<std::int32_t, neighbour_code::kCount> deaths{};
    std::vector<MortalWound> mortal;
    if (!in.at_end()) {
        const std::uint32_t n_marked = in.u32();
        if (!in.ok() || n_marked > count || n_marked > in.remaining() / 24) return false;
        std::uint32_t last = 0;
        for (std::uint32_t i = 0; i < n_marked; ++i) {
            const std::uint32_t id = in.u32();
            if (!in.ok() || id <= last || id > count) return false;
            last = id;
            Conflict& c = conflicts[id - 1];
            for (std::int32_t& n : c.chased) {
                n = in.i32();
                if (!in.ok() || n < 0 || !heads_ok(n)) return false;
            }
            c.talked = in.boolean();
            c.thieves = in.u8();
            c.life = in.boolean();
            if (!in.ok() || c.thieves > 2 || (c.life && c.weight != conflict_code::kWeights)) return false;
        }
        const std::uint32_t n_chases = in.u32();
        if (!in.ok() || n_chases > 64 || n_chases > in.remaining() / 40) return false;
        chases.resize(n_chases);
        for (Chase& c : chases) {
            c.theft_day = in.i64();
            c.origin = in.i64();
            c.house = in.u32();
            c.neighbour = in.u8();
            for (std::int32_t& n : c.heads) {
                n = in.i32();
                if (!in.ok() || n < 0 || n > 255) return false;
            }
            c.thieves = in.u8();
            c.heard = in.boolean();
            c.mode = in.u8();
            c.encounter = in.u8();
            c.gather = in.u8();
            c.ordered = in.boolean();
            c.can = in.boolean();
            c.leader = in.u32();
            const std::uint32_t members = in.u32();
            if (!in.ok() || c.theft_day < 0 || c.theft_day > kMaxDay || c.origin < 0 || c.house == kNobody ||
                c.house > kMaxPeople || c.neighbour >= neighbour_code::kCount || c.mode > chase_code::kLeave ||
                c.encounter > chase_code::kUnsaid || c.leader > kMaxPeople || members > 64 || members > in.remaining() / 4) {
                return false;
            }
            c.members.resize(members);
            for (PersonId& q : c.members) {
                q = in.u32();
                if (!in.ok() || q == kNobody || q > kMaxPeople) return false;
            }
            c.delay = in.u8();
            c.slots = in.u8();
            if (!in.ok() || c.delay > 8 || c.slots > 3) return false;
        }
        const std::uint32_t n_wounds = in.u32();
        if (!in.ok() || n_wounds > 4096 || n_wounds > in.remaining() / 26) return false;
        wounds.resize(n_wounds);
        for (WoundOut& w : wounds) {
            w.person = in.u32();
            w.type = in.u8();
            w.days = in.i32();
            w.bed_days = in.i32();
            w.infected = in.boolean();
            w.die_day = in.i64();
            w.conflict = in.u32();
            if (!in.ok() || w.person == kNobody || w.person > kMaxPeople || w.type >= war_code::kWounds || w.days < 0 ||
                w.days > 3650 || w.bed_days < 0 || w.bed_days > w.days || w.die_day < -1 || w.die_day > kMaxDay ||
                w.conflict > count) {
                return false;
            }
        }
        for (std::int32_t& n : deaths) {
            n = in.i32();
            if (!in.ok() || n < 0 || n > 255) return false;
        }
        const std::uint32_t n_mortal = in.u32();
        if (!in.ok() || n_mortal > 4096 || n_mortal > in.remaining() / 21) return false;
        mortal.resize(n_mortal);
        for (MortalWound& m : mortal) {
            m.person = in.u32();
            m.neighbour = in.u8();
            m.other = in.u32();
            m.die_day = in.i64();
            m.conflict = in.u32();
            if (!in.ok() || m.person == kNobody || m.person > kMaxPeople || !code_or_none(m.neighbour) ||
                m.other > kMaxPeople || m.die_day < 0 || m.die_day > kMaxDay || m.conflict > count) {
                return false;
            }
        }
    }
    // The fourth part (QA 1 of 3b); a 4a block ends before it.
    std::vector<std::uint16_t> build_slots;
    std::vector<PairFight> pair_fights;
    std::array<std::vector<DayMark>, 2> marks;
    if (!in.at_end()) {
        const std::uint32_t n_quelled = in.u32();
        if (!in.ok() || n_quelled > count || n_quelled > in.remaining() / 4) return false;
        std::uint32_t last = 0;
        for (std::uint32_t i = 0; i < n_quelled; ++i) {
            const std::uint32_t id = in.u32();
            if (!in.ok() || id <= last || id > count) return false;
            last = id;
            Conflict& c = conflicts[id - 1];
            if (!c.inside() || c.open() || c.outcome != conflict_code::kFadeAway) return false;
            c.quelled = true;
        }
        const std::uint32_t building = in.u32();
        if (!in.ok() || building > kMaxPeople || building > in.remaining() / 6) return false;
        for (std::uint32_t i = 0; i < building; ++i) {
            const std::uint32_t id = in.u32();
            const std::uint16_t n = in.u16();
            if (!in.ok() || id == 0 || id > kMaxPeople || id <= build_slots.size() || n == 0) return false;  // ascending
            build_slots.resize(id, 0);
            build_slots[id - 1] = n;
        }
        const std::uint32_t n_fights = in.u32();
        if (!in.ok() || n_fights > kMaxConflicts || n_fights > in.remaining() / 16) return false;
        pair_fights.resize(n_fights);
        for (std::size_t i = 0; i < pair_fights.size(); ++i) {
            PairFight& f = pair_fights[i];
            f.a = in.u32();
            f.b = in.u32();
            f.day = in.i64();
            if (!in.ok() || f.a == kNobody || f.a >= f.b || f.b > kMaxPeople || f.day < 0 || f.day > kMaxDay ||
                (i > 0 && (pair_fights[i - 1].a > f.a || (pair_fights[i - 1].a == f.a && pair_fights[i - 1].b >= f.b)))) {
                return false;
            }
        }
        for (std::vector<DayMark>& list : marks) {
            const std::uint32_t n = in.u32();
            if (!in.ok() || n > kMaxPeople || n > in.remaining() / 12) return false;
            list.resize(n);
            for (std::size_t i = 0; i < list.size(); ++i) {
                list[i].who = in.u32();
                list[i].until = in.i64();
                if (!in.ok() || list[i].who == kNobody || list[i].who > kMaxPeople || list[i].until < 0 ||
                    list[i].until > kMaxDay * 2 || (i > 0 && list[i - 1].who >= list[i].who)) {
                    return false;
                }
            }
        }
    }
    // The fifth part (§18.9); a block of before ends before it.
    std::vector<LeaveWarning> warnings;
    std::uint32_t warning_count = 0;
    if (!in.at_end()) {
        warning_count = in.u32();
        const std::uint32_t n = in.u32();
        // No warning yet only before the sixth part (stage 4b).
        if (!in.ok() || (warning_count == 0 && in.at_end()) || n > warning_count || n > 4096 || n > in.remaining() / 37) {
            return false;
        }
        warnings.resize(n);
        std::uint32_t last = 0;
        for (LeaveWarning& w : warnings) {
            w.number = in.u32();
            w.house = in.u32();
            w.other = in.u32();
            w.day = in.i64();
            w.last_step = in.i64();
            w.kind = in.u8();
            if (!in.ok() || w.number <= last || w.number > warning_count || w.house == kNobody || w.house > kMaxPeople ||
                w.other == kNobody || w.other > kMaxPeople || w.house == w.other || w.day < 0 || w.day > kMaxDay ||
                w.last_step < 0 || w.last_step > w.day || w.kind == ladder_kind::kNone || w.kind > ladder_kind::kTwoSteps) {
                return false;
            }
            last = w.number;
            for (std::vector<PersonId>* list : {&w.members, &w.others}) {
                const std::uint32_t m = in.u32();
                if (!in.ok() || m == 0 || m > 4096 || m > in.remaining() / 4) return false;
                list->resize(m);
                for (std::size_t i = 0; i < list->size(); ++i) {
                    (*list)[i] = in.u32();
                    if (!in.ok() || (*list)[i] == kNobody || (*list)[i] > kMaxPeople || (i > 0 && (*list)[i - 1] >= (*list)[i])) {
                        return false;
                    }
                }
            }
        }
    }
    // The sixth part (stage 4b); a block of before ends before it.
    std::vector<RoleSet> roles;
    std::vector<PartyAsk> asks;
    if (!in.at_end()) {
        const std::uint32_t n_roles = in.u32();
        if (!in.ok() || n_roles > kMaxPeople || n_roles > in.remaining() / 5) return false;
        roles.resize(n_roles);
        for (std::size_t i = 0; i < roles.size(); ++i) {
            roles[i].person = in.u32();
            roles[i].role = in.u8();
            if (!in.ok() || roles[i].person == kNobody || roles[i].person > kMaxPeople || roles[i].role >= war_code::kRoles ||
                (i > 0 && roles[i - 1].person >= roles[i].person)) {
                return false;
            }
        }
        const std::uint32_t n_asks = in.u32();
        if (!in.ok() || n_asks > chases.size() || n_asks > in.remaining() / 20) return false;
        asks.resize(n_asks);
        for (PartyAsk& a : asks) {
            a.theft_day = in.i64();
            a.origin = in.i64();
            a.who = in.u32();
            if (!in.ok() || a.who == kNobody || a.who > kMaxPeople ||
                std::none_of(chases.begin(), chases.end(),
                             [&](const Chase& c) { return c.theft_day == a.theft_day && c.origin == a.origin; })) {
                return false;
            }
        }
        // Written only when there is something, or the seventh part follows.
        if (roles.empty() && asks.empty() && in.at_end()) return false;
    }
    // The seventh part (0085); a block of before ends before it.
    std::vector<TheftCase> cases;
    std::vector<AskAround> asking;
    std::vector<Raid> raids;
    std::vector<PleaAct> pleas;
    if (!in.at_end()) {
        const std::uint32_t answered = in.u32();
        if (!in.ok() || answered > chases.size() || answered > in.remaining() / 5) return false;
        std::int64_t last = -1;
        for (std::uint32_t i = 0; i < answered; ++i) {
            const std::uint32_t index = in.u32();
            const std::uint8_t dropped = in.u8();
            if (!in.ok() || static_cast<std::int64_t>(index) <= last || index >= chases.size() ||
                (dropped != chase_code::kLetRun && dropped != chase_code::kGoAfter)) {
                return false;
            }
            last = index;
            chases[index].dropped = dropped;
        }
        const std::uint32_t n_cases = in.u32();
        if (!in.ok() || n_cases > kMaxConflicts || n_cases > in.remaining() / 55) return false;
        cases.resize(n_cases);
        for (std::size_t i = 0; i < cases.size(); ++i) {
            TheftCase& k = cases[i];
            k.number = static_cast<std::uint32_t>(i + 1);
            k.origin = in.i64();
            k.day = in.i64();
            k.house = in.u32();
            k.thief = in.u8();
            k.conflict = in.u32();
            k.state = in.u8();
            k.phase = in.u8();
            const std::uint8_t flags = in.u8();
            k.night_rain = (flags & 1U) != 0;
            k.proof = (flags & 2U) != 0;
            k.lied = (flags & 4U) != 0;
            k.ordered = (flags & 8U) != 0;
            k.suspects = in.u16();
            k.accused = in.u16();
            k.shown = in.u16();
            for (std::uint8_t& w : k.weight) w = in.u8();
            k.asked = in.u8();
            k.asked_until = in.i64();
            k.closed = in.i64();
            constexpr std::uint16_t kAll = (1U << neighbour_code::kCount) - 1;
            if (!in.ok() || k.origin < 0 || k.day < 0 || k.day > kMaxDay || k.house == kNobody || k.house > kMaxPeople ||
                k.thief >= neighbour_code::kCount || k.conflict > count || k.state > theft_code::kUnknown ||
                k.phase > theft_code::kClosed || flags > 15 || (k.suspects & ~kAll) != 0 || (k.accused & ~kAll) != 0 ||
                (k.shown & ~kAll) != 0 || (k.suspects & (1U << k.thief)) == 0 || !code_or_none(k.asked) ||
                k.asked_until < -1 || k.asked_until > kMaxDay * 2 || k.closed < -1 || k.closed > kMaxDay ||
                (k.phase == theft_code::kClosed) != (k.closed >= 0) || (k.proof && k.state != theft_code::kKnown) ||
                (i > 0 && cases[i - 1].day > k.day)) {
                return false;
            }
        }
        const std::uint32_t n_asking = in.u32();
        if (!in.ok() || n_asking > 4096 || n_asking > in.remaining() / 12) return false;
        asking.resize(n_asking);
        for (AskAround& a : asking) {
            a.person = in.u32();
            a.day = in.i64();
            if (!in.ok() || a.person == kNobody || a.person > kMaxPeople || a.day < 0 || a.day > kMaxDay) return false;
        }
        if (answered == 0 && cases.empty() && asking.empty() && in.at_end()) return false;  // written only when there is something, or the tenth part follows
        if (!in.at_end()) {  // the eighth part
            for (TheftCase& k : cases) {
                k.dawn = in.u8();
                if (!in.ok() || (k.dawn > theft_code::kHowCleared && k.dawn != theft_code::kHowUnread)) return false;
            }
            for (AskAround& a : asking) {
                a.number = in.u32();
                a.neighbour = in.u8();
                if (!in.ok() || a.number > cases.size() || !code_or_none(a.neighbour)) return false;
            }
        }
        bool ninth = false;
        if (!in.at_end()) {  // the ninth part (P1412)
            ninth = true;
            for (TheftCase& k : cases) {
                k.rain = in.u8();
                k.raid = in.u8();
                if (!in.ok() || k.rain > (theft_code::kRainNight | theft_code::kRainMorning) || k.raid > theft_code::kRaidWent ||
                    (k.rain != 0) != k.night_rain || (k.raid != theft_code::kRaidNone && k.state != theft_code::kKnown)) {
                    return false;
                }
            }
            const std::uint32_t n_raids = in.u32();
            if (!in.ok() || n_raids > 4096 || n_raids > in.remaining() / 21) return false;
            raids.resize(n_raids);
            for (Raid& r : raids) {
                r.day = in.i64();
                r.number = in.u32();
                r.leader = in.u32();
                r.ordered = in.boolean();
                const std::uint32_t n = in.u32();
                if (!in.ok() || r.day < 0 || r.day > kMaxDay + 1 || r.number == 0 || r.number > cases.size() || r.leader > kMaxPeople ||
                    n > 255 || n > in.remaining() / 4) {
                    return false;
                }
                r.members.resize(n);
                for (PersonId& q : r.members) {
                    q = in.u32();
                    if (!in.ok() || q == kNobody || q > kMaxPeople) return false;
                }
                if (cases[r.number - 1].raid != theft_code::kRaidPlanned && cases[r.number - 1].raid != theft_code::kRaidWent) return false;
            }
        }
        // A block of before: the night's rain only (the morning's was not kept apart).
        if (!ninth) {
            for (TheftCase& k : cases) k.rain = k.night_rain ? theft_code::kRainNight : 0;
        }
        if (!in.at_end()) {  // the tenth part (ADR 0104)
            const std::uint32_t n = in.u32();
            if (!in.ok() || n == 0 || n > kMaxConflicts || n > in.remaining() / 31) return false;
            pleas.resize(n);
            for (std::size_t i = 0; i < pleas.size(); ++i) {
                PleaAct& a = pleas[i];
                a.conflict = in.u32();
                a.day = in.i64();
                a.what = in.u8();
                a.how = in.u8();
                a.moment = in.u8();
                a.result = in.u8();
                a.rank = in.u8();
                a.host = in.u32();
                a.prestige = in.i32();
                a.trust = in.i32();
                a.lost = in.u32();
                if (!in.ok() || a.conflict == 0 || a.conflict > count || a.day < 0 || a.day > kMaxDay ||
                    a.what > plea_code::kSettle || a.how > 2 || a.moment < conflict_value::kM1 || a.moment > conflict_value::kM3 ||
                    a.result > plea_code::kRefusedB || a.rank > 3 || a.host > kMaxPeople || a.lost > kMaxPeople ||
                    a.prestige < -100 || a.prestige > 100 || a.trust < 0 || a.trust > 100 || (i > 0 && pleas[i - 1].day > a.day)) {
                    return false;
                }
            }
        }
    }
    if (!in.ok() || !in.at_end()) return false;
    cases_ = std::move(cases);
    raids_ = std::move(raids);
    pleas_ = std::move(pleas);
    plea_trust_.clear();
    plea_trust_day_ = -1;
    asking_ = std::move(asking);
    roles_ = std::move(roles);
    asks_ = std::move(asks);
    warnings_ = std::move(warnings);
    warning_count_ = warning_count;
    build_slots_ = std::move(build_slots);
    pair_fights_ = std::move(pair_fights);
    offenders_ = std::move(marks[0]);
    rearm_ = std::move(marks[1]);
    chases_ = std::move(chases);
    wounds_ = std::move(wounds);
    neighbour_deaths_ = deaths;
    mortal_ = std::move(mortal);
    life_spawn_.clear();
    enabled_ = true;
    settlement_ = settlement;
    enabled_day_ = enabled_day;
    old_castro_ = old_castro;
    house_grudges_ = std::move(house_grudges);
    aside_ = std::move(aside);
    boundaries_ = std::move(boundaries);
    season_ = season;
    zone_slots_ = std::move(zone_slots);
    wood_slots_ = std::move(wood_slots);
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
