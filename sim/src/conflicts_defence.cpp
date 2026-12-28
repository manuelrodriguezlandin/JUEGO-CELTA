// Stage 4a of C1 + G1, the theft is chased (ADR 0063 §16.1; P762-P784): the
// party, the chase, the encounter, the clash, the wounds and the accounts of a
// life. Members of ConflictSystem (conflicts.hpp); only with the neighbours on.

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/skills.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL", as conflicts.cpp
constexpr std::uint64_t kPurposeChase = 4;  // a party: (its theft's event, the day)
constexpr std::uint64_t kPurposeFight = 5;  // the wounds of a fight of M3: (conflict, day)
constexpr std::uint64_t kPurposeSize = 6;   // how many go «ya»: (its theft's event, the night)
constexpr std::uint64_t kPurposePen = 13;   // the enclosure at night (P1411): (its theft's event, the night)
constexpr std::int64_t kFighterMax = 60;    // a fight inside (A): 16-60
constexpr std::size_t kMaxMortal = 4096;

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::int32_t total(const std::array<std::int32_t, food_code::kSpecies>& heads) {
    std::int32_t n = 0;
    for (const std::int32_t h : heads) n += h;
    return n;
}

// 1 bold, 2 cautious, 0 neither (thirds of the assembly's boldness, as house_character).
std::uint8_t character_of(const AssemblySystem* assembly, const World& world, PersonId id) {
    if (assembly == nullptr || id == kNobody) return 0;
    const Fixed b = assembly->boldness_of(world, id);
    const Fixed third = Fixed::from_raw(Fixed::one().raw() / 3);
    if (b >= third) return 1;
    if (b <= -third) return 2;
    return 0;
}

}  // namespace

bool ConflictSystem::defence_on() const noexcept {
    return enabled_ && neighbours_ != nullptr && neighbours_->enabled();
}

const WarData* ConflictSystem::war() const noexcept {
    return neighbours_ != nullptr ? &neighbours_->war() : nullptr;
}

bool ConflictSystem::wounded(PersonId id) const noexcept {
    if (needs_ != nullptr && needs_->wounded(id)) return true;
    return std::any_of(wounds_.begin(), wounds_.end(), [id](const WoundOut& w) { return w.person == id; });
}

Fixed ConflictSystem::hunting_strength(PersonId id) const noexcept {
    const std::int32_t level = skills_ != nullptr ? skills_->level(id, skill_code::kHunting) : 0;
    const std::int32_t divisor = std::max(1, neighbours_->war().params.hunting_divisor);
    return Fixed::one() + Fixed::from_raw(Fixed::from_int(level).raw() / divisor);
}

bool ConflictSystem::healer_in_castro(const World& world) const {
    if (skills_ == nullptr) return false;
    const std::span<const Person> all = world.people().all();
    const std::int32_t level = neighbours_->war().params.infection_heal_level;
    // Stage 4b (P774): with someone given the role of quien cura, it is their curar.
    bool given = false;
    for (const RoleSet& r : roles_) {
        if (r.role != war_code::kRoleHealer || all[r.person - 1].is_dead() || all[r.person - 1].home != settlement_) continue;
        given = true;
        if (!wounded(r.person) && skills_->level(r.person, skill_code::kHealing) >= level) return true;
    }
    if (given) return false;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == settlement_ && !wounded(id) && skills_->level(id, skill_code::kHealing) >= level) {
            return true;
        }
    }
    return false;
}

std::uint8_t ConflictSystem::danger_mask(std::int64_t day) const noexcept {
    if (!defence_on()) return 0;
    std::uint8_t mask = neighbours_->stance() == war_code::kDanger ? 0b011 : 0;
    for (const Chase& c : chases_) {
        if (c.theft_day == day - 1 && c.heard && c.mode != chase_code::kLeave && c.members.size() >= 2) {
            mask = static_cast<std::uint8_t>(mask | c.slots);
        }
    }
    return mask;
}

bool ConflictSystem::lookout() const noexcept {
    if (!defence_on()) return false;
    const std::uint8_t s = neighbours_->stance();
    return s < war_code::kStances && neighbours_->war().stances[s].lookout;
}

std::uint8_t ConflictSystem::party_slots(PersonId id, std::int64_t day) const noexcept {
    std::uint8_t mask = 0;
    for (const Chase& c : chases_) {
        if (c.theft_day != day - 1 || c.mode == chase_code::kLeave || c.members.size() < 2) continue;
        if (std::find(c.members.begin(), c.members.end(), id) != c.members.end()) {
            mask = static_cast<std::uint8_t>(mask | c.slots);
        }
    }
    // P1412: a party gone to their castro, the whole day.
    for (const Raid& r : raids_) {
        if (r.day == day && std::find(r.members.begin(), r.members.end(), id) != r.members.end()) mask = static_cast<std::uint8_t>(mask | 0b011U);
    }
    return mask;
}

bool ConflictSystem::night_out(PersonId id, std::int64_t day) const noexcept {
    for (const Chase& c : chases_) {
        if (c.theft_day != day - 1 || !c.heard || c.mode != chase_code::kNow || c.members.size() < 2) continue;
        if (std::find(c.members.begin(), c.members.end(), id) != c.members.end()) return true;
    }
    return false;
}

void ConflictSystem::dying_today(std::int64_t today, std::vector<PersonId>& out) const {
    if (outputs_day_ != today - 1) return;
    for (const WoundOut& w : wounds_) {
        if (w.die_day >= 0 && w.die_day <= today) out.push_back(w.person);
    }
}

bool ConflictSystem::revenge_against_us_on(const World& world, std::int64_t day) const {
    if (!enabled_ || day < 0) return false;
    for (const Event& e : world.events().between(day, day)) {
        if (e.kind != event_kind::kConflictOpened) continue;
        const Conflict* c = get(conflict_value::id_of(e.value));
        if (c != nullptr && c->cause == conflict_code::kCauseRevenge && c->house != kNobody && !c->ours_complain &&
            !c->inside()) {
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------------ the party

// Who goes and who leads (§16.1.3): men of 16-45, sound (no wound, not in bed,
// rested >= umbral_agotada this morning), the house robbed first, then its kin
// houses, then the rest, each group by hunting.
void ConflictSystem::pick_one(const World& world, Chase& chase) const {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const WarParams& w = neighbours_->war().params;
    chase.members.clear();
    chase.leader = kNobody;
    chase.can = false;
    if (agenda_ == nullptr) return;
    const PersonId robbed = agenda_->household_of(current_house(world, chase.house));
    // The houses of the castro and their heads (a few: built once).
    std::vector<std::pair<PersonId, std::vector<PersonId>>> houses;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_) continue;
        const PersonId h = agenda_->household_of(id);
        if (h == kNobody) continue;
        auto it = std::find_if(houses.begin(), houses.end(), [h](const auto& e) { return e.first == h; });
        if (it == houses.end()) {
            houses.emplace_back(h, std::vector<PersonId>{});
            it = houses.end() - 1;
        }
        it->second.push_back(id);
    }
    PersonId robbed_head = kNobody;
    for (const auto& [h, members] : houses) {
        if (h == robbed && assembly_ != nullptr) robbed_head = assembly_->head_of(world, members, today);
    }
    struct Candidate {
        std::uint8_t other_role = 0;  // stage 4b: given a role other than los que salen (goes after)
        std::uint8_t group = 2;
        std::int32_t hunting = 0;
        PersonId id = kNobody;
        std::int64_t age = 0;
    };
    std::vector<Candidate> candidates;
    for (const auto& [h, members] : houses) {
        std::uint8_t group = 2;
        if (h == robbed) {
            group = 0;
        } else if (robbed_head != kNobody && assembly_ != nullptr) {
            const PersonId head = assembly_->head_of(world, members, today);
            if (head != kNobody && assembly_->related_houses(world, robbed_head, head)) group = 1;
        }
        for (const PersonId id : members) {
            // §16.1.3: men of 16-45, sound, rested; a limp never goes (P773). One definition (go_block, P1091).
            if (go_block(world, id) != chase_code::kGoes) continue;
            Candidate c;
            const std::uint8_t given = roles_.empty() ? war_code::kRoles : role_given(id);
            c.other_role =
                given < war_code::kRoles && given != war_code::kRoleParty && given != war_code::kRoleLeader ? 1 : 0;
            c.group = group;
            c.hunting = skills_ != nullptr ? skills_->level(id, skill_code::kHunting) : 0;
            c.id = id;
            c.age = People::age_years(all[id - 1], today);
            candidates.push_back(c);
        }
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        if (a.other_role != b.other_role) return a.other_role < b.other_role;
        if (a.group != b.group) return a.group < b.group;
        if (a.hunting != b.hunting) return a.hunting > b.hunting;
        return a.id < b.id;
    });
    // P1092: quien cura stays to heal those who come back while two others
    // can go; else they go the last.
    const PersonId cure = healer(world);
    const auto cure_at = std::find_if(candidates.begin(), candidates.end(), [cure](const Candidate& c) { return c.id == cure; });
    if (cure != kNobody && cure_at != candidates.end()) {
        const Candidate moved = *cure_at;
        candidates.erase(cure_at);
        if (candidates.size() < 2) candidates.push_back(moved);
    }
    if (candidates.size() < 2) {
        chase.mode = chase_code::kLeave;
        return;
    }
    chase.can = true;
    // The leader (P1091): the one given, if he can go today; else the one by
    // default (default_leader, as plan(): of 25-45 with the most hunting; on a
    // tie, the house robbed), never quien cura while there is another.
    PersonId lead = given_leader(world);
    if (lead != kNobody && go_block(world, lead) != chase_code::kGoes) lead = kNobody;
    if (lead == kNobody) lead = default_leader(world, robbed, cure);
    if (lead == kNobody || std::none_of(candidates.begin(), candidates.end(), [lead](const Candidate& c) { return c.id == lead; })) {
        lead = candidates.front().id;
    }
    const auto leader_at = std::find_if(candidates.begin(), candidates.end(), [lead](const Candidate& c) { return c.id == lead; });
    const Candidate* leader = &*leader_at;
    chase.leader = leader->id;
    if (!chase.ordered) {
        // §16.1.3: «ya» if the leader is bold or the house robbed is his;
        // else «juntar»; one small head with a cautious leader: let it be.
        const std::uint8_t character = character_of(assembly_, world, chase.leader);
        const bool one_small = total(chase.heads) == 1 && chase.heads[food_code::kCattle] == 0;
        if (one_small && character == 2) {
            chase.mode = chase_code::kLeave;
        } else if (character == 1 || leader->group == 0) {
            chase.mode = chase_code::kNow;
        } else {
            chase.mode = chase_code::kGather;
        }
    }
    if (chase.mode == chase_code::kLeave) return;
    std::int32_t size = 0;
    if (chase.mode == chase_code::kNow) {
        Rng rng = world.stream(stream_key(kPurposeSize, static_cast<std::uint64_t>(chase.origin),
                                          static_cast<std::uint64_t>(chase.theft_day)));
        size = static_cast<std::int32_t>(rng.uniform_int(w.chase_now_min, w.chase_now_max));
    } else {
        size = chase.gather > 0 ? chase.gather : w.gather_default;
    }
    size = std::clamp(size, 2, std::max(2, w.party_max));
    size = std::min(size, static_cast<std::int32_t>(candidates.size()));
    for (std::int32_t i = 0; i < size; ++i) chase.members.push_back(candidates[static_cast<std::size_t>(i)].id);
    if (std::find(chase.members.begin(), chase.members.end(), chase.leader) == chase.members.end()) {
        chase.members.back() = chase.leader;
    }
    // W12 (stage 4b): who asked to go and was told yes goes too.
    for (const PartyAsk& a : asks_) {
        if (a.theft_day == chase.theft_day && a.origin == chase.origin && static_cast<std::int32_t>(chase.members.size()) < w.party_max &&
            std::find(chase.members.begin(), chase.members.end(), a.who) == chase.members.end() &&
            !world.people().all()[a.who - 1].is_dead()) {
            chase.members.push_back(a.who);
        }
    }
    const Neighbour& n = neighbours_->neighbours().neighbours[chase.neighbour];
    const std::int32_t minutes = (n.walk_min + n.walk_max) / 2;
    chase.delay = static_cast<std::uint8_t>((chase.heard ? 0 : 1) + (chase.mode == chase_code::kGather ? w.gather_delay : 0));
    chase.slots = static_cast<std::uint8_t>(1U | (chase.delay >= 2 || minutes > w.danger_far_minutes ? 2U : 0U));
}

