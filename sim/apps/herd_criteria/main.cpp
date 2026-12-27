// Criteria of the herds of the food (H1.5: "the herd neither explodes nor dies
// out without a cause in 50 years"; P123: stationary replacement; ADR 0067;
// the herd of the house, P692-P694, economia.md §7.4).
//
//   galsim_herd_criteria [--semillas 100] [--anios 50] [--comprobar] [--vecinos] [--solo base|vecinos|corte|anuncio]
//                        [--g10 200] [--semillas-vecinos 300]
//
// Plays the founding (everything on, as the text game) and follows the herd
// of the player's castro as a weight (cattle x3, sheep, goats and pigs x1,
// expected heads). Three sets of games:
//  - base (without neighbours, --anios years): G1-G5 and G8;
//  - vecinos (with the neighbours' thefts, --anios years): G7 (with --vecinos
//    alone, only this set, as the diagnosis of before). P761: this set plays
//    --semillas-vecinos games (300 by default; with --solo vecinos or
//    --vecinos, --semillas sets it too unless --semillas-vecinos is given);
//  - corte (without neighbours, 25 years; a third of every species taken
//    from every house on 1 January of the 5th year): G6.
// --solo runs one set. The castro decides who rebuilds and when it
// slaughters its surplus (P704).
//  - G1: replacement without cause: on the herd days without a death or a
//    move, births x selection (or slaughter) is x1 a year for every species
//    in the autumns the castro is between umbral_rehacer_rebano and
//    umbral_excedente_rebano of its level (within 0.5 %; P705), and nothing
//    changes on the other days.
//  - G2: no extinction: no game ends below 25 % of its starting herd, and the
//    mean ends >= 50 %.
//  - G3: no explosion: no game ends above 200 % of its level per mouth (the
//    herd follows the people since P694: what is measured is per mouth).
//  - G4 (P692): no head leaves the castro with a death unless the castro is
//    left empty (exact count of the food's herd ledger).
//  - G5 (P693, P705, P707): every dowry that leaves or comes over the
//    castro's herd that day, summed over the game: the mean of the games
//    between -5 % and +5 %, and the 5 games that lose the most end at
//    >= 90 % of their level per mouth (weighted).
//  - G6 (P694, P705): after the cut, the mean per mouth is half way from what
//    was left to 90 % of the level in <= 11 years the cattle, <= 6 the sheep,
//    <= 2 the goats and <= 1 the pigs, and at 90 % in <= 20, 12, 3 and 2; no
//    house grows in a year more than its crecimiento_maximo + 0.5 points.
//  - G7 (P694, P706): with the neighbours (and their conflicts, ADR 0063
//    stage 3a), every species per mouth over its level at the end: mean >=
//    50 % and no game < 25 % (games left empty apart); shown, checked from
//    stage 4 (P719). G7-3 (P719), checked: cattle mean >= 55 % and <= 3 % of
//    the games < 25 %; sheep mean >= 80 % and none < 25 %. With the conflicts
//    of stage 3b (P761, until stage 4, which brings it back to <= 9 of 300),
//    judged on >= 300 games, the four species: <= 5 % of the games < 25 %,
//    mean >= 60 % and none < 10 %; with fewer games, only a warning above
//    8 % below 25 % (never red). P1661: an undone castro (at the end under
//    half the consumption units of the founding, with a house gone by a
//    conflict) is out of «none < 10 %», listed with its seed, but counts in
//    the mean and in «<= 9 of 300»; more than 3 of 300 warns. W1 and W2 are
//    galsim_conflict_criteria --anios 50 --comprobar.
//  - G8 (P694): without neighbours, heads per mouth at the end between 80 %
//    and 130 % of the level (mean of the games).
//  - P970: «sobra» only with the castro at or above its level per mouth,
//    counted before the slaughter (0 in every set).
//  - G9 (P708, P753, P964): without neighbours and with the cut, no castro
//    goes, in a species, from "rebuilds" to "surplus" in the next autumn (0
//    cases); with neighbours (P964), at most 1 per species and 2 in all in
//    300 games (fewer games: only a warning), and every case explained: the
//    castro's consumption units fall more than 10 % between the two autumns
//    ("bajan las bocas") or heads of that species come in from outside
//    (dowries, heads given back; "entra ganado"); a case with neither fails.
//    The cases with heads given back by a conflict since the autumn before
//    go apart (P753: at most 1 per species in 100 games). One line per case.
//  - G10 (P745): what the autumn assembly announces (FoodSystem::herd_view
//    on its eve: the species that rebuild and those that are left over)
//    is what the castro does that 15 October in >= 95 % of the autumns
//    (200 games of 15 years without neighbours; --g10 N games, 0 to skip).
//    P754: a species the assembly calls «al límite» counts as a match
//    whatever the castro does; the others must match.
//  - G10b (P754): «al límite» in <= 20 % of the autumns of each species
//    (cattle, sheep, goats: those of the 15 October).
// Output in Spanish; doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

constexpr std::size_t kS = food_code::kSpecies;
constexpr double kWeight[kS] = {3.0, 1.0, 1.0, 1.0};
const char* const kNames[kS] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr std::int32_t kCutYears = 25;
constexpr std::int32_t kCutAt = 5;  // 1 January of the 5th year

enum class Mode { kBase, kNeighbours, kCut };

// G9 (P964): one autumn of a species, and what happened since the one before.
struct Autumn {
    std::int32_t year = 0;
    double per_mouth = 0;  // heads per consumption unit over the level, after the slaughter
    double per_mouth_before = 0;  // P970: the same before it (what the castro decides on)
    double units = 0;      // consumption units of the castro
    double heads = 0;
};
struct Between {
    std::int32_t warned_left = 0;    // houses that left after a warning (event 69, P943)
    std::int32_t m3_left = 0;        // days a house left by a conflict without a warning (M3)
    std::int32_t thefts = 0;         // thefts on our castro (event 62)
    std::int64_t stolen = 0;         // heads of the species taken by them
    std::int32_t compensations = 0;  // events 55 with heads
    std::int64_t heads_in = 0;       // heads of the species from outside: dowries in, returned, offence
    std::int64_t heads_in_all = 0;   // the same, every species
};
struct ReboundCase {
    std::size_t species = 0;
    Autumn rebuilt;
    Autumn surplus;
    Between between;
    bool back = false;  // P753: heads moved by a conflict in between (apart)
    bool fewer_mouths() const { return surplus.units < 0.9 * rebuilt.units; }
    bool heads_came() const { return between.heads_in > 0; }
    bool explained() const { return fewer_mouths() || heads_came(); }
};

