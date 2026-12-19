// The mountain that comes back, M1a, M1b and M1c (ADR 0075; design monte.md §10).

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/mountain.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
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
    CHECK(p.pasture[2] == Fixed::lit(0.85));  // P985, M1b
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
        // P1011: staggered, «de arriba» (the last) at anios_sin_trabajo.
        if (p.kind == kPatch) CHECK(p.days == zd.sites[p.site].idle_years * kDaysPerYear * (p.index + 1) / p.count);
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

// ---------------------------------------------------------------- M1b, the burn

namespace {

// Steps until the morning of day `doy` of the astronomical year `year` has been lived.
void step_to(World& world, std::int32_t year, std::int32_t doy) {
    while (world.date().year < year || (world.date().year == year && world.date().day_of_year < doy)) world.step_days(1);
}

std::int32_t doy_of(std::int32_t month, std::int32_t day) {  // month 1-12
    for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
        if (month_of(d) == month - 1 && day_of_month(d) == day) return d;
    }
    return 0;
}

OrderRequest order_for(const World& world, std::uint32_t kind, std::uint32_t target, std::array<std::int64_t, 4> params) {
    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = kind;
    r.target = target;
    r.params = params;
    return r;
}

}  // namespace

TEST_CASE("Mountain M1b: the shared mountain by turns, the window's burns, and saving halfway") {
    FoundingSetup setup = founding(3);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const std::int64_t start = world.days_elapsed();
    // The castro's first two windows: in 299 a. C. no patch has its 5 years
    // yet; 298 a. C. is Alto do Castro's (the neighbour may burn, event 84).
    step_to(world, from_bce(297), doy_of(1, 30));
    CHECK(count_events(world, event_kind::kBurn, start) == 0);
    // The winter assembly of 298 a. C. voted the custom's 114 of the braña and the collado.
    std::size_t custom = 0;
    for (const AssemblyDecision& d : setup.assembly->decisions()) {
        if (d.kind == order_kind::kBurnShared && d.order == kNoOrder) {
            ++custom;
            CHECK(d.outcome == assembly_outcome::kPassed);
        }
    }
    CHECK(custom == 2);
    REQUIRE(m.pending().size() >= 2);
    for (const MountainBurn& b : m.pending()) {
        CHECK(b.origin == kOriginAssembly);
        CHECK(b.year == from_bce(297));
    }

    // Saved on the eve of the window, loaded in another world, continued: identical.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    world.step_days(60);
    loaded.step_days(60);
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(systems.mountain->state_hash() == m.state_hash());

    // The burns of the window: done, with their tender pasture and short hunting.
    CHECK(m.burns_done() >= 1);
    std::optional<std::int64_t> burnt_day;
    std::uint8_t burnt_site = 0;
    for (const Event& e : world.events().between(start, world.days_elapsed())) {
        if (e.kind == event_kind::kBurn && mountain_value::stage_of(e.value) == kBurnt) {
            burnt_day = e.day;
            burnt_site = mountain_value::site_of(e.value);
        }
    }
    REQUIRE(burnt_day);
    CHECK(m.hunt_factor(burnt_site, *burnt_day + 1) == m.data().params.hunt_factor);
    CHECK(m.hunt_factor(burnt_site, *burnt_day + m.data().params.hunt_days + 1) == Fixed::one());
    std::int32_t count = 0;
    for (const MountainPatch& p : m.patches()) count += p.site == burnt_site ? 1 : 0;
    CHECK(m.wood_kept(burnt_site, *burnt_day + 1) == Fixed::one() - Fixed::from_raw(Fixed::one().raw() / count));
    CHECK(m.wood_kept(burnt_site, *burnt_day + 2) == Fixed::one());
    // After the window nothing of it is left waiting.
    step_to(world, from_bce(297), doy_of(4, 2));
    for (const MountainBurn& b : m.pending()) CHECK(b.year != from_bce(297));
    // Tender pasture from day 20 until 30 September.
    step_to(world, from_bce(297), doy_of(6, 1));
    for (const MountainPatch& p : m.patches()) {
        if (p.site != burnt_site || p.burns[0] != *burnt_day) continue;
        const MountainParams& mp = m.data().params;
        CHECK(m.patch_pasture(world, p, world.days_elapsed()) == mp.pasture[m.patch_stage(world, p)] * mp.burnt_pasture);
    }
}

