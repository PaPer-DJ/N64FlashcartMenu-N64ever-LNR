#!/usr/bin/env bash
set -euo pipefail
tmp=$1
v=src/menu/views
{
 sed '/^#include/d' "$v/hub.h"
 sed '/^#include/d; /^\/\* Preview mode/,$d' "$v/settings_editor.c"
 sed -n '/^static hub_context_t grid_actions(/,/^}/p' "$v/games_grid.c"
} > "$tmp/panel.inc"
sed -n '/^typedef void (\*sd_fn_t)/,/^static void sd_begin(/{ /^static void sd_begin(/!p; }' "$v/browser.c" > "$tmp/sd.inc"
sed -n '/^static int preview_type(/,/^}/p; /^static int preview_key(/,/^}/p; /^#define C(r,g,b)/,/^\/\* Kept for callers/{ /^\/\* Kept for callers/!p; }' "$v/settings_editor.c" > "$tmp/render.inc"
sed -n '/^static settings_t init = {/,/^};/p' src/menu/settings.c > "$tmp/default.inc"
sed '/^static menu_t m;/,$d;s/^bool ui_spanish;/extern bool ui_spanish;/' tests/music_ui_test.c > "$tmp/fixture.inc"
sed -n '/^static color_t rainbow_color(/,/^}/p' "$v/games_grid.c" > "$tmp/colors.inc"
sed -e 's/^int main(int argc/int reference_main(int argc/' -e 's/^#define display_get_fps.*/#define display_get_fps() 30/' tests/shelf_preview.c > "$tmp/baseframe.inc"
sed -n '/^static void draw_load_content (float progress) {/,/^static void deinit (void) {/{ /^static void deinit (void) {/!p; }' "$v/load_rom.c" > "$tmp/load152.inc"
sed -n '/^#define SX_/p' "$v/hub.h" > "$tmp/session_draw.inc"
sed -n '/^static void sx_draw(/,/^}/p' "$v/session_ui.inc" >> "$tmp/session_draw.inc"
sed -n '/^static void card_draw(/,/^}/p' "$v/inspect_states.inc" > "$tmp/save_draw.inc"
flags=(-std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I tests -I src -I src/menu -I src/menu/ui_components -I "$tmp")
cc "${flags[@]}" -c tests/video/panel.c -o "$tmp/hub.o"
cc "${flags[@]}" -idirafter libdragon/include tests/video/raster.c "$tmp/hub.o" -o "$tmp/shot" -lm
"$tmp/unpack" filesystem/boxart/NGEE/box3d.sprite > "$SHELF_DIR/cart0"
"$tmp/unpack" filesystem/boxart/NGEE/front.sprite > "$SHELF_DIR/cart1"
"$tmp/unpack" filesystem/boxart/NGEE/cart.sprite > "$SHELF_DIR/cart2"
for font in classic atkinson; do
    "$tmp/shot" "$tmp/$font" "$SHELF_DIR/$font" "$([ "$font" = classic ] && echo 1 || echo 0)"
done
