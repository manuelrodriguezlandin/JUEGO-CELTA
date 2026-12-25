// Going to fetch the cattle from the thieves' castro (decision 0085 §3;
// conflictos.md §17.3.3; P1412, P1433; ADR 0063 §21.22): the order 804, its
// conditions (known, scale B, ir_su_castro_dias, once a case), the answer of
// the house robbed, the raid (they give it back or their castro defends it),
// its cost (a weight more, the distrust, their revenge), the house alone, Una
// vida and save and load.
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/prestige.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup defended(std::uint64_t seed, std::uint8_t mode = play_mode::kCommon, bool prestige = false) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.mode = mode;
    options.prestige = prestige;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts->defence_on());
    return setup;
}

OrderRequest order(const World& world, std::uint32_t kind, std::uint32_t target, std::int64_t p0, std::int64_t p1 = 0) {
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = kind;
    o.target = target;
    o.params[0] = p0;
    o.params[1] = p1;
    return o;
}

// A castro of scale B that exists this year.
std::uint8_t near_castro(const FoundingSetup& s) {
    const NeighbourData& nd = s.neighbours->neighbours();
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (nd.neighbours[n].kind != neighbour_code::kGroup && nd.neighbours[n].scale == conflict_scale::kB &&
            s.neighbours->exists(*s.world, n, s.world->date().year)) {
            return n;
        }
    }
    return neighbour_code::kCount;
}

// A house of the castro with a cow (the forced theft takes it).
PersonId house_with_cow(const FoundingSetup& s) {
    for (const HouseFood& h : s.food->houses(*s.world, s.founded)) {
        if (h.heads[food_code::kCattle].floor_int() >= 1) return h.house;
    }
    return kNobody;
}

// A theft forced tonight by a castro of scale B, nobody going after it, and
// then known (by the trail, or the beast seen: the test hook). The case number.
std::uint32_t known_case(FoundingSetup& s, bool proof) {
    const std::uint8_t thief = near_castro(s);
    const PersonId house = house_with_cow(s);
    if (thief == neighbour_code::kCount || house == kNobody) return 0;
    s.neighbours->force_theft_for_test(house, false, thief);
    s.world->step_days(1);  // the theft of tonight
    const TheftCase* k = nullptr;
    for (const TheftCase& c : s.conflicts->theft_cases()) {
        if (c.day == s.world->days_elapsed()) k = &c;
    }
    if (k == nullptr) return 0;
    const std::uint32_t number = k->number;
    // Nobody goes after them: the claim alone.
    (void)s.world->submit_order(order(*s.world, order_kind::kChase, house, chase_code::kLeave));
    s.world->step_days(1);
    const TheftCase& now = s.conflicts->theft_cases()[number - 1];
    if (proof && !now.proof && now.phase != theft_code::kClosed) {
        if (!s.conflicts->clue_for_test(*s.world, number, theft_code::kClueHerd, now.thief)) return 0;
    }
    const TheftCase& end = s.conflicts->theft_cases()[number - 1];
    return end.state == theft_code::kKnown ? number : 0;
}

}  // namespace

