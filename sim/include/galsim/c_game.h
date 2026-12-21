/*
 * Block 3 of the Unreal demo (demo-unreal.md 5.1; ADR 0045, P1034): the game
 * as galsim_texto plays it, behind the same stable C boundary as c_api.h (same
 * GALSIM_API_VERSION; this header only adds).
 *
 * A galsim_game owns a text game (galsim::text::TextGame, library galsim_text):
 * the founding, the commands, the reports, the sheets, saving and loading. So
 * Unreal never repeats a rule nor a phrase: every line it shows is the line the
 * text writes, byte for byte (the test texto_interfaz plays a script both ways).
 * Blocks 1 and 2 are read from galsim_game_world, a read-only view of the
 * game's world: the same functions of c_api.h, unchanged.
 *
 * Text is UTF-8, without the final newline, copied as in c_api.h: each call
 * returns the length and writes it, with its terminating zero, only if it fits
 * in `capacity` (`out` may be NULL to ask the length). Link galsim_text (and
 * galsim_core). Not thread-safe: one thread owns a game (the worker in Unreal).
 */
#ifndef GALSIM_C_GAME_H
#define GALSIM_C_GAME_H

#include <stddef.h>
#include <stdint.h>

#include "galsim/c_api.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct galsim_game galsim_game;

/* The founding as galsim_texto makes it (300 BCE, 70 in Alto do Castro, 28
 * leave, 30 years of history), with the systems of `flags` (GALSIM_GAME_...;
 * GALSIM_GAME_TEXT is galsim_texto's). NULL and the reason in `error` on
 * failure. The game writes no file (no order record). */
galsim_game* galsim_game_create(uint64_t seed, uint32_t flags, const char* data_dir, char* error,
                                size_t error_capacity);
/* A game saved by galsim_game_save or by «guardar» in galsim_texto (the same
 * bytes). NULL and the reason (Spanish, for the player) in `error` on failure. */
galsim_game* galsim_game_load(const uint8_t* data, size_t size, const char* data_dir, char* error,
                              size_t error_capacity);
size_t galsim_game_save(const galsim_game* game, uint8_t* out, size_t capacity);
void galsim_game_destroy(galsim_game* game);

/* The world of the game, read only (blocks 1 and 2, the people, the works,
 * the weather). Valid until the game is destroyed; it follows «cargar». Never
 * step, load or destroy it: the game does. */
const galsim_world* galsim_game_world(galsim_game* game);

/* Writes the welcome and the first report (galsim_texto at start). */
void galsim_game_intro(galsim_game* game);
/* Runs one command line of galsim_texto («dia», «seguir», «proponer ...»).
 * 1: the game goes on; 0: the player ended it («fin»); -1: no game or line. */
int galsim_game_execute(galsim_game* game, const char* line);
/* The closing lines (galsim_texto at the end: date, days, orders, hash). */
void galsim_game_finish(galsim_game* game);
/* All the text the last intro, execute or finish wrote. */
size_t galsim_game_text(const galsim_game* game, char* out, size_t capacity);

/* The last report («el parte»), split in parts in the order it writes them. */
#define GALSIM_REPORT_HEADER 0u     /* "== 1 de marzo del 300 a. C. · ... ==" */
#define GALSIM_REPORT_POPULATION 1u /* one line per castro */
#define GALSIM_REPORT_BAR 2u        /* food, larder, firewood, acorns, prestige, weather, the eve, the cold */
#define GALSIM_REPORT_TODAY 3u      /* what is done today, slot by slot */
#define GALSIM_REPORT_ASSEMBLY 4u   /* the assemblies held since the last report */
#define GALSIM_REPORT_NEWS 5u       /* the news: one line each, with its day (galsim_line) */
#define GALSIM_REPORT_EVE 6u        /* the eve of an assembly: houses, norms and menu */
#define GALSIM_REPORT_THEFT 7u      /* the stop of a theft */
#define GALSIM_REPORT_PARTS 8u

#define GALSIM_LINE_SHOWN 0x1u /* the text shows it (else cut by «... y N mas») */
#define GALSIM_LINE_KEPT 0x2u  /* never cut: the war and the deaths of the castro */