struct Game {
    double start = 0;
    std::array<double, kS> start_species{};  // heads of each species at the start
    double end = 0;
    double replacement = 0;  // change on births, selection and slaughter days
    double died = 0;         // change on days with a death in the castro
    double moved = 0;        // change on days with a move out of the castro
    double arrived = 0;      // change on days someone came to live here
    double other = 0;        // change on any other day (0 without neighbours)
    double per_mouth = 0;    // weighted heads per unit at the end / weighted level
    bool empty = false;      // nobody left at the end
    // P1661: a castro undone, at the end under half the consumption units of the founding and at
    // least one house gone by a conflict (out of «none < 10 %» of G7, listed with its seed).
    double start_units = 0;
    double end_units = 0;
    std::int32_t conflict_exits = 0;  // days with a move out by a conflict
    bool undone() const { return !empty && conflict_exits > 0 && end_units < 0.5 * start_units; }
    HerdLedger ledger;
    std::vector<double> by_decade;
    // G1: log of the herd factor of each species on the clean herd days, in
    // the houses at their level. [0] births, [1] selection or slaughter.
    std::array<std::array<double, kS>, 2> cycle_log{};
    std::array<std::array<std::int64_t, kS>, 2> cycle_days{};
    // G6.
    std::vector<std::array<double, kS>> after_cut;  // per mouth over the level, every 1 March after the cut
    std::array<double, kS> before_cut{};
    std::array<double, kS> left_by_cut{};  // per mouth over the level just after the cut
    double max_growth_excess = -1.0;  // worst (growth of a house in a year - crecimiento_maximo), points / 100
    // P704 decisions: autumns of the castro (selection or slaughter), those
    // it rebuilt and those it slaughtered its surplus; house-species below
    // the level but short of food, over the house decisions.
    std::array<std::int64_t, kS> autumns{};
    std::array<std::int64_t, kS> kept{};
    std::array<std::int64_t, kS> surplus{};
    std::array<std::int64_t, kS> decisions{};
    std::array<std::int64_t, kS> short_of_food{};
    double wed_net = 0;  // G5: sum of (dowries out - in) / castro's herd that day
    std::array<double, kS> species_per_mouth{};  // G7: per mouth over the level at the end
    std::array<double, kS> end_species{};        // W17: expected heads at the end
    // G9: the castro's last autumn per species (0 as always, 1 rebuilt, 2
    // surplus) and the rebuilt -> surplus cases.
    std::array<int, kS> last_autumn{};
    std::array<std::int64_t, kS> rebounds{};
    // P753: the cases with heads given back by a conflict (event 55, returned
    // or the offence's head) since the autumn before, apart.
    std::array<std::int64_t, kS> rebounds_back{};
    std::uint8_t back_since_autumn = 0;
    // P970: «sobra» autumns, those below the level per mouth before the
    // slaughter (must be 0) and the lowest per mouth of them.
    std::array<std::int64_t, kS> surplus_autumns{};
    std::array<std::int64_t, kS> surplus_below_level{};
    double surplus_lowest = 1e9;
    // P964: the last autumn of each species, what happened since, and the cases.
    std::array<Autumn, kS> autumn{};
    std::array<Between, kS> between{};
    std::vector<ReboundCase> cases;
    std::uint64_t seed = 0;
    SettlementId castro = 0;
    // P729: whole heads taken out by the houses that left by a conflict.
    std::array<std::int64_t, kS> left_by_conflict{};
};

double weighted(const HouseFood& h) {
    double w = 0;
    for (std::size_t k = 0; k < kS; ++k) w += kWeight[k] * h.heads[k].to_double();
    return w;
}

double weight(const std::vector<HouseFood>& houses) {
    double w = 0;
    for (const HouseFood& h : houses) w += weighted(h);
    return w;
}

std::array<double, kS> species(const std::vector<HouseFood>& houses) {
    std::array<double, kS> out{};
    for (const HouseFood& h : houses) {
        for (std::size_t k = 0; k < kS; ++k) out[k] += h.heads[k].to_double();
    }
    return out;
}

// Heads of each species per consumption unit over the level.
std::array<double, kS> to_level(const std::vector<HouseFood>& houses, const FoodSystem& food, SettlementId castro) {
    const std::array<Fixed, kS> level = food.herd_level(castro);
    const double unit = static_cast<double>(food.unit_kcal(castro));
    double units = 0;
    for (const HouseFood& h : houses) units += static_cast<double>(h.need_day) / unit;
    const std::array<double, kS> heads = species(houses);
    std::array<double, kS> out{};
    for (std::size_t k = 0; k < kS; ++k) {
        out[k] = units > 0 && level[k] > Fixed::zero() ? heads[k] / units / level[k].to_double() : 0.0;
    }
    return out;
}

double units_of(const std::vector<HouseFood>& houses, const FoodSystem& food, SettlementId castro) {
    const double unit = static_cast<double>(food.unit_kcal(castro));
    double units = 0;
    for (const HouseFood& h : houses) units += unit > 0 ? static_cast<double>(h.need_day) / unit : 0.0;
    return units;
}

double weighted_to_level(const std::vector<HouseFood>& houses, const FoodSystem& food, SettlementId castro) {
    const std::array<Fixed, kS> level = food.herd_level(castro);
    const double unit = static_cast<double>(food.unit_kcal(castro));
    double units = 0;
    for (const HouseFood& h : houses) units += static_cast<double>(h.need_day) / unit;
    double lw = 0;
    for (std::size_t k = 0; k < kS; ++k) lw += kWeight[k] * level[k].to_double();
    return units > 0 && lw > 0 ? weight(houses) / units / lw : 0.0;
}

const HouseFood* find_house(const std::vector<HouseFood>& houses, PersonId id) {
    for (const HouseFood& h : houses) {
        if (h.house == id) return &h;
    }
    return nullptr;
}

double ledger_weight(const HerdLedger::Heads& a) {
    double w = 0;
    for (std::size_t k = 0; k < kS; ++k) w += kWeight[k] * Fixed::from_raw(a[k]).to_double();
    return w;
}

bool g_no_conflicts = false;  // --sin-conflictos: the neighbours of stage 2 alone, to compare

