#include "game.h"
#include "rules.h"
#include "engine.h"
#include "params.h"
#include "agent_util.h"
#include "board_util.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

static int failures;
static int checks;

#define CHECK(cond)                                                     \
    do {                                                                \
        checks++;                                                       \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            failures++;                                                 \
        }                                                               \
    } while (0)

static void load_board(uint8_t *board, const char *const rows[9])
{
    int r, c;

    for (r = 0; r < 9; r++)
        for (c = 0; c < 9; c++) {
            char ch = rows[r][c];
            int cell;
            switch (ch) {
            case '.': cell = CELL_EMPTY; break;
            case 'X': cell = CELL_BLACK; break;
            case 'B': cell = CELL_BLACK; break;
            case 'O': cell = CELL_WHITE; break;
            case 'W': cell = CELL_WHITE; break;
            case 'C': cell = CELL_CITY; break;
            default:
                fprintf(stderr, "bad scene char %c\n", ch);
                exit(2);
            }
            board[r * 9 + c] = (uint8_t)cell;
        }
}

static void set_state(GameState *s, const char *const rows[9], int to_move,
                     int ply, int has_prev, const char *const prev[9])
{
    uint8_t tmp[NUM_POINTS];

    state_init(s, 12345, AGENT_A);
    load_board(s->board, rows);
    s->to_move = to_move;
    s->ply = ply;
    s->has_prev = has_prev;
    s->consecutive_passes = 0;
    s->captures[0] = 0;
    s->captures[1] = 0;
    s->game_over = 0;
    s->end_reason = END_NONE;
    s->winner_side = -2;
    if (has_prev) {
        load_board(tmp, prev);
        memcpy(s->prev_board, tmp, sizeof tmp);
    } else {
        memset(s->prev_board, 0, sizeof s->prev_board);
    }
}

static int write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (f == NULL)
        return 0;
    fputs(text, f);
    fclose(f);
    return 1;
}

static void test_default_and_scene(void)
{
    GameState s;
    Action moves[NUM_POINTS + 1];
    int n, cities, p;

    state_init(&s, 1, AGENT_A);
    n = legal_moves(&s, moves);
    CHECK(n == 78); /* 77 empty points + pass */
    cities = 0;
    for (p = 0; p < NUM_POINTS; p++)
        if (s.board[p] == CELL_CITY)
            cities++;
    CHECK(cities == 4);
    CHECK(is_legal(&s, 0));
    CHECK(is_legal(&s, PASS_MOVE));

    CHECK(scene_load(&s, "data/default_scene.txt") == 0);
    cities = 0;
    for (p = 0; p < NUM_POINTS; p++)
        if (s.board[p] == CELL_CITY)
            cities++;
    CHECK(cities == 4);
    CHECK(s.board[2 * BOARD_N + 2] == CELL_CITY);
}

static void test_scene_errors(void)
{
    GameState s;
    const char *eight =
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n";
    const char *ten =
        "..........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n";
    const char *bad =
        ".........\n"
        "...Z.....\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n"
        ".........\n";

    CHECK(scene_load(&s, "build/definitely_missing_scene.txt") != 0);
    CHECK(write_text("build/eight_lines.txt", eight));
    CHECK(scene_load(&s, "build/eight_lines.txt") != 0);
    CHECK(write_text("build/ten_columns.txt", ten));
    CHECK(scene_load(&s, "build/ten_columns.txt") != 0);
    CHECK(write_text("build/bad_char.txt", bad));
    CHECK(scene_load(&s, "build/bad_char.txt") != 0);
    remove("build/eight_lines.txt");
    remove("build/ten_columns.txt");
    remove("build/bad_char.txt");
}

