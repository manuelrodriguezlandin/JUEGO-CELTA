/*
 * The sequence of the Unreal layer (ADR 0045), in plain C11: the same calls of
 * galsim/c_frontend.h and c_api.h that UGalSimSubsystem makes on its worker
 * thread (game/Plugins/GalSim/Source/GalSimRuntime/Private/GalSimSubsystem.cpp),
 * so that the cloud proves the sequence works before Unreal compiles it:
 * found Castrolandín, simulate a year day by day reading every person and every
 * work after each day, the weather of today and tomorrow and blocks 1 and 2
 * of the demo (the day, the castro, the houses, the mountain, each person's
 * state and skills), and save, load and continue identically.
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
_Static_assert(sizeof(galsim_fe_person) == 96, "galsim_fe_person has padding");
_Static_assert(sizeof(galsim_weather) == 16, "galsim_weather has padding");
_Static_assert(sizeof(galsim_day) == 32 && sizeof(galsim_castro) == 40 && sizeof(galsim_house) == 56 &&
                   sizeof(galsim_mountain_node) == 32 && sizeof(galsim_person_state) == 44,
               "blocks 1 and 2 have padding");

static int failures = 0;

static void expect(int ok, const char* text, int line) {
    if (!ok && failures < 20) fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, line, text);
    if (!ok) ++failures;
}
#define EXPECT(condition) expect((condition) ? 1 : 0, #condition, __LINE__)

#define MAX_WORKS 4096u
#define LABEL 64u
#define MAX_TASKS 32u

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

/* Blocks 1 and 2 of the demo (demo-unreal.md 5.1), read after each day as
 * the worker thread does, and what a year of them looked like. */
#define MAX_HOUSES 64u
#define MAX_NODES 512u
#define MAX_SKILLS 64u

typedef struct blocks_tally {
    uint32_t days;
    uint32_t nodes;          /* of the founding day: the mountain keeps its nodes */
    uint32_t sites;
    uint32_t herd_days;      /* house-days with a pasture site */
    uint32_t mourning_days;  /* house-days in mourning (P854) */
    uint32_t mourning_first; /* ... of them, first days */
    uint32_t acorn_days;     /* house-days with acorns in the store */
    uint32_t fields_taken;   /* most fields with a house on a day */
    uint32_t burnt_patches;  /* patches with a burn, the last day */
    uint32_t black_days;     /* patch-days still black after a burn */
    uint32_t closed_stage;   /* node-days at stage 2 or 3 */
    uint32_t tired_days;     /* person-days "cansada" or worse */
    uint32_t cold_days;      /* person-days with much cold or frozen */
    uint32_t wet_days;       /* person-days wet or soaked */
    uint32_t ill_days;       /* person-days not well */
    uint32_t minded_slots;   /* small-child slots with a minder */
    uint32_t site_slots;     /* person-slots on a site */
    uint32_t skilled;        /* people with some skill level >= 3 (the last day) */
    uint32_t wood_short_days;
    int32_t most_heads_x100; /* all species, all houses */
    uint32_t living;         /* living people of the castro read today */
} blocks_tally;

static blocks_tally blocks;

static galsim_house houses_now[MAX_HOUSES];
static galsim_mountain_node nodes_now[MAX_NODES];

/* Block 2 of one person of the castro, read right after galsim_fe_read_person
 * (the worker thread reads them together). */
