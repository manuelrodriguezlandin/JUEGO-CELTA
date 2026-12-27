// Criteria of the people from outside (decision 0087 §1, ADR 0091;
// gente-de-fuera.md §9, P1571).
//
//   galsim_arrival_criteria [--semillas N] [--anios Y] [--malos M] [--bonanza B] [--anios-bonanza Z]
//                           [--sin-pares] [--comprobar] [--detalle SEMILLA]
//
// Tandas (§9): larga N × Y years with the neighbours, the conflicts and the
// command (40 × 50); malos, M foundings whose second agricultural year (1-X to
// 30-IX, a whole one: P1652) is forced bad and M forced normal; bonanza and
// penuria, B × Z years with the castro's food forced up or down in the share
// (40 × 30); pares, the larga again without the arrivals (GF10).
//
//   GF1  requests a year (without orphans) in the larga: mean 0.1-0.3; no year > 2; whole houses <= 1 every 5 years
//   GF2  people by request / people come by a union from another castro: 0.15-0.5 (shown, not judged until CF18: P1655)
//   GF3  requests in a whole bad agricultural year / in a normal one: >= 2 (P1740; was 2.5), with the 95 % interval
//        of the ratio and the draws skipped for a request waiting (P1689; 600 and 600), and the requests
//        expected of them (the sum of their chance): <= 5 % of those of the bad years (P1740)
//   GF12 who came for a quarrel and heard «no» (or left before) never lives at their castro after (P1681): 0
//   GF4  the 116 without the player: «sí» with the castro «suficiente» or better and no quarrel 65-85 %; with «escasez» <= 15 %
//        (Wilson at 95 % below 300 votes, as judge_share of the conflicts: P1653)
//   GF5  share from Alto do Castro: 40-70 % (Wilson: P1654)
//   GF6  requests in bonanza / in penuria: 2-5, and the push of the neighbours the same in both
//   GF7  the groups by cause within ±10 points of llegadas.json (shown; a warning outside; «parentesco» and
//        «sin causa» together: P1656); of those «sin causa», «Busca dónde quedarse» 25-50 % (Wilson) and
//        motives that contradict the life of whoever came 0 (P1741)
//   GF8  of those who came by hunger and stayed, who went back: 15-40 %
//   GF9  orphans of Alto do Castro whose nearest kin heading a house lives here that did not come: 0
//   GF10 living in the castro at the end, with and without arrivals: difference 15-35 % (P1650, question 59 a);
//        its other half (H1.4 of the castro, shown with and without; CF3, CF12, QC2 and CC2 with --llegadas
//        of galsim_conflict_criteria and galsim_prestige_criteria)
//   GF11 coherence: the host's house never «escasez» at the vote; nobody «de fuera» heads a voting house
//        in their first year; every guest in their host's house: 0
//
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/demography.hpp"
#include "galsim/food.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;
using namespace galsim::arrival_code;

