#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "galsim/c_api.h"
#include "galsim/c_frontend.h"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"

TEST_CASE("C API creates, steps and destroys a world") {
    CHECK(galsim_api_version() == GALSIM_API_VERSION);

    galsim_world* world = galsim_world_create(42, galsim::from_bce(137));
    REQUIRE(world != nullptr);

    galsim_world_step_days(world, galsim::kDaysPerYear + 171);
    const galsim_date date = galsim_world_date(world);
    CHECK(date.year == galsim::from_bce(136));
    CHECK(date.day_of_year == 171);
    CHECK(galsim_world_days_elapsed(world) == galsim::kDaysPerYear + 171);

    galsim_world* twin = galsim_world_create(42, galsim::from_bce(137));
    galsim_world_step_days(twin, galsim::kDaysPerYear + 171);
    CHECK(galsim_world_state_hash(world) == galsim_world_state_hash(twin));

    galsim_world_destroy(twin);
    galsim_world_destroy(world);
}

TEST_CASE("C API tolerates null handles") {
    galsim_world_step_days(nullptr, 10);
    CHECK(galsim_world_days_elapsed(nullptr) == 0);
    CHECK(galsim_world_state_hash(nullptr) == 0);
    galsim_world_destroy(nullptr);
}

TEST_CASE("C API save and load") {
    galsim_world* world = galsim_world_create(7, galsim::from_bce(300));
    galsim_world_step_days(world, 500);

    const size_t size = galsim_world_save(world, nullptr, 0);
    REQUIRE(size > 0);
    std::vector<uint8_t> buffer(size);
    CHECK(galsim_world_save(world, buffer.data(), buffer.size()) == size);

    galsim_world* copy = galsim_world_create(1, 0);
    CHECK(galsim_world_load(copy, buffer.data(), buffer.size()) == 1);
    CHECK(galsim_world_state_hash(copy) == galsim_world_state_hash(world));

    buffer.pop_back();
    CHECK(galsim_world_load(copy, buffer.data(), buffer.size()) == 0);
    CHECK(galsim_world_load(copy, nullptr, 4) == 0);
    CHECK(galsim_world_save(nullptr, nullptr, 0) == 0);

    galsim_world_destroy(copy);
    galsim_world_destroy(world);
}

TEST_CASE("C API exposes the event log") {
    galsim_world* world = galsim_world_create(3, galsim::from_bce(300));
    galsim_world_step_days(world, 10);
    CHECK(galsim_world_event_count(world) == 0);
    galsim_event e{};
    e.kind = 77;
    CHECK(galsim_world_event(world, 0, &e) == 0);
    CHECK(e.kind == 77);  // untouched on failure
    CHECK(galsim_world_event(nullptr, 0, &e) == 0);
    CHECK(galsim_world_event(world, 0, nullptr) == 0);
    CHECK(galsim_world_event_count(nullptr) == 0);
    galsim_world_destroy(world);
}

TEST_CASE("C API exposes the people registry") {
    galsim_world* world = galsim_world_create(3, galsim::from_bce(300));
    galsim_world_step_days(world, 10);
    CHECK(galsim_world_person_count(world) == 0);
    CHECK(galsim_world_living_count(world) == 0);
    galsim_person p{};
    p.id = 77;
    CHECK(galsim_world_person(world, 1, &p) == 0);
    CHECK(galsim_world_person(world, 0, &p) == 0);
    CHECK(p.id == 77);  // untouched on failure
    CHECK(galsim_world_person(nullptr, 1, &p) == 0);
    CHECK(galsim_world_person(world, 1, nullptr) == 0);
    CHECK(galsim_world_person_count(nullptr) == 0);
    CHECK(galsim_world_living_count(nullptr) == 0);
    galsim_world_destroy(world);
}

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

