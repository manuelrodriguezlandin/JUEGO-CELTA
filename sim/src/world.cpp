#include "galsim/world.hpp"

#include <utility>

namespace galsim {

World::World(const WorldConfig& config) : config_(config) {}

World::~World() = default;

System* World::add_system(std::unique_ptr<System> system) {
    systems_.push_back(std::move(system));
    return systems_.back().get();
}

void World::step_days(std::int64_t days) {
    for (std::int64_t i = 0; i < days; ++i) {
        ++days_elapsed_;
        for (auto& system : systems_) {
            system->on_day(*this);
        }
    }
}

std::uint64_t World::state_hash() const noexcept {
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, config_.seed);
    h = hash_mix(h, static_cast<std::uint64_t>(config_.start_year));
    h = hash_mix(h, static_cast<std::uint64_t>(days_elapsed_));
    for (const auto& system : systems_) {
        h = hash_mix(h, system->state_hash());
    }
    return h;
}

}  // namespace galsim
