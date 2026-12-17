#!/usr/bin/env bash
# Run in a fresh Linux environment from a complete beta.3 source tree.
# The paths, clock and -j count match the console-tested r7 debug symbols.
# Usage: bash tests/reproduce_beta3.sh sc64menu.n64 toolchain.deb
set -euo pipefail
menu=$(realpath "$1")
deb=$(realpath "$2")
src=$PWD
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-r6 /tmp/lnr-r7
mkdir /tmp/lnr-r6/r6src /tmp/lnr-r7/r7src
dpkg-deb -x "$deb" /tmp/lnr-r6/sdk
export N64_INST=/tmp/lnr-r6/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-r6/r6src/
cp -r src assets Makefile tools /tmp/lnr-r7/r7src/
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
    make -j6 mkdfs n64sym n64tool n64elfcompress ed64romconfig
    cp mkdfs/mkdfs n64sym/n64sym n64tool n64elfcompress/n64elfcompress ed64romconfig "$N64_INST/bin/"
)
cd /tmp/lnr-r7/r7src
python3 "$src/tests/beta3_assets.py" "$menu" filesystem
mkdir output
make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 \
    MENU_VERSION=v0.1.1-beta.3-r7-FULL 'BUILD_TIMESTAMP="2026-12-17 01:18:29 +00:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo "b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6  output/sc64menu.n64" | sha256sum -c -
