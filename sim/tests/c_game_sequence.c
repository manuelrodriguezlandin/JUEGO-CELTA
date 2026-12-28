/*
 * Block 3 of the Unreal demo (ADR 0045, P1034), in plain C11: the calls of
 * galsim/c_game.h and c_frontend.h that FGalSimWorker makes on its thread
 * (game/Plugins/GalSim/Source/GalSimRuntime/Private/GalSimWorker.cpp).
 *
 * Without arguments: the game of galsim_texto for a year, day by day with
 * «dia», reading after each day the report part by part, the warnings and the
 * people through galsim_game_world; every line the interface gives must be in
 * the text the game wrote, in order. Then the sheets and panels (read only),
 * and save, load and go on with the same reports and hashes.
 *
 * With `--guion SCRIPT --salida FILE`: plays a script of galsim_texto through
 * the interface and writes what galsim_texto would print (the ctest
 * texto_interfaz compares both byte for byte).
 * Exit code 0 on success; each failure is printed.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "galsim/c_frontend.h"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

_Static_assert(sizeof(galsim_report) == 64, "galsim_report has padding");
_Static_assert(sizeof(galsim_line) == 16, "galsim_line has padding");
_Static_assert(sizeof(galsim_warning) == 24, "galsim_warning has padding");
_Static_assert(sizeof(galsim_command) == 16 && sizeof(galsim_larder_house) == 24 && sizeof(galsim_proposal) == 24,
               "block 4 has padding");
_Static_assert(sizeof(galsim_larder_card) == 64 && sizeof(galsim_larder_item) == 72 && sizeof(galsim_larder_bar) == 192 &&
                   sizeof(galsim_larder_point) == 128 && sizeof(galsim_larder_count) == 64 && sizeof(galsim_larder_pull) == 40 &&
                   sizeof(galsim_larder_projection) == 1016,
               "the larder v2 has padding");
_Static_assert(sizeof(galsim_life) == 56 && sizeof(galsim_approach) == 24 && sizeof(galsim_talk) == 24 && sizeof(galsim_view) == 72,
               "block 5 has padding");

static int failures = 0;

static void expect(int ok, const char* text, int line) {
    if (!ok && failures < 20) fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, line, text);
    if (!ok) ++failures;
}
#define EXPECT(condition) expect((condition) ? 1 : 0, #condition, __LINE__)

#define TEXT_MAX (1u << 20)
static char text[TEXT_MAX];
static char line[TEXT_MAX];
static char other[TEXT_MAX];

/* Reads the last text of `game` into `out` (TEXT_MAX); its length. */
static size_t read_text(const galsim_game* game, char* out) {
    const size_t n = galsim_game_text(game, NULL, 0);
    EXPECT(n < TEXT_MAX);
    if (n >= TEXT_MAX) {
        out[0] = '\0';
        return 0;
    }
    EXPECT(galsim_game_text(game, out, TEXT_MAX) == n);
    return n;
}

typedef struct tally {
    uint32_t reports;
    uint32_t news;
    uint32_t hidden;
    uint32_t warnings;
    uint32_t assembly_lines;
    uint32_t eve_lines;
    uint32_t theft_lines;
    uint32_t proposed;
    /* Block 5 (Una vida). */
    uint32_t views;
    uint32_t approaches;
    uint32_t talks;
    uint32_t wheels; /* approaches with answers listed in the view (the wheel) */
    uint32_t cuts;
    uint32_t lead_stops;
    uint32_t thefts; /* looked into by who heads the house robbed, in Una vida */
    uint32_t answered;
    /* P1297, P1298: the news with who they are about, of a house, joined, grave. */
    uint32_t news_who;
    uint32_t news_house;
    uint32_t news_joined;
    uint32_t news_grave;
    /* Decision 0102 (the Cronica): lines of an order of yours, stories, with a site, of the neighbours. */
    uint32_t news_yours;
    uint32_t news_stories;
    uint32_t news_sites;
    uint32_t news_outside;
    uint32_t news_important;
} tally;

/* Decision 0102: what the Cronica reads of news line `index` (the worker's calls, FGalSimWorker::ReadNews):
 * its words and days are in the text, a story's steps too, and its houses are houses of the world. */
static void check_news(const galsim_game* game, uint32_t index, const char* said, const galsim_line* info,
                       const galsim_report* r, tally* t) {
    const galsim_world* world = galsim_game_world((galsim_game*)game);
    galsim_news n;
    char words[4096];
    uint32_t houses[64];
    uint32_t count;
    uint32_t k;
    int who_in = 0;
    memset(&n, 0, sizeof n);
    EXPECT(galsim_game_news(game, index, &n) == 1);
    EXPECT(n.first_day >= r->from_day && n.last_day <= r->day && n.first_day <= n.last_day);
    EXPECT(n.first_day <= info->day && info->day <= n.last_day);
    EXPECT((n.flags & (GALSIM_NEWS_CASTRO | GALSIM_NEWS_OUTSIDE)) != 0u);
    EXPECT(((n.flags & GALSIM_NEWS_IMPORTANT) != 0u) || GALSIM_LINE_BLOCK(info->flags) != 1u);
    EXPECT(n.steps >= 1u && (n.steps == 1u || (n.flags & GALSIM_NEWS_STORY) != 0u));
    EXPECT(n.site <= 256u);
    if (n.steps > 1u) EXPECT(strchr(said, '\n') != NULL);
    EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_WORDS, words, sizeof words) > 0u);
    EXPECT(strstr(said, words) != NULL);
    if (strstr(said, words) == NULL) fprintf(stderr, "  news words not in the line: %s | %s\n", words, said);
    EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_WHEN, words, sizeof words) > 0u);
    EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_TITLE, words, sizeof words) > 0u);
    for (k = 0; k < n.steps; ++k) {
        EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_STEP(k), words, sizeof words) > 0u);
        EXPECT(strstr(said, words) != NULL);
        EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_STEP_WHEN(k), words, sizeof words) > 0u);
    }
    EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_STEP(n.steps), words, sizeof words) == 0u);
    EXPECT(galsim_game_news_text(game, index, GALSIM_NEWS_TEXT_STEP(0) - 1u, words, sizeof words) == 0u);
    count = galsim_game_news_houses(game, index, houses, 64u);
    EXPECT(count == n.houses && galsim_game_news_houses(game, index, NULL, 0u) == count);
    for (k = 0; k < count && k < 64u; ++k) {
        EXPECT(houses[k] != 0u && galsim_world_household(world, houses[k]) == houses[k]);
        who_in = who_in || houses[k] == info->who;
    }
    /* A line about a house of ours has it among its houses. */
    if ((info->flags & GALSIM_LINE_HOUSE) != 0u && (n.flags & GALSIM_NEWS_OUTSIDE) == 0u) EXPECT(who_in);
    t->news_yours += (n.flags & GALSIM_NEWS_YOURS) != 0u ? 1u : 0u;
    t->news_stories += (n.flags & GALSIM_NEWS_STORY) != 0u ? 1u : 0u;
    t->news_sites += n.site != 0u ? 1u : 0u;
    t->news_outside += (n.flags & GALSIM_NEWS_OUTSIDE) != 0u ? 1u : 0u;
    t->news_important += (n.flags & GALSIM_NEWS_IMPORTANT) != 0u ? 1u : 0u;
}

/* The card view of galsim_texto (ADR 0099): the eve's part folds behind the cards. */
static int card_view = 0;

/* Every line of the last report is in `written` (the text of the command that
 * wrote it), in the order of the parts; the news as «  - line». With the card
 * view, the eve's houses, norms and menu fold: the open card's buttons are in
 * the text instead (ADR 0099, second part). */
static int folds_news(const galsim_game* game);
static int in_theft_why(const galsim_game* game, const char* needle);

static void check_report(const galsim_game* game, const char* written, tally* t) {
    galsim_report r;
    const char* at = written;
    uint32_t part;
    uint32_t i;
    uint32_t hidden = 0;
    uint32_t last_block = 1;
    const galsim_world* world = galsim_game_world((galsim_game*)game); /* read only */
    memset(&r, 0, sizeof r);
    EXPECT(galsim_game_report(game, &r) == 1);
    EXPECT(r.lines[GALSIM_REPORT_HEADER] == 1u);
    EXPECT(r.from_day <= r.day);
    ++t->reports;
    for (part = 0; part < GALSIM_REPORT_PARTS; ++part) {
        if (part == GALSIM_REPORT_EVE && card_view && r.lines[part] > 0u) {
            galsim_card open;
            char verb[256];
            uint32_t k;
            if (galsim_game_cards(game, &open, 1u) > 0u) {
                for (k = 0; k < open.options; ++k) {
                    EXPECT(galsim_game_card_text(game, open.key, GALSIM_CARD_TEXT_VERB, k, verb, sizeof verb) > 0u);
                    EXPECT(strstr(written, verb) != NULL);
                }
                continue;
            }
        }
        for (i = 0; i < r.lines[part]; ++i) {
            galsim_line info;
            const size_t n = galsim_game_report_line(game, part, i, &info, NULL, 0);
            EXPECT(n > 0 && n + 8 < TEXT_MAX);
            if (n == 0 || n + 8 >= TEXT_MAX) continue;
            if (part == GALSIM_REPORT_NEWS) {
                memcpy(line, "  - ", 4);
                EXPECT(galsim_game_report_line(game, part, i, &info, line + 4, TEXT_MAX - 4) == n);
                EXPECT(info.day >= r.from_day && info.day <= r.day);
                /* P1297: the four blocks in order; the kept lines are the grave ones and never cut. */
                EXPECT(GALSIM_LINE_BLOCK(info.flags) >= 1u && GALSIM_LINE_BLOCK(info.flags) <= 4u);
                EXPECT(GALSIM_LINE_BLOCK(info.flags) >= last_block);
                last_block = GALSIM_LINE_BLOCK(info.flags);
                EXPECT(((info.flags & GALSIM_LINE_KEPT) != 0) == (GALSIM_LINE_BLOCK(info.flags) == 1u));
                if (((info.flags & GALSIM_LINE_KEPT) != 0) != (GALSIM_LINE_BLOCK(info.flags) == 1u)) fprintf(stderr, "kept/block: %s\n", line);
                EXPECT((info.flags & GALSIM_LINE_SHOWN) != 0 || GALSIM_LINE_BLOCK(info.flags) == 4u);
                /* Who it is about: a person of the world, or a house by its household id. */
                if (info.who != 0u) {
                    ++t->news_who;
                    EXPECT(info.who <= (uint32_t)galsim_world_person_count(world));
                    if ((info.flags & GALSIM_LINE_HOUSE) != 0) {
                        ++t->news_house;
                        EXPECT(galsim_world_household(world, info.who) == info.who);
                    }
                } else {
                    EXPECT((info.flags & GALSIM_LINE_HOUSE) == 0);
                }
                check_news(game, i, line + 4, &info, &r, t);
                t->news_joined += (info.flags & GALSIM_LINE_JOINED) != 0 ? 1u : 0u;
                t->news_grave += GALSIM_LINE_BLOCK(info.flags) == 1u ? 1u : 0u;
                if ((info.flags & GALSIM_LINE_SHOWN) == 0) {
                    ++hidden;
                    continue;
                }
                /* ADR 0099, third part: in the card view a report with cards after it says 5 news, each by its
                   first line (a story's heading ends in « …» instead of «:»); the rest is in «novedades». */
                if (card_view && folds_news(game)) {
                    char* cut = strchr(line, '\n');
                    size_t len;
                    if (i >= 5u) continue;
                    if (cut != NULL) *cut = '\0';
                    len = strlen(line);
                    if (cut != NULL && len > 0u && line[len - 1u] == ':') line[len - 1u] = '\0';
                }
            } else {
                EXPECT(galsim_game_report_line(game, part, i, &info, line, TEXT_MAX) == n);
                EXPECT(info.day == r.day);
                EXPECT(info.flags == GALSIM_LINE_SHOWN && info.who == 0u);
                EXPECT(strchr(line, '\n') == NULL && line[0] != '\0');
            }
            {
                const char* found = strstr(at, line);
                /* The theft's stop folds behind its card in the card view (T4): its lines are in its «¿Por qué?». */
                if (found == NULL && card_view && part == GALSIM_REPORT_STOPS && in_theft_why(game, line)) continue;
                EXPECT(found != NULL);
                if (found == NULL) {
                    fprintf(stderr, "  line of part %u not in the text: %s\n", part, line);
                    continue;
                }
                at = found + strlen(line);
            }
        }
    }
    EXPECT(hidden == r.hidden);
    EXPECT(galsim_game_report_line(game, GALSIM_REPORT_PARTS, 0, NULL, NULL, 0) == 0);
    EXPECT(galsim_game_report_line(game, GALSIM_REPORT_NEWS, r.lines[GALSIM_REPORT_NEWS], NULL, NULL, 0) == 0);
    {
        galsim_news none;
        EXPECT(galsim_game_news(game, r.lines[GALSIM_REPORT_NEWS], &none) == 0);
        EXPECT(galsim_game_news(NULL, 0u, &none) == 0 && galsim_game_news(game, 0u, NULL) == 0);
        EXPECT(galsim_game_news_text(game, r.lines[GALSIM_REPORT_NEWS], GALSIM_NEWS_TEXT_WORDS, NULL, 0) == 0u);
        EXPECT(galsim_game_news_houses(NULL, 0u, NULL, 0u) == 0u);
    }
    galsim_game_report_line(game, GALSIM_REPORT_HEADER, 0, NULL, line, TEXT_MAX);
    EXPECT(strncmp(line, "== ", 3) == 0);
    t->news += r.lines[GALSIM_REPORT_NEWS];
    t->hidden += r.hidden;
    t->assembly_lines += r.lines[GALSIM_REPORT_ASSEMBLY];
    t->eve_lines += r.lines[GALSIM_REPORT_EVE];
    t->theft_lines += r.lines[GALSIM_REPORT_THEFT];
}

