#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "ui.h"
#include "i18n.h"
#include "rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

enum ui_style {
    STYLE_AUTO,
    STYLE_COLOR,
    STYLE_MONO,
    STYLE_UNICODE
};

enum ui_color_mode {
    COLOR_16,
    COLOR_256,
    COLOR_24
};

static int g_quit = 0;
static int overlay = 0;
static int watch = 0;
static int g_color = 0;
static int g_unicode = 0;
static int g_color_mode = COLOR_16;

#define UNDO_CAP 256

typedef struct {
    GameState state;
    long log_offset;
    int has_log;
} UndoEntry;

static UndoEntry undo_stack[UNDO_CAP];
static int undo_top;

static int ui_is_tty(void)
{
#ifdef _WIN32
    return _isatty(_fileno(stdout));
#else
    return isatty(STDOUT_FILENO);
#endif
}

static int env_has_utf8(const char *value)
{
    return value != NULL &&
           (strstr(value, "UTF-8") != NULL || strstr(value, "utf8") != NULL ||
            strstr(value, "UTF8") != NULL);
}

static int ui_utf8(void)
{
    const char *value = getenv("LC_ALL");

    if (value != NULL && value[0] != '\0')
        return env_has_utf8(value);
    value = getenv("LC_CTYPE");
    if (value != NULL && value[0] != '\0')
        return env_has_utf8(value);
    value = getenv("LANG");
    return env_has_utf8(value);
}

static int ui_color_allowed(void)
{
    const char *no_color;
    const char *term;

    if (!ui_is_tty())
        return 0;
    no_color = getenv("NO_COLOR");
    if (no_color != NULL && no_color[0] != '\0')
        return 0;
    term = getenv("TERM");
    if (term != NULL && strcmp(term, "dumb") == 0)
        return 0;
    return 1;
}

void ui_init(const char *style, int no_color)
{
    g_quit = 0;
    overlay = 0;
    undo_top = 0;

    if (style != NULL && strcmp(style, "mono") == 0)
        g_color = 0;
    else if (style != NULL && strcmp(style, "unicode") == 0) {
        g_color = !no_color && ui_color_allowed();
        g_unicode = ui_utf8();
    } else if (style != NULL && strcmp(style, "color") == 0) {
        g_color = !no_color && ui_color_allowed();
        g_unicode = 0;
    } else {
        g_color = !no_color && ui_color_allowed();
        g_unicode = 0;
    }

    if (g_color) {
        const char *colorterm = getenv("COLORTERM");
        const char *term = getenv("TERM");

        if (colorterm != NULL &&
            (strstr(colorterm, "truecolor") != NULL ||
             strstr(colorterm, "24bit") != NULL))
            g_color_mode = COLOR_24;
        else if (term != NULL && strstr(term, "256color") != NULL)
            g_color_mode = COLOR_256;
        else
            g_color_mode = COLOR_16;
    }
}

int ui_quit_requested(void)
{
    return g_quit;
}

void ui_set_watch(int on)
{
    watch = on;
}

int ui_watch_enabled(void)
{
    return watch;
}

static void color_sgr(char out[32], int role, int bold)
{
    if (g_color_mode == COLOR_24) {
        int r;
        int g;
        int b;

        if (role == 0) {
            r = 213;
            g = 94;
            b = 0;
        } else if (role == 1) {
            r = 86;
            g = 180;
            b = 233;
        } else {
            r = 240;
            g = 228;
            b = 66;
        }
        if (bold)
            snprintf(out, 32, "\033[1;38;2;%d;%d;%dm", r, g, b);
        else
            snprintf(out, 32, "\033[38;2;%d;%d;%dm", r, g, b);
    } else if (g_color_mode == COLOR_256) {
        int index = role == 0 ? 166 : (role == 1 ? 117 : 229);

        if (bold)
            snprintf(out, 32, "\033[1;38;5;%dm", index);
        else
            snprintf(out, 32, "\033[38;5;%dm", index);
    } else {
        int code = role == 0 ? 31 : (role == 1 ? 34 : 33);

        if (bold)
            snprintf(out, 32, "\033[1;%dm", code);
        else
            snprintf(out, 32, "\033[%dm", code);
    }
}

static int last_move_info(const GameState *s, int *point, int *side)
{
    int p;
    int last;

    if (!s->has_prev)
        return 0;

    if (memcmp(s->board, s->prev_board, NUM_POINTS) == 0) {
        *point = PASS_MOVE;
        *side = 1 - s->to_move;
        return 1;
    }

    last = 1 - s->to_move;
    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] != s->prev_board[p] &&
            s->board[p] == (last == SIDE_BLACK ? CELL_BLACK : CELL_WHITE)) {
            *point = p;
            *side = last;
            return 1;
        }
    }
    return 0;
}

