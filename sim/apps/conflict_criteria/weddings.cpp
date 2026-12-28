// CF18 (conflictos.md §18.7-§18.8, P1730, P1731; ADR 0094): the weddings with
// the neighbours of records.
//
//   galsim_conflict_criteria --bodas [--semillas N] [--anios Y] [--pares N] [--convite N] [--anios-convite Y] [--comprobar]
//
// Tandas: larga N × Y (100 × 50) with the neighbours, the conflicts, the command,
// the arrivals and the weddings; pares, the first P seeds (100) again without the
// weddings, and with and without the arrivals in both (GF10 and the condition of
// Iria in 0093); convite, C × Z (80 × 20) with «a feast every two years with the
// neighbour of least distrust» against «never» (CF18h; the feast is the event 106 of
// E4a, put in the log by the tool: the 115 that brings it is of E4a).
//
//   CF18  weddings with the neighbours of records a castro-year: 0.08-0.3 (decision 0097)
//   CF18b Castrovite 0.5-2 % of all the unions of Castrolandín (Wilson); the four near >= 90 % of the weddings
//   CF18c the rules: 0 (under 18, distrust >= 50, a life open, a life closed by a wedding, heads from a
//         hungry castro, a widowed parent left alone, an ordinary partner inside, «de fuera», children taken)
//   CF18d who goes, without a practical reason: women 60 %, men 40 % (Wilson); with the reasons, shown
//   CF18e unions of Castrolandín with someone of another castro: 40-85 %
//   CF18f adults of 25-45 without a partner at the end: fewer than without the weddings
//   CF18g born of first cousins: 0-5 % (1-3 the aim), with the weddings no more than without
//   CF18h weddings with that neighbour with the feast / never: 1.5-2.5 (not judged under 20 in «never»)
//   CF18i the kinship of each near castro at the end (shown)
//   GF2   people who came asking to stay / people moved by the unions with another castro (in and out): 0.3-1.0
//   GF10  living at the end with the arrivals / without, the weddings on in both arms: +15-35 %; and the guard
//         of 0093 (GF10 with the weddings no more than 5 points over GF10 without them)
//   0093  people both an arrival and a wedding: 0; the growth from outside together (arrivals and weddings
//         against neither): <= +45 % (decision 0097, P1785)
//   H1.4  of the castro in the four arms (with and without the weddings, with and without the arrivals):
//         games neither extinct nor under half nor over three times the start >= 95 % (Wilson, judge_share),
//         those out by above and by below apart, and each game out with its seed, the year it goes out and
//         what came in (births, arrivals, weddings) (P1784); absurd cases judged = 0
//
// The cost (CF18j) with galsim_bench --fundacion --conflictos --llegadas --bodas --perfil. CF3, QC2, CF12
// and CF23 with and without: galsim_conflict_criteria [--con-bodas] (the usual tandas).
//
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/outside.hpp"
#include "galsim/scenario.hpp"
#include "galsim/weddings.hpp"

using namespace galsim;

namespace {

std::string g_wedding_data = GALSIM_DATA_DIR;  // --datos DIR: a copy of data/ to try values

struct WShare {
    double pct = 0;
    double lo = 0;
    double hi = 0;
};
WShare wilson_of(std::int64_t hits, std::int64_t n) {
    if (n <= 0) return {};
    const double z = 1.96;
    const double nn = static_cast<double>(n);
    const double p = static_cast<double>(hits) / nn;
    const double mid = (p + z * z / (2 * nn)) / (1 + z * z / nn);
    const double half = z * std::sqrt(p * (1 - p) / nn + z * z / (4 * nn * nn)) / (1 + z * z / nn);
    return {100 * p, 100 * (mid - half), 100 * (mid + half)};
}
// judge_share of the tool (P1459): the figure inside, «cumple»; under 300 cases the interval touching it, «AVISO».
const char* judged(std::int64_t hits, std::int64_t n, double lo, double hi, bool& failed) {
    if (n <= 0) return "sin casos";
    const WShare s = wilson_of(hits, n);
    if (s.pct >= lo && s.pct <= hi) return "cumple";
    if (n < 300 && s.hi >= lo && s.lo <= hi) return "AVISO";
    failed = true;
    return "NO CUMPLE";
}
double ratio(double a, double b) { return b > 0 ? a / b : 0.0; }

struct Run {
    bool ok = false;
    std::int64_t weddings = 0;
    std::array<std::int64_t, neighbour_code::kCount> by_neighbour{};
    std::int64_t unions = 0;      // all the unions of Castrolandín
    std::int64_t exogamous = 0;   // ... with someone of another castro
    // CF18c
    std::int64_t minors = 0, distrust = 0, life_open = 0, life_closed = 0, hungry_heads = 0, parents_alone = 0,
                 candidate = 0, foreign = 0, children = 0;
    // CF18d: who goes, by sex, without and with a practical reason.
    std::array<std::int64_t, 2> plain{}, plain_goes{};
    std::array<std::int64_t, 4> reasons{};  // by wedding_code::kReason…
    // CF18f, CF18g
    std::int64_t adults = 0, single_adults = 0, men_never = 0, men_old = 0;
    std::int64_t births = 0, cousin_births = 0;
    // GF2, 0093
    std::int64_t people_requests = 0, people_unions_in = 0, people_unions_out = 0, both = 0;
    std::int64_t living_end = 0;
    std::array<std::int64_t, neighbour_code::kCount> kinship_end{};
    std::int64_t with_feast_neighbour = 0;  // CF18h: weddings with the neighbour of the feasts
    std::int64_t in_feast_window = 0;       // ... in the banquete_boda_dias after a feast day (the same days in «never»)
    WeddingsSystem::Stats stats;            // who may each month, and why not
    // H1.4 (as galsim_arrival_criteria)
    std::int64_t living_start = 0, living_min = 0, living_max = 0, infant_deaths = 0, deaths = 0, death_age_days = 0,
                 absurd = 0;
    // H1.4 of a game out (P1784): its seed, the first year over three times or under half, and what came in.
    std::uint64_t seed = 0;
    std::int32_t year_out = -1;
    std::int64_t arrival_in = 0, arrival_out = 0;  // people moved in by an arrival (asking to stay) and back out
    // P1795 (conflictos.md §18.15): the houses at the start of each year: how many, headed by a woman,
    // headed by a man who came by a wedding with his wife alive in the house and brazo (must be 0).
    std::int64_t houses = 0, women_heads = 0, came_heads = 0;
    // P1797: the news of weddings between two neighbours: all, with Castrovite, by the form of the day (day % 3).
    std::int64_t between_news = 0, between_cv = 0;
    std::array<std::int64_t, 3> between_form{};
};

// P1795: the heads of the houses of Castrolandín today.
void tally_heads(const World& world, const FoundingSetup& s, Run& r) {
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world, s.agenda->data().params, s.demography, today);
    const std::span<const Person> all = world.people().all();
    std::map<PersonId, std::vector<PersonId>> by_house;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == s.founded && houses[id - 1] != kNobody) by_house[houses[id - 1]].push_back(id);
    }
    const Fixed brazo = s.assembly->data().params.arms_min_strength;
    for (const auto& [house, members] : by_house) {
        const PersonId head = s.assembly->head_of(world, members, today);
        if (head == kNobody) continue;
        ++r.houses;
        if (all[head - 1].sex == Sex::Female) ++r.women_heads;
        if (s.weddings == nullptr || all[head - 1].sex != Sex::Male) continue;
        const PersonId wife = s.weddings->wedding_partner(head);
        if (wife == kNobody || all[wife - 1].is_dead() || std::find(members.begin(), members.end(), wife) == members.end()) continue;
        if (s.agenda->data().capacity_for(People::age_years(all[wife - 1], today), Effort::Strength) >= brazo) ++r.came_heads;
    }
}