static void check_warnings(const galsim_game* game, int64_t today, tally* t) {
    const uint32_t count = galsim_game_warning_count(game);
    uint32_t i;
    galsim_warning w;
    for (i = 0; i < count; ++i) {
        memset(&w, 0, sizeof w);
        EXPECT(galsim_game_warning(game, i, &w) == 1);
        EXPECT(w.day == today);
        EXPECT(w.cause != 0u);
        EXPECT(galsim_game_warning_text(game, i, line, TEXT_MAX) > 0);
        if (w.cause == GALSIM_WARNING_THEFT) EXPECT(strcmp(line, "esta noche se han llevado ganado") == 0);
        ++t->warnings;
    }
    EXPECT(galsim_game_warning(game, count, &w) == 0);
}

/* ADR 0099, third part: whether the text folds the news of this report (cards printed after it: one
   that stops the time, the eve of an assembly, a proposal that did not pass) and whether a line of
   the stops is inside the «¿Por qué?» of a theft card. */
static int folds_news(const galsim_game* game) {
    galsim_card cards[16];
    const uint32_t n = galsim_game_cards(game, cards, 16u);
    uint32_t i;
    galsim_report r;
    for (i = 0; i < n && i < 16u; ++i) {
        if ((cards[i].flags & GALSIM_CARD_STOPS) != 0u || cards[i].source == GALSIM_CARD_SOURCE_NOT_PASSED) return 1;
    }
    memset(&r, 0, sizeof r);
    return n > 0u && galsim_game_report(game, &r) == 1 && r.lines[GALSIM_REPORT_EVE] > 0u;
}

static int in_theft_why(const galsim_game* game, const char* needle) {
    galsim_card cards[16];
    static char why[65536];
    const uint32_t n = galsim_game_cards(game, cards, 16u);
    uint32_t i;
    for (i = 0; i < n && i < 16u; ++i) {
        if (cards[i].source != GALSIM_CARD_SOURCE_THEFT && cards[i].source != GALSIM_CARD_SOURCE_THEFT_MET) continue;
        if (galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_WHY, 0u, why, sizeof why) > 0u && strstr(why, needle) != NULL) return 1;
    }
    return 0;
}

/* Finds `needle` in `written` from `*at` on (in order); reports it if missing. */
static void expect_in(const char* written, const char** at, const char* needle, const char* what) {
    const char* found = strstr(*at, needle);
    EXPECT(found != NULL);
    if (found == NULL) {
        fprintf(stderr, "  %s not in the text: %s\n", what, needle);
        return;
    }
    *at = found + strlen(needle);
    (void)written;
}

/* Block 5: after a command of Una vida, what FGalSimWorker::PublishLife reads.
 * Every line of a new view is in `written` (the text of the command), in order;
 * so are the line of each approach of the slot and, if it stopped the time
 * with a chat, the words of each open answer. The plan of the led person in
 * the copy (galsim_game_life_world) is the slot's. */
static void check_life(galsim_game* game, const char* written, uint64_t* last_view, tally* t) {
    galsim_life life;
    galsim_view view;
    uint32_t i;
    uint32_t k;
    memset(&life, 0, sizeof life);
    EXPECT(galsim_game_life(game, &life) == 1);
    if ((life.flags & GALSIM_LIFE_CHOOSING) != 0u) {
        EXPECT(life.person == 0u && life.cards > 0u && galsim_game_life_world(game) == NULL);
        for (i = 0; i < life.cards; ++i) {
            EXPECT(galsim_game_life_card(game, i) != 0u);
            EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_CARD, i, line, TEXT_MAX) > 0);
            if (strstr(written, "¿QUIÉN ERES?") != NULL) EXPECT(strstr(written, line) != NULL);
        }
        EXPECT(galsim_game_life_card(game, life.cards) == 0u);
        return;
    }
    EXPECT(life.person != 0u && life.slot <= GALSIM_LIFE_NIGHT);
    {
        const galsim_world* lived = galsim_game_life_world(game);
        galsim_agenda_entry entry;
        EXPECT(lived != NULL);
        EXPECT(lived != NULL && galsim_world_days_elapsed(lived) == life.day);
        memset(&entry, 0, sizeof entry);
        if (lived != NULL && life.slot < GALSIM_AGENDA_SLOTS && (life.flags & GALSIM_LIFE_DEAD) == 0u &&
            galsim_world_agenda(lived, life.person, life.slot, &entry) == 1) {
            EXPECT(entry.activity == life.activity && entry.place == life.place);
        }
    }
    memset(&view, 0, sizeof view);
    if (galsim_game_view(game, &view) == 0 || view.number == *last_view) return;
    *last_view = view.number;
    ++t->views;
    {
        const char* at = written;
        uint32_t part;
        for (part = 0; part < GALSIM_VIEW_PARTS; ++part) {
            for (i = 0; i < view.lines[part]; ++i) {
                const size_t n = galsim_game_view_line(game, part, i, NULL, 0);
                EXPECT(n > 0 && n < TEXT_MAX);
                if (n == 0 || n >= TEXT_MAX) continue;
                EXPECT(galsim_game_view_line(game, part, i, line, TEXT_MAX) == n);
                EXPECT(strchr(line, '\n') == NULL);
                expect_in(written, &at, line, "view line");
            }
        }
        EXPECT(view.lines[GALSIM_VIEW_HEADER] == 1u);
        EXPECT(galsim_game_view_line(game, GALSIM_VIEW_PARTS, 0, NULL, 0) == 0);
        galsim_game_view_line(game, GALSIM_VIEW_HEADER, 0, line, TEXT_MAX);
        EXPECT(strncmp(line, "— ", strlen("— ")) == 0);
    }
    if (view.cut != 0u) {
        ++t->cuts;
        if (galsim_game_life_text(game, GALSIM_LIFE_TEXT_CUT, 0, line, TEXT_MAX) > 0) {
            const char* found = strstr(written, line);
            const size_t lead = strlen("(Se corta el tiempo: ");
            EXPECT(found != NULL && (size_t)(found - written) >= lead &&
                   strncmp(found - lead, "(Se corta el tiempo: ", lead) == 0 && strncmp(found + strlen(line), ".)", 2) == 0);
        }
    }
    if (view.day != life.day || view.slot != life.slot) return;
    if ((life.flags & GALSIM_LIFE_LEAD_STOP) != 0u) {
        EXPECT(strstr(written, "Encabezas tú.") != NULL);
        ++t->lead_stops;
    }
    EXPECT((life.flags & GALSIM_LIFE_COMMON) == 0u || life.thefts == 0u);
    EXPECT(galsim_game_life_theft(game, life.thefts) == 0u);
    if (life.thefts > 0u) {
        /* Each one, with its number, under the thefts not known yet. */
        EXPECT(galsim_game_sheet(game, GALSIM_PANEL_THEFTS, 0, line, TEXT_MAX) > 0);
        EXPECT(strncmp(line, "ROBOS SIN AVERIGUAR", strlen("ROBOS SIN AVERIGUAR")) == 0);
        for (i = 0; i < life.thefts; ++i) {
            char head[32];
            snprintf(head, sizeof head, "\n  %u · ", (unsigned)galsim_game_life_theft(game, i));
            EXPECT(strstr(line, head) != NULL);
            ++t->thefts;
        }
    }
    for (i = 0; i < life.approaches; ++i) {
        galsim_approach a;
        memset(&a, 0, sizeof a);
        EXPECT(galsim_game_life_approach(game, i, &a) == 1);
        EXPECT(a.who != 0u && a.motive >= GALSIM_APPROACH_CARE_FOR_ME && a.motive <= GALSIM_APPROACH_TRADE);
        /* P53: whoever comes up has a name when she looks at them; she herself, none. */
        EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_LOOKED, a.who, NULL, 0) > 0);
        EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_LOOKED, life.person, NULL, 0) == 0);
        EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_APPROACH, i, line, TEXT_MAX) > 0);
        EXPECT(strstr(written, line) != NULL);
        if (strstr(written, line) == NULL) fprintf(stderr, "  approach not in the text: %s\n---\n%s\n---\n", line, written);
        ++t->approaches;
        if (a.talk != 0u) {
            galsim_talk talk;
            memset(&talk, 0, sizeof talk); /* MSVC C4701: the call may be skipped by && */
            EXPECT(a.talk <= life.talks && galsim_game_life_talk(game, a.talk - 1u, &talk) == 1);
            EXPECT(talk.who == a.who && talk.answers == a.answers);
            EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_SAID, a.talk - 1u, line, TEXT_MAX) > 0);
            EXPECT(strstr(written, line) != NULL);
            if (strstr(written, line) == NULL) fprintf(stderr, "  said not in the text: %s\n", line);
        }
        if (a.answers != 0u && a.cuts != 0u) {
            ++t->wheels;
            for (k = 0; k < 3u; ++k) {
                const uint32_t what = a.talk != 0u ? GALSIM_LIFE_TEXT_ANSWER + k : GALSIM_LIFE_TEXT_FOOD + k;
                const size_t n = galsim_game_life_text(game, what, a.talk != 0u ? a.talk - 1u : 0u, line + 4, TEXT_MAX - 4);
                EXPECT((n > 0) == (((a.answers >> k) & 1u) != 0u));
                if (n == 0) continue;
                line[0] = ' ';
                line[1] = ' ';
                line[2] = (char)('1' + k);
                line[3] = ' ';
                EXPECT(strstr(written, line) != NULL);
            }
        }
    }
    EXPECT(galsim_game_life_approach(game, life.approaches, NULL) == 0);
    for (i = 0; i < life.talks; ++i) {
        galsim_talk talk;
        memset(&talk, 0, sizeof talk);
        EXPECT(galsim_game_life_talk(game, i, &talk) == 1);
        EXPECT(talk.who != 0u && talk.slot <= life.slot && talk.answered <= 3u);
        EXPECT(galsim_game_life_text(game, GALSIM_LIFE_TEXT_SAID, i, NULL, 0) > 0);
        EXPECT(talk.topic != 0u || talk.answers == 0u);
        for (k = 0; k < 3u; ++k) {
            EXPECT((galsim_game_life_text(game, GALSIM_LIFE_TEXT_ANSWER + k, i, NULL, 0) > 0) == (((talk.answers >> k) & 1u) != 0u));
        }
    }
    t->talks = life.talks > t->talks ? life.talks : t->talks;
    EXPECT(galsim_game_life_talk(game, life.talks, NULL) == 0);
}

