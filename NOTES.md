# NOTES — Tea-Horse Go

## Contract decisions / deviations

- `play_game` in `src/engine.c` has an extra final parameter,
  `int human_side`, so one shared loop can run AI vs AI, human-vs-A and
  human-vs-B. The core `state_init` / `resolve_turn` / `legal_moves` /
  `score_area` are exactly the brief's and are used by interactive mode,
  batch, replay and tests. The brief's 5-argument signature is the AI-vs-AI
  case (`human_side = -1`, `human = NULL`).
- `resolve_turn` defensively replaces an illegal action with PASS. The brief
  says the caller must pass a legal action; the guard only prevents crashes
  if a bug reaches it. Tests never rely on the fallback.
- `legal_moves` returns the count including `PASS_MOVE` (the brief's
  contract); the array has one extra slot. This was corrected during
  development: the old count omitted pass, which made agents never pass.
- Added internal headers `rules.h`, `engine.h`, `log.h`, `ui.h`, `batch.h`
  and `params_set()` in `params.c` for clean compilation. They do not change
  `game.h`'s public structs.
- `play_game` writes the brief's log header and `ply,side,move,cap_black,
  cap_white,note` lines. `--mode watch` enables a UI flag so the engine
  prints a board after every ply; batch/replay/tests leave it off.
- `replay_log_final()` is a silent non-interactive replay used by the test
  and by `replay_log()` for the final score. The CLI `--mode replay` uses
  the interactive stepper.
- Replay assumes the log started from the default scene. The brief's log
  header does not include a scene path, so a log from `--scene other.txt`
  will not replay correctly unless it is the default board. This is recorded
  rather than changing the header format.
- The log header names the agent for Black (`A`/`B`). In a human game the
  human side may be named by the engine's agent slot; the move lines are the
  authoritative record and replay still applies them move by move.
- `data/test_ko.txt` is a current ko position (Black has just captured,
  White to move). The tests build the ko pair directly in code so they can
  also test "legal again after two moves elsewhere"; the scene file is valid
  and usable with `--scene`.
- The test helper accepts `B`/`W` for readability in direct board arrays;
  scene files use the brief's `X`/`O`/`C`/`.` and `scene_load` rejects `W`/`B`.
- The Makefile excludes `src/smoke.c` (a temporary scratch driver) and links
  the test without `src/main.c` to avoid a duplicate `main`.

## Experimental findings

- Default parameters: Agent A wins 6/30 in the 15-seed two-colour batch,
  Agent B 24/30, no draws, average 107.6 plies (range 79–120); 16 games end by two passes and 14 by a capture. B's tactical/aggressive default is
  stronger with the current weights, and B is also favored at
  b_aggression=0 in the current sweep; the old A-favored-at-zero claim is
  stale. This changed after fixing an uninitialized simulation board in the
  agents (see Modifications); the earlier A-favored numbers were from that
  bug.
- `--mode sweep` varies `b_aggression` 0/1/2/4 and cities on/off; the default
  is 100 games per configuration (600 rows in `results/sweep.csv`). B wins
  79-84/100 for aggression 0-4, B 55 / A 45 with cities off and B 81 / A 19 with cities
  on. This is a tuning finding, not a rules bug.
- Current sweep (100 games each): b_aggression 0 21/79 109.9; 1 20/80 109.0;
  2 19/81 108.7; 4 16/84 109.5; cities off A 45 / B 55 110.1; cities on
  A 19 / B 81 108.7. Repeated sweeps are byte-identical. All six configurations match
  fresh batch `--set`/`--no-cities` runs on a clean build; `make verify`
  checks the 30-game repeats and a fresh b_aggression=2 batch. The old
  b_aggression=2 two-row caveat was caused by stale build/results plus the
  uninitialized agent simulation board and is gone after the fix/clean
  rebuild.
- `--set b_aggression=0 --set city_bonus=0 --no-cities` runs and writes a
  normal CSV; the `--set` parser accepts every field in `Params`.

## Verified

- Clean `make clean && make` builds with zero warnings.
- `make test`: 136 checks, 0 failures (covers the brief's eight minimum
  areas plus group/double captures, city ties/bonus zero, ko follow-up,
  replay final board, scene errors, agent legality).
- `make batch` (30 games) writes 30 data rows, passes the first-3-seed
  reproducibility check, and prints the summary (6 A / 24 B, avg 107.6).
- `--mode sweep` writes 600 data rows by default (6 configurations x 100
  games); `SWEEP_GAMES=30` or `--games 30` gives the quick 180-row run.
- Repeated `make sweep` and direct `--mode sweep` runs are byte-identical;
  `make batch` writes 30 rows and passes reproducibility; `batch --set`
  records the parameter/value (last one when several are used).
- `make verify` clean-builds, runs 136 checks, the scripted UI/CLI tests, the
  30-game batch, the 100-game sweep, repeated 30-game batch/sweep outputs,
  and compares a fresh `--set b_aggression=2` batch with the sweep's
  b_aggression=2 rows. `make sanitize` (ASan+UBSan) and `make strict`
  (-Werror) pass; both leave special objects in `build/`, so run
  `make clean && make` afterward.
- UI: piped play has no ESC and accepts E5/E 5/e,5/PASS/Q; `v`/`legal` prints
  the legal-move list; `s`/`score` prints the estimate and pass count;
  `u`/`undo` restores the last human snapshot and truncates the log;
  `m` toggles the atari overlay; `q` quits without a PASS (seed 99 log:
  1,B,E5; 2,W,I1; 0 PASS). A pty with `--style auto` emits ESC;
  `NO_COLOR=1`/`TERM=dumb`/`--style mono` do not; piped `--style color` has
  no ESC; unicode falls back to ASCII under `LC_ALL=C` and shows box glyphs
  under UTF-8; RU replay localizes. `make clean && make` is warning-free;
  `make test` is 136/0; `make ui-test` and `make cli-test` pass.
- `--mode watch` prints a board after each ply; `--mode replay` steps and
  reproduces the final score; `--mode play-a/play-b` accepts piped input and
  quits/ends correctly; invalid scene exits with code 2.
- The one-line gcc fallback builds and runs a 4-game batch.

## Modifications and verification

- Fixed an uninitialized simulation board in the agents: `agent_a.c` and
  `agent_b.c` now copy the full `GameState` before `place_and_capture`, and
  `agent_b.c` copies the intermediate state before its 2-ply reply. ASan/UBSan
  and optimization-level checks exposed the old behavior; the earlier
  A-favored results and b_aggression=2 mismatch were from stale builds/results
  plus this bug. All results were regenerated after a clean rebuild.
- Makefile now tracks header dependencies (`-MMD -MP`), adds `verify` (clean
  build/test/ui-test/cli-test/batch/sweep, repeated 30-game batch/sweep,
  fresh b_aggression=2 vs sweep), adds `tools/compare_csv` with optional
  `--param/--value` filters, makes `sweep` default to 100 games/config with
  `SWEEP_GAMES`/CLI `--games`/`--out`, and adds optional `sanitize`
  (ASan+UBSan) and `strict` (-Werror) targets plus `ui-test`, `cli-test`
  and `bench`.
- UI adds `v`/`legal` for a legal-move hint, `s`/`score` for the estimate
  and pass count, and `u`/`undo` with snapshots plus log truncation;
  i18n has 44 strings (EN/RU/ZH). Move parsing is centralized in
  `parse_move_action` (E5/e5/e 5/e,5/pass), and `strip_cities` is shared by
  the CLI and batch paths instead of duplicated.
- Verification after the changes: `make verify` passes (136/0, 30/30 batch and
  180/180 sweep repeats, 30/30 fresh b_aggression=2 rows); `make sanitize`
  passes; `make strict` passes; default batch 6 A / 24 B / 0 draws, average
  107.6; sweep 100-game aggregates as recorded above.

## Reports

- `FINAL_REPORT.md` — final report draft: daily log (placeholder dates/versions),
  rules, architecture, AI strategies, batch/sweep data analysis, testing,
  reproducibility/portability, UI, division of work, limitations, and the
  AI-assisted development statement. Team name, class/major, submission date,
  daily-log dates/version tags and self-review notes are placeholders; fill
  them in before submission.
- `DESIGN.md` — design brief: theme/story/setting/characters, actions,
  objectives/win-loss, five core rules, must vs optional/out-of-scope, data
  structures, main loop and strategy intent.
- `Internship_Log.md` — daily log draft for Dec 14–18 with tasks, evidence,
  daily inspection, issues/resolutions and remarks; replace times/version
  tags with actual entries before submission.
- `DEFENSE.md` — five-minute defense material: one-page rules diagram, demo
  script, live-match plan, one data conclusion, demo commands, likely questions,
  and the AI-use note.

## Known limitations

- No Monte Carlo Agent C (the brief's stretch goal); only A and B.
- The `m` overlay shows atari warnings and an on/off state; it is not a full
  territory/colour overlay board.
- There is no dead-stone removal/positional-superko rule beyond the simple
  ko; the game ends on two passes or ply 120.
- `b_aggression=2` in `--mode sweep` now matches a fresh
  `batch --set b_aggression=2` on a clean build; `make verify` checks this.
  The old two-row process-reuse caveat is removed.
- With multiple `--set` options, the batch CSV records the last one.
- Undo restores the snapshot before the last human move and truncates the
  log, so it also removes any AI reply after that move; it is not a general
  multi-step undo history.
- `make sanitize`/`make strict` leave sanitizer/strict objects in `build/`;
  run `make clean && make` for a normal build.
- The default sweep is 100 games per configuration; `--games`/`SWEEP_GAMES`
  must be a positive even number <= 300. Use 30 for a quick 180-row run.
- The old root Blackout scaffolding (root Makefile/README/REPORT/DESIGN.md,
  DESIGN(GoTerritory).md, src/, include/, build/, data/, tests/, results/,
  defense/, .vscode/) was removed as unrelated. This project is
  self-contained under project/.