FoundingOptions options_of(bool arrivals, bool weddings) {
    FoundingOptions o;
    o.neighbours = true;
    o.conflicts = true;
    o.prestige = true;
    o.arrivals = arrivals;
    o.neighbour_weddings = weddings;
    return o;
}

// An ordinary partner inside for `id` (the check apart from no_candidates): a
// single of the other sex alive in the two simulated castros, adult, inside the
// age limit, not a relative by marriage of 0018, kin_pairing kAllowed; a
// woman, seeking (or within a year).
bool has_candidate(const World& world, const FoundingSetup& s, PersonId id) {
    const std::span<const Person> all = world.people().all();
    const Person& me = all[id - 1];
    const DemographyParams& dp = s.demography->params();
    const std::int64_t today = world.days_elapsed();
    const auto days = [](Fixed years) { return (years * Fixed::from_int(kDaysPerYear)).floor_int(); };
    for (const PersonId q : world.people().living()) {
        const Person& o = all[q - 1];
        if (q == id || o.sex == me.sex || s.demography->partner_of(q) != kNobody) continue;
        if (o.home != s.founded && o.home != s.mother) continue;
        const Person& woman = me.sex == Sex::Female ? me : o;
        const Person& man = me.sex == Sex::Female ? o : me;
        if (today - man.birth_day < days(dp.men_min_union_age)) continue;
        if (&woman == &o && !s.demography->seeks_soon(world, q)) continue;  // she seeks, or will within a year
        const bool second = !s.demography->partners_of(id).empty() || !s.demography->partners_of(q).empty();
        const std::int64_t gap = std::llabs(o.birth_day - me.birth_day);
        if (gap > days(second ? dp.age_gap_limit_widowed : dp.age_gap_limit)) continue;
        // The relatives by marriage of 0018 (stepparents, parents-in-law).
        bool in_law = false;
        for (const PersonId p : s.demography->partners_of(man.id)) {
            in_law = in_law || p == woman.mother || (p <= all.size() && all[p - 1].mother == woman.id);
        }
        for (const PersonId p : s.demography->partners_of(woman.id)) {
            in_law = in_law || p == man.father || (p <= all.size() && all[p - 1].father == man.id);
        }
        if (in_law) continue;
        if (kin_pairing(kinship(world.people(), id, q, Ancestry::kMaxDepth)) == KinPairing::kAllowed) return true;
    }
    return false;
}

