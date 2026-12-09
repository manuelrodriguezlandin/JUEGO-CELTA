#pragma once

// Ready-made starting situations shared by the CLI, the C API (Unreal) and tools,
// so every front end builds the same world from the same data.

#include <cstddef>
#include <string>

#include "galsim/demography.hpp"
#include "galsim/world.hpp"

namespace galsim {

struct CastroSetup {
    DemographySystem* demography = nullptr;  // Owned by the world; null on failure.
    std::string error;                       // Human-readable reason on failure.
    explicit operator bool() const noexcept { return demography != nullptr; }
};

// Adds the background demography (data_dir/demografia.json) to `world` and
// founds a castro of `founders` people (0 adds the system only, e.g. before
// loading a save). Call it once, on a freshly created world.
CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir);

}  // namespace galsim
