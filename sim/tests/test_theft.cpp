// The theft by situation (decision 0085 §3; conflictos.md §17; ADR 0063 §21):
// the thieves caught choose first (P1410), what the castro knows (P1413) and
// the clues (P1414), accusing and asking to see their herd (P1415, P1416) and
// the house robbed without the player (P1417).
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup defended(std::uint64_t seed) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts->defence_on());
    return setup;
}

OrderRequest order(const World& world, std::uint32_t kind, std::uint32_t target, std::int64_t p0, std::int64_t p1 = 0,
                   std::int64_t p2 = 0) {
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = kind;
    o.target = target;
    o.params[0] = p0;
    o.params[1] = p1;
    o.params[2] = p2;
    return o;
}

// Every day, the answer `answer` (803 kLetRun / kGoAfter) for tonight's thefts.
void answer_thefts(World& world, const ConflictSystem& cs, std::int64_t answer) {
    for (const Chase& c : cs.chases()) {
        if (c.theft_day != world.days_elapsed() || !c.can) continue;
        (void)world.submit_order(order(world, order_kind::kEncounter, c.house, answer));
    }
}

}  // namespace

TEST_CASE("0085 P1410: the thieves caught choose first: drop and run, stand, or they know each other") {
    std::int64_t drops = 0;
    std::int64_t stands = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        FoundingSetup s = defended(seed);
        s.world->step_days(6 * 365);
        const std::span<const Event> log = s.world->events().events();
        for (std::size_t i = 0; i < log.size(); ++i) {
            const Event& e = log[i];
            if (e.kind != event_kind::kThievesChoice) continue;
            // Each choice follows the event 63 of a party that caught them, the same day.
            bool caught = false;
            for (const Event& f : s.world->events().between(e.day, e.day)) {
                if (f.kind == event_kind::kChase && f.subject == e.subject && f.object == e.object &&
                    chase_code::chase_caught_of(f.value)) {
                    caught = true;
                }
            }
            CHECK(caught);
            const std::uint8_t choice = chase_code::choice_of(e.value);
            CHECK(choice <= chase_code::kTheyRecognise);
            CHECK(chase_code::choice_permille_of(e.value) <= 1000);
            if (choice == chase_code::kTheyDrop) {
                ++drops;
                // Without the player, «dejarlos ir»: the cattle back and no clash.
                CHECK(chase_code::choice_answer_of(e.value) == chase_code::kLetRun);
                CHECK(chase_code::choice_after_of(e.value) == chase_code::kAfterNone);
                bool back = false;
                bool clash = false;
                for (const Event& f : s.world->events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kCompensationPaid && f.object == e.object &&
                        static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF) ==
                            conflict_value::kReturned) {
                        back = true;
                    }
                    clash = clash || (f.kind == event_kind::kClash && f.subject == e.subject);
                }
                CHECK(back);
                CHECK_FALSE(clash);
            } else {
                ++stands;
                if (choice == chase_code::kTheyRecognise) CHECK(chase_code::choice_answer_of(e.value) == chase_code::kTalk);
            }
        }
    }
    MESSAGE("caught: " << drops << " dropped and ran, " << stands << " stood or knew each other");
    CHECK(drops > 0);
    CHECK(stands > 0);
}

TEST_CASE("0085 P1410: «ir tras ellos» by order: one round with them running; same seed, same world; save and load") {
    std::int64_t after = 0;
    for (std::uint64_t seed = 1; seed <= 8 && after == 0; ++seed) {
        FoundingSetup a = defended(seed);
        FoundingSetup b = defended(seed);
        for (int d = 0; d < 6 * 365 && after == 0; ++d) {
            answer_thefts(*a.world, *a.conflicts, chase_code::kGoAfter);
            answer_thefts(*b.world, *b.conflicts, chase_code::kGoAfter);
            a.world->step_days(1);
            b.world->step_days(1);
            for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
                if (e.kind != event_kind::kThievesChoice || chase_code::choice_of(e.value) != chase_code::kTheyDrop) continue;
                CHECK(chase_code::choice_answer_of(e.value) == chase_code::kGoAfter);
                // The clash of one round comes before; caught when they gave way.
                const Event* clash = nullptr;
                for (const Event& f : a.world->events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kClash && f.subject == e.subject) clash = &f;
                }
                REQUIRE(clash != nullptr);
                CHECK(chase_code::clash_rounds_of(clash->value) == 1);
                CHECK(chase_code::clash_back_of(clash->value) == 0);
                CHECK((chase_code::choice_after_of(e.value) == chase_code::kAfterCaught) ==
                      (chase_code::clash_yielded_of(clash->value) == chase_code::kTheirsYield));
                ++after;
            }
        }
        if (after == 0) continue;
        CHECK(a.world->state_hash() == b.world->state_hash());
        // An answer given and not used yet survives a save.
        bool pending = false;
        for (int d = 0; d < 6 * 365 && !pending; ++d) {
            answer_thefts(*a.world, *a.conflicts, chase_code::kGoAfter);
            a.world->step_days(1);
            pending = std::any_of(a.conflicts->chases().begin(), a.conflicts->chases().end(),
                                  [](const Chase& c) { return c.dropped == chase_code::kGoAfter; });
        }
        const std::vector<std::byte> save = a.world->save();
        WorldConfig config;
        config.seed = 999;
        config.start_year = from_bce(250);
        World loaded(config);
        const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
        REQUIRE_MESSAGE(systems, systems.error);
        REQUIRE(loaded.load(save));
        CHECK(loaded.state_hash() == a.world->state_hash());
        if (pending) {
            CHECK(std::any_of(systems.conflicts->chases().begin(), systems.conflicts->chases().end(),
                              [](const Chase& c) { return c.dropped == chase_code::kGoAfter; }));
        }
        for (int k = 0; k < 2; ++k) {
            a.world->step_days(365);
            loaded.step_days(365);
            REQUIRE(loaded.state_hash() == a.world->state_hash());
        }
    }
    CHECK(after > 0);
}

TEST_CASE("0085 P1410: the 803 answers when they drop the cattle; the others still need a chase") {
    FoundingSetup s = defended(5);
    // Without a theft to chase, nothing to answer.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kEncounter, 0, chase_code::kGoAfter)) != kNoOrder);
    s.world->step_days(1);
    bool rejected = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        if (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotPossible) rejected = true;
    }
    CHECK(rejected);
    // With a theft to chase, a value out of range is refused as invalid; the two answers are taken.
    bool tried = false;
    for (int d = 0; d < 6 * 365 && !tried; ++d) {
        for (const Chase& c : s.conflicts->chases()) {
            if (c.theft_day != s.world->days_elapsed() || tried) continue;
            REQUIRE(s.world->submit_order(order(*s.world, order_kind::kEncounter, c.house, 7)) != kNoOrder);
            REQUIRE(s.world->submit_order(order(*s.world, order_kind::kEncounter, c.house, chase_code::kLetRun)) != kNoOrder);
            REQUIRE(s.world->submit_order(order(*s.world, order_kind::kEncounter, c.house, chase_code::kScare)) != kNoOrder);
            tried = true;
        }
        s.world->step_days(1);
    }
    REQUIRE(tried);
    std::int32_t invalid = 0;
    std::int32_t applied = 0;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        if (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kInvalidParams) ++invalid;
        if (e.kind == event_kind::kOrderApplied) ++applied;
    }
    CHECK(invalid == 1);
    CHECK(applied >= 2);
}