/* ---- Despensa v2, D5: after a command of the larder, what the interface gives
 * (galsim_game_larder_*) is what the text wrote: every word of the interface is
 * in the text and every figure is the one the text prints next to it. The test
 * may compose («E», «−», the letters of chart D); Unreal never does. */
typedef struct larder_tally {
    uint32_t cards;
    uint32_t items;
    uint32_t bars;
    uint32_t points;
    uint32_t ahead;
    uint32_t counts;
    uint32_t pulls;
} larder_tally;

static larder_tally larder_seen;

#define LARDER_MAX 512u
static galsim_larder_point larder_points[LARDER_MAX];
static galsim_larder_count larder_counts[LARDER_MAX];
static galsim_larder_bar larder_bars[64];
static galsim_larder_item larder_items[32];
static galsim_larder_pull larder_pulls[64];
static char word[4096];
static char word2[4096];

/* The words of a command, at most `max` of 128 bytes (no sscanf: MSVC C4996). */
/* Colocar (P1480-P1489): the card of the year 1 in the stops of the first report, the
 * solars of each house of it (one rank 1, words from the text, the sheet of each free one)
 * and, on a game of its own, «sitio» marks the solar as given. */
/* The zones on the ground, as the worker reads them: marked with the words of the
 * interface, they are there for tomorrow at once and open the day after. */
/* The decision cards (ADR 0099), as Unreal reads them: the queue, each card's texts and
 * «Lo que toca». With `written` (the card view's intro), the open card and the items are in
 * it. Read only: the world's hash does not move. */
static uint32_t check_cards(galsim_game* game, const char* written) {
    galsim_card cards[16];
    galsim_todo todo[4];
    const uint64_t hash = galsim_world_state_hash(galsim_game_world(game));
    const uint32_t count = galsim_game_cards(game, cards, 16u);
    const uint32_t items = galsim_game_todo(game, todo, 4u);
    uint32_t i;
    uint32_t k;
    uint32_t sight = 0;
    EXPECT(galsim_game_cards(NULL, cards, 16u) == 0u && galsim_game_todo(NULL, todo, 4u) == 0u);
    EXPECT(galsim_game_cards(game, NULL, 0u) == count && count <= 16u);
    EXPECT(items <= 3u);
    for (i = 0; i < items && i < 4u; ++i) {
        EXPECT(galsim_game_card_text(game, 0u, GALSIM_CARD_TEXT_TODO, i, line, TEXT_MAX) > 0u);
        if (written != NULL) EXPECT(strstr(written, line) != NULL);
        EXPECT(todo[i].icon <= GALSIM_ICON_ZONE);
    }
    EXPECT(galsim_game_card_text(game, 0u, GALSIM_CARD_TEXT_TODO, items, line, TEXT_MAX) == 0u);
    EXPECT(galsim_game_card_text(game, 0u, GALSIM_CARD_TEXT_LABEL, GALSIM_CARD_LABEL_IF_NOT, line, TEXT_MAX) > 0u);
    EXPECT(galsim_game_card_text(game, 0u, GALSIM_CARD_TEXT_LABEL, GALSIM_CARD_LABEL_INSIST_THEN, line, TEXT_MAX) > 0u);
    EXPECT(galsim_game_choose_insist(NULL, 0u, 0u) == -1);
    for (i = 0; i < count && i < 16u; ++i) {
        uint32_t defaults = 0;
        EXPECT((cards[i].options >= 2u || (cards[i].options == 1u && cards[i].type == GALSIM_CARD_KNOW)) && cards[i].options <= GALSIM_CARD_OPTIONS && cards[i].chips <= GALSIM_CARD_CHIPS);
        /* P1815: a card folded inside the one before it goes with it (not one of the 3). */
        {
            const int inside = (cards[i].flags & GALSIM_CARD_FOLDED) != 0u && i > 0u && cards[i - 1u].source == GALSIM_CARD_SOURCE_THEFT_MET;
            EXPECT(((cards[i].flags & GALSIM_CARD_SHOWN) != 0u) == (inside ? sight <= 3u : sight < 3u));
            sight += inside ? 0u : 1u;
        }
        EXPECT(cards[i].source >= GALSIM_CARD_SOURCE_SITES && cards[i].source <= GALSIM_CARD_SOURCE_ERRAND_LIST);
        EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_TITLE, 0u, line, TEXT_MAX) > 0u);
        EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_IF_NOT, 0u, NULL, 0) > 0u || cards[i].type == GALSIM_CARD_KNOW);
        EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_WHY, 0u, other, TEXT_MAX) > 0u);
        EXPECT(other[strlen(other) - 1u] != '\n');
        for (k = 0; k < cards[i].chips; ++k) {
            EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_CHIP, k, NULL, 0) > 0u);
            EXPECT(cards[i].chip_icon[k] != GALSIM_ICON_NONE && cards[i].chip_icon[k] <= GALSIM_ICON_ZONE);
        }
        EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_CHIP, cards[i].chips, NULL, 0) == 0u);
        for (k = 0; k < cards[i].options; ++k) {
            const uint8_t flags = cards[i].option[k].flags;
            defaults += (flags & GALSIM_OPTION_DEFAULT) != 0u ? 1u : 0u;
            EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_VERB, k, line, TEXT_MAX) > 0u);
            if (written != NULL && i == 0u) EXPECT(strstr(written, line) != NULL);  /* the open card's buttons */
            EXPECT(galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_THEN, k, NULL, 0) > 0u);
            /* A grey button says why; one that can, nothing. */
            EXPECT((galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_WHY_NOT, k, NULL, 0) > 0u) ==
                   ((flags & GALSIM_OPTION_POSSIBLE) == 0u));
            /* P1804: the probe of an option in its own chips; «Insistir» only on one that can. */
            EXPECT((galsim_game_card_text(game, cards[i].key, GALSIM_CARD_TEXT_OPTION_CHIP, k * GALSIM_CARD_CHIPS, NULL, 0) > 0u) ==
                   ((flags & GALSIM_OPTION_CHIPS) != 0u));
            if ((flags & GALSIM_OPTION_INSIST) != 0u) EXPECT((flags & GALSIM_OPTION_POSSIBLE) != 0u);
        }
        EXPECT(defaults == (cards[i].source == GALSIM_CARD_SOURCE_THEFT_MET ? 0u : 1u));  /* P1814 */
    }
    /* A key that is not on the queue: no text and no choice. */
    EXPECT(galsim_game_card_text(game, 12345u, GALSIM_CARD_TEXT_TITLE, 0u, NULL, 0) == 0u);
    EXPECT(galsim_world_state_hash(galsim_game_world(game)) == hash);
    return count;
}

static void check_zones(void) {
    char error[256];
    char command[256];
    char kind[64];
    char name[64];
    galsim_zone zones[64];
    galsim_game* game = galsim_fe_start_game(42u, GALSIM_DATA_DIR, error, sizeof error);
    const uint32_t sites = game != NULL ? galsim_world_site_count(galsim_game_world(game)) : 0u;
    uint32_t site;
    uint32_t marked = 0;
    uint32_t n;
    uint32_t i;
    EXPECT(game != NULL && sites > 0u);
    if (game == NULL) return;
    EXPECT(galsim_game_zones(game, zones, 64u) == 0u && galsim_game_zones(NULL, zones, 64u) == 0u);
    EXPECT(galsim_game_zone_kinds(game, sites) == 0u && galsim_game_zone_kinds(NULL, 0u) == 0u);
    EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_SHEET, sites, NULL, 0) == 0 && galsim_game_zone_text(game, 9u, 0u, NULL, 0) == 0);
    {
        galsim_house houses[64];
        const uint32_t count = galsim_world_houses(galsim_game_world(game), GALSIM_FE_PLAYER_SETTLEMENT, houses, 64u);
        EXPECT(count > 0u && galsim_game_zone_text(game, GALSIM_ZONE_TEXT_HOUSE, houses[0].house, line, TEXT_MAX) > 0 &&
               strncmp(line, "la casa de ", 11) == 0);
        EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_HOUSE, 0u, NULL, 0) == 0);
    }
    for (site = 0; site < sites; ++site) {
        uint32_t k;
        const uint32_t kinds = galsim_game_zone_kinds(game, site);
        EXPECT(kinds != 0u && galsim_game_zone_text(game, GALSIM_ZONE_TEXT_NAME, site, name, sizeof name) > 0);
        EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_SHEET, site, line, TEXT_MAX) > 0 && strstr(line, " min, ") != NULL);
        for (k = 0; k <= GALSIM_ZONE_STONE; ++k) {
                        if (((kinds >> k) & 1u) == 0u) continue;
            EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_KIND, k, kind, sizeof kind) > 0);
            EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_WORD, k, kind, sizeof kind) > 0 && strchr(kind, ' ') == NULL);
            snprintf(command, sizeof command, "zona %s %s", kind, name);
            EXPECT(galsim_game_execute(game, command) == 1 && galsim_game_orders_sent(game) == 1u);
            ++marked;
            EXPECT(galsim_game_zones(game, zones, 64u) == marked);
            EXPECT(zones[marked - 1u].id == 0u && zones[marked - 1u].kind == k && zones[marked - 1u].site == site);
            EXPECT(k == GALSIM_ZONE_FIELD || ((galsim_game_zone_kinds(game, site) >> k) & 1u) == 0u);
        }
        EXPECT(galsim_game_zone_text(game, GALSIM_ZONE_TEXT_SHEET, site, line, TEXT_MAX) > 0 && strstr(line, "se marcan: ") != NULL);
    }
    {
        /* The errands: every site has some, their command is the text's (the last one, asked to a grown person). */
        uint32_t errands[32];
        uint32_t some = 0;
        const uint32_t all = galsim_game_errands(game, GALSIM_ERRAND_ANYWHERE, errands, 32u);
        uint32_t id;
        uint32_t asked = 0;
        EXPECT(all > 6u && all <= 32u && galsim_game_errands(NULL, 0u, errands, 32u) == 0u);
        for (site = 0; site < sites; ++site) some += galsim_game_errands(game, site, NULL, 0) > 0u ? 1u : 0u;
        EXPECT(some > 0u);
        EXPECT(galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_NAME, 0xFFFFu, 0u, NULL, 0) == 0);
        for (i = 0; i < all && i < 32u; ++i) {
            EXPECT(galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_NAME, errands[i], 0u, line, TEXT_MAX) > 0);
            EXPECT(galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_COMMAND, errands[i], 0u, kind, sizeof kind) > 0);
        }
        for (id = 1; id <= (uint32_t)galsim_world_person_count(galsim_game_world(game)) && asked == 0u; ++id) {
            galsim_fe_person p;
            if (galsim_fe_read_person(galsim_game_world(game), id, GALSIM_FE_PLAYER_SETTLEMENT, &p) != 1) continue;
            if (galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_NO, errands[0], id, NULL, 0) != 0) continue;
            EXPECT(galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_COMMAND, errands[0], id, kind, sizeof kind) > 0);
            snprintf(command, sizeof command, "encargo %u %s 3", (unsigned)id, kind);
            EXPECT(galsim_game_execute(game, command) == 1 && galsim_game_orders_sent(game) == 1u);
            asked = id;
        }
        EXPECT(asked != 0u);
        {
            /* Without a person: the card of whom to ask is in the queue, also without the text's card view. */
            galsim_card cards[32];
            uint32_t found = 0;
            uint32_t count;
            EXPECT(galsim_game_errand_text(game, GALSIM_ERRAND_TEXT_COMMAND, errands[1], 0u, kind, sizeof kind) > 0);
            snprintf(command, sizeof command, "encargo %s 3", kind);
            EXPECT(galsim_game_execute(game, command) == 1);
            count = galsim_game_cards(game, cards, 32u);
            for (i = 0; i < count && i < 32u; ++i) found += cards[i].source == GALSIM_CARD_SOURCE_ERRAND_ASK ? 1u : 0u;
            EXPECT(found == 1u);
        }
    }
    EXPECT(galsim_fe_step_game(game) == 1);
    n = galsim_game_zones(game, zones, 64u);
    EXPECT(n > 0u && n <= marked);
    for (i = 0; i < n && i < 64u; ++i) EXPECT(zones[i].id != 0u && zones[i].kind <= GALSIM_ZONE_STONE && zones[i].site < sites);
    galsim_game_destroy(game);
}