static void cell_text(const GameState *s, int point, int last, int atari,
                      char out[4])
{
    char ch;
    int n = 0;

    if (s->board[point] == CELL_BLACK)
        ch = 'X';
    else if (s->board[point] == CELL_WHITE)
        ch = 'O';
    else if (s->board[point] == CELL_CITY)
        ch = '#';
    else
        ch = '.';

    out[n++] = ch;
    if (atari)
        out[n++] = '!';
    if (point == last)
        out[n++] = '*';
    while (n < 3)
        out[n++] = ' ';
    out[n] = '\0';
}

static void print_cell(const char *cell, int role, int emphasis)
{
    char code[32];

    if (!g_color || role < 0) {
        printf("%s", cell);
        return;
    }
    color_sgr(code, role, emphasis);
    printf("%s%s\033[0m", code, cell);
}

static void print_rule(void)
{
    int i;

    printf("   ");
    if (g_unicode) {
        for (i = 0; i < BOARD_N * 3; i++)
            fputs("\u2500", stdout);
    } else {
        for (i = 0; i < BOARD_N * 3; i++)
            putchar('-');
    }
    putchar('\n');
}

void ui_draw(const GameState *s)
{
    int atari[NUM_POINTS];
    int last = -1;
    int last_side = SIDE_BLACK;
    int last_known;
    char last_text[40];
    char cell[4];
    int black_x10;
    int white_x10;
    int r;
    int c;
    int p;
    int role;
    int emphasis;

    last_known = last_move_info(s, &last, &last_side);
    if (!last_known)
        snprintf(last_text, sizeof last_text, "%s", tr(S_NONE));
    else if (last == PASS_MOVE)
        snprintf(last_text, sizeof last_text, "%s", tr(S_PASS_TEXT));
    else
        snprintf(last_text, sizeof last_text, "%c%d (%s)",
                 'A' + (last % BOARD_N), BOARD_N - (last / BOARD_N),
                 last_side == SIDE_BLACK ? tr(S_BLACK) : tr(S_WHITE));

    score_area(s, &black_x10, &white_x10);

    memset(atari, 0, sizeof atari);
    for (p = 0; p < NUM_POINTS; p++) {
        int libs = 0;
        if ((s->board[p] == CELL_BLACK || s->board[p] == CELL_WHITE) &&
            group_info(s, p, &libs) == 0 && libs == 1)
            atari[p] = 1;
    }

    printf("%s | %s: %s | %s: %d | %s: %s %d, %s %d | %s: %s\n",
           tr(S_TITLE), tr(S_TURN),
           s->to_move == SIDE_BLACK ? tr(S_BLACK) : tr(S_WHITE),
           tr(S_PLY), s->ply,
           tr(S_CAPTURES_LABEL), tr(S_BLACK), s->captures[SIDE_BLACK],
           tr(S_WHITE), s->captures[SIDE_WHITE],
           tr(S_LAST), last_text);

    printf("%s: %s %d / %s %d (x10) | %s: %d/2 | %s: %s\n",
           tr(S_SCORE_EST), tr(S_BLACK), black_x10,
           tr(S_WHITE), white_x10,
           tr(S_PASSES_LABEL), s->consecutive_passes,
           tr(S_OVERLAY), overlay ? tr(S_ON) : tr(S_OFF));

    print_rule();
    printf("   ");
    for (c = 0; c < BOARD_N; c++)
        printf("%c  ", 'A' + c);
    putchar('\n');

    for (r = 0; r < BOARD_N; r++) {
        printf("%2d ", BOARD_N - r);
        for (c = 0; c < BOARD_N; c++) {
            p = r * BOARD_N + c;
            role = -1;
            if (s->board[p] == CELL_BLACK)
                role = 0;
            else if (s->board[p] == CELL_WHITE)
                role = 1;
            else if (s->board[p] == CELL_CITY)
                role = 2;
            emphasis = (p == last) || atari[p];
            cell_text(s, p, last, atari[p], cell);
            print_cell(cell, role, emphasis);
        }
        putchar('\n');
    }
    print_rule();
    printf("%s\n", tr(S_LEGEND));

    if (overlay) {
        int any = 0;
        for (p = 0; p < NUM_POINTS; p++) {
            if (atari[p]) {
                printf("%s: %c%d (%s)\n", tr(S_ATARI),
                       'A' + (p % BOARD_N), BOARD_N - (p / BOARD_N),
                       s->board[p] == CELL_BLACK ? tr(S_BLACK) : tr(S_WHITE));
                any = 1;
            }
        }
        if (!any)
            printf("%s\n", tr(S_ATARI_NONE));
    }
}

