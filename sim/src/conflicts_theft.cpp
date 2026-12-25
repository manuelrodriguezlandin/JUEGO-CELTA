// The theft by situation, the investigation (decision 0085 §3; conflictos.md
// §17.4-§17.5; P1413-P1417; ADR 0063 §21). Members of ConflictSystem
// (conflicts.hpp); only with the neighbours on (defence_on()).
//
// The core keeps the truth (the thief of every event 62); the castro keeps a
// case per theft against us with what it knows: «sabido», «sospecha» or «no
// se sabe», the neighbours still suspected and the weight of each. The case
// opens the night of the theft (the night's rain is read then), takes the
// trail at dawn (lost with the rain, in the river, or not followed), the party
// that faces the thieves, and then, day by day, the clues: someone who saw the
// cattle pass, the beast seen in their castro (the proof) and what is said. The
// claim (the theft's conflict) waits while the case is not known; known, it
// goes on, with «prueba» if there is proof and «mintieron» if they had denied.
// The orders 828 (accuse), 826 p0 1 (ask to see their herd), 827 p0 1 (let it
// be) and 829 (ask in another castro); without them, the house robbed does
// what P1417 says. Determinism: one stream per case and day (tag CNFL,
// purposes 10-12); cases in number order; nothing by person and day.

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/skills.hpp"
#include "galsim/weather.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL", as conflicts.cpp
constexpr std::uint64_t kPurposeDawn = 10;  // the trail at dawn: (its theft's event, the day)
constexpr std::uint64_t kPurposeCase = 11;  // the clues of a day: (case number, day)
constexpr std::uint64_t kPurposeAct = 12;   // an accusation or a herd shown: (case number, day x 16 + neighbour)
constexpr std::uint64_t kPurposeAsk = 13;   // what the one who asked brings back: (case number, day x 16 + neighbour)
constexpr std::uint64_t kPurposeRaid = 14;  // going to their castro (P1412): (case number, day x 4 + what)
constexpr std::uint64_t kRaidAnswerDraw = 0;  // the house's answer to the 804
constexpr std::uint64_t kRaidAloneDraw = 1;   // the house alone (ir_sin_jugador)
constexpr std::uint64_t kRaidDayDraw = 2;     // the raid itself
constexpr std::uint8_t kNone = conflict_value::kNoNeighbour;

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

std::uint16_t bit(std::uint8_t code) { return static_cast<std::uint16_t>(1U << code); }

int count(std::uint16_t mask) { return std::popcount(static_cast<unsigned>(mask)); }

// Tenths of a degree of a 16-point compass in Spanish ("SSE"), or -1.
std::int32_t total(const std::array<std::int32_t, food_code::kSpecies>& heads) {
    std::int32_t n = 0;
    for (const std::int32_t h : heads) n += h;
    return n;
}

std::int32_t compass_tenths(const std::string& name) {
    static constexpr std::array<std::string_view, 16> kPoints = {"N",  "NNE", "NE", "ENE", "E",  "ESE", "SE", "SSE",
                                                                 "S",  "SSO", "SO", "OSO", "O",  "ONO", "NO", "NNO"};
    for (std::size_t i = 0; i < kPoints.size(); ++i) {
        if (name == kPoints[i]) return static_cast<std::int32_t>(i) * 225;
    }
    return -1;
}

}  // namespace

// ------------------------------------------------------------------ reading

std::uint8_t ConflictSystem::sector_of(std::uint8_t neighbour) const noexcept {
    if (neighbours_ == nullptr || neighbour >= neighbour_code::kCount) return 8;
    const Neighbour& n = neighbours_->neighbours().neighbours[neighbour];
    const std::int32_t tenths = n.bearing_deg >= 0 ? n.bearing_deg * 10 : compass_tenths(n.bearing);
    if (tenths < 0) return 8;
    return static_cast<std::uint8_t>(((tenths + 225) / 450) % 8);
}

std::uint16_t ConflictSystem::could_rob(const World& world) const {
    std::uint16_t mask = 0;
    if (neighbours_ == nullptr) return mask;
    for (std::uint8_t code = 0; code < neighbour_code::kCount; ++code) {
        if (neighbours_->exists(world, code, world.date().year)) mask = static_cast<std::uint16_t>(mask | bit(code));
    }
    return mask;
}

std::int32_t ConflictSystem::contacts(std::uint8_t neighbour) const {
    const Neighbour& n = neighbours_->neighbours().neighbours[neighbour];
    std::int32_t c = 1;
    if (n.shares_borders) ++c;
    if (neighbours_->state(neighbour).kinship >= neighbours_->neighbours().params.kinship_high) ++c;
    return std::min(c, std::max(1, data_.params.contacts_max));
}

const TheftCase* ConflictSystem::open_case_of(PersonId house) const noexcept {
    for (auto it = cases_.rbegin(); it != cases_.rend(); ++it) {
        if (it->house == house && it->phase != theft_code::kClosed) return &*it;
    }
    return nullptr;
}

bool ConflictSystem::case_open(const TheftCase& k) const noexcept {
    if (k.phase == theft_code::kLetBe) return false;
    if (k.state != theft_code::kKnown) return k.phase == theft_code::kOpen;
    const Conflict* c = k.conflict != 0 ? get(k.conflict) : nullptr;
    return c != nullptr ? c->open() : k.phase == theft_code::kOpen;
}

TheftCase* ConflictSystem::case_for(PersonId house, std::int64_t number) {
    if (number < 0 || number > static_cast<std::int64_t>(cases_.size())) return nullptr;
    if (number > 0) {
        TheftCase& k = cases_[static_cast<std::size_t>(number - 1)];
        return house == kNobody || k.house == house ? &k : nullptr;
    }
    for (auto it = cases_.rbegin(); it != cases_.rend(); ++it) {
        if ((house == kNobody || it->house == house) && it->phase != theft_code::kClosed) return &*it;
    }
    return nullptr;
}

bool ConflictSystem::claim_waits(std::uint32_t conflict) const noexcept {
    for (const TheftCase& k : cases_) {
        if (k.conflict == conflict && k.phase == theft_code::kOpen && k.state != theft_code::kKnown) return true;
    }
    return false;
}

bool ConflictSystem::asking_today(PersonId id, std::int64_t day) const noexcept {
    return std::any_of(asking_.begin(), asking_.end(), [&](const AskAround& a) { return a.person == id && a.day == day; });
}

// ------------------------------------------------------------------ the case

