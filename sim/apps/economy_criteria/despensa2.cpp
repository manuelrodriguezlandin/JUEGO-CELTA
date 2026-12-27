// Criteria of the despensa v2 (design docs/diseno/despensa-v2.md §8, P1384):
// DV1b (P1440: the word against the amount and the rayas said beside it),
// DV2 (the states do not flicker; P1401: apart in the 30 days before the
// winter harvest), DV3 (a healthy share of house-days by state, with the
// table by month), DV4 (the word and the barter, by role with the trade's own
// snapshot, P1400), DV5 (the order of the risk) and DV8 (the size of the
// memory in the save at the end of the long games), in three tandas of days (P1389): the castro settled
// (from day 730 of the game on, normal years), the founding (days 0-729,
// normal years) and the bad years (the agricultural year not normal).
//
//   galsim_economy_criteria --despensa2 [--semillas N] [--anios Y] [--largas N]
//                           [--anios-largas Y] [--malos N] [--corto DIAS] [--subir DIAS]
//                           [--solo corta|larga|malos] [--comprobar]
//
// Tandas (the founding as the text game: the command, the conflicts inside,
// the mountain, the barter and the larder; no orders):
//  - corta: N seeds x Y years (100 x 2);
//  - larga: N seeds x Y years (20 x 20): DV3's «sobra» some autumn;
//  - malos: N seeds x 3 years (50), the second agricultural year forced bad.
// Every game adds its days to the three tandas of days; DV3 and DV5 are
// judged on the normal years (DV5: rations, hunger or help).
// --corto DIAS: corto_plazo_dias for the raya C (P1362), to try another C.
// --subir DIAS: simiente_subir_dias (P1402), to try another delay of the seed.
// --permanencia DIAS: comida_permanencia_dias (P1404), to try another hold of the food.
// Output in Spanish; doubles only for the report.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;
using namespace galsim::larder_code;

