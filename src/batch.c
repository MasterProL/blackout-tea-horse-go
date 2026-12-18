#include "batch.h"
#include "engine.h"
#include "game.h"
#include "params.h"
#include "rules.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0777)
#endif

#define ROW_LEN 512
#define MAX_ROWS 2048

typedef struct {
    int games;
    int wins_a;
    int wins_b;
    int draws;
    int sum_plies;
    int sum_cap_black;
    int sum_cap_white;
} Stats;

static void ensure_dir(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return;
    MKDIR(path);
}

static void ensure_parent(const char *path)
{
    char buf[1024];
    char *slash;

    if (path == NULL)
        return;
    snprintf(buf, sizeof buf, "%s", path);
    slash = strrchr(buf, '/');
#ifdef _WIN32
    if (slash == NULL)
        slash = strrchr(buf, '\\');
#endif
    if (slash != NULL) {
        *slash = '\0';
        if (buf[0] != '\0')
            ensure_dir(buf);
    }
}

static int run_one(int game_id, int seed, int black_agent, int no_cities,
                   const char *param, int value, int apply, char *row, size_t cap,
                   Stats *st)
{
    GameState s;
    int b, w;
    int winner_agent;
    const char *end_reason;

    state_init(&s, (uint32_t)seed, black_agent);
    if (no_cities)
        strip_cities(&s);
    if (apply && param != NULL && strcmp(param, "cities") != 0 &&
        !params_set(param, value))
        return 0;

    play_game(&s, NULL, g_params.random_opening_plies, NULL, -1);
    score_area(&s, &b, &w);

    if (s.winner_side == SIDE_BLACK)
        winner_agent = s.agent_of_side[SIDE_BLACK];
    else if (s.winner_side == SIDE_WHITE)
        winner_agent = s.agent_of_side[SIDE_WHITE];
    else
        winner_agent = -1;

    end_reason = (s.end_reason == END_PASS) ? "PASS" : "CAP";
    if (winner_agent < 0)
        snprintf(row, cap,
                 "%d,%d,%s,DRAW,DRAW,%d,%s,%d,%d,%d,%d,%s,%d\n",
                 game_id, seed, black_agent == AGENT_A ? "A" : "B",
                 s.ply, end_reason, b, w, s.captures[SIDE_BLACK],
                 s.captures[SIDE_WHITE], param ? param : "", value);
    else
        snprintf(row, cap,
                 "%d,%d,%s,%s,%s,%d,%s,%d,%d,%d,%d,%s,%d\n",
                 game_id, seed, black_agent == AGENT_A ? "A" : "B",
                 winner_agent == AGENT_A ? "A" : "B",
                 s.winner_side == SIDE_BLACK ? "BLACK" : "WHITE",
                 s.ply, end_reason, b, w, s.captures[SIDE_BLACK],
                 s.captures[SIDE_WHITE], param ? param : "", value);

    st->games++;
    if (winner_agent == AGENT_A)
        st->wins_a++;
    else if (winner_agent == AGENT_B)
        st->wins_b++;
    else
        st->draws++;
    st->sum_plies += s.ply;
    st->sum_cap_black += s.captures[SIDE_BLACK];
    st->sum_cap_white += s.captures[SIDE_WHITE];
    return 1;
}

static int run_games(int games, int no_cities, const char *param, int value,
                     int apply, char rows[][ROW_LEN], int max_rows, int *count,
                     Stats *st)
{
    int seeds = games / 2;
    int i, swap;
    int game_id = 0;

    if (games <= 0 || games % 2 != 0)
        return 0;
    *count = 0;
    memset(st, 0, sizeof *st);

    for (i = 0; i < seeds; i++) {
        for (swap = 0; swap < 2; swap++) {
            char row[ROW_LEN];
            int black_agent = swap ? AGENT_B : AGENT_A;

            game_id++;
            if (!run_one(game_id, i + 1, black_agent, no_cities, param, value,
                         apply, row, sizeof row, st))
                return 0;
            if (*count >= max_rows)
                return 0;
            snprintf(rows[*count], ROW_LEN, "%s", row);
            (*count)++;
        }
    }
    return 1;
}

static void print_csv_header(FILE *f)
{
    fprintf(f,
            "game_id,seed,black_agent,winner_agent,winner_side,plies,end_reason,"
            "black_x10,white_x10,captures_black,captures_white,param,value\n");
}