// The night of the theft (plan_chases, the neighbours ran before): the case,
// and what the dawn will show, read now (the rain of tonight and of tomorrow
// morning are pure functions of the weather): the El común stop and the night
// line already say it (event 121 of the night).
void ConflictSystem::open_case(World& world, const Chase& chase) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    TheftCase k;
    k.number = static_cast<std::uint32_t>(cases_.size() + 1);
    k.origin = chase.origin;
    k.day = chase.theft_day;
    k.house = chase.house;
    k.thief = chase.neighbour;
    k.suspects = static_cast<std::uint16_t>(could_rob(world) | bit(chase.neighbour));  // the truth is always one of them
    if (needs_ != nullptr) {
        // The U3c footprints (ADR 0063 §21.22): the night and the morning apart.
        if (needs_->weather_today(world).rain[weather_code::kNight] != weather_code::kDry) k.rain |= theft_code::kRainNight;
        if (needs_->weather_tomorrow(world).rain[agenda_code::kMorning] != weather_code::kDry) k.rain |= theft_code::kRainMorning;
        k.night_rain = k.rain != 0;
    }
    cases_.push_back(k);
    TheftCase& c = cases_.back();
    Rng rng = world.stream(stream_key(kPurposeDawn, static_cast<std::uint64_t>(c.origin), static_cast<std::uint64_t>(today)));
    const bool party = chase.mode != chase_code::kLeave && chase.members.size() >= 2;  // the party follows it
    std::uint8_t how = theft_code::kHowSeveral;
    if (c.night_rain && rng.chance(p.trail_rain)) {
        how = theft_code::kHowRain;
    } else {
        Fixed follow = Fixed::one();
        if (!party) {
            follow = p.trail_follow;
            std::int32_t best = 0;
            if (skills_ != nullptr) {
                for (const PersonId id : members_of(world, c.house)) best = std::max(best, skills_->level(id, skill_code::kHunting));
            }
            if (best >= p.trail_hunting_level) follow = std::min(Fixed::one(), follow * p.trail_hunting);
        }
        const bool river = neighbours_->neighbours().neighbours[c.thief].fire == neighbour_code::kFireAcrossRiver;
        if (!rng.chance(follow)) {
            how = theft_code::kHowNoTrail;
        } else if (river && !rng.chance(p.trail_river)) {
            how = theft_code::kHowRiver;
        } else {
            const std::uint8_t sector = sector_of(c.thief);
            std::uint16_t keep = bit(c.thief);
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                if (sector_of(n) == sector) keep = static_cast<std::uint16_t>(keep | bit(n));
            }
            add_clue(world, c, theft_code::kClueTrail, kNone, 2, keep);
            how = count(c.suspects) == 1 ? theft_code::kHowTrail : theft_code::kHowSeveral;
        }
    }
    // Heard at night: «no hablaban como los de aquí», or its contrary. In
    // the dark it is wrong with testigo_noche_falla, both ways (P1432), so it
    // only weighs (1) on the side it points at and strikes nobody off.
    if (chase.heard && rng.chance(p.night_speech)) {
        const bool outsiders = neighbours_->neighbours().neighbours[c.thief].kind == neighbour_code::kGroup;
        const bool said_outsiders = rng.chance(p.night_speech_wrong) ? !outsiders : outsiders;
        std::uint16_t side = 0;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((neighbours_->neighbours().neighbours[n].kind == neighbour_code::kGroup) == said_outsiders) {
                side = static_cast<std::uint16_t>(side | bit(n));
            }
        }
        add_clue(world, c, said_outsiders ? theft_code::kClueNight : theft_code::kClueNightLocal, kNone, 1, side, false);
    }
    c.state = theft_code::kUnknown;
    c.dawn = how;
    set_state(world, c, how);
}

// P1465: the case was known by the beast seen in another's herd (kHowProof),
// not by catching them with it in the chase (kHowCaught): from its events 121.
bool ConflictSystem::beast_seen(const World& world, const TheftCase& k) const {
    if (!k.proof) return false;
    for (const Event& e : world.events().between(k.day, world.days_elapsed())) {
        if (e.kind == event_kind::kTheftKnowledge && theft_code::number_of(e.value) == k.number &&
            theft_code::state_of(e.value) == theft_code::kKnown && theft_code::how_of(e.value) == theft_code::kHowProof) {
            return true;
        }
    }
    return false;
}

// P1447: the trail lost (rain or river) and nobody heard them.
bool ConflictSystem::trail_lost(const Chase& chase) const noexcept {
    if (chase.heard) return false;
    for (auto it = cases_.rbegin(); it != cases_.rend(); ++it) {
        if (it->origin == chase.origin) return it->dawn == theft_code::kHowRain || it->dawn == theft_code::kHowRiver;
    }
    return false;
}

void ConflictSystem::add_clue(World& world, TheftCase& k, std::uint8_t clue, std::uint8_t neighbour, std::uint8_t weight,
                              std::uint16_t keep, bool narrow) {
    const int before = count(k.suspects);
    if (keep != 0 && narrow) k.suspects = static_cast<std::uint16_t>(k.suspects & keep);
    if (neighbour != kNone) {
        k.weight[neighbour] = static_cast<std::uint8_t>(std::min(255, k.weight[neighbour] + weight));
    } else {
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((keep & k.suspects & bit(n)) != 0) k.weight[n] = static_cast<std::uint8_t>(std::min(255, k.weight[n] + weight));
        }
    }
    // RI6, P1463: only a strong clue cuts the time: the proof, the day witness
    // with a name, or the first clue that leaves one suspect (a weak one never
    // narrows: `narrow` false).
    const bool cuts = clue == theft_code::kClueHerd || (narrow && before > 1 && count(k.suspects) == 1);
    world.record_event(event_kind::kTheftClue, k.house, neighbour, theft_code::clue_value(clue, weight, cuts, k.suspects, k.number));
}

void ConflictSystem::set_state(World& world, TheftCase& k, std::uint8_t how) {
    if (k.proof || count(k.suspects) == 1) {
        known(world, k, k.proof ? theft_code::kHowProof : how == theft_code::kHowTrail ? how : theft_code::kHowNarrowed,
              k.proof);
        return;
    }
    bool weighs = false;
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) weighs = weighs || ((k.suspects & bit(n)) != 0 && k.weight[n] > 0);
    const std::uint8_t state = weighs ? theft_code::kSuspected : theft_code::kUnknown;
    const bool dawn = how == theft_code::kHowRain || how == theft_code::kHowRiver || how == theft_code::kHowNoTrail ||
                      how == theft_code::kHowSeveral;
    if (state == k.state && !dawn) return;
    k.state = state;
    world.record_event(event_kind::kTheftKnowledge, k.house, kNone, theft_code::knowledge_value(state, how, k.suspects, k.number));
}

