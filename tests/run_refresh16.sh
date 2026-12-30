#!/usr/bin/env bash
# Real scanner, SD presence check, staged writer and UI state machine.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views
tr -d '\r' < src/utils/fs.c | sed -n '/^char \*strip_fs_prefix(/,/^}/p; /^char \*file_basename(/,/^}/p; /^bool file_has_extensions(/,/^}/p; /^bool file_exists(/,/^}/p; /^file_presence_t file_presence(/,/^}/p' > "$tmp/ext.inc"
tr -d '\r' < "$v/views.h" | sed -n '/^#define GAME_ABSENT_HINT/,+1p' > "$tmp/absent.inc"
tr -d '\r' < "$v/games_grid.c" | sed -n '/^static bool grid_game_exists(/,/^}/p' >> "$tmp/absent.inc"
flags=(-std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -ffunction-sections -fdata-sections -Itests/library_host -I"$tmp" -Isrc -Isrc/menu -Wl,--gc-sections)
cc "${flags[@]}" tests/refresh16.c src/menu/path.c src/menu/ini_parser.c -o "$tmp/refresh"
cc -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie -I tests/host -I src -I src/menu tests/bookkeeping_test.c -o "$tmp/book"
(cd "$tmp"; export UBSAN_OPTIONS=halt_on_error=1; ./refresh; ./book)
