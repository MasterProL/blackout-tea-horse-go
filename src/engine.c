#include "game.h"
#include "params.h"
#include "rules.h"
#include "log.h"
#include "ui.h"
#include "i18n.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static const char *agent_name(int agent)
{
    return agent == AGENT_A ? "A" : "B";
}

static Action parse_move_text(const char *text)
{
    Action a;
    return parse_move_action(text, &a) ? a : -1;
}

int play_game(GameState *s, FILE *log, int random_opening_plies,
              Action (*human)(GameState *, FILE *), int human_side)
{
    if (log != NULL) {
        fprintf(log, "# seed=%u black=%s komi=5.5 params=",
                s->rng_seed, agent_name(s->agent_of_side[SIDE_BLACK]));
        log_params(log);
        fprintf(log, " v=1\n");
    }

    while (!s->game_over) {
        Action a;
        int side;
        const char *note = "";

        if (s->ply < random_opening_plies) {
            Action moves[NUM_POINTS + 1];
            Action candidates[NUM_POINTS];
            int n = legal_moves(s, moves);
            int count = 0;
            int i;

            for (i = 0; i < n; i++)
                if (moves[i] != PASS_MOVE)
                    candidates[count++] = moves[i];
            if (count == 0)
                a = PASS_MOVE;
            else
                a = candidates[rng_next(s) % count];
        } else if (human != NULL &&
                   (human_side >= 0 ? s->to_move == human_side : 1)) {
                a = human(s, log);
                if (a == UNDO_MOVE)
                    continue;
                if (ui_quit_requested())
                    return -1;
            } else {
                a = (s->agent_of_side[s->to_move] == AGENT_A)
                        ? agent_a_decide(s)
                        : agent_b_decide(s);
            }

        if (a != PASS_MOVE && !is_legal(s, a)) {
            a = PASS_MOVE;
            note = "ILLEGAL->PASS";
        }

        side = s->to_move;
        resolve_turn(s, a);
        if (log != NULL)
            log_move(log, s, side, a, note[0] == 'I');
        if (ui_watch_enabled())
            ui_draw(s);
        if (ui_quit_requested())
            return -1;
    }

    return s->winner_side;
}

static int replay_to(const char *path, GameState *out, int interactive)
{
    FILE *f = fopen(path, "r");
    char line[2048];
    unsigned seed = 0;
    char black_char = 'B';
    GameState s;
    int ok = 0;

    if (f == NULL)
        return -1;
    if (fgets(line, sizeof line, f) == NULL) {
        fclose(f);
        return -1;
    }
    if (sscanf(line, "# seed=%u black=%c", &seed, &black_char) != 2) {
        fclose(f);
        return -1;
    }

    {
        const char *p = strstr(line, "params=");
        if (p != NULL) {
            char *q;
            p += 7;
            {
                char *end = strstr(p, " v=1");
                if (end != NULL)
                    *end = '\0';
            }
            q = (char *)p;
            while (*q != '\0') {
                char *start;
                char *eq;
                while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n')
                    q++;
                if (*q == '\0')
                    break;
                start = q;
                while (*q != '\0' && *q != ' ' && *q != '\t' &&
                       *q != '\r' && *q != '\n')
                    q++;
                if (*q != '\0')
                    *q = '\0';
                eq = strchr(start, '=');
                if (eq != NULL) {
                    *eq = '\0';
                    params_set(start, atoi(eq + 1));
                }
                if (*q != '\0')
                    q++;
            }
        }
    }

    state_init(&s, seed, black_char == 'A' ? AGENT_A : AGENT_B);
    ok = 1;

    while (ok && fgets(line, sizeof line, f) != NULL) {
        int ply, cap_black, cap_white;
        char side[16], move[32], note[128];
        Action a;

        if (line[0] == '#')
            continue;
        if (sscanf(line, "%d,%15[^,],%31[^,],%d,%d,%127[^\n]",
                   &ply, side, move, &cap_black, &cap_white, note) < 5)
            continue;
        a = parse_move_text(move);
        if (a < 0)
            continue;
        resolve_turn(&s, a);
        if (interactive) {
            ui_draw(&s);
            printf("%s\n", move);
            printf("%s", tr(S_ENTER));
            fflush(stdout);
            if (fgets(line, sizeof line, stdin) == NULL)
                break;
        } else {
            /* Silent when used by tests; the interactive CLI prints each step. */
        }
    }

    *out = s;
    fclose(f);
    return 0;
}

int replay_log_final(const char *path, GameState *out, int interactive)
{
    return replay_to(path, out, interactive);
}

int replay_log(const char *path, int interactive)
{
    GameState s;

    if (replay_to(path, &s, interactive) != 0)
        return -1;

    {
        int b, w;
        score_area(&s, &b, &w);
        printf("\n%s: %s\n", tr(S_WINNER),
               s.winner_side == SIDE_BLACK ? tr(S_BLACK) :
               s.winner_side == SIDE_WHITE ? tr(S_WHITE) : tr(S_DRAW));
        printf("%s: %s %d / %s %d (x10)\n",
               tr(S_SCORE), tr(S_BLACK), b, tr(S_WHITE), w);
    }
    return 0;
}
