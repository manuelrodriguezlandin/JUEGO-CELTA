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
#include "galsim/neighbours.hpp"
#include "galsim/scenario.hpp"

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
};

void count_conflicts(const World& world, const ConflictSystem& cs, std::int32_t cap, std::int64_t start, Count& c) {
    const std::span<const Event> log = world.events().events();
    const std::int64_t end = world.days_elapsed();
    std::vector<std::int64_t> open_at(static_cast<std::size_t>(end - start + 2), 0);
    std::vector<std::array<std::int16_t, neighbour_code::kCount>> per(static_cast<std::size_t>(end - start + 2));
    bool grave_break = false;
    for (const Conflict& k : cs.conflicts()) {
        ++c.conflicts;
        if (k.origin >= 0 && static_cast<std::size_t>(k.origin) < log.size()) {
            const Event& o = log[static_cast<std::size_t>(k.origin)];
            const bool ok = (k.cause == conflict_code::kCauseTheft && o.kind == event_kind::kCattleTheft) ||
                            (k.cause == conflict_code::kCauseRevenge && o.kind == event_kind::kConflictClosed &&
                             conflict_value::outcome_of(o.value) == conflict_code::kFight);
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
        if (k.house != kNobody) {
            const std::int64_t from = k.opened - start;
            const std::int64_t to = (k.open() ? end + 1 : k.closed) - start;
            for (std::int64_t d = std::max<std::int64_t>(0, from); d < to && d < static_cast<std::int64_t>(open_at.size()); ++d) {
                ++open_at[static_cast<std::size_t>(d)];
                ++per[static_cast<std::size_t>(d)][k.neighbour];
            }
        }
        if (k.open()) continue;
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

bool play(std::uint64_t seed, std::int32_t years, bool alert, Count& c, bool detail) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = g_conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup || setup.neighbours == nullptr || !setup.neighbours->enabled()) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return false;
    }
    World& world = *setup.world;
    if (alert) (void)setup.neighbours->set_test_stance(world, war_code::kAlert);
    const std::int64_t start = world.days_elapsed();
    for (std::int32_t y = 0; y <= years; ++y) {
        if (y % 10 == 0 && y / 10 < static_cast<std::int32_t>(c.herd.size())) {
            c.herd[static_cast<std::size_t>(y / 10)] += castro_heads(world, *setup.food, setup.founded);
            ++c.herd_n[static_cast<std::size_t>(y / 10)];
        }
        if (y == years) break;
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            world.step_days(1);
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
    }
    const std::span<const Person> all = world.people().all();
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
        count_conflicts(world, *setup.conflicts, setup.neighbours->neighbours().params.open_conflicts_max, start, c);
        if (detail) {
            for (const Conflict& k : setup.conflicts->conflicts()) {
                const Date d = date_from_days(world.config().start_year, k.opened);
                std::printf("  %s: conflicto %u (%s, %s, peso %d, eslabón %d) %s %s\n", format_date_es(d).c_str(), k.id,
                            std::string(kConflictCauseIds[k.cause]).c_str(), k.scale == conflict_scale::kB ? "B" : "C",
                            k.weight, k.chain,
                            k.house != kNobody ? setup.neighbours->neighbours().neighbours[k.neighbour].speech.c_str()
                                               : "entre vecinos",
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
        } else {
            std::fprintf(stderr, "uso: galsim_conflict_criteria [--semillas N] [--anios Y] [--comprobar] [--detalle SEMILLA] [--sin-conflictos]\n");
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
    for (std::int64_t s = 1; s <= seeds; ++s) {
        if (!play(static_cast<std::uint64_t>(s), years, false, calm, false)) return 1;
        if (!play(static_cast<std::uint64_t>(s), years, true, alert, false)) return 1;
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
    }
    return ok ? 0 : 1;
}
