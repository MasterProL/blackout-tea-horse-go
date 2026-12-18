#include "game.h"
#include "params.h"
#include "rules.h"
#include "ui.h"
#include "batch.h"
#include "engine.h"
#include "i18n.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static void ensure_dir(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return;
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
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

static int parse_int_arg(const char *text, int *out)
{
    char *end = NULL;
    long value;

    if (text == NULL || out == NULL)
        return 0;
    errno = 0;
    value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        value < INT_MIN || value > INT_MAX)
        return 0;
    *out = (int)value;
    return 1;
}

static void usage(void)
{
    printf("Tea-Horse Go\n");
    printf("  ./build/tea_go --mode watch  [--seed N] [--scene FILE] [--lang en|ru|zh]\n");
    printf("  ./build/tea_go --mode play-a [--color black|white] [--seed N] [--scene FILE] [--lang ...]\n");
    printf("  ./build/tea_go --mode play-b [--color black|white] [--seed N] [--scene FILE] [--lang ...]\n");
    printf("  ./build/tea_go --mode play-both [--seed N] [--scene FILE] [--lang ...]  # human vs human (--color ignored)\n");
    printf("  ./build/tea_go --mode batch  --games N --out results/results.csv [--no-cities] [--set k=v ...]\n");
    printf("  ./build/tea_go --mode sweep [--games N]\n");
    printf("  ./build/tea_go --mode replay --log logs/game_7.log\n");
    printf("  --style auto|color|mono|unicode  # terminal look (default auto)\n");
    printf("  --no-color                       # disable terminal color on a TTY\n");
    printf("\nInput in a game: e5 / E5 / e 5 / e,5 (column A-I, row 1-9 from the bottom), pass, l=language, m=atari overlay, v=legal moves, s=score, u=undo, h=help, q=quit.\n");
}