// P1533 (§21.25.1): with other thefts the same night, the parties are formed
// together; alone, as always.
void ConflictSystem::pick_party(const World& world, Chase& chase) const {
    std::vector<Chase> night;
    if (chase.origin >= 0 && total(chase.heads) > 0) {
        for (const Chase& c : chases_) {
            if (c.theft_day == chase.theft_day && c.origin >= 0 && c.origin != chase.origin && total(c.heads) > 0) night.push_back(c);
        }
    }
    if (night.empty()) {
        pick_one(world, chase);
        return;
    }
    night.push_back(chase);
    assign_night(world, night);
    chase = night.back();
}

void ConflictSystem::refresh_night(const World& world, std::int64_t theft_day) {
    std::vector<Chase*> mine;
    for (Chase& c : chases_) {
        if (c.theft_day == theft_day && c.origin >= 0 && total(c.heads) > 0) mine.push_back(&c);
    }
    if (mine.size() < 2) return;
    std::vector<Chase> night;
    night.reserve(mine.size());
    for (const Chase* c : mine) night.push_back(*c);
    assign_night(world, night);
    for (std::size_t i = 0; i < mine.size(); ++i) *mine[i] = std::move(night[i]);
}

// One person, one party (P1533, §21.25.1): each house robbed and its kin go
// after their own theft first (kin of both: the theft with more heads, then
// the first); the leader by default is of the house robbed if one can go
// (default_leader within that party), the one given goes with his own; then
// the rest fill the shortest party up to its size (never over partida_max).
// A party left without two stays in «dejar».
void ConflictSystem::assign_night(const World& world, std::vector<Chase>& night) const {
    const std::int64_t today = world.days_elapsed();
    const WarParams& w = neighbours_->war().params;
    const std::size_t k = night.size();
    for (Chase& c : night) {
        c.members.clear();
        c.leader = kNobody;
        c.can = false;
    }
    if (agenda_ == nullptr) return;
    // The order of priority: more heads first, then the theft first told.
    std::vector<std::size_t> order(k);
    for (std::size_t i = 0; i < k; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&night](std::size_t a, std::size_t b) {
        const std::int32_t ha = total(night[a].heads);
        const std::int32_t hb = total(night[b].heads);
        if (ha != hb) return ha > hb;
        return night[a].origin < night[b].origin;
    });
    // The houses of the castro (a few: built once), as pick_one.
    const std::span<const Person> all = world.people().all();
    std::vector<std::pair<PersonId, std::vector<PersonId>>> houses;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_) continue;
        const PersonId h = agenda_->household_of(id);
        if (h == kNobody) continue;
        auto it = std::find_if(houses.begin(), houses.end(), [h](const auto& e) { return e.first == h; });
        if (it == houses.end()) {
            houses.emplace_back(h, std::vector<PersonId>{});
            it = houses.end() - 1;
        }
        it->second.push_back(id);
    }
    std::vector<PersonId> robbed(k, kNobody);
    std::vector<PersonId> robbed_head(k, kNobody);
    for (std::size_t i = 0; i < k; ++i) {
        robbed[i] = agenda_->household_of(current_house(world, night[i].house));
        for (const auto& [h, members] : houses) {
            if (h == robbed[i] && assembly_ != nullptr) robbed_head[i] = assembly_->head_of(world, members, today);
        }
    }
    struct Candidate {
        PersonId id = kNobody;
        std::uint8_t other_role = 0;
        std::int32_t hunting = 0;
        std::vector<std::uint8_t> group;
        std::int32_t pref = -1;  // the theft whose party is his own; -1: none (the rest)
    };
    std::vector<Candidate> candidates;
    for (const auto& [h, members] : houses) {
        std::vector<std::uint8_t> group(k, 2);
        const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, members, today) : kNobody;
        for (std::size_t i = 0; i < k; ++i) {
            if (h == robbed[i]) {
                group[i] = 0;
            } else if (robbed_head[i] != kNobody && head != kNobody && assembly_->related_houses(world, robbed_head[i], head)) {
                group[i] = 1;
            }
        }
        for (const PersonId id : members) {
            if (go_block(world, id) != chase_code::kGoes) continue;
            Candidate c;
            const std::uint8_t given = roles_.empty() ? war_code::kRoles : role_given(id);
            c.other_role =
                given < war_code::kRoles && given != war_code::kRoleParty && given != war_code::kRoleLeader ? 1 : 0;
            c.hunting = skills_ != nullptr ? skills_->level(id, skill_code::kHunting) : 0;
            c.id = id;
            c.group = group;
            std::uint8_t best = 2;
            for (std::size_t i = 0; i < k; ++i) best = std::min(best, group[i]);
            if (best < 2) {
                for (const std::size_t i : order) {
                    if (group[i] == best) {
                        c.pref = static_cast<std::int32_t>(i);
                        break;
                    }
                }
            }
            candidates.push_back(std::move(c));
        }
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        if (a.other_role != b.other_role) return a.other_role < b.other_role;
        if (a.hunting != b.hunting) return a.hunting > b.hunting;
        return a.id < b.id;
    });
    const PersonId cure = healer(world);  // P1092: the last of all
    const auto in = [](const std::vector<PersonId>& v, PersonId id) { return std::find(v.begin(), v.end(), id) != v.end(); };
    // The leaders.
    std::vector<PersonId> taken;
    const PersonId given = given_leader(world);
    if (given != kNobody && go_block(world, given) == chase_code::kGoes) {
        for (const Candidate& c : candidates) {
            if (c.id != given) continue;
            const std::size_t g = c.pref >= 0 ? static_cast<std::size_t>(c.pref) : order.front();
            night[g].leader = given;
            taken.push_back(given);
        }
    }
    for (const std::size_t i : order) {
        if (night[i].leader != kNobody) continue;
        std::vector<PersonId> own_house;
        std::vector<PersonId> own;
        std::vector<PersonId> rest;
        for (const Candidate& c : candidates) {
            if (in(taken, c.id) || c.id == cure) continue;
            if (c.pref == static_cast<std::int32_t>(i)) {
                own.push_back(c.id);
                if (c.group[i] == 0) own_house.push_back(c.id);
            } else if (c.pref < 0) {
                rest.push_back(c.id);
            }
        }
        PersonId lead = default_leader(world, robbed[i], cure, &own_house);
        if (lead == kNobody) lead = default_leader(world, robbed[i], cure, &own);
        if (lead == kNobody) lead = default_leader(world, robbed[i], cure, &rest);
        if (lead == kNobody) lead = !own.empty() ? own.front() : !rest.empty() ? rest.front() : kNobody;
        night[i].leader = lead;
        if (lead != kNobody) taken.push_back(lead);
    }
    // The modes and the sizes (as pick_one).
    std::vector<std::int32_t> size(k, 0);
    for (std::size_t i = 0; i < k; ++i) {
        Chase& chase = night[i];
        if (chase.leader == kNobody) {
            chase.mode = chase_code::kLeave;
            continue;
        }
        if (!chase.ordered) {
            const std::uint8_t character = character_of(assembly_, world, chase.leader);
            const bool one_small = total(chase.heads) == 1 && chase.heads[food_code::kCattle] == 0;
            const bool his = agenda_->household_of(chase.leader) == robbed[i];
            if (one_small && character == 2) {
                chase.mode = chase_code::kLeave;
            } else if (character == 1 || his) {
                chase.mode = chase_code::kNow;
            } else {
                chase.mode = chase_code::kGather;
            }
        }
        if (chase.mode == chase_code::kLeave) continue;
        std::int32_t n = 0;
        if (chase.mode == chase_code::kNow) {
            Rng rng = world.stream(stream_key(kPurposeSize, static_cast<std::uint64_t>(chase.origin),
                                              static_cast<std::uint64_t>(chase.theft_day)));
            n = static_cast<std::int32_t>(rng.uniform_int(w.chase_now_min, w.chase_now_max));
        } else {
            n = chase.gather > 0 ? chase.gather : w.gather_default;
        }
        size[i] = std::clamp(n, 2, std::max(2, w.party_max));
        chase.members.push_back(chase.leader);
    }
    // Own people first, by the priority of the thefts.
    std::vector<PersonId> used;
    for (const std::size_t i : order) {
        if (!night[i].members.empty()) used.push_back(night[i].leader);
    }
    for (const std::size_t i : order) {
        Chase& chase = night[i];
        std::vector<const Candidate*> own;
        for (const Candidate& c : candidates) {
            if (c.pref == static_cast<std::int32_t>(i) && c.id != cure && !in(used, c.id)) own.push_back(&c);
        }
        std::stable_sort(own.begin(), own.end(), [i](const Candidate* a, const Candidate* b) { return a->group[i] < b->group[i]; });
        for (const Candidate* c : own) {
            // Beyond the size they stay home: they never go after the other theft.
            if (!chase.members.empty() && static_cast<std::int32_t>(chase.members.size()) < size[i]) {
                chase.members.push_back(c->id);
                used.push_back(c->id);
            }
        }
    }
    // Then the rest (of neither house nor their kin) and quien cura, each to the shortest party.
    std::vector<PersonId> fill;
    for (const Candidate& c : candidates) {
        if (c.pref < 0 && c.id != cure && !in(used, c.id)) fill.push_back(c.id);
    }
    if (cure != kNobody && go_block(world, cure) == chase_code::kGoes && !in(used, cure)) fill.push_back(cure);
    for (const PersonId id : fill) {
        std::size_t best = k;
        for (const std::size_t i : order) {
            const Chase& chase = night[i];
            if (chase.members.empty() || static_cast<std::int32_t>(chase.members.size()) >= size[i]) continue;
            // P1092: quien cura only to a party left with fewer than two.
            if (id == cure && chase.members.size() >= 2) continue;
            if (best == k || chase.members.size() < night[best].members.size()) best = i;
        }
        if (best == k) continue;
        night[best].members.push_back(id);
        used.push_back(id);
    }
    // A party without two does not go; the others can.
    for (std::size_t i = 0; i < k; ++i) {
        Chase& chase = night[i];
        if (chase.members.empty()) continue;
        if (chase.members.size() >= 2) {
            chase.can = true;
        } else {
            used.erase(std::remove(used.begin(), used.end(), chase.leader), used.end());
            chase.members.clear();
            chase.mode = chase_code::kLeave;
        }
    }
    for (std::size_t i = 0; i < k; ++i) {
        Chase& chase = night[i];
        if (!chase.members.empty()) continue;
        std::int32_t free = 0;
        for (const Candidate& c : candidates) free += in(used, c.id) ? 0 : 1;
        chase.can = free >= 2;
    }
    for (std::size_t i = 0; i < k; ++i) {
        Chase& chase = night[i];
        if (chase.members.empty()) continue;
        // W12 (stage 4b): who asked to go and was told yes goes too, if not in another party.
        for (const PartyAsk& a : asks_) {
            if (a.theft_day == chase.theft_day && a.origin == chase.origin && static_cast<std::int32_t>(chase.members.size()) < w.party_max &&
                !in(used, a.who) && !all[a.who - 1].is_dead()) {
                chase.members.push_back(a.who);
                used.push_back(a.who);
            }
        }
        const Neighbour& n = neighbours_->neighbours().neighbours[chase.neighbour];
        const std::int32_t minutes = (n.walk_min + n.walk_max) / 2;
        chase.delay = static_cast<std::uint8_t>((chase.heard ? 0 : 1) + (chase.mode == chase_code::kGather ? w.gather_delay : 0));
        chase.slots = static_cast<std::uint8_t>(1U | (chase.delay >= 2 || minutes > w.danger_far_minutes ? 2U : 0U));
    }
}

