// The text of the theft after the QA 1 of the 4b, second round (ADR 0063
// §20.13, P1181-P1184): CG1, loading at the stop changes no line (the
// larder's too since the despensa v2, D2, P1184); P1100, in Una vida the
// person who leads the party decides the chase and the encounter; Iria's two
// changes of wording (the stance said for tomorrow, a child in a role).
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "temp_dir.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"
#include "text_game.hpp"

using namespace galsim;

namespace {

text::GameOptions lead_options(std::uint64_t seed, bool life) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.neighbours = true;
    if (life) o.founding.mode = play_mode::kLife;
    // The night of the theft of seed 9 (Veroblius, 21 March) is a history of before colocar's second
    // round (P1603), like robo_vida.txt in ctest: without colocar, the first free solar.
    if (seed == 9) o.founding.sites = false;
    // The histories of these seeds are of before the weddings with the neighbours (ADR 0094).
    o.founding.neighbour_weddings = false;
    return o;
}

// These scenes were written when «seguir» at night said only «Ya es de noche…»; since P1300 it
// sleeps, so a «seguir» given at night is skipped (it did nothing then).
std::string run(text::TextGame& game, const std::vector<std::string_view>& commands) {
    std::ostringstream out;
    for (const std::string_view line : commands) {
        if (line == "seguir" && game.life_mode() && game.led() != kNobody && game.living_slot() >= agenda_code::kSlots) continue;
        if (!game.execute(line, out)) break;
    }
    return out.str();
}

// Saved with «guardar» into a file and loaded as galsim_texto --cargar does
// (its intro is that of a loaded game: the report, or the slot being lived).
std::unique_ptr<text::TextGame> save_and_load(text::TextGame& game, const text::GameOptions& o, const std::string& name,
                                              std::string& intro) {
    const std::filesystem::path dir = galsim::test::unique_temp_dir("galsim_texto_cg1");  // unique: two test runs at once
    std::filesystem::create_directories(dir);
    const std::string path = (dir / name).string();
    std::ostringstream said;
    REQUIRE(game.execute("guardar " + path, said));
    REQUIRE(said.str().find("Partida guardada") != std::string::npos);
    std::string error;
    std::unique_ptr<text::TextGame> loaded = text::TextGame::load_file(o, path + ".partida", error);
    REQUIRE_MESSAGE(loaded != nullptr, error);
    std::filesystem::remove_all(dir);  // loaded: the file is no longer needed
    std::ostringstream out;
    loaded->intro(out);
    intro = out.str();
    return loaded;
}

// From the first line that starts with `mark` to the end.
std::string from(const std::string& text, std::string_view mark) {
    const std::size_t at = text.find(mark);
    return at == std::string::npos ? std::string() : text.substr(at);
}

}  // namespace

TEST_CASE("CG1 (P1101, P1184): saved at the stop of a theft and loaded, the stop and the next parte say the same") {
    // Seeds 42 (13 April, nobody heard), 9 (21 March, heard) and 1 (a stop after months).
    for (const std::uint64_t seed : {42U, 9U, 1U}) {
        CAPTURE(seed);
        const text::GameOptions o = lead_options(seed, false);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::string stop;
        for (int i = 0; i < 400 && game->stats().theft_stops == 0; ++i) stop = run(*game, {"seguir hasta aviso"});
        REQUIRE(game->stats().theft_stops == 1);
        REQUIRE(stop.find("\nROBO DE ") != std::string::npos);
        std::string intro;
        const std::unique_ptr<text::TextGame> resumed = save_and_load(*game, o, "robo" + std::to_string(seed), intro);
        // The stop itself, word by word (the rest of the report is that of a
        // new session: the table in full, the news of that day only).
        CHECK(from(intro, "\nROBO DE ") == from(stop, "\nROBO DE "));
        const std::string straight = run(*game, {"dia"});
        const std::string loaded = run(*resumed, {"dia"});
        CHECK(loaded == straight);  // P1184 closed by the despensa v2 (D2): the larder's line too
        CHECK(resumed->world().state_hash() == game->world().state_hash());
    }
}

