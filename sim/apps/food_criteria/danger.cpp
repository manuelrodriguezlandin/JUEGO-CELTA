// galsim_food_criteria --peligro (P1829, P1859, P1863; economia.md §20.3): is the danger decided in 0016
// there? Plays the founding of galsim_texto (everything on, the neighbours too) without a player for
// N years and N seeds and reads the castro year by year, from harvest to harvest:
//   PE1  scarce years (food_code::kScarceYear): 10–33 %.
//   PE2  bad years (kBadYear, with the «terribles» of P1856): 4–10 %.
//   PE3  deaths per person-year, scarce against normal: −3 to +15 %.
//   PE4  deaths, bad against normal: +30 to +150 % (centre sought +60 to +90).
//   PE4b the same, the second of two bad years in a row: ≥ PE4 (shown; AVISO if less).
//   PE5  of the excess of the bad year, under 5 or 60 and over: 50–75 % (AVISO outside; Iria §20.9).
//   PE6  conceptions (birth − 270 days) per woman of 15–49, bad against normal: −5 to −30 %.
//   PE6b conceptions of the year after a bad one: ≥ −5 % against normal (the rebound; shown).
//   PE9  unions per person-year, bad against normal: −10 to −40 % (AVISO outside).
//   PE7  growth of years 1–12, all the castros together: ≤ 2.0 %; 2.0–2.5 AVISO.
//   PE8  natural growth (births − deaths of those living in the castro), years 13–end: −0.5 to −0.05 %
//        (centre −0.3, the background × 1.0 without epidemics; P1863).
//   PE8m net migration of years 13–end (shown; AVISO above +0.3 %).
//   PE10 e0 (23.5–26.5, P1863) and the period total fertility (5.3–5.8) in normal years 13–end, and
//        the children of the women who reach 50 there (shown; outside, AVISO).
//   PE11 hunger deaths per run; of them in normal years ≤ 15 %.
//   PE12 castros under half their people after a crisis: 0; worst fall after two bad years ≤ 25 %.
//   PE13 the player who foresees (the 106 with a reserve every summer, and every week asks a house
//        that can to lend to each house that does not reach the harvest) against the same seed
//        without a player: the excess deaths of the bad years ≤ 0.5 × those without a player.
// Shown without judging: the deaths by cause, the share of person-days with the hunger counter
// ≥ 7, ≥ 21 and ≥ 42 in each class of year and the acorns eaten (§20.3, «diagnóstico»).
// A year of the castro runs from the winter harvest (FoodParams::day_harvest_winter) to the next
// one and has the class of the agricultural year of that harvest (P110: what that harvest feeds).
// Without a player it gives no order and touches nothing.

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

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "text_game.hpp"

