#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views
{
 sed -n '/^void hub_literal(/,/^}/p' "$v/settings_editor.c"
 sed '/^#include/d' src/menu/es_media.h
 sed '/^#include/d' src/menu/es_media.c
} > "$tmp/reader.inc"
flags=(-std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I tests/host -I src -I src/menu -I src/libs -I src/libs/miniz -I "$tmp")
cc "${flags[@]}" -DSPNG_USE_MINIZ tests/es_host.c src/menu/snapshots.c src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$tmp/check" -lm
mkdir -p "$tmp/menu/n64ever" "$tmp/roms/media/"{box2dfront,mix2,wheel}
cd "$tmp"
# Geometric fixtures exercise downsampling, transparent pixels and odd-size JPEG MCUs.
convert -size 640x480 gradient:'#16234b-#176ea9' -fill '#93eef5' -draw 'polygon 0,340 125,260 244,310 420,173 640,344 640,480 0,480' -fill '#13648f' -draw 'polygon 0,290 223,418 420,340 640,390 640,480 0,480' -fill '#ffe890' -draw 'circle 162,140 224,140' -interlace none PNG32:roms/media/box2dfront/Demo.png
convert -size 753x423 gradient:'#083753-#9388ed' -fill '#ffc664' -draw 'circle 377,197 500,197' -fill '#0f2341' -draw 'polygon 0,280 160,199 410,340 610,234 753,292 753,423 0,423' -sampling-factor 2x2 -interlace none roms/media/mix2/Demo.jpg
convert -size 480x120 xc:none -font DejaVu-Sans-Bold -pointsize 57 -fill '#f9c23f' -gravity center -annotate 0 'DEMO  /  LNR' -interlace none PNG32:roms/media/wheel/Demo.png
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1:halt_on_error=1} UBSAN_OPTIONS=halt_on_error=1 ./check
