#!/usr/bin/env bash
# Run from the project root after preparing the two bundled font64 files.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
grid=src/menu/views/games_grid.c
extract() { sed -n "/^$1(.*) {/,/^}/p" "$grid"; }
sed -nE '/^#define (GRID_[XY][01]|INSPECT_[A-Z0-9_]+|CELL_[A-Z_]+|GLOW_OUTER|TEXT_LINES_MAX|CAPTION_PAD|LAND_[WH]|PORT_[WH]) +/p' "$grid" > "$tmp/geometry.inc"
extract 'static int grid_y0' >> "$tmp/geometry.inc"
(
  sed -n '/^static char *gm_gs_.*lbl\[/p' "$grid"
  extract 'static const char \*gm_view_name'
  extract 'static void gm_gs_update_labels'
  extract 'static void gm_gs_cycle_zoom'
  extract 'static int zoom_origin'
  extract 'static void draw_tile'
) > "$tmp/selection.inc"
flags=(-std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I src -I src/menu -I "$tmp")
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1:halt_on_error=1}
export UBSAN_OPTIONS=halt_on_error=1
cc "${flags[@]}" -Wall -Wextra -Werror -I tests/host tests/selection_zoom_test.c src/menu/settings.c src/menu/ini_parser.c -o "$tmp/selection"
"$tmp/selection" "$tmp/config.ini"

# Use the shipped font metrics and the SDK's real paragraph builder on the host.
# Only the final draw calls are simulated. No ROM or emulator is required.
ld=libdragon/src/rdpq
(
    sed '/^#include .*graphics.h/d;s/^inline void/static inline void/' "$ld/rdpq_font_internal.h"
    sed -n '/^uint32_t __utf8_decode(/,/^}/p' libdragon/src/utils.c
    sed -n '/^static uint32_t rotl(/,/^void rdpq_font_style(/{ /^void rdpq_font_style(/!p; }' "$ld/rdpq_font.c"
    sed -n "\|Metrics of a glyph in the font|,/^} rdpq_font_gmetrics_t;/p" libdragon/include/rdpq_font.h
    sed -n '/^bool rdpq_font_get_glyph_metrics(/,/^}/p' "$ld/rdpq_font.c"
    sed -n '/^static void __rdpq_paragraph_builder_newline(int ch_newline);/,/^void rdpq_paragraph_render(/{ /^void rdpq_paragraph_render(/!p; }' "$ld/rdpq_paragraph.c"
) > "$tmp/paragraph.inc"
(
    extract 'static int caption_box_h'
    extract 'static int text_lines_that_fit'
    extract 'static void draw_inspect_description'
) > "$tmp/inspect.inc"
sed -n '/^void ui_components_context_menu_draw(/,/^}/p' src/menu/ui_components/context_menu.c > "$tmp/context.inc"
cat > "$tmp/unpack.c" <<'EOF'
#define main verify_covers
#include "cover_assets_test.c"
#undef main
int main(int argc, char **argv){
    asset_init_compression(3);
    int n = 0;
    assert(argc==2);
    void *p=asset_load(argv[1], &n);
    assert(p && n>100);
    assert(fwrite(p,1,n,stdout)==(size_t)n);
    free(p);
}
EOF
cc -std=gnu11 -O2 -I src/menu -I tests -idirafter libdragon/include "$tmp/unpack.c" -o "$tmp/unpack"
cc "${flags[@]}" -idirafter libdragon/include tests/inspect_text_test.c -o "$tmp/text" -lm
"$tmp/unpack" filesystem/PixelUI.font64 > "$tmp/large"
for font in PixelMplus12-Bold Firple-Bold; do
    "$tmp/unpack" "filesystem/$font.font64" > "$tmp/font"
    if [ "$font" = PixelMplus12-Bold ]; then
        "$tmp/text" "$tmp/font" "$font" "$tmp/large"
    else
        "$tmp/text" "$tmp/font" "$font"
    fi
done