TEST_CASE("C API founds a castro with the background demography") {
    char error[256] = "unchanged";
    galsim_world* world = galsim_world_create_castro(42, galsim::from_bce(300), 150, GALSIM_DATA_DIR, error, sizeof error);
    INFO(error);
    REQUIRE(world != nullptr);
    CHECK(error[0] == '\0');
    CHECK(galsim_world_person_count(world) == 150);
    CHECK(galsim_world_living_count(world) == 150);

    galsim_world_step_days(world, 10 * galsim::kDaysPerYear);
    CHECK(galsim_world_person_count(world) > 150);  // Births happened.

    // Partnerships are mutual and between a woman and a man.
    std::size_t couples = 0;
    for (uint32_t id = 1; id <= galsim_world_person_count(world); ++id) {
        const uint32_t partner = galsim_world_partner(world, id);
        if (partner == 0) continue;
        ++couples;
        CHECK(galsim_world_partner(world, partner) == id);
        galsim_person a{};
        galsim_person b{};
        REQUIRE(galsim_world_person(world, id, &a) == 1);
        REQUIRE(galsim_world_person(world, partner, &b) == 1);
        CHECK(a.sex != b.sex);
    }
    CHECK(couples > 20);

    // Everyone has an attested name; the length query and the copy agree, and a
    // buffer too small is left untouched.
    for (uint32_t id = 1; id <= galsim_world_person_count(world); ++id) {
        const size_t length = galsim_world_person_name(world, id, nullptr, 0);
        INFO("person " << id);
        REQUIRE(length > 0);
        std::string name(length + 1, 'x');
        CHECK(galsim_world_person_name(world, id, name.data(), name.size()) == length);
        CHECK(name[length] == '\0');
        CHECK(name.find('\0') == length);
        std::string small(length, 'x');
        CHECK(galsim_world_person_name(world, id, small.data(), small.size()) == length);
        CHECK(small == std::string(length, 'x'));
    }
    CHECK(galsim_world_person_name(world, 0, nullptr, 0) == 0);
    CHECK(galsim_world_person_name(world, static_cast<uint32_t>(galsim_world_person_count(world) + 1), nullptr, 0) == 0);

    // The castro is one settlement, home of everyone.
    REQUIRE(galsim_world_settlement_count(world) == 1);
    const size_t settlement_length = galsim_world_settlement_name(world, 1, nullptr, 0);
    std::string settlement(settlement_length + 1, 'x');
    CHECK(galsim_world_settlement_name(world, 1, settlement.data(), settlement.size()) == settlement_length);
    CHECK(settlement.c_str() == std::string("Castro"));
    CHECK(galsim_world_settlement_name(world, 0, nullptr, 0) == 0);
    CHECK(galsim_world_settlement_name(world, 2, nullptr, 0) == 0);
    for (uint32_t id = 1; id <= galsim_world_person_count(world); ++id) CHECK(galsim_world_person_home(world, id) == 1);
    CHECK(galsim_world_person_home(world, 0) == 0);

    // A save restores into a castro world created without founders, and both
    // continue identically.
    std::vector<uint8_t> save(galsim_world_save(world, nullptr, 0));
    REQUIRE(galsim_world_save(world, save.data(), save.size()) == save.size());
    galsim_world* resumed = galsim_world_create_castro(42, galsim::from_bce(300), 0, GALSIM_DATA_DIR, nullptr, 0);
    REQUIRE(resumed != nullptr);
    REQUIRE(galsim_world_load(resumed, save.data(), save.size()) == 1);
    galsim_world_step_days(world, 5 * galsim::kDaysPerYear);
    galsim_world_step_days(resumed, 5 * galsim::kDaysPerYear);
    CHECK(galsim_world_state_hash(resumed) == galsim_world_state_hash(world));
    galsim_world_destroy(resumed);
    galsim_world_destroy(world);

    // Failures report a reason and return NULL.
    CHECK(galsim_world_create_castro(1, 0, 10, "/no/such/folder", error, sizeof error) == nullptr);
    CHECK(error[0] != '\0');
    char tiny[4] = "xyz";
    CHECK(galsim_world_create_castro(1, 0, 10, nullptr, tiny, sizeof tiny) == nullptr);
    CHECK(tiny[3] == '\0');
    CHECK(galsim_world_create_castro(1, 0, 10, nullptr, nullptr, 0) == nullptr);

    // The founding: two settlements, Castrolandín just founded by part of Alto do Castro.
    galsim_world* founding = galsim_world_create_founding(7, galsim::from_bce(300), 70, 28, GALSIM_DATA_DIR, error,
                                                          sizeof error);
    REQUIRE_MESSAGE(founding != nullptr, error);
    CHECK(error[0] == '\0');
    REQUIRE(galsim_world_settlement_count(founding) == 2);
    CHECK(galsim_world_date(founding).year == galsim::from_bce(300));
    CHECK(galsim_world_days_elapsed(founding) > 30 * galsim::kDaysPerYear);
    uint64_t in_landin = 0;
    for (uint32_t id = 1; id <= galsim_world_person_count(founding); ++id) {
        galsim_person person{};
        REQUIRE(galsim_world_person(founding, id, &person) == 1);
        if (person.death_day == INT64_MAX && galsim_world_person_home(founding, id) == 2) ++in_landin;
        // The agenda is on from the departure: every living person has today's plan.
        galsim_agenda_entry entry{};
        CHECK(galsim_world_agenda(founding, id, GALSIM_SLOT_EVENING, &entry) == (person.death_day == INT64_MAX ? 1 : 0));
    }
    CHECK(in_landin >= 26);
    CHECK(in_landin <= 30);
    std::vector<uint8_t> founding_save(galsim_world_save(founding, nullptr, 0));
    REQUIRE(galsim_world_save(founding, founding_save.data(), founding_save.size()) == founding_save.size());
    galsim_world* reloaded = galsim_world_create_castro(1, 0, 0, GALSIM_DATA_DIR, nullptr, 0);
    REQUIRE(reloaded != nullptr);
    REQUIRE(galsim_world_load(reloaded, founding_save.data(), founding_save.size()) == 1);
    CHECK(galsim_world_state_hash(reloaded) == galsim_world_state_hash(founding));
    galsim_world_destroy(reloaded);
    galsim_world_destroy(founding);
    CHECK(galsim_world_create_founding(1, 0, 10, 10, GALSIM_DATA_DIR, error, sizeof error) == nullptr);
    CHECK(error[0] != '\0');
    CHECK(galsim_world_create_founding(1, 0, 70, 28, nullptr, nullptr, 0) == nullptr);

    // Worlds without demography, or null handles, have no partners.
    galsim_world* plain = galsim_world_create(1, 0);
    CHECK(galsim_world_partner(plain, 1) == 0);
    CHECK(galsim_world_partner(nullptr, 1) == 0);
    CHECK(galsim_world_person_name(plain, 1, nullptr, 0) == 0);
    CHECK(galsim_world_person_name(nullptr, 1, nullptr, 0) == 0);
    CHECK(galsim_world_settlement_count(plain) == 0);
    CHECK(galsim_world_settlement_count(nullptr) == 0);
    CHECK(galsim_world_settlement_name(nullptr, 1, nullptr, 0) == 0);
    CHECK(galsim_world_person_home(plain, 1) == 0);
    CHECK(galsim_world_person_home(nullptr, 1) == 0);
    galsim_world_destroy(plain);
}

