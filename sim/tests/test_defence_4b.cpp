// Stage 4b of C1 (ADR 0063 §16.2): the lasting sequels of the wounds, the plan
// by roles with the order 801 and asking to go with a party without a player.
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "temp_dir.hpp"
#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/scenario.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup defended(std::uint64_t seed, std::uint8_t mode = play_mode::kCommon, bool prestige = false) {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.prestige = prestige;
    options.mode = mode;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.conflicts->defence_on());
    return setup;
}

OrderRequest order(const World& world, std::uint32_t kind, std::uint32_t target, std::int64_t p0) {
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = kind;
    o.target = target;
    o.params[0] = p0;
    return o;
}

// The reason of today's rejection of an order of `kind` (order_reason::kNone if applied, 0xFFFF if none).
std::uint32_t today_answer(const World& world, OrderId id) {
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.subject != id) continue;
        if (e.kind == event_kind::kOrderApplied) return order_reason::kNone;
        if (e.kind == event_kind::kOrderRejected) return event_kind::order_reason_of(e.value);
    }
    return 0xFFFF;
}

PersonId find(const World& world, SettlementId castro, bool male, std::int64_t lo, std::int64_t hi) {
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        const std::int64_t age = People::age_years(p, world.days_elapsed());
        if (p.home == castro && (p.sex == Sex::Male) == male && age >= lo && age <= hi) return id;
    }
    return kNobody;
}

void save_load_continue(FoundingSetup& a, int years) {
    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.needs->sequels().size() == a.needs->sequels().size());
    CHECK(systems.conflicts->roles_given().size() == a.conflicts->roles_given().size());
    for (int k = 0; k < years; ++k) {
        a.world->step_days(365);
        loaded.step_days(365);
        REQUIRE(loaded.state_hash() == a.world->state_hash());
    }
}

}  // namespace

TEST_CASE("Defence 4b: a wound heals with its sequel for ever; the same with the same seed (P666, P773)") {
    std::size_t healed = 0;
    std::size_t lasting = 0;
    std::size_t scars = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        FoundingSetup a = defended(seed);
        FoundingSetup b = defended(seed);
        for (int y = 0; y < 8; ++y) {
            a.world->step_days(365);
            b.world->step_days(365);
        }
        REQUIRE(a.world->state_hash() == b.world->state_hash());
        for (const Event& e : a.world->events().events()) {
            if (e.kind != event_kind::kWound || e.subject == 0) continue;
            const std::uint8_t phase = chase_code::wound_phase_of(e.value);
            if (phase != chase_code::kPhaseCured && phase != chase_code::kPhaseSequel) continue;
            ++healed;
            const std::uint8_t mask = chase_code::wound_sequels_of(e.value);
            const std::uint8_t type = chase_code::wound_type_of(e.value);
            // A blow leaves nothing; a cut or a stab always its scar (P773).
            if (type == war_code::kBlow) CHECK(mask == 0);
            if (type != war_code::kBlow) CHECK((mask & (1U << war_code::kScar)) != 0);
            // A cut: limp or hand; a stab: limp or chest.
            if (type == war_code::kCut) CHECK((mask & (1U << war_code::kWeakChest)) == 0);
            if (type == war_code::kStab) CHECK((mask & (1U << war_code::kClumsyHand)) == 0);
            CHECK((phase == chase_code::kPhaseSequel) == ((mask & ~(1U << war_code::kScar)) != 0));
            lasting += phase == chase_code::kPhaseSequel ? 1U : 0U;
            scars += (mask & (1U << war_code::kScar)) != 0 ? 1U : 0U;
            // For ever: the mask of the person holds it.
            CHECK((a.needs->sequels_of(e.subject) & mask) == mask);
        }
    }
    CHECK(healed > 0);
    CHECK(scars > 0);
    MESSAGE("healed " << healed << ", with a lasting sequel " << lasting << ", scars " << scars);
}

