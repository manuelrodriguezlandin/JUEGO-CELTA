// Performance tests and profile of the core (ADR 0029, ADR 0041), timed with a
// wall clock. Doubles and clocks are only for the report: the simulation
// itself is untouched (the profile watches the daily loop through
// World::set_observer, which changes nothing).
//
//   galsim_bench [--castro 15000] [--years 100] [--seed 42] [--tope-s 20] [--datos data]
//       A castro of N founders lived for Y years with the background demography
//       (the guard against costs growing with the square of the population;
//       the baseline before ADR 0029 was 42.5 s).
//   galsim_bench --fundacion [--alto 70] [--grupo 28] [--years 1] [--tope-s S]
//       The founding of the text game (agenda, food and skills on in the new
//       castro): the history is set up first and only the years of play are
//       timed against the budget.
//   --sistemas   with --castro: the agenda, the food, the skills and the needs on as well.
//   --perfil     time of each system per simulated day and per person-day.
//   --sin-obras  with --fundacion: the construction (ADR 0043) off, to measure what it adds.
//   --sin-necesidades  with --fundacion: the needs (ADR 0047) off, likewise.
//   --zonas      with --fundacion: the help's layout of work zones (ADR 0055,
//                zona sugerir) given on the first day. The zones count from
//                the founding anyway (P510: the woodpile); --sin-zonas, off.
//   --vida       with --fundacion: Una vida (ADR 0053), someone led, to measure the life system.
//   --mando      with --fundacion: the command of El común on (prestige, ADR 0062), as the text game.
//   --conflictos with --fundacion: the neighbours, their thefts and the conflicts on (ADR 0063 stages 2 and 3a).
//   --monte      with --fundacion: the mountain that comes back on (ADR 0075), as the text game.
//   --llegadas   with --fundacion --conflictos: the people from outside on (ADR 0091), as the text game.
//   --bodas      with --fundacion --conflictos: the weddings with the neighbours of records on (ADR 0094).
//   --despensa   with --fundacion: the larder in sight on (ADR 0076, read-only), as the text game,
//                and the barter inside the castro (E3, economia.md §17; --sin-e3 leaves it off).
//   --texto      with --fundacion: what the commands «dia», «semana» and
//                «seguir» of galsim_texto take, report included.
//
// Exit code 1 if the timed part takes longer than the budget, the castro dies
// out or the data cannot be read. Meant for optimized builds (ctest label "lento").
// Over the budget, the whole run is repeated once and only fails if the second
// one is over too (ADR 0056: shared CI runners are noisy; a real regression is
// slow both times).

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

#ifndef GALSIM_DATA_DIR
#define GALSIM_DATA_DIR "data"
#endif

