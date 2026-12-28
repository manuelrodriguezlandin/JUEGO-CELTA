// galsim_card_criteria: the caps of the decision cards (decision 0098, interfaz-decidir.md §5,
// ADR 0099). Plays N games of El común as galsim_texto (neighbours on, the card view) for D
// days, without deciding anything (the defaults), and every day reads the queue of cards:
//
//   TJ1  visible words of a card ≤ 60 (0098), p90 ≤ 55 (P1818)
//   TJ1b title ≤ 5 words
//   TJ2  2–4 options
//   TJ3  every option with verb and consequence; exactly one «lo que harán»; «si no decides» always
//   TJ4  every button that can, pressed in a copy of the game, does what it says (its order passes
//        and the card leaves the queue, or it opens others); a grey one says why and does nothing
//   TJ7  words on screen when the game starts (before anything is typed) ≤ 150; the same with
//        --sin-tarjetas, the before
//   TJ8  cards that stop the time, by season (p90 ≤ 6)
//   TJ9  the card never says more than its «¿Por qué?» (Iria's condition in 0098): every name and
//        every figure of its situation, consequences and «si no decides» are in the long text
//
// A card «saber» (T4.1f) has one button and no «si no decides»; «Si los alcanzáis» (T4.2) has no
// «lo que harán» (P1814), counted apart. Every 30 days (day 10, 40…) the game asks an errand through
// its card (T5.1: «encargo explorar monte 2», then its second button), so that the «no» (T5.2) comes;
// and on day 0 «zona sugerir» marks the help's fields, so that the «no» to a field (T5.3) comes.
//
//   galsim_card_criteria [--semillas N] [--dias D] [--volcado] [--comprobar]
// --volcado writes each distinct card once (its words and title, then the card as galsim_texto shows it).
// Output in Spanish (the director reads it). Exit 1 with --comprobar if a criterion fails.

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "text_game.hpp"

namespace {

using galsim::text::GameOptions;
using galsim::text::TextGame;

GameOptions game_options(std::uint64_t seed, bool cards) {
    GameOptions o;
    o.seed = seed;
    o.founding.neighbours = true;  // as galsim_texto
    o.cards = cards;
    o.data_dir = GALSIM_DATA_DIR;
    o.record_path.clear();
    return o;
}

std::size_t intro_words(std::uint64_t seed, bool cards) {
    std::string error;
    std::unique_ptr<TextGame> game = TextGame::create(game_options(seed, cards), error);
    if (!game) return 0;
    std::ostringstream out;
    game->intro(out);
    return TextGame::count_words(out.str());
}

// The tokens of a text, for TJ9.
std::vector<std::string> tokens(std::string_view text) {
    std::vector<std::string> out;
    std::string word;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        const auto c = i < text.size() ? static_cast<unsigned char>(text[i]) : ' ';
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 0x80;
        if (letter) {
            word += static_cast<char>(c);
        } else {
            if (!word.empty()) out.push_back(word);
            word.clear();
            if (c == '.' || c == ';' || c == ':' || c == '?' || c == '!' || c == '(' || c == '[') out.emplace_back(".");
        }
    }
    return out;
}

bool is_upper_start(const std::string& w) {
    if (w.empty()) return false;
    const auto c = static_cast<unsigned char>(w[0]);
    if (c >= 'A' && c <= 'Z') return true;
    return c == 0xC3 && w.size() > 1 && static_cast<unsigned char>(w[1]) >= 0x80 && static_cast<unsigned char>(w[1]) <= 0x9E;
}