TEST_CASE("Defence 4b: the vigías by default are of the ages of guerra.json (P1316, calidad 0082 d A1)") {
    FoundingSetup s = defended(5);
    const WarData& war = *s.conflicts->war();
    const std::int32_t young = war.roles[war_code::kRoleLookout].age_min;
    CHECK(young == 14);  // P1316: at night and with danger, from 14
    CHECK_FALSE(s.conflicts->lookout_age(12));
    CHECK_FALSE(s.conflicts->lookout_age(young - 1));
    CHECK(s.conflicts->lookout_age(young));
    CHECK(s.conflicts->lookout_age(war.params.ask_young_max));
    CHECK_FALSE(s.conflicts->lookout_age(war.params.ask_young_max + 1));
    CHECK_FALSE(s.conflicts->lookout_age(war.params.watch_old_age - 1));
    CHECK(s.conflicts->lookout_age(war.params.watch_old_age));
    // Nobody under that age is a vigía of the plan, and the night watch of the
    // agenda («Atentos») never picks them, for a season of days. In seed 42
    // Camala (13) and Andergus (12) were the vigías of Uxía's QA.
    s = defended(42);
    REQUIRE(find(*s.world, s.conflicts->settlement(), false, 12, young - 1) != kNobody);
    REQUIRE(s.world->submit_order(order(*s.world, order_kind::kStance, 0, war_code::kAlert)) != kNoOrder);
    std::size_t nights = 0;
    for (std::int32_t d = 0; d < 90; ++d) {
        const auto plan = s.conflicts->plan(*s.world);  // a local: a temporary's member dies before the loop (ASan)
        for (const PersonId id : plan[war_code::kRoleLookout]) {
            CHECK(People::age_years(s.world->people().all()[id - 1], s.world->days_elapsed()) >= young);
        }
        s.world->step_days(1);
        if (const PersonId w = s.agenda->watcher(); w != kNobody) {
            ++nights;
            CHECK(People::age_years(s.world->people().all()[w - 1], s.world->days_elapsed()) >= young);
        }
    }
    CHECK(nights > 60);
}

TEST_CASE("Defence 4b: what a sequel changes: the party, the work of its tasks, the walk (guerra.md §7.1.1)") {
    FoundingSetup s = defended(5);
    const SettlementId castro = s.conflicts->settlement();
    const PersonId man = find(*s.world, castro, true, 16, 45);
    const PersonId woman = find(*s.world, castro, false, 16, 60);
    REQUIRE(man != kNobody);
    REQUIRE(woman != kNobody);
    const AgendaData& ad = s.agenda->data();
    const auto code = [&](const char* id) {
        const Activity* a = ad.find_activity(id);
        REQUIRE(a != nullptr);
        return static_cast<std::uint8_t>(a - ad.activities.data());
    };
    CHECK(s.needs->goes_out(man));
    CHECK(s.conflicts->default_role(*s.world, man, war_code::kRoleParty));
    s.needs->add_sequel_for_test(man, war_code::kLame);
    CHECK_FALSE(s.needs->goes_out(man));
    CHECK_FALSE(s.conflicts->default_role(*s.world, man, war_code::kRoleParty));
    CHECK(s.needs->sequel_walk(man) == Fixed::lit(1.25));
    CHECK(s.needs->sequel_work(man, code("acarrear")) == Fixed::lit(0.85));
    CHECK(s.needs->sequel_work(man, code("hilar_tejer")) == Fixed::one());
    s.needs->add_sequel_for_test(woman, war_code::kClumsyHand);
    CHECK(s.needs->goes_out(woman));
    CHECK(s.needs->sequel_work(woman, code("hilar_tejer")) == Fixed::lit(0.8));
    CHECK(s.needs->sequel_quality(woman, code("segar_trillar")) == 1);
    CHECK(s.needs->sequel_agenda(woman, code("hilar_tejer")) < Fixed::one());
    CHECK(s.needs->sequel_walk(woman) == Fixed::one());
    // A scar changes nothing.
    const PersonId other = find(*s.world, castro, true, 46, 90);
    if (other != kNobody) {
        s.needs->add_sequel_for_test(other, war_code::kScar);
        CHECK(s.needs->sequel_work(other, code("acarrear")) == Fixed::one());
        CHECK(s.needs->goes_out(other));
    }
    // The limp never goes with a party for a year of thefts.
    for (int d = 0; d < 3 * 365; ++d) {
        s.world->step_days(1);
        for (const Chase& c : s.conflicts->chases()) {
            for (const PersonId q : c.members) CHECK(q != man);
        }
    }
    // Saved after the people and loaded; the world goes on the same.
    save_load_continue(s, 2);
    CHECK((s.needs->sequels_of(man) & (1U << war_code::kLame)) != 0);
}

