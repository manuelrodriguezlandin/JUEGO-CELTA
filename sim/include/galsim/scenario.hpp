#pragma once

// Ready-made starting situations shared by the CLI, the C API (Unreal) and tools,
// so every front end builds the same world from the same data.

#include <cstddef>
#include <cstdint>
#include <optional>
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

// The starting situation of ADR 0009: a group of whole families leaves the mother
// settlement (Alto do Castro) and founds a new one (Castrolandín) in the spring
// of `start_year`. So that people have real families (parents, siblings,
// widows, cousins across the two castros), the mother settlement is simulated
// for `history_years` before the start with the same rules as the game. That
// history is random: when it does not end within 10 % of the requested sizes,
// another one is tried, with a seed derived from `seed`, the attempt number
// fixing everything (same seed => same world). See ADR 0010.
//
// The sizes are PROVISIONAL until the director answers round 5, question 1
// (docs/decisiones/pendientes.md): 70 people before the departure, the estimate
// of Parcero (2000), of whom 28 leave (option c, the studio's recommendation).
struct FoundingOptions {
    std::uint32_t mother_size = 70;   // living people in the mother settlement just before the departure
    std::uint32_t group_size = 28;    // people who leave, in whole families
    std::int32_t history_years = 30;  // years of the mother settlement simulated before start_year
    // Who may leave (provisional reconstruction: settlement fission is led by
    // young families). A family is a couple, or a widowed or single parent,
    // with the children under the dependent age (data/demografia.json); a
    // single adult without them is a family of one. The family leaves together
    // if the woman of the couple, or the single adult, is under max_head_age;
    // single adults without children must be at least min_single_age.
    std::int32_t max_head_age = 40;
    std::int32_t min_single_age = 18;
    std::string mother_name = "Alto do Castro";
    std::string new_name = "Castrolandín";
};

struct FoundingSetup {
    std::optional<World> world;             // Engaged on success.
    DemographySystem* demography = nullptr;  // Owned by the world.
    NamingSystem* naming = nullptr;          // Owned by the world.
    SettlementId mother = kNoSettlement;
    SettlementId founded = kNoSettlement;
    std::int64_t start_day = 0;   // Day of the departure: the game starts here.
    std::uint32_t attempts = 0;   // Histories simulated until the sizes fitted.
    bool sizes_met = false;       // False: none fitted within 10 %; the closest is used.
    std::string error;            // Human-readable reason on failure.
    explicit operator bool() const noexcept { return world.has_value(); }
};

// Builds the world of the founding. The world's calendar starts on 1 January of
// start_year - history_years; the departure happens on the first day of spring
// of start_year (FoundingSetup::start_day). A save of this world loads into a
// world made by setup_castro(world, 0, data_dir).
FoundingSetup create_founding(std::uint64_t seed, std::int32_t start_year, const std::string& data_dir,
                              const FoundingOptions& options = {});

}  // namespace galsim
