#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
dir="$tmp/menu/n64ever/music"
mkdir -p "$tmp/menu/n64ever/bgm"
if [ -n "${WAV_TEST_TRACK:-}" ]; then
    cp "$WAV_TEST_TRACK" "$tmp/track.wav64"
else
    OUT="$tmp/tool" bash tools/lnr-music/build.sh
    "$tmp/tool/lnr-music" "$tmp" assets/sounds/bgm.wav
    mv "$tmp/bgm.wav64" "$tmp/track.wav64"
fi
mkdir -p "$dir/ignored.mp3"
printf 'not an MP3' >"$dir/00.mp3"
ffmpeg -loglevel error -nostdin -t 1.5 -i assets/sounds/bgm.wav -ar 22050 -ac 2 -codec:a libmp3lame -b:a 96k -id3v2_version 0 -write_xing 0 "$dir/profile96.mp3"
touch "$dir/hidden.wav" "$dir/.hidden.mp3"
for opt in '48000 2 A.MP3' '22050 1 b.mp3' '44100 2 c.mp3'; do
    read -r hz ch name <<< "$opt"
    kb=(-b:a 192k)
    if [[ $hz != 48000 ]]; then kb=(-q:a 5); fi
    ffmpeg -loglevel error -nostdin -t 0.75 -i assets/sounds/bgm.wav -ar "$hz" -ac "$ch" -codec:a libmp3lame "${kb[@]}" -id3v2_version 0 "$dir/$name"
done
python3 - "$dir/c.mp3" <<'PY'
import sys,pathlib
p=pathlib.Path(sys.argv[1])
p.write_bytes(b'ID3\x03\x00\x00\x00\x04\x00\x00'+bytes(65536)+p.read_bytes())
PY
sed -n '/^static bool servicing;/,$p' src/menu/sound.c > "$tmp/pump.inc"
cc -std=gnu11 -O2 -I src/menu -idirafter libdragon/include -c tests/music_cover_fixture.c -o "$tmp/covers.o"
cc -std=gnu11 -O1 -g -I "$tmp" -I tests/music_host -I src -I src/libs -I src/menu -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -DMINIMP3_NO_SIMD tests/music_test.c src/menu/flac_stream.c "$tmp/covers.o" -o "$tmp/audio" -lm
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1:halt_on_error=1} UBSAN_OPTIONS=halt_on_error=1 "$tmp/audio" "$tmp"
cc -std=gnu11 -O1 -g -I tests/host -I src -I src/menu -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie tests/music_config_test.c src/menu/ini_parser.c src/menu/settings.c -o "$tmp/config"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1:halt_on_error=1} UBSAN_OPTIONS=halt_on_error=1 "$tmp/config" "$tmp/config.ini"
bash tests/run_hub.sh
