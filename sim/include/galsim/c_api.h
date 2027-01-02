/*
 * Stable C interface of the simulation core.
 *
 * This is the boundary that the presentation layer (Unreal Engine) and external
 * tools (Python reports) use. It exposes only plain C types so that it can be
 * consumed from any compiler or language without ABI problems. It grows with the
 * game; every breaking change bumps GALSIM_API_VERSION.
 */
#ifndef GALSIM_C_API_H
#define GALSIM_C_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GALSIM_API_VERSION 1u

typedef struct galsim_world galsim_world;

typedef struct galsim_date {
    int32_t year;        /* Astronomical year: 0 = 1 BCE, -136 = 137 BCE. */
    int32_t day_of_year; /* 0..364 */
} galsim_date;

/* One entry of the world's event log (kinds: galsim/event_kinds.hpp). */
typedef struct galsim_event {
    int64_t day;      /* Days elapsed since the start of the game. */
    int64_t value;    /* Kind-specific payload. */
    uint32_t kind;
    uint32_t subject; /* 0 = none */
    uint32_t object;  /* 0 = none */
    uint32_t reserved;
} galsim_event;

/* One person of the registry (see people.hpp). Days are days elapsed since the
 * start of the game; founders are born on negative days. */
typedef struct galsim_person {
    int64_t birth_day;
    int64_t death_day;  /* INT64_MAX while alive. */
    uint32_t id;        /* 1-based, never reused; 0 means nobody. */
    uint32_t mother;    /* 0 if unknown or founder. */
    uint32_t father;    /* 0 if unknown or founder. */
    uint8_t sex;        /* 0 female, 1 male. */
    uint8_t reserved[3];
} galsim_person;

/* A player order (galsim/orders.hpp, ADR 0022): what the player proposes,
 * applied at the start of `day` (days elapsed, after today). The kind gives the
 * meaning of `target` (person, house or settlement id; 0 none) and `params`
 * (integers or raw Q32.32 values). Kinds are only ever appended. */
#define GALSIM_ORDER_PARAMS 4
#define GALSIM_ORDER_KIND_MARKER 1u /* No effect on the simulation: a bookmark. */

typedef struct galsim_order {
    int64_t day;
    int64_t params[GALSIM_ORDER_PARAMS];
    uint32_t kind;
    uint32_t target;
} galsim_order;

/* galsim_order_info.status */
#define GALSIM_ORDER_PENDING 0u
#define GALSIM_ORDER_APPLIED 1u
#define GALSIM_ORDER_REJECTED 2u
#define GALSIM_ORDER_CANCELLED 3u

typedef struct galsim_order_info {
    galsim_order order;
    int64_t submitted_day; /* Days elapsed when it was submitted. */
    uint32_t id;           /* 1-based, in submission order, never reused. */
    uint32_t status;       /* GALSIM_ORDER_PENDING... */
    uint32_t reason;       /* Why it was rejected (order_reason); 0 otherwise. */
    uint32_t reserved;
} galsim_order_info;

uint32_t galsim_api_version(void);

/* Returns NULL on allocation failure. */
galsim_world* galsim_world_create(uint64_t seed, int32_t start_year);
void galsim_world_destroy(galsim_world* world);

void galsim_world_step_days(galsim_world* world, int64_t days);
galsim_date galsim_world_date(const galsim_world* world);
int64_t galsim_world_days_elapsed(const galsim_world* world);
uint64_t galsim_world_state_hash(const galsim_world* world);

/*
 * Save game. Writes the save into `out` if `capacity` is large enough and
 * always returns the number of bytes the save needs (0 for a NULL world).
 * Typical use: call once with out = NULL to get the size, then again.
 */
size_t galsim_world_save(const galsim_world* world, uint8_t* out, size_t capacity);

/* Returns 1 on success; on failure returns 0 and leaves the world unchanged. */
int galsim_world_load(galsim_world* world, const uint8_t* data, size_t size);

/* Event log, oldest first. galsim_world_event returns 1 and fills `out` if
 * `index` is valid; otherwise returns 0 and leaves `out` untouched. */
uint64_t galsim_world_event_count(const galsim_world* world);
int galsim_world_event(const galsim_world* world, uint64_t index, galsim_event* out);

/* People. galsim_world_person returns 1 and fills `out` for ids 1..count;
 * otherwise returns 0 and leaves `out` untouched. */
uint64_t galsim_world_person_count(const galsim_world* world);
uint64_t galsim_world_living_count(const galsim_world* world);
int galsim_world_person(const galsim_world* world, uint32_t id, galsim_person* out);

/* A castro with the background demography of the history bible: a world as in
 * galsim_world_create plus `founders` people (0 = none, e.g. before loading a
 * save made by such a world), reading data_dir/demografia.json. Returns NULL on
 * failure and, if `error` is not NULL, writes a NUL-terminated reason (cut to
 * `error_capacity` bytes). People are named from data_dir/nombres.json and
 * epocas.json. Free with galsim_world_destroy. */
galsim_world* galsim_world_create_castro(uint64_t seed, int32_t start_year, uint32_t founders,
                                         const char* data_dir, char* error, size_t error_capacity);

