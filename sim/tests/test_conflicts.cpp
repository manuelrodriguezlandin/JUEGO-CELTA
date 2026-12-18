#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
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

// What a closed theft from us must have given back (P711).
Heads expected_back(const ConflictData& data, const Conflict& c) {
    Heads out{};
    const Heads stolen = c.stolen();
    for (std::size_t k = 0; k < out.size(); ++k) {
        if (c.outcome == conflict_code::kAgreement || c.outcome == conflict_code::kCompensation) out[k] = stolen[k];
        if (c.outcome == conflict_code::kFight) {
            const Fixed share = Fixed::from_int(stolen[k]) * data.params.fight_returned;
            out[k] = static_cast<std::int32_t>((share.raw() + Fixed::one().raw() - 1) >> Fixed::kFracBits);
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
    // Without the neighbours they cannot be switched on.
    FoundingSetup none = founding(11, true, false);
    CHECK_FALSE(none.conflicts->enabled());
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
            CHECK(c.opened == origin.day + 1);
            CHECK(origin.object == c.neighbour);
            const TheftValue v = TheftValue::unpack(origin.value);
            CHECK(c.weight == (v.heads() == 1 && v.cattle == 0 ? 2 : 3));
        } else {
            CHECK(c.cause == conflict_code::kCauseRevenge);
            CHECK(origin.kind == event_kind::kConflictClosed);
            CHECK(conflict_value::outcome_of(origin.value) == conflict_code::kFight);
            CHECK(c.weight >= 3);
            REQUIRE(c.parent >= 1);
            CHECK(cs.get(c.parent)->chain + 1 == c.chain);
        }
        if (!c.open()) {
            CHECK(c.closed >= c.opened);
            CHECK(c.outcome < conflict_code::kOutcomes);
            // Only the outcomes of B and C in 3a.
            CHECK(c.outcome != conflict_code::kShunning);
            CHECK(c.outcome != conflict_code::kLeaves);
            CHECK(c.outcome != conflict_code::kChallenge);
            CHECK(c.outcome != conflict_code::kSettled);
            if (c.scale == conflict_scale::kC) CHECK(c.outcome != conflict_code::kOath);
        }
    }
    CHECK(thefts > 0);
    // At most conflictos_abiertos_max open at once between the same parties (P714, CF12).
    std::array<std::int32_t, neighbour_code::kCount> open{};
    for (const Conflict& c : cs.conflicts()) {
        if (c.open() && c.house != kNobody) ++open[c.neighbour];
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
            if (c.cause == conflict_code::kCauseRevenge && c.house != kNobody && !c.ours_complain) {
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
