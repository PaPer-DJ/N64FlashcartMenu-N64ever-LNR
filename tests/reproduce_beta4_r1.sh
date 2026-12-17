#!/usr/bin/env bash
# Run in a fresh Linux environment from the full v1.0.0 source tree.
# The paths, clock and -j count match the release ROM tested as beta.4-r1.
# Usage: bash tests/reproduce_beta4_r1.sh /path/to/verified-beta3/sc64menu.n64 toolchain.deb
set -euo pipefail
menu=$(realpath "$1")
deb=$(realpath "$2")
src=$PWD
echo "fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d  $deb" | sha256sum -c -
mkdir -m 700 /tmp/lnr-r6 /tmp/lnr-b4
mkdir /tmp/lnr-r6/r6src /tmp/lnr-b4/srcbase
dpkg-deb -x "$deb" /tmp/lnr-r6/sdk
export N64_INST=/tmp/lnr-r6/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
cp -r libdragon /tmp/lnr-r6/r6src/
cp -r src assets Makefile tools /tmp/lnr-b4/srcbase/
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
cd /tmp/lnr-b4/srcbase
python3 "$src/tests/beta3_assets.py" "$menu" filesystem
mkdir output
make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 \
    MENU_VERSION=v0.1.1-beta.4-r1-FULL 'BUILD_TIMESTAMP="2026-12-17 02:33:45 +00:00"'
sha256sum build/N64FlashcartMenu.{elf.stripped,elf.sym,dfs} output/sc64menu.n64
echo "d27cc9d6a7f0af270845ec82278f4cafe033df0f51f7c05b00a0a860dafac025  output/sc64menu.n64" | sha256sum -c -
