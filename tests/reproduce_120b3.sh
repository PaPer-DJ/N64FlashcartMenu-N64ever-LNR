#!/usr/bin/env bash
# Run in a fresh Linux environment from the extracted full source directory.
# Usage: bash tests/reproduce_120b3.sh toolchain.deb [optional-v1.2.0-beta.2-sc64menu.n64]
# The fixed paths are part of the symbol files. This script never removes existing trees.
set -euo pipefail
export LC_ALL=C
deb=$(realpath "$1")
ref=()
if [ -n "${2-}" ]; then ref+=("$(realpath "$2")"); fi
src=$PWD
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-r6 /tmp/lnr-120b3
mkdir /tmp/lnr-r6/r6src /tmp/lnr-120b3/srcbase
dpkg-deb -x "$deb" /tmp/lnr-r6/sdk
export N64_INST=/tmp/lnr-r6/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-r6/r6src/
cp -r src assets Makefile tools libdragon filesystem /tmp/lnr-120b3/srcbase/
cd /tmp/lnr-r6/r6src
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
cd /tmp/lnr-120b3/srcbase
mkdir output
# The supplied DragonFS bundle freezes the exact stable artwork and fonts.
# Regenerate the new track from PCM and both metadata tables from source.
find filesystem -type f -exec touch {} +
audioconv64 --wav-compress 1 -o filesystem assets/sounds/bgm.wav
make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 MENU_VERSION=v1.2.0-beta.3-FULL 'BUILD_TIMESTAMP="2026-12-18 19:00:00 +01:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo "cbea3d4d11576e6fee7f00082774428114a21b9bfdffcc371846a88d30893707  output/sc64menu.n64" | sha256sum -c -
python3 "$src/tests/verify_120b3.py" "${ref[@]}"