static void check_sites(galsim_game* game) {
    uint32_t houses[32];
    galsim_site sites[64];
    char command[128];
    uint32_t n = galsim_game_site_houses(game, houses, 32u);
    uint32_t h;
    uint32_t second = 0;
    EXPECT(n > 0u && n <= 32u);
    EXPECT(galsim_game_site_label(GALSIM_SITE_LABEL_REASON + GALSIM_SITE_SHELTER, line, TEXT_MAX) > 0 && strcmp(line, "abrigo") == 0);
    EXPECT(galsim_game_site_label(GALSIM_SITE_LABEL_REASON + GALSIM_SITE_NO_REASON, line, TEXT_MAX) > 0 &&
           strcmp(line, "lo que queda") == 0);
    EXPECT(galsim_game_site_label(GALSIM_SITE_LABEL_STATE + GALSIM_SITE_FAIR, line, TEXT_MAX) > 0 && strcmp(line, "sirve") == 0);
    EXPECT(galsim_game_site_label(GALSIM_SITE_LABEL_STATE + 7u, NULL, 0) == 0 && galsim_game_site_label(9u, NULL, 0) == 0);
    for (h = 0; h < n && h < 32u; ++h) {
        const uint32_t count = galsim_game_sites(game, houses[h], sites, 64u);
        uint32_t i;
        uint32_t first = 0;
        EXPECT(count > 0u && count <= 64u);
        for (i = 0; i < count && i < 64u; ++i) {
            EXPECT(sites[i].site >= 1u && sites[i].free <= GALSIM_SITE_TAKEN && sites[i].state <= GALSIM_SITE_BAD);
            EXPECT(sites[i].reason <= GALSIM_SITE_STONE || sites[i].reason == GALSIM_SITE_NO_REASON);
            EXPECT(sites[i].rank == 0u || sites[i].free == GALSIM_SITE_FREE);
            if (sites[i].rank == 1u) ++first;
            if (sites[i].rank == 2u && h == 0u) second = sites[i].site;
            if (sites[i].free == GALSIM_SITE_FREE) {
                EXPECT(galsim_game_site_sheet(game, houses[h], sites[i].site, line, TEXT_MAX) > 0);
                EXPECT(strncmp(line, "SITIO PARA LA CASA DE ", 22) == 0 && strstr(line, "La casa: «") != NULL);
            }
        }
        EXPECT(first == 1u);
    }
    EXPECT(galsim_game_site_sheet(game, houses[0], 0u, NULL, 0) == 0 && galsim_game_sites(NULL, houses[0], sites, 64u) == 0u);
    EXPECT(galsim_game_report_line(game, GALSIM_REPORT_STOPS, 0, NULL, line, TEXT_MAX) > 0 &&
           strcmp(line, "LAS CABAÑAS DEL CERRO NUEVO") == 0);
    {
        char error[256];
        galsim_game* other_game = galsim_fe_start_game(42u, GALSIM_DATA_DIR, error, sizeof error);
        uint32_t count;
        uint32_t i;
        uint32_t given = 0;
        EXPECT(other_game != NULL && second != 0u);
        if (other_game == NULL) return;
        snprintf(command, sizeof command, "sitio %u %u", (unsigned)houses[0], (unsigned)second);
        EXPECT(galsim_game_execute(other_game, command) == 1 && galsim_game_orders_sent(other_game) == 1u);
        count = galsim_game_sites(other_game, houses[1], sites, 64u);
        for (i = 0; i < count && i < 64u; ++i) {
            if (sites[i].site == second) given = sites[i].chosen_by;
        }
        EXPECT(given == houses[0]);
        /* The card after the order (the one of the report is of the morning): that house has its site. */
        EXPECT(galsim_game_sheet(game, GALSIM_PANEL_SITES, 0, line, TEXT_MAX) > 0 && strstr(line, "→ sin elegir") != NULL);
        given = 0;
        for (count = 0; line[count] != '\0'; ++count) given += strncmp(line + count, "→ sin elegir", strlen("→ sin elegir")) == 0;
        EXPECT(given == n);
        EXPECT(galsim_game_sheet(other_game, GALSIM_PANEL_SITES, 0, line, TEXT_MAX) > 0);
        for (count = 0; line[count] != '\0'; ++count) given -= strncmp(line + count, "→ sin elegir", strlen("→ sin elegir")) == 0;
        EXPECT(given == 1u);
        galsim_game_destroy(other_game);
    }
}

static int split_words(const char* s, char (*out)[128], int max) {
    int n = 0;
    while (*s != '\0' && n < max) {
        size_t len = 0;
        while (*s == ' ' || *s == '\t') ++s;
        if (*s == '\0') break;
        while (s[len] != '\0' && s[len] != ' ' && s[len] != '\t') ++len;
        if (len > 127u) len = 127u;
        memcpy(out[n], s, len);
        out[n][len] = '\0';
        s += len;
        while (*s != '\0' && *s != ' ' && *s != '\t') ++s;
        ++n;
    }
    return n;
}

/* Reads a word of the larder into `out` (4096); its length. */
static size_t larder_word(const galsim_game* game, uint32_t what, uint32_t category, uint32_t index, char* out) {
    const size_t n = galsim_game_larder_text(game, what, category, index, NULL, 0);
    EXPECT(n < 4096u);
    if (n >= 4096u) {
        out[0] = '\0';
        return 0;
    }
    EXPECT(galsim_game_larder_text(game, what, category, index, out, 4096u) == n);
    return n;
}

/* The row of `written` that starts with " <label>" at or after `from` (and before `to`, if not NULL); NULL if none. */
static const char* larder_line(const char* from, const char* to, const char* label) {
    const char* at = from;
    const size_t n = strlen(label);
    while ((at = strstr(at, label)) != NULL && (to == NULL || at < to)) {
        if (at > from && at[-1] == ' ' && (at - 1 == from || at[-2] == '\n') && at[n] == ' ') return at;
        at += n;
    }
    return NULL;
}

/* `needle` is inside the row that starts at `row`. */
static int in_line(const char* row, const char* needle) {
    const char* end = strchr(row, '\n');
    const char* found = strstr(row, needle);
    return found != NULL && (end == NULL || found < end);
}

static const char* larder_after(const char* written, const char* needle) {
    const char* at = strstr(written, needle);
    EXPECT(at != NULL);
    if (at == NULL) fprintf(stderr, "  larder: not in the text: %s\n", needle);
    return at != NULL ? at : written;
}

static void check_larder_cards(const galsim_game* game, const char* written) {
    const char* at = larder_after(written, "DESPENSA DE ");
    uint32_t category;
    char figure[64];
    for (category = 0; category < GALSIM_LARDER_CATEGORIES; ++category) {
        galsim_larder_card card;
        uint32_t s;
        int32_t houses = 0;
        memset(&card, 0, sizeof card);
        if (galsim_game_larder_card(game, category, &card) == 0) {
            EXPECT(category == GALSIM_LARDER_WOOD); /* the only card that may be missing: no woodpile */
            continue;
        }
        ++larder_seen.cards;
        EXPECT(card.category == category && card.state < GALSIM_LARDER_STATES);
        larder_word(game, GALSIM_LARDER_TEXT_CATEGORY, category, 0, word);
        expect_in(written, &at, word, "card name");
        if (larder_word(game, GALSIM_LARDER_TEXT_CARD_WORD, category, 0, word) > 0) expect_in(written, &at, word, "card word");
        if (card.state != GALSIM_LARDER_NO_STATE) {
            larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, card.state, word2);
            EXPECT(strcmp(word, word2) == 0);
        }
        larder_word(game, GALSIM_LARDER_TEXT_CARD, category, 0, word);
        expect_in(written, &at, word, "card row");
        /* The figure of the card, as its row says it. */
        if (category == GALSIM_LARDER_FOOD) {
            snprintf(figure, sizeof figure, "%s%lld kg", (card.flags & GALSIM_LARDER_CARD_APPROX) != 0u ? "unos " : " ", (long long)card.amount);
            EXPECT(strstr(word, figure) != NULL);
            if ((card.flags & GALSIM_LARDER_CARD_ARROW) != 0u) {
                snprintf(figure, sizeof figure, "%lld kg al día", (long long)(card.per_day < 0 ? -card.per_day : card.per_day));
                EXPECT(card.per_day == 0 ? strstr(word, "se mantiene") != NULL : strstr(word, figure) != NULL);
                EXPECT(card.per_day >= 0 || strstr(word, " baja ") != NULL);
            }
            EXPECT((card.runs_out >= 0) == (strstr(word, "se acaba ") != NULL));
            larder_word(game, GALSIM_LARDER_TEXT_CARD_HOUSES, category, 0, word);
            expect_in(written, &at, word, "card houses");
            for (s = GALSIM_LARDER_SCARCE; s < GALSIM_LARDER_STATES; ++s) {
                larder_word(game, GALSIM_LARDER_TEXT_STATE_LOWER, 0, s, word2);
                snprintf(figure, sizeof figure, " %d", card.houses[s]);
                {
                    const char* w = strstr(word, word2);
                    EXPECT(w != NULL && strncmp(w + strlen(word2), figure, strlen(figure)) == 0);
                }
            }
        } else if (category == GALSIM_LARDER_WOOD) {
            if (card.amount == 1) snprintf(figure, sizeof figure, "un día");
            else if (card.amount == 0) snprintf(figure, sizeof figure, "vacía");
            else snprintf(figure, sizeof figure, "%lld días", (long long)card.amount);
            EXPECT(strstr(word, figure) != NULL);
        } else if (category == GALSIM_LARDER_WORKS) {
            snprintf(figure, sizeof figure, "piedra y barro: %lld carga", (long long)card.amount);
            EXPECT(strncmp(word, figure, strlen(figure)) == 0);
            /* P1824: the pile short does not stop the work, it goes slower («va despacio»). */
            EXPECT(((card.flags & GALSIM_LARDER_CARD_STOPPED) != 0u) == (strstr(word, "va despacio") != NULL));
        }
        if ((card.flags & GALSIM_LARDER_CARD_COUNTS) != 0u) {
            for (s = 0; s < GALSIM_LARDER_STATES; ++s) houses += card.houses[s];
            EXPECT(houses == (int32_t)galsim_game_larder_bars(game, GALSIM_LARDER_FOOD, NULL, 0));
        }
    }
    {
        galsim_larder_thing thing;
        uint32_t k;
        for (k = 0; k < GALSIM_LARDER_THINGS; ++k) EXPECT(galsim_game_larder_thing(game, k, &thing) == 1 && thing.thing == k);
        EXPECT(galsim_game_larder_thing(game, GALSIM_LARDER_THINGS, &thing) == 0);
    }
}

