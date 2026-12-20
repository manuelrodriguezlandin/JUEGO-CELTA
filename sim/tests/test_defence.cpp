// Stage 4a of C1 (ADR 0063 §16): the stance, the night watch, the party, the
// chase, the clash, the wounds and the violent deaths.
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup defended(std::uint64_t seed, std::uint8_t mode = play_mode::kCommon) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.mode = mode;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts->defence_on());
    return setup;
}

OrderRequest order(const World& world, std::uint32_t kind, std::uint32_t target, std::int64_t p0, std::int64_t p1 = 0) {
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = kind;
    o.target = target;
    o.params[0] = p0;
    o.params[1] = p1;
    return o;
}

std::size_t count_kind(const World& world, std::uint32_t kind) {
    std::size_t n = 0;
    for (const Event& e : world.events().events()) n += e.kind == kind ? 1U : 0U;
    return n;
}

}  // namespace

TEST_CASE("Defence 4a: order 800 puts «Atentos», a watch every night, and the trust cost after its idle days") {
    FoundingSetup s = defended(21);
    const SettlementId castro = s.conflicts->settlement();
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kStance, 0, war_code::kAlert)) != kNoOrder);
    // A wrong stance and another castro are rejected.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kStance, castro + 100, war_code::kAlert)) != kNoOrder);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kStance, 0, 7)) != kNoOrder);
    s.world->step_days(1);
    CHECK(s.neighbours->stance() == war_code::kAlert);
    CHECK(s.neighbours->stance_by_player());
    CHECK(s.conflicts->lookout());
    std::size_t rejected = 0;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        rejected += e.kind == event_kind::kOrderRejected ? 1U : 0U;
    }
    CHECK(rejected == 2);
    // A watcher each night at the croa, never the same two nights running.
    PersonId last = kNobody;
    std::size_t nights = 0;
    for (int d = 0; d < 30; ++d) {
        s.world->step_days(1);
        const PersonId w = s.agenda->watcher();
        if (w == kNobody) continue;
        ++nights;
        const SlotPlan* plan = s.agenda->plan(w, agenda_code::kEvening);
        REQUIRE(plan != nullptr);
        CHECK(s.agenda->data().activities[plan->activity].id == "vigilar_noche");
        CHECK(w != last);
        CHECK_FALSE(s.needs->bedridden(w));
        last = w;
    }
    CHECK(nights >= 25);
    // AT2: no motive for long enough costs trust (unless a theft came).
    const std::int32_t cost = s.neighbours->stance_trust_cost(s.world->days_elapsed() + 120);
    if (s.neighbours->last_motive() < 0) CHECK(cost > 0);
    // Back to calm: no cost, no watch.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kStance, 0, war_code::kCalm)) != kNoOrder);
    s.world->step_days(1);
    CHECK(s.neighbours->stance() == war_code::kCalm);
    CHECK(s.neighbours->stance_trust_cost(s.world->days_elapsed() + 120) == 0);
    CHECK_FALSE(s.conflicts->lookout());
}

TEST_CASE("Defence 4a: a theft is chased, the castro gets «Atentos» on its own, and it ends") {
    FoundingSetup s = defended(5);
    bool chased = false;
    for (int d = 0; d < 8 * 365 && !chased; ++d) {
        s.world->step_days(1);
        chased = count_kind(*s.world, event_kind::kChase) > 0;
    }
    REQUIRE(chased);
    // Every chase traced to its leader; a stance change with a reason.
    bool auto_alert = false;
    for (const Event& e : s.world->events().events()) {
        if (e.kind == event_kind::kStanceChange && ((e.value >> 8) & 0xFF) == stance_reason::kAuto) auto_alert = true;
        if (e.kind != event_kind::kChase) continue;
        // Nobody goes («dejar», or fewer than two): no leader, mode kLeave.
        if (e.subject == kNobody) {
            CHECK(chase_code::chase_mode_of(e.value) == chase_code::kLeave);
            CHECK(chase_code::chase_went_of(e.value) == 0);
        } else {
            CHECK(chase_code::chase_went_of(e.value) >= 2);
        }
    }
    CHECK(auto_alert);
    // The term ends without another motive.
    s.world->step_days(400);
    for (int d = 0; d < 3 * 365 && s.neighbours->stance() != war_code::kCalm; ++d) s.world->step_days(1);
    CHECK((s.neighbours->stance() == war_code::kCalm || s.neighbours->last_motive() >= s.world->days_elapsed() - 60));
}

