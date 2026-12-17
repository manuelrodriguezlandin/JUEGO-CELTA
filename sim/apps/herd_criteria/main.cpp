// Criteria of the herds of the food (H1.5: "the herd neither explodes nor dies
// out without a cause in 50 years"; P123: stationary replacement; ADR 0067).
//
//   galsim_herd_criteria [--semillas 100] [--anios 50] [--comprobar] [--vecinos]
//
// --vecinos: with the neighbours' thefts on (diagnosis): every day is
// measured and the thefts fall in "other days" (the morning after the night).
//
// Plays the founding (everything on, as the text game, without neighbours)
// and follows the herd of the player's castro as a weight (cattle x3, sheep,
// goats and pigs x1, expected heads). The herd only changes on four kinds of
// day: births (1 March), the autumn selection and the pig slaughter (the
// stationary replacement: together they must leave it as it was), and the
// days someone dies or leaves the castro (their share goes to a kin heir in
// the castro or, without one, leaves with them: a cause, P685).
//  - G1: replacement without cause: on the herd days without a death or a
//    move, births x selection (or slaughter) is x1 a year for every species
//    (within 0.5 %), and nothing changes on the other days.
//  - G2: no extinction: no game ends below 25 % of its starting herd, and the
//    mean ends >= 50 %.
//  - G3: no explosion: no game ends above 200 %.
//  - Report: what left with the dead without an heir and with those who moved
//    out, and what the rest of the days changed (must be 0).
// Output in Spanish; doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

struct Game {
    double start = 0;
    double end = 0;
    double replacement = 0;  // change on births, selection and slaughter days without deaths or moves
    double died = 0;         // change on days with a death in the castro
    double moved = 0;        // change on days with a move out of the castro
    double other = 0;        // change on any other day (should be 0)
    std::vector<double> by_decade;
};

double weight(const World& world, const FoodSystem& food, SettlementId castro) {
    double w = 0;
    for (const HouseFood& h : food.houses(world, castro)) {
        w += 3 * h.heads[food_code::kCattle].to_double() + h.heads[food_code::kSheep].to_double() +
             h.heads[food_code::kGoat].to_double() + h.heads[food_code::kPig].to_double();
    }
    return w;
}

std::array<double, food_code::kSpecies> species(const World& world, const FoodSystem& food, SettlementId castro) {
    std::array<double, food_code::kSpecies> out{};
    for (const HouseFood& h : food.houses(world, castro)) {
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) out[k] += h.heads[k].to_double();
    }
    return out;
}

// Log of the herd factor of each species on the clean herd days (births,
// selection, slaughter without a death or a move that day).
// [0] births, [1] selection or slaughter.
std::array<std::array<double, food_code::kSpecies>, 2> g_cycle_log{};
std::array<std::array<std::int64_t, food_code::kSpecies>, 2> g_cycle_days{};

