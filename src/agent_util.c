#include "agent_util.h"
#include "board_util.h"

#include <string.h>

int fills_own_eye(const GameState *s, int point, int color)
{
    int nb[4];
    int n = neighbors_of(point, nb);
    int i;

    if (s->board[point] != CELL_EMPTY)
        return 0;
    for (i = 0; i < n; i++) {
        int q = nb[i];
        if (s->board[q] == CELL_CITY)
            continue;
        if (s->board[q] != color)
            return 0;
    }
    return 1;
}

int move_self_atari(const GameState *s, int point, int color)
{
    GameState tmp = *s;
    int captured = place_and_capture(&tmp, point, color);
    int libs;

    if (captured != 0)
        return 0;
    if (group_info(&tmp, point, &libs) != 1)
        return 0;
    return libs == 1;
}

void count_enemy_groups_libs(const GameState *s, int enemy, int *one, int *two)
{
    uint8_t visited[NUM_POINTS];
    int stack[NUM_POINTS];
    int p;

    *one = 0;
    *two = 0;
    memset(visited, 0, sizeof visited);

    for (p = 0; p < NUM_POINTS; p++) {
        int libs, top = 0;

        if (s->board[p] != enemy || visited[p])
            continue;
        group_info(s, p, &libs);
        if (libs == 1)
            (*one)++;
        else if (libs == 2)
            (*two)++;

        /* mark the whole group visited */
        visited[p] = 1;
        stack[top++] = p;
        while (top > 0) {
            int q = stack[--top];
            int nb[4];
            int n = neighbors_of(q, nb);
            int i;

            for (i = 0; i < n; i++) {
                int r = nb[i];
                if (s->board[r] == enemy && !visited[r]) {
                    visited[r] = 1;
                    stack[top++] = r;
                }
            }
        }
    }
}

int adjacent_own(const GameState *s, int point, int color)
{
    int nb[4];
    int n = neighbors_of(point, nb);
    int i;

    for (i = 0; i < n; i++)
        if (s->board[nb[i]] == color)
            return 1;
    return 0;
}

int touches_enemy_8(const GameState *s, int point, int enemy)
{
    int r = point / BOARD_N;
    int c = point % BOARD_N;
    int dr, dc;

    for (dr = -1; dr <= 1; dr++) {
        for (dc = -1; dc <= 1; dc++) {
            int rr = r + dr;
            int cc = c + dc;
            if (rr < 0 || cc < 0 || rr >= BOARD_N || cc >= BOARD_N)
                continue;
            if (s->board[rr * BOARD_N + cc] == enemy)
                return 1;
        }
    }
    return 0;
}