static void check_larder_category(const galsim_game* game, const char* written, uint32_t category) {
    const char* start = larder_after(written, " · día ");
    const char* at = start;
    const uint32_t items = galsim_game_larder_items(game, category, larder_items, 32u);
    const uint32_t bars = category <= GALSIM_LARDER_HERD ? galsim_game_larder_bars(game, category, larder_bars, 64u) : 0u;
    char figure[64];
    uint32_t i;
    EXPECT(items <= 32u && bars <= 64u);
    for (i = 0; i < items && i < 32u; ++i) {
        const galsim_larder_item* it = &larder_items[i];
        ++larder_seen.items;
        larder_word(game, GALSIM_LARDER_TEXT_ITEM_AMOUNT, category, i, word2);
        if (category == GALSIM_LARDER_HERD) {
            /* The herd's «qué hay» is the card's: «14 vacas». */
            snprintf(figure, sizeof figure, "%lld ", (long long)it->amount);
            EXPECT(strncmp(word2, figure, strlen(figure)) == 0);
            continue;
        }
        if (category >= GALSIM_LARDER_WOOD) {
            /* The commons, as «despensa castro» says them. */
            EXPECT(galsim_game_larder_text(game, GALSIM_LARDER_TEXT_ITEM_NAME, category, i, word, 4096u) > 0);
            snprintf(figure, sizeof figure, "%lld", (long long)it->amount);
            EXPECT(strstr(at, word) != NULL && strstr(word2, figure) != NULL);
            continue;
        }
        larder_word(game, GALSIM_LARDER_TEXT_ITEM_NAME, category, i, word);
        EXPECT(strstr(start, word) != NULL);
        EXPECT(strstr(start, word2) != NULL);
        snprintf(figure, sizeof figure, "%lld", (long long)it->amount);
        EXPECT(it->amount == 0 || strstr(word2, figure) != NULL);
        if ((it->flags & GALSIM_LARDER_ITEM_APPROX) != 0u) EXPECT(strncmp(word2, "unos ", 5) == 0);
        if (larder_word(game, GALSIM_LARDER_TEXT_ITEM_GOES, category, i, word) > 0) {
            EXPECT(strstr(start, word) != NULL);
            if ((it->flags & GALSIM_LARDER_ITEM_ARROW) != 0u && it->per_day != 0) {
                snprintf(figure, sizeof figure, "%lld kg al día", (long long)(it->per_day < 0 ? -it->per_day : it->per_day));
                EXPECT(strstr(word, figure) != NULL);
            }
            if (category == GALSIM_LARDER_SEED && it->state != GALSIM_LARDER_NO_STATE) {
                larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, it->state, word2);
                EXPECT(strcmp(word, word2) == 0);
            }
        }
    }
    /* «Por casa»: each house in the text's order, its name, its word and its cell. */
    at = strstr(start, " Por casa");
    EXPECT(bars == 0u || at != NULL);
    for (i = 0; at != NULL && i < bars && i < 64u; ++i) {
        const galsim_larder_bar* b = &larder_bars[i];
        ++larder_seen.bars;
        larder_word(game, GALSIM_LARDER_TEXT_BAR_NAME, category, i, word);
        expect_in(written, &at, word, "bar name");
        snprintf(figure, sizeof figure, " (%u)", b->members);
        EXPECT(strstr(word, figure) != NULL);
        if (category != GALSIM_LARDER_SEED) {
            if (category == GALSIM_LARDER_FOOD) {
                larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, b->state | ((b->flags & GALSIM_LARDER_BAR_KNOWN) != 0u ? 0u : GALSIM_LARDER_UNSURE), word);
                expect_in(written, &at, word, "bar word");
            }
            larder_word(game, GALSIM_LARDER_TEXT_BAR_CELL, category, i, word);
            expect_in(written, &at, word, "bar cell");
            if (category == GALSIM_LARDER_HERD && b->state != GALSIM_LARDER_NO_STATE) {
                larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, b->state | ((b->flags & GALSIM_LARDER_BAR_KNOWN) != 0u ? 0u : GALSIM_LARDER_UNSURE), word);
                expect_in(written, &at, word, "bar word");
            }
        } else {
            larder_word(game, GALSIM_LARDER_TEXT_BAR_CELL, category, i, word);
            expect_in(written, &at, word, "bar cell");
        }
        if (category == GALSIM_LARDER_FOOD) {
            EXPECT(b->slack == b->amount - b->just && b->just <= b->margin);
            EXPECT(((b->flags & GALSIM_LARDER_BAR_DRAWN) != 0u) == ((b->flags & GALSIM_LARDER_BAR_KNOWN) != 0u && (b->flags & GALSIM_LARDER_BAR_ALMOST) == 0u));
            /* The drawn bar ends at the row's end: «|» and «:» inside it. */
            if ((b->flags & GALSIM_LARDER_BAR_DRAWN) != 0u) EXPECT(in_line(at, "|") && in_line(at, ":"));
        }
    }
}

/* «grafica comida [casa] [mes|estacion|anio] [sin-prevision] [por-persona|dias]». */
static void check_larder_chart(const galsim_game* game, const char* written, const char* command) {
    char words[8][128];
    int n = 0;
    int i;
    int64_t span = 30;
    int forecast = 1;
    uint32_t unit = GALSIM_LARDER_UNIT_KG;
    uint32_t house = 0;
    const int64_t today = galsim_world_days_elapsed(galsim_game_world((galsim_game*)game));
    const char* chart = larder_after(written, "COMIDA D");
    const char* ahead_at = strstr(chart, " · el mes que viene (");
    uint32_t count;
    uint32_t k;
    char figure[128];
    memset(words, 0, sizeof words);
    n = split_words(command, words, 8);
    for (i = 2; i < n; ++i) {
        if (strcmp(words[i], "estacion") == 0) span = 91;
        else if (strcmp(words[i], "anio") == 0) span = 365;
        else if (strcmp(words[i], "mes") == 0) span = 30;
        else if (strcmp(words[i], "sin-prevision") == 0) forecast = 0;
        else if (strcmp(words[i], "por-persona") == 0) unit = GALSIM_LARDER_UNIT_PERSON;
        else if (strcmp(words[i], "dias") == 0) unit = GALSIM_LARDER_UNIT_DAYS;
        else {
            /* A house by its name, as the larder says it. */
            const uint32_t bars = galsim_game_larder_bars(game, GALSIM_LARDER_FOOD, larder_bars, 64u);
            uint32_t b;
            for (b = 0; b < bars && b < 64u; ++b) {
                larder_word(game, GALSIM_LARDER_TEXT_HOUSE, 0, larder_bars[b].house, word);
                if (strcmp(word, words[i]) == 0) house = larder_bars[b].house;
            }
            EXPECT(house != 0u);
        }
    }
    count = galsim_game_larder_series(game, house, GALSIM_LARDER_WEEKLY, unit, larder_points, LARDER_MAX);
    EXPECT(count > 0u && count <= LARDER_MAX && larder_points[count - 1u].day == today);
    for (k = 0; k < count && k < LARDER_MAX; ++k) {
        const galsim_larder_point* p = &larder_points[k];
        const char* row;
        if (p->day < today - span) continue;
        larder_word(game, GALSIM_LARDER_TEXT_DAY, 0, (uint32_t)p->day, word);
        row = larder_line(chart, ahead_at, word);
        EXPECT(p->day != today || row != NULL);
        if (row == NULL) continue; /* the last year shows one point a month */
        ++larder_seen.points;
        if ((p->flags & GALSIM_LARDER_POINT_RANGE) != 0u) {
            snprintf(figure, sizeof figure, " %lld–%lld ", (long long)p->seen, (long long)p->seen_hi);
        } else {
            snprintf(figure, sizeof figure, " %lld ", (long long)p->seen);
        }
        EXPECT(in_line(row, figure));
        if (!in_line(row, figure)) fprintf(stderr, "  chart point %s: %s not in the row\n", word, figure);
        if (p->state != GALSIM_LARDER_NO_STATE) {
            larder_word(game, GALSIM_LARDER_TEXT_STATE_LOWER, 0, p->state, word2);
            EXPECT(in_line(row, word2));
        }
        EXPECT(in_line(row, "← hoy") == (p->day == today));
    }
    if (forecast) {
        galsim_larder_projection proj;
        static const uint32_t days[4] = {6u, 13u, 20u, 29u};
        memset(&proj, 0, sizeof proj);
        EXPECT(galsim_game_larder_projection(game, house, unit, &proj) == 1 && proj.day == today);
        EXPECT(ahead_at != NULL);
        larder_word(game, GALSIM_LARDER_TEXT_AHEAD_NOTE, 0, 0, word);
        EXPECT(strstr(chart, word) != NULL);
        for (k = 0; ahead_at != NULL && k < 4u; ++k) {
            const char* row;
            larder_word(game, GALSIM_LARDER_TEXT_DAY, 0, (uint32_t)(today + days[k] + 1), word);
            row = larder_line(ahead_at, NULL, word);
            EXPECT(row != NULL);
            if (row == NULL) continue;
            ++larder_seen.ahead;
            snprintf(figure, sizeof figure, " %lld–%lld%s", (long long)proj.seen_lo[days[k]], (long long)proj.seen_hi[days[k]],
                     ((proj.known >> days[k]) & 1u) != 0u ? " " : " ?");
            EXPECT(in_line(row, figure));
            EXPECT(proj.lo[days[k]] <= proj.hi[days[k]] && proj.seen_lo[days[k]] <= proj.seen_hi[days[k]]);
        }
        if (unit == GALSIM_LARDER_UNIT_KG) {
            larder_word(game, GALSIM_LARDER_TEXT_AHEAD, 0, house, word);
            EXPECT(ahead_at != NULL && strstr(ahead_at, word) != NULL);
        }
    } else {
        EXPECT(ahead_at == NULL);
    }
    if (unit == GALSIM_LARDER_UNIT_KG && larder_word(game, GALSIM_LARDER_TEXT_RAYAS, 0, house, word) > 0) EXPECT(strstr(chart, word) != NULL);
}

/* «grafica castro [categoría] [mes|estacion|anio]». */
static void check_larder_castro(const galsim_game* game, const char* written, const char* command) {
    char words[6][128];
    int n = 0;
    int i;
    int64_t span = 30;
    uint32_t category = GALSIM_LARDER_FOOD;
    const int64_t today = galsim_world_days_elapsed(galsim_game_world((galsim_game*)game));
    const char* chart = larder_after(written, "EL CASTRO EN CONJUNTO");
    const char* pulls_at = strstr(chart, " Quién tira del total (");
    uint32_t count;
    uint32_t k;
    char figure[128];
    memset(words, 0, sizeof words);
    n = split_words(command, words, 6);
    for (i = 2; i < n; ++i) {
        if (strcmp(words[i], "estacion") == 0) span = 91;
        else if (strcmp(words[i], "anio") == 0) span = 365;
        else if (strcmp(words[i], "simiente") == 0) category = GALSIM_LARDER_SEED;
        else if (strcmp(words[i], "ganado") == 0) category = GALSIM_LARDER_HERD;
    }
    count = galsim_game_larder_counts(game, category, GALSIM_LARDER_WEEKLY, larder_counts, LARDER_MAX);
    EXPECT(count > 0u && count <= LARDER_MAX && larder_counts[count - 1u].day == today);
    for (k = 0; k < count && k < LARDER_MAX; ++k) {
        const galsim_larder_count* c = &larder_counts[k];
        static const char letter[GALSIM_LARDER_STATES] = {'.', 'E', 'J', 'S', 'A', 'O'};
        char letters[128];
        size_t at = 0;
        uint32_t s;
        const char* row;
        if (c->day < today - span) continue;
        larder_word(game, GALSIM_LARDER_TEXT_DAY, 0, (uint32_t)c->day, word);
        row = larder_line(chart, pulls_at, word);
        EXPECT(c->day != today || row != NULL);
        if (row == NULL) continue;
        ++larder_seen.counts;
        for (s = GALSIM_LARDER_SCARCE; s < GALSIM_LARDER_STATES; ++s) {
            int32_t h;
            for (h = 0; h < c->houses[s] && at + 1 < sizeof letters; ++h) letters[at++] = letter[s];
        }
        letters[at] = '\0';
        if (at > 0) EXPECT(in_line(row, letters));
        if (c->castro_state != GALSIM_LARDER_NO_STATE) {
            larder_word(game, GALSIM_LARDER_TEXT_STATE_LOWER, 0, c->castro_state, word2);
            EXPECT(in_line(row, word2));
        }
    }
    count = galsim_game_larder_pulls(game, category, (uint32_t)span, larder_pulls, 64u);
    EXPECT((count > 0u) == (pulls_at != NULL));
    {
        const char* at = pulls_at != NULL ? pulls_at : chart;
        int64_t total = 0;
        for (k = 0; k < count && k < 64u; ++k) {
            const galsim_larder_pull* p = &larder_pulls[k];
            ++larder_seen.pulls;
            EXPECT(p->change == p->slack_to - p->slack_from && p->from_day < today);
            EXPECT(k == 0u || larder_pulls[k - 1u].change <= p->change);
            total += p->change;
            larder_word(game, GALSIM_LARDER_TEXT_HOUSE, 0, p->house, word);
            expect_in(written, &at, word, "pull name");
            snprintf(figure, sizeof figure, "%s%lld%s", p->change < 0 ? "−" : "+", (long long)(p->change < 0 ? -p->change : p->change),
                     category == GALSIM_LARDER_HERD ? " cabezas" : " kg");
            EXPECT(in_line(at, figure));
        }
        if (pulls_at != NULL) {
            snprintf(figure, sizeof figure, "el castro, %s%lld%s):", total < 0 ? "−" : "+", (long long)(total < 0 ? -total : total),
                     category == GALSIM_LARDER_HERD ? " cabezas" : " kg");
            EXPECT(in_line(pulls_at, figure));
        }
    }
}

