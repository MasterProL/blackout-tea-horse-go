#include "rules.h"
#include "board_util.h"

#include <string.h>
#include <ctype.h>

static int is_stone(int cell)
{
    return cell == CELL_BLACK || cell == CELL_WHITE;
}

/* Parse one move token: "E5"/"e5"/"e 5"/"e,5" or "pass".
 * Returns 1 and fills *out on success, 0 otherwise. */
int parse_move_action(const char *text, Action *out)
{
    char buf[32], clean[32];
    size_t i, j = 0;
    const char *p;

    if (text == NULL || out == NULL)
        return 0;

    p = text;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    for (i = 0; p[i] != '\0' && j < sizeof buf - 1; i++)
        buf[j++] = (char)toupper((unsigned char)p[i]);
    buf[j] = '\0';
    while (j > 0 && (buf[j - 1] == ' ' || buf[j - 1] == '\t' ||
                     buf[j - 1] == '\r' || buf[j - 1] == '\n'))
        buf[--j] = '\0';

    if (strcmp(buf, "PASS") == 0) {
        *out = PASS_MOVE;
        return 1;
    }

    j = 0;
    for (i = 0; buf[i] != '\0'; i++) {
        char c = buf[i];
        if (c == ' ' || c == '\t' || c == ',')
            continue;
        clean[j++] = c;
    }
    clean[j] = '\0';

    if (j == 2 && clean[0] >= 'A' && clean[0] <= 'I' &&
        clean[1] >= '1' && clean[1] <= '9') {
        *out = (BOARD_N - (clean[1] - '0')) * BOARD_N + (clean[0] - 'A');
        return 1;
    }
    return 0;
}

/* Remove every city stone; used by --no-cities and batch runs. */
void strip_cities(GameState *s)
{
    int p;

    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] == CELL_CITY)
            s->board[p] = CELL_EMPTY;
    }
}

/* Size of the group at point and number of distinct empty liberties.
 * Cities and edges are never liberties. */
int group_info(const GameState *s, int point, int *liberties)
{
    uint8_t visited[NUM_POINTS];
    uint8_t seen_lib[NUM_POINTS];
    int stack[NUM_POINTS];
    int top = 0;
    int size = 0;
    int libs = 0;
    int cell = s->board[point];
    int nb[4];

    *liberties = 0;
    if (!is_stone(cell))
        return 0;

    memset(visited, 0, sizeof visited);
    memset(seen_lib, 0, sizeof seen_lib);
    visited[point] = 1;
    stack[top++] = point;

    while (top > 0) {
        int p = stack[--top];
        int i, n;

        size++;
        n = neighbors_of(p, nb);
        for (i = 0; i < n; i++) {
            int q = nb[i];

            if (s->board[q] == CELL_EMPTY) {
                if (!seen_lib[q]) {
                    seen_lib[q] = 1;
                    libs++;
                }
            } else if (s->board[q] == cell && !visited[q]) {
                visited[q] = 1;
                stack[top++] = q;
            }
        }
    }

    *liberties = libs;
    return size;
}

/* Remove the whole group at point and return how many stones were removed. */
static int remove_group(GameState *s, int point)
{
    uint8_t visited[NUM_POINTS];
    int stack[NUM_POINTS];
    int top = 0;
    int size = 0;
    int cell = s->board[point];
    int nb[4];

    if (!is_stone(cell))
        return 0;

    memset(visited, 0, sizeof visited);
    visited[point] = 1;
    stack[top++] = point;

    while (top > 0) {
        int p = stack[--top];
        int i, n;

        size++;
        s->board[p] = CELL_EMPTY;
        n = neighbors_of(p, nb);
        for (i = 0; i < n; i++) {
            int q = nb[i];
            if (s->board[q] == cell && !visited[q]) {
                visited[q] = 1;
                stack[top++] = q;
            }
        }
    }
    return size;
}

