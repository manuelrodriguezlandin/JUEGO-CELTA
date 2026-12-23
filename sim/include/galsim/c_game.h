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
#define GALSIM_LINE_HOUSE 0x4u /* `who` is a house (its household id), else a person */
#define GALSIM_LINE_JOINED 0x8u /* it joins 3 or more lines of the same kind (P1298) */
/* The block of a news line (P1297), in bits 8-11 of the flags: 1 the grave (never
 * joined nor cut), 2 what asks you to decide, 3 what changes, 4 the usual. The
 * news come in that order; 0 for the lines of the other parts. */
#define GALSIM_LINE_BLOCK(flags) (((flags) >> 8) & 0xFu)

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
    uint32_t flags; /* GALSIM_LINE_... and the block */
    uint32_t who;   /* a news line: who it is about, a person or (GALSIM_LINE_HOUSE) a house; a
                       joined line, the first of them; 0 none (the castro, the weather...) */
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
#define GALSIM_WARNING_THEFT_CASE 101u  /* more is known of a theft against us (who: the case number; P1441) */
#define GALSIM_WARNING_FIGHT 102u       /* a revenge announced, or one of ours in bed or dead of a fight (P1448) */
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

/*
 * Block 4 of the demo (demo-unreal.md 5.1): El comun. What a panel needs as
 * data (a colour, a number, a key to build a command); every phrase still
 * comes from the text (the report, galsim_game_sheet and the answer of
 * galsim_game_execute).
 *
 * Orders go through galsim_game_execute with the text's own commands
 * («proponer racion b», «zona caza bosque», «encargo 7 cazar bosque 3»,
 * «mandar 7», «imponer 2», «quemar collado 3»...), built by the front-end from
 * the keys below: the text checks them as it writes them (the sure «no», P686)
 * and answers in its words. galsim_game_orders_sent says how many orders the
 * last command gave to the world (0: none, the answer says why).
 */
uint32_t galsim_game_orders_sent(const galsim_game* game);
/* All the orders the world accepted in this game, as they go to the record. */
uint32_t galsim_game_order_count(const galsim_game* game);

/* The command of El comun (ADR 0062): prestige left today and rank. */
#define GALSIM_RANK_HEARD 0u    /* «Te oyen» */
#define GALSIM_RANK_LISTENED 1u /* «Te escuchan» */
#define GALSIM_RANK_FOLLOWED 2u /* «Te siguen» */
#define GALSIM_RANK_COMMAND 3u  /* «Mandas» */
typedef struct galsim_command {
    int32_t prestige;   /* what is left today (as the bar says it) */
    int32_t mean_trust; /* at the last close of a season */
    uint32_t rank;      /* GALSIM_RANK_... */
    uint32_t rival;     /* the rival voice (a person), 0 if none */
} galsim_command; /* 16 bytes */
/* 1 and the command in `out`; 0 without it (Una vida, or the command off). */
int galsim_game_command(const galsim_game* game, galsim_command* out);
/* The rank in the text's words («Te escuchan»). */
size_t galsim_game_rank_label(uint32_t rank, char* out, size_t capacity);

/* The larder (ADR 0076) with its lights, house by house, as «despensa» shows
 * them; the card of a house is galsim_game_sheet(GALSIM_SHEET_LARDER, house). */
#define GALSIM_LIGHT_RED 0u
#define GALSIM_LIGHT_AMBER 1u
#define GALSIM_LIGHT_GREEN 2u
#define GALSIM_LIGHT_NONE 3u
#define GALSIM_LARDER_THINGS 10u /* 0 food, 1-5 seed of each crop, 6-9 herd of each species */
typedef struct galsim_larder_house {
    uint32_t house;   /* the household id (lowest member) */
    uint32_t members;
    uint8_t light[GALSIM_LARDER_THINGS]; /* GALSIM_LIGHT_... */
    uint8_t reserved[6];
} galsim_larder_house; /* 24 bytes */
/* Houses of the player's castro: returns how many, writes up to `capacity`. */
uint32_t galsim_game_larder(const galsim_game* game, galsim_larder_house* out, uint32_t capacity);

/* The catalogue of the assembly (asamblea.json): one entry per proposal. The
 * player's command is «proponer <key> <letter>» (or «sondear», read only). */
typedef struct galsim_proposal {
    uint32_t kind;           /* order kind (100-114) */
    uint32_t options;        /* how many letters */
    uint32_t default_option; /* the letter of «lo de siempre», 0-based */
    uint32_t in_season;      /* 1 if it can go to the next assembly */
    int64_t next_assembly;   /* day of the next assembly (days elapsed); -1 none */
} galsim_proposal; /* 24 bytes */
uint32_t galsim_game_proposal_count(const galsim_game* game);
int galsim_game_proposal(const galsim_game* game, uint32_t index, galsim_proposal* out);
/* Its words: GALSIM_PROPOSAL_KEY (what «proponer» takes), GALSIM_PROPOSAL_NAME,
 * or an option: its letter (GALSIM_OPTION_LETTER + n) or its text (GALSIM_OPTION_TEXT + n). */