TEST_CASE("P1100, CG1: in Una vida the night of a theft heard whose party you lead stops, and loading there says the same") {
    // Seed 9: the theft of 21 March, heard (two cows since P1434); Veroblius leads its party.
    const text::GameOptions o = lead_options(9, true);
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string night = run(*game, {"llevar Veroblius", "seguir", "seguir", "seguir"});
    REQUIRE(night.find("— Noche · 21 de marzo de 300 a. C.") != std::string::npos);
    CHECK(night.find("ROBO DE ESTA NOCHE · Tu casa · las dos vacas · se fueron hacia donde viven los de abajo") != std::string::npos);
    CHECK(night.find(" · Encabezas tú.") != std::string::npos);
    CHECK(night.find("Si no dices nada: sales tras ellos esta noche con ") != std::string::npos);
    CHECK(night.find("Lo que arriesga cada opción:") != std::string::npos);
    CHECK(night.find("(qué harás si los alcanzáis; si no dices nada, lo decide tu carácter)") != std::string::npos);
    // Saved in the night and loaded: the same night, word by word.
    std::string intro;
    const std::unique_ptr<text::TextGame> resumed = save_and_load(*game, o, "robo_vida", intro);
    const auto told = [](const std::string& text) {  // the night, up to its prompt
        const std::string rest = from(text, "— Noche");
        return rest.substr(0, rest.find("\n> "));
    };
    CHECK(told(intro) == told(night));
    CHECK_FALSE(told(night).empty());
    // Deciding: the last «perseguir» counts; the next day both tell the same.
    const std::vector<std::string_view> decide = {"perseguir ya", "encuentro hablar", "perseguir juntar 3", "dormir",
                                                  "seguir", "seguir", "seguir", "dormir"};
    const std::string straight = run(*game, decide);
    const std::string loaded = run(*resumed, decide);
    CHECK(loaded == straight);
    CHECK(straight.find("Si los alcanzáis, hablarás con ellos: devolverán al menos la mitad, y lo demás se reclamará.") != std::string::npos);
    CHECK(straight.find("Anoche los de abajo se llevaron las dos vacas de tu casa: juntas gente para salir") != std::string::npos);
    CHECK(straight.find("Juntaste gente y salisteis") != std::string::npos);
    // Calidad 0082: with grinding as strength work the party of seed 9 no longer reaches them
    // («ya» goes out with two); the talk with the thieves lost its scenario here.
    CHECK(straight.find("Llegasteis tarde: con lo que tardasteis en salir, ya no había a quién alcanzar") != std::string::npos);  // QA 2, point 1: no name
    CHECK(resumed->world().state_hash() == game->world().state_hash());
    std::size_t applied = 0;
    for (const Order& order : game->world().orders().all()) {
        if (order.kind == order_kind::kChase || order.kind == order_kind::kEncounter) {
            CHECK(order.status == OrderStatus::kApplied);
            ++applied;
        }
    }
    CHECK(applied == 2);  // one of each: the last said
}