// P763, P782: the reach (one definition for the chase and the stop's words, P1095).
Fixed ConflictSystem::reach_of(const Chase& chase) const {
    const WarParams& w = neighbours_->war().params;
    const Neighbour& n = neighbours_->neighbours().neighbours[chase.neighbour];
    const std::int32_t minutes = (n.walk_min + n.walk_max) / 2;
    Fixed reach = w.reach_base - w.reach_slot * Fixed::from_int(chase.delay);
    const std::int32_t far = std::min(minutes, w.reach_far_minutes);
    reach += Fixed::from_raw(w.reach_far.raw() / w.reach_far_minutes * far);
    if (chase.delay >= 1 && minutes < w.reach_near_minutes) reach = reach * w.reach_near_mult;
    reach = std::clamp(reach, w.reach_min, w.reach_max);
    // P1447: without a trail and unheard, only if they guess the way (after the clamp: below reach_min too).
    if (trail_lost(chase)) reach = reach * w.trail_lost_reach;
    return reach;
}

Fixed ConflictSystem::strength_of(const Chase& chase) const {
    const WarParams& w = neighbours_->war().params;
    Fixed ours;
    for (const PersonId id : chase.members) ours += hunting_strength(id);
    if (chase.delay == 0) ours = ours * w.surprise;
    const std::int32_t divisor = std::max(1, w.hunting_divisor);
    // Their hunting at the mean of caza_vecino_min..max (in halves, exact).
    const std::int64_t halves = std::int64_t{w.neighbour_hunting_min} + w.neighbour_hunting_max;
    const Fixed one_thief = Fixed::one() + Fixed::from_raw(Fixed::from_int(static_cast<std::int32_t>(halves)).raw() / (2 * divisor));
    const Fixed theirs = one_thief * Fixed::from_int(std::max<std::int32_t>(1, chase.thieves));
    return theirs > Fixed::zero() ? ours / theirs : Fixed::from_int(10);
}

std::uint8_t ConflictSystem::character(const World& world, PersonId id) const { return character_of(assembly_, world, id); }

Chase ConflictSystem::preview(const World& world, const Chase& base, std::uint8_t mode, std::uint8_t gather) const {
    Chase next = base;
    next.mode = mode;
    next.gather = gather;
    next.ordered = true;
    if (defence_on()) pick_party(world, next);
    if (next.mode == chase_code::kLeave) next.members.clear();
    return next;
}

std::vector<Chase> ConflictSystem::preview_night(const World& world, const Chase& base, std::uint8_t mode, std::uint8_t gather) const {
    Chase next = base;
    next.mode = mode;
    next.gather = gather;
    next.ordered = true;
    std::vector<Chase> night;
    for (const Chase& c : chases_) {
        if (c.theft_day == base.theft_day && c.origin >= 0 && total(c.heads) > 0) night.push_back(c.origin == base.origin ? next : c);
    }
    if (night.size() >= 2 && defence_on()) assign_night(world, night);
    for (Chase& c : night) {
        if (c.mode == chase_code::kLeave) c.members.clear();
    }
    return night;
}

// The thefts against us tonight (the neighbours ran before): the party of tomorrow.
void ConflictSystem::plan_chases(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Event> all = world.events().events();
    const std::span<const Event> day = world.events().between(today, today);
    if (day.empty()) return;
    const std::size_t base = static_cast<std::size_t>(day.data() - all.data());
    std::vector<std::pair<std::size_t, Event>> thefts;
    for (std::size_t i = 0; i < day.size(); ++i) {
        if (day[i].kind == event_kind::kCattleTheft && day[i].subject != 0) thefts.emplace_back(base + i, day[i]);
    }
    // P1473 (§21.17): first every fight at the enclosure of the night, then
    // the parties. With two thefts in one night, the second one's enclosure
    // could wound the leader the first party had already picked (the party
    // then went with a wounded leader, and plan() named another).
    std::vector<Chase> night;
    for (const auto& [index, e] : thefts) {
        const TheftValue v = TheftValue::unpack(e.value);
        if (v.heads() <= 0 || e.object >= neighbour_code::kCount) continue;
        Chase c;
        c.theft_day = today;
        c.origin = static_cast<std::int64_t>(index);
        c.house = e.subject;
        c.neighbour = static_cast<std::uint8_t>(e.object);
        c.heads[food_code::kCattle] = v.cattle;
        c.heads[food_code::kSheep] = v.sheep;
        c.heads[food_code::kGoat] = v.goats;
        c.thieves = std::max<std::uint8_t>(1, v.thieves);
        c.heard = v.heard;
        if (c.heard) pen(world, c);  // P1411: heard while taking them out of the enclosure
        night.push_back(std::move(c));
    }
    // P1533: two thefts with heads tonight, their parties formed together.
    std::size_t with_heads = 0;
    for (const Chase& c : night) with_heads += total(c.heads) > 0 ? 1U : 0U;
    if (with_heads >= 2) {
        std::vector<Chase*> mine;
        std::vector<Chase> both;
        for (Chase& c : night) {
            if (total(c.heads) <= 0) continue;
            mine.push_back(&c);
            both.push_back(c);
        }
        assign_night(world, both);
        for (std::size_t i = 0; i < mine.size(); ++i) *mine[i] = std::move(both[i]);
    }
    for (Chase& c : night) {
        if (total(c.heads) > 0) {
            if (with_heads < 2) pick_party(world, c);
            ask_to_go(world, c, night);  // W12 (stage 4b)
        } else {
            c.mode = chase_code::kLeave;  // they ran without the cattle: nothing to chase
        }
        // 0085 (P1413): what the castro will know of it; P1460: only with heads
        // out of the enclosure (an attempt that took nothing has no case).
        if (total(c.heads) > 0) open_case(world, c);
        // P769: with the warning at night and a party going, «En peligro» from now.
        if (c.heard && c.mode != chase_code::kLeave && c.members.size() >= 2) {
            world.record_event(event_kind::kStanceChange, settlement_, war_code::kDanger,
                               stance_reason::value(neighbours_->stance(), stance_reason::kWarning));
        }
        chases_.push_back(std::move(c));
    }
}

