// Robustness: corrupt saves and corrupt data files must be rejected cleanly or
// loaded into a state the simulation can keep running from. Never a crash,
// never undefined behaviour (the sanitize preset runs this under ASan/UBSan).
// Mutations are deterministic (galsim::Rng), so any failure is reproducible.

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/c_game.h"
#include "galsim/card_data.hpp"
#include "galsim/death_causes.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/economy.hpp"
#include "galsim/food.hpp"
#include "galsim/skills.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"
#include "galsim/livestock.hpp"
#include "galsim/larder.hpp"
#include "galsim/mountain.hpp"
#include "galsim/names.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/trade.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"
#include "galsim/sites.hpp"
#include "galsim/wild_foods.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/talk.hpp"
#include "text_game.hpp"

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

namespace {

std::uint64_t get_u64(const std::vector<std::byte>& data, std::size_t at) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < 8; ++i) value |= std::uint64_t{std::to_integer<unsigned char>(data[at + i])} << (8 * i);
    return value;
}

std::uint32_t get_u32(const std::vector<std::byte>& data, std::size_t at) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i) value |= std::uint32_t{std::to_integer<unsigned char>(data[at + i])} << (8 * i);
    return value;
}

void put_le(std::vector<std::byte>& data, std::size_t at, std::uint64_t value, std::size_t width) {
    for (std::size_t i = 0; i < width; ++i) data[at + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
}

}  // namespace

// Save format 5 keeps the union history of the demography (ADR 0018): it must
// be checked like the rest, and saves of other formats are refused.
TEST_CASE("Corrupt union histories in a save are rejected or still run") {
    WorldConfig config;
    config.seed = 78;
    config.start_year = from_bce(300);
    World original(config);
    const CastroSetup setup = setup_castro(original, 120, GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    original.step_days(15 * kDaysPerYear);
    const std::vector<std::byte> save = original.save();

    // Find the demography blob: u32 name length, the name, u64 size, the blob,
    // which holds u64 n, n tracks of 41 bytes, u64 u and u unions (woman, man).
    const std::string name(setup.demography->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const std::size_t history = blob + 8 + static_cast<std::size_t>(get_u64(save, blob)) * 41;
    const std::size_t unions = static_cast<std::size_t>(get_u64(save, history));
    const std::size_t first = history + 8;
    REQUIRE(unions > 10);
    REQUIRE(first + unions * 8 <= save.size());
    // The saved history is the one the system reports.
    for (std::size_t k = 0; k < unions; ++k) {
        const PersonId woman = get_u32(save, first + 8 * k);
        const PersonId man = get_u32(save, first + 8 * k + 4);
        const auto partners = setup.demography->partners_of(woman);
        CHECK(std::find(partners.begin(), partners.end(), man) != partners.end());
    }

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };

    SUBCASE("known corruptions are refused") {
        std::vector<std::byte> bad = save;
        put_le(bad, first, kNobody, 4);  // a union with nobody
        CHECK(refused(bad));
        bad = save;
        put_le(bad, first + 4, 0x00FFFFFFU, 4);  // with someone who never existed
        CHECK(refused(bad));
        bad = save;
        put_le(bad, first + 4, get_u32(save, first), 4);  // with herself
        CHECK(refused(bad));
        bad = save;
        put_le(bad, history, std::uint64_t{1} << 40, 8);  // more unions than bytes
        CHECK(refused(bad));
        // A current couple whose union is not in the history.
        std::size_t current = unions;
        for (std::size_t k = unions; k-- > 0;) {
            const PersonId woman = get_u32(save, first + 8 * k);
            if (setup.demography->partner_of(woman) == get_u32(save, first + 8 * k + 4)) {
                current = k;
                break;
            }
        }
        REQUIRE(current < unions);
        const std::size_t other = current == 0 ? 1 : 0;
        bad = save;
        put_le(bad, first + 8 * current + 4, get_u32(save, first + 8 * other + 4), 4);
        CHECK(refused(bad));
    }
    SUBCASE("a save in another format is refused") {
        std::vector<std::byte> bad = save;
        put_le(bad, 4, World::kOldestSaveFormatVersion - 1, 4);
        CHECK(refused(bad));
        put_le(bad, 4, World::kSaveFormatVersion + 1, 4);
        CHECK(refused(bad));
    }
    SUBCASE("random corruptions of the history are refused or still run") {
        Rng rng(20261215);
        int rejected = 0;
        for (int i = 0; i < 200; ++i) {
            std::vector<std::byte> bad = save;
            const auto at = static_cast<std::size_t>(
                rng.uniform_int(static_cast<std::int64_t>(history), static_cast<std::int64_t>(first + unions * 8) - 1));
            bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
            INFO("mutation " << i << " at byte " << at);
            if (refused(bad)) {
                ++rejected;
                continue;
            }
            World target = castro_world(0);
            REQUIRE(target.load(std::span<const std::byte>(bad)));
            target.step_days(kDaysPerYear);
            CHECK(target.days_elapsed() > 0);
        }
        MESSAGE("corrupt union histories: " << rejected << " of 200 rejected");
        CHECK(rejected > 0);
    }
}

// Save format 6 keeps the player orders (ADR 0022): a corrupt queue is refused
// or leaves a world that keeps running.
TEST_CASE("Corrupt order queues in a save are rejected or still run") {
    WorldConfig config;
    config.seed = 79;
    config.start_year = from_bce(300);
    World original(config);
    const CastroSetup setup = setup_castro(original, 60, GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    original.step_days(kDaysPerYear);
    constexpr std::size_t kOrders = 12;
    for (std::size_t i = 0; i < kOrders; ++i) {
        OrderRequest request;
        request.day = original.days_elapsed() + 1 + static_cast<std::int64_t>(i) * 40;
        request.kind = i % 3 == 0 ? order_kind::kTestFirst + 1 : order_kind::kMarker;  // rejected / applied
        request.target = static_cast<std::uint32_t>(i);
        request.params[0] = static_cast<std::int64_t>(i);
        REQUIRE(original.submit_test_order(request) != kNoOrder);
    }
    REQUIRE(original.cancel_order(kOrders));
    original.step_days(200);  // some applied or rejected, some still pending
    REQUIRE(original.orders().pending_count() > 0);
    const std::vector<std::byte> save = original.save();

    // The queue ends where the system list begins: u32 count, then the first
    // system's name (u32 length and bytes).
    const std::string name(setup.demography->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    constexpr std::size_t kBytesPerOrder = 8 + 4 + 4 + 8 * kOrderParams + 8 + 1 + 4;
    const std::size_t end = static_cast<std::size_t>(found - save.begin()) - 4;
    const std::size_t start = end - 4 - kOrders * kBytesPerOrder;
    REQUIRE(get_u32(save, start) == kOrders);

    const auto refused = [](const std::vector<std::byte>& bad) {
        WorldConfig c;
        c.seed = 79;
        c.start_year = from_bce(300);
        World target(c);
        REQUIRE(setup_castro(target, 0, GALSIM_DATA_DIR));
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) {
            target.step_days(kDaysPerYear);
            CHECK(target.days_elapsed() > 0);
            return false;
        }
        CHECK(target.state_hash() == before);
        return true;
    };
    CHECK_FALSE(refused(save));

    SUBCASE("known corruptions are refused") {
        const std::size_t first = start + 4;
        const auto field = [&](std::size_t order, std::size_t offset) { return first + order * kBytesPerOrder + offset; };
        constexpr std::size_t kSubmitted = 8 + 4 + 4 + 8 * kOrderParams;
        constexpr std::size_t kStatus = kSubmitted + 8;
        const std::int64_t today = original.days_elapsed();
        std::vector<std::byte> bad = save;
        put_le(bad, start, std::uint64_t{0xFFFFFFF0U}, 4);  // more orders than bytes
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(0, 8), order_kind::kNone, 4);  // an order without a kind
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(0, kStatus), 9, 1);  // unknown status
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(kOrders - 2, 0), static_cast<std::uint64_t>(today), 8);  // pending, but due today
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(1, kStatus), static_cast<std::uint64_t>(OrderStatus::kPending), 1);  // applied in the past, yet pending
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(0, kStatus + 1), 0, 4);  // rejected without a reason
        CHECK(refused(bad));
        bad = save;
        put_le(bad, field(2, kSubmitted), static_cast<std::uint64_t>(today + 1), 8);  // submitted tomorrow
        CHECK(refused(bad));
    }
    SUBCASE("random corruptions of the queue are refused or still run") {
        Rng rng(20261216);
        int rejected = 0;
        for (int i = 0; i < 300; ++i) {
            std::vector<std::byte> bad = save;
            const auto at = static_cast<std::size_t>(
                rng.uniform_int(static_cast<std::int64_t>(start), static_cast<std::int64_t>(end) - 1));
            bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
            INFO("mutation " << i << " at byte " << at);
            if (refused(bad)) ++rejected;
        }
        MESSAGE("corrupt order queues: " << rejected << " of 300 rejected");
        CHECK(rejected > 0);
    }
}