/* Remove adjacent enemy groups with zero liberties after a stone was placed. */
static int capture_adjacent(GameState *s, int point, int self)
{
    int nb[4];
    int n = neighbors_of(point, nb);
    int captured = 0;
    int i;

    for (i = 0; i < n; i++) {
        int q = nb[i];
        int cell = s->board[q];
        int libs, size;

        if (cell == CELL_EMPTY || cell == CELL_CITY || cell == self)
            continue;
        size = group_info(s, q, &libs);
        if (size > 0 && libs == 0)
            captured += remove_group(s, q);
    }
    return captured;
}

/* Place a stone and remove adjacent enemy groups with no liberties.
 * Used by agents for one-move simulations; does not change turn/ply/captures. */
int place_and_capture(GameState *s, int point, int color)
{
    s->board[point] = color;
    return capture_adjacent(s, point, color);
}

/* Try a placement on a copy.  Returns 1 and fills out/cap when legal.
 * Turn counters and captures are left to the caller.  This is the single
 * placement legality path used by is_legal, move_captures, step_state and
 * the agent simulation loops. */
int try_apply_move(const GameState *s, Action point, int color,
                   GameState *out, int *captured)
{
    GameState tmp = *s;
    int libs;

    if (point < 0 || point >= NUM_POINTS || s->board[point] != CELL_EMPTY)
        return 0;

    tmp.board[point] = color;
    *captured = capture_adjacent(&tmp, point, color);

    if (group_info(&tmp, point, &libs) == 0 || libs == 0)
        return 0;

    /* simple ko: the result must not recreate the previous board */
    if (s->has_prev && memcmp(tmp.board, s->prev_board, NUM_POINTS) == 0)
        return 0;

    if (out != NULL)
        *out = tmp;
    return 1;
}

int is_legal(const GameState *s, Action a)
{
    GameState tmp;
    int cap;

    if (s->game_over)
        return 0;
    if (a == PASS_MOVE)
        return 1;

    return try_apply_move(s, a,
                           (s->to_move == SIDE_BLACK) ? CELL_BLACK : CELL_WHITE,
                           &tmp, &cap);
}

int move_captures(const GameState *s, Action point, int color, int *captured)
{
    GameState tmp;
    int cap;

    if (captured != NULL)
        *captured = 0;
    if (point == PASS_MOVE)
        return 0;
    if (!try_apply_move(s, point, color, &tmp, &cap))
        return 0;
    if (cap == 0)
        return 0;
    if (captured != NULL)
        *captured = cap;
    return 1;
}

int legal_moves(const GameState *s, Action out[NUM_POINTS + 1])
{
    int n = 0;
    int p;

    for (p = 0; p < NUM_POINTS; p++)
        if (is_legal(s, p))
            out[n++] = p;
    out[n] = PASS_MOVE;
    return n + 1;
}

void state_init(GameState *s, uint32_t seed, int agent_black)
{
    scene_default(s);
    /* prev_board is only read once has_prev is set, but initialise it anyway:
     * an agent or test that inspects the board before the first ply must not
     * see stack garbage, which would break cross-run reproducibility. */
    memcpy(s->prev_board, s->board, NUM_POINTS);
    s->has_prev = 0;
    s->to_move = SIDE_BLACK;
    s->ply = 0;
    s->consecutive_passes = 0;
    s->captures[0] = 0;
    s->captures[1] = 0;
    s->game_over = 0;
    s->end_reason = END_NONE;
    s->winner_side = -2;
    s->agent_of_side[SIDE_BLACK] = agent_black;
    s->agent_of_side[SIDE_WHITE] = 1 - agent_black;
    s->rng_seed = seed;
    s->rng_state = seed;
}

