#include <doctest.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/farming.hpp"
#include "galsim/kinship.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream out;
    out << in.rdbuf();
    std::string text;
    for (const char c : out.str()) {
        if (c != '\r') text += c;  // Windows checkouts may use CRLF line ends.
    }
    return text;
}

struct Inputs {
    FarmingData farming;
    AgendaData agenda;
    SkillsData skills;
    EpochTable epochs;
};

const Inputs& inputs() {
    static const Inputs loaded = [] {
        FarmingLoadResult farming = load_farming(kDataDir);
        REQUIRE_MESSAGE(farming, farming.error);
        AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
        REQUIRE_MESSAGE(agenda, agenda.error);
        SkillsLoadResult skills = load_skills(kDataDir + "/habilidades.json", *agenda.data);
        REQUIRE_MESSAGE(skills, skills.error);
        EpochLoadResult epochs = load_epochs(kDataDir + "/epocas.json");
        REQUIRE_MESSAGE(epochs, epochs.error);
        return Inputs{*farming.data, *agenda.data, *skills.data, *epochs.table};
    }();
    return loaded;
}

ConstructionLoadResult load_edited(const std::string& from, const std::string& to) {
    std::string text = read_text(kDataDir + "/construccion.json");
    const std::size_t at = text.find(from);
    REQUIRE_MESSAGE(at != std::string::npos, from);
    text.replace(at, from.size(), to);
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    const Inputs& in = inputs();
    return construction_from_json(*parsed.value, in.agenda, in.skills, in.farming, in.epochs);
}

FoundingSetup founding(std::uint64_t seed) {
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.construction != nullptr);
    return setup;
}

std::size_t count_events(const World& world, std::uint32_t kind) {
    std::size_t n = 0;
    for (const Event& e : world.events().events()) n += e.kind == kind ? 1U : 0U;
    return n;
}

}  // namespace

TEST_CASE("The construction loads from data/construccion.json and rejects broken data") {
    const Inputs& in = inputs();
    const ConstructionLoadResult loaded =
        load_construction(kDataDir + "/construccion.json", in.agenda, in.skills, in.farming, in.epochs);
    REQUIRE_MESSAGE(loaded, loaded.error);
    const ConstructionData& data = *loaded.data;
    REQUIRE(data.works.size() == 3);
    CHECK(data.works[0].id == "cabana_perecedera");
    CHECK(data.works[0].cls == build_code::kHouse);
    CHECK(data.works[0].tasks.size() == 13);
    CHECK(data.works[1].cls == build_code::kShelter);
    CHECK(data.works[2].cls == build_code::kRepair);
    CHECK(data.tasks.size() == 16);
    // The roof needs the frame and the thatch; habitable, the walls too.
    CHECK(data.works[0].roof_mask != 0);
    CHECK((data.works[0].roof_mask & ~data.works[0].habitable_mask) == 0);
    CHECK(data.works[0].habitable_closure != 0);
    // Months: 1-12 in the file, 0 = January in the core. Winter is December to February.
    CHECK(data.winter_mask == ((1U << 11) | (1U << 0) | (1U << 1)));
    CHECK(data.repair_mask != 0);
    CHECK(data.reassignable != 0);
    CHECK((data.field & ~data.reassignable) == 0);
    CHECK(data.first_of_class(build_code::kHouse) == &data.works[0]);
    CHECK(data.first_of_class(build_code::kCommon) == nullptr);

    // Edits that must be rejected (the same rules as tools/validar_datos.py).
    CHECK_FALSE(load_edited("\"meses\": [\n        12,\n        1,\n        2\n      ]", "\"meses\": [\n        12,\n        1,\n        13\n      ]"));
    CHECK_FALSE(load_edited("\"tarea_habilidad\": \"cubierta\"", "\"tarea_habilidad\": \"no_existe\""));
    CHECK_FALSE(load_edited("\"id\": \"horas_jornada\"", "\"id\": \"horas_otra\""));
    CHECK_FALSE(load_edited("\"tipo\": \"obra\",\n      \"codigo\": 2,", "\"tipo\": \"obra\",\n      \"codigo\": 3,"));
    CHECK_FALSE(load_edited("\"requiere\": [\n        \"levantar_armazon\",", "\"requiere\": [\n        \"no_existe\","));
}