#define GALSIM_PROPOSAL_KEY 0u
#define GALSIM_PROPOSAL_NAME 1u
#define GALSIM_OPTION_LETTER 0x100u
#define GALSIM_OPTION_TEXT 0x200u
size_t galsim_game_proposal_text(const galsim_game* game, uint32_t index, uint32_t what, char* out, size_t capacity);

#define GALSIM_SHEET_LARDER 3u /* «despensa <casa>»: the card of a house (its household id) */
#define GALSIM_SHEET_HERD 4u   /* «ganado» of one house (its household id): the castro's lines and its own */

/*
 * Block 5 of the demo (demo-unreal.md 2.4 and 5.1): Una vida. A game created
 * with GALSIM_GAME_LIFE (galsim_fe_start_life). The player's commands are
 * those of galsim_texto in Una vida, through galsim_game_execute: «elegir 2»,
 * «llevar 51», «seguir», «hasta-que-acabe», «esperar lluvia», «hacer moler»,
 * «ir fuente», «descansar», «hablar 43 ayuda», «responder 1 2», «responder
 * comida 1», «rutina tarde moler», «no-comer», «secarse», «dormir», «velar»,
 * «perseguir ya»... In Una vida the time moves with them, slot by slot: the
 * day is lived ahead in a copy (ADR 0050) and the world (galsim_game_world)
 * stays at the day before until the night is slept.
 *
 * Unreal paints the data below (where she is, who comes up, how many answers
 * and which) and shows every phrase as the text wrote it: the view of the slot
 * or the night part by part (galsim_game_view_line), the line of each
 * approach, what each chat says and its answers (galsim_game_life_text).
 */
#define GALSIM_LIFE_NIGHT 3u          /* the slot after the evening */
#define GALSIM_LIFE_CHOOSING 0x1u     /* nobody led yet, or her life ended (the relay): the cards */
#define GALSIM_LIFE_LEAVING 0x2u      /* the stop before leaving for a visit (P1166): «seguir» goes */
#define GALSIM_LIFE_LEAD_STOP 0x4u    /* a theft whose party she leads: «perseguir», «encuentro» */
#define GALSIM_LIFE_DEAD 0x8u         /* she died today (the night closes her life) */
typedef struct galsim_life {
    int64_t day;         /* the day being lived (days elapsed of the copy) */
    uint32_t person;     /* who she is; 0 while choosing */
    uint32_t slot;       /* GALSIM_SLOT_... or GALSIM_LIFE_NIGHT */
    uint32_t activity;   /* her plan in this slot after her decisions (agenda codes); the night: 0 */
    uint32_t place;      /* the night: GALSIM_PLACE_HOME */
    uint32_t secondary;  /* done at the same time; 0 none */
    uint32_t site;       /* the site of the slot (morning and afternoon, block 2); GALSIM_NO_SITE none */
    uint32_t visiting;   /* the evening of a visit: the person she goes to see (0 none) */
    uint32_t flags;      /* GALSIM_LIFE_... */
    uint32_t approaches; /* who came up in this slot: galsim_game_life_approach 0..approaches-1 */
    uint32_t talks;      /* chats of today so far: galsim_game_life_talk 0..talks-1 (their number) */
    uint32_t cards;      /* while choosing: the cards of «¿Quién eres?» */
    uint32_t reserved;
} galsim_life; /* 56 bytes */
/* 1 and the state in `out` in Una vida; 0 in El comun or without a game. */
int galsim_game_life(const galsim_game* game, galsim_life* out);
/* The day being lived, read only (blocks 1 and 2 of everyone in each slot of
 * today, after her decisions): the copy has lived the whole day, so read the
 * slot being lived, not the states of its end. NULL while choosing or in El
 * comun. Valid until the next galsim_game_execute. */
const galsim_world* galsim_game_life_world(galsim_game* game);
/* The person of card `index` («elegir index+1»); 0 if none. */
uint32_t galsim_game_life_card(const galsim_game* game, uint32_t index);

