# Tea-Horse Go

A 9x9 Go variant in C11 with two different AI strategies, a human-vs-agent
mode, a reproducible batch runner, and a rule test suite. The project is
self-contained in this folder.

## Quick start

```sh
cd /home/blitznacht/Desktop/ProjectTeamwork/project
make                 # builds build/tea_go
make test            # builds and runs tests/rules_test.c (136 checks)
make batch           # 30 games -> results/results.csv, with reproducibility check
make sweep           # 6 configs x 100 games -> results/sweep.csv
make verify          # clean build/test/ui-test/cli-test/batch/sweep + determinism/b2 checks
```

You should see the build finish with no warnings, the test line
`136 checks, 0 failure(s)`, and a batch summary such as:

```
games=30 wins_A=6 wins_B=24 draws=0 avg_plies=107.6 ...
wrote results/results.csv (30 games, 15 seeds, cities=on)
```

The exact win counts can change only if you change source or parameters; the
default build is deterministic.

## Report package (draft)

`dist/report.docx` and `dist/Practical Training Report - DRAFT.docx` are
generated drafts of the practical training report: cover/task sheet, report
sections I–VIII, a half-page training summary, the five-day internship log, a
requirement trace and the AI-use statement.
Personal fields (`[Class / major]`, submission date) are placeholders;
the student KHASANOV SHOHJAKHON, ID 2024180007, adviser 韩成卓, team
BlizNacht and sole-member status are filled in. Fill the remaining
placeholders in before submission. The report
intentionally does not include the complete source listing. `dist/report.html`
is the editable source for regeneration with LibreOffice.

## Build

With make:

```sh
make
```

One-line gcc fallback (no make):

```sh
mkdir -p build && gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/engine.c src/scene.c src/rules.c src/agent_a.c src/agent_b.c src/agent_util.c src/batch.c src/ui.c src/i18n.c src/params.c src/log.c -o build/tea_go
```

The code is C11, standard library only, warning-free with the flags above.
It uses the xorshift32 PRNG from the brief, not `rand()`.

## Run the modes

```sh
# A vs B, printing a board after every ply; writes logs/game_<seed>.log
./build/tea_go --mode watch --seed 7

# Human vs Agent: `play-a` means the human is B and Agent A is the opponent;
# `play-b` means the human is A and Agent B is the opponent.
# `--color` selects the human's colour (black/white).
./build/tea_go --mode play-a --color black   # human B/black vs Agent A/white
./build/tea_go --mode play-b --color black   # human A/black vs Agent B/white
./build/tea_go --mode play-b --color white   # human A/white vs Agent B/black

# Human vs Human: both sides are people; `--color` is ignored.
./build/tea_go --mode play-both

# Batch: 30 games = 15 seeds, each played twice with A/B colors swapped
./build/tea_go --mode batch --games 30 --out results/results.csv

# Parameter sweep: b_aggression 0/1/2/4 and cities on/off -> results/sweep.csv
# default is 100 games per config (600 data rows); SWEEP_GAMES=30 for a quick run
./build/tea_go --mode sweep
./build/tea_go --mode sweep --games 30 --out results/sweep30.csv

# Replay a log, stepping with Enter
./build/tea_go --mode replay --log logs/game_1.log
```

## Terminal UI

`--style auto|color|mono|unicode` (default `auto`) and `--no-color` control
the terminal look. Color is enabled only on a TTY unless `--style color` is
forced on a TTY; piped output stays plain. `unicode` uses box/stone glyphs
only with a UTF-8 locale; `LC_ALL=C` falls back to ASCII. See `UI_NOTES.md`
for the exact commands and observed outputs (piped no ESC, pty color,
`NO_COLOR`/`TERM=dumb`/`mono` no ESC, ASCII fallback, localization, input
variants).

Common options:

```sh
--scene data/default_scene.txt   # 9x9 scene; . empty, C city, X black, O white
--lang en|ru|zh                  # UI language (also l in a game)
--seed N                         # watch/replay starting seed
--set name=value                 # override a parameter, e.g. --set b_aggression=4
--no-cities                      # remove the four neutral cities for a batch
|--out FILE                       # batch/sweep CSV path
|--log FILE                       # replay log path
|--style auto|color|mono|unicode  # terminal look (default auto)
|--no-color                       # disable color on a TTY
```

In a human game, input is `e5`, `E5`, `e 5`, `e,5` (column A-I, row 1-9
from the bottom), `pass`/`PASS`, `l` (cycle language), `m` (toggle
overlay/atari warnings), `v`/`legal` (print legal moves), `s`/`score`
(print the score estimate and pass count), `u`/`undo` (undo the last human
move and truncate the game log), `h` (help), `q` (quit). Illegal input is
rejected and the prompt repeats. `q` quits without logging a pass. Undo
restores the position before your last move and truncates the log at that
point; with no human move yet it prints `Nothing to undo yet.` `--color`
selects the human's colour; the other side is Agent A in `play-a` and
Agent B in `play-b`.

## Reproduce results.csv

