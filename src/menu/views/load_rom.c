#include "menu/ui_language.h"
#include "../bookkeeping.h"
#include "../cart_load.h"
#include "../datel_codes.h"
#include "../sharp_labels.h"
#include "../rom_info.h"
#include "../sound.h"
#include "../ui_components/constants.h"
#include "boot/boot.h"
#include "utils/fs.h"
#include "views.h"
#include "hub.h"
#include "../ui_components/shelf.h"
#include "load_panel.h"
#include "../rumble.h"
#include <string.h>

/* Modal launch and inspector. No change to the gallery or audio paths. */
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC optimize ("Os")
#endif
static void draw_load_content(float progress); /* forward decl */

static bool ram_warning;
static bool show_extra_info_message = false;
static bool show_advanced_info_message = false;
static char *rom_filename = NULL;
static component_boxart_t *load_boxart = NULL;
static load_panel_t panel;

static void prepare_load_panel(menu_t *menu) {
    const rom_info_t *info=&menu->load.rom_info;
    char name[sizeof(info->title)+1]={0}, code[5]={0}, safe[8];
    memcpy(name,info->title,sizeof(info->title));
    for(int i=sizeof(info->title)-1;i>=0 && (!name[i] || name[i]==' ');--i) name[i]=0;
    hub_literal(panel.title,sizeof(panel.title),*name ? name : path_last_get(menu->load.rom_path));
    memcpy(code,info->game_code,4);
    hub_literal(safe,sizeof(safe),code);
    const char *region=shelf_region(info->destination_code);
    snprintf(panel.caption,sizeof(panel.caption),"%s%s%s",safe,*region && *safe ? "  /  ":"",region);
    launch_date(&panel,rtc_get_source()!=RTC_SOURCE_NONE && menu->current_time>=0 ?
        gmtime(&menu->current_time) : NULL);
    for(int i=0;i<4;i++) {
        panel.connected[i]=joypad_get_style(i)!=JOYPAD_STYLE_NONE;
        panel.accessory[i]=panel.connected[i]?joypad_get_accessory_type(i):JOYPAD_ACCESSORY_TYPE_NONE;
    }
}

static char *convert_error_message (rom_err_t err) {
    switch (err) {
        case ROM_ERR_LOAD_IO: return UI("I/O error during loading ROM information and/or options", "Error al leer los datos y ajustes de la ROM.");
        case ROM_ERR_SAVE_IO: return UI("I/O error during storing ROM options", "Error al guardar los ajustes de la ROM.");
        case ROM_ERR_NO_FILE: return UI("Couldn't open ROM file", "No se pudo abrir la ROM.");
        default: return UI("Unknown ROM info load error", "Error al leer los datos de la ROM.");
    }
}

