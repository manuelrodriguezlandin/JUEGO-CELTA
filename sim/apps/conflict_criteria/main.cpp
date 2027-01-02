// Criteria of the conflicts and the war of C1 + G1 (ADR 0063; conflictos.md
// §12, guerra.md §11). Stage 2: the neighbours' cattle thefts; stage 3a: the
// claim (the conflicts of the thefts, on unless --sin-conflictos).
//
//   galsim_conflict_criteria [--semillas N] [--anios Y] [--comprobar] [--detalle SEMILLA] [--sin-conflictos] [--datos DIR]
//   galsim_conflict_criteria --w15 [--semillas N] [--anios Y] [--comprobar] [--su-castro]   W15 only: the text of El común (4b)
//   galsim_conflict_criteria --papeles|--perseguir [--semillas N] [--anios Y] [--comprobar]
//     PL1 (given roles) and, with --perseguir (P1095, P1181), the thefts
//     nobody heard chased «siempre ya» and «siempre juntar» from the same
//     seeds: PR1 «ya» catches >= 1.5 x «juntar»; PR2 «juntar» gets the
//     cattle back without a clash >= 1.5 x «ya» (of the caught); PR2b
//     (P1185) the caught come back without a clash and without the cattle
//     >= 1.5 x more with «ya» than with «juntar»; wounds, clashes and heads
//     back per chased theft shown.
//
// Every seed is played twice from the same founding with the neighbours on:
// «Tranquilos» all the game and «Atentos» all the game (test hook until order
// 800, P664).
//  - W1 / CF17: theft attempts on our castro a year, by the thief's class:
//    kin (Alto do Castro) < 0.05; each near castro 0.08-0.2 and the four
//    together <= 0.4 (P681), and a near one with hunger >= 60 robs at least
//    x1.5 what it robs without; «los de fuera» (Castrovite and the four groups
//    together) 0.2-0.5. Measured with «Tranquilos».
//  - W13: successful thefts (not heard) with «Atentos» x0.7 or less against
//    «Tranquilos»; W2 (P663, G1): less than half.
//  - W4: violent deaths over all deaths (stage 4 brings the clash; today 0).
//  - Matiz 1a (0058): thefts between neighbours a year, the news.
//  - Stage 3a (ADR 0063 §11.5), measured with «Tranquilos»: CF3 the outcomes
//    of every B and C conflict at ±5 points of §5.2 with P709 (the thefts
//    with the thief known and without the beast seen, P1454: those RI10
//    judges, shown apart); CF5 every
//    conflict traced to its origin (62, or the 54 of a fight); CF8 revenge
//    chains of more than 3 links < 5 %; CF12 open conflicts with our castro
//    at once (mean <= 2, max <= 5, none above conflictos_abiertos_max with a
//    neighbour); CF24 heads back to their house (cattle x3): B 45-65 %, C
//    35-55 %, never more than stolen; CF23 (P751) games ending with a pair
//    of neighbours still in a break (its account open, P714) <= 33 % at 10
//    years (P1455) and <= 35 % at 50 (the games with a grave break, forgotten in 20-30
//    years, shown without a limit).
//  - Stage 3b (ADR 0063 §12.6), the causes inside, with the zones the help
//    suggests marked in our castro: CF1 conflicts a year (A also without
//    neighbours, B with the thefts, C), CF2 the share of the causes, CF3 A
//    the outcomes of A, CF4 A without a fight >= 90 %, CF5 with the origin
//    67 too, CF7 houses that leave (--largas N --anios-largas 50: <= 2 a
//    century), CF12 with A, B and C together and never two between the same
//    houses for one cause, CF19 the neighbours' mediations, CF25 the why
//    (cattle per herder-day under 12 vs adult >= x2; cattle and wood in
//    years with hunger vs without >= x1.5) and CF26 the houses set aside
//    (all back on their day; none more than once in 10 years).
//  - Stage 4a (ADR 0063 §16.6), measured with «Tranquilos» (the castro puts
//    «Atentos» on its own after a theft): W3 thefts without any death (the
//    chase, the clash and its conflicts) >= 85 %; W4 / CF6 violent deaths
//    <= 5 % of all, 0.2-0.8 per mille a year on average and at most 2 games
//    of 100 with 5 or more violent deaths (P919; the worst game shown in per
//    mille and in number; run with --anios 50); CF21 violent deaths of the
//    fights inside 0.2-1 a century in a castro of 50; W10 clashes where a side
//    gives way before half of it is wounded >= 75 % (P917, P1182) and W10b
//    the same with the side that gives way of 3 or more >= 90 %; W14 an immediate chase with the warning
//    against a near castro catches them 40-70 %; CF27 chased >= 70 % of the
//    thefts, caught 33-60 % of the chased (P1327), a clash in 30-65 % of the caught
//    (P918), 0.7-3 wounded a clash (P1327); RP1b they give way 35-60 % at the enclosure (P1435); CF24-4 back to their house B >= 60 %, C >= 45 %; CF3 B
//    and C without «recuperado» (counted apart); AT1 days «Atentos» a year
//    20-70, slots «En peligro» <= 3 a year, milk lost <= 1.5 %; AT2 an
//    automated player keeps «Atentos» all the game (order 800): -1 a house and
//    week from day 31 without a motive, back to 0 with each motive, and
//    «Atentos sola» never costs.
//  - Stage 4b (ADR 0063 §16.6): W12 a woman or someone of 14-15 goes with a
//    party without a player (event 66): at most 1 every 10 years, and some
//    in the run; W16 the living with a lasting sequel (not the scar), sampled
//    each year and scaled to a castro of 50: mean 0.5-1.5, no game above 5
//    at once (judged with --anios 50).
//  P1459: a share of fewer than 300 cases (W10, W10b, W14, RI1-RI3, RI5, RI8, RI10, RP1b; P1471)
//  is judged with its 95 % Wilson interval: inside, it meets; outside but
//  touching, «AVISO»; all outside, it fails. CF21 is judged only at 50 years.
//  With --anios above 10 (P920), CF2, CF25, CF27, W10 and W10b are shown without a
//  verdict (calibrated for the first decade) and CF23 is judged with <= 35 %;
//  so are CF12 and CF24-4 (P1083), with «AVISO» if B < 55 % or a maximum of
//  CF12 above 6 (their invariants are still judged).
//  - QA 1 of 3b (ADR 0063 §18.3; P800-P805), with and without the neighbours
//    (and the long games): QC1 no house leaves in the castro's first year or
//    without the ladder (ConflictSystem::ladder_of, P934-P936); QC2 (--largas
//    40 --anios-largas 50) CF7 with the ladder 0.3-2 a century, QC2b no
//    leaving within se_va_escalera_dias_min of the last step (the median and
//    break / two steps shown), QC2c ladders opened and closed by a peace a
//    century (shown), QC2d CF3 A of the long games in tolerance. With the
//    leaving announced (§18.9, P942-P946, event 69): QC1 also no leaving by
//    the warning without its warning the season before or with the ladder
//    closed, QC2 both ways, QC2b by the warning at least se_va_escalera_dias_min
//    + the shortest season, QC2c the warnings and how they end (shown), QC2e
//    warnings 0.6-4 a century; QC3 no two fights of a pair within
//    pelea_par_dias and fights 2-8 % of the A closed; QC4 no man offends at two
//    feasts within injuria_persona_dias, and no feast insult between houses
//    with something open or a fight within pelea_par_dias; QC5 cattle
//    grievances against a house within 30 days of another <= 10 %; QC6 no
//    work complaint when the founding season ends.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/prestige.hpp"
#include "galsim/food.hpp"
#include "galsim/agenda.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

using namespace galsim;

namespace {

// P1459 (ADR 0063 §21.8.6): a share of fewer than kSmallSample cases is judged
// with the 95 % Wilson interval: inside the target, it meets; outside but with
// the interval touching it, «AVISO»; the whole interval outside, it fails.
// One definition for every such criterion of this tool.
constexpr std::int64_t kSmallSample = 300;
struct WilsonShare {
    double pct = 0;  // the figure
    double lo = 0;   // the 95 % Wilson interval, in %
    double hi = 0;
};
WilsonShare wilson(std::int64_t hits, std::int64_t n) {
    if (n <= 0) return {};
    const double z = 1.96;
    const double nn = static_cast<double>(n);
    const double p = static_cast<double>(hits) / nn;
    const double mid = (p + z * z / (2 * nn)) / (1 + z * z / nn);
    const double half = z * std::sqrt(p * (1 - p) / nn + z * z / (4 * nn * nn)) / (1 + z * z / nn);
    return {100 * p, 100 * (mid - half), 100 * (mid + half)};
}
enum class Judged { kMeets, kWarning, kFails };
// The share hits/n against [lo, hi] (in %); with n >= kSmallSample, the figure alone.
Judged judge_share(std::int64_t hits, std::int64_t n, double lo, double hi) {
    if (n <= 0) return Judged::kFails;
    const WilsonShare s = wilson(hits, n);
    if (s.pct >= lo && s.pct <= hi) return Judged::kMeets;
    if (n >= kSmallSample) return Judged::kFails;
    return s.hi >= lo && s.lo <= hi ? Judged::kWarning : Judged::kFails;
}

struct Count {
    // QA 1 of the 4b in the text (ADR 0063 §20.8): VG1, the night watch to a
    // mother (late pregnancy, postpartum, a baby at the breast); PL1c, the
    // leader by default of plan() and of the party the same night.
    std::int64_t watch_nights = 0;
    std::int64_t watch_mothers = 0;
    std::int64_t lead_compared = 0;
    std::int64_t lead_same = 0;
    std::int64_t lead_tie = 0;      // a different one of the same hunting (the house robbed first, allowed)
    std::int64_t lead_wrong = 0;
    std::array<std::int64_t, neighbour_code::kCount> attempts{};
    std::int64_t success = 0;   // not heard, something taken
    std::int64_t heard = 0;
    std::int64_t heads = 0;
    std::int64_t news = 0;      // between neighbours
    std::int64_t deaths = 0;
    std::int64_t violent = 0;
    std::int64_t years = 0;
    std::int64_t games = 0;
    std::array<std::int64_t, 6> herd{};  // whole cattle and sheep-goat heads of the castro every 10 years
    std::array<std::int64_t, 6> herd_n{};
    // CF17 (P681): the near ones' attempts and neighbour-days with hunger >= 60 and without.
    std::int64_t hungry_attempts = 0;
    std::int64_t hungry_days = 0;
    std::int64_t fed_attempts = 0;
    std::int64_t fed_days = 0;
    // Stage 3a.
    std::array<std::array<std::int64_t, conflict_code::kOutcomes>, conflict_scale::kCount> outcomes{};
    std::int64_t conflicts = 0;
    std::int64_t traced = 0;
    std::int64_t roots = 0;
    std::int64_t long_chains = 0;
    std::int64_t open_days = 0;     // sum over days of the open conflicts with us
    std::int64_t days = 0;
    std::int64_t open_max = 0;
    std::int64_t over_cap = 0;      // days with more than the cap with one neighbour
    std::array<std::int64_t, conflict_scale::kCount> stolen{};    // cattle x3
    std::array<std::int64_t, conflict_scale::kCount> returned{};
    // P1428: CF3 and CF24-4 over every claim, the known and the never known (shown).
    std::array<std::array<std::int64_t, conflict_code::kOutcomes>, conflict_scale::kCount> outcomes_all{};
    // P1454: the claims with the beast seen (RI10 judges them), apart from CF3.
    std::array<std::array<std::int64_t, conflict_code::kOutcomes>, conflict_scale::kCount> outcomes_seen{};
    std::array<std::int64_t, conflict_scale::kCount> ceded_cf3{};  // P1465: closed by ceding (kEndCeded), in CF3 as agreement
    std::array<std::int64_t, conflict_scale::kCount> stolen_all{};
    std::array<std::int64_t, conflict_scale::kCount> returned_all{};
    std::int64_t returned_too_much = 0;
    std::int64_t grave_break_games = 0;
    std::int64_t open_break_games = 0;
    std::int64_t mediations = 0;
    std::int64_t revenges = 0;
    std::int64_t revenge_paid = 0;
    std::int64_t unpaid = 0;
    // Stage 3b.
    std::array<std::int64_t, conflict_scale::kCount> opened{};          // all conflicts, by scale
    std::array<std::int64_t, conflict_code::kCauses> a_cause{};          // A not born of a fight
    std::int64_t work_occasions = 0;  // P1266: ConflictSystem::work_stats
    std::int64_t work_drawn = 0;
    std::int64_t work_opened = 0;
    std::int64_t build_occasions = 0;
    std::int64_t work_debt = 0;       // cause 2 from an overdue debt
    std::array<std::int64_t, conflict_code::kCauses> b_cause{};          // B not born of a fight
    std::array<std::int64_t, conflict_code::kOutcomes> a_out{};
    std::int64_t a_closed = 0;
    std::int64_t leaves = 0;
    std::int64_t leaves_led = 0;
    std::int64_t mediation_games = 0;
    std::int64_t all_open_days = 0;
    std::int64_t all_open_max = 0;
    std::int64_t dup_days = 0;  // days with two open between the same houses for one cause
    std::int64_t herder_child_days = 0;
    std::int64_t herder_adult_days = 0;
    std::int64_t stray_child = 0;
    std::int64_t stray_adult = 0;
    std::int64_t hungry_years = 0;
    std::int64_t fed_years = 0;
    std::int64_t sw_hungry = 0;  // A cattle and wood opened in a year with hunger
    std::int64_t sw_fed = 0;
    std::int64_t aside_started = 0;
    std::int64_t aside_back = 0;     // ended on their day
    std::int64_t aside_due = 0;      // should have ended by the end
    std::int64_t aside_repeat = 0;   // a house set aside again within 10 years
    std::int64_t house_years = 0;
    std::int64_t grievances = 0;
    std::int64_t complained = 0;
    // Stage 4a.
    std::int64_t recovered = 0;               // B and C closed with «recuperado» (apart from CF3)
    std::int64_t thefts = 0;                  // against us with heads
    std::int64_t thefts_no_death = 0;         // W3 (of the theft conflicts)
    std::int64_t theft_conflicts = 0;
    std::int64_t chased = 0;                  // a party went out (CF27)
    std::int64_t caught = 0;
    std::int64_t claims_unknown = 0;          // 0085: claims never known (apart from CF3 and CF24-4)
    std::int64_t stolen_unknown = 0;
    std::int64_t returned_unknown = 0;
    std::int64_t ri_cases = 0;                // 0085 (§17.9): the thefts with a case
    std::int64_t ri_dawn_known = 0;           // RI1 at dawn
    std::int64_t ri_dawn_suspected = 0;
    std::int64_t ri_first_known = 0;          // RI1 by the end of the first day (the party too)
    std::int64_t ri_known_ever = 0;
    std::int64_t ri2_unknown = 0;             // RI2: not known the first day, 90 days behind
    std::int64_t ri2_proof = 0;
    std::int64_t ri_accused = 0;              // RI3
    std::int64_t ri_false = 0;
    std::int64_t ri3_known_clue = 0;          // P1472: cases known without a player by a clue, no proof (shown)
    std::int64_t ri3_known_wrong = 0;         // P1472: of them, with the wrong thief (must be 0)
    std::int64_t ri5_rain = 0;                // RI5
    std::int64_t ri5_lost = 0;
    std::int64_t ri6_cases_cut = 0;           // RI6 (in the core: the clues that cut)
    std::int64_t ri6_over = 0;
    std::int64_t rp1_heard = 0;               // RP1 (P1411): thefts heard with heads
    std::int64_t rp1_pen = 0;                 // cut at the enclosure
    std::int64_t rp1_fled = 0;
    std::int64_t rp1_part = 0;
    std::int64_t rp1_fight = 0;
    std::int64_t rp1_fight_won = 0;
    std::int64_t rp1_whole_night = 0;         // nothing left the enclosure
    std::int64_t rp1_whole = 0;               // all home in the end (the chase too)
    std::int64_t rp1_wounded = 0;             // ours, in the fights at the enclosure
    std::int64_t rp1_defenders = 0;
    std::int64_t ri8_clues = 0;               // RI8 (P1432): the clues of the speech at night
    std::int64_t ri8_right = 0;
    std::int64_t ri10_seen = 0;               // RI10 (P1444): claims with the beast seen, closed
    std::int64_t ri10_back = 0;               // ... with something back
    std::int64_t ri11_outside = 0;            // RI11 (P1442): thefts against us by a group of outsiders
    std::int64_t dropped = 0;                 // 0085 (P1410): the caught drop the cattle and run
    std::int64_t recognised = 0;              // they know each other: they talk
    // CF27b (P1462, shown): by class of neighbour (0 kin, 1 district, 2 outsiders): drop, stand, recognise.
    std::array<std::array<std::int64_t, 3>, 3> cf27b{};
    std::int64_t clashes = 0;
    std::int64_t clash_wounded = 0;           // both sides
    std::int64_t yield_early = 0;             // W10
    std::int64_t clashes3 = 0;                // W10 with the side that gives way of 3 or more (shown)
    std::int64_t yield_early3 = 0;
    std::int64_t games_5 = 0;                 // W4 / CF6: games with 5 or more violent deaths (P919)
    std::int64_t worst_deaths = 0;
    std::int64_t w14_tries = 0;
    std::int64_t w14_caught = 0;
    std::array<std::int64_t, 8> mix_chased{};  // CF27 by heard x mode (shown)
    std::array<std::int64_t, 8> mix_caught{};
    std::int64_t person_years = 0;            // of the castro, sampled each year
    std::int64_t inside_violent = 0;          // CF21: deaths of the fights of A
    double worst_rate = 0.0;                  // per mille a year, the worst game
    std::int64_t alert_days = 0;              // AT1
    std::int64_t danger_slots = 0;
    std::int64_t milk_days = 0;
    double milk_lost_days = 0.0;              // milk days x (1 - pasto)
    std::int64_t auto_cost_days = 0;          // AT2: «Atentos sola» with a trust cost (never)
    // Where the violent deaths come from (shown): a clash with a party, a
    // fight of M3 with a neighbour, a fight inside, the background.
    std::int64_t dead_clash = 0;
    std::int64_t dead_fight = 0;
    std::int64_t dead_background = 0;
    std::int64_t untraced = 0;                // CF5: shown with --detalle
    // QA 1 of 3b (ADR 0063 §18.3).
    std::int64_t qc1_first_year = 0;          // houses gone in the castro's first se_va_desde_dias
    std::int64_t qc1_no_ladder = 0;           // gone without the ladder (P934-P936)
    std::int64_t qc3_pair_fights = 0;         // two fights of a pair within pelea_par_dias
    std::int64_t qc4_offender = 0;            // a man offending at two feasts within injuria_persona_dias
    std::int64_t qc4_open_pair = 0;           // a feast insult between houses with something open, or a fight
    std::int64_t qc4_feasts = 0;
    std::int64_t qc5_cattle = 0;              // «lo que ha pasado» of cattle
    std::int64_t qc5_close = 0;               // of them, within ganado_ajeno_rearme_dias of another against the house
    std::int64_t qc6_found_work = 0;          // work complaints at the end of the castro's first season
    std::int64_t quelled = 0;                 // faded away by the fight cap (shown)
    std::int64_t m3_closed = 0;               // A closed in M3 (apartar, pelea, ruptura, se va; shown for QC2)
    std::int64_t m3_ladder = 0;               // of them, with the ladder open (QC2c)
    std::vector<std::int64_t> qc2b_gaps;      // days from the last step of the ladder to the leaving
    std::int64_t qc2b_break = 0;              // leavings after a break, after two steps
    std::int64_t qc2b_steps = 0;
    std::int64_t qc2c_opened = 0;             // ladders opened (as `gente` shows them) and closed by a peace
    std::int64_t qc2c_peace = 0;
    std::int32_t ladder_min_days = 0;         // se_va_escalera_dias_min, from the data
    // The leaving announced (ADR 0063 §18.9): event 69.
    std::int64_t leaves_warn = 0;             // houses gone by the warning's way (QC2 with the M3 ones)
    std::int64_t warn_given = 0;              // QC2e
    std::int64_t warn_dropped = 0;            // QC2c: ended without leaving
    std::int64_t warn_peace = 0;              // cut by a peace
    std::int64_t warn_gone = 0;               // one of the houses no longer there
    std::int64_t qc1_warn_bad = 0;            // QC1: gone by the warning without its warning or with the ladder closed
    std::int64_t qc1_warn_unripe = 0;         // QC1: a warning without the ripe ladder or in the first year
    std::vector<std::int64_t> qc2b_warn_gaps; // days from the last step of the ladder to the leaving (the warning's way)
    // Stage 4b (ADR 0063 §16.6): W12 asking to go, W16 the living with a sequel.
    std::int64_t asks = 0;                    // events 66
    std::int64_t asks_yes = 0;                // a woman or someone of 14-15 went with the party
    std::int64_t sequel_samples = 0;          // castro-years sampled (each year)
    std::int64_t sequel_living = 0;           // sum of the living with a lasting sequel (not the scar)
    std::int64_t sequel_people = 0;           // sum of the living of the castro, same samples
    std::int64_t sequel_worst = 0;            // the most at once in a game
    std::int64_t sequels_new = 0;             // wounds healed with a lasting sequel (event 57, phase 3)
    std::int64_t cured = 0;                   // wounds healed (phases 2 and 3)
};

std::uint64_t g_seed = 0;  // the game being counted (the diagnostics of stderr)

std::int64_t total_heads(const std::array<std::int32_t, food_code::kSpecies>& h) {
    std::int64_t n = 0;
    for (const std::int32_t v : h) n += v;
    return n;
}

// Stage 4a: the chase, the clash and the deaths, read from the log.
std::int64_t count_defence(const World& world, const ConflictSystem& cs, const NeighbourData& nd, SettlementId castro,
                           std::int64_t start, Count& c) {
    const std::span<const Event> log = world.events().events();
    const std::span<const Person> all = world.people().all();
    const std::int64_t end = world.days_elapsed();
    // The root of each conflict, and the roots with a death.
    std::vector<std::uint8_t> dead_root(cs.conflicts().size() + 1, 0);
    const auto root_of = [&](std::uint32_t id) -> std::uint32_t {
        const Conflict* k = cs.get(id);
        return k == nullptr ? 0 : k->root != 0 ? k->root : k->id;
    };
    std::int64_t violent = 0;
    std::vector<std::pair<PersonId, bool>> mortal;  // who, of a clash
    for (const Event& e : world.events().between(start + 1, end)) {
        if (e.kind == event_kind::kWound && e.subject != 0 && chase_code::wound_phase_of(e.value) == chase_code::kPhaseMortal) {
            bool clash = false;
            for (const Event& o : world.events().between(e.day, e.day)) clash = clash || o.kind == event_kind::kClash;
            mortal.emplace_back(e.subject, clash);
        }
    }
    // P1411: the clash of a fight at the enclosure (the 64 right after its
    // 126) is counted in RP1, not in CF27 nor W10.
    std::int64_t pen_day = -1;
    std::int64_t pen_object = -1;
    std::vector<std::pair<std::size_t, bool>> pens;  // the 126 (index in the log) and nothing left the enclosure
    for (const Event& e : world.events().between(start + 1, end)) {
        if (e.kind == event_kind::kCattleTheft && e.subject != 0 && TheftValue::unpack(e.value).heard &&
            TheftValue::unpack(e.value).heads() > 0) {
            ++c.rp1_heard;
        }
        if (e.kind == event_kind::kPenTheft) {
            ++c.rp1_pen;
            c.rp1_defenders += chase_code::pen_defenders_of(e.value);
            const std::uint8_t o = chase_code::pen_outcome_of(e.value);
            c.rp1_fled += o == chase_code::kPenFled ? 1 : 0;
            c.rp1_part += o == chase_code::kPenPart ? 1 : 0;
            pens.emplace_back(static_cast<std::size_t>(&e - log.data()), o == chase_code::kPenFled);
            if (o == chase_code::kPenFight) {
                ++c.rp1_fight;
                pen_day = e.day;
                pen_object = e.object;
            }
        }
        if (e.kind == event_kind::kClash && e.day == pen_day && e.object == pen_object) {
            pen_day = -1;
            c.rp1_wounded += chase_code::clash_ours_of(e.value);
            if (chase_code::clash_yielded_of(e.value) == chase_code::kTheirsYield) {
                ++c.rp1_fight_won;
                if (!pens.empty()) pens.back().second = true;
            }
            continue;
        }
        if (e.kind == event_kind::kWound && chase_code::wound_phase_of(e.value) == chase_code::kPhaseMortal) {
            const std::uint32_t r = root_of(chase_code::wound_conflict_of(e.value));
            if (r != 0 && r < dead_root.size()) dead_root[r] = 1;
            const Conflict* k = cs.get(chase_code::wound_conflict_of(e.value));
            if (e.subject != 0 && k != nullptr && k->inside()) ++c.inside_violent;
        }
        if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= all.size() && all[e.subject - 1].home == castro &&
            static_cast<std::uint32_t>(e.value) == death_cause::kViolence) {
            ++violent;
            const auto it = std::find_if(mortal.begin(), mortal.end(), [&](const auto& m) { return m.first == e.subject; });
            if (it == mortal.end()) {
                ++c.dead_background;
            } else {
                (it->second ? c.dead_clash : c.dead_fight) += 1;
            }
        }
        if (e.kind == event_kind::kCattleTheft && e.subject != 0 && TheftValue::unpack(e.value).heads() > 0) ++c.thefts;
        if (e.kind == event_kind::kChase && e.subject != kNobody) {
            ++c.chased;
            const bool caught = chase_code::chase_caught_of(e.value);
            c.caught += caught ? 1 : 0;
            {
                const std::size_t k = (chase_code::chase_heard_of(e.value) ? 4U : 0U) + std::min<std::size_t>(chase_code::chase_mode_of(e.value), 3U);
                ++c.mix_chased[k];
                c.mix_caught[k] += caught ? 1 : 0;
            }
            if (chase_code::chase_heard_of(e.value) && chase_code::chase_mode_of(e.value) == chase_code::kNow &&
                e.object >= neighbour_code::kMeira && e.object <= neighbour_code::kCastroloureiro) {
                ++c.w14_tries;
                c.w14_caught += caught ? 1 : 0;
            }
        }
        if (e.kind == event_kind::kThievesChoice) {  // 0085 (P1410)
            const std::uint8_t ch = chase_code::choice_of(e.value);
            c.dropped += ch == chase_code::kTheyDrop ? 1 : 0;
            c.recognised += ch == chase_code::kTheyRecognise ? 1 : 0;
            if (e.object < nd.neighbours.size()) {
                const Neighbour& n = nd.neighbours[e.object];
                const std::size_t cls = n.kind == neighbour_code::kGroup ? 2U : n.kinship >= nd.params.kinship_high ? 0U : 1U;
                const std::size_t what = ch == chase_code::kTheyDrop ? 0U : ch == chase_code::kTheyRecognise ? 2U : 1U;
                ++c.cf27b[cls][what];
            }
        }
        if (e.kind == event_kind::kClash) {
            ++c.clashes;
            const std::int32_t ours = chase_code::clash_ours_of(e.value);
            const std::int32_t theirs = chase_code::clash_theirs_of(e.value);
            c.clash_wounded += ours + theirs;
            // The sizes: the party (the 63 of the same leader and day) and the thieves.
            std::int32_t n_ours = 0;
            std::int32_t n_theirs = 0;
            for (const Event& o : world.events().between(e.day, e.day)) {
                if (o.kind != event_kind::kChase || o.subject != e.subject) continue;
                n_ours = chase_code::chase_went_of(o.value);
                const Conflict* k = cs.get(static_cast<std::uint32_t>(static_cast<std::uint64_t>(o.value) >> 32));
                if (k != nullptr && k->origin >= 0 && static_cast<std::size_t>(k->origin) < log.size() &&
                    log[static_cast<std::size_t>(k->origin)].kind == event_kind::kCattleTheft) {
                    n_theirs = TheftValue::unpack(log[static_cast<std::size_t>(k->origin)].value).thieves;
                }
            }
            const std::uint8_t y = chase_code::clash_yielded_of(e.value);
            const std::int32_t hurt = y == chase_code::kOursYield ? ours : theirs;
            const std::int32_t size = y == chase_code::kOursYield ? n_ours : n_theirs;
            c.yield_early += size > 0 && 2 * hurt < size ? 1 : 0;
            if (size >= 3) {
                ++c.clashes3;
                c.yield_early3 += 2 * hurt < size ? 1 : 0;
            }
        }
    }
    for (const auto& [at, night] : pens) {
        // All home in the end: nothing left the enclosure, or the claim of
        // the theft (the 62 of that night) got every head back.
        c.rp1_whole_night += night ? 1 : 0;
        bool whole = night;
        const Event& p = log[at];
        for (std::size_t i = at; !whole && i-- > 0 && log[i].day == p.day;) {
            if (log[i].kind != event_kind::kCattleTheft || log[i].subject != p.subject || log[i].object != p.object) continue;
            for (const Conflict& k : cs.conflicts()) {
                if (k.cause == conflict_code::kCauseTheft && k.origin == static_cast<std::int64_t>(i)) {
                    whole = total_heads(k.chased) == total_heads(k.stolen());
                }
            }
            break;
        }
        c.rp1_whole += whole ? 1 : 0;
    }
    for (const Conflict& k : cs.conflicts()) {
        if (k.cause != conflict_code::kCauseTheft || k.house == kNobody || k.inside() || k.parent != 0) continue;
        if (k.opened <= start) continue;
        ++c.theft_conflicts;
        c.thefts_no_death += dead_root[k.id] == 0 ? 1 : 0;
        if (!k.open() && k.outcome == conflict_code::kRecovered) ++c.recovered;
    }
    // 0085 (P1413-P1417, §17.9): what the castro knew of each theft.
    const std::span<const TheftCase> cases = cs.theft_cases();
    struct Seen {
        bool dawn = false;
        std::uint8_t dawn_state = theft_code::kUnknown;
        std::uint8_t dawn_how = 0;
        std::int64_t known_day = -1;
        bool proof = false;
        bool seen = false;  // known by the beast seen (kHowProof)
        bool clue_known = false;  // P1472: already counted as known by a clue without proof
        std::int32_t cuts = 0;
    };
    std::vector<Seen> seen(cases.size() + 1);
    for (const Event& e : world.events().between(start + 1, end)) {
        if (e.kind == event_kind::kTheftKnowledge) {
            const std::uint32_t n = theft_code::number_of(e.value);
            if (n == 0 || n > cases.size()) continue;
            Seen& z = seen[n];
            if (!z.dawn) {
                z.dawn = true;
                z.dawn_state = theft_code::state_of(e.value);
                z.dawn_how = theft_code::how_of(e.value);
            }
            if (theft_code::state_of(e.value) == theft_code::kKnown && z.known_day < 0) {
                z.known_day = e.day;
                z.proof = theft_code::how_of(e.value) == theft_code::kHowProof || theft_code::how_of(e.value) == theft_code::kHowCaught;
            }
            if (theft_code::state_of(e.value) == theft_code::kKnown && theft_code::how_of(e.value) == theft_code::kHowProof) z.seen = true;
            // P1472 (§21.16.4): known by the trail or the clues, without proof
            // (not the beast seen, not caught), and whether the castro holds
            // the right neighbour (the object of the event 121).
            if (theft_code::state_of(e.value) == theft_code::kKnown && theft_code::how_of(e.value) != theft_code::kHowProof &&
                theft_code::how_of(e.value) != theft_code::kHowCaught && !z.clue_known && !cases[n - 1].ordered) {
                z.clue_known = true;
                ++c.ri3_known_clue;
                c.ri3_known_wrong += e.object != static_cast<std::uint32_t>(cases[n - 1].thief) ? 1 : 0;
            }
        }
        if (e.kind == event_kind::kTheftClue &&
            (theft_code::clue_of(e.value) == theft_code::kClueNight || theft_code::clue_of(e.value) == theft_code::kClueNightLocal)) {
            // RI8 (P1432): «no hablaban como los de aquí» (or its contrary) right about the thief.
            const std::uint32_t n = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
            if (n >= 1 && n <= cases.size()) {
                const bool outsiders = nd.neighbours[cases[n - 1].thief].kind == neighbour_code::kGroup;
                ++c.ri8_clues;
                c.ri8_right += (theft_code::clue_of(e.value) == theft_code::kClueNight) == outsiders ? 1 : 0;
            }
        }
        if (e.kind == event_kind::kTheftClue && theft_code::clue_cuts_of(e.value)) {
            const std::uint32_t n = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
            if (n >= 1 && n <= cases.size()) ++seen[n].cuts;
        }
        if (e.kind == event_kind::kAccusation) {
            ++c.ri_accused;
            c.ri_false += theft_code::act_of(e.value) == theft_code::kFalse ? 1 : 0;
        }
    }
    for (const TheftCase& k : cases) {
        if (k.day <= start) continue;
        const Seen& z = seen[k.number];
        ++c.ri_cases;
        c.ri_dawn_known += z.dawn && z.dawn_state == theft_code::kKnown ? 1 : 0;
        c.ri_dawn_suspected += z.dawn && z.dawn_state == theft_code::kSuspected ? 1 : 0;
        const bool first = z.known_day >= 0 && z.known_day <= k.day + 1;
        c.ri_first_known += first ? 1 : 0;
        if (!first && k.day + 90 <= end) {
            ++c.ri2_unknown;
            c.ri2_proof += z.known_day >= 0 && z.proof && z.known_day - k.day <= 90 ? 1 : 0;
        }
        if (k.night_rain) {
            ++c.ri5_rain;
            c.ri5_lost += z.dawn_how == theft_code::kHowRain ? 1 : 0;
        }
        c.ri6_cases_cut += z.cuts > 0 ? 1 : 0;
        c.ri6_over += z.cuts > 1 ? 1 : 0;
        c.ri_known_ever += z.known_day >= 0 ? 1 : 0;
        c.ri11_outside += nd.neighbours[k.thief].kind == neighbour_code::kGroup ? 1 : 0;
        if (z.seen && k.conflict != 0) {
            const Conflict* claim = cs.get(k.conflict);
            if (claim != nullptr && !claim->open()) {
                ++c.ri10_seen;
                const bool back = claim->returned[food_code::kCattle] + claim->returned[food_code::kSheep] + claim->returned[food_code::kGoat] +
                                      claim->returned[food_code::kPig] > 0 ||
                                  claim->outcome == conflict_code::kCompensation;
                c.ri10_back += back ? 1 : 0;
            }
        }
    }
    return violent;
}

