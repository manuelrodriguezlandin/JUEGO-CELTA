// Criteria of the conflicts and the war of C1 + G1 (ADR 0063; conflictos.md
// §12, guerra.md §11). Stage 2: the neighbours' cattle thefts; stage 3a: the
// claim (the conflicts of the thefts, on unless --sin-conflictos).
//
//   galsim_conflict_criteria [--semillas N] [--anios Y] [--comprobar] [--detalle SEMILLA] [--sin-conflictos]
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
//    of every B and C conflict at ±5 points of §5.2 with P709; CF5 every
//    conflict traced to its origin (62, or the 54 of a fight); CF8 revenge
//    chains of more than 3 links < 5 %; CF12 open conflicts with our castro
//    at once (mean <= 2, max <= 5, none above conflictos_abiertos_max with a
//    neighbour); CF24 heads back to their house (cattle x3): B 45-65 %, C
//    35-55 %, never more than stolen; CF23 (P751) games ending with a pair
//    of neighbours still in a break (its account open, P714) <= 30 %, at 10
//    and at 50 years (the games with a grave break, forgotten in 20-30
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
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/agenda.hpp"
#include "galsim/life.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;

namespace {

struct Count {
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
};

void count_conflicts(const World& world, const ConflictSystem& cs, std::int32_t cap, std::int64_t start, Count& c,
                     std::size_t houses_at_end) {
    const std::span<const Event> log = world.events().events();
    const std::int64_t end = world.days_elapsed();
    std::vector<std::int64_t> open_at(static_cast<std::size_t>(end - start + 2), 0);
    std::vector<std::array<std::int16_t, neighbour_code::kCount>> per(static_cast<std::size_t>(end - start + 2));
    bool grave_break = false;
    for (const Conflict& k : cs.conflicts()) {
        ++c.conflicts;
        if (k.origin >= 0 && static_cast<std::size_t>(k.origin) < log.size()) {
            const Event& o = log[static_cast<std::size_t>(k.origin)];
            const bool fight = o.kind == event_kind::kConflictClosed && conflict_value::outcome_of(o.value) == conflict_code::kFight;
            const bool ok = (k.cause == conflict_code::kCauseTheft && o.kind == event_kind::kCattleTheft) ||
                            (k.cause == conflict_code::kCauseRevenge && fight) ||
                            (k.cause != conflict_code::kCauseTheft && k.cause != conflict_code::kCauseRevenge &&
                             (o.kind == event_kind::kGrievance || (fight && k.cause == conflict_code::kCauseInsults)));
            c.traced += ok ? 1 : 0;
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
        if (k.scale < conflict_scale::kCount) ++c.outcomes[k.scale][k.outcome];
        if (k.house == kNobody && k.outcome == conflict_code::kBreak) {
            for (const Grudge& g : cs.grudges()) {
                if (g.conflict == k.id && g.until - g.from >= std::int64_t{20} * kDaysPerYear) grave_break = true;
            }
        }
        if (k.cause == conflict_code::kCauseTheft && k.house != kNobody) {
            const std::array<std::int32_t, food_code::kSpecies> st = k.stolen();
            c.stolen[k.scale] += 3 * st[food_code::kCattle] + st[food_code::kSheep] + st[food_code::kGoat];
            c.returned[k.scale] += 3 * k.returned[food_code::kCattle] + k.returned[food_code::kSheep] +
                                   k.returned[food_code::kGoat];
            for (std::size_t s = 0; s < st.size(); ++s) c.returned_too_much += k.returned[s] > st[s] ? 1 : 0;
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

bool play(std::uint64_t seed, std::int32_t years, bool alert, Count& c, bool detail, bool neighbours = true) {
    FoundingOptions options;
    options.neighbours = neighbours;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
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
    for (std::int32_t y = 0; y <= years; ++y) {
        bool hungry_year = false;
        const std::int64_t year_start = world.days_elapsed();
        if (y % 10 == 0 && y / 10 < static_cast<std::int32_t>(c.herd.size())) {
            c.herd[static_cast<std::size_t>(y / 10)] += castro_heads(world, *setup.food, setup.founded);
            ++c.herd_n[static_cast<std::size_t>(y / 10)];
        }
        if (y == years) break;
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            world.step_days(1);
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

double per_year(std::int64_t n, std::int64_t years) {
    return years > 0 ? static_cast<double>(n) / static_cast<double>(years) : 0.0;
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 50;
    std::int32_t years = 20;
    bool check = false;
    std::int64_t detail = -1;
    std::int64_t long_seeds = 0;
    std::int32_t long_years = 50;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--semillas" && more) {
            seeds = std::atoll(argv[++i]);
        } else if (a == "--anios" && more) {
            years = std::atoi(argv[++i]);
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--detalle" && more) {
            detail = std::atoll(argv[++i]);
        } else if (a == "--sin-conflictos") {
            g_conflicts = false;
        } else if (a == "--largas" && more) {
            long_seeds = std::atoll(argv[++i]);
        } else if (a == "--anios-largas" && more) {
            long_years = std::atoi(argv[++i]);
        } else {
            std::fprintf(stderr, "uso: galsim_conflict_criteria [--semillas N] [--anios Y] [--comprobar] [--detalle SEMILLA] [--sin-conflictos] [--largas N] [--anios-largas Y]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;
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
    std::printf("W4 · muertes violentas / todas: %lld de %lld (%.1f %%; objetivo <= 5 %%; sin choques hasta la etapa 4)\n",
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
            std::printf("  CF3 %s (%lld cerrados): ", sc == conflict_scale::kB ? "B" : "C", static_cast<long long>(n));
            for (std::size_t i = 0; i < kShown.size(); ++i) {
                const double v = pct(calm.outcomes[sc][kShown[i]], n);
                const double t = kTarget[sc - 1][i];
                const bool ok = v >= t - 5.0 && v <= t + 5.0;
                cf3 = cf3 && ok && n > 0;
                std::printf("%s %.1f (%.0f)%s · ", std::string(kConflictOutcomeIds[kShown[i]]).c_str(), v, t, ok ? "" : " ✗");
            }
            std::printf("\n");
        }
        std::printf("  CF5 con suceso de origen válido: %.1f %%\n", pct(calm.traced, calm.conflicts));
        std::printf("  CF8 cadenas de más de 3 eslabones: %lld de %lld (%.2f %%)\n", static_cast<long long>(calm.long_chains),
                    static_cast<long long>(calm.roots), pct(calm.long_chains, calm.roots));
        std::printf("  CF12 abiertos a la vez con nosotros: media %.2f, máximo %lld; días con más de 2 con un vecino: %lld\n",
                    calm.days > 0 ? static_cast<double>(calm.open_days) / static_cast<double>(calm.days) : 0.0,
                    static_cast<long long>(calm.open_max), static_cast<long long>(calm.over_cap));
        std::printf("  CF24 vuelve a su casa (vacas ×3): B %.1f %% (45–65), C %.1f %% (35–55); más de lo robado: %lld\n",
                    pct(calm.returned[conflict_scale::kB], calm.stolen[conflict_scale::kB]),
                    pct(calm.returned[conflict_scale::kC], calm.stolen[conflict_scale::kC]),
                    static_cast<long long>(calm.returned_too_much));
        std::printf("  CF23 partidas con un par de vecinos en ruptura al final (cuenta abierta): %.1f %% (<= 30, a 10 y a "
                    "50 años, P751); con alguna ruptura grave (20–30 años, sin límite): %.1f %%\n",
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
    double a_year = 0, a_alone = 0, b_year = 0, c_year = 0, no_fight = 0, med_year = 0, med_games = 0;
    double child_rate = 0, adult_rate = 0, hunger_rate3b = 0, fed_rate3b = 0, leaves_century = 0, all_mean = 0;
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
            cf2 = cf2 && fine;
            std::printf("%s %.1f (%.0f)%s · ", std::string(kConflictCauseIds[kCausesA[i]]).c_str(), v, kTargetCauseA[i], fine ? "" : " ✗");
        }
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
        if (long_seeds > 0) {
            leaves_century = longer.years > 0 ? 100.0 * static_cast<double>(longer.leaves) / static_cast<double>(longer.years) : 0;
            std::printf("  CF7 casas que se van (%lld partidas de %d años): %lld, %.2f por siglo (<= 2); la de la persona "
                        "llevada: %lld\n",
                        static_cast<long long>(long_seeds), long_years, static_cast<long long>(longer.leaves), leaves_century,
                        static_cast<long long>(longer.leaves_led));
        }
    }
    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&ok](const char* name, bool pass) {
        std::printf("%s: %s\n", name, pass ? "cumple" : "NO CUMPLE");
        ok = ok && pass;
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
        verdict("CF12 abiertos a la vez (media <= 2, máximo <= 5, ninguno por encima del tope)",
                calm.days > 0 && static_cast<double>(calm.open_days) / static_cast<double>(calm.days) <= 2.0 &&
                    calm.open_max <= 5 && calm.over_cap == 0);
        verdict("CF24 devolución (B 45–65 %, C 35–55 %, nunca más de lo robado)",
                b24 >= 45 && b24 <= 65 && c24 >= 35 && c24 <= 55 && calm.returned_too_much == 0);
        // P751: a pair still in a break at the end (its account open), at 10
        // and at 50 years (run it with --anios 50); the grave breaks (20-30
        // years) are shown without a limit (they are the news).
        verdict("CF23 pares de vecinos aún en ruptura al final (<= 30 % de las partidas, P751)",
                pct(calm.open_break_games, calm.games) <= 30.0);
        verdict("CF1 conflictos al año (A 2,7–4,1 con y sin vecinos; B <= 3; C 0,2–1)", cf1);
        verdict("CF2 reparto de causas (A y B a ±5 puntos; herencia A 2–8 %, P758)", cf2);
        verdict("CF3 A desenlaces (±5 puntos; apartar 1–4 %, se va <= 1 %)", cf3a);
        verdict("CF4 A sin pelea (>= 90 %)", no_fight >= 90.0);
        verdict("CF5 con suceso de origen (67, 62 o 54 de una pelea)", calm.traced == calm.conflicts && alone.traced == alone.conflicts);
        verdict("CF12 todas las escalas (media <= 2, máximo <= 5, nunca dos por la misma causa entre las mismas casas)",
                all_mean <= 2.0 && calm.all_open_max <= 5 && calm.dup_days == 0 && alone.dup_days == 0);
        verdict("CF19 mediaciones (0,1–0,3 al año; alguna en el 80 % de las partidas)",
                med_year >= 0.1 && med_year <= 0.3 && (years < 10 || med_games >= 80.0));
        verdict("CF25 el porqué se nota (x2 los niños; x1,5 con hambre)",
                adult_rate > 0 && child_rate >= 2 * adult_rate && fed_rate3b > 0 && hunger_rate3b >= 1.5 * fed_rate3b);
        verdict("CF26 apartar acaba a su día; menos de una vez cada 10 años por casa de media",
                calm.aside_back == calm.aside_due && alone.aside_back == alone.aside_due &&
                    calm.aside_started * 10 <= calm.house_years && alone.aside_started * 10 <= alone.house_years);
        if (long_seeds > 0) verdict("CF7 casas que se van (<= 2 por siglo; nunca la llevada)", leaves_century <= 2.0 && longer.leaves_led == 0);
    }
    return ok ? 0 : 1;
}