TEST_CASE("P1100: at dawn after a theft nobody heard, the leader decides; anyone else is told who does") {
    // Seed 42: the theft of 13 April, nobody heard; Reburrus [7] leads, Vecius [39] does not. A history of
    // before colocar's QA 6 (P1614 moves the founding and the rain of the trail): the first free solar.
    text::GameOptions o = lead_options(42, true);
    o.founding.sites = false;
    std::string error;
    const std::unique_ptr<text::TextGame> leader = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(leader != nullptr, error);
    const std::string dawn = run(*leader, {"llevar 7", "dias 30"});
    CHECK(dawn.find("(Se corta el tiempo: al alba se ve que anoche se llevaron ganado, y encabezas tú.)") != std::string::npos);
    CHECK(dawn.find("— Mañana · 14 de abril de 300 a. C.") != std::string::npos);
    // E3 (Iria, 20-12): at dawn, «anoche».
    // 0085 (P1413): it rained that night; nobody knows who it was.
    // QA 2 of the theft, point 11: titled as in El común.
    CHECK(dawn.find("ROBO DE ANOCHE · La casa de Vecius · la vaca · nadie lo oyó; al alba: la lluvia borra las huellas · Encabezas tú.") !=
          std::string::npos);
    CHECK(dawn.find("> perseguir · encuentro · seguir") != std::string::npos);  // E8
    CHECK(dawn.find("Si no dices nada: juntas gente para salir por la tarde (cinco en total): eres prudente y la casa robada no es la tuya.") !=
          std::string::npos);
    const std::string said = run(*leader, {"perseguir ya", "seguir", "seguir", "seguir"});
    CHECK(said.find("Sales tras ellos al alba.") != std::string::npos);
    CHECK(said.find("Esta mañana: perseguir fuera.") != std::string::npos);  // E10
    CHECK(said.find("Hoy has hecho: perseguir (todo el día)") != std::string::npos);  // not «juntar gente»; P1541: once
    CHECK(said.find("Saliste tras ellos con ") != std::string::npos);

    const std::unique_ptr<text::TextGame> other = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(other != nullptr, error);
    const std::string not_mine = run(*other, {"llevar 39", "dias 24", "perseguir ya"});
    CHECK(not_mine.find("encabezas tú") == std::string::npos);
    CHECK(not_mine.find("Eso lo decide Reburrus [7], que encabeza.") != std::string::npos);
}

TEST_CASE("P1186: a theft heard whose night passed with «dias» stops at dawn, without «esta noche»") {
    // Seed 9: the theft of 21 March, heard; Veroblius leads. «dias» does not live the night.
    const text::GameOptions o = lead_options(9, true);
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string out = run(*game, {"llevar Veroblius", "dias 5"});
    CHECK(out.find("(Se corta el tiempo: anoche se oyó que se llevaban ganado, y encabezas tú.)") != std::string::npos);
    const std::string stop = from(out, "ROBO DE ANOCHE");
    REQUIRE_FALSE(stop.empty());
    CHECK(stop.find("se fueron hacia donde viven los de abajo (se oyó de noche) · Encabezas tú.") != std::string::npos);
    CHECK(stop.find("Si no dices nada: sales tras ellos de noche, en cuanto se oyó, con ") != std::string::npos);
    CHECK(stop.find("esta noche") == std::string::npos);
    const std::string said = run(*game, {"perseguir ya"});
    CHECK(said.find("Sales tras ellos de noche, en cuanto se oyó.") != std::string::npos);
}

TEST_CASE("Iria (tablón 19-12): the stance said for tomorrow, and a child in a role") {
    const text::GameOptions o = lead_options(42, false);
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string out = run(*game, {"seguir hasta aviso", "dia", "postura atentos", "postura", "postura tranquilos", "postura"});
    CHECK(out.find("Atentos sigue. Hasta el 29 de mayo de 300 a. C. sigue por el robo, sin coste; desde ese día seguirá porque lo dices tú, y si pasan treinta días sin un robo, las casas te escucharán menos.") !=
          std::string::npos);  // P1190 (Iria, 20-12)
    CHECK(out.find("Postura: Tranquilos (desde mañana, porque lo dices tú).") != std::string::npos);
    CHECK(out.find("(desde mañana: ") == std::string::npos);
    // E14 (Iria, 20-12): under 14, a child (Adronus [142] and Meiduena [140], 3; Camalus [113], 10; Camala [104], 13).
    const std::string roles = run(*game, {"papel 142 salen", "papel 140 salen", "papel 113 salen", "papel 104 salen"});
    CHECK(roles.find("Adronus no puede ser de los que salen: es un niño.") != std::string::npos);
    CHECK(roles.find("Meiduena no puede ser de los que salen: es una niña.") != std::string::npos);
    CHECK(roles.find("Camalus [113] no puede ser de los que salen: es un niño.") != std::string::npos);
    CHECK(roles.find("no puede ser de los que salen: es una niña.\n") != std::string::npos);
    CHECK(roles.find("a una mujer solo si lo pide") == std::string::npos);
}

