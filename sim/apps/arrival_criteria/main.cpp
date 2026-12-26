// Criteria of the people from outside (decision 0087 §1, ADR 0091;
// gente-de-fuera.md §9, P1571).
//
//   galsim_arrival_criteria [--semillas N] [--anios Y] [--malos M] [--bonanza B] [--anios-bonanza Z]
//                           [--sin-pares] [--comprobar] [--detalle SEMILLA]
//
// Tandas (§9): larga N × Y years with the neighbours, the conflicts and the
// command (40 × 50); malos, M foundings with a bad first agricultural year
// and M with a normal one, measured from the founding to 30 September (the
// end of that agricultural year); bonanza and penuria, B × Z years with the
// castro's food forced up or down in the share (40 × 30); pares, the larga
// again without the arrivals (GF10).
//
//   GF1  requests a year (without orphans) in the larga: mean 0.1-0.3; no year > 2; whole houses <= 1 every 5 years
//   GF2  people by request / people come by a union from another castro: 0.15-0.5
//   GF3  requests in a bad agricultural year / in a normal one: >= 2.5
//   GF4  the 116 without the player: «sí» with the castro «suficiente» or better and no quarrel 65-85 %; with «escasez» <= 15 %
//   GF5  share from Alto do Castro: 40-70 %
//   GF6  requests in bonanza / in penuria: 2-5, and the push of the neighbours the same in both
//   GF7  the groups by cause within ±10 points of §3.5 (shown; a warning outside)
//   GF8  of those who came by hunger and stayed, who went back: 15-40 %
//   GF9  orphans of Alto do Castro whose nearest kin heading a house lives here that did not come: 0
//   GF10 living in the castro at the end, with and without arrivals: difference <= 10 %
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
    std::uint32_t bad = 150;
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

