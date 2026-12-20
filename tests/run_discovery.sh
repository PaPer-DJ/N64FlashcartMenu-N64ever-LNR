#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g=src/menu/views/games_grid.c
sed -n '/^  sed -n /,/^  echo '\''}'\''/p' tests/run_130b1.sh > "$tmp/nav.sh"
source "$tmp/nav.sh" >"$tmp/nav.inc"
sed -e '/^int main(void)/,$d' -e 's/go_down; } keys/go_down,options,tab_prev,tab_next; } keys/' -e 's/keys_t actions;/keys_t actions; const char *storage_prefix;/' tests/navigation_test.c > "$tmp/nav_base.inc"
{
 sed -n '/^static char first_initial(/,/^}/p; /^static char gm_lc(/p; /^static int gm_name_casecmp(/,/^}/p; /^static int gm_sort_cmp(/,/^}/p' "$g"
 sed -n '/^static int saved_sel/,/^static void picker_begin(/{ /^static void picker_begin(/!p; }' src/menu/views/discovery.inc
} >"$tmp/picker.inc"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I tests -I tests/host -I src -I src/menu -I "$tmp" tests/discovery_test.c -o "$tmp/discover"
(cd "$tmp"; ./discover)
