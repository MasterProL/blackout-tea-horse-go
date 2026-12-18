#include "game.h"

#include <stdio.h>
#include <string.h>

void scene_default(GameState *s)
{
    memset(s->board, 0, sizeof s->board);
    /* four neutral cities: 4-fold symmetric */
    s->board[2 * BOARD_N + 2] = CELL_CITY;
    s->board[2 * BOARD_N + 6] = CELL_CITY;
    s->board[6 * BOARD_N + 2] = CELL_CITY;
    s->board[6 * BOARD_N + 6] = CELL_CITY;
}

int scene_load(GameState *s, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    int lines = 0;
    int row = 0;

    if (!f)
        return -1;

    memset(s->board, 0, sizeof s->board);

    while (fgets(line, sizeof line, f)) {
        int len = (int)strlen(line);
        int i;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        /* skip comments and blank lines */
        {
            int start = 0;
            while (line[start] == ' ' || line[start] == '\t')
                start++;
            if (line[start] == '\0' || line[start] == '#')
                continue;
        }

        if (len != 9) {
            fclose(f);
            return -1;
        }
        if (++lines > 9) {
            fclose(f);
            return -1;
        }

        for (i = 0; i < 9; i++) {
            char ch = line[i];
            int cell;

            if (ch == '.')
                cell = CELL_EMPTY;
            else if (ch == 'C')
                cell = CELL_CITY;
            else if (ch == 'X')
                cell = CELL_BLACK;
            else if (ch == 'O')
                cell = CELL_WHITE;
            else {
                fclose(f);
                return -1;
            }
            s->board[row * 9 + i] = (uint8_t)cell;
        }
        row++;
    }

    fclose(f);
    if (lines != 9 || row != 9)
        return -1;
    return 0;
}
