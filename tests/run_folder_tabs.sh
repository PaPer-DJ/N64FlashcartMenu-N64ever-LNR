#!/usr/bin/env bash
# Production directory enumeration, path handling and tab navigation on a mock card.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
v=src/menu/views/browser.c
{
 sed -n '/^    ENTRY_TYPE_DIR,/,/^} entry_t;/p' src/menu/menu_state.h
} > "$tmp/entry.inc"
sed -n '/^        bool valid;/,/^    } browser;/{p;/^    } browser;/q;}' src/menu/menu_state.h > "$tmp/browserstate.inc"
sed -n '/^static const char \*archive_extensions/,/^static bool select_file (/{ /^static bool select_file (/!p; }' "$v" > "$tmp/directories.inc"
sed -n '/^static path_t \*pin_target_folder(/,/^}/p' "$v" >> "$tmp/directories.inc"
sed -n '/^char \*strip_fs_prefix(/,/^}/p; /^char \*file_basename(/,/^}/p; /^bool file_has_extensions(/,/^}/p; /^bool directory_exists(/,/^}/p' src/utils/fs.c >> "$tmp/directories.inc"
cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
   -I tests/host -I src -I src/menu -I "$tmp" tests/folder_tabs_test.c src/menu/path.c -o "$tmp/tabs"
(cd "$tmp" && UBSAN_OPTIONS=halt_on_error=1 ./tabs)
cc -std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -no-pie -I src/menu tests/tab_walk25.c -o "$tmp/timing"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/timing"
