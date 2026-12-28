#include <doctest.h>

#include <array>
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
    // 0x46E1AFBDC5B80CE8 until P1629-P1630 (the day of a death: nothing «meanwhile», «cuidar» only with a child in charge).
    // 0x618CF2D3604144D6 until the data of the PC sources (0xC1CDA91CA532D779 on their branch, before P1629-P1630; the meat and milk by species, the hardness of carrying and herding, P1632-P1633; the shelter to the SSW, P1635; the lying-in by the women of the house, P1637).
    // 0x361C8D20CF57A809 until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1).
    // 0x2A5CFDFAFCE8B156 until the danger of 0016 (economia.md §20, P1853-P1856: the hunger by stretches, the conception and the wedding put off, the «terrible» years, the events 181-182).
    CHECK(setup.world->state_hash() == 0x61509F1AFA3DAE29ULL);  // 0x1F1BA01A80D36786 until calidad 0082 e (event 77, P1302)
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

// ---- Colocar (construccion.md §5.8, P1480-P1489).

namespace {

PersonId house_of_work(const FoundingSetup& s, const ConstructionSystem::Work& w) {
    return s.agenda->household_of(w.owner) != kNobody ? s.agenda->household_of(w.owner) : w.owner;
}

std::vector<WorkId> window_huts(const FoundingSetup& s, std::int64_t day) {
    std::vector<WorkId> huts;
    for (const auto& w : s.construction->works()) {
        if (w.settlement == s.founded && s.construction->in_site_window(w, day)) huts.push_back(w.id);
    }
    return huts;
}

OrderId send_site(World& world, WorkId hut, std::size_t site) {
    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = order_kind::kWorkSite;
    r.target = hut;
    r.params[0] = static_cast<std::int64_t>(site + 1);
    return world.submit_order(r);
}

}  // namespace

TEST_CASE("Colocar: the four data of each solar load, and broken ones are rejected (P1488)") {
    const Inputs& in = inputs();
    const ConstructionLoadResult loaded =
        load_construction(kDataDir + "/construccion.json", in.agenda, in.skills, in.farming, in.epochs);
    REQUIRE_MESSAGE(loaded, loaded.error);
    const ConstructionData& data = *loaded.data;
    REQUIRE_FALSE(data.sites.empty());
    for (const BuildSite& s : data.sites) {
        CHECK(s.slope_pct >= Fixed::zero());
        CHECK(s.slope_pct <= Fixed::from_int(15));  // P1274: the solars were placed at 15 % or less
        CHECK(s.shelter >= -2);
        CHECK(s.shelter <= 2);
        CHECK(s.water_min > Fixed::zero());
        CHECK(s.stone_min > Fixed::zero());
    }
    CHECK(data.works[0].level_task < data.works[0].tasks.size());
    CHECK(data.works[0].haul_task < data.works[0].tasks.size());
    CHECK(data.params.site_flat_pct <= data.params.site_steep_pct);
    // A solar without its "sitio", a shelter out of range, a reason against with a shelter in favour,
    // a task of another work and the thresholds the wrong way round are rejected.
    CHECK_FALSE(load_edited("\"sitio\": {\"pendiente_pct\": 9.5, \"abrigo\": 0,", "\"otro\": {\"pendiente_pct\": 9.5, \"abrigo\": 0,"));
    CHECK_FALSE(load_edited("\"sitio\": {\"pendiente_pct\": 9.5, \"abrigo\": 0,", "\"sitio\": {\"pendiente_pct\": 9.5, \"abrigo\": 3,"));
    CHECK_FALSE(load_edited("\"abrigo\": 1, \"abrigo_por\": \"lluvia\"", "\"abrigo\": 1, \"abrigo_por\": \"borde\""));
    CHECK_FALSE(load_edited("\"sitio_acarreo\": \"suelo_hogar\"", "\"sitio_acarreo\": \"abrigo_armar\""));
    // P1603 and P1604: a year of the castro out of range and a task of another work to keep.
    CHECK_FALSE(load_edited("\"desde_anio\": 2,", "\"desde_anio\": 0,"));
    CHECK_FALSE(load_edited("\"sitio_mover_guarda\": [\n        \"cortar_postes\",", "\"sitio_mover_guarda\": [\n        \"abrigo_ramas\","));
    CHECK_FALSE(load_edited("\"id\": \"sitio_malo_nota\",\n      \"tipo\": \"parametro\",\n      \"valor\": -1,",
                            "\"id\": \"sitio_malo_nota\",\n      \"tipo\": \"parametro\",\n      \"valor\": 5,"));
}

