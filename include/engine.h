#ifndef ENGINE_H
#define ENGINE_H

#include "game.h"
#include <stdio.h>

/* If human != NULL and human_side < 0, both sides are human. */
int play_game(GameState *s, FILE *log, int random_opening_plies,
              Action (*human)(GameState *, FILE *), int human_side);
int replay_log(const char *path, int interactive);
int replay_log_final(const char *path, GameState *out, int interactive);

#endif
