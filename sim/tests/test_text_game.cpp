// Text prototype of "Un año en Castrolandín", stage 1 (ADR 0027): a game played
// by commands is repeated exactly from the orders it recorded, the front-end
// is deterministic, and bad input never breaks it. Stage 4 (ADR 0033): a saved
// and loaded game goes on exactly as the straight one.

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "temp_dir.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/talk.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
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

    // The text game plays with the command of El común (ADR 0062), as `galsim --agenda`.
    FoundingSetup replay = create_founding(42, from_bce(300), GALSIM_DATA_DIR, options().founding);
    REQUIRE(replay);
    std::string replay_error;
    REQUIRE_MESSAGE(play_order_script(*replay.world, script, game->day(), replay_error), replay_error);
    CHECK(replay.world->days_elapsed() == game->world().days_elapsed());
    CHECK(replay.world->state_hash() == game->world().state_hash());

    // The day each order was given is part of the game: submitting them all at
    // the start (the old scripts, without "enviada") is another game.
    OrderScript all_at_start = script;
    for (ScriptedOrder& order : all_at_start.orders) order.sent = 0;
    FoundingSetup other = create_founding(42, from_bce(300), GALSIM_DATA_DIR, options().founding);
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

// QA 0082 (7, Uxía): «semana 100» from the eve of an assembly ran 314 days over four
// assemblies; now it goes through tomorrow's and stops on the eve of the next one.
TEST_CASE("QA 0082: «dia» and «semana» from an eve stop on the next eve, and «novedades» gives every line") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::int32_t year = game->world().config().start_year;
    const auto season_tomorrow = [&]() { return season_of(date_from_days(year, game->world().days_elapsed() + 1).day_of_year); };
    // Day 0 is the eve of the founding's assembly.
    std::ostringstream out;
    REQUIRE(game->execute("semana 100", out));
    CHECK(out.str().find("Mañana es la asamblea de verano: me paro aquí.") != std::string::npos);
    CHECK(season_tomorrow() == Season::Summer);
    for (const Season next : {Season::Autumn, Season::Winter, Season::Spring}) {
        std::ostringstream more;
        REQUIRE(game->execute("semana 100", more));
        CHECK(season_tomorrow() == next);
        CHECK(more.str().find("ASAMBLEA DE ") != std::string::npos);  // the one held on the way
    }
    std::ostringstream news;
    REQUIRE(game->execute("novedades", news));
    CHECK(news.str().find("Novedades del último parte (") != std::string::npos);
}

// P1297, P1298 (NV1): the news in four blocks, the grave never cut nor joined, 3 or more of a kind of
// blocks 3 and 4 in one line, and who each line is about (a person of the world, or a house).
TEST_CASE("Calidad 0082: the news in four blocks, joined and with who they are about (P1297, P1298)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::size_t joined = 0;
    std::size_t with_who = 0;
    std::size_t lines = 0;
    for (int season = 0; season < 4; ++season) {
        std::ostringstream out;
        REQUIRE(game->execute("dia 100", out));
        std::uint8_t last = 1;
        for (const text::TextGame::NewsLine& n : game->last_report().news) {
            ++lines;
            CHECK((n.block >= 1 && n.block <= 4));
            CHECK(n.block >= last);
            last = n.block;
            CHECK(n.kept == (n.block == 1));
            if (n.block != 4) CHECK(n.shown);
            if (n.shown) CHECK(out.str().find("  - " + n.text + "\n") != std::string::npos);
            if (n.joined >= 3) {
                ++joined;
                // P1643: block 2 joins the larder's, the trade's and the loans' lines of 3 or more houses too.
                CHECK((n.block == 3 || n.block == 4 || (n.block == 2 && n.group >= text::news_group::kConcord && n.group <= text::news_group::kKinRefused)));
            }
            if (n.who == kNobody) continue;
            ++with_who;
            REQUIRE(n.who <= game->world().people().size());
        }
    }
    MESSAGE("news " << lines << ", joined " << joined << ", about someone " << with_who);
    CHECK(joined > 0);
    CHECK(with_who * 2 > lines);
}

// QA 0082 (6, 9): what the player sees has no milestones, no order numbers, no tests' commands
// and no ids but for two alike; «zona sugerir» in one line; the pile the same in every screen.
TEST_CASE("QA 0082: no jargon nor ids in sight, and the same figures in every screen") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string out = play(*game, {"ayuda", "zona sugerir", "mis-ordenes", "dia 20", "zonas", "despensa castro", "obras"});
    for (const char* jargon : {"prototipo", "v0", "M1)", "llegará con su sistema", "Orden 1 enviada", "  huella  ", "orden <tipo>",
                               "intentos hasta que cuadraron", "es el número"}) {
        INFO(jargon);
        CHECK(out.find(jargon) == std::string::npos);
    }
    CHECK(out.find("La ayuda marca ") != std::string::npos);
    CHECK(out.find("(13 veces)") != std::string::npos);
    // The ids: only Reburrus (two of them in Castrolandín) carries one.
    CHECK(out.find("Vecius [") == std::string::npos);
    CHECK(out.find("Reburrus [7]") != std::string::npos);
    // The pile: «zonas» and «despensa castro» say the same loads.
    const std::size_t z = out.find("montón de piedra y barro: ");
    const std::size_t d = out.find(" Montón: ");
    REQUIRE(z != std::string::npos);
    REQUIRE(d != std::string::npos);
    const auto loads = [&](std::size_t at) { return std::stoll(out.substr(out.find_first_of("0123456789", at))); };
    CHECK(loads(z) == loads(d));
    // «obras»: the jornadas of each place add up to the total (P1315: said in words, counted
    // here in half-days: «media jornada», «una jornada y media», «4 jornadas»).
    const std::size_t o = out.find("Hoy en obra: ");
    REQUIRE(o != std::string::npos);
    const std::string line = out.substr(o, out.find('\n', o) - o);
    CHECK(line.find("medias jornadas") == std::string::npos);
    const std::size_t open = line.find('(');
    REQUIRE(open != std::string::npos);
    const auto halves = [](std::string w) {
        long long n = w.find("media") != std::string::npos ? 1 : 0;
        if (w.find("una jornada") != std::string::npos) n += 2;
        if (const std::size_t at = w.find_first_of("0123456789"); at != std::string::npos) n += 2 * std::stoll(w.substr(at));
        return n;
    };
    const std::size_t comma = line.find(", ");
    REQUIRE(comma < open);
    const long long total = halves(line.substr(comma + 2, open - comma - 2));
    CHECK(total > 0);
    long long sum = 0;
    for (std::size_t at = open + 1; at < line.size();) {
        const std::size_t end = std::min(line.find(" · ", at), line.find(')', at));
        const std::string part = line.substr(at, end - at);
        sum += halves(part.substr(part.find(", ") + 2));
        at = line[end] == ')' ? line.size() : end + std::string(" · ").size();
    }
    CHECK(sum == total);
    // With --pruebas, everything as before.
    text::GameOptions o2 = options();
    o2.details = true;
    const std::unique_ptr<text::TextGame> tests = text::TextGame::create(o2, error);
    REQUIRE(tests != nullptr);
    const std::string all = play(*tests, {"ayuda", "zona sugerir"});
    CHECK(all.find("huella") != std::string::npos);
    CHECK(all.find("Orden 1 enviada") != std::string::npos);
    CHECK(all.find("Vecius [39]") != std::string::npos);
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

namespace {

// Lines of `text` that contain `needle`.
std::vector<std::string> lines_with(const std::string& text, std::string_view needle) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(start, end - start);
        if (line.find(needle) != std::string::npos) out.push_back(line);
        start = end + 1;
    }
    return out;
}

// Times each «phrase» appears in `text`, leaving out the lines of the
// undecided houses and the «aunque» of the other side, which say theirs in
// their own line (P691).
std::size_t most_repeated_phrase(const std::string& all) {
    std::string text;
    std::size_t from = 0;
    while (from < all.size()) {
        std::size_t end = all.find('\n', from);
        if (end == std::string::npos) end = all.size();
        std::string line = all.substr(from, end - from);
        if (line.find("no se decide") == std::string::npos) {
            const std::size_t though = line.find(", aunque: ");
            text += (though == std::string::npos ? line : line.substr(0, though)) + "\n";
        }
        from = end + 1;
    }
    std::vector<std::pair<std::string, std::size_t>> seen;
    std::size_t at = 0;
    std::size_t most = 0;
    const std::string open = "«";
    const std::string close = "»";
    while ((at = text.find(open, at)) != std::string::npos) {
        const std::size_t end = text.find(close, at);
        if (end == std::string::npos) break;
        const std::string phrase = text.substr(at, end - at);
        auto it = std::find_if(seen.begin(), seen.end(), [&](const auto& e) { return e.first == phrase; });
        if (it == seen.end()) {
            seen.emplace_back(phrase, 1);
            most = std::max<std::size_t>(most, 1);
        } else {
            most = std::max(most, ++it->second);
        }
        at = end;
    }
    return most;
}

}  // namespace

TEST_CASE("The assembly speaks in words: grouped reasons, what each house tells, reductions (P98-P100)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream intro;
    game->intro(intro);
    CHECK(intro.str().find("(y 1 hilan") == std::string::npos);  // singular (Breogán)

    std::ostringstream probe;
    REQUIRE(game->execute("sondear techo c", probe));
    const std::string text = probe.str();
    // P98: no phrase three times; no numbers of the vote in the normal view.
    CHECK(most_repeated_phrase(text) <= 2);
    CHECK(text.find("apoyo ") == std::string::npos);
    // P99: "poco" tells only its posture; below, nothing; the outcome in three words.
    for (const std::string& line : lines_with(text, "te escucha poco")) CHECK(line.find("«") == std::string::npos);
    for (const std::string& line : lines_with(text, "te escucha nada")) CHECK(line.find("no te lo dice") != std::string::npos);
    const std::vector<std::string> outcome = lines_with(text, "Resultado probable: ");
    REQUIRE(outcome.size() == 1);
    CHECK((outcome[0].find("Saldrá.") != std::string::npos || outcome[0].find("Va justo.") != std::string::npos ||
           outcome[0].find("Pinta mal.") != std::string::npos));

    // P100: a reduction in words; an assembly without proposals also says so.
    std::ostringstream played;
    REQUIRE(game->execute("proponer techo c insistir", played));
    REQUIRE(game->execute("seguir", played));
    REQUIRE(game->execute("seguir", played));
    const std::string year = played.str();
    CHECK(year.find("% de") == std::string::npos);
    CHECK(year.find("SALE ADELANTE CON REBAJA") == std::string::npos);
    CHECK(year.find("ASAMBLEA DE VERANO") != std::string::npos);
    CHECK(year.find("la asamblea sigue con lo de siempre") != std::string::npos);
    CHECK(most_repeated_phrase(year.substr(0, year.find("ASAMBLEA DE VERANO"))) <= 3);  // the vote + the norms
}

TEST_CASE("The test view (--pruebas) shows the exact probe") {
    text::GameOptions o = options();
    o.details = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE(game != nullptr);
    std::ostringstream intro;
    game->intro(intro);
    std::ostringstream probe;
    REQUIRE(game->execute("sondear techo c", probe));
    CHECK(probe.str().find("apoyo ") != std::string::npos);
    CHECK(probe.str().find("(Exacto: ") != std::string::npos);
    CHECK(probe.str().find("no te lo dice") == std::string::npos);
}