void ConflictSystem::known(World& world, TheftCase& k, std::uint8_t how, bool proof) {
    if (k.state == theft_code::kKnown && (k.proof || !proof)) return;
    const bool was_known = k.state == theft_code::kKnown;
    k.state = theft_code::kKnown;
    k.proof = k.proof || proof;
    k.suspects = bit(k.thief);
    world.record_event(event_kind::kTheftKnowledge, k.house, k.thief,
                       theft_code::knowledge_value(theft_code::kKnown, how, k.suspects, k.number));
    if (proof) close_sworn(world, k);
    if (was_known) return;
    if (k.phase == theft_code::kLetBe && k.proof && k.conflict != 0) {
        // Dropped, and then the beast seen: the claim again, for what is still missing.
        const Conflict& old = conflicts_[k.conflict - 1];
        Conflict c;
        c.cause = conflict_code::kCauseTheft;
        c.house = k.house;
        c.neighbour = k.thief;
        c.ours_complain = true;
        c.scale = neighbours_->neighbours().neighbours[k.thief].scale;
        c.witnesses = true;
        c.weight = old.weight;
        c.origin = k.origin;
        c.root = old.root;
        c.chain = old.chain;
        c.parent = old.parent;
        for (const ConflictClaim& claim : old.claims) {
            if (std::any_of(claim.heads.begin(), claim.heads.end(), [](std::int32_t n) { return n > 0; })) c.claims.push_back(claim);
        }
        if (!c.claims.empty()) k.conflict = open_conflict(world, std::move(c));
    }
    if (k.phase != theft_code::kClosed) close_case(world, k, theft_code::kEndKnown);
}

// P1446 (Iria §21.6.5): the insult of those who denied and swore closes,
// without anything for them, once the proof is seen by all (the beast seen,
// the herd shown or the party that faced them); never by the clues alone.
std::vector<std::uint32_t> ConflictSystem::sworn_insults(const World& world, const TheftCase& k) const {
    std::vector<std::uint32_t> found;
    const std::span<const Event> log = world.events().events();
    for (const std::uint32_t id : open_) {
        const Conflict& c = conflicts_[id - 1];
        if (!c.open() || c.cause != conflict_code::kCauseInsults || c.ours_complain || c.neighbour != k.thief || c.origin < 0 ||
            static_cast<std::size_t>(c.origin) >= log.size()) {
            continue;
        }
        const Event& e = log[static_cast<std::size_t>(c.origin)];
        if (e.kind == event_kind::kAccusation && theft_code::number_of(e.value) == k.number &&
            theft_code::act_of(e.value) == theft_code::kDenied) {
            found.push_back(id);
        }
    }
    return found;
}

void ConflictSystem::close_sworn(World& world, const TheftCase& k) {
    for (const std::uint32_t id : sworn_insults(world, k)) close(world, conflicts_[id - 1], conflict_code::kFadeAway);
}

void ConflictSystem::close_case(World& world, TheftCase& k, std::uint8_t why) {
    if (why != theft_code::kEndLetBe) {
        k.phase = theft_code::kClosed;
        k.closed = world.days_elapsed();
    }
    world.record_event(event_kind::kCaseClosed, k.house, k.state == theft_code::kKnown ? k.thief : kNone,
                       theft_code::act_value(why, k.number));
}

// At dawn after the theft: the claim opened this morning (or the open one it joined).
void ConflictSystem::dawn_cases(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (TheftCase& k : cases_) {
        if (k.day != today - 1 || k.conflict != 0) continue;
        for (auto it = conflicts_.rbegin(); it != conflicts_.rend() && it->opened >= today - 1; ++it) {
            if (it->origin == k.origin) k.conflict = it->id;
        }
        if (k.conflict != 0) continue;
        for (const std::uint32_t id : open_) {
            const Conflict& c = conflicts_[id - 1];
            if (c.cause == conflict_code::kCauseTheft && c.house != kNobody && c.neighbour == k.thief &&
                std::any_of(c.claims.begin(), c.claims.end(), [&](const ConflictClaim& cl) { return cl.house == k.house; })) {
                k.conflict = id;  // the oldest, the one open_conflict joined (P714)
                break;
            }
        }
    }
}

// The party faced them (they stood, knew each other, or were caught running).
void ConflictSystem::chase_knows(World& world, const Chase& chase, bool faced) {
    if (!faced) return;
    for (TheftCase& k : cases_) {
        if (k.origin == chase.origin && k.day == chase.theft_day) known(world, k, theft_code::kHowCaught, true);
    }
}

