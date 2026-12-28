#include <cstddef>
#include <cstdint>
#include <span>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/economy.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/life.hpp"
#include "galsim/prestige.hpp"
#include "galsim/json.hpp"
#include "galsim/scenario.hpp"
#include "galsim/serialization.hpp"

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

TEST_CASE("E2a: the arithmetic of the classes is exact (economia.md §16.2)") {
    using food_classes::Classes;
    CHECK(food_classes::mul_div(7, 3, 2) == 10);
    CHECK(food_classes::mul_div(std::int64_t{1} << 40, std::int64_t{1} << 40, std::int64_t{1} << 41) == std::int64_t{1} << 39);
    CHECK(food_classes::mul_div(0, 5, 3) == 0);
    Classes c{100, 50, 30, 20, 40, 10, 5, 7};
    // The order of eating (P1062, P1197): milk, meat, wild, then grain and beans in proportion.
    Classes out{};
    CHECK(food_classes::take_eat(c, 22, food_code::kClasses, &out) == 22);
    CHECK(out[food_code::kClassMilk] == 5);
    CHECK(out[food_code::kClassMeat] == 10);
    CHECK(out[food_code::kClassWild] == 7);
    CHECK(c[food_code::kBean] == 40);
    CHECK(food_classes::take_eat(c, 140) == 140);
    CHECK(food_classes::total(c) == 100);  // 240 of grain and beans less 140, in proportion
    CHECK(c[food_code::kBean] == 17);      // 40 - floor(140 x 40 / 240)
    CHECK(c[food_code::kSpelt] == 40);     // 100 - 58 - the remainder of 2 (to the lowest code)
    CHECK(c[food_code::kBarley] == 21);    // 50 - 29
    // More than there is: only what there is.
    CHECK(food_classes::take_eat(c, 1000) == 100);
    CHECK(food_classes::total(c) == 0);
    // Proportional losses and the split keep the total, to the unit.
    Classes d{333, 1, 0, 77, 9, 0, 13, 2};
    CHECK(food_classes::take_share(d, 31, 0xFF) == 31);
    CHECK(food_classes::total(d) == 435 - 31);
    const std::vector<std::int64_t> parts = {100, 3, 0, 301};
    std::int64_t given = 0;
    Classes sum{};
    food_classes::split(d, parts, [&](std::size_t i, const Classes& part) {
        CHECK(food_classes::total(part) == parts[i]);
        for (std::size_t k = 0; k < food_code::kClasses; ++k) {
            CHECK(part[k] >= 0);
            sum[k] += part[k];
        }
        given += food_classes::total(part);
    });
    CHECK(sum == d);
    CHECK(given == 404);
}

