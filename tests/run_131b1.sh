#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export UBSAN_OPTIONS=halt_on_error=1
cc -std=gnu11 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I tests/host -I src -I src/menu tests/config_lnr_test.c src/menu/settings.c src/menu/ini_parser.c -o "$tmp/settings"
(cd "$tmp" && ./settings)
