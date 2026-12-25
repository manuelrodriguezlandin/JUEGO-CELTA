// galsim_life_criteria --ritmo: the rhythm of El común (calidad-0082.md §17.11,
// QA 4: P1530, P1531, P1536, P1538). The passive player of galsim_texto (only
// «seguir hasta aviso»), `seeds` games of `years` years:
//   CT-R1 every stop whose words carry an order «…» (P1531) passes the text's
//         checks when typed as it is (tried on a copy of the game); and no food
//         or seed stop without its order (P1530, test 1). Judged: 0 failures.
//   CT-R2 stops a year without the assemblies, by kind, years 1-2 and from the
//         3rd; AVISO if those of food and seed pass 4 a year from the 3rd year
//         (P1536); the stops of food in the founding year; the longest run of
//         days without a stop (with and without the assemblies). Not judged.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "text_game.hpp"

namespace galsim {

namespace {

enum Kind : std::size_t { kAssembly, kTheft, kCase, kBlows, kFood, kSeed, kDeath, kChest, kFire, kOther, kKinds };
constexpr const char* kKindName[kKinds] = {"asamblea", "robo", "caso del robo", "golpes (P1448)", "comida", "simiente", "muerte", "mal de pecho", "monte", "otra"};

Kind kind_of(std::string_view part) {
    const auto has = [&](std::string_view w) { return part.find(w) != std::string_view::npos; };
    if (has("mañana es la asamblea")) return kAssembly;
    if (has("se han llevado ganado") || has("DOS ROBOS")) return kTheft;
    if (has("del robo")) return kCase;
    if (has("herida") || has("venganza")) return kBlows;
    if (has("no le llega la comida") || has("no les llega la comida")) return kFood;
    if (has("no le llega la simiente")) return kSeed;
    if (has("ha muerto")) return kDeath;
    if (has("mal de pecho")) return kChest;
    if (has("fuego") || has("quema") || has("monte") || has("viento")) return kFire;
    return kOther;
}

// The orders written «…» in a stop's words (P1531).
std::vector<std::string> orders_in(std::string_view text) {
    std::vector<std::string> out;
    const std::string_view open = "«";
    const std::string_view close = "»";
    std::size_t at = 0;
    while ((at = text.find(open, at)) != std::string_view::npos) {
        const std::size_t from = at + open.size();
        const std::size_t to = text.find(close, from);
        if (to == std::string_view::npos) break;
        out.emplace_back(text.substr(from, to - from));
        at = to + close.size();
    }
    return out;
}

bool accepted(std::string_view reply) {
    return reply.find("Mañana se lo pides") != std::string_view::npos || reply.find("Mañana se abre") != std::string_view::npos ||
           reply.find("Hecho") != std::string_view::npos;
}

}  // namespace

int rhythm_criteria(int seeds, int years, const std::string& data_dir, bool check) {
    std::array<std::int64_t, kKinds> early{};  // years 1-2
    std::array<std::int64_t, kKinds> late{};   // from the 3rd
    std::int64_t founding_food = 0;
    std::int64_t founding_seed = 0;
    std::int64_t with_order = 0;
    std::int64_t orders_tried = 0;
    std::int64_t orders_failed = 0;
    std::int64_t food_without_order = 0;
    std::int64_t longest_all = 0;
    std::int64_t longest_quiet = 0;
    std::int64_t late_years = 0;
    std::int64_t early_years = 0;
    std::string first_failure;
    for (int seed = 1; seed <= seeds; ++seed) {
        text::GameOptions o;
        o.seed = static_cast<std::uint64_t>(seed);
        o.data_dir = data_dir;
        o.founding.neighbours = true;  // as galsim_texto (GameOptions has the rest on)
        std::string error;
        std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        if (game == nullptr) {
            std::fprintf(stderr, "%s\n", error.c_str());
            return 1;
        }
        std::ostringstream out;
        game->intro(out);
        const std::int64_t start = game->world().days_elapsed();
        const std::int64_t end = start + static_cast<std::int64_t>(years) * kDaysPerYear;
        std::int64_t last_any = start;
        std::int64_t last_quiet = start;
        early_years += std::min(years, 2);
        late_years += std::max(0, years - 2);
        while (game->world().days_elapsed() < end) {
            out.str({});
            if (!game->execute("seguir hasta aviso", out)) break;
            const std::string text = out.str();
            const std::int64_t today = game->world().days_elapsed();
            const std::size_t cut = text.find("(Se corta el tiempo tras ");
            if (cut == std::string::npos) continue;
            const std::size_t colon = text.find(": ", cut);
            const std::size_t close = text.find(".)\n", cut);
            if (colon == std::string::npos || close == std::string::npos) continue;
            const std::string words = text.substr(colon + 2, close - colon - 2);
            longest_all = std::max(longest_all, today - last_any);
            last_any = today;
            // The parts of a stop are joined with «; » outside the «…».
            std::vector<std::string> parts;
            std::string part;
            int depth = 0;
            for (std::size_t i = 0; i < words.size(); ++i) {
                if (words.compare(i, 2, "«") == 0) ++depth;
                if (words.compare(i, 2, "»") == 0) --depth;
                if (depth == 0 && words.compare(i, 2, "; ") == 0) {
                    parts.push_back(part);
                    part.clear();
                    ++i;
                    continue;
                }
                part += words[i];
            }
            parts.push_back(part);
            bool quiet_break = false;
            const bool late_year = today - start >= 2 * kDaysPerYear;
            for (const std::string& p : parts) {
                const Kind k = kind_of(p);
                (late_year ? late : early)[k] += 1;
                quiet_break = quiet_break || k != kAssembly;
                if (today - start < kDaysPerYear) {
                    founding_food += k == kFood ? 1 : 0;
                    founding_seed += k == kSeed ? 1 : 0;
                }
                const std::vector<std::string> orders = orders_in(p);
                if ((k == kFood || k == kSeed) && orders.empty()) {
                    ++food_without_order;
                    if (first_failure.empty()) first_failure = "semilla " + std::to_string(seed) + ", día " + std::to_string(today) + ": " + p;
                }
                if (orders.empty()) continue;
                ++with_order;
                // CT-R1: each order on a copy of the game, as the player would type it.
                const std::vector<std::byte> saved = game->save();
                for (const std::string& order : orders) {
                    std::string load_error;
                    text::GameOptions lo;
                    lo.data_dir = data_dir;
                    std::unique_ptr<text::TextGame> copy = text::TextGame::load(lo, saved, load_error);
                    if (copy == nullptr) {
                        std::fprintf(stderr, "%s\n", load_error.c_str());
                        return 1;
                    }
                    std::ostringstream reply;
                    copy->execute(order, reply);
                    ++orders_tried;
                    if (!accepted(reply.str())) {
                        ++orders_failed;
                        if (first_failure.empty()) {
                            first_failure = "semilla " + std::to_string(seed) + ", día " + std::to_string(today) + ": «" + order + "» → " + reply.str();
                        }
                    }
                }
            }
            if (quiet_break) {
                longest_quiet = std::max(longest_quiet, today - last_quiet);
                last_quiet = today;
            }
        }
    }
    const auto per_year = [](std::int64_t n, std::int64_t y) { return y > 0 ? static_cast<double>(n) / static_cast<double>(y) : 0.0; };
    std::printf("CT-R2 (calidad-0082 §17.11) paradas al año sin las asambleas, %d partidas de %d años, jugador pasivo («seguir hasta aviso»):\n", seeds, years);
    std::int64_t early_sum = 0;
    std::int64_t late_sum = 0;
    for (std::size_t k = 0; k < kKinds; ++k) {
        if (k != kAssembly) {
            early_sum += early[k];
            late_sum += late[k];
        }
        std::printf("    %-14s años 1-2 %5.2f · desde el 3.º %5.2f\n", kKindName[k], per_year(early[k], early_years), per_year(late[k], late_years));
    }
    std::printf("    total sin asambleas: años 1-2 %.2f · desde el 3.º %.2f al año\n", per_year(early_sum, early_years), per_year(late_sum, late_years));
    std::printf("    en el año de la fundación: %lld paradas por comida y %lld por simiente (%.2f y %.2f por partida)\n",
                static_cast<long long>(founding_food), static_cast<long long>(founding_seed), per_year(founding_food, seeds),
                per_year(founding_seed, seeds));
    std::printf("    días seguidos sin ninguna parada: como mucho %lld (sin contar las asambleas, %lld)\n", static_cast<long long>(longest_all),
                static_cast<long long>(longest_quiet));
    const double food_late = per_year(late[kFood] + late[kSeed], late_years);
    if (late_years > 0 && food_late > 4.0) std::printf("    AVISO: comida y simiente desde el 3.er año, %.2f al año (> 4, P1536)\n", food_late);
    const bool r1 = orders_failed == 0 && food_without_order == 0;
    std::printf("CT-R1 paradas con orden al lado %lld; órdenes probadas %lld, rechazadas %lld; de comida o simiente sin orden %lld (0) %s\n",
                static_cast<long long>(with_order), static_cast<long long>(orders_tried), static_cast<long long>(orders_failed),
                static_cast<long long>(food_without_order), r1 ? "CUMPLE" : "NO CUMPLE");
    if (!first_failure.empty()) std::printf("    la primera: %s\n", first_failure.c_str());
    return check && !r1 ? 1 : 0;
}

}  // namespace galsim
