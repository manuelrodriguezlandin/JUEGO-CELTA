#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;
using Heads = std::array<std::int32_t, food_code::kSpecies>;

FoundingSetup founding(std::uint64_t seed, bool conflicts = true, bool neighbours = true) {
    FoundingOptions options;
    options.neighbours = neighbours;
    options.conflicts = conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts != nullptr);
    return setup;
}

// What a closed theft from us must have given back (P711): what the party
// brought back (4a, P763) and, of what was still missing, all or half.
Heads expected_back(const ConflictData& data, const Conflict& c) {
    Heads out = c.chased;
    const Heads stolen = c.stolen();
    for (std::size_t k = 0; k < out.size(); ++k) {
        const std::int32_t missing = stolen[k] - c.chased[k];
        if (c.outcome == conflict_code::kAgreement || c.outcome == conflict_code::kCompensation ||
            c.outcome == conflict_code::kRecovered) {
            out[k] += missing;
        }
        if (c.outcome == conflict_code::kFight) {
            const Fixed share = Fixed::from_int(missing) * data.params.fight_returned;
            out[k] += static_cast<std::int32_t>((share.raw() + Fixed::one().raw() - 1) >> Fixed::kFracBits);
        }
    }
    return out;
}

}  // namespace

TEST_CASE("Conflicts: off by default, without state; the neighbours as before") {
    FoundingSetup off = founding(11, false);
    CHECK_FALSE(off.conflicts->enabled());
    CHECK_FALSE(off.conflicts->has_state());
    // The neighbours with the conflicts off are the neighbours of stage 2.
    FoundingSetup bare = founding(11, false);
    bare.neighbours->set_conflicts(nullptr);
    bare.food->set_conflicts(nullptr);
    off.world->step_days(3 * 365);
    bare.world->step_days(3 * 365);
    CHECK(off.world->state_hash() == bare.world->state_hash());
    for (const Event& e : off.world->events().events()) {
        CHECK(e.kind != event_kind::kConflictOpened);
    }
    // Without the neighbours only the causes inside (3b, ADR 0063 §12).
    FoundingSetup none = founding(11, true, false);
    REQUIRE(none.conflicts->enabled());
    none.world->step_days(3 * 365);
    for (const Conflict& c : none.conflicts->conflicts()) {
        CHECK(c.cause != conflict_code::kCauseTheft);
        CHECK(c.cause != conflict_code::kCauseRevenge);
    }
}

TEST_CASE("Conflicts: every theft opens one the morning after, traced to its event (CF5, P665)") {
    FoundingSetup s = founding(5);
    REQUIRE(s.conflicts->enabled());
    s.world->step_days(6 * 365);
    const ConflictSystem& cs = *s.conflicts;
    const std::span<const Event> log = s.world->events().events();
    REQUIRE(!cs.conflicts().empty());
    std::size_t thefts = 0;
    for (const Conflict& c : cs.conflicts()) {
        REQUIRE(c.origin >= 0);
        REQUIRE(static_cast<std::size_t>(c.origin) < log.size());
        const Event& origin = log[static_cast<std::size_t>(c.origin)];
        if (c.cause == conflict_code::kCauseTheft) {
            ++thefts;
            CHECK(origin.kind == event_kind::kCattleTheft);
            // 0085: dropped and then the beast seen, the claim opens again with
            // the same origin, later (seed 5 reaches it since P1434).
            bool again = false;
            for (const Conflict& j : cs.conflicts()) {
                if (j.id < c.id && j.cause == conflict_code::kCauseTheft && j.origin == c.origin) again = true;
            }
            if (again) CHECK(c.opened > origin.day + 1);
            else CHECK(c.opened == origin.day + 1);
            CHECK(origin.object == c.neighbour);
            const TheftValue v = TheftValue::unpack(origin.value);
            CHECK(c.weight == (v.heads() == 1 && v.cattle == 0 ? 2 : 3));
        } else if (c.cause != conflict_code::kCauseRevenge) {
            // 3b: a cause inside, from its grievance (67) or, the insults,
            // from the fight that closed another (54).
            CHECK((origin.kind == event_kind::kGrievance ||
                   (c.cause == conflict_code::kCauseInsults && origin.kind == event_kind::kConflictClosed)));
            CHECK(c.opened >= origin.day);
        } else if (c.life) {
            // 4a (P771): a violent death opens a conflict of weight 4, or joins one.
            // Our dead (kDeath), or theirs: the clash (64) or the wound of a fight (57).
            CHECK((origin.kind == event_kind::kDeath || origin.kind == event_kind::kClash ||
                   origin.kind == event_kind::kWound));
            CHECK(c.weight == conflict_code::kWeights);
        } else if (origin.kind == event_kind::kClash) {
            // 4a (P715): their wounded in a clash with a party are owed a revenge.
            CHECK(c.weight >= 3);
        } else {
            CHECK(origin.kind == event_kind::kConflictClosed);
            CHECK(conflict_value::outcome_of(origin.value) == conflict_code::kFight);
            CHECK(c.weight >= 3);
            REQUIRE(c.parent >= 1);
            CHECK(cs.get(c.parent)->chain + 1 == c.chain);
        }
        if (!c.open()) {
            CHECK(c.closed >= c.opened);
            CHECK(c.outcome < conflict_code::kOutcomes);
            // Setting aside and leaving only in A (3b).
            if (!c.inside()) {
                CHECK(c.outcome != conflict_code::kShunning);
                CHECK(c.outcome != conflict_code::kLeaves);
            }
            CHECK(c.outcome != conflict_code::kChallenge);
            CHECK(c.outcome != conflict_code::kSettled);
            if (c.scale == conflict_scale::kC) CHECK(c.outcome != conflict_code::kOath);
        }
    }
    CHECK(thefts > 0);
    // At most conflictos_abiertos_max open at once between the same parties (P714, CF12).
    std::array<std::int32_t, neighbour_code::kCount> open{};
    for (const Conflict& c : cs.conflicts()) {
        if (c.open() && c.house != kNobody && !c.inside()) ++open[c.neighbour];
    }
    for (const std::int32_t n : open) CHECK(n <= s.neighbours->neighbours().params.open_conflicts_max);
}

