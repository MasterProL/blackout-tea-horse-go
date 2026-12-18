#include "log.h"
#include "params.h"

#include <stdio.h>

void log_params(FILE *log)
{
    fprintf(log,
            "city_bonus=%d a_w_area=%d a_w_line=%d a_w_connect=%d a_w_capture=%d "
            "a_pen_self_atari=%d b_aggression=%d b_w_capture=%d b_w_atari=%d "
            "b_w_pressure=%d b_w_rescue=%d b_w_contact=%d b_pen_self_atari=%d "
            "random_opening_plies=%d",
            g_params.city_bonus, g_params.a_w_area, g_params.a_w_line,
            g_params.a_w_connect, g_params.a_w_capture, g_params.a_pen_self_atari,
            g_params.b_aggression, g_params.b_w_capture, g_params.b_w_atari,
            g_params.b_w_pressure, g_params.b_w_rescue, g_params.b_w_contact,
            g_params.b_pen_self_atari, g_params.random_opening_plies);
}

void log_move(FILE *log, const GameState *s, int side, Action a, int illegal)
{
    char move[16];

    if (a == PASS_MOVE)
        snprintf(move, sizeof move, "pass");
    else
        snprintf(move, sizeof move, "%c%d", 'A' + (a % BOARD_N), BOARD_N - (a / BOARD_N));

    fprintf(log, "%d,%s,%s,%d,%d,%s\n", s->ply,
            side == SIDE_BLACK ? "B" : "W",
            move, s->captures[CELL_BLACK], s->captures[SIDE_WHITE],
            illegal ? "ILLEGAL->PASS" : "");
}
