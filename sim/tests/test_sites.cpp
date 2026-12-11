#include <doctest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "galsim/calendar.hpp"
#include "galsim/json.hpp"
#include "galsim/sites.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

SiteTable shipped() {
    const SiteLoadResult loaded = load_sites(GALSIM_DATA_DIR);
    INFO(loaded.error);
    REQUIRE(loaded);
    return *loaded.table;
}

json::Value parsed(std::string_view text) {
    json::ParseResult result = json::parse(text);
    REQUIRE(result);
    return *result.value;
}

// A one-record document; `fields` follow "id", "nombre", "municipio" and "certeza".
std::string document(std::string_view fields) {
    return std::string(
               R"({"esquema":"yacimiento","version":1,"registros":[{"id":"x","nombre":"X","municipio":"M","certeza":"consenso",)") +
           std::string(fields) + "}]}";
}

constexpr std::string_view kUtm = R"("utm":{"x":537000,"y":4719980,"huso":29,"datum":"sin_declarar"})";

}  // namespace

TEST_CASE("The shipped sites load with the two castros of the game") {
    const SiteTable table = shipped();
    const Site* alto = table.find("alto_do_castro");
    const Site* castrolandin = table.find("castrolandin");
    REQUIRE(alto != nullptr);
    REQUIRE(castrolandin != nullptr);
    CHECK(table.find("nowhere") == nullptr);
    CHECK(alto->municipality == "Cuntis");
    REQUIRE(alto->other_names.size() == 1);
    CHECK(alto->other_names[0] == "Castro de Laxos");
    CHECK(alto->altitude_m == 272);
    REQUIRE(alto->croa_m.has_value());
    CHECK((*alto->croa_m)[0] == 50);
    CHECK(alto->datum == Datum::Undeclared);

    SUBCASE("about 0.8 km apart, as the excavators say (\"apenas 750 metros\")") {
        const std::optional<std::int64_t> metres = distance_m(*alto, *castrolandin);
        REQUIRE(metres.has_value());
        CHECK(*metres >= 750);
        CHECK(*metres <= 900);
        CHECK(distance_m(*castrolandin, *alto) == metres);
        CHECK(distance_m(*alto, *alto) == 0);
    }

    SUBCASE("the game's start year falls in a dated phase of both") {
        const std::int32_t start = from_bce(300);
        const SitePhase* alto_phase = alto->phase_at(start);
        REQUIRE(alto_phase != nullptr);
        CHECK(alto_phase->certainty == Certainty::Consensus);  // Phase 2, ss. IV-III BC.
        const SitePhase* founding = castrolandin->phase_at(start);
        REQUIRE(founding != nullptr);
        CHECK(founding->certainty == Certainty::Debated);  // A 4th-century founding is not yet published.
        const auto occupied = table.occupied_in(start);
        CHECK(occupied.size() == 2);
    }

    SUBCASE("undated castros are never reported as occupied") {
        int undated = 0;
        for (const Site& site : table.all()) {
            if (!site.dated()) {
                ++undated;
                CHECK(site.phase_at(from_bce(300)) == nullptr);
            }
        }
        CHECK(undated >= 10);
        CHECK(table.occupied_in(from_bce(1000)).empty());
    }
}

TEST_CASE("Distances use whole metres and need the same UTM zone") {
    Site a;
    Site b;
    a.utm_x = 500000;
    a.utm_y = 4700000;
    b.utm_x = 500300;
    b.utm_y = 4700400;
    CHECK(distance_m(a, b) == 500);  // 3-4-5 triangle.
    b.utm_x = 500001;
    b.utm_y = 4700001;
    CHECK(distance_m(a, b) == 1);  // sqrt(2) rounded down.
    b.utm_zone = 30;
    CHECK_FALSE(distance_m(a, b).has_value());
}

TEST_CASE("The site loader rejects malformed records") {
    CHECK(sites_from_json(parsed(document(kUtm))));
    CHECK_FALSE(sites_from_json(parsed(R"({"esquema":"cultivo","version":1,"registros":[]})")));
    CHECK_FALSE(sites_from_json(parsed(R"({"esquema":"yacimiento","version":1,"registros":[]})")));
    CHECK_FALSE(sites_from_json(parsed(document(R"("utm":{"x":537000,"y":4719980,"huso":31,"datum":"ED50"})"))));
    CHECK_FALSE(sites_from_json(parsed(document(R"("utm":{"x":537000,"y":4719980,"huso":29,"datum":"WGS84"})"))));
    CHECK_FALSE(sites_from_json(parsed(document(R"("utm":{"x":5,"y":4719980,"huso":29,"datum":"ED50"})"))));
    CHECK_FALSE(sites_from_json(parsed(document(R"("utm":[537000,4719980])"))));
    CHECK_FALSE(sites_from_json(parsed(document(std::string(kUtm) + R"(,"altitud_m":-3)"))));
    CHECK_FALSE(sites_from_json(parsed(document(std::string(kUtm) + R"(,"croa_m":[50])"))));
    CHECK_FALSE(sites_from_json(parsed(document(std::string(kUtm) + R"(,"otros_nombres":[""])"))));
    CHECK_FALSE(sites_from_json(parsed(
        document(std::string(kUtm) + R"(,"fases":[{"desde":-100,"hasta":-200,"certeza":"consenso"}])"))));
    CHECK_FALSE(sites_from_json(parsed(
        document(std::string(kUtm) + R"(,"fases":[{"desde":-300,"hasta":-200,"certeza":"seguro"}])"))));
    CHECK_FALSE(sites_from_json(parsed(document(std::string(kUtm) +
                                                R"(,"fases":[{"desde":-100,"hasta":0,"certeza":"consenso"},)"
                                                R"({"desde":-300,"hasta":-200,"certeza":"consenso"}])"))));
    // A record without "certeza" or "municipio" is rejected too.
    CHECK_FALSE(sites_from_json(parsed(
        R"({"esquema":"yacimiento","version":1,"registros":[{"id":"x","nombre":"X","municipio":"M",)" +
        std::string(kUtm) + "}]}")));
    // Duplicate ids.
    const std::string twice = R"({"esquema":"yacimiento","version":1,"registros":[)"
                              R"({"id":"x","nombre":"X","municipio":"M","certeza":"consenso",)" +
                              std::string(kUtm) + R"(},{"id":"x","nombre":"Y","municipio":"M","certeza":"consenso",)" +
                              std::string(kUtm) + "}]}";
    const SiteLoadResult duplicate = sites_from_json(parsed(twice));
    CHECK_FALSE(duplicate);
    CHECK(duplicate.error.find("duplicate") != std::string::npos);
}

TEST_CASE("Certainty labels parse only the four documented values") {
    CHECK(certainty_from_text("consenso") == Certainty::Consensus);
    CHECK(certainty_from_text("debatido") == Certainty::Debated);
    CHECK(certainty_from_text("reconstruccion") == Certainty::Reconstruction);
    CHECK(certainty_from_text("equilibrio") == Certainty::Balance);
    CHECK_FALSE(certainty_from_text("Consenso").has_value());
    CHECK_FALSE(certainty_from_text("").has_value());
}
