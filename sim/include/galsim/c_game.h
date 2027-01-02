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
#define GALSIM_REPORT_THEFT 7u      /* the stops: a theft, what is known of a theft, the huts to place (P1480) */
#define GALSIM_REPORT_STOPS GALSIM_REPORT_THEFT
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
 * line without its «  - »; the blank lines are skipped). A theft's story is
 * one news line whose steps are joined by "\n    " (P1607). `info` may be NULL.
 * 0 if there is no such line. */
size_t galsim_game_report_line(const galsim_game* game, uint32_t part, uint32_t index, galsim_line* info, char* out,
                               size_t capacity);

/* The Cronica (decision 0102): what the interface needs of news line `index`
 * (the index of GALSIM_REPORT_NEWS) beyond galsim_line. One definition in the
 * text (news_text.cpp: news_origin, news_important); Unreal only reads it. */
#define GALSIM_NEWS_IMPORTANT 0x1u /* «Lo importante»: stays on top until looked at (the grave
                                      block, a house of ours that rations or does not reach the harvest) */
#define GALSIM_NEWS_YOURS 0x2u     /* one of its lines came of an order of yours */
#define GALSIM_NEWS_CASTRO 0x4u    /* «El castro»: about the castro (a house of ours, or not about the neighbours) */
#define GALSIM_NEWS_OUTSIDE 0x8u   /* «Vecinos»: about the neighbours or other castros */
#define GALSIM_NEWS_STORY 0x10u    /* a story (a theft and what came of it): `steps` steps */
typedef struct galsim_news {
    int64_t first_day; /* the days it tells of (a joined line or a story: the first and the last) */
    int64_t last_day;
    uint32_t flags;    /* GALSIM_NEWS_... */
    uint32_t kind;     /* the event kind of its first line (event_kinds.hpp), for its icon; 0 none */
    uint32_t story;    /* the theft case it belongs to (its number in «robos»); 0 none */
    uint32_t steps;    /* lines of the entry: 1, or the steps of a story */
    uint32_t site;     /* the site it is about, as galsim_world_site_label + 1; 0 none */
    uint32_t houses;   /* the houses it touches (galsim_game_news_houses) */
} galsim_news; /* 40 bytes */
/* 1 and the news line in `out`; 0 if there is no such line. */
int galsim_game_news(const galsim_game* game, uint32_t index, galsim_news* out);
/* The houses a news line touches (household ids, as galsim_line.who with
 * GALSIM_LINE_HOUSE), in order. Returns how many, writes up to `capacity`. */
uint32_t galsim_game_news_houses(const galsim_game* game, uint32_t index, uint32_t* out, uint32_t capacity);
/* The words of a news line, as the text writes them (no phrase is made here). */
#define GALSIM_NEWS_TEXT_WORDS 0u /* the line without its date in front (a story: its first step) */
#define GALSIM_NEWS_TEXT_WHEN 1u  /* its days, short: «14 de abril», «26–29 de marzo» */
#define GALSIM_NEWS_TEXT_TITLE 2u /* a story: what it is about («Lo de la vaca de la casa de Vecius, robada el
                                     13 de abril»); else the words */
#define GALSIM_NEWS_TEXT_STATE 3u /* a story: how it is, as «robos» says it; else empty */
#define GALSIM_NEWS_TEXT_STEP(k) (16u + 2u * (k))      /* step k of a story, without its date */
#define GALSIM_NEWS_TEXT_STEP_WHEN(k) (17u + 2u * (k)) /* the day of step k, short */
size_t galsim_game_news_text(const galsim_game* game, uint32_t index, uint32_t what, char* out, size_t capacity);

/* The warnings of the last day lived: what stops «seguir hasta aviso» (El
 * comun), each with its cause, in the words of the text. */
#define GALSIM_WARNING_DEATH 7u         /* someone of the castro died (who: the person) */
#define GALSIM_WARNING_CHEST 8u         /* a mal de pecho (who: the person) */
#define GALSIM_WARNING_ASSEMBLY_EVE 9u  /* tomorrow is the assembly */
#define GALSIM_WARNING_FOOD_LOW 10u     /* a house in escasez that does not reach the harvest (P1536; detail 1 first, 2 again; who: the house) */
#define GALSIM_WARNING_FIRE 13u         /* the fire of a burn escaped (who: the house that answers) */
#define GALSIM_WARNING_BURN_EVE 14u     /* the eve of a common burn */
#define GALSIM_WARNING_SEED_LOW 16u     /* a house short of the seed of crop `detail` in its sowing window (P1538; who: the house) */
#define GALSIM_WARNING_THEFT 100u       /* tonight they took cattle */
#define GALSIM_WARNING_THEFT_CASE 101u  /* more is known of a theft against us (who: the case number; P1441) */
#define GALSIM_WARNING_FIGHT 102u       /* a revenge announced, or one of ours in bed or dead of a fight (P1448) */
#define GALSIM_WARNING_SITE 103u        /* a house opened its hut: where? (who: the house; P1480) */
#define GALSIM_WARNING_RAID 104u        /* a party went to their castro (who: the case; P1532) */
#define GALSIM_WARNING_PLEA 105u        /* a grave dispute between houses opened or passed of moment (who: the conflict; ADR 0104) */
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
#define GALSIM_PANEL_SITES 21u   /* «sitios»: the card of the huts to place as the orders of today leave it */
#define GALSIM_PANEL_THEFTS 22u  /* «robos»: what is known of each theft and who can be asked (with the neighbours); also in Una vida */
#define GALSIM_PANEL_ME 23u      /* «yo»: the person lived (Una vida, or led from El comun), how she is and her skills */
#define GALSIM_PANEL_HOME 24u    /* «casa»: hers, where it sleeps, her small children now, its food */
#define GALSIM_PANEL_KNOWN 25u   /* «sabes»: what she has been told and what she has promised */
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