// «dos» … «doce» as their figure (not «una»: also an article).
std::string figure_of(const std::string& w) {
    static const char* const kWords[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", "once", "doce"};
    if (!w.empty() && std::all_of(w.begin(), w.end(), [](char c) { return c >= '0' && c <= '9'; })) return w;
    for (int n = 2; n <= 12; ++n) {
        if (w == kWords[n]) return std::to_string(n);
    }
    return {};
}

// What the card says that its long text does not: names and figures (TJ9).
std::vector<std::string> said_more(const TextGame::Card& card) {
    std::vector<std::string> extra;
    const std::vector<std::string> why = tokens(card.why);
    std::set<std::string> why_words(why.begin(), why.end());
    std::set<std::string> why_figures;
    for (const std::string& w : why) {
        if (const std::string f = figure_of(w); !f.empty()) why_figures.insert(f);
    }
    std::vector<std::string> fields = {card.title, card.situation, card.if_not};
    for (const TextGame::CardOption& o : card.options) fields.push_back(o.then);
    for (const std::string& field : fields) {
        const std::vector<std::string> t = tokens(field);
        for (std::size_t i = 0; i < t.size(); ++i) {
            const bool first = i == 0 || t[i - 1] == ".";
            if (!first && is_upper_start(t[i]) && why_words.count(t[i]) == 0) extra.push_back("nombre «" + t[i] + "»");
            if (const std::string f = figure_of(t[i]); !f.empty() && why_figures.count(f) == 0) extra.push_back("cifra «" + t[i] + "»");
        }
    }
    return extra;
}

struct Path {
    std::vector<std::pair<std::uint64_t, std::size_t>> steps;
};

struct Tally {
    std::vector<std::size_t> words;  // TJ1, one per distinct card
    std::size_t cards = 0;
    std::size_t over_60 = 0, long_title = 0, bad_options = 0, bad_default = 0, no_if_not = 0, no_verb = 0;
    std::size_t pressed = 0, failed = 0, grey = 0, grey_failed = 0;
    std::size_t said_more = 0;
    std::size_t no_default_cards = 0;  // P1814
    std::size_t theft_over_60 = 0, theft_worst = 0;  // P1818: a warning
    std::vector<std::size_t> capped;  // the words without those
    std::map<std::uint8_t, std::size_t> by_source;
    std::vector<std::string> examples;
    std::map<std::pair<std::uint64_t, int>, std::size_t> stops_season;  // (seed, year*4+season) -> stopping cards
    bool dump = false;
    std::set<std::string> dumped;
};

void note(Tally& t, std::string text) {
    if (t.examples.size() < 12) t.examples.push_back(std::move(text));
}

std::unique_ptr<TextGame> copy_of(const std::vector<std::byte>& bytes, std::uint64_t seed, const Path& path) {
    std::string error;
    std::unique_ptr<TextGame> copy = TextGame::load(game_options(seed, true), bytes, error);
    if (!copy) return nullptr;
    std::ostringstream sink;
    for (const auto& [key, option] : path.steps) {
        if (!copy->choose_card(key, option, sink)) return nullptr;
    }
    return copy;
}

std::string where_of(std::uint64_t seed, const TextGame& g, const TextGame::Card& c) {
    return "semilla " + std::to_string(seed) + ", " + galsim::format_date_es(g.world().date()) + ", «" + c.title + "»";
}

// Checks every card of the queue of `game` (reached by `path` from `bytes`), and the cards its
// opening buttons open; each card once a day (`seen`).
void check_queue(const TextGame& game, const std::vector<std::byte>& bytes, std::uint64_t seed, const Path& path, Tally& t,
                 std::set<std::uint64_t>& seen, bool first_of_kind_only, std::set<std::pair<std::uint8_t, std::uint32_t>>& kinds) {
    for (const TextGame::Card& c : game.cards()) {
        if (!seen.insert(c.key).second) continue;
        const bool fresh = kinds.insert({c.source, c.subject}).second;
        if (first_of_kind_only && !fresh) continue;
        ++t.cards;
        ++t.by_source[c.source];
        const std::size_t words = game.card_words(c);
        t.words.push_back(words);
        if (t.dump) std::cout << "#W " << words << " " << static_cast<int>(c.source) << " " << c.title << "\n";
        if (t.dump && t.dumped.insert(c.title + "|" + c.situation + "|" + std::to_string(words)).second) {
            std::cout << "## " << words << " · " << c.title << "\n" << c.situation << "\n";
            for (const TextGame::CardChip& chip : c.chips) std::cout << "  [" << chip.text << "]";
            std::cout << "\n";
            for (const TextGame::CardOption& o : c.options) {
                std::cout << "  - " << o.verb << ": " << o.then << (o.is_default ? " (·)" : "") << (o.possible ? "" : " (gris: " + o.why_not + ")") << "\n";
            }
            std::cout << "  Si no decides: " << c.if_not << "\n";
        }
        if (words > 60 && c.source == galsim::text::card_source::kTheft) {
            // P1818: the theft with its longest holes (two neighbours on the trail) is a warning until measured.
            ++t.theft_over_60;
            t.theft_worst = std::max(t.theft_worst, words);
            note(t, "AVISO TJ1 " + std::to_string(words) + " palabras (robo, P1818): " + where_of(seed, game, c));
        } else if (words > 60) {
            ++t.over_60;
            note(t, "TJ1 " + std::to_string(words) + " palabras: " + where_of(seed, game, c));
        }
        if (c.source != galsim::text::card_source::kTheft || words <= 60) t.capped.push_back(words);
        if (TextGame::count_words(c.title) > 5) {
            ++t.long_title;
            note(t, "TJ1b título largo: " + where_of(seed, game, c));
        }
        const bool know = c.type == galsim::text::card_type::kKnow;
        if (c.options.size() < (know ? 1U : 2U) || c.options.size() > 4) {
            ++t.bad_options;
            note(t, "TJ2 " + std::to_string(c.options.size()) + " opciones: " + where_of(seed, game, c));
        }
        const auto defaults = std::count_if(c.options.begin(), c.options.end(), [](const TextGame::CardOption& o) { return o.is_default; });
        if (c.no_default && c.source == galsim::text::card_source::kTheftMet && defaults == 0) {
            ++t.no_default_cards;
        } else if (defaults != 1) {
            ++t.bad_default;
            note(t, "TJ3 «lo que harán» " + std::to_string(defaults) + " veces: " + where_of(seed, game, c));
        }
        if (c.if_not.empty() && !know) ++t.no_if_not;
        for (const TextGame::CardOption& o : c.options) {
            if (o.verb.empty() || o.then.empty()) ++t.no_verb;
        }
        if (const std::vector<std::string> extra = said_more(c); !extra.empty()) {
            ++t.said_more;
            note(t, "TJ9 " + extra.front() + " no está en su «¿Por qué?»: " + where_of(seed, game, c));
        }
        // TJ4: each button in a copy.
        for (std::size_t k = 0; k < c.options.size(); ++k) {
            const TextGame::CardOption& o = c.options[k];
            std::unique_ptr<TextGame> copy = copy_of(bytes, seed, path);
            if (!copy) {
                ++t.failed;
                note(t, "TJ4 no se pudo rehacer la copia: " + where_of(seed, game, c));
                continue;
            }
            const std::size_t orders = copy->recorded().size();
            std::ostringstream answer;
            const bool ok = copy->choose_card(c.key, k + 1, answer);
            if (!o.possible) {
                ++t.grey;
                if (ok || o.why_not.empty() || copy->recorded().size() != orders) {
                    ++t.grey_failed;
                    note(t, "TJ4 un botón gris hizo algo o no dice por qué: " + where_of(seed, game, c));
                }
                continue;
            }
            ++t.pressed;
            const std::vector<TextGame::Card> after = copy->cards();
            const bool gone = std::none_of(after.begin(), after.end(), [&](const TextGame::Card& x) { return x.key == c.key; });
            const bool orders_ok = o.command.empty() ? copy->recorded().size() == orders : copy->recorded().size() > orders;
            if (!ok || !gone || !orders_ok) {
                ++t.failed;
                std::string said = answer.str();
                said = said.substr(0, said.find('\n'));
                note(t, "TJ4 «" + o.verb + "» no hizo lo que dice (" + said + "): " + where_of(seed, game, c));
                continue;
            }
            if (o.opens) {
                Path deeper = path;
                deeper.steps.emplace_back(c.key, k + 1);
                check_queue(*copy, bytes, seed, deeper, t, seen, false, kinds);
            }
        }
    }
}

std::size_t percentile(std::vector<std::size_t> v, int pct) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[(v.size() - 1) * static_cast<std::size_t>(pct) / 100];
}

}  // namespace