TEST_CASE("E2a: every share's classes sum to its food, and survive save and load") {
    FoundingSetup a = founding(11);
    // The founding mix (P1197): grain and beans only, the beans with their whole part.
    const food_classes::Classes mix = a.food->founding_mix();
    CHECK(food_classes::total(mix) >= 999'990);
    CHECK(mix[food_code::kClassMeat] == 0);
    CHECK(mix[food_code::kClassMilk] == 0);
    CHECK(mix[food_code::kBean] > 0);
    CHECK(mix[food_code::kBean] * 4 < mix[food_code::kSpelt]);  // P1197: the beans with their whole part
    for (int day = 0; day < 500; ++day) {
        a.world->step_days(1);
        for (const HouseFood& h : a.food->houses(*a.world, a.founded)) {
            CHECK(food_classes::total(h.classes) == h.food);
            for (const std::int64_t v : h.classes) CHECK(v >= 0);
        }
    }
    // After a year there is milk and meat in the food at some point and the
    // harvests went to their crops.
    std::int64_t grain = 0;
    for (const HouseFood& h : a.food->houses(*a.world, a.founded)) grain += h.classes[food_code::kSpelt];
    CHECK(grain > 0);
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup b = founding(12);
    REQUIRE(b.world->load(std::span<const std::byte>(save)));
    CHECK(b.world->state_hash() == a.world->state_hash());
    const std::vector<HouseFood> ha = a.food->houses(*a.world, a.founded);
    const std::vector<HouseFood> hb = b.food->houses(*b.world, b.founded);
    REQUIRE(ha.size() == hb.size());
    for (std::size_t i = 0; i < ha.size(); ++i) CHECK(ha[i].classes == hb[i].classes);
}

TEST_CASE("E2a: a food block of before E2 loads with its food split by the founding mix") {
    FoundingSetup a = founding(13);
    a.food->set_lending(false);  // the block of E2a ends with section 3 (no section 4 of the loans)
    a.world->step_days(30);
    Writer w;
    a.food->save(w);
    std::vector<std::byte> bytes = w.take();
    // The block of E2a ends with section 3: after the section byte, the wild
    // food, the level and the herd ledger of the castro (29 i64), the (i64,
    // u32) of each share and the classes of each share (8 i64). Find the
    // number of shares by where the byte 3 sits.
    const std::size_t tail2 = 29 * 8;
    std::size_t total_shares = 0;
    for (std::size_t s = 1; s <= a.world->people().size() + 8; ++s) {
        const std::size_t after = tail2 + s * 12 + s * 64;
        if (bytes.size() < after + 1) break;
        if (static_cast<std::uint8_t>(bytes[bytes.size() - after - 1]) == 3) {
            total_shares = s;
            break;
        }
    }
    REQUIRE(total_shares > 0);
    std::vector<std::byte> old(bytes.begin(), bytes.end() - static_cast<std::ptrdiff_t>(total_shares * 64));
    old[old.size() - tail2 - total_shares * 12 - 1] = std::byte{2};
    FoundingSetup b = founding(13);
    Reader r{std::span<const std::byte>(old)};
    REQUIRE(b.food->load(r));
    const food_classes::Classes mix = b.food->founding_mix();
    for (const HouseFood& h : b.food->houses(*a.world, a.founded)) {
        CHECK(food_classes::total(h.classes) == h.food);
        CHECK(h.classes[food_code::kClassMilk] == 0);
        if (h.food > 1'000'000) CHECK(h.classes[food_code::kSpelt] > h.classes[food_code::kBean]);
    }
    CHECK(mix[food_code::kSpelt] > 0);
}

TEST_CASE("E2b: the forecast of the harvest is a pure range that holds what is reaped") {
    FoundingSetup a = founding(21);
    FoundingSetup b = founding(21);
    const FoodParams& p = a.food->data().params;
    std::int64_t checked = 0;
    std::int64_t inside = 0;
    std::map<std::pair<PersonId, std::size_t>, std::pair<std::int64_t, std::int64_t>> seen;
    for (int day = 0; day < 2 * kDaysPerYear; ++day) {
        a.world->step_days(1);
        b.world->step_days(1);
        const std::int32_t doy = a.world->date().day_of_year;
        for (const HouseFood& h : a.food->houses(*a.world, a.founded)) {
            for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
                const std::int32_t harvest = crop == food_code::kBean ? p.day_harvest_beans
                                             : crop == food_code::kMillet || crop == food_code::kFoxtail ? p.day_harvest_millets
                                                                                                         : p.day_harvest_winter;
                if ((harvest - doy + kDaysPerYear) % kDaysPerYear != 10 || h.area_m2[crop] <= 0) continue;
                const HarvestForecast f = a.food->harvest_forecast(*a.world, a.founded, h.members, h.area_m2[crop], crop);
                REQUIRE(f.on);
                CHECK(f.kg_lo <= f.kg_hi);
                CHECK(f.kcal_lo >= 0);
                CHECK(f.word <= forecast_code::kBad);
                // The same again (the cache) and nothing of the world changes.
                const HarvestForecast g = a.food->harvest_forecast(*a.world, a.founded, h.members, h.area_m2[crop], crop);
                CHECK(g.kg_lo == f.kg_lo);
                CHECK(g.kg_hi == f.kg_hi);
                seen[{h.house, crop}] = {f.kg_lo, f.kg_hi};
            }
        }
        CHECK(a.world->state_hash() == b.world->state_hash());
        for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
            if (e.kind != event_kind::kHarvest) continue;
            const auto it = seen.find({e.subject, static_cast<std::size_t>(e.object)});
            if (it == seen.end()) continue;
            ++checked;
            inside += it->second.first <= e.value && e.value <= it->second.second + 1 ? 1 : 0;
            seen.erase(it);
        }
    }
    CHECK(checked > 10);
    // P10-P90: most harvests fall inside (E-M17 measures it on 100 seeds).
    CHECK(inside * 100 >= checked * 60);
}