void count_conflicts(const World& world, const ConflictSystem& cs, std::int32_t cap, std::int64_t start, Count& c,
                     std::size_t houses_at_end) {
    // 0085 (P1413, P1428): each theft claim with its case (by the theft's
    // event, or the claim it joined) and the day the thief came to be known.
    const std::span<const TheftCase> cases = cs.theft_cases();
    std::vector<std::int64_t> known_day(cases.size() + 1, -1);
    std::vector<std::int64_t> seen_day(cases.size() + 1, -1);  // P1454: the beast seen (the 121 by kHowProof)
    for (const Event& e : world.events().events()) {
        if (e.kind != event_kind::kTheftKnowledge || theft_code::state_of(e.value) != theft_code::kKnown) continue;
        const std::uint32_t n = theft_code::number_of(e.value);
        if (n >= 1 && n <= cases.size() && known_day[n] < 0) known_day[n] = e.day;
        if (n >= 1 && n <= cases.size() && seen_day[n] < 0 && theft_code::how_of(e.value) == theft_code::kHowProof) seen_day[n] = e.day;
    }
    // P1465: the cases closed by ceding (accused without proof, it was them).
    std::vector<std::uint8_t> ceded_case(cases.size() + 1, 0);
    for (const Event& e : world.events().events()) {
        if (e.kind != event_kind::kCaseClosed || theft_code::act_of(e.value) != theft_code::kEndCeded) continue;
        const std::uint32_t n = theft_code::number_of(e.value);
        if (n >= 1 && n <= cases.size()) ceded_case[n] = 1;
    }
    const auto case_of = [&](const Conflict& k) -> const TheftCase* {
        for (const TheftCase& t : cases) {
            if (t.origin == k.origin) return &t;
        }
        for (const TheftCase& t : cases) {
            if (t.conflict == k.id) return &t;
        }
        return nullptr;
    };
    // A claim closed (or still open) before its thief was known could not
    // start: apart from CF3. A claim reopened when the beast was seen (the
    // same theft's event) brings back heads, never more heads stolen.
    const auto unknown_at_close = [&](const Conflict& k) {
        const TheftCase* t = case_of(k);
        if (t == nullptr) return false;
        const std::int64_t kd = known_day[t->number];
        return kd < 0 || (!k.open() && k.closed < kd);
    };
    const auto never_known = [&](const Conflict& k) {
        const TheftCase* t = case_of(k);
        return t != nullptr && known_day[t->number] < 0;
    };
    const auto reopened = [&](const Conflict& k) {
        for (const Conflict& j : cs.conflicts()) {
            if (j.id >= k.id) break;
            if (j.cause == conflict_code::kCauseTheft && j.origin == k.origin) return true;
        }
        return false;
    };
    const std::span<const Event> log = world.events().events();
    const std::int64_t end = world.days_elapsed();
    // P1434 (0063 §21.3.1): RI7 and CF24-4 count what left the enclosure. What
    // stayed there that night (the 126 after the theft's 62; a fight they gave
    // up) never left, so it is neither stolen nor back (vacas x3).
    const auto pen_stayed = [&](const Conflict& k) -> std::int64_t {
        if (k.origin < 0 || static_cast<std::size_t>(k.origin) >= log.size()) return 0;
        const Event& theft = log[static_cast<std::size_t>(k.origin)];
        if (theft.kind != event_kind::kCattleTheft) return 0;
        const TheftValue tv = TheftValue::unpack(theft.value);
        for (std::size_t i = static_cast<std::size_t>(k.origin) + 1; i < log.size() && log[i].day == theft.day; ++i) {
            if (log[i].kind != event_kind::kPenTheft || log[i].subject != theft.subject || log[i].object != theft.object) continue;
            const std::uint8_t o = chase_code::pen_outcome_of(log[i].value);
            std::array<std::int32_t, food_code::kSpecies> carried{};
            if (o == chase_code::kPenFight) {
                bool kept = false;
                for (std::size_t j = i + 1; j < log.size() && log[j].day == theft.day; ++j) {
                    if (log[j].kind == event_kind::kClash && log[j].object == theft.object) {
                        kept = chase_code::clash_yielded_of(log[j].value) == chase_code::kTheirsYield;
                        break;
                    }
                }
                if (!kept) return 0;
            } else {
                for (std::size_t sp = 0; sp < carried.size(); ++sp) carried[sp] = chase_code::pen_carried_of(log[i].value, sp);
            }
            return 3 * std::max(0, tv.cattle - carried[food_code::kCattle]) + std::max(0, tv.sheep - carried[food_code::kSheep]) +
                   std::max(0, tv.goats - carried[food_code::kGoat]);
        }
        return 0;
    };
    std::vector<std::int64_t> open_at(static_cast<std::size_t>(end - start + 2), 0);
    std::vector<std::array<std::int16_t, neighbour_code::kCount>> per(static_cast<std::size_t>(end - start + 2));
    bool grave_break = false;
    c.work_occasions += cs.work_stats().occasions;
    c.work_drawn += cs.work_stats().drawn;
    c.work_opened += cs.work_stats().opened;
    c.build_occasions += cs.work_stats().build_occasions;
    for (const Conflict& k : cs.conflicts()) {
        ++c.conflicts;
        if (k.origin >= 0 && static_cast<std::size_t>(k.origin) < log.size()) {
            const Event& o = log[static_cast<std::size_t>(k.origin)];
            const bool fight = o.kind == event_kind::kConflictClosed && conflict_value::outcome_of(o.value) == conflict_code::kFight;
            const bool ok = (k.cause == conflict_code::kCauseTheft && o.kind == event_kind::kCattleTheft) ||
                            (k.cause == conflict_code::kCauseRevenge && fight) ||
                            // 4a: their wounded in a clash (64) and a life (a violent death, P771).
                            (k.cause == conflict_code::kCauseRevenge && !k.life && o.kind == event_kind::kClash) ||
                            // a life: our dead (kDeath), or theirs (the clash, or the wound of a fight)
                            (k.life && (o.kind == event_kind::kDeath || o.kind == event_kind::kClash ||
                                        o.kind == event_kind::kWound)) ||
                            (k.cause != conflict_code::kCauseTheft && k.cause != conflict_code::kCauseRevenge &&
                             (o.kind == event_kind::kGrievance || (fight && k.cause == conflict_code::kCauseInsults))) ||
                            // 0085, P1446: the insult of an accusation (in false, or denied).
                            (k.cause == conflict_code::kCauseInsults && o.kind == event_kind::kAccusation);
            c.traced += ok ? 1 : 0;
            if (!ok && c.untraced++ < 5) {
                std::fprintf(stderr, "  CF5: conflicto %u causa %d escala %d vida %d origen suceso %u valor %lld\n", k.id, k.cause,
                             k.scale, k.life ? 1 : 0, o.kind, static_cast<long long>(o.value));
            }
        }
        if (k.parent == 0) {
            ++c.roots;
            std::uint8_t longest = k.chain;
            for (const Conflict& d : cs.conflicts()) {
                if (d.root == k.id) longest = std::max(longest, d.chain);
            }
            c.long_chains += longest > 3 ? 1 : 0;
        }
        if (k.mediator != conflict_value::kNoNeighbour) ++c.mediations;
        if (k.cause == conflict_code::kCauseRevenge && k.house != kNobody) {
            ++c.revenges;
            if (!k.open() && k.outcome == conflict_code::kCompensation) ++c.revenge_paid;
            c.unpaid += k.missing;
        }
        // 3b: ours (A, and B or C with a house of ours).
        if (k.scale < conflict_scale::kCount && k.house != kNobody) ++c.opened[k.scale];
        if (k.parent == 0 && k.inside()) ++c.a_cause[k.cause];
        if (k.inside() && k.cause == conflict_code::kCauseWork && conflict_value::work_origin(k.site) == conflict_value::kWorkDebt) ++c.work_debt;
        if (k.parent == 0 && k.scale == conflict_scale::kB && k.house != kNobody) ++c.b_cause[k.cause];
        if (k.house != kNobody && !k.inside()) {
            const std::int64_t from = k.opened - start;
            const std::int64_t to = (k.open() ? end + 1 : k.closed) - start;
            for (std::int64_t d = std::max<std::int64_t>(0, from); d < to && d < static_cast<std::int64_t>(open_at.size()); ++d) {
                ++open_at[static_cast<std::size_t>(d)];
                ++per[static_cast<std::size_t>(d)][k.neighbour];
            }
        }
        if (k.open()) continue;
        if (k.inside()) {
            ++c.a_out[k.outcome];
            ++c.a_closed;
            c.leaves += k.outcome == conflict_code::kLeaves ? 1 : 0;
            continue;
        }
        // CF3 B and C of 3a: the thefts, the revenges and between neighbours.
        if (k.cause != conflict_code::kCauseTheft && k.cause != conflict_code::kCauseRevenge) continue;
        // 0085 (P1413): a claim whose case was never known is counted apart
        // (CF3 and CF24-4 are the claims against someone known).
        const bool theft = k.cause == conflict_code::kCauseTheft;
        const bool unknown = theft && unknown_at_close(k);
        const bool never = theft && k.house != kNobody && never_known(k);
        const bool again = theft && reopened(k);
        if (never) {
            // RI7: the thefts whose thief was never known.
            c.claims_unknown += again ? 0 : 1;
            const std::array<std::int32_t, food_code::kSpecies> st = k.stolen();
            const std::int64_t stayed = pen_stayed(k);
            if (!again) c.stolen_unknown += std::max<std::int64_t>(0, 3 * st[food_code::kCattle] + st[food_code::kSheep] + st[food_code::kGoat] - stayed);
            c.returned_unknown += std::max<std::int64_t>(0, 3 * k.returned[food_code::kCattle] + k.returned[food_code::kSheep] + k.returned[food_code::kGoat] - stayed);
        }
        const TheftCase* tc = theft ? case_of(k) : nullptr;
        const bool beast_seen = tc != nullptr && seen_day[tc->number] >= 0 && seen_day[tc->number] <= k.closed;
        // P1465: what closes by ceding counts as agreement in CF3 (it is: «tomad esto…»), told apart by scale.
        const bool ceded = tc != nullptr && ceded_case[tc->number] != 0 && k.outcome == conflict_code::kAgreement;
        if (k.scale < conflict_scale::kCount && ceded) ++c.ceded_cf3[k.scale];
        if (k.scale < conflict_scale::kCount && (!unknown || ceded) && !beast_seen) ++c.outcomes[k.scale][k.outcome];
        if (k.scale < conflict_scale::kCount && !unknown && beast_seen) ++c.outcomes_seen[k.scale][k.outcome];
        if (k.scale < conflict_scale::kCount) ++c.outcomes_all[k.scale][k.outcome];
        if (k.house == kNobody && k.outcome == conflict_code::kBreak) {
            for (const Grudge& g : cs.grudges()) {
                if (g.conflict == k.id && g.until - g.from >= std::int64_t{20} * kDaysPerYear) grave_break = true;
            }
        }
        if (k.cause == conflict_code::kCauseTheft && k.house != kNobody) {
            // P1428: CF24-4 judged over the thefts whose thief came to be known; over all, shown.
            const std::array<std::int32_t, food_code::kSpecies> st = k.stolen();
            const std::int64_t stayed = pen_stayed(k);  // P1434: what never left the enclosure
            const std::int64_t stolen = std::max<std::int64_t>(0, 3 * st[food_code::kCattle] + st[food_code::kSheep] + st[food_code::kGoat] - stayed);
            const std::int64_t back = std::max<std::int64_t>(0, 3 * k.returned[food_code::kCattle] + k.returned[food_code::kSheep] + k.returned[food_code::kGoat] - stayed);
            if (!again) c.stolen_all[k.scale] += stolen;
            c.returned_all[k.scale] += back;
            if (!never) {
                if (!again) c.stolen[k.scale] += stolen;
                c.returned[k.scale] += back;
            }
            for (std::size_t s = 0; s < st.size(); ++s) {
                if (k.returned[s] <= st[s]) continue;
                ++c.returned_too_much;
                std::fprintf(stderr, "  CF24-4: semilla %llu, conflicto %u (origen %lld, abierto el día %lld) devuelve %d de la especie %zu y robó %d\n", static_cast<unsigned long long>(g_seed), k.id,
                             static_cast<long long>(k.origin), static_cast<long long>(k.opened), k.returned[s], s, st[s]);
            }
        }
    }
    for (std::size_t d = 0; d < open_at.size(); ++d) {
        c.open_days += open_at[d];
        c.open_max = std::max(c.open_max, open_at[d]);
        for (const std::int16_t n : per[d]) c.over_cap += n > cap ? 1 : 0;
    }
    c.days += static_cast<std::int64_t>(open_at.size());
    // 3b: all scales open at once (CF12), and never two between the same
    // houses for one cause.
    std::vector<std::int64_t> all_at(open_at.size(), 0);
    for (const Conflict& k : cs.conflicts()) {
        if (k.house == kNobody) continue;  // with us (between neighbours is news)
        const std::int64_t from = std::max<std::int64_t>(0, k.opened - start);
        const std::int64_t to = std::min<std::int64_t>((k.open() ? end + 1 : k.closed) - start, static_cast<std::int64_t>(all_at.size()));
        for (std::int64_t d = from; d < to; ++d) ++all_at[static_cast<std::size_t>(d)];
        if (!k.inside()) continue;
        for (const Conflict& o : cs.conflicts()) {
            if (o.id <= k.id || !o.inside() || o.cause != k.cause) continue;
            if (!((o.house == k.house && o.accused == k.accused) || (o.house == k.accused && o.accused == k.house))) continue;
            const std::int64_t o_to = o.open() ? end + 1 : o.closed;
            const std::int64_t k_to = k.open() ? end + 1 : k.closed;
            if (o.opened < k_to && k.opened < o_to) c.dup_days += std::min(o_to, k_to) - std::max(o.opened, k.opened);
        }
    }
    for (const std::int64_t n : all_at) {
        c.all_open_days += n;
        c.all_open_max = std::max(c.all_open_max, n);
    }
    bool mediated = false;
    for (const Conflict& k : cs.conflicts()) mediated = mediated || k.mediator != conflict_value::kNoNeighbour;
    c.mediation_games += mediated ? 1 : 0;
    // QA 1 of 3b (ADR 0063 §18.3): QC1, QC3, QC4, QC5 and QC6.
    {
        const ConflictParams& p = cs.data().params;
        const Settlement* castro = world.settlements().find(cs.settlement());
        const std::int64_t founded = castro != nullptr ? castro->founded_day : start;
        // The ladder the draw saw on the closing day, without the conflict itself (P934).
        c.ladder_min_days = p.ladder_min_days;
        const auto ladder = [&](const Conflict& k) { return cs.ladder_of(k.house, k.accused, k.closed, true, k.id); };
        std::vector<std::pair<std::pair<PersonId, PersonId>, std::int64_t>> fights;
        for (const Conflict& k : cs.conflicts()) {
            if (!k.inside() || k.open()) continue;
            c.quelled += k.quelled ? 1 : 0;
            if (k.outcome == conflict_code::kShunning || k.outcome == conflict_code::kFight ||
                k.outcome == conflict_code::kBreak || k.outcome == conflict_code::kLeaves) {
                ++c.m3_closed;
                c.m3_ladder += k.closed - founded >= p.leave_from_days && ladder(k).open() ? 1 : 0;
            }
            if (k.outcome == conflict_code::kLeaves) {
                const Ladder l = ladder(k);
                c.qc1_first_year += k.closed - founded < p.leave_from_days ? 1 : 0;
                c.qc1_no_ladder += l.open() ? 0 : 1;
                if (l.open()) {
                    c.qc2b_gaps.push_back(k.closed - l.last_step);
                    (l.kind == ladder_kind::kBreak ? c.qc2b_break : c.qc2b_steps) += 1;
                }
            }
            // QC2c: a step that opens the ladder (as `gente` shows it), a peace that closes it.
            const bool step = k.outcome == conflict_code::kShunning || k.outcome == conflict_code::kFight ||
                              k.outcome == conflict_code::kBreak;
            const bool peace = k.outcome == conflict_code::kAgreement || k.outcome == conflict_code::kCompensation ||
                               k.outcome == conflict_code::kOath || k.outcome == conflict_code::kSettled;
            if (step || peace) {
                const bool before = cs.ladder_of(k.house, k.accused, k.closed, false, k.id).open();
                const bool after = cs.ladder_of(k.house, k.accused, k.closed, false).open();
                c.qc2c_opened += step && !before && after ? 1 : 0;
                c.qc2c_peace += peace && before && !after ? 1 : 0;
            }
            if (k.outcome == conflict_code::kFight) {
                fights.push_back({{std::min(k.house, k.accused), std::max(k.house, k.accused)}, k.closed});
            }
        }
        std::sort(fights.begin(), fights.end());
        for (std::size_t i = 1; i < fights.size(); ++i) {
            c.qc3_pair_fights += fights[i].first == fights[i - 1].first && fights[i].second - fights[i - 1].second < p.pair_fight_days;
        }
        // The first change of season after the founding: the work of the first season is judged that day.
        std::int64_t first_change = founded + 1;
        const std::int32_t sy = world.config().start_year;
        while (first_change < founded + 200 &&
               season_of(date_from_days(sy, first_change).day_of_year) == season_of(date_from_days(sy, founded).day_of_year)) {
            ++first_change;
        }
        std::vector<std::pair<PersonId, std::int64_t>> offenders;
        std::vector<std::pair<PersonId, std::int64_t>> cattle;  // (house pointed at, day)
        for (const Event& e : world.events().between(start, end)) {
            if (e.kind != event_kind::kGrievance) continue;
            const std::uint8_t cause = conflict_value::grievance_cause(e.value);
            const bool inside = conflict_value::grievance_neighbour_plus_one(e.value) == 0;
            if (cause == conflict_code::kCauseWork && e.day == first_change) ++c.qc6_found_work;
            if (cause == conflict_code::kCauseStrayCattle) {
                const PersonId house = static_cast<PersonId>(e.object);  // A: the house pointed at; B: ours
                ++c.qc5_cattle;
                for (const auto& [h, d] : cattle) c.qc5_close += h == house && e.day - d < p.stray_rearm_days ? 1 : 0;
                cattle.emplace_back(house, e.day);
            }
            if (cause == conflict_code::kCauseInsults && inside && conflict_value::grievance_who(e.value) != 0) {
                ++c.qc4_feasts;
                const PersonId who = conflict_value::grievance_who(e.value);
                for (const auto& [w, d] : offenders) c.qc4_offender += w == who && e.day - d < p.offender_days ? 1 : 0;
                offenders.emplace_back(who, e.day);
                const PersonId a = static_cast<PersonId>(e.subject);
                const PersonId b = static_cast<PersonId>(e.object);
                bool blocked = false;
                for (const Conflict& k : cs.conflicts()) {
                    if (!k.inside() || !((k.house == a && k.accused == b) || (k.house == b && k.accused == a))) continue;
                    if (k.opened < e.day && (k.open() || k.closed >= e.day)) blocked = true;
                    if (!k.open() && k.outcome == conflict_code::kFight && k.closed < e.day && e.day - k.closed < p.pair_fight_days) {
                        blocked = true;
                    }
                }
                c.qc4_open_pair += blocked ? 1 : 0;
            }
        }
    }
    // The leaving announced (ADR 0063 §18.9): each leaving by the warning had
    // its warning at the season's start before, with the ripe ladder, and the
    // ladder still open on the day it left (P942-P944).
    {
        const ConflictParams& p = cs.data().params;
        const Settlement* castro = world.settlements().find(cs.settlement());
        const std::int64_t founded = castro != nullptr ? castro->founded_day : start;
        const std::int32_t sy = world.config().start_year;
        const auto season_starts_between = [&](std::int64_t from, std::int64_t to) {  // in (from, to]
            std::int32_t n = 0;
            for (std::int64_t d = from + 1; d <= to; ++d) {
                n += season_of(date_from_days(sy, d).day_of_year) != season_of(date_from_days(sy, d - 1).day_of_year) ? 1 : 0;
            }
            return n;
        };
        struct Given {
            std::uint32_t number = 0;
            PersonId house = kNobody;
            PersonId other = kNobody;
            std::int64_t day = 0;
        };
        std::vector<Given> given;
        for (const Event& e : world.events().between(start, end)) {
            if (e.kind != event_kind::kLeaveWarning) continue;
            const auto house = static_cast<PersonId>(e.subject);
            const auto other = static_cast<PersonId>(e.object);
            switch (conflict_value::warning_phase(e.value)) {
                case conflict_value::kWarned:
                    ++c.warn_given;
                    given.push_back(Given{conflict_value::warning_number(e.value), house, other, e.day});
                    c.qc1_warn_unripe += e.day - founded < p.leave_from_days || !cs.ladder_of(house, other, e.day, true).open() ? 1 : 0;
                    break;
                case conflict_value::kWarnLeft: {
                    ++c.leaves_warn;
                    const Given* g = nullptr;
                    for (const Given& k : given) {
                        if (k.number == conflict_value::warning_number(e.value) && k.house == house && k.other == other) g = &k;
                    }
                    if (g == nullptr || season_starts_between(g->day, e.day) != 1 || !cs.ladder_of(house, other, e.day, true).open()) {
                        ++c.qc1_warn_bad;
                        break;
                    }
                    c.qc2b_warn_gaps.push_back(e.day - cs.ladder_of(house, other, g->day, true).last_step);
                    break;
                }
                case conflict_value::kWarnDropped: ++c.warn_dropped; break;
                case conflict_value::kWarnPeace: ++c.warn_peace; break;
                default: ++c.warn_gone; break;
            }
        }
    }
    // CF26: each house set aside comes back on its day; not again within 10 years.
    std::vector<std::pair<PersonId, std::int64_t>> starts;
    for (const Event& e : world.events().between(start, end)) {
        if (e.kind == event_kind::kGrievance) {
            ++c.grievances;
            c.complained += conflict_value::grievance_complained(e.value) ? 1 : 0;
        }
        if (e.kind != event_kind::kSetAside) continue;
        if (e.value == 1) {
            ++c.aside_started;
            for (const auto& [h, d] : starts) c.aside_repeat += h == e.subject && e.day - d < 10 * kDaysPerYear ? 1 : 0;
            starts.emplace_back(e.subject, e.day);
        } else {
            ++c.aside_back;
        }
    }
    // Those still set aside at the end are not due yet.
    std::int64_t running = 0;
    for (const SetAside& a : cs.set_aside_houses()) running += a.until > end ? 1 : 0;
    c.aside_due += static_cast<std::int64_t>(starts.size()) - running;
    c.house_years += static_cast<std::int64_t>(houses_at_end) * (end - start) / kDaysPerYear;
    c.grave_break_games += grave_break ? 1 : 0;
    bool open_break = false;
    for (const OpenAccount& a : cs.accounts()) open_break = open_break || a.a != conflict_value::kNoNeighbour;
    c.open_break_games += open_break ? 1 : 0;
}

