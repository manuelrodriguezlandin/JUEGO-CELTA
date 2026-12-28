// Criteria of the minimal food (ADR 0031; Roi's C1-C9 of
// docs/diseno/un-ano-en-castrolandin.md §3.7.1, P105-P113): plays the founding
// for many seeds, with the year class or the food norms forced when a
// criterion compares two situations (pairs of seeds: the same seed with and
// without the change), and prints each criterion with what was measured.
// Exit code 1 with --comprobar if a criterion that can be measured fails.
// Doubles are only for the report: the simulation itself is untouched.
//
//   galsim_food_criteria [--semillas 200] [--pares 500] [--datos data] [--comprobar]
//                        [--solo C1,C3...] [--detalle SEMILLA]

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"

namespace {

using namespace galsim;
using namespace galsim::food_code;

struct Norm {
    std::uint32_t kind = 0;
    std::array<std::int64_t, 3> params{};
};

struct RunOptions {
    std::uint8_t year_class = kAnyYear;
    std::uint32_t events = 0;
    std::vector<Norm> norms;
    int years = 1;
};

struct Violations {
    std::int64_t negative = 0;
    std::int64_t ledger = 0;
    std::int64_t seed_without_shortage = 0;
    std::int64_t child_hunger_death_normal = 0;
    std::int64_t hunger_with_reserve = 0;
    std::int64_t hunger_death_without_long = 0;
    std::int64_t total() const {
        return negative + ledger + seed_without_shortage + child_hunger_death_normal + hunger_with_reserve +
               hunger_death_without_long;
    }
};

struct RunResult {
    bool ok = false;
    std::uint8_t year_class = kNormalYear;
    // Year 1 (365 days from the arrival).
    std::int64_t produced = 0;
    std::int64_t need = 0;
    std::int64_t person_days = 0;
    std::int64_t eaten = 0;
    std::int64_t eaten_acorns = 0;
    std::int64_t lost = 0;
    double mean_stores = 0;
    double weeks_end = 0;
    std::int64_t seed_end_g = 0;
    std::int64_t eaten_to_harvest = 0;
    int long_hunger_people = 0;
    int hunger_deaths = 0;
    bool shortage = false;
    // From the threshing of year 1 to that of year 2 (P110).
    int deaths_window = 0;
    int deaths_window_vulnerable = 0;
    int deaths_window_hunger = 0;  // of deaths_window: long hunger (C3c by cause)
    int deaths_window_chest = 0;   // of deaths_window: mal de pecho
    double work_apr_jul_y2 = 0;
    Violations v;
};

std::int64_t stores_of(const std::vector<HouseFood>& houses) {
    std::int64_t s = 0;
    for (const HouseFood& h : houses) s += h.food + h.acorns + h.reserve;
    return s;
}

bool g_construction = true;  // --sin-obras
bool g_skills = true;        // --sin-habilidades
bool g_needs = true;  // --sin-necesidades: without rest, cold and health (ADR 0047, 0049), to compare
bool g_zones = true;  // --sin-zonas: the castro without the zones (ADR 0059), to compare
bool g_mountain = false;  // --monte: the mountain that comes back on (ADR 0075, MV17)

RunResult run(std::uint64_t seed, const RunOptions& opts, const std::string& data_dir, bool detail = false) {
    RunResult r;
    FoundingOptions fo;
    fo.agenda = true;
    fo.zones = g_zones;
    fo.mountain = g_mountain;
    fo.needs = g_needs;
    fo.construction = g_construction;
    fo.skills = g_skills;
    fo.forced_first_year = opts.year_class;
    fo.forced_first_events = opts.events;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir, fo);
    if (!setup || setup.food == nullptr) return r;
    World& world = *setup.world;
    const FoodSystem& food = *setup.food;
    const FoodParams& p = food.data().params;
    const SettlementId castro = setup.founded;
    const std::int64_t start = world.days_elapsed();
    r.year_class = food.weather().year_class;
    for (const Norm& n : opts.norms) {
        OrderRequest req;
        req.day = start + 1;
        req.kind = kTestFoodNorm;
        req.target = castro;
        req.params = {n.kind, n.params[0], n.params[1], n.params[2]};
        if (world.submit_test_order(req) == kNoOrder) return r;
    }
    const bool plain_normal = opts.norms.empty() && opts.year_class == kNormalYear;
    const std::int64_t to_h1 = (p.day_harvest_winter - world.date().day_of_year + kDaysPerYear) % kDaysPerYear;
    const std::int64_t h1 = start + (to_h1 == 0 ? kDaysPerYear : to_h1);
    const std::int64_t h2 = h1 + kDaysPerYear;
    const std::int64_t end1 = start + kDaysPerYear;
    const std::int64_t last = start + static_cast<std::int64_t>(opts.years) * kDaysPerYear;
    std::map<PersonId, std::int32_t> hunger_before;
    std::set<PersonId> long_hunger;
    std::int64_t last_shortage = INT64_MIN / 2;
    double stores_sum = 0;
    double work_sum = 0;
    std::int64_t work_n = 0;
    const DemographySystem& demo = *setup.demography;
    (void)demo;
    for (std::int64_t day = start + 1; day <= last; ++day) {
        world.step_days(1);
        const std::vector<HouseFood> houses = food.houses(world, castro);
        const FoodLedger& l = *food.ledger(castro);
        const std::int64_t stores = stores_of(houses);
        if (stores != l.stores()) ++r.v.ledger;
        for (const HouseFood& h : houses) {
            bool negative = h.food < 0 || h.acorns < 0 || h.reserve < 0;
            for (const std::int64_t g : h.seed_g) negative = negative || g < 0;
            if (negative) ++r.v.negative;
            for (const PersonId id : h.members) {
                const std::int32_t now = food.hunger_of(id);
                const auto it = hunger_before.find(id);
                if (it != hunger_before.end() && now > it->second && h.weeks_x10() > 20 && h.ration_pct == 100) {
                    ++r.v.hunger_with_reserve;
                }
                hunger_before[id] = now;
                if (day <= end1 && now >= p.hunger_long_days) long_hunger.insert(id);
                if (day > end1 + 0 && day <= end1 + kDaysPerYear) {
                    const Date d = date_from_days(world.config().start_year, day);
                    const std::int32_t m = month_of(d.day_of_year);
                    if (m >= 3 && m <= 6 &&
                        People::age_years(world.people().all()[id - 1], day) >= 16) {
                        work_sum += food.work_factor(id).to_double();
                        ++work_n;
                    }
                }
            }
        }
        for (const Event& e : world.events().between(day, day)) {
            if (e.kind == event_kind::kFoodShortage && e.object == castro) {
                last_shortage = day;
                if (day <= end1) r.shortage = true;
            } else if (e.kind == event_kind::kSeedEaten && e.object == castro) {
                if (day - last_shortage >= p.days_between_shortages) ++r.v.seed_without_shortage;
            } else if (e.kind == event_kind::kDeath) {
                const Person& dead = world.people().all()[e.subject - 1];
                if (dead.home != castro) continue;
                const std::int64_t age = People::age_years(dead, day);
                if (e.value == death_cause::kHunger) {
                    if (day <= end1) ++r.hunger_deaths;
                    if (food.hunger_of(e.subject) < p.hunger_long_days) ++r.v.hunger_death_without_long;
                    if (plain_normal && age < p.hunger_child_age && day <= end1) ++r.v.child_hunger_death_normal;
                }
                if (day > h1 && day <= h2) {
                    ++r.deaths_window;
                    if (e.value == death_cause::kHunger) ++r.deaths_window_hunger;
                    if (e.value == death_cause::kRespiratory) ++r.deaths_window_chest;
                    if (age < p.hunger_child_age || age >= p.hunger_elder_age) ++r.deaths_window_vulnerable;
                }
            }
        }
        if (day <= end1) stores_sum += static_cast<double>(stores);
        if (day == h1) r.eaten_to_harvest = l.eaten + l.eaten_seed;
        if (detail && (day - start) % 30 == 0) {
            std::printf("día %3lld (%s): reservas %lld kcal; necesidad acumulada %lld\n",
                        static_cast<long long>(day - start), format_date_es(world.date()).c_str(),
                        static_cast<long long>(stores), static_cast<long long>(l.need));
            for (const HouseFood& h : houses) {
                std::printf("   casa %4u: %2zu personas, %5.1f semanas (bellota %4.1f), simiente %6.1f kg, campo %4.2f ha, "
                            "hambre máx %d, ración %d%%\n",
                            h.house, h.members.size(), static_cast<double>(h.weeks_x10()) / 10.0,
                            h.need_day > 0 ? static_cast<double>(h.acorns) / static_cast<double>(h.need_day * 7) : 0.0,
                            static_cast<double>(h.seed_g[0] + h.seed_g[1] + h.seed_g[2] + h.seed_g[3] + h.seed_g[4]) / 1000.0,
                            static_cast<double>(h.area_m2[0] + h.area_m2[1] + h.area_m2[2] + h.area_m2[3] + h.area_m2[4]) / 10000.0,
                            h.max_hunger, h.ration_pct);
            }
        }
        if (day == end1) {
            r.produced = l.harvested + l.milk + l.meat + l.acorns_gathered;
            r.need = l.need;
            r.person_days = l.person_days;
            r.eaten = l.eaten;
            r.eaten_acorns = l.eaten_acorns;
            r.lost = l.lost_storage;
            std::int64_t weekly = 0;
            for (const HouseFood& h : houses) {
                weekly += h.need_day * 7;
                for (const std::int64_t g : h.seed_g) r.seed_end_g += g;
            }
            r.weeks_end = weekly > 0 ? static_cast<double>(stores) / static_cast<double>(weekly) : 0.0;
            r.mean_stores = stores_sum / static_cast<double>(kDaysPerYear);
            r.long_hunger_people = static_cast<int>(long_hunger.size());
        }
    }
    r.work_apr_jul_y2 = work_n > 0 ? work_sum / static_cast<double>(work_n) : 0.0;
    r.ok = true;
    return r;
}

