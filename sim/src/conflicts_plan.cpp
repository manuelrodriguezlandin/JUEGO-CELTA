// Stage 4b of C1 + G1 (ADR 0063 §16.2.2-3; P774, P775): the plan by roles
// with the order 801 and asking to go with a party without a player (W12).
// Members of ConflictSystem (conflicts.hpp); only with the neighbours on.
//
// The roles have effect only where G1 needs them: los que salen (the order in
// which the party is chosen: whoever was given another role goes after), the
// vigías (the turn of the night watch comes from them, AgendaSystem) and
// quien cura (their curar lowers the infection of the wounds). Without any
// order 801 every effect is that of stage 4a, so no hash of 4a changes.

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL", as conflicts.cpp
constexpr std::uint64_t kPurposeAsk = 9;    // asking to go: (its theft's event, the night)
constexpr std::uint64_t kPurposeRole = 10;  // the house's answer to an 801: (person, day)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

}  // namespace

std::uint8_t ConflictSystem::role_given(PersonId id) const noexcept {
    const auto it = std::lower_bound(roles_.begin(), roles_.end(), id,
                                     [](const RoleSet& r, PersonId p) { return r.person < p; });
    return it != roles_.end() && it->person == id ? it->role : war_code::kRoles;
}

bool ConflictSystem::lookout_age(std::int64_t age) const noexcept {
    if (neighbours_ == nullptr) return false;
    const WarData& war = neighbours_->war();
    const Role& r = war.roles[war_code::kRoleLookout];
    return (age >= r.age_min && age <= war.params.ask_young_max) || age >= war.params.watch_old_age;
}

bool ConflictSystem::default_role(const World& world, PersonId id, std::uint8_t role) const {
    if (!defence_on() || id == kNobody || id > world.people().size()) return false;
    const Person& p = world.people().all()[id - 1];
    if (p.is_dead() || p.home != settlement_) return false;
    const std::int64_t age = People::age_years(p, world.days_elapsed());
    const Role& r = neighbours_->war().roles[war_code::kRoleParty];
    switch (role) {
        case war_code::kRoleParty:
            return p.sex == Sex::Male && age >= r.age_min && (r.age_max == 0 || age <= r.age_max) &&
                   (needs_ == nullptr || needs_->goes_out(id));
        case war_code::kRoleLookout:
            return lookout_age(age);
        default:
            return false;
    }
}

std::uint32_t ConflictSystem::role_fits(const World& world, PersonId id, std::uint8_t role) const {
    if (role > war_code::kRoles || id == kNobody || id > world.people().size()) return order_reason::kInvalidTarget;
    const Person& p = world.people().all()[id - 1];
    if (p.is_dead() || p.home != settlement_) return order_reason::kInvalidTarget;
    if (role == war_code::kRoles) return order_reason::kNone;  // back to the default
    const Role& r = neighbours_->war().roles[role];
    const std::int64_t age = People::age_years(p, world.days_elapsed());
    if (role == war_code::kRoleParty || role == war_code::kRoleLeader) {
        // A woman or someone of 14-15 only by asking to go (stage 6); a limp
        // never (P773). Quien encabeza is one of los que salen (P1091).
        const Role& party = neighbours_->war().roles[war_code::kRoleParty];
        if (p.sex != Sex::Male || age < party.age_min) return order_reason::kNotPossible;
        if (needs_ != nullptr && !needs_->goes_out(id)) return order_reason::kNotPossible;
    }
    if (age < r.age_min || (r.age_max != 0 && age > r.age_max)) return order_reason::kInvalidTarget;
    if (r.men_only && p.sex != Sex::Male) return order_reason::kNotPossible;
    return order_reason::kNone;
}

