#!/usr/bin/env bash
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void lnr_trim_last_game(/,/^}/p' src/menu/views/session_ui.inc > "$tmp/last_game.inc"
cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie -I src -I "$tmp" tests/trim17_test.c -o "$tmp/reclaim"
(cd "$tmp"; ./reclaim)
tr -d '\r' < src/boot/hook/hook.c | sed -n '/^#define SLX_CART /p; /^#define SLX_CARD /p; /^#define SD_MAGIC_FREE /p; /^#define STATE_HDR_OFF /p; /^#define SLOT_SCRATCH_PI /p' > "$tmp/delete_defs.h"
tr -d '\r' < src/boot/hook/hook.c | sed -n '/^\/\* Delete card slot n:/,/^#endif/p' > "$tmp/delete.inc"
for d in 0 1;do
    cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie -I src -I "$tmp" -include "$tmp/delete_defs.h" -DSC64SS_CARD_DIRECT=$d tests/delete17_test.c -o "$tmp/delete"
    "$tmp/delete"
done
