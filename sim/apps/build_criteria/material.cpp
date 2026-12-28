// galsim_build_criteria --material (P1824, P1825; qa-jugable.md n.º 21): does the material the
// text says is missing hold the work back? The founding of galsim_texto (everything on), without a
// player, played up to the first day a hut finds the pile short («va despacio · falta barro»);
// from there three runs of the same seed, which are the same world to that day:
//   control    nothing more;
//   OB1        the loads that work still wants beyond the pile, put in the pile that day (what the
//              text says is missing, given for free): the hut gets a roof (habitable) earlier;
//   OB2        218 loads in the pile (what seven errands brought in n.º 21): every hut, together,
//              gets a roof earlier than in the control.
// OB1 ≥ 80 % of the seeds earlier, OB2 the sum of the days to a roof lower. Shown too: how often a
// work stalls (no advance) for the material, against for the people. Read only on the control.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/construction.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::material {

namespace {

using namespace galsim::build_code;

FoundingSetup found(std::uint64_t seed, const std::string& data_dir) {
    text::GameOptions options;
    FoundingOptions fo = options.founding;
    fo.neighbours = true;  // as galsim_texto
    return create_founding(seed, options.start_year, data_dir, fo);
}

struct Probe {
    bool ok = false;
    std::int64_t day = -1;  // the first day with a hut short of the pile (-1: none in the horizon)
    WorkId work = kNoWork;
    Fixed loads;  // what it wants beyond the pile that day
};

// The days (from the start) each hut of the castro gets its roof, up to `last`; -1 not yet.
std::map<WorkId, std::int64_t> roofs(FoundingSetup& s, std::int64_t until, std::int64_t last, Fixed add, Probe* probe) {
    World& world = *s.world;
    const ConstructionSystem& c = *s.construction;
    std::map<WorkId, std::int64_t> out;
    for (std::int64_t d = 1; d <= last; ++d) {
        world.step_days(1);
        if (probe != nullptr && probe->day < 0) {
            for (const ConstructionSystem::PileShort& ps : c.pile_short()) {
                const ConstructionSystem::Work* w = c.find(ps.work);
                if (w == nullptr || w->settlement != s.founded || c.data().works[w->type].cls != kHouse ||
                    w->status != kBuilding) {
                    continue;
                }
                probe->day = d;
                probe->work = ps.work;
                probe->loads = c.loads_beyond_pile(*w);
                break;
            }
        }
        if (d == until && add > Fixed::zero()) {
            s.zones->add_pile_for_test(s.founded, add);
        }
        for (const ConstructionSystem::Work& w : c.works()) {
            if (w.settlement != s.founded || c.data().works[w.type].cls != kHouse) continue;
            const auto it = out.emplace(w.id, -1).first;
            if (it->second < 0 && w.status != kBuilding && w.status != kClosed) it->second = d;
        }
    }
    return out;
}

}  // namespace

int run(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 30;
    int days = 365;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--material") continue;
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--dias" && i + 1 < argc) {
            days = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr, "uso: galsim_build_criteria --material [--semillas N] [--dias N] [--comprobar]\n");
            return 2;
        }
    }
    int cases = 0, ob1_earlier = 0, ob1_same = 0, ob2_earlier = 0, ob2_n = 0;
    long long ob1_gain = 0, ob2_gain = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        Probe probe;
        FoundingSetup a = found(static_cast<std::uint64_t>(seed), data_dir);
        if (!a || a.construction == nullptr || a.zones == nullptr) {
            std::fprintf(stderr, "semilla %d: no se pudo crear la partida\n", seed);
            return 2;
        }
        const std::map<WorkId, std::int64_t> control = roofs(a, -1, days, Fixed::zero(), &probe);
        if (probe.day < 0) continue;
        ++cases;
        FoundingSetup b = found(static_cast<std::uint64_t>(seed), data_dir);
        const std::map<WorkId, std::int64_t> given = roofs(b, probe.day, days, probe.loads, nullptr);
        FoundingSetup c = found(static_cast<std::uint64_t>(seed), data_dir);
        const std::map<WorkId, std::int64_t> brought = roofs(c, probe.day, days, Fixed::from_int(218), nullptr);
        const auto day_of = [&](const std::map<WorkId, std::int64_t>& m, WorkId w) {
            const auto it = m.find(w);
            return it == m.end() || it->second < 0 ? days + 1 : it->second;
        };
        const std::int64_t gain = day_of(control, probe.work) - day_of(given, probe.work);
        ob1_gain += gain;
        if (gain > 0) ++ob1_earlier;
        if (gain == 0) ++ob1_same;
        long long sum_control = 0, sum_brought = 0;
        for (const auto& [w, d] : control) {
            sum_control += day_of(control, w);
            sum_brought += day_of(brought, w);
        }
        ++ob2_n;
        ob2_gain += sum_control - sum_brought;
        if (sum_brought < sum_control) ++ob2_earlier;
        std::printf("semilla %2d: día %3lld, obra %u, faltan %lld cargas · bajo techo el día %lld (control) y %lld (con lo que "
                    "falta) · todas las cabañas: %lld días menos con 218 cargas\n",
                    seed, static_cast<long long>(probe.day), probe.work, static_cast<long long>(probe.loads.round_int()),
                    static_cast<long long>(day_of(control, probe.work)), static_cast<long long>(day_of(given, probe.work)),
                    sum_control - sum_brought);
    }
    if (cases == 0) {
        std::printf("Ninguna cabaña con el montón corto en %d días de %d semillas: el material no frena.\n", days, seeds);
        return 0;
    }
    const double ob1 = 100.0 * ob1_earlier / cases;
    const bool ob1_ok = ob1 >= 80.0;
    const bool ob2_ok = ob2_gain > 0;
    std::printf("\nOB1  dar a la obra lo que dice que falta la pone bajo techo antes, ≥ 80 %%: %.0f %% (%d de %d; igual en %d; "
                "%.1f días antes de media)  %s\n",
                ob1, ob1_earlier, cases, ob1_same, static_cast<double>(ob1_gain) / cases, ob1_ok ? "cumple" : "NO CUMPLE");
    std::printf("OB2  con 218 cargas en el montón, las cabañas, juntas, bajo techo antes: %.1f días menos por partida (antes en "
                "%d de %d)  %s\n",
                static_cast<double>(ob2_gain) / ob2_n, ob2_earlier, ob2_n, ob2_ok ? "cumple" : "NO CUMPLE");
    return check && !(ob1_ok && ob2_ok) ? 1 : 0;
}

}  // namespace galsim::material
