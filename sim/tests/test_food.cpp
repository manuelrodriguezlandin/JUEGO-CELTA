#include <cstdint>
#include <span>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/economy.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, std::uint8_t year_class = food_code::kAnyYear) {
    FoundingOptions options;
    options.forced_first_year = year_class;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.food != nullptr);
    REQUIRE(setup.food->enabled_for(setup.founded));
    return setup;
}

std::int64_t stores_of(const std::vector<HouseFood>& houses) {
    std::int64_t s = 0;
    for (const HouseFood& h : houses) s += h.food + h.acorns + h.reserve;
    return s;
}

std::int64_t count_events(const World& world, std::uint16_t kind) {
    std::int64_t n = 0;
    for (const Event& e : world.events().between(0, world.days_elapsed())) {
        if (e.kind == kind) ++n;
    }
    return n;
}

}  // namespace

TEST_CASE("Food data loads from data/ with sane values") {
    FoodLoadResult r = load_food(kDataDir);
    REQUIRE_MESSAGE(r, r.error);
    const FoodData& d = *r.data;
    CHECK(d.params.kcal_per_kg > Fixed::from_int(0));
    CHECK(d.params.hunger_threshold > Fixed::from_int(0));
    CHECK(d.params.hunger_threshold < Fixed::from_int(1));
    CHECK(d.params.hunger_low_days < d.params.hunger_mid_days);
    CHECK(d.params.hunger_mid_days < d.params.hunger_long_days);
    // A grown man counts one unit; a small child, half.
    CHECK(d.units_for(30, Sex::Male) == Fixed::from_int(1));
    CHECK(d.units_for(3, Sex::Female) == Fixed::ratio(1, 2));
    CHECK(d.seed_kg_per_ha() > Fixed::from_int(0));
}

TEST_CASE("Broken food data is rejected with a message") {
    json::ParseResult comida = json::parse_file(kDataDir + "/comida.json");
    json::ParseResult clima = json::parse_file(kDataDir + "/clima.json");
    EconomyLoadResult economia = load_economy(kDataDir + "/economia.json");
    REQUIRE(comida);
    REQUIRE(clima);
    REQUIRE(economia);
    CHECK(food_from_json(*comida.value, *clima.value, *economia.params));
    const FoodLoadResult swapped = food_from_json(*clima.value, *comida.value, *economia.params);
    CHECK_FALSE(swapped);
    CHECK_FALSE(swapped.error.empty());
    CHECK_FALSE(food_from_json(json::Value{}, *clima.value, *economia.params));
}

TEST_CASE("Food is deterministic, balanced and survives save and load") {
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(7);
    a.world->step_days(200);
    b.world->step_days(200);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.food->state_hash() == b.food->state_hash());

    // The castro's account matches the sum of its houses.
    const FoodLedger& ledger = *a.food->ledger(a.founded);
    CHECK(stores_of(a.food->houses(*a.world, a.founded)) == ledger.stores());
    CHECK(ledger.eaten > 0);
    CHECK(ledger.need > 0);

    // Save, load and continue: identical to the run that never stopped.
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = founding(99);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    CHECK(c.world->state_hash() == a.world->state_hash());
    a.world->step_days(400);
    c.world->step_days(400);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(c.food->state_hash() == a.food->state_hash());
    CHECK(stores_of(c.food->houses(*c.world, c.founded)) == c.food->ledger(c.founded)->stores());
}

TEST_CASE("A different seed gives a different food history") {
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(8);
    a.world->step_days(120);
    b.world->step_days(120);
    CHECK(a.food->state_hash() != b.food->state_hash());
}

TEST_CASE("A forced normal year harvests and keeps the castro fed") {
    FoundingSetup s = founding(11, food_code::kNormalYear);
    CHECK(s.food->weather().year_class == food_code::kNormalYear);
    s.world->step_days(kDaysPerYear);
    const FoodLedger& l = *s.food->ledger(s.founded);
    CHECK(l.harvested > 0);
    CHECK(l.hunger_deaths == 0);
    CHECK(count_events(*s.world, event_kind::kHarvest) > 0);
    for (const HouseFood& h : s.food->houses(*s.world, s.founded)) {
        CHECK(h.food >= 0);
        CHECK(h.reserve >= 0);
        CHECK(h.acorns >= 0);
        for (const std::int64_t g : h.seed_g) CHECK(g >= 0);
    }
}

TEST_CASE("A forced bad year harvests less than a forced normal one") {
    FoundingSetup normal = founding(12, food_code::kNormalYear);
    FoundingSetup bad = founding(12, food_code::kBadYear);
    CHECK(bad.food->weather().year_class == food_code::kBadYear);
    normal.world->step_days(kDaysPerYear);
    bad.world->step_days(kDaysPerYear);
    CHECK(bad.food->ledger(bad.founded)->harvested < normal.food->ledger(normal.founded)->harvested);
}

TEST_CASE("A forced norm on rations is applied and lowers what is eaten") {
    FoundingSetup plain = founding(13, food_code::kNormalYear);
    FoundingSetup rationed = founding(13, food_code::kNormalYear);
    OrderRequest req;
    req.day = rationed.world->days_elapsed() + 1;
    req.kind = kTestFoodNorm;
    req.target = rationed.founded;
    req.params = {102, 80, 0, 120};
    REQUIRE(rationed.world->submit_test_order(req) != kNoOrder);
    plain.world->step_days(90);
    rationed.world->step_days(90);
    CHECK(count_events(*rationed.world, event_kind::kOrderApplied) >= 1);
    CHECK(rationed.food->ledger(rationed.founded)->eaten < plain.food->ledger(plain.founded)->eaten);

    // A kind the food system does not execute is rejected.
    OrderRequest wrong = req;
    wrong.day = rationed.world->days_elapsed() + 1;
    wrong.params = {103, 0, 0, 0};
    REQUIRE(rationed.world->submit_test_order(wrong) != kNoOrder);
    rationed.world->step_days(1);
    CHECK(count_events(*rationed.world, event_kind::kOrderRejected) >= 1);
}

