#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/epochs.hpp"
#include "galsim/json.hpp"
#include "galsim/names.hpp"
#include "galsim/random.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

NameLoadResult from_text(std::string_view text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return names_from_json(*parsed.value);
}

NameTable shipped_names() {
    const NameLoadResult loaded = load_names(std::string(GALSIM_DATA_DIR) + "/nombres.json");
    INFO(loaded.error);
    REQUIRE(loaded);
    return *loaded.table;
}

}  // namespace

TEST_CASE("The shipped name table loads and only offers names where they are attested") {
    const NameTable table = shipped_names();
    REQUIRE(table.all().size() >= 12);  // List A of docs/historia/pueblos-y-onomastica.md §4.5.

    const PersonalName* reburrus = table.find("reburrus");
    const PersonalName* boutia = table.find("boutia");
    REQUIRE(reburrus != nullptr);
    REQUIRE(boutia != nullptr);
    CHECK(reburrus->name == "Reburrus");
    CHECK(reburrus->sex == Sex::Male);
    CHECK(boutia->sex == Sex::Female);
    CHECK(reburrus->weight > table.find("nicer")->weight);  // Very frequent vs occasional.
    CHECK(table.find("tancinus") == nullptr);              // Lusitanian only: excluded on purpose.
    CHECK(table.find("avelea") == nullptr);                // Lusitanian too (Gallego Franco 2024).

    // Every epoch a name refers to exists, and none predates the Iron Age:
    // no personal name is known for the Neolithic, Chalcolithic or Bronze Age.
    const EpochLoadResult epochs = load_epochs(std::string(GALSIM_DATA_DIR) + "/epocas.json");
    REQUIRE(epochs);
    const Epoch* iron_i = epochs.table->find("hierro_i");
    REQUIRE(iron_i != nullptr);
    std::size_t reconstructed = 0;
    for (const PersonalName& name : table.all()) {
        INFO(name.id);
        for (const std::string& epoch_id : name.epochs) {
            const Epoch* epoch = epochs.table->find(epoch_id);
            REQUIRE(epoch != nullptr);
            CHECK(epoch->first_year >= iron_i->first_year);
        }
        if (!name.reconstructed) continue;  // List A: attested names.
        // List C (docs/decisiones/0015): a feminine in -a formed from an attested
        // masculine in -us, with its epochs and an occasional weight.
        ++reconstructed;
        CHECK(name.sex == Sex::Female);
        CHECK(name.weight == 1U);
        REQUIRE(name.id.size() > 1);
        REQUIRE(name.id.back() == 'a');
        const PersonalName* masculine = table.find(name.id.substr(0, name.id.size() - 1) + "us");
        REQUIRE(masculine != nullptr);
        CHECK_FALSE(masculine->reconstructed);
        CHECK(masculine->sex == Sex::Male);
        CHECK(masculine->epochs == name.epochs);
    }
    CHECK(reconstructed == 4U);
    for (const char* id : {"camala", "cloutia", "toutona", "medama"}) {
        INFO(id);
        REQUIRE(table.find(id) != nullptr);
        CHECK(table.find(id)->reconstructed);
    }

    for (const Sex sex : {Sex::Female, Sex::Male}) {
        CHECK_FALSE(table.candidates(sex, "hierro_ii").empty());
        CHECK(table.candidates(sex, "neolitico").empty());
        CHECK(table.candidates(sex, "bronce_final").empty());
        // Iron Age I uses the same attested names as a weaker reconstruction (ADR 0008).
        CHECK(table.candidates(sex, "hierro_i").size() == table.candidates(sex, "hierro_ii").size());
        Rng rng(7);
        CHECK(table.pick(sex, "neolitico", rng) == nullptr);
        const PersonalName* picked = table.pick(sex, "hierro_ii", rng);
        REQUIRE(picked != nullptr);
        CHECK(picked->sex == sex);
    }
}