namespace {

struct Options {
    std::uint32_t seeds = 40;
    std::int32_t years = 50;
    std::uint32_t bad = 600;  // P1689
    std::uint32_t bonanza = 40;
    std::int32_t bonanza_years = 30;
    bool pairs = true;
    bool check = false;
    std::uint64_t detail = 0;
};

struct Run {
    bool ok = false;
    std::vector<std::int32_t> by_year;  // requests (not orphans) by game year
    std::int32_t houses = 0;
    std::vector<std::int64_t> house_days;
    std::int64_t requests = 0;
    std::int64_t from_mother = 0;
    std::int64_t people_requests = 0;
    std::int64_t people_unions = 0;
    std::array<std::array<std::int64_t, kGroups>, kCauses> groups{};
    std::int64_t hunger_stayed = 0;
    std::int64_t hunger_back = 0;
    std::int64_t orphans = 0;
    std::int64_t orphans_missed = 0;
    // GF4: votes without the player by the castro's state at the vote (larder_code) and quarrel.
    std::array<std::int64_t, larder_code::kStates> votes{};
    std::array<std::int64_t, larder_code::kStates> yes{};
    std::int64_t votes_quarrel = 0;
    std::int64_t yes_quarrel = 0;
    std::int64_t host_scarce = 0;
    std::int64_t foreign_heads = 0;
    std::int64_t guests_apart = 0;
    std::int64_t living_end = 0;
    Fixed push_sum;
    std::int64_t draws = 0;
    std::array<std::int64_t, kCauses> draw_causes{};
    // GF3: requests in the whole agricultural year forced (P1652).
    std::int64_t window_requests = 0;
    std::int64_t window_skipped = 0;         // P1689: draws not made, a request waiting
    std::int64_t window_months_waiting = 0;  // ... months
    std::int64_t window_skipped_cap = 0;     // ... the year's cap
    double window_lost = 0;                  // P1740: the requests expected of the draws skipped waiting
    double window_lost_cap = 0;              // ... by the cap
    // GF7 (P1741): the arrivals «sin causa», those left in «Busca dónde quedarse», and the motives
    // that contradict the life of whoever came (Alto do Castro), do not fit (records) or change after.
    std::int64_t none_arrivals = 0;
    std::int64_t none_seek = 0;
    std::int64_t none_records = 0;
    std::int64_t none_records_seek = 0;
    std::int64_t motive_wrong = 0;
    std::int64_t motive_changed = 0;
    // GF12 (P1681): who came for a quarrel and heard «no» or went before, and of them back home.
    std::int64_t quarrel_out = 0;
    std::int64_t quarrel_home = 0;
    // GF10's other half: H1.4 of the castro (ADR 0008), with and without arrivals.
    std::int64_t living_start = 0;
    std::int64_t living_min = 0;
    std::int64_t living_max = 0;
    std::int64_t births = 0;
    std::int64_t infant_deaths = 0;   // died before their first year
    std::int64_t deaths = 0;
    std::int64_t death_age_days = 0;  // summed age at death
    std::int64_t adult_deaths = 0;    // died at 15 or more
    std::int64_t adult_death_age_days = 0;
    std::int64_t first_child = 0;     // women of the castro with a first child in the run
    std::int64_t first_child_age_days = 0;
    std::int64_t absurd = 0;          // a parent born after the child; a union with a minor
};

FoundingOptions founding_options(bool arrivals) {
    FoundingOptions o;
    o.neighbours = true;
    o.conflicts = true;
    o.prestige = true;
    o.arrivals = arrivals;
    return o;
}

std::vector<PersonId> house_of(const World& world, const AgendaSystem& agenda, PersonId member) {
    std::vector<PersonId> out;
    const PersonId h = agenda.household_of(member);
    if (h == kNobody) return out;
    for (const PersonId id : world.people().living()) {
        if (agenda.household_of(id) == h) out.push_back(id);
    }
    return out;
}

// The orphans the arrivals should bring at the next dawn: the children of
// Alto do Castro under work_age left without parents by today's deaths whose
// nearest kin heading a house lives here (the same rule, recomputed).
std::vector<PersonId> expected_orphans(const World& world, const FoundingSetup& s) {
    std::vector<PersonId> out;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    std::vector<PersonId> dead;
    for (const Event& e : world.events().between(today, today)) {
        if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= all.size() && all[e.subject - 1].home == s.mother) {
            dead.push_back(e.subject);
        }
    }
    if (dead.empty()) return out;
    const std::int32_t work_age = s.agenda->data().params.work_age;
    const std::int64_t tomorrow = today + 1;
    std::vector<PersonId> kids;
    for (const PersonId d : dead) {
        for (const PersonId c : world.people().children_of(d)) {
            const Person& q = all[c - 1];
            if (q.is_dead() || q.home != s.mother || People::age_years(q, tomorrow) >= work_age) continue;
            bool parent = false;
            for (const PersonId p : {q.mother, q.father}) parent = parent || (p != kNobody && !all[p - 1].is_dead());
            if (!parent) kids.push_back(c);
        }
    }
    if (kids.empty()) return out;
    const std::vector<PersonId> houses = provisional_households(world, s.agenda->data().params, s.demography, tomorrow);
    std::vector<PersonId> heads;
    std::vector<PersonId> seen;
    for (const PersonId id : world.people().living()) {
        const SettlementId home = all[id - 1].home;
        const PersonId h = houses[id - 1];
        if ((home != s.mother && home != s.founded) || h == kNobody || std::find(seen.begin(), seen.end(), h) != seen.end()) continue;
        seen.push_back(h);
        std::vector<PersonId> members;
        for (const PersonId m : world.people().living()) {
            if (houses[m - 1] == h) members.push_back(m);
        }
        const PersonId head = s.assembly->head_of(world, members, tomorrow);
        if (head != kNobody) heads.push_back(head);
    }
    std::sort(heads.begin(), heads.end());
    for (const PersonId c : kids) {
        const Ancestry line(world.people(), c, Ancestry::kMaxDepth);
        PersonId best = kNobody;
        int total = 0;
        int farther = 0;
        for (const PersonId head : heads) {
            const std::optional<Kinship> k = kinship(line, Ancestry(world.people(), head, Ancestry::kMaxDepth));
            if (!k) continue;
            const int t = k->up_a + k->up_b;
            if (best == kNobody || t < total || (t == total && k->farther() < farther)) {
                best = head;
                total = t;
                farther = k->farther();
            }
        }
        if (best != kNobody && all[best - 1].home == s.founded) out.push_back(c);
    }
    return out;
}

// GF7 (P1741): whether the motive of an arrival «sin causa» holds, checked apart from
// ArrivalsSystem::motive. From Alto do Castro, against their life on the day they came
// (P1688); from a castro of records, against their age and group (record_motive).
bool motive_holds(const World& world, const DemographySystem& demography, const ArrivalsSystem& arrivals, const Arrival& x,
                  std::uint8_t m, SettlementId here) {
    const std::span<const Person> all = world.people().all();
    const PersonId id = x.members.front();
    const Person& p = all[id - 1];
    const std::int64_t age = People::age_years(p, x.day);
    if (x.origin != neighbour_code::kAltoDoCastro) return ((static_cast<unsigned>(arrivals.record_motives_fit(world, x)) >> m) & 1U) != 0;
    const auto alive = [&](PersonId q) { return q != kNobody && (!all[q - 1].is_dead() || all[q - 1].death_day > x.day); };
    switch (m) {
        case kMotiveWidowed:
            for (const PersonId q : demography.partners_of(id)) {
                if (q != kNobody && all[q - 1].is_dead() && all[q - 1].death_day <= x.day &&
                    all[q - 1].death_day + 3 * kDaysPerYear >= x.day) {
                    return true;
                }
            }
            return false;
        case kMotiveSiblings: {
            const PersonId parent = p.mother != kNobody ? p.mother : p.father;
            if (parent == kNobody) return false;
            std::int32_t n = 0;
            for (const PersonId q : world.people().children_of(parent)) {
                n += q != id && all[q - 1].sex == p.sex && alive(q) && all[q - 1].home != here ? 1 : 0;
            }
            return n >= 3;
        }
        case kMotiveNobody:
            return age >= 25 && x.members.size() == 1 && !alive(p.mother) && !alive(p.father) &&
                   !alive(demography.partner_of(id));
        default: return true;
    }
}