/* The starting situation of the game: Alto do Castro with `mother_size` living
 * people (its last decades simulated before start_year, so that families are
 * real) and `group_size` of them, in whole families, leaving to found
 * Castrolandín on the first day of spring of start_year. The returned world is
 * already at that day (galsim_world_days_elapsed gives the days of history);
 * settlement 1 is Alto do Castro and 2 Castrolandín. Reads the same data as
 * galsim_world_create_castro, and its saves load into a world made by
 * galsim_world_create_castro with 0 founders. Returns NULL on failure, with the
 * reason in `error` as above. The sizes are provisional (round 5 of the
 * director's decisions): 70 and 28 are the studio's recommendation. */
galsim_world* galsim_world_create_founding(uint64_t seed, int32_t start_year, uint32_t mother_size,
                                           uint32_t group_size, const char* data_dir, char* error,
                                           size_t error_capacity);

/* Current partner of a living or dead person, or 0 if none (or if the world has
 * no demography). */
uint32_t galsim_world_partner(const galsim_world* world, uint32_t id);

/* Name of a person (UTF-8, the attested form, e.g. "Reburrus"). Writes it
 * NUL-terminated into `out` when it fits in `capacity` bytes and always returns
 * its length in bytes without the NUL; returns 0 when the person has no name
 * (epochs without attested names, worlds without the castro systems, invalid
 * ids or a NULL world). Typical use: call with out = NULL to get the length. */
size_t galsim_world_person_name(const galsim_world* world, uint32_t id, char* out, size_t capacity);

/* Settlements (castros, hamlets), ids 1..count in order of registration. */
uint32_t galsim_world_settlement_count(const galsim_world* world);
/* Name of a settlement (UTF-8, e.g. "Castrolandín"), with the same contract as
 * galsim_world_person_name; 0 for invalid ids or a NULL world. */
size_t galsim_world_settlement_name(const galsim_world* world, uint32_t id, char* out, size_t capacity);
/* Settlement where a person lives (or lived when they died); 0 if none or for
 * an invalid id or NULL world. */
uint32_t galsim_world_person_home(const galsim_world* world, uint32_t id);

/* Player orders. galsim_world_submit_order queues an order and returns its id,
 * or 0 if refused (NULL arguments, kind 0, or a day that is not after today).
 * Each order's outcome is also in the event log (kinds 6 applied, 7 rejected,
 * 8 cancelled; subject = order id). galsim_world_cancel_order withdraws a
 * pending order: 1 on success, 0 otherwise. galsim_world_order returns 1 and
 * fills `out` for ids 1..count; otherwise returns 0 and leaves `out` untouched.
 * Order ids belong to the game: after galsim_world_load they are those of the
 * loaded save, so a front-end must forget any ids it kept from before. Kinds
 * reserved for the automated tests (0xFFFF0000 and above) are refused. */
uint32_t galsim_world_submit_order(galsim_world* world, const galsim_order* order);
int galsim_world_cancel_order(galsim_world* world, uint32_t id);
uint32_t galsim_world_order_count(const galsim_world* world);
int galsim_world_order(const galsim_world* world, uint32_t id, galsim_order_info* out);

/*
 * Daily agenda (ADR 0026, design P38): what each person does and where in
 * each slot of today. The core advances whole days; the front end owns the
 * clock within the day and uses `minutes` (this month's length of the slot) to
 * know which slot it is showing: the morning from dawn, then the afternoon,
 * then the evening by the hearth. Codes are those of data/actividades.json and
 * are only ever appended: activity 0 is rest, place 0 is home.
 */
#define GALSIM_AGENDA_SLOTS 3u
#define GALSIM_SLOT_MORNING 0u
#define GALSIM_SLOT_AFTERNOON 1u
#define GALSIM_SLOT_EVENING 2u
#define GALSIM_ACTIVITY_REST 0u
#define GALSIM_PLACE_HOME 0u

typedef struct galsim_agenda_entry {
    uint32_t person;
    uint32_t slot;      /* GALSIM_SLOT_... */
    uint32_t activity;  /* activity code */
    uint32_t place;     /* place code */
    uint32_t secondary; /* activity done at the same time (e.g. spinning while herding); 0 = none */
    uint32_t minutes;   /* length of this slot today */
} galsim_agenda_entry;

/* Fills `out` with today's plan of a living person with a home in `slot` and
 * returns 1; returns 0 (leaving `out` untouched) when there is none: the agenda
 * is off, the person is dead, homeless or unknown, or a NULL argument. The
 * agenda is on from the start in galsim_world_create_founding worlds. */
int galsim_world_agenda(const galsim_world* world, uint32_t person, uint32_t slot, galsim_agenda_entry* out);

/* Switches the agenda on (1) or off (0) in a castro or founding world; when
 * switched on, today is planned at once. Returns 1 on success, 0 for worlds
 * without the castro systems. Switching it on changes the state hash. */
int galsim_world_set_agenda(galsim_world* world, int enabled);

/* Identifier (UTF-8, e.g. "hilar_tejer", "pasto_monte", "velada") of an
 * activity (what = 0), place (1) or slot (2) code, with the same contract as
 * galsim_world_person_name; 0 for unknown codes or worlds without the agenda. */
#define GALSIM_AGENDA_LABEL_ACTIVITY 0u
#define GALSIM_AGENDA_LABEL_PLACE 1u
#define GALSIM_AGENDA_LABEL_SLOT 2u
/* Their names in the text's words (actividades.json "nombre": "Sembrar y escardar", "Río y fuente",
 * "Velada"), for a front-end that lists them; the commands of the text take the identifier. */
