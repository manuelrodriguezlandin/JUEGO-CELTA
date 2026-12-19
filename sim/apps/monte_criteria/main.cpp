// Criteria of the mountain that comes back, M1a (ADR 0075; design monte.md
// §10.9, P829; §10.14, P982-P984): MV1, MV3-MV7, MV4b, MV17 and MV18. MV8
// (the cost) is measured with galsim_bench --fundacion --perfil --monte.
//
//   galsim_monte_criteria [--semillas N] [--anios Y] [--largas M] [--anios-largas Y]
//                         [--crisis-semillas N] [--solo corta|larga|crisis] [--detalle SEMILLA] [--comprobar]
//
// Tandas (the founding with everything on and no orders: «la costumbre»):
//  - corta: N seeds x Y years (100 x 10), each one also without the mountain
//    (same seed) for MV17;
//  - larga: M seeds x Y years (20 x 50), also paired for MV17;
//  - crisis: a third of the castro dies at year 5 (a test hook: the
//    demography's kill), measured 10 years later (MV6); MV18 (P983) is judged
//    here, where free fields are left.
// MV4 (P982) counts the sites walked in 3 or more of the last 12 months (the
// tool keeps the months, the core does not); MV4b the seasonal ones (1-2).
// Houses that clear (P984) are reported without a target.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;
using namespace galsim::mountain_code;