TEST_CASE("P1412: the 804 only with the culprit known, of scale B, within ir_su_castro_dias and once a case") {
    FoundingSetup s = defended(3);
    const std::uint32_t number = known_case(s, true);
    REQUIRE(number != 0);
    const TheftCase& k = s.conflicts->theft_cases()[number - 1];
    const std::int64_t today = s.world->days_elapsed();
    CHECK(s.conflicts->raid_block(*s.world, k, today + 1) == theft_code::kRaidCan);
    const std::int32_t days = s.neighbours->war().params.raid_days;
    CHECK(s.conflicts->raid_block(*s.world, k, k.day + days) == theft_code::kRaidCan);
    CHECK(s.conflicts->raid_block(*s.world, k, k.day + days + 1) == theft_code::kRaidLate);
    // Not known: accuse, not go (P1433).
    TheftCase unknown = k;
    unknown.state = theft_code::kSuspected;
    CHECK(s.conflicts->raid_block(*s.world, unknown, today + 1) == theft_code::kRaidNotKnown);
    // The party: the chase's, up to partida_max, two at least.
    const Chase party = s.conflicts->raid_party(*s.world, k);
    CHECK(party.can);
    CHECK(party.members.size() >= 2);
    CHECK(static_cast<std::int32_t>(party.members.size()) <= s.neighbours->war().params.party_max);
    CHECK(party.slots == 0b011);
    const Fixed yes = s.conflicts->raid_yes(*s.world, k, party);
    CHECK(yes >= Fixed::zero());
    CHECK(yes <= Fixed::one());
    std::int32_t heads = 0;
    for (const std::int32_t h : s.conflicts->raid_heads(*s.world, k)) heads += h;
    CHECK(heads > 0);
    // A wrong case number, or bad parameters: rejected.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, k.house, static_cast<std::int64_t>(number) + 50)) != kNoOrder);
    OrderRequest bad = order(*s.world, order_kind::kRaid, k.house, number);
    bad.params[1] = 1;
    REQUIRE(s.world->submit_order(bad) != kNoOrder);
    // The order itself: the house answers (event 127) and, if yes, goes the same day (128).
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, k.house, number)) != kNoOrder);
    s.world->step_days(1);
    std::int32_t rejected = 0;
    const Event* answer = nullptr;
    const Event* raid = nullptr;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        rejected += e.kind == event_kind::kOrderRejected && event_kind::order_kind_of(e.value) == order_kind::kRaid ? 1 : 0;
        if (e.kind == event_kind::kRaidAnswer) answer = &e;
        if (e.kind == event_kind::kRaid) raid = &e;
    }
    CHECK(rejected == 2);
    REQUIRE(answer != nullptr);
    CHECK(theft_code::number_of(answer->value) == number);
    CHECK(theft_code::raid_ordered_of(answer->value));
    const TheftCase& after = s.conflicts->theft_cases()[number - 1];
    CHECK(after.ordered);
    if (theft_code::raid_what_of(answer->value) == theft_code::kRaidYes) {
        REQUIRE(raid != nullptr);
        CHECK(after.raid == theft_code::kRaidWent);
        CHECK(theft_code::raid_went_of(raid->value) >= 2);
    } else {
        CHECK(raid == nullptr);
        CHECK(after.raid == theft_code::kRaidRefused);
    }
    // Once a case: a second 804 is not possible.
    CHECK(s.conflicts->raid_block(*s.world, after, s.world->days_elapsed() + 1) == theft_code::kRaidDone);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, k.house, number)) != kNoOrder);
    s.world->step_days(1);
    bool again = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        again = again || (e.kind == event_kind::kOrderRejected && event_kind::order_kind_of(e.value) == order_kind::kRaid &&
                          event_kind::order_reason_of(e.value) == order_reason::kNotPossible);
    }
    CHECK(again);
}