OrderResult ConflictSystem::on_order(World& world, const Order& order) {
    if (order.kind == order_kind::kRole) return on_role(world, order);
    if (order.kind == order_kind::kRaid) return on_raid(world, order);  // P1412
    if (order_kind::is_theft(order.kind)) return on_theft_order(world, order);  // 0085
    if (order_kind::is_plea(order.kind)) return on_plea(world, order);  // ADR 0104
    if (order.kind != order_kind::kChase && order.kind != order_kind::kEncounter) return OrderResult::not_mine();
    if (!defence_on()) return OrderResult::rejected(order_reason::kNotPossible);
    const std::int64_t today = world.days_elapsed();
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    Chase* chase = nullptr;
    for (Chase& c : chases_) {
        if (c.theft_day == today - 1 && total(c.heads) > 0 && (order.target == 0 || order.target == c.house)) {  // P1411
            chase = &c;
            break;
        }
    }
    if (chase == nullptr) return OrderResult::rejected(order_reason::kNotPossible);  // nothing to chase
    // Una vida (P1100, P1183): only the person you live decides, and only if
    // she leads the party; anyone else's order is not of this mode.
    if (life_ != nullptr && life_->mode() == play_mode::kLife && (life_->led() == kNobody || chase->leader != life_->led())) {
        return OrderResult::rejected(order_reason::kNotInMode);
    }
    if (order.kind == order_kind::kChase) {
        const WarParams& w = neighbours_->war().params;
        if (q[0] < chase_code::kNow || q[0] > chase_code::kLeave || q[1] < 0 || q[1] > w.party_max || q[2] != 0 ||
            q[3] != 0 || (q[0] != chase_code::kGather && q[1] != 0) || (q[0] == chase_code::kGather && q[1] == 1)) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        Chase next = *chase;
        next.mode = static_cast<std::uint8_t>(q[0]);
        next.gather = static_cast<std::uint8_t>(q[1]);
        next.ordered = true;
        pick_party(world, next);
        if (q[0] != chase_code::kLeave && (!next.can || next.members.size() < 2)) {
            return OrderResult::rejected(order_reason::kNotPossible);  // fewer than two can go
        }
        if (next.mode == chase_code::kLeave) next.members.clear();
        *chase = std::move(next);
        refresh_night(world, chase->theft_day);  // P1533: the other party of the night, without those who now go here
        return OrderResult::applied();
    }
    const bool drop_answer = q[0] == chase_code::kLetRun || q[0] == chase_code::kGoAfter;  // 0085 (P1410)
    if (((q[0] < chase_code::kFight || q[0] > chase_code::kLetGo) && !drop_answer) || q[1] != 0 || q[2] != 0 || q[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    if (drop_answer) {
        chase->dropped = static_cast<std::uint8_t>(q[0]);
        return OrderResult::applied();
    }
    // 0085 (P1413): «hablar» is taken even if they turn out to be from far
    // away (the castro may not know who it was): then the leader decides.
    chase->encounter = static_cast<std::uint8_t>(q[0]);
    return OrderResult::applied();
}

// ------------------------------------------------------------------ the chase

void ConflictSystem::credit_heads(Conflict& c, PersonId house, const std::array<std::int32_t, food_code::kSpecies>& heads) {
    for (std::size_t k = 0; k < heads.size(); ++k) {
        c.chased[k] += heads[k];
        c.returned[k] += heads[k];
        std::int32_t left = heads[k];
        for (ConflictClaim& claim : c.claims) {
            if (claim.house != house) continue;
            const std::int32_t n = std::min(left, claim.heads[k]);
            claim.heads[k] -= n;
            left -= n;
        }
        for (ConflictClaim& claim : c.claims) {  // joined thefts of other houses: the rest
            const std::int32_t n = std::min(left, claim.heads[k]);
            claim.heads[k] -= n;
            left -= n;
        }
    }
}

void ConflictSystem::return_heads(World& world, Conflict* c, PersonId house, std::uint8_t neighbour,
                                  const std::array<std::int32_t, food_code::kSpecies>& heads) {
    if (total(heads) <= 0) return;
    const PersonId to = current_house(world, house);
    if (to != kNobody) {
        Transfer t;
        t.house = to;
        t.heads = heads;
        transfers_.push_back(t);
    }
    if (c != nullptr) credit_heads(*c, house, heads);
    world.record_event(event_kind::kCompensationPaid, house, neighbour,
                       conflict_value::pack_heads(heads, conflict_value::kReturned, 0, c != nullptr ? c->id : 0));
}

void ConflictSystem::resolve_chases(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (Chase& chase : chases_) {
        if (chase.theft_day == today - 1) resolve(world, chase);
    }
    std::erase_if(chases_, [today](const Chase& c) { return c.theft_day < today; });
    std::erase_if(asks_, [today](const PartyAsk& a) { return a.theft_day < today; });
    std::erase_if(open_, [this](std::uint32_t id) { return !conflicts_[id - 1].open(); });
}

void ConflictSystem::resolve(World& world, Chase& chase) {
    using namespace chase_code;
    const std::int64_t today = world.days_elapsed();
    const WarParams& w = neighbours_->war().params;
    const Neighbour& n = neighbours_->neighbours().neighbours[chase.neighbour];
    // The theft's conflict, opened this morning (or the one it joined).
    Conflict* c = nullptr;
    for (auto it = conflicts_.rbegin(); it != conflicts_.rend() && it->opened >= today - 1; ++it) {
        if (it->origin == chase.origin && it->open()) c = &*it;
    }
    if (c == nullptr) {
        // Joined (P714): the oldest open one takes the heads, as open_conflict.
        for (const std::uint32_t id : open_) {
            Conflict& k = conflicts_[id - 1];
            if (k.open() && k.cause == conflict_code::kCauseTheft && k.house != kNobody && k.neighbour == chase.neighbour &&
                std::any_of(k.claims.begin(), k.claims.end(), [&](const ConflictClaim& cl) { return cl.house == chase.house; })) {
                c = &k;
                break;
            }
        }
    }
    // P1411: what stayed in the enclosure last night is home already (the
    // night's transfer); the claim of the theft's event only counts it now.
    if (c != nullptr && chase.origin >= 0 && static_cast<std::size_t>(chase.origin) < world.events().size()) {
        const Event& theft = world.events().events()[static_cast<std::size_t>(chase.origin)];
        const TheftValue tv = TheftValue::unpack(theft.value);
        std::array<std::int32_t, food_code::kSpecies> stayed{};
        stayed[food_code::kCattle] = std::max(0, tv.cattle - chase.heads[food_code::kCattle]);
        stayed[food_code::kSheep] = std::max(0, tv.sheep - chase.heads[food_code::kSheep]);
        stayed[food_code::kGoat] = std::max(0, tv.goats - chase.heads[food_code::kGoat]);
        // Never more than the claim still holds (a theft joined elsewhere, P714).
        for (std::size_t k = 0; k < stayed.size(); ++k) {
            std::int32_t held = 0;
            for (const ConflictClaim& claim : c->claims) held += claim.heads[k];
            stayed[k] = std::min(stayed[k], held);
        }
        if (total(stayed) > 0) credit_heads(*c, chase.house, stayed);
        if (const Event* pen = pen_event(world, chase); pen != nullptr && chase_code::pen_outcome_of(pen->value) == chase_code::kPenFight) {
            // Their wounded in the dark are owed a revenge (P715), as in a chase.
            const std::size_t at = static_cast<std::size_t>(pen - world.events().events().data());
            const std::span<const Event> log = world.events().events();
            for (std::size_t i = at + 1; i < log.size() && log[i].day == pen->day; ++i) {
                if (log[i].kind != event_kind::kClash || log[i].object != chase.neighbour) continue;
                if (chase_code::clash_theirs_of(log[i].value) > 0) {
                    Conflict r;
                    r.cause = conflict_code::kCauseRevenge;
                    r.scale = c->scale;
                    r.weight = std::max<std::uint8_t>(3, c->weight);
                    r.witnesses = true;
                    r.origin = static_cast<std::int64_t>(i);
                    r.parent = c->id;
                    r.chain = static_cast<std::uint8_t>(std::min(255, c->chain + 1));
                    r.root = c->root;
                    r.house = c->claims.empty() ? c->house : c->claims.front().house;
                    r.neighbour = c->neighbour;
                    r.ours_complain = false;
                    spawn_.push_back(std::move(r));
                }
                break;
            }
        }
        if (c->open() && total(c->stolen()) == total(c->chased)) close(world, *c, conflict_code::kRecovered);
    }
    if (total(chase.heads) <= 0) return;  // nothing left the enclosure
    if (c != nullptr && !c->open()) c = nullptr;
    const std::uint32_t cid = c != nullptr ? c->id : 0;
    // Who still goes (someone may have died this morning).
    std::vector<PersonId> party;
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : chase.members) {
        if (id >= 1 && id <= all.size() && !all[id - 1].is_dead()) party.push_back(id);
    }
    const bool out = chase.mode != kLeave && party.size() >= 2;
    if (chase.heard && chase.mode != kLeave && chase.members.size() >= 2) {
        // The end of «En peligro» (P769): the party is back.
        world.record_event(event_kind::kStanceChange, settlement_, neighbours_->stance(),
                           stance_reason::value(war_code::kDanger, stance_reason::kEnd));
    }
    if (!out) {
        world.record_event(event_kind::kChase, kNobody, chase.neighbour,
                           chase_value(kLeave, chase.delay, 0, false, chase.heard, chase.ordered, kUnsaid, cid));
        return;
    }
    Rng rng = world.stream(stream_key(kPurposeChase, static_cast<std::uint64_t>(chase.origin), static_cast<std::uint64_t>(today)));
    const bool caught = rng.chance(reach_of(chase));
    std::uint8_t encounter = kUnsaid;
    if (!caught) {
        world.record_event(event_kind::kChase, chase.leader, chase.neighbour,
                           chase_value(chase.mode, chase.delay, static_cast<std::uint8_t>(party.size()), false, chase.heard,
                                       chase.ordered, kUnsaid, cid));
        return;
    }
    // P766: the strength of each side.
    const std::size_t slot = chase.delay >= 2 ? agenda_code::kAfternoon : agenda_code::kMorning;
    Fixed ours;
    for (const PersonId id : party) {
        Fixed f = hunting_strength(id);
        if (needs_ != nullptr) f = f * needs_->work_factor_today(world, id, slot);
        ours += f;
    }
    if (chase.delay == 0) ours = ours * w.surprise;
    Fixed theirs;
    const std::int32_t divisor = std::max(1, w.hunting_divisor);
    for (std::int32_t i = 0; i < chase.thieves; ++i) {
        const std::int64_t level = rng.uniform_int(w.neighbour_hunting_min, w.neighbour_hunting_max);
        theirs += Fixed::one() + Fixed::from_raw(Fixed::from_int(static_cast<std::int32_t>(level)).raw() / divisor);
    }
    // 0085 (P1410): the thieves choose first. They know each other: they
    // talk; else they drop the cattle and run, or they stand.
    const NeighbourParams& np = neighbours_->neighbours().params;
    const bool near = n.scale == conflict_scale::kB;
    std::uint8_t choice = kTheyStand;
    const Fixed drop = drop_chance(chase, ours, theirs);
    if (near && neighbours_->state(chase.neighbour).kinship >= np.kinship_high) {
        choice = kTheyRecognise;
    } else if (rng.chance(drop)) {
        choice = kTheyDrop;
    }
    const std::int32_t permille = static_cast<std::int32_t>((drop * Fixed::from_int(1000)).round_int());
    const std::array<std::int32_t, food_code::kSpecies> heads = chase.heads;
    if (choice == kTheyDrop) {
        // «Dejarlos ir» (by default) or «ir tras ellos»: the cattle come back either way.
        const std::uint8_t answer = chase.dropped == kGoAfter ? kGoAfter : kLetRun;
        world.record_event(event_kind::kChase, chase.leader, chase.neighbour,
                           chase_value(chase.mode, chase.delay, static_cast<std::uint8_t>(party.size()), true, chase.heard,
                                       chase.ordered, answer, cid));
        return_heads(world, c, chase.house, chase.neighbour, heads);
        std::uint8_t after = kAfterNone;
        if (answer == kGoAfter) {
            // P1430: without the cattle they run faster; first they must be reached.
            if (rng.chance(w.after_reach)) {
                std::int32_t back = 0;
                after = clash(world, chase, c, ours, theirs, party, rng, back, true, w.after_morale) == kTheirsYield ? kAfterCaught : kAfterAway;
            } else {
                after = kAfterNotReached;
            }
        }
        world.record_event(event_kind::kThievesChoice, chase.leader, chase.neighbour,
                           choice_value(choice, answer, after, permille, cid));
        chase_knows(world, chase, after == kAfterCaught);  // 0085: caught running, they know who it was
        if (cid != 0) {
            Conflict& k = conflicts_[cid - 1];
            if (k.open() && total(k.stolen()) == total(k.chased)) close(world, k, conflict_code::kRecovered);
            const std::int32_t extra = w.after_distrust - data_.outcomes[conflict_code::kRecovered].distrust;
            if (after == kAfterCaught && extra > 0) {
                const ConflictParams& p = data_.params;
                add_grudge(conflict_value::kNoNeighbour, chase.neighbour, extra, today,
                           static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)), cid);
                recompute_distrust(today);
            }
        }
        return;
    }
    // They stand (or know each other): what to do, as ordered (if it can be)
    // or as the leader decides (P765).
    const std::uint8_t character = character_of(assembly_, world, chase.leader);
    encounter = choice == kTheyRecognise ? kTalk : chase.encounter;
    if (encounter == kTalk && !near) encounter = kUnsaid;
    if (encounter == kScare && ours < theirs * w.scare_ratio) encounter = kUnsaid;
    if (encounter == kUnsaid) {
        if (ours >= theirs * w.scare_ratio) {
            encounter = kScare;
        } else if (near && character == 2) {
            encounter = kTalk;
        } else if (character == 1) {
            encounter = kFight;
        } else if (character == 2) {
            encounter = kLetGo;
        } else {
            encounter = ours >= theirs * w.fight_minimum ? kFight : kLetGo;
        }
    }
    world.record_event(event_kind::kChase, chase.leader, chase.neighbour,
                       chase_value(chase.mode, chase.delay, static_cast<std::uint8_t>(party.size()), true, chase.heard,
                                   chase.ordered, encounter, cid));
    world.record_event(event_kind::kThievesChoice, chase.leader, chase.neighbour,
                       choice_value(choice, encounter, kAfterNone, permille, cid));
    chase_knows(world, chase, true);  // 0085: they stood (or knew each other): faces seen
    if (encounter == kScare && rng.chance(w.scare_flee)) {
        return_heads(world, c, chase.house, chase.neighbour, heads);
        if (c != nullptr && total(c->stolen()) == total(c->chased)) close(world, *c, conflict_code::kRecovered);
        return;
    }
    if (encounter == kTalk) {
        std::array<std::int32_t, food_code::kSpecies> back{};
        for (std::size_t k = 0; k < back.size(); ++k) {
            const Fixed share = Fixed::from_int(heads[k]) * w.talk_returned;
            back[k] = static_cast<std::int32_t>(
                std::min<std::int64_t>(heads[k], (share.raw() + Fixed::one().raw() - 1) >> Fixed::kFracBits));
        }
        return_heads(world, c, chase.house, chase.neighbour, back);
        if (c != nullptr) {
            if (total(heads) == 1) {
                close(world, *c, conflict_code::kAgreement);
            } else {
                c->talked = true;
                if (total(c->stolen()) == total(c->chased)) close(world, *c, conflict_code::kRecovered);
            }
        }
        return;
    }
    if (encounter == kLetGo) return;
    std::int32_t back = 0;
    (void)clash(world, chase, c, ours, theirs, party, rng, back, false, Fixed::one());
}

