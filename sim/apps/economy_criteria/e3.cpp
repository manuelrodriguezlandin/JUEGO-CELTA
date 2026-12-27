// Criteria of the economy, E3a «el trueque dentro del castro» (economia.md
// §17.9, P1136; ADR 0080): E-M23, E-M24, E-M7, E-M7b, E-M25, E-M19b, E-M9 and
// E-M29, with the same games with the barter and without it (--sin-e3).
//
//   galsim_economy_criteria --e3 [--semillas N] [--anios Y] [--malos N] [--comprobar]
//
// Tandas (the founding with everything on as the text game, the E2 on):
//  - corta: N seeds x Y years (100 x 10), with and without the barter: E-M24,
//    E-M7 (normal years), E-M25, E-M7b (1 March), E-M19b (normal years) and E-M9;
//  - malos: N seeds x 4 years (200), the second agricultural year forced bad,
//    with and without: E-M23 (house-days of hunger, the food's counter >= 7,
//    as E-M4a) and E-M7 in bad years.
// E-M29 (without the barter, the E2 as it was) is a pair of the same seed
// with the barter off and with the options of before: the same hash every day.
// E-M6 and E-M26 (what «se suele dar») come with E3b.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <cmath>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;

namespace {

const std::string kE3DataDir = GALSIM_DATA_DIR;

class FoodTimer final : public SystemObserver {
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

struct E3Totals {
    // By the class of the agricultural year (0 normal, 1 scarce, 2 bad).
    std::array<std::int64_t, 3> trades{};
    std::array<std::int64_t, 3> castro_days{};
    std::array<std::int64_t, 3> moved{};   // use value (kcal) of both sides
    std::array<std::int64_t, 3> eaten{};   // kcal eaten by the castro
    std::array<std::int64_t, 5> by_lack{};
    std::array<std::int64_t, 5> moved_normal_lack{};  // use value moved in normal years, by lack
    std::array<std::int64_t, 3> by_bond{};
    std::array<std::int64_t, 10> refused{};
    std::int64_t nothing_to_give = 0;
    std::array<std::int64_t, 5> asks{};
    std::array<std::int64_t, 5> sourced{};  // P1331, P1338: asks with «de dónde»
    std::array<std::int64_t, 5> sourced_closed{};  // ... ended in a trade that week or the next
    std::array<std::array<std::int64_t, 10>, 5> sourced_refused{};
    std::array<std::int64_t, 5> near_sourced{};    // P1338: «casi de dónde»
    std::array<std::int64_t, 5> sourced_short{};   // P1357: «no le alcanza para una cabeza»
    std::array<std::int64_t, 5> sourced_no_gain{}; // P1357: «no le compensa»
    std::array<std::int64_t, 5> done{};
    std::int64_t ruin = 0;                  // P1335
    std::int64_t hunger_before = 0;         // P1331 c): the asker's hunger days 28 days before and after
    std::int64_t hunger_after = 0;
    std::int64_t food_trades = 0;
    std::int64_t seed_short = 0;
    std::int64_t seed_short_red = 0;
    // E-M24
    std::int64_t house_years = 0;
    std::int64_t busy_house_years = 0;  // more than 6 trades in an agricultural year
    std::int64_t returns = 0;           // the same thing back between the same houses within 8 weeks
    // E-M25
    std::int64_t losing = 0;            // a side valued what it got below what it gave
    std::int64_t herd_ruined = 0;       // house-years: not in red and > 25 % of the herd by trade
    std::int64_t no_heads = 0;          // house-years left without a head by trade
    std::int64_t no_heads_hungry = 0;
    // E-M7b (1 March)
    std::vector<double> rich_share;     // per castro-year: the richest house's part of the herd value
    std::vector<double> weeks;          // weeks of food of each house
    // E-M19b
    std::int64_t sown_less = 0;
    std::int64_t sown_less_m2 = 0;
    // E-M23
    std::int64_t hunger_days = 0;
    std::int64_t hunger_deaths = 0;
    // E-M26 (E3b): the trades whose rate falls within ±50 % of what is usually given
    std::int64_t quoted = 0;
    std::int64_t quoted_in = 0;
    std::int64_t unquoted = 0;
    // E-M6 (E3b): a sheep in grain, the August before against the spring of the bad year (per seed)
    std::vector<double> sheep_ratio;
    std::vector<double> sheep_august;
    std::vector<double> sheep_spring;
    // P1359: August-October after the harvest, per partida-year: the bad year (bad tanda) and normal years (corta)
    std::vector<double> sheep_autumn;
    // E-M9
    std::int64_t food_ns = 0;
    std::int64_t person_days = 0;
    // TQ1 (P1683): arrow and figure said against the week before, contradictions
    std::int64_t tq_checked = 0;
    std::int64_t tq_bad = 0;
    std::int64_t tq_moved = 0;  // ... the figure said changed
    std::int64_t hash_fails = 0;  // E-M29
    std::int64_t hash_pairs = 0;
};

FoundingOptions e3_options(bool trade) {
    FoundingOptions o;
    o.prestige = true;
    o.conflicts = true;
    o.mountain = true;
    o.trade = trade;
    o.larder = trade;  // E3b: what is usually given (read only: changes nothing)
    return o;
}

bool play_e3(std::uint64_t seed, std::int64_t years, bool bad, bool trade, E3Totals& t) {
    FoundingSetup s = create_founding(seed, from_bce(300), kE3DataDir, e3_options(trade));
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    if (bad) s.food->force_next_year(food_code::kBadYear);
    FoodTimer timer;
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == "food") timer.index = i;
    }
    world.set_observer(&timer);
    // (house, agricultural year) -> trades; and the herd given while not in red.
    std::map<std::pair<PersonId, std::int32_t>, std::int64_t> per_house;
    std::map<std::pair<PersonId, std::int32_t>, std::pair<std::int64_t, std::int64_t>> herd_given;  // given, herd at first
    std::set<std::pair<PersonId, std::int32_t>> emptied;
    struct Given {
        std::int64_t day;
        PersonId from;
        PersonId to;
        std::uint8_t good;
    };
    std::vector<Given> recent;
    std::map<PersonId, std::vector<std::int64_t>> hungry_days;  // per house, the days with hunger
    std::vector<std::pair<PersonId, std::int64_t>> food_traded;  // (asker, day) of the trades for food
    const std::int64_t end = world.days_elapsed() + years * kDaysPerYear;
    const std::int32_t first_year = world.date().year;
    double august = 0, spring = 0;
    std::int32_t august_n = 0, spring_n = 0;
    std::map<std::int32_t, std::pair<double, std::int32_t>> autumn;  // calendar year -> sum, n
    std::set<std::pair<PersonId, std::int32_t>> seen_house_years;
    LarderTradeTable prev_table;  // TQ1: the table of the trade day before
    while (world.days_elapsed() < end) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::int32_t doy = world.date().day_of_year;
        const std::size_t cls = std::min<std::size_t>(s.food->weather().year_class, 2);
        const std::int32_t ayear = s.food->weather().year;
        ++t.castro_days[cls];
        t.person_days += static_cast<std::int64_t>(world.people().living().size());
        for (const std::int64_t v : s.food->eaten_today()) t.eaten[cls] += v;
        const std::vector<HouseFood> hs = s.food->houses_processed(world, s.founded);
        for (const HouseFood& h : hs) {
            seen_house_years.insert({h.house, ayear});
            if (bad) t.hunger_days += h.max_hunger >= 7 ? 1 : 0;
            if (h.max_hunger >= 7) hungry_days[h.house].push_back(today);
        }
        const LarderTradeTable* table = s.larder != nullptr ? s.larder->trade_table(s.founded) : nullptr;
        if (table != nullptr && table->day == today && prev_table.day >= 0 && prev_table.day < today) {
            // TQ1 (P1683): the arrow never contradicts the figure said (larder_rules::said_rate, the words of `trueque`).
            const std::int64_t qkg = s.larder->data().params.quote_kg;
            for (std::uint8_t g = 0; g < trade_good::kGoods; ++g) {
                const LarderQuote& q = table->quotes[g];
                const LarderQuote& b = prev_table.quotes[g];
                if (!q.known || !b.known || !q.arrow_known || q.ref != b.ref || (g > trade_good::kBean && !trade_good::is_head(g))) continue;
                const std::int64_t now = larder_rules::said_rate(trade_good::is_food(g), trade_good::is_head(q.ref), q.rate, qkg);
                const std::int64_t was = larder_rules::said_rate(trade_good::is_food(g), trade_good::is_head(b.ref), b.rate, qkg);
                if (now < 0 || was < 0) continue;
                ++t.tq_checked;
                if (now != was) ++t.tq_moved;
                if ((now != was && q.arrow == 0) || (now > was && q.arrow < 0) || (now < was && q.arrow > 0)) ++t.tq_bad;
            }
        }
        if (table != nullptr && table->day == today) prev_table = *table;
        if (table != nullptr && table->day == today) {
            // E-M6: the sheep in kcal of grain, August of the first year and April-May of the next.
            const LarderQuote& q = table->quotes[trade_good::kSheep];
            const std::int32_t month = month_of(doy);
            // P1359: August-October of the bad year (the first of the bad tanda) or of a normal year (corta).
            const bool autumn_month = month >= 7 && month <= 9;
            if (q.known && autumn_month && (bad ? world.date().year == first_year : s.food->weather().year_class == food_code::kNormalYear)) {
                auto& a = autumn[world.date().year];
                a.first += static_cast<double>(q.rate_kcal);
                ++a.second;
            }
            if (q.known && world.date().year == first_year && month == 7) {
                august += static_cast<double>(q.rate_kcal);
                ++august_n;
            }
            if (q.known && world.date().year == first_year + 1 && (month == 3 || month == 4)) {
                spring += static_cast<double>(q.rate_kcal);
                ++spring_n;
            }
        }
        for (const FoodSystem::TradeDone& d : s.food->trades(today)) {
            // E-M26: the trade's kcal of food for one unit of the other thing, against the table.
            if (table != nullptr && table->day == today) {
                std::uint8_t g = trade_good::kNone;
                double kcal = 0;
                if (trade_good::is_head(d.asker_gave) && d.asker_gave_qty > 0) {
                    g = d.asker_gave;
                    kcal = static_cast<double>(d.giver_gave_qty) / static_cast<double>(d.asker_gave_qty);
                } else if (trade_good::is_head(d.giver_gave) && d.giver_gave_qty > 0) {
                    g = d.giver_gave;
                    kcal = static_cast<double>(d.asker_gave_qty) / static_cast<double>(d.giver_gave_qty);
                } else if (d.giver_gave <= trade_good::kBean && d.giver_gave_qty > 0) {
                    g = d.giver_gave;  // the seed: grain of one class for the crop it lacks
                    kcal = static_cast<double>(d.asker_gave_qty) * static_cast<double>(s.larder->quote_unit_kcal(g)) /
                           static_cast<double>(d.giver_gave_qty);
                }
                if (g < trade_good::kGoods && table->quotes[g].known && table->quotes[g].rate_kcal > 0) {
                    const double r = kcal / static_cast<double>(table->quotes[g].rate_kcal);
                    ++t.quoted;
                    t.quoted_in += r >= 0.5 && r <= 1.5 ? 1 : 0;
                } else {
                    ++t.unquoted;
                }
            }
            ++t.trades[cls];
            ++t.by_lack[std::min<std::size_t>(d.lack, 4)];
            ++t.by_bond[std::min<std::size_t>(d.bond, 2)];
            t.moved[cls] += d.asker_gave_use + d.giver_gave_use;
            if (cls == 0) t.moved_normal_lack[std::min<std::size_t>(d.lack, 4)] += d.asker_gave_use + d.giver_gave_use;
            ++per_house[{d.asker, ayear}];
            ++per_house[{d.giver, ayear}];
            if (d.asker_got_value < d.asker_lost_value || d.giver_got_value < d.giver_lost_value) ++t.losing;
            t.ruin += d.ruin ? 1 : 0;
            if (d.lack == trade_lack::kHunger || d.lack == trade_lack::kFood) food_traded.emplace_back(d.asker, today);
            // The herd given by a house not in red (the giver of heads; the
            // asker only gives heads with the food in red).
            if (trade_good::is_head(d.giver_gave)) {
                auto& g = herd_given[{d.giver, ayear}];
                if (g.second == 0) g.second = d.giver_herd_use;
                g.first += d.giver_gave_use;
            }
            if (d.asker_no_heads && emptied.insert({d.asker, ayear}).second) {
                ++t.no_heads;
                t.no_heads_hungry += d.asker_hungry ? 1 : 0;
            }
            // «Vueltas»: what one gives the other came the other way within 8 weeks.
            for (const Given& r : recent) {
                if (today - r.day > 56) continue;
                if ((r.from == d.giver && r.to == d.asker && r.good == d.asker_gave) ||
                    (r.from == d.asker && r.to == d.giver && r.good == d.giver_gave)) {
                    ++t.returns;
                    break;
                }
            }
            recent.push_back(Given{today, d.asker, d.giver, d.asker_gave});
            recent.push_back(Given{today, d.giver, d.asker, d.giver_gave});
        }
        std::erase_if(recent, [&](const Given& r) { return today - r.day > 56; });
        if (!bad && s.food->weather().year_class == food_code::kNormalYear) {
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind != event_kind::kSownLess) continue;
                ++t.sown_less;
                t.sown_less_m2 += e.value;
            }
        }
        if (!bad && doy == 59 && !hs.empty()) {
            std::int64_t sum = 0, top = 0;
            for (const HouseFood& h : hs) {
                std::int64_t v = 0;
                for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                    v += food_classes::mul_div(std::max<std::int64_t>(0, h.heads[k].raw()), s.food->head_kcal(k), Fixed::kOneRaw);
                }
                sum += v;
                top = std::max(top, v);
                if (h.need_day > 0) t.weeks.push_back(static_cast<double>(h.food + h.acorns) / static_cast<double>(7 * h.need_day));
            }
            if (sum > 0) t.rich_share.push_back(static_cast<double>(top) / static_cast<double>(sum));
        }
    }
    world.set_observer(nullptr);
    t.food_ns += timer.total_ns;
    for (const auto& [year, a] : autumn) {
        if (a.second > 0) t.sheep_autumn.push_back(a.first / a.second);
    }
    if (bad && august_n > 0 && spring_n > 0) {
        t.sheep_august.push_back(august / august_n);
        t.sheep_spring.push_back(spring / spring_n);
        t.sheep_ratio.push_back((august / august_n) / (spring / spring_n));
    }
    for (const auto& [house, day] : food_traded) {
        if (day - 28 < 0 || day + 28 > world.days_elapsed()) continue;
        ++t.food_trades;
        for (const std::int64_t h : hungry_days[house]) {
            t.hunger_before += h >= day - 28 && h < day ? 1 : 0;
            t.hunger_after += h >= day && h < day + 28 ? 1 : 0;
        }
    }
    t.house_years += static_cast<std::int64_t>(seen_house_years.size());
    for (const auto& [key, n] : per_house) t.busy_house_years += n > 6 ? 1 : 0;
    for (const auto& [key, g] : herd_given) t.herd_ruined += g.second > 0 && g.first * 4 > g.second ? 1 : 0;
    const FoodSystem::TradeStats& st = s.food->trade_stats();
    for (std::size_t i = 0; i < st.refused.size(); ++i) t.refused[i] += st.refused[i];
    t.nothing_to_give += st.nothing_to_give;
    for (std::size_t l = 0; l < st.sourced_refused.size(); ++l) {
        for (std::size_t i = 0; i < st.sourced_refused[l].size(); ++i) t.sourced_refused[l][i] += st.sourced_refused[l][i];
    }
    for (std::size_t i = 0; i < st.asks.size(); ++i) {
        t.asks[i] += st.asks[i];
        t.sourced[i] += st.sourced[i];
        t.sourced_closed[i] += st.sourced_done[i] + st.sourced_next[i];
        t.near_sourced[i] += st.near_sourced[i];
        t.sourced_short[i] += st.sourced_short[i];
        t.sourced_no_gain[i] += st.sourced_no_gain[i];
        t.done[i] += st.done[i];
    }
    t.seed_short += st.seed_short;
    t.seed_short_red += st.seed_short_red;
    if (bad) t.hunger_deaths += s.food->ledger(s.founded)->hunger_deaths;
    return true;
}