// feasts: 0 none; 1 the neighbour of the feasts chosen, no feast («never»); 2 a feast every two years.
Run play(std::uint64_t seed, std::int32_t years, bool arrivals, bool weddings, int feasts, bool check_rules) {
    Run r;
    FoundingSetup s = create_founding(seed, from_bce(300), g_wedding_data, options_of(arrivals, weddings));
    if (!s) return r;
    World& world = *s.world;
    const WeddingsSystem& w = *s.weddings;
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    const auto living_here = [&] {
        std::int64_t n = 0;
        for (const PersonId id : world.people().living()) n += world.people().all()[id - 1].home == s.founded ? 1 : 0;
        return n;
    };
    r.living_start = living_here();
    r.living_min = r.living_max = r.living_start;
    r.seed = seed;
    std::uint8_t feast_to = neighbour_code::kCount;
    std::int64_t next_feast = start + 30;
    for (std::int64_t day = start; day < end; ++day) {
        if ((day - start) % kDaysPerYear == 0) {
            if (day > start) tally_heads(world, s, r);
            const std::int64_t n = living_here();
            r.living_min = std::min(r.living_min, n);
            r.living_max = std::max(r.living_max, n);
            if (r.year_out < 0 && (n > 3 * r.living_start || 2 * n < r.living_start)) {
                r.year_out = static_cast<std::int32_t>((day - start) / kDaysPerYear);
            }
        }
        // CF18h: a feast every two years with the neighbour of least distrust (the
        // first chosen stays: the weddings with it are what is compared).
        if (feasts > 0 && day == next_feast) {
            if (feast_to == neighbour_code::kCount) {
                std::int32_t least = 101;
                for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
                    const Neighbour& n = s.neighbours->neighbours().neighbours[c];
                    if (n.kind != neighbour_code::kCastro || n.marriage_weight <= Fixed::zero()) continue;
                    if (w.distrust_of(c) < least) {
                        least = w.distrust_of(c);
                        feast_to = c;
                    }
                }
            }
            if (feasts == 2 && feast_to < neighbour_code::kCount) {
                outside_value::Delivery d;
                d.cls = outside_code::kFeast;
                d.neighbour = feast_to;
                d.outcome = outside_code::kArrived;
                world.record_event(event_kind::kDelivery, s.founded, 0, outside_value::delivery(d));
            }
            next_feast += 2 * kDaysPerYear;
        }
        // CF18c: what the dawn of a first of the month reads, as it is tonight.
        const bool first = day_of_month(date_from_days(world.config().start_year, day + 1).day_of_year) == 1;
        std::array<std::int32_t, neighbour_code::kCount> distrust{};
        std::array<bool, neighbour_code::kCount> life{};
        std::array<std::size_t, neighbour_code::kCount> lives{};
        std::map<PersonId, bool> candidate;
        const std::size_t before = w.weddings().size();
        if (check_rules && weddings && first) {
            for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
                distrust[c] = w.distrust_of(c);
                life[c] = w.life_open(c);
            }
            for (const Grudge& g : s.conflicts->grudges()) {
                if (g.a == conflict_value::kNoNeighbour && g.b < neighbour_code::kCount && g.until > day + 1 &&
                    s.conflicts->grudge_weight(g) > 3) {
                    ++lives[g.b];
                }
            }
            const std::vector<PersonId> houses =
                provisional_households(world, s.agenda->data().params, s.demography, world.days_elapsed());
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home != s.founded) continue;
                if (s.demography->partner_of(id) != kNobody) continue;
                candidate[id] = has_candidate(world, s, id);
            }
        }
        world.step_days(1);
        if (!check_rules || !weddings || w.weddings().size() == before) continue;
        const std::span<const Person> all = world.people().all();
        const std::int64_t today = world.days_elapsed();
        for (std::size_t i = before; i < w.weddings().size(); ++i) {
            const Wedding& x = w.weddings()[i];
            if (People::age_years(all[x.person - 1], today) < 18) ++r.minors;
            if (x.partner != kNobody && People::age_years(all[x.partner - 1], today) < 18) ++r.minors;
            if (distrust[x.neighbour] >= s.neighbours->neighbours().params.marriage_distrust_max) ++r.distrust;
            if (life[x.neighbour]) ++r.life_open;
            const auto it = candidate.find(x.person);
            if (it != candidate.end() && it->second) ++r.candidate;
            if (s.arrivals != nullptr && s.arrivals->arrival_of(x.person) != nullptr) ++r.foreign;
            // Heads from a hungry castro (the dowry in of today, P1736).
            if (x.hungry && x.partner != kNobody) {
                for (const Event& e : world.events().between(today, today)) {
                    if (e.kind == event_kind::kHerdDowry && e.subject == x.partner) ++r.hungry_heads;
                }
            }
            if (!x.comes) {
                for (const PersonId c : world.people().children_of(x.person)) {
                    const Person& child = all[c - 1];
                    if (!child.is_dead() && child.home == s.founded && today - child.birth_day < 14 * kDaysPerYear) ++r.children;
                }
                // A widowed parent left alone: in the house that was theirs, no other adult child.
                const std::vector<PersonId> houses =
                    provisional_households(world, s.agenda->data().params, s.demography, today);
                for (const PersonId p : {all[x.person - 1].mother, all[x.person - 1].father}) {
                    if (p == kNobody || all[p - 1].is_dead() || all[p - 1].home != s.founded) continue;
                    if (s.demography->partner_of(p) != kNobody || s.demography->partners_of(p).empty()) continue;
                    if (houses[p - 1] != x.house) continue;
                    bool other = false;
                    for (const PersonId c : world.people().children_of(p)) {
                        other = other || (c != x.person && !all[c - 1].is_dead() && houses[c - 1] == houses[p - 1] &&
                                          People::age_years(all[c - 1], today) >= 18);
                    }
                    if (!other) ++r.parents_alone;
                }
            }
        }
        std::array<std::size_t, neighbour_code::kCount> lives_after{};
        for (const Grudge& g : s.conflicts->grudges()) {
            if (g.a == conflict_value::kNoNeighbour && g.b < neighbour_code::kCount && g.until > today &&
                s.conflicts->grudge_weight(g) > 3) {
                ++lives_after[g.b];
            }
        }
        for (std::size_t i = before; i < w.weddings().size(); ++i) {
            const std::uint8_t n = w.weddings()[i].neighbour;
            if (lives_after[n] < lives[n]) ++r.life_closed;
        }
    }
    // The tally.
    const std::span<const Person> all = world.people().all();
    const std::int64_t now = world.days_elapsed();
    for (const Wedding& x : w.weddings()) {
        ++r.weddings;
        ++r.by_neighbour[x.neighbour];
        const bool woman = all[x.person - 1].sex == Sex::Female;
        if (x.reason == wedding_code::kReasonNone) {
            ++r.plain[woman ? 0 : 1];
            r.plain_goes[woman ? 0 : 1] += x.comes ? 0 : 1;
        } else if (x.overrode) {
            ++r.reasons[x.reason];
        }
        if (feasts > 0 && x.neighbour == feast_to) {
            ++r.with_feast_neighbour;
            // The feast days are start + 30 + 2k years, in both arms.
            const std::int64_t since = (x.day - start - 30) % (2 * kDaysPerYear);
            if (x.day >= start + 30 && since <= s.neighbours->neighbours().params.wedding_feast_days) ++r.in_feast_window;
        }
        if (!x.comes) {
            ++r.unions;
            ++r.exogamous;
        }
    }
    // The unions of Castrolandín (the union events of here, or of whoever left here
    // that day by a union) and those with someone of another castro (a move by union that day).
    std::map<std::pair<std::int64_t, PersonId>, SettlementId> moved;  // (day, person) -> origin
    for (const Event& e : world.events().between(start, now)) {
        if (e.kind == event_kind::kMove && event_kind::move_reason_of(e.value) == event_kind::move_reason::kUnion) {
            moved[{e.day, static_cast<PersonId>(e.subject)}] = event_kind::move_origin(e.value);
            if (static_cast<SettlementId>(e.object) == s.founded) ++r.people_unions_in;
            if (event_kind::move_origin(e.value) == s.founded) ++r.people_unions_out;
        }
        if (e.kind == event_kind::kMove) {
            const std::uint32_t why = event_kind::move_reason_of(e.value);
            if (why == event_kind::move_reason::kArrival && static_cast<SettlementId>(e.object) == s.founded) ++r.arrival_in;
            if (why == event_kind::move_reason::kReturn && event_kind::move_origin(e.value) == s.founded) ++r.arrival_out;
        }
    }
    for (const Event& e : world.events().between(start, now)) {
        if (e.kind != event_kind::kUnion) continue;
        const auto a = moved.find({e.day, static_cast<PersonId>(e.subject)});
        const auto b = moved.find({e.day, static_cast<PersonId>(e.object)});
        const bool here = static_cast<SettlementId>(e.value) == s.founded ||
                          (a != moved.end() && a->second == s.founded) || (b != moved.end() && b->second == s.founded);
        if (!here) continue;
        ++r.unions;
        if (a != moved.end() || b != moved.end()) ++r.exogamous;
        for (const PersonId id : {static_cast<PersonId>(e.subject), static_cast<PersonId>(e.object)}) {
            if (id != kNobody && People::age_years(all[id - 1], e.day) < 18) ++r.absurd;
        }
    }
    if (s.arrivals != nullptr) {
        for (const Arrival& x : s.arrivals->arrivals()) {
            if (x.cause == arrival_code::kOrphan) continue;
            r.people_requests += static_cast<std::int64_t>(x.members.size());
            for (const PersonId m : x.members) {
                const Wedding* wd = w.wedding_of(m);
                if (wd == nullptr) continue;
                ++r.both;
                // Who it is, for the report (0093 must be 0).
                std::printf("      0093: semilla %llu, %u (llegada del día %lld, causa %u; boda del día %lld, %s, %s)\n",
                            static_cast<unsigned long long>(seed), static_cast<unsigned>(m), static_cast<long long>(x.day),
                            static_cast<unsigned>(x.cause), static_cast<long long>(wd->day), wd->person == m ? "el nuestro" : "quien vino",
                            wd->comes ? "viene" : "se va");
            }
        }
    }
    for (const PersonId id : world.people().living()) {
        const Person& p = all[id - 1];
        if (p.home != s.founded) continue;
        ++r.living_end;
        const std::int64_t age = People::age_years(p, now);
        if (age >= 25 && age <= 45) {
            ++r.adults;
            r.single_adults += s.demography->partner_of(id) == kNobody ? 1 : 0;
        }
        if (p.sex == Sex::Male && age >= 46) {
            ++r.men_old;
            r.men_never += s.demography->partners_of(id).empty() ? 1 : 0;
        }
    }
    for (std::size_t i = 0; i < all.size(); ++i) {
        const Person& p = all[i];
        for (const PersonId parent : {p.mother, p.father}) {
            if (parent != kNobody && all[parent - 1].birth_day >= p.birth_day) ++r.absurd;
        }
        if (p.birth_day < start || p.home != s.founded || p.mother == kNobody || p.father == kNobody) continue;
        ++r.births;
        const std::optional<Kinship> k = kinship(world.people(), p.mother, p.father, 3);
        if (k && k->up_a == 2 && k->up_b == 2) ++r.cousin_births;
        if (p.is_dead() && p.death_day - p.birth_day < kDaysPerYear) ++r.infant_deaths;
    }
    for (std::size_t i = 0; i < all.size(); ++i) {
        const Person& p = all[i];
        if (p.home == s.founded && p.is_dead() && p.death_day >= start) {
            ++r.deaths;
            r.death_age_days += p.death_day - p.birth_day;
        }
    }
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) r.kinship_end[c] = s.neighbours->state(c).kinship;
    for (const Event& e : world.events().between(start, now)) {
        if (e.kind != event_kind::kNeighbourMarriage || e.subject != 0 || !wedding_value::between_of(e.value)) continue;
        ++r.between_news;
        if (wedding_value::neighbour_of(e.value) == neighbour_code::kCastrovite || wedding_value::groom_of(e.value) == neighbour_code::kCastrovite) {
            ++r.between_cv;
        }
        ++r.between_form[static_cast<std::size_t>(e.day % 3)];
    }
    r.stats = w.stats();
    r.ok = true;
    return r;
}

