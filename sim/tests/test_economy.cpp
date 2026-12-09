#include <doctest.h>

#include <string>
#include <string_view>

#include "galsim/economy.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

EconomyLoadResult from_text(std::string_view text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return economy_from_json(*parsed.value);
}

}  // namespace

TEST_CASE("The shipped economic parameters load and are coherent") {
    const EconomyLoadResult loaded = load_economy(std::string(GALSIM_DATA_DIR) + "/economia.json");
    INFO(loaded.error);
    REQUIRE(loaded);
    const EconomyParams& p = *loaded.params;

    // Values of «Parámetros para la simulación» (economia-dieta-y-calendario.md).
    CHECK(p.energy_per_person_day.value == Fixed::from_int(2200));
    CHECK(p.energy_per_person_day.min == Fixed::from_int(2000));
    CHECK(p.energy_per_person_day.max == Fixed::from_int(2500));
    CHECK(p.cereal_energy_share.value == Fixed::parse("0.65"));
    CHECK(p.yield_per_seed.value == Fixed::from_int(5));
    CHECK(p.storage_loss_per_year.value == Fixed::parse("0.12"));
    CHECK(p.cattle_per_household.min == p.cattle_per_household.max);  // No range given.

    // Cereal and acorns cannot exceed the whole diet.
    CHECK(p.cereal_energy_share.value + p.acorn_energy_share.value < Fixed::one());

    // Internal consistency of the bible's own calculations (to within 15 %):
    // grain eaten = energy x 365 x cereal share / ~3300 kcal per kg, and the
    // gross harvest per person covers it with seed, hulls and losses.
    const std::int64_t kcal_per_kg = 3300;
    const Fixed computed = p.energy_per_person_day.value * Fixed::from_int(365) * p.cereal_energy_share.value /
                          Fixed::from_int(static_cast<std::int32_t>(kcal_per_kg));
    CHECK(computed > p.grain_eaten_per_person_year.value * Fixed::parse("0.85").value());
    CHECK(computed < p.grain_eaten_per_person_year.value * Fixed::parse("1.15").value());
    CHECK(p.gross_harvest_per_person_year.value > p.grain_eaten_per_person_year.value);
    const Fixed area = p.gross_harvest_per_person_year.value / p.yield_per_hectare.value;
    CHECK(area > p.sown_area_per_person.min);
    CHECK(area < p.sown_area_per_person.max);
}

TEST_CASE("The economy loader rejects malformed documents") {
    // A full valid document built from the shipped ids, then broken one way at a time.
    const char* ids[] = {"energia_persona_dia", "parte_energia_cereal", "parte_energia_bellota",
                         "grano_consumido_persona_anio", "cosecha_bruta_persona_anio", "rendimiento_por_semilla",
                         "rendimiento_por_hectarea", "superficie_sembrada_persona", "perdidas_almacen_anio",
                         "vacuno_por_unidad_domestica", "ovicaprinos_por_unidad_domestica",
                         "cerdos_por_unidad_domestica"};
    auto document = [&](const std::string& extra, const char* skip, const std::string& first_record) {
        std::string records;
        for (const char* id : ids) {
            if (skip != nullptr && std::string_view(id) == skip) continue;
            if (!records.empty()) records += ",";
            if (std::string_view(id) == "energia_persona_dia" && !first_record.empty()) {
                records += first_record;
            } else {
                records += std::string(R"({"id": ")") + id + R"(", "valor": 0.5, "unidad": "proporcion"})";
            }
        }
        return R"({"esquema": "economia", "version": 1, "registros": [)" + records + extra + "]}";
    };

    const EconomyLoadResult ok = from_text(document("", nullptr, ""));
    INFO(ok.error);
    REQUIRE(ok);

    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": []})"));
    CHECK_FALSE(from_text(document("", "parte_energia_bellota", "")));  // Missing parameter.
    CHECK_FALSE(from_text(document(R"(,{"id": "otro", "valor": 1, "unidad": "kg"})", nullptr, "")));
    CHECK_FALSE(from_text(document(R"(,{"id": "parte_energia_cereal", "valor": 1, "unidad": "kg"})", nullptr, "")));
    CHECK_FALSE(from_text(document("", nullptr, R"({"id": "energia_persona_dia", "valor": 3000, "minimo": 2000, "maximo": 2500, "unidad": "kcal"})")));
    CHECK_FALSE(from_text(document("", nullptr, R"({"id": "energia_persona_dia", "valor": -1, "unidad": "kcal"})")));
    CHECK_FALSE(from_text(document("", nullptr, R"({"id": "energia_persona_dia", "valor": 0.5, "maximo": 1.5, "unidad": "proporcion"})")));
    CHECK_FALSE(from_text(document("", nullptr, R"({"id": "energia_persona_dia", "valor": 2200})")));  // No unit.
    CHECK_FALSE(from_text(document("", nullptr, R"({"id": "energia_persona_dia", "valor": "mucho", "unidad": "kcal"})")));
}