#define GALSIM_AGENDA_LABEL_ACTIVITY_NAME 3u
#define GALSIM_AGENDA_LABEL_PLACE_NAME 4u
#define GALSIM_AGENDA_LABEL_SLOT_NAME 5u
size_t galsim_world_agenda_label(const galsim_world* world, uint32_t what, uint32_t code, char* out,
                                 size_t capacity);

/* The seasonal assembly (galsim/assembly.hpp, ADR 0028). Proposals are orders
 * of kinds 100-112 for an assembly day (the first day of each season, and the
 * day after a castro is founded), targeting the player's castro; params[3] is
 * "insist" (0 or 1). */

/* The next assembly day of the player's castro after today (days elapsed), or
 * -1 for worlds without one. The eve (that day - 1) is where a front-end stops. */
int64_t galsim_world_next_assembly_day(const galsim_world* world);

/* galsim_probe.outcome */
#define GALSIM_OUTCOME_NONE 0u      /* not voted: see `reason` */
#define GALSIM_OUTCOME_PASSED 1u
#define GALSIM_OUTCOME_REDUCED 2u   /* passed with the option's reduction */
#define GALSIM_OUTCOME_POSTPONED 3u
#define GALSIM_OUTCOME_DECLINED 4u
/* Reasons of a posture (galsim_vote.reason) and "none". */
#define GALSIM_REASON_NEED 0u
#define GALSIM_REASON_EFFORT 1u
#define GALSIM_REASON_RISK 2u
#define GALSIM_REASON_SOLIDARITY 3u
#define GALSIM_REASON_TRUST 4u
#define GALSIM_REASON_INERTIA 5u
#define GALSIM_REASON_NONE 255u

/* How one house would vote. Weight and posture are raw Q32.32 (divide by 2^32
 * for display only). `which` is the indicator (need: 0 roofless, 1 low food,
 * 2 few arms, 3 children, 4 livestock) or the pole of the character (risk:
 * 0 bold, 1 prudent; solidarity: 0 generous, 1 jealous); -1 none. */
typedef struct galsim_vote {
    int64_t weight_raw;
    int64_t posture_raw; /* -1..+1 */
    uint32_t house;      /* household id: its lowest member */
    uint32_t head;       /* person who speaks for it */
    int32_t trust;       /* 0-100, before the vote */
    int32_t trust_lost;  /* if the player insists */
    uint8_t reason[2];   /* GALSIM_REASON_... */
    int8_t which[2];
    int8_t sign[2];      /* +1 in favour, -1 against */
    uint8_t reserved[2];
} galsim_vote;

typedef struct galsim_probe {
    int64_t approved[3];   /* amounts approved (passed or reduced) */
    int64_t support_raw;   /* Q32.32: sum of weight x posture, plus the voice */
    int64_t threshold_raw; /* Q32.32: it passes above, is declined below minus it */
    int64_t voice_raw;     /* Q32.32: the player's voice */
    uint32_t reason;       /* order_reason it would be rejected with; 0 if it passes */
    uint32_t vote_count;   /* houses that vote (may exceed the capacity given) */
    uint8_t outcome;       /* GALSIM_OUTCOME_... */
    uint8_t option;        /* index of the option in data/asamblea.json */
    uint8_t insisted;
    uint8_t reserved[5];
} galsim_probe;

/* Read-only probe (sondeo): what would happen to `order` (a proposal for a day
 * after today) if voted on its day, after the proposals already queued for that
 * day. Fills `out` and up to `capacity` entries of `votes` (may be NULL) and
 * returns 1; 0 for NULL arguments, a kind that is not a proposal or a world
 * without the assembly. Changes nothing. */
int galsim_world_probe_order(const galsim_world* world, const galsim_order* order, galsim_probe* out,
                             galsim_vote* votes, uint32_t capacity);

/* Text (UTF-8, Spanish) a house says for a reason (reason, which, sign of a
 * galsim_vote), with the same contract as galsim_world_person_name; 0 if none. */
size_t galsim_world_assembly_phrase(const galsim_world* world, uint32_t reason, int32_t which, int32_t sign,
                                    char* out, size_t capacity);

/*
 * Construction, stage 1 (galsim/construction.hpp, ADR 0043; added for the
 * Unreal layer, ADR 0045). Works are the huts, shelters and repairs of the
 * player's castro, with dense ids 1..count that are never reused: finished,
 * left and ruined works are kept. Positions are in decimetres on the plan of
 * the castro (the building plots, "solar", of data/construccion.json).
 */
#define GALSIM_WORK_CLASS_HOUSE 0u
#define GALSIM_WORK_CLASS_SHELTER 1u
#define GALSIM_WORK_CLASS_REPAIR 2u
#define GALSIM_WORK_CLASS_COMMON 3u
#define GALSIM_WORK_BUILDING 0u  /* not habitable yet (or a repair in progress) */
#define GALSIM_WORK_HABITABLE 1u /* a dwelling with tasks left */
#define GALSIM_WORK_FINISHED 2u  /* a dwelling with every task done */
#define GALSIM_WORK_CLOSED 3u    /* finished repair, left, ruined or undone shelter */
#define GALSIM_CONDITION_SOUND 0u
#define GALSIM_CONDITION_LEAKING 1u
#define GALSIM_CONDITION_ROOFLESS 2u
#define GALSIM_CONDITION_TWISTED 3u