Run play(std::uint64_t seed, std::int32_t years, bool arrivals, std::uint8_t forced_food, std::uint8_t second_year) {
    Run r;
    FoundingOptions options = founding_options(arrivals);
    FoundingSetup s = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!s) return r;
    World& world = *s.world;
    const ArrivalsSystem& a = *s.arrivals;
    if (arrivals) s.arrivals->set_food_state_for_test(forced_food);
    // P1652: the next agricultural year drawn (the second, from 1-X) is the one forced.
    if (second_year != food_code::kAnyYear) s.food->force_next_year(second_year);
    const std::int32_t year_start = s.food->data().climate.year_start_day;
    std::int64_t window_from = -1;
    r.by_year.assign(static_cast<std::size_t>(years), 0);
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    const auto living_here = [&] {
        std::int64_t n = 0;
        for (const PersonId id : world.people().living()) n += world.people().all()[id - 1].home == s.founded ? 1 : 0;
        return n;
    };
    r.living_start = living_here();
    r.living_min = r.living_start;
    std::vector<std::uint8_t> motive_at;  // GF7: by arrival, the motive the day they came
    r.living_max = r.living_start;
    std::vector<PersonId> expected;
    for (std::int64_t day = start; day < end; ++day) {
        if ((day - start) % kDaysPerYear == 0) {
            const std::int64_t n = living_here();
            r.living_min = std::min(r.living_min, n);
            r.living_max = std::max(r.living_max, n);
        }
        if (window_from < 0 && world.date().day_of_year == year_start && day > start) {
            window_from = day;
            r.window_skipped = -a.stats().skipped_waiting;
            r.window_months_waiting = -a.stats().months_waiting;
            r.window_skipped_cap = -a.stats().skipped_cap;
            r.window_lost = -a.stats().lost_waiting.to_double();
            r.window_lost_cap = -a.stats().lost_cap.to_double();
        }
        if (second_year != food_code::kAnyYear && window_from >= 0 && day >= window_from + kDaysPerYear) break;
        // GF4, GF11: before a vote (at the next dawn), the castro's food and the host's house.
        bool stepped = false;
        if (arrivals) {
            for (const Arrival& x : a.arrivals()) {
                if (x.state != kWaiting || x.vote_day != day + 1) continue;
                const std::uint32_t number = x.number;
                std::vector<PersonId> everyone;
                for (const PersonId id : world.people().living()) {
                    if (world.people().all()[id - 1].home == s.founded) everyone.push_back(id);
                }
                // The host's house as it is, with its guests (they eat from it; P1575).
                const std::vector<PersonId> host_house = house_of(world, *s.agenda, x.host);
                const std::uint8_t castro = a.food_state(world, everyone);
                const std::uint8_t host = a.food_state(world, host_house);
                if (host <= larder_code::kScarce) ++r.host_scarce;
                world.step_days(1);
                stepped = true;
                const Arrival* after = a.find(number);
                if (after != nullptr && after->decision && after->stance == kStanceNone) {
                    const bool yes = after->decision->outcome == assembly_outcome::kPassed;
                    if (after->cause == kDispute) {
                        ++r.votes_quarrel;
                        r.yes_quarrel += yes ? 1 : 0;
                    } else if (castro < larder_code::kStates) {
                        ++r.votes[castro];
                        r.yes[castro] += yes ? 1 : 0;
                    }
                    for (const HouseVote& v : after->decision->votes) r.foreign_heads += a.no_vote(v.head, day + 1) ? 1 : 0;
                }
                break;
            }
        }
        if (!stepped) world.step_days(1);
        if (!arrivals) continue;
        // GF7 (P1741): the motive the day they came, checked against their life then.
        for (std::size_t i = motive_at.size(); i < a.arrivals().size(); ++i) {
            const Arrival& x = a.arrivals()[i];
            const std::uint8_t m = a.motive(world, x);
            motive_at.push_back(m);
            if (x.cause == kNone && m != kMotiveNone && !motive_holds(world, *s.demography, a, x, m, s.founded)) ++r.motive_wrong;
        }
        // GF9: the orphans of yesterday's deaths came today.
        for (const PersonId c : expected) {
            ++r.orphans;
            if (world.people().all()[c - 1].home != s.founded) ++r.orphans_missed;
        }
        expected = expected_orphans(world, s);
        // GF11: every guest in their host's house (once a month).
        if (world.date().day_of_year % 30 == 0) {
            for (const auto& [guest, host] : a.lodgers()) {
                const Person& g = world.people().all()[guest - 1];
                const Person& h = world.people().all()[host - 1];
                if (g.is_dead() || h.is_dead() || g.home != s.founded || h.home != s.founded) continue;
                if (s.demography->partner_of(guest) != kNobody) continue;
                if (s.agenda->household_of(guest) != s.agenda->household_of(host)) ++r.guests_apart;
            }
            // GF11: nobody «de fuera» in their first year heads a voting house.
            for (const AssemblyHouse& h : s.assembly->houses(world, world.days_elapsed())) {
                r.foreign_heads += a.no_vote(h.head, world.days_elapsed()) ? 1 : 0;
            }
        }
    }
    if (window_from >= 0) {
        r.window_skipped += a.stats().skipped_waiting;
        r.window_months_waiting += a.stats().months_waiting;
        r.window_skipped_cap += a.stats().skipped_cap;
        r.window_lost += a.stats().lost_waiting.to_double();
        r.window_lost_cap += a.stats().lost_cap.to_double();
    }
    // The tally.
    for (const Arrival& x : a.arrivals()) {
        if (x.cause == kOrphan) continue;
        // GF12: out of the world, never at their castro (a settlement other than this one).
        if (x.cause == kDispute && (x.state == kGone || x.state == kEarly)) {
            ++r.quarrel_out;
            bool home = false;
            for (const PersonId m : x.members) {
                const SettlementId h = world.people().all()[m - 1].home;
                home = home || (h != kNoSettlement && h != s.founded);
            }
            r.quarrel_home += home ? 1 : 0;
        }
        // By calendar year, as the cap counts them (llegada_tope_anio).
        const std::int64_t y = date_from_days(world.config().start_year, x.day).year -
                               date_from_days(world.config().start_year, start).year;
        if (y >= 0 && y < years + 1) {
            if (r.by_year.size() <= static_cast<std::size_t>(y)) r.by_year.resize(static_cast<std::size_t>(y) + 1, 0);
            ++r.by_year[static_cast<std::size_t>(y)];
        }
        ++r.requests;
        if (window_from >= 0 && x.day >= window_from && x.day < window_from + kDaysPerYear) ++r.window_requests;
        if (x.origin == neighbour_code::kAltoDoCastro) ++r.from_mother;
        r.people_requests += static_cast<std::int64_t>(x.members.size());
        if (x.group == kHouse) {
            ++r.houses;
            r.house_days.push_back(x.day);
        }
        if (x.group < kGroups) ++r.groups[x.cause == kRuinedFire ? kRuinedTheft : x.cause][x.group];
        if (x.cause == kNone) {
            const std::uint8_t m = a.motive(world, x);
            const bool records = x.origin != neighbour_code::kAltoDoCastro;
            ++r.none_arrivals;
            r.none_seek += m == kMotiveNone ? 1 : 0;
            r.none_records += records ? 1 : 0;
            r.none_records_seek += records && m == kMotiveNone ? 1 : 0;
            if (x.number >= 1 && x.number <= motive_at.size() && motive_at[x.number - 1] != m) ++r.motive_changed;
        }
        if (x.cause == kHunger && (x.state == kStays || x.state == kBack)) {
            ++r.hunger_stayed;
            r.hunger_back += x.state == kBack ? 1 : 0;
        }
    }
    for (const Event& e : world.events().between(start, world.days_elapsed())) {
        if (e.kind == event_kind::kMove && e.object == s.founded &&
            event_kind::move_reason_of(e.value) == event_kind::move_reason::kUnion) {
            ++r.people_unions;
        }
    }
    for (const PersonId id : world.people().living()) r.living_end += world.people().all()[id - 1].home == s.founded ? 1 : 0;
    // H1.4 of the castro (approximate: the castro's people by their last home).
    {
        const std::span<const Person> all = world.people().all();
        const std::int64_t now = world.days_elapsed();
        const std::int32_t adult = s.agenda->data().params.adult_age;
        std::vector<std::int64_t> first(all.size() + 1, -1);
        for (std::size_t i = 0; i < all.size(); ++i) {
            const Person& p = all[i];
            for (const PersonId parent : {p.mother, p.father}) {
                if (parent != kNobody && all[parent - 1].birth_day >= p.birth_day) ++r.absurd;
            }
            if (p.home != s.founded) continue;
            if (p.birth_day >= start) {
                ++r.births;
                if (p.is_dead() && p.death_day - p.birth_day < kDaysPerYear) ++r.infant_deaths;
                if (p.mother != kNobody && all[p.mother - 1].home == s.founded &&
                    (first[p.mother] < 0 || p.birth_day < first[p.mother])) {
                    first[p.mother] = p.birth_day;
                }
            }
            if (p.is_dead() && p.death_day >= start && p.death_day <= now) {
                ++r.deaths;
                r.death_age_days += p.death_day - p.birth_day;
                if (p.death_day - p.birth_day >= 15 * kDaysPerYear) {
                    ++r.adult_deaths;
                    r.adult_death_age_days += p.death_day - p.birth_day;
                }
            }
        }
        for (std::size_t m = 1; m < first.size(); ++m) {
            if (first[m] < 0) continue;
            // A first child only if she had none before the run.
            bool before = false;
            for (const PersonId c : world.people().children_of(static_cast<PersonId>(m))) before = before || all[c - 1].birth_day < start;
            if (before) continue;
            ++r.first_child;
            r.first_child_age_days += first[m] - all[m - 1].birth_day;
        }
        for (const Event& e : world.events().between(start, now)) {
            if (e.kind != event_kind::kUnion) continue;
            for (const PersonId id : {static_cast<PersonId>(e.subject), static_cast<PersonId>(e.object)}) {
                if (id != kNobody && id <= all.size() && People::age_years(all[id - 1], e.day) < adult) ++r.absurd;
            }
        }
    }
    for (std::size_t c = 0; c < neighbour_code::kCount; ++c) {
        r.push_sum += a.stats().push_sum[c];
        r.draws += a.stats().months[c];
    }
    for (std::size_t c = 0; c < kCauses; ++c) r.draw_causes[c] = a.stats().causes[c];
    r.ok = true;
    return r;
}

