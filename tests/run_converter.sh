#!/bin/bash
# Host build of the same audio conversion core as the Win64 app.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
OUT="$tmp/tool" bash tools/lnr-music/build.sh
dir="$tmp/Señal y música"
mkdir -p "$dir/sub" "$tmp/out"
tool="$tmp/tool/lnr-music"
for opt in '44100 2 Duplicado' '22050 2 Ñandú' '32000 1 Mono'; do
    read -r hz ch name <<< "$opt"
    ffmpeg -loglevel error -nostdin -t 2 -i assets/sounds/bgm.wav -ar "$hz" -ac "$ch" -codec:a libmp3lame -b:a 96k -id3v2_version 0 "$dir/$name.MP3"
done
cp "$dir/Duplicado.MP3" "$dir/sub/Duplicado.mp3"
ffmpeg -loglevel error -nostdin -t 1.33 -i assets/sounds/bgm.wav -ar 48000 -ac 2 -c:a pcm_s24le "$dir/sub/Ficha#1.wav"
echo "ignored" > "$dir/text.txt"
"$tool" "$tmp/out" "$dir" "$dir/Ñandú.MP3" assets/sounds/bgm.wav
test "$(find "$tmp/out" -type f | wc -l)" = 6
cmp "$tmp/out/Duplicado.wav64" "$tmp/out/Duplicado (2).wav64"
test -e "$tmp/out/Ñandú.wav64" && test -e "$tmp/out/Ficha_1.wav64"
echo bad > "$tmp/malo.mp3"
if "$tool" "$tmp/out" "$tmp/malo.mp3"; then echo 'Accepted bad data';exit 1;fi
test ! -e "$tmp/out/malo.wav64"
cc -O2 -Ilibdragon/tools/audioconv64 tests/check_wav64.c "$tmp/tool/vadpcm.o" -lm -o "$tmp/read"
for f in "$tmp/out"/*.wav64; do "$tmp/read" "$f" /dev/null;done
if [[ -n "${WAV_TEST_TRACK:-}" ]];then "$tmp/read" "$WAV_TEST_TRACK" /dev/null; fi
if command -v audioconv64 >/dev/null; then
    mkdir "$tmp/ref"
    audioconv64 --wav-compress vadpcm,huffman=false -o "$tmp/ref" assets/sounds/bgm.wav
    python3 - "$tmp/ref/bgm.wav64" "$tmp/out/bgm.wav64" <<'PY'
import sys,pathlib
a,b=[pathlib.Path(p).read_bytes() for p in sys.argv[1:]]
assert a[:16]==b[:16] and a[124:380]==b[124:380]
assert a[int.from_bytes(a[20:24],"big"):]==b[380:]
print('Matched audioconv64 VADPCM sample data and codebooks.')
PY
fi
echo 'Converter tests passed'