static void test_suicide(void)
{
    static const char *rows[9] = {
        ".........",
        ".........",
        ".........",
        "....X....",
        "...X.X...",
        "....X....",
        ".........",
        ".........",
        "........."
    };
    GameState s;

    set_state(&s, rows, SIDE_WHITE, 10, 0, NULL);
    CHECK(!is_legal(&s, 4 * BOARD_N + 4)); /* filling own eye with no capture */
    CHECK(is_legal(&s, 0));
    CHECK(is_legal(&s, PASS_MOVE));
}

static void test_capture(void)
{
    static const char *rows[9] = {
        ".........",
        ".........",
        ".........",
        "....X....",
        "...XO....",
        "....X....",
        ".........",
        ".........",
        "........."
    };
    GameState s;

    set_state(&s, rows, SIDE_BLACK, 10, 0, NULL);
    CHECK(is_legal(&s, 4 * BOARD_N + 5));
    resolve_turn(&s, 4 * BOARD_N + 5);
    CHECK(s.captures[SIDE_BLACK] == 1);
    CHECK(s.board[4 * BOARD_N + 4] == CELL_EMPTY);
    CHECK(s.board[4 * BOARD_N + 5] == CELL_BLACK);
}

static void test_capture_group_and_double(void)
{
    static const char *group_rows[9] = {
        ".........",
        ".........",
        ".........",
        ".....X...",
        "...BWWB..",
        "....XX...",
        ".........",
        ".........",
        "........."
    };
    static const char *double_rows[9] = {
        ".........",
        ".........",
        ".........",
        "....X.X..",
        "...BW.WB.",
        "....X.X..",
        ".........",
        ".........",
        "........."
    };
    GameState s;
    int libs;

    /* A two-stone white group with one liberty: black captures both. */
    set_state(&s, group_rows, SIDE_BLACK, 10, 0, NULL);
    CHECK(group_info(&s, 4 * BOARD_N + 4, &libs) == 2);
    CHECK(libs == 1);
    CHECK(is_legal(&s, 3 * BOARD_N + 4));
    resolve_turn(&s, 3 * BOARD_N + 4);
    CHECK(s.captures[SIDE_BLACK] == 2);
    CHECK(s.board[4 * BOARD_N + 4] == CELL_EMPTY);
    CHECK(s.board[4 * BOARD_N + 5] == CELL_EMPTY);

    /* Two separate white stones sharing one liberty: one move captures both. */
    set_state(&s, double_rows, SIDE_BLACK, 10, 0, NULL);
    CHECK(group_info(&s, 4 * BOARD_N + 4, &libs) == 1 && libs == 1);
    CHECK(group_info(&s, 4 * BOARD_N + 6, &libs) == 1 && libs == 1);
    CHECK(is_legal(&s, 4 * BOARD_N + 5));
    resolve_turn(&s, 4 * BOARD_N + 5);
    CHECK(s.captures[SIDE_BLACK] == 2);
    CHECK(s.board[4 * BOARD_N + 4] == CELL_EMPTY);
    CHECK(s.board[4 * BOARD_N + 6] == CELL_EMPTY);
    CHECK(s.board[4 * BOARD_N + 5] == CELL_BLACK);
}

static void test_city_liberties(void)
{
    static const char *with_city[9] = {
        ".........",
        ".........",
        ".........",
        "....C....",
        "....O....",
        ".........",
        ".........",
        ".........",
        "........."
    };
    GameState s, no_city;
    int libs, libs2;

    set_state(&s, with_city, SIDE_BLACK, 1, 0, NULL);
    CHECK(group_info(&s, 4 * BOARD_N + 4, &libs) == 1);
    CHECK(libs == 3); /* the city is not a liberty */
    no_city = s;
    no_city.board[3 * BOARD_N + 4] = CELL_EMPTY;
    CHECK(group_info(&no_city, 4 * BOARD_N + 4, &libs2) == 1);
    CHECK(libs2 == 4);
}

