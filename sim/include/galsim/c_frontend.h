/*
 * Front-end helpers over the C interface (ADR 0045): plain C11, header-only and
 * also valid C++, so that the Unreal layer (game/Plugins/GalSim) and the ctest
 * `c_frontend_sequence` (sim/tests/c_frontend_sequence.c) make exactly the same
 * calls in the same order. Only c_api.h is used; nothing here is part of the
 * stable boundary (it may change with the front-end).
 *
 * The sequence of a front-end:
 *   1. galsim_fe_start: check the API version and create the founding
 *      (Alto do Castro and the group that founds Castrolandín) with the
 *      systems galsim_texto plays (GALSIM_GAME_TEXT, P1034).
 *   2. Each simulated day: galsim_world_step_days(world, 1), then read the
 *      date, every person of the player's castro (galsim_fe_read_person and
 *      galsim_world_person_state, then galsim_world_person_skills) and every
 *      work (galsim_world_work).
 *      Then the weather of today and tomorrow (galsim_fe_read_weather).
 *      Then block 1 (demo-unreal.md 5.1): the day and the castro
 *      (galsim_fe_read_castro), the houses (galsim_fe_house_count, then
 *      galsim_world_houses into that many) and the mountain (the same with
 *      galsim_fe_node_count and galsim_world_mountain).
 *      After the thefts, galsim_fe_read_handovers, galsim_fe_read_pleas and
 *      galsim_fe_read_assembly (P1832, P1840, P1830).
 *   With block 3 (galsim/c_game.h; ADR 0045, P1034) the front-end holds the
 *   game of galsim_texto instead of a bare world: galsim_fe_start_game, then
 *   each day galsim_fe_step_game («dia»: the day and its report), the report
 *   (galsim_game_report and galsim_game_report_line, part by part) and the
 *   warnings of the day (galsim_game_warning_count, galsim_game_warning and
 *   galsim_game_warning_text); then all of step 2 on galsim_game_world.
 *   The ctest `c_game_sequence` makes the same calls.
 *   With block 5 (Una vida) the game is galsim_fe_start_life and the time moves
 *   with the player's commands (galsim_game_execute: «elegir», «seguir»,
 *   «dormir»...), not with «dia»; after each one, the reads of
 *   galsim_fe_life_view_number below.
 *   With the larder panel open (despensa v2, D5; El comun), each day after the
 *   sheets: for each category, galsim_game_larder_card, then
 *   galsim_game_larder_items, and (food, seed, herd) galsim_game_larder_bars,
 *   galsim_game_larder_counts (daily, weekly) and galsim_game_larder_pulls (30,
 *   91, 365 days), each with its words (galsim_game_larder_text); then the
 *   castro's galsim_game_larder_series (daily, weekly) and
 *   galsim_game_larder_projection, the same of the watched house, and the
 *   words of the states. c_game_sequence reads it so (read_larder_as_worker).
 *   3. Within the day the front-end owns the clock: galsim_fe_slot_at turns a
 *      fraction of the day into the agenda slot to show, and galsim_fe_bed_state
 *      the weather of that period into the sound bed (sonido.md 17.3).
 */
#ifndef GALSIM_C_FRONTEND_H
#define GALSIM_C_FRONTEND_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "galsim/c_api.h"
#include "galsim/c_game.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The starting situation of the prototype (ADR 0009, 0010; provisional sizes
 * of round 5): 300 BCE, 70 people in Alto do Castro, 28 of them leave. */
#define GALSIM_FE_START_YEAR (-299)
#define GALSIM_FE_MOTHER_SIZE 70u
#define GALSIM_FE_GROUP_SIZE 28u
/* galsim_world_create_founding: settlement 1 is Alto do Castro, 2 Castrolandín. */
#define GALSIM_FE_MOTHER_SETTLEMENT 1u
#define GALSIM_FE_PLAYER_SETTLEMENT 2u
#define GALSIM_FE_DAYS_PER_YEAR 365

