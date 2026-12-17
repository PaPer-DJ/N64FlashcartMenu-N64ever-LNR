#!/usr/bin/env bash
# Host suite. Run after preparing the FULL filesystem under the source tree.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export UBSAN_OPTIONS=halt_on_error=1
flags=(-std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I src/menu)
cc "${flags[@]}" tests/screensaver_controls_test.c -o "$tmp/controls"
"$tmp/controls"
cc "${flags[@]}" -I tests/host -I src tests/bookkeeping_test.c -o "$tmp/bookkeeping"
"$tmp/bookkeeping"
cc "${flags[@]}" tests/cover_cache_test.c -o "$tmp/cache"
"$tmp/cache"
cc -O2 -std=gnu11 -I src/menu -idirafter libdragon/include tests/cover_assets_test.c -o "$tmp/assets"
"$tmp/assets" filesystem/boxart/*/*.sprite
bash tests/run_descriptions.sh
bash tests/run_gallery.sh
bash tests/run_presentation.sh
bash tests/run_startup.sh
python3 tests/check_language.py
bash tests/run_fonts.sh
bash tests/run_zoom_inspect.sh
sed -n '/^void sound_play_effect(/,/^}/p' src/menu/sound.c > "$tmp/mixer.inc"
cc "${flags[@]}" -I tests/host -I "$tmp" tests/rumble_test.c -o "$tmp/rumble"
"$tmp/rumble"
{
    sed -n '/^typedef enum {/,/^} file_image_type_t;/p; /^} file_image_type_t;/q' src/menu/ui_components.h
    sed -n '/^file_image_type_t ui_components_boxart_view_to_type(/,/^}/p; /^static const char \*dfs_type_name(/,/^}/p; /^static const file_image_type_t \*fallback_chain(/,/^}/p' src/menu/ui_components/boxart.c
} > "$tmp/media.inc"
sed -n '/^static component_boxart_t \*insp_boxart /,/^static void gm_load_inspect_boxart(/p; /^static void gm_load_inspect_boxart(/,/^}/ { /^static void gm_load_inspect_boxart(/!p; }' src/menu/views/games_grid.c > "$tmp/detail.inc"
cc "${flags[@]}" -I "$tmp" tests/inspect_media_test.c -o "$tmp/detail"
"$tmp/detail"
cc "${flags[@]}" tests/inspect_clock_test.c -o "$tmp/inspect-clock"
"$tmp/inspect-clock"