TEST_CASE("P1412: the raid with «Te siguen»: they give it back or defend it; a weight more, the distrust, their revenge") {
    std::int32_t gave = 0;
    std::int32_t clashes = 0;
    std::int32_t revenges = 0;
    for (std::uint64_t seed = 1; seed <= 16; ++seed) {
        FoundingSetup s = defended(seed, play_mode::kCommon, true);
        const std::uint32_t number = known_case(s, true);
        if (number == 0) continue;
        REQUIRE(s.prestige->set_test_rank(s.founded, prestige_code::kFollowed, 60));
        const TheftCase& k = s.conflicts->theft_cases()[number - 1];
        const Conflict* claim = s.conflicts->get(k.conflict);
        REQUIRE(claim != nullptr);
        REQUIRE(claim->open());
        const std::uint8_t weight = claim->weight;
        const std::uint32_t cid = claim->id;
        const std::size_t conflicts_before = s.conflicts->conflicts().size();
        REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, k.house, number)) != kNoOrder);
        s.world->step_days(1);
        const std::int64_t today = s.world->days_elapsed();
        // «Te siguen»: no errand, they go (the chance of yes said as 1000).
        const Event* raid = nullptr;
        for (const Event& e : s.world->events().between(today, today)) {
            if (e.kind == event_kind::kRaidAnswer) {
                CHECK(theft_code::raid_what_of(e.value) == theft_code::kRaidYes);
                CHECK(theft_code::raid_permille_of(e.value) == 1000);
            }
            if (e.kind == event_kind::kRaid) raid = &e;
        }
        REQUIRE(raid != nullptr);
        // The party was out the whole day with perseguir in «fuera».
        REQUIRE(!s.conflicts->raids().empty());
        const Raid& r = s.conflicts->raids().back();
        CHECK(r.day == today);
        CHECK(r.ordered);
        for (const PersonId m : r.members) CHECK(s.conflicts->party_slots(m, today) == 0b011);
        const std::uint8_t outcome = theft_code::raid_what_of(raid->value);
        const Conflict& c = s.conflicts->conflicts()[cid - 1];
        if (outcome == theft_code::kRaidNobody || outcome == theft_code::kRaidNothing) continue;
        CHECK(c.weight == std::min<std::uint8_t>(conflict_code::kWeights, static_cast<std::uint8_t>(weight + 1)));
        if (outcome == theft_code::kRaidGaveBack) {
            ++gave;
            CHECK_FALSE(c.open());
            CHECK(c.outcome == conflict_code::kRecovered);
        } else {
            REQUIRE(outcome == theft_code::kRaidClash);
            ++clashes;
            const Event* clash = nullptr;
            std::int32_t theirs = 0;
            for (const Event& e : s.world->events().between(today, today)) {
                if (e.kind == event_kind::kClash && e.object == k.thief) clash = &e;
            }
            REQUIRE(clash != nullptr);
            theirs = chase_code::clash_theirs_of(clash->value);
            bool revenge = false;
            for (std::size_t i = conflicts_before; i < s.conflicts->conflicts().size(); ++i) {
                const Conflict& o = s.conflicts->conflicts()[i];
                revenge = revenge || (o.cause == conflict_code::kCauseRevenge && o.neighbour == k.thief && !o.ours_complain);
            }
            CHECK(revenge == (theirs > 0));
            revenges += revenge ? 1 : 0;
            if (chase_code::clash_yielded_of(clash->value) == chase_code::kTheirsYield) CHECK_FALSE(c.open());
        }
        // The distrust su_castro_recelo even when it goes well.
        bool grudge = false;
        for (const Grudge& g : s.conflicts->grudges()) {
            grudge = grudge || (g.b == k.thief && g.from == today && g.amount == s.neighbours->war().params.raid_distrust);
        }
        CHECK(grudge);
    }
    MESSAGE("raids: " << gave << " given back, " << clashes << " clashes (" << revenges << " with their revenge)");
    CHECK(gave + clashes > 0);
}

