#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views
{
    sed '/^#include/d' "$v/hub.h"
    sed '/^#include/d; /^\/\* Preview mode/,$d' "$v/settings_editor.c"
    sed -n '/^static hub_context_t grid_actions(/,/^}/p' "$v/games_grid.c"
} > "$tmp/panel.inc"
sed -n '/^typedef void (\*sd_fn_t)/,/^static void sd_begin(/{ /^static void sd_begin(/!p; }' "$v/browser.c" > "$tmp/sd.inc"
sed -n '/^static bool servicing;/,$p' src/menu/sound.c > "$tmp/pump.inc"
for program in music_ui sound_scheduler; do
    cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -I "$tmp" -I src/menu -fsanitize=address,undefined -no-pie "tests/${program}_test.c" -o "$tmp/$program"
    UBSAN_OPTIONS=halt_on_error=1 "$tmp/$program"
done