TEST_CASE("Conflicts: what each outcome moves (P711, P715, P721, P750)") {
    std::size_t returned = 0;
    std::size_t paid = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        FoundingSetup s = founding(seed);
        s.world->step_days(8 * 365);
        const ConflictData& data = s.conflicts->data();
        for (const Conflict& c : s.conflicts->conflicts()) {
            if (c.open()) continue;
            if (c.cause == conflict_code::kCauseTheft && c.house != kNobody) {
                // Never more than was stolen; the offence's head apart, fixed (Iria).
                CHECK(c.returned == expected_back(data, c));
                const std::int32_t offence = c.offence[0] + c.offence[1] + c.offence[2] + c.offence[3];
                CHECK(offence == (c.outcome == conflict_code::kCompensation ? data.params.offence_small_heads : 0));
                CHECK(c.offence[food_code::kCattle] == 0);
                returned += c.returned[0] + c.returned[1] + c.returned[2] > 0 ? 1U : 0U;
            }
            // A conflict of a life (P771) pays cows by its own rule: not this one.
            if (c.cause == conflict_code::kCauseRevenge && c.house != kNobody && !c.ours_complain && !c.life) {
                // P750: venganza_pago_menores small heads (sheep, then goats), never a cow.
                const std::int32_t owed = c.outcome == conflict_code::kCompensation ? data.params.revenge_small_heads : 0;
                CHECK(c.paid[food_code::kCattle] == 0);
                CHECK(c.paid[food_code::kPig] == 0);
                CHECK(c.paid[food_code::kSheep] + c.paid[food_code::kGoat] + c.missing == owed);
                paid += c.outcome == conflict_code::kCompensation ? 1U : 0U;
            }
        }
    }
    CHECK(returned > 0);
    MESSAGE("revenges paid: " << paid);
}

TEST_CASE("Conflicts: the heads come back to the house the next morning") {
    bool seen = false;
    for (std::uint64_t seed = 1; seed <= 12 && !seen; ++seed) {
        FoundingSetup s = founding(seed);
        World& world = *s.world;
        const std::vector<HouseFood> houses = s.food->houses(world, s.founded);
        REQUIRE(!houses.empty());
        const PersonId house = houses.front().house;
        // A test theft that nobody stole: the house gets back what the outcome
        // says, the morning after it closes.
        const std::uint32_t id = s.conflicts->open_test_conflict(world, conflict_code::kCauseTheft, house,
                                                                 neighbour_code::kMeira, conflict_value::kNoNeighbour,
                                                                 true, 3, Heads{2, 0, 0, 0}, true);
        REQUIRE(id >= 1);
        CHECK(s.conflicts->open_with(neighbour_code::kMeira) >= 1);
        while (s.conflicts->get(id)->open()) {
            world.step_days(1);
            REQUIRE(world.days_elapsed() < s.start_day + 400);
        }
        const Conflict c = *s.conflicts->get(id);
        if (c.returned[food_code::kCattle] == 0) continue;
        seen = true;
        const auto cattle = [&]() {
            for (const HouseFood& h : s.food->houses(world, s.founded)) {
                for (const PersonId m : h.members) {
                    if (m == house) return h.heads[food_code::kCattle].raw();
                }
            }
            return std::int64_t{0};
        };
        const std::int64_t before = cattle();
        world.step_days(1);
        const std::int64_t after = cattle();
        // The herd moves for other reasons too (slaughter, births): only the jump.
        CHECK(after - before >= Fixed::from_int(c.returned[food_code::kCattle]).raw() - Fixed::one().raw() / 2);
    }
    CHECK(seen);
}

