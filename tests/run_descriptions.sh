#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/rom:" "$tmp/sd/menu/n64ever/gameconfigs"
cc -O2 -Wall -Wextra -Werror tools/pack_descriptions.c -o "$tmp/generator"
"$tmp/generator" "$tmp/game_metadata_rom.h" "$tmp/rom:/descriptions.bin"
cc -std=gnu11 -O1 -Wall -Wextra -Werror -I src -I src/menu -I "$tmp" \
  -DLNR_SC64_FULL -ffunction-sections -fdata-sections -Wl,--gc-sections,--wrap=fopen,--wrap=fread,--wrap=__fread_chk,--wrap=fseek \
  -fsanitize=address,undefined -no-pie tests/descriptions_test.c \
  -I tests/host src/menu/game_metadata.c src/menu/ini_parser.c -o "$tmp/metadata"
(cd "$tmp" && ./metadata)
