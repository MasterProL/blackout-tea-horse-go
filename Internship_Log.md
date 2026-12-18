# Internship (Practical Training) Log — Tea-Horse Go

Course: Programming Competence Specialized Training (LB202511007)
Student: KHASANOV SHOHJAKHON
Student ID: 2024180007
Faculty adviser: 韩成卓
Team: BlizNacht (sole member: KHASANOV SHOHJAKHON)
Location: C3XX, Electronic Information Building
Period: December 14–18, 2026

> Draft log: replace times/version tags with the team's actual daily entries
> and confirm each row before submission. Do not claim work that was not done.
> The "Evidence" column points to the commands/files that support the entry.

## December 14, 2026 — Topic selection and environment

**Main contents:** Chose the Tea-Horse Go theme (9x9 market/tea-house game).
Wrote DESIGN.md with the story, setting, characters, actions, objectives,
win/loss conditions, five core rules, must-implement/optional scope and
out-of-scope items. Set up the C11 project skeleton, scene/board data
structures and a basic terminal display; integrated placeholder Strategy A/B
functions; verified a clean build.

**Daily inspection:** Project compiles cleanly; both sides can be displayed;
the main loop calls the strategy entry points.

**Existing issues / resolution:** The initial rule text and code did not yet
agree on coordinates/city handling. Resolution: documented the 9x9, row
9→1, city coordinates and "cities are not liberties" rule in DESIGN.md and
added scene/boundary checks.

**Evidence:** `DESIGN.md`; `make`; `src/scene.c`, `include/game.h`,
`src/ui.c`.

**Remarks:** ____________________

## December 15, 2026 — Closed-loop rules and minimum tests

**Main contents:** Implemented legal-move checks, illegal-action fallback,
state progression, captures, suicide, simple ko, scoring, city bonus/komi,
two-pass and 120-ply termination, and win/loss. Added boundary, blocking,
repeated-trigger and normal-termination tests; fixed the PASS count in
`legal_moves` and the ko `prev_board` initialization.

**Daily inspection:** A full batch can run without manual input; identical
input produces identical logs; the game reaches a terminal state.

**Existing issues / resolution:** An early version omitted PASS from the
legal-move count, so agents did not pass reliably, and a fresh state could
lack the previous board for ko. Resolution: corrected `legal_moves` and
initialized `prev_board`/`has_prev`; added ko and termination tests.

**Evidence:** `src/rules.c`, `include/game.h`, `tests/rules_test.c`,
`make test`.

**Remarks:** ____________________

## December 16, 2026 — Two strategies and mid-term review

**Main contents:** Implemented Agent A (area/line/connection/capture) and
Agent B (capture/atari/pressure/rescue/contact with aggression and a 2-ply
reply check). Externalized weights and `b_aggression` in `params.c`; added
the batch entry and a 30-game CSV; ran the first parameter sweep. Attended/
prepared the mid-term review and applied the rectification checklist.

**Daily inspection:** The two strategy systems use different decision
criteria and are replaceable; each completed valid matches; the shared
`GameState` is read-only.

**Existing issues / resolution:** The strategies initially converged and
could read mutable state. Resolution: kept both signatures
`const GameState *`, simulated on local copies, and reset/separated the
objective functions; added agent-legality tests.

**Evidence:** `src/agent_a.c`, `src/agent_b.c`, `src/params.c`,
`src/batch.c`, `results/results.csv`, `make batch`, `make sweep`.

**Remarks:** ____________________

## December 17, 2026 — Batch experiments and data recording

**Main contents:** Fixed the batch entry to use the same setup/resolution
path as interactive play, added fixed seeds and swapped colors, wrote
`results.csv` with game/seed/agents/winner/plies/end reason/scores/captures,
and ran the `b_aggression`/cities sweep. Reproduced the 30-game batch and
the 600-row sweep; identified and fixed the uninitialized agent simulation
board; added determinism/parity checks.

**Daily inspection:** One command completes all matches; data is reproducible
under the same parameters; parameter comparison includes before/after data.

**Existing issues / resolution:** Batch and single-session initialization
drifted, and the agent simulation board was not fully copied, producing
stale/A-favored results. Resolution: shared the setup/resolve path, copied
the full `GameState`, regenerated results after a clean rebuild, and added
`make verify` repeat/parity checks. The old results were discarded, not
silently patched.

**Evidence:** `src/batch.c`, `src/engine.c`, `src/agent_a.c`,
`src/agent_b.c`, `results/results.csv`, `results/sweep.csv`,
`make verify`.

**Remarks:** ____________________

## December 18, 2026 — Integration, defense and submission

**Main contents:** Recompiled from a clean directory; ran normal, boundary
and error-input tests; ran ASan/UBSan and `-Werror` builds; refreshed the
README/report/defense and data; prepared the live demo and submission
package. Confirmed the 30-game batch and 600-row sweep reproduce and that
the report contains no full source listing.

**Daily inspection:** The package runs independently from the project folder;
each member can explain their code and one improvement; the demo matches
the submitted build.

**Existing issues / resolution:** The earlier package could fail on another
machine because of absolute paths/encoding. Resolution: kept paths
relative, used UTF-8/source consistently, and re-ran clean build/tests
before packaging. Final data: 30 batch rows (6 A / 24 B / 0 draws, average
107.6 plies; 16 two-pass ends, 14 captures) and a 600-row sweep.

**Evidence:** `make clean && make`, `make test` (136 checks, 0 failures),
`make verify`, `make sanitize`, `make strict`, `FINAL_REPORT.md`,
`DEFENSE.md`.

**Remarks:** ____________________