TEST_CASE("Conflicts: a third one with the same neighbour joins the oldest (P714)") {
    FoundingSetup s = founding(4);
    World& world = *s.world;
    const PersonId house = s.food->houses(world, s.founded).front().house;
    const auto open = [&](std::int32_t cattle) {
        return s.conflicts->open_test_conflict(world, conflict_code::kCauseTheft, house, neighbour_code::kXinzo,
                                               conflict_value::kNoNeighbour, true, 2, Heads{cattle, 0, 0, 0}, false);
    };
    const std::uint32_t a = open(1);
    const std::uint32_t b = open(1);
    REQUIRE(a >= 1);
    REQUIRE(b == a + 1);
    CHECK(open(2) == 0);
    CHECK(s.conflicts->get(a)->stolen()[food_code::kCattle] == 3);
    CHECK(s.conflicts->open_with(neighbour_code::kXinzo) == 2);
    // Between two neighbours, the same.
    const std::uint32_t p = s.conflicts->open_test_conflict(world, conflict_code::kCauseTheft, kNobody,
                                                            neighbour_code::kMeira, neighbour_code::kMontesandeu, true,
                                                            3, Heads{}, false);
    REQUIRE(p >= 1);
    CHECK(s.conflicts->pair_open(neighbour_code::kMeira, neighbour_code::kMontesandeu));
    CHECK(s.conflicts->pair_open(neighbour_code::kMontesandeu, neighbour_code::kMeira));
}

TEST_CASE("Conflicts: the step weights follow the moments") {
    FoundingSetup s = founding(4);
    World& world = *s.world;
    const PersonId house = s.food->houses(world, s.founded).front().house;
    const std::uint32_t id = s.conflicts->open_test_conflict(world, conflict_code::kCauseTheft, house,
                                                             neighbour_code::kOutsideCoast,
                                                             conflict_value::kNoNeighbour, true, 3, Heads{1, 0, 0, 0},
                                                             true);
    REQUIRE(id >= 1);
    const Conflict& c = *s.conflicts->get(id);
    CHECK(c.scale == conflict_scale::kC);
    const auto w = s.conflicts->step_weights(world, c);
    CHECK(w[conflict_code::kFadeAway] > Fixed::zero());
    CHECK(w[conflict_code::kFight] > Fixed::zero());
    CHECK(w[conflict_code::kOath] == Fixed::zero());  // with witnesses, and C has none
    CHECK(w[conflict_code::kShunning] == Fixed::zero());
    CHECK(w[conflict_code::kChallenge] == Fixed::zero());
}

TEST_CASE("Conflicts: same seed, same world; save, load and continue is identical with open conflicts") {
    FoundingSetup a = founding(9);
    FoundingSetup b = founding(9);
    const auto any_open = [](const ConflictSystem& cs) {
        for (const Conflict& c : cs.conflicts()) {
            if (c.open()) return true;
        }
        return false;
    };
    for (int d = 0; d < 8 * 365 && !(any_open(*a.conflicts) && a.conflicts->conflicts().size() >= 3); ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
    }
    REQUIRE(any_open(*a.conflicts));
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.conflicts->state_hash() == b.conflicts->state_hash());

    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    loaded.step_days(3);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        CHECK(systems.conflicts->open_with(n) == a.conflicts->open_with(n));
        CHECK(systems.conflicts->distrust_us(n) == a.conflicts->distrust_us(n));
    }
    a.world->step_days(3 * 365);
    loaded.step_days(3 * 365);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.conflicts->state_hash() == a.conflicts->state_hash());
    CHECK(systems.neighbours->state_hash() == a.neighbours->state_hash());
}

TEST_CASE("Conflicts: distrust fades in a straight line and adds up to 100 (P713)") {
    FoundingSetup s = founding(2);
    s.world->step_days(10 * 365);
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        CHECK(s.conflicts->distrust_us(n) >= 0);
        CHECK(s.conflicts->distrust_us(n) <= 100);
        for (std::uint8_t m = 0; m < neighbour_code::kCount; ++m) {
            CHECK(s.conflicts->distrust_pair(n, m) == s.conflicts->distrust_pair(m, n));
        }
    }
    for (const Grudge& g : s.conflicts->grudges()) {
        CHECK(g.until > s.world->days_elapsed() - 31);
        CHECK(g.amount > 0);
    }
}

// ---- 3b, the causes inside (ADR 0063 §12) ----

