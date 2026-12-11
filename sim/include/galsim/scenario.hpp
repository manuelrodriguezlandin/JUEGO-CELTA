#pragma once

// Ready-made starting situations shared by the CLI, the C API (Unreal) and tools,
// so every front end builds the same world from the same data.

#include <cstddef>
#include <string>
#include <string_view>

#include "galsim/demography.hpp"
#include "galsim/naming.hpp"
#include "galsim/world.hpp"

namespace galsim {

struct CastroSetup {
    DemographySystem* demography = nullptr;  // Owned by the world; null on failure.
    NamingSystem* naming = nullptr;          // Owned by the world; null on failure.
    SettlementId settlement = kNoSettlement; // Home of the founders (none if founders == 0).
    std::string error;                       // Human-readable reason on failure.
    explicit operator bool() const noexcept { return demography != nullptr; }
};

// Adds the background demography (data_dir/demografia.json) and the naming
// system (data_dir/nombres.json and epocas.json) to `world`, and registers a
// settlement called `name` with `founders` people living in it, already named
// (0 adds the systems only, e.g. before loading a save). Call it once, on a
// freshly created world. On failure nothing is added.
CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir,
                         std::string_view name = "Castro");

}  // namespace galsim
