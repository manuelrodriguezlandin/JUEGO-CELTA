// The story of a theft in the news after Uxía's QA 6 (ADR 0063 §21.37-§21.39,
// P1620-P1624): RH1-RH3 on every report of a long game of El común with the
// neighbours (the cause before the wound, no cure inside a story, no step told
// twice), RH5 (P1641: a death of a wound never between two wounds of its
// day), and RH4, «parte» repeats the last report and never empties
// «novedades».
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "text_game.hpp"

using namespace galsim;

namespace {

text::GameOptions story_options(std::uint64_t seed) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.neighbours = true;  // as galsim_texto plays it
    o.founding.neighbour_weddings = false;  // the histories of before the weddings (ADR 0094)
    return o;
}

bool has(std::string_view text, std::string_view what) { return text.find(what) != std::string_view::npos; }

// A wound or its cure, as the parte tells them (conflicts_text.cpp, war_event_line).
bool wound_line(std::string_view s) {
    return has(s, "volvió con un golpe") || has(s, "trae un corte") || has(s, "herida honda") || has(s, "quedó malherido") ||
           has(s, "salió de la pelea con");
}
bool cure_line(std::string_view s) { return has(s, "ya está bien de la herida") || has(s, "se curó, pero"); }
bool death_line(std::string_view s) {
    return has(s, "murió de la herida") || has(s, "murió de camino") || has(s, "murió de una herida");
}
bool blows_claim(std::string_view s) { return has(s, " reclaman a ") && has(s, "por los golpes"); }

// What a wound can hang under: a chase, a raid, a fight, or another wound of it.
bool cause_line(std::string_view s) {
    return wound_line(s) || has(s, "salió tras ellos") || has(s, "salieron") || has(s, "fueron a por") || has(s, "Fueron a por") ||
           has(s, "acabó en pelea") || has(s, "acabó a golpes") || has(s, "cercado") || has(s, "Alcanzaron") || has(s, "hubo golpes");
}

std::vector<std::string> steps_of(const std::string& text) {
    std::vector<std::string> steps;
    std::size_t at = 0;
    while (true) {
        const std::size_t next = text.find("\n    ", at);
        steps.push_back(text.substr(at, next == std::string::npos ? std::string::npos : next - at));
        if (next == std::string::npos) break;
        at = next + 5;
    }
    return steps;
}

// The step without its date («3 de mayo de 299 a. C.: »).
std::string without_date(const std::string& s) {
    const std::size_t at = s.find(" a. C.: ");
    return at != std::string::npos && at < 40 ? s.substr(at + 8) : s;
}

struct StoryCount {
    int entries = 0;     // entries of a theft's story (two steps or more, or with a heading)
    int wounds = 0;      // wound steps inside them
    int headings = 0;    // P1621
    int failures = 0;
    int deaths = 0;          // P1641: death steps inside them
    int deaths_between = 0;  // RH5: a death between two wounds of its day
};

