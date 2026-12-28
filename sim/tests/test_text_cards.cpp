// The decision cards (decision 0098, ADR 0099): presentation only. Choosing a card with «1»
// gives the same orders, and so the same hash, as typing the text's command; the default gives
// no order; a key of another day or a card already decided fails cleanly; the card view of the
// intro folds the report and says ≤ 150 words; the loader of data/tarjetas.json.
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/card_data.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "text_game.hpp"

using namespace galsim;

namespace {

text::GameOptions card_options(bool cards) {
    text::GameOptions o;
    o.seed = 42;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.neighbours = true;  // as galsim_texto
    o.cards = cards;
    return o;
}

std::unique_ptr<text::TextGame> make(bool cards) {
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(card_options(cards), error);
    REQUIRE_MESSAGE(game != nullptr, error);
    return game;
}

std::string play(text::TextGame& game, const std::vector<std::string_view>& lines) {
    std::ostringstream out;
    for (const std::string_view line : lines) game.execute(line, out);
    return out.str();
}

std::uint64_t hash_after(text::TextGame& game, const std::vector<std::string_view>& lines) {
    play(game, lines);
    play(game, {"dia", "dia"});
    return game.world().state_hash();
}

}  // namespace

TEST_CASE("Tarjetas: elegir con 1 y escribir la orden dan las mismas órdenes y la misma huella (ADR 0099)") {
    // Day 0 of seed 42: the huts (Elegir yo, then the first site of the first house), the assembly
    // (Ver propuestas, then the second option of the first proposal) and the goal (its first).
    std::unique_ptr<text::TextGame> cards = make(true);
    std::ostringstream intro;
    cards->intro(intro);
    std::vector<text::TextGame::Card> queue = cards->cards();
    REQUIRE(queue.size() == 3);
    CHECK(queue[0].source == text::card_source::kSites);
    CHECK(queue[1].source == text::card_source::kAssembly);
    CHECK(queue[2].source == text::card_source::kGoal);
    std::vector<std::string> typed;
    std::ostringstream out;
    // «Elegir yo» opens one card per house; its first button is a site, by name.
    REQUIRE(cards->execute("2", out));
    queue = cards->cards();
    REQUIRE(!queue.empty());
    REQUIRE(queue[0].source == text::card_source::kSiteHouse);
    CHECK(queue[0].options[0].verb.find_first_of("0123456789") == std::string::npos);
    typed.push_back(queue[0].options[0].command);
    REQUIRE(cards->execute("1", out));
    CHECK(cards->last_choice_ok());
    // The other houses: as they would do (no order).
    while (!cards->cards().empty() && cards->cards()[0].source == text::card_source::kSiteHouse) {
        const text::TextGame::Card first = cards->cards()[0];
        std::size_t left = 0;
        for (std::size_t k = 0; k < first.options.size(); ++k) {
            if (first.options[k].is_default) left = k + 1;
        }
        REQUIRE(cards->choose_card(first.key, left, out));
    }
    queue = cards->cards();
    REQUIRE(queue[0].source == text::card_source::kAssembly);
    REQUIRE(cards->execute("1", out));  // Ver propuestas
    queue = cards->cards();
    REQUIRE(queue[0].source == text::card_source::kProposal);
    REQUIRE(!queue[0].options[1].is_default);
    typed.push_back(queue[0].options[1].command);
    REQUIRE(cards->execute("2", out));
    while (!cards->cards().empty() && cards->cards()[0].source == text::card_source::kProposal) {
        const text::TextGame::Card next = cards->cards()[0];  // the others: as they would do (no order)
        std::size_t left = 0;
        for (std::size_t k = 0; k < next.options.size(); ++k) {
            if (next.options[k].is_default) left = k + 1;
        }
        REQUIRE(cards->choose_card(next.key, left, out));
    }
    queue = cards->cards();
    REQUIRE(queue.size() == 1);
    REQUIRE(queue[0].source == text::card_source::kGoal);
    typed.push_back(queue[0].options[0].command);
    REQUIRE(cards->execute("1", out));
    CHECK(cards->cards().empty());
    CHECK(cards->recorded().size() == 3);

    std::unique_ptr<text::TextGame> written = make(false);
    std::ostringstream sink;
    written->intro(sink);
    for (const std::string& line : typed) written->execute(line, sink);
    REQUIRE(written->recorded().size() == 3);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(cards->recorded()[i].kind == written->recorded()[i].kind);
        CHECK(cards->recorded()[i].target == written->recorded()[i].target);
        CHECK(cards->recorded()[i].params == written->recorded()[i].params);
    }
    CHECK(hash_after(*cards, {}) == hash_after(*written, {}));
}