// ------------------------------------------------------------------ the enclosure

// P1411 (conflictos.md §17.3.1, Iria §17.12): who comes when the thieves are
// heard at the enclosure. It is the defence of their own house, not a party:
// the people of the house robbed and of its kin houses (the barrio of a
// family; the core has no house positions), men and women of
// cercado_edad_min-cercado_edad_max, and the lookout of the night. Nobody in
// bed, wounded, or with a baby at the breast (she stays with it, as P505).
std::vector<PersonId> ConflictSystem::pen_defenders(const World& world, const Chase& chase, PersonId watcher) const {
    std::vector<PersonId> out;
    if (agenda_ == nullptr) return out;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const WarParams& w = neighbours_->war().params;
    const AgendaParams& ap = agenda_->data().params;
    const PersonId robbed = agenda_->household_of(current_house(world, chase.house));
    if (robbed == kNobody) return out;
    std::vector<PersonId> robbed_members;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == settlement_ && agenda_->household_of(id) == robbed) robbed_members.push_back(id);
    }
    const PersonId robbed_head = assembly_ != nullptr ? assembly_->head_of(world, robbed_members, today) : kNobody;
    // The kin houses: one pass over the castro's houses (a few).
    std::vector<std::pair<PersonId, std::vector<PersonId>>> houses;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_) continue;
        const PersonId h = agenda_->household_of(id);
        if (h == kNobody) continue;
        auto it = std::find_if(houses.begin(), houses.end(), [h](const auto& e) { return e.first == h; });
        if (it == houses.end()) {
            houses.emplace_back(h, std::vector<PersonId>{});
            it = houses.end() - 1;
        }
        it->second.push_back(id);
    }
    std::vector<PersonId> nursing;  // mothers of a baby at the breast
    for (const auto& [h, members] : houses) {
        for (const PersonId m : members) {
            const Person& q = all[m - 1];
            if (q.mother != kNobody && today - q.birth_day < ap.nursing_days) nursing.push_back(q.mother);
        }
    }
    const auto can = [&](PersonId id) {
        const Person& p = all[id - 1];
        const std::int64_t age = People::age_years(p, today);
        if (age < w.pen_age_min || age > w.pen_age_max || wounded(id)) return false;
        if (needs_ != nullptr && needs_->bedridden(id)) return false;
        return std::find(nursing.begin(), nursing.end(), id) == nursing.end();
    };
    for (const auto& [h, members] : houses) {
        bool comes = h == robbed;
        if (!comes && robbed_head != kNobody && assembly_ != nullptr) {
            const PersonId head = assembly_->head_of(world, members, today);
            comes = head != kNobody && assembly_->related_houses(world, robbed_head, head);
        }
        if (!comes) continue;
        for (const PersonId id : members) {
            if (can(id)) out.push_back(id);
        }
    }
    if (watcher != kNobody && watcher <= all.size() && !all[watcher - 1].is_dead() &&
        std::find(out.begin(), out.end(), watcher) == out.end() && !wounded(watcher)) {
        out.push_back(watcher);
    }
    std::sort(out.begin(), out.end());
    return out;
}

