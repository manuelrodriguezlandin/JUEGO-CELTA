// Criteria of the economy, E1 «la despensa a la vista» (ADR 0076; design
// economia.md §15.8, P915, and §15.15, P1014-P1023, of E1c): E-M1, E-M2,
// E-M2b, E-M2c, E-M3, E-M9, E-M10, E-M11, E-M12, E-M13 and E-M14; and of E2
// (ADR 0079; economia.md §16.8): E-M17 (the forecast of the harvest) and E-M18
// (the classes sum to the food; «identical to main» is checked with two builds),
// with the milk left at the end of the day (P1086) and the classes of 1 March.
// --e2 runs the same tandas (E-M14 with the +5 of P1065). --ds: DS1-DS3 of calidad
// 0082 (P1292-P1296), the larder with one voice read from the text game (100 x 2).
//
//   galsim_economy_criteria --e1 [--semillas N] [--anios Y] [--malos N] [--pares N]
//                           [--solo corta|malos] [--detalle SEMILLA] [--sin-e1c] [--comprobar]
//
// --sin-e1c: the larder without E1c (LarderSystem::set_e1c_for_test), the «before».
//
// Tandas (the founding with everything on as the text game: the command, the
// conflicts inside, the mountain and the larder; no orders):
//  - corta: N seeds x Y years (100 x 10): E-M1 every day, E-M2, E-M2b and
//    E-M2c (by year class), E-M10, E-M11 (weekly, with each house's trust),
//    E-M13 and E-M9 (the larder's time per person-day, with an observer);
//  - malos: N seeds x 4 years (100), the second agricultural year forced bad
//    (force_next_year): E-M3 (P1014) with the lights of 1 March before the bad
//    harvest and hunger or help (P118) from 1 August to 31 July after it; the
//    old E-M3 (1 November after the bad harvest to 31 July) as a report;
//  - E-M12: the first P seeds of the corta (--pares, 5) again with the larder
//    off: the same hash every day.
// Hunger (§15.8): a member of the house below 80 % of the need 7 days in a
// row (the food's hunger counter, P106: the house's ration alone never goes
// below 80 %); its first day is the start of the episode. The exact colour is the larder's (with hysteresis).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "text_game.hpp"

using namespace galsim;
using namespace galsim::larder_code;

// E3a (e3.cpp): economia.md §17.9.
int run_e3(std::int64_t seeds, std::int64_t years, std::int64_t bad_seeds, std::int64_t pairs, bool check);
int run_e3c(std::int64_t seeds, bool check);  // E3c: E-M5 (e3c.cpp)
int run_e4(std::int64_t seeds, std::int64_t years, std::int64_t pairs, bool check);  // E4a (e4.cpp)
int run_no_bond(std::int64_t seeds, std::int64_t years, bool check);  // decision 0105 75 a: LS1-LS5 (no_bond.cpp)
int run_tm(std::int64_t seeds, std::int64_t years, bool check);  // E3c: TM1, TM2 (P1680; e3c.cpp)
int run_paste(std::int64_t seeds, std::int64_t years, bool check);  // E3c: MP1, the mesa pasted (e3c.cpp)
// Despensa v2 (despensa2.cpp): DV2-DV5 of despensa-v2.md §8.
int run_despensa2(std::int64_t seeds, std::int64_t years, std::int64_t long_seeds, std::int64_t long_years, std::int64_t bad_seeds,
                  std::int32_t seed_up_days,
                  std::int32_t short_days, std::string_view only, bool check);
// --permanencia DIAS: comida_permanencia_dias (P1404) for DV2 (0: the data's).
void set_despensa2_food_hold(std::int32_t days);

