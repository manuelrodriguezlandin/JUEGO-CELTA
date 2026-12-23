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
    uint32_t answered;
    /* P1297, P1298: the news with who they are about, of a house, joined, grave. */
    uint32_t news_who;
    uint32_t news_house;
    uint32_t news_joined;
    uint32_t news_grave;
} tally;

/* Every line of the last report is in `written` (the text of the command that
 * wrote it), in the order of the parts; the news as «  - line». */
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
                t->news_joined += (info.flags & GALSIM_LINE_JOINED) != 0 ? 1u : 0u;
                t->news_grave += GALSIM_LINE_BLOCK(info.flags) == 1u ? 1u : 0u;
                if ((info.flags & GALSIM_LINE_SHOWN) == 0) {
                    ++hidden;
                    continue;
                }
            } else {
                EXPECT(galsim_game_report_line(game, part, i, &info, line, TEXT_MAX) == n);
                EXPECT(info.day == r.day);
                EXPECT(info.flags == GALSIM_LINE_SHOWN && info.who == 0u);
                EXPECT(strchr(line, '\n') == NULL && line[0] != '\0');
            }
            {
                const char* found = strstr(at, line);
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
    for (i = 0; i < life.approaches; ++i) {
        galsim_approach a;
        memset(&a, 0, sizeof a);
        EXPECT(galsim_game_life_approach(game, i, &a) == 1);
        EXPECT(a.who != 0u && a.motive >= GALSIM_APPROACH_CARE_FOR_ME && a.motive <= GALSIM_APPROACH_CHAT);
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

static int play_script(const char* script_path, const char* out_path, uint64_t seed, uint32_t flags) {
    FILE* in = fopen(script_path, "rb");
    FILE* out = fopen(out_path, "wb");
    char error[512] = {0};
    galsim_game* game;
    tally t;
    uint64_t last_report = 0;
    uint64_t last_view = 0;
    memset(&t, 0, sizeof t);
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
        check_report(game, text, &t);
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
        if ((flags & GALSIM_GAME_LIFE) != 0u) check_life(game, text, &last_view, &t);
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
    printf("c_game_sequence --guion: %u reports, %u news lines; %u views, %u approaches (%u with answers), %u cuts, "
           "%u stops of a theft she leads; %d failures\n",
           t.reports, t.news, t.views, t.approaches, t.wheels, t.cuts, t.lead_stops, failures);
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
        /* galsim_texto's options: --seed N, --modo vida, --sin-vecinos. */
        uint64_t seed = 42u;
        uint32_t flags = GALSIM_GAME_TEXT;
        int a;
        for (a = 5; a < argc; ++a) {
            if (strcmp(argv[a], "--seed") == 0 && a + 1 < argc) {
                seed = strtoull(argv[++a], NULL, 10);
            } else if (strcmp(argv[a], "--modo") == 0 && a + 1 < argc) {
                flags = strcmp(argv[++a], "vida") == 0 ? flags | GALSIM_GAME_LIFE : flags & ~GALSIM_GAME_LIFE;
            } else if (strcmp(argv[a], "--sin-vecinos") == 0) {
                flags &= ~GALSIM_GAME_NEIGHBOURS;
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
    printf("c_game_sequence: %u reports, %u news lines (%u cut; %u about someone, %u of them a house; %u joined; "
           "%u grave), %u warnings, %u assembly and %u eve lines, %u of thefts; %d failures\n",
           t.reports, t.news, t.hidden, t.news_who, t.news_house, t.news_joined, t.news_grave, t.warnings,
           t.assembly_lines, t.eve_lines, t.theft_lines, failures);
    return failures == 0 ? 0 : 1;
}