double ratio(double a, double b) { return b > 0 ? a / b : 0.0; }

const char* verdict(bool ok) { return ok ? "cumple" : "NO CUMPLE"; }

// The share hits/n against [lo, hi] (in %) with the 95 % Wilson interval
// below kSmallSample cases: in range, «cumple»; the interval touching it,
// «AVISO»; the whole interval outside, it fails (judge_share of the conflicts).
constexpr std::int64_t kSmallSample = 300;
struct WilsonShare {
    double pct = 0;
    double lo = 0;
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
Judged judge_share(std::int64_t hits, std::int64_t n, double lo, double hi) {
    if (n <= 0) return Judged::kFails;
    const WilsonShare s = wilson(hits, n);
    if (s.pct >= lo && s.pct <= hi) return Judged::kMeets;
    if (n >= kSmallSample) return Judged::kFails;
    return s.hi >= lo && s.lo <= hi ? Judged::kWarning : Judged::kFails;
}
const char* judged_word(Judged j) { return j == Judged::kMeets ? "cumple" : j == Judged::kWarning ? "AVISO" : "NO CUMPLE"; }

// H1.4 of the castro, one line (shown, not judged: GF10's other half).
void print_h14(const char* name, const std::vector<Run>& runs, std::int32_t years) {
    std::int64_t ok = 0;
    std::int64_t births = 0, infant = 0, deaths = 0, age = 0, adults = 0, adult_age = 0, first = 0, first_age = 0, absurd = 0;
    double growth = 0;
    for (const Run& r : runs) {
        if (r.living_end > 0 && 2 * r.living_min >= r.living_start && r.living_max <= 3 * r.living_start) ++ok;
        births += r.births;
        infant += r.infant_deaths;
        deaths += r.deaths;
        age += r.death_age_days;
        adults += r.adult_deaths;
        adult_age += r.adult_death_age_days;
        first += r.first_child;
        first_age += r.first_child_age_days;
        absurd += r.absurd;
        if (r.living_start > 0 && r.living_end > 0) {
            growth += std::pow(static_cast<double>(r.living_end) / static_cast<double>(r.living_start), 1.0 / years) - 1;
        }
    }
    const double n = static_cast<double>(std::max<std::size_t>(1, runs.size()));
    const double day = static_cast<double>(kDaysPerYear);
    std::printf("     %-13s sin extinción ni bajar de la mitad ni pasar del triple %lld de %zu; crecimiento anual %+.2f %%; "
                "mortalidad infantil %.0f ‰; edad media al morir %.1f (de los que pasan de 15, %.1f); primer hijo a los %.1f; "
                "casos absurdos %lld\n",
                name, static_cast<long long>(ok), runs.size(), 100 * growth / n,
                1000 * ratio(static_cast<double>(infant), static_cast<double>(births)),
                ratio(static_cast<double>(age), static_cast<double>(deaths)) / day,
                ratio(static_cast<double>(adult_age), static_cast<double>(adults)) / day,
                ratio(static_cast<double>(first_age), static_cast<double>(first)) / day, static_cast<long long>(absurd));
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const auto next = [&](long long& v) {
            if (i + 1 >= argc) return false;
            v = std::atoll(argv[++i]);
            return true;
        };
        long long v = 0;
        if (std::strcmp(argv[i], "--semillas") == 0 && next(v)) {
            o.seeds = static_cast<std::uint32_t>(v);
        } else if (std::strcmp(argv[i], "--anios") == 0 && next(v)) {
            o.years = static_cast<std::int32_t>(v);
        } else if (std::strcmp(argv[i], "--malos") == 0 && next(v)) {
            o.bad = static_cast<std::uint32_t>(v);
        } else if (std::strcmp(argv[i], "--bonanza") == 0 && next(v)) {
            o.bonanza = static_cast<std::uint32_t>(v);
        } else if (std::strcmp(argv[i], "--anios-bonanza") == 0 && next(v)) {
            o.bonanza_years = static_cast<std::int32_t>(v);
        } else if (std::strcmp(argv[i], "--sin-pares") == 0) {
            o.pairs = false;
        } else if (std::strcmp(argv[i], "--comprobar") == 0) {
            o.check = true;
        } else if (std::strcmp(argv[i], "--detalle") == 0 && next(v)) {
            o.detail = static_cast<std::uint64_t>(v);
        } else {
            std::fprintf(stderr,
                         "uso: galsim_arrival_criteria [--semillas N] [--anios Y] [--malos M] [--bonanza B] [--anios-bonanza Z]\n"
                         "                             [--sin-pares] [--comprobar] [--detalle SEMILLA]\n");
            return 2;
        }
    }
    bool failed = false;
    const auto judge = [&](bool ok) {
        failed = failed || !ok;
        return verdict(ok);
    };