TEST_CASE("Defence 4b: order 801 gives a role; a woman in los que salen only by asking; Una vida vetoes it (P774)") {
    FoundingSetup s = defended(7, play_mode::kCommon, true);
    const SettlementId castro = s.conflicts->settlement();
    const PersonId man = find(*s.world, castro, true, 16, 45);
    const PersonId woman = find(*s.world, castro, false, 16, 45);
    REQUIRE(man != kNobody);
    REQUIRE(woman != kNobody);
    // Without the rank «Te siguen» the house answers; with it, no errand.
    REQUIRE(s.prestige->set_test_rank(castro, prestige_code::kFollowed, 60));
    const OrderId to_watch = s.world->submit_order(order(*s.world, order_kind::kRole, man, war_code::kRoleLookout));
    const OrderId woman_out = s.world->submit_order(order(*s.world, order_kind::kRole, woman, war_code::kRoleParty));
    const OrderId bad = s.world->submit_order(order(*s.world, order_kind::kRole, man, 9));
    REQUIRE(to_watch != kNoOrder);
    s.world->step_days(1);
    CHECK(today_answer(*s.world, to_watch) == order_reason::kNone);
    CHECK(today_answer(*s.world, woman_out) == order_reason::kNotPossible);
    CHECK(today_answer(*s.world, bad) == order_reason::kInvalidParams);
    CHECK(s.conflicts->role_given(man) == war_code::kRoleLookout);
    // The plan shows each person once, the given role first.
    const auto plan = s.conflicts->plan(*s.world);
    std::size_t seen = 0;
    for (const auto& list : plan) {
        for (const PersonId q : list) seen += q == man ? 1U : 0U;
    }
    CHECK(seen == 1);
    CHECK(std::find(plan[war_code::kRoleLookout].begin(), plan[war_code::kRoleLookout].end(), man) !=
          plan[war_code::kRoleLookout].end());
    // Same seed, same world; save, load and continue with the sixth part.
    FoundingSetup b = defended(7, play_mode::kCommon, true);
    REQUIRE(b.prestige->set_test_rank(b.conflicts->settlement(), prestige_code::kFollowed, 60));
    (void)b.world->submit_order(order(*b.world, order_kind::kRole, man, war_code::kRoleLookout));
    (void)b.world->submit_order(order(*b.world, order_kind::kRole, woman, war_code::kRoleParty));
    (void)b.world->submit_order(order(*b.world, order_kind::kRole, man, 9));
    b.world->step_days(1);
    CHECK(b.world->state_hash() == s.world->state_hash());
    save_load_continue(s, 2);
    // Back to the default: the role goes.
    const OrderId back = s.world->submit_order(order(*s.world, order_kind::kRole, man, war_code::kRoles));
    s.world->step_days(1);
    if (!s.world->people().all()[man - 1].is_dead() && s.world->people().all()[man - 1].home == castro) {
        CHECK(today_answer(*s.world, back) == order_reason::kNone);
        CHECK(s.conflicts->role_given(man) == war_code::kRoles);
    }

    FoundingSetup life = defended(3, play_mode::kLife);
    const PersonId someone = find(*life.world, life.conflicts->settlement(), true, 16, 45);
    const OrderId vetoed = life.world->submit_order(order(*life.world, order_kind::kRole, someone, war_code::kRoleLookout));
    REQUIRE(vetoed != kNoOrder);
    life.world->step_days(1);
    CHECK(today_answer(*life.world, vetoed) == order_reason::kNotInMode);
}

