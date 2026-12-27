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
#include "galsim/life.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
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

TEST_CASE("0085 P1410, P1430: «ir tras ellos» by order: reach them first, then one round with them running; save and load") {
    std::int64_t after = 0;
    std::int64_t not_reached = 0;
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
                // P1430: not reached, no clash (and no wounded); else the clash
                // of one round comes before, caught when they gave way.
                const Event* clash = nullptr;
                for (const Event& f : a.world->events().between(e.day, e.day)) {
                    if (f.kind == event_kind::kClash && f.subject == e.subject) clash = &f;
                }
                if (chase_code::choice_after_of(e.value) == chase_code::kAfterNotReached) {
                    CHECK(clash == nullptr);
                    ++not_reached;
                    continue;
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
    MESSAGE("went after them and reached: " << after << ", not reached: " << not_reached);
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
            // Kept whole in the enclosure (P1411; more often since P1434): nothing to chase.
            if (c.theft_day != s.world->days_elapsed() || tried || c.heads[0] + c.heads[1] + c.heads[2] + c.heads[3] == 0) continue;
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

TEST_CASE("0085 P1413: every theft against us gets a case the night it happens; the truth only when known; the claim waits") {
    std::int64_t cases = 0;
    std::int64_t waited = 0;
    std::int64_t speech_right = 0;
    std::int64_t speech_wrong = 0;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        FoundingSetup s = defended(seed);
        s.world->step_days(5 * 365);
        const ConflictSystem& cs = *s.conflicts;
        for (const Event& e : s.world->events().events()) {
            // P1432: the clue of the speech at night only weighs: the thief stays on the list, right or wrong.
            if (e.kind != event_kind::kTheftClue) continue;
            const std::uint8_t clue = theft_code::clue_of(e.value);
            if (clue != theft_code::kClueNight && clue != theft_code::kClueNightLocal) continue;
            const TheftCase& k = cs.theft_cases()[static_cast<std::size_t>(static_cast<std::uint64_t>(e.value) >> 32) - 1];
            const bool outsiders = s.neighbours->neighbours().neighbours[k.thief].kind == neighbour_code::kGroup;
            ((clue == theft_code::kClueNight) == outsiders ? speech_right : speech_wrong) += 1;
            CHECK(((static_cast<std::uint64_t>(e.value) >> 16) & (std::uint64_t{1} << k.thief)) != 0);
            CHECK(theft_code::clue_weight_of(e.value) == 1);
        }
        for (const TheftCase& k : cs.theft_cases()) {
            ++cases;
            CHECK((k.suspects & (1U << k.thief)) != 0);
            const Event* dawn = nullptr;
            std::int64_t known_day = -1;
            for (const Event& e : s.world->events().between(k.day, s.world->days_elapsed())) {
                if (e.kind != event_kind::kTheftKnowledge || theft_code::number_of(e.value) != k.number) continue;
                if (dawn == nullptr) dawn = &e;
                // The truth is in the event only when it is known.
                if (theft_code::state_of(e.value) == theft_code::kKnown) {
                    CHECK(e.object == k.thief);
                    if (known_day < 0) known_day = e.day;
                } else {
                    CHECK(e.object == conflict_value::kNoNeighbour);
                }
            }
            // The night of the theft the castro knows what the dawn will show (the trail is read then).
            REQUIRE(dawn != nullptr);
            CHECK(dawn->day == k.day);
            if (k.conflict == 0) continue;
            // While not known (and open), the claim did not move a moment.
            const std::int64_t until = known_day >= 0 ? known_day : k.closed >= 0 ? k.closed : s.world->days_elapsed();
            bool stepped = false;
            for (const Event& e : s.world->events().between(k.day + 1, until - 1)) {
                if (e.kind == event_kind::kConflictStep && e.subject == k.conflict) stepped = true;
            }
            if (known_day < 0 || known_day > k.day + 1) {
                CHECK_FALSE(stepped);
                ++waited;
            }
        }
    }
    MESSAGE("cases " << cases << ", claims that waited " << waited << "; speech at night right " << speech_right << ", wrong "
                     << speech_wrong);
    CHECK(cases > 0);
}

TEST_CASE("0085 P1414-P1416: the beast seen is the proof; accusing and asking to see their herd; save and load") {
    // Until a case is open and not known: the seed and the day, then two worlds there.
    const auto open_case = [](const ConflictSystem& cs) -> const TheftCase* {
        for (const TheftCase& k : cs.theft_cases()) {
            if (k.phase == theft_code::kOpen && k.state != theft_code::kKnown) return &k;
        }
        return nullptr;
    };
    std::uint64_t seed = 0;
    int days = 0;
    for (std::uint64_t t = 1; t <= 12 && seed == 0; ++t) {
        FoundingSetup probe = defended(t);
        for (int d = 1; d <= 8 * 365 && seed == 0; ++d) {
            probe.world->step_days(1);
            if (open_case(*probe.conflicts) != nullptr) {
                seed = t;
                days = d;
            }
        }
    }
    REQUIRE(seed != 0);
    FoundingSetup a = defended(seed);
    FoundingSetup b = defended(seed);
    a.world->step_days(days);
    b.world->step_days(days);
    const TheftCase* k = open_case(*a.conflicts);
    REQUIRE(k != nullptr);
    const std::uint32_t number = k->number;
    const std::uint8_t thief = k->thief;
    const PersonId house = k->house;
    CHECK(a.world->state_hash() == b.world->state_hash());
    // A castro that is not the thief (the core knows; the player does not).
    std::uint8_t other = conflict_value::kNoNeighbour;
    for (std::uint8_t n = 0; n < neighbour_code::kCount && other == conflict_value::kNoNeighbour; ++n) {
        if (n != thief && a.neighbours->neighbours().neighbours[n].kind != neighbour_code::kGroup &&
            a.neighbours->exists(*a.world, n, a.world->date().year)) {
            other = n;
        }
    }
    REQUIRE(other != conflict_value::kNoNeighbour);
    // Accusing the wrong one is an offence of ours: «injurias» against us, scale B.
    const std::size_t before = a.conflicts->conflicts().size();
    const std::int32_t fame_before = a.neighbours->state(other).fame;
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kAccuse, house, other, number)) != kNoOrder);
    a.world->step_days(1);
    bool accused = false;
    for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
        if (e.kind == event_kind::kAccusation && e.object == other) {
            accused = true;
            CHECK(theft_code::act_of(e.value) == theft_code::kFalse);
        }
    }
    CHECK(accused);
    bool offence = false;
    for (std::size_t i = before; i < a.conflicts->conflicts().size(); ++i) {
        const Conflict& c = a.conflicts->conflicts()[i];
        if (c.cause == conflict_code::kCauseInsults && c.neighbour == other && !c.ours_complain) offence = true;
    }
    CHECK(offence);
    // P1429: its own cost in fame before the one accused (acusar_falso_fama).
    // The order goes before the systems of the day: the neighbours take it
    // that same day with what the conflicts left yesterday (at most +1 of the
    // monthly return besides).
    CHECK(a.neighbours->state(other).fame <= std::max(0, fame_before - a.conflicts->data().params.false_fame + 1));
    // Twice the same one: not possible.
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kAccuse, house, other, number)) != kNoOrder);
    a.world->step_days(1);
    bool twice = false;
    for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
        twice = twice || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotPossible);
    }
    CHECK(twice);
    // Save and load with the case open: identical after.
    {
        const std::vector<std::byte> save = a.world->save();
        WorldConfig config;
        config.seed = 999;
        config.start_year = from_bce(250);
        World loaded(config);
        const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
        REQUIRE_MESSAGE(systems, systems.error);
        REQUIRE(loaded.load(save));
        CHECK(loaded.state_hash() == a.world->state_hash());
        REQUIRE(systems.conflicts->theft_cases().size() == a.conflicts->theft_cases().size());
        CHECK(systems.conflicts->theft_cases()[number - 1] == a.conflicts->theft_cases()[number - 1]);
        a.world->step_days(200);
        loaded.step_days(200);
        CHECK(loaded.state_hash() == a.world->state_hash());
    }
    // The beast seen (the test hook): known with proof; the claim goes on with «prueba».
    const TheftCase& after = a.conflicts->theft_cases()[number - 1];
    if (after.phase != theft_code::kClosed) {
        REQUIRE(a.conflicts->clue_for_test(*a.world, number, theft_code::kClueHerd, thief));
        const TheftCase& proven = a.conflicts->theft_cases()[number - 1];
        CHECK(proven.state == theft_code::kKnown);
        CHECK(proven.proof);
    }
}

