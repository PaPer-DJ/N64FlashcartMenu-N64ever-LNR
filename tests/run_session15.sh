#!/usr/bin/env bash
# Production PNG spool, Pak, and camera handoff logic, isolated in a temporary directory.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static inline unsigned lnr_shot_mib(/,/^}/p' src/menu/settings.h >"$tmp/spool15.inc"
sed -n '/^#define SC64SS_SHOTS_DIR /,/^_Static_assert(32+/p; /^static bool sc64ss_card_head (/,/^}/p;
 /^static void sc64ss_shot_header_init /,/^}/p; /^static uint32_t lnr_spool_capacity(/,/^}/p;
 /^static uint32_t .*sc64ss_prepare_shot_file /,/^}/p; /^static void lnr_unpack_shots(.*;$/p;
 /^void sc64ss_shots_finish (/,/^}/p; /^static void lnr_unpack_shots(.*{$/,/^}/p;
 /^static bool vpak_allowed(/,/^}/p' src/menu/views/session_module.c >>"$tmp/spool15.inc"
sed -n '/^#define PAK_LIVE_IN/,/^static void pak_live_change(/p; /^static void pak_live_change(/,/^}/{ /^static void pak_live_change(/!p; }
 /^static unsigned pak_try_move(/,/^}/p' src/boot/hook/hook.c >"$tmp/pak15.inc"
sed -n '/^struct state_ctx {/,/^};/p; /^struct state_hdr {/,/^};/p;
 /^#include "ff_scratch.h"/,/^#define ffv/p' src/boot/hook/hook.c >"$tmp/view15.inc"
sed -n '/^    uint32_t control=st_hdr.vi/,/^    v->vi_scale=/p' src/boot/hook/ff_view.c >"$tmp/switch15.inc"
cc -std=gnu11 -I src -I src/boot/hook -I "$tmp" -Wall -Wextra -Werror -O2 -g -fsanitize=address,undefined -no-pie tests/session15_test.c -o "$tmp/session15"
(cd "$tmp" && ./session15)