TEST_CASE("Mountain M1b: orders 720-722 and the proposal 114 are checked as the design says") {
    FoundingSetup setup = founding(5);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const ZonesData& zd = m.zones()->data();
    const std::uint8_t home = site_code(zd, "monte_del_castro");
    const std::uint8_t brana = site_code(zd, "brana_alta");
    const std::uint8_t collado = site_code(zd, "collado");
    const SettlementId castro = setup.founded;
    const auto reason = [&](OrderId id) { return world.orders().find(id)->reason; };
    const auto status = [&](OrderId id) { return world.orders().find(id)->status; };

    // The shared mountain goes through the assembly, «not this year» too (P861).
    const OrderId shared = world.submit_order(order_for(world, order_kind::kBurn, castro, {brana, 0, kFirstGoodDay, 0}));
    const OrderId shared_no = world.submit_order(order_for(world, order_kind::kBurn, castro, {brana, 0, kNotThisYear, 0}));
    const OrderId bad = world.submit_order(order_for(world, order_kind::kBurn, castro, {home, 2, kFirstGoodDay, 0}));
    const OrderId no = world.submit_order(order_for(world, order_kind::kBurn, castro, {home, 0, kNotThisYear, 0}));
    const OrderId open_path = world.submit_order(order_for(world, order_kind::kOpenPath, castro, {home, 0, 0, 0}));
    const PersonId someone = m.fields().front().owner;
    const OrderId ask = world.submit_order(order_for(world, order_kind::kAskHouseField, someone, {0, 0, 0, 0}));
    world.step_days(1);
    CHECK(reason(shared) == order_reason::kNotPossible);
    CHECK(reason(shared_no) == order_reason::kNotPossible);
    CHECK(reason(bad) == order_reason::kInvalidParams);  // the castro's mountain has one patch
    CHECK(status(no) == OrderStatus::kApplied);
    CHECK(m.blocked(home, m.window_year(world, world.days_elapsed())));
    CHECK(reason(open_path) == order_reason::kNotPossible);  // open at the founding
    CHECK(reason(ask) == order_reason::kNotPossible);        // its field is open

    // The 114 in Alto do Castro's year is refused (P862); in ours, voted.
    step_to(world, from_bce(299), doy_of(12, 20));
    OrderRequest theirs = order_for(world, order_kind::kBurnShared, castro, {collado, 0, 1, 0});
    CHECK(setup.assembly->probe(world, theirs).reason == order_reason::kNotPossible);
    step_to(world, from_bce(298), doy_of(12, 20));
    OrderRequest ours = order_for(world, order_kind::kBurnShared, castro, {collado, 0, 0, 0});  // «no»
    const AssemblyProbe probe = setup.assembly->probe(world, ours);
    CHECK((probe.reason == order_reason::kNone || probe.reason == order_reason::kPostponed ||
           probe.reason == order_reason::kDeclined));
    const OrderId stop = world.submit_order(ours);
    world.step_days(1);
    const bool stopped = status(stop) == OrderStatus::kApplied;
    // The player's 114 replaced the custom's vote of the collado; if it passed, the collado is stopped.
    std::size_t custom_collado = 0;
    for (const AssemblyDecision& d : setup.assembly->decisions()) {
        custom_collado += d.order == kNoOrder && d.approved[0] == collado && d.day == world.days_elapsed() ? 1U : 0U;
    }
    CHECK(custom_collado == 0);
    CHECK(m.blocked(collado, from_bce(297)) == stopped);

    // «Tomorrow» in the window goes the day it applies, whatever the weather,
    // unless another burn has that day (then the next).
    step_to(world, from_bce(297), doy_of(2, 10));
    const std::int64_t before = world.days_elapsed();
    (void)world.submit_order(order_for(world, order_kind::kBurn, castro, {home, 0, kTomorrow, 0}));
    world.step_days(4);
    bool tried = false;
    for (const Event& e : world.events().between(before + 1, before + 4)) {
        tried = tried || (e.kind == event_kind::kBurn && mountain_value::site_of(e.value) == home &&
                          mountain_value::origin_of(e.value) == kOriginOrder);
    }
    CHECK(tried);
}