std::uint8_t ConflictSystem::role_answer(const World& world, PersonId id, std::uint8_t role) const {
    using namespace chase_code;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    if (needs_ != nullptr && needs_->bedridden(id)) return kRoleIll;
    if (agenda_ != nullptr) {
        const AgendaParams& ap = agenda_->data().params;
        const Person& p = all[id - 1];
        // A role away from home (los que salen, aviso): not with a late
        // pregnancy or a baby at the breast, nor leaving small children alone.
        const bool away = role == war_code::kRoleParty || role == war_code::kRoleRunner;
        // P1093: the night watch neither (late pregnancy, postpartum, a baby at the breast).
        const bool night = role == war_code::kRoleLookout;
        if ((away || night) && p.sex == Sex::Female && demography_ != nullptr) {
            const std::int64_t due = demography_->days_to_birth(id, today);
            if (due >= 0 && due <= ap.late_pregnancy_days) return kRoleExpecting;
        }
        const PersonId house = agenda_->household_of(id);
        std::int32_t arms = 0;
        std::int32_t small = 0;
        for (const PersonId m : world.people().living()) {
            if (house == kNobody || agenda_->household_of(m) != house) continue;
            const Person& q = all[m - 1];
            const std::int64_t age = People::age_years(q, today);
            if ((away || night) && q.mother == id && today - q.birth_day < ap.nursing_days) {
                return today - q.birth_day < ap.postpartum_days ? kRoleBirth : kRoleBaby;
            }
            if (m != id && age >= ap.adult_age) ++arms;
            if (age < ap.work_age) ++small;
        }
        if (away && arms == 0 && small > 0) return kRoleNoArms;
    }
    Fixed yes = Fixed::lit(0.5);
    if (zones_ != nullptr) yes = zones_->yes_chance(id);
    Rng rng = world.stream(stream_key(kPurposeRole, id, static_cast<std::uint64_t>(today)));
    return rng.chance(yes) ? kRoleYes : kRoleRather;
}

