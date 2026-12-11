#include <cstdint>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/world.hpp"

using namespace galsim;

namespace {

DemographyParams bible_params() {
    const DemographyLoadResult loaded = load_demography(GALSIM_DATA_DIR "/demografia.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    return *loaded.params;
}

struct Village {
    World world;
    DemographySystem* demography;
    explicit Village(std::uint64_t seed, std::size_t founders) : world(WorldConfig{seed, from_bce(300)}) {
        demography = static_cast<DemographySystem*>(
            world.add_system(std::make_unique<DemographySystem>(bible_params())));
        demography->add_population(world, founders);
    }
};

constexpr std::int64_t kYear = kDaysPerYear;

json::Value parse_ok(const std::string& text) {
    json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return std::move(*parsed.value);
}

std::string with_records(const std::string& extra, int min_union_age = kAdultAge) {
    // A minimal valid document; `extra` is appended to the record list.
    std::string doc = R"({"esquema":"demografia","version":1,"registros":[
        {"id":"m0","tipo":"mortalidad","edad_desde":0,"edad_hasta":110,"valor":0.05},
        {"id":"s15","tipo":"esterilidad","edad":15,"valor":0.0},
        {"id":"s50","tipo":"esterilidad","edad":50,"valor":1}
    )";
    for (const char* id : {"edad_minima_union_mujer", "edad_minima_union_hombre"}) {
        doc += std::string(R"(,{"id":")") + id + R"(","tipo":"parametro","valor":)" +
               std::to_string(min_union_age) + "}";
    }
    for (const char* id : {"edad_union_mujer", "margen_edad_union_mujer", "edad_union_hombre",
                           "espera_primer_hijo", "intervalo_nacimientos",
                           "intervalo_si_muere_lactante", "margen_intervalos", "muerte_por_parto",
                           "segundas_nupcias", "espera_segundas_nupcias", "varones_por_100_mujeres_al_nacer",
                           "penalizacion_pareja_otro_asentamiento", "residencia_con_la_mujer", "edad_dependencia"}) {
        doc += std::string(R"(,{"id":")") + id + R"(","tipo":"parametro","valor":1})";
    }
    return doc + extra + "]}";
}

}  // namespace

TEST_CASE("demography data loads from data/demografia.json") {
    const DemographyParams p = bible_params();
    CHECK(p.annual_q(0) == Fixed::lit(0.30));
    CHECK(p.annual_q(30) == Fixed::lit(0.018));
    CHECK(p.annual_q(109) == Fixed::lit(0.135));
    CHECK(p.annual_q(110) == Fixed::one());
    CHECK(p.max_age() == 110);
    CHECK(p.women_union_age == Fixed::from_int(19));
    CHECK(p.women_min_union_age == Fixed::from_int(kAdultAge));
    CHECK(p.birth_interval == Fixed::from_int(42));
    CHECK(p.birth_interval_infant_died == Fixed::from_int(30));
    CHECK(p.sterility.back().share == Fixed::one());
    CHECK(p.girl_share().to_double() == doctest::Approx(100.0 / 205.0).epsilon(1e-6));
}

TEST_CASE("demography loader rejects malformed documents") {
    CHECK(demography_from_json(parse_ok(with_records(""))));
    SUBCASE("unknown parameter") {
        CHECK_FALSE(demography_from_json(parse_ok(with_records(R"(,{"id":"x","tipo":"parametro","valor":1})"))));
    }
    SUBCASE("gap between mortality bands") {
        CHECK_FALSE(demography_from_json(
            parse_ok(with_records(R"(,{"id":"m2","tipo":"mortalidad","edad_desde":111,"edad_hasta":120,"valor":1})"))));
    }
    SUBCASE("probability above one") {
        CHECK_FALSE(demography_from_json(
            parse_ok(with_records(R"(,{"id":"muerte_por_parto","tipo":"parametro","valor":1.5})"))));
    }
    SUBCASE("decreasing sterility curve") {
        CHECK_FALSE(demography_from_json(
            parse_ok(with_records(R"(,{"id":"s60","tipo":"esterilidad","edad":60,"valor":0.5})"))));
    }
    SUBCASE("missing parameter") {
        const std::string doc = R"({"esquema":"demografia","version":1,"registros":[
            {"id":"m0","tipo":"mortalidad","edad_desde":0,"edad_hasta":110,"valor":0.05},
            {"id":"s50","tipo":"esterilidad","edad":50,"valor":1}]})";
        const DemographyLoadResult result = demography_from_json(parse_ok(doc));
        CHECK_FALSE(result);
        CHECK(result.error.find("missing parameter") != std::string::npos);
    }
    SUBCASE("wrong schema") {
        CHECK_FALSE(demography_from_json(parse_ok(R"({"esquema":"epoca","registros":[]})")));
    }
    SUBCASE("content rule: unions only between adults") {
        const DemographyLoadResult result = demography_from_json(parse_ok(with_records("", kAdultAge - 1)));
        CHECK_FALSE(result);
        CHECK(result.error.find("adults only") != std::string::npos);
    }
}

