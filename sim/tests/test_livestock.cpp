#include <doctest.h>

#include <string>
#include <string_view>

#include "galsim/farming.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/livestock.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

FarmingData shipped_farming() {
    const FarmingLoadResult farming = load_farming(GALSIM_DATA_DIR);
    INFO(farming.error);
    REQUIRE(farming);
    return *farming.data;
}

LifeHistoryLoadResult from_text(std::string_view text, const FarmingData& farming) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return life_history_from_json(*parsed.value, farming);
}

std::string record(std::string_view species, std::string_view parameter, std::string_view unit,
                   std::string_view value) {
    return "{\"id\": \"" + std::string(species) + "." + std::string(parameter) + "\", \"especie\": \"" +
           std::string(species) + "\", \"parametro\": \"" + std::string(parameter) + "\", \"valor\": " +
           std::string(value) + ", \"unidad\": \"" + std::string(unit) + "\"}";
}

// A minimal valid life history for the pig, with `extra` records appended.
std::string pig_document(std::string_view extra = "", std::string_view first_birth = "1.5",
                         std::string_view births = "1") {
    std::string records = record("porcino", "gestacion", "dias", "115") + "," +
                          record("porcino", "primer_parto", "anios", first_birth) + "," +
                          record("porcino", "partos_por_hembra_anio", "partos", births) + "," +
                          record("porcino", "crias_por_parto", "crias", "5") + "," +
                          record("porcino", "fin_cria", "anios", "6");
    if (!extra.empty()) records += "," + std::string(extra);
    return R"({"esquema": "ciclo_ganado", "version": 1, "registros": [)" + records + "]}";
}

}  // namespace

TEST_CASE("The shipped livestock life histories load and are coherent") {
    const FarmingData farming = shipped_farming();
    const LifeHistoryLoadResult loaded =
        load_life_history(std::string(GALSIM_DATA_DIR) + "/ganado_ciclo.json", farming);
    INFO(loaded.error);
    REQUIRE(loaded);
    const LifeHistoryTable& table = *loaded.table;

    // Every farm animal but the dog has a life history, in data/ganado.json order.
    REQUIRE(table.entries().size() == 5);
    CHECK(table.entries().front().species == "vacuno");
    CHECK(table.find("perro") == nullptr);
    CHECK(farming.find_species("perro") != nullptr);

    // Values of «Parámetros para la simulación» (ganado-rebanos-y-manejo.md).
    const LifeHistory* cattle = table.find("vacuno");
    REQUIRE(cattle != nullptr);
    CHECK(cattle->gestation_days.value == Fixed::from_int(285));
    CHECK(cattle->first_birth_age_years.value == Fixed::parse("3.5").value());
    CHECK(cattle->births_per_female_year.min == Fixed::parse("0.45").value());
    CHECK(cattle->births_per_female_year.max == Fixed::parse("0.85").value());
    REQUIRE(cattle->adult_mortality_year);
    CHECK(cattle->adult_mortality_year->value == Fixed::parse("0.06").value());

    const LifeHistory* goat = table.find("caprino");
    REQUIRE(goat != nullptr);
    CHECK(goat->young_per_birth.value == Fixed::parse("1.5").value());

    // Pigs and horses have no sourced mortality or maximum age yet.
    const LifeHistory* pig = table.find("porcino");
    const LifeHistory* horse = table.find("caballo");
    REQUIRE(pig != nullptr);
    REQUIRE(horse != nullptr);
    CHECK(pig->young_per_birth.value == Fixed::from_int(5));
    CHECK_FALSE(pig->max_age_years.has_value());
    CHECK_FALSE(horse->adult_mortality_year.has_value());
    CHECK_FALSE(horse->weaning_months.has_value());

    // Horses are also eaten (La Ulaña) and the dog keeps the herd.
    const Species* horse_species = farming.find_species("caballo");
    REQUIRE(horse_species != nullptr);
    bool meat = false;
    for (const std::string& use : horse_species->uses) meat = meat || use == "carne";
    CHECK(meat);

    // A cow breeds for several years and lives longer than a sheep.
    for (const LifeHistory& entry : table.entries()) {
        INFO(entry.species);
        CHECK(entry.breeding_end_age_years.value - entry.first_birth_age_years.value >= Fixed::from_int(4));
    }
    REQUIRE(table.find("ovino") != nullptr);
    CHECK(cattle->max_age_years->value > table.find("ovino")->max_age_years->value);
}

TEST_CASE("The livestock life history loader rejects malformed documents") {
    const FarmingData farming = shipped_farming();
    REQUIRE(from_text(pig_document(), farming));

    CHECK_FALSE(from_text(R"({"esquema": "economia", "registros": []})", farming));
    CHECK_FALSE(from_text(R"({"esquema": "ciclo_ganado"})", farming));
    // An empty table is valid: no species has a life history yet.
    const LifeHistoryLoadResult empty = from_text(R"({"esquema": "ciclo_ganado", "registros": []})", farming);
    REQUIRE(empty);
    CHECK(empty.table->entries().empty());

    // Unknown species or parameter, wrong unit, repeated parameter, bad id.
    CHECK_FALSE(from_text(pig_document(record("burro", "gestacion", "dias", "360")), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "camada", "crias", "5")), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "destete", "dias", "60")), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "gestacion", "dias", "114")), farming));
    CHECK_FALSE(from_text(pig_document(R"({"id": "porcino-destete", "especie": "porcino", "parametro": "destete",
                                          "valor": 2, "unidad": "meses"})"),
                          farming));

    // Numbers: negative, zero where it cannot be, a share above 1, a broken range.
    CHECK_FALSE(from_text(pig_document(record("porcino", "destete", "meses", "-2")), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "destete", "meses", "0")), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "mortalidad_adulta_anio", "proporcion", "1.2")), farming));
    CHECK(from_text(pig_document(record("porcino", "mortalidad_adulta_anio", "proporcion", "0")), farming));
    CHECK_FALSE(from_text(pig_document(R"({"id": "porcino.destete", "especie": "porcino", "parametro": "destete",
                                          "valor": 2, "minimo": 3, "unidad": "meses"})"),
                          farming));

    // Missing required parameter.
    const std::string missing = R"({"esquema": "ciclo_ganado", "registros": [)" +
                                record("porcino", "gestacion", "dias", "115") + "]}";
    CHECK_FALSE(from_text(missing, farming));

    // Biology: first birth before the end of breeding, breeding within the
    // lifespan, and no more births a year than gestation allows (115 days x 4 > 365).
    CHECK_FALSE(from_text(pig_document("", "6"), farming));
    CHECK_FALSE(from_text(pig_document(record("porcino", "edad_maxima", "anios", "5")), farming));
    CHECK(from_text(pig_document(record("porcino", "edad_maxima", "anios", "6")), farming));
    CHECK(from_text(pig_document("", "1.5", "3"), farming));
    CHECK_FALSE(from_text(pig_document("", "1.5", "4"), farming));
}
