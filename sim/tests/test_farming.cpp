#include <doctest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "galsim/calendar.hpp"
#include "galsim/epochs.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

FarmingData shipped() {
    const FarmingLoadResult loaded = load_farming(GALSIM_DATA_DIR);
    INFO(loaded.error);
    REQUIRE(loaded);
    return *loaded.data;
}

json::Value parsed(std::string_view text) {
    json::ParseResult result = json::parse(text);
    REQUIRE(result);
    return *result.value;
}

constexpr std::int32_t kJanuary = 0, kApril = 3, kMay = 4, kJune = 5, kJuly = 6, kSeptember = 8, kOctober = 9, kNovember = 10;

}  // namespace

TEST_CASE("Shipped crops, livestock and calendar load and match the history bible") {
    const FarmingData data = shipped();

    // Crops of economia-dieta-y-calendario.md §1.1; rye is not a pre-Roman crop.
    for (const char* id : {"espelta", "trigo_desnudo", "cebada", "mijo", "panizo"}) {
        INFO(id);
        CHECK(data.find_crop(id) != nullptr);
    }
    CHECK(data.find_crop("centeno") == nullptr);
    CHECK(data.find_crop("maiz") == nullptr);
    CHECK(data.find_crop("espelta")->cycle == CropCycle::Winter);
    CHECK(data.find_crop("mijo")->cycle == CropCycle::Spring);
    CHECK(data.find_crop("cebada")->cycle == CropCycle::Both);
    // Legumes: broad beans and peas in the As Laias containers (ss. IV-III BCE).
    for (const char* id : {"haba", "guisante"}) {
        INFO(id);
        REQUIRE(data.find_crop(id) != nullptr);
        CHECK(data.find_crop(id)->epochs.front() == "hierro_ii");
    }

    const Species* cattle = data.find_species("vacuno");
    REQUIRE(cattle != nullptr);
    CHECK(cattle->scientific == "Bos taurus");
    CHECK_FALSE(cattle->uses.empty());

    // Every epoch referred to exists in data/epocas.json.
    const EpochLoadResult epochs = load_epochs(std::string(GALSIM_DATA_DIR) + "/epocas.json");
    REQUIRE(epochs);
    for (const Crop& crop : data.crops()) {
        for (const std::string& epoch : crop.epochs) CHECK(epochs.table->find(epoch) != nullptr);
    }
    for (const Species& animal : data.species()) {
        for (const std::string& epoch : animal.epochs) CHECK(epochs.table->find(epoch) != nullptr);
    }

    // Two cereal cycles: winter cereals sown in October and reaped in July,
    // millets sown in May-June (director, ADR 0008); acorns in autumn; pig
    // slaughter in November.
    const SeasonalTask* winter_sowing = data.find_task("siembra_invierno");
    const SeasonalTask* harvest = data.find_task("siega_invierno");
    const SeasonalTask* millet_sowing = data.find_task("siembra_mijos");
    const SeasonalTask* acorns = data.find_task("recogida_bellota");
    const SeasonalTask* slaughter = data.find_task("matanza");
    REQUIRE(winter_sowing != nullptr);
    REQUIRE(harvest != nullptr);
    REQUIRE(millet_sowing != nullptr);
    REQUIRE(acorns != nullptr);
    REQUIRE(slaughter != nullptr);
    CHECK(winter_sowing->active_in(kOctober));
    CHECK(harvest->active_in(kJuly));
    CHECK_FALSE(harvest->active_in(kJanuary));
    CHECK(millet_sowing->active_in(kMay));
    CHECK(millet_sowing->active_in(kJune));
    CHECK_FALSE(millet_sowing->active_in(kApril));
    CHECK(acorns->active_in(kOctober));
    CHECK(slaughter->active_in(kNovember));
    CHECK_FALSE(slaughter->active_in(kSeptember));
    CHECK(data.find_task("marisqueo")->zone == TaskZone::Coast);
    CHECK(harvest->zone == TaskZone::Any);

    // Every month has work, and month numbering agrees with the calendar module.
    for (std::int32_t month = 0; month < 12; ++month) {
        INFO("month " << month);
        CHECK_FALSE(data.tasks_in(month).empty());
    }
    CHECK(month_of(0) == kJanuary);
    CHECK(data.tasks_in(12).empty());
    CHECK(data.tasks_in(-1).empty());
}

TEST_CASE("The farming loader rejects malformed documents") {
    const std::string crop = R"({"id": "mijo", "nombre": "Mijo", "cientifico": "Panicum miliaceum", "ciclo": "primavera", "epocas": ["hierro_ii"]})";
    const std::string animal = R"({"id": "vacuno", "nombre": "Vacuno", "cientifico": "Bos taurus", "usos": ["leche"], "epocas": ["hierro_ii"]})";
    const std::string all_year = R"({"id": "cuidar", "nombre": "Cuidar", "meses": [1,2,3,4,5,6,7,8,9,10,11,12], "ambito": "casa"})";
    auto doc = [](std::string_view schema, const std::string& records) {
        return parsed("{\"esquema\": \"" + std::string(schema) + "\", \"version\": 1, \"registros\": [" + records + "]}");
    };
    auto load = [&](const std::string& crops, const std::string& animals, const std::string& tasks) {
        return farming_from_json(doc("cultivo", crops), doc("especie", animals), doc("tarea_estacional", tasks));
    };

    const FarmingLoadResult ok = load(crop, animal,
        all_year + R"(,{"id": "siembra", "nombre": "Siembra", "meses": [4, 5], "ambito": "campo", "cultivos": ["mijo"], "especies": ["vacuno"], "zona": "interior"})");
    INFO(ok.error);
    REQUIRE(ok);
    CHECK(ok.data->find_task("siembra")->zone == TaskZone::Inland);
    CHECK(ok.data->find_task("siembra")->month_mask == ((1U << 3) | (1U << 4)));

    CHECK_FALSE(farming_from_json(doc("especie", crop), doc("especie", animal), doc("tarea_estacional", all_year)));
    CHECK_FALSE(load(crop + "," + crop, animal, all_year));  // Duplicate id.
    CHECK_FALSE(load(R"({"id": "x", "nombre": "X", "cientifico": "Y", "ciclo": "verano", "epocas": ["hierro_ii"]})", animal, all_year));
    CHECK_FALSE(load(R"({"id": "x", "nombre": "X", "cientifico": "Y", "ciclo": "invierno", "epocas": []})", animal, all_year));
    CHECK_FALSE(load(crop, R"({"id": "x", "nombre": "X", "cientifico": "Y", "usos": [], "epocas": ["hierro_ii"]})", all_year));
    CHECK_FALSE(load(crop, animal, R"({"id": "x", "nombre": "X", "meses": [1,2,3,4,5,6,7,8,9,10,11], "ambito": "casa"})"));  // December empty.
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [13], "ambito": "casa"})"));
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [2, 2], "ambito": "casa"})"));
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [2], "ambito": "mar"})"));
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [2], "ambito": "casa", "zona": "monte"})"));
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [2], "ambito": "campo", "cultivos": ["centeno"]})"));
    CHECK_FALSE(load(crop, animal, all_year + R"(,{"id": "x", "nombre": "X", "meses": [2], "ambito": "ganado", "especies": ["burro"]})"));
}