// The clues of the day, the house that acts without the player (P1417), the ends.
void ConflictSystem::daily_cases(World& world) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    std::erase_if(asking_, [today](const AskAround& a) { return a.day < today; });
    // P1443: who went to ask comes back with something to say (in the order given).
    const std::vector<AskAround> back = asking_;
    for (const AskAround& a : back) {
        if (a.day != today || a.number == 0 || a.number > cases_.size() || a.neighbour >= neighbour_code::kCount) continue;
        TheftCase& k = cases_[a.number - 1];
        Rng rng = world.stream(stream_key(kPurposeAsk, k.number, static_cast<std::uint64_t>(today) * 16 + a.neighbour));
        std::uint8_t answer = theft_code::kAskNothing;
        const bool guilty = a.neighbour == k.thief && k.phase != theft_code::kClosed;
        if (guilty && rng.chance(p.ask_seen)) {
            answer = theft_code::kAskSeen;
        } else if (rng.chance(guilty ? p.ask_clean_false : p.ask_clean)) {
            answer = theft_code::kAskNoNew;
        }
        world.record_event(event_kind::kAskBack, a.person, a.neighbour, theft_code::act_value(answer, k.number));
        if (k.phase == theft_code::kClosed) continue;
        if (answer == theft_code::kAskSeen) {
            k.proof = true;
            known(world, k, theft_code::kHowProof, true);
        } else if (answer == theft_code::kAskNoNew && k.weight[a.neighbour] > 0) {
            k.weight[a.neighbour] = static_cast<std::uint8_t>(k.weight[a.neighbour] - 1);  // weak: nobody struck off
            set_state(world, k, theft_code::kHowClue);
        }
    }
    for (TheftCase& k : cases_) {
        if (k.phase == theft_code::kClosed) continue;
        Conflict* c = k.conflict != 0 ? &conflicts_[k.conflict - 1] : nullptr;
        const bool claimed = c != nullptr && c->open() &&
                             std::any_of(c->claims.begin(), c->claims.end(), [](const ConflictClaim& cl) {
                                 return std::any_of(cl.heads.begin(), cl.heads.end(), [](std::int32_t n) { return n > 0; });
                             });
        if (k.phase == theft_code::kOpen && !claimed) {
            close_case(world, k, theft_code::kEndBack);
            continue;
        }
        const std::int64_t age = today - k.day;
        if (age > p.case_days) {
            if (k.phase == theft_code::kOpen && c != nullptr && c->open()) close(world, *c, conflict_code::kFadeAway);
            close_case(world, k, theft_code::kEndExpired);
            continue;
        }
        if (age <= 1) continue;  // the dawn took the first day
        Rng rng = world.stream(stream_key(kPurposeCase, k.number, static_cast<std::uint64_t>(today)));
        const bool asked = k.asked != kNone && today <= k.asked_until;
        const Neighbour& thief = neighbours_->neighbours().neighbours[k.thief];
        if (k.phase == theft_code::kOpen && age <= p.witness_days) {
            const Fixed chance = asked ? p.witness_day * p.ask_mult : p.witness_day;
            if (rng.chance(chance)) {
                if (rng.chance(p.witness_name)) {
                    // P1463 (b): seen by day and said with whom: strong, it leaves that
                    // neighbour (or group) alone, known without proof, and cuts.
                    add_clue(world, k, theft_code::kClueDay, k.thief, 2, bit(k.thief));
                } else {
                    std::uint16_t keep = 0;
                    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                        if (sector_of(n) == sector_of(k.thief)) keep = static_cast<std::uint16_t>(keep | bit(n));
                    }
                    add_clue(world, k, theft_code::kClueDay, kNone, 1, static_cast<std::uint16_t>(keep | bit(k.thief)));
                }
            }
        }
        if (age >= 7 && age % 7 == 0 && thief.kind != neighbour_code::kGroup) {
            Fixed chance = p.herd_seen_week * Fixed::from_int(contacts(k.thief));
            if (asked && k.asked == k.thief) chance = chance * p.ask_mult;
            if (rng.chance(std::min(Fixed::one(), chance))) {
                k.proof = true;
                add_clue(world, k, theft_code::kClueHerd, k.thief, 0, bit(k.thief));
            }
        }
        if (k.phase == theft_code::kOpen && age >= p.rumour_days_min && age <= p.rumour_days_max && rng.chance(p.rumour_day)) {
            std::uint8_t target = k.thief;
            if (thief.kind == neighbour_code::kGroup || !rng.chance(p.rumour_true)) {
                // Another castro of the district (what is said is about a house of a castro).
                std::array<std::uint8_t, neighbour_code::kCount> others{};
                std::size_t n_others = 0;
                for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                    if (n != k.thief && neighbours_->neighbours().neighbours[n].kind != neighbour_code::kGroup &&
                        neighbours_->exists(world, n, world.date().year)) {
                        others[n_others++] = n;
                    }
                }
                target = n_others == 0 ? kNone : others[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(n_others) - 1))];
            }
            if (target != kNone) add_clue(world, k, theft_code::kClueRumour, target, 1, 0);
        }
        set_state(world, k, theft_code::kHowClue);
        if (k.phase != theft_code::kOpen || k.state == theft_code::kKnown || k.ordered) continue;
        // P1417: the house robbed alone. It accuses only with a bold head and
        // one neighbour of weight >= sin_jugador_acusar, the others 0.
        std::uint8_t pointed = kNone;
        bool alone = true;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((k.suspects & bit(n)) == 0 || k.weight[n] == 0) continue;
            if (k.weight[n] >= p.auto_accuse && pointed == kNone) {
                pointed = n;
            } else {
                alone = false;
            }
        }
        if (pointed != kNone && alone && (k.accused & bit(pointed)) == 0 &&
            neighbours_->neighbours().neighbours[pointed].kind != neighbour_code::kGroup &&
            house_character(world, k.house) == 1) {
            accuse(world, k, pointed);
        } else if (age >= p.auto_let_be_days) {
            let_be(world, k);
        }
    }
}

// ------------------------------------------------------------------ acting

void ConflictSystem::accuse(World& world, TheftCase& k, std::uint8_t neighbour) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    k.accused = static_cast<std::uint16_t>(k.accused | bit(neighbour));
    Rng rng = world.stream(stream_key(kPurposeAct, k.number, static_cast<std::uint64_t>(today) * 16 + neighbour));
    const std::size_t event = world.events().size();
    const auto years = [&]() { return static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)); };
    Conflict* c = k.conflict != 0 && conflicts_[k.conflict - 1].open() ? &conflicts_[k.conflict - 1] : nullptr;
    if (neighbour == k.thief) {
        Fixed chance = early_accusation(k, today) ? p.cede_early : p.cede_unproven;
        if (c != nullptr) {
            const auto [ours, theirs] = strengths(world, *c);
            if (ours > Fixed::zero() && ours >= theirs * p.cede_strength) chance = chance * p.cede_strength_mult;
        }
        // P1461: they refused to show their herd in this case, and it was them.
        if (refused_to_show(k, neighbour)) chance = std::min(p.cede_cap, chance * p.cede_refused_mult);
        if (c != nullptr && rng.chance(std::min(Fixed::one(), chance))) {
            world.record_event(event_kind::kAccusation, k.house, neighbour, theft_code::act_value(theft_code::kCeded, k.number));
            // «Tomad esto, y que no se hable más»: half, rounded up, and it is
            // settled. What they give back leaves the claims as a chase's
            // heads do (credit_heads): what was stolen never shrinks (P1428),
            // and the close returns nothing more (ceded_close_).
            const Fixed half = neighbours_->war().params.talk_returned;
            const std::vector<ConflictClaim> claims = c->claims;
            for (const ConflictClaim& claim : claims) {
                std::array<std::int32_t, food_code::kSpecies> back{};
                bool any = false;
                for (std::size_t s = 0; s < back.size(); ++s) {
                    const Fixed share = Fixed::from_int(claim.heads[s]) * half;
                    back[s] = static_cast<std::int32_t>(
                        std::min<std::int64_t>(claim.heads[s], (share.raw() + Fixed::one().raw() - 1) >> Fixed::kFracBits));
                    any = any || back[s] > 0;
                }
                if (!any) continue;
                const PersonId to = current_house(world, claim.house);
                if (to != kNobody) {
                    Transfer t;
                    t.house = to;
                    t.heads = back;
                    transfers_.push_back(t);
                }
                credit_heads(*c, claim.house, back);
                world.record_event(event_kind::kCompensationPaid, claim.house, c->neighbour,
                                   conflict_value::pack_heads(back, conflict_value::kReturned, 0, c->id));
            }
            ceded_close_ = true;
            close(world, *c, conflict_code::kAgreement);
            ceded_close_ = false;
            close_case(world, k, theft_code::kEndCeded);
            return;
        }
        // They deny and swear with theirs: the suspicion stays. P1446: and,
        // as the innocent, they leave offended and claim the insult (the same
        // conflict as an accusation in false: both read the same outside).
        world.record_event(event_kind::kAccusation, k.house, neighbour, theft_code::act_value(theft_code::kDenied, k.number));
        k.lied = true;
        Conflict r;
        r.cause = conflict_code::kCauseInsults;
        r.scale = conflict_scale::kB;
        r.weight = static_cast<std::uint8_t>(p.false_weight);
        r.witnesses = true;
        r.origin = static_cast<std::int64_t>(event);
        r.house = k.house;
        r.neighbour = neighbour;
        r.ours_complain = false;
        offence_open_ = true;
        const std::uint32_t offence = open_conflict(world, std::move(r));
        offence_open_ = false;
        const std::uint32_t named = offence != 0 ? offence : k.conflict;
        if (named != 0) add_grudge(conflict_value::kNoNeighbour, neighbour, p.deny_distrust, today, years(), named);
        recompute_distrust(today);
        return;
    }
    // Not them: they deny and swear too, and it is an offence of ours (Iria §3.8).
    // P1446: accusing whom nobody pointed at (suspicion 0 in this theft) weighs more.
    const bool unpointed = k.weight[neighbour] == 0;
    world.record_event(event_kind::kAccusation, k.house, neighbour, theft_code::act_value(theft_code::kFalse, k.number));
    Conflict r;
    r.cause = conflict_code::kCauseInsults;
    r.scale = conflict_scale::kB;
    r.weight = static_cast<std::uint8_t>(unpointed ? p.unpointed_weight : p.false_weight);
    r.witnesses = true;
    r.origin = static_cast<std::int64_t>(event);
    r.house = k.house;
    r.neighbour = neighbour;
    r.ours_complain = false;
    offence_open_ = true;
    const std::uint32_t offence = open_conflict(world, std::move(r));
    offence_open_ = false;
    const std::uint32_t named = offence != 0 ? offence : k.conflict;  // a grudge names a conflict
    if (named != 0) add_grudge(conflict_value::kNoNeighbour, neighbour, p.false_distrust, today, years(), named);
    fame_[neighbour] -= p.false_fame;  // P1429: its own cost, twice letting a theft pass
    recompute_distrust(today);
}