namespace galsim::danger {

namespace {

using namespace galsim::food_code;

constexpr int kCauses = 6;  // death_cause 0 (none said) to kViolence
constexpr int kAges = 101;  // single years 0–99 and 100+
constexpr std::int64_t kPregnancy = 270;
constexpr int kEarly = 12;  // years 1–12 against 13–end

// One year of the castro, from a winter harvest to the next.
struct Year {
    std::uint8_t cls = kNormalYear;
    bool terrible = false;
    std::int64_t first_day = 0;
    double person_years = 0;
    double person_years_vulnerable = 0;
    double woman_years = 0;  // women of 15–49
    std::array<int, kCauses> deaths{};
    int deaths_vulnerable = 0;
    int births = 0;          // on their day (the natural growth)
    int conceptions = 0;     // births whose conception (− 270 days) fell in this year
    int unions = 0;
    int put_off = 0;         // P1855: unions put off
    int hunger_begun = 0;    // PE11: hunger deaths whose hunger began in this year (the counter crosses the harvest)
    int houses_left = 0;     // days with someone leaving after a conflict (a house leaves together)
    bool shortage = false;   // some house with kFoodShortage
    int pop_start = 0;
    int pop_end = 0;
    std::array<double, 3> hunger_days{};  // person-days with the counter ≥ low, middle, long
    double person_days = 0;
    std::int64_t eaten = 0;               // kcal of the castro's ledger in the year
    std::int64_t eaten_acorns = 0;
    std::array<double, kAges> age_years{};  // person-years by age
    std::array<int, kAges> age_deaths{};
    std::array<double, 35> fertile_years{};  // woman-years by age 15–49
    std::array<int, 35> age_births{};        // births by the mother's age 15–49
};

struct Run {
    bool ok = false;
    std::vector<Year> years;
    std::vector<int> pop_by_year;     // at the founding and at each anniversary
    std::vector<int> completed;       // children of each woman of the castro who reached 50 in years 13–end
    int orders = 0;                   // PE13: orders the player gave
};

Run play(std::uint64_t seed, int years, const std::string& data_dir, bool player) {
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
    const std::int64_t late_from = start + static_cast<std::int64_t>(kEarly) * kDaysPerYear;
    const auto census = [&](std::int64_t day, Year* y) {
        int n = 0;
        for (const PersonId id : world.people().living()) {
            const Person& q = world.people().all()[id - 1];
            if (q.home != castro) continue;
            ++n;
            if (y == nullptr) continue;
            const std::int64_t age = People::age_years(q, day);
            const double d = 1.0 / kDaysPerYear;
            if (age < p.hunger_child_age || age >= p.hunger_elder_age) y->person_years_vulnerable += d;
            y->age_years[static_cast<std::size_t>(std::min<std::int64_t>(age, kAges - 1))] += d;
            if (q.sex == Sex::Female && age >= 15 && age < 50) {
                y->woman_years += d;
                y->fertile_years[static_cast<std::size_t>(age - 15)] += d;
            }
            const std::int32_t h = food.hunger_of(id);
            y->person_days += 1;
            if (h >= p.hunger_low_days) y->hunger_days[0] += 1;
            if (h >= p.hunger_mid_days) y->hunger_days[1] += 1;
            if (h >= p.hunger_long_days) y->hunger_days[2] += 1;
        }
        if (y != nullptr) y->person_years += static_cast<double>(n) / kDaysPerYear;
        return n;
    };
    r.pop_by_year.push_back(census(start, nullptr));
    std::vector<std::int64_t> year_start;  // first day of each year of the castro
    Year* now = nullptr;
    std::int64_t last_left_day = -1;
    std::int64_t ledger_eaten = 0, ledger_acorns = 0;
    const AssemblySystem& assembly = *setup.assembly;
    for (std::int64_t day = start + 1; day <= last; ++day) {
        if (player) {
            // PE13: the 106 with the first option that keeps a reserve, at every summer assembly.
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
            const Proposal* store = assembly.data().find(order_kind::kHarvestStore);
            if (store != nullptr && next == Season::Summer && assembly.is_assembly_day(world, castro, tomorrow)) {
                for (const ProposalOption& opt : store->options) {
                    if (opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kHarvestStore;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    if (world.submit_order(o) != kNoOrder) ++r.orders;
                    break;
                }
            }
            // Every week, a loan for each house that does not reach the harvest, from the house that can give most.
            if ((tomorrow - start) % 7 == 0) {
                const std::vector<HouseFood> hs = food.houses(world, castro);
                for (const HouseFood& h : hs) {
                    if (food.reaches_harvest(world, castro, h)) continue;
                    const PersonId giver = food.lend_suggestion(world, castro, hs, h.house);
                    if (giver == kNobody) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kAskLend;
                    o.target = giver;
                    o.params[0] = h.house;
                    o.params[1] = 4;
                    if (world.submit_order(o) != kNoOrder) ++r.orders;
                }
            }
        }
        world.step_days(1);
        if (world.date().day_of_year == p.day_harvest_winter) {
            if (now != nullptr) now->pop_end = census(day, nullptr);
            r.years.push_back(Year{});
            now = &r.years.back();
            now->cls = food.weather().year_class;
            now->terrible = food.terrible_year(world);
            now->first_day = day;
            now->pop_start = census(day, nullptr);
            year_start.push_back(day);
            if (const FoodLedger* l = food.ledger(castro); l != nullptr) {
                ledger_eaten = l->eaten;
                ledger_acorns = l->eaten_acorns;
            }
        }
        if ((day - start) % kDaysPerYear == 0) r.pop_by_year.push_back(census(day, nullptr));
        if (now == nullptr) continue;  // before the first harvest: the year of the founding
        (void)census(day, now);
        if (const FoodLedger* l = food.ledger(castro); l != nullptr) {
            now->eaten += l->eaten - ledger_eaten;
            now->eaten_acorns += l->eaten_acorns - ledger_acorns;
            ledger_eaten = l->eaten;
            ledger_acorns = l->eaten_acorns;
        }
        for (const Event& e : world.events().between(day, day)) {
            if (e.kind == event_kind::kDeath) {
                const Person& dead = world.people().all()[e.subject - 1];
                if (dead.home != castro) continue;
                const std::int64_t cause = e.value >= 0 && e.value < kCauses ? e.value : 0;
                ++now->deaths[static_cast<std::size_t>(cause)];
                const std::int64_t age = People::age_years(dead, day);
                if (age < p.hunger_child_age || age >= p.hunger_elder_age) ++now->deaths_vulnerable;
                if (cause == death_cause::kHunger) {
                    // PE11: the year in which this hunger began (its counter keeps counting down after the harvest).
                    const std::int64_t began = day - std::max(0, food.hunger_of(e.subject)) + 1;
                    const auto it = std::upper_bound(year_start.begin(), year_start.end(), began);
                    if (it != year_start.begin()) ++r.years[static_cast<std::size_t>(it - year_start.begin() - 1)].hunger_begun;
                }
                ++now->age_deaths[static_cast<std::size_t>(std::min<std::int64_t>(age, kAges - 1))];
            } else if (e.kind == event_kind::kBirth) {
                const Person& child = world.people().all()[e.subject - 1];
                if (child.home != castro) continue;
                ++now->births;
                // PE6: the conception, 270 days before, in the year it fell.
                const std::int64_t conceived = day - kPregnancy;
                const auto it = std::upper_bound(year_start.begin(), year_start.end(), conceived);
                if (it != year_start.begin()) ++r.years[static_cast<std::size_t>(it - year_start.begin() - 1)].conceptions;
                if (child.mother != kNobody) {
                    const std::int64_t mage = People::age_years(world.people().all()[child.mother - 1], day);
                    if (mage >= 15 && mage < 50) ++now->age_births[static_cast<std::size_t>(mage - 15)];
                }
            } else if (e.kind == event_kind::kUnion) {
                if (static_cast<SettlementId>(e.value) == castro) ++now->unions;
            } else if (e.kind == event_kind::kWeddingPostponed) {
                if (world.people().all()[e.subject - 1].home == castro) ++now->put_off;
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
    // The last year, cut by the end of the run, does not count; its conceptions, neither the one before.
    if (!r.years.empty()) r.years.pop_back();
    // PE10: the children of every woman of the castro alive at 50 with her 50th birthday in years 13–end.
    for (const Person& w : world.people().all()) {
        if (w.sex != Sex::Female || w.home != castro) continue;
        const std::int64_t at50 = w.birth_day + 50 * kDaysPerYear;
        if (at50 < late_from || at50 > last || !w.alive_on(at50)) continue;
        int children = 0;
        for (const Person& c : world.people().all()) children += c.mother == w.id ? 1 : 0;
        r.completed.push_back(children);
    }
    r.ok = true;
    return r;
}

struct Sum {
    int years = 0;
    double py = 0;
    double py_vulnerable = 0;
    double woman_years = 0;
    std::array<int, kCauses> deaths{};
    int deaths_vulnerable = 0;
    int births = 0;
    int conceptions = 0;
    int unions = 0;
    int put_off = 0;
    int houses_left = 0;
    int shortage = 0;
    std::array<double, 3> hunger_days{};
    double person_days = 0;
    std::int64_t eaten = 0;
    std::int64_t eaten_acorns = 0;
    std::array<double, kAges> age_years{};
    std::array<int, kAges> age_deaths{};
    std::array<double, 35> fertile_years{};
    std::array<int, 35> age_births{};
    int total() const {
        int t = 0;
        for (const int d : deaths) t += d;
        return t;
    }
    void add(const Year& y) {
        ++years;
        py += y.person_years;
        py_vulnerable += y.person_years_vulnerable;
        woman_years += y.woman_years;
        for (int c = 0; c < kCauses; ++c) deaths[static_cast<std::size_t>(c)] += y.deaths[static_cast<std::size_t>(c)];
        deaths_vulnerable += y.deaths_vulnerable;
        births += y.births;
        conceptions += y.conceptions;
        unions += y.unions;
        put_off += y.put_off;
        houses_left += y.houses_left;
        shortage += y.shortage ? 1 : 0;
        for (std::size_t i = 0; i < 3; ++i) hunger_days[i] += y.hunger_days[i];
        person_days += y.person_days;
        eaten += y.eaten;
        eaten_acorns += y.eaten_acorns;
        for (std::size_t a = 0; a < kAges; ++a) {
            age_years[a] += y.age_years[a];
            age_deaths[a] += y.age_deaths[a];
        }
        for (std::size_t a = 0; a < 35; ++a) {
            fertile_years[a] += y.fertile_years[a];
            age_births[a] += y.age_births[a];
        }
    }
    double rate() const { return py > 0 ? total() / py : 0; }
    // e0 of the period life table of these years (single years, the last open).
    double e0() const {
        double l = 1, e = 0;
        for (std::size_t a = 0; a < kAges; ++a) {
            const double m = age_years[a] > 0 ? age_deaths[a] / age_years[a] : (a + 1 < kAges ? 0.0 : 1.0);
            if (a + 1 == kAges) {
                e += m > 0 ? l / m : 0;
                break;
            }
            const double q = 1 - std::exp(-m);
            const double dead = l * q;
            e += l - dead * (a == 0 ? 0.7 : 0.5);  // infants die early in the year
            l -= dead;
        }
        return e;
    }
    double tfr() const {
        double t = 0;
        for (std::size_t a = 0; a < 35; ++a) t += fertile_years[a] > 0 ? age_births[a] / fertile_years[a] : 0;
        return t;
    }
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
    std::printf("; nacen %.1f ‰; bodas %.1f ‰ (aplazadas %d); se va una casa %.2f al año; casas sin llegar a la siega en %.0f %% de los años\n",
                s.py > 0 ? 1000.0 * s.births / s.py : 0.0, s.py > 0 ? 1000.0 * s.unions / s.py : 0.0, s.put_off,
                s.years > 0 ? static_cast<double>(s.houses_left) / s.years : 0.0, s.years > 0 ? 100.0 * s.shortage / s.years : 0.0);
    std::printf("           con el contador de hambre ≥ 7 días %.1f %% de las personas-día, ≥ 21 %.1f %%, ≥ 42 %.1f %%; bellota %.1f %% de lo comido\n",
                s.person_days > 0 ? 100 * s.hunger_days[0] / s.person_days : 0.0,
                s.person_days > 0 ? 100 * s.hunger_days[1] / s.person_days : 0.0,
                s.person_days > 0 ? 100 * s.hunger_days[2] / s.person_days : 0.0,
                s.eaten > 0 ? 100.0 * static_cast<double>(s.eaten_acorns) / static_cast<double>(s.eaten) : 0.0);
}

// The excess deaths of the bad years of a set of runs against their normal years.
double bad_excess(const std::vector<Run>& runs) {
    Sum normal, bad;
    for (const Run& r : runs) {
        for (const Year& y : r.years) {
            if (y.cls == kNormalYear) normal.add(y);
            if (y.cls == kBadYear) bad.add(y);
        }
    }
    return bad.total() - normal.rate() * bad.py;
}

void play_all(std::vector<Run>& runs, int seeds, int from, int years, int threads, const std::string& data_dir, bool player) {
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) {
        pool.emplace_back([&, t] {
            for (int s = t; s < seeds; s += threads) {
                runs[static_cast<std::size_t>(s)] = play(static_cast<std::uint64_t>(from + s), years, data_dir, player);
            }
        });
    }
    for (std::thread& th : pool) th.join();
}

}  // namespace

int run(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 100;
    int years = 50;
    int from = 1;
    int threads = 1;
    bool check = false;
    bool pe13 = true;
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
        } else if (arg == "--sin-pe13") {
            pe13 = false;
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_food_criteria --peligro [--semillas N] [--anios N] [--desde N] [--hilos N] "
                         "[--datos carpeta] [--sin-pe13] [--comprobar]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    years = std::max(years, kEarly + 2);
    threads = std::clamp(threads, 1, 16);
    std::vector<Run> runs(static_cast<std::size_t>(seeds));
    play_all(runs, seeds, from, years, threads, data_dir, false);
    std::vector<Run> players;
    if (pe13) {
        players.resize(static_cast<std::size_t>(seeds));
        play_all(players, seeds, from, years, threads, data_dir, true);
    }
    for (int s = 0; s < seeds; ++s) {
        if (!runs[static_cast<std::size_t>(s)].ok || (pe13 && !players[static_cast<std::size_t>(s)].ok)) {
            std::fprintf(stderr, "semilla %d: no se pudo crear la partida\n", from + s);
            return 2;
        }
    }

    std::array<Sum, 3> by_class{};
    Sum normal_late;  // PE10: normal years 13–end
    Sum after_bad;    // PE6b: the year after a bad one (a normal or scarce one)
    Sum second_bad;   // PE4b: the second of two bad years in a row
    Sum late;         // PE8: every year 13–end
    std::vector<int> gaps, bad_gaps;
    int two_bad_n = 0, two_bad_left = 0, sunk = 0;
    std::vector<double> two_bad_change;
    double worst_fall = 0;
    double pop0 = 0, pop12 = 0, pop_end = 0;
    std::vector<double> g_early, g_late;
    int terrible = 0, hunger_total = 0, hunger_normal = 0, begun_total = 0, begun_normal = 0;
    // Where the hunger deaths of the normal years fall: the first three years, after a crisis, the rest.
    int hn_first = 0, hn_after = 0, hn_rest = 0;
    double hpd_first = 0, hpd_after = 0, hpd_rest = 0;
    std::vector<int> completed;
    const int early = std::min(kEarly, years - 1);
    for (const Run& r : runs) {
        int last_crisis = -1, last_bad = -1;
        // PE6 counts conceptions up to the year whose births fall all inside the run.
        for (std::size_t k = 0; k < r.years.size(); ++k) {
            const Year& y = r.years[k];
            const bool conceptions_whole = k + 1 < r.years.size();
            Year yc = y;
            if (!conceptions_whole) {
                yc.conceptions = 0;
                yc.woman_years = 0;
            }
            by_class[y.cls].add(yc);
            terrible += y.terrible ? 1 : 0;
            hunger_total += y.deaths[death_cause::kHunger];
            begun_total += y.hunger_begun;
            if (y.cls == kNormalYear) begun_normal += y.hunger_begun;
            if (y.cls == kNormalYear) {
                hunger_normal += y.deaths[death_cause::kHunger];
                const bool after = k > 0 && r.years[k - 1].cls != kNormalYear;
                int& n = k < 3 ? hn_first : after ? hn_after : hn_rest;
                double& d = k < 3 ? hpd_first : after ? hpd_after : hpd_rest;
                n += y.deaths[death_cause::kHunger];
                d += y.hunger_days[2];
            }
            if (static_cast<int>(k) >= early) {
                late.add(y);
                if (y.cls == kNormalYear) normal_late.add(y);
            }
            if (k > 0 && r.years[k - 1].cls == kBadYear && y.cls != kBadYear && conceptions_whole) after_bad.add(y);
            if (k > 0 && r.years[k - 1].cls == kBadYear && y.cls == kBadYear) second_bad.add(y);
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
                    if (y.houses_left + n.houses_left > 0) ++two_bad_left;
                    const int end = n.pop_end > 0 ? n.pop_end : n.pop_start;
                    const double change = y.pop_start > 0 ? 100.0 * (end - y.pop_start) / y.pop_start : 0.0;
                    two_bad_change.push_back(change);
                    worst_fall = std::min(worst_fall, change);
                }
            }
        }
        // PE12: a run of crisis years (scarce or bad) that leaves the castro under half its people.
        for (std::size_t k = 0; k < r.years.size(); ++k) {
            if (r.years[k].cls != kBadYear) continue;
            std::size_t j = k;
            while (j + 1 < r.years.size() && r.years[j + 1].cls != kNormalYear) ++j;
            const int end = r.years[j].pop_end > 0 ? r.years[j].pop_end : r.years[j].pop_start;
            if (2 * end < r.years[k].pop_start) {
                ++sunk;
                break;
            }
        }
        for (const int c : r.completed) completed.push_back(c);
        const double p0 = r.pop_by_year.front();
        const double pe = r.pop_by_year[static_cast<std::size_t>(early)];
        const double pz = r.pop_by_year.back();
        pop0 += p0;
        pop12 += pe;
        pop_end += pz;
        g_early.push_back(growth_pct(p0, pe, early));
        g_late.push_back(growth_pct(pe, pz, years - early));
    }

    const Sum& normal = by_class[kNormalYear];
    const Sum& scarce = by_class[kScarceYear];
    const Sum& bad = by_class[kBadYear];
    const double all_years = normal.years + scarce.years + bad.years;
    int ok = 0, fails = 0, warns = 0;
    const auto line = [&](const char* id, const char* what, const std::string& measured, const char* verdict) {
        std::printf("%-5s %-84s %-46s %s\n", id, what, measured.c_str(), verdict);
        if (std::string_view(verdict) == "cumple") ++ok;
        else if (std::string_view(verdict) == "AVISO") ++warns;
        else if (std::string_view(verdict) != "(se enseña)") ++fails;
    };
    const auto ratio_line = [&](const char* id, const char* what, double a, double pa, double b, double pb, double lo, double hi,
                                bool warn_only) {
        char buf[128];
        const auto rr = rate_ratio(a, pa, b, pb);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f)", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1));
        const char* v = judge(rr[0], rr[1], rr[2], lo, hi);
        if (warn_only && std::string_view(v) == "NO CUMPLE") v = "AVISO";
        line(id, what, buf, v);
        return rr[0];
    };
    char buf[256];