bool play(std::uint64_t seed, std::int32_t years, Mode mode, Game& g) {
    FoundingOptions options;
    options.neighbours = mode == Mode::kNeighbours;  // the thefts are a cause (ADR 0063)
    options.conflicts = mode == Mode::kNeighbours && !g_no_conflicts;  // and the claim brings some back (stage 3a, G7-3)
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return false;
    }
    World& world = *setup.world;
    FoodSystem& food = *setup.food;
    const FoodData& data = food.data();
    const FoodParams& p = data.params;
    const SettlementId castro = setup.founded;
    g.castro = castro;
    std::vector<HouseFood> before = food.houses(world, castro);
    double prev = weight(before);
    g.start = prev;
    g.start_units = units_of(before, food, castro);
    g.start_species = species(before);
    g.by_decade.push_back(prev);
    const std::int64_t start_day = world.days_elapsed();
    const std::int64_t days = static_cast<std::int64_t>(years) * kDaysPerYear;
    bool cut_done = false;
    double dowry_out = 0;
    double dowry_in = 0;
    for (std::int64_t d = 1; d <= days; ++d) {
        const std::int32_t next_doy = (world.date().day_of_year + 1) % kDaysPerYear;
        const bool herd_day = next_doy == p.day_births || next_doy == p.day_selection || next_doy == p.day_pig_slaughter;
        // G6: the cut, on 1 January of the 5th year (before the day).
        if (mode == Mode::kCut && !cut_done && next_doy == 0 &&
            world.days_elapsed() - start_day >= static_cast<std::int64_t>(kCutAt - 1) * kDaysPerYear) {
            food.scale_herds_for_test(world, castro, Fixed::ratio(2, 3));
            cut_done = true;
            const std::vector<HouseFood> now = food.houses(world, castro);
            prev = weight(now);
            g.left_by_cut = to_level(now, food, castro);
        }
        if (herd_day) before = food.houses(world, castro);
        world.step_days(1);
        const std::int32_t doy = world.date().day_of_year;
        bool died = false;
        bool moved = false;
        bool arrived = false;
        std::vector<std::pair<PersonId, std::uint8_t>> below;  // houses short of food today, by species
        std::uint8_t castro_mask = 0;                          // species the castro rebuilt or thinned today
        std::uint8_t castro_kept = 0;                          // species the castro rebuilt today (G9)
        std::int32_t warned_left = 0;                          // G9 (P964): houses gone after a warning today
        bool conflict_left = false;                            // and a move out by a conflict today
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            // G9 (P964): what happens between two autumns.
            if (e.kind == event_kind::kLeaveWarning && conflict_value::warning_phase(e.value) == conflict_value::kWarnLeft) {
                ++warned_left;
            }
            if (e.kind == event_kind::kCattleTheft && e.subject != kNobody) {
                const TheftValue t = TheftValue::unpack(e.value);
                if (t.victim == 0) {
                    const std::array<std::int64_t, kS> taken{t.cattle, t.sheep, t.goats, 0};
                    for (std::size_t k = 0; k < kS; ++k) {
                        ++g.between[k].thefts;
                        g.between[k].stolen += taken[k];
                    }
                }
            }
            if (e.kind == event_kind::kCompensationPaid) {
                const auto bits = static_cast<std::uint64_t>(e.value);
                const auto what = static_cast<std::uint8_t>((bits >> 32) & 0xFF);
                const bool in = what == conflict_value::kReturned || what == conflict_value::kOffence;
                std::int64_t all = 0;
                for (std::size_t k = 0; k < kS; ++k) all += static_cast<std::int64_t>((bits >> (8 * k)) & 0xFF);
                for (std::size_t k = 0; k < kS; ++k) {
                    if (all > 0) ++g.between[k].compensations;
                    if (!in) continue;
                    g.between[k].heads_in += static_cast<std::int64_t>((bits >> (8 * k)) & 0xFF);
                    g.between[k].heads_in_all += all;
                }
            }
            if (e.kind == event_kind::kHerdDowry && herd_value::how(e.value) == herd_value::kIn) {
                std::int64_t all = 0;
                for (std::size_t k = 0; k < kS; ++k) all += herd_value::heads(e.value, k);
                for (std::size_t k = 0; k < kS; ++k) {
                    g.between[k].heads_in += herd_value::heads(e.value, k);
                    g.between[k].heads_in_all += all;
                }
            }
            if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= world.people().size() &&
                world.people().all()[e.subject - 1].home == castro) {
                died = true;
            }
            if (e.kind == event_kind::kMove && event_kind::move_origin(e.value) == castro) moved = true;
            if (e.kind == event_kind::kHerdDowry && herd_value::how(e.value) == herd_value::kLeft) {
                for (std::size_t k = 0; k < kS; ++k) g.left_by_conflict[k] += herd_value::heads(e.value, k);
            }
            if (e.kind == event_kind::kMove && e.object == castro && event_kind::move_origin(e.value) != castro) arrived = true;
            if (e.kind == event_kind::kHerdRebuild && e.object == castro) {
                for (std::size_t k = 0; k < kS; ++k) {
                    g.kept[k] += (static_cast<unsigned>(herd_value::kept_of(e.value)) >> k) & 1U;
                    g.short_of_food[k] += (static_cast<unsigned>(herd_value::short_of(e.value)) >> k) & 1U;
                }
                if (e.subject == kNobody) {
                    castro_mask = static_cast<std::uint8_t>(castro_mask | herd_value::kept_of(e.value));
                    castro_kept = static_cast<std::uint8_t>(castro_kept | herd_value::kept_of(e.value));
                } else {
                    below.emplace_back(e.subject, herd_value::short_of(e.value));
                }
            }
            // 3b: a house that left by a conflict took its herd (and its mouths).
            if (e.kind == event_kind::kMove && event_kind::move_origin(e.value) == castro &&
                event_kind::move_reason_of(e.value) == event_kind::move_reason::kConflict) {
                g.back_since_autumn = static_cast<std::uint8_t>((1U << kS) - 1U);
                g.conflict_exits += conflict_left ? 0 : 1;
                conflict_left = true;
            }
            if (e.kind == event_kind::kCompensationPaid) {
                const auto what = static_cast<std::uint8_t>((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF);
                if (what == conflict_value::kReturned || what == conflict_value::kOffence ||
                    what == conflict_value::kInside) {
                    for (std::size_t k = 0; k < kS; ++k) {
                        if (((static_cast<std::uint64_t>(e.value) >> (8 * k)) & 0xFF) != 0) {
                            g.back_since_autumn = static_cast<std::uint8_t>(g.back_since_autumn | (1U << k));
                        }
                    }
                }
            }
            if (e.kind == event_kind::kHerdSurplus && e.object == castro) {
                for (std::size_t k = 0; k < kS; ++k) g.surplus[k] += (static_cast<unsigned>(herd_value::species_of(e.value)) >> k) & 1U;
                castro_mask = static_cast<std::uint8_t>(castro_mask | static_cast<std::uint8_t>(e.value & 0xF));
            }
        }
        for (std::size_t k = 0; k < kS; ++k) {
            g.between[k].warned_left += warned_left;
            // A move out by a conflict with no warning ending that day: M3.
            g.between[k].m3_left += conflict_left && warned_left == 0 ? 1 : 0;
        }
        if (doy == p.day_selection || doy == p.day_pig_slaughter) {
            const std::vector<HouseFood> autumn_houses = food.houses(world, castro);
            const std::size_t houses = autumn_houses.size();
            const std::array<double, kS> per_mouth = to_level(autumn_houses, food, castro);
            const std::array<double, kS> heads_now = species(autumn_houses);
            // P970: the castro decides on the heads before the slaughter (the eve's houses).
            const std::array<double, kS> heads_eve = species(before);
            const std::array<Fixed, kS> level = food.herd_level(castro);
            const double unit = static_cast<double>(food.unit_kcal(castro));
            double units = 0;
            for (const HouseFood& h : autumn_houses) units += static_cast<double>(h.need_day) / unit;
            const auto year = static_cast<std::int32_t>((world.days_elapsed() - start_day - 1) / kDaysPerYear + 1);
            for (std::size_t k = 0; k < kS; ++k) {
                if ((k == food_code::kPig) != (doy == p.day_pig_slaughter)) continue;
                g.decisions[k] += static_cast<std::int64_t>(houses);
                ++g.autumns[k];
                const unsigned kept_k = (static_cast<unsigned>(castro_kept) >> k) & 1U;
                const unsigned thinned = (static_cast<unsigned>(castro_mask & ~castro_kept) >> k) & 1U;
                const int state = kept_k != 0 ? 1 : (thinned != 0 ? 2 : 0);
                const double before_k = units > 0 && level[k] > Fixed::zero() ? heads_eve[k] / units / level[k].to_double() : 0.0;
                const Autumn here{year, per_mouth[k], before_k, units, heads_now[k]};
                if (state == 2) {
                    ++g.surplus_autumns[k];
                    g.surplus_below_level[k] += before_k < 1.0 ? 1 : 0;
                    g.surplus_lowest = std::min(g.surplus_lowest, before_k);
                }
                if (g.last_autumn[k] == 1 && state == 2) {
                    const bool back = ((static_cast<unsigned>(g.back_since_autumn) >> k) & 1U) != 0;
                    if (back) {
                        ++g.rebounds_back[k];
                    } else {
                        ++g.rebounds[k];
                    }
                    g.cases.push_back(ReboundCase{k, g.autumn[k], here, g.between[k], back});
                }
                g.last_autumn[k] = state;
                g.autumn[k] = here;
                g.between[k] = Between{};
                g.back_since_autumn = static_cast<std::uint8_t>(g.back_since_autumn & ~(1U << k));
            }
        }
        // G5 (P705): each dowry over the castro's herd that day (before it).
        if (const HerdLedger* l = food.herd_ledger(castro); l != nullptr && prev > 0) {
            const double out = ledger_weight(l->dowry_out);
            const double in = ledger_weight(l->dowry_in);
            g.wed_net += (out - dowry_out - (in - dowry_in)) / prev;
            dowry_out = out;
            dowry_in = in;
        }
        if (d % (10 * kDaysPerYear) == 0) g.by_decade.push_back(weight(food.houses(world, castro)));
        if (mode == Mode::kCut && doy == p.day_births) {
            const std::array<double, kS> r = to_level(food.houses(world, castro), food, castro);
            if (cut_done) {
                g.after_cut.push_back(r);
            } else {
                g.before_cut = r;  // the last 1 March before the cut
            }
        }
        // Quiet days are skipped: the herd only changes on these (the "other"
        // bucket checks it once a year).
        if (mode != Mode::kNeighbours && !herd_day && !died && !moved && !arrived && doy != 0) continue;
        const std::vector<HouseFood> after = food.houses(world, castro);
        if (herd_day && !died && !moved && !arrived) {
            const std::size_t which = doy == p.day_births ? 0 : 1;
            // Per species, over the houses at their level with the same members.
            std::array<double, kS> b{};
            std::array<double, kS> a{};
            for (const HouseFood& h : after) {
                const HouseFood* old = find_house(before, h.house);
                if (old == nullptr || old->members != h.members) continue;
                std::uint8_t mask = 0;
                for (const auto& [house, m] : below) {
                    if (house == h.house) mask = m;
                }
                for (std::size_t k = 0; k < kS; ++k) {
                    const double hb = old->heads[k].to_double();
                    const double ha = h.heads[k].to_double();
                    if (which == 1 && hb > 0 && ha != hb) {
                        // G6 b: growth of the year if the spring added s / (1 - s).
                        const double s = data.species[k].slaughter_share.to_double();
                        const double growth = ha / hb / (1.0 - s) - 1.0;
                        g.max_growth_excess = std::max(g.max_growth_excess, growth - data.species[k].max_growth.to_double());
                    }
                    if (which == 1 && ((static_cast<unsigned>(mask | castro_mask) >> k) & 1U) != 0) continue;
                    b[k] += hb;
                    a[k] += ha;
                }
            }
            for (std::size_t k = 0; k < kS; ++k) {
                if (b[k] <= 0 || a[k] == b[k]) continue;
                g.cycle_log[which][k] += std::log(a[k] / b[k]);
                ++g.cycle_days[which][k];
            }
        }
        const double now = weight(after);
        const double change = now - prev;
        // A death on a day someone also came or left goes with the wedding:
        // the "died" bucket keeps only what the deaths alone moved (G4).
        if (herd_day) {
            g.replacement += change;
        } else if (arrived) {
            g.arrived += change;
        } else if (moved) {
            g.moved += change;
        } else if (died) {
            g.died += change;
        } else {
            g.other += change;
        }
        prev = now;
    }
    const std::vector<HouseFood> last = food.houses(world, castro);
    g.end = weight(last);
    g.end_species = species(last);
    g.per_mouth = weighted_to_level(last, food, castro);
    g.species_per_mouth = to_level(last, food, castro);
    g.empty = last.empty();
    g.end_units = units_of(last, food, castro);
    if (const HerdLedger* l = food.herd_ledger(castro); l != nullptr) g.ledger = *l;
    return true;
}

