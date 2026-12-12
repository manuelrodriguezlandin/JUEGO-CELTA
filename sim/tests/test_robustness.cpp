// Robustness: corrupt saves and corrupt data files must be rejected cleanly or
// loaded into a state the simulation can keep running from. Never a crash,
// never undefined behaviour (the sanitize preset runs this under ASan/UBSan).
// Mutations are deterministic (galsim::Rng), so any failure is reproducible.

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/economy.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"
#include "galsim/livestock.hpp"
#include "galsim/names.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"
#include "galsim/sites.hpp"
#include "galsim/wild_foods.hpp"
#include "galsim/world.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

World castro_world(std::size_t founders) {
    WorldConfig config;
    config.seed = 77;
    config.start_year = from_bce(300);
    World world(config);
    const CastroSetup setup = setup_castro(world, founders, GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    return world;
}

// One random corruption: flip bits, overwrite a byte, truncate, insert or delete.
std::vector<std::byte> mutate(std::vector<std::byte> data, Rng& rng) {
    const auto pick = [&](std::size_t size) {
        return static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(size) - 1));
    };
    switch (rng.uniform_int(0, 4)) {
        case 0:
            data[pick(data.size())] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
            break;
        case 1:
            data[pick(data.size())] = std::byte{static_cast<unsigned char>(rng.uniform_int(0, 255))};
            break;
        case 2:
            data.resize(pick(data.size()));
            break;
        case 3:
            data.insert(data.begin() + static_cast<std::ptrdiff_t>(pick(data.size())),
                        std::byte{static_cast<unsigned char>(rng.uniform_int(0, 255))});
            break;
        default:
            data.erase(data.begin() + static_cast<std::ptrdiff_t>(pick(data.size())));
            break;
    }
    return data;
}

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

}  // namespace

TEST_CASE("Corrupt castro saves are rejected or still run") {
    World original = castro_world(120);
    original.step_days(8 * kDaysPerYear);
    const std::vector<std::byte> save = original.save();
    REQUIRE(save.size() > 1000);

    Rng rng(20261209);
    int rejected = 0;
    int accepted = 0;
    for (int i = 0; i < 300; ++i) {
        std::vector<std::byte> bad = mutate(save, rng);
        if (rng.chance(Fixed::lit(0.3))) bad = mutate(std::move(bad), rng);  // Sometimes two at once.

        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (!target.load(std::span<const std::byte>(bad))) {
            ++rejected;
            INFO("mutation " << i);
            CHECK(target.state_hash() == before);  // A failed load leaves the world untouched.
            continue;
        }
        // Some corruptions are undetectable (a flipped bit in a date or a hash
        // input); the world must still be able to keep simulating.
        ++accepted;
        target.step_days(kDaysPerYear);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt saves: " << rejected << " rejected, " << accepted << " accepted and still running");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt data files are rejected or loaded without crashing") {
    const std::string dir = GALSIM_DATA_DIR;
    const std::string files[] = {"demografia.json", "nombres.json", "economia.json", "cultivos.json",
                                 "ganado.json", "calendario.json", "silvestres.json",
                                 "yacimientos.json", "ganado_ciclo.json"};
    const json::ParseResult crops = json::parse(read_text(dir + "/cultivos.json"));
    const json::ParseResult species = json::parse(read_text(dir + "/ganado.json"));
    const json::ParseResult calendar = json::parse(read_text(dir + "/calendario.json"));
    REQUIRE(crops);
    REQUIRE(species);
    REQUIRE(calendar);
    const FarmingLoadResult farming = farming_from_json(*crops.value, *species.value, *calendar.value);
    REQUIRE(farming);

    Rng rng(4242);
    int rejected = 0;
    for (const std::string& file : files) {
        const std::string text = read_text(dir + "/" + file);
        REQUIRE_FALSE(text.empty());
        std::vector<std::byte> bytes(text.size());
        for (std::size_t i = 0; i < text.size(); ++i) bytes[i] = static_cast<std::byte>(text[i]);
        for (int i = 0; i < 150; ++i) {
            const std::vector<std::byte> bad = mutate(bytes, rng);
            const std::string corrupt(reinterpret_cast<const char*>(bad.data()), bad.size());
            const json::ParseResult parsed = json::parse(corrupt);
            if (!parsed) {
                ++rejected;
                continue;
            }
            // Whatever parses must go through the loaders without crashing; a
            // loader either accepts it or explains why not.
            const json::Value& doc = *parsed.value;
            if (file == "demografia.json") {
                const DemographyLoadResult r = demography_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "nombres.json") {
                const NameLoadResult r = names_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "economia.json") {
                const EconomyLoadResult r = economy_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "silvestres.json") {
                const WildFoodLoadResult r = wild_foods_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "yacimientos.json") {
                const SiteLoadResult r = sites_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "ganado_ciclo.json") {
                const LifeHistoryLoadResult r = life_history_from_json(doc, *farming.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else {
                const FarmingLoadResult r =
                    farming_from_json(file == "cultivos.json" ? doc : *crops.value,
                                      file == "ganado.json" ? doc : *species.value,
                                      file == "calendario.json" ? doc : *calendar.value);
                if (!r) CHECK_FALSE(r.error.empty());
            }
        }
    }
    CHECK(rejected > 0);
}
