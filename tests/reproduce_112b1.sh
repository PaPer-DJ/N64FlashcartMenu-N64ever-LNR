#!/usr/bin/env bash
# Run in a fresh Linux environment from the full v1.1.2 source tree.
# The paths, clock and -j count match the hardware-tested ROM.
# Usage: bash tests/reproduce_112b1.sh /path/to/v1.1.1/sc64menu.n64 toolchain.deb
set -euo pipefail
menu=$(realpath "$1")
deb=$(realpath "$2")
src=$PWD
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-r6 /tmp/lnr-112b1
mkdir /tmp/lnr-r6/r6src /tmp/lnr-112b1/srcbase
dpkg-deb -x "$deb" /tmp/lnr-r6/sdk
export N64_INST=/tmp/lnr-r6/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-r6/r6src/
cp -r src assets Makefile tools libdragon /tmp/lnr-112b1/srcbase/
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
    make -j6 mkdfs n64sym n64tool n64elfcompress ed64romconfig mksprite mkfont
    cp mkdfs/mkdfs n64sym/n64sym n64tool n64elfcompress/n64elfcompress ed64romconfig mksprite/mksprite mkfont/mkfont "$N64_INST/bin/"
)
cd /tmp/lnr-112b1/srcbase
python3 "$src/tests/restore_full_111b1.py" "$menu" filesystem
mkdir output
make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 \
    MENU_VERSION=v1.1.2-beta.1-FULL 'BUILD_TIMESTAMP="2026-12-17 16:40:00 +00:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo "71444a0fb4e802bc890869f5669abfc06c626130284091b226d3c6d1d233a5d4  output/sc64menu.n64" | sha256sum -c -
python3 "$src/tests/verify_112b1.py" "$menu"
