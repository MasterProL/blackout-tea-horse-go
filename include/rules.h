#ifndef RULES_H
#define RULES_H

#include "game.h"
#include "params.h"

/* Rules and scoring. */
void state_init(GameState *s, uint32_t seed, int agent_black);
int  is_legal(const GameState *s, Action a);
int  try_apply_move(const GameState *s, Action point, int color,
                    GameState *out, int *captured);
int  move_captures(const GameState *s, Action point, int color, int *captured);
int legal_moves(const GameState *s, Action out[NUM_POINTS + 1]);
void resolve_turn(GameState *s, Action a);
int  group_info(const GameState *s, int point, int *liberties);
int  parse_move_action(const char *text, Action *out);
void strip_cities(GameState *s);
void score_area(const GameState *s, int *black_x10, int *white_x10);
uint32_t rng_next(GameState *s);
uint32_t hash32(uint32_t a, uint32_t b, uint32_t c);

#endif