int main(int argc, char** argv) {
    std::uint64_t seeds = 20;
    std::int64_t days = galsim::kDaysPerYear;
    bool judge = false;
    bool dump = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--volcado") == 0) {
            dump = true;
            continue;
        }
        if (std::strcmp(argv[i], "--comprobar") == 0) {
            judge = true;
        } else if (std::strcmp(argv[i], "--semillas") == 0 && i + 1 < argc) {
            seeds = std::strtoull(argv[++i], nullptr, 10);
        } else if (std::strcmp(argv[i], "--dias") == 0 && i + 1 < argc) {
            days = std::strtoll(argv[++i], nullptr, 10);
        } else {
            std::cerr << "Uso: galsim_card_criteria [--semillas N] [--dias D] [--volcado] [--comprobar]\n";
            return 2;
        }
    }
    Tally t;
    t.dump = dump;
    std::size_t intro_max = 0;
    std::size_t intro_before_min = 1u << 30;
    std::size_t intro_42 = 0;
    std::size_t before_42 = 0;
    for (std::uint64_t s = 0; s < seeds; ++s) {
        const std::uint64_t seed = 42 + s;
        const std::size_t now = intro_words(seed, true);
        const std::size_t before = intro_words(seed, false);
        intro_max = std::max(intro_max, now);
        intro_before_min = std::min(intro_before_min, before);
        if (seed == 42) {
            intro_42 = now;
            before_42 = before;
        }
        std::string error;
        std::unique_ptr<TextGame> game = TextGame::create(game_options(seed, true), error);
        if (!game) {
            std::cerr << "No se puede preparar la fundación: " << error << "\n";
            return 1;
        }
        std::ostringstream sink;
        game->intro(sink);
        game->execute("zona sugerir", sink);  // the help's fields: the «no» to a field (T5.3) comes the day after
        std::set<std::pair<std::uint8_t, std::uint32_t>> kinds;
        int last_season = -1;
        for (std::int64_t d = 0; d <= days; ++d) {
            // A new season clears the kinds: each card is checked fully the first day it comes in a season.
            const galsim::Date date = game->world().date();
            const int season = date.year * 4 + static_cast<int>(galsim::season_of(date.day_of_year));
            if (season != last_season) {
                kinds.clear();
                last_season = season;
            }
            if (d % 30 == 10) {
                std::ostringstream out;
                game->execute("encargo explorar monte 2", out);  // opens T5.1 (checked below, with its buttons)
            }
            for (const TextGame::Card& c : game->cards()) {
                if (c.stops) ++t.stops_season[{seed, season}];
            }
            std::set<std::uint64_t> seen;
            const std::vector<TextGame::Card> queue = game->cards();
            if (!queue.empty()) {
                const std::vector<std::byte> bytes = game->save();
                check_queue(*game, bytes, seed, Path{}, t, seen, true, kinds);
            }
            if (d % 30 == 10) {
                // T5.1, then T5.2 the day after: an errand asked through its card (second button).
                std::ostringstream out;
                const std::vector<TextGame::Card> queue_now = game->cards();
                const auto ask = std::find_if(queue_now.begin(), queue_now.end(),
                                              [](const TextGame::Card& c) { return c.source == galsim::text::card_source::kErrandAsk; });
                std::size_t pick = 0;
                for (std::size_t k = 0; ask != queue_now.end() && k < ask->options.size() && k < 2; ++k) {
                    if (!ask->options[k].command.empty()) pick = k + 1;
                }
                if (pick > 0) game->choose_card(ask->key, pick, out);
            }
            if (d < days) {
                std::ostringstream out;
                game->execute("dia", out);
            }
        }
    }
    std::vector<std::size_t> per_season;
    for (const auto& [k, n] : t.stops_season) per_season.push_back(n);
    const std::size_t p90 = percentile(t.words, 90);
    const std::size_t worst = t.capped.empty() ? 0 : *std::max_element(t.capped.begin(), t.capped.end());
    const std::size_t stops_p90 = percentile(per_season, 90);

    bool all = true;
    const auto verdict = [&](bool ok) {
        all = all && ok;
        return ok ? "cumple" : "NO CUMPLE";
    };
    std::cout << "galsim_card_criteria: " << seeds << " partidas de El común × " << days << " días, sin decidir nada; "
              << t.cards << " tarjetas distintas (la primera vez de cada una por estación, y las que abren sus botones)\n";
    // 0098 and P1818: at most 60 (hard) and p90 ≤ 55 in the real dump (P1802 said 50).
    std::cout << "  TJ1  palabras visibles por tarjeta: p90 " << p90 << ", la peor " << worst << " (≤ 60, p90 ≤ 55, P1818): "
              << verdict(worst <= 60 && p90 <= 55) << "\n";
    if (t.theft_over_60 > 0) {
        std::cout << "  AVISO TJ1 robos de más de 60 palabras (con los huecos más largos, P1818): " << t.theft_over_60 << ", el peor "
                  << t.theft_worst << " (fuera de la peor de arriba; p90 sobre todas)\n";
    }
    std::cout << "  TJ1b títulos de más de 5 palabras: " << t.long_title << " (0): " << verdict(t.long_title == 0) << "\n";
    std::cout << "  TJ2  tarjetas sin 2–4 opciones: " << t.bad_options << " (0): " << verdict(t.bad_options == 0) << "\n";
    std::cout << "  Tarjetas por fuente:";
    for (const auto& [source, n] : t.by_source) std::cout << " " << static_cast<int>(source) << ":" << n;
    std::cout << "\n";
    std::cout << "  TJ3  «Si los alcanzáis» sin «lo que harán» (P1814, aparte): " << t.no_default_cards << "\n";
    std::cout << "  TJ3  sin «lo que harán» o con dos: " << t.bad_default << "; sin «si no decides»: " << t.no_if_not
              << "; opciones sin verbo o consecuencia: " << t.no_verb << " (0): "
              << verdict(t.bad_default == 0 && t.no_if_not == 0 && t.no_verb == 0) << "\n";
    std::cout << "  TJ4  botones pulsados en una copia: " << t.pressed << ", fallan " << t.failed << "; grises: " << t.grey
              << ", hacen algo o no dicen por qué " << t.grey_failed << " (0): " << verdict(t.failed == 0 && t.grey_failed == 0) << "\n";
    std::cout << "  TJ7  palabras al empezar: semilla 42, " << intro_42 << " (antes, con --sin-tarjetas, " << before_42
              << "); la peor de " << seeds << " semillas, " << intro_max << " (≤ 150; antes, la que menos, " << intro_before_min
              << "): " << verdict(intro_max <= 150) << "\n";
    std::cout << "  TJ8  tarjetas que paran el tiempo por estación: p90 " << stops_p90 << " (≤ 6): " << verdict(stops_p90 <= 6) << "\n";
    std::cout << "  TJ9  tarjetas que dicen más que su «¿Por qué?» (un nombre o una cifra que el texto largo no trae): " << t.said_more
              << " (0): " << verdict(t.said_more == 0) << "\n";
    for (const std::string& e : t.examples) std::cout << "    " << e << "\n";
    if (judge && !all) return 1;
    return 0;
}