    // ---- larga
    std::printf("Gente de fuera (ADR 0091): larga %u × %d años con vecinos, conflictos y mando\n", o.seeds, o.years);
    Run total;
    total.groups = {};
    std::int32_t max_year = 0;
    std::int64_t years_counted = 0;
    std::int64_t house_violations = 0;
    std::vector<std::int64_t> living_with;
    std::vector<Run> runs_with;
    for (std::uint32_t k = 0; k < o.seeds; ++k) {
        const Run r = play(1000 + k, o.years, true, larder_code::kNoState, food_code::kAnyYear);
        if (!r.ok) continue;
        runs_with.push_back(r);
        for (const std::int32_t n : r.by_year) max_year = std::max(max_year, n);
        years_counted += o.years;
        for (std::size_t i = 1; i < r.house_days.size(); ++i) {
            if (r.house_days[i] - r.house_days[i - 1] < 5 * kDaysPerYear) ++house_violations;
        }
        total.requests += r.requests;
        total.houses += r.houses;
        total.from_mother += r.from_mother;
        total.people_requests += r.people_requests;
        total.people_unions += r.people_unions;
        for (std::size_t c = 0; c < kCauses; ++c) {
            for (std::size_t g = 0; g < kGroups; ++g) total.groups[c][g] += r.groups[c][g];
        }
        total.hunger_stayed += r.hunger_stayed;
        total.hunger_back += r.hunger_back;
        total.orphans += r.orphans;
        total.orphans_missed += r.orphans_missed;
        for (std::size_t s = 0; s < larder_code::kStates; ++s) {
            total.votes[s] += r.votes[s];
            total.yes[s] += r.yes[s];
        }
        total.votes_quarrel += r.votes_quarrel;
        total.yes_quarrel += r.yes_quarrel;
        total.host_scarce += r.host_scarce;
        total.foreign_heads += r.foreign_heads;
        total.guests_apart += r.guests_apart;
        total.draws += r.draws;
        for (std::size_t c = 0; c < kCauses; ++c) total.draw_causes[c] += r.draw_causes[c];
        living_with.push_back(r.living_end);
        total.quarrel_out += r.quarrel_out;
        total.quarrel_home += r.quarrel_home;
        total.none_arrivals += r.none_arrivals;
        total.none_seek += r.none_seek;
        total.none_records += r.none_records;
        total.none_records_seek += r.none_records_seek;
        total.motive_wrong += r.motive_wrong;
        total.motive_changed += r.motive_changed;
        if (o.detail == 1000 + k) {
            std::printf("  semilla %llu: %lld peticiones, %lld de Alto do Castro, vivos al final %lld\n",
                        static_cast<unsigned long long>(1000 + k), static_cast<long long>(r.requests),
                        static_cast<long long>(r.from_mother), static_cast<long long>(r.living_end));
        }
    }
    std::printf("GF12 vinieron por un pleito y oyeron «no» o se fueron antes: %lld; viven luego en su castro: %lld (0) · %s\n",
                static_cast<long long>(total.quarrel_out), static_cast<long long>(total.quarrel_home), judge(total.quarrel_home == 0));
    const double per_year = ratio(static_cast<double>(total.requests), static_cast<double>(years_counted));
    std::printf("GF1  peticiones al año: %.3f (0,1-0,3); el año (del calendario) con más: %d (<= 2); casas enteras: %d, a menos de 5 años de otra: %lld · %s\n",
                per_year, max_year, total.houses, static_cast<long long>(house_violations),
                judge(per_year >= 0.1 && per_year <= 0.3 && max_year <= 2 && house_violations == 0));
    const double gf2 = ratio(static_cast<double>(total.people_requests), static_cast<double>(total.people_unions));
    std::printf("GF2  personas por petición / por pareja de otro castro: %lld / %lld = %.2f (0,15-0,5) · sin juzgar hasta CF18 (P1655)\n",
                static_cast<long long>(total.people_requests), static_cast<long long>(total.people_unions), gf2);
    {
        const WilsonShare w = wilson(total.from_mother, total.requests);
        const Judged j = judge_share(total.from_mother, total.requests, 40, 70);
        failed = failed || j == Judged::kFails;
        std::printf("GF5  de Alto do Castro: %lld de %lld = %.0f %% (40-70 %%; Wilson 95 %% %.0f-%.0f %%) · %s\n",
                    static_cast<long long>(total.from_mother), static_cast<long long>(total.requests), w.pct, w.lo, w.hi,
                    judged_word(j));
    }
    // What pushes in the month's draws (for GF3 and the push of §3.2).
    std::printf("     sorteos del mes %lld: hambre %.0f %%, casa arruinada por un robo %.0f %%, por el fuego %.0f %%, sin causa %.0f %%\n",
                static_cast<long long>(total.draws),
                100 * ratio(static_cast<double>(total.draw_causes[kHunger]), static_cast<double>(total.draws)),
                100 * ratio(static_cast<double>(total.draw_causes[kRuinedTheft]), static_cast<double>(total.draws)),
                100 * ratio(static_cast<double>(total.draw_causes[kRuinedFire]), static_cast<double>(total.draws)),
                100 * ratio(static_cast<double>(total.draw_causes[kNone]), static_cast<double>(total.draws)));
    // GF4
    std::int64_t ok_votes = 0;
    std::int64_t ok_yes = 0;
    for (std::uint8_t s = larder_code::kEnough; s <= larder_code::kSpare; ++s) {
        ok_votes += total.votes[s];
        ok_yes += total.yes[s];
    }
    {
        const WilsonShare wa = wilson(ok_yes, ok_votes);
        const WilsonShare wb = wilson(total.yes[larder_code::kScarce], total.votes[larder_code::kScarce]);
        const Judged ja = judge_share(ok_yes, ok_votes, 65, 85);
        const Judged jb = total.votes[larder_code::kScarce] == 0
                              ? Judged::kMeets
                              : judge_share(total.yes[larder_code::kScarce], total.votes[larder_code::kScarce], 0, 15);
        const Judged j = ja == Judged::kFails || jb == Judged::kFails ? Judged::kFails
                         : ja == Judged::kWarning || jb == Judged::kWarning ? Judged::kWarning
                                                                            : Judged::kMeets;
        failed = failed || j == Judged::kFails;
        std::printf("GF4  la 116 sin jugador: «sí» con el castro suficiente o mejor y sin pleito %lld de %lld = %.1f %% "
                    "(65-85 %%; Wilson 95 %% %.1f-%.1f %%); con escasez %lld de %lld = %.0f %% (<= 15 %%; Wilson %.0f-%.0f %%); "
                    "justo por ahora %lld de %lld; con pleito %lld de %lld · %s\n",
                    static_cast<long long>(ok_yes), static_cast<long long>(ok_votes), wa.pct, wa.lo, wa.hi,
                    static_cast<long long>(total.yes[larder_code::kScarce]),
                    static_cast<long long>(total.votes[larder_code::kScarce]), wb.pct, wb.lo, wb.hi,
                    static_cast<long long>(total.yes[larder_code::kTight]), static_cast<long long>(total.votes[larder_code::kTight]),
                    static_cast<long long>(total.yes_quarrel), static_cast<long long>(total.votes_quarrel), judged_word(j));
    }
    // GF7
    {
        // P1656: the objectives are llegadas.json's; «parentesco» and «sin causa» together (the
        // cause is set at the arrival on the same draw, with the row of «sin causa»).
        static const char* const kCause[] = {"hambre", "arruinada", "", "pleito", "", "parentesco y sin causa"};
        const ArrivalLoadResult data = load_arrivals(std::string(GALSIM_DATA_DIR) + "/llegadas.json");
        if (!data) {
            std::fprintf(stderr, "llegadas.json: %s\n", data.error.c_str());
            return 2;
        }
        std::array<std::array<std::int64_t, kGroups>, kCauses> groups = total.groups;
        for (std::size_t g = 0; g < kGroups; ++g) {
            groups[kNone][g] += groups[kKin][g];
            groups[kKin][g] = 0;
        }
        bool warn = false;
        std::printf("GF7  grupos por causa (sola, pareja, madre, casa; %%, objetivo de llegadas.json):\n");
        for (std::size_t c = 0; c < 6; ++c) {
            if (c == kRuinedFire || c == kKin) continue;
            std::int64_t n = 0;
            for (const std::int64_t g : groups[c]) n += g;
            if (n == 0) continue;
            std::printf("     %-22s %4lld:", kCause[c], static_cast<long long>(n));
            for (std::size_t g = 0; g < kGroups; ++g) {
                const double share = 100.0 * static_cast<double>(groups[c][g]) / static_cast<double>(n);
                const std::int32_t want = data.data->groups[c][g];
                std::printf(" %3.0f (%d)", share, want);
                warn = warn || (n >= 20 && std::fabs(share - want) > 10);
            }
            std::printf("\n");
        }
        std::printf("     %s\n", warn ? "AVISO: algún grupo fuera de ±10 puntos (con 20 o más casos)" : "dentro de ±10 puntos");
        // P1741: «Busca dónde quedarse» 25-50 % of those «sin causa» (Wilson, as GF5); motives that
        // contradict the life of whoever came (or do not fit their age and group, or change after): 0.
        const WilsonShare w = wilson(total.none_seek, total.none_arrivals);
        const Judged j = judge_share(total.none_seek, total.none_arrivals, 25, 50);
        const bool wrong = total.motive_wrong != 0 || total.motive_changed != 0;
        failed = failed || j == Judged::kFails || wrong;
        std::printf("     «Busca dónde quedarse» %lld de %lld sin causa = %.1f %% (25-50 %%; Wilson 95 %% %.1f-%.1f %%; de registro %lld de %lld)"
                    " · %s; motivos que contradicen su vida %lld, que cambian después %lld (0) · %s\n",
                    static_cast<long long>(total.none_seek), static_cast<long long>(total.none_arrivals), w.pct, w.lo, w.hi,
                    static_cast<long long>(total.none_records_seek), static_cast<long long>(total.none_records), judged_word(j),
                    static_cast<long long>(total.motive_wrong), static_cast<long long>(total.motive_changed), judge(!wrong));
    }
    const double gf8 = ratio(static_cast<double>(total.hunger_back), static_cast<double>(total.hunger_stayed));
    std::printf("GF8  vinieron por hambre y se quedaron %lld; vuelven %lld = %.0f %% (15-40 %%) · %s\n",
                static_cast<long long>(total.hunger_stayed), static_cast<long long>(total.hunger_back), 100 * gf8,
                total.hunger_stayed < 10 ? "sin juzgar (menos de 10 casos)" : judge(gf8 >= 0.15 && gf8 <= 0.4));
    std::printf("GF9  huérfanos con su pariente cabeza aquí: %lld; no llegaron %lld (0) · %s\n", static_cast<long long>(total.orphans),
                static_cast<long long>(total.orphans_missed), judge(total.orphans_missed == 0));
    std::printf("GF11 casa que acoge en escasez al votar %lld; de fuera a la cabeza de una casa que vota en su primer año %lld; "
                "huéspedes fuera de su casa %lld (0) · %s\n",
                static_cast<long long>(total.host_scarce), static_cast<long long>(total.foreign_heads),
                static_cast<long long>(total.guests_apart),
                judge(total.host_scarce == 0 && total.foreign_heads == 0 && total.guests_apart == 0));

