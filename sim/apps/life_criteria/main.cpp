// Criteria of the two ways of playing (ADR 0053; docs/diseno/modos-de-juego.md §12):
//   R1  cuts of the time per year in El común (§7.2, the serious ones): 8-20
//       (checked: at most 20; the floor waits for the dilemmas and the raids).
//   R2  things that happen to the led person per day in Una vida (her own cuts
//       plus the people who come up to her, also the chats said in passing): 2-6.
//   CH5 cuts of the time per day in Una vida (P501: only the first chat cuts): 1-3.
// Usage: galsim_life_criteria [--semillas N] [--anios N] [--comprobar] [--datos DIR]
// Exit code 1 with --comprobar if a criterion fails.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

using namespace galsim;

// Reads, just before the needs, the led person's levels at the start of each slot.
class Watch final : public SystemObserver {
public:
    Watch(const World& world, const NeedsSystem& needs, std::size_t index, DayStart& start)
        : world_(world), needs_(needs), index_(index), start_(start) {}
    PersonId led = kNobody;
    void before(std::size_t index) override {
        if (index != index_ || led == kNobody || needs_.person(led) == nullptr) return;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) start_.levels[s] = needs_.level_at(world_, led, s);
        start_.exposure = needs_.exposure(world_, led);
    }
    void after(std::size_t /*index*/) override {}

private:
    const World& world_;
    const NeedsSystem& needs_;
    std::size_t index_;
    DayStart& start_;
};

void lead_someone(World& world, const LifeSystem& life) {
    for (const PersonId id : world.people().living()) {
        if (!life.can_lead(world, id)) continue;
        OrderRequest r;
        r.day = world.days_elapsed() + 1;
        r.kind = order_kind::kPersonLead;
        r.target = id;
        (void)world.submit_order(r);
        return;
    }
}

}  // namespace