static int step_state(const GameState *s, Action a, GameState *out)
{
    GameState next = *s;
    int cap = 0;

    /* ko record: the board before this ply */
    memcpy(next.prev_board, s->board, NUM_POINTS);
    next.has_prev = 1;

    if (a == PASS_MOVE) {
        next.consecutive_passes++;
        next.to_move ^= 1;
        next.ply++;
    } else {
        int color = (s->to_move == SIDE_BLACK) ? CELL_BLACK : CELL_WHITE;

        if (!try_apply_move(s, a, color, &next, &cap))
            return 0;
        /* try_apply_move copies the old prev_board; the ko record for this
         * ply is the board before the current move. */
        memcpy(next.prev_board, s->board, NUM_POINTS);
        next.has_prev = 1;
        next.captures[s->to_move] += cap;
        next.consecutive_passes = 0;
        next.to_move ^= 1;
        next.ply++;
    }

    if (next.ply >= MAX_PLIES) {
        next.game_over = 1;
        next.end_reason = END_CAP;
    } else if (next.consecutive_passes >= 2) {
        next.game_over = 1;
        next.end_reason = END_PASS;
    }

    if (next.game_over) {
        int black_x10, white_x10;
        score_area(&next, &black_x10, &white_x10);
        if (black_x10 > white_x10)
            next.winner_side = SIDE_BLACK;
        else if (white_x10 > black_x10)
            next.winner_side = SIDE_WHITE;
        else
            next.winner_side = -1; /* komi makes this unreachable */
    }

    *out = next;
    return 1;
}

void resolve_turn(GameState *s, Action a)
{
    GameState next;

    /* The engine normally validates; this keeps resolve_turn safe. */
    if (!step_state(s, a, &next)) {
        if (a != PASS_MOVE && !step_state(s, PASS_MOVE, &next))
            return;
    }
    *s = next;
}

void score_area(const GameState *s, int *black_x10, int *white_x10)
{
    unsigned char visited[NUM_POINTS];
    int black = 0, white = 0;
    int p;

    memset(visited, 0, sizeof visited);

    /* empty regions: only regions touched by one color count */
    for (p = 0; p < NUM_POINTS; p++) {
        int stack[NUM_POINTS];
        int rn = 0, top = 0;
        int has_black = 0, has_white = 0;

        if (s->board[p] != CELL_EMPTY || visited[p])
            continue;

        visited[p] = 1;
        stack[top++] = p;
        while (top > 0) {
            int q = stack[--top];
            int nb[4];
            int n = neighbors_of(q, nb);
            int i;

            rn++;
            for (i = 0; i < n; i++) {
                int r = nb[i];
                if (s->board[r] == CELL_BLACK)
                    has_black = 1;
                else if (s->board[r] == CELL_WHITE)
                    has_white = 1;
                else if (s->board[r] == CELL_EMPTY && !visited[r]) {
                    visited[r] = 1;
                    stack[top++] = r;
                }
            }
        }

        if (has_black && !has_white)
            black += rn;
        else if (has_white && !has_black)
            white += rn;
    }

    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] == CELL_BLACK)
            black++;
        else if (s->board[p] == CELL_WHITE)
            white++;
    }

    black *= 10;
    white *= 10;

    /* garrison bonus for each neutral city */
    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] != CELL_CITY)
            continue;
        {
            int nb[4];
            int n = neighbors_of(p, nb);
            int bc = 0, wc = 0;
            int i;

            for (i = 0; i < n; i++) {
                if (s->board[nb[i]] == CELL_BLACK)
                    bc++;
                else if (s->board[nb[i]] == CELL_WHITE)
                    wc++;
            }
            if (bc > wc)
                black += g_params.city_bonus * 10;
            else if (wc > bc)
                white += g_params.city_bonus * 10;
        }
    }

    white += KOMI_X10; /* 5.5 komi, stored x10 */
    *black_x10 = black;
    *white_x10 = white;
}

uint32_t rng_next(GameState *s)
{
    uint32_t x = s->rng_state;

    if (x == 0)
        x = 2463534242u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s->rng_state = x;
    return x;
}

uint32_t hash32(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t x = a ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2));
    x ^= c + 0x85ebca6bu + (x << 6) + (x >> 2);
    x *= 0x7f4a7c15u;
    x ^= x >> 13;
    x *= 0xc2b2ae35u;
    x ^= x >> 16;
    return x;
}
