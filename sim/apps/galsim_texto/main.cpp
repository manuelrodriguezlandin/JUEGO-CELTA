// Text prototype of "Un año en Castrolandín", stages 1 and 2 (ADR 0027, 0028).
//
//   galsim_texto                                  play from the keyboard
//   galsim_texto --guion partida.txt              play the commands of a file
//   galsim_texto --guion -                        play the commands of stdin
//   galsim_texto --repetir ordenes.json --dias N  repeat a game from its orders
//   galsim_texto --cargar castrolandin.partida    go on with a saved game (ADR 0033)
//
// Output is in Spanish because it is read by the creative director.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

#include "galsim/calendar.hpp"
#include "galsim/orders.hpp"
#include "text_game.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

void print_usage() {
    std::cout << "Uso: galsim_texto [opciones]\n"
                 "  --seed N         semilla de la partida (por defecto 42)\n"
                 "  --start-bce N    año de la fundación antes de Cristo (por defecto 300)\n"
                 "  --start-year N   año de la fundación en numeración astronómica (0 = 1 a. C.)\n"
                 "  --alto N         personas de Alto do Castro antes de la salida (por defecto 70)\n"
                 "  --grupo N        personas que salen a fundar Castrolandín (por defecto 28)\n"
                 "  --historia N     años de Alto do Castro simulados antes (por defecto 30)\n"
                 "  --datos DIR      carpeta de datos (por defecto, data/ del repositorio)\n"
                 "  --guion RUTA     lee las órdenes de juego de un archivo (- = de la entrada estándar)\n"
                 "  --grabar RUTA    dónde se graban tus órdenes (por defecto ordenes-partida.json)\n"
                 "  --repetir RUTA   repite una partida con esas órdenes, sin preguntar nada\n"
                 "  --dias N         con --repetir, cuántos días se juegan\n"
                 "  --cargar RUTA    sigue una partida guardada con «guardar» (la semilla y los tamaños\n"
                 "                   salen del archivo; se combina con --guion)\n"
                 "  --modo M         comun (El común: organizas el castro; por defecto) o vida (Una vida:\n"
                 "                   eres una persona del castro y eliges quién al empezar)\n"
                 "  --pruebas        vista de pruebas: sondeo exacto, con todas las razones y las cifras\n"
                 "  --sin-vecinos    apaga los vecinos, sus robos y su persecución (encendidos desde la etapa 4b;\n"
                 "                   para las pruebas que guardan las huellas de antes; con --pruebas, «cuentas» da las cifras)\n"
                 "  --sin-trueque    apaga el trueque entre las casas (E3 de la economía; para las pruebas que\n"
                 "                   guardan las huellas de antes)\n"
                 "  --sin-e4         el castro no da nada fuera: sin la propuesta 115 ni regalos (E4a de la economía,\n"
                 "                   ADR 0092; para las pruebas que guardan las huellas de antes)\n"
                 "  --sin-llegadas   sin gente de fuera que pida sitio (ADR 0091; para las pruebas que guardan\n"
                 "                   las huellas de antes)\n"
                 "  --sin-bodas      sin bodas con los vecinos de registro (ADR 0094; para las pruebas que guardan\n"
                 "                   las historias de antes)\n"
                 "  --sin-colocar    cada cabaña al primer sitio libre y sin que el sitio cuente (P1487; para las\n"
                 "                   pruebas que guardan las historias de antes)\n"
                 "  --sin-tarjetas   el día 0 con el parte entero, sin la tarjeta ni «Lo que toca» (ADR 0099; para\n"
                 "                   las pruebas que guardan las historias de antes)\n"
                 "  --help           muestra esta ayuda\n"
                 "Dentro de la partida, escribe «ayuda».\n";
}