TEST_CASE("P1495: an 804 of yours, +5 to the house robbed if the cattle comes home, -2 to the others if ours are hurt; nothing if it went alone") {
    const std::int32_t back_trust = 5;
    const std::int32_t hurt_trust = 2;
    std::int32_t backs = 0;
    std::int32_t hurts = 0;
    for (std::uint64_t seed = 1; seed <= 24; ++seed) {
        FoundingSetup s = defended(seed, play_mode::kCommon, true);
        REQUIRE(s.neighbours->war().params.raid_trust_back == back_trust);
        REQUIRE(s.neighbours->war().params.raid_trust_wounded == hurt_trust);
        const std::uint32_t number = known_case(s, true);
        if (number == 0) continue;
        REQUIRE(s.prestige->set_test_rank(s.founded, prestige_code::kFollowed, 60));
        const TheftCase& k = s.conflicts->theft_cases()[number - 1];
        const PersonId robbed = k.house;
        REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, robbed, number)) != kNoOrder);
        s.world->step_days(1);
        const std::int64_t day = s.world->days_elapsed();
        std::uint8_t outcome = 0xFF;
        bool came_back = false;
        bool hurt = false;
        bool said_back = false;
        bool said_hurt = false;
        for (const Event& e : s.world->events().between(day, day)) {
            if (e.kind == event_kind::kRaid) {
                outcome = theft_code::raid_what_of(e.value);
                came_back = came_back || outcome == theft_code::kRaidGaveBack;
            }
            if (e.kind == event_kind::kClash && e.object == k.thief) {
                came_back = came_back || chase_code::clash_yielded_of(e.value) == chase_code::kTheirsYield;
                hurt = hurt || chase_code::clash_ours_of(e.value) > 0;
            }
            if (e.kind == event_kind::kPrestigeSpent) {
                CHECK(event_kind::prestige_amount(e.value) == 0);
                said_back = said_back || event_kind::prestige_cause(e.value) == prestige_code::kRaidBack;
                said_hurt = said_hurt || event_kind::prestige_cause(e.value) == prestige_code::kRaidWounded;
            }
        }
        if (outcome == theft_code::kRaidNobody || outcome == theft_code::kRaidNothing) continue;
        CHECK(said_back == came_back);
        CHECK(said_hurt == hurt);
        // The prestige applies it the next morning.
        s.world->step_days(1);
        bool trust_back = false;
        std::int32_t trust_hurt = 0;
        for (const Event& e : s.world->events().between(day + 1, day + 1)) {
            if (e.kind != event_kind::kTrustChange) continue;
            const std::int32_t delta = event_kind::trust_delta(e.value);
            if (event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kRaidBack) {
                CHECK(delta > 0);
                CHECK(delta <= back_trust);
                CHECK(s.agenda->household_of(e.subject) == s.agenda->household_of(robbed));
                trust_back = true;
            }
            if (event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kRaidWounded) {
                CHECK(delta < 0);
                CHECK(delta >= -hurt_trust);
                CHECK(s.agenda->household_of(e.subject) != s.agenda->household_of(robbed));
                ++trust_hurt;
            }
        }
        CHECK(trust_back == came_back);
        if (!hurt) CHECK(trust_hurt == 0);
        backs += trust_back ? 1 : 0;
        hurts += trust_hurt > 0 ? 1 : 0;
    }
    MESSAGE("804 of yours: " << backs << " with the cattle home (+5), " << hurts << " with ours hurt (-2 to the others)");
    CHECK(backs > 0);
    CHECK(hurts > 0);
    // The house alone (no order): no trust of P1495.
    std::int32_t alone = 0;
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        FoundingSetup s = defended(seed, play_mode::kCommon, true);
        if (known_case(s, true) == 0) continue;
        s.world->step_days(4);
        for (const Event& e : s.world->events().events()) {
            alone += e.kind == event_kind::kRaid && !theft_code::raid_ordered_of(e.value) ? 1 : 0;
            if (e.kind == event_kind::kPrestigeSpent) {
                CHECK(event_kind::prestige_cause(e.value) != prestige_code::kRaidBack);
                CHECK(event_kind::prestige_cause(e.value) != prestige_code::kRaidWounded);
            }
            if (e.kind == event_kind::kTrustChange) {
                CHECK(event_kind::trust_cause_of(e.value) != event_kind::trust_cause::kRaidBack);
                CHECK(event_kind::trust_cause_of(e.value) != event_kind::trust_cause::kRaidWounded);
            }
        }
    }
    MESSAGE("raids alone with the command on: " << alone);
}

