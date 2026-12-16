// Criteria of the needs, stage A1 (ADR 0047; contract
// docs/diseno/necesidades-y-persona-contrato.md §10, N1-N12): plays the
// founding of Castrolandín for many seeds (two years, the first one normal),
// with the needs and without them, and with the norm 104 forced to its maximum,
// and prints each criterion with its target. Exit code 1 with --comprobar if
// any fails. Doubles are only for the report.
//
//   galsim_needs_criteria [--semillas 20] [--anios 2] [--datos data] [--comprobar]
//
// What the people of the castro feel is read with a SystemObserver (as the
// profiles do, ADR 0041): right before the needs run each day, the agenda of
// the day and the morning level are those the other systems saw; right after,
// the level at the end of the day. The observer only reads.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/food.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"

namespace {

using namespace galsim;
using Clock = std::chrono::steady_clock;

constexpr std::uint64_t kGoldenWithout = 0x53FEBD2F79C6C133ULL;  // ADR 0043, before the needs
constexpr std::int32_t kOct31 = 303;
constexpr std::int32_t kSkipDays = 30;

struct Line {
    std::string id;
    std::string text;
    std::string measured;
    bool met = true;
};

std::string fmt(const char* f, double a, double b = 0, double c = 0, double d = 0) {
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer), f, a, b, c, d);
    return buffer;
}

double share(double part, double whole) { return whole > 0 ? part / whole : 0; }

// What a run measures.
struct Run {
    // Adults (16+) of Castrolandín, after the first kSkipDays days.
    double adult_days = 0;
    double below15_outside_harvest = 0;
    double days_outside_harvest = 0;
    double below30 = 0;
    std::array<double, 12> evening_sum{};
    std::array<double, 12> evening_n{};
    double factor_sum = 0;  // daytime working slots, first year
    double factor_n = 0;
    std::int64_t twice_exhausted = 0;  // anyone, two days in a row below umbral_agotada
    // N6: November, the same adults and days, as if in a hut or in a shelter.
    double nov_hut = 0;
    double nov_shelter = 0;
    double nov_n = 0;
    // N5: the reaping of the first summer (adults who reap) and 3 days after it.
    double reap_sum = 0;
    double reap_n = 0;
    std::int64_t last_reap = -1;          // day offset of the last reaping day of the first year
    std::vector<double> next_morning;     // mean morning level of the adults after each day offset
    // N7, N8.
    std::uint64_t food_hash = 0;
    double under_roof = 0;
    double hut_hours = 0;
    // N12.
    double needs_seconds = 0;
    double person_days = 0;
};

class Watch final : public SystemObserver {
public:
    Watch(const World& world, const FoundingSetup& setup, std::size_t needs_index, Run& run)
        : world_(world), setup_(setup), needs_index_(needs_index), run_(run) {}

    void before(std::size_t index) override {
        if (index != needs_index_ || setup_.needs == nullptr) return;
        const NeedsSystem& needs = *setup_.needs;
        mornings_.clear();
        const std::int64_t today = world_.days_elapsed();
        first_year_ = today - setup_.start_day < kDaysPerYear;
        for (const PersonId id : world_.people().living()) {
            const NeedsSystem::PersonNeeds* n = needs.person(id);
            if (n == nullptr) continue;
            mornings_.push_back({id, n->rest.to_double()});
            if (!adult(id) || today - setup_.start_day < kSkipDays || !first_year_) continue;
            for (std::size_t s = agenda_code::kMorning; s < agenda_code::kEvening; ++s) {
                const SlotPlan* plan = setup_.agenda->plan(id, s);
                if (plan == nullptr || plan->activity == agenda_code::kRest) continue;
                run_.factor_sum += needs.work_factor(world_, id, s).to_double();
                run_.factor_n += 1;
            }
        }
        start_ = Clock::now();
    }