namespace {

struct Run {
    bool ok = false;
    // MV1: the years to closed scrub of every field without work (its
    // threshold), apart for the sites that accelerate; and the free fields
    // that got there, and those on the exact day.
    std::vector<double> scrub_years;
    std::vector<double> scrub_fast_years;
    std::int64_t scrub_seen = 0;
    std::int64_t scrub_exact = 0;
    // MV3: path changes to covered or closed, and those at the exact day.
    std::int64_t path_changes = 0;
    std::int64_t path_exact = 0;
    std::uint64_t seed = 0;
    // MV4: paths walked in >= 3 of the last 12 months x days, and those covered or closed.
    std::int64_t used_days = 0;
    std::int64_t used_bad = 0;
    std::array<std::int64_t, 32> bad_by_site{};
    // MV4b: seasonal paths (1-2 months walked) x days, covered and closed; the
    // worst year (covered days of one site) with its year and site.
    std::int64_t season_days = 0;
    std::int64_t season_covered = 0;
    std::int64_t season_closed = 0;
    std::int64_t season_worst = 0;
    std::int32_t season_worst_year = 0;
    std::int32_t season_worst_site = -1;
    // P984: houses that cleared (distinct heads of house).
    std::int64_t clear_houses = 0;
    // MV18 (P983): the houses that took a field in stage 2-3 on 1 October.
    struct Taker {
        std::size_t field = 0;
        std::int64_t taken_day = 0;
        bool two_adults = false;
        double winter = -1;  // per person, / the houses without a field to clear
        double spring = 2;   // the part open on the eve of each spring sowing (the lower)
        bool lost = false;   // the field changed hands before the spring
    };
    std::vector<Taker> takers;
    // MV5: patches with the brake x days, and those in stage 3.
    std::int64_t braked_days = 0;
    std::int64_t braked_scrub = 0;
    // MV7: by year, slots of clearing / work slots of the castro.
    std::vector<double> clear_share;
    // MV17: milk (kcal) by year.
    std::vector<std::int64_t> milk;
    // MV6 (crisis): at the end, a field in stage 3 and a path covered or closed.
    bool field_closed = false;
    bool path_closed = false;
    double pasture_mean = 0;
    std::int64_t pasture_n = 0;
    std::int64_t living_end = 0;
};

// The adults (clear_age_min to clear_age_max) of a person's house.
std::int32_t house_adults(const World& world, const AgendaSystem& agenda, SettlementId castro, PersonId member,
                          const MountainParams& p) {
    const PersonId house = agenda.household_of(member);
    const std::span<const Person> all = world.people().all();
    std::int32_t n = 0;
    for (const PersonId id : world.people().living()) {
        const Person& person = all[id - 1];
        if (person.home != castro || agenda.household_of(id) != house) continue;
        const std::int64_t age = People::age_years(person, world.days_elapsed());
        n += age >= p.clear_age_min && age <= p.clear_age_max ? 1 : 0;
    }
    return n;
}

Run play(std::uint64_t seed, std::int32_t years, bool mountain, std::int32_t crisis_year, bool detail) {
    Run r;
    r.seed = seed;
    FoundingOptions options;
    options.mountain = mountain;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return r;
    }
    World& world = *setup.world;
    const SettlementId castro = setup.founded;
    const MountainSystem& m = *setup.mountain;
    const AgendaData& ad = setup.agenda->data();
    const MountainParams& p = m.data().params;
    const FoodParams& fp = setup.food->data().params;
    const Activity* clear_activity = ad.find_activity("rozar");
    const auto clear_code = clear_activity != nullptr ? static_cast<std::uint8_t>(clear_activity - ad.activities.data()) : 0xFF;
    std::vector<PersonId> clear_houses;
    if (mountain) {
        for (const MountainField& f : m.fields()) {
            const double y = static_cast<double>(m.scrub_days(world, kField, f.site, f.index)) / kDaysPerYear;
            (m.zones()->data().sites[f.site].accelerates ? r.scrub_fast_years : r.scrub_years).push_back(y);
        }
    }
    std::vector<std::uint8_t> state(m.paths().size(), kOpen);
    std::vector<std::uint8_t> field_stage(m.fields().size(), kWorked);
    std::vector<std::uint16_t> months(m.paths().size(), 0);  // bit m: walked some day of month m (the last 12)
    std::array<std::int64_t, 32> covered_year{};            // MV4b: covered days of each seasonal site this year
    const std::int64_t start = world.days_elapsed();
    std::int64_t milk_before = setup.food->ledger(castro) != nullptr ? setup.food->ledger(castro)->milk : 0;
    std::int64_t clear_before = m.clear_slots();
    std::int64_t work_slots = 0;
    for (std::int32_t y = 0; y < years; ++y) {
        if (crisis_year > 0 && y == crisis_year) {
            // The crisis (test hook): one house in three dies out, whole, in
            // house order (about a third of the people; the castro loses houses).
            std::vector<std::pair<PersonId, PersonId>> here;  // (house, person)
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home == castro) here.emplace_back(setup.agenda->household_of(id), id);
            }
            std::sort(here.begin(), here.end());
            std::size_t house = 0;
            for (std::size_t i = 0; i < here.size(); ++i) {
                if (i > 0 && here[i].first != here[i - 1].first) ++house;
                if (house % 3 == 0) (void)setup.demography->kill(world, here[i].second, death_cause::kBackground);
            }
        }
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            world.step_days(1);
            const std::int64_t today = world.days_elapsed();
            const std::span<const Person> all = world.people().all();
            for (const PersonId id : world.people().living()) {
                const Person& person = all[id - 1];
                if (person.home != castro || People::age_years(person, today) < 14) continue;
                for (std::size_t s = 0; s < 2; ++s) {
                    const SlotPlan* plan = setup.agenda->plan(id, s);
                    if (plan != nullptr && plan->activity != agenda_code::kRest) ++work_slots;
                }
            }
            if (!mountain) continue;
            const std::int32_t doy = world.date().day_of_year;
            const std::int32_t month = month_of(doy);
            // P984: the houses that clear.
            for (const AgendaSystem::Clearer& c : setup.agenda->clearers()) {
                const SlotPlan* plan = setup.agenda->plan(c.person, agenda_code::kMorning);
                if (plan == nullptr || plan->activity != clear_code) continue;
                const PersonId house = setup.agenda->household_of(c.person);
                if (std::find(clear_houses.begin(), clear_houses.end(), house) == clear_houses.end()) clear_houses.push_back(house);
            }
            // MV18: who takes a field in stage 2-3 on 1 October, and their sowings.
            if (month == 9 && day_of_month(doy) == 1) {
                for (std::size_t i = 0; i < m.fields().size(); ++i) {
                    const MountainField& f = m.fields()[i];
                    if (f.owner == kNobody || f.taken_day != today || f.taken_stage < kGorse) continue;
                    Run::Taker t;
                    t.field = i;
                    t.taken_day = today;
                    t.two_adults = house_adults(world, *setup.agenda, castro, f.owner, p) >= 2;
                    r.takers.push_back(t);
                }
            }
            if (!r.takers.empty()) {
                const bool winter = doy == fp.day_sow_winter;
                const bool spring_eve = doy + 1 == fp.day_sow_beans || doy + 1 == fp.day_sow_millets;
                if (winter || spring_eve) {
                    std::vector<HouseFood> houses;
                    double reference = 0;  // per person, the houses without a field to clear
                    if (winter) {
                        houses = setup.food->houses(world, castro);
                        for (const HouseFood& h : houses) {
                            if (h.members.empty() || m.field_open_share(castro, h.members) < Fixed::one()) continue;
                            const auto area = static_cast<double>(h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]);
                            reference = std::max(reference, area / static_cast<double>(h.members.size()));
                        }
                    }
                    for (Run::Taker& t : r.takers) {
                        const MountainField& f = m.fields()[t.field];
                        if (t.lost) continue;
                        if (f.owner == kNobody || f.taken_day != t.taken_day) {
                            if (t.spring > 1.5) t.lost = true;
                            continue;
                        }
                        const std::array<PersonId, 1> owner{f.owner};
                        if (spring_eve && t.winter >= 0 && today - t.taken_day <= kDaysPerYear) t.spring = std::min(t.spring, m.field_open_share(castro, owner).to_double());
                        if (!winter || t.winter >= 0 || today - t.taken_day > kDaysPerYear) continue;
                        for (const HouseFood& h : houses) {
                            if (std::find(h.members.begin(), h.members.end(), f.owner) == h.members.end()) continue;
                            const auto area = static_cast<double>(h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]);
                            t.winter = reference > 0 ? area / static_cast<double>(h.members.size()) / reference : 0.0;
                        }
                    }
                }
            }
            // MV3, MV4 and MV4b: the paths, by the months walked of the last 12.
            if (day_of_month(doy) == 1) {
                for (std::uint16_t& mask : months) mask = static_cast<std::uint16_t>(mask & ~(1U << month));
            }
            for (std::size_t i = 0; i < m.paths().size(); ++i) {
                if (m.paths()[i].last_walked == today) months[i] = static_cast<std::uint16_t>(months[i] | (1U << month));
            }
            for (std::size_t i = 0; i < m.paths().size(); ++i) {
                const MountainPath& path = m.paths()[i];
                const std::uint8_t now = m.path_state(path, today);
                if (now != state[i] && (now == kCovered || now == kClosed)) {
                    ++r.path_changes;
                    const std::int64_t idle = today - path.last_walked;
                    std::int64_t want = now == kCovered ? p.path_covered_days : p.path_closed_days;
                    if (now == kClosed && ad.places[m.zones()->data().sites[path.site].place].id == "bosque") {
                        want = (Fixed::from_int(static_cast<std::int32_t>(want)) * p.path_wood_factor).floor_int();
                    }
                    if (idle == want) ++r.path_exact;
                }
                state[i] = now;
                const int walked = std::popcount(static_cast<unsigned>(months[i]));
                if (walked >= 3 && path.site < 32) {
                    ++r.used_days;
                    if (now >= kCovered) {
                        ++r.used_bad;
                        ++r.bad_by_site[path.site];
                    }
                } else if (walked >= 1 && path.site < 32) {
                    ++r.season_days;
                    if (now == kCovered) {
                        ++r.season_covered;
                        ++covered_year[path.site];
                    }
                    if (now == kClosed) ++r.season_closed;
                }
            }
            // MV5: the braked patches.
            for (const MountainPatch& patch : m.patches()) {
                if (patch.kind != kPatch || m.sites()[patch.site].brake == kNoBrake) continue;
                ++r.braked_days;
                if (m.patch_stage(world, patch) == kScrub) ++r.braked_scrub;
            }
            // MV1: free fields that reach closed scrub.
            for (std::size_t i = 0; i < m.fields().size(); ++i) {
                const MountainField& f = m.fields()[i];
                const std::uint8_t st = m.field_stage(world, f);
                if (st == kScrub && field_stage[i] != kScrub && f.owner == kNobody) {
                    ++r.scrub_seen;
                    if (f.days == m.scrub_days(world, kField, f.site, f.index)) ++r.scrub_exact;
                }
                field_stage[i] = st;
            }
            r.pasture_mean += m.pasture_factor(castro).to_double();
            ++r.pasture_n;
        }
        for (std::size_t s = 0; s < covered_year.size(); ++s) {
            if (covered_year[s] > r.season_worst) {
                r.season_worst = covered_year[s];
                r.season_worst_year = y + 1;
                r.season_worst_site = static_cast<std::int32_t>(s);
            }
        }
        covered_year.fill(0);
        const std::int64_t milk_now = setup.food->ledger(castro) != nullptr ? setup.food->ledger(castro)->milk : 0;
        r.milk.push_back(milk_now - milk_before);
        milk_before = milk_now;
        const std::int64_t cleared = m.clear_slots() - clear_before;
        r.clear_share.push_back(work_slots > 0 ? static_cast<double>(cleared) / static_cast<double>(work_slots) : 0.0);
        clear_before = m.clear_slots();
        work_slots = 0;
        if (detail && !mountain) std::printf("  año %2d: leche %8lld kcal\n", y + 1, static_cast<long long>(r.milk.back()));
        if (detail && mountain) {
            std::int64_t owned = 0;
            std::int64_t to_clear = 0;
            for (const MountainField& f : m.fields()) {
                owned += f.owner != kNobody ? 1 : 0;
                to_clear += f.need > Fixed::zero() ? 1 : 0;
            }
            // The castro's own mountain (the default pasture): load and stage.
            const std::uint8_t home = m.zones()->default_site(m.zones()->data().sites[0].place, zone_code::kPasture);
            std::uint8_t pasture_site = 0xFF;
            for (std::size_t s = 0; s < m.sites().size(); ++s) {
                if (m.zones()->data().sites[s].id == "monte_del_castro") pasture_site = static_cast<std::uint8_t>(s);
            }
            (void)home;
            std::uint8_t st = 0;
            for (const MountainPatch& patch : m.patches()) {
                if (patch.site == pasture_site) st = m.patch_stage(world, patch);
            }
            const MountainSite* ms = pasture_site < m.sites().size() ? &m.sites()[pasture_site] : nullptr;
            const HerdView hv = setup.food->herd_view(world, castro);
            std::printf("  año %2d: leche %8lld kcal · pasto %.2f · monte del castro etapa %d, carga %.2f, cabras %.3f "
                        "(vacas %.0f, ovejas %.0f, cabras %.0f) · campos con casa %lld, por rozar %lld · rozar %.2f %% del trabajo\n",
                        y + 1, static_cast<long long>(r.milk.back()), m.pasture_factor(castro).to_double(), st,
                        ms ? ms->load.to_double() : 0.0, ms ? ms->goats.to_double() : 0.0, hv.heads[0].to_double(),
                        hv.heads[1].to_double(), hv.heads[2].to_double(), static_cast<long long>(owned),
                        static_cast<long long>(to_clear), 100.0 * r.clear_share.back());
        }
    }
    if (mountain) {
        const std::int64_t today = world.days_elapsed();
        for (const MountainField& f : m.fields()) r.field_closed = r.field_closed || m.field_stage(world, f) == kScrub;
        for (const MountainPath& path : m.paths()) r.path_closed = r.path_closed || m.path_state(path, today) >= kCovered;
    }
    r.clear_houses = static_cast<std::int64_t>(clear_houses.size());
    for (const PersonId id : world.people().living()) r.living_end += world.people().all()[id - 1].home == castro ? 1 : 0;
    (void)start;
    r.ok = true;
    return r;
}

