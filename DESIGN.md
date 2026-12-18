# Tea-Horse Go — Design (DESIGN.md)

Course: Programming Competence Specialized Training (LB202511007)
Project: Tea-Horse Go, a 9x9 terminal two-player game with independent
Strategies A and B.

## 1. Theme, story, setting and characters

**Theme.** Two rival teahouses compete for control of a small market. Each
player places "tea horses" (stones) on a 9x9 market board; the last player
with the greater scored area after both sides stop playing wins.

**Story background.** The market has four old city blocks that belong to
nobody. They cannot be built on, but the player with more tea horses beside a
block earns a bonus for it. White is the late guest and receives 5.5 komi to
compensate for moving second.

**Setting.** A 9x9 grid, displayed with columns A–I and rows 9 (top) down to
1 (bottom). The four neutral city blocks are at 0-based coordinates
(2,2), (2,6), (6,2), (6,6); on screen they are C3, C7, G3 and G7. Cities are
permanent walls: they cannot be played on and do not count as liberties.

**Characters.**
- Black / "Host": moves first, plays for area and connection.
- White / "Guest": moves second, receives 5.5 komi, plays tactically and
  constrains the Host.
- The four city blocks: neutral obstacles with a garrison bonus.

## 2. Actions, objectives and win/loss

**Actions.** On a turn a player may:
1. Place one stone on any empty point that is not a city, subject to the
   capture/suicide/ko rules; or
2. Pass.

The human UI also accepts commands such as `pass`, `v` (legal moves),
`s` (score), `m` (overlay), `u` (undo), `l` (language), `h` (help) and
`q` (quit). These are interface commands, not game moves.

**Objective.** After the game ends, compute the final area score for both
players. The higher score wins. Scores are stored multiplied by 10; White
starts with komi 55 (5.5). Black moves first.

**Win/loss.** Two consecutive passes end the game. The game also ends at
120 plies (the cap). The side with the higher final score wins; komi makes a
draw impossible in normal play. If a score tie were ever reported, the
engine's draw state is unused by the normal rules. An illegal agent action is
replaced by PASS and logged as `ILLEGAL->PASS`; illegal human input is
rejected and the prompt repeats.

## 3. Five core rules

| # | Core rule | Must implement? | Notes |
|---|---|---|---|
| 1 | Board, turn order and coordinates | Yes | 9x9, Black first, columns A–I, rows 9→1, cities at C3/C7/G3/G7. |
| 2 | Placement, capture, suicide and simple ko | Yes | A stone is legal only if its group has at least one liberty after captures; adjacent enemy groups with zero liberties are removed; the immediate recapture that restores the previous board is forbidden. |
| 3 | Pass and termination | Yes | Pass is always legal; two consecutive passes end the game; 120 plies ends the game by the cap. |
| 4 | Scoring | Yes | Area = own stones + empty regions bordered only by that side; cities are not crossed and are not liberties; each city gives +3 (30 x10) to the side with more adjacent stones, nobody on a tie; White gets 55 x10 komi. |
| 5 | Result and illegal-action handling | Yes | Higher score wins; illegal agent moves fall back to PASS and are logged; illegal human moves are rejected. End reasons use named constants (`END_PASS`, `END_CAP`). |

**Must-implement items** are items 1–5 plus: the two independent strategy
functions, a shared rules/engine, a batch runner with at least 30 games,
fixed seeds, CSV output, a rule test suite, and replay of a recorded game.

**Optional extensions (not required this week).** Monte Carlo Agent C; a
full territory/colour overlay board; dead-stone removal; positional superko;
resignation/handicap/ranking; network or multi-human hot-seat beyond the
local terminal; graphical/GUI front end.

**Explicitly not addressed this week.** Full Go life-and-death solving,
positional superko, resignation, handicap scoring, tournament rules, and
any claim that the current AI strengths generalise beyond the sampled
parameters. The project uses simple ko and the 120-ply cap only.

## 4. Data structures and terminal display

`GameState` stores the scene and match state:
- `board[81]` and `prev_board[81]`: current board and the board before the
  last ply for simple ko.
- `has_prev`, `to_move`, `ply`, `consecutive_passes`.
- `captures[2]`: stones captured by each side.
- `game_over`, `end_reason`, `winner_side`.
- `agent_of_side[2]`: which agent (A/B) plays each side.
- `rng_seed`, `rng_state`: fixed-seed reproducibility.

The scene parser reads 9 lines of 9 characters (`.` empty, `C` city,
`X` black, `O` white) and rejects wrong line counts, wrong widths and unknown
characters. The terminal display shows the board, a status line with turn,
ply, captures and last move, a score estimate, pass count and overlay state,
and a legend. `v`/`legal` prints the available actions (all legal points plus
pass); `s` prints the score estimate. The screen does not require colour:
X/O/# remain readable in mono/ASCII mode.

## 5. Main loop and module interfaces

The design separates **scenario** (scene/data/UI), **rules** (legality,
capture, ko, scoring, termination) and **strategy** (Agent A/B policy).

Core flow:
1. Build/load a `GameState` snapshot.
2. The side to move chooses an action:
   - human: read a move/command from the terminal;
   - Agent A: `agent_a_decide(const GameState *)`;
   - Agent B: `agent_b_decide(const GameState *)`.
3. Validate the action; illegal agent actions become PASS and are logged.
4. `resolve_turn` applies the placement/capture/ko/termination update.
5. Check for game end; otherwise repeat.

The strategies receive only a `const GameState *`, copy it locally when
simulating, and never modify the shared state or read the other agent's
internal state. Batch and replay use the same `state_init`/`resolve_turn`
path as interactive play.

Key interfaces: `GameState`, `Action` (0–80 point or 81 PASS),
`agent_a_decide`, `agent_b_decide`, `resolve_turn`, `legal_moves`,
`is_legal`, `score_area`, and the batch/replay entry points.

## 6. Strategy intent

- **Agent A — proactive/area:** area/influence, line bonuses, connection,
  captures and a self-atari penalty. It tries to build and connect territory.
- **Agent B — constraining/risk-aware:** capture/atari/pressure, rescue of
  weak groups, contact, an aggression multiplier, and a 2-ply reply check
  that subtracts the opponent's best immediate capture. It tries to attack,
  reduce risk and constrain the opponent.

Both are pure policy functions over the same snapshot. Adjustable weights and
`b_aggression` live in `params.c` and can be overridden with `--set
name=value`; the sweep compares single parameters.

## 7. Acceptance checks against the task sheet

- Clean build and one complete game: `make`, then `watch`/`play-*`.
- Legal/illegal behavior and boundary checks: `make test` (occupied/city/
  out-of-range moves, suicide, captures, ko, scoring, endings, replay).
- Four minimal test families: boundary violations (out-of-range/occupied/
  city/scene errors), blocking (eyes/group liberties/suicide), repeated
  triggering (ko), and normal termination (two passes/120 plies).
- Two independent strategies: `agent_a.c`/`agent_b.c` are pure and use the
  same engine; `make test` checks legal agent moves.
- Batch reproducibility: `make batch` writes 30 rows (15 seeds x colors
  swapped) and checks repeated seeds; `make verify` repeats batch/sweep.
- Single-parameter comparison: `make sweep` varies `b_aggression` and cities.
- Documentation: this file, README, FINAL_REPORT, DEFENSE and the daily log.