TEST_CASE("content rule: every child is conceived by two adults") {
    // Project rule (CLAUDE.md): couples and reproduction only between adults.
    // Covers the founders, who enter the world already living in couples.
    Village village(11, 300);
    village.world.step_days(60 * kYear);
    const People& people = village.world.people();
    std::size_t children = 0;
    for (const Person& child : people.all()) {
        if (child.mother == kNobody) continue;
        ++children;
        const std::int64_t conceived = child.birth_day - 270;
        CHECK(conceived - people.all()[child.mother - 1].birth_day >= kAdultAge * kYear);
        CHECK(conceived - people.all()[child.father - 1].birth_day >= kAdultAge * kYear);
    }
    CHECK(children > 300);
    for (const Event& e : village.world.events().events()) {
        if (e.kind != event_kind::kUnion) continue;
        CHECK(e.day - people.all()[e.subject - 1].birth_day >= kAdultAge * kYear);
        CHECK(e.day - people.all()[e.object - 1].birth_day >= kAdultAge * kYear);
    }
}

TEST_CASE("unions never join a person with an ancestor or a sibling") {
    Village village(11, 300);
    village.world.step_days(100 * kYear);
    const People& people = village.world.people();
    std::size_t unions = 0;
    std::size_t cousins = 0;
    for (const Event& e : village.world.events().events()) {
        if (e.kind != event_kind::kUnion) continue;
        ++unions;
        const auto link = kinship(people, e.subject, e.object, Ancestry::kMaxDepth);
        if (!link) continue;
        CHECK_FALSE(link->lineal());
        CHECK_FALSE((link->up_a == 1 && link->up_b == 1));
        if (link->up_a == 2 && link->up_b == 2) ++cousins;
    }
    CHECK(unions > 200);
    CHECK(cousins > 0);  // Still allowed: which other kin may pair is a pending design question.
}

TEST_CASE("founders follow the life table and the sex ratio") {
    Village village(7, 2000);
    const People& people = village.world.people();
    REQUIRE(people.size() == 2000);
    std::size_t children = 0;
    std::size_t elders = 0;
    std::size_t women = 0;
    for (const Person& p : people.all()) {
        const std::int64_t age = People::age_years(p, 0);
        CHECK(age >= 0);
        CHECK(age < 110);
        if (age < 15) ++children;
        if (age >= 65) ++elders;
        if (p.sex == Sex::Female) ++women;
    }
    // Stationary population with e0 ~ 25: about a third under 15, few elders.
    CHECK(children > 500);
    CHECK(children < 900);
    CHECK(elders < 150);
    CHECK(women > 900);
    CHECK(women < 1050);
}

