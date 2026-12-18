# Tea-Horse Go — Final Report

Course: Programming Competence Specialized Training (LB202511007)
Student: KHASANOV SHOHJAKHON
Student ID: 2024180007
Faculty adviser: 韩成卓
Team: BlizNacht (sole member: KHASANOV SHOHJAKHON)
Date: 18.12.2026
Status: draft for solo review. Class/major, submission date,
daily-log version tags and member-specific review notes are placeholders;
fill them in before submission.
Do not invent daily entries or division-of-work claims.

## 1. Summary

Tea-Horse Go is a 9x9 terminal Go variant in C11. It has two independent AI
strategies (Agent A and Agent B), a human-vs-agent mode, a reproducible batch
experiment runner, a parameter sweep, deterministic logs/replay, a rule test
suite, and a localized terminal UI. The project is self-contained under
`project/`.

The assignment goal is a two-player adversarial game with a strategy-comparison
experiment: implement the rules and two different strategies, run at least 30
games, record CSV results, test the rules, and defend the design and data.

Current default result: Agent A wins 6/30, Agent B wins 24/30, 0 draws,
average 107.6 plies (range 79–120); 16 games end by two passes and 14 by a capture. The sweep varies Agent B aggression and cities on/off at 100 games
per configuration. B wins 79/100 at b_aggression=0, 80/100 at 1, 81/100 at
2 and 84/100 at 4; cities off is B 55 / A 45 and cities on is B 81 / A 19.
B is favored in every sampled configuration, so the old claim that A wins at
b_aggression=0 is stale and should not be cited. These numbers replaced the
earlier A-favored results, which came from an uninitialized agent simulation
board and stale builds.

## 2. Daily log (draft — replace with actual team entries)

The course requires a daily log pointing to that day's runnable version. Replace
the dates/version tags and add your team's actual work; do not fabricate entries.

| Day | Work | Runnable version / evidence |
| --- | --- | --- |
| Day 1 | Read brief/design; set up project skeleton, scene, board/UI basics; clean build. | `make`; early build/test |
| Day 2 | Implement rules: state init, legal moves, captures, suicide, ko, scoring, end conditions; engine loop; tests. | `make test`; rule tests |
| Day 3 | Implement Agent A/B; params; batch and sweep; reproducibility checks; 30-game results. | `make batch`; `results/results.csv`; `make sweep` |
| Day 4 | Improve UI/color/localization/input; fix sweep/batch CSV and determinism issues; update notes. | `make test`; piped/pty UI checks; `results/sweep.csv` |
| Day 5 | Fix agent simulation copies, add verify/sanitize/strict, regenerate 100-game results; final build/test; prepare report/defense. | clean build; 136/0; `make verify`; sanitize/strict; this report/defense |

If your team's actual days/versions differ, correct this table. The final report
must point to the runnable versions and must not contradict the raw logs/results.

## 3. Rules

- Board 9x9; index `row*9 + col`; row 0 is the top. Black moves first, then
  players alternate. Actions are points 0..80 or PASS=81.
- Cells: empty, black, white, city. Cities are neutral permanent walls at
  (2,2), (2,6), (6,2), (6,6) in 0-based coordinates. They cannot be played on
  and are not liberties; the printed board shows them as #.
- A move is legal only if the point is empty and the resulting own group has at
  least one liberty after captures (no suicide). Simple ko: the resulting board
  must differ from the board before the opponent's last ply. Captures remove
  adjacent enemy groups with zero liberties.
- Passing is always legal. Two consecutive passes end the game; at 120 plies the
  game ends (cap). The final score is computed either way.
- Area scoring: stones on the board + empty regions bordered only by one side's
  stones (cities/edges are not crossed) + garrison bonus. For each city, count
  orthogonally adjacent black vs white stones; the color with more gets
  +CITY_BONUS (default 3, x10 = 30); a tie gives nobody. White gets komi 55
  (5.5). Scores are integers x10; higher wins; komi makes draws impossible.
- Illegal agent actions are replaced by PASS and logged as `ILLEGAL->PASS`.

## 4. Implementation and architecture

- `src/rules.c`: `state_init`, `legal_moves`, `is_legal`, `resolve_turn`,
  `group_info`, `score_area`, xorshift32/hash helpers.
- `src/engine.c`: shared game loop for AI vs AI, human vs A, human vs B, watch
  and replay; logs moves and writes the final score.
- `src/agent_a.c`, `src/agent_b.c`, `src/agent_util.c`: pure strategy functions
  that read `const GameState *`, copy the state to simulate a move, and never
  print or mutate the input.
