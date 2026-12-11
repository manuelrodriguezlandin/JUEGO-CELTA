#include <doctest.h>

#include <memory>
#include <ostream>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

using namespace galsim;

namespace {

constexpr std::int64_t kYear = kDaysPerYear;

// Mother (born -25 y), father (born -30 y) and their child born on day 0.
struct Family {
    People people;
    PersonId mother = people.add(-25 * kYear, Sex::Female);
    PersonId father = people.add(-30 * kYear, Sex::Male);
    PersonId child = people.add(0, Sex::Male, mother, father);
};

}  // namespace

TEST_CASE("People: ids are dense, start at 1 and are never reused") {
    Family f;
    CHECK(f.mother == 1);
    CHECK(f.father == 2);
    CHECK(f.child == 3);
    REQUIRE(f.people.size() == 3);
    REQUIRE(f.people.find(f.child) != nullptr);
    CHECK(f.people.find(f.child)->mother == f.mother);
    CHECK(f.people.find(f.child)->father == f.father);
    CHECK(f.people.find(kNobody) == nullptr);
    CHECK(f.people.find(4) == nullptr);

    REQUIRE(f.people.kill(f.child, 10));
    const PersonId next = f.people.add(400, Sex::Female, f.mother, f.father);
    CHECK(next == 4);  // The dead keep their id.
    CHECK(f.people.find(f.child)->is_dead());
    CHECK(f.people.children_of(f.mother) == std::vector<PersonId>{3, 4});
    CHECK(f.people.children_of(next).empty());
}

TEST_CASE("People: impossible births are rejected") {
    Family f;
    const std::size_t before = f.people.size();
    CHECK(f.people.add(0, Sex::Female, 99) == kNobody);                  // Unknown mother.
    CHECK(f.people.add(0, Sex::Female, f.father) == kNobody);            // Mother must be female.
    CHECK(f.people.add(0, Sex::Female, kNobody, f.mother) == kNobody);   // Father must be male.
    CHECK(f.people.add(-26 * kYear, Sex::Male, f.mother) == kNobody);    // Before the mother's birth.
    CHECK(f.people.add(-25 * kYear, Sex::Male, f.mother) == kNobody);    // Same day as the mother's birth.
    CHECK(f.people.add(0, Sex::Male, kNobody, f.child) == kNobody);      // Father born that same day.
    CHECK(f.people.add(0, static_cast<Sex>(7)) == kNobody);              // Invalid sex.
    CHECK(f.people.size() == before);

    // Mother dead before the birth: impossible. Father dead a few months before: possible.
    REQUIRE(f.people.kill(f.father, 100));
    CHECK(f.people.add(200, Sex::Female, f.mother, f.father) != kNobody);
    CHECK(f.people.add(100 + People::kMaxPosthumousDays + 1, Sex::Female, f.mother, f.father) == kNobody);
    REQUIRE(f.people.kill(f.mother, 500));
    CHECK(f.people.add(501, Sex::Female, f.mother) == kNobody);
}

TEST_CASE("People: deaths keep the records and the living list consistent") {
    Family f;
    CHECK(f.people.living().size() == 3);
    CHECK_FALSE(f.people.kill(kNobody, 5));
    CHECK_FALSE(f.people.kill(42, 5));
    CHECK_FALSE(f.people.kill(f.child, -1));             // Before birth.
    CHECK_FALSE(f.people.kill(f.mother, -1));            // Before her child's birth.
    CHECK_FALSE(f.people.kill(f.father, -People::kMaxPosthumousDays - 1));
    CHECK(f.people.kill(f.father, -100));                // Posthumous child: allowed.
    CHECK_FALSE(f.people.kill(f.father, 10));            // Already dead.

    REQUIRE(f.people.living().size() == 2);
    CHECK(f.people.living()[0] == f.mother);
    CHECK(f.people.living()[1] == f.child);
    const Person& father = *f.people.find(f.father);
    CHECK(father.alive_on(-101));
    CHECK_FALSE(father.alive_on(-100));
}

TEST_CASE("People: ages are completed years") {
    Family f;
    const Person& mother = *f.people.find(f.mother);
    CHECK(People::age_years(mother, 0) == 25);
    CHECK(People::age_years(mother, -1) == 24);
    const Person& child = *f.people.find(f.child);
    CHECK(People::age_years(child, 0) == 0);
    CHECK(People::age_years(child, kYear - 1) == 0);
    CHECK(People::age_years(child, kYear) == 1);
    CHECK(People::age_years(child, -1) == -1);
}