/* The catalogue of the assembly (asamblea.json): one entry per proposal offered
 * (P1819: none that no system carries out yet, galsim::proposal_offered). The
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
 * Despensa v2, D5 (despensa-v2.md §3-§5, decision 0086: without Tratos): the
 * larder by states, categories and charts, as the text shows it in «despensa»,
 * «despensa <categoría>», «grafica comida [casa] ...» and «grafica castro
 * ...». Figures and codes only; every word is the text's (galsim_game_larder_text):
 * Unreal computes no state, raya, projection nor phrase. All of it El comun
 * only (0 in Una vida, or before the larder has a day). Read only.
 */
/* The five states (larder_code), with 0 for a thing without lo justo («—»). */
#define GALSIM_LARDER_NO_STATE 0u
#define GALSIM_LARDER_SCARCE 1u   /* escasez */
#define GALSIM_LARDER_TIGHT 2u    /* justo por ahora */
#define GALSIM_LARDER_ENOUGH 3u   /* suficiente */
#define GALSIM_LARDER_BAD_YEAR 4u /* para un año malo */
#define GALSIM_LARDER_SPARE 5u    /* sobra */
#define GALSIM_LARDER_STATES 6u
/* The categories (despensa.json, codes fixed), in the order of the cards. */
#define GALSIM_LARDER_FOOD 0u
#define GALSIM_LARDER_SEED 1u
#define GALSIM_LARDER_HERD 2u
#define GALSIM_LARDER_WOOD 3u
#define GALSIM_LARDER_WORKS 4u
#define GALSIM_LARDER_CATEGORIES 5u
/* The unit of a figure. */
#define GALSIM_LARDER_UNIT_KG 0u
#define GALSIM_LARDER_UNIT_DAYS 1u    /* days of the castro's food (milk, wild, reserve) or of fire (wood) */
#define GALSIM_LARDER_UNIT_WEEKS 2u
#define GALSIM_LARDER_UNIT_HEADS 3u
#define GALSIM_LARDER_UNIT_LOADS 4u
#define GALSIM_LARDER_UNIT_PERSON 5u  /* kg per person (the charts' «por-persona») */

/* A card of the castro (the line of «despensa»). */
#define GALSIM_LARDER_CARD_APPROX 0x1u  /* the amount is said with «unos» */
#define GALSIM_LARDER_CARD_COUNTS 0x2u  /* `houses` counts (food, seed, herd) */
#define GALSIM_LARDER_CARD_ARROW 0x4u   /* food: `per_day` is said («baja unos 14 kg al día»; 0 «se mantiene») */
#define GALSIM_LARDER_CARD_STOPPED 0x8u /* works: a work short of the pile today (it goes slower; P1824) */
typedef struct galsim_larder_card {
    uint32_t category; /* GALSIM_LARDER_FOOD... */
    uint32_t state;    /* the castro's (food: of the sum; seed and herd: the worst; GALSIM_LARDER_NO_STATE «—») */
    uint32_t unit;     /* of `amount` */
    uint32_t flags;    /* GALSIM_LARDER_CARD_... */
    int64_t amount;    /* the key figure as said: food kg with the acorns, herd heads, wood days, works loads; seed 0 */
    int64_t per_day;   /* food: kg a day as said, signed (down < 0) */
    int64_t runs_out;  /* food: the world day it runs out at full ration; -1: it reaches the harvest */
    int32_t houses[GALSIM_LARDER_STATES]; /* by state: food as the table says each house; seed and herd, each house's worst */
} galsim_larder_card; /* 64 bytes */
/* 1 and the card of `category` in `out`; 0 if none (Una vida, no larder yet). */
int galsim_game_larder_card(const galsim_game* game, uint32_t category, galsim_larder_card* out);

/* A thing of the castro (the sum of its houses), exact: the food, the seed of
 * each crop, the herd of each species (GALSIM_LARDER_THINGS of galsim_larder_house). */
typedef struct galsim_larder_thing {
    uint32_t thing;   /* 0 food, 1-5 seed of each crop, 6-9 herd of each species */
    uint32_t state;
    int64_t amount;   /* food kcal (with the acorns), seed g, herd thousandths of the castro's level */
    int64_t line[4];  /* the rayas C, J, M and S in the same unit; -1: no such raya */
    int32_t houses[GALSIM_LARDER_STATES]; /* the houses in each state (exact) */
} galsim_larder_thing; /* 72 bytes */
int galsim_game_larder_thing(const galsim_game* game, uint32_t thing, galsim_larder_thing* out);

/* «Qué hay» of a category (despensa-v2 §3.2), one item per row of «despensa <categoría>». */
#define GALSIM_LARDER_ITEM_CLASS 0u     /* + food class: 0 escanda .. 4 habas, 5 carne, 6 leche, 7 del monte */
#define GALSIM_LARDER_ITEM_ACORNS 8u    /* bellota */
#define GALSIM_LARDER_ITEM_RESERVE 9u   /* reserva apartada */
#define GALSIM_LARDER_ITEM_SEED 10u     /* + crop (0-4) */
#define GALSIM_LARDER_ITEM_SPECIES 15u  /* + species (0-3: vacas, ovejas, cabras, cerdos) */
#define GALSIM_LARDER_ITEM_WOOD 19u     /* la leñera */
#define GALSIM_LARDER_ITEM_PILE 20u     /* el montón: piedra y barro */
#define GALSIM_LARDER_ITEM_APPROX 0x1u  /* said with «unos» */
#define GALSIM_LARDER_ITEM_ARROW 0x2u   /* `per_day` is said («baja unos 6 kg al día»; 0 «se mantiene») */
#define GALSIM_LARDER_ITEM_SOWN 0x4u    /* seed: sown, no state until its harvest */
#define GALSIM_LARDER_ITEM_STOPPED 0x8u /* the pile: a work stopped for want of material */
typedef struct galsim_larder_item {
    uint32_t item;    /* GALSIM_LARDER_ITEM_... */
    uint32_t unit;    /* of `amount` */
    uint32_t state;   /* seed, herd, wood and pile: the castro's; food: 0 */
    uint32_t flags;   /* GALSIM_LARDER_ITEM_... */
    int64_t amount;   /* as said */
    int64_t exact;    /* in the core's unit: kcal (food), g (seed), 256ths of a head, days (wood), thousandths of a load */
    int64_t per_day;  /* kg a day as said, signed */
    int64_t line[4];  /* wood (days) and pile (loads): the rayas C, J, M, S; -1 none; 0 for the rest */
} galsim_larder_item; /* 72 bytes */
/* Items of `category`: returns how many, writes up to `capacity`. */
uint32_t galsim_game_larder_items(const galsim_game* game, uint32_t category, galsim_larder_item* out, uint32_t capacity);