void ConflictSystem::show_herd(World& world, TheftCase& k, std::uint8_t neighbour) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    k.shown = static_cast<std::uint16_t>(k.shown | bit(neighbour));
    Rng rng = world.stream(stream_key(kPurposeAct, k.number, static_cast<std::uint64_t>(today) * 16 + neighbour) ^ 0x5348ULL);
    const bool guilty = neighbour == k.thief;
    // P1461: asking is saying you suspect them, whether it was them or not
    // (light forgetting; drawn after the answer, so the answers stay as before).
    const auto asked_distrust = [&]() {
        if (p.show_ask_distrust == 0 || k.conflict == 0) return;
        add_grudge(conflict_value::kNoNeighbour, neighbour, p.show_ask_distrust, today,
                   static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)), k.conflict);
        recompute_distrust(today);
    };
    if (!rng.chance(guilty ? p.show_guilty : p.show_innocent)) {
        world.record_event(event_kind::kShowHerd, k.house, neighbour, theft_code::act_value(theft_code::kRefused, k.number));
        k.weight[neighbour] = static_cast<std::uint8_t>(std::min(255, k.weight[neighbour] + p.refuse_suspicion));
        asked_distrust();
        set_state(world, k, theft_code::kHowClue);
        return;
    }
    if (guilty) {
        world.record_event(event_kind::kShowHerd, k.house, neighbour, theft_code::act_value(theft_code::kFound, k.number));
        asked_distrust();
        known(world, k, theft_code::kHowProof, true);
        return;
    }
    asked_distrust();
    world.record_event(event_kind::kShowHerd, k.house, neighbour, theft_code::act_value(theft_code::kClean, k.number));
    k.suspects = static_cast<std::uint16_t>(k.suspects & ~bit(neighbour));
    k.weight[neighbour] = 0;
    if (p.clean_distrust != 0 && k.conflict != 0) {
        add_grudge(conflict_value::kNoNeighbour, neighbour, p.clean_distrust, today,
                   static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)), k.conflict);
        recompute_distrust(today);
    }
    set_state(world, k, theft_code::kHowCleared);
}

void ConflictSystem::let_be(World& world, TheftCase& k) {
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposeAct, k.number, static_cast<std::uint64_t>(today) * 16 + 15));
    k.phase = theft_code::kLetBe;
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if ((k.suspects & bit(n)) == 0 || k.weight[n] == 0 || p.let_be_distrust == 0 || k.conflict == 0) continue;
        add_grudge(conflict_value::kNoNeighbour, n, p.let_be_distrust, today,
                   static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)), k.conflict);
    }
    recompute_distrust(today);
    if (k.conflict != 0 && conflicts_[k.conflict - 1].open()) close(world, conflicts_[k.conflict - 1], conflict_code::kFadeAway);
    close_case(world, k, theft_code::kEndLetBe);
}