typedef struct galsim_work {
    int64_t opened_day;          /* days elapsed */
    int64_t closed_day;          /* -1 while open */
    uint32_t id;
    uint32_t type;               /* index of the work in data/construccion.json (galsim_world_work_label) */
    uint32_t settlement;
    uint32_t owner;              /* reference person; 0 vacant or common */
    uint32_t target;             /* a repair: the dwelling it repairs; 0 otherwise */
    int32_t x_dm;                /* centre on the plan of the castro */
    int32_t y_dm;
    int32_t diameter_dm;
    int32_t door_deg;            /* orientation of the door, degrees */
    uint32_t progress;           /* 0..1000, every task */
    uint32_t habitable_progress; /* 0..1000, the tasks needed to sleep in it */
    uint32_t roof;               /* 0..1000, what is left of the roof (dwellings) */
    uint32_t posts;              /* 0..1000, what is left of the posts (dwellings) */
    uint8_t work_class;          /* GALSIM_WORK_CLASS_... */
    uint8_t status;              /* GALSIM_WORK_... */
    uint8_t condition;           /* GALSIM_CONDITION_... (dwellings) */
    uint8_t paused;
} galsim_work;

/* Number of works (0 for worlds without the construction). galsim_world_work
 * returns 1 and fills `out` for ids 1..count; otherwise returns 0 and leaves
 * `out` untouched. */
uint32_t galsim_world_work_count(const galsim_world* world);
int galsim_world_work(const galsim_world* world, uint32_t id, galsim_work* out);

/* Identifier (UTF-8, e.g. "cabana") of a work type, with the same contract as
 * galsim_world_person_name; 0 for unknown types or worlds without the
 * construction. */
size_t galsim_world_work_label(const galsim_world* world, uint32_t type, char* out, size_t capacity);

/* Progress of each task of a work, 0..1000 (done over required work), in the
 * order of the work's "tareas" in data/construccion.json: Unreal shows each
 * layer of a hut (posts, wattle, daub, roof) by its own task (U1, ADR 0045).
 * Fills out[p] for the first min(n, capacity) positions and returns n, the
 * number of tasks of the work (call with capacity 0 to ask for n); 0 for
 * unknown ids or worlds without the construction. A pure read. */
uint32_t galsim_world_work_tasks(const galsim_world* world, uint32_t id, uint16_t* out, uint32_t capacity);

/* Identifier (UTF-8, e.g. "levantar_armazon") of the task at `position` of a
 * work type, with the same contract as galsim_world_person_name; 0 for
 * unknown types or positions. */
size_t galsim_world_work_task_label(const galsim_world* world, uint32_t type, uint32_t position, char* out,
                                    size_t capacity);

/* Where a person's house sleeps (P314), on the last day simulated. */
#define GALSIM_HOUSING_NONE 0u          /* not known yet, or no construction in their castro */
#define GALSIM_HOUSING_OLD_CASTRO 1u    /* back in the mother settlement */
#define GALSIM_HOUSING_SHELTER 2u       /* in a provisional shelter */
#define GALSIM_HOUSING_WITH_KIN 3u      /* in a kin house's dwelling */
#define GALSIM_HOUSING_OWN_HABITABLE 4u /* under its own roof, tasks left */
#define GALSIM_HOUSING_OWN_FINISHED 5u  /* under its own finished roof */

/* Returns the GALSIM_HOUSING_... of a person and, if `work` is not NULL, writes
 * the work they sleep in (0 when none: the old castro, or no data). Returns
 * GALSIM_HOUSING_NONE for invalid ids, NULL worlds or worlds without the
 * construction. */
uint32_t galsim_world_person_housing(const galsim_world* world, uint32_t person, uint32_t* work);

/* Provisional household (house) of a living person on the day the agenda last
 * planned: its lowest member id; 0 when the agenda is off, the person is dead
 * or homeless, or right after galsim_world_load until the next day is
 * simulated. */
uint32_t galsim_world_household(const galsim_world* world, uint32_t person);
/* The house (household id) where a living person is in `slot` (GALSIM_SLOT_...) today when her plan is
 * at home: the mother's for who stays with her the afternoon of a birth from another house (calidad
 * 0082), her own household otherwise; 0 when not at home in that slot, unknown or without the agenda. */
uint32_t galsim_world_slot_house(const galsim_world* world, uint32_t person, uint32_t slot);

/* Work a person built on in a slot of the last day simulated (their task of
 * the agenda's "construir"), or 0 if none. */
uint32_t galsim_world_person_work_today(const galsim_world* world, uint32_t person, uint32_t slot);

/*
 * Weather of the day (galsim/weather.hpp, ADR 0049; for the sound and the sky
 * of the Unreal layer, sonido.md 17.4). A pure function of the seed, the data
 * and the weather of the year: reading it changes nothing (no hash, no draw).
 * The same for every castro of the district.
 */
#define GALSIM_RAIN_DRY 0u
#define GALSIM_RAIN_DRIZZLE 1u /* orballo */
#define GALSIM_RAIN_RAIN 2u
#define GALSIM_RAIN_STORM 3u   /* temporal */
#define GALSIM_WEATHER_PERIODS 4u
#define GALSIM_PERIOD_NIGHT 3u /* rain[0..2] = GALSIM_SLOT_..., rain[3] = the night */