    // ---- malos (GF3): the second agricultural year, whole (1-X to 30-IX), forced (P1652).
    if (o.bad > 0) {
        std::int64_t bad = 0;
        std::int64_t normal = 0;
        std::array<std::int64_t, 2> skipped{}, months{}, cap{};
        std::array<double, 2> lost{}, lost_cap{};
        for (std::uint32_t k = 0; k < o.bad; ++k) {
            const Run b = play(5000 + k, 2, true, larder_code::kNoState, food_code::kBadYear);
            const Run n = play(5000 + k, 2, true, larder_code::kNoState, food_code::kNormalYear);
            bad += b.window_requests;
            normal += n.window_requests;
            skipped[0] += b.window_skipped;
            months[0] += b.window_months_waiting;
            cap[0] += b.window_skipped_cap;
            skipped[1] += n.window_skipped;
            months[1] += n.window_months_waiting;
            cap[1] += n.window_skipped_cap;
            lost[0] += b.window_lost;
            lost[1] += n.window_lost;
            lost_cap[0] += b.window_lost_cap;
            lost_cap[1] += n.window_lost_cap;
        }
        // P1689: the ratio of two counts over the same exposure, with its 95 % interval (the share
        // bad / (bad + normal), Wilson, turned into a ratio): meets at >= 2 (P1740; was 2,5); AVISO if
        // only the interval reaches it; fails if the whole interval is below.
        const double gf3 = ratio(static_cast<double>(bad), static_cast<double>(normal));
        const WilsonShare w = wilson(bad, bad + normal);
        const auto to_ratio = [](double pct) { return pct >= 100 ? 1e9 : pct / (100 - pct); };
        const double lo = to_ratio(w.lo), hi = to_ratio(w.hi);
        const char* word = gf3 >= 2 ? "cumple" : hi >= 2 ? "AVISO" : "NO CUMPLE";
        if (gf3 < 2 && hi < 2) failed = true;
        std::printf("GF3  peticiones en el segundo año agrícola entero (1-X a 30-IX), %u malos frente a %u normales: %lld / %lld = %.2f"
                    " (intervalo al 95 %%: %.2f-%.2f; >= 2) · %s\n",
                    o.bad, o.bad, static_cast<long long>(bad), static_cast<long long>(normal), gf3, lo, hi, word);
        std::printf("     sorteos que no se hicieron por tener ya una petición esperando: %lld en años malos (%lld meses), %lld en normales"
                    " (%lld meses); por el tope del año: %lld y %lld\n",
                    static_cast<long long>(skipped[0]), static_cast<long long>(months[0]), static_cast<long long>(skipped[1]),
                    static_cast<long long>(months[1]), static_cast<long long>(cap[0]), static_cast<long long>(cap[1]));
        // P1740: the requests those draws would have brought (the sum of their chance), against the
        // requests of the bad years: <= 5 %.
        const double lost_share = bad > 0 ? 100 * lost[0] / static_cast<double>(bad) : 0;
        const bool lost_ok = lost_share <= 5;
        failed = failed || !lost_ok;
        std::printf("     peticiones esperadas que se perdieron por la espera: %.2f en años malos = %.1f %% de sus %lld peticiones"
                    " (<= 5 %%) · %s; en normales %.2f; por el tope del año %.2f y %.2f\n",
                    lost[0], lost_share, static_cast<long long>(bad), judge(lost_ok), lost[1], lost_cap[0], lost_cap[1]);
    }