TEST_CASE("Colocar: each house has one first marked solar and the hut of the founding stands on it (P1486, P1487)") {
    for (const std::uint64_t seed : {1ULL, 7ULL, 42ULL}) {
        CAPTURE(seed);
        FoundingSetup setup = founding(seed);
        const World& world = *setup.world;
        const ConstructionSystem& c = *setup.construction;
        const std::vector<WorkId> huts = window_huts(setup, world.days_elapsed() + 1);
        REQUIRE_FALSE(huts.empty());
        for (const WorkId id : huts) {
            const ConstructionSystem::Work& w = *c.find(id);
            // Without the other huts of the card (provisional) the first one marked is the house's
            // favourite; with them (as the house chose alone, in order), the hut is on its first marked.
            const std::vector<ConstructionSystem::SiteValue> alone = c.site_values(world, setup.founded, house_of_work(setup, w), w.diameter_dm, false);
            std::size_t firsts = 0;
            std::size_t marked = 0;
            for (const auto& v : alone) {
                firsts += v.rank == 1 ? 1U : 0U;
                marked += v.rank > 0 ? 1U : 0U;
                CHECK((v.rank == 0 || v.free == solar_code::kFree));
                if (v.state == solar_code::kGood) CHECK(v.value >= c.data().params.site_good_value);
                if (v.reason != solar_code::kNoReason) CHECK(v.notes[v.reason] > 0);
            }
            CHECK(firsts == 1);
            CHECK(marked >= 2);
            CHECK(marked <= 3);
            CHECK(c.site_of(w) != solar_code::kNoSite);
        }
        // The first house of the card sits on its favourite.
        const ConstructionSystem::Work& first = *c.find(huts.front());
        for (const auto& v : c.site_values(world, setup.founded, house_of_work(setup, first), first.diameter_dm, true)) {
            if (v.rank == 1) CHECK(v.site == c.site_of(first));
        }
    }
}

TEST_CASE("Colocar: order 404 gives a solar in the window, moves the provisional hut there and says no out of it") {
    FoundingSetup setup = founding(42);
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const std::vector<WorkId> huts = window_huts(setup, world.days_elapsed() + 1);
    REQUIRE(huts.size() >= 3);
    const WorkId a = huts.front();
    const WorkId b = huts[1];
    const std::size_t of_a = c.site_of(*c.find(a));
    const std::size_t of_b = c.site_of(*c.find(b));
    REQUIRE(of_a != solar_code::kNoSite);
    // B takes A's solar: A goes to its next one; a second order for A's old solar to another hut says no.
    const OrderId give = send_site(world, b, of_a);
    const OrderId again = send_site(world, huts.back(), of_a);
    // A solar of no castro, an order with other parameters and a shelter are refused.
    OrderRequest bad;
    bad.day = world.days_elapsed() + 1;
    bad.kind = order_kind::kWorkSite;
    bad.target = a;
    bad.params[0] = 999;
    const OrderId out_of_range = world.submit_order(bad);
    world.step_days(1);
    CHECK(world.orders().find(give)->status == OrderStatus::kApplied);
    CHECK(world.orders().find(again)->status == OrderStatus::kRejected);
    CHECK(world.orders().find(out_of_range)->reason == order_reason::kInvalidParams);
    CHECK(c.site_of(*c.find(b)) == of_a);
    CHECK(c.site_of(*c.find(a)) != of_a);
    CHECK(c.site_of(*c.find(a)) != solar_code::kNoSite);
    (void)of_b;
    // Out of the window (the day after its day), nothing moves.
    const OrderId late = send_site(world, a, of_b);
    world.step_days(1);
    CHECK(world.orders().find(late)->reason == order_reason::kInvalidTarget);
}

