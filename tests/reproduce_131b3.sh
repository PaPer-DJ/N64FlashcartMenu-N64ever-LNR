#!/usr/bin/env bash
# Run in a fresh Linux environment from the extracted full source directory.
# Usage: bash tests/reproduce_131b3.sh toolchain.deb [optional-v1.3.0-sc64menu.n64]
# The fixed paths are part of the symbol files. This script never removes existing trees.
set -euo pipefail
export LC_ALL=C
deb=$(realpath "$1")
ref=()
if [ -n "${2-}" ]; then ref+=("$(realpath "$2")"); fi
script_dir=$(cd "$(dirname "$0")" && pwd)
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-131b2move-sdk /tmp/lnr-131b2move
mkdir /tmp/lnr-131b2move-sdk/r6src /tmp/lnr-131b2move/srcbase
dpkg-deb -x "$deb" /tmp/lnr-131b2move-sdk/sdk
export N64_INST=/tmp/lnr-131b2move-sdk/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-131b2move-sdk/r6src/
cp -r src assets Makefile tools libdragon filesystem /tmp/lnr-131b2move/srcbase/
cd /tmp/lnr-131b2move-sdk/r6src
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
    make -j6 audioconv64 mkdfs n64sym n64tool n64elfcompress ed64romconfig mksprite mkfont
    cp audioconv64/audioconv64 mkdfs/mkdfs n64sym/n64sym n64tool n64elfcompress/n64elfcompress ed64romconfig mksprite/mksprite mkfont/mkfont "$N64_INST/bin/"
)
cd /tmp/lnr-131b2move/srcbase
mkdir output
# The supplied DragonFS bundle freezes the exact stable artwork and fonts.
# Regenerate both tracks from PCM and both metadata tables from source.
find filesystem -type f -exec touch {} +
audioconv64 --wav-compress 1 -o filesystem assets/sounds/bgm.wav
audioconv64 --wav-compress 1 --wav-loop true -o filesystem tools/lnr-music/demo/01-Anden-de-neon.wav
make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 MENU_VERSION=v1.3.1-b2-move.1-FULL 'BUILD_TIMESTAMP="2026-12-19 15:24:00 +01:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo "6c38056a0dbb79a5026f81e8032472330b7ea8fb295439eb07d5549c94c3b3ae  output/sc64menu.n64" | sha256sum -c -
python3 "$script_dir/verify_131b3.py" "${ref[@]}"
