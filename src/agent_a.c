#include "agent_util.h"
#include "board_util.h"
#include "params.h"

#include <limits.h>

static int line_bonus(int p)
{
    int r = p / BOARD_N;
    int c = p % BOARD_N;
    return (r == 2 || r == 3 || r == 6 || r == 7 ||
            c == 2 || c == 3 || c == 6 || c == 7);
}

/* BFS distances from all stones of one colour through empty points.
 * Enemy stones and cities block. dist[p] = -1 if unreachable. */
static void bfs_dist(const GameState *s, int color, int dist[NUM_POINTS])
{
    int queue[NUM_POINTS];
    int head = 0, tail = 0;
    int p;

    for (p = 0; p < NUM_POINTS; p++)
        dist[p] = -1;
    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] == color) {
            dist[p] = 0;
            queue[tail++] = p;
        }
    }
    while (head < tail) {
        int p = queue[head++];
        int nb[4];
        int n = neighbors_of(p, nb);
        int i;

        for (i = 0; i < n; i++) {
            int q = nb[i];
            if (s->board[q] == CELL_EMPTY && dist[q] < 0) {
                dist[q] = dist[p] + 1;
                queue[tail++] = q;
            }
        }
    }
}

/* Area = stones + empty points closer to this colour's stones. */
static void influence_area(const GameState *s, int color, int *area)
{
    int db[NUM_POINTS], dw[NUM_POINTS];
    int stones = 0, owned = 0;
    int p;

    bfs_dist(s, CELL_BLACK, db);
    bfs_dist(s, CELL_WHITE, dw);

    for (p = 0; p < NUM_POINTS; p++) {
        if (s->board[p] == color)
            stones++;
        else if (s->board[p] == CELL_EMPTY) {
            int b = db[p], w = dw[p];
            if (b >= 0 && (w < 0 || b < w))
                owned++;
        }
    }
    *area = stones + owned;
}

Action agent_a_decide(const GameState *s)
{
    Action moves[NUM_POINTS + 1];
    int n = legal_moves(s, moves);
    int best_score = INT_MIN;
    Action best = PASS_MOVE;
    uint32_t best_hash = 0;
    int before_me, before_opp;
    int color = (s->to_move == SIDE_BLACK) ? CELL_BLACK : CELL_WHITE;
    int opp_color = (color == CELL_BLACK) ? CELL_WHITE : CELL_BLACK;
    int i;

    if (s->game_over)
        return PASS_MOVE;

    /* common endgame: one pass and we are ahead -> pass */
    if (s->consecutive_passes == 1) {
        int b, w;
        score_area(s, &b, &w);
        if (color == CELL_BLACK) {
            if (b > w)
                return PASS_MOVE;
        } else if (w > b) {
            return PASS_MOVE;
        }
    }

    influence_area(s, color, &before_me);
    influence_area(s, opp_color, &before_opp);

    for (i = 0; i < n; i++) {
        Action p = moves[i];
        GameState tmp = *s;
        int cap, after_me, after_opp;
        int score, self_atari;

        if (p == PASS_MOVE)
            continue;

        cap = place_and_capture(&tmp, p, color);
        if (cap == 0 && fills_own_eye(s, p, color))
            continue; /* do not fill an eye for no capture */

        after_me = 0;
        after_opp = 0;
        influence_area(&tmp, color, &after_me);
        influence_area(&tmp, opp_color, &after_opp);

        self_atari = move_self_atari(s, p, color);
        score = g_params.a_w_area *
                ((after_me - after_opp) - (before_me - before_opp)) +
                (line_bonus(p) ? g_params.a_w_line : 0) +
                (adjacent_own(&tmp, p, color) ? g_params.a_w_connect : 0) +
                g_params.a_w_capture * cap -
                (self_atari ? g_params.a_pen_self_atari : 0);

        if (score > best_score) {
            best_score = score;
            best = p;
            best_hash = hash32(s->rng_seed, (uint32_t)s->ply, (uint32_t)p);
        } else if (score == best_score) {
            uint32_t h = hash32(s->rng_seed, (uint32_t)s->ply, (uint32_t)p);
            if (h > best_hash) {
                best = p;
                best_hash = h;
            }
        }
    }

    if (best_score <= 0 && s->ply >= 30)
        return PASS_MOVE;
    return best;
}