TEST_CASE("P1412: save and load the day of a raid and the day after; deterministic") {
    FoundingSetup a = defended(5, play_mode::kCommon, true);
    FoundingSetup b = defended(5, play_mode::kCommon, true);
    const std::uint32_t number = known_case(a, true);
    REQUIRE(number != 0);
    REQUIRE(known_case(b, true) == number);
    REQUIRE(a.prestige->set_test_rank(a.founded, prestige_code::kFollowed, 60));
    REQUIRE(b.prestige->set_test_rank(b.founded, prestige_code::kFollowed, 60));
    const PersonId house = a.conflicts->theft_cases()[number - 1].house;
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kRaid, house, number)) != kNoOrder);
    REQUIRE(b.world->submit_order(order(*b.world, order_kind::kRaid, house, number)) != kNoOrder);
    a.world->step_days(1);
    b.world->step_days(1);
    CHECK(a.world->state_hash() == b.world->state_hash());
    REQUIRE(!a.conflicts->raids().empty());
    CHECK(a.conflicts->theft_cases()[number - 1].raid == theft_code::kRaidWent);
    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    REQUIRE(systems.conflicts->raids().size() == a.conflicts->raids().size());
    CHECK(systems.conflicts->raids().back() == a.conflicts->raids().back());
    CHECK(systems.conflicts->theft_cases()[number - 1] == a.conflicts->theft_cases()[number - 1]);
    a.world->step_days(1);
    loaded.step_days(1);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(a.conflicts->raids().empty());  // the day after, the raid of yesterday is gone
    a.world->step_days(100);
    loaded.step_days(100);
    b.world->step_days(101);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(b.world->state_hash() == a.world->state_hash());
}

TEST_CASE("P1412: without the player only a bold house with proof goes, once a case, the next day; RP3's switch turns it off") {
    std::int32_t alone = 0;
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        FoundingSetup s = defended(seed);
        FoundingSetup off = defended(seed);
        off.conflicts->set_raids_alone(false);
        const std::uint32_t number = known_case(s, true);
        if (number == 0 || known_case(off, true) != number) continue;
        s.world->step_days(3);
        off.world->step_days(3);
        for (const Event& e : s.world->events().between(s.world->days_elapsed() - 4, s.world->days_elapsed())) {
            if (e.kind != event_kind::kRaidAnswer) continue;
            ++alone;
            CHECK_FALSE(theft_code::raid_ordered_of(e.value));
            const TheftCase* k = s.conflicts->theft_case(theft_code::number_of(e.value));
            REQUIRE(k != nullptr);
            CHECK(k->proof);
            CHECK(k->raid == theft_code::kRaidWent);
            bool went = false;
            for (const Event& f : s.world->events().between(e.day + 1, e.day + 1)) went = went || f.kind == event_kind::kRaid;
            CHECK(went);
        }
        for (const Event& e : off.world->events().events()) CHECK(e.kind != event_kind::kRaidAnswer);
        // Once a case: the draw is not repeated (a house not bold never draws).
        s.world->step_days(20);
        std::int32_t answers = 0;
        for (const Event& e : s.world->events().events()) answers += e.kind == event_kind::kRaidAnswer ? 1 : 0;
        CHECK(answers <= 1);
    }
    MESSAGE("raids without the player: " << alone);
}

TEST_CASE("P1412: in Una vida the 804 is not the player's") {
    FoundingSetup s = defended(3, play_mode::kLife);
    const std::uint32_t number = known_case(s, true);
    if (number == 0) return;
    const TheftCase& k = s.conflicts->theft_cases()[number - 1];
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kRaid, k.house, number)) != kNoOrder);
    s.world->step_days(1);
    bool vetoed = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        vetoed = vetoed || (e.kind == event_kind::kOrderRejected && event_kind::order_kind_of(e.value) == order_kind::kRaid &&
                            event_kind::order_reason_of(e.value) == order_reason::kNotInMode);
    }
    CHECK(vetoed);
}

TEST_CASE("P1412, U3c: the case keeps the rain of the night and of the morning apart") {
    std::int32_t night = 0;
    std::int32_t morning = 0;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        FoundingSetup s = defended(seed);
        s.world->step_days(6 * 365);
        for (const TheftCase& k : s.conflicts->theft_cases()) {
            CHECK((k.rain != 0) == k.night_rain);
            night += (k.rain & theft_code::kRainNight) != 0 ? 1 : 0;
            morning += (k.rain & theft_code::kRainMorning) != 0 ? 1 : 0;
            // What the case is of: never more than what was taken.
            std::int32_t heads = 0;
            for (const std::int32_t h : ConflictSystem::case_heads(*s.world, k)) heads += h;
            CHECK(heads > 0);
        }
    }
    MESSAGE("rain the night " << night << ", the morning after " << morning);
    CHECK(night > 0);
    CHECK(morning > 0);
}