std::int64_t castro_heads(const World& world, const FoodSystem& food, SettlementId castro) {
    std::int64_t n = 0;
    for (const HouseFood& h : food.houses(world, castro)) {
        n += h.heads[food_code::kCattle].floor_int() + h.heads[food_code::kSheep].floor_int() +
             h.heads[food_code::kGoat].floor_int();
    }
    return n;
}

bool g_conflicts = true;
bool g_arrivals = false;  // --llegadas: the people from outside on (GF10 of ADR 0091, P1650)
bool g_weddings = false;  // --con-bodas: the weddings with the neighbours on (CF18, ADR 0094: CF3, QC2, CF12, CF23 do not break)
std::string g_data = GALSIM_DATA_DIR;  // --datos DIR: a copy of data/ to try values (W12, P775)

bool play(std::uint64_t seed, std::int32_t years, bool alert, Count& c, bool detail, bool neighbours = true) {
    g_seed = seed;
    FoundingOptions options;
    options.neighbours = neighbours;
    options.conflicts = g_conflicts;
    options.arrivals = g_arrivals && neighbours;
    options.neighbour_weddings = g_weddings && neighbours;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || setup.neighbours == nullptr || (neighbours && !setup.neighbours->enabled())) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return false;
    }
    World& world = *setup.world;
    if (alert) (void)setup.neighbours->set_test_stance(world, war_code::kAlert);
    // §12.6: with the zones the help suggests marked in our castro (as Una vida does, P594).
    if (setup.zones != nullptr) {
        for (const OrderRequest& r : setup.zones->suggested(world, setup.founded, world.days_elapsed() + 1)) {
            (void)world.submit_order(r);
        }
    }
    const std::int64_t start = world.days_elapsed();
    const AgendaData* ad = setup.agenda != nullptr ? &setup.agenda->data() : nullptr;
    const Activity* herd_act = ad != nullptr ? ad->find_activity("pastorear") : nullptr;
    const std::uint8_t herd = herd_act != nullptr ? static_cast<std::uint8_t>(herd_act - ad->activities.data()) : 0xFF;
    const bool inside = setup.conflicts != nullptr && setup.conflicts->enabled();
    const bool defence = setup.conflicts != nullptr && setup.conflicts->defence_on();
    std::int64_t person_years = 0;
    std::int64_t game_worst_sequel = 0;
    const FoodParams& fp = setup.food->data().params;
    for (std::int32_t y = 0; y <= years; ++y) {
        bool hungry_year = false;
        const std::int64_t year_start = world.days_elapsed();
        if (y < years) {
            for (const PersonId id : world.people().living()) person_years += world.people().all()[id - 1].home == setup.founded ? 1 : 0;
        }
        if (defence && !alert && y > 0 && setup.needs != nullptr) {
            // W16: the living of the castro with a lasting sequel (the scar does not count), each year.
            std::int64_t with = 0;
            std::int64_t people = 0;
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home != setup.founded) continue;
                ++people;
                with += (setup.needs->sequels_of(id) & ~(1U << war_code::kScar)) != 0 ? 1 : 0;
            }
            c.sequel_living += with;
            c.sequel_people += people;
            ++c.sequel_samples;
            game_worst_sequel = std::max(game_worst_sequel, with);
        }
        if (y % 10 == 0 && y / 10 < static_cast<std::int32_t>(c.herd.size())) {
            c.herd[static_cast<std::size_t>(y / 10)] += castro_heads(world, *setup.food, setup.founded);
            ++c.herd_n[static_cast<std::size_t>(y / 10)];
        }
        if (y == years) break;
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            // AT1: the slots «En peligro» of tomorrow (the party is resolved and
            // forgotten at the end of its day, so read them the evening before).
            if (defence && !alert) {
                const std::uint8_t danger = setup.conflicts->danger_mask(world.days_elapsed() + 1);
                c.danger_slots += (danger & 1U) + ((danger >> 1) & 1U);
            }
            world.step_days(1);
            if (defence && !alert) {
                // VG1 (P1093): who watches tonight.
                if (const PersonId wt = setup.agenda->watcher(); wt != kNobody) {
                    ++c.watch_nights;
                    c.watch_mothers += setup.agenda->near_home_only(wt) ? 1 : 0;
                }
                // PL1c (P1091): the leader of tonight's party, as plan() says it.
                for (const Chase& ch : setup.conflicts->chases()) {
                    if (ch.theft_day != world.days_elapsed() || !ch.can || ch.leader == kNobody) continue;
                    const auto pl = setup.conflicts->plan(world);
                    if (pl[war_code::kRoleLeader].empty()) continue;
                    const PersonId lp = pl[war_code::kRoleLeader].front();
                    ++c.lead_compared;
                    if (lp == ch.leader) {
                        ++c.lead_same;
                    } else if (setup.skills != nullptr &&
                               setup.skills->level(lp, skill_code::kHunting) == setup.skills->level(ch.leader, skill_code::kHunting)) {
                        ++c.lead_tie;
                    } else {
                        ++c.lead_wrong;
                        // P1473: where it happens, to look at it with --detalle.
                        std::printf("PL1c distinto: semilla %llu, día %lld, plan %u, partida %u\n", static_cast<unsigned long long>(seed),
                                    static_cast<long long>(world.days_elapsed()), lp, ch.leader);
                    }
                }
            }
            if (defence && !alert) {
                // AT1: the days «Atentos» (or more), the slots «En peligro», the milk lost.
                const NeighbourSystem& n = *setup.neighbours;
                const std::int64_t today = world.days_elapsed();
                const bool on = n.stance() != war_code::kCalm;
                c.alert_days += on ? 1 : 0;
                const std::int32_t doy = world.date().day_of_year;
                if (doy >= fp.day_milk_from && doy <= fp.day_milk_to) {
                    ++c.milk_days;
                    if (on) c.milk_lost_days += 1.0 - n.pasture().to_double();
                }
                // AT2: «Atentos sola» never costs.
                if (!n.stance_by_player() && n.stance_trust_cost(today) != 0) ++c.auto_cost_days;
            }
            if (inside && setup.agenda->planned_day() == world.days_elapsed()) {
                // CF25: herder-days by age; the years with hunger.
                for (const PersonId id : world.people().living()) {
                    const Person& p = world.people().all()[id - 1];
                    if (p.home != setup.founded) continue;
                    if (!hungry_year && setup.food->hunger_of(id) > 0) hungry_year = true;
                    for (std::size_t sl = 0; sl < 2; ++sl) {
                        const SlotPlan* plan = setup.agenda->plan(id, sl);
                        if (plan == nullptr || plan->activity != herd) continue;
                        (People::age_years(p, world.days_elapsed()) < setup.conflicts->data().params.herder_child_age
                             ? c.herder_child_days
                             : c.herder_adult_days) += 1;
                        break;
                    }
                }
            }
            if (!neighbours) continue;
            const NeighbourSystem& n = *setup.neighbours;
            const std::int32_t threshold = n.neighbours().params.hunger_threshold;
            std::array<bool, neighbour_code::kCount> tried{};
            for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
                if (e.kind == event_kind::kCattleTheft && e.subject != 0 && e.object < neighbour_code::kCount) {
                    tried[e.object] = true;
                }
            }
            for (std::uint8_t k = neighbour_code::kMeira; k <= neighbour_code::kCastroloureiro; ++k) {
                if (!n.exists(world, k, world.date().year)) continue;
                if (n.state(k).hunger >= threshold) {
                    ++c.hungry_days;
                    c.hungry_attempts += tried[k] ? 1 : 0;
                } else {
                    ++c.fed_days;
                    c.fed_attempts += tried[k] ? 1 : 0;
                }
            }
        }
        if (inside) {
            // CF25 b: cattle and wood (A) opened this year, with hunger or without.
            std::int64_t n = 0;
            for (const Conflict& k : setup.conflicts->conflicts()) {
                if (k.inside() && k.parent == 0 && k.opened > year_start && k.opened <= world.days_elapsed() &&
                    (k.cause == conflict_code::kCauseStrayCattle || k.cause == conflict_code::kCauseTrespass)) {
                    ++n;
                }
            }
            (hungry_year ? c.hungry_years : c.fed_years) += 1;
            (hungry_year ? c.sw_hungry : c.sw_fed) += n;
        }
    }
    const std::span<const Person> all = world.people().all();
    for (const Event& e : world.events().between(start + 1, world.days_elapsed())) {
        if (e.kind != event_kind::kGrievance || conflict_value::grievance_cause(e.value) != conflict_code::kCauseStrayCattle) {
            continue;
        }
        const PersonId who = conflict_value::grievance_who(e.value);
        if (who < 1 || who > all.size() || setup.conflicts == nullptr) continue;
        (People::age_years(all[who - 1], e.day) < setup.conflicts->data().params.herder_child_age ? c.stray_child
                                                                                                    : c.stray_adult) += 1;
    }
    for (const Event& e : world.events().between(start + 1, world.days_elapsed())) {
        if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= all.size() &&
            all[e.subject - 1].home == setup.founded) {
            ++c.deaths;
            if (static_cast<std::uint32_t>(e.value) == death_cause::kViolence) ++c.violent;
        }
        if (e.kind != event_kind::kCattleTheft) continue;
        const TheftValue v = TheftValue::unpack(e.value);
        if (e.subject == 0) {
            ++c.news;
            continue;
        }
        if (e.object < neighbour_code::kCount) ++c.attempts[e.object];
        if (v.heard) ++c.heard;
        if (!v.heard && v.heads() > 0) ++c.success;
        c.heads += v.heads();
        if (detail) {
            const Date d = date_from_days(world.config().start_year, e.day);
            std::printf("  %s: %s roba a la casa %u: %d vacas, %d ovejas, %d cabras%s (%d ladrones)\n",
                        format_date_es(d).c_str(), setup.neighbours->neighbours().neighbours[e.object].speech.c_str(),
                        e.subject, v.cattle, v.sheep, v.goats, v.heard ? ", los oyeron" : "", v.thieves);
        }
    }
    if (defence && !alert) {
        c.sequel_worst = std::max(c.sequel_worst, game_worst_sequel);
        for (const Event& e : world.events().between(start + 1, world.days_elapsed())) {
            if (e.kind == event_kind::kAskToGo) {
                ++c.asks;
                c.asks_yes += chase_code::ask_answer_of(e.value) == chase_code::kAskYes ? 1 : 0;
                if (detail) {
                    const Date d = date_from_days(world.config().start_year, e.day);
                    std::printf("  %s: %u pide ir con la partida de %u: %s (%d ‰)\n", format_date_es(d).c_str(), e.subject,
                                e.object, chase_code::ask_answer_of(e.value) == chase_code::kAskYes ? "sí" : "no",
                                chase_code::ask_permille_of(e.value));
                }
            }
            if (e.kind == event_kind::kWound && e.subject != 0) {
                const std::uint8_t phase = chase_code::wound_phase_of(e.value);
                c.cured += phase == chase_code::kPhaseCured || phase == chase_code::kPhaseSequel ? 1 : 0;
                c.sequels_new += phase == chase_code::kPhaseSequel ? 1 : 0;
            }
        }
    }
    if (defence) {
        const std::int64_t violent = count_defence(world, *setup.conflicts, setup.neighbours->neighbours(), setup.founded, start, c);
        c.person_years += person_years;
        if (!alert) {
            c.games_5 += violent >= 5 ? 1 : 0;
            c.worst_deaths = std::max(c.worst_deaths, violent);
        }
        if (!alert && person_years > 0) {
            c.worst_rate = std::max(c.worst_rate, 1000.0 * static_cast<double>(violent) / static_cast<double>(person_years));
        }
    }
    if (setup.conflicts != nullptr && setup.conflicts->enabled()) {
        count_conflicts(world, *setup.conflicts, setup.neighbours->neighbours().params.open_conflicts_max, start, c,
                        setup.food->houses(world, setup.founded).size());
        for (const Event& e : world.events().between(start + 1, world.days_elapsed())) {
            if (e.kind == event_kind::kMove && event_kind::move_reason_of(e.value) == event_kind::move_reason::kConflict &&
                setup.life != nullptr && setup.life->led() == e.subject) {
                ++c.leaves_led;
            }
        }
        if (detail) {
            for (const Conflict& k : setup.conflicts->conflicts()) {
                const Date d = date_from_days(world.config().start_year, k.opened);
                const std::string parties =
                    k.inside() ? "casa " + std::to_string(k.house) + " contra casa " + std::to_string(k.accused)
                    : k.house != kNobody ? setup.neighbours->neighbours().neighbours[k.neighbour].speech
                                         : std::string("entre vecinos");
                std::printf("  %s: conflicto %u (%s, %s, peso %d, eslabón %d) %s %s\n", format_date_es(d).c_str(), k.id,
                            std::string(kConflictCauseIds[k.cause]).c_str(),
                            k.inside() ? "A" : k.scale == conflict_scale::kB ? "B" : "C", k.weight, k.chain, parties.c_str(),
                            k.open() ? "abierto" : std::string(kConflictOutcomeIds[k.outcome]).c_str());
            }
        }
    }
    c.years += years;
    ++c.games;
    return true;
}

// AT2: an automated player puts «Atentos» (order 800) the first day and keeps
// it all the game. The cost is 0 on a day with a motive, never goes down
// between motives, and 70 days after day 30 without a motive it is 10.
struct At2 {
    std::int64_t days = 0;
    std::int64_t motive_days = 0;
    std::int64_t wrong = 0;      // a cost on a motive day, or a cost that went down without one
    std::int64_t windows = 0;    // stretches of 100 days without a motive
    std::int64_t at_ten = 0;     // of them, the cost on day 100 is 10 weeks' worth
    std::int32_t max_cost = 0;
};

bool play_at2(std::uint64_t seed, std::int32_t years, At2& r) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || !setup.neighbours->enabled()) return false;
    World& world = *setup.world;
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = order_kind::kStance;
    o.params[0] = war_code::kAlert;
    (void)world.submit_order(o);
    world.step_days(1);
    const NeighbourSystem& n = *setup.neighbours;
    const Stance& st = n.war().stances[war_code::kAlert];
    std::int64_t quiet_from = world.days_elapsed();
    std::int32_t last = 0;
    for (std::int64_t d = 0; d < std::int64_t{years} * kDaysPerYear; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::int32_t cost = n.stance_trust_cost(today);
        ++r.days;
        r.max_cost = std::max(r.max_cost, cost);
        if (n.last_motive() == today) {
            ++r.motive_days;
            r.wrong += cost != 0 ? 1 : 0;
            quiet_from = today;
        } else {
            r.wrong += cost < last ? 1 : 0;
            if (today - quiet_from == st.idle_days + 70) {
                ++r.windows;
                r.at_ten += cost == 10 * st.trust_week ? 1 : 0;
            }
        }
        last = cost;
    }
    return true;
}

double per_year(std::int64_t n, std::int64_t years) {
    return years > 0 ? static_cast<double>(n) / static_cast<double>(years) : 0.0;
}

// PL1 (ADR 0063 §20.8, P1091-P1092): an automated player who, every year,
// gives encabeza to the man of 25-45 with the least hunting and cura to a man
// who could go. Each night with a party: the given leader leads whenever he
// can go; quien cura never goes while two others can.
struct Pl1 {
    std::int64_t parties = 0;
    std::int64_t given_can = 0;      // the given leader could go
    std::int64_t given_leads = 0;    // ... and leads
    std::int64_t given_cannot = 0;   // the given leader could not go (the default leads)
    std::int64_t cure_could_stay = 0;  // quien cura could go and two others too
    std::int64_t cure_went = 0;      // ... and went
};

bool play_pl1(std::uint64_t seed, std::int32_t years, Pl1& r) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || !setup.neighbours->enabled() || !setup.conflicts->defence_on()) return false;
    World& world = *setup.world;
    ConflictSystem& cs = *setup.conflicts;
    for (std::int32_t y = 0; y < years; ++y) {
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            if (d == 0) {
                // The roles of this year (the house may say no: it is drawn, P445).
                const std::int64_t today = world.days_elapsed();
                PersonId weakest = kNobody;
                PersonId cure = kNobody;
                for (const PersonId id : world.people().living()) {
                    const Person& p = world.people().all()[id - 1];
                    if (p.home != setup.founded || p.sex != Sex::Male) continue;
                    const std::int64_t age = People::age_years(p, today);
                    if (age < 16 || age > 45 || !setup.needs->goes_out(id)) continue;
                    const std::int32_t h = setup.skills->level(id, skill_code::kHunting);
                    if (age >= 25 && (weakest == kNobody || h < setup.skills->level(weakest, skill_code::kHunting))) weakest = id;
                }
                for (const PersonId id : world.people().living()) {
                    const Person& p = world.people().all()[id - 1];
                    const std::int64_t age = People::age_years(p, today);
                    if (id == weakest || p.home != setup.founded || p.sex != Sex::Male || age < 16 || age > 45 ||
                        !setup.needs->goes_out(id)) {
                        continue;
                    }
                    if (cure == kNobody || setup.skills->level(id, skill_code::kHunting) > setup.skills->level(cure, skill_code::kHunting)) {
                        cure = id;
                    }
                }
                for (const auto& [who, role] : {std::pair{weakest, war_code::kRoleLeader}, std::pair{cure, war_code::kRoleHealer}}) {
                    if (who == kNobody) continue;
                    OrderRequest o;
                    o.day = today + 1;
                    o.kind = order_kind::kRole;
                    o.target = who;
                    o.params[0] = role;
                    (void)world.submit_order(o);
                }
            }
            world.step_days(1);
            for (const Chase& ch : cs.chases()) {
                if (ch.theft_day != world.days_elapsed() || !ch.can) continue;
                ++r.parties;
                const PersonId given = cs.given_leader(world);
                if (given != kNobody) {
                    if (cs.go_block(world, given) == chase_code::kGoes) {
                        ++r.given_can;
                        r.given_leads += ch.leader == given ? 1 : 0;
                    } else {
                        ++r.given_cannot;
                    }
                }
                const PersonId cure = cs.healer(world);
                if (cure == kNobody || cs.go_block(world, cure) != chase_code::kGoes || ch.mode == chase_code::kLeave) continue;
                std::int64_t others = 0;
                for (const PersonId id : world.people().living()) {
                    others += id != cure && cs.go_block(world, id) == chase_code::kGoes ? 1 : 0;
                }
                if (others < 2) continue;
                ++r.cure_could_stay;
                r.cure_went += std::find(ch.members.begin(), ch.members.end(), cure) != ch.members.end() ? 1 : 0;
            }
        }
    }
    return true;
}