TEST_CASE("Colocar: the solar weighs, deterministic and saved: workdays, wood and water (P1484)") {
    FoundingSetup setup = founding(42);
    const ConstructionSystem& c = *setup.construction;
    const ConstructionData& data = c.data();
    // The extra workdays of a solar: levelling over sitio_llano_pct, hauling over the nearest stone.
    std::size_t steep = solar_code::kNoSite;
    std::size_t flat = solar_code::kNoSite;
    const std::vector<WorkId> card = window_huts(setup, setup.world->days_elapsed() + 1);
    REQUIRE_FALSE(card.empty());
    const ConstructionSystem::Work& hut = *c.find(card.front());
    for (const auto& v : c.site_values(*setup.world, setup.founded, house_of_work(setup, hut), hut.diameter_dm, true)) {
        if (v.free != solar_code::kFree) continue;  // a steep solar no shelter took
        if (data.sites[v.site].slope_pct > data.params.site_steep_pct && steep == solar_code::kNoSite) steep = v.site;
        if (data.sites[v.site].slope_pct <= data.params.site_flat_pct && flat == solar_code::kNoSite) flat = v.site;
    }
    REQUIRE(steep != solar_code::kNoSite);
    REQUIRE(flat != solar_code::kNoSite);
    CHECK(c.site_level_days(steep) > Fixed::zero());
    CHECK(c.site_level_days(flat) == Fixed::zero());
    // The hut of the first house on the steep solar (order 404) takes those workdays on its levelling task.
    World& world = *setup.world;
    const std::vector<WorkId> huts = window_huts(setup, world.days_elapsed() + 1);
    REQUIRE_FALSE(huts.empty());
    const ConstructionSystem::Work before = *c.find(huts.front());
    const std::size_t from = c.site_of(before);
    REQUIRE(send_site(world, huts.front(), steep) != kNoOrder);
    FoundingSetup twin = founding(42);
    REQUIRE(send_site(*twin.world, huts.front(), steep) != kNoOrder);
    world.step_days(1);
    const ConstructionSystem::Work& after = *c.find(huts.front());
    REQUIRE(c.site_of(after) == steep);
    const std::uint8_t level = data.works[after.type].level_task;
    const Fixed hours = Fixed::from_int(data.params.hours_per_day);
    CHECK(after.tasks[level].required ==
          before.tasks[level].required + (c.site_level_days(steep) - c.site_level_days(from)) * hours);
    // Determinism, and save, load and continue identically.
    twin.world->step_days(1);
    CHECK(twin.world->state_hash() == world.state_hash());
    world.step_days(200);
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 5;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == world.state_hash());
    world.step_days(200);
    restored.step_days(200);
    twin.world->step_days(400);
    CHECK(restored.state_hash() == world.state_hash());
    CHECK(twin.world->state_hash() == world.state_hash());
    // Wood and water from the solar where a house sleeps (its own hut).
    bool wood = false;
    for (const PersonId id : world.people().living()) {
        const ConstructionSystem::PersonState* s = c.person(id);
        if (s == nullptr || s->sleeps_in == kNoWork) continue;
        const ConstructionSystem::Work& w = *c.find(s->sleeps_in);
        const std::size_t site = c.site_of(w);
        if (data.works[w.type].cls != build_code::kHouse || site == solar_code::kNoSite) continue;
        const PersonId members[] = {id};
        const Fixed expected = Fixed::one() - Fixed::ratio(std::int64_t{data.sites[site].shelter} * data.params.site_wood_pct, 100);
        CHECK(c.winter_wood_factor(members) == expected);
        const Fixed over = data.sites[site].water_min - c.nearest_water(data.sites[site].castro);
        CHECK((c.water_turn_chance(members) > Fixed::zero()) == (over > Fixed::zero()));
        wood = true;
    }
    CHECK(wood);
}