void ConflictSystem::pen(World& world, Chase& chase) {
    const std::int64_t today = world.days_elapsed();
    const WarParams& w = neighbours_->war().params;
    Rng rng = world.stream(stream_key(kPurposePen, static_cast<std::uint64_t>(chase.origin), static_cast<std::uint64_t>(today)));
    const PersonId watcher = lookout() && agenda_ != nullptr ? agenda_->watcher() : kNobody;
    // P1438: the forced theft of the test view goes to the enclosure without the draw.
    const bool forced = neighbours_->forced_pen(chase.house, today);
    if (!forced && !rng.chance(watcher != kNobody ? w.pen_lookout : w.pen_no_lookout)) return;
    const std::vector<PersonId> defenders = pen_defenders(world, chase, watcher);
    Fixed ours;
    for (const PersonId id : defenders) ours += hunting_strength(id);
    Fixed theirs;
    const std::int32_t divisor = std::max(1, w.hunting_divisor);
    for (std::int32_t i = 0; i < chase.thieves; ++i) {
        const std::int64_t level = rng.uniform_int(w.neighbour_hunting_min, w.neighbour_hunting_max);
        theirs += Fixed::one() + Fixed::from_raw(Fixed::from_int(static_cast<std::int32_t>(level)).raw() / divisor);
    }
    // Half-way out of the enclosure: they run (with nothing or with half) or
    // there is one round in the dark. More of them, more fight; many of us, less.
    Fixed fight = std::max(Fixed::zero(), Fixed::one() - w.pen_flee_all - w.pen_flee_part);
    if (theirs > Fixed::zero() && theirs >= ours * w.pen_fight_strength) {
        fight = fight * w.pen_fight_more;
    } else if (ours > Fixed::zero() && ours >= theirs * w.pen_fight_strength) {
        fight = fight * w.pen_fight_many;
    }
    if (defenders.empty()) fight = Fixed::zero();
    fight = std::clamp(fight, Fixed::zero(), Fixed::one());
    const std::array<std::int32_t, food_code::kSpecies> before = chase.heads;
    std::array<std::int32_t, food_code::kSpecies> carried{};
    if (rng.chance(fight)) {
        world.record_event(event_kind::kPenTheft, chase.house, chase.neighbour,
                           chase_code::pen_value(chase_code::kPenFight, watcher != kNobody, static_cast<std::int32_t>(defenders.size()), before));
        // One round, nobody surprised (the clash of §16.1.7); who gives way
        // goes. If it is them, the cattle stay (the clash brings them back).
        Chase dark = chase;
        dark.leader = defenders.front();
        dark.delay = 0;  // caught in the act: «robaban» if one of them dies
        dark.mode = chase_code::kLeave;  // not a chase: herida_ya (P1457) does not apply
        std::int32_t back = 0;
        const std::uint8_t yielded = clash(world, dark, nullptr, ours, theirs, defenders, rng, back, false, w.pen_morale, 1);
        if (yielded != chase_code::kTheirsYield) carried = before;
    } else {
        const Fixed rest = w.pen_flee_all + w.pen_flee_part;
        const bool part = rest > Fixed::zero() && !rng.chance(w.pen_flee_all / rest);
        if (part) {
            for (std::size_t k = 0; k < carried.size(); ++k) carried[k] = before[k] / 2;  // half, rounded down
        }
        const bool any = total(carried) > 0;
        world.record_event(event_kind::kPenTheft, chase.house, chase.neighbour,
                           chase_code::pen_value(any ? chase_code::kPenPart : chase_code::kPenFled, watcher != kNobody,
                                                 static_cast<std::int32_t>(defenders.size()), carried));
        std::array<std::int32_t, food_code::kSpecies> stayed{};
        for (std::size_t k = 0; k < stayed.size(); ++k) stayed[k] = before[k] - carried[k];
        return_heads(world, nullptr, chase.house, chase.neighbour, stayed);
    }
    chase.heads = carried;
}

const Event* ConflictSystem::pen_event(const World& world, const Chase& chase) const {
    for (const Event& e : world.events().between(chase.theft_day, chase.theft_day)) {
        if (e.kind == event_kind::kPenTheft && e.subject == chase.house && e.object == chase.neighbour) return &e;
    }
    return nullptr;
}

// P1410: the chance the thieves caught drop the cattle and run (one
// definition for the chase and the stop's words).
Fixed ConflictSystem::drop_chance(const Chase& chase, Fixed ours, Fixed theirs) const {
    const WarParams& w = neighbours_->war().params;
    Fixed p = w.drop_base;
    if (theirs > Fixed::zero() && theirs >= ours * w.stand_strength) p = p * w.stand_mult;
    const std::int32_t small = chase.heads[food_code::kSheep] + chase.heads[food_code::kGoat] + chase.heads[food_code::kPig];
    const std::int64_t value = std::int64_t{chase.heads[food_code::kCattle]} * w.drop_small_per_cow + small;
    if (value >= std::int64_t{w.drop_many_cattle} * w.drop_small_per_cow) p = p * w.drop_many;
    if (neighbours_->state(chase.neighbour).fame < w.drop_fame_max) p = p * w.drop_fame;
    return std::clamp(p, Fixed::zero(), Fixed::one());
}

// P766: the clash in rounds; returns who gave way.
std::uint8_t ConflictSystem::clash(World& world, Chase& chase, Conflict* c, Fixed ours, Fixed theirs,
                                   const std::vector<PersonId>& fighters, Rng& rng, std::int32_t& back, bool after,
                                   Fixed their_morale, std::int32_t rounds_cap) {
    using namespace chase_code;
    const WarParams& w = neighbours_->war().params;
    const std::int32_t n_ours = static_cast<std::int32_t>(fighters.size());
    const std::int32_t n_theirs = chase.thieves;
    Fixed morale_ours = Fixed::one();
    // 0085 (P1410): going after them, one round with them running, the cattle
    // left (ir_tras_animo); in the enclosure, cercado_animo (P1435).
    Fixed morale_theirs = their_morale;
    std::vector<bool> hit(fighters.size(), false);
    std::int32_t hit_ours = 0;
    std::int32_t hit_theirs = 0;
    const Fixed ratio_theirs = ours > Fixed::zero() ? theirs / ours : Fixed::from_int(10);  // against us
    const Fixed ratio_ours = theirs > Fixed::zero() ? ours / theirs : Fixed::from_int(10);  // against them
    // P1457: going «ya» (few, at night, out of breath) we are hurt more.
    const Fixed hasty = chase.mode == kNow ? w.wound_hasty : Fixed::one();
    const Fixed p_ours = std::min(Fixed::one(), w.wound_round * hasty * std::min(w.wound_round_cap, ratio_theirs));
    const Fixed p_theirs = w.wound_round * std::min(w.wound_round_cap, ratio_ours);
    const auto noise = [&]() {
        return Fixed::one() - w.morale_noise + rng.uniform_fixed() * (w.morale_noise + w.morale_noise);
    };
    std::uint8_t yielded = 0;
    std::int32_t rounds = 0;
    const auto gives_way = [&](Fixed morale, std::int32_t hurt, std::int32_t people) {
        return morale <= w.flee_morale || Fixed::from_int(hurt) >= w.flee_wounded * Fixed::from_int(people);
    };
    const std::int32_t rounds_max = after ? 1 : rounds_cap > 0 ? std::min(rounds_cap, std::max(1, w.rounds_max)) : std::max(1, w.rounds_max);
    for (std::int32_t r = 1; r <= rounds_max; ++r) {
        rounds = r;
        morale_ours -= w.morale_round * ratio_theirs * noise();
        morale_theirs -= w.morale_round * ratio_ours * noise();
        for (std::size_t i = 0; i < fighters.size(); ++i) {
            if (!hit[i] && rng.chance(p_ours)) {
                hit[i] = true;
                ++hit_ours;
            }
        }
        for (std::int32_t i = hit_theirs; i < n_theirs; ++i) {
            if (rng.chance(p_theirs)) ++hit_theirs;
        }
        const bool o = gives_way(morale_ours, hit_ours, n_ours);
        const bool t = gives_way(morale_theirs, hit_theirs, n_theirs);
        if (o || t) {
            yielded = o && t ? (morale_ours < morale_theirs ? kOursYield : kTheirsYield) : o ? kOursYield : kTheirsYield;
            break;
        }
    }
    if (yielded == 0) yielded = morale_ours < morale_theirs ? kOursYield : kTheirsYield;
    back = yielded == kTheirsYield && !after ? total(chase.heads) : 0;
    const std::size_t clash_event = world.events().size();
    const auto tenths = [](Fixed f) { return static_cast<std::int32_t>((f * Fixed::from_int(10)).round_int()); };
    world.record_event(event_kind::kClash, chase.leader, chase.neighbour,
                       clash_value(rounds, yielded, hit_ours, hit_theirs, back, tenths(ours), tenths(theirs)));
    const std::uint32_t cid = c != nullptr ? c->id : 0;
    const std::uint8_t scale = neighbours_->neighbours().neighbours[chase.neighbour].scale;
    for (std::size_t i = 0; i < fighters.size(); ++i) {
        if (hit[i]) wound_person(world, fighters[i], scale, chase.neighbour, kNobody, cid, rng);
    }
    // P1412: going to their castro, their dead defended their own (no «robaban»).
    const std::uint8_t thieves_flag = raid_clash_ ? 0 : chase.delay == 0 ? 1 : 2;
    for (std::int32_t i = 0; i < hit_theirs; ++i) {
        wound_theirs(world, scale, chase.neighbour, chase.house, cid, thieves_flag, static_cast<std::int64_t>(clash_event), rng);
    }
    if (c == nullptr) {
        if (yielded == kTheirsYield && !after) return_heads(world, nullptr, chase.house, chase.neighbour, chase.heads);
        return yielded;
    }
    const std::uint32_t id = c->id;
    if (hit_theirs > 0) {
        // P715: their wounded are owed a revenge, max(3, the theft's weight).
        Conflict r;
        r.cause = conflict_code::kCauseRevenge;
        r.scale = c->scale;
        r.weight = std::max<std::uint8_t>(3, c->weight);
        r.witnesses = true;
        r.origin = static_cast<std::int64_t>(clash_event);
        r.parent = c->id;
        r.chain = static_cast<std::uint8_t>(std::min(255, c->chain + 1));
        r.root = c->root;
        r.house = c->claims.empty() ? c->house : c->claims.front().house;
        r.neighbour = c->neighbour;
        r.ours_complain = false;
        spawn_.push_back(std::move(r));
    }
    if (after) return yielded;  // the cattle are back already; losing it is nothing more
    if (yielded == kTheirsYield) {
        return_heads(world, &conflicts_[id - 1], chase.house, chase.neighbour, chase.heads);
        Conflict& k = conflicts_[id - 1];
        if (k.open() && total(k.stolen()) == total(k.chased)) {
            after_clash_ = true;
            close(world, k, conflict_code::kRecovered);
            after_clash_ = false;
        }
    } else {
        // Lost: the distrust of a fight; the conflict follows M1-M3.
        const ConflictParams& p = data_.params;
        add_grudge(conflict_value::kNoNeighbour, chase.neighbour, data_.outcomes[conflict_code::kFight].distrust,
                   world.days_elapsed(), static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)),
                   id);
        recompute_distrust(world.days_elapsed());
    }
    return yielded;
}

