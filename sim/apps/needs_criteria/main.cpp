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
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"

namespace {

using namespace galsim;
using Clock = std::chrono::steady_clock;

constexpr std::uint64_t kGoldenWithout = 0x457698B31B579437ULL;  // the same as test_needs.cpp («Without the needs…»), since the data of the PC sources joined with P1629-P1630 (P1632-P1637; 0x9E51B1DF92985375 on their branch); it was left at 0xFD923027D353D334 (ADR 0043 with P416 and P505) while the test moved on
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
    bool harvest_rain = false;  // a year with rain at the harvest (E): the food reads the weather (§26)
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
                run_.factor_sum += needs.rest_factor(world_, id, s).to_double();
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
    for (const Event& ev : world.events().events()) {
        if (ev.kind == event_kind::kWeather && ev.day >= setup.start_day && ev.object == food_code::kHarvestRain) {
            r.harvest_rain = true;
        }
    }
    return r;
}

// ---- stage A2a (ADR 0049; contract §32, S1-S14)

// Age bands of P403: first year, 1-4, 5-49, 50-64, 65 or more.
constexpr std::size_t kBands = 5;
std::size_t band_of(std::int64_t age, const NeedsParams& p) {
    if (age < 1) return 0;
    if (age < p.small_child_age) return 1;
    if (age < p.mature_age) return 2;
    if (age < p.elder_age) return 3;
    return 4;
}
const char* const kBandNames[kBands] = {"primer año", "1-4", "5-49", "50-64", "65+"};

struct HRun {
    double adult_years = 0;
    double child_years = 0;      // under 12
    double adult_colds = 0;
    double child_colds = 0;
    double colds = 0;
    double cold_season_colds = 0;  // October-March
    std::array<double, 3> cause{};  // season, wet, contagion
    double adult_bed_days = 0;      // fever + chest
    double adult_cough_days = 0;
    double person_years = 0;
    double long_episodes = 0;       // days with an episode beyond the tolerance
    double long_herd_reap = 0;
    double fed_up_days = 0;
    double build_planned_min = 0;   // minutes of "construir" planned before the rain
    double build_lost_min = 0;
    double chest_deaths = 0;
    double years = 0;
    std::array<double, kBands> band_years{};
    std::array<double, kBands> band_deaths{};
    std::array<double, kBands> band_chest{};
    double births = 0;              // born in the castro with a whole first year inside the run
    double infant_deaths = 0;
    double worst_year_chest = 0;    // most chest deaths of the castro in one year of the run
    double wet_seconds = 0;         // needs on_day (whole), for S14
    double person_days = 0;
};

// What HealthWatch reads: the castro and its agenda and needs (the founding's
// Castrolandín, or a castro of setup_castro with elders).
struct Watched {
    const AgendaSystem* agenda = nullptr;
    const NeedsSystem* needs = nullptr;
    SettlementId founded = kNoSettlement;
};

class HealthWatch final : public SystemObserver {
public:
    HealthWatch(const World& world, const Watched& setup, std::size_t needs_index, HRun& run)
        : world_(world), setup_(setup), needs_index_(needs_index), run_(run) {
        const AgendaData& a = setup.agenda->data();
        for (std::size_t i = 0; i < a.activities.size(); ++i) {
            if (a.activities[i].id == "pastorear") herd_ = static_cast<std::uint8_t>(i);
            if (a.activities[i].id == "segar_trillar") reap_ = static_cast<std::uint8_t>(i);
            if (a.activities[i].id == "construir") build_ = static_cast<std::uint8_t>(i);
        }
        seen_events_ = world.events().size();
    }