typedef struct galsim_weather {
    uint8_t rain[GALSIM_WEATHER_PERIODS]; /* GALSIM_RAIN_... of each period */
    uint8_t frost;    /* 1 = frost at dawn */
    uint8_t heat;     /* 1 = hot afternoon */
    uint8_t wind;     /* 1 = windy day */
    uint8_t reserved; /* 0: no padding (memcmp-able) */
    int32_t streak;   /* days in a row with rain, this one included (0 if dry) */
    int32_t dry_run;  /* days in a row without rain, this one included (0 if it rains) */
} galsim_weather;

/* Fills `out` with the weather of `day` days after the last day simulated
 * (0 = today, the day galsim_world_date gives; 1 = tomorrow, with the
 * modifiers of the year as the core has them today) and returns 1; returns 0
 * and leaves `out` untouched for any other day, a NULL argument or a world
 * without the castro systems (galsim_world_create). */
int galsim_world_weather(const galsim_world* world, uint32_t day, galsim_weather* out);

/*
 * The game as galsim_texto plays it (ADR 0045, P1034): the founding of
 * galsim_world_create_founding with the systems the text switches on. Flags
 * (GALSIM_GAME_...) choose them; GALSIM_GAME_TEXT is what `galsim_texto`
 * plays. Without flags it is galsim_world_create_founding. "Una vida" never
 * has the command (prestige): the core leaves it off there.
 */
#define GALSIM_GAME_PRESTIGE 0x01u   /* the command of El comun (ADR 0062) */
#define GALSIM_GAME_NEIGHBOURS 0x02u /* the neighbours and their thefts (ADR 0063) */
#define GALSIM_GAME_CONFLICTS 0x04u  /* the conflicts (ADR 0063 11) */
#define GALSIM_GAME_MOUNTAIN 0x08u   /* the mountain that comes back (ADR 0075) */
#define GALSIM_GAME_LARDER 0x10u     /* the larder in sight (ADR 0076) */
#define GALSIM_GAME_LIFE 0x20u       /* "Una vida" instead of "El comun" (ADR 0053) */
#define GALSIM_GAME_TRADE 0x40u      /* the barter inside the castro (E3 of the economy) */
#define GALSIM_GAME_ARRIVALS 0x80u   /* the people from outside (ADR 0091; with the neighbours) */
#define GALSIM_GAME_OUTSIDE 0x100u   /* what the castro gives out, the 115 (E4a, ADR 0092; with the neighbours) */
#define GALSIM_GAME_WEDDINGS 0x200u  /* the weddings with the neighbours of records (CF18, ADR 0094; with the neighbours) */
#define GALSIM_GAME_TEST 0x400u      /* galsim_texto --pruebas (only galsim_game_create): its commands that change the world, exact figures */
#define GALSIM_GAME_CARDS 0x800u     /* galsim_texto's card view (ADR 0099): the intro writes «Lo que toca» and the queue of cards, the report folded (only galsim_game_create; the cards are read with galsim_game_cards either way) */
#define GALSIM_GAME_TEXT                                                                                   \
    (GALSIM_GAME_PRESTIGE | GALSIM_GAME_NEIGHBOURS | GALSIM_GAME_CONFLICTS | GALSIM_GAME_MOUNTAIN | \
     GALSIM_GAME_LARDER | GALSIM_GAME_TRADE | GALSIM_GAME_ARRIVALS | GALSIM_GAME_OUTSIDE | GALSIM_GAME_WEDDINGS)

galsim_world* galsim_world_create_game(uint64_t seed, int32_t start_year, uint32_t mother_size, uint32_t group_size,
                                       uint32_t flags, const char* data_dir, char* error, size_t error_capacity);

/*
 * Block 1 of the Unreal demo (demo-unreal.md 5.1): the world of the day. Every
 * call reads the last day simulated and is a pure read: it changes nothing
 * (no hash, no draw). Lists are filled one call per block and day: the call
 * returns how many there are and writes up to `capacity` of them (`out` may be
 * NULL to ask the count).
 */
#define GALSIM_SEASON_WINTER 0u
#define GALSIM_SEASON_SPRING 1u
#define GALSIM_SEASON_SUMMER 2u
#define GALSIM_SEASON_AUTUMN 3u

/* The calendar of the day. The core has no clock within the day: the
 * front-end owns it with the slot lengths of the month (morning and afternoon
 * are the daylight; the evening is by the hearth after dusk). */
typedef struct galsim_day {
    int64_t day;          /* days elapsed */
    int32_t year;         /* astronomical */
    int32_t day_of_year;  /* 0..364 */
    uint32_t slot_minutes[GALSIM_AGENDA_SLOTS]; /* this month's; 0 without the agenda */
    uint8_t month;        /* 0 = January */
    uint8_t day_of_month; /* 1..31 */
    uint8_t season;       /* GALSIM_SEASON_... (astronomical, northern hemisphere) */
    uint8_t reserved;
} galsim_day;

/* Returns 1 and fills `out`; 0 for NULL arguments. Works in any world. */
int galsim_world_day(const galsim_world* world, galsim_day* out);

/* The castro's stores and fires (the zones, ADR 0055 and 0059; the mountain's
 * pasture, ADR 0075). Loads are about 25 kg each. */