struct Totals {
    std::vector<double> scrub_years;
    std::vector<double> scrub_fast_years;
    std::int64_t scrub_seen = 0;
    std::int64_t scrub_exact = 0;
    std::int64_t path_changes = 0;
    std::int64_t path_exact = 0;
    std::int64_t used_days = 0;
    std::int64_t used_bad = 0;
    std::array<std::int64_t, 32> bad_by_site{};
    std::int64_t season_days = 0;
    std::int64_t season_covered = 0;
    std::int64_t season_closed = 0;
    std::int64_t season_worst = 0;
    std::uint64_t season_worst_seed = 0;
    std::int32_t season_worst_year = 0;
    std::int32_t season_worst_site = -1;
    std::int64_t clear_houses = 0;
    std::int64_t clear_houses_max = 0;
    // MV18
    std::int64_t takers = 0;
    std::int64_t winter_equal = 0;
    double winter_low = 99;
    std::int64_t two_adults = 0;
    std::int64_t spring_ok = 0;
    double spring_low = 99;
    std::int64_t rest = 0;
    double rest_spring = 0;
    std::int64_t lost = 0;
    std::string spring_short;  // the first cases below 95 % (seed and field, for --detalle)
    std::int64_t braked_days = 0;
    std::int64_t braked_scrub = 0;
    double clear_max = 0;
    double clear_sum = 0;
    std::int64_t clear_n = 0;
    std::vector<double> milk_ratio;  // by run and year, with / without
    double pasture_sum = 0;
    std::int64_t pasture_n = 0;
    std::int64_t runs = 0;
    std::int64_t crisis_ok = 0;
};

