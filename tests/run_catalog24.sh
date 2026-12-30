#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
{
 sed -n '/^void hub_literal(/,/^}/p' src/menu/views/settings_editor.c
 sed '/^#include/d' src/menu/es_media.h
 sed '/^#include/d' src/menu/es_media.c
} >"$tmp/reader.inc"
cc -std=gnu11 -O2 -DSPNG_USE_MINIZ -I src/libs -I src/libs/miniz -r \
  src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$tmp/libs.o"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
 -I src/menu -I src/libs -I src/libs/miniz -I "$tmp" -DSPNG_USE_MINIZ \
 tests/catalog24.c "$tmp/libs.o" -lm -o "$tmp/catalog"
python3 tests/catalog24.py "$tmp" "$@"
