#!/usr/bin/env bash
# Use cartridge code for geometry, C keys, labels and the header feature matcher.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
source tests/rom_fixture.sh
g=src/menu/views/games_grid.c
{
    sed -n '/^#define GRID_[XY][01] /p; /^#define TILE_AREA_Y0 /p; /^#define G_PAD[XY] /p; /^#define G_GAP /p; /^#define LAND_/p; /^#define PORT_/p' "$g"
    sed -n '/^void hub_literal(/,/^}/p' src/menu/views/settings_editor.c
    sed -n '/^const char \*shelf_region(/,/^}/p' src/menu/ui_components/shelf.c
    sed -n '/^static int db_compare(/,/^}/p; /^bool game_metadata_db_lookup(/,/^}/p' src/menu/game_metadata.c
    for func in grid_y0 grid_captions_on grid_rows_that_fit caption_lines caption_strip_h grid_cell_h compute_flow visible_last_row nearest_in_row ensure_visible grid_file_label grid_display_title first_initial az_order library_letters letter_mode az_initial az_jump page_above page_jump jump_group; do
        if [ "$func" = caption_strip_h ]; then sed -n '/^static int caption_strip_h(/p' "$g"
        else sed -n "/^static [a-z]* $func(.*) {/,/^}/p" "$g"; fi
    done
    sed -n '/^#define ACTIONS_REPEAT_INITIAL/,/^static joypad_8way_t last_dir/p; /^static void actions_update_direction /,/^}/p' src/menu/actions.c
} >"$tmp/page.inc"
cc -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Werror -O1 -g -fsanitize=address,undefined -no-pie \
   -I "$tmp" -I src -I src/menu tests/page_test.c src/menu/path.c src/menu/game_special.c -o "$tmp/page"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/page"