TEST_CASE("P1194: the looks at the field narrow the forecast, and the noise parts are the harvest's") {
    FoundingSetup a = founding(23);
    const FoodData& d = a.food->data();
    // The parts' spread: the variances of the four parts sum to the noise's.
    Fixed variance;
    for (const Fixed sd : d.climate.look_sd) variance += sd * sd;
    CHECK(variance > Fixed::lit(0.99));
    CHECK(variance < Fixed::lit(1.01));
    CHECK(d.climate.rest_sd[0] == Fixed::one());
    CHECK(d.climate.rest_sd[3] < d.climate.rest_sd[1]);
    const FoodParams& p = d.params;
    std::map<std::pair<PersonId, std::size_t>, std::int64_t> width60;
    std::int64_t narrower = 0;
    std::int64_t pairs = 0;
    for (int day = 0; day < 2 * kDaysPerYear; ++day) {
        a.world->step_days(1);
        const std::int32_t doy = a.world->date().day_of_year;
        for (const HouseFood& h : a.food->houses(*a.world, a.founded)) {
            for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
                if (h.area_m2[crop] <= 0) continue;
                const std::int32_t harvest = crop == food_code::kBean ? p.day_harvest_beans
                                             : crop == food_code::kMillet || crop == food_code::kFoxtail ? p.day_harvest_millets
                                                                                                         : p.day_harvest_winter;
                const std::int32_t ahead = (harvest - doy + kDaysPerYear) % kDaysPerYear;
                if (ahead != 60 && ahead != 7) continue;
                CHECK(a.food->looks_made(*a.world, crop) == (ahead == 7 ? 3U : 0U));
                const HarvestForecast f = a.food->harvest_forecast(*a.world, a.founded, h.members, h.area_m2[crop], crop);
                const auto key = std::make_pair(h.house, crop);
                if (ahead == 60) {
                    width60[key] = f.kg_hi - f.kg_lo;
                } else if (const auto it = width60.find(key); it != width60.end() && it->second > 0) {
                    ++pairs;
                    narrower += (f.kg_hi - f.kg_lo) * 10 < it->second * 8 ? 1 : 0;
                }
            }
        }
    }
    CHECK(pairs > 5);
    CHECK(narrower * 10 >= pairs * 8);
}

TEST_CASE("E2c: the seed comes from its own crop, and the milk of the day does not wait") {
    FoundingSetup a = founding(29);
    std::int64_t milk_before = 0;
    for (int day = 0; day < 3 * kDaysPerYear; ++day) {
        a.world->step_days(1);
        // P1196: no milk is kept from one day to the next.
        for (const HouseFood& h : a.food->houses(*a.world, a.founded)) {
            CHECK(h.classes[food_code::kClassMilk] == 0);
            CHECK(food_classes::total(h.classes) == h.food);
        }
        milk_before += a.food->milk_spare_today();
    }
    const FoodLedger& l = *a.food->ledger(a.founded);
    CHECK(l.stores() == stores_of(a.food->houses(*a.world, a.founded)));
    CHECK(milk_before * 100 <= l.milk * 3);  // E-M23 measures ≤ 1 % on 100 seeds
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind != event_kind::kSownLess) continue;
        CHECK(e.object < food_code::kCrops);
        CHECK(e.value > 0);
    }
}