static void test_ko(void)
{
    static const char *current[9] = {
        ".........",
        ".........",
        ".........",
        "....WB...",
        "...WB.B..",
        "....WB...",
        ".........",
        ".........",
        "........."
    };
    static const char *previous[9] = {
        ".........",
        ".........",
        ".........",
        "....WB...",
        "...W.WB..",
        "....WB...",
        ".........",
        ".........",
        "........."
    };
    GameState s, s2;
    int p = 4 * BOARD_N + 5; /* the ko point */

    set_state(&s, current, SIDE_WHITE, 10, 1, previous);
    CHECK(!is_legal(&s, p));      /* immediate recapture is forbidden */
    CHECK(is_legal(&s, 0));       /* other moves are fine */

    memcpy(&s2, &s, sizeof s2);
    memcpy(s2.prev_board, s.board, sizeof s.board);
    CHECK(is_legal(&s2, p));      /* not a ko against the current board */

    /* After two moves elsewhere the ko shape is no longer the previous
     * board, so the recapture is legal again. */
    set_state(&s, current, SIDE_WHITE, 10, 1, previous);
    CHECK(!is_legal(&s, p));
    resolve_turn(&s, 0);          /* White plays elsewhere */
    resolve_turn(&s, 1);          /* Black plays elsewhere */
    CHECK(is_legal(&s, p));
}

static void test_score_ring(void)
{
    static const char *rows[9] = {
        "XXX......",
        "X.X......",
        "XXX......",
        ".........",
        ".........",
        ".........",
        ".........",
        ".........",
        "........O."
    };
    GameState s;
    int b, w;

    set_state(&s, rows, SIDE_BLACK, 1, 0, NULL);
    score_area(&s, &b, &w);
    CHECK(b == 90);   /* 8 stones + 1 eye, x10 */
    CHECK(w == 65);   /* 1 stone + 55 komi, x10 */
}

static void test_city_bonus(void)
{
    GameState s;
    int p;
    int b, w;

    state_init(&s, 99, AGENT_A);
    for (p = 0; p < NUM_POINTS; p++)
        s.board[p] = CELL_BLACK;
    s.board[4 * BOARD_N + 4] = CELL_CITY;
    score_area(&s, &b, &w);
    CHECK(b == 80 * 10 + 30);   /* 80 stones + city, x10 */
    CHECK(w == 55);             /* komi only */
}

static void test_city_tie_and_bonus_zero(void)
{
    GameState s;
    int p, b, w;
    int saved;

    /* Two black and two white neighbours: the city is neutral. */
    state_init(&s, 77, AGENT_A);
    for (p = 0; p < NUM_POINTS; p++)
        s.board[p] = CELL_BLACK;
    s.board[4 * BOARD_N + 4] = CELL_CITY;
    s.board[3 * BOARD_N + 4] = CELL_WHITE;
    s.board[4 * BOARD_N + 5] = CELL_WHITE;
    score_area(&s, &b, &w);
    CHECK(b == 78 * 10);   /* 78 stones, no city bonus, x10 */
    CHECK(w == 2 * 10 + 55);

    /* city_bonus=0 disables the garrison bonus. */
    saved = g_params.city_bonus;
    g_params.city_bonus = 0;
    state_init(&s, 78, AGENT_A);
    for (p = 0; p < NUM_POINTS; p++)
        s.board[p] = CELL_BLACK;
    s.board[4 * BOARD_N + 4] = CELL_CITY;
    score_area(&s, &b, &w);
    CHECK(b == 80 * 10);
    CHECK(w == 55);
    g_params.city_bonus = saved;
}

static void test_end_pass(void)
{
    GameState s;

    state_init(&s, 5, AGENT_A);
    s.consecutive_passes = 1;
    s.to_move = SIDE_BLACK;
    s.ply = 100;
    resolve_turn(&s, PASS_MOVE);
    CHECK(s.game_over);
    CHECK(s.end_reason == END_PASS);
    CHECK(s.winner_side == SIDE_WHITE); /* 0 vs 55 komi */
}