static void print_stats(const Stats *st)
{
    printf("games=%d wins_A=%d wins_B=%d draws=%d avg_plies=%.1f "
           "avg_captures_B=%.1f avg_captures_W=%.1f\n",
           st->games, st->wins_a, st->wins_b, st->draws,
           st->games > 0 ? (double)st->sum_plies / st->games : 0.0,
           st->games > 0 ? (double)st->sum_cap_black / st->games : 0.0,
           st->games > 0 ? (double)st->sum_cap_white / st->games : 0.0);
}

static int append_rows(const char *path, char rows[][ROW_LEN], int count)
{
    FILE *f;
    int i;

    f = fopen(path, "a");
    if (f == NULL) {
        perror(path);
        return 0;
    }
    for (i = 0; i < count; i++)
        fputs(rows[i], f);
    fclose(f);
    return 1;
}

static int reproducible(int games, int no_cities, const char *param, int value,
                        char rows[][ROW_LEN])
{
    static char rows2[MAX_ROWS][ROW_LEN];
    int count2 = 0;
    Stats st2;
    int seeds = games / 2;
    int n = seeds < 3 ? seeds : 3;
    int expect = n * 2;
    int i;

    if (!run_games(games, no_cities, param, value, 1, rows2, MAX_ROWS, &count2, &st2))
        return 0;
    for (i = 0; i < expect; i++) {
        if (strcmp(rows[i], rows2[i]) != 0) {
            printf("REPRODUCIBILITY MISMATCH at game %d\n", i + 1);
            return 0;
        }
    }
    return 1;
}

static int write_rows(const char *path, char rows[][ROW_LEN], int count)
{
    FILE *f;
    int i;

    ensure_parent(path);
    f = fopen(path, "w");
    if (f == NULL) {
        perror(path);
        return 0;
    }
    print_csv_header(f);
    for (i = 0; i < count; i++)
        fputs(rows[i], f);
    fclose(f);
    return 1;
}

int batch_run(int games, const char *out, int no_cities,
              const char *param, int value)
{
    static char rows[MAX_ROWS][ROW_LEN];
    int count = 0;
    Stats st;
    int ok;

    if (!run_games(games, no_cities, param, value, 1, rows, MAX_ROWS, &count, &st))
        return 1;
    if (!write_rows(out, rows, count))
        return 1;
    ok = reproducible(games, no_cities, param, value, rows);
    if (!ok) {
        printf("REPRODUCIBILITY CHECK FAILED\n");
        return 1;
    }
    print_stats(&st);
    printf("wrote %s (%d games, %d seeds, cities=%s)\n", out, count, games / 2,
           no_cities ? "off" : "on");
    return 0;
}

int sweep_run(const char *out, int games)
{
    static char rows[MAX_ROWS][ROW_LEN];
    int count = 0;
    Stats st;
    int values[4] = {0, 1, 2, 4};
    int i;
    FILE *f;
    const char *path = (out != NULL && out[0] != '\0') ? out : "results/sweep.csv";

    if (games <= 0 || games % 2 != 0 || games > 300) {
        fprintf(stderr, "sweep games must be a positive even number <= 300\n");
        return 1;
    }

    ensure_parent(path);
    f = fopen(path, "w");
    if (f == NULL) {
        perror(path);
        return 1;
    }
    print_csv_header(f);
    fclose(f);

    for (i = 0; i < 4; i++) {
        params_reset();
        /* Set the parameter once before the run, like the batch --set path.
         * Pass NULL/apply=1 so the sweep uses the same per-game setup as the
         * batch runner instead of a separate apply=0 path. */
        if (!params_set("b_aggression", values[i]))
            return 1;
        if (!run_games(games, 0, "b_aggression", values[i], 1, rows, MAX_ROWS,
                       &count, &st))
            return 1;
        if (!append_rows(path, rows, count))
            return 1;
        printf("b_aggression=%d: ", values[i]);
        print_stats(&st);
    }

    /* cities off at default aggression */
    count = 0;
    memset(&st, 0, sizeof st);
    params_reset();
    if (!run_games(games, 1, "cities", 0, 1, rows, MAX_ROWS, &count, &st))
        return 1;
    if (!append_rows(path, rows, count))
                return 1;
        printf("cities=0: ");
    print_stats(&st);

    /* cities on at default aggression */
    count = 0;
    memset(&st, 0, sizeof st);
    params_reset();
    if (!run_games(games, 0, "cities", 1, 1, rows, MAX_ROWS, &count, &st))
        return 1;
    if (!append_rows(path, rows, count))
                return 1;
        printf("cities=1: ");
    print_stats(&st);

    return 0;
}