namespace {

class Timer final : public SystemObserver {
public:
    std::size_t index = SIZE_MAX;
    std::chrono::steady_clock::time_point start;
    std::int64_t total_ns = 0;
    void before(std::size_t i) override {
        if (i == index) start = std::chrono::steady_clock::now();
    }
    void after(std::size_t i) override {
        if (i == index) total_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
    }
};

struct Tally {
    std::int64_t yes = 0;
    std::int64_t n = 0;
    double pct() const { return n > 0 ? 100.0 * static_cast<double>(yes) / static_cast<double>(n) : 0.0; }
};

struct Totals {
    // E-M1
    std::int64_t days = 0;
    std::int64_t book_fails = 0;
    std::int64_t arrow_fails = 0;
    // E-M2
    Tally foreseen;  // hunger episodes of houses that existed 30 days before: red 30 days before
    // E-M2b, E-M2c (1 March) by year class (0 normal, 1 scarce, 2 bad)
    std::array<Tally, 3> green_hungry{};
    std::array<Tally, 3> red_hungry{};
    // E-M2c of 1 September and 1 December (P1015)
    Tally red_september;
    Tally red_december;
    // E-M3 (P1014): lights of 1 March before the bad harvest, the 12 months after it
    std::array<Tally, 3> bad_after{};  // by colour
    // The old E-M3 (report): lights of 1 November after the bad harvest, to 31 July
    std::array<Tally, 3> bad_old{};
    // E-M10
    std::int64_t changes = 0;
    double house_years = 0;
    double worst_changes = 0;
    // E-M11
    Tally two_ok;
    Tally one_ok;
    Tally range_ok;
    Tally colour_ok;  // days with trust >= 60
    // E-M13
    std::int64_t house_warnings = 0;
    std::array<std::int64_t, 5> warning_kinds{};  // by larder_code::kWarn...
    std::int64_t rumours = 0;
    std::int64_t house_days = 0;
    std::array<std::int64_t, 4> colour_days{};  // red, amber, green, none (report)
    std::array<std::array<std::int64_t, 3>, 12> month_colour{};  // by month: red, amber, green
    // E-M14: the same in normal years only
    std::array<std::array<std::int64_t, 3>, 12> month_normal{};
    std::int64_t month_normal_days() const {
        std::int64_t n = 0;
        for (const auto& m : month_normal) n += m[0] + m[1] + m[2];
        return n;
    }
    std::array<std::int64_t, 3> castro_warnings{};
    std::array<std::int64_t, 3> class_days{};
    // E-M9
    std::int64_t larder_ns = 0;
    std::int64_t person_days = 0;
    // E-M18 (E2a): days x houses whose classes do not sum to the food, and the
    // milk left at the end of the day (P1086: a report until E2c).
    std::int64_t class_fails = 0;
    std::int64_t class_checks = 0;
    std::int64_t class_negative = 0;
    std::int64_t milk_left = 0;   // kcal summed over the days
    std::int64_t milk_total = 0;  // the ledger's milk
    // E2c: E-M19 (sowing less for lack of seed, normal years: house-years) and
    // P1215 (what the card shows says what the light says).
    std::int64_t sown_less_events = 0;
    std::int64_t sown_less_m2 = 0;
    std::int64_t sown_less_house_years = 0;  // distinct (house, agricultural year) in normal years
    std::int64_t units_checks = 0;
    std::int64_t units_fails = 0;
    std::int64_t units_hysteresis = 0;  // red kept by the hysteresis above lo justo (report)
    // E2c-2 (§16.8): loans, refusals, P118, repayments and hunger.
    std::array<std::int64_t, 3> loans{};        // by year class
    std::array<std::int64_t, 3> loan_days{};    // castro-days by year class (for loans a year)
    std::int64_t asked = 0;                     // loans + refusals
    std::int64_t refused = 0;
    std::array<std::int64_t, 3> refused_why{};  // no spare, said no, overdue here
    std::int64_t asking_houses = 0;             // distinct (house, week) that asked
    std::int64_t p118 = 0;
    std::int64_t repaid_all = 0;
    std::int64_t repaid_in_time = 0;
    std::int64_t overdue = 0;
    std::array<std::int64_t, 5> forgiven{};
    std::int64_t debts_made = 0;
    std::int64_t hunger_house_days = 0;   // malos: a member 7 days below 80 %
    std::int64_t hunger_kin_days = 0;     // corta, normal years: the same, houses with some bond (P1232)
    std::int64_t requests = 0;            // P1232, P1236: from lending_stats
    std::int64_t served = 0;
    std::int64_t said_no = 0;
    std::int64_t none_could = 0;
    std::int64_t p118_kin = 0;            // P1249: P118 in houses with some bond, normal years
    std::array<std::int64_t, 3> hunger_why{};  // P1247: all others red, the house not red, grade-1 kin out of red
    std::map<std::tuple<std::uint64_t, std::uint32_t, std::int32_t>, std::int64_t> asked_house;  // (seed, house, year)  // E-M21: asks a house received, by year
    std::int64_t house_years_e21 = 0;
    std::int64_t red_weeks = 0;           // weekly red houses (normal years) ...
    std::int64_t red_with_sibling = 0;    // ... with a grade-1 kin house in amber or green
    std::int64_t hunger_deaths = 0;       // malos
    std::int64_t debt_conflicts = 0;      // E-M20 (corta): conflicts opened by an overdue debt
    std::int64_t inside_conflicts = 0;    // E-M20: all the conflicts inside the castro (scale A)
    std::int64_t work_conflicts = 0;      // E-M20: of them, cause 2 «trabajo» (turns and debts)
    std::int64_t castro_years = 0;        // E-M20
    std::int64_t seed_short = 0;          // E-M19 (corta): short of seed on an asking day
    std::int64_t seed_kin_grain = 0;      // ... with a kin with grain of the crop above its seed
    std::int64_t seed_requests = 0;       // E-M19 (corta): asks for seed (P1067)
    std::int64_t seed_loans = 0;          // ... lent
    std::vector<double> march_weeks;      // corta: weeks of food of each house on 1 March
    std::int64_t hints = 0;       // P1228: cards with «(aún justo)» or «(aún al margen)»
    std::int64_t hint_fails = 0;  // a light kept without its hint, or a hint without one
    std::array<std::int64_t, food_code::kClasses> class_kcal{};  // 1 March, summed
    // E-M17 (E2b): the harvest inside the range seen 60, 30 and 7 days before,
    // and the width at 7 days over the width at 60.
    std::array<Tally, 3> forecast_in{};
    double width_ratio_sum = 0;
    std::int64_t width_ratio_n = 0;
    std::int64_t forecast_skipped = 0;  // harvests with the rain at the harvest (E)
    // The QA of the E2 (§16.16): the beans (P1197, Iria), «de qué» = «Comida»
    // (P1200), no closed range (P1203) and no seed warning under 1 kg (P1204).
    std::array<Tally, 3> beans_houses{};  // houses with beans on 1-III, 1-VI and 1-IX
    std::array<Tally, 3> beans_castro{};  // castros with beans on those days
    std::array<std::int64_t, 3> beans_kcal{};  // the beans in the food on those days
    std::array<std::int64_t, 3> food_kcal{};
    std::int64_t eaten_beans = 0;
    std::int64_t eaten_classes = 0;
    std::int64_t kinds_checks = 0;
    std::int64_t kinds_fails = 0;
    std::int64_t ranges = 0;
    std::int64_t ranges_closed = 0;   // «entre N y N»: never (shown as «unos N kg»)
    std::int64_t ranges_single = 0;   // told as «unos N kg»
    std::int64_t ranges_outside = 0;  // the range seen does not hold the exact one
    std::int64_t seed_warnings = 0;
    std::int64_t seed_warnings_small = 0;  // short < 1 kg and its grain covers it
    // E-M17b (P1194): the mean error of the centre, |reaped - centre| / reaped, at 60, 30 and 7 days.
    std::array<double, 3> centre_error{};
    std::array<std::int64_t, 3> centre_n{};
    // E-M12
    std::int64_t pairs = 0;
    std::int64_t pair_fails = 0;
};

struct HouseTrack {
    std::uint8_t colour = kNoColour;
    std::int64_t first = -1;
    std::int64_t last = -1;
    std::int64_t changes = 0;
    std::int64_t short_run = 0;     // days in a row below 80 %
    bool hungry = false;            // inside an episode
    std::map<std::int64_t, std::uint8_t> colours;  // day -> colour (for E-M2's 30 days before)
};

bool g_without_e1c = false;
bool g_without_e2 = false;

FoundingOptions options(bool larder) {
    FoundingOptions o;
    o.prestige = true;
    o.conflicts = true;
    o.mountain = true;
    o.larder = larder;
    return o;
}

const std::string kDataDir = GALSIM_DATA_DIR;

std::int32_t doy_of(const World& w) { return w.date().day_of_year; }

// One game of the corta or of the malos.
bool play(std::uint64_t seed, std::int64_t years, bool bad, bool detail, Totals& t) {
    FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, options(true));
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    if (bad) s.food->force_next_year(food_code::kBadYear);
    if (g_without_e1c) s.larder->set_e1c_for_test(false);
    s.food->set_lending(!g_without_e2);  // E2c-2: off by default in the core until it passes
    Timer timer;
    timer.index = world.system_count() - 1;  // the larder is the last
    world.set_observer(&timer);
    const LarderData& data = s.larder->data();
    const Fixed hy = data.params.hysteresis;
    std::map<PersonId, HouseTrack> houses;
    // E-M2b/E-M2c/E-M3: the houses lit on a day and a window [from, until]
    // where their hunger or help counts.
    struct Watch {
        PersonId house;
        std::uint8_t colour;
        bool hungry = false;
        bool helped = false;
    };
    enum WatchKind : std::uint8_t { kMarch, kSeptember, kDecember, kBadOld, kBadNew };
    struct WatchSet {
        WatchKind kind;
        std::uint8_t year_class;
        std::int64_t from;
        std::int64_t until;
        std::vector<Watch> houses;
    };
    std::vector<WatchSet> watches;
    // E-M17: the ranges seen before each harvest, by (house, crop): [lead] = {lo, hi}.
    struct Seen3 {
        std::array<std::int64_t, 3> lo{-1, -1, -1};
        std::array<std::int64_t, 3> hi{-1, -1, -1};
    };
    std::map<std::pair<PersonId, std::uint8_t>, Seen3> ranges;
    static constexpr std::array<std::int64_t, 3> kLeads = {60, 30, 7};
    std::set<std::pair<std::uint32_t, std::int32_t>> sown_less_seen;
    bool bad_old_open = false;
    bool bad_new_open = false;
    const std::int64_t end = world.days_elapsed() + years * kDaysPerYear;
    while (world.days_elapsed() < end) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::int32_t doy = doy_of(world);
        const LarderCastro* c = s.larder->castro(s.founded);
        if (c == nullptr) continue;
        const std::span<const LarderHouse> hs = s.larder->houses(s.founded);
        t.person_days += static_cast<std::int64_t>(world.people().living().size());
        // E-M1
        std::int64_t sum = 0;
        for (const LarderHouse& h : hs) sum += h.food + h.reserve;
        ++t.days;
        if (sum != c->stores || c->stores != s.food->ledger(s.founded)->stores()) {
            ++t.book_fails;
            if (detail) std::printf("  día %lld: casas %lld, libro %lld\n", static_cast<long long>(today), static_cast<long long>(sum),
                                    static_cast<long long>(c->stores));
        }
        if (c->arrow_days > 0) {
            const FoodLedger& w = c->week;
            if (c->in_kcal - c->out_kcal != w.stores() - w.initial - w.harvested - w.seed_to_food + w.seed_from_food) ++t.arrow_fails;
        }
        t.milk_left += s.food->milk_spare_today();
        // E-M18: the classes of every house sum to its food (E2a).
        for (const HouseFood& hf : s.food->houses_processed(world, s.founded)) {
            ++t.class_checks;
            std::int64_t total = 0;
            for (const std::int64_t v : hf.classes) {
                total += v;
                t.class_negative += v < 0 ? 1 : 0;
            }
            if (total != hf.food) ++t.class_fails;
            if (doy == 59 && !bad) {
                for (std::size_t k = 0; k < food_code::kClasses; ++k) t.class_kcal[k] += hf.classes[k];
            }
        }
        // E-M17 (§16.8): the forecast 60, 30 and 7 days before each harvest.
        if (!bad) {
            const FoodParams& fp = s.food->data().params;
            for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
                const std::int32_t hday = crop == food_code::kBean ? fp.day_harvest_beans
                                          : crop == food_code::kMillet || crop == food_code::kFoxtail ? fp.day_harvest_millets
                                                                                                      : fp.day_harvest_winter;
                const std::int64_t ahead = (hday - doy + kDaysPerYear) % kDaysPerYear;
                for (std::size_t li = 0; li < 3; ++li) {
                    if (ahead != kLeads[li]) continue;
                    for (const LarderHouse& h : hs) {
                        if (h.area_m2[crop] <= 0) continue;
                        const HarvestForecast fc = s.food->harvest_forecast(world, s.founded, h.members, h.area_m2[crop], crop);
                        if (!fc.on) continue;
                        Seen3& r = ranges[{h.house, static_cast<std::uint8_t>(crop)}];
                        r.lo[li] = fc.kg_lo;
                        r.hi[li] = fc.kg_hi;
                    }
                }
            }
            const bool rain = s.food->weather().has(food_code::kHarvestRain);
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind != event_kind::kHarvest) continue;
                const auto key = std::make_pair(static_cast<PersonId>(e.subject), static_cast<std::uint8_t>(e.object));
                const auto it = ranges.find(key);
                if (it == ranges.end()) continue;
                const Seen3 r = it->second;
                ranges.erase(it);
                if (rain && s.food->data().response[e.object][food_code::kHarvestRain] < Fixed::one()) {
                    ++t.forecast_skipped;
                    continue;
                }
                for (std::size_t li = 0; li < 3; ++li) {
                    if (r.lo[li] < 0) continue;
                    if (e.value > 0) {
                        const double centre = static_cast<double>(r.lo[li] + r.hi[li]) / 2.0;
                        t.centre_error[li] += std::abs(static_cast<double>(e.value) - centre) / static_cast<double>(e.value);
                        ++t.centre_n[li];
                    }
                    ++t.forecast_in[li].n;
                    t.forecast_in[li].yes += r.lo[li] <= e.value && e.value <= r.hi[li] + 1 ? 1 : 0;
                }
                if (r.lo[0] >= 0 && r.lo[2] >= 0 && r.hi[0] > r.lo[0]) {
                    t.width_ratio_sum += static_cast<double>(r.hi[2] - r.lo[2]) / static_cast<double>(r.hi[0] - r.lo[0]);
                    ++t.width_ratio_n;
                }
            }
        }
        // The QA of the E2 (§16.16).
        if (!bad) {
            const food_classes::Classes& eaten = s.food->eaten_today();
            for (std::size_t k = 0; k < food_code::kClasses; ++k) t.eaten_classes += eaten[k];
            t.eaten_beans += eaten[food_code::kBean];
            const std::size_t at = doy == 59 ? 0 : doy == 151 ? 1 : doy == 243 ? 2 : 3;
            if (at < 3) {
                bool any = false;
                for (const LarderHouse& h : hs) {
                    t.beans_kcal[at] += h.classes[food_code::kBean];
                    t.food_kcal[at] += h.food - h.acorns;
                    ++t.beans_houses[at].n;
                    const bool has = h.classes[food_code::kBean] > 0;
                    t.beans_houses[at].yes += has ? 1 : 0;
                    any = any || has;
                }
                ++t.beans_castro[at].n;
                t.beans_castro[at].yes += any ? 1 : 0;
            }
            if (today % 7 == 3) {
                for (const LarderHouse& h : hs) {
                    std::int64_t kinds_sum = 0;
                    std::int64_t classes = 0;
                    for (std::size_t k = 0; k <= food_code::kClassMeat; ++k) {
                        kinds_sum += s.larder->class_kg(h, k);
                        classes += s.larder->class_grams(h, k) > 0 ? 1 : 0;
                    }
                    ++t.kinds_checks;
                    const std::int64_t diff = kinds_sum - s.larder->grain_kg(h);  // «de qué» is without the acorns (P1537)
                    t.kinds_fails += (diff < 0 ? -diff : diff) > classes ? 1 : 0;
                    for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
                        if (h.area_m2[crop] <= 0) continue;
                        const HarvestForecast fc = s.food->harvest_forecast(world, s.founded, h.members, h.area_m2[crop], crop);
                        if (!fc.on) continue;
                        for (const std::int32_t tv : {75, 45, 15}) {
                            const larder_rules::Range r = larder_rules::see_range(data, kRealistic, fc.kg_lo, fc.kg_hi, tv);
                            ++t.ranges;
                            t.ranges_single += r.single ? 1 : 0;
                            t.ranges_closed += !r.single && r.lo == r.hi ? 1 : 0;
                            t.ranges_outside += r.lo > fc.kg_lo || r.hi < fc.kg_hi ? 1 : 0;
                        }
                    }
                }
            }
            const Fixed kcal_per_g = s.food->data().params.kcal_per_kg / Fixed::from_int(1000);
            for (const LarderWarning& w : s.larder->warnings(s.founded, today, today)) {
                if (w.kind != kWarnSeed && w.kind != kWarnBoth) continue;
                for (const LarderHouse& h : hs) {
                    if (h.house != w.house) continue;
                    for (std::size_t sc = 0; sc < food_code::kCrops; ++sc) {
                        if (((static_cast<unsigned>(w.crops) >> sc) & 1U) == 0) continue;
                        ++t.seed_warnings;
                        const std::int64_t short_g = h.seed_short_g[sc];
                        t.seed_warnings_small += short_g < 1000 && h.classes[sc] >= (kcal_per_g * Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(short_g, 1'000'000)))).floor_int() ? 1 : 0;
                    }
                }
            }
        }
        // E-M13: today's warnings, by the class of the agricultural year.
        if (!bad) {
            const std::uint8_t cls = std::min<std::uint8_t>(s.food->weather().year_class, 2);
            ++t.class_days[cls];
            for (const LarderWarning& w : s.larder->warnings(s.founded, today, today)) {
                ++t.castro_warnings[cls];
                ++t.warning_kinds[std::min<std::size_t>(w.kind, 4)];
                if (w.kind != kWarnCastro) ++t.house_warnings;
                t.rumours += w.rumour ? 1 : 0;
            }
        }
        // Houses: lights, changes, hunger (E-M2, E-M10).
        for (const LarderHouse& h : hs) {
            HouseTrack& tr = houses[h.house];
            if (tr.first < 0) tr.first = today;
            if (tr.last == today - 1 && tr.colour != kNoColour && h.colour[kFood] != tr.colour) ++tr.changes;
            tr.colour = h.colour[kFood];
            tr.last = today;
            tr.colours[today] = h.colour[kFood];
            // Hunger (§15.8): a member below umbral_hambre (80 %) 7 days in a row (the food's counter, P106).
            tr.short_run = h.max_hunger >= 7 ? tr.short_run + 1 : 0;
            if (tr.short_run == 1 && !tr.hungry) {
                tr.hungry = true;
                const std::int64_t start = today - 6;
                const auto before = tr.colours.find(start - 30);
                if (before != tr.colours.end()) {
                    ++t.foreseen.n;
                    t.foreseen.yes += before->second == kRed ? 1 : 0;
                    if (detail && before->second != kRed) {
                        std::printf("  casa %u: hambre desde el día %lld sin rojo 30 días antes\n", h.house,
                                    static_cast<long long>(start));
                    }
                }
                for (WatchSet& ws : watches) {
                    if (today < ws.from || today > ws.until) continue;
                    for (Watch& wt : ws.houses) wt.hungry = wt.hungry || wt.house == h.house;
                }
            }
            if (tr.short_run == 0) tr.hungry = false;
            if (bad) continue;
            ++t.house_days;
            ++t.colour_days[std::min<std::size_t>(h.colour[kFood], 3)];
            if (h.colour[kFood] < 3) {
                ++t.month_colour[static_cast<std::size_t>(month_of(doy))][h.colour[kFood]];
                if (s.food->weather().year_class == food_code::kNormalYear) {
                    ++t.month_normal[static_cast<std::size_t>(month_of(doy))][h.colour[kFood]];
                }
            }
        }
        if (!bad && s.food->weather().year_class == food_code::kNormalYear) {
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind != event_kind::kSownLess) continue;
                ++t.sown_less_events;
                t.sown_less_m2 += e.value;
                if (sown_less_seen.insert({e.subject, s.food->weather().year}).second) ++t.sown_less_house_years;
            }
        }
        if (!bad && today % 7 == 5) {
            // P1215: Comida ≥ lo justo (in the kilos seen, ±1 kg) iff the light
            // without hysteresis is not red.
            for (const LarderHouse& h : hs) {
                const std::int64_t q = s.larder->food_kg(h);
                const std::int64_t just = s.larder->just_kg(h);
                const std::uint8_t plain = larder_rules::colour(h.food, h.food_just, h.food_margin, kNoColour, data.params.hysteresis);
                ++t.units_checks;
                if (q >= just + 1 && plain == kRed) ++t.units_fails;
                if (q + 1 < just && plain != kRed) ++t.units_fails;
                if (q >= just + 1 && h.colour[kFood] == kRed) ++t.units_hysteresis;
                // P1228: every light the hysteresis keeps carries its hint, and no other.
                const bool differs = h.colour[kFood] != plain;
                const bool hinted = larder_rules::hint(h.colour[kFood], plain) != 0;
                t.hints += hinted ? 1 : 0;
                if (differs != hinted) ++t.hint_fails;
            }
        }
        {
            const std::size_t cls = std::min<std::size_t>(s.food->weather().year_class, 2);
            ++t.loan_days[cls];
            for (const Event& e : world.events().between(today, today)) {
                switch (e.kind) {
                    case event_kind::kLoan:
                        if (!bad) ++t.asked_house[{seed, e.subject, s.food->weather().year}];
                        ++t.loans[cls];
                        ++t.asked;
                        t.debts_made += loan_value::field(e.value, 2) == loan_value::kAsked ? 1 : 0;
                        break;
                    case event_kind::kLoanRefused:
                        ++t.refused;
                        ++t.asked;
                        ++t.refused_why[std::min<std::size_t>(loan_value::field(e.value, 0), 2)];
                        if (!bad && e.subject != 0) ++t.asked_house[{seed, e.subject, s.food->weather().year}];
                        break;
                    case event_kind::kFoodHelp:
                        if (!bad) ++t.p118;
                        if (!bad && cls == 0) {
                            for (const LarderHouse& h : hs) {
                                if (h.house != e.object) continue;
                                bool kin = false;
                                for (const LarderHouse& o : hs) {
                                    if (o.house != h.house && !kin) kin = s.food->house_bond(world, h.members, o.members) > 0;
                                }
                                t.p118_kin += kin ? 1 : 0;
                            }
                        }
                        break;
                    case event_kind::kRepaid:
                        if ((loan_value::field(e.value, 0) & loan_value::kAll) != 0) {
                            ++t.repaid_all;
                            t.repaid_in_time += (loan_value::field(e.value, 0) & loan_value::kInTime) != 0 ? 1 : 0;
                        }
                        break;
                    case event_kind::kDebtOverdue: ++t.overdue; break;
                    case event_kind::kDebtForgiven: ++t.forgiven[std::min<std::size_t>(loan_value::field(e.value, 0), 4)]; break;
                    default: break;
                }
            }
            if (bad) {
                for (const LarderHouse& h : hs) t.hunger_house_days += h.max_hunger >= 7 ? 1 : 0;
            }
            if (!bad && s.food->weather().year_class == food_code::kNormalYear) {
                for (const LarderHouse& h : hs) {
                    if (h.max_hunger < 7) continue;
                    bool kin = false;
                    bool others_red = true;
                    bool sibling_out = false;
                    for (const LarderHouse& o : hs) {
                        if (o.house == h.house) continue;
                        const std::uint8_t bond = s.food->house_bond(world, h.members, o.members);
                        kin = kin || bond > 0;
                        others_red = others_red && o.colour[kFood] == kRed;
                        sibling_out = sibling_out || (bond == 1 && o.colour[kFood] != kRed);
                    }
                    t.hunger_kin_days += kin ? 1 : 0;
                    if (kin) {
                        // P1247: where the hunger of the houses with kin comes from (report).
                        t.hunger_why[0] += others_red ? 1 : 0;
                        t.hunger_why[1] += h.colour[kFood] != kRed ? 1 : 0;
                        t.hunger_why[2] += sibling_out ? 1 : 0;
                    }
                }
                if (today % 7 == 1) {
                    for (const LarderHouse& h : hs) {
                        if (h.colour[kFood] != kRed) continue;
                        ++t.red_weeks;
                        bool sibling = false;
                        for (const LarderHouse& o : hs) {
                            if (o.house == h.house || sibling || o.colour[kFood] == kRed) continue;
                            sibling = s.food->house_bond(world, h.members, o.members) == 1;
                        }
                        t.red_with_sibling += sibling ? 1 : 0;
                    }
                }
            }
            if (!bad && doy == 59) {
                for (const LarderHouse& h : hs) {
                    if (h.need_day > 0) t.march_weeks.push_back(static_cast<double>(h.food) / static_cast<double>(h.need_day * 7));
                }
            }
        }
        for (const Event& e : world.events().between(today, today)) {
            // P1195: a loan received counts as help for E-M3, as P118.
            if (e.kind != event_kind::kFoodHelp && e.kind != event_kind::kLoan) continue;
            for (WatchSet& ws : watches) {
                if (today < ws.from || today > ws.until) continue;
                for (Watch& wt : ws.houses) wt.helped = wt.helped || wt.house == e.object;
            }
        }
        // E-M11, weekly with each house's trust.
        if (today % 7 == 0) {
            std::map<PersonId, std::int32_t> trust;
            for (const auto& [id, tv] : s.larder->trusts(world)) trust[id] = tv;
            for (const LarderHouse& h : hs) {
                const std::int64_t q = s.larder->kg_of(h.food);
                if (q < data.params.almost_nothing_kg) continue;
                const Fixed shift = s.larder->range_draw(world, h.house);
                for (const std::int32_t tv : {75, 45, 15}) {
                    const Seen seen = larder_rules::see_amount(data, kRealistic, q, tv, shift, data.params.almost_nothing_kg);
                    const std::int64_t err = std::abs(seen.value - q);
                    if (seen.how == kTwoDigits) {
                        ++t.two_ok.n;
                        t.two_ok.yes += err * 100 <= q * 5 ? 1 : 0;
                    } else if (seen.how == kOneDigit) {
                        ++t.one_ok.n;
                        t.one_ok.yes += err * 100 <= q * 50 ? 1 : 0;
                    } else if (seen.how == kRange) {
                        ++t.range_ok.n;
                        t.range_ok.yes += seen.lo <= q && q <= seen.hi ? 1 : 0;
                    }
                }
                const auto it = trust.find(h.house);
                if (it != trust.end() && it->second >= 60) {
                    Seen seen = larder_rules::see_amount(data, kRealistic, q, it->second, shift, data.params.almost_nothing_kg);
                    const std::uint8_t known = larder_rules::seen_colour(seen, s.larder->kg_of(h.food_just),
                                                                         s.larder->kg_of(h.food_margin), h.previous[kFood], hy);
                    ++t.colour_ok.n;
                    t.colour_ok.yes += known == h.colour[kFood] ? 1 : 0;
                }
            }
        }
        // E-M2b/E-M2c (1 March, 1 September, 1 December) and E-M3 (1 March
        // before the bad harvest; the old one, 1 November after it).
        const std::uint8_t year_class = std::min<std::uint8_t>(s.food->weather().year_class, 2);
        for (WatchSet& ws : watches) {
            if (today != ws.until) continue;
            for (const Watch& wt : ws.houses) {
                const bool hit = wt.hungry || wt.helped;
                const auto add = [&](Tally& tl, bool yes) {
                    ++tl.n;
                    tl.yes += yes ? 1 : 0;
                };
                switch (ws.kind) {
                    case kMarch:
                        if (wt.colour == kGreen) add(t.green_hungry[ws.year_class], wt.hungry);
                        if (wt.colour == kRed) add(t.red_hungry[ws.year_class], hit);
                        break;
                    case kSeptember:
                        if (wt.colour == kRed) add(t.red_september, hit);
                        break;
                    case kDecember:
                        if (wt.colour == kRed) add(t.red_december, hit);
                        break;
                    case kBadOld:
                        if (wt.colour < 3) add(t.bad_old[wt.colour], wt.hungry);
                        break;
                    case kBadNew:
                        if (wt.colour < 3) add(t.bad_after[wt.colour], hit);
                        break;
                }
            }
        }
        std::erase_if(watches, [&](const WatchSet& ws) { return today >= ws.until; });
        const auto open = [&](WatchKind kind, std::int64_t from, std::int64_t until) {
            WatchSet ws{kind, year_class, from, until, {}};
            for (const LarderHouse& h : hs) ws.houses.push_back(Watch{h.house, h.colour[kFood]});
            watches.push_back(std::move(ws));
        };
        // Up to the next 31 July (doy 211).
        const std::int64_t to_july = (211 - doy + kDaysPerYear) % kDaysPerYear;
        const bool bad_year = s.food->weather().year_class == food_code::kBadYear;
        if (!bad) {
            if (doy == 59) open(kMarch, today, today + to_july);
            if (doy == 243) open(kSeptember, today, today + to_july);
            if (doy == 334) open(kDecember, today, today + to_july);
        } else {
            if (doy == 304 && bad_year && !bad_old_open) {
                bad_old_open = true;
                open(kBadOld, today, today + to_july);
            }
            // 1 March of the bad agricultural year: the twelve months after its harvest.
            if (doy == 59 && bad_year && !bad_new_open) {
                bad_new_open = true;
                open(kBadNew, today + to_july + 1, today + to_july + kDaysPerYear);
            }
        }
    }
    world.set_observer(nullptr);
    t.milk_total += s.food->ledger(s.founded)->milk;
    // E-M13: the warnings of the game (kept historia_dias days: read them as they come is the tool's job).
    for (const auto& [id, tr] : houses) {
        if (bad) break;
        const double yrs = std::max(1.0, static_cast<double>(tr.last - tr.first + 1) / kDaysPerYear);
        t.changes += tr.changes;
        t.house_years += static_cast<double>(tr.last - tr.first + 1) / kDaysPerYear;
        t.worst_changes = std::max(t.worst_changes, static_cast<double>(tr.changes) / yrs);
    }
    t.larder_ns += timer.total_ns;
    if (bad) t.hunger_deaths += s.food->ledger(s.founded)->hunger_deaths;
    t.requests += s.food->lending_stats().requests;
    t.served += s.food->lending_stats().served;
    t.said_no += s.food->lending_stats().said_no;
    t.none_could += s.food->lending_stats().none_could;
    if (!bad) {
        t.seed_short += s.food->lending_stats().seed_short;
        t.seed_kin_grain += s.food->lending_stats().seed_kin_grain;
        t.seed_requests += s.food->lending_stats().seed_requests;
        t.seed_loans += s.food->lending_stats().seed_loans;
    }
    if (!bad && s.conflicts != nullptr) {
        // E-M20: the conflicts that an overdue debt opened (P1073), and the
        // share of the cause «trabajo» among those inside (conflictos.md §4.1).
        t.castro_years += years;
        for (const Conflict& c : s.conflicts->conflicts()) {
            if (!c.inside()) continue;
            ++t.inside_conflicts;
            if (c.cause != conflict_code::kCauseWork) continue;
            ++t.work_conflicts;
            t.debt_conflicts += c.site == conflict_value::kSiteDebt ? 1 : 0;
        }
    }
    return true;
}