void check_report(const text::TextGame& game, StoryCount& count) {
    for (const text::TextGame::NewsLine& n : game.last_report().news) {
        if (n.story == 0) {
            // RH1: a cure is never a theft's step; alone, it is a health line.
            continue;
        }
        std::vector<std::string> steps = steps_of(n.text);
        const bool heading = steps.front().starts_with("Lo de") && steps.front().ends_with(":");
        if (heading) {
            ++count.headings;
            steps.erase(steps.begin());
        }
        if (steps.empty()) continue;
        ++count.entries;
        INFO("entry: " << n.text);
        // RH1: never a wound, a cure or the claim «por los golpes» first; but the part of the
        // children, apart with its own heading above kStoryLines (ADR 0063 §21.37, P1620: «Lo de los
        // golpes con …, por la vaca de …:»), starts by that claim, its first step.
        const bool children = heading && n.child;
        const bool bad_first = wound_line(steps.front()) || cure_line(steps.front()) || (!children && blows_claim(steps.front()));
        CHECK_FALSE(bad_first);
        count.failures += bad_first ? 1 : 0;
        // RH5 (P1641): a death of a wound never between two wounds of the same day.
        // A step without its date is of the day of the step before.
        std::vector<int> day(steps.size(), 0);
        for (std::size_t i = 1; i < steps.size(); ++i) day[i] = day[i - 1] + (without_date(steps[i]) != steps[i] ? 1 : 0);
        for (std::size_t i = 0; i < steps.size(); ++i) {
            if (!death_line(steps[i])) continue;
            ++count.deaths;
            bool before = false;
            bool after = false;
            for (std::size_t j = 0; j < steps.size(); ++j) {
                if (day[j] != day[i] || !wound_line(steps[j])) continue;
                (j < i ? before : after) = true;
            }
            CHECK_FALSE((before && after));
            count.deaths_between += before && after ? 1 : 0;
        }
        for (std::size_t i = 0; i < steps.size(); ++i) {
            // RH3: no cure inside a story, and no step told twice.
            CHECK_FALSE(cure_line(steps[i]));
            for (std::size_t j = 0; j < i; ++j) CHECK(without_date(steps[j]) != without_date(steps[i]));
            if (!wound_line(steps[i])) continue;
            ++count.wounds;
            // RH2: a wound right under its cause (or under another wound of it).
            const bool under = i > 0 && cause_line(steps[i - 1]);
            CHECK(under);
            count.failures += under ? 0 : 1;
        }
    }
}

}  // namespace

TEST_CASE("RH1-RH3, RH5: the story of a theft goes cause before effect, without cures or a voice twice, the death under the wounds (P1620, P1622, P1641)") {
    // Seed 5: the houses that go alone for their cows (February 293 BC) and their
    // wounds; seed 41: the rumour said three times (spring 300 BC); seed 19: one of
    // theirs dies of the fight of the claim (28 January 290 BC, RH5) and seed 7, of the
    // houses that went for their cow (18 September 292 BC). Since the data of P1632-P1637 those
    // deaths no longer happen: seed 4 (63 «seguir», robo_hijos_ida.txt) has one of theirs dead of
    // the fight of the claim for the blows (1 March 288 BC), in the part of the children.
    // Since P1830 (the castro in the croa the evening of each assembly) seed 4 has none: seed 24
    // (26 «seguir») has one, found by playing the seeds from 11.
    struct Run {
        std::uint64_t seed;
        int follows;
    };
    StoryCount count;
    for (const Run run : {Run{5, 41}, Run{41, 3}, Run{19, 55}, Run{7, 55}, Run{24, 26}}) {
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(story_options(run.seed), error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::ostringstream out;
        REQUIRE(game->execute("meta 1", out));
        REQUIRE(game->execute("zona sugerir", out));
        for (int i = 0; i < run.follows; ++i) {
            REQUIRE(game->execute("seguir", out));
            check_report(*game, count);
        }
    }
    MESSAGE("RH: " << count.entries << " stories, " << count.wounds << " wounds in them, " << count.headings
                   << " with a heading, " << count.failures << " out of order; RH5: " << count.deaths << " deaths in them, "
                   << count.deaths_between << " between two wounds of their day");
    CHECK(count.failures == 0);
    CHECK(count.deaths_between == 0);
    CHECK(count.deaths > 0);  // RH5 saw deaths
    CHECK(count.wounds > 0);    // the check saw wounds (else it proves nothing)
    CHECK(count.headings > 0);  // and stories from an older parte
}

TEST_CASE("RH4: «parte» repeats the last report byte for byte and never empties «novedades» (P1624)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(story_options(23), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream intro;
    REQUIRE(game->execute("seguir", intro));
    const std::string last = game->last_report().text;
    const std::uint64_t reports = game->reports();
    std::ostringstream news_before;
    REQUIRE(game->execute("novedades", news_before));
    std::ostringstream first;
    std::ostringstream second;
    REQUIRE(game->execute("parte", first));
    REQUIRE(game->execute("parte", second));
    CHECK(first.str() == last);
    CHECK(second.str() == last);
    CHECK(game->reports() == reports);
    std::ostringstream news_after;
    REQUIRE(game->execute("novedades", news_after));
    CHECK(news_after.str() == news_before.str());
    CHECK_FALSE(has(news_after.str(), "no trajo novedades"));
}