TEST_CASE("After the first report, the day tells what changed since the last one (§7.5)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream intro;
    game->intro(intro);
    CHECK(intro.str().find("Hoy en Castrolandín:\n") != std::string::npos);
    std::ostringstream later;
    REQUIRE(game->execute("seguir", later));
    CHECK(later.str().find("Hoy en Castrolandín, respecto al último parte: ") != std::string::npos);
    CHECK(later.str().find("Hoy en Castrolandín:\n") == std::string::npos);
    std::ostringstream full;
    REQUIRE(game->execute("hoy", full));
    CHECK(full.str().find("Hoy en Castrolandín:\n") != std::string::npos);
    // P1624 (G1): «parte» repeats the last report as it came out, its table «Hoy» too.
    std::ostringstream again;
    REQUIRE(game->execute("parte", again));
    CHECK(again.str() == game->last_report().text);
    CHECK(again.str().find("Hoy en Castrolandín, respecto al último parte: ") != std::string::npos);
}

namespace {

std::vector<std::byte> resealed(std::vector<std::byte> bytes) {
    // A save whose checksum is right again after a change (to reach the checks behind it).
    const std::uint64_t sum = text::TextGame::checksum(std::span<const std::byte>(bytes).first(bytes.size() - 8));
    for (std::size_t i = 0; i < 8; ++i) bytes[bytes.size() - 8 + i] = static_cast<std::byte>((sum >> (8 * i)) & 0xFF);
    return bytes;
}

}  // namespace

TEST_CASE("A text game saved and loaded goes on exactly as the straight one (ADR 0033)") {
    std::string error;
    const std::unique_ptr<text::TextGame> straight = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(straight != nullptr, error);
    (void)play(*straight, kSession);

    const std::unique_ptr<text::TextGame> first = text::TextGame::create(options(), error);
    REQUIRE(first != nullptr);
    std::ostringstream out;
    first->intro(out);
    const std::size_t half = 7;  // after "orden 1 7 sujeto=1 en=10": orders still pending in the queue
    for (std::size_t i = 0; i < half; ++i) REQUIRE(first->execute(kSession[i], out));
    const std::vector<std::byte> bytes = first->save();

    const std::unique_ptr<text::TextGame> resumed = text::TextGame::load(options(), bytes, error);
    REQUIRE_MESSAGE(resumed != nullptr, error);
    CHECK(resumed->world().state_hash() == first->world().state_hash());
    CHECK(resumed->day() == first->day());
    CHECK(format_order_script(resumed->recorded()) == format_order_script(first->recorded()));
    CHECK(resumed->save() == bytes);  // nothing lost or added on the way

    std::ostringstream rest;
    resumed->intro(rest);
    CHECK(rest.str().find("Partida cargada") == std::string::npos);  // load() from memory names no file
    for (std::size_t i = half; i < kSession.size(); ++i) REQUIRE(resumed->execute(kSession[i], rest));
    CHECK(resumed->world().state_hash() == straight->world().state_hash());
    CHECK(resumed->day() == straight->day());
    CHECK(format_order_script(resumed->recorded()) == format_order_script(straight->recorded()));
}

TEST_CASE("Saves that are not saves, of another version or damaged are refused with a clear reason") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream out;
    REQUIRE(game->execute("dia 3", out));
    const std::vector<std::byte> bytes = game->save();
    const auto refused = [&](const std::vector<std::byte>& bad, std::string_view reason) {
        std::string why;
        const bool ok = text::TextGame::load(options(), bad, why) == nullptr;
        INFO("reason: " << why);
        CHECK(why.find(reason) != std::string::npos);
        return ok;
    };
    CHECK(refused({}, "no es una partida guardada"));
    CHECK(refused(std::vector<std::byte>(bytes.begin(), bytes.begin() + 3), "no es una partida guardada"));
    std::vector<std::byte> bad = bytes;
    bad[4] = std::byte{9};  // envelope format 9 (8 is today's: what was chosen on the cards, ADR 0099; 7 the last day, DU12a)
    CHECK(refused(bad, "otra versión"));
    CHECK(refused(std::vector<std::byte>(bytes.begin(), bytes.end() - 1), "dañado"));
    bad = bytes;
    bad[bytes.size() / 2] ^= std::byte{0x10};
    CHECK(refused(bad, "suma de control"));
    bad = bytes;
    bad[60 + 18 + 4] = std::byte{99};  // the core save's format (World::kSaveFormatVersion; after the 18 bytes of the person mode, P1166, P1316)
    CHECK(refused(resealed(bad), "otra versión"));
    bad = bytes;
    bad[8 + 8 + 4 + 4] = std::byte{0};  // group of 0 people
    bad[8 + 8 + 4 + 4 + 1] = std::byte{0};
    CHECK(refused(resealed(bad), "dañado"));
    bad = bytes;
    bad[8 + 8 + 4 + 4 + 4 + 4 + 4] = std::byte{77};  // the mother castro does not exist
    CHECK(refused(resealed(bad), "dañado"));

    CHECK(text::TextGame::save_path("") == "castrolandin.partida");
    CHECK(text::TextGame::save_path("otono") == "otono.partida");
    CHECK(text::TextGame::save_path("otono.bin") == "otono.bin");
    CHECK(text::TextGame::save_path("dir.v2/otono") == "dir.v2/otono.partida");
    CHECK(text::TextGame::save_path(".oculta") == ".oculta.partida");
}

TEST_CASE("guardar and cargar inside the game, through a file") {
    const std::filesystem::path dir = galsim::test::unique_temp_dir("galsim_texto_guardar");  // unique: two test runs at once
    std::filesystem::create_directories(dir);
    const std::string name = (dir / "prueba").string();
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream out;
    REQUIRE(game->execute("dia 2", out));
    std::ostringstream saved;
    REQUIRE(game->execute("guardar " + name, saved));
    CHECK(saved.str().find("Partida guardada en " + name + ".partida") != std::string::npos);
    const std::uint64_t at_save = game->world().state_hash();
    const std::int64_t day_saved = game->day();
    REQUIRE(game->execute("semana 3", out));
    REQUIRE(game->execute("orden marca", out));
    CHECK(game->world().state_hash() != at_save);

    std::ostringstream missing;
    const std::uint64_t before = game->world().state_hash();
    REQUIRE(game->execute("cargar " + (dir / "no-existe").string(), missing));
    CHECK(missing.str().find("No puedo cargar la partida: no existe el archivo") != std::string::npos);
    CHECK(game->world().state_hash() == before);
    std::ostringstream spaced;
    REQUIRE(game->execute("guardar dos palabras", spaced));
    CHECK(spaced.str().find("sin espacios") != std::string::npos);

    std::ostringstream loaded;
    REQUIRE(game->execute("cargar " + name, loaded));
    CHECK(loaded.str().find("Partida cargada de " + name + ".partida") != std::string::npos);
    CHECK(game->world().state_hash() == at_save);
    CHECK(game->day() == day_saved);
    CHECK(game->recorded().empty());  // the order given after saving is gone with that future
    CHECK(loaded.str().find("Hoy en Castrolandín:\n") != std::string::npos);  // full report after loading
    std::filesystem::remove_all(dir);
}

TEST_CASE("Skills in the text game: oficios and a sheet of 12 lines at most (P140, M10)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream ignored;
    REQUIRE(game->execute("dia 30", ignored));
    std::ostringstream all;
    REQUIRE(game->execute("oficios", all));
    const std::string table = all.str();
    CHECK(table.find("Los oficios de Castrolandín") != std::string::npos);  // P1356: without capitals
    CHECK(table.find("Caza") != std::string::npos);
    CHECK(table.find("Curar") != std::string::npos);
    const std::uint64_t before = game->world().state_hash();
    int sheets = 0;
    for (const PersonId id : game->world().people().living()) {
        if (game->world().people().all()[id - 1].home == kNoSettlement) continue;
        std::ostringstream sheet;
        REQUIRE(game->execute("oficios " + std::to_string(id), sheet));
        const std::string text = sheet.str();
        const auto lines = std::count(text.begin(), text.end(), '\n');
        CHECK(lines <= 12);
        CHECK(lines >= 1);  // QA 0082 (6): the sheet names the person without the number (unless repeated)
        ++sheets;
    }
    CHECK(sheets > 0);
    std::ostringstream nobody;
    REQUIRE(game->execute("oficios Nadie", nobody));
    CHECK(nobody.str().find("No encuentro") != std::string::npos);
    // Looking changes nothing.
    CHECK(game->world().state_hash() == before);
}

TEST_CASE("The construction in the text game: obras, obra N, the build orders and where each house sleeps (P320)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    std::ostringstream intro;
    game->intro(intro);
    // The eve of the first assembly: where each house sleeps and how its house is.
    CHECK(intro.str().find("dónde duerme · cómo está su casa") != std::string::npos);
    CHECK(intro.str().find("cabaña a medias") != std::string::npos);
    std::ostringstream out;
    REQUIRE(game->execute("obras", out));
    CHECK(out.str().find("OBRAS · Castrolandín") != std::string::npos);
    CHECK(out.str().find("Cabaña de postes y barro") != std::string::npos);
    REQUIRE(game->execute("obra 1", out));
    CHECK(out.str().find("Replanteo") != std::string::npos);
    REQUIRE(game->execute("obra 999", out));
    CHECK(out.str().find("No hay ninguna obra con ese número") != std::string::npos);
    const std::uint64_t before = game->world().state_hash();
    REQUIRE(game->execute("prioridad 2 deprisa", out));  // explained, nothing sent
    REQUIRE(game->execute("sugerir-obra Nadie cabana", out));
    REQUIRE(game->execute("sugerir-obra 1 palacio", out));
    CHECK(game->world().state_hash() == before);
    CHECK(game->recorded().empty());
    // Orders that go to the queue and are answered the next day.
    REQUIRE(game->execute("prioridad 2 urgente", out));
    REQUIRE(game->execute("pausar 999", out));
    REQUIRE(game->recorded().size() == 2);
    std::ostringstream next;
    REQUIRE(game->execute("dia", next));
    CHECK(next.str().find("«Prioridad de una obra»): aplicada") != std::string::npos);
    CHECK(next.str().find("el sujeto no vale para esa orden") != std::string::npos);
    // Three weeks later someone sleeps under their own roof or in a shelter.
    std::ostringstream later;
    REQUIRE(game->execute("semana 3", later));
    CHECK((later.str().find("duerme en un abrigo") != std::string::npos ||
           later.str().find("ya duerme bajo su techo") != std::string::npos));
}

