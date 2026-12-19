// Criteria of the economy, E1 «la despensa a la vista» (ADR 0076; design
// economia.md §15.8, P915): E-M1, E-M2, E-M2b, E-M2c, E-M3, E-M9, E-M10,
// E-M11, E-M12 and E-M13.
//
//   galsim_economy_criteria --e1 [--semillas N] [--anios Y] [--malos N] [--pares N]
//                           [--solo corta|malos] [--detalle SEMILLA] [--comprobar]
//
// Tandas (the founding with everything on as the text game: the command, the
// conflicts inside, the mountain and the larder; no orders):
//  - corta: N seeds x Y years (100 x 10): E-M1 every day, E-M2, E-M2b and
//    E-M2c (by year class), E-M10, E-M11 (weekly, with each house's trust),
//    E-M13 and E-M9 (the larder's time per person-day, with an observer);
//  - malos: N seeds x 3 years (100), the second agricultural year forced bad
//    (force_next_year): E-M3 with the lights of 1 November after the bad harvest;
//  - E-M12: the first P seeds of the corta (--pares, 5) again with the larder
//    off: the same hash every day.
// Hunger (§15.8): a member of the house below 80 % of the need 7 days in a
// row (the food's hunger counter, P106: the house's ration alone never goes
// below 80 %); its first day is the start of the episode. The exact colour is the larder's (with hysteresis).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;
using namespace galsim::larder_code;

