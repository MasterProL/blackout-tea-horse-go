#ifndef AGENT_UTIL_H
#define AGENT_UTIL_H

#include "game.h"

/* Place a stone and capture adjacent enemy groups with no liberties.
 * Returns the number of stones captured. Internal helper for agents. */
int place_and_capture(GameState *s, int point, int color);

/* True if playing on an empty point would fill an own eye (all
 * non-city neighbours are own stones). */
int fills_own_eye(const GameState *s, int point, int color);

/* True if the move leaves own group with exactly one liberty and captures nothing. */
int move_self_atari(const GameState *s, int point, int color);

/* Count enemy groups with one / two liberties after the current position. */
void count_enemy_groups_libs(const GameState *s, int enemy, int *one, int *two);

/* True if any orthogonal neighbour is an own stone. */
int adjacent_own(const GameState *s, int point, int color);

/* True if any of the eight neighbours (orthogonal+diagonal) is an enemy stone. */
int touches_enemy_8(const GameState *s, int point, int enemy);

#endif
