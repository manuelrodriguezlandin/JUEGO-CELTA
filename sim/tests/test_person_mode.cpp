// The person mode of the text prototype (contract necesidades-y-persona §11-§16,
// B1; ADR 0050): V1-V9 of §16. V10 (the cost of a view) is measured by
// galsim_bench --fundacion --texto (ctest rendimiento_texto).
#include <doctest.h>

#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "text_game.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

std::unique_ptr<text::TextGame> new_game(std::uint64_t seed = 42, bool sites = true) {
    text::GameOptions o;
    o.seed = seed;
    o.founding.sites = sites;
    o.data_dir = GALSIM_DATA_DIR;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    return game;
}

SettlementId castro_of(const World& world) {
    for (const Settlement& s : world.settlements().all()) {
        if (s.name == "Castrolandín") return s.id;
    }
    return kNoSettlement;
}

// The first adult of Castrolandín of the wanted sex (any if none wanted).
PersonId adult(const World& world, int sex = -1) {
    const SettlementId castro = castro_of(world);
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home != castro || People::age_years(p, world.days_elapsed()) < 18) continue;
        if (sex >= 0 && static_cast<int>(p.sex) != sex) continue;
        return id;
    }
    return kNobody;
}

void run(text::TextGame& game, const std::vector<std::string>& commands, std::ostream& out) {
    for (const std::string& c : commands) REQUIRE(game.execute(c, out));
}

std::int64_t count_events(const World& world, std::uint32_t kind, PersonId subject) {
    std::int64_t n = 0;
    for (const Event& e : world.events().events()) n += e.kind == kind && e.subject == subject ? 1 : 0;
    return n;
}

}  // namespace

TEST_CASE("V1: leading someone without straying changes nothing") {
    std::unique_ptr<text::TextGame> plain = new_game();
    std::unique_ptr<text::TextGame> led = new_game();
    std::ostringstream out;
    const PersonId id = adult(led->world());
    REQUIRE(id != kNobody);
    run(*led, {"llevar " + std::to_string(id)}, out);
    for (int d = 0; d < 20; ++d) run(*led, {"seguir", "seguir", "seguir", "dormir"}, out);
    run(*led, {"dias 10", "soltar"}, out);
    REQUIRE(led->led() == kNobody);
    while (plain->day() < led->day()) run(*plain, {"dia 1"}, out);
    CHECK(plain->day() == led->day());
    CHECK(plain->world().state_hash() == led->world().state_hash());
    CHECK(led->recorded().empty());
}

TEST_CASE("V2 and V3: a led day with decisions repeats from its orders and survives a save in the afternoon") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> straight = new_game(7);
    run(*straight, {"dia 30"}, out);
    const PersonId id = adult(straight->world());
    const PersonId other = adult(straight->world(), static_cast<int>(Sex::Female)) == id
                               ? adult(straight->world(), static_cast<int>(Sex::Male))
                               : adult(straight->world(), static_cast<int>(Sex::Female));
    REQUIRE(id != kNobody);
    const std::vector<std::string> morning = {"llevar " + std::to_string(id), "no-comer", "seguir", "hacer descansar",
                                              "hablar " + std::to_string(other) + " como-esta",
                                              "hablar " + std::to_string(other) + " ayuda"};
    const std::vector<std::string> rest = {"seguir", "comer-poco", "seguir", "velar", "seguir", "dormir-aqui",
                                           "dias 3", "soltar", "dia 2"};
    std::ostringstream morning_out;
    run(*straight, morning, morning_out);
    // «hablar» with someone who is not with her is said before spending anything (QA 2 of Uxía).
    std::int64_t absent = 0;
    for (std::size_t at = morning_out.str().find("no está contigo ahora"); at != std::string::npos;
         at = morning_out.str().find("no está contigo ahora", at + 1)) {
        ++absent;
    }
    // V3: the same game cut in the afternoon, saved and loaded.
    std::unique_ptr<text::TextGame> cut = new_game(7);
    run(*cut, {"dia 30"}, out);
    run(*cut, morning, out);
    const std::vector<std::byte> bytes = cut->save();
    text::GameOptions o;
    o.data_dir = GALSIM_DATA_DIR;
    std::string error;
    std::unique_ptr<text::TextGame> resumed = text::TextGame::load(o, bytes, error);
    REQUIRE_MESSAGE(resumed != nullptr, error);
    CHECK(resumed->led() == id);
    CHECK(resumed->living_slot() == cut->living_slot());
    CHECK(resumed->decisions().size() == cut->decisions().size());
    CHECK(resumed->lived_hash(2) == cut->lived_hash(2));
    run(*straight, rest, out);
    run(*resumed, rest, out);
    CHECK(resumed->world().state_hash() == straight->world().state_hash());
    CHECK(format_order_script(resumed->recorded()) == format_order_script(straight->recorded()));
    // V2: the orders repeat the game (as galsim_texto --repetir and galsim --ordenes).
    REQUIRE(straight->recorded().size() >= 5);
    std::unique_ptr<text::TextGame> again = new_game(7);
    OrderScript script;
    script.orders.assign(straight->recorded().begin(), straight->recorded().end());
    REQUIRE(again->replay(script, straight->day(), out, error));
    CHECK(again->world().state_hash() == straight->world().state_hash());
    std::int64_t talks = count_events(straight->world(), event_kind::kConversation, id) +
                         count_events(straight->world(), event_kind::kHelpAsked, id);
    CHECK(talks + absent == 2);
}

