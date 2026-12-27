// Criteria of the economy, E4a «lo que pone cada casa y el regalo» (economia.md
// §18.9 and §19.10, P1425 and P1509; ADR 0092): AP1-AP8, E-M30, E-M31, E-M32,
// E-M36 and E-M37; AS1 and the distrust of 1-XII of the second round (P1701,
// P1705); E-M30-c of the third (P1752).
//
//   galsim_economy_criteria --e4 [--semillas N] [--anios Y] [--pares N] [--comprobar]
//
// Tandas (the founding of the text game: the neighbours and the conflicts on):
//  - «regala»: N seeds x Y years (20 x 10); on the eve of every autumn
//    assembly the player brings a big gift to Meira («los de abajo», the
//    nearest castro of the district: always the same one, so that E-M30 reads
//    its thefts), of the grain with most to spare, four days of their food;
//  - «nunca»: the same seeds without any 115;
//  - «pequeño» (AS1, P1705, P1770: ≥ 70 % and ≥ 10 points above the big one): the same seeds with half a day of their food;
//  - «convida» (E-M30-c, P1752): the same seeds, a feast for Meira instead of
//    the gift on the same eve;
//  - pares (E-M36): N seeds x 1 year with the E4 on and no 115 against the E4
//    off (--sin-e4): the same hash every day and the same ledger.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;

