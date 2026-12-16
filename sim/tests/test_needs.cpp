#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/farming.hpp"
#include "galsim/food.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

const AgendaData& agenda_data() {
    static const AgendaData data = [] {
        const FarmingLoadResult farming = load_farming(kDataDir);
        REQUIRE(farming);
        const AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
        REQUIRE(agenda);
        return *agenda.data;
    }();
    return data;
}

NeedsLoadResult load_text(const std::string& text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return needs_from_json(*parsed.value, agenda_data());
}

void replace_once(std::string& text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    REQUIRE(at != std::string::npos);
    text.replace(at, from.size(), to);
}

std::uint64_t get_le(const std::vector<std::byte>& data, std::size_t at, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v |= static_cast<std::uint64_t>(data[at + i]) << (8 * i);
    return v;
}

void put_le(std::vector<std::byte>& data, std::size_t at, std::uint64_t value, std::size_t width) {
    for (std::size_t i = 0; i < width; ++i) data[at + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
}

constexpr std::size_t kTrackedBytes = 8 + 8 + 8 + 4 + 4 + 4 + 1 + 1 + 4 + 1 + 4;

// Offset of the rest level of `who` in the needs block of a save, or 0.
std::size_t rest_offset(const std::vector<std::byte>& save, PersonId who) {
    const std::string name = "needs";
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    if (found == save.end()) return 0;
    std::size_t at = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    at += 1 + 1 + 8;  // on, block version, fingerprint
    const std::size_t castros = get_le(save, at, 4);
    at += 4 + 4 * castros;
    const std::size_t people = get_le(save, at, 4);
    at += 4;
    for (PersonId id = 1; id <= people; ++id) {
        const auto flags = static_cast<std::uint8_t>(save[at]);
        at += 1;
        if ((flags & needs_code::kTracked) == 0) continue;
        if (id == who) return at;
        at += kTrackedBytes;
    }
    return 0;
}

}  // namespace

TEST_CASE("The needs data loads and the loader explains what is wrong (ADR 0047)") {
    const std::string text = read_text(kDataDir + "/necesidades.json");
    const NeedsLoadResult real = load_text(text);
    REQUIRE_MESSAGE(real, real.error);
    const NeedsData& d = *real.data;
    const AgendaData& agenda = agenda_data();
    REQUIRE(d.hardness.size() == agenda.activities.size());
    CHECK(d.hardness[agenda_code::kRest] == Fixed::zero());
    CHECK(d.hardness[static_cast<std::size_t>(agenda.find_activity("labrar") - agenda.activities.data())] == Fixed::one());
    CHECK(d.sites[needs_code::kFinishedHut].quality == Fixed::one());
    CHECK(d.sites[needs_code::kShelter].quality < d.sites[needs_code::kFinishedHut].quality);
    CHECK_FALSE(d.sites[needs_code::kOpenAir].bed);
    CHECK(d.sites[needs_code::kOldCastro].walk_minutes == 30);
    // A January night: 7.7 - 4.5 - 0.2 = 3.0 °C (contract §6.1, with Iria's -0.2).
    CHECK(d.night_c(0) == Fixed::lit(7.7) - Fixed::lit(4.5) + Fixed::lit(-0.2));

    struct Case {
        std::string from;
        std::string to;
    };
    const std::vector<Case> bad = {
        {R"("esquema": "necesidades")", R"("esquema": "otra")"},
        {R"("id": "coste_hora")", R"("id": "coste_horas")"},
        {R"("id": "labrar")", R"("id": "volar")"},
        {R"("id": "al_raso")", R"("id": "en_la_luna")"},
        {R"("mes": 12)", R"("mes": 13)"},
        {R"("valor": 35)", R"("valor": 80)"},  // umbral_muy above umbral_algo
        {R"("valor": 16)", R"("valor": 25)"},  // confort_c out of its range
    };
    for (const Case& c : bad) {
        std::string broken = text;
        replace_once(broken, c.from, c.to);
        const NeedsLoadResult r = load_text(broken);
        INFO("change: " << c.from << " -> " << c.to);
        CHECK_FALSE(r);
        CHECK_FALSE(r.error.empty());
    }
}