TEST_CASE("V4: a decision never changes what was already lived (everyone's slots)") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> game = new_game(11);
    run(*game, {"dia 20"}, out);
    const PersonId id = adult(game->world());
    REQUIRE(id != kNobody);
    run(*game, {"llevar " + std::to_string(id)}, out);
    std::uint64_t lcg = 12345;
    const auto next = [&](std::uint64_t n) {
        lcg = lcg * 6364136223846793005ULL + 1442695040888963407ULL;
        return (lcg >> 33) % n;
    };
    const std::vector<std::string> choices = {"hacer descansar", "ir campos", "ir bosque", "hacer moler",
                                              "hacer acarrear", "no-comer", "comer-poco", "secarse", "aguantar",
                                              "hablar " + std::to_string(adult(game->world(), 0)) + " ayuda",
                                              "hablar " + std::to_string(adult(game->world(), 1)) + " cuidame"};
    int checks = 0;
    for (int day = 0; day < 40 && game->led() != kNobody; ++day) {
        for (std::size_t slot = 0; slot < 3; ++slot) {
            const std::size_t decisions = next(3);
            for (std::size_t k = 0; k < decisions; ++k) {
                const std::uint64_t before = game->lived_hash(slot);
                run(*game, {choices[next(choices.size())]}, out);
                CHECK(game->lived_hash(slot) == before);
                ++checks;
            }
            run(*game, {"seguir"}, out);
        }
        run(*game, {next(4) == 0 ? "velar" : "dormir"}, out);
    }
    CHECK(checks > 40);
}

TEST_CASE("V5: the idler rests a week; the family notices from the third slot; he ends rested") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> game = new_game();
    run(*game, {"dia 40"}, out);
    const PersonId id = adult(game->world(), static_cast<int>(Sex::Male));
    REQUIRE(id != kNobody);
    run(*game, {"llevar " + std::to_string(id)}, out);
    std::ostringstream week;
    for (int d = 0; d < 7; ++d) {
        run(*game, {"descansar", "seguir", "descansar", "seguir", "descansar", "dormir"}, week);
    }
    CHECK(count_events(game->world(), event_kind::kSlotNeglected, id) >= 7);
    CHECK(week.str().find("Los tuyos no te dicen nada") != std::string::npos);
    CHECK(game->needs()->morning_level(id).value() >= Fixed::from_int(90));
    CHECK(count_events(game->world(), event_kind::kDeath, id) == 0);
}

TEST_CASE("V6: the person who does not eat goes hungry like anyone else") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> game = new_game();
    run(*game, {"dia 10"}, out);
    const PersonId id = adult(game->world());
    REQUIRE(id != kNobody);
    run(*game, {"llevar " + std::to_string(id)}, out);
    for (int d = 0; d < 21 && game->led() == id; ++d) {
        run(*game, {"no-comer", "seguir", "no-comer", "seguir", "seguir", "dormir"}, out);
    }
    REQUIRE(game->led() == id);
    INFO("hunger " << game->food()->hunger_of(id));
    CHECK(game->food()->hunger_of(id) == 21);
    CHECK(game->food()->work_factor(id) == game->food()->data().params.work_hunger_mid);
    run(*game, {"dias 1"}, out);
    CHECK(game->food()->hunger_of(id) == 20);
}