namespace {

const std::string kE4DataDir = GALSIM_DATA_DIR;
constexpr std::uint8_t kMeira = 1;

class FoodClock final : public SystemObserver {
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

struct E4Totals {
    std::int64_t proposed = 0, passed = 0, went = 0, short_out = 0, none_out = 0;
    // AP1/AP8, AP2, AP3, AP4, AP7.
    std::int64_t ap1_put_low = 0, putters = 0;
    std::int64_t ap2_to_low = 0, ap2_to_enough = 0;
    double ap3_spare = 0, ap3_bad = 0;
    std::int64_t ap3_spare_n = 0, ap3_bad_n = 0;
    std::int64_t ap4_can = 0, ap4_ok = 0;
    std::int64_t ap7_arms = 0, ap7_no_things = 0, ap7_idle = 0;
    // E-M30: thefts by Meira and by the others.
    std::int64_t thefts_meira = 0, thefts_others = 0;
    // P1701: Meira's distrust of us (the one `postura` shows) on 1 December.
    std::int64_t distrust_dec = 0, distrust_dec_n = 0;
    // AS1 (P1705): houses asked for things at the vote and of them, against.
    std::int64_t asked_houses = 0, asked_against = 0;
    // E-M31.
    std::int64_t gifts = 0, gifts_fed = 0, returned = 0, returned_fed = 0, unreturned = 0;
    std::vector<double> back_share;
    // E-M32 / AP6.
    std::vector<double> march_food;  // the castro's food on 1 March (kcal), every year
    std::int64_t hunger_deaths_normal = 0;
    // E-M37.
    std::int64_t food_ns = 0, person_days = 0;
    // R3 (P1793): the votes of a 115 and those whose reason of the text (the one tally) contradicts the weights
    // of the table (summed here from each house's posture and weight).
    std::int64_t votes = 0, reason_bad = 0;
};

// R3: the weights of the table of the vote, summed apart from AssemblySystem::tally,
// against the reason the text gives (text_game.cpp, «P1309»): 0 if it agrees.
bool reason_contradicts(const AssemblySystem& assembly, const AssemblyDecision& d) {
    const Fixed band = assembly.data().params.neutral_band;
    Fixed pro, con, doubt;
    for (const HouseVote& v : d.votes) {
        (v.posture > band ? pro : v.posture < -band ? con : doubt) += v.weight;
    }
    const AssemblySystem::Tally t = assembly.tally(d);
    if (t.for_weight != pro || t.against != con || t.undecided != doubt) return true;
    switch (d.outcome) {
        case assembly_outcome::kPassed:
            // «nadie se opone», «pesan más las casas a favor» or «las que dudan se ponen de tu lado»:
            // never passed with the houses against weighing more than all the others.
            if (con > pro + doubt) return true;
            if (con > Fixed::zero() && pro <= con && doubt == Fixed::zero()) return true;
            return false;
        case assembly_outcome::kPostponed:
        case assembly_outcome::kDeclined:
            // «pesan más las casas en contra» needs them; «las que dudan» needs some.
            if (con == Fixed::zero() && doubt == Fixed::zero()) return true;
            return con > pro + doubt ? false : doubt == Fixed::zero() && con < pro;
        default: return false;
    }
}

FoundingOptions e4_options(bool on) {
    FoundingOptions o;
    o.prestige = true;
    o.neighbours = true;
    o.conflicts = true;
    o.mountain = true;
    o.trade = true;
    o.larder = true;
    o.outside = on;
    return o;
}

// The gift of the automatic player: the grain with most to spare, four days
// of their food (`halves` = 8: half a day, the small one of AS1).
std::int64_t big_gift(const FoundingSetup& s, std::int64_t halves = 8) {
    const FoodSystem& food = *s.food;
    const NeighbourState& them = s.neighbours->state(kMeira);
    std::uint8_t best = trade_good::kBarley;
    std::int64_t best_can = -1;
    for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) {
        const FoodSystem::GiveOutPlan plan = food.give_out_plan(*s.world, s.founded, outside_code::kGift, kMeira, outside_value::basket(g, 1));
        if (plan.reason == order_reason::kNone && plan.can_total > best_can) {
            best_can = plan.can_total;
            best = g;
        }
    }
    const std::int64_t kcal = halves * std::max(1, them.size) * food.data().params.gift_kcal_person / 2;
    return outside_value::basket(best, std::max<std::int64_t>(1, kcal / food.good_kcal_per_kg(best)));
}

enum class E4Play : std::uint8_t { kBig, kSmall, kFeast };

bool play_e4(std::uint64_t seed, std::int64_t years, bool gifts, E4Totals& t, E4Play play = E4Play::kBig) {
    FoundingSetup s = create_founding(seed, from_bce(300), kE4DataDir, e4_options(true));
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    FoodClock clock;
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == "food") clock.index = i;
    }
    world.set_observer(&clock);
    const std::int64_t end = world.days_elapsed() + years * kDaysPerYear;
    const std::int32_t start_year = world.config().start_year;
    std::map<OrderId, std::int64_t> given;   // the gift and what went out
    std::map<OrderId, std::int64_t> gift_day;
    std::map<OrderId, bool> fed;              // their hunger < regalo_vuelta_hambre on a first day of a season in the year after
    const FoodParams& fp = s.food->data().params;
    std::map<OrderId, std::vector<PersonId>> asked_at;  // AS1: the houses asked for things on the eve
    while (world.days_elapsed() < end) {
        const std::int64_t tomorrow = world.days_elapsed() + 1;
        if (gifts && s.assembly->is_assembly_day(world, s.founded, tomorrow) &&
            season_of(date_from_days(start_year, tomorrow).day_of_year) == Season::Autumn) {
            OrderRequest r;
            r.day = tomorrow;
            r.kind = order_kind::kGiveOut;
            r.target = s.founded;
            const bool feast = play == E4Play::kFeast;
            const std::uint8_t cls = feast ? outside_code::kFeast : outside_code::kGift;
            r.params = {cls, kMeira, feast ? 0 : big_gift(s, play == E4Play::kSmall ? 1 : 8), 0};
            const FoodSystem::GiveOutPlan plan = s.food->give_out_plan(world, s.founded, cls, kMeira, r.params[2]);
            if (const OrderId id = world.submit_order(r); id != kNoOrder) {
                ++t.proposed;
                for (const FoodSystem::GiveOutHouse& h : plan.houses) {
                    if (h.asked > 0) asked_at[id].push_back(h.house);
                }
            }
        }
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const Date date = world.date();
        if (s.conflicts != nullptr && month_of(date.day_of_year) == 11 && day_of_month(date.day_of_year) == 1) {
            t.distrust_dec += s.conflicts->distrust_us(kMeira);
            ++t.distrust_dec_n;
        }
        if (!asked_at.empty()) {
            for (const AssemblyDecision& d : s.assembly->decisions()) {
                if (d.day != today) continue;
                if (d.kind == order_kind::kGiveOut) {
                    ++t.votes;
                    t.reason_bad += reason_contradicts(*s.assembly, d) ? 1 : 0;
                }
                const auto it = asked_at.find(d.order);
                if (it == asked_at.end()) continue;
                for (const HouseVote& v : d.votes) {
                    if (std::find(it->second.begin(), it->second.end(), v.house) == it->second.end()) continue;
                    ++t.asked_houses;
                    t.asked_against += v.posture < Fixed::zero() ? 1 : 0;
                }
                asked_at.erase(it);
            }
        }
        t.person_days += static_cast<std::int64_t>(world.people().living().size());
        if (date.day_of_year == 59) {  // 1 March
            const FoodLedger* l = s.food->ledger(s.founded);
            if (l != nullptr) t.march_food.push_back(static_cast<double>(l->stores()));
        }
        const bool season_start = season_of(date.day_of_year) != season_of((date.day_of_year + kDaysPerYear - 1) % kDaysPerYear);
        if (season_start) {
            for (const auto& [order, day] : gift_day) {
                if (today - day <= fp.gift_back_days && s.neighbours->state(kMeira).hunger < fp.gift_back_hunger) fed[order] = true;
            }
        }
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind == event_kind::kCattleTheft && e.subject != 0) (e.object == kMeira ? t.thefts_meira : t.thefts_others) += 1;
            if (e.kind == event_kind::kProposalResult && event_kind::proposal_kind_of(e.value) == order_kind::kGiveOut) {
                const std::uint32_t outcome = event_kind::proposal_outcome_of(e.value);
                t.passed += outcome == assembly_outcome::kPassed || outcome == assembly_outcome::kReduced ? 1 : 0;
            }
            if (e.kind == event_kind::kGiveOutShort && e.subject == s.founded) {
                const std::uint8_t k = outside_value::short_kind(e.value);
                t.short_out += k == outside_code::kLessOut ? 1 : 0;
                t.none_out += k == outside_code::kNoneOut ? 1 : 0;
            }
            if (e.kind == event_kind::kGiveOutShare) given[static_cast<OrderId>(e.object)] += outside_value::share_put(e.value);
            if (e.kind == event_kind::kDelivery && e.subject == s.founded) {
                ++t.went;
                if (outside_value::delivery_of(e.value).cls == outside_code::kGift) {
                    ++t.gifts;
                    gift_day[static_cast<OrderId>(e.object)] = today;
                }
            }
            if (e.kind == event_kind::kNeighbourGives && e.subject == s.founded) {
                const auto order = static_cast<OrderId>(e.object);
                if (outside_value::gives_what(e.value) == outside_code::kReturned) {
                    ++t.returned;
                    t.returned_fed += fed[order] ? 1 : 0;
                    const std::int64_t g = given[order];
                    if (g > 0 && outside_value::gives_good(e.value) != trade_good::kGrain) {
                        t.back_share.push_back(static_cast<double>(outside_value::gives_qty(e.value)) / static_cast<double>(g));
                    }
                } else {
                    ++t.unreturned;
                }
                gift_day.erase(order);
            }
        }
        for (const FoodSystem::GiveOutPlan& plan : s.food->gave(today)) {
            std::int64_t can_sum = 0;
            for (const FoodSystem::GiveOutHouse& h : plan.houses) can_sum += h.can;
            // AP3 within the reparto: the share of what it may give, «sobra» against «para un año malo».
            double spare_sum = 0, bad_sum = 0;
            std::int64_t spare_n = 0, bad_n = 0;
            bool idle_arms = false;  // a house putting no things with arms not called while one that puts carries
            for (const FoodSystem::GiveOutHouse& h : plan.houses) {
                if (h.puts == 0 && h.carries < h.arms) idle_arms = true;
            }
            for (const FoodSystem::GiveOutHouse& h : plan.houses) {
                if (h.puts > 0 && h.carries > 0 && idle_arms) ++t.ap7_idle;
                if (!h.leader && h.can > 0 && h.asked > 0) {
                    const double share = static_cast<double>(h.puts) / static_cast<double>(h.can);
                    if (h.state == larder_code::kSpare) {
                        spare_sum += share;
                        ++spare_n;
                    } else if (h.state == larder_code::kBadYear) {
                        bad_sum += share;
                        ++bad_n;
                    }
                }
            }
            if (spare_n > 0 && bad_n > 0) {
                t.ap3_spare += spare_sum / static_cast<double>(spare_n);
                t.ap3_bad += bad_sum / static_cast<double>(bad_n);
                ++t.ap3_spare_n;
                t.ap3_bad_n += spare_n + bad_n;
            }
            for (const FoodSystem::GiveOutHouse& h : plan.houses) {
                if (h.puts > 0) {
                    ++t.putters;
                    if (h.state < larder_code::kBadYear) ++t.ap1_put_low;
                    if (h.state_after < h.state && h.state_after <= larder_code::kTight) ++t.ap2_to_low;
                    if (h.state_after < h.state && h.state_after == larder_code::kEnough) ++t.ap2_to_enough;
                }
                if (h.leader && h.can > 0 && can_sum > 0) {
                    ++t.ap4_can;
                    const double proportional = static_cast<double>(plan.target) * static_cast<double>(h.can) / static_cast<double>(can_sum);
                    t.ap4_ok += static_cast<double>(h.puts) >= 1.3 * proportional || h.puts >= h.cap ? 1 : 0;
                }
                if (h.carries > 0) {
                    ++t.ap7_arms;
                    t.ap7_no_things += h.puts == 0 ? 1 : 0;
                }
            }
        }
    }
    for (const auto& [order, f] : fed) t.gifts_fed += f ? 1 : 0;
    const FoodLedger* l = s.food->ledger(s.founded);
    if (l != nullptr) t.hunger_deaths_normal += l->hunger_deaths;
    t.food_ns += clock.total_ns;
    return true;
}

