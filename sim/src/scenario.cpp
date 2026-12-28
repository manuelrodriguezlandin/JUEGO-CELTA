#include "galsim/scenario.hpp"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"

namespace galsim {

namespace {

// Everything a castro world needs from data/, read once.
struct CastroData {
    std::optional<DemographyParams> demography;
    std::optional<NameTable> names;
    std::optional<EpochTable> epochs;
    std::optional<AgendaData> agenda;
    std::optional<AssemblyData> assembly;
    std::optional<FoodData> food;
    std::optional<SkillsData> skills;
    std::optional<ConstructionData> construction;
    std::optional<NeedsData> needs;
    std::optional<LifeData> life;
    std::optional<ZonesData> zones;
    std::optional<PrestigeData> prestige;
    std::optional<NeighbourData> neighbours;
    std::optional<WarData> war;
    std::optional<ConflictData> conflicts;
    std::optional<MountainData> mountain;
    std::optional<LarderData> larder;
    std::optional<ArrivalData> arrivals;
    std::string error;
};

CastroData load_castro_data(const std::string& data_dir) {
    CastroData data;
    DemographyLoadResult demography = load_demography(data_dir + "/demografia.json");
    if (!demography) {
        data.error = demography.error;
        return data;
    }
    NameLoadResult names = load_names(data_dir + "/nombres.json");
    if (!names) {
        data.error = names.error;
        return data;
    }
    EpochLoadResult epochs = load_epochs(data_dir + "/epocas.json");
    if (!epochs) {
        data.error = epochs.error;
        return data;
    }
    FarmingLoadResult farming = load_farming(data_dir);
    if (!farming) {
        data.error = farming.error;
        return data;
    }
    AgendaLoadResult agenda = load_agenda(data_dir + "/actividades.json", *farming.data);
    if (!agenda) {
        data.error = agenda.error;
        return data;
    }
    AssemblyLoadResult assembly = load_assembly(data_dir + "/asamblea.json");
    if (!assembly) {
        data.error = assembly.error;
        return data;
    }
    FoodLoadResult food = load_food(data_dir);
    if (!food) {
        data.error = food.error;
        return data;
    }
    SkillsLoadResult skills = load_skills(data_dir + "/habilidades.json", *agenda.data);
    if (!skills) {
        data.error = skills.error;
        return data;
    }
    ConstructionLoadResult construction =
        load_construction(data_dir + "/construccion.json", *agenda.data, *skills.data, *farming.data, *epochs.table);
    if (!construction) {
        data.error = construction.error;
        return data;
    }
    NeedsLoadResult needs = load_needs(data_dir + "/necesidades.json", *agenda.data);
    if (!needs) {
        data.error = needs.error;
        return data;
    }
    LifeLoadResult life = load_life(data_dir + "/vida.json", *agenda.data);
    if (!life) {
        data.error = life.error;
        return data;
    }
    data.life = std::move(life.data);
    TalkLoadResult talk = load_talk(data_dir + "/charla.json", *agenda.data);
    if (!talk) {
        data.error = talk.error;
        return data;
    }
    data.life->talk = std::move(talk.data);
    ZonesLoadResult zones = load_zones(data_dir + "/zonas.json", *agenda.data);
    if (!zones) {
        data.error = zones.error;
        return data;
    }
    PrestigeLoadResult prestige = load_prestige(data_dir + "/mando.json");
    if (!prestige) {
        data.error = prestige.error;
        return data;
    }
    data.prestige = std::move(prestige.data);
    SiteLoadResult sites = load_sites(data_dir);
    if (!sites) {
        data.error = sites.error;
        return data;
    }
    NeighbourLoadResult neighbours = load_neighbours(data_dir + "/vecinos.json", *sites.table);
    if (!neighbours) {
        data.error = neighbours.error;
        return data;
    }
    WarLoadResult war = load_war(data_dir + "/guerra.json");
    if (!war) {
        data.error = war.error;
        return data;
    }
    ConflictLoadResult conflicts = load_conflicts(data_dir + "/conflictos.json");
    if (!conflicts) {
        data.error = conflicts.error;
        return data;
    }
    MountainLoadResult mountain = load_mountain(data_dir + "/monte.json");
    if (!mountain) {
        data.error = mountain.error;
        return data;
    }
    LarderLoadResult larder = load_larder(data_dir + "/despensa.json");
    if (!larder) {
        data.error = larder.error;
        return data;
    }
    ArrivalLoadResult arrivals = load_arrivals(data_dir + "/llegadas.json");
    if (!arrivals) {
        data.error = arrivals.error;
        return data;
    }
    data.arrivals = std::move(arrivals.data);
    data.larder = std::move(larder.data);
    data.mountain = std::move(mountain.data);
    data.neighbours = std::move(neighbours.data);
    data.war = std::move(war.data);
    data.conflicts = std::move(conflicts.data);
    data.zones = std::move(zones.data);
    data.needs = std::move(needs.data);
    data.construction = std::move(construction.data);
    data.skills = std::move(skills.data);
    data.food = std::move(food.data);
    data.assembly = std::move(assembly.data);
    data.demography = std::move(demography.params);
    data.agenda = std::move(agenda.data);
    data.names = std::move(names.table);
    data.epochs = std::move(epochs.table);
    return data;
}

bool valid_name(std::string_view name) { return !name.empty() && name.size() <= Settlements::kMaxNameBytes; }

// Adds the systems of a castro world, in the order every front end uses.
CastroSetup add_castro_systems(World& world, const CastroData& data) {
    CastroSetup setup;
    setup.demography =
        static_cast<DemographySystem*>(world.add_system(std::make_unique<DemographySystem>(*data.demography)));
    setup.naming = static_cast<NamingSystem*>(world.add_system(std::make_unique<NamingSystem>(*data.names, *data.epochs)));
    setup.agenda =
        static_cast<AgendaSystem*>(world.add_system(std::make_unique<AgendaSystem>(*data.agenda, setup.demography)));
    setup.assembly = static_cast<AssemblySystem*>(
        world.add_system(std::make_unique<AssemblySystem>(*data.assembly, setup.agenda, setup.demography)));
    setup.food = static_cast<FoodSystem*>(world.add_system(
        std::make_unique<FoodSystem>(*data.food, setup.agenda, setup.demography, setup.assembly)));
    setup.assembly->set_food(setup.food);
    setup.agenda->set_assembly(setup.assembly);  // P854-P856: the player's castro and the heads of the houses
    setup.skills = static_cast<SkillsSystem*>(world.add_system(std::make_unique<SkillsSystem>(*data.skills, setup.agenda)));
    setup.agenda->set_skills(setup.skills);
    setup.food->set_skills(setup.skills);
    setup.construction = static_cast<ConstructionSystem*>(world.add_system(std::make_unique<ConstructionSystem>(
        *data.construction, setup.agenda, setup.demography, setup.assembly, setup.food, setup.skills)));
    setup.agenda->set_construction(setup.construction);
    setup.food->set_construction(setup.construction);
    setup.assembly->set_construction(setup.construction);
    setup.needs = static_cast<NeedsSystem*>(world.add_system(
        std::make_unique<NeedsSystem>(*data.needs, setup.agenda, setup.food, setup.construction)));
    setup.agenda->set_needs(setup.needs);
    setup.food->set_needs(setup.needs);
    setup.construction->set_needs(setup.needs);
    setup.needs->set_skills(setup.skills);
    setup.demography->set_needs(setup.needs);
    setup.demography->set_food(setup.food);  // P1854, P1855: read only
    // The way of playing (ADR 0053), the last: no state in El común.
    setup.life = static_cast<LifeSystem*>(world.add_system(std::make_unique<LifeSystem>(
        *data.life, setup.agenda, setup.assembly, setup.food, setup.needs, setup.construction)));
    setup.agenda->set_life(setup.life);
    setup.construction->set_life(setup.life);
    setup.food->set_life(setup.life);  // E2d: the requests to the led person's house (§16.6)
    setup.zones = static_cast<ZonesSystem*>(
        world.add_system(std::make_unique<ZonesSystem>(*data.zones, setup.agenda, setup.demography)));
    setup.zones->set_needs(setup.needs);
    setup.life->set_zones(setup.zones);
    setup.zones->set_skills(setup.skills);
    setup.zones->set_assembly(setup.assembly);
    setup.zones->set_food(setup.food);
    setup.agenda->set_zones(setup.zones);
    setup.food->set_zones(setup.zones);
    setup.needs->set_zones(setup.zones);
    setup.construction->set_zones(setup.zones);
    setup.zones->set_construction(setup.construction);
    // The command (ADR 0062), the last: no state until enabled.
    setup.prestige = static_cast<PrestigeSystem*>(world.add_system(
        std::make_unique<PrestigeSystem>(*data.prestige, setup.agenda, setup.demography, setup.assembly)));
    setup.prestige->set_food(setup.food);
    setup.food->set_prestige(setup.prestige);
    setup.assembly->set_prestige(setup.prestige);
    setup.zones->set_prestige(setup.prestige);
    // The neighbours (ADR 0063 stage 2), the last: no state until enabled.
    setup.neighbours = static_cast<NeighbourSystem*>(
        world.add_system(std::make_unique<NeighbourSystem>(*data.neighbours, *data.war, setup.food)));
    setup.food->set_neighbours(setup.neighbours);
    // The conflicts (ADR 0063 stage 3a), the last: no state until enabled.
    setup.conflicts = static_cast<ConflictSystem*>(world.add_system(std::make_unique<ConflictSystem>(
        *data.conflicts, setup.food, setup.neighbours, setup.assembly, setup.demography)));
    setup.neighbours->set_conflicts(setup.conflicts);
    setup.food->set_conflicts(setup.conflicts);
    // 3b (ADR 0063 §12): the causes inside read the day's plan, the zones,
    // Una vida and the beds; the agenda and the construction read who is set aside.
    setup.conflicts->set_agenda(setup.agenda);
    setup.conflicts->set_zones(setup.zones);
    setup.conflicts->set_life(setup.life);
    setup.life->set_conflicts(setup.conflicts);  // M2b (§13.5): read only
    setup.conflicts->set_needs(setup.needs);
    setup.agenda->set_conflicts(setup.conflicts);
    setup.construction->set_conflicts(setup.conflicts);
    // 4a (ADR 0063 §16): the party's hunting, the wounds, the violent deaths
    // and the trust cost of «Atentos».
    setup.conflicts->set_skills(setup.skills);
    setup.conflicts->set_construction(setup.construction);
    setup.conflicts->set_prestige(setup.prestige);
    setup.needs->set_conflicts(setup.conflicts);
    setup.demography->set_conflicts(setup.conflicts);
    setup.assembly->set_neighbours(setup.neighbours);
    // The mountain (ADR 0075), the last: no state until enabled.
    setup.mountain = static_cast<MountainSystem*>(world.add_system(std::make_unique<MountainSystem>(
        *data.mountain, setup.zones, setup.agenda, setup.food, setup.needs, setup.demography)));
    setup.zones->set_mountain(setup.mountain);
    setup.agenda->set_mountain(setup.mountain);
    setup.food->set_mountain(setup.mountain);
    // M1b: the 114 of the shared mountain (the assembly asks, the mountain reads the votes).
    setup.mountain->set_assembly(setup.assembly);
    setup.assembly->set_mountain(setup.mountain);
    // M1c: the fire that escapes reaches the roofs (the construction reads it
    // the next morning) and, with the order 720, the prestige.
    setup.mountain->set_construction(setup.construction);
    setup.construction->set_mountain(setup.mountain);
    setup.prestige->set_mountain(setup.mountain);
    setup.prestige->set_readers(setup.conflicts, setup.construction, setup.skills, setup.zones);
    // The larder in sight (ADR 0076), the last: read-only, never any state.
    setup.larder = static_cast<LarderSystem*>(world.add_system(std::make_unique<LarderSystem>(
        *data.larder, setup.food, setup.zones, setup.construction, setup.assembly)));
    setup.food->set_larder_data(&setup.larder->data());  // E2c-2: lo justo and el margen of the help
    setup.life->set_larder(setup.larder);  // P1163: the food light of the replies of topic 1 (read only)
    // The people from outside (ADR 0091), the very last: no state until enabled.
    setup.arrivals = static_cast<ArrivalsSystem*>(world.add_system(std::make_unique<ArrivalsSystem>(
        *data.arrivals, setup.agenda, setup.demography, setup.assembly, setup.food, setup.neighbours)));
    setup.arrivals->set_prestige(setup.prestige);
    setup.arrivals->set_life(setup.life);
    setup.demography->set_arrivals(setup.arrivals);
    setup.assembly->set_arrivals(setup.arrivals);
    setup.food->set_arrivals(setup.arrivals);
    setup.neighbours->set_arrivals(setup.arrivals);
    setup.prestige->set_arrivals(setup.arrivals);
    // The weddings with the neighbours of records (ADR 0094), the very last: no state until enabled.
    setup.weddings = static_cast<WeddingsSystem*>(world.add_system(
        std::make_unique<WeddingsSystem>(setup.agenda, setup.demography, setup.assembly, setup.neighbours)));
    setup.weddings->set_conflicts(setup.conflicts);
    setup.weddings->set_needs(setup.needs);
    setup.weddings->set_arrivals(setup.arrivals);
    setup.weddings->set_life(setup.life);
    setup.demography->set_weddings(setup.weddings);
    setup.neighbours->set_weddings(setup.weddings);
    setup.conflicts->set_weddings(setup.weddings);
    setup.assembly->set_weddings(setup.weddings);  // P1795
    setup.arrivals->set_weddings(setup.weddings);  // 0093
    return setup;
}

// ------------------------------------------------------------------ founding

constexpr std::uint64_t kAttemptSeedStream = 0x464F554E44000000ULL;  // "FOUND"
constexpr std::uint64_t kGroupStream = 0x47524F5550000000ULL;        // "GROUP"
constexpr std::uint32_t kMaxAttempts = 64;

std::uint64_t attempt_seed(std::uint64_t seed, std::uint32_t attempt) {
    if (attempt == 0) return seed;
    Rng rng = Rng::for_stream(seed, kAttemptSeedStream | attempt);
    return rng.next_u64();
}

std::int64_t tolerance(std::int64_t target) { return std::max<std::int64_t>(2, target / 10); }

// A family that leaves or stays together, in id order.
using Family = std::vector<PersonId>;

// Families of the living people of `home` that may leave (FoundingOptions).
std::vector<Family> movable_families(const World& world, const DemographySystem& demography, SettlementId home,
                                     const FoundingOptions& options) {
    const People& people = world.people();
    const std::int64_t today = world.days_elapsed();
    const std::int64_t dependent = (demography.params().dependent_age * Fixed::from_int(kDaysPerYear)).floor_int();
    auto lives_here = [&](PersonId id) {
        const Person* p = people.find(id);
        return p != nullptr && !p->is_dead() && p->home == home;
    };
    auto is_child = [&](const Person& p) { return today - p.birth_day < dependent; };

    std::vector<std::size_t> family_of(people.size() + 1, SIZE_MAX);
    std::vector<Family> families;
    std::vector<PersonId> heads;
    // Adults: couples (keyed by the woman) and single adults.
    for (const PersonId id : people.living()) {
        const Person& p = people.all()[id - 1];
        if (p.home != home || is_child(p) || family_of[id] != SIZE_MAX) continue;
        const PersonId partner = demography.partner_of(id);
        Family family{id};
        PersonId head = id;
        if (partner != kNobody && lives_here(partner)) {
            family.push_back(partner);
            head = p.sex == Sex::Female ? id : partner;
        }
        for (const PersonId member : family) family_of[member] = families.size();
        families.push_back(std::move(family));
        heads.push_back(head);
    }
    // Children go with their mother, or with their father if she is not here.
    for (const PersonId id : people.living()) {
        const Person& p = people.all()[id - 1];
        if (p.home != home || !is_child(p)) continue;
        PersonId parent = lives_here(p.mother) ? p.mother : (lives_here(p.father) ? p.father : kNobody);
        if (parent == kNobody || family_of[parent] == SIZE_MAX) continue;  // orphans stay with the community
        family_of[id] = family_of[parent];
        families[family_of[parent]].push_back(id);
    }
    std::vector<Family> movable;
    for (std::size_t i = 0; i < families.size(); ++i) {
        const Person& head = people.all()[heads[i] - 1];
        const std::int64_t age = People::age_years(head, today);
        if (age >= options.max_head_age) continue;
        if (families[i].size() == 1 && age < options.min_single_age) continue;
        std::sort(families[i].begin(), families[i].end());
        movable.push_back(std::move(families[i]));
    }
    return movable;
}

// Picks families at random until the group reaches the target (within the
// tolerance), never overshooting it by more than the tolerance.
std::vector<PersonId> pick_group(const World& world, std::vector<Family> families, std::int64_t target) {
    Rng rng = world.stream(kGroupStream);
    for (std::size_t i = families.size(); i > 1; --i) {  // Fisher-Yates
        const auto j = static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(i) - 1));
        std::swap(families[i - 1], families[j]);
    }
    const std::int64_t slack = tolerance(target);
    std::vector<PersonId> group;
    for (const Family& family : families) {
        const auto size = static_cast<std::int64_t>(group.size() + family.size());
        if (size > target + slack) continue;
        group.insert(group.end(), family.begin(), family.end());
        if (static_cast<std::int64_t>(group.size()) >= target - slack) break;
    }
    std::sort(group.begin(), group.end());
    return group;
}

