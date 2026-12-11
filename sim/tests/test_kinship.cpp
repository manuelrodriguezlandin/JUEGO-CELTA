#include <doctest.h>

#include <optional>

#include "galsim/kinship.hpp"
#include "galsim/people.hpp"

using namespace galsim;

namespace {

constexpr std::int64_t kYear = 365;

// Four generations:
//   gm1 + gf1 -> a (F), b (M);  gm1 + x -> c (M, half-brother of a and b)
//   gm2 + gf2 -> d (F)
//   a + y -> e (F);  d + b -> f (M);  d + c -> g (M)
//   e + z -> h (F);  e + f -> k (M, child of first cousins)
struct Family {
    People people;
    PersonId gm1, gf1, x, gm2, gf2, a, b, c, d, y, e, f, g, z, h, k;

    Family() {
        gm1 = people.add(-100 * kYear, Sex::Female);
        gf1 = people.add(-100 * kYear, Sex::Male);
        x = people.add(-100 * kYear, Sex::Male);
        gm2 = people.add(-100 * kYear, Sex::Female);
        gf2 = people.add(-100 * kYear, Sex::Male);
        a = people.add(-75 * kYear, Sex::Female, gm1, gf1);
        b = people.add(-73 * kYear, Sex::Male, gm1, gf1);
        c = people.add(-70 * kYear, Sex::Male, gm1, x);
        d = people.add(-72 * kYear, Sex::Female, gm2, gf2);
        y = people.add(-76 * kYear, Sex::Male);
        e = people.add(-50 * kYear, Sex::Female, a, y);
        f = people.add(-48 * kYear, Sex::Male, d, b);
        g = people.add(-45 * kYear, Sex::Male, d, c);
        z = people.add(-50 * kYear, Sex::Male);
        h = people.add(-25 * kYear, Sex::Female, e, z);
        k = people.add(-20 * kYear, Sex::Male, e, f);
    }

    std::optional<Kinship> link(PersonId p, PersonId q, int depth = 3) const { return kinship(people, p, q, depth); }
};

Kinship kin(std::uint8_t up_a, std::uint8_t up_b, bool full) { return Kinship{up_a, up_b, full}; }

}  // namespace

TEST_CASE("kinship names the nearest common ancestor") {
    const Family fam;
    REQUIRE(fam.k != kNobody);  // Every record above is valid.

    CHECK(fam.link(fam.a, fam.a) == kin(0, 0, false));
    CHECK(fam.link(fam.gm1, fam.a) == kin(0, 1, false));
    CHECK(fam.link(fam.a, fam.gm1) == kin(1, 0, false));
    CHECK(fam.link(fam.gm1, fam.e) == kin(0, 2, false));
    CHECK(fam.link(fam.a, fam.b) == kin(1, 1, true));   // Full siblings.
    CHECK(fam.link(fam.a, fam.c) == kin(1, 1, false));  // Half siblings.
    CHECK(fam.link(fam.b, fam.e) == kin(1, 2, true));   // Uncle and niece.
    CHECK(fam.link(fam.e, fam.b) == kin(2, 1, true));
    CHECK(fam.link(fam.e, fam.f) == kin(2, 2, true));   // First cousins.
    CHECK(fam.link(fam.e, fam.g) == kin(2, 2, false));  // Half first cousins.
    CHECK(fam.link(fam.b, fam.h) == kin(1, 3, true));   // Great-uncle.
    CHECK(fam.link(fam.f, fam.h) == kin(2, 3, true));   // First cousins once removed.

    CHECK(fam.link(fam.a, fam.b)->lineal() == false);
    CHECK(fam.link(fam.gm1, fam.e)->lineal());
    CHECK(fam.link(fam.b, fam.h)->nearer() == 1);
    CHECK(fam.link(fam.b, fam.h)->farther() == 3);
}

TEST_CASE("kinship prefers the nearest link when lines cross") {
    const Family fam;
    // k's parents are first cousins: b is k's grandfather and also his
    // great-uncle through e. The lineal link is the nearer one.
    CHECK(fam.link(fam.k, fam.b) == kin(2, 0, false));
    CHECK(fam.link(fam.k, fam.gm1, 4) == kin(3, 0, false));
    // gm1 is reached through both parents of k but appears once.
    const Ancestry line(fam.people, fam.k, 3);
    CHECK(line.generation_of(fam.gm1) == std::uint8_t{3});
    CHECK(line.generation_of(fam.e) == std::uint8_t{1});
    CHECK(line.size() == 11);  // k, e, f, a, y, d, b, gm1, gf1, gm2, gf2
}

TEST_CASE("kinship stops at the depth and at unknown parents") {
    const Family fam;
    CHECK_FALSE(fam.link(fam.gm1, fam.gm2));  // Founders: no recorded parents.
    CHECK_FALSE(fam.link(fam.y, fam.z));
    CHECK_FALSE(fam.link(fam.f, fam.h, 2));  // Common ancestors are 3 generations above h.
    CHECK(fam.link(fam.f, fam.h, 3));
    CHECK_FALSE(fam.link(fam.a, fam.b, 0));
    CHECK(fam.link(fam.a, fam.a, 0) == kin(0, 0, false));

    CHECK_FALSE(fam.link(kNobody, fam.a));
    CHECK_FALSE(fam.link(fam.a, 9999));
    CHECK(Ancestry(fam.people, 9999, 3).size() == 0);

    // Depth is clamped, never overflows the fixed capacity.
    const Ancestry deep(fam.people, fam.k, 1000);
    CHECK(deep.size() <= Ancestry::kCapacity);
    CHECK(deep.size() == 11);
    CHECK(Ancestry(fam.people, fam.k, -3).size() == 1);
}
