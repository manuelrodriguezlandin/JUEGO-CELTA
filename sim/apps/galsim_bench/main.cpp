// Performance test of the core (ADR 0029): a castro of 15 000 founders lived for
// 100 years with the real data, timed with a wall clock and compared with a
// generous budget. It guards against the population costs growing with the
// square of the population again (the baseline before ADR 0029 was 42.5 s).
// Doubles are only for the report: the simulation itself is untouched.
//
//   galsim_bench [--castro 15000] [--years 100] [--seed 42] [--tope-s 20] [--datos data]
//
// Exit code 1 if the run takes longer than the budget, the castro dies out or
// the data cannot be read. Meant for optimized builds (ctest label "lento").

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "galsim/calendar.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

#ifndef GALSIM_DATA_DIR
#define GALSIM_DATA_DIR "data"
#endif

int main(int argc, char** argv) {
    long long castro = 15000;
    long long years = 100;
    long long seed = 42;
    double budget_s = 20.0;
    std::string data_dir = GALSIM_DATA_DIR;
    for (int i = 1; i + 1 < argc; i += 2) {
        const char* arg = argv[i];
        const char* value = argv[i + 1];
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
        } else {
            std::fprintf(stderr, "Uso: galsim_bench [--castro N] [--years N] [--seed N] [--tope-s S] [--datos dir]\n");
            return 2;
        }
    }
    if (castro <= 0 || castro > 100000 || years <= 0 || years > 1000 || seed < 0 || !(budget_s > 0.0)) {
        std::fprintf(stderr, "Argumentos fuera de rango\n");
        return 2;
    }

    galsim::WorldConfig config;
    config.seed = static_cast<std::uint64_t>(seed);
    galsim::World world(config);
    const auto t0 = std::chrono::steady_clock::now();
    const galsim::CastroSetup setup = galsim::setup_castro(world, static_cast<std::size_t>(castro), data_dir);
    if (!setup) {
        std::fprintf(stderr, "No se pueden leer los datos del castro: %s\n", setup.error.c_str());
        return 1;
    }
    world.step_days(years * galsim::kDaysPerYear);
    const auto t1 = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(t1 - t0).count();

    const std::size_t living = world.people().living().size();
    std::printf("Castro:         %lld fundadores, %lld años, semilla %lld\n", castro, years, seed);
    std::printf("Personas:       %zu (vivas: %zu)\n", world.people().size(), living);
    std::printf("Huella estado:  %016llx\n", static_cast<unsigned long long>(world.state_hash()));
    std::printf("Tiempo real:    %.2f s (tope %.2f s)\n", seconds, budget_s);
    if (living == 0) {
        std::fprintf(stderr, "FALLO: el castro se ha extinguido\n");
        return 1;
    }
    if (seconds > budget_s) {
        std::fprintf(stderr, "FALLO: %.2f s supera el tope de %.2f s\n", seconds, budget_s);
        return 1;
    }
    std::printf("OK\n");
    return 0;
}
