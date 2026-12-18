#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define BOARD_N     9
#define NUM_POINTS  81
#define PASS_MOVE   81
#define MAX_PLIES   120
#define KOMI_X10    55            /* 5.5 komi, stored x10 */

enum { CELL_EMPTY = 0, CELL_BLACK = 1, CELL_WHITE = 2, CELL_CITY = 3 };
enum { SIDE_BLACK = 0, SIDE_WHITE = 1 };
enum { END_NONE = 0, END_PASS = 1, END_CAP = 2 };
enum { AGENT_A = 0, AGENT_B = 1 };

typedef int Action;               /* 0..80 point, 81 pass */

typedef struct {
    uint8_t board[NUM_POINTS];
    uint8_t prev_board[NUM_POINTS];  /* board before the last ply (ko rule) */
    int has_prev;
    int to_move;                 /* SIDE_BLACK / SIDE_WHITE */
    int ply;                     /* plies played so far */
    int consecutive_passes;
    int captures[2];             /* stones captured BY each side */
    int game_over;
    int end_reason;
    int winner_side;             /* SIDE_* or -2 while running, -1 draw (unused) */
    int agent_of_side[2];        /* AGENT_A / AGENT_B playing each side */
    uint32_t rng_seed;
    uint32_t rng_state;          /* engine-only */
} GameState;

/* scene.c */
int  scene_load(GameState *s, const char *path);   /* 0 ok, non-zero error */
void scene_default(GameState *s);                  /* 4 neutral cities */

/* rules.c */
void state_init(GameState *s, uint32_t seed, int agent_black);
int  is_legal(const GameState *s, Action a);
int  legal_moves(const GameState *s, Action out[NUM_POINTS + 1]);
void resolve_turn(GameState *s, Action a);
int  group_info(const GameState *s, int point, int *liberties);
void score_area(const GameState *s, int *black_x10, int *white_x10);
uint32_t rng_next(GameState *s);
uint32_t hash32(uint32_t a, uint32_t b, uint32_t c);

/* agents */
Action agent_a_decide(const GameState *s);
Action agent_b_decide(const GameState *s);

#endif