OrderResult ConflictSystem::on_role(World& world, const Order& order) {
    if (life_ != nullptr && life_->mode() == play_mode::kLife) return OrderResult::rejected(order_reason::kNotInMode);
    if (!defence_on()) return OrderResult::rejected(order_reason::kNotPossible);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (q[0] < 0 || q[0] > war_code::kRoles || q[1] != 0 || q[2] != 0 || q[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const std::uint8_t role = static_cast<std::uint8_t>(q[0]);
    const PersonId id = order.target;
    if (const std::uint32_t why = role_fits(world, id, role); why != order_reason::kNone) return OrderResult::rejected(why);
    auto it = std::lower_bound(roles_.begin(), roles_.end(), id, [](const RoleSet& r, PersonId p) { return r.person < p; });
    const bool has = it != roles_.end() && it->person == id;
    if (role == war_code::kRoles) {
        if (has) roles_.erase(it);
        return OrderResult::applied();
    }
    if (has && it->role == role) return OrderResult::applied();
    // «Te siguen»: without an errand; else the house says yes or no (P445).
    const bool followed = prestige_ != nullptr && prestige_->enabled_for(settlement_) &&
                          prestige_->rank(settlement_) >= prestige_code::kFollowed;
    if (!followed && role_answer(world, id, role) != chase_code::kRoleYes) {
        return OrderResult::rejected(order_reason::kDeclined);
    }
    if (has) {
        it->role = role;
    } else {
        roles_.insert(it, RoleSet{id, role});
    }
    return OrderResult::applied();
}

std::uint8_t ConflictSystem::go_block(const World& world, PersonId id) const {
    using namespace chase_code;
    if (id == kNobody || id > world.people().size()) return kGoNotParty;
    const Person& p = world.people().all()[id - 1];
    const std::int64_t age = People::age_years(p, world.days_elapsed());
    const Role& r = neighbours_->war().roles[war_code::kRoleParty];
    if (p.is_dead() || p.home != settlement_ || p.sex != Sex::Male || age < r.age_min || (r.age_max != 0 && age > r.age_max)) {
        return kGoNotParty;
    }
    if (needs_ != nullptr && !needs_->goes_out(id)) return kGoNotParty;  // a limp never goes (P773)
    if (wounded(id)) return kGoWounded;
    if (needs_ != nullptr) {
        if (needs_->bedridden(id)) return kGoBed;
        const std::optional<Fixed> level = needs_->morning_level(id);
        if (level && *level < needs_->data().params.level_exhausted) return kGoTired;
    }
    return kGoes;
}

PersonId ConflictSystem::given_leader(const World& world) const {
    const std::span<const Person> all = world.people().all();
    for (const RoleSet& r : roles_) {  // sorted by person: the lowest id first
        if (r.role == war_code::kRoleLeader && r.person <= all.size() && !all[r.person - 1].is_dead() &&
            all[r.person - 1].home == settlement_) {
            return r.person;
        }
    }
    return kNobody;
}

PersonId ConflictSystem::default_leader(const World& world, PersonId robbed, PersonId exclude,
                                        const std::vector<PersonId>* among) const {
    if (!defence_on()) return kNobody;
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    PersonId best = kNobody;
    std::int32_t best_hunting = 0;
    bool best_robbed = false;
    const Role& leader = neighbours_->war().roles[war_code::kRoleLeader];
    for (const PersonId id : world.people().living()) {
        if (id == exclude || all[id - 1].home != settlement_) continue;
        if (among != nullptr && std::find(among->begin(), among->end(), id) == among->end()) continue;
        const std::int64_t age = People::age_years(all[id - 1], today);
        if (age < leader.age_min || (leader.age_max != 0 && age > leader.age_max)) continue;
        const std::uint8_t given = role_given(id);
        if (given != war_code::kRoles && given != war_code::kRoleParty) continue;
        if (go_block(world, id) != chase_code::kGoes) continue;
        const std::int32_t h = skills_ != nullptr ? skills_->level(id, skill_code::kHunting) : 0;
        const bool r = robbed != kNobody && agenda_ != nullptr && agenda_->household_of(id) == robbed;
        if (best == kNobody || h > best_hunting || (h == best_hunting && r && !best_robbed)) {
            best = id;
            best_hunting = h;
            best_robbed = r;
        }
    }
    return best;
}

PersonId ConflictSystem::healer(const World& world) const {
    const std::span<const Person> all = world.people().all();
    for (const RoleSet& r : roles_) {
        if (r.role == war_code::kRoleHealer && r.person <= all.size() && !all[r.person - 1].is_dead() &&
            all[r.person - 1].home == settlement_) {
            return r.person;
        }
    }
    const auto p = plan(world);
    return p[war_code::kRoleHealer].empty() ? kNobody : p[war_code::kRoleHealer].front();
}

std::array<std::vector<PersonId>, war_code::kRoles> ConflictSystem::plan(const World& world) const {
    std::array<std::vector<PersonId>, war_code::kRoles> out{};
    if (!defence_on()) return out;
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> free;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement_) continue;
        const std::uint8_t given = role_given(id);
        if (given < war_code::kRoles) {
            out[given].push_back(id);
        } else {
            free.push_back(id);
        }
    }
    const auto take = [&](PersonId id) { free.erase(std::find(free.begin(), free.end(), id)); };
    const auto hunting = [&](PersonId id) { return skills_ != nullptr ? skills_->level(id, skill_code::kHunting) : 0; };
    // Quien encabeza: the one of the party (P1091: one definition, default_leader).
    if (out[war_code::kRoleLeader].empty()) {
        const PersonId best = default_leader(world, kNobody, kNobody);
        if (best != kNobody && std::find(free.begin(), free.end(), best) != free.end()) {
            out[war_code::kRoleLeader].push_back(best);
            take(best);
        }
    }
    // Quien cura: of 16 or more, the most curar (none without it).
    if (out[war_code::kRoleHealer].empty() && skills_ != nullptr) {
        const Role& r = neighbours_->war().roles[war_code::kRoleHealer];
        PersonId best = kNobody;
        for (const PersonId id : free) {
            if (People::age_years(all[id - 1], today) < r.age_min) continue;
            const std::int32_t level = skills_->level(id, skill_code::kHealing);
            if (level > 0 && (best == kNobody || level > skills_->level(best, skill_code::kHealing))) best = id;
        }
        if (best != kNobody) {
            out[war_code::kRoleHealer].push_back(best);
            take(best);
        }
    }
    // Quien avisa a los parientes: a young one of its ages who does not go out, the most hunting (quick).
    if (out[war_code::kRoleRunner].empty()) {
        const Role& r = neighbours_->war().roles[war_code::kRoleRunner];
        PersonId best = kNobody;
        for (const PersonId id : free) {
            const std::int64_t age = People::age_years(all[id - 1], today);
            if (age < r.age_min || (r.age_max != 0 && age > r.age_max) || default_role(world, id, war_code::kRoleParty)) continue;
            if (best == kNobody || hunting(id) > hunting(best)) best = id;
        }
        if (best != kNobody) {
            out[war_code::kRoleRunner].push_back(best);
            take(best);
        }
    }
    for (const PersonId id : std::vector<PersonId>(free)) {
        if (default_role(world, id, war_code::kRoleParty)) {
            out[war_code::kRoleParty].push_back(id);
            take(id);
        } else if (default_role(world, id, war_code::kRoleLookout)) {
            out[war_code::kRoleLookout].push_back(id);
            take(id);
        }
    }
    for (std::vector<PersonId>& list : out) std::sort(list.begin(), list.end());
    return out;
}