TEST_CASE("0085 P1416-P1417: asking to see the herd and letting it be by order; 826 and 827 of stage 5 still wait") {
    FoundingSetup s = defended(2);
    // 826 and 827 without the investigation's parameter: no system yet.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kAskNeighbour, 1, 0)) != kNoOrder);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kLetBe, 1, 0)) != kNoOrder);
    s.world->step_days(1);
    std::int32_t waiting = 0;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        waiting += e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNoSystemYet ? 1 : 0;
    }
    CHECK(waiting == 2);
    const TheftCase* k = nullptr;
    for (int d = 0; d < 10 * 365 && k == nullptr; ++d) {
        s.world->step_days(1);
        for (const TheftCase& c : s.conflicts->theft_cases()) {
            if (c.phase == theft_code::kOpen && c.state != theft_code::kKnown) k = &c;
        }
    }
    REQUIRE(k != nullptr);
    const std::uint32_t number = k->number;
    const PersonId house = k->house;
    const std::uint8_t thief = k->thief;
    if (s.neighbours->neighbours().neighbours[thief].kind != neighbour_code::kGroup) {
        REQUIRE(s.world->submit_order(order(*s.world, order_kind::kAskNeighbour, house, theft_code::kAskShowHerd, thief, number)) !=
                kNoOrder);
        s.world->step_days(1);
        bool shown = false;
        for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
            if (e.kind != event_kind::kShowHerd) continue;
            shown = true;
            const std::uint8_t what = theft_code::act_of(e.value);
            CHECK((what == theft_code::kRefused || what == theft_code::kFound));  // the thief is never «clean»
            if (what == theft_code::kFound) CHECK(s.conflicts->theft_cases()[number - 1].proof);
        }
        CHECK(shown);
    }
    const TheftCase& now = s.conflicts->theft_cases()[number - 1];
    if (now.phase == theft_code::kOpen && now.state != theft_code::kKnown) {
        const std::uint32_t claim = now.conflict;
        REQUIRE(s.world->submit_order(order(*s.world, order_kind::kLetBe, house, theft_code::kLetBeCase, number)) != kNoOrder);
        s.world->step_days(1);
        CHECK(s.conflicts->theft_cases()[number - 1].phase == theft_code::kLetBe);
        if (claim != 0) {
            CHECK_FALSE(s.conflicts->get(claim)->open());
            CHECK(s.conflicts->get(claim)->outcome == conflict_code::kFadeAway);
        }
    }
}