struct Line {
    std::string id;
    std::string text;
    std::string measured;
    bool measurable = true;
    bool met = true;
    bool known = false;  // a known failure (P610): shown as such, not counted by --comprobar
};

double pct(double num, double den) { return den > 0 ? 100.0 * num / den : 0.0; }

std::string fmt(const char* f, double a, double b = 0, double c = 0) {
    char buf[256];
    std::snprintf(buf, sizeof buf, f, a, b, c);
    return buf;
}

struct OptionCase {
    const char* name;
    Norm norm;
    int expected;  // +1 more weeks, -1 fewer, 0 not judged
};

}  // namespace

namespace galsim::danger {
int run(int argc, char** argv);  // danger.cpp: --peligro (P1829)
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--peligro") return galsim::danger::run(argc, argv);
    }
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 200;
    int pairs = 500;
    bool check = false;
    std::string only;
    long detail = -1;
    std::uint8_t detail_class = kAnyYear;
    bool hunt = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--pares" && i + 1 < argc) {
            pairs = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--sin-necesidades") {
            g_needs = false;
        } else if (arg == "--sin-obras") {
            g_construction = false;
        } else if (arg == "--sin-habilidades") {
            g_skills = false;
        } else if (arg == "--sin-zonas") {
            g_zones = false;
        } else if (arg == "--monte") {
            g_mountain = true;
        } else if (arg == "--solo" && i + 1 < argc) {
            only = argv[++i];
        } else if (arg == "--detalle" && i + 1 < argc) {
            detail = std::atol(argv[++i]);
        } else if (arg == "--tipo" && i + 1 < argc) {
            const std::string_view t = argv[++i];
            detail_class = t == "normal" ? kNormalYear : t == "escasez" ? kScarceYear : t == "malo" ? kBadYear : kAnyYear;
        } else if (arg == "--buscar-hambre") {
            hunt = true;
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_food_criteria [--semillas N] [--pares N] [--datos carpeta] [--solo C1,C2...] "
                         "[--detalle SEMILLA] [--comprobar]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = 1;
    if (pairs < 1) pairs = 1;
    if (detail >= 0) {
        RunOptions o;
        o.years = 2;
        o.year_class = detail_class;
        const RunResult r = run(static_cast<std::uint64_t>(detail), o, data_dir, true);
        std::printf("tipo de año %d; semanas a fin de año %.1f; muertes de hambre %d; dilema 1 %s\n", r.year_class,
                    r.weeks_end, r.hunger_deaths, r.shortage ? "sí" : "no");
        return r.ok ? 0 : 2;
    }
    if (hunt) {
        RunOptions o;
        o.year_class = detail_class;
        for (int s = 1; s <= seeds; ++s) {
            const RunResult r = run(static_cast<std::uint64_t>(s), o, data_dir);
            if (r.long_hunger_people > 0 || r.hunger_deaths > 0) {
                std::printf("semilla %d: %d con hambre larga, %d muertes de hambre, %.1f semanas al final\n", s,
                            r.long_hunger_people, r.hunger_deaths, r.weeks_end);
            }
        }
        return 0;
    }
    const auto wanted = [&](const char* id) { return only.empty() || only.find(id) != std::string::npos; };
    std::vector<Line> lines;
    Violations total_v;
    const auto add_v = [&](const Violations& v) {
        total_v.negative += v.negative;
        total_v.ledger += v.ledger;
        total_v.seed_without_shortage += v.seed_without_shortage;
        total_v.child_hunger_death_normal += v.child_hunger_death_normal;
        total_v.hunger_with_reserve += v.hunger_with_reserve;
        total_v.hunger_death_without_long += v.hunger_death_without_long;
    };
    const auto fail_setup = [&](std::uint64_t seed) {
        std::fprintf(stderr, "semilla %llu: no se pudo crear la partida\n", static_cast<unsigned long long>(seed));
        std::exit(2);
    };

    // C1 and C6a: forced normal year, no orders. Also the baseline of C5 and C7.
    std::vector<RunResult> normal(static_cast<std::size_t>(seeds));
    const bool need_normal = wanted("C1") || wanted("C5") || wanted("C6") || wanted("C7") || wanted("C9");
    if (need_normal) {
        RunOptions o;
        o.year_class = kNormalYear;
        for (int s = 1; s <= seeds; ++s) {
            normal[static_cast<std::size_t>(s - 1)] = run(static_cast<std::uint64_t>(s), o, data_dir);
            if (!normal[static_cast<std::size_t>(s - 1)].ok) fail_setup(static_cast<std::uint64_t>(s));
            add_v(normal[static_cast<std::size_t>(s - 1)].v);
        }
    }
    if (wanted("C1")) {
        double ratio = 0, weeks = 0, acorn = 0;
        int no_long = 0;
        for (const RunResult& r : normal) {
            ratio += static_cast<double>(r.produced) / static_cast<double>(r.need);
            weeks += r.weeks_end;
            acorn += static_cast<double>(r.eaten_acorns) / static_cast<double>(r.eaten);
            if (r.long_hunger_people == 0) ++no_long;
        }
        const double n = static_cast<double>(seeds);
        ratio /= n;
        weeks /= n;
        acorn = 100.0 * acorn / n;
        const double nl = pct(no_long, n);
        lines.push_back({"C1a", "año normal: producida ÷ necesaria entre 0,85 y 1,05", fmt("%.3f", ratio), true,
                         ratio >= 0.85 && ratio <= 1.05});
        lines.push_back({"C1b", "año normal: semanas de reserva medias a fin de año, 10–18", fmt("%.1f semanas", weeks),
                         true, weeks >= 10 && weeks <= 18});
        lines.push_back({"C1c", "año normal: bellota en la energía comida, 5–25 %", fmt("%.1f %%", acorn), true,
                         acorn >= 5 && acorn <= 25});
        lines.push_back({"C1d", "año normal: nadie con hambre larga en ≥ 95 % de las semillas", fmt("%.1f %%", nl), true,
                         nl >= 95});
    }
    if (wanted("C6")) {
        double loss = 0;
        for (const RunResult& r : normal) loss += r.mean_stores > 0 ? static_cast<double>(r.lost) / r.mean_stores : 0;
        loss = 100.0 * loss / static_cast<double>(seeds);
        lines.push_back({"C6a", "año normal: pérdidas del año ÷ reserva media, 10–14 %", fmt("%.1f %%", loss), true,
                         loss >= 10 && loss <= 14});
        lines.push_back({"C6b", "grano húmedo (dilema 2): pierde 1,7–2,3 veces más y la opción a deja más grano",
                         "PENDIENTE: el dilema 2 y el lote húmedo (P108) llegan con los dilemas", false, true});
    }

    // C2: drawn weather, no orders.
    if (wanted("C2")) {
        int few_deaths = 0, shortage = 0;
        RunOptions o;
        for (int s = 1; s <= seeds; ++s) {
            const RunResult r = run(static_cast<std::uint64_t>(s), o, data_dir);
            if (!r.ok) fail_setup(static_cast<std::uint64_t>(s));
            add_v(r.v);
            if (r.hunger_deaths <= 1) ++few_deaths;
            if (r.shortage) ++shortage;
        }
        const double a = pct(few_deaths, seeds), b = pct(shortage, seeds);
        lines.push_back({"C2a", "tiempo sorteado: 0–1 muertes con hambre larga en ≥ 95 % de las semillas",
                         fmt("%.1f %%", a), true, a >= 95});
        lines.push_back({"C2b", "tiempo sorteado: partidas con dilema 1, 40–80 %", fmt("%.1f %%", b), true,
                         b >= 40 && b <= 80});
    }

    // C3 and C4: pairs, two years, bad / scarce vs normal.
    if (wanted("C3") || wanted("C4")) {
        std::int64_t d_normal = 0, d_bad = 0, d_scarce = 0, v_normal = 0, v_bad = 0;
        // By cause (hunger, mal de pecho): normal, bad, scarce.
        std::int64_t hunger[3] = {0, 0, 0};
        std::int64_t chest[3] = {0, 0, 0};
        double w_normal = 0, w_bad = 0;
        int acorn_more = 0;
        const auto acorn_share = [](const RunResult& r) {
            return r.eaten > 0 ? static_cast<double>(r.eaten_acorns) / static_cast<double>(r.eaten) : 0.0;
        };
        for (int s = 1; s <= pairs; ++s) {
            RunOptions o;
            o.years = 2;
            o.year_class = kNormalYear;
            const RunResult n = run(static_cast<std::uint64_t>(s), o, data_dir);
            o.year_class = kBadYear;
            const RunResult b = run(static_cast<std::uint64_t>(s), o, data_dir);
            o.year_class = kScarceYear;
            const RunResult c = run(static_cast<std::uint64_t>(s), o, data_dir);
            if (!n.ok || !b.ok || !c.ok) fail_setup(static_cast<std::uint64_t>(s));
            add_v(n.v);
            add_v(b.v);
            add_v(c.v);
            d_normal += n.deaths_window;
            d_bad += b.deaths_window;
            d_scarce += c.deaths_window;
            hunger[0] += n.deaths_window_hunger;
            hunger[1] += b.deaths_window_hunger;
            hunger[2] += c.deaths_window_hunger;
            chest[0] += n.deaths_window_chest;
            chest[1] += b.deaths_window_chest;
            chest[2] += c.deaths_window_chest;
            v_normal += n.deaths_window_vulnerable;
            v_bad += b.deaths_window_vulnerable;
            w_normal += n.work_apr_jul_y2;
            w_bad += b.work_apr_jul_y2;
            if (acorn_share(b) > acorn_share(n)) ++acorn_more;
        }
        const double bad = pct(static_cast<double>(d_bad - d_normal), static_cast<double>(d_normal));
        const double scarce = pct(static_cast<double>(d_scarce - d_normal), static_cast<double>(d_normal));
        const double excess = static_cast<double>(d_bad - d_normal);
        const double vuln = excess > 0 ? pct(static_cast<double>(v_bad - v_normal), excess) : 0.0;
        lines.push_back({"C3a", "año malo frente a normal: +30 a +150 % de muertes (de trilla a trilla)",
                         fmt("%+.1f %% (%.0f frente a %.0f)", bad, static_cast<double>(d_bad), static_cast<double>(d_normal)),
                         true, bad >= 30 && bad <= 150});
        lines.push_back({"C3b", "año malo: ≥ 60 % del exceso en menores de 5 y mayores de 60", fmt("%.1f %%", vuln), true,
                         vuln >= 60});
        {
            const std::int64_t all[3] = {d_normal, d_bad, d_scarce};
            const char* names[3] = {"normal", "malo", "escasez"};
            std::printf("Muertes de trilla a trilla por causa (hambre · mal de pecho · fondo y lo demás):\n");
            for (int k = 0; k < 3; ++k) {
                std::printf("  %-8s %5lld · %5lld · %5lld  (total %lld)\n", names[k], static_cast<long long>(hunger[k]),
                            static_cast<long long>(chest[k]), static_cast<long long>(all[k] - hunger[k] - chest[k]),
                            static_cast<long long>(all[k]));
            }
            for (int k = 1; k < 3; ++k) {
                std::printf("  de más en %-8s: hambre %+lld · mal de pecho %+lld · fondo %+lld\n", names[k],
                            static_cast<long long>(hunger[k] - hunger[0]), static_cast<long long>(chest[k] - chest[0]),
                            static_cast<long long>((all[k] - hunger[k] - chest[k]) - (all[0] - hunger[0] - chest[0])));
            }
        }
        // P610: C3c is the food alone (--sin-necesidades --sin-zonas), 0 to +15 %, a known
        // failure until the drift since 0037 is found; C3d is everything on, 0 to +25 %
        // (hunger with tiredness and mal de pecho on top). Other mixes: shown, not checked.
        if (!g_needs && !g_zones) {
            lines.push_back({"C3c", "comida sola: escasez frente a normal, de 0 a +15 % de muertes (P610)",
                             fmt("%+.1f %%", scarce), true, scarce >= 0 && scarce <= 15, true});
        } else if (g_needs && g_zones) {
            lines.push_back({"C3d", "con todo encendido: escasez frente a normal, de 0 a +25 % de muertes (P610)",
                             fmt("%+.1f %%", scarce), true, scarce >= 0 && scarce <= 25});
        } else {
            lines.push_back({"C3c", "escasez frente a normal con necesidades o zonas solo a medias (C3c pide las dos apagadas, C3d las dos encendidas)",
                             fmt("%+.1f %%", scarce), false});
        }
        const double more = pct(acorn_more, pairs);
        lines.push_back({"C3e", "la bellota pesa más en la energía del año malo que en la del normal en ≥ 80 % de los pares",
                         fmt("%.1f %%", more), true, more >= 80});
        const double work = w_normal > 0 ? 100.0 * (1.0 - w_bad / w_normal) : 0.0;
        lines.push_back({"C4", "año malo: el trabajo de los adultos de abril a julio del año 2 baja un 5–25 %",
                         fmt("%.1f %% (factor de trabajo por hambre; aún no hay horas)", work), true,
                         work >= 5 && work <= 25});
    }

    // C5: ration 90 % and 80 % against full, from the spring assembly.
    if (wanted("C5")) {
        std::array<double, 2> eaten{};
        std::array<int, 2> shortages{};
        int base_shortages = 0;
        const std::array<Norm, 2> norms = {Norm{order_kind::kRationing, {90, 0, 0}}, Norm{order_kind::kRationing, {80, 1, 0}}};
        // The baseline with drawn weather (dilemma 1 needs the bad years too).
        std::vector<RunResult> drawn(static_cast<std::size_t>(seeds));
        for (int s = 1; s <= seeds; ++s) {
            drawn[static_cast<std::size_t>(s - 1)] = run(static_cast<std::uint64_t>(s), RunOptions{}, data_dir);
            if (drawn[static_cast<std::size_t>(s - 1)].shortage) ++base_shortages;
        }
        for (std::size_t k = 0; k < 2; ++k) {
            for (int s = 1; s <= seeds; ++s) {
                RunOptions o;
                o.norms = {norms[k]};
                const RunResult r = run(static_cast<std::uint64_t>(s), o, data_dir);
                if (!r.ok) fail_setup(static_cast<std::uint64_t>(s));
                add_v(r.v);
                const RunResult& base = drawn[static_cast<std::size_t>(s - 1)];
                eaten[k] += base.eaten_to_harvest > 0 ? static_cast<double>(r.eaten_to_harvest) /
                                                            static_cast<double>(base.eaten_to_harvest)
                                                      : 0;
                if (r.shortage) ++shortages[k];
            }
            eaten[k] /= static_cast<double>(seeds);
        }
        const double drop90 = base_shortages > 0 ? pct(base_shortages - shortages[0], base_shortages) : 0;
        const double drop80 = base_shortages > 0 ? pct(base_shortages - shortages[1], base_shortages) : 0;
        lines.push_back({"C5a", "ración 90 %: consumo hasta la siega ÷ el de ración plena, 0,88–0,92",
                         fmt("%.3f", eaten[0]), true, eaten[0] >= 0.88 && eaten[0] <= 0.92});
        lines.push_back({"C5a", "ración 80 %: ídem, 0,78–0,82", fmt("%.3f", eaten[1]), true,
                         eaten[1] >= 0.78 && eaten[1] <= 0.82});
        lines.push_back({"C5b", "el dilema 1 baja ≥ 25 % con el 90 % y ≥ 50 % con el 80 %",
                         fmt("%.1f %% y %.1f %% (de %.0f partidas)", drop90, drop80, base_shortages), true,
                         drop90 >= 25 && drop80 >= 50});
        lines.push_back({"C5c", "ración 80 %: ánimo más bajo en ≥ 90 % de las semillas",
                         "PENDIENTE: el ánimo llega en la segunda etapa", false, true});
    }

    // C7: each food option forced against what the houses would do without you.
    if (wanted("C7")) {
        const std::vector<OptionCase> cases = {
            {"ración prudente (90 %)", {order_kind::kRationing, {90, 0, 0}}, +1},
            {"ración corta (80 %) y más bellota", {order_kind::kRationing, {80, 1, 0}}, +1},
            {"guardar: todo el año y simiente para ampliar (opción a entera)", {order_kind::kHarvestStore, {0, 40, 0}}, 0},
            {"guardar: simiente para ampliar (con banquete)", {order_kind::kHarvestStore, {0, 40, 1}}, -1},
            {"guardar: lo justo sin banquete de fin de siega", {order_kind::kHarvestStore, {0, 0, 0}}, +1},
            {"guardar: reserva para un año malo", {order_kind::kHarvestStore, {8, 0, 1}}, +1},
            {"siembra de invierno: mantener", {order_kind::kWinterSowing, {70, 60, 0}}, +1},
            {"siembra de invierno: más escanda", {order_kind::kWinterSowing, {100, 80, 0}}, 0},
            {"siembra de invierno: más cebada", {order_kind::kWinterSowing, {100, 40, 0}}, 0},
            {"bellota: mucha", {order_kind::kAcornStore, {8, 0, 0}}, +1},
            {"ganado: guardar más", {order_kind::kWinteringStock, {-10, 0, 0}}, -1},
            {"ganado: sacrificar más", {order_kind::kWinteringStock, {10, 0, 0}}, +1},
            {"banquete del solsticio", {order_kind::kSolsticeFeast, {2, 0, 0}}, -1},
            {"siembra de primavera: más mijo", {order_kind::kSpringSowing, {85, 15, 100}}, 0},
            {"siembra de primavera: más habas", {order_kind::kSpringSowing, {60, 40, 100}}, 0},
            {"siembra de primavera: menos campo", {order_kind::kSpringSowing, {76, 24, 75}}, 0},
            {"esfuerzo en la siega: todos los días", {order_kind::kHarvestEffort, {12, 0, 0}}, 0},
            {"esfuerzo en la siega: ninguno", {order_kind::kHarvestEffort, {0, 0, 0}}, 0},
        };
        double best = 0, worst = 0;
        bool all_ok = true;
        for (const OptionCase& c : cases) {
            int right = 0;
            double diff = 0;
            for (int s = 1; s <= seeds; ++s) {
                RunOptions o;
                o.year_class = kNormalYear;
                o.norms = {c.norm};
                const RunResult r = run(static_cast<std::uint64_t>(s), o, data_dir);
                if (!r.ok) fail_setup(static_cast<std::uint64_t>(s));
                add_v(r.v);
                const double d = r.weeks_end - normal[static_cast<std::size_t>(s - 1)].weeks_end;
                diff += d;
                if ((c.expected > 0 && d > 0) || (c.expected < 0 && d < 0)) ++right;
            }
            diff /= static_cast<double>(seeds);
            best = std::max(best, diff);
            worst = std::min(worst, diff);
            const double share = pct(right, seeds);
            const bool met = c.expected == 0 || share >= 80;
            all_ok = all_ok && met;
            lines.push_back({"C7", std::string(c.name) + (c.expected > 0 ? " (sube)" : c.expected < 0 ? " (baja)" : " (sin sentido fijado)"),
                             fmt("%+.2f semanas de media; en el sentido esperado en el %.0f %%", diff, share), c.expected != 0,
                             met});
        }
        lines.push_back({"C7", "entre la opción más prudente y la más gastadora, ≥ 4 semanas",
                         fmt("%.1f semanas", best - worst), true, best - worst >= 4});
    }

    if (wanted("C9")) {
        lines.push_back({"C9", "reserva o simiente negativas", fmt("%.0f casos", static_cast<double>(total_v.negative)), true,
                         total_v.negative == 0});
        lines.push_back({"C9", "descuadre de la cuenta del castro (en enteros)",
                         fmt("%.0f casos", static_cast<double>(total_v.ledger)), true, total_v.ledger == 0});
        lines.push_back({"C9", "simiente comida sin dilema 1 en el registro",
                         fmt("%.0f casos", static_cast<double>(total_v.seed_without_shortage)), true,
                         total_v.seed_without_shortage == 0});
        lines.push_back({"C9", "menor de 5 muerto con hambre larga en año normal sin órdenes",
                         fmt("%.0f casos", static_cast<double>(total_v.child_hunger_death_normal)), true,
                         total_v.child_hunger_death_normal == 0});
        lines.push_back({"C9", "hambre en una casa con más de 2 semanas de reserva y sin ración",
                         fmt("%.0f casos", static_cast<double>(total_v.hunger_with_reserve)), true,
                         total_v.hunger_with_reserve == 0});
        lines.push_back({"C9", "muerte «de hambre» sin hambre larga",
                         fmt("%.0f casos", static_cast<double>(total_v.hunger_death_without_long)), true,
                         total_v.hunger_death_without_long == 0});
        double kcal = 0;
        for (const RunResult& r : normal) kcal += static_cast<double>(r.need) / static_cast<double>(r.person_days);
        kcal /= static_cast<double>(seeds);
        lines.push_back({"C9", "con ración plena, media del castro 2090–2310 kcal por persona y día", fmt("%.0f kcal", kcal),
                         true, kcal >= 2090 && kcal <= 2310});
    }

    bool all = true;
    std::printf("Criterios de la comida (%d semillas, %d pares)\n", seeds, pairs);
    for (const Line& l : lines) {
        const char* mark = !l.measurable ? "  ·  " : l.met ? " OK  " : l.known ? " NO (fallo conocido) " : " NO  ";
        std::printf("%-4s%s%s: %s\n", l.id.c_str(), mark, l.text.c_str(), l.measured.c_str());
        if (l.measurable && !l.met && !l.known) all = false;
    }
    if (check && !all) {
        std::printf("Hay criterios que no se cumplen.\n");
        return 1;
    }
    return 0;
}