// Orders 826 p0 1, 827 p0 1, 828 and 829 (on_order sends them here).
OrderResult ConflictSystem::on_theft_order(World& world, const Order& order) {
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (order.kind == order_kind::kAskNeighbour && q[0] != theft_code::kAskShowHerd) return OrderResult::not_mine();
    if (order.kind == order_kind::kLetBe && q[0] != theft_code::kLetBeCase) return OrderResult::not_mine();
    if (!defence_on()) return OrderResult::rejected(order_reason::kNotPossible);
    // Una vida: what the house robbed does is its head's (P1417); P1449: the
    // player's only if the person she lives heads it (and asks going herself).
    const bool life = life_ != nullptr && life_->mode() == play_mode::kLife;
    const std::int64_t today = world.days_elapsed();
    const auto heads_it = [&](const TheftCase& k) {
        if (life_->led() == kNobody || assembly_ == nullptr) return false;
        const std::vector<PersonId> members = members_of(world, current_house(world, k.house));
        return !members.empty() && assembly_->head_of(world, members, today) == life_->led();
    };
    const auto castro = [&](std::int64_t n) {
        return n >= 0 && n < neighbour_code::kCount && neighbours_->neighbours().neighbours[static_cast<std::size_t>(n)].kind !=
                                                           neighbour_code::kGroup &&
               neighbours_->exists(world, static_cast<std::uint8_t>(n), world.date().year);
    };
    if (order.kind == order_kind::kAskAround) {
        // target the person who goes; p0 the neighbour; p1 the case (0: the newest open one).
        const std::span<const Person> all = world.people().all();
        if (order.target == kNobody || order.target > all.size()) return OrderResult::rejected(order_reason::kInvalidTarget);
        const Person& who = all[order.target - 1];
        if (who.is_dead() || who.home != settlement_ || People::age_years(who, today) < 16) {
            return OrderResult::rejected(order_reason::kInvalidTarget);
        }
        if (!castro(q[0]) || q[1] < 0 || q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        TheftCase* k = case_for(kNobody, q[1]);
        if (k == nullptr || k->phase == theft_code::kClosed || k->state == theft_code::kKnown) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        if (life && (order.target != life_->led() || !heads_it(*k))) return OrderResult::rejected(order_reason::kNotInMode);
        if (go_block(world, order.target) == chase_code::kGoBed || asking_today(order.target, today)) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        k->ordered = true;
        k->asked = static_cast<std::uint8_t>(q[0]);
        k->asked_until = today + data_.params.ask_days;
        asking_.push_back(AskAround{order.target, today, k->number, static_cast<std::uint8_t>(q[0])});
        return OrderResult::applied();
    }
    // 826, 827, 828: target a member of the house robbed.
    const PersonId house = order.target;
    std::int64_t number = 0;
    std::int64_t neighbour = -1;
    if (order.kind == order_kind::kAccuse) {
        if (q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        neighbour = q[0];
        number = q[1];
    } else if (order.kind == order_kind::kAskNeighbour) {
        if (q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        neighbour = q[1];
        number = q[2];
    } else {
        if (q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        number = q[1];
    }
    if (order.kind != order_kind::kLetBe && !castro(neighbour)) return OrderResult::rejected(order_reason::kInvalidParams);
    // The house as the case names it: any member of it today.
    TheftCase* k = nullptr;
    if (number < 0) return OrderResult::rejected(order_reason::kInvalidParams);
    for (auto it = cases_.rbegin(); it != cases_.rend() && k == nullptr; ++it) {
        if (it->phase == theft_code::kClosed || (number != 0 && it->number != static_cast<std::uint64_t>(number))) continue;
        if (it->house == house || current_house(world, it->house) == current_house(world, house)) k = &*it;
    }
    if (life && (k == nullptr || !heads_it(*k))) return OrderResult::rejected(order_reason::kNotInMode);
    if (k == nullptr || k->state == theft_code::kKnown) return OrderResult::rejected(order_reason::kNotPossible);
    const std::uint8_t n = static_cast<std::uint8_t>(neighbour);
    if (order.kind == order_kind::kAccuse) {
        if (k->phase != theft_code::kOpen || (k->accused & bit(n)) != 0) return OrderResult::rejected(order_reason::kNotPossible);
        k->ordered = true;
        accuse(world, *k, n);
    } else if (order.kind == order_kind::kAskNeighbour) {
        if ((k->shown & bit(n)) != 0) return OrderResult::rejected(order_reason::kNotPossible);
        k->ordered = true;
        show_herd(world, *k, n);
    } else {
        if (k->phase != theft_code::kOpen) return OrderResult::rejected(order_reason::kNotPossible);
        k->ordered = true;
        let_be(world, *k);
    }
    return OrderResult::applied();
}

std::array<std::int32_t, food_code::kSpecies> ConflictSystem::case_heads(const World& world, const TheftCase& k) {
    std::array<std::int32_t, food_code::kSpecies> heads{};
    const std::span<const Event> log = world.events().events();
    if (k.origin < 0 || static_cast<std::size_t>(k.origin) >= log.size()) return heads;
    // P1460: if they ran from the enclosure with part, the case is of that part.
    for (const Event& e : world.events().between(k.day, k.day)) {
        if (e.kind == event_kind::kPenTheft && e.subject == k.house && chase_code::pen_outcome_of(e.value) == chase_code::kPenPart) {
            for (std::size_t s = 0; s < heads.size(); ++s) heads[s] = chase_code::pen_carried_of(e.value, s);
            return heads;
        }
    }
    const TheftValue v = TheftValue::unpack(log[static_cast<std::size_t>(k.origin)].value);
    heads[food_code::kCattle] = v.cattle;
    heads[food_code::kSheep] = v.sheep;
    heads[food_code::kGoat] = v.goats;
    return heads;
}

bool ConflictSystem::clue_for_test(World& world, std::uint32_t number, std::uint8_t clue, std::uint8_t neighbour) {
    if (number == 0 || number > cases_.size()) return false;
    TheftCase& k = cases_[number - 1];
    if (k.phase == theft_code::kClosed) return false;
    if (clue == theft_code::kClueHerd) {
        k.proof = true;
        add_clue(world, k, clue, k.thief, 0, bit(k.thief));
    } else if (clue == theft_code::kClueRumour && neighbour < neighbour_code::kCount) {
        add_clue(world, k, clue, neighbour, 1, 0);
    } else {
        return false;
    }
    set_state(world, k, theft_code::kHowClue);
    return true;
}

// ------------------------------------------------------------------ their castro

// P1412 (conflictos.md §17.3.3): going to fetch the cattle from the thieves'
// castro. An errand to the house robbed (order 804) or, without the player,
// a bold house with proof (ir_sin_jugador, once a case). The party (the
// chase's, up to partida_max) is out a whole day; at its end their castro
// gives it back or defends it (su_castro_choque): the clash of always, their
// side those of the castro's young men who turn out (su_castro_acuden) x
// su_castro_defensa, no surprise. Even if it goes well, the claim goes up a
// weight and the distrust su_castro_recelo; their wounded are owed a revenge
// (in clash()).

// P1490-P1491: the young men who turn out to defend it that day,
// floor(size x jovenes_parte x su_castro_acuden), at least 2. One definition
// for the clash, the weak yes and «Ellos son más» (raid_strength).
std::int32_t ConflictSystem::raid_defenders(std::uint8_t neighbour) const {
    const WarParams& w = neighbours_->war().params;
    const std::int32_t size = neighbours_->state(neighbour).size;
    const Fixed young = Fixed::from_int(std::max(0, size)) * w.young_men_share * w.raid_turnout;
    return std::clamp(static_cast<std::int32_t>(young.floor_int()), 2, 255);
}

std::array<std::int32_t, food_code::kSpecies> ConflictSystem::raid_heads(const World& world, const TheftCase& k) const {
    std::array<std::int32_t, food_code::kSpecies> heads{};
    const Conflict* c = k.conflict != 0 ? get(k.conflict) : nullptr;
    if (c == nullptr || !c->open()) return heads;
    const PersonId house = current_house(world, k.house);
    for (const ConflictClaim& claim : c->claims) {
        if (claim.house != k.house && (house == kNobody || current_house(world, claim.house) != house)) continue;
        for (std::size_t s = 0; s < heads.size(); ++s) heads[s] += claim.heads[s];
    }
    return heads;
}

std::uint8_t ConflictSystem::raid_block(const World& world, const TheftCase& k, std::int64_t day) const {
    if (!defence_on() || k.house == kNobody || current_house(world, k.house) == kNobody) return theft_code::kRaidNoCase;
    if (k.state != theft_code::kKnown) return theft_code::kRaidNotKnown;
    const Neighbour& n = neighbours_->neighbours().neighbours[k.thief];
    if (n.kind == neighbour_code::kGroup || n.scale != conflict_scale::kB) return theft_code::kRaidFar;
    if (k.raid != theft_code::kRaidNone && k.raid != theft_code::kRaidStayed) return theft_code::kRaidDone;
    if (day - k.day > neighbours_->war().params.raid_days) return theft_code::kRaidLate;
    if (total(raid_heads(world, k)) <= 0) return theft_code::kRaidNothingLeft;
    return theft_code::kRaidCan;
}

Chase ConflictSystem::raid_party(const World& world, const TheftCase& k) const {
    Chase party;
    party.theft_day = k.day;
    party.origin = k.origin;
    party.house = k.house;
    party.neighbour = k.thief;
    party.heads = raid_heads(world, k);
    party.thieves = static_cast<std::uint8_t>(raid_defenders(k.thief));
    party.mode = chase_code::kGather;
    party.gather = static_cast<std::uint8_t>(std::clamp(neighbours_->war().params.party_max, 2, 255));
    party.ordered = true;
    pick_one(world, party);
    if (party.mode == chase_code::kLeave) party.members.clear();
    party.delay = 1;
    party.slots = 0b011;  // the whole day: morning and afternoon
    return party;
}

Fixed ConflictSystem::raid_strength(const World& world, const TheftCase& k, const Chase& party) const {
    (void)world;
    const WarParams& w = neighbours_->war().params;
    Fixed ours;
    for (const PersonId id : party.members) ours += hunting_strength(id);
    const std::int32_t divisor = std::max(1, w.hunting_divisor);
    const std::int64_t halves = std::int64_t{w.neighbour_hunting_min} + w.neighbour_hunting_max;
    const Fixed one = Fixed::one() + Fixed::from_raw(Fixed::from_int(static_cast<std::int32_t>(halves)).raw() / (2 * divisor));
    const Fixed theirs = one * Fixed::from_int(raid_defenders(k.thief)) * w.raid_defence;
    return theirs > Fixed::zero() ? ours / theirs : Fixed::from_int(10);
}

Fixed ConflictSystem::raid_yes(const World& world, const TheftCase& k, const Chase& party) const {
    const WarParams& w = neighbours_->war().params;
    const std::vector<PersonId> members = members_of(world, current_house(world, k.house));
    const PersonId head = assembly_ != nullptr && !members.empty() ? assembly_->head_of(world, members, world.days_elapsed()) : kNobody;
    Fixed yes = Fixed::lit(0.5);
    if (zones_ != nullptr && head != kNobody) yes = zones_->yes_chance(head);
    const std::uint8_t mood = character(world, head);
    if (mood == 1) yes = yes * w.raid_yes_bold;
    if (mood == 2) yes = yes * w.raid_yes_cautious;
    if (raid_strength(world, k, party) < Fixed::one()) yes = yes * w.raid_yes_weak;
    return std::clamp(yes, Fixed::zero(), Fixed::one());
}

void ConflictSystem::start_raid(World& world, TheftCase& k, std::int64_t day, const Chase& party, bool ordered) {
    Raid r;
    r.day = day;
    r.number = k.number;
    r.leader = party.leader;
    r.members = party.members;
    r.ordered = ordered;
    raids_.push_back(std::move(r));
    k.raid = theft_code::kRaidPlanned;
    (void)world;
}

// Order 804: target a member of the house robbed; p0 the case (0: the newest
// known one of that house that can still go).
OrderResult ConflictSystem::on_raid(World& world, const Order& order) {
    if (life_ != nullptr && life_->mode() == play_mode::kLife) return OrderResult::rejected(order_reason::kNotInMode);
    if (!defence_on()) return OrderResult::rejected(order_reason::kNotPossible);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (q[0] < 0 || q[1] != 0 || q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    if (order.target == kNobody || order.target > all.size()) return OrderResult::rejected(order_reason::kInvalidTarget);
    const PersonId house = current_house(world, order.target);
    if (house == kNobody) return OrderResult::rejected(order_reason::kInvalidTarget);
    TheftCase* k = nullptr;
    for (auto it = cases_.rbegin(); it != cases_.rend() && k == nullptr; ++it) {
        if (q[0] != 0 && it->number != static_cast<std::uint64_t>(q[0])) continue;
        if (current_house(world, it->house) != house) continue;
        if (q[0] != 0 || raid_block(world, *it, today) == theft_code::kRaidCan) k = &*it;
    }
    if (k == nullptr || raid_block(world, *k, today) != theft_code::kRaidCan) return OrderResult::rejected(order_reason::kNotPossible);
    const Chase party = raid_party(world, *k);
    if (!party.can || party.members.size() < 2) return OrderResult::rejected(order_reason::kNotPossible);
    k->ordered = true;
    // «Te siguen»: without an errand (as the 801); else the house says yes or no.
    const bool followed = prestige_ != nullptr && prestige_->enabled_for(settlement_) &&
                          prestige_->rank(settlement_) >= prestige_code::kFollowed;
    const Fixed yes = followed ? Fixed::one() : raid_yes(world, *k, party);
    std::uint8_t answer = theft_code::kRaidYes;
    if (!followed) {
        Rng rng = world.stream(stream_key(kPurposeRaid, k->number, static_cast<std::uint64_t>(today) * 4 + kRaidAnswerDraw));
        if (!rng.chance(yes)) {
            const std::vector<PersonId> members = members_of(world, house);
            const PersonId head = assembly_ != nullptr && !members.empty() ? assembly_->head_of(world, members, today) : kNobody;
            answer = raid_strength(world, *k, party) < Fixed::one() ? theft_code::kRaidWeak
                     : character(world, head) == 2                  ? theft_code::kRaidCautious
                                                                    : theft_code::kRaidRather;
        }
    }
    const std::int32_t permille = static_cast<std::int32_t>((yes * Fixed::from_int(1000)).round_int());
    world.record_event(event_kind::kRaidAnswer, k->house, k->thief, theft_code::raid_answer_value(answer, true, permille, k->number));
    if (answer != theft_code::kRaidYes) {
        k->raid = theft_code::kRaidRefused;
        return OrderResult::applied();
    }
    start_raid(world, *k, today, party, true);
    return OrderResult::applied();
}

// Without the player (P1412): a bold house with proof goes with
// ir_sin_jugador, once a case, the day after it is decided (end of day).
void ConflictSystem::raids_alone(World& world) {
    if (!raids_alone_) return;
    const std::int64_t today = world.days_elapsed();
    const WarParams& w = neighbours_->war().params;
    for (TheftCase& k : cases_) {
        if (k.ordered || k.raid != theft_code::kRaidNone || !k.proof || k.state != theft_code::kKnown) continue;
        if (raid_block(world, k, today + 1) != theft_code::kRaidCan || house_character(world, k.house) != 1) continue;
        Rng rng = world.stream(stream_key(kPurposeRaid, k.number, static_cast<std::uint64_t>(today) * 4 + kRaidAloneDraw));
        if (!rng.chance(w.raid_alone)) {
            k.raid = theft_code::kRaidStayed;
            continue;
        }
        const Chase party = raid_party(world, k);
        if (!party.can || party.members.size() < 2) {
            k.raid = theft_code::kRaidStayed;
            continue;
        }
        world.record_event(event_kind::kRaidAnswer, k.house, k.thief,
                           theft_code::raid_answer_value(theft_code::kRaidYes, false, 1000, k.number));
        start_raid(world, k, today + 1, party, false);
    }
}

void ConflictSystem::resolve_raids(World& world) {
    const std::int64_t today = world.days_elapsed();
    std::erase_if(raids_, [today](const Raid& r) { return r.day < today; });
    const WarParams& w = neighbours_->war().params;
    const ConflictParams& p = data_.params;
    const std::span<const Person> all = world.people().all();
    for (Raid& r : raids_) {
        if (r.day != today || r.number == 0 || r.number > cases_.size()) continue;
        TheftCase& k = cases_[r.number - 1];
        k.raid = theft_code::kRaidWent;
        std::vector<PersonId> party;
        for (const PersonId id : r.members) {
            if (id >= 1 && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == settlement_ && !wounded(id)) party.push_back(id);
        }
        PersonId leader = std::find(party.begin(), party.end(), r.leader) != party.end() ? r.leader : party.empty() ? kNobody : party.front();
        // P1595: the raid keeps who really went (the parte names them).
        r.members = party;
        r.leader = leader;
        Conflict* c = k.conflict != 0 && conflicts_[k.conflict - 1].open() ? &conflicts_[k.conflict - 1] : nullptr;
        const std::array<std::int32_t, food_code::kSpecies> heads = raid_heads(world, k);
        std::uint8_t outcome = theft_code::kRaidClash;
        if (c == nullptr || total(heads) <= 0) {
            outcome = theft_code::kRaidNothing;
        } else if (party.size() < 2) {
            outcome = theft_code::kRaidNobody;
        }
        if (outcome != theft_code::kRaidClash) {
            world.record_event(event_kind::kRaid, outcome == theft_code::kRaidNobody ? kNobody : leader, k.thief,
                               theft_code::raid_value(outcome, r.ordered, static_cast<std::int32_t>(party.size()), k.number));
            continue;
        }
        Rng rng = world.stream(stream_key(kPurposeRaid, k.number, static_cast<std::uint64_t>(today) * 4 + kRaidDayDraw));
        // The cost even if it goes well: a weight more and the distrust.
        c->weight = static_cast<std::uint8_t>(std::min<std::int32_t>(conflict_code::kWeights, c->weight + 1));
        add_grudge(conflict_value::kNoNeighbour, k.thief, w.raid_distrust, today,
                   static_cast<std::int32_t>(rng.uniform_int(p.forget_light_years_min, p.forget_light_years_max)), c->id);
        recompute_distrust(today);
        const std::uint32_t cid = c->id;
        if (!rng.chance(w.raid_clash)) {
            world.record_event(event_kind::kRaid, leader, k.thief,
                               theft_code::raid_value(theft_code::kRaidGaveBack, r.ordered, static_cast<std::int32_t>(party.size()), k.number));
            return_heads(world, c, k.house, k.thief, heads);
            Conflict& back = conflicts_[cid - 1];
            if (back.open() && total(back.stolen()) == total(back.chased)) close(world, back, conflict_code::kRecovered);
            raid_trust(world, k, r.ordered, true, false, false);
            continue;
        }
        world.record_event(event_kind::kRaid, leader, k.thief,
                           theft_code::raid_value(theft_code::kRaidClash, r.ordered, static_cast<std::int32_t>(party.size()), k.number));
        // The strength of each side, as the chase's: ours with today's work
        // factor (the morning), theirs the castro's young men defending it.
        Fixed ours;
        for (const PersonId id : party) {
            Fixed f = hunting_strength(id);
            if (needs_ != nullptr) f = f * needs_->work_factor_today(world, id, agenda_code::kMorning);
            ours += f;
        }
        const std::int32_t defenders = raid_defenders(k.thief);
        const std::int32_t divisor = std::max(1, w.hunting_divisor);
        Fixed theirs;
        for (std::int32_t i = 0; i < defenders; ++i) {
            const std::int64_t level = rng.uniform_int(w.neighbour_hunting_min, w.neighbour_hunting_max);
            theirs += Fixed::one() + Fixed::from_raw(Fixed::from_int(static_cast<std::int32_t>(level)).raw() / divisor);
        }
        theirs = theirs * w.raid_defence;
        Chase fight;
        fight.theft_day = k.day;
        fight.origin = k.origin;
        fight.house = k.house;
        fight.neighbour = k.thief;
        fight.heads = heads;
        fight.thieves = static_cast<std::uint8_t>(defenders);
        fight.mode = chase_code::kGather;
        fight.delay = 1;
        fight.leader = leader;
        fight.members = party;
        std::int32_t back = 0;
        const std::size_t clash_event = world.events().size();
        raid_clash_ = true;
        const std::uint8_t yielded = clash(world, fight, c, ours, theirs, party, rng, back, false, Fixed::one());
        raid_clash_ = false;
        const std::span<const Event> log = world.events().events();
        const bool hurt = clash_event < log.size() && log[clash_event].kind == event_kind::kClash &&
                          chase_code::clash_ours_of(log[clash_event].value) > 0;
        raid_trust(world, k, r.ordered, yielded == chase_code::kTheirsYield, hurt, yielded != chase_code::kTheirsYield);
    }
}

// P1495 (conflictos.md §17.3.3): only for an 804 of the player, +5 to the
// house robbed if the cattle comes home and -2 to each other house if ours
// came back wounded. Event 48 with amount 0 (the trust alone, like the 900):
// the prestige applies it the next morning (its day ran before ours).
void ConflictSystem::raid_trust(World& world, const TheftCase& k, bool ordered, bool back, bool hurt, bool failed) {
    if (!ordered || prestige_ == nullptr || !prestige_->enabled_for(settlement_)) return;
    const PersonId house = current_house(world, k.house);
    if (house == kNobody) return;
    if (back) {
        world.record_event(event_kind::kPrestigeSpent, settlement_, house, event_kind::prestige_value(0, prestige_code::kRaidBack));
    }
    if (hurt) {
        world.record_event(event_kind::kPrestigeSpent, settlement_, house, event_kind::prestige_value(0, prestige_code::kRaidWounded));
    }
    if (failed) {  // P1598
        world.record_event(event_kind::kPrestigeSpent, settlement_, house, event_kind::prestige_value(0, prestige_code::kRaidFailed));
    }
}

std::int32_t ConflictSystem::raid_trust_back() const noexcept { return neighbours_->war().params.raid_trust_back; }
std::int32_t ConflictSystem::raid_trust_wounded() const noexcept { return neighbours_->war().params.raid_trust_wounded; }
std::int32_t ConflictSystem::raid_trust_failed() const noexcept { return neighbours_->war().params.raid_trust_failed; }

bool ConflictSystem::raid_state() const noexcept {
    return !raids_.empty() ||
           std::any_of(cases_.begin(), cases_.end(), [](const TheftCase& k) { return k.rain != 0 || k.raid != theft_code::kRaidNone; });
}

}  // namespace galsim
