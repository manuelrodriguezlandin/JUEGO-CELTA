/*
 * The sequence of the Unreal layer (ADR 0045), in plain C11: the same calls of
 * galsim/c_frontend.h and c_api.h that UGalSimSubsystem makes on its worker
 * thread (game/Plugins/GalSim/Source/GalSimRuntime/Private/GalSimSubsystem.cpp),
 * so that the cloud proves the sequence works before Unreal compiles it:
 * found Castrolandín, simulate a year day by day reading every person and every
 * work after each day, and the weather of today and tomorrow, and save, load
 * and continue identically.
 * Exit code 0 on success; each failure is printed.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "galsim/c_frontend.h"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

_Static_assert(sizeof(galsim_work) == 72, "galsim_work layout changed");
_Static_assert(offsetof(galsim_work, id) == 16, "galsim_work layout changed");
_Static_assert(offsetof(galsim_work, x_dm) == 36, "galsim_work layout changed");
_Static_assert(offsetof(galsim_work, work_class) == 68, "galsim_work layout changed");
_Static_assert(sizeof(galsim_fe_person) == 88, "galsim_fe_person has padding");
_Static_assert(sizeof(galsim_weather) == 16, "galsim_weather has padding");

static int failures = 0;

static void expect(int ok, const char* text, int line) {
    if (!ok && failures < 20) fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, line, text);
    if (!ok) ++failures;
}
#define EXPECT(condition) expect((condition) ? 1 : 0, #condition, __LINE__)

#define MAX_WORKS 4096u
#define LABEL 64u

/* What the subsystem's snapshot keeps of a day, for the checks below. */
typedef struct day_view {
    uint32_t people;
    uint32_t builders;      /* person-slots on a work */
    uint32_t own_roof;      /* people under their own roof */
    uint32_t without_house; /* people with no known household */
    uint32_t works_open;
    uint32_t dwellings;
} day_view;

static uint32_t last_progress[MAX_WORKS + 1u];
static uint32_t build_activity = UINT32_MAX;

static day_view read_day(const galsim_world* world, int check_progress) {
    day_view view;
    uint32_t id;
    uint32_t slot;
    uint32_t works = galsim_world_work_count(world);
    uint64_t count = galsim_world_person_count(world);
    galsim_fe_person person;
    galsim_work work;
    char label[LABEL];
    memset(&view, 0, sizeof view);
    EXPECT(works <= MAX_WORKS);
    if (works > MAX_WORKS) works = MAX_WORKS;

    for (id = 1u; id <= (uint32_t)count; ++id) {
        if (galsim_fe_read_person(world, id, GALSIM_FE_PLAYER_SETTLEMENT, &person) == 0) continue;
        ++view.people;
        EXPECT(person.has_agenda == 1u);
        EXPECT(person.age_years >= 0 && person.age_years < 100);
        EXPECT(person.housing <= GALSIM_HOUSING_OWN_FINISHED);
        EXPECT(person.sleeps_in <= works);
        if (person.household == 0u) ++view.without_house;
        if (person.housing >= GALSIM_HOUSING_OWN_HABITABLE) ++view.own_roof;
        if (person.housing >= GALSIM_HOUSING_WITH_KIN) EXPECT(person.sleeps_in != 0u);
        for (slot = 0u; slot < GALSIM_AGENDA_SLOTS; ++slot) {
            EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_ACTIVITY, person.activity[slot], label,
                                             sizeof label) > 0u);
            EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_PLACE, person.place[slot], label,
                                             sizeof label) > 0u);
            EXPECT(person.minutes[slot] > 0u);
            if (person.work[slot] != 0u) {
                ++view.builders;
                EXPECT(person.work[slot] <= works);
                EXPECT(person.activity[slot] == build_activity);
            }
        }
        EXPECT(galsim_fe_slot_at(&person, 0u) == GALSIM_SLOT_MORNING);
        EXPECT(galsim_fe_slot_at(&person, 999u) == GALSIM_SLOT_EVENING);
        EXPECT(galsim_fe_slot_at(&person, 500u) <= GALSIM_SLOT_EVENING);
    }

    for (id = 1u; id <= works; ++id) {
        EXPECT(galsim_world_work(world, id, &work) == 1);
        EXPECT(work.id == id);
        EXPECT(work.settlement == GALSIM_FE_PLAYER_SETTLEMENT);
        EXPECT(galsim_world_work_label(world, work.type, label, sizeof label) > 0u);
        EXPECT(work.progress <= 1000u && work.habitable_progress <= 1000u);
        EXPECT(work.roof <= 1000u && work.posts <= 1000u);
        EXPECT(work.work_class <= GALSIM_WORK_CLASS_COMMON && work.status <= GALSIM_WORK_CLOSED);
        EXPECT(work.condition <= GALSIM_CONDITION_TWISTED);
        if (work.work_class != GALSIM_WORK_CLASS_REPAIR) EXPECT(work.diameter_dm > 0);
        if (work.status == GALSIM_WORK_CLOSED) {
            EXPECT(work.closed_day >= work.opened_day);
            continue;
        }
        EXPECT(work.closed_day == -1);
        ++view.works_open;
        if (work.status == GALSIM_WORK_HABITABLE || work.status == GALSIM_WORK_FINISHED) ++view.dwellings;
        /* Done work only grows while the work is open. */
        if (check_progress) EXPECT(work.progress >= last_progress[id]);
        last_progress[id] = work.progress;
    }
    return view;
}

