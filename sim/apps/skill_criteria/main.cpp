// Criteria of the skills (ADR 0037; Roi's metrics M1-M10, habilidades.md §13):
// plays the founding for several seeds and years and prints each metric that
// this stage can measure, with its target. Exit code 1 with --comprobar if any
// measured metric fails. Doubles are only for the report.
//
//   galsim_skill_criteria [--semillas 20] [--anios 50] [--datos data] [--comprobar]
//                         [--practica] [--coste]
//
// --practica prints the mean practice hours a year by skill and age group
// (to calibrate the "inicio" hours of P177); --coste plays each seed again
// without the skills and compares the time.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/scenario.hpp"
#include "galsim/skills.hpp"

namespace {

using namespace galsim;

double as_double(Fixed f) { return f.to_double(); }

struct Mean {
    double sum = 0;
    double weight = 0;
    void add(double value, double w) {
        sum += value * w;
        weight += w;
    }
    double value() const { return weight > 0 ? sum / weight : 0; }
};

std::size_t group_of(const Person& p, std::int64_t age) {
    const bool adult = age >= 16;
    return p.sex == Sex::Female ? (adult ? 2U : 0U) : (adult ? 3U : 1U);
}

double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 20;
    int years = 50;
    bool check = false;
    bool practice_report = false;
    bool cost = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else if (arg == "--practica") {
            practice_report = true;
        } else if (arg == "--coste") {
            cost = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_skill_criteria [--semillas N] [--anios N] [--datos carpeta] [--comprobar] "
                         "[--practica] [--coste]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    years = std::max(years, 1);

    // M1: years from the starting age to level 6, for people born in the game
    // who learned at least half of it beside a master of their family.
    std::map<std::size_t, std::vector<double>> m1;
    // M1 domestic (P222, habilidades.md §13 bis.4): years from the starting
    // age to level 4, without the master condition, by sex (0 women, 1 men);
    // only the women's (who do the task by custom) is checked.
    std::map<std::size_t, std::array<std::vector<double>, 2>> m1_home;
    // M2: seeds whose castro, at the end, has someone >= 6 in field, hunting,
    // spinning and building, and 0-3 people >= 9.
    int m2_ok = 0;
    std::map<std::size_t, int> m2_six;
    std::map<std::size_t, int> m2_nine_by_skill;
    int m2_nine = 0;
    int m2_ten = 0;
    // M3: hunting yield (level x body) by age band of 5 years, weighted by hours.
    std::map<int, Mean> m3;
    // M4: seeds where every day someone heals (>= 4) or learns to heal (practised this year).
    int m4_ok = 0;
    // M6: among those born in the game who reach 6 in healing, share who learned mostly in the family.
    int m6_total = 0;
    int m6_family = 0;
    // M8: field yield factor weighted by hours of field practice.
    Mean m8;
    // Practice hours a year by skill and group.
    std::vector<std::array<double, 4>> hours(skill_code::kFixedSkills);
    std::vector<std::array<double, 4>> person_days(skill_code::kFixedSkills);
    double skills_seconds = 0;
    double plain_seconds = 0;
    std::int64_t tracked_days = 0;

    for (int seed = 1; seed <= seeds; ++seed) {
        const auto t0 = std::chrono::steady_clock::now();
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!setup) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 2;
        }
        World& world = *setup.world;
        const SkillsSystem& skills = *setup.skills;
        const AgendaData& agenda = setup.agenda->data();
        const SettlementId castro = setup.founded;
        const std::int64_t start = setup.start_day;
        struct Learnt {
            double family = 0;
            double total = 0;
            bool reached = false;
            bool reached4 = false;
        };
        std::map<std::pair<PersonId, std::size_t>, Learnt> learnt;
        bool every_day_heals = true;
        for (std::int64_t day = 0; day < static_cast<std::int64_t>(years) * kDaysPerYear; ++day) {
            world.step_days(1);
            const std::int64_t today = world.days_elapsed();
            const std::span<const Person> all = world.people().all();
            bool heals = false;
            for (const PersonId id : world.people().living()) {
                const Person& p = all[id - 1];
                if (p.home != castro) continue;
                ++tracked_days;
                const std::int64_t age = People::age_years(p, today);
                for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
                    if (age >= skills.data().skills[k].start_age) person_days[k][group_of(p, age)] += 1;
                }
                const std::int32_t h = skills.level(id, skill_code::kHealing);
                if (h >= 4 || (h >= 1 && skills.last_practice(id, skill_code::kHealing) >= today - kDaysPerYear)) {
                    heals = true;
                }
            }
            every_day_heals = every_day_heals && heals;
            for (const SkillsSystem::Practice& pr : skills.today()) {
                const Person& p = all[pr.person - 1];
                const std::int64_t age = People::age_years(p, today);
                const double h = as_double(pr.hours);
                hours[pr.skill][group_of(p, age)] += h;
                if (pr.skill == skill_code::kField) m8.add(as_double(skills.yield_factor(pr.person, pr.skill)), h);
                if (pr.skill == skill_code::kHunting) {
                    // The body of a hunter: strength and dexterity alike (habilidades.md §10, "mixto").
                    const double body = (as_double(agenda.capacity_for(age, Effort::Dexterity)) +
                                         as_double(agenda.capacity_for(age, Effort::Strength))) / 2;
                    m3[static_cast<int>(age / 5) * 5].add(as_double(skills.yield_factor(pr.person, pr.skill)) * body, h);
                }
                if (p.birth_day <= start) continue;
                Learnt& l = learnt[{pr.person, pr.skill}];
                const double eff = as_double(pr.effective);
                l.total += eff;
                if (pr.teacher != kNobody && pr.family) l.family += eff;
                if (!l.reached4 && skills.level(pr.person, pr.skill) >= 4) {
                    l.reached4 = true;
                    if (pr.skill == skill_code::kSpinning || pr.skill == skill_code::kCooking) {
                        const double from = static_cast<double>(skills.data().skills[pr.skill].start_age);
                        m1_home[pr.skill][p.sex == Sex::Female ? 0U : 1U].push_back(static_cast<double>(age) - from);
                    }
                }
                if (!l.reached && skills.level(pr.person, pr.skill) >= 6) {
                    l.reached = true;
                    const bool family = l.family * 2 >= l.total;
                    if (family) {
                        const double from = static_cast<double>(skills.data().skills[pr.skill].start_age);
                        m1[pr.skill].push_back(static_cast<double>(age) - from);
                    }
                    if (pr.skill == skill_code::kHealing) {
                        ++m6_total;
                        if (family) ++m6_family;
                    }
                }
            }
        }
        m4_ok += every_day_heals ? 1 : 0;
        // M2 at the end.
        std::map<std::size_t, int> six;
        int nine = 0;
        for (const PersonId id : world.people().living()) {
            if (world.people().all()[id - 1].home != castro) continue;
            int best = 0;
            for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
                const std::int32_t level = skills.level(id, k);
                if (level >= 6) ++six[k];
                if (level >= 9) ++m2_nine_by_skill[k];
                best = std::max(best, level);
                if (level >= 10) ++m2_ten;
            }
            if (best >= 9) ++nine;
        }
        for (const auto& [k, n] : six) m2_six[k] += n > 0 ? 1 : 0;
        m2_nine += nine;
        const bool ok2 = six[skill_code::kField] > 0 && six[skill_code::kHunting] > 0 && six[skill_code::kSpinning] > 0 &&
                         six[skill_code::kBuilding] > 0 && nine <= 3;
        m2_ok += ok2 ? 1 : 0;
        (void)t0;
        if (cost) {
            // The same game straight, with and without the skills, without
            // the measuring of this tool.
            for (const bool on : {true, false}) {
                const auto t1 = std::chrono::steady_clock::now();
                FoundingOptions options;
                options.skills = on;
                FoundingSetup plain = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
                plain.world->step_days(static_cast<std::int64_t>(years) * kDaysPerYear);
                (on ? skills_seconds : plain_seconds) +=
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
            }
        }
    }

    const SkillsData& data = [&]() -> const SkillsData& {
        static FoundingSetup once = create_founding(1, from_bce(300), data_dir);
        return once.skills->data();
    }();
    int failed = 0;
    const auto verdict = [&](bool ok) {
        if (!ok) ++failed;
        return ok ? "cumple" : "NO CUMPLE";
    };
    std::printf("Criterios de las habilidades (%d semillas, %d anios desde la salida)\n", seeds, years);

    std::printf("M1  Anios desde la edad de inicio hasta el nivel 6 con maestro de la familia (mediana, nacidos en la partida)\n");
    struct Range {
        std::size_t skill;
        double lo;
        double hi;
    };
    // Targets of habilidades.md §13 (M1) at level 6 for the skills the agenda
    // teaches: weaving (3-8), wood and healing. The domestic side (spinning,
    // grinding and cooking) is measured at level 4 below (P222): grinding
    // (difficulty 2) cannot teach level 6 quickly by P127.
    for (const Range r : {Range{skill_code::kSpinning, 3, 8}, Range{skill_code::kWood, 3, 8},
                          Range{skill_code::kHealing, 3, 10}}) {
        const std::vector<double>& v = m1[r.skill];
        const double med = median(v);
        const bool ok = med >= r.lo && med <= r.hi;
        std::printf("    %-18s %5.1f anios (n = %zu; objetivo %.0f-%.0f)  %s\n", data.skills[r.skill].name.c_str(), med,
                    v.size(), r.lo, r.hi, v.empty() ? "sin casos: no medible" : verdict(ok));
    }
    for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
        if (k == skill_code::kSpinning || k == skill_code::kWood || k == skill_code::kHealing) continue;
        if (m1[k].empty()) continue;
        std::printf("    %-18s %5.1f anios (n = %zu; sin objetivo)\n", data.skills[k].name.c_str(), median(m1[k]), m1[k].size());
    }

    std::printf("M1  Domestico: anios desde la edad de inicio hasta el nivel 4, sin condicion de maestro (mediana; P222)\n");
    for (const Range r : {Range{skill_code::kSpinning, 1, 4}, Range{skill_code::kCooking, 1, 5}}) {
        const std::vector<double>& women = m1_home[r.skill][0];
        const std::vector<double>& men = m1_home[r.skill][1];
        const double med = median(women);
        const bool ok = med >= r.lo && med <= r.hi;
        std::printf("    %-18s mujeres %4.1f anios (n = %zu; objetivo %.0f-%.0f)  %s; hombres %4.1f (n = %zu; sin objetivo)\n",
                    data.skills[r.skill].name.c_str(), med, women.size(), r.lo, r.hi,
                    women.empty() ? "sin casos: no medible" : verdict(ok), median(men), men.size());
    }

    std::printf("M2  Al final: alguien >= 6 en campo, caza, hilar y construccion y de 0 a 3 personas >= 9\n");
    std::printf("    semillas que cumplen: %d de %d (objetivo >= 80 %%)  %s\n", m2_ok, seeds,
                verdict(m2_ok * 100 >= 80 * seeds));
    std::printf("    castros con alguien >= 6:");
    for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) std::printf(" %s %d", data.skills[k].id.c_str(), m2_six[k]);
    std::printf("\n    personas >= 9 por castro: %.2f; niveles 10 (suma): %d; niveles >= 9 por oficio (suma):",
                static_cast<double>(m2_nine) / seeds, m2_ten);
    for (const auto& [k, n] : m2_nine_by_skill) std::printf(" %s %d", data.skills[k].id.c_str(), n);
    std::printf("\n");

    std::printf("M3  Rendimiento de la caza por edad (nivel x cuerpo, ponderado por horas)\n");
    double peak = 0;
    int peak_age = 0;
    for (const auto& [age, mean] : m3) {
        if (mean.weight < 50) continue;
        if (mean.value() > peak) {
            peak = mean.value();
            peak_age = age;
        }
    }
    bool keeps = true;
    for (const auto& [age, mean] : m3) {
        if (mean.weight < 50) continue;
        std::printf("    %2d-%2d: %.3f (%.0f h)\n", age, age + 4, mean.value(), mean.weight);
        if (age >= peak_age && age + 4 <= 56 && mean.value() < 0.89 * peak) keeps = false;
    }
    std::printf("    maximo a los %d-%d (objetivo entre 30 y 45)  %s\n", peak_age, peak_age + 4,
                verdict(peak_age >= 30 && peak_age + 4 <= 49));
    std::printf("    >= 89 %% del maximo hasta los 56  %s\n", verdict(keeps));

    std::printf("M4  Todos los dias alguien cura (>= 4) o aprende (practico este anio): %d de %d semillas (objetivo >= 95 %%)  %s\n",
                m4_ok, seeds, verdict(m4_ok * 100 >= 95 * seeds));
    std::printf("M5  Saber perdido en el metal: fuera de esta etapa (ninguna actividad de la agenda forja)\n");
    std::printf("M6  Curar: de %d que llegan a 6, %d aprendieron sobre todo en la familia (objetivo >= 50 %%)  %s\n", m6_total,
                m6_family, m6_total == 0 ? "sin casos: no medible" : verdict(m6_family * 2 >= m6_total));
    std::printf("    (metal y alfareria: fuera, sin actividad; franjas de aprendices: fuera, sin aprendizajes decididos)\n");
    std::printf("M7  Variedad de ventajas: fuera de esta etapa (sin ventajas)\n");
    std::printf("M8  Factor de rendimiento en campo ponderado por horas: %.3f (objetivo 0,95-1,05)  %s\n", m8.value(),
                verdict(m8.value() >= 0.95 && m8.value() <= 1.05));
    std::printf("    (los criterios C1-C9 de la comida: galsim_food_criteria --comprobar)\n");
    if (cost) {
        std::printf("M9  Coste: la partida con habilidades %.2f s y sin ellas %.2f s (%.0f %% mas); %.3f us por persona "
                    "y dia del castro\n",
                    skills_seconds, plain_seconds,
                    plain_seconds > 0 ? 100.0 * (skills_seconds - plain_seconds) / plain_seconds : 0.0,
                    tracked_days > 0 ? 1e6 * (skills_seconds - plain_seconds) / static_cast<double>(tracked_days) : 0.0);
    } else {
        std::printf("M9  Coste: con --coste (juega cada semilla con y sin habilidades y compara)\n");
    }
    std::printf("    (ningun recorrido de todos los vivos por persona; la prueba de 15 000 personas no las enciende: "
                "ctest -L lento)\n");
    std::printf("M10 Ficha en 12 lineas o menos: la comprueba test_text_game; avisos de subida en el parte: fuera\n");

    if (practice_report) {
        std::printf("\nHoras de practica al anio por persona desde la edad de inicio (nina, nino, mujer, hombre)\n");
        for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
            std::printf("  %-18s", data.skills[k].id.c_str());
            for (std::size_t g = 0; g < 4; ++g) {
                std::printf(" %7.0f", person_days[k][g] > 0 ? hours[k][g] * kDaysPerYear / person_days[k][g] : 0.0);
            }
            std::printf("\n");
        }
    }
    return check && failed > 0 ? 1 : 0;
}