    void after(std::size_t index) override {
        if (index != needs_index_ || setup_.needs == nullptr) return;
        run_.needs_seconds += std::chrono::duration<double>(Clock::now() - start_).count();
        const NeedsSystem& needs = *setup_.needs;
        const NeedsData& data = needs.data();
        const std::int64_t today = world_.days_elapsed();
        const std::int32_t doy = world_.date().day_of_year;
        const std::int32_t month = month_of(doy);
        const bool counted = today - setup_.start_day >= kSkipDays;
        const bool harvest = doy >= 200 && doy <= 240;
        run_.person_days += static_cast<double>(mornings_.size());
        // The night of a hut and of a shelter this month (N6).
        const auto quality = [&](std::size_t site) {
            const SleepSite& s = data.sites[site];
            const NeedsParams& p = data.params;
            const double felt = data.night_c(month).to_double() + s.shelter_c.to_double() + p.clothes_c.to_double() +
                                (s.bed ? p.bed_c.to_double() : 0);
            const double cold = std::max(0.0, p.comfort_c.to_double() - felt);
            return std::max(p.cold_quality_min.to_double(),
                            s.quality.to_double() * std::max(0.0, 1 - p.cold_quality_k.to_double() * cold));
        };
        const double q_hut = quality(needs_code::kFinishedHut);
        const double q_shelter = quality(needs_code::kShelter);
        const double recovery = data.params.night_recovery.to_double();
        if (month != 10) shadows_.clear();
        bool someone_reaps = false;
        double day_sum = 0;
        double day_n = 0;
        for (const auto& [id, morning] : mornings_) {
            const NeedsSystem::PersonNeeds* n = needs.person(id);
            if (n == nullptr) continue;
            if (n->exhausted_days >= 2) ++run_.twice_exhausted;
            if (!adult(id) || !counted) continue;
            const double evening = n->evening_level.to_double();
            run_.adult_days += 1;
            run_.below30 += evening < 30 ? 1 : 0;
            if (!harvest) {
                run_.days_outside_harvest += 1;
                run_.below15_outside_harvest += evening < 15 ? 1 : 0;
            }
            run_.evening_sum[static_cast<std::size_t>(month)] += evening;
            run_.evening_n[static_cast<std::size_t>(month)] += 1;
            if (month == 10 && first_year_) {
                // Same day's work, two nights (contrafactual): start from the real 1 November.
                auto it = std::find_if(shadows_.begin(), shadows_.end(), [&](const Shadow& s) { return s.id == id; });
                if (it == shadows_.end()) {
                    shadows_.push_back({id, morning, morning});
                    it = shadows_.end() - 1;
                }
                const double day = evening - morning;
                const double e_hut = std::clamp(it->hut + day, 0.0, 100.0);
                const double e_shelter = std::clamp(it->shelter + day, 0.0, 100.0);
                run_.nov_hut += e_hut;
                run_.nov_shelter += e_shelter;
                run_.nov_n += 1;
                it->hut = e_hut + recovery * q_hut * (100 - e_hut);
                it->shelter = e_shelter + recovery * q_shelter * (100 - e_shelter);
            }
            if (first_year_) {
                bool reaps = false;
                for (std::size_t s = agenda_code::kMorning; s < agenda_code::kEvening; ++s) {
                    const SlotPlan* plan = setup_.agenda->plan(id, s);
                    reaps = reaps || (plan != nullptr && plan->activity < setup_.agenda->data().activities.size() &&
                                      setup_.agenda->data().activities[plan->activity].id == "segar_trillar");
                }
                if (reaps) {
                    run_.reap_sum += evening;
                    run_.reap_n += 1;
                    someone_reaps = true;
                }
            }
            day_sum += n->rest.to_double();
            day_n += 1;
        }
        const std::int64_t offset = today - setup_.start_day;
        if (first_year_ && offset >= 0) {
            if (run_.next_morning.size() <= static_cast<std::size_t>(offset)) {
                run_.next_morning.resize(static_cast<std::size_t>(offset) + 1, 0);
            }
            run_.next_morning[static_cast<std::size_t>(offset)] = share(day_sum, day_n);
            if (someone_reaps) run_.last_reap = offset;
        }
    }

private:
    struct Shadow {
        PersonId id;
        double hut;
        double shelter;
    };
    bool adult(PersonId id) const {
        const Person& p = world_.people().all()[id - 1];
        return p.home == setup_.founded && People::age_years(p, world_.days_elapsed()) >= 16;
    }
    const World& world_;
    const FoundingSetup& setup_;
    std::size_t needs_index_;
    Run& run_;
    std::vector<std::pair<PersonId, double>> mornings_;
    std::vector<Shadow> shadows_;
    bool first_year_ = true;
    Clock::time_point start_{};
};