static void read_person_blocks(const galsim_world* world, uint32_t id, const galsim_fe_person* person) {
    galsim_person_state state;
    uint8_t levels[MAX_SKILLS];
    uint32_t skills;
    uint32_t slot;
    uint32_t k;
    int good_hand = 0;
    blocks_tally* tally = &blocks;
    ++tally->living;
    memset(&state, 0, sizeof state);
    EXPECT(galsim_world_person_state(world, id, &state) == 1);
    EXPECT(state.id == id && state.has_needs == 1u);
    EXPECT(state.tired <= GALSIM_TIRED_EXHAUSTED && state.cold_word <= GALSIM_COLD_FROZEN);
    EXPECT(state.wet <= GALSIM_WET_SOAKED && state.health <= GALSIM_HEALTH_CONVALESCENT);
    EXPECT(state.in_bed <= 1u && state.wounded <= 1u && state.hungry <= 1u && state.ate_pct <= 100u);
    EXPECT(state.hunger_days >= 0 && state.reserved == 0u);
    /* A cold night of the news: every night of a cold word is one, and none without cold. */
    EXPECT(state.cold_night <= 1u && (state.cold_word == GALSIM_COLD_NONE || state.cold_night == 1u) && (state.cold > 0 || state.cold_night == 0u));
    if (state.health == GALSIM_HEALTH_FEVER || state.health == GALSIM_HEALTH_CHEST) EXPECT(state.in_bed == 1u);
    if (state.tired >= GALSIM_TIRED) ++tally->tired_days;
    if (state.cold_word != GALSIM_COLD_NONE) ++tally->cold_days;
    if (state.wet != GALSIM_WET_DRY) ++tally->wet_days;
    if (state.health != GALSIM_HEALTH_WELL) ++tally->ill_days;
    for (slot = 0u; slot < GALSIM_AGENDA_SLOTS; ++slot) {
        if (state.minder[slot] == 0u) continue;
        /* A small child, minded by someone else who lives in the castro. */
        ++tally->minded_slots;
        EXPECT(person->age_years < 12);
        EXPECT(state.minder[slot] != id);
        EXPECT(galsim_world_person_home(world, state.minder[slot]) == GALSIM_FE_PLAYER_SETTLEMENT);
    }
    for (slot = 0u; slot < 2u; ++slot) {
        EXPECT(state.site[slot] == GALSIM_NO_SITE || state.site[slot] < tally->sites);
        if (state.site[slot] != GALSIM_NO_SITE) ++tally->site_slots;
    }
    skills = galsim_world_person_skills(world, id, levels, MAX_SKILLS);
    EXPECT(skills >= 15u && skills <= MAX_SKILLS);
    for (k = 0u; k < skills && k < MAX_SKILLS; ++k) {
        EXPECT(levels[k] <= 10u);
        if (levels[k] >= 3u) good_hand = 1;
    }
    if (good_hand) ++tally->skilled;
}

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
    blocks.living = 0u;
    EXPECT(works <= MAX_WORKS);
    if (works > MAX_WORKS) works = MAX_WORKS;

    for (id = 1u; id <= (uint32_t)count; ++id) {
        if (galsim_fe_read_person(world, id, GALSIM_FE_PLAYER_SETTLEMENT, &person) == 0) continue;
        ++view.people;
        read_person_blocks(world, id, &person);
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
        {
            /* Each layer of a hut by its task (U1): every task with its label, and all of them
             * done exactly when the whole work is. */
            uint16_t tasks[MAX_TASKS];
            uint32_t n = galsim_world_work_tasks(world, id, tasks, MAX_TASKS);
            uint32_t p;
            int all_done = 1;
            EXPECT(n >= 1u && n <= MAX_TASKS);
            EXPECT(galsim_world_work_tasks(world, id, NULL, 0u) == n);
            for (p = 0u; p < n && p < MAX_TASKS; ++p) {
                EXPECT(tasks[p] <= 1000u);
                if (tasks[p] != 1000u) all_done = 0;
                EXPECT(galsim_world_work_task_label(world, work.type, p, label, sizeof label) > 0u);
            }
            EXPECT(galsim_world_work_task_label(world, work.type, n, label, sizeof label) == 0u);
            EXPECT((work.progress == 1000u) == (all_done == 1));
        }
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

/* Block 1, after the people, the works and the weather of the day. */
static void read_blocks(const galsim_world* world, blocks_tally* tally) {
    galsim_day day;
    galsim_castro castro;
    uint32_t house_count;
    uint32_t node_count;
    uint32_t i;
    uint32_t members = 0u;
    uint32_t taken = 0u;
    int32_t heads = 0;

    memset(&day, 0, sizeof day);
    memset(&castro, 0, sizeof castro);
    ++tally->days;
    EXPECT(galsim_fe_read_castro(world, &day, &castro) == 1);
    EXPECT(day.day == galsim_world_days_elapsed(world));
    EXPECT(day.month < 12u && day.day_of_month >= 1u && day.day_of_month <= 31u && day.season <= GALSIM_SEASON_AUTUMN);
    EXPECT(day.slot_minutes[0] > 0u && day.slot_minutes[1] > 0u && day.slot_minutes[2] > 0u);
    EXPECT(day.reserved == 0u);
    EXPECT(castro.settlement == GALSIM_FE_PLAYER_SETTLEMENT && castro.zones_on == 1u && castro.mountain_on == 1u);
    EXPECT(castro.wood_loads_x10 >= 0 && castro.stone_loads_x10 >= 0 && castro.wood_days >= -1);
    EXPECT(castro.pasture_permille <= 1000u);
    if (castro.wood_runners > 0u) ++tally->wood_short_days;

    /* Houses: every living person of the castro is in exactly one. */
    house_count = galsim_fe_house_count(world);
    EXPECT(house_count >= 3u && house_count <= MAX_HOUSES);
    if (house_count > MAX_HOUSES) house_count = MAX_HOUSES;
    EXPECT(galsim_world_houses(world, GALSIM_FE_PLAYER_SETTLEMENT, houses_now, house_count) == house_count);
    for (i = 0u; i < house_count; ++i) {
        const galsim_house* h = &houses_now[i];
        uint32_t k;
        EXPECT(h->house != 0u && h->members >= 1u);
        /* P854: days left 1-127, the first-day flag only with some left. */
        EXPECT(h->mourning == 0u || (h->mourning & 0x7Fu) >= 1u);
        if (h->mourning != 0u) ++tally->mourning_days;
        if ((h->mourning & GALSIM_MOURNING_FIRST) != 0u) ++tally->mourning_first;
        EXPECT(h->hearth <= GALSIM_HEARTH_NONE && h->acorns_full <= 1u && h->acorns_kcal >= 0);
        EXPECT(h->pasture_site == GALSIM_NO_SITE || h->pasture_site < tally->sites);
        if (i > 0u) EXPECT(h->house > houses_now[i - 1u].house);
        for (k = 0u; k < GALSIM_SPECIES; ++k) {
            EXPECT(h->heads_x100[k] >= 0);
            heads += h->heads_x100[k];
        }
        for (k = 0u; k < GALSIM_CROPS; ++k) EXPECT(h->sown_m2[k] >= 0);
        if (h->pasture_site != GALSIM_NO_SITE) ++tally->herd_days;
        if (h->acorns_kcal > 0) ++tally->acorn_days;
        members += h->members;
    }
    if (heads > tally->most_heads_x100) tally->most_heads_x100 = heads;

    /* The mountain: the same nodes every day, stages in range. */
    node_count = galsim_fe_node_count(world);
    EXPECT(node_count > 0u && node_count <= MAX_NODES);
    if (tally->nodes == 0u) tally->nodes = node_count;
    EXPECT(node_count == tally->nodes);
    if (node_count > MAX_NODES) node_count = MAX_NODES;
    EXPECT(galsim_world_mountain(world, nodes_now, node_count) == node_count);
    tally->burnt_patches = 0u;
    for (i = 0u; i < node_count; ++i) {
        const galsim_mountain_node* n = &nodes_now[i];
        EXPECT(n->kind <= GALSIM_NODE_WOOD && n->stage <= 3u && n->site < tally->sites && n->reserved == 0u);
        EXPECT(n->idle_days >= 0 && n->clear_left_x10 >= 0);
        if (n->kind == GALSIM_NODE_FIELD && n->house != 0u) ++taken;
        if (n->kind != GALSIM_NODE_PATH && n->stage >= 2u) ++tally->closed_stage;
        if (n->last_burn_day >= 0) {
            EXPECT(n->kind == GALSIM_NODE_PATCH || n->kind == GALSIM_NODE_WOOD);
            EXPECT(n->last_burn_day <= day.day);
            ++tally->burnt_patches;
        }
        if (n->black) {
            EXPECT(n->last_burn_day >= 0);
            ++tally->black_days;
        }
    }
    if (taken > tally->fields_taken) tally->fields_taken = taken;

    /* P1832 and P1830: what passes between houses, and the heads on an assembly day. */
    {
        galsim_handover moves[GALSIM_FE_MAX_HANDOVERS];
        galsim_head_vote votes[GALSIM_FE_MAX_HOUSES];
        uint32_t move_count = galsim_fe_read_handovers(world, moves);
        uint32_t head_count = 0u;
        for (i = 0u; i < move_count; ++i) {
            EXPECT(moves[i].from != 0u && moves[i].to != 0u && moves[i].from != moves[i].to);
            EXPECT(moves[i].kind >= GALSIM_HANDOVER_LOAN && moves[i].kind <= GALSIM_HANDOVER_SEED && moves[i].amount > 0u);
            EXPECT(moves[i].reserved[0] == 0u && moves[i].reserved[1] == 0u);
        }
        {
            /* ADR 0104: nobody mediates in this sequence, and what there is names both houses. */
            galsim_plea_meeting pleas[GALSIM_FE_MAX_PLEAS];
            const uint32_t plea_count = galsim_fe_read_pleas(world, pleas);
            for (i = 0u; i < plea_count; ++i) {
                EXPECT(pleas[i].conflict != 0u && pleas[i].house != 0u && pleas[i].accused != 0u);
                EXPECT(pleas[i].result <= GALSIM_PLEA_REFUSED_B);
            }
        }
        if (galsim_fe_read_assembly(world, votes, &head_count) != 0) {
            for (i = 0u; i < head_count; ++i) {
                uint32_t k;
                int found = 0;
                EXPECT(votes[i].gesture >= GALSIM_VOTE_AGREE && votes[i].gesture <= GALSIM_VOTE_REFUSE && votes[i].head != 0u);
                for (k = 0u; k < house_count; ++k) found = found || houses_now[k].house == votes[i].house;
                EXPECT(found);
            }
        } else {
            EXPECT(head_count == 0u);
        }
    }

    EXPECT(members == blocks.living);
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
        galsim_person_state sa;
        galsim_person_state sb;
        int ra;
        int rb;
        memset(&pa, 0, sizeof pa);
        memset(&pb, 0, sizeof pb);
        memset(&sa, 0, sizeof sa);
        memset(&sb, 0, sizeof sb);
        ra = galsim_fe_read_person(a, id, 0u, &pa);
        rb = galsim_fe_read_person(b, id, 0u, &pb);
        if (ra != rb) return 0;
        if (galsim_world_person_state(a, id, &sa) != galsim_world_person_state(b, id, &sb) ||
            memcmp(&sa, &sb, sizeof sa) != 0) {
            fprintf(stderr, "person %u: block 2 differs\n", id);
            return 0;
        }
        if (ra != 0 && memcmp(&pa, &pb, sizeof pa) != 0) {
            fprintf(stderr, "person %u differs: household %u/%u housing %u/%u sleeps %u/%u work %u,%u,%u/%u,%u,%u\n",
                    id, pa.household, pb.household, pa.housing, pb.housing, pa.sleeps_in, pb.sleeps_in, pa.work[0],
                    pa.work[1], pa.work[2], pb.work[0], pb.work[1], pb.work[2]);
            return 0;
        }
    }
    return 1;
}