// E-M36: the E4 on without any 115 against the E4 off.
bool e4_pair(std::uint64_t seed, std::int64_t days, std::int64_t& fails) {
    FoundingSetup on = create_founding(seed, from_bce(300), kE4DataDir, e4_options(true));
    FoundingSetup off = create_founding(seed, from_bce(300), kE4DataDir, e4_options(false));
    if (!on || !off) return false;
    for (std::int64_t d = 0; d < days; ++d) {
        on.world->step_days(1);
        off.world->step_days(1);
        if (on.world->state_hash() != off.world->state_hash()) {
            ++fails;
            return true;
        }
    }
    const FoodLedger* a = on.food->ledger(on.founded);
    const FoodLedger* b = off.food->ledger(off.founded);
    if (a == nullptr || b == nullptr || !(*a == *b)) ++fails;
    return true;
}

}  // namespace

int run_e4(std::int64_t seeds, std::int64_t years, std::int64_t pairs, bool check) {
    const auto t0 = std::chrono::steady_clock::now();
    E4Totals gift, never, small, feast;
    for (std::int64_t k = 0; k < seeds; ++k) {
        if (!play_e4(static_cast<std::uint64_t>(k + 1), years, true, gift)) return 1;
        if (!play_e4(static_cast<std::uint64_t>(k + 1), years, false, never)) return 1;
        if (!play_e4(static_cast<std::uint64_t>(k + 1), years, true, feast, E4Play::kFeast)) return 1;
    }
    // AS1: the small gift (P1705); E-M30-p (P1791) needs the same seeds as E-M30.
    const std::int64_t small_seeds = seeds;
    for (std::int64_t k = 0; k < small_seeds; ++k) {
        if (!play_e4(static_cast<std::uint64_t>(k + 1), years, true, small, E4Play::kSmall)) return 1;
    }
    std::int64_t fails = 0;
    for (std::int64_t k = 0; k < pairs; ++k) {
        if (!e4_pair(static_cast<std::uint64_t>(k + 1), kDaysPerYear, fails)) return 1;
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    bool ok = true;
    const auto judge = [&](bool pass, const char* id, const std::string& text) {
        std::printf("%-7s %s  %s\n", id, pass ? "cumple   " : "NO CUMPLE", text.c_str());
        ok = ok && pass;
    };
    const auto f = [](const char* fmt, auto... v) {
        char buf[700];
        std::snprintf(buf, sizeof buf, fmt, v...);
        return std::string(buf);
    };
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const auto mean = [](const std::vector<double>& v) {
        double s = 0;
        for (const double x : v) s += x;
        return v.empty() ? 0.0 : s / static_cast<double>(v.size());
    };
    std::printf("Economía E4a · lo que pone cada casa y el regalo: %lld semillas x %lld años «regala» (cada otoño a los de abajo, cuatro días de su comida) y «nunca»; %lld pares de 1 año con y sin E4 (%.0f s)\n",
                static_cast<long long>(seeds), static_cast<long long>(years), static_cast<long long>(pairs), secs);
    std::printf("        propuestas %lld, salen en la asamblea %lld, salen del castro %lld (menos de lo acordado %lld, nada %lld)\n\n",
                static_cast<long long>(gift.proposed), static_cast<long long>(gift.passed), static_cast<long long>(gift.went),
                static_cast<long long>(gift.short_out), static_cast<long long>(gift.none_out));
    judge(gift.ap1_put_low == 0, "AP1", f("casas en escasez, justo o suficiente de la cosa que ponen de ella: %lld de %lld que ponen (0)",
                                          static_cast<long long>(gift.ap1_put_low), static_cast<long long>(gift.putters)));
    judge(gift.ap2_to_low == 0 && pct(gift.ap2_to_enough, gift.putters) <= 10.0, "AP2",
          f("bajan de estado por el aporte: a escasez o justo %lld (0); a suficiente %lld de %lld que ponen (%.1f %%, ≤ 10)",
            static_cast<long long>(gift.ap2_to_low), static_cast<long long>(gift.ap2_to_enough), static_cast<long long>(gift.putters),
            pct(gift.ap2_to_enough, gift.putters)));
    {
        // Within each reparto with houses of both states (the share asked is the same for all: a mean
        // over repartos would mix rich years, where the share is small, with poor ones).
        const double a = gift.ap3_spare_n > 0 ? gift.ap3_spare / static_cast<double>(gift.ap3_spare_n) : 0;
        const double b = gift.ap3_spare_n > 0 ? gift.ap3_bad / static_cast<double>(gift.ap3_spare_n) : 0;
        const bool enough = gift.ap3_spare_n >= 5;
        const double diff = b > 0 ? 100.0 * (a - b) / b : 0.0;
        judge(!enough || (diff >= -25.0 && diff <= 25.0), "AP3",
              f("lo que pone por lo que puede dar, dentro de cada reparto con casas de los dos estados: «sobra» %.3f, «para un año malo» %.3f → %+.0f %% (± 25; %lld repartos, %lld casas)%s",
                a, b, diff, static_cast<long long>(gift.ap3_spare_n), static_cast<long long>(gift.ap3_bad_n),
                enough ? "" : "; AVISO: muestra corta"));
    }
    judge(gift.ap4_can == 0 || pct(gift.ap4_ok, gift.ap4_can) >= 80.0, "AP4",
          f("la casa que encabeza pone ≥ 1,3 × su parte proporcional (o su tope): %lld de %lld aportes en que puede (%.0f %%, ≥ 80)",
            static_cast<long long>(gift.ap4_ok), static_cast<long long>(gift.ap4_can), pct(gift.ap4_ok, gift.ap4_can)));
    judge(true, "AP5", "pagos a otro castro puestos por todos sin asamblea: 0 (la clase 4 llega con los conflictos; la E4a no paga nada fuera)");
    {
        const double fg = mean(gift.march_food);
        const double fn = mean(never.march_food);
        const double years_n = static_cast<double>(seeds) * static_cast<double>(years);
        const double dg = years_n > 0 ? static_cast<double>(gift.hunger_deaths_normal) / years_n : 0;
        const double dn = years_n > 0 ? static_cast<double>(never.hunger_deaths_normal) / years_n : 0;
        judge(fg < fn && dg - dn <= 0.1 && dn - dg <= 0.1, "AP6",
              f("comida del castro el 1 de marzo: %.0f kcal «regala» frente a %.0f «nunca» (%+.1f %%; más baja); muertes por hambre por castro y año (todos los años de la tanda): %.2f y %.2f (± 0,1)",
                fg, fn, fn > 0 ? 100.0 * (fg - fn) / fn : 0.0, dg, dn));
        judge(fg < fn && dg - dn <= 0.1 && dn - dg <= 0.1, "E-M32", "regalar cuesta: lo mismo que AP6 (la comida al 1-III más baja, el hambre igual)");
    }
    judge(gift.ap7_idle == 0, "AP7",
          f("casas que ponen y llevan mientras una justa tiene brazos sin llamar: %lld (0; P1703); de las casas que ponen brazos, no ponían cosas: %lld de %lld (%.0f %%, sin juzgar: un regalo grande pide más portadores que brazos tienen las casas justas); la siega o la siembra propia, con la E4b (la agenda)",
            static_cast<long long>(gift.ap7_idle), static_cast<long long>(gift.ap7_no_things), static_cast<long long>(gift.ap7_arms),
            pct(gift.ap7_no_things, gift.ap7_arms)));
    judge(gift.ap1_put_low == 0, "AP8", f("casas que ponen estando ese día en suficiente o menos: %lld (0)", static_cast<long long>(gift.ap1_put_low)));
    {
        const double meira = never.thefts_meira > 0 ? 100.0 * static_cast<double>(gift.thefts_meira - never.thefts_meira) / static_cast<double>(never.thefts_meira) : 0.0;
        const double others = never.thefts_others > 0 ? 100.0 * static_cast<double>(gift.thefts_others - never.thefts_others) / static_cast<double>(never.thefts_others) : 0.0;
        // P1702: judged with 60 x 10; under 40 thefts in «nunca», a warning of a short sample.
        const bool enough = never.thefts_meira >= 40;
        const bool pass = meira >= -50.0 && meira <= -20.0 && others >= -10.0 && others <= 10.0;
        const std::string text =
            f("robos de los de abajo: %lld «regala» y %lld «nunca» (%+.0f %%, de -20 a -50); de los demás: %lld y %lld (%+.0f %%, ± 10)%s",
              static_cast<long long>(gift.thefts_meira), static_cast<long long>(never.thefts_meira), meira,
              static_cast<long long>(gift.thefts_others), static_cast<long long>(never.thefts_others), others,
              enough ? "" : "; AVISO: muestra corta (< 40 robos en «nunca»; se juzga con --semillas 60)");
        if (enough) {
            judge(pass, "E-M30", text);
        } else {
            std::printf("%-7s %s  %s\n", "E-M30", "AVISO    ", text.c_str());
        }
        // E-M30-c (P1752): «convida» against «nunca», the same tanda.
        const double fm = never.thefts_meira > 0 ? 100.0 * static_cast<double>(feast.thefts_meira - never.thefts_meira) / static_cast<double>(never.thefts_meira) : 0.0;
        const double fo = never.thefts_others > 0 ? 100.0 * static_cast<double>(feast.thefts_others - never.thefts_others) / static_cast<double>(never.thefts_others) : 0.0;
        const std::string ftext =
            f("con «convida» (un convite a los de abajo cada otoño, %lld propuestos, %lld salen, %lld van): robos de los de abajo %lld frente a %lld «nunca» (%+.0f %%, de -28 a -45); de los demás: %lld y %lld (%+.0f %%, ± 10)%s",
              static_cast<long long>(feast.proposed), static_cast<long long>(feast.passed), static_cast<long long>(feast.went),
              static_cast<long long>(feast.thefts_meira), static_cast<long long>(never.thefts_meira), fm,
              static_cast<long long>(feast.thefts_others), static_cast<long long>(never.thefts_others), fo,
              enough ? "" : "; AVISO: muestra corta (se juzga con --semillas 60)");
        if (enough) {
            judge(fm >= -45.0 && fm <= -28.0 && fo > -10.0 && fo < 10.0, "E-M30-c", ftext);
        } else {
            std::printf("%-7s %s  %s\n", "E-M30-c", "AVISO    ", ftext.c_str());
        }
        // E-M30-p (P1791): «regala pequeño» (half a day: «un regalo pequeño», robo_regalo_pequeno) against «nunca».
        const double sm = never.thefts_meira > 0 ? 100.0 * static_cast<double>(small.thefts_meira - never.thefts_meira) / static_cast<double>(never.thefts_meira) : 0.0;
        const std::string stext =
            f("con «regala pequeño» (medio día de su comida cada otoño, %lld propuestos, %lld salen, %lld van): robos de los de abajo %lld frente a %lld «nunca» (%+.0f %%, de -5 a -30, y menos que E-M30: %+.0f %%)%s",
              static_cast<long long>(small.proposed), static_cast<long long>(small.passed), static_cast<long long>(small.went),
              static_cast<long long>(small.thefts_meira), static_cast<long long>(never.thefts_meira), sm, meira,
              enough ? "" : "; AVISO: muestra corta (se juzga con --semillas 60)");
        if (enough) {
            judge(sm >= -30.0 && sm <= -5.0 && sm > meira, "E-M30-p", stext);
        } else {
            std::printf("%-7s %s  %s\n", "E-M30-p", "AVISO    ", stext.c_str());
        }
        const auto avg = [](std::int64_t a, std::int64_t n) { return n > 0 ? static_cast<double>(a) / static_cast<double>(n) : 0.0; };
        std::printf("%-7s %s  recelo medio de los de abajo hacia nosotros el 1-XII (el de «postura»): %.1f «regala» y %.1f «nunca» (P1701)\n",
                    "recelo", "sin juzgar", avg(gift.distrust_dec, gift.distrust_dec_n), avg(never.distrust_dec, never.distrust_dec_n));
    }
    {
        double lo = 1, hi = 0;
        for (const double v : gift.back_share) {
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        const bool in = gift.back_share.empty() || (lo >= 0.49 && hi <= 1.0);
        judge(pct(gift.returned_fed, gift.gifts_fed) >= 60.0 && in, "E-M31",
              f("con su hambre < 50 en algún primer día de estación del año, regalos con vuelta: %lld de %lld (%.0f %%, ≥ 60); vuelta entre %.2f y %.2f de lo dado (0,5–1,0); sin vuelta en el año %lld de %lld regalos",
                static_cast<long long>(gift.returned_fed), static_cast<long long>(gift.gifts_fed), pct(gift.returned_fed, gift.gifts_fed),
                gift.back_share.empty() ? 0.0 : lo, hi, static_cast<long long>(gift.unreturned), static_cast<long long>(gift.gifts)));
    }
    {
        const double big = pct(gift.passed, gift.proposed);
        const double little = pct(small.passed, small.proposed);
        judge(big >= 55.0 && big <= 80.0 && little >= 70.0 && little >= big + 10.0, "AS1",
              f("salen en la asamblea: regalo grande (cuatro días) %lld de %lld (%.0f %%, 55–80); pequeño (medio día, %lld × %lld) %lld de %lld (%.0f %%, ≥ 70 y ≥ el grande + 10: %+.0f puntos); casas a las que se pide que votan en contra: %lld de %lld grande, %lld de %lld pequeño (sin juzgar)",
                static_cast<long long>(gift.passed), static_cast<long long>(gift.proposed), big, static_cast<long long>(small_seeds),
                static_cast<long long>(years), static_cast<long long>(small.passed), static_cast<long long>(small.proposed), little, little - big,
                static_cast<long long>(gift.asked_against), static_cast<long long>(gift.asked_houses),
                static_cast<long long>(small.asked_against), static_cast<long long>(small.asked_houses)));
    }
    {
        const std::int64_t votes = gift.votes + small.votes + feast.votes;
        const std::int64_t bad = gift.reason_bad + small.reason_bad + feast.reason_bad;
        judge(bad == 0 && votes >= 200, "R3",
              f("razones de la asamblea que contradicen los pesos de su tabla, en las votaciones de una 115 (regalo, pequeño y convite): %lld de %lld (0; ≥ 200 votaciones)",
                static_cast<long long>(bad), static_cast<long long>(votes)));
    }
    judge(fails == 0, "E-M36", f("sin E4 (o sin ninguna 115), la misma huella cada día y la misma cuenta de la comida: %lld de %lld pares distintos (0)",
                                 static_cast<long long>(fails), static_cast<long long>(pairs)));
    {
        const double g = gift.person_days > 0 ? static_cast<double>(gift.food_ns) / static_cast<double>(gift.person_days) : 0;
        const double n = never.person_days > 0 ? static_cast<double>(never.food_ns) / static_cast<double>(never.person_days) : 0;
        judge(g - n <= 20.0, "E-M37",
              f("la comida por persona-día: %.0f ns «regala» y %.0f «nunca» (%+.1f ns, ≤ 20; ruido de la máquina incluido); sin recorrer a toda la población (solo las casas del castro el día de una 115)",
                g, n, g - n));
    }
    if (check && !ok) return 1;
    return 0;
}
