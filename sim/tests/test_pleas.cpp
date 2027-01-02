// Mediar y zanjar los pleitos de dentro (ADR 0104; dominar-el-castro.md §3.3-§3.6).
#include <doctest.h>

#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup plea_world(std::uint64_t seed) {
    FoundingOptions options;
    options.neighbours = false;
    options.conflicts = true;
    options.prestige = true;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts->enabled());
    REQUIRE(setup.prestige->enabled_for(setup.founded));
    return setup;
}

std::pair<PersonId, PersonId> two_houses(const FoundingSetup& s) {
    const std::vector<HouseFood> houses = s.food->houses(*s.world, s.founded);
    REQUIRE(houses.size() >= 3);
    return {houses[0].house, houses[1].house};
}

OrderId order(World& world, std::uint32_t kind, std::uint32_t conflict, std::int64_t p0) {
    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = kind;
    r.target = conflict;
    r.params[0] = p0;
    return world.submit_order(r);
}

std::vector<Event> events_of(const World& world, std::uint32_t kind, std::int64_t day) {
    std::vector<Event> out;
    for (const Event& e : world.events().between(day, day)) {
        if (e.kind == kind) out.push_back(e);
    }
    return out;
}

}  // namespace

TEST_CASE("Pleitos: mediar adelanta el paso a esa velada, con su prestigio a la mañana siguiente (P1837)") {
    std::int32_t peace = 0;
    std::int32_t failed = 0;
    for (std::uint64_t seed = 40; seed < 52; ++seed) {
        FoundingSetup s = plea_world(seed);
        World& world = *s.world;
        world.step_days(1);
        const auto [house, accused] = two_houses(s);
        const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseStrayCattle, house, accused, 2, false);
        REQUIRE(id != 0);
        const std::int64_t due = s.conflicts->get(id)->due;
        REQUIRE(order(world, order_kind::kMediate, id, plea_code::kSideNone) != kNoOrder);
        world.step_days(1);
        const std::int64_t day = world.days_elapsed();
        const Conflict& c = *s.conflicts->get(id);
        // The step came that evening, not on its due day.
        CHECK((!c.open() || c.moment == conflict_value::kM2));
        if (due > day && c.open()) CHECK(c.due > day);
        const std::vector<Event> said = events_of(world, event_kind::kIntervention, day);
        REQUIRE(said.size() == 1);
        CHECK(said[0].subject == id);
        const std::uint8_t result = plea_code::result_of(said[0].value);
        const bool won = !c.open() && (c.outcome == conflict_code::kFadeAway || c.outcome == conflict_code::kAgreement);
        CHECK(result == (won ? plea_code::kPeace : plea_code::kFailed));
        const std::vector<Event> spent = events_of(world, event_kind::kPrestigeSpent, day);
        REQUIRE(spent.size() == 1);
        CHECK(event_kind::prestige_cause(spent[0].value) == prestige_code::kMediate);
        CHECK(event_kind::prestige_amount(spent[0].value) == (won ? -4 : 3));
        // The prestige applies it the next morning (in this season's account, or the last one if a season closed).
        world.step_days(1);
        const CastroPrestige* cp = s.prestige->castro(s.founded);
        const std::int32_t expected = won ? 4 : -3;
        CHECK((cp->account[prestige_code::kMediate] == expected || cp->last_account[prestige_code::kMediate] == expected));
        (won ? peace : failed) += 1;
        // Once a conflict and moment: a second mediation in the same moment is refused.
        if (c.open()) {
            REQUIRE(order(world, order_kind::kMediate, id, plea_code::kSideNone) != kNoOrder);
            world.step_days(1);
            CHECK(events_of(world, event_kind::kIntervention, world.days_elapsed()).size() == 1);  // the M2 one
        }
    }
    CHECK(peace + failed == 12);
}

TEST_CASE("Pleitos: la reunión de esa velada, ante la puerta de quien media (P1840)") {
    FoundingSetup s = plea_world(61);
    World& world = *s.world;
    world.step_days(1);
    const auto [house, accused] = two_houses(s);
    const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseWork, house, accused, 2, false);
    REQUIRE(id != 0);
    const PersonId host = s.conflicts->plea_host(world, *s.conflicts->get(id));
    REQUIRE(host != kNobody);
    REQUIRE(order(world, order_kind::kMediate, id, plea_code::kSideNone) != kNoOrder);
    world.step_days(1);
    // The agenda planned it this morning: the heads at the host's door in the evening.
    const std::size_t evening = agenda_code::kSlots - 1;
    const PersonId at = s.agenda->household_of(host);
    std::size_t met = 0;
    for (const PersonId q : world.people().living()) {
        if (s.agenda->plea_meet_of(q) == kNobody) continue;
        ++met;
        CHECK(s.agenda->house_at(q, evening) == at);
    }
    CHECK(met >= 2);
    CHECK(met <= 7);
}

