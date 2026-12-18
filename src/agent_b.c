#include "agent_util.h"
#include "board_util.h"
#include "params.h"
#include "rules.h"

#include <limits.h>

/* Did this move rescue an adjacent own group that had <=2 liberties
 * and now has >=3?  Counted once per move. */
static int rescue_bonus(const GameState *before, const GameState *after,
                        int point, int color)
{
    int nb[4];
    int n = neighbors_of(point, nb);
    int i;

    for (i = 0; i < n; i++) {
        int q = nb[i];
        int lb, la;

        if (before->board[q] != color)
            continue;
        group_info(before, q, &lb);
        group_info(after, q, &la);
        if (lb <= 2 && la >= 3)
            return 1;
    }
    return 0;
}

/* Best number of stones the opponent could capture in one reply. */
static int best_capture_reply(const GameState *tmp, int opp_color)
{
    int best = 0;
    int p;

    for (p = 0; p < NUM_POINTS; p++) {
        int cap2;

        if (tmp->board[p] != CELL_EMPTY)
            continue;
        if (move_captures(tmp, p, opp_color, &cap2)) {
            int sc = g_params.b_w_capture * cap2;
            if (sc > best)
                best = sc;
        }
    }
    return best;
}

Action agent_b_decide(const GameState *s)
{
    Action moves[NUM_POINTS + 1];
    int n = legal_moves(s, moves);
    int best_score = INT_MIN;
    Action best = PASS_MOVE;
    uint32_t best_hash = 0;
    int color = (s->to_move == SIDE_BLACK) ? CELL_BLACK : CELL_WHITE;
    int opp_color = (color == CELL_BLACK) ? CELL_WHITE : CELL_BLACK;
    int i;

    if (s->game_over)
        return PASS_MOVE;

    for (i = 0; i < n; i++) {
        Action p = moves[i];
        GameState tmp = *s;
        int cap, one, two, rescue, contact, self_atari;
        int base, best_reply = 0, score;

        if (p == PASS_MOVE)
            continue;

        cap = place_and_capture(&tmp, p, color);
        if (cap == 0 && fills_own_eye(s, p, color))
            continue;

        count_enemy_groups_libs(&tmp, opp_color, &one, &two);
        rescue = rescue_bonus(s, &tmp, p, color);
        contact = touches_enemy_8(&tmp, p, opp_color) ? 1 : 0;
        self_atari = move_self_atari(s, p, color);

        base = g_params.b_aggression *
               (g_params.b_w_capture * cap +
                g_params.b_w_atari * one +
                g_params.b_w_pressure * two) +
               g_params.b_w_rescue * rescue +
               g_params.b_w_contact * contact -
               (self_atari ? g_params.b_pen_self_atari : 0);

        /* 2-ply: subtract opponent's best greedy capture reply. */
        best_reply = best_capture_reply(&tmp, opp_color);

        score = base - best_reply;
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

    return best;
}