TEST_CASE("Tarjetas: lo que harán no da orden; una clave decidida o de otro día falla limpio (ADR 0099)") {
    std::unique_ptr<text::TextGame> game = make(true);
    std::ostringstream out;
    game->intro(out);
    const std::uint64_t before = game->world().state_hash();
    std::vector<text::TextGame::Card> queue = game->cards();
    REQUIRE(!queue.empty());
    const text::TextGame::Card first = queue[0];
    CHECK(first.stops);
    CHECK(!first.why.empty());
    CHECK(game->card_words(first) <= 60);
    std::size_t left = 0;
    for (std::size_t k = 0; k < first.options.size(); ++k) {
        if (first.options[k].is_default) left = k + 1;
    }
    REQUIRE(left != 0);
    CHECK(!game->choose_card(first.key, 9, out));
    CHECK(game->choose_card(first.key, left, out));
    CHECK(game->recorded().empty());
    CHECK(game->world().state_hash() == before);
    std::ostringstream again;
    CHECK(!game->choose_card(first.key, left, again));
    CHECK(!game->last_choice_ok());
    CHECK(again.str().find("ya no está") != std::string::npos);
    // «porque» is the long text of today, as it is.
    const text::TextGame::Card goal = game->cards().back();
    std::ostringstream why;
    game->execute("tarjetas", why);
    CHECK(why.str().find("LO QUE TOCA") != std::string::npos);
    // Another day: yesterday's key fails, today's cards have new keys.
    game->execute("dia", out);
    std::ostringstream late;
    CHECK(!game->choose_card(goal.key, 1, late));
    CHECK(late.str().find("ya no está") != std::string::npos);
    for (const text::TextGame::Card& c : game->cards()) CHECK(c.key != goal.key);
    // Una vida has no cards.
    text::GameOptions life = card_options(true);
    life.founding.mode = play_mode::kLife;
    std::string error;
    std::unique_ptr<text::TextGame> person = text::TextGame::create(life, error);
    REQUIRE(person != nullptr);
    CHECK(person->cards().empty());
    CHECK(person->todo().empty());
}

TEST_CASE("Tarjetas: el día 0 con tarjetas dice ≤ 150 palabras y el parte entero sigue en «parte» (TJ7)") {
    std::unique_ptr<text::TextGame> cards = make(true);
    std::unique_ptr<text::TextGame> old = make(false);
    std::ostringstream a;
    std::ostringstream b;
    cards->intro(a);
    old->intro(b);
    CHECK(text::TextGame::count_words(a.str()) <= 150);
    CHECK(text::TextGame::count_words(b.str()) > 900);
    CHECK(a.str().find("LO QUE TOCA") != std::string::npos);
    CHECK(a.str().find("LAS CASAS (votan mañana)") == std::string::npos);
    // The same world and the same report behind: «parte» writes it all.
    CHECK(cards->world().state_hash() == old->world().state_hash());
    CHECK(cards->last_report().text == old->last_report().text);
    std::ostringstream parte;
    cards->execute("parte", parte);
    CHECK(parte.str() == old->last_report().text);
    CHECK(text::TextGame::count_words("¿Por qué? «sitio Vecius 5» 0 de 9, cada-uno") == 9);
}