/* What the year of weather looked like (sonido.md 17.4). */
typedef struct weather_tally {
    uint32_t rainy_days;
    uint32_t windy_days;
    uint32_t storm_periods;
    uint32_t frost_days;
    uint32_t heat_days;
    uint32_t beds[GALSIM_FE_BED_STATES];
    uint32_t tomorrow_mismatch; /* yesterday's "tomorrow" that is not today */
} weather_tally;

static void check_weather(const galsim_weather* w) {
    uint32_t period;
    int rains = 0;
    EXPECT(w->reserved == 0u);
    EXPECT(w->frost <= 1u && w->heat <= 1u && w->wind <= 1u);
    for (period = 0u; period < GALSIM_WEATHER_PERIODS; ++period) {
        EXPECT(w->rain[period] <= GALSIM_RAIN_STORM);
        if (w->rain[period] != GALSIM_RAIN_DRY) rains = 1;
        EXPECT(galsim_fe_bed_state(w, period) < GALSIM_FE_BED_STATES);
    }
    EXPECT(rains ? (w->streak >= 1 && w->dry_run == 0) : (w->streak == 0 && w->dry_run >= 1));
}

static void tally_weather(const galsim_weather* today, const galsim_weather* yesterday_tomorrow,
                          weather_tally* tally) {
    uint32_t period;
    int rains = 0;
    check_weather(today);
    if (yesterday_tomorrow != NULL && memcmp(today, yesterday_tomorrow, sizeof *today) != 0) ++tally->tomorrow_mismatch;
    for (period = 0u; period < GALSIM_WEATHER_PERIODS; ++period) {
        if (today->rain[period] != GALSIM_RAIN_DRY) rains = 1;
        if (today->rain[period] == GALSIM_RAIN_STORM) ++tally->storm_periods;
        ++tally->beds[galsim_fe_bed_state(today, period)];
    }
    if (rains) ++tally->rainy_days;
    if (today->wind) ++tally->windy_days;
    if (today->frost) ++tally->frost_days;
    if (today->heat) ++tally->heat_days;
}