    void before(std::size_t index) override {
        if (index != needs_index_) return;
        const NeedsSystem& needs = *setup_.needs;
        const NeedsParams& p = needs.data().params;
        const std::int32_t month = month_of(world_.date().day_of_year);
        const DayWeather& w = needs.weather_today(world_);
        for (const PersonId id : world_.people().living()) {
            if (world_.people().all()[id - 1].home != setup_.founded || needs.person(id) == nullptr) continue;
            const NeedsSystem::Exposure e = needs.exposure(world_, id);
            if (e.longest_min > p.wet_tolerance_min) {
                run_.long_episodes += 1;
                bool herd_reap = false;
                for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                    const SlotPlan* plan = setup_.agenda->plan(id, s);
                    herd_reap = herd_reap || (plan != nullptr && plan->place != agenda_code::kHome &&
                                              (plan->activity == herd_ || plan->activity == reap_) && w.rain[s] != 0);
                }
                run_.long_herd_reap += herd_reap ? 1 : 0;
            }
            if (w.streak >= p.mood_fed_up) run_.fed_up_days += 1;
            for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                const SlotPlan* plan = setup_.agenda->plan(id, s);
                if (plan == nullptr) continue;
                const double minutes = setup_.agenda->slot_minutes(s, month);
                const std::uint8_t before_rain = setup_.agenda->rain_moved(id, s);
                if (before_rain == build_) {
                    run_.build_planned_min += minutes;
                    run_.build_lost_min += minutes;
                } else if (plan->activity == build_) {
                    run_.build_planned_min += minutes;
                    run_.build_lost_min += minutes * (1 - e.worked[s].to_double());
                }
            }
        }
        start_ = Clock::now();
    }

    void after(std::size_t index) override {
        if (index != needs_index_) return;
        run_.wet_seconds += std::chrono::duration<double>(Clock::now() - start_).count();
        const NeedsSystem& needs = *setup_.needs;
        const NeedsParams& p = needs.data().params;
        const std::int64_t today = world_.days_elapsed();
        const std::int32_t month = month_of(world_.date().day_of_year);
        const double day = 1.0 / kDaysPerYear;
        run_.years += day;
        for (const PersonId id : world_.people().living()) {
            const Person& person = world_.people().all()[id - 1];
            if (person.home != setup_.founded) continue;
            const std::int64_t age = People::age_years(person, today);
            run_.person_days += 1;
            run_.person_years += day;
            run_.band_years[band_of(age, p)] += day;
            if (age >= 16) run_.adult_years += day;
            if (age < 12) run_.child_years += day;
            const NeedsSystem::PersonNeeds* n = needs.person(id);
            if (n == nullptr || age < 16) continue;
            if (n->health == needs_code::kFever || n->health == needs_code::kChest) run_.adult_bed_days += 1;
            if (n->health == needs_code::kCough) run_.adult_cough_days += 1;
        }
        const std::span<const Event> events = world_.events().events();
        for (std::size_t i = seen_events_; i < events.size(); ++i) {
            const Event& ev = events[i];
            if (ev.kind == event_kind::kCatarro) {
                const Person& person = world_.people().all()[ev.subject - 1];
                const std::int64_t age = People::age_years(person, today);
                run_.colds += 1;
                run_.cold_season_colds += (month >= 9 || month <= 2) ? 1 : 0;
                run_.cause[static_cast<std::size_t>(ev.value % 4)] += 1;
                if (age >= 16) run_.adult_colds += 1;
                if (age < 12) run_.child_colds += 1;
            } else if (ev.kind == event_kind::kBirth) {
                const Person& child = world_.people().all()[ev.subject - 1];
                if (child.home == setup_.founded) newborns_.push_back(ev.subject);
            } else if (ev.kind == event_kind::kDeath) {
                const Person& person = world_.people().all()[ev.subject - 1];
                if (person.home != setup_.founded) continue;
                const std::size_t b = band_of(People::age_years(person, today), p);
                run_.band_deaths[b] += 1;
                if (ev.value == death_cause::kRespiratory) {
                    run_.band_chest[b] += 1;
                    run_.chest_deaths += 1;
                    ++year_chest_;
                }
            }
        }
        seen_events_ = events.size();
        if (++day_in_year_ == kDaysPerYear) {
            run_.worst_year_chest = std::max(run_.worst_year_chest, static_cast<double>(year_chest_));
            day_in_year_ = 0;
            year_chest_ = 0;
        }
        last_day_ = today;
    }

    // Births with a whole first year inside the run: did they reach 1?
    void finish() {
        for (const PersonId id : newborns_) {
            const Person& child = world_.people().all()[id - 1];
            if (child.birth_day + kDaysPerYear > last_day_) continue;
            run_.births += 1;
            if (child.is_dead() && child.death_day < child.birth_day + kDaysPerYear) run_.infant_deaths += 1;
        }
    }