/* «Por casa» of a category (chart B, despensa-v2 §4.3), in the order of the text
 * (food: by state, then by kilos). Food: one bar of real kilos stacked by class
 * with lo justo and el margen; seed: the kilos told of each crop; herd: the
 * heads told of each species. */
#define GALSIM_LARDER_PARTS 8u
#define GALSIM_LARDER_BAR_KNOWN 0x1u  /* the state is sure (else «¿…?»: a range across two states) */
#define GALSIM_LARDER_BAR_DRAWN 0x2u  /* food: the text draws the bar (known and not «casi nada») */
#define GALSIM_LARDER_BAR_ALMOST 0x4u /* food: «casi nada» stored */
#define GALSIM_LARDER_PART_KNOWN 0x1u /* told without a range (else part..part_hi) */
#define GALSIM_LARDER_PART_SOWN 0x2u  /* seed: sown («sembrado») */
#define GALSIM_LARDER_PART_NONE 0x4u  /* seed: not sown this year; herd: no heads («—») */
typedef struct galsim_larder_bar {
    uint32_t house;   /* the household id (lowest member) */
    uint32_t members;
    uint32_t state;   /* food: as the table says it; herd: the worst species; seed: 0 */
    uint32_t flags;   /* GALSIM_LARDER_BAR_... */
    int64_t amount;   /* food: real kilos (the bar) */
    int64_t just;     /* food: lo justo in its real kilos (the mark «|») */
    int64_t margin;   /* food: el margen (the mark «:») */
    int64_t slack;    /* food: amount - just (exact; the words are GALSIM_LARDER_TEXT_BAR_SLACK) */
    int64_t part[GALSIM_LARDER_PARTS];    /* food: kg of each class 0-5; seed: kg told of each crop; herd: heads told */
    int64_t part_hi[GALSIM_LARDER_PARTS]; /* the high end of a range (= part when told) */
    uint8_t part_state[GALSIM_LARDER_PARTS]; /* seed: the state of what is told of each crop */
    uint8_t part_flags[GALSIM_LARDER_PARTS]; /* GALSIM_LARDER_PART_... */
} galsim_larder_bar; /* 192 bytes */
uint32_t galsim_game_larder_bars(const galsim_game* game, uint32_t category, galsim_larder_bar* out, uint32_t capacity);

/* A point of a chart in time (A: the food of a house or of the castro; the
 * castro's also the woodpile and the pile). `value`, `line` and `seen` in the
 * unit asked (GALSIM_LARDER_UNIT_KG, _PERSON or _DAYS), as «grafica comida» counts them. */
typedef struct galsim_larder_point {
    int64_t day;          /* world day */
    int64_t value;        /* the food with the acorns, in the unit */
    int64_t seen;         /* as the text says it (rounded with what the house tells); a range: seen..seen_hi */
    int64_t seen_hi;
    int64_t line[4];      /* the rayas C, J, M and S in the unit (0: none) */
    int64_t kcal;         /* exact: the food with the acorns (the castro's: its history) */
    int64_t line_kcal[4]; /* exact rayas (kcal; -1: no such raya) */
    int64_t need_kcal;    /* a day */
    int32_t people;
    uint8_t state;        /* of the food (today's: as every screen says it) */
    uint8_t flags;        /* GALSIM_LARDER_POINT_... */
    uint8_t wood_state;   /* the castro's points: the woodpile's */
    uint8_t stone_state;  /* the castro's points: the pile's */
    int32_t wood_days;    /* the castro's points: -1 no woodpile */
    int32_t stone_loads;  /* the castro's points */
} galsim_larder_point; /* 128 bytes */
#define GALSIM_LARDER_POINT_HARVEST 0x1u /* a harvest that day */
#define GALSIM_LARDER_POINT_RANGE 0x2u   /* said «seen–seen_hi» (a house that tells little) */
#define GALSIM_LARDER_DAILY 0u  /* the last 35 days, day by day («el último mes») */
#define GALSIM_LARDER_WEEKLY 1u /* the weeks kept (104) and today («la última estación», «el último año») */
/* The food of `house` (its household id; 0: the castro), oldest first, ending
 * today. Returns how many points, writes up to `capacity`. */
uint32_t galsim_game_larder_series(const galsim_game* game, uint32_t house, uint32_t resolution, uint32_t unit,
                                   galsim_larder_point* out, uint32_t capacity);

/* Chart D (§4.3 bis), part 1: how many houses (and people) were in each state
 * of a category (food, seed or herd) on each point, oldest first, today last. */