namespace {

// Two houses of the founded castro (lowest member each), the first two.
std::pair<PersonId, PersonId> two_houses(const FoundingSetup& s) {
    const std::vector<HouseFood> houses = s.food->houses(*s.world, s.founded);
    REQUIRE(houses.size() >= 2);
    return {houses[0].house, houses[1].house};
}

}  // namespace

TEST_CASE("Conflicts 3b: the causes inside open from their grievance, the same with the same seed") {
    FoundingSetup a = founding(21, true, false);
    FoundingSetup b = founding(21, true, false);
    a.world->step_days(4 * 365);
    b.world->step_days(4 * 365);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.conflicts->state_hash() == b.conflicts->state_hash());
    const std::span<const Event> log = a.world->events().events();
    std::size_t inside = 0;
    for (const Conflict& c : a.conflicts->conflicts()) {
        REQUIRE(c.origin >= 0);
        const Event& origin = log[static_cast<std::size_t>(c.origin)];
        if (origin.kind == event_kind::kGrievance) ++inside;
        if (c.inside()) {
            CHECK(c.house != kNobody);
            CHECK(c.accused != kNobody);
            CHECK(c.house != c.accused);
        }
    }
    CHECK(inside > 0);
}

TEST_CASE("Conflicts E2c: an overdue debt opens a «trabajo» conflict the next morning (P1073, E-M20)") {
    FoundingSetup s = founding(23, true, false);
    s.world->step_days(40);
    const auto [owed, owes] = two_houses(s);
    // The food writes the event 93 with the weight in the first field.
    s.world->record_event(event_kind::kDebtOverdue, owes, owed, loan_value::pack(500000, 2));
    const std::size_t before = s.conflicts->conflicts().size();
    s.world->step_days(1);
    const Conflict* found = nullptr;
    for (std::size_t i = before; i < s.conflicts->conflicts().size(); ++i) {
        const Conflict& c = s.conflicts->conflicts()[i];
        if (c.cause == conflict_code::kCauseWork && c.site == conflict_value::kSiteDebt) found = &c;
    }
    REQUIRE(found != nullptr);  // weight 2 always complains
    CHECK(found->inside());
    CHECK(found->weight == 2);
    CHECK(found->house == owed);
    CHECK(found->accused == owes);
    // Saved and loaded with the conflict open, the same world.
    const std::vector<std::byte> save = s.world->save();
    FoundingSetup c = founding(23, true, false);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    s.world->step_days(60);
    c.world->step_days(60);
    CHECK(c.world->state_hash() == s.world->state_hash());
}

TEST_CASE("Conflicts 3b: set aside a year, and back (P728)") {
    FoundingSetup s = founding(22, true, false);
    World& world = *s.world;
    world.step_days(1);
    const auto [house, accused] = two_houses(s);
    const std::uint32_t id =
        s.conflicts->open_test_house_conflict(world, conflict_code::kCauseWork, house, accused, 2, true);
    REQUIRE(id >= 1);
    REQUIRE(s.conflicts->close_test_conflict(world, id, conflict_code::kShunning));
    CHECK(s.conflicts->set_aside(accused));
    CHECK_FALSE(s.conflicts->set_aside(house));
    REQUIRE(s.conflicts->set_aside_houses().size() == 1);
    const std::int64_t until = s.conflicts->set_aside_houses().front().until;
    CHECK(until == world.days_elapsed() + s.conflicts->data().params.shunning_days);
    bool set = false;
    for (const Event& e : world.events().events()) {
        if (e.kind == event_kind::kSetAside && e.value == 1 && e.object == id) set = true;
    }
    CHECK(set);
    // Saved and loaded while set aside, it goes on the same.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 7;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(systems.conflicts->set_aside(accused));
    world.step_days(400);
    loaded.step_days(400);
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK_FALSE(s.conflicts->set_aside(accused));
    bool back = false;
    for (const Event& e : world.events().events()) {
        if (e.kind == event_kind::kSetAside && e.value == 0 && e.object == id) {
            back = true;
            CHECK(e.day == until);
        }
    }
    CHECK(back);
}

