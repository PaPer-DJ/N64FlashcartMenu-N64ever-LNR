#include "menu/ui_language.h"
/**
 * @file cart_load.c
 * @brief Cart loading functions
 * @ingroup menu
 */

#include <string.h>
#include <libdragon.h>
#include "cart_load.h"
#include "emu_overrides.h"
#include "path.h"
#include "utils/fs.h"
#include "utils/utils.h"

#ifndef DDIPL_LOCATION
#define DDIPL_LOCATION          "/menu/64ddipl"
#endif
#ifndef EMU_LOCATION
#define EMU_LOCATION            "/menu/emulators"
#endif

/**
 * @brief Check if the 64DD is connected.
 * 
 * @return true if the 64DD is connected, false otherwise.
 */
static bool is_64dd_connected (void) {
    bool is_64dd_io_present = ((io_read(0x05000540) & 0x0000FFFF) == 0x0000);
    bool is_64dd_ipl_present = (io_read(0x06001010) == 0x2129FFF8);
    return (is_64dd_io_present || is_64dd_ipl_present);
}

/**
 * @brief Create the saves subdirectory.
 * 
 * @param path Pointer to the path structure.
 * @return true if an error occurred, false otherwise.
 */
static bool create_saves_subdirectory (path_t *path) {
    path_t *save_folder_path = path_clone(path);
    path_pop(save_folder_path);
    path_push(save_folder_path, SAVE_DIRECTORY_NAME);
    bool error = directory_create(path_get(save_folder_path));
    path_free(save_folder_path);
    return error;
}

/**
 * @brief Convert the ROM save type to the flashcart save type.
 * 
 * @param save_type The ROM save type.
 * @return flashcart_save_type_t The flashcart save type.
 */
static flashcart_save_type_t convert_save_type (rom_save_type_t save_type) {
    switch (save_type) {
        case SAVE_TYPE_EEPROM_4KBIT: return FLASHCART_SAVE_TYPE_EEPROM_4KBIT;
        case SAVE_TYPE_EEPROM_16KBIT: return FLASHCART_SAVE_TYPE_EEPROM_16KBIT;
        case SAVE_TYPE_SRAM_256KBIT: return FLASHCART_SAVE_TYPE_SRAM_256KBIT;
        case SAVE_TYPE_SRAM_BANKED: return FLASHCART_SAVE_TYPE_SRAM_BANKED;
        case SAVE_TYPE_SRAM_1MBIT: return FLASHCART_SAVE_TYPE_SRAM_1MBIT;
        case SAVE_TYPE_FLASHRAM_1MBIT: return FLASHCART_SAVE_TYPE_FLASHRAM_1MBIT;
        case SAVE_TYPE_FLASHRAM_PKST2: return FLASHCART_SAVE_TYPE_FLASHRAM_PKST2;
        default: return FLASHCART_SAVE_TYPE_NONE;
    }
}

/**
 * @brief Convert the cart load error code to a human-readable message.
 * 
 * @param err The cart load error code.
 * @return char* The error message.
 */