static void test_end_cap(void)
{
    GameState s;

    state_init(&s, 5, AGENT_A);
    s.ply = MAX_PLIES - 1;
    s.to_move = SIDE_BLACK;
    s.consecutive_passes = 0;
    CHECK(is_legal(&s, 0));
    resolve_turn(&s, 0);
    CHECK(s.game_over);
    CHECK(s.end_reason == END_CAP);
}

static int slurp(FILE *f, char *buf, size_t cap)
{
    size_t n;
    rewind(f);
    n = fread(buf, 1, cap - 1, f);
    buf[n] = '\0';
    return (int)n;
}

static void test_determinism(void)
{
    GameState a, b;
    FILE *fa = tmpfile(), *fb = tmpfile();
    char la[262144], lb[262144];

    CHECK(fa != NULL && fb != NULL);
    if (fa == NULL || fb == NULL)
        return;
    state_init(&a, 7, AGENT_A);
    state_init(&b, 7, AGENT_A);
    play_game(&a, fa, 4, NULL, -1);
    play_game(&b, fb, 4, NULL, -1);
    CHECK(slurp(fa, la, sizeof la) > 0);
    CHECK(slurp(fb, lb, sizeof lb) > 0);
    CHECK(strcmp(la, lb) == 0);
    CHECK(a.winner_side == b.winner_side);
    fclose(fa);
    fclose(fb);
}

static void test_replay(void)
{
    GameState s, r;
    FILE *f = fopen("build/replay_test.log", "w");
    int b1, w1, b2, w2;

    CHECK(f != NULL);
    if (f == NULL)
        return;
    state_init(&s, 11, AGENT_A);
    play_game(&s, f, 4, NULL, -1);
    fclose(f);

    CHECK(replay_log_final("build/replay_test.log", &r, 0) == 0);
    CHECK(memcmp(r.board, s.board, NUM_POINTS) == 0);
    CHECK(r.ply == s.ply);
    CHECK(r.winner_side == s.winner_side);
    score_area(&s, &b1, &w1);
    score_area(&r, &b2, &w2);
    CHECK(b1 == b2 && w1 == w2);
    remove("build/replay_test.log");
}

static int test_rescue_bonus(const GameState *before, const GameState *after,
                        int point, int color)
{
    int nb[4];
    int n = neighbors_of(point, nb);
    int i;

    for (i = 0; i < n; i++) {
        int q = nb[i];
        int lb, la;

        if (before->board[q] != color)
            continue;
        group_info(before, q, &lb);
        group_info(after, q, &la);
        if (lb <= 2 && la >= 3)
            return 1;
    }
    return 0;
}

/* Brute-force copy of the old Agent B reply scan (all empty points), used
 * to prove the pruned reply candidate set chooses the same move. */
static Action brute_b_decide(const GameState *s)
{
    Action moves[NUM_POINTS + 1];
    int n = legal_moves(s, moves);
    int best_score = INT_MIN;
    Action best = PASS_MOVE;
    uint32_t best_hash = 0;
    int color = (s->to_move == SIDE_BLACK) ? CELL_BLACK : CELL_WHITE;
    int opp_color = (color == CELL_BLACK) ? CELL_WHITE : CELL_BLACK;
    int i;

    if (s->game_over)
        return PASS_MOVE;

    for (i = 0; i < n; i++) {
        Action p = moves[i];
        GameState tmp = *s;
        int cap, one, two, rescue, contact, self_atari;
        int base, best_reply = 0, score;

        if (p == PASS_MOVE)
            continue;

        cap = place_and_capture(&tmp, p, color);
        if (cap == 0 && fills_own_eye(s, p, color))
            continue;

        count_enemy_groups_libs(&tmp, opp_color, &one, &two);
        rescue = test_rescue_bonus(s, &tmp, p, color);
        contact = touches_enemy_8(&tmp, p, opp_color) ? 1 : 0;
        self_atari = move_self_atari(s, p, color);

        base = g_params.b_aggression *
               (g_params.b_w_capture * cap +
                g_params.b_w_atari * one +
                g_params.b_w_pressure * two) +
               g_params.b_w_rescue * rescue +
               g_params.b_w_contact * contact -
               (self_atari ? g_params.b_pen_self_atari : 0);

        for (int q = 0; q < NUM_POINTS; q++) {
            int cap2, sc;

            if (tmp.board[q] == CELL_EMPTY &&
                move_captures(&tmp, q, opp_color, &cap2)) {
                sc = g_params.b_w_capture * cap2;
                if (sc > best_reply)
                    best_reply = sc;
            }
        }

        score = base - best_reply;
        if (score > best_score) {
            best_score = score;
            best = p;
            best_hash = hash32(s->rng_seed, (uint32_t)s->ply, (uint32_t)p);
        } else if (score == best_score) {
            uint32_t h = hash32(s->rng_seed, (uint32_t)s->ply, (uint32_t)p);
            if (h > best_hash) {
                best = p;
                best_hash = h;
            }
        }
    }

    return best;
}

