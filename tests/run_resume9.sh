#!/usr/bin/env bash
# The picker and the session loader passed separate tests in beta.8.
# Connect them here with the real ROM branch of launch_favorite and the
# loader's actual init/display hand-off. Exclude only the 64DD disk branch.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views
tr -d '\r' < "$v/games_grid.c" | sed -n '/^static void launch_favorite(/,/^}/p' |
  sed '/^    if (fav_i >= 0 .*BOOKKEEPING_TYPE_DISK) {/,/^    }$/d' > "$tmp/launch.inc"
tr -d '\r' < "$v/games_grid.c" | sed -n '/^    if(show_inspect && cards && cards->open) {/,/^    }$/p' > "$tmp/picker.inc"
tr -d '\r' < "$v/load_rom.c" | sed -n '/^    menu->load.resume=/,/^    menu->load_pending.resume=/p; /^    if(menu->load.resume.slot) {/,/^    }$/p' > "$tmp/take.inc"
tr -d '\r' < "$v/load_rom.c" | sed -n '/^    if (menu->load_pending.launch_rom) {/,/^    }$/p' > "$tmp/dispatch.inc"
sed -n '/^            if (menu->load.resume.slot) {/,/^            }$/p' "$v/session_module.c" > "$tmp/select.inc"
sed -n '/^    cfg\[45\] = N;/,/^    }$/p' "$v/session_module.c" > "$tmp/commit.inc"
cc -O1 -g -std=gnu11 -Wall -Wextra -Werror -I src -I "$tmp" -fsanitize=address,undefined -no-pie tests/check_resume9.c -o "$tmp/resume"
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$tmp/resume"