char *cart_load_convert_error_message (cart_load_err_t err) {
    switch (err) {
        case CART_LOAD_OK: return UI("Cart load OK", "Carga completada");
        case CART_LOAD_ERR_ROM_LOAD_FAIL: return UI("Error occured during ROM loading", "Error al cargar la ROM");
        case CART_LOAD_ERR_SAVE_LOAD_FAIL: return UI("Error occured during save loading", "Error al cargar la partida");
        case CART_LOAD_ERR_BOOT_MODE_FAIL: return UI("Error occured during boot mode setting", "Error al configurar el arranque");
        case CART_LOAD_ERR_64DD_PRESENT: return UI("64DD accessory is connected to the N64", "Hay un 64DD conectado a la N64");
        case CART_LOAD_ERR_64DD_IPL_NOT_FOUND: return UI("Required 64DD IPL file was not found", "Falta el archivo IPL de 64DD");
        case CART_LOAD_ERR_64DD_IPL_LOAD_FAIL: return UI("Error occurred during 64DD IPL loading", "Error al cargar el IPL de 64DD");
        case CART_LOAD_ERR_64DD_DISK_LOAD_FAIL: return UI("Error occurred during 64DD disk loading", "Error al cargar el disco de 64DD");
        case CART_LOAD_ERR_EMU_NOT_FOUND: return UI("Required emulator file was not found", "Falta el archivo del emulador");
        case CART_LOAD_ERR_EMU_CONFIG: return UI("Check /menu/emulators.ini\nB: Back","Revisa /menu/emulators.ini\nB: Volver");
        case CART_LOAD_ERR_EMU_LOAD_FAIL: return UI("Error occurred during emulator ROM loading", "Error al cargar la ROM del emulador");
        case CART_LOAD_ERR_EMU_ROM_LOAD_FAIL: return UI("Error occurred during emulated ROM loading", "Error al cargar la ROM emulada");
        case CART_LOAD_ERR_CREATE_SAVES_SUBDIR_FAIL: return UI("Couldn't create saves subdirectory", "No se pudo crear la carpeta de partidas");
        case CART_LOAD_ERR_EXP_PAK_NOT_FOUND: return UI("Mandatory Expansion Pak accessory was not found", "Este juego necesita un Expansion Pak");
        case CART_LOAD_ERR_FUNCTION_NOT_SUPPORTED: return UI("Your flashcart doesn't support required functionality", "El cartucho no admite esta función");
        default: return UI("Unknown error [CART_LOAD]", "Error desconocido [CART_LOAD]");
    }
}

/**
 * @brief Load an N64 ROM and its save file.
 * 
 * @param menu Pointer to the menu structure.
 * @param progress Progress callback function.
 * @return cart_load_err_t Error code.
 */
cart_load_err_t cart_load_n64_rom_and_save (menu_t *menu, flashcart_progress_callback_t progress, flashcart_progress_callback_t save_progress) {
    path_t *path = path_clone(menu->load.rom_path);

    bool byte_swap = (menu->load.rom_info.endianness == ENDIANNESS_BYTE_SWAP);
    flashcart_save_type_t save_type = convert_save_type(rom_info_get_save_type(&menu->load.rom_info));

    menu->flashcart_err = flashcart_load_rom(path_get(path), byte_swap, progress);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_ROM_LOAD_FAIL;
    }

    path_ext_replace(path, "sav");
    if (menu->settings.use_saves_folder) {
        if ((save_type != FLASHCART_SAVE_TYPE_NONE) && create_saves_subdirectory(path)) {
            path_free(path);
            return CART_LOAD_ERR_CREATE_SAVES_SUBDIR_FAIL;
        }
        path_push_subdir(path, SAVE_DIRECTORY_NAME);
    }

    menu->flashcart_err = flashcart_load_save(path_get(path), save_type, save_progress);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_SAVE_LOAD_FAIL;
    }

#ifndef FEATURE_AUTOLOAD_ROM_ENABLED
    if (menu->settings.rom_fast_reboot_enabled) {
        if (!flashcart_has_feature(FLASHCART_FEATURE_ROM_REBOOT_FAST)) {
            return CART_LOAD_ERR_FUNCTION_NOT_SUPPORTED;
        }
        menu->flashcart_err = flashcart_set_next_boot_mode(FLASHCART_REBOOT_MODE_ROM);
        if (menu->flashcart_err != FLASHCART_OK) {
            path_free(path);
            return CART_LOAD_ERR_BOOT_MODE_FAIL;
        }
    }
#endif

    path_free(path);

    return CART_LOAD_OK;
}

/**
 * @brief Load the 64DD IPL and disk.
 * 
 * @param menu Pointer to the menu structure.
 * @param progress Progress callback function.
 * @return cart_load_err_t Error code.
 */