// E-M29: the barter off against the options of before, the same hash every day.
bool e3_pair(std::uint64_t seed, std::int64_t years, E3Totals& t) {
    FoundingOptions before;
    before.prestige = true;
    before.conflicts = true;
    before.mountain = true;
    FoundingSetup a = create_founding(seed, from_bce(300), kE3DataDir, e3_options(false));
    FoundingSetup b = create_founding(seed, from_bce(300), kE3DataDir, before);
    if (!a || !b) return false;
    ++t.hash_pairs;
    for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
        if (a.world->state_hash() != b.world->state_hash()) {
            ++t.hash_fails;
            return true;
        }
    }
    return true;
}

double percentile(std::vector<double> v, double q) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const auto at = static_cast<std::size_t>(q * static_cast<double>(v.size() - 1));
    return v[at];
}

double mean(const std::vector<double>& v) {
    if (v.empty()) return 0.0;
    double s = 0;
    for (const double x : v) s += x;
    return s / static_cast<double>(v.size());
}

}  // namespace

int run_e3(std::int64_t seeds, std::int64_t years, std::int64_t bad_seeds, std::int64_t pairs, bool check) {
    const auto t0 = std::chrono::steady_clock::now();
    E3Totals on, off, bad_on, bad_off;
    for (std::int64_t k = 0; k < seeds; ++k) {
        if (!play_e3(static_cast<std::uint64_t>(k + 1), years, false, true, on)) return 1;
        if (!play_e3(static_cast<std::uint64_t>(k + 1), years, false, false, off)) return 1;
    }
    for (std::int64_t k = 0; k < bad_seeds; ++k) {
        if (!play_e3(static_cast<std::uint64_t>(2000 + k), 4, true, true, bad_on)) return 1;
        if (!play_e3(static_cast<std::uint64_t>(2000 + k), 4, true, false, bad_off)) return 1;
    }
    for (std::int64_t k = 0; k < pairs; ++k) {
        if (!e3_pair(static_cast<std::uint64_t>(k + 1), 2, off)) return 1;
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    bool ok = true;
    const auto judge = [&](bool pass, const char* id, const std::string& text) {
        std::printf("%-7s %s  %s\n", id, pass ? "cumple   " : "NO CUMPLE", text.c_str());
        ok = ok && pass;
    };
    const auto f = [](const char* fmt, auto... v) {
        char buf[600];
        std::snprintf(buf, sizeof buf, fmt, v...);
        return std::string(buf);
    };
    const auto per_year = [](std::int64_t n, std::int64_t days) {
        return days > 0 ? static_cast<double>(n) * kDaysPerYear / static_cast<double>(days) : 0.0;
    };
    std::printf("Economía E3 · el trueque dentro del castro: %lld semillas x %lld años, %lld de años malos x 4, con y sin E3 (%.0f s)\n\n",
                static_cast<long long>(seeds), static_cast<long long>(years), static_cast<long long>(bad_seeds), secs);

    // E-M23 (P1331): it does not worsen the hunger (+2 %) nor the deaths (+10 %); with «de
    // dónde», >= 40 % of the asks for food end in a trade; the hunger of the houses that traded.
    const double worse = bad_off.hunger_days > 0
                             ? 100.0 * static_cast<double>(bad_on.hunger_days - bad_off.hunger_days) / static_cast<double>(bad_off.hunger_days)
                             : 0.0;
    const double deaths_worse = bad_off.hunger_deaths > 0
                                    ? 100.0 * static_cast<double>(bad_on.hunger_deaths - bad_off.hunger_deaths) / static_cast<double>(bad_off.hunger_deaths)
                                    : 0.0;
    const std::int64_t food_sourced = on.sourced[1] + on.sourced[2] + bad_on.sourced[1] + bad_on.sourced[2];
    const std::int64_t food_done = on.sourced_closed[1] + on.sourced_closed[2] + bad_on.sourced_closed[1] + bad_on.sourced_closed[2];
    const double food_closed = food_sourced > 0 ? 100.0 * static_cast<double>(food_done) / static_cast<double>(food_sourced) : 0.0;
    judge(worse <= 2.0 && deaths_worse <= 10.0 && food_closed >= 25.0, "E-M23",
          f("años malos: días de hambre %lld con E3 y %lld sin (%+.1f %%, ≤ +2), muertes por hambre %lld y %lld (%+.1f %%, ≤ +10); con de dónde (P1338), %lld de %lld faltas de comida acaban en trato esa semana o la siguiente (%.0f %%, ≥ 25, P1357)",
            static_cast<long long>(bad_on.hunger_days), static_cast<long long>(bad_off.hunger_days), worse,
            static_cast<long long>(bad_on.hunger_deaths), static_cast<long long>(bad_off.hunger_deaths), deaths_worse,
            static_cast<long long>(food_done), static_cast<long long>(food_sourced), food_closed));
    {
        const auto all = [&](std::size_t l, std::uint8_t r) {
            return static_cast<long long>(on.sourced_refused[l][r] + bad_on.sourced_refused[l][r]);
        };
        std::printf("        con de dónde y sin trato esa semana (corta y malos), la primera casa: comida, no le interesa %lld, no vale la pena %lld, no le sobra %lld; simiente, %lld, %lld y %lld\n",
                    all(1, trade_reason::kNotInterested) + all(2, trade_reason::kNotInterested),
                    all(1, trade_reason::kNotWorth) + all(2, trade_reason::kNotWorth), all(1, trade_reason::kNoSpare) + all(2, trade_reason::kNoSpare),
                    all(3, trade_reason::kNotInterested), all(3, trade_reason::kNotWorth), all(3, trade_reason::kNoSpare));
        std::printf("        casi de dónde (un sobrante entre 1 kcal y una semana, P1338): comida %lld, simiente %lld; sin nadie con sobrante: no le sobra %lld\n",
                    static_cast<long long>(on.near_sourced[1] + on.near_sourced[2] + bad_on.near_sourced[1] + bad_on.near_sourced[2]),
                    static_cast<long long>(on.near_sourced[3] + bad_on.near_sourced[3]),
                    static_cast<long long>(on.refused[trade_reason::kNoSpare] + bad_on.refused[trade_reason::kNoSpare]));
    }
    {
        const auto sum = [&](const std::array<std::int64_t, 5>& a, const std::array<std::int64_t, 5>& b, std::size_t l) {
            return static_cast<long long>(a[l] + b[l]);
        };
        const long long fs = sum(on.sourced_short, bad_on.sourced_short, 1) + sum(on.sourced_short, bad_on.sourced_short, 2);
        const long long fg = sum(on.sourced_no_gain, bad_on.sourced_no_gain, 1) + sum(on.sourced_no_gain, bad_on.sourced_no_gain, 2);
        std::printf("        «no le interesa» partido (P1357): comida, no le alcanza para una cabeza %lld, no le compensa %lld (%.0f %%; a Roi si pasa de la mitad); simiente, %lld y %lld\n",
                    fs, fg, fs + fg > 0 ? 100.0 * static_cast<double>(fg) / static_cast<double>(fs + fg) : 0.0,
                    sum(on.sourced_short, bad_on.sourced_short, 3), sum(on.sourced_no_gain, bad_on.sourced_no_gain, 3));
    }
    {
        const std::int64_t n = on.food_trades + bad_on.food_trades;
        const std::int64_t before = on.hunger_before + bad_on.hunger_before;
        const std::int64_t after = on.hunger_after + bad_on.hunger_after;
        std::printf("        las casas que cambiaron por comida (%lld tratos): %.1f días de hambre en los 28 antes y %.1f en los 28 después\n",
                    static_cast<long long>(n), n > 0 ? static_cast<double>(before) / static_cast<double>(n) : 0.0,
                    n > 0 ? static_cast<double>(after) / static_cast<double>(n) : 0.0);
    }
    // E-M24
    const auto share = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const double moved_normal = share(on.moved[0], on.eaten[0]);
    const double moved_bad = share(bad_on.moved[2], bad_on.eaten[2]);
    const double busy = share(on.busy_house_years, on.house_years);
    const std::int64_t all_trades = on.trades[0] + on.trades[1] + on.trades[2];
    const double returns = share(on.returns, all_trades);
    judge(moved_normal <= 5.0 && moved_bad <= 12.0 && busy <= 10.0 && returns <= 5.0, "E-M24",
          f("lo que se mueve: %.2f %% de lo que se come en años normales (≤ 5), %.2f %% en años malos (≤ 12); casas con más de 6 tratos en un año %.1f %% (≤ 10); vueltas %.1f %% de los tratos (≤ 5)",
            moved_normal, moved_bad, busy, returns));
    // E-M7
    const double normal_rate = per_year(on.trades[0], on.castro_days[0]);
    const double bad_rate = per_year(bad_on.trades[2], bad_on.castro_days[2]);
    judge(normal_rate >= 2.5 && normal_rate <= 20.0 && bad_rate >= 1.3 * normal_rate, "E-M7",
          f("tratos al año: %.2f en años normales (2,5–20, P1337), %.2f en años malos (≥ 1,3 × los normales = %.1f)", normal_rate, bad_rate,
            1.3 * normal_rate));
    std::printf("        por falta (corta): hambre %lld, comida %lld, simiente %lld, ganado %lld; por lazo: sin lazo %lld, grado 2 %lld\n",
                static_cast<long long>(on.by_lack[1]), static_cast<long long>(on.by_lack[2]), static_cast<long long>(on.by_lack[3]),
                static_cast<long long>(on.by_lack[4]), static_cast<long long>(on.by_bond[0]), static_cast<long long>(on.by_bond[2]));
    std::printf("        por falta (malos): hambre %lld, comida %lld, simiente %lld, ganado %lld\n",
                static_cast<long long>(bad_on.by_lack[1]), static_cast<long long>(bad_on.by_lack[2]),
                static_cast<long long>(bad_on.by_lack[3]), static_cast<long long>(bad_on.by_lack[4]));
    std::printf("        lo movido en años normales por falta: hambre %.2f %%, comida %.2f %%, simiente %.2f %%, ganado %.2f %%\n",
                share(on.moved_normal_lack[1], on.eaten[0]), share(on.moved_normal_lack[2], on.eaten[0]),
                share(on.moved_normal_lack[3], on.eaten[0]), share(on.moved_normal_lack[4], on.eaten[0]));
    std::printf("        buscan trato (corta): hambre %lld, comida %lld, simiente %lld, ganado %lld; (malos): %lld, %lld, %lld, %lld\n",
                static_cast<long long>(on.asks[1]), static_cast<long long>(on.asks[2]), static_cast<long long>(on.asks[3]),
                static_cast<long long>(on.asks[4]), static_cast<long long>(bad_on.asks[1]), static_cast<long long>(bad_on.asks[2]),
                static_cast<long long>(bad_on.asks[3]), static_cast<long long>(bad_on.asks[4]));
    std::printf("        semanas-casa con la simiente en rojo (corta): %lld, de ellas con la comida en rojo %lld\n",
                static_cast<long long>(on.seed_short), static_cast<long long>(on.seed_short_red));
    std::printf("        sin trato (corta): no le sobra %lld, no le interesa %lld, ya trató %lld, no vale la pena %lld; sin nada que dar %lld\n",
                static_cast<long long>(on.refused[trade_reason::kNoSpare]), static_cast<long long>(on.refused[trade_reason::kNotInterested]),
                static_cast<long long>(on.refused[trade_reason::kTradedWeek]), static_cast<long long>(on.refused[trade_reason::kNotWorth]),
                static_cast<long long>(on.nothing_to_give));
    // E-M25 (P1335): no loss of aprecio, no house out of the red left under its floor, and
    // without any head only with hunger; the herd given by houses out of the red, reported.
    const std::int64_t no_heads = on.no_heads + bad_on.no_heads;
    const std::int64_t no_heads_hungry = on.no_heads_hungry + bad_on.no_heads_hungry;
    const std::int64_t house_years = on.house_years + bad_on.house_years;
    judge(on.losing + bad_on.losing == 0 && on.ruin + bad_on.ruin == 0 && share(no_heads, house_years) <= 2.0 &&
              no_heads == no_heads_hungry,
          "E-M25",
          f("tratos en que una casa pierde aprecio: %lld (0); casas fuera del rojo que quedan bajo su suelo: %lld (0); sin ninguna cabeza por trueque: %lld de %lld años-casa (%.2f %%, ≤ 2), con hambre %lld",
            static_cast<long long>(on.losing + bad_on.losing), static_cast<long long>(on.ruin + bad_on.ruin),
            static_cast<long long>(no_heads), static_cast<long long>(house_years), share(no_heads, house_years),
            static_cast<long long>(no_heads_hungry)));
    std::printf("        casas-año fuera del rojo que dan más del 25 %% de su ganado: %lld (se informa, P1335)\n",
                static_cast<long long>(on.herd_ruined + bad_on.herd_ruined));
    // E-M7b
    const double rich_on = 100.0 * mean(on.rich_share);
    const double rich_off = 100.0 * mean(off.rich_share);
    const auto spread = [](const std::vector<double>& w) {
        const double p10 = percentile(w, 0.10);
        return p10 > 0 ? percentile(w, 0.90) / p10 : 0.0;
    };
    const double s_on = spread(on.weeks);
    const double s_off = spread(off.weeks);
    const double s_ratio = s_off > 0 ? 100.0 * s_on / s_off : 0.0;
    judge(rich_on <= rich_off + 5.0 && s_ratio >= 70.0 && s_ratio <= 130.0, "E-M7b",
          f("1-III: la casa más rica tiene el %.1f %% del ganado con E3 y el %.1f %% sin (≤ +5); P90/P10 de las semanas de comida %.2f con y %.2f sin (%.0f %%, 70–130)",
            rich_on, rich_off, s_on, s_off, s_ratio));
    // E-M19b (P1334): it does not worsen, and with «de dónde» >= 40 % of the asks for seed end in a trade.
    const double seed_worse = off.sown_less > 0 ? 100.0 * static_cast<double>(on.sown_less - off.sown_less) / static_cast<double>(off.sown_less) : 0.0;
    const std::int64_t seed_sourced = on.sourced[3] + bad_on.sourced[3];
    const std::int64_t seed_done = on.sourced_closed[3] + bad_on.sourced_closed[3];
    const double seed_closed = seed_sourced > 0 ? 100.0 * static_cast<double>(seed_done) / static_cast<double>(seed_sourced) : 100.0;
    // P1744: b) with Wilson, as GF5: meets at >= 25 %; AVISO if below but the 95 % interval reaches it;
    // NO CUMPLE if the whole interval is below.
    double seed_hi = 100.0;
    double seed_lo = 100.0;
    if (seed_sourced > 0) {
        const double z = 1.959964;
        const double n = static_cast<double>(seed_sourced);
        const double p = static_cast<double>(seed_done) / n;
        const double d = 1 + z * z / n;
        const double c = (p + z * z / (2 * n)) / d;
        const double h = z * std::sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d;
        seed_lo = 100 * std::max(0.0, c - h);
        seed_hi = 100 * std::min(1.0, c + h);
    }
    const char* seed_word = seed_closed >= 25.0 ? "cumple" : seed_hi >= 25.0 ? "AVISO" : "NO CUMPLE";
    judge(seed_worse <= 2.0 && seed_hi >= 25.0, "E-M19b",
          f("siembran menos por falta de simiente (años normales): %lld con E3, %lld sin (%+.0f %%, ≤ +2; superficie salvada %.1f ha); con de dónde, %lld de %lld faltas de simiente acaban en trato (%.0f %%, ≥ 25, P1357; Wilson 95 %% %.0f-%.0f %%: %s, P1744)",
            static_cast<long long>(on.sown_less), static_cast<long long>(off.sown_less), seed_worse,
            static_cast<double>(off.sown_less_m2 - on.sown_less_m2) / 10000.0, static_cast<long long>(seed_done),
            static_cast<long long>(seed_sourced), seed_closed, seed_lo, seed_hi, seed_word));
    // TQ1 (P1683): the arrow of `trueque` never contradicts the figure said, against the week before.
    judge(on.tq_bad == 0, "TQ1",
          f("flecha y cifra dicha que se contradicen frente a la semana anterior: %lld de %lld (0); la cifra dicha cambió en %lld",
            static_cast<long long>(on.tq_bad), static_cast<long long>(on.tq_checked), static_cast<long long>(on.tq_moved)));
    // E-M26 (E3b): what is usually given is honest.
    {
        const std::int64_t n = on.quoted + bad_on.quoted;
        const std::int64_t in = on.quoted_in + bad_on.quoted_in;
        const double pct = n > 0 ? 100.0 * static_cast<double>(in) / static_cast<double>(n) : 0.0;
        judge(pct >= 70.0, "E-M26",
              f("tratos cuya razón cae a ±50 %% de lo que se suele dar ese día: %lld de %lld (%.0f %%, ≥ 70); sin tabla para esa cosa: %lld",
                static_cast<long long>(in), static_cast<long long>(n), pct, static_cast<long long>(on.unquoted + bad_on.unquoted)));
    }
    // E-M6 (P1359): a sheep in grain, August-October after the harvest of a bad year against normal
    // years: 1.3-3 times less (medians per partida-year); the spring against August, reported.
    {
        const double normal = percentile(on.sheep_autumn, 0.5);
        const double badv = percentile(bad_on.sheep_autumn, 0.5);
        const double r = badv > 0 ? normal / badv : 0.0;
        judge(r >= 1.3 && r <= 3.0, "E-M6",
              f("una oveja en grano en agosto–octubre: unos %.0f kg en años normales (%zu partidas-año) y %.0f kg tras la siega de un año malo (%zu partidas): %.2f veces menos (1,3–3, P1359)",
                normal / 3380.0, on.sheep_autumn.size(), badv / 3380.0, bad_on.sheep_autumn.size(), r));
        const double a = mean(bad_on.sheep_august);
        const double sp = mean(bad_on.sheep_spring);
        std::printf("        el año malo, agosto frente a abril–mayo del siguiente (se informa): unos %.0f kg y %.0f kg (%.2f; mediana por partida %.2f)\n",
                    a / 3380.0, sp / 3380.0, sp > 0 ? a / sp : 0.0, percentile(bad_on.sheep_ratio, 0.5));
    }
    // E-M29
    judge(off.hash_fails == 0, "E-M29",
          f("sin E3, la misma huella que con las opciones de antes: %lld de %lld semillas distintas (2 años cada una)",
            static_cast<long long>(off.hash_fails), static_cast<long long>(off.hash_pairs)));
    // E-M9 (only meaningful in release): the food's time with and without, per person-day.
    const double ns_on = on.person_days > 0 ? static_cast<double>(on.food_ns) / static_cast<double>(on.person_days) : 0.0;
    const double ns_off = off.person_days > 0 ? static_cast<double>(off.food_ns) / static_cast<double>(off.person_days) : 0.0;
    judge(ns_on - ns_off <= 30.0, "E-M9",
          f("la comida: %.1f ns por persona-día con E3 y %.1f sin: el trueque, %.1f ns (≤ 30; medir en release)", ns_on, ns_off, ns_on - ns_off));
    std::printf("\nE-M28 se mira con las otras herramientas.\n");
    if (!check) return 0;
    std::printf("\n%s\n", ok ? "Todo cumple." : "Hay criterios que NO CUMPLEN.");
    return ok ? 0 : 1;
}