TEST_CASE("Tarjetas: el cargador de data/tarjetas.json rechaza lo que el validador rechaza (ADR 0099)") {
    const CardDataLoadResult real = load_card_data(std::string(GALSIM_DATA_DIR) + "/tarjetas.json");
    REQUIRE_MESSAGE(real, real.error);
    CHECK(real.data->phrase(card_phrase::kSitesTitle) == "Dónde va cada cabaña");
    CHECK(real.data->proposal("techo") != nullptr);
    const auto parse = [](std::string_view text) {
        const json::ParseResult parsed = json::parse(text);
        REQUIRE(parsed);
        return card_data_from_json(*parsed.value);
    };
    CHECK(!parse(R"({"esquema": "tarjetas", "registros": []})"));
    CHECK(!parse(R"({"esquema": "otro", "registros": [{"id": "pista", "tipo": "frase", "texto": "x"}]})"));
    // A phrase missing, an unknown one, an empty text, a proposal without options.
    CHECK(!parse(R"({"esquema": "tarjetas", "registros": [{"id": "pista", "tipo": "frase", "texto": "x"}]})"));
    CHECK(!parse(R"({"esquema": "tarjetas", "registros": [{"id": "nueva", "tipo": "frase", "texto": "x"}]})"));
    CHECK(!parse(R"({"esquema": "tarjetas", "registros": [{"id": "pista", "tipo": "frase", "texto": ""}]})"));
    CHECK(!parse(R"({"esquema": "tarjetas", "registros": [{"id": "t", "tipo": "propuesta", "propuesta": "techo", "titulo": "a", "situacion": "b", "si_no": "c", "opciones": []}]})"));
}

namespace {

// The card of the queue from `source` (and `subject`, if not 0), copied (the queue is rebuilt each time); none: nullopt.
std::optional<text::TextGame::Card> find_card(const std::vector<text::TextGame::Card>& queue, std::uint8_t source, std::uint32_t subject = 0) {
    for (const text::TextGame::Card& c : queue) {
        if (c.source == source && (subject == 0 || c.subject == subject)) return c;
    }
    return std::nullopt;
}

}  // namespace

TEST_CASE("Tarjetas de la asamblea: el sondeo en las fichas, insistir y los pasos dan la misma huella que escribir (ADR 0099)") {
    // Day 0 of seed 42: the huts as they would do, «Ver propuestas», the roof «campo primero» insisting
    // and the gift to the first neighbour, the largest size (two steps, P1816).
    std::unique_ptr<text::TextGame> cards = make(true);
    std::ostringstream out;
    cards->intro(out);
    REQUIRE(cards->execute("1", out));  // the huts: as they would do
    REQUIRE(cards->execute("1", out));  // Ver propuestas
    std::vector<text::TextGame::Card> queue = cards->cards();
    REQUIRE(!queue.empty());
    const text::TextGame::Card roof = queue[0];
    REQUIRE(roof.source == text::card_source::kProposal);
    REQUIRE(roof.options.size() == 3);
    // P1804: the probe of each option in its chips, without asking; the card's are those of its first option.
    CHECK(roof.chips.size() == 2);
    CHECK(!roof.options[1].chips.empty());
    CHECK(roof.chips.front().text == roof.options[1].chips.front().text);
    CHECK(roof.why.find("SONDEO") != std::string::npos);
    CHECK(roof.options[0].is_default);
    CHECK(roof.options[0].command.empty());
    REQUIRE(!roof.options[2].insist.empty());
    std::vector<std::string> typed;
    typed.push_back(roof.options[2].insist);
    REQUIRE(cards->execute("3 insistir", out));
    CHECK(cards->last_choice_ok());
    // An option without «Insistir» fails cleanly.
    std::ostringstream no;
    CHECK(!cards->choose_card(roof.key, 1, no, true));
    // The gift: «Hacer un regalo» opens the neighbours, a neighbour the sizes; «Volver» goes back one step.
    queue = cards->cards();
    const std::optional<text::TextGame::Card> give = find_card(queue, text::card_source::kProposal, order_kind::kGiveOut);
    REQUIRE(give != std::nullopt);
    REQUIRE(give->options[0].opens);
    const std::uint64_t give_key = give->key;
    REQUIRE(cards->choose_card(give_key, 1, out));
    queue = cards->cards();
    std::optional<text::TextGame::Card> who = find_card(queue, text::card_source::kStep, order_kind::kGiveOut);
    REQUIRE(who != std::nullopt);
    CHECK(find_card(queue, text::card_source::kProposal, order_kind::kGiveOut) == std::nullopt);
    std::size_t back = 0;
    for (std::size_t k = 0; k < who->options.size(); ++k) back = who->options[k].is_default ? k + 1 : back;
    REQUIRE(back != 0);
    REQUIRE(cards->choose_card(who->key, back, out));
    queue = cards->cards();
    CHECK(find_card(queue, text::card_source::kProposal, order_kind::kGiveOut) != std::nullopt);
    REQUIRE(cards->choose_card(give_key, 1, out));
    who = find_card(cards->cards(), text::card_source::kStep, order_kind::kGiveOut);
    REQUIRE(who != std::nullopt);
    REQUIRE(cards->choose_card(who->key, 1, out));  // the first neighbour
    queue = cards->cards();
    const std::optional<text::TextGame::Card> how = find_card(queue, text::card_source::kStep, order_kind::kGiveOut);
    REQUIRE(how != std::nullopt);
    REQUIRE(how->key != who->key);
    REQUIRE(how->options.size() == 4);
    REQUIRE(how->options[2].possible);
    typed.push_back(how->options[2].command);
    REQUIRE(cards->choose_card(how->key, 3, out));
    CHECK(find_card(cards->cards(), text::card_source::kStep, order_kind::kGiveOut) == std::nullopt);
    REQUIRE(cards->recorded().size() == 2);

    std::unique_ptr<text::TextGame> written = make(false);
    std::ostringstream sink;
    written->intro(sink);
    for (const std::string& line : typed) written->execute(line, sink);
    REQUIRE(written->recorded().size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        CHECK(cards->recorded()[i].kind == written->recorded()[i].kind);
        CHECK(cards->recorded()[i].params == written->recorded()[i].params);
    }
    CHECK(cards->recorded()[0].params[kOrderParams - 1] == 1);  // insisting
    CHECK(hash_after(*cards, {}) == hash_after(*written, {}));
}