private:
    const World& world_;
    Watched setup_;
    std::size_t needs_index_;
    HRun& run_;
    std::uint8_t herd_ = agenda_code::kNone;
    std::uint8_t reap_ = agenda_code::kNone;
    std::uint8_t build_ = agenda_code::kNone;
    std::size_t seen_events_ = 0;
    std::vector<PersonId> newborns_;
    std::int64_t last_day_ = 0;
    int day_in_year_ = 0;
    int year_chest_ = 0;
    Clock::time_point start_{};
};

HRun play_health(std::uint64_t seed, const std::string& data_dir, int years, const NeedsSystem::TestOptions& test) {
    HRun r;
    FoundingOptions options;
    options.forced_first_year = food_code::kNormalYear;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        std::exit(2);
    }
    World& world = *setup.world;
    setup.needs->set_test(test);
    std::size_t needs_index = world.system_count();
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == "needs") needs_index = i;
    }
    HealthWatch watch(world, Watched{setup.agenda, setup.needs, setup.founded}, needs_index, r);
    world.set_observer(&watch);
    world.step_days(static_cast<std::int64_t>(years) * kDaysPerYear);
    world.set_observer(nullptr);
    watch.finish();
    return r;
}

// S8 with elders (P411): a castro of setup_castro with the background age
// structure and every system on, with and without health.
HRun play_old_castro(std::uint64_t seed, const std::string& data_dir, std::size_t people, int years,
                     const NeedsSystem::TestOptions& test) {
    HRun r;
    WorldConfig config;
    config.seed = seed;
    config.start_year = from_bce(300);
    World world(config);
    CastroOptions options;
    options.agenda = options.food = options.skills = options.construction = options.needs = true;
    const CastroSetup setup = setup_castro(world, people, data_dir, "Castro", options);
    if (!setup) {
        std::fprintf(stderr, "castro %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        std::exit(2);
    }
    setup.needs->set_test(test);
    std::size_t needs_index = world.system_count();
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == "needs") needs_index = i;
    }
    HealthWatch watch(world, Watched{setup.agenda, setup.needs, setup.settlement}, needs_index, r);
    world.set_observer(&watch);
    world.step_days(static_cast<std::int64_t>(years) * kDaysPerYear);
    world.set_observer(nullptr);
    watch.finish();
    return r;
}

