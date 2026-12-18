// The herd of the house (P692-P694; economia.md §7.4; ADR 0067 §6): who
// inherits without the usual heirs, the dowries and rebuilding the herd.

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed) {
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.food != nullptr);
    REQUIRE(setup.food->enabled_for(setup.founded));
    return setup;
}

std::array<std::int64_t, food_code::kSpecies> heads_of(const std::vector<HouseFood>& houses) {
    std::array<std::int64_t, food_code::kSpecies> out{};
    for (const HouseFood& h : houses) {
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) out[k] += h.heads[k].raw();
    }
    return out;
}

// Steps until the day before `doy` (the day the food will run it next).
void step_to_eve_of(World& world, std::int32_t doy) {
    while ((world.date().day_of_year + 1) % kDaysPerYear != doy) world.step_days(1);
}

const HouseFood* find(const std::vector<HouseFood>& houses, PersonId id) {
    for (const HouseFood& h : houses) {
        if (h.house == id) return &h;
    }
    return nullptr;
}

}  // namespace

TEST_CASE("Herd rules: the data and the castro's level (P693, P694)") {
    FoundingSetup s = founding(3);
    const FoodData& data = s.food->data();
    CHECK(data.params.dowry_share == Fixed::lit(0.15));
    CHECK(data.params.rebuild_threshold == Fixed::lit(0.9));
    CHECK(data.params.rebuild_want_days == 30);
    CHECK(data.params.surplus_threshold == Fixed::lit(1.2));
    CHECK(data.species[food_code::kCattle].max_growth == Fixed::lit(0.033));
    CHECK(data.species[food_code::kPig].max_growth == Fixed::lit(0.5));
    // The level: the heads of the castro per consumption unit on the founding day.
    const std::array<Fixed, food_code::kSpecies> level = s.food->herd_level(s.founded);
    const std::vector<HouseFood> houses = s.food->houses(*s.world, s.founded);
    std::int64_t units_x100 = 0;
    for (const HouseFood& h : houses) {
        units_x100 += h.need_day * 100 / s.food->unit_kcal(s.founded);
        // P704: on the founding day the castro is at its level.
        CHECK(h.rebuilding == 0);
        CHECK(h.surplus == 0);
        CHECK(h.units_x100 > 0);
    }
    const std::array<std::int64_t, food_code::kSpecies> heads = heads_of(houses);
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        REQUIRE(level[k] > Fixed::zero());
        const double expected = Fixed::from_raw(heads[k]).to_double() * 100.0 / static_cast<double>(units_x100);
        CHECK(level[k].to_double() == doctest::Approx(expected).epsilon(0.02));
    }
    CHECK(s.food->herd_level(kNoSettlement)[0] == Fixed::zero());
}

TEST_CASE("Herd ledger: deaths, moves and weddings balance to the raw unit; no head leaves with a death (G4)") {
    FoundingSetup s = founding(4);
    World& world = *s.world;
    const FoodSystem& food = *s.food;
    const FoodParams& p = food.data().params;
    std::array<std::int64_t, food_code::kSpecies> prev = heads_of(food.houses(world, s.founded));
    HerdLedger last = *food.herd_ledger(s.founded);
    std::int64_t inherited = 0;
    std::int64_t dowries_out = 0;
    std::int64_t dowries_in = 0;
    std::int64_t family = 0;
    const std::int32_t adult_age = s.agenda->data().params.adult_age;
    for (std::int64_t d = 0; d < 12 * kDaysPerYear; ++d) {
        world.step_days(1);
        const std::int32_t doy = world.date().day_of_year;
        const std::array<std::int64_t, food_code::kSpecies> now = heads_of(food.houses(world, s.founded));
        const HerdLedger& l = *food.herd_ledger(s.founded);
        if (doy != p.day_births && doy != p.day_selection && doy != p.day_pig_slaughter) {
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                const std::int64_t expected = prev[k] + (l.dowry_in[k] - last.dowry_in[k]) -
                                              (l.dowry_out[k] - last.dowry_out[k]) -
                                              (l.died_lost[k] - last.died_lost[k]) - (l.moved_lost[k] - last.moved_lost[k]);
                CHECK(now[k] == expected);
            }
        }
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) CHECK(l.died_lost[k] == 0);  // the castro is never empty here
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.kind == event_kind::kHerdInherited) {
                // P747: a child's part is never told; P742: the usual chain, from a whole head.
                const Person& who = world.people().all()[e.subject - 1];
                CHECK(People::age_years(who, e.day) >= adult_age);
                if (herd_value::how(e.value) == herd_value::kToFamily) {
                    ++family;
                    std::int64_t whole = 0;
                    for (std::size_t k = 0; k < food_code::kSpecies; ++k) whole += herd_value::heads(e.value, k);
                    CHECK(whole > 0);
                    CHECK(world.people().all()[e.object - 1].home == s.founded);
                    continue;
                }
                ++inherited;
                // The kin is at most a first cousin, a great-aunt or a grand-nephew away.
                if (herd_value::how(e.value) == herd_value::kToKin) {
                    const std::optional<Kinship> k = kinship(world.people(), e.subject, e.object, Ancestry::kMaxDepth);
                    REQUIRE(k.has_value());
                    CHECK(k->up_a + k->up_b <= 4);
                }
                CHECK(world.people().all()[e.object - 1].home == s.founded);
            }
            if (e.kind == event_kind::kHerdDowry) {
                (herd_value::how(e.value) == herd_value::kOut ? dowries_out : dowries_in) += 1;
            }
        }
        prev = now;
        last = l;
    }
    MESSAGE("12 years: " << inherited << " shares to kin or the castro, " << dowries_out << " dowries out, "
                         << dowries_in << " in, " << family << " to the family (P742)");
    CHECK(family > 0);
    CHECK(inherited > 0);
    CHECK(dowries_out > 0);
    CHECK(dowries_in > 0);
}

