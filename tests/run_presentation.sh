#!/bin/bash
# Run from the project root after preparing the FULL filesystem.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
ui=src/menu/ui_components
grid=src/menu/views/games_grid.c
extract() { sed -n "/^$1(.*) {/,/^}/p" "$2"; }
(
  extract 'sprite_t \*ui_components_load_logo' "$ui/common.c"
  extract 'void ui_components_draw_logo' "$ui/common.c"
  for name in init has_splash release_splash draw_splash; do
      extract "[a-z]* ui_components_background_$name" "$ui/background.c"
  done
) > "$tmp/presentation.inc"
(
  sed -n '/^#define SS_CELL_W/,/^static bool ss_index_unavailable/p' "$grid"
  extract 'static int ss_code_key' "$grid"
  extract 'static bool ss_load_index' "$grid"
  extract 'static void ss_prepare_tiles' "$grid"
  extract 'static const ss_art_entry_t \*ss_pick' "$grid"
  extract 'static void ss_free_resources' "$grid"
  extract 'static int ss_reclaim_gallery' "$grid"
  extract 'static bool ss_activate' "$grid"
  extract 'static void ss_deactivate' "$grid"
  echo 'static bool sound_before_art(void) { return true; }'
  extract 'static void ss_step' "$grid"
  extract 'static void draw_screensaver' "$grid"
) > "$tmp/marquee.inc"
sed -n '/^bool ui_components_boxart_load_baked(/,/^}/p' "$ui/boxart.c" > "$tmp/baked.inc"
sed -n '/^#ifndef MENU_VERSION/,$p' src/menu/views/credits.c > "$tmp/credits.inc"
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1:halt_on_error=1}
export UBSAN_OPTIONS=halt_on_error=1
flags=(-std=gnu11 -O1 -g -I src/menu -I "$tmp" -fsanitize=address,undefined -no-pie)
cc "${flags[@]}" -Wall -Wextra -Werror tests/marquee_test.c -o "$tmp/marquee"
"$tmp/marquee"
cc "${flags[@]}" -idirafter libdragon/include tests/presentation_test.c -o "$tmp/presentation"
"$tmp/presentation" "$@"