    std::printf("El peligro de 0016 (P1829, P1859): %d partidas de %d años sin jugador, la fundación de galsim_texto "
                "(semillas %d–%d)%s\n",
                seeds, years, from, from + seeds - 1, pe13 ? "; PE13 con el jugador que prevé, las mismas semillas" : "");
    std::printf("El tipo de año sale del tiempo de cada año agrícola (FoodSystem::draw_year): escasez si la cosecha conjunta < "
                "umbral_escasez, mala grave si < umbral_anio_malo; los «años terribles» (P1856) van dentro de la mala: %d.\n\n",
                terrible);

    {
        const auto ci = wilson(scarce.years, all_years);
        std::snprintf(buf, sizeof buf, "%.1f %% (%.1f–%.1f), una cada %.1f años", 100.0 * scarce.years / all_years,
                      100 * ci[0], 100 * ci[1], scarce.years > 0 ? all_years / scarce.years : 0.0);
        line("PE1", "años de escasez: 10–33 %", buf, judge(scarce.years / all_years, ci[0], ci[1], 0.10, 0.33));
    }
    {
        const auto ci = wilson(bad.years, all_years);
        std::snprintf(buf, sizeof buf, "%.1f %% (%.1f–%.1f), una cada %.1f años", 100.0 * bad.years / all_years,
                      100 * ci[0], 100 * ci[1], bad.years > 0 ? all_years / bad.years : 0.0);
        line("PE2", "años de mala cosecha grave, con los terribles: 4–10 %", buf, judge(bad.years / all_years, ci[0], ci[1], 0.04, 0.10));
    }
    ratio_line("PE3", "muertes por persona-año, escasez frente a normal: −3 a +15 %", scarce.total(), scarce.py, normal.total(),
               normal.py, 0.97, 1.15, false);
    const double pe4 = ratio_line("PE4", "muertes por persona-año, mala grave frente a normal: +30 a +150 % (centro +60 a +90)",
                                  bad.total(), bad.py, normal.total(), normal.py, 1.30, 2.50, false);
    {
        const auto rr = rate_ratio(second_bad.total(), second_bad.py, normal.total(), normal.py);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f), %d años", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1),
                      second_bad.years);
        line("PE4b", "ídem, la segunda de dos malas seguidas: ≥ PE4 (AVISO si menos)", buf,
             second_bad.years == 0 ? "(se enseña)" : rr[0] >= pe4 ? "cumple" : "AVISO");
    }
    {
        const double expected = normal.rate() * bad.py;
        const double expected_v = normal.py_vulnerable > 0 ? normal.deaths_vulnerable / normal.py_vulnerable * bad.py_vulnerable : 0;
        const double excess = bad.total() - expected;
        const double excess_v = bad.deaths_vulnerable - expected_v;
        if (excess <= 0) {
            std::snprintf(buf, sizeof buf, "sin exceso (%.1f)", excess);
            line("PE5", "del exceso de la mala grave, menores de 5 o de 60 y más: 50–75 % (AVISO fuera)", buf, "AVISO");
        } else {
            const double share = excess_v / excess;
            std::snprintf(buf, sizeof buf, "%.1f %% (de %.1f de más)", 100 * share, excess);
            line("PE5", "del exceso de la mala grave, menores de 5 o de 60 y más: 50–75 % (AVISO fuera)", buf,
                 share >= 0.50 && share <= 0.75 ? "cumple" : "AVISO");
        }
    }
    ratio_line("PE6", "concepciones (nacimiento − 270 días) por mujer de 15–49, mala grave frente a normal: −5 a −30 %",
               bad.conceptions, bad.woman_years, normal.conceptions, normal.woman_years, 0.70, 0.95, false);
    {
        const auto rr = rate_ratio(after_bad.conceptions, after_bad.woman_years, normal.conceptions, normal.woman_years);
        std::snprintf(buf, sizeof buf, "%+.0f %% (%+.0f a %+.0f), %d años", 100 * (rr[0] - 1), 100 * (rr[1] - 1), 100 * (rr[2] - 1),
                      after_bad.years);
        line("PE6b", "concepciones del año siguiente a una mala grave: ≥ −5 % frente a normal (el rebote)", buf,
             rr[0] >= 0.95 ? "cumple" : "AVISO");
    }
    {
        char what[160];
        std::snprintf(what, sizeof what, "bodas por persona-año, mala grave frente a normal: −10 a −40 %% (AVISO fuera; aplazadas %d)",
                      bad.put_off + scarce.put_off + normal.put_off);
        ratio_line("PE9", what, bad.unions, bad.py, normal.unions, normal.py, 0.60, 0.90, true);
    }
    {
        const double g = growth_pct(pop0, pop12, early);
        std::snprintf(buf, sizeof buf, "%.2f %% al año (%.0f → %.0f personas)", g, pop0 / seeds, pop12 / seeds);
        char what[128];
        std::snprintf(what, sizeof what, "crecimiento de los años 1–%d, todos los castros juntos: ≤ 2,0 %% (2,0–2,5 AVISO)", early);
        line("PE7", what, buf, g <= 2.0 ? "cumple" : g <= 2.5 ? "AVISO" : "NO CUMPLE");
    }
    const double natural = late.py > 0 ? 100.0 * (late.births - late.total()) / late.py : 0;
    {
        const double se = late.py > 0 ? 100.0 * std::sqrt(static_cast<double>(late.births + late.total())) / late.py : 0;
        std::snprintf(buf, sizeof buf, "%+.2f %% al año (%+.2f a %+.2f; nacen %.1f ‰, mueren %.1f ‰)", natural, natural - 1.96 * se,
                      natural + 1.96 * se, late.py > 0 ? 1000.0 * late.births / late.py : 0.0, 1000.0 * late.rate());
        char what[160];
        std::snprintf(what, sizeof what, "crecimiento natural de los años %d–%d: −0,5 a −0,05 %% (centro −0,3; fondo × 1,0, P1863)",
                      early + 1, years);
        line("PE8", what, buf, judge(natural, natural - 1.96 * se, natural + 1.96 * se, -0.5, -0.05));
    }
    {
        const double g = growth_pct(pop12, pop_end, years - early);
        const double migration = g - natural;
        std::snprintf(buf, sizeof buf, "%+.2f %% al año (total %+.2f %%, %.0f → %.0f)", migration, g, pop12 / seeds, pop_end / seeds);
        char what[128];
        std::snprintf(what, sizeof what, "migración neta de los años %d–%d (llegadas, bodas, idas): AVISO por encima de +0,3 %%",
                      early + 1, years);
        line("PE8m", what, buf, migration > 0.3 ? "AVISO" : "(se enseña)");
    }
    {
        const double e0 = normal_late.e0();
        const double tfr = normal_late.tfr();
        double cs = 0;
        for (const int c : completed) cs += c;
        const double done = completed.empty() ? 0 : cs / static_cast<double>(completed.size());
        std::snprintf(buf, sizeof buf, "e0 %.1f; %.2f hijos (período); %.2f (%zu que llegan a 50)", e0, tfr, done, completed.size());
        line("PE10", "años normales 13–fin: e0 23,5–26,5 (P1863); hijos por mujer 5,3–5,8 (AVISO fuera)", buf,
             e0 >= 23.5 && e0 <= 26.5 && tfr >= 5.3 && tfr <= 5.8 ? "cumple" : "AVISO");
    }
    {
        // By the year in which the hunger began: the counter goes down one a day after the harvest, so a hunger
        // of a bad year still kills in the first weeks of the next (shown apart, by the year of the death).
        const double share = begun_total > 0 ? static_cast<double>(begun_normal) / begun_total : 0;
        std::snprintf(buf, sizeof buf, "%.2f por partida; empezada en año normal %.0f %% (%d de %d; por el año de la muerte, %d)",
                      static_cast<double>(hunger_total) / seeds, 100 * share, begun_normal, begun_total, hunger_normal);
        line("PE11", "muertes de hambre por partida; de ellas, de un hambre empezada en año normal ≤ 15 %", buf,
             share <= 0.15 ? "cumple" : "NO CUMPLE");
    }
    {
        std::snprintf(buf, sizeof buf, "%d castros; peor caída tras dos malas %+.0f %% (%d veces)", sunk, worst_fall, two_bad_n);
        line("PE12", "castros bajo la mitad tras una crisis: 0; peor caída tras dos malas ≤ 25 %", buf,
             sunk == 0 && worst_fall >= -25.0 ? "cumple" : "NO CUMPLE");
    }
    if (pe13) {
        const double base = bad_excess(runs);
        const double with = bad_excess(players);
        int orders = 0;
        for (const Run& r : players) orders += r.orders;
        std::snprintf(buf, sizeof buf, "%.1f frente a %.1f (%.2f ×; %.0f órdenes por partida)", with, base, base > 0 ? with / base : 0.0,
                      static_cast<double>(orders) / seeds);
        line("PE13", "el jugador que prevé: exceso de muertes de la mala grave ≤ 0,5 × el del castro sin jugador", buf,
             base > 0 && with <= 0.5 * base ? "cumple" : "NO CUMPLE");
    }

    std::printf("\nPor tipo de año (de siega a siega):\n");
    print_causes("normal", normal);
    print_causes("escasez", scarce);
    print_causes("mala", bad);
    if (pe13) {
        std::array<Sum, 3> pc{};
        for (const Run& r : players) {
            for (const Year& y : r.years) pc[y.cls].add(y);
        }
        std::printf("Con el jugador que prevé:\n");
        print_causes("normal", pc[kNormalYear]);
        print_causes("mala", pc[kBadYear]);
    }
    std::printf("\nCrecimiento total por partida (%% al año): años 1–%d, p10 %.2f · mediana %.2f · p90 %.2f; años %d–%d, p10 %.2f · "
                "mediana %.2f · p90 %.2f\n",
                early, percentile(g_early, 0.1), percentile(g_early, 0.5), percentile(g_early, 0.9), early + 1, years,
                percentile(g_late, 0.1), percentile(g_late, 0.5), percentile(g_late, 0.9));
    {
        double gm = 0, bm = 0;
        for (const int g : gaps) gm += g;
        for (const int g : bad_gaps) bm += g;
        std::printf("Entre dos años de crisis (escasez o mala): %.1f años de media; entre dos malas: %.1f (p10 %.0f, p90 %.0f)\n",
                    gaps.empty() ? 0.0 : gm / static_cast<double>(gaps.size()), bad_gaps.empty() ? 0.0 : bm / static_cast<double>(bad_gaps.size()),
                    percentile(std::vector<double>(bad_gaps.begin(), bad_gaps.end()), 0.1),
                    percentile(std::vector<double>(bad_gaps.begin(), bad_gaps.end()), 0.9));
    }
    std::printf("Muertes de hambre en años normales: %d en sus 3 primeros años, %d tras un año de crisis, %d en los demás "
                "(personas-día con hambre larga: %.0f, %.0f, %.0f)\n",
                hn_first, hn_after, hn_rest, hpd_first, hpd_after, hpd_rest);
    if (two_bad_n > 0) {
        std::printf("Dos malas seguidas: %d veces; alguna casa se va en %d; la gente cambia %+.0f %% de mediana (peor %+.0f %%)\n", two_bad_n,
                    two_bad_left, percentile(two_bad_change, 0.5), percentile(two_bad_change, 0.0));
    }
    std::printf("\n%d cumplen, %d avisos, %d no cumplen.\n", ok, warns, fails);
    return check && fails > 0 ? 1 : 0;
}

}  // namespace galsim::danger