TEST_CASE("Mountain M1b: the castro's mountain burnt every year loses soil on the third burn") {
    FoundingSetup setup = founding(11);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const std::uint8_t home = site_code(m.zones()->data(), "monte_del_castro");
    std::int32_t burns = 0;
    for (std::int32_t bce = 299; bce >= 294 && burns < 3; --bce) {
        step_to(world, from_bce(bce), doy_of(1, 31));
        (void)world.submit_order(order_for(world, order_kind::kBurn, setup.founded, {home, 0, kFirstGoodDay, 0}));
        step_to(world, from_bce(bce), doy_of(4, 1));
        burns = m.patches()[0].burns[2] != MountainPatch::kNeverBurnt ? 3 : burns;
    }
    const MountainPatch& p = *std::find_if(m.patches().begin(), m.patches().end(), [&](const MountainPatch& x) { return x.site == home; });
    REQUIRE(p.burns[2] != MountainPatch::kNeverBurnt);
    CHECK(p.soil == 1);
    CHECK(count_events(world, event_kind::kSoilLoss, 0) == 1);
    const MountainParams& mp = m.data().params;
    CHECK(m.patch_pasture(world, p, world.days_elapsed()) <= mp.pasture[m.patch_stage(world, p)] * mp.burnt_pasture - mp.soil_loss);
}

// ---------------------------------------------------------------- M1c, the fire that escapes

namespace {

// Equal but for the rounding of the products (a few raw units of Fixed).
bool near(Fixed a, Fixed b) { return a.raw() - b.raw() <= 256 && b.raw() - a.raw() <= 256; }

std::size_t patch_of(const MountainSystem& m, std::uint8_t site, std::uint8_t index) {
    for (std::size_t i = 0; i < m.patches().size(); ++i) {
        if (m.patches()[i].site == site && m.patches()[i].index == index) return i;
    }
    FAIL("no patch");
    return 0;
}

// Steps day by day until a burn of `origin` catches (the evening of its day); its day, or nothing.
std::optional<std::int64_t> step_to_burn(World& world, std::uint8_t origin, std::int32_t days) {
    for (std::int32_t d = 0; d < days; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind == event_kind::kBurn && mountain_value::stage_of(e.value) == kBurnt && mountain_value::origin_of(e.value) == origin) {
                return today;
            }
        }
    }
    return std::nullopt;
}

}  // namespace

TEST_CASE("Mountain M1c: the links of the fire and their chance follow §10.6") {
    FoundingSetup setup = founding(7);
    const World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const ZonesData& zd = m.zones()->data();
    const MountainParams& p = m.data().params;
    const std::uint8_t home = site_code(zd, "monte_del_castro");
    const std::uint8_t collado = site_code(zd, "collado");
    const std::uint8_t vaguada = site_code(zd, "robledal_vaguada");
    std::vector<MountainSystem::FireLink> links;
    m.fire_links(world, kPatch, patch_of(m, home, 0), false, false, p.crew_good, false, links);
    bool to_collado = false, to_wood = false, to_roof = false, to_alto = false;
    std::size_t fields = 0;
    for (const MountainSystem::FireLink& l : links) {
        const Fixed common = p.escape_base * p.escape_many;  // a crew of gente_buena
        if (l.kind == kPatch) {
            CHECK(l.site == collado);
            CHECK(l.index == 0);
            CHECK(l.own);  // our own mountain, without firebreak
            CHECK(l.chance == common * p.escape_fuel[m.patch_stage(world, m.patches()[l.node])] * p.escape_no_firebreak);
            to_collado = true;
        } else if (l.kind == kWood) {
            CHECK(l.site == vaguada);
            CHECK(l.chance == common * p.escape_wood);
            to_wood = true;
        } else if (l.kind == kRoof) {
            CHECK(l.chance == common * p.escape_roof);
            to_roof = true;
        } else if (l.kind == kNeighbour) {
            CHECK(kNeighbourIds[l.index] == "alto_do_castro");
            CHECK(l.chance == common * p.escape_neighbour);
            to_alto = true;
        } else {
            REQUIRE(l.kind == kField);
            CHECK(m.fields()[l.node].owner != kNobody);  // free fields are not nodes
            CHECK_FALSE(l.own);
            ++fields;
        }
    }
    CHECK(to_collado);
    CHECK(to_wood);
    CHECK(to_roof);
    CHECK(to_alto);
    CHECK(fields >= 1);
    // Wind, drought, few people: x4, x3, x2 instead of x0.5; the second round x0.5, without the firebreak.
    std::vector<MountainSystem::FireLink> worse;
    m.fire_links(world, kPatch, patch_of(m, home, 0), true, true, p.crew_min, false, worse);
    REQUIRE(worse.size() == links.size());
    for (std::size_t k = 0; k < links.size(); ++k) {
        CHECK(near(worse[k].chance, links[k].chance / p.escape_many * p.escape_wind * p.escape_drought * p.escape_few));
    }
    std::vector<MountainSystem::FireLink> second;
    m.fire_links(world, kPatch, patch_of(m, home, 0), false, false, p.crew_good, true, second);
    for (std::size_t k = 0; k < links.size(); ++k) {
        CHECK(near(second[k].chance, (links[k].own ? links[k].chance / p.escape_no_firebreak : links[k].chance) * p.escape_second));
    }
    // Across the river (Montesandeu from the vega) x escape_por_rio; never Castroloureiro, Castrovite nor those from outside.
    for (std::size_t i = 0; i < m.fields().size(); ++i) {
        if (m.fields()[i].owner == kNobody) continue;
        m.fire_links(world, kField, i, false, false, p.crew_good, false, links);
        for (const MountainSystem::FireLink& l : links) {
            if (l.kind != kNeighbour) continue;
            const std::string_view id = kNeighbourIds[l.index];
            CHECK((id == "alto_do_castro" || id == "meira" || id == "xinzo" || id == "montesandeu"));
            if (id == "montesandeu") CHECK(near(l.chance, p.escape_base * p.escape_many * p.escape_neighbour * p.escape_river));
        }
    }
}

