#!/usr/bin/env bash
# From the beta source directory, pass an unpacked v1.5.2 tree.
set -euo pipefail
export LC_ALL=C
base=$(realpath "$1")
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
mkdir -p "$d"/{sim/media,stable,beta}
cc -O2 tests/fixture_200.c -o "$d/fixture"
(
 cd "$d"
 ./fixture 126 > p.ppm; ./fixture 680 > j.ppm
 convert p.ppm -depth 8 -interlace none PNG24:sim/media/P.png
 convert j.ppm -sampling-factor 2x2 -interlace none -quality 74 sim/media/J.jpg
 for sampling in 1x1 2x1 1x2 2x2; do convert j.ppm -resize 503x661! -sampling-factor $sampling -quality 87 -interlace none sim/media/J$sampling.jpg; done
 convert j.ppm -colorspace gray -interlace none sim/media/Gray.jpg
 convert j.ppm -resize 9x7! -interlace none sim/media/Tiny.jpg
 convert p.ppm -interlace none -transparent 'rgb(25,10,25)' PNG32:sim/media/P32.png
 convert p.ppm -interlace none -colors 16 -transparent black PNG8:sim/media/P8.png
 convert p.ppm -interlace none PNG48:sim/media/P48.png
 convert p.ppm -depth 8 -fill '#190a19' -draw 'rectangle 2,2 125,122' -interlace none -transparent '#190a19' -define png:color-type=2 sim/media/TRNS.png
 grep -aq tRNS sim/media/TRNS.png
 convert p.ppm -resize 1x2048! -interlace none PNG24:sim/media/Thin.png
 convert p.ppm -resize 2048x1! -interlace none PNG24:sim/media/Wide.png
 head -c 7000 sim/media/J.jpg > sim/media/Bad1.jpg
 head -c 3000 sim/media/P.png > sim/media/Bad2.png
 identify -format "%f %wx%h %b\n" sim/media/{P.png,J.jpg}
)
cc -O2 -std=gnu11 -DSPNG_USE_MINIZ -I src/libs -I src/libs/miniz -r src/libs/libspng/spng/spng.c src/libs/miniz/{miniz,miniz_tinfl,miniz_tdef}.c -o "$d/libs.o"
for variant in stable beta; do
 tree=$base;flags=""
 if [ "$variant" = beta ];then tree=$PWD;flags=-DNEW_READER;fi
 {
 sed -n '/^void hub_literal(/,/^}/p' "$tree/src/menu/views/settings_editor.c"
 sed '/^#include/d' "$tree/src/menu/es_media.h"
 sed '/^#include/d' "$tree/src/menu/es_media.c"
 } > "$d/$variant"/reader.inc
 cc $flags -std=gnu11 -O2 -I "$tree/src/menu" -I src/libs -I src/libs/miniz -I "$d/$variant" -DSPNG_USE_MINIZ tests/bench_emulator_art.c "$d/libs.o" -o "$d/$variant/test" -lm
done
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -DNEW_READER -I src/menu -I src/libs -I src/libs/miniz -I "$d/beta" -DSPNG_USE_MINIZ tests/bench_emulator_art.c "$d/libs.o" -lm -o "$d/checked"
cd "$d"
args=(J.nes P.nes J1x1.nes J2x1.nes J1x2.nes J2x2.nes Gray.nes Tiny.nes P32.nes P8.nes P48.nes TRNS.nes Thin.nes Wide.nes Bad1.nes Bad2.nes)
echo "Columns: fixture, minimum es_step calls at zero clock cost, CPU us per preview on this host"
for cycle in 1 2 3; do
 for v in stable beta; do
   echo "$v"; "$v/test" "$v.raw" "${args[@]}"
 done
 cmp stable.raw beta.raw
done
sha256sum stable.raw beta.raw
UBSAN_OPTIONS=halt_on_error=1 ./checked checked.raw "${args[@]}" > /dev/null
cmp beta.raw checked.raw
echo '14 positive and two negative fixtures, both preview lanes and launch cards OK.'
