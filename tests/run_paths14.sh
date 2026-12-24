#!/usr/bin/env bash
# Real FatFs directory entries on an ephemeral volume. No SD card or host paths.
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp libdragon/src/fatfs/{ff.c,ff.h,ffconf.h,ffunicode.c,diskio.h} "$tmp/"
sed -i -E 's/^(#define FF_USE_MKFS[[:space:]]+)0/\11/' "$tmp/ffconf.h"
sed -n '/^void sc64ss_shots_finish (/,/^}/p' src/menu/views/session_module.c >"$tmp/spool.inc"
cc -std=gnu11 -Wall -Wextra -Werror -I "$tmp" -I src -O1 -g -fsanitize=address,undefined -no-pie \
    tests/paths14_test.c "$tmp/ff.c" "$tmp/ffunicode.c" -o "$tmp/paths"
"$tmp/paths"
