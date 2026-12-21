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
} tally;

/* Every line of the last report is in `written` (the text of the command that
 * wrote it), in the order of the parts; the news as «  - line». */
static void check_report(const galsim_game* game, const char* written, tally* t) {
    galsim_report r;
    const char* at = written;
    uint32_t part;
    uint32_t i;
    uint32_t hidden = 0;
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
                if ((info.flags & GALSIM_LINE_SHOWN) == 0) {
                    ++hidden;
                    continue;
                }
            } else {
                EXPECT(galsim_game_report_line(game, part, i, &info, line, TEXT_MAX) == n);
                EXPECT(info.day == r.day);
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

static int play_script(const char* script_path, const char* out_path) {
    FILE* in = fopen(script_path, "rb");
    FILE* out = fopen(out_path, "wb");
    char error[512] = {0};
    galsim_game* game;
    tally t;
    uint64_t last_report = 0;
    memset(&t, 0, sizeof t);
    if (in == NULL || out == NULL) {
        fprintf(stderr, "cannot open %s or %s\n", script_path, out_path);
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return 1;
    }
    /* galsim_texto's switches (GALSIM_GAME_TEXT) and the founding of galsim_fe_start_game. */
    game = galsim_fe_start_game(42u, GALSIM_DATA_DIR, error, sizeof error);
    if (game == NULL) {
        fprintf(stderr, "galsim_fe_start_game: %s\n", error);
        fclose(in);
        fclose(out);
        return 1;
    }
    fwrite(text, 1, read_text(game, text), out);
    {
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
        if (goes_on != 1) break;
    }
    galsim_game_finish(game);
    fwrite(text, 1, read_text(game, text), out);
    fclose(in);
    fclose(out);
    galsim_game_destroy(game);
    EXPECT(t.reports > 1u);
    printf("c_game_sequence --guion: %u reports, %u news lines; %d failures\n", t.reports, t.news, failures);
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

    if (argc == 5 && strcmp(argv[1], "--guion") == 0 && strcmp(argv[3], "--salida") == 0) {
        return play_script(argv[2], argv[4]);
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

    EXPECT(t.reports == (uint32_t)GALSIM_FE_DAYS_PER_YEAR + 1u);
    EXPECT(t.news > 100u && t.assembly_lines > 0u && t.eve_lines > 0u);
    printf("c_game_sequence: %u reports, %u news lines (%u cut), %u warnings, %u assembly and %u eve lines, "
           "%u of thefts; %d failures\n",
           t.reports, t.news, t.hidden, t.warnings, t.assembly_lines, t.eve_lines, t.theft_lines, failures);
    return failures == 0 ? 0 : 1;
}
