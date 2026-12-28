/*
 * Uses the public C interface from plain C (C11, no C++), the way a foreign
 * front-end or language binding would. It proves that c_api.h is valid C, that
 * its structs have the same layout everywhere, and that the main calls work end
 * to end: found a castro, simulate, read people, names and events, save, load
 * and continue identically. Exit code 0 on success; each failure is printed.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "galsim/c_api.h"
#include "galsim/c_game.h"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

/* The layout is part of the interface: a front-end may mirror these structs. */
_Static_assert(sizeof(galsim_date) == 8, "galsim_date layout changed");
_Static_assert(sizeof(galsim_event) == 32, "galsim_event layout changed");
_Static_assert(offsetof(galsim_event, kind) == 16, "galsim_event layout changed");
_Static_assert(sizeof(galsim_person) == 32, "galsim_person layout changed");
_Static_assert(offsetof(galsim_person, id) == 16, "galsim_person layout changed");
_Static_assert(offsetof(galsim_person, sex) == 28, "galsim_person layout changed");
_Static_assert(sizeof(galsim_order) == 48, "galsim_order layout changed");
_Static_assert(offsetof(galsim_order, kind) == 40, "galsim_order layout changed");
_Static_assert(sizeof(galsim_order_info) == 72, "galsim_order_info layout changed");
_Static_assert(offsetof(galsim_order_info, id) == 56, "galsim_order_info layout changed");
_Static_assert(sizeof(galsim_vote) == 40, "galsim_vote layout changed");
_Static_assert(offsetof(galsim_vote, house) == 16, "galsim_vote layout changed");
_Static_assert(offsetof(galsim_vote, reason) == 32, "galsim_vote layout changed");
_Static_assert(sizeof(galsim_probe) == 64, "galsim_probe layout changed");
_Static_assert(offsetof(galsim_probe, reason) == 48, "galsim_probe layout changed");
_Static_assert(offsetof(galsim_probe, outcome) == 56, "galsim_probe layout changed");
_Static_assert(sizeof(galsim_agenda_entry) == 24, "galsim_agenda_entry layout changed");
_Static_assert(offsetof(galsim_agenda_entry, minutes) == 20, "galsim_agenda_entry layout changed");
_Static_assert(sizeof(galsim_weather) == 16, "galsim_weather layout changed");
_Static_assert(offsetof(galsim_weather, frost) == 4, "galsim_weather layout changed");
_Static_assert(offsetof(galsim_weather, streak) == 8, "galsim_weather layout changed");
_Static_assert(offsetof(galsim_weather, dry_run) == 12, "galsim_weather layout changed");
/* Blocks 1 and 2 of the Unreal demo (ADR 0045): no padding, fixed layout. */
_Static_assert(sizeof(galsim_day) == 32, "galsim_day layout changed");
_Static_assert(offsetof(galsim_day, slot_minutes) == 16, "galsim_day layout changed");
_Static_assert(offsetof(galsim_day, month) == 28, "galsim_day layout changed");
_Static_assert(sizeof(galsim_castro) == 40, "galsim_castro layout changed");
_Static_assert(offsetof(galsim_castro, settlement) == 16, "galsim_castro layout changed");
_Static_assert(offsetof(galsim_castro, zones_on) == 32, "galsim_castro layout changed");
_Static_assert(sizeof(galsim_house) == 56, "galsim_house layout changed");
_Static_assert(offsetof(galsim_house, heads_x100) == 8, "galsim_house layout changed");
_Static_assert(offsetof(galsim_house, sown_m2) == 24, "galsim_house layout changed");
_Static_assert(offsetof(galsim_house, house) == 44, "galsim_house layout changed");
_Static_assert(offsetof(galsim_house, hearth) == 52, "galsim_house layout changed");
_Static_assert(sizeof(galsim_mountain_node) == 32, "galsim_mountain_node layout changed");
_Static_assert(offsetof(galsim_mountain_node, kind) == 20, "galsim_mountain_node layout changed");
_Static_assert(offsetof(galsim_mountain_node, reserved) == 28, "galsim_mountain_node layout changed");
_Static_assert(sizeof(galsim_person_state) == 44, "galsim_person_state layout changed");
_Static_assert(sizeof(galsim_theft_case) == 32, "galsim_theft_case layout changed");
_Static_assert(sizeof(galsim_handover) == 16, "galsim_handover layout changed");
_Static_assert(sizeof(galsim_plea_meeting) == 20, "galsim_plea_meeting layout changed");
_Static_assert(sizeof(galsim_head_vote) == 12, "galsim_head_vote layout changed");
_Static_assert(offsetof(galsim_theft_case, number) == 8, "galsim_theft_case layout changed");
_Static_assert(offsetof(galsim_theft_case, dawn) == 16, "galsim_theft_case layout changed");
_Static_assert(offsetof(galsim_theft_case, heads) == 24, "galsim_theft_case layout changed");
_Static_assert(offsetof(galsim_theft_case, reserved) == 28, "galsim_theft_case layout changed");
_Static_assert(offsetof(galsim_person_state, minder) == 4, "galsim_person_state layout changed");
_Static_assert(offsetof(galsim_person_state, has_needs) == 28, "galsim_person_state layout changed");
_Static_assert(offsetof(galsim_person_state, site) == 40, "galsim_person_state layout changed");
/* Block 3 (galsim/c_game.h; ADR 0045, P1034). */
_Static_assert(sizeof(galsim_report) == 64, "galsim_report layout changed");
_Static_assert(offsetof(galsim_report, number) == 16, "galsim_report layout changed");
_Static_assert(offsetof(galsim_report, lines) == 24, "galsim_report layout changed");
_Static_assert(offsetof(galsim_report, hidden) == 56, "galsim_report layout changed");
_Static_assert(sizeof(galsim_line) == 16, "galsim_line layout changed");
_Static_assert(offsetof(galsim_line, flags) == 8, "galsim_line layout changed");
/* Decision 0102 (the Cronica). */
_Static_assert(sizeof(galsim_news) == 40, "galsim_news layout changed");
_Static_assert(offsetof(galsim_news, flags) == 16, "galsim_news layout changed");
_Static_assert(offsetof(galsim_news, site) == 32, "galsim_news layout changed");
_Static_assert(offsetof(galsim_news, houses) == 36, "galsim_news layout changed");
_Static_assert(sizeof(galsim_warning) == 24, "galsim_warning layout changed");
_Static_assert(offsetof(galsim_warning, who) == 8, "galsim_warning layout changed");
_Static_assert(offsetof(galsim_warning, cause) == 16, "galsim_warning layout changed");
_Static_assert(offsetof(galsim_warning, detail) == 20, "galsim_warning layout changed");
/* Block 4 (El comun). */
_Static_assert(sizeof(galsim_command) == 16, "galsim_command layout changed");
_Static_assert(offsetof(galsim_command, rival) == 12, "galsim_command layout changed");
_Static_assert(sizeof(galsim_larder_house) == 24, "galsim_larder_house layout changed");
_Static_assert(offsetof(galsim_larder_house, light) == 8, "galsim_larder_house layout changed");
_Static_assert(sizeof(galsim_proposal) == 24, "galsim_proposal layout changed");
_Static_assert(offsetof(galsim_proposal, next_assembly) == 16, "galsim_proposal layout changed");
/* Block 4, the larder v2 (D5; despensa-v2.md §3-§5): fixed sizes, no padding. */
_Static_assert(sizeof(galsim_larder_card) == 64, "galsim_larder_card layout changed");
_Static_assert(offsetof(galsim_larder_card, amount) == 16 && offsetof(galsim_larder_card, houses) == 40,
               "galsim_larder_card layout changed");