static const char *format_rom_endianness (rom_endianness_t endianness) {
    switch (endianness) {
        case ENDIANNESS_BIG: return UI("Big (default)", "Big (por defecto)");
        case ENDIANNESS_LITTLE: return UI("Little (unsupported)", "Little (incompatible)");
        case ENDIANNESS_BYTE_SWAP: return UI("Byte swapped", "Bytes invertidos");
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_rom_media_type (rom_category_type_t media_type) {
    switch (media_type) {
        case N64_CART: return UI("Cartridge", "Cartucho");
        case N64_DISK: return UI("Disk", "Disco");
        case N64_CART_EXPANDABLE: return UI("Cartridge (Expandable)", "Cartucho ampliable");
        case N64_DISK_EXPANDABLE: return UI("Disk (Expandable)", "Disco ampliable");
        case N64_ALECK64: return "Aleck64";
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_rom_destination_market (rom_destination_type_t market_type) {
    // TODO: These are all assumptions and should be corrected if required.
    // From http://n64devkit.square7.ch/info/submission/pal/01-01.html
    switch (market_type) {
        case MARKET_JAPANESE_MULTI: return UI("Japanese & English", "Japonés e inglés"); // 1080 Snowboarding JPN
        case MARKET_BRAZILIAN: return UI("Brazilian (Portuguese)", "Portugués de Brasil");
        case MARKET_CHINESE: return UI("Chinese", "Chino");
        case MARKET_GERMAN: return UI("German", "Alemán");
        case MARKET_NORTH_AMERICA: return UI("American English", "Inglés de EE. UU.");
        case MARKET_FRENCH: return UI("French", "Francés");
        case MARKET_DUTCH: return UI("Dutch", "Neerlandés");
        case MARKET_ITALIAN: return UI("Italian", "Italiano");
        case MARKET_JAPANESE: return UI("Japanese", "Japonés");
        case MARKET_KOREAN: return UI("Korean", "Coreano");
        case MARKET_CANADIAN: return UI("Canadaian (English & French)", "Canadá (inglés y francés)");
        case MARKET_SPANISH: return UI("Spanish", "Español");
        case MARKET_AUSTRALIAN: return UI("Australian (English)", "Australia (inglés)");
        case MARKET_SCANDINAVIAN: return UI("Scandinavian", "Escandinavia");
        case MARKET_GATEWAY64_NTSC: return "LodgeNet/Gateway (NTSC)";
        case MARKET_GATEWAY64_PAL: return "LodgeNet/Gateway (PAL)";
        case MARKET_EUROPEAN_BASIC: return UI("PAL (includes English)", "PAL (incluye inglés)"); // Mostly EU but is used on some Australian ROMs
        case MARKET_OTHER_X: return UI("Regional (non specific)", "Regional (sin especificar)"); // FIXME: AUS HSV Racing ROM's and Asia Top Gear Rally use this so not only EUR
        case MARKET_OTHER_Y: return UI("European (non specific)", "Europa (sin especificar)");
        case MARKET_OTHER_Z: return UI("Regional (unknown)", "Región desconocida");
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_rom_save_type (rom_save_type_t save_type, bool supports_cpak) {
    switch (save_type) {
        case SAVE_TYPE_NONE: return supports_cpak ? "Controller PAK" : UI("None", "Ninguno");
        case SAVE_TYPE_EEPROM_4KBIT: return supports_cpak ?   "EEPROM 4kbit | Controller PAK" : "EEPROM 4kbit";
        case SAVE_TYPE_EEPROM_16KBIT: return supports_cpak ?  "EEPROM 16kbit | Controller PAK" : "EEPROM 16kbit";
        case SAVE_TYPE_SRAM_256KBIT: return supports_cpak ?   "SRAM 256kbit | Controller PAK" : "SRAM 256kbit";
        case SAVE_TYPE_SRAM_BANKED: return supports_cpak ?    UI("SRAM 768kbit / 3 banks | Controller PAK", "SRAM 768kbit / 3 bancos \x7c Controller PAK") : UI("SRAM 768kbit / 3 banks", "SRAM 768kbit / 3 bancos");
        case SAVE_TYPE_SRAM_1MBIT: return supports_cpak ?     "SRAM 1Mbit | Controller PAK" : "SRAM 1Mbit";
        case SAVE_TYPE_FLASHRAM_1MBIT: return supports_cpak ? "FlashRAM 1Mbit | Controller PAK" : "FlashRAM 1Mbit";
        case SAVE_TYPE_FLASHRAM_PKST2: return supports_cpak ? "FlashRAM (Pokemon Stadium 2) | Controller PAK" : "FlashRAM (Pokemon Stadium 2)";
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_rom_tv_type (rom_tv_type_t tv_type) {
    switch (tv_type) {
        case ROM_TV_TYPE_PAL: return "PAL";
        case ROM_TV_TYPE_NTSC: return "NTSC";
        case ROM_TV_TYPE_MPAL: return "MPAL";
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_rom_expansion_pak_info (rom_expansion_pak_t expansion_pak_info) {
    switch (expansion_pak_info) {
        case EXPANSION_PAK_REQUIRED: return UI("Required", "Obligatorio");
        case EXPANSION_PAK_RECOMMENDED: return UI("Recommended", "Recomendado");
        case EXPANSION_PAK_SUGGESTED: return UI("Suggested", "Sugerido");
        case EXPANSION_PAK_FAULTY: return UI("May require ROM patch", "Puede necesitar parche");
        default: return UI("Not required", "Opcional");
    }
}

static const char *format_rom_pak_feature_info (bool pak_feature_info) {
    if (pak_feature_info) {
        return UI("Supported", "Compatible");
    } else {
        return UI("Not used", "Sin uso");
    }
}

static const char *format_cic_type (rom_cic_type_t cic_type) {
    switch (cic_type) {
        case ROM_CIC_TYPE_5101: return "5101";
        case ROM_CIC_TYPE_5167: return "5167";
        case ROM_CIC_TYPE_6101: return "6101";
        case ROM_CIC_TYPE_7102: return "7102";
        case ROM_CIC_TYPE_x102: return "6102 / 7101";
        case ROM_CIC_TYPE_x103: return "6103 / 7103";
        case ROM_CIC_TYPE_x105: return "6105 / 7105";
        case ROM_CIC_TYPE_x106: return "6106 / 7106";
        case ROM_CIC_TYPE_8301: return "8301";
        case ROM_CIC_TYPE_8302: return "8302";
        case ROM_CIC_TYPE_8303: return "8303";
        case ROM_CIC_TYPE_8401: return "8401";
        case ROM_CIC_TYPE_8501: return "8501";
        default: return UI("Unknown", "Desconocido");
    }
}

static const char *format_age_rating (uint32_t age_rating) {
    if (age_rating >= 18) {
        return UI("Adults Only", "Solo adultos");
    }
    else if (age_rating >= 17) {
        return UI("Mature", "Mayores de 17");
    }
    else if (age_rating >= 13) {
        return UI("Teen", "Adolescentes");
    }
    else if (age_rating >= 10) {
        return UI("Everyone 10+", "Mayores de 10");
    }
    else if (age_rating > 0) {
        return UI("Everyone", "Todos los públicos");
    }
    else if (age_rating == 0) {
        return UI("None", "Ninguno");
    }
    else {
        return UI("Unknown", "Desconocido");
    }
}

static inline const char *format_boolean_type (bool bool_value) {
    return bool_value ? UI("On", "Sí") : UI("Off", "No");
}

static void set_cic_type (menu_t *menu, void *arg) {
    rom_cic_type_t cic_type = (rom_cic_type_t) (arg);
    rom_err_t err = rom_config_override_cic_type(menu->load.rom_path, &menu->load.rom_info, cic_type);
    if (err != ROM_OK) {
        menu_show_error(menu, convert_error_message(err));
    }
    menu->browser.reload = true;
}

static void set_save_type (menu_t *menu, void *arg) {
    rom_save_type_t save_type = (rom_save_type_t) (arg);
    rom_err_t err = rom_config_override_save_type(menu->load.rom_path, &menu->load.rom_info, save_type);
    if (err != ROM_OK) {
        menu_show_error(menu, convert_error_message(err));
    }
    menu->browser.reload = true;
}

static void set_tv_type (menu_t *menu, void *arg) {
    rom_tv_type_t tv_type = (rom_tv_type_t) (arg);
    rom_err_t err = rom_config_override_tv_type(menu->load.rom_path, &menu->load.rom_info, tv_type);
    if (err != ROM_OK) {
        menu_show_error(menu, convert_error_message(err));
    }
    menu->browser.reload = true;
}
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
static void set_autoload_type (menu_t *menu, void *arg) {
    free(menu->settings.rom_autoload_path);
    menu->settings.rom_autoload_path = strdup(strip_fs_prefix(path_get(menu->browser.directory)));
    free(menu->settings.rom_autoload_filename);
    menu->settings.rom_autoload_filename = strdup(menu->browser.entry->name);
    // FIXME: add a confirmation box here! (press start on reboot)
    menu->settings.rom_autoload_enabled = true;
    settings_save(&menu->settings);
    menu->browser.reload = true;
}
#endif

static void set_cheat_option(menu_t *menu, void *arg) {
    debugf("Load Rom: setting cheat option to %d\n", (int)arg);
    if (!is_memory_expanded()) {
        // If the Expansion pak is not installed, we cannot use cheats, and force it to off (just incase).
        rom_config_setting_set_cheats(menu->load.rom_path, &menu->load.rom_info, false);
        menu->browser.reload = true;
    }
    else {
        bool enabled = (bool)arg;
        rom_config_setting_set_cheats(menu->load.rom_path, &menu->load.rom_info, enabled);
        menu->browser.reload = true;
    }
}

#ifdef FEATURE_PATCHER_GUI_ENABLED
static void set_patcher_option(menu_t *menu, void *arg) {
    bool enabled = (bool)arg;
    rom_config_setting_set_patches(menu->load.rom_path, &menu->load.rom_info, enabled);
    menu->browser.reload = true;
}
#endif

static component_context_menu_t set_cic_type_context_menu = { .list = {
    {.text = "Automatic", .text_es = "Automático", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_AUTOMATIC) },
    {.text = "CIC-6101", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_6101) },
    {.text = "CIC-7102", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_7102) },
    {.text = "CIC-6102 / CIC-7101", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_x102) },
    {.text = "CIC-6103 / CIC-7103", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_x103) },
    {.text = "CIC-6105 / CIC-7105", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_x105) },
    {.text = "CIC-6106 / CIC-7106", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_x106) },
    {.text = "Aleck64 CIC-5101", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_5101) },
    {.text = "64DD ROM conversion CIC-5167", .text_es = "Conversión de ROM 64DD CIC-5167", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_5167) },
    {.text = "NDDJ0 64DD IPL", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_8301) },
    {.text = "NDDJ1 64DD IPL", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_8302) },
    {.text = "NDDJ2 64DD IPL", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_8303) },
    {.text = "NDXJ0 64DD IPL", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_8401) },
    {.text = "NDDE0 64DD IPL", .action = set_cic_type, .arg = (void *) (ROM_CIC_TYPE_8501) },
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

