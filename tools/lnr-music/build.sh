#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tools/lnr-music
s=libdragon/tools/audioconv64
out=${OUT:-build/converter}
mkdir -p "$out"
cc=${CC:-cc}
cxx=${CXX:-c++}
flags=(-O2 -fno-strict-aliasing -I"$s" -I"$s/vadpcm" -Ilibdragon/tools/common)
"$cc" "${flags[@]}" -std=gnu11 -c "$s/libvadpcm.c" -o "$out/vadpcm.o"
"$cc" "${flags[@]}" -std=gnu11 -c "$s/libsamplerate.c" -o "$out/rate.o"
"$cxx" "${flags[@]}" -std=c++17 -c "$d/engine.cpp" -o "$out/engine.o"
objects=("$out/engine.o" "$out/vadpcm.o" "$out/rate.o")
if [[ ${1:-} == win64 ]]; then
    "$cxx" "${flags[@]}" -std=c++17 -municode -mwindows -static -s -Wl,--no-insert-timestamp "$d/windows.cpp" "${objects[@]}" -lcomdlg32 -lcomctl32 -lole32 -lshell32 -lgdi32 -luuid -o "$out/LNR-Music.exe"
else
    "$cxx" "${objects[@]}" -o "$out/lnr-music"
fi
