// The larder by states, categories and charts (despensa v2, decision 0084;
// docs/diseno/despensa-v2.md, P1361-P1387): D0 the export.

#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "temp_dir.hpp"
#include "galsim/json.hpp"
#include "galsim/larder.hpp"
#include "galsim/trade.hpp"
#include "text_game.hpp"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

using namespace galsim;

namespace {

text::GameOptions options(std::uint64_t seed = 42) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = GALSIM_DATA_DIR;
    return o;
}

std::string run(text::TextGame& game, const std::vector<std::string>& commands) {
    std::ostringstream out;
    for (const std::string& line : commands) {
        if (!game.execute(line, out)) break;
    }
    return out.str();
}

}  // namespace

TEST_CASE("Despensa v2 D0: «despensa exportar» writes the larder of today as JSON, without touching the game") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    run(*game, {"dia", "semana 8", "semana 8", "semana 8"});
    const std::uint64_t before = game->world().state_hash();
    const std::filesystem::path dir = test::unique_temp_dir("galsim_larder_v2_d0");
    const std::string path = (dir / "volcado.json").string();
    const std::string said = run(*game, {"despensa exportar " + path});
    CHECK(said.find("exportada") != std::string::npos);
    CHECK(game->world().state_hash() == before);  // read-only

    const json::ParseResult parsed = json::parse_file(path);
    REQUIRE_MESSAGE(parsed.value.has_value(), parsed.error.message);
    const json::Value& doc = *parsed.value;
    CHECK(doc.find("esquema")->as_string().value_or("") == "despensa_volcado");
    CHECK(doc.find("castro")->as_string().value_or("") == "Castrolandín");
    const json::Value* houses = doc.find("casas");
    REQUIRE(houses != nullptr);
    REQUIRE(houses->is_array());
    REQUIRE(houses->size() > 0);
    const std::int64_t today = *doc.find("dia_mundo")->as_int();
    for (const json::Value& h : houses->items()) {
        const json::Value* food = h.find("comida");
        REQUIRE(food != nullptr);
        // The rows of the core: lo justo <= el margen.
        CHECK(*food->find("lo_justo_kcal")->as_int() <= *food->find("margen_kcal")->as_int());
        // The kilos of the classes and of the acorns add up to «Comida» (±1 kg each, P1200, P1537).
        std::int64_t kg = *food->find("bellota_kg")->as_int();
        for (const char* k : {"escanda", "cebada", "mijo", "panizo", "habas", "carne"}) kg += *food->find("por_clase_kg")->find(k)->as_int();
        CHECK(std::abs(kg - *food->find("kg")->as_int()) <= 6);
        // The history: historia_dias days at most, consecutive, ending today, the last = today's food.
        const json::Value* history = h.find("historia");
        REQUIRE(history != nullptr);
        REQUIRE(history->size() > 0);
        CHECK(history->size() <= 56);
        const json::Value& last = history->items()[history->size() - 1];
        CHECK(*last.find("dia_mundo")->as_int() == today);
        CHECK(*last.find("comida_kcal")->as_int() == *food->find("kcal")->as_int());
        for (std::size_t i = 1; i < history->size(); ++i) {
            CHECK(*history->items()[i].find("dia_mundo")->as_int() == *history->items()[i - 1].find("dia_mundo")->as_int() + 1);
        }
        CHECK(h.find("ganado")->size() == 4);
        // D2 (version 3): its line in time, alive, with today's point (each class floored to hundreds of kcal).
        const std::int64_t line_id = *h.find("linea")->as_int();
        const json::Value* line = nullptr;
        for (const json::Value& l : doc.find("lineas")->items()) {
            if (*l.find("id")->as_int() == line_id) line = &l;
        }
        REQUIRE(line != nullptr);
        CHECK(*line->find("sigue")->as_bool());
        const json::Value* daily = line->find("diaria");
        REQUIRE(daily->size() > 0);
        const json::Value& now = daily->items()[daily->size() - 1];
        CHECK(*now.find("dia_mundo")->as_int() == today);
        CHECK(*now.find("comida_kcal")->as_int() <= *food->find("kcal")->as_int());
        CHECK(*now.find("comida_kcal")->as_int() >= *food->find("kcal")->as_int() - 9 * LarderPoint::kKcal);
        CHECK(std::string(now.find("estado")->as_string().value_or("")) == std::string(food->find("estado")->as_string().value_or("?")));
        // Version 4 (DV1, D5): the seed in its window as the table sees it; the week and the slack in kg.
        for (const json::Value& s : h.find("simiente")->items()) {
            CHECK((s.find("estado_visto") != nullptr) == !*s.find("sembrada")->as_bool());
        }
        CHECK(*food->find("holgura_kg")->as_int() == *food->find("kg")->as_int() - *food->find("lo_justo_kg")->as_int());
        CHECK(*food->find("necesidad_semana_kg")->as_int() >= 0);
        // Version 5 (P1440): the slack in words, with the sign of the state.
        const std::string slack(food->find("holgura_visto")->as_string().value_or("?"));
        const bool up = std::string(food->find("estado_visto")->as_string().value_or("")) == "suficiente" ||
                        std::string(food->find("estado_visto")->as_string().value_or("")) == "para_un_ano_malo" ||
                        std::string(food->find("estado_visto")->as_string().value_or("")) == "sobra";
        if (!slack.empty() && slack != "justo en lo justo") CHECK_MESSAGE((slack.find("por encima") != std::string::npos) == up, slack);
    }
    CHECK(*doc.find("version")->as_int() == 5);
    {
        const json::Value* castro_daily = doc.find("historia_castro")->find("diaria");
        REQUIRE(castro_daily != nullptr);
        REQUIRE(castro_daily->size() > 0);
        CHECK(*castro_daily->items()[castro_daily->size() - 1].find("dia_mundo")->as_int() == today);
    }
    CHECK(std::string(doc.find("texto")->find("tabla")->as_string().value_or("")).find("DESPENSA DE CASTROLANDÍN") != std::string::npos);
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}