- `src/scene.c`: 9-line scene parser (`.` empty, `C` city, `X` black, `O` white),
  default scene, error codes.
- `src/batch.c`: batch games, reproducibility check, sweep configs, CSV rows.
- `src/ui.c`, `src/i18n.c`: terminal board/status/input, color/style/TTY/UTF-8
  handling, EN/RU/ZH strings.
- `src/main.c`, `src/params.c`, `src/log.c`: CLI, parameter defaults/overrides,
  log writing.
- `tests/rules_test.c`: 136 checks for occupied/city/out-of-range moves, captures,
  suicide, ko, scoring/city ties/bonus zero, two-pass/120-ply endings, replay,
  scene errors, deterministic logs, and legal agent moves.
- `data/default_scene.txt` and test scenes; `results/results.csv`,
  `results/sweep.csv`; `logs/game_*.log`.

The core `state_init`/`resolve_turn`/`legal_moves`/`score_area` are used by
interactive mode, batch, replay and tests. The engine has an extra `human_side`
parameter so one loop can run all modes; the brief's AI-vs-AI case uses
`human_side = -1` and `human = NULL`.

## 5. AI strategies

- Agent A: area/line/connection/capture/self-atari scoring with weights
  `a_w_area=10`, `a_w_line=3`, `a_w_connect=2`, `a_w_capture=15`,
  `a_pen_self_atari=100`. It prefers territory/shape/connection and captures.
- Agent B: capture/atari/pressure/rescue/contact scoring with weights
  `b_w_capture=30`, `b_w_atari=20`, `b_w_pressure=8`, `b_w_rescue=25`,
  `b_w_contact=4`, `b_pen_self_atari=100`, plus `b_aggression` (default 2;
  sweep 0/1/2/4). B is more tactical/aggressive; the sweep tests how much
  aggression changes results.
- Both agents are pure and use the same rules/engine. With the current
  weights, B is stronger across the sampled aggression/cities settings: it
  wins 79/100 at b_aggression=0, 80/100 at 1, 81/100 at 2, 84/100 at 4, B 55 / A 45 with cities off, and B 81 / A 19 with cities on. The old A-favored-at-zero
  claim is stale and should not be cited. The sweep shows these differences
  at 100 games per configuration.

## 6. Experiments and data analysis

- Batch: 30 games = seeds 1..15, each played twice with colors swapped. The
  default result is 6 A wins, 24 B wins, 0 draws, average 107.6 plies
  (range 79–120); 16 games end by two passes and 14 by a capture.
  `results/results.csv` has the per-game rows and the batch reruns the first
  seeds for reproducibility.
- Sweep: 6 configurations x 100 games = 600 data rows in
  `results/sweep.csv`: `b_aggression` 0/1/2/4 and cities off/on. Use
  `SWEEP_GAMES=30` or `--games 30` for a quick 180-row run.

| config | wins A/B | avg plies | avg captures B/W |
| --- | --- | --- | --- |
| b_aggression=0 | 21/79 | 109.9 | 21.2/16.7 |
| b_aggression=1 | 20/80 | 109.0 | 18.5/23.3 |
| b_aggression=2 | 19/81 | 108.7 | 18.8/22.6 |
| b_aggression=4 | 16/84 | 109.5 | 19.8/23.2 |
| cities=0 | 45/55 | 110.1 | 18.8/20.9 |
| cities=1 | 19/81 | 108.7 | 18.8/22.6 |

Data conclusion: B is favored in every sampled configuration (79–84 wins per
100 at aggression 0–4; B 55 / A 45 with cities off; B 81 / A 19 with cities
on). b_aggression=0 is not an A-favored case in the current data; cities off is
the closest matchup. The 100-game sample shows no draws.

### 6.1 Modifications and verification

- Fixed an uninitialized simulation board in the agents: `agent_a.c` and
  `agent_b.c` now copy the full `GameState` before `place_and_capture`, and
  `agent_b.c` copies the intermediate state before its 2-ply reply. ASan/UBSan
  and optimization-level checks exposed the old behavior. The earlier
  A-favored results and the `b_aggression=2` row mismatch were from stale
  builds/results plus this bug; all results were regenerated after a clean
  rebuild. This is the "looked right but was wrong" case: normal tests passed,
  but the simulation board was not fully initialized.