bool play(std::uint64_t seed, std::int32_t years, Game& g, bool neighbours) {
    FoundingOptions options;
    options.neighbours = neighbours;  // diagnosis only: the thefts are a cause (ADR 0063)
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return false;
    }
    World& world = *setup.world;
    const FoodSystem& food = *setup.food;
    const FoodParams& p = food.data().params;
    double prev = weight(world, food, setup.founded);
    std::array<double, food_code::kSpecies> prev_species = species(world, food, setup.founded);
    g.start = prev;
    g.by_decade.push_back(prev);
    const std::int64_t days = static_cast<std::int64_t>(years) * kDaysPerYear;
    for (std::int64_t d = 1; d <= days; ++d) {
        world.step_days(1);
        const std::int32_t doy = world.date().day_of_year;
        bool died = false;
        bool moved = false;
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= world.people().size() &&
                world.people().all()[e.subject - 1].home == setup.founded) {
                died = true;
            }
            if (e.kind == event_kind::kMove && event_kind::move_origin(e.value) == setup.founded) moved = true;
        }
        const bool herd_day = doy == p.day_births || doy == p.day_selection || doy == p.day_pig_slaughter;
        if (d % (10 * kDaysPerYear) == 0) g.by_decade.push_back(weight(world, food, setup.founded));
        // Quiet days are skipped: the herd only changes on these (the "other"
        // bucket checks it once a year).
        if (!neighbours && !herd_day && !died && !moved && doy != 0) continue;
        const std::array<double, food_code::kSpecies> now_species = species(world, food, setup.founded);
        if (herd_day && !died && !moved) {
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                if (prev_species[k] <= 0 || now_species[k] == prev_species[k]) continue;
                const std::size_t which = doy == p.day_births ? 0 : 1;
                g_cycle_log[which][k] += std::log(now_species[k] / prev_species[k]);
                ++g_cycle_days[which][k];
            }
        }
        prev_species = now_species;
        const double now = weight(world, food, setup.founded);
        const double change = now - prev;
        if (herd_day) {
            g.replacement += change;
        } else if (died) {
            g.died += change;
        } else if (moved) {
            g.moved += change;
        } else {
            g.other += change;
        }
        prev = now;
    }
    g.end = prev;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::int32_t years = 50;
    bool check = false;
    bool neighbours = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--semillas" && i + 1 < argc) {
            seeds = std::atoll(argv[++i]);
        } else if (a == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--vecinos") {
            neighbours = true;
        } else {
            std::fprintf(stderr, "uso: galsim_herd_criteria [--semillas N] [--anios Y] [--comprobar] [--vecinos]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;
    std::vector<Game> games;
    for (std::int64_t s = 1; s <= seeds; ++s) {
        Game g;
        if (!play(static_cast<std::uint64_t>(s), years, g, neighbours)) return 1;
        games.push_back(g);
    }
    double start = 0;
    double end = 0;
    double replacement = 0;
    double died = 0;
    double moved = 0;
    double other = 0;
    double low = 1e9;
    double high = 0;
    std::vector<double> decade;
    for (const Game& g : games) {
        start += g.start;
        end += g.end;
        replacement += g.replacement;
        died += g.died;
        moved += g.moved;
        other += g.other;
        const double r = g.start > 0 ? g.end / g.start : 1.0;
        low = std::min(low, r);
        high = std::max(high, r);
        if (decade.size() < g.by_decade.size()) decade.resize(g.by_decade.size(), 0.0);
        for (std::size_t i = 0; i < g.by_decade.size(); ++i) decade[i] += g.by_decade[i];
    }
    const auto pct = [start](double v) { return start > 0 ? 100.0 * v / start : 0.0; };
    std::printf("Ganado del castro (peso: vacas x3, ovejas, cabras y cerdos x1): %lld partidas de %d años\n\n",
                static_cast<long long>(seeds), years);
    std::printf("Media por década:");
    for (std::size_t i = 0; i < decade.size(); ++i) {
        std::printf("  año %zu: %.1f", i * 10, decade[i] / static_cast<double>(games.size()));
    }
    std::printf("\n");
    std::printf("Al final: %.0f %% del de partida (la peor partida %.0f %%, la mejor %.0f %%)\n", pct(end), 100.0 * low,
                100.0 * high);
    std::printf("  días de partos, selección y matanza (con alguna muerte el mismo día): %+.1f %%\n", pct(replacement));
    std::printf("  con los muertos sin heredero en el castro: %+.1f %%\n", pct(died));
    std::printf("  con los que se van del castro: %+.1f %%\n", pct(moved));
    std::printf("  otros días%s: %+.2f %%\n", neighbours ? " (con los robos)" : "", pct(other));
    const char* names[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
    double worst = 0;
    std::printf("Reposición por año (partos x selección o matanza, días sin muertes ni mudanzas):");
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const auto mean = [k](std::size_t which) {
            return g_cycle_log[which][k] / static_cast<double>(std::max<std::int64_t>(1, g_cycle_days[which][k]));
        };
        const double factor = std::exp(mean(0) + mean(1));
        worst = std::max(worst, std::abs(factor - 1.0));
        std::printf(" %s x%.4f", names[k], factor);
    }
    std::printf("\n");
    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&ok](const char* name, bool pass) {
        std::printf("%s: %s\n", name, pass ? "cumple" : "NO CUMPLE");
        ok = ok && pass;
    };
    std::printf("\n");
    verdict("G1 reposición sin causa (cada especie x1 ± 0,5 % al año; otros días 0)", worst <= 0.005 && std::abs(pct(other)) <= 0.1);
    verdict("G2 sin extinción (ninguna < 25 %, media >= 50 %)", low >= 0.25 && pct(end) >= 50.0);
    verdict("G3 sin explosión (ninguna > 200 %)", high <= 2.0);
    return ok ? 0 : 1;
}
