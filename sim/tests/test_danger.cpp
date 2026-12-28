// The danger of 0016 (economia.md §20.2, P1853-P1856): the hunger that kills by stretches, the
// conception and the wedding put off with hunger, and the «terrible» years.
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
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
    return setup;
}

}  // namespace

TEST_CASE("P1853: the hunger kills by stretches of the counter") {
    FoundingSetup s = founding(3);
    const FoodParams& p = s.food->data().params;
    CHECK(p.hunger_mortality_low_k <= p.hunger_mortality_mid_k);
    CHECK(p.hunger_mortality_mid_k <= p.hunger_mortality_k);
    CHECK(s.food->hunger_k(0) == Fixed::zero());
    CHECK(s.food->hunger_k(p.hunger_low_days - 1) == Fixed::zero());
    CHECK(s.food->hunger_k(p.hunger_low_days) == p.hunger_mortality_low_k);
    CHECK(s.food->hunger_k(p.hunger_mid_days) == p.hunger_mortality_mid_k);
    CHECK(s.food->hunger_k(p.hunger_long_days) == p.hunger_mortality_k);
    CHECK(s.food->hunger_k(p.hunger_long_days + 100) == p.hunger_mortality_k);
    // The parameters of P1854 and P1855 are in demografia.json.
    const DemographyParams& d = s.demography->params();
    CHECK(d.conception_hunger_fail > Fixed::zero());
    CHECK(d.conception_hunger_fail <= Fixed::one());
    CHECK(d.conception_hunger_wait > Fixed::zero());
    CHECK(d.wedding_hunger_delay > Fixed::zero());
    CHECK(d.wedding_hunger_wait > Fixed::zero());
}

TEST_CASE("P1860: what took most of a year, for the text") {
    FoundingSetup s = founding(3);
    const FoodSystem::YearLoss none = s.food->year_loss(0);
    CHECK(none.crop == food_code::kCrops);
    const FoodSystem::YearLoss rain = s.food->year_loss(1U << food_code::kHarvestRain);
    REQUIRE(rain.crop < food_code::kCrops);
    CHECK(rain.event == food_code::kHarvestRain);
    CHECK(rain.left < Fixed::one());
}

TEST_CASE("P1854-P1856: a bad year with hunger is deterministic and survives save and load") {
    FoundingSetup a = founding(21, food_code::kBadYear);
    FoundingSetup b = founding(21, food_code::kBadYear);
    // The forced bad year leaves its event (P1860), never «terrible» (a test forces it).
    bool told = false;
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind != event_kind::kYearClass) continue;
        told = told || (e.object == food_code::kBadYear && !event_kind::year_class_terrible(e.value));
    }
    CHECK(told);
    a.world->step_days(250);
    b.world->step_days(250);
    CHECK(a.world->state_hash() == b.world->state_hash());
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = founding(99);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    a.world->step_days(300);
    c.world->step_days(300);
    CHECK(c.world->state_hash() == a.world->state_hash());
    // Whatever was put off or went hungry: between adults of a castro, and a house that exists.
    const std::span<const Person> all = a.world->people().all();
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind == event_kind::kWeddingPostponed) {
            REQUIRE(e.subject >= 1);
            REQUIRE(e.object >= 1);
            const Person& w = all[e.subject - 1];
            const Person& m = all[e.object - 1];
            CHECK(w.sex == Sex::Female);
            CHECK(m.sex == Sex::Male);
            CHECK(People::age_years(w, e.day) >= kAdultAge);
            CHECK(People::age_years(m, e.day) >= kAdultAge);
            CHECK(e.value >= 1);
        }
        if (e.kind == event_kind::kHungerHouse) {
            CHECK((e.value == 2 || e.value == 3));
            CHECK(static_cast<SettlementId>(e.object) == a.founded);
        }
    }
}

TEST_CASE("P1856: a «terrible» year is a bad one with the late frost and the rain in the harvest") {
    // kTerribleSeed has one in its first kYears (found with galsim_texto, «un año frío y de lluvias»).
    constexpr std::uint64_t kTerribleSeed = 2;
    constexpr int kYears = 4;
    int terrible = 0;
    for (std::uint64_t seed = kTerribleSeed; seed <= kTerribleSeed; ++seed) {
        FoundingSetup s = founding(seed);
        for (int year = 0; year < kYears; ++year) {
            s.world->step_days(kDaysPerYear);
            CHECK_FALSE((s.food->terrible_year(*s.world) && s.food->weather().year_class != food_code::kBadYear));
        }
        for (const Event& e : s.world->events().between(0, s.world->days_elapsed())) {
            if (e.kind != event_kind::kYearClass || !event_kind::year_class_terrible(e.value)) continue;
            ++terrible;
            CHECK(e.object == food_code::kBadYear);
            const std::uint32_t ev = event_kind::year_class_events(e.value);
            CHECK(((ev >> food_code::kLateFrost) & 1U) == 1U);
            CHECK(((ev >> food_code::kHarvestRain) & 1U) == 1U);
        }
    }
    CHECK(terrible == 1);
}