    // ---- bonanza and penuria (GF6)
    if (o.bonanza > 0) {
        std::int64_t rich = 0;
        std::int64_t poor = 0;
        Fixed push_rich;
        Fixed push_poor;
        std::int64_t draws_rich = 0;
        std::int64_t draws_poor = 0;
        for (std::uint32_t k = 0; k < o.bonanza; ++k) {
            const Run a = play(7000 + k, o.bonanza_years, true, larder_code::kSpare, food_code::kAnyYear);
            const Run b = play(7000 + k, o.bonanza_years, true, larder_code::kScarce, food_code::kAnyYear);
            rich += a.requests;
            poor += b.requests;
            push_rich += a.push_sum;
            push_poor += b.push_sum;
            draws_rich += a.draws;
            draws_poor += b.draws;
        }
        const double gf6 = ratio(static_cast<double>(rich), static_cast<double>(poor));
        const double mean_rich = draws_rich > 0 ? (push_rich / Fixed::from_int(static_cast<std::int32_t>(draws_rich))).to_double() : 0;
        const double mean_poor = draws_poor > 0 ? (push_poor / Fixed::from_int(static_cast<std::int32_t>(draws_poor))).to_double() : 0;
        std::printf("GF6  peticiones en bonanza / en penuria (%u × %d años): %lld / %lld = %.2f (2-5); empuje medio %.4f / %.4f · %s\n",
                    o.bonanza, o.bonanza_years, static_cast<long long>(rich), static_cast<long long>(poor), gf6, mean_rich,
                    mean_poor, judge(gf6 >= 2 && gf6 <= 5 && std::fabs(mean_rich - mean_poor) <= 0.02 * std::max(mean_rich, 1.0)));
    }