TEST_CASE("Every catarro and mal de pecho of the castro is told with its cause (S10, ADR 0049)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(7), error);
    REQUIRE(game != nullptr);
    std::ostringstream out;
    game->intro(out);
    // A week at a time, and «novedades» after each: the catarros joined in one line (P1298) are
    // there one by one, with their cause.
    while (game->day() < kDaysPerYear) {
        if (!game->execute("dia 7", out)) break;
        REQUIRE(game->execute("novedades", out));
    }
    const std::string told = out.str();
    CHECK(told.find("Tiempo de hoy: ") != std::string::npos);
    const World& world = game->world();
    SettlementId castro = kNoSettlement;
    for (const Settlement& s : world.settlements().all()) {
        if (s.name == "Castrolandín") castro = s.id;
    }
    REQUIRE(castro != kNoSettlement);
    int colds = 0;
    for (const Event& e : world.events().events()) {
        if (e.kind != event_kind::kCatarro && e.kind != event_kind::kChestIllness) continue;
        if (world.people().all()[e.subject - 1].home != castro) continue;
        ++colds;
        // A line of that day that names the illness.
        const std::string when = "- " + format_date_es(date_from_days(world.config().start_year, e.day)) + ": ";
        bool found = false;
        for (std::size_t at = told.find(when); at != std::string::npos && !found; at = told.find(when, at + 1)) {
            const std::string line = told.substr(at, told.find('\n', at) - at);
            found = line.find(e.kind == event_kind::kCatarro ? "catarro" : "mal de pecho") != std::string::npos;
        }
        INFO(when << " kind " << e.kind << " day " << e.day << " now " << game->day());
        CHECK(found);
    }
    CHECK(colds > 5);
}

TEST_CASE("The news of the report go in date order") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(7), error);
    REQUIRE(game != nullptr);
    std::ostringstream out;
    game->intro(out);
    // P1297: by block (the grave first), and inside each block in date order.
    std::size_t dated = 0;
    for (int i = 0; i < 4; ++i) {
        REQUIRE(game->execute("seguir", out));
        std::uint8_t block = 0;
        std::int64_t previous = -1;
        for (const text::TextGame::NewsLine& n : game->last_report().news) {
            CHECK(n.block >= block);
            if (n.block != block) previous = -1;
            block = n.block;
            CHECK_MESSAGE(n.day >= previous, n.text);
            previous = n.day;
            ++dated;
        }
    }
    MESSAGE("dated news lines: " << dated);
    CHECK(dated > 10);
}

namespace {

std::size_t count_of(const std::string& text, std::string_view needle) {
    std::size_t n = 0;
    for (std::size_t at = text.find(needle); at != std::string::npos; at = text.find(needle, at + needle.size())) ++n;
    return n;
}

}  // namespace

TEST_CASE("The command after its QA 2: the rival's own words, every close while it lasts, the commanded houses and the threshold below (N1-N5)") {
    // The «arrepentido» of the QA 2: 56 weeks commanding four people, then caring.
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::vector<std::string> script;
    for (int w = 0; w < 56; ++w) {
        for (const char* p : {"43", "91", "18", "72"}) script.push_back(std::string("encargo ") + p + " explorar monte 2");
        script.emplace_back("dia");
        for (const char* p : {"43", "91", "18", "72"}) script.push_back(std::string("mandar ") + p);
        script.emplace_back("dia 6");
    }
    script.emplace_back("zona sugerir");
    for (int i = 0; i < 16; ++i) {
        script.emplace_back("seguir");
        script.emplace_back("dia");
    }
    std::ostringstream out;
    game->intro(out);
    // Decision 0105 (P1897): what comes alone is +1 a house and stops at 40, too little for this
    // tyrant; 30 of prestige is given each week of commanding, so that the houses still grow
    // resentful and the words of N1-N5 can be read.
    PrestigeSystem* command = game->prestige_for_test();
    REQUIRE(command != nullptr);
    std::size_t week_lines = 0;
    for (const std::string& line : script) {
        REQUIRE(game->execute(line, out));
        if (line == "dia 6" && ++week_lines <= 56) {
            const SettlementId castro = game->castro_for_test();
            const CastroPrestige* c = command->castro(castro);
            REQUIRE(c != nullptr);
            command->set_test_rank(castro, c->rank, std::max(c->prestige, 30));
        }
    }
    const std::string text = out.str();
    const PrestigeLoadResult loaded = load_prestige(std::string(GALSIM_DATA_DIR) + "/mando.json");
    REQUIRE(loaded);
    const PrestigeParams& p = loaded.data->params;

    // What the core recorded.
    std::size_t resentful = 0;
    std::size_t commanded = 0;
    std::size_t commanded_and_bad_otherwise = 0;
    std::size_t goes_on = 0;
    std::size_t rises_resentful = 0;
    for (const Event& e : game->world().events().events()) {
        if (e.kind == event_kind::kHouseSeason) {
            const auto verdict = static_cast<std::uint32_t>(e.value & 0xFF);
            const auto why = static_cast<std::uint32_t>((e.value >> 8) & 0xFF);
            const std::int64_t times = (e.value >> 40) & 0xFF;
            if (((e.value >> 16) & 0xFF) < static_cast<std::int64_t>(p.rival_resentment)) ++resentful;
            if (verdict != prestige_code::kVerdictWell && times >= 1) ++commanded;
            if (verdict == prestige_code::kVerdictBad && times == 1) ++commanded_and_bad_otherwise;
            CHECK(((why & prestige_code::kWhyCommanded) == 0 || times == 1));
        } else if (e.kind == event_kind::kRivalVoice) {
            if (event_kind::rival_code_of(e.value) == event_kind::rival_code::kGoesOn) ++goes_on;
            if (event_kind::rival_code_of(e.value) == event_kind::rival_code::kRisesResentful) ++rises_resentful;
        }
    }
    REQUIRE(rises_resentful > 0);

    // N1: the rival of a resentful house is told as such, never as a fall of the rank.
    CHECK(count_of(text, "resentida contigo, habla contra ti en la asamblea") == rises_resentful);
    CHECK(count_of(text, "las casas ya no te hacen caso") == 0);
    CHECK(count_of(text, "voz rival: ") > 0);
    for (const std::string& bar : lines_with(text, "voz rival: ")) {
        INFO(bar);
        CHECK(bar.find("(resentida, habla contra ti en la asamblea)") != std::string::npos);
    }
    // N2 (P702): each resentful house at each close, with what it lacks; the rival at each close it goes on.
    CHECK(resentful > 0);
    CHECK(count_of(text, ": resentida contigo (confianza ") == resentful);
    CHECK(goes_on > 0);
    CHECK(count_of(text, " sigue siendo la voz rival (") == goes_on);
    CHECK(count_of(text, "se calla tras " + std::to_string(p.rival_seasons) + " estaciones seguidas") == goes_on);
    // Decision 0105 (P1896): caring no longer raises the trust; a house sunk below 30 comes back
    // one point a season (towards the middle), so the rival may still speak when the script ends.
    CHECK(count_of(text, "ya no habla contra ti en la asamblea.") <= 1);
    // Point 6, N3 and N4: the rule's words and every commanded house, also when badly off for another reason.
    CHECK(count_of(text, "más que las otras") == 0);
    CHECK(count_of(text, "la mandaste") == 0);
    CHECK(commanded_and_bad_otherwise > 0);
    CHECK(count_of(text, "mandaste a su casa") == commanded);
    // N5 (P703): near the threshold below, the bar says it.
    const std::string listened = "· Te escuchan (confianza ";
    std::size_t near = 0;
    for (const std::string& bar : lines_with(text, listened)) {
        const std::int32_t mean = std::stoi(bar.substr(bar.find(listened) + listened.size()));
        if (mean - p.rank_listened > text::TextGame::kNearThreshold) continue;
        ++near;
        INFO(bar);
        CHECK(bar.find("por debajo de " + std::to_string(p.rank_listened) + ", «Te oyen»") != std::string::npos);
    }
    // ... and after a close that lowered the mean trust; not after one that raised it.
    std::size_t with_below = 0;
    std::size_t without_below = 0;
    for (const std::string& bar : lines_with(text, listened)) ++(bar.find("por debajo de ") != std::string::npos ? with_below : without_below);
    CHECK(with_below > 0);
    CHECK(without_below > 0);
    for (const std::string& close : lines_with(text, "Confianza media ")) {
        INFO(close);
        const bool fell = close.find(" (−") != std::string::npos;
        // The rank is the one after «: » (with «Te oyen», «Te escuchan» is the next one, P688).
        if (close.find(": «Te escuchan»;") != std::string::npos && !fell) {
            const std::int32_t mean = std::stoi(close.substr(close.find("Confianza media ") + 16));
            CHECK((close.find("por debajo de ") != std::string::npos) == (mean - p.rank_listened <= text::TextGame::kNearThreshold));
        }
        if (fell && close.find(": «Te escuchan»;") != std::string::npos) CHECK(close.find("por debajo de " + std::to_string(p.rank_listened) + ", «Te oyen»") != std::string::npos);
    }
    MESSAGE("bars near «Te oyen»: " << near << "; resentful house lines " << resentful << "; rival goes on " << goes_on);
}

TEST_CASE("The herd after its QA 1: ganado, gente, the assembly, one line per slaughter day and numbers (P740-P746)") {
    text::GameOptions o = options(42);
    o.details = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE(game != nullptr);
    // Uxía's game (QA 1, G2): «Sacrificar más» carried and insisted at the autumn assembly of 294.
    // «seguir» to its eve (since the mountain's QA 1 «seguir» also stops with the fire, P1004).
    std::ostringstream played;
    game->intro(played);
    const World& w = game->world();
    for (int i = 0; i < 200; ++i) {
        const std::int32_t doy = w.date().day_of_year;
        if (w.date().year == from_bce(294) && season_of((doy + 1) % kDaysPerYear) == Season::Autumn && season_of(doy) != Season::Autumn) break;
        REQUIRE(game->execute("seguir", played));
    }
    std::vector<std::string_view> commands;
    for (const std::string_view c : {"sondear ganado_invierno c", "proponer ganado_invierno c insistir", "seguir", "ganado",
                                     "gente", "asamblea"}) {
        commands.push_back(c);
    }
    for (int i = 0; i < 8; ++i) commands.emplace_back("seguir");
    for (const std::string_view c : commands) REQUIRE(game->execute(c, played));
    game->finish(played);
    const std::string text = played.str();
    // P740: the card, with the castro, every species, the houses and the exact figures.
    CHECK(text.find("EL GANADO · Castrolandín") != std::string::npos);
    for (const std::string_view species : {"  Vacas: ", "  Ovejas: ", "  Cabras: ", "  Cerdos: "}) {
        CHECK(text.find(species) != std::string::npos);
    }
    CHECK(text.find("[pruebas]   Vacas: ") != std::string::npos);
    CHECK(text.find("% del nivel por boca") != std::string::npos);
    CHECK(!lines_with(text, "  Ganado: ").empty());
    CHECK(!lines_with(text, " · ganado: ").empty());
    // P745: the probe of ganado_invierno and the autumn menu tell the herd.
    const std::string probe = text.substr(text.find("SONDEO · «Ganado que pasa el invierno»"));
    const std::string after_title = probe.substr(probe.find('\n') + 1, probe.find('\n', probe.find('\n') + 1) - probe.find('\n') - 1);
    CHECK((after_title.find("El castro tiene") != std::string::npos || after_title.find("alcanza") != std::string::npos ||
           after_title.find("le sobran") != std::string::npos || after_title.find("están al límite") != std::string::npos));
    // P754: a species at the limit says so, with the slaughter day written out («15 de octubre»).
    if (after_title.find("al límite para tanta gente") != std::string::npos) {
        CHECK(after_title.find("si de aquí al 15 de octubre nace, se casa o muere alguien, puede que haya que guardar crías.") !=
              std::string::npos);
    }
    // P741: with «Sacrificar más» the castro does not say it keeps its young.
    const std::vector<std::string> autumn = lines_with(text, "15 de octubre de 294 a. C.: selección de otoño:");
    REQUIRE(autumn.size() == 1);
    CHECK(autumn[0].find("como acordó la asamblea") != std::string::npos);
    CHECK(autumn[0].find("(quedan ") != std::string::npos);
    // P744: one line per slaughter day.
    for (const std::string& line : lines_with(text, "selección de otoño:")) {
        const std::string day = line.substr(0, line.find(": selección"));
        CHECK(lines_with(text, day + ": selección de otoño").size() + lines_with(text, day + ": otro otoño").size() +
                  lines_with(text, day + ": otra vez").size() == 1);
    }
    // P743: every person of a herd line with their number, the one who
    // leaves or dies and the one who takes the herd.
    std::size_t herd_lines = 0;
    for (const std::string_view needle : {"su ganado (", " y lleva ", " sin llevarse ganado", " y trae "}) {
        for (const std::string& line : lines_with(text, needle)) {
            INFO(line);
            ++herd_lines;
            CHECK(line.find('[') < line.find(needle));
            if (needle == "su ganado (") CHECK(line.find('[', line.find(needle)) != std::string::npos);
        }
    }
    CHECK(herd_lines > 0);
}