TEST_CASE("Tarjetas: «no salió» con «Imponerla» en gris sin «Mandas» (T2.20)") {
    std::unique_ptr<text::TextGame> game = make(true);
    std::ostringstream out;
    game->intro(out);
    play(*game, {"1", "1", "proponer techo c", "dia"});
    const std::vector<text::TextGame::Card> queue = game->cards();
    const std::optional<text::TextGame::Card> lost = find_card(queue, text::card_source::kNotPassed);
    REQUIRE(lost != std::nullopt);
    REQUIRE(lost->options.size() == 2);
    CHECK(!lost->options[0].possible);
    CHECK(lost->options[0].reason == text::card_reason::kNoRank);
    CHECK(lost->options[0].command.rfind("imponer ", 0) == 0);
    CHECK(lost->options[1].is_default);
    CHECK(lost->why.find("Mandas") != std::string::npos);
    const std::size_t orders = game->recorded().size();
    std::ostringstream grey;
    CHECK(!game->choose_card(lost->key, 1, grey));
    CHECK(game->recorded().size() == orders);
    CHECK(game->choose_card(lost->key, 2, grey));
    CHECK(find_card(game->cards(), text::card_source::kNotPassed, lost->subject) == std::nullopt);
}

TEST_CASE("Tarjetas: lo elegido hoy sigue tras guardar y cargar a mitad del día (sobre versión 8)") {
    std::unique_ptr<text::TextGame> game = make(true);
    std::ostringstream out;
    game->intro(out);
    play(*game, {"1", "1"});  // the huts left to the houses; the assembly's proposals open
    const std::vector<text::TextGame::Card> before = game->cards();
    REQUIRE(!before.empty());
    REQUIRE(before[0].source == text::card_source::kProposal);
    std::string error;
    std::unique_ptr<text::TextGame> loaded = text::TextGame::load(card_options(true), game->save(), error);
    REQUIRE_MESSAGE(loaded != nullptr, error);
    const std::vector<text::TextGame::Card> after = loaded->cards();
    REQUIRE(after.size() == before.size());
    for (std::size_t i = 0; i < after.size(); ++i) CHECK(after[i].key == before[i].key);
    CHECK(find_card(after, text::card_source::kSites) == std::nullopt);
    CHECK(loaded->world().state_hash() == game->world().state_hash());
}

