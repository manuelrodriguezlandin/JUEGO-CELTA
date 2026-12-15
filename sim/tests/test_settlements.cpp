#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/world.hpp"

using namespace galsim;

namespace {

constexpr std::int64_t kYear = kDaysPerYear;

DemographyParams bible_params() {
    const DemographyLoadResult loaded = load_demography(GALSIM_DATA_DIR "/demografia.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    return *loaded.params;
}

// Two castros that know each other, like Alto do Castro and Castrolandín.
struct Pair {
    World world;
    DemographySystem* demography = nullptr;
    SettlementId first = kNoSettlement;
    SettlementId second = kNoSettlement;
    Pair(std::uint64_t seed, std::size_t first_size, std::size_t second_size)
        : world(WorldConfig{seed, from_bce(300)}) {
        demography = static_cast<DemographySystem*>(
            world.add_system(std::make_unique<DemographySystem>(bible_params())));
        first = world.add_settlement("Alto do Castro", -200 * kYear);
        second = world.add_settlement("Castrolandín", 0, first);
        demography->add_population(world, first_size, first);
        demography->add_population(world, second_size, second);
    }
};

std::size_t living_in(const World& world, SettlementId home) {
    std::size_t n = 0;
    for (const PersonId id : world.people().living()) n += world.people().all()[id - 1].home == home ? 1U : 0U;
    return n;
}

}  // namespace

TEST_CASE("Settlements: registration rules") {
    Settlements s;
    CHECK(s.add("", 0) == kNoSettlement);
    CHECK(s.add(std::string(Settlements::kMaxNameBytes + 1, 'x'), 0) == kNoSettlement);
    CHECK(s.add("Castrolandín", 0, 1) == kNoSettlement);  // unknown parent
    const SettlementId alto = s.add("Alto do Castro", -100);
    REQUIRE(alto == 1);
    CHECK(s.add("Antes", -200, alto) == kNoSettlement);  // founded before its parent
    const SettlementId landin = s.add("Castrolandín", 0, alto);
    REQUIRE(landin == 2);
    CHECK(s.size() == 2);
    CHECK(s.find(landin)->parent == alto);
    CHECK(s.find(landin)->name == "Castrolandín");
    CHECK(s.find(kNoSettlement) == nullptr);
    CHECK(s.find(3) == nullptr);
    CHECK(s.contains(alto));
    CHECK_FALSE(s.contains(kNoSettlement));
}

TEST_CASE("Settlements: hash, save and load") {
    Settlements s;
    REQUIRE(s.add("Alto do Castro", -100) != kNoSettlement);
    REQUIRE(s.add("Castrolandín", 0, 1) != kNoSettlement);
    Writer out;
    s.save(out);
    Settlements copy;
    Reader in(out.bytes());
    REQUIRE(copy.load(in));
    CHECK(in.at_end());
    CHECK(copy.hash() == s.hash());
    CHECK(copy.size() == 2);
    for (std::size_t i = 0; i < copy.size(); ++i) CHECK(copy.all()[i] == s.all()[i]);

    Settlements renamed;
    REQUIRE(renamed.add("Alto do Castro", -100) != kNoSettlement);
    REQUIRE(renamed.add("Castrolandin", 0, 1) != kNoSettlement);
    CHECK(renamed.hash() != s.hash());

    SUBCASE("a parent that does not exist yet is rejected") {
        std::vector<std::byte> bytes = out.bytes();
        // The last field is the parent of record 2; point it at itself.
        bytes[bytes.size() - 4] = std::byte{2};
        Settlements target = copy;
        Reader bad(bytes);
        CHECK_FALSE(target.load(bad));
        CHECK(target.hash() == s.hash());
    }
    SUBCASE("a huge count is rejected") {
        std::vector<std::byte> bytes = out.bytes();
        bytes[3] = std::byte{0x7F};
        Settlements target;
        Reader bad(bytes);
        CHECK_FALSE(target.load(bad));
        CHECK(target.size() == 0);
    }
}

TEST_CASE("World: settlements, homes and moves are checked and logged") {
    World world(WorldConfig{7, from_bce(300)});
    CHECK(world.add_settlement("Futuro", 1) == kNoSettlement);  // not founded yet
    const SettlementId alto = world.add_settlement("Alto do Castro", -50 * kYear);
    REQUIRE(alto != kNoSettlement);
    CHECK(world.events().size() == 0);  // a pre-existing settlement has no event

    CHECK(world.add_founder(-20 * kYear, Sex::Female, kNobody, kNobody, 9) == kNobody);  // unknown home
    const PersonId mother = world.add_founder(-20 * kYear, Sex::Female, kNobody, kNobody, alto);
    REQUIRE(mother != kNobody);
    world.step_days(1);
    const PersonId child = world.record_birth(Sex::Male, mother);
    REQUIRE(child != kNobody);
    CHECK(world.people().find(child)->home == alto);  // born at the mother's home

    const SettlementId landin = world.found_settlement("Castrolandín", alto);
    REQUIRE(landin != kNoSettlement);
    const Event& founded = world.events().events().back();
    CHECK(founded.kind == event_kind::kSettlementFounded);
    CHECK(founded.subject == landin);
    CHECK(founded.object == alto);
    CHECK(world.settlements().find(landin)->founded_day == world.days_elapsed());

    CHECK_FALSE(world.move_person(mother, alto, event_kind::move_reason::kFounding));  // already there
    CHECK_FALSE(world.move_person(mother, 9, event_kind::move_reason::kFounding));     // unknown
    CHECK_FALSE(world.move_person(kNobody, landin, event_kind::move_reason::kFounding));
    REQUIRE(world.move_person(mother, landin, event_kind::move_reason::kFounding));
    const Event& moved = world.events().events().back();
    CHECK(moved.kind == event_kind::kMove);
    CHECK(moved.subject == mother);
    CHECK(moved.object == landin);
    CHECK(event_kind::move_origin(moved.value) == alto);
    CHECK(event_kind::move_reason_of(moved.value) == event_kind::move_reason::kFounding);
    CHECK(world.people().find(mother)->home == landin);

    REQUIRE(world.record_death(child, 0));
    CHECK_FALSE(world.move_person(child, landin, event_kind::move_reason::kFollowsParent));  // the dead stay
    CHECK(world.people().find(child)->home == alto);
}

TEST_CASE("World: settlements and homes survive save and load; bad homes are rejected") {
    Pair pair(31, 40, 30);
    pair.world.step_days(5 * kYear);
    const std::uint64_t h = pair.world.state_hash();
    const std::vector<std::byte> save = pair.world.save();

    World target(WorldConfig{1, from_bce(300)});  // different seed: everything comes from the save
    target.add_system(std::make_unique<DemographySystem>(bible_params()));
    REQUIRE(target.load(save));
    CHECK(target.state_hash() == h);
    CHECK(target.settlements().size() == 2);
    CHECK(target.settlements().find(2)->name == "Castrolandín");

    // Continue both: identical.
    pair.world.step_days(3 * kYear);
    target.step_days(3 * kYear);
    CHECK(target.state_hash() == pair.world.state_hash());

    // A person whose home is beyond the registered settlements is rejected.
    // The founder's record is found by its contents (sex, birth day, death
    // day, mother, father), and the home follows it.
    World one(WorldConfig{31, from_bce(300)});
    const SettlementId only = one.add_settlement("Alto do Castro", -10 * kYear);
    REQUIRE(one.add_founder(-30 * kYear, Sex::Male, kNobody, kNobody, only) != kNobody);
    std::vector<std::byte> bytes = one.save();
    World victim(WorldConfig{1, from_bce(300)});
    REQUIRE(victim.load(bytes));
    CHECK(victim.people().find(1)->home == only);
    std::vector<std::byte> record;
    const auto put = [&](std::uint64_t value, int width) {
        for (int i = 0; i < width; ++i) record.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFFU));
    };
    put(static_cast<std::uint64_t>(Sex::Male), 1);
    put(static_cast<std::uint64_t>(-30 * kYear), 8);
    put(static_cast<std::uint64_t>(victim.people().find(1)->death_day), 8);
    put(kNobody, 4);
    put(kNobody, 4);
    const auto found = std::search(bytes.begin(), bytes.end(), record.begin(), record.end());
    REQUIRE(found != bytes.end());
    const auto home = static_cast<std::size_t>(found - bytes.begin()) + record.size();
    REQUIRE(bytes[home] == std::byte{1});
    bytes[home] = std::byte{2};  // home 2 does not exist
    const std::uint64_t before = victim.state_hash();
    CHECK_FALSE(victim.load(bytes));
    CHECK(victim.state_hash() == before);
}