// Seed 1 (5 until ADR 0063 §21.5: the claims of thefts not known say nothing, and P1446 moved the draws).
TEST_CASE("The text tells the conflicts of the thefts with Iria's words (ADR 0063 §11.4, P718)") {
    text::GameOptions o = options(1);
    o.founding.neighbours = true;
    o.founding.conflicts = true;
    o.details = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::vector<std::string_view> commands(52 * 4, "semana");
    commands.push_back("cuentas");
    const std::string output = play(*game, commands);
    CHECK(output.find(" reclama a ") != std::string::npos);
    CHECK(output.find("Dicen que ") != std::string::npos);
    CHECK(output.find("Cuentas (pruebas") != std::string::npos);
    CHECK(output.find("ganado de el ") == std::string::npos);
    for (const char* word : {"multa", "pleito", "juicio", "sentencia", "indemniz", "represalia"}) {
        CHECK_MESSAGE(output.find(word) == std::string::npos, word);
    }
    // Without the neighbours, nothing of this.
    const std::unique_ptr<text::TextGame> plain = text::TextGame::create(options(5), error);
    REQUIRE(plain != nullptr);
    const std::string quiet = play(*plain, std::vector<std::string_view>(8, "semana"));
    CHECK(quiet.find(" reclama a ") == std::string::npos);
}

// ---- QA 1 of the conflicts inside (ADR 0063 §18; Uxía's C1-C13) ----

namespace {

// The closing line of conflict `id` (its event 54) in the parte.
std::string closing_line(const text::TextGame& game, std::uint32_t id) {
    for (const Event& e : game.world().events().events()) {
        if (e.kind == event_kind::kConflictClosed && conflict_value::id_of(e.value) == id) return game.conflict_line_for_test(e);
    }
    return {};
}

}  // namespace

TEST_CASE("QA 1 of 3b: the houses by their head, and Iria's phrases of §18.4 (C2, C4, C5, C10, C12, P800, P802, P807)") {
    text::GameOptions o = options(32);
    o.details = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("dia", out));
    World& world = game->world_for_test();
    ConflictSystem& cs = *game->conflicts_for_test();
    REQUIRE(cs.enabled());
    const std::vector<HouseFood> houses = game->food()->houses(world, cs.settlement());
    REQUIRE(houses.size() >= 4);
    const PersonId h0 = houses[0].house;
    const PersonId h1 = houses[1].house;
    const PersonId h2 = houses[2].house;
    const PersonId h3 = houses[3].house;
    using namespace conflict_code;
    // P807: what the house set aside would not settle, and with whom.
    const std::uint32_t shun = cs.open_test_house_conflict(world, kCauseWork, h0, h1, 2, true);
    REQUIRE(cs.close_test_conflict(world, shun, kShunning));
    const std::string shunned = closing_line(*game, shun);
    CHECK_MESSAGE(shunned.find("no quiso arreglar lo de los días que no dio con la casa de ") != std::string::npos, shunned);
    CHECK(shunned.find(", las demás casas la dejan aparte: nadie le echa una mano.") != std::string::npos);
    // P802 and C10: what fades away after a fight.
    const std::uint32_t fight = cs.open_test_house_conflict(world, kCauseStrayCattle, h2, h3, 2, true);
    REQUIRE(cs.close_test_conflict(world, fight, kFight));
    std::uint32_t insult = 0;
    for (const Conflict& c : cs.conflicts()) insult = c.parent == fight ? c.id : insult;
    REQUIRE(insult != 0);
    REQUIRE(cs.close_test_conflict(world, insult, kFadeAway, true));
    const std::string calmed = closing_line(*game, insult);
    CHECK_MESSAGE(calmed.find(" dejaron estar lo que se dijeron en la pelea: nadie quiere más golpes.") != std::string::npos, calmed);
    const std::uint32_t other = cs.open_test_house_conflict(world, kCauseTrespass, h2, h3, 2, true);
    REQUIRE(cs.close_test_conflict(world, other, kFadeAway, true));
    const std::string wood = closing_line(*game, other);
    CHECK_MESSAGE(wood.find(" dejaron estar lo de la leña: después de la pelea, nadie quiere más golpes.") != std::string::npos, wood);
    const std::uint32_t fight2 = cs.open_test_house_conflict(world, kCauseBorders, h0, h3, 2, true);
    REQUIRE(cs.close_test_conflict(world, fight2, kFight));
    std::uint32_t insult2 = 0;
    for (const Conflict& c : cs.conflicts()) insult2 = c.parent == fight2 ? c.id : insult2;
    REQUIRE(insult2 != 0);
    REQUIRE(cs.close_test_conflict(world, insult2, kFadeAway));
    const std::string faded = closing_line(*game, insult2);
    CHECK_MESSAGE(faded.rfind("Lo que se dijeron la casa de ", 0) == 0, faded);
    CHECK(faded.find(" en la pelea se ha quedado en nada.") != std::string::npos);
    // QC8 (P938): a fight and a set-aside of h0 and h3, two steps: «a malas con».
    const std::uint32_t second_step = cs.open_test_house_conflict(world, kCauseStrayCattle, h0, h3, 2, true);
    REQUIRE(cs.close_test_conflict(world, second_step, kShunning));
    REQUIRE(cs.ladder_of(h0, h3, world.days_elapsed(), false).kind == ladder_kind::kTwoSteps);
    // P800 with a break of the pair before, and C2: the house that goes is
    // named as the break named it (its head), not by its lowest member.
    const std::uint32_t broke = cs.open_test_house_conflict(world, kCauseInsults, h1, h2, 3, true);
    REQUIRE(cs.close_test_conflict(world, broke, kBreak));
    const std::string broken = closing_line(*game, broke);
    REQUIRE_MESSAGE(broken.find(" ya no se hablan.") != std::string::npos, broken);
    // QC8 (P938): before the leaving, «gente» shows the ladder of both pairs.
    std::ostringstream before;
    REQUIRE(game->execute("gente", before));
    CHECK_MESSAGE(before.str().find("no se habla con la casa de ") != std::string::npos, before.str());
    CHECK_MESSAGE(before.str().find("a malas con la casa de ") != std::string::npos, before.str());
    const std::uint32_t leave = cs.open_test_house_conflict(world, kCauseBorders, h1, h2, 3, true);
    REQUIRE(leave != 0);
    REQUIRE(cs.close_test_conflict(world, leave, kLeaves));
    if (cs.get(leave)->outcome == kLeaves) {
        const std::string gone = closing_line(*game, leave);
        CHECK_MESSAGE(gone.find(" se van a Alto do Castro, con los suyos: con la casa de ") != std::string::npos, gone);
        CHECK(gone.find(" ya no se hablaban, y no quieren seguir aquí.") != std::string::npos);
        // «La casa de A y la casa de B ya no se hablan.»: the one that went is A or B.
        const std::string a = broken.substr(3, broken.find(" y la casa de ") - 3);
        const std::string b = broken.substr(broken.find(" y la casa de ") + 3, broken.find(" ya no se hablan") - broken.find(" y la casa de ") - 3);
        CHECK_MESSAGE((gone.rfind("Los de " + a + " se van", 0) == 0 || gone.rfind("Los de " + b + " se van", 0) == 0),
                      gone << " / " << broken);
    }
    // C5 and C12: the house set aside and the break in «gente», the assembly and «cuentas».
    std::ostringstream view;
    REQUIRE(game->execute("gente", view));
    REQUIRE(game->execute("seguir", view));  // to the eve of the assembly: its table of houses
    REQUIRE(game->execute("cuentas", view));
    REQUIRE(game->execute("ayuda", view));
    const std::string shown = view.str();
    CHECK(shown.find(" · apartada hasta ") != std::string::npos);
    CHECK(shown.find("(apartada)") != std::string::npos);
    CHECK(shown.find(" apartada (conflicto ") != std::string::npos);
    CHECK(shown.find(" (día ") != std::string::npos);
    CHECK(shown.find(" contra casa ") == std::string::npos);  // no «casa 30 contra casa 59»
    CHECK(shown.find("  cuentas ") != std::string::npos);
    CHECK(shown.find("fama 50") == std::string::npos);  // without the neighbours, not their list
    CHECK(shown.find("Repartir turnos trae quejas: alguna casa dirá que otra no ha dado sus días.") != std::string::npos);
    for (const char* word : {"pleito", "juicio", "multa", "sentencia", "conflicto 0", "de el ", " a el "}) {
        CHECK_MESSAGE(shunned.find(word) == std::string::npos, word);
    }
}