bool pair(std::uint64_t seed, std::int64_t years, Totals& t) {
    FoundingSetup on = create_founding(seed, from_bce(300), kDataDir, options(true));
    FoundingSetup off = create_founding(seed, from_bce(300), kDataDir, options(false));
    if (!on || !off) return false;
    ++t.pairs;
    for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
        on.world->step_days(1);
        off.world->step_days(1);
        if (on.world->state_hash() != off.world->state_hash()) {
            ++t.pair_fails;
            return true;
        }
    }
    return true;
}


// ---- DS1-DS3 (calidad 0082, P1292-P1296): one voice of the larder, read from
// the text game as the player sees it (El común, no orders, day by day).
struct DsTotals {
    std::int64_t days = 0;
    std::int64_t rows = 0;
    std::int64_t ds1_short_green = 0;   // header «se acaba antes» and the table not red
    std::int64_t ds1_reach_red = 0;     // header «llega» and the table red
    std::int64_t ds1_bar = 0;           // the bar's «N casas en ROJO de comida» against the table's reds
    std::int64_t ds2 = 0;               // «casi nada» not in red
    std::int64_t ds3 = 0;               // a line of «la siega» without «del año que viene» from the harvest day
    std::int64_t ds3_lines = 0;         // lines of the larder from the harvest day on (seen)
    std::int64_t vive = 0;              // cells «vive al día» (shown, for the report)
    std::int64_t header_short = 0;      // houses the header puts in «se acaba antes»
    // QA 4 (P1535, §17.11): every screen against rule 2 (LarderHouse::reaches_harvest) and the table's word.
    std::int64_t reach_said = 0;        // «llega» / «no llega» said of a house (header, concord, news)
    std::int64_t reach_wrong = 0;       // ... against reaches_harvest
    std::int64_t word_wrong = 0;        // a state word (header group, concord) other than the table's
    std::int64_t unnamed = 0;           // a house in escasez or justo por ahora the header does not name
};