TEST_CASE("C API reads the works, the houses and where they sleep as the core has them (ADR 0045)") {
    char error[256] = "";
    galsim_world* world = galsim_world_create_founding(7, galsim::from_bce(300), 70, 28, GALSIM_DATA_DIR, error,
                                                       sizeof error);
    REQUIRE_MESSAGE(world != nullptr, error);
    galsim::FoundingSetup twin = galsim::create_founding(7, galsim::from_bce(300), GALSIM_DATA_DIR, {});
    REQUIRE(twin);
    REQUIRE(twin.construction != nullptr);
    for (int step = 0; step < 3; ++step) {
        galsim_world_step_days(world, 40);
        twin.world->step_days(40);
        REQUIRE(galsim_world_state_hash(world) == twin.world->state_hash());
        const galsim::ConstructionSystem& construction = *twin.construction;
        REQUIRE(galsim_world_work_count(world) == construction.works().size());
        for (const galsim::ConstructionSystem::Work& w : construction.works()) {
            galsim_work out{};
            REQUIRE(galsim_world_work(world, w.id, &out) == 1);
            CHECK(out.id == w.id);
            CHECK(out.type == w.type);
            CHECK(out.owner == w.owner);
            CHECK(out.x_dm == w.x_dm);
            CHECK(out.y_dm == w.y_dm);
            CHECK(out.diameter_dm == w.diameter_dm);
            CHECK(out.status == w.status);
            CHECK(out.closed_day == w.closed_day);
            CHECK(out.progress == static_cast<uint32_t>(construction.progress(w)));
            CHECK(out.work_class == construction.data().works[w.type].cls);
            std::string label(galsim_world_work_label(world, out.type, nullptr, 0), '\0');
            REQUIRE(galsim_world_work_label(world, out.type, label.data(), label.size() + 1) == label.size());
            CHECK(label == construction.data().works[w.type].id);
            // Each task as 0..1000 of its own work, in the order of the work type's task list (U1).
            std::array<uint16_t, 32> tasks{};
            const uint32_t n = galsim_world_work_tasks(world, w.id, tasks.data(), static_cast<uint32_t>(tasks.size()));
            REQUIRE(n == w.tasks.size());
            for (uint32_t p = 0; p < n; ++p) {
                const galsim::ConstructionSystem::TaskState& t = w.tasks[p];
                const std::int64_t expected =
                    t.required <= galsim::Fixed::zero() ? 1000 : (t.done / t.required * galsim::Fixed::from_int(1000)).floor_int();
                CHECK(tasks[p] == expected);
                const std::string& task_id = construction.data().tasks[construction.data().works[w.type].tasks[p]].id;
                std::string task(galsim_world_work_task_label(world, out.type, p, nullptr, 0), '\0');
                REQUIRE(galsim_world_work_task_label(world, out.type, p, task.data(), task.size() + 1) == task.size());
                CHECK(task == task_id);
            }
        }
        CHECK(galsim_world_work(world, static_cast<uint32_t>(construction.works().size() + 1), nullptr) == 0);
        for (uint32_t id = 1; id <= galsim_world_person_count(world); ++id) {
            uint32_t sleeps = 99;
            const galsim::ConstructionSystem::PersonState* s = construction.person(id);
            const uint32_t housing = galsim_world_person_housing(world, id, &sleeps);
            CHECK(housing == (s != nullptr ? s->housing : 0U));
            CHECK(sleeps == (s != nullptr ? s->sleeps_in : 0U));
            CHECK(galsim_world_household(world, id) == twin.agenda->household_of(id));
            for (uint32_t slot = 0; slot < GALSIM_AGENDA_SLOTS; ++slot) {
                const galsim::ConstructionSystem::Assignment* a = construction.task_of(id, slot);
                CHECK(galsim_world_person_work_today(world, id, slot) == (a != nullptr ? a->work : 0U));
            }
        }
    }
    // A castro without the construction switched on has no works and no housing.
    galsim_world* castro = galsim_world_create_castro(42, galsim::from_bce(300), 30, GALSIM_DATA_DIR, nullptr, 0);
    REQUIRE(castro != nullptr);
    galsim_world_step_days(castro, 2);
    CHECK(galsim_world_work_count(castro) == 0);
    CHECK(galsim_world_person_housing(castro, 1, nullptr) == GALSIM_HOUSING_NONE);
    CHECK(galsim_world_household(castro, 1) == 0);
    CHECK(galsim_world_work_label(castro, 0, nullptr, 0) > 0);  // the data is loaded even if switched off
    galsim_world_destroy(castro);
    CHECK(galsim_world_work_label(nullptr, 0, nullptr, 0) == 0);
    galsim_world_destroy(world);
}