// QC8 of §18.9 (P946, Iria §18.10): a house that talks of leaving, in the
// news, «gente» and the eve of the assembly; a peace cuts it; the leaving.
TEST_CASE("QA 1 of 3b (QC8): the leaving announced in the news, «gente» and the assembly; a peace cuts it") {
    text::GameOptions o = options(32);
    o.details = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("dia", out));
    World& world = game->world_for_test();
    ConflictSystem& cs = *game->conflicts_for_test();
    REQUIRE(cs.enabled());
    const std::vector<HouseFood> houses = game->food()->houses(world, cs.settlement());
    REQUIRE(houses.size() >= 4);
    const PersonId h0 = houses[0].house;
    const PersonId h1 = houses[1].house;
    const PersonId h2 = houses[2].house;
    const PersonId h3 = houses[3].house;
    using namespace conflict_code;
    const auto close_as = [&](std::uint8_t cause, PersonId a, PersonId b, std::uint8_t outcome) {
        const std::uint32_t id = cs.open_test_house_conflict(world, cause, a, b, 3, true);
        REQUIRE(id != 0);
        REQUIRE(cs.close_test_conflict(world, id, outcome));
    };
    close_as(kCauseInsults, h1, h2, kBreak);
    close_as(kCauseWork, h0, h3, kShunning);
    close_as(kCauseBorders, h3, h0, kShunning);
    REQUIRE(cs.warn_test(world, h1, h2));
    REQUIRE(cs.warn_test(world, h0, h3));
    const auto count = [](const std::string& text, const std::string& what) {
        std::size_t n = 0;
        for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1)) ++n;
        return n;
    };
    std::vector<std::string> news;
    for (const Event& e : game->world().events().events()) {
        if (e.kind == event_kind::kLeaveWarning) news.push_back(game->conflict_line_for_test(e));
    }
    REQUIRE(news.size() == 2);
    for (const std::string& line : news) {
        CHECK_MESSAGE(line.rfind("En la casa de ", 0) == 0, line);  // never «En casa de la casa de» (Iria §18.10)
        CHECK_MESSAGE(line.find(" hablan de irse a Alto do Castro: con la casa de ") != std::string::npos, line);
        CHECK_MESSAGE(line.find(" ya no hay quien viva.") != std::string::npos, line);
    }
    std::ostringstream before;
    REQUIRE(game->execute("gente", before));
    CHECK_MESSAGE(count(before.str(), "habla de irse") == 2, before.str());
    // P944: a peace of h0 and h3 cuts theirs; nothing is said of it but the peace.
    close_as(kCauseTrespass, h3, h0, kAgreement);
    REQUIRE(cs.leave_warnings().size() == 1);
    std::string cut_line = "none";
    for (const Event& e : game->world().events().events()) {
        if (e.kind == event_kind::kLeaveWarning && conflict_value::warning_phase(e.value) == conflict_value::kWarnPeace) {
            cut_line = game->conflict_line_for_test(e);
        }
    }
    CHECK(cut_line.empty());
    std::ostringstream after;
    REQUIRE(game->execute("gente", after));
    CHECK_MESSAGE(count(after.str(), "habla de irse") == 1, after.str());
    // The eve of the assembly: «(habla de irse)» in its table, as «(apartada)».
    std::ostringstream eve;
    REQUIRE(game->execute("seguir", eve));
    REQUIRE(cs.leave_warnings().size() == 1);  // «seguir» stops on the eve, before the season ends it
    CHECK_MESSAGE(eve.str().find("(habla de irse)") != std::string::npos, eve.str());
    // The leaving at the end of the warning, with the line of «se va» (§18.4.4).
    {
        const LeaveWarning w = cs.leave_warnings().front();
        REQUIRE(cs.end_warning_test(world, w.members.front(), true));
        const Event& left = game->world().events().events().back();
        REQUIRE(left.kind != event_kind::kLeaveWarning);  // the moves come after it
        std::string line;
        for (const Event& e : game->world().events().events()) {
            if (e.kind == event_kind::kLeaveWarning && conflict_value::warning_phase(e.value) == conflict_value::kWarnLeft) {
                line = game->conflict_line_for_test(e);
            }
        }
        CHECK_MESSAGE(line.find(" se van a Alto do Castro, con los suyos: con la casa de ") != std::string::npos, line);
        CHECK_MESSAGE(line.find(" ya no se hablaban, y no quieren seguir aquí.") != std::string::npos, line);
    }
}

TEST_CASE("QA 1 of 3b (QC8): seed 8 keeps its house the first year; seed 1 without three fights of a pair") {
    std::string error;
    {
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(8), error);
        REQUIRE_MESSAGE(game != nullptr, error);
        const std::string output = play(*game, std::vector<std::string_view>(4, "seguir"));
        CHECK(output.find(" se van a ") == std::string::npos);
    }
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(1), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string output = play(*game, std::vector<std::string_view>(12, "seguir"));
    // «Lo de la casa de A y la casa de B acabó a golpes»: by pair, either order.
    std::vector<std::pair<std::string, std::string>> fights;
    for (std::size_t at = output.find(" acabó a golpes"); at != std::string::npos; at = output.find(" acabó a golpes", at + 1)) {
        const std::size_t start = output.rfind("Lo de ", at);
        if (start == std::string::npos) continue;
        const std::string pair = output.substr(start + 6, at - start - 6);
        const std::size_t y = pair.find(" y ");
        if (y == std::string::npos) continue;
        std::string a = pair.substr(0, y);
        std::string b = pair.substr(y + 3);
        if (b < a) std::swap(a, b);
        fights.emplace_back(a, b);
    }
    for (const auto& f : fights) CHECK_MESSAGE(std::count(fights.begin(), fights.end(), f) < 3, f.first << " y " << f.second);
    // C9: whoever heads the house that offends is not «X, de la casa de X».
    for (std::size_t at = output.find(" ofendió a "); at != std::string::npos; at = output.find(" ofendió a ", at + 1)) {
        const std::size_t start = output.rfind("En ", at);
        if (start == std::string::npos) continue;
        std::vector<std::string> parts;
        const std::string seg = output.substr(start, at - start);
        for (std::size_t from = 0;;) {
            const std::size_t comma = seg.find(", ", from);
            parts.push_back(seg.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
            if (comma == std::string::npos) break;
            from = comma + 2;
        }
        if (parts.size() == 3 && parts[2].rfind("de la casa de ", 0) == 0) CHECK(parts[2].substr(14) != parts[1]);
    }
}

// P1326: the gate, the herd's guard and the refuge do not count yet: not in «plan» nor «papel»
// (with --pruebas, shown «(sin efecto aún)»).
TEST_CASE("Calidad 0082 (P1326): the roles without effect are not shown in plan nor papel") {
    for (const bool details : {false, true}) {
        text::GameOptions o = options(42);
        o.founding.neighbours = true;
        o.details = details;
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        const std::string plan = play(*game, {"plan"});
        REQUIRE(plan.find("EL PLAN SI VIENEN") != std::string::npos);
        CHECK(plan.find("Vigías:") != std::string::npos);
        CHECK((plan.find("  Puerta:") != std::string::npos) == details);
        CHECK((plan.find("  Refugio:") != std::string::npos) == details);
        CHECK((plan.find("  Guarda del ganado:") != std::string::npos) == details);
        CHECK((plan.find("(sin efecto aún)") != std::string::npos) == details);
        CHECK(plan.find("aún no cuenta") == std::string::npos);
        CHECK((plan.find("|puerta|") != std::string::npos) == details);
        const PersonId someone = game->world().people().living().back();
        const std::string role = play(*game, {"papel " + std::to_string(someone) + " puerta"});
        CHECK((role.find("Los papeles: salen, vigia, cura, avisa, encabeza;") != std::string::npos) == !details);
    }
}

// P1300: in Una vida, «seguir» at night is «dormir»; «Has comido bien» is not said two nights running,
// and the evening of nothing is not summed up («Velada: …, sin novedad.»).
TEST_CASE("Calidad 0082 (P1300): at night «seguir» sleeps, and the night says only what changes") {
    text::GameOptions o = options(42);
    o.founding.mode = play_mode::kLife;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("elegir 1", out));
    std::size_t nights = 0;
    std::size_t ate_well = 0;
    for (int d = 0; d < 20 && game->led() != kNobody; ++d) {
        for (int k = 0; k < 8 && game->living_slot() < agenda_code::kSlots; ++k) REQUIRE(game->execute("seguir", out));
        if (game->living_slot() < agenda_code::kSlots) continue;
        const std::int64_t day = game->world().days_elapsed();
        ++nights;
        ate_well += game->last_view().text.find("Has comido bien.") != std::string::npos ? 1U : 0U;
        std::ostringstream night;
        REQUIRE(game->execute("seguir", night));
        CHECK(night.str().find("Ya es de noche") == std::string::npos);
        CHECK(game->world().days_elapsed() == day + 1);  // the day closed, as with «dormir»
        CHECK(game->living_slot() < agenda_code::kSlots);
    }
    const std::string said = out.str();
    std::size_t evening_nothing = 0;
    for (std::size_t at = said.find("  Velada: "); at != std::string::npos; at = said.find("  Velada: ", at + 1)) {
        evening_nothing += said.substr(at, said.find('\n', at) - at).ends_with(", sin novedad.") ? 1U : 0U;
    }
    CHECK(evening_nothing == 0);
    MESSAGE("nights " << nights << ", «Has comido bien» " << ate_well);
    CHECK(nights >= 15);
    CHECK(ate_well < nights);  // not every night
}

TEST_CASE("QA 1 of 3b (Iria §18.7.3): in Una vida the insult at a feast says «tú»") {
    text::GameOptions o = options(1);
    o.founding.mode = play_mode::kLife;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("elegir 1", out));
    for (int d = 0; d < 2; ++d) {  // «quién eres» is an order: she is hers from the next day
        for (const char* c : {"seguir", "seguir", "seguir", "seguir", "dormir", "dormir"}) REQUIRE(game->execute(c, out));
    }
    World& world = game->world_for_test();
    ConflictSystem& cs = *game->conflicts_for_test();
    REQUIRE(cs.enabled());
    const PersonId me = game->led();
    REQUIRE(me != kNobody);
    PersonId mine = kNobody;
    PersonId other = kNobody;
    PersonId stranger = kNobody;  // someone of the other house who does not head it
    for (const HouseFood& h : game->food()->houses(world, cs.settlement())) {
        if (std::find(h.members.begin(), h.members.end(), me) != h.members.end()) {
            mine = h.house;
        } else if (other == kNobody && h.members.size() >= 3) {
            other = h.house;
            for (const PersonId m : h.members) {
                const Person* p = world.people().find(m);
                if (p != nullptr && p->sex == Sex::Female) stranger = m;
            }
        }
    }
    REQUIRE(mine != kNobody);
    REQUIRE(other != kNobody);
    REQUIRE(stranger != kNobody);
    const auto opening = [&](std::uint32_t id) {
        for (const Event& e : game->world().events().events()) {
            if (e.kind == event_kind::kConflictOpened && conflict_value::id_of(e.value) == id) return game->conflict_line_for_test(e);
        }
        return std::string();
    };
    using namespace conflict_code;
    // She offends: the other house does not let it pass.
    const std::uint32_t offended = cs.open_test_house_conflict(world, kCauseInsults, other, mine, 2, true, me, stranger);
    REQUIRE(offended != 0);
    const std::string line = opening(offended);
    CHECK_MESSAGE(line.rfind("En ", 0) == 0, line);
    CHECK_MESSAGE(line.find(", ofendiste a ") != std::string::npos, line);
    CHECK(line.find("; la casa de ") != std::string::npos);
    CHECK(line.find(" no lo deja pasar.") != std::string::npos);
    REQUIRE(cs.close_test_conflict(world, offended, kFadeAway));
    // She is offended, by someone who does not head the other house.
    const std::uint32_t hurt = cs.open_test_house_conflict(world, kCauseInsults, mine, other, 2, true, stranger, me);
    REQUIRE(hurt != 0);
    const std::string line2 = opening(hurt);
    CHECK_MESSAGE(line2.find(", de la casa de ") != std::string::npos, line2);
    CHECK_MESSAGE(line2.find(", te ofendió; tu casa no lo deja pasar.") != std::string::npos, line2);
}

