#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static char focus_path\[/,/^bool ui_components_boxart_blit(/{ /^bool ui_components_boxart_blit(/!p; }' src/menu/ui_components/boxart.c > "$tmp/cover_draw.inc"
sed -n '/^bool ui_components_boxart_blit(/,/^}/p' src/menu/ui_components/boxart.c >> "$tmp/cover_draw.inc"
sed -n '/^static int visible_last_row(/,/^}/p' src/menu/views/games_grid.c > "$tmp/cover_rows.inc"
sed -n '/^enum { ART_FOCUS,/,/^static void maybe_background_load(/{ /^static void maybe_background_load(/!p; }' src/menu/views/games_grid.c > "$tmp/cover_schedule.inc"
sed -n '/^static void maybe_background_load(/,/^}/p' src/menu/views/games_grid.c >> "$tmp/cover_schedule.inc"
cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -I src/menu -I "$tmp" -fsanitize=address,undefined -no-pie tests/cover_residency_test.c -o "$tmp/cover-residency-test"
"$tmp/cover-residency-test"