// G10 (P745): the autumns where the assembly's announcement matches the
// selection.
struct Announced {
    std::int64_t autumns = 0;
    std::int64_t matched = 0;
    std::array<std::int64_t, kS> at_limit{};  // G10b: autumns at the limit, by species
};

bool announce(std::uint64_t seed, std::int32_t years, Announced& a) {
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return false;
    }
    World& world = *setup.world;
    const FoodSystem& food = *setup.food;
    const FoodParams& p = food.data().params;
    const SettlementId castro = setup.founded;
    constexpr std::uint8_t kSelected = (1U << food_code::kCattle) | (1U << food_code::kSheep) | (1U << food_code::kGoat);
    const std::int64_t end = world.days_elapsed() + static_cast<std::int64_t>(years) * kDaysPerYear;
    bool pending = false;
    std::uint8_t said_rebuild = 0;
    std::uint8_t said_surplus = 0;
    std::uint8_t said_limit = 0;
    while (world.days_elapsed() < end) {
        const std::int64_t today = world.days_elapsed();
        const std::int64_t next = setup.assembly->next_assembly_day(world, today);
        if (next == today + 1 && season_of(date_from_days(world.config().start_year, next).day_of_year) == Season::Autumn) {
            const HerdView view = food.herd_view(world, castro);
            pending = view.on;
            said_rebuild = static_cast<std::uint8_t>(view.said_rebuilding() & kSelected);
            said_surplus = static_cast<std::uint8_t>(view.said_surplus() & kSelected);
            said_limit = static_cast<std::uint8_t>(view.at_limit() & kSelected);
        }
        world.step_days(1);
        if (!pending || world.date().day_of_year != p.day_selection) continue;
        std::uint8_t kept = 0;
        std::uint8_t surplus = 0;
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.object != castro || e.subject != kNobody) continue;
            if (e.kind == event_kind::kHerdRebuild) kept = static_cast<std::uint8_t>(kept | herd_value::species_of(e.value));
            if (e.kind == event_kind::kHerdSurplus) surplus = static_cast<std::uint8_t>(surplus | herd_value::species_of(e.value));
        }
        ++a.autumns;
        const auto told = static_cast<std::uint8_t>(kSelected & ~said_limit);
        a.matched += (kept & told) == said_rebuild && (surplus & told) == said_surplus ? 1 : 0;
        for (std::size_t k = 0; k < kS; ++k) a.at_limit[k] += (static_cast<unsigned>(said_limit) >> k) & 1U;
        pending = false;
    }
    return true;
}

struct Summary {
    double start = 0, end = 0, replacement = 0, died = 0, moved = 0, arrived = 0, other = 0;
    std::array<double, kS> start_species{};
    double low = 1e9, high = 0, mouth = 0, mouth_high = 0;
    std::vector<double> decade;
    HerdLedger::Heads died_lost{}, moved_lost{}, to_kin{}, to_castro{}, dowry_out{}, dowry_in{};
    double died_lost_not_empty = 0;
    double wed_net_mean = 0;   // (out - in) / start, mean of the games
    double wed_net_worst = -1e9;
    std::array<std::array<double, kS>, 2> cycle_log{};
    std::array<std::array<std::int64_t, kS>, 2> cycle_days{};
    double growth_excess = -1.0;
    std::array<std::int64_t, kS> autumns{}, kept{}, surplus{}, decisions{}, short_of_food{};
    std::size_t n = 0;
};

