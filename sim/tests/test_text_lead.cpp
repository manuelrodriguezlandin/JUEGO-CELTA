// The text of the theft after the QA 1 of the 4b, second round (ADR 0063
// §20.13, P1181-P1184): CG1, loading at the stop changes no line (but the
// larder's, a known failure until the E2, P1184); P1100, in Una vida the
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
    return o;
}

std::string run(text::TextGame& game, const std::vector<std::string_view>& commands) {
    std::ostringstream out;
    for (const std::string_view line : commands) {
        if (!game.execute(line, out)) break;
    }
    return out.str();
}

// CG1's known failure (P1184): the memory of the larder (E1) is not saved
// until the E2, so its line «Despensa: …» may change after loading. Every
// other line must be the same, word by word.
std::string without_larder(const std::string& text) {
    std::istringstream in(text);
    std::string out;
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("Despensa: ", 0) == 0) continue;
        out += line + "\n";
    }
    return out;
}

// Saved with «guardar» into a file and loaded as galsim_texto --cargar does
// (its intro is that of a loaded game: the report, or the slot being lived).
std::unique_ptr<text::TextGame> save_and_load(text::TextGame& game, const text::GameOptions& o, const std::string& name,
                                              std::string& intro) {
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "galsim_texto_cg1";
    std::filesystem::create_directories(dir);
    const std::string path = (dir / name).string();
    std::ostringstream said;
    REQUIRE(game.execute("guardar " + path, said));
    REQUIRE(said.str().find("Partida guardada") != std::string::npos);
    std::string error;
    std::unique_ptr<text::TextGame> loaded = text::TextGame::load_file(o, path + ".partida", error);
    REQUIRE_MESSAGE(loaded != nullptr, error);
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
        REQUIRE(stop.find("ROBO DE ESTA NOCHE") != std::string::npos);
        std::string intro;
        const std::unique_ptr<text::TextGame> resumed = save_and_load(*game, o, "robo" + std::to_string(seed), intro);
        // The stop itself, word by word (the rest of the report is that of a
        // new session: the table in full, the news of that day only).
        CHECK(from(intro, "\nROBO DE ESTA NOCHE") == from(stop, "\nROBO DE ESTA NOCHE"));
        const std::string straight = run(*game, {"dia"});
        const std::string loaded = run(*resumed, {"dia"});
        CHECK(without_larder(loaded) == without_larder(straight));
        CHECK(resumed->world().state_hash() == game->world().state_hash());
    }
}

TEST_CASE("P1100, CG1: in Una vida the night of a theft heard whose party you lead stops, and loading there says the same") {
    // Seed 9: the theft of 21 March, heard; Veroblius leads its party.
    const text::GameOptions o = lead_options(9, true);
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    const std::string night = run(*game, {"llevar Veroblius", "seguir", "seguir", "seguir"});
    REQUIRE(night.find("— Noche · 21 de marzo de 300 a. C.") != std::string::npos);
    CHECK(night.find("ROBO DE ESTA NOCHE · Tu casa · la vaca · se fueron hacia donde viven los de abajo") != std::string::npos);
    CHECK(night.find(" · Encabezas tú.") != std::string::npos);
    CHECK(night.find("Si no dices nada: sales tras ellos esta noche con ") != std::string::npos);
    CHECK(night.find("Lo que arriesga cada opción:") != std::string::npos);
    CHECK(night.find("(qué harás si los alcanzáis; si no dices nada, lo decide tu carácter)") != std::string::npos);
    // Saved in the night and loaded: the same night, word by word.
    std::string intro;
    const std::unique_ptr<text::TextGame> resumed = save_and_load(*game, o, "robo_vida", intro);
    const auto told = [](const std::string& text) {  // the night, up to its prompt
        const std::string rest = from(text, "— Noche");
        return rest.substr(0, rest.find("\n> dormir"));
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
    CHECK(straight.find("Esta noche los de abajo se han llevado la vaca de tu casa: juntas gente para salir") != std::string::npos);
    CHECK(straight.find("Juntaste gente y salisteis") != std::string::npos);
    CHECK(straight.find("hablaste con ellos") != std::string::npos);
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
    // Seed 42: the theft of 13 April, nobody heard; Reburrus [7] leads, Vecius [39] does not.
    const text::GameOptions o = lead_options(42, true);
    std::string error;
    const std::unique_ptr<text::TextGame> leader = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(leader != nullptr, error);
    const std::string dawn = run(*leader, {"llevar 7", "dias 30"});
    CHECK(dawn.find("(Se corta el tiempo: esta noche se han llevado ganado y encabezas tú.)") != std::string::npos);
    CHECK(dawn.find("— Mañana · 14 de abril de 300 a. C.") != std::string::npos);
    CHECK(dawn.find("ROBO DE ESTA NOCHE · La casa de Vecius · la vaca") != std::string::npos);
    CHECK(dawn.find("Si no dices nada: juntas gente para salir por la tarde (cinco en total): eres prudente y la casa robada no es la tuya.") !=
          std::string::npos);
    const std::string said = run(*leader, {"perseguir ya", "seguir", "seguir", "seguir"});
    CHECK(said.find("Sales tras ellos al alba.") != std::string::npos);
    CHECK(said.find("Hoy has hecho: perseguir · perseguir") != std::string::npos);  // not «juntar gente»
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
    CHECK(out.find("(Se corta el tiempo: esta noche se han llevado ganado y encabezas tú.)") != std::string::npos);
    const std::string stop = from(out, "ROBO DE ESTA NOCHE");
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
    CHECK(out.find("Postura: Atentos, por el robo (desde mañana, porque lo dices tú).") != std::string::npos);
    CHECK(out.find("Postura: Tranquilos (desde mañana, porque lo dices tú).") != std::string::npos);
    CHECK(out.find("(desde mañana: ") == std::string::npos);
    // Adronus [142], 3 years old, and Meiduena [140], 3: under the working age.
    const std::string roles = run(*game, {"papel 142 salen", "papel 140 salen", "papel 113 salen"});
    CHECK(roles.find("Adronus no puede ser de los que salen: es un niño.") != std::string::npos);
    CHECK(roles.find("Meiduena no puede ser de los que salen: es una niña.") != std::string::npos);
    CHECK(roles.find("a alguien de 10 años solo si lo pide") != std::string::npos);  // 10 to 15, as it was
}