TEST_CASE("Pleitos: zanjar con «Te siguen», con su precio; sin rango, rechazado (P597, P1839)") {
    FoundingSetup s = plea_world(71);
    World& world = *s.world;
    world.step_days(1);
    const auto [house, accused] = two_houses(s);
    const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseStrayCattle, house, accused, 3, true);
    REQUIRE(id != 0);
    // Without the rank: refused, nothing spent.
    REQUIRE(s.prestige->rank(s.founded) < prestige_code::kFollowed);
    CHECK(s.conflicts->plea_block(world, *s.conflicts->get(id), plea_code::kSettle, plea_code::kArrangeCompensate, 0, true) ==
          plea_code::kRank);
    const OrderId refused = order(world, order_kind::kSettle, id, plea_code::kArrangeCompensate);
    world.step_days(1);
    CHECK(world.orders().find(refused)->status == OrderStatus::kRejected);
    CHECK(s.conflicts->get(id)->open());
    // A pardon over weight 2 does not fit.
    REQUIRE(s.prestige->set_test_rank(s.founded, prestige_code::kFollowed, 60));
    CHECK(s.conflicts->plea_block(world, *s.conflicts->get(id), plea_code::kSettle, plea_code::kArrangePardon, 0, true) ==
          plea_code::kArrangement);
    CHECK(s.conflicts->plea_block(world, *s.conflicts->get(id), plea_code::kSettle, plea_code::kArrangeBoundary, 0, true) ==
          plea_code::kArrangement);
    REQUIRE(s.conflicts->plea_block(world, *s.conflicts->get(id), plea_code::kSettle, plea_code::kArrangeCompensate, 0, true) ==
            plea_code::kCan);
    REQUIRE(order(world, order_kind::kSettle, id, plea_code::kArrangeCompensate) != kNoOrder);
    world.step_days(1);
    const std::int64_t day = world.days_elapsed();
    const std::vector<Event> said = events_of(world, event_kind::kIntervention, day);
    REQUIRE(said.size() == 1);
    const std::uint8_t result = plea_code::result_of(said[0].value);
    const Conflict& c = *s.conflicts->get(id);
    const std::int32_t price = s.conflicts->settle_price(c);
    CHECK(price == 20);
    std::int32_t spent = 0;
    for (const Event& e : events_of(world, event_kind::kPrestigeSpent, day)) {
        if (event_kind::prestige_cause(e.value) == prestige_code::kSettle) spent += event_kind::prestige_amount(e.value);
    }
    if (result == plea_code::kSettled) {
        CHECK_FALSE(c.open());
        CHECK(c.outcome == conflict_code::kSettled);
        CHECK(spent == price);
    } else {
        CHECK((result == plea_code::kRefusedA || result == plea_code::kRefusedB));
        CHECK(spent == price / 2);
        CHECK(c.open());
    }
    // Once a conflict.
    CHECK(s.conflicts->settled_once(id));
}

TEST_CASE("Pleitos: dar la razón a la señalada con testigos cuesta 5 de prestigio; sin testigos, nada (P1838, PZ2)") {
    for (const bool witnesses : {true, false}) {
        FoundingSetup s = plea_world(81);
        World& world = *s.world;
        world.step_days(1);
        REQUIRE(s.prestige->set_test_rank(s.founded, prestige_code::kListened, 50));
        const auto [house, accused] = two_houses(s);
        const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseStrayCattle, house, accused, 2, witnesses);
        REQUIRE(order(world, order_kind::kMediate, id, plea_code::kSideAccused) != kNoOrder);
        world.step_days(1);
        const std::int64_t day = world.days_elapsed();
        std::int32_t wrong = 0;
        for (const Event& e : events_of(world, event_kind::kPrestigeSpent, day)) {
            if (event_kind::prestige_cause(e.value) == prestige_code::kEmptyWords) wrong += event_kind::prestige_amount(e.value);
        }
        CHECK(wrong == (witnesses ? 5 : 0));
        // The other house lost trust the same day (the prestige records it).
        bool lost = false;
        for (const Event& e : events_of(world, event_kind::kTrustChange, day)) {
            lost = lost || event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kSidedAgainst;
        }
        CHECK(lost);
    }
}

TEST_CASE("Pleitos: misma semilla, misma huella; guardar, cargar y seguir da lo mismo (parte 10)") {
    const auto play = [](FoundingSetup& s, bool save_half) -> std::uint64_t {
        World& world = *s.world;
        world.step_days(1);
        const auto [house, accused] = two_houses(s);
        const std::uint32_t id = s.conflicts->open_test_house_conflict(world, conflict_code::kCauseStrayCattle, house, accused, 2, true);
        REQUIRE(order(world, order_kind::kMediate, id, plea_code::kSideComplainant) != kNoOrder);
        world.step_days(2);
        REQUIRE_FALSE(s.conflicts->pleas().empty());
        if (save_half) {
            const std::vector<std::byte> bytes = world.save();
            FoundingSetup other = plea_world(91);
            REQUIRE(other.world->load(std::span<const std::byte>(bytes)));
            CHECK(other.world->state_hash() == world.state_hash());
            CHECK(other.conflicts->pleas().size() == s.conflicts->pleas().size());
            other.world->step_days(200);
            return other.world->state_hash();
        }
        world.step_days(200);
        return world.state_hash();
    };
    FoundingSetup a = plea_world(91);
    FoundingSetup b = plea_world(91);
    FoundingSetup c = plea_world(91);
    const std::uint64_t ha = play(a, false);
    CHECK(ha == play(b, false));
    CHECK(ha == play(c, true));
}
