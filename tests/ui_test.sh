#!/usr/bin/env bash
# Scripted UI checks: score command, legal-move listing/wrap, atari overlay,
# undo with log truncation, and the move syntax variants.
set -eu

BIN=./build/tea_go
OUT=build/ui_test.out
LOG=build/ui_test.log
mkdir -p build

run_case() {
    local input=$1
    printf '%s' "$input" | "$BIN" --mode play-b --color black --seed 1 \
        --lang en --log "$LOG" > "$OUT" 2>&1
}

# Basic command set and undo.
run_case 'e5
s
v
m
m
u
q
'

grep -q 'Score est.: Black 10 / White 65 (x10)' "$OUT"
grep -q 'Legal moves: (76)' "$OUT"
grep -q 'Atari overlay: On' "$OUT"
grep -q 'Atari overlay: Off' "$OUT"
grep -q 'Undo: restored previous position.' "$OUT"
if grep -q 'Bad input' "$OUT"; then
    echo "ui_test: unexpected bad input" >&2
    exit 1
fi
if grep -q 'E5\|D4' "$LOG"; then
    echo "ui_test: undo did not truncate the log" >&2
    exit 1
fi

# Nothing to undo yet.
run_case 'u
q
'
grep -q 'Nothing to undo yet.' "$OUT"

# Move syntax variants must all be accepted.
for form in 'e 5' 'e,5' 'E5'; do
    run_case "${form}
s
q
"
    grep -q 'Ply: 2' "$OUT"
    if grep -q 'Bad input\|Illegal' "$OUT"; then
        echo "ui_test: move syntax rejected: $form" >&2
        exit 1
    fi
done

# Help line advertises the new commands.
run_case 'h
q
'
grep -q 's score' "$OUT"
grep -q 'u undo' "$OUT"

echo "ui_test: ok"