TEST_CASE("E1 (Uxía's QA 2): in Una vida a game saved after «perseguir» and «encuentro» loads and goes on the same") {
    // Seed 9, Veroblius: the night of the theft heard, and the dawn after a night passed with «dias».
    for (const bool night : {true, false}) {
        CAPTURE(night);
        const text::GameOptions o = lead_options(9, true);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        if (night) {
            (void)run(*game, {"llevar Veroblius", "seguir", "seguir", "seguir"});
        } else {
            (void)run(*game, {"llevar Veroblius", "dias 1"});
        }
        const std::string said = run(*game, {"perseguir juntar 4", "encuentro hablar"});
        REQUIRE(said.find("No puede ser") == std::string::npos);
        std::string intro;
        const std::unique_ptr<text::TextGame> resumed = save_and_load(*game, o, night ? "e1_noche" : "e1_alba", intro);
        CHECK(intro.find("Ya has dicho «perseguir: juntar cuatro».") != std::string::npos);  // E11
        CHECK(intro.find("Ya has dicho «encuentro: hablar».") != std::string::npos);
        const std::vector<std::string_view> rest = {"dormir", "seguir", "seguir", "seguir", "dormir", "dias 2"};
        const std::string straight = night ? run(*game, rest) : run(*game, {"seguir", "seguir", "seguir", "dormir", "dias 2"});
        const std::string loaded = night ? run(*resumed, rest) : run(*resumed, {"seguir", "seguir", "seguir", "dormir", "dias 2"});
        CHECK(loaded == straight);
        CHECK(resumed->world().state_hash() == game->world().state_hash());
    }
}

TEST_CASE("E2, P1191 (Uxía's QA 2): when the person you live dies, the day closes and her life goes on in her child") {
    // Seed 12: Albura [5] dies on 7 May 299; her son Caturo [99] is 13.
    const text::GameOptions o = lead_options(12, true);
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    (void)run(*game, {"llevar 5", "dias 411"});
    std::string out;
    for (int i = 0; i < 12 && game->stats().relays == 0; ++i) out += run(*game, {i % 4 == 3 ? "dormir" : "seguir"});
    CHECK(game->stats().relays == 1);
    CHECK(out.find("Hoy no tienes nada que hacer") == std::string::npos);
    CHECK(out.find("Ha muerto Albura, a los 37 años") != std::string::npos);
    CHECK(out.find("Sigues como Caturo, su hijo, de 13 años.") != std::string::npos);
    CHECK(game->led() == 99);
    CHECK(game->relay_circle() == 0);
    const std::string next = run(*game, {"seguir", "seguir"});
    CHECK(next.find("Caturo") != std::string::npos);
}

TEST_CASE("E4, E6 (Uxía's QA 2): «dias» does not cut again after the stop seen at night; a theft nobody heard is not known at night") {
    {
        const text::GameOptions o = lead_options(9, true);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        const std::string out = run(*game, {"llevar Veroblius", "seguir", "seguir", "seguir", "perseguir dejar", "dias 3"});
        CHECK(out.find("Nadie sale tras ellos: tu casa lo reclamará.") != std::string::npos);
        // After the stop seen at night, «dias» does not cut again (a chat of the first day may).
        CHECK(out.find("(Se corta el tiempo", out.find("Nadie sale tras ellos")) == std::string::npos);
        CHECK(out.find("ROBO DE ANOCHE") == std::string::npos);
    }
    {
        // Seed 42: the theft of 13 April, nobody heard; Vecius [39] does not lead.
        const text::GameOptions o = lead_options(42, true);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        const std::string night = run(*game, {"llevar 39", "dias 23", "seguir", "seguir", "seguir", "perseguir ya"});
        REQUIRE(night.find("— Noche · 13 de abril de 300 a. C.") != std::string::npos);
        CHECK(night.find("No hay ningún robo que perseguir ahora.") != std::string::npos);
        CHECK(night.find("Eso lo decide") == std::string::npos);
    }
}

