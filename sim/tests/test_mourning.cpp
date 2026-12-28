// The mourning of the dead's house (P854-P856, un-ano-en-castrolandin.md
// §3.6 ter) and the gathering at its door (P1546, demo-unreal.md §17.1).

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/talk.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "galsim/zones.hpp"
#include "temp_dir.hpp"

using namespace galsim;
using namespace galsim::agenda_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

std::uint8_t code_of(const AgendaData& data, std::string_view id) {
    const Activity* a = data.find_activity(id);
    REQUIRE_MESSAGE(a != nullptr, id);
    return static_cast<std::uint8_t>(a - data.activities.data());
}

std::uint8_t place_of(const AgendaData& data, std::string_view id) {
    const AgendaPlace* p = data.find_place(id);
    REQUIRE_MESSAGE(p != nullptr, id);
    return static_cast<std::uint8_t>(p - data.places.data());
}

// Steps until the day of the year `doy` (0 = 1 January) is the next day to come.
void step_to_eve_of(World& world, std::int32_t doy) {
    while ((world.date().day_of_year + 1) % kDaysPerYear != doy) world.step_days(1);
}

// The members of the house of `who` in the plan of today.
std::vector<PersonId> house_members(const World& world, const AgendaSystem& agenda, PersonId who) {
    std::vector<PersonId> members;
    for (const PersonId id : world.people().living()) {
        if (agenda.household_of(id) == agenda.household_of(who)) members.push_back(id);
    }
    return members;
}

// An adult of the player's castro whose house keeps two more of working age: the one to die.
PersonId pick_victim(const World& world, const AgendaSystem& agenda, SettlementId castro, std::size_t skip = 0) {
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != castro || People::age_years(all[id - 1], today) < 20) continue;
        std::size_t workers = 0;
        for (const PersonId m : house_members(world, agenda, id)) {
            workers += m != id && People::age_years(all[m - 1], today) >= agenda.data().params.work_age ? 1U : 0U;
        }
        if (workers >= 2 && skip-- == 0) return id;
    }
    return kNobody;
}

std::vector<PersonId> workers_of(const World& world, const AgendaSystem& agenda, const std::vector<PersonId>& members,
                                 PersonId dead, std::int64_t day) {
    std::vector<PersonId> out;
    for (const PersonId m : members) {
        if (m != dead && People::age_years(world.people().all()[m - 1], day) >= agenda.data().params.work_age) out.push_back(m);
    }
    return out;
}

}  // namespace