TEST_CASE("Corrupt order scripts are rejected or read without crashing") {
    const std::string script =
        R"({"formato": 1, "ordenes": [{"dia": 10, "tipo": 1, "sujeto": 3, "parametros": [1, -2]}, {"dia": 400, "enviada": 20, "tipo": 101}]})";
    REQUIRE(parse_order_script(script));
    Rng rng(20261217);
    int rejected = 0;
    for (int i = 0; i < 500; ++i) {
        std::string bad = script;
        const auto at = static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(bad.size()) - 1));
        bad[at] = static_cast<char>(rng.uniform_int(0, 255));
        const OrderScript parsed = parse_order_script(bad);
        if (!parsed) {
            ++rejected;
            continue;
        }
        // Whatever was read can be played on a world without breaking it
        // (ADR 0027: each order submitted on its "enviada" day).
        World world(WorldConfig{});
        std::string error;
        if (play_order_script(world, parsed, 500, error)) {
            CHECK(world.days_elapsed() == 500);
        } else {
            CHECK_FALSE(error.empty());
        }
    }
    CHECK(rejected > 0);
}

// The daily agenda (ADR 0026) is saved with the founding: a corrupt plan is
// refused or still runs.
TEST_CASE("Corrupt agendas in a save are rejected or still run") {
    FoundingOptions no_food;
    no_food.food = false;  // the layout below ends with an empty food block
    no_food.skills = false;  // and an empty skills block
    no_food.construction = false;  // and an empty construction block
    no_food.needs = false;  // and an empty needs block
    no_food.zones = false;  // and an empty zones block (P510 switches them on in the founding)
    FoundingSetup setup = create_founding(91, from_bce(300), GALSIM_DATA_DIR, no_food);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    original.step_days(40);
    const std::vector<std::byte> save = original.save();

    // The agenda blob: u32 name length, the name, u64 size, then the blob:
    // u8 enabled, i64 day, u32 count and count plans of 3 slots x 3 bytes.
    const std::string name(setup.agenda->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const std::size_t count = get_u32(save, blob + 9);
    const std::size_t first = blob + 13;
    REQUIRE(count == original.people().size());
    // The agenda is followed by the assembly (ADR 0028), still without state:
    // u32 name length, "assembly", u64 size and 12 bytes (castro, no houses,
    // no decisions).
    // Then the food (ADR 0031), off: u32 name length, "food", u64 size and a
    // u32 0 (no castro with food). Last, the skills (ADR 0037), off: u32
    // name length, "skills", u64 size and a u8 0. Then the construction (ADR
    // 0043), off: u32 name length, "construction", u64 size and a u32 0.
    // Then the needs (ADR 0047), off: u32 name length, "needs", u64 size and a u8 0.
    // Then the way of playing (ADR 0053), El común: u32 name length, "life", u64 size 0.
    // Then the zones (ADR 0055), off: u32 name length, "zones", u64 size and a u32 0.
    // Then the command (ADR 0062), off: u32 name length, "prestige", u64 size 0.
    // Then the neighbours (ADR 0063), off: u32 name length, "neighbours", u64 size 0.
    // Then the conflicts (ADR 0063 §11), off: u32 name length, "conflicts", u64 size 0.
    // Then the mountain (ADR 0075), off: u32 name length, "mountain", u64 size 0.
    // Then the larder (ADR 0076), never any state: u32 name length, "larder", u64 size 0.
    // Then the arrivals (ADR 0091), off: u32 name length, "arrivals", u64 size 0.
    // Last, the weddings (ADR 0094), off: u32 name length, "weddings", u64 size 0.
    // Since P856 the plans are followed by the houses of the plan (u32 count, count u32) and,
    // only with someone in mourning, the mourning (none here).
    REQUIRE(setup.agenda->mourners().empty());
    REQUIRE(first + count * 9 + 4 + count * 4 + 4 + 8 + 8 + 12 + 4 + 4 + 8 + 4 + 4 + 6 + 8 + 1 + 4 + 12 + 8 + 4 + 4 + 5 + 8 + 1 + 4 + 4 + 8 +
                4 + 5 + 8 + 4 + 4 + 8 + 8 + 4 + 10 + 8 + 4 + 9 + 8 + 4 + 8 + 8 + 4 + 6 + 8 + 4 + 8 + 8 + 4 + 8 + 8 ==
            save.size());
    // A living person's plan as saved is the one the system reports.
    const PersonId someone = original.people().living().back();
    const std::size_t plan_at = first + (someone - 1) * 9;
    CHECK(std::to_integer<unsigned>(save[plan_at]) == setup.agenda->plan(someone, 0)->activity);

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }

    SUBCASE("known corruptions are refused") {
        std::vector<std::byte> bad = save;
        put_le(bad, blob, 2, 1);  // enabled is neither 0 nor 1
        CHECK(refused(bad));
        bad = save;
        put_le(bad, plan_at, 200, 1);  // an activity that does not exist
        CHECK(refused(bad));
        bad = save;
        put_le(bad, plan_at + 1, 99, 1);  // a place that does not exist
        CHECK(refused(bad));
        bad = save;
        put_le(bad, plan_at + 2, std::to_integer<unsigned>(save[plan_at]), 1);  // combined with itself
        if (save[plan_at] != std::byte{0}) CHECK(refused(bad));
        bad = save;
        put_le(bad, blob + 9, 0x7FFFFFFFU, 4);  // more plans than bytes
        CHECK(refused(bad));
        bad = save;
        put_le(bad, blob + 1, static_cast<std::uint64_t>(-5), 8);  // a day before the start
        CHECK(refused(bad));
        bad = save;
        put_le(bad, first + count * 9 + 4, count + 1, 4);  // a house of the plan that is nobody (P856)
        CHECK(refused(bad));
        bad = save;
        put_le(bad, first + count * 9, count - 1, 4);  // fewer houses than plans
        CHECK(refused(bad));
    }
    SUBCASE("a different morning is a different hash") {
        // QA H1: the three slots of a day once shared one 64-bit word and the
        // morning fell out of the hash.
        std::vector<std::byte> other = save;
        const unsigned morning = std::to_integer<unsigned>(save[plan_at]);
        const unsigned secondary = std::to_integer<unsigned>(save[plan_at + 2]);
        unsigned changed = morning == 0 ? 1U : 0U;
        if (changed == secondary) changed = 2U;  // never combined with itself
        put_le(other, plan_at, changed, 1);
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(other)));
        CHECK(target.state_hash() != original.state_hash());
    }
    SUBCASE("random corruptions of the agenda are refused or still run") {
        Rng rng(20261216);
        int rejected = 0;
        for (int i = 0; i < 200; ++i) {
            std::vector<std::byte> bad = save;
            const auto at = static_cast<std::size_t>(
                rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
            bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
            INFO("mutation " << i << " at byte " << at);
            if (refused(bad)) {
                ++rejected;
                continue;
            }
            World target = castro_world(0);
            REQUIRE(target.load(std::span<const std::byte>(bad)));
            target.step_days(60);
            CHECK(target.days_elapsed() > 0);
        }
        MESSAGE("corrupt agendas: " << rejected << " of 200 rejected");
        CHECK(rejected > 0);
    }
}

