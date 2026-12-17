// Criteria of the daily agenda (ADR 0026; Roi's P73-P87): plays a year of the
// founding for several seeds and prints each criterion with its measured
// share. Exit code 1 with --comprobar if any criterion fails. Doubles are only
// for the report: the simulation itself is untouched.
//
//   galsim_agenda_criteria [--semillas 20] [--datos data] [--comprobar]
//   galsim_agenda_criteria --ninos [--semillas 20]: Q1-Q3 of P505 (small
//   children never alone by day), also in Una vida with random decisions.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/random.hpp"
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

// Q1-Q3 of P505 over a year of the founding: the small children of the
// player's castro by day (morning and afternoon).
struct ChildrenTally {
    std::int64_t child_slots = 0;     // children under edad_trabajo, by day
    std::int64_t alone = 0;           // Q1: nobody of edad_cuida_ninos or more with them
    std::int64_t minded_1_5 = 0;      // from 1 year, minded
    std::int64_t by_young_or_grandmother = 0;  // Q3: a minder of 8-14 or a grandmother
    std::int64_t mothers_minutes = 0; // Q2: working minutes of the mothers of children of 1-5
};

void tally_children(const World& world, const AgendaSystem& agenda, SettlementId castro, ChildrenTally& t) {
    const AgendaParams& params = agenda.data().params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const std::int32_t month = month_of(world.date().day_of_year);
    const std::uint8_t care = static_cast<std::uint8_t>(code_of(agenda.data(), "cuidar"));
    std::vector<PersonId> mothers;
    for (const PersonId id : world.people().living()) {
        const Person& c = all[id - 1];
        if (c.home != castro || agenda.plan(id, 0) == nullptr) continue;
        const std::int64_t age = People::age_years(c, today);
        if (age >= params.work_age) continue;
        const bool baby = today - c.birth_day < params.nursing_days;
        if (!baby && c.mother != kNobody) mothers.push_back(c.mother);
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            ++t.child_slots;
            const PersonId m = agenda.minder_of(id, s);
            const SlotPlan* mine = agenda.plan(id, s);
            const SlotPlan* theirs = m != kNobody ? agenda.plan(m, s) : nullptr;
            const bool with = theirs != nullptr && mine != nullptr && theirs->place == mine->place && !all[m - 1].is_dead() &&
                              People::age_years(all[m - 1], today) >= params.minding_age;
            if (!with) {
                ++t.alone;
                continue;
            }
            if (baby) continue;
            ++t.minded_1_5;
            const std::int64_t minder_age = People::age_years(all[m - 1], today);
            const bool grandmother =
                (c.mother != kNobody && all[c.mother - 1].mother == m) || (c.father != kNobody && all[c.father - 1].mother == m);
            if (minder_age <= params.sibling_minding_age || grandmother) ++t.by_young_or_grandmother;
        }
    }
    std::sort(mothers.begin(), mothers.end());
    mothers.erase(std::unique(mothers.begin(), mothers.end()), mothers.end());
    for (const PersonId m : mothers) {
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* hers = agenda.plan(m, s);
            if (hers == nullptr || hers->activity == agenda_code::kRest || hers->activity == care) continue;
            t.mothers_minutes += agenda.slot_minutes(s, month);
        }
    }
}

