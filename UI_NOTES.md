# UI observations — Tea-Horse Go

This file records what the terminal UI does and how to see it. It is the
"observe it" note for the UI work. Build/date: after `make clean && make`;
`make test` reports `136 checks, 0 failure(s)`.

## What the UI does

- Color is used only when stdout is a TTY, `NO_COLOR` is unset, and `TERM`
  is not `dumb`. Piped output is plain even with `--style color`; a pty gets
  color with `--style auto`.
- `--style auto|color|mono|unicode` and `--no-color` select the look.
  `unicode` uses box drawing/stone glyphs only when the locale is UTF-8;
  `LC_ALL=C` falls back to ASCII. `mono` never emits escape sequences.
- 24-bit color uses the Okabe-Ito palette: Black `#D55E00` (213,94,0),
  White `#56B4E9` (86,180,233), City `#F0E442` (240,228,66). 256-color and
  16-color fallbacks are used when 24-bit is unavailable. Stones are still
  drawn as `X`/`O`/`#`, so the board reads without color. The last move is
  marked, atari stones are listed, and the overlay toggles on `m`.
- Status is two lines: the first has turn, ply, captures and last move;
  the second has `Score est.: Black X / White Y (x10) | Passes: n/2 |
  Atari overlay: On|Off`. A legend follows the board:
  `X black | O white | # city | ! atari | * last`.
- Commands: `e5`, `E5`, `e 5`, `e,5`, `pass`/`PASS`, `l` (language),
  `m` (overlay), `v`/`legal` (legal-move hint, wrapped 8 per line),
  `s`/`score` (score estimate + passes), `u`/`undo` (undo last human move
  and truncate the log), `h` (help), `q` (quit). Invalid input is rejected
  and the prompt repeats. Undo with no human move prints
  `Nothing to undo yet.`; `q` quits without a pass.
- Final/quit/end text is localized to English/Russian/Chinese; logs, CSV and
  error codes stay English.

## Commands and what you should see

```sh
cd /home/blitznacht/Desktop/ProjectTeamwork/project
make clean && make        # 0 warnings
make test                 # 136 checks, 0 failure(s)
make ui-test              # scripted undo/score/legal/overlay/input checks
make cli-test             # scripted CLI argument/CSV checks

# Piped (non-TTY): plain, no ESC, input accepted, q quits without a PASS.
# Mode naming: `play-a` = human is B vs Agent A; `play-b` = human is A vs Agent B.
# `--color` chooses the human's colour (black/white).
printf 'e5\nq\n' | ./build/tea_go --mode play-a --color black --seed 99 \
  > /tmp/ui_play.out 2>&1
grep -c $'\033' /tmp/ui_play.out     # 0
tail -5 /tmp/ui_play.out             # board/status/prompt/Goodbye.

# The log for the quit test: the last moves are the human move and the AI
# reply; there is no extra PASS for q.
#   1,B,E5,0,0,
#   2,W,I1,0,0,
# grep -c PASS logs/game_99.log       # 0
rm -f logs/game_99.log

# Piped --style color: still no ESC (color is TTY-only).
printf 'e5\nq\n' | ./build/tea_go --mode play-a --color black --style color \
  | cat -v
# no ^[

# PTY: auto color emits ESC. Use `script` to allocate a pty and feed input.
script -qec "./build/tea_go --mode play-a --color black" /tmp/ui_pty.out \
  <<< $'e5\nq\n'
grep -c $'\033' /tmp/ui_pty.out      # >0
NO_COLOR=1 script -qec "./build/tea_go --mode play-a --color black" \
  /tmp/ui_nc.out <<< $'e5\nq\n'
grep -c $'\033' /tmp/ui_nc.out       # 0
TERM=dumb script -qec "./build/tea_go --mode play-a --color black" \
  /tmp/ui_dumb.out <<< $'e5\nq\n'
grep -c $'\033' /tmp/ui_dumb.out     # 0
# --style mono is also 0. (If your script/version does not forward stdin,
# use any pty; the rule is the same: color only when stdout is a TTY.)

# Unicode/ASCII:
LC_ALL=C ./build/tea_go --mode play-a --color black <<< $'e5\nq\n' \
  | grep -c '─'                      # 0 (ASCII fallback)
./build/tea_go --mode play-a --color black <<< $'e5\nq\n' \
  | grep -c '─'                      # >0 with a UTF-8 locale (or --style unicode)
# Piped --style unicode with LC_ALL=C is ASCII; with UTF-8 it has box bytes.
# It still has no ESC when piped.

# Input variants:
printf 'E 5\nq\n'  | ./build/tea_go --mode play-a --color black >/dev/null 2>&1
printf 'e,5\nq\n'  | ./build/tea_go --mode play-a --color black >/dev/null 2>&1
printf 'PASS\nq\n' | ./build/tea_go --mode play-a --color black >/dev/null 2>&1
printf 'z9\nq\n'   | ./build/tea_go --mode play-a --color black 2>&1 | grep -i 'bad input'
# z9 is rejected and the prompt repeats; the log must not contain a PASS for z9.

# Localization:
./build/tea_go --mode replay --log logs/game_1.log --lang ru | head -40
# Russian status/final text (e.g. Победитель / Счёт); default is English.
```

## Determinism and results

```sh
make batch    # 30 data rows: 6 A / 24 B / 0 draws, avg 107.6 plies
make sweep   # 600 data rows (601 lines), 6 configurations x 100 games
make sweep SWEEP_GAMES=30   # quick 180-row run
make sweep   # results/sweep.csv is byte-identical
./build/tea_go --mode sweep   # four direct runs are byte-identical
make verify  # clean build/test/ui-test/cli-test/batch/sweep, 30-game repeats, b2 fresh-vs-sweep
```

Default batch: 6 A / 24 B / 0 draws, average 107.6 plies (range 79–120).
Sweep aggregates (100 games each):

| config | wins A/B | avg plies |
|---|---:|---:|
| b_aggression=0 | 21/79 | 109.9 |
| b_aggression=1 | 20/80 | 109.0 |
| b_aggression=2 | 19/81 | 108.7 |
| b_aggression=4 | 16/84 | 109.5 |
| cities=0 | 45/55 | 110.1 |
| cities=1 | 19/81 | 108.7 |

`make verify` rebuilds clean, runs 136 checks, the scripted UI/CLI tests, the
default 30-game batch, a 100-game sweep, repeated 30-game batch/sweep
outputs, and a fresh `--set b_aggression=2` batch compared with the sweep's
b_aggression=2 rows. The earlier b_aggression=2 row mismatch is gone after
fixing the agent simulation copy and rebuilding clean; the verify target is
the regression check. `make sanitize` runs the suite/batch/sweep under
ASan+UBSan; `make strict` builds/tests with `-Werror`. Both leave special
objects in `build/`; run `make clean && make` afterward for a normal build.

## Cleanup

`results/` contains `results.csv` and `sweep.csv`; the old diagnostic
`sweep2.csv`/`sweep4only.csv` were removed. `logs/game_99.log` was removed
after the quit test.