TEST_CASE("Mourning: the dead's house leaves its work three days from the day after, the rite out the first morning") {
    FoundingSetup setup = create_founding(17, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    const AgendaData& data = agenda.data();
    REQUIRE(data.params.mourning_days == 3);
    const std::uint8_t mourn = code_of(data, "duelo");
    const std::uint8_t out = place_of(data, "fuera");
    world.step_days(40);  // spring, far from the harvest
    const SettlementId castro = setup.founded;
    const PersonId dead = pick_victim(world, agenda, castro);
    REQUIRE(dead != kNobody);
    const std::vector<PersonId> members = house_members(world, agenda, dead);
    const std::int64_t death_day = world.days_elapsed();
    // Killed between days: as a death after the agenda of that day (the hunger).
    REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    const std::vector<PersonId> mourners = workers_of(world, agenda, members, dead, death_day + 1);
    REQUIRE(mourners.size() >= 2);
    // The work that waits: never done in mourning (the fixed tasks go on).
    const std::vector<std::uint8_t> free_work = {code_of(data, "labrar"),      code_of(data, "sembrar_escardar"),
                                                 code_of(data, "segar_trillar"), code_of(data, "recolectar"),
                                                 code_of(data, "cazar_pescar"), code_of(data, "construir"),
                                                 code_of(data, "hilar_tejer"),  code_of(data, "explorar")};
    for (std::int64_t d = 1; d <= 3; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        CAPTURE(d);
        std::size_t rite = 0;
        std::size_t mourning_slots = 0;
        for (const PersonId m : mourners) {
            if (world.people().all()[m - 1].is_dead()) continue;
            const AgendaSystem::Mourner* mm = agenda.mourning(m, today);
            REQUIRE(mm != nullptr);
            CHECK(mm->dead == dead);
            CHECK(mm->first == death_day + 1);
            CHECK(mm->last == death_day + 3);
            for (std::size_t s = 0; s < kSlots; ++s) {
                const SlotPlan* p = agenda.plan(m, s);
                REQUIRE(p != nullptr);
                CHECK(std::find(free_work.begin(), free_work.end(), p->activity) == free_work.end());
                if (p->activity != mourn) continue;
                ++mourning_slots;
                if (s == kMorning && d == 1 && p->place == out) ++rite;
                if (d > 1 || s != kMorning) CHECK(p->place == kHome);
            }
        }
        CHECK(mourning_slots > 0);
        if (d == 1) CHECK(rite > 0);
        // The house in mourning in the plan of the day, with its first and last days.
        const AgendaSystem::MourningHouse* house = agenda.house_mourning(agenda.household_of(mourners.front()));
        REQUIRE(house != nullptr);
        CHECK(house->dead == dead);
        CHECK(house->last == death_day + 3);
        CHECK(agenda.mourning_houses().size() == 1);
        // Nobody of another house, nor the small children of this one, is in mourning.
        for (const PersonId id : world.people().living()) {
            if (std::find(mourners.begin(), mourners.end(), id) == mourners.end()) CHECK(agenda.mourning(id, today) == nullptr);
        }
    }
    // The register: one kMourning the first day, with who heads the house and the last day.
    std::size_t marks = 0;
    for (const Event& e : world.events().between(death_day, world.days_elapsed())) {
        if (e.kind != event_kind::kMourning) continue;
        ++marks;
        CHECK(e.day == death_day + 1);
        CHECK(e.subject == dead);
        CHECK(e.value == death_day + 3);
        CHECK(std::find(members.begin(), members.end(), static_cast<PersonId>(e.object)) != members.end());
    }
    CHECK(marks == 1);
    world.step_days(1);
    for (const PersonId m : mourners) CHECK(agenda.mourning(m, world.days_elapsed()) == nullptr);
    CHECK(agenda.mourning_houses().empty());
    CHECK(agenda.mourners().empty());
}

TEST_CASE("Mourning: the gathering at the door the first evening (P1546), and nobody who should not") {
    std::size_t wakes = 0;
    for (const std::uint64_t seed : {17ULL, 23ULL, 31ULL}) {
        CAPTURE(seed);
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir);
        REQUIRE_MESSAGE(setup, setup.error);
        World& world = *setup.world;
        const AgendaSystem& agenda = *setup.agenda;
        world.step_days(60);
        const PersonId dead = pick_victim(world, agenda, setup.founded);
        REQUIRE(dead != kNobody);
        REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        REQUIRE(agenda.mourning_houses().size() == 1);
        const PersonId house = agenda.mourning_houses().front().house;
        const std::uint8_t gather = code_of(agenda.data(), "reunirse");
        std::size_t at_door = 0;
        std::vector<PersonId> houses_sent;
        for (const PersonId id : world.people().living()) {
            if (agenda.wake_of(id) == kNobody) continue;
            CHECK(agenda.wake_of(id) == house);
            CHECK(agenda.house_at(id, kEvening) == house);
            CHECK(agenda.mourning(id, today) == nullptr);
            CHECK(agenda.household_of(id) != house);
            CHECK(id != agenda.watcher());
            CHECK_FALSE(setup.needs->bedridden(id));
            const SlotPlan* p = agenda.plan(id, kEvening);
            REQUIRE(p != nullptr);
            const bool small = People::age_years(world.people().all()[id - 1], today) < agenda.data().params.work_age;
            if (!small) {
                CHECK(p->activity == gather);
                ++at_door;
                houses_sent.push_back(agenda.household_of(id));
            }
            CHECK(p->place == kHome);
        }
        // Every other house of the castro sent someone (J1: a castro of 25 or more, 3 at least).
        std::sort(houses_sent.begin(), houses_sent.end());
        houses_sent.erase(std::unique(houses_sent.begin(), houses_sent.end()), houses_sent.end());
        CHECK(at_door >= 3);
        CHECK(houses_sent.size() + 1 >= agenda.mourning_houses().size());
        wakes += at_door > 0 ? 1U : 0U;
        // Only the first evening.
        world.step_days(1);
        for (const PersonId id : world.people().living()) CHECK(agenda.wake_of(id) == kNobody);
    }
    CHECK(wakes == 3);
}