// PR1, PR2 (P1095): automated players «siempre ya» and «siempre juntar» (the
// same seeds): every theft with a party, an order 802 for the next day. Only
// the thefts nobody heard.
struct Pr {
    std::int64_t chased = 0;
    std::int64_t caught = 0;
    std::int64_t clean = 0;     // caught and back without a clash (they flee or are scared off, or talk)
    std::int64_t clashed = 0;   // caught and a clash (shown)
    std::int64_t empty = 0;     // caught, back without a clash and without the cattle (PR2b, P1185)
    std::int64_t heads_back = 0;  // heads back by the chase (shown per chased theft, P1185)
    // NV1, NV2 (P1188): who went out the night of a theft heard.
    std::int64_t night_out = 0;       // dawns after a night out
    std::int64_t night_watched = 0;   // ... whose rest is that of a night awake
    std::int64_t night_twice = 0;     // ... who also lost the next night
    double dawn1 = 0.0;               // rest at the dawn of the party (shown)
    double dawn2 = 0.0;               // and the next dawn (shown)
    std::int64_t wounds = 0;    // our wounds of those chases
    // RI5b (P1447): the chases with the trail lost at dawn (rain or river) and the others.
    std::int64_t chased_lost = 0;
    std::int64_t caught_lost = 0;
    std::int64_t chased_trail = 0;
    std::int64_t caught_trail = 0;
    // P1467: by neighbour (code), with and without the trail, and lost by rain / by the river.
    std::array<std::array<std::int64_t, 4>, neighbour_code::kCount> by_n{};  // chased lost, caught lost, chased trail, caught trail
    std::int64_t chased_rain = 0;
    std::int64_t caught_rain = 0;
    std::int64_t chased_river = 0;
    std::int64_t caught_river = 0;
    // RI5c: the reach the stop promised (reach_of of the preview the day of the theft) of the chases without trail.
    double promised_lost = 0.0;
    std::int64_t promised_n = 0;
    double promised_trail = 0.0;  // ... and of those with the trail (shown: is the gap the stop's own?)
    std::int64_t promised_trail_n = 0;
    std::array<std::array<double, 2>, neighbour_code::kCount> promised_by_n{};  // by neighbour: without, with
    std::int64_t caught_trail_matched = 0;
    std::int64_t unmatched = 0;         // chases whose case was not found (P714): apart from RI5b
    std::int64_t caught_unmatched = 0;
    std::int64_t unmatched_no_claim = 0;  // ... of them, without any claim open at the chase (event 63 with conflict 0)  // the caught of the chases with the trail whose promise was read
    std::array<std::array<std::int64_t, 2>, neighbour_code::kCount> matched_by_n{};  // chases with their promise read
};

bool play_pr(std::uint64_t seed, std::int32_t years, std::uint8_t mode, Pr& r) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || !setup.neighbours->enabled() || !setup.conflicts->defence_on()) return false;
    World& world = *setup.world;
    const std::int64_t start = world.days_elapsed();
    const NeedsSystem* needs = setup.needs;
    const Fixed hundred = Fixed::from_int(100);
    std::vector<std::pair<PersonId, Fixed>> expected;  // NV1: the dawn of tomorrow of whoever may go out tonight
    std::vector<std::pair<std::int64_t, double>> promised;  // RI5c: the theft's origin and the reach of the stop
    for (std::int64_t d = 0; d < std::int64_t{years} * kDaysPerYear; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        if (needs != nullptr) {
            for (const auto& [id, level] : expected) {
                if (!needs->night_out_at_dawn(id, today)) continue;
                ++r.night_out;
                const Fixed dawn = needs->level_today(world, id, 0);
                r.dawn1 += dawn.to_double();
                r.night_watched += dawn == level ? 1 : 0;
                // NV2: the night of the party's day (just ended) slept as anyone (quality 0 = awake);
                // its rest is tomorrow's dawn.
                const NeedsSystem::PersonNeeds* n = needs->person(id);
                if (n == nullptr) continue;
                r.dawn2 += n->rest.to_double();
                r.night_twice += n->sleep_quality == Fixed::zero() ? 1 : 0;
            }
            expected.clear();
            for (const Chase& ch : setup.conflicts->chases()) {
                if (ch.theft_day != today || !ch.heard) continue;
                for (const PersonId id : world.people().living()) {
                    const NeedsSystem::PersonNeeds* n = needs->person(id);
                    if (n == nullptr || world.people().all()[id - 1].home != setup.founded) continue;
                    expected.emplace_back(id, std::clamp(n->evening_level - needs->data().params.watch_cost, Fixed::zero(), hundred));
                }
            }
        }
        for (const Chase& ch : setup.conflicts->chases()) {
            if (ch.theft_day != world.days_elapsed() || !ch.can || ch.heard) continue;
            promised.emplace_back(ch.origin, setup.conflicts->reach_of(setup.conflicts->preview(world, ch, mode, 0)).to_double());
            OrderRequest o;
            o.day = world.days_elapsed() + 1;
            o.kind = order_kind::kChase;
            o.target = ch.house;
            o.params[0] = mode;
            (void)world.submit_order(o);
        }
    }
    // The chases of thefts nobody heard: the event 63 with its clash (64), heads back (55) and wounds (57).
    for (const Event& e : world.events().between(start + 1, world.days_elapsed())) {
        if (e.kind != event_kind::kChase || e.subject == 0 || chase_code::chase_heard_of(e.value) ||
            chase_code::chase_went_of(e.value) == 0) {
            continue;
        }
        ++r.chased;
        {
            const auto cid = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
            bool lost = false;
            std::uint8_t dawn = theft_code::kHowUnread;
            std::int64_t origin = -1;
            bool matched = false;
            for (const TheftCase& k : setup.conflicts->theft_cases()) {
                if (cid != 0 && k.conflict == cid) {
                    lost = k.dawn == theft_code::kHowRain || k.dawn == theft_code::kHowRiver;
                    dawn = k.dawn;
                    origin = k.origin;
                    matched = true;
                }
            }
            const bool caught = chase_code::chase_caught_of(e.value);
            // P1467: a chase whose case is not found (its claim joined an older one, P714) has an
            // unknown trail: apart (before, counted «con rastro», with hardly any caught).
            if (!matched) {
                ++r.unmatched;
                r.caught_unmatched += caught ? 1 : 0;
                r.unmatched_no_claim += cid == 0 ? 1 : 0;
            }
            if (matched) {
                (lost ? r.chased_lost : r.chased_trail) += 1;
                (lost ? r.caught_lost : r.caught_trail) += caught ? 1 : 0;
            }
            if (matched && e.object < neighbour_code::kCount) {
                std::array<std::int64_t, 4>& b = r.by_n[e.object];
                b[lost ? 0 : 2] += 1;
                b[lost ? 1 : 3] += caught ? 1 : 0;
            }
            if (dawn == theft_code::kHowRain) {
                ++r.chased_rain;
                r.caught_rain += caught ? 1 : 0;
            } else if (dawn == theft_code::kHowRiver) {
                ++r.chased_river;
                r.caught_river += caught ? 1 : 0;
            }
            for (const auto& [o, reach] : promised) {
                if (o != origin) continue;
                (lost ? r.promised_lost : r.promised_trail) += reach;
                ++(lost ? r.promised_n : r.promised_trail_n);
                if (!lost && caught) ++r.caught_trail_matched;
                if (e.object < neighbour_code::kCount) {
                    r.promised_by_n[e.object][lost ? 0 : 1] += reach;
                    ++r.matched_by_n[e.object][lost ? 0 : 1];
                }
                break;
            }
        }
        if (!chase_code::chase_caught_of(e.value)) continue;
        ++r.caught;
        bool clash = false;
        bool back = false;
        for (const Event& f : world.events().between(e.day, e.day)) {
            if (f.kind == event_kind::kClash && f.subject == e.subject && f.object == e.object) clash = true;
            if (f.kind == event_kind::kCompensationPaid && f.object == e.object &&
                static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) == conflict_value::kReturned) {
                back = true;
                for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                    r.heads_back += static_cast<std::int64_t>((static_cast<std::uint64_t>(f.value) >> (8 * k)) & 0xFF);
                }
            }
            if (f.kind == event_kind::kWound && f.subject != 0 && chase_code::wound_phase_of(f.value) == chase_code::kPhaseWound) {
                ++r.wounds;
            }
        }
        r.clean += back && !clash ? 1 : 0;
        r.clashed += clash ? 1 : 0;
        r.empty += !back && !clash ? 1 : 0;
    }
    return true;
}

int run_roles_and_chase(std::int64_t seeds, std::int32_t years, bool check, bool roles, bool chase) {
    bool ok = true;
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    if (roles) {
        Pl1 r;
        for (std::int64_t s = 1; s <= seeds; ++s) {
            if (!play_pl1(static_cast<std::uint64_t>(s), years, r)) return 1;
        }
        std::printf("PL1 (papeles dados, %lld partidas de %d años): %lld partidas que salen; encabeza el dado en %lld de %lld "
                    "en que podía ir (%.1f %%), no podía ir en %lld; quien cura sale %lld veces de %lld con dos más que podían\n",
                    static_cast<long long>(seeds), years, static_cast<long long>(r.parties), static_cast<long long>(r.given_leads),
                    static_cast<long long>(r.given_can), pct(r.given_leads, r.given_can), static_cast<long long>(r.given_cannot),
                    static_cast<long long>(r.cure_went), static_cast<long long>(r.cure_could_stay));
        const bool pl1 = r.given_can > 0 && r.given_leads == r.given_can && r.cure_went == 0 && r.cure_could_stay > 0;
        if (check) std::printf("PL1 encabeza el dado si puede, quien cura se queda (100 %%, 0): %s\n", pl1 ? "cumple" : "NO CUMPLE");
        ok = ok && pl1;
    }
    if (chase) {
        Pr now;
        Pr gather;
        for (std::int64_t s = 1; s <= seeds; ++s) {
            if (!play_pr(static_cast<std::uint64_t>(s), years, chase_code::kNow, now)) return 1;
            if (!play_pr(static_cast<std::uint64_t>(s), years, chase_code::kGather, gather)) return 1;
        }
        const double c_now = pct(now.caught, now.chased);
        const double c_gather = pct(gather.caught, gather.chased);
        const double k_now = pct(now.clean, now.caught);
        const double k_gather = pct(gather.clean, gather.caught);
        const double x_now = pct(now.clashed, now.caught);
        const double x_gather = pct(gather.clashed, gather.caught);
        const double e_now = pct(now.empty, now.caught);
        const double e_gather = pct(gather.empty, gather.caught);
        const auto per_chase = [](std::int64_t a, std::int64_t b) { return b > 0 ? static_cast<double>(a) / static_cast<double>(b) : 0.0; };
        std::printf("PR1/PR2 (robos sin aviso, %lld partidas de %d años): «siempre ya» %lld perseguidos, alcanzados %.1f %%, "
                    "sin choque %.1f %% y choque %.1f %% de los alcanzados, %.2f heridos por robo (sin juzgar); "
                    "«siempre juntar» %lld, %.1f %%, %.1f %%, %.1f %%, %.2f\n",
                    static_cast<long long>(seeds), years, static_cast<long long>(now.chased), c_now, k_now, x_now,
                    now.chased > 0 ? static_cast<double>(now.wounds) / static_cast<double>(now.chased) : 0.0,
                    static_cast<long long>(gather.chased), c_gather, k_gather, x_gather,
                    gather.chased > 0 ? static_cast<double>(gather.wounds) / static_cast<double>(gather.chased) : 0.0);
        const bool pr1 = c_gather > 0 && c_now >= 1.5 * c_gather;
        // P1181: PR2 as a ratio (the same bar as PR1) and PR2b, the cost of
        // chasing at once (more clashes of the caught than gathering).
        const bool pr2 = k_now > 0 && k_gather >= 1.5 * k_now;
        // P1185: the cost of «ya» is coming back empty-handed (caught, no clash, no cattle).
        const bool pr2b = e_gather > 0 && e_now >= 1.5 * e_gather;
        std::printf("PR2b (P1185) de los alcanzados, vuelven sin choque y sin ganado: «ya» %.1f %%, «juntar» %.1f %%\n", e_now, e_gather);
        std::printf("  por robo perseguido (sin juzgar): choques «ya» %.3f, «juntar» %.3f; cabezas recuperadas «ya» %.3f, «juntar» %.3f\n",
                    per_chase(now.clashed, now.chased), per_chase(gather.clashed, gather.chased),
                    per_chase(now.heads_back, now.chased), per_chase(gather.heads_back, gather.chased));
        if (per_chase(now.heads_back, now.chased) > per_chase(gather.heads_back, gather.chased) &&
            per_chase(now.clashed, now.chased) < per_chase(gather.clashed, gather.chased)) {
            std::printf("  AVISO: «ya» recupera más y choca menos por robo que «juntar» (a Roi, P1185)\n");
        }
        // PR2c (P1452): per chased theft, «ya» brings back >= 1.2 x the heads of «juntar» and clashes >= 2 x.
        const double heads_x = per_chase(gather.heads_back, gather.chased) > 0
                                   ? per_chase(now.heads_back, now.chased) / per_chase(gather.heads_back, gather.chased)
                                   : 0.0;
        const double clash_x = per_chase(gather.clashed, gather.chased) > 0
                                   ? per_chase(now.clashed, now.chased) / per_chase(gather.clashed, gather.chased)
                                   : 0.0;
        const bool pr2c = heads_x >= 1.2 && clash_x >= 2.0;
        std::printf("PR2c (P1452) por robo perseguido: cabezas «ya» × %.2f de «juntar» (>= 1,2), choques × %.2f (>= 2); "
                    "heridos por robo «ya» %.3f, «juntar» %.3f\n",
                    heads_x, clash_x, per_chase(now.wounds, now.chased), per_chase(gather.wounds, gather.chased));
        // PR2d (P1457): per chased theft, «ya» wounds >= 1.3 x «juntar».
        const double wounds_x = per_chase(gather.wounds, gather.chased) > 0
                                    ? per_chase(now.wounds, now.chased) / per_chase(gather.wounds, gather.chased)
                                    : 0.0;
        const bool pr2d = wounds_x >= 1.3;
        std::printf("PR2d (P1457) heridos por robo perseguido «ya» × %.2f de «juntar» (>= 1,3)\n", wounds_x);
        // RI5b (P1447): of the unheard thefts chased with «ya», caught with the trail lost <= 0.6 x with it.
        const double ri5b_lost = pct(now.caught_lost, now.chased_lost);
        const double ri5b_trail = pct(now.caught_trail, now.chased_trail);
        std::printf("RI5b aparte, persecuciones sin su caso: %lld (sin reclamación abierta al perseguir %lld), alcanzadas %lld\n",
                    static_cast<long long>(now.unmatched), static_cast<long long>(now.unmatched_no_claim),
                    static_cast<long long>(now.caught_unmatched));
        std::printf("RI5b (P1447) «ya» sin oírlos, todo junto (sin juzgar desde P1467): alcanzados con el rastro perdido %.1f %% de %lld "
                    "(con lluvia %.1f %% de %lld, en el río %.1f %% de %lld), con rastro %.1f %% de %lld (× %.2f)\n",
                    ri5b_lost, static_cast<long long>(now.chased_lost), pct(now.caught_rain, now.chased_rain),
                    static_cast<long long>(now.chased_rain), pct(now.caught_river, now.chased_river), static_cast<long long>(now.chased_river),
                    ri5b_trail, static_cast<long long>(now.chased_trail), ri5b_trail > 0 ? ri5b_lost / ri5b_trail : 0.0);
        // P1467: within each neighbour, weighted by its chases without trail (a neighbour without both sides does not count).
        double weighted = 0.0;
        std::int64_t weight = 0;
        std::printf("RI5b por vecino (sin rastro / con rastro):");
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            const std::array<std::int64_t, 4>& b = now.by_n[n];
            if (b[0] + b[2] == 0) continue;
            std::printf(" [%u] %.1f %% de %lld / %.1f %% de %lld", static_cast<unsigned>(n), pct(b[1], b[0]), static_cast<long long>(b[0]),
                        pct(b[3], b[2]), static_cast<long long>(b[2]));
            if (b[0] == 0 || b[2] == 0 || b[3] == 0) continue;
            weighted += static_cast<double>(b[0]) * (pct(b[1], b[0]) / pct(b[3], b[2]));
            weight += b[0];
        }
        const double ri5b_x = weight > 0 ? weighted / static_cast<double>(weight) : 0.0;
        std::printf("\nRI5b dentro de cada vecino, razón ponderada por los robos sin rastro: × %.2f (<= 0,6; %lld sin rastro con los dos lados)\n",
                    ri5b_x, static_cast<long long>(weight));
        const bool ri5b = weight > 0 && ri5b_x <= 0.6;
        // RI5c (P1467): the caught without trail inside the 95 % Wilson interval of the mean reach the stop promised.
        const WilsonShare ws = wilson(now.caught_lost, now.chased_lost);
        const double promised_pct = now.promised_n > 0 ? 100.0 * now.promised_lost / static_cast<double>(now.promised_n) : 0.0;
        const bool ri5c = now.promised_n > 0 && promised_pct >= ws.lo && promised_pct <= ws.hi;
        std::printf("RI5c (P1467) sin rastro: la parada prometía de media %.1f %% (%lld persecuciones); alcanzados %.1f %% (Wilson 95 %% %.1f–%.1f)\n",
                    promised_pct, static_cast<long long>(now.promised_n), ws.pct, ws.lo, ws.hi);
        {
            // Shown: with the trail too, and the promise by neighbour (if the stop already promises the gap, it is the mix).
            const WilsonShare wt = wilson(now.caught_trail_matched, now.promised_trail_n);
            std::printf("  con rastro: la parada prometía %.1f %% (%lld); alcanzados %.1f %% (%.1f–%.1f). Por vecino, lo prometido sin / con rastro:",
                        now.promised_trail_n > 0 ? 100.0 * now.promised_trail / static_cast<double>(now.promised_trail_n) : 0.0,
                        static_cast<long long>(now.promised_trail_n), wt.pct, wt.lo, wt.hi);
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                const std::array<std::int64_t, 2>& m = now.matched_by_n[n];
                if (m[0] == 0 || m[1] == 0) continue;
                std::printf(" [%u] %.1f / %.1f", static_cast<unsigned>(n), 100.0 * now.promised_by_n[n][0] / static_cast<double>(m[0]),
                            100.0 * now.promised_by_n[n][1] / static_cast<double>(m[1]));
            }
            std::printf("\n");
        }
        const bool short_sample = seeds < 150;  // P1468
        // NV1, NV2 (P1188): both runs (the thefts heard keep their default, mostly «ya»).
        const std::int64_t outs = now.night_out + gather.night_out;
        const std::int64_t watched = now.night_watched + gather.night_watched;
        const std::int64_t twice = now.night_twice + gather.night_twice;
        std::printf("NV1/NV2 (P1188) salidas de noche tras un robo oído: %lld; al alba, el descanso de una noche en vela en %lld "
                    "(%.1f %%); perdieron también la noche siguiente %lld; descanso medio al alba de la partida %.1f y al siguiente %.1f\n",
                    static_cast<long long>(outs), static_cast<long long>(watched), pct(watched, outs), static_cast<long long>(twice),
                    outs > 0 ? (now.dawn1 + gather.dawn1) / static_cast<double>(outs) : 0.0,
                    outs > 0 ? (now.dawn2 + gather.dawn2) / static_cast<double>(outs) : 0.0);
        const bool nv1 = outs > 0 && watched == outs;
        const bool nv2 = twice == 0;
        ok = ok && nv1 && nv2;
        if (check) {
            std::printf("NV1 al alba de la partida, una noche en vela (100 %%): %s\n", nv1 ? "cumple" : "NO CUMPLE");
            std::printf("NV2 nadie pierde dos noches por una salida (0): %s\n", nv2 ? "cumple" : "NO CUMPLE");
            std::printf("PR1 «ya» alcanza >= 1,5 × «juntar»: %s\n", pr1 ? "cumple" : "NO CUMPLE");
            std::printf("PR2 «juntar» recupera sin choque >= 1,5 × «ya» (× %.2f, P1181; sin juzgar desde P1452): %s\n",
                        k_now > 0 ? k_gather / k_now : 0.0, pr2 ? "cumpliría" : "no cumpliría");
            std::printf("PR2c por robo perseguido, cabezas «ya» >= 1,2 × y choques >= 2 × «juntar» (P1452): %s\n",
                        short_sample && !pr2c ? "AVISO (muestra corta)" : pr2c ? "cumple" : "NO CUMPLE");
            if (short_sample) std::printf("AVISO de muestra corta (P1468): %lld partidas, menos de 150; las cifras sin veredicto de PR2c, RI5b y RI5c\n",
                                          static_cast<long long>(seeds));
            std::printf("RI5b alcanzados sin rastro <= 0,6 × con rastro, dentro de cada vecino (P1467): %s\n",
                        short_sample ? "AVISO (muestra corta)" : ri5b ? "cumple" : "NO CUMPLE");
            std::printf("RI5c lo alcanzado sin rastro cae en lo que promete la parada (P1467): %s\n",
                        short_sample ? "AVISO (muestra corta)" : ri5c ? "cumple" : "NO CUMPLE");
            std::printf("PR2d heridos por robo «ya» >= 1,3 × «juntar» (P1457): %s\n", pr2d ? "cumple" : "NO CUMPLE");
            std::printf("PR2b vuelven sin nada, «ya» >= 1,5 × «juntar» (× %.2f, P1185): %s\n",
                        e_gather > 0 ? e_now / e_gather : 0.0, pr2b ? "cumple" : "NO CUMPLE");
        }
        ok = ok && pr1 && pr2b && pr2d && (short_sample || (pr2c && ri5b && ri5c));
    }
    return check && !ok ? 1 : 0;
}

}  // namespace

// W15 (ADR 0063 §16.2.4, §16.6): the text of El común played with «seguir
// hasta aviso» and the neighbours on, as galsim_texto: the stops by a theft
// against the thefts to chase (a party prepared). One per theft (P1476: the
// joint stop of a night with two counts two); never more than two.
int run_w15(std::int64_t seeds, std::int32_t years, bool check, bool raid) {
    std::int64_t nights = 0;
    std::int64_t stops = 0;
    std::int64_t worst = 0;  // the most stops of one game over its theft nights
    std::int64_t unmatched = 0;  // games where stops != nights
    std::vector<double> fights;  // CT-W1 (P1448): stops by a revenge or one of ours hurt, per year of each game
    std::int64_t case_stops = 0;  // P1441: stops by what is known of a theft
    std::int64_t cases = 0;
    std::int64_t case_over = 0;   // games with more case stops than cases
    std::int64_t raids_stops = 0;  // P1532: stops by a party gone to their castro
    std::vector<double> war_stops;  // CT-W1 with the 804 (P1532): fights and raids, per year of each game
    std::array<std::int64_t, 3> raid_trust{};  // P1598: the 804s back with the cattle, with ours wounded, back with nothing
    for (std::int64_t s = 1; s <= seeds; ++s) {
        galsim::text::GameOptions o;
        o.seed = static_cast<std::uint64_t>(s);
        o.data_dir = g_data;
        o.founding.neighbours = true;
        std::string error;
        std::unique_ptr<galsim::text::TextGame> game = galsim::text::TextGame::create(o, error);
        if (game == nullptr) {
            std::fprintf(stderr, "semilla %lld: %s\n", static_cast<long long>(s), error.c_str());
            return 1;
        }
        std::ostringstream sink;
        const std::int64_t start = game->world().days_elapsed();
        const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
        for (int guard = 0; guard < 100000 && game->world().days_elapsed() < end; ++guard) {
            sink.str({});
            (void)game->execute("seguir hasta aviso", sink);
            // P1532 (§21.25.3): «siempre a su castro», each case it can go to, at the first stop it can.
            if (!raid) continue;
            const ConflictSystem* cs = game->conflicts_for_test();
            const std::int64_t today = game->world().days_elapsed();
            for (const TheftCase& k : cs->theft_cases()) {
                if (k.day <= start || cs->raid_block(game->world(), k, today + 1) != theft_code::kRaidCan) continue;
                sink.str({});
                (void)game->execute("ir-a-por " + std::to_string(k.number), sink);
            }
        }
        if (raid) {
            // P1598: the trust of the 804s you gave (causes 18, 19 and 24 of the event 48).
            for (const Event& e : game->world().events().between(start + 1, game->world().days_elapsed())) {
                if (e.kind != event_kind::kPrestigeSpent) continue;
                const std::uint32_t cause = event_kind::prestige_cause(e.value);
                if (cause == prestige_code::kRaidBack) ++raid_trust[0];
                if (cause == prestige_code::kRaidWounded) ++raid_trust[1];
                if (cause == prestige_code::kRaidFailed) ++raid_trust[2];
            }
            raids_stops += game->stats().raid_stops;
            war_stops.push_back(static_cast<double>(game->stats().fight_stops + game->stats().raid_stops) / static_cast<double>(years));
        }
        std::vector<std::int64_t> days;
        for (const Event& e : game->world().events().between(start + 1, game->world().days_elapsed())) {
            if (e.kind != event_kind::kCattleTheft || e.subject == 0) continue;
            if (TheftValue::unpack(e.value).heads() <= 0) continue;
            // P1411: kept in the enclosure, nothing to chase (no stop).
            bool kept = false;
            const std::span<const Event> log = game->world().events().events();
            for (std::size_t i = static_cast<std::size_t>(&e - log.data()) + 1; i < log.size() && log[i].day == e.day; ++i) {
                if (log[i].kind != event_kind::kPenTheft || log[i].subject != e.subject || log[i].object != e.object) continue;
                const std::uint8_t outcome = chase_code::pen_outcome_of(log[i].value);
                kept = outcome == chase_code::kPenFled;
                for (std::size_t j = i + 1; outcome == chase_code::kPenFight && j < log.size() && log[j].day == e.day; ++j) {
                    if (log[j].kind == event_kind::kClash && log[j].object == e.object) {
                        kept = chase_code::clash_yielded_of(log[j].value) == chase_code::kTheirsYield;
                        break;
                    }
                }
                break;
            }
            if (kept) continue;
            days.push_back(e.day);  // P1476: a joint stop of two thefts counts one per theft
        }
        const auto n = static_cast<std::int64_t>(days.size());
        nights += n;
        stops += game->stats().theft_stops;
        if (game->stats().theft_stops != n) ++unmatched;
        if (n > 0) worst = std::max(worst, (game->stats().theft_stops + n - 1) / n);
        fights.push_back(static_cast<double>(game->stats().fight_stops) / static_cast<double>(years));
        std::int64_t game_cases = 0;
        for (const TheftCase& k : game->conflicts_for_test()->theft_cases()) game_cases += k.day > start ? 1 : 0;
        cases += game_cases;
        case_stops += game->stats().case_stops;
        case_over += game->stats().case_stops > game_cases ? 1 : 0;
    }
    std::sort(fights.begin(), fights.end());
    double fight_mean = 0.0;
    for (const double f : fights) fight_mean += f;
    fight_mean = fights.empty() ? 0.0 : fight_mean / static_cast<double>(fights.size());
    const double fight_p90 = fights.empty() ? 0.0 : fights[std::min(fights.size() - 1, fights.size() * 9 / 10)];
    std::printf("CT-W1 (P1448) paradas por un anuncio de venganza o un herido grave o muerto nuestro: media %.2f al año (<= 1), "
                "percentil 90 %.2f (<= 2)\n", fight_mean, fight_p90);
    std::printf("P1441 paradas por lo que se sabe de un robo: %lld de %lld robos (%.2f por robo; partidas con más paradas que robos: %lld)\n",
                static_cast<long long>(case_stops), static_cast<long long>(cases),
                cases > 0 ? static_cast<double>(case_stops) / static_cast<double>(cases) : 0.0, static_cast<long long>(case_over));
    if (raid) {
        double war_mean = 0.0;
        for (const double f : war_stops) war_mean += f;
        war_mean = war_stops.empty() ? 0.0 : war_mean / static_cast<double>(war_stops.size());
        std::printf("CT-W1 con la 804 (P1532, «siempre a su castro», sin juzgar): paradas de guerra (venganza, herido y la ida a su castro) "
                    "media %.2f al año (meta <= 1,5); de la ida, %lld en total\n",
                    war_mean, static_cast<long long>(raids_stops));
        std::printf("  la confianza de las 804 (P1495, P1598, sin juzgar): vuelve el ganado (+5 a la casa) %lld, heridos nuestros (-2 a las demás) %lld, "
                    "vuelven sin nada (-2 a la casa) %lld, en %lld partidas de %d años\n",
                    static_cast<long long>(raid_trust[0]), static_cast<long long>(raid_trust[1]), static_cast<long long>(raid_trust[2]),
                    static_cast<long long>(seeds), years);
    }
    const bool ctw1 = fight_mean <= 1.0 && fight_p90 <= 2.0;
    if (check) {
        std::printf("CT-W1 media <= 1 al año y percentil 90 <= 2: %s\n", ctw1 ? "cumple" : "NO CUMPLE");
        std::printf("RI6 del texto, como mucho una parada por robo: %s\n", case_over == 0 ? "cumple" : "NO CUMPLE");
    }
    const double per = nights > 0 ? static_cast<double>(stops) / static_cast<double>(nights) : 0.0;
    std::printf("W15 (texto, El común, «seguir hasta aviso», %lld partidas de %d años): %lld robos que perseguir, "
                "%lld paradas por robo (%.2f por robo; partidas donde no cuadra: %lld; la peor, %lld por robo)\n",
                static_cast<long long>(seeds), years, static_cast<long long>(nights), static_cast<long long>(stops), per,
                static_cast<long long>(unmatched), static_cast<long long>(worst));
    const bool ok = nights > 0 && stops == nights && worst <= 2 && ctw1 && case_over == 0;
    if (check) std::printf("W15 cortes por robo (1 por robo, <= 2): %s\n", stops == nights && worst <= 2 ? "cumple" : "NO CUMPLE");
    return check && !ok ? 1 : 0;
}