TEST_CASE("Despensa v2 D1: the state of four rayas, with hysteresis to rise and none to fall (P1361, P1368)") {
    using larder_rules::kNoLine;
    using larder_rules::state;
    const larder_rules::Lines lines{{100, 200, 300, 600}};
    const Fixed h = Fixed::lit(0.05);
    CHECK(state(0, lines, larder_code::kNoState, h) == larder_code::kScarce);
    CHECK(state(99, lines, larder_code::kNoState, h) == larder_code::kScarce);
    CHECK(state(100, lines, larder_code::kNoState, h) == larder_code::kTight);
    CHECK(state(200, lines, larder_code::kNoState, h) == larder_code::kEnough);
    CHECK(state(300, lines, larder_code::kNoState, h) == larder_code::kBadYear);
    CHECK(state(600, lines, larder_code::kNoState, h) == larder_code::kSpare);
    // To rise, the raya x 1.05; to fall, crossing it.
    CHECK(state(200, lines, larder_code::kTight, h) == larder_code::kTight);
    CHECK(state(208, lines, larder_code::kTight, h) == larder_code::kTight);
    CHECK(state(210, lines, larder_code::kTight, h) == larder_code::kEnough);
    CHECK(state(630, lines, larder_code::kTight, h) == larder_code::kSpare);
    CHECK(state(620, lines, larder_code::kTight, h) == larder_code::kBadYear);
    CHECK(state(299, lines, larder_code::kSpare, h) == larder_code::kEnough);
    CHECK(state(305, lines, larder_code::kBadYear, h) == larder_code::kBadYear);
    // A C that is never reached is «escasez» whatever there is; no S: four states.
    CHECK(state(10'000, {{kNoLine, 200, 300, 600}}, larder_code::kNoState, h) == larder_code::kScarce);
    CHECK(state(10'000, {{100, 200, 300, kNoLine}}, larder_code::kNoState, h) == larder_code::kBadYear);
    // What is seen: a range across two states is the centre's with «?».
    Seen range;
    range.how = larder_code::kRange;
    range.lo = 150;
    range.hi = 250;
    CHECK(larder_rules::seen_state(range, lines, larder_code::kNoState, h) == larder_code::kEnough);
    CHECK_FALSE(range.known_colour);
    Seen almost;
    almost.how = larder_code::kAlmostNothing;
    almost.value = 5;
    CHECK(larder_rules::seen_state(almost, lines, larder_code::kNoState, h) == larder_code::kScarce);
    // The old light is the colour of the state (E1's warnings and criteria).
    CHECK(larder_rules::colour_of(larder_code::kTight) == larder_code::kRed);
    CHECK(larder_rules::colour_of(larder_code::kEnough) == larder_code::kAmber);
    CHECK(larder_rules::colour_of(larder_code::kSpare) == larder_code::kGreen);
    // «Sobra» is the barter's «le sobra»: one definition (P1371).
    CHECK(trade_rules::spare_line(1234) == 2468);
}

TEST_CASE("Despensa v2 P1402: the seed falls at once and rises only after its days in a row above (DV2b)") {
    using larder_rules::rise_after;
    std::int32_t run = 0;
    // Entering the window (no state yesterday): the state as it is.
    CHECK(rise_after(larder_code::kEnough, larder_code::kNoState, run, 14) == larder_code::kEnough);
    CHECK(run == 0);
    // Above for 13 days: held; the 14th, it rises.
    for (int d = 1; d < 14; ++d) {
        CHECK(rise_after(larder_code::kBadYear, larder_code::kTight, run, 14) == larder_code::kTight);
        CHECK(run == d);
    }
    CHECK(rise_after(larder_code::kBadYear, larder_code::kTight, run, 14) == larder_code::kBadYear);
    CHECK(run == 0);
    // A day back at its state breaks the run; falling is at once.
    for (int d = 0; d < 5; ++d) CHECK(rise_after(larder_code::kEnough, larder_code::kTight, run, 14) == larder_code::kTight);
    CHECK(rise_after(larder_code::kTight, larder_code::kTight, run, 14) == larder_code::kTight);
    CHECK(run == 0);
    CHECK(rise_after(larder_code::kScarce, larder_code::kBadYear, run, 14) == larder_code::kScarce);
    // The data: simiente_subir_dias.
    const LarderLoadResult data = load_larder(std::string(GALSIM_DATA_DIR) + "/despensa.json");
    REQUIRE_MESSAGE(data, data.error);
    CHECK(data.data->params.seed_up_days == 14);
}

TEST_CASE("Despensa v2 D3: the month that comes is a pure band that opens, of every house and of the castro (§4.6)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    const LarderSystem* larder = game->larder_view();
    REQUIRE(larder != nullptr);
    std::int32_t checked = 0;
    for (std::int32_t step = 0; step < 8; ++step) {
        run(*game, {"semana 6"});
        const World& world = game->world();
        const SettlementId castro = game->castro();
        const std::uint64_t hash = world.state_hash();
        const LarderProjection all = larder->projection(world, castro, kNobody, larder_code::kFood, 30);
        REQUIRE(all.on);
        CHECK(all.day == world.days_elapsed());
        REQUIRE(all.lo.size() == 30);
        REQUIRE(all.hi.size() == 30);
        std::vector<std::int64_t> lo_sum(30, 0);
        std::vector<std::int64_t> hi_sum(30, 0);
        for (const LarderHouse& h : larder->houses(castro)) {
            const LarderProjection one = larder->projection(world, castro, h.house, larder_code::kFood, 30);
            REQUIRE(one.on);
            for (std::size_t k = 0; k < 30; ++k) {
                CHECK(one.lo[k] >= 0);
                CHECK(one.lo[k] <= one.hi[k]);
                lo_sum[k] += one.lo[k];
                hi_sum[k] += one.hi[k];
            }
            // The band opens: never narrower than the day before (while the low edge is above nothing).
            for (std::size_t k = 1; k < 30; ++k) {
                if (one.lo[k] > 0) CHECK(one.hi[k] - one.lo[k] >= one.hi[k - 1] - one.lo[k - 1]);
            }
            CHECK(one.state_lo <= one.state_hi);
            ++checked;
        }
        // The castro's band is the sum of its houses', and asking twice gives the same.
        CHECK(all.lo == lo_sum);
        CHECK(all.hi == hi_sum);
        const LarderProjection again = larder->projection(world, castro, kNobody, larder_code::kFood, 30);
        CHECK(again.lo == all.lo);
        CHECK(again.hi == all.hi);
        // Read-only (DV9): the world is the same.
        CHECK(world.state_hash() == hash);
        // Other things have no month that comes yet; an unknown house neither.
        CHECK_FALSE(larder->projection(world, castro, kNobody, larder_code::kSeedFirst, 30).on);
        CHECK_FALSE(larder->projection(world, castro, 999'999, larder_code::kFood, 30).on);
        // In the text: every line of the month that comes has two figures.
        const std::string chart = run(*game, {"grafica comida"});
        const std::size_t at = chart.find("el mes que viene (sin contar robos");
        REQUIRE(at != std::string::npos);
        std::istringstream lines(chart.substr(chart.find('\n', at) + 1));
        std::string l;
        std::int32_t band_lines = 0;
        while (std::getline(lines, l) && l.rfind(" lo justo", 0) != 0 && l.rfind(" (--pruebas)", 0) != 0) {
            CHECK_MESSAGE(l.find("–") != std::string::npos, l);
            ++band_lines;
        }
        CHECK(band_lines == 4);
    }
    CHECK(checked > 20);
}

TEST_CASE("Despensa v2 D1: the rayas of every house and of the castro, and one word on every screen (DV1, DV11)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(), error);
    REQUIRE(game != nullptr);
    const LarderSystem* larder = game->larder_view();
    REQUIRE(larder != nullptr);
    std::int32_t days_checked = 0;
    for (std::int32_t step = 0; step < 12; ++step) {
        run(*game, {"semana 4"});
        const SettlementId castro = game->castro();
        const LarderCastro* c = larder->castro(castro);
        REQUIRE(c != nullptr);
        const std::span<const LarderHouse> houses = larder->houses(castro);
        std::array<std::int32_t, larder_code::kStates> counted{};
        for (const LarderHouse& h : houses) {
            // C <= J <= M <= S, and S the barter's.
            CHECK(h.food_short <= h.food_just);
            CHECK(h.food_just <= h.food_margin);
            CHECK(h.food_spare == trade_rules::spare_line(h.food_margin));
            CHECK(h.state[larder_code::kFood] != larder_code::kNoState);
            // The old light is always the colour of the state (one count for E1's criteria).
            CHECK(h.colour[larder_code::kFood] == larder_rules::colour_of(h.state[larder_code::kFood]));
            ++counted[h.state[larder_code::kFood]];
        }
        // DV11: the castro's count of houses by state is the houses' states.
        CHECK(c->houses_in[larder_code::kFood] == counted);
        ++days_checked;
        // DV1: the word of the table is the word of the card.
        const std::string table = game->larder_table_text();
        const std::string cards = run(*game, {"despensa"});
        const std::string comida = run(*game, {"despensa comida"});
        std::map<std::string, std::int32_t> table_count;
        for (const LarderHouse& h : houses) {
            std::ostringstream card;
            game->execute("despensa " + std::to_string(h.house), card);
            static constexpr const char* kWords[] = {"¿PARA UN AÑO MALO?", "¿JUSTO POR AHORA?", "¿SUFICIENTE?", "¿ESCASEZ?", "¿SOBRA?",
                                                     "PARA UN AÑO MALO", "JUSTO POR AHORA", "SUFICIENTE", "ESCASEZ", "SOBRA"};
            const std::string first_line = card.str().substr(card.str().find("\n Comida") + 1);
            const std::string food_line = first_line.substr(0, first_line.find('\n'));
            std::string card_word;
            for (const char* w : kWords) {
                if (card_word.empty() && food_line.find(w) != std::string::npos) card_word = w;
            }
            const std::size_t title = card.str().find("CASA DE ");
            REQUIRE(title != std::string::npos);
            CHECK_MESSAGE(!card_word.empty(), food_line);
            // The table's row of that house (its name in upper case, as the card's title).
            const std::string name = card.str().substr(title + 8, card.str().find(" · ", title) - title - 8);
            std::string row_word;
            for (std::size_t at = 0; at < table.size();) {
                const std::size_t nl = table.find('\n', at);
                const std::string row = table.substr(at, nl - at);
                at = nl == std::string::npos ? table.size() : nl + 1;
                const std::size_t paren = row.find(" (");
                if (paren == std::string::npos || row.size() < 2) continue;
                std::string upper = row.substr(1, paren - 1);
                for (char& ch : upper) ch = ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
                if (upper != name) continue;
                const std::string cells = row.substr(paren);
                std::size_t best = std::string::npos;
                for (const char* w : kWords) {
                    const std::size_t p = cells.find(std::string("  ") + w);
                    if (p < best) {
                        best = p;
                        row_word = w;
                    }
                }
            }
            CHECK_MESSAGE(row_word == card_word, std::string(name + ": " + row_word + " / " + card_word));
            // D4: «despensa comida» says the same word for that house.
            bool found = false;
            for (std::size_t at = 0; at < comida.size();) {
                const std::size_t nl = comida.find('\n', at);
                std::string row = comida.substr(at, nl - at);
                at = nl == std::string::npos ? comida.size() : nl + 1;
                for (char& ch : row) ch = ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
                if (row.rfind(" " + name + " (", 0) != 0) continue;
                found = true;
                CHECK_MESSAGE(row.find(") ") != std::string::npos, row);
                const std::string after = row.substr(row.find(") ") + 1);
                std::size_t first = after.find_first_not_of(' ');
                CHECK_MESSAGE(after.compare(first, row_word.size(), row_word) == 0, std::string(name + ": " + row + " / " + row_word));
                // The word ends there (not «SUFICIENTE» inside «¿SUFICIENTE?»).
                CHECK(after.size() > first + row_word.size());
                CHECK(after[first + row_word.size()] == ' ');
            }
            CHECK_MESSAGE(found, name);
            std::string bare = row_word;
            if (bare.rfind("¿", 0) == 0) bare = bare.substr(std::string("¿").size(), bare.size() - std::string("¿").size() - 1);
            ++table_count[bare];
        }
        // D4: the cards count the houses by state as the table says them (DV1, the castro's line).
        {
            static constexpr const char* kLower[] = {"escasez", "justo por ahora", "suficiente", "para un año malo", "sobra"};
            static constexpr const char* kUpper[] = {"ESCASEZ", "JUSTO POR AHORA", "SUFICIENTE", "PARA UN AÑO MALO", "SOBRA"};
            const std::size_t at = cards.find("casas: ");
            REQUIRE(at != std::string::npos);
            const std::string line = cards.substr(at, cards.find('\n', at) - at);
            for (std::size_t i = 0; i < 5; ++i) {
                const std::string said = std::string(kLower[i]) + " " + std::to_string(table_count[kUpper[i]]);
                CHECK_MESSAGE(line.find(said) != std::string::npos, std::string(line + " / " + said));
            }
        }
        CHECK(table.find("ROJO") == std::string::npos);
        CHECK(table.find("ámbar") == std::string::npos);
        CHECK(table.find(" verde") == std::string::npos);
    }
    CHECK(days_checked == 12);
}

namespace {

// Every screen of the larder that reads its memory: the cards, the castro,
// the table and the card of every house (with «Últimas 8 semanas» and the arrow).
std::string larder_screens(text::TextGame& game) {
    std::string said = run(game, {"despensa", "despensa castro", "despensa tabla", "despensa comida", "despensa simiente", "grafica comida",
                                  "grafica comida anio", "grafica castro", "grafica castro ganado estacion"});
    const LarderSystem* larder = game.larder_view();
    for (const LarderHouse& h : larder->houses(game.castro())) {
        std::ostringstream card;
        game.larder_sheet(h.house, card);
        said += card.str();
    }
    return said;
}

}  // namespace

TEST_CASE("Despensa v2 D2: saved and loaded, the larder says and keeps the same, byte for byte (DV7, P1184, P1212)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(42), error);
    REQUIRE(game != nullptr);
    run(*game, {"dia", "semana 8", "semana 8", "semana 8", "semana 8", "semana 8"});
    const std::vector<std::byte> save = game->save();
    const std::unique_ptr<text::TextGame> loaded = text::TextGame::load(options(42), save, error);
    REQUIRE_MESSAGE(loaded != nullptr, error);
    std::ostringstream intro;
    loaded->intro(intro);  // as galsim_texto --cargar: the report of the day it was saved
    // The memory comes back whole, and the screens say the same.
    CHECK(loaded->larder_view()->save_memory() == game->larder_view()->save_memory());
    CHECK(larder_screens(*loaded) == larder_screens(*game));
    CHECK(loaded->larder_bar_text() == game->larder_bar_text());
    // And they go on the same: two months more, with the reports.
    const std::string straight = run(*game, {"semana 4", "semana 4"});
    const std::string resumed = run(*loaded, {"semana 4", "semana 4"});
    CHECK(resumed == straight);
    CHECK(loaded->larder_view()->save_memory() == game->larder_view()->save_memory());
    CHECK(larder_screens(*loaded) == larder_screens(*game));
    CHECK(loaded->world().state_hash() == game->world().state_hash());
}

TEST_CASE("Despensa v2 D2: a house is a line in time, and the history keeps 35 days and 104 weeks (§4.7, P1380)") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(7), error);
    REQUIRE(game != nullptr);
    const LarderSystem* larder = game->larder_view();
    const LarderParams& lp = larder->data().params;
    for (int i = 0; i < 3 * 52 + 10; ++i) run(*game, {"semana"});
    const std::int64_t today = game->world().days_elapsed();
    const std::span<const LarderLine> lines = larder->lines(game->castro());
    REQUIRE_FALSE(lines.empty());
    // Every house of today has its living line, with a point today.
    for (const LarderHouse& h : larder->houses(game->castro())) {
        const LarderLine* l = larder->line_of(game->castro(), h.house);
        REQUIRE(l != nullptr);
        CHECK(l->members == h.members);
        REQUIRE_FALSE(l->daily.empty());
        CHECK(l->daily.back().day == today);
        CHECK(l->daily.back().food() <= h.food / LarderPoint::kKcal);  // each part floored to hundreds of kcal
        CHECK(l->daily.back().food() >= h.food / LarderPoint::kKcal - 9);
    }
    std::size_t people_changed = 0;
    std::uint32_t last_id = 0;
    for (const LarderLine& l : lines) {
        CHECK(l.id > last_id);
        last_id = l.id;
        CHECK(l.daily.size() <= static_cast<std::size_t>(lp.daily_days));
        CHECK(l.weekly.size() <= static_cast<std::size_t>(lp.weekly_weeks));
        // Day by day without gaps, and the weeks on the days % 7 == 0.
        for (std::size_t i = 1; i < l.daily.size(); ++i) CHECK(l.daily[i].day == l.daily[i - 1].day + 1);
        for (std::size_t i = 0; i < l.weekly.size(); ++i) {
            CHECK(l.weekly[i].day % 7 == 0);
            if (i > 0) {
                CHECK(l.weekly[i].day == l.weekly[i - 1].day + 7);
                people_changed += l.weekly[i].people != l.weekly[i - 1].people ? 1U : 0U;
            }
        }
    }
    // Three years: someone was born, died or married out, and the line went on.
    CHECK(people_changed > 0);
    const LarderCastroHistory* history = larder->history(game->castro());
    REQUIRE(history != nullptr);
    CHECK(history->daily.size() == static_cast<std::size_t>(lp.daily_days));
    CHECK(history->weekly.size() == static_cast<std::size_t>(lp.weekly_weeks));
    CHECK(history->daily.back().day == today);
    CHECK(history->weekly.back().food_lines.at[1] > 0);
}

TEST_CASE("Despensa v2 D2: a damaged memory is refused, never half read") {
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options(42), error);
    REQUIRE(game != nullptr);
    run(*game, {"dia", "semana 3"});
    LarderSystem* larder = const_cast<LarderSystem*>(game->larder_view());
    const std::vector<std::byte> good = larder->save_memory();
    std::vector<std::byte> cut(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(good.size() / 2));
    CHECK_FALSE(larder->load_memory(game->world(), cut));
    CHECK_FALSE(larder->enabled_for(game->castro()));
    CHECK(larder->load_memory(game->world(), good));
    CHECK(larder->save_memory() == good);
}