TEST_CASE("JU1 (P1189): «juntar» with no more than «ya» warns and applies; with more it does not warn; never without «ya»") {
    {
        const text::GameOptions o = lead_options(9, true);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        // Calidad 0082: «ya» goes out two now (grinding as strength work moves the day of the house).
        const std::string stop = run(*game, {"llevar Veroblius", "seguir", "seguir", "seguir"});
        CHECK(stop.find("perseguir juntar <n> (para ir más, de tres a ocho; salís más tarde)") != std::string::npos);
        const std::string few = run(*game, {"perseguir juntar 2"});
        CHECK(few.find("Juntas a dos, pero con «ya» saldríais ahora dos: no ganáis gente, solo salís más tarde. Para ir más, juntar tres o más.") !=
              std::string::npos);
        const std::string more = run(*game, {"perseguir juntar 5"});
        CHECK(more.find("Juntas a cinco y salís a media mañana: vais más, pero os sacan más ventaja.") != std::string::npos);
        std::size_t chases = 0;
        for (const OrderRequest& r : game->decisions()) chases += r.kind == order_kind::kChase ? 1U : 0U;
        CHECK(chases == 1);  // applied, the last one
    }
    {
        // Nobody heard (seed 42, Reburrus at dawn): no «ya» to compare with.
        const text::GameOptions o = lead_options(42, true);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        const std::string stop = run(*game, {"llevar 7", "dias 30"});
        CHECK(stop.find("perseguir juntar <n> (de dos a ocho; salís más tarde)") != std::string::npos);
        const std::string two = run(*game, {"perseguir juntar 2"});
        CHECK(two.find("pero con «ya»") == std::string::npos);
    }
    {
        // El común, seed 9: the stop and the answer in third person.
        const text::GameOptions o = lead_options(9, false);
        std::string error;
        const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::string stop;
        for (int i = 0; i < 40 && game->stats().theft_stops == 0; ++i) stop = run(*game, {"seguir hasta aviso"});
        CHECK(stop.find("salen más tarde)") != std::string::npos);
        const std::string few = run(*game, {"perseguir juntar 2"});
        CHECK(few.find("Juntarán a dos, pero con «ya» saldrían ahora") != std::string::npos);
    }
}