TEST_CASE("The founding opens a hut for every house and everybody sleeps somewhere") {
    FoundingSetup setup = founding(20261216);
    const ConstructionSystem& c = *setup.construction;
    REQUIRE(c.enabled_for(setup.founded));
    CHECK_FALSE(c.enabled_for(setup.mother));
    REQUIRE_FALSE(c.works().empty());
    std::size_t huts = 0;
    for (const auto& w : c.works()) {
        CHECK(w.settlement == setup.founded);
        if (c.data().works[w.type].cls != build_code::kHouse) continue;
        ++huts;
        // P37: a part is already done, 30-60 %.
        CHECK(w.initial >= Fixed::ratio(3, 10));
        CHECK(w.initial <= Fixed::ratio(6, 10));
        CHECK(c.progress(w) > 0);
    }
    CHECK(huts > 0);
    for (const PersonId id : setup.world->people().living()) {
        if (setup.world->people().find(id)->home != setup.founded) continue;
        const auto* s = c.person(id);
        REQUIRE(s != nullptr);
        CHECK(s->housing != build_code::kNoHousing);
    }
    CHECK(c.roofless(std::span<const PersonId>{}) == Fixed{});
}

TEST_CASE("The construction is deterministic and nobody under age builds") {
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(7);
    a.world->step_days(200);
    b.world->step_days(200);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.construction->state_hash() == b.construction->state_hash());
    CHECK(a.construction->works().size() == b.construction->works().size());
    CHECK(a.construction->stats().minors == 0);
    CHECK(a.construction->stats().build_slots > 0);
    CHECK(count_events(*a.world, event_kind::kWorkTaskDone) > 0);
    // What a slot does is the place of its task (P311).
    for (const auto& as : a.construction->today()) {
        const auto* t = a.construction->task_of(as.person, as.slot);
        REQUIRE(t != nullptr);
        CHECK(t->work == as.work);
    }
}

TEST_CASE("Save, load and continue: the construction goes on identically") {
    FoundingSetup setup = founding(11);
    World& original = *setup.world;
    original.step_days(300);
    const std::vector<std::byte> save = original.save();

    WorldConfig config;
    config.seed = 999;  // another seed: the load must overwrite everything
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    restored.step_days(30);
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(systems.construction->enabled_for(setup.founded));
    CHECK(systems.construction->works().size() == setup.construction->works().size());
    original.step_days(kDaysPerYear + 40);
    restored.step_days(kDaysPerYear + 40);
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(systems.construction->state_hash() == setup.construction->state_hash());
    REQUIRE(systems.construction->works().size() == setup.construction->works().size());
    for (std::size_t i = 0; i < setup.construction->works().size(); ++i) {
        CHECK(systems.construction->works()[i] == setup.construction->works()[i]);
    }
}

TEST_CASE("Without the construction the founding keeps the hash it had before it (ADR 0043)") {
    FoundingOptions off;
    off.construction = false;
    off.needs = false;  // ADR 0047: the needs add their state, off as before them
    off.zones = false;  // P510: and the zones
    FoundingSetup setup = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE(setup);
    CHECK_FALSE(setup.construction->has_state());
    setup.world->step_days(10 * kDaysPerYear);
    CHECK_FALSE(setup.construction->has_state());
    // 0x5B26BCECD43FA54E until P505 (the small children change the agenda).
    // 0x8ADDEF38970DEB08 until ADR 0067 (the stationary replacement of the herds).
    // 0x06BAEB463B469BA7 until P692-P694 (the herd of the house, ADR 0067 §6).
    // 0x5301D865E33046F3 until P704 (the castro decides, ADR 0067 §6.3).
    // 0x98DA564D590617B8 until P708 (rebuilding up to the level, ADR 0067 §6.6).
    // 0xF0488C9BCC548222 until the QA 1 of the herd (the usual inheritance told, P742; a child's part goes with its house, P747; the castro's day with the 109 and the heads, P741, P744; ADR 0067 §8).
    // 0xA952EA4D831D9F75 until E2a of the economy (the eight classes of the food, new state; ADR 0079).
    // 0x53DC6CB7308EBD07 until E2s of the economy (the seed of each crop, P1089; ADR 0079).
    // 0x143E46C5C2FCDB3D until P1198 (the spelt sown at 110 kg/ha of clean grain; ADR 0079).
    // 0x09818E4A225BD46A until P1194 (the noise of each crop in four parts, the looks at the field; ADR 0079).
    // 0x8FEE4E6F932D0569 until P1197 (grain and beans eaten together; only the classes change; ADR 0079).
    // 0xE4CE3C668DD6D994 until E2c (the seed from its own crop and the milk of the day not rationed, P1196; ADR 0079).
    // 0xBE23F89F0B191B72 until calidad 0082 (moler as strength work, the lying-in days; P1286, P1287).
    // 0x924846E98E43BD9B until calidad 0082c (a woman of another house stays at a birth; Iria's veto).
    // 0x15BF328C09324091 until the mourning of the house (P854-P856: the agenda stops the house of a dead).
    // 0x2F31C0A81AEE99D9 until its second delivery (the whole house at the rite, the kin after a birth; P1548, P1587).
    CHECK(setup.world->state_hash() == 0x46E1AFBDC5B80CE8ULL);  // 0x1F1BA01A80D36786 until calidad 0082 e (event 77, P1302)
}