- Makefile now tracks header dependencies (`-MMD -MP`), adds `verify` (clean
  build/test/batch/sweep, repeated 30-game batch/sweep, fresh
  `b_aggression=2` vs sweep), adds `tools/compare_csv` with optional
  `--param/--value` filters, makes `sweep` default to 100 games/config with
  `SWEEP_GAMES`/CLI `--games`/`--out`, and adds optional `sanitize`
  (ASan+UBSan) and `strict` (-Werror) targets.
- UI adds `v`/`legal` for a legal-move hint, `s`/`score` for the estimate
  and pass count, and `u`/`undo` with snapshots plus log truncation;
  i18n has 44 strings (EN/RU/ZH).
- Verification after the changes: `make verify` passes (136/0, scripted
  UI/CLI tests, 30/30 batch and 180/180 sweep repeats, 30/30 fresh
  b_aggression=2 rows); `make sanitize` and `make strict` pass. Default batch
  6 A / 24 B / 0 draws, average 107.6; sweep 100-game aggregates as recorded
  above.

Data integrity: the old `b_aggression=2` two-row process-reuse caveat and the
old A-favored results are gone. On a clean build all six sweep configurations
match fresh batch `--set`/`--no-cities` runs; `make verify` rebuilds clean and
checks the 30-game repeats plus a fresh b_aggression=2 batch. The batch
`--set` records the parameter/value; with several `--set` options the CSV
records the last one.

## 7. Testing, reproducibility and portability

- Clean `make clean && make` builds with zero warnings.
- `make test`: 136 checks, 0 failures. The suite covers the brief's minimum areas
  plus group/double captures, city ties/bonus zero, ko follow-up, replay final
  board, scene errors, and agent legality.
- `make batch` writes 30 data rows and passes the first-3-seed reproducibility
  check. Repeated default batches are byte-identical.
- Repeated `make sweep` and direct `--mode sweep` runs are byte-identical; the
  default sweep writes 600 data rows (6 configurations x 100 games), and
  `SWEEP_GAMES=30`/`--games 30` gives the quick 180-row run.
- `make verify` clean-builds, runs the 136 checks, the 30-game batch, the 100-game
  sweep, repeated 30-game batch/sweep outputs, and a fresh
  `b_aggression=2` batch compared with the sweep rows. `make sanitize`
  (ASan+UBSan) and `make strict` (-Werror) pass; both leave special objects in
  `build/`, so run `make clean && make` afterward.
- The program uses C11, standard library only, the brief's xorshift32 (not
  `rand()`/`srand()`), fixed arrays, no floating point in rules/scoring, and
  relative paths. It targets Windows/MinGW, Linux and macOS with POSIX calls
  guarded where needed.
- Logs/CSV/error codes stay English; UI text is localized EN/RU/ZH. Piped output
  stays plain; color/UTF-8 are TTY/locale aware. `UI_NOTES.md` records the
  observed piped/pty, NO_COLOR/TERM=dumb/mono/unicode, input and localization
  checks.

## 8. UI/UX

The play screen shows the board, a two-line status (turn/ply/captures/last
move, then score estimate, pass count and overlay state), and a legend for
X/O/#/!/ *. Inputs accept `e5`, `E5`, `e 5`, `e,5`, `pass`/`PASS`, `l`
(language), `m` (overlay/atari), `v`/`legal` (legal-move hint, wrapped),
`s`/`score` (score estimate + passes), `u`/`undo` (undo last human move and
truncate the log), `h` (help), and `q` (quit without a pass). Illegal
moves are rejected and the prompt repeats; undo with no human move prints
`Nothing to undo yet.` `--style auto|color|mono|unicode`, `--no-color`,
`--lang en|ru|zh`, and `--seed` are available. Color uses an Okabe-Ito
palette in 24-bit mode with 256/16 fallbacks; stones remain X/O/# so the
board reads without color. i18n has 44 strings in EN/RU/ZH. The UI is an
extra; correct rules and data come first. Scripted checks are
`make ui-test` and `make cli-test`.

## 9. Division of work (replace names/roles with the real team)

The design used four roles; smaller teams may merge roles. Fill in actual names
and contributions; do not claim work not done.

| Member | Role | Owns |
| --- | --- | --- |
| [Name 1] | Scene/UI | board/display, scene files, i18n, input/UI |
| [Name 2] | Rules/engine | legality, capture, ko, scoring, engine loop, tests |
| [Name 3] | Strategy A | `agent_a.c`, A notes/match records |
| [Name 4] | Strategy B | `agent_b.c`, B notes/match records |

Add peer-review notes: who reviewed what, what changed, and how. The design
requires the division to be real and peer review to feed the documentation/
teamwork item.