int main(int argc, char **argv)
{
    const char *mode = "watch";
    const char *scene = "data/default_scene.txt";
    const char *lang = "en";
    const char *out = NULL;
    const char *logpath = NULL;
    const char *color = "black";
    int seed = 1;
    int games = 30;
    int no_cities = 0;
    int no_color = 0;
    const char *style = "auto";
    const char *set_param = NULL;
    int set_value = 0;
    int i;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            mode = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--scene") == 0 && i + 1 < argc) {
            scene = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            lang = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            if (!parse_int_arg(argv[++i], &seed)) {
                fprintf(stderr, "--seed needs an integer\n");
                return 1;
            }
            continue;
        }
        if (strcmp(argv[i], "--games") == 0 && i + 1 < argc) {
            if (!parse_int_arg(argv[++i], &games)) {
                fprintf(stderr, "--games needs an integer\n");
                return 1;
            }
            continue;
        }
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            logpath = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--color") == 0 && i + 1 < argc) {
            color = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--no-cities") == 0) {
            no_cities = 1;
            continue;
        }
        if (strcmp(argv[i], "--no-color") == 0) {
            no_color = 1;
            continue;
        }
        if (strcmp(argv[i], "--style") == 0 && i + 1 < argc) {
            style = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--set") == 0) {
            char *kv;
            char *eq;
            int value;

            if (i + 1 >= argc) {
                fprintf(stderr, "--set needs name=value\n");
                return 1;
            }
            kv = argv[++i];
            eq = strchr(kv, '=');
            if (eq == NULL) {
                fprintf(stderr, "--set needs name=value\n");
                return 1;
            }
            *eq = '\0';
            if (!parse_int_arg(eq + 1, &value)) {
                fprintf(stderr, "--set value needs an integer: %s\n", eq + 1);
                return 1;
            }
            if (!params_set(kv, value)) {
                fprintf(stderr, "unknown parameter: %s\n", kv);
                return 1;
            }
            set_param = kv;
            set_value = value;
            continue;
        }
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage();
            return 0;
        }
        fprintf(stderr, "Unknown argument: %s\n", argv[i]);
        usage();
        return 1;
    }
    if (strcmp(lang, "ru") == 0)
        set_lang(LANG_RU);
    else if (strcmp(lang, "zh") == 0)
        set_lang(LANG_ZH);
    else
        set_lang(LANG_EN);

    if (strcmp(style, "auto") != 0 && strcmp(style, "color") != 0 &&
        strcmp(style, "mono") != 0 && strcmp(style, "unicode") != 0) {
        fprintf(stderr, "--style must be auto, color, mono or unicode\n");
        return 1;
    }
    ui_init(style, no_color);

    ensure_dir("logs");
    ensure_dir("results");

    if (strcmp(mode, "replay") == 0) {
        if (logpath == NULL) {
            fprintf(stderr, "--mode replay needs --log FILE\n");
            return 1;
        }
        return replay_log(logpath, 1);
    }

    if (strcmp(mode, "batch") == 0) {
        if (out == NULL)
            out = "results/results.csv";
        if (games <= 0 || games % 2 != 0 || games > 10000) {
            fprintf(stderr, "--games must be a positive even number <= 10000\n");
            return 1;
        }
        return batch_run(games, out, no_cities, set_param, set_value);
    }

    if (strcmp(mode, "sweep") == 0) {
        if (games <= 0 || games % 2 != 0 || games > 300) {
            fprintf(stderr, "--games must be a positive even number <= 300\n");
            return 1;
        }
        return sweep_run(out, games);
    }

    if (strcmp(mode, "watch") != 0 &&
        strcmp(mode, "play-a") != 0 &&
        strcmp(mode, "play-b") != 0 &&
        strcmp(mode, "play-both") != 0) {
        fprintf(stderr, "Unknown mode: %s\n", mode);
        usage();
        return 1;
    }
    if (strcmp(color, "white") != 0 && strcmp(color, "black") != 0) {
        fprintf(stderr, "--color must be black or white\n");
        return 1;
    }

    {
        GameState s;
        int human_side = -1;
        Action (*human)(GameState *, FILE *) = NULL;
        int random_opening;
        FILE *log;
        int result;
        char logbuf[1024];

        if (strcmp(mode, "watch") == 0)
            ui_set_watch(1);

        state_init(&s, (uint32_t)seed, AGENT_A);
        if (strcmp(scene, "data/default_scene.txt") == 0) {
            scene_default(&s);
        } else if (scene_load(&s, scene) != 0) {
            fprintf(stderr, "%s\n", tr(S_SCENE_ERROR));
            return 2;
        }
        if (no_cities)
            strip_cities(&s);

        if (strcmp(mode, "play-both") == 0) {
            human_side = -1;
            human = human_move;
        } else if (strcmp(mode, "play-a") == 0 || strcmp(mode, "play-b") == 0) {
            human_side = (strcmp(color, "white") == 0) ? SIDE_WHITE : SIDE_BLACK;
            human = human_move;
            {
                int other = 1 - human_side;
                s.agent_of_side[other] = (strcmp(mode, "play-a") == 0) ? AGENT_A : AGENT_B;
                s.agent_of_side[human_side] =
                    (s.agent_of_side[other] == AGENT_A) ? AGENT_B : AGENT_A;
            }
        }

        if (logpath == NULL)
            snprintf(logbuf, sizeof logbuf, "logs/game_%d.log", seed);
        else
            snprintf(logbuf, sizeof logbuf, "%s", logpath);
        ensure_parent(logbuf);
        log = fopen(logbuf, "w");
        if (log == NULL) {
            perror(logbuf);
            return 1;
        }

        random_opening = (strcmp(mode, "play-a") == 0 ||
                             strcmp(mode, "play-b") == 0 ||
                             strcmp(mode, "play-both") == 0)
                             ? 0 : g_params.random_opening_plies;

        result = play_game(&s, log, random_opening, human, human_side);
        fclose(log);

        if (result == -1) {
            printf("%s\n", tr(S_GOODBYE));
            return 0;
        }
        if (!s.game_over) {
            printf("%s\n", tr(S_INCOMPLETE));
            return 1;
        }

        ui_draw(&s);
        {
            int b, w;
            const char *winner;
            const char *end_text;

            score_area(&s, &b, &w);
            winner = s.winner_side == SIDE_BLACK ? tr(S_BLACK) :
                     s.winner_side == SIDE_WHITE ? tr(S_WHITE) : tr(S_DRAW);
            end_text = s.end_reason == END_PASS ? tr(S_END_PASS) : tr(S_END_CAP);
            printf("%s: %s\n", tr(S_WINNER), winner);
            printf("%s: %s %d, %s %d (x10)\n",
                   tr(S_SCORE), tr(S_BLACK), b, tr(S_WHITE), w);
            printf("%s: %s, %s %d, %s %d/%d\n",
                   tr(S_END), end_text, tr(S_PLIES), s.ply,
                   tr(S_CAPTURES_LABEL), s.captures[SIDE_BLACK],
                   s.captures[SIDE_WHITE]);
        }
        return 0;
    }
}
