// Criteria of the mountain that comes back, M1a (ADR 0075; design monte.md
// §10.9, P829): MV1, MV3-MV7 and MV17. MV8 (the cost) is measured with
// galsim_bench --fundacion --perfil --monte.
//
//   galsim_monte_criteria [--semillas N] [--anios Y] [--largas M] [--anios-largas Y]
//                         [--crisis-semillas N] [--solo corta|larga|crisis] [--detalle SEMILLA] [--comprobar]
//
// Tandas (the founding with everything on and no orders: «la costumbre»):
//  - corta: N seeds x Y years (100 x 10), each one also without the mountain
//    (same seed) for MV17;
//  - larga: M seeds x Y years (20 x 50), also paired for MV17;
//  - crisis: a third of the castro dies at year 5 (a test hook: the
//    demography's kill), measured 10 years later (MV6).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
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
    // MV4: used paths x days, and those covered or closed.
    std::int64_t used_days = 0;
    std::int64_t used_bad = 0;
    std::array<std::int64_t, 32> bad_by_site{};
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

// The sites the castro uses without any zone (§10.9 MV4): the default site of
// every place and kind an activity can work, and the sites of the fields of its houses.
std::uint32_t default_sites(const MountainSystem& m, const AgendaData& ad) {
    const ZonesSystem& z = *m.zones();
    std::uint32_t mask = 0;
    for (std::size_t a = 0; a < ad.activities.size(); ++a) {
        for (const ActivityVariant& v : ad.activities[a].variants) {
            const std::uint8_t kind = z.data().kind_for(static_cast<std::uint8_t>(a), v.place);
            if (kind == zone_code::kNoKind || kind == zone_code::kField) continue;
            const std::uint8_t site = z.default_site(v.place, kind);
            if (site < 32) mask |= 1U << site;
        }
    }
    return mask;
}

Run play(std::uint64_t seed, std::int32_t years, bool mountain, std::int32_t crisis_year, bool detail) {
    Run r;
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
    const std::uint32_t defaults = mountain ? default_sites(m, ad) : 0;
    if (mountain) {
        for (const MountainField& f : m.fields()) {
            const double y = static_cast<double>(m.scrub_days(world, kField, f.site, f.index)) / kDaysPerYear;
            (m.zones()->data().sites[f.site].accelerates ? r.scrub_fast_years : r.scrub_years).push_back(y);
        }
    }
    std::vector<std::uint8_t> state(m.paths().size(), kOpen);
    std::vector<std::uint8_t> field_stage(m.fields().size(), kWorked);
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
            // MV3 and MV4: the paths.
            std::uint32_t used = defaults;
            for (const MountainField& f : m.fields()) {
                if (f.owner != kNobody && f.site < 32) used |= 1U << f.site;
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
                if (path.site < 32 && ((used >> path.site) & 1U) != 0) {
                    ++r.used_days;
                    if (now >= kCovered) {
                        ++r.used_bad;
                        ++r.bad_by_site[path.site];
                    }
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
        std::snprintf(line, sizeof line, "trozos con carga de freno en matorral cerrado: %lld de %lld días",
                      static_cast<long long>(t.braked_scrub), static_cast<long long>(t.braked_days));
        all_ok &= verdict("MV5", t.braked_scrub == 0, line);
        const double clear_mean = t.clear_n > 0 ? t.clear_sum / static_cast<double>(t.clear_n) : 0;
        std::snprintf(line, sizeof line, "rozar, parte del trabajo del año: media %.2f %%, el peor año %.2f %%", 100.0 * clear_mean,
                      100.0 * t.clear_max);
        all_ok &= verdict("MV7", t.clear_max < 0.03 && clear_mean < 0.01, line);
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
    }
    std::printf("MV8 (coste): galsim_bench --fundacion --perfil --monte\n");
    if (check && !all_ok) {
        std::printf("Algún criterio NO CUMPLE.\n");
        return 1;
    }
    return 0;
}