## 10. Limitations / known issues

- No Monte Carlo Agent C (the brief's stretch goal); only A and B.
- The `m` overlay shows atari warnings/on-off state, not a full territory/color
  overlay board.
- No dead-stone removal or positional superko beyond simple ko; the game ends on
  two passes or 120 plies.
- Replay assumes the log started from the default scene; the log header does not
  include a scene path, so a non-default scene log will not replay correctly.
- The old `b_aggression=2` two-row process-reuse caveat and the old
  A-favored results came from stale builds/results and an uninitialized agent
  simulation board; the fix/clean rebuild and `make verify` remove them.
  Earlier A-favored numbers should not be cited.
- With multiple `--set` options, the batch CSV records the last one.
- Undo covers the last human move and any AI reply since it restores the
  snapshot before that move and truncates the log; it is not a general
  multi-step undo history.
- The default sweep is 100 games per configuration; `--games`/`SWEEP_GAMES`
  must be a positive even number <= 300. `make sanitize`/`make strict` leave
  special objects in `build/`; run `make clean && make` for a normal build.
- The old root Blackout scaffolding was removed as unrelated; this project is
  self-contained under `project/`.

## 11. AI-assisted development statement

AI agents were used and are disclosed. This draft was prepared with an AI
coding assistant working from the brief/design and the user's requests. The
assistant drafted/modified much of the C implementation, tests, data, UI/i18n,
documentation and fixes; the user/team supplied the specification and direction,
ran builds/tests/experiments, cleaned unrelated old files, and made final
decisions. Add member-specific review/change notes before submission.

AI-drafted or AI-assisted areas (as recorded in this project):
- C sources, headers, tests, data scenes, batch/sweep/UI/i18n/docs and fixes.
- The initial project build, rules/params/batch corrections, UI implementation,
  and cleanup of unrelated old root files.

Prompts/requests used (summarized; add exact prompts if required):
- Implement Tea-Horse Go per AGENT_BRIEF/DESIGN; two strategies, batch/sweep,
  tests, human mode, replay.
- Add terminal UI/color/localization/input and verify piped/pty behavior.
- Fix sweep/batch determinism and CSV metadata; make repeated runs stable.
- Remove unrelated old root scaffolding; update notes/README.
- Create/finalize notes and this final report/defense material.

Defects found in drafts and fixed (examples):
- `state_init` did not initialize `prev_board` for ko; fixed.
- `legal_moves` count omitted PASS in an early version; corrected.
- The agents' simulation copies in `agent_a.c`/`agent_b.c` were incomplete:
  `GameState tmp`/`reply` were not fully initialized before `place_and_capture`
  and the 2-ply reply, exposing uninitialized board cells under ASan/optimization
  differences. Fixed with full copies; this invalidated the old A-favored results
  and the `b_aggression=2` sweep/batch mismatch, now checked by `make verify`.
- Sweep/batch parameter application and CSV metadata caused drift/missing
  labels; fixed with the batch path/apply/labels and `--set` metadata.
- UI/i18n build/parser issues; fixed and verified with piped/pty tests.
- Old root files/folders were unrelated and removed; project build/test still
  pass.

Review/changes: the assistant applied fixes; the user/team ran `make clean && make`,
`make test` (136/0), `make verify`, `make sanitize`/`make strict`, batch/sweep,
piped/pty UI checks, and cleanup. Add each member's actual review/change notes
here. The final report must not claim review or contributions that did not
happen.

## 12. Defense/demo

See `DEFENSE.md` for the one-page rules diagram, five-minute script, live-match
plan, data table and likely questions. The demo should match the submitted
build; rerun after any change and record it. The key data conclusion is
A 6/30, B 24/30 in the default batch (average 107.6 plies), with the sweep
showing B winning 79–84 of 100 at aggression 0–4, B 55 / A 45 with cities
off and B 81 / A 19 with cities on. B is favored in every sampled config;
the old A-favored-at-zero result is stale.

## 13. Practical Training Summary

The one-week training took me from reading a short brief to producing a
buildable, testable and reproducible terminal game. The most useful lesson
was to separate the scenario, the rules and the strategy early: the board
and scene belong to the scenario, legality/capture/scoring belong to the
rules, and Agent A/B should only receive a constant snapshot and return one
action. Keeping those boundaries made it possible to test the rules without
involving either AI and to compare the AIs without changing the rules.

The biggest practical problem was an uninitialized simulation board inside
the agents. Normal play and several tests looked correct, but under
sanitizers/optimization the copied state exposed stale board cells; the old
A-favored results and one sweep row were invalid. I fixed the copies, did a
clean rebuild, regenerated the batch/sweep data and added `make verify`
checks that compare repeated runs and a fresh `b_aggression=2` run with the
sweep. That changed the reported result: B now wins 24/30 in the default
batch and 79–84/100 across the sampled aggression settings, with cities off
the closest matchup at B 55 / A 45. The data supports B being stronger in these
settings, not a universal claim about A's strategy.

Testing taught me to test boundaries and repeated triggers, not only the
happy path. Out-of-range/occupied/city moves, suicide and group liberties,
ko recapture, two-pass and 120-ply endings, replay and scene errors each
caught something different. I also learned that reproducibility is a
property of the whole path: same seeds, same state initialization, same
resolution and same CSV metadata are required; a single-session run and a
batch run must share the same core functions.

For the next iteration I would add dead-stone removal/positional superko if
the rules required it, improve the overlay to show territory rather than
only atari warnings, and run a larger sweep with confidence intervals. I
would also keep a short daily runnable build and log so the instructor's
random checks see evidence every day. The teamwork lesson was to agree on
interfaces and daily deliverables early, review the actual diff, and let the
data support conclusions instead of intuition. The result is a project that
builds cleanly, passes 136 checks, reproduces its 30-game batch and 600-row
sweep, and can be demonstrated with one live game plus replay.

## 14. Submission checklist / requirement trace

| Requirement | Evidence in this project |
|---|---|
| Theme/story/settings/characters/actions/objectives/win-loss | `DESIGN.md` sections 1–3 |
| Five core rules; must vs optional; out-of-scope | `DESIGN.md` section 3 |
| Arrays/structures, terminal display, main loop, two placeholder strategies | `GameState` in `include/game.h`, `src/rules.c`, `src/ui.c`, `src/agent_a.c`, `src/agent_b.c` |
| Legal moves, illegal fallback, state progression/boundary checks | `src/rules.c`, `tests/rules_test.c` (boundary, suicide, captures, ko) |
| Max rounds, termination, win/loss with enumerations/constants | `MAX_PLIES`, `END_PASS`, `END_CAP`, `winner_side` in `include/game.h`; `test_end_pass`, `test_end_cap` |
| Four minimal test families | boundary/blocking/repeated-trigger/normal-termination tests in `tests/rules_test.c` |
| Two independent, read-only strategies; rationale visible | `agent_a_decide`/`agent_b_decide` take `const GameState *`; comments in `src/agent_a.c`/`src/agent_b.c` |
| External parameters | `src/params.c`, `--set`, `results/sweep.csv` |
| Batch entry, `results.csv` >=30, swapped order, fixed seed | `make batch`; 30 rows; seeds 1–15 twice; `results/results.csv` |
| Single-parameter comparison and one real defect fixed | `make sweep`; uninitialized simulation board fixed and documented |
| Clean rebuild + normal/boundary/error tests | `make clean && make`, `make test`, `make ui-test`, `make cli-test`, `make sanitize`, `make strict` |
| README/design/data/responsibilities | `README.md`, `DESIGN.md`, `results/`, `FINAL_REPORT.md` section 9 |
| Record/reproduce one game | `--mode watch`, logs, `--mode replay`; default-scene limitation documented |
| Report without full source | `FINAL_REPORT.md` explains key structures/functions, no full source listing |
| Defense/demo | `DEFENSE.md` five-minute script, live plan, data conclusion, Q&A |

Personal submission details (student name/ID, adviser, solo-member
confirmation, daily version tags and the signed evaluation sheet) must be
filled in by the student before printing/packaging. The report must not
include the complete source listing.

## Appendix: quick verification commands

cd /home/blitznacht/Desktop/ProjectTeamwork/project
make clean && make
make test
make batch
make sweep                       # 600 rows (6 configs x 100 games)
make sweep SWEEP_GAMES=30        # quick 180-row run
make verify                      # clean build/test/ui-test/cli-test/batch/sweep + repeats/b2 check
make ui-test                     # scripted undo/score/legal/overlay/input checks
make cli-test                    # scripted CLI argument/CSV checks
make sanitize                    # ASan+UBSan; then make clean && make
make strict                      # -Werror; then make clean && make
./build/tea_go --mode play-b --color black   # human A/black vs Agent B/white
./build/tea_go --mode play-a --color black   # human B/black vs Agent A/white
./build/tea_go --mode watch --seed 7
./build/tea_go --mode replay --log logs/game_7.log