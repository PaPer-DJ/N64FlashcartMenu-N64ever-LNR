#!/usr/bin/env bash
# Real state setup, synthetic FAT space and cart. Only touches a fresh tmpdir.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^#define SC64SS_STATE_FILE_SIZE_B /p; /^#define SC64SS_STATE_MARKER /p; /^#define SC64SS_STATE_MAGIC /p;
 /^#define SC64SS_SLX_MAGIC/,/^#define SC64SS_CARD_CAPPED/p;
 /^#define SC64SS_CD_STASH_SECTORS /p; /^#define SC64SS_CD_OFF(/p;
 /^static bool sc64ss_state_file_mark /,/^}/p;
 /^static void sc64ss_card_name /,/^}/p; /^static bool sc64ss_card_head /,/^}/p;
 /^static uint32_t sc64ss_slot_goal(/,/^}/p; /^static bool sc64ss_room_for(/,/^}/p; /^static bool sc64ss_room(/,/^}/p;
 /^static bool sc64ss_empty_marker(/,/^}/p;
 /^static int sc64ss_card_file /,/^}/p; /^static void sc64ss_map_pack /,/^}/p;
 /^static void sc64ss_prepare_state_files /,/^}/p' src/menu/views/session_module.c >"$tmp/store.inc"
sed -n '/^\/\* ---------- Per-slot data/,/^static const char \*grid_title(/{p;}; /^static const char \*grid_title(/,/^}/{ /^static const char \*grid_title(/!p; }' src/menu/views/games_grid.c >"$tmp/title.inc"
cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie -I src -I "$tmp" tests/storage10_test.c -o "$tmp/store"
(cd "$tmp"; ./store)
