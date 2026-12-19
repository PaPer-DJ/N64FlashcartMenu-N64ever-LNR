#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export UBSAN_OPTIONS=halt_on_error=1
flags=(-std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -ffunction-sections -fdata-sections -Itests/library_host -I"$tmp" -Isrc -Isrc/menu -Wl,--gc-sections)
sed -n '/^char \*strip_fs_prefix(/,/^}/p; /^char \*file_basename(/,/^}/p; /^bool file_has_extensions(/,/^}/p' src/utils/fs.c > "$tmp/ext.inc"
cc "${flags[@]}" tests/library_step_test.c src/menu/path.c src/menu/ini_parser.c -o "$tmp/scan"
(cd "$tmp" && ./scan)
sed -n '/^#define GRID_[XY][01] /p; /^#define TILE_AREA_Y0 /p; /^#define G_PAD[XY] /p; /^#define G_GAP /p; /^#define LAND_/p; /^#define PORT_/p; /^static int grid_y0(/,/^}/p; /^static bool grid_captions_on(/,/^}/p; /^static int grid_rows_that_fit(/,/^}/p; /^static int caption_lines(/,/^}/p; /^static int caption_strip_h(/p; /^static int grid_cell_h(/,/^}/p; /^static void compute_flow(/,/^}/p; /^static int visible_last_row(/,/^}/p' src/menu/views/games_grid.c > "$tmp/grid.inc"
cc "${flags[@]}" tests/grid_120b3_test.c -o "$tmp/grid"
"$tmp/grid"