typedef struct galsim_larder_count {
    int64_t day;
    int32_t houses[GALSIM_LARDER_STATES];
    int32_t people[GALSIM_LARDER_STATES];
    uint32_t castro_state; /* the castro's (of the sum; the herd's worst species) */
    uint32_t reserved;
} galsim_larder_count; /* 64 bytes */
uint32_t galsim_game_larder_counts(const galsim_game* game, uint32_t category, uint32_t resolution, galsim_larder_count* out,
                                   uint32_t capacity);

/* Chart D, part 2, «Quién tira del total»: the change of each house's holgura
 * (what it has less its lo justo) from the first weekly point within the last
 * `span_days` days to today, in kg (food, seed) or heads (herd), most down first. */
typedef struct galsim_larder_pull {
    uint32_t house;      /* its household id today (GALSIM_LARDER_TEXT_HOUSE: its name) */
    uint32_t line;       /* its line in time */
    int64_t from_day;    /* the first point */
    int64_t change;      /* slack_to - slack_from */
    int64_t slack_from;
    int64_t slack_to;
} galsim_larder_pull; /* 40 bytes */
uint32_t galsim_game_larder_pulls(const galsim_game* game, uint32_t category, uint32_t span_days, galsim_larder_pull* out,
                                  uint32_t capacity);

/* The month that comes (§4.6) of the food of `house` (0: the castro): a band
 * that opens, day by day, in the unit; `seen_*` as the text says them. */
#define GALSIM_LARDER_AHEAD 30u
typedef struct galsim_larder_projection {
    int64_t day;  /* today: point k is day + 1 + k */
    int64_t lo[GALSIM_LARDER_AHEAD]; /* «si viene mal» */
    int64_t hi[GALSIM_LARDER_AHEAD]; /* «si el tiempo acompaña» */
    int64_t seen_lo[GALSIM_LARDER_AHEAD];
    int64_t seen_hi[GALSIM_LARDER_AHEAD];
    int64_t line_kcal[4]; /* the rayas at the end (kcal; -1 none) */
    uint32_t state_lo;    /* the state of each edge at the end */
    uint32_t state_hi;
    uint32_t known;       /* bit k: day k is said without «?» (a house that tells little spans more) */
    uint32_t reserved;
} galsim_larder_projection; /* 1016 bytes */
int galsim_game_larder_projection(const galsim_game* game, uint32_t house, uint32_t unit, galsim_larder_projection* out);

/* The words of the larder, as the text writes them. */
#define GALSIM_LARDER_TEXT_STATE 0u        /* index: a state, | GALSIM_LARDER_UNSURE for «¿SUFICIENTE?»: the word in capitals */
#define GALSIM_LARDER_TEXT_STATE_LOWER 1u  /* index: a state: «justo por ahora» */
#define GALSIM_LARDER_TEXT_CATEGORY 2u     /* category: its name («Comida») */
#define GALSIM_LARDER_TEXT_CARD 3u         /* category: the card's line after its word */
#define GALSIM_LARDER_TEXT_CARD_HOUSES 4u  /* category food: «casas: escasez 0 · ...» */
#define GALSIM_LARDER_TEXT_ITEM_NAME 5u    /* category, index of an item */
#define GALSIM_LARDER_TEXT_ITEM_AMOUNT 6u  /* «unos 620 kg», «3 días» */
#define GALSIM_LARDER_TEXT_ITEM_GOES 7u    /* «baja unos 6 kg al día», the seed's state, «(la norma pide 4 semanas)» */
#define GALSIM_LARDER_TEXT_BAR_NAME 8u     /* category, index of a bar: «Burnus (4)» */
#define GALSIM_LARDER_TEXT_BAR_CELL 9u     /* food: «unos 300 kg», «vive al día (la leche)»; seed: its crops; herd: its heads */
#define GALSIM_LARDER_TEXT_BAR_SLACK 10u   /* food: «unos 40 kg por encima de lo justo», «faltan unos 20 kg»; empty with a range */
#define GALSIM_LARDER_TEXT_HOUSE 11u       /* index: a household id: its name as the larder says it */
#define GALSIM_LARDER_TEXT_HARVEST 12u     /* «la siega: a finales de julio» */
#define GALSIM_LARDER_TEXT_AHEAD 13u       /* index: a house (0 the castro): «en un mes: entre ... y ...» */
#define GALSIM_LARDER_TEXT_AHEAD_NOTE 14u  /* «sin contar robos, fuegos, tratos ni lo que decida la asamblea» */
#define GALSIM_LARDER_TEXT_DAY 15u         /* index: a world day: «7-III» (the charts' axis) */
#define GALSIM_LARDER_TEXT_CARD_WORD 16u   /* category: the card's word as printed («SUFICIENTE», «—») */
#define GALSIM_LARDER_TEXT_RAYAS 17u       /* index: a house (0 the castro): «lo justo hoy: unos ... kg · el margen: ...» */
#define GALSIM_LARDER_UNSURE 0x100u
size_t galsim_game_larder_text(const galsim_game* game, uint32_t what, uint32_t category, uint32_t index, char* out,
                               size_t capacity);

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
 *
 * In El comun the same reads serve while a person is led (demo-unreal.md U4,
 * criterion 1): from «llevar 51» to «soltar» (GALSIM_LIFE_COMMON), with the
 * commands of the person mode. Nobody comes up nor chats there. After
 * «soltar» the day she was living has not been played yet: the next
 * galsim_fe_step_game plays it with what she decided.
 */