void ConflictSystem::prune_plan(const World& world) {
    if (roles_.empty()) return;
    const std::span<const Person> all = world.people().all();
    std::erase_if(roles_, [&](const RoleSet& r) {
        return r.person == kNobody || r.person > all.size() || all[r.person - 1].is_dead() ||
               all[r.person - 1].home != settlement_;
    });
}

// W12 (P775, guerra.md §4.2.1): when a party forms, with pedir_sin_jugador the
// boldest of the women of 16-45 and the people of 14-15 with caza >= 5 who
// can ask (no sure no) asks the leader; the answer with the rules of P596.
void ConflictSystem::ask_to_go(World& world, Chase& chase, const std::vector<Chase>& night) {
    using namespace chase_code;
    if (chase.mode == kLeave || chase.members.size() < 2 || chase.leader == kNobody || agenda_ == nullptr) return;
    const WarParams& w = neighbours_->war().params;
    if (static_cast<std::int32_t>(chase.members.size()) >= w.party_max) return;  // «Ya vamos bastantes»: nobody asks
    const std::int64_t today = world.days_elapsed();
    Rng rng = world.stream(stream_key(kPurposeAsk, static_cast<std::uint64_t>(chase.origin),
                                      static_cast<std::uint64_t>(chase.theft_day)));
    if (!rng.chance(w.ask_unplayed)) return;
    const std::span<const Person> all = world.people().all();
    const AgendaParams& ap = agenda_->data().params;
    // Who asked the same leader within pedir_repetir_dias and heard no.
    std::vector<PersonId> refused;
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - w.ask_repeat_days), today)) {
        if (e.kind == event_kind::kAskToGo && e.object == chase.leader && ask_answer_of(e.value) != kAskYes) {
            refused.push_back(e.subject);
        }
    }
    PersonId who = kNobody;
    Fixed bold;
    std::uint8_t group = kAskWoman;
    for (const PersonId id : world.people().living()) {
        const Person& p = all[id - 1];
        if (p.home != settlement_) continue;
        const std::int64_t age = People::age_years(p, today);
        const bool young = age >= w.ask_age_min && age <= w.ask_young_max;
        const bool woman = p.sex == Sex::Female && age > w.ask_young_max && age <= w.ask_woman_max;
        if (!young && !woman) continue;
        if (skills_ == nullptr || skills_->level(id, skill_code::kHunting) < w.ask_unplayed_hunting) continue;
        // The sure no's (§4.2.1): ill, in bed or tired, a limp, late
        // pregnancy or a baby under a year, the same no within 30 days, a
        // house left without another sound adult.
        if (needs_ != nullptr) {
            if (needs_->bedridden(id) || needs_->wounded(id) || !needs_->goes_out(id)) continue;
            const std::optional<Fixed> level = needs_->morning_level(id);
            if (level && *level < Fixed::from_int(w.ask_rest_min)) continue;
        }
        if (std::find(refused.begin(), refused.end(), id) != refused.end()) continue;
        if (std::find(chase.members.begin(), chase.members.end(), id) != chase.members.end()) continue;
        // P1533: nobody in another party of the same night.
        if (std::any_of(night.begin(), night.end(), [&chase, id](const Chase& o) {
                return o.origin != chase.origin && std::find(o.members.begin(), o.members.end(), id) != o.members.end();
            })) {
            continue;
        }
        bool sure_no = false;
        if (p.sex == Sex::Female && demography_ != nullptr) {
            const std::int64_t due = demography_->days_to_birth(id, today);
            sure_no = due >= 0 && due <= ap.late_pregnancy_days;
        }
        const PersonId house = agenda_->household_of(id);
        std::int32_t sound = 0;
        for (const PersonId m : world.people().living()) {
            if (sure_no || house == kNobody || agenda_->household_of(m) != house) continue;
            const Person& q = all[m - 1];
            if (q.mother == id && today - q.birth_day < w.ask_baby_days) sure_no = true;
            if (m != id && People::age_years(q, today) >= ap.adult_age && (needs_ == nullptr || !needs_->bedridden(m)) &&
                std::find(chase.members.begin(), chase.members.end(), m) == chase.members.end()) {
                ++sound;
            }
        }
        if (sure_no || sound == 0) continue;
        const Fixed b = assembly_ != nullptr ? assembly_->boldness_of(world, id) : Fixed::zero();
        if (who == kNobody || b > bold) {
            who = id;
            bold = b;
            group = woman ? kAskWoman : p.sex == Sex::Male ? kAskBoy : kAskGirl;
        }
    }
    if (who == kNobody) return;
    // The chance of yes (§4.2.1): base by who asks, hunting, the house, the
    // leader's character; capped at pedir_tope. No personal prestige yet (x1).
    Fixed chance = group == kAskWoman ? w.ask_woman : group == kAskBoy ? w.ask_boy : w.ask_girl;
    const std::int32_t level = skills_->level(who, skill_code::kHunting);
    if (level >= w.ask_hunting_high) {
        chance = chance * w.ask_hunting_high_mult;
    } else if (level >= w.ask_hunting_mid) {
        chance = chance * w.ask_hunting_mid_mult;
    }
    const PersonId house = agenda_->household_of(who);
    if (house != kNobody && house == agenda_->household_of(current_house(world, chase.house))) {
        chance = chance * w.ask_wronged_house;
    }
    const std::optional<Kinship> kin = kinship(world.people(), who, chase.leader, w.ask_kin_generations);
    if ((house != kNobody && house == agenda_->household_of(chase.leader)) ||
        (kin && kin->up_a + kin->up_b <= w.ask_kin_generations)) {
        chance = chance * w.ask_kin;
    }
    if (assembly_ != nullptr) {
        const Fixed b = assembly_->boldness_of(world, chase.leader);
        const Fixed third = Fixed::from_raw(Fixed::one().raw() / 3);
        if (b >= third) chance = chance * w.ask_bold;
        if (b <= -third) chance = chance * w.ask_cautious;
    }
    chance = std::min(chance, w.ask_cap);
    const bool yes = rng.chance(chance);
    const std::uint8_t answer = yes ? kAskYes : group == kAskWoman ? kAskNotForYou : kAskTooYoung;
    world.record_event(event_kind::kAskToGo, who, chase.leader,
                       ask_value(answer, group, static_cast<std::int32_t>((chance * Fixed::from_int(1000)).round_int()),
                                 chase.origin));
    if (!yes) return;
    asks_.push_back(PartyAsk{chase.theft_day, chase.origin, who});
    chase.members.push_back(who);
}

}  // namespace galsim