namespace {

using Clock = std::chrono::steady_clock;

double seconds_since(Clock::time_point t0) {
    return std::chrono::duration<double>(Clock::now() - t0).count();
}

// Wall time of each system (and of the orders) over the days stepped.
class Profile final : public galsim::SystemObserver {
public:
    explicit Profile(std::size_t systems) : total_(systems + 1, 0.0) {}
    void before(std::size_t) override { start_ = Clock::now(); }
    void after(std::size_t index) override {
        if (index < total_.size()) total_[index] += seconds_since(start_);
    }
    const std::vector<double>& total() const noexcept { return total_; }

private:
    std::vector<double> total_;
    Clock::time_point start_{};
};

// Steps `days` one at a time (the text game steps day by day too) and sums the
// living people of each day, for the cost per person-day.
double step_counting(galsim::World& world, long long days, double& person_days) {
    const auto t0 = Clock::now();
    for (long long d = 0; d < days; ++d) {
        world.step_days(1);
        person_days += static_cast<double>(world.people().living().size());
    }
    return seconds_since(t0);
}

void print_profile(const galsim::World& world, const Profile& profile, long long days, double person_days,
                   double seconds) {
    std::printf("\nPerfil por sistema (%lld días, %.0f personas-día de media %.0f vivas):\n", days, person_days,
                person_days / static_cast<double>(days));
    std::printf("  %-12s %10s %12s %16s %7s\n", "sistema", "total ms", "µs por día", "ns persona-día", "parte");
    double measured = 0.0;
    for (const double t : profile.total()) measured += t;
    for (std::size_t i = 0; i < profile.total().size(); ++i) {
        const double t = profile.total()[i];
        const std::string name(world.system_name(i));
        std::printf("  %-12s %10.2f %12.2f %16.1f %6.1f%%\n", name.c_str(), t * 1e3,
                    t * 1e6 / static_cast<double>(days), t * 1e9 / person_days,
                    measured > 0.0 ? 100.0 * t / measured : 0.0);
    }
    std::printf("  %-12s %10.2f %12.2f %16.1f\n", "total", seconds * 1e3, seconds * 1e6 / static_cast<double>(days),
                seconds * 1e9 / person_days);
}

struct CommandTimes {
    std::string command;
    std::vector<double> ms;
};

void print_command(const CommandTimes& c) {
    if (c.ms.empty()) return;
    double sum = 0.0;
    for (const double t : c.ms) sum += t;
    const auto [lo, hi] = std::minmax_element(c.ms.begin(), c.ms.end());
    std::printf("  %-8s %3zu veces: media %8.3f ms, mínimo %8.3f ms, máximo %8.3f ms\n", c.command.c_str(),
                c.ms.size(), sum / static_cast<double>(c.ms.size()), *lo, *hi);
}

// Exit code of a run whose only failure is the time (repeated once, ADR 0056).
constexpr int kOverBudget = 3;

int run(int argc, char** argv) {
    long long castro = 15000;
    long long years = -1;  // default: 100 for the castro, 1 for the founding
    long long seed = 42;
    long long mother = 70;
    long long group = 28;
    double budget_s = 20.0;
    bool founding = false;
    bool systems = false;
    bool profile = false;
    bool text = false;
    bool no_construction = false;
    bool no_needs = false;
    bool life = false;
    bool zones = false;
    bool no_zones = false;
    bool command = false;
    bool conflicts = false;
    bool mountain = false;
    bool arrivals = false;
    bool weddings = false;  // --bodas (ADR 0094)
    bool larder = false;
    bool no_trade = false;
    bool no_outside = false;  // E4a (ADR 0092): --sin-e4
    std::string data_dir = GALSIM_DATA_DIR;
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--fundacion") == 0) {
            founding = true;
            continue;
        }
        if (std::strcmp(arg, "--sistemas") == 0) {
            systems = true;
            continue;
        }
        if (std::strcmp(arg, "--perfil") == 0) {
            profile = true;
            continue;
        }
        if (std::strcmp(arg, "--texto") == 0) {
            text = true;
            continue;
        }
        if (std::strcmp(arg, "--sin-obras") == 0) {
            no_construction = true;
            continue;
        }
        if (std::strcmp(arg, "--sin-necesidades") == 0) {
            no_needs = true;
            continue;
        }
        if (std::strcmp(arg, "--vida") == 0) {
            life = true;  // Una vida (ADR 0053): the first adult of the castro led, with her approaches
            continue;
        }
        if (std::strcmp(arg, "--zonas") == 0) {
            zones = true;
            continue;
        }
        if (std::strcmp(arg, "--sin-zonas") == 0) {
            no_zones = true;
            continue;
        }
        if (std::strcmp(arg, "--mando") == 0) {
            command = true;
            continue;
        }
        if (std::strcmp(arg, "--conflictos") == 0) {
            conflicts = true;
            continue;
        }
        if (std::strcmp(arg, "--monte") == 0) {
            mountain = true;
            continue;
        }
        if (std::strcmp(arg, "--bodas") == 0) {
            weddings = true;  // the weddings with the neighbours of records (ADR 0094)
            continue;
        }
        if (std::strcmp(arg, "--llegadas") == 0) {
            arrivals = true;  // the people from outside (ADR 0091), with the neighbours
            continue;
        }
        if (std::strcmp(arg, "--despensa") == 0) {
            larder = true;  // the larder in sight (ADR 0076), read-only
            continue;
        }
        if (std::strcmp(arg, "--sin-e4") == 0) {
            no_outside = true;  // E4a: what the castro gives out off with --despensa
            continue;
        }
        if (std::strcmp(arg, "--sin-e3") == 0) {
            no_trade = true;  // E3: the barter off with --despensa
            continue;
        }
        if (i + 1 >= argc) {
            std::fprintf(stderr, "Falta el valor de %s\n", arg);
            return 2;
        }
        const char* value = argv[++i];
        if (std::strcmp(arg, "--datos") == 0) {
            data_dir = value;
        } else if (std::strcmp(arg, "--tope-s") == 0) {
            budget_s = std::strtod(value, nullptr);
        } else if (std::strcmp(arg, "--castro") == 0) {
            castro = std::strtoll(value, nullptr, 10);
        } else if (std::strcmp(arg, "--years") == 0) {
            years = std::strtoll(value, nullptr, 10);
        } else if (std::strcmp(arg, "--seed") == 0) {
            seed = std::strtoll(value, nullptr, 10);
        } else if (std::strcmp(arg, "--alto") == 0) {
            mother = std::strtoll(value, nullptr, 10);
        } else if (std::strcmp(arg, "--grupo") == 0) {
            group = std::strtoll(value, nullptr, 10);
        } else {
            std::fprintf(stderr,
                         "Uso: galsim_bench [--castro N | --fundacion [--alto N] [--grupo N] [--texto] [--sin-obras] [--sin-necesidades] [--vida] [--zonas] [--mando] [--conflictos [--llegadas] [--bodas]] [--monte] [--despensa [--sin-e3] [--sin-e4]]] [--sistemas]\n"
                         "                  [--perfil] [--years N] [--seed N] [--tope-s S] [--datos dir]\n");
            return 2;
        }
    }
    if (years < 0) years = founding ? 1 : 100;
    if (castro <= 0 || castro > 100000 || years <= 0 || years > 1000 || seed < 0 || !(budget_s > 0.0) ||
        group <= 0 || mother <= group || mother > 100000 || (text && !founding) || (systems && founding)) {
        std::fprintf(stderr, "Argumentos fuera de rango o que no se combinan\n");
        return 2;
    }
    const long long days = years * galsim::kDaysPerYear;

    if (text) {
        // The commands of the text game, as the player types them, report included.
        galsim::text::GameOptions options;
        options.seed = static_cast<std::uint64_t>(seed);
        options.data_dir = data_dir;
        options.founding.mother_size = static_cast<std::uint32_t>(mother);
        options.founding.group_size = static_cast<std::uint32_t>(group);
        std::string error;
        const auto t0 = Clock::now();
        std::unique_ptr<galsim::text::TextGame> game = galsim::text::TextGame::create(options, error);
        if (game == nullptr) {
            std::fprintf(stderr, "No se puede preparar la fundación: %s\n", error.c_str());
            return 1;
        }
        const double setup_s = seconds_since(t0);
        std::ostringstream sink;
        std::vector<CommandTimes> commands = {{"dia", {}}, {"semana", {}}, {"seguir", {}}};
        const auto run = [&](CommandTimes& c) {
            sink.str(std::string());
            const auto c0 = Clock::now();
            game->execute(c.command, sink);
            c.ms.push_back(seconds_since(c0) * 1e3);
        };
        const auto p0 = Clock::now();
        // A year of play: a fortnight day by day, then weeks, then stations.
        while (game->day() < days) {
            if (game->day() < 14) run(commands[0]);
            else if (game->day() < 120) run(commands[1]);
            else run(commands[2]);
        }
        const double play_s = seconds_since(p0);
        // The person mode (V10 of the needs contract, ADR 0050): a view of a slot
        // is the copy of the day loaded and lived again, <= 2 ms.
        std::vector<double> views;
        {
            galsim::SettlementId landin = galsim::kNoSettlement;
            for (const galsim::Settlement& s : game->world().settlements().all()) {
                if (s.name == "Castrolandín") landin = s.id;
            }
            galsim::PersonId led = galsim::kNobody;
            for (const galsim::PersonId id : game->world().people().living()) {
                const galsim::Person& p = game->world().people().all()[id - 1];
                if (led == galsim::kNobody && p.home == landin &&
                    galsim::People::age_years(p, game->world().days_elapsed()) >= 16) {
                    led = id;
                }
            }
            if (led != galsim::kNobody) {
                game->execute("llevar " + std::to_string(led), sink);
                for (int d = 0; d < 30 && game->led() != galsim::kNobody; ++d) {
                    for (const char* c : {"seguir", "hacer descansar", "seguir", "hacer descansar", "seguir", "dormir"}) {
                        sink.str(std::string());
                        game->execute(c, sink);
                        if (std::string_view(c) == "hacer descansar") views.push_back(game->last_view_seconds() * 1e3);
                    }
                }
                game->execute("soltar", sink);
            }
        }
        // The larder (ADR 0076, E-M9): the table <= 2 ms, the house's card <= 1 ms.
        std::vector<double> table_ms;
        std::vector<double> card_ms;
        {
            std::string someone;
            for (const galsim::PersonId id : game->world().people().living()) {
                if (game->world().settlements().all().size() > 1 &&
                    game->world().settlements().all()[1].id == game->world().people().all()[id - 1].home) {
                    someone = std::to_string(id);
                    break;
                }
            }
            for (int k = 0; k < 15; ++k) {
                sink.str(std::string());
                auto c0 = Clock::now();
                game->execute("despensa", sink);
                table_ms.push_back(seconds_since(c0) * 1e3);
                sink.str(std::string());
                c0 = Clock::now();
                game->execute("despensa " + someone, sink);
                card_ms.push_back(seconds_since(c0) * 1e3);
            }
            std::sort(table_ms.begin(), table_ms.end());
            std::sort(card_ms.begin(), card_ms.end());
        }
        std::printf("Partida de texto: semilla %lld, %lld → %lld personas, %lld días jugados\n", seed, mother, group,
                    static_cast<long long>(game->day()));
        if (!views.empty()) {
            std::sort(views.begin(), views.end());
            std::printf("Modo persona: vista de una franja (copia del día) mediana %.2f ms, peor %.2f ms en %zu vistas (tope 2 ms)\n",
                        views[views.size() / 2], views.back(), views.size());
        }
        std::printf("Despensa: la tabla, mediana %.3f ms (tope 2 ms); la ficha de una casa, mediana %.3f ms (tope 1 ms)\n",
                    table_ms[table_ms.size() / 2], card_ms[card_ms.size() / 2]);
        std::printf("Fundación (historia incluida): %.3f s\n", setup_s);
        for (const CommandTimes& c : commands) print_command(c);
        std::printf("Tiempo real jugando: %.3f s (tope %.2f s)\n", play_s, budget_s);
        if (play_s > budget_s) {
            std::fprintf(stderr, "FALLO: %.2f s supera el tope de %.2f s\n", play_s, budget_s);
            return kOverBudget;
        }
        if (table_ms[table_ms.size() / 2] > 2.0 || card_ms[card_ms.size() / 2] > 1.0) {
            std::fprintf(stderr, "FALLO: la despensa tarda más que su tope (2 ms la tabla, 1 ms la ficha)\n");
            return kOverBudget;
        }
        if (!views.empty() && views[views.size() / 2] > 2.0) {
            std::fprintf(stderr, "FALLO: la vista de una franja tarda %.2f ms (tope 2 ms)\n", views[views.size() / 2]);
            return kOverBudget;
        }
        std::printf("OK\n");
        return 0;
    }

    std::optional<galsim::World> world;
    const auto t0 = Clock::now();
    if (founding) {
        galsim::FoundingOptions options;
        options.mother_size = static_cast<std::uint32_t>(mother);
        options.group_size = static_cast<std::uint32_t>(group);
        options.construction = !no_construction;
        options.needs = !no_needs;
        options.mode = life ? galsim::play_mode::kLife : galsim::play_mode::kCommon;
        options.zones = !no_zones;
        options.prestige = command;
        options.neighbours = conflicts;
        options.conflicts = conflicts;
        options.mountain = mountain;
        options.larder = larder;
        options.trade = larder && !no_trade;  // as the text game (E3)
        options.outside = larder && !no_trade && !no_outside;  // E4a (ADR 0092), as the text game: with --conflictos it can give out
        options.arrivals = arrivals && conflicts;  // ADR 0091
        options.neighbour_weddings = weddings && conflicts;  // ADR 0094
        galsim::FoundingSetup setup = galsim::create_founding(static_cast<std::uint64_t>(seed), galsim::from_bce(300),
                                                              data_dir, options);
        if (!setup) {
            std::fprintf(stderr, "No se puede preparar la fundación: %s\n", setup.error.c_str());
            return 1;
        }
        if (life) {
            for (const galsim::PersonId id : setup.world->people().living()) {
                if (!setup.life->can_lead(*setup.world, id)) continue;
                galsim::OrderRequest lead;
                lead.day = setup.world->days_elapsed() + 1;
                lead.kind = galsim::order_kind::kPersonLead;
                lead.target = id;
                (void)setup.world->submit_order(lead);
                break;
            }
        }
        if (zones) {
            for (const galsim::OrderRequest& r :
                 setup.zones->suggested(*setup.world, setup.founded, setup.world->days_elapsed() + 1)) {
                setup.world->submit_order(r);
            }
        }
        world.emplace(std::move(*setup.world));
    } else {
        galsim::WorldConfig config;
        config.seed = static_cast<std::uint64_t>(seed);
        world.emplace(config);
        galsim::CastroOptions options;
        options.agenda = systems;
        options.food = systems;
        options.skills = systems;
        options.needs = systems;
        const galsim::CastroSetup setup =
            galsim::setup_castro(*world, static_cast<std::size_t>(castro), data_dir, "Castro", options);
        if (!setup) {
            std::fprintf(stderr, "No se pueden leer los datos del castro: %s\n", setup.error.c_str());
            return 1;
        }
    }
    const double setup_s = seconds_since(t0);
    Profile observer(world->system_count());
    if (profile) world->set_observer(&observer);
    double person_days = 0.0;
    const double play_s = step_counting(*world, days, person_days);
    world->set_observer(nullptr);
    // The castro test has always timed its setup too (ADR 0029); the founding
    // times only the play (its history is the same for every game).
    const double seconds = founding ? play_s : setup_s + play_s;

    const std::size_t living = world->people().living().size();
    if (founding) {
        std::printf("Fundación:      %lld → %lld personas, %lld años de partida, semilla %lld\n", mother, group, years,
                    seed);
        std::printf("Historia:       %.3f s (sin medir en el tope)\n", setup_s);
    } else {
        std::printf("Castro:         %lld fundadores, %lld años, semilla %lld%s\n", castro, years, seed,
                    systems ? ", con agenda, comida y habilidades" : "");
    }
    std::printf("Personas:       %zu (vivas: %zu)\n", world->people().size(), living);
    std::printf("Huella estado:  %016llx\n", static_cast<unsigned long long>(world->state_hash()));
    std::printf("Tiempo real:    %.3f s (tope %.2f s)\n", seconds, budget_s);
    std::printf("Por año:        %.2f ms\n", play_s * 1e3 / static_cast<double>(years));
    if (profile) print_profile(*world, observer, days, person_days, play_s);
    if (living == 0) {
        std::fprintf(stderr, "FALLO: el castro se ha extinguido\n");
        return 1;
    }
    if (seconds > budget_s) {
        std::fprintf(stderr, "FALLO: %.2f s supera el tope de %.2f s\n", seconds, budget_s);
        return kOverBudget;
    }
    std::printf("OK\n");
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const int first = run(argc, argv);
    if (first != kOverBudget) return first;
    std::printf("Por encima del tope: repito una vez por si es ruido de la máquina (ADR 0056).\n");
    std::fflush(stdout);
    const int second = run(argc, argv);
    return second == kOverBudget ? 1 : second;
}
