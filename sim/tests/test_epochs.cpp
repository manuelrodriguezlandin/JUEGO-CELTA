#include <doctest.h>

#include <ostream>
#include <string>
#include <string_view>

#include "galsim/calendar.hpp"
#include "galsim/epochs.hpp"
#include "galsim/json.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

EpochLoadResult from_text(std::string_view text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return epochs_from_json(*parsed.value);
}

}  // namespace

TEST_CASE("The shipped epoch table loads and is coherent") {
    const EpochLoadResult loaded = load_epochs(std::string(GALSIM_DATA_DIR) + "/epocas.json");
    INFO(loaded.error);
    REQUIRE(loaded);
    const EpochTable& table = *loaded.table;

    REQUIRE(table.all().size() >= 7);
    const Epoch* neolithic = table.find("neolitico");
    const Epoch* iron_ii = table.find("hierro_ii");
    const Epoch* final_phase = table.find("fase_final");
    REQUIRE(neolithic != nullptr);
    REQUIRE(iron_ii != nullptr);
    REQUIRE(final_phase != nullptr);
    CHECK(table.find("no_such_epoch") == nullptr);

    // Anchors from docs/historia/cronologia.md.
    CHECK(neolithic->contains(from_bce(4500)));
    CHECK_FALSE(neolithic->contains(from_bce(300)));
    CHECK(iron_ii->contains(from_bce(300)));          // Start year recommended in round 2 (pending).
    CHECK(iron_ii->contains(from_bce(137)));          // Decimus Junius Brutus, before the final phase.
    CHECK(final_phase->contains(from_bce(61)));       // Caesar's naval expedition to Brigantium.
    CHECK(final_phase->contains(from_bce(25)));       // Cantabrian and Asturian wars.

    // Overlaps are allowed: around 110 BCE a year is both late Iron Age II and
    // the start of the final phase.
    const auto overlap = table.at_year(from_bce(110));
    REQUIRE(overlap.size() == 2);
    CHECK(overlap[0]->id == "hierro_ii");
    CHECK(overlap[1]->id == "fase_final");

    // Every year from the Neolithic to the end of the final phase is covered.
    for (std::int32_t year = neolithic->first_year; year <= final_phase->last_year; ++year) {
        INFO("year " << year);
        REQUIRE_FALSE(table.at_year(year).empty());
    }
}

TEST_CASE("Malformed epoch documents are rejected with a reason") {
    CHECK_FALSE(from_text(R"({"esquema": "fuente", "registros": []})"));
    CHECK_FALSE(from_text(R"({"esquema": "epoca"})"));
    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": []})"));

    const auto no_name = from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "desde": -10, "hasta": 0}]})");
    CHECK_FALSE(no_name);
    CHECK(no_name.error.find("nombre") != std::string::npos);

    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "nombre": "A", "desde": -10.5, "hasta": 0}]})"));
    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "nombre": "A", "desde": 0, "hasta": 0}]})"));
    CHECK_FALSE(from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "nombre": "A", "desde": -10, "hasta": 0},
        {"id": "a", "nombre": "B", "desde": -5, "hasta": 5}]})"));
    const auto unsorted = from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "nombre": "A", "desde": -10, "hasta": 0},
        {"id": "b", "nombre": "B", "desde": -20, "hasta": 5}]})");
    CHECK_FALSE(unsorted);
    CHECK(unsorted.error.find("sorted") != std::string::npos);

    const auto ok = from_text(R"({"esquema": "epoca", "registros": [
        {"id": "a", "nombre": "A", "desde": -10, "hasta": 0, "certeza": "equilibrio"}]})");
    REQUIRE(ok);
    CHECK(ok.table->all().front().name == "A");
}

TEST_CASE("A missing epoch file reports the path") {
    const EpochLoadResult missing = load_epochs("no/such/epocas.json");
    CHECK_FALSE(missing);
    CHECK(missing.error.find("no/such/epocas.json") != std::string::npos);
}
