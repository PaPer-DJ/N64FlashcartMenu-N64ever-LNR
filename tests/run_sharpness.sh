#!/bin/bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
source tests/rom_fixture.sh
sed -n '/^int rom_sharp_profile(/,/^}/p; /^int rom_sharp_status(/,/^}/p' src/menu/rom_info.c > "$tmp/status.inc"
sed -n '/^static void rom_section(/,/^}/p; /^static .* scoped_.*(/,/^}/p; /^static path_t \*custom_ini_path.*(/,/^}/p; /^static void load_rom_config_from_file /,/^}/p; /^static rom_err_t save_rom_config_setting_to_file /,/^}/p; /^rom_err_t rom_session_save(/,/^}/p; /^rom_err_t rom_sharp_save(/,/^}/p; /^rom_err_t rom_config_setting_set_clear_rdram /,/^}/p' src/menu/rom_info.c > "$tmp/store.inc"
{
    sed -n '/^#define MAX_CHEAT_CODE/p' src/menu/datel_codes.h
    sed -n '/^static void prepare_boot_codes(/,/^}/p' src/menu/views/load_rom.c
} > "$tmp/prepare.inc"
cc -std=gnu11 -Wall -Wextra -Werror -I tests/host -I src -I src/menu -I "$tmp" -g -O1 -fsanitize=address,undefined -no-pie tests/check_sharpness.c src/menu/path.c src/menu/ini_parser.c -o "$tmp/sharp"
cd "$tmp"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/sharp"