// ------------------------------------------------------------------ wounds

void ConflictSystem::wound_person(World& world, PersonId id, std::uint8_t scale, std::uint8_t neighbour, PersonId other,
                                  std::uint32_t conflict, Rng& rng) {
    const WarData& war = neighbours_->war();
    const WarParams& w = war.params;
    const Violence& v = data_.violence[std::min<std::uint8_t>(scale, conflict_scale::kC)];
    const std::int64_t today = world.days_elapsed();
    const Fixed r = rng.uniform_fixed();
    WoundOut out;
    out.person = id;
    out.conflict = conflict;
    bool mortal = false;
    if (r < v.blow) {
        out.type = war_code::kBlow;
    } else if (r < v.blow + v.cut) {
        out.type = war_code::kCut;
    } else if (r < v.blow + v.cut + v.stab) {
        out.type = war_code::kStab;
    } else {
        mortal = true;
        out.type = scale == conflict_scale::kA ? war_code::kCut : war_code::kStab;
    }
    bool on_way = false;
    if (mortal) {
        on_way = rng.chance(w.death_on_way);
        out.die_day = today + (on_way ? 1 : rng.uniform_int(w.death_days_min, w.death_days_max));
        out.days = static_cast<std::int32_t>(out.die_day - today);
        out.bed_days = out.days;
    } else {
        const Wound& kind = war.wounds[out.type];
        out.days = static_cast<std::int32_t>(rng.uniform_int(kind.days_min, kind.days_max));
        Fixed chance = kind.infection;
        if (chance > Fixed::zero() && healer_in_castro(world)) chance = chance * w.infection_heal_mult;
        out.infected = chance > Fixed::zero() && rng.chance(chance);
        if (out.infected) out.days = static_cast<std::int32_t>((Fixed::from_int(out.days) * kind.infection_days).floor_int());
        out.bed_days = kind.bed ? out.days : out.infected ? std::min(out.days, kind.infection_bed_days) : 0;
    }
    world.record_event(event_kind::kWound, id, neighbour != conflict_value::kNoNeighbour ? neighbour : other,
                       chase_code::wound_value(out.type, mortal ? chase_code::kPhaseMortal : chase_code::kPhaseWound, conflict,
                                               on_way));
    if (mortal && mortal_.size() < kMaxMortal) {
        MortalWound m;
        m.person = id;
        m.neighbour = neighbour;
        m.other = other;
        m.die_day = out.die_day;
        m.conflict = conflict;
        mortal_.push_back(m);
    }
    wounds_.push_back(out);
}

void ConflictSystem::wound_theirs(World& world, std::uint8_t scale, std::uint8_t neighbour, PersonId house,
                                  std::uint32_t conflict, std::uint8_t thieves, std::int64_t origin, Rng& rng) {
    const Violence& v = data_.violence[std::min<std::uint8_t>(scale, conflict_scale::kC)];
    const Fixed r = rng.uniform_fixed();
    const bool mortal = r >= v.blow + v.cut + v.stab;
    const std::uint8_t type = r < v.blow ? war_code::kBlow : r < v.blow + v.cut ? war_code::kCut : war_code::kStab;
    world.record_event(event_kind::kWound, 0, neighbour,
                       chase_code::wound_value(type, mortal ? chase_code::kPhaseMortal : chase_code::kPhaseWound, conflict));
    if (!mortal || neighbour >= neighbour_code::kCount) return;
    ++neighbour_deaths_[neighbour];
    // P771, P784: they claim the life of one of theirs from the house.
    Conflict c;
    c.cause = conflict_code::kCauseRevenge;
    c.scale = neighbours_->neighbours().neighbours[neighbour].scale;
    c.weight = conflict_code::kWeights;
    c.house = house;
    c.neighbour = neighbour;
    c.ours_complain = false;
    c.witnesses = true;
    c.origin = origin;
    c.thieves = thieves;
    c.life = true;
    if (const Conflict* parent = get(conflict); parent != nullptr) {
        c.parent = parent->id;
        c.root = parent->root;
        c.chain = static_cast<std::uint8_t>(std::min(255, parent->chain + 1));
    }
    open_life(world, std::move(c));
}

// The fights of M3 (A, B and C) bring wounds (§16.1.8): heridos_min-max of
// the scale, each of one side at 50 %.
void ConflictSystem::fight_wounds(World& world, Conflict& c, Rng& outer) {
    (void)outer;
    if (!defence_on() || c.house == kNobody) return;
    const std::int64_t today = world.days_elapsed();
    Rng rng = world.stream(stream_key(kPurposeFight, c.id, static_cast<std::uint64_t>(today)));
    const Violence& v = data_.violence[std::min<std::uint8_t>(c.scale, conflict_scale::kC)];
    const std::int32_t count = static_cast<std::int32_t>(rng.uniform_int(v.wounded_min, std::max(v.wounded_min, v.wounded_max)));
    const std::span<const Person> all = world.people().all();
    const std::uint32_t id = c.id;
    const std::uint8_t scale = c.scale;
    const std::uint8_t neighbour = c.neighbour;
    if (c.inside()) {
        // One side or the other; a person of 16-60 of the house, the men of
        // 16-45 x4; in insults, first the two of the feast.
        const PersonId house_a = c.house;
        const PersonId house_b = c.accused;
        const PersonId first_a = c.whom;
        const PersonId first_b = c.who;
        std::vector<PersonId> used;
        assert(neighbours_ != nullptr);
        const Role& party = neighbours_->war().roles[war_code::kRoleParty];  // los que salen
        for (std::int32_t i = 0; i < count; ++i) {
            const bool side_a = rng.chance(Fixed::from_raw(Fixed::one().raw() / 2));
            const PersonId house = side_a ? house_a : house_b;
            const PersonId other = side_a ? house_b : house_a;
            PersonId who = kNobody;
            const PersonId first = side_a ? first_a : first_b;
            if (first != kNobody && first <= all.size() && !all[first - 1].is_dead() &&
                std::find(used.begin(), used.end(), first) == used.end()) {
                who = first;
            } else {
                std::vector<PersonId> pool;
                std::vector<std::int64_t> weights;
                std::int64_t sum = 0;
                for (const PersonId q : members_of(world, house)) {
                    const Person& p = all[q - 1];
                    const std::int64_t age = People::age_years(p, today);
                    if (age < party.age_min || age > kFighterMax || std::find(used.begin(), used.end(), q) != used.end()) continue;
                    const std::int64_t wgt = p.sex == Sex::Male && (party.age_max == 0 || age <= party.age_max) ? 4 : 1;
                    pool.push_back(q);
                    weights.push_back(wgt);
                    sum += wgt;
                }
                if (sum <= 0) continue;
                std::int64_t pick = rng.uniform_int(0, sum - 1);
                for (std::size_t k = 0; k < pool.size(); ++k) {
                    if (pick < weights[k]) {
                        who = pool[k];
                        break;
                    }
                    pick -= weights[k];
                }
            }
            if (who == kNobody) continue;
            used.push_back(who);
            wound_person(world, who, scale, conflict_value::kNoNeighbour, current_house(world, other), id, rng);
        }
        return;
    }
    // With a neighbour: ours from the house and its kin houses, as the party.
    Chase like;
    like.house = c.house;
    like.neighbour = c.neighbour;
    like.ordered = true;
    like.mode = chase_code::kGather;
    like.gather = static_cast<std::uint8_t>(std::max(2, neighbours_->war().params.party_max));
    like.theft_day = today;
    pick_one(world, like);
    std::vector<PersonId> used;
    for (std::int32_t i = 0; i < count; ++i) {
        if (rng.chance(Fixed::from_raw(Fixed::one().raw() / 2))) {
            PersonId who = kNobody;
            for (const PersonId q : like.members) {
                if (std::find(used.begin(), used.end(), q) == used.end()) {
                    who = q;
                    break;
                }
            }
            if (who == kNobody) continue;
            used.push_back(who);
            wound_person(world, who, scale, neighbour, kNobody, id, rng);
        } else {
            wound_theirs(world, scale, neighbour, c.house, id, 0, static_cast<std::int64_t>(world.events().size()), rng);
        }
    }
}

// ------------------------------------------------------------------ accounts of a life

void ConflictSystem::open_life(World& world, Conflict c) {
    (void)world;
    life_spawn_.push_back(std::move(c));
}

