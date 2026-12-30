#!/usr/bin/env bash
# $1 = directory of ZIPs from tests/test_cover_studio.py.
# Alternatively pass two or more raw .lnra files from the converter.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ "$#" = 1 ] && [ "$1" != "--catalog" ]; then
    for z in native ci8 tall;do unzip -qo "$1/$z.zip" -d "$tmp/$z";done
    set -- "$tmp"/{native,ci8,tall}/media/PruebaPNG.lnra
fi
cp libdragon/src/fatfs/{ff.c,ffunicode.c,ffconf.h,ff.h,diskio.h} "$tmp/"
# Only enable volume creation in this throwaway host copy.
sed -Ei 's/^(#define FF_USE_MKFS[ \t]+)0/\11/' "$tmp/ffconf.h"
{
 sed -n '/^void hub_literal(/,/^}/p' src/menu/views/settings_editor.c
 sed '/^#include/d' src/menu/es_media.h
 sed '/^#include/d' src/menu/es_media.c
} >"$tmp/reader.inc"
cc -std=gnu11 -O2 -DSPNG_USE_MINIZ -I src/libs -I src/libs/miniz -r \
    src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$tmp/libs.o"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
    -I src/menu -I src/libs -I src/libs/miniz -I "$tmp" -DSPNG_USE_MINIZ \
    tests/native_art21.c "$tmp"/{ff.c,ffunicode.c,libs.o} -lm -o "$tmp/test"
if [ "$1" = "--catalog" ];then
    shift
    python3 tests/roms25.py "$tmp" "$@"
    exit
fi
UBSAN_OPTIONS=halt_on_error=1 "$tmp/test" "$@"