namespace {

// The orders the text has recorded, comparable.
void same_orders(const text::TextGame& a, const text::TextGame& b) {
    REQUIRE(a.recorded().size() == b.recorded().size());
    for (std::size_t i = 0; i < a.recorded().size(); ++i) {
        CHECK(a.recorded()[i].kind == b.recorded()[i].kind);
        CHECK(a.recorded()[i].target == b.recorded()[i].target);
        CHECK(a.recorded()[i].params == b.recorded()[i].params);
    }
}

// The first card of the queue from `source`, by value (the queue is a temporary).
std::optional<text::TextGame::Card> card_of(const text::TextGame& game, std::uint8_t source) {
    for (const text::TextGame::Card& c : game.cards()) {
        if (c.source == source) return c;
    }
    return std::nullopt;
}

// Seed 42 as robo.txt: the night of 13 April the cow of Vecius' house (Alluquius leads, «ya»).
const std::vector<std::string_view> kTheftNight = {"proponer techo b", "meta 1", "encargo 43 explorar monte 3", "papel 59 avisa",
                                                   "papel 18 encabeza", "papel 7 cura", "seguir hasta aviso"};

}  // namespace

TEST_CASE("Tarjetas del robo: ¿salís?, si los alcanzáis y la plegada dan las mismas órdenes y huella que escribirlas (T4)") {
    std::unique_ptr<text::TextGame> cards = make(true);
    std::ostringstream out;
    cards->intro(out);
    play(*cards, kTheftNight);
    const std::optional<text::TextGame::Card> one = card_of(*cards, text::card_source::kTheft);
    REQUIRE(one.has_value());
    CHECK(one->stops);
    CHECK(one->type == text::card_type::kChoose);
    REQUIRE(one->options.size() == 3);
    std::size_t defaults = 0;
    for (const text::TextGame::CardOption& o : one->options) defaults += o.is_default ? 1U : 0U;
    CHECK(defaults == 1);
    CHECK(one->options[0].is_default);  // Alluquius is bold: «Ir ya»
    CHECK(one->options[0].command.empty());
    CHECK(one->options[1].command == "perseguir juntar");
    CHECK(one->why.find("Lo que arriesga cada opción:") != std::string::npos);
    // P1814: «Si los alcanzáis» without «lo que harán»; P1815: «Si sueltan» folded right after it.
    std::vector<text::TextGame::Card> queue = cards->cards();
    REQUIRE(queue.size() >= 3);
    CHECK(queue[0].source == text::card_source::kTheft);
    REQUIRE(queue[1].source == text::card_source::kTheftMet);
    CHECK(queue[1].no_default);
    CHECK(queue[1].options.size() == 4);
    for (const text::TextGame::CardOption& o : queue[1].options) CHECK(!o.is_default);
    REQUIRE(queue[2].source == text::card_source::kTheftDrop);
    CHECK(queue[2].folded);
    CHECK(queue[2].parent == queue[1].key);
    CHECK(!queue[2].stops);
    // In the card view the stop folds behind «porque»: the report does not print «Lo que arriesga».
    const std::string report = cards->last_report().text;
    CHECK(report.find("Lo que arriesga cada opción:") != std::string::npos);  // the whole report keeps it («parte»)
    // Choose: «Juntar a cinco», then on «Si los alcanzáis» the fold's second button (6) and «Pelear».
    REQUIRE(cards->execute("2", out));
    CHECK(cards->last_choice_ok());
    queue = cards->cards();
    REQUIRE(!queue.empty());
    REQUIRE(queue[0].source == text::card_source::kTheftMet);
    REQUIRE(cards->execute(std::to_string(queue[0].options.size() + 2), out));  // «Ir tras ellos», folded
    CHECK(cards->last_choice_ok());
    CHECK(!card_of(*cards, text::card_source::kTheftDrop).has_value());
    REQUIRE(cards->execute("1", out));  // «Pelear»
    CHECK(!card_of(*cards, text::card_source::kTheftMet).has_value());
    CHECK(!card_of(*cards, text::card_source::kTheft).has_value());

    std::unique_ptr<text::TextGame> written = make(false);
    std::ostringstream sink;
    written->intro(sink);
    play(*written, kTheftNight);
    play(*written, {"perseguir juntar", "encuentro ir-tras-ellos", "encuentro pelear"});
    same_orders(*cards, *written);
    CHECK(hash_after(*cards, {}) == hash_after(*written, {}));
}

