#!/usr/bin/env bash
# Build the private FULL with the same paths and assets as beta.3, in a clean environment.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"/..
deb=$(realpath "$1")
base=$(realpath "$2")
echo "4fad7234287b66d309657f4f8c4ef8563029c126fe8defcf2e2ff712df673cd1  $base" | sha256sum -c -
grep -q 'Set SIG_HIGHPRI_REQUESTED \*before\*' libdragon/src/rspq/rspq.c
version=14
stamp='2026-12-23 23:15:00 +01:00'
out=/tmp/lnr-200b3/srcbase
# Reuse the pinned recipe. Preserve DSO debug paths for byte-for-byte DFS checks.
sed -e '/^python3 .*verify_200b3/d' -e "s/v2.0.0-beta.3-FULL/v2.0.0-beta.$version-FULL/g;s/2026-12-22 04:15:00 +01:00/$stamp/g;s/LIBDRAGON_VERSION=5cb976a/LIBDRAGON_VERSION=5cb976a+952/" tests/reproduce_200b3.sh | bash -s -- "$deb"
export N64_INST=/tmp/lnr-200b3-sdk/sdk/opt/libdragon
export PATH="$N64_INST/bin:$PATH"
bash tests/run_hook7.sh "$out/filesystem/lnr_ss.dso"
python3 tests/check_rsp_build.py "$out" "$version" "$stamp" "$base"
python3 tests/rsp_window.py "$out/build/N64FlashcartMenu.elf"
