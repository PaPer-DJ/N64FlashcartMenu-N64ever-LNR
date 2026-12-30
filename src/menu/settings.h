/**
 * @file settings.h
 * @brief Menu Settings
 * @ingroup menu 
 */

#ifndef SETTINGS_H__
#define SETTINGS_H__

#include "ui_language.h"
#include "folder_tabs.h"
#include "sharpness.h"
#include <stdint.h>

/* One shared PNG spool, in MiB. Never trust an arbitrary INI size. */
static inline unsigned lnr_shot_mib(unsigned v) {
    return v>=4 && v<=64 && !(v&(v-1)) ? v : 8;
}

#include "es_sources.h"

/* Keep the beta 1-3 INI values. The UI order is independent of these IDs. */
typedef enum { BGM_ORBIT=0, BGM_ORDER=1, BGM_SHUFFLE=2, BGM_SINGLE=3, BGM_NEON=4 } bgm_source_t;
static inline int bgm_is_sd(unsigned source) {
    return source >= BGM_ORDER && source <= BGM_SINGLE;
}


/**
 * @brief Which image type is shown in Grid, Inspect popup, and Load screen.
 */
typedef enum {
    GRID_IMAGE_BOX_FRONT  = 0, /**< Box-art front cover */
    /* 1 was Back in saved configurations. Do not reuse the number. */
    GRID_IMAGE_BOX_3D     = 2, /**< 3D box render       */
    GRID_IMAGE_CART_FRONT = 3, /**< Cartridge front     */
    GRID_IMAGE_CART_3D    = 4, /**< 3D cartridge render */
    GRID_IMAGE_LOGO       = 5, /**< Game logo           */
    GRID_IMAGE_LIMIT      = 6, /**< Exclusive limit on persisted IDs */
} grid_image_view_t;

static inline int grid_image_valid(int id) {
    return (unsigned)id < GRID_IMAGE_LIMIT && id != 1;
}

static inline int grid_image_next(int id, int per_game) {
    if (!grid_image_valid(id)) return GRID_IMAGE_BOX_FRONT;
    if (id == GRID_IMAGE_BOX_FRONT) return GRID_IMAGE_BOX_3D;
    if (id == GRID_IMAGE_LOGO) return per_game ? -1 : GRID_IMAGE_BOX_FRONT;
    return id + 1;
}

static inline const char *grid_image_name(int id) {
    static const char *const names[GRID_IMAGE_LIMIT] = {
        "Front", 0, "3D Box", "Cart", "3D Cart", "Logo"
    };
    static const char *const names_es[GRID_IMAGE_LIMIT] = {
        "Portada", 0, "Caja 3D", "Cartucho", "Cartucho 3D", "Logo"
    };
    return grid_image_valid(id) ? UI(names[id], names_es[id]) : UI("Default", "Por defecto");
}

typedef enum {
    RUMBLE_OFF, RUMBLE_SUBTLE, RUMBLE_NORMAL, RUMBLE_FULL, RUMBLE_COUNT
} rumble_mode_t;

static inline rumble_mode_t rumble_checked(int value) {
    return (unsigned)value < RUMBLE_COUNT ? (rumble_mode_t)value : RUMBLE_NORMAL;
}

/** Growth per edge of the selected cover, independent of the grid layout. */
typedef enum {
    GRID_ZOOM_NORMAL, GRID_ZOOM_MEDIUM, GRID_ZOOM_LARGE, GRID_ZOOM_EXTRA_LARGE,
    GRID_ZOOM_COUNT
} grid_zoom_t;

static inline grid_zoom_t grid_zoom_checked(int value) {
    return (unsigned)value < GRID_ZOOM_COUNT ? (grid_zoom_t)value : GRID_ZOOM_LARGE;
}

/** @brief Idle screensaver on the games grid (random-art marquee). */
typedef enum {
    SCREENSAVER_OFF   = 0, /**< Never engage a screensaver */
    SCREENSAVER_ON    = 1, /**< Random cover-art marquee after idle / L+R hold */
    SCREENSAVER_COUNT = 2, /**< Number of screensaver states */
} screensaver_mode_t;

