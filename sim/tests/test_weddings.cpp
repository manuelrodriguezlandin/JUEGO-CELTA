// The weddings with the neighbours of records, CF18-a (ADR 0094; conflictos.md §18).

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"
#include "galsim/weddings.hpp"
#include "galsim/world.hpp"

using namespace galsim;
using namespace galsim::wedding_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingOptions with_weddings(bool on = true) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.prestige = true;
    options.neighbour_weddings = on;
    return options;
}

// Who may marry out today (why_not == kMay), in id order.
std::vector<PersonId> who_may(const World& world, const FoundingSetup& s) {
    const std::vector<PersonId> houses =
        provisional_households(world, s.agenda->data().params, s.demography, world.days_elapsed());
    std::vector<PersonId> out;
    for (const PersonId id : world.people().living()) {
        if (world.people().all()[id - 1].home != s.founded) continue;
        if (s.weddings->why_not(world, id, houses) == kMay) out.push_back(id);
    }
    return out;
}

// Steps until someone may marry out (at most `days`); kNobody if never.
PersonId step_until_someone_may(World& world, const FoundingSetup& s, std::int64_t days) {
    for (std::int64_t d = 0; d < days; d += 30) {
        const std::vector<PersonId> may = who_may(world, s);
        if (!may.empty()) return may.front();
        world.step_days(30);
    }
    return kNobody;
}

// The nearest castro of records with a weight today.
std::uint8_t open_neighbour(const World& world, const WeddingsSystem& w) {
    const auto feasts = w.feast_days(world);
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        if (w.weight_of(world, c, feasts[c]) > Fixed::zero()) return c;
    }
    return neighbour_code::kCount;
}

}  // namespace

TEST_CASE("vecinos.json carries the CF18 parameters (ADR 0094)") {
    const SiteLoadResult sites = load_sites(kDataDir);
    REQUIRE(sites);
    const NeighbourLoadResult data = load_neighbours(kDataDir + "/vecinos.json", *sites.table);
    REQUIRE_MESSAGE(data, data.error);
    const NeighbourParams& p = data.data->params;
    CHECK(p.wedding_year == Fixed::ratio(15, 100));  // decision 0097 (63 b)
    CHECK(p.wedding_wait_years == 0);
    CHECK(p.wedding_age_max_woman == 40);
    CHECK(p.wedding_age_max_man == 50);
    CHECK(p.tie_age_max == 55);
    CHECK(p.wedding_feast == Fixed::from_int(2));
    CHECK(p.wedding_feast_days == 365);
    CHECK(data.data->neighbours[neighbour_code::kCastrovite].marriage_weight == Fixed::ratio(20, 100));
    CHECK(data.data->neighbours[neighbour_code::kAltoDoCastro].marriage_weight == Fixed::zero());
}

TEST_CASE("Off, or without the neighbours, the weddings change nothing (ADR 0094)") {
    FoundingOptions off = with_weddings(false);
    FoundingOptions plain = with_weddings(false);
    plain.neighbours = false;
    plain.conflicts = false;
    FoundingOptions no_neighbours = with_weddings(true);
    no_neighbours.neighbours = false;
    no_neighbours.conflicts = false;
    FoundingSetup a = create_founding(7, from_bce(300), kDataDir, plain);
    FoundingSetup b = create_founding(7, from_bce(300), kDataDir, no_neighbours);
    FoundingSetup c = create_founding(7, from_bce(300), kDataDir, off);
    REQUIRE(a);
    REQUIRE(b);
    REQUIRE(c);
    CHECK_FALSE(b.weddings->enabled());
    CHECK_FALSE(c.weddings->enabled());
    CHECK_FALSE(c.weddings->has_state());
    a.world->step_days(3 * kDaysPerYear);
    b.world->step_days(3 * kDaysPerYear);
    CHECK(a.world->state_hash() == b.world->state_hash());
}

