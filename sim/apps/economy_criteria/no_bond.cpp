// Criteria of lending without a bond (decision 0105 75 a; dominar-el-castro.md
// §10.4, P1902-P1904): LS1-LS5.
//
//   galsim_economy_criteria --e2 --sin-lazo [--semillas N] [--anios Y] [--comprobar]
//
// N seeds x Y years (100 x 10) of the founding with everything on (the
// prestige, the neighbours and the conflicts, the mountain and the larder),
// no player; and the same seeds, years 1-3, with the lending to houses
// without a bond off (FoodSystem::set_no_bond_lending(false), the before).
//  - LS1: asks to a house without a bond that get a yes, years 1-3 (20-40 %).
//  - LS2: houses in red that get something, years 1-3, against the before (more).
//  - LS3: debts without a bond overdue and unpaid that open a dispute (>= 90 %).
//  - LS4: disputes for a debt a year and castro (<= 1 on average).
//  - LS5: E-M4a holds (run --e2 for it); PE13 is measured in the branch of 0016.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

struct NoBondTotals {
    std::int64_t asked = 0;        // LS1, years 1-3
    std::int64_t yes = 0;
    std::int64_t served = 0;       // LS2, years 1-3: asks of a house in red that got something
    std::int64_t requests = 0;
    std::int64_t overdue = 0;      // LS3: debts without a bond overdue
    std::int64_t disputed = 0;     // ... that opened a dispute the next day
    std::int64_t debt_disputes = 0;// LS4: disputes for a debt (grievance 67 with the debt's site, complained)
    std::int64_t castro_years = 0;
    std::int64_t debts_no_bond = 0;// loans without a bond, all years
};

bool play_no_bond(std::uint64_t seed, std::int64_t years, bool no_bond, NoBondTotals& t) {
    FoundingOptions o;
    o.prestige = true;
    o.neighbours = true;
    o.conflicts = true;
    o.mountain = true;
    o.larder = true;
    FoundingSetup s = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, o);
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    s.food->set_no_bond_lending(no_bond);
    const SettlementId castro = s.founded;
    std::vector<std::uint32_t> seen;  // overdue debts already counted
    struct Pending {
        std::int64_t day;
        std::vector<PersonId> lender;
        std::vector<PersonId> borrower;
    };
    std::vector<Pending> waiting;
    std::size_t next = world.events().events().size();
    const std::int64_t start = world.days_elapsed();
    for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::span<const Event> all = world.events().events();
        for (; next < all.size(); ++next) {
            const Event& e = all[next];
            if (e.kind == event_kind::kGrievance && conflict_value::grievance_site(e.value) == conflict_value::kSiteDebt &&
                conflict_value::grievance_complained(e.value)) {
                ++t.debt_disputes;
            }
            if (e.kind == event_kind::kLoan && loan_value::field(e.value, 1) == 3) ++t.debts_no_bond;
            if (e.kind == event_kind::kConflictOpened && e.day == today) {
                for (auto it = waiting.begin(); it != waiting.end();) {
                    const auto in = [&](const std::vector<PersonId>& members, PersonId house) {
                        return std::any_of(members.begin(), members.end(), [&](PersonId m) {
                            return m == house || (s.agenda != nullptr && s.agenda->household_of(m) == house);
                        });
                    };
                    const bool owed = in(it->lender, static_cast<PersonId>(e.subject));
                    const bool owes = in(it->borrower, static_cast<PersonId>(e.object));
                    if (owed && owes && it->day == today - 1) {
                        ++t.disputed;
                        it = waiting.erase(it);
                    } else {
                        ++it;
                    }
                }
            }
        }
        std::erase_if(waiting, [&](const Pending& p) { return p.day < today - 1; });
        for (const Debt& debt : s.food->debts()) {
            if (!debt.overdue || debt.grade != 3 || std::find(seen.begin(), seen.end(), debt.id) != seen.end()) continue;
            seen.push_back(debt.id);
            ++t.overdue;
            waiting.push_back(Pending{today, debt.lender, debt.borrower});
        }
        if (today - start == 3 * kDaysPerYear) {
            const FoodSystem::LendingStats& ls = s.food->lending_stats();
            t.asked += ls.no_bond_asked;
            t.yes += ls.no_bond_yes;
            t.served += ls.served;
            t.requests += ls.requests;
        }
    }
    (void)castro;
    t.castro_years += years;
    return true;
}

}  // namespace

int run_no_bond(std::int64_t seeds, std::int64_t years, bool check) {
    NoBondTotals on;
    NoBondTotals before;
    for (std::int64_t k = 0; k < seeds; ++k) {
        if (!play_no_bond(static_cast<std::uint64_t>(k + 1), years, true, on)) return 1;
        if (!play_no_bond(static_cast<std::uint64_t>(k + 1), std::min<std::int64_t>(years, 3), false, before)) return 1;
    }
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    std::printf("Prestar sin lazo (decisión 0105 75 a): %lld semillas × %lld años, todo encendido y sin jugador\n",
                static_cast<long long>(seeds), static_cast<long long>(years));
    const double ls1 = pct(on.yes, on.asked);
    const double ls3 = pct(on.disputed, on.overdue);
    const double ls4 = on.castro_years > 0 ? static_cast<double>(on.debt_disputes) / static_cast<double>(on.castro_years) : 0.0;
    std::printf("LS1 · Peticiones a casas sin lazo que reciben sí, años 1–3: %lld de %lld (%.0f %%; pide 20–40 %%)\n",
                static_cast<long long>(on.yes), static_cast<long long>(on.asked), ls1);
    std::printf("LS2 · Peticiones de casas en rojo que reciben algo, años 1–3: %lld (de %lld) frente a %lld (de %lld) solo con parientes (pide más)\n",
                static_cast<long long>(on.served), static_cast<long long>(on.requests), static_cast<long long>(before.served),
                static_cast<long long>(before.requests));
    std::printf("LS3 · Deudas sin lazo vencidas y sin pagar que abren pleito al día siguiente: %lld de %lld (%.0f %%; pide ≥ 90 %%); préstamos sin lazo %lld\n",
                static_cast<long long>(on.disputed), static_cast<long long>(on.overdue), ls3, static_cast<long long>(on.debts_no_bond));
    std::printf("LS4 · Pleitos por deuda al año por castro (con y sin lazo): %.2f (pide ≤ 1)\n", ls4);
    std::printf("LS5 · E-M4a: con --e2 (sin --sin-lazo); PE13 se mide en la rama de la 0016 (galsim_food_criteria --peligro)\n");
    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&](const char* name, bool pass) {
        std::printf("  %s: %s\n", name, pass ? "cumple" : "NO cumple");
        ok = ok && pass;
    };
    std::printf("Comprobación:\n");
    verdict("LS1 (sí sin lazo 20–40 %)", on.asked > 0 && ls1 >= 20 && ls1 <= 40);
    verdict("LS2 (más casas en rojo ayudadas que solo con parientes)", on.served > before.served);
    verdict("LS3 (≥ 90 % de las deudas sin lazo vencidas en pleito)", on.overdue == 0 || ls3 >= 90);
    verdict("LS4 (≤ 1 pleito por deuda al año por castro)", ls4 <= 1.0);
    return ok ? 0 : 1;
}