static void test_agent_b_pruning(void)
{
    int seed, swap;

    for (seed = 1; seed <= 24; seed++) {
        for (swap = 0; swap < 2; swap++) {
            GameState s;
            uint32_t rng = (uint32_t)seed * 1000u + (uint32_t)(swap * 7919) + 1u;
            int bad = 0, steps = 0;

            state_init(&s, (uint32_t)seed, swap ? AGENT_B : AGENT_A);
            while (!s.game_over && steps < 200) {
                Action moves[NUM_POINTS + 1];
                int n = legal_moves(&s, moves);
                int is_b = (s.to_move == SIDE_BLACK &&
                            s.agent_of_side[SIDE_BLACK] == AGENT_B) ||
                           (s.to_move == SIDE_WHITE &&
                            s.agent_of_side[SIDE_WHITE] == AGENT_B);
                Action new, old;

                if (is_b) {
                    new = agent_b_decide(&s);
                    old = brute_b_decide(&s);
                    if (new != old) {
                        printf("B mismatch seed=%d swap=%d ply=%d new=%d old=%d\n",
                               seed, swap, s.ply, new, old);
                        bad++;
                    }
                }

                rng = rng * 1664525u + 1013904223u;
                resolve_turn(&s, moves[rng % (uint32_t)n]);
                steps++;
            }
            CHECK(!bad);
        }
    }
}

static void test_agents_legal(void)
{
    int seed, swap;

    for (seed = 1; seed <= 10; seed++) {
        for (swap = 0; swap < 2; swap++) {
            GameState s;
            int steps = 0;
            int ok = 1;

            state_init(&s, (uint32_t)seed, swap ? AGENT_B : AGENT_A);
            while (!s.game_over && steps < 200) {
                Action a = (s.to_move == SIDE_BLACK) ? agent_a_decide(&s)
                                                     : agent_b_decide(&s);
                if (!is_legal(&s, a)) {
                    printf("illegal agent move seed=%d swap=%d ply=%d move=%d\n",
                           seed, swap, s.ply, a);
                    ok = 0;
                    break;
                }
                resolve_turn(&s, a);
                steps++;
            }
            CHECK(ok && s.game_over && steps <= MAX_PLIES);
        }
    }
}

int main(void)
{
    test_default_and_scene();
    test_scene_errors();
    test_suicide();
    test_capture();
    test_capture_group_and_double();
    test_city_liberties();
    test_ko();
    test_score_ring();
    test_city_bonus();
    test_city_tie_and_bonus_zero();
    test_end_pass();
    test_end_cap();
    test_determinism();
    test_replay();
    test_agents_legal();
    test_agent_b_pruning();

    printf("\n%d checks, %d failure(s)\n", checks, failures);
    return failures ? 1 : 0;
}