namespace {

class Timer final : public SystemObserver {
public:
    std::size_t index = SIZE_MAX;
    std::chrono::steady_clock::time_point start;
    std::int64_t total_ns = 0;
    void before(std::size_t i) override {
        if (i == index) start = std::chrono::steady_clock::now();
    }
    void after(std::size_t i) override {
        if (i == index) total_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
    }
};

struct Tally {
    std::int64_t yes = 0;
    std::int64_t n = 0;
    double pct() const { return n > 0 ? 100.0 * static_cast<double>(yes) / static_cast<double>(n) : 0.0; }
};

struct Totals {
    // E-M1
    std::int64_t days = 0;
    std::int64_t book_fails = 0;
    std::int64_t arrow_fails = 0;
    // E-M2
    Tally foreseen;  // hunger episodes of houses that existed 30 days before: red 30 days before
    // E-M2b, E-M2c by year class (0 normal, 1 scarce, 2 bad)
    std::array<Tally, 3> green_hungry{};
    std::array<Tally, 3> red_hungry{};
    // E-M3
    Tally green_bad;
    Tally amber_bad;
    Tally red_bad;
    // E-M10
    std::int64_t changes = 0;
    double house_years = 0;
    double worst_changes = 0;
    // E-M11
    Tally two_ok;
    Tally one_ok;
    Tally range_ok;
    Tally colour_ok;  // days with trust >= 60
    // E-M13
    std::int64_t house_warnings = 0;
    std::array<std::int64_t, 4> warning_kinds{};  // by larder_code::kWarn...
    std::int64_t house_days = 0;
    std::array<std::int64_t, 4> colour_days{};  // red, amber, green, none (report)
    std::array<std::array<std::int64_t, 3>, 12> month_colour{};  // by month: red, amber, green
    std::array<std::int64_t, 3> castro_warnings{};
    std::array<std::int64_t, 3> class_days{};
    // E-M9
    std::int64_t larder_ns = 0;
    std::int64_t person_days = 0;
    // E-M12
    std::int64_t pairs = 0;
    std::int64_t pair_fails = 0;
};

struct HouseTrack {
    std::uint8_t colour = kNoColour;
    std::int64_t first = -1;
    std::int64_t last = -1;
    std::int64_t changes = 0;
    std::int64_t short_run = 0;     // days in a row below 80 %
    bool hungry = false;            // inside an episode
    std::map<std::int64_t, std::uint8_t> colours;  // day -> colour (for E-M2's 30 days before)
};

FoundingOptions options(bool larder) {
    FoundingOptions o;
    o.prestige = true;
    o.conflicts = true;
    o.mountain = true;
    o.larder = larder;
    return o;
}

const std::string kDataDir = GALSIM_DATA_DIR;

std::int32_t doy_of(const World& w) { return w.date().day_of_year; }

// One game of the corta or of the malos.
bool play(std::uint64_t seed, std::int64_t years, bool bad, bool detail, Totals& t) {
    FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, options(true));
    if (!s) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), s.error.c_str());
        return false;
    }
    World& world = *s.world;
    if (bad) s.food->force_next_year(food_code::kBadYear);
    Timer timer;
    timer.index = world.system_count() - 1;  // the larder is the last
    world.set_observer(&timer);
    const LarderData& data = s.larder->data();
    const Fixed hy = data.params.hysteresis;
    std::map<PersonId, HouseTrack> houses;
    // E-M2b/E-M2c/E-M3: the houses lit on 1 March (or 1 November) and the window up to 31 July.
    struct Watch {
        PersonId house;
        std::uint8_t colour;
        std::uint8_t year_class;
        bool hungry = false;
        bool helped = false;
    };
    std::vector<Watch> watch;
    std::int64_t watch_until = -1;
    bool watch_bad = false;
    const std::int64_t end = world.days_elapsed() + years * kDaysPerYear;
    while (world.days_elapsed() < end) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::int32_t doy = doy_of(world);
        const LarderCastro* c = s.larder->castro(s.founded);
        if (c == nullptr) continue;
        const std::span<const LarderHouse> hs = s.larder->houses(s.founded);
        t.person_days += static_cast<std::int64_t>(world.people().living().size());
        // E-M1
        std::int64_t sum = 0;
        for (const LarderHouse& h : hs) sum += h.food + h.reserve;
        ++t.days;
        if (sum != c->stores || c->stores != s.food->ledger(s.founded)->stores()) {
            ++t.book_fails;
            if (detail) std::printf("  día %lld: casas %lld, libro %lld\n", static_cast<long long>(today), static_cast<long long>(sum),
                                    static_cast<long long>(c->stores));
        }
        if (c->arrow_days > 0) {
            const FoodLedger& w = c->week;
            if (c->in_kcal - c->out_kcal != w.stores() - w.initial - w.harvested - w.seed_to_food + w.seed_from_food) ++t.arrow_fails;
        }
        // E-M13: today's warnings, by the class of the agricultural year.
        if (!bad) {
            const std::uint8_t cls = std::min<std::uint8_t>(s.food->weather().year_class, 2);
            ++t.class_days[cls];
            for (const LarderWarning& w : s.larder->warnings(s.founded, today, today)) {
                ++t.castro_warnings[cls];
                ++t.warning_kinds[std::min<std::size_t>(w.kind, 3)];
                if (w.kind != kWarnCastro) ++t.house_warnings;
            }
        }
        // Houses: lights, changes, hunger (E-M2, E-M10).
        for (const LarderHouse& h : hs) {
            HouseTrack& tr = houses[h.house];
            if (tr.first < 0) tr.first = today;
            if (tr.last == today - 1 && tr.colour != kNoColour && h.colour[kFood] != tr.colour) ++tr.changes;
            tr.colour = h.colour[kFood];
            tr.last = today;
            tr.colours[today] = h.colour[kFood];
            // Hunger (§15.8): a member below umbral_hambre (80 %) 7 days in a row (the food's counter, P106).
            tr.short_run = h.max_hunger >= 7 ? tr.short_run + 1 : 0;
            if (tr.short_run == 1 && !tr.hungry) {
                tr.hungry = true;
                const std::int64_t start = today - 6;
                const auto before = tr.colours.find(start - 30);
                if (before != tr.colours.end()) {
                    ++t.foreseen.n;
                    t.foreseen.yes += before->second == kRed ? 1 : 0;
                    if (detail && before->second != kRed) {
                        std::printf("  casa %u: hambre desde el día %lld sin rojo 30 días antes\n", h.house,
                                    static_cast<long long>(start));
                    }
                }
                for (Watch& wt : watch) wt.hungry = wt.hungry || (wt.house == h.house && today <= watch_until);
            }
            if (tr.short_run == 0) tr.hungry = false;
            if (bad) continue;
            ++t.house_days;
            ++t.colour_days[std::min<std::size_t>(h.colour[kFood], 3)];
            if (h.colour[kFood] < 3) ++t.month_colour[static_cast<std::size_t>(month_of(doy))][h.colour[kFood]];
        }
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kFoodHelp) continue;
            for (Watch& wt : watch) wt.helped = wt.helped || (wt.house == e.object && today <= watch_until);
        }
        // E-M11, weekly with each house's trust.
        if (today % 7 == 0) {
            std::map<PersonId, std::int32_t> trust;
            for (const auto& [id, tv] : s.larder->trusts(world)) trust[id] = tv;
            for (const LarderHouse& h : hs) {
                const std::int64_t q = s.larder->kg_of(h.food);
                if (q < data.params.almost_nothing_kg) continue;
                const Fixed shift = s.larder->range_draw(world, h.house);
                for (const std::int32_t tv : {75, 45, 15}) {
                    const Seen seen = larder_rules::see_amount(data, kRealistic, q, tv, shift, data.params.almost_nothing_kg);
                    const std::int64_t err = std::abs(seen.value - q);
                    if (seen.how == kTwoDigits) {
                        ++t.two_ok.n;
                        t.two_ok.yes += err * 100 <= q * 5 ? 1 : 0;
                    } else if (seen.how == kOneDigit) {
                        ++t.one_ok.n;
                        t.one_ok.yes += err * 100 <= q * 50 ? 1 : 0;
                    } else if (seen.how == kRange) {
                        ++t.range_ok.n;
                        t.range_ok.yes += seen.lo <= q && q <= seen.hi ? 1 : 0;
                    }
                }
                const auto it = trust.find(h.house);
                if (it != trust.end() && it->second >= 60) {
                    Seen seen = larder_rules::see_amount(data, kRealistic, q, it->second, shift, data.params.almost_nothing_kg);
                    const std::uint8_t known = larder_rules::seen_colour(seen, s.larder->kg_of(h.food_just),
                                                                         s.larder->kg_of(h.food_margin), h.previous[kFood], hy);
                    ++t.colour_ok.n;
                    t.colour_ok.yes += known == h.colour[kFood] ? 1 : 0;
                }
            }
        }
        // E-M2b/E-M2c (1 March) and E-M3 (1 November after the bad harvest).
        const std::uint8_t year_class = std::min<std::uint8_t>(s.food->weather().year_class, 2);
        const bool march = doy == 59;
        const bool november = doy == 304;
        if (today == watch_until) {
            for (const Watch& wt : watch) {
                const bool hit = wt.hungry;
                if (watch_bad) {
                    Tally& tl = wt.colour == kGreen ? t.green_bad : wt.colour == kAmber ? t.amber_bad : t.red_bad;
                    ++tl.n;
                    tl.yes += hit ? 1 : 0;
                } else if (wt.colour == kGreen) {
                    ++t.green_hungry[wt.year_class].n;
                    t.green_hungry[wt.year_class].yes += hit ? 1 : 0;
                } else if (wt.colour == kRed) {
                    ++t.red_hungry[wt.year_class].n;
                    t.red_hungry[wt.year_class].yes += hit || wt.helped ? 1 : 0;
                }
            }
            watch.clear();
        }
        const bool open_bad = bad && november && s.food->weather().year_class == food_code::kBadYear && watch.empty();
        if ((!bad && march) || open_bad) {
            watch.clear();
            watch_bad = open_bad;
            // Up to 31 July of the same (March) or the next (November) year.
            const std::int64_t to_july = (211 - doy + kDaysPerYear) % kDaysPerYear;
            watch_until = today + to_july;
            for (const LarderHouse& h : hs) watch.push_back(Watch{h.house, h.colour[kFood], year_class});
        }
    }
    world.set_observer(nullptr);
    // E-M13: the warnings of the game (kept historia_dias days: read them as they come is the tool's job).
    for (const auto& [id, tr] : houses) {
        if (bad) break;
        const double yrs = std::max(1.0, static_cast<double>(tr.last - tr.first + 1) / kDaysPerYear);
        t.changes += tr.changes;
        t.house_years += static_cast<double>(tr.last - tr.first + 1) / kDaysPerYear;
        t.worst_changes = std::max(t.worst_changes, static_cast<double>(tr.changes) / yrs);
    }
    t.larder_ns += timer.total_ns;
    return true;
}