TEST_CASE("Demography: couples from two settlements share a home and children follow") {
    Pair pair(2026, 42, 28);
    pair.world.step_days(40 * kYear);
    const World& world = pair.world;

    std::size_t unions = 0;
    std::size_t across = 0;  // each union between two settlements moves exactly one partner
    std::size_t followers = 0;
    for (const Event& e : world.events().events()) {
        if (e.kind == event_kind::kUnion) ++unions;
        if (e.kind != event_kind::kMove) continue;
        const std::uint32_t reason = event_kind::move_reason_of(e.value);
        if (reason == event_kind::move_reason::kUnion) ++across;
        if (reason == event_kind::move_reason::kFollowsParent) ++followers;
        CHECK(event_kind::move_origin(e.value) != e.object);
    }
    MESSAGE("unions " << unions << ", across settlements " << across << ", children who followed " << followers);
    CHECK(unions > 10);
    CHECK(across > 0);       // with 28-42 people, some partners come from the other castro
    CHECK(across < unions);  // but most unions stay at home

    // Living couples share a home; young children live with their living mother.
    const std::int64_t today = world.days_elapsed();
    const std::int64_t dependent = 14 * kYear;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        const PersonId partner = pair.demography->partner_of(id);
        if (partner != kNobody) CHECK(world.people().all()[partner - 1].home == p.home);
        if (p.mother != kNobody && today - p.birth_day < dependent) {
            const Person& mother = world.people().all()[p.mother - 1];
            if (!mother.is_dead()) CHECK(mother.home == p.home);
        }
        CHECK((p.home == pair.first || p.home == pair.second));
    }
    CHECK(living_in(world, pair.first) + living_in(world, pair.second) == world.people().living().size());
}

TEST_CASE("Demography with two settlements is deterministic and unaffected by unrelated settlements") {
    Pair a(77, 40, 30);
    Pair b(77, 40, 30);
    a.world.step_days(25 * kYear);
    b.world.step_days(25 * kYear);
    CHECK(a.world.state_hash() == b.world.state_hash());

    // Without settlements nobody is penalised: a single community behaves as before.
    World alone(WorldConfig{77, from_bce(300)});
    auto* demography =
        static_cast<DemographySystem*>(alone.add_system(std::make_unique<DemographySystem>(bible_params())));
    demography->add_population(alone, 70);
    alone.step_days(25 * kYear);
    for (const Event& e : alone.events().events()) CHECK(e.kind != event_kind::kMove);
}
