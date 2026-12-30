#!/usr/bin/env bash
# Called from tests/run_zoom_inspect.sh with a private build directory.
set -euo pipefail
tmp=$1
v=src/menu/views
c=src/menu/ui_components
{
    sed -n '/^typedef struct { color_t base/,/^#endif/{ /^#endif/!p; }' "$c/shelf.h"
    sed '/^#include "/{ /brand.inc/!d; }' "$c/shelf.c"
    sed -n '/^static void draw_badges(/,/^}/p' "$v/games_grid.c"
    sed -n '/^static const uint8_t key_disc\[/,/^};/p; /^static color_t key_color(/,/^}/p' "$c/common.c"
} > "$tmp/shelf.inc"
sed -n '/^static void draw_letter_jump(/,/^}/p' "$v/games_grid.c" > "$tmp/jump.inc"
{
    sed -n '/^void hub_literal(/,/^}/p' "$v/settings_editor.c"
    sed -n '/^static char files_letter;/p; /^static int files_target;/p; /^static uint32_t files_tick;/p' "$v/browser.c"
    sed -n '/^enum { CI_BYTES=/p; /^void es_art_draw(/,/^}/p' src/menu/es_media.c
    sed -n '/^static void fmt_size_compact(/,/^}/p; /^static int file_glyph(/,/^\/\* Build the SD tab/{ /^\/\* Build the SD tab/!p; }' "$v/browser.c"
} > "$tmp/file_frame.inc"
{
 sed '/^#include/d' src/menu/es_media.h
 sed -n '/^static const es_view_t/p; /^static int desc_y/p; /^static void synopsis(/,/^}/p; /^static void emu_card(/,/^}/p' "$v/load_emulator.c"
 sed -n '/^static struct {$/,/^} search;/p; /^} search;/q' "$v/discovery.inc"
 sed -n '/^static const char alphabet/p; /^static int match_slot(/,/^}/p; /^static void pick_text(/,/^}/p; /^static void find_draw(/,/^}/p' "$v/discovery.inc"
} > "$tmp/preview150.inc"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I src -I src/menu -I "$c" -I "$tmp" -idirafter libdragon/include tests/shelf_preview.c -o "$tmp/shelf" -lm
args=()
for code in NBKE NB7E NFUE NDYE NDOE CFZE NGEE NK4E NKTE NMWE NM8E NMQE NPDE NSME NZLE;do
    "$tmp/unpack" "filesystem/boxart/$code/box3d.sprite" > "$tmp/$code"
    args+=("$tmp/$code")
done
for font in classic atkinson;do
    out="${SHELF_DIR:-$tmp/frames}/$font"
    mkdir -p "$out"
    "$tmp/shelf" "$tmp/$font" "$out" "${args[@]}"
done
if [ -n "${SHELF_DIR:-}" ]; then bash tests/video/frames.sh "$tmp"; fi
