#!/usr/bin/env bash
# Use the actual controller branches, path code and atomic favorites writer.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g=src/menu/views/games_grid.c
{
  sed -n '
    /^static int favorite_slot(/,/^}/p
    /^static bool library_star(/,/^}/p
    /^static void preview_move(/,/^}/p
    /^static void swap_global_favs(/,/^}/p
    /^static void move_to(/,/^}/p
    /^static bool place_move(/,/^}/p
    /^static void cache_compact_after_remove(/,/^}/p
    /^static void ensure_visible(/,/^}/p
    /^static void rebuild_fav_list(/,/^}/p
  ' "$g"
  echo 'static void process_navigation(menu_t *menu) {'
  sed -n '/^    \/\* -------- MOVE MODE:/,/^    \/\* -------- NORMAL NAVIGATION/p' "$g"
  echo '}'
} > "$tmp/nav.inc"
cc -std=gnu11 -Wall -Wextra -Werror -I tests/host -I src -I src/menu -I "$tmp" -g -O1 -fsanitize=address,undefined -no-pie tests/navigation_test.c -o "$tmp/nav"
(cd "$tmp" && UBSAN_OPTIONS=halt_on_error=1 ./nav)
sed -n '/^static az_index_t files_az;/,/^}/p; /^static void preview_step(/,/^}/p' src/menu/views/browser.c > "$tmp/previewstep.inc"
sed -i '/^static void preview_step(/i #include "es_window.h"' "$tmp/previewstep.inc"
cc -std=gnu11 -Wall -Wextra -Werror -I src/menu -I "$tmp" -g -O1 -fsanitize=address,undefined -no-pie tests/files_preview_test.c -o "$tmp/previewstep"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/previewstep"