void add(Run& t, const Run& r) {
    t.weddings += r.weddings;
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        t.by_neighbour[c] += r.by_neighbour[c];
        t.kinship_end[c] += r.kinship_end[c];
    }
    t.unions += r.unions;
    t.exogamous += r.exogamous;
    t.minors += r.minors;
    t.distrust += r.distrust;
    t.life_open += r.life_open;
    t.life_closed += r.life_closed;
    t.hungry_heads += r.hungry_heads;
    t.parents_alone += r.parents_alone;
    t.candidate += r.candidate;
    t.foreign += r.foreign;
    t.children += r.children;
    for (std::size_t i = 0; i < 2; ++i) {
        t.plain[i] += r.plain[i];
        t.plain_goes[i] += r.plain_goes[i];
    }
    for (std::size_t i = 0; i < 4; ++i) t.reasons[i] += r.reasons[i];
    t.adults += r.adults;
    t.single_adults += r.single_adults;
    t.men_never += r.men_never;
    t.men_old += r.men_old;
    t.births += r.births;
    t.cousin_births += r.cousin_births;
    t.people_requests += r.people_requests;
    t.people_unions_in += r.people_unions_in;
    t.people_unions_out += r.people_unions_out;
    t.both += r.both;
    t.living_end += r.living_end;
    t.with_feast_neighbour += r.with_feast_neighbour;
    t.infant_deaths += r.infant_deaths;
    t.deaths += r.deaths;
    t.death_age_days += r.death_age_days;
    t.absurd += r.absurd;
    t.houses += r.houses;
    t.women_heads += r.women_heads;
    t.came_heads += r.came_heads;
    t.between_news += r.between_news;
    t.between_cv += r.between_cv;
    for (std::size_t i = 0; i < 3; ++i) t.between_form[i] += r.between_form[i];
    t.stats.months += r.stats.months;
    t.stats.may += r.stats.may;
    t.stats.hits += r.stats.hits;
    t.stats.no_neighbour += r.stats.no_neighbour;
    t.stats.between += r.stats.between;
    for (std::size_t i = 0; i < t.stats.why.size(); ++i) t.stats.why[i] += r.stats.why[i];
}