// RP2 (0085 §3, conflictos.md §17.9; P1410): an automated player who answers
// every theft «dejarlos ir» or «ir tras ellos» (order 803). Of the thieves who
// drop the cattle: how many end known (caught running), and our wounded.
struct Rp2 {
    std::int64_t dropped = 0;
    std::int64_t known = 0;
    std::int64_t not_reached = 0;  // P1430: «ir tras ellos» that never reached them
    std::int64_t wounded = 0;  // ours, in the clashes of those days
    std::int64_t clashes = 0;
};

bool play_rp2(std::uint64_t seed, std::int32_t years, std::int64_t answer, Rp2& r) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || setup.conflicts == nullptr || !setup.conflicts->defence_on()) return false;
    World& world = *setup.world;
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    while (world.days_elapsed() < end) {
        for (const Chase& ch : setup.conflicts->chases()) {
            if (ch.theft_day != world.days_elapsed() || !ch.can) continue;
            OrderRequest o;
            o.day = world.days_elapsed() + 1;
            o.kind = order_kind::kEncounter;
            o.target = ch.house;
            o.params[0] = answer;
            (void)world.submit_order(o);
        }
        world.step_days(1);
    }
    for (const Event& e : world.events().between(start + 1, end)) {
        if (e.kind != event_kind::kThievesChoice || chase_code::choice_of(e.value) != chase_code::kTheyDrop) continue;
        ++r.dropped;
        r.known += chase_code::choice_after_of(e.value) == chase_code::kAfterCaught ? 1 : 0;
        r.not_reached += chase_code::choice_after_of(e.value) == chase_code::kAfterNotReached ? 1 : 0;
        for (const Event& f : world.events().between(e.day, e.day)) {
            if (f.kind != event_kind::kClash || f.subject != e.subject) continue;
            ++r.clashes;
            r.wounded += chase_code::clash_ours_of(f.value);
        }
    }
    return true;
}

int run_rp2(std::int64_t seeds, std::int32_t years, bool check) {
    Rp2 run;
    Rp2 after;
    for (std::int64_t s = 1; s <= seeds; ++s) {
        if (!play_rp2(static_cast<std::uint64_t>(s), years, chase_code::kLetRun, run)) return 2;
        if (!play_rp2(static_cast<std::uint64_t>(s), years, chase_code::kGoAfter, after)) return 2;
    }
    const auto per = [](std::int64_t a, std::int64_t b) { return b > 0 ? static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    std::printf("RP2 (%lld partidas de %d años, todos los robos): «dejarlos ir» sueltan %lld, sabidos al cogerlos %lld, choques %lld, "
                "heridos nuestros %lld (%.3f por robo soltado) · «ir tras ellos» sueltan %lld, sabidos %lld (%.1f %%), choques %lld, "
                "heridos nuestros %lld (%.3f por robo soltado)\n",
                static_cast<long long>(seeds), years, static_cast<long long>(run.dropped), static_cast<long long>(run.known),
                static_cast<long long>(run.clashes), static_cast<long long>(run.wounded), per(run.wounded, run.dropped),
                static_cast<long long>(after.dropped), static_cast<long long>(after.known), 100.0 * per(after.known, after.dropped),
                static_cast<long long>(after.clashes), static_cast<long long>(after.wounded), per(after.wounded, after.dropped));
    // «Ir tras ellos» knows who it was >= 2 x and has >= 1.5 x wounded (with «dejarlos ir» both 0: any > 0).
    const bool knows = after.known > 0 && after.known >= 2 * run.known;
    const bool hurts = per(after.wounded, after.dropped) >= 1.5 * per(run.wounded, run.dropped) && after.wounded > 0;
    if (check) std::printf("RP2 «ir tras ellos» sabe quién fue >= 2 × y tiene >= 1,5 × heridos: %s\n", knows && hurts ? "cumple" : "NO CUMPLE");
    // RP2b (P1430): of the «ir tras ellos», known 50-70 % and 0.08-0.2 wounded of ours each.
    const double known_pct = 100.0 * per(after.known, after.dropped);
    const double wounded_each = per(after.wounded, after.dropped);
    std::printf("RP2b «ir tras ellos»: no los alcanzan %lld de %lld (%.1f %%), sabe quién fue %.1f %% (50–70), heridos nuestros %.3f por vez (0,08–0,2)\n",
                static_cast<long long>(after.not_reached), static_cast<long long>(after.dropped), 100.0 * per(after.not_reached, after.dropped),
                known_pct, wounded_each);
    const bool rp2b = known_pct >= 50 && known_pct <= 70 && wounded_each >= 0.08 && wounded_each <= 0.2;
    if (check) std::printf("RP2b sabe 50–70 %% y 0,08–0,2 heridos por vez: %s\n", rp2b ? "cumple" : "NO CUMPLE");
    return check && !(knows && hurts && rp2b) ? 1 : 0;
}

// RI4 (0085 §3, conflictos.md §17.5): an automated player who accuses the
// first suspect (the castro with the most weight) of every theft not known,
// against one who never accuses (only with proof). Heads back (cattle x3), the
// false accusations and our fame before the castros at the end.
struct Ri4 {
    std::int64_t stolen = 0;
    std::int64_t back = 0;
    std::int64_t accused = 0;
    std::int64_t falsely = 0;
    std::int64_t against_us = 0;  // insults conflicts opened against us
    std::int64_t fame = 0;
    std::int64_t castros = 0;
    // P1429: our fame before each castro, day by day, and the false accusations (day, castro).
    std::vector<std::array<std::int32_t, neighbour_code::kCount>> fame_days;
    std::vector<std::pair<std::int64_t, std::uint8_t>> false_at;
    // RI9 (P1443): who went to ask, in the thief's castro and in another.
    std::int64_t ask_guilty = 0;
    std::int64_t ask_guilty_seen = 0;
    std::int64_t ask_guilty_clean = 0;
    std::int64_t ask_innocent = 0;
    std::int64_t ask_innocent_clean = 0;
    std::int64_t thefts = 0;  // RI4c (P1456): the thefts against us (cases) in the game
    std::int64_t ceded = 0;   // RI4c: accusations that got half back
    std::int64_t early = 0;   // RI4c: accusations within cede_pronto_dias
    std::int64_t back30 = 0;  // P1466: back within 30 days of the theft (cattle x3; events 55 «returned»)
    std::int64_t distrust = 0;     // RI12, RI13: the distrust of the castros towards us, summed day by day
    std::int64_t distrust_n = 0;   // ... castro-days
    std::int64_t shown = 0;        // RI12: asked to show their herd (826)
    std::int64_t refused = 0;      // ... and refused
};

// RI4: `mode` 0 «solo con prueba», 1 «acusa a la primera»; RI9 (P1443): 2
// «pregunta una vez en el más sospechoso» (and accuses only with proof);
// RI12 (P1461): 3 «V», asks the most suspected castro to show its herd; if it
// refuses, accuses it; if it is clean, goes on to the next.
bool play_ri4(std::uint64_t seed, std::int32_t years, int mode, Ri4& r) {
    const bool accuse = mode == 1;
    r.fame_days.clear();
    r.false_at.clear();
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || setup.conflicts == nullptr || !setup.conflicts->defence_on()) return false;
    World& world = *setup.world;
    const NeighbourData& nd = setup.neighbours->neighbours();
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    while (world.days_elapsed() < end) {
        if (accuse) {
            for (const TheftCase& k : setup.conflicts->theft_cases()) {
                if (k.phase != theft_code::kOpen || k.state != theft_code::kSuspected || k.ordered || k.day + 2 > world.days_elapsed()) continue;
                std::uint8_t best = conflict_value::kNoNeighbour;
                for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                    if ((k.suspects & (1U << n)) == 0 || k.weight[n] == 0 || (k.accused & (1U << n)) != 0) continue;
                    if (nd.neighbours[n].kind == neighbour_code::kGroup) continue;
                    if (best == conflict_value::kNoNeighbour || k.weight[n] > k.weight[best]) best = n;
                }
                if (best == conflict_value::kNoNeighbour) continue;
                OrderRequest o;
                o.day = world.days_elapsed() + 1;
                o.kind = order_kind::kAccuse;
                o.target = k.house;
                o.params[0] = best;
                o.params[1] = k.number;
                (void)world.submit_order(o);
            }
        }
        if (mode == 2) {
            const std::span<const Person> all = world.people().all();
            for (const TheftCase& k : setup.conflicts->theft_cases()) {
                if (k.phase != theft_code::kOpen || k.state != theft_code::kSuspected || k.ordered || k.day + 2 > world.days_elapsed()) continue;
                std::uint8_t best = conflict_value::kNoNeighbour;
                for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                    if ((k.suspects & (1U << n)) == 0 || k.weight[n] == 0 || nd.neighbours[n].kind == neighbour_code::kGroup) continue;
                    if (best == conflict_value::kNoNeighbour || k.weight[n] > k.weight[best]) best = n;
                }
                if (best == conflict_value::kNoNeighbour) continue;
                // Who goes: the oldest adult of the castro under 50 (anyone the order takes).
                PersonId who = kNobody;
                for (const PersonId id : world.people().living()) {
                    const Person& p = all[id - 1];
                    const std::int64_t age = People::age_years(p, world.days_elapsed());
                    if (p.home == setup.founded && age >= 18 && age < 50) {
                        who = id;
                        break;
                    }
                }
                if (who == kNobody) continue;
                OrderRequest o;
                o.day = world.days_elapsed() + 1;
                o.kind = order_kind::kAskAround;
                o.target = who;
                o.params[0] = best;
                o.params[1] = k.number;
                (void)world.submit_order(o);
            }
        }
        if (mode == 3) {
            for (const TheftCase& k : setup.conflicts->theft_cases()) {
                if (k.phase != theft_code::kOpen || k.state != theft_code::kSuspected || k.day + 2 > world.days_elapsed()) continue;
                std::uint8_t best = conflict_value::kNoNeighbour;
                for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                    if ((k.suspects & (1U << n)) == 0 || k.weight[n] == 0 || (k.accused & (1U << n)) != 0) continue;
                    if (nd.neighbours[n].kind == neighbour_code::kGroup) continue;
                    if (best == conflict_value::kNoNeighbour || k.weight[n] > k.weight[best]) best = n;
                }
                if (best == conflict_value::kNoNeighbour) continue;
                OrderRequest o;
                o.day = world.days_elapsed() + 1;
                o.target = k.house;
                if ((k.shown & (1U << best)) == 0) {
                    o.kind = order_kind::kAskNeighbour;
                    o.params[0] = theft_code::kAskShowHerd;
                    o.params[1] = best;
                    o.params[2] = k.number;
                } else if (ConflictSystem::refused_to_show(k, best)) {
                    o.kind = order_kind::kAccuse;
                    o.params[0] = best;
                    o.params[1] = k.number;
                } else {
                    continue;
                }
                (void)world.submit_order(o);
            }
        }
        world.step_days(1);
        std::array<std::int32_t, neighbour_code::kCount> today{};
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            today[n] = setup.neighbours->state(n).fame;
            if (nd.neighbours[n].kind == neighbour_code::kGroup || !setup.neighbours->exists(world, n, world.date().year)) continue;
            r.distrust += setup.conflicts->distrust_us(n);
            ++r.distrust_n;
        }
        r.fame_days.push_back(today);
    }
    for (const Conflict& c : setup.conflicts->conflicts()) {
        if (c.opened <= start) continue;
        if (c.cause == conflict_code::kCauseTheft && c.house != kNobody && c.ours_complain) {
            const std::array<std::int32_t, food_code::kSpecies> st = c.stolen();
            r.stolen += 3 * st[food_code::kCattle] + st[food_code::kSheep] + st[food_code::kGoat];
            r.back += 3 * c.returned[food_code::kCattle] + c.returned[food_code::kSheep] + c.returned[food_code::kGoat];
        }
    }
    for (const TheftCase& k : setup.conflicts->theft_cases()) r.thefts += k.day > start ? 1 : 0;
    for (const Event& e : world.events().between(start + 1, end)) {
        // P1466: what came back within 30 days of the theft (the claim opens the morning after).
        if (e.kind == event_kind::kCompensationPaid && ((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF) == conflict_value::kReturned) {
            const std::uint64_t cid = static_cast<std::uint64_t>(e.value) >> 48;
            for (const Conflict& c : setup.conflicts->conflicts()) {
                if ((c.id & 0xFFFF) != cid || c.cause != conflict_code::kCauseTheft || c.house == kNobody || !c.ours_complain ||
                    c.opened <= start) {
                    continue;
                }
                if (e.day <= c.opened - 1 + 30) {
                    for (std::size_t sp = 0; sp < 3; ++sp) {
                        const std::int64_t n = static_cast<std::int64_t>((static_cast<std::uint64_t>(e.value) >> (8 * sp)) & 0xFF);
                        r.back30 += sp == food_code::kCattle ? 3 * n : n;
                    }
                }
                break;
            }
        }
        if (e.kind == event_kind::kShowHerd) {
            ++r.shown;
            r.refused += theft_code::act_of(e.value) == theft_code::kRefused ? 1 : 0;
        }
        if (e.kind == event_kind::kAskBack) {
            const std::uint32_t n = theft_code::number_of(e.value);
            const TheftCase* k = setup.conflicts->theft_case(n);
            if (k == nullptr) continue;
            const std::uint8_t answer = theft_code::act_of(e.value);
            if (e.object == k->thief) {
                ++r.ask_guilty;
                r.ask_guilty_seen += answer == theft_code::kAskSeen ? 1 : 0;
                r.ask_guilty_clean += answer == theft_code::kAskNoNew ? 1 : 0;
            } else {
                ++r.ask_innocent;
                r.ask_innocent_clean += answer == theft_code::kAskNoNew ? 1 : 0;
            }
        }
        if (e.kind != event_kind::kAccusation) continue;
        ++r.accused;
        r.ceded += theft_code::act_of(e.value) == theft_code::kCeded ? 1 : 0;
        if (const TheftCase* k = setup.conflicts->theft_case(theft_code::number_of(e.value)); k != nullptr) {
            r.early += setup.conflicts->early_accusation(*k, e.day) ? 1 : 0;
        }
        r.falsely += theft_code::act_of(e.value) == theft_code::kFalse ? 1 : 0;
        if (theft_code::act_of(e.value) == theft_code::kFalse) r.false_at.emplace_back(e.day - start, static_cast<std::uint8_t>(e.object));
        for (const Event& f : world.events().between(e.day, e.day)) {
            // The neighbour complains (its code + 1 in bits 48-55; the object is our house).
            r.against_us += f.kind == event_kind::kConflictOpened &&
                                    ((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) == conflict_code::kCauseInsults &&
                                    ((static_cast<std::uint64_t>(f.value) >> 48) & 0xFF) == static_cast<std::uint64_t>(e.object) + 1
                                ? 1
                                : 0;
        }
    }
    for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
        if (nd.neighbours[n].kind == neighbour_code::kGroup) continue;
        r.fame += setup.neighbours->state(n).fame;
        ++r.castros;
    }
    return true;
}