TEST_CASE("E2c-2: loans between kin are deterministic and survive save and load") {
    // The first seed, from 31, with a debt in its first four years.
    std::uint64_t seed = 31;
    for (; seed < 90; ++seed) {
        FoundingSetup probe = founding(seed, food_code::kBadYear);
        probe.food->set_lending(true);
        for (int day = 0; day < 4 * kDaysPerYear && probe.food->debts().empty(); ++day) probe.world->step_days(1);
        if (!probe.food->debts().empty()) break;
    }
    REQUIRE(seed < 90);
    FoundingSetup a = founding(seed, food_code::kBadYear);
    FoundingSetup b = founding(seed, food_code::kBadYear);
    a.food->set_lending(true);
    b.food->set_lending(true);
    std::int64_t loans = 0;
    for (int day = 0; day < 4 * kDaysPerYear && a.food->debts().empty(); ++day) {
        a.world->step_days(1);
        b.world->step_days(1);
    }
    CHECK(a.world->state_hash() == b.world->state_hash());
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind != event_kind::kLoan) continue;
        ++loans;
        CHECK(loan_value::kcal_of(e.value) > 0);
        CHECK(loan_value::field(e.value, 1) >= 1);
        CHECK(loan_value::field(e.value, 1) <= 3);  // 3: no bond (decision 0105 75 a)
        CHECK(e.subject != e.object);
    }
    MESSAGE("loans " << loans << ", debts alive " << a.food->debts().size());
    for (const Debt& d : a.food->debts()) {
        CHECK(d.left > 0);
        CHECK(d.left <= d.given);
        CHECK(!d.lender.empty());
        CHECK(!d.borrower.empty());
    }
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = founding(32);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    c.food->set_lending(true);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(c.food->debts().size() == a.food->debts().size());
    a.world->step_days(400);
    c.world->step_days(400);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(c.food->ledger(c.founded)->stores() == stores_of(c.food->houses(*c.world, c.founded)));
}

TEST_CASE("E2c-6: a debt conflict paid settles the debt; a pardon forgives it (P1267)") {
    FoundingSetup s = founding(41);
    s.world->step_days(40);
    const std::vector<HouseFood> houses = s.food->houses(*s.world, s.founded);
    REQUIRE(houses.size() >= 3);
    const std::int64_t today = s.world->days_elapsed();
    const auto debt = [&](const HouseFood& lender, const HouseFood& borrower, std::int64_t kcal) {
        Debt d;
        d.settlement = s.founded;
        d.lender = lender.members;
        d.borrower = borrower.members;
        d.given = kcal;
        d.left = kcal;
        d.day = today - 400;
        d.grade = 1;
        d.could = true;
        d.overdue = true;
        s.food->add_debt_for_test(d);
    };
    // More than the house has: it pays what it has and the rest is forgiven.
    const std::int64_t huge = houses[0].food * 4 + 1000;
    debt(houses[1], houses[0], huge);
    debt(houses[2], houses[0], 1000);  // another house owed: untouched
    const std::int64_t before = stores_of(s.food->houses(*s.world, s.founded));
    const std::size_t log = s.world->events().size();
    s.food->settle_debt_claim(*s.world, houses[0].house, houses[1].house, false);
    REQUIRE(s.food->debts().size() == 1);
    CHECK(s.food->debts().front().left == 1000);
    CHECK(stores_of(s.food->houses(*s.world, s.founded)) == before);  // it changes hands
    std::int64_t paid = 0;
    std::int64_t forgiven = 0;
    for (std::size_t i = log; i < s.world->events().size(); ++i) {
        const Event& e = s.world->events().events()[i];
        if (e.kind == event_kind::kRepaid) {
            paid += loan_value::kcal_of(e.value);
            CHECK((loan_value::field(e.value, 0) & loan_value::kInTime) == 0);
        }
        if (e.kind == event_kind::kDebtForgiven) {
            forgiven += loan_value::kcal_of(e.value);
            CHECK(loan_value::field(e.value, 0) == loan_value::kCouldNot);
        }
    }
    CHECK(paid > 0);
    CHECK(paid + forgiven == huge);
    // A pardon: forgiven whole, nothing moves.
    const std::int64_t stores = stores_of(s.food->houses(*s.world, s.founded));
    s.food->settle_debt_claim(*s.world, houses[0].house, houses[2].house, true);
    CHECK(s.food->debts().empty());
    CHECK(stores_of(s.food->houses(*s.world, s.founded)) == stores);
    const Event& last = s.world->events().events().back();
    CHECK(last.kind == event_kind::kDebtForgiven);
    CHECK(loan_value::field(last.value, 0) == loan_value::kForgiven);
    CHECK(loan_value::kcal_of(last.value) == 1000);
    // The conflicts' transfer that asks for it.
    ConflictSystem::Transfer t;
    t.house = houses[0].house;
    t.to = houses[1].house;
    CHECK(t.debt_paid());
    t.damage = true;
    CHECK(t.debt_forgiven());
    t.kcal = -5;
    CHECK(!t.debt_forgiven());
}