#define GALSIM_LIFE_NIGHT 3u          /* the slot after the evening */
#define GALSIM_LIFE_CHOOSING 0x1u     /* nobody led yet, or her life ended (the relay): the cards */
#define GALSIM_LIFE_LEAVING 0x2u      /* the stop before leaving for a visit (P1166): «seguir» goes */
#define GALSIM_LIFE_LEAD_STOP 0x4u    /* a theft whose party she leads: «perseguir», «encuentro» */
#define GALSIM_LIFE_DEAD 0x8u         /* she died today (the night closes her life) */
#define GALSIM_LIFE_COMMON 0x10u      /* led from El comun: «soltar» goes back to organizing */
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
    uint32_t thefts;     /* Una vida: thefts of her house, not known yet, that she decides on: galsim_game_life_theft */
} galsim_life; /* 56 bytes */
/* 1 and the state in `out` in Una vida and in El comun with somebody led; else 0. */
int galsim_game_life(const galsim_game* game, galsim_life* out);
/* The day being lived, read only (blocks 1 and 2 of everyone in each slot of
 * today, after her decisions): the copy has lived the whole day, so read the
 * slot being lived, not the states of its end. NULL while choosing or with
 * nobody led. Valid until the next galsim_game_execute. */
const galsim_world* galsim_game_life_world(galsim_game* game);
/* The person of card `index` («elegir index+1»); 0 if none. */
uint32_t galsim_game_life_card(const galsim_game* game, uint32_t index);

/* The number of the theft `index` (0..thefts-1) she can look into, as GALSIM_PANEL_THEFTS lists them:
 * «acusar <theft> <neighbour>», «ver-ganado ...», «preguntar ...» (she goes), «dejarlo <theft>»; 0 if none. */
uint32_t galsim_game_life_theft(const galsim_game* game, uint32_t index);

/* Who came up to her in the slot being lived (the core's approach_code). */
#define GALSIM_APPROACH_CARE_FOR_ME 1u /* «Quédate hoy conmigo»: «hacer cuidar» to stay */
#define GALSIM_APPROACH_ASSEMBLY 2u
#define GALSIM_APPROACH_HOW_ARE_YOU 3u
#define GALSIM_APPROACH_FOOD 4u        /* a house asks for food: «responder comida <1-3>» */
#define GALSIM_APPROACH_HELP 5u        /* «¿Me echas una mano?»: detail = the activity («hacer ...») */
#define GALSIM_APPROACH_CHAT 6u        /* detail = the chat's code (10: with a topic, see `talk`) */
#define GALSIM_APPROACH_LEND 7u        /* a kin house asks hers to lend grain (detail 0) or seed (crop + 1): «responder <1-3>» (905) */
#define GALSIM_APPROACH_TRADE 8u       /* the trade of the week offered to her house: «responder <1-2>» (914) */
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
#define GALSIM_LIFE_TEXT_LOOKED 4u   /* index: a person's id, whom she looks at: «Camalus, tu tío» (P53); 0 for herself */
#define GALSIM_LIFE_TEXT_ANSWER 0x10u /* + a (0-2), index: a chat's number; its answer as listed */
#define GALSIM_LIFE_TEXT_FOOD 0x20u   /* + a (0-2): the answers to «¿Podéis darnos algo?» or to a kin house's request (motive 7) or its trade (8) */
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

/* The sentence of the departure (the opening's title card, demo-unreal.md
 * §17.3, 4): the bytes of the intro's second line without «Semilla N. » nor
 * the tries of --pruebas; 0 for a loaded game. */
size_t galsim_game_departure(const galsim_game* game, char* out, size_t capacity);

/* The line of the firewood (P1552, demo-unreal.md §17.2): while El común has no
 * wood zone, open or marked for tomorrow, the words that send the player to
 * Zonas (the third card of day 1); 0 once there is one, and in Una vida. */
size_t galsim_game_wood_hint(const galsim_game* game, char* out, size_t capacity);

/*
 * Colocar (construccion.md 5.8, P1480-P1489; decision 0085, 46a): where each house
 * raises its hut. The houses with a hut to place today (the card of the report,
 * GALSIM_REPORT_STOPS), each solar of the castro for one of them (the stakes:
 * free or not, the state on the finial and the main reason's icon and word), the
 * sheet of a solar on hover and the words. Choosing is the text's command
 * «sitio <casa> <site>» by galsim_game_execute (never galsim_world_submit_order).
 * El comun only; read only.
 */
#define GALSIM_SITE_FREE 0u      /* it can take the hut */
#define GALSIM_SITE_TOO_SMALL 1u /* «Aqui no cabe la cabana.» (hatched) */
#define GALSIM_SITE_TAKEN 2u     /* a hut stands or will stand there (not shown) */
#define GALSIM_SITE_GOOD 0u      /* «bueno» (ramo) */
#define GALSIM_SITE_FAIR 1u      /* «sirve» (madeja) */
#define GALSIM_SITE_BAD 2u       /* «malo» (aspa) */
#define GALSIM_SITE_FLAT 0u      /* the main reason: «llano» */
#define GALSIM_SITE_SHELTER 1u   /* «abrigo» */
#define GALSIM_SITE_WATER 2u     /* «agua» */
#define GALSIM_SITE_STONE 3u     /* «piedra» */
#define GALSIM_SITE_NO_REASON 255u /* nothing in favour: no icon, «lo que queda» */
typedef struct galsim_site {
    uint32_t site;        /* its number (1 = the first solar of construccion.json): «sitio <casa> <site>» */
    int32_t x_dm;         /* from the centre of the croa, east (Unreal: X = x_dm * 10 cm) */
    int32_t y_dm;         /* north (Unreal: Y = -y_dm * 10 cm) */
    uint32_t diameter_dm; /* the largest hut it takes */
    uint8_t free;         /* GALSIM_SITE_FREE... */
    uint8_t state;        /* GALSIM_SITE_GOOD... (for that house) */
    uint8_t reason;       /* GALSIM_SITE_FLAT... or GALSIM_SITE_NO_REASON */
    uint8_t rank;         /* 1-3 among the house's marked ones (the finial and the icon); 0 a plain stake */
    uint32_t chosen_by;   /* the house given it today (household id), 0 none */
} galsim_site; /* 24 bytes */
/* The houses with a hut to place today, in the card's order (household ids):
 * returns how many, writes up to `capacity`. */