bool parse_i64(const char* text, std::int64_t& out) {
    char* end = nullptr;
    const long long value = std::strtoll(text, &end, 10);
    if (end == text || *end != '\0') return false;
    out = value;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    // The text is UTF-8: make the Windows console show and read it as such.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    galsim::text::GameOptions options;
    // ADR 0063 §16.2.4 (P684, P776): the neighbours, their thefts and the
    // chase are on in the normal text since stage 4b; --sin-vecinos turns them
    // off (GameOptions keeps them off for the library's tests).
    options.founding.neighbours = true;
    options.cards = true;  // ADR 0099: the decision cards (--sin-tarjetas, off)
    options.data_dir = GALSIM_DATA_DIR;
    options.record_path = "ordenes-partida.json";
    std::string script_path;
    std::string replay_path;
    std::string load_path;
    std::int64_t replay_days = -1;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        const bool has_value = i + 1 < argc;
        if (std::strcmp(arg, "--help") == 0) {
            print_usage();
            return 0;
        }
        if (std::strcmp(arg, "--pruebas") == 0) {
            options.details = true;
            continue;
        }
        if (std::strcmp(arg, "--vecinos") == 0) {
            // Kept for the old scripts: they are on by default since stage 4b.
            options.founding.neighbours = true;
            options.founding.conflicts = true;
            continue;
        }
        if (std::strcmp(arg, "--sin-vecinos") == 0) {
            options.founding.neighbours = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-trueque") == 0) {
            options.founding.trade = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-e4") == 0) {
            options.founding.outside = false;  // E4a (ADR 0092)
            continue;
        }
        if (std::strcmp(arg, "--sin-llegadas") == 0) {
            options.founding.arrivals = false;  // the people from outside (ADR 0091)
            continue;
        }
        if (std::strcmp(arg, "--sin-bodas") == 0) {
            options.founding.neighbour_weddings = false;  // the weddings with the neighbours (ADR 0094)
            continue;
        }
        if (std::strcmp(arg, "--sin-tarjetas") == 0) {
            options.cards = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-colocar") == 0) {
            options.founding.sites = false;
            continue;
        }
        if (has_value && std::strcmp(arg, "--datos") == 0) {
            options.data_dir = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--guion") == 0) {
            script_path = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--grabar") == 0) {
            options.record_path = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--cargar") == 0) {
            load_path = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--modo") == 0) {
            // El común (default) or Una vida (ADR 0053).
            const std::string_view mode = argv[++i];
            if (mode != "comun" && mode != "vida") {
                std::cerr << "--modo: comun o vida\n";
                return 2;
            }
            options.founding.mode = mode == "vida" ? galsim::play_mode::kLife : galsim::play_mode::kCommon;
            continue;
        }
        if (has_value && std::strcmp(arg, "--repetir") == 0) {
            replay_path = argv[++i];
            continue;
        }
        std::int64_t value = 0;
        if (!has_value || !parse_i64(argv[i + 1], value)) {
            std::cerr << "Opción no válida o sin valor: " << arg << "\n";
            print_usage();
            return 2;
        }
        ++i;
        if (std::strcmp(arg, "--seed") == 0) {
            options.seed = static_cast<std::uint64_t>(value);
        } else if (std::strcmp(arg, "--start-bce") == 0 && value >= 1 && value <= 1000000) {
            options.start_year = galsim::from_bce(static_cast<std::int32_t>(value));
        } else if (std::strcmp(arg, "--start-year") == 0 && value >= -1000000 && value <= 1000000) {
            options.start_year = static_cast<std::int32_t>(value);
        } else if (std::strcmp(arg, "--alto") == 0 && value > 0 && value <= 100000) {
            options.founding.mother_size = static_cast<std::uint32_t>(value);
        } else if (std::strcmp(arg, "--grupo") == 0 && value > 0 && value <= 100000) {
            options.founding.group_size = static_cast<std::uint32_t>(value);
        } else if (std::strcmp(arg, "--historia") == 0 && value > 0 && value <= 200) {
            options.founding.history_years = static_cast<std::int32_t>(value);
        } else if (std::strcmp(arg, "--dias") == 0 && value >= 0 && value <= 1000 * galsim::kDaysPerYear) {
            replay_days = value;
        } else {
            std::cerr << "Opción desconocida o fuera de rango: " << arg << "\n";
            print_usage();
            return 2;
        }
    }
    if (!replay_path.empty() && (replay_days < 0 || !script_path.empty())) {
        std::cerr << "--repetir necesita --dias y no se combina con --guion\n";
        return 2;
    }
    if (!replay_path.empty() && !load_path.empty()) {
        std::cerr << "--repetir y --cargar no se combinan: --repetir empieza siempre desde la fundación\n";
        return 2;
    }

    galsim::OrderScript replay_script;
    if (!replay_path.empty()) {
        replay_script = galsim::load_order_script(replay_path);
        if (!replay_script) {
            std::cerr << "No se pueden leer las órdenes: " << replay_script.error << "\n";
            return 1;
        }
    }

    std::string error;
    std::unique_ptr<galsim::text::TextGame> game;
    if (!load_path.empty()) {
        game = galsim::text::TextGame::load_file(options, load_path, error);
        if (game == nullptr) {
            std::cerr << "No puedo cargar la partida: " << error << ".\n";
            return 1;
        }
    } else {
        std::cout << "Preparando la fundación (simulando la historia de Alto do Castro)...\n" << std::flush;
        game = galsim::text::TextGame::create(options, error);
        if (game == nullptr) {
            std::cerr << "No se puede preparar la fundación: " << error << "\n";
            return 1;
        }
    }
    if (!replay_path.empty()) {
        if (!game->replay(replay_script, replay_days, std::cout, error)) {
            std::cerr << "Orden no válida: " << error << "\n";
            return 1;
        }
        return 0;
    }

    std::ifstream file;
    const bool from_script = !script_path.empty();
    if (from_script && script_path != "-") {
        file.open(script_path, std::ios::binary);
        if (!file) {
            std::cerr << "No se puede abrir el guion " << script_path << "\n";
            return 1;
        }
    }
    std::istream& in = from_script && script_path != "-" ? static_cast<std::istream&>(file) : std::cin;

    game->intro(std::cout);
    std::string line;
    while (true) {
        if (!from_script) std::cout << "\n> " << std::flush;
        if (!std::getline(in, line)) {
            if (!from_script) std::cout << "\n";
            break;
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (from_script) {
            // The script reads like a game played by hand; its comments go
            // straight through, without a prompt.
            const std::size_t first = line.find_first_not_of(" \t");
            if (first == std::string::npos || line[first] == '#') {
                std::cout << line << "\n";
                continue;
            }
            std::cout << "\n> " << line << "\n";
        }
        if (!game->execute(line, std::cout)) break;
    }
    game->finish(std::cout);
    return 0;
}