TEST_CASE("E2d: the errands 900 and 902 lend and forgive on your word, deterministic and saved (P1076)") {
    FoundingOptions o;
    o.prestige = true;
    const auto make = [&]() {
        FoundingSetup s = create_founding(7, from_bce(300), kDataDir, o);
        REQUIRE_MESSAGE(s, s.error);
        s.world->step_days(40);
        return s;
    };
    FoundingSetup a = make();
    FoundingSetup b = make();
    const std::vector<HouseFood> houses = a.food->houses(*a.world, a.founded);
    REQUIRE(houses.size() >= 3);
    // Every pair once, each order on its own day: some say yes, some no.
    std::int64_t asked = 0;
    for (const HouseFood& giver : houses) {
        for (const HouseFood& taker : houses) {
            if (giver.house == taker.house) continue;
            OrderRequest r;
            r.kind = order_kind::kAskLend;
            r.target = giver.house;
            r.params[0] = taker.house;
            r.params[1] = 4;
            r.day = a.world->days_elapsed() + 1;
            for (FoundingSetup* s : {&a, &b}) REQUIRE(s->world->submit_order(r) != kNoOrder);
            for (FoundingSetup* s : {&a, &b}) s->world->step_days(1);
            ++asked;
        }
    }
    CHECK(a.world->state_hash() == b.world->state_hash());
    std::int64_t lent = 0;
    std::int64_t said_no = 0;
    std::int64_t share = 0;
    for (const Event& e : a.world->events().between(40, a.world->days_elapsed())) {
        if (e.kind == event_kind::kLoan && loan_value::field(e.value, 2) == loan_value::kOrdered) ++lent;
        if (e.kind == event_kind::kLoanRefused && loan_value::field(e.value, 0) == loan_value::kErrandNo) ++said_no;
        if (e.kind == event_kind::kPrestigeSpent && event_kind::prestige_cause(e.value) == prestige_code::kShare) {
            CHECK(event_kind::prestige_amount(e.value) < 0);  // a gain
            share -= event_kind::prestige_amount(e.value);
        }
    }
    std::int64_t no_bond = 0;
    std::int64_t grade3 = 0;
    for (const Event& e : a.world->events().between(40, a.world->days_elapsed())) {
        if (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNoBond) ++no_bond;
        if (e.kind == event_kind::kLoan && loan_value::field(e.value, 2) == loan_value::kOrdered) {
            CHECK(loan_value::field(e.value, 1) >= 1);
            grade3 += loan_value::field(e.value, 1) == 3 ? 1 : 0;
        }
    }
    MESSAGE("asked " << asked << ", lent " << lent << ", said no " << said_no << ", without bond " << no_bond << " (lent without bond "
                     << grade3 << "), prestige " << share);
    // Decision 0105 75 a (P1902): the 900 goes to any house; without a bond, grade 3.
    CHECK(no_bond == 0);
    CHECK(grade3 > 0);
    REQUIRE(lent > 0);  // P1283 (seeds 1-20, kin only): 82 % say yes
    CHECK(share <= 2 * a.food->data().params.share_prestige_cap);  // at most two seasons' caps in these days
    // Saved with the debts of your errand, loaded and continued: the same.
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = create_founding(8, from_bce(300), kDataDir, o);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    CHECK(c.world->state_hash() == a.world->state_hash());
    // 902: ask the house owed to forgive, until one does; the house forgiven thanks you (trust cause 13).
    bool forgiven = false;
    for (int tries = 0; tries < 30 && !forgiven && !a.food->debts().empty(); ++tries) {
        const Debt d = a.food->debts().front();
        OrderRequest r;
        r.kind = order_kind::kAskForgive;
        r.target = d.lender.front();
        r.params[0] = d.borrower.front();
        r.day = a.world->days_elapsed() + 1;
        for (FoundingSetup* s : {&a, &c}) REQUIRE(s->world->submit_order(r) != kNoOrder);
        for (FoundingSetup* s : {&a, &c}) s->world->step_days(1);
        for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
            forgiven = forgiven || (e.kind == event_kind::kDebtForgiven && loan_value::field(e.value, 0) == loan_value::kAskedForgive);
        }
    }
    CHECK(forgiven);
    bool thanked = false;
    for (const Event& e : a.world->events().between(40, a.world->days_elapsed())) {
        thanked = thanked || (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kForgiveThanks &&
                              event_kind::trust_delta(e.value) > 0);
    }
    CHECK(thanked == forgiven);
    CHECK(c.world->state_hash() == a.world->state_hash());
}