TEST_CASE("Mountain M1c: an ordered burn that escapes; the food, the construction, the prestige and the conflicts the next morning; saved that evening") {
    FoundingOptions options;
    options.mountain = true;
    options.neighbours = true;
    options.conflicts = true;
    options.prestige = true;
    FoundingSetup setup = create_founding(7, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    MountainSystem& m = *setup.mountain;
    const SettlementId castro = setup.founded;
    const std::uint8_t home = site_code(m.zones()->data(), "monte_del_castro");
    m.set_fire_for_test(1000);  // every link catches
    step_to(world, from_bce(298), doy_of(2, 3));
    const std::int32_t prestige_before = setup.prestige->available(world, castro);
    (void)world.submit_order(order_for(world, order_kind::kBurn, castro, {home, 0, kTomorrow, 0}));
    // P1001: «mañana» that does not catch waits for the first good day.
    const std::optional<std::int64_t> day = step_to_burn(world, kOriginOrder, 50);
    REQUIRE(day);
    // The evening of the burn: an event 81 for each node reached.
    std::vector<Event> fires;
    for (const Event& e : world.events().between(*day, *day)) {
        if (e.kind == event_kind::kFireEscape) fires.push_back(e);
    }
    REQUIRE_FALSE(fires.empty());
    CHECK(m.escapes() == static_cast<std::int64_t>(fires.size()));
    CHECK(m.fire_on(*day));
    bool patch = false, wood = false, neighbour = false;
    std::vector<std::pair<PersonId, std::uint16_t>> sown;  // a member of the house and its loss
    PersonId roof = kNobody;
    for (const Event& e : fires) {
        const std::uint8_t kind = mountain_value::kind_of(e.value);
        CHECK(mountain_value::fire_origin(e.value) == kOriginOrder);
        patch = patch || kind == kPatch;
        wood = wood || kind == kWood;
        neighbour = neighbour || kind == kNeighbour;
        if (kind == kField) {
            const std::uint16_t loss = mountain_value::fire_loss(e.value);
            CHECK(mountain_value::fire_weight(e.value) == (loss > 0 ? 2 : 1));
            if (loss > 0) {
                CHECK(loss >= 100);
                CHECK(loss <= 500);
                sown.emplace_back(static_cast<PersonId>(e.object), loss);
            }
        }
        if (kind == kRoof) roof = static_cast<PersonId>(e.object);
    }
    CHECK(patch);
    CHECK(wood);
    CHECK(neighbour);
    // The prestige: -5 now (counted before it is applied), once.
    CHECK(setup.prestige->available(world, castro) == std::max(0, prestige_before + m.data().params.prestige_escape));
    // The winter sowing of a house reached, before.
    std::vector<std::int64_t> area_before;
    for (const auto& [member, loss] : sown) {
        const HouseFood h = setup.food->group(world, std::array<PersonId, 1>{member}, world.days_elapsed());
        (void)loss;
        area_before.push_back(h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]);
    }

    // Saved that evening, loaded in another world, continued: identical (the readers of the next morning).
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    world.step_days(2);
    loaded.step_days(2);
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(systems.mountain->state_hash() == m.state_hash());

    // The next morning: the wood loses its part, the conflict B with the castro viejo, the trust and the roof.
    const std::int64_t next = *day + 1;
    bool conflict_b = false, trust = false, roof_damage = false;
    for (const Event& e : world.events().between(next, next)) {
        if (e.kind == event_kind::kConflictOpened && ((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF) == conflict_code::kCauseFire) {
            conflict_b = conflict_b || ((static_cast<std::uint64_t>(e.value) >> 48) & 0xFF) != 0;
        }
        if (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kFireOnYours) {
            CHECK(event_kind::trust_delta(e.value) < 0);
            trust = true;
        }
        if (e.kind == event_kind::kWorkDamage && static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32) == event_kind::work_damage::kFire) {
            roof_damage = true;
        }
    }
    CHECK(conflict_b);
    CHECK(trust == (!sown.empty() || roof != kNobody ||
                    std::any_of(fires.begin(), fires.end(), [](const Event& e) { return mountain_value::kind_of(e.value) == kField; })));
    CHECK(roof_damage == (roof != kNobody));
    for (std::size_t k = 0; k < sown.size(); ++k) {
        const HouseFood h = setup.food->group(world, std::array<PersonId, 1>{sown[k].first}, world.days_elapsed());
        const std::int64_t after = h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley];
        CHECK(after < area_before[k]);
        CHECK(after <= area_before[k] * (1000 - sown[k].second) / 1000 + 20);  // the split among the members rounds
    }
    for (const MountainPatch& p : m.patches()) {
        if (p.kind == kWood && p.burns[0] == *day) CHECK(m.wood_kept(p.site, *day + 1) == Fixed::one() - m.data().params.wood_loss);
    }
}

