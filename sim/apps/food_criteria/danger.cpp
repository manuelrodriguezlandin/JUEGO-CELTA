// galsim_food_criteria --peligro (P1829; jugable.md §6 point 4, §9): is the danger decided in 0016
// there? Plays the founding of galsim_texto (everything on, the neighbours too) without a player for
// N years and N seeds and reads the castro year by year, from harvest to harvest:
//   PE1  scarce years (food_code::kScarceYear, the joint harvest < umbral_escasez): 10–33 % (Iria,
//        28-12: about 1 in 5, between 1 in 3 and 1 in 10).
//   PE2  bad years (kBadYear, < umbral_anio_malo): 4–10 % (0016 §2: once every 10–25 years).
//   PE3  deaths in a scarce year against a normal one, per person-year: +0 to +15 %.
//   PE4  deaths in a bad year against a normal one: +30 to +150 % (0016 §3).
//   PE5  of the excess of the bad year, ≥ 60 % under 5 or 60 and over (0016 §3, «sobre todo»).
//   PE6  births per person-year lower in the bad year than in the normal one (0016 §3).
//   PE7  growth of years 1–12, all the castros together: ≤ 2 % a year (a young group, 1–2 %).
//   PE8  growth of years 13 to the end: the bible's −0.25 to +0.05 % (crisis-demograficas.md §6);
//        up to +0.35 % (the background without crises) is an AVISO; above, the crises do nothing.
// Shown without judging: hunger deaths, the deaths by cause in each class, the houses with
// kFoodShortage, the runs without a bad year in their first 12 years and two bad years in a row
// (Iria: more children and old people die, fewer births, some house leaves; not the castro sinking).
// A year of the castro runs from the winter harvest (FoodParams::day_harvest_winter) to the next
// one and has the class of the agricultural year of that harvest (P110: what that harvest feeds).
// Read only: it gives no order and touches nothing.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "text_game.hpp"

