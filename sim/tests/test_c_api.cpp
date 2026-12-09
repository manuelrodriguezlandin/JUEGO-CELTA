#include <doctest.h>

#include <vector>

#include "galsim/c_api.h"
#include "galsim/calendar.hpp"

TEST_CASE("C API creates, steps and destroys a world") {
    CHECK(galsim_api_version() == GALSIM_API_VERSION);

    galsim_world* world = galsim_world_create(42, galsim::from_bce(137));
    REQUIRE(world != nullptr);

    galsim_world_step_days(world, galsim::kDaysPerYear + 171);
    const galsim_date date = galsim_world_date(world);
    CHECK(date.year == galsim::from_bce(136));
    CHECK(date.day_of_year == 171);
    CHECK(galsim_world_days_elapsed(world) == galsim::kDaysPerYear + 171);

    galsim_world* twin = galsim_world_create(42, galsim::from_bce(137));
    galsim_world_step_days(twin, galsim::kDaysPerYear + 171);
    CHECK(galsim_world_state_hash(world) == galsim_world_state_hash(twin));

    galsim_world_destroy(twin);
    galsim_world_destroy(world);
}

TEST_CASE("C API tolerates null handles") {
    galsim_world_step_days(nullptr, 10);
    CHECK(galsim_world_days_elapsed(nullptr) == 0);
    CHECK(galsim_world_state_hash(nullptr) == 0);
    galsim_world_destroy(nullptr);
}

TEST_CASE("C API save and load") {
    galsim_world* world = galsim_world_create(7, galsim::from_bce(300));
    galsim_world_step_days(world, 500);

    const size_t size = galsim_world_save(world, nullptr, 0);
    REQUIRE(size > 0);
    std::vector<uint8_t> buffer(size);
    CHECK(galsim_world_save(world, buffer.data(), buffer.size()) == size);

    galsim_world* copy = galsim_world_create(1, 0);
    CHECK(galsim_world_load(copy, buffer.data(), buffer.size()) == 1);
    CHECK(galsim_world_state_hash(copy) == galsim_world_state_hash(world));

    buffer.pop_back();
    CHECK(galsim_world_load(copy, buffer.data(), buffer.size()) == 0);
    CHECK(galsim_world_load(copy, nullptr, 4) == 0);
    CHECK(galsim_world_save(nullptr, nullptr, 0) == 0);

    galsim_world_destroy(copy);
    galsim_world_destroy(world);
}

TEST_CASE("C API exposes the event log") {
    galsim_world* world = galsim_world_create(3, galsim::from_bce(300));
    galsim_world_step_days(world, 10);
    CHECK(galsim_world_event_count(world) == 0);
    galsim_event e{};
    e.kind = 77;
    CHECK(galsim_world_event(world, 0, &e) == 0);
    CHECK(e.kind == 77);  // untouched on failure
    CHECK(galsim_world_event(nullptr, 0, &e) == 0);
    CHECK(galsim_world_event(world, 0, nullptr) == 0);
    CHECK(galsim_world_event_count(nullptr) == 0);
    galsim_world_destroy(world);
}

TEST_CASE("C API exposes the people registry") {
    galsim_world* world = galsim_world_create(3, galsim::from_bce(300));
    galsim_world_step_days(world, 10);
    CHECK(galsim_world_person_count(world) == 0);
    CHECK(galsim_world_living_count(world) == 0);
    galsim_person p{};
    p.id = 77;
    CHECK(galsim_world_person(world, 1, &p) == 0);
    CHECK(galsim_world_person(world, 0, &p) == 0);
    CHECK(p.id == 77);  // untouched on failure
    CHECK(galsim_world_person(nullptr, 1, &p) == 0);
    CHECK(galsim_world_person(world, 1, nullptr) == 0);
    CHECK(galsim_world_person_count(nullptr) == 0);
    CHECK(galsim_world_living_count(nullptr) == 0);
    galsim_world_destroy(world);
}