/* The larder as FGalSimWorker::PublishLarder reads it with the panel open (the
 * order of c_frontend.h): every call answers, its words exist and the figures
 * hold together; nothing changes in the game. */
static void read_larder_as_worker(galsim_game* game, uint32_t house) {
    const uint64_t hash = galsim_world_state_hash(galsim_game_world(game));
    static const uint32_t spans[3] = {30u, 91u, 365u};
    uint32_t category;
    uint32_t i;
    uint32_t k;
    for (category = 0; category < GALSIM_LARDER_CATEGORIES; ++category) {
        galsim_larder_card card;
        uint32_t n;
        memset(&card, 0, sizeof card);
        if (galsim_game_larder_card(game, category, &card) != 0) {
            EXPECT(larder_word(game, GALSIM_LARDER_TEXT_CATEGORY, category, 0, word) > 0);
            EXPECT(larder_word(game, GALSIM_LARDER_TEXT_CARD, category, 0, word) > 0);
            EXPECT((larder_word(game, GALSIM_LARDER_TEXT_CARD_HOUSES, category, 0, word) > 0) == (category == GALSIM_LARDER_FOOD));
            ++larder_seen.cards;
        }
        n = galsim_game_larder_items(game, category, larder_items, 32u);
        EXPECT(n <= 32u);
        for (i = 0; i < n && i < 32u; ++i) EXPECT(larder_word(game, GALSIM_LARDER_TEXT_ITEM_NAME, category, i, word) > 0);
        EXPECT(galsim_game_larder_text(game, GALSIM_LARDER_TEXT_ITEM_NAME, category, n, NULL, 0) == 0);
        if (category > GALSIM_LARDER_HERD) {
            EXPECT(galsim_game_larder_bars(game, category, NULL, 0) == 0u && galsim_game_larder_counts(game, category, 0u, NULL, 0) == 0u);
            continue;
        }
        n = galsim_game_larder_bars(game, category, larder_bars, 64u);
        EXPECT(n > 0u && n <= 64u);
        for (i = 0; i < n && i < 64u; ++i) {
            EXPECT(larder_word(game, GALSIM_LARDER_TEXT_BAR_NAME, category, i, word) > 0);
            EXPECT(larder_word(game, GALSIM_LARDER_TEXT_BAR_CELL, category, i, word) > 0);
            EXPECT(galsim_world_household(galsim_game_world(game), larder_bars[i].house) == larder_bars[i].house);
        }
        for (k = 0; k < 2u; ++k) {
            const uint32_t rows = galsim_game_larder_counts(game, category, k, larder_counts, LARDER_MAX);
            EXPECT(rows > 0u && rows <= LARDER_MAX);
            if (rows > 0u && rows <= LARDER_MAX) {
                int32_t total = 0;
                uint32_t s;
                for (s = 0; s < GALSIM_LARDER_STATES; ++s) total += larder_counts[rows - 1u].houses[s];
                EXPECT(total == (int32_t)n); /* today: every house of chart B */
            }
        }
        for (k = 0; k < 3u; ++k) {
            const uint32_t pulls = galsim_game_larder_pulls(game, category, spans[k], larder_pulls, 64u);
            EXPECT(pulls <= n);
            for (i = 0; i < pulls && i < 64u; ++i) EXPECT(larder_word(game, GALSIM_LARDER_TEXT_HOUSE, 0, larder_pulls[i].house, word) > 0);
        }
        ++larder_seen.bars;
    }
    for (k = 0; k < 2u; ++k) {
        const uint32_t who = k == 0u ? 0u : house;
        uint32_t unit;
        for (unit = 0; unit <= GALSIM_LARDER_UNIT_PERSON; ++unit) {
            galsim_larder_projection proj;
            const uint32_t daily = galsim_game_larder_series(game, who, GALSIM_LARDER_DAILY, unit, larder_points, LARDER_MAX);
            const int chart = unit == GALSIM_LARDER_UNIT_KG || unit == GALSIM_LARDER_UNIT_DAYS || unit == GALSIM_LARDER_UNIT_PERSON;
            memset(&proj, 0, sizeof proj);
            EXPECT((daily > 0u) == chart);
            if (!chart) {
                EXPECT(galsim_game_larder_projection(game, who, unit, &proj) == 0);
                continue;
            }
            EXPECT(daily <= 35u && larder_points[daily - 1u].day == galsim_world_days_elapsed(galsim_game_world(game)));
            for (i = 1; i < daily; ++i) EXPECT(larder_points[i].day == larder_points[i - 1u].day + 1);
            EXPECT(galsim_game_larder_series(game, who, GALSIM_LARDER_WEEKLY, unit, larder_points, LARDER_MAX) > 0u);
            EXPECT(galsim_game_larder_projection(game, who, unit, &proj) == 1);
            for (i = 0; i < GALSIM_LARDER_AHEAD; ++i) EXPECT(proj.lo[i] <= proj.hi[i]);
            ++larder_seen.ahead;
        }
        EXPECT(larder_word(game, GALSIM_LARDER_TEXT_AHEAD, 0, who, word) > 0);
        EXPECT(larder_word(game, GALSIM_LARDER_TEXT_RAYAS, 0, who, word) > 0);
    }
    EXPECT(galsim_game_larder_series(game, 999999u, GALSIM_LARDER_DAILY, 0u, NULL, 0) == 0u);
    for (i = 0; i < GALSIM_LARDER_STATES; ++i) {
        EXPECT((larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, i, word) > 0) == (i != GALSIM_LARDER_NO_STATE));
        EXPECT((larder_word(game, GALSIM_LARDER_TEXT_STATE, 0, i | GALSIM_LARDER_UNSURE, word) > 0) == (i != GALSIM_LARDER_NO_STATE));
        EXPECT((larder_word(game, GALSIM_LARDER_TEXT_STATE_LOWER, 0, i, word) > 0) == (i != GALSIM_LARDER_NO_STATE));
    }
    EXPECT(galsim_game_larder_text(game, GALSIM_LARDER_TEXT_STATE, 0, GALSIM_LARDER_STATES, NULL, 0) == 0);
    EXPECT(larder_word(game, GALSIM_LARDER_TEXT_HARVEST, 0, 0, word) > 0 && strncmp(word, "la siega", 8) == 0);
    EXPECT(larder_word(game, GALSIM_LARDER_TEXT_AHEAD_NOTE, 0, 0, word) > 0);
    EXPECT(galsim_game_larder_text(game, 99u, 0, 0, NULL, 0) == 0);
    EXPECT(galsim_world_state_hash(galsim_game_world(game)) == hash);
}

static void check_larder(const galsim_game* game, const char* command, const char* written) {
    char words[2][128];
    const char* first = words[0];
    const char* second = words[1];
    memset(words, 0, sizeof words);
    if (split_words(command, words, 2) < 1) return;
    if (strcmp(first, "despensa") == 0) {
        if (second[0] == '\0') check_larder_cards(game, written);
        else if (strcmp(second, "comida") == 0) check_larder_category(game, written, GALSIM_LARDER_FOOD);
        else if (strcmp(second, "simiente") == 0) check_larder_category(game, written, GALSIM_LARDER_SEED);
        else if (strcmp(second, "ganado") == 0) check_larder_category(game, written, GALSIM_LARDER_HERD);
        else if (strcmp(second, "lena") == 0) check_larder_category(game, written, GALSIM_LARDER_WOOD);
        else if (strcmp(second, "obra") == 0) check_larder_category(game, written, GALSIM_LARDER_WORKS);
    } else if (strcmp(first, "grafica") == 0) {
        if (second[0] == '\0' || strcmp(second, "comida") == 0) check_larder_chart(game, written, command);
        else if (strcmp(second, "castro") == 0) check_larder_castro(game, written, command);
    }
}

static int play_script(const char* script_path, const char* out_path, uint64_t seed, uint32_t flags) {
    FILE* in = fopen(script_path, "rb");
    FILE* out = fopen(out_path, "wb");
    char error[512] = {0};
    galsim_game* game;
    tally t;
    uint64_t last_report = 0;
    uint64_t last_view = 0;
    memset(&t, 0, sizeof t);
    card_view = (flags & GALSIM_GAME_CARDS) != 0u && (flags & GALSIM_GAME_LIFE) == 0u;
    if (in == NULL || out == NULL) {
        fprintf(stderr, "cannot open %s or %s\n", script_path, out_path);
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return 1;
    }
    /* galsim_texto's switches (GALSIM_GAME_TEXT, and its options) and the founding of galsim_fe_start_game. */
    game = galsim_fe_start_game_flags(seed, flags, GALSIM_DATA_DIR, error, sizeof error);
    if (game == NULL) {
        fprintf(stderr, "galsim_fe_start_game: %s\n", error);
        fclose(in);
        fclose(out);
        return 1;
    }
    fwrite(text, 1, read_text(game, text), out);
    if ((flags & GALSIM_GAME_LIFE) != 0u) {
        check_life(game, text, &last_view, &t);  /* Una vida starts with the cards, no report */
    } else {
        galsim_report first;
        memset(&first, 0, sizeof first);
        EXPECT(galsim_game_report(game, &first) == 1);
        last_report = first.number;
        /* ADR 0099: the card view folds the first report; its cards and «Lo que toca» are in the text. */
        if ((flags & GALSIM_GAME_CARDS) != 0u && galsim_game_cards(game, NULL, 0u) > 0u) {
            check_cards(game, text);
        } else {
            check_report(game, text, &t);
        }
    }
    while (fgets(other, (int)sizeof other, in) != NULL) {
        size_t n = strlen(other);
        const char* first = other;
        galsim_report r;
        int goes_on;
        while (n > 0 && (other[n - 1] == '\n' || other[n - 1] == '\r')) other[--n] = '\0';
        while (*first == ' ' || *first == '\t') ++first;
        if (*first == '\0' || *first == '#') {
            fprintf(out, "%s\n", other);
            continue;
        }
        fprintf(out, "\n> %s\n", other);
        goes_on = galsim_game_execute(game, other);
        n = read_text(game, text);
        fwrite(text, 1, n, out);
        memset(&r, 0, sizeof r);
        if (galsim_game_report(game, &r) == 1 && r.number != last_report) {
            last_report = r.number;
            check_report(game, text, &t);
        }
        {
            /* Una vida, or a person led in El comun («llevar»), which its flag tells apart. */
            galsim_life led;
            memset(&led, 0, sizeof led);
            if (galsim_game_life(game, &led) == 1) {
                EXPECT(((led.flags & GALSIM_LIFE_COMMON) != 0u) == ((flags & GALSIM_GAME_LIFE) == 0u));
                check_life(game, text, &last_view, &t);
                if (led.person != 0u) {
                    /* «Tú»: the three panels are what the text writes for «yo», «casa» and «sabes». */
                    static const char* const words[3] = {"yo", "casa", "sabes"};
                    uint32_t panel;
                    for (panel = 0; panel < 3u; ++panel) {
                        const size_t size = galsim_game_sheet(game, GALSIM_PANEL_ME + panel, 0, line, TEXT_MAX);
                        EXPECT(size > 0 && size < TEXT_MAX);
                        if (strcmp(first, words[panel]) == 0) EXPECT(strncmp(text, line, size) == 0);
                    }
                }
            } else {
                EXPECT((flags & GALSIM_GAME_LIFE) == 0u && galsim_game_life_world(game) == NULL);
                check_larder(game, first, text);
                if (strcmp(first, "robos") == 0) {
                    EXPECT(galsim_game_sheet(game, GALSIM_PANEL_THEFTS, 0, line, TEXT_MAX) > 0);
                    EXPECT(strncmp(line, "ROBOS SIN AVERIGUAR", strlen("ROBOS SIN AVERIGUAR")) == 0);
                }
            }
        }
        if (goes_on != 1) break;
    }
    galsim_game_finish(game);
    fwrite(text, 1, read_text(game, text), out);
    fclose(in);
    fclose(out);
    galsim_game_destroy(game);
    if ((flags & GALSIM_GAME_LIFE) != 0u) {
        EXPECT(t.views > 1u && t.approaches > 0u);
    } else {
        EXPECT(t.reports > 1u);
    }
    /* Decision 0102: the zones and errands you give come back marked as yours, with their site. */
    if (strstr(script_path, "zonas.txt") != NULL) EXPECT(t.news_yours > 0u && t.news_sites > 0u);
    printf("c_game_sequence --guion (Cronica): %u yours, %u stories, %u with a site, %u of the neighbours, %u important\n",
           t.news_yours, t.news_stories, t.news_sites, t.news_outside, t.news_important);
    printf("c_game_sequence --guion: %u reports, %u news lines; %u views, %u approaches (%u with answers), %u cuts, "
           "%u stops of a theft she leads, %u thefts to look into; %d failures\n",
           t.reports, t.news, t.views, t.approaches, t.wheels, t.cuts, t.lead_stops, t.thefts, failures);
    if (larder_seen.cards + larder_seen.points + larder_seen.counts > 0u) {
        printf("c_game_sequence --guion, the larder (D5): %u cards, %u items, %u bars, %u chart points, %u days ahead, %u counts, "
               "%u pulls read and found in the text\n",
               larder_seen.cards, larder_seen.items, larder_seen.bars, larder_seen.points, larder_seen.ahead, larder_seen.counts,
               larder_seen.pulls);
    }
    return failures == 0 ? 0 : 1;
}