namespace {

const std::string kDv2DataDir = GALSIM_DATA_DIR;

class LarderTimer final : public SystemObserver {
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

struct Ratio {
    std::int64_t yes = 0;
    std::int64_t n = 0;
    double pct() const { return n > 0 ? 100.0 * static_cast<double>(yes) / static_cast<double>(n) : 0.0; }
    void add(bool hit) {
        ++n;
        yes += hit ? 1 : 0;
    }
};

struct DvTotals {
    // DV2: changes of state by house, thing and calendar month (food; every thing).
    std::int64_t food_changes = 0;
    std::int64_t food_months = 0;
    std::int64_t food_worst = 0;
    std::int64_t all_changes = 0;
    std::int64_t all_months = 0;
    std::int64_t all_worst = 0;
    std::array<std::int64_t, 3> worst_by_kind{};  // food, seed, herd
    // P1664: DV2 by tanda, [0] normal years (judged, <= 6), [1] the bad years (shown, <= 8), with the
    // house-month of the worst of each.
    std::array<std::int64_t, 2> worst_by_tanda{};
    std::array<std::int64_t, 2> changes_by_tanda{};
    std::array<std::int64_t, 2> months_by_tanda{};
    std::array<std::string, 2> worst_where;
    // P1401: the same in the 30 days before the winter harvest (corto_plazo_dias), apart.
    std::int64_t near_changes = 0;
    std::int64_t near_months = 0;
    std::int64_t near_worst = 0;
    std::int64_t near_food_changes = 0;
    std::int64_t near_food_months = 0;
    std::int64_t near_food_worst = 0;
    std::int64_t near_days = 0;
    // DV2b (P1402): the seed's changes of state by house, crop and month, every
    // month (also near the harvest); [0] the games of normal years, [1] the bad.
    std::array<std::int64_t, 2> seed_changes{};
    std::array<std::int64_t, 2> seed_months{};
    std::array<std::int64_t, 2> seed_worst{};
    std::array<std::int64_t, 2> seed_over6{};
    std::int32_t seed_up_days = 0;
    // DV3: house-days of food by state, by tanda of days (0 settled, 1 founding, 2 bad years) and by month.
    std::array<std::array<std::int64_t, kStates>, 3> days{};
    std::array<std::array<std::array<std::int64_t, kStates>, 12>, 3> month{};
    std::array<std::array<std::int64_t, kStates>, 3> herd_days{};  // the house's worst species
    std::array<std::array<std::array<std::int64_t, kStates>, food_code::kSpecies>, 3> species_days{};
    std::int64_t long_games = 0;
    std::int64_t long_spare_autumn = 0;
    std::int64_t long_spare_ever = 0;
    // DV4: the state of each side in what it gives and gets (the larder of the day before the trade).
    std::array<std::int64_t, kStates> asker_gives{};
    std::array<std::int64_t, kStates> other_gives{};
    std::array<std::int64_t, kStates> asker_gets{};
    std::array<std::int64_t, kStates> other_gets{};
    std::array<std::int64_t, kStates> asker_gives_after{};
    std::array<std::int64_t, kStates> other_gives_after{};
    std::int64_t trades = 0;
    std::int64_t unmatched = 0;
    // DV4 (P1400), with the trade's own snapshot (FoodSystem::TradeDone): a) the
    // house asked, in what it gave (food, heads); b) the asker by where it
    // stood (below J, J-M, M-S, S and above) and the cases outside §17.2.
    std::int64_t snap_trades = 0;
    std::array<std::int64_t, 2> giver_n{};    // food, heads
    std::array<std::int64_t, 2> giver_ok{};   // at or above M (A or O)
    std::array<std::int64_t, 4> asker_at{};   // below J, J-M (suficiente), M-S (año malo), S or above (sobra)
    std::int64_t asker_exception = 0;         // below M, within §17.2 (heads with lack of food over the floor, or hunger)
    std::int64_t asker_outside = 0;           // below M and outside it
    std::array<std::int64_t, 2> asker_outside_by{};  // food, heads
    // DV5: by state (index) and tanda: rations, hunger or help within 30 days and before the harvest.
    std::array<std::array<Ratio, kStates>, 3> within30{};
    std::array<std::array<Ratio, kStates>, 3> to_harvest{};
    // DV6 (§4.6): the month that comes, judged 30 days later. [0] the houses
    // without theft, fire, trade, loan nor help in the window; [1] every one.
    std::array<Ratio, 2> inside{};
    std::array<Ratio, 2> below{};   // under the low edge
    std::array<Ratio, 2> above{};   // over the high edge
    std::array<Ratio, 2> castro_inside{};
    double castro_width = 0;        // sum of (hi - lo) / today's food of the castro
    std::int64_t castro_width_n = 0;
    double house_width = 0;
    std::int64_t house_width_n = 0;
    // DV1b (P1440, §2.5): the word against the amount and the rayas said beside it.
    std::int64_t dv1b_checks = 0;
    // DV12a (P1772): house-day-crops in the seed's window, the card (escasez or justo por ahora)
    // against trade_rules::seed_short of what it holds to sow; the disagreements P1402 explains
    // (rising, held below) apart. Against the barter itself (FoodSystem::trade_appraisals, in
    // pedir_simiente_dias of the sowing): the same, with its «le falta simiente».
    std::int64_t dv12a_checks = 0;
    std::int64_t dv12a_bad = 0;
    std::int64_t dv12a_rising = 0;
    std::int64_t dv12a_trade_checks = 0;
    std::int64_t dv12a_trade_bad = 0;
    std::int64_t dv12a_trade_rising = 0;
    std::string dv12a_where;
    // DV12b: escasez of a seed whose seed kept and grain reach lo justo (P1402's rise apart).
    std::int64_t dv12b_bad = 0;
    std::int64_t dv12b_rising = 0;
    std::int64_t dv12_covered = 0;  // house-day-crops «saldrá de su grano» (shown)
    std::int64_t dv1b_contradictions = 0;  // the figures said below the word, or above it without «(aún …)»
    std::int64_t dv1b_still = 0;           // words with «(aún …)» (report)
    std::int64_t dv1b_old_differs = 0;     // house-days the old rule (of the rounded figure) said another word (report)
    std::int64_t dv1c_run = 0;             // DV1c (P1453): the longest run of days of a house with «(aún …)»
    // P1458: why each day of «(aún …)»: [0] the hysteresis (the kcal without it reach the word said),
    // [1] the hold of P1404, [2] the kilos said reach a raya the kcal do not (the count).
    std::array<std::int64_t, 3> dv1c_why{};
    std::string dv1c_longest;              // the longest run: thing, state, said, the amounts and the rayas
    // DV8 (report)
    std::int64_t larder_ns = 0;
    std::int64_t person_days = 0;
    // DV8: the larder's memory in the save (bytes) at the end of each long game, and its people then.
    std::vector<std::size_t> memory_bytes;
    std::vector<std::size_t> memory_people;
};

struct Forecast {
    PersonId house;  // kNobody: the castro
    std::vector<PersonId> members;
    std::int64_t day;
    std::int64_t lo;
    std::int64_t hi;
};

struct Sample {
    PersonId house;
    std::int64_t day;
    std::int64_t harvest;
    std::uint8_t state;
    std::uint8_t tanda;
};

enum class Tanda : std::uint8_t { kShort, kLong, kBad };

std::size_t thing_of(std::uint8_t good, bool seed) {
    if (trade_good::is_head(good)) return kHerdFirst + trade_good::species_of(good);
    if (seed && good < food_code::kCrops) return kSeedFirst + good;
    return kFood;
}

std::int32_t g_food_hold_days = 0;  // --permanencia (0: the data's)

bool play_dv(std::uint64_t seed, std::int64_t years, Tanda tanda, std::int32_t short_days, std::int32_t seed_up_days, DvTotals& t) {
    FoundingOptions o;
    o.prestige = true;
    o.conflicts = true;
    o.mountain = true;
    o.trade = true;
    o.larder = true;
    FoundingSetup s = create_founding(seed, from_bce(300), kDv2DataDir, o);
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    if (tanda == Tanda::kBad) s.food->force_next_year(food_code::kBadYear);
    if (short_days > 0) s.larder->set_short_days_for_test(short_days);
    if (seed_up_days > 0) s.larder->set_seed_up_days_for_test(seed_up_days);
    if (g_food_hold_days > 0) s.larder->set_food_hold_days_for_test(g_food_hold_days);
    t.seed_up_days = s.larder->data().params.seed_up_days;
    LarderTimer timer;
    timer.index = world.system_count() - 1;
    world.set_observer(&timer);
    const bool judged = tanda != Tanda::kBad;
    // DV2: (house, thing) -> (yesterday's state, the day), and (house, thing, month) -> changes.
    std::map<std::pair<PersonId, std::size_t>, std::pair<std::uint8_t, std::int64_t>> last;
    std::map<std::tuple<PersonId, std::size_t, std::int32_t, bool>, std::int64_t> per_month;  // the last: near the harvest (P1401)
    std::map<std::tuple<PersonId, std::size_t, std::int32_t>, std::int64_t> seed_month;  // DV2b
    const std::int64_t near_days = s.larder->data().params.short_days;
    t.near_days = near_days;
    // DV5
    std::vector<Sample> samples;
    std::map<PersonId, std::pair<std::int64_t, std::int64_t>> still_run;  // DV1c: house -> (last day with «(aún …)», run)
    std::map<PersonId, std::vector<std::int64_t>> hit_days;  // hunger (a member 7 days below 80 %) or help received
    bool spare_autumn = false;
    bool spare_ever = false;
    std::vector<LarderHouse> before;
    // DV6: the forecasts waiting for their day, the people in a trade, loan or
    // help on each day, and the days of a theft or a fire in the castro.
    std::vector<Forecast> forecasts;
    std::map<std::int64_t, std::vector<PersonId>> dealt;
    std::vector<std::int64_t> castro_hit;
    const std::int32_t ahead = 30;
    const std::int64_t end = world.days_elapsed() + years * kDaysPerYear;
    while (world.days_elapsed() < end) {
        if (const LarderCastro* c = s.larder->castro(s.founded); c != nullptr) {
            const std::span<const LarderHouse> hs = s.larder->houses(s.founded);
            before.assign(hs.begin(), hs.end());
        } else {
            before.clear();
        }
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::int32_t doy = world.date().day_of_year;
        const std::int32_t mon = month_of(doy);
        const std::int32_t month_key = world.date().year * 12 + mon;
        if (s.larder->castro(s.founded) == nullptr) continue;
        const std::span<const LarderHouse> hs = s.larder->houses(s.founded);
        // P1389: the tanda of the day: bad (or scarce) year, else settled from day 730 of the game, else founding.
        const std::uint8_t cls = s.food->weather().year_class != food_code::kNormalYear ? 2
                                 : today - s.start_day >= 730                          ? 0
                                                                                        : 1;
        t.person_days += static_cast<std::int64_t>(world.people().living().size());
        {
            // DV1b: with the trust each house has in you today (as the card).
            std::map<PersonId, std::int32_t> trust;
            for (const auto& [id, tr] : s.larder->trusts(world)) trust[id] = tr;
            for (const LarderHouse& h : hs) {
                const auto it = trust.find(h.house);
                const LarderSystem::SaidFood said = s.larder->said_food(world, h, it != trust.end() ? it->second : 50, false);
                if (said.said == kNoState) continue;  // a range («?») or «casi nada»: no figures said beside it
                ++t.dv1b_checks;
                if (said.said < said.state || (said.said > said.state && !said.still)) ++t.dv1b_contradictions;
                t.dv1b_still += said.still ? 1 : 0;
                if (said.still) {
                    auto& [day, run] = still_run[h.house];
                    run = day == today - 1 ? run + 1 : 1;
                    day = today;
                    const std::uint8_t plain = larder_rules::state(h.food, h.lines[larder_code::kFood], kNoState, Fixed::zero());
                    const std::size_t why = h.food_held ? 1 : plain >= said.said ? 0 : 2;
                    ++t.dv1c_why[why];
                    if (run > t.dv1c_run) {
                        t.dv1c_run = run;
                        const larder_rules::Lines kg = s.larder->food_lines_kg(h);
                        char buf[400];
                        std::snprintf(buf, sizeof buf,
                                      "comida, estado %u y dichas %u (%s); %lld kg frente a C %lld J %lld M %lld S %lld; "
                                      "%lld kcal frente a C %lld J %lld M %lld S %lld",
                                      unsigned{said.state}, unsigned{said.said}, why == 0 ? "histéresis" : why == 1 ? "permanencia" : "kilos",
                                      static_cast<long long>(said.amount.value), static_cast<long long>(kg.at[0]),
                                      static_cast<long long>(kg.at[1]), static_cast<long long>(kg.at[2]), static_cast<long long>(kg.at[3]),
                                      static_cast<long long>(h.food), static_cast<long long>(h.lines[larder_code::kFood].at[0]),
                                      static_cast<long long>(h.lines[larder_code::kFood].at[1]),
                                      static_cast<long long>(h.lines[larder_code::kFood].at[2]),
                                      static_cast<long long>(h.lines[larder_code::kFood].at[3]));
                        t.dv1c_longest = buf;
                    }
                }
                t.dv1b_old_differs += said.old_state != said.state ? 1 : 0;
            }
        }
        // DV12a and DV12b (P1772): the seed's card and the barter's «le falta simiente», one definition.
        {
            const std::int64_t kpg = (s.food->data().params.kcal_per_kg / Fixed::from_int(1000)).raw();
            std::uint8_t asking = 0;  // crops in pedir_simiente_dias of their sowing
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                if (s.food->seed_ask_until(c, doy) >= 0) asking = static_cast<std::uint8_t>(asking | (1U << c));
            }
            std::vector<TradeAppraisal> appraised;
            bool any_window = false;
            for (const LarderHouse& h : hs) any_window = any_window || (h.seed_window & asking) != 0;
            if (any_window) {
                std::array<std::int64_t, food_code::kClasses> unit{};
                for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) unit[g] = s.larder->quote_unit_kcal(g);
                appraised = s.food->trade_appraisals(world, s.founded, unit);
            }
            for (const LarderHouse& h : hs) {
                for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                    if (((static_cast<unsigned>(h.seed_window) >> c) & 1U) == 0) continue;
                    const std::uint8_t st = h.state[kSeedFirst + c];
                    const bool rising = ((static_cast<unsigned>(h.seed_held) >> c) & 1U) != 0;
                    const std::int64_t grain = std::max<std::int64_t>(0, h.classes[c]);
                    const std::int64_t held = trade_rules::seed_held(trade_rules::mul_q32(std::max<std::int64_t>(0, h.seed_g[c]), kpg), grain);
                    const bool is_short = trade_rules::seed_short(held, trade_rules::mul_q32(h.seed_margin_g[c], kpg));
                    const bool card_short = st == kScarce || st == kTight;
                    ++t.dv12a_checks;
                    if (card_short != is_short) ++(rising ? t.dv12a_rising : t.dv12a_bad);
                    if (st == kScarce && held >= trade_rules::mul_q32(h.seed_just_g[c], kpg)) ++(rising ? t.dv12b_rising : t.dv12b_bad);
                    t.dv12_covered += ((static_cast<unsigned>(h.seed_covered) >> c) & 1U) != 0 ? 1 : 0;
                    if (((static_cast<unsigned>(asking) >> c) & 1U) == 0) continue;
                    for (const TradeAppraisal& a : appraised) {
                        if (a.house != h.house) continue;
                        const bool trade_short = ((static_cast<unsigned>(a.seed_short) >> c) & 1U) != 0;
                        ++t.dv12a_trade_checks;
                        if (trade_short == card_short) continue;
                        ++(rising ? t.dv12a_trade_rising : t.dv12a_trade_bad);
                        if (!rising && t.dv12a_where.empty()) {
                            const auto bit = static_cast<std::uint8_t>(1U << c);
                            const Fixed now_ha = s.food->planned_areas(world, s.founded, h.members, bit)[c];
                            char buf[320];
                            std::snprintf(buf, sizeof buf, "semilla %llu, día %lld, casa %u, cultivo %zu: tarjeta %u, trueque %s; %lld g + %lld kcal frente a %lld g (%.4f ha en la tarjeta, %.4f hoy)",
                                          static_cast<unsigned long long>(seed), static_cast<long long>(today), unsigned{h.house}, c,
                                          unsigned{st}, trade_short ? "le falta" : "no le falta", static_cast<long long>(h.seed_g[c]),
                                          static_cast<long long>(grain), static_cast<long long>(h.seed_margin_g[c]), h.planned_ha[c].to_double(),
                                          now_ha.to_double());
                            t.dv12a_where = buf;
                        }
                    }
                }
            }
        }
        for (const LarderHouse& h : hs) {
            // DV2
            for (std::size_t th = 0; th < kThings; ++th) {
                const std::uint8_t st = h.state[th];
                auto& prev = last[{h.house, th}];
                if (st != kNoState) {
                    auto& n = per_month[{h.house, th, month_key, h.days_to_harvest <= near_days}];
                    const bool changed = prev.second == today - 1 && prev.first != kNoState && prev.first != st;
                    if (changed) ++n;
                    if (th >= kSeedFirst && th < kHerdFirst) seed_month[{h.house, th, month_key}] += changed ? 1 : 0;
                }
                prev = {st, today};
            }
            // DV3
            const std::uint8_t fs = h.state[kFood];
            ++t.days[cls][fs];
            ++t.month[cls][static_cast<std::size_t>(mon)][fs];
            {
                std::uint8_t worst = kNoState;
                for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                    const std::uint8_t hk = h.state[kHerdFirst + k];
                    if (hk != kNoState) ++t.species_days[cls][k][hk];
                    if (hk != kNoState && (worst == kNoState || hk < worst)) worst = hk;
                }
                ++t.herd_days[cls][worst];
            }
            if (fs == kSpare) {
                spare_ever = true;
                spare_autumn = spare_autumn || (mon >= 8 && mon <= 10);
            }
            // DV5
            // P1389: rations (eats below 100 %), hunger or help.
            if (h.max_hunger >= 7 || h.ration_pct < 100) hit_days[h.house].push_back(today);
            if (today % 7 == 0 && fs != kNoState) samples.push_back(Sample{h.house, today, today + h.days_to_harvest, fs, cls});
        }
        const auto house_of = [](const auto& list, PersonId person) -> const LarderHouse* {
            for (const LarderHouse& h : list) {
                if (std::binary_search(h.members.begin(), h.members.end(), person)) return &h;
            }
            return nullptr;
        };
        for (const Event& e : world.events().between(today, today)) {
            // DV6
            if (e.kind == event_kind::kCattleTheft && e.subject != 0) castro_hit.push_back(today);
            if (e.kind == event_kind::kFireEscape) castro_hit.push_back(today);
            if (e.kind == event_kind::kFoodHelp || (e.kind >= event_kind::kLoan && e.kind <= event_kind::kDebtForgiven) ||
                e.kind == event_kind::kTrade) {
                dealt[today].push_back(static_cast<PersonId>(e.subject));
                dealt[today].push_back(static_cast<PersonId>(e.object));
            }
            if (e.kind == event_kind::kFoodHelp || e.kind == event_kind::kLoan) {
                hit_days[e.object].push_back(today);
                continue;
            }
            if (e.kind != event_kind::kTrade) continue;
            // DV4: the asker (subject) gave gave_good and got got_good; the other the reverse.
            ++t.trades;
            const LarderHouse* asker = house_of(before, e.subject);
            const LarderHouse* other = house_of(before, e.object);
            const LarderHouse* asker_now = house_of(hs, e.subject);
            const LarderHouse* other_now = house_of(hs, e.object);
            if (asker == nullptr || other == nullptr) {
                ++t.unmatched;
                continue;
            }
            const std::uint8_t gave = trade_value::gave_good(e.value);
            const std::uint8_t got = trade_value::got_good(e.value);
            const bool for_seed = trade_value::lack_of(e.value) == trade_lack::kSeed;
            ++t.asker_gives[asker->state[thing_of(gave, false)]];
            ++t.other_gives[other->state[thing_of(got, false)]];
            ++t.asker_gets[asker->state[thing_of(got, for_seed)]];
            ++t.other_gets[other->state[thing_of(gave, false)]];
            if (asker_now != nullptr) ++t.asker_gives_after[asker_now->state[thing_of(gave, false)]];
            if (other_now != nullptr) ++t.other_gives_after[other_now->state[thing_of(got, false)]];
        }
        // DV6: the forecasts of 30 days ago, against what there is today.
        for (const Forecast& fc : forecasts) {
            if (fc.day + ahead != today) continue;
            bool clean = std::find_if(castro_hit.begin(), castro_hit.end(), [&](std::int64_t d) { return d > fc.day; }) == castro_hit.end();
            for (auto it = dealt.upper_bound(fc.day); clean && it != dealt.end() && it->first <= today; ++it) {
                for (const PersonId p : it->second) clean = clean && !std::binary_search(fc.members.begin(), fc.members.end(), p);
            }
            std::int64_t actual = -1;
            if (fc.house == kNobody) {
                actual = 0;
                for (const LarderHouse& h : hs) actual += h.food;
            } else {
                for (const LarderHouse& h : hs) actual = h.house == fc.house ? h.food : actual;
            }
            if (actual < 0) continue;
            const bool in = actual >= fc.lo && actual <= fc.hi;
            for (std::size_t b : {std::size_t{0}, std::size_t{1}}) {
                if (b == 0 && !clean) continue;
                if (fc.house == kNobody) {
                    t.castro_inside[b].add(in);
                    continue;
                }
                t.inside[b].add(in);
                t.below[b].add(actual < fc.lo);
                t.above[b].add(actual > fc.hi);
            }
        }
        std::erase_if(forecasts, [&](const Forecast& fc) { return fc.day + ahead <= today; });
        if (today % 7 == 0) {
            const LarderProjection all = s.larder->projection(world, s.founded, kNobody, kFood, ahead);
            if (all.on && s.larder->castro(s.founded)->food > 0) {
                std::vector<PersonId> everyone;
                for (const LarderHouse& h : hs) everyone.insert(everyone.end(), h.members.begin(), h.members.end());
                std::sort(everyone.begin(), everyone.end());
                forecasts.push_back(Forecast{kNobody, everyone, today, all.lo.back(), all.hi.back()});
                // The width against the amount it says (the centre of the band at 30 days).
                if (all.hi.back() + all.lo.back() > 0) {
                    t.castro_width += 2.0 * static_cast<double>(all.hi.back() - all.lo.back()) / static_cast<double>(all.hi.back() + all.lo.back());
                }
                ++t.castro_width_n;
            }
            for (const LarderHouse& h : hs) {
                const LarderProjection one = s.larder->projection(world, s.founded, h.house, kFood, ahead);
                if (!one.on) continue;
                forecasts.push_back(Forecast{h.house, h.members, today, one.lo.back(), one.hi.back()});
                if (one.hi.back() + one.lo.back() > 0) {
                    t.house_width += 2.0 * static_cast<double>(one.hi.back() - one.lo.back()) / static_cast<double>(one.hi.back() + one.lo.back());
                    ++t.house_width_n;
                }
            }
        }
        // DV4 (P1400): the snapshot the trade itself used.
        for (const FoodSystem::TradeDone& td : s.food->trades(today)) {
            ++t.snap_trades;
            const bool giver_heads = !trade_good::is_head(td.asker_gave) && trade_good::is_head(td.giver_gave);
            ++t.giver_n[giver_heads ? 1 : 0];
            t.giver_ok[giver_heads ? 1 : 0] += td.giver_pos >= td.giver_breaks[1] ? 1 : 0;
            const std::size_t at = td.asker_pos < td.asker_breaks[0]   ? 0
                                   : td.asker_pos < td.asker_breaks[1] ? 1
                                   : td.asker_pos < td.asker_breaks[2] ? 2
                                                                       : 3;
            ++t.asker_at[at];
            if (at >= 2) continue;
            const bool heads = trade_good::is_head(td.asker_gave);
            const bool within =
                heads && (td.lack == trade_lack::kHunger ||
                          ((td.lack == trade_lack::kFood || (td.lack == trade_lack::kSeed && td.asker_food_red)) &&
                           td.asker_pos - td.asker_gave_qty * Fixed::kOneRaw >= td.asker_floor));
            if (within) {
                ++t.asker_exception;
            } else {
                ++t.asker_outside;
                ++t.asker_outside_by[heads ? 1 : 0];
            }
        }
    }
    world.set_observer(nullptr);
    t.larder_ns += timer.total_ns;
    // DV2
    for (const auto& [key, n] : per_month) {
        const std::size_t th = std::get<1>(key);
        if (std::get<3>(key)) {
            ++t.near_months;
            t.near_changes += n;
            t.near_worst = std::max(t.near_worst, n);
            if (th == kFood) {
                ++t.near_food_months;
                t.near_food_changes += n;
                t.near_food_worst = std::max(t.near_food_worst, n);
            }
            continue;
        }
        ++t.all_months;
        t.all_changes += n;
        t.all_worst = std::max(t.all_worst, n);
        {
            const std::size_t b = tanda == Tanda::kBad ? 1 : 0;
            ++t.months_by_tanda[b];
            t.changes_by_tanda[b] += n;
            if (n > t.worst_by_tanda[b]) {
                t.worst_by_tanda[b] = n;
                const std::int32_t key_month = std::get<2>(key);
                const std::int32_t m12 = ((key_month % 12) + 12) % 12;
                const std::int32_t year = (key_month - m12) / 12;
                char buf[160];
                std::snprintf(buf, sizeof buf, "semilla %llu, casa %u, %s, mes %d de %d a. C.", static_cast<unsigned long long>(seed),
                              static_cast<unsigned>(std::get<0>(key)),
                              th == kFood ? "comida" : th < kHerdFirst ? "simiente" : "ganado", m12 + 1, 1 - year);
                t.worst_where[b] = buf;
            }
        }
        const std::size_t kind = th == kFood ? 0 : th < kHerdFirst ? 1 : 2;
        t.worst_by_kind[kind] = std::max(t.worst_by_kind[kind], n);
        if (th == kFood) {
            ++t.food_months;
            t.food_changes += n;
            t.food_worst = std::max(t.food_worst, n);
        }
    }
    // DV2b
    for (const auto& [key, n] : seed_month) {
        const std::size_t b = tanda == Tanda::kBad ? 1 : 0;
        ++t.seed_months[b];
        t.seed_changes[b] += n;
        t.seed_worst[b] = std::max(t.seed_worst[b], n);
        t.seed_over6[b] += n > 6 ? 1 : 0;
    }
    // DV5: the samples whose window ends inside the game.
    for (auto& [id, d] : hit_days) std::sort(d.begin(), d.end());
    for (const Sample& sm : samples) {
        if (!judged && sm.tanda != 2) continue;
        const auto it = hit_days.find(sm.house);
        const auto hit = [&](std::int64_t until) {
            if (it == hit_days.end()) return false;
            const auto at = std::upper_bound(it->second.begin(), it->second.end(), sm.day);
            return at != it->second.end() && *at <= until;
        };
        if (sm.day + 30 <= end) t.within30[sm.tanda][sm.state].add(hit(sm.day + 30));
        if (sm.harvest <= end && sm.harvest > sm.day) t.to_harvest[sm.tanda][sm.state].add(hit(sm.harvest));
    }
    if (tanda == Tanda::kLong) {
        t.memory_bytes.push_back(s.larder->save_memory().size());
        std::size_t alive = 0;
        for (const PersonId id : world.people().living()) alive += world.people().all()[id - 1].home == s.founded ? 1U : 0U;
        t.memory_people.push_back(alive);
        ++t.long_games;
        t.long_spare_autumn += spare_autumn ? 1 : 0;
        t.long_spare_ever += spare_ever ? 1 : 0;
    }
    return true;
}

