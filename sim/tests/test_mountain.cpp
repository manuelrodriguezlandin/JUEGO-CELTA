// The mountain that comes back, M1a (ADR 0075; design monte.md §10).

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/mountain.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;
using namespace galsim::mountain_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool mountain = true) {
    FoundingOptions options;
    options.mountain = mountain;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.mountain != nullptr);
    return setup;
}

std::uint8_t site_code(const ZonesData& zd, std::string_view id) {
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (zd.sites[s].id == id) return static_cast<std::uint8_t>(s);
    }
    FAIL("unknown site " << id);
    return 0;
}

std::size_t count_events(const World& world, std::uint32_t kind, std::int64_t from) {
    std::size_t n = 0;
    for (const Event& e : world.events().between(from, world.days_elapsed())) n += e.kind == kind ? 1 : 0;
    return n;
}

}  // namespace

TEST_CASE("Mountain: the data loads, mirrors the validator and the sites carry the borders") {
    const MountainLoadResult m = load_mountain(kDataDir + "/monte.json");
    REQUIRE_MESSAGE(m, m.error);
    const MountainParams& p = m.data->params;
    CHECK(p.stage1_days == 240);
    CHECK(p.stage2_days == 730);
    CHECK(p.days_per_ha[3] == Fixed::from_int(30));
    CHECK(p.pasture[2] == Fixed::lit(0.75));
    CHECK(m.data->clear_months == 0b110000000111);  // November to March
    CHECK(m.data->brake[food_code::kGoat] == Fixed::lit(0.2));
    CHECK(m.data->patch_name(0, 1).empty());
    CHECK(m.data->patch_name(3, 4) == "de arriba");
    CHECK(m.data->patch_name(3, 6) == "de la solana");

    // A missing parameter is refused.
    const json::ParseResult doc = json::parse_file(kDataDir + "/monte.json");
    REQUIRE(doc);
    std::vector<json::Value> items(doc.value->find("registros")->items().begin() + 1,
                                   doc.value->find("registros")->items().end());
    const json::Value cut = json::Value::make_object(
        {{"esquema", json::Value::make_string("monte")}, {"registros", json::Value::make_array(std::move(items))}});
    const MountainLoadResult bad = mountain_from_json(cut);
    CHECK_FALSE(bad);
    CHECK(bad.error.find("etapa1_dias") != std::string::npos);

    // The sites of zonas.json (§10.7): symmetric borders and the founding's years.
    FoundingSetup setup = founding(3);
    const ZonesData& zd = setup.zones->data();
    const std::uint8_t monte = site_code(zd, "monte_del_castro");
    const std::uint8_t collado = site_code(zd, "collado");
    CHECK(((zd.sites[monte].border_sites >> collado) & 1U) == 1U);
    CHECK(((zd.sites[collado].border_sites >> monte) & 1U) == 1U);
    CHECK(zd.sites[monte].near_houses);
    CHECK(zd.sites[collado].idle_years == 4);
    CHECK(zd.sites[site_code(zd, "veiga_del_rio")].accelerates);
}

TEST_CASE("Mountain: off by default; on, the nodes of Castrolandín and the founding's counters") {
    FoundingSetup off = founding(5, false);
    CHECK_FALSE(off.mountain->has_state());
    off.world->step_days(30);
    CHECK_FALSE(off.mountain->has_state());

    FoundingSetup setup = founding(5);
    const MountainSystem& m = *setup.mountain;
    REQUIRE(m.has_state());
    // Patches: the castro 1, the braña 4, the collado 6; the woods 1, 3 and 1 (fixed).
    std::size_t mountain = 0;
    std::size_t wood = 0;
    for (const MountainPatch& p : m.patches()) (p.kind == kPatch ? mountain : wood) += 1;
    CHECK(mountain == 11);
    CHECK(wood == 5);
    CHECK(m.fields().size() == 8);
    CHECK(m.paths().size() == setup.zones->data().sites.size());
    // The founding houses' fields at 0, the free ones at 3 years (P816).
    std::size_t owned = 0;
    for (const MountainField& f : m.fields()) {
        if (f.owner != kNobody) {
            ++owned;
            CHECK(f.days == 0);
            CHECK(f.need == Fixed::zero());
        } else {
            CHECK(f.days == 3 * kDaysPerYear);
        }
    }
    CHECK(owned >= 3);
    const ZonesData& zd = setup.zones->data();
    for (const MountainPatch& p : m.patches()) {
        if (p.kind == kPatch) CHECK(p.days == zd.sites[p.site].idle_years * kDaysPerYear);
    }
    // Every path open at the founding (ADR 0075): the walks are the same.
    for (std::size_t s = 0; s < zd.sites.size(); ++s) CHECK(m.path_factor(static_cast<std::uint8_t>(s)) == Fixed::one());
    // The thresholds of stage 3: in [4, 8] years, x0.8 on a site that accelerates.
    for (const MountainField& f : m.fields()) {
        const std::int32_t d = m.scrub_days(*setup.world, kField, f.site, f.index);
        const bool fast = zd.sites[f.site].accelerates;
        CHECK(d >= (fast ? 4 * kDaysPerYear * 8 / 10 - 1 : 4 * kDaysPerYear));
        CHECK(d <= 8 * kDaysPerYear);
    }
}