bool play_ds(std::uint64_t seed, std::int64_t years, DsTotals& t, bool detail) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = GALSIM_DATA_DIR;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    if (game == nullptr) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return false;
    }
    std::ostringstream sink;
    game->intro(sink);
    const std::int32_t harvest_doy = game->food()->data().params.day_harvest_winter;
    const std::int64_t end = game->world().days_elapsed() + years * kDaysPerYear;
    while (game->world().days_elapsed() < end) {
        const std::int64_t before = game->world().days_elapsed();
        sink.str({});
        (void)game->execute("dia", sink);
        const std::int64_t today = game->world().days_elapsed();
        if (today == before) {
            std::fprintf(stderr, "Semilla %llu: «dia» no avanza el día %lld.\n", static_cast<unsigned long long>(seed),
                         static_cast<long long>(today));
            return false;
        }
        ++t.days;
        const std::string header = game->food_header_text();
        const std::string table = game->larder_table_text();
        const std::string bar = game->larder_bar_text();
        const bool after_harvest = game->world().date().day_of_year >= harvest_doy;
        // The header's line and its parts.
        std::string_view line;
        for (std::size_t at = 0; at < header.size();) {
            const std::size_t nl = header.find('\n', at);
            const std::string_view l(header.data() + at, (nl == std::string::npos ? header.size() : nl) - at);
            if (l.starts_with("Comida: ")) line = l;
            at = nl == std::string::npos ? header.size() : nl + 1;
        }
        // P1535: the header «Comida: {estado} · {n} casa(s) en escasez (A, clause; B, clause) · {n} casa(s) justa(s) por ahora (…)».
        struct Named {
            std::string name;
            bool scarce = false;
            bool reaches = false;
        };
        std::vector<Named> named;
        for (std::size_t at = 0; at < line.size();) {
            std::size_t next = line.find(" · ", at);
            if (next == std::string_view::npos) next = line.size();
            const std::string_view part = line.substr(at, next - at);
            const std::size_t open = part.find(" (");
            const bool scarce = part.find(" en escasez (") != std::string_view::npos;
            if (open != std::string_view::npos && (scarce || part.find(" por ahora (") != std::string_view::npos)) {
                std::string_view inner = part.substr(open + 2);
                if (inner.ends_with(").")) inner.remove_suffix(2);
                if (inner.ends_with(")")) inner.remove_suffix(1);
                for (std::size_t a = 0; a <= inner.size();) {
                    std::size_t b = inner.find("; ", a);
                    if (b == std::string_view::npos) b = inner.size();
                    const std::string_view entry = inner.substr(a, b - a);
                    const std::size_t comma = entry.rfind(", ");
                    if (comma != std::string_view::npos) {
                        named.push_back({std::string(entry.substr(0, comma)), scarce, entry.substr(comma + 2).starts_with("llega a ")});
                    }
                    a = b + 2;
                }
            }
            at = next + std::strlen(" · ");
        }
        // The core's rule 2 of each house by the name every screen gives it.
        std::map<std::string, bool> reach_of;
        if (const LarderSystem* larder = game->bridge_systems().larder; larder != nullptr) {
            for (const LarderHouse& h : larder->houses(game->castro())) reach_of[game->larder_house_label(h.house)] = h.reaches_harvest();
        }
        const auto said_reach = [&](const std::string& name, bool reaches, std::string_view where) {
            const auto it = reach_of.find(name);
            if (it == reach_of.end()) return;
            ++t.reach_said;
            if (it->second != reaches) {
                ++t.reach_wrong;
                if (detail) std::printf("  DS1 día %lld (%.*s): %s %s\n", static_cast<long long>(today), static_cast<int>(where.size()), where.data(),
                                        name.c_str(), reaches ? "llega" : "no llega");
            }
        };
        for (const Named& n : named) said_reach(n.name, n.reaches, "cabecera");
        // The table's rows: the name before « (», the first light word is the food's.
        std::int64_t table_red = 0;
        bool in_rows = false;
        for (std::size_t at = 0; at < table.size();) {
            const std::size_t nl = table.find('\n', at);
            const std::string_view row(table.data() + at, (nl == std::string::npos ? table.size() : nl) - at);
            at = nl == std::string::npos ? table.size() : nl + 1;
            if (row.starts_with(" Casa ")) {
                in_rows = true;
                continue;
            }
            if (!in_rows || row.starts_with(" Castro ") || row.size() < 2) {
                in_rows = in_rows && !row.starts_with(" Castro ");
                continue;
            }
            const std::size_t paren = row.find(" (");
            if (paren == std::string_view::npos) continue;
            const std::string_view name = row.substr(1, paren - 1);
            std::size_t light = std::string_view::npos;
            std::string_view word;
            // Despensa v2: the five states (and «¿…?»); the old red is «escasez» or «justo por ahora».
            for (const std::string_view w : {std::string_view("  ESCASEZ"), std::string_view("  JUSTO POR AHORA"),
                                             std::string_view("  SUFICIENTE"), std::string_view("  PARA UN AÑO MALO"),
                                             std::string_view("  SOBRA"), std::string_view("  ¿ESCASEZ?"),
                                             std::string_view("  ¿JUSTO POR AHORA?"), std::string_view("  ¿SUFICIENTE?"),
                                             std::string_view("  ¿PARA UN AÑO MALO?"), std::string_view("  ¿SOBRA?")}) {
                const std::size_t p = row.find(w);
                if (p < light) {
                    light = p;
                    word = w;
                }
            }
            if (light == std::string_view::npos) continue;
            ++t.rows;
            const bool red = word.find("ESCASEZ") != std::string_view::npos || word.find("JUSTO POR AHORA") != std::string_view::npos;
            const bool green = word.find("AÑO MALO") != std::string_view::npos || word.find("SOBRA") != std::string_view::npos;
            table_red += red ? 1 : 0;
            const std::string_view cell = row.substr(paren, light - paren);
            if (cell.find("casi nada") != std::string_view::npos && !red) {
                ++t.ds2;
                if (detail) std::printf("  DS2 día %lld: %.*s\n", static_cast<long long>(today), static_cast<int>(row.size()), row.data());
            }
            t.vive += cell.find("vive al día") != std::string_view::npos ? 1 : 0;
            // P1535: a house in escasez or justo por ahora is named in its group; one named is so.
            const auto in_header = std::find_if(named.begin(), named.end(), [&](const Named& n) { return n.name == name; });
            const bool sure = word.find("¿") == std::string_view::npos;
            t.header_short += in_header != named.end() ? 1 : 0;
            if (in_header != named.end() && green) ++t.ds1_short_green;
            if (in_header == named.end() && red && sure) {
                ++t.unnamed;
                if (detail) std::printf("  DS1 día %lld: %.*s | %.*s\n", static_cast<long long>(today), static_cast<int>(line.size()),
                                        line.data(), static_cast<int>(row.size()), row.data());
            }
            if (in_header != named.end() && red && sure && in_header->scarce != (word.find("ESCASEZ") != std::string_view::npos)) ++t.word_wrong;
        }
        // The bar counts the houses in «escasez» and «va justa / van justas por ahora» of the same column.
        std::int64_t bar_red = 0;
        for (std::size_t at = bar.find(" · "); at != std::string::npos; at = bar.find(" · ", at + 1)) {
            const std::string_view part = std::string_view(bar).substr(at + std::strlen(" · "));
            if (part.empty() || part[0] < '0' || part[0] > '9') continue;
            const std::string_view one = part.substr(0, part.find(" · "));
            if (one.find(" en escasez") != std::string_view::npos || one.find(" justa por ahora") != std::string_view::npos ||
                one.find(" justas por ahora") != std::string_view::npos) {
                bar_red += std::atoll(std::string(one).c_str());
            }
        }
        if (bar_red != table_red) ++t.ds1_bar;
        // P1535: the concord and the news of today against rule 2 (the parte of «dia» is in the sink).
        const std::string parte = sink.str();
        for (std::size_t at = parte.find("los de "); at != std::string::npos; at = parte.find("los de ", at + 1)) {
            const std::size_t end_name = parte.find_first_of(" ", at + 7);
            if (end_name == std::string::npos) break;
            const std::string name = parte.substr(at + 7, end_name - at - 7);
            const std::string_view rest = std::string_view(parte).substr(end_name);
            if (rest.starts_with(" no les llega hasta")) said_reach(name, false, "concordia");
            if (rest.starts_with(" van justos por ahora") || rest.starts_with(" van en escasez")) said_reach(name, true, "concordia");
        }
        for (const auto& [day, l] : game->larder_lines_text(today, today)) {
            for (const char* start : {"A la casa de ", "La casa de "}) {
                if (!l.starts_with(start)) continue;
                const std::size_t from = std::strlen(start);
                for (const char* verb : {" no le llega la comida hasta", " está en escasez, pero llega", " está en escasez y no le llega"}) {
                    const std::size_t v = l.find(verb, from);
                    if (v != std::string::npos) said_reach(l.substr(from, v - from), std::string_view(verb).find("pero llega") != std::string_view::npos, "novedades");
                }
            }
        }
        // DS3: from the harvest day to the end of the year, «la siega» says which.
        if (after_harvest) {
            for (const auto& [day, l] : game->larder_lines_text(today, today)) {
                ++t.ds3_lines;
                for (std::size_t at = l.find("la siega"); at != std::string::npos; at = l.find("la siega", at + 1)) {
                    if (l.compare(at, std::strlen("la siega del año que viene"), "la siega del año que viene") != 0) {
                        ++t.ds3;
                        if (detail) std::printf("  DS3 día %lld: %s\n", static_cast<long long>(today), l.c_str());
                        break;
                    }
                }
            }
            for (const std::string_view l : {std::string_view(header), std::string_view(bar)}) {
                for (std::size_t at = l.find("la siega"); at != std::string_view::npos; at = l.find("la siega", at + 1)) {
                    if (l.substr(at).starts_with("la siega del año que viene")) continue;
                    ++t.ds3;
                    break;
                }
            }
        }
    }
    return true;
}

