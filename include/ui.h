#ifndef UI_H
#define UI_H

#include "game.h"

#include <stdio.h>

#define UNDO_MOVE (-2)

void ui_draw(const GameState *s);
Action human_move(GameState *s, FILE *log);
int ui_quit_requested(void);
void ui_set_watch(int on);
int ui_watch_enabled(void);
void ui_init(const char *style, int no_color);

#endif
