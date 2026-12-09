// Headless runner for the simulation core.
//
//   galsim --seed 42 --start-bce 500 --years 50
//
// Output is in Spanish because it is read by the creative director.

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "galsim/calendar.hpp"
#include "galsim/world.hpp"

namespace {

void print_usage() {
    std::puts(
        "Uso: galsim [opciones]\n"
        "  --seed N         semilla de la partida (por defecto 1)\n"
        "  --start-bce N    año de inicio antes de Cristo (por defecto 500)\n"
        "  --start-year N   año de inicio en numeración astronómica (0 = 1 a. C.)\n"
        "  --years N        años que se simulan (por defecto 10)\n"
        "  --days N         días que se simulan (sustituye a --years)\n"
        "  --help           muestra esta ayuda");
}

bool parse_i64(const char* text, std::int64_t& out) {
    char* end = nullptr;
    const long long value = std::strtoll(text, &end, 10);
    if (end == text || *end != '\0') {
        return false;
    }
    out = value;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    galsim::WorldConfig config;
    std::int64_t days = 10LL * galsim::kDaysPerYear;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        const bool has_value = i + 1 < argc;
        std::int64_t value = 0;
        if (std::strcmp(arg, "--help") == 0) {
            print_usage();
            return 0;
        }
        if (!has_value || !parse_i64(argv[i + 1], value)) {
            std::fprintf(stderr, "Opción no válida o sin valor: %s\n", arg);
            print_usage();
            return 2;
        }
        ++i;
        if (std::strcmp(arg, "--seed") == 0) {
            config.seed = static_cast<std::uint64_t>(value);
        } else if (std::strcmp(arg, "--start-bce") == 0) {
            config.start_year = galsim::from_bce(static_cast<std::int32_t>(value));
        } else if (std::strcmp(arg, "--start-year") == 0) {
            config.start_year = static_cast<std::int32_t>(value);
        } else if (std::strcmp(arg, "--years") == 0) {
            days = value * galsim::kDaysPerYear;
        } else if (std::strcmp(arg, "--days") == 0) {
            days = value;
        } else {
            std::fprintf(stderr, "Opción desconocida: %s\n", arg);
            print_usage();
            return 2;
        }
    }

    galsim::World world(config);
    const std::string start = galsim::format_date_es(world.date());

    const auto t0 = std::chrono::steady_clock::now();
    world.step_days(days);
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    const galsim::Date end = world.date();
    std::printf("Semilla:        %llu\n", static_cast<unsigned long long>(config.seed));
    std::printf("Inicio:         %s\n", start.c_str());
    std::printf("Final:          %s (%s)\n", galsim::format_date_es(end).c_str(),
                galsim::season_name_es(galsim::season_of(end.day_of_year)));
    std::printf("Días simulados: %lld\n", static_cast<long long>(world.days_elapsed()));
    std::printf("Tiempo real:    %.2f ms\n", ms);
    std::printf("Huella estado:  %016llx\n", static_cast<unsigned long long>(world.state_hash()));
    std::printf("Sucesos:        %zu\n", world.events().size());
    std::printf("Personas:       %zu (vivas: %zu)\n", world.people().size(), world.people().living().size());
    return 0;
}