typedef struct galsim_castro {
    int64_t wood_days;          /* days the woodpile lasts at this month's use; -1 unknown */
    int32_t wood_loads_x10;     /* loads in the woodpile, x10 */
    int32_t stone_loads_x10;    /* loads of stone and clay in the pile, x10 */
    uint32_t settlement;
    uint32_t houses;            /* houses that burnt wood last night */
    uint32_t wood_runners;      /* people who should go for wood today (the woodpile is short) */
    uint32_t pasture_permille;  /* the mountain's grazing for the castro's herd, 1000 = good; 1000 without the mountain */
    uint8_t zones_on;
    uint8_t mountain_on;
    uint8_t reserved[6];
} galsim_castro;

/* Returns 1 and fills `out` for a castro with the zones (or the mountain);
 * 0 (leaving `out` untouched) otherwise. */
int galsim_world_castro(const galsim_world* world, uint32_t settlement, galsim_castro* out);

/* The sites of the district (data/zonas.json "sitio", codes 0..count-1):
 * fields, pastures, woods, the river... Identifier with the same contract as
 * galsim_world_person_name (e.g. "monte_del_castro"); 0 for unknown codes or
 * worlds without the zones. */
#define GALSIM_NO_SITE 255u
uint32_t galsim_world_site_count(const galsim_world* world);
size_t galsim_world_site_label(const galsim_world* world, uint32_t site, char* out, size_t capacity);

/* A house of a castro (the food's houses, ADR 0031 and 0067; provisional
 * households): its herd, its sowing, its acorn store and tonight's fire. */
#define GALSIM_CROPS 5u   /* the crops of the food: galsim_world_crop_label names them */
#define GALSIM_SPECIES 4u /* 0 cattle, 1 sheep, 2 goats, 3 pigs */
#define GALSIM_HEARTH_FULL 0u
#define GALSIM_HEARTH_POOR 1u /* wet wood, gorse: less warmth, smoke */
#define GALSIM_HEARTH_NONE 2u

typedef struct galsim_house {
    int64_t acorns_kcal;                /* the acorn store */
    int32_t heads_x100[GALSIM_SPECIES]; /* expected heads x100 (round for the animals to show) */
    int32_t sown_m2[GALSIM_CROPS];      /* sown area by crop */
    uint32_t house;                     /* lowest member id */
    uint32_t members;
    uint8_t hearth;                     /* GALSIM_HEARTH_... tonight */
    uint8_t acorns_full;                /* the store is full this autumn */
    uint8_t pasture_site;               /* site where a member herded today (the first slot found); GALSIM_NO_SITE: none */
    uint8_t mourning;                   /* P854, P1549: days of mourning left counting today (0: none) | GALSIM_MOURNING_FIRST */
} galsim_house;
/* In galsim_house::mourning: today is the first day of the mourning (the rite in
 * the morning, the gathering at the door in the evening, P1546). */
#define GALSIM_MOURNING_FIRST 0x80u

/* The houses of a castro with the food, in house-id order. */
uint32_t galsim_world_houses(const galsim_world* world, uint32_t settlement, galsim_house* out, uint32_t capacity);

/* P1832 (dominar-el-castro.md §2.1): what passed from one house of the
 * player's castro to another on the last day simulated (loans, the seed among
 * them, paid back, trades one way each and a compensation inside), for the
 * scene: someone of `from`'s house carries it to `to`'s house in the evening.
 * `from` and `to` are members of each house (the person the core's event
 * names; find its house in the people). A pure read: no state, no hash. */
#define GALSIM_HANDOVER_LOAN 1u
#define GALSIM_HANDOVER_REPAID 2u
#define GALSIM_HANDOVER_COMPENSATION 3u
#define GALSIM_HANDOVER_TRADE 4u
#define GALSIM_HANDOVER_SEED 5u
#define GALSIM_GOOD_GRAIN 14u /* food of several kinds; 0-5 a food class (0-4 crops, 5 meat), 6-9 a species (cattle...) */
typedef struct galsim_handover {
    uint32_t from;
    uint32_t to;
    uint32_t amount;   /* kg of food, or whole heads (good 6-9) */
    uint8_t kind;      /* GALSIM_HANDOVER_... */
    uint8_t good;
    uint8_t reserved[2];
} galsim_handover; /* 16 bytes */
/* Returns how many; writes up to `capacity`. */
uint32_t galsim_world_handovers(const galsim_world* world, galsim_handover* out, uint32_t capacity);

/* P1830: the assembly gathered in the croa the evening of its day. Returns 1 if
 * the last day simulated is an assembly day of the player's castro (0 if not),
 * and writes up to `capacity` heads with the gesture of their votes of that
 * day (none if nothing was voted). `count` (may be NULL) gets how many houses voted. */
#define GALSIM_VOTE_AGREE 1u
#define GALSIM_VOTE_DOUBT 2u
#define GALSIM_VOTE_REFUSE 3u
typedef struct galsim_head_vote {
    uint32_t house;   /* household id (its lowest member) */
    uint32_t head;    /* who heads it and votes */
    uint8_t gesture;  /* GALSIM_VOTE_... */
    uint8_t reserved[3];
} galsim_head_vote; /* 12 bytes */
int galsim_world_assembly_day(const galsim_world* world, galsim_head_vote* out, uint32_t capacity, uint32_t* count);