TEST_CASE("Without the needs the founding keeps the golden hash of before them (ADR 0047)") {
    FoundingOptions off;
    off.needs = false;
    FoundingSetup setup = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE_MESSAGE(setup, setup.error);
    CHECK_FALSE(setup.needs->has_state());
    setup.world->step_days(10 * kDaysPerYear);
    CHECK_FALSE(setup.needs->has_state());
    // test_golden.cpp, ADR 0043 (the construction of stage 1).
    CHECK(setup.world->state_hash() == 0x53FEBD2F79C6C133ULL);
}

TEST_CASE("The needs are deterministic and survive save, load and continue (N11)") {
    FoundingSetup a = create_founding(11, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(11, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    REQUIRE(a.needs->has_state());
    // Everyone in Castrolandín starts at nivel_inicial; nobody in Alto do Castro has needs.
    for (const PersonId id : a.world->people().living()) {
        const bool here = a.world->people().all()[id - 1].home == a.founded;
        CHECK((a.needs->person(id) != nullptr) == here);
        if (here) CHECK(a.needs->morning_level(id) == a.needs->data().params.initial_level);
    }
    a.world->step_days(200);
    b.world->step_days(200);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.needs->state_hash() == b.needs->state_hash());

    const std::vector<std::byte> save = b.world->save();
    WorldConfig config;
    config.seed = 4242;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    restored.step_days(3);  // a world that already ran
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == a.world->state_hash());
    a.world->step_days(200);
    restored.step_days(200);
    CHECK(restored.state_hash() == a.world->state_hash());
    CHECK(systems.needs->state_hash() == a.needs->state_hash());
}

TEST_CASE("Rest goes down with work and up with the night, and the readers see the morning (P375, P379)") {
    FoundingSetup setup = create_founding(12, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    world.step_days(60);
    const NeedsSystem& needs = *setup.needs;
    const Fixed hundred = Fixed::from_int(100);
    int tracked = 0;
    for (const PersonId id : world.people().living()) {
        const NeedsSystem::PersonNeeds* n = needs.person(id);
        if (n == nullptr) continue;
        ++tracked;
        CHECK(n->rest >= Fixed::zero());
        CHECK(n->rest <= hundred);
        CHECK(n->rest >= n->evening_level);  // the night never takes rest away
        CHECK(n->sleep_quality <= Fixed::one());
        CHECK(n->sleep_quality >= needs.data().params.cold_quality_min);
        // The readers of today: the level at the morning slot is the morning's.
        CHECK(needs.level_at(world, id, agenda_code::kMorning) == n->rest);
        CHECK(needs.level_at(world, id, agenda_code::kAfternoon) <= n->rest + hundred);
        const Fixed f = needs.work_factor(world, id, agenda_code::kMorning);
        CHECK(f > Fixed::zero());
        CHECK(f <= Fixed::one());
    }
    CHECK(tracked > 0);
}

TEST_CASE("Someone exhausted works at half, builds worse and only does fixed tasks (P379, P380)") {
    FoundingSetup setup = create_founding(13, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    world.step_days(30);
    // An adult of Castrolandín.
    PersonId who = kNobody;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == setup.founded && People::age_years(p, world.days_elapsed()) >= 20) {
            who = id;
            break;
        }
    }
    REQUIRE(who != kNobody);
    std::vector<std::byte> save = world.save();
    const std::size_t at = rest_offset(save, who);
    REQUIRE(at > 0);
    put_le(save, at, static_cast<std::uint64_t>(Fixed::from_int(10).raw()), 8);

    WorldConfig config;
    config.seed = 1;
    World tired(config);
    const CastroSetup systems = setup_castro(tired, 0, kDataDir);
    REQUIRE(systems);
    REQUIRE(tired.load(save));
    CHECK(systems.needs->morning_level(who) == Fixed::from_int(10));
    CHECK(systems.needs->work_factor(tired, who, agenda_code::kMorning) == systems.needs->data().params.factor_exhausted);
    CHECK(systems.needs->quality_penalty(tired, who, agenda_code::kMorning) ==
          systems.needs->data().params.grades_exhausted);
    CHECK(systems.needs->accident_risk(tired, who, agenda_code::kMorning) >= systems.needs->data().params.risk_exhausted);

    // The next day the agenda gives them only fixed tasks or rest.
    tired.step_days(1);
    std::vector<std::uint8_t> fixed;
    for (const AgendaDemand& d : systems.agenda->data().demands) fixed.push_back(d.activity);
    for (std::size_t s = agenda_code::kMorning; s < agenda_code::kEvening; ++s) {
        const SlotPlan* plan = systems.agenda->plan(who, s);
        REQUIRE(plan != nullptr);
        const bool ok = plan->activity == agenda_code::kRest ||
                        std::find(fixed.begin(), fixed.end(), plan->activity) != fixed.end();
        CHECK(ok);
    }
    // And the night brings them back up.
    CHECK(*systems.needs->morning_level(who) > Fixed::from_int(10));
}