Summary summarize(const std::vector<Game>& games) {
    Summary s;
    for (const Game& g : games) {
        ++s.n;
        s.start += g.start;
        for (std::size_t k = 0; k < kS; ++k) s.start_species[k] += g.start_species[k];
        s.end += g.end;
        s.replacement += g.replacement;
        s.died += g.died;
        s.moved += g.moved;
        s.arrived += g.arrived;
        s.other += g.other;
        const double r = g.start > 0 ? g.end / g.start : 1.0;
        s.low = std::min(s.low, r);
        s.high = std::max(s.high, r);
        s.mouth += g.per_mouth;
        s.mouth_high = std::max(s.mouth_high, g.per_mouth);
        if (s.decade.size() < g.by_decade.size()) s.decade.resize(g.by_decade.size(), 0.0);
        for (std::size_t i = 0; i < g.by_decade.size(); ++i) s.decade[i] += g.by_decade[i];
        for (std::size_t k = 0; k < kS; ++k) {
            s.died_lost[k] += g.ledger.died_lost[k];
            s.moved_lost[k] += g.ledger.moved_lost[k];
            s.to_kin[k] += g.ledger.to_kin[k];
            s.to_castro[k] += g.ledger.to_castro[k];
            s.dowry_out[k] += g.ledger.dowry_out[k];
            s.dowry_in[k] += g.ledger.dowry_in[k];
        }
        if (!g.empty) s.died_lost_not_empty += ledger_weight(g.ledger.died_lost);
        s.wed_net_mean += g.wed_net;
        s.wed_net_worst = std::max(s.wed_net_worst, g.wed_net);
        for (std::size_t w = 0; w < 2; ++w) {
            for (std::size_t k = 0; k < kS; ++k) {
                s.cycle_log[w][k] += g.cycle_log[w][k];
                s.cycle_days[w][k] += g.cycle_days[w][k];
            }
        }
        s.growth_excess = std::max(s.growth_excess, g.max_growth_excess);
        for (std::size_t k = 0; k < kS; ++k) {
            s.autumns[k] += g.autumns[k];
            s.kept[k] += g.kept[k];
            s.surplus[k] += g.surplus[k];
            s.decisions[k] += g.decisions[k];
            s.short_of_food[k] += g.short_of_food[k];
        }
    }
    if (s.n > 0) {
        s.mouth /= static_cast<double>(s.n);
        s.wed_net_mean /= static_cast<double>(s.n);
    }
    return s;
}

void report(const Summary& s, std::int32_t years, const char* title) {
    const auto pct = [&s](double v) { return s.start > 0 ? 100.0 * v / s.start : 0.0; };
    std::printf("%s: %zu partidas de %d años\n", title, s.n, years);
    std::printf("  media por década:");
    for (std::size_t i = 0; i < s.decade.size(); ++i) std::printf("  año %zu: %.1f", i * 10, s.decade[i] / static_cast<double>(s.n));
    std::printf("\n  al final: %.0f %% del de partida (la peor partida %.0f %%, la mejor %.0f %%); por boca, %.0f %% del "
                "nivel (la mayor %.0f %%)\n",
                pct(s.end), 100.0 * s.low, 100.0 * s.high, 100.0 * s.mouth, 100.0 * s.mouth_high);
    std::printf("  cambios: partos, selección y matanza %+.1f %% · días con muertes %+.2f %% · se van %+.1f %% · llegan "
                "%+.1f %% · otros días%s %+.2f %%\n",
                pct(s.replacement), pct(s.died), pct(s.moved), pct(s.arrived),
                s.other != 0 ? " (robos, si hay vecinos)" : "", pct(s.other));
    std::printf("  libro del ganado (%% del de partida): heredan parientes %.1f · el castro da %.1f · bodas, salen %.1f y "
                "entran %.1f · perdido con muertos %.2f · con los que se van %.2f\n",
                pct(ledger_weight(s.to_kin)), pct(ledger_weight(s.to_castro)), pct(ledger_weight(s.dowry_out)),
                pct(ledger_weight(s.dowry_in)), pct(ledger_weight(s.died_lost)), pct(ledger_weight(s.moved_lost)));
    // P760: the weddings, species by species, over the heads at the start.
    std::printf("  bodas, salen por especie (%% de las cabezas de partida):");
    for (std::size_t k = 0; k < kS; ++k) {
        std::printf(" %s %.1f", kNames[k],
                    s.start_species[k] > 0 ? 100.0 * Fixed::from_raw(s.dowry_out[k]).to_double() / s.start_species[k] : 0.0);
    }
    std::printf("\n");
    std::printf("  otoños del castro que se rehace / con sobra (%%); casas con hambre que sacrifican como siempre (%% de "
                "las decisiones):");
    for (std::size_t k = 0; k < kS; ++k) {
        const double a = static_cast<double>(std::max<std::int64_t>(1, s.autumns[k]));
        const double n = static_cast<double>(std::max<std::int64_t>(1, s.decisions[k]));
        std::printf(" %s %.0f / %.0f · %.1f", kNames[k], 100.0 * static_cast<double>(s.kept[k]) / a,
                    100.0 * static_cast<double>(s.surplus[k]) / a, 100.0 * static_cast<double>(s.short_of_food[k]) / n);
    }
    std::printf("\n");
}

double cycle_worst(const Summary& s, bool print) {
    double worst = 0;
    if (print) std::printf("  reposición por año con el castro entre el 90 y el 120 %% (partos x selección o matanza):");
    for (std::size_t k = 0; k < kS; ++k) {
        const auto mean = [&](std::size_t w) {
            return s.cycle_log[w][k] / static_cast<double>(std::max<std::int64_t>(1, s.cycle_days[w][k]));
        };
        const double factor = std::exp(mean(0) + mean(1));
        worst = std::max(worst, std::abs(factor - 1.0));
        if (print) std::printf(" %s x%.4f", kNames[k], factor);
    }
    if (print) std::printf("\n");
    return worst;
}

// G9: rebuilt -> surplus in the next autumn, per species, over the games
// (with heads given back by a conflict in between, apart: P753).
std::array<std::int64_t, kS> rebounds(const std::vector<Game>& games, bool back) {
    std::array<std::int64_t, kS> out{};
    for (const Game& g : games) {
        for (std::size_t k = 0; k < kS; ++k) out[k] += back ? g.rebounds_back[k] : g.rebounds[k];
    }
    return out;
}

void print_rebounds(const std::array<std::int64_t, kS>& r, const std::array<std::int64_t, kS>& back) {
    std::printf("  G9, «se rehace» y al otoño siguiente «sobra» (casos):");
    for (std::size_t k = 0; k < kS; ++k) std::printf(" %s %lld", kNames[k], static_cast<long long>(r[k]));
    std::printf("; aparte, con ganado movido por un conflicto ese año (devolución, compensación o una casa que se va; P753):");
    for (std::size_t k = 0; k < kS; ++k) std::printf(" %s %lld", kNames[k], static_cast<long long>(back[k]));
    std::printf("\n");
}