TEST_CASE("Tarjetas de los encargos: pedir, el «no» con «Mandar» y la lista dan la misma huella que escribir (T5.1, T5.2)") {
    std::unique_ptr<text::TextGame> cards = make(true);
    std::ostringstream out;
    cards->intro(out);
    // Burnus (43) says no the day after, «No lo veo» (robo.txt).
    play(*cards, {"encargo 43 explorar monte 3", "dia"});
    const std::optional<text::TextGame::Card> no = card_of(*cards, text::card_source::kErrandNo);
    REQUIRE(no.has_value());
    CHECK(!no->stops);
    CHECK(no->subject == 43);
    REQUIRE(no->options.size() == 3);
    CHECK(no->options[0].is_default);
    CHECK(no->options[2].command == "mandar 43");  // «Mandarlo», with the prestige to pay it
    CHECK(no->chips.size() == 1);
    // «Mandarlo» on the «no» (asking the same errand of someone else would also take the card away).
    REQUIRE(cards->choose_card(no->key, 3, out));
    CHECK(!card_of(*cards, text::card_source::kErrandNo).has_value());
    // T5.1: the card of «encargo <qué> <lugar> <días>», then «Otra persona» and the first of the list.
    play(*cards, {"encargo explorar monte 3"});
    std::optional<text::TextGame::Card> ask = card_of(*cards, text::card_source::kErrandAsk);
    REQUIRE(ask.has_value());
    REQUIRE(ask->options.size() == 4);
    CHECK(ask->options[3].is_default);
    REQUIRE(ask->options[2].opens);
    REQUIRE(cards->choose_card(ask->key, 3, out));
    CHECK(!card_of(*cards, text::card_source::kErrandAsk).has_value());
    const std::optional<text::TextGame::Card> list = card_of(*cards, text::card_source::kErrandList);
    REQUIRE(list.has_value());
    REQUIRE(!list->options.empty());
    const std::string first = list->options[0].command;
    REQUIRE(!first.empty());
    // «Volver» goes back to the card before, without an order.
    std::size_t back = 0;
    for (std::size_t k = 0; k < list->options.size(); ++k) back = list->options[k].is_default ? k + 1 : back;
    REQUIRE(back > 0);
    REQUIRE(cards->choose_card(list->key, back, out));
    ask = card_of(*cards, text::card_source::kErrandAsk);
    REQUIRE(ask.has_value());
    REQUIRE(cards->choose_card(ask->key, 3, out));
    REQUIRE(cards->choose_card(card_of(*cards, text::card_source::kErrandList)->key, 1, out));
    CHECK(!card_of(*cards, text::card_source::kErrandList).has_value());
    CHECK(!card_of(*cards, text::card_source::kErrandAsk).has_value());

    std::unique_ptr<text::TextGame> written = make(false);
    std::ostringstream sink;
    written->intro(sink);
    play(*written, {"encargo 43 explorar monte 3", "dia", "mandar 43", std::string_view(first)});
    same_orders(*cards, *written);
    CHECK(hash_after(*cards, {}) == hash_after(*written, {}));
}

TEST_CASE("Tarjetas: el «no» a un campo, con «Ofrecérselo» en gris si nadie más lo quiere (T5.3)") {
    text::GameOptions o = card_options(true);
    o.seed = 23;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    game->intro(out);
    play(*game, {"zona sugerir", "dia"});
    const std::optional<text::TextGame::Card> field = card_of(*game, text::card_source::kFieldNo);
    REQUIRE(field.has_value());
    REQUIRE(field->options.size() == 3);
    CHECK(field->options[0].is_default);
    CHECK(!field->options[1].possible);  // seed 23: nobody else wants the fields of the vega
    CHECK(field->options[1].reason == text::card_reason::kNobodyElse);
    CHECK(!game->choose_card(field->key, 2, out));
    CHECK(field->options[2].command == "zona quitar " + std::to_string(field->subject));
    REQUIRE(game->choose_card(field->key, 3, out));
    CHECK(game->recorded().back().kind == order_kind::kZoneRemove);
}