TEST_CASE("Conflicts 3b: a house that leaves goes to Alto do Castro with its herd (P729)") {
    bool seen = false;
    for (std::uint64_t seed = 30; seed < 40 && !seen; ++seed) {
        FoundingSetup s = founding(seed, true, false);
        World& world = *s.world;
        world.step_days(1);
        const auto [house, accused] = two_houses(s);
        const std::uint32_t id =
            s.conflicts->open_test_house_conflict(world, conflict_code::kCauseInsults, house, accused, 3, true);
        REQUIRE(id >= 1);
        REQUIRE(s.conflicts->close_test_conflict(world, id, conflict_code::kLeaves));
        const Conflict c = *s.conflicts->get(id);
        if (c.outcome != conflict_code::kLeaves) {
            CHECK(c.outcome == conflict_code::kBreak);  // could not: a break
            continue;
        }
        seen = true;
        std::vector<PersonId> moved;
        for (const Event& e : world.events().events()) {
            if (e.kind != event_kind::kMove || e.day != world.days_elapsed()) continue;
            if (event_kind::move_reason_of(e.value) != event_kind::move_reason::kConflict) continue;
            CHECK(e.object == s.mother);
            CHECK(world.people().find(e.subject)->home == s.mother);
            moved.push_back(e.subject);
        }
        REQUIRE(!moved.empty());
        const std::int64_t day = world.days_elapsed();
        world.step_days(2);
        // The food takes their herd out with them the next morning.
        for (const Event& e : world.events().events()) {
            if (e.kind == event_kind::kHerdDowry && e.day > day) {
                CHECK(std::find(moved.begin(), moved.end(), e.subject) != moved.end());
                CHECK(herd_value::how(e.value) == herd_value::kLeft);
            }
        }
        for (const HouseFood& h : s.food->houses(world, s.founded)) {
            for (const PersonId m : h.members) CHECK(std::find(moved.begin(), moved.end(), m) == moved.end());
        }
    }
    CHECK(seen);
}

TEST_CASE("Conflicts 3b: in Una vida the led person's house never leaves") {
    FoundingOptions options;
    options.conflicts = true;
    options.mode = play_mode::kLife;
    FoundingSetup s = create_founding(31, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(s, s.error);
    World& world = *s.world;
    PersonId led = kNobody;
    for (const PersonId id : world.people().living()) {
        if (world.people().find(id)->home == s.founded && s.life->can_lead(world, id)) {
            led = id;
            break;
        }
    }
    REQUIRE(led != kNobody);
    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = order_kind::kPersonLead;
    r.target = led;
    REQUIRE(world.submit_order(r) != kNoOrder);
    world.step_days(1);
    REQUIRE(s.life->led() == led);
    const std::vector<HouseFood> houses = s.food->houses(world, s.founded);
    PersonId mine = kNobody;
    PersonId other = kNobody;
    for (const HouseFood& h : houses) {
        if (std::find(h.members.begin(), h.members.end(), led) != h.members.end()) {
            mine = h.house;
        } else if (other == kNobody) {
            other = h.house;
        }
    }
    REQUIRE(mine != kNobody);
    REQUIRE(other != kNobody);
    for (const auto& [a, b] : {std::pair{mine, other}, std::pair{other, mine}}) {
        const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseInsults, a, b, 3, true);
        REQUIRE(id >= 1);
        REQUIRE(s.conflicts->close_test_conflict(world, id, conflict_code::kLeaves));
        CHECK(world.people().find(led)->home == s.founded);
    }
}

// ---- QA 1 of 3b (ADR 0063 §18) ----