TEST_CASE("Colocar: the year 1 offers the first enclosure, the main reason stands out and a begun hut does not travel (P1603-P1605)") {
    FoundingSetup setup = founding(42);
    World& world = *setup.world;
    ConstructionSystem& c = *setup.construction;
    const ConstructionData& data = c.data();
    const std::vector<WorkId> huts = window_huts(setup, world.days_elapsed() + 1);
    REQUIRE(huts.size() >= 2);
    const ConstructionSystem::Work& first = *c.find(huts.front());
    const PersonId house = house_of_work(setup, first);
    // P1603: the 13 solars of the first enclosure in the year 1; the others say no.
    std::size_t year_one = 0;
    std::size_t later = solar_code::kNoSite;
    for (std::size_t i = 0; i < data.sites.size(); ++i) {
        if (data.sites[i].from_year <= 1) ++year_one;
        else if (later == solar_code::kNoSite) later = i;
    }
    CHECK(year_one == 13);
    REQUIRE(later != solar_code::kNoSite);
    CHECK_FALSE(c.site_open(world, setup.founded, later));
    const std::vector<ConstructionSystem::SiteValue> values = c.site_values(world, setup.founded, house, first.diameter_dm, true);
    CHECK(values.size() == year_one);
    for (const auto& v : values) CHECK(data.sites[v.site].from_year == 1);
    // P1605: the main reason is the note in favour most over the free ones' median, table order on a tie.
    std::array<std::int32_t, solar_code::kCriteria> median2{};
    for (std::size_t k = 0; k < solar_code::kCriteria; ++k) {
        std::vector<std::int32_t> notes;
        for (const auto& v : values) {
            if (v.free == solar_code::kFree) notes.push_back(v.notes[k]);
        }
        REQUIRE_FALSE(notes.empty());
        std::sort(notes.begin(), notes.end());
        median2[k] = notes[(notes.size() - 1) / 2] + notes[notes.size() / 2];
    }
    for (const auto& v : values) {
        if (v.reason == solar_code::kNoReason) {
            for (std::size_t k = 0; k < solar_code::kCriteria; ++k) CHECK(v.notes[k] <= 0);
            continue;
        }
        REQUIRE(v.notes[v.reason] > 0);
        for (std::size_t k = 0; k < solar_code::kCriteria; ++k) {
            if (v.notes[k] <= 0 || k == v.reason) continue;
            const std::int32_t mine = 2 * v.notes[v.reason] - median2[v.reason];
            const std::int32_t other = 2 * v.notes[k] - median2[k];
            CHECK((mine > other || (mine == other && v.reason < k)));
        }
    }
    Order order;
    order.day = world.days_elapsed();
    order.kind = order_kind::kWorkSite;
    order.target = first.id;
    order.params[0] = static_cast<std::int64_t>(later + 1);
    CHECK(c.on_order(world, order).handling == OrderResult::Handling::kRejected);
    // P1604: the hut of the founding is begun; moved to a free solar it starts from zero but for part
    // of the wood and the clay gathered, and back on its solar the same day it is as it was.
    REQUIRE(ConstructionSystem::begun(first));
    const ConstructionSystem::Work before = first;
    const std::uint32_t keep_mask = data.works[before.type].move_keep_mask;
    REQUIRE(keep_mask != 0);
    std::size_t to = solar_code::kNoSite;
    for (const auto& v : c.site_values(world, setup.founded, house, first.diameter_dm, false)) {
        if (v.free == solar_code::kFree && v.site != c.site_of(before) && to == solar_code::kNoSite) to = v.site;
    }
    REQUIRE(to != solar_code::kNoSite);
    order.params[0] = static_cast<std::int64_t>(to + 1);
    REQUIRE(c.on_order(world, order).handling == OrderResult::Handling::kApplied);
    const ConstructionSystem::Work& after = *c.find(first.id);
    CHECK(c.site_of(after) == to);
    CHECK(after.initial == Fixed::zero());
    const Fixed keep = Fixed::ratio(data.params.site_move_keep_pct, 100);
    bool kept_some = false;
    for (std::size_t pos = 0; pos < after.tasks.size(); ++pos) {
        CAPTURE(pos);
        const bool kept = ((keep_mask >> pos) & 1U) != 0;
        CHECK(after.tasks[pos].done == (kept ? before.tasks[pos].done * keep : Fixed::zero()));
        CHECK(after.tasks[pos].hours == (kept ? before.tasks[pos].hours * keep : Fixed::zero()));
        kept_some = kept_some || (kept && after.tasks[pos].done > Fixed::zero());
    }
    CHECK(kept_some);  // the posts were cut before the start (P37)
    order.params[0] = static_cast<std::int64_t>(c.site_of(before) + 1);
    REQUIRE(c.on_order(world, order).handling == OrderResult::Handling::kApplied);
    CHECK(c.find(first.id)->tasks == before.tasks);
    CHECK(c.find(first.id)->initial == before.initial);
    // From the year 2, the second enclosure is offered.
    world.step_days(kDaysPerYear);
    CHECK(c.site_open(world, setup.founded, later));
}