Run play(std::uint64_t seed, const std::string& data_dir, int years, bool needs, bool force104,
         bool food_reads_needs = true) {
    Run r;
    FoundingOptions options;
    options.forced_first_year = food_code::kNormalYear;
    options.needs = needs;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        std::exit(2);
    }
    World& world = *setup.world;
    if (!food_reads_needs) setup.food->set_needs(nullptr);
    if (force104) {
        OrderRequest req;
        req.day = world.days_elapsed() + 1;
        req.kind = kTestFoodNorm;
        req.target = setup.founded;
        req.params = {order_kind::kHarvestEffort, 12, 0, 0};
        if (world.submit_test_order(req) == kNoOrder) std::exit(2);
    }
    std::size_t needs_index = world.system_count();
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == "needs") needs_index = i;
    }
    Watch watch(world, setup, needs_index, r);
    world.set_observer(&watch);
    bool k1_done = false;
    for (std::int64_t d = 0; d < static_cast<std::int64_t>(years) * kDaysPerYear; ++d) {
        world.step_days(1);
        if (!k1_done && world.date().day_of_year == kOct31) {
            k1_done = true;
            double houses = 0;
            double under = 0;
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home != setup.founded || setup.agenda->household_of(id) != id) continue;
                houses += 1;
                const auto* s = setup.construction->person(id);
                under += s != nullptr && s->housing >= build_code::kWithKin ? 1 : 0;
            }
            r.under_roof = share(under, houses);
            for (const auto& w : setup.construction->works()) {
                if (setup.construction->data().works[w.type].cls == build_code::kHouse) r.hut_hours += w.real_hours.to_double();
            }
        }
    }
    world.set_observer(nullptr);
    r.food_hash = setup.food->state_hash();
    return r;
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 20;
    int years = 2;
    bool check = false;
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
        } else {
            std::fprintf(stderr, "uso: galsim_needs_criteria [--semillas N] [--anios N] [--datos carpeta] [--comprobar]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    years = std::max(years, 1);

    Run total;
    Run forced;
    std::int64_t food_same = 0;   // needs on: the food reading them or not (the meals of §4 change nothing)
    std::int64_t chain_same = 0;  // needs on or off: the construction and the agenda in between (see N8)
    double roof_with = 0;
    double roof_without = 0;
    double hours_with = 0;
    double hours_without = 0;
    double after_sum = 0;
    double after_n = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        const auto s = static_cast<std::uint64_t>(seed);
        const Run a = play(s, data_dir, years, true, false);
        const Run off = play(s, data_dir, years, false, false);
        const Run f = play(s, data_dir, 1, true, true);
        const Run blind = play(s, data_dir, years, true, false, false);
        food_same += a.food_hash == blind.food_hash ? 1 : 0;
        chain_same += a.food_hash == off.food_hash ? 1 : 0;
        roof_with += a.under_roof;
        roof_without += off.under_roof;
        hours_with += a.hut_hours;
        hours_without += off.hut_hours;
        total.adult_days += a.adult_days;
        total.below15_outside_harvest += a.below15_outside_harvest;
        total.days_outside_harvest += a.days_outside_harvest;
        total.below30 += a.below30;
        for (std::size_t m = 0; m < 12; ++m) {
            total.evening_sum[m] += a.evening_sum[m];
            total.evening_n[m] += a.evening_n[m];
        }
        total.factor_sum += a.factor_sum;
        total.factor_n += a.factor_n;
        total.twice_exhausted += a.twice_exhausted;
        forced.twice_exhausted += f.twice_exhausted;

        total.nov_hut += a.nov_hut;
        total.nov_shelter += a.nov_shelter;
        total.nov_n += a.nov_n;
        total.needs_seconds += a.needs_seconds;
        total.person_days += a.person_days;
        forced.reap_sum += f.reap_sum;
        forced.reap_n += f.reap_n;
        // The morning of the third day after the last reaping day: the level after day last + 2.
        const auto at = static_cast<std::size_t>(f.last_reap + 2);
        if (f.last_reap >= 0 && at < f.next_morning.size()) {
            after_sum += f.next_morning[at];
            after_n += 1;
        }
    }

    std::vector<Line> lines;
    const double n1 = share(total.below15_outside_harvest, total.days_outside_harvest);
    lines.push_back({"N1", "días de adulto que acaban por debajo de 15, fuera de la siega (días 200-240): <= 0,5 %",
                     fmt("%.2f %% de %.0f", 100 * n1, total.days_outside_harvest), n1 <= 0.005});
    const double n2 = share(total.below30, total.adult_days);
    lines.push_back({"N2", "días de adulto que acaban por debajo de 30: <= 2 %", fmt("%.2f %% de %.0f", 100 * n2, total.adult_days),
                     n2 <= 0.02});
    std::array<double, 12> month_mean{};
    double year_sum = 0;
    double year_n = 0;
    std::string months;
    for (std::size_t m = 0; m < 12; ++m) {
        month_mean[m] = share(total.evening_sum[m], total.evening_n[m]);
        year_sum += total.evening_sum[m];
        year_n += total.evening_n[m];
        months += fmt(m == 0 ? "%.0f" : " %.0f", month_mean[m]);
    }
    const double year_mean = share(year_sum, year_n);
    const double summer = share(total.evening_sum[6] + total.evening_sum[7], total.evening_n[6] + total.evening_n[7]);
    lines.push_back({"N3", "la siega cansa: media de la tarde en julio y agosto entre 40 y 60 y >= 8 por debajo de la del año",
                     fmt("%.1f frente a %.1f del año (meses: ", summer, year_mean) + months + ")",
                     summer >= 40 && summer <= 60 && year_mean - summer >= 8});
    lines.push_back({"N4", "y se recupera: media de septiembre >= 60", fmt("%.1f", month_mean[8]), month_mean[8] >= 60});
    const double reap = share(forced.reap_sum, forced.reap_n);
    const double after = share(after_sum, after_n);
    lines.push_back({"N5", "norma 104 a 12 h: media de la tarde en la siega >= 30 y >= 60 por la mañana 3 días después",
                     fmt("%.1f en la siega; %.1f a los 3 días", reap, after), reap >= 30 && after >= 60});
    const double hut = share(total.nov_hut, total.nov_n);
    const double shelter = share(total.nov_shelter, total.nov_n);
    lines.push_back({"N6", "un abrigo en noviembre descansa peor que una cabaña: tarde >= 5 puntos más baja",
                     fmt("%.1f en el abrigo frente a %.1f en la cabaña (%.1f)", shelter, hut, shelter - hut),
                     hut - shelter >= 5});
    lines.push_back({"N7", "la comida por persona no cambia nada sin persona llevada: huella de la comida igual leyendo o no las necesidades",
                     fmt("%.0f de %.0f semillas iguales (con y sin necesidades del todo: %.0f iguales, por la obra; ver N8)",
                         static_cast<double>(food_same), static_cast<double>(seeds), static_cast<double>(chain_same)),
                     food_same == seeds});
    const double k1_with = 100 * roof_with / seeds;
    const double k1_without = 100 * roof_without / seeds;
    const double k3 = share(hours_with - hours_without, hours_without);
    lines.push_back({"N8", "la construcción no cambia sin querer: casas bajo techo el 31-10 +-2 puntos, horas de cabaña +-5 %",
                     fmt("%.1f %% frente a %.1f %%; horas %+.1f %%", k1_with, k1_without, 100 * k3),
                     std::abs(k1_with - k1_without) <= 2 && std::abs(k3) <= 0.05});
    const double n9 = share(total.factor_sum, total.factor_n);
    lines.push_back({"N9", "factor medio de descanso de los adultos, año normal, sin norma 104: >= 0,99",
                     fmt("%.4f en %.0f franjas", n9, total.factor_n), n9 >= 0.99});
    lines.push_back({"N10", "nadie acaba dos días seguidos por debajo de 15, tampoco con la norma 104 a 12 h (P409)",
                     fmt("%.0f casos sin norma; %.0f con la 104 a 12 h todos los días", static_cast<double>(total.twice_exhausted),
                         static_cast<double>(forced.twice_exhausted)),
                     total.twice_exhausted == 0 && forced.twice_exhausted == 0});
    {
        bool same = true;
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            FoundingSetup a = create_founding(seed, from_bce(300), data_dir);
            FoundingSetup b = create_founding(seed, from_bce(300), data_dir);
            a.world->step_days(150);
            b.world->step_days(150);
            const std::vector<std::byte> save = b.world->save();
            WorldConfig config;
            config.seed = 999;
            World restored(config);
            const CastroSetup systems = setup_castro(restored, 0, data_dir);
            same = same && systems && restored.load(save) && restored.state_hash() == a.world->state_hash();
            a.world->step_days(250);
            b.world->step_days(250);
            restored.step_days(250);
            same = same && a.world->state_hash() == b.world->state_hash() && restored.state_hash() == a.world->state_hash();
        }
        FoundingOptions off;
        off.needs = false;
        FoundingSetup golden = create_founding(20261211, from_bce(300), data_dir, off);
        golden.world->step_days(10 * kDaysPerYear);
        const bool unchanged = golden.world->state_hash() == kGoldenWithout;
        lines.push_back({"N11", "determinismo y guardar-cargar-seguir (3 semillas, 400 días); sin necesidades, huella de oro de antes",
                         std::string(same ? "iguales" : "DISTINTAS") + (unchanged ? "; huella sin cambiar" : "; huella CAMBIADA"),
                         same && unchanged});
    }
    const double ns = share(total.needs_seconds * 1e9, total.person_days);
    lines.push_back({"N12", "coste de las necesidades: <= 100 ns por persona-día (en release; ver galsim_bench --perfil)",
                     fmt("%.0f ns en %.0f personas-día", ns, total.person_days), ns <= 100});

    bool all = true;
    std::printf("Criterios de las necesidades, etapa A1 (%d semillas, %d años, el primero normal)\n", seeds, years);
    for (const Line& l : lines) {
        std::printf("%-4s%s%s: %s\n", l.id.c_str(), l.met ? " OK  " : " NO  ", l.text.c_str(), l.measured.c_str());
        all = all && l.met;
    }
    if (check && !all) {
        std::printf("Hay criterios que no se cumplen.\n");
        return 1;
    }
    return 0;
}