void add(Totals& t, const Run& with, const Run* without) {
    ++t.runs;
    t.scrub_years.insert(t.scrub_years.end(), with.scrub_years.begin(), with.scrub_years.end());
    t.scrub_fast_years.insert(t.scrub_fast_years.end(), with.scrub_fast_years.begin(), with.scrub_fast_years.end());
    t.scrub_seen += with.scrub_seen;
    t.scrub_exact += with.scrub_exact;
    t.path_changes += with.path_changes;
    t.path_exact += with.path_exact;
    t.used_days += with.used_days;
    t.used_bad += with.used_bad;
    for (std::size_t s = 0; s < 32; ++s) t.bad_by_site[s] += with.bad_by_site[s];
    t.season_days += with.season_days;
    t.season_covered += with.season_covered;
    t.season_closed += with.season_closed;
    if (with.season_worst > t.season_worst) {
        t.season_worst = with.season_worst;
        t.season_worst_seed = with.seed;
        t.season_worst_year = with.season_worst_year;
        t.season_worst_site = with.season_worst_site;
    }
    t.clear_houses += with.clear_houses;
    t.clear_houses_max = std::max(t.clear_houses_max, with.clear_houses);
    for (const Run::Taker& k : with.takers) {
        if (k.winter < 0) continue;  // taken after this year's winter sowing could be read (the end of the run)
        ++t.takers;
        // Equal but for the rounding of the seed (a few m² a house).
        if (k.winter >= 0.995 && k.winter <= 1.005) ++t.winter_equal;
        t.winter_low = std::min(t.winter_low, k.winter);
        if (k.lost || k.spring > 1.5) {
            t.lost += k.lost ? 1 : 0;
            continue;
        }
        if (k.two_adults) {
            if (k.spring < 0.95 && t.spring_short.size() < 400) {
                t.spring_short += " semilla " + std::to_string(with.seed) + " campo " + std::to_string(k.field) + " día " + std::to_string(k.taken_day) + " (" +
                                  std::to_string(static_cast<int>(100.0 * k.spring)) + " %);";
            }
            ++t.two_adults;
            t.spring_ok += k.spring >= 0.95 ? 1 : 0;
            t.spring_low = std::min(t.spring_low, k.spring);
        } else {
            ++t.rest;
            t.rest_spring += k.spring;
        }
    }
    t.braked_days += with.braked_days;
    t.braked_scrub += with.braked_scrub;
    for (const double c : with.clear_share) {
        t.clear_max = std::max(t.clear_max, c);
        t.clear_sum += c;
        ++t.clear_n;
    }
    if (without != nullptr) {
        for (std::size_t y = 0; y < with.milk.size() && y < without->milk.size(); ++y) {
            if (without->milk[y] > 0) t.milk_ratio.push_back(static_cast<double>(with.milk[y]) / static_cast<double>(without->milk[y]));
        }
    }
    t.pasture_sum += with.pasture_mean;
    t.pasture_n += with.pasture_n;
    t.crisis_ok += with.field_closed && with.path_closed ? 1 : 0;
}