TEST_CASE("QA 1 of 3b (C1, C13): Una vida tells the conflicts of her house at night, and the assembly without «soltar»") {
    text::GameOptions o = options(1);
    o.founding.mode = play_mode::kLife;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::vector<std::string_view> commands = {"elegir 1"};  // Camalus, Uxía's C1
    for (int d = 0; d < 200; ++d) commands.insert(commands.end(), {"seguir", "seguir", "seguir", "seguir", "dormir", "dormir"});
    const std::string output = play(*game, commands);
    // A line of a conflict of her house, with «tu casa».
    bool ours = false;
    for (const char* line : {"Tu casa se queja a ", " a tu casa: ", " y tu casa ", "Tu casa no deja pasar", " a tu casa, y quedaron en paz"}) {
        ours = ours || output.find(line) != std::string::npos;
    }
    CHECK(ours);
    // A fight of her house cuts the time (P806).
    if (output.find(" y tu casa acabó a golpes") != std::string::npos) {
        CHECK(output.find("(Se corta el tiempo: tu casa ha acabado a golpes con otra.)") != std::string::npos);
    }
    CHECK(output.find("Mañana hay asamblea; tu casa vota con su cabeza.") != std::string::npos);
    CHECK(output.find("si quieres proponer algo, «soltar»") == std::string::npos);
}

// QA 1 of M2 (Q3): every phrase of charla.json (the chats, the answers and the
// replies), filled as the player reads it, keeps no «{…}» gap, whatever the
// fact carries (a value of 0, small values, «contigo» or not).
TEST_CASE("QA 1 of M2 (Q3): no phrase of the chats keeps a gap after filling it") {
    text::GameOptions o = options(7);
    o.founding.mode = play_mode::kLife;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    REQUIRE(game->execute("elegir 1", out));
    for (const char* c : {"seguir", "seguir", "seguir", "seguir", "dormir", "dormir"}) REQUIRE(game->execute(c, out));
    const LifeSystem* life = game->life_for_test();
    REQUIRE(life != nullptr);
    REQUIRE(life->data().talk);
    const TalkData& talk = *life->data().talk;
    std::vector<PersonId> people;
    for (const PersonId id : game->world().people().living()) {
        if (id != game->led()) people.push_back(id);
    }
    REQUIRE(people.size() >= 2);
    std::size_t phrases = 0;
    const auto check = [&](const LifeSystem::TalkLine& line, const std::string& text) {
        const std::string filled = game->talk_fill_for_test(line, text);
        ++phrases;
        CHECK_MESSAGE(filled.find('{') == std::string::npos, text << " -> " << filled);
        CHECK_MESSAGE(filled.find('}') == std::string::npos, text << " -> " << filled);
    };
    for (std::size_t t = 0; t < talk.templates.size(); ++t) {
        const TalkTemplate& tm = talk.templates[t];
        for (const std::int64_t value : {std::int64_t{0}, std::int64_t{1}, std::int64_t{3}}) {
            for (const bool with_you : {false, true}) {
                LifeSystem::TalkLine line;
                line.who = people[0];
                line.topic = tm.topic;
                line.tmpl = static_cast<std::uint8_t>(t);
                line.fact.source = tm.source;
                line.fact.tmpl = static_cast<std::uint8_t>(t);
                line.fact.with_you = with_you;
                line.fact.about = people[1];
                line.fact.house = people[1];
                line.fact.other = people[0];
                line.fact.value = value;
                line.fact.day = game->world().days_elapsed() - 1;
                for (const TalkText& x : tm.texts) check(line, x.text);
                for (const TalkAnswer& a : talk.answers_of(tm.topic, static_cast<std::uint8_t>(t), with_you)) {  // P1289
                    for (const TalkText& x : a.texts) check(line, x.text);
                    for (const TalkReply& r : a.replies) {
                        for (const std::string& x : r.texts) check(line, x);
                    }
                }
            }
        }
    }
    // P957: the evening of who lent a hand, told the day after: «Ayer estuve…», with no gap.
    for (const std::string& x : talk.rhythm.evening_work) {
        LifeSystem::TalkLine line;
        line.who = people[0];
        line.topic = talk_topic::kWork;
        line.helped = true;
        line.evening = true;
        line.fact.source = talk_source::kTaskDone;
        line.fact.about = people[1];
        line.fact.house = people[1];
        line.fact.value = 1;
        line.fact.day = game->world().days_elapsed() - 1;
        check(line, x);
        const std::string filled = game->talk_fill_for_test(line, x);
        CHECK_MESSAGE((filled.rfind("Ayer estuve en la obra de ", 0) == 0 || filled.rfind("El otro día estuve en la obra de ", 0) == 0), filled);
    }
    CHECK_FALSE(talk.rhythm.evening_work.empty());
    MESSAGE("phrases filled: " << phrases);
    CHECK(phrases > 1000);
}

// QA 1 of M2 (Q1, Q2), as Uxía played them: saying yes to mind a child, and a
// long list of facts, must let the day be prepared and the game be saved and loaded.
TEST_CASE("QA 1 of M2 (Q1, Q2): a promise to mind a child and long lists still prepare the day and load") {
    for (const auto& [seed, card, days] : {std::tuple{7, "elegir 1", "dias 105"}, std::tuple{42, "elegir 3", "dias 103"}}) {
        text::GameOptions o = options(static_cast<std::uint64_t>(seed));
        o.founding.mode = play_mode::kLife;
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::ostringstream out;
        game->intro(out);
        for (const char* c : {card, days, "seguir", "dormir", "responder 1 1", "seguir", "dormir", "seguir", "dormir"}) {
            REQUIRE(game->execute(c, out));
        }
        INFO("seed " << seed);
        CHECK(out.str().find("No puedo preparar el día") == std::string::npos);
        const std::vector<std::byte> bytes = game->save();
        const std::unique_ptr<text::TextGame> loaded = text::TextGame::load(o, bytes, error);
        REQUIRE_MESSAGE(loaded != nullptr, error);
        CHECK(loaded->world().state_hash() == game->world().state_hash());
    }
}

// QA 2 of M2 (Q2-1, Q2-7, Q2-11): `sabes` keeps today's promises until their slot ends, a
// visit is written with the gender of whom she visits, and a quoted phrase gets no second stop.
TEST_CASE("QA 2 of M2 (Q2-1, Q2-7, Q2-11): today's promises in sabes, «ir a verla» and no «.».»") {
    std::size_t today_listed = 0, visits_one = 0;
    for (const auto& [seed, card] : {std::tuple{7, "elegir 1"}, std::tuple{3, "elegir 1"}, std::tuple{11, "elegir 2"}}) {
        text::GameOptions o = options(static_cast<std::uint64_t>(seed));
        o.founding.mode = play_mode::kLife;
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::ostringstream all;
        game->intro(all);
        REQUIRE(game->execute(card, all));
        REQUIRE(game->execute("dias 100", all));
        bool due_tomorrow = false;
        for (int d = 0; d < 40; ++d) {
            INFO("seed " << seed << ", day " << d);
            std::ostringstream morning;
            REQUIRE(game->execute("sabes", morning));
            // Q2-1: a promise for the afternoon or the evening made yesterday is still there.
            if (due_tomorrow) {
                CHECK(morning.str().find(", hoy por la") != std::string::npos);
                today_listed += morning.str().find(", hoy por la") != std::string::npos ? 1U : 0U;
            }
            // Up to the night (a chat that cuts stops «seguir»; at night it only says so).
            for (const char* c : {"seguir", "seguir", "seguir", "seguir", "seguir", "seguir", "responder 1 1", "responder 2 1",
                                  "responder 3 1"}) {
                // P1300: at night «seguir» would sleep: only up to the night.
                if (std::string_view(c) == "seguir" && game->living_slot() >= agenda_code::kSlots) continue;
                REQUIRE(game->execute(c, all));
            }
            std::ostringstream night;
            REQUIRE(game->execute("sabes", night));
            const std::string known = night.str();
            due_tomorrow = known.find("mañana por la tarde") != std::string::npos || known.find("mañana por la noche") != std::string::npos;
            // Q2-11: «ir a verla» / «ir a verlo» by whom she visits.
            const LifeSystem* life = game->life_for_test();
            REQUIRE(life != nullptr);
            for (const LifeSystem::Promise& p : life->promises()) {
                if (p.kind != promise_kind::kVisit || p.visit_words != visit_words::kOne || p.visit == kNobody) continue;
                const bool female = game->world().people().all()[p.visit - 1].sex == Sex::Female;
                CHECK_MESSAGE(known.find(female ? "ir a verla" : "ir a verlo,") != std::string::npos, known);
                ++visits_one;
            }
            all << morning.str() << known;
            REQUIRE(game->execute("dormir", all));
        }
        // Q2-7: a quoted phrase ends in its own stop.
        const std::string text = all.str();
        for (const char* bad : {".».", "?».", "!»."}) CHECK_MESSAGE(text.find(bad) == std::string::npos, bad);
    }
    MESSAGE("today's promises listed in the morning: " << today_listed << "; visits to one person: " << visits_one);
    CHECK(today_listed > 0);
}

// ---- QA 1 of the mountain, remate (P1025, P1026, QM21; monte.md §10.18-§10.19) ----

TEST_CASE("QA 1 of the mountain: the windy eve and the fire's cuts in Iria's words, the neighbours named once") {
    text::GameOptions o = options(30);
    o.founding.sites = false;  // the story of this seed was found before colocar (P1487), which it does not check
    o.founding.neighbours = true;
    o.founding.conflicts = true;
    o.details = true;  // the «fuego» hook of the demo monte_viento.txt
    std::string error;
    const auto run = [&](const char* factor) {
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        // «dia» stops on each assembly's eve (QA 0082, 7) and the theft of the night of 3 November stops
        // the third (W15, ADR 0063 §16.2.4): on to 29 January.
        return play(*game, {"dia 315", "dia 223", "dia 130", "seguir", "dia 40", "quemar monte", "seguir", "monte", factor, "quemar monte mañana", "seguir",
                            "cuentas"});
    };
    // Seed 30: the order waits for a good day; the windy eve cuts and says what happens if nothing is done.
    const std::string one = run("fuego 8");
    CHECK(one.find("(Se corta el tiempo tras 4 días: mañana viene viento: el monte del castro espera a un día sin viento.)") !=
          std::string::npos);
    CHECK(one.find("Mañana viene viento: no es día de quemar; el monte del castro espera a un día sin viento.") != std::string::npos);
    // One place reached: the cut names it, Alto do Castro by its name (never «el castro viejo» in the parte).
    CHECK(one.find("(Se corta el tiempo tras 1 día: el fuego de la quema ha pasado al monte de los de Alto do Castro.)") !=
          std::string::npos);
    CHECK(one.find("los del castro viejo") == std::string::npos);
    // «cuentas» gives each neighbour's castro as the mountain names it (QM21).
    CHECK(one.find("alto_do_castro (Alto do Castro) («") != std::string::npos);
    CHECK(one.find("meira (Meira) («los de abajo»)") != std::string::npos);
    // More than one place (a roof and the neighbour): the general cut; the parte tells each.
    const std::string many = run("fuego 20");
    CHECK(many.find("(Se corta el tiempo tras 1 día: el fuego de la quema se ha escapado.)") != std::string::npos);
    CHECK(many.find("Una chispa prendió la cubierta de la casa de Nicer.") != std::string::npos);
    CHECK(many.find("La quema que mandaste se salió de vuestro monte: pierdes prestigio") != std::string::npos);
    // 60 (techo_pasivo, P1303) - 5; no stores for the winter (cause 11): nobody proposed the 106 or the 102 (P1329).
    CHECK(many.find("Prestigio: 55") != std::string::npos);
}