TEST_CASE("Mourning: one day in the harvest, and a mourning that reaches the harvest ends there (D3)") {
    FoundingSetup setup = create_founding(17, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    REQUIRE(agenda.data().params.mourning_harvest_days == 1);
    // A death on 14 July (the first day, the 15th, is of the harvest): one day.
    step_to_eve_of(world, 195);
    REQUIRE(agenda.harvest_day(195));
    PersonId dead = pick_victim(world, agenda, setup.founded);
    REQUIRE(dead != kNobody);
    std::vector<PersonId> mourners = workers_of(world, agenda, house_members(world, agenda, dead), dead, world.days_elapsed() + 1);
    REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    world.step_days(1);
    for (const PersonId m : mourners) {
        const AgendaSystem::Mourner* mm = agenda.mourning(m, world.days_elapsed());
        REQUIRE(mm != nullptr);
        CHECK(mm->first == mm->last);
    }
    world.step_days(1);
    for (const PersonId m : mourners) CHECK(agenda.mourning(m, world.days_elapsed()) == nullptr);

    // A death on 29 June: the mourning starts the 30th and ends when the harvest comes.
    step_to_eve_of(world, 180);
    REQUIRE_FALSE(agenda.harvest_day(180));
    REQUIRE(agenda.harvest_day(181));
    dead = pick_victim(world, agenda, setup.founded);
    REQUIRE(dead != kNobody);
    mourners = workers_of(world, agenda, house_members(world, agenda, dead), dead, world.days_elapsed() + 1);
    REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    world.step_days(1);  // 30 June
    for (const PersonId m : mourners) {
        const AgendaSystem::Mourner* mm = agenda.mourning(m, world.days_elapsed());
        REQUIRE(mm != nullptr);
        CHECK(mm->last == mm->first + 2);
    }
    world.step_days(1);  // 1 July: harvest, past dias_duelo_faena
    for (const PersonId m : mourners) CHECK(agenda.mourning(m, world.days_elapsed()) == nullptr);
}

TEST_CASE("Mourning: a feast does not take the house in mourning; two deaths overlap until the last") {
    FoundingSetup setup = create_founding(23, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    const std::uint8_t mourn = code_of(agenda.data(), "duelo");
    // The winter solstice (21 December, day 354): the castro gathers in the croa.
    step_to_eve_of(world, 354);
    const PersonId dead = pick_victim(world, agenda, setup.founded);
    REQUIRE(dead != kNobody);
    const std::int64_t first_death = world.days_elapsed();
    const std::vector<PersonId> members = house_members(world, agenda, dead);
    const std::vector<PersonId> mourners = workers_of(world, agenda, members, dead, first_death + 1);
    REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    world.step_days(1);
    for (const PersonId m : mourners) {
        for (std::size_t s = 0; s < kSlots; ++s) {
            const SlotPlan* p = agenda.plan(m, s);
            REQUIRE(p != nullptr);
            // Their own mourning or a fixed task that goes on (the herding turn); never the feast.
            CHECK_FALSE((p->activity == code_of(agenda.data(), "reunirse") && p->place == place_of(agenda.data(), "croa")));
        }
        CHECK(agenda.plan(m, kEvening)->activity == mourn);
    }
    // A second death in the same house the next day: until three days after it.
    PersonId second = kNobody;
    for (const PersonId m : mourners) {
        if (!world.people().all()[m - 1].is_dead() && m != mourners.front()) second = m;
    }
    REQUIRE(second != kNobody);
    REQUIRE(setup.demography->kill(world, second, death_cause::kBackground));
    world.step_days(1);
    const AgendaSystem::Mourner* mm = agenda.mourning(mourners.front(), world.days_elapsed());
    REQUIRE(mm != nullptr);
    CHECK(mm->dead == second);
    CHECK(mm->first == first_death + 2);
    CHECK(mm->last == first_death + 4);
}

TEST_CASE("Mourning: deterministic, and saved and loaded the evening of a death it goes on identically") {
    const auto play = [](World& world, const FoundingSetup& setup) {
        world.step_days(50);
        const PersonId dead = pick_victim(world, *setup.agenda, setup.founded);
        REQUIRE(dead != kNobody);
        REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    };
    FoundingSetup a = create_founding(29, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(29, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    play(*a.world, a);
    play(*b.world, b);
    CHECK(a.world->state_hash() == b.world->state_hash());
    // Saved right after the death (the dead has a house only in today's plan).
    const std::vector<std::byte> save = a.world->save();
    World resumed(WorldConfig{});
    const CastroSetup systems = setup_castro(resumed, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(resumed.load(save));
    CHECK(resumed.state_hash() == a.world->state_hash());
    for (int d = 0; d < 5; ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
        resumed.step_days(1);
        CHECK(a.world->state_hash() == b.world->state_hash());
        CHECK(resumed.state_hash() == a.world->state_hash());
        CHECK(std::equal(systems.agenda->mourners().begin(), systems.agenda->mourners().end(), a.agenda->mourners().begin(),
                         a.agenda->mourners().end()));
        if (d == 0) {
            CHECK_FALSE(a.agenda->mourners().empty());
            // Saved again in mourning (the mourning itself in the save).
            World again(WorldConfig{});
            const CastroSetup s2 = setup_castro(again, 0, kDataDir);
            REQUIRE(again.load(a.world->save()));
            again.step_days(3);
            World copy(WorldConfig{});
            const CastroSetup s3 = setup_castro(copy, 0, kDataDir);
            REQUIRE(copy.load(a.world->save()));
            copy.step_days(3);
            CHECK(again.state_hash() == copy.state_hash());
        }
    }
}

TEST_CASE("Mourning: the zones' sure no «de duelo», and only in the player's castro") {
    FoundingSetup setup = create_founding(17, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    world.step_days(40);
    const PersonId dead = pick_victim(world, agenda, setup.founded);
    REQUIRE(dead != kNobody);
    const std::vector<PersonId> mourners = workers_of(world, agenda, house_members(world, agenda, dead), dead, world.days_elapsed() + 1);
    REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
    // A death in the mother castro: no mourning there (§3.6 ter: the player's castro).
    PersonId away = kNobody;
    for (const PersonId id : world.people().living()) {
        if (world.people().all()[id - 1].home == setup.mother &&
            People::age_years(world.people().all()[id - 1], world.days_elapsed()) >= 20) {
            away = id;
            break;
        }
    }
    REQUIRE(away != kNobody);
    const std::vector<PersonId> away_house = house_members(world, agenda, away);
    REQUIRE(setup.demography->kill(world, away, death_cause::kBackground));
    world.step_days(1);
    for (const PersonId m : away_house) CHECK(agenda.mourning(m, world.days_elapsed()) == nullptr);
    std::size_t sure = 0;
    PersonId adult = kNobody;
    for (const PersonId m : mourners) {
        if (People::age_years(world.people().all()[m - 1], world.days_elapsed()) >= 16) adult = m;
    }
    REQUIRE(adult != kNobody);
    for (std::uint8_t errand = 0; errand < setup.zones->data().errands.size(); ++errand) {
        const std::uint8_t no = setup.zones->foreseen_no(world, adult, errand, 0);
        sure += no == zone_code::kMourning ? 1U : 0U;
    }
    CHECK(sure > 0);
}

TEST_CASE("Mourning: with dias_duelo 0 the founding is the one of before (the golden of calidad 0082 f)") {
    const std::filesystem::path dir = galsim::test::unique_temp_dir("galsim_mourning_off");
    std::filesystem::create_directories(dir);
    for (const auto& entry : std::filesystem::directory_iterator(kDataDir)) {
        if (entry.path().extension() == ".json") std::filesystem::copy_file(entry.path(), dir / entry.path().filename());
    }
    {
        std::ifstream in(dir / "actividades.json", std::ios::binary);
        std::stringstream text;
        text << in.rdbuf();
        std::string agenda = text.str();
        const std::size_t at = agenda.find("\"id\": \"dias_duelo\"");
        REQUIRE(at != std::string::npos);
        const std::size_t v = agenda.find("\"valor\": 3", at);
        REQUIRE(v != std::string::npos);
        agenda.replace(v, 10, "\"valor\": 0");
        std::ofstream out(dir / "actividades.json", std::ios::binary | std::ios::trunc);
        out << agenda;
    }
    FoundingSetup setup = create_founding(20261211, from_bce(300), dir.string());
    REQUIRE_MESSAGE(setup, setup.error);
    setup.world->step_days(10 * kDaysPerYear);
    CHECK(setup.agenda->mourners().empty());
    // test_golden.cpp, «Golden founding of Castrolandín», before the mourning (with colocar, P1487;
    // 0x105530E0FE80C2D5 before both; 0xD4D5287ADA625FFE before colocar's second round, P1603;
    // 0x72EA8A21E6046FA2 before colocar's QA 6, P1614 and P1618; 0x6EE243F82A7FF877 before the data
    // of the PC sources, P1632-P1637).
    // 0x68C9E301EB576D16 until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1).
    // 0xD01A1F7A10D5092D until the danger of 0016 (economia.md §20, P1853-P1856: the hunger by stretches, the conception and the wedding put off, the «terrible» years, the events 181-182).
    CHECK(setup.world->state_hash() == 0x2437B0A1622D39E2ULL);
    std::filesystem::remove_all(dir);
}

TEST_CASE("Mourning in Una vida: no gossip, work, assembly nor disputes while her house mourns (P1591, D6)") {
    std::size_t mourning_days = 0;
    std::size_t talks = 0;
    for (const std::uint64_t seed : {3ULL, 11ULL, 17ULL, 29ULL}) {
        CAPTURE(seed);
        FoundingOptions options;
        options.mode = play_mode::kLife;
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
        REQUIRE_MESSAGE(setup, setup.error);
        World& world = *setup.world;
        PersonId led = kNobody;
        for (const PersonId id : world.people().living()) {
            if (setup.life->can_lead(world, id) && People::age_years(world.people().all()[id - 1], world.days_elapsed()) >= 20) {
                led = id;
                break;
            }
        }
        REQUIRE(led != kNobody);
        OrderRequest lead;
        lead.day = world.days_elapsed() + 1;
        lead.kind = order_kind::kPersonLead;
        lead.target = led;
        REQUIRE(world.submit_order(lead) != kNoOrder);
        world.step_days(30);
        REQUIRE(setup.life->led() == led);
        // Someone else of her house dies tonight.
        PersonId dead = kNobody;
        for (const PersonId m : house_members(world, *setup.agenda, led)) {
            if (m != led) dead = m;
        }
        REQUIRE(dead != kNobody);
        REQUIRE(setup.demography->kill(world, dead, death_cause::kBackground));
        for (int d = 0; d < 4; ++d) {
            world.step_days(1);
            const std::int64_t today = world.days_elapsed();
            if (setup.agenda->mourning(led, today) == nullptr) continue;
            ++mourning_days;
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind != event_kind::kTalk) continue;
                ++talks;
                const std::uint8_t topic = talk_topic_of(e.value);
                CHECK(topic != talk_topic::kWork);
                CHECK(topic != talk_topic::kAssembly);
                CHECK(topic != talk_topic::kGossip);
                CHECK(topic != talk_topic::kDispute);
            }
        }
    }
    CHECK(mourning_days >= 8);
    MESSAGE("mourning days lived: " << mourning_days << ", chats in them: " << talks);
}

TEST_CASE("After a birth, the child's kin of other houses gather in its house the next evening (P1548)") {
    FoundingSetup setup = create_founding(17, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    std::size_t visitors = 0;
    for (int day = 0; day < 3 * kDaysPerYear; ++day) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        for (const PersonId id : world.people().living()) {
            const PersonId house = agenda.birth_visit_of(id);
            if (house == kNobody) continue;
            const SlotPlan* p = agenda.plan(id, kEvening);
            REQUIRE(p != nullptr);
            CHECK(agenda.house_at(id, kEvening) == house);
            CHECK(agenda.household_of(id) != house);
            CHECK(agenda.mourning(id, today) == nullptr);
            if (People::age_years(world.people().all()[id - 1], today) < agenda.data().params.work_age) continue;  // with its mother
            CHECK(p->activity == code_of(agenda.data(), "reunirse"));
            CHECK(People::age_years(world.people().all()[id - 1], today) >= agenda.data().params.wake_age);
            // A child of this house born yesterday.
            bool born = false;
            for (const Event& e : world.events().between(today - 1, today - 1)) {
                born = born || (e.kind == event_kind::kBirth && agenda.household_of(static_cast<PersonId>(e.object)) == house);
            }
            CHECK(born);
            ++visitors;
        }
    }
    CHECK(visitors > 0);
    MESSAGE("visitors after a birth in 3 years: " << visitors);
}