TEST_CASE("Mountain: same seed gives the same world; save, load and continue is identical") {
    FoundingSetup a = founding(17);
    FoundingSetup b = founding(17);
    a.world->step_days(150);
    b.world->step_days(150);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.mountain->state_hash() == b.mountain->state_hash());

    // A field to clear across the winter, saved in the middle.
    const PersonId owner = a.mountain->fields().front().owner;
    REQUIRE(owner != kNobody);
    a.mountain->set_field_for_test(*a.world, a.mountain->fields().size() - 1, owner, 5 * kDaysPerYear);
    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    a.world->step_days(300);
    loaded.step_days(300);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.mountain->state_hash() == a.mountain->state_hash());
}

TEST_CASE("Mountain: a house clears a closed field in the winter mornings and sows it") {
    FoundingSetup setup = founding(23);
    World& world = *setup.world;
    MountainSystem& m = *setup.mountain;
    const PersonId owner = m.fields().front().owner;
    REQUIRE(owner != kNobody);
    // Its field is now a closed one (stage 3), from the next 1 November.
    while (month_of(world.date().day_of_year) != 9 || day_of_month(world.date().day_of_year) != 31) world.step_days(1);
    const std::size_t last = m.fields().size() - 1;
    m.set_field_for_test(world, last, owner, 9 * kDaysPerYear);
    REQUIRE(m.fields()[last].need > Fixed::zero());
    CHECK(m.fields()[last].need == Fixed::lit(22.5));
    const std::array<PersonId, 1> members{owner};
    CHECK(m.field_open_share(setup.founded, members) == Fixed::zero());
    const std::int64_t from = world.days_elapsed();
    std::int64_t days = 0;
    while (m.fields()[last].need > Fixed::zero() && days < 200) {
        world.step_days(1);
        ++days;
        if (m.fields()[last].need > Fixed::zero() && m.fields()[last].done > Fixed::zero()) {
            CHECK(m.field_open_share(setup.founded, members) > Fixed::zero());
        }
    }
    CHECK(m.fields()[last].need == Fixed::zero());
    CHECK(m.fields()[last].days < 30);
    CHECK(count_events(world, event_kind::kCleared, from) >= 1);
    CHECK(m.clear_slots() >= 45);  // 22.5 jornadas at half a jornada a morning, or more when tired
    MESSAGE("22.5 jornadas cleared in " << days << " days, " << m.clear_slots() << " mornings");
}