int run_ri4(std::int64_t seeds, std::int32_t years, bool check) {
    Ri4 proof;
    Ri4 first;
    Ri4 ask;
    Ri4 view;  // RI12 (P1461): «V»
    // P1429: the fame before the castro accused in false, the 365 days after,
    // against the same castro and days of the same seed «solo con prueba».
    std::int64_t fame_first = 0;
    std::int64_t fame_proof = 0;
    std::int64_t fame_days = 0;
    for (std::int64_t s = 1; s <= seeds; ++s) {
        if (!play_ri4(static_cast<std::uint64_t>(s), years, 0, proof)) return 2;
        if (!play_ri4(static_cast<std::uint64_t>(s), years, 1, first)) return 2;
        if (!play_ri4(static_cast<std::uint64_t>(s), years, 2, ask)) return 2;
        if (!play_ri4(static_cast<std::uint64_t>(s), years, 3, view)) return 2;
        for (const auto& [day, n] : first.false_at) {
            for (std::int64_t d = std::max<std::int64_t>(0, day - 1); d < day - 1 + kDaysPerYear; ++d) {
                if (d >= static_cast<std::int64_t>(first.fame_days.size()) || d >= static_cast<std::int64_t>(proof.fame_days.size())) break;
                fame_first += first.fame_days[static_cast<std::size_t>(d)][n];
                fame_proof += proof.fame_days[static_cast<std::size_t>(d)][n];
                ++fame_days;
            }
        }
    }
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const auto mean = [](std::int64_t a, std::int64_t b) { return b > 0 ? static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    std::printf("RI4 (%lld partidas de %d años): «solo con prueba» recupera %.1f %% de lo robado, acusa %lld (en falso %lld), "
                "conflictos por acusar %lld, fama media %.1f · «acusa a la primera» recupera %.1f %%, acusa %lld (en falso %lld), "
                "conflictos por acusar %lld, fama media %.1f\n",
                static_cast<long long>(seeds), years, pct(proof.back, proof.stolen), static_cast<long long>(proof.accused),
                static_cast<long long>(proof.falsely), static_cast<long long>(proof.against_us), mean(proof.fame, proof.castros),
                pct(first.back, first.stolen), static_cast<long long>(first.accused), static_cast<long long>(first.falsely),
                static_cast<long long>(first.against_us), mean(first.fame, first.castros));
    const double year_first = mean(fame_first, fame_days);
    const double year_proof = mean(fame_proof, fame_days);
    std::printf("RI4 fama ante el acusado en falso los 365 días siguientes: %.1f «acusa a la primera» frente a %.1f «solo con prueba» "
                "(%.1f puntos menos; >= 8, P1429), en %lld días\n",
                year_first, year_proof, year_proof - year_first, static_cast<long long>(fame_days));
    // Neither dominates (P1429): accusing recovers more but opens >= 2 x
    // conflicts against us and the fame the year after a false accusation is
    // >= 8 points lower.
    const bool more = pct(first.back, first.stolen) > pct(proof.back, proof.stolen);
    const bool costs = first.against_us >= 2 * std::max<std::int64_t>(1, proof.against_us) && fame_days > 0 &&
                       year_proof - year_first >= 8.0;
    if (check) std::printf("RI4 ninguno domina (acusar recupera más y cuesta >= 2 × conflictos y >= 8 de fama el año siguiente): %s\n", more && costs ? "cumple" : "NO CUMPLE");
    // RI9 (P1443): asking once in the most suspected castro.
    const double seen = pct(ask.ask_guilty_seen, ask.ask_guilty);
    const double clean_innocent = pct(ask.ask_innocent_clean, ask.ask_innocent);
    const double clean_guilty = pct(ask.ask_guilty_clean, ask.ask_guilty);
    std::printf("RI9 (P1443) «pregunta una vez en el más sospechoso»: en el culpable %lld, res vista %.1f %% (15–35), «no ha entrado» %.1f %% "
                "(<= 20); en el inocente %lld, «no ha entrado» %.1f %% (25–45)\n",
                static_cast<long long>(ask.ask_guilty), seen, clean_guilty, static_cast<long long>(ask.ask_innocent), clean_innocent);
    std::printf("RI9 junto a RI4 (sin juzgar): «pregunta» recupera %.1f %% y abre %lld conflictos por acusar; «acusa a la primera» %.1f %% y %lld\n",
                pct(ask.back, ask.stolen), static_cast<long long>(ask.against_us), pct(first.back, first.stolen),
                static_cast<long long>(first.against_us));
    // P1469 (§21.16.1): accusing blind is dominated on purpose; informative only.
    if (pct(ask.back, ask.stolen) > pct(first.back, first.stolen) && ask.against_us < first.against_us) {
        std::printf("  (informativo, P1469) preguntar domina a acusar a la primera: acusar a ciegas está dominado a propósito\n");
    }
    const bool ri9 = ask.ask_guilty > 0 && ask.ask_innocent > 0 && seen >= 15 && seen <= 35 && clean_guilty <= 20 &&
                     clean_innocent >= 25 && clean_innocent <= 45;
    if (check) std::printf("RI9 preguntar responde (P1443): %s\n", ri9 ? "cumple" : "NO CUMPLE");
    // RI4c (P1456, P1466, P1469 §21.16.1): the quick way with a head, «V»
    // (one day), gets back >= 3 points more than asking once within 30 days
    // of the theft. «acusa a la primera» against «pregunta» is shown without
    // a verdict; RI4d, what came back at the end (accusing never 2 points below).
    const double gain = pct(view.back30, view.stolen) - pct(ask.back30, ask.stolen);
    const double blind_gain = pct(first.back30, first.stolen) - pct(ask.back30, ask.stolen);
    const double end_gap = pct(first.back, first.stolen) - pct(ask.back, ask.stolen);
    const std::int64_t days_out = ask.ask_guilty + ask.ask_innocent;
    std::printf("RI4c en 30 días «V» %.1f %% frente a «pregunta una vez» %.1f %% (%+.1f puntos; >= 3); «pregunta», persona-días fuera "
                "%lld en %lld robos (%.2f por robo, sin juzgar)\n",
                pct(view.back30, view.stolen), pct(ask.back30, ask.stolen), gain, static_cast<long long>(days_out),
                static_cast<long long>(ask.thefts), ask.thefts > 0 ? static_cast<double>(days_out) / static_cast<double>(ask.thefts) : 0.0);
    std::printf("RI4c informativo (P1469): en 30 días «acusa a la primera» %.1f %% frente a «pregunta una vez» %.1f %% (%+.1f puntos); "
                "«acusa a la primera»: %lld acusaciones, %lld pronto, %lld ceden\n",
                pct(first.back30, first.stolen), pct(ask.back30, ask.stolen), blind_gain, static_cast<long long>(first.accused),
                static_cast<long long>(first.early), static_cast<long long>(first.ceded));
    std::printf("RI4d al final «acusa a la primera» %.1f %% frente a «pregunta una vez» %.1f %% (%+.1f puntos; >= -2)\n",
                pct(first.back, first.stolen), pct(ask.back, ask.stolen), end_gap);
    const bool ri4c = view.stolen > 0 && ask.stolen > 0 && gain >= 3.0;
    const bool ri4d = end_gap >= -2.0;
    if (check) std::printf("RI4c «V» recupera en 30 días >= 3 puntos más que preguntar (P1469): %s\n", ri4c ? "cumple" : "NO CUMPLE");
    if (check) std::printf("RI4d acusar no queda más de 2 puntos por debajo de preguntar al final (P1466): %s\n", ri4d ? "cumple" : "NO CUMPLE");
    // RI12 (P1461, P1470): «V» recovers >= «acusa» - 1 point and opens <= 0.6 x
    // its insults; RI12b, its mean distrust is not below that of «acusa».
    const double dist_first = mean(first.distrust, first.distrust_n);
    const double dist_view = mean(view.distrust, view.distrust_n);
    const double dist_ask = mean(ask.distrust, ask.distrust_n);
    std::printf("RI12 (P1461) «V» (pide ver el ganado al más sospechoso; si se niega, lo acusa): recupera %.1f %% (en 30 días %.1f %%), "
                "%lld injurias contra nosotros, pide ver %lld (se niegan %lld), acusa %lld (ceden %lld, en falso %lld) · «acusa a la "
                "primera» %.1f %% y %lld injurias · recelo medio de los castros: «V» %.2f, «acusa» %.2f, «pregunta» %.2f (sin juzgar)\n",
                pct(view.back, view.stolen), pct(view.back30, view.stolen), static_cast<long long>(view.against_us),
                static_cast<long long>(view.shown), static_cast<long long>(view.refused), static_cast<long long>(view.accused),
                static_cast<long long>(view.ceded), static_cast<long long>(view.falsely), pct(first.back, first.stolen),
                static_cast<long long>(first.against_us), dist_view, dist_first, dist_ask);
    const bool ri12 = pct(view.back, view.stolen) >= pct(first.back, first.stolen) - 1.0 &&
                      5 * view.against_us <= 3 * first.against_us;
    const bool ri12b = view.distrust_n > 0 && first.distrust_n > 0 && dist_view >= dist_first;
    if (check) std::printf("RI12 «V» recupera >= «acusa» - 1 y abre <= 0,6 × sus injurias (P1461, P1470): %s (%.2f ×)\n",
                           ri12 ? "cumple" : "NO CUMPLE",
                           first.against_us > 0 ? static_cast<double>(view.against_us) / static_cast<double>(first.against_us) : 0.0);
    if (check) std::printf("RI12b el recelo de «V» no baja del de «acusa» (%.2f >= %.2f, P1470): %s\n", dist_view, dist_first,
                           ri12b ? "cumple" : "NO CUMPLE");
    // RI13 (P1466): among «acusa», «V» and «pregunta» none is as good or better in
    // all four at once (back at the end, back in 30 days, insults, distrust); ±1
    // point or ±5 % is a tie.
    struct Axis {
        double a, v, q;
        bool low;  // lower is better
        bool points;  // ±1 point; else ±5 %
    };
    const Axis axes[] = {{pct(first.back, first.stolen), pct(view.back, view.stolen), pct(ask.back, ask.stolen), false, true},
                         {pct(first.back30, first.stolen), pct(view.back30, view.stolen), pct(ask.back30, ask.stolen), false, true},
                         {static_cast<double>(first.against_us), static_cast<double>(view.against_us), static_cast<double>(ask.against_us), true, false},
                         {dist_first, dist_view, dist_ask, true, false}};
    // as_good(x, y): x is as good as y or better on that axis (a tie counts).
    const auto as_good = [](const Axis& ax, double x, double y) {
        const double tie = ax.points ? 1.0 : 0.05 * std::max(std::abs(x), std::abs(y));
        return ax.low ? x <= y + tie : x >= y - tie;
    };
    const auto dominates = [&](int who) {
        for (const Axis& ax : axes) {
            const double me = who == 0 ? ax.a : who == 1 ? ax.v : ax.q;
            for (int other = 0; other < 3; ++other) {
                if (other == who) continue;
                if (!as_good(ax, me, other == 0 ? ax.a : other == 1 ? ax.v : ax.q)) return false;
            }
        }
        return true;
    };
    const char* names[] = {"«acusa»", "«V»", "«pregunta»"};
    bool ri13 = true;
    for (int who = 0; who < 3; ++who) {
        if (dominates(who)) {
            std::printf("RI13: %s gana o empata en todo a la vez\n", names[who]);
            ri13 = false;
        }
    }
    if (check) std::printf("RI13 ninguno de los tres domina (P1466): %s\n", ri13 ? "cumple" : "NO CUMPLE");
    return check && !(more && costs && ri9 && ri4c && ri4d && ri12 && ri12b && ri13) ? 1 : 0;
}

// RP3 (0085 §3, conflictos.md §17.3.3; P1412, P1433; measured as P1492-P1493,
// ADR 0063 §21.24.2): an automated player who sends every known theft of a
// castro of scale B to their castro (order 804, as soon as it can), against
// one who always claims (M1-M3). The house alone never goes in either (the
// policy is the player's). Compared per theft the party went to («siempre a
// su castro») against per theft one could go to («siempre reclamar»), from the
// day one could go and in the theft's conflict and those born of it (by
// root): days until the cattle is home, our wounded and the conflicts of
// weight 3-4; the castro's herd at the end of the whole game. RP3c-RP3e judge
// the party itself; «Hubo golpes.» (a clash with no assault after) must be 0.
struct Rp3 {
    std::int64_t thefts = 0;
    std::int64_t ordered = 0;       // 804 given
    std::int64_t yes = 0;           // the house said yes
    std::int64_t went = 0;          // the party went (event 128 with a party)
    std::int64_t gave_back = 0;     // they gave it back on seeing them
    std::int64_t clashes = 0;
    std::int64_t won = 0;           // their castro gave way
    std::int64_t raid_wounded = 0;  // ours, in the clashes of the raids
    std::int64_t no_blows = 0;      // a clash (128) with no assault (64) after: «Hubo golpes.»
    std::int64_t revenges = 0;      // revenges against us (the whole game)
    double herd = 0;                // the castro's heads at the end (cattle x3)
    // The cases where the 804 could be given some day (known, scale B, within
    // ir_su_castro_dias, something claimed): the same set for both players.
    std::int64_t eligible = 0;
    // The population compared (P1492): the cases one could go to («siempre
    // reclamar») or the cases the party went to («siempre a su castro»), from
    // the day one could go.
    std::int64_t pop = 0;
    std::int64_t pop_recovered = 0;
    std::int64_t pop_days = 0;      // from the day one could go to the claim closed, whole
    std::int64_t pop_stolen = 0;    // heads (cattle x3)
    std::int64_t pop_back = 0;
    std::int64_t pop_wounded = 0;   // ours, from that day, in the theft's conflict and its children
    std::int64_t pop_heavy = 0;     // conflicts of weight 3-4 of that root (the theft's, or opened from that day): shown, not judged
    std::int64_t pop_heavy_born = 0;  // ... only those opened from that day (not the theft's claim): judged (P1582)
    std::int64_t pop_heavier = 0;     // the theft's claim that ended heavier than the day one could go: shown, not judged
};

bool play_rp3(std::uint64_t seed, std::int32_t years, bool raid, Rp3& r) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), g_data, options);
    if (!setup || setup.conflicts == nullptr || !setup.conflicts->defence_on()) return false;
    setup.conflicts->set_raids_alone(false);
    World& world = *setup.world;
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    std::vector<std::uint32_t> sent;
    std::vector<std::pair<std::uint32_t, std::int64_t>> eligible;  // case, the first day one could go
    std::vector<std::pair<std::uint32_t, std::uint8_t>> weights;   // case, its claim's weight that day
    const auto weight_at = [&](std::uint32_t number) -> std::uint8_t {
        for (const auto& [n, w] : weights) {
            if (n == number) return w;
        }
        return 0;
    };
    const auto eligible_day = [&](std::uint32_t number) -> std::int64_t {
        for (const auto& [n, d] : eligible) {
            if (n == number) return d;
        }
        return -1;
    };
    while (world.days_elapsed() < end) {
        const std::int64_t today = world.days_elapsed();
        for (const TheftCase& k : setup.conflicts->theft_cases()) {
            if (k.state != theft_code::kKnown || k.day <= start || eligible_day(k.number) >= 0) continue;
            if (setup.conflicts->raid_block(world, k, today + 1) != theft_code::kRaidCan) continue;
            eligible.emplace_back(k.number, today + 1);
            const Conflict* c = k.conflict != 0 ? setup.conflicts->get(k.conflict) : nullptr;
            weights.emplace_back(k.number, static_cast<std::uint8_t>(c != nullptr ? c->weight : 0));
        }
        if (raid) {
            for (const TheftCase& k : setup.conflicts->theft_cases()) {
                if (k.state != theft_code::kKnown || std::find(sent.begin(), sent.end(), k.number) != sent.end()) continue;
                if (setup.conflicts->raid_block(world, k, today + 1) != theft_code::kRaidCan) continue;
                OrderRequest o;
                o.day = today + 1;
                o.kind = order_kind::kRaid;
                o.target = k.house;
                o.params[0] = k.number;
                if (world.submit_order(o) != kNoOrder) sent.push_back(k.number);
            }
        }
        world.step_days(1);
    }
    const auto value = [](const std::array<std::int32_t, food_code::kSpecies>& h) {
        return 3 * std::int64_t{h[food_code::kCattle]} + h[food_code::kSheep] + h[food_code::kGoat];
    };
    // The cases the party went to (event 128 with a party), and the wounds
    // with their conflict.
    std::vector<std::uint32_t> went;
    std::vector<std::pair<std::int64_t, std::uint32_t>> wounds;  // day, conflict
    const std::span<const Person> all = world.people().all();
    const std::span<const Event> log = world.events().events();
    for (const Event& e : world.events().between(start + 1, end)) {
        if (e.kind == event_kind::kWound && e.subject >= 1 && e.subject <= all.size() &&
            (chase_code::wound_phase_of(e.value) == chase_code::kPhaseWound || chase_code::wound_phase_of(e.value) == chase_code::kPhaseMortal)) {
            wounds.emplace_back(e.day, chase_code::wound_conflict_of(e.value));
        }
        if (e.kind == event_kind::kRaidAnswer) {
            ++r.ordered;
            r.yes += theft_code::raid_what_of(e.value) == theft_code::kRaidYes ? 1 : 0;
        }
        if (e.kind == event_kind::kRaid) {
            const std::uint8_t what = theft_code::raid_what_of(e.value);
            if (what == theft_code::kRaidGaveBack || what == theft_code::kRaidClash) {
                ++r.went;
                went.push_back(static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32));
            }
            r.gave_back += what == theft_code::kRaidGaveBack ? 1 : 0;
            if (what == theft_code::kRaidClash) {
                ++r.clashes;
                bool found = false;
                for (std::size_t i = static_cast<std::size_t>(&e - log.data()) + 1; i < log.size() && log[i].day == e.day; ++i) {
                    if (log[i].kind != event_kind::kClash || log[i].object != e.object) continue;
                    r.won += chase_code::clash_yielded_of(log[i].value) == chase_code::kTheirsYield ? 1 : 0;
                    r.raid_wounded += chase_code::clash_ours_of(log[i].value);
                    found = true;
                    break;
                }
                r.no_blows += found ? 0 : 1;
            }
        }
    }
    const auto root_of = [&](std::uint32_t id) -> std::uint32_t {
        const Conflict* c = id != 0 ? setup.conflicts->get(id) : nullptr;
        return c != nullptr ? c->root : 0;
    };
    for (const TheftCase& k : setup.conflicts->theft_cases()) {
        if (k.day <= start) continue;
        ++r.thefts;
        const std::int64_t from = eligible_day(k.number);
        if (from >= 0) ++r.eligible;
        const bool in = raid ? std::find(went.begin(), went.end(), k.number) != went.end() : from >= 0;
        const Conflict* c = k.conflict != 0 ? setup.conflicts->get(k.conflict) : nullptr;
        if (!in || c == nullptr || from < 0) continue;
        ++r.pop;
        r.pop_stolen += value(c->stolen());
        r.pop_back += value(c->returned);
        if (!c->open() && value(c->returned) >= value(c->stolen()) && value(c->stolen()) > 0) {
            ++r.pop_recovered;
            r.pop_days += std::max<std::int64_t>(0, c->closed - from);
        }
        const std::uint32_t root = c->root;
        for (const auto& [day, cid] : wounds) {
            if (day >= from && cid != 0 && root_of(cid) == root) ++r.pop_wounded;
        }
        for (const Conflict& o : setup.conflicts->conflicts()) {
            if (o.root != root || o.weight < 3) continue;
            if (o.id == c->id || o.opened >= from) ++r.pop_heavy;
            if (o.id != c->id && o.opened >= from) ++r.pop_heavy_born;
        }
        if (c->weight > weight_at(k.number)) ++r.pop_heavier;
    }
    for (const Conflict& c : setup.conflicts->conflicts()) {
        if (c.opened <= start || c.inside() || c.house == kNobody) continue;
        if (c.cause == conflict_code::kCauseRevenge && !c.ours_complain) ++r.revenges;
    }
    const HerdView herd = setup.food->herd_view(world, setup.founded);
    r.herd += 3.0 * herd.heads[food_code::kCattle].to_double() + herd.heads[food_code::kSheep].to_double() +
              herd.heads[food_code::kGoat].to_double();
    return true;
}

int run_rp3(std::int64_t seeds, std::int32_t years, bool check) {
    Rp3 claim;
    Rp3 raid;
    for (std::int64_t s = 1; s <= seeds; ++s) {
        if (!play_rp3(static_cast<std::uint64_t>(s), years, false, claim)) return 2;
        if (!play_rp3(static_cast<std::uint64_t>(s), years, true, raid)) return 2;
    }
    const auto per = [](double a, double b) { return b > 0 ? a / b : 0.0; };
    const auto d = [](std::int64_t v) { return static_cast<double>(v); };
    std::printf("RP3 (%lld partidas de %d años, sin que la casa vaya sola en ninguno de los dos; P1492: «siempre reclamar» por robo en que se "
                "podía ir, «siempre a su castro» por robo al que fue la partida, desde el día en que se podía ir y en el conflicto del robo y sus hijos):\n",
                static_cast<long long>(seeds), years);
    const auto line = [&](const char* name, const Rp3& r) {
        std::printf("  %s: robos %lld, en que se podía ir %lld, comparados %lld; recuperados enteros %lld (%.1f %%) en %.1f días de media; "
                    "vuelve %.1f %% de lo robado; heridos nuestros %lld (%.3f por robo); conflictos de peso 3–4 %lld (%.3f por robo); "
                    "venganzas contra nosotros (toda la partida) %lld; ganado al final %.1f cabezas (vacas ×3) por partida\n",
                    name, static_cast<long long>(r.thefts), static_cast<long long>(r.eligible), static_cast<long long>(r.pop),
                    static_cast<long long>(r.pop_recovered), 100.0 * per(d(r.pop_recovered), d(r.pop)), per(d(r.pop_days), d(r.pop_recovered)),
                    100.0 * per(d(r.pop_back), d(r.pop_stolen)), static_cast<long long>(r.pop_wounded), per(d(r.pop_wounded), d(r.pop)),
                    static_cast<long long>(r.pop_heavy), per(d(r.pop_heavy), d(r.pop)), static_cast<long long>(r.revenges), per(r.herd, d(seeds)));
    };
    line("«siempre reclamar»", claim);
    line("«siempre a su castro»", raid);
    std::printf("  «siempre a su castro»: 804 dadas %lld, sí %lld (%.1f %%), van %lld; devuelven al verlos %lld, choque %lld (%.1f %% de las que van; "
                "ceden ellos %lld), heridos nuestros en esos choques %lld\n",
                static_cast<long long>(raid.ordered), static_cast<long long>(raid.yes), 100.0 * per(d(raid.yes), d(raid.ordered)),
                static_cast<long long>(raid.went), static_cast<long long>(raid.gave_back), static_cast<long long>(raid.clashes),
                100.0 * per(d(raid.clashes), d(raid.went)), static_cast<long long>(raid.won), static_cast<long long>(raid.raid_wounded));
    const double days_claim = per(d(claim.pop_days), d(claim.pop_recovered));
    const double days_raid = per(d(raid.pop_days), d(raid.pop_recovered));
    const double hurt_claim = per(d(claim.pop_wounded), d(claim.pop));
    const double hurt_raid = per(d(raid.pop_wounded), d(raid.pop));
    // P1582 (§21.29, option a): judged on the conflicts of weight 3-4 born
    // from the day one could go; the theft's own claim (in both) is shown apart.
    const double heavy_claim = per(d(claim.pop_heavy_born), d(claim.pop));
    const double heavy_raid = per(d(raid.pop_heavy_born), d(raid.pop));
    const double herd_gap = claim.herd > 0 ? 100.0 * (raid.herd - claim.herd) / claim.herd : 0.0;
    const bool sooner = raid.pop_recovered > 0 && days_raid <= days_claim / 2;
    const bool hurts = hurt_raid >= 2 * hurt_claim && raid.pop_wounded > 0;
    const bool heavier = heavy_raid >= 2 * heavy_claim && raid.pop_heavy_born > 0;
    const bool even = herd_gap >= -10.0 && herd_gap <= 10.0;
    const double yielded = per(d(raid.won), d(raid.clashes));
    const double hurt_party = per(d(raid.raid_wounded), d(raid.went));
    const double said_yes = per(d(raid.yes), d(raid.ordered));
    const bool rp3c = raid.clashes > 0 && yielded >= 0.35 && yielded <= 0.55;
    const bool rp3d = raid.went > 0 && hurt_party >= 0.4 && hurt_party <= 0.8;
    const bool rp3e = raid.ordered > 0 && said_yes >= 0.45 && said_yes <= 0.65;
    const bool blows = raid.no_blows == 0 && claim.no_blows == 0;
    std::printf("RP3 a su castro recupera antes (días hasta tener el ganado <= la mitad): %.1f frente a %.1f: %s\n", days_raid, days_claim, sooner ? "cumple" : "NO CUMPLE");
    std::printf("RP3 a su castro >= 2 × heridos nuestros: %.3f frente a %.3f (%.2f ×): %s\n", hurt_raid, hurt_claim, per(hurt_raid, hurt_claim), hurts ? "cumple" : "NO CUMPLE");
    std::printf("RP3 a su castro >= 2 × conflictos de peso 3–4 nacidos desde el día en que se podía ir (P1582): %.3f frente a %.3f (%.2f ×): %s\n",
                heavy_raid, heavy_claim, per(heavy_raid, heavy_claim), heavier ? "cumple" : "NO CUMPLE");
    std::printf("  (sin juzgar) con la reclamación del robo: %.3f frente a %.3f por robo; "
                "reclamaciones que acaban con más peso que el día en que se podía ir: %.1f %% frente a %.1f %%\n",
                per(d(raid.pop_heavy), d(raid.pop)), per(d(claim.pop_heavy), d(claim.pop)), 100.0 * per(d(raid.pop_heavier), d(raid.pop)),
                100.0 * per(d(claim.pop_heavier), d(claim.pop)));
    std::printf("RP3 ninguno domina (ganado al final a ±10 %%): %+.1f %%: %s\n", herd_gap, even ? "cumple" : "NO CUMPLE");
    std::printf("RP3c ceden ellos en el choque 35–55 %%: %lld de %lld (%.1f %%): %s\n", static_cast<long long>(raid.won), static_cast<long long>(raid.clashes),
                100.0 * yielded, rp3c ? "cumple" : "NO CUMPLE");
    std::printf("RP3d heridos nuestros por partida que va 0,4–0,8: %lld en %lld (%.2f): %s\n", static_cast<long long>(raid.raid_wounded),
                static_cast<long long>(raid.went), hurt_party, rp3d ? "cumple" : "NO CUMPLE");
    std::printf("RP3e la casa dice sí 45–65 %%: %lld de %lld (%.1f %%): %s\n", static_cast<long long>(raid.yes), static_cast<long long>(raid.ordered),
                100.0 * said_yes, rp3e ? "cumple" : "NO CUMPLE");
    std::printf("RP3 «Hubo golpes.» (choque sin asalto) = 0: %lld: %s\n", static_cast<long long>(raid.no_blows + claim.no_blows), blows ? "cumple" : "NO CUMPLE");
    return check && !(sooner && hurts && heavier && even && rp3c && rp3d && rp3e && blows) ? 1 : 0;
}

// CF18 (ADR 0094): the weddings with the neighbours of records (weddings.cpp).
int run_weddings(int argc, char** argv, bool check);
int run_pleas(std::int64_t seeds, std::int32_t years, bool check);  // ADR 0104 (pleas.cpp)