cart_load_err_t cart_load_64dd_ipl_and_disks (menu_t *menu, flashcart_progress_callback_t progress) {
    if (!flashcart_has_feature(FLASHCART_FEATURE_64DD)) {
        return CART_LOAD_ERR_FUNCTION_NOT_SUPPORTED;
    }

    if (is_64dd_connected()) {
        return CART_LOAD_ERR_64DD_PRESENT;
    }

    if (!is_memory_expanded()) {
        return CART_LOAD_ERR_EXP_PAK_NOT_FOUND;
    }

    path_t *path = path_init(menu->storage_prefix, DDIPL_LOCATION);
    flashcart_disk_parameters_t params[4];
    char *paths[3];
    int count=0;
    for(int i=0;i<4;i++) {
        disk_slot_entry_t *slot=i ? &menu->load.disk_slots.swap_slot[i-1] : &menu->load.disk_slots.primary;
        if(!slot->disk_path) break;
        if(i) paths[count++]=path_get(slot->disk_path);
        params[i].development_drive=slot->disk_info.region==DISK_REGION_DEVELOPMENT;
        params[i].disk_type=slot->disk_info.disk_type;
        memcpy(params[i].bad_system_area_lbas,slot->disk_info.bad_system_area_lbas,sizeof(params[i].bad_system_area_lbas));
        memcpy(params[i].defect_tracks,slot->disk_info.defect_tracks,sizeof(params[i].defect_tracks));
    }

    switch (menu->load.disk_slots.primary.disk_info.region) {
        case DISK_REGION_DEVELOPMENT:
            path_push(path, "NDXJ0.n64");
            break;
        case DISK_REGION_JAPANESE:
            path_push(path, "NDDJ2.n64");
            break;
        case DISK_REGION_USA:
            path_push(path, "NDDE0.n64");
            break;
    }

    if (!file_exists(path_get(path))) {
        path_free(path);
        return CART_LOAD_ERR_64DD_IPL_NOT_FOUND;
    }

    menu->flashcart_err = flashcart_load_64dd_ipl(path_get(path), progress);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_64DD_IPL_LOAD_FAIL;
    }

    path_free(path);

    char *primary=path_get(menu->load.disk_slots.primary.disk_path);
    menu->flashcart_err=count ? flashcart_load_64dd_disks(primary,params,paths,count)
                              : flashcart_load_64dd_disk(primary,params);
    if (menu->flashcart_err != FLASHCART_OK) {
        return CART_LOAD_ERR_64DD_DISK_LOAD_FAIL;
    }

    return CART_LOAD_OK;
}

/**
 * @brief Load an emulator and its ROM.
 * 
 * @param menu Pointer to the menu structure.
 * @param emu_type The type of emulator to load.
 * @param progress Progress callback function.
 * @return cart_load_err_t Error code.
 */