TEST_CASE("Mountain M1c: a house's burn that reaches another house's field opens a conflict A; the same day twice is identical") {
    FoundingOptions options;
    options.mountain = true;
    options.conflicts = true;
    const auto play = [&](std::vector<Event>& out) {
        // Seed 3: the house's crew comes (most houses find nobody free in February; ADR 0075, M1c).
        FoundingSetup setup = create_founding(3, from_bce(300), kDataDir, options);
        REQUIRE_MESSAGE(setup, setup.error);
        World& world = *setup.world;
        MountainSystem& m = *setup.mountain;
        m.set_fire_for_test(1000);
        // Two fields of the same site for two houses: the first closed (the custom of its house burns it).
        std::optional<std::size_t> a, b;
        for (std::size_t i = 0; i < m.fields().size() && !b; ++i) {
            for (std::size_t j = i + 1; j < m.fields().size(); ++j) {
                if (m.fields()[i].site == m.fields()[j].site) {
                    a = i;
                    b = j;
                    break;
                }
            }
        }
        REQUIRE(b);
        std::vector<PersonId> houses;
        for (const MountainField& f : m.fields()) {
            if (f.owner != kNobody && std::find(houses.begin(), houses.end(), setup.agenda->household_of(f.owner)) == houses.end()) {
                houses.push_back(setup.agenda->household_of(f.owner));
            }
        }
        REQUIRE(houses.size() >= 2);
        step_to(world, from_bce(299), doy_of(1, 30));
        m.set_field_for_test(world, *b, houses[1], 0);
        m.set_field_for_test(world, *a, houses[0], 6 * kDaysPerYear);
        REQUIRE(m.fields()[*a].need > Fixed::zero());
        const std::optional<std::int64_t> day = step_to_burn(world, kOriginHouse, 59);
        REQUIRE(day);
        world.step_days(1);
        bool reached = false;
        for (const Event& e : world.events().between(*day, *day + 1)) {
            if (e.kind == event_kind::kFireEscape || e.kind == event_kind::kGrievance || e.kind == event_kind::kConflictOpened) out.push_back(e);
            reached = reached || (e.kind == event_kind::kFireEscape && mountain_value::kind_of(e.value) == kField &&
                                  setup.agenda->household_of(static_cast<PersonId>(e.object)) == houses[1]);
        }
        CHECK(reached);
        bool grievance = false;
        for (const Event& e : world.events().between(*day + 1, *day + 1)) {
            if (e.kind == event_kind::kGrievance && conflict_value::grievance_cause(e.value) == conflict_code::kCauseFire) {
                grievance = true;
                CHECK(e.object == houses[0]);  // the house that burnt, pointed at
            }
        }
        CHECK(grievance);
    };
    std::vector<Event> first, again;
    play(first);
    play(again);
    REQUIRE(first.size() == again.size());
    for (std::size_t k = 0; k < first.size(); ++k) {
        CHECK(first[k].kind == again[k].kind);
        CHECK(first[k].value == again[k].value);
    }
}

