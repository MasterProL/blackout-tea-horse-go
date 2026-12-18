#!/usr/bin/env bash
# Scripted CLI checks: help text, argument ranges, batch CSV shape and a
# valid --set override.
set -eu

BIN=./build/tea_go
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

"$BIN" --help > "$TMP/help.txt"
grep -q 's=score' "$TMP/help.txt"
grep -q 'u=undo' "$TMP/help.txt"

if "$BIN" --mode batch --games abc --out "$TMP/bad.csv" > "$TMP/out" 2>&1; then
    echo "cli_test: non-integer games accepted" >&2
    exit 1
fi
grep -q 'needs an integer' "$TMP/out"

if "$BIN" --mode batch --games 3 --out "$TMP/bad.csv" > "$TMP/out" 2>&1; then
    echo "cli_test: odd games accepted" >&2
    exit 1
fi
grep -q 'positive even number' "$TMP/out"

if "$BIN" --mode batch --games 2 --set b_aggression=x --out "$TMP/bad.csv" \
        > "$TMP/out" 2>&1; then
    echo "cli_test: non-integer --set value accepted" >&2
    exit 1
fi
grep -q -- '--set value needs an integer' "$TMP/out"

"$BIN" --mode batch --games 2 --set b_aggression=2 --out "$TMP/good.csv" \
    > "$TMP/out" 2>&1
test "$(wc -l < "$TMP/good.csv")" -eq 3
head -1 "$TMP/good.csv" | grep -q '^game_id,seed,black_agent,winner_agent'

"$BIN" --mode batch --games 10001 --out "$TMP/too_many.csv" > "$TMP/out" 2>&1 && {
    echo "cli_test: oversized batch accepted" >&2
    exit 1
}
grep -q '<= 10000' "$TMP/out"

echo "cli_test: ok"