_Static_assert(sizeof(galsim_larder_thing) == 72, "galsim_larder_thing layout changed");
_Static_assert(offsetof(galsim_larder_thing, line) == 16 && offsetof(galsim_larder_thing, houses) == 48,
               "galsim_larder_thing layout changed");
_Static_assert(sizeof(galsim_larder_item) == 72, "galsim_larder_item layout changed");
_Static_assert(offsetof(galsim_larder_item, amount) == 16 && offsetof(galsim_larder_item, line) == 40,
               "galsim_larder_item layout changed");
_Static_assert(sizeof(galsim_larder_bar) == 192, "galsim_larder_bar layout changed");
_Static_assert(offsetof(galsim_larder_bar, amount) == 16 && offsetof(galsim_larder_bar, part) == 48 &&
                   offsetof(galsim_larder_bar, part_hi) == 112 && offsetof(galsim_larder_bar, part_state) == 176 &&
                   offsetof(galsim_larder_bar, part_flags) == 184,
               "galsim_larder_bar layout changed");
_Static_assert(sizeof(galsim_larder_point) == 128, "galsim_larder_point layout changed");
_Static_assert(offsetof(galsim_larder_point, line) == 32 && offsetof(galsim_larder_point, kcal) == 64 &&
                   offsetof(galsim_larder_point, line_kcal) == 72 && offsetof(galsim_larder_point, people) == 112 &&
                   offsetof(galsim_larder_point, state) == 116 && offsetof(galsim_larder_point, wood_days) == 120,
               "galsim_larder_point layout changed");