/* What a front-end shows of a living person on the last day simulated. */
typedef struct galsim_fe_person {
    int64_t birth_day;
    uint32_t id;
    uint32_t settlement;
    uint32_t household; /* lowest member id of the house; 0 if not known */
    uint32_t housing;   /* GALSIM_HOUSING_... */
    uint32_t sleeps_in; /* work id; 0 none */
    uint32_t activity[GALSIM_AGENDA_SLOTS];
    uint32_t place[GALSIM_AGENDA_SLOTS];
    uint32_t work[GALSIM_AGENDA_SLOTS]; /* work built on in the slot; 0 none */
    uint32_t minutes[GALSIM_AGENDA_SLOTS];
    int32_t age_years;
    uint8_t sex; /* 0 female, 1 male */
    uint8_t has_agenda;
    uint8_t reserved[2];
    uint32_t at_house[GALSIM_AGENDA_SLOTS]; /* when at home, the house she is in (galsim_world_slot_house); 0 not at home */
} galsim_fe_person;

/* Checks the version of the library linked against this header and creates the
 * founding world. Returns NULL with the reason in `error` on failure. */
/* Block 3: checks the version and creates the game of galsim_texto with the
 * systems of `flags` (GALSIM_GAME_...), with its welcome written (and its first
 * report in El comun; the cards of «¿Quién eres?» in Una vida). NULL with the
 * reason in `error` on failure. */
static inline galsim_game* galsim_fe_start_game_flags(uint64_t seed, uint32_t flags, const char* data_dir, char* error,
                                                      size_t error_capacity) {
    galsim_game* game;
    if (galsim_api_version() != GALSIM_API_VERSION) {
        if (error != NULL && error_capacity > 0) {
            const char* message = "galsim: the library and c_api.h are of different versions";
            size_t n = 0;
            while (message[n] != '\0' && n + 1 < error_capacity) {
                error[n] = message[n];
                ++n;
            }
            error[n] = '\0';
        }
        return NULL;
    }
    game = galsim_game_create(seed, flags, data_dir, error, error_capacity);
    if (game != NULL) galsim_game_intro(game);
    return game;
}

/* Block 3: the game of galsim_texto (GALSIM_GAME_TEXT). */
static inline galsim_game* galsim_fe_start_game(uint64_t seed, const char* data_dir, char* error, size_t error_capacity) {
    return galsim_fe_start_game_flags(seed, GALSIM_GAME_TEXT, data_dir, error, error_capacity);
}

/* Block 5: galsim_texto --modo vida (GALSIM_GAME_TEXT | GALSIM_GAME_LIFE). */
static inline galsim_game* galsim_fe_start_life(uint64_t seed, const char* data_dir, char* error, size_t error_capacity) {
    return galsim_fe_start_game_flags(seed, GALSIM_GAME_TEXT | GALSIM_GAME_LIFE, data_dir, error, error_capacity);
}

/* Block 5: after each command of Una vida, what the front-end reads (the same
 * calls as FGalSimWorker::PublishLife and c_game_sequence): galsim_game_life;
 * while choosing, each card (galsim_game_life_card and its text); else the
 * view part by part (galsim_game_view, galsim_game_view_line), each approach
 * of the slot with its line, each chat heard with its words and the words of
 * its open answers, and blocks 1 and 2 of the day lived on
 * galsim_game_life_world. Returns the number of the view (0 if none yet). */
static inline uint64_t galsim_fe_life_view_number(const galsim_game* game) {
    galsim_view view;
    memset(&view, 0, sizeof view);
    return galsim_game_view(game, &view) != 0 ? view.number : 0u;
}

/* Block 3: one day, as a player of galsim_texto who types «dia» (the day and
 * its report; at most one day, also on the eve of an assembly or a theft).
 * Returns 1 if a day was lived. */
static inline int galsim_fe_step_game(galsim_game* game) {
    int64_t before;
    if (game == NULL) return 0;
    before = galsim_world_days_elapsed(galsim_game_world(game));
    if (galsim_game_execute(game, "dia") != 1) return 0;
    return galsim_world_days_elapsed(galsim_game_world(game)) == before + 1 ? 1 : 0;
}

static inline galsim_world* galsim_fe_start(uint64_t seed, const char* data_dir, char* error, size_t error_capacity) {
    if (galsim_api_version() != GALSIM_API_VERSION) {
        if (error != NULL && error_capacity > 0) {
            const char* message = "galsim: the library and c_api.h are of different versions";
            size_t n = 0;
            while (message[n] != '\0' && n + 1 < error_capacity) {
                error[n] = message[n];
                ++n;
            }
            error[n] = '\0';
        }
        return NULL;
    }
    return galsim_world_create_game(seed, GALSIM_FE_START_YEAR, GALSIM_FE_MOTHER_SIZE, GALSIM_FE_GROUP_SIZE,
                                    GALSIM_GAME_TEXT, data_dir, error, error_capacity);
}

