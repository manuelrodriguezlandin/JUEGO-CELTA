#pragma once

// The body of the opaque galsim_world of c_api.h. C++ only and NOT part of the
// C boundary: it is shared by c_api.cpp and the bridge of the text game
// (c_game.cpp, ADR 0045 block 3), whose galsim_game_world is a read-only view
// of the world the TextGame owns. Front-ends never include it.

#include <memory>

#include "galsim/c_api.h"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

struct galsim_world {
    // The world itself (null in a view: then `world` is someone else's).
    std::unique_ptr<galsim::World> owned;
    galsim::World& world;
    galsim::DemographySystem* demography = nullptr;  // Owned by `world`; null without demography.
    galsim::NamingSystem* naming = nullptr;          // Owned by `world`; null without names.
    galsim::AgendaSystem* agenda = nullptr;          // Owned by `world`; null without the agenda.
    galsim::AssemblySystem* assembly = nullptr;      // Owned by `world`; null without the assembly.
    galsim::ConstructionSystem* construction = nullptr;  // Owned by `world`; null without the construction.
    galsim::NeedsSystem* needs = nullptr;  // Owned by `world`; null without the castro systems (the weather).
    // Blocks 1 and 2 of the demo (ADR 0045): read only.
    galsim::FoodSystem* food = nullptr;
    galsim::SkillsSystem* skills = nullptr;
    galsim::ZonesSystem* zones = nullptr;
    galsim::MountainSystem* mountain = nullptr;
    // The thefts against the castro (ADR 0063 §21.22, U3c): read only; null without the conflicts.
    galsim::ConflictSystem* conflicts = nullptr;

    void set_systems(const galsim::CastroSetup& setup) noexcept {
        demography = setup.demography;
        naming = setup.naming;
        agenda = setup.agenda;
        assembly = setup.assembly;
        construction = setup.construction;
        needs = setup.needs;
        food = setup.food;
        skills = setup.skills;
        zones = setup.zones;
        mountain = setup.mountain;
        conflicts = setup.conflicts;
    }
};