TEST_CASE("Conflicts QA 3b: «se va» needs the ladder, a fact between the two houses (P800, P934-P936)") {
    FoundingSetup s = founding(32, true, false);
    World& world = *s.world;
    world.step_days(1);
    const auto [house, accused] = two_houses(s);
    const ConflictParams& p = s.conflicts->data().params;
    const auto ladder = [&](std::int64_t day, bool ripe) { return s.conflicts->ladder_of(house, accused, day, ripe).kind; };
    const auto open = [&](std::uint8_t cause, PersonId a, PersonId b) {
        const std::uint32_t id = s.conflicts->open_test_house_conflict(world, cause, a, b, 3, true);
        REQUIRE(id >= 1);
        return id;
    };
    const std::int64_t d = world.days_elapsed();
    const std::int64_t window = static_cast<std::int64_t>(p.ladder_years) * kDaysPerYear;
    // The first year: no «se va», whatever the pair has behind it.
    const std::uint32_t first = open(conflict_code::kCauseInsults, house, accused);
    CHECK_FALSE(s.conflicts->leave_ladder(world, *s.conflicts->get(first)));
    CHECK(s.conflicts->step_weights(world, *s.conflicts->get(first))[conflict_code::kLeaves] == Fixed::zero());
    // One fight is the quarrel of a day: no ladder.
    REQUIRE(s.conflicts->close_test_conflict(world, first, conflict_code::kFight));
    CHECK(ladder(d, false) == ladder_kind::kNone);
    CHECK(ladder(d + 400, true) == ladder_kind::kNone);
    // A set-aside of another conflict, in the other sense: two steps, shown at
    // once, counted for the leaving only from se_va_escalera_dias_min on and
    // up to se_va_escalera_anios.
    const std::uint32_t second = open(conflict_code::kCauseBorders, accused, house);
    REQUIRE(s.conflicts->close_test_conflict(world, second, conflict_code::kShunning));
    CHECK(ladder(d, false) == ladder_kind::kTwoSteps);
    CHECK(ladder(d + p.ladder_min_days - 1, true) == ladder_kind::kNone);
    CHECK(ladder(d + p.ladder_min_days, true) == ladder_kind::kTwoSteps);
    CHECK(s.conflicts->ladder_of(house, accused, d + p.ladder_min_days, true).last_step == d);
    CHECK(ladder(d + window, true) == ladder_kind::kTwoSteps);
    CHECK(ladder(d + window + 1, true) == ladder_kind::kNone);
    CHECK(s.conflicts->ladder_of(house, accused, d + 100, true, second).kind == ladder_kind::kNone);  // not itself
    // A break wins; still the first year of the castro, so no «se va».
    const std::uint32_t third = open(conflict_code::kCauseWork, house, accused);
    REQUIRE(s.conflicts->close_test_conflict(world, third, conflict_code::kBreak));
    CHECK(ladder(d, false) == ladder_kind::kBreak);
    Conflict probe;
    probe.id = 0xFFFFFF;
    probe.scale = conflict_scale::kA;
    probe.cause = conflict_code::kCauseTrespass;
    probe.house = house;
    probe.accused = accused;
    CHECK_FALSE(s.conflicts->leave_ladder(world, probe));
    // Making peace closes the ladder: the steps before it no longer count.
    const std::uint32_t fourth = open(conflict_code::kCauseTrespass, house, accused);
    REQUIRE(s.conflicts->close_test_conflict(world, fourth, conflict_code::kAgreement));
    CHECK(ladder(d, false) == ladder_kind::kNone);
    CHECK(ladder(d + 100, true) == ladder_kind::kNone);
    CHECK(s.conflicts->ladder_of(house, accused, d, false, fourth).kind == ladder_kind::kBreak);
    // After the first year, a break and se_va_escalera_dias_min: «se va» can be drawn.
    world.step_days(p.leave_from_days);
    const std::uint32_t fifth = open(conflict_code::kCauseInsults, house, accused);
    REQUIRE(s.conflicts->close_test_conflict(world, fifth, conflict_code::kBreak));
    CHECK_FALSE(s.conflicts->leave_ladder(world, probe));  // still hot
    world.step_days(p.ladder_min_days);
    REQUIRE(s.conflicts->ladder_of(house, accused, world.days_elapsed(), true).kind == ladder_kind::kBreak);
    CHECK(s.conflicts->leave_ladder(world, probe));
    // A pair without the ladder never leaves, even after the first year.
    const std::vector<HouseFood> houses = s.food->houses(world, s.founded);
    REQUIRE(houses.size() >= 3);
    bool found = false;
    for (const HouseFood& h : houses) {
        for (const HouseFood& o : houses) {
            if (found || h.house >= o.house || s.conflicts->ladder_of(h.house, o.house, world.days_elapsed(), true).open()) continue;
            probe.house = h.house;
            probe.accused = o.house;
            found = true;
        }
    }
    REQUIRE(found);
    CHECK_FALSE(s.conflicts->leave_ladder(world, probe));
}