void add(HRun& total, const HRun& r) {
    total.adult_years += r.adult_years;
    total.child_years += r.child_years;
    total.adult_colds += r.adult_colds;
    total.child_colds += r.child_colds;
    total.colds += r.colds;
    total.cold_season_colds += r.cold_season_colds;
    for (std::size_t c = 0; c < 3; ++c) total.cause[c] += r.cause[c];
    total.adult_bed_days += r.adult_bed_days;
    total.adult_cough_days += r.adult_cough_days;
    total.person_years += r.person_years;
    total.long_episodes += r.long_episodes;
    total.long_herd_reap += r.long_herd_reap;
    total.fed_up_days += r.fed_up_days;
    total.build_planned_min += r.build_planned_min;
    total.build_lost_min += r.build_lost_min;
    total.chest_deaths += r.chest_deaths;
    total.years += r.years;
    for (std::size_t b = 0; b < kBands; ++b) {
        total.band_years[b] += r.band_years[b];
        total.band_deaths[b] += r.band_deaths[b];
        total.band_chest[b] += r.band_chest[b];
    }
    total.births += r.births;
    total.infant_deaths += r.infant_deaths;
    total.worst_year_chest += r.worst_year_chest > 3 ? 1 : 0;  // runs with a year of more than 3 (S9)
    total.wet_seconds += r.wet_seconds;
    total.person_days += r.person_days;
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 20;
    int years = 2;
    int health_seeds = 100;
    int health_years = 3;
    int long_seeds = 100;
    int long_years = 30;
    int old_castros = 20;
    int old_years = 10;
    int old_people = 150;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--salud" && i + 1 < argc) {
            health_seeds = std::atoi(argv[++i]);
        } else if (arg == "--largas" && i + 1 < argc) {
            long_seeds = std::atoi(argv[++i]);
        } else if (arg == "--anios-largas" && i + 1 < argc) {
            long_years = std::atoi(argv[++i]);
        } else if (arg == "--viejos" && i + 1 < argc) {
            old_castros = std::atoi(argv[++i]);
        } else if (arg == "--anios-viejos" && i + 1 < argc) {
            old_years = std::atoi(argv[++i]);
        } else if (arg == "--personas-viejos" && i + 1 < argc) {
            old_people = std::atoi(argv[++i]);
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_needs_criteria [--semillas N] [--anios N] [--salud N] [--largas N] "
                         "[--anios-largas N] [--viejos N] [--anios-viejos N] [--personas-viejos N] [--datos carpeta] [--comprobar]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    years = std::max(years, 1);

    Run total;
    Run forced;
    std::int64_t food_same = 0;   // needs on: the food reading them or not (the meals of §4 change nothing)
    std::int64_t food_compared = 0;  // seeds without rain at the harvest (there the weather of §26 counts)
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
        if (!a.harvest_rain) {
            ++food_compared;
            food_same += a.food_hash == blind.food_hash ? 1 : 0;
        }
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
    lines.push_back({"N7", "la comida por persona no cambia nada sin persona llevada: huella de la comida igual leyendo o no las necesidades, en las semillas sin siega lluviosa (con ella, el clima de §26 cuenta a propósito)",
                     fmt("%.0f de %.0f semillas iguales (con y sin necesidades del todo: %.0f iguales, por la obra; ver N8)",
                         static_cast<double>(food_same), static_cast<double>(food_compared), static_cast<double>(chain_same)),
                     food_same == food_compared});
    const double k1_with = 100 * roof_with / seeds;
    const double k1_without = 100 * roof_without / seeds;
    const double k3 = share(hours_with - hours_without, hours_without);
    // P417: the weather of the day only exists with the needs, so the hours are
    // compared with the construction without them: -5 % to +5 % for the needs,
    // and the rise of the weather (drying, going home) accepted up to +15 %.
    lines.push_back({"N8", "la construcción no cambia sin querer: casas bajo techo el 31-10 +-2 puntos; horas de cabaña -5 % a +15 % (la subida por el clima, P417)",
                     fmt("%.1f %% frente a %.1f %%; horas %+.1f %%", k1_with, k1_without, 100 * k3),
                     std::abs(k1_with - k1_without) <= 2 && k3 >= -0.05 && k3 <= 0.15});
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
        off.zones = false;  // P510: the zones, on in the founding since, off as before
        FoundingSetup golden = create_founding(20261211, from_bce(300), data_dir, off);
        golden.world->step_days(10 * kDaysPerYear);
        const bool unchanged = golden.world->state_hash() == kGoldenWithout;
        lines.push_back({"N11", "determinismo y guardar-cargar-seguir (3 semillas, 400 días); sin necesidades, huella de oro de antes",
                         std::string(same ? "iguales" : "DISTINTAS") + (unchanged ? "; huella sin cambiar" : "; huella CAMBIADA"),
                         same && unchanged});
    }
    const double ns = share(total.needs_seconds * 1e9, total.person_days);
    lines.push_back({"N12", "coste de las necesidades con mojarse y la salud: <= 150 ns por persona-día (S14; en release; ver galsim_bench --perfil)",
                     fmt("%.0f ns en %.0f personas-día", ns, total.person_days), ns <= 150});

    // ---- S1-S14 (stage A2a)
    HRun normal;
    HRun no_rule;
    HRun all_in_hut;
    HRun shelter_hungry;
    HRun all_in_shelter;
    NeedsSystem::TestOptions none;
    NeedsSystem::TestOptions rule_off;
    rule_off.no_rain_rule = true;
    NeedsSystem::TestOptions all_hut;
    all_hut.site = static_cast<std::int32_t>(needs_code::kFinishedHut);
    NeedsSystem::TestOptions all_shelter;
    all_shelter.site = static_cast<std::int32_t>(needs_code::kShelter);
    NeedsSystem::TestOptions all_shelter_hungry = all_shelter;
    all_shelter_hungry.hunger_days = 21;
    for (int seed = 1; seed <= health_seeds; ++seed) {
        const auto s = static_cast<std::uint64_t>(seed);
        add(normal, play_health(s, data_dir, health_years, none));
        add(no_rule, play_health(s, data_dir, health_years, rule_off));
        add(all_in_hut, play_health(s, data_dir, health_years, all_hut));
        add(shelter_hungry, play_health(s, data_dir, health_years, all_shelter_hungry));
        add(all_in_shelter, play_health(s, data_dir, health_years, all_shelter));
    }
    HRun with_health;
    HRun without_health;
    NeedsSystem::TestOptions healthless;
    healthless.no_health = true;
    for (int seed = 1; seed <= long_seeds; ++seed) {
        const auto s = static_cast<std::uint64_t>(1000 + seed);
        add(with_health, play_health(s, data_dir, long_years, none));
        add(without_health, play_health(s, data_dir, long_years, healthless));
    }
    // S7 and S8 by band with elders (P411): castros with the background age structure.
    HRun old_with;
    HRun old_without;
    for (int c = 1; c <= old_castros; ++c) {
        const auto s = static_cast<std::uint64_t>(5000 + c);
        add(old_with, play_old_castro(s, data_dir, static_cast<std::size_t>(std::max(old_people, 10)), old_years, none));
        add(old_without, play_old_castro(s, data_dir, static_cast<std::size_t>(std::max(old_people, 10)), old_years, healthless));
    }
    HRun band_with = with_health;
    HRun band_without = without_health;
    add(band_with, old_with);
    add(band_without, old_without);
    const double s1a = share(normal.adult_colds, normal.adult_years);
    const double s1c = share(normal.child_colds, normal.child_years);
    lines.push_back({"S1", "catarros por persona y año: adultos 1-2,5; menores de 12, 1-3",
                     fmt("%.2f y %.2f", s1a, s1c), s1a >= 1 && s1a <= 2.5 && s1c >= 1 && s1c <= 3});
    const double s2 = share(normal.cold_season_colds, normal.colds);
    lines.push_back({"S2", "estacionales: >= 55 % de octubre a marzo", fmt("%.0f %% de %.0f", 100 * s2, normal.colds), s2 >= 0.55});
    const double s3 = share(normal.adult_bed_days, normal.adult_years);
    const double s3c = share(normal.adult_cough_days, normal.adult_years);
    lines.push_back({"S3", "días perdidos por adulto y año (calentura + mal de pecho) 1-4; días de tos <= 15",
                     fmt("%.2f; %.1f", s3, s3c), s3 >= 1 && s3 <= 4 && s3c <= 15});
    const double s4w = share(normal.cause[needs_code::kCauseWet], normal.colds);
    const double s4c = share(normal.cause[needs_code::kCauseContagion], normal.colds);
    lines.push_back({"S4", "causas: mojada 15-40 %; contagio 15-40 %",
                     fmt("%.0f %% y %.0f %% (estación, %.0f %%)", 100 * s4w, 100 * s4c,
                         100 * share(normal.cause[needs_code::kCauseSeason], normal.colds)),
                     s4w >= 0.15 && s4w <= 0.40 && s4c >= 0.15 && s4c <= 0.40});
    const double ep = share(normal.long_episodes, normal.person_years);
    const double ep_off = share(no_rule.long_episodes, no_rule.person_years);
    const double cold_rate = share(normal.colds, normal.person_years);
    const double cold_off = share(no_rule.colds, no_rule.person_years);
    lines.push_back({"S5", "querer secarse sirve: sin la regla de la agenda, episodios de más de 3 h -50 % o más y catarros -30 % o más",
                     fmt("%.1f frente a %.1f (%+.0f %%); ", ep, ep_off, 100 * (share(ep, ep_off) - 1)) +
                         fmt("%.2f frente a %.2f (%+.0f %%)", cold_rate, cold_off, 100 * (share(cold_rate, cold_off) - 1)),
                     ep <= 0.5 * ep_off && cold_rate <= 0.7 * cold_off});
    const double hut_colds = share(all_in_hut.colds, all_in_hut.person_years);
    const double sh_colds = share(shelter_hungry.colds, shelter_hungry.person_years);
    const double hut_deaths = 100 * share(all_in_hut.chest_deaths, all_in_hut.years);
    const double sh_deaths = 100 * share(shelter_hungry.chest_deaths, shelter_hungry.years);
    lines.push_back({"S6", "abrigada y comida enferma claramente menos: todos en cabaña frente a todos en abrigo con hambre (21 días): catarros <= 1/2 y muertes <= 1/3",
                     fmt("%.2f frente a %.2f; %.1f frente a %.1f muertes por 100 partidas-año", hut_colds, sh_colds, hut_deaths,
                         sh_deaths) + fmt(" (solo abrigo, sin hambre: %.2f y %.1f)", share(all_in_shelter.colds, all_in_shelter.person_years),
                                          100 * share(all_in_shelter.chest_deaths, all_in_shelter.years)),
                     hut_colds <= 0.5 * sh_colds && hut_deaths <= sh_deaths / 3});
    const double s7 = 100 * share(normal.chest_deaths, normal.years);
    std::string bands7;
    bool bands_ok = true;
    for (std::size_t b = 0; b < kBands; ++b) {
        const double part = share(band_with.band_chest[b], band_with.band_deaths[b]);
        bands7 += fmt(b == 0 ? "%.0f %%" : ", %.0f %%", 100 * part);
        bands_ok = bands_ok && part <= 0.30;
    }
    lines.push_back({"S7", "hecho demográfico, no masacre: muertes por mal de pecho 5-15 por 100 partidas-año (fundación); por tramo, <= 30 % de las muertes",
                     fmt("%.1f; por tramo (%.0f partidas de %.0f años ", s7, long_seeds, long_years) +
                         fmt("y %.0f castros de %.0f con viejos, %.0f años): ", static_cast<double>(old_castros),
                             static_cast<double>(old_people), static_cast<double>(old_years)) + bands7,
                     s7 >= 5 && s7 <= 15 && bands_ok});
    std::string bands8;
    bool s8_ok = true;
    const double q0 = share(band_with.infant_deaths, band_with.births);
    const double q0_off = share(band_without.infant_deaths, band_without.births);
    const double q0_ratio = share(q0, q0_off);
    s8_ok = std::abs(q0_ratio - 1) <= 0.05;
    bands8 += fmt(" primer año %.3f frente a %.3f (%+.1f %%, ", q0, q0_off, 100 * (q0_ratio - 1)) +
              fmt("%.0f nacidos);", band_with.births);
    for (std::size_t b = 1; b < kBands; ++b) {
        const double with = share(band_with.band_deaths[b], band_with.band_years[b]);
        const double without = share(band_without.band_deaths[b], band_without.band_years[b]);
        const double ratio = share(with, without);
        bands8 += std::string(" ") + kBandNames[b] + fmt(" %.4f frente a %.4f (%+.1f %%, ", with, without,
                                                                    100 * (ratio - 1)) +
                  fmt("%.0f años-persona);", band_with.band_years[b]);
        s8_ok = s8_ok && std::abs(ratio - 1) <= 0.05;
    }
    lines.push_back({"S8", "la demografía no cambia sin querer: igual con y sin salud, tramo a tramo (+-5 %, P411); primer año incluido",
                     bands8, s8_ok});
    const double s9 = share(with_health.worst_year_chest, long_seeds);
    lines.push_back({"S9", "sin masacres: partidas con un año de más de 3 muertes por mal de pecho en el castro <= 1 %",
                     fmt("%.1f %% de %.0f partidas de %.0f años", 100 * s9, long_seeds, long_years), s9 <= 0.01});
    lines.push_back({"S10", "se entiende la causa: todo catarro y todo mal de pecho sale en el parte con su causa",
                     "por construcción: el parte lee kCatarro (causa y contagio) y kChestIllness (prueba texto_salud)", true});
    const double s11h = share(normal.long_herd_reap, normal.long_episodes);
    lines.push_back({"S11", "quién se moja: episodios de más de 3 h, 5-20 por persona y año, >= 50 % pastoreando o segando",
                     fmt("%.1f; %.0f %%", ep, 100 * s11h), ep >= 5 && ep <= 20 && s11h >= 0.5});
    const double s12 = share(normal.build_lost_min, normal.build_planned_min);
    lines.push_back({"S12", "la lluvia en la obra: minutos de obra perdidos 10-25 % (K1-K11: galsim_build_criteria)",
                     fmt("%.0f %% de %.0f h", 100 * s12, normal.build_planned_min / 60), s12 >= 0.10 && s12 <= 0.25});
    const double s13 = share(normal.fed_up_days, normal.person_years);
    lines.push_back({"S13", "ánimo: «harta de lluvia» 3-20 días por persona y año", fmt("%.1f", s13), s13 >= 3 && s13 <= 20});
    lines.push_back({"S14", "determinismo, guardar-cargar-seguir y coste (ver N11 y N12; robustez en test_robustness)",
                     "N11 y N12", true});

    bool all = true;
    std::printf("Criterios de las necesidades, etapas A1 y A2a (N: %d semillas, %d años; S: %d semillas, %d años, y %d "
                "partidas de %d años; el primer año normal)\n",
                seeds, years, health_seeds, health_years, long_seeds, long_years);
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