TEST_CASE("V7: three nights awake exhaust; two good nights bring her back") {
    std::ostringstream out;
    // Colocar off (P1487): the days of this woman were found before it; with it her third day is
    // light (the agenda rests her, P380) and the third night costs less. Colocar is not what it checks.
    std::unique_ptr<text::TextGame> game = new_game(42, false);
    run(*game, {"dia 40"}, out);
    const PersonId id = adult(game->world(), static_cast<int>(Sex::Female));
    REQUIRE(id != kNobody);
    run(*game, {"llevar " + std::to_string(id)}, out);
    const NeedsParams& p = game->needs()->data().params;
    std::vector<Fixed> mornings;
    for (int d = 0; d < 3; ++d) {
        run(*game, {"seguir", "seguir", "seguir", "velar"}, out);
        mornings.push_back(game->needs()->morning_level(id).value());
    }
    // P418: each night awake also costs coste_velar (12): very tired after
    // the 2nd night and exhausted during the 4th day (contract §16, V7).
    INFO("mornings " << mornings[0].to_double() << " " << mornings[1].to_double() << " " << mornings[2].to_double());
    CHECK(mornings[1] < p.level_very);
    // Exhausted as the 4th day begins (57.7, 21.4 and 9.8 in the morning); the
    // agenda then rests her more (P380), and two good nights bring her back.
    CHECK(mornings[2] < p.level_exhausted);
    CHECK(game->needs()->work_factor(game->world(), id, 0) <= Fixed::lit(0.5));
    run(*game, {"seguir", "seguir", "seguir", "dormir"}, out);
    run(*game, {"seguir", "seguir", "seguir", "dormir"}, out);
    INFO("morning after two nights " << game->needs()->morning_level(id).value().to_double());
    CHECK(game->needs()->morning_level(id).value() > Fixed::from_int(50));
}

TEST_CASE("V8 and V9: a night at the open in winter, and the impossible slots refused with their reason") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> game = new_game();
    // V9 in spring: no reaping in March, and nothing for a dead person.
    const PersonId id = adult(game->world());
    REQUIRE(id != kNobody);
    run(*game, {"llevar " + std::to_string(id)}, out);
    std::ostringstream refused;
    run(*game, {"hacer segar_trillar"}, refused);
    CHECK(refused.str().find("En esta época no toca") != std::string::npos);
    CHECK(game->decisions().empty());
    run(*game, {"soltar"}, out);
    // V8: January, the evening in the forest and the night there.
    while (month_of(date_from_days(game->world().config().start_year, game->world().days_elapsed() + 1).day_of_year) != 0) {
        run(*game, {"semana 1"}, out);
    }
    const PersonId winter = adult(game->world());
    REQUIRE(winter != kNobody);
    run(*game, {"llevar " + std::to_string(winter), "seguir", "seguir", "ir bosque", "dormir-aqui"}, out);
    const NeedsSystem::PersonNeeds* n = game->needs()->person(winter);
    REQUIRE(n != nullptr);
    CHECK(n->site == needs_code::kOpenAir);
    CHECK(n->cold > 6);
    CHECK(n->sleep_quality <= Fixed::lit(0.6));
    CHECK(n->cold_nights >= 1);
    run(*game, {"soltar"}, out);
}

TEST_CASE("A save of the person mode with a led person that does not fit is refused as damaged (robustness)") {
    std::ostringstream out;
    std::unique_ptr<text::TextGame> game = new_game();
    const PersonId id = adult(game->world());
    run(*game, {"llevar " + std::to_string(id), "hacer descansar"}, out);
    std::vector<std::byte> bytes = game->save();
    text::GameOptions o;
    o.data_dir = GALSIM_DATA_DIR;
    std::string error;
    REQUIRE(text::TextGame::load(o, bytes, error) != nullptr);
    // The led person sits right after the envelope header (magic, version, seed,
    // year, sizes, history, attempts, castros and start day: 52 bytes).
    const auto reseal = [](std::vector<std::byte> b) {
        b.resize(b.size() - 8);
        const std::uint64_t sum = text::TextGame::checksum(b);
        for (int i = 0; i < 8; ++i) b.push_back(static_cast<std::byte>((sum >> (8 * i)) & 0xFF));
        return b;
    };
    for (const std::uint8_t bad : {std::uint8_t{0xEE}, std::uint8_t{0}}) {
        std::vector<std::byte> broken = bytes;
        broken[52] = std::byte{bad};
        broken[53] = std::byte{0x7F};
        error.clear();
        CHECK(text::TextGame::load(o, reseal(broken), error) == nullptr);
        CHECK(error.find("dañado") != std::string::npos);
    }
    std::vector<std::byte> slot = bytes;
    slot[56] = std::byte{9};  // slot 9
    CHECK(text::TextGame::load(o, reseal(slot), error) == nullptr);
}
