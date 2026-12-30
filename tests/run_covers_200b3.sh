#!/usr/bin/env bash
# $1 = folder with the actual downloadable ZIPs saved by test_cover_studio.py
# $2 = packaged 497x680 media directory
set -euo pipefail
export UBSAN_OPTIONS=halt_on_error=1
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
base=$(realpath "$1")
large=$(realpath "$2")
mkdir -p "$d"/{sim/media,tiny,native,indexed}
unzip -qo "$base/native.zip" -d "$d/native"
unzip -qo "$base/both.zip" -d "$d/indexed"
unzip -qo "$base/rgb.zip" -d "$d/tiny"
{
 sed -n '/^void hub_literal(/,/^}/p' src/menu/views/settings_editor.c
 sed '/^#include/d' src/menu/es_media.h
 sed '/^#include/d' src/menu/es_media.c
} >"$d/reader.inc"
cc -O2 -std=gnu11 -DSPNG_USE_MINIZ -I src/libs -I src/libs/miniz -r src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$d/libs.o"
for variant in checked fast; do
 flags=(-O2)
 if [ "$variant" = checked ]; then flags=(-O1 -g -fsanitize=address,undefined -no-pie);fi
 cc -std=gnu11 "${flags[@]}" -DNEW_READER -I src/menu -I src/libs -I src/libs/miniz -I "$d" -DSPNG_USE_MINIZ tests/bench_emulator_art.c "$d/libs.o" -lm -o "$d/$variant"
done
cd "$d"
args=(PruebaJPG.nes PruebaPNG.nes)
for group in original tiny indexed native;do
 echo "$group"
 if [ "$group" = original ]; then
  cp "$large"/Prueba* sim/media/
 else
  rm -f sim/media/Prueba*
  if [ "$group" = native ];then
   cp indexed/media/* sim/media/
  else
   cp "$group"/media/*.png sim/media/
  fi
 fi
 ./fast "$group.raw" "${args[@]}"
 ./checked check.raw "${args[@]}" >/dev/null
 cmp "$group.raw" check.raw
done
cmp tiny.raw native.raw
! cmp -s indexed.raw native.raw
cp tiny/media/* sim/media/
# Truncation, invalid dimensions, garbage, no fallback and max dimensions.
head -c 28 native/media/PruebaJPG.lnra > sim/media/PruebaJPG.lnra
printf 'LNR1\000\000\377\377' >sim/media/PruebaPNG.lnra
printf 'LNR1\000\001\000\001\001\002\003' >sim/media/Bad1.lnra
printf 'LNR1\000\310\000\270' >sim/media/Max.lnra
head -c 73600 /dev/zero >>sim/media/Max.lnra
./checked fallback.raw "${args[@]}" Bad1.nes >/dev/null
cmp fallback.raw tiny.raw
./checked max.raw "${args[@]}" Max.nes >/dev/null
echo 'Both preview lanes and launch cards match the reference PNG pixel for pixel. Fallback, precedence, indexed PNG and 200x184 bounds OK.'
# .20 uses one index per source pixel. Compare with independent RGBA data.
node "$OLDPWD/tests/png8_20.cjs"
./checked png8.raw Opaque.nes Alpha.nes > /dev/null
cp refpng/*.png sim/media/
./checked rgba.raw Opaque.nes Alpha.nes > /dev/null
cmp png8.raw rgba.raw
echo '400x400 indexed 8-bit PNG vs RGBA, opaque and tRNS (0/95/96/255), both preview lanes and launch cards byte-identical.'
