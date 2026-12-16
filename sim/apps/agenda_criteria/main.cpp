// Criteria of the daily agenda (ADR 0026; Roi's P73-P87): plays a year of the
// founding for several seeds and prints each criterion with its measured
// share. Exit code 1 with --comprobar if any criterion fails. Doubles are only
// for the report: the simulation itself is untouched.
//
//   galsim_agenda_criteria [--semillas 20] [--datos data] [--comprobar]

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

namespace {

using namespace galsim;

struct Share {
    std::int64_t total = 0;
    std::int64_t hits = 0;
    void add(bool hit) {
        ++total;
        if (hit) ++hits;
    }
    double percent() const { return total > 0 ? 100.0 * static_cast<double>(hits) / static_cast<double>(total) : 0.0; }
};

struct Criterion {
    const char* text;
    const Share* share;
    double limit;
    bool at_most;  // false: at least
    bool met() const { return at_most ? share->percent() <= limit : share->percent() >= limit; }
};

int code_of(const AgendaData& data, std::string_view id) {
    const Activity* activity = data.find_activity(id);
    if (activity == nullptr) {
        std::fprintf(stderr, "actividad desconocida: %.*s\n", static_cast<int>(id.size()), id.data());
        std::exit(2);
    }
    return static_cast<int>(activity - data.activities.data());
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 20;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr, "uso: galsim_agenda_criteria [--semillas N] [--datos carpeta] [--comprobar]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = 1;

    Share men_grind, men_mind, men_cook, women_grind, carry_60, carry_70, afternoon_carry, july_reap, build;
    Share feast_herding;  // per settlement and feast day: herders >= one per 6 houses
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!setup) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 2;
        }
        World& world = *setup.world;
        const AgendaSystem& agenda = *setup.agenda;
        const AgendaData& data = agenda.data();
        const int grind = code_of(data, "moler");
        const int care = code_of(data, "cuidar");
        const int carry = code_of(data, "acarrear");
        const int herd = code_of(data, "pastorear");
        const int reap = code_of(data, "segar_trillar");
        const int construct = code_of(data, "construir");
        for (int day = 0; day < kDaysPerYear; ++day) {
            world.step_days(1);
            const std::int32_t day_of_year = world.date().day_of_year;
            const std::int32_t month = month_of(day_of_year);
            bool feast = false;
            for (const Feast& f : data.feasts) feast = feast || (f.month == month && f.day == day_of_month(day_of_year));
            const std::int64_t today = world.days_elapsed();
            std::map<SettlementId, std::map<PersonId, bool>> houses;  // settlement -> household -> seen
            std::map<SettlementId, std::int64_t> herders;
            for (const PersonId id : world.people().living()) {
                const Person& p = world.people().all()[id - 1];
                if (p.home == kNoSettlement || agenda.plan(id, 0) == nullptr) continue;
                houses[p.home][agenda.household_of(id)] = true;
                const std::int64_t age = People::age_years(p, today);
                if (age < data.params.work_age) continue;
                const SlotPlan& morning = *agenda.plan(id, 0);
                const SlotPlan& afternoon = *agenda.plan(id, 1);
                const SlotPlan& evening = *agenda.plan(id, 2);
                if (morning.activity == herd) ++herders[p.home];
                if (feast) continue;
                const bool adult = age >= 16 && age < 60;
                if (adult && p.sex == Sex::Male) {
                    men_grind.add(morning.activity == grind);
                    men_mind.add(morning.activity == care);
                    men_cook.add(evening.activity == care);
                }
                if (adult && p.sex == Sex::Female) women_grind.add(morning.activity == grind);
                if (age >= 60) {
                    carry_60.add(morning.activity == carry);
                    carry_60.add(afternoon.activity == carry);
                }
                if (age >= 70) {
                    carry_70.add(morning.activity == carry);
                    carry_70.add(afternoon.activity == carry);
                }
                afternoon_carry.add(afternoon.activity == carry);
                if (adult && month == 6) july_reap.add(afternoon.activity == reap);
                if (adult && p.home == setup.founded && month >= 3 && month <= 5) {
                    build.add(morning.activity == construct);
                    build.add(afternoon.activity == construct);
                }
            }
            if (!feast) continue;
            for (const auto& [settlement, households] : houses) {
                const auto needed = (static_cast<std::int64_t>(households.size()) + 5) / 6;
                feast_herding.add(herders[settlement] >= needed);
            }
        }
    }

    const std::vector<Criterion> criteria = {
        {"Hombres de 16 a 59: mananas moliendo", &men_grind, 5, true},
        {"Hombres de 16 a 59: mananas cuidando", &men_mind, 5, true},
        {"Hombres de 16 a 59: veladas cocinando", &men_cook, 10, true},
        {"Mujeres de 16 a 59: mananas moliendo", &women_grind, 60, true},
        {"Desde 60: franjas de dia acarreando", &carry_60, 15, true},
        {"Desde 70: franjas de dia acarreando", &carry_70, 5, true},
        {"Desde 6: tardes acarreando (ano)", &afternoon_carry, 25, true},
        {"16 a 59: tardes de julio segando o trillando", &july_reap, 50, false},
        {"Castrolandin, abril a junio, 16 a 59: construyendo", &build, 25, false},
        {"Fiestas: castros con un pastor por cada 6 casas", &feast_herding, 100, false},
    };
    int failed = 0;
    std::printf("Criterios de la agenda (%d semillas, un ano desde la salida)\n", seeds);
    for (const Criterion& c : criteria) {
        const bool ok = c.met();
        if (!ok) ++failed;
        std::printf("  %-52s %6.1f %%  (%s %.0f %%)  %s\n", c.text, c.share->percent(), c.at_most ? "<=" : ">=", c.limit,
                    ok ? "cumple" : "NO CUMPLE");
    }
    return check && failed > 0 ? 1 : 0;
}