static galsim_house houses_other[MAX_HOUSES];
static galsim_mountain_node nodes_other[MAX_NODES];

static int same_blocks(const galsim_world* a, const galsim_world* b) {
    galsim_day da;
    galsim_day db;
    galsim_castro ca;
    galsim_castro cb;
    uint32_t ha = galsim_world_houses(a, GALSIM_FE_PLAYER_SETTLEMENT, houses_now, MAX_HOUSES);
    uint32_t hb = galsim_world_houses(b, GALSIM_FE_PLAYER_SETTLEMENT, houses_other, MAX_HOUSES);
    uint32_t na = galsim_world_mountain(a, nodes_now, MAX_NODES);
    uint32_t nb = galsim_world_mountain(b, nodes_other, MAX_NODES);
    memset(&da, 0, sizeof da);
    memset(&db, 0, sizeof db);
    memset(&ca, 0, sizeof ca);
    memset(&cb, 0, sizeof cb);
    if (galsim_fe_read_castro(a, &da, &ca) != 1 || galsim_fe_read_castro(b, &db, &cb) != 1) return 0;
    if (memcmp(&da, &db, sizeof da) != 0 || memcmp(&ca, &cb, sizeof ca) != 0) return 0;
    if (ha != hb || ha > MAX_HOUSES || memcmp(houses_now, houses_other, ha * sizeof houses_now[0]) != 0) return 0;
    if (na != nb || na > MAX_NODES || memcmp(nodes_now, nodes_other, na * sizeof nodes_now[0]) != 0) return 0;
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
    blocks.sites = galsim_world_site_count(world);
    EXPECT(blocks.sites > 0u && blocks.sites < GALSIM_NO_SITE);
    EXPECT(galsim_world_site_label(world, 0u, label, sizeof label) > 0u);
    {
        galsim_crop crop;
        uint32_t c;
        for (c = 0u; c < GALSIM_CROPS; ++c) {
            EXPECT(galsim_world_crop(world, c, &crop) == 1 && crop.sow_day >= 0 && crop.sow_day < GALSIM_FE_DAYS_PER_YEAR);
            EXPECT(crop.harvest_day >= 0 && crop.harvest_day < GALSIM_FE_DAYS_PER_YEAR && crop.harvest_day != crop.sow_day);
            EXPECT(galsim_world_crop_label(world, c, label, sizeof label) > 0u);
        }
        EXPECT(galsim_world_crop(world, GALSIM_CROPS, &crop) == 0 && galsim_world_crop_label(world, GALSIM_CROPS, label, sizeof label) == 0u);
    }
    EXPECT(galsim_world_site_label(world, blocks.sites, label, sizeof label) == 0u);
    EXPECT(galsim_world_skill_label(world, 0u, label, sizeof label) > 0u);
    {
        /* Ids and settlements that are not there: 0, and nothing written. */
        galsim_person_state none;
        galsim_castro other;
        uint8_t level = 77u;
        memset(&none, 0xAB, sizeof none);
        memset(&other, 0xAB, sizeof other);
        EXPECT(galsim_world_person_state(world, 0u, &none) == 0 && none.id == 0xABABABABu);
        EXPECT(galsim_world_person_state(world, 0xFFFFFFFFu, &none) == 0 && none.id == 0xABABABABu);
        EXPECT(galsim_world_person_state(world, 1u, NULL) == 0);
        EXPECT(galsim_world_castro(world, 99u, &other) == 0 && other.settlement == 0xABABABABu);
        EXPECT(galsim_world_houses(world, 99u, houses_now, MAX_HOUSES) == 0u);
        EXPECT(galsim_world_houses(world, GALSIM_FE_MOTHER_SETTLEMENT, NULL, 0u) == 0u); /* no food there */
        EXPECT(galsim_world_person_skills(world, 0xFFFFFFFFu, &level, 1u) == 0u && level == 77u);
        EXPECT(galsim_world_skill_label(world, 0xFFFFFFFFu, label, sizeof label) == 0u);
    }
    first = read_day(world, 0);
    read_blocks(world, &blocks);
    EXPECT(first.people >= 20u && first.people <= 40u);
    EXPECT(first.without_house == 0u);
    EXPECT(first.works_open > 0u);
    EXPECT(galsim_world_work_count(NULL) == 0u);
    EXPECT(galsim_world_work(world, 0u, NULL) == 0);
    EXPECT(galsim_world_work_tasks(world, 0u, NULL, 0u) == 0u);
    EXPECT(galsim_world_work_tasks(NULL, 1u, NULL, 0u) == 0u);
    EXPECT(galsim_world_work_task_label(world, 0xFFFFFFFFu, 0u, label, sizeof label) == 0u);
    EXPECT(galsim_world_person_housing(world, 0u, NULL) == GALSIM_HOUSING_NONE);
    EXPECT(galsim_world_household(world, 0u) == 0u);
    EXPECT(galsim_world_slot_house(world, 0u, 1u) == 0u);
    EXPECT(galsim_world_slot_house(world, 1u, GALSIM_AGENDA_SLOTS) == 0u);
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
        read_blocks(world, &blocks);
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
    printf("blocks 1-2 of %u days: %u nodes, %u sites; herd house-days %u, acorn house-days %u, fields taken %u, "
           "burnt patches %u, black patch-days %u, closed node-days %u, wood short days %u, most heads x100 %d\n",
           blocks.days, blocks.nodes, blocks.sites, blocks.herd_days, blocks.acorn_days, blocks.fields_taken,
           blocks.burnt_patches, blocks.black_days, blocks.closed_stage, blocks.wood_short_days, blocks.most_heads_x100);
    printf("people: tired %u, cold %u, wet %u, ill %u person-days; minded child-slots %u; site slots %u; skilled person-days %u\n",
           blocks.tired_days, blocks.cold_days, blocks.wet_days, blocks.ill_days, blocks.minded_slots,
           blocks.site_slots, blocks.skilled);
    printf("mourning: %u house-days, %u first days\n", blocks.mourning_days, blocks.mourning_first);
    EXPECT(blocks.mourning_first <= blocks.mourning_days);
    /* A year of Castrolandín: the herds graze somewhere, the acorns come in
     * autumn, the houses take fields, people tire, get wet and fall ill, the
     * small children are minded, people work on the sites, some have a trade. */
    EXPECT(blocks.herd_days > 0u && blocks.acorn_days > 0u && blocks.fields_taken > 0u);
    EXPECT(blocks.most_heads_x100 > 0);
    EXPECT(blocks.tired_days > 0u && blocks.wet_days > 0u && blocks.ill_days > 0u);
    EXPECT(blocks.minded_slots > 0u && blocks.site_slots > 0u && blocks.skilled > 0u);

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
            EXPECT(same_blocks(world, resumed));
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