std::size_t living_in(const World& world, SettlementId home) {
    std::size_t n = 0;
    for (const PersonId id : world.people().living()) n += world.people().all()[id - 1].home == home ? 1U : 0U;
    return n;
}

}  // namespace

CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir,
                         std::string_view name, const CastroOptions& options) {
    CastroSetup setup;
    if (founders > 0 && !valid_name(name)) {
        setup.error = "invalid settlement name";
        return setup;
    }
    const CastroData data = load_castro_data(data_dir);
    if (!data.error.empty()) {
        setup.error = data.error;
        return setup;
    }
    setup = add_castro_systems(world, data);
    if (founders > 0) {
        setup.settlement = world.add_settlement(name, world.days_elapsed());
        setup.demography->add_population(world, founders, setup.settlement);
        setup.assembly->set_player_settlement(setup.settlement);
    }
    setup.naming->name_newcomers(world);
    if (options.skills && setup.settlement != kNoSettlement) setup.skills->enable(world, setup.settlement);
    if (options.construction && options.agenda && setup.settlement != kNoSettlement) {
        setup.construction->enable(world, setup.settlement);
    }
    if (options.agenda) {
        setup.agenda->set_enabled(true);
        setup.agenda->plan_today(world);
    }
    if (options.food && setup.settlement != kNoSettlement) setup.food->enable(world, setup.settlement);
    if (options.needs && setup.settlement != kNoSettlement) setup.needs->enable(world, setup.settlement);
    return setup;
}