TEST_CASE("Rebuilding (P694, P704): below the level every house of the castro keeps its young females") {
    FoundingSetup s = founding(11);
    World& world = *s.world;
    FoodSystem& food = *s.food;
    const FoodData& data = food.data();
    // The second autumn: a third of every species taken just before the selection.
    world.step_days(200);
    step_to_eve_of(world, data.params.day_selection);
    food.scale_herds_for_test(world, s.founded, Fixed::ratio(2, 3));
    const std::vector<HouseFood> before = food.houses(world, s.founded);
    REQUIRE(!before.empty());
    // The castro is below 90 % of its level of every species but the pigs
    // (slaughtered later): the same mark in every house.
    constexpr std::uint8_t kSelected = (1U << food_code::kCattle) | (1U << food_code::kSheep) | (1U << food_code::kGoat);
    for (const HouseFood& h : before) CHECK((h.rebuilding & kSelected) == kSelected);
    // P740: the view says the same, and what tomorrow will do.
    const HerdView view = food.herd_view(world, s.founded);
    REQUIRE(view.on);
    CHECK((view.rebuilding & kSelected) == kSelected);
    CHECK(view.surplus == 0);
    CHECK(view.norm109 == 0);
    CHECK(view.next_day[food_code::kCattle] == world.days_elapsed() + 1);
    CHECK(view.next_day[food_code::kPig] > world.days_elapsed() + 1);
    CHECK(view.houses.size() == before.size());
    CHECK((view.above_usual & kSelected) == 0);  // rebuilding without the 109 is below s
    for (const std::size_t k : {food_code::kCattle, food_code::kSheep, food_code::kGoat}) {
        CHECK(view.per_mille[k] < 900);
        CHECK(view.rate[k] < view.usual[k]);
    }
    world.step_days(1);
    REQUIRE(world.date().day_of_year == data.params.day_selection);
    const std::vector<HouseFood> after = food.houses(world, s.founded);
    const std::array<std::int64_t, food_code::kSpecies> left = heads_of(after);
    std::int64_t castro_lines = 0;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind == event_kind::kHerdSurplus) FAIL("no surplus after the cut");
        if (e.kind != event_kind::kHerdRebuild) continue;
        CHECK(e.object == s.founded);
        CHECK(e.subject == kNobody);  // one line for the castro, no house went short
        CHECK(herd_value::short_of(e.value) == 0);
        CHECK(herd_value::kept_of(e.value) == kSelected);
        // P741, P744: no 109, no rate above s, and the heads left.
        CHECK(herd_value::has_detail(e.value));
        CHECK(herd_value::norm_of(e.value) == 0);
        CHECK(herd_value::above_usual_of(e.value) == 0);
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            CHECK(herd_value::left_of(e.value, k) == Fixed::from_raw(left[k]).round_int());
        }
        ++castro_lines;
    }
    CHECK(castro_lines == 1);
    // Every house kept (1 + g)(1 - s) of each species at the selection.
    std::int64_t checked = 0;
    for (const HouseFood& h : after) {
        const HouseFood* old = find(before, h.house);
        if (old == nullptr || old->members != h.members) continue;
        for (const std::size_t k : {food_code::kCattle, food_code::kSheep, food_code::kGoat}) {
            if (old->heads[k] <= Fixed::zero()) continue;
            const SpeciesFood& sp = data.species[k];
            const double kept = h.heads[k].to_double() / old->heads[k].to_double();
            const Fixed rebuilt = (Fixed::one() + sp.max_growth) * (Fixed::one() - sp.slaughter_share);
            CHECK(kept == doctest::Approx(rebuilt.to_double()).epsilon(1e-6));
            ++checked;
        }
    }
    CHECK(checked > 0);
}