int main_ds(std::int64_t seeds, std::int64_t years, bool check, std::int64_t detail) {
    DsTotals t;
    const auto t0 = std::chrono::steady_clock::now();
    if (detail >= 0) return play_ds(static_cast<std::uint64_t>(detail), years, t, true) ? 0 : 1;
    for (std::int64_t k = 0; k < seeds; ++k) {
        if (!play_ds(static_cast<std::uint64_t>(k + 1), years, t, false)) return 1;
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("La despensa con una sola voz (calidad 0082, P1292-P1296): %lld partidas de %lld años, %lld días, %lld filas (%.0f s)\n",
                static_cast<long long>(seeds), static_cast<long long>(years), static_cast<long long>(t.days),
                static_cast<long long>(t.rows), secs);
    bool ok = true;
    const auto judge = [&](bool pass, const char* id, const std::string& text) {
        std::printf("  %-5s %s  %s\n", id, pass ? "CUMPLE  " : "NO CUMPLE", text.c_str());
        ok = ok && pass;
    };
    judge(t.ds1_short_green == 0 && t.unnamed == 0 && t.word_wrong == 0 && t.reach_wrong == 0 && t.ds1_bar == 0, "DS1",
          "cabecera con una casa nombrada que la tabla da por encima de justo: " + std::to_string(t.ds1_short_green) +
              "; casas en escasez o justo por ahora sin nombrar: " + std::to_string(t.unnamed) + "; palabra distinta de la de la tabla: " +
              std::to_string(t.word_wrong) + "; «llega»/«no llega» contra la regla de la siega (cabecera, concordia, novedades): " +
              std::to_string(t.reach_wrong) + " de " + std::to_string(t.reach_said) + "; días con la barra contando otras casas: " +
              std::to_string(t.ds1_bar) + " (objetivo 0; casas nombradas: " + std::to_string(t.header_short) + "; P1535)");
    judge(t.ds2 == 0, "DS2", "celdas «casi nada» que no están en ROJO: " + std::to_string(t.ds2) + " (objetivo 0; «vive al día»: " +
                                 std::to_string(t.vive) + ")");
    judge(t.ds3 == 0, "DS3", "desde la siega, «la siega» sin «del año que viene» (avisos, cabecera y barra): " + std::to_string(t.ds3) +
                                 " (objetivo 0; avisos vistos: " + std::to_string(t.ds3_lines) + ")");
    if (check && !ok) return 1;
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::int64_t years = 10;
    std::int64_t bad_seeds = 100;
    std::int64_t pairs = 5;
    std::string only;
    std::int64_t detail = -1;
    bool check = false;
    bool e1 = false;
    bool ds = false;
    std::int64_t ds_years = 2;
    bool e3 = false;
    bool e3c = false;
    bool e4 = false;
    std::int64_t tm_seeds = 100;  // TM1, TM2 (P1680)
    bool dv = false;
    std::int64_t long_seeds = 20;
    std::int64_t long_years = 20;
    std::int32_t short_days = 0;
    std::int32_t seed_up_days = 0;
    bool seeds_given = false;
    bool years_given = false;
    bool no_bond = false;
    bool bad_given = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto value = [&]() -> const char* { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--e1" || a == "--e2") e1 = true;
        else if (a == "--e3") e3 = true;
        else if (a == "--e3c") e3c = true;
        else if (a == "--e4") e4 = true;
        else if (a == "--tm") tm_seeds = std::atoll(value());
        else if (a == "--comprobar") check = true;
        else if (a == "--semillas") { seeds = std::atoll(value()); seeds_given = true; }
        else if (a == "--anios") { years = std::atoll(value()); years_given = true; }
        else if (a == "--malos") { bad_seeds = std::atoll(value()); bad_given = true; }
        else if (a == "--despensa2") dv = true;
        else if (a == "--largas") long_seeds = std::atoll(value());
        else if (a == "--anios-largas") long_years = std::atoll(value());
        else if (a == "--corto") short_days = static_cast<std::int32_t>(std::atoll(value()));
        else if (a == "--subir") seed_up_days = static_cast<std::int32_t>(std::atoll(value()));
        else if (a == "--permanencia") set_despensa2_food_hold(static_cast<std::int32_t>(std::atoll(value())));
        else if (a == "--pares") pairs = std::atoll(value());
        else if (a == "--solo") only = value();
        else if (a == "--detalle") detail = std::atoll(value());
        else if (a == "--sin-e1c") g_without_e1c = true;
        else if (a == "--sin-e2") g_without_e2 = true;
        else if (a == "--sin-lazo") no_bond = true;
        else if (a == "--ds") ds = true;
        else {
            std::fprintf(stderr,
                         "Uso: galsim_economy_criteria --e1|--e2|--e3|--e3c|--e4 [--sin-lazo] [--tm N] [--semillas N] [--anios Y] [--malos N] [--pares N] "
                         "[--solo corta|malos] [--detalle SEMILLA] [--sin-e1c] [--comprobar]\n       galsim_economy_criteria --despensa2 [--semillas N] [--anios Y] [--largas N] [--anios-largas Y] [--malos N] [--corto DIAS] [--subir DIAS] [--permanencia DIAS] [--solo corta|larga|malos] [--comprobar]\n       galsim_economy_criteria --ds [--semillas N] [--anios Y] [--detalle SEMILLA] [--comprobar]\n");
            return 2;
        }
    }
    // LS1-LS5 (decision 0105 75 a, P1904): 100 x 10 by default.
    if (no_bond) return run_no_bond(seeds_given ? seeds : 100, years_given ? years : 10, check);
    if (dv) {
        // DV2-DV5: 100 x 2, 20 x 20 and 50 x 3 of bad years by default (despensa-v2.md §8).
        return run_despensa2(seeds_given ? seeds : 100, years_given ? years : 2, long_seeds, long_years, bad_given ? bad_seeds : 50,
                             seed_up_days, short_days, only, check);
    }
    if (ds) {
        // DS1-DS3: 100 x 2 years by default (calidad-0082.md §3).
        for (int i = 1; i < argc; ++i) {
            if (std::string_view(argv[i]) == "--anios") ds_years = years;
        }
        return main_ds(seeds, ds_years, check, detail);
    }
    // E4a (§19.10): 20 x 10 of «regala» and «nunca», 200 pairs of a year.
    if (e4) return run_e4(seeds_given ? seeds : 20, years_given ? years : 10, pairs == 5 ? 200 : pairs, check);
    if (e3c) {
        // E-M5 (§17.9): 20 Una vida games by default; TM1, TM2 (P1680): 100 of 2 years.
        const int a = run_e3c(seeds_given ? seeds : 20, check);
        const int b = run_tm(tm_seeds, 2, check);
        const int c = run_paste(20, 2, check);  // MP1: 20 Una vida games of 2 years
        return a != 0 ? a : b != 0 ? b : c;
    }
    if (e3) return run_e3(seeds, years, bad_seeds == 100 ? 200 : bad_seeds, pairs == 5 ? 20 : pairs, check);
    if (!e1) {
        std::fprintf(stderr, "Hay criterios de E1, E2 y E3: añade --e1, --e2 o --e3.\n");
        return 2;
    }
    Totals t;
    if (detail >= 0) {
        std::printf("Detalle de la semilla %lld (%lld años):\n", static_cast<long long>(detail), static_cast<long long>(years));
        play(static_cast<std::uint64_t>(detail), years, false, true, t);
        return 0;
    }
    const auto t0 = std::chrono::steady_clock::now();
    if (only.empty() || only == "corta") {
        for (std::int64_t k = 0; k < seeds; ++k) {
            if (!play(static_cast<std::uint64_t>(k + 1), years, false, false, t)) return 1;
            if (k < pairs && !pair(static_cast<std::uint64_t>(k + 1), std::min<std::int64_t>(years, 3), t)) return 1;
        }
    }
    if (only.empty() || only == "malos") {
        for (std::int64_t k = 0; k < bad_seeds; ++k) {
            if (!play(static_cast<std::uint64_t>(1000 + k), 4, true, false, t)) return 1;
        }
    }
    // E2c-2 (§16.8): the same games without the help (only P118), and the
    // bad years with 200 seeds both ways (E-M4a).
    Totals off;
    Totals bad_on;
    Totals bad_off;
    const bool e2_pairs = only.empty() && !g_without_e2;
    if (e2_pairs) {
        g_without_e2 = true;
        for (std::int64_t k = 0; k < seeds; ++k) {
            if (!play(static_cast<std::uint64_t>(k + 1), years, false, false, off)) return 1;
        }
        for (std::int64_t k = 0; k < 200; ++k) {
            if (!play(static_cast<std::uint64_t>(2000 + k), 4, true, false, bad_off)) return 1;
        }
        g_without_e2 = false;
        for (std::int64_t k = 0; k < 200; ++k) {
            if (!play(static_cast<std::uint64_t>(2000 + k), 4, true, false, bad_on)) return 1;
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    bool ok = true;
    const auto judge = [&](bool pass, const char* id, const std::string& text) {
        std::printf("%-6s %s  %s\n", id, pass ? "cumple   " : "NO CUMPLE", text.c_str());
        ok = ok && pass;
    };
    const auto f = [](const char* fmt, auto... v) {
        char buf[512];
        std::snprintf(buf, sizeof buf, fmt, v...);
        return std::string(buf);
    };
    std::printf("Economía E1 y E2 · la despensa a la vista%s: %lld semillas x %lld años, %lld de años malos x 4 (%.0f s)\n\n",
                g_without_e1c ? " (sin E1c)" : "",
                static_cast<long long>(only == "malos" ? 0 : seeds), static_cast<long long>(years),
                static_cast<long long>(only == "corta" ? 0 : bad_seeds), secs);
    if (e2_pairs) {
        // E-M4a: the help saves lives (bad years, 200 seeds, with and without).
        const auto less = [](std::int64_t on, std::int64_t without) {
            return without > 0 ? 100.0 * static_cast<double>(without - on) / static_cast<double>(without) : 0.0;
        };
        // P1249: E-M4a, the kin keep a house from touching bottom (P118 in the
        // houses with some bond, normal years); E-M4a0, the help does no harm.
        const double p118_kin_less = less(t.p118_kin, off.p118_kin);
        judge(p118_kin_less >= 30.0, "E-M4a",
              f("los parientes evitan tocar fondo (años normales): P118 en casas con lazo %lld frente a %lld sin ayuda (%.1f %% menos; ≥ 30 %%)",
                static_cast<long long>(t.p118_kin), static_cast<long long>(off.p118_kin), p118_kin_less));
        const double kin_more = off.hunger_kin_days > 0
                                    ? 100.0 * static_cast<double>(t.hunger_kin_days - off.hunger_kin_days) / static_cast<double>(off.hunger_kin_days)
                                    : 0.0;
        judge(kin_more <= 5.0, "E-M4a0",
              f("la ayuda no hace daño: días de hambre de las casas con lazo (años normales) %lld frente a %lld sin ayuda (%+.1f %%; como mucho +5 %%)",
                static_cast<long long>(t.hunger_kin_days), static_cast<long long>(off.hunger_kin_days), kin_more));
        const auto share_of = [&](std::int64_t v) {
            return t.hunger_kin_days > 0 ? 100.0 * static_cast<double>(v) / static_cast<double>(t.hunger_kin_days) : 0.0;
        };
        std::printf("       (informe, P1247) días de hambre de las casas con lazo: todas las demás en rojo %.0f %%, la casa no está en rojo %.0f %%, un pariente de grado 1 fuera del rojo %.0f %%\n",
                    share_of(t.hunger_why[0]), share_of(t.hunger_why[1]), share_of(t.hunger_why[2]));
        const double days_less = less(bad_on.hunger_house_days, bad_off.hunger_house_days);
        judge(days_less <= 60.0, "E-M4a2",
              f("no es un granero común (años malos, 200 semillas): días de hambre %lld frente a %lld (%.1f %% menos; ≤ 60 %%); muertes por hambre %lld frente a %lld (informe)",
                static_cast<long long>(bad_on.hunger_house_days), static_cast<long long>(bad_off.hunger_house_days), days_less,
                static_cast<long long>(bad_on.hunger_deaths), static_cast<long long>(bad_off.hunger_deaths)));
        const double served = t.requests > 0 ? 100.0 * static_cast<double>(t.served) / static_cast<double>(t.requests) : 0.0;
        judge(t.requests > 0 && served >= 80.0, "E-M4c",
              f("pide a quien puede: de %lld peticiones con algún pariente por encima de su raya, %.1f %% reciben algo (≥ 80 %%); «nadie de los suyos tenía» %lld veces (informe)",
                static_cast<long long>(t.requests), served, static_cast<long long>(t.none_could)));
        // E-M21 (until E2d, the Una vida talk): how often one house is asked a year.
        {
            std::int64_t total = 0;
            std::int64_t worst = 0;
            std::int64_t over = 0;
            std::int64_t asked_years = 0;
            for (const auto& [key, count] : t.asked_house) {
                total += count;
                worst = std::max(worst, count);
                over += count > 6 ? 1 : 0;
                ++asked_years;
            }
            std::printf("       (informe) años-casa con alguna petición recibida: %lld; con más de 6: %lld\n",
                        static_cast<long long>(asked_years), static_cast<long long>(over));
            const double house_years = static_cast<double>(t.house_days) / kDaysPerYear;
            const double mean = house_years > 0 ? static_cast<double>(total) / house_years : 0.0;
            // P1258: only a report here; the worst year is judged with the E2d, on the talks of Una vida.
            std::printf("E-M21  (informe, P1258) peticiones que recibe una casa (años normales): %.2f al año de media, %lld el peor año de una casa (se juzga con la E2d en Una vida)\n",
                        mean, static_cast<long long>(worst));
        }
        // E-M4b: what is lent comes back.
        const std::int64_t closed = t.repaid_all + t.forgiven[loan_value::kCouldNot] + t.forgiven[loan_value::kNobodyLeft] +
                                    t.forgiven[loan_value::kNoHeir];
        const double in_time = t.repaid_all + t.overdue > 0 ? 100.0 * static_cast<double>(t.repaid_in_time) / static_cast<double>(t.repaid_all + t.overdue) : 0.0;
        const double back = closed > 0 ? 100.0 * static_cast<double>(t.repaid_all) / static_cast<double>(closed) : 0.0;
        const std::int64_t forgiven_all = t.forgiven[0] + t.forgiven[1] + t.forgiven[2];
        const double forgiven_pct = t.debts_made > 0 ? 100.0 * static_cast<double>(forgiven_all) / static_cast<double>(t.debts_made) : 0.0;
        judge(in_time >= 70.0 && back >= 85.0 && forgiven_pct <= 15.0, "E-M4b",
              f("se devuelve: a tiempo %.1f %% de las que pudieron (≥ 70 %%), devueltas %.1f %% de las cerradas (≥ 85 %%), perdonadas %.1f %% de las %lld deudas (≤ 15 %%: no pudo %lld, sin nadie que debiera %lld, sin quien cobre %lld); vencidas %lld",
                in_time, back, forgiven_pct, static_cast<long long>(t.debts_made), static_cast<long long>(t.forgiven[0]),
                static_cast<long long>(t.forgiven[1]), static_cast<long long>(t.forgiven[2]), static_cast<long long>(t.overdue)));
        // E-M20: the debts do not set the castro on fire (P1073).
        {
            const double per5 = t.castro_years > 0 ? 5.0 * static_cast<double>(t.debt_conflicts) / static_cast<double>(t.castro_years) : 0.0;
            const auto work_share = [](const Totals& x) {
                return x.inside_conflicts > 0 ? 100.0 * static_cast<double>(x.work_conflicts) / static_cast<double>(x.inside_conflicts) : 0.0;
            };
            const double share = work_share(t);
            // P1266: the 10-15 % of «trabajo» waits for the roga; here it must not go down.
            judge(per5 <= 1.0 && share >= work_share(off), "E-M20",
                  f("las deudas no incendian: %lld conflictos por deuda vencida en %lld años de castro (%.2f cada 5 años; ≤ 1); causa «trabajo» %.1f %% de los de dentro (%lld de %lld) frente a %.1f %% sin ayuda (no baja; el 10–15 %% con la roga, P1266)",
                    static_cast<long long>(t.debt_conflicts), static_cast<long long>(t.castro_years), per5, share,
                    static_cast<long long>(t.work_conflicts), static_cast<long long>(t.inside_conflicts), work_share(off)));
        }
        // E-M15: the help does not make the houses equal (1 March, p90 / p10).
        const auto ratio = [](std::vector<double> w) {
            if (w.size() < 10) return 0.0;
            std::sort(w.begin(), w.end());
            const double lo = w[w.size() / 10];
            const double hi = w[w.size() * 9 / 10];
            return lo > 0 ? hi / lo : 0.0;
        };
        const double r_on = ratio(t.march_weeks);
        const double r_off = ratio(off.march_weeks);
        judge(r_off > 0 && r_on >= 0.5 * r_off, "E-M15",
              f("la ayuda no iguala: semanas de comida el 1-III, percentil 90 ÷ 10, %.2f con ayuda frente a %.2f sin ella (≥ 50 %%)", r_on, r_off));
        // E-M16: how many loans.
        const auto per_year = [&](std::size_t k) {
            return t.loan_days[k] > 0 ? static_cast<double>(t.loans[k]) * kDaysPerYear / static_cast<double>(t.loan_days[k]) : 0.0;
        };
        const double normal = per_year(0);
        const double bad_year = bad_on.loan_days[2] > 0 ? static_cast<double>(bad_on.loans[2]) * kDaysPerYear / static_cast<double>(bad_on.loan_days[2]) : 0.0;
        // P1236: the refusals are the «said no» over the asks to whoever could give.
        const std::int64_t loans_all = t.loans[0] + t.loans[1] + t.loans[2];
        const double refusals = t.said_no + loans_all > 0 ? 100.0 * static_cast<double>(t.said_no) / static_cast<double>(t.said_no + loans_all) : 0.0;
        const double p118_less = off.p118 > 0 ? 100.0 * static_cast<double>(off.p118 - t.p118) / static_cast<double>(off.p118) : 0.0;
        std::printf("       (informe) casas en rojo con un pariente de grado 1 en ámbar o verde (años normales, por semana): %lld de %lld (%.1f %%)\n",
                    static_cast<long long>(t.red_with_sibling), static_cast<long long>(t.red_weeks),
                    t.red_weeks > 0 ? 100.0 * static_cast<double>(t.red_with_sibling) / static_cast<double>(t.red_weeks) : 0.0);
        judge(normal >= 1.0 && normal <= 8.0 && refusals >= 10.0 && refusals <= 40.0 && p118_less >= 15.0, "E-M16",
              f("préstamos por castro y año: normales %.1f (1–8), malos %.1f (informe, P1236); negativas %.1f %% de lo pedido a quien podía dar (10–40 %%; nadie de los suyos tenía %lld, dijo que no %lld, vencida con esa casa %lld); P118 %lld frente a %lld sin ayuda (%.1f %% menos; ≥ 15 %%, P1250)",
                normal, bad_year, refusals, static_cast<long long>(t.refused_why[0]), static_cast<long long>(t.refused_why[1]),
                static_cast<long long>(t.refused_why[2]), static_cast<long long>(t.p118), static_cast<long long>(off.p118), p118_less));
    }
    if (only != "malos") {
        judge(t.book_fails == 0 && t.arrow_fails == 0, "E-M1",
              f("la despensa cuadra con el libro: %lld fallos en %lld días; la flecha del castro, %lld fallos",
                static_cast<long long>(t.book_fails), static_cast<long long>(t.days), static_cast<long long>(t.arrow_fails)));
        judge(t.class_fails == 0 && t.class_negative == 0 && t.class_checks > 0, "E-M18",
              f("las clases cuadran con la comida junta: %lld fallos y %lld clases negativas en %lld días-casa "
                "(lo idéntico a main con la ayuda apagada se comprueba con dos compilaciones; ADR 0079)",
                static_cast<long long>(t.class_fails), static_cast<long long>(t.class_negative), static_cast<long long>(t.class_checks)));
        {
            std::int64_t all = 0;
            for (const std::int64_t v : t.class_kcal) all += v;
            const auto pc = [&](std::size_t k) { return all > 0 ? 100.0 * static_cast<double>(t.class_kcal[k]) / static_cast<double>(all) : 0.0; };
            std::printf("       (sin objetivo) la comida el 1-III por clase: escanda %.0f %%, cebada %.0f %%, mijo %.0f %%, panizo %.0f %%, "
                        "habas %.0f %%, carne %.0f %%, leche %.0f %%, del monte %.0f %%\n",
                        pc(0), pc(1), pc(2), pc(3), pc(4), pc(5), pc(6), pc(7));
            const double spoilt = t.milk_total > 0 ? 100.0 * static_cast<double>(t.milk_left) / static_cast<double>(t.milk_total) : 0.0;
            judge(spoilt <= 1.0, "E-M23", f("la leche no se tira (P1196): se echa a perder el %.2f %% de la leche (≤ 1 %%)", spoilt));
            const double house_years = static_cast<double>(t.month_normal_days()) / kDaysPerYear;
            const double sown_pct = house_years > 0 ? 100.0 * static_cast<double>(t.sown_less_house_years) / house_years : 0.0;
            judge(sown_pct <= 5.0, "E-M19",
                  f("siembran menos por falta de simiente (§16.2), años normales: %.1f %% de los años-casa (≤ 5 %%), %lld veces, %.1f ha sin sembrar; "
                    "sin ayuda, %lld años-casa y %.1f ha; casas cortas de simiente en un día de pedir %lld (con un pariente con grano de ese cultivo de sobra %lld), piden %lld, con préstamo %lld (P1067, todos los años)",
                    sown_pct, static_cast<long long>(t.sown_less_events), static_cast<double>(t.sown_less_m2) / 10000.0,
                    static_cast<long long>(off.sown_less_house_years), static_cast<double>(off.sown_less_m2) / 10000.0,
                    static_cast<long long>(t.seed_short), static_cast<long long>(t.seed_kin_grain), static_cast<long long>(t.seed_requests), static_cast<long long>(t.seed_loans)));
            judge(t.units_checks > 0 && t.units_fails == 0, "UNIDADES",
                  f("la ficha dice lo que dice el color (P1211, P1215): %lld fichas donde Comida y lo justo (±1 kg) no dicen lo mismo que el color sin histéresis, "
                    "de %lld; rojo que sigue por la histéresis con la Comida por encima de lo justo: %lld (informe)",
                    static_cast<long long>(t.units_fails), static_cast<long long>(t.units_checks), static_cast<long long>(t.units_hysteresis)));
            judge(t.hint_fails == 0, "PISTA",
                  f("las pistas de la histéresis (P1228): %lld fichas con pista, %lld que la necesitan y no la llevan o al revés",
                    static_cast<long long>(t.hints), static_cast<long long>(t.hint_fails)));
        }
        {
            const double ratio = t.width_ratio_n > 0 ? 100.0 * t.width_ratio_sum / static_cast<double>(t.width_ratio_n) : 0.0;
            bool in = t.width_ratio_n > 0;
            for (const Tally& tl : t.forecast_in) in = in && tl.n > 0 && tl.pct() >= 75.0 && tl.pct() <= 90.0;
            judge(in && ratio <= 60.0, "E-M17",
                  f("la previsión es honesta: lo segado dentro de la horquilla vista a 60 días %.1f %% de %lld, a 30 %.1f %% de %lld, "
                    "a 7 %.1f %% de %lld (75–90 %%); la horquilla a 7 días mide %.0f %% de la de 60 (≤ 60 %%); fuera, %lld siegas con lluvia en la siega",
                    t.forecast_in[0].pct(), static_cast<long long>(t.forecast_in[0].n), t.forecast_in[1].pct(),
                    static_cast<long long>(t.forecast_in[1].n), t.forecast_in[2].pct(), static_cast<long long>(t.forecast_in[2].n), ratio,
                    static_cast<long long>(t.forecast_skipped)));
            const auto err = [&](std::size_t li) { return t.centre_n[li] > 0 ? 100.0 * t.centre_error[li] / static_cast<double>(t.centre_n[li]) : 0.0; };
            std::printf("E-M17b (informe) el centro aprende: error medio del centro a 60 días %.1f %%, a 30 %.1f %%, a 7 %.1f %% de lo segado\n",
                        err(0), err(1), err(2));
        }
        {
            // The QA of the E2 (§16.16).
            const double beans_diet = t.eaten_classes > 0 ? 100.0 * static_cast<double>(t.eaten_beans) / static_cast<double>(t.eaten_classes) : 0.0;
            bool beans_ok = true;
            std::array<double, 3> share{};
            for (std::size_t k = 0; k < 3; ++k) {
                share[k] = t.food_kcal[k] > 0 ? 100.0 * static_cast<double>(t.beans_kcal[k]) / static_cast<double>(t.food_kcal[k]) : 0.0;
                beans_ok = beans_ok && t.beans_kcal[k] > 0;
            }
            judge(beans_ok, "HABAS",
                  f("habas en la comida (P1197; > 0 en las tres fechas): el 1-III %.1f %%, el 1-VI %.1f %%, el 1-IX %.1f %% de la comida; "
                    "castros con habas %.1f / %.1f / %.1f %%, casas %.0f / %.0f / %.0f %%; habas en lo comido de la despensa %.1f %% "
                    "(Iria: alrededor del 4 %%, 0–8 %%, informe)",
                    share[0], share[1], share[2], t.beans_castro[0].pct(), t.beans_castro[1].pct(), t.beans_castro[2].pct(),
                    t.beans_houses[0].pct(), t.beans_houses[1].pct(), t.beans_houses[2].pct(), beans_diet));
            judge(t.kinds_checks > 0 && t.kinds_fails == 0, "DE-QUE",
                  f("«de qué» suma la «Comida» (P1200), con ±1 kg por clase: %lld fallos en %lld fichas",
                    static_cast<long long>(t.kinds_fails), static_cast<long long>(t.kinds_checks)));
            judge(t.ranges > 0 && t.ranges_closed == 0 && t.ranges_outside == 0, "RANGO",
                  f("horquillas vistas (P1203): %lld «entre N y N» y %lld que no contienen la exacta, de %lld; dichas como «unos N kg»: %lld",
                    static_cast<long long>(t.ranges_closed), static_cast<long long>(t.ranges_outside), static_cast<long long>(t.ranges),
                    static_cast<long long>(t.ranges_single)));
            judge(t.seed_warnings_small == 0, "SIMIENTE",
                  f("avisos de simiente (P1204): %lld por menos de 1 kg que su grano cubre, de %lld",
                    static_cast<long long>(t.seed_warnings_small), static_cast<long long>(t.seed_warnings)));
        }
        judge(t.foreseen.n == 0 || t.foreseen.pct() >= 90.0, "E-M2",
              f("el rojo avisa a tiempo: %.1f %% de %lld hambres (≥ 90 %%)", t.foreseen.pct(), static_cast<long long>(t.foreseen.n)));
        Tally green_all;
        Tally red_all;
        for (std::size_t k = 0; k < 3; ++k) {
            green_all.yes += t.green_hungry[k].yes;
            green_all.n += t.green_hungry[k].n;
            red_all.yes += t.red_hungry[k].yes;
            red_all.n += t.red_hungry[k].n;
        }
        judge(green_all.pct() <= 5.0, "E-M2b",
              f("verdes el 1-III con hambre antes del 31-VII: %.1f %% de %lld (≤ 5 %%); normales %.1f %% de %lld, escasos %.1f %% de %lld, malos %.1f %% de %lld",
                green_all.pct(), static_cast<long long>(green_all.n), t.green_hungry[0].pct(), static_cast<long long>(t.green_hungry[0].n),
                t.green_hungry[1].pct(), static_cast<long long>(t.green_hungry[1].n), t.green_hungry[2].pct(),
                static_cast<long long>(t.green_hungry[2].n)));
        judge((red_all.n == 0 || red_all.pct() >= 25.0) && (t.red_september.n == 0 || t.red_september.pct() >= 25.0) &&
                  (t.red_december.n == 0 || t.red_december.pct() >= 25.0),
              "E-M2c",
              f("rojas con hambre o ayuda antes del 31-VII (≥ 25 %% en cada fecha): el 1-III %.1f %% de %lld (normales %.1f %%, escasos %.1f %%, malos %.1f %%); el 1-IX %.1f %% de %lld; el 1-XII %.1f %% de %lld",
                red_all.pct(), static_cast<long long>(red_all.n), t.red_hungry[0].pct(), t.red_hungry[1].pct(), t.red_hungry[2].pct(),
                t.red_september.pct(), static_cast<long long>(t.red_september.n), t.red_december.pct(),
                static_cast<long long>(t.red_december.n)));
        const double mean = t.house_years > 0 ? static_cast<double>(t.changes) / t.house_years : 0.0;
        judge(mean <= 6.0 && t.worst_changes <= 12.0, "E-M10",
              f("cambios de color de la comida: %.1f al año de media (≤ 6), %.1f en la peor casa (≤ 12)", mean, t.worst_changes));
        judge(t.two_ok.pct() == 100.0 && t.one_ok.pct() == 100.0 && t.range_ok.pct() == 100.0 &&
                  (t.colour_ok.n == 0 || t.colour_ok.pct() >= 90.0),
              "E-M11",
              f("redondeo: dos cifras ≤ 5 %% en %.1f %%, una ≤ 50 %% en %.1f %%, horquilla con lo real %.1f %%; color sabido = exacto con confianza ≥ 60: %.1f %% de %lld",
                t.two_ok.pct(), t.one_ok.pct(), t.range_ok.pct(), t.colour_ok.pct(), static_cast<long long>(t.colour_ok.n)));
        judge(t.pair_fails == 0, "E-M12",
              f("con la despensa encendida y apagada, la misma huella cada día: %lld de %lld partidas distintas",
                static_cast<long long>(t.pair_fails), static_cast<long long>(t.pairs)));
        const double per_30 = t.house_days > 0 ? 30.0 * static_cast<double>(t.house_warnings) / static_cast<double>(t.house_days) : 0;
        const auto per_year = [&](std::size_t k) {
            return t.class_days[k] > 0 ? static_cast<double>(t.castro_warnings[k]) * kDaysPerYear / static_cast<double>(t.class_days[k]) : 0.0;
        };
        const double normal = per_year(0);
        judge(per_30 <= 1.0 && normal <= 8.0, "E-M13",
              f("avisos: %.2f por casa cada 30 días (≤ 1); por castro y año: normales %.1f (≤ 8), escasos %.1f, malos %.1f",
                per_30, normal, per_year(1), per_year(2)));
        const double years_normal = static_cast<double>(t.class_days[0] + t.class_days[1] + t.class_days[2]) / kDaysPerYear;
        const auto kind_year = [&](std::size_t k) {
            return years_normal > 0 ? static_cast<double>(t.warning_kinds[k]) / years_normal : 0.0;
        };
        std::printf("       (sin objetivo) avisos por castro y año, todos los años, por tipo: comida %.1f, simiente %.1f, juntos %.1f, castro %.1f; con rumor %lld de %lld\n",
                    kind_year(kWarnFood), kind_year(kWarnSeed), kind_year(kWarnBoth), kind_year(kWarnCastro),
                    static_cast<long long>(t.rumours), static_cast<long long>(t.house_warnings));
    }
    if (only != "malos" && t.house_days > 0) {
        const auto share = [&](std::size_t k) { return 100.0 * static_cast<double>(t.colour_days[k]) / static_cast<double>(t.house_days); };
        std::printf("       (sin objetivo) días de casa por color de la comida: rojo %.0f %%, ámbar %.0f %%, verde %.0f %%\n", share(0), share(1), share(2));
        std::printf("       por mes (rojo/ámbar/verde, %%):");
        for (std::size_t m = 0; m < 12; ++m) {
            const auto& mc = t.month_colour[m];
            const double n = static_cast<double>(mc[0] + mc[1] + mc[2]);
            if (n > 0) std::printf(" %zu:%.0f/%.0f/%.0f", m + 1, 100.0 * static_cast<double>(mc[0]) / n, 100.0 * static_cast<double>(mc[1]) / n, 100.0 * static_cast<double>(mc[2]) / n);
        }
        std::printf("\n");
        // E-M14 (P1015): no peak after the harvest, in normal years.
        std::array<double, 12> red{};
        std::int64_t red_days = 0;
        std::int64_t all_days = 0;
        double worst = 0;
        for (std::size_t m = 0; m < 12; ++m) {
            const auto& mc = t.month_normal[m];
            const std::int64_t n = mc[0] + mc[1] + mc[2];
            red[m] = n > 0 ? 100.0 * static_cast<double>(mc[0]) / static_cast<double>(n) : 0.0;
            red_days += mc[0];
            all_days += n;
            worst = std::max(worst, red[m]);
        }
        const double red_share = all_days > 0 ? 100.0 * static_cast<double>(red_days) / static_cast<double>(all_days) : 0.0;
        const double peak = std::max(red[7], red[8]) - red[2];
        judge(red_share <= 25.0 && worst <= 35.0 && peak <= 5.0, "E-M14",
              f("rojo de comida en años normales: %.1f %% de los días de casa (≤ 25 %%), el peor mes %.1f %% (≤ 35 %%); agosto %.1f y septiembre %.1f frente a marzo %.1f (≤ +5, P1065)",
                red_share, worst, red[7], red[8], red[2]));
        std::printf("       por mes, rojo en años normales (%%):");
        for (std::size_t m = 0; m < 12; ++m) std::printf(" %zu:%.0f", m + 1, red[m]);
        std::printf("\n");
    }
    if (only != "corta") {
        const Tally& g = t.bad_after[kGreen];
        const Tally& a = t.bad_after[kAmber];
        const Tally& r = t.bad_after[kRed];
        const bool ordered = g.pct() < a.pct() && a.pct() < r.pct() && a.pct() - g.pct() >= 10.0 && a.n >= 50;
        judge(ordered, "E-M3",
              f("los colores ordenan el riesgo ante un golpe (color el 1-III antes de la siega mala; hambre o ayuda del 1-VIII al 31-VII siguiente): verdes %.1f %% de %lld < ámbar %.1f %% de %lld < rojas %.1f %% de %lld; ámbar − verde %.1f (≥ 10), ámbar ≥ 50",
                g.pct(), static_cast<long long>(g.n), a.pct(), static_cast<long long>(a.n), r.pct(), static_cast<long long>(r.n),
                a.pct() - g.pct()));
        std::printf("       (sin objetivo) el E-M3 de antes: hambre antes del 31-VII tras la siega mala, por color el 1-XI: verdes %.1f %% de %lld, ámbar %.1f %% de %lld, rojas %.1f %% de %lld\n",
                    t.bad_old[kGreen].pct(), static_cast<long long>(t.bad_old[kGreen].n), t.bad_old[kAmber].pct(),
                    static_cast<long long>(t.bad_old[kAmber].n), t.bad_old[kRed].pct(), static_cast<long long>(t.bad_old[kRed].n));
    }
    const double ns = t.person_days > 0 ? static_cast<double>(t.larder_ns) / static_cast<double>(t.person_days) : 0.0;
    judge(ns <= 80.0, "E-M9", f("coste de la despensa: %.1f ns por persona-día (≤ 80; mídelo en release)", ns));
    if (check && !ok) return 1;
    return 0;
}