TEST_CASE("Who may marry out: of the age, single, without an ordinary partner inside (CF18, §18.2)") {
    FoundingSetup s = create_founding(11, from_bce(300), kDataDir, with_weddings());
    REQUIRE(s);
    World& world = *s.world;
    REQUIRE(s.weddings->enabled());
    // Over many months, everyone who may is a single adult of the castro of 21-50, with no
    // ordinary candidate, and a woman of them seeks for the demography.
    std::int64_t seen = 0;
    for (int month = 0; month < 12 * 20; ++month) {
        for (const PersonId id : who_may(world, s)) {
            ++seen;
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, world.days_elapsed());
            CHECK(age >= 18);
            CHECK(age >= (p.sex == Sex::Female ? 19 : 22));
            CHECK(age <= (p.sex == Sex::Female ? 40 : 50));
            CHECK(s.demography->partner_of(id) == kNobody);
            CHECK(s.demography->no_candidates(world, id));
            if (p.sex == Sex::Female) CHECK(s.demography->seeks_partner(world, id));
        }
        world.step_days(30);
    }
    MESSAGE("person-months who may marry out: " << seen);
    // A man with a single woman of his age who seeks and is no kin has a candidate.
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home != s.founded || p.sex != Sex::Male || s.demography->partner_of(id) != kNobody) continue;
        for (const PersonId w : world.people().living()) {
            const Person& q = world.people().all()[w - 1];
            if (q.sex != Sex::Female || !s.demography->seeks_partner(world, w)) continue;
            const std::int64_t gap = q.birth_day > p.birth_day ? q.birth_day - p.birth_day : p.birth_day - q.birth_day;
            if (gap > 3 * kDaysPerYear) continue;
            if (kin_pairing(kinship(world.people(), id, w, Ancestry::kMaxDepth)) != KinPairing::kAllowed) continue;
            CHECK_FALSE(s.demography->no_candidates(world, id));
        }
    }
}

TEST_CASE("A forced wedding: who comes is new, adult and paired; who goes leaves the world (CF18, §18.3)") {
    bool came = false;
    bool went = false;
    for (std::uint64_t seed = 21; seed < 40 && !(came && went); ++seed) {
        FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, with_weddings());
        REQUIRE(s);
        World& world = *s.world;
        const PersonId id = step_until_someone_may(world, s, 15 * kDaysPerYear);
        if (id == kNobody) continue;
        const std::uint8_t code = open_neighbour(world, *s.weddings);
        if (code >= neighbour_code::kCount) continue;
        const std::uint8_t comes = came ? 2 : 1;
        const std::int32_t kin_before = s.neighbours->state(code).kinship;
        const std::size_t people_before = world.people().size();
        s.weddings->force_wedding_for_test(id, code, comes);
        world.step_days(1);
        REQUIRE(s.weddings->weddings().size() == 1);
        const Wedding& w = s.weddings->weddings().front();
        CHECK(w.person == id);
        CHECK(w.neighbour == code);
        CHECK(s.neighbours->state(code).kinship == std::min(100, kin_before + s.neighbours->neighbours().params.kinship_marriage));
        // The event 60 of the day.
        bool event = false;
        for (const Event& e : world.events().between(world.days_elapsed() - 1, world.days_elapsed())) {
            if (e.kind == event_kind::kNeighbourMarriage && e.subject == id) {
                event = true;
                CHECK(wedding_value::neighbour_of(e.value) == code);
                CHECK(wedding_value::comes_of(e.value) == w.comes);
            }
        }
        CHECK(event);
        if (comes == 1) {
            REQUIRE(w.comes);
            REQUIRE(w.partner != kNobody);
            CHECK(world.people().size() == people_before + 1);
            const Person& q = world.people().all()[w.partner - 1];
            CHECK(q.home == s.founded);
            CHECK(q.sex != world.people().all()[id - 1].sex);
            CHECK(People::age_years(q, world.days_elapsed()) >= 18);
            CHECK(s.demography->partner_of(id) == w.partner);
            CHECK(s.weddings->wedding_partner(w.partner) == id);
            came = true;
        } else {
            REQUIRE_FALSE(w.comes);
            CHECK(world.people().all()[id - 1].home == kNoSettlement);
            CHECK_FALSE(world.people().all()[id - 1].is_dead());
            CHECK(s.weddings->away(id));
            world.step_days(3 * kDaysPerYear);
            CHECK_FALSE(world.people().all()[id - 1].is_dead());  // the demography lets them be
            CHECK(s.demography->partner_of(id) == kNobody);
            went = true;
        }
    }
    CHECK(came);
    CHECK(went);
}