/* ADR 0104 (P1840): the meetings of this evening for a dispute between houses the
 * player mediated or settled (orders 820 and 824 applied today). `host` heads the
 * house at whose door they meet (0: in the croa); `house` and `accused` name the
 * two houses (members, as the core's events name them); who goes is the agenda's
 * evening («reunirse», galsim_world_slot_house gives the host's house). What is
 * paid moves the same evening (galsim_world_handovers). Result and arrangement:
 * GALSIM_PLEA_... A pure read: no state, no hash. Returns how many; writes up to `capacity`. */
#define GALSIM_PLEA_PENDING 0u   /* a mediation: drawn this evening */
#define GALSIM_PLEA_PEACE 1u
#define GALSIM_PLEA_FAILED 2u
#define GALSIM_PLEA_SETTLED 3u   /* both accept: agreement gesture */
#define GALSIM_PLEA_REFUSED_A 4u /* the house that complains turns its back */
#define GALSIM_PLEA_REFUSED_B 5u /* the house pointed at turns its back */
typedef struct galsim_plea_meeting {
    uint32_t conflict;
    uint32_t host;
    uint32_t house;
    uint32_t accused;
    uint8_t what;    /* 0 mediate, 1 settle */
    uint8_t result;  /* GALSIM_PLEA_... (a mediation's, after the day) */
    uint8_t reserved[2];
} galsim_plea_meeting; /* 20 bytes */
uint32_t galsim_world_plea_meetings(const galsim_world* world, galsim_plea_meeting* out, uint32_t capacity);

/* A crop of the food: the day of the year (0..364) it is sown and reaped, for
 * the state of the fields (docs/tareas-pc.md 3.24). Returns 1 and fills `out`;
 * 0 without the food or for an unknown crop. Its identifier (data/cultivos.json)
 * with the same contract as galsim_world_site_label. */
typedef struct galsim_crop {
    int32_t sow_day;
    int32_t harvest_day;
} galsim_crop;
int galsim_world_crop(const galsim_world* world, uint32_t crop, galsim_crop* out);
size_t galsim_world_crop_label(const galsim_world* world, uint32_t crop, char* out, size_t capacity);

/* The mountain (ADR 0075): its patches and woods, the fields and a path per
 * site, as nodes. Stage: 0 worked, 1 bramble, 2 gorse, 3 closed scrub;
 * paths: 0 open, 1 narrow, 2 covered, 3 closed. */
#define GALSIM_NODE_PATCH 0u
#define GALSIM_NODE_FIELD 1u
#define GALSIM_NODE_PATH 2u
#define GALSIM_NODE_WOOD 3u

typedef struct galsim_mountain_node {
    int64_t last_burn_day;   /* patches: days elapsed of the last burn; -1 never */
    uint32_t house;          /* fields: the house that has it (lowest member); 0 free */
    int32_t idle_days;       /* days without work */
    int32_t clear_left_x10;  /* fields: jornadas of clearing left before ploughing, x10; 0 open */
    uint8_t kind;            /* GALSIM_NODE_... */
    uint8_t site;
    uint8_t index;           /* in its site (patches, fields) */
    uint8_t count;           /* patches of its site */
    uint8_t stage;           /* see above */
    uint8_t soil_lost;       /* patches: losses of soil after burns */
    uint8_t black;           /* patches: burnt recently, still black */
    uint8_t burnt;           /* fields: burnt to open them */
    uint32_t reserved;
} galsim_mountain_node;

/* The nodes of the player's castro's mountain (patches and woods, then
 * fields, then paths); 0 without the mountain. */
uint32_t galsim_world_mountain(const galsim_world* world, galsim_mountain_node* out, uint32_t capacity);

/*
 * Block 2 (demo-unreal.md 5.1): the people. The needs in words (the same
 * codes the text turns into "cansada", "aterida de frio"...), health, wounds,
 * who minds each small child and where each one worked.
 */
#define GALSIM_TIRED_RESTED 0u
#define GALSIM_TIRED_A_BIT 1u
#define GALSIM_TIRED 2u
#define GALSIM_TIRED_VERY 3u
#define GALSIM_TIRED_EXHAUSTED 4u
#define GALSIM_COLD_NONE 0u
#define GALSIM_COLD_MUCH 1u
#define GALSIM_COLD_FROZEN 2u
#define GALSIM_WET_DRY 0u
#define GALSIM_WET_AT_NIGHT 1u /* went to sleep wet */
#define GALSIM_WET_SOAKED 2u   /* soaked beyond the tolerance */
#define GALSIM_HEALTH_WELL 0u
#define GALSIM_HEALTH_COUGH 1u      /* catarro */
#define GALSIM_HEALTH_FEVER 2u      /* catarro with fever: stays home */
#define GALSIM_HEALTH_CHEST 3u      /* mal de pecho: in bed, may die */
#define GALSIM_HEALTH_CONVALESCENT 4u
#define GALSIM_WOUND_BLOW 0u /* war_code of data/guerra.json */
#define GALSIM_WOUND_CUT 1u
#define GALSIM_WOUND_STAB 2u
#define GALSIM_SEQUEL_LAME 0x01u
#define GALSIM_SEQUEL_CLUMSY_HAND 0x02u
#define GALSIM_SEQUEL_WEAK_CHEST 0x04u
#define GALSIM_SEQUEL_SCAR 0x08u