/* Reads person `id` if alive and living in `settlement` (0 = any): returns 1 and
 * fills `out`; otherwise returns 0 and leaves `out` untouched. */
static inline int galsim_fe_read_person(const galsim_world* world, uint32_t id, uint32_t settlement,
                                        galsim_fe_person* out) {
    galsim_person person;
    galsim_fe_person result;
    uint32_t slot;
    uint32_t home;
    memset(&person, 0, sizeof person);
    memset(&result, 0, sizeof result);
    if (world == NULL || out == NULL || galsim_world_person(world, id, &person) == 0) return 0;
    if (person.death_day != INT64_MAX) return 0;
    home = galsim_world_person_home(world, id);
    if (settlement != 0u && home != settlement) return 0;
    result.birth_day = person.birth_day;
    result.id = id;
    result.settlement = home;
    result.household = galsim_world_household(world, id);
    result.sleeps_in = 0u;
    result.housing = galsim_world_person_housing(world, id, &result.sleeps_in);
    result.age_years = (int32_t)((galsim_world_days_elapsed(world) - person.birth_day) / GALSIM_FE_DAYS_PER_YEAR);
    result.sex = person.sex;
    for (slot = 0u; slot < GALSIM_AGENDA_SLOTS; ++slot) {
        galsim_agenda_entry entry;
        memset(&entry, 0, sizeof entry);
        result.activity[slot] = GALSIM_ACTIVITY_REST;
        result.place[slot] = GALSIM_PLACE_HOME;
        result.minutes[slot] = 0u;
        if (galsim_world_agenda(world, id, slot, &entry) != 0) {
            result.activity[slot] = entry.activity;
            result.place[slot] = entry.place;
            result.minutes[slot] = entry.minutes;
            result.has_agenda = 1u;
        }
        result.work[slot] = galsim_world_person_work_today(world, id, slot);
        result.at_house[slot] = galsim_world_slot_house(world, id, slot);
    }
    memcpy(out, &result, sizeof result);
    return 1;
}

/* The slot shown at `day_permille` (0..999) of the day, with the slot lengths
 * of a person read today (the same for everyone in a month). Without an agenda
 * the day is split in three equal parts. */
static inline uint32_t galsim_fe_slot_at(const galsim_fe_person* person, uint32_t day_permille) {
    uint32_t total = 0u;
    uint32_t slot;
    uint32_t at;
    uint32_t sum = 0u;
    if (day_permille > 999u) day_permille = 999u;
    if (person == NULL || person->has_agenda == 0u) return day_permille * GALSIM_AGENDA_SLOTS / 1000u;
    for (slot = 0u; slot < GALSIM_AGENDA_SLOTS; ++slot) total += person->minutes[slot];
    if (total == 0u) return day_permille * GALSIM_AGENDA_SLOTS / 1000u;
    at = day_permille * total / 1000u;
    for (slot = 0u; slot < GALSIM_AGENDA_SLOTS; ++slot) {
        sum += person->minutes[slot];
        if (at < sum) return slot;
    }
    return GALSIM_AGENDA_SLOTS - 1u;
}

/* Today's and tomorrow's weather (galsim_world_weather, days 0 and 1). Returns
 * 1 and fills both; returns 0 and leaves them untouched when the world has no
 * weather (or a NULL argument). */
static inline int galsim_fe_read_weather(const galsim_world* world, galsim_weather* today, galsim_weather* tomorrow) {
    galsim_weather first;
    galsim_weather second;
    memset(&first, 0, sizeof first);
    memset(&second, 0, sizeof second);
    if (today == NULL || tomorrow == NULL) return 0;
    if (galsim_world_weather(world, 0u, &first) == 0 || galsim_world_weather(world, 1u, &second) == 0) return 0;
    memcpy(today, &first, sizeof first);
    memcpy(tomorrow, &second, sizeof second);
    return 1;
}

/* Block 1: the day and the player's castro. Returns 1 and fills both; returns
 * 0 and leaves them untouched when the castro has neither the zones nor the
 * mountain (or a NULL argument). */
