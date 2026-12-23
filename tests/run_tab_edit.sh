#!/usr/bin/env bash
# Build the actual tab editor, including its non-tab file branches. A call to a
# file primitive for a label operation must fail the test.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views
{
    sed -n '/^void hub_literal(/,/^}/p' "$v/settings_editor.c"
    sed -n '/^enum { KB_LIBRARY=/,/^static void kb_popup_draw (/{ /^static void kb_popup_draw (/!p; }' "$v/browser.c"
    sed -n '/^typedef struct.*gm_sort_ent_t;/p;/^_Static_assert(sizeof(gm_sort_ent_t)/p;/^static int gm_sort_cmp(/,/^}/p' "$v/games_grid.c"
} > "$tmp/tab.inc"
sed -n '/^    qsort(gm_sort_ents/,/^    az_letter_ready=true;/{ /^    az_letter_ready=true;/!p; }' "$v/games_grid.c" > "$tmp/reorder.inc"
cc -std=gnu11 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -no-pie -I src/menu -I "$tmp" tests/tab_edit_test.c -o "$tmp/editor"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/editor"
