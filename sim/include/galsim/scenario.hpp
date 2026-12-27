#pragma once

// Ready-made starting situations shared by the CLI, the C API (Unreal) and tools,
// so every front end builds the same world from the same data.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/larder.hpp"
#include "galsim/mountain.hpp"
#include "galsim/naming.hpp"
#include "galsim/needs.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "galsim/skills.hpp"
#include "galsim/weddings.hpp"
#include "galsim/world.hpp"

namespace galsim {

struct CastroSetup {
    DemographySystem* demography = nullptr;  // Owned by the world; null on failure.
    NamingSystem* naming = nullptr;          // Owned by the world; null on failure.
    AgendaSystem* agenda = nullptr;          // Owned by the world; null on failure.
    AssemblySystem* assembly = nullptr;      // Owned by the world; its castro is `settlement`.
    FoodSystem* food = nullptr;              // Owned by the world; on only where enabled (ADR 0031).
    SkillsSystem* skills = nullptr;          // Owned by the world; on only where enabled (ADR 0037).
    ConstructionSystem* construction = nullptr;  // Owned by the world; on only where enabled (ADR 0043).
    NeedsSystem* needs = nullptr;            // Owned by the world; on only where enabled (ADR 0047).
    LifeSystem* life = nullptr;              // Owned by the world; El común (no state) unless a founding says (ADR 0053).
    ZonesSystem* zones = nullptr;            // Owned by the world; on from the first zone or errand order (ADR 0055).
    PrestigeSystem* prestige = nullptr;      // Owned by the world; on only where enabled (ADR 0062).
    NeighbourSystem* neighbours = nullptr;   // Owned by the world; on only where enabled (ADR 0063).
    ConflictSystem* conflicts = nullptr;     // Owned by the world; on only where enabled (ADR 0063 §11).
    MountainSystem* mountain = nullptr;      // Owned by the world; on only where enabled (ADR 0075).
    LarderSystem* larder = nullptr;          // Owned by the world; read-only, on only where enabled (ADR 0076).
    ArrivalsSystem* arrivals = nullptr;      // Owned by the world; on only where enabled (ADR 0091).
    WeddingsSystem* weddings = nullptr;      // Owned by the world; the very last, on only where enabled (ADR 0094).
    SettlementId settlement = kNoSettlement; // Home of the founders (none if founders == 0).
    std::string error;                       // Human-readable reason on failure.
    explicit operator bool() const noexcept { return demography != nullptr; }
};

struct CastroOptions {
    // Plan everyone's daily agenda from the first day (ADR 0026). Off by default
    // so that the castro games keep their hashes; the founding turns it on.
    bool agenda = false;
    // Switch the food on for the castro (ADR 0031). Off by default, like the agenda.
    bool food = false;
    // Switch the skills on for the castro (ADR 0037). Off by default, like the agenda.
    bool skills = false;
    // Switch the construction on for the castro (ADR 0043): every house opens
    // its hut. Off by default, like the agenda; it needs the agenda to work.
    bool construction = false;
    // Switch the needs on for the castro (ADR 0047). Off by default, like the agenda.
    bool needs = false;
};

// Adds the background demography (data_dir/demografia.json), the naming system
// (data_dir/nombres.json and epocas.json) and the daily agenda
// (data_dir/actividades.json, with cultivos.json, ganado.json and
// calendario.json; disabled unless options.agenda) and the seasonal assembly
// (data_dir/asamblea.json, ADR 0028) to `world`, and registers a
// settlement called `name` with `founders` people living in it, already named
// (0 adds the systems only, e.g. before loading a save: the save says whether
// the agenda was on). Call it once, on a freshly created world. On failure
// nothing is added.
CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir,
                         std::string_view name = "Castro", const CastroOptions& options = {});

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
    // Switch the daily agenda on at the departure (ADR 0026). The game wants
    // it; batch runs for reports can leave it off (it costs ~0.3 µs per person
    // and day and changes nothing else).
    bool agenda = true;
    // Switch the food of ADR 0031 on for the new castro at the departure (the
    // houses arrive with the situation of §3.1). Batch reports may leave it off.
    bool food = true;
    // Switch the skills of ADR 0037 on for the new castro at the departure:
    // the founders arrive with the levels of their life (P139). Batch reports
    // may leave them off (then the agenda and the food weigh nobody's mastery).
    bool skills = true;
    // Switch the construction of ADR 0043 on for the new castro at the
    // departure: every house arrives with its hut partly done (P37) and sleeps
    // where P314 says. Batch reports may leave it off (it needs the agenda).
    bool construction = true;
    // Colocar (construccion.md §5.8, P1480-P1489): each hut goes to its house's first marked
    // solar and the solar weighs (levelling, hauling, wood, water). False only for the «before»
    // of the criteria (galsim_build_criteria --colocar): the first free solar and no weight.
    bool sites = true;
    // Switch the needs of ADR 0047 on for the new castro at the departure:
    // everyone's rest and the cold of their night (decision 0046). Batch
    // reports may leave them off (then nobody tires and the food, the
    // construction and the agenda run as without them).
    bool needs = true;
    // The way of playing (decision 0052, ADR 0053): play_mode::kCommon ("El
    // común", the default: everything as before) or kLife ("Una vida"). Part
    // of the hash and of the save in Una vida only.
    std::uint8_t mode = play_mode::kCommon;
    // Count the work of the zones (ADR 0055) from the departure, without any
    // zone marked (P510). In "Una vida", where the player's zone orders are
    // vetoed, the community marks the suggested zones on the first day (P594),
    // so the world is that of "El común" with them marked: the woodpile
    // exists from the first day, wood is burnt every night and missed when short. Off, the zones
    // switch themselves on with the first zone or errand order (the hashes of
    // before P510 are those of a founding with zones = false).
    bool zones = true;
    // Test option of the criteria tools (P105): force the class of the first
    // agricultural year (food_code::kNormalYear, kScarceYear, kBadYear) or
    // food_code::kAnyYear to draw it; and weather events forced into it (mask).
    // The command of El común (ADR 0062): prestige, ranks, Mandar and Imponer
    // from the departure. Off by default so that the hashes of before stay;
    // the text game and `galsim --agenda` switch it on. Never in "Una vida".
    bool prestige = false;
    // The neighbours of the founded castro and their cattle thefts (ADR 0063
    // stage 2). Off by default so that the hashes of before stay; needs the food.
    bool neighbours = false;
    // The conflicts of the thefts (ADR 0063 stage 3a): claims, outcomes,
    // revenge, distrust. Off by default so that the hashes of before stay;
    // needs the neighbours.
    bool conflicts = false;
    // The mountain that comes back (ADR 0075, M1a): fields, patches and paths
    // that close when nobody works them. Off by default so that the hashes of
    // before stay; the text game and `galsim --agenda` switch it on. Needs the
    // zones and the agenda (in Una vida too).
    bool mountain = false;
    // The larder in sight (ADR 0076, E1 of the economy): read-only (no state,
    // no hash), but it costs a pass over the houses a day. Off by default so
    // that the batch tools do not pay it; the text game and `galsim --agenda`
    // switch it on. Needs the food.
    bool larder = false;
    // The barter inside the castro (E3 of the economy, economia.md §17; ADR
    // 0080): the houses without close kin trade once a week. Off by default
    // so that the hashes of before stay (E-M29); the text game and `galsim
    // --agenda` switch it on. Needs the food; kept in the saved game.
    bool trade = false;
    // What the castro gives out (E4a of the economy, economia.md §18-§19; ADR
    // 0092): the proposal 115, the aportes of each house, the gift and the
    // feast. Off by default (the hashes of before stay, E-M36); the text game
    // and `galsim --agenda` switch it on. Needs the food and the neighbours;
    // kept in the saved game.
    bool outside = false;
    // The people from outside (decision 0087 §1, ADR 0091): someone of a
    // neighbouring castro asks to stay now and then and the assembly votes
    // «darle sitio» (116). Off by default so that the hashes of before stay;
    // the text game and `galsim --agenda` switch it on. Needs the neighbours.
    bool arrivals = false;
    // The weddings with the neighbours of records (CF18, ADR 0094): whoever of
    // the castro has nobody to marry inside may marry someone of a neighbour.
    // Off by default so that the hashes of before stay; the text game and
    // `galsim --agenda --vecinos` switch it on (`--sin-bodas` off). Needs the
    // neighbours.
    bool neighbour_weddings = false;
    std::uint8_t forced_first_year = food_code::kAnyYear;
    std::uint32_t forced_first_events = 0;
    std::string mother_name = "Alto do Castro";
    std::string new_name = "Castrolandín";
};

