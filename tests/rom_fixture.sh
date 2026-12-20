# Extract the exact database, matcher and accessory decoder, without boot code.
rom=src/menu/rom_info.c
{
    echo '#include "rom_info.h"'
    echo '#define IPL3_LENGTH 4032'
    sed -n '/^\/\*\* @brief ROM File Information Structure/,/^\/\/ clang-format on/p; /^static bool compare_id /,/^}/p; /^static match_t find_rom_in_database /,/^}/p' "$rom"
    echo 'static rom_info_t header_info(const char *id,int version,uint64_t check) {
        rom_header_t h={.version=version,.check_code=check};
        memcpy(h.game_code,id,4);
        match_t record=find_rom_in_database(&h), *match=&record;
        rom_info_t decoded={0},*rom_info=&decoded;'
    sed -n '/^    rom_info->features.known =/,/^    }[[:space:]]*$/p' "$rom"
    echo '    return decoded;
    }'
} > "$tmp/matches.inc"
