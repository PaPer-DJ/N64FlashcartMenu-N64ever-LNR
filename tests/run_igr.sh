#!/usr/bin/env bash
# Host checks for the exact pixel and input paths compiled into the hook.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
file=src/boot/hook/ss_overlay.c
sed -n '/^struct ov_screen {/,/^};/p' "$file" | sed 's/uint32_t fb;/uintptr_t fb;/' > "$tmp/screen.inc"
sed -n '/^static uint32_t ov_rgb(/,/^}/p; /^static void ov_rect(/,/^}/p; /^static void ov_glyph(/,/^}/p; /^static void ov_dim(/,/^}/p; /^static char \*ov_cat(/,/^}/p; /^static char \*ov_num2(/,/^}/p; /^static char \*ov_dec(/,/^}/p; /^static void thumb_capture(/,/^}/p; /^static unsigned thumb_draw(/,/^}/p; /^static void menu_rom_title(/,/^}/p; /^static const char \*const speed_names/,/^#include "igr_panel.inc"/p' "$file" > "$tmp/gui.inc"
sed -n '/^static uint32_t card_empties(/,/^}/p; /^static uint32_t menu_run(/,/^}/p' "$file" > "$tmp/input.inc"
# The host lacks the KSEG1 uncached alias of the cartridge scratch.
sed -i 's/^    const vu32 \*src=(const vu32 \*)(0xA0000000u|.*$/    const vu32 *src=bounce_buf;/' "$tmp/gui.inc"
for direct in 0 1;do
cc -DSC64SS_CARD_DIRECT=$direct -std=gnu11 -I src/boot/hook -I "$tmp" -fsanitize=address,undefined -no-pie -Wall -Wextra -Werror -fno-strict-aliasing -O1 -g tests/igr_test.c -o "$tmp/igr"
ASAN_OPTIONS=detect_leaks=0 "$tmp/igr"
done