TEST_CASE("Defence 4b: a role given changes who goes and who watches; without orders nothing changes") {
    FoundingSetup s = defended(11, play_mode::kCommon, true);
    const SettlementId castro = s.conflicts->settlement();
    REQUIRE(s.prestige->set_test_rank(castro, prestige_code::kFollowed, 60));
    // Everybody of 16-45 who could watch is given vigías: then, with «Atentos», the watch is one of them.
    std::vector<PersonId> watchers;
    for (const PersonId id : s.world->people().living()) {
        const Person& p = s.world->people().all()[id - 1];
        const std::int64_t age = People::age_years(p, s.world->days_elapsed());
        if (p.home == castro && p.sex == Sex::Female && age >= 20 && age <= 40 && watchers.size() < 3) {
            watchers.push_back(id);
            (void)s.world->submit_order(order(*s.world, order_kind::kRole, id, war_code::kRoleLookout));
        }
    }
    REQUIRE_FALSE(watchers.empty());
    (void)s.world->submit_order(order(*s.world, order_kind::kStance, 0, war_code::kAlert));
    s.world->step_days(1);
    std::size_t nights = 0;
    std::size_t theirs = 0;
    for (int d = 0; d < 60; ++d) {
        s.world->step_days(1);
        const PersonId w = s.agenda->watcher();
        if (w == kNobody) continue;
        ++nights;
        theirs += std::find(watchers.begin(), watchers.end(), w) != watchers.end() ? 1U : 0U;
    }
    CHECK(nights > 0);
    CHECK(theirs > 0);
}

TEST_CASE("Defence 4b: asking to go without a player (W12): only who can, and who is told yes goes") {
    // The mechanism is checked on a copy of data/ where anyone who may ask asks
    // at every party (pedir_sin_jugador 1; the hunting threshold is 0 since
    // P1041, set here as well).
    const std::filesystem::path dir = galsim::test::unique_temp_dir("galsim_defence_4b_w12");  // unique: two test runs at once
    std::filesystem::create_directories(dir);
    for (const auto& entry : std::filesystem::directory_iterator(kDataDir)) {
        if (entry.path().extension() == ".json") std::filesystem::copy_file(entry.path(), dir / entry.path().filename());
    }
    {
        std::ifstream in(dir / "guerra.json");
        std::stringstream text;
        text << in.rdbuf();
        std::string war = text.str();
        const auto set = [&war](const std::string& id, const std::string& value) {
            const std::size_t at = war.find("\"id\": \"" + id + "\"");
            REQUIRE(at != std::string::npos);
            const std::size_t v = war.find("\"valor\": ", at);
            REQUIRE(v != std::string::npos);
            const std::size_t end = war.find_first_of(",\n", v);
            war.replace(v, end - v, "\"valor\": " + value);
        };
        set("pedir_sin_jugador", "1");
        set("pedir_sin_jugador_caza", "0");
        std::ofstream out(dir / "guerra.json", std::ios::trunc);
        out << war;
    }
    std::size_t asks = 0;
    std::size_t yes = 0;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        FoundingOptions options;
        options.neighbours = true;
        options.conflicts = true;
        FoundingSetup s = create_founding(seed, from_bce(300), dir.string(), options);
        REQUIRE_MESSAGE(s, s.error);
        const SettlementId castro = s.conflicts->settlement();
        const WarParams& w = s.neighbours->war().params;
        for (int d = 0; d < 8 * 365; ++d) {
            s.world->step_days(1);
            for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
                if (e.kind != event_kind::kAskToGo) continue;
                ++asks;
                const Person& p = s.world->people().all()[e.subject - 1];
                const std::int64_t age = People::age_years(p, e.day);
                CHECK(p.home == castro);
                CHECK(((p.sex == Sex::Female && age >= w.ask_age_min && age <= w.ask_woman_max) ||
                       (age >= w.ask_age_min && age <= w.ask_young_max)));
                CHECK(chase_code::ask_permille_of(e.value) <= 600);
                CHECK_FALSE(s.needs->bedridden(e.subject));
                if (chase_code::ask_answer_of(e.value) != chase_code::kAskYes) continue;
                ++yes;
                // Tomorrow's party takes them.
                bool in = false;
                for (const Chase& c : s.conflicts->chases()) {
                    if (c.leader == e.object) in = in || std::find(c.members.begin(), c.members.end(), e.subject) != c.members.end();
                }
                CHECK(in);
            }
        }
    }
    std::filesystem::remove_all(dir);
    MESSAGE("asks " << asks << ", yes " << yes);
    CHECK(asks > 0);
    CHECK(yes > 0);
    CHECK(yes < asks);
}