// ---- Stage 4b of C1, the text (ADR 0063 §16.2.4, §19.2) ----

TEST_CASE("Stage 4b text: a theft stops the time once (W15), the party is told and the plan marks its defaults") {
    text::GameOptions o = options(42);
    o.founding.sites = false;  // the story of this seed was found before colocar (P1487), which it does not check
    o.founding.neighbours = true;  // as galsim_texto without --sin-vecinos
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    // Seed 42: the night of 13 April the people of the north take the cow of Vecius's house.
    const std::string before = play(*game, {"plan", "papel 7 cura", "seguir hasta aviso"});
    CHECK(before.find("(por defecto)") != std::string::npos);
    CHECK(before.find("Quien cura: Comea (por defecto)") != std::string::npos);
    CHECK(before.find("(Se corta el tiempo tras 24 días: esta noche se han llevado ganado.)") != std::string::npos);
    // 0085 (P1413): what the dawn will show, not who it was: that night it rains.
    CHECK(before.find("Esta noche, sin que nadie lo oiga, se llevan la vaca de la casa de Vecius; al alba, con la lluvia, no habrá huellas que seguir.") !=
          std::string::npos);
    // P1479 (Iria §21.19.6): the stop in the present, as the parte.
    CHECK(before.find("ROBO DE ESTA NOCHE · La casa de Vecius · la vaca · nadie lo oye; al alba: la lluvia borra las huellas") != std::string::npos);
    CHECK(before.find("ROBO DE ANOCHE") == std::string::npos);
    CHECK(game->stats().theft_stops == 1);
    // The stop: tomorrow's orders 802 and 803. 0085: nobody knows they are from
    // far away, so «hablar» is taken too (with the far ones, the leader decides).
    const std::string orders = play(*game, {"encuentro hablar", "perseguir ya", "encuentro asustar"});
    CHECK(orders.find("Con los del norte no se habla: son de lejos.") == std::string::npos);
    std::size_t sent = 0;
    for (const ScriptedOrder& r : game->recorded()) {
        sent += r.kind == order_kind::kChase || r.kind == order_kind::kEncounter ? 1U : 0U;
    }
    CHECK(sent == 3);
    const std::string after = play(*game, {"dia", "plan"});
    // P1091-P1092: Reburrus [7] cures and stays; Vecius, of the house robbed, leads by default
    // (with P1399 c, nobody born following you, Boutius went alone with him; since the data of
    // P1632-P1637 the world of the founding differs and Camalus [72] goes too).
    CHECK(after.find("Vecius salió tras ellos con Boutius [59] y Camalus [72].") != std::string::npos);
    CHECK(after.find("Quien cura: Reburrus [7]\n") != std::string::npos);  // given by the player: no «(por defecto)»
    CHECK(game->stats().theft_stops == 1);
}

TEST_CASE("Stage 4b text: without the neighbours nothing stops and the commands say why") {
    const std::unique_ptr<text::TextGame> game = [] {
        std::string error;
        auto g = text::TextGame::create(options(42), error);
        REQUIRE_MESSAGE(g != nullptr, error);
        return g;
    }();
    const std::string out = play(*game, {"seguir hasta aviso", "postura atentos", "plan"});
    CHECK(out.find("esta noche se han llevado ganado") == std::string::npos);
    CHECK(out.find("Sin los vecinos no hay robos que perseguir") != std::string::npos);
    CHECK(game->stats().theft_stops == 0);
}

// ---- Roi's answer to the text of 4b (ADR 0063 §19.3, P1081, P1082, P1084) ----

TEST_CASE("Stage 4b text (P1084): a theft nobody can go after stops only «seguir», without the chase") {
    // Seed 42: the night of 13 April, the cow of Vecius's house. Every man of
    // the castro lame: nobody can go after them (a forced «dejar»).
    const auto lame_game = [] {
        text::GameOptions o = options(42);
        o.founding.neighbours = true;
        std::string error;
        std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        World& world = game->world_for_test();
        const SettlementId castro = game->conflicts_for_test()->settlement();
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            if (p.home == castro && p.sex == Sex::Male) game->needs_for_test()->add_sequel_for_test(id, war_code::kLame);
        }
        return game;
    };
    const std::unique_ptr<text::TextGame> followed = lame_game();
    const std::string out = play(*followed, {"seguir hasta aviso"});
    CHECK(out.find("(Se corta el tiempo tras 24 días: esta noche se han llevado ganado.)") != std::string::npos);
    CHECK(out.find("ROBO DE ESTA NOCHE · La casa de Vecius · la vaca") != std::string::npos);
    CHECK(out.find("  No hay dos que puedan ir tras ellos. Nadie sale; la casa de Vecius lo reclamará.") != std::string::npos);
    CHECK(out.find("  Para la próxima: postura atentos|peligro | papel <persona> vigia") != std::string::npos);
    CHECK(out.find("perseguir ya") == std::string::npos);
    CHECK(out.find("encuentro pelear") == std::string::npos);
    CHECK(followed->stats().theft_stops == 1);
    // «dia N» does not stop there: nothing to decide for tomorrow.
    const std::unique_ptr<text::TextGame> days = lame_game();
    const std::string stepped = play(*days, {"dia 30"});
    CHECK(stepped.find("esta noche se han llevado ganado") == std::string::npos);
    CHECK(stepped.find("\nROBO DE ") == std::string::npos);
    CHECK(days->stats().theft_stops == 0);
    CHECK(days->world().days_elapsed() == followed->world().days_elapsed() + 6);
}

TEST_CASE("QA 3 of the theft (P1476): two thefts the same night, one stop and the theft by its number") {
    text::GameOptions o = options(5);
    o.founding.neighbours = true;
    o.details = true;  // «robo-forzado» (twice the same day: two thefts that night)
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string night = play(*game, {"robo-forzado Mearus", "robo-forzado 33", "dia"});
    REQUIRE(night.find("ESTA NOCHE, DOS ROBOS") != std::string::npos);
    CHECK(night.find("ESTA NOCHE, DOS ROBOS", night.find("ESTA NOCHE, DOS ROBOS") + 1) == std::string::npos);
    CHECK(night.find("ROBO 1 · La casa de Mearus") != std::string::npos);
    CHECK(night.find("ROBO 2 · La casa de Medamus [33]") != std::string::npos);
    CHECK(night.find("perseguir 2 ya | perseguir 2 juntar <n>") != std::string::npos);
    CHECK(game->stats().theft_stops == 2);  // W15: one per theft of the joint stop
    const auto pending = [&]() {
        std::vector<Order> found;
        for (const Order& order : game->world().orders().all()) {
            if (order.kind == order_kind::kChase && order.status == OrderStatus::kPending) found.push_back(order);
        }
        return found;
    };
    // Without the number, nothing is sent (never the other theft).
    const std::string missing = play(*game, {"perseguir dejar", "perseguir Medamus dejar", "perseguir 9 ya"});
    CHECK(missing.find("Esta noche hay dos robos; di cuál con su número: perseguir 1 dejar (la casa de Mearus) · perseguir 2 dejar (la casa de Medamus [33])") !=
          std::string::npos);
    CHECK(missing.find("«Medamus» no es el número de ningún robo de esta noche.") != std::string::npos);
    CHECK(missing.find("Esta noche no hay ningún robo con el número 9.") != std::string::npos);
    CHECK(pending().empty());
    const std::string said = play(*game, {"perseguir 2 dejar", "perseguir 1 ya"});
    CHECK(said.find("Nadie saldrá tras los que robaron a la casa de Medamus [33]: esa casa lo reclamará.") != std::string::npos);
    CHECK(said.find("Salen tras los que robaron a la casa de Mearus al alba") != std::string::npos);
    const std::vector<Order> orders = pending();
    REQUIRE(orders.size() == 2);
    REQUIRE(game->conflicts_for_test()->theft_case(2) != nullptr);
    CHECK(orders[0].target == game->conflicts_for_test()->theft_case(2)->house);
    CHECK(orders[0].params[0] == chase_code::kLeave);
    CHECK(orders[1].params[0] == chase_code::kNow);
    const std::string next = play(*game, {"dia"});
    CHECK(next.find("tras los que robaron a la casa de Mearus.") != std::string::npos);
}

TEST_CASE("Stage 4b text (P1081): in Una vida, «hacer» in the slots of the party is answered") {
    text::GameOptions o = options(42);
    o.founding.mode = play_mode::kLife;
    o.founding.neighbours = true;
    // A history of before colocar's QA 6 (P1614 moves the founding and the rain of the trail): the first free solar.
    o.founding.sites = false;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    // Reburrus [7] leads the party of the morning of 14 April.
    const std::string out = play(*game, {"llevar 7", "dias 24", "hacer construir", "descansar"});
    // He leads: the stop of P1100 says it at dawn, instead of «sales tras ellos con …» (Iria §20.11.10).
    CHECK(out.find("ROBO DE ANOCHE · La casa de Vecius · la vaca · nadie lo oyó; al alba: la lluvia borra las huellas") != std::string::npos);  // 0085, QA 2 (11)
    CHECK(out.find("Anoche los del norte se llevaron la vaca de la casa de Vecius: sales tras ellos") == std::string::npos);
    const std::string said = "Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa.";
    const std::size_t first = out.find(said);
    CHECK(first != std::string::npos);
    CHECK(out.find(said, first + 1) != std::string::npos);  // «descansar» too
}

TEST_CASE("Stage 4b text (P1082): «eran más» reads the log and says the same after loading") {
    // Seed 9: the theft of 22 March; a party of two that lets them go.
    text::GameOptions o = options(9);
    o.founding.neighbours = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream sink;
    for (int i = 0; i < 40 && game->stats().theft_stops == 0; ++i) REQUIRE(game->execute("seguir hasta aviso", sink));
    REQUIRE(game->stats().theft_stops == 1);
    // P1399 c) (the founding trust cap) moves the draws: «juntar 2» now arrives late; «ya» goes with two.
    REQUIRE(game->execute("perseguir ya", sink));
    REQUIRE(game->execute("encuentro dejar", sink));
    const std::vector<std::byte> bytes = game->save();
    const std::unique_ptr<text::TextGame> resumed = text::TextGame::load(o, bytes, error);
    REQUIRE_MESSAGE(resumed != nullptr, error);
    const std::string straight = play(*game, {"dia"});
    const std::string loaded = play(*resumed, {"dia"});
    // P1474 (Iria §21.19.2): they stood in front of them, so who they were.
    const std::string line = "Veroblius salió tras ellos con Triteus. Alcanzaron a los de abajo, pero eran más; Veroblius mandó volver.";
    CHECK(straight.find(line) != std::string::npos);
    CHECK(loaded.find(line) != std::string::npos);
    CHECK(game->world().state_hash() == resumed->world().state_hash());
}

