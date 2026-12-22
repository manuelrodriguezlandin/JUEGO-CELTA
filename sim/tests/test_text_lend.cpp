// E2d, Una vida in the text (economia.md §16.6, P1268; §20 of the bank): a dispute over what was
// lent is told with its own words, never with those of the turns.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/conflicts.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/talk.hpp"
#include "text_game.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

TEST_CASE("P1268: a dispute over what was lent is told with the words of §20 of the bank") {
    text::GameOptions o;
    o.seed = 7;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.neighbours = true;
    o.founding.mode = play_mode::kLife;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("elegir 1", out));
    World& world = game->world_for_test();
    ConflictSystem* cs = game->conflicts_for_test();
    REQUIRE(cs != nullptr);
    REQUIRE(cs->enabled());
    const std::vector<HouseFood> houses = game->food()->houses(world, cs->settlement());
    REQUIRE(houses.size() >= 2);
    const std::uint32_t id = cs->open_test_house_conflict(world, conflict_code::kCauseWork, houses[0].house, houses[1].house, 1, false,
                                                          kNobody, kNobody, conflict_value::kSiteDebt);
    REQUIRE(id != 0);
    const LifeSystem* life = game->life_for_test();
    REQUIRE(life != nullptr);
    REQUIRE(life->data().talk);
    const TalkData& talk = *life->data().talk;
    const TalkRhythm& r = talk.rhythm;
    REQUIRE(r.debt_open.size() == 3);
    std::size_t open = talk.templates.size();
    for (std::size_t t = 0; t < talk.templates.size(); ++t) {
        if (talk.templates[t].id == "pleito_abierto") open = t;
    }
    REQUIRE(open < talk.templates.size());
    LifeSystem::TalkLine line;
    line.who = houses[0].house;
    line.topic = talk_topic::kDispute;
    line.tmpl = static_cast<std::uint8_t>(open);
    line.fact.source = talk_source::kDisputeOpen;
    line.fact.house = houses[0].house;
    line.fact.other = houses[1].house;
    line.fact.value = static_cast<std::int64_t>(id | (std::uint64_t{conflict_code::kCauseWork} << 32));
    line.fact.day = world.days_elapsed();
    std::size_t debt_words = 0;
    for (std::size_t k = 0; k < 4; ++k) {  // the generic 10a-1 to 10a-4, drawn with the three of the debt
        line.text = static_cast<std::uint8_t>(k);
        const std::string said = game->talk_fill_for_test(line, talk.templates[open].texts[k].text);
        MESSAGE(said);
        CHECK(said.find("turnos") == std::string::npos);
        CHECK(said.find("días de trabajo") == std::string::npos);
        CHECK(said.find('{') == std::string::npos);
        const bool debt = said.find("prestaron") != std::string::npos || said.find("dieron de comer") != std::string::npos ||
                          said.find("pedir lo suyo") != std::string::npos;
        debt_words += debt ? 1 : 0;
    }
    CHECK(debt_words > 0);
    // Another line of the template than the one drawn (an answer) is left as it is.
    line.text = 0;
    CHECK(game->talk_fill_for_test(line, "Ya.") == "Ya.");
}
