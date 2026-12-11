#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;
constexpr std::int64_t kYear = kDaysPerYear;

std::size_t living_in(const World& world, SettlementId home) {
    std::size_t n = 0;
    for (const PersonId id : world.people().living()) n += world.people().all()[id - 1].home == home ? 1U : 0U;
    return n;
}

// True if someone of `founded` has a living parent or sibling in `mother`.
bool kin_across(const World& world, SettlementId founded, SettlementId mother) {
    const People& people = world.people();
    auto lives_in = [&](PersonId id, SettlementId home) {
        const Person* p = people.find(id);
        return p != nullptr && !p->is_dead() && p->home == home;
    };
    for (const PersonId id : people.living()) {
        const Person& p = people.all()[id - 1];
        if (p.home != founded) continue;
        if (lives_in(p.mother, mother) || lives_in(p.father, mother)) return true;
        for (const PersonId other : people.living()) {
            const Person& q = people.all()[other - 1];
            if (q.home == mother && p.mother != kNobody && q.mother == p.mother) return true;
        }
    }
    return false;
}

}  // namespace

TEST_CASE("Founding: sizes, spring start, events and whole families") {
    const FoundingOptions options;  // 70 before the departure, 28 leave
    int met = 0;
    int with_kin = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        INFO("seed " << seed);
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
        REQUIRE_MESSAGE(setup, setup.error);
        const World& world = *setup.world;

        // The game starts on the first day of spring of 300 BCE.
        CHECK(world.date().year == from_bce(300));
        CHECK(season_of(world.date().day_of_year) == Season::Spring);
        CHECK(season_of(world.date().day_of_year - 1) == Season::Winter);
        CHECK(setup.start_day == world.days_elapsed());
        CHECK(setup.start_day >= options.history_years * kYear);

        const auto leaving = static_cast<std::int64_t>(living_in(world, setup.founded));
        const auto staying = static_cast<std::int64_t>(living_in(world, setup.mother));
        if (setup.sizes_met) {
            ++met;
            CHECK(leaving >= 28 - 2);
            CHECK(leaving <= 28 + 2);
            CHECK(staying >= 42 - 4);
            CHECK(staying <= 42 + 4);
        }
        CHECK(setup.attempts >= 1);

        // The registry: the mother settlement existed from the start of the
        // history; the new one is founded today, by people from the mother.
        REQUIRE(world.settlements().size() == 2);
        CHECK(world.settlements().find(setup.mother)->name == "Alto do Castro");
        CHECK(world.settlements().find(setup.founded)->name == "Castrolandín");
        CHECK(world.settlements().find(setup.founded)->parent == setup.mother);
        CHECK(world.settlements().find(setup.founded)->founded_day == setup.start_day);

        std::size_t founding_moves = 0;
        bool founded_event = false;
        for (const Event& e : world.events().events()) {
            if (e.kind == event_kind::kSettlementFounded) {
                founded_event = e.day == setup.start_day && e.subject == setup.founded && e.object == setup.mother;
            }
            if (e.kind == event_kind::kMove && event_kind::move_reason_of(e.value) == event_kind::move_reason::kFounding) {
                ++founding_moves;
                CHECK(e.day == setup.start_day);
                CHECK(event_kind::move_origin(e.value) == setup.mother);
            }
        }
        CHECK(founded_event);
        CHECK(founding_moves == static_cast<std::size_t>(leaving));

        // Whole families: couples share a home and young children live with
        // their living mother; everyone in Castrolandín was born in the history.
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const PersonId partner = setup.demography->partner_of(id);
            if (partner != kNobody) CHECK(world.people().all()[partner - 1].home == p.home);
            if (p.mother != kNobody && world.days_elapsed() - p.birth_day < 14 * kYear) {
                const Person& mother = world.people().all()[p.mother - 1];
                if (!mother.is_dead()) CHECK(mother.home == p.home);
            }
            CHECK(setup.naming->name_of(id) != nullptr);
        }
        if (kin_across(world, setup.founded, setup.mother)) ++with_kin;
    }
    MESSAGE("sizes met in " << met << " of 20 seeds; kin across the two castros in " << with_kin);
    CHECK(met >= 18);
    CHECK(with_kin >= 15);
}

TEST_CASE("Founding is deterministic, continues after save and load, and checks its options") {
    FoundingSetup a = create_founding(42, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(42, from_bce(300), kDataDir);
    FoundingSetup c = create_founding(43, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    REQUIRE(c);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.attempts == b.attempts);
    CHECK(a.world->state_hash() != c.world->state_hash());

    // A save loads into a castro world with the same systems and continues in step.
    const std::vector<std::byte> save = a.world->save();
    World resumed(WorldConfig{1, 0});
    REQUIRE(setup_castro(resumed, 0, kDataDir));
    REQUIRE(resumed.load(save));
    CHECK(resumed.state_hash() == a.world->state_hash());
    CHECK(resumed.date().year == from_bce(300));
    a.world->step_days(5 * kYear);
    resumed.step_days(5 * kYear);
    CHECK(resumed.state_hash() == a.world->state_hash());

    // After the founding both castros keep living with the same rules.
    CHECK(living_in(*a.world, a.founded) > 0);
    CHECK(living_in(*a.world, a.mother) > 0);

    FoundingOptions bad;
    bad.group_size = 0;
    CHECK_FALSE(create_founding(1, 0, kDataDir, bad));
    bad = FoundingOptions{};
    bad.group_size = bad.mother_size;
    CHECK_FALSE(create_founding(1, 0, kDataDir, bad));
    bad = FoundingOptions{};
    bad.history_years = 0;
    CHECK_FALSE(create_founding(1, 0, kDataDir, bad));
    bad = FoundingOptions{};
    bad.new_name = "";
    const FoundingSetup failed = create_founding(1, 0, kDataDir, bad);
    CHECK_FALSE(failed);
    CHECK_FALSE(failed.error.empty());
    CHECK_FALSE(create_founding(1, 0, "/no/such/folder"));
}

TEST_CASE("Founding honours other sizes") {
    FoundingOptions big;
    big.mother_size = 100;
    big.group_size = 40;
    FoundingSetup setup = create_founding(7, from_bce(300), kDataDir, big);
    REQUIRE_MESSAGE(setup, setup.error);
    MESSAGE("100/40: attempts " << setup.attempts << ", met " << setup.sizes_met << ", leaving "
                                << living_in(*setup.world, setup.founded) << ", staying "
                                << living_in(*setup.world, setup.mother));
    CHECK(setup.sizes_met);
}
