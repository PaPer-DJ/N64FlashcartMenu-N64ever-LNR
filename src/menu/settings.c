#include <stdlib.h>
#include <string.h>
#include <libdragon.h>
#include "ini_parser.h"

#include "settings.h"
#include "utils/fs.h"
#include "lnr_store.h"


#if defined(__GNUC__) && defined(__mips__)
#pragma GCC optimize ("Os")
#endif
static char *settings_path = NULL;
bool ui_spanish;
static bool lnr_file, recovering, blocked, failed, reset_pending;
bool settings_write_failed(void) { return failed; }


static settings_t init = {
    .schema_revision = 1,
    .first_run = true,
    .pal60_enabled = false,
    .force_progressive_scan = false,
    .smooth_interlaced = false,
    .show_protected_entries = false,
    .default_directory = "/",
    .disc_folder = "",
    .use_saves_folder = true,
    .show_saves_folder = false,
    .show_save_files = false,
    .show_cheat_files = false,
    .show_rom_configuration_files = false,
    .soundfx_enabled = true,
    .bgm_enabled = false,
    .bgm_source = BGM_NEON,
    .bgm_volume = 3,
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    .rom_autoload_enabled = false,
    .rom_autoload_path = "",
    .rom_autoload_filename = "",
    .loading_progress_bar_enabled = true,
#else
    .shot_mib = 8,
    .rom_fast_reboot_enabled = false,
#endif    
    /* Beta feature flags (should always init to default) */
    .show_browser_file_extensions = true,
    .show_browser_rom_tags = true,
    .rumble_mode = RUMBLE_NORMAL,
    .grid_square_tiles = false,
    .grid_large_tiles = false,
    .grid_selection_zoom = GRID_ZOOM_LARGE,
    .grid_show_captions_favorites = false,
    .splash_enabled = true,
    .background_image_enabled = false,
    .custom_splash_enabled = false,
    .use_custom_files = false,
    .always_sort_az = false,
    .use_legacy_font = true,
    .show_file_size    = true,.emu_art=EMU_ART_FRONT,
    .theme=THEME_MODERN, .margin_x=CRT_X_BASE, .margin_y=CRT_Y_BASE,
    .show_hardware=true, .show_audio=true, .show_fps=false, .show_clock=true,
    .screensaver_mode  = SCREENSAVER_ON,
    .screensaver_favorites_only = false,
    .screensaver_timeout_sec    = 60,
    .image_view_grid   = GRID_IMAGE_BOX_3D,
    .image_view_inspect= GRID_IMAGE_BOX_FRONT,
    .image_view_load   = GRID_IMAGE_CART_FRONT,
    .image_region_default = 0,   /* ROM_PRESENTS_AS_AUTO */
    .rom_boot_enabled  = false,
    .rom_boot_path     = "",
    .rom_boot_filename = "",
    .rom_boot_countdown_sec = 5,
};


void settings_init (char *path) {
    if (settings_path) {
        free(settings_path);
    }
    settings_path = strdup(path);
    const char *leaf=strrchr(path,'/');
    lnr_file=!strcmp(leaf ? leaf+1 : path,"config-lnr.ini");
    blocked=failed=reset_pending=recovering=false;
}

/* The last section is emitted only after writing every settings section.
 * An interrupted primary must never cause a second legacy import. */