Run play(std::uint64_t seed, std::int32_t years, bool arrivals, std::uint8_t forced_food, std::uint8_t first_year,
         std::int64_t until_doy) {
    Run r;
    FoundingOptions options = founding_options(arrivals);
    if (first_year != food_code::kAnyYear) options.forced_first_year = first_year;
    FoundingSetup s = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!s) return r;
    World& world = *s.world;
    const ArrivalsSystem& a = *s.arrivals;
    if (arrivals) s.arrivals->set_food_state_for_test(forced_food);
    r.by_year.assign(static_cast<std::size_t>(years), 0);
    const std::int64_t start = world.days_elapsed();
    const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
    std::vector<PersonId> expected;
    for (std::int64_t day = start; day < end; ++day) {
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
        if (until_doy >= 0 && world.date().day_of_year == until_doy) break;
        if (!arrivals) continue;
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
    // The tally.
    for (const Arrival& x : a.arrivals()) {
        if (x.cause == kOrphan) continue;
        // By calendar year, as the cap counts them (llegada_tope_anio).
        const std::int64_t y = date_from_days(world.config().start_year, x.day).year -
                               date_from_days(world.config().start_year, start).year;
        if (y >= 0 && y < years + 1) {
            if (r.by_year.size() <= static_cast<std::size_t>(y)) r.by_year.resize(static_cast<std::size_t>(y) + 1, 0);
            ++r.by_year[static_cast<std::size_t>(y)];
        }
        ++r.requests;
        if (x.origin == neighbour_code::kAltoDoCastro) ++r.from_mother;
        r.people_requests += static_cast<std::int64_t>(x.members.size());
        if (x.group == kHouse) {
            ++r.houses;
            r.house_days.push_back(x.day);
        }
        if (x.group < kGroups) ++r.groups[x.cause == kRuinedFire ? kRuinedTheft : x.cause][x.group];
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
    for (std::uint32_t k = 0; k < o.seeds; ++k) {
        const Run r = play(1000 + k, o.years, true, larder_code::kNoState, food_code::kAnyYear, -1);
        if (!r.ok) continue;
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
        if (o.detail == 1000 + k) {
            std::printf("  semilla %llu: %lld peticiones, %lld de Alto do Castro, vivos al final %lld\n",
                        static_cast<unsigned long long>(1000 + k), static_cast<long long>(r.requests),
                        static_cast<long long>(r.from_mother), static_cast<long long>(r.living_end));
        }
    }
    const double per_year = ratio(static_cast<double>(total.requests), static_cast<double>(years_counted));
    std::printf("GF1  peticiones al año: %.3f (0,1-0,3); el año (del calendario) con más: %d (<= 2); casas enteras: %d, a menos de 5 años de otra: %lld · %s\n",
                per_year, max_year, total.houses, static_cast<long long>(house_violations),
                judge(per_year >= 0.1 && per_year <= 0.3 && max_year <= 2 && house_violations == 0));
    const double gf2 = ratio(static_cast<double>(total.people_requests), static_cast<double>(total.people_unions));
    std::printf("GF2  personas por petición / por pareja de otro castro: %lld / %lld = %.2f (0,15-0,5) · %s\n",
                static_cast<long long>(total.people_requests), static_cast<long long>(total.people_unions), gf2,
                judge(gf2 >= 0.15 && gf2 <= 0.5));
    const double gf5 = ratio(static_cast<double>(total.from_mother), static_cast<double>(total.requests));
    std::printf("GF5  de Alto do Castro: %lld de %lld = %.0f %% (40-70 %%) · %s\n", static_cast<long long>(total.from_mother),
                static_cast<long long>(total.requests), 100 * gf5, judge(gf5 >= 0.4 && gf5 <= 0.7));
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
    const double gf4a = ratio(static_cast<double>(ok_yes), static_cast<double>(ok_votes));
    const double gf4b = ratio(static_cast<double>(total.yes[larder_code::kScarce]), static_cast<double>(total.votes[larder_code::kScarce]));
    std::printf("GF4  la 116 sin jugador: «sí» con el castro suficiente o mejor y sin pleito %lld de %lld = %.0f %% (65-85 %%); "
                "con escasez %lld de %lld = %.0f %% (<= 15 %%); justo por ahora %lld de %lld; con pleito %lld de %lld · %s\n",
                static_cast<long long>(ok_yes), static_cast<long long>(ok_votes), 100 * gf4a,
                static_cast<long long>(total.yes[larder_code::kScarce]), static_cast<long long>(total.votes[larder_code::kScarce]),
                100 * gf4b, static_cast<long long>(total.yes[larder_code::kTight]),
                static_cast<long long>(total.votes[larder_code::kTight]), static_cast<long long>(total.yes_quarrel),
                static_cast<long long>(total.votes_quarrel),
                judge(gf4a >= 0.65 && gf4a <= 0.85 && (total.votes[larder_code::kScarce] == 0 || gf4b <= 0.15)));
    // GF7
    {
        static const char* const kCause[] = {"hambre", "arruinada", "", "pleito", "parentesco", "sin causa"};
        static const std::array<std::array<int, 4>, 6> kWant = {{{25, 30, 25, 20}, {20, 30, 20, 30}, {0, 0, 0, 0}, {60, 25, 5, 10},
                                                                 {50, 30, 20, 0}, {50, 30, 20, 0}}};
        bool warn = false;
        std::printf("GF7  grupos por causa (sola, pareja, madre, casa; %%, objetivo de §3.5):\n");
        for (std::size_t c = 0; c < 6; ++c) {
            if (c == kRuinedFire) continue;
            std::int64_t n = 0;
            for (const std::int64_t g : total.groups[c]) n += g;
            if (n == 0) continue;
            std::printf("     %-11s %4lld:", kCause[c], static_cast<long long>(n));
            for (std::size_t g = 0; g < kGroups; ++g) {
                const double share = 100.0 * static_cast<double>(total.groups[c][g]) / static_cast<double>(n);
                std::printf(" %3.0f (%d)", share, kWant[c][g]);
                warn = warn || (n >= 20 && std::fabs(share - kWant[c][g]) > 10);
            }
            std::printf("\n");
        }
        std::printf("     %s\n", warn ? "AVISO: algún grupo fuera de ±10 puntos (con 20 o más casos)" : "dentro de ±10 puntos");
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

    // ---- malos (GF3): from the founding to 30 September (doy 272).
    if (o.bad > 0) {
        std::int64_t bad = 0;
        std::int64_t normal = 0;
        for (std::uint32_t k = 0; k < o.bad; ++k) {
            const Run b = play(5000 + k, 1, true, larder_code::kNoState, food_code::kBadYear, 272);
            const Run n = play(5000 + k, 1, true, larder_code::kNoState, food_code::kNormalYear, 272);
            bad += b.requests;
            normal += n.requests;
        }
        const double gf3 = ratio(static_cast<double>(bad), static_cast<double>(normal));
        std::printf("GF3  peticiones de la fundación al 30 de septiembre, %u años malos frente a %u normales: %lld / %lld = %.2f (>= 2,5) · %s\n",
                    o.bad, o.bad, static_cast<long long>(bad), static_cast<long long>(normal), gf3, judge(gf3 >= 2.5));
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
            const Run a = play(7000 + k, o.bonanza_years, true, larder_code::kSpare, food_code::kAnyYear, -1);
            const Run b = play(7000 + k, o.bonanza_years, true, larder_code::kScarce, food_code::kAnyYear, -1);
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
        for (std::uint32_t k = 0; k < o.seeds && k < living_with.size(); ++k) {
            const Run r = play(1000 + k, o.years, false, larder_code::kNoState, food_code::kAnyYear, -1);
            with += static_cast<double>(living_with[k]);
            without += static_cast<double>(r.living_end);
        }
        const double diff = without > 0 ? (with - without) / without : 0;
        std::printf("GF10 vivos en el castro al final: con llegadas %.1f, sin %.1f de media (diferencia %+.1f %%, <= 10 %%) · %s\n",
                    with / static_cast<double>(std::max<std::size_t>(1, living_with.size())),
                    without / static_cast<double>(std::max<std::size_t>(1, living_with.size())), 100 * diff,
                    judge(std::fabs(diff) <= 0.10));
        std::printf("     (H1.4, CF3, CF12, QC2 y CC2 con y sin llegadas: sin medir en esta entrega; ADR 0091)\n");
    }
    if (o.check) return failed ? 1 : 0;
    return 0;
}