int main(int argc, char** argv) {
    // CF18 (ADR 0094): --bodas has its own tandas and options (weddings.cpp).
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--bodas") return run_weddings(argc, argv, false);
    }
    std::int64_t seeds = 50;
    std::int32_t years = 20;
    bool check = false;
    std::int64_t detail = -1;
    std::int64_t long_seeds = 0;
    std::int32_t long_years = 50;
    bool w15 = false;
    bool roles = false;  // PL1 (§20.8)
    bool chase = false;  // PR1, PR2 (§20.8)
    bool rp2 = false;    // RP2 (0085, §17.9)
    bool ri4 = false;    // RI4 (0085, §17.9)
    bool rp3 = false;    // RP3 (P1412, §17.3.3)
    bool pleas = false;  // PZ1-PZ10, ES1 (ADR 0104)
    bool su_castro = false;  // --w15 with «siempre a su castro» (P1532)
    bool seeds_given = false;  // P1468: --perseguir plays 150 by default
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--semillas" && more) {
            seeds = std::atoll(argv[++i]);
            seeds_given = true;
        } else if (a == "--anios" && more) {
            years = std::atoi(argv[++i]);
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--detalle" && more) {
            detail = std::atoll(argv[++i]);
        } else if (a == "--sin-conflictos") {
            g_conflicts = false;
        } else if (a == "--llegadas") {
            g_arrivals = true;
        } else if (a == "--con-bodas") {
            g_weddings = true;
        } else if (a == "--datos" && i + 1 < argc) {
            g_data = argv[++i];
        } else if (a == "--largas" && more) {
            long_seeds = std::atoll(argv[++i]);
        } else if (a == "--anios-largas" && more) {
            long_years = std::atoi(argv[++i]);
        } else if (a == "--w15") {
            w15 = true;
        } else if (a == "--papeles") {
            roles = true;
        } else if (a == "--rp2") {
            rp2 = true;
        } else if (a == "--ri4") {
            ri4 = true;
        } else if (a == "--pleitos") {
            pleas = true;
        } else if (a == "--rp3") {
            rp3 = true;
        } else if (a == "--su-castro") {
            su_castro = true;
        } else if (a == "--perseguir") {
            chase = true;
        } else {
            std::fprintf(stderr, "uso: galsim_conflict_criteria [--semillas N] [--anios Y] [--comprobar] [--detalle SEMILLA] [--sin-conflictos] [--largas N] [--anios-largas Y] [--datos DIR] [--w15] [--papeles] [--perseguir] [--rp2] [--ri4] [--rp3] [--pleitos] [--su-castro] [--llegadas] [--con-bodas] [--bodas [--pares N] [--convite N]]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;
    if (pleas) return run_pleas(seeds_given ? seeds : 20, years == 20 ? 10 : years, check);
    if (rp2) return run_rp2(seeds, years, check);
    if (ri4) return run_ri4(seeds, years, check);
    if (rp3) return run_rp3(seeds, years, check);
    if (w15) return run_w15(seeds, years, check, su_castro);
    if (chase && !seeds_given) seeds = 150;
    if (roles || chase) return run_roles_and_chase(seeds, years, check, roles, chase);
    if (detail >= 0) {
        Count c;
        std::printf("Semilla %lld, %d años, «Tranquilos»:\n", static_cast<long long>(detail), years);
        return play(static_cast<std::uint64_t>(detail), years, false, c, true) ? 0 : 1;
    }
    Count calm;
    Count alert;
    Count alone;  // 3b: without the neighbours, only scale A (P722)
    Count longer;
    for (std::int64_t s = 1; s <= seeds; ++s) {
        if (!play(static_cast<std::uint64_t>(s), years, false, calm, false)) return 1;
        if (!play(static_cast<std::uint64_t>(s), years, true, alert, false)) return 1;
        if (g_conflicts && !play(static_cast<std::uint64_t>(s), years, false, alone, false, false)) return 1;
    }
    for (std::int64_t s = 1; s <= long_seeds; ++s) {
        if (!play(static_cast<std::uint64_t>(1000 + s), long_years, false, longer, false)) return 1;
    }
    At2 at2;
    for (std::int64_t s = 1; g_conflicts && s <= std::min<std::int64_t>(seeds, 20); ++s) {
        if (!play_at2(static_cast<std::uint64_t>(s), years, at2)) return 1;
    }
    std::printf("Criterios de los vecinos y el robo (ADR 0063, etapa 2): %lld partidas de %d años por postura\n\n",
                static_cast<long long>(seeds), years);
    const double kin = per_year(calm.attempts[neighbour_code::kAltoDoCastro], calm.years);
    double near_max = 0.0;
    double near_min = 1e9;
    std::int64_t near_total = 0;
    std::printf("W1 / CF17 · intentos de robo al año contra nosotros («Tranquilos»):\n");
    std::printf("  emparentados (Alto do Castro): %.3f (objetivo < 0,05)\n", kin);
    for (std::uint8_t c = neighbour_code::kMeira; c <= neighbour_code::kCastroloureiro; ++c) {
        const double r = per_year(calm.attempts[c], calm.years);
        near_max = r > near_max ? r : near_max;
        near_min = r < near_min ? r : near_min;
        near_total += calm.attempts[c];
        std::printf("  %-16s %.3f (objetivo 0,08–0,2)\n", std::string(kNeighbourIds[c]).c_str(), r);
    }
    const double near = per_year(near_total, calm.years);
    std::int64_t outside_total = 0;
    for (std::uint8_t c = neighbour_code::kCastrovite; c < neighbour_code::kCount; ++c) outside_total += calm.attempts[c];
    const double outside = per_year(outside_total, calm.years);
    std::printf("  los cuatro cercanos juntos: %.3f (objetivo <= 0,4)\n", near);
    const double hungry_rate = calm.hungry_days > 0 ? 365.0 * static_cast<double>(calm.hungry_attempts) /
                                                          static_cast<double>(calm.hungry_days)
                                                    : 0.0;
    const double fed_rate =
        calm.fed_days > 0 ? 365.0 * static_cast<double>(calm.fed_attempts) / static_cast<double>(calm.fed_days) : 0.0;
    const double hunger_ratio = fed_rate > 0 ? hungry_rate / fed_rate : 0.0;
    std::printf("  CF17: un cercano con hambre >= 60 roba %.3f al año, sin hambre %.3f: x%.2f (objetivo >= 1,5); "
                "días con hambre %.1f %%\n",
                hungry_rate, fed_rate, hunger_ratio,
                100.0 * static_cast<double>(calm.hungry_days) /
                    static_cast<double>(std::max<std::int64_t>(1, calm.hungry_days + calm.fed_days)));
    std::printf("  los de fuera juntos (Castrovite incluido): %.3f (objetivo 0,2–0,5)\n", outside);
    std::printf("  cabezas robadas al año: %.2f; los oyeron en el %.0f %%\n", per_year(calm.heads, calm.years),
                100.0 * static_cast<double>(calm.heard) /
                    static_cast<double>(calm.heard + calm.success > 0 ? calm.heard + calm.success : 1));
    const double ok_calm = per_year(calm.success, calm.years);
    const double ok_alert = per_year(alert.success, alert.years);
    const double ratio = ok_calm > 0 ? ok_alert / ok_calm : 0.0;
    std::printf("\nW13 / W2 · robos con éxito (sin que los oigan) al año: «Tranquilos» %.3f, «Atentos» %.3f: x%.2f "
                "(W13 <= 0,7; W2 < 0,5)\n",
                ok_calm, ok_alert, ratio);
    const double w4 = calm.deaths > 0 ? static_cast<double>(calm.violent) / static_cast<double>(calm.deaths) : 0.0;
    std::printf("W4 · muertes violentas / todas: %lld de %lld (%.1f %%; objetivo <= 5 %%)\n",
                static_cast<long long>(calm.violent), static_cast<long long>(calm.deaths), 100.0 * w4);
    std::printf("Matiz 1a · robos entre vecinos (noticias) al año: %.2f (CF23: 1–3)\n", per_year(calm.news, calm.years));
    std::printf("Ganado del castro (vacas, ovejas y cabras enteras, media): ");
    for (std::size_t i = 0; i < calm.herd.size(); ++i) {
        if (calm.herd_n[i] == 0) continue;
        std::printf("año %zu: %.1f  ", i * 10,
                    static_cast<double>(calm.herd[i]) / static_cast<double>(calm.herd_n[i]));
    }
    std::printf("\n");
    // Stage 3a (ADR 0063 §11.5).
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    constexpr std::array<std::uint8_t, 6> kShown = {conflict_code::kFadeAway, conflict_code::kAgreement,
                                                    conflict_code::kCompensation, conflict_code::kOath,
                                                    conflict_code::kFight, conflict_code::kBreak};
    constexpr std::array<std::array<double, 6>, 2> kTarget = {{{30, 25, 25, 2, 12, 6}, {20, 5, 25, 0, 35, 15}}};
    bool cf3 = true;
    if (g_conflicts) {
        std::printf("\nEtapa 3a · reclamación (%lld conflictos, «Tranquilos»):\n", static_cast<long long>(calm.conflicts));
        for (std::uint8_t sc = conflict_scale::kB; sc <= conflict_scale::kC; ++sc) {
            std::int64_t n = 0;
            for (const std::int64_t v : calm.outcomes[sc]) n += v;
            n -= calm.outcomes[sc][conflict_code::kRecovered];  // 4a: counted apart
            std::printf("  CF3 %s (%lld cerrados, %lld por ceder el acusado, como arreglo; P1465): ", sc == conflict_scale::kB ? "B" : "C",
                        static_cast<long long>(n), static_cast<long long>(calm.ceded_cf3[sc]));
            for (std::size_t i = 0; i < kShown.size(); ++i) {
                const double v = pct(calm.outcomes[sc][kShown[i]], n);
                const double t = kTarget[sc - 1][i];
                const bool ok = v >= t - 5.0 && v <= t + 5.0;
                cf3 = cf3 && ok && n > 0;
                std::printf("%s %.1f (%.0f)%s · ", std::string(kConflictOutcomeIds[kShown[i]]).c_str(), v, t, ok ? "" : " ✗");
            }
            std::printf("\n");
        }
        for (std::uint8_t sc = conflict_scale::kB; sc <= conflict_scale::kC; ++sc) {
            // P1428: over every claim, the never known too (shown, not judged).
            std::int64_t n = 0;
            for (const std::int64_t v : calm.outcomes_all[sc]) n += v;
            n -= calm.outcomes_all[sc][conflict_code::kRecovered];
            std::printf("  CF3 %s con todos (sin juzgar, P1428; %lld cerrados): ", sc == conflict_scale::kB ? "B" : "C",
                        static_cast<long long>(n));
            for (std::size_t i = 0; i < kShown.size(); ++i) {
                std::printf("%s %.1f · ", std::string(kConflictOutcomeIds[kShown[i]]).c_str(), pct(calm.outcomes_all[sc][kShown[i]], n));
            }
            std::printf("\n");
        }
        for (std::uint8_t sc = conflict_scale::kB; sc <= conflict_scale::kC; ++sc) {
            // P1454: the claims with the beast seen (RI10 judges them), shown apart.
            std::int64_t n = 0;
            for (const std::int64_t v : calm.outcomes_seen[sc]) n += v;
            n -= calm.outcomes_seen[sc][conflict_code::kRecovered];
            std::printf("  CF3 %s con la res vista (sin juzgar, P1454; RI10; %lld cerrados): ", sc == conflict_scale::kB ? "B" : "C",
                        static_cast<long long>(n));
            for (std::size_t i = 0; i < kShown.size(); ++i) {
                std::printf("%s %.1f · ", std::string(kConflictOutcomeIds[kShown[i]]).c_str(), pct(calm.outcomes_seen[sc][kShown[i]], n));
            }
            std::printf("\n");
        }
        std::printf("  RI7 reclamaciones sin saber nunca quién fue (aparte de CF3 y CF24-4, P1428): %lld; vuelve a su casa %.1f %% (30–50)\n",
                    static_cast<long long>(calm.claims_unknown), pct(calm.returned_unknown, calm.stolen_unknown));
        std::printf("  recuperado (aparte de CF3): B %lld, C %lld\n",
                    static_cast<long long>(calm.outcomes[conflict_scale::kB][conflict_code::kRecovered]),
                    static_cast<long long>(calm.outcomes[conflict_scale::kC][conflict_code::kRecovered]));
        std::printf("  CF5 con suceso de origen válido: %.1f %%\n", pct(calm.traced, calm.conflicts));
        std::printf("  CF8 cadenas de más de 3 eslabones: %lld de %lld (%.2f %%)\n", static_cast<long long>(calm.long_chains),
                    static_cast<long long>(calm.roots), pct(calm.long_chains, calm.roots));
        std::printf("  CF12 abiertos a la vez con nosotros: media %.2f, máximo %lld; días con más de 2 con un vecino: %lld\n",
                    calm.days > 0 ? static_cast<double>(calm.open_days) / static_cast<double>(calm.days) : 0.0,
                    static_cast<long long>(calm.open_max), static_cast<long long>(calm.over_cap));
        std::printf("  CF24-4 vuelve a su casa (vacas ×3): B %.1f %% (>= 60), C %.1f %% (>= 45); más de lo robado: %lld\n",
                    pct(calm.returned[conflict_scale::kB], calm.stolen[conflict_scale::kB]),
                    pct(calm.returned[conflict_scale::kC], calm.stolen[conflict_scale::kC]),
                    static_cast<long long>(calm.returned_too_much));
        std::printf("  CF24-4 con todos los robos (sin juzgar, P1428): B %.1f %%, C %.1f %%\n",
                    pct(calm.returned_all[conflict_scale::kB], calm.stolen_all[conflict_scale::kB]),
                    pct(calm.returned_all[conflict_scale::kC], calm.stolen_all[conflict_scale::kC]));
        std::printf("  CF23 partidas con un par de vecinos en ruptura al final (cuenta abierta): %.1f %% (<= 33 a 10 años, P1455; "
                    "<= 35 a más, P920); con alguna ruptura grave (20–30 años, sin límite): %.1f %%\n",
                    pct(calm.open_break_games, calm.games), pct(calm.grave_break_games, calm.games));
        std::printf("  mediaciones de un vecino al año: %.2f; venganzas contra nosotros: %.2f al año, pagadas %lld, "
                    "cabezas sin pagar %lld\n",
                    per_year(calm.mediations, calm.years), per_year(calm.revenges, calm.years),
                    static_cast<long long>(calm.revenge_paid), static_cast<long long>(calm.unpaid));
    }
    // Stage 3b (ADR 0063 §12.6).
    constexpr std::array<std::uint8_t, 6> kCausesA = {conflict_code::kCauseStrayCattle, conflict_code::kCauseBorders,
                                                      conflict_code::kCauseWork, conflict_code::kCauseInsults,
                                                      conflict_code::kCauseInheritance, conflict_code::kCauseTrespass};
    // P758: the inheritance at 2-8 % (centre 5, +-3); the others +-5.
    constexpr std::array<double, 6> kTargetCauseA = {29, 18, 18, 18, 5, 6};
    constexpr std::array<double, 6> kSpreadCauseA = {5, 5, 5, 5, 3, 5};
    constexpr std::array<std::uint8_t, 4> kCausesB = {conflict_code::kCauseStrayCattle, conflict_code::kCauseBorders,
                                                      conflict_code::kCauseTrespass, conflict_code::kCauseTheft};
    constexpr std::array<double, 4> kTargetCauseB = {42, 33, 8, 17};
    constexpr std::array<std::uint8_t, 8> kShownA = {conflict_code::kFadeAway, conflict_code::kAgreement,
                                                     conflict_code::kCompensation, conflict_code::kOath,
                                                     conflict_code::kShunning, conflict_code::kFight,
                                                     conflict_code::kBreak, conflict_code::kLeaves};
    constexpr std::array<double, 8> kTargetA = {30.5, 30, 25, 3, 2, 5, 4, 0.5};
    bool cf1 = true, cf2 = true, cf3a = true;
    bool qc2d = true;           // QC2d: CF3 A of the long games
    std::int64_t qc2b_early = 0;  // QC2b: leavings within se_va_escalera_dias_min of the last step
    std::int64_t qc2b_warn_early = 0;  // QC2b: by the warning, within se_va_escalera_dias_min + a season
    double warnings_century = 0;  // QC2e
    // The shortest season of the calendar (days): «una estación» of P943.
    std::int32_t shortest_season = kDaysPerYear;
    {
        std::int32_t last = -1;  // the last first day of a season, over two years
        for (std::int32_t d = 1; d < 2 * kDaysPerYear; ++d) {
            if (season_of(d % kDaysPerYear) == season_of((d - 1) % kDaysPerYear)) continue;
            if (last >= 0) shortest_season = std::min(shortest_season, d - last);
            last = d;
        }
    }
    double a_year = 0, a_alone = 0, b_year = 0, c_year = 0, no_fight = 0, med_year = 0, med_games = 0;
    double child_rate = 0, adult_rate = 0, hunger_rate3b = 0, fed_rate3b = 0, leaves_century = 0, all_mean = 0;
    double qc3_fights = 0, qc5 = 0;  // QA 1 of 3b
    if (g_conflicts) {
        a_year = per_year(calm.opened[conflict_scale::kA], calm.years);
        a_alone = per_year(alone.opened[conflict_scale::kA], alone.years);
        b_year = per_year(calm.opened[conflict_scale::kB], calm.years);
        c_year = per_year(calm.opened[conflict_scale::kC], calm.years);
        std::printf("\nEtapa 3b · las causas de dentro (con las zonas sugeridas; %lld de lo que ha pasado, %.1f %% con queja):\n",
                    static_cast<long long>(calm.grievances), pct(calm.complained, calm.grievances));
        std::printf("  CF1 al año: A %.2f (2–8, media 2,7–4,1) · sin vecinos A %.2f · B %.2f (0–3) · C %.2f (0,2–1)\n", a_year,
                    a_alone, b_year, c_year);
        cf1 = a_year >= 2.7 && a_year <= 4.1 && a_alone >= 2.7 && a_alone <= 4.1 && b_year <= 3.0 && c_year >= 0.2 && c_year <= 1.0;
        std::int64_t na = 0;
        std::int64_t nb = 0;
        for (const std::uint8_t k : kCausesA) na += calm.a_cause[k];
        for (const std::uint8_t k : kCausesB) nb += calm.b_cause[k];
        std::printf("  CF2 A (%lld): ", static_cast<long long>(na));
        for (std::size_t i = 0; i < kCausesA.size(); ++i) {
            const double v = pct(calm.a_cause[kCausesA[i]], na);
            const bool fine = v >= kTargetCauseA[i] - kSpreadCauseA[i] && v <= kTargetCauseA[i] + kSpreadCauseA[i];
            // P1266: «trabajo» is shown without judging until the roga (C2).
            const bool judged_cause = kCausesA[i] != conflict_code::kCauseWork;
            cf2 = cf2 && (fine || !judged_cause);
            std::printf("%s %.1f (%.0f)%s · ", std::string(kConflictCauseIds[kCausesA[i]]).c_str(), v, kTargetCauseA[i],
                        !judged_cause ? " sin juzgar hasta la roga" : fine ? "" : " ✗");
        }
        std::printf("\n  CF2 «trabajo» (P1266, sin juzgar): estaciones con una casa bajo su parte de turnos %lld, pasan el sorteo %lld, abren conflicto %lld; "
                    "obras comunes eludidas %lld (sin disparador aún); conflictos por deuda %lld",
                    static_cast<long long>(calm.work_occasions), static_cast<long long>(calm.work_drawn), static_cast<long long>(calm.work_opened),
                    static_cast<long long>(calm.build_occasions), static_cast<long long>(calm.work_debt));
        std::printf("\n  CF2 B (%lld): ", static_cast<long long>(nb));
        for (std::size_t i = 0; i < kCausesB.size(); ++i) {
            const double v = pct(calm.b_cause[kCausesB[i]], nb);
            const bool fine = v >= kTargetCauseB[i] - 5 && v <= kTargetCauseB[i] + 5;
            cf2 = cf2 && fine;
            std::printf("%s %.1f (%.0f)%s · ", std::string(kConflictCauseIds[kCausesB[i]]).c_str(), v, kTargetCauseB[i], fine ? "" : " ✗");
        }
        std::printf("\n  CF3 A (%lld cerrados): ", static_cast<long long>(calm.a_closed));
        for (std::size_t i = 0; i < kShownA.size(); ++i) {
            const double v = pct(calm.a_out[kShownA[i]], calm.a_closed);
            const bool fine = v >= kTargetA[i] - 5 && v <= kTargetA[i] + 5;
            cf3a = cf3a && fine;
            std::printf("%s %.1f (%.1f)%s · ", std::string(kConflictOutcomeIds[kShownA[i]]).c_str(), v, kTargetA[i], fine ? "" : " ✗");
        }
        const double shun = pct(calm.a_out[conflict_code::kShunning], calm.a_closed);
        const double gone = pct(calm.a_out[conflict_code::kLeaves], calm.a_closed);
        cf3a = cf3a && shun >= 1 && shun <= 4 && gone <= 1;
        no_fight = 100.0 - pct(calm.a_out[conflict_code::kFight], calm.a_closed);
        std::printf("\n  CF4 A sin pelea: %.1f %% (>= 90)\n", no_fight);
        all_mean = calm.days > 0 ? static_cast<double>(calm.all_open_days) / static_cast<double>(calm.days) : 0.0;
        std::printf("  CF12 abiertos a la vez con nosotros (A, B y C): media %.2f, máximo %lld; días con dos entre las mismas casas por la "
                    "misma causa: %lld\n",
                    all_mean, static_cast<long long>(calm.all_open_max), static_cast<long long>(calm.dup_days));
        med_year = per_year(calm.mediations, calm.years);
        med_games = pct(calm.mediation_games, calm.games);
        std::printf("  CF19 mediaciones de un vecino: %.2f al año (0,1–0,3); partidas con alguna: %.1f %% (>= 80 a 10 años)\n",
                    med_year, med_games);
        child_rate = calm.herder_child_days > 0 ? static_cast<double>(calm.stray_child) / static_cast<double>(calm.herder_child_days) : 0;
        adult_rate = calm.herder_adult_days > 0 ? static_cast<double>(calm.stray_adult) / static_cast<double>(calm.herder_adult_days) : 0;
        hunger_rate3b = calm.hungry_years > 0 ? static_cast<double>(calm.sw_hungry) / static_cast<double>(calm.hungry_years) : 0;
        fed_rate3b = calm.fed_years > 0 ? static_cast<double>(calm.sw_fed) / static_cast<double>(calm.fed_years) : 0;
        std::printf("  CF25 ganado en lo ajeno por día de pastor: menor de 12 %.5f (%lld días), adulto %.5f (%lld días): x%.2f "
                    "(>= 2); ganado y leña (A) al año con hambre %.2f (%lld años), sin ella %.2f (%lld): x%.2f (>= 1,5)\n",
                    child_rate, static_cast<long long>(calm.herder_child_days), adult_rate,
                    static_cast<long long>(calm.herder_adult_days), adult_rate > 0 ? child_rate / adult_rate : 0.0, hunger_rate3b,
                    static_cast<long long>(calm.hungry_years), fed_rate3b, static_cast<long long>(calm.fed_years),
                    fed_rate3b > 0 ? hunger_rate3b / fed_rate3b : 0.0);
        std::printf("  CF26 casas apartadas: %lld; vuelven a su día %lld de %lld; apartadas por casa y año %.3f (<= 0,1); "
                    "otra vez antes de 10 años (se enseña): %lld\n",
                    static_cast<long long>(calm.aside_started), static_cast<long long>(calm.aside_back),
                    static_cast<long long>(calm.aside_due),
                    calm.house_years > 0 ? static_cast<double>(calm.aside_started) / static_cast<double>(calm.house_years) : 0.0,
                    static_cast<long long>(calm.aside_repeat));
        // QA 1 of 3b (ADR 0063 §18.3), with and without the neighbours.
        const auto both = [&](std::int64_t Count::*field) { return calm.*field + alone.*field; };
        qc3_fights = pct(calm.a_out[conflict_code::kFight] + alone.a_out[conflict_code::kFight], calm.a_closed + alone.a_closed);
        qc5 = pct(both(&Count::qc5_close), both(&Count::qc5_cattle));
        std::printf("  QA 1 de la 3b: QC1 se van el primer año %lld, sin escalera %lld (0 · 0) · QC3 dos peleas del mismo par en "
                    "un año %lld (0), peleas A %.1f %% de los cierres A (2–8) · QC4 el mismo ofensor en dos fiestas en un año %lld, "
                    "injurias entre casas con algo abierto o una pelea %lld de %lld (0 · 0) · QC5 ganado contra la misma casa a menos "
                    "de 30 días %.1f %% de %lld (<= 10) · QC6 trabajo al acabar la primera estación %lld (0) · se apagan por el "
                    "tope de peleas (se enseña) %lld\n",
                    static_cast<long long>(both(&Count::qc1_first_year)),
                    static_cast<long long>(both(&Count::qc1_no_ladder) + both(&Count::qc1_warn_bad) + both(&Count::qc1_warn_unripe)),
                    static_cast<long long>(both(&Count::qc3_pair_fights)), qc3_fights,
                    static_cast<long long>(both(&Count::qc4_offender)), static_cast<long long>(both(&Count::qc4_open_pair)),
                    static_cast<long long>(both(&Count::qc4_feasts)), qc5, static_cast<long long>(both(&Count::qc5_cattle)),
                    static_cast<long long>(both(&Count::qc6_found_work)), static_cast<long long>(both(&Count::quelled)));
        if (long_seeds > 0) {
            const std::int64_t gone_all = longer.leaves + longer.leaves_warn;
            leaves_century = longer.years > 0 ? 100.0 * static_cast<double>(gone_all) / static_cast<double>(longer.years) : 0;
            std::printf("  CF7 / QC2 casas que se van (%lld partidas de %d años): %lld (M3 %lld, tras su aviso %lld), %.2f por "
                        "siglo (0,3–2); la de la persona llevada: %lld; cerrados en M3 %lld, con la escalera abierta %lld (se enseña)\n",
                        static_cast<long long>(long_seeds), long_years, static_cast<long long>(gone_all),
                        static_cast<long long>(longer.leaves), static_cast<long long>(longer.leaves_warn), leaves_century,
                        static_cast<long long>(longer.leaves_led), static_cast<long long>(longer.m3_closed),
                        static_cast<long long>(longer.m3_ladder));
            // QC2b-QC2d (ADR 0063 §18.6).
            std::vector<std::int64_t> gaps = longer.qc2b_gaps;
            std::sort(gaps.begin(), gaps.end());
            qc2b_early = std::count_if(gaps.begin(), gaps.end(), [&](std::int64_t g) { return g < longer.ladder_min_days; });
            const double centuries = longer.years > 0 ? static_cast<double>(longer.years) / 100.0 : 1.0;
            std::printf("  QC2b días del último paso a la marcha: menos de %d %lld (0); mediana %lld; tras ruptura %lld, tras dos "
                        "pasos %lld · QC2c escaleras abiertas %.2f por siglo, cerradas por paces %.2f por siglo (se enseña)\n",
                        longer.ladder_min_days, static_cast<long long>(qc2b_early),
                        static_cast<long long>(gaps.empty() ? 0 : gaps[gaps.size() / 2]), static_cast<long long>(longer.qc2b_break),
                        static_cast<long long>(longer.qc2b_steps), static_cast<double>(longer.qc2c_opened) / centuries,
                        static_cast<double>(longer.qc2c_peace) / centuries);
            // §18.9: QC2b by the warning's way, QC2c and QC2e.
            std::vector<std::int64_t> wgaps = longer.qc2b_warn_gaps;
            std::sort(wgaps.begin(), wgaps.end());
            const std::int64_t warn_floor = longer.ladder_min_days + shortest_season;
            qc2b_warn_early = std::count_if(wgaps.begin(), wgaps.end(), [&](std::int64_t g) { return g < warn_floor; });
            warnings_century = static_cast<double>(longer.warn_given) / centuries;
            std::printf("  QC2b tras su aviso: menos de %lld días (%d + la estación más corta) %lld (0); mínimo %lld, mediana %lld · "
                        "QC2c avisos %lld: se van %lld, sin marcha %lld, cortados por paces %lld, casa que ya no está %lld · QC2e "
                        "avisos %.2f por siglo (0,6–4)\n",
                        static_cast<long long>(warn_floor), longer.ladder_min_days, static_cast<long long>(qc2b_warn_early),
                        static_cast<long long>(wgaps.empty() ? 0 : wgaps.front()),
                        static_cast<long long>(wgaps.empty() ? 0 : wgaps[wgaps.size() / 2]), static_cast<long long>(longer.warn_given),
                        static_cast<long long>(longer.leaves_warn), static_cast<long long>(longer.warn_dropped),
                        static_cast<long long>(longer.warn_peace), static_cast<long long>(longer.warn_gone), warnings_century);
            std::printf("  QC2d CF3 A de las largas (%lld cerrados): ", static_cast<long long>(longer.a_closed));
            for (std::size_t i = 0; i < kShownA.size(); ++i) {
                const double v = pct(longer.a_out[kShownA[i]], longer.a_closed);
                const bool fine = v >= kTargetA[i] - 5 && v <= kTargetA[i] + 5;
                qc2d = qc2d && fine;
                std::printf("%s %.1f (%.1f)%s · ", std::string(kConflictOutcomeIds[kShownA[i]]).c_str(), v, kTargetA[i], fine ? "" : " ✗");
            }
            const double shun_long = pct(longer.a_out[conflict_code::kShunning], longer.a_closed);
            const double gone_long = pct(longer.a_out[conflict_code::kLeaves], longer.a_closed);
            qc2d = qc2d && shun_long >= 1 && shun_long <= 4 && gone_long <= 1;
            std::printf("\n");
        }
    }
    // Stage 4a (ADR 0063 §16.6).
    double w103 = 0, games5 = 0;
    double w3 = 0, rate = 0, cf21 = 0, w10 = 0, w14 = 0, chased = 0, caught = 0, clash = 0, drop = 0, per_clash = 0;
    double at1_days = 0, at1_danger = 0, at1_milk = 0;
    if (g_conflicts) {
        w3 = pct(calm.thefts_no_death, calm.theft_conflicts);
        rate = calm.person_years > 0 ? 1000.0 * static_cast<double>(calm.violent) / static_cast<double>(calm.person_years) : 0.0;
        // CF21 a century in a castro of 50: deaths per person-year x 50 x 100.
        cf21 = calm.person_years > 0 ? 5000.0 * static_cast<double>(calm.inside_violent) / static_cast<double>(calm.person_years) : 0.0;
        w10 = pct(calm.yield_early, calm.clashes);
        w103 = pct(calm.yield_early3, calm.clashes3);
        games5 = pct(calm.games_5, calm.games);
        w14 = pct(calm.w14_caught, calm.w14_tries);
        chased = pct(calm.chased, calm.thefts);
        caught = pct(calm.caught, calm.chased);
        clash = pct(calm.clashes, calm.caught);
        drop = pct(calm.dropped, calm.caught);
        per_clash = calm.clashes > 0 ? static_cast<double>(calm.clash_wounded) / static_cast<double>(calm.clashes) : 0.0;
        at1_days = per_year(calm.alert_days, calm.years);
        at1_danger = per_year(calm.danger_slots, calm.years);
        at1_milk = calm.milk_days > 0 ? 100.0 * calm.milk_lost_days / static_cast<double>(calm.milk_days) : 0.0;
        std::printf("\nEtapa 4a · el robo se persigue («Tranquilos» de partida; %lld robos con cabezas):\n",
                    static_cast<long long>(calm.thefts));
        std::printf("  W3 robos sin ningún muerto: %.1f %% (>= 85)\n", w3);
        std::printf("  W4 / CF6 muertes violentas: %lld de %lld (%.1f %%; <= 5); %.2f ‰ al año (0,2–0,8); partidas con 5 o más: "
                    "%lld de %lld (%.1f %%; <= 2 de 100); la peor partida %.2f ‰ y %lld muertes\n",
                    static_cast<long long>(calm.violent), static_cast<long long>(calm.deaths), 100.0 * w4, rate,
                    static_cast<long long>(calm.games_5), static_cast<long long>(calm.games), games5, calm.worst_rate,
                    static_cast<long long>(calm.worst_deaths));
        std::printf("  de dónde vienen: choque con una partida %lld, pelea (M3) %lld, de fondo %lld\n",
                    static_cast<long long>(calm.dead_clash), static_cast<long long>(calm.dead_fight),
                    static_cast<long long>(calm.dead_background));
        std::printf("  CF21 muertes de las peleas de dentro: %lld, %.2f por siglo en un castro de 50 (0,2–1)\n",
                    static_cast<long long>(calm.inside_violent), cf21);
        std::printf("  CF27 perseguidos %.1f %% (>= 70); alcanzados %.1f %% (%lld de %lld; 33–60, P1327); de los alcanzados, sueltan y huyen "
                    "%.1f %% (50–75; se reconocen %.1f %%) y choque %.1f %% (15–35, P1420); heridos por choque %.2f (0,7–3)\n",
                    chased, caught, static_cast<long long>(calm.caught), static_cast<long long>(calm.chased), drop,
                    pct(calm.recognised, calm.caught), clash, per_clash);
        std::printf("  W10 un lado cede antes de tener heridos la mitad: %.1f %% de %lld choques (>= 75); W10b con el lado que cede "
                    "de 3 o más: %.1f %% de %lld (>= 90; P1182)\n",
                    w10, static_cast<long long>(calm.clashes), w103, static_cast<long long>(calm.clashes3));
        {
            // CF27b (P1462): of those caught, by class of neighbour (the kinship of the data at the start).
            static constexpr const char* kClass[] = {"emparentados", "comarca", "de fuera"};
            std::printf("  CF27b alcanzados por clase de vecino (sin juzgar; sueltan / se plantan / se reconocen):");
            for (std::size_t k = 0; k < 3; ++k) {
                const std::int64_t n = calm.cf27b[k][0] + calm.cf27b[k][1] + calm.cf27b[k][2];
                std::printf(" [%s] %lld: %.1f / %.1f / %.1f %%", kClass[k], static_cast<long long>(n), pct(calm.cf27b[k][0], n),
                            pct(calm.cf27b[k][1], n), pct(calm.cf27b[k][2], n));
            }
            std::printf("\n");
        }
        std::printf("  CF27 por caso (sin juzgar; oído, modo 0 ya 1 juntar 2 dejar):");
        for (std::size_t k = 0; k < 8; ++k) {
            if (calm.mix_chased[k] == 0) continue;
            std::printf(" [%s %zu] %lld de %lld (%.1f %%)", k >= 4 ? "oído" : "sin oír", k % 4, static_cast<long long>(calm.mix_caught[k]),
                        static_cast<long long>(calm.mix_chased[k]), pct(calm.mix_caught[k], calm.mix_chased[k]));
        }
        std::printf("\n");
        std::printf("  W14 «ya» con aviso contra uno de la comarca: alcanzados %.1f %% de %lld (40–70)\n", w14,
                    static_cast<long long>(calm.w14_tries));
        std::printf("  RI1 robos sabidos: al alba %.1f %% (sospecha %.1f %%), el primer día con la partida %.1f %% (40–70), alguna vez %.1f %% (de %lld)\n",
                    pct(calm.ri_dawn_known, calm.ri_cases), pct(calm.ri_dawn_suspected, calm.ri_cases),
                    pct(calm.ri_first_known, calm.ri_cases), pct(calm.ri_known_ever, calm.ri_cases),
                    static_cast<long long>(calm.ri_cases));
        std::printf("  RI2 de los no sabidos el primer día, con prueba antes de 90 días: %.1f %% de %lld (15–40)\n",
                    pct(calm.ri2_proof, calm.ri2_unknown), static_cast<long long>(calm.ri2_unknown));
        std::printf("  RI3 acusaciones en falso sin jugador: %lld de %lld (%.1f %%; <= 10)\n", static_cast<long long>(calm.ri_false),
                    static_cast<long long>(calm.ri_accused), pct(calm.ri_false, calm.ri_accused));
        std::printf("  RI3 sabidos sin jugador por rastro o pistas, sin prueba: %lld; con el ladrón equivocado %lld (sin juzgar; debe ser 0, P1472)\n",
                    static_cast<long long>(calm.ri3_known_clue), static_cast<long long>(calm.ri3_known_wrong));
        std::printf("  RI5 rastro perdido con lluvia esa noche o mañana: %.1f %% de %lld (>= 75)\n", pct(calm.ri5_lost, calm.ri5_rain),
                    static_cast<long long>(calm.ri5_rain));
        std::printf("  RI8 pista del habla de noche: %lld, acertadas %.1f %% (80–90)\n", static_cast<long long>(calm.ri8_clues),
                    pct(calm.ri8_right, calm.ri8_clues));
        std::printf("  RI10 (P1444) reclamaciones con la res vista, acabadas: %lld; vuelve algo %.1f %% (>= 50)\n",
                    static_cast<long long>(calm.ri10_seen), pct(calm.ri10_back, calm.ri10_seen));
        std::printf("  RI11 (P1442, sin juzgar) robos contra nosotros de gente de fuera: %lld de %lld (%.1f %%)\n",
                    static_cast<long long>(calm.ri11_outside), static_cast<long long>(calm.ri_cases), pct(calm.ri11_outside, calm.ri_cases));
        std::printf("  RP1 el cercado (P1411): de %lld robos oídos, %lld en el cercado (%.1f %%; 15–35); huyen sin nada %lld, con parte %lld, "
                    "pelea %lld (ceden ellos %lld; heridos nuestros %lld); acuden %.1f de media; ganado entero en casa esa noche %.1f %%, "
                    "al final %.1f %% (>= 55)\n",
                    static_cast<long long>(calm.rp1_heard), static_cast<long long>(calm.rp1_pen), pct(calm.rp1_pen, calm.rp1_heard),
                    static_cast<long long>(calm.rp1_fled), static_cast<long long>(calm.rp1_part), static_cast<long long>(calm.rp1_fight),
                    static_cast<long long>(calm.rp1_fight_won), static_cast<long long>(calm.rp1_wounded),
                    calm.rp1_pen > 0 ? static_cast<double>(calm.rp1_defenders) / static_cast<double>(calm.rp1_pen) : 0.0,
                    pct(calm.rp1_whole_night, calm.rp1_pen), pct(calm.rp1_whole, calm.rp1_pen));
        std::printf("  RI6 (núcleo) pistas que cortan el tiempo: robos con alguna %lld, con más de una %lld (0)\n",
                    static_cast<long long>(calm.ri6_cases_cut), static_cast<long long>(calm.ri6_over));
        std::printf("  AT1 días en Atentos al año %.1f (20–70); franjas En peligro al año %.2f (<= 3); leche perdida %.2f %% (<= 1,5)\n",
                    at1_days, at1_danger, at1_milk);
        std::printf("  AT2 Atentos todo el juego por orden (%lld días, %lld con motivo): coste máximo %d; tramos de 100 días sin motivo "
                    "%lld, con -10 a las 10 semanas %lld; fallos %lld; Atentos sola con coste: %lld días\n",
                    static_cast<long long>(at2.days), static_cast<long long>(at2.motive_days), at2.max_cost,
                    static_cast<long long>(at2.windows), static_cast<long long>(at2.at_ten), static_cast<long long>(at2.wrong),
                    static_cast<long long>(calm.auto_cost_days));
    }
    // Stage 4b (ADR 0063 §16.6).
    double w12_decade = 0, w16_mean = 0, w16_50 = 0;
    if (g_conflicts) {
        w12_decade = 10.0 * per_year(calm.asks_yes, calm.years);
        w16_mean = calm.sequel_samples > 0 ? static_cast<double>(calm.sequel_living) / static_cast<double>(calm.sequel_samples) : 0.0;
        // W16 is for a castro of 50: the mean scaled by the castro's mean size.
        const double size = calm.sequel_samples > 0 ? static_cast<double>(calm.sequel_people) / static_cast<double>(calm.sequel_samples) : 0.0;
        w16_50 = size > 0 ? w16_mean * 50.0 / size : 0.0;
        std::printf("\nEtapa 4b · lo que queda en el cuerpo:\n");
        std::printf("  W12 piden ir sin jugador %lld veces; van %lld (%.3f cada 10 años; <= 1, y alguna)\n",
                    static_cast<long long>(calm.asks), static_cast<long long>(calm.asks_yes), w12_decade);
        std::printf("  W16 vivos con secuela a la vez: %.2f (castro de %.1f de media), %.2f en un castro de 50 (0,5–1,5); la peor "
                    "partida %lld a la vez (<= 5); heridas curadas %lld, con secuela %lld\n",
                    w16_mean, size, w16_50, static_cast<long long>(calm.sequel_worst), static_cast<long long>(calm.cured),
                    static_cast<long long>(calm.sequels_new));
    }
    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&ok](const char* name, bool pass) {
        std::printf("%s: %s\n", name, pass ? "cumple" : "NO CUMPLE");
        ok = ok && pass;
    };
    // P1459: a share, with its cases and (below kSmallSample) its Wilson interval.
    const auto verdict_share = [&ok](const char* name, std::int64_t hits, std::int64_t n, double lo, double hi, bool judge = true) {
        const Judged j = judge_share(hits, n, lo, hi);
        const WilsonShare s = wilson(hits, n);
        const char* word = judge ? (j == Judged::kMeets ? "cumple" : j == Judged::kWarning ? "AVISO" : "NO CUMPLE")
                                 : (j == Judged::kMeets ? "cumpliría" : j == Judged::kWarning ? "aviso" : "no cumpliría");
        std::printf("%s: %s (%.1f %% de %lld", name, word, s.pct, static_cast<long long>(n));
        if (n < kSmallSample) std::printf("; Wilson 95 %% %.1f–%.1f", s.lo, s.hi);
        std::printf(")%s\n", judge ? "" : " (sin juzgar a más de 10 años, P920)");
        if (judge) ok = ok && j != Judged::kFails;
    };
    std::printf("\n");
    verdict("W1 emparentados", kin < 0.05);
    verdict("W1 comarca (cada uno 0,08–0,2; juntos <= 0,4; P681)", near_min >= 0.08 && near_max <= 0.2 && near <= 0.4);
    verdict("CF17 hambre (x1,5 o más; P681)", hunger_ratio >= 1.5);
    verdict("W1 fuera", outside >= 0.2 && outside <= 0.5);
    verdict("W13", ratio <= 0.7);
    verdict("W2", ratio < 0.5);
    verdict("W4", w4 <= 0.05);
    if (g_conflicts) {
        const double b24 = pct(calm.returned[conflict_scale::kB], calm.stolen[conflict_scale::kB]);
        const double c24 = pct(calm.returned[conflict_scale::kC], calm.stolen[conflict_scale::kC]);
        verdict("CF3 desenlaces B y C (±5 puntos)", cf3);
        verdict("CF5 trazabilidad (100 %)", calm.traced == calm.conflicts);
        verdict("CF8 cadenas de más de 3 eslabones (< 5 %)", pct(calm.long_chains, calm.roots) < 5.0);
        const bool decade = years <= 10;  // P920: CF2, CF25, CF27, W10, CF12 and CF24-4 are judged at 10 years
        // P1083: at more than 10 years CF12 and CF24-4 are shown without a
        // verdict (their limits are those of the first decade), with an
        // «AVISO» if B < 55 % or the maximum of CF12 is above 6; what must
        // never happen (over the cap, two for one cause, more than stolen)
        // is still judged.
        const auto shown = [&](const char* name, bool pass, bool alarm) {
            std::printf("%s: %s (sin juzgar a más de 10 años, P1083)%s\n", name, pass ? "cumpliría" : "no cumpliría",
                        alarm ? " AVISO" : "");
        };
        const double cf12_mean = calm.days > 0 ? static_cast<double>(calm.open_days) / static_cast<double>(calm.days) : 0.0;
        if (decade) {
            verdict("CF12 abiertos a la vez (media <= 2, máximo <= 5, ninguno por encima del tope)",
                    calm.days > 0 && cf12_mean <= 2.0 && calm.open_max <= 5 && calm.over_cap == 0);
            verdict("CF24-4 devolución con persecución (B >= 60 %, C >= 45 %, nunca más de lo robado)",
                    b24 >= 60 && c24 >= 45 && calm.returned_too_much == 0);
        } else {
            shown("CF12 abiertos a la vez (media <= 2, máximo <= 5; AVISO con máximo > 6)",
                  calm.days > 0 && cf12_mean <= 2.0 && calm.open_max <= 5, calm.open_max > 6);
            verdict("CF12 ninguno por encima del tope", calm.over_cap == 0);
            shown("CF24-4 devolución con persecución (B >= 60 %, C >= 45 %; AVISO con B < 55 %)", b24 >= 60 && c24 >= 45, b24 < 55);
            verdict("CF24-4 nunca más de lo robado", calm.returned_too_much == 0);
        }
        // P751: a pair still in a break at the end (its account open), at 10
        // and at 50 years (run it with --anios 50); the grave breaks (20-30
        // years) are shown without a limit (they are the news).
        verdict(years > 10 ? "CF23 pares de vecinos aún en ruptura al final (<= 35 % a más de 10 años, P920)"
                           : "CF23 pares de vecinos aún en ruptura al final (<= 33 % de las partidas, P751, P1455)",
                pct(calm.open_break_games, calm.games) <= (years > 10 ? 35.0 : 33.0));
        verdict("CF1 conflictos al año (A 2,7–4,1 con y sin vecinos; B <= 3; C 0,2–1)", cf1);
        const auto judged = [&](const char* name, bool pass) {
            if (decade) {
                verdict(name, pass);
            } else {
                std::printf("%s: %s (sin juzgar a más de 10 años, P920)\n", name, pass ? "cumpliría" : "no cumpliría");
            }
        };
        judged("CF2 reparto de causas (A y B a ±5 puntos; herencia A 2–8 %, P758)", cf2);
        verdict("CF3 A desenlaces (±5 puntos; apartar 1–4 %, se va <= 1 %)", cf3a);
        verdict("CF4 A sin pelea (>= 90 %)", no_fight >= 90.0);
        verdict("CF5 con suceso de origen (67, 62 o 54 de una pelea)", calm.traced == calm.conflicts && alone.traced == alone.conflicts);
        if (decade) {
            verdict("CF12 todas las escalas (media <= 2, máximo <= 5, nunca dos por la misma causa entre las mismas casas)",
                    all_mean <= 2.0 && calm.all_open_max <= 5 && calm.dup_days == 0 && alone.dup_days == 0);
        } else {
            shown("CF12 todas las escalas (media <= 2, máximo <= 5; AVISO con máximo > 6)", all_mean <= 2.0 && calm.all_open_max <= 5,
                  calm.all_open_max > 6);
            verdict("CF12 nunca dos por la misma causa entre las mismas casas", calm.dup_days == 0 && alone.dup_days == 0);
        }
        verdict("CF19 mediaciones (0,1–0,3 al año; alguna en el 80 % de las partidas)",
                med_year >= 0.1 && med_year <= 0.3 && (years < 10 || med_games >= 80.0));
        judged("CF25 el porqué se nota (x2 los niños; x1,5 con hambre)",
                adult_rate > 0 && child_rate >= 2 * adult_rate && fed_rate3b > 0 && hunger_rate3b >= 1.5 * fed_rate3b);
        verdict("CF26 apartar acaba a su día; menos de una vez cada 10 años por casa de media",
                calm.aside_back == calm.aside_due && alone.aside_back == alone.aside_due &&
                    calm.aside_started * 10 <= calm.house_years && alone.aside_started * 10 <= alone.house_years);
        if (long_seeds > 0) verdict("CF7 casas que se van (<= 2 por siglo; nunca la llevada)", leaves_century <= 2.0 && longer.leaves_led == 0);
        // QA 1 of 3b (ADR 0063 §18.3).
        const auto both = [&](std::int64_t Count::*field) { return calm.*field + alone.*field + longer.*field; };
        verdict("QC1 se va: nunca el primer año ni sin escalera; tras su aviso, con él y la escalera abierta (P800, P934, P942–P944)",
                both(&Count::qc1_first_year) == 0 && both(&Count::qc1_no_ladder) == 0 && both(&Count::qc1_warn_bad) == 0 &&
                    both(&Count::qc1_warn_unripe) == 0);
        if (long_seeds > 0) {
            verdict("QC2 CF7 con las dos vías (0,3–2 por siglo; nunca la llevada, P934–P937, P942–P945)",
                    leaves_century >= 0.3 && leaves_century <= 2.0 && longer.leaves_led == 0);
            verdict("QC2b ninguna marcha a menos de se_va_escalera_dias_min del último paso; tras su aviso, más una estación (P935, P943)",
                    qc2b_early == 0 && qc2b_warn_early == 0);
            verdict("QC2e avisos (0,6–4 por siglo, P942)", warnings_century >= 0.6 && warnings_century <= 4.0);
            verdict("QC2d CF3 A de las largas (se va <= 1 %; el resto en su tolerancia)", qc2d);
        }
        verdict("QC3 tope de peleas por par (ninguna a menos de un año; peleas A 2–8 %, P802)",
                both(&Count::qc3_pair_fights) == 0 && qc3_fights >= 2.0 && qc3_fights <= 8.0);
        verdict("QC4 fiestas sin repetir (ofensor y par, P803)", both(&Count::qc4_offender) == 0 && both(&Count::qc4_open_pair) == 0);
        verdict("QC5 ganado contra la misma casa a menos de 30 días (<= 10 %, P804)", qc5 <= 10.0);
        verdict("QC6 trabajo al acabar la primera estación (0, P805)", both(&Count::qc6_found_work) == 0);
        verdict("W3 robos sin muertos (>= 85 %)", w3 >= 85.0);
        verdict("W4 / CF6 muertes violentas (0,2–0,8 ‰ al año; <= 2 de 100 partidas con 5 o más, P919)",
                rate >= 0.2 && rate <= 0.8 && calm.games_5 * 100 <= 2 * calm.games);
        // P1459: CF21 is judged only at 50 years (P920); at 10, two deaths say nothing.
        if (years >= 50) {
            verdict("CF21 muertes de dentro (0,2–1 por siglo en un castro de 50)", cf21 >= 0.2 && cf21 <= 1.0);
        } else {
            std::printf("CF21 muertes de dentro (0,2–1 por siglo en un castro de 50): %.2f (informe; se juzga a 50 años, P1459)\n", cf21);
        }
        judged("CF27 la persecución sin jugador (alcanzados 33–60 %, sueltan y huyen 50–75 %, choque 15–35 %, 0,7–3 heridos; P918, P1327, P1420)",
               chased >= 70 && caught >= 33 && caught <= 60 && drop >= 50 && drop <= 75 && clash >= 15 && clash <= 35 &&
                   per_clash >= 0.7 && per_clash <= 3);
        // P1471 (§21.16.3): W10 and W10b with the Wilson interval of P1459.
        verdict_share("W10 se cede antes de la mitad (>= 75 %, P917, P1182, P1471)", calm.yield_early, calm.clashes, 75, 100, decade);
        verdict_share("W10b se cede antes de la mitad, lado que cede de 3 o más (>= 90 %, P1182, P1471)", calm.yield_early3, calm.clashes3, 90,
                      100, decade);
        verdict_share("W14 «ya» con aviso, comarca (40–70 %, P1459)", calm.w14_caught, calm.w14_tries, 40, 70);
        {
            verdict_share("RI1 robos sabidos el primer día (40–70 %, P1413)", calm.ri_first_known, calm.ri_cases, 40, 70, decade);
            verdict_share("RI2 con prueba antes de 90 días, sin jugador (15–40 %, P1414)", calm.ri2_proof, calm.ri2_unknown, 15, 40, decade);
            // P1472 (§21.16.4): without accusations RI3 meets (P1463 turns the
            // only suspect into known, and the strong clues are true).
            if (calm.ri_accused == 0) {
                std::printf("RI3 acusaciones en falso sin jugador (<= 10 %%, P1417): cumple (sin acusaciones)\n");
            } else {
                verdict_share("RI3 acusaciones en falso sin jugador (<= 10 %, P1417)", calm.ri_false, calm.ri_accused, 0, 10);
            }
            verdict_share("RI5 rastro perdido con lluvia (>= 75 %, P1414)", calm.ri5_lost, calm.ri5_rain, 75, 100);
            verdict_share("RI10 con la res vista vuelve algo (>= 50 %, P1444)", calm.ri10_back, calm.ri10_seen, 50, 100);
            verdict("RI6 (núcleo) como mucho una pista que corta por robo", calm.ri6_over == 0);
            const double ri7 = pct(calm.returned_unknown, calm.stolen_unknown);
            verdict("RI7 vuelve de lo robado sin saber nunca quién fue (30–50 %, P1428)", ri7 >= 30 && ri7 <= 50);
            if (ri7 < 30) std::printf("RI7 AVISO: el robo sin culpable es una pérdida segura\n");
            // RI8: 1 - testigo_noche_falla by construction (about 120 clues: P1459).
            verdict_share("RI8 la pista del habla de noche acierta (80–90 %, P1432)", calm.ri8_right, calm.ri8_clues, 80, 90);
            const double rp1 = pct(calm.rp1_pen, calm.rp1_heard);
            verdict("RP1 robos oídos cortados en el cercado (15–35 %) y de ellos ganado entero en casa (>= 55 %, P1411)",
                    calm.rp1_pen > 0 && rp1 >= 15 && rp1 <= 35 && pct(calm.rp1_whole, calm.rp1_pen) >= 55);
            // RP1b (P1435): of the fights at the enclosure, they give way 35-60 % (about 40 fights: P1459).
            std::printf("RP1b heridos nuestros por pelea del cercado %.2f\n",
                        calm.rp1_fight > 0 ? static_cast<double>(calm.rp1_wounded) / static_cast<double>(calm.rp1_fight) : 0.0);
            verdict_share("RP1b en la pelea del cercado ceden ellos (35–60 %, P1435)", calm.rp1_fight_won, calm.rp1_fight, 35, 60);
        }
        verdict("AT1 coste de estar atentos", at1_days >= 20 && at1_days <= 70 && at1_danger <= 3 && at1_milk <= 1.5);
        verdict("W12 piden ir sin jugador (<= 1 cada 10 años; alguna en la tanda)", w12_decade <= 1.0 && calm.asks_yes >= 1);
        if (years >= 50) {
            verdict("W16 vivos con secuela (media 0,5–1,5 en un castro de 50; ninguna partida con más de 5)",
                    w16_50 >= 0.5 && w16_50 <= 1.5 && calm.sequel_worst <= 5);
        } else {
            std::printf("W16 vivos con secuela: %s (se juzga con --anios 50)\n",
                        w16_50 >= 0.5 && w16_50 <= 1.5 && calm.sequel_worst <= 5 ? "cumpliría" : "no cumpliría");
        }
        verdict("AT2 coste de confianza de Atentos sin motivo", at2.wrong == 0 && at2.windows > 0 && at2.at_ten == at2.windows &&
                                                                 calm.auto_cost_days == 0);
        std::printf("VG1 vigías de noche con embarazo avanzado, posparto o criatura de pecho: %lld de %lld noches (0)\n",
                    static_cast<long long>(calm.watch_mothers), static_cast<long long>(calm.watch_nights));
        verdict("VG1 ninguna vigía de noche con criatura (P1093)", calm.watch_mothers == 0 && calm.watch_nights > 0);
        std::printf("PL1c quien encabeza por defecto, plan y partida la misma noche: %lld de %lld iguales, %lld distintos de la "
                    "misma caza (la casa robada primero), %lld distintos\n",
                    static_cast<long long>(calm.lead_same), static_cast<long long>(calm.lead_compared),
                    static_cast<long long>(calm.lead_tie), static_cast<long long>(calm.lead_wrong));
        verdict("PL1c el mismo por defecto en plan y partida (P1091)", calm.lead_wrong == 0 && calm.lead_compared > 0);
    }
    return ok ? 0 : 1;
}