// Calidad 0082 (6): «hablaste con ellos» when she leads the party, they reach the thieves and she
// said «encuentro hablar». Seed 14 (seed 34 until the mourning of the house, P1587-P1591, moved the agenda; seed 50 until the QA 3 of the theft, ADR 0063 §21.20: one 10g line a step and case
// to her moves the chats and the log; seed 34 until the QA 2 of the theft, ADR 0063 §21.13: the new
// cases, clues and 10g move the log; seed 62 until ADR 0063 §21.5, the investigation's QA 1; seed 11 until P1411 and P1432, the enclosure and the clue of the speech,
// moved the log of the thefts; seed 9 until P1403, the pile's line with no work, moved the agenda again; seed 2 until P1352, the stores that stop), the first card: at each theft she leads («dias» stops there),
// «perseguir ya» and «encuentro hablar»; the party that reaches the thieves talks with them (found
// by playing the seeds from 1; seed 18 of calidad 0082c changed with calidad 0082 d, B2: a death
// told once changes the chats and, with them, the castro; seed 4 of calidad 0082 d changed with
// calidad 0082 e: the slaughter's event 77 moves the draws of the thefts; seed 34 of calidad 0082 e changed
// with the mourning and the QA 5 of the theft: the claim for a life by the house he lived in, P1601).
TEST_CASE("Calidad 0082: in Una vida the party you lead reaches the thieves and you talk with them") {
    std::string error;
    // Seed 34 until colocar (P1487) and the mourning (P854-P856) moved the castro: 51; 51 until
    // colocar's second round (P1603: the year 1 offers the first enclosure): 72 (the mourning's second
    // delivery chose 19 without colocar's rounds; with both, 72 still reaches them); 72 until
    // P1629-P1630 (the day of a death in the agenda): 2; 2 until the E3c (the table in Una vida, with
    // the wait of P1644) and the people from outside (ADR 0091, on in the text game) moved the day: 1.
    // 1 until the data of the PC sources (P1632-P1637; her two parties no longer talk): 14, Cilenus.
    // On 6-XI-300 he leads after the cow of Clutamus's house and they are more (he sends back); on
    // 16-I-298, after the two cows of Corollea's house, he goes with Caturo [29] and Viriatus,
    // reaches those from below, talks with them and they give back one of two.
    // 14 until P1830 (the castro gathered in the croa the evening of each assembly moved the castro): 50,
    // found by playing the seeds from 1 (none of 1-49 reaches and talks).
    // 50 until the danger of 0016 (economia.md §20, P1853-P1856: the hunger by stretches, the conception and
    // the wedding put off, the events 181-182 move the log and the thefts): 19, found by playing the seeds from 1.
    text::GameOptions o = lead_options(19, true);
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    (void)run(*game, {"elegir 1"});
    bool talked = false;
    std::size_t stops = 0;
    for (int i = 0; i < 40 && !talked && game->led() != kNobody; ++i) {
        if (run(*game, {"dias 30"}).find("perseguir · encuentro") == std::string::npos) continue;
        ++stops;
        const std::string said = run(*game, {"perseguir ya", "encuentro hablar", "seguir", "seguir", "seguir", "dormir", "seguir", "seguir", "seguir", "dormir"});
        talked = said.find("Alcanzasteis a ") != std::string::npos && said.find("; hablaste con ellos") != std::string::npos;  // P1474
    }
    MESSAGE("thefts she led: " << stops);
    CHECK(talked);
}


TEST_CASE("ADR 0099, tercera parte: en Una vida, el robo que encabezas sale en tarjetas; elegir da lo mismo que escribir") {
    // Seed 9, the night of 21 March: Veroblius leads the party of the theft heard of his house (P1100).
    const text::GameOptions o = lead_options(9, true);
    std::string error;
    const std::unique_ptr<text::TextGame> cards = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(cards != nullptr, error);
    run(*cards, {"llevar Veroblius", "seguir", "seguir", "seguir"});
    std::vector<text::TextGame::Card> queue = cards->cards();
    REQUIRE(queue.size() >= 3);
    REQUIRE(queue[0].source == text::card_source::kTheft);
    CHECK(queue[0].title == "Robo de esta noche");
    CHECK(queue[0].situation.find("Aún podéis salir esta noche.") != std::string::npos);
    REQUIRE(!queue[0].chips.empty());
    CHECK(queue[0].chips[0].text == "encabezas tú");
    CHECK(queue[0].if_not.rfind("sales esta noche con ", 0) == 0);
    CHECK(queue[0].why.find("Encabezas tú.") != std::string::npos);
    CHECK(queue[1].source == text::card_source::kTheftMet);
    CHECK(queue[1].if_not == "lo decide tu carácter al verlos.");
    CHECK(queue[2].source == text::card_source::kTheftDrop);
    // «Hablar» on «Si los alcanzáis» (4 buttons; the folded ones are 5 and 6): «encuentro hablar», as robo_vida.txt.
    std::ostringstream out;
    REQUIRE(queue[1].options[1].command == "encuentro hablar");
    REQUIRE(cards->choose_card(queue[1].key, 2, out));
    CHECK(cards->cards().size() == queue.size() - 1);

    const std::unique_ptr<text::TextGame> written = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(written != nullptr, error);
    run(*written, {"llevar Veroblius", "seguir", "seguir", "seguir", "encuentro hablar"});
    run(*cards, {"dormir", "seguir", "seguir"});
    run(*written, {"dormir", "seguir", "seguir"});
    CHECK(cards->world().state_hash() == written->world().state_hash());
}
