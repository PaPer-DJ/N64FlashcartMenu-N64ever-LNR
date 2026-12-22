#!/bin/bash
# Host regression tests. All writes are confined to the temporary fixture.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export UBSAN_OPTIONS=halt_on_error=1
{
    sed -n '/^#define IS_TYPE_REPEATER/,/^#define IS_DOUBLE_ENTRY/p' src/boot/cheats.c
    sed -n '/^cic_type_t cic_detect /,/^}/p' src/boot/cic.c
    sed -n '/^bool sc64_sensors(/,/^}/p; /^int sc64_button_state(/,/^}/p' src/flashcart/sc64/sc64.c
    sed -n '/^int extract_title_from_absolute_path(/,/^}/p; /^void cpakfs_sanitize_fat_filename(/,$p' src/utils/cpakfs_utils.c
    sed -n '/^static rom_tv_type_t determine_tv_type /,/^}/p' src/menu/rom_info.c
    sed -n '/^static const size_t SAVE_SIZE/,/^};/p; /^flashcart_err_t flashcart_load_save /,/^}/p' src/flashcart/flashcart.c
} >"$tmp/beta2.inc"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I tests/host -I src -I src/libs -I src/menu -I "$tmp" \
  tests/check_200b2.c src/menu/ini_parser.c src/utils/fs.c src/menu/flac_stream.c src/utils/utf_converter.c -lm -o "$tmp/test"
ffmpeg -v error -nostdin -t 1 -i assets/sounds/bgm.wav -ar 44100 -ac 2 -sample_fmt s16 -c:a flac "$tmp/music.flac"
ffmpeg -v error -nostdin -i "$tmp/music.flac" -f s16le "$tmp/ref.pcm"
ffmpeg -v error -nostdin -t 1 -i assets/sounds/bgm.wav -ar 22050 -ac 1 -sample_fmt s16 -c:a flac "$tmp/mono.flac"
ffmpeg -v error -nostdin -i "$tmp/mono.flac" -f s16le "$tmp/mono.pcm"
for ver in 3 4; do
    ffmpeg -v error -nostdin -t 1 -i assets/sounds/bgm.wav -c:a libmp3lame -metadata title="Andén" -metadata artist="LNR" -metadata album="Órbita" -id3v2_version "$ver" "$tmp/$ver.mp3"
done
cd "$tmp"
./test