TEST_CASE("QA 1 of 4b (Q1): an order 802 given after loading at the theft's stop does what it does straight") {
    // Seed 42: the theft of the night of 13 April. Saved that night and loaded
    // in a world of another seed: the houses of the agenda (derived, not
    // saved) are rebuilt by World::load, so the 802 finds its party.
    FoundingSetup a = defended(42);
    FoundingSetup b = defended(7);
    const Chase* stop = nullptr;
    for (int d = 0; d < 400 && stop == nullptr; ++d) {
        a.world->step_days(1);
        for (const Chase& c : a.conflicts->chases()) {
            if (c.theft_day == a.world->days_elapsed() && c.can) stop = &c;
        }
    }
    REQUIRE(stop != nullptr);
    REQUIRE(b.world->load(a.world->save()));
    CHECK(b.agenda->household_of(stop->house) == a.agenda->household_of(stop->house));
    const OrderId ia = a.world->submit_order(order(*a.world, order_kind::kChase, 0, chase_code::kNow));
    const OrderId ib = b.world->submit_order(order(*b.world, order_kind::kChase, 0, chase_code::kNow));
    a.world->step_days(1);
    b.world->step_days(1);
    CHECK(today_answer(*a.world, ia) == order_reason::kNone);
    CHECK(today_answer(*b.world, ib) == order_reason::kNone);
    a.world->step_days(30);
    b.world->step_days(30);
    CHECK(a.world->state_hash() == b.world->state_hash());
}