TEST_CASE("C API gives the weather of today and tomorrow as the core has it (sonido.md 17.4)") {
    char error[256] = "";
    galsim_world* world = galsim_world_create_founding(7, galsim::from_bce(300), 70, 28, GALSIM_DATA_DIR, error,
                                                       sizeof error);
    REQUIRE(world != nullptr);
    galsim::FoundingSetup twin = galsim::create_founding(7, galsim::from_bce(300), GALSIM_DATA_DIR, {});
    REQUIRE(twin);
    REQUIRE(twin.needs != nullptr);
    for (int step = 0; step < 400; ++step) {
        galsim_world_step_days(world, 1);
        twin.world->step_days(1);
        for (std::uint32_t day = 0; day < 2; ++day) {
            const galsim::DayWeather& w =
                day == 0 ? twin.needs->weather_today(*twin.world) : twin.needs->weather_tomorrow(*twin.world);
            galsim_weather out{};
            REQUIRE(galsim_world_weather(world, day, &out) == 1);
            for (std::size_t p = 0; p < galsim::weather_code::kPeriods; ++p) CHECK(out.rain[p] == w.rain[p]);
            CHECK(out.frost == (w.frost ? 1U : 0U));
            CHECK(out.heat == (w.heat ? 1U : 0U));
            CHECK(out.wind == (w.wind ? 1U : 0U));
            CHECK(out.streak == w.streak);
            CHECK(out.dry_run == w.dry_run);
            CHECK(out.reserved == 0U);
        }
    }
    // Reading it changed nothing: the world that was read every day and the twin are the same.
    CHECK(galsim_world_state_hash(world) == twin.world->state_hash());
    galsim_world_destroy(world);
}