TEST_CASE("The practical reasons: whoever has children here never goes (CF18, §18.3)") {
    std::int64_t checked = 0;
    for (std::uint64_t seed = 50; seed < 56; ++seed) {
        FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, with_weddings());
        REQUIRE(s);
        World& world = *s.world;
        for (int month = 0; month < 12 * 30; ++month) {
            world.step_days(30);
            const std::vector<PersonId> houses =
                provisional_households(world, s.agenda->data().params, s.demography, world.days_elapsed());
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home != s.founded) continue;
                std::uint8_t cares = 0;
                const std::uint8_t r = s.weddings->reason_to_stay(world, id, houses, cares);
                if (r == kReasonParents) CHECK(cares != kCaresNone);
                if (r != kReasonParents) CHECK(cares == kCaresNone);
            }
        }
        for (const Wedding& w : s.weddings->weddings()) {
            ++checked;
            if (w.comes) continue;
            // Who went had no child under edad_dependencia living here that day.
            for (const PersonId c : world.people().children_of(w.person)) {
                const Person& child = world.people().all()[c - 1];
                const bool young = w.day - child.birth_day < 14 * kDaysPerYear;
                CHECK_FALSE((young && child.birth_day <= w.day && (!child.is_dead() || child.death_day > w.day) &&
                             child.home == s.founded));
            }
        }
    }
    MESSAGE("weddings checked: " << checked);
}

TEST_CASE("Weddings are deterministic and survive save, load and continue (ADR 0094)") {
    const auto play = [](FoundingSetup& s) {
        World& world = *s.world;
        const PersonId id = step_until_someone_may(world, s, 15 * kDaysPerYear);
        if (id != kNobody) {
            const std::uint8_t code = open_neighbour(world, *s.weddings);
            if (code < neighbour_code::kCount) s.weddings->force_wedding_for_test(id, code, 1);
        }
        world.step_days(40);
        return id;
    };
    FoundingSetup a = create_founding(23, from_bce(300), kDataDir, with_weddings());
    FoundingSetup b = create_founding(23, from_bce(300), kDataDir, with_weddings());
    REQUIRE(a);
    REQUIRE(b);
    const PersonId id = play(a);
    (void)play(b);
    REQUIRE(id != kNobody);
    CHECK(a.world->state_hash() == b.world->state_hash());
    REQUIRE_FALSE(a.weddings->weddings().empty());

    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    World loaded(config);
    REQUIRE(setup_castro(loaded, 0, kDataDir));
    REQUIRE(loaded.load(std::span<const std::byte>(save)));
    CHECK(loaded.state_hash() == a.world->state_hash());
    a.world->step_days(5 * kDaysPerYear);
    loaded.step_days(5 * kDaysPerYear);
    CHECK(loaded.state_hash() == a.world->state_hash());
}