TEST_CASE("QA 1 of 4b (P1091-P1093): the given leader leads, quien cura stays, no mother watches at night") {
    FoundingSetup s = defended(42);
    World& w = *s.world;
    ConflictSystem& cs = *s.conflicts;
    // The weakest hunter of 25-45 who can go leads; a man who could go cures.
    PersonId weakest = kNobody;
    PersonId cure = kNobody;
    for (const PersonId id : w.people().living()) {
        const Person& p = w.people().all()[id - 1];
        const std::int64_t age = People::age_years(p, w.days_elapsed());
        if (p.home != s.founded || cs.go_block(w, id) != chase_code::kGoes) continue;
        if (age >= 25 && (weakest == kNobody || s.skills->level(id, skill_code::kHunting) < s.skills->level(weakest, skill_code::kHunting))) {
            weakest = id;
        }
    }
    for (const PersonId id : w.people().living()) {
        if (id != weakest && w.people().all()[id - 1].home == s.founded && cs.go_block(w, id) == chase_code::kGoes) cure = id;
    }
    REQUIRE(weakest != kNobody);
    REQUIRE(cure != kNobody);
    CHECK(cs.role_fits(w, weakest, war_code::kRoleLeader) == order_reason::kNone);
    // The house may say no (a draw per person and day): ask again until both are taken.
    for (int tries = 0; tries < 30 && (cs.role_given(weakest) != war_code::kRoleLeader || cs.role_given(cure) != war_code::kRoleHealer); ++tries) {
        if (cs.role_given(weakest) != war_code::kRoleLeader) (void)w.submit_order(order(w, order_kind::kRole, weakest, war_code::kRoleLeader));
        if (cs.role_given(cure) != war_code::kRoleHealer) (void)w.submit_order(order(w, order_kind::kRole, cure, war_code::kRoleHealer));
        w.step_days(1);
    }
    REQUIRE(cs.role_given(weakest) == war_code::kRoleLeader);
    REQUIRE(cs.role_given(cure) == war_code::kRoleHealer);
    CHECK(cs.plan(w)[war_code::kRoleLeader] == std::vector<PersonId>{weakest});
    CHECK(cs.healer(w) == cure);
    std::size_t parties = 0;
    for (int d = 0; d < 3 * 365; ++d) {
        w.step_days(1);
        if (const PersonId wt = s.agenda->watcher(); wt != kNobody) CHECK_FALSE(s.agenda->near_home_only(wt));  // P1093
        for (const Chase& c : cs.chases()) {
            if (c.theft_day != w.days_elapsed() || !c.can || c.mode == chase_code::kLeave) continue;
            ++parties;
            if (cs.go_block(w, weakest) == chase_code::kGoes) CHECK(c.leader == weakest);
            std::size_t others = 0;
            for (const PersonId id : w.people().living()) others += id != cure && cs.go_block(w, id) == chase_code::kGoes ? 1U : 0U;
            if (others >= 2) CHECK(std::find(c.members.begin(), c.members.end(), cure) == c.members.end());
        }
    }
    CHECK(parties > 0);
}

TEST_CASE("P1100: in Una vida the 802 and the 803 pass only from the person who leads the party") {
    // The same theft played twice from the same seed: once the person you live
    // leads its party (both orders applied), once she does not (kNotInMode).
    const auto to_theft = [](FoundingSetup& s) -> const Chase* {
        for (int d = 0; d < 2 * 365; ++d) {
            s.world->step_days(1);
            for (const Chase& c : s.conflicts->chases()) {
                if (c.theft_day == s.world->days_elapsed() && c.can && c.leader != kNobody) return &c;
            }
        }
        return nullptr;
    };
    for (const bool leads : {true, false}) {
        FoundingSetup s = defended(42, play_mode::kLife);
        const Chase* c = to_theft(s);
        REQUIRE(c != nullptr);
        const PersonId leader = c->leader;
        const PersonId house = c->house;
        PersonId other = kNobody;
        for (const PersonId id : s.world->people().living()) {
            if (other == kNobody && id != leader && s.life->can_lead(*s.world, id)) other = id;
        }
        REQUIRE(other != kNobody);
        (void)s.world->submit_order(order(*s.world, order_kind::kPersonLead, leads ? leader : other, 0));
        const OrderId chase = s.world->submit_order(order(*s.world, order_kind::kChase, house, chase_code::kNow));
        const OrderId meet = s.world->submit_order(order(*s.world, order_kind::kEncounter, house, chase_code::kLetGo));
        REQUIRE(chase != kNoOrder);
        REQUIRE(meet != kNoOrder);
        s.world->step_days(1);
        REQUIRE(s.life->led() == (leads ? leader : other));
        const std::uint32_t expected = leads ? order_reason::kNone : order_reason::kNotInMode;
        CHECK(today_answer(*s.world, chase) == expected);
        CHECK(today_answer(*s.world, meet) == expected);
    }
}