TEST_CASE("Defence 4a: order 802 «dejar» keeps everybody home; 803 needs a chase") {
    FoundingSetup s = defended(5);
    bool planned = false;
    for (int d = 0; d < 8 * 365 && !planned; ++d) {
        s.world->step_days(1);
        for (const Chase& c : s.conflicts->chases()) {
            if (c.theft_day == s.world->days_elapsed() && c.can && c.mode != chase_code::kLeave) planned = true;
        }
    }
    REQUIRE(planned);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kChase, 0, chase_code::kLeave)) != kNoOrder);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kChase, 0, chase_code::kGather, 1)) != kNoOrder);
    const std::size_t before = count_kind(*s.world, event_kind::kChase);
    s.world->step_days(1);
    const std::int64_t today = s.world->days_elapsed();
    std::size_t applied = 0;
    std::size_t rejected = 0;
    for (const Event& e : s.world->events().between(today, today)) {
        applied += e.kind == event_kind::kOrderApplied ? 1U : 0U;
        rejected += e.kind == event_kind::kOrderRejected ? 1U : 0U;
    }
    CHECK(applied >= 1);
    CHECK(rejected >= 1);  // «juntar» with one is not a party
    REQUIRE(count_kind(*s.world, event_kind::kChase) == before + 1);
    for (const Event& e : s.world->events().between(today, today)) {
        if (e.kind != event_kind::kChase) continue;
        CHECK(e.subject == kNobody);
        CHECK(chase_code::chase_mode_of(e.value) == chase_code::kLeave);
        CHECK(chase_code::chase_ordered_of(e.value));
    }
    for (const Chase& c : s.conflicts->chases()) {
        if (c.theft_day == today - 1) CHECK(c.members.empty());
    }
    // Nothing to chase today: 803 rejected.
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kEncounter, 0, chase_code::kFight)) != kNoOrder);
    bool none = true;
    for (const Chase& c : s.conflicts->chases()) none = none && c.theft_day != s.world->days_elapsed();
    s.world->step_days(1);
    if (none) {
        bool found = false;
        for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
            found = found || e.kind == event_kind::kOrderRejected;
        }
        CHECK(found);
    }
}

TEST_CASE("Defence 4a: wounds keep in bed, heal and are counted; violent deaths open a conflict of weight 4") {
    std::size_t wounds = 0;
    std::size_t cured = 0;
    std::size_t violent = 0;
    std::size_t lives = 0;
    // Six seeds at least, and more until a violent death (rare: about 0.6 per
    // thousand person-years; P1091 changed who leads and so the draws; with E2s,
    // ADR 0079, none of the first six has one, and 13 has).
    for (std::uint64_t seed = 1; seed <= 16 && (seed <= 6 || violent == 0); ++seed) {
        FoundingSetup s = defended(seed);
        bool in_bed_checked = false;
        for (int d = 0; d < 6 * 365; ++d) {
            s.world->step_days(1);
            for (const NeedsSystem::WoundState& w : s.needs->wounds()) {
                CHECK(w.days > 0);
                CHECK(w.bed_days <= w.days);
                if (w.bed_days > 0 && !in_bed_checked) {
                    CHECK(s.needs->bedridden(w.person));
                    in_bed_checked = true;
                }
            }
        }
        for (const Event& e : s.world->events().events()) {
            if (e.kind == event_kind::kWound) {
                ++wounds;
                if (chase_code::wound_phase_of(e.value) == chase_code::kPhaseCured) ++cured;
            }
            if (e.kind == event_kind::kDeath && e.value == death_cause::kViolence) ++violent;
        }
        for (const Conflict& c : s.conflicts->conflicts()) {
            if (!c.life) continue;
            ++lives;
            CHECK(c.weight == conflict_code::kWeights);
        }
    }
    CHECK(wounds > 0);
    CHECK(cured > 0);
    CHECK(violent > 0);
    MESSAGE("wounds " << wounds << ", cured " << cured << ", violent deaths " << violent << ", lives " << lives);
}

TEST_CASE("Defence 4a: same seed, same world; save, load and continue is identical with wounds and chases") {
    FoundingSetup a = defended(9);
    FoundingSetup b = defended(9);
    bool busy = false;
    for (int d = 0; d < 10 * 365 && !busy; ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
        busy = !a.needs->wounds().empty() && !a.conflicts->chases().empty();
    }
    if (!busy) {
        // At least a chase prepared or a wound healing.
        for (int d = 0; d < 10 * 365 && a.needs->wounds().empty() && a.conflicts->chases().empty(); ++d) {
            a.world->step_days(1);
            b.world->step_days(1);
        }
    }
    REQUIRE((!a.needs->wounds().empty() || !a.conflicts->chases().empty()));
    CHECK(a.world->state_hash() == b.world->state_hash());

    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.needs->wounds().size() == a.needs->wounds().size());
    CHECK(systems.conflicts->chases().size() == a.conflicts->chases().size());
    for (int k = 0; k < 4; ++k) {
        a.world->step_days(365);
        loaded.step_days(365);
        REQUIRE(loaded.state_hash() == a.world->state_hash());
    }
    CHECK(systems.conflicts->state_hash() == a.conflicts->state_hash());
    CHECK(systems.needs->state_hash() == a.needs->state_hash());
    CHECK(systems.neighbours->state_hash() == a.neighbours->state_hash());
}

