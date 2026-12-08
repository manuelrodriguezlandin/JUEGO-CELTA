#include <doctest.h>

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
