#ifndef LOG_H
#define LOG_H

#include "game.h"
#include <stdio.h>

void log_params(FILE *log);
void log_move(FILE *log, const GameState *s, int side, Action a, int illegal);

#endif