TEST_CASE("Conflicts QA 3b: the leaving announced (P942-P946); cut by a peace, a leaving, saved and loaded") {
    FoundingSetup s = founding(32, true, false);
    World& world = *s.world;
    world.step_days(1);
    ConflictSystem& cs = *s.conflicts;
    const std::vector<HouseFood> houses = s.food->houses(world, s.founded);
    REQUIRE(houses.size() >= 4);
    const PersonId h0 = houses[0].house;
    const PersonId h1 = houses[1].house;
    const PersonId h2 = houses[2].house;
    const PersonId h3 = houses[3].house;
    const auto close_as = [&](PersonId a, PersonId b, std::uint8_t outcome) {
        const std::uint32_t id = cs.open_test_house_conflict(world, conflict_code::kCauseWork, a, b, 3, true);
        REQUIRE(id >= 1);
        REQUIRE(cs.close_test_conflict(world, id, outcome));
    };
    const auto last_warning = [&]() -> const Event* {
        const Event* last = nullptr;
        for (const Event& e : world.events().events()) last = e.kind == event_kind::kLeaveWarning ? &e : last;
        return last;
    };
    // No ladder, no warning.
    CHECK_FALSE(cs.warn_test(world, h0, h1));
    CHECK(cs.leave_warnings().empty());
    // A break: the house that would go talks of leaving (one at a time).
    close_as(h0, h1, conflict_code::kBreak);
    REQUIRE(cs.warn_test(world, h0, h1));
    REQUIRE(cs.leave_warnings().size() == 1);
    const LeaveWarning w = cs.leave_warnings().front();
    CHECK(((w.house == h0 && w.other == h1) || (w.house == h1 && w.other == h0)));
    CHECK(w.kind == ladder_kind::kBreak);
    CHECK(w.number == 1);
    const Event* warned = last_warning();
    REQUIRE(warned != nullptr);
    CHECK(conflict_value::warning_phase(warned->value) == conflict_value::kWarned);
    CHECK(warned->subject == w.house);
    CHECK(warned->object == w.other);
    CHECK(cs.leave_warning_of(world, w.members.front()) != nullptr);
    CHECK(cs.leave_warning_of(world, w.others.front()) == nullptr);
    CHECK_FALSE(cs.warn_test(world, h0, h1));
    // P944: a peace between them cuts it (and closes the ladder).
    close_as(h1, h0, conflict_code::kAgreement);
    CHECK(cs.leave_warnings().empty());
    REQUIRE(last_warning() != nullptr);
    CHECK(conflict_value::warning_phase(last_warning()->value) == conflict_value::kWarnPeace);
    CHECK_FALSE(cs.warn_test(world, h0, h1));
    // Two steps again (two set-asides: a fight's wounds could keep someone in
    // bed; the day after the peace, which wipes its own day), and this time
    // the house leaves at the end of its warning.
    world.step_days(1);
    close_as(h0, h1, conflict_code::kShunning);
    close_as(h1, h0, conflict_code::kShunning);
    REQUIRE(cs.warn_test(world, h0, h1));
    const LeaveWarning w2 = cs.leave_warnings().front();
    CHECK(w2.kind == ladder_kind::kTwoSteps);
    CHECK(w2.number == 2);
    REQUIRE(cs.end_warning_test(world, w2.members.front(), true));
    CHECK(cs.leave_warnings().empty());
    REQUIRE(last_warning() != nullptr);
    CHECK(conflict_value::warning_phase(last_warning()->value) == conflict_value::kWarnLeft);
    for (const PersonId q : w2.members) CHECK(world.people().find(q)->home == cs.old_castro());
    for (const PersonId q : w2.others) CHECK(world.people().find(q)->home == s.founded);
    // Saved and loaded with a live warning (the fifth part), it goes on the
    // same through the next first day of a season, when the warning ends.
    close_as(h2, h3, conflict_code::kBreak);
    REQUIRE(cs.warn_test(world, h2, h3));
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 7;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    REQUIRE(systems.conflicts->leave_warnings().size() == 1);
    for (int d = 0; d < 100 && !cs.leave_warnings().empty(); ++d) {
        world.step_days(1);
        loaded.step_days(1);
    }
    CHECK(cs.leave_warnings().empty());
    CHECK(systems.conflicts->leave_warnings().empty());
    CHECK(loaded.state_hash() == world.state_hash());
    REQUIRE(last_warning() != nullptr);
    const std::uint8_t phase = conflict_value::warning_phase(last_warning()->value);
    CHECK((phase == conflict_value::kWarnLeft || phase == conflict_value::kWarnDropped));
    // The warning count lives on in the save once there was one.
    const std::vector<std::byte> save2 = world.save();
    World loaded2(config);
    const CastroSetup systems2 = setup_castro(loaded2, 0, kDataDir);
    REQUIRE(loaded2.load(save2));
    CHECK(loaded2.state_hash() == world.state_hash());
}

TEST_CASE("Conflicts QA 3b: no second fight between two houses within a year (P802); saved and loaded") {
    FoundingSetup s = founding(33, true, false);
    World& world = *s.world;
    world.step_days(1);
    const auto [house, accused] = two_houses(s);
    const ConflictParams& p = s.conflicts->data().params;
    const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseStrayCattle, house, accused, 2, true);
    REQUIRE(id >= 1);
    const Fixed before = s.conflicts->step_weights(world, *s.conflicts->get(id))[conflict_code::kFight];
    CHECK(before > Fixed::zero());
    REQUIRE(s.conflicts->close_test_conflict(world, id, conflict_code::kFight));
    const std::int64_t fought = world.days_elapsed();
    CHECK(s.conflicts->pair_fought(house, accused, world.days_elapsed()));
    CHECK(s.conflicts->pair_fought(accused, house, world.days_elapsed()));
    REQUIRE(s.conflicts->pair_fights().size() == 1);
    // The insult it opens (P727) still opens: it is the trace, not the loop;
    // its fight weight fades away instead.
    const Conflict* insult = nullptr;
    for (const Conflict& c : s.conflicts->conflicts()) {
        if (c.parent == id) insult = &c;
    }
    REQUIRE(insult != nullptr);
    CHECK(insult->cause == conflict_code::kCauseInsults);
    const auto w = s.conflicts->step_weights(world, *insult);
    CHECK(w[conflict_code::kFight] == Fixed::zero());
    CHECK(w[conflict_code::kFadeAway] > Fixed::zero());
    // Saved and loaded with the fourth part, it goes on the same.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 7;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(systems.conflicts->pair_fought(house, accused, loaded.days_elapsed()));
    world.step_days(p.pair_fight_days);
    loaded.step_days(p.pair_fight_days);
    CHECK(loaded.state_hash() == world.state_hash());
    // A year later, they may fight again (unless they fought once more meanwhile).
    for (const PairFight& f : s.conflicts->pair_fights()) {
        if (f.a == std::min(house, accused) && f.b == std::max(house, accused) && f.day == fought) {
            CHECK_FALSE(s.conflicts->pair_fought(house, accused, world.days_elapsed()));
        }
    }
    // A «se apaga» of the fight's weight is kept apart (the text tells it).
    const std::uint32_t again = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseWork, house, accused, 2, true);
    if (again >= 1) {
        REQUIRE(s.conflicts->close_test_conflict(world, again, conflict_code::kFadeAway, true));
        CHECK(s.conflicts->get(again)->quelled);
        const std::vector<std::byte> save2 = world.save();
        World loaded2(config);
        const CastroSetup systems2 = setup_castro(loaded2, 0, kDataDir);
        REQUIRE(loaded2.load(save2));
        CHECK(systems2.conflicts->get(again)->quelled);
        CHECK(loaded2.state_hash() == world.state_hash());
    }
}

