# Five-Minute Defense — Tea-Horse Go

Team: BlitzNacht | Demo build: current `project/` build | Date: 18.12.2026

This is the defense material: a one-page rules diagram, a five-minute script, a
live-match plan, one data conclusion, and likely questions. The demo must match
the submitted build. Rerun after any change and record it.

## One-page rules diagram

```
TEA-HORSE GO — 9x9, Black moves first

   A B C D E F G H I
 9 . . . . . . . . .
 8 . . . . . . . . .
 7 . . # . . . # . .    # = neutral city (0-based (2,2),(2,6),(6,2),(6,6))
 6 . . . . . . . . .
 5 . . . . . . . . .
 4 . . . . . . . . .
 3 . . # . . . # . .
 2 . . . . . . . . .
 1 . . . . . . . . .
 -------------------------

. empty   X black   O white   # city (wall; cannot play on)
Place on empty -> own group needs 1 liberty after captures (no suicide)
-> remove adjacent enemy groups with 0 liberties -> simple ko check
-> pass is legal; two passes or 120 plies ends

SCORE (x10):
  stones on board
+ empty territory surrounded only by your stones (cities/edges not crossed)
+ city garrison bonus: per city, more adjacent stones -> +3 (30 x10); tie nobody
+ White komi 55 (5.5)
Higher score wins; komi makes draws impossible.

AGENTS: A = area/line/connect/capture; B = capture/atari/pressure/rescue/
contact with aggression. Both pure, same engine/rules.
EXPERIMENT: 30-game batch (15 seeds x colors) and 6-config sweep (100 each).
Default: A 6 / B 24 / 0 draws, avg 107.6 plies. Sweep: B wins 79/100 at
b_aggression=0 and 80/100 at 1, 81/100 at 2, 84/100 at 4; cities off B 55 / A 45, cities on
B 81 / A 19. B is favored in every sampled config.
```

## Five-minute script

0:00-0:30 — Title/goal: "Tea-Horse Go is a 9x9 area-scoring game with two
independent AIs and a reproducible experiment. The goal is the higher final
score; Black moves first; cities are walls with a garrison bonus; White has
5.5 komi."

0:30-1:30 — Rules: place on empty; groups/liberties/captures; no suicide;
simple ko; pass; two passes or 120 plies; score = stones + territory + city
bonus + komi; scores x10; no draws. Point to the diagram.

1:30-3:00 — Live match: start `./build/tea_go --mode play-b --color black`
(human A/black vs Agent B/white; use `--mode play-a --color black` for the
reverse, human B/black vs Agent A/white). Make one legal move, show the
board/status, press `m` to show the overlay/atari, then pass or let the AI
move. If the projector/terminal is slow, switch to `--mode watch --seed 7`
and replay `logs/game_7.log` with Enter. The live match must use the submitted
build.

3:00-4:00 — Strategies: A is area/line/connect/capture; B is tactical/
aggressive with capture/atari/pressure/rescue/contact and `b_aggression`.
Both are pure and use the same `state_init`/`resolve_turn`. Mention the
parameters and that the sweep tests B aggression/cities.

4:00-5:00 — Data conclusion: default batch A 6/30, B 24/30, 0 draws, average
107.6 plies (range 79–120; 16 two-pass ends, 14 captures). Sweep (100 each):
b_aggression 0 21/79, 1 20/80, 2 19/81, 4 16/84; cities off 45/55, cities on
19/81. B is favored in every sampled config; cities off is the closest matchup.
Mention the deterministic batch/sweep, the 136-check suite, scripted UI/CLI
tests, and `make verify`; the old b_aggression=2 row caveat and A-favored
numbers came from stale builds/results plus an uninitialized agent simulation
board, now fixed and checked. Close: "The project is reproducible; the data
supports B being stronger across these settings, with cities off the closest
matchup."

## Demo commands

cd /home/blitznacht/Desktop/ProjectTeamwork/project
make clean && make
make test
./build/tea_go --mode play-b --color black   # human A/black vs Agent B/white
./build/tea_go --mode play-a --color black   # human B/black vs Agent A/white
./build/tea_go --mode play-both              # human vs human (--color ignored)
# or:
./build/tea_go --mode watch --seed 7
./build/tea_go --mode replay --log logs/game_7.log
# experiment:
make batch
make sweep                       # 600 rows (6 configs x 100 games)
make sweep SWEEP_GAMES=30        # quick 180-row run
make verify                      # clean build/test/ui-test/cli-test/batch/sweep + repeats/b2 check
make ui-test                      # scripted undo/score/legal/overlay/input checks
make cli-test                     # scripted CLI argument/CSV checks
make sanitize                     # ASan+UBSan; then make clean && make
make strict                       # -Werror; then make clean && make

If the live game is risky, use `watch --seed 7`/replay and say it is the same
engine/rules. Keep the demo build identical to the submission; do not change
code during the defense without rerunning and recording it.

## One data conclusion

Default batch: A 6, B 24, draws 0, average 107.6 plies (range 79–120);
16 games end by two passes and 14 by a capture. The sweep (100 games each)
shows B winning 79/100 at b_aggression=0, 80/100 at 1, 81/100 at 2 and
84/100 at 4; cities off is the closest config at 55 B / 45 A, and cities on
is 81 B / 19 A. B is favored in every sampled configuration, so the old
claim that A wins at b_aggression=0 is stale and should not be cited. The
sample supports "B's tactical/aggressive weights and 2-ply reply are strong
across these settings"; it does not show A's area/line strategy converting
at 100 games per config.

## Likely questions / short answers

- Why does B win at default? B's capture/atari/pressure/rescue/contact
  weights and 2-ply reply fit this position and current parameters; A's
  area/line/connect/capture weights do not convert enough when B is active.
  At b_aggression=0 B still wins 79/100 in the current 100-game sweep, and
  cities off is the closest config at B 55 / A 45. The sweep tests
  aggression/cities; the default is B-favored, and cities off is closer.
  Do not cite the old A-favored-at-zero result.
- Why no draws? White gets 5.5 komi and scores are x10; higher score wins.
- How is it reproducible? Fixed seeds 1..15 with colors swapped; xorshift32;
  same state_init/resolve_turn; batch checks the first seeds; repeated batch/
  sweep runs are byte-identical. `make verify` clean-builds and compares a
  fresh b_aggression=2 batch with the sweep rows. The old b2 two-row caveat
  came from stale builds/results plus an uninitialized agent simulation board;
  full copies/clean rebuild/verify removed it.
- What is the city bonus? Per city, more adjacent black/white stones gives that
  side +3 (30 x10); tie nobody; White also gets 5.5 komi.
- What are the limitations? No Monte Carlo Agent C, no dead-stone/positional
  superko beyond simple ko, replay assumes the default scene, undo covers only
  the last human move plus any AI reply since it restores that snapshot and
  truncates the log, and the default sweep is 100 games/config; `--games` must
  be positive, even and <= 300. `make sanitize`/`make strict` leave special
  build objects; run `make clean && make` afterward. The old A-favored numbers
  should not be cited; current results use the fixed code.
- What did you test? 136 checks: rules, captures, suicide, ko, scoring/cities,
  endings, replay, scenes, deterministic logs, agent legality; clean build;
  `make verify`; scripted UI/CLI tests (`make ui-test`, `make cli-test`);
  piped/pty UI checks; ASan/UBSan and -Werror builds.

## AI-use note

The final report contains the AI-assisted development statement. Be ready to
say which parts were AI-drafted, what prompts/requests were used, what defects
were found, and how the work was reviewed/changed. Keep the disclosure
honest and specific; do not claim review/contributions that did not happen.