TEST_CASE("With nobody led, the meals of each person change nothing in the food (N7)") {
    // The same world with the needs on, the food reading them or not: the
    // construction and the agenda see the same rest in both, so any difference
    // could only come from the meals of §4 or the reaping under rain.
    FoundingSetup with = create_founding(14, from_bce(300), kDataDir);
    FoundingSetup blind = create_founding(14, from_bce(300), kDataDir);
    REQUIRE(with);
    REQUIRE(blind);
    blind.food->set_needs(nullptr);
    for (int i = 0; i < 4; ++i) {
        with.world->step_days(kDaysPerYear / 2);
        blind.world->step_days(kDaysPerYear / 2);
        CHECK(with.food->state_hash() == blind.food->state_hash());
    }
    for (const PersonId id : with.world->people().living()) {
        if (with.world->people().all()[id - 1].home != with.founded) continue;
        CHECK_FALSE(with.needs->slept_away(id));
        CHECK(with.food->ate_pct(id) == blind.food->ate_pct(id));
    }
}

TEST_CASE("Whoever ended yesterday exhausted does not do the extra hours of the norm 104 (P409)") {
    FoundingSetup setup = create_founding(13, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    OrderRequest req;
    req.day = world.days_elapsed() + 1;
    req.kind = kTestFoodNorm;
    req.target = setup.founded;
    req.params = {order_kind::kHarvestEffort, 12, 0, 0};
    REQUIRE(world.submit_test_order(req) != kNoOrder);
    while (world.date().day_of_year < 205) world.step_days(1);
    const std::vector<std::byte> save = world.save();
    std::vector<PersonId> adults;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == setup.founded && People::age_years(p, world.days_elapsed()) >= 16) adults.push_back(id);
    }
    REQUIRE_FALSE(adults.empty());
    // Two copies: everyone wakes at 70; in one they ended yesterday at 10, in the other at 20.
    const auto copy = [&](std::int64_t evening) {
        std::vector<std::byte> bytes = save;
        for (const PersonId id : adults) {
            const std::size_t at = rest_offset(bytes, id);
            REQUIRE(at > 0);
            put_le(bytes, at, static_cast<std::uint64_t>(Fixed::from_int(70).raw()), 8);
            put_le(bytes, at + 8, static_cast<std::uint64_t>(Fixed::from_int(static_cast<std::int32_t>(evening)).raw()), 8);
        }
        return bytes;
    };
    WorldConfig config;
    World tired(config);
    World fine(config);
    const CastroSetup a = setup_castro(tired, 0, kDataDir);
    const CastroSetup b = setup_castro(fine, 0, kDataDir);
    REQUIRE(tired.load(copy(10)));
    REQUIRE(fine.load(copy(20)));
    tired.step_days(1);
    fine.step_days(1);
    const NeedsParams& p = a.needs->data().params;
    const std::int32_t day_minutes = a.agenda->slot_minutes(0, month_of(tired.date().day_of_year)) +
                                     a.agenda->slot_minutes(1, month_of(tired.date().day_of_year));
    const Fixed extra = Fixed::ratio(12 * 60 - day_minutes, 60) * p.cost_per_hour;
    int reapers = 0;
    for (const PersonId id : adults) {
        bool reaps = false;
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* plan = a.agenda->plan(id, s);
            REQUIRE(plan != nullptr);
            CHECK(*plan == *b.agenda->plan(id, s));
            reaps = reaps || a.agenda->data().activities[plan->activity].id == "segar_trillar";
        }
        const Fixed ta = a.needs->person(id)->evening_level;
        const Fixed tb = b.needs->person(id)->evening_level;
        if (!reaps) {
            CHECK(ta == tb);
            continue;
        }
        ++reapers;
        // Unless the day already hit 0, the rested one paid the extra hours and the exhausted one did not.
        if (tb > Fixed::zero()) CHECK(ta - tb == extra);
    }
    CHECK(reapers > 0);
}