uint32_t galsim_game_site_houses(const galsim_game* game, uint32_t* out, uint32_t capacity);
/* The solars of the player's castro offered today for `house` (in the year 1, the 13 of the first
 * enclosure, P1603): returns how many, writes up to `capacity`. */
uint32_t galsim_game_sites(const galsim_game* game, uint32_t house, galsim_site* out, uint32_t capacity);
/* The sheet of a solar for a house (four lines at most, Iria's words). 0 if none. */
size_t galsim_game_site_sheet(const galsim_game* game, uint32_t house, uint32_t site, char* out, size_t capacity);
/* The word on a stake: GALSIM_SITE_LABEL_REASON + reason («llano», «abrigo»,
 * «agua», «piedra»; NO_REASON «lo que queda») or GALSIM_SITE_LABEL_STATE + state. */
#define GALSIM_SITE_LABEL_REASON 0x000u
#define GALSIM_SITE_LABEL_STATE 0x100u
size_t galsim_game_site_label(uint32_t what, char* out, size_t capacity);

/*
 * The zones on the ground (demo-unreal.md 5.1, U3; tareas-pc 3.30): the ones open
 * and the ones that tomorrow's orders mark, to paint their sites, and the words of a
 * site on hover. Marking is the text's command «zona <word> <name> [house]», with the
 * words of galsim_game_zone_text (never galsim_world_submit_order). Who has each
 * field is the mountain's (galsim_world_mountain). El comun only; read only.
 */
#define GALSIM_ZONE_FIELD 0u
#define GALSIM_ZONE_PASTURE 1u
#define GALSIM_ZONE_WOOD 2u
#define GALSIM_ZONE_HUNT 3u
#define GALSIM_ZONE_FISH 4u
#define GALSIM_ZONE_GATHER 5u
#define GALSIM_ZONE_STONE 6u
typedef struct galsim_zone {
    uint32_t id;     /* its number («zona quitar <id>»); 0 marked for tomorrow */
    uint32_t house;  /* a field: the household that took it (tomorrow's: that it is offered to); 0 none */
    uint8_t kind;    /* GALSIM_ZONE_... */
    uint8_t site;    /* as galsim_world_site_label */
    uint8_t people;  /* asked a slot; 0 who wants to */
    uint8_t stopped; /* 1 over its line: nobody is sent («parada: sobra») */
} galsim_zone; /* 12 bytes */
/* Returns how many, writes up to `capacity`. */
uint32_t galsim_game_zones(const galsim_game* game, galsim_zone* out, uint32_t capacity);
/* The kinds that can still be marked on a site, bit k = kind k (0 for an unknown site). */
uint32_t galsim_game_zone_kinds(const galsim_game* game, uint32_t site);
#define GALSIM_ZONE_TEXT_KIND 0u  /* index = kind: «Pasto» */
#define GALSIM_ZONE_TEXT_NAME 1u  /* index = site: «la vega del rio», as the command takes it */
#define GALSIM_ZONE_TEXT_SHEET 2u /* index = site: its line of «zona», tomorrow's marks, its fields and zones */
#define GALSIM_ZONE_TEXT_HOUSE 3u /* index = household id: «la casa de Vecius», to offer her a field */
#define GALSIM_ZONE_TEXT_WORD 4u  /* index = kind: its word in the command, «piedra_barro» */
size_t galsim_game_zone_text(const galsim_game* game, uint32_t what, uint32_t index, char* out, size_t capacity);

/*
 * The errands that can be asked (order 710), for a click on a person or on a site:
 * each one is a code, errand | place << 8. The words, the command and the "no"
 * already known are the text's; asking is the text's command «encargo <person>
 * <command words> <days>», or «encargo <command words> <days>», which opens the
 * card «¿A quién se lo pides?» (GALSIM_CARD_SOURCE_ERRAND_ASK). El comun only.
 */
#define GALSIM_ERRAND_ANYWHERE 0xFFFFFFFFu
/* The errands of a site (or of every place, GALSIM_ERRAND_ANYWHERE): how many, writes up to `capacity`. */
uint32_t galsim_game_errands(const galsim_game* game, uint32_t site, uint32_t* out, uint32_t capacity);
#define GALSIM_ERRAND_TEXT_NAME 0u    /* «Cazar en el bosque» */
#define GALSIM_ERRAND_TEXT_COMMAND 1u /* «cazar bosque» */
#define GALSIM_ERRAND_TEXT_NO 2u      /* what `person` would surely answer («Soy muy joven para eso»); 0 if she may go */
size_t galsim_game_errand_text(const galsim_game* game, uint32_t what, uint32_t errand, uint32_t person, char* out, size_t capacity);

/*
 * The decision cards (decision 0098, interfaz-decidir.md §4, ADR 0099): what the
 * game asks the player now, one decision a card, in the order of the queue (the
 * first is the open one; at most 3 in sight, the rest «y N más»). A card is a
 * view of the text (TextGame::cards): its words are the text's, its «¿Por qué?»
 * is the long text of today as the text writes it, and each option carries the
 * text's command that does it, composed by the core. Choosing is
 * galsim_game_choose, which runs that command through galsim_game_execute (so
 * galsim_game_text has its answer and the next card). The key is stable during
 * the day; another day's, or a card already decided, fails cleanly. El comun
 * only (Una vida: 0 cards). Read only.
 */