// The assembly (ADR 0028) saves its houses and decisions: a corrupt blob is
// refused or still runs.
TEST_CASE("Corrupt mourning in an agenda block is rejected or still runs (P854-P856)") {
    FoundingSetup setup = create_founding(17, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    original.step_days(40);
    // A death in a house with people of working age: the mourning starts tomorrow.
    PersonId dead = kNobody;
    for (const PersonId id : original.people().living()) {
        if (original.people().all()[id - 1].home != setup.founded) continue;
        if (People::age_years(original.people().all()[id - 1], original.days_elapsed()) < 20) continue;
        std::size_t others = 0;
        for (const PersonId m : original.people().living()) {
            others += m != id && setup.agenda->household_of(m) == setup.agenda->household_of(id) ? 1U : 0U;
        }
        if (others >= 2) {
            dead = id;
            break;
        }
    }
    REQUIRE(dead != kNobody);
    REQUIRE(setup.demography->kill(original, dead, death_cause::kBackground));
    original.step_days(1);
    REQUIRE_FALSE(setup.agenda->mourners().empty());
    const std::vector<std::byte> save = original.save();

    const std::string name(setup.agenda->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const std::size_t count = get_u32(save, blob + 9);
    // The mourning: after the plans (9 bytes each) and the houses (4 + 4 each).
    const std::size_t mourning = blob + 13 + count * 9 + 4 + count * 4;
    const std::size_t entries = get_u32(save, mourning);
    REQUIRE(entries == setup.agenda->mourners().size());
    const std::size_t end = mourning + 4 + entries * 24;

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    put_le(bad, mourning, 0, 4);  // a mourning section without anyone
    CHECK(refused(bad));
    bad = save;
    put_le(bad, mourning + 4 + 8, static_cast<std::uint64_t>(-1), 8);  // a first day before the start
    CHECK(refused(bad));
    bad = save;
    put_le(bad, mourning + 4, 0, 4);  // nobody mourns
    CHECK(refused(bad));
    Rng rng(854);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(mourning), static_cast<std::int64_t>(end) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(10);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt mourning: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt assemblies in a save are rejected or still run") {
    FoundingSetup setup = create_founding(91, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    const std::int64_t day = setup.assembly->next_assembly_day(original, original.days_elapsed());
    const auto proposal = [&](std::uint32_t kind, std::int64_t p0, std::int64_t p1, std::int64_t p2, std::int64_t insist) {
        OrderRequest r;
        r.day = day;
        r.kind = kind;
        r.target = setup.founded;
        r.params = {p0, p1, p2, insist};
        REQUIRE(original.submit_order(r) != kNoOrder);
    };
    proposal(order_kind::kRoofOrField, 0, 0, 0, 1);
    proposal(order_kind::kBorrowOxen, setup.mother, 21, 10, 0);
    original.step_days(40);
    REQUIRE(setup.assembly->decisions().size() == 2);
    const std::vector<std::byte> save = original.save();

    // The assembly is the last blob: u32 name length, the name, u64 size, then
    // u32 castro, u32 houses...
    const std::string name(setup.assembly->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const std::size_t houses = get_u32(save, blob + 4);
    REQUIRE(houses > 0);
    const std::size_t first_trust = blob + 8 + 4 + 8 + 8;  // id, boldness, generosity, then trust

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    put_le(bad, first_trust, 101, 4);  // trust above 100
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob + 4, 0x7FFFFFFFU, 4);  // more houses than bytes
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob + 8, 0, 4);  // a house of nobody
    CHECK(refused(bad));

    Rng rng(28);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto at = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << at);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt assemblies: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt food blocks in a save are rejected or still run") {
    FoundingSetup setup = create_founding(93, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.food != nullptr);
    World& original = *setup.world;
    OrderRequest norm;
    norm.day = original.days_elapsed() + 1;
    norm.kind = kTestFoodNorm;
    norm.target = setup.founded;
    norm.params = {102, 90, 0, 60};
    REQUIRE(original.submit_test_order(norm) != kNoOrder);
    original.step_days(60);
    const std::vector<std::byte> save = original.save();

    // The food blob (followed by the skills, which the mutations reach too):
    // u32 name length, the name, u64 size,
    // then u32 castros, per castro u32 id, i64 unit kcal and 17 i64 of ledger.
    const std::string name(setup.food->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(get_u32(save, blob) == 1);

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    put_le(bad, blob + 4 + 4 + 8, 0xFFFFFFFFU, 4);  // negative initial stock in the ledger
    put_le(bad, blob + 4 + 4 + 8 + 4, 0xFFFFFFFFU, 4);
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob, 0x7FFFFFFFU, 4);  // more castros than bytes
    CHECK(refused(bad));

    Rng rng(31);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto at = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << at);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt food blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt food blocks with the barter are rejected or still run (E3, economia.md §17)") {
    FoundingOptions options;
    options.trade = true;
    options.forced_first_year = food_code::kBadYear;
    FoundingSetup setup = create_founding(96, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    original.step_days(500);
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.food->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t at_size = static_cast<std::size_t>(found - save.begin()) + tag.size();
    const std::size_t blob = at_size + 8;
    const auto size = static_cast<std::size_t>(get_u64(save, at_size));
    REQUIRE(blob + size <= save.size());
    // The last byte of the block is the barter's flag (section 5).
    REQUIRE(save[blob + size - 1] == std::byte{1});
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    std::vector<std::byte> bad = save;
    bad[blob + size - 1] = std::byte{3};  // an unknown flag
    CHECK(refused(bad));
    Rng rng(96);
    int rejected = 0;
    for (int i = 0; i < 150; ++i) {
        bad = save;
        const auto at = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(blob + size) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << at);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt food blocks with the barter: " << rejected << " of 150 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt food blocks with the E4 are rejected or still run (E4a, ADR 0092)") {
    // A gift of barley to Meira at the autumn assembly (the founding of the
    // text: the neighbours on), saved the year after: section 6 of the food
    // and the events 104-107 in the log.
    FoundingOptions options;
    options.trade = true;
    options.neighbours = true;
    options.conflicts = true;
    options.prestige = true;
    options.outside = true;
    FoundingSetup setup = create_founding(5, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    while (!(setup.assembly->is_assembly_day(original, setup.founded, original.days_elapsed() + 1) &&
             season_of(date_from_days(original.config().start_year, original.days_elapsed() + 1).day_of_year) == Season::Autumn)) {
        original.step_days(1);
    }
    OrderRequest r;
    r.day = original.days_elapsed() + 1;
    r.kind = order_kind::kGiveOut;
    r.target = setup.founded;
    r.params = {outside_code::kGift, 1, outside_value::basket(trade_good::kBarley, 40), 1};
    REQUIRE(original.submit_order(r) != kNoOrder);
    original.step_days(120);
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.food->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t at_size = static_cast<std::size_t>(found - save.begin()) + tag.size();
    const std::size_t blob = at_size + 8;
    const auto size = static_cast<std::size_t>(get_u64(save, at_size));
    REQUIRE(blob + size <= save.size());
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    // Section 6 is the last: the flag, the count and what came back (one castro).
    const std::size_t section6 = blob + size - 13;
    std::vector<std::byte> bad = save;
    bad[section6] = std::byte{2};  // an unknown flag
    CHECK(refused(bad));
    bad = save;
    bad[blob + size - 1] = std::byte{0x80};  // what came back, negative
    CHECK(refused(bad));
    Rng rng(92);
    int rejected = 0;
    for (int i = 0; i < 150; ++i) {
        bad = save;
        // Half of the mutations in the E4's part, half anywhere in the food's block.
        const std::size_t from = i % 2 == 0 ? section6 - 1 : blob;
        const auto at = static_cast<std::size_t>(rng.uniform_int(static_cast<std::int64_t>(from), static_cast<std::int64_t>(blob + size) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << at);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt food blocks with the E4: " << rejected << " of 150 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt skill blocks in a save are rejected or still run") {
    FoundingSetup setup = create_founding(94, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.skills != nullptr);
    World& original = *setup.world;
    original.step_days(60);
    const std::vector<std::byte> save = original.save();

    // The skills are the last blob: u32 name length, the name, u64 size, then
    // u8 enabled, u64 fingerprint, u32 castros and their ids, u32 people and,
    // per person, u8 tracked and, if tracked, 5 u16 and 15 x (2 u8 + 3 i64).
    const std::string name(setup.skills->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(std::to_integer<unsigned>(save[blob]) == 1);
    REQUIRE(get_u32(save, blob + 9) == 1);
    const std::size_t people_at = blob + 9 + 4 + 4;
    REQUIRE(get_u32(save, people_at) == original.people().size());
    // The first tracked person and the level of their first skill.
    std::size_t at = people_at + 4;
    const std::size_t skills = setup.skills->data().skills.size();
    while (std::to_integer<unsigned>(save[at]) == 0) ++at;
    const std::size_t first_skill = at + 1 + 10;

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad[first_skill] = std::byte{11};  // level above 10
    CHECK(refused(bad));
    bad = save;
    bad[first_skill + 1] = std::byte{0};  // best below the level (if the level is not 0)
    if (save[first_skill] != std::byte{0}) CHECK(refused(bad));
    bad = save;
    put_le(bad, first_skill + 2, 0x7FFFFFFFFFFFFFFFULL, 8);  // hours beyond the next level
    CHECK(refused(bad));
    bad = save;
    bad[blob + 1] ^= std::byte{1};  // other data (fingerprint)
    CHECK(refused(bad));
    bad = save;
    put_le(bad, at + 1, 0, 2);  // talent 0
    CHECK(refused(bad));
    bad = save;
    put_le(bad, people_at, 0x7FFFFFFFU, 4);  // more people than bytes
    CHECK(refused(bad));
    CHECK(skills == skill_code::kFixedSkills);

    Rng rng(37);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt skill blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt construction blocks in a save are rejected or still run (ADR 0043)") {
    FoundingSetup setup = create_founding(95, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.construction != nullptr);
    World& original = *setup.world;
    original.step_days(90);
    const std::vector<std::byte> save = original.save();

    // The construction is followed by the needs (ADR 0047): u32 name length, the name, u64 size, then its block.
    const std::string name(setup.construction->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(43);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt construction blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt huts sited by order 404 are rejected or still run and value their solars (colocar, P1487, P1603, P1604)") {
    FoundingSetup setup = create_founding(97, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    // Every hut of the card to the first solars of the list (taking each other's; begun, they start
    // again, P1604) or to the last ones (not offered in the year 1, P1603), saved in the window.
    WorkId hut = kNoWork;
    std::size_t k = 0;
    for (const auto& w : setup.construction->works()) {
        if (!setup.construction->in_site_window(w, original.days_elapsed() + 1)) continue;
        OrderRequest r;
        r.day = original.days_elapsed() + 1;
        r.kind = order_kind::kWorkSite;
        r.target = w.id;
        r.params[0] = static_cast<std::int64_t>(k % 2 == 0 ? k + 1 : setup.construction->data().sites.size() - k);
        ++k;
        REQUIRE(original.submit_order(r) != kNoOrder);
        hut = w.id;
    }
    REQUIRE(hut != kNoWork);
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.construction->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    Rng rng(97);
    int rejected = 0;
    for (int i = 0; i < 150; ++i) {
        std::vector<std::byte> bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        World target = castro_world(0);
        if (!target.load(std::span<const std::byte>(bad))) {
            ++rejected;
            continue;
        }
        target.step_days(3);  // the orders 404 apply, the window closes
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt sited huts: " << rejected << " of 150 rejected");
    // The uncorrupted save sites every hut on its solar the next day and they keep their solar.
    World target = castro_world(0);
    REQUIRE(target.load(std::span<const std::byte>(save)));
    target.step_days(1);
    original.step_days(1);
    CHECK(target.state_hash() == original.state_hash());
}

TEST_CASE("Corrupt needs blocks in a save are rejected or still run (ADR 0047)") {
    FoundingSetup setup = create_founding(96, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.needs != nullptr);
    REQUIRE(setup.needs->has_state());
    World& original = *setup.world;
    original.step_days(60);
    const std::vector<std::byte> save = original.save();

    // The needs are the last blob: u32 name length, the name, u64 size, then its block.
    const std::string name(setup.needs->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 2);  // cut short
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob + 2, 0x0123456789ABCDEFULL, 8);  // another data fingerprint
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob + 1, 3, 1);  // a block version from the future
    CHECK(refused(bad));
    Rng rng(47);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(60);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt needs blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt zone blocks in a save are rejected or still run (ADR 0055)") {
    FoundingSetup setup = create_founding(97, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.zones != nullptr);
    World& original = *setup.world;
    for (const OrderRequest& r : setup.zones->suggested(original, setup.founded, original.days_elapsed() + 1)) {
        REQUIRE(original.submit_order(r) != kNoOrder);
    }
    for (const PersonId id : original.people().living()) {
        const Person& p = original.people().all()[id - 1];
        if (p.home != setup.founded || People::age_years(p, original.days_elapsed()) < 20) continue;
        OrderRequest r;
        r.kind = order_kind::kErrand;
        r.day = original.days_elapsed() + 2;
        r.target = id;
        r.params = {zone_code::kErrandHunt, 4, 5, 0};
        REQUIRE(original.submit_order(r) != kNoOrder);
        break;
    }
    original.step_days(4);
    REQUIRE(setup.zones->has_state());
    const std::vector<std::byte> save = original.save();

    // The zones blob (the command's, empty, follows): u32 name length, the name, u64 size, then its block.
    const std::string name(setup.zones->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(55);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt zone blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);

    // P1352: the third part, the stores over their line (one byte per castro, the block's last):
    // a bit of no store is refused.
    REQUIRE(setup.zones->add_pile_for_test(setup.founded, Fixed::from_int(100000)));
    original.step_days(1);
    REQUIRE(setup.zones->plenty(setup.founded, zone_code::kStone));
    const std::vector<std::byte> full = original.save();
    const auto at = std::search(full.begin(), full.end(), tag.begin(), tag.end());
    REQUIRE(at != full.end());
    const std::size_t start = static_cast<std::size_t>(at - full.begin()) + tag.size();
    std::uint64_t size = 0;
    for (std::size_t i = 0; i < 8; ++i) size |= static_cast<std::uint64_t>(full[start + i]) << (8 * i);
    REQUIRE(start + 8 + size <= full.size());
    bad = full;
    const std::size_t last = start + 8 + static_cast<std::size_t>(size) - 1;
    CHECK(bad[last] == std::byte{1U << zone_code::kStone});
    bad[last] = std::byte{0x81};
    CHECK(refused(bad));
}

TEST_CASE("Corrupt mountain blocks in a save are rejected or still run (ADR 0075)") {
    FoundingOptions options;
    options.mountain = true;
    FoundingSetup setup = create_founding(75, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.mountain != nullptr);
    REQUIRE(setup.mountain->has_state());
    World& original = *setup.world;
    // A field to clear and some months of counters, loads and paths.
    setup.mountain->set_field_for_test(original, setup.mountain->fields().size() - 1,
                                       setup.mountain->fields().front().owner, 4 * 365);
    original.step_days(200);
    const std::vector<std::byte> save = original.save();

    // The mountain is the last blob: u32 name length, the name, u64 size, then its block.
    const std::string name(setup.mountain->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(75);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(60);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt mountain blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt burns of the mountain in a save are rejected or still run (M1b, ADR 0075)") {
    // Saved on the eve of a window with burns waiting (the custom's 114 of
    // the shared mountain): the burns' part is the end of the mountain's
    // block, the last of the save. Mutations there, then the window is lived.
    FoundingOptions options;
    options.mountain = true;
    FoundingSetup setup = create_founding(3, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    while (original.date().year < from_bce(297) || original.date().day_of_year < 29) original.step_days(1);
    REQUIRE_FALSE(setup.mountain->pending().empty());
    const std::vector<std::byte> save = original.save();
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    Rng rng(80);
    int rejected = 0;
    const std::size_t tail = std::min<std::size_t>(save.size(), 400);
    for (int i = 0; i < 120; ++i) {
        std::vector<std::byte> bad = save;
        const auto pos = static_cast<std::size_t>(rng.uniform_int(static_cast<std::int64_t>(save.size() - tail),
                                                                  static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(70);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt mountain burns: " << rejected << " of 120 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt fire of the mountain in a save is rejected or still runs (M1c, ADR 0075)") {
    // Saved the evening of a burn whose fire escaped (the test hook makes
    // every link catch): the fire's part is the end of the mountain's block,
    // the last of the save, and the readers of the next morning come after.
    FoundingOptions options;
    options.mountain = true;
    options.conflicts = true;
    FoundingSetup setup = create_founding(7, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    setup.mountain->set_fire_for_test(1000);
    while (original.date().year < from_bce(298) || original.date().day_of_year < 33) original.step_days(1);
    std::uint8_t home = 0;
    for (std::size_t s = 0; s < setup.zones->data().sites.size(); ++s) {
        if (setup.zones->data().sites[s].id == "monte_del_castro") home = static_cast<std::uint8_t>(s);
    }
    OrderRequest burn;
    burn.day = original.days_elapsed() + 1;
    burn.kind = order_kind::kBurn;
    burn.target = setup.founded;
    burn.params = {home, 0, mountain_code::kTomorrow, 0};
    (void)original.submit_order(burn);
    // P1001: «mañana» that does not catch waits for the first good day.
    for (int d = 0; d < 50 && setup.mountain->escapes() == 0; ++d) original.step_days(1);
    REQUIRE(setup.mountain->escapes() > 0);
    const std::vector<std::byte> save = original.save();
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    Rng rng(81);
    int rejected = 0;
    const std::size_t tail = std::min<std::size_t>(save.size(), 60);
    for (int i = 0; i < 80; ++i) {
        std::vector<std::byte> bad = save;
        const auto pos = static_cast<std::size_t>(rng.uniform_int(static_cast<std::int64_t>(save.size() - tail),
                                                                  static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(5);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt mountain fire: " << rejected << " of 80 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt command blocks in a save are rejected or still run (ADR 0062)") {
    FoundingOptions options;
    options.prestige = true;
    FoundingSetup setup = create_founding(98, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.prestige != nullptr);
    World& original = *setup.world;
    // A season closed, some errands asked and the refusals commanded.
    for (int d = 0; d < 100; ++d) {
        if (d % 3 == 0) {
            for (const PersonId id : original.people().living()) {
                const Person& p = original.people().all()[id - 1];
                if (p.home != setup.founded || People::age_years(p, original.days_elapsed()) < 20) continue;
                OrderRequest r;
                r.kind = order_kind::kErrand;
                r.day = original.days_elapsed() + 1;
                r.target = id;
                r.params = {zone_code::kExplore, 4, 1, 0};
                (void)original.submit_order(r);
            }
        }
        original.step_days(1);
        for (const Event& e : original.events().between(original.days_elapsed(), original.days_elapsed())) {
            if (e.kind != event_kind::kErrandAnswer || (e.value & 0xFF) != zone_code::kNo) continue;
            OrderRequest r;
            r.kind = order_kind::kCommandErrand;
            r.day = original.days_elapsed() + 1;
            r.target = e.subject;
            r.params = {zone_code::kExplore, 4, 1, 0};
            (void)original.submit_order(r);
        }
    }
    REQUIRE(setup.prestige->has_state());
    const std::vector<std::byte> save = original.save();

    // The command is the last blob: u32 name length, the name, u64 size, then its block.
    const std::string name(setup.prestige->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(62);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt command blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt neighbour blocks in a save are rejected or still run (ADR 0063)") {
    FoundingOptions options;
    options.neighbours = true;
    FoundingSetup setup = create_founding(5, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.neighbours != nullptr);
    World& original = *setup.world;
    // Until some cattle has left with a neighbour (or three years).
    for (int d = 0; d < 3 * 365 && setup.neighbours->stolen().empty(); ++d) original.step_days(1);
    REQUIRE(setup.neighbours->has_state());
    CHECK(!setup.neighbours->stolen().empty());
    (void)setup.neighbours->set_test_stance(original, war_code::kAlert);
    const std::vector<std::byte> save = original.save();

    // The neighbours are the last blob: u32 name length, the name, u64 size, then its block.
    const std::string name(setup.neighbours->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(63);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt neighbour blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

namespace {

// With the neighbours (B and C, and A) or only the causes inside (3b), the
// last with a house set aside and a boundary marked.
void corrupt_conflict_blocks(bool neighbours, bool defence = false, bool plan = false, bool pleas = false) {
    FoundingOptions options;
    options.neighbours = neighbours;
    options.conflicts = true;
    options.prestige = plan || pleas;
    FoundingSetup setup = create_founding(9, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts != nullptr);
    World& original = *setup.world;
    if (!neighbours) {
        original.step_days(1);
        const std::vector<HouseFood> houses = setup.food->houses(original, setup.founded);
        REQUIRE(houses.size() >= 3);
        const std::uint32_t a = setup.conflicts->open_test_house_conflict(original, conflict_code::kCauseWork,
                                                                         houses[0].house, houses[1].house, 2, true);
        REQUIRE(setup.conflicts->close_test_conflict(original, a, conflict_code::kShunning));
        const std::uint32_t b = setup.conflicts->open_test_house_conflict(original, conflict_code::kCauseBorders,
                                                                         houses[0].house, houses[2].house, 2, true);
        REQUIRE(setup.conflicts->close_test_conflict(original, b, conflict_code::kCompensation));
        REQUIRE(!setup.conflicts->set_aside_houses().empty());
        // QA 1 of 3b (ADR 0063 §18): a fight of a pair, so the block has its fourth part.
        const std::uint32_t f = setup.conflicts->open_test_house_conflict(original, conflict_code::kCauseStrayCattle,
                                                                         houses[1].house, houses[2].house, 2, true);
        REQUIRE(setup.conflicts->close_test_conflict(original, f, conflict_code::kFight));
        REQUIRE(!setup.conflicts->pair_fights().empty());
        // §18.9: a break and a house that talks of leaving, so the block has its fifth part.
        const std::uint32_t r = setup.conflicts->open_test_house_conflict(original, conflict_code::kCauseTrespass,
                                                                         houses[1].house, houses[2].house, 3, true);
        REQUIRE(setup.conflicts->close_test_conflict(original, r, conflict_code::kBreak));
        REQUIRE(setup.conflicts->warn_test(original, houses[1].house, houses[2].house));
        if (pleas) {
            // ADR 0104: a mediation with a side, so the block has its tenth part (after empty ones).
            REQUIRE(setup.prestige->set_test_rank(setup.founded, prestige_code::kListened, 50));
            const std::uint32_t m = setup.conflicts->open_test_house_conflict(original, conflict_code::kCauseStrayCattle,
                                                                             houses[0].house, houses[2].house, 2, false);
            OrderRequest mediate;
            mediate.day = original.days_elapsed() + 1;
            mediate.kind = order_kind::kMediate;
            mediate.target = m;
            mediate.params[0] = plea_code::kSideComplainant;
            REQUIRE(original.submit_order(mediate) != kNoOrder);
            original.step_days(2);
            REQUIRE(!setup.conflicts->pleas().empty());
        }
    }
    // Until a conflict is open with a few behind it (or eight years).
    const auto open = [&]() {
        for (const Conflict& c : setup.conflicts->conflicts()) {
            if (c.open()) return true;
        }
        return false;
    };
    for (int d = 0; d < 8 * 365 && !(open() && setup.conflicts->conflicts().size() >= 3); ++d) original.step_days(1);
    // Stage 4a: until somebody is healing a wound (the needs' new part) and a
    // party has been out (or ten years more).
    bool chased = false;
    for (int d = 0; defence && d < 10 * 365 && (setup.needs->wounds().empty() || !chased); ++d) {
        original.step_days(1);
        chased = chased || !setup.conflicts->chases().empty();
    }
    if (defence) REQUIRE(!setup.needs->wounds().empty());
    // 0085: the thefts against us left their cases (the conflicts' seventh part).
    if (defence) REQUIRE(!setup.conflicts->theft_cases().empty());
    // ADR 0063 §21.5 (P1447): ... with the trail at dawn of each (the eighth part, after the seventh).
    if (defence) CHECK(setup.conflicts->theft_cases().front().dawn != theft_code::kHowUnread);
    if (plan) {
        // Stage 4b: a sequel (the needs' block after the wounds) and a role
        // given (the conflicts' sixth part).
        PersonId man = kNobody;
        for (const PersonId id : original.people().living()) {
            const Person& p = original.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, original.days_elapsed());
            if (p.home == setup.founded && p.sex == Sex::Male && age >= 16 && age <= 45 && man == kNobody) man = id;
        }
        REQUIRE(man != kNobody);
        setup.needs->add_sequel_for_test(man, war_code::kLame);
        REQUIRE(setup.prestige->set_test_rank(setup.founded, prestige_code::kFollowed, 60));
        OrderRequest o;
        o.day = original.days_elapsed() + 1;
        o.kind = order_kind::kRole;
        o.target = man;
        o.params[0] = war_code::kRoleLookout;
        REQUIRE(original.submit_order(o) != kNoOrder);
        original.step_days(1);
        REQUIRE(!setup.conflicts->roles_given().empty());
        REQUIRE(!setup.needs->sequels().empty());
        // P1412: a theft by a castro of scale B, known by the beast seen, and
        // the party gone to their castro (the conflicts' ninth part, with its raid).
        const NeighbourData& nd = setup.neighbours->neighbours();
        std::uint8_t near = neighbour_code::kCount;
        for (std::uint8_t n = 0; n < neighbour_code::kCount && near == neighbour_code::kCount; ++n) {
            if (nd.neighbours[n].kind != neighbour_code::kGroup && nd.neighbours[n].scale == conflict_scale::kB &&
                setup.neighbours->exists(original, n, original.date().year)) {
                near = n;
            }
        }
        PersonId cows = kNobody;
        for (const HouseFood& h : setup.food->houses(original, setup.founded)) {
            if (cows == kNobody && h.heads[food_code::kCattle].floor_int() >= 1) cows = h.house;
        }
        REQUIRE(near != neighbour_code::kCount);
        REQUIRE(cows != kNobody);
        setup.neighbours->force_theft_for_test(cows, false, near);
        original.step_days(1);
        const std::uint32_t number = static_cast<std::uint32_t>(setup.conflicts->theft_cases().size());
        REQUIRE(number > 0);
        OrderRequest leave;
        leave.day = original.days_elapsed() + 1;
        leave.kind = order_kind::kChase;
        leave.target = cows;
        leave.params[0] = chase_code::kLeave;
        (void)original.submit_order(leave);
        original.step_days(1);
        if (setup.conflicts->theft_cases()[number - 1].phase != theft_code::kClosed) {
            REQUIRE(setup.conflicts->clue_for_test(original, number, theft_code::kClueHerd, near));
        }
        OrderRequest raid;
        raid.day = original.days_elapsed() + 1;
        raid.kind = order_kind::kRaid;
        raid.target = cows;
        raid.params[0] = number;
        REQUIRE(original.submit_order(raid) != kNoOrder);
        original.step_days(1);
        REQUIRE(!setup.conflicts->raids().empty());
    }
    REQUIRE(setup.conflicts->has_state());
    CHECK(open());
    if (!neighbours) CHECK(!setup.conflicts->leave_warnings().empty());  // the fifth part in the save
    const std::vector<std::byte> save = original.save();

    // The conflicts are the last blob: u32 name length, the name, u64 size,
    // then its block (with the defence, from the needs' blob on).
    const std::string name(defence ? setup.needs->name() : setup.conflicts->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());

    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);  // cut short
    CHECK(refused(bad));
    Rng rng(64);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(100);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt conflict blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

}  // namespace

TEST_CASE("Corrupt conflict blocks in a save are rejected or still run (ADR 0063 §11)") {
    corrupt_conflict_blocks(true);
}

TEST_CASE("Corrupt conflict blocks with the causes inside are rejected or still run (ADR 0063 §12)") {
    corrupt_conflict_blocks(false);
}

TEST_CASE("Corrupt mediations of the disputes inside are rejected or still run (ADR 0104)") {
    corrupt_conflict_blocks(false, false, false, true);
}

TEST_CASE("Corrupt wounds and chases of stage 4a are rejected or still run (ADR 0063 §16)") {
    corrupt_conflict_blocks(true, true);
}

TEST_CASE("Corrupt sequels and roles of stage 4b are rejected or still run (ADR 0063 §16.2)") {
    corrupt_conflict_blocks(true, true, true);
}

TEST_CASE("Corrupt life blocks of Una vida are rejected or still run (ADR 0053)") {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    FoundingSetup setup = create_founding(97, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    PersonId led = kNobody;
    for (const PersonId id : original.people().living()) {
        if (led == kNobody && setup.life->can_lead(original, id)) led = id;
    }
    OrderRequest lead;
    lead.day = original.days_elapsed() + 1;
    lead.kind = order_kind::kPersonLead;
    lead.target = led;
    REQUIRE(original.submit_order(lead) != kNoOrder);
    OrderRequest routine = lead;
    routine.day += 1;
    routine.kind = order_kind::kPersonRoutine;
    routine.params = {1, 0, 0, 0};
    REQUIRE(original.submit_order(routine) != kNoOrder);
    // QA 1 of M2: saying yes to every chat, so the block carries M2's facts, things
    // known and promises (kLoad and kMind among them) for the mutations to hit.
    for (int d = 0; d < 120; ++d) {
        for (int n = 0; n < 3; ++n) {
            OrderRequest answer;
            answer.day = original.days_elapsed() + 1;
            answer.kind = order_kind::kTalkAnswer;
            answer.target = led;
            answer.params = {n, 1, 0, 0};
            (void)original.submit_order(answer);
        }
        original.step_days(1);
    }
    REQUIRE(setup.life->has_state());
    CHECK_FALSE(setup.life->facts().empty());
    const std::vector<std::byte> save = original.save();
    // The life block is the last blob.
    const std::string name(setup.life->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    put_le(bad, blob, 0x0123456789ABCDEFULL, 8);  // another vida.json
    CHECK(refused(bad));
    bad = save;
    put_le(bad, blob + 8, 7, 1);  // an unknown mode
    CHECK(refused(bad));
    Rng rng(53);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt life blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

// P957 and P961: the section at the end of the life block (the warning of each promise
// and who worked on a work of another house; seed 20 has a witness by day 52). Flips
// there are rejected or run; a block of before (without it) loads and goes on.
TEST_CASE("Corrupt witnesses and warnings of Una vida are rejected or still run (P957, P961)") {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    FoundingSetup setup = create_founding(20, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    for (const PersonId id : original.people().living()) {
        if (!setup.life->can_lead(original, id)) continue;
        OrderRequest lead;
        lead.day = original.days_elapsed() + 1;
        lead.kind = order_kind::kPersonLead;
        lead.target = id;
        REQUIRE(original.submit_order(lead) != kNoOrder);
        break;
    }
    Rng answers(20);
    for (int d = 0; d < 200 && setup.life->witness_count() == 0; ++d) {
        for (int n = 0; n < 3; ++n) {
            OrderRequest answer;
            answer.day = original.days_elapsed() + 1;
            answer.kind = order_kind::kTalkAnswer;
            answer.target = setup.life->led();
            answer.params = {n, answers.uniform_int(1, 3), 0, 0};
            (void)original.submit_order(answer);
        }
        original.step_days(1);
    }
    REQUIRE(setup.life->witness_count() > 0U);
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.life->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    Rng rng(57);
    std::vector<std::byte> bad;
    const std::size_t size_at = static_cast<std::size_t>(found - save.begin()) + tag.size();
    std::uint64_t blob_size = 0;
    for (std::size_t i = 0; i < 8; ++i) blob_size |= static_cast<std::uint64_t>(save[size_at + i]) << (8 * i);
    // QA 2 of M2: and the visits' part after it, if any promise has one.
    const bool visits = std::any_of(setup.life->promises().begin(), setup.life->promises().end(), [](const LifeSystem::Promise& p) {
        return p.visit != kNobody || p.visit_words != visit_words::kHouse;
    });
    const std::size_t section = 4 + setup.life->promises().size() + 4 + 20 * setup.life->witness_count() +
                                (visits ? 4 + 5 * setup.life->promises().size() : 0);
    REQUIRE(blob_size > section);
    const std::size_t end = blob + static_cast<std::size_t>(blob_size);
    for (int i = 0; i < 100; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(rng.uniform_int(static_cast<std::int64_t>(end - section), static_cast<std::int64_t>(end) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("P957/P961 mutation " << i << " at byte " << pos);
        if (refused(bad)) continue;
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    std::vector<std::byte> before(save.begin(), save.begin() + static_cast<std::ptrdiff_t>(end - section));
    before.insert(before.end(), save.begin() + static_cast<std::ptrdiff_t>(end), save.end());
    put_le(before, size_at, blob_size - section, 8);
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(before)));
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
}

// QA 2 of M2 (Q2-5 b, Q2-11): the visits' part, last in the life block (whom each visit is to
// and how it was said). Flips there are rejected or run; without it (a block of before), loads.
TEST_CASE("Corrupt visits of Una vida are rejected or still run (QA 2 of M2)") {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    FoundingSetup setup = create_founding(7, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    World& original = *setup.world;
    for (const PersonId id : original.people().living()) {
        if (!setup.life->can_lead(original, id)) continue;
        OrderRequest lead;
        lead.day = original.days_elapsed() + 1;
        lead.kind = order_kind::kPersonLead;
        lead.target = id;
        REQUIRE(original.submit_order(lead) != kNoOrder);
        break;
    }
    const auto has_visit = [&] {
        return std::any_of(setup.life->promises().begin(), setup.life->promises().end(),
                           [](const LifeSystem::Promise& p) { return p.kind == promise_kind::kVisit && p.visit != kNobody; });
    };
    // Without the news of her house (P1175, P1207): their section would follow the visits'.
    const auto ready = [&] { return has_visit() && !setup.life->has_house_news(); };
    for (int d = 0; d < 400 && !ready(); ++d) {
        for (int n = 0; n < 3; ++n) {
            OrderRequest answer;
            answer.day = original.days_elapsed() + 1;
            answer.kind = order_kind::kTalkAnswer;
            answer.target = setup.life->led();
            answer.params = {n, 1 + (d + n) % 2, 0, 0};  // 1 and 2: the answers that promise a visit
            (void)original.submit_order(answer);
        }
        original.step_days(1);
    }
    REQUIRE(ready());
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.life->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t size_at = static_cast<std::size_t>(found - save.begin()) + tag.size();
    std::uint64_t blob_size = 0;
    for (std::size_t i = 0; i < 8; ++i) blob_size |= static_cast<std::uint64_t>(save[size_at + i]) << (8 * i);
    const std::size_t end = size_at + 8 + static_cast<std::size_t>(blob_size);
    // The visits' part (Q2-5) and, after it, who told each promise (P971), if any: both go.
    const bool told = std::any_of(setup.life->promises().begin(), setup.life->promises().end(),
                                  [](const LifeSystem::Promise& p) { return p.told != kNobody; });
    const std::size_t section = 4 + 5 * setup.life->promises().size() + (told ? 4 + 4 * setup.life->promises().size() : 0);
    REQUIRE(blob_size > section);
    Rng rng(58);
    std::size_t rejected = 0;
    for (int i = 0; i < 100; ++i) {
        std::vector<std::byte> bad = save;
        const auto pos = static_cast<std::size_t>(rng.uniform_int(static_cast<std::int64_t>(end - section), static_cast<std::int64_t>(end) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("visit mutation " << i << " at byte " << pos);
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (!target.load(std::span<const std::byte>(bad))) {
            CHECK(target.state_hash() == before);
            ++rejected;
            continue;
        }
        target.step_days(30);
        CHECK(target.days_elapsed() > 0);
    }
    CHECK(rejected > 0);
    std::vector<std::byte> before(save.begin(), save.begin() + static_cast<std::ptrdiff_t>(end - section));
    before.insert(before.end(), save.begin() + static_cast<std::ptrdiff_t>(end), save.end());
    put_le(before, size_at, blob_size - section, 8);
    World target = castro_world(0);
    REQUIRE(target.load(std::span<const std::byte>(before)));
    target.step_days(30);
    CHECK(target.days_elapsed() > 0);
}

TEST_CASE("Corrupt arrivals in a save are rejected or still run (ADR 0091)") {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.arrivals = true;
    FoundingSetup setup = create_founding(91, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.arrivals->has_state());
    World& original = *setup.world;
    // Two arrivals: one of Alto do Castro (real people) and a couple of Meira, both waiting.
    setup.arrivals->force_arrival_for_test(neighbour_code::kAltoDoCastro, arrival_code::kNone, arrival_code::kAlone);
    original.step_days(3);
    setup.arrivals->force_arrival_for_test(neighbour_code::kMeira, arrival_code::kHunger, arrival_code::kCouple);
    original.step_days(3);
    REQUIRE_FALSE(setup.arrivals->arrivals().empty());
    const std::vector<std::byte> save = original.save();

    // The arrivals are the last blob: u32 name length, the name, u64 size, then its block.
    const std::string name(setup.arrivals->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    std::vector<std::byte> bad = save;
    bad.resize(save.size() - 3);
    CHECK(refused(bad));
    Rng rng(91);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(120);  // through the vote and the day after
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt arrival blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt weddings in a save are rejected or still run (ADR 0094)") {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.neighbour_weddings = true;
    FoundingSetup setup = create_founding(23, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.weddings->has_state());
    World& original = *setup.world;
    // Two forced weddings: one who comes and one who goes (whoever may, as the draw).
    for (std::uint8_t comes = 1; comes <= 2; ++comes) {
        for (int month = 0; month < 12 * 15 && setup.weddings->weddings().size() < comes; ++month) {
            const std::vector<PersonId> houses = provisional_households(
                original, setup.agenda->data().params, setup.demography, original.days_elapsed());
            PersonId who = kNobody;
            for (const PersonId id : original.people().living()) {
                if (original.people().all()[id - 1].home == setup.founded &&
                    setup.weddings->why_not(original, id, houses) == wedding_code::kMay) {
                    who = id;
                    break;
                }
            }
            if (who != kNobody) {
                setup.weddings->force_wedding_for_test(who, neighbour_code::kMeira, comes);
                original.step_days(1);
            } else {
                original.step_days(30);
            }
        }
    }
    REQUIRE_FALSE(setup.weddings->weddings().empty());
    const std::vector<std::byte> save = original.save();
    const std::string name(setup.weddings->name());
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    REQUIRE(found != save.end());
    const std::size_t blob = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    REQUIRE(blob < save.size());
    const auto refused = [](const std::vector<std::byte>& bad) {
        World target = castro_world(0);
        const std::uint64_t before = target.state_hash();
        if (target.load(std::span<const std::byte>(bad))) return false;
        CHECK(target.state_hash() == before);
        return true;
    };
    {
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(save)));
        CHECK(target.state_hash() == original.state_hash());
    }
    Rng rng(94);
    int rejected = 0;
    for (int i = 0; i < 200; ++i) {
        std::vector<std::byte> bad = save;
        const auto pos = static_cast<std::size_t>(
            rng.uniform_int(static_cast<std::int64_t>(blob), static_cast<std::int64_t>(save.size()) - 1));
        bad[pos] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << pos);
        if (refused(bad)) {
            ++rejected;
            continue;
        }
        World target = castro_world(0);
        REQUIRE(target.load(std::span<const std::byte>(bad)));
        target.step_days(40);  // through the first day of a month
        CHECK(target.days_elapsed() > 0);
    }
    MESSAGE("corrupt wedding blocks: " << rejected << " of 200 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt text game saves are rejected or still run (ADR 0033)") {
    text::GameOptions options;
    options.seed = 94;
    options.data_dir = GALSIM_DATA_DIR;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    REQUIRE(game->execute("proponer techo c", out));
    REQUIRE(game->execute("dia 5", out));
    const std::vector<std::byte> save = game->save();
    REQUIRE(text::TextGame::load(options, save, error) != nullptr);

    // Flips anywhere are caught by the checksum; with the checksum made right
    // again they reach the envelope and the core loader, which must cope.
    const auto reseal = [](std::vector<std::byte>& bytes) {
        const std::uint64_t sum =
            text::TextGame::checksum(std::span<const std::byte>(bytes).first(bytes.size() - 8));
        put_le(bytes, bytes.size() - 8, sum, 8);
    };
    Rng rng(32);
    int rejected = 0;
    for (int i = 0; i < 60; ++i) {
        std::vector<std::byte> bad = save;
        // Mostly the envelope and the head of the core save, where the counts are.
        const std::int64_t last = i % 2 == 0 ? 200 : static_cast<std::int64_t>(save.size()) - 9;
        const auto at = static_cast<std::size_t>(rng.uniform_int(0, last));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        INFO("mutation " << i << " at byte " << at);
        CHECK(text::TextGame::load(options, bad, error) == nullptr);  // the checksum no longer fits
        reseal(bad);
        const std::unique_ptr<text::TextGame> loaded = text::TextGame::load(options, bad, error);
        if (loaded == nullptr) {
            CHECK_FALSE(error.empty());
            ++rejected;
            continue;
        }
        std::ostringstream played;
        CHECK(loaded->execute("seguir", played));
        CHECK(loaded->execute("mis-ordenes", played));
        CHECK(loaded->day() >= 0);
    }
    MESSAGE("corrupt text game saves: " << rejected << " of 60 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("A corrupt memory of the larder is refused or still runs (despensa v2, D2)") {
    text::GameOptions options;
    options.seed = 94;
    options.data_dir = GALSIM_DATA_DIR;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    REQUIRE(game->execute("semana 3", out));
    const std::vector<std::byte> good = game->larder_view()->save_memory();
    const std::vector<std::byte> save = game->save();
    Rng rng(33);
    int refused = 0;
    // The memory goes after the world's save (version 5); the last day of the
    // text follows it (version 7, DU12a; the byte of colocar between them, version 6): find it, flip a byte of it and reseal.
    const auto found = std::search(save.begin(), save.end(), good.begin(), good.end());
    REQUIRE(found != save.end());
    const auto from = static_cast<std::size_t>(found - save.begin());
    for (int i = 0; i < 80; ++i) {
        std::vector<std::byte> bad = save;
        const auto at = from + static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(good.size()) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        const std::uint64_t sum = text::TextGame::checksum(std::span<const std::byte>(bad).first(bad.size() - 8));
        put_le(bad, bad.size() - 8, sum, 8);
        INFO("mutation " << i << " at byte " << at);
        const std::unique_ptr<text::TextGame> loaded = text::TextGame::load(options, bad, error);
        if (loaded == nullptr) {
            CHECK_FALSE(error.empty());
            ++refused;
            continue;
        }
        std::ostringstream played;
        CHECK(loaded->execute("despensa", played));
        CHECK(loaded->execute("despensa castro", played));
        CHECK(loaded->execute("semana", played));
        CHECK(loaded->execute("despensa", played));
    }
    MESSAGE("corrupt larder memories: " << refused << " of 80 refused");
}

TEST_CASE("A corrupt last day of the text is refused or still runs (DU12a, ADR 0033)") {
    // The food's groups, the construction's day, the zones of the day and the
    // start of the last report: the envelope after the larder's memory and colocar's byte (version 7).
    text::GameOptions options;
    options.seed = 94;
    options.data_dir = GALSIM_DATA_DIR;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    REQUIRE(game->execute("zona sugerir", out));
    REQUIRE(game->execute("semana 3", out));
    const std::vector<std::byte> memory = game->larder_view()->save_memory();
    const std::vector<std::byte> save = game->save();
    const auto found = std::search(save.begin(), save.end(), memory.begin(), memory.end());
    REQUIRE(found != save.end());
    const auto from = static_cast<std::size_t>(found - save.begin()) + memory.size();
    REQUIRE(from + 8 < save.size());
    Rng rng(34);
    int refused = 0;
    for (int i = 0; i < 120; ++i) {
        std::vector<std::byte> bad = save;
        const auto at = from + static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(save.size() - 8 - from) - 1));
        bad[at] ^= std::byte{static_cast<unsigned char>(1U << rng.uniform_int(0, 7))};
        const std::uint64_t sum = text::TextGame::checksum(std::span<const std::byte>(bad).first(bad.size() - 8));
        put_le(bad, bad.size() - 8, sum, 8);
        INFO("mutation " << i << " at byte " << at);
        const std::unique_ptr<text::TextGame> loaded = text::TextGame::load(options, bad, error);
        if (loaded == nullptr) {
            CHECK_FALSE(error.empty());
            ++refused;
            continue;
        }
        std::ostringstream played;
        loaded->intro(played);  // the last report written again from its first day
        for (const char* command : {"novedades", "obras", "zonas", "despensa", "gente", "parte", "dia", "obras", "zonas"}) {
            CHECK(loaded->execute(command, played));
        }
    }
    MESSAGE("corrupt last days of the text: " << refused << " of 120 refused");
    CHECK(refused > 0);
}

TEST_CASE("Corrupt games through the C bridge are rejected or still read (ADR 0045 block 3)") {
    char error[256] = {0};
    galsim_game* game = galsim_game_create(95, GALSIM_GAME_TEXT, GALSIM_DATA_DIR, error, sizeof error);
    REQUIRE_MESSAGE(game != nullptr, error);
    REQUIRE(galsim_game_execute(game, "dia 3") == 1);
    std::vector<std::uint8_t> save(galsim_game_save(game, nullptr, 0));
    REQUIRE(galsim_game_save(game, save.data(), save.size()) == save.size());
    galsim_game_destroy(game);

    Rng rng(33);
    int rejected = 0;
    std::vector<char> buffer(1 << 16);
    for (int i = 0; i < 24; ++i) {
        std::vector<std::uint8_t> bad = save;
        if (i % 3 == 0) {
            bad.resize(static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(save.size()) - 1)));
        } else {
            const auto at = static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(save.size()) - 9));
            bad[at] ^= static_cast<std::uint8_t>(1U << rng.uniform_int(0, 7));
            const std::uint64_t sum = text::TextGame::checksum(
                std::span<const std::byte>(reinterpret_cast<const std::byte*>(bad.data()), bad.size() - 8));
            for (std::size_t k = 0; k < 8; ++k) bad[bad.size() - 8 + k] = static_cast<std::uint8_t>(sum >> (8 * k));
        }
        INFO("mutation " << i);
        galsim_game* loaded = galsim_game_load(bad.data(), bad.size(), GALSIM_DATA_DIR, error, sizeof error);
        if (loaded == nullptr) {
            CHECK(error[0] != '\0');
            ++rejected;
            continue;
        }
        CHECK(galsim_game_execute(loaded, "dia") == 1);
        galsim_report report{};
        CHECK(galsim_game_report(loaded, &report) == 1);
        for (std::uint32_t part = 0; part < GALSIM_REPORT_PARTS; ++part) {
            for (std::uint32_t k = 0; k < report.lines[part]; ++k) {
                CHECK(galsim_game_report_line(loaded, part, k, nullptr, buffer.data(), buffer.size()) > 0);
            }
        }
        for (std::uint32_t k = 0; k < galsim_game_warning_count(loaded); ++k) {
            CHECK(galsim_game_warning_text(loaded, k, buffer.data(), buffer.size()) > 0);
        }
        (void)galsim_game_sheet(loaded, GALSIM_PANEL_PEOPLE, 0, buffer.data(), buffer.size());
        (void)galsim_game_sheet(loaded, GALSIM_SHEET_PERSON, 1, buffer.data(), buffer.size());
        CHECK(galsim_world_days_elapsed(galsim_game_world(loaded)) > 0);
        galsim_game_destroy(loaded);
    }
    MESSAGE("corrupt games through the C bridge: " << rejected << " of 24 rejected");
    CHECK(rejected > 0);
}

TEST_CASE("Corrupt data files are rejected or loaded without crashing") {
    const std::string dir = GALSIM_DATA_DIR;
    const std::string files[] = {"demografia.json", "nombres.json", "economia.json", "cultivos.json",
                                 "ganado.json", "calendario.json", "silvestres.json",
                                 "yacimientos.json", "ganado_ciclo.json", "actividades.json",
                                 "asamblea.json", "causas_muerte.json", "tarjetas.json", "comida.json", "clima.json",
                                 "habilidades.json", "construccion.json", "necesidades.json", "vida.json", "zonas.json", "charla.json",
                                 "mando.json", "vecinos.json", "conflictos.json", "guerra.json", "monte.json",
                                 "despensa.json", "llegadas.json"};
    const json::ParseResult crops = json::parse(read_text(dir + "/cultivos.json"));
    const json::ParseResult species = json::parse(read_text(dir + "/ganado.json"));
    const json::ParseResult calendar = json::parse(read_text(dir + "/calendario.json"));
    REQUIRE(crops);
    REQUIRE(species);
    REQUIRE(calendar);
    const FarmingLoadResult farming = farming_from_json(*crops.value, *species.value, *calendar.value);
    REQUIRE(farming);
    const json::ParseResult food_doc = json::parse(read_text(dir + "/comida.json"));
    const json::ParseResult climate_doc = json::parse(read_text(dir + "/clima.json"));
    const EconomyLoadResult economy = load_economy(dir + "/economia.json");
    REQUIRE(food_doc);
    REQUIRE(climate_doc);
    REQUIRE(economy);
    const AgendaLoadResult agenda = load_agenda(dir + "/actividades.json", *farming.data);
    REQUIRE(agenda);
    const SkillsLoadResult skills = load_skills(dir + "/habilidades.json", *agenda.data);
    REQUIRE(skills);
    const EpochLoadResult epochs = load_epochs(dir + "/epocas.json");
    REQUIRE(epochs);
    const SiteLoadResult sites = load_sites(dir);
    REQUIRE(sites);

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
            } else if (file == "actividades.json") {
                const AgendaLoadResult r = agenda_from_json(doc, *farming.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "asamblea.json") {
                const AssemblyLoadResult r = assembly_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "causas_muerte.json") {
                const DeathCauseLoadResult r = death_causes_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "tarjetas.json") {  // ADR 0099
                const CardDataLoadResult r = card_data_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "comida.json" || file == "clima.json") {
                const FoodLoadResult r = food_from_json(file == "comida.json" ? doc : *food_doc.value,
                                                        file == "clima.json" ? doc : *climate_doc.value, *economy.params);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "habilidades.json") {
                const SkillsLoadResult r = skills_from_json(doc, *agenda.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "construccion.json") {
                const ConstructionLoadResult r =
                    construction_from_json(doc, *agenda.data, *skills.data, *farming.data, *epochs.table);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "vida.json") {
                const LifeLoadResult r = life_from_json(doc, *agenda.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "charla.json") {
                const TalkLoadResult r = talk_from_json(doc, *agenda.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "necesidades.json") {
                const NeedsLoadResult r = needs_from_json(doc, *agenda.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "zonas.json") {
                const ZonesLoadResult r = zones_from_json(doc, *agenda.data);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "monte.json") {
                const MountainLoadResult r = mountain_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "despensa.json") {
                const LarderLoadResult r = larder_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "llegadas.json") {  // ADR 0091
                const ArrivalLoadResult r = arrivals_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "mando.json") {
                const PrestigeLoadResult r = prestige_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "vecinos.json") {
                const NeighbourLoadResult r = neighbours_from_json(doc, *sites.table);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "conflictos.json") {
                const ConflictLoadResult r = conflicts_from_json(doc);
                if (!r) CHECK_FALSE(r.error.empty());
            } else if (file == "guerra.json") {
                const WarLoadResult r = war_from_json(doc);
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
                // E2s (ADR 0079): the seed doses of the food come from cultivos.json too.
                if (file == "cultivos.json") {
                    FoodData food_data;
                    const std::string error = seed_doses_from_json(doc, food_data);
                    (void)error;
                    for (const Fixed v : food_data.seed_dose) CHECK(v >= Fixed::zero());
                }
            }
        }
    }
    CHECK(rejected > 0);
}