TEST_CASE("The assembly reads the real food indicator") {
    FoundingSetup s = founding(14);
    REQUIRE(s.assembly != nullptr);
    // Houses start with weeks of food: the indicator is not at its maximum.
    std::int64_t weeks = 0;
    std::int64_t n = 0;
    for (const HouseFood& h : s.food->houses(*s.world, s.founded)) {
        weeks += h.weeks_x10();
        ++n;
    }
    REQUIRE(n > 0);
    CHECK(weeks / n > 50);
}

TEST_CASE("Hunger is a death cause of the demography") {
    CHECK(death_cause::kHunger == 3);
    FoundingSetup s = founding(15);
    PersonId victim = kNobody;
    for (const Person& p : s.world->people().all()) {
        if (p.alive_on(s.world->days_elapsed()) && p.home == s.founded) {
            victim = p.id;
            break;
        }
    }
    REQUIRE(victim != kNobody);
    CHECK(s.demography->kill(*s.world, victim, death_cause::kHunger));
    REQUIRE(s.world->people().find(victim) != nullptr);
    CHECK_FALSE(s.world->people().find(victim)->alive_on(s.world->days_elapsed()));
    CHECK(s.world->events().events().back().value == death_cause::kHunger);
}

TEST_CASE("Corrupt food blocks are rejected") {
    FoundingSetup s = founding(16);
    s.world->step_days(30);
    const std::vector<std::byte> save = s.world->save();
    // Flip bytes across the save: loading must refuse or give a world that runs.
    for (std::size_t i = save.size() / 2; i < save.size(); i += 97) {
        std::vector<std::byte> bad = save;
        bad[i] = static_cast<std::byte>(static_cast<std::uint8_t>(bad[i]) ^ 0xA5U);
        FoundingSetup t = founding(17);
        if (t.world->load(std::span<const std::byte>(bad))) t.world->step_days(3);
    }
}

TEST_CASE("Loading into a world that already ran continues identically (naming indexes)") {
    // Regression: NamingSystem::load kept the sibships and cohorts of the world
    // it replaced, so later names (and the hash) diverged after ~250 days.
    FoundingOptions options;
    options.food = false;
    FoundingSetup a = create_founding(7, from_bce(300), kDataDir, options);
    FoundingSetup c = create_founding(99, from_bce(300), kDataDir, options);
    REQUIRE(a);
    REQUIRE(c);
    a.world->step_days(200);
    REQUIRE(c.world->load(std::span<const std::byte>(a.world->save())));
    a.world->step_days(400);
    c.world->step_days(400);
    CHECK(c.naming->state_hash() == a.naming->state_hash());
    CHECK(c.world->state_hash() == a.world->state_hash());
}

TEST_CASE("The feast of the first pastures: nothing on the arrival, half a day of food the next spring (§3.6 bis)") {
    FoundingSetup setup = founding(17, food_code::kNormalYear);
    World& world = *setup.world;
    const auto first_pastures = [&](bool spent) {
        std::int64_t n = 0;
        for (const Event& e : world.events().between(0, world.days_elapsed())) {
            n += e.kind == event_kind::kFeast && e.object == food_code::kFirstPasturesFeast && (!spent || e.value > 0);
        }
        return n;
    };
    CHECK(first_pastures(false) == 0);  // the arrival is the feast of year 1 (P149)
    const AgendaData& agenda = setup.agenda->data();
    const Activity* herd = agenda.find_activity("pastorear");
    REQUIRE(herd != nullptr);
    const auto herding = static_cast<std::uint8_t>(herd - agenda.activities.data());
    const Activity* gather = agenda.find_activity("reunirse");
    REQUIRE(gather != nullptr);
    const auto gathering = static_cast<std::uint8_t>(gather - agenda.activities.data());
    bool checked_agenda = false;
    for (int d = 0; d < 400 && first_pastures(false) == 0; ++d) {
        world.step_days(1);
        const Date date = world.date();
        if (date.day_of_year == setup.food->data().params.day_first_pastures &&
            setup.agenda->planned_day() == world.days_elapsed()) {
            // Whoever may go takes the cattle out in the morning; the rest
            // (young children, nursing mothers) gather near home.
            std::size_t herders = 0;
            std::set<PersonId> minders;  // ... or someone stays home with a small child (P505)
            for (const PersonId id : world.people().living()) {
                minders.insert(setup.agenda->minder_of(id, agenda_code::kMorning));
            }
            for (const PersonId id : world.people().living()) {
                const SlotPlan* morning = setup.agenda->plan(id, agenda_code::kMorning);
                if (morning == nullptr || morning->activity == agenda_code::kRest) continue;
                herders += morning->activity == herding;
                CHECK((morning->activity == herding || morning->activity == gathering || minders.count(id) != 0));
            }
            checked_agenda = herders > 0;
        }
    }
    const std::int64_t feasts = first_pastures(false);
    CHECK(feasts > 0);
    CHECK(feasts <= static_cast<std::int64_t>(setup.food->houses(world, setup.founded).size()) + 2);
    CHECK(first_pastures(true) > 0);  // a normal year: most houses can spend
    CHECK(checked_agenda);
    const FoodLedger* ledger = setup.food->ledger(setup.founded);
    REQUIRE(ledger != nullptr);
    CHECK(ledger->stores() == stores_of(setup.food->houses(world, setup.founded)));
}