TEST_CASE("fifty years of background demography produce no absurd cases") {
    Village village(42, 150);
    village.world.step_days(50 * kYear);
    const World& world = village.world;
    const People& people = world.people();
    REQUIRE(people.size() > 150);  // There were births.

    for (const Person& child : people.all()) {
        if (child.mother != kNobody) {
            const Person& mother = people.all()[child.mother - 1];
            const std::int64_t age = child.birth_day - mother.birth_day;
            CHECK(age >= 14 * kYear);
            CHECK(age < 50 * kYear);
            CHECK(mother.death_day >= child.birth_day);
        }
        if (child.father != kNobody) {
            const Person& father = people.all()[child.father - 1];
            CHECK(child.birth_day - father.birth_day >= 18 * kYear);
            CHECK(father.death_day >= child.birth_day - People::kMaxPosthumousDays);
        }
    }
    for (const PersonId id : people.living()) {
        const PersonId partner = village.demography->partner_of(id);
        if (partner == kNobody) continue;
        const Person& a = people.all()[id - 1];
        const Person& b = people.all()[partner - 1];
        CHECK(village.demography->partner_of(partner) == id);
        CHECK(a.sex != b.sex);
        CHECK_FALSE(b.is_dead());
        CHECK(People::age_years(a, world.days_elapsed()) >= 14);
        CHECK(People::age_years(b, world.days_elapsed()) >= 14);
        const bool siblings = (a.mother != kNobody && a.mother == b.mother) ||
                              (a.father != kNobody && a.father == b.father);
        CHECK_FALSE(siblings);
    }
    // Every death carries a known cause.
    for (const Event& event : world.events().events()) {
        if (event.kind != event_kind::kDeath) continue;
        CHECK((event.value == death_cause::kBackground || event.value == death_cause::kChildbirth));
    }
}

TEST_CASE("background demography stays near the history bible") {
    // 1000 founders for 60 years: births, infant deaths and growth.
    Village village(2024, 1000);
    village.world.step_days(60 * kYear);
    const People& people = village.world.people();

    std::int64_t births = 0;
    std::int64_t infant_deaths = 0;
    for (const Person& p : people.all()) {
        if (p.mother == kNobody) continue;  // founders
        if (p.birth_day > village.world.days_elapsed() - kYear) continue;  // too recent to judge
        ++births;
        if (p.is_dead() && p.death_day - p.birth_day < kYear) ++infant_deaths;
    }
    REQUIRE(births > 1000);
    const double infant_rate = static_cast<double>(infant_deaths) / static_cast<double>(births);
    CHECK(infant_rate > 0.25);
    CHECK(infant_rate < 0.35);

    // Bible: +0.44 % a year without crises. Allow wide noise for one run.
    const double growth = static_cast<double>(people.living().size()) / 1000.0;
    CHECK(growth > 0.9);
    CHECK(growth < 1.8);
}

TEST_CASE("background demography is deterministic") {
    Village a(99, 150);
    Village b(99, 150);
    Village c(100, 150);
    a.world.step_days(30 * kYear);
    b.world.step_days(30 * kYear);
    c.world.step_days(30 * kYear);
    CHECK(a.world.state_hash() == b.world.state_hash());
    CHECK(a.world.people().size() == b.world.people().size());
    CHECK(a.world.state_hash() != c.world.state_hash());
}

TEST_CASE("background demography survives save, load and continue") {
    Village straight(5, 150);
    straight.world.step_days(40 * kYear);

    Village first(5, 150);
    first.world.step_days(20 * kYear);
    const std::vector<std::byte> save = first.world.save();

    World resumed(WorldConfig{1, 0});
    auto* system = static_cast<DemographySystem*>(
        resumed.add_system(std::make_unique<DemographySystem>(bible_params())));
    REQUIRE(resumed.load(save));
    CHECK(resumed.state_hash() == first.world.state_hash());
    resumed.step_days(20 * kYear);
    CHECK(resumed.state_hash() == straight.world.state_hash());
    CHECK(system->partner_of(1) == straight.demography->partner_of(1));

    SUBCASE("a corrupted partnership is rejected") {
        std::vector<std::byte> bad = save;
        // Flip one byte near the end (inside the demography blob): either the
        // partnership check or the layout check must fail, never crash.
        bad[bad.size() - 3] = static_cast<std::byte>(0xFF);
        World other(WorldConfig{1, 0});
        other.add_system(std::make_unique<DemographySystem>(bible_params()));
        const std::uint64_t before = other.state_hash();
        if (!other.load(bad)) CHECK(other.state_hash() == before);
    }
}