TEST_CASE("P1473: two thefts heard the same night: no party leaves with a leader wounded in the other's enclosure") {
    // The first theft's party picks the leader by default; the second theft
    // goes to the enclosure of that leader's house, where he may be wounded.
    // All the enclosures of a night come before the parties, so no party
    // keeps a leader who can no longer go (PL1c, ADR 0063 §21.17).
    std::int32_t hit = 0;
    for (std::uint64_t seed = 1; seed <= 8 && hit == 0; ++seed) {
        FoundingSetup s = defended(seed);
        World& w = *s.world;
        ConflictSystem& cs = *s.conflicts;
        w.step_days(30);
        for (int night = 0; night < 120 && hit == 0; ++night) {
            const auto plan = cs.plan(w);
            if (plan[war_code::kRoleLeader].empty()) {
                w.step_days(1);
                continue;
            }
            const PersonId leader = plan[war_code::kRoleLeader].front();
            const PersonId own = s.agenda->household_of(leader);
            PersonId other = kNobody;
            for (const HouseFood& h : s.food->houses(w, s.founded)) {
                if (h.house != own && std::find(h.members.begin(), h.members.end(), leader) == h.members.end()) other = h.house;
            }
            if (own == kNobody || other == kNobody) break;
            s.neighbours->force_theft_for_test(other, false);  // not heard: its party always forms
            s.neighbours->add_forced_theft_for_test(own, true);
            w.step_days(1);
            for (const Chase& ch : cs.chases()) {
                if (ch.theft_day != w.days_elapsed() || !ch.can || ch.leader == kNobody) continue;
                CHECK(cs.go_block(w, ch.leader) == chase_code::kGoes);
            }
            bool first_can = false;  // the first theft's party could go
            for (const Chase& ch : cs.chases()) first_can = first_can || (ch.theft_day == w.days_elapsed() && ch.house == other && ch.can);
            if (first_can && cs.go_block(w, leader) == chase_code::kGoWounded) ++hit;
            w.step_days(3);  // the parties come back
        }
    }
    CHECK(hit > 0);  // the case happened at least once
}

TEST_CASE("P1533: two thefts the same night: one person, one party, the house robbed after its own") {
    std::int32_t nights = 0;
    std::int32_t own_led = 0;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        FoundingSetup s = defended(seed);
        World& w = *s.world;
        ConflictSystem& cs = *s.conflicts;
        w.step_days(30);
        for (int night = 0; night < 6; ++night) {
            std::vector<PersonId> robbed;
            for (const HouseFood& h : s.food->houses(w, s.founded)) {
                if (robbed.size() < 2 && h.heads[food_code::kCattle].floor_int() >= 1) robbed.push_back(h.house);
            }
            if (robbed.size() < 2) break;
            s.neighbours->force_theft_for_test(robbed[0], false);  // not heard: their parties always form
            s.neighbours->add_forced_theft_for_test(robbed[1], false);
            w.step_days(1);
            std::vector<const Chase*> tonight;
            for (const Chase& ch : cs.chases()) {
                if (ch.theft_day == w.days_elapsed() && ch.heads[food_code::kCattle] > 0) tonight.push_back(&ch);
            }
            if (tonight.size() == 2) {
                ++nights;
                for (const PersonId id : tonight[0]->members) {
                    CHECK(std::find(tonight[1]->members.begin(), tonight[1]->members.end(), id) == tonight[1]->members.end());
                }
                for (const Chase* ch : tonight) {
                    if (ch->members.empty()) continue;
                    CHECK(std::find(ch->members.begin(), ch->members.end(), ch->leader) != ch->members.end());
                    // The stop shows the same party (preview is the same function).
                    const Chase p = cs.preview(w, *ch, ch->mode, ch->gather);
                    CHECK(p.leader == ch->leader);
                    CHECK(p.members == ch->members);
                    const PersonId house = s.agenda->household_of(ch->house);
                    own_led += s.agenda->household_of(ch->leader) == house ? 1 : 0;
                    // Someone of the house robbed who could go goes after its own theft, never after the other.
                    const Chase* other = ch == tonight[0] ? tonight[1] : tonight[0];
                    for (const PersonId id : other->members) {
                        if (s.agenda->household_of(id) == house && s.agenda->household_of(other->house) != house) {
                            CHECK(std::find(ch->members.begin(), ch->members.end(), id) != ch->members.end());
                        }
                    }
                }
            }
            w.step_days(3);  // the parties come back
        }
    }
    CHECK(nights > 0);
    CHECK(own_led > 0);
}
