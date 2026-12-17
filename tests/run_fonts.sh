#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static void toggle_font(/,/^}/p' src/menu/views/settings_editor.c >"$tmp/switch.inc"
ln -s "$PWD/filesystem" "$tmp/rom:"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -no-pie -I src -I src/menu \
   -I tests/host -I "$tmp" -idirafter libdragon/include tests/font_switch_test.c -o "$tmp/fonts"
(cd "$tmp" && ./fonts)