static component_context_menu_t set_save_type_context_menu = { .list = {
    { .text = "Automatic", .text_es = "Automático", .action = set_save_type, .arg = (void *) (SAVE_TYPE_AUTOMATIC) },
    { .text = "None", .text_es = "Ninguno", .action = set_save_type, .arg = (void *) (SAVE_TYPE_NONE) },
    { .text = "EEPROM 4kbit", .action = set_save_type, .arg = (void *) (SAVE_TYPE_EEPROM_4KBIT) },
    { .text = "EEPROM 16kbit", .action = set_save_type, .arg = (void *) (SAVE_TYPE_EEPROM_16KBIT) },
    { .text = "SRAM 256kbit", .action = set_save_type, .arg = (void *) (SAVE_TYPE_SRAM_256KBIT) },
    { .text = "SRAM 768kbit / 3 banks", .text_es = "SRAM 768kbit / 3 bancos", .action = set_save_type, .arg = (void *) (SAVE_TYPE_SRAM_BANKED) },
    { .text = "SRAM 1Mbit", .action = set_save_type, .arg = (void *) (SAVE_TYPE_SRAM_1MBIT) },
    { .text = "FlashRAM 1Mbit", .action = set_save_type, .arg = (void *) (SAVE_TYPE_FLASHRAM_1MBIT) },
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

static component_context_menu_t set_tv_type_context_menu = { .list = {
    { .text = "Automatic", .text_es = "Automático", .action = set_tv_type, .arg = (void *) (ROM_TV_TYPE_AUTOMATIC) },
    { .text = "PAL", .action = set_tv_type, .arg = (void *) (ROM_TV_TYPE_PAL) },
    { .text = "NTSC", .action = set_tv_type, .arg = (void *) (ROM_TV_TYPE_NTSC) },
    { .text = "MPAL", .action = set_tv_type, .arg = (void *) (ROM_TV_TYPE_MPAL) },
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

static component_context_menu_t set_cheat_options_menu = { .list = {
    { .text = "Enable", .text_es = "Activar", .action = set_cheat_option, .arg = (void *) (true)},
    { .text = "Disable", .text_es = "Desactivar", .action = set_cheat_option, .arg = (void *) (false)},
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

#ifdef FEATURE_PATCHER_GUI_ENABLED
static component_context_menu_t set_patcher_options_menu = { .list = {
    { .text = "Enable", .text_es = "Activar", .action = set_patcher_option, .arg = (void *) (true)},
    { .text = "Disable", .text_es = "Desactivar", .action = set_patcher_option, .arg = (void *) (false)},
    COMPONENT_CONTEXT_MENU_LIST_END,
}};
#endif

static void set_menu_next_mode (menu_t *menu, void *arg) {
    menu_mode_t next_mode = (menu_mode_t) (arg);
    menu->next_mode = next_mode;
}

/* "Advanced options" — the legacy ROM option popup, now a submenu of Game settings. */
static char ram_label[64]="RDRAM";
static void change_ram_option(menu_t *menu, void *arg) {
    rom_info_t *info=&menu->load.rom_info;
    if(rom_config_setting_set_clear_rdram(menu->load.rom_path,info,
        !info->settings.clear_rdram_enabled)!=ROM_OK) sound_play_effect(SFX_ERROR);
}
static component_context_menu_t options_context_menu = { .list = {
    { .text = "Set CIC Type", .text_es = "Elegir CIC", .submenu = &set_cic_type_context_menu },
    { .text = "Set Save Type", .text_es = "Tipo de guardado", .submenu = &set_save_type_context_menu },
    { .text = "Set TV Type", .text_es = "Tipo de TV", .submenu = &set_tv_type_context_menu },
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    { .text = "Set ROM to autoload", .text_es = "Iniciar ROM al encender", .action = set_autoload_type },
#endif
    { .text = ram_label, .action = change_ram_option },
    { .text = "Use Cheats", .text_es = "Usar trucos", .submenu = &set_cheat_options_menu },
    { .text = "Datel Code Editor", .text_es = "Editor de códigos Datel", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_DATEL_CODE_EDITOR) },
#ifdef FEATURE_PATCHER_GUI_ENABLED
    { .text = "Use Patches", .text_es = "Usar parches", .submenu = &set_patcher_options_menu },
#endif
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

/* ---- Game settings menu (replaces the legacy detailed ROM view) ---- */
static void gs_show_advanced_info (menu_t *menu, void *arg);
static void gs_show_extra_info (menu_t *menu, void *arg);

/* Row labels carry the current value; the buffers are updated in place, so the
   menu's .text pointers (set to these buffers) never need reassigning. */
static char gs_save_label[64]     = "Save Type";
static char gs_tv_label[48]       = "TV region";
static char gs_exp_label[48]      = "Expansion PAK";
static char gs_rumble_label[40]   = "Rumble PAK";
static char gs_transfer_label[40] = "Transfer PAK";
static char gs_cheats_label[40]   = "Datel Cheats";
static char gs_sharp_label[60] = "Game sharpness";
static void gs_change_sharpness(menu_t *menu,void *arg) {
    (void)arg;
    rom_info_t *info=&menu->load.rom_info;
    int id=rom_sharp_status(info);
    if(id<0) return;
    int next=sharp_cycle(info->settings.sharpness,1,true);
    if(rom_sharp_save(menu->load.rom_path,id,next)==ROM_OK) info->settings.sharpness=next;
    else sound_play_effect(SFX_ERROR);
}

static void leave_view(menu_t *);
#include "session_ui.inc"

static component_context_menu_t game_settings_context_menu = { .list = {
    { .text = gs_save_label,      .submenu = &set_save_type_context_menu },
    { .text = gs_tv_label,        .submenu = &set_tv_type_context_menu },
    { .text = gs_exp_label },                                  /* read-only info */
    { .text = gs_rumble_label },                               /* read-only info */
    { .text = gs_transfer_label },                             /* read-only info */
    { .text = gs_cheats_label,    .submenu = &set_cheat_options_menu },
    { .text=SX_LABEL_EN, .text_es=SX_LABEL_ES, .action=sx_open },
    { .text = "Advanced options", .text_es = "Opciones avanzadas", .submenu = &options_context_menu },
    { .text = "Advanced Info", .text_es = "Información avanzada",    .action = gs_show_advanced_info },
    { .text = "Extra ROM Info", .text_es = "Más datos de la ROM",   .action = gs_show_extra_info },
    /* Keep last so unsupported revisions need no row or empty separator. */
    { .text = gs_sharp_label, .action = gs_change_sharpness },
    COMPONENT_CONTEXT_MENU_LIST_END,
}};

/* Remembered top-level row so re-showing the menu (after a leaf action or an
   info box) lands back where the user was. */
static int gs_saved_row = 0;

static void gs_show_advanced_info (menu_t *menu, void *arg) {
    gs_saved_row = game_settings_context_menu.row_selected;
    show_advanced_info_message = true;
}

static void gs_show_extra_info (menu_t *menu, void *arg) {
    gs_saved_row = game_settings_context_menu.row_selected;
    show_extra_info_message = true;
}

static void refresh_game_settings_labels (menu_t *menu) {
    const rom_info_t *info=&menu->load.rom_info;
    snprintf(ram_label,sizeof(ram_label),UI("Clear RDRAM at boot: %s","Limpiar RDRAM al iniciar: %s"),
        info->settings.clear_rdram_enabled ? UI("Yes","Sí") : "No");
    snprintf(gs_sharp_label,sizeof(gs_sharp_label),UI("Sharpness: %s","Nitidez: %s"),
        sharp_label(rom_sharp_status(info),info->settings.sharpness));
    snprintf(gs_save_label, sizeof(gs_save_label), UI("Save Type: %s", "Guardado: %s"),
        format_rom_save_type(rom_info_get_save_type(&menu->load.rom_info), menu->load.rom_info.features.controller_pak));
    snprintf(gs_tv_label, sizeof(gs_tv_label), UI("TV region: %s", "Región de TV: %s"),
        format_rom_tv_type(rom_info_get_tv_type(&menu->load.rom_info)));
    snprintf(gs_exp_label, sizeof(gs_exp_label), "Expansion PAK: %s",
        format_rom_expansion_pak_info(menu->load.rom_info.features.expansion_pak));
    snprintf(gs_rumble_label, sizeof(gs_rumble_label), "Rumble PAK: %s",
        format_rom_pak_feature_info(menu->load.rom_info.features.rumble_pak));
    snprintf(gs_transfer_label, sizeof(gs_transfer_label), "Transfer PAK: %s",
        format_rom_pak_feature_info(menu->load.rom_info.features.transfer_pak));
    snprintf(gs_cheats_label, sizeof(gs_cheats_label), UI("Datel Cheats: %s", "Trucos Datel: %s"),
        format_boolean_type(menu->load.rom_info.settings.cheats_enabled));
}

/* Where a launch came from — used so a load error returns there, not always Files. */
static menu_mode_t launch_origin_mode (menu_t *menu) {
    if (menu->load.from_grid)             return MENU_MODE_GAMES_GRID;
    if (menu->load.load_favorite_id >= 0) return MENU_MODE_GAMES_GRID;
    if (menu->load.load_history_id >= 0)  return MENU_MODE_HISTORY;
    return MENU_MODE_BROWSER;
}

static void leave_view (menu_t *menu) {
    sound_play_effect(SFX_EXIT);
    menu->load.from_grid = false;
    if (menu->load.load_return_mode != 0) {
        menu->next_mode = menu->load.load_return_mode;
        menu->load.load_return_mode = 0;
    } else if (menu->load.load_favorite_id >= 0) {
        menu->next_mode = MENU_MODE_GAMES_GRID;
    } else if (menu->load.load_history_id >= 0) {
        menu->next_mode = MENU_MODE_HISTORY;
    } else {
        menu->next_mode = MENU_MODE_BROWSER;
    }
}

/* Shortcuts use exactly the same ROM loader and validation callbacks as
   advanced settings. Never carry a requested page into a later game. */
static hub_cmd_t requested_option;
static bool direct_option;
void view_load_rom_option(hub_cmd_t command) { requested_option=command; }
static void process (menu_t *menu) {
    if(sx_screen){sx_input(menu);return;}
    if(direct_option && (menu->actions.back || menu->actions.options ||
       game_settings_context_menu.row_selected<0)) {
        if(menu->actions.options) view_grid_from_browser(0);
        direct_option=false;
        leave_view(menu);
        return;
    }
    /* Info overlays are modal: any of these buttons dismisses and reopens the menu. */
    if (show_extra_info_message || show_advanced_info_message) {
        if (menu->actions.back || menu->actions.enter || menu->actions.settings || menu->actions.lz_context) {
            show_extra_info_message = false;
            show_advanced_info_message = false;
            ui_components_context_menu_show(&game_settings_context_menu);
            game_settings_context_menu.row_selected = gs_saved_row;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    /* A leaf action (setting change) closes the menu — reopen it so this view
       persists, refreshing the value labels. Launch is the one exception. */
    if (game_settings_context_menu.row_selected < 0) {
        if (menu->load_pending.rom_file) {
            return;
        }
        refresh_game_settings_labels(menu);
        ui_components_context_menu_show(&game_settings_context_menu);
        game_settings_context_menu.row_selected = gs_saved_row;
        return;
    }

    /* B at the top level leaves the view; deeper, let it pop submenus normally. */
    if (menu->actions.back && game_settings_context_menu.submenu == NULL) {
        leave_view(menu);
        return;
    }

    /* Remember the top-level row before navigating, for post-action re-show. */
    gs_saved_row = game_settings_context_menu.row_selected;

    ui_components_context_menu_process(menu, &game_settings_context_menu);
}

static void prepare_boot_codes(menu_t *menu){
    /* Preserve manual lists exactly. Automatic entries are temporary:
     * they never touch the editor or its files, and never run on 4 MiB. */
    *menu->boot_params=(boot_params_t){0};
    sharp_launch=SHARP_ORIGINAL;
    if(is_memory_expanded()) {
        uint32_t tmp[MAX_CHEAT_CODE_ARRAYLIST_SIZE];
        _Static_assert(SHARP_WORDS<=MAX_CHEAT_CODE_ARRAYLIST_SIZE,"Datel list budget");
        const rom_info_t *info=&menu->load.rom_info;
        size_t count=info->settings.cheats_enabled
            ? generate_enabled_cheats_array(get_cheat_codes(),tmp)
            : sharp_build(tmp,MAX_CHEAT_CODE_ARRAYLIST_SIZE,rom_sharp_status(info),
                          info->settings.sharpness,menu->settings.game_sharpness,true,
                          info->settings.patches_enabled);
        if(count>2 && count<=MAX_CHEAT_CODE_ARRAYLIST_SIZE) {
            uint32_t *list=malloc(count*sizeof(*list));
            if(list) {
                memcpy(list,tmp,count*sizeof(*list));
                menu->boot_params->cheat_list=list;
                if(!info->settings.cheats_enabled)sharp_launch=info->settings.sharpness==SHARP_INHERIT
                    ? sharp_global(menu->settings.game_sharpness):info->settings.sharpness;
            }
        }
    }
}

static void draw (menu_t *menu, surface_t *d) {
    rdpq_attach(d, NULL);

    if (ram_warning) {
        ui_components_background_draw();
        ui_components_messagebox_draw(UI("This game requires an Expansion Pak (8 MB).\nOnly 4 MB detected. It may not start.\n\nA: Continue anyway     B: Cancel",
            "Este juego requiere Expansion Pak (8 MB).\nSolo hay 4 MB. Podría no arrancar.\n\nA: Continuar     B: Cancelar"));
        rdpq_detach_show();
        return;
    }
    if (menu->load_pending.rom_file) {
        prepare_boot_codes(menu);
        prepare_load_panel(menu);
        draw_load_content(0.0f);
        rdpq_detach_show();
        return;
    }

    /* Use the grid backdrop when opened from the grid — and also on the exit frame
       (next_mode set to the grid), so closing doesn't flash a black background. */
    if (menu->load.from_grid || menu->next_mode == MENU_MODE_GAMES_GRID) {
        view_games_grid_draw_background(menu, d);
    } else {
        ui_components_background_draw();
    }

    if(sx_screen){sx_draw(menu);rdpq_detach_show();return;}
    ui_components_context_menu_draw(&game_settings_context_menu);

    if (show_extra_info_message) {
        /* Format into a buffer, then neutralise rdpq inline-escape introducers ('$'=font,
           '^'=style) — a ROM title / author / website / license carrying one crashes
           rdpq_paragraph_build ("invalid font id"). Drawn as a literal so no field re-escapes. */
        char info[1024];
        snprintf(info, sizeof info,
            UI(
               "EXTRA ROM INFO\n"
            "\n"
            "Title: %.20s\n"
            "Age Rating: %s\n"
            "Release Date: %s\n"
            "Author: %s\n"
            "Website: %s\n"
            "License: %s\n"
            "Game code: %c%c%c%c\n"
            "Media type: %s\n"
            "Variant: %s\n"
            "Version: %hhu\n"
            "CIC: %s\n\n\n"
            "Press B to return.\n",
               "DATOS DE LA ROM\n"
            "\n"
            "Título: %.20s\n"
            "Clasificación: %s\n"
            "Lanzamiento: %s\n"
            "Autor: %s\n"
            "Sitio web: %s\n"
            "Licencia: %s\n"
            "Código: %c%c%c%c\n"
            "Soporte: %s\n"
            "Variante: %s\n"
            "Versión: %hhu\n"
            "CIC: %s\n\n\n"
            "Pulsa B para volver.\n"),
            menu->load.rom_info.title,
            format_age_rating(menu->load.rom_info.meta.age_rating),
            menu->load.rom_info.meta.release_date,
            menu->load.rom_info.meta.author,
            menu->load.rom_info.meta.website,
            menu->load.rom_info.meta.osi_license,
            menu->load.rom_info.game_code[0], menu->load.rom_info.game_code[1], menu->load.rom_info.game_code[2], menu->load.rom_info.game_code[3],
            format_rom_media_type(menu->load.rom_info.category_code),
            format_rom_destination_market(menu->load.rom_info.destination_code),
            menu->load.rom_info.version,
            format_cic_type(rom_info_get_cic_type(&menu->load.rom_info))
        );
        for (char *p = info; *p; p++) if (*p == '$' || *p == '^') *p = ' ';
        ui_components_messagebox_draw("%s", info);
    }

    if (show_advanced_info_message) {
        ui_components_messagebox_draw(
            UI(
               "ADVANCED ROM INFO\n"
            "\n"
            "Boot address: 0x%08lX\n"
            "SDK version: %.1f%c\n"
            "Clock Rate: %.2fMHz\n"
            "Check code: 0x%016llX\n"
            "Endianness: %s\n\n\n"
            "Press B to return.\n",
               "INFORMACIÓN AVANZADA\n"
            "\n"
            "Dirección de inicio: 0x%08lX\n"
            "Versión del SDK: %.1f%c\n"
            "Frecuencia: %.2f MHz\n"
            "Verificación: 0x%016llX\n"
            "Orden de bytes: %s\n\n\n"
            "Pulsa B para volver.\n"),
            menu->load.rom_info.boot_address,
            (menu->load.rom_info.libultra.version / 10.0f), menu->load.rom_info.libultra.revision,
            menu->load.rom_info.clock_rate,
            menu->load.rom_info.check_code,
            format_rom_endianness(menu->load.rom_info.endianness)
        );
    }

    rdpq_detach_show();
}

static bool creating_save;
static void draw_progress (float progress) {
    surface_t *d = (progress >= 1.0f) ? display_get() : display_try_get();

    if (d) {
        rdpq_attach(d, NULL);
        draw_load_content(progress);
        rdpq_detach_show();
    }
}

static void save_progress(float f) {
    creating_save=true;
    draw_progress(f);
    creating_save=false;
}
static void session_error(menu_t *menu, void *mod, uint32_t *codes, const char *why){
    snprintf(sx_error_message,sizeof(sx_error_message),"%s",why);
    if(mod)dlclose(mod);
    free(codes);
    *menu->boot_params=(boot_params_t){0};
    menu->error_return_mode=launch_origin_mode(menu);
    menu_show_error(menu,sx_error_message);
}

static void load (menu_t *menu) {
    void *mod=NULL;
    bool (*arm)(menu_t *,void (*)(float))=NULL;
    uint32_t *codes=menu->boot_params->cheat_list;
    if(is_memory_expanded()&&sx_active(menu->load.rom_info.settings.session)){
        if(strcmp(menu->storage_prefix,"sd:/") || !(mod=session_open())){
            session_error(menu,mod,codes,UI("Session unavailable. Check RAM and SC64.","Sesión no disponible. Revisa memoria y SC64."));return;
        }
        const char *(*check)(menu_t *,bool)=dlsym(mod,"lnr_ss_check");
        arm=dlsym(mod,"lnr_ss_arm");
        const char *why=(check&&arm)?check(menu,codes!=NULL):UI("Session module error.","Error en el módulo de sesión.");
        if(why){session_error(menu,mod,codes,why);return;}
    }
    rumble_launch();
    debugf("Load ROM: load function called\n");
    cart_load_err_t err;
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    if (!menu->settings.loading_progress_bar_enabled) {
        err = cart_load_n64_rom_and_save(menu, NULL, NULL);
    } else  {
        err = cart_load_n64_rom_and_save(menu, draw_progress, save_progress);
    }
#else
    err = cart_load_n64_rom_and_save(menu, draw_progress, save_progress);
#endif

    if (err != CART_LOAD_OK) {
        /* Return to wherever the launch came from (grid/history), not always Files. */
        session_error(menu,mod,codes,cart_load_convert_error_message(err));
        return;
    }

    if(arm){
        view_grid_files_changed(menu);  // close any incremental scan before a directory move
        state_progress=true;
        draw_progress(0);
        bool ok=arm(menu,draw_progress);
        state_progress=false;
        if(!ok){
            session_error(menu,mod,codes,UI("Cannot prepare the session. Check free space and settings.",
               "Error al preparar la sesión. Revisa espacio y ajustes."));return;
        }
    }
    bookkeeping_history_add(&menu->bookkeeping, menu->load.rom_path, NULL, BOOKKEEPING_TYPE_ROM);

    menu->next_mode = MENU_MODE_BOOT;

    menu->boot_params->clear_rdram = menu->load.rom_info.settings.clear_rdram_enabled;
    menu->boot_params->device_type = BOOT_DEVICE_TYPE_ROM;
    menu->boot_params->detect_cic_seed = rom_info_get_cic_seed(&menu->load.rom_info, &menu->boot_params->cic_seed);
    switch (rom_info_get_tv_type(&menu->load.rom_info)) {
        case ROM_TV_TYPE_PAL: menu->boot_params->tv_type = BOOT_TV_TYPE_PAL; break;
        case ROM_TV_TYPE_NTSC: menu->boot_params->tv_type = BOOT_TV_TYPE_NTSC; break;
        case ROM_TV_TYPE_MPAL: menu->boot_params->tv_type = BOOT_TV_TYPE_MPAL; break;
        default: menu->boot_params->tv_type = BOOT_TV_TYPE_PASSTHROUGH; break;
    }


}

/* Both gallery and Files reuse the decoded surface. No new framebuffer,
 * gallery redraw, ROM metadata scan or controller poll in the progress callback. */
static void draw_load_content (float progress) {
    const int x=DISPLAY_CENTER_X-320,y=DISPLAY_CENTER_Y-240;
    const int img_x0=x+49,img_y0=y+143,img_w=224,img_h=196;
    const int img_x1=img_x0+img_w,img_y1=img_y0+img_h;
    const int bar_x0=x+60,bar_y0=y+398,bar_w=520,bar_x1=bar_x0+bar_w,bar_y1=bar_y0+12;
    if(!(progress>=0.0f)) progress=0.0f;
    if(progress>1.0f) progress=1.0f;
    const color_t cyan=RGBA32(109,217,255,255),line=RGBA32(52,71,99,255);
    const color_t dim=RGBA32(75,93,113,255),yellow=RGBA32(255,215,59,255);
    ui_components_box_draw(0,0,640,480,RGBA32(0,0,0,255));
    ui_components_dialog_draw(568,394);
    ui_components_box_draw(x+36,y+43,x+604,y+437,RGBA32(10,16,27,255));
    if(panel.date[0]) {
        shelf_label(x+50,y+70,540,ALIGN_CENTER,STL_BLUE,panel.date);
        ui_components_box_draw(x+58,y+93,x+582,y+95,line);
    }
    shelf_label(x+50,y+(panel.date[0]?117:92),540,ALIGN_CENTER,STL_YELLOW,panel.title);
    ui_components_box_draw(x+279,y+143,x+281,y+360,line);
    shelf_label(img_x0,y+351,img_w,ALIGN_CENTER,STL_GRAY,panel.caption);
    for(int i=0;i<4;i++) {
        int cy=y+166+i*55;
        bool on=panel.connected[i];
        int type=panel.accessory[i];
        bool rumble=on && type==JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK;
        bool memory=on && type==JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK;
        const char *ports[]={"P1","P2","P3","P4"};
        color_t bg=on?RGBA32(22,37,60,255):RGBA32(16,23,33,255);
        ui_components_box_draw(x+295,cy-22,x+582,cy+22,bg);
        ui_components_box_draw(x+295,cy-22,x+298,cy+22,on?cyan:dim);
        shelf_icon(GL_PAD,x+307,cy-8,on?cyan:dim);
        shelf_label(x+333,cy,34,ALIGN_LEFT,on?STL_DEFAULT:STL_GRAY,ports[i]);
        if(rumble || memory) shelf_icon(rumble?GL_RUMBLE:GL_MEMORY,x+370,cy-8,rumble?yellow:cyan);
        shelf_label(x+397,cy,181,ALIGN_LEFT,!on?STL_GRAY:rumble?STL_YELLOW:memory?STL_BLUE:STL_DEFAULT,
            launch_accessory(on,type));
    }
    ui_components_box_draw(x+58,y+366,x+582,y+368,line);
    char percent[12];
    snprintf(percent,sizeof(percent),"%d %%",(int)(progress*100));
    shelf_label(x+59,y+383,210,ALIGN_LEFT,STL_DEFAULT,state_progress?UI("Preparing session","Preparando sesión"):creating_save ? UI("Creating save file","Creando partida") : UI("Loading game","Cargando juego"));
    /* The mode is set only after allocating and copying the automatic list. */
    if(sharp_launch>SHARP_ORIGINAL) {
        ui_components_box_draw(x+278,y+371,x+498,y+395,RGBA32(13,54,49,255));
        ui_components_box_draw(x+278,y+371,x+281,y+395,RGBA32(57,229,169,255));
        shelf_label(x+283,y+383,211,ALIGN_CENTER,STL_GREEN,sharp_launch==SHARP_MAXIMUM?
            UI("Maximum sharpness","Nitidez máxima"):UI("Enhanced sharpness","Nitidez mejorada"));
    }
    shelf_label(x+502,y+383,80,ALIGN_RIGHT,STL_YELLOW,percent);

    /* Image area: blit the real boxart when we have a sane surface; otherwise show
       the cart placeholder (same as the grid/inspect). The dimension guard rejects a
       corrupt surface that would otherwise assert in TMEM ("rectangle too big").
       No opaque backdrop is drawn, so transparent art (cart/logo) shows the screen/
       dialog behind it rather than a grey block. */
    surface_t *img = (load_boxart && !load_boxart->loading) ? load_boxart->image : NULL;
    bool img_ok = img && img->width > 0 && img->height > 0
                      && img->width <= 1024 && img->height <= 1024;
    if (img_ok) {
        float sx = (float)img_w / img->width;
        float sy = (float)img_h / img->height;
        float scale = sx < sy ? sx : sy;
        int dw = (int)(img->width  * scale);
        int dh = (int)(img->height * scale);
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        /* Alpha-BLEND (not alpha-compare): partial-alpha (anti-aliased) logo/art edges rendered
           opaque under alphacompare(1) -> coloured halo. Blending composites them smoothly;
           fully transparent texels still contribute nothing (no green). Matches the placeholder. */
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_tex_blit(img,
            img_x0 + (img_w - dw) / 2,
            img_y0 + (img_h - dh) / 2,
            &(rdpq_blitparms_t){ .scale_x = scale, .scale_y = scale });
        rdpq_mode_pop();
    } else {
        ui_components_cart_placeholder_draw(img_x0, img_y0, img_x1, img_y1);
    }

    /* Progress bar: dark background then rainbow fill */
    rdpq_mode_push();
    rdpq_set_mode_fill(RGBA32(0x08, 0x08, 0x08, 0xFF));
    rdpq_fill_rectangle(bar_x0, bar_y0, bar_x1, bar_y1);
    rdpq_mode_pop();

    int W = bar_w;
    int filled_px = (int)(progress * W);
    int N = W / 4;
    if (N > 96) N = 96;
    if (N < 1)  N = 1;
    for (int i = 0; i < N; i++) {
        int sx0 = bar_x0 + W * i / N;
        int sx1 = bar_x0 + W * (i + 1) / N;
        int sc  = (sx0 + sx1) / 2 - bar_x0;
        uint8_t hue = (uint8_t)(255 * i / N);
        uint8_t bri = (sc < filled_px) ? 220 : 28;
        color_t c = ui_components_rainbow_color(hue, bri);
        rdpq_mode_push();
        rdpq_set_mode_fill(c);
        rdpq_fill_rectangle(sx0, bar_y0, sx1, bar_y1);
        rdpq_mode_pop();
    }

    /* Small rim around the bar, matching the folder-fav / favorite-import progress bars. */
    ui_components_border_draw(bar_x0 - 1, bar_y0 - 1, bar_x1 + 1, bar_y1 + 1);
}

static void deinit (void) {
    ui_components_boxart_free(load_boxart);
    load_boxart = NULL;
}


void view_load_rom_init (menu_t *menu) {
    menu->load.resume=menu->load_pending.launch_rom?menu->load_pending.resume:(resume_request_t){0};
    menu->load_pending.resume=(resume_request_t){0};
    ram_warning=false;
    sx_screen=sx_direct=state_progress=false;
    hub_cmd_t shortcut=requested_option;
    requested_option=HC_NONE;
    direct_option=false;

    /* Resolve the ROM path from whichever source the caller set. History / favorite / library /
       browser launches each replace any previous rom_path. A caller that pre-set rom_path with
       NONE of those sources (the ROM-boot countdown) keeps its path unchanged -- the old code's
       unconditional `browser.entry->name` deref would crash in that case.

       library_rom_path MUST be checked before browser.entry: browser.entry is never reset to
       NULL on leaving the browser view, and pinning a library folder requires having visited the
       browser at least once, so browser.entry is essentially always non-NULL by the time a
       library ROM is launched -- checking it first would silently clobber a correctly-set
       library_rom_path with a stale, unrelated browser path. */
    if (menu->load.load_history_id != -1) {
        if (menu->load.rom_path) { rom_info_free_meta(&menu->load.rom_info); path_free(menu->load.rom_path); }
        menu->load.rom_path = path_clone(menu->bookkeeping.history_items[menu->load.load_history_id].primary_path);
    } else if (menu->load.load_favorite_id != -1) {
        if (menu->load.rom_path) { rom_info_free_meta(&menu->load.rom_info); path_free(menu->load.rom_path); }
        menu->load.rom_path = path_clone(menu->bookkeeping.favorite_items[menu->load.load_favorite_id].primary_path);
    } else if (menu->load.library_rom_path) {
        if (menu->load.rom_path) { rom_info_free_meta(&menu->load.rom_info); path_free(menu->load.rom_path); }
        menu->load.rom_path = menu->load.library_rom_path;
        menu->load.library_rom_path = NULL;
    } else if (menu->browser.entry) {
        if (menu->load.rom_path) { rom_info_free_meta(&menu->load.rom_info); path_free(menu->load.rom_path); }
        menu->load.rom_path = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    }
    /* else: rom_path was pre-set by the caller (ROM-boot preview) -- use it as-is. */

    rom_filename = path_last_get(menu->load.rom_path);

    if (show_extra_info_message) {
        show_extra_info_message = false;
    }
    if (show_advanced_info_message) {
        show_advanced_info_message = false;
    }

    /* Start boxart load for the load screen placeholder */
    ui_components_boxart_free(load_boxart);
    load_boxart = NULL;

    debugf("Load ROM: loading ROM info from %s\n", path_get(menu->load.rom_path));
    rom_err_t err = rom_config_load(menu->load.rom_path, &menu->load.rom_info);
    if (err != ROM_OK) {
        bool missing=path_has_value(menu->load.rom_path) &&
            file_presence(path_get(menu->load.rom_path))==FILE_PRESENCE_ABSENT;
        menu->load_pending.launch_rom=false;
        rom_info_free_meta(&menu->load.rom_info);
        path_free(menu->load.rom_path);
        menu->load.rom_path = NULL;
        /* Capture the origin before clearing the favorite/history ids below. */
        menu->error_return_mode = launch_origin_mode(menu);
        //disable the attempt at loading the favorite / history
        menu->load.load_history_id = -1;
        menu->load.load_favorite_id = -1;
        menu_show_error(menu, missing ? GAME_ABSENT_HINT : convert_error_message(err));
        return;
    }
    if(menu->load.resume.slot) {
        resume_request_t *pick=&menu->load.resume;
        rom_info_t *info=&menu->load.rom_info;
        uint64_t id=(uint64_t)info->check_code;
        /* Headerless titles are identified from content in lnr_ss_check. */
        if(!is_memory_expanded() || cart_type!=CART_SC ||
           (id && (pick->hi!=(id>>32) || pick->lo!=(uint32_t)id))) {
            menu->load_pending.launch_rom=false;
            menu->error_return_mode=launch_origin_mode(menu);
            menu_show_error(menu,UI("Save state and ROM do not match.","El estado no coincide con la ROM."));
            return;
        }
        /* For this launch only. Never opt into flash staging on the user's behalf. */
        info->settings.session|=SX_STATES;
        if(pick->len==0x7c0000) info->settings.session|=SX_SLOW;
    }
    /* The direct session panel never launches or displays a cover. Skip the
       extra artwork and its SD reads, especially on the read-only 4 MiB path.
       Keep the underlying menu closed on the frame that returns to the hub. */
    if(shortcut==HC_SESSION && !menu->load_pending.launch_rom && !menu->load_pending.rom_file) {
        ui_components_context_menu_init(&game_settings_context_menu);
        sx_open(menu,NULL);
        sx_direct=true;
        return;
    }
    {
        char gc[5];
        memcpy(gc, menu->load.rom_info.game_code, 4);
        gc[4] = '\0';
        int lv_ovr = rom_config_get_image_view(menu->load.rom_path, 2);
        int lv = (grid_image_valid(lv_ovr)) ? lv_ovr : menu->settings.image_view_load;
        file_image_type_t img_type = ui_components_boxart_view_to_type(lv);
        load_boxart = ui_components_boxart_init(
            menu->storage_prefix, gc,
            menu->load.rom_info.title,
            path_get(menu->load.rom_path),
            img_type, menu->settings.use_custom_files
        );
    }

#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    if (!menu->settings.rom_autoload_enabled) {
#endif
        ui_components_context_menu_init(&options_context_menu);
        refresh_game_settings_labels(menu);
        ui_components_context_menu_init(&game_settings_context_menu);
        game_settings_context_menu.muted_row=is_memory_expanded()?0:7;
        if(rom_sharp_status(&menu->load.rom_info)==SHARP_MISSING) --game_settings_context_menu.row_count;
        /* Don't open the menu when we're launching straight through. */
        if (!menu->load_pending.launch_rom) {
            ui_components_context_menu_show(&game_settings_context_menu);
            gs_saved_row = 0;
            component_context_menu_t *sub=shortcut==HC_SAVE ? &set_save_type_context_menu :
                shortcut==HC_TV ? &set_tv_type_context_menu :
                shortcut==HC_CHEATS && is_memory_expanded() ? &set_cheat_options_menu : NULL;
            if(sub && !menu->load_pending.rom_file) {
                ui_components_context_menu_init(sub);
                ui_components_context_menu_show(sub);
                sub->parent=&game_settings_context_menu;
                game_settings_context_menu.submenu=sub;
                direct_option=true;
            }
        }
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    }
#endif

}

void view_load_rom_display (menu_t *menu, surface_t *display) {
    /* "Launch Game" shortcut: boot immediately once ROM info has loaded, skipping
       the detail view entirely. Guards on rom_path so a failed init can't load NULL. */
    if (menu->load_pending.launch_rom) {
        menu->load_pending.launch_rom = false;
        if (menu->load.rom_path) {
            menu->load_pending.rom_file = true;
        }
    }

    if (ram_warning) {
        if (menu->actions.back) {
            ram_warning=false;
            menu->load_pending.rom_file=false;
            menu_mode_t origin=launch_origin_mode(menu);
            leave_view(menu);
            if(origin==MENU_MODE_GAMES_GRID) menu->next_mode=origin;
        } else if (menu->actions.enter) {
            ram_warning=false;
            menu->load_pending.rom_file=true;
        }
    } else {
        if (!menu->load_pending.rom_file) process(menu);
        /* Require a new A press even if the request itself came from A. */
        if (menu->load_pending.rom_file && menu->load.rom_info.features.expansion_pak==EXPANSION_PAK_REQUIRED &&
            !is_memory_expanded()) {
            menu->load_pending.rom_file=false;
            ram_warning=true;
            sound_play_effect(SFX_ERROR);
        }
    }

    draw(menu, display);

    if (menu->load_pending.rom_file) {
        menu->load_pending.rom_file = false;
        load(menu);
    }

    if (menu->next_mode != MENU_MODE_LOAD_ROM && menu->next_mode != MENU_MODE_DATEL_CODE_EDITOR) {
        menu->load.load_history_id = -1;
        menu->load.load_favorite_id = -1;
        deinit();
    }
}