TEST_CASE("Mountain: a house that takes a closed field on 1 October sows its winter cereal as without one (P983)") {
    const auto winter_per_person = [](const World& world, const FoundingSetup& setup, PersonId member) -> std::int64_t {
        for (const HouseFood& h : setup.food->houses(world, setup.founded)) {
            if (std::find(h.members.begin(), h.members.end(), member) == h.members.end()) continue;
            return (h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]) / static_cast<std::int64_t>(h.members.size());
        }
        return -1;
    };
    for (const bool on_october : {true, false}) {
        CAPTURE(on_october);
        FoundingSetup setup = founding(23);
        World& world = *setup.world;
        MountainSystem& m = *setup.mountain;
        const PersonId owner = m.fields().front().owner;
        const PersonId other = m.fields()[1].owner;
        REQUIRE(owner != kNobody);
        REQUIRE(other != kNobody);
        REQUIRE(setup.agenda->household_of(owner) != setup.agenda->household_of(other));
        // Taken on 1 October (the grace) or the day before (a field of its own
        // that was already closed: no grace).
        const std::int32_t day = on_october ? 1 : 30;
        const std::int32_t month = on_october ? 9 : 8;
        while (month_of(world.date().day_of_year) != month || day_of_month(world.date().day_of_year) != day) world.step_days(1);
        const std::size_t last = m.fields().size() - 1;
        m.set_field_for_test(world, last, owner, 9 * kDaysPerYear);
        const std::array<PersonId, 1> members{owner};
        CHECK(m.winter_grace(world, setup.founded, members) == on_october);
        const std::array<PersonId, 1> others{other};
        CHECK_FALSE(m.winter_grace(world, setup.founded, others));
        while (world.date().day_of_year != setup.food->data().params.day_sow_winter) world.step_days(1);
        REQUIRE(m.fields()[last].need > Fixed::zero());  // the clearing starts in November
        const std::int64_t mine = winter_per_person(world, setup, owner);
        const std::int64_t theirs = winter_per_person(world, setup, other);
        REQUIRE(theirs > 0);
        if (on_october) {
            // Equal per person, but for the rounding of the seed (a few m²).
            CHECK(mine * 1000 >= theirs * 995);
            CHECK(mine * 1000 <= theirs * 1005);
        } else {
            CHECK(mine == 0);
        }
        // Save and load keep the day it was taken (part 2 of the block).
        const std::vector<std::byte> save = world.save();
        WorldConfig config;
        World loaded(config);
        const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
        REQUIRE_MESSAGE(systems, systems.error);
        REQUIRE(loaded.load(save));
        CHECK(systems.mountain->fields()[last].taken_day == m.fields()[last].taken_day);
        CHECK(loaded.state_hash() == world.state_hash());
    }
}

TEST_CASE("Mountain: a free field closes on its own and a path nobody walks is covered, then closed") {
    FoundingSetup setup = founding(31);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const ZonesData& zd = setup.zones->data();
    const std::uint8_t pena = site_code(zd, "pena_suelta");  // the far quarry: nobody goes there unasked
    const std::int64_t start = world.days_elapsed();
    world.step_days(m.data().params.path_covered_days + 1);
    CHECK(m.path_state(m.paths()[pena], world.days_elapsed()) == kCovered);
    CHECK(m.path_factor(pena) == m.data().params.path_factor[kCovered]);
    bool covered = false;
    for (const Event& e : world.events().between(start, world.days_elapsed())) {
        if (e.kind == event_kind::kMountainStage && mountain_value::kind_of(e.value) == kPath &&
            mountain_value::site_of(e.value) == pena && mountain_value::stage_of(e.value) == kCovered) {
            covered = e.day - start == m.data().params.path_covered_days;
        }
    }
    CHECK(covered);
    // The used paths stay open or narrow (MV4): the castro's own mountain.
    const std::uint8_t monte = site_code(zd, "monte_del_castro");
    CHECK(m.path_state(m.paths()[monte], world.days_elapsed()) <= kNarrow);
    // A free field reaches closed scrub at its threshold (MV1).
    std::optional<std::size_t> free_field;
    for (std::size_t i = 0; i < m.fields().size() && !free_field; ++i) {
        if (m.fields()[i].owner == kNobody) free_field = i;
    }
    if (free_field) {
        const MountainField& f = m.fields()[*free_field];
        const std::int32_t scrub = m.scrub_days(world, kField, f.site, f.index);
        if (f.owner == kNobody && f.days < scrub) {
            const std::int64_t wait = scrub - f.days;
            world.step_days(wait);
            if (f.owner == kNobody) CHECK(m.field_stage(world, f) == kScrub);
        }
    }
}

TEST_CASE("Mountain: the cattle keep the castro's mountain from closing; the milk follows the pasture") {
    FoundingSetup setup = founding(41);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const ZonesData& zd = setup.zones->data();
    const std::uint8_t monte = site_code(zd, "monte_del_castro");
    world.step_days(3 * kDaysPerYear);
    // The herd goes to the nearest mountain: a load, a brake, never closed scrub (MV5).
    CHECK(m.sites()[monte].load >= m.data().params.brake_load);
    CHECK(m.sites()[monte].brake != kNoBrake);
    for (const MountainPatch& p : m.patches()) {
        if (p.site == monte) CHECK(m.patch_stage(world, p) <= kGorse);
    }
    const Fixed pasture = m.pasture_factor(setup.founded);
    CHECK(pasture >= m.data().params.pasture_min);
    CHECK(pasture <= Fixed::one());
    MESSAGE("castro's pasture after 3 years: " << pasture.to_double() << ", load " << m.sites()[monte].load.to_double()
                                                << ", goats " << m.sites()[monte].goats.to_double());
}