// P964: one line per case, with what changed between the two autumns.
void print_case(std::uint64_t seed, SettlementId castro, const ReboundCase& c) {
    const Between& b = c.between;
    const char* marks = c.fewer_mouths() && c.heads_came() ? "bajan las bocas, entra ganado"
                        : c.fewer_mouths()                 ? "bajan las bocas"
                        : c.heads_came()                   ? "entra ganado"
                                                           : "SIN MARCA";
    std::printf("    G9 caso%s: semilla %llu, castro %u, %s, año %d · por boca antes de la matanza %.0f %% -> %.0f %% del nivel "
                "(después %.0f %% -> %.0f %%) · unidades de "
                "consumo %.1f -> %.1f (%+.1f %%) · cabezas %.1f -> %.1f · marchas %d (aviso %d, M3 %d) · robos %d (%lld "
                "cabezas de la especie) · compensaciones %d · entran %lld cabezas de la especie (%lld de todas) · [%s]\n",
                c.back ? " aparte (P753)" : "", static_cast<unsigned long long>(seed), static_cast<unsigned>(castro),
                kNames[c.species], c.surplus.year, 100.0 * c.rebuilt.per_mouth_before, 100.0 * c.surplus.per_mouth_before,
                100.0 * c.rebuilt.per_mouth, 100.0 * c.surplus.per_mouth, c.rebuilt.units,
                c.surplus.units, c.rebuilt.units > 0 ? 100.0 * (c.surplus.units / c.rebuilt.units - 1.0) : 0.0,
                c.rebuilt.heads, c.surplus.heads, b.warned_left + b.m3_left, b.warned_left, b.m3_left, b.thefts,
                static_cast<long long>(b.stolen), b.compensations, static_cast<long long>(b.heads_in),
                static_cast<long long>(b.heads_in_all), marks);
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::int32_t years = 50;
    bool check = false;
    bool only_neighbours = false;
    std::string_view only;
    std::int64_t g10_games = 200;
    std::int64_t neighbour_seeds = -1;  // P761: 300 unless given
    bool w17 = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--semillas" && i + 1 < argc) {
            seeds = std::atoll(argv[++i]);
        } else if (a == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--vecinos") {
            only_neighbours = true;
        } else if (a == "--sin-conflictos") {
            g_no_conflicts = true;
        } else if (a == "--solo" && i + 1 < argc) {
            only = argv[++i];
        } else if (a == "--g10" && i + 1 < argc) {
            g10_games = std::atoll(argv[++i]);
        } else if (a == "--w17") {
            w17 = true;
        } else if (a == "--semillas-vecinos" && i + 1 < argc) {
            neighbour_seeds = std::atoll(argv[++i]);
        } else {
            std::fprintf(stderr, "uso: galsim_herd_criteria [--semillas N] [--anios Y] [--comprobar] [--vecinos] [--sin-conflictos] "
                                 "[--solo base|vecinos|corte|anuncio] [--g10 N] [--semillas-vecinos N] [--w17]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;
    if (only_neighbours) only = "vecinos";
    if (neighbour_seeds < 0) neighbour_seeds = only == "vecinos" && seeds != 100 ? seeds : 300;
    if (neighbour_seeds < 1) return 2;
    const bool run_base = only.empty() || only == "base";
    const bool run_neighbours = only.empty() || only == "vecinos";
    const bool run_cut = only.empty() || only == "corte";
    const bool run_g10 = (only.empty() || only == "anuncio") && g10_games > 0;
    if (!run_base && !run_neighbours && !run_cut && !run_g10) return 2;

    const auto play_all = [&](Mode mode, std::int32_t y, std::vector<Game>& out) {
        const std::int64_t count = mode == Mode::kNeighbours ? neighbour_seeds : seeds;
        for (std::int64_t s = 1; s <= count; ++s) {
            Game g;
            g.seed = static_cast<std::uint64_t>(s);
            if (!play(static_cast<std::uint64_t>(s), y, mode, g)) return false;
            out.push_back(std::move(g));
        }
        return true;
    };
    std::printf("Ganado del castro (peso: vacas x3, ovejas, cabras y cerdos x1)\n\n");
    bool ok = true;
    const auto verdict = [&ok](const std::string& name, bool pass) {
        std::printf("%s: %s\n", name.c_str(), pass ? "cumple" : "NO CUMPLE");
        ok = ok && pass;
    };
    std::vector<std::pair<std::string, bool>> verdicts;
    std::vector<std::string> g7;  // shown only (stage 4)
    std::int64_t total_rebounds = 0;  // without neighbours and with the cut: 0
    std::int64_t surplus_below = 0;  // P970
    bool back_ok = true;  // P753: at most 1 per species in 100 games with a conflict's heads
    bool neighbours_ok = true;  // P964
    std::string neighbours_warning;
    const auto add_rebounds = [&](const std::vector<Game>& games, Mode mode) {
        const std::array<std::int64_t, kS> r = rebounds(games, false);
        const std::array<std::int64_t, kS> b = rebounds(games, true);
        print_rebounds(r, b);
        for (const Game& g : games) {
            for (const ReboundCase& c : g.cases) print_case(g.seed, g.castro, c);
        }
        const std::int64_t cap = std::max<std::int64_t>(1, static_cast<std::int64_t>(games.size()) / 100);
        for (const std::int64_t v : b) back_ok = back_ok && v <= cap;
        // P970: «sobra» only at or above the level per mouth (before the slaughter), in every set.
        std::array<std::int64_t, kS> sa{}, sb{};
        double lowest = 1e9;
        for (const Game& g : games) {
            for (std::size_t k = 0; k < kS; ++k) {
                sa[k] += g.surplus_autumns[k];
                sb[k] += g.surplus_below_level[k];
            }
            lowest = std::min(lowest, g.surplus_lowest);
        }
        std::printf("  P970, otoños con «sobra» por debajo del nivel por boca (antes de la matanza; 0):");
        for (std::size_t k = 0; k < kS; ++k) {
            std::printf(" %s %lld de %lld", kNames[k], static_cast<long long>(sb[k]), static_cast<long long>(sa[k]));
            surplus_below += sb[k];
        }
        std::printf("; el más bajo %.0f %%\n", lowest < 1e8 ? 100.0 * lowest : 0.0);
        if (mode != Mode::kNeighbours) {
            for (const std::int64_t v : r) total_rebounds += v;
            return;
        }
        // P964: <= 1 per species and <= 2 in all in 300 games, each explained.
        std::int64_t all = 0;
        bool per_species = true;
        for (const std::int64_t v : r) {
            all += v;
            per_species = per_species && v <= 1;
        }
        bool explained = true;
        for (const Game& g : games) {
            for (const ReboundCase& c : g.cases) explained = explained && (c.back || c.explained());
        }
        neighbours_ok = neighbours_ok && explained;
        if (games.size() >= 300) {
            neighbours_ok = neighbours_ok && per_species && all <= 2;
        } else if (!per_species || all > 2) {
            neighbours_warning = "AVISO G9 con vecinos: " + std::to_string(all) + " casos en " + std::to_string(games.size()) +
                                 " partidas (tope 1 por especie y 2 en total; se juzga con 300, P964)";
        }
    };
    if (run_base) {
        std::vector<Game> games;
        if (!play_all(Mode::kBase, years, games)) return 1;
        const Summary s = summarize(games);
        report(s, years, "Sin vecinos");
        const double worst = cycle_worst(s, true);
        const double other = s.start > 0 ? 100.0 * s.other / s.start : 0.0;
        const double died = s.start > 0 ? 100.0 * s.died / s.start : 0.0;
        std::printf("  bodas, cada dote sobre el rebaño del castro ese día, lo que sale menos lo que entra: media %+.1f %%, "
                    "la partida que más pierde %+.1f %%\n",
                    100.0 * s.wed_net_mean, 100.0 * s.wed_net_worst);
        std::printf("  la casa que más crece en un año, sobre su crecimiento máximo: %+.2f puntos\n", 100.0 * s.growth_excess);
        // G5 (P707): the 5 games that lose the most by weddings, per mouth at the end.
        std::vector<const Game*> by_loss;
        for (const Game& g : games) by_loss.push_back(&g);
        std::stable_sort(by_loss.begin(), by_loss.end(), [](const Game* a, const Game* b) { return a->wed_net > b->wed_net; });
        by_loss.resize(std::min<std::size_t>(5, by_loss.size()));
        bool worst_end_ok = true;
        std::printf("  las 5 partidas que más pierden por bodas (pierden · acaban por boca):");
        for (const Game* g : by_loss) {
            std::printf(" %.1f %% · %.0f %%;", 100.0 * g->wed_net, 100.0 * g->per_mouth);
            worst_end_ok = worst_end_ok && g->per_mouth >= 0.9;
        }
        std::printf("\n");
        add_rebounds(games, Mode::kBase);
        std::printf("\n");
        verdicts.emplace_back("G1 reposición sin causa (castro entre el 90 y el 120 %, cada especie x1 ± 0,5 % al año; otros días 0)",
                              worst <= 0.005 && std::abs(other) <= 0.1);
        verdicts.emplace_back("G2 sin extinción (ninguna < 25 %, media >= 50 %)",
                              s.low >= 0.25 && s.start > 0 && s.end / s.start >= 0.5);
        verdicts.emplace_back("G3 sin explosión (ninguna > 200 % del nivel por boca)", s.mouth_high <= 2.0);
        verdicts.emplace_back("G4 ninguna cabeza sale con un muerto (salvo castro vacío)",
                              s.died_lost_not_empty == 0.0 && std::abs(died) < 1e-6);
        verdicts.emplace_back("G5 bodas sobre el rebaño del día (media entre -5 % y +5 %; las 5 que más pierden acaban "
                              ">= 90 % del nivel por boca)",
                              std::abs(s.wed_net_mean) <= 0.05 && worst_end_ok);
        verdicts.emplace_back("G8 por boca a los años pedidos (media entre 80 % y 130 % del nivel)",
                              s.mouth >= 0.8 && s.mouth <= 1.3);
    }
    if (run_neighbours) {
        std::vector<Game> games;
        if (!play_all(Mode::kNeighbours, years, games)) return 1;
        const Summary s = summarize(games);
        report(s, years, "Con vecinos (robos)");
        std::printf("  W1 y W2 a %d años: galsim_conflict_criteria --anios %d --comprobar\n", years, years);
        // G7 (P706): per species and per mouth, the games left empty apart.
        std::size_t empty = 0;
        std::size_t undone = 0;
        std::string undone_list;
        for (const Game& g : games) {
            empty += g.empty ? 1U : 0U;
            if (g.undone()) {
                ++undone;
                char buf[96];
                std::snprintf(buf, sizeof buf, " %llu (%.1f -> %.1f unidades)", static_cast<unsigned long long>(g.seed), g.start_units,
                              g.end_units);
                undone_list += buf;
            }
        }
        std::printf("  por boca, %% del nivel al final (media · la peor sin deshechos · partidas < 25 %%; %zu vacías aparte, "
                    "%zu deshechos fuera de «ninguna < 10 %%», P1661):", empty, undone);
        for (std::size_t k = 0; k < kS; ++k) {
            double mean = 0;
            double low = 1e9;
            std::uint64_t low_seed = 0;
            std::int64_t under = 0;
            std::size_t n = 0;
            for (const Game& g : games) {
                if (g.empty) continue;
                const double v = g.species_per_mouth[k];
                mean += v;
                // P1661: an undone castro counts in the mean and in «<= 9 of 300», not in «none < 10 %».
                if (v < low && !g.undone()) {
                    low = v;
                    low_seed = g.seed;
                }
                under += v < 0.25 ? 1 : 0;
                ++n;
            }
            mean = n > 0 ? mean / static_cast<double>(n) : 0.0;
            if (n == 0) low = 0.0;
            std::printf(" %s %.1f · %.1f (semilla %llu) · %lld;", kNames[k], 100.0 * mean, 100.0 * low,
                        static_cast<unsigned long long>(low_seed), static_cast<long long>(under));

            // G7-3 (P719): what the claim of stage 3a fixes alone.
            if (!g_no_conflicts) {
                // Stage 4a (P761, ADR 0063 §16.6): G7 whole, with the chase and
                // «Atentos»: <= 9 of 300 below 25 %, mean >= 60 %, none < 10 %;
                // judged on 300 games, a smaller set only warns.
                if (n >= 300) {
                    verdicts.emplace_back(std::string("G7 ") + kNames[k] +
                                              " por boca con vecinos y persecución (<= 9 de 300 partidas < 25 %, media >= 60 %, "
                                              "ninguna < 10 % sin los castros deshechos, P1661)",
                                          mean >= 0.60 && low >= 0.10 &&
                                              static_cast<double>(under) <= 0.03 * static_cast<double>(n));
                } else if (static_cast<double>(under) > 0.03 * static_cast<double>(n)) {
                    g7.push_back(std::string("AVISO G7 ") + kNames[k] + ": " + std::to_string(under) + " de " +
                                 std::to_string(n) + " partidas < 25 % (más de 3 de 100; se juzga con 300, P761)");
                }
            } else if (k == food_code::kCattle) {
                verdicts.emplace_back("G7-3 vacas por boca con reclamación (media >= 55 %, <= 3 partidas de 100 < 25 %)",
                                      n > 0 && mean >= 0.55 && static_cast<double>(under) <= 0.03 * static_cast<double>(n));
            }
            if (g_no_conflicts && k == food_code::kSheep) {
                verdicts.emplace_back("G7-3 ovejas por boca con reclamación (media >= 80 %, ninguna < 25 %)",
                                      n > 0 && mean >= 0.8 && under == 0);
            }
        }
        std::printf("\n");
        // P1661: the undone castros with their seed; more than 3 of 300 is a matter of the conflicts.
        std::printf("  castros deshechos (al final < 50 %% de las unidades de consumo de la fundación y alguna casa ida por un "
                    "conflicto; semilla, unidades):%s%s\n", undone_list.empty() ? " ninguno" : "", undone_list.c_str());
        if (!g_no_conflicts && static_cast<double>(undone) > 0.01 * static_cast<double>(games.size())) {
            g7.push_back("AVISO G7: " + std::to_string(undone) + " castros deshechos de " + std::to_string(games.size()) +
                         " (más de 3 de 300: es de los conflictos, no del ganado; P1661)");
        }
        // The games below 25 % (seed, species) and what the houses that left
        // by a conflict took out (P729), to tell the thefts from the exits.
        std::printf("  partidas < 25 %% (semilla: especie y cabezas sacadas por casas que se fueron por un conflicto):");
        std::array<std::int64_t, kS> left_all{};
        for (const Game& g : games) {
            for (std::size_t k = 0; k < kS; ++k) left_all[k] += g.left_by_conflict[k];
            if (g.empty) continue;
            for (std::size_t k = 0; k < kS; ++k) {
                if (g.species_per_mouth[k] < 0.25) {
                    std::printf(" %llu: %s (%lld);", static_cast<unsigned long long>(g.seed), kNames[k],
                                static_cast<long long>(g.left_by_conflict[k]));
                }
            }
        }
        std::printf("\n  cabezas sacadas por casas que se fueron por un conflicto, en todas las partidas:");
        for (std::size_t k = 0; k < kS; ++k) std::printf(" %s %lld", kNames[k], static_cast<long long>(left_all[k]));
        std::printf("\n");
        add_rebounds(games, Mode::kNeighbours);
        std::printf("\n");
        if (w17) {
            // W17 (ADR 0063 §16.6): the same seeds without neighbours, the
            // same years; heads at the end with / without, summed.
            std::vector<Game> bare;
            for (std::int64_t i = 1; i <= neighbour_seeds; ++i) {
                Game g;
                g.seed = static_cast<std::uint64_t>(i);
                if (!play(static_cast<std::uint64_t>(i), years, Mode::kBase, g)) return 1;
                bare.push_back(std::move(g));
            }
            double with_cattle = 0, without_cattle = 0, with_all = 0, without_all = 0;
            for (std::size_t i = 0; i < games.size() && i < bare.size(); ++i) {
                with_cattle += games[i].end_species[food_code::kCattle];
                without_cattle += bare[i].end_species[food_code::kCattle];
                with_all += games[i].end;
                without_all += bare[i].end;
            }
            const double cattle = without_cattle > 0 ? 100.0 * with_cattle / without_cattle : 0.0;
            const double all = without_all > 0 ? 100.0 * with_all / without_all : 0.0;
            std::printf("  W17 a %d años, con vecinos frente a la misma semilla sin ellos: vacas %.1f %%, cabezas (vacas x3) %.1f %% "
                        "(>= 70)\n\n",
                        years, cattle, all);
            verdicts.emplace_back("W17 ganado con vecinos y persecución frente a sin vecinos (>= 70 % vacas y cabezas)",
                                  cattle >= 70.0 && all >= 70.0);
        }
    }
    if (run_cut) {
        std::vector<Game> games;
        if (!play_all(Mode::kCut, kCutYears, games)) return 1;
        const Summary s = summarize(games);
        std::printf("Corte de un tercio el 1 de enero del año %d: %zu partidas de %d años\n", kCutAt, s.n, kCutYears);
        std::array<double, kS> before{};
        std::size_t rows = 0;
        for (const Game& g : games) {
            for (std::size_t k = 0; k < kS; ++k) before[k] += g.before_cut[k];
            rows = rows == 0 ? g.after_cut.size() : std::min(rows, g.after_cut.size());
        }
        std::printf("  por boca, %% del nivel (media), el 1 de marzo antes del corte:");
        for (std::size_t k = 0; k < kS; ++k) std::printf(" %s %.0f", kNames[k], 100.0 * before[k] / static_cast<double>(s.n));
        std::printf("\n");
        // P705: half way from what was left to 90 %, and 90 %.
        constexpr std::int32_t kHalfLimit[kS] = {11, 6, 2, 1};
        constexpr std::int32_t kLimit[kS] = {20, 12, 3, 2};
        std::array<double, kS> left{};
        for (const Game& g : games) {
            for (std::size_t k = 0; k < kS; ++k) left[k] += g.left_by_cut[k] / static_cast<double>(s.n);
        }
        std::printf("  por boca, %% del nivel (media), justo después del corte:");
        for (std::size_t k = 0; k < kS; ++k) std::printf(" %s %.0f", kNames[k], 100.0 * left[k]);
        std::printf("\n");
        std::array<std::int32_t, kS> half{-1, -1, -1, -1};
        std::array<std::int32_t, kS> back{-1, -1, -1, -1};
        for (std::size_t y = 0; y < rows; ++y) {
            std::printf("  1 de marzo, %zu años y 2 meses tras el corte:", y);
            for (std::size_t k = 0; k < kS; ++k) {
                double m = 0;
                for (const Game& g : games) m += g.after_cut[y][k];
                m /= static_cast<double>(s.n);
                if (half[k] < 0 && m >= (left[k] + 0.9) / 2) half[k] = static_cast<std::int32_t>(y);
                if (back[k] < 0 && m >= 0.9) back[k] = static_cast<std::int32_t>(y);
                std::printf(" %s %.0f", kNames[k], 100.0 * m);
            }
            std::printf("\n");
        }
        bool in_time = true;
        std::printf("  años hasta medio camino:");
        for (std::size_t k = 0; k < kS; ++k) {
            std::printf(" %s %d (<= %d)", kNames[k], half[k], kHalfLimit[k]);
            in_time = in_time && half[k] >= 0 && half[k] <= kHalfLimit[k];
        }
        std::printf("\n  años hasta el 90 %%:");
        for (std::size_t k = 0; k < kS; ++k) {
            std::printf(" %s %d (<= %d)", kNames[k], back[k], kLimit[k]);
            in_time = in_time && back[k] >= 0 && back[k] <= kLimit[k];
        }
        std::printf("\n  la casa que más crece en un año, sobre su crecimiento máximo: %+.2f puntos\n", 100.0 * s.growth_excess);
        add_rebounds(games, Mode::kCut);
        std::printf("\n");
        verdicts.emplace_back("G6 se rehace (medio camino en 11, 6, 2 y 1 años; al 90 % en 20, 12, 3 y 2; ninguna casa > "
                              "máximo + 0,5 puntos)",
                              in_time && s.growth_excess <= 0.005);
    }
    if (run_g10) {
        Announced a;
        for (std::int64_t seed = 1; seed <= g10_games; ++seed) {
            if (!announce(static_cast<std::uint64_t>(seed), 15, a)) return 1;
        }
        const double share = a.autumns > 0 ? static_cast<double>(a.matched) / static_cast<double>(a.autumns) : 0.0;
        std::printf("Lo que anuncia la asamblea de otoño y lo que hace el castro el 15 de octubre: %lld partidas de 15 años\n"
                    "  coinciden %lld de %lld otoños (%.1f %%)\n\n",
                    static_cast<long long>(g10_games), static_cast<long long>(a.matched), static_cast<long long>(a.autumns),
                    100.0 * share);
        verdicts.emplace_back("G10 la asamblea de otoño anuncia lo que hace el castro el 15-X, o «al límite» (>= 95 % de los otoños)",
                              a.autumns > 0 && share >= 0.95);
        // G10b (P754): «al límite» must not cover the criterion.
        double worst = 0.0;
        std::printf("  «al límite» por especie:");
        for (std::size_t k = 0; k < food_code::kPig; ++k) {
            const double part = a.autumns > 0 ? static_cast<double>(a.at_limit[k]) / static_cast<double>(a.autumns) : 0.0;
            worst = std::max(worst, part);
            std::printf(" %s %lld (%.1f %%)%s", kNames[k], static_cast<long long>(a.at_limit[k]), 100.0 * part,
                        k + 1 < food_code::kPig ? "," : "\n\n");
        }
        verdicts.emplace_back("G10b «al límite» en <= 20 % de los otoños de cada especie", a.autumns > 0 && worst <= 0.20);
    }
    verdicts.emplace_back("G9 ningún castro pasa de «se rehace» a «sobra» al otoño siguiente (sin vecinos y con el corte, 0 "
                          "casos; con vecinos, <= 1 por especie y <= 2 en 300 partidas, cada uno con «bajan las bocas» o "
                          "«entra ganado», P964; con ganado devuelto por un conflicto, como mucho 1 por especie en 100 "
                          "partidas, P753)",
                          total_rebounds == 0 && back_ok && neighbours_ok);
    verdicts.emplace_back("P970 «sobra» solo con el rebaño por boca al 100 % del nivel o más (antes de la matanza), en todas las tandas",
                          surplus_below == 0);
    if (!check) return 0;
    for (const std::string& line : g7) std::printf("%s\n", line.c_str());
    if (!neighbours_warning.empty()) std::printf("%s\n", neighbours_warning.c_str());
    for (const auto& [name, pass] : verdicts) verdict(name, pass);
    return ok ? 0 : 1;
}
