#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views/session_module.c
sed -n '/^#define SC64SS_LIBDRAGON_SLOT_TOP/p; /^static uint32_t sc64ss_slot_table /,/^}/p; /^void sc64ss_pak_format /,/^}/p; /^static bool sc64ss_full_ram_title /,/^}/p; /^const char \*lnr_ss_check(/,/^}/p' "$v" >"$tmp/session.inc"
cc -std=gnu11 -O1 -Wall -Wextra -Werror -g -fsanitize=address,undefined -no-pie -I src -I "$tmp" tests/check_session_200b3.c -o "$tmp/session"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/session"