// ---------------------------------------------------------------- QA 1 (P1000-P1011)

TEST_CASE("Mountain QA 1: «quemar monte mañana» every day burns once and loses no soil (QM1, P1000, P1001)") {
    // The script of QM1 in the core: from 2 February, an order 720 «mañana»
    // on the castro's mountain every day for 7 days (the text refuses them
    // when writing; here they reach the core).
    FoundingSetup setup = founding(42);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const std::uint8_t home = site_code(m.zones()->data(), "monte_del_castro");
    step_to(world, from_bce(299), doy_of(2, 2));
    const std::int64_t from = world.days_elapsed();
    std::vector<OrderId> orders;
    for (int d = 0; d < 7; ++d) {
        orders.push_back(world.submit_order(order_for(world, order_kind::kBurn, setup.founded, {home, 0, kTomorrow, 0})));
        world.step_days(1);
    }
    world.step_days(20);  // nothing burns afterwards without an order but on a good day (P1001)
    std::size_t burnt = 0;
    std::optional<std::int64_t> burnt_day;
    for (const Event& e : world.events().between(from, world.days_elapsed())) {
        if (e.kind == event_kind::kBurn && mountain_value::stage_of(e.value) == kBurnt && mountain_value::site_of(e.value) == home) {
            ++burnt;
            burnt_day = e.day;
        }
    }
    CHECK(burnt <= 1);
    CHECK(count_events(world, event_kind::kSoilLoss, from) == 0);
    // After it burnt, the orders are refused: the patch is black (stage 0).
    if (burnt_day) {
        for (const OrderId id : orders) {
            const Order* o = world.orders().find(id);
            if (o->day > *burnt_day) CHECK(o->reason == order_reason::kNotPossible);
        }
        CHECK(m.burn_reason(world, home, 0) == order_reason::kNotPossible);
        CHECK(m.burn_reason(world, home, 1) == order_reason::kNotPossible);
    }
}

TEST_CASE("Mountain QA 1: one burn waiting per site, «mañana» spent in one try, black does not burn (P1000, P1001, P1008)") {
    FoundingSetup setup = founding(5);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const std::uint8_t home = site_code(m.zones()->data(), "monte_del_castro");
    // Out of the window «mañana» waits for the first good day (P1008), and a
    // second order replaces the first (P1001).
    step_to(world, from_bce(299), doy_of(1, 10));
    (void)world.submit_order(order_for(world, order_kind::kBurn, setup.founded, {home, 0, kTomorrow, 0}));
    world.step_days(1);
    REQUIRE(m.pending().size() >= 1);
    CHECK(std::all_of(m.pending().begin(), m.pending().end(), [&](const MountainBurn& b) { return b.site != home || b.when == kFirstGoodDay; }));
    (void)world.submit_order(order_for(world, order_kind::kBurn, setup.founded, {home, 1, kFirstGoodDay, 0}));
    world.step_days(1);
    std::size_t waiting = 0;
    for (const MountainBurn& b : m.pending()) {
        if (b.site != home) continue;
        ++waiting;
        CHECK(b.when == kFirstGoodDay);
        CHECK(b.index == 0);
    }
    CHECK(waiting == 1);
    // A black patch is no fuel for the fire that escapes.
    step_to(world, from_bce(299), doy_of(4, 1));
    std::vector<MountainSystem::FireLink> links;
    for (std::size_t i = 0; i < m.patches().size(); ++i) {
        const MountainPatch& p = m.patches()[i];
        if (p.kind != kPatch || p.burns[0] == MountainPatch::kNeverBurnt || m.patch_stage(world, p) != kWorked) continue;
        // Some node links to it: its chance is 0.
        for (std::size_t j = 0; j < m.patches().size(); ++j) {
            if (m.patches()[j].kind != kPatch) continue;
            m.fire_links(world, kPatch, j, true, true, 2, false, links);
            for (const MountainSystem::FireLink& l : links) {
                if (l.kind == kPatch && l.node == i) CHECK(l.chance == Fixed::zero());
            }
        }
    }
}