TEST_CASE("Defence 4a: in Una vida the order 800 is the organiser's; 802 and 803 need a theft to chase (P1100)") {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.mode = play_mode::kLife;
    FoundingSetup s = create_founding(3, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(s, s.error);
    for (const std::uint32_t kind : {order_kind::kStance, order_kind::kChase, order_kind::kEncounter}) {
        REQUIRE(s.world->submit_order(order(*s.world, kind, 0, 1)) != kNoOrder);
    }
    s.world->step_days(1);
    std::size_t vetoed = 0;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        if (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotInMode) ++vetoed;
    }
    CHECK(vetoed == 1);  // 800; the 802 and the 803 pass to the conflicts (P1100), and today there is nothing to chase
    std::size_t nothing = 0;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        if (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotPossible) ++nothing;
    }
    CHECK(nothing == 2);
}

TEST_CASE("AT3 (P1190): «Atentos» said during «Atentos sola» is free until its term, then the player's; without it nothing changes") {
    const auto to_alone = [](FoundingSetup& s) {
        for (int d = 0; d < 8 * 365; ++d) {
            s.world->step_days(1);
            if (s.neighbours->stance() == war_code::kAlert && !s.neighbours->stance_by_player() &&
                s.neighbours->alert_until() > s.world->days_elapsed() + 2) {
                return true;
            }
        }
        return false;
    };
    FoundingSetup a = defended(5);
    FoundingSetup b = defended(5);
    REQUIRE(to_alone(a));
    REQUIRE(to_alone(b));
    REQUIRE(a.world->state_hash() == b.world->state_hash());
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kStance, 0, war_code::kAlert)) != kNoOrder);
    a.world->step_days(1);
    b.world->step_days(1);
    CHECK(a.neighbours->keeps_alert());
    CHECK_FALSE(a.neighbours->stance_by_player());
    // Free until the end of its term (lengthened by any motive, as always).
    while (a.neighbours->alert_until() >= a.world->days_elapsed() && !a.neighbours->stance_by_player()) {
        CHECK(a.neighbours->stance_trust_cost(a.world->days_elapsed()) == 0);
        CHECK(a.neighbours->stance() == war_code::kAlert);
        a.world->step_days(1);
    }
    // That day it stays «Atentos», the player's, with the count from then.
    CHECK(a.neighbours->stance() == war_code::kAlert);
    CHECK(a.neighbours->stance_by_player());
    CHECK_FALSE(a.neighbours->keeps_alert());
    CHECK(a.neighbours->stance_day() == a.world->days_elapsed());
    CHECK(a.neighbours->stance_trust_cost(a.world->days_elapsed()) == 0);
    bool kept = false;
    for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
        kept = kept || (e.kind == event_kind::kStanceChange && e.object == war_code::kAlert && (e.value & 0xFF) == war_code::kAlert &&
                        ((e.value >> 8) & 0xFF) == stance_reason::kEnd);
    }
    CHECK(kept);
    // Without that order the same term ends in «Tranquilos» (or goes on with another motive).
    while (b.neighbours->stance() == war_code::kAlert && !b.neighbours->stance_by_player() &&
           b.world->days_elapsed() < a.world->days_elapsed()) {
        b.world->step_days(1);
    }
    CHECK_FALSE(b.neighbours->stance_by_player());
    // Saved during the term with the confirmation, loaded, the same.
    FoundingSetup c = defended(5);
    REQUIRE(to_alone(c));
    REQUIRE(c.world->submit_order(order(*c.world, order_kind::kStance, 0, war_code::kAlert)) != kNoOrder);
    c.world->step_days(1);
    const std::vector<std::byte> bytes = c.world->save();
    WorldConfig config;
    config.seed = 77;
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE(loaded.load(bytes));
    CHECK(systems.neighbours->keeps_alert());
    for (int d = 0; d < 120; ++d) {
        c.world->step_days(1);
        loaded.step_days(1);
    }
    CHECK(loaded.state_hash() == c.world->state_hash());
}