// H1.4 of an arm (P1784): judged at >= 95 % with judge_share; out by above and by below apart, and each game out.
void print_h14(const char* name, const std::vector<Run>& runs, std::int32_t years, bool& failed) {
    std::int64_t ok = 0, above = 0, below = 0, births = 0, infant = 0, deaths = 0, age = 0, absurd = 0;
    double growth = 0;
    std::vector<const Run*> out;
    for (const Run& r : runs) {
        const bool low = r.living_end == 0 || 2 * r.living_min < r.living_start;
        const bool high = r.living_max > 3 * r.living_start;
        if (!low && !high) {
            ++ok;
        } else {
            above += high ? 1 : 0;
            below += low ? 1 : 0;
            out.push_back(&r);
        }
        births += r.births;
        infant += r.infant_deaths;
        deaths += r.deaths;
        age += r.death_age_days;
        absurd += r.absurd;
        if (r.living_start > 0 && r.living_end > 0) {
            growth += std::pow(static_cast<double>(r.living_end) / static_cast<double>(r.living_start), 1.0 / years) - 1;
        }
    }
    const double n = static_cast<double>(std::max<std::size_t>(1, runs.size()));
    const auto cnt = static_cast<std::int64_t>(runs.size());
    const WShare ws = wilson_of(ok, cnt);
    const char* j = judged(ok, cnt, 95, 100, failed);
    std::printf("     %-24s dentro %lld de %zu = %.0f %% (>= 95 %%; Wilson %.0f-%.0f %%) · %s; por arriba (> triple) %lld, por abajo "
                "(extinción o < mitad) %lld; crecimiento anual %+.2f %%; mortalidad infantil %.0f ‰; edad media al morir %.1f; "
                "casos absurdos %lld\n",
                name, static_cast<long long>(ok), runs.size(), ws.pct, ws.lo, ws.hi, j, static_cast<long long>(above),
                static_cast<long long>(below), 100 * growth / n, 1000 * ratio(static_cast<double>(infant), static_cast<double>(births)),
                ratio(static_cast<double>(age), static_cast<double>(deaths)) / kDaysPerYear, static_cast<long long>(absurd));
    if (out.empty()) return;
    // The arm's mean per game of what came in, to set each game out against.
    double mb = 0, ma = 0, mw = 0;
    for (const Run& r : runs) {
        mb += static_cast<double>(r.births);
        ma += static_cast<double>(r.arrival_in - r.arrival_out);
        mw += static_cast<double>(r.people_unions_in - r.people_unions_out);
    }
    std::printf("       media de la tanda por partida: nacidos %.1f, llegadas netas %.1f, parejas con otro castro netas %+.1f\n",
                mb / n, ma / n, mw / n);
    for (const Run* r : out) {
        std::printf("       semilla %llu: %s; empieza %lld, mínimo %lld, máximo %lld, acaba %lld; se sale el año %d; nacidos %lld, muertos %lld, "
                    "llegadas %lld (vuelven %lld), parejas con otro castro entran %lld y salen %lld, bodas con vecinos %lld\n",
                    static_cast<unsigned long long>(r->seed), r->living_max > 3 * r->living_start ? "por arriba" : "por abajo",
                    static_cast<long long>(r->living_start), static_cast<long long>(r->living_min), static_cast<long long>(r->living_max),
                    static_cast<long long>(r->living_end), r->year_out, static_cast<long long>(r->births), static_cast<long long>(r->deaths),
                    static_cast<long long>(r->arrival_in), static_cast<long long>(r->arrival_out),
                    static_cast<long long>(r->people_unions_in), static_cast<long long>(r->people_unions_out),
                    static_cast<long long>(r->weddings));
    }
}

