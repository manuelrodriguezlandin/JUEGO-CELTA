#include "galsim/c_api.h"

#include <new>

#include "galsim/world.hpp"

struct galsim_world {
    galsim::World world;
};

extern "C" {

uint32_t galsim_api_version(void) { return GALSIM_API_VERSION; }

galsim_world* galsim_world_create(uint64_t seed, int32_t start_year) {
    galsim::WorldConfig config;
    config.seed = seed;
    config.start_year = start_year;
    return new (std::nothrow) galsim_world{galsim::World(config)};
}

void galsim_world_destroy(galsim_world* world) { delete world; }

void galsim_world_step_days(galsim_world* world, int64_t days) {
    if (world != nullptr) {
        world->world.step_days(days);
    }
}

galsim_date galsim_world_date(const galsim_world* world) {
    if (world == nullptr) {
        return galsim_date{0, 0};
    }
    const galsim::Date d = world->world.date();
    return galsim_date{d.year, d.day_of_year};
}

int64_t galsim_world_days_elapsed(const galsim_world* world) {
    return world != nullptr ? world->world.days_elapsed() : 0;
}

uint64_t galsim_world_state_hash(const galsim_world* world) {
    return world != nullptr ? world->world.state_hash() : 0;
}

}  // extern "C"