```sh
make batch
# or:
./build/tea_go --mode batch --games 30 --out results/results.csv
```

The batch uses seeds 1..15 twice each. It writes the exact CSV columns:

```
game_id,seed,black_agent,winner_agent,winner_side,plies,end_reason,black_x10,white_x10,captures_black,captures_white,param,value
```

It reruns the games and compares the first 3 seeds; any difference prints
`REPRODUCIBILITY MISMATCH` and exits non-zero. The current default results are
6 A wins, 24 B wins, 0 draws, average 107.6 plies (range 79–120); 16 games end by two passes and 14 by a capture. `results/sweep.csv` contains the
`b_aggression` and cities on/off comparison from `--mode sweep`; the default sweep is 100
games per configuration (600 data rows). Use `make sweep SWEEP_GAMES=30` or
`--mode sweep --games 30` for a quick 180-row run.

`make sweep` is deterministic: repeated runs are byte-identical. All six
configurations now match fresh batch `--set`/`--no-cities` runs on a clean
build; `make verify` rebuilds clean, runs the 30-game batch/sweep repeats, and
compares a fresh `--set b_aggression=2` against the sweep's `b_aggression=2`
rows. The earlier b_aggression=2 mismatch came from stale build/results and an
uninitialized agent simulation board; both are fixed, and the old caveat is
removed. The batch `--set` records the parameter/value; with several `--set`
options the CSV records the last one.

## Tests

```sh
make test
```

The suite covers: occupied/city/out-of-range moves; suicide and captures
(single, group, double); ko recapture and later legality; hand-calculated
scores; city majority/tie/`city_bonus=0`; two-pass and ply-120 endings;
deterministic logs; replay reproducing the final board; scene errors; and
agent moves being legal. It exits non-zero on failure. The agent simulation
copies the full `GameState` before placing a stone; that copy was missing in
an early version and was exposed by ASan/optimization differences.

Scripted UI/CLI checks live alongside it:

```sh
make ui-test    # s score, v legal list/wrap, m overlay on/off, u undo + log truncation, move syntax variants
make cli-test   # help text, non-integer/odd/oversized --games, bad --set value, batch CSV shape
make bench      # 30-game batch + 100-game sweep
```

## Verification and tooling

```sh
make verify       # clean build, 136 checks, UI/CLI tests, 30-game batch,
                  # 100-game sweep, repeated 30-game batch/sweep,
                  # fresh b_aggression=2 vs sweep
make sweep SWEEP_GAMES=30   # quick 180-row sweep
./build/tea_go --mode sweep --games 100 --out results/sweep100.csv
make ui-test         # scripted undo/score/legal/overlay/input checks
make cli-test        # scripted CLI argument and CSV-shape checks
make bench           # 30-game batch + 100-game sweep
make sanitize     # ASan+UBSan build/tests/batch/sweep; then make clean && make
make strict       # -Werror build/tests; then make clean && make
```

`make verify` writes comparison CSVs under `build/` and uses
`tools/compare_csv` (with optional `--param NAME --value N` filtering) to
require byte-identical repeats and exact sweep-vs-fresh `b_aggression=2`
parity. `make sanitize` and `make strict` leave sanitizer/strict objects in
`build/`; run `make clean && make` afterward for a normal build.

## Directory map

```
project/
  FINAL_REPORT.md       final report draft (daily log, rules, architecture, AI strategies, data analysis, division of work, limitations, AI-use disclosure)
  DESIGN.md             design brief: theme/story/actions/objectives, five core rules, must vs optional/out-of-scope, data structures and interfaces
  Internship_Log.md     daily training log draft (Dec 14–18) with evidence and issues/resolutions
  DEFENSE.md            five-minute defense material (rules diagram, script, live-match plan, data table, Q&A)
  Makefile              build/test/ui-test/cli-test/batch/sweep/bench/verify/sanitize/strict/clean
  tools/compare_csv.c  deterministic CSV comparator (optional --param/--value)
  include/              game.h, params.h, i18n.h, rules.h, engine.h,
                        log.h, ui.h, batch.h, agent_util.h, board_util.h
  src/                  main.c engine.c scene.c rules.c agent_a.c agent_b.c
                        agent_util.c batch.c ui.c i18n.c params.c log.c
  tests/rules_test.c    rule/integration tests
  tests/ui_test.sh      scripted UI command/undo/log checks
  tests/cli_test.sh     scripted CLI argument/CSV checks
  data/                 default_scene.txt and test scenes
  build/                generated objects and binaries (make clean removes)
  results/              generated CSV files (results.csv 30 rows, sweep.csv 600 rows)
  logs/                 generated game logs
```

`results/` and `logs/` are created at run time if missing; paths are relative.

## Languages

The UI is English by default. In a game press `l` to cycle English -> Russian
-> Chinese -> English, or start with `--lang ru` / `--lang zh`. Final/quit/end
text localizes; logs, CSV files and error codes stay English.

## Exit codes

0 success, 1 usage/IO error, 2 scene file error (missing file, wrong line
count/width, unknown character).