cart_load_err_t cart_load_emulator (menu_t *menu, cart_load_emu_type_t emu_type, flashcart_progress_callback_t progress, flashcart_progress_callback_t save_progress) {
    path_t *path = path_init(menu->storage_prefix, EMU_LOCATION);

    flashcart_save_type_t save_type = FLASHCART_SAVE_TYPE_NONE;
    uint32_t emulated_rom_offset = 0x200000;
    uint32_t emulated_file_offset = 0;

    const char *emu_section = NULL;
    const char *default_rom_filename = NULL;

    switch (emu_type) {
        case CART_LOAD_EMU_TYPE_NES:
            emu_section = "nes";
            default_rom_filename = "neon64bu.rom";
            // Tested against Neon 64 v1.2, v0.3 and v2
            save_type = FLASHCART_SAVE_TYPE_SRAM_1MBIT;
            break;
        case CART_LOAD_EMU_TYPE_SNES:
            emu_section = "snes";
            default_rom_filename = "sodium64.z64";
            save_type = FLASHCART_SAVE_TYPE_SRAM_256KBIT;
            break;
        case CART_LOAD_EMU_TYPE_GAMEBOY:
            emu_section = "gb";
            default_rom_filename = "gb.v64";
            // TODO: Saves might be less problematic by using the FAKE type.
            save_type = FLASHCART_SAVE_TYPE_FLASHRAM_1MBIT; //FLASHCART_SAVE_TYPE_FLASHRAM_FAKE;
            break;
        case CART_LOAD_EMU_TYPE_GAMEBOY_COLOR:
            emu_section = "gbc";
            default_rom_filename = "gbc.v64";
            // TODO: Saves might be less problematic by using the FAKE type.
            save_type = FLASHCART_SAVE_TYPE_FLASHRAM_1MBIT; //FLASHCART_SAVE_TYPE_FLASHRAM_FAKE;
            break;
        case CART_LOAD_EMU_TYPE_SEGA_GENERIC_8BIT:
            emu_section = "sega8bit";
            default_rom_filename = "smsPlus64.z64";
            save_type = FLASHCART_SAVE_TYPE_NONE;
            break;
        case CART_LOAD_EMU_TYPE_FAIRCHILD_CHANNELF:
            emu_section = "channelf";
            default_rom_filename = "Press-F.z64";
            save_type = FLASHCART_SAVE_TYPE_NONE;
            break;
        case CART_LOAD_EMU_TYPE_SINCLAIR_ZXSPECTRUM:
            emu_section = "zxspectrum";
            default_rom_filename = "zx-spectrum.z64";
            save_type = FLASHCART_SAVE_TYPE_NONE;
            break;
        case CART_LOAD_EMU_TYPE_MICROSOFT_MSX:
            emu_section = "msx";
            default_rom_filename = "msx.z64";
            save_type = FLASHCART_SAVE_TYPE_NONE;
            break;
        case CART_LOAD_EMU_TYPE_DEV:
            emu_section = "dev";
            default_rom_filename = "dev_emu.z64";
            save_type = FLASHCART_SAVE_TYPE_NONE;
            break;
    }

    path_t *cfg_path=path_init(menu->storage_prefix,"/menu/emulators.ini");
    file_presence_t exists=file_presence(path_get(cfg_path));
    ini_t *cfg=NULL;
    if(exists==FILE_PRESENCE_PRESENT && file_get_size(path_get(cfg_path))<=8192)
        cfg=ini_load(path_get(cfg_path));
    path_free(cfg_path);
    uint32_t mode=save_type;
    if(!emu_section || (exists!=FILE_PRESENCE_ABSENT && (!cfg ||
        !emu_override(cfg,emu_section,&default_rom_filename,&mode,&emulated_rom_offset,__FLASHCART_SAVE_TYPE_END)))) {
        if(cfg) ini_free(cfg);
        path_free(path);
        return CART_LOAD_ERR_EMU_CONFIG;
    }
    save_type=(flashcart_save_type_t)mode;
    path_push(path,(char *)default_rom_filename);
    if(cfg) ini_free(cfg);

    if (!file_exists(path_get(path))) {
        path_free(path);
        return CART_LOAD_ERR_EMU_NOT_FOUND;
    }

    menu->flashcart_err = flashcart_load_rom(path_get(path), false, progress);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_EMU_LOAD_FAIL;
    }

    path_free(path);

    path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    switch (emu_type) {
        case CART_LOAD_EMU_TYPE_SNES:
            // NOTE: The emulator expects the header to be removed from the ROM being uploaded.
            emulated_file_offset = ((file_get_size(path_get(path)) & 0x3FF) == 0x200) ? 0x200 : 0;
            break;
        default:
            break;
    }

    menu->flashcart_err = flashcart_load_file(path_get(path), emulated_rom_offset, emulated_file_offset);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_EMU_ROM_LOAD_FAIL;
    }

    path_ext_replace(path, "sav");
    if (menu->settings.use_saves_folder) {
        if ((save_type != FLASHCART_SAVE_TYPE_NONE) && create_saves_subdirectory(path)) {
            path_free(path);
            return CART_LOAD_ERR_CREATE_SAVES_SUBDIR_FAIL;
        }
        path_push_subdir(path, SAVE_DIRECTORY_NAME);
    }

    menu->flashcart_err = flashcart_load_save(path_get(path), save_type, save_progress);
    if (menu->flashcart_err != FLASHCART_OK) {
        path_free(path);
        return CART_LOAD_ERR_SAVE_LOAD_FAIL;
    }

    path_free(path);

    return CART_LOAD_OK;
}