TEST_CASE("Mountain QA 1: the patches of a site start staggered; the crew of a burn walks its path (P1011, P1007)") {
    FoundingSetup setup = founding(7);
    World& world = *setup.world;
    const MountainSystem& m = *setup.mountain;
    const ZonesData& zd = m.zones()->data();
    for (const MountainPatch& p : m.patches()) {
        if (p.kind != kPatch) continue;
        const std::int32_t full = zd.sites[p.site].idle_years * kDaysPerYear;
        CHECK(p.days == m.founding_days(p));
        CHECK(p.days == full * (p.index + 1) / std::max<std::int32_t>(1, p.count));  // «de arriba», the last, at anios_sin_trabajo
    }
    // The custom burns the collado (P860): its path is walked that day.
    const std::uint8_t collado = site_code(zd, "collado");
    for (int d = 0; d < 3 * kDaysPerYear; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        bool burnt = false;
        for (const Event& e : world.events().between(today, today)) {
            burnt = burnt || (e.kind == event_kind::kBurn && mountain_value::site_of(e.value) == collado &&
                              mountain_value::people_of(e.value) > 0);
        }
        if (!burnt) continue;
        CHECK(m.paths()[collado].last_walked == today);
        world.step_days(60);
        CHECK(m.path_state(m.paths()[collado], world.days_elapsed()) < kCovered);  // QM6: not covered 60 days after
        break;
    }
}

TEST_CASE("Mountain QA 1: what cuts the time in El común (P1004, P1005)") {
    Event e;
    e.kind = event_kind::kFireEscape;
    e.value = mountain_value::fire(kPatch, 0, 0, 0, kOriginOrder, 0, 0, 0);
    CHECK(MountainSystem::cut_of(e) == kCutNone);  // another patch of ours: only the parte
    e.value = mountain_value::fire(kField, 0, 0, 1, kOriginOrder, 0, 0, 0);
    CHECK(MountainSystem::cut_of(e) == kCutEscape);
    e.value = mountain_value::fire(kNeighbour, 0, 0, 1, kOriginCustom, 0, 0, 0);
    CHECK(MountainSystem::cut_of(e) == kCutEscape);
    e.kind = event_kind::kSoilLoss;
    CHECK(MountainSystem::cut_of(e) == kCutSoil);
    e.kind = event_kind::kBurnWarning;
    e.value = mountain_value::pack(kPatch, 0, kMostClosed, kWarnWind);
    CHECK(MountainSystem::cut_of(e) == kCutWind);
    e.value = mountain_value::pack(kPatch, 0, kMostClosed, kWarnLate);
    CHECK(MountainSystem::cut_of(e) == kCutLate);

    // Ten years of the custom: the warnings are of burns of the common, at most
    // one windy one per site and window, and on an eve with wind tomorrow.
    FoundingSetup setup = founding(3);
    World& world = *setup.world;
    world.step_days(10 * kDaysPerYear);
    std::vector<std::pair<std::int32_t, std::uint8_t>> windy;  // (window year, site)
    for (const Event& w : world.events().between(0, world.days_elapsed())) {
        if (w.kind != event_kind::kBurnWarning || mountain_value::stage_of(w.value) != kWarnWind) continue;
        const std::pair<std::int32_t, std::uint8_t> key{setup.mountain->window_year(world, w.day + 1), mountain_value::site_of(w.value)};
        CHECK(std::find(windy.begin(), windy.end(), key) == windy.end());
        windy.push_back(key);
    }
}