/* Drops the lines «Despensa: ...» of a text: the larder's memory is not saved,
 * so its line may differ for some days after a load (P1184, as CG1 of
 * test_text_lead.cpp). Returns the new length. */
static size_t without_larder(char* s) {
    char* read = s;
    char* write = s;
    while (*read != '\0') {
        char* end = strchr(read, '\n');
        const size_t n = end != NULL ? (size_t)(end - read) + 1u : strlen(read);
        if (strncmp(read, "Despensa: ", 10) != 0) {
            memmove(write, read, n);
            write += n;
        }
        read += n;
    }
    *write = '\0';
    return (size_t)(write - s);
}

static size_t sheet(galsim_game* game, uint32_t kind, uint32_t id) {
    const size_t n = galsim_game_sheet(game, kind, id, NULL, 0);
    if (n == 0 || n >= TEXT_MAX) return 0;
    EXPECT(galsim_game_sheet(game, kind, id, line, TEXT_MAX) == n);
    return n;
}

/* Block 5: Una vida as FGalSimWorker plays it: the cards, «elegir», then the
 * wheel built from the data (answer the first open answer of a chat that
 * stops the time, «responder comida» to a request for food, «dormir» at night,
 * «seguir» otherwise), reading everything after each command; then save, load
 * and go on alike. */
static void play_life(tally* t) {
    char error[512] = {0};
    char command[64];
    galsim_game* game = galsim_fe_start_life(42u, GALSIM_DATA_DIR, error, sizeof error);
    galsim_game* resumed;
    galsim_life life;
    galsim_life again;
    uint64_t last_view = 0;
    uint64_t resumed_view = 0;
    uint8_t* save;
    size_t save_size;
    int step;
    EXPECT(game != NULL);
    if (game == NULL) {
        fprintf(stderr, "galsim_fe_start_life: %s\n", error);
        return;
    }
    EXPECT(galsim_game_report(game, NULL) == 0 && galsim_game_command(game, NULL) == 0);
    {
        galsim_larder_card card;
        EXPECT(galsim_game_larder_card(game, 0u, &card) == 0 && galsim_game_larder_series(game, 0u, 0u, 0u, NULL, 0) == 0u);
    }
    check_life(game, (read_text(game, text), text), &last_view, t);
    EXPECT(galsim_game_life(game, &life) == 1 && (life.flags & GALSIM_LIFE_CHOOSING) != 0u && life.cards == 3u);
    EXPECT(galsim_game_execute(game, "elegir 2") == 1);
    check_life(game, (read_text(game, text), text), &last_view, t);
    EXPECT(galsim_game_life(game, &life) == 1 && life.person == galsim_game_life_card(game, 1) && life.slot == 0u);
    EXPECT(galsim_fe_life_view_number(game) == last_view && last_view > 0u);
    for (step = 0; step < 200; ++step) {
        uint32_t i;
        int answered = 0;
        galsim_game_life(game, &life);
        for (i = 0; i < life.approaches && !answered; ++i) {
            galsim_approach a;
            uint32_t k = 0;
            galsim_game_life_approach(game, i, &a);
            if (a.cuts == 0u || a.answers == 0u) continue;
            while (((a.answers >> k) & 1u) == 0u) ++k;
            if (a.talk != 0u) {
                galsim_talk talk;
                galsim_game_life_talk(game, a.talk - 1u, &talk);
                if (talk.answered != 0u) continue;
                snprintf(command, sizeof command, "responder %u %u", a.talk, k + 1u);
            } else {
                snprintf(command, sizeof command, "responder comida %u", k + 1u);
            }
            EXPECT(galsim_game_execute(game, command) == 1);
            read_text(game, text);
            EXPECT(strstr(text, "Le dices: «") != NULL || strstr(text, "(No dices nada.)") != NULL);
            if (a.talk != 0u) {
                galsim_talk talk;
                galsim_game_life_talk(game, a.talk - 1u, &talk);
                EXPECT(talk.answered == k + 1u);
            }
            ++t->answered;
            answered = 1;
        }
        if (answered) continue;
        EXPECT(galsim_game_execute(game, life.slot == GALSIM_LIFE_NIGHT ? "dormir" : "seguir") == 1);
        check_life(game, (read_text(game, text), text), &last_view, t);
    }
    EXPECT(t->answered > 0u && t->views > 20u);

    /* Save in the middle of a day, load, and go on: the same words and the same state. */
    save_size = galsim_game_save(game, NULL, 0);
    save = (uint8_t*)malloc(save_size);
    EXPECT(save != NULL && save_size > 0);
    if (save == NULL) {
        galsim_game_destroy(game);
        return;
    }
    EXPECT(galsim_game_save(game, save, save_size) == save_size);
    resumed = galsim_game_load(save, save_size, GALSIM_DATA_DIR, error, sizeof error);
    free(save);
    EXPECT(resumed != NULL);
    if (resumed != NULL) {
        for (step = 0; step < 12; ++step) {
            galsim_game_life(game, &life);
            EXPECT(galsim_game_life(resumed, &again) == 1);
            EXPECT(memcmp(&life, &again, sizeof life) == 0);
            EXPECT(galsim_game_execute(game, life.slot == GALSIM_LIFE_NIGHT ? "dormir" : "seguir") == 1);
            EXPECT(galsim_game_execute(resumed, life.slot == GALSIM_LIFE_NIGHT ? "dormir" : "seguir") == 1);
            read_text(game, text);
            read_text(resumed, other);
            EXPECT(strcmp(text, other) == 0);
            if (strcmp(text, other) != 0) fprintf(stderr, "--- the game:\n%s\n--- loaded:\n%s\n", text, other);
            check_life(resumed, other, &resumed_view, t);
        }
        EXPECT(galsim_world_state_hash(galsim_game_world(game)) == galsim_world_state_hash(galsim_game_world(resumed)));
        galsim_game_destroy(resumed);
    }
    galsim_game_destroy(game);
}