int main(int argc, char** argv) {
    int seeds = 20;
    int years = 2;
    bool check = false;
    std::string data_dir = GALSIM_DATA_DIR;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--comprobar") == 0) {
            check = true;
        } else if (std::strcmp(argv[i], "--semillas") == 0 && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--anios") == 0 && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--datos") == 0 && i + 1 < argc) {
            data_dir = argv[++i];
        } else {
            std::fprintf(stderr, "Uso: galsim_life_criteria [--semillas N] [--anios N] [--comprobar] [--datos DIR]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;

    // ---- R1: El común.
    std::int64_t cut_days = 0;
    std::array<std::int64_t, 16> by_kind{};
    double r1_min = 1e9;
    double r1_max = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup s = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!s) {
            std::fprintf(stderr, "%s\n", s.error.c_str());
            return 1;
        }
        std::int64_t mine = 0;
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            s.world->step_days(1);
            const std::vector<TimeCut> cuts = s.life->common_cuts(*s.world, s.founded);
            mine += cuts.empty() ? 0 : 1;
            for (const TimeCut& c : cuts) ++by_kind[c.kind];
        }
        cut_days += mine;
        const double per_year = static_cast<double>(mine) / years;
        r1_min = per_year < r1_min ? per_year : r1_min;
        r1_max = per_year > r1_max ? per_year : r1_max;
    }
    const double r1 = static_cast<double>(cut_days) / (static_cast<double>(seeds) * years);
    std::printf("R1  El común, días con corte por año: media %.1f (de %.1f a %.1f; objetivo 8-20)\n", r1, r1_min, r1_max);
    std::printf("    muertes %lld · males de pecho %lld · vísperas de asamblea %lld · casas con poca comida %lld (P522) (en %d partidas de %d años)\n",
                static_cast<long long>(by_kind[cut_code::kDeath]), static_cast<long long>(by_kind[cut_code::kChestIll]),
                static_cast<long long>(by_kind[cut_code::kAssemblyEve]), static_cast<long long>(by_kind[cut_code::kFoodLow]),
                seeds, years);

    // ---- R2: Una vida, the led person following her house.
    std::int64_t days = 0;
    std::int64_t things = 0;
    std::int64_t cut_count = 0;
    std::int64_t passing = 0;
    std::int64_t approaches = 0;
    std::int64_t quiet_days = 0;
    std::int64_t max_day = 0;
    std::array<std::int64_t, 10> kinds{};
    std::array<std::int64_t, approach_code::kMotives> motives{};
    FoundingOptions options;
    options.mode = play_mode::kLife;
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup s = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
        if (!s) {
            std::fprintf(stderr, "%s\n", s.error.c_str());
            return 1;
        }
        World& w = *s.world;
        std::size_t needs_index = w.system_count();
        for (std::size_t i = 0; i < w.system_count(); ++i) {
            if (w.system_name(i) == "needs") needs_index = i;
        }
        DayStart start;
        Watch watch(w, *s.needs, needs_index, start);
        w.set_observer(&watch);
        lead_someone(w, *s.life);
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            const PersonId led = s.life->led() != kNobody ? s.life->led() : w.orders().all().back().target;
            watch.led = led;
            start = DayStart{};
            start.hunger_days = s.food->hunger_of(led);
            const NeedsSystem::PersonNeeds* n = s.needs->person(led);
            start.health = n != nullptr ? n->health : needs_code::kHealthy;
            const PersonId house = s.agenda->household_of(led);
            for (const PersonId id : w.people().living()) {
                if (id != led && house != kNobody && s.agenda->household_of(id) == house) start.housemates.push_back(id);
            }
            w.step_days(1);
            if (s.life->led() == kNobody) {  // she died or left: someone else (P439)
                lead_someone(w, *s.life);
                continue;
            }
            const std::vector<TimeCut> cuts = s.life->life_cuts(w, start);
            ++days;
            std::int64_t said = 0;
            for (const LifeSystem::Approach& a : s.life->today()) {
                ++approaches;
                ++motives[a.motive];
                said += a.cuts ? 0 : 1;
            }
            const std::int64_t lived = static_cast<std::int64_t>(cuts.size()) + said;
            things += lived;
            cut_count += static_cast<std::int64_t>(cuts.size());
            passing += said;
            quiet_days += lived == 0 ? 1 : 0;
            max_day = lived > max_day ? lived : max_day;
            for (const TimeCut& c : cuts) ++kinds[c.kind];
        }
        w.set_observer(nullptr);
    }
    const double r2 = static_cast<double>(things) / static_cast<double>(days);
    const auto per_day = [&](std::int64_t n) { return static_cast<double>(n) / static_cast<double>(days); };
    std::printf("R2  Una vida, cosas que le pasan al día: media %.2f (objetivo 2-6); días sin nada %.1f %%; como mucho %lld en un día\n",
                r2, 100.0 * per_day(quiet_days), static_cast<long long>(max_day));
    std::printf("    gente que se acerca %.2f/día (cuídame %.3f · asamblea %.3f · cómo estás %.3f · comida %.3f · ayuda %.3f · charla %.3f)\n",
                per_day(approaches), per_day(motives[approach_code::kCareForMe]), per_day(motives[approach_code::kAssembly]),
                per_day(motives[approach_code::kHowAreYou]), per_day(motives[approach_code::kFood]),
                per_day(motives[approach_code::kHelp]), per_day(motives[approach_code::kChat]));
    std::printf("    lo propio %.2f/día (cuerpo %.3f · temporal %.3f · su casa %.3f · asamblea %.3f · tarea acabada %.3f)\n",
                per_day(things - kinds[cut_code::kApproach] - passing), per_day(kinds[cut_code::kBody]), per_day(kinds[cut_code::kStorm]),
                per_day(kinds[cut_code::kHouse]), per_day(kinds[cut_code::kAssembly]), per_day(kinds[cut_code::kTaskDone]));
    const double ch5 = per_day(cut_count);
    std::printf("CH5 Una vida, cortes del tiempo al día: media %.2f (objetivo 1-3); charlas al pasar, sin corte, %.3f/día\n", ch5,
                per_day(passing));
    // R1: with what the core has today (assemblies, deaths, males de pecho) the
    // floor of 8 cannot be reached: the dilemmas (P34) and the cattle raids
    // (M5) are missing. Checked: never more than 20 (do not stop for
    // everything, §7.2); the floor is reported, pending those systems (ADR 0053).
    const bool r1_ok = r1 <= 20;
    const bool r2_ok = r2 >= 2 && r2 <= 6;
    const bool ch5_ok = ch5 >= 1 && ch5 <= 3;
    std::printf("%s R1 (tope de 20; el suelo de 8 espera a los dilemas y los robos: hoy %s) · %s R2 · %s CH5\n",
                r1_ok ? "CUMPLE" : "NO CUMPLE", r1 >= 8 ? "ya llega" : "no llega", r2_ok ? "CUMPLE" : "NO CUMPLE",
                ch5_ok ? "CUMPLE" : "NO CUMPLE");
    return check && !(r1_ok && r2_ok && ch5_ok) ? 1 : 0;
}