TEST_CASE("A wedding closes a grudge of weight <= 3, never an account of a life (C2 of Iria, P1725)") {
    FoundingSetup s = create_founding(23, from_bce(300), kDataDir, with_weddings());
    REQUIRE(s);
    World& world = *s.world;
    const PersonId id = step_until_someone_may(world, s, 15 * kDaysPerYear);
    REQUIRE(id != kNobody);
    const std::uint8_t code = open_neighbour(world, *s.weddings);
    REQUIRE(code < neighbour_code::kCount);
    // The grudges with that neighbour of weight <= 3 and of a life, before and after.
    const auto count = [&](bool life) {
        std::size_t n = 0;
        for (const Grudge& g : s.conflicts->grudges()) {
            if (g.a == conflict_value::kNoNeighbour && g.b == code && g.until > world.days_elapsed() &&
                (s.conflicts->grudge_weight(g) > 3) == life) {
                ++n;
            }
        }
        return n;
    };
    const std::size_t light = count(false);
    const std::size_t lives = count(true);
    s.weddings->force_wedding_for_test(id, code, 1);
    world.step_days(1);
    REQUIRE(s.weddings->weddings().size() == 1);
    CHECK(count(true) == lives);
    CHECK(count(false) <= light);
    if (light > 0) CHECK(count(false) < light);
}

TEST_CASE("The man who comes to marry never heads her house while she would (P1795, conflictos.md §18.15)") {
    std::int32_t checked = 0;
    for (std::uint64_t seed = 21; seed < 80 && checked < 3; ++seed) {
        FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, with_weddings());
        REQUIRE(s);
        World& world = *s.world;
        PersonId bride = kNobody;
        for (std::int64_t d = 0; d < 15 * kDaysPerYear && bride == kNobody; d += 30) {
            for (const PersonId id : who_may(world, s)) {
                if (world.people().all()[id - 1].sex == Sex::Female) bride = id;
            }
            if (bride == kNobody) world.step_days(30);
        }
        if (bride == kNobody) continue;
        const std::uint8_t code = open_neighbour(world, *s.weddings);
        if (code >= neighbour_code::kCount) continue;
        s.weddings->force_wedding_for_test(bride, code, 1);
        world.step_days(1);
        if (s.weddings->weddings().empty()) continue;
        const Wedding& w = s.weddings->weddings().front();
        REQUIRE(w.partner != kNobody);
        const std::int64_t today = world.days_elapsed();
        const std::vector<PersonId> houses = provisional_households(world, s.agenda->data().params, s.demography, today);
        std::vector<PersonId> members;
        for (const PersonId id : world.people().living()) {
            if (houses[id - 1] != kNobody && houses[id - 1] == houses[bride - 1]) members.push_back(id);
        }
        if (std::find(members.begin(), members.end(), w.partner) == members.end()) continue;  // a house of their own
        // Without him, the house has a head of its own blood: he never is it.
        std::vector<PersonId> blood;
        for (const PersonId id : members) {
            if (id != w.partner) blood.push_back(id);
        }
        const PersonId own = s.assembly->head_by_rule(world, blood, today);
        if (own == kNobody) continue;
        CHECK(s.assembly->head_of(world, members, today) == own);
        CHECK(s.assembly->head_of(world, members, today) != w.partner);
        ++checked;
    }
    CHECK(checked > 0);
}

TEST_CASE("Weddings between neighbours: each pair weighs the lesser peso_boda (P1797)") {
    std::int64_t news = 0;
    std::int64_t castrovite = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, with_weddings());
        REQUIRE(s);
        World& world = *s.world;
        world.step_days(20 * kDaysPerYear);
        for (const Event& e : world.events().between(0, world.days_elapsed())) {
            if (e.kind != event_kind::kNeighbourMarriage || e.subject != 0 || !wedding_value::between_of(e.value)) continue;
            ++news;
            castrovite += wedding_value::neighbour_of(e.value) == neighbour_code::kCastrovite ||
                                  wedding_value::groom_of(e.value) == neighbour_code::kCastrovite
                              ? 1
                              : 0;
        }
    }
    MESSAGE("news of weddings between neighbours: " << news << ", with Castrovite " << castrovite);
    CHECK(news > 0);
    CHECK(castrovite * 3 < news);  // 12 % expected (P1797); before, about 40 %
}
