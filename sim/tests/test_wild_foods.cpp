#include <doctest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "galsim/epochs.hpp"
#include "galsim/json.hpp"
#include "galsim/wild_foods.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

WildFoodTable shipped() {
    const WildFoodLoadResult loaded = load_wild_foods(GALSIM_DATA_DIR);
    INFO(loaded.error);
    REQUIRE(loaded);
    return *loaded.table;
}

json::Value parsed(std::string_view text) {
    json::ParseResult result = json::parse(text);
    REQUIRE(result);
    return *result.value;
}

// A one-record document; `fields` are the record's fields after "id" and "nombre".
std::string document(std::string_view fields) {
    return std::string(R"({"esquema":"alimento_silvestre","version":1,"registros":[{"id":"x","nombre":"X",)") +
           std::string(fields) + "}]}";
}

constexpr std::int32_t kMarch = 2, kJune = 5, kAugust = 7, kOctober = 9, kDecember = 11;

}  // namespace

TEST_CASE("Shipped wild foods load and match the history bible") {
    const WildFoodTable table = shipped();

    // Acorns are the only wild fruit found constantly in castros.
    const WildFood* acorn = table.find("bellota");
    REQUIRE(acorn != nullptr);
    CHECK(acorn->kind == WildFoodKind::Nut);
    CHECK(acorn->remains_in_castros);
    CHECK(acorn->in_season(kOctober));
    CHECK_FALSE(acorn->in_season(kJune));
    REQUIRE(acorn->kcal_per_100g.has_value());
    CHECK(*acorn->kcal_per_100g == Fixed::from_int(330));  // Carballo, dry and peeled (P1634).
    REQUIRE(acorn->kcal_certainty.has_value());
    CHECK(*acorn->kcal_certainty == Certainty::Reconstruction);  // Gathering is consensus; energy is not.

    // Species without remains are in the game as a reconstruction (ADR 0009).
    for (const char* id : {"endrina", "cereza_silvestre", "manzana_silvestre", "serbal", "fresa_silvestre",
                           "madrono", "setas", "miel_silvestre"}) {
        INFO(id);
        const WildFood* food = table.find(id);
        REQUIRE(food != nullptr);
        CHECK_FALSE(food->remains_in_castros);
        CHECK_FALSE(food->kcal_per_100g.has_value());
    }
    CHECK(table.find("castana") == nullptr);  // Debated; out until verified (ADR 0008 §7).

    // Something can be gathered in every season, and greens are the spring food.
    CHECK(table.find("verduras_silvestres")->in_season(kMarch));
    CHECK_FALSE(table.in_season(kAugust, "hierro_ii").empty());
    CHECK_FALSE(table.in_season(kDecember, "hierro_ii").empty());
    CHECK(table.in_season(kOctober, "neolitico").empty());  // Earlier epochs: not yet.

    // Every epoch referred to exists in data/epocas.json.
    const EpochLoadResult epochs = load_epochs(std::string(GALSIM_DATA_DIR) + "/epocas.json");
    REQUIRE(epochs);
    for (const WildFood& food : table.all()) {
        for (const std::string& epoch : food.epochs) CHECK(epochs.table->find(epoch) != nullptr);
    }
}

TEST_CASE("The wild food loader rejects malformed documents") {
    const char* ok = R"("tipo":"fruto","meses":[9],"restos_en_castros":false,"epocas":["hierro_ii"])";
    CHECK(wild_foods_from_json(parsed(document(ok))));
    CHECK(wild_foods_from_json(parsed(document(std::string(ok) + R"(,"kcal_100g":52.5)"))));
    CHECK(wild_foods_from_json(parsed(document(std::string(ok) + R"(,"kcal_100g":52.5,"certeza_kcal":"debatido")"))));

    const char* bad[] = {
        R"("tipo":"carne","meses":[9],"restos_en_castros":false,"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[],"restos_en_castros":false,"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[13],"restos_en_castros":false,"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9,9],"restos_en_castros":false,"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9],"restos_en_castros":"no","epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9],"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9],"restos_en_castros":true,"kcal_100g":0,"epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9],"restos_en_castros":true,"epocas":[])",
        R"("tipo":"fruto","meses":[9],"restos_en_castros":true,"kcal_100g":50,"certeza_kcal":"x","epocas":["hierro_ii"])",
        R"("tipo":"fruto","meses":[9],"restos_en_castros":true,"certeza_kcal":"debatido","epocas":["hierro_ii"])",
    };
    for (const char* fields : bad) {
        INFO(fields);
        const WildFoodLoadResult result = wild_foods_from_json(parsed(document(fields)));
        CHECK_FALSE(result);
        CHECK_FALSE(result.error.empty());
    }
    CHECK_FALSE(wild_foods_from_json(parsed(R"({"esquema":"cultivo","registros":[]})")));
    CHECK_FALSE(wild_foods_from_json(parsed(
        R"({"esquema":"alimento_silvestre","registros":[{"id":"a","nombre":"A","tipo":"miel","meses":[8],"restos_en_castros":false,"epocas":["hierro_ii"]},{"id":"a","nombre":"B","tipo":"miel","meses":[8],"restos_en_castros":false,"epocas":["hierro_ii"]}]})")));
}