struct FoundingSetup {
    std::optional<World> world;             // Engaged on success.
    DemographySystem* demography = nullptr;  // Owned by the world.
    NamingSystem* naming = nullptr;          // Owned by the world.
    AgendaSystem* agenda = nullptr;          // Owned by the world; enabled from the departure.
    AssemblySystem* assembly = nullptr;      // Owned by the world; the player's castro is `founded`.
    FoodSystem* food = nullptr;              // Owned by the world; on for `founded` unless options.food is false.
    SkillsSystem* skills = nullptr;          // Owned by the world; on for `founded` unless options.skills is false.
    ConstructionSystem* construction = nullptr;  // Owned by the world; on for `founded` unless options.construction is false.
    NeedsSystem* needs = nullptr;            // Owned by the world; on for `founded` unless options.needs is false.
    LifeSystem* life = nullptr;              // Owned by the world; options.mode for `founded`.
    ZonesSystem* zones = nullptr;            // Owned by the world; on for `founded` if options.zones (or from the first zone order).
    PrestigeSystem* prestige = nullptr;      // Owned by the world; on for `founded` if options.prestige (El común).
    NeighbourSystem* neighbours = nullptr;   // Owned by the world; on for `founded` if options.neighbours.
    ConflictSystem* conflicts = nullptr;     // Owned by the world; on for `founded` if options.conflicts.
    MountainSystem* mountain = nullptr;      // Owned by the world; on for `founded` if options.mountain.
    LarderSystem* larder = nullptr;          // Owned by the world; on for `founded` if options.larder (ADR 0076).
    ArrivalsSystem* arrivals = nullptr;      // Owned by the world; on for `founded` if options.arrivals (ADR 0091).
    WeddingsSystem* weddings = nullptr;      // Owned by the world; on for `founded` if options.neighbour_weddings (ADR 0094).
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
// of start_year (FoundingSetup::start_day). Unless options.agenda is false, the
// daily agenda is switched on at the departure (not during the history) and
// today's agenda is already planned.
// A save of this world loads into a world made by setup_castro(world, 0,
// data_dir).
FoundingSetup create_founding(std::uint64_t seed, std::int32_t start_year, const std::string& data_dir,
                              const FoundingOptions& options = {});

}  // namespace galsim