FoundingSetup create_founding(std::uint64_t seed, std::int32_t start_year, const std::string& data_dir,
                              const FoundingOptions& options) {
    FoundingSetup result;
    if (options.group_size == 0 || options.mother_size <= options.group_size || options.mother_size > 100000) {
        result.error = "the group must be smaller than the mother settlement (and both positive)";
        return result;
    }
    if (options.history_years < 1 || options.history_years > 200) {
        result.error = "history_years must be between 1 and 200";
        return result;
    }
    if (!valid_name(options.mother_name) || !valid_name(options.new_name)) {
        result.error = "invalid settlement name";
        return result;
    }
    const CastroData data = load_castro_data(data_dir);
    if (!data.error.empty()) {
        result.error = data.error;
        return result;
    }

    const auto group_target = static_cast<std::int64_t>(options.group_size);
    const auto rest_target = static_cast<std::int64_t>(options.mother_size - options.group_size);
    // The history grows about 0.5 % a year without crises (ADR 0007): start
    // smaller so that it ends near the requested size.
    const auto initial = static_cast<std::size_t>(
        std::max<std::int64_t>(2, static_cast<std::int64_t>(options.mother_size) * 1000 /
                                      (1000 + 5 * static_cast<std::int64_t>(options.history_years))));
    std::int64_t best_error = INT64_MAX;

    for (std::uint32_t attempt = 0; attempt < kMaxAttempts; ++attempt) {
        WorldConfig config;
        config.seed = attempt_seed(seed, attempt);
        config.start_year = start_year - options.history_years;
        World world(config);
        CastroSetup systems = add_castro_systems(world, data);
        const SettlementId mother = world.add_settlement(options.mother_name, 0);
        systems.demography->add_population(world, initial, mother);
        systems.naming->name_newcomers(world);

        world.step_days(static_cast<std::int64_t>(options.history_years) * kDaysPerYear);
        while (season_of(world.date().day_of_year) != Season::Spring) world.step_days(1);

        const std::vector<PersonId> group = pick_group(
            world, movable_families(world, *systems.demography, mother, options), group_target);
        const auto leaving = static_cast<std::int64_t>(group.size());
        const auto staying = static_cast<std::int64_t>(living_in(world, mother)) - leaving;
        const std::int64_t error = std::abs(leaving - group_target) + std::abs(staying - rest_target);
        const bool fits = std::abs(leaving - group_target) <= tolerance(group_target) &&
                          std::abs(staying - rest_target) <= tolerance(rest_target);
        if (error >= best_error && !fits) continue;
        best_error = error;

        const SettlementId founded = world.found_settlement(options.new_name, mother);
        for (const PersonId id : group) (void)world.move_person(id, founded, event_kind::move_reason::kFounding);
        if (options.skills) systems.skills->enable(world, founded);
        systems.assembly->set_player_settlement(founded);
        systems.construction->set_sites(options.sites);  // P1487 (not saved: only the criteria's «before» turns it off)
        if (options.construction && options.agenda) systems.construction->enable(world, founded);
        if (options.agenda) {
            systems.agenda->set_enabled(true);
            systems.agenda->plan_today(world);
        }
        if (options.food) {
            systems.food->force_next_year(options.forced_first_year);
            systems.food->force_next_events(options.forced_first_events);
            systems.food->enable(world, founded);
            systems.food->set_trade(options.trade);
            systems.food->set_outside(options.outside);
        }
        if (options.needs) systems.needs->enable(world, founded);
        if (!systems.life->start(world, options.mode, founded)) {
            result.error = "unknown play mode";
            return result;
        }
        if (options.zones && options.agenda) {
            systems.zones->enable(world, founded);
            // P594: in Una vida the community marks the help's zones itself.
            if (options.mode == play_mode::kLife) {
                OrderId last = kNoOrder;
                for (const OrderRequest& r : systems.zones->suggested(world, founded, world.days_elapsed() + 1)) {
                    const OrderId id = world.submit_order(r);
                    if (id != kNoOrder) last = id;
                }
                systems.life->allow_community_orders(last);
            }
        }
        // The command of El común (ADR 0062): never in Una vida.
        if (options.prestige && options.agenda && options.mode == play_mode::kCommon) {
            systems.prestige->enable(world, founded);
        }
        // The neighbours (ADR 0063 stage 2): they need the food to steal from.
        if (options.neighbours && options.food) systems.neighbours->enable(world, founded, mother);
        // The conflicts (ADR 0063 stage 3a; since 3b, P722, without the
        // neighbours too: only scale A). A house that leaves goes to the mother castro.
        if (options.conflicts && options.food && (options.agenda || systems.neighbours->enabled())) {
            systems.conflicts->enable(world, founded, mother);
        }
        // The mountain (ADR 0075): with the zones on, in both modes.
        if (options.mountain && systems.zones->enabled_for(founded)) systems.mountain->enable(world, founded);
        // The larder in sight (ADR 0076): read-only, where the food is on.
        if (options.larder && options.food) systems.larder->enable(founded);
        // The people from outside (ADR 0091): with the neighbours.
        if (options.arrivals && systems.neighbours->enabled()) systems.arrivals->enable(world, founded, mother);
        // The weddings with the neighbours of records (ADR 0094): with the neighbours.
        if (options.neighbour_weddings && systems.neighbours->enabled()) systems.weddings->enable(world, founded, mother);
        result.world.emplace(std::move(world));
        result.demography = systems.demography;
        result.naming = systems.naming;
        systems.assembly->set_player_settlement(founded);
        result.agenda = systems.agenda;
        result.assembly = systems.assembly;
        result.food = systems.food;
        result.skills = systems.skills;
        result.construction = systems.construction;
        result.needs = systems.needs;
        result.life = systems.life;
        result.zones = systems.zones;
        result.prestige = systems.prestige;
        result.neighbours = systems.neighbours;
        result.conflicts = systems.conflicts;
        result.mountain = systems.mountain;
        result.larder = systems.larder;
        result.arrivals = systems.arrivals;
        result.weddings = systems.weddings;
        result.mother = mother;
        result.founded = founded;
        result.start_day = result.world->days_elapsed();
        result.attempts = attempt + 1;
        result.sizes_met = fits;
        if (fits) break;
    }
    return result;
}

}  // namespace galsim