/** @brief Settings Structure */
typedef struct {
    /** @brief Settings version */
    int schema_revision;

    /** @brief First run of the menu */
    bool first_run;

    /** @brief Use 60 Hz refresh rate on a PAL console */
    bool pal60_enabled;

    /** @brief Direct the VI to force progressive scan at 240p (288p on PAL50). Meant for TVs and other devices which struggle to display interlaced video. */
    bool force_progressive_scan;
    /** Blend neighbouring rows on interlaced output. */
    bool smooth_interlaced;

    /** @brief Show files/directories that are filtered in the browser */
    bool show_protected_entries;

    /** @brief Default directory to navigate to when menu loads */
    char *default_directory;

    /** @brief Folder holding 64DD discs, for the grid "Link disc" picker ("" = unset) */
    char *disc_folder;

    /** @brief Put saves into separate directory */
    bool use_saves_folder;

    /** @brief Show saves folder in file browser */ 
    bool show_saves_folder;

    /** @brief Show save files in file browser */
    bool show_save_files;

    /** @brief Show cheat files in file browser */
    bool show_cheat_files;

    /** @brief Show rom configuration files in file browser */
    bool show_rom_configuration_files;

    /** @brief Show rom file extensions in browser */    
    bool show_browser_file_extensions;

    /** @brief Show rom tags in browser */  
    bool show_browser_rom_tags;

    /** @brief Enable Background music */
    bool bgm_enabled;
    unsigned char bgm_source;
    unsigned char bgm_volume; /* tenths, independent of sound effects */
    char bgm_track[256];      /* basename only. No path and no list of songs in RAM. */

    /** @brief Enable Sound effects within the menu */
    bool soundfx_enabled;

    /** @brief Enable rumble feedback within the menu */
    rumble_mode_t rumble_mode;

    /** @brief Show all grid icons as square tiles with letterbox/pillarbox */
    bool grid_square_tiles;

    /** @brief Larger grid tiles (bigger covers, ~one less row). Off = Small (default). */
    bool grid_large_tiles;

    /** @brief Selection Zoom in Grid settings (8, 20, 32 or 40 pixels per edge). */
    grid_zoom_t grid_selection_zoom;

    /** @brief Also show the ROM filename as a caption under each tile's art on the Favorites
     *  tab (library tabs always show it, to tell apart ROM hacks that share their base game's
     *  box art). Off (default) keeps Favorites art-only. */
    bool grid_show_captions_favorites;

    /** @brief Show background image as a splash screen on boot until grid boxart loads */
    bool splash_enabled;

    /** @brief Show the user background image behind the Files browser */
    bool background_image_enabled;

    /** @brief Use the user PNG (menu/n64ever/splash.png) as the boot splash */
    bool custom_splash_enabled;

    /** @brief Honor per-game custom override files in gameconfigs/ (custom art PNGs
     *  and <CODE>.meta.ini metadata). Off (default) = faster: skip the per-game SD
     *  probes and use only baked/DB data. */
    bool use_custom_files;

    /** @brief Keep the favorites grid sorted A-Z automatically (re-sorts on each
     *  grid entry). Recommended only with use_custom_files off (DB-only sort is
     *  instant). */
    bool always_sort_az;

    /** @brief Existing INI key. True (default) selects Classic, false selects Atkinson. */
    bool use_legacy_font;

    /** @brief Show file size in the Files browser */
    bool show_file_size;
    uint8_t shot_mib;
    uint8_t game_sharpness; /* 0 is original. No filtering while in the menu. */
    uint8_t emu_art; /* EMU_ART_* */
    uint32_t video_presets[3]; /* packed mode, safe area and position */
    char *shortcuts[6]; /* paths relative to device root */
    folder_tabs_t folders; /* Pinned file-browser tabs, independent of gallery libraries. */


    /* Independent of the selected typeface and grid zoom. */
    uint8_t theme, margin_x, margin_y;
    int8_t offset_x, offset_y;
    bool show_hardware, show_audio, show_fps, show_clock;

    /** @brief Idle screensaver mode on the games grid (Off / Drift / Spotlight). */
    screensaver_mode_t screensaver_mode;

    /** @brief Idle screensaver pulls only from favorited games (not the whole library). */
    bool screensaver_favorites_only;

    /** @brief Seconds of idle before the screensaver engages (30..3600). */
    int screensaver_timeout_sec;

    /** @brief Which image type is shown on Grid tiles */
    grid_image_view_t image_view_grid;
    /** @brief Which image type is shown in the Inspect popup */
    grid_image_view_t image_view_inspect;
    /** @brief Which image type is shown on the Load/boot screen */
    grid_image_view_t image_view_load;

    /** @brief Global default region for box art when a game has no per-game override
     *  (0 = Auto/ROM region; otherwise a rom_presents_as_t value). */
    int image_region_default;

    /** @brief ROM boot: when enabled, power-on shows a brief countdown preview of the chosen
     *  ROM (its Load art or the placeholder) and boots it unless the user presses B to cancel.
     *  Entirely userland -- the menu runs the countdown and then launches like the file browser
     *  would; no firmware autoboot / reset-button boot mode is touched. */
    uint8_t direct_game;  /* 0 disabled, 1 most recent, 2 random */
    bool rom_boot_enabled;
    char *rom_boot_path;       /**< directory of the boot ROM (relative to the storage prefix) */
    char *rom_boot_filename;   /**< filename of the boot ROM */
    int rom_boot_countdown_sec; /**< ROM-boot countdown length in seconds (1..15; default 5) */

#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    /** @brief Enable the ability to bypass the menu and instantly load a ROM on power and reset button */
    bool rom_autoload_enabled;

    /** @brief A path to the autoloaded ROM */
    char *rom_autoload_path;

    /** @brief A filename of the autoloaded ROM */
    char *rom_autoload_filename;
    
    /** @brief Show progress bar when loading a ROM */
    bool loading_progress_bar_enabled;
#else
    /** @brief Enable the ability to bypass the menu and instantly load a ROM on reset button */
    bool rom_fast_reboot_enabled;
#endif

} settings_t;


enum { THEME_MODERN, THEME_CLASSIC, THEME_PREMIUM, THEME_RETROWAVE, THEME_COUNT };
enum { CRT_X_MIN=8, CRT_X_MAX=32, CRT_X_BASE=16, CRT_Y_MIN=6, CRT_Y_MAX=24, CRT_Y_BASE=12 };
static inline int crt_limit(int v,int lo,int hi,int fallback) {
    return v>=lo && v<=hi ? v : fallback;
}

/** @brief Init settings path */
void settings_init (char *path);
/** @brief The settings to load */
void settings_load (settings_t *settings);
/** @brief The settings to save */
void settings_save (settings_t *settings);
void settings_toggle_language(settings_t *settings);
/** @brief Reset settings to defaults */
bool settings_reset_to_defaults(void);
bool settings_write_failed(void);
bool settings_folder_alias(settings_t *s,int index,const char *label);

#endif