void ConflictSystem::flush_life(World& world) {
    std::vector<Conflict> pending = std::move(life_spawn_);
    life_spawn_.clear();
    for (Conflict& c : pending) {
        // Already one open between them: it goes up to weight 4 (P771).
        bool joined = false;
        for (const std::uint32_t id : open_) {
            Conflict& old = conflicts_[id - 1];
            if (!old.open() || old.inside() != c.inside()) continue;
            const bool same = c.inside() ? ((old.house == c.house && old.accused == c.accused) ||
                                            (old.house == c.accused && old.accused == c.house))
                                         : old.house != kNobody && old.neighbour == c.neighbour;
            if (!same) continue;
            old.weight = conflict_code::kWeights;
            old.life = true;
            old.thieves = std::max(old.thieves, c.thieves);
            joined = true;
            break;
        }
        if (!joined) {
            // A conflict of a life always opens (the cap of P714 counts the others).
            const std::uint32_t id = open_conflict(world, std::move(c));
            (void)id;
        }
    }
}

void ConflictSystem::read_deaths(World& world) {
    const std::int64_t today = world.days_elapsed();
    if (mortal_.empty()) return;
    const std::span<const Event> all = world.events().events();
    const std::span<const Event> day = world.events().between(today, today);
    const std::size_t base = day.empty() ? 0 : static_cast<std::size_t>(day.data() - all.data());
    std::vector<std::pair<std::size_t, PersonId>> dead;
    for (std::size_t i = 0; i < day.size(); ++i) {
        if (day[i].kind == event_kind::kDeath && static_cast<std::int64_t>(day[i].value) == death_cause::kViolence) {
            dead.emplace_back(base + i, day[i].subject);
        }
    }
    for (const auto& [index, person] : dead) {
        auto it = std::find_if(mortal_.begin(), mortal_.end(), [person](const MortalWound& m) { return m.person == person; });
        if (it == mortal_.end()) continue;
        const MortalWound m = *it;
        mortal_.erase(it);
        Conflict c;
        c.cause = conflict_code::kCauseRevenge;
        c.weight = conflict_code::kWeights;
        c.witnesses = true;
        c.origin = static_cast<std::int64_t>(index);
        c.life = true;
        // P1601: the house he lived in (as the mourning), today's head of it.
        const PersonId lived = agenda_ != nullptr ? agenda_->house_at_death(person) : kNobody;
        const PersonId house = current_house(world, lived != kNobody ? lived : person);
        if (house == kNobody) continue;
        if (m.neighbour == conflict_value::kNoNeighbour) {
            const PersonId other = current_house(world, m.other);
            if (other == kNobody || other == house) continue;
            c.scale = conflict_scale::kA;
            c.house = house;
            c.accused = other;
            c.neighbour = 0;
        } else {
            c.scale = neighbours_->neighbours().neighbours[m.neighbour].scale;
            c.house = house;
            c.neighbour = m.neighbour;
            c.ours_complain = true;
        }
        if (const Conflict* parent = get(m.conflict); parent != nullptr) {
            c.parent = parent->id;
            c.root = parent->root;
            c.chain = static_cast<std::uint8_t>(std::min(255, parent->chain + 1));
        }
        open_life(world, std::move(c));
    }
    std::erase_if(mortal_, [today](const MortalWound& m) { return m.die_day < today; });
}

// P771: the compensation of a life, compensacion_4 tipico_min cows (3 small
// heads for each cow missing), paid by the house and its kin houses (P721).
void ConflictSystem::settle_life(World& world, Conflict& c, std::uint8_t outcome) {
    if (outcome != conflict_code::kCompensation) return;
    const Compensation& comp = data_.compensation[conflict_code::kWeights - 1];
    const std::int32_t cows = std::max(0, comp.typical_min);
    if (!c.inside() && c.ours_complain) {
        // They pay us.
        std::array<std::int32_t, food_code::kSpecies> heads{};
        heads[food_code::kCattle] = cows;
        const PersonId to = current_house(world, c.house);
        if (to != kNobody) {
            Transfer t;
            t.house = to;
            t.heads = heads;
            transfers_.push_back(t);
        }
        for (std::size_t k = 0; k < heads.size(); ++k) c.paid[k] += heads[k];
        world.record_event(event_kind::kCompensationPaid, c.house, c.neighbour,
                           conflict_value::pack_heads(heads, conflict_value::kReturned, 0, c.id));
        return;
    }
    // A house of ours pays: the one pointed at (A) or the one claimed (B, C).
    const PersonId payer = current_house(world, c.inside() ? c.accused : c.house);
    const PersonId receiver = c.inside() ? current_house(world, c.house) : kNobody;
    const std::vector<HouseFood> houses = food_->houses(world, settlement_);
    std::vector<const HouseFood*> order;
    const HouseFood* first = nullptr;
    for (const HouseFood& h : houses) {
        if (h.house == payer) first = &h;
    }
    if (first == nullptr) return;
    order.push_back(first);
    const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, first->members, world.days_elapsed()) : kNobody;
    for (const HouseFood& h : houses) {
        if (&h == first || head == kNobody || h.house == receiver) continue;
        const PersonId other = assembly_->head_of(world, h.members, world.days_elapsed());
        if (other != kNobody && assembly_->related_houses(world, head, other)) order.push_back(&h);
    }
    const auto available = [&](const HouseFood& h, std::size_t k) {
        std::int32_t n = static_cast<std::int32_t>(std::clamp<std::int64_t>(h.heads[k].floor_int(), 0, 1 << 20));
        for (const Transfer& t : transfers_) {
            if (t.house == h.house) n += t.heads[k];
        }
        return std::max(0, n);
    };
    std::int32_t owe_cows = cows;
    std::int32_t owe_small = 0;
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
        Transfer t;
        t.house = h.house;
        t.heads[k] = -n;
        transfers_.push_back(t);
    };
    for (const HouseFood* h : order) take(*h, food_code::kCattle, owe_cows);
    owe_small = 3 * owe_cows;
    for (const HouseFood* h : order) {
        take(*h, food_code::kSheep, owe_small);
        take(*h, food_code::kGoat, owe_small);
    }
    c.missing = std::min(255, owe_small);
    std::array<std::int32_t, food_code::kSpecies> sum{};
    for (const auto& [house, heads] : paid) {
        for (std::size_t k = 0; k < heads.size(); ++k) {
            sum[k] += heads[k];
            c.paid[k] += heads[k];
        }
        world.record_event(event_kind::kCompensationPaid, house, c.inside() ? receiver : c.neighbour,
                           conflict_value::pack_heads(heads, c.inside() ? conflict_value::kInside : conflict_value::kPaid,
                                                      0, c.id));
    }
    if (receiver != kNobody && total(sum) > 0) {
        Transfer t;
        t.house = receiver;
        t.heads = sum;
        transfers_.push_back(t);
    }
}

// ------------------------------------------------------------------ strength in M1-M3

std::int32_t ConflictSystem::men_of(const World& world, const std::vector<PersonId>& houses) const {
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    std::int32_t n = 0;
    assert(neighbours_ != nullptr);
    const Role& party = neighbours_->war().roles[war_code::kRoleParty];  // los que salen
    for (const PersonId h : houses) {
        for (const PersonId q : members_of(world, h)) {
            const Person& p = all[q - 1];
            const std::int64_t age = People::age_years(p, today);
            if (p.sex != Sex::Male || age < party.age_min || (party.age_max != 0 && age > party.age_max) || wounded(q)) continue;
            if (needs_ != nullptr && needs_->bedridden(q)) continue;
            ++n;
        }
    }
    return n;
}

std::pair<Fixed, Fixed> ConflictSystem::strengths(const World& world, const Conflict& c) const {
    if (!defence_on() || c.house == kNobody) return {Fixed::zero(), Fixed::zero()};
    const std::int64_t today = world.days_elapsed();
    if (c.inside()) {
        // A house and its kin houses (the assembly's kinship).
        const auto side = [&](PersonId house) {
            std::vector<PersonId> houses{house};
            const std::vector<PersonId> members = members_of(world, house);
            const PersonId head = assembly_ != nullptr && !members.empty() ? assembly_->head_of(world, members, today) : kNobody;
            if (head != kNobody) {
                for (const HouseFood& h : food_->houses(world, settlement_)) {
                    if (std::find(h.members.begin(), h.members.end(), head) != h.members.end()) continue;
                    const PersonId other = assembly_->head_of(world, h.members, today);
                    if (other != kNobody && assembly_->related_houses(world, head, other)) houses.push_back(h.house);
                }
            }
            return Fixed::from_int(men_of(world, houses));
        };
        return {side(c.house), side(c.accused)};
    }
    // With a neighbour: the men of our castro against its size x jovenes_parte
    // (a group, ladrones_max); the fame multiplies ours.
    const std::span<const Person> all = world.people().all();
    std::int32_t men = 0;
    const Role& party = neighbours_->war().roles[war_code::kRoleParty];  // los que salen
    for (const PersonId q : world.people().living()) {
        const Person& p = all[q - 1];
        if (p.home != settlement_ || p.sex != Sex::Male) continue;
        const std::int64_t age = People::age_years(p, today);
        if (age < party.age_min || (party.age_max != 0 && age > party.age_max) || wounded(q) || (needs_ != nullptr && needs_->bedridden(q))) continue;
        ++men;
    }
    Fixed ours = Fixed::from_int(men);
    if (neighbours_->state(c.neighbour).fame >= neighbours_->neighbours().params.fame_high) ours = ours * data_.params.fame_strength;
    const Neighbour& n = neighbours_->neighbours().neighbours[c.neighbour];
    const WarParams& w = neighbours_->war().params;
    const Fixed theirs = n.kind == neighbour_code::kGroup || neighbours_->state(c.neighbour).size <= 0
                             ? Fixed::from_int(w.thieves_max)
                             : Fixed::from_int(neighbours_->state(c.neighbour).size) * w.young_men_share;
    return c.ours_complain ? std::pair<Fixed, Fixed>{ours, theirs} : std::pair<Fixed, Fixed>{theirs, ours};
}

}  // namespace galsim