static inline int galsim_fe_read_castro(const galsim_world* world, galsim_day* day, galsim_castro* castro) {
    galsim_day d;
    galsim_castro c;
    memset(&d, 0, sizeof d);
    memset(&c, 0, sizeof c);
    if (day == NULL || castro == NULL) return 0;
    if (galsim_world_day(world, &d) == 0 || galsim_world_castro(world, GALSIM_FE_PLAYER_SETTLEMENT, &c) == 0) return 0;
    memcpy(day, &d, sizeof d);
    memcpy(castro, &c, sizeof c);
    return 1;
}

/* How many houses and mountain nodes the player's castro has today (the size
 * to give galsim_world_houses and galsim_world_mountain). */
static inline uint32_t galsim_fe_house_count(const galsim_world* world) {
    return galsim_world_houses(world, GALSIM_FE_PLAYER_SETTLEMENT, NULL, 0u);
}
static inline uint32_t galsim_fe_node_count(const galsim_world* world) { return galsim_world_mountain(world, NULL, 0u); }

/* P1832 and P1830 (dominar-el-castro.md §2.1), after the thefts: what passes
 * from one house to another today (up to GALSIM_FE_MAX_HANDOVERS; more are
 * dropped, the scene has three carriers a house at most) and, on an assembly
 * day, the gesture of each head (up to GALSIM_FE_MAX_HOUSES). */
#define GALSIM_FE_MAX_HANDOVERS 32u
#define GALSIM_FE_MAX_HOUSES 64u
static inline uint32_t galsim_fe_read_handovers(const galsim_world* world, galsim_handover* out) {
    const uint32_t n = galsim_world_handovers(world, out, GALSIM_FE_MAX_HANDOVERS);
    return n < GALSIM_FE_MAX_HANDOVERS ? n : GALSIM_FE_MAX_HANDOVERS;
}
/* ADR 0104 (P1840): the meetings of this evening for the disputes the player
 * mediated or settled (up to GALSIM_FE_MAX_PLEAS; more are dropped). */
#define GALSIM_FE_MAX_PLEAS 8u
static inline uint32_t galsim_fe_read_pleas(const galsim_world* world, galsim_plea_meeting* out) {
    const uint32_t n = galsim_world_plea_meetings(world, out, GALSIM_FE_MAX_PLEAS);
    return n < GALSIM_FE_MAX_PLEAS ? n : GALSIM_FE_MAX_PLEAS;
}
static inline int galsim_fe_read_assembly(const galsim_world* world, galsim_head_vote* out, uint32_t* heads) {
    uint32_t n = 0u;
    const int day = galsim_world_assembly_day(world, out, GALSIM_FE_MAX_HOUSES, &n);
    *heads = n < GALSIM_FE_MAX_HOUSES ? n : GALSIM_FE_MAX_HOUSES;
    return day;
}

/* Sound bed of one period of a day (sonido.md 17.3, U1a-2; the same table as
 * BED_GAINS in tools/unreal/sonido_primera.py): dry without wind -> calm; dry
 * with wind -> wind; drizzle or rain, with the wind at half if the day is
 * windy; storm -> rain and wind, windy or not. */
#define GALSIM_FE_BED_CALM 0u
#define GALSIM_FE_BED_WIND 1u
#define GALSIM_FE_BED_DRIZZLE 2u
#define GALSIM_FE_BED_DRIZZLE_WIND 3u
#define GALSIM_FE_BED_RAIN 4u
#define GALSIM_FE_BED_RAIN_WIND 5u
#define GALSIM_FE_BED_STORM 6u
#define GALSIM_FE_BED_STATES 7u

static inline uint32_t galsim_fe_bed_state(const galsim_weather* weather, uint32_t period) {
    uint32_t rain;
    int windy;
    if (weather == NULL) return GALSIM_FE_BED_CALM;
    if (period >= GALSIM_WEATHER_PERIODS) period = GALSIM_PERIOD_NIGHT;
    rain = weather->rain[period];
    windy = weather->wind != 0u;
    if (rain == GALSIM_RAIN_STORM) return GALSIM_FE_BED_STORM;
    if (rain == GALSIM_RAIN_RAIN) return windy ? GALSIM_FE_BED_RAIN_WIND : GALSIM_FE_BED_RAIN;
    if (rain == GALSIM_RAIN_DRIZZLE) return windy ? GALSIM_FE_BED_DRIZZLE_WIND : GALSIM_FE_BED_DRIZZLE;
    return windy ? GALSIM_FE_BED_WIND : GALSIM_FE_BED_CALM;
}

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_FRONTEND_H */
