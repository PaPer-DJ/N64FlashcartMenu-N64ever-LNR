#!/usr/bin/env bash
# Check the actual gallery permutation with full and sparse favorite lists.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static void preview_move(/,/^}/p' src/menu/views/games_grid.c > "$tmp/move.inc"
cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie \
   -I "$tmp" tests/move_stress_test.c -o "$tmp/stress"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/stress"