_Static_assert(sizeof(galsim_larder_count) == 64, "galsim_larder_count layout changed");
_Static_assert(offsetof(galsim_larder_count, people) == 32 && offsetof(galsim_larder_count, castro_state) == 56,
               "galsim_larder_count layout changed");
_Static_assert(sizeof(galsim_larder_pull) == 40, "galsim_larder_pull layout changed");
_Static_assert(offsetof(galsim_larder_pull, from_day) == 8, "galsim_larder_pull layout changed");
_Static_assert(sizeof(galsim_larder_projection) == 1016, "galsim_larder_projection layout changed");
_Static_assert(offsetof(galsim_larder_projection, hi) == 248 && offsetof(galsim_larder_projection, line_kcal) == 968 &&
                   offsetof(galsim_larder_projection, state_lo) == 1000,
               "galsim_larder_projection layout changed");
/* Block 5 (Una vida). */
_Static_assert(sizeof(galsim_life) == 56, "galsim_life layout changed");
_Static_assert(offsetof(galsim_life, person) == 8 && offsetof(galsim_life, thefts) == 52, "galsim_life layout changed");
_Static_assert(sizeof(galsim_approach) == 24 && offsetof(galsim_approach, answers) == 20, "galsim_approach layout changed");
_Static_assert(sizeof(galsim_talk) == 24 && offsetof(galsim_talk, flags) == 20, "galsim_talk layout changed");
_Static_assert(sizeof(galsim_view) == 72, "galsim_view layout changed");
_Static_assert(offsetof(galsim_view, slot) == 24 && offsetof(galsim_view, lines) == 28 && offsetof(galsim_view, cut) == 56,
               "galsim_view layout changed");
/* Colocar (P1480-P1489). */
_Static_assert(sizeof(galsim_crop) == 8 && offsetof(galsim_crop, harvest_day) == 4, "galsim_crop layout changed");
_Static_assert(sizeof(galsim_zone) == 12 && offsetof(galsim_zone, kind) == 8 && offsetof(galsim_zone, stopped) == 11,
               "galsim_zone layout changed");
_Static_assert(sizeof(galsim_site) == 24, "galsim_site layout changed");
_Static_assert(offsetof(galsim_site, x_dm) == 4 && offsetof(galsim_site, diameter_dm) == 12 && offsetof(galsim_site, free) == 16 &&
                   offsetof(galsim_site, rank) == 19 && offsetof(galsim_site, chosen_by) == 20,
               "galsim_site layout changed");
