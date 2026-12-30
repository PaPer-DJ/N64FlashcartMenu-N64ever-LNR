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
  sed -n '/^static void adjust_zoom(/,/^}/p' src/menu/views/settings_editor.c
  extract 'static int zoom_origin'
  extract 'static void draw_badges'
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
    extract 'static int draw_inspect_description'
) > "$tmp/inspect.inc"
sed -n '/^void ui_components_context_menu_draw(/,/^}/p' src/menu/ui_components/context_menu.c > "$tmp/context.inc"
cat > "$tmp/unpack.c" <<'EOF'
#define main verify_covers
#include "cover_assets_test.c"
#undef main
int main(int argc, char **argv){
    init_host_assets();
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
"$tmp/unpack" filesystem/Firple-Bold.font64 > "$tmp/classic"
"$tmp/unpack" filesystem/LNRAccess-Bold.font64 > "$tmp/atkinson"
"$tmp/text" "$tmp/classic" Classic
"$tmp/text" "$tmp/atkinson" Atkinson

{
    sed -n '/^#define SX_LABEL_EN/,/^#define SX_HINT/p' src/menu/views/hub.h
    sed -n '/^static inline unsigned lnr_shot_mib(/,/^}/p' src/menu/settings.h
    sed -n '/^static bool sx_screen/,$p' src/menu/views/session_ui.inc
} > "$tmp/sx_panel.inc"
sed -n '/^static void card_draw(void)/,/^}/p' src/menu/views/inspect_states.inc > "$tmp/card_draw.inc"
cc "${flags[@]}" -idirafter libdragon/include tests/session_menu_test.c -o "$tmp/session" -lm
"$tmp/session" "$tmp/classic" Classic
"$tmp/session" "$tmp/atkinson" Atkinson

cc "${flags[@]}" -idirafter libdragon/include tests/compare_classic.c -o "$tmp/glyphs" -lm
"$tmp/glyphs" "$tmp/classic" > "$tmp/menu.pixels"
if [ -n "${REFERENCE_CLASSIC:-}" ]; then
    "$tmp/unpack" "$REFERENCE_CLASSIC" > "$tmp/original"
    "$tmp/glyphs" "$tmp/original" > "$tmp/old.pixels"
    cmp "$tmp/old.pixels" "$tmp/menu.pixels"
    echo "All 339 Classic glyphs have the original metrics and IA8 pixels."
fi
# Golden digest of the 339 shared glyphs decoded from the v1.1.0 SC64 package.
expected=2a3b556ec471f4cc4f068fab03c0328991ed6c287469931b048a9dde2331e4cb
test "$(sha256sum "$tmp/menu.pixels" | cut -d' ' -f1)" = "$expected"
echo "Classic reference checksum OK."

sed -n '/^static int inspect_line(/,/^static int draw_inspect_description(/{ /^static int draw_inspect_description(/!p; }' "$grid" > "$tmp/card.inc"
cc "${flags[@]}" -idirafter libdragon/include tests/inspect_card_test.c src/menu/game_special.c -o "$tmp/card" -lm
"$tmp/card" "$tmp/classic" Classic
"$tmp/card" "$tmp/atkinson" Atkinson

if [ -n "${SHELF_DIR:-}" ]; then bash tests/shelf_frames.sh "$tmp"; fi
# Optional CPU reference images. No framebuffer or N64 hardware access.
if [ -n "${PREVIEW_DIR:-}" ]; then
    mkdir -p "$PREVIEW_DIR"
    (
        extract 'static color_t rainbow_color'
        sed -n '/^static void draw_glow_layer(/,/^}/p' "$grid"
        extract 'static int draw_inspect_description'
        sed -n '/^static const uint8_t key_disc\[/,/^};/p; /^static color_t key_color(/,/^}/p' src/menu/ui_components/common.c
    ) > "$tmp/preview.inc"
    source tests/rom_fixture.sh
    {
        sed -n '/^enum { GL_STAR/p' src/menu/ui_components/shelf.h
        sed -n '/^#define BIT(/,/^};/p' src/menu/ui_components/shelf.c
    } > "$tmp/icon_masks.inc"
    cc "${flags[@]}" -idirafter libdragon/include tests/inspect_preview.c src/menu/game_special.c -o "$tmp/preview" -lm
    for code in NGEE NDOE NPDE NSME NWRE NCFE NSMP NSMJ; do
        "$tmp/unpack" "filesystem/boxart/$code/box3d.sprite" > "$tmp/art"
        for font in classic atkinson; do
            "$tmp/preview" "$tmp/$font" "$font" "$tmp/art" 1 "$code" "$tmp/view.ppm" >/dev/null
            convert "$tmp/view.ppm" -strip "$PREVIEW_DIR/$font-$code-box3d.png"
        done
    done
    echo "Generated 16 reference layouts on the host. Filter, background and RDP output are approximate."
fi