bool verdict(const char* id, bool ok, const char* what) {
    std::printf("  %-5s %-9s %s\n", id, ok ? "cumple" : "NO CUMPLE", what);
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    std::int32_t seeds = 100;
    std::int32_t years = 10;
    std::int32_t long_seeds = 20;
    std::int32_t long_years = 50;
    std::int32_t crisis_seeds = 100;
    std::string only;
    std::optional<std::uint64_t> detail;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto next = [&]() -> const char* { return i + 1 < argc ? argv[++i] : "0"; };
        if (a == "--semillas") seeds = std::atoi(next());
        else if (a == "--anios") years = std::atoi(next());
        else if (a == "--largas") long_seeds = std::atoi(next());
        else if (a == "--anios-largas") long_years = std::atoi(next());
        else if (a == "--crisis-semillas") crisis_seeds = std::atoi(next());
        else if (a == "--solo") only = next();
        else if (a == "--detalle") detail = std::strtoull(next(), nullptr, 10);
        else if (a == "--comprobar") check = true;
        else {
            std::fprintf(stderr,
                         "uso: galsim_monte_criteria [--semillas N] [--anios Y] [--largas M] [--anios-largas Y] "
                         "[--crisis-semillas N] [--solo corta|larga|crisis] [--detalle SEMILLA] [--comprobar]\n");
            return 2;
        }
    }
    if (detail) {
        std::printf("Semilla %llu, %d años, con el monte:\n", static_cast<unsigned long long>(*detail), years);
        (void)play(*detail, years, true, 0, true);
        std::printf("Sin el monte:\n");
        (void)play(*detail, years, false, 0, true);
        return 0;
    }
    bool all_ok = true;
    const auto tanda = [&](const char* name, std::int32_t n, std::int32_t y) {
        Totals t;
        std::printf("Tanda %s: %d semillas x %d años (con y sin el monte)\n", name, n, y);
        for (std::int32_t s = 1; s <= n; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), y, true, 0, false);
            const Run without = play(static_cast<std::uint64_t>(s), y, false, 0, false);
            if (!with.ok || !without.ok) continue;
            add(t, with, &without);
        }
        return t;
    };
    const auto report = [&](const char* name, const Totals& t) {
        char line[240];
        std::printf("Resultados de la tanda %s (%lld partidas):\n", name, static_cast<long long>(t.runs));
        const auto stats = [](const std::vector<double>& v, double& mean, double& lo, double& hi) {
            mean = 0;
            lo = 99;
            hi = 0;
            for (const double x : v) {
                mean += x;
                lo = std::min(lo, x);
                hi = std::max(hi, x);
            }
            if (!v.empty()) mean /= static_cast<double>(v.size());
        };
        double mean = 0, lo = 0, hi = 0, fmean = 0, flo = 0, fhi = 0;
        stats(t.scrub_years, mean, lo, hi);
        stats(t.scrub_fast_years, fmean, flo, fhi);
        std::snprintf(line, sizeof line,
                      "años hasta matorral cerrado sin trabajo: %.1f de media (%.1f a %.1f; %zu campos); en la vega, "
                      "que acelera (x0,8), %.1f (%.1f a %.1f); campos libres que llegan: %lld, el día exacto %lld",
                      mean, lo, hi, t.scrub_years.size(), fmean, flo, fhi, static_cast<long long>(t.scrub_seen),
                      static_cast<long long>(t.scrub_exact));
        all_ok &= verdict("MV1", lo >= 4.0 && hi <= 8.0 && mean >= 5.5 && mean <= 6.5 && flo >= 3.2 && fhi <= 6.4 &&
                                     t.scrub_seen == t.scrub_exact,
                          line);
        std::snprintf(line, sizeof line, "sendas que se tapan o se cierran: %lld, el día exacto %lld",
                      static_cast<long long>(t.path_changes), static_cast<long long>(t.path_exact));
        all_ok &= verdict("MV3", t.path_changes == t.path_exact, line);
        std::string bad;
        for (std::size_t s = 0; s < 32; ++s) {
            if (t.bad_by_site[s] > 0) bad += " sitio " + std::to_string(s) + ": " + std::to_string(t.bad_by_site[s]) + " días;";
        }
        std::snprintf(line, sizeof line, "sendas de los sitios usados abiertas o estrechas: %.2f %% de %lld días%s%s",
                      t.used_days > 0 ? 100.0 * static_cast<double>(t.used_days - t.used_bad) / static_cast<double>(t.used_days) : 100.0,
                      static_cast<long long>(t.used_days), bad.empty() ? "" : " ·", bad.c_str());
        all_ok &= verdict("MV4", t.used_bad == 0, line);
        std::string worst = "ninguno";
        if (t.season_worst_site >= 0) {
            worst = std::to_string(t.season_worst) + " días (semilla " + std::to_string(t.season_worst_seed) + ", año " +
                    std::to_string(t.season_worst_year) + ", sitio " + std::to_string(t.season_worst_site) + ")";
        }
        std::snprintf(line, sizeof line,
                      "sendas de temporada (1-2 meses pisados de 12): %lld días, tapadas %lld, cerradas %lld; "
                      "el peor año, %s (tope 45)",
                      static_cast<long long>(t.season_days), static_cast<long long>(t.season_covered),
                      static_cast<long long>(t.season_closed), worst.c_str());
        all_ok &= verdict("MV4b", t.season_worst <= 45 && t.season_closed == 0, line);
        std::snprintf(line, sizeof line, "trozos con carga de freno en matorral cerrado: %lld de %lld días",
                      static_cast<long long>(t.braked_scrub), static_cast<long long>(t.braked_days));
        all_ok &= verdict("MV5", t.braked_scrub == 0, line);
        const double clear_mean = t.clear_n > 0 ? t.clear_sum / static_cast<double>(t.clear_n) : 0;
        std::snprintf(line, sizeof line, "rozar, parte del trabajo del año: media %.2f %%, el peor año %.2f %%", 100.0 * clear_mean,
                      100.0 * t.clear_max);
        all_ok &= verdict("MV7", t.clear_max < 0.03 && clear_mean < 0.01, line);
        std::printf("  P984  casas que rozan por partida: %.2f de media, como mucho %lld (sin objetivo)\n",
                    t.runs > 0 ? static_cast<double>(t.clear_houses) / static_cast<double>(t.runs) : 0.0,
                    static_cast<long long>(t.clear_houses_max));
        double milk_mean = 0;
        double milk_low = 99;
        for (const double v : t.milk_ratio) {
            milk_mean += v;
            milk_low = std::min(milk_low, v);
        }
        if (!t.milk_ratio.empty()) milk_mean /= static_cast<double>(t.milk_ratio.size());
        std::snprintf(line, sizeof line, "leche con el monte frente a sin él: media %.1f %%, el peor año %.1f %% (pasto medio %.2f)",
                      100.0 * milk_mean, t.milk_ratio.empty() ? 0.0 : 100.0 * milk_low,
                      t.pasture_n > 0 ? t.pasture_sum / static_cast<double>(t.pasture_n) : 1.0);
        all_ok &= verdict("MV17", milk_mean >= 0.85 && milk_low >= 0.70, line);
    };
    if (only.empty() || only == "corta") report("corta", tanda("corta", seeds, years));
    if (only.empty() || only == "larga") report("larga", tanda("larga", long_seeds, long_years));
    if (only.empty() || only == "crisis") {
        std::printf("Tanda crisis: %d semillas x 15 años; a los 5 años muere un tercio del castro\n", crisis_seeds);
        Totals t;
        for (std::int32_t s = 1; s <= crisis_seeds; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), 15, true, 5, false);
            if (with.ok) add(t, with, nullptr);
        }
        char line[200];
        std::snprintf(line, sizeof line, "10 años después de la crisis, un campo en matorral cerrado y una senda tapada o cerrada: %lld de %lld partidas",
                      static_cast<long long>(t.crisis_ok), static_cast<long long>(t.runs));
        all_ok &= verdict("MV6", t.runs > 0 && t.crisis_ok * 10 >= t.runs * 9, line);
        std::printf("  P984  casas que rozan por partida: %.2f de media, como mucho %lld (sin objetivo)\n",
                    t.runs > 0 ? static_cast<double>(t.clear_houses) / static_cast<double>(t.runs) : 0.0,
                    static_cast<long long>(t.clear_houses_max));
        char mv18[400];
        std::snprintf(mv18, sizeof mv18,
                      "casas que cogen el 1-X un campo en etapa 2-3: %lld; siembra de invierno igual a la de sin campo "
                      "en %lld (la más baja %.1f %%); primavera >= 95 %% en %lld de %lld con 2 o más adultos (la más baja %.1f %%); "
                      "el resto, %lld casas, %.1f %% de media; %lld cambian de manos antes",
                      static_cast<long long>(t.takers), static_cast<long long>(t.winter_equal),
                      t.takers > 0 ? 100.0 * t.winter_low : 0.0, static_cast<long long>(t.spring_ok),
                      static_cast<long long>(t.two_adults), t.two_adults > 0 ? 100.0 * t.spring_low : 0.0,
                      static_cast<long long>(t.rest), t.rest > 0 ? 100.0 * t.rest_spring / static_cast<double>(t.rest) : 0.0,
                      static_cast<long long>(t.lost));
        all_ok &= verdict("MV18", t.takers > 0 && t.winter_equal == t.takers && t.spring_ok == t.two_adults, mv18);
        if (!t.spring_short.empty()) std::printf("        primavera por debajo del 95 %%:%s\n", t.spring_short.c_str());
    }
    std::printf("MV8 (coste): galsim_bench --fundacion --perfil --monte\n");
    if (check && !all_ok) {
        std::printf("Algún criterio NO CUMPLE.\n");
        return 1;
    }
    return 0;
}
