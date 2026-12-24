#!/usr/bin/env bash
# Run in a fresh Linux environment from the extracted full source directory.
# Usage: bash tests/reproduce_200b14.sh toolchain.deb
# The fixed paths are part of the symbol files. This script never removes existing trees.
set -euo pipefail
export LC_ALL=C
deb=$(realpath "$1")
ref=()
if [ -n "${2-}" ]; then ref+=("$(realpath "$2")"); fi
script_dir=$(cd "$(dirname "$0")" && pwd)
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-200b3-sdk /tmp/lnr-200b3
mkdir /tmp/lnr-200b3-sdk/r6src /tmp/lnr-200b3/srcbase
dpkg-deb -x "$deb" /tmp/lnr-200b3-sdk/sdk
export N64_INST=/tmp/lnr-200b3-sdk/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-200b3-sdk/r6src/
cp -r src assets Makefile tools libdragon filesystem /tmp/lnr-200b3/srcbase/
cd /tmp/lnr-200b3-sdk/r6src
inc=$N64_INST/mips64-elf/include
lib=$N64_INST/mips64-elf/lib
mkdir -p "$N64_INST/include" "$inc"/{libcart,fatfs} "$lib"
cp libdragon/n64.mk "$N64_INST/include/"
cp -r libdragon/include/. "$inc/"
cp libdragon/src/libcart/cart.h "$inc/libcart/"
cp libdragon/src/fatfs/*.h "$inc/fatfs/"
make -C libdragon -j6 libdragon
cp libdragon/{libdragon.a,libdragonsys.a,n64.ld,dso.ld,rsp.ld} "$lib/"
(
    cd libdragon/tools
    make -j6 audioconv64 mkdfs n64sym n64tool n64elfcompress ed64romconfig mksprite mkfont n64dso n64dso-extern n64dso-msym
    cp audioconv64/audioconv64 mkdfs/mkdfs n64sym/n64sym n64tool n64elfcompress/n64elfcompress ed64romconfig mksprite/mksprite mkfont/mkfont n64dso/n64dso n64dso/n64dso-extern n64dso/n64dso-msym "$N64_INST/bin/"
)
cd /tmp/lnr-200b3/srcbase
mkdir output
# The supplied DragonFS bundle freezes the exact stable artwork and Classic font.
# Regenerate both tracks from PCM and both metadata tables from source.
find filesystem -type f -exec touch {} +
# Rebuild the 17 pt Atkinson from its supplied subset.
rm -f filesystem/LNRAccess-Bold.font64
audioconv64 --wav-compress 1 -o filesystem assets/sounds/bgm.wav
audioconv64 --wav-compress 1 --wav-loop true -o filesystem tools/lnr-music/demo/01-Anden-de-neon.wav
make -j6 sc64 SC64_SD_ONLY=1 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a+952 MENU_BASE_VERSION=V0.3.2 MENU_VERSION=v2.0.0-beta.14-FULL 'BUILD_TIMESTAMP="2026-12-23 23:15:00 +01:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo '60da122ceb8ce777c3fca4c2d92c61f0b104862566941d01a698ed018d659c48  output/sc64menu.n64' | sha256sum -c -
bash tests/run_hook7.sh filesystem/lnr_ss.dso
python3 tests/rsp_window.py build/N64FlashcartMenu.elf
