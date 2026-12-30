#ifndef LNR_HUB_H
#define LNR_HUB_H
#include "views.h"
#include "../video_output.h"

/* Kept separately for the gallery and the SD browser. No saved pointers to
 * directory entries, transient box art, decoder buffers or language strings. */
typedef enum {
    H_GAME, H_COLLECTION, H_SETTINGS, H_LANG, H_ART, H_LOCAL, H_LAYOUT,
    H_AUDIO, H_START, H_FILES, H_SYSTEM, H_HW, H_MAINT, H_SORT, H_OPTIONS,
    H_MANAGE, H_TOOLS, H_DISPLAY, H_CRT, H_VIDEO, H_PROFILES, H_QUICK, H_BACKUP, H_FOLDER, H_COUNT
} hub_page_t;
typedef enum {
    HC_NONE, HC_CLOSE, HC_PLAY, HC_INSPECT, HC_FAV, HC_ROM, HC_META,
    HC_FAVORITES, HC_LIBRARY, HC_HISTORY, HC_BROWSER, HC_SORT, HC_AUTO,
    HC_SCAN, HC_CLEAR, HC_HISTORY_CLEAR, HC_RESET, HC_EXTERNAL,
    HC_LAYOUT, HC_LOCAL, HC_UI, HC_BROWSER_ROW, HC_FOLDER_CLEAR, HC_VIDEO, HC_LOOK, HC_MORE, HC_DELETE, HC_LINKS, HC_SAVE, HC_TV, HC_CHEATS, HC_SESSION, HC_ADD_TAB, HC_UNPIN, HC_OPEN_LIB, HC_PRESET, HC_STORE, HC_QUICK, HC_MARK,
    HC_FIND, HC_DICE, HC_TEMP, HC_UNDO, HC_AUDIT, HC_EXPORT, HC_IMPORT, HC_STATS, HC_RENAME_TAB, HC_REFRESH
} hub_cmd_t;
typedef struct {
    uint8_t page, row[H_COUNT], confirm, browser_index, choice;
    bool from_sd, fav, music_dirty, music_failed, disk, empty_library, missing_folder, direct_files, emulator;
    int16_t sharp_profile;
    int8_t sharpness;
    int8_t art[3], region;
    video_output_t trial;
    uint32_t trial_preset;
    int8_t quick_map[7];
    uint32_t deadline;
    uint8_t crt_x, crt_y;
    int8_t crt_dx, crt_dy;
    char library[64];
    int16_t favorite_count;
    menu_mode_t mode;
    char title[88], caption[64], code[5], error[56];
} hub_t;
typedef struct {
    const char *label, *hint;
    hub_cmd_t command;
    bool more;
} hub_action_t;
#define HUB_MAX_ACTIONS 11
typedef struct {
    const char *title;
    int count;
    hub_action_t entries[HUB_MAX_ACTIONS];
} hub_context_t;
/* Shared label and hardware gate for the first page and the deeper ROM menu.
   Read-only items remain selectable so the help and shortcuts are visible. */
#define SX_LABEL_EN "Save states and IGR"
#define SX_LABEL_ES "Savestates y menú IGR"
#define SX_LABEL UI(SX_LABEL_EN,SX_LABEL_ES)
#define SX_LOCKED UI("8 MB Expansion Pak required","Se necesita el Expansion Pak de 8 MB")
#define SX_HINT (get_memory_size()<(8<<20) ? SX_LOCKED : UI("Save states, screenshots and virtual Pak.","Guardado instantáneo, capturas y Pak virtual."))
void hub_literal(char *out,int capacity,const char *src);
void view_load_rom_option(hub_cmd_t command);
void hub_begin(hub_t *h, bool sd, const char *name, const char *caption, const char *code);
void hub_resume(hub_t *h);
void hub_leave(hub_t *h, menu_t *menu);
hub_cmd_t hub_input(hub_t *h, menu_t *menu, const hub_context_t *ctx, path_t *target);
void hub_draw(hub_t *h, menu_t *menu, const hub_context_t *ctx, component_boxart_t *art);
void hub_prepare(hub_t *h, menu_t *menu);
cover_work_t *view_grid_preview_work(void);
void view_browser_history_return(menu_t *menu,bool reopen);
void view_grid_from_browser(int destination);
void view_grid_invalidate_settings(void);
#endif