TEST_CASE("Conflicts QA 3b: feasts without repeats, the careful herders, no work in the first season (P803-P805)") {
    FoundingSetup s = founding(1, true, false);
    World& world = *s.world;
    // With the zones the help suggests (as the criteria tool), so there is work to give.
    for (const OrderRequest& r : s.zones->suggested(world, s.founded, world.days_elapsed() + 1)) (void)world.submit_order(r);
    const ConflictParams& p = s.conflicts->data().params;
    const std::int64_t start = world.days_elapsed();
    std::size_t seen = world.events().size();
    std::int64_t cattle = 0;
    for (int d = 0; d < 3 * 365; ++d) {
        world.step_days(1);
        const std::span<const Event> log = world.events().events();
        for (std::size_t i = seen; i < log.size(); ++i) {
            const Event& e = log[i];
            if (e.kind != event_kind::kGrievance || conflict_value::grievance_cause(e.value) != conflict_code::kCauseStrayCattle) continue;
            // P804: the house pointed at is careful for ganado_ajeno_rearme_dias.
            ++cattle;
            const PersonId house = static_cast<PersonId>(e.object);
            bool careful = false;
            for (const DayMark& m : s.conflicts->careful_houses()) careful = careful || (m.who == house && m.until == e.day + p.stray_rearm_days);
            CHECK(careful);
        }
        seen = log.size();
    }
    CHECK(cattle > 0);
    // P803: nobody offends at two feasts within injuria_persona_dias; P805 (a):
    // no complaint about the days given when the founding season ends.
    std::vector<std::pair<PersonId, std::int64_t>> offenders;
    const Settlement* castro = world.settlements().find(s.founded);
    REQUIRE(castro != nullptr);
    const std::int32_t sy = world.config().start_year;
    std::int64_t first_change = castro->founded_day + 1;
    while (season_of(date_from_days(sy, first_change).day_of_year) == season_of(date_from_days(sy, castro->founded_day).day_of_year)) {
        ++first_change;
    }
    for (const Event& e : world.events().between(start, world.days_elapsed())) {
        if (e.kind != event_kind::kGrievance) continue;
        const std::uint8_t cause = conflict_value::grievance_cause(e.value);
        CHECK_FALSE((cause == conflict_code::kCauseWork && e.day == first_change));
        if (cause != conflict_code::kCauseInsults || conflict_value::grievance_who(e.value) == 0) continue;
        const PersonId who = conflict_value::grievance_who(e.value);
        for (const auto& [w, day] : offenders) CHECK_FALSE((w == who && e.day - day < p.offender_days));
        offenders.emplace_back(who, e.day);
    }
    // P802 over the game: never two fights of a pair within pelea_par_dias.
    std::vector<std::pair<std::pair<PersonId, PersonId>, std::int64_t>> fights;
    for (const Conflict& c : s.conflicts->conflicts()) {
        if (c.inside() && !c.open() && c.outcome == conflict_code::kFight) {
            fights.push_back({{std::min(c.house, c.accused), std::max(c.house, c.accused)}, c.closed});
        }
    }
    std::sort(fights.begin(), fights.end());
    for (std::size_t i = 1; i < fights.size(); ++i) {
        CHECK_FALSE((fights[i].first == fights[i - 1].first && fights[i].second - fights[i - 1].second < p.pair_fight_days));
    }
}