static char *trim(char *text)
{
    char *end;

    while (*text != '\0' && isspace((unsigned char)*text))
        text++;
    if (*text == '\0')
        return text;
    end = text + strlen(text) - 1;
    while (end > text && isspace((unsigned char)*end))
        *end-- = '\0';
    return text;
}

static void undo_push(GameState *s, FILE *log)
{
    if (undo_top >= UNDO_CAP)
        return;
    undo_stack[undo_top].state = *s;
    undo_stack[undo_top].log_offset = 0;
    undo_stack[undo_top].has_log = 0;
    if (log != NULL) {
        fflush(log);
        long off = ftell(log);
        if (off >= 0) {
            undo_stack[undo_top].log_offset = off;
            undo_stack[undo_top].has_log = 1;
        }
    }
    undo_top++;
}

Action human_move(GameState *s, FILE *log)
{
    char line[128];
    char work[128];

    undo_push(s, log);

    for (;;) {
        char *p;
        int point;

        ui_draw(s);
        printf("%s\n", tr(S_COMMANDS));
        printf("%s> ", tr(S_YOUR_MOVE));
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("%s\n", tr(S_QUIT_MESSAGE));
            g_quit = 1;
            return PASS_MOVE;
        }
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF)
                ;
            printf("%s\n", tr(S_BAD_INPUT));
            continue;
        }

        p = trim(line);
        if (*p == '\0')
            continue;

        snprintf(work, sizeof work, "%s", p);
        for (p = work; *p != '\0'; p++)
            *p = (char)toupper((unsigned char)*p);

        if (strcmp(work, "PASS") == 0)
            return PASS_MOVE;
        if (strcmp(work, "L") == 0 || strcmp(work, "LANGUAGE") == 0) {
            set_lang((get_lang() + 1) % LANG_COUNT);
            printf("%s\n", tr(S_LANG_CHANGED));
            continue;
        }
        if (strcmp(work, "M") == 0 || strcmp(work, "OVERLAY") == 0) {
            overlay = !overlay;
            printf("%s: %s\n", tr(S_OVERLAY),
                   overlay ? tr(S_ON) : tr(S_OFF));
            continue;
        }
        if (strcmp(work, "H") == 0 || strcmp(work, "HELP") == 0) {
            printf("%s\n", tr(S_HELP));
            continue;
        }
        if (strcmp(work, "S") == 0 || strcmp(work, "SCORE") == 0) {
            int black_x10, white_x10;

            score_area(s, &black_x10, &white_x10);
            printf("%s: %s %d / %s %d (x10) | %s %d/2\n",
                   tr(S_SCORE_EST), tr(S_BLACK), black_x10,
                   tr(S_WHITE), white_x10,
                   tr(S_PASSES_LABEL), s->consecutive_passes);
            continue;
        }
        if (strcmp(work, "V") == 0 || strcmp(work, "LEGAL") == 0) {
            Action moves[NUM_POINTS + 1];
            int n = legal_moves(s, moves);
            int i;
            int shown = 0;
            printf("%s (%d)\n", tr(S_LEGAL_MOVES), n);
            for (i = 0; i < n; i++) {
                if (moves[i] == PASS_MOVE)
                    continue;
                if (shown > 0 && shown % 8 == 0)
                    putchar('\n');
                printf("%c%d ", 'A' + (moves[i] % BOARD_N),
                       BOARD_N - (moves[i] / BOARD_N));
                shown++;
            }
            if (shown > 0)
                putchar('\n');
            printf("pass\n");
            continue;
        }
        if (strcmp(work, "U") == 0 || strcmp(work, "UNDO") == 0) {
            if (undo_top < 2) {
                printf("%s\n", tr(S_NOTHING_TO_UNDO));
                continue;
            }
            undo_top--;
            {
                UndoEntry prev = undo_stack[undo_top - 1];
                *s = prev.state;
                if (prev.has_log && log != NULL) {
                    int rc;
                    fflush(log);
#if _WIN32
                    _chsize_s(_fileno(log), prev.log_offset);
#else
                    rc = ftruncate(fileno(log), prev.log_offset);
                    (void)rc;
#endif
                    fseek(log, prev.log_offset, SEEK_SET);
                }
            }
            printf("%s\n", tr(S_UNDONE));
            continue;
        }
        if (strcmp(work, "Q") == 0 || strcmp(work, "QUIT") == 0) {
            printf("%s\n", tr(S_QUIT_MESSAGE));
            g_quit = 1;
            return PASS_MOVE;
        }

        Action parsed;

        if (parse_move_action(work, &parsed)) {
            point = parsed;
            if (is_legal(s, point))
                return point;
            printf("%s\n", tr(S_ILLEGAL));
            continue;
        }
        printf("%s\n", tr(S_BAD_INPUT));
    }
}