bool pair(std::uint64_t seed, std::int64_t years, Totals& t) {
    FoundingSetup on = create_founding(seed, from_bce(300), kDataDir, options(true));
    FoundingSetup off = create_founding(seed, from_bce(300), kDataDir, options(false));
    if (!on || !off) return false;
    ++t.pairs;
    for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
        on.world->step_days(1);
        off.world->step_days(1);
        if (on.world->state_hash() != off.world->state_hash()) {
            ++t.pair_fails;
            return true;
        }
    }
    return true;
}


}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::int64_t years = 10;
    std::int64_t bad_seeds = 100;
    std::int64_t pairs = 5;
    std::string only;
    std::int64_t detail = -1;
    bool check = false;
    bool e1 = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto value = [&]() -> const char* { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--e1") e1 = true;
        else if (a == "--comprobar") check = true;
        else if (a == "--semillas") seeds = std::atoll(value());
        else if (a == "--anios") years = std::atoll(value());
        else if (a == "--malos") bad_seeds = std::atoll(value());
        else if (a == "--pares") pairs = std::atoll(value());
        else if (a == "--solo") only = value();
        else if (a == "--detalle") detail = std::atoll(value());
        else {
            std::fprintf(stderr,
                         "Uso: galsim_economy_criteria --e1 [--semillas N] [--anios Y] [--malos N] [--pares N] "
                         "[--solo corta|malos] [--detalle SEMILLA] [--comprobar]\n");
            return 2;
        }
    }
    if (!e1) {
        std::fprintf(stderr, "Solo hay criterios de E1: añade --e1.\n");
        return 2;
    }
    Totals t;
    if (detail >= 0) {
        std::printf("Detalle de la semilla %lld (%lld años):\n", static_cast<long long>(detail), static_cast<long long>(years));
        play(static_cast<std::uint64_t>(detail), years, false, true, t);
        return 0;
    }
    const auto t0 = std::chrono::steady_clock::now();
    if (only.empty() || only == "corta") {
        for (std::int64_t k = 0; k < seeds; ++k) {
            if (!play(static_cast<std::uint64_t>(k + 1), years, false, false, t)) return 1;
            if (k < pairs && !pair(static_cast<std::uint64_t>(k + 1), std::min<std::int64_t>(years, 3), t)) return 1;
        }
    }
    if (only.empty() || only == "malos") {
        for (std::int64_t k = 0; k < bad_seeds; ++k) {
            if (!play(static_cast<std::uint64_t>(1000 + k), 3, true, false, t)) return 1;
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    bool ok = true;
    const auto judge = [&](bool pass, const char* id, const std::string& text) {
        std::printf("%-6s %s  %s\n", id, pass ? "cumple   " : "NO CUMPLE", text.c_str());
        ok = ok && pass;
    };
    const auto f = [](const char* fmt, auto... v) {
        char buf[512];
        std::snprintf(buf, sizeof buf, fmt, v...);
        return std::string(buf);
    };
    std::printf("Economía E1 · la despensa a la vista: %lld semillas x %lld años, %lld de años malos x 3 (%.0f s)\n\n",
                static_cast<long long>(only == "malos" ? 0 : seeds), static_cast<long long>(years),
                static_cast<long long>(only == "corta" ? 0 : bad_seeds), secs);
    if (only != "malos") {
        judge(t.book_fails == 0 && t.arrow_fails == 0, "E-M1",
              f("la despensa cuadra con el libro: %lld fallos en %lld días; la flecha del castro, %lld fallos",
                static_cast<long long>(t.book_fails), static_cast<long long>(t.days), static_cast<long long>(t.arrow_fails)));
        judge(t.foreseen.n == 0 || t.foreseen.pct() >= 90.0, "E-M2",
              f("el rojo avisa a tiempo: %.1f %% de %lld hambres (≥ 90 %%)", t.foreseen.pct(), static_cast<long long>(t.foreseen.n)));
        Tally green_all;
        Tally red_all;
        for (std::size_t k = 0; k < 3; ++k) {
            green_all.yes += t.green_hungry[k].yes;
            green_all.n += t.green_hungry[k].n;
            red_all.yes += t.red_hungry[k].yes;
            red_all.n += t.red_hungry[k].n;
        }
        judge(green_all.pct() <= 5.0, "E-M2b",
              f("verdes el 1-III con hambre antes del 31-VII: %.1f %% de %lld (≤ 5 %%); normales %.1f %% de %lld, escasos %.1f %% de %lld, malos %.1f %% de %lld",
                green_all.pct(), static_cast<long long>(green_all.n), t.green_hungry[0].pct(), static_cast<long long>(t.green_hungry[0].n),
                t.green_hungry[1].pct(), static_cast<long long>(t.green_hungry[1].n), t.green_hungry[2].pct(),
                static_cast<long long>(t.green_hungry[2].n)));
        judge(red_all.n == 0 || red_all.pct() >= 25.0, "E-M2c",
              f("rojas el 1-III con hambre o ayuda antes del 31-VII: %.1f %% de %lld (≥ 25 %%); normales %.1f %%, escasos %.1f %%, malos %.1f %%",
                red_all.pct(), static_cast<long long>(red_all.n), t.red_hungry[0].pct(), t.red_hungry[1].pct(), t.red_hungry[2].pct()));
        const double mean = t.house_years > 0 ? static_cast<double>(t.changes) / t.house_years : 0.0;
        judge(mean <= 6.0 && t.worst_changes <= 12.0, "E-M10",
              f("cambios de color de la comida: %.1f al año de media (≤ 6), %.1f en la peor casa (≤ 12)", mean, t.worst_changes));
        judge(t.two_ok.pct() == 100.0 && t.one_ok.pct() == 100.0 && t.range_ok.pct() == 100.0 &&
                  (t.colour_ok.n == 0 || t.colour_ok.pct() >= 90.0),
              "E-M11",
              f("redondeo: dos cifras ≤ 5 %% en %.1f %%, una ≤ 50 %% en %.1f %%, horquilla con lo real %.1f %%; color sabido = exacto con confianza ≥ 60: %.1f %% de %lld",
                t.two_ok.pct(), t.one_ok.pct(), t.range_ok.pct(), t.colour_ok.pct(), static_cast<long long>(t.colour_ok.n)));
        judge(t.pair_fails == 0, "E-M12",
              f("con la despensa encendida y apagada, la misma huella cada día: %lld de %lld partidas distintas",
                static_cast<long long>(t.pair_fails), static_cast<long long>(t.pairs)));
        const double per_30 = t.house_days > 0 ? 30.0 * static_cast<double>(t.house_warnings) / static_cast<double>(t.house_days) : 0;
        const auto per_year = [&](std::size_t k) {
            return t.class_days[k] > 0 ? static_cast<double>(t.castro_warnings[k]) * kDaysPerYear / static_cast<double>(t.class_days[k]) : 0.0;
        };
        const double normal = per_year(0);
        judge(per_30 <= 1.0 && normal <= 8.0, "E-M13",
              f("avisos: %.2f por casa cada 30 días (≤ 1); por castro y año: normales %.1f (≤ 8), escasos %.1f, malos %.1f",
                per_30, normal, per_year(1), per_year(2)));
        std::printf("       (sin objetivo) avisos por tipo: comida %lld, simiente %lld, castro %lld\n",
                    static_cast<long long>(t.warning_kinds[kWarnFood]), static_cast<long long>(t.warning_kinds[kWarnSeed]),
                    static_cast<long long>(t.warning_kinds[kWarnCastro]));
    }
    if (only != "malos" && t.house_days > 0) {
        const auto share = [&](std::size_t k) { return 100.0 * static_cast<double>(t.colour_days[k]) / static_cast<double>(t.house_days); };
        std::printf("       (sin objetivo) días de casa por color de la comida: rojo %.0f %%, ámbar %.0f %%, verde %.0f %%\n", share(0), share(1), share(2));
        std::printf("       por mes (rojo/ámbar/verde, %%):");
        for (std::size_t m = 0; m < 12; ++m) {
            const auto& mc = t.month_colour[m];
            const double n = static_cast<double>(mc[0] + mc[1] + mc[2]);
            if (n > 0) std::printf(" %zu:%.0f/%.0f/%.0f", m + 1, 100.0 * static_cast<double>(mc[0]) / n, 100.0 * static_cast<double>(mc[1]) / n, 100.0 * static_cast<double>(mc[2]) / n);
        }
        std::printf("\n");
    }
    if (only != "corta") {
        judge((t.green_bad.n == 0 || t.green_bad.pct() <= 10.0) && (t.amber_bad.n == 0 || (t.amber_bad.pct() >= 30.0 && t.amber_bad.pct() <= 60.0)),
              "E-M3",
              f("tras una siega mala, hambre antes del 31-VII: verdes el 1-XI %.1f %% de %lld (≤ 10 %%), ámbar %.1f %% de %lld (30–60 %%), rojas %.1f %% de %lld",
                t.green_bad.pct(), static_cast<long long>(t.green_bad.n), t.amber_bad.pct(), static_cast<long long>(t.amber_bad.n),
                t.red_bad.pct(), static_cast<long long>(t.red_bad.n)));
    }
    const double ns = t.person_days > 0 ? static_cast<double>(t.larder_ns) / static_cast<double>(t.person_days) : 0.0;
    judge(ns <= 80.0, "E-M9", f("coste de la despensa: %.1f ns por persona-día (≤ 80; mídelo en release)", ns));
    if (check && !ok) return 1;
    return 0;
}