typedef struct galsim_report {
    int64_t day;      /* days elapsed when it was written */
    int64_t from_day; /* the first day whose news it tells */
    uint64_t number;  /* reports written so far in this game (1 = the first) */
    uint32_t lines[GALSIM_REPORT_PARTS]; /* lines of each part */
    uint32_t hidden;  /* news lines cut by «... y N mas» */
    uint32_t reserved;
} galsim_report; /* 64 bytes */

typedef struct galsim_line {
    int64_t day;    /* the day it tells of (news) or the report's day */
    uint32_t flags; /* GALSIM_LINE_... */
    uint32_t reserved;
} galsim_line; /* 16 bytes */

/* 1 and the last report in `out` (0 if none yet). Its number changes when a
 * command writes a new one. */
int galsim_game_report(const galsim_game* game, galsim_report* out);
/* Line `index` of a part: the text as written, without the newline (a news
 * line without its «  - »; the blank lines are skipped). `info` may be NULL.
 * 0 if there is no such line. */
size_t galsim_game_report_line(const galsim_game* game, uint32_t part, uint32_t index, galsim_line* info, char* out,
                               size_t capacity);

/* The warnings of the last day lived: what stops «seguir hasta aviso» (El
 * comun), each with its cause, in the words of the text. */
#define GALSIM_WARNING_DEATH 7u         /* someone of the castro died (who: the person) */
#define GALSIM_WARNING_CHEST 8u         /* a mal de pecho (who: the person) */
#define GALSIM_WARNING_ASSEMBLY_EVE 9u  /* tomorrow is the assembly */
#define GALSIM_WARNING_FOOD_LOW 10u     /* a house has food for `detail` days (who: the house) */
#define GALSIM_WARNING_FIRE 13u         /* the fire of a burn escaped (who: the house that answers) */
#define GALSIM_WARNING_BURN_EVE 14u     /* the eve of a common burn */
#define GALSIM_WARNING_THEFT 100u       /* tonight they took cattle */
typedef struct galsim_warning {
    int64_t day;    /* the day lived */
    uint64_t who;   /* by cause (0 if none) */
    uint32_t cause; /* GALSIM_WARNING_... (the core's cut_code; other values may come) */
    uint32_t detail;
} galsim_warning; /* 24 bytes */

uint32_t galsim_game_warning_count(const galsim_game* game);
int galsim_game_warning(const galsim_game* game, uint32_t index, galsim_warning* out);
size_t galsim_game_warning_text(const galsim_game* game, uint32_t index, char* out, size_t capacity);

/* The sheets and panels of the gestor, as the text writes them (read only:
 * nothing changes in the game). `id`: a person, a house (its household id, as
 * galsim_world_household) or a work, by sheet; 0 for the panels. 0 if there is
 * nothing to show (no such person or house, or a mode without the panel). */
#define GALSIM_SHEET_PERSON 0u   /* her line of «gente», her agenda of today and «oficios <n>» */
#define GALSIM_SHEET_HOUSE 1u    /* its line of «gente», its people and «despensa <casa>» */
#define GALSIM_SHEET_WORK 2u     /* «obra <n>» */
#define GALSIM_PANEL_PEOPLE 10u  /* «gente» */
#define GALSIM_PANEL_HERD 11u    /* «ganado» */
#define GALSIM_PANEL_LARDER 12u  /* «despensa» */
#define GALSIM_PANEL_COMMONS 13u /* «despensa castro» */
#define GALSIM_PANEL_MOUNTAIN 14u /* «monte» */
#define GALSIM_PANEL_ZONES 15u   /* «zonas» */
#define GALSIM_PANEL_WORKS 16u   /* «obras» */
#define GALSIM_PANEL_SKILLS 17u  /* «oficios» */
#define GALSIM_PANEL_ASSEMBLY 18u /* «asamblea» */
#define GALSIM_PANEL_ORDERS 19u  /* «mis-ordenes» */
#define GALSIM_PANEL_PLAN 20u    /* «plan» (with the neighbours) */
size_t galsim_game_sheet(galsim_game* game, uint32_t kind, uint32_t id, char* out, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_GAME_H */