typedef struct galsim_person_state {
    uint32_t id;
    uint32_t minder[GALSIM_AGENDA_SLOTS]; /* who minds this small child in each slot; 0 nobody or not a small child */
    int32_t hunger_days;                  /* days going short; 0 without the food */
    int32_t cold;                         /* cold of last night, whole degrees */
    int32_t wound_days;                   /* days left to heal; 0 without a wound */
    uint8_t has_needs;                    /* 0: the words below are all quiet */
    uint8_t tired;                        /* GALSIM_TIRED_... at the end of the day */
    uint8_t hungry;
    uint8_t cold_word;                    /* GALSIM_COLD_... */
    uint8_t wet;                          /* GALSIM_WET_... */
    uint8_t health;                       /* GALSIM_HEALTH_... */
    uint8_t in_bed;                       /* fever, mal de pecho or a wound keep them in bed */
    uint8_t wounded;
    uint8_t wound;                        /* GALSIM_WOUND_... if wounded */
    uint8_t wound_infected;
    uint8_t sequels;                      /* GALSIM_SEQUEL_... bits: lasting sequels of healed wounds */
    uint8_t ate_pct;                      /* share of the day's food eaten yesterday */
    uint8_t site[2];                      /* site worked in the morning and afternoon; GALSIM_NO_SITE none */
    uint8_t cold_night;                   /* 1: last night counts as a cold night (umbral_noche_fria), what the news call «frío» */
    uint8_t reserved;
} galsim_person_state;

/* Returns 1 and fills `out` for a living person; 0 otherwise. */
int galsim_world_person_state(const galsim_world* world, uint32_t person, galsim_person_state* out);

/* Skills (oficios, ADR 0037): levels 0..10 of each skill code (data/habilidades.json).
 * Writes up to `capacity` levels and returns the number of skills; 0 for a dead
 * or unknown person or a world without the skills. */
uint32_t galsim_world_person_skills(const galsim_world* world, uint32_t person, uint8_t* levels, uint32_t capacity);
/* Identifier of a skill code (e.g. "alfareria"), contract of galsim_world_person_name. */
size_t galsim_world_skill_label(const galsim_world* world, uint32_t skill, char* out, size_t capacity);

/* The thefts against the castro as the castro knows them (decision 0085,
 * conflictos.md §17; ADR 0063 §21.22), for the scene of the theft (U3c): the
 * footprints at dawn (game/Fuentes/Huellas/manifiesto.json, "estado_del_rastro")
 * and how many people and beasts left them. Never who robbed: the text says it
 * when the castro knows it. A pure read of the last day simulated. */
#define GALSIM_TRAIL_ONE 0u          /* the trail goes to one neighbour only */
#define GALSIM_TRAIL_CAUGHT 1u       /* (not at dawn) */
#define GALSIM_TRAIL_PROOF 2u        /* (not at dawn) */
#define GALSIM_TRAIL_NARROWED 3u     /* (not at dawn) */
#define GALSIM_TRAIL_RAIN 4u         /* the rain wiped it */
#define GALSIM_TRAIL_RIVER 5u        /* lost in the river */
#define GALSIM_TRAIL_NOT_FOLLOWED 6u /* nobody followed it (the prints are there) */
#define GALSIM_TRAIL_SEVERAL 7u      /* towards several neighbours */
#define GALSIM_TRAIL_UNREAD 0xFFu    /* a game saved before the trail was kept */
#define GALSIM_CASE_KNOWN 0u         /* «sabido» */
#define GALSIM_CASE_SUSPECTED 1u     /* «sospecha» */
#define GALSIM_CASE_UNKNOWN 2u       /* «no se sabe» */
#define GALSIM_CASE_OPEN 0u          /* phase: still investigated */
#define GALSIM_CASE_LET_BE 1u        /* given up (the beast seen may still come) */
#define GALSIM_CASE_CLOSED 2u
#define GALSIM_RAID_NONE 0u          /* going to their castro (P1412, order 804): never asked */
#define GALSIM_RAID_STAYED 1u        /* the house alone did not go */
#define GALSIM_RAID_REFUSED 2u       /* the house said no to the errand */
#define GALSIM_RAID_PLANNED 3u       /* going */
#define GALSIM_RAID_WENT 4u          /* gone (the report says how) */

typedef struct galsim_theft_case {
    int64_t day;          /* the night of the theft (days elapsed) */
    uint32_t number;      /* 1, 2, ...: the number of «robos» */
    uint32_t house;       /* a member of the house robbed, as the conflicts name it */
    uint8_t dawn;         /* GALSIM_TRAIL_...: the trail at dawn */
    uint8_t night_rain;   /* 1: it rained the night of the theft */
    uint8_t morning_rain; /* 1: it rained the morning after (with either, the prints are not fresh) */
    uint8_t thieves;      /* how many thieves (0: unknown) */
    uint8_t heard;        /* 1: they were heard at night */
    uint8_t state;        /* GALSIM_CASE_KNOWN... today */
    uint8_t phase;        /* GALSIM_CASE_OPEN... */
    uint8_t raid;         /* GALSIM_RAID_... */
    uint8_t heads[4];     /* the heads that left the enclosure: cattle, sheep, goats, pigs */
    uint8_t reserved[4];
} galsim_theft_case;

/* Writes up to `capacity` cases (in number order) and returns how many there
 * are; 0 without the neighbours and the conflicts. */
uint32_t galsim_world_theft_cases(const galsim_world* world, galsim_theft_case* out, uint32_t capacity);

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_API_H */
