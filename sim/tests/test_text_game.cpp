// Text prototype of "Un año en Castrolandín", stage 1 (ADR 0027): a game played
// by commands is repeated exactly from the orders it recorded, the front-end
// is deterministic, and bad input never breaks it.

#include <doctest.h>

#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "text_game.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

text::GameOptions options(std::uint64_t seed = 42) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = GALSIM_DATA_DIR;
    return o;  // record_path empty: the tests write no files
}

// Plays `commands` and returns everything the game printed.
std::string play(text::TextGame& game, const std::vector<std::string_view>& commands) {
    std::ostringstream out;
    game.intro(out);
    for (const std::string_view line : commands) {
        if (!game.execute(line, out)) break;
    }
    game.finish(out);
    return out.str();
}

const std::vector<std::string_view> kSession = {
    "orden marca",
    "sondear techo b",
    "proponer techo b",
    "dia",
    "semana 2",
    "orden racion 90 0 0 0 en=3",
    "orden 1 7 sujeto=1 en=10",
    "estacion",
    "agenda",
    "gente",
    "mis-ordenes",
    "orden siembra-invierno 100 80",
    "dia 5",
};

}  // namespace

TEST_CASE("A text game is repeated exactly from its recorded orders") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string output = play(*game, kSession);

    // The markers are applied; the proposal is voted at the spring assembly
    // (ADR 0028); the two raw proposals sent for days without an assembly of
    // their season are rejected as not possible.
    REQUIRE(game->recorded().size() == 5);
    std::size_t markers = 0;
    std::size_t not_possible = 0;
    std::size_t not_yet = 0;
    for (const Order& order : game->world().orders().all()) {
        markers += order.kind == order_kind::kMarker && order.status == OrderStatus::kApplied;
        not_possible += order.status == OrderStatus::kRejected && order.reason == order_reason::kNotPossible;
        not_yet += order.status == OrderStatus::kRejected && order.reason == order_reason::kNoSystemYet;
    }
    CHECK(markers == 2);
    CHECK(not_possible == 2);
    CHECK(not_yet == 0);
    std::size_t voted = 0;
    for (const Event& e : game->world().events().events()) voted += e.kind == event_kind::kProposalResult;
    CHECK(voted == 1);
    CHECK(output.find("ASAMBLEA DE PRIMAVERA") != std::string::npos);
    CHECK(output.find("SONDEO") != std::string::npos);
    CHECK(output.find("Los pequeños") != std::string::npos);
    CHECK(output.find("Huella final: ") != std::string::npos);

    // Through the script text, as the file on disk.
    const OrderScript script = parse_order_script(format_order_script(game->recorded()));
    REQUIRE_MESSAGE(script, script.error);
    REQUIRE(script.orders.size() == game->recorded().size());
    CHECK(script.orders[2].sent == 15);  // given after 1 day and 2 weeks
    CHECK(script.orders[2].day == 18);

    FoundingSetup replay = create_founding(42, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(replay);
    std::string replay_error;
    REQUIRE_MESSAGE(play_order_script(*replay.world, script, game->day(), replay_error), replay_error);
    CHECK(replay.world->days_elapsed() == game->world().days_elapsed());
    CHECK(replay.world->state_hash() == game->world().state_hash());

    // The day each order was given is part of the game: submitting them all at
    // the start (the old scripts, without "enviada") is another game.
    OrderScript all_at_start = script;
    for (ScriptedOrder& order : all_at_start.orders) order.sent = 0;
    FoundingSetup other = create_founding(42, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(other);
    REQUIRE(play_order_script(*other.world, all_at_start, game->day(), replay_error));
    CHECK(other.world->state_hash() != game->world().state_hash());

    // The front-end's own replay gives the same hash.
    const std::unique_ptr<text::TextGame> repeated = text::TextGame::create(options(), error);
    REQUIRE(repeated != nullptr);
    std::ostringstream replay_out;
    REQUIRE(repeated->replay(script, game->day(), replay_out, replay_error));
    CHECK(repeated->world().state_hash() == game->world().state_hash());
}

TEST_CASE("The text game is deterministic") {
    std::string error;
    const std::unique_ptr<text::TextGame> a = text::TextGame::create(options(), error);
    const std::unique_ptr<text::TextGame> b = text::TextGame::create(options(), error);
    REQUIRE(a != nullptr);
    REQUIRE(b != nullptr);
    const std::string out_a = play(*a, kSession);
    CHECK(out_a == play(*b, kSession));
    CHECK(a->world().state_hash() == b->world().state_hash());

    const std::unique_ptr<text::TextGame> c = text::TextGame::create(options(7), error);
    REQUIRE(c != nullptr);
    CHECK(play(*c, kSession) != out_a);
}

TEST_CASE("The text game tells what happens in plain Spanish") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream out;
    game->intro(out);
    const std::string intro = out.str();
    CHECK(intro.find("primavera") != std::string::npos);
    CHECK(intro.find("Castrolandín: ") != std::string::npos);
    CHECK(intro.find("Hoy en Castrolandín") != std::string::npos);
    CHECK(intro.find("para fundar Castrolandín") != std::string::npos);
    CHECK(game->day() == 0);

    // Day 0 is the eve of the first assembly: the menu is shown.
    CHECK(intro.find("ASAMBLEA DE PRIMAVERA (mañana)") != std::string::npos);
    CHECK(intro.find("LAS CASAS") != std::string::npos);

    // "seguir" (and "estacion") stop on the eve of the next assembly (P94).
    std::ostringstream ignored;
    REQUIRE(game->execute("seguir", ignored));
    const Date eve = game->world().date();
    const Date next = date_from_days(game->world().config().start_year, game->world().days_elapsed() + 1);
    CHECK(season_of(eve.day_of_year) == Season::Spring);
    CHECK(season_of(next.day_of_year) == Season::Summer);
    REQUIRE(game->execute("estacion", ignored));
    CHECK(season_of(date_from_days(game->world().config().start_year, game->world().days_elapsed() + 1).day_of_year) ==
          Season::Autumn);

    // "dia N" never skips an assembly: it stops on its eve, and goes on from there.
    std::ostringstream stop;
    REQUIRE(game->execute("dia", stop));
    REQUIRE(game->execute("dia 200", stop));
    CHECK(stop.str().find("me paro aquí") != std::string::npos);
    CHECK(season_of(date_from_days(game->world().config().start_year, game->world().days_elapsed() + 1).day_of_year) ==
          Season::Winter);
    const std::int64_t eve_day = game->day();
    REQUIRE(game->execute("dia 3", stop));
    CHECK(game->day() == eve_day + 3);
}

TEST_CASE("Bad commands are explained and change nothing") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    const std::uint64_t before = game->world().state_hash();
    std::ostringstream out;
    for (const std::string_view bad : {
             "", "   ", "# comentario", "volar", "dia 0", "dia -3", "dia 999999", "dia dos", "semana 9999",
             "orden", "orden volar", "orden 99", "orden 4294967295", "orden marca x", "orden marca 1 2 3 4 5",
             "orden marca en=0", "orden marca en=-1", "orden marca sujeto=-1", "orden marca sujeto=x",
             "agenda nadie", "agenda 0", "agenda 999999", "ORDEN 0", "orden 18446744073709551616",
             "proponer", "proponer volar a", "proponer techo z", "proponer techo a", "proponer techo b mucho",
             "proponer techo b insistir de_nuevo", "proponer esfuerzo_siega a", "proponer yunta b", "sondear techo b",
             "sondear techo c insistir", "sondear obra a1", "asamblea", "parte",
         }) {
        INFO(bad);
        CHECK(game->execute(bad, out));
    }
    CHECK(game->world().state_hash() == before);
    CHECK(game->recorded().empty());
    CHECK(game->day() == 0);
    CHECK_FALSE(game->execute("fin", out));
}