int children_criteria(const std::string& data_dir, int seeds, bool check) {
    ChildrenTally on;
    ChildrenTally off;
    ChildrenTally life;
    std::int64_t decisions = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        for (int run = 0; run < 3; ++run) {
            FoundingOptions options;
            if (run == 2) options.mode = play_mode::kLife;
            FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
            if (!setup) {
                std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
                return 2;
            }
            World& world = *setup.world;
            AgendaSystem& agenda = *setup.agenda;
            agenda.set_minding(run != 1);
            ChildrenTally& t = run == 0 ? on : run == 1 ? off : life;
            Rng rng(static_cast<std::uint64_t>(seed) * 7919U);
            const AgendaData& data = agenda.data();
            for (int day = 0; day < kDaysPerYear; ++day) {
                if (run == 2) {
                    // Una vida: the mother of the youngest child (or anyone who may be led), with random decisions.
                    if (setup.life->led() == kNobody) {
                        PersonId pick = kNobody;
                        std::int64_t youngest = -1;
                        for (const PersonId id : world.people().living()) {
                            const Person& c = world.people().all()[id - 1];
                            if (c.home == setup.founded && c.mother != kNobody && c.birth_day > youngest &&
                                setup.life->can_lead(world, c.mother)) {
                                youngest = c.birth_day;
                                pick = c.mother;
                            }
                        }
                        if (pick == kNobody) {
                            for (const PersonId id : world.people().living()) {
                                if (setup.life->can_lead(world, id)) pick = id;
                            }
                        }
                        OrderRequest lead;
                        lead.day = world.days_elapsed() + 1;
                        lead.kind = order_kind::kPersonLead;
                        lead.target = pick;
                        (void)world.submit_order(lead);
                    } else if (rng.uniform_int(0, 1) == 1) {
                        OrderRequest r;
                        r.day = world.days_elapsed() + 1;
                        r.kind = order_kind::kPersonSlot;
                        r.target = setup.life->led();
                        r.params[0] = rng.uniform_int(0, 1);
                        // A random task where it is done (the agenda still refuses what does not fit that day).
                        const auto a = static_cast<std::size_t>(
                            rng.uniform_int(0, static_cast<std::int64_t>(data.activities.size()) - 1));
                        const Activity& activity = data.activities[a];
                        r.params[1] = static_cast<std::int64_t>(a);
                        r.params[2] = activity.variants.empty()
                                          ? 0
                                          : activity.variants[static_cast<std::size_t>(rng.uniform_int(
                                                0, static_cast<std::int64_t>(activity.variants.size()) - 1))].place;
                        (void)world.submit_order(r);
                    }
                }
                world.step_days(1);
                for (const Order& o : world.orders().all()) {
                    if (o.day == world.days_elapsed() && o.kind == order_kind::kPersonSlot && o.status == OrderStatus::kApplied) {
                        ++decisions;
                    }
                }
                tally_children(world, agenda, setup.founded, t);
            }
        }
    }
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const double q2 = off.mothers_minutes > 0
                          ? 100.0 * (static_cast<double>(on.mothers_minutes) - static_cast<double>(off.mothers_minutes)) /
                                static_cast<double>(off.mothers_minutes)
                          : 0.0;
    const double q3 = pct(on.by_young_or_grandmother, on.minded_1_5);
    const bool q1_ok = on.alone == 0 && life.alone == 0;
    const bool q2_ok = q2 >= -5.0;
    const bool q3_ok = q3 >= 30.0 && q3 <= 60.0;
    std::printf("Niños pequeños nunca solos de día (P505; %d semillas, un año desde la salida)\n", seeds);
    std::printf("  Q1 franjas de día de un menor de 6 sin nadie de 8 o más en su sitio: %lld de %lld; en Una vida con %lld"
                " decisiones al azar: %lld de %lld (objetivo 0)  %s\n",
                static_cast<long long>(on.alone), static_cast<long long>(on.child_slots), static_cast<long long>(decisions),
                static_cast<long long>(life.alone), static_cast<long long>(life.child_slots), q1_ok ? "cumple" : "NO CUMPLE");
    std::printf("  Q2 trabajo de las madres de niños de 1 a 5: %+.1f %% frente a antes de P505 (%lld frente a %lld min;"
                " objetivo >= -5 %%)  %s\n",
                q2, static_cast<long long>(on.mothers_minutes), static_cast<long long>(off.mothers_minutes),
                q2_ok ? "cumple" : "NO CUMPLE");
    std::printf("  Q3 cuidado de 1 a 5 años a cargo de hermanos de 8 a 14 y abuelas: %.1f %% (objetivo 30-60 %%)  %s\n", q3,
                q3_ok ? "cumple" : "NO CUMPLE");
    return check && !(q1_ok && q2_ok && q3_ok) ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 20;
    bool check = false;
    bool children = false;
    bool minding = true;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else if (arg == "--ninos") {
            children = true;
        } else if (arg == "--sin-p505") {
            minding = false;  // the agenda as before P505, to compare
        } else {
            std::fprintf(stderr, "uso: galsim_agenda_criteria [--semillas N] [--datos carpeta] [--comprobar] [--ninos]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = 1;
    if (children) return children_criteria(data_dir, seeds, check);

    Share men_grind, men_mind, men_cook, women_grind, carry_60, carry_70, afternoon_carry, july_reap, build;
    Share feast_herding;  // per settlement and feast day: herders >= one per 6 houses
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!setup) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 2;
        }
        World& world = *setup.world;
        setup.agenda->set_minding(minding);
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
        {"Castrolandin, abril a junio, 16 a 59: construyendo", &build, 24.5, false},  // 25 until P539
        {"Fiestas: castros con un pastor por cada 6 casas", &feast_herding, 100, false},
    };
    int failed = 0;
    std::printf("Criterios de la agenda (%d semillas, un ano desde la salida)\n", seeds);
    for (const Criterion& c : criteria) {
        const bool ok = c.met();
        if (!ok) ++failed;
        std::printf("  %-52s %6.1f %%  (%s %g %%)  %s\n", c.text, c.share->percent(), c.at_most ? "<=" : ">=", c.limit,
                    ok ? "cumple" : "NO CUMPLE");
    }
    return check && failed > 0 ? 1 : 0;
}
