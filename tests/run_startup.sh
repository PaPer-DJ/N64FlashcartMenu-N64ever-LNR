#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(
  sed -n '/^static ss_input_t ss_read_input(/,/^}/p; /^bool view_grid_input_active(/,/^}/p; /^static bool consume_intro_input(/,/^}/p; /^static void process_empty_grid(/,/^}/p' src/menu/views/games_grid.c
  sed -n '/^void view_startup_init/,$p' src/menu/views/startup.c
) > "$tmp/startup.inc"
cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -I src/menu -I "$tmp" -fsanitize=address,undefined -no-pie tests/startup_test.c -o "$tmp/startup"
"$tmp/startup"