int main(int argc, char** argv) {
    char error[512] = {0};
    galsim_game* game;
    galsim_game* resumed;
    const galsim_world* world;
    tally t;
    int day;
    uint32_t id;
    uint32_t someone = 0;
    uint32_t house = 0;
    uint64_t hash;
    size_t save_size;
    uint8_t* save;
    galsim_report r;
    memset(&t, 0, sizeof t);

    if (argc >= 5 && strcmp(argv[1], "--guion") == 0 && strcmp(argv[3], "--salida") == 0) {
        /* galsim_texto's options: --seed N, --modo vida, --sin-vecinos, --pruebas. */
        uint64_t seed = 42u;
        uint32_t flags = GALSIM_GAME_TEXT | GALSIM_GAME_CARDS;  /* galsim_texto's card view (ADR 0099) */
        int a;
        for (a = 5; a < argc; ++a) {
            if (strcmp(argv[a], "--seed") == 0 && a + 1 < argc) {
                seed = strtoull(argv[++a], NULL, 10);
            } else if (strcmp(argv[a], "--modo") == 0 && a + 1 < argc) {
                flags = strcmp(argv[++a], "vida") == 0 ? flags | GALSIM_GAME_LIFE : flags & ~GALSIM_GAME_LIFE;
            } else if (strcmp(argv[a], "--sin-vecinos") == 0) {
                flags &= ~GALSIM_GAME_NEIGHBOURS;
            } else if (strcmp(argv[a], "--pruebas") == 0) {
                flags |= GALSIM_GAME_TEST;
            } else if (strcmp(argv[a], "--sin-tarjetas") == 0) {
                flags &= ~GALSIM_GAME_CARDS;
            } else {
                fprintf(stderr, "unknown option %s\n", argv[a]);
                return 2;
            }
        }
        return play_script(argv[2], argv[4], seed, flags);
    }

    EXPECT(galsim_game_create(42u, GALSIM_GAME_TEXT, NULL, error, sizeof error) == NULL);
    EXPECT(galsim_game_world(NULL) == NULL && galsim_game_execute(NULL, "dia") == -1);
    EXPECT(galsim_game_report(NULL, &r) == 0 && galsim_game_warning_count(NULL) == 0u);
    EXPECT(galsim_game_load((const uint8_t*)"nope", 4, GALSIM_DATA_DIR, error, sizeof error) == NULL && error[0] != '\0');

    game = galsim_fe_start_game(42u, GALSIM_DATA_DIR, error, sizeof error);
    if (game == NULL) {
        fprintf(stderr, "galsim_fe_start_game: %s\n", error);
        return 1;
    }
    check_report(game, (read_text(game, text), text), &t);
    {
        /* ADR 0099: the day 0 queue, and choosing through the text. The default of the open card gives
         * no order; a key once chosen, or of another day, fails cleanly. */
        galsim_card first[16];
        uint64_t before;
        const uint32_t count = check_cards(game, NULL);
        EXPECT(count >= 3u);
        EXPECT(galsim_game_cards(game, first, 16u) == count);
        before = galsim_world_state_hash(galsim_game_world(game));
        EXPECT(galsim_game_choose(NULL, first[0].key, 0u) == -1);
        EXPECT(galsim_game_choose(game, first[0].key, GALSIM_CARD_OPTIONS) == 0);
        {
            uint32_t k;
            uint32_t chosen = 0;
            for (k = 0; k < first[0].options; ++k) {
                if ((first[0].option[k].flags & GALSIM_OPTION_DEFAULT) != 0u) chosen = k;
            }
            EXPECT(galsim_game_choose(game, first[0].key, chosen) == 1 && galsim_game_orders_sent(game) == 0u);
            EXPECT(read_text(game, other) > 0u);  /* `text` keeps the intro for the checks below */
            EXPECT(galsim_game_choose(game, first[0].key, chosen) == 0);  /* decided: no longer on the queue */
            EXPECT(galsim_game_cards(game, NULL, 0u) == count - 1u);
        }
        EXPECT(galsim_world_state_hash(galsim_game_world(game)) == before);
    }
    check_sites(game);
    check_zones();
    {
        /* demo-unreal.md §17.3, 4: the sentence of the departure, the bytes of the intro without the seed. */
        char departure[512];
        const size_t n = galsim_game_departure(game, departure, sizeof departure);
        EXPECT(n > 5u && n < sizeof departure && strncmp(departure, "Tras ", 5) == 0);
        EXPECT(strstr(text, departure) != NULL && strstr(departure, "Semilla") == NULL);
        EXPECT(galsim_game_departure(NULL, departure, sizeof departure) == 0u);
        /* P1552: no wood zone on day 0 of El común: the line that sends the player to Zonas. */
        EXPECT(galsim_game_wood_hint(game, departure, sizeof departure) > 0u && strstr(departure, "zona le") != NULL);
        EXPECT(galsim_game_wood_hint(NULL, departure, sizeof departure) == 0u);
    }
    {
        galsim_life none;
        galsim_view no_view;
        EXPECT(galsim_game_life(game, &none) == 0 && galsim_game_life_world(game) == NULL);
        EXPECT(galsim_game_view(game, &no_view) == 0 && galsim_game_life_card(game, 0) == 0u);
    }
    for (day = 0; day < GALSIM_FE_DAYS_PER_YEAR; ++day) {
        uint64_t before;
        memset(&r, 0, sizeof r);
        galsim_game_report(game, &r);
        before = r.number;
        EXPECT(galsim_fe_step_game(game) == 1);
        world = galsim_game_world(game);
        memset(&r, 0, sizeof r);
        EXPECT(galsim_game_report(game, &r) == 1 && r.number == before + 1u);
        EXPECT(r.day == galsim_world_days_elapsed(world));
        read_text(game, text);
        check_report(game, text, &t);
        check_warnings(game, galsim_world_days_elapsed(world), &t);
    }

    /* The people through the view, as the worker reads them (step 2 of c_frontend.h). */
    world = galsim_game_world(game);
    for (id = 1; id <= (uint32_t)galsim_world_person_count(world); ++id) {
        galsim_fe_person p;
        if (galsim_fe_read_person(world, id, GALSIM_FE_PLAYER_SETTLEMENT, &p) == 1 && someone == 0u) {
            someone = id;
            house = p.household;
        }
    }
    EXPECT(someone != 0u && house != 0u);

    /* Block 4, El comun: the data of the panels, read only. */
    hash = galsim_world_state_hash(world);
    {
        galsim_command command;
        galsim_larder_house houses[64];
        galsim_proposal proposal;
        uint32_t count;
        uint32_t i;
        uint32_t k;
        memset(&command, 0, sizeof command);
        EXPECT(galsim_game_command(game, &command) == 1);
        EXPECT(command.prestige >= 0 && command.rank <= GALSIM_RANK_COMMAND);
        EXPECT(galsim_game_rank_label(command.rank, line, TEXT_MAX) > 0);
        EXPECT(strncmp(line, "Te ", 3) == 0 || strcmp(line, "Mandas") == 0);
        EXPECT(galsim_game_rank_label(99u, NULL, 0) == 0);
        count = galsim_game_larder(game, houses, 64u);
        EXPECT(count > 0u && count <= 64u);
        for (i = 0; i < count && i < 64u; ++i) {
            EXPECT(houses[i].house != 0u && houses[i].members > 0u);
            for (k = 0; k < GALSIM_LARDER_THINGS; ++k) EXPECT(houses[i].light[k] <= GALSIM_LIGHT_NONE);
            EXPECT(sheet(game, GALSIM_SHEET_LARDER, houses[i].house) > 0);
            /* The herd of a house: the castro's lines of «ganado» and its own line only. */
            EXPECT(sheet(game, GALSIM_SHEET_HERD, houses[i].house) > 0);
            EXPECT(strncmp(line, "EL GANADO", 9) == 0 && strstr(line, "Casas:\n  Casa de ") != NULL);
            EXPECT(strstr(strstr(line, "Casas:\n  Casa de ") + 10, "\n  Casa de ") == NULL);
        }
        count = galsim_game_proposal_count(game);
        EXPECT(count > 0u);
        for (i = 0; i < count; ++i) {
            EXPECT(galsim_game_proposal(game, i, &proposal) == 1);
            EXPECT(proposal.kind >= 100u && proposal.options > 0u && proposal.default_option < proposal.options);
            EXPECT(proposal.next_assembly > galsim_world_days_elapsed(world));
            EXPECT(galsim_game_proposal_text(game, i, GALSIM_PROPOSAL_KEY, line, TEXT_MAX) > 0);
            EXPECT(galsim_game_proposal_text(game, i, GALSIM_PROPOSAL_NAME, NULL, 0) > 0);
            for (k = 0; k < proposal.options; ++k) {
                EXPECT(galsim_game_proposal_text(game, i, GALSIM_OPTION_LETTER + k, NULL, 0) > 0);
                EXPECT(galsim_game_proposal_text(game, i, GALSIM_OPTION_TEXT + k, NULL, 0) > 0);
            }
            EXPECT(galsim_game_proposal_text(game, i, GALSIM_OPTION_TEXT + proposal.options, NULL, 0) == 0);
        }
        EXPECT(galsim_game_proposal(game, count, &proposal) == 0);
        /* Despensa v2, D5: the larder panel as the worker reads it (with the charts of the first house). */
        read_larder_as_worker(game, houses[0].house);
        /* Orders as the text's commands: «mandar» without a «no» gives none, and says why. */
        EXPECT(galsim_game_execute(game, "mandar 1") == 1 && galsim_game_orders_sent(game) == 0u);
        EXPECT(read_text(game, text) > 0);
        /* «sondear» reads; «proponer» of the first proposal in season gives one order. */
        for (i = 0; i < count; ++i) {
            char command_line[256];
            char key[128];
            char letter[16];
            uint32_t before = galsim_game_order_count(game);
            galsim_game_proposal(game, i, &proposal);
            if (proposal.in_season == 0u) continue;
            galsim_game_proposal_text(game, i, GALSIM_PROPOSAL_KEY, key, sizeof key);
            galsim_game_proposal_text(game, i, GALSIM_OPTION_LETTER + (proposal.default_option + 1u) % proposal.options,
                                      letter, sizeof letter);
            snprintf(command_line, sizeof command_line, "sondear %s %s", key, letter);
            EXPECT(galsim_game_execute(game, command_line) == 1 && galsim_game_orders_sent(game) == 0u);
            EXPECT(galsim_world_state_hash(galsim_game_world(game)) == hash);
            snprintf(command_line, sizeof command_line, "proponer %s %s", key, letter);
            EXPECT(galsim_game_execute(game, command_line) == 1);
            EXPECT(galsim_game_orders_sent(game) == 1u && galsim_game_order_count(game) == before + 1u);
            ++t.proposed;
            break;
        }
        EXPECT(t.proposed == 1u);
        hash = galsim_world_state_hash(galsim_game_world(game));
    }

    /* The sheets and panels change nothing. */
    hash = galsim_world_state_hash(world);
    EXPECT(sheet(game, GALSIM_SHEET_PERSON, someone) > 0);
    EXPECT(strstr(line, "Agenda del") != NULL);
    EXPECT(sheet(game, GALSIM_SHEET_HOUSE, house) > 0);
    EXPECT(strncmp(line, "  Casa de ", 10) == 0);
    EXPECT(sheet(game, GALSIM_PANEL_PEOPLE, 0) > 0);
    EXPECT(sheet(game, GALSIM_PANEL_LARDER, 0) > 0);
    EXPECT(sheet(game, GALSIM_PANEL_MOUNTAIN, 0) > 0);
    EXPECT(sheet(game, GALSIM_PANEL_WORKS, 0) > 0);
    EXPECT(sheet(game, GALSIM_SHEET_WORK, 1) > 0);
    EXPECT(galsim_game_sheet(game, GALSIM_SHEET_PERSON, 999999u, NULL, 0) == 0);
    EXPECT(galsim_game_sheet(game, GALSIM_SHEET_HOUSE, 999999u, NULL, 0) == 0);
    EXPECT(galsim_game_sheet(game, GALSIM_SHEET_HERD, 999999u, NULL, 0) == 0);
    EXPECT(galsim_game_sheet(game, GALSIM_SHEET_HERD, 0u, NULL, 0) == 0);
    EXPECT(galsim_game_sheet(game, 99u, 0, NULL, 0) == 0);
    EXPECT(galsim_world_state_hash(galsim_game_world(game)) == hash);

    /* Save, load and go on: the same hashes, and the same reports once the
     * larder's memory, which is not saved, has filled again (P1184: its bar for
     * a few days, and its warnings). Both repeat the report of the day saved
     * («parte»), so that they start alike. */
    save_size = galsim_game_save(game, NULL, 0);
    save = (uint8_t*)malloc(save_size);
    EXPECT(save != NULL && save_size > 0);
    if (save != NULL) {
        EXPECT(galsim_game_save(game, save, save_size) == save_size);
        resumed = galsim_game_load(save, save_size, GALSIM_DATA_DIR, error, sizeof error);
        EXPECT(resumed != NULL);
        if (resumed != NULL) {
            EXPECT(galsim_game_departure(resumed, NULL, 0) == 0u);  /* no opening for a loaded game (P1550) */
            EXPECT(galsim_game_execute(game, "parte") == 1 && galsim_game_execute(resumed, "parte") == 1);
            for (day = 0; day < 30; ++day) {
                size_t n;
                EXPECT(galsim_fe_step_game(game) == 1 && galsim_fe_step_game(resumed) == 1);
                read_text(game, text);
                read_text(resumed, other);
                n = without_larder(text);
                /* The larder's warnings (news) also come from its memory: from the third week on. */
                if (day >= 14) EXPECT(without_larder(other) == n && memcmp(text, other, n) == 0);
                if (day >= 14 && strcmp(text, other) != 0) {
                    fprintf(stderr, "--- the game:\n%s\n--- loaded:\n%s\n", text, other);
                }
                EXPECT(galsim_world_state_hash(galsim_game_world(game)) ==
                       galsim_world_state_hash(galsim_game_world(resumed)));
                EXPECT(galsim_game_warning_count(game) == galsim_game_warning_count(resumed));
            }
            galsim_game_destroy(resumed);
        }
        free(save);
    }
    galsim_game_destroy(game);
    {
        /* Una vida and no game: no larder of the panel. */
        galsim_larder_card card;
        EXPECT(galsim_game_larder_card(NULL, 0u, &card) == 0 && galsim_game_larder_text(NULL, GALSIM_LARDER_TEXT_HARVEST, 0, 0, NULL, 0) == 0);
    }
    {
        /* El comun has no life; Una vida has no report nor command. */
        galsim_life none;
        EXPECT(galsim_game_life(NULL, &none) == 0 && galsim_game_life_world(NULL) == NULL);
        EXPECT(galsim_game_view(NULL, NULL) == 0 && galsim_game_life_text(NULL, GALSIM_LIFE_TEXT_CARD, 0, NULL, 0) == 0);
    }
    {
        tally life;
        memset(&life, 0, sizeof life);
        play_life(&life);
        printf("c_game_sequence (Una vida): %u views, %u approaches (%u with answers), %u answered, %u cuts; %d failures so far\n",
               life.views, life.approaches, life.wheels, life.answered, life.cuts, failures);
    }

    EXPECT(t.reports == (uint32_t)GALSIM_FE_DAYS_PER_YEAR + 1u);
    EXPECT(t.news > 100u && t.assembly_lines > 0u && t.eve_lines > 0u);
    /* P1297: most news are about someone (a person or a house), so the camera can go there. */
    EXPECT(t.news_who > 0u && t.news_house > 0u && t.news_who * 2u > t.news);
    /* Decision 0102: what stays on top of the Cronica takes in all the grave block (this year gives no orders: the
       mark of yours is checked with the zones' script, play_script). */
    EXPECT(t.news_important >= t.news_grave);
    printf("c_game_sequence: %u reports, %u news lines (%u cut; %u about someone, %u of them a house; %u joined; "
           "%u grave), %u warnings, %u assembly and %u eve lines, %u of thefts; %d failures\n",
           t.reports, t.news, t.hidden, t.news_who, t.news_house, t.news_joined, t.news_grave, t.warnings,
           t.assembly_lines, t.eve_lines, t.theft_lines, failures);
    printf("c_game_sequence (Cronica): %u yours, %u stories, %u with a site, %u of the neighbours, %u important\n",
           t.news_yours, t.news_stories, t.news_sites, t.news_outside, t.news_important);
    return failures == 0 ? 0 : 1;
}
