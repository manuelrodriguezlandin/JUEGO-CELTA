#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool neighbours = true) {
    FoundingOptions options;
    options.neighbours = neighbours;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.neighbours != nullptr);
    return setup;
}

std::vector<Event> thefts(const World& world, std::int64_t from) {
    std::vector<Event> out;
    for (const Event& e : world.events().between(from, world.days_elapsed())) {
        if (e.kind == event_kind::kCattleTheft) out.push_back(e);
    }
    return out;
}

std::array<std::int64_t, food_code::kSpecies> heads_of(const World& world, const FoodSystem& food, SettlementId castro,
                                                       PersonId house) {
    std::array<std::int64_t, food_code::kSpecies> out{};
    for (const HouseFood& h : food.houses(world, castro)) {
        bool in = false;
        for (const PersonId m : h.members) in = in || m == house;
        if (!in) continue;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) out[k] = h.heads[k].raw();
    }
    return out;
}

}  // namespace

TEST_CASE("Neighbours: off by default, without state") {
    FoundingSetup s = founding(7, false);
    CHECK_FALSE(s.neighbours->enabled());
    CHECK_FALSE(s.neighbours->has_state());
    s.world->step_days(30);
    CHECK(thefts(*s.world, 0).empty());
}

TEST_CASE("Neighbours: who exists, the shared rates and «Atentos»") {
    FoundingSetup s = founding(7);
    const World& world = *s.world;
    const NeighbourSystem& n = *s.neighbours;
    REQUIRE(n.enabled());
    const std::int32_t year = world.date().year;
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) CHECK(n.exists(world, c, year));
    CHECK_FALSE(n.exists(world, neighbour_code::kMeira, 200));      // after its phases
    CHECK(n.exists(world, neighbour_code::kOutsideCoast, 200));      // the groups always
    CHECK(n.state(neighbour_code::kAltoDoCastro).size > 0);          // counted from the simulation
    CHECK(n.state(neighbour_code::kMeira).size == n.neighbours().neighbours[neighbour_code::kMeira].size);
    // Kin rob least; the near ones share their cap; «los de fuera» share one rate.
    const Fixed kin = n.theft_chance(world, neighbour_code::kAltoDoCastro);
    const Fixed near = n.theft_chance(world, neighbour_code::kMeira);
    const Fixed far = n.theft_chance(world, neighbour_code::kOutsideCoast);
    CHECK(kin > Fixed::zero());
    CHECK(kin < near);
    CHECK(far < near);  // 0.35 shared by five against min(0.15, 0.4 / 4)
    // «Atentos» (test hook until order 800): x0.7, and the event.
    FoundingSetup a = founding(7);
    REQUIRE(a.neighbours->set_test_stance(*a.world, war_code::kAlert));
    CHECK(a.neighbours->stance() == war_code::kAlert);
    const Fixed alert = a.neighbours->theft_chance(*a.world, neighbour_code::kMeira);
    const Fixed expected = near * a.neighbours->war().stances[war_code::kAlert].theft;
    CHECK(abs(alert - expected) <= Fixed::from_raw(16));
    bool recorded = false;
    for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
        recorded = recorded || (e.kind == event_kind::kStanceChange && e.object == war_code::kAlert);
    }
    CHECK(recorded);
    CHECK_FALSE(a.neighbours->set_test_stance(*a.world, war_code::kBesieged));  // G3
}

TEST_CASE("Neighbours: a theft takes the heads out of the house the next morning (P660)") {
    // The same founding with and without neighbours: identical until the
    // first theft; the next morning the robbed house has exactly the heads
    // taken fewer.
    FoundingSetup with = founding(11);
    FoundingSetup without = founding(11, false);
    const std::int64_t start = with.world->days_elapsed();
    std::vector<Event> found;
    for (int d = 0; d < 6 * 365 && found.empty(); ++d) {
        with.world->step_days(1);
        without.world->step_days(1);
        for (const Event& e : thefts(*with.world, with.world->days_elapsed())) {
            if (e.subject != 0 && TheftValue::unpack(e.value).heads() > 0) found.push_back(e);
        }
    }
    REQUIRE_MESSAGE(!found.empty(), "no theft in six years");
    const Event e = found.front();
    const TheftValue v = TheftValue::unpack(e.value);
    CHECK(e.object < neighbour_code::kCount);
    CHECK(v.victim == 0);
    CHECK(v.thieves >= 2);
    CHECK(v.thieves <= 6);
    if (v.cattle > 0) {
        CHECK(v.cattle <= 4);
        CHECK(v.sheep + v.goats == 0);
    } else {
        CHECK(v.sheep + v.goats <= 8);
    }
    const auto before = heads_of(*with.world, *with.food, with.founded, e.subject);
    CHECK(before == heads_of(*without.world, *without.food, without.founded, e.subject));
    CHECK(before[food_code::kCattle] >= Fixed::from_int(v.cattle).raw());
    with.world->step_days(1);
    without.world->step_days(1);
    const auto after = heads_of(*with.world, *with.food, with.founded, e.subject);
    const auto twin = heads_of(*without.world, *without.food, without.founded, e.subject);
    CHECK(twin[food_code::kCattle] - after[food_code::kCattle] == Fixed::from_int(v.cattle).raw());
    CHECK(twin[food_code::kSheep] - after[food_code::kSheep] == Fixed::from_int(v.sheep).raw());
    CHECK(twin[food_code::kGoat] - after[food_code::kGoat] == Fixed::from_int(v.goats).raw());
    REQUIRE(!with.neighbours->stolen().empty());
    CHECK(with.neighbours->stolen().front().house == e.subject);
    CHECK(start < e.day);
}

TEST_CASE("Neighbours: same seed, same world; save, load and continue is identical") {
    FoundingSetup a = founding(5);
    FoundingSetup b = founding(5);
    for (int d = 0; d < 3 * 365 && a.neighbours->stolen().empty(); ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
    }
    CHECK(!a.neighbours->stolen().empty());
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.neighbours->state_hash() == b.neighbours->state_hash());
    // The news of the neighbours robbing each other (matiz 1a) run alongside.
    a.world->step_days(2 * 365);
    b.world->step_days(2 * 365);
    CHECK(a.world->state_hash() == b.world->state_hash());
    std::size_t news = 0;
    for (const Event& e : thefts(*a.world, 0)) news += e.subject == 0 ? 1U : 0U;
    CHECK(news > 0);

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
    a.world->step_days(400);
    loaded.step_days(400);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.neighbours->state_hash() == a.neighbours->state_hash());
    CHECK(systems.neighbours->stolen() == a.neighbours->stolen());
}