TEST_CASE("Surplus (P704): above 120 % of the level every house slaughters the rate that leaves the castro at 120 %") {
    FoundingSetup s = founding(12);
    World& world = *s.world;
    FoodSystem& food = *s.food;
    const FoodData& data = food.data();
    world.step_days(200);
    step_to_eve_of(world, data.params.day_selection);
    food.scale_herds_for_test(world, s.founded, Fixed::from_int(2));
    const std::vector<HouseFood> before = food.houses(world, s.founded);
    REQUIRE(!before.empty());
    constexpr std::uint8_t kSelected = (1U << food_code::kCattle) | (1U << food_code::kSheep) | (1U << food_code::kGoat);
    for (const HouseFood& h : before) {
        CHECK((h.surplus & kSelected) == kSelected);
        CHECK(h.rebuilding == 0);
    }
    world.step_days(1);
    const std::vector<HouseFood> after = food.houses(world, s.founded);
    std::int64_t lines = 0;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind == event_kind::kHerdRebuild) FAIL("no rebuilding with a surplus");
        if (e.kind != event_kind::kHerdSurplus) continue;
        CHECK(e.subject == kNobody);
        CHECK(e.object == s.founded);
        CHECK(herd_value::species_of(e.value) == kSelected);
        CHECK(herd_value::above_usual_of(e.value) == kSelected);  // a surplus slaughters above s
        ++lines;
    }
    CHECK(lines == 1);
    // The castro ends the selection at 120 % x (1 - s) of its level per mouth
    // (the people did not change today): the spring births bring it back to
    // 120 % (the level is measured after them). Every house kept the same share.
    const std::array<Fixed, food_code::kSpecies> level = food.herd_level(s.founded);
    std::int64_t units = 0;
    for (const HouseFood& h : after) units += h.units_x100;
    const std::array<std::int64_t, food_code::kSpecies> heads = heads_of(after);
    for (const std::size_t k : {food_code::kCattle, food_code::kSheep, food_code::kGoat}) {
        const double per_mouth = Fixed::from_raw(heads[k]).to_double() * 100.0 / static_cast<double>(units);
        const double s_k = data.species[k].slaughter_share.to_double();
        CHECK(per_mouth / level[k].to_double() == doctest::Approx(1.2 * (1.0 - s_k)).epsilon(1e-4));
        double share = -1;
        for (const HouseFood& h : after) {
            const HouseFood* old = find(before, h.house);
            if (old == nullptr || old->members != h.members || old->heads[k] <= Fixed::zero()) continue;
            const double kept = h.heads[k].to_double() / old->heads[k].to_double();
            if (share < 0) share = kept;
            CHECK(kept == doctest::Approx(share).epsilon(1e-6));
        }
    }
}