/* Who came up to her in the slot being lived (the core's approach_code). */
#define GALSIM_APPROACH_CARE_FOR_ME 1u /* «Quédate hoy conmigo»: «hacer cuidar» to stay */
#define GALSIM_APPROACH_ASSEMBLY 2u
#define GALSIM_APPROACH_HOW_ARE_YOU 3u
#define GALSIM_APPROACH_FOOD 4u        /* a house asks for food: «responder comida <1-3>» */
#define GALSIM_APPROACH_HELP 5u        /* «¿Me echas una mano?»: detail = the activity («hacer ...») */
#define GALSIM_APPROACH_CHAT 6u        /* detail = the chat's code (10: with a topic, see `talk`) */
typedef struct galsim_approach {
    uint32_t who;
    uint32_t motive;  /* GALSIM_APPROACH_... */
    uint32_t detail;
    uint32_t cuts;    /* 1: it stopped the time; 0: said in passing */
    uint32_t talk;    /* its chat's number + 1 («responder <talk> <a>»); 0 none */
    uint32_t answers; /* bit a-1 set: answer a (1-3) is open now; 0: nothing to answer */
} galsim_approach; /* 24 bytes */
int galsim_game_life_approach(const galsim_game* game, uint32_t index, galsim_approach* out);

/* The chats of today (M2, ADR 0070), by number (the n of «responder n a» is number + 1). */
#define GALSIM_TALK_CUTS 0x1u    /* it stopped the time with its answers listed */
#define GALSIM_TALK_EVENING 0x2u /* the evening's news by the fire (P949) */
typedef struct galsim_talk {
    uint32_t who;
    uint32_t slot;
    uint32_t topic;    /* 0: a line of company, nothing to answer */
    uint32_t answers;  /* bit a-1 set: answer a (1-3) is open now */
    uint32_t answered; /* 1-3 if given today; 0 not yet (the default at night) */
    uint32_t flags;    /* GALSIM_TALK_... */
} galsim_talk; /* 24 bytes */
int galsim_game_life_talk(const galsim_game* game, uint32_t number, galsim_talk* out);

/* The words of Una vida, as the text writes them. */
#define GALSIM_LIFE_TEXT_CARD 0u     /* index: a card, its two lines (as «¿QUIÉN ERES?») */
#define GALSIM_LIFE_TEXT_APPROACH 1u /* index: an approach of this slot, its line as the slot says it */
#define GALSIM_LIFE_TEXT_SAID 2u     /* index: a chat's number, what is said (without who nor quotes) */
#define GALSIM_LIFE_TEXT_CUT 3u      /* the words of the last «(Se corta el tiempo: ...)»; 0 if none */
#define GALSIM_LIFE_TEXT_ANSWER 0x10u /* + a (0-2), index: a chat's number; its answer as listed */
#define GALSIM_LIFE_TEXT_FOOD 0x20u   /* + a (0-2): the answers to «¿Podéis darnos algo?» or to a kin house's request (motive 7) */
size_t galsim_game_life_text(const galsim_game* game, uint32_t what, uint32_t index, char* out, size_t capacity);

/* The last view of a slot or of the night, split in parts in the order it
 * writes them (a part may be empty); a new view, a new number. */
#define GALSIM_VIEW_HEADER 0u   /* «— Mañana · 21 de marzo de 300 a. C. · Comea (33 años)... —» */
#define GALSIM_VIEW_SCENE 1u    /* where, with whom, doing what; the weather (night: the day, the sleep, the meals) */
#define GALSIM_VIEW_EXPECTED 2u /* «Se espera de ti: ...» */
#define GALSIM_VIEW_DAWN 3u     /* the morning: promises, the visit, the party of a theft */
#define GALSIM_VIEW_STATE 4u    /* «Cómo estás: ...», her body, the rain */
#define GALSIM_VIEW_PEOPLE 5u   /* who comes up (night: what happened today; at the end, the stop of a theft she leads) */
#define GALSIM_VIEW_PROMPT 6u   /* «> seguir · ...» */
#define GALSIM_VIEW_PARTS 7u
typedef struct galsim_view {
    int64_t day;      /* the day lived */
    uint64_t number;  /* views written so far (1 = the first) */
    uint64_t cut_who; /* the cut that stopped the time before it (person or work, by kind) */
    uint32_t slot;    /* GALSIM_SLOT_... or GALSIM_LIFE_NIGHT */
    uint32_t lines[GALSIM_VIEW_PARTS];
    uint32_t cut;        /* 1: the time stopped here (its words: GALSIM_LIFE_TEXT_CUT) */
    uint32_t cut_kind;   /* the core's cut_code (as galsim_warning's cause) */
    uint32_t cut_detail;
    uint32_t reserved;
} galsim_view; /* 72 bytes */
int galsim_game_view(const galsim_game* game, galsim_view* out);
size_t galsim_game_view_line(const galsim_game* game, uint32_t part, uint32_t index, char* out, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_GAME_H */