TEST_CASE("Stage 4b text (Iria §19.4.1): in Una vida a theft nobody heard is told at dawn, not in its night") {
    text::GameOptions o = options(42);
    o.founding.sites = false;  // the story of this seed was found before colocar (P1487), which it does not check
    o.founding.mode = play_mode::kLife;
    o.founding.neighbours = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    // Comea [51] does not go with the party of 14 April.
    const std::string out = play(*game, {"llevar 51", "dias 23", "seguir", "seguir", "seguir", "dormir"});
    const std::size_t dawn = out.find("— Mañana · 14 de abril de 300 a. C.");
    REQUIRE(dawn != std::string::npos);
    CHECK(out.find("Vecius") > dawn);  // neither the theft nor «Atentos sola» in the night of 13 April
    CHECK(out.find("Al alba, a la casa de Vecius le falta la vaca; llovió de madrugada: no hay huellas que seguir.", dawn) !=
          std::string::npos);  // 0085 (P1413; Iria, conflictos.md §17.12)
}

// ---- QA 1 of the 4b in the text (ADR 0063 §20; P1091-P1102) ----

TEST_CASE("QA 1 of 4b (PT1, P1098): the lines of the war are never cut by «… y N más»") {
    // Seed 1: the stop of 17 December 300, a long report.
    text::GameOptions o = options(1);
    o.founding.neighbours = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    // The stop of a long report (seed 1: 17 December 300, after months of «seguir»).
    std::string out;
    for (int i = 0; i < 14; ++i) {
        out = play(*game, {"seguir"});
        if (out.find("\nROBO DE ") != std::string::npos && out.find(" más («novedades» las da todas).\n") != std::string::npos) break;
    }
    const std::size_t cut = out.find(" más («novedades» las da todas).\n");
    REQUIRE(cut != std::string::npos);  // a long report, cut
    REQUIRE(out.find("\nROBO DE ") != std::string::npos);
    // The theft of tonight and the other lines of the war before the cut line, not hidden in it.
    const std::size_t theft = out.find("Esta noche, sin que nadie lo oiga, se llevan");
    CHECK(theft != std::string::npos);
    CHECK(theft < cut);
    // P1297: every line of the war (block 1) is shown, above the cut (only block 4 is cut).
    std::size_t grave = 0;
    for (const text::TextGame::NewsLine& n : game->last_report().news) {
        if (!n.kept) continue;
        // P1607: a theft's story is one entry, its steps on lines of their own.
        grave += 1 + static_cast<std::size_t>(std::count(n.text.begin(), n.text.end(), '\n'));
        CHECK(n.shown);
        const std::size_t at = out.find(n.text);
        CHECK(at != std::string::npos);
        CHECK(at < cut);
    }
    CHECK(grave > 1);
}

TEST_CASE("QA 1 of 4b (VL1, P1097): the complaints for watching, the first one whole and then every 28 days") {
    text::GameOptions o = options(42);
    o.founding.neighbours = true;
    o.founding.trade = false;  // the thefts of this seed as before the barter (the conflicts draw with the log's index)
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    // Past the theft of 13 April (seed 42), then «Atentos» for 10 weeks and more. Alluquius
    // leads (calidad 0082: with grinding as strength work the default leader's chase ends in
    // another theft and the complaints never come).
    // P1399 c) moves the draws again: an errand on the first day keeps the spring without thefts.
    (void)play(*game, {"papel 18 encabeza", "encargo 43 explorar monte 3", "seguir hasta aviso", "dia", "postura atentos"});
    const std::string said = play(*game, {"postura"});
    // P1190 (Iria, 20-12): said during «Atentos sola», free until its term, then the player's.
    CHECK(said.find("Postura: Atentos (se puso sola por el robo, no cuesta confianza; hasta el 29 de mayo de 300 a. C., y después sigue porque lo dices tú).") !=
          std::string::npos);
    const std::string again = play(*game, {"postura atentos"});
    CHECK(again.find("Ya está dicho: Atentos seguirá después del 29 de mayo de 300 a. C., porque lo dices tú.") != std::string::npos);
    std::string out;
    for (int i = 0; i < 6; ++i) out += play(*game, {"seguir"});
    const std::int64_t days = game->world().days_elapsed();
    CHECK(count_of(out, "Las casas empiezan a quejarse: llevan treinta días velando sin que pase nada.") == 1);
    const std::size_t later = count_of(out, "Siguen las quejas por velar sin motivo");
    CHECK(later >= 1);
    CHECK(static_cast<std::int64_t>(later) <= days / 28);  // at most one every 28 days
    CHECK(out.find("velar sin motivo: −") != std::string::npos);  // the close of spring
    const std::string stance = play(*game, {"postura"});
    CHECK(stance.find("Atentos (la pusiste tú; ") != std::string::npos);
    CHECK(stance.find(" por casa, y −1 más cada siete días)") != std::string::npos);
}

TEST_CASE("QA 1 of 4b (Q12, Q13, P1093): the last role said is the one told, and the «no» that applies") {
    text::GameOptions o = options(42);
    o.founding.neighbours = true;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string out = play(*game, {"papel 7 vigia", "papel 7 cura"});
    CHECK(out.find("Reburrus [7] deja de ser vigía: ahora es quien cura.") != std::string::npos);
    PersonId woman = kNobody;
    for (const PersonId id : game->world().people().living()) {
        const Person& p = game->world().people().all()[id - 1];
        if (woman == kNobody && p.sex == Sex::Female && p.home == game->conflicts_for_test()->settlement() &&
            People::age_years(p, game->world().days_elapsed()) >= 20) {
            woman = id;
        }
    }
    REQUIRE(woman != kNobody);
    const std::string women = play(*game, {"papel " + std::to_string(woman) + " salen"});
    CHECK(women.find("a una mujer solo si lo pide.") != std::string::npos);
    CHECK(women.find("cojea") == std::string::npos);
    const std::string next = play(*game, {"dia"});
    CHECK(next.find("será de los vigías") == std::string::npos);  // the first, replaced, is not told
    CHECK(next.find("Reburrus [7] será quien cure") != std::string::npos);
}

TEST_CASE("QA 1 of 4b (PR3, P1095): the stop says the step of the reach the chase draws with") {
    std::size_t stops = 0;
    for (std::uint64_t seed = 1; seed <= 120 && stops < 50; ++seed) {
        text::GameOptions o = options(seed);
        o.founding.neighbours = true;
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::string out;
        for (int i = 0; i < 12 && game->stats().theft_stops == 0; ++i) out = play(*game, {"seguir hasta aviso"});
        if (game->stats().theft_stops == 0 || out.find("Lo que arriesga cada opción:") == std::string::npos) continue;
        const ConflictSystem& cs = *game->conflicts_for_test();
        const Chase* chase = nullptr;
        for (const Chase& c : cs.chases()) {
            if (c.theft_day == game->world().days_elapsed() && c.can) chase = &c;
        }
        REQUIRE(chase != nullptr);
        const Chase now = cs.preview(game->world(), *chase, chase_code::kNow, 0);
        const Fixed reach = cs.reach_of(now);
        CHECK(out.find("  ya: " + text::TextGame::reach_words(reach) + ";") != std::string::npos);
        // The chase of tomorrow with «ya» has the same delay, so the core draws with this reach.
        (void)play(*game, {"perseguir ya", "dia"});
        bool found = false;
        for (const Event& e : game->world().events().between(game->world().days_elapsed(), game->world().days_elapsed())) {
            if (e.kind != event_kind::kChase || e.subject == 0) continue;
            found = true;
            CHECK(chase_code::chase_delay_of(e.value) == now.delay);
        }
        stops += found ? 1 : 0;
    }
    CHECK(stops >= 50);
}

TEST_CASE("QA 1 of 4b (UV1, P1099): Una vida tells her theft and her chase in second person, and nobody comes during it") {
    struct Case {
        std::uint64_t seed;
        const char* who;
        int days;
    };
    for (const Case& k : {Case{9, "Veroblius", 0}, Case{42, "39", 23}}) {
        text::GameOptions o = options(k.seed);
        o.founding.mode = play_mode::kLife;
        o.founding.neighbours = true;
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::vector<std::string> commands{std::string("llevar ") + k.who};
        if (k.days > 0) commands.push_back("dias " + std::to_string(k.days));
        for (int i = 0; i < 4; ++i) {
            for (const char* c : {"seguir", "seguir", "seguir", "dormir"}) commands.emplace_back(c);
        }
        const std::vector<std::string_view> views(commands.begin(), commands.end());
        const std::string out = play(*game, views);
        CHECK(out.find("quien encabeza") == std::string::npos);
        CHECK(out.find("tu casa") != std::string::npos);
        // «sales tras ellos», or «… junta gente para salir …; vas con ellos» (Iria, tablón 19-12).
        CHECK((out.find("tras ellos") != std::string::npos || out.find("; vas con ellos.") != std::string::npos));
        // Neither a chat nor a hand asked in a slot of the party.
        std::size_t at = 0;
        while ((at = out.find("Haces: perseguir", at)) != std::string::npos) {
            const std::size_t end = out.find("\n>", at);
            CHECK(out.substr(at, end - at).find("se te acerca") == std::string::npos);
            ++at;
        }
        CHECK(out.find("perseguir fuera; se te acerca") == std::string::npos);
        CHECK(out.find("juntar gente fuera; se te acerca") == std::string::npos);
    }
}

TEST_CASE("Text E2d: the loans in the report say what was lent and between whom; `deudas` lists the debts alive") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(31), error);
    REQUIRE_MESSAGE(game, error);
    std::vector<std::string_view> commands(8, "semana 40");
    const std::string out = play(*game, commands);
    // P1251 and §16.5 (Iria): grain or beans, never «deuda» nor interest in the report.
    CHECK(out.find("presta ") != std::string::npos);
    CHECK(out.find(" de grano a la casa de ") != std::string::npos);
    MESSAGE("kin words: " << (out.find(" es hermano") != std::string::npos || out.find("son hermano") != std::string::npos)
                          << ", repaid: " << (out.find("devuelve a la de ") != std::string::npos));
    CHECK(out.find("interés") == std::string::npos);
    // The same repayment of the same day never twice (several debts paid at once).
    std::istringstream lines(out);
    std::vector<std::string> repaid;
    for (std::string line; std::getline(lines, line);) {
        if (line.find("devuelve a la de ") == std::string::npos) continue;
        CHECK(std::find(repaid.begin(), repaid.end(), line) == repaid.end());
        repaid.push_back(line);
    }
    // `deudas`: one line per debt alive in the castro (or that none is).
    std::ostringstream debts;
    REQUIRE(game->execute("deudas", debts));
    std::size_t alive = 0;
    for (const Debt& d : game->food()->debts()) alive += d.settlement != kNoSettlement ? 1 : 0;
    const std::string listed = debts.str();
    if (alive == 0) {
        CHECK(listed.find("Ninguna casa del castro debe nada a otra.") != std::string::npos);
    } else {
        CHECK(static_cast<std::size_t>(std::count(listed.begin(), listed.end(), '\n')) <= alive);
        CHECK(listed.find(" debe a la de ") != std::string::npos);
    }
}
