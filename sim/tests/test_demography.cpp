#include <cstdint>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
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
                           "penalizacion_pareja_otro_asentamiento", "residencia_con_la_mujer", "edad_dependencia",
                           "limite_diferencia_edad", "limite_diferencia_edad_viudos",
                           "penalizacion_pareja_hermanastros", "concepcion_hambre_falla",
                           "concepcion_hambre_espera", "boda_hambre_aplaza", "boda_hambre_espera"}) {
        doc += std::string(R"(,{"id":")") + id + R"(","tipo":"parametro","valor":1})";
    }
    return doc + extra + "]}";
}

// A hand-built community for the pairing rules: nobody dies of background
// causes, every woman stays fertile until 49, women seek a partner at exactly 19
// and there is no age limit or step-sibling penalty unless a test sets one.
DemographyParams lab_params() {
    DemographyParams p = bible_params();
    p.mortality = {{0, 110, Fixed::zero()}};
    p.sterility = {{49, Fixed::zero()}, {50, Fixed::one()}};
    p.women_union_spread = Fixed::zero();
    p.maternal_death = Fixed::zero();
    p.age_gap_limit = Fixed::from_int(100);
    p.age_gap_limit_widowed = Fixed::from_int(100);
    p.step_sibling_penalty = Fixed::zero();
    return p;
}