namespace galsim::danger {

namespace {

using namespace galsim::food_code;

constexpr int kCauses = 6;  // death_cause 0 (none said) to kViolence

// One year of the castro, from a winter harvest to the next.
struct Year {
    std::uint8_t cls = kNormalYear;
    double person_years = 0;
    double person_years_vulnerable = 0;
    std::array<int, kCauses> deaths{};
    int deaths_vulnerable = 0;
    int births = 0;
    int houses_left = 0;  // days with someone leaving after a conflict (a house leaves together)
    bool shortage = false;  // some house with kFoodShortage
    int pop_start = 0;
    int pop_end = 0;
};

struct Run {
    bool ok = false;
    std::vector<Year> years;
    std::vector<int> pop_by_year;  // at the founding and at each anniversary
};

int castro_pop(const World& world, SettlementId castro, std::int64_t day, int vulnerable_child, int vulnerable_old,
               int* vulnerable) {
    int n = 0;
    int v = 0;
    for (const Person& p : world.people().all()) {
        if (p.home != castro || !p.alive_on(day)) continue;
        ++n;
        const std::int64_t age = People::age_years(p, day);
        if (age < vulnerable_child || age >= vulnerable_old) ++v;
    }
    if (vulnerable != nullptr) *vulnerable = v;
    return n;
}

Run play(std::uint64_t seed, int years, const std::string& data_dir) {
    Run r;
    text::GameOptions options;  // the founding of galsim_texto, as it is today
    FoundingOptions fo = options.founding;
    fo.neighbours = true;  // galsim_texto turns them on (main.cpp)
    FoundingSetup setup = create_founding(seed, options.start_year, data_dir, fo);
    if (!setup || setup.food == nullptr) return r;
    World& world = *setup.world;
    const FoodSystem& food = *setup.food;
    const FoodParams& p = food.data().params;
    const SettlementId castro = setup.founded;
    const std::int64_t start = world.days_elapsed();
    const std::int64_t last = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    r.pop_by_year.push_back(castro_pop(world, castro, start, p.hunger_child_age, p.hunger_elder_age, nullptr));
    Year* now = nullptr;
    std::int64_t last_left_day = -1;
    for (std::int64_t day = start + 1; day <= last; ++day) {
        world.step_days(1);
        int vulnerable = 0;
        const int pop = castro_pop(world, castro, day, p.hunger_child_age, p.hunger_elder_age, &vulnerable);
        if (world.date().day_of_year == p.day_harvest_winter) {
            if (now != nullptr) now->pop_end = pop;
            r.years.push_back(Year{});
            now = &r.years.back();
            now->cls = food.weather().year_class;
            now->pop_start = pop;
        }
        if ((day - start) % kDaysPerYear == 0) r.pop_by_year.push_back(pop);
        if (now == nullptr) continue;  // before the first harvest: the year of the founding
        now->person_years += static_cast<double>(pop) / kDaysPerYear;
        now->person_years_vulnerable += static_cast<double>(vulnerable) / kDaysPerYear;
        for (const Event& e : world.events().between(day, day)) {
            if (e.kind == event_kind::kDeath) {
                const Person& dead = world.people().all()[e.subject - 1];
                if (dead.home != castro) continue;
                const std::int64_t cause = e.value >= 0 && e.value < kCauses ? e.value : 0;
                ++now->deaths[static_cast<std::size_t>(cause)];
                const std::int64_t age = People::age_years(dead, day);
                if (age < p.hunger_child_age || age >= p.hunger_elder_age) ++now->deaths_vulnerable;
            } else if (e.kind == event_kind::kBirth) {
                if (world.people().all()[e.subject - 1].home == castro) ++now->births;
            } else if (e.kind == event_kind::kMove) {
                if (event_kind::move_origin(e.value) == castro &&
                    event_kind::move_reason_of(e.value) == event_kind::move_reason::kConflict && day != last_left_day) {
                    ++now->houses_left;
                    last_left_day = day;
                }
            } else if (e.kind == event_kind::kFoodShortage && e.object == castro) {
                now->shortage = true;
            }
        }
    }
    // The last year, cut by the end of the run, does not count.
    if (!r.years.empty()) r.years.pop_back();
    r.ok = true;
    return r;
}

struct Sum {
    int years = 0;
    double py = 0;
    double py_vulnerable = 0;
    std::array<int, kCauses> deaths{};
    int deaths_vulnerable = 0;
    int births = 0;
    int houses_left = 0;
    int shortage = 0;
    int total() const {
        int t = 0;
        for (const int d : deaths) t += d;
        return t;
    }
    void add(const Year& y) {
        ++years;
        py += y.person_years;
        py_vulnerable += y.person_years_vulnerable;
        for (int c = 0; c < kCauses; ++c) deaths[static_cast<std::size_t>(c)] += y.deaths[static_cast<std::size_t>(c)];
        deaths_vulnerable += y.deaths_vulnerable;
        births += y.births;
        houses_left += y.houses_left;
        shortage += y.shortage ? 1 : 0;
    }
    double rate() const { return py > 0 ? total() / py : 0; }
};

// Wilson interval at 95 % of k of n.
std::array<double, 2> wilson(double k, double n) {
    if (n <= 0) return {0, 0};
    const double z = 1.96;
    const double ph = k / n;
    const double den = 1 + z * z / n;
    const double centre = (ph + z * z / (2 * n)) / den;
    const double half = z * std::sqrt(ph * (1 - ph) / n + z * z / (4 * n * n)) / den;
    return {centre - half, centre + half};
}

// The ratio of two Poisson rates (a / pa) / (b / pb) and its interval at 95 % (log scale).
std::array<double, 3> rate_ratio(double a, double pa, double b, double pb) {
    if (a <= 0 || b <= 0 || pa <= 0 || pb <= 0) return {0, 0, 0};
    const double r = (a / pa) / (b / pb);
    const double se = std::sqrt(1 / a + 1 / b);
    return {r, r * std::exp(-1.96 * se), r * std::exp(1.96 * se)};
}

const char* judge(double point, double lo_ci, double hi_ci, double lo, double hi) {
    if (point >= lo && point <= hi) return "cumple";
    if (hi_ci < lo || lo_ci > hi) return "NO CUMPLE";
    return "AVISO";
}

double percentile(std::vector<double> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const std::size_t at = static_cast<std::size_t>(q * static_cast<double>(v.size() - 1) + 0.5);
    return v[std::min(at, v.size() - 1)];
}

double growth_pct(double from, double to, double years) {
    if (from <= 0 || years <= 0) return 0;
    if (to <= 0) return -100;
    return 100.0 * (std::exp(std::log(to / from) / years) - 1);
}

const char* kCauseNames[kCauses] = {"sin causa", "fondo", "parto", "hambre", "mal de pecho", "violencia"};

void print_causes(const char* name, const Sum& s) {
    std::printf("  %-8s %4d años, %7.0f personas-año: %4d muertes (%.1f ‰)", name, s.years, s.py, s.total(),
                s.py > 0 ? 1000.0 * s.total() / s.py : 0.0);
    for (int c = 1; c < kCauses; ++c) {
        std::printf(" · %s %d", kCauseNames[c], s.deaths[static_cast<std::size_t>(c)]);
    }
    if (s.deaths[0] > 0) std::printf(" · %s %d", kCauseNames[0], s.deaths[0]);
    std::printf("; nacen %.1f ‰; se va una casa %.2f al año; casas sin llegar a la siega en %.0f %% de los años\n",
                s.py > 0 ? 1000.0 * s.births / s.py : 0.0, s.years > 0 ? static_cast<double>(s.houses_left) / s.years : 0.0,
                s.years > 0 ? 100.0 * s.shortage / s.years : 0.0);
}

}  // namespace

int run(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 100;
    int years = 50;
    int from = 1;
    int threads = 1;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--peligro") continue;
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (arg == "--desde" && i + 1 < argc) {
            from = std::atoi(argv[++i]);
        } else if (arg == "--hilos" && i + 1 < argc) {
            threads = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_food_criteria --peligro [--semillas N] [--anios N] [--desde N] [--hilos N] "
                         "[--datos carpeta] [--comprobar]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    years = std::max(years, 2);
    threads = std::clamp(threads, 1, 16);
    std::vector<Run> runs(static_cast<std::size_t>(seeds));
    {
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t) {
            pool.emplace_back([&, t] {
                for (int s = t; s < seeds; s += threads) {
                    runs[static_cast<std::size_t>(s)] = play(static_cast<std::uint64_t>(from + s), years, data_dir);
                }
            });
        }
        for (std::thread& th : pool) th.join();
    }
    for (int s = 0; s < seeds; ++s) {
        if (!runs[static_cast<std::size_t>(s)].ok) {
            std::fprintf(stderr, "semilla %d: no se pudo crear la partida\n", from + s);
            return 2;
        }
    }

    std::array<Sum, 3> by_class{};
    std::vector<int> gaps;  // years between two years of crisis (scarce or bad), within a run
    std::vector<int> bad_gaps;
    // Two bad years in a row, and two years of crisis (scarce or bad) in a row.
    Sum two_bad;
    Sum two_crisis;
    int two_bad_n = 0, two_crisis_n = 0, two_bad_left = 0, two_bad_sunk = 0;
    std::vector<double> two_bad_change;
    double pop0 = 0, pop12 = 0, pop_end = 0;
    std::vector<double> g_early, g_late, g_early_clean;
    const int early = std::min(12, years - 1);
    for (const Run& r : runs) {
        int last_crisis = -1, last_bad = -1;
        for (std::size_t k = 0; k < r.years.size(); ++k) {
            const Year& y = r.years[k];
            by_class[y.cls].add(y);
            if (y.cls != kNormalYear) {
                if (last_crisis >= 0) gaps.push_back(static_cast<int>(k) - last_crisis);
                last_crisis = static_cast<int>(k);
            }
            if (y.cls == kBadYear) {
                if (last_bad >= 0) bad_gaps.push_back(static_cast<int>(k) - last_bad);
                last_bad = static_cast<int>(k);
            }
            if (k + 1 < r.years.size()) {
                const Year& n = r.years[k + 1];
                if (y.cls == kBadYear && n.cls == kBadYear) {
                    ++two_bad_n;
                    two_bad.add(y);
                    two_bad.add(n);
                    if (y.houses_left + n.houses_left > 0) ++two_bad_left;
                    const int end = n.pop_end > 0 ? n.pop_end : n.pop_start;
                    two_bad_change.push_back(y.pop_start > 0 ? 100.0 * (end - y.pop_start) / y.pop_start : 0.0);
                    if (2 * end < y.pop_start) ++two_bad_sunk;
                }
                if (y.cls != kNormalYear && n.cls != kNormalYear) {
                    ++two_crisis_n;
                    two_crisis.add(y);
                    two_crisis.add(n);
                }
            }
        }
        const double p0 = r.pop_by_year.front();
        const double pe = r.pop_by_year[static_cast<std::size_t>(early)];
        const double pz = r.pop_by_year.back();
        pop0 += p0;
        pop12 += pe;
        pop_end += pz;
        g_early.push_back(growth_pct(p0, pe, early));
        g_late.push_back(growth_pct(pe, pz, years - early));
        bool clean = true;
        for (std::size_t k = 0; k < r.years.size() && static_cast<int>(k) < early; ++k) clean = clean && r.years[k].cls != kBadYear;
        if (clean) g_early_clean.push_back(growth_pct(p0, pe, early));
    }

    const Sum& normal = by_class[kNormalYear];
    const Sum& scarce = by_class[kScarceYear];
    const Sum& bad = by_class[kBadYear];
    const double all_years = normal.years + scarce.years + bad.years;
    int ok = 0, fails = 0, warns = 0;
    const auto line = [&](const char* id, const char* what, const std::string& measured, const char* verdict) {
        std::printf("%-4s %-86s %-44s %s\n", id, what, measured.c_str(), verdict);
        if (std::string_view(verdict) == "cumple") ++ok;
        else if (std::string_view(verdict) == "AVISO") ++warns;
        else ++fails;
    };
    char buf[256];

    std::printf("El peligro de 0016 (P1829): %d partidas de %d años sin jugador, la fundación de galsim_texto "
                "(semillas %d–%d)\n",
                seeds, years, from, from + seeds - 1);
    std::printf("En el núcleo: el tipo de año sale del tiempo de cada año agrícola (FoodSystem::draw_year, sucesos de "
                "clima.json sobre cada cultivo): escasez si la cosecha conjunta < umbral_escasez, mala grave si < "
                "umbral_anio_malo. Los «años terribles» raros sorteados aparte (0016 §2) no existen.\n\n");

    {
        const auto ci = wilson(scarce.years, all_years);
        std::snprintf(buf, sizeof buf, "%.1f %% (%.1f–%.1f), una cada %.1f años", 100.0 * scarce.years / all_years,
                      100 * ci[0], 100 * ci[1], scarce.years > 0 ? all_years / scarce.years : 0.0);
        line("PE1", "años de escasez: 10–33 % (1 de cada 3 a 1 de cada 10; centro 1 de cada 5)", buf,
             judge(scarce.years / all_years, ci[0], ci[1], 0.10, 0.33));
    }
    {
        const auto ci = wilson(bad.years, all_years);
        std::snprintf(buf, sizeof buf, "%.1f %% (%.1f–%.1f), una cada %.1f años", 100.0 * bad.years / all_years,
                      100 * ci[0], 100 * ci[1], bad.years > 0 ? all_years / bad.years : 0.0);
        line("PE2", "años de mala cosecha grave: 4–10 % (una cada 10–25 años; centro 15)", buf,
             judge(bad.years / all_years, ci[0], ci[1], 0.04, 0.10));
    }
    {
        const auto rr = rate_ratio(scarce.total(), scarce.py, normal.total(), normal.py);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f)", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1));
        line("PE3", "muertes por persona-año, escasez frente a normal: +0 a +15 %", buf,
             judge(rr[0], rr[1], rr[2], 1.0, 1.15));
    }
    {
        const auto rr = rate_ratio(bad.total(), bad.py, normal.total(), normal.py);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f)", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1));
        line("PE4", "muertes por persona-año, mala grave frente a normal: +30 a +150 %", buf,
             judge(rr[0], rr[1], rr[2], 1.30, 2.50));
    }
    {
        // Excess of the bad year: deaths of the bad year minus what the normal rates give.
        const double expected = normal.rate() * bad.py;
        const double expected_v = normal.py_vulnerable > 0 ? normal.deaths_vulnerable / normal.py_vulnerable * bad.py_vulnerable : 0;
        const double excess = bad.total() - expected;
        const double excess_v = bad.deaths_vulnerable - expected_v;
        if (excess <= 0) {
            std::snprintf(buf, sizeof buf, "sin exceso (%.1f)", excess);
            line("PE5", "del exceso de muertes de la mala grave, ≥ 60 % menores de 5 o de 60 y más", buf, "NO CUMPLE");
        } else {
            std::snprintf(buf, sizeof buf, "%.1f %% (de %.1f de más)", 100 * excess_v / excess, excess);
            line("PE5", "del exceso de muertes de la mala grave, ≥ 60 % menores de 5 o de 60 y más", buf,
                 excess_v / excess >= 0.60 ? "cumple" : "NO CUMPLE");
        }
    }
    {
        const auto rr = rate_ratio(bad.births, bad.py, normal.births, normal.py);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f)", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1));
        line("PE6", "nacimientos por persona-año, mala grave frente a normal: menos (< 0 %)", buf,
             rr[0] < 1.0 ? "cumple" : rr[1] < 1.0 ? "AVISO" : "NO CUMPLE");
    }
    {
        const double g = growth_pct(pop0, pop12, early);
        std::snprintf(buf, sizeof buf, "%.2f %% al año (%.0f → %.0f personas)", g, pop0 / seeds, pop12 / seeds);
        char what[128];
        std::snprintf(what, sizeof what, "crecimiento de los años 1–%d, todos los castros juntos: ≤ 2 %% (1–2 %% un grupo joven)", early);
        line("PE7", what, buf, g <= 2.0 ? "cumple" : "NO CUMPLE");
    }
    {
        const double g = growth_pct(pop12, pop_end, years - early);
        std::snprintf(buf, sizeof buf, "%.2f %% al año (%.0f → %.0f personas)", g, pop12 / seeds, pop_end / seeds);
        char what[128];
        std::snprintf(what, sizeof what, "crecimiento de los años %d–%d: −0,25 a +0,05 %% (≈ 0; +0,35 %% sin crisis, aviso)", early + 1, years);
        line("PE8", what, buf, g >= -0.25 && g <= 0.05 ? "cumple" : g >= -0.25 && g <= 0.35 ? "AVISO" : "NO CUMPLE");
    }

    std::printf("\nPor tipo de año (de siega a siega):\n");
    print_causes("normal", normal);
    print_causes("escasez", scarce);
    print_causes("mala", bad);
    std::printf("\nCrecimiento por partida (%% al año): años 1–%d, p10 %.2f · mediana %.2f · p90 %.2f; años %d–%d, p10 %.2f · "
                "mediana %.2f · p90 %.2f\n",
                early, percentile(g_early, 0.1), percentile(g_early, 0.5), percentile(g_early, 0.9), early + 1, years,
                percentile(g_late, 0.1), percentile(g_late, 0.5), percentile(g_late, 0.9));
    {
        double sum = 0;
        for (const double g : g_early_clean) sum += g;
        std::printf("Partidas sin ningún año malo en sus %d primeros años: %zu de %d, crecimiento medio %.2f %% al año "
                    "(más del 2 %% dice que faltan las crisis)\n",
                    early, g_early_clean.size(), seeds, g_early_clean.empty() ? 0.0 : sum / static_cast<double>(g_early_clean.size()));
    }
    {
        double gm = 0, bm = 0;
        for (const int g : gaps) gm += g;
        for (const int g : bad_gaps) bm += g;
        std::printf("Entre dos años de crisis (escasez o mala): %.1f años de media (p10 %.0f, p90 %.0f); entre dos malas: "
                    "%.1f (p10 %.0f, p90 %.0f)\n",
                    gaps.empty() ? 0.0 : gm / static_cast<double>(gaps.size()),
                    percentile(std::vector<double>(gaps.begin(), gaps.end()), 0.1),
                    percentile(std::vector<double>(gaps.begin(), gaps.end()), 0.9),
                    bad_gaps.empty() ? 0.0 : bm / static_cast<double>(bad_gaps.size()),
                    percentile(std::vector<double>(bad_gaps.begin(), bad_gaps.end()), 0.1),
                    percentile(std::vector<double>(bad_gaps.begin(), bad_gaps.end()), 0.9));
    }
    {
        int hunger = 0;
        for (const Sum& s : by_class) hunger += s.deaths[death_cause::kHunger];
        std::printf("Muertos de hambre: %d en %d partidas (normal %d, escasez %d, mala %d); %.2f por partida y 50 años\n",
                    hunger, seeds, normal.deaths[death_cause::kHunger], scarce.deaths[death_cause::kHunger],
                    bad.deaths[death_cause::kHunger], 50.0 * hunger / (static_cast<double>(seeds) * years));
    }
    if (two_bad_n > 0) {
        const double vr = normal.py_vulnerable > 0 && two_bad.py_vulnerable > 0
                              ? (two_bad.deaths_vulnerable / two_bad.py_vulnerable) / (normal.deaths_vulnerable / normal.py_vulnerable)
                              : 0;
        std::printf("Dos malas seguidas: %d veces. Muertes de críos y viejos %+.0f %% frente al año normal; nacimientos %+.0f %%; "
                    "alguna casa se va en %d de %d; la gente cambia %+.0f %% de mediana (peor %+.0f %%); el castro se hunde (< la "
                    "mitad) en %d\n",
                    two_bad_n, 100 * (vr - 1),
                    normal.births > 0 && two_bad.py > 0 ? 100 * ((two_bad.births / two_bad.py) / (normal.births / normal.py) - 1) : 0.0,
                    two_bad_left, two_bad_n, percentile(two_bad_change, 0.5), percentile(two_bad_change, 0.0), two_bad_sunk);
    } else {
        std::printf("Dos malas seguidas: ninguna vez.\n");
    }
    if (two_crisis_n > 0) {
        std::printf("Dos años de crisis seguidos (escasez o mala): %d veces; muertes %+.0f %% frente al normal\n", two_crisis_n,
                    normal.rate() > 0 ? 100 * (two_crisis.rate() / normal.rate() - 1) : 0.0);
    }
    std::printf("\n%d cumplen, %d avisos, %d no cumplen.\n", ok, warns, fails);
    return check && fails > 0 ? 1 : 0;
}

}  // namespace galsim::danger