TEST_CASE("Build orders 400-403 are applied, rejected or declined with a reason") {
    FoundingSetup setup = founding(20261216);
    World& world = *setup.world;
    ConstructionSystem& c = *setup.construction;
    const auto first_hut = std::find_if(c.works().begin(), c.works().end(), [&](const auto& w) {
        return c.data().works[w.type].cls == build_code::kHouse;
    });
    REQUIRE(first_hut != c.works().end());
    const WorkId hut = first_hut->id;
    const PersonId owner = first_hut->owner;
    const std::int64_t day = world.days_elapsed() + 1;
    const auto send = [&](std::uint32_t kind, std::uint32_t target, std::int64_t p0, std::int64_t p1 = 0) {
        OrderRequest r;
        r.day = day;
        r.kind = kind;
        r.target = target;
        r.params[0] = p0;
        r.params[1] = p1;
        return world.submit_order(r);
    };
    const OrderId busy = send(order_kind::kSuggestWork, owner, 1);         // a second hut: declined
    const OrderId bad_code = send(order_kind::kSuggestWork, owner, 9);     // no such work
    const OrderId urgent = send(order_kind::kWorkPriority, hut, build_code::kUrgent);
    const OrderId bad_priority = send(order_kind::kWorkPriority, hut, 7);
    const OrderId no_work = send(order_kind::kWorkPriority, 9999, build_code::kCalm);
    const OrderId stranger = send(order_kind::kWorkForeman, hut, 1);       // the first person is no member
    const OrderId bad_pause = send(order_kind::kWorkPause, hut, 5);
    world.step_days(1);
    const auto status = [&](OrderId id) {
        for (const Order& o : world.orders().all()) {
            if (o.id == id) return std::pair{o.status, o.reason};
        }
        FAIL("order not found");
        return std::pair{OrderStatus::kPending, order_reason::kNone};
    };
    CHECK(status(busy) == std::pair{OrderStatus::kRejected, order_reason::kDeclined});
    CHECK(status(bad_code) == std::pair{OrderStatus::kRejected, order_reason::kInvalidParams});
    CHECK(status(urgent).first == OrderStatus::kApplied);
    CHECK(c.find(hut)->priority == build_code::kUrgent);
    CHECK(status(bad_priority) == std::pair{OrderStatus::kRejected, order_reason::kInvalidParams});
    CHECK(status(no_work) == std::pair{OrderStatus::kRejected, order_reason::kInvalidTarget});
    if (std::find(c.works().begin(), c.works().end(), *first_hut) != c.works().end() && owner != 1) {
        CHECK(status(stranger).first == OrderStatus::kRejected);
    }
    CHECK(status(bad_pause) == std::pair{OrderStatus::kRejected, order_reason::kInvalidParams});
    CHECK(count_events(world, event_kind::kWorkDeclined) >= 1);
}

TEST_CASE("The norm 100 moves field slots to the hut and the food reads the share lost (P315)") {
    // The same founding with the norm forced at 0 % and at 100 % until the roof.
    const auto run = [](std::int64_t pct) {
        FoundingSetup setup = founding(20261216);
        World& world = *setup.world;
        OrderRequest r;
        r.day = world.days_elapsed() + 1;
        r.kind = kTestBuildNorm;
        r.target = setup.founded;
        r.params[0] = pct;
        r.params[1] = 0;
        world.submit_test_order(r);
        world.step_days(200);
        std::int64_t moved = 0;
        for (const PersonId id : world.people().living()) {
            const auto* s = setup.construction->person(id);
            if (s != nullptr) moved += s->field_moved[0] + s->field_moved[1];
        }
        return std::pair{moved, setup.construction->stats().build_slots};
    };
    const auto none = run(0);
    const auto all = run(100);
    INFO("moved 0 % = " << none.first << ", 100 % = " << all.first);
    CHECK(none.first == 0);
    CHECK(all.first > 0);
    CHECK(all.second > none.second);
}

namespace {

// Two founding huts being built whose owners are (or are not) kin within the
// help limit, for P367. Searches the seeds from `seed`.
struct HutPair {
    std::uint64_t seed = 0;
    WorkId taker = kNoWork;  // its owner's house will hold both huts
    WorkId given = kNoWork;  // moved to the taker's owner
};

HutPair find_pair(bool kin, std::uint64_t seed) {
    for (std::uint64_t s = seed; s < seed + 20; ++s) {
        FoundingSetup setup = founding(s);
        const ConstructionSystem& c = *setup.construction;
        const People& people = setup.world->people();
        std::vector<const ConstructionSystem::Work*> huts;
        for (const auto& w : c.works()) {
            if (c.data().works[w.type].cls == build_code::kHouse && w.status == build_code::kBuilding && w.owner != kNobody) {
                huts.push_back(&w);
            }
        }
        for (const auto* a : huts) {
            for (const auto* b : huts) {
                if (a == b) continue;
                const std::optional<Kinship> k = kinship(people, a->owner, b->owner, Ancestry::kMaxDepth);
                const bool related = k && k->up_a + k->up_b <= c.data().params.max_kinship;
                if (related != kin) continue;
                // Without kin, nobody else may be kin of the taker's house either:
                // every other house has its own hut, so only b's house could take it.
                return {s, a->id, b->id};
            }
        }
    }
    return {};
}

std::int64_t done_of(const ConstructionSystem::Work& w) {
    std::int64_t done = 0;
    for (const auto& t : w.tasks) done += t.done.raw();
    return done;
}

}  // namespace