static ini_t *load_complete(char *path) {
    ini_t *ini=ini_load(path);
    if (ini && ini_get_int(ini,"lnr","complete",0)==1 &&
        ini_get_string(ini,"menu","language",NULL) &&
        ini_get_string(ini,"menu","show_file_size",NULL) &&
        ini_get_string(ini,"rom_boot","countdown_sec",NULL)) return ini;
    ini_free(ini);
    return NULL;
}
static ini_t *settings_source(bool *first) {
    if (!settings_path) { blocked=true; return NULL; }
    if (!lnr_file) {
        if (!file_exists(settings_path)) { ui_spanish=false; settings_save(&init); }
        return ini_try_load(settings_path);
    }
    char other[STORE_LIMIT];
    if(!store_side(other,settings_path,".bak")) { blocked=true; return NULL; }
    file_presence_t main_file=store_check(settings_path);
    ini_t *ini=main_file==FILE_PRESENCE_PRESENT ? load_complete(settings_path) : NULL;
    if(ini) return ini;
    file_presence_t backup=store_check(other);
    if(backup==FILE_PRESENCE_PRESENT && (ini=load_complete(other))) {
        recovering=true;
        return ini;
    }
    if(main_file!=FILE_PRESENCE_ABSENT || backup!=FILE_PRESENCE_ABSENT) {
        blocked=true;
        return NULL;
    }
    /* First installation, or interrupted first install before the last rename. */
    store_side(other,settings_path,".tmp");
    if(store_check(other)==FILE_PRESENCE_PRESENT && (ini=load_complete(other))) {
        if(!store_move(other,settings_path)) blocked=true;
        return ini;
    }
    char *leaf=strrchr(other,'/');
    strcpy(leaf ? leaf+1 : other,"config.ini");
    file_presence_t old=store_check(other);
    if(old==FILE_PRESENCE_PRESENT) ini=ini_load(other);
    if(old!=FILE_PRESENCE_ABSENT && !ini) { blocked=true; return NULL; }
    *first=true;
    return ini;
}
void settings_load (settings_t *settings) {
    bool first=false;
    blocked=failed=reset_pending=recovering=false;
    ini_t *ini=settings_source(&first);
    failed=blocked;
    ui_spanish = strcmp(ini_get_string(ini, "menu", "language", "en"), "es") == 0;
    settings->schema_revision = ini_get_int(ini, "menu", "schema_revision", init.schema_revision);
    settings->first_run = ini_get_bool(ini, "menu", "first_run", init.first_run);
    settings->pal60_enabled = ini_get_bool(ini, "menu", "pal60", init.pal60_enabled);
    settings->force_progressive_scan = ini_get_bool(ini, "menu", "force_progressive_scan", init.force_progressive_scan);
    settings->smooth_interlaced = !settings->force_progressive_scan &&
        ini_get_bool(ini, "menu", "smooth_interlaced", init.smooth_interlaced);
    settings->show_protected_entries = ini_get_bool(ini, "menu", "show_protected_entries", init.show_protected_entries);
    free(settings->default_directory);
    settings->default_directory = strdup(ini_get_string(ini, "menu", "default_directory", init.default_directory));
    free(settings->disc_folder);
    settings->disc_folder = strdup(ini_get_string(ini, "menu", "disc_folder", init.disc_folder));
    settings->use_saves_folder = ini_get_bool(ini, "menu", "use_saves_folder", init.use_saves_folder);
    settings->show_saves_folder = ini_get_bool(ini, "menu", "show_saves_folder", init.show_saves_folder);
    settings->show_save_files = ini_get_bool(ini, "menu", "show_save_files", init.show_save_files);
    settings->show_cheat_files = ini_get_bool(ini, "menu", "show_cheat_files", init.show_cheat_files);
    settings->show_rom_configuration_files = ini_get_bool(ini, "menu", "show_rom_configuration_files", init.show_rom_configuration_files);
    settings->soundfx_enabled = ini_get_bool(ini, "menu", "soundfx_enabled", init.soundfx_enabled);
    settings->bgm_enabled = ini_get_bool(ini, "menu", "bgm_enabled", init.bgm_enabled);
    int volume = ini_get_int(ini, "menu", "bgm_volume", init.bgm_volume);
    settings->bgm_volume = volume >= 1 && volume <= 10 ? volume : init.bgm_volume;
    int source = ini_get_int(ini, "menu", "bgm_source", init.bgm_source);
    settings->bgm_source = (unsigned)source <= BGM_NEON ? source : init.bgm_source;
    const char *song = ini_get_string(ini, "menu", "bgm_selected_track", "");
    snprintf(settings->bgm_track, sizeof(settings->bgm_track), "%s", song);

#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    settings->rom_autoload_enabled = ini_get_bool(ini, "menu", "autoload_rom_enabled", init.rom_autoload_enabled);
    free(settings->rom_autoload_path);
    settings->rom_autoload_path = strdup(ini_get_string(ini, "autoload", "rom_path", init.rom_autoload_path));
    free(settings->rom_autoload_filename);
    settings->rom_autoload_filename = strdup(ini_get_string(ini, "autoload", "rom_filename", init.rom_autoload_filename));
    settings->loading_progress_bar_enabled = ini_get_bool(ini, "menu", "loading_progress_bar_enabled", init.loading_progress_bar_enabled);
#else
    settings->rom_fast_reboot_enabled = ini_get_bool(ini, "menu", "reboot_rom_enabled", init.rom_fast_reboot_enabled);
#endif
    /* Beta feature flags, they might not be in the file */
    settings->show_browser_file_extensions = ini_get_bool(ini, "menu", "show_browser_file_extensions", init.show_browser_file_extensions);
    settings->show_browser_rom_tags = ini_get_bool(ini, "menu", "show_browser_rom_tags", init.show_browser_rom_tags);
    int default_rumble = ini_get_bool(ini, "menu_beta_flag", "rumble_enabled", true)
                       ? init.rumble_mode : RUMBLE_OFF;
    settings->rumble_mode = rumble_checked(ini_get_int(ini, "menu", "rumble_feedback", default_rumble));
    settings->grid_square_tiles = ini_get_bool(ini, "menu", "grid_square_tiles", init.grid_square_tiles);
    settings->grid_large_tiles  = ini_get_bool(ini, "menu", "grid_large_tiles", init.grid_large_tiles);
    settings->grid_selection_zoom = grid_zoom_checked(
        ini_get_int(ini, "menu", "grid_selection_zoom", init.grid_selection_zoom));
    settings->grid_show_captions_favorites = ini_get_bool(ini, "menu", "grid_show_captions_favorites", init.grid_show_captions_favorites);
    settings->splash_enabled    = ini_get_bool(ini, "menu", "splash_enabled", init.splash_enabled);
    settings->background_image_enabled = ini_get_bool(ini, "menu", "background_image_enabled", init.background_image_enabled);
    settings->custom_splash_enabled = ini_get_bool(ini, "menu", "custom_splash_enabled", init.custom_splash_enabled);
    settings->use_custom_files = ini_get_bool(ini, "menu", "use_custom_files", init.use_custom_files);
    settings->always_sort_az = ini_get_bool(ini, "menu", "always_sort_az", init.always_sort_az);
    settings->use_legacy_font = ini_get_bool(ini, "menu", "use_legacy_font", init.use_legacy_font);
    settings->theme=crt_limit(ini_get_int(ini,"menu","theme",init.theme),0,THEME_COUNT-1,THEME_MODERN);
    settings->margin_x=crt_limit(ini_get_int(ini,"menu","margin_x",init.margin_x),CRT_X_MIN,CRT_X_MAX,CRT_X_BASE);
    settings->margin_y=crt_limit(ini_get_int(ini,"menu","margin_y",init.margin_y),CRT_Y_MIN,CRT_Y_MAX,CRT_Y_BASE);
    settings->show_hardware=ini_get_bool(ini,"menu","show_hardware",true);
    settings->show_audio=ini_get_bool(ini,"menu","show_audio",true);
    /* Keep both INI keys readable by beta.1. Its dual-on state maps to FPS. */
    settings->show_fps=ini_get_bool(ini,"menu","show_fps",false);
    settings->show_clock=!settings->show_fps && ini_get_bool(ini,"menu","show_clock",true);
    settings->offset_x=crt_limit(ini_get_int(ini,"menu","offset_x",0),-settings->margin_x,settings->margin_x,0);
    settings->offset_y=crt_limit(ini_get_int(ini,"menu","offset_y",0),-settings->margin_y,settings->margin_y,0);
    settings->shot_mib=lnr_shot_mib(ini_get_int(ini,"menu","screenshot_buffer_mb",8));
    settings->game_sharpness=sharp_global(ini_get_int(ini,"menu","game_sharpness",0));
    /* Beta.22 stored Named_Titles (10) and Named_Logos (11) separately. */
    int art=ini_get_int(ini,"menu","emu_art",EMU_ART_FRONT);
    if(art==10) art=EMU_ART_MARQUEE;
    if(art==11) art=EMU_ART_WHEEL;
    settings->emu_art=crt_limit(art,EMU_ART_OFF,EMU_ART_COUNT-1,EMU_ART_FRONT);
    for(int i=0;i<3;i++) settings->video_presets[i]=ini_get_int(ini,"profiles",(const char*[]){"crt","lcd","custom"}[i],0);
    for(int i=0;i<6;i++) {
        char key[2]={'1'+i,0};
        free(settings->shortcuts[i]);
        const char *folder=ini_get_string(ini,"quick",key,"");
        settings->shortcuts[i]=(*folder && !strchr(folder,':') && !strstr(folder,"..")) ? strdup(folder) : NULL;
    }
    folder_tabs_clear(&settings->folders);
    settings->folders.history=ini_get_bool(ini,"menu","history_tab",false);
    for(int i=0;i<FOLDER_TABS_MAX;i++) {
        char key[]="tab1"; key[3]+=i;
        const char *path=ini_get_string(ini,"quick",key,"");
        if(!folder_path_valid(path) || folder_find(&settings->folders,path)) continue;
        char *copy=strdup(path);
        if(!copy) { failed=blocked=true; break; }
        int slot=settings->folders.count++;
        settings->folders.path[slot]=copy;
        char label[]="label1"; label[5]+=i;
        const char *alias=ini_get_string(ini,"quick",label,"");
        if(strlen(alias)<TAB_NAME_BYTES) strcpy(settings->folders.alias[slot],alias);
    }
    folder_tabs_refresh(&settings->folders,settings->show_protected_entries);
    settings->show_file_size    = first || ini_get_bool(ini, "menu", "show_file_size", init.show_file_size);
    settings->screensaver_mode  = (screensaver_mode_t)ini_get_int(ini, "menu", "screensaver_mode", (int)init.screensaver_mode);
    settings->screensaver_favorites_only = ini_get_bool(ini, "menu", "screensaver_favorites_only", init.screensaver_favorites_only);
    settings->screensaver_timeout_sec    = ini_get_int(ini, "menu", "screensaver_timeout_sec", init.screensaver_timeout_sec);
    int grid = ini_get_int(ini, "menu", "image_view_grid", init.image_view_grid);
    int inspect = ini_get_int(ini, "menu", "image_view_inspect", init.image_view_inspect);
    int load = ini_get_int(ini, "menu", "image_view_load", init.image_view_load);
    /* Only the legacy factory triple changes as a group. Keep any other
       supported choices, including an explicit Front after the upgrade.
       Never rewrite a config just because it has been read. */
    if (grid == GRID_IMAGE_BOX_FRONT && inspect == 1 && load == GRID_IMAGE_CART_FRONT)
        grid = init.image_view_grid;
    settings->image_view_grid = grid_image_valid(grid) ? (grid_image_view_t)grid : init.image_view_grid;
    settings->image_view_inspect = grid_image_valid(inspect) ? (grid_image_view_t)inspect : init.image_view_inspect;
    settings->image_view_load = grid_image_valid(load) ? (grid_image_view_t)load : init.image_view_load;
    settings->image_region_default = ini_get_int(ini, "menu", "image_region_default", init.image_region_default);
    settings->direct_game = crt_limit(ini_get_int(ini, "menu", "direct_game", 0),0,2,0);
    settings->rom_boot_enabled  = !settings->direct_game && ini_get_bool(ini, "menu", "rom_boot_enabled", init.rom_boot_enabled);
    free(settings->rom_boot_path);
    settings->rom_boot_path     = strdup(ini_get_string(ini, "rom_boot", "path", init.rom_boot_path));
    free(settings->rom_boot_filename);
    settings->rom_boot_filename = strdup(ini_get_string(ini, "rom_boot", "filename", init.rom_boot_filename));
    settings->rom_boot_countdown_sec = ini_get_int(ini, "rom_boot", "countdown_sec", init.rom_boot_countdown_sec);

    ini_free(ini);
    if (first || recovering) settings_save(settings);
}

