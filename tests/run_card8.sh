#!/usr/bin/env bash
# The real scanner, metadata validation and per-frame UI handlers with fault injection.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^typedef struct {/,/^static void card_draw(void)/p' src/menu/views/inspect_states.inc | head -n -1 >"$tmp/card.inc"
tr -d '\r' <src/menu/views/games_grid.c | sed -n '/^    if(show_inspect && cards && cards->open) {/,/^    }$/p' >"$tmp/card_input.inc"
tr -d '\r' <src/menu/views/games_grid.c | sed -n '/^            JOYPAD_PORT_FOREACH (port) {$/,/^            }$/p' >"$tmp/card_keys.inc"
tr -d '\r' <src/menu/views/games_grid.c | sed -n '/^    bool can_index=/,/^       sound_allow_prefetch())badge_step();/p' >"$tmp/badge_schedule.inc"
cc -O1 -g -std=gnu11 -Wall -Wextra -Werror -I src -I "$tmp" -fsanitize=address,undefined -no-pie tests/check_card8.c -o "$tmp/card"
(cd "$tmp"; mkdir -p 'sd:/savestates-lnr'; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./card)