static int same_people(const galsim_world* a, const galsim_world* b) {
    uint32_t id;
    uint64_t count = galsim_world_person_count(a);
    if (count != galsim_world_person_count(b)) return 0;
    for (id = 1u; id <= (uint32_t)count; ++id) {
        galsim_fe_person pa;
        galsim_fe_person pb;
        int ra;
        int rb;
        memset(&pa, 0, sizeof pa);
        memset(&pb, 0, sizeof pb);
        ra = galsim_fe_read_person(a, id, 0u, &pa);
        rb = galsim_fe_read_person(b, id, 0u, &pb);
        if (ra != rb) return 0;
        if (ra != 0 && memcmp(&pa, &pb, sizeof pa) != 0) {
            fprintf(stderr, "person %u differs: household %u/%u housing %u/%u sleeps %u/%u work %u,%u,%u/%u,%u,%u\n",
                    id, pa.household, pb.household, pa.housing, pb.housing, pa.sleeps_in, pb.sleeps_in, pa.work[0],
                    pa.work[1], pa.work[2], pb.work[0], pb.work[1], pb.work[2]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    char error[256] = "";
    char label[LABEL];
    galsim_world* world;
    galsim_world* resumed;
    uint8_t* save;
    size_t save_size;
    uint32_t code;
    int day;
    day_view first;
    day_view view;
    uint32_t builders = 0u;
    uint32_t most_own_roof = 0u;
    uint32_t most_dwellings = 0u;
    galsim_date date;
    galsim_world* twin;
    galsim_weather today;
    galsim_weather tomorrow;
    galsim_weather bed_case;
    weather_tally tally;
    uint32_t state;
    clock_t started;
    double seconds;

    world = galsim_fe_start(42u, GALSIM_DATA_DIR, error, sizeof error);
    if (world == NULL) {
        fprintf(stderr, "cannot create the founding: %s\n", error);
        return EXIT_FAILURE;
    }
    EXPECT(galsim_world_settlement_count(world) == 2u);
    EXPECT(galsim_world_settlement_name(world, GALSIM_FE_PLAYER_SETTLEMENT, label, sizeof label) > 0u);
    EXPECT(strcmp(label, "Castrolandín") == 0);
    for (code = 0u; code < 64u; ++code) {
        if (galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_ACTIVITY, code, label, sizeof label) > 0u &&
            strcmp(label, "construir") == 0) {
            build_activity = code;
        }
    }
    EXPECT(build_activity != UINT32_MAX);

    /* The founding day, before the first step: every house has its hut. */
    first = read_day(world, 0);
    EXPECT(first.people >= 20u && first.people <= 40u);
    EXPECT(first.without_house == 0u);
    EXPECT(first.works_open > 0u);
    EXPECT(galsim_world_work_count(NULL) == 0u);
    EXPECT(galsim_world_work(world, 0u, NULL) == 0);
    EXPECT(galsim_world_person_housing(world, 0u, NULL) == GALSIM_HOUSING_NONE);
    EXPECT(galsim_world_household(world, 0u) == 0u);
    EXPECT(galsim_world_person_work_today(world, 1u, 7u) == 0u);

    /* The bed of each kind of period (sonido.md 17.3, the table of BED_GAINS). */
    memset(&bed_case, 0, sizeof bed_case);
    EXPECT(galsim_fe_bed_state(&bed_case, 0u) == GALSIM_FE_BED_CALM);
    EXPECT(galsim_fe_bed_state(NULL, 0u) == GALSIM_FE_BED_CALM);
    bed_case.rain[GALSIM_PERIOD_NIGHT] = GALSIM_RAIN_STORM;
    EXPECT(galsim_fe_bed_state(&bed_case, GALSIM_PERIOD_NIGHT) == GALSIM_FE_BED_STORM);
    EXPECT(galsim_fe_bed_state(&bed_case, 99u) == GALSIM_FE_BED_STORM); /* out of range: the night */
    bed_case.rain[0] = GALSIM_RAIN_DRIZZLE;
    bed_case.rain[1] = GALSIM_RAIN_RAIN;
    EXPECT(galsim_fe_bed_state(&bed_case, 0u) == GALSIM_FE_BED_DRIZZLE);
    EXPECT(galsim_fe_bed_state(&bed_case, 1u) == GALSIM_FE_BED_RAIN);
    EXPECT(galsim_fe_bed_state(&bed_case, 2u) == GALSIM_FE_BED_CALM);
    bed_case.wind = 1u;
    EXPECT(galsim_fe_bed_state(&bed_case, 0u) == GALSIM_FE_BED_DRIZZLE_WIND);
    EXPECT(galsim_fe_bed_state(&bed_case, 1u) == GALSIM_FE_BED_RAIN_WIND);
    EXPECT(galsim_fe_bed_state(&bed_case, 2u) == GALSIM_FE_BED_WIND);
    EXPECT(galsim_fe_bed_state(&bed_case, GALSIM_PERIOD_NIGHT) == GALSIM_FE_BED_STORM);

    /* The weather of the founding day. */
    memset(&tally, 0, sizeof tally);
    memset(&today, 0, sizeof today);
    memset(&tomorrow, 0, sizeof tomorrow);
    EXPECT(galsim_fe_read_weather(NULL, &today, &tomorrow) == 0);
    EXPECT(galsim_fe_read_weather(world, &today, NULL) == 0);
    EXPECT(galsim_world_weather(world, 2u, &today) == 0);
    EXPECT(galsim_fe_read_weather(world, &today, &tomorrow) == 1);
    tally_weather(&today, NULL, &tally);
    check_weather(&tomorrow);

    /* A year, one day at a time, as the worker thread does. */
    started = clock();
    for (day = 0; day < 365; ++day) {
        galsim_weather yesterday_tomorrow = tomorrow;
        galsim_world_step_days(world, 1);
        view = read_day(world, 1);
        EXPECT(galsim_fe_read_weather(world, &today, &tomorrow) == 1);
        tally_weather(&today, &yesterday_tomorrow, &tally);
        check_weather(&tomorrow);
        EXPECT(view.without_house == 0u);
        builders += view.builders;
        if (view.own_roof > most_own_roof) most_own_roof = view.own_roof;
        if (view.dwellings > most_dwellings) most_dwellings = view.dwellings;
    }
    seconds = (double)(clock() - started) / CLOCKS_PER_SEC;
    date = galsim_world_date(world);
    EXPECT(date.year == GALSIM_FE_START_YEAR + 1);
    EXPECT(builders > 0u);
    EXPECT(most_dwellings > 0u);
    EXPECT(most_own_roof > 0u);
    printf("a year with reads: %.3f s; builder slots %u, most dwellings %u, most under own roof %u, works %u\n",
           seconds, builders, most_dwellings, most_own_roof, galsim_world_work_count(world));
    printf("weather of 366 days: %u rainy, %u windy, %u storm periods, %u frost, %u heat; beds", tally.rainy_days,
           tally.windy_days, tally.storm_periods, tally.frost_days, tally.heat_days);
    for (state = 0u; state < GALSIM_FE_BED_STATES; ++state) printf(" %u", tally.beds[state]);
    printf("; tomorrow != next today: %u\n", tally.tomorrow_mismatch);
    /* A Galician year: rain on a third to two thirds of the days, some wind,
     * frost and heat, every day's "tomorrow" is the next day's "today". */
    EXPECT(tally.rainy_days >= 100u && tally.rainy_days <= 260u);
    EXPECT(tally.windy_days > 0u && tally.windy_days < 200u);
    EXPECT(tally.frost_days > 0u && tally.heat_days > 0u);
    EXPECT(tally.beds[GALSIM_FE_BED_CALM] > 0u && tally.beds[GALSIM_FE_BED_RAIN] + tally.beds[GALSIM_FE_BED_RAIN_WIND] > 0u);
    EXPECT(tally.tomorrow_mismatch == 0u);

    /* Reading the weather changes nothing: the same year without reads. */
    twin = galsim_fe_start(42u, GALSIM_DATA_DIR, error, sizeof error);
    EXPECT(twin != NULL);
    if (twin != NULL) {
        galsim_world_step_days(twin, 365);
        EXPECT(galsim_world_state_hash(twin) == galsim_world_state_hash(world));
        galsim_world_destroy(twin);
    }

    /* Save, load into a castro with no founders, continue: identical. */
    save_size = galsim_world_save(world, NULL, 0);
    save = (uint8_t*)malloc(save_size);
    EXPECT(save != NULL);
    if (save != NULL) {
        EXPECT(galsim_world_save(world, save, save_size) == save_size);
        resumed = galsim_world_create_castro(1u, 0, 0u, GALSIM_DATA_DIR, error, sizeof error);
        EXPECT(resumed != NULL);
        if (resumed != NULL) {
            EXPECT(galsim_world_load(resumed, save, save_size) == 1);
            EXPECT(galsim_world_state_hash(resumed) == galsim_world_state_hash(world));
            EXPECT(galsim_world_work_count(resumed) == galsim_world_work_count(world));
            galsim_world_step_days(world, 30);
            galsim_world_step_days(resumed, 30);
            EXPECT(galsim_world_state_hash(resumed) == galsim_world_state_hash(world));
            EXPECT(same_people(world, resumed));
            galsim_world_destroy(resumed);
        }
        free(save);
    }

    galsim_world_destroy(world);
    if (failures != 0) {
        fprintf(stderr, "%d failures\n", failures);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