TEST_CASE("Rebuilding (P694, P704): a house that went short slaughters as always") {
    FoundingSetup s = founding(11);
    World& world = *s.world;
    FoodSystem& food = *s.food;
    const FoodData& data = food.data();
    world.step_days(200);
    step_to_eve_of(world, data.params.day_selection);
    world.step_days(kDaysPerYear - 25);  // 25 days before the next year's selection
    // A ration of 80 % for 40 days: every house eats less than its need.
    OrderRequest req;
    req.kind = kTestFoodNorm;
    req.target = s.founded;
    req.params = {order_kind::kRationing, 80, 0, 40};
    req.day = world.days_elapsed() + 1;
    REQUIRE(world.submit_test_order(req) != kNoOrder);
    step_to_eve_of(world, data.params.day_selection);
    food.scale_herds_for_test(world, s.founded, Fixed::ratio(2, 3));
    const std::vector<HouseFood> before = food.houses(world, s.founded);
    world.step_days(1);
    const std::vector<HouseFood> after = food.houses(world, s.founded);
    std::int64_t short_houses = 0;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind != event_kind::kHerdRebuild) continue;
        CHECK(herd_value::kept_of(e.value) == 0);
        if (herd_value::short_of(e.value) != 0) ++short_houses;
    }
    std::int64_t below = 0;
    for (const HouseFood& h : before) below += h.rebuilding != 0 ? 1 : 0;
    CHECK(below > 0);
    CHECK(short_houses == below);
    for (const HouseFood& h : after) {
        const HouseFood* old = find(before, h.house);
        if (old == nullptr || old->members != h.members || old->heads[food_code::kCattle] <= Fixed::zero()) continue;
        const double kept = h.heads[food_code::kCattle].to_double() / old->heads[food_code::kCattle].to_double();
        CHECK(kept == doctest::Approx(1.0 - data.species[food_code::kCattle].slaughter_share.to_double()).epsilon(1e-6));
    }
}

TEST_CASE("The herd of the house is deterministic and survives save, load and continue") {
    FoundingSetup a = founding(5);
    FoundingSetup b = founding(5);
    a.world->step_days(3 * kDaysPerYear);
    b.world->step_days(3 * kDaysPerYear);
    // Some houses rebuild by now, and the ledger moved.
    std::int64_t rebuilds = 0;
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind == event_kind::kHerdRebuild) ++rebuilds;
    }
    CHECK(rebuilds > 0);
    CHECK(a.world->state_hash() == b.world->state_hash());
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = founding(99);
    c.world->step_days(500);  // a world that already ran (P694 state must be replaced, not merged)
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(c.food->herd_level(c.founded) == a.food->herd_level(a.founded));
    a.world->step_days(3 * kDaysPerYear);
    c.world->step_days(3 * kDaysPerYear);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(*c.food->herd_ledger(c.founded) == *a.food->herd_ledger(a.founded));
}

TEST_CASE("Norm 109 (P741): «Sacrificar más» while the castro rebuilds; the view and the event agree") {
    FoundingSetup s = founding(11);
    World& world = *s.world;
    FoodSystem& food = *s.food;
    const FoodData& data = food.data();
    world.step_days(200);
    step_to_eve_of(world, data.params.day_selection);
    OrderRequest req;
    req.kind = kTestFoodNorm;
    req.target = s.founded;
    req.params = {order_kind::kWinteringStock, 10, 0, 0};
    req.day = world.days_elapsed() + 1;
    REQUIRE(world.submit_test_order(req) != kNoOrder);
    food.scale_herds_for_test(world, s.founded, Fixed::ratio(2, 3));
    const HerdView view = food.herd_view(world, s.founded);
    constexpr std::uint8_t kSelected = (1U << food_code::kCattle) | (1U << food_code::kSheep) | (1U << food_code::kGoat);
    CHECK((view.rebuilding & kSelected) == kSelected);
    world.step_days(1);
    REQUIRE(world.date().day_of_year == data.params.day_selection);
    // After the selection, the next slaughter is the pigs', with the norm still in force.
    const HerdView today = food.herd_view(world, s.founded);
    CHECK(today.norm109 == 10);
    CHECK(today.next_day[food_code::kPig] < today.next_day[food_code::kCattle]);
    bool found = false;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind != event_kind::kHerdRebuild || e.subject != kNobody) continue;
        found = true;
        CHECK(herd_value::norm_of(e.value) == 10);
        // Cattle: 1 - (1 + 0.033)(1 - 0.15) + 0.10 = 0.222 > 0.15.
        CHECK((herd_value::above_usual_of(e.value) & (1U << food_code::kCattle)) != 0);
        for (const std::size_t k : {food_code::kCattle, food_code::kSheep, food_code::kGoat}) {
            const SpeciesFood& sp = data.species[k];
            const Fixed rate = Fixed::one() - (Fixed::one() + sp.max_growth) * (Fixed::one() - sp.slaughter_share) +
                               Fixed::ratio(10, 100);
            CHECK(((static_cast<unsigned>(herd_value::above_usual_of(e.value)) >> k) & 1U) == (rate > sp.slaughter_share ? 1U : 0U));
        }
    }
    CHECK(found);
}