TEST_CASE("0085 P1417: in Una vida the orders of the investigation are not the player's") {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.mode = play_mode::kLife;
    FoundingSetup s = create_founding(5, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(s, s.error);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kAccuse, 1, neighbour_code::kMeira, 0)) != kNoOrder);
    s.world->step_days(1);
    bool vetoed = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        vetoed = vetoed || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotInMode);
    }
    CHECK(vetoed);
}

TEST_CASE("0085 P1411: the enclosure at night: a theft heard is cut there; what stays is home; save and load that night") {
    std::int64_t pens = 0;
    bool saved = false;
    for (std::uint64_t seed = 1; seed <= 10 && (pens < 3 || !saved); ++seed) {
        FoundingSetup s = defended(seed);
        // Atentos all the time: a lookout most nights, more thefts heard.
        REQUIRE(s.neighbours->set_test_stance(*s.world, war_code::kAlert));
        for (int d = 0; d < 6 * 365; ++d) {
            s.world->step_days(1);
            const std::int64_t today = s.world->days_elapsed();
            // A copy: the days stepped below may move the log.
            const auto log = s.world->events().between(today, today);
            const std::vector<Event> night(log.begin(), log.end());
            for (const Event& e : night) {
                if (e.kind != event_kind::kPenTheft) continue;
                ++pens;
                // The theft heard of that night, of that house and neighbour.
                const Event* theft = nullptr;
                for (const Event& f : s.world->events().between(today, today)) {
                    if (f.kind == event_kind::kCattleTheft && f.subject == e.subject && f.object == e.object) theft = &f;
                }
                REQUIRE(theft != nullptr);
                const TheftValue tv = TheftValue::unpack(theft->value);
                CHECK(tv.heard);
                const std::uint8_t o = chase_code::pen_outcome_of(e.value);
                const std::int32_t carried = chase_code::pen_carried_of(e.value, food_code::kCattle) +
                                             chase_code::pen_carried_of(e.value, food_code::kSheep) +
                                             chase_code::pen_carried_of(e.value, food_code::kGoat);
                if (o == chase_code::kPenFled) CHECK(carried == 0);
                if (o == chase_code::kPenPart) {
                    CHECK(chase_code::pen_carried_of(e.value, food_code::kCattle) == tv.cattle / 2);
                    CHECK(chase_code::pen_carried_of(e.value, food_code::kSheep) == tv.sheep / 2);
                    CHECK(carried > 0);
                }
                // The chase takes what left the enclosure (nothing: no stop, no party).
                for (const Chase& c : s.conflicts->chases()) {
                    if (c.theft_day != today || c.house != e.subject || c.neighbour != e.object) continue;
                    const std::int32_t left = c.heads[food_code::kCattle] + c.heads[food_code::kSheep] + c.heads[food_code::kGoat];
                    if (o != chase_code::kPenFight) CHECK(left == carried);
                    if (left == 0) {
                        CHECK(c.mode == chase_code::kLeave);
                        CHECK_FALSE(c.can);
                    }
                }
                if (!saved) {
                    // Saved the night of the enclosure: identical after.
                    const std::vector<std::byte> save = s.world->save();
                    WorldConfig config;
                    config.seed = 999;
                    config.start_year = from_bce(250);
                    World loaded(config);
                    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
                    REQUIRE_MESSAGE(systems, systems.error);
                    REQUIRE(loaded.load(save));
                    CHECK(loaded.state_hash() == s.world->state_hash());
                    s.world->step_days(30);
                    loaded.step_days(30);
                    CHECK(loaded.state_hash() == s.world->state_hash());
                    saved = true;
                    d += 30;
                }
            }
        }
        // Every claim of a theft cut at the enclosure counts what stayed as back.
        for (const Conflict& k : s.conflicts->conflicts()) {
            if (k.cause != conflict_code::kCauseTheft || k.origin < 0) continue;
            for (std::int32_t n : k.returned) CHECK(n >= 0);
            for (std::size_t sp = 0; sp < k.returned.size(); ++sp) CHECK(k.chased[sp] <= k.stolen()[sp]);
        }
    }
    MESSAGE("thefts cut at the enclosure: " << pens);
    CHECK(pens > 0);
    CHECK(saved);
}