double pct(std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; }

std::int64_t sum(const std::array<std::int64_t, kStates>& a) {
    std::int64_t s = 0;
    for (const std::int64_t v : a) s += v;
    return s;
}

const char* const kStateWords[kStates] = {"sin estado", "escasez", "justo por ahora", "suficiente", "para un año malo", "sobra"};

void states_line(const char* label, const std::array<std::int64_t, kStates>& a) {
    const std::int64_t n = sum(a);
    std::printf("    %-34s", label);
    for (std::size_t st = 1; st < kStates; ++st) std::printf(" %5.1f", pct(a[st], n));
    if (a[kNoState] > 0) std::printf("   (sin estado %.1f %%)", pct(a[kNoState], n));
    std::printf("   n = %lld\n", static_cast<long long>(n));
}

}  // namespace

void set_despensa2_food_hold(std::int32_t days) { g_food_hold_days = days; }

int run_despensa2(std::int64_t seeds, std::int64_t years, std::int64_t long_seeds, std::int64_t long_years, std::int64_t bad_seeds,
                  std::int32_t seed_up_days, std::int32_t short_days, std::string_view only, bool check) {
    DvTotals t;
    const auto t0 = std::chrono::steady_clock::now();
    if (only.empty() || only == "corta") {
        for (std::int64_t k = 0; k < seeds; ++k) {
            if (!play_dv(static_cast<std::uint64_t>(k + 1), years, Tanda::kShort, short_days, seed_up_days, t)) return 1;
        }
    }
    if (only.empty() || only == "larga") {
        for (std::int64_t k = 0; k < long_seeds; ++k) {
            if (!play_dv(static_cast<std::uint64_t>(500 + k), long_years, Tanda::kLong, short_days, seed_up_days, t)) return 1;
        }
    }
    if (only.empty() || only == "malos") {
        for (std::int64_t k = 0; k < bad_seeds; ++k) {
            if (!play_dv(static_cast<std::uint64_t>(1000 + k), 3, Tanda::kBad, short_days, seed_up_days, t)) return 1;
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("Despensa v2 · DV2–DV5: corta %lld × %lld años, larga %lld × %lld, malos %lld × 3 (el 2.º año malo)%s (%.0f s)\n\n",
                static_cast<long long>(only.empty() || only == "corta" ? seeds : 0), static_cast<long long>(years),
                static_cast<long long>(only.empty() || only == "larga" ? long_seeds : 0), static_cast<long long>(long_years),
                static_cast<long long>(only.empty() || only == "malos" ? bad_seeds : 0),
                short_days > 0 ? (" · corto_plazo_dias " + std::to_string(short_days)).c_str() : "", secs);
    bool ok = true;
    const auto verdict = [&](bool pass, const char* name, const std::string& text) {
        std::printf("%-4s %s %s\n", pass ? "OK" : "NO", name, text.c_str());
        ok = ok && pass;
    };
    const auto f = [](const char* fmt, auto... args) {
        char buf[1024];
        std::snprintf(buf, sizeof buf, fmt, args...);
        return std::string(buf);
    };

    // DV1b (P1440, despensa-v2 §2.5)
    verdict(t.dv1b_checks > 0 && t.dv1b_contradictions == 0, "DV1b",
            f("la palabra frente a la cantidad y las rayas dichas a su lado: %lld contradicciones de %lld casa-días con cifras (0); "
              "con «(aún …)» %lld; con la regla de antes (la cifra redondeada) otra palabra en %lld (%.2f %%, informe)",
              static_cast<long long>(t.dv1b_contradictions), static_cast<long long>(t.dv1b_checks), static_cast<long long>(t.dv1b_still),
              static_cast<long long>(t.dv1b_old_differs),
              t.dv1b_checks > 0 ? 100.0 * static_cast<double>(t.dv1b_old_differs) / static_cast<double>(t.dv1b_checks) : 0.0));

    // DV1c (P1453, judged since P1458): the house-days with «(aún …)» and the longest run of one house.
    {
        const double share = t.dv1b_checks > 0 ? 100.0 * static_cast<double>(t.dv1b_still) / static_cast<double>(t.dv1b_checks) : 0.0;
        verdict(t.dv1b_checks > 0 && share <= 8.0 && t.dv1c_run <= 30, "DV1c",
                f("casa-días con «(aún …)» %.2f %% de %lld (≤ 8 %%); racha más larga de una casa %lld días (≤ 30, P1458)", share,
                  static_cast<long long>(t.dv1b_checks), static_cast<long long>(t.dv1c_run)));
        std::printf("  por qué (P1458): histéresis %lld, permanencia %lld, kilos frente a kcal %lld; la racha más larga: %s\n",
                    static_cast<long long>(t.dv1c_why[0]), static_cast<long long>(t.dv1c_why[1]), static_cast<long long>(t.dv1c_why[2]),
                    t.dv1c_longest.c_str());
    }

    // DV2
    {
        const double food_mean = t.food_months > 0 ? static_cast<double>(t.food_changes) / static_cast<double>(t.food_months) : 0.0;
        const double all_mean = t.all_months > 0 ? static_cast<double>(t.all_changes) / static_cast<double>(t.all_months) : 0.0;
        const double near_mean = t.near_months > 0 ? static_cast<double>(t.near_changes) / static_cast<double>(t.near_months) : 0.0;
        const double near_food =
            t.near_food_months > 0 ? static_cast<double>(t.near_food_changes) / static_cast<double>(t.near_food_months) : 0.0;
        // P1664: judged on the normal years (<= 6); the bad years, shown (<= 8).
        const auto tmean = [&](std::size_t b) {
            return t.months_by_tanda[b] > 0 ? static_cast<double>(t.changes_by_tanda[b]) / static_cast<double>(t.months_by_tanda[b])
                                            : 0.0;
        };
        std::printf("  DV2 por tanda (P1664): años normales %.2f y máximo %lld (≤ 6, se juzga; %s); años malos %.2f y máximo %lld "
                    "(≤ 8, se informa: %s; %s)\n",
                    tmean(0), static_cast<long long>(t.worst_by_tanda[0]), t.worst_where[0].c_str(), tmean(1),
                    static_cast<long long>(t.worst_by_tanda[1]), t.worst_by_tanda[1] <= 8 ? "dentro" : "AVISO: pasa de 8",
                    t.worst_where[1].c_str());
        verdict(all_mean <= 2.0 && t.worst_by_tanda[0] <= 6 && t.near_worst <= 10, "DV2",
                f("no parpadea (P1401): fuera de los %lld días antes de la siega, cambios de estado por casa, cosa y mes %.2f (≤ 2), "
                  "máximo %lld (≤ 6 en años normales, ≤ 8 en años malos; comida %.2f, máximo %lld; simiente %lld; ganado %lld); en esos días, %.2f y máximo %lld (≤ 10), "
                  "la comida %.2f y máximo %lld (se informa)",
                  static_cast<long long>(t.near_days), all_mean, static_cast<long long>(t.all_worst), food_mean,
                  static_cast<long long>(t.food_worst), static_cast<long long>(t.worst_by_kind[1]),
                  static_cast<long long>(t.worst_by_kind[2]), near_mean, static_cast<long long>(t.near_worst), near_food,
                  static_cast<long long>(t.near_food_worst)));
    }
    // DV2b (P1402)
    {
        const std::int64_t months = t.seed_months[0] + t.seed_months[1];
        const double mean = months > 0 ? static_cast<double>(t.seed_changes[0] + t.seed_changes[1]) / static_cast<double>(months) : 0.0;
        const auto m = [&](std::size_t b) {
            return t.seed_months[b] > 0 ? static_cast<double>(t.seed_changes[b]) / static_cast<double>(t.seed_months[b]) : 0.0;
        };
        const std::int64_t worst = std::max(t.seed_worst[0], t.seed_worst[1]);
        verdict(mean <= 2.0 && worst <= 6, "DV2b",
                f("la simiente que va y viene (P1402, sube tras %d días seguidos): cambios de estado por casa, cultivo y mes %.2f "
                  "(≤ 2), máximo %lld (≤ 6, todos los meses); partidas de años normales %.2f y máximo %lld (%lld casa-cultivo-mes > 6 "
                  "de %lld), de años malos %.2f y máximo %lld (%lld de %lld)",
                  t.seed_up_days, mean, static_cast<long long>(worst), m(0), static_cast<long long>(t.seed_worst[0]),
                  static_cast<long long>(t.seed_over6[0]), static_cast<long long>(t.seed_months[0]), m(1),
                  static_cast<long long>(t.seed_worst[1]), static_cast<long long>(t.seed_over6[1]),
                  static_cast<long long>(t.seed_months[1])));
    }
    // DV12a and DV12b (P1772)
    verdict(t.dv12a_checks > 0 && t.dv12a_bad == 0 && t.dv12a_trade_bad == 0, "DV12a",
            f("la simiente de la tarjeta con la cuenta del trueque: «escasez o justo por ahora» frente a seed_short de lo apartado más su grano, "
              "%lld desacuerdos de %lld casa-día-cultivo en su ventana (0), %lld más que explica P1402 (sube tras sus días); frente al "
              "«le falta simiente» del trueque a días de la siembra, %lld de %lld (0), %lld por P1402%s%s",
              static_cast<long long>(t.dv12a_bad), static_cast<long long>(t.dv12a_checks), static_cast<long long>(t.dv12a_rising),
              static_cast<long long>(t.dv12a_trade_bad), static_cast<long long>(t.dv12a_trade_checks), static_cast<long long>(t.dv12a_trade_rising),
              t.dv12a_where.empty() ? "" : "; el primero: ", t.dv12a_where.c_str()));
    verdict(t.dv12b_bad == 0, "DV12b",
            f("escasez de simiente con lo apartado más su grano por encima de lo justo: %lld casa-día-cultivo (0), %lld más mientras sube (P1402); "
              "«saldrá de su grano» %lld casa-día-cultivo (se informa)",
              static_cast<long long>(t.dv12b_bad), static_cast<long long>(t.dv12b_rising), static_cast<long long>(t.dv12_covered)));
    // DV3 (P1389): three tandas of days
    {
        static const char* const kMonths[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                                "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
        const auto& settled = t.days[0];
        const auto& founding = t.days[1];
        const double s_scarce = pct(settled[kScarce], sum(settled));
        const double s_tight = pct(settled[kTight], sum(settled));
        const double f_scarce = pct(founding[kScarce], sum(founding));
        const double f_tight = pct(founding[kTight], sum(founding));
        double worst_month = 0.0;
        std::size_t worst_at = 0;
        for (std::size_t m = 0; m < 12; ++m) {
            std::array<std::int64_t, kStates> both{};
            for (std::size_t st = 0; st < kStates; ++st) both[st] = t.month[0][m][st] + t.month[1][m][st];
            const double e = pct(both[kScarce], sum(both));
            if (e > worst_month) {
                worst_month = e;
                worst_at = m;
            }
        }
        const double spare = t.long_games > 0 ? pct(t.long_spare_autumn, t.long_games) : 100.0;
        verdict(s_scarce <= 5.0 && s_tight <= 20.0 && f_scarce <= 8.0 && f_tight <= 35.0 && worst_month <= 20.0 && spare >= 30.0, "DV3",
                f("reparto sano (casa-días de comida, años normales): castro asentado (desde el día 730) escasez %.1f %% (≤ 5), "
                  "justo por ahora %.1f %% (≤ 20); fundación (días 0–729) escasez %.1f %% (≤ 8), justo por ahora %.1f %% (≤ 35); "
                  "el peor mes, %s, escasez %.1f %% (≤ 20); «sobra» algún otoño en %lld de %lld partidas largas (%.0f %%; ≥ 30 %%)",
                  s_scarce, s_tight, f_scarce, f_tight, kMonths[worst_at], worst_month, static_cast<long long>(t.long_spare_autumn),
                  static_cast<long long>(t.long_games), spare));
        std::printf("    %-34s %5s %5s %5s %5s %5s   (%% de casa-días)\n", "", "E", "J", "S", "A", "O");
        states_line("castro asentado (normales)", t.days[0]);
        states_line("fundación (normales)", t.days[1]);
        states_line("años malos o escasos (informe)", t.days[2]);
        std::printf("    «sobra» (sin juzgar, P1389): %.0f %% de los casa-días del castro asentado; en junio %.0f %% y en julio %.0f %%\n",
                    pct(settled[kSpare], sum(settled)), pct(t.month[0][5][kSpare], sum(t.month[0][5])),
                    pct(t.month[0][6][kSpare], sum(t.month[0][6])));
        static const char* const kSpecies[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
        std::printf("    Ganado, castro asentado (informe; P1390, sin «sin hembra»):\n");
        states_line("la especie peor de cada casa", t.herd_days[0]);
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) states_line(kSpecies[k], t.species_days[0][k]);
        static const char* const kTandas[3] = {"castro asentado, años normales", "fundación, años normales", "años malos o escasos"};
        for (std::size_t cls = 0; cls < 3; ++cls) {
            std::printf("    Por mes, %s (E escasez · J justo por ahora · S suficiente · A para un año malo · O sobra):\n", kTandas[cls]);
            for (std::size_t m = 0; m < 12; ++m) {
                if (sum(t.month[cls][m]) == 0) continue;
                states_line(kMonths[m], t.month[cls][m]);
            }
        }
    }
    // DV4 (P1400): by role, with the trade's own snapshot; the table of the day before, as a report
    {
        const auto need = [](const std::array<std::int64_t, kStates>& a) { return a[kScarce] + a[kTight] + a[kEnough]; };
        const std::int64_t giver_all = t.giver_n[0] + t.giver_n[1];
        const double giver_pct = pct(t.giver_ok[0] + t.giver_ok[1], giver_all);
        const double gets_ok = pct(need(t.asker_gets), sum(t.asker_gets));
        const std::int64_t asker_all = t.asker_at[0] + t.asker_at[1] + t.asker_at[2] + t.asker_at[3];
        verdict(t.snap_trades > 0 && giver_pct >= 100.0 && t.asker_outside == 0 && gets_ok >= 90.0, "DV4",
                f("la palabra y el trueque (%lld tratos; la foto del propio trueque, P1400): a) la casa a la que se pide da desde "
                  "«para un año malo» o «sobra» %.1f %% (100 %%; comida %lld de %lld, cabezas %lld de %lld); b) la casa que pide da "
                  "por debajo de «para un año malo» %lld veces, %lld dentro de la excepción de §17.2 y %lld fuera (0; comida %lld, "
                  "cabezas %lld); c) quien pide, en escasez, justo por ahora o suficiente en lo que recibe %.1f %% (≥ 90 %%)",
                  static_cast<long long>(t.snap_trades), giver_pct, static_cast<long long>(t.giver_ok[0]),
                  static_cast<long long>(t.giver_n[0]), static_cast<long long>(t.giver_ok[1]), static_cast<long long>(t.giver_n[1]),
                  static_cast<long long>(t.asker_at[0] + t.asker_at[1]), static_cast<long long>(t.asker_exception),
                  static_cast<long long>(t.asker_outside), static_cast<long long>(t.asker_outside_by[0]),
                  static_cast<long long>(t.asker_outside_by[1]), gets_ok));
        std::printf("    b) la casa que pide, en lo que da (foto del trueque): bajo lo justo %.1f %%, suficiente %.1f %%, "
                    "para un año malo %.1f %%, sobra %.1f %%   n = %lld\n",
                    pct(t.asker_at[0], asker_all), pct(t.asker_at[1], asker_all), pct(t.asker_at[2], asker_all),
                    pct(t.asker_at[3], asker_all), static_cast<long long>(asker_all));
        std::printf("    Informe: los estados de la despensa del día antes (con su histéresis):\n");
        std::printf("    %-34s %5s %5s %5s %5s %5s\n", "", "E", "J", "S", "A", "O");
        states_line("quien pide, en lo que da", t.asker_gives);
        states_line("la otra casa, en lo que da", t.other_gives);
        states_line("quien pide, en lo que recibe", t.asker_gets);
        states_line("la otra casa, en lo que recibe", t.other_gets);
        states_line("quien pide, lo que da (tras el trato)", t.asker_gives_after);
        states_line("la otra, lo que da (tras el trato)", t.other_gives_after);
        if (t.unmatched > 0) std::printf("    (%lld tratos sin casa el día antes)\n", static_cast<long long>(t.unmatched));
    }
    // DV5 (P1389): rations, hunger or help; normal years (settled and founding), the bad apart
    {
        std::array<Ratio, kStates> w30{};
        std::array<Ratio, kStates> wh{};
        for (std::size_t cls : {std::size_t{0}, std::size_t{1}}) {
            for (std::size_t st = 0; st < kStates; ++st) {
                w30[st].yes += t.within30[cls][st].yes;
                w30[st].n += t.within30[cls][st].n;
                wh[st].yes += t.to_harvest[cls][st].yes;
                wh[st].n += t.to_harvest[cls][st].n;
            }
        }
        const double e = w30[kScarce].pct();
        const double j = wh[kTight].pct();
        const double s3 = wh[kEnough].pct();
        const double a4 = wh[kBadYear].pct();
        const double o5 = wh[kSpare].pct();
        verdict(e >= 75.0 && j >= 60.0 && s3 <= 35.0 && a4 <= 5.0 && o5 <= 5.0 && s3 < j, "DV5",
                f("el orden del riesgo (años normales, una muestra por casa y semana; raciona, hambre o ayuda): escasez en 30 días "
                  "%.1f %% (≥ 75 %%); antes de la siega, justo por ahora %.1f %% (≥ 60 %%), suficiente %.1f %% (≤ 35 %%), "
                  "para un año malo %.1f %% y sobra %.1f %% (≤ 5 %%)",
                  e, j, s3, a4, o5));
        std::printf("    %-34s %12s %12s\n", "", "en 30 días", "a la siega");
        for (std::size_t st = 1; st < kStates; ++st) {
            std::printf("    %-34s %5.1f %% %5lld %5.1f %% %5lld\n", kStateWords[st], w30[st].pct(), static_cast<long long>(w30[st].n),
                        wh[st].pct(), static_cast<long long>(wh[st].n));
        }
        std::printf("    años malos o escasos (informe):\n");
        for (std::size_t st = 1; st < kStates; ++st) {
            const Ratio& a = t.within30[2][st];
            const Ratio& b = t.to_harvest[2][st];
            std::printf("    %-34s %5.1f %% %5lld %5.1f %% %5lld\n", kStateWords[st], a.pct(), static_cast<long long>(a.n), b.pct(),
                        static_cast<long long>(b.n));
        }
    }
    // DV6 (§4.6)
    {
        const double width = t.castro_width_n > 0 ? 100.0 * t.castro_width / static_cast<double>(t.castro_width_n) : 0.0;
        verdict(t.inside[0].pct() >= 80.0 && t.inside[1].pct() >= 65.0 && width <= 25.0, "DV6",
                f("la proyección acierta (cada casa, una vez por semana, a 30 días): dentro de la franja %.1f %% sin robo, fuego, "
                  "trato, préstamo ni ayuda (≥ 80 %%; por debajo %.1f %%, por encima %.1f %%, n = %lld) y %.1f %% con todo (≥ 65 %%; "
                  "n = %lld); anchura media de la del castro %.1f %% de lo que dice (el centro de la franja; ≤ 25 %%); el castro dentro %.1f %% (sin nada) y "
                  "%.1f %% (con todo); anchura media de la de cada casa %.1f %%",
                  t.inside[0].pct(), t.below[0].pct(), t.above[0].pct(), static_cast<long long>(t.inside[0].n), t.inside[1].pct(),
                  static_cast<long long>(t.inside[1].n), width, t.castro_inside[0].pct(), t.castro_inside[1].pct(),
                  t.house_width_n > 0 ? 100.0 * t.house_width / static_cast<double>(t.house_width_n) : 0.0));
    }
    // DV8: the size of the memory in the save (judged on the long games), and the time (report: only in release)
    if (!t.memory_bytes.empty()) {
        std::size_t worst = 0, total = 0, worst_people = 0;
        for (std::size_t i = 0; i < t.memory_bytes.size(); ++i) {
            total += t.memory_bytes[i];
            if (t.memory_bytes[i] > worst) {
                worst = t.memory_bytes[i];
                worst_people = t.memory_people[i];
            }
        }
        const double mean_kb = static_cast<double>(total) / static_cast<double>(t.memory_bytes.size()) / 1024.0;
        verdict(worst <= 64 * 1024, "DV8",
                f("tamaño: la memoria de la despensa en la partida al final de las %zu partidas largas (%lld años): media %.1f KB, "
                  "máximo %.1f KB (≤ 64 KB; esa partida con %zu personas en el castro)",
                  t.memory_bytes.size(), static_cast<long long>(long_years), mean_kb, static_cast<double>(worst) / 1024.0,
                  worst_people));
    }
    std::printf("     DV8 (informe) la despensa: %.0f ns por persona-día (≤ 80; mídase en release)\n",
                t.person_days > 0 ? static_cast<double>(t.larder_ns) / static_cast<double>(t.person_days) : 0.0);
    std::printf("\n%s\n", ok ? "Cumple DV2–DV6." : "No cumple todo.");
    return check && !ok ? 1 : 0;
}
