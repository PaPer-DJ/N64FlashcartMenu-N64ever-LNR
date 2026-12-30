#!/usr/bin/env bash
# $1: output of test_cover_studio.py (ZIP downloads)
set -euo pipefail
out=$(realpath "$1")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/sim/media"
for z in ci8 tall compare bounds; do unzip -qo "$out/$z.zip" -d "$tmp/$z";done
python3 - "$out" "$tmp" <<'PY'
from pathlib import Path
import sys,zipfile
a,b=map(Path,sys.argv[1:])
with zipfile.ZipFile(a/"alpha-ci-2-96.zip") as z:z.extractall(b/"alpha")
with zipfile.ZipFile(a/"rgb.zip") as z:(b/'fallback.png').write_bytes(z.read('media/PruebaPNG.png'))
PY
{
 sed -n '/^void hub_literal(/,/^}/p' src/menu/views/settings_editor.c
 sed '/^#include/d' src/menu/es_media.h
 sed '/^#include/d' src/menu/es_media.c
} >"$tmp/reader.inc"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I src/menu -I src/libs -I src/libs/miniz -I "$tmp" -DSPNG_USE_MINIZ tests/ci8_19.c src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$tmp/check" -lm
cd "$tmp"
UBSAN_OPTIONS=halt_on_error=1 ./check