/* The decision cards (ADR 0099). */
_Static_assert(sizeof(galsim_card_option) == 4 && offsetof(galsim_card_option, reason) == 2, "galsim_card_option layout changed");
_Static_assert(sizeof(galsim_card) == 40 && offsetof(galsim_card, subject) == 8 && offsetof(galsim_card, source) == 12 &&
                   offsetof(galsim_card, options) == 15 && offsetof(galsim_card, chips) == 16 && offsetof(galsim_card, chip_icon) == 17 &&
                   offsetof(galsim_card, reserved) == 20 && offsetof(galsim_card, option) == 24,
               "galsim_card layout changed");
_Static_assert(sizeof(galsim_todo) == 16 && offsetof(galsim_todo, icon) == 8, "galsim_todo layout changed");

static int failures = 0;

static void expect(int ok, const char* text, int line) {
    if (!ok) {
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, line, text);
        ++failures;
    }
}
#define EXPECT(condition) expect((condition) ? 1 : 0, #condition, __LINE__)

#define DAYS_PER_YEAR INT64_C(365)
#define FOUNDERS UINT32_C(60)

int main(void) {
    char error[256] = "";
    galsim_world* world;
    galsim_world* resumed;
    uint8_t* save;
    size_t save_size;
    uint32_t id;
    uint64_t people;
    uint64_t named = 0;
    galsim_person person;
    galsim_event event;
    galsim_date date;
    galsim_order order;
    galsim_order_info info;
    uint32_t marker;
    uint32_t unknown;
    uint32_t living = 0;
    uint32_t slot;
    galsim_agenda_entry entry;
    galsim_agenda_entry planned[GALSIM_AGENDA_SLOTS];
    galsim_weather weather;
    galsim_weather weather_resumed;
    galsim_world* bare;

    EXPECT(galsim_api_version() == GALSIM_API_VERSION);

    /* A world without the castro systems has no weather. */
    memset(&weather, 0xAB, sizeof weather);
    bare = galsim_world_create(1u, -299);
    EXPECT(bare != NULL);
    EXPECT(galsim_world_weather(bare, 0u, &weather) == 0);
    EXPECT(weather.reserved == 0xABu); /* untouched */
    {
        /* Blocks 1 and 2 in a bare world: the day only; nothing else, nothing written. */
        galsim_day day;
        galsim_castro castro;
        galsim_person_state state;
        uint8_t levels[4] = {7u, 7u, 7u, 7u};
        char label[32];
        memset(&castro, 0xAB, sizeof castro);
        memset(&state, 0xAB, sizeof state);
        EXPECT(galsim_world_day(bare, &day) == 1);
        EXPECT(day.year == -299 && day.day_of_year == 0 && day.month == 0u && day.day_of_month == 1u);
        EXPECT(day.season == GALSIM_SEASON_WINTER && day.slot_minutes[0] == 0u);
        EXPECT(galsim_world_day(NULL, &day) == 0 && galsim_world_day(bare, NULL) == 0);
        EXPECT(galsim_world_castro(bare, 1u, &castro) == 0 && castro.reserved[0] == 0xABu);
        EXPECT(galsim_world_houses(bare, 1u, NULL, 0u) == 0u);
        EXPECT(galsim_world_mountain(bare, NULL, 0u) == 0u);
        EXPECT(galsim_world_work_tasks(bare, 1u, NULL, 0u) == 0u);
        EXPECT(galsim_world_work_task_label(bare, 0u, 0u, label, sizeof label) == 0u);
        EXPECT(galsim_world_site_count(bare) == 0u && galsim_world_site_label(bare, 0u, label, sizeof label) == 0u);
        EXPECT(galsim_world_person_state(bare, 1u, &state) == 0 && state.reserved[0] == 0xABu);
        EXPECT(galsim_world_person_skills(bare, 1u, levels, 4u) == 0u && levels[0] == 7u);
        EXPECT(galsim_world_skill_label(bare, 0u, label, sizeof label) == 0u);
        EXPECT(galsim_world_theft_cases(bare, NULL, 0u) == 0u); /* no neighbours: no thefts (ADR 0063 §21.22) */
        EXPECT(galsim_world_handovers(bare, NULL, 0u) == 0u); /* P1832: nothing passed between houses */
        EXPECT(galsim_world_plea_meetings(bare, NULL, 0u) == 0u); /* ADR 0104: no dispute spoken in */
        EXPECT(galsim_world_assembly_day(NULL, NULL, 0u, NULL) == 0); /* P1830 */
    }
    galsim_world_destroy(bare);

    /* 300 BCE is astronomical year -299. */
    world = galsim_world_create_castro(42u, -299, FOUNDERS, GALSIM_DATA_DIR, error, sizeof error);
    if (world == NULL) {
        fprintf(stderr, "cannot create the castro: %s\n", error);
        return EXIT_FAILURE;
    }
    EXPECT(galsim_world_person_count(world) == FOUNDERS);

    galsim_world_step_days(world, 10 * DAYS_PER_YEAR);
    date = galsim_world_date(world);
    EXPECT(date.year == -289);
    EXPECT(date.day_of_year == 0);
    EXPECT(galsim_world_days_elapsed(world) == 10 * DAYS_PER_YEAR);

    people = galsim_world_person_count(world);
    EXPECT(people > FOUNDERS);
    EXPECT(galsim_world_living_count(world) <= people);
    for (id = 1; id <= people; ++id) {
        char name[64];
        size_t length;
        EXPECT(galsim_world_person(world, id, &person) == 1);
        EXPECT(person.id == id);
        EXPECT(person.sex <= 1);
        EXPECT(person.birth_day < person.death_day);
        length = galsim_world_person_name(world, id, name, sizeof name);
        if (length > 0 && length < sizeof name) {
            EXPECT(strlen(name) == length);
            ++named;
        }
        EXPECT(galsim_world_person_home(world, id) == 1u);
    }
    EXPECT(named == people);
    EXPECT(galsim_world_settlement_count(world) == 1u);
    {
        char settlement[64];
        EXPECT(galsim_world_settlement_name(world, 1u, settlement, sizeof settlement) == 6u);
        EXPECT(strcmp(settlement, "Castro") == 0);
    }
    EXPECT(galsim_world_person(world, 0, &person) == 0);

    EXPECT(galsim_world_event_count(world) > 0);
    EXPECT(galsim_world_event(world, 0, &event) == 1);
    EXPECT(galsim_world_event(world, galsim_world_event_count(world), &event) == 0);

    /* The daily agenda: off in a castro until switched on, then a plan for
     * every slot of a living person, with labels for its codes. */
    for (id = 1; id <= people && living == 0; ++id) {
        if (galsim_world_person(world, id, &person) == 1 && person.death_day == INT64_MAX) living = id;
    }
    EXPECT(living != 0u);
    EXPECT(galsim_world_agenda(world, living, GALSIM_SLOT_MORNING, &entry) == 0);
    EXPECT(galsim_world_set_agenda(world, 1) == 1);
    for (slot = 0; slot < GALSIM_AGENDA_SLOTS; ++slot) {
        char label[32];
        EXPECT(galsim_world_agenda(world, living, slot, &planned[slot]) == 1);
        EXPECT(planned[slot].person == living);
        EXPECT(planned[slot].slot == slot);
        EXPECT(planned[slot].minutes == (slot == GALSIM_SLOT_EVENING ? 180u : 240u)); /* 1 January */
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_ACTIVITY, planned[slot].activity, label,
                                         sizeof label) > 0);
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_PLACE, planned[slot].place, label,
                                         sizeof label) > 0);
    }
    EXPECT(galsim_world_agenda(world, living, GALSIM_AGENDA_SLOTS, &entry) == 0);
    EXPECT(galsim_world_agenda(world, 0u, GALSIM_SLOT_MORNING, &entry) == 0);
    {
        char label[32];
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_ACTIVITY, GALSIM_ACTIVITY_REST, label,
                                         sizeof label) == 9u);
        EXPECT(strcmp(label, "descansar") == 0);
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_SLOT, GALSIM_SLOT_EVENING, label,
                                         sizeof label) == 6u);
        EXPECT(strcmp(label, "velada") == 0);
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_PLACE, 255u, label, sizeof label) == 0);
        /* The names, in the text's words (UTF-8: «Río y fuente» is 14 bytes for 13 letters). */
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_ACTIVITY_NAME, GALSIM_ACTIVITY_REST, label,
                                         sizeof label) == 9u);
        EXPECT(strcmp(label, "Descansar") == 0);
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_SLOT_NAME, GALSIM_SLOT_EVENING, label,
                                         sizeof label) == 6u);
        EXPECT(strcmp(label, "Velada") == 0);
        EXPECT(galsim_world_agenda_label(world, GALSIM_AGENDA_LABEL_PLACE_NAME, 255u, label, sizeof label) == 0);
        EXPECT(galsim_world_agenda_label(world, 6u, 0u, label, sizeof label) == 0);
    }

    /* The assembly: a read-only probe of rationing (option b) at the next
     * assembly, the spring one. */
    {
        galsim_order proposal;
        galsim_probe probe;
        galsim_vote votes[64];
        char phrase[128];
        const uint64_t hash = galsim_world_state_hash(world);
        const int64_t assembly = galsim_world_next_assembly_day(world);
        EXPECT(assembly > galsim_world_days_elapsed(world) && assembly <= galsim_world_days_elapsed(world) + 90);
        memset(&proposal, 0, sizeof proposal);
        proposal.day = assembly;
        proposal.kind = 102u; /* rationing until the harvest */
        proposal.target = 1u;
        proposal.params[0] = 90;
        EXPECT(galsim_world_probe_order(world, &proposal, &probe, votes, 64u) == 1);
        EXPECT(probe.outcome != GALSIM_OUTCOME_NONE);
        EXPECT(probe.vote_count > 0u && probe.vote_count <= 64u);
        EXPECT(votes[0].head != 0u && votes[0].trust >= 0 && votes[0].trust <= 100);
        EXPECT(galsim_world_assembly_phrase(world, votes[0].reason[0], votes[0].which[0], votes[0].sign[0], phrase,
                                            sizeof phrase) > 0);
        EXPECT(galsim_world_state_hash(world) == hash); /* a probe changes nothing */
        proposal.params[0] = 91; /* not an option of the catalogue */
        EXPECT(galsim_world_probe_order(world, &proposal, &probe, NULL, 0u) == 1);
        EXPECT(probe.reason == 3u && probe.outcome == GALSIM_OUTCOME_NONE);
        proposal.kind = GALSIM_ORDER_KIND_MARKER;
        EXPECT(galsim_world_probe_order(world, &proposal, &probe, NULL, 0u) == 0);
    }

    /* Two orders still pending when the game is saved: a marker, applied on
     * its day, and a kind no system handles, rejected on its day. */
    memset(&order, 0, sizeof order);
    order.day = galsim_world_days_elapsed(world);
    order.kind = GALSIM_ORDER_KIND_MARKER;
    EXPECT(galsim_world_submit_order(world, &order) == 0u); /* today is too late */
    order.day += 30;
    order.params[0] = 7;
    marker = galsim_world_submit_order(world, &order);
    EXPECT(marker == 1u);
    order.kind = 999u;
    order.day += 10;
    unknown = galsim_world_submit_order(world, &order);
    EXPECT(unknown == 2u);
    EXPECT(galsim_world_order_count(world) == 2u);
    EXPECT(galsim_world_order(world, marker, &info) == 1);
    EXPECT(info.status == GALSIM_ORDER_PENDING);
    EXPECT(info.order.params[0] == 7);

    /* Save, restore into a castro world without founders, continue in step. */
    save_size = galsim_world_save(world, NULL, 0);
    EXPECT(save_size > 0);
    save = (uint8_t*)malloc(save_size);
    if (save == NULL) {
        galsim_world_destroy(world);
        return EXIT_FAILURE;
    }
    EXPECT(galsim_world_save(world, save, save_size) == save_size);
    resumed = galsim_world_create_castro(42u, -299, 0, GALSIM_DATA_DIR, NULL, 0);
    EXPECT(resumed != NULL);
    if (resumed != NULL) {
        EXPECT(galsim_world_load(resumed, save, save_size) == 1);
        EXPECT(galsim_world_load(resumed, save, save_size / 2) == 0);
        /* The weather is derived: the loaded world gives the same today and tomorrow. */
        for (slot = 0; slot < 2u; ++slot) {
            memset(&weather, 0, sizeof weather);
            memset(&weather_resumed, 0xFF, sizeof weather_resumed);
            EXPECT(galsim_world_weather(world, slot, &weather) == 1);
            EXPECT(galsim_world_weather(resumed, slot, &weather_resumed) == 1);
            EXPECT(memcmp(&weather, &weather_resumed, sizeof weather) == 0);
            EXPECT(weather.reserved == 0u && weather.rain[GALSIM_PERIOD_NIGHT] <= GALSIM_RAIN_STORM);
        }
        EXPECT(galsim_world_weather(world, 2u, &weather) == 0);
        EXPECT(galsim_world_weather(world, 0u, NULL) == 0);
        for (slot = 0; slot < GALSIM_AGENDA_SLOTS; ++slot) {
            EXPECT(galsim_world_agenda(resumed, living, slot, &entry) == 1);
            EXPECT(entry.activity == planned[slot].activity && entry.place == planned[slot].place &&
                   entry.secondary == planned[slot].secondary);
        }
        galsim_world_step_days(world, 5 * DAYS_PER_YEAR);
        galsim_world_step_days(resumed, 5 * DAYS_PER_YEAR);
        EXPECT(galsim_world_state_hash(resumed) == galsim_world_state_hash(world));
        EXPECT(galsim_world_order(resumed, marker, &info) == 1);
        EXPECT(info.status == GALSIM_ORDER_APPLIED);
        EXPECT(galsim_world_order(resumed, unknown, &info) == 1);
        EXPECT(info.status == GALSIM_ORDER_REJECTED);
        EXPECT(info.reason == 1u);
        EXPECT(galsim_world_order(resumed, 3u, &info) == 0);
        EXPECT(galsim_world_cancel_order(resumed, marker) == 0); /* already applied */
        galsim_world_destroy(resumed);
    }
    free(save);
    galsim_world_destroy(world);

    /* NULL handles are safe. */
    EXPECT(galsim_world_person_count(NULL) == 0);
    EXPECT(galsim_world_person_name(NULL, 1, NULL, 0) == 0);
    EXPECT(galsim_world_settlement_count(NULL) == 0u);
    EXPECT(galsim_world_person_home(NULL, 1u) == 0u);
    EXPECT(galsim_world_submit_order(NULL, &order) == 0u);
    EXPECT(galsim_world_order_count(NULL) == 0u);
    EXPECT(galsim_world_agenda(NULL, 1u, 0u, &entry) == 0);
    EXPECT(galsim_world_set_agenda(NULL, 1) == 0);
    EXPECT(galsim_world_agenda_label(NULL, 0u, 0u, NULL, 0) == 0);
    EXPECT(galsim_world_next_assembly_day(NULL) == -1);
    EXPECT(galsim_world_probe_order(NULL, &order, NULL, NULL, 0u) == 0);
    EXPECT(galsim_world_assembly_phrase(NULL, 0u, 0, 1, NULL, 0) == 0);
    EXPECT(galsim_world_weather(NULL, 0u, &weather) == 0);
    galsim_world_destroy(NULL);

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("c_api_smoke: ok");
    return EXIT_SUCCESS;
}