TEST_CASE("People: hash, save and load") {
    Family f;
    REQUIRE(f.people.kill(f.father, 50));
    const std::uint64_t h = f.people.hash();

    Writer out;
    f.people.save(out);
    People copy;
    Reader in(out.bytes());
    REQUIRE(copy.load(in));
    CHECK(in.at_end());
    CHECK(copy.hash() == h);
    CHECK(copy.size() == f.people.size());
    CHECK(copy.living().size() == f.people.living().size());
    for (std::size_t i = 0; i < copy.size(); ++i) CHECK(copy.all()[i] == f.people.all()[i]);

    // The hash sees every field.
    People other = copy;
    REQUIRE(other.add(60, Sex::Female, f.mother) != kNobody);
    CHECK(other.hash() != h);

    SUBCASE("a corrupted record is rejected and leaves the target unchanged") {
        std::vector<std::byte> bytes = out.bytes();
        // Record 3 (the child) starts after the count (8) and two records (29 each);
        // make its mother id point to itself (offset of `mother` = 1 + 8 + 8).
        const std::size_t mother_at = 8 + 2 * 29 + 17;
        bytes[mother_at] = std::byte{3};
        People target = copy;
        Reader bad(bytes);
        CHECK_FALSE(target.load(bad));
        CHECK(target.hash() == h);
    }
    SUBCASE("a death before a child's birth is rejected") {
        std::vector<std::byte> bytes = out.bytes();
        // Mother's death_day (record 1, offset 1 + 8) set to day -1 < child's birth.
        Writer patched;
        patched.i64(-1);
        for (std::size_t i = 0; i < 8; ++i) bytes[8 + 9 + i] = patched.bytes()[i];
        People target;
        Reader bad(bytes);
        CHECK_FALSE(target.load(bad));
    }
    SUBCASE("a truncated or oversized count is rejected") {
        std::vector<std::byte> bytes = out.bytes();
        bytes.pop_back();
        People target;
        Reader truncated(bytes);
        CHECK_FALSE(target.load(truncated));
        Writer huge;
        huge.u64(1ULL << 40);
        Reader oversized(huge.bytes());
        CHECK_FALSE(target.load(oversized));
    }
}

namespace {

// Each day, a random living woman of 18-40 may give birth; anyone may die.
class LifeSystem final : public System {
public:
    std::string_view name() const noexcept override { return "test.life"; }
    void on_day(World& world) override {
        const auto living = world.people().living();
        const std::vector<PersonId> snapshot(living.begin(), living.end());
        for (const PersonId id : snapshot) {
            Rng rng = world.stream((static_cast<std::uint64_t>(id) << 32) ^
                                   static_cast<std::uint64_t>(world.days_elapsed()));
            const Person& person = *world.people().find(id);
            const std::int64_t age = People::age_years(person, world.days_elapsed());
            if (rng.uniform_int(0, 40 * 365) == 0) {
                world.record_death(id, 1);
                continue;
            }
            if (person.sex == Sex::Female && age >= 18 && age <= 40 && rng.uniform_int(0, 3 * 365) == 0) {
                PersonId father = kNobody;
                for (const PersonId other : snapshot) {
                    const Person& candidate = *world.people().find(other);
                    if (candidate.sex == Sex::Male && candidate.alive_on(world.days_elapsed()) &&
                        People::age_years(candidate, world.days_elapsed()) >= 18) {
                        father = other;
                        break;
                    }
                }
                const Sex sex = rng.uniform_int(0, 1) == 0 ? Sex::Female : Sex::Male;
                world.record_birth(sex, id, father);
            }
        }
    }
};

World make_village(std::uint64_t seed) {
    World world(WorldConfig{seed, from_bce(300)});
    world.add_system(std::make_unique<LifeSystem>());
    for (int i = 0; i < 30; ++i) {
        const Sex sex = i % 2 == 0 ? Sex::Female : Sex::Male;
        REQUIRE(world.add_founder(-(15 + i) * kYear - i, sex) != kNobody);
    }
    return world;
}

}  // namespace

TEST_CASE("World: births and deaths are logged, deterministic and survive save/load") {
    World a = make_village(7);
    World b = make_village(7);
    a.step_days(5 * 365);
    b.step_days(5 * 365);
    CHECK(a.state_hash() == b.state_hash());
    CHECK(a.people().size() > 30);  // Some births happened.

    std::size_t births = 0, deaths = 0;
    for (const Event& event : a.events().events()) {
        if (event.kind == event_kind::kBirth) {
            ++births;
            const Person& child = *a.people().find(event.subject);
            CHECK(child.birth_day == event.day);
            CHECK(child.mother == event.object);
        } else if (event.kind == event_kind::kDeath) {
            ++deaths;
            CHECK(a.people().find(event.subject)->death_day == event.day);
        }
    }
    CHECK(births == a.people().size() - 30);
    CHECK(deaths == a.people().size() - a.people().living().size());

    // Founders cannot be born in the future; the dead cannot die again.
    CHECK(a.add_founder(a.days_elapsed() + 1, Sex::Male) == kNobody);

    const std::vector<std::byte> saved = a.save();
    World c = make_village(99);  // Different state, same systems.
    REQUIRE(c.load(saved));
    CHECK(c.state_hash() == a.state_hash());
    a.step_days(3 * 365);
    c.step_days(3 * 365);
    CHECK(c.state_hash() == a.state_hash());

    World d = make_village(7);
    d.step_days(5 * 365);
    CHECK(d.state_hash() != make_village(8).state_hash());
}