TEST_CASE("Name draws are deterministic and follow the weights") {
    const NameTable table = shipped_names();
    std::int64_t total_weight = 0;
    for (const PersonalName* name : table.candidates(Sex::Male, "hierro_ii")) total_weight += name->weight;
    REQUIRE(total_weight > 0);

    Rng a(42);
    Rng b(42);
    std::map<std::string, int> counts;
    constexpr int kDraws = 20000;
    for (int i = 0; i < kDraws; ++i) {
        const PersonalName* first = table.pick(Sex::Male, "hierro_ii", a);
        const PersonalName* second = table.pick(Sex::Male, "hierro_ii", b);
        REQUIRE(first == second);
        ++counts[first->id];
    }
    for (const PersonalName* name : table.candidates(Sex::Male, "hierro_ii")) {
        INFO(name->id);
        const double expected = static_cast<double>(kDraws) * name->weight / static_cast<double>(total_weight);
        CHECK(counts[name->id] > expected * 0.85);
        CHECK(counts[name->id] < expected * 1.15);
    }
}

TEST_CASE("A name draw can leave out names already taken") {
    const NameTable table = shipped_names();
    const std::vector<const PersonalName*> women = table.candidates(Sex::Female, "hierro_ii");
    REQUIRE(women.size() >= 2);
    const std::vector<const PersonalName*> all_but_last(women.begin(), women.end() - 1);
    Rng rng(7);
    std::size_t only_free = 0;
    for (int i = 0; i < 200; ++i) {
        // Only one name is free: it always comes out.
        if (table.pick(Sex::Female, "hierro_ii", rng, all_but_last) == women.back()) ++only_free;
    }
    CHECK(only_free == 200);
    // Every name taken: the draw falls back to all candidates.
    Rng a(9);
    Rng b(9);
    CHECK(table.pick(Sex::Female, "hierro_ii", a, women) == table.pick(Sex::Female, "hierro_ii", b));
    // Nothing to avoid: the same name as the plain draw.
    Rng c(11);
    Rng d(11);
    CHECK(table.pick(Sex::Female, "hierro_ii", c, {}) == table.pick(Sex::Female, "hierro_ii", d));
}

TEST_CASE("The name loader rejects malformed documents") {
    const std::string good_female =
        R"({"id": "ammia", "nombre": "Ammia", "sexo": "mujer", "peso": 1, "epocas": ["hierro_ii"]})";
    const std::string good_male =
        R"({"id": "nicer", "nombre": "Nicer", "sexo": "hombre", "peso": 2, "epocas": ["hierro_ii"]})";
    auto document = [](const std::string& records) {
        return R"({"esquema": "nombre", "version": 1, "registros": [)" + records + "]}";
    };

    const NameLoadResult ok = from_text(document(good_female + "," + good_male));
    INFO(ok.error);
    REQUIRE(ok);
    CHECK(ok.table->all().size() == 2);

    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": []})"));
    CHECK_FALSE(from_text(R"({"esquema": "nombre"})"));
    CHECK_FALSE(from_text(document(good_female)));  // No male name.
    CHECK_FALSE(from_text(document(good_female + "," + good_female + "," + good_male)));  // Duplicate id.
    CHECK_FALSE(from_text(document(good_male + R"(,{"id": "x", "nombre": "X", "sexo": "otro", "peso": 1, "epocas": ["hierro_ii"]})")));
    CHECK_FALSE(from_text(document(good_male + R"(,{"id": "x", "nombre": "X", "sexo": "mujer", "peso": 0, "epocas": ["hierro_ii"]})")));
    CHECK_FALSE(from_text(document(good_male + R"(,{"id": "x", "nombre": "X", "sexo": "mujer", "peso": 1.5, "epocas": ["hierro_ii"]})")));
    CHECK_FALSE(from_text(document(good_male + R"(,{"id": "x", "nombre": "X", "sexo": "mujer", "peso": 1, "epocas": []})")));
    CHECK_FALSE(from_text(document(good_male + R"(,{"id": "x", "nombre": "", "sexo": "mujer", "peso": 1, "epocas": ["hierro_ii"]})")));

    const NameLoadResult reconstructed = from_text(document(
        good_male + R"(,{"id": "camala", "nombre": "Camala", "sexo": "mujer", "peso": 1, "epocas": ["hierro_ii"], "certeza": "reconstruccion"})"));
    REQUIRE(reconstructed);
    CHECK(reconstructed.table->find("camala")->reconstructed);
    CHECK_FALSE(reconstructed.table->find("nicer")->reconstructed);
}