#define GALSIM_CARD_CHOOSE 0u   /* a dilemma, 2-4 buttons */
#define GALSIM_CARD_MAP 1u      /* many options with a place: the huts (light the terrain) */
#define GALSIM_CARD_SEQUENCE 2u /* one of several in a row: the assembly */
#define GALSIM_CARD_KNOW 3u     /* nothing to decide */
#define GALSIM_CARD_SOURCE_SITES 1u      /* the huts to place (P1480) */
#define GALSIM_CARD_SOURCE_SITE_HOUSE 2u /* the hut of one house (subject: the household id) */
#define GALSIM_CARD_SOURCE_GOAL 3u       /* the goal of the year (P1349) */
#define GALSIM_CARD_SOURCE_PROPOSAL 4u   /* a proposal for tomorrow's assembly (subject: its kind, 100-115) */
#define GALSIM_CARD_SOURCE_ASSEMBLY 5u   /* tomorrow's assembly, that opens its proposals (subject: how many) */
#define GALSIM_CARD_SOURCE_SITE_MOVE 6u  /* T1.3: the chosen site displaces a begun hut (subject: the household id) */
#define GALSIM_CARD_SOURCE_STEP 7u       /* the second step of a proposal, P1816 (subject: its kind) */
#define GALSIM_CARD_SOURCE_NOT_PASSED 8u /* T2.20: a proposal of yours that did not pass (subject: its order) */
#define GALSIM_CARD_SOURCE_FOOD 9u       /* T3.1: a house the food does not reach the harvest (subject: the household id) */
#define GALSIM_CARD_SOURCE_SEED 10u      /* T3.2: a house without the seed of a crop (subject: house | crop << 21) */
#define GALSIM_CARD_SOURCE_LIFE_LEND 11u /* T3.3, Una vida: they ask your house for food (subject: who asks) */
#define GALSIM_CARD_SOURCE_THEFT 12u       /* T4.1: tonight's theft, do you go after them? (subject: the house robbed; in Una vida, the one she leads) */
#define GALSIM_CARD_SOURCE_THEFT_MET 13u   /* T4.2: if you catch them and they stand (no option is GALSIM_OPTION_DEFAULT, P1814) */
#define GALSIM_CARD_SOURCE_THEFT_DROP 14u  /* T4.3: if they drop the cattle (GALSIM_CARD_FOLDED inside T4.2, P1815) */
#define GALSIM_CARD_SOURCE_ERRAND_NO 15u   /* T5.2: the «no» to an errand (subject: the person) */
#define GALSIM_CARD_SOURCE_FIELD_NO 16u    /* T5.3: the «no» to a field (subject: the zone) */
#define GALSIM_CARD_SOURCE_ERRAND_ASK 17u  /* T5.1: whom to ask an errand (opened by the command «encargo <qué> <lugar> <días>») */
#define GALSIM_CARD_SOURCE_ERRAND_LIST 18u /* T5.1, «Otra persona»: the list, in steps */
#define GALSIM_CARD_SOURCE_PLEA 19u        /* ADR 0104: a dispute between houses, Mediar · Zanjar · Dejarlo (subject: the conflict id) */
#define GALSIM_CARD_SOURCE_PLEA_SIDE 20u   /* its step «¿Das la razón a alguna?» */
#define GALSIM_CARD_SOURCE_PLEA_SETTLE 21u /* its step «¿Qué arreglo?» */
#define GALSIM_CARD_STOPS 0x1u  /* the card stops the time (0078) */
#define GALSIM_CARD_SHOWN 0x2u  /* one of the at most 3 in sight */
#define GALSIM_CARD_FOLDED 0x4u /* P1815: folded inside the card just before it (one line, unfolded on demand; alone if that card left) */
/* The icons of the chips (P1808), a closed list: only add. */
#define GALSIM_ICON_NONE 0u
#define GALSIM_ICON_FOOD 1u
#define GALSIM_ICON_SEED 2u
#define GALSIM_ICON_PEOPLE 3u
#define GALSIM_ICON_CHILD 4u
#define GALSIM_ICON_HUT 5u
#define GALSIM_ICON_HERD 6u
#define GALSIM_ICON_WOOD 7u
#define GALSIM_ICON_TRUST 8u
#define GALSIM_ICON_PRESTIGE 9u
#define GALSIM_ICON_DAYS 10u
#define GALSIM_ICON_DANGER 11u
#define GALSIM_ICON_TRACK 12u
#define GALSIM_ICON_SITE 13u
#define GALSIM_ICON_ASSEMBLY 14u
#define GALSIM_ICON_ZONE 15u      /* a zone or a field (ic_zona) */
#define GALSIM_CARD_OPTIONS 4u
#define GALSIM_CARD_CHIPS 3u
#define GALSIM_OPTION_DEFAULT 0x1u  /* «lo que harán»: what happens if the player does not decide */
#define GALSIM_OPTION_POSSIBLE 0x2u /* else grey, with its reason (GALSIM_CARD_TEXT_WHY_NOT) */
#define GALSIM_OPTION_OPENS 0x4u    /* it opens other cards (the huts house by house, a step of a proposal) */
#define GALSIM_OPTION_INSIST 0x8u   /* P1804: it can be insisted (galsim_game_choose_insist; its words GALSIM_CARD_LABEL_INSIST, _THEN) */
#define GALSIM_OPTION_CHIPS 0x10u   /* it has its own chips (its probe: GALSIM_CARD_TEXT_OPTION_CHIP), shown while it is selected */
#define GALSIM_CARD_REASON_NONE 0u
#define GALSIM_CARD_REASON_PROPOSALS_FULL 1u /* the assembly takes no more proposals of yours */
#define GALSIM_CARD_REASON_NO_RANK 2u        /* imposing needs «Mandas» */
#define GALSIM_CARD_REASON_NO_PRESTIGE 3u    /* not enough prestige (to impose, to open the reserve) */
#define GALSIM_CARD_REASON_NOBODY_SPARE 4u   /* no house has anything above what it needs */
#define GALSIM_CARD_REASON_NO_RESERVE 5u     /* the other houses have nothing set aside */
#define GALSIM_CARD_REASON_NOT_NOW 6u        /* the proposal cannot go to this assembly */
#define GALSIM_CARD_REASON_NOBODY_ELSE 7u    /* nobody else can go, or wants the field */
#define GALSIM_CARD_REASON_NOT_COMMANDED 8u  /* that «no» is not commanded */
#define GALSIM_CARD_REASON_FAR 9u            /* they are from far: one does not talk */
#define GALSIM_CARD_REASON_SURE_NO 10u       /* a «no» already known */
#define GALSIM_CARD_REASON_TOO_FEW 11u       /* there are not two who can go */
typedef struct galsim_card_option {
    uint8_t flags;    /* GALSIM_OPTION_... */
    uint8_t reserved;
    uint16_t reason;  /* GALSIM_CARD_REASON_... when not possible */
} galsim_card_option; /* 4 bytes */
typedef struct galsim_card {
    uint64_t key;     /* for galsim_game_choose and galsim_game_card_text; stable in the day */
    uint32_t subject; /* the household id of a hut, the kind of a proposal; 0 */
    uint8_t source;   /* GALSIM_CARD_SOURCE_... */
    uint8_t type;     /* GALSIM_CARD_CHOOSE... */
    uint8_t flags;    /* GALSIM_CARD_STOPS, GALSIM_CARD_SHOWN */
    uint8_t options;  /* 2-4 (1: GALSIM_CARD_KNOW) */
    uint8_t chips;    /* 0-3 */
    uint8_t chip_icon[GALSIM_CARD_CHIPS]; /* GALSIM_ICON_... */
    uint32_t reserved;
    galsim_card_option option[GALSIM_CARD_OPTIONS];
} galsim_card; /* 40 bytes */
/* The queue: returns how many cards, writes up to `capacity`. */
uint32_t galsim_game_cards(const galsim_game* game, galsim_card* out, uint32_t capacity);
#define GALSIM_CARD_TEXT_TITLE 0u     /* ≤ 5 words */
#define GALSIM_CARD_TEXT_SITUATION 1u
#define GALSIM_CARD_TEXT_CHIP 2u      /* index: the chip */
#define GALSIM_CARD_TEXT_VERB 3u      /* index: the option */
#define GALSIM_CARD_TEXT_THEN 4u      /* index: the option; what it will bring, as the people know it */
#define GALSIM_CARD_TEXT_WHY_NOT 5u   /* index: the option; why it cannot (empty if it can) */
#define GALSIM_CARD_TEXT_IF_NOT 6u    /* what happens if the player does not decide (without its label) */
#define GALSIM_CARD_TEXT_WHY 7u       /* «¿Por qué?»: the long text of today, as the text writes it */
#define GALSIM_CARD_TEXT_LABEL 8u     /* key ignored; index: a fixed word of the card (GALSIM_CARD_LABEL_...) */
#define GALSIM_CARD_TEXT_TODO 9u      /* key ignored; index: the item of «Lo que toca» */
#define GALSIM_CARD_TEXT_OPTION_CHIP 10u /* index: option * GALSIM_CARD_CHIPS + chip; the option's own chips (its probe) */
#define GALSIM_CARD_LABEL_IF_NOT 0u   /* «Si no decides:» */
#define GALSIM_CARD_LABEL_DEFAULT 1u  /* «lo que harán» */
#define GALSIM_CARD_LABEL_WHY 2u      /* «¿Por qué?» */
#define GALSIM_CARD_LABEL_STOPS 3u    /* «para el tiempo» */
#define GALSIM_CARD_LABEL_RUNS 4u     /* «el tiempo corre» */
#define GALSIM_CARD_LABEL_TODO 5u     /* «LO QUE TOCA» */
#define GALSIM_CARD_LABEL_CANNOT 6u   /* «no se puede» */
#define GALSIM_CARD_LABEL_MORE 7u     /* «y {n} más» (the hole as written) */
#define GALSIM_CARD_LABEL_INSIST 8u   /* «Insistir» */
#define GALSIM_CARD_LABEL_INSIST_THEN 9u /* what insisting brings («más peso; los que se oponen te escucharán menos») */
size_t galsim_game_card_text(const galsim_game* game, uint64_t key, uint32_t what, uint32_t index, char* out,
                             size_t capacity);