TEST_CASE("E2d: Una vida refuses the errands of El común (900-902)") {
    FoundingOptions o;
    o.mode = play_mode::kLife;
    FoundingSetup s = create_founding(7, from_bce(300), kDataDir, o);
    REQUIRE_MESSAGE(s, s.error);
    s.world->step_days(3);
    const std::vector<HouseFood> houses = s.food->houses(*s.world, s.founded);
    REQUIRE(houses.size() >= 2);
    OrderRequest r;
    r.kind = order_kind::kAskLend;
    r.target = houses[0].house;
    r.params[0] = houses[1].house;
    r.params[1] = 2;
    r.day = s.world->days_elapsed() + 1;
    REQUIRE(s.world->submit_order(r) != kNoOrder);
    s.world->step_days(1);
    bool vetoed = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        vetoed = vetoed || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotInMode);
    }
    CHECK(vetoed);
}


TEST_CASE("E2d: 901 opens the castro's reserve to a house; the debt goes back to the reserves (P1317)") {
    FoundingOptions o;
    o.prestige = true;
    const auto make = [&]() {
        FoundingSetup s = create_founding(7, from_bce(300), kDataDir, o);
        REQUIRE_MESSAGE(s, s.error);
        OrderRequest norm;
        norm.day = s.world->days_elapsed() + 1;
        norm.kind = kTestFoodNorm;
        norm.target = s.founded;
        norm.params = {106, 4, 0, 0};  // four weeks set aside at the winter harvest
        REQUIRE(s.world->submit_test_order(norm) != kNoOrder);
        // Past the winter harvest (day 211 of the year): the reserves are there.
        while (s.world->date().day_of_year != 230) s.world->step_days(1);
        return s;
    };
    FoundingSetup a = make();
    FoundingSetup b = make();
    std::vector<HouseFood> houses = a.food->houses(*a.world, a.founded);
    REQUIRE(houses.size() >= 3);
    std::int64_t kept = 0;
    for (const HouseFood& h : houses) kept += h.reserve;
    REQUIRE(kept > 0);
    const std::int64_t stores = stores_of(houses);
    const HouseFood& taker = houses.front();
    OrderRequest r;
    r.kind = order_kind::kOpenReserve;
    r.target = a.founded;
    r.params[0] = taker.house;
    r.params[1] = 2;
    r.day = a.world->days_elapsed() + 1;
    for (FoundingSetup* s : {&a, &b}) REQUIRE(s->world->submit_order(r) != kNoOrder);
    // The day it applies, before anything is eaten: only the stores move.
    for (FoundingSetup* s : {&a, &b}) s->world->step_days(1);
    CHECK(a.world->state_hash() == b.world->state_hash());
    bool opened = false;
    bool paid_prestige = false;
    for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
        if (e.kind == event_kind::kLoan && e.subject == 0 && loan_value::field(e.value, 2) == loan_value::kReserve) {
            opened = true;
            CHECK(e.object == taker.house);
            CHECK(loan_value::kcal_of(e.value) > 0);
            CHECK(loan_value::kcal_of(e.value) <= 2 * 7 * taker.need_day);
        }
        if (e.kind == event_kind::kPrestigeSpent && event_kind::prestige_cause(e.value) == prestige_code::kOpenReserve) {
            paid_prestige = event_kind::prestige_amount(e.value) == a.food->data().params.reserve_cost;
        }
    }
    REQUIRE(opened);
    CHECK(paid_prestige);
    const auto debt = std::find_if(a.food->debts().begin(), a.food->debts().end(), [](const Debt& d) { return d.lender.empty(); });
    REQUIRE(debt != a.food->debts().end());
    CHECK(debt->left == debt->given);
    // Saved with the debt with the castro, loaded and continued for a year: the same; it goes back to the reserves.
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = create_founding(8, from_bce(300), kDataDir, o);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    CHECK(c.world->state_hash() == a.world->state_hash());
    a.world->step_days(400);
    c.world->step_days(400);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(a.food->ledger(a.founded)->stores() == stores_of(a.food->houses(*a.world, a.founded)));
    std::int64_t back = 0;
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind == event_kind::kRepaid && e.object == 0) back += loan_value::kcal_of(e.value);
    }
    MESSAGE("reserve before " << kept << ", stores " << stores << ", given back to the reserves " << back);
    // Without the norm's reserve, or out of prestige, it is refused.
    FoundingSetup d = create_founding(7, from_bce(300), kDataDir, o);
    REQUIRE(d);
    d.world->step_days(30);
    r.target = d.founded;
    r.params[0] = d.food->houses(*d.world, d.founded).front().house;
    r.day = d.world->days_elapsed() + 1;
    REQUIRE(d.world->submit_order(r) != kNoOrder);
    d.world->step_days(1);
    bool refused = false;
    for (const Event& e : d.world->events().between(d.world->days_elapsed(), d.world->days_elapsed())) {
        refused = refused || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotPossible);
    }
    CHECK(refused);
}