TEST_CASE("Colocar: a house raises its rotten hut where it stood, without levelling, and the old one comes down (P1618)") {
    FoundingSetup setup = founding(23);
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const ConstructionData& data = c.data();
    // Until the first old hut taken down (the posts last about ten years).
    const std::size_t start = world.events().events().size();
    std::size_t at = 0;
    for (int month = 0; month < 13 * 12 && at == 0; ++month) {
        world.step_days(30);
        const std::span<const Event> all = world.events().events();
        for (std::size_t i = start; i < all.size() && at == 0; ++i) {
            if (all[i].kind == event_kind::kWorkClosed && all[i].value == event_kind::work_close::kDismantled) at = i;
        }
    }
    REQUIRE(at != 0);
    const Event e = world.events().events()[at];
    const ConstructionSystem::Work& old = *c.find(static_cast<WorkId>(e.subject));
    CHECK(old.status == build_code::kClosed);
    CHECK(old.close_reason == event_kind::work_close::kDismantled);
    CHECK(old.condition == build_code::kTwisted);  // only a twisted hut is raised again
    // The new hut of its house stands on the same solar, without the levelling a steep solar adds.
    const ConstructionSystem::Work* fresh = nullptr;
    for (const ConstructionSystem::Work& w : c.works()) {
        if (w.id != old.id && w.x_dm == old.x_dm && w.y_dm == old.y_dm && data.works[w.type].cls == build_code::kHouse &&
            w.opened <= e.day && w.opened > old.opened) {
            fresh = &w;
        }
    }
    REQUIRE(fresh != nullptr);
    const std::size_t site = c.site_of(*fresh);
    REQUIRE(site != solar_code::kNoSite);
    CHECK(e.day > fresh->opened + data.params.site_choose_days - 1);  // taken down once the window is over
    const BuildWorkDef& def = data.works[fresh->type];
    if (def.level_task < fresh->tasks.size()) {
        // The task as open_work makes it, without the solar's levelling (the hauling goes on another task).
        const BuildTaskDef& task = data.tasks[def.tasks[def.level_task]];
        const Fixed ratio = def.diameter_default_dm > 0 ? Fixed::ratio(fresh->diameter_dm, def.diameter_default_dm) : Fixed::one();
        const Fixed scale = task.scale == build_code::kPerimeter ? ratio : task.scale == build_code::kSurface ? ratio * ratio : Fixed::one();
        const Fixed plain = task.days * scale * Fixed::from_int(data.params.hours_per_day);
        if (def.level_task != def.haul_task) CHECK(fresh->tasks[def.level_task].required == plain);
    }
    // Determinism, and save, load and continue identically.
    FoundingSetup twin = founding(23);
    twin.world->step_days(static_cast<std::int32_t>(world.days_elapsed() - twin.world->days_elapsed()));
    CHECK(twin.world->state_hash() == world.state_hash());
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 5;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    REQUIRE(restored.load(save));
    world.step_days(120);
    restored.step_days(120);
    CHECK(restored.state_hash() == world.state_hash());
}
