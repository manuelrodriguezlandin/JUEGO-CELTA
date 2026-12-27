// Headless runner for the simulation core.
//
//   galsim --seed 42 --start-bce 500 --years 50
//   galsim --seed 42 --start-bce 300 --years 100 --castro 150 --exportar sim.json
//   galsim --seed 42 --start-bce 300 --years 50 --alto 70 --grupo 28 --exportar sim.json
//   galsim --seed 42 --start-bce 300 --years 1 --alto 70 --grupo 28 --ordenes ordenes.json
//   galsim --seed 42 --start-bce 300 --days 120 --alto 70 --grupo 28 --agenda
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
#include <optional>
#include <string>
#include <string_view>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/naming.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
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
        "  --alto N         partida de la fundación: Alto do Castro con N personas antes\n"
        "                   de la salida (por defecto 70, provisional)\n"
        "  --grupo N        personas que salen a fundar Castrolandín (por defecto 28)\n"
        "  --historia N     años de Alto do Castro simulados antes del inicio (por defecto 30)\n"
        "  --datos DIR      carpeta de datos (por defecto, data/ del repositorio)\n"
        "  --exportar RUTA  guarda personas y sucesos en JSON para los informes\n"
        "  --ordenes RUTA   órdenes del jugador (JSON; \"dia\" 1 = el día siguiente al inicio)\n"
        "  --agenda         activa la agenda diaria (y, en la fundación, las habilidades) y muestra la del último día\n"
        "                   (qué hace y dónde cada persona en la mañana, la tarde y la velada)\n"
        "  --vecinos        con --agenda, enciende los vecinos y su persecución, como galsim_texto (ADR 0063 §16.2.4)\n"
        "  --sin-trueque    con --agenda, apaga el trueque entre las casas (E3), como galsim_texto --sin-trueque\n"
        "  --sin-llegadas   con --agenda --vecinos, apaga la gente de fuera (ADR 0091), como galsim_texto --sin-llegadas\n"
        "  --sin-bodas      con --agenda --vecinos, sin bodas con los vecinos de registro (ADR 0094), como galsim_texto --sin-bodas\n"
        "  --sin-e4         con --agenda, el castro no da nada fuera (E4a, ADR 0092), como galsim_texto --sin-e4\n"
        "  --sin-colocar    cada cabaña al primer sitio libre y sin que el sitio cuente, como galsim_texto --sin-colocar\n"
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

// JSON string literal for `text` (names come from data files: escape them).
std::string json_string(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (byte < 0x20) {
            char escaped[8];
            std::snprintf(escaped, sizeof escaped, "\\u%04x", byte);
            out += escaped;
        } else {
            out += c;  // UTF-8 passes through unchanged.
        }
    }
    return out + "\"";
}