struct Lab {
    World world;
    DemographySystem* demography;
    explicit Lab(DemographyParams params) : world(WorldConfig{3, from_bce(300)}) {
        demography = static_cast<DemographySystem*>(
            world.add_system(std::make_unique<DemographySystem>(std::move(params))));
    }
    // A founder of `years` (and `days`) of age today.
    PersonId add(std::int64_t years, Sex sex, PersonId mother = kNobody, PersonId father = kNobody,
                 std::int64_t days = 10) {
        const PersonId id = world.add_founder(-(years * kYear + days), sex, mother, father);
        REQUIRE(id != kNobody);
        return id;
    }
    // Day of the union between these two, or -1.
    std::int64_t union_day(PersonId woman, PersonId man) const {
        for (const Event& e : world.events().events()) {
            if (e.kind == event_kind::kUnion && e.subject == woman && e.object == man) return e.day;
        }
        return -1;
    }
    bool ever_paired(PersonId woman) const {
        for (const Event& e : world.events().events()) {
            if (e.kind == event_kind::kUnion && e.subject == woman) return true;
        }
        return false;
    }
};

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
    CHECK(p.age_gap_limit == Fixed::from_int(20));
    CHECK(p.age_gap_limit_widowed == Fixed::from_int(23));
    CHECK(p.step_sibling_penalty == Fixed::from_int(5));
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
    SUBCASE("second unions never less tolerant of age differences") {
        const DemographyLoadResult result = demography_from_json(parse_ok(with_records(
            R"(,{"id":"limite_diferencia_edad","tipo":"parametro","valor":15})"
            R"(,{"id":"limite_diferencia_edad_viudos","tipo":"parametro","valor":12})")));
        CHECK_FALSE(result);
        CHECK(result.error.find("limite_diferencia_edad_viudos") != std::string::npos);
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

TEST_CASE("pairing rules for blood kin depend on the generations to the nearest common ancestor") {
    const auto rule = [](std::uint8_t a, std::uint8_t b, bool full = true) {
        return kin_pairing(Kinship{a, b, full});
    };
    CHECK(kin_pairing(std::nullopt) == KinPairing::kAllowed);
    CHECK(rule(0, 1) == KinPairing::kForbidden);  // parent and child
    CHECK(rule(0, 4) == KinPairing::kForbidden);  // great-great-grandparent
    CHECK(rule(1, 1) == KinPairing::kForbidden);  // siblings
    CHECK(rule(1, 1, false) == KinPairing::kForbidden);
    CHECK(rule(1, 2) == KinPairing::kForbidden);  // aunt or uncle and niece or nephew
    CHECK(rule(2, 1, false) == KinPairing::kForbidden);  // half aunt or uncle
    CHECK(rule(2, 2) == KinPairing::kLastResort);  // first cousins
    CHECK(rule(2, 2, false) == KinPairing::kLastResort);
    CHECK(rule(1, 3) == KinPairing::kLastResort);  // great-aunt or great-uncle
    CHECK(rule(3, 1) == KinPairing::kLastResort);
    CHECK(rule(2, 3) == KinPairing::kAllowed);  // first cousins once removed
    CHECK(rule(1, 4) == KinPairing::kAllowed);
    CHECK(rule(3, 3) == KinPairing::kAllowed);  // second cousins
}

TEST_CASE("an uncle never pairs with his niece, even a half uncle") {
    enum class Uncle { kFull, kHalf, kStranger };
    for (const Uncle kind : {Uncle::kFull, Uncle::kHalf, Uncle::kStranger}) {
        CAPTURE(static_cast<int>(kind));
        Lab lab(lab_params());
        const PersonId grandmother = lab.add(70, Sex::Female);
        const PersonId grandfather = lab.add(72, Sex::Male);
        const PersonId father = lab.add(45, Sex::Male, grandmother, grandfather);
        const PersonId uncle = kind == Uncle::kFull   ? lab.add(25, Sex::Male, grandmother, grandfather)
                               : kind == Uncle::kHalf ? lab.add(25, Sex::Male, kNobody, grandfather)
                                                      : lab.add(25, Sex::Male);
        const PersonId niece = lab.add(22, Sex::Female, kNobody, father);
        lab.world.step_days(5 * kYear);
        // Her only other candidates are her father and her grandfather.
        const bool stranger = kind == Uncle::kStranger;
        CHECK(lab.ever_paired(niece) == stranger);
        CHECK((lab.union_day(niece, uncle) >= 0) == stranger);
        CHECK(lab.demography->partners_of(niece).size() == (stranger ? 1U : 0U));
    }
}

namespace {

// Her first cousin is exactly at the ideal age (target 21 + 3 = 24 years); her
// father, uncle and grandfather are forbidden kin.
struct CousinFamily {
    Lab lab;
    PersonId woman = kNobody;
    PersonId cousin = kNobody;
    explicit CousinFamily(DemographyParams params) : lab(std::move(params)) {
        const PersonId grandmother = lab.add(70, Sex::Female);
        const PersonId grandfather = lab.add(72, Sex::Male);
        const PersonId her_father = lab.add(46, Sex::Male, grandmother, grandfather);
        const PersonId his_father = lab.add(44, Sex::Male, grandmother, grandfather);
        woman = lab.add(21, Sex::Female, kNobody, her_father);
        cousin = lab.add(24, Sex::Male, kNobody, his_father);
        REQUIRE(kin_pairing(kinship(lab.world.people(), woman, cousin, Ancestry::kMaxDepth)) ==
                KinPairing::kLastResort);
    }
};

}  // namespace

TEST_CASE("first cousins pair only when she has no other valid candidate") {
    SUBCASE("an unrelated man farther from the ideal age is preferred") {
        CousinFamily family(lab_params());
        const PersonId stranger = family.lab.add(35, Sex::Male);
        family.lab.world.step_days(30);
        CHECK(family.lab.union_day(family.woman, stranger) >= 0);
        CHECK(family.lab.demography->partner_of(family.cousin) == kNobody);
    }
    SUBCASE("with nobody else, her cousin as a last resort") {
        CousinFamily family(lab_params());
        family.lab.world.step_days(30);
        CHECK(family.lab.union_day(family.woman, family.cousin) >= 0);
    }
    SUBCASE("an unrelated man beyond the age limit makes her wait instead") {
        DemographyParams params = lab_params();
        params.age_gap_limit = Fixed::from_int(20);
        params.age_gap_limit_widowed = Fixed::from_int(20);
        CousinFamily family(params);
        const PersonId stranger = family.lab.add(45, Sex::Male);  // 24 years older than her
        family.lab.world.step_days(30);
        CHECK_FALSE(family.lab.ever_paired(family.woman));
        CHECK(family.lab.demography->partner_of(stranger) == kNobody);
    }
}

TEST_CASE("a stepfather never pairs with his stepdaughter, even after her mother's death") {
    for (const bool stepdaughter : {true, false}) {
        CAPTURE(stepdaughter);
        DemographyParams params = lab_params();
        params.maternal_death = Fixed::one();  // her mother dies at her next birth
        Lab lab(params);
        const PersonId mother = lab.add(40, Sex::Female);
        const PersonId man = lab.add(42, Sex::Male);
        const PersonId daughter = lab.add(20, Sex::Female, stepdaughter ? mother : kNobody);
        lab.world.step_days(6 * kYear);
        // The mother seeks first (lower id), pairs with him and dies giving birth.
        REQUIRE(lab.union_day(mother, man) >= 0);
        REQUIRE(lab.world.people().find(mother)->is_dead());
        CHECK(lab.demography->partners_of(man).front() == mother);
        // He is a widower and the only adult man: she pairs with him only if he
        // was never her mother's partner.
        CHECK((lab.union_day(daughter, man) >= 0) == !stepdaughter);
        CHECK(lab.ever_paired(daughter) == !stepdaughter);
    }
}

TEST_CASE("relatives by marriage never pair, in any direction") {
    // Each case has a control where the link by marriage is missing and the
    // couple does form, so the rule (and not something else) is what stops it.
    for (const bool related : {true, false}) {
        CAPTURE(related);
        SUBCASE("son-in-law: he was the partner of her daughter") {
            DemographyParams params = lab_params();
            params.age_gap_limit = Fixed::from_int(15);  // she cannot take him while he is single
            params.age_gap_limit_widowed = Fixed::from_int(25);
            params.maternal_death = Fixed::one();  // her daughter dies at her first birth
            Lab lab(params);
            const PersonId woman = lab.add(40, Sex::Female);
            const PersonId daughter = lab.add(21, Sex::Female, related ? woman : kNobody);
            const PersonId man = lab.add(24, Sex::Male);
            lab.world.step_days(6 * kYear);
            REQUIRE(lab.union_day(daughter, man) >= 0);
            REQUIRE(lab.world.people().find(daughter)->is_dead());
            CHECK((lab.union_day(woman, man) >= 0) == !related);
        }
        SUBCASE("stepmother: she was the partner of his father") {
            DemographyParams params = lab_params();
            // Everyone dies between 45 and 46: his father within the next 15 months.
            params.mortality = {{0, 45, Fixed::zero()}, {45, 46, Fixed::one()}, {46, 110, Fixed::zero()}};
            params.remarriage = Fixed::one();
            params.remarriage_wait = Fixed::zero();
            Lab lab(params);
            const PersonId father = lab.add(44, Sex::Male, kNobody, kNobody, 300);
            const PersonId woman = lab.add(40, Sex::Female);
            const PersonId son = lab.add(22, Sex::Male, kNobody, related ? father : kNobody);
            lab.world.step_days(3 * kYear);
            REQUIRE(lab.union_day(woman, father) >= 0);
            REQUIRE(lab.world.people().find(father)->is_dead());
            CHECK((lab.union_day(woman, son) >= 0) == !related);
        }
        SUBCASE("daughter-in-law: she was the partner of his son") {
            DemographyParams params = lab_params();
            // Everyone dies between 25 and 26: her partner within the next 15 months.
            params.mortality = {{0, 25, Fixed::zero()}, {25, 26, Fixed::one()}, {26, 110, Fixed::zero()}};
            params.remarriage = Fixed::one();
            params.remarriage_wait = Fixed::zero();
            Lab lab(params);
            const PersonId father = lab.add(50, Sex::Male);
            const PersonId son = lab.add(24, Sex::Male, kNobody, related ? father : kNobody, 300);
            const PersonId woman = lab.add(21, Sex::Female);
            lab.world.step_days(3 * kYear);
            REQUIRE(lab.union_day(woman, son) >= 0);
            REQUIRE(lab.world.people().find(son)->is_dead());
            CHECK((lab.union_day(woman, father) >= 0) == !related);
        }
    }
}

TEST_CASE("step-siblings pair less readily") {
    for (const int penalty : {0, 5}) {
        CAPTURE(penalty);
        DemographyParams params = lab_params();
        params.step_sibling_penalty = Fixed::from_int(penalty);
        Lab lab(params);
        const PersonId mother = lab.add(38, Sex::Female);
        const PersonId man = lab.add(40, Sex::Male);
        const PersonId daughter = lab.add(19, Sex::Female, mother);
        const PersonId his_son = lab.add(22, Sex::Male, kNobody, man);  // her ideal age
        const PersonId stranger = lab.add(26, Sex::Male);              // 4 years off
        lab.world.step_days(30);
        REQUIRE(lab.union_day(mother, man) >= 0);
        // Her mother and his father are a couple: with the penalty the stranger wins.
        CHECK((lab.union_day(daughter, his_son) >= 0) == (penalty == 0));
        CHECK((lab.union_day(daughter, stranger) >= 0) == (penalty != 0));
    }
}

TEST_CASE("a man beyond the age limit makes her wait a year") {
    DemographyParams params = lab_params();
    params.age_gap_limit = Fixed::from_int(15);
    params.age_gap_limit_widowed = Fixed::from_int(25);
    SUBCASE("she waits for a man within the limit") {
        Lab lab(params);
        const PersonId woman = lab.add(20, Sex::Female);
        const PersonId older = lab.add(40, Sex::Male);                             // 20 years older
        const PersonId young = lab.add(17, Sex::Male, kNobody, kNobody, 300);      // adult in 65 days
        lab.world.step_days(kYear);
        CHECK_FALSE(lab.ever_paired(woman));  // the first attempt failed
        lab.world.step_days(kYear);
        const std::int64_t day = lab.union_day(woman, young);
        CHECK(day > kYear);  // a year after the first attempt, not when he came of age
        CHECK(day < kYear + 10);
        CHECK(lab.union_day(woman, older) < 0);
    }
    SUBCASE("with nobody within the limit she keeps waiting") {
        Lab lab(params);
        const PersonId woman = lab.add(20, Sex::Female);
        (void)lab.add(40, Sex::Male);
        lab.world.step_days(10 * kYear);
        CHECK_FALSE(lab.ever_paired(woman));
    }
    SUBCASE("within the limit there is no wait") {
        params.age_gap_limit = Fixed::from_int(25);
        Lab lab(params);
        const PersonId woman = lab.add(20, Sex::Female);
        const PersonId older = lab.add(40, Sex::Male);
        lab.world.step_days(10);
        CHECK(lab.union_day(woman, older) >= 0);
    }
}

TEST_CASE("the age limit is wider when he is a widower") {
    for (const int widowed_limit : {18, 25}) {
        CAPTURE(widowed_limit);
        DemographyParams params = lab_params();
        params.age_gap_limit = Fixed::from_int(15);
        params.age_gap_limit_widowed = Fixed::from_int(widowed_limit);
        params.maternal_death = Fixed::one();  // his first partner dies at her next birth
        Lab lab(params);
        const PersonId first = lab.add(38, Sex::Female);
        const PersonId man = lab.add(40, Sex::Male);
        const PersonId woman = lab.add(20, Sex::Female);  // 20 years younger than him
        lab.world.step_days(6 * kYear);
        REQUIRE(lab.union_day(first, man) >= 0);
        REQUIRE(lab.world.people().find(first)->is_dead());
        CHECK((lab.union_day(woman, man) >= 0) == (widowed_limit >= 20));
    }
}

TEST_CASE("unions respect the kinship rules over a century") {
    Village village(11, 300);
    village.world.step_days(100 * kYear);
    const People& people = village.world.people();
    std::vector<std::vector<PersonId>> history(people.size() + 1);  // partners so far
    std::size_t unions = 0;
    std::size_t last_resort = 0;
    std::size_t in_laws = 0;
    for (const Event& e : village.world.events().events()) {
        if (e.kind != event_kind::kUnion) continue;
        ++unions;
        const PersonId woman = e.subject;
        const PersonId man = e.object;
        const KinPairing kin = kin_pairing(kinship(people, woman, man, Ancestry::kMaxDepth));
        CHECK(kin != KinPairing::kForbidden);
        last_resort += kin == KinPairing::kLastResort ? 1U : 0U;
        const Person& her = *people.find(woman);
        const Person& him = *people.find(man);
        for (const PersonId other : history[man]) {
            if (other == her.mother || people.find(other)->mother == woman) ++in_laws;
        }
        for (const PersonId other : history[woman]) {
            if (other == him.father || people.find(other)->father == man) ++in_laws;
        }
        history[woman].push_back(man);
        history[man].push_back(woman);
    }
    CHECK(unions > 200);
    CHECK(in_laws == 0);
    // Close kin only as a last resort: rare in a castro of this size.
    CHECK(last_resort * 100 < unions * 3);
    MESSAGE("unions " << unions << ", first cousins or great-aunts/uncles " << last_resort);
    // The union history kept by the system matches the event log.
    for (PersonId id = 1; id <= people.size(); ++id) {
        const auto partners = village.demography->partners_of(id);
        CHECK(std::vector<PersonId>(partners.begin(), partners.end()) == history[id]);
    }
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
    // The union history survives the save: the in-law rules see the same past.
    std::size_t with_history = 0;
    for (PersonId id = 1; id <= first.world.people().size(); ++id) {
        const auto saved = first.demography->partners_of(id);
        const auto loaded = system->partners_of(id);
        CHECK(std::vector<PersonId>(saved.begin(), saved.end()) == std::vector<PersonId>(loaded.begin(), loaded.end()));
        with_history += saved.empty() ? 0U : 1U;
    }
    CHECK(with_history > 50);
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