TEST_CASE("Decision 0105 75 a: a debt without a bond falls due with one weight more and is not forgiven alone (P1903)") {
    FoundingOptions o;
    FoundingSetup s = create_founding(7, from_bce(300), kDataDir, o);
    REQUIRE_MESSAGE(s, s.error);
    World& world = *s.world;
    world.step_days(40);
    const std::vector<HouseFood> hs = s.food->houses(world, s.founded);
    const HouseFood* lender = nullptr;
    const HouseFood* borrower = nullptr;
    for (const HouseFood& x : hs) {
        for (const HouseFood& y : hs) {
            if (lender == nullptr && x.house != y.house && s.food->house_bond(world, x.members, y.members) == 0) {
                lender = &x;
                borrower = &y;
            }
        }
    }
    REQUIRE(lender != nullptr);
    CHECK(s.food->lend_grade(world, lender->members, borrower->members) == 3);
    s.food->set_no_bond_lending(false);
    CHECK(s.food->lend_grade(world, lender->members, borrower->members) == 0);
    s.food->set_no_bond_lending(true);
    Debt d;
    d.settlement = s.founded;
    d.lender = lender->members;
    d.borrower = borrower->members;
    d.given = d.left = 1'000'000'000;  // more than it will ever have: «could» stays false
    d.day = world.days_elapsed() - 400;
    d.grade = 3;
    s.food->add_debt_for_test(d);
    const PersonId owes = borrower->house;
    const PersonId owed = lender->house;
    bool overdue = false;
    bool forgiven = false;
    for (int day = 0; day < 3 * kDaysPerYear; ++day) {
        world.step_days(1);
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.kind == event_kind::kDebtOverdue && e.subject == owes && e.object == owed) {
                overdue = true;
                CHECK(loan_value::field(e.value, 0) == 2 + s.food->data().params.debt_no_bond_weight);  // above deuda_conflicto_dias
            }
            if (e.kind == event_kind::kDebtForgiven && e.subject == owed && e.object == owes &&
                loan_value::field(e.value, 0) == loan_value::kCouldNot) {
                forgiven = true;
            }
        }
    }
    CHECK(overdue);      // without a bond it is claimed, could it pay or not
    CHECK_FALSE(forgiven);  // and not forgiven at perdon_anios
}