TEST_CASE("c_frontend.h is valid C++ and maps the day to the agenda slots (ADR 0045)") {
    galsim_fe_person person{};
    CHECK(galsim_fe_slot_at(&person, 0) == GALSIM_SLOT_MORNING);  // no agenda: three equal parts
    CHECK(galsim_fe_slot_at(&person, 333) == GALSIM_SLOT_MORNING);
    CHECK(galsim_fe_slot_at(&person, 334) == GALSIM_SLOT_AFTERNOON);
    CHECK(galsim_fe_slot_at(&person, 5000) == GALSIM_SLOT_EVENING);
    person.has_agenda = 1;
    person.minutes[0] = 300;
    person.minutes[1] = 300;
    person.minutes[2] = 400;
    CHECK(galsim_fe_slot_at(&person, 299) == GALSIM_SLOT_MORNING);
    CHECK(galsim_fe_slot_at(&person, 300) == GALSIM_SLOT_AFTERNOON);
    CHECK(galsim_fe_slot_at(&person, 600) == GALSIM_SLOT_EVENING);
    CHECK(galsim_fe_slot_at(nullptr, 999) == GALSIM_SLOT_EVENING);
    CHECK(galsim_fe_read_person(nullptr, 1, 0, &person) == 0);
    char error[8] = "";
    CHECK(galsim_fe_start(1, nullptr, error, sizeof error) == nullptr);
}

TEST_CASE("C API: the thefts against the castro for the footprints of U3c (ADR 0063 §21.22)") {
    char error[256] = {};
    galsim_world* world = galsim_world_create_game(5, galsim::from_bce(300), 70, 28, GALSIM_GAME_NEIGHBOURS | GALSIM_GAME_CONFLICTS,
                                                   GALSIM_DATA_DIR, error, sizeof error);
    REQUIRE_MESSAGE(world != nullptr, error);
    std::uint32_t count = 0;
    for (int year = 0; year < 8 && count < 3; ++year) {
        galsim_world_step_days(world, 365);
        count = galsim_world_theft_cases(world, nullptr, 0);
    }
    REQUIRE(count > 0);
    std::vector<galsim_theft_case> cases(count);
    std::memset(cases.data(), 0xAB, cases.size() * sizeof(galsim_theft_case));
    CHECK(galsim_world_theft_cases(world, cases.data(), count) == count);
    std::int64_t last = -1;
    for (std::uint32_t i = 0; i < count; ++i) {
        const galsim_theft_case& k = cases[i];
        CHECK(k.number == i + 1);
        CHECK(k.day >= last);
        last = k.day;
        CHECK(k.house != 0u);
        CHECK(k.thieves >= 1u);
        CHECK(k.thieves <= 10u);
        CHECK(k.heard <= 1u);
        CHECK(k.night_rain <= 1u);
        CHECK(k.morning_rain <= 1u);
        CHECK((k.dawn <= GALSIM_TRAIL_SEVERAL || k.dawn == GALSIM_TRAIL_UNREAD));
        if (k.dawn == GALSIM_TRAIL_RAIN) CHECK((k.night_rain | k.morning_rain) == 1u);
        CHECK(k.state <= GALSIM_CASE_UNKNOWN);
        CHECK(k.phase <= GALSIM_CASE_CLOSED);
        CHECK(k.raid <= GALSIM_RAID_WENT);
        CHECK(k.heads[0] + k.heads[1] + k.heads[2] + k.heads[3] > 0);
        CHECK(k.reserved[0] == 0u);
    }
    // Fewer than there are: only `capacity` written, the count all the same.
    galsim_theft_case one[2];
    std::memset(one, 0xAB, sizeof one);
    CHECK(galsim_world_theft_cases(world, one, 1) == count);
    CHECK(one[1].reserved[0] == 0xABu);
    galsim_world_destroy(world);
}