TEST_CASE("Two huts in one house: the less advanced goes to the nearest kin house without a hut (P367)") {
    const HutPair pair = find_pair(true, 20261216);
    REQUIRE(pair.seed != 0);
    FoundingSetup setup = founding(pair.seed);
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const PersonId taker = c.find(pair.taker)->owner;
    const PersonId giver = c.find(pair.given)->owner;
    // The less advanced at the start of the day (on a tie, the later id: the first one stays).
    const std::int32_t pt = c.habitable_progress(*c.find(pair.taker));
    const std::int32_t pg = c.habitable_progress(*c.find(pair.given));
    const WorkId less = pg < pt ? pair.given : pt < pg ? pair.taker : std::max(pair.taker, pair.given);
    const WorkId kept = less == pair.taker ? pair.given : pair.taker;

    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = kTestBuildOwner;
    r.target = pair.given;
    r.params[0] = taker;
    REQUIRE(world.submit_test_order(r) != kNoOrder);
    world.step_days(1);

    // The giver's house had no hut left and is the only kin house without one.
    CHECK(c.find(less)->owner == giver);
    CHECK(c.find(kept)->owner == taker);
    std::size_t handed = 0;
    for (const Event& e : world.events().between(world.days_elapsed() - 1, world.days_elapsed())) {
        if (e.kind != event_kind::kWorkHandedOver) continue;
        ++handed;
        CHECK(e.subject == less);
        CHECK(e.object == giver);
        CHECK(e.value == taker);
    }
    CHECK(handed == 1);
    // Each house goes on with its own: no house holds two huts being built.
    const std::int64_t kept_before = done_of(*c.find(kept));
    const std::int64_t less_before = done_of(*c.find(less));
    world.step_days(20);
    CHECK(done_of(*c.find(kept)) > kept_before);
    CHECK(done_of(*c.find(less)) > less_before);

    // Save, load (into a world of another seed) and continue after the hand-over.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    restored.step_days(10);
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == world.state_hash());
    world.step_days(200);
    restored.step_days(200);
    CHECK(restored.state_hash() == world.state_hash());
}

TEST_CASE("Two huts in one house without a kin house to take one: it waits unworked (P367)") {
    const HutPair pair = find_pair(false, 7);
    REQUIRE(pair.seed != 0);
    FoundingSetup setup = founding(pair.seed);
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const PersonId taker = c.find(pair.taker)->owner;
    const std::int32_t pt = c.habitable_progress(*c.find(pair.taker));
    const std::int32_t pg = c.habitable_progress(*c.find(pair.given));
    const WorkId less = pg < pt ? pair.given : pt < pg ? pair.taker : std::max(pair.taker, pair.given);
    const WorkId kept = less == pair.taker ? pair.given : pair.taker;

    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = kTestBuildOwner;
    r.target = pair.given;
    r.params[0] = taker;
    REQUIRE(world.submit_test_order(r) != kNoOrder);
    world.step_days(1);
    CHECK(count_events(world, event_kind::kWorkHandedOver) == 0);
    CHECK(c.find(less)->owner == taker);
    CHECK(c.find(kept)->owner == taker);
    // While both are being built in the same house, only the kept one advances.
    const std::int64_t parked = done_of(*c.find(less));
    const std::int64_t kept_start = done_of(*c.find(kept));
    int days_parked = 0;
    for (int d = 0; d < 10 && c.find(kept)->status == build_code::kBuilding; ++d) {
        world.step_days(1);
        if (c.find(kept)->status != build_code::kBuilding) break;  // habitable: the other goes on again
        CHECK(done_of(*c.find(less)) == parked);
        CHECK(c.find(less)->owner == taker);
        ++days_parked;
    }
    CHECK(days_parked >= 3);
    CHECK(done_of(*c.find(kept)) > kept_start);
    // The test order is checked like any other.
    OrderRequest bad = r;
    bad.day = world.days_elapsed() + 1;
    bad.target = 9999;
    const OrderId refused = world.submit_test_order(bad);
    world.step_days(1);
    CHECK(world.orders().find(refused)->status == OrderStatus::kRejected);
}