    // ---- pares (GF10)
    if (o.pairs) {
        double with = 0;
        double without = 0;
        std::vector<Run> runs_without;
        for (std::uint32_t k = 0; k < o.seeds && k < living_with.size(); ++k) {
            const Run r = play(1000 + k, o.years, false, larder_code::kNoState, food_code::kAnyYear);
            with += static_cast<double>(living_with[k]);
            without += static_cast<double>(r.living_end);
            runs_without.push_back(r);
        }
        const double diff = without > 0 ? (with - without) / without : 0;
        std::printf("GF10 vivos en el castro al final: con llegadas %.1f, sin %.1f de media (diferencia %+.1f %%, 15-35 %%; P1650) · %s\n",
                    with / static_cast<double>(std::max<std::size_t>(1, living_with.size())),
                    without / static_cast<double>(std::max<std::size_t>(1, living_with.size())), 100 * diff,
                    judge(diff >= 0.15 && diff <= 0.35));
        std::printf("     H1.4 del castro (aproximado, sin juzgar; los rangos son los de la biblia):\n");
        print_h14("con llegadas", runs_with, o.years);
        print_h14("sin llegadas", runs_without, o.years);
        std::printf("     CF3, CF12, QC2: galsim_conflict_criteria --llegadas; CC2: galsim_prestige_criteria --concordia N --llegadas\n");
    }
    if (o.check) return failed ? 1 : 0;
    return 0;
}