void settings_save (settings_t *settings) {
    if (blocked || reset_pending || !settings_path) { failed=true; return; }
    ini_t *ini = ini_create();
    if (!ini) { failed=true; return; }

    ini_set_string(ini, "menu", "language", UI("en", "es"));
    ini_set_int(ini, "menu", "schema_revision", settings->schema_revision);
    ini_set_bool(ini, "menu", "first_run", settings->first_run);
    ini_set_bool(ini, "menu", "pal60", settings->pal60_enabled);
    ini_set_bool(ini, "menu", "force_progressive_scan", settings->force_progressive_scan);
    ini_set_bool(ini, "menu", "smooth_interlaced", settings->smooth_interlaced && !settings->force_progressive_scan);
    ini_set_bool(ini, "menu", "show_protected_entries", settings->show_protected_entries);
    ini_set_string(ini, "menu", "default_directory", settings->default_directory);
    ini_set_string(ini, "menu", "disc_folder", settings->disc_folder);
    ini_set_bool(ini, "menu", "use_saves_folder", settings->use_saves_folder);
    ini_set_bool(ini, "menu", "show_saves_folder", settings->show_saves_folder);
    ini_set_bool(ini, "menu", "show_save_files", settings->show_save_files);
    ini_set_bool(ini, "menu", "show_cheat_files", settings->show_cheat_files);
    ini_set_bool(ini, "menu", "show_rom_configuration_files", settings->show_rom_configuration_files);
    ini_set_bool(ini, "menu", "soundfx_enabled", settings->soundfx_enabled);
    ini_set_bool(ini, "menu", "bgm_enabled", settings->bgm_enabled);
    ini_set_int(ini, "menu", "bgm_source", settings->bgm_source);
    ini_set_int(ini, "menu", "bgm_volume", settings->bgm_volume);
    ini_set_string(ini, "menu", "bgm_selected_track", settings->bgm_track);
    ini_set_int(ini, "menu", "rumble_feedback", rumble_checked(settings->rumble_mode));
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
    ini_set_bool(ini, "menu", "autoload_rom_enabled", settings->rom_autoload_enabled);
    ini_set_string(ini, "autoload", "rom_path", settings->rom_autoload_path);
    ini_set_string(ini, "autoload", "rom_filename", settings->rom_autoload_filename);
    ini_set_bool(ini, "menu", "loading_progress_bar_enabled", settings->loading_progress_bar_enabled);
#else
    ini_set_bool(ini, "menu", "reboot_rom_enabled", settings->rom_fast_reboot_enabled);
#endif

    ini_set_bool(ini, "menu", "grid_square_tiles",   settings->grid_square_tiles);
    ini_set_bool(ini, "menu", "grid_large_tiles",    settings->grid_large_tiles);
    ini_set_int(ini,  "menu", "grid_selection_zoom", grid_zoom_checked(settings->grid_selection_zoom));
    ini_set_bool(ini, "menu", "grid_show_captions_favorites", settings->grid_show_captions_favorites);
    ini_set_bool(ini, "menu", "splash_enabled",      settings->splash_enabled);
    ini_set_bool(ini, "menu", "background_image_enabled", settings->background_image_enabled);
    ini_set_bool(ini, "menu", "custom_splash_enabled", settings->custom_splash_enabled);
    ini_set_bool(ini, "menu", "use_custom_files", settings->use_custom_files);
    ini_set_bool(ini, "menu", "always_sort_az", settings->always_sort_az);
    ini_set_bool(ini, "menu", "use_legacy_font", settings->use_legacy_font);
    ini_set_int(ini,"menu","theme",settings->theme);
    ini_set_int(ini,"menu","margin_x",settings->margin_x);
    ini_set_int(ini,"menu","margin_y",settings->margin_y);
    ini_set_int(ini,"menu","offset_x",settings->offset_x);
    ini_set_int(ini,"menu","offset_y",settings->offset_y);
    ini_set_bool(ini,"menu","show_hardware",settings->show_hardware);
    ini_set_bool(ini,"menu","show_audio",settings->show_audio);
    ini_set_bool(ini,"menu","show_clock",settings->show_clock);
    ini_set_bool(ini,"menu","show_fps",settings->show_fps);
    ini_set_int(ini,"menu","screenshot_buffer_mb",lnr_shot_mib(settings->shot_mib));
    ini_set_int(ini,"menu","game_sharpness",sharp_global(settings->game_sharpness));
    ini_set_int(ini,"menu","emu_art",settings->emu_art);
    ini_set_bool(ini,"menu","history_tab",settings->folders.history);
    for(int i=0;i<3;i++) ini_set_int(ini,"profiles",(const char*[]){"crt","lcd","custom"}[i],settings->video_presets[i]);
    for(int i=0;i<6;i++) {
        char key[2]={'1'+i,0};
        if(settings->shortcuts[i]) ini_set_string(ini,"quick",key,settings->shortcuts[i]);
    }
    for(int i=0;i<settings->folders.count;i++) {
        char key[]="tab1"; key[3]+=i;
        ini_set_string(ini,"quick",key,settings->folders.path[i]);
        if(*settings->folders.alias[i]) {
            char label[]="label1"; label[5]+=i;
            ini_set_string(ini,"quick",label,settings->folders.alias[i]);
        }
    }
    ini_set_bool(ini, "menu", "show_file_size",      settings->show_file_size);
    ini_set_int(ini,  "menu", "screensaver_mode",    (int)settings->screensaver_mode);
    ini_set_bool(ini, "menu", "screensaver_favorites_only", settings->screensaver_favorites_only);
    ini_set_int(ini,  "menu", "screensaver_timeout_sec",    settings->screensaver_timeout_sec);
    ini_set_int(ini,  "menu", "image_view_grid",     (int)settings->image_view_grid);
    ini_set_int(ini,  "menu", "image_view_inspect",  (int)settings->image_view_inspect);
    ini_set_int(ini,  "menu", "image_view_load",     (int)settings->image_view_load);
    ini_set_int(ini,  "menu", "image_region_default", settings->image_region_default);
    ini_set_int(ini, "menu", "direct_game", settings->direct_game);
    ini_set_bool(ini, "menu", "rom_boot_enabled", settings->rom_boot_enabled);
    ini_set_string(ini, "rom_boot", "path", settings->rom_boot_path);
    ini_set_string(ini, "rom_boot", "filename", settings->rom_boot_filename);
    ini_set_int(ini, "rom_boot", "countdown_sec", settings->rom_boot_countdown_sec);

    /* Beta feature flags, they should not save until production ready! */
    // ini_set_bool(ini, "menu", "show_browser_file_extensions", settings->show_browser_file_extensions);
    // ini_set_bool(ini, "menu", "show_browser_rom_tags", settings->show_browser_rom_tags);

    if (lnr_file) ini_set_int(ini,"lnr","complete",1);
    failed=lnr_file ? (ini_get_int(ini,"lnr","complete",0)!=1 ||
            !store_commit(ini,settings_path,true,recovering)) : !ini_save(ini,settings_path);
    if(!failed) recovering=false;
    if (failed) {
        debugf("[SETTINGS] Failed to save settings to %s\n", settings_path);
    }

    ini_free(ini);
}

bool settings_folder_alias(settings_t *s,int index,const char *label) {
    if((unsigned)index>=s->folders.count || strlen(label)>=TAB_NAME_BYTES) return false;
    char previous[TAB_NAME_BYTES];
    char *slot=s->folders.alias[index];
    strcpy(previous,slot);
    strcpy(slot,label);
    settings_save(s);
    if(!settings_write_failed()) return true;
    strcpy(slot,previous);
    return false;
}

void settings_toggle_language(settings_t *settings) {
    ui_spanish = !ui_spanish;
    settings_save(settings);
}

bool settings_reset_to_defaults(void) {
    if(!lnr_file) return settings_path && remove(settings_path)==0;
    /* Recreate defaults explicitly. Deleting the INI would import the old fork again. */
    bool spanish=ui_spanish;
    ui_spanish=false;
    blocked=reset_pending=false;
    settings_save(&init);
    ui_spanish=spanish;
    reset_pending=!failed;
    if(failed) blocked=true;
    return !failed;
}