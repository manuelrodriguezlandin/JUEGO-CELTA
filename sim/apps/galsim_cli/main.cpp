// Headless runner for the simulation core.
//
//   galsim --seed 42 --start-bce 500 --years 50
//   galsim --seed 42 --start-bce 300 --years 100 --castro 150 --exportar sim.json
//
// Output is in Spanish because it is read by the creative director. The JSON
// export feeds the readable reports (tools/informe_simulacion.py).

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>

#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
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
        "  --castro N       puebla un castro de N personas con la demografía de fondo\n"
        "  --datos DIR      carpeta de datos (por defecto, data/ del repositorio)\n"
        "  --exportar RUTA  guarda personas y sucesos en JSON para los informes\n"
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

// Writes everyone who has lived and the event log as compact JSON arrays.
bool export_json(const std::string& path, const galsim::World& world, const galsim::WorldConfig& config,
                 const galsim::DemographySystem* demography) {
    std::string text;
    text += "{\"formato\":1,\"semilla\":" + std::to_string(config.seed) +
            ",\"anio_inicio\":" + std::to_string(config.start_year) +
            ",\"dias\":" + std::to_string(world.days_elapsed()) +
            ",\"dias_por_anio\":" + std::to_string(galsim::kDaysPerYear) + ",\n";
    text += "\"personas_campos\":[\"id\",\"sexo\",\"nacimiento\",\"muerte\",\"madre\",\"padre\",\"pareja\"],\n";
    text += "\"personas\":[";
    bool first = true;
    for (const galsim::Person& p : world.people().all()) {
        const galsim::PersonId partner = demography != nullptr ? demography->partner_of(p.id) : galsim::kNobody;
        text += first ? "\n[" : ",\n[";
        text += std::to_string(p.id) + "," + std::to_string(static_cast<unsigned>(p.sex)) + "," +
                std::to_string(p.birth_day) + "," + (p.is_dead() ? std::to_string(p.death_day) : "null") + "," +
                std::to_string(p.mother) + "," + std::to_string(p.father) + "," + std::to_string(partner) + "]";
        first = false;
    }
    text += "],\n\"sucesos_campos\":[\"dia\",\"tipo\",\"sujeto\",\"objeto\",\"valor\"],\n\"sucesos\":[";
    first = true;
    for (const galsim::Event& e : world.events().events()) {
        text += first ? "\n[" : ",\n[";
        text += std::to_string(e.day) + "," + std::to_string(e.kind) + "," + std::to_string(e.subject) + "," +
                std::to_string(e.object) + "," + std::to_string(e.value) + "]";
        first = false;
    }
    text += "]}\n";
    std::ofstream out(path, std::ios::binary);
    out << text;
    return static_cast<bool>(out.flush());
}

}  // namespace

int main(int argc, char** argv) {
    galsim::WorldConfig config;
    std::int64_t days = 10LL * galsim::kDaysPerYear;
    std::int64_t castro = 0;
    std::string data_dir = GALSIM_DATA_DIR;
    std::string export_path;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        const bool has_value = i + 1 < argc;
        std::int64_t value = 0;
        if (std::strcmp(arg, "--help") == 0) {
            print_usage();
            return 0;
        }
        if (has_value && std::strcmp(arg, "--datos") == 0) {
            data_dir = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--exportar") == 0) {
            export_path = argv[++i];
            continue;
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
        } else if (std::strcmp(arg, "--castro") == 0 && value >= 0 && value <= 100000) {
            castro = value;
        } else {
            std::fprintf(stderr, "Opción desconocida: %s\n", arg);
            print_usage();
            return 2;
        }
    }

    galsim::World world(config);
    galsim::DemographySystem* demography = nullptr;
    if (castro > 0) {
        const galsim::DemographyLoadResult params = galsim::load_demography(data_dir + "/demografia.json");
        if (!params) {
            std::fprintf(stderr, "No se pueden leer los datos de demografía: %s\n", params.error.c_str());
            return 1;
        }
        demography = static_cast<galsim::DemographySystem*>(
            world.add_system(std::make_unique<galsim::DemographySystem>(*params.params)));
        demography->add_population(world, static_cast<std::size_t>(castro));
    }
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
    if (!export_path.empty()) {
        if (!export_json(export_path, world, config, demography)) {
            std::fprintf(stderr, "No se puede escribir %s\n", export_path.c_str());
            return 1;
        }
        std::printf("Exportado:      %s\n", export_path.c_str());
    }
    return 0;
}
