// How people would tell the cause of a child's death (P104, ADR 0030).

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/death_causes.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/json.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

DeathCauseTable real_table() {
    DeathCauseLoadResult r = load_death_causes(std::string(GALSIM_DATA_DIR) + "/causas_muerte.json");
    REQUIRE_MESSAGE(r, r.error);
    return *r.table;
}

std::vector<std::string> ids(const std::vector<const DeathCause*>& causes) {
    std::vector<std::string> out;
    for (const DeathCause* c : causes) out.push_back(c->id);
    return out;
}

DeathCauseLoadResult parse(const std::string& text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return death_causes_from_json(*parsed.value);
}

}  // namespace

TEST_CASE("causas_muerte.json: the causes of the table of Iria, by age and season") {
    const DeathCauseTable table = real_table();
    using V = std::vector<std::string>;
    CHECK(ids(table.possible(0, Season::Summer)) == V{"al_nacer"});
    CHECK(ids(table.possible(27, Season::Winter)) == V{"al_nacer"});
    CHECK(table.find("al_nacer")->phrase.empty());
    CHECK(ids(table.possible(28, Season::Spring)) == V{"fiebres"});
    CHECK(ids(table.possible(100, Season::Autumn)) == V{"fiebres"});
    CHECK(ids(table.possible(100, Season::Summer)) == V{"fiebres", "diarreas"});
    CHECK(ids(table.possible(100, Season::Winter)) == V{"fiebres", "pecho"});
    CHECK(ids(table.possible(2 * kDaysPerYear, Season::Spring)) == V{"fiebres", "diarreas"});
    CHECK(ids(table.possible(2 * kDaysPerYear, Season::Winter)) == V{"fiebres", "diarreas", "pecho"});
    CHECK(ids(table.possible(10 * kDaysPerYear, Season::Autumn)) == V{"fiebres"});
    CHECK(ids(table.possible(10 * kDaysPerYear, Season::Summer)) == V{"fiebres", "diarreas"});
    CHECK(ids(table.possible(16 * kDaysPerYear - 1, Season::Winter)) == V{"fiebres", "pecho"});
    CHECK(table.possible(16 * kDaysPerYear, Season::Winter).empty());  // adults: nothing is said
    // "De unas fiebres" is always possible from 28 days on (Iria).
    for (std::int64_t age = 28; age < 16 * kDaysPerYear; age += 17) {
        for (const Season season : {Season::Winter, Season::Spring, Season::Summer, Season::Autumn}) {
            const std::vector<std::string> possible = ids(table.possible(age, season));
            CHECK(std::find(possible.begin(), possible.end(), "fiebres") != possible.end());
        }
    }
}

TEST_CASE("causas_muerte.json: broken tables are refused with a reason") {
    const std::string unknown = R"({"id": "desconocida", "tipo": "causa", "frase": "sin que se supiera de qué"})";
    const std::string fever = R"({"id": "fiebres", "tipo": "causa", "frase": "de unas fiebres"})";
    const std::string rule = R"({"id": "r", "tipo": "regla", "edad_minima_dias": 28, "edad_maxima_dias": 100, "causas": ["fiebres"]})";
    const auto table = [](const std::string& records) {
        return R"({"esquema": "causa_muerte", "version": 1, "registros": [)" + records + "]}";
    };
    CHECK(parse(table(unknown + "," + fever + "," + rule)));
    const auto refused = [&](const std::string& records) {
        const DeathCauseLoadResult r = parse(table(records));
        CHECK_FALSE(r);
        CHECK_FALSE(r.error.empty());
    };
    refused(fever + "," + rule);                                  // no "desconocida"
    refused(unknown + "," + fever);                               // no rule
    refused(unknown + "," + fever + "," + fever + "," + rule);    // repeated id
    refused(unknown + "," + R"({"id": "fiebres", "tipo": "causa"})" + "," + rule);  // no "frase"
    refused(unknown + "," + R"({"id": "fiebres", "tipo": "causa", "frase": ""})" + "," + rule);
    refused(unknown + "," + fever + "," +
            R"({"id": "r", "tipo": "regla", "edad_minima_dias": 100, "edad_maxima_dias": 28, "causas": ["fiebres"]})");
    refused(unknown + "," + fever + "," +
            R"({"id": "r", "tipo": "regla", "edad_minima_dias": 0, "edad_maxima_dias": 28, "causas": ["tos"]})");
    refused(unknown + "," + fever + "," +
            R"({"id": "r", "tipo": "regla", "edad_minima_dias": 0, "edad_maxima_dias": 28, "causas": ["fiebres", "fiebres"]})");
    refused(unknown + "," + fever + "," +
            R"({"id": "r", "tipo": "regla", "edad_minima_dias": 0, "edad_maxima_dias": 28, "estaciones": ["otoño"], "causas": ["fiebres"]})");
    refused(unknown + "," + fever + "," +
            R"({"id": "r", "tipo": "regla", "edad_minima_dias": 0, "edad_maxima_dias": 28, "estaciones": [], "causas": ["fiebres"]})");
    refused(unknown + "," + fever + "," + R"({"id": "x", "tipo": "otra"})");
}

TEST_CASE("The told cause is deterministic, among the possible ones, and changes nothing in the world") {
    const DeathCauseTable table = real_table();
    FoundingSetup a = create_founding(5, from_bce(300), GALSIM_DATA_DIR);
    FoundingSetup b = create_founding(5, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(a);
    REQUIRE(b);
    a.world->step_days(20 * kDaysPerYear);
    b.world->step_days(20 * kDaysPerYear);
    const std::uint64_t before = a.world->state_hash();
    std::size_t children = 0;
    std::vector<std::size_t> told(table.causes().size(), 0);
    for (const Person& p : a.world->people().all()) {
        if (!p.is_dead()) continue;
        const DeathCause* cause = table.told_cause(*a.world, p);
        CHECK(cause == table.told_cause(*b.world, b.world->people().all()[p.id - 1]));
        const Season season = season_of(date_from_days(a.world->config().start_year, p.death_day).day_of_year);
        const std::vector<const DeathCause*> possible = table.possible(p.death_day - p.birth_day, season);
        if (possible.empty()) {
            CHECK(cause == nullptr);
            continue;
        }
        ++children;
        REQUIRE(cause != nullptr);
        CHECK(std::find(possible.begin(), possible.end(), cause) != possible.end());
        ++told[static_cast<std::size_t>(cause - table.causes().data())];
    }
    CHECK(a.world->state_hash() == before);
    CHECK(a.world->state_hash() == b.world->state_hash());
    MESSAGE("children dead in 20 years: " << children);
    CHECK(children > 0);
    CHECK(told[static_cast<std::size_t>(table.find("fiebres") - table.causes().data())] > 0);
}