TEST_CASE("Tarjetas: en la víspera las Novedades se pliegan a cinco y el parte entero sigue en «parte» (0098, 65 a)") {
    std::unique_ptr<text::TextGame> game = make(true);
    std::ostringstream out;
    game->intro(out);
    std::ostringstream eve;
    game->execute("dia 200", eve);  // 13 April: the theft (a stop)
    std::ostringstream summer;
    game->execute("dia 200", summer);  // the eve of the summer assembly
    const std::string shown = summer.str();
    const std::size_t news = shown.find("Novedades:\n");
    REQUIRE(news != std::string::npos);
    std::size_t lines = 0;
    for (std::size_t at = shown.find("\n  - ", news); at != std::string::npos && at < shown.find("\n\n", news); at = shown.find("\n  - ", at + 1)) ++lines;
    CHECK(lines == 5);
    CHECK(shown.find("(«novedades» las da todas)") != std::string::npos);
    CHECK(game->last_report().text.find("Novedades:") != std::string::npos);
    CHECK(text::TextGame::count_words(game->last_report().text) > text::TextGame::count_words(shown));
}

TEST_CASE("Tarjetas de los pleitos: mediar, zanjar y dejarlo con la tarjeta dan las mismas órdenes y huella que escribirlas (ADR 0104)") {
    struct Way {
        const char* setup;   // the dispute of the test (with the rank, for zanjar)
        std::size_t first;   // the button of the dispute's card
        const char* typed;   // the command it must equal
    };
    for (const Way way : {Way{"pleito-forzado 43 72 peso 3 testigos", 1, "mediar 1 ninguna"},
                          Way{"pleito-forzado 43 72 peso 3 testigos rango siguen", 2, "zanjar 1 compensar"},
                          Way{"pleito-forzado 43 72 peso 2", 3, ""}}) {
        INFO(way.setup);
        text::GameOptions o = card_options(true);
        o.details = true;  // the test hook
        std::string error;
        std::unique_ptr<text::TextGame> chosen = text::TextGame::create(o, error);
        std::unique_ptr<text::TextGame> written = text::TextGame::create(o, error);
        REQUIRE(chosen != nullptr);
        REQUIRE(written != nullptr);
        std::ostringstream out;
        for (text::TextGame* g : {chosen.get(), written.get()}) {
            g->intro(out);
            play(*g, {"dia", "dia", way.setup});
        }
        // The dispute's card, today (it opened today) and stopping the time (weight 3).
        const auto plea = [&]() -> std::optional<text::TextGame::Card> {
            for (const text::TextGame::Card& c : chosen->cards()) {
                if (c.source == text::card_source::kPlea || c.source == text::card_source::kPleaSide ||
                    c.source == text::card_source::kPleaSettle) {
                    return c;
                }
            }
            return std::nullopt;
        };
        std::optional<text::TextGame::Card> card = plea();
        REQUIRE(card.has_value());
        CHECK(card->source == text::card_source::kPlea);
        CHECK(card->options.size() == 3);
        CHECK(card->options[2].is_default);
        REQUIRE(chosen->choose_card(card->key, way.first, out));
        if (way.typed[0] != '\0') {
            // Mediar and Zanjar open their step; its first button gives the order.
            card = plea();
            REQUIRE(card.has_value());
            CHECK((card->source == text::card_source::kPleaSide || card->source == text::card_source::kPleaSettle));
            CHECK(card->options.back().is_default);  // «Volver»
            CHECK(card->options[0].command == way.typed);
            REQUIRE(chosen->choose_card(card->key, 1, out));
            CHECK_FALSE(plea().has_value());  // the order is given: the card goes
            written->execute(way.typed, out);
        } else {
            CHECK_FALSE(plea().has_value());  // «Dejarlo»: no order, the card goes for today
        }
        REQUIRE(chosen->recorded().size() == written->recorded().size());
        for (std::size_t i = 0; i < chosen->recorded().size(); ++i) {
            CHECK(chosen->recorded()[i].kind == written->recorded()[i].kind);
            CHECK(chosen->recorded()[i].target == written->recorded()[i].target);
            CHECK(chosen->recorded()[i].params == written->recorded()[i].params);
        }
        CHECK(chosen->recorded().size() == (way.typed[0] != '\0' ? 1U : 0U));
        CHECK(hash_after(*chosen, {}) == hash_after(*written, {}));
    }
}