// Writes everyone who has lived and the event log as compact JSON arrays.
bool export_json(const std::string& path, const galsim::World& world, const galsim::DemographySystem* demography,
                 const galsim::NamingSystem* naming, std::int64_t start_day) {
    const galsim::WorldConfig& config = world.config();
    std::string text;
    text += "{\"formato\":1,\"semilla\":" + std::to_string(config.seed) +
            ",\"anio_inicio\":" + std::to_string(config.start_year) +
            ",\"dia_inicio_partida\":" + std::to_string(start_day) +
            ",\"dias\":" + std::to_string(world.days_elapsed()) +
            ",\"dias_por_anio\":" + std::to_string(galsim::kDaysPerYear) + ",\n";
    text += "\"asentamientos_campos\":[\"id\",\"nombre\",\"fundacion\",\"origen\"],\n\"asentamientos\":[";
    bool first_settlement = true;
    for (const galsim::Settlement& s : world.settlements().all()) {
        text += first_settlement ? "\n[" : ",\n[";
        text += std::to_string(s.id) + "," + json_string(s.name) + "," + std::to_string(s.founded_day) + "," +
                std::to_string(s.parent) + "]";
        first_settlement = false;
    }
    text += "],\n";
    text += "\"personas_campos\":[\"id\",\"sexo\",\"nacimiento\",\"muerte\",\"madre\",\"padre\",\"pareja\",\"nombre\","
            "\"asentamiento\"],\n";
    text += "\"personas\":[";
    bool first = true;
    for (const galsim::Person& p : world.people().all()) {
        const galsim::PersonId partner = demography != nullptr ? demography->partner_of(p.id) : galsim::kNobody;
        const galsim::PersonalName* name = naming != nullptr ? naming->name_of(p.id) : nullptr;
        text += first ? "\n[" : ",\n[";
        text += std::to_string(p.id) + "," + std::to_string(static_cast<unsigned>(p.sex)) + "," +
                std::to_string(p.birth_day) + "," + (p.is_dead() ? std::to_string(p.death_day) : "null") + "," +
                std::to_string(p.mother) + "," + std::to_string(p.father) + "," + std::to_string(partner) + "," +
                (name != nullptr ? json_string(name->name) : "null") + "," + std::to_string(p.home) + "]";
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

// Today's agenda of every living person, settlement by settlement.
void print_agenda(const galsim::World& world, const galsim::AgendaSystem& agenda, const galsim::NamingSystem* naming) {
    const galsim::AgendaData& data = agenda.data();
    const std::int32_t month = galsim::month_of(world.date().day_of_year);
    std::printf("\nAgenda del %s", galsim::format_date_es(world.date()).c_str());
    for (std::size_t s = 0; s < galsim::agenda_code::kSlots; ++s) {
        std::printf("%s %s %d h%s", s == 0 ? " (" : ",", data.slots[s].name.c_str(), agenda.slot_minutes(s, month) / 60,
                    agenda.slot_minutes(s, month) % 60 != 0 ? " y media" : "");
    }
    std::printf("):\n");
    const auto cell = [&](const galsim::SlotPlan& plan) {
        std::string text = data.activities[plan.activity].name + " (" + data.places[plan.place].name + ")";
        if (plan.secondary != galsim::agenda_code::kRest) text += " + " + data.activities[plan.secondary].name;
        return text;
    };
    for (const galsim::Settlement& settlement : world.settlements().all()) {
        bool header = false;
        for (const galsim::PersonId id : world.people().living()) {
            const galsim::Person& p = world.people().all()[id - 1];
            if (p.home != settlement.id || agenda.plan(id, 0) == nullptr) continue;
            if (!header) {
                std::printf("\n  %s\n", settlement.name.c_str());
                header = true;
            }
            const galsim::PersonalName* name = naming != nullptr ? naming->name_of(id) : nullptr;
            const std::string who = (name != nullptr ? name->name : "#" + std::to_string(id)) + ", " +
                                    (p.sex == galsim::Sex::Female ? "mujer" : "hombre") + " de " +
                                    std::to_string(galsim::People::age_years(p, world.days_elapsed()));
            std::printf("    %-26s", who.c_str());
            for (std::size_t s = 0; s < galsim::agenda_code::kSlots; ++s) {
                std::printf("%s%s", s == 0 ? "" : " | ", cell(*agenda.plan(id, s)).c_str());
            }
            std::printf("\n");
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    galsim::WorldConfig config;
    std::int64_t days = 10LL * galsim::kDaysPerYear;
    std::int64_t castro = 0;
    bool founding = false;
    galsim::FoundingOptions founding_options;
    std::string data_dir = GALSIM_DATA_DIR;
    std::string export_path;
    std::string orders_path;
    bool show_agenda = false;
    bool neighbours = false;
    bool trade = true;
    bool outside = true;  // E4a (ADR 0092)
    bool arrivals = true;  // the people from outside (ADR 0091), with --vecinos
    bool weddings = true;  // CF18 (ADR 0094): off with --sin-bodas
    bool sites = true;  // colocar (P1487)

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        const bool has_value = i + 1 < argc;
        std::int64_t value = 0;
        if (std::strcmp(arg, "--help") == 0) {
            print_usage();
            return 0;
        }
        if (std::strcmp(arg, "--agenda") == 0) {
            show_agenda = true;
            continue;
        }
        if (std::strcmp(arg, "--vecinos") == 0) {
            neighbours = true;
            continue;
        }
        if (std::strcmp(arg, "--sin-trueque") == 0) {
            trade = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-e4") == 0) {
            outside = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-llegadas") == 0) {
            arrivals = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-bodas") == 0) {
            weddings = false;
            continue;
        }
        if (std::strcmp(arg, "--sin-colocar") == 0) {
            sites = false;
            continue;
        }
        if (has_value && std::strcmp(arg, "--datos") == 0) {
            data_dir = argv[++i];
            continue;
        }
        if (has_value && std::strcmp(arg, "--modo") == 0) {
            // The way of playing of the founding (ADR 0053): comun (default) or vida.
            const std::string_view mode = argv[++i];
            if (mode != "comun" && mode != "vida") {
                std::fputs("--modo: comun o vida\n", stderr);
                return 2;
            }
            founding_options.mode = mode == "vida" ? galsim::play_mode::kLife : galsim::play_mode::kCommon;
            continue;
        }
        if (has_value && std::strcmp(arg, "--ordenes") == 0) {
            orders_path = argv[++i];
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
        } else if (std::strcmp(arg, "--alto") == 0 && value > 0 && value <= 100000) {
            founding = true;
            founding_options.mother_size = static_cast<std::uint32_t>(value);
        } else if (std::strcmp(arg, "--grupo") == 0 && value > 0 && value <= 100000) {
            founding = true;
            founding_options.group_size = static_cast<std::uint32_t>(value);
        } else if (std::strcmp(arg, "--historia") == 0 && value > 0 && value <= 200) {
            founding = true;
            founding_options.history_years = static_cast<std::int32_t>(value);
        } else {
            std::fprintf(stderr, "Opción desconocida: %s\n", arg);
            print_usage();
            return 2;
        }
    }

    if (founding && castro > 0) {
        std::fprintf(stderr, "--castro no se puede combinar con --alto, --grupo ni --historia\n");
        return 2;
    }
    std::optional<galsim::World> holder;
    galsim::DemographySystem* demography = nullptr;
    galsim::NamingSystem* naming = nullptr;
    galsim::AgendaSystem* agenda = nullptr;
    std::int64_t start_day = 0;
    std::string founding_text;
    if (founding) {
        founding_options.agenda = show_agenda;  // batch runs for reports go faster without it
        founding_options.skills = show_agenda;  // the skills learn from the agenda (ADR 0037)
        founding_options.construction = show_agenda;  // the huts are built from the agenda (ADR 0043)
        founding_options.needs = show_agenda;  // the rest is spent in the agenda's slots (ADR 0047)
        founding_options.prestige = show_agenda;  // the command of El común (ADR 0062), as the text game
        founding_options.conflicts = show_agenda;  // the conflicts inside (ADR 0063 §12.5, P722), as the text game
        founding_options.mountain = show_agenda;  // the mountain that comes back (ADR 0075), as the text game
        founding_options.larder = show_agenda;    // the larder in sight (ADR 0076), read-only, as the text game
        founding_options.trade = show_agenda && trade;  // the barter inside the castro (E3 of the economy), as the text game
        founding_options.outside = show_agenda && outside;  // what the castro gives out (E4a, ADR 0092), as the text game
        founding_options.neighbours = show_agenda && neighbours;  // as galsim_texto without --sin-vecinos (ADR 0063 §16.2.4)
        founding_options.sites = sites;  // colocar (P1487), as galsim_texto without --sin-colocar
        founding_options.arrivals = show_agenda && neighbours && arrivals;  // ADR 0091, as galsim_texto without --sin-llegadas
        founding_options.neighbour_weddings = show_agenda && neighbours && weddings;  // ADR 0094, as galsim_texto without --sin-bodas
        galsim::FoundingSetup setup = galsim::create_founding(config.seed, config.start_year, data_dir, founding_options);
        if (!setup) {
            std::fprintf(stderr, "No se puede preparar la fundación: %s\n", setup.error.c_str());
            return 1;
        }
        holder.emplace(std::move(*setup.world));
        demography = setup.demography;
        naming = setup.naming;
        agenda = setup.agenda;
        start_day = setup.start_day;
        auto living_in = [&](galsim::SettlementId home) {
            std::size_t n = 0;
            for (const galsim::PersonId id : holder->people().living()) n += holder->people().all()[id - 1].home == home;
            return n;
        };
        founding_text = "Fundación:      " + std::to_string(living_in(setup.founded)) + " personas salen de " +
                        founding_options.mother_name + " (quedan " + std::to_string(living_in(setup.mother)) +
                        ") y fundan " + founding_options.new_name + "\n" + "Historia previa: " +
                        std::to_string(founding_options.history_years) + " años, " + std::to_string(setup.attempts) +
                        (setup.attempts == 1 ? " intento" : " intentos") +
                        (setup.sizes_met ? "" : " (ninguno cuadró del todo: se usa el más cercano)") + "\n";
    } else {
        holder.emplace(config);
        if (castro > 0) {
            galsim::CastroOptions castro_options;
            castro_options.agenda = show_agenda;
            const galsim::CastroSetup setup =
                galsim::setup_castro(*holder, static_cast<std::size_t>(castro), data_dir, "Castro", castro_options);
            if (!setup) {
                std::fprintf(stderr, "No se pueden leer los datos del castro: %s\n", setup.error.c_str());
                return 1;
            }
            demography = setup.demography;
            naming = setup.naming;
            agenda = setup.agenda;
        }
    }
    galsim::World& world = *holder;
    const std::string start = galsim::format_date_es(world.date());
    galsim::OrderScript script;
    if (!orders_path.empty()) {
        script = galsim::load_order_script(orders_path);
        if (!script) {
            std::fprintf(stderr, "No se pueden leer las órdenes: %s\n", script.error.c_str());
            return 1;
        }
    }

    // Each order is submitted on its "enviada" day, as the player gave it (ADR 0027).
    const auto t0 = std::chrono::steady_clock::now();
    std::string order_error;
    if (!galsim::play_order_script(world, script, days, order_error)) {
        std::fprintf(stderr, "Orden no válida: %s\n", order_error.c_str());
        return 1;
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    const galsim::Date end = world.date();
    std::printf("Semilla:        %llu", static_cast<unsigned long long>(config.seed));
    if (world.config().seed != config.seed) {
        std::printf(" (historia derivada: %llu)", static_cast<unsigned long long>(world.config().seed));
    }
    std::printf("\n%s", founding_text.c_str());
    std::printf("Inicio:         %s\n", start.c_str());
    std::printf("Final:          %s (%s)\n", galsim::format_date_es(end).c_str(),
                galsim::season_name_es(galsim::season_of(end.day_of_year)));
    std::printf("Días simulados: %lld\n", static_cast<long long>(world.days_elapsed() - start_day));
    std::printf("Tiempo real:    %.2f ms\n", ms);
    std::printf("Huella estado:  %016llx\n", static_cast<unsigned long long>(world.state_hash()));
    std::printf("Sucesos:        %zu\n", world.events().size());
    std::printf("Personas:       %zu (vivas: %zu)\n", world.people().size(), world.people().living().size());
    if (!world.orders().empty()) {
        std::size_t by_status[4] = {0, 0, 0, 0};
        for (const galsim::Order& order : world.orders().all()) ++by_status[static_cast<std::size_t>(order.status)];
        std::printf("Órdenes:        %zu (aplicadas %zu, rechazadas %zu, anuladas %zu, pendientes %zu)\n",
                    world.orders().size(), by_status[1], by_status[2], by_status[3], by_status[0]);
    }
    if (show_agenda) {
        if (agenda == nullptr || !agenda->enabled()) {
            std::fprintf(stderr, "--agenda necesita --castro o la partida de la fundación\n");
            return 2;
        }
        print_agenda(world, *agenda, naming);
    }
    if (!export_path.empty()) {
        if (!export_json(export_path, world, demography, naming, start_day)) {
            std::fprintf(stderr, "No se puede escribir %s\n", export_path.c_str());
            return 1;
        }
        std::printf("Exportado:      %s\n", export_path.c_str());
    }
    return 0;
}