TEST_CASE("ADR 0063 §21.5 (P1443, P1446): asking comes back with something; a denial claims the insult, closed by the proof") {
    // A case not known whose thief is a castro (the accusable ones).
    const auto castro_case = [](const FoundingSetup& s) -> const TheftCase* {
        for (const TheftCase& k : s.conflicts->theft_cases()) {
            if (k.phase == theft_code::kOpen && k.state != theft_code::kKnown && k.day + 2 <= s.world->days_elapsed() &&
                s.neighbours->neighbours().neighbours[k.thief].kind != neighbour_code::kGroup) {
                return &k;
            }
        }
        return nullptr;
    };
    bool asked = false;
    bool denied = false;
    for (std::uint64_t seed = 1; seed <= 20 && !(asked && denied); ++seed) {
        FoundingSetup s = defended(seed);
        const TheftCase* k = nullptr;
        for (int d = 0; d < 8 * 365 && k == nullptr; ++d) {
            s.world->step_days(1);
            k = castro_case(s);
        }
        if (k == nullptr) continue;
        const std::uint32_t number = k->number;
        const std::uint8_t thief = k->thief;
        const PersonId house = k->house;
        if (!asked) {
            // P1443: someone of the castro goes to ask in the thief's castro; the answer the same day.
            PersonId who = kNobody;
            for (const PersonId id : s.world->people().living()) {
                const Person& p = s.world->people().all()[id - 1];
                const std::int64_t age = People::age_years(p, s.world->days_elapsed());
                if (p.home == s.founded && age >= 20 && age <= 40) {
                    who = id;
                    break;
                }
            }
            REQUIRE(who != kNobody);
            REQUIRE(s.world->submit_order(order(*s.world, order_kind::kAskAround, who, thief, number)) != kNoOrder);
            // Saved the night before: the order and its case go with the game.
            const std::vector<std::byte> save = s.world->save();
            WorldConfig config;
            config.seed = 7;
            World loaded(config);
            const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
            REQUIRE_MESSAGE(systems, systems.error);
            REQUIRE(loaded.load(save));
            s.world->step_days(1);
            loaded.step_days(1);
            CHECK(loaded.state_hash() == s.world->state_hash());
            std::int32_t backs = 0;
            for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
                if (e.kind != event_kind::kAskBack) continue;
                ++backs;
                CHECK(e.subject == who);
                CHECK(e.object == thief);
                CHECK(theft_code::number_of(e.value) == number);
                if (theft_code::act_of(e.value) == theft_code::kAskSeen) CHECK(s.conflicts->theft_cases()[number - 1].proof);
            }
            CHECK(backs <= 1);
            asked = backs == 1;
            if (s.conflicts->theft_cases()[number - 1].state == theft_code::kKnown) continue;
        }
        if (denied) continue;
        // P1446: accusing the thief: if they deny, the same insult as an accusation in false.
        const std::size_t before = s.conflicts->conflicts().size();
        REQUIRE(s.world->submit_order(order(*s.world, order_kind::kAccuse, house, thief, number)) != kNoOrder);
        s.world->step_days(1);
        bool denial = false;
        for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
            denial = denial || (e.kind == event_kind::kAccusation && theft_code::act_of(e.value) == theft_code::kDenied);
        }
        if (!denial) continue;
        std::uint32_t insult = 0;
        for (std::size_t i = before; i < s.conflicts->conflicts().size(); ++i) {
            const Conflict& c = s.conflicts->conflicts()[i];
            if (c.cause == conflict_code::kCauseInsults && c.neighbour == thief && !c.ours_complain) insult = c.id;
        }
        REQUIRE(insult != 0);
        CHECK(s.conflicts->sworn_insults(*s.world, s.conflicts->theft_cases()[number - 1]).size() == 1);
        if (s.conflicts->get(insult)->open() && s.conflicts->theft_cases()[number - 1].phase != theft_code::kClosed) {
            REQUIRE(s.conflicts->clue_for_test(*s.world, number, theft_code::kClueHerd, thief));
            CHECK_FALSE(s.conflicts->get(insult)->open());
            CHECK(s.conflicts->get(insult)->outcome == conflict_code::kFadeAway);
            denied = true;
        }
    }
    CHECK(asked);
    CHECK(denied);
}