double mean_living(const std::vector<Run>& runs) {
    double t = 0;
    for (const Run& r : runs) t += static_cast<double>(r.living_end);
    return runs.empty() ? 0 : t / static_cast<double>(runs.size());
}

}  // namespace

int run_weddings(int argc, char** argv, bool /*check_given*/) {
    std::int64_t seeds = 100;
    std::int32_t years = 50;
    std::int64_t pairs = 100;
    std::int64_t feasts = 80;
    std::int32_t feast_years = 20;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--bodas") continue;
        if (a == "--semillas" && more) seeds = std::atoll(argv[++i]);
        else if (a == "--anios" && more) years = std::atoi(argv[++i]);
        else if (a == "--pares" && more) pairs = std::atoll(argv[++i]);
        else if (a == "--convite" && more) feasts = std::atoll(argv[++i]);
        else if (a == "--anios-convite" && more) feast_years = std::atoi(argv[++i]);
        else if (a == "--comprobar") check = true;
        else if (a == "--datos" && more) g_wedding_data = argv[++i];
        else {
            std::fprintf(stderr, "uso: galsim_conflict_criteria --bodas [--semillas N] [--anios Y] [--pares N] [--convite N] [--anios-convite Y] [--datos DIR] [--comprobar]\n");
            return 2;
        }
    }
    bool failed = false;
    if (seeds <= 0) pairs = 0;
    Run total;
    std::vector<Run> with_all;  // the larga: arrivals and weddings
    std::int64_t played = 0;

    const auto verdict = [&](bool ok) {
        failed = failed || !ok;
        return ok ? "cumple" : "NO CUMPLE";
    };
    std::printf("Bodas con los vecinos de registro (CF18, ADR 0094): larga %lld × %d años con vecinos, conflictos, mando, llegadas y bodas\n",
                static_cast<long long>(seeds), years);
    if (seeds > 0) {
    for (std::int64_t k = 0; k < seeds; ++k) {
        const Run r = play(static_cast<std::uint64_t>(3000 + k), years, true, true, 0, true);
        if (!r.ok) continue;
        ++played;
        add(total, r);
        with_all.push_back(r);
    }
    const double castro_years = static_cast<double>(played) * years;
    const double cf18 = ratio(static_cast<double>(total.weddings), castro_years);
    std::printf("CF18  bodas con vecinos de registro por castro y año: %lld en %.0f = %.3f (0,08-0,3; decisión 0097) · %s\n",
                static_cast<long long>(total.weddings), castro_years, cf18, verdict(cf18 >= 0.08 && cf18 <= 0.3));
    {
        const double months = static_cast<double>(std::max<std::int64_t>(1, total.stats.months));
        static constexpr const char* kWhy[wedding_code::kWhyCount] = {"puede", "edad", "pareja", "no busca", "candidato dentro", "de fuera",
                                                                     "cama o herida", "duelo", "su casa perdió a alguien", "tu persona",
                                                                     "no hay con qué"};
        std::printf("      quién puede cada mes (media): %.2f personas; solteros y viudos de la edad que no, por qué (media al mes):",
                    static_cast<double>(total.stats.may) / months);
        for (std::size_t i = 2; i < wedding_code::kWhyCount; ++i) {
            std::printf(" %s %.2f;", kWhy[i], static_cast<double>(total.stats.why[i]) / months);
        }
        std::printf(" sorteos que salen %lld, sin vecino posible %lld; bodas entre dos vecinos al año %.2f\n",
                    static_cast<long long>(total.stats.hits), static_cast<long long>(total.stats.no_neighbour),
                    ratio(static_cast<double>(total.stats.between), castro_years));
    }
    {
        std::int64_t near = 0;
        for (std::uint8_t c = neighbour_code::kMeira; c <= neighbour_code::kCastroloureiro; ++c) near += total.by_neighbour[c];
        const std::int64_t cv = total.by_neighbour[neighbour_code::kCastrovite];
        const WShare ws = wilson_of(cv, total.unions);
        const char* j = judged(cv, total.unions, 0.5, 2.0, failed);
        std::printf("CF18b Castrovite %lld de %lld uniones de Castrolandín = %.2f %% (0,5-2 %%; Wilson 95 %% %.2f-%.2f %%) · %s; "
                    "los cuatro cercanos %lld de %lld bodas = %.0f %% (>= 90 %%) · %s\n",
                    static_cast<long long>(cv), static_cast<long long>(total.unions), ws.pct, ws.lo, ws.hi, j,
                    static_cast<long long>(near), static_cast<long long>(total.weddings),
                    100 * ratio(static_cast<double>(near), static_cast<double>(total.weddings)),
                    verdict(total.weddings == 0 || 10 * near >= 9 * total.weddings));
        std::printf("      por vecino: Meira %lld, Xinzo %lld, Montesandeu %lld, Castroloureiro %lld, Castrovite %lld\n",
                    static_cast<long long>(total.by_neighbour[1]), static_cast<long long>(total.by_neighbour[2]),
                    static_cast<long long>(total.by_neighbour[3]), static_cast<long long>(total.by_neighbour[4]),
                    static_cast<long long>(total.by_neighbour[5]));
    }
    {
        const std::int64_t bad = total.minors + total.distrust + total.life_open + total.life_closed + total.hungry_heads +
                                 total.parents_alone + total.candidate + total.foreign + total.children;
        std::printf("CF18c reglas: menores de 18 %lld, recelo >= 50 %lld, agravio de una vida abierto %lld, cerrado por una boda %lld, "
                    "cabezas de un vecino con hambre %lld, padres viudos solos %lld, con candidato ordinario dentro %lld, «de fuera» %lld, "
                    "se lleva críos %lld (0) · %s\n",
                    static_cast<long long>(total.minors), static_cast<long long>(total.distrust),
                    static_cast<long long>(total.life_open), static_cast<long long>(total.life_closed),
                    static_cast<long long>(total.hungry_heads), static_cast<long long>(total.parents_alone),
                    static_cast<long long>(total.candidate), static_cast<long long>(total.foreign),
                    static_cast<long long>(total.children), verdict(bad == 0));
    }
    {
        const WShare women = wilson_of(total.plain_goes[0], total.plain[0]);
        const WShare men = wilson_of(total.plain_goes[1], total.plain[1]);
        const auto inside = [](const WShare& s, std::int64_t n, double p) { return n == 0 || (s.lo <= p && s.hi >= p); };
        const bool ok = inside(women, total.plain[0], 60) && inside(men, total.plain[1], 40);
        std::printf("CF18d se van, sin razón práctica: mujeres %lld de %lld = %.0f %% (60; Wilson %.0f-%.0f %%), hombres %lld de %lld = %.0f %% "
                    "(40; Wilson %.0f-%.0f %%) · %s; la razón cambió la regla (viene la otra persona): lleva la casa %lld, críos %lld, padres %lld\n",
                    static_cast<long long>(total.plain_goes[0]), static_cast<long long>(total.plain[0]), women.pct, women.lo, women.hi,
                    static_cast<long long>(total.plain_goes[1]), static_cast<long long>(total.plain[1]), men.pct, men.lo, men.hi,
                    verdict(ok), static_cast<long long>(total.reasons[wedding_code::kReasonHead]),
                    static_cast<long long>(total.reasons[wedding_code::kReasonChildren]),
                    static_cast<long long>(total.reasons[wedding_code::kReasonParents]));
    }
    {
        const double e = 100 * ratio(static_cast<double>(total.exogamous), static_cast<double>(total.unions));
        std::printf("CF18e parejas de Castrolandín con alguien de otro castro: %lld de %lld = %.1f %% (40-85 %%) · %s\n",
                    static_cast<long long>(total.exogamous), static_cast<long long>(total.unions), e, verdict(e >= 40 && e <= 85));
    }
    std::printf("GF2   personas que piden sitio / que mueven las parejas con otro castro (entran %lld, salen %lld): %lld / %lld = %.2f (0,3-1,0) · %s\n",
                static_cast<long long>(total.people_unions_in), static_cast<long long>(total.people_unions_out),
                static_cast<long long>(total.people_requests), static_cast<long long>(total.people_unions_in + total.people_unions_out),
                ratio(static_cast<double>(total.people_requests), static_cast<double>(total.people_unions_in + total.people_unions_out)),
                [&] {
                    const double g = ratio(static_cast<double>(total.people_requests),
                                           static_cast<double>(total.people_unions_in + total.people_unions_out));
                    return verdict(g >= 0.3 && g <= 1.0);
                }());
    {
        // P1795: the man who came by a wedding never heads while his wife lives and is brazo; women heads 10-30 % (0012 §3).
        const double women = 100 * ratio(static_cast<double>(total.women_heads), static_cast<double>(total.houses));
        std::printf("B1    casas encabezadas por el que vino a casarse con su mujer viva y brazo: %lld (0) · %s; casas encabezadas por "
                    "mujeres %lld de %lld = %.1f %% (10-30 %%; 0012 §3) · %s\n",
                    static_cast<long long>(total.came_heads), verdict(total.came_heads == 0), static_cast<long long>(total.women_heads),
                    static_cast<long long>(total.houses), women, verdict(women >= 10 && women <= 30));
        // P1797: the news of weddings between two neighbours, by nearness.
        const double cv = 100 * ratio(static_cast<double>(total.between_cv), static_cast<double>(total.between_news));
        const double per_year = ratio(static_cast<double>(total.between_news), castro_years);
        std::int64_t top = 0;
        for (const std::int64_t f : total.between_form) top = std::max(top, f);
        const double top_pct = 100 * ratio(static_cast<double>(top), static_cast<double>(total.between_news));
        std::printf("B5    noticias de bodas entre vecinos: %lld, %.2f al año (0,1-0,3) · %s; con Castrovite %lld = %.1f %% (5-20 %%) · %s; "
                    "la forma más dicha %.0f %% (<= 50 %%) · %s\n",
                    static_cast<long long>(total.between_news), per_year, verdict(per_year >= 0.1 && per_year <= 0.3),
                    static_cast<long long>(total.between_cv), cv, verdict(cv >= 5 && cv <= 20), top_pct, verdict(top_pct <= 50));
    }
    std::printf("0093  personas a la vez llegada y boda: %lld (0) · %s\n", static_cast<long long>(total.both), verdict(total.both == 0));
    {
        std::printf("CF18i parentesco al final (media):");
        for (std::uint8_t c = neighbour_code::kMeira; c <= neighbour_code::kCastrovite; ++c) {
            std::printf(" %s %.1f", std::string(kNeighbourIds[c]).c_str(), ratio(static_cast<double>(total.kinship_end[c]), static_cast<double>(played)));
        }
        std::printf("\n");
    }

    }  // the larga

    // ---- pares: the same seeds without the weddings, and with and without the arrivals in both.
    if (pairs > 0) {
        std::vector<Run> wa, wn, na, nn;  // weddings x arrivals
        Run t_wa, t_na;
        for (std::int64_t k = 0; k < pairs && k < static_cast<std::int64_t>(with_all.size()); ++k) {
            const auto seed = static_cast<std::uint64_t>(3000 + k);
            wa.push_back(with_all[static_cast<std::size_t>(k)]);
            add(t_wa, wa.back());
            na.push_back(play(seed, years, true, false, 0, false));
            add(t_na, na.back());
            wn.push_back(play(seed, years, false, true, 0, false));
            nn.push_back(play(seed, years, false, false, 0, false));
        }
        std::printf("Pares: %zu × %d años con y sin bodas, con y sin llegadas\n", wa.size(), years);
        const double single_w = 100 * ratio(static_cast<double>(t_wa.single_adults), static_cast<double>(t_wa.adults));
        const double single_n = 100 * ratio(static_cast<double>(t_na.single_adults), static_cast<double>(t_na.adults));
        std::printf("CF18f adultos de 25-45 sin pareja al final: con bodas %.1f %%, sin %.1f %% (menos con bodas) · %s; "
                    "hombres de 46 o más que nunca tuvieron pareja: %lld de %lld con, %lld de %lld sin\n",
                    single_w, single_n, verdict(single_w < single_n), static_cast<long long>(t_wa.men_never),
                    static_cast<long long>(t_wa.men_old), static_cast<long long>(t_na.men_never), static_cast<long long>(t_na.men_old));
        std::printf("      B1 sin bodas: casas encabezadas por mujeres %lld de %lld = %.1f %% (con bodas, arriba)\n",
                    static_cast<long long>(t_na.women_heads), static_cast<long long>(t_na.houses),
                    100 * ratio(static_cast<double>(t_na.women_heads), static_cast<double>(t_na.houses)));
        const double cous_w = 100 * ratio(static_cast<double>(t_wa.cousin_births), static_cast<double>(t_wa.births));
        const double cous_n = 100 * ratio(static_cast<double>(t_na.cousin_births), static_cast<double>(t_na.births));
        std::printf("CF18g nacidos de primos hermanos: con bodas %lld de %lld = %.2f %%, sin %lld de %lld = %.2f %% (0-5 %%, 1-3 el objetivo; "
                    "con bodas no más que sin) · %s\n",
                    static_cast<long long>(t_wa.cousin_births), static_cast<long long>(t_wa.births), cous_w,
                    static_cast<long long>(t_na.cousin_births), static_cast<long long>(t_na.births), cous_n,
                    verdict(cous_w <= 5 && cous_w <= cous_n + 0.25));
        const double gf10 = 100 * ratio(mean_living(wa) - mean_living(wn), mean_living(wn));
        const double gf10_plain = 100 * ratio(mean_living(na) - mean_living(nn), mean_living(nn));
        std::printf("GF10  vivos al final con llegadas / sin, con bodas en los dos: %.1f / %.1f (%+.1f %%, 15-35 %%) · %s\n",
                    mean_living(wa), mean_living(wn), gf10, verdict(gf10 >= 15 && gf10 <= 35));
        std::printf("      sin bodas en los dos: %.1f / %.1f (%+.1f %%); la guarda de 0093 (con bodas no más de 5 puntos por encima): %+.1f · %s\n",
                    mean_living(na), mean_living(nn), gf10_plain, gf10 - gf10_plain, verdict(gf10 - gf10_plain <= 5));
        const double together = 100 * ratio(mean_living(wa) - mean_living(nn), mean_living(nn));
        std::printf("      el crecimiento de fuera junto (llegadas y bodas frente a ninguna): %.1f / %.1f = %+.1f %% (<= +45 %%; 0097) · %s\n",
                    mean_living(wa), mean_living(nn), together, verdict(together <= 45));
        std::printf("H1.4  del castro, los cuatro casos (P1784; aproximado, los rangos son los de la biblia):\n");
        print_h14("con bodas y llegadas", wa, years, failed);
        print_h14("con bodas, sin llegadas", wn, years, failed);
        print_h14("sin bodas, con llegadas", na, years, failed);
        print_h14("sin bodas ni llegadas", nn, years, failed);
        std::int64_t absurd = 0;
        for (const Run& r : wa) absurd += r.absurd;
        std::printf("      casos absurdos con bodas: %lld (0) · %s\n", static_cast<long long>(absurd), verdict(absurd == 0));
    }

    // ---- convite (CF18h): the same neighbour in both arms (of least distrust on the 30th day).
    if (feasts > 0) {
        std::int64_t with = 0, never = 0, with_in = 0, never_in = 0;
        for (std::int64_t k = 0; k < feasts; ++k) {
            const auto seed = static_cast<std::uint64_t>(6000 + k);
            const Run a = play(seed, feast_years, true, true, 2, false);
            const Run b = play(seed, feast_years, true, true, 1, false);
            with += a.with_feast_neighbour;
            never += b.with_feast_neighbour;
            with_in += a.in_feast_window;
            never_in += b.in_feast_window;
        }
        // Judged in the year after each feast (what P1706 says the feast does); over the whole game, shown.
        const double x = ratio(static_cast<double>(with_in), static_cast<double>(never_in));
        std::printf("CF18h bodas con el vecino del convite (cada dos años, %lld × %d años) en el año que sigue a cada convite: con convite %lld, "
                    "nunca %lld = ×%.2f (1,5-2,5) · %s; en toda la partida %lld / %lld = ×%.2f (se informa)\n",
                    static_cast<long long>(feasts), feast_years, static_cast<long long>(with_in), static_cast<long long>(never_in), x,
                    never_in < 20 ? "sin juzgar (menos de 20 bodas en «nunca»)" : verdict(x >= 1.5 && x <= 2.5),
                    static_cast<long long>(with), static_cast<long long>(never), ratio(static_cast<double>(with), static_cast<double>(never)));
    }
    if (check) return failed ? 1 : 0;
    return 0;
}