/* «Lo que toca» (P1810): at most 3 things the castro has pending now, each with
 * its icon and the card its «Cómo» opens (0: none; the text by
 * GALSIM_CARD_TEXT_TODO). Returns how many, writes up to `capacity`. */
typedef struct galsim_todo {
    uint64_t card;    /* the key of the card it opens, 0 none */
    uint8_t icon;     /* GALSIM_ICON_... */
    uint8_t reserved[7];
} galsim_todo; /* 16 bytes */
uint32_t galsim_game_todo(const galsim_game* game, galsim_todo* out, uint32_t capacity);
/* Chooses option `option` (0-based) of the card `key`: runs its command as
 * galsim_game_execute does (the text's answer and the next card in
 * galsim_game_text; the orders in galsim_game_orders_sent). 1 chosen; 0 if the
 * key is no longer on the queue, the option does not exist or cannot (grey), or
 * its command was refused (galsim_game_text says why); -1 no game. */
int galsim_game_choose(galsim_game* game, uint64_t key, uint32_t option);
/* The same, with the option's «Insistir» (P1804; GALSIM_OPTION_INSIST): writes «tarjeta <clave> <n> insistir». */
int galsim_game_choose_insist(galsim_game* game, uint64_t key, uint32_t option);

#ifdef __cplusplus
}
#endif

#endif /* GALSIM_C_GAME_H */
