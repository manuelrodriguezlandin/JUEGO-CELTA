#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "galsim/demography.hpp"
#include "galsim/epochs.hpp"
#include "galsim/names.hpp"
#include "galsim/naming.hpp"
#include "galsim/people.hpp"
#include "galsim/scenario.hpp"
#include "galsim/serialization.hpp"
#include "galsim/world.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

World make_world(std::uint64_t seed, std::int32_t start_year) {
    WorldConfig config;
    config.seed = seed;
    config.start_year = start_year;
    return World(config);
}

NameTable shipped_names() {
    NameLoadResult loaded = load_names(kDataDir + "/nombres.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    return std::move(*loaded.table);
}

EpochTable shipped_epochs() {
    EpochLoadResult loaded = load_epochs(kDataDir + "/epocas.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    return std::move(*loaded.table);
}

// Name ids of everyone in the world, in id order ("" for nobody named).
std::vector<std::string> name_ids(const World& world, const NamingSystem& naming) {
    std::vector<std::string> ids;
    for (const Person& person : world.people().all()) {
        const PersonalName* name = naming.name_of(person.id);
        ids.push_back(name != nullptr ? name->id : "");
    }
    return ids;
}

std::vector<std::byte> naming_save(const NamingSystem& naming) {
    Writer out;
    naming.save(out);
    return out.bytes();
}

}  // namespace

TEST_CASE("Every person of an Iron Age castro gets a name of their sex, founders and newborns alike") {
    World world = make_world(20261210, from_bce(300));
    const CastroSetup setup = setup_castro(world, 80, kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.naming != nullptr);

    // Founders are named as soon as the castro exists, before the first day.
    for (const Person& person : world.people().all()) CHECK(setup.naming->name_of(person.id) != nullptr);

    world.step_days(10 * kDaysPerYear);
    REQUIRE(world.people().size() > 80);  // Some births happened.
    std::size_t named = 0;
    for (const Person& person : world.people().all()) {
        const PersonalName* name = setup.naming->name_of(person.id);
        INFO("person " << person.id);
        REQUIRE(name != nullptr);
        CHECK(name->sex == person.sex);
        CHECK(name->usable_in("hierro_ii"));
        ++named;
    }
    CHECK(named == world.people().size());
    CHECK(setup.naming->name_of(kNobody) == nullptr);
    CHECK(setup.naming->name_of(static_cast<PersonId>(world.people().size() + 1)) == nullptr);
}

TEST_CASE("Living brothers and sisters do not share a name") {
    World world = make_world(20261211, from_bce(300));
    const CastroSetup setup = setup_castro(world, 120, kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    world.step_days(40 * kDaysPerYear);
    const std::span<const Person> people = world.people().all();
    std::size_t checked = 0;
    std::size_t clashes = 0;
    for (const Person& child : people) {
        if (child.mother == kNobody) continue;
        for (PersonId id = 1; id < child.id; ++id) {
            const Person& other = people[id - 1];
            const bool sibling = other.mother == child.mother ||
                                 (child.father != kNobody && other.father == child.father);
            const bool alive_at_birth = !other.is_dead() || other.death_day > child.birth_day;
            if (!sibling || !alive_at_birth) continue;
            ++checked;
            if (setup.naming->name_of(id) == setup.naming->name_of(child.id)) ++clashes;
        }
    }
    INFO("sibling pairs = " << checked << ", clashes = " << clashes);
    CHECK(checked > 200);
    // The draw leaves out the names of living siblings (only five women's names
    // today, so without it clashes would be common in large families).
    CHECK(clashes == 0);
}

TEST_CASE("Nobody gets the name of the parent of their sex, alive or dead, while the list has another") {
    // Iria, pueblos-y-onomastica.md §4.6: "Albura, hija de Albura" reads as a
    // typo and has no documented basis as a custom (ADR 0030).
    World world = make_world(20261211, from_bce(300));
    const CastroSetup setup = setup_castro(world, 120, kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    world.step_days(40 * kDaysPerYear);
    const std::span<const Person> people = world.people().all();
    std::size_t daughters = 0;
    std::size_t sons = 0;
    std::size_t clashes = 0;
    for (const Person& child : people) {
        const PersonId parent = child.sex == Sex::Female ? child.mother : child.father;
        if (parent == kNobody || setup.naming->name_of(parent) == nullptr) continue;
        (child.sex == Sex::Female ? daughters : sons) += 1;
        if (setup.naming->name_of(parent) == setup.naming->name_of(child.id)) ++clashes;
    }
    INFO("daughters = " << daughters << ", sons = " << sons << ", clashes = " << clashes);
    CHECK(daughters > 100);
    CHECK(sons > 50);
    CHECK(clashes == 0);
}

TEST_CASE("Living people of a castro born less than 15 years apart do not share a name while the list allows it") {
    World world = make_world(42, from_bce(300));
    const CastroSetup setup = setup_castro(world, 40, kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    world.step_days(50 * kDaysPerYear);
    const std::span<const Person> people = world.people().all();
    const NameTable& table = setup.naming->names();
    std::size_t checked = 0;
    std::size_t clashes = 0;
    for (const Person& person : people) {
        // Who was alive in the castro when the person was named (at birth, or at
        // setup for the founders, who are named together).
        const bool founder = person.mother == kNobody && person.father == kNobody;
        std::vector<const PersonalName*> cohort;
        std::vector<PersonId> cohort_ids;
        std::vector<const PersonalName*> taken;  // cohort and living siblings of the same sex
        for (PersonId id = 1; id < person.id; ++id) {
            const Person& other = people[id - 1];
            const bool alive = founder || other.death_day > person.birth_day;
            const bool sibling = (person.mother != kNobody && other.mother == person.mother) ||
                                 (person.father != kNobody && other.father == person.father);
            if (alive && sibling && other.sex == person.sex) taken.push_back(setup.naming->name_of(id));
            // The parent of the same sex, alive or dead (ADR 0030).
            if (id == (person.sex == Sex::Female ? person.mother : person.father)) {
                taken.push_back(setup.naming->name_of(id));
            }
            const std::int64_t gap = other.birth_day - person.birth_day;
            if (!alive || other.sex != person.sex || gap >= 15 * kDaysPerYear || gap <= -15 * kDaysPerYear) continue;
            cohort.push_back(setup.naming->name_of(id));
            cohort_ids.push_back(id);
            taken.push_back(setup.naming->name_of(id));
        }
        // Skip the cases where the cohort already used every name of the list.
        const std::vector<const PersonalName*> pool = table.candidates(person.sex, "hierro_ii");
        const bool exhausted = std::all_of(pool.begin(), pool.end(), [&](const PersonalName* name) {
            return std::find(taken.begin(), taken.end(), name) != taken.end();
        });
        if (exhausted || cohort.empty()) continue;
        ++checked;
        for (const PersonId id : cohort_ids) {
            if (setup.naming->name_of(id) == setup.naming->name_of(person.id)) ++clashes;
        }
    }
    INFO("people checked = " << checked << ", clashes = " << clashes);
    CHECK(checked > 40);
    CHECK(clashes == 0);
}

TEST_CASE("Names are deterministic and do not touch the rest of the simulation") {
    World a = make_world(99, from_bce(300));
    World b = make_world(99, from_bce(300));
    const CastroSetup sa = setup_castro(a, 60, kDataDir);
    const CastroSetup sb = setup_castro(b, 60, kDataDir);
    REQUIRE(sa);
    REQUIRE(sb);
    a.step_days(6 * kDaysPerYear);
    b.step_days(6 * kDaysPerYear);
    CHECK(a.state_hash() == b.state_hash());
    CHECK(name_ids(a, *sa.naming) == name_ids(b, *sb.naming));

    // The same castro without the naming system has the same people: names use
    // their own random streams and never change who is born or dies.
    DemographyLoadResult params = load_demography(kDataDir + "/demografia.json");
    REQUIRE_MESSAGE(params, params.error);
    World c = make_world(99, from_bce(300));
    auto* demography = static_cast<DemographySystem*>(c.add_system(std::make_unique<DemographySystem>(*params.params)));
    demography->add_population(c, 60, c.add_settlement("Castro", c.days_elapsed()));
    c.step_days(6 * kDaysPerYear);
    REQUIRE(c.people().size() == a.people().size());
    for (std::size_t i = 0; i < c.people().size(); ++i) CHECK(c.people().all()[i] == a.people().all()[i]);

    // Different seeds give a different set of names (overwhelmingly likely with
    // dozens of people drawing from the list).
    World d = make_world(100, from_bce(300));
    const CastroSetup sd = setup_castro(d, 60, kDataDir);
    REQUIRE(sd);
    CHECK(name_ids(d, *sd.naming) != name_ids(a, *sa.naming));
}

TEST_CASE("Before the Iron Age nobody gets an attested name") {
    World world = make_world(5, from_bce(4000));  // Neolithic.
    const CastroSetup setup = setup_castro(world, 30, kDataDir);
    REQUIRE(setup);
    world.step_days(2 * kDaysPerYear);
    for (const Person& person : world.people().all()) CHECK(setup.naming->name_of(person.id) == nullptr);
}

TEST_CASE("Naming survives save and load, and keeps naming newcomers identically") {
    World original = make_world(4242, from_bce(300));
    const CastroSetup so = setup_castro(original, 70, kDataDir);
    REQUIRE(so);
    original.step_days(5 * kDaysPerYear);
    const std::vector<std::byte> save = original.save();

    World restored = make_world(4242, from_bce(300));
    const CastroSetup sr = setup_castro(restored, 0, kDataDir);
    REQUIRE(sr);
    REQUIRE(restored.load(std::span<const std::byte>(save)));
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(name_ids(restored, *sr.naming) == name_ids(original, *so.naming));

    original.step_days(5 * kDaysPerYear);
    restored.step_days(5 * kDaysPerYear);
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(name_ids(restored, *sr.naming) == name_ids(original, *so.naming));
}

TEST_CASE("Naming rejects saves made with another name list or with impossible names") {
    World world = make_world(7, from_bce(300));
    const CastroSetup setup = setup_castro(world, 20, kDataDir);
    REQUIRE(setup);
    const std::vector<std::byte> good = naming_save(*setup.naming);

    SUBCASE("a good save loads into a system with the same list") {
        NamingSystem other(shipped_names(), shipped_epochs());
        Reader in{std::span<const std::byte>(good)};
        CHECK(other.load(in));
        CHECK(other.state_hash() == setup.naming->state_hash());
    }

    SUBCASE("a different name list is refused") {
        NameTable names = shipped_names();
        std::vector<PersonalName> fewer = names.all();
        fewer.pop_back();
        NamingSystem other(NameTable(std::move(fewer)), shipped_epochs());
        const std::uint64_t before = other.state_hash();
        Reader in{std::span<const std::byte>(good)};
        CHECK_FALSE(other.load(in));
        CHECK(other.state_hash() == before);
    }

    SUBCASE("an index past the end of the list is refused") {
        std::vector<std::byte> bad = good;
        REQUIRE(bad.size() >= 8 + 4 + 2);
        // First person's name: little-endian u16 right after fingerprint and count.
        bad[12] = std::byte{0xFF};
        bad[13] = std::byte{0xFF};
        NamingSystem other(shipped_names(), shipped_epochs());
        Reader in{std::span<const std::byte>(bad)};
        CHECK_FALSE(other.load(in));
    }

    SUBCASE("a count larger than the data is refused") {
        std::vector<std::byte> bad = good;
        bad[11] = std::byte{0x7F};  // Top byte of the u32 count.
        NamingSystem other(shipped_names(), shipped_epochs());
        Reader in{std::span<const std::byte>(bad)};
        CHECK_FALSE(other.load(in));
    }
}
