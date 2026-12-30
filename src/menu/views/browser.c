#include "menu/ui_language.h"
#include "../az_nav.h"
#include "../actions.h"
#include <errno.h>
#include <malloc.h>
#include <fatfs/ff.h>   /* f_rename: libdragon doesn't hook libc rename(), so Move uses fatfs directly */
#include <miniz.h>
#include <miniz_zip.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "../cart_load.h"
#include "../fonts.h"
#include "../fs_filter.h"
#include "../ini_parser.h"
#include "../library.h"
#include "../rom_info.h"
#include "../ui_components/constants.h"
#include "utils/fs.h"
#include "views.h"
#include "hub.h"
#include "../ui_components/shelf.h"
#include "../rumble.h"
#include "../sound.h"
#include "../disclink.h"
#include "../es_media.h"

static const char *archive_extensions[] = { "zip", NULL };
static const char *cheat_extensions[] = {"cht", "cheats", "datel", "gameshark", NULL};
static const char *emulator_extensions[] = { "nes", "sfc", "smc", "gb", "gbc", "sms", "gg", "sg", "chf", "rzx", "mx1", "mx2", "emu", NULL };
static const char *image_extensions[] = { "png", NULL };
static const char *lnra_extensions[] = { "lnra", "lnrs", NULL };
static const char *music_extensions[] = { "mp3", "flac", NULL };
static const char *patch_extensions[] = { "bps", "ips", "aps", "ups", "xdelta", NULL };
static const char *save_extensions[] = { "sav", "eep", "sra", "srm", "fla", NULL };
static const char *text_extensions[] = { "txt", "ini", "yml", "yaml", NULL };
static const char *rom_meta_extensions[] = { "meta", "metadata", NULL };

// static bool file_is_fat_hidden (const char *full_path) {
//     struct stat st;

//     if (stat(full_path, &st) == 0) {
//         return FAT_ATTR_IS_HID(&st);
//     }

//     return false;
// }

static int compare_entry (const void *pa, const void *pb) {
    entry_t *a = (entry_t *) (pa);
    entry_t *b = (entry_t *) (pb);

    if (a->type != b->type) {
        if (a->type == ENTRY_TYPE_DIR) {
            return -1;
        } else if (b->type == ENTRY_TYPE_DIR) {
            return 1;
        } else if (a->type == ENTRY_TYPE_ARCHIVE) {
            return -1;
        } else if (b->type == ENTRY_TYPE_ARCHIVE) {
            return 1;
        } else if (a->type == ENTRY_TYPE_DISK) {
            return -1;
        } else if (b->type == ENTRY_TYPE_DISK) {
            return 1;
        } else if (a->type == ENTRY_TYPE_EMULATOR) {
            return -1;
        } else if (b->type == ENTRY_TYPE_EMULATOR) {
            return 1;
        } else if (a->type == ENTRY_TYPE_LNRA) {
            return -1;
        } else if (b->type == ENTRY_TYPE_LNRA) {
            return 1;
        } else if (a->type == ENTRY_TYPE_IMAGE) {
            return -1;
        } else if (b->type == ENTRY_TYPE_IMAGE) {
            return 1;
        } else if (a->type == ENTRY_TYPE_MUSIC) {
            return -1;
        } else if (b->type == ENTRY_TYPE_MUSIC) {
            return 1;
        } else if (a->type == ENTRY_TYPE_ROM) {
            return -1;
        } else if (b->type == ENTRY_TYPE_ROM) {
            return 1;
        } else if (a->type == ENTRY_TYPE_ROM_CHEAT) {
            return -1;
        } else if (b->type == ENTRY_TYPE_ROM_CHEAT) {
            return 1;
        } else if (a->type == ENTRY_TYPE_ROM_PATCH) {
            return -1;
        } else if (b->type == ENTRY_TYPE_ROM_PATCH) {
            return 1;
        } else if (a->type == ENTRY_TYPE_SAVE) {
            return -1;
        } else if (b->type == ENTRY_TYPE_SAVE) {
            return 1;
        } else if (a->type == ENTRY_TYPE_TEXT) {
            return -1;
        } else if (b->type == ENTRY_TYPE_TEXT) {
            return 1;
        } else if (a->type == ENTRY_TYPE_ROM_META) {
            return -1;
        } else if (b->type == ENTRY_TYPE_ROM_META) {
            return 1;
        }
    }

    return strcasecmp((const char *) (a->name), (const char *) (b->name));
}

static void preview_reset(void);
static void browser_list_free (menu_t *menu) {
    preview_reset();
    es_catalog_bind(NULL,0);
    es_reset_sources(false);
    if (menu->browser.archive) {
        mz_zip_reader_end(&menu->browser.zip);
    }
    menu->browser.archive = false;

    for (int i = menu->browser.entries - 1; i >= 0; i--) {
        free(menu->browser.list[i].name);
    }

    free(menu->browser.list);

    menu->browser.list = NULL;
    menu->browser.entries = 0;
    menu->browser.entry = NULL;
    menu->browser.selected = -1;
}

static bool load_archive (menu_t *menu) {
    browser_list_free(menu);

    mz_zip_zero_struct(&menu->browser.zip);
    if (!mz_zip_reader_init_file(&menu->browser.zip, path_get(menu->browser.directory), 0)) {
        return true;
    }

    menu->browser.archive = true;
    int32_t count=(int32_t)mz_zip_reader_get_num_files(&menu->browser.zip);
    if(!count) return false;
    menu->browser.list = calloc(count,sizeof(entry_t));
    if (!menu->browser.list) {
        menu->browser.entries=0;
        browser_list_free(menu);
        return true;
    }

    for (int32_t i = 0; i < count; i++) {
        mz_zip_archive_file_stat info;
        if (!mz_zip_reader_file_stat(&menu->browser.zip, i, &info)) {
            browser_list_free(menu);
            return true;
        }

        /* Compact the visible list, retaining the real ZIP member index. */
        if(!menu->settings.show_protected_entries && folder_dot_path(info.m_filename)) continue;
        entry_t *entry=&menu->browser.list[menu->browser.entries++];
        entry->name = strdup(info.m_filename);
        if (!entry->name) {
            browser_list_free(menu);
            return true;
        }

        entry->type = ENTRY_TYPE_ARCHIVED;
        entry->size = info.m_uncomp_size;
        entry->index = i;
        entry->presents_region = 0;
    }

    if (menu->browser.entries > 0) {
        menu->browser.selected = 0;
        menu->browser.entry = &menu->browser.list[menu->browser.selected];
    }

    if(menu->browser.entries>1) qsort(menu->browser.list, menu->browser.entries, sizeof(entry_t), compare_entry);

    return false;
}

static int media_dir; /* ES_ROMS, ES_MEDIA and the four local Named_* bits */
static bool load_directory (menu_t *menu) {
    int result, capacity=0, serviced=0;
    media_dir=0;
    dir_t info;

    browser_list_free(menu);

    path_t *path = path_clone(menu->browser.directory);
    if(!path) return true;

    result = dir_findfirst(path_get(path), &info);

    while (result == 0) {
        if((++serviced & 15)==0) sound_checkpoint();
        /* See media before filtering the list. fat.c exposes name and type
           even with AM_HID. No extra stat/open for cover discovery. */
        bool media=info.d_type==DT_DIR && !strcasecmp(info.d_name,"media");
        unsigned named=info.d_type==DT_DIR?es_sibling(info.d_name):0;
        if(media)media_dir|=ES_MEDIA;
        media_dir|=named;
        bool auxiliary=named || (info.d_type==DT_DIR && !strcasecmp(info.d_name,"media.png"));
        bool hide=!strcmp(info.d_name,".") || !strcmp(info.d_name,"..");
        if(!hide && !menu->settings.show_protected_entries) {
            path_push(path,info.d_name);
            hide=media || auxiliary || path_is_hidden(path);
            path_pop(path);
        }
        /* The rest of the filters inspect basenames only. No path churn. */
        if(!menu->settings.show_saves_folder && !strcmp(info.d_name,SAVE_DIRECTORY_NAME)) hide=true;
        if(!menu->settings.show_save_files && file_has_extensions(info.d_name,save_extensions)) hide=true;
        if(!menu->settings.show_cheat_files && file_has_extensions(info.d_name,cheat_extensions)) hide=true;

        if (!hide) {
            if(menu->browser.entries==capacity) {
                capacity+=16;
                entry_t *grown=realloc(menu->browser.list,(size_t)capacity*sizeof(entry_t));
                if(!grown) {
                    path_free(path);
                    browser_list_free(menu);
                    return true;
                }
                menu->browser.list=grown;
            }

            entry_t *entry = &menu->browser.list[menu->browser.entries++];

            entry->name = strdup(info.d_name);
            if (!entry->name) {
                path_free(path);
                browser_list_free(menu);
                return true;
            }

            if (info.d_type == DT_DIR) {
                entry->type = ENTRY_TYPE_DIR;
            } else if (file_has_extensions(entry->name, n64_rom_extensions)) {
                entry->type = ENTRY_TYPE_ROM;
            } else if (file_has_extensions(entry->name, disk_extensions)) {
                entry->type = ENTRY_TYPE_DISK;
            } else if (file_has_extensions(entry->name, patch_extensions)) {
                entry->type = ENTRY_TYPE_ROM_PATCH;
            } else if (file_has_extensions(entry->name, cheat_extensions)) {
                entry->type = ENTRY_TYPE_ROM_CHEAT;
            } else if (file_has_extensions(entry->name, emulator_extensions)) {
                entry->type = ENTRY_TYPE_EMULATOR;
                media_dir|=ES_ROMS;
            } else if (file_has_extensions(entry->name, save_extensions)) {
                entry->type = ENTRY_TYPE_SAVE;
            } else if (file_has_extensions(entry->name, lnra_extensions)) {
                entry->type = ENTRY_TYPE_LNRA;
            } else if (file_has_extensions(entry->name, image_extensions)) {
                entry->type = ENTRY_TYPE_IMAGE;
            } else if (file_has_extensions(entry->name, text_extensions)) {
                entry->type = ENTRY_TYPE_TEXT;
            } else if (file_has_extensions(entry->name, music_extensions)) {
                entry->type = ENTRY_TYPE_MUSIC;
            } else if (file_has_extensions(entry->name, archive_extensions)) {
                entry->type = ENTRY_TYPE_ARCHIVE;
            } else if (file_has_extensions(entry->name, rom_meta_extensions)) {
                entry->type = ENTRY_TYPE_ROM_META;
            } else {
                entry->type = ENTRY_TYPE_OTHER;
            }

            entry->presents_region=0;
            entry->size = info.d_size;
            entry->index = menu->browser.entries - 1;
        }

        result = dir_findnext(path_get(path), &info);
    }

    path_free(path);

    if (result < -1) {
        browser_list_free(menu);
        return true;
    }

    if (menu->browser.entries > 0) {
        menu->browser.selected = 0;
        menu->browser.entry = &menu->browser.list[menu->browser.selected];
    }

    if(menu->browser.entries>1) qsort(menu->browser.list, menu->browser.entries, sizeof(entry_t), compare_entry);

    if(media_dir&ES_ROMS) {
        es_reset_sources(media_dir);
        es_catalog_bind(menu->browser.list,menu->browser.entries);
    }
    /* The old popup never consumed these overrides but opened up to two
       INIs for every ROM. Resolve the selected file after the dwell only. */
    return false;
}

static bool reload_directory (menu_t *menu) {
    int selected = menu->browser.selected;

    if (menu->browser.archive ? load_archive(menu) : load_directory(menu)) {
        return true;
    }

    menu->browser.selected = selected;
    if(selected<0 && menu->browser.entries) menu->browser.selected=0;
    if (menu->browser.selected >= menu->browser.entries) {
        menu->browser.selected = menu->browser.entries - 1;
    }
    menu->browser.entry = menu->browser.selected >= 0 ? &menu->browser.list[menu->browser.selected] : NULL;

    return false;
}

static bool push_directory (menu_t *menu, char *directory, bool archive) {
    path_t *previous_directory = path_clone(menu->browser.directory);

    path_push(menu->browser.directory, directory);

    if (archive ? load_archive(menu) : load_directory(menu)) {
        path_free(menu->browser.directory);
        menu->browser.directory = previous_directory;
        return true;
    }

    path_free(previous_directory);

    return false;
}

static bool pop_directory (menu_t *menu) {
    path_t *previous_directory = path_clone(menu->browser.directory);

    path_pop(menu->browser.directory);

    if (load_directory(menu)) {
        path_free(menu->browser.directory);
        menu->browser.directory = previous_directory;
        return true;
    }

    for (uint16_t i = 0; i < menu->browser.entries; i++) {
        if (strcmp(menu->browser.list[i].name, path_last_get(previous_directory)) == 0) {
            menu->browser.selected = i;
            menu->browser.entry = &menu->browser.list[menu->browser.selected];
            break;
        }
    }

    path_free(previous_directory);

    return false;
}

static bool select_file (menu_t *menu, path_t *file) {
    path_t *previous_directory = path_clone(menu->browser.directory);

    path_free(menu->browser.directory);
    menu->browser.directory = path_clone(file);
    path_pop(menu->browser.directory);

    if (load_directory(menu)) {
        path_free(menu->browser.directory);
        menu->browser.directory = previous_directory;
        return true;
    }

    for (uint16_t i = 0; i < menu->browser.entries; i++) {
        if (strcmp(menu->browser.list[i].name, path_last_get(file)) == 0) {
            menu->browser.selected = i;
            menu->browser.entry = &menu->browser.list[menu->browser.selected];
            break;
        }
    }

    path_free(previous_directory);

    return false;
}

/* Retain the SD panel and its last row across file and system views. */

static bool reopen_pending = false;
static hub_t sd_hub;
static bool sd_open;

static int  popup_scroll       = 0;
/* Popup hold-B multi-mark: while B is held and the cursor sweeps (incl. C-scroll
   jumps), mark a range visually at once; commit to bookkeeping on release so the
   menu never stutters mid-sweep. */
static bool pop_multi      = false;
static bool pop_multi_add  = false;   /* add vs remove for the whole sweep */
static bool pop_start_fav  = false;   /* fav state of the entry where the hold began */
static int  pop_multi_lo   = 0;
static int  pop_multi_hi   = 0;
/* Horizontal scroll of the selected entry's (long) name — reset when selection moves. */
static int  popup_hscroll     = 0;
static int  popup_hscroll_sel = -1;

/* Set by view_browser_open_file_management(): open the popup at a specific ROM with
   the canonical File-management submenu already showing. */
static bool fm_requested = false;

/* Favorites changed in memory but not yet written to SD. toggle/range favorite no longer save
   per-toggle (that rewrote the whole ~946-entry favorites.ini each time = multi-second freeze);
   instead we flush ONCE when leaving the browser (view_browser_display, on any next_mode change).
   Also gives the "don't update until you exit" behavior. Caveat: cutting power while still IN the
   browser (without exiting) loses the pending toggles -- the normal R-to-grid exit flushes them. */
static bool fav_unsaved = false;

/* ---- Favorite/Unfavorite toggle ---- */
static char fav_toggle_label[24] = "Favorite";

/* ROMs and 64DD disks (.ndd) can both be favourited; a disk favourite stores type DISK
   so the grid routes it to the disk loader and identifies it from disk_info.id / filename. */
static bool entry_is_favoritable(int type) {
    return type == ENTRY_TYPE_ROM || type == ENTRY_TYPE_DISK;
}

static void update_fav_label(menu_t *menu) {
    sd_hub.fav=false;
    if (!menu->browser.entry || !entry_is_favoritable(menu->browser.entry->type)) {
        strncpy(fav_toggle_label, UI("Favorite", "Añadir a favoritos"), sizeof(fav_toggle_label) - 1);
        return;
    }
    path_t *p = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    bool is_fav = false;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
        if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && path_are_match(p, f->primary_path)) {
            is_fav = true; break;
        }
    }
    path_free(p);
    sd_hub.fav=is_fav;
    strncpy(fav_toggle_label, is_fav ? UI("Unfavorite", "Quitar de favoritos") : UI("Favorite", "Añadir a favoritos"), sizeof(fav_toggle_label) - 1);
}

static void toggle_favorite(menu_t *menu, void *arg) {
    if (!menu->browser.entry || !entry_is_favoritable(menu->browser.entry->type)) return;
    bool is_disk = (menu->browser.entry->type == ENTRY_TYPE_DISK);
    path_t *p = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    int fi = -1;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
        if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && path_are_match(p, f->primary_path)) {
            fi = k; break;
        }
    }
    if (fi >= 0) {
        bookkeeping_favorite_remove_nosave(&menu->bookkeeping, fi);
    } else {
        bookkeeping_favorite_add_nosave(&menu->bookkeeping, p, NULL,
            is_disk ? BOOKKEEPING_TYPE_DISK : BOOKKEEPING_TYPE_ROM);
    }
    path_free(p);
    update_fav_label(menu);
    rumble_favorite();
    fav_unsaved = true;   /* flushed once on browser exit (no per-toggle full-ini rewrite) */
}

/* ---- Pin/unpin a folder as a library tab ----
   Same folder-resolution convention as Fav/Unfav inside folder: a highlighted subfolder is
   the target; otherwise (browsing inside one, or a non-folder entry highlighted) the CURRENT
   directory is. */
static path_t *pin_target_folder(menu_t *menu) {
    if (menu->browser.entry && menu->browser.entry->type == ENTRY_TYPE_DIR) {
        return path_clone_push(menu->browser.directory, menu->browser.entry->name);
    }
    return path_clone(menu->browser.directory);
}

static bool target_library_pinned;

static int target_folder_slot;
static bool can_pin_directory;
static void update_pin_label(menu_t *menu) {
    path_t *p = pin_target_folder(menu);
    target_library_pinned = library_find_by_path(p) >= 0;
    target_folder_slot=folder_find(&menu->settings.folders,p->root);
    can_pin_directory=!path_is_root(p);
    if(menu->browser.folder_slot)
        hub_literal(sd_hub.library,sizeof(sd_hub.library),menu->settings.folders.path[menu->browser.folder_slot-1]);
    path_free(p);
}

static void toggle_pin_folder(menu_t *menu, void *arg) {
    (void)arg;
    path_t *p = pin_target_folder(menu);
    int idx = library_find_by_path(p);
    if (idx >= 0) {
        if(!library_remove(idx)) {
            path_free(p);
            menu_show_error(menu,UI("Could not save library tabs.","No se pudieron guardar las bibliotecas."));
            return;
        }
        view_grid_pin_change(idx,true);
        sound_play_effect(SFX_EXIT);
        path_free(p);
    } else if (library_add(NULL, p)) {
        view_grid_pin_change(library_count()-1,false);
        sound_play_effect(SFX_SETTING);
        path_free(p);
    } else {
        path_free(p);
        menu_show_error(menu, UI("Cannot pin. Check library limit and SD.", "No se pudo fijar. Revisa el límite y la SD."));
    }
    update_pin_label(menu);
}

/* Keep infrequent SD operations small on a 4 MiB console. */
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
static void show_properties (menu_t *menu, void *arg) {
    if (!menu->browser.entry) return;   /* empty folder: no entry to inspect */
    reopen_pending = true;
    menu->next_mode = menu->browser.entry->type == ENTRY_TYPE_ARCHIVED ? MENU_MODE_EXTRACT_FILE : MENU_MODE_FILE_INFO;
}

static void delete_entry (menu_t *menu, void *arg) {
    if (!menu->browser.entry) return;   /* empty folder: nothing selected to delete */
    path_t *path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    if (remove(path_get(path))) {
        menu->browser.valid = false;
        if (menu->browser.entry->type == ENTRY_TYPE_DIR) {
            menu_show_error(menu, UI("Couldn't delete directory\nDirectory might not be empty", "No se pudo borrar la carpeta.\nComprueba que esté vacía."));
        } else {
            menu_show_error(menu, UI("Couldn't delete file", "No se pudo borrar el archivo."));
        }
        path_free(path);
        return;
    }

    path_free(path);
    view_grid_files_changed(menu);

    if (reload_directory(menu)) {
        menu->browser.valid = false;
        menu_show_error(menu, UI("Couldn't refresh directory contents after delete operation", "No se pudo actualizar la carpeta tras el borrado."));
    }
}

static void extract_entry (menu_t *menu, void *arg) {
    if (!menu->browser.entry) return;   /* empty archive: nothing selected to extract */
    menu->load_pending.extract_file = true;
    menu->next_mode = MENU_MODE_EXTRACT_FILE;
}

static void set_default_directory (menu_t *menu, void *arg) {
    free(menu->settings.default_directory);
    menu->settings.default_directory = strdup(strip_fs_prefix(path_get(menu->browser.directory)));
    settings_save(&menu->settings);
}

/* Set the selected ROM as the power-on boot ROM and enable ROM boot. The directory is stored the
   same prefix-relative way as the default directory, so startup can rebuild the path. */
static void set_rom_boot (menu_t *menu, void *arg) {
    (void)arg;
    if (!menu->browser.entry || menu->browser.entry->type != ENTRY_TYPE_ROM) return;
    settings_t *s=&menu->settings;
    char *dir=strdup(strip_fs_prefix(path_get(menu->browser.directory)));
    char *name=strdup(menu->browser.entry->name);
    if(!dir || !name) {
        free(dir); free(name);
        hub_literal(sd_hub.error,sizeof(sd_hub.error),UI("Not enough memory","Falta memoria"));
        return;
    }
    char *old_path=s->rom_boot_path,*old_name=s->rom_boot_filename;
    bool fixed=s->rom_boot_enabled;
    int direct=s->direct_game;
    s->rom_boot_path=dir; s->rom_boot_filename=name;
    s->rom_boot_enabled=true; s->direct_game=0;
    settings_save(s);
    if(settings_write_failed()) {
        free(dir); free(name);
        s->rom_boot_path=old_path; s->rom_boot_filename=old_name;
        s->rom_boot_enabled=fixed; s->direct_game=direct;
        hub_literal(sd_hub.error,sizeof(sd_hub.error),UI("Could not save setting.","No se pudo guardar el ajuste."));
        return;
    }
    free(old_path); free(old_name);
}

/* Toggle ROM boot on/off, keeping whichever ROM was chosen. */
static void toggle_rom_boot (menu_t *menu, void *arg) {
    (void)arg;
    int direct=menu->settings.direct_game;
    menu->settings.rom_boot_enabled = !menu->settings.rom_boot_enabled;
    if(menu->settings.rom_boot_enabled) menu->settings.direct_game=0;
    settings_save(&menu->settings);
    if(settings_write_failed()) {
        menu->settings.rom_boot_enabled=!menu->settings.rom_boot_enabled;
        menu->settings.direct_game=direct;
        hub_literal(sd_hub.error,sizeof(sd_hub.error),UI("Could not save setting.","No se pudo guardar el ajuste."));
    }
}

/* Cycle the ROM-boot countdown length: 1,2,3,4,5,10,15 seconds. */
static void cycle_rom_boot_countdown (menu_t *menu, void *arg) {
    (void)arg;
    static const int opts[] = { 1, 2, 3, 4, 5, 10, 15 };
    const int n = (int)(sizeof(opts) / sizeof(opts[0]));
    int idx = 0;
    for (int i = 0; i < n; i++) if (opts[i] == menu->settings.rom_boot_countdown_sec) { idx = i; break; }
    menu->settings.rom_boot_countdown_sec = opts[(idx + 1) % n];
    settings_save(&menu->settings);
    if(settings_write_failed()) {
        menu->settings.rom_boot_countdown_sec=opts[idx];
        hub_literal(sd_hub.error,sizeof(sd_hub.error),UI("Could not save setting.","No se pudo guardar el ajuste."));
    }
}

/* ===================== On-screen keyboard (Rename / Create folder) =====================
   A small modal text-entry widget driven from File management. While active it owns input and
   the screen: process()/draw() early-return into it. Buttons follow the standard action bar --
   A = type the highlighted key, B = backspace, START = OK, Z = cancel; the D-pad/stick move the
    highlight. L/R edit the insertion point independently. */
enum { KB_LIBRARY=3, KB_FOLDER_TAB=4 };
static int kb_mode, kb_tab_index;
static bool kb_changed;
static char kb_text[256] = "";
static int  kb_len, kb_pos;  /* UTF-8 byte offsets, always at character boundaries */
static int  kb_sel = 0;             /* index into kb_layout of the highlighted key */
static bool kb_caps = true;

/* Ten columns, with a separate action row reachable from the D-pad. */
enum { KK_CHAR, KK_SHIFT, KK_SPACE, KK_DEL, KK_CLEAR, KK_OK };
typedef struct { uint8_t row, col, wcols, kind; char ch; } kb_key_t;
static const kb_key_t kb_layout[] = {
    {0,0,1,KK_CHAR,'1'},{0,1,1,KK_CHAR,'2'},{0,2,1,KK_CHAR,'3'},{0,3,1,KK_CHAR,'4'},{0,4,1,KK_CHAR,'5'},
    {0,5,1,KK_CHAR,'6'},{0,6,1,KK_CHAR,'7'},{0,7,1,KK_CHAR,'8'},{0,8,1,KK_CHAR,'9'},{0,9,1,KK_CHAR,'0'},
    {1,0,1,KK_CHAR,'Q'},{1,1,1,KK_CHAR,'W'},{1,2,1,KK_CHAR,'E'},{1,3,1,KK_CHAR,'R'},{1,4,1,KK_CHAR,'T'},
    {1,5,1,KK_CHAR,'Y'},{1,6,1,KK_CHAR,'U'},{1,7,1,KK_CHAR,'I'},{1,8,1,KK_CHAR,'O'},{1,9,1,KK_CHAR,'P'},
    {2,0,1,KK_CHAR,'A'},{2,1,1,KK_CHAR,'S'},{2,2,1,KK_CHAR,'D'},{2,3,1,KK_CHAR,'F'},{2,4,1,KK_CHAR,'G'},
    {2,5,1,KK_CHAR,'H'},{2,6,1,KK_CHAR,'J'},{2,7,1,KK_CHAR,'K'},{2,8,1,KK_CHAR,'L'},
    {3,1,1,KK_CHAR,'Z'},{3,2,1,KK_CHAR,'X'},{3,3,1,KK_CHAR,'C'},{3,4,1,KK_CHAR,'V'},{3,5,1,KK_CHAR,'B'},
    {3,6,1,KK_CHAR,'N'},{3,7,1,KK_CHAR,'M'},{3,9,1,KK_CHAR,'-'},
    {4,0,2,KK_SHIFT,0},{4,2,6,KK_SPACE,' '},{4,8,1,KK_CHAR,'.'},{4,9,1,KK_CHAR,'_'},
    {5,0,3,KK_DEL,0},{5,3,4,KK_CLEAR,0},{5,7,3,KK_OK,0},
};
#define KB_NKEYS  ((int)(sizeof(kb_layout) / sizeof(kb_layout[0])))
#define KB_COLS   10
#define KB_NROWS  6

static void kb_open (menu_t *menu, int mode) {
    kb_mode = mode;
    kb_sel = 0;
    kb_caps = true;
    if (mode == 1 && menu->browser.entry) {           /* rename: pre-fill the current name */
        strncpy(kb_text, menu->browser.entry->name, sizeof(kb_text) - 1);
        kb_text[sizeof(kb_text) - 1] = '\0';
    } else {
        kb_text[0] = '\0';
    }
    kb_changed=false;
    kb_pos=kb_len=(int)strlen(kb_text);
    if(mode==1 && menu->browser.entry && menu->browser.entry->type!=ENTRY_TYPE_DIR) {
        char *dot=strrchr(kb_text,'.');
        if(dot && dot!=kb_text)kb_pos=(int)(dot-kb_text);
    }
    sound_play_effect(SFX_SETTING);
}

static void kb_open_tab(int mode,int index,const char *label) {
    kb_mode=mode; kb_tab_index=index;
    kb_caps=true; kb_sel=0; kb_changed=false;
    hub_literal(kb_text,TAB_NAME_BYTES,label);
    kb_pos=kb_len=strlen(kb_text);
    sound_play_effect(SFX_SETTING);
}
void view_edit_library_title(menu_t *menu,int index) {
    (void)menu;
    library_t *lib=library_get(index);
    if(lib) kb_open_tab(KB_LIBRARY,index,library_title(lib));
}
bool view_library_editor_active(void) { return kb_mode==KB_LIBRARY; }

static int kb_prev(int p) {
    if(p) do { --p; } while(p && (kb_text[p]&0xc0)==0x80);
    return p;
}

static void kb_insert (char c) {
    if(kb_len >= (kb_mode>=KB_LIBRARY ? TAB_NAME_BYTES : (int)sizeof(kb_text))-1) return;
    memmove(kb_text+kb_pos+1,kb_text+kb_pos,kb_len-kb_pos+1);
    kb_text[kb_pos++]=c;
    kb_len++; kb_changed=true;
}
static void kb_delete(void) {
    if(!kb_pos) return;
    int a=kb_prev(kb_pos);
    memmove(kb_text+a,kb_text+kb_pos,kb_len-kb_pos+1);
    kb_len-=kb_pos-a; kb_pos=a; kb_changed=true;
}
static void kb_commit (menu_t *menu) {
    int mode = kb_mode;
    while (kb_len > 0 && kb_text[kb_len - 1] == ' ') kb_text[--kb_len] = '\0';   /* trim trailing spaces */
    if(mode>=KB_LIBRARY) {
        /* Return before any FatFs action, even when resetting a label. */
        kb_mode=0;
        if(!kb_changed) { sound_play_effect(SFX_EXIT); return; }
        const char *label=kb_text;
        while(*label==' ') label++;
        bool saved=mode==KB_LIBRARY ? library_rename_tab(kb_tab_index,label) :
            settings_folder_alias(&menu->settings,kb_tab_index,label);
        if(!saved) {
            menu->error_return_mode=mode==KB_LIBRARY ? MENU_MODE_GAMES_GRID : MENU_MODE_BROWSER;
            menu_show_error(menu,UI("Could not save tab name.","No se pudo guardar el nombre de la pestaña."));
        } else sound_play_effect(SFX_ENTER);
        return;
    }
    if (!kb_len || (mode==1 && menu->browser.entry &&
        !strcmp(kb_text,menu->browser.entry->name))) { kb_mode = 0; sound_play_effect(SFX_EXIT); return; }       /* empty -> cancel */

    path_t *dst = path_clone_push(menu->browser.directory, kb_text);
    bool exists = file_exists(path_get(dst));
    bool ok = false;
    if (mode == 1) {                                   /* rename via fatfs (libc rename() unhooked) */
        if (menu->browser.entry && !exists) {
            path_t *src = path_clone_push(menu->browser.directory, menu->browser.entry->name);
            ok = (f_rename(strip_fs_prefix(path_get(src)), strip_fs_prefix(path_get(dst))) == FR_OK);
            if(ok)view_grid_files_changed(menu);
            path_free(src);
        }
    } else {                                           /* create folder */
        if (!exists) ok = (f_mkdir(strip_fs_prefix(path_get(dst))) == FR_OK);
    }
    path_free(dst);
    kb_mode = 0;
    if (exists) { menu_show_error(menu, UI("A file or folder with that name\nalready exists.", "Ya existe una carpeta o un archivo\ncon ese nombre.")); return; }
    if (!ok)    { menu_show_error(menu, mode == 1 ? UI("Rename failed.", "No se pudo cambiar el nombre.") : UI("Couldn't create folder.", "No se pudo crear la carpeta.")); return; }
    if (reload_directory(menu)) { menu->browser.valid = false; }
    sound_play_effect(SFX_ENTER);
}

/* Twice the column centre keeps staggered vertical navigation integral. */
static int kb_center(const kb_key_t *k) {return 2*k->col+k->wcols;}
static void kb_nav(int dy,int dx) {
    const kb_key_t *cur=&kb_layout[kb_sel];
    int best=kb_sel,dist=100;
    for(int i=0;i<KB_NKEYS;i++){
        const kb_key_t *k=&kb_layout[i];
        if(k->row!=cur->row+dy)continue;
        int d=kb_center(k)-kb_center(cur);
        if(dx && dx*d<=0)continue;
        if(d<0)d=-d;
        if(d<dist){best=i;dist=d;}
    }
    if(best!=kb_sel){kb_sel=best;sound_play_effect(SFX_CURSOR);}
}
static char kb_char(const kb_key_t *k) {
    char c=k->ch;
    return !kb_caps && c>='A' && c<='Z' ? c-'A'+'a' : c;
}
static void kb_process (menu_t *menu) {
    if(menu->actions.options){kb_mode=0;sound_play_effect(SFX_EXIT);return;}
    if(menu->actions.tab_prev || menu->actions.tab_next){
        int p=kb_pos;
        if(menu->actions.tab_prev)p=kb_prev(p);
        else if(p<kb_len)do {p++;} while((kb_text[p]&0xc0)==0x80);
        if(kb_pos!=p){kb_pos=p;sound_play_effect(SFX_CURSOR);}
        return;
    }
    if      (menu->actions.go_up)    kb_nav(-1, 0);
    else if (menu->actions.go_down)  kb_nav(+1, 0);
    else if (menu->actions.go_left)  kb_nav(0, -1);
    else if (menu->actions.go_right) kb_nav(0, +1);
    const kb_key_t *k=&kb_layout[kb_sel];
    if(menu->actions.settings || (menu->actions.enter && k->kind==KK_OK)){
        kb_commit(menu);return;
    }
    if(menu->actions.back || (menu->actions.enter && k->kind==KK_DEL))kb_delete();
    else if(!menu->actions.enter)return;
    else if(k->kind==KK_SHIFT){kb_caps=!kb_caps;sound_play_effect(SFX_SETTING);return;}
    else if(k->kind==KK_CLEAR){kb_len=kb_pos=kb_text[0]=0;kb_changed=true;}
    else kb_insert(kb_char(k));
    sound_play_effect(SFX_CURSOR);
}
/* Show enough context on either side while keeping the caret on screen.
 * Sanitize RDPQ escape characters only in the display copy. */
static void kb_display_text(char *dst,int cap) {
    int a=kb_pos;
    for(int i=0;i<15 && a;i++)a=kb_prev(a);
    snprintf(dst,cap,"%s%.*s|%s",a?"...":"",kb_pos-a,kb_text+a,kb_text+kb_pos);
    hub_literal(dst,cap,dst);
}

static void kb_popup_draw (void) {
    const int KW = 35, KH = 26, GX = 5, GY = 6, PAD = 18;
    int grid_w     = KB_COLS * KW + (KB_COLS - 1) * GX;
    int grid_total = KB_NROWS * KH + (KB_NROWS - 1) * GY;
    int box_w = grid_w + PAD * 2;
    int box_h = PAD + 22 + 8 + 28 + 14 + grid_total + PAD;
    ui_components_dialog_draw(box_w, box_h);

    int bx0 = DISPLAY_CENTER_X - box_w / 2;
    int by0 = DISPLAY_CENTER_Y - box_h / 2;
    int cx0 = bx0 + PAD;
    int interior_w = box_w - PAD * 2;

    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = interior_w, .align = ALIGN_CENTER },
                    FNT_DEFAULT, cx0, by0 + PAD + 14, kb_mode>=KB_LIBRARY ? UI("Rename tab","Renombrar pestaña") :
                    kb_mode == 2 ? UI("New folder", "Nueva carpeta") : UI("Rename", "Cambiar nombre"));

    int fy0 = by0 + PAD + 22 + 8;
    int fy1 = fy0 + 28;
    ui_components_border_draw(cx0 - 1, fy0 - 1, cx0 + interior_w + 1, fy1 + 1);
    char disp[260];
    if(kb_mode>=KB_LIBRARY && !kb_len)
        strcpy(disp,UI("Automatic name","Nombre automático"));
    else kb_display_text(disp,sizeof disp);
    rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = interior_w - 12, .align = ALIGN_LEFT, .wrap = WRAP_ELLIPSES },
                    FNT_DEFAULT, cx0 + 6, fy0 + 19, disp);

    int gx0 = DISPLAY_CENTER_X - grid_w / 2;
    int gy0 = fy1 + 14;
    for (int i = 0; i < KB_NKEYS; i++) {
        const kb_key_t *k = &kb_layout[i];
        int kx = gx0 + k->col * (KW + GX);
        int kw = k->wcols * KW + (k->wcols - 1) * GX;
        int ky = gy0 + k->row * (KH + GY);
        if (i == kb_sel)
            ui_components_box_draw(kx, ky, kx + kw, ky + KH, CONTEXT_MENU_HIGHLIGHT_COLOR);
        char key[2]={kb_char(k),0};
        const char *label=k->kind==KK_SHIFT ? UI("Shift","Mayús.") :
            k->kind==KK_SPACE ? UI("Space","Espacio") :
            k->kind==KK_DEL ? UI("Delete","Borrar") :
            k->kind==KK_CLEAR ? UI("Clear","Vaciar") :
            k->kind==KK_OK ? UI("Enter","Intro") : key;
        rdpq_text_print(&(rdpq_textparms_t){.style_id=k->kind==KK_OK?STL_YELLOW:STL_DEFAULT,
            .width=kw,.align=ALIGN_CENTER}, FNT_DEFAULT,kx,ky+18,label);
    }
}

void view_library_editor_input(menu_t *menu) { kb_process(menu); }

void view_library_editor_draw(menu_t *menu,surface_t *display) {
    rdpq_attach(display,NULL);
    if(kb_mode>=KB_LIBRARY) ui_components_background_draw();
    else view_games_grid_draw_background(menu,display);
    kb_popup_draw();
    ui_components_actions_bar_buttons_draw(UI("A: Select","A: Elegir"), UI("B: Delete","B: Borrar"),
        UI("S: OK","S: Aceptar"), "L: / R  Cursor", UI("Z: Cancel","Z: Cancelar"));
    rdpq_detach_show();
}

static void rename_entry (menu_t *menu, void *arg) {
    (void)arg;
    if (!menu->browser.entry) return;
    kb_open(menu, 1);
}

static void create_folder (menu_t *menu, void *arg) {
    (void)arg;
    kb_open(menu, 2);
}

static void set_menu_next_mode (menu_t *menu, void *arg) {
    /* The snapshot reopen restores the exact chain (incl. Extra -> Hardware), so
       no per-mode bookkeeping is needed here any more. */
    reopen_pending = true;
    menu->next_mode = (menu_mode_t) (arg);
}

/* ---- Link-pick mode --------------------------------------------------------------------
   "Link disc (64DD)" arms this on the selected ROM/disc; the browser then stays put and the
   user navigates the WHOLE filesystem freely. The NEXT ROM (if the source was a disc) or disc
   (if the source was a ROM) opened with A is paired with the source as a combined disk+cart
   favourite (primary=disc, secondary=ROM) and booted via load_disk -- NOT launched standalone.
   The base ROM does NOT have to live in the disc's folder. R cancels. */
static bool    link_pick_active     = false;
static bool    link_pick_src_is_disc = false;
static path_t *link_pick_src        = NULL;
static char    link_pick_name[64]   = "";

/* Grid-origin link: when the disc is already a favorite, persist the chosen base ROM as a
   disclink entry (keyed by disc code) and boot that existing favorite -- no duplicate favorite.
   This is THE disc->ROM link setting, not an override. */
static bool    link_pick_disclink   = false;
static char    link_pick_disc_code[5] = "";
static int     link_pick_disc_fav   = -1;

/* Cross-view hand-off: the grid arms a link-pick before switching to MENU_MODE_BROWSER, but
   view_browser_init() cancels any stale link-pick on entry -- so stash the request here and
   consume it AFTER that cancel. (No path needed: disclink mode boots by favorite id.) */
static bool    lp_pending           = false;
static char    lp_pending_name[64]  = "";
static char    lp_pending_code[5]   = "";
static int     lp_pending_fav       = -1;

static void cancel_link_pick (void) {
    link_pick_active = false;
    if (link_pick_src) { path_free(link_pick_src); link_pick_src = NULL; }
    link_pick_name[0] = '\0';
    link_pick_disclink = false;
    link_pick_disc_code[0] = '\0';
    link_pick_disc_fav = -1;
}

static void start_link_pick (menu_t *menu, void *arg) {
    (void)arg;
    if (!menu->browser.entry || !entry_is_favoritable(menu->browser.entry->type)) return;
    if (link_pick_src) { path_free(link_pick_src); link_pick_src = NULL; }
    link_pick_src = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    link_pick_src_is_disc = (menu->browser.entry->type == ENTRY_TYPE_DISK);
    strncpy(link_pick_name, menu->browser.entry->name, sizeof(link_pick_name) - 1);
    link_pick_name[sizeof(link_pick_name) - 1] = '\0';
    link_pick_active = true;
    /* Stay in the rainbow popup -- the popup process/draw paths now handle link-pick (A links
       the complementary-type file, B goes up, R cancels) and show the LINK banner. The context
       menu closes when this fires. */
}

/* Grid hand-off: arm a disc->base-ROM link-pick that survives the upcoming view_browser_init().
   The browser opens in full-list link-pick mode; the next ROM opened is stored as the disc's
   base (disclink, keyed by disc_code) and the disc favorite (disc_fav_id) boots combined. */
void view_browser_request_link_pick (const char *disc_name, const char *disc_code, int disc_fav_id) {
    strncpy(lp_pending_name, disc_name ? disc_name : "disc", sizeof lp_pending_name - 1);
    lp_pending_name[sizeof lp_pending_name - 1] = '\0';
    strncpy(lp_pending_code, disc_code ? disc_code : "", sizeof lp_pending_code - 1);
    lp_pending_code[sizeof lp_pending_code - 1] = '\0';
    lp_pending_fav = disc_fav_id;
    lp_pending = true;
}

/* Pair the link-pick source with the just-opened target file and boot combined. */
static void finish_link_pick (menu_t *menu) {
    /* Grid-origin disc: store the disc->ROM link (disclink) and boot the existing disc favorite
       combined -- no duplicate favorite, and load_disk resolves the base from disclink. */
    if (link_pick_disclink) {
        path_t *rom = path_clone_push(menu->browser.directory, menu->browser.entry->name);
        disclink_store(menu->storage_prefix, link_pick_disc_code, path_get(rom));
        path_free(rom);
        int fav = link_pick_disc_fav;
        cancel_link_pick();
        menu->load.load_history_id  = -1;
        menu->load.load_favorite_id = fav;
        menu->next_mode = MENU_MODE_LOAD_DISK;   /* combined disk+cart boot via disclink */
        sound_play_effect(SFX_ENTER);
        return;
    }
    path_t *target = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    path_t *disc = link_pick_src_is_disc ? link_pick_src : target;   /* primary = disc */
    path_t *rom  = link_pick_src_is_disc ? target : link_pick_src;   /* secondary = ROM */
    bookkeeping_favorite_add(&menu->bookkeeping, disc, rom, BOOKKEEPING_TYPE_DISK);
    bookkeeping_save(&menu->bookkeeping);
    int fi = -1;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
        if (f->bookkeeping_type == BOOKKEEPING_TYPE_DISK && f->primary_path &&
            path_are_match(disc, f->primary_path)) { fi = k; break; }
    }
    path_free(target);
    cancel_link_pick();
    menu->load.load_history_id  = -1;
    menu->load.load_favorite_id = fi;
    menu->next_mode = MENU_MODE_LOAD_DISK;   /* combined disk+cart boot */
    sound_play_effect(SFX_ENTER);
}

/* Default-directory line shown at the bottom of the File management submenu
   (full path, not truncated). */
static char fm_dir_label[256] = "Default dir: /";

/* Cut/copy + paste between directories. fop_pending: 0=none, 1=copy, 2=move. The source path
   is captured when Copy/Move is chosen; "Paste here" executes into the current directory. */
static int     fop_pending = 0;
static path_t *fop_src     = NULL;
static char    fop_name[256] = "";
static char    fm_paste_label[300] = "";   /* dynamic "<Move|Copy> here" entry; "" = hidden separator */
static char    fm_rb_set_label[24]    = "";                /* "Set ROM boot" for ROM entries; "" hides it */
static char    fm_rb_toggle_label[28] = "ROM boot: Disabled";
static char    fm_rb_countdown_label[36] = "ROM boot countdown: 5s";
/* Incremental copy: the byte-copy can't run inside the menu action (calling display_get()
   mid-action deadlocks the RSP), and a blocking copy would freeze the UI. Instead process()
   drives it across frames: phase 1 opens + measures (draw paints 0%), phase 2 copies a capped
   budget per frame so the progress bar animates and B: Cancel stays responsive. */
static int     fcopy_phase = 0;            /* 0=idle, 1=open+measure, 2=copying */
static path_t *fcopy_dest  = NULL;

static void update_dynamic_labels(menu_t *menu) {
    hub_literal(fm_dir_label,sizeof(fm_dir_label),menu->settings.default_directory ? menu->settings.default_directory : "/");
    hub_literal(fm_paste_label,sizeof(fm_paste_label),fop_pending ? fop_name : "");

    snprintf(fm_rb_set_label, sizeof(fm_rb_set_label), "%s",
             (menu->browser.entry && menu->browser.entry->type == ENTRY_TYPE_ROM) ? UI("Set fixed game", "Fijar juego de inicio") : "");
    snprintf(fm_rb_toggle_label, sizeof(fm_rb_toggle_label), UI("Fixed game: %s", "Juego fijo: %s"),
             menu->settings.rom_boot_enabled ? UI("Enabled", "Sí") : UI("Disabled", "No"));
    snprintf(fm_rb_countdown_label, sizeof(fm_rb_countdown_label), UI("ROM boot countdown: %ds", "Espera de inicio: %d s"),
             menu->settings.rom_boot_countdown_sec);
    update_fav_label(menu);
    update_pin_label(menu);

}

/* Capture the selected entry as the source for a pending Copy (1) or Move (2). */
static void file_op_set(menu_t *menu, int op) {
    if (!menu->browser.entry) return;
    if (fop_src) { path_free(fop_src); fop_src = NULL; }
    fop_src = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    strncpy(fop_name, menu->browser.entry->name, sizeof(fop_name) - 1);
    fop_name[sizeof(fop_name) - 1] = '\0';
    fop_pending = op;
    sound_play_effect(SFX_SETTING);
}
static void file_op_copy(menu_t *menu, void *arg) { (void)arg; file_op_set(menu, 1); }
static void file_op_move(menu_t *menu, void *arg) { (void)arg; file_op_set(menu, 2); }

/* Incremental copy state, driven per-frame from process() so the bar animates and B can cancel. */
static FILE *fcopy_in    = NULL;
static FILE *fcopy_out   = NULL;
static long  fcopy_total = 0;
static long  fcopy_done  = 0;

/* Close handles + release the pending-op state. keep_dest=false removes a partial/cancelled copy
   (the SOURCE is never touched, so cancelling is always safe). */
static void fcopy_cleanup(bool keep_dest) {
    if (fcopy_in)  { fclose(fcopy_in);  fcopy_in  = NULL; }
    if (fcopy_out) { fclose(fcopy_out); fcopy_out = NULL; }
    if (fcopy_dest) {
        if (!keep_dest) remove(path_get(fcopy_dest));
        path_free(fcopy_dest); fcopy_dest = NULL;
    }
    if (fop_src) { path_free(fop_src); fop_src = NULL; }
    fop_pending = 0;
    fcopy_phase = 0;
    fcopy_total = fcopy_done = 0;
}

/* Execute the pending op into the current directory. Move = f_rename (instant; libdragon does not
   hook libc rename(), so use fatfs directly). Copy hands off to process() for an incremental,
   cancellable copy with a progress bar. */
static void file_op_paste(menu_t *menu, void *arg) {
    (void)arg;
    if (!fop_pending || !fop_src || fcopy_phase) return;
    path_t *dest = path_clone_push(menu->browser.directory, fop_name);
    if (file_exists(path_get(dest))) {              /* never silently overwrite */
        menu_show_error(menu, UI("A file with that name already\nexists in this folder.", "Ya hay un archivo con ese nombre\nen esta carpeta."));
        path_free(dest);
        return;
    }
    if (fop_pending == 1) {
        /* Copy: defer to process() so the draw loop animates the progress bar. */
        if (fcopy_dest) path_free(fcopy_dest);
        fcopy_dest  = dest;
        fcopy_phase = 1;
        return;
    }
    /* Move: instant same-volume rename. f_rename takes fatfs paths (strip the "sd:" prefix). */
    bool ok = (f_rename(strip_fs_prefix(path_get(fop_src)),
                        strip_fs_prefix(path_get(dest))) == FR_OK);
    path_free(dest);
    if (!ok) { menu_show_error(menu, UI("Move failed.", "No se pudo mover.")); return; }
    view_grid_files_changed(menu);
    path_free(fop_src); fop_src = NULL;             /* one paste per Copy/Move; re-Copy to paste again */
    fop_pending = 0;
    if (reload_directory(menu)) { menu->browser.valid = false; }
    sound_play_effect(SFX_ENTER);
}

/* Incremental copy, driven from process(). Phase 1: open + measure (draw 0% first). Phase 2: copy
   a capped budget per frame so the bar animates and B: Cancel stays responsive. */
static void file_copy_step(menu_t *menu) {
    if (fcopy_phase == 1) {
        fcopy_in  = fopen(path_get(fop_src), "rb");
        fcopy_out = fcopy_in ? fopen(path_get(fcopy_dest), "wb") : NULL;
        if (!fcopy_in || !fcopy_out) { fcopy_cleanup(false); menu_show_error(menu, UI("Copy failed (open).", "Error al abrir para copiar.")); return; }
        fseek(fcopy_in, 0, SEEK_END); fcopy_total = ftell(fcopy_in); fseek(fcopy_in, 0, SEEK_SET);
        fcopy_done  = 0;
        fcopy_phase = 2;
        return;                                     /* one frame at 0% before the first chunk */
    }
    if (menu->actions.back) {                       /* B: Cancel -- safe, source is untouched */
        fcopy_cleanup(false);
        if (reload_directory(menu)) { menu->browser.valid = false; }
        sound_play_effect(SFX_EXIT);
        return;
    }
    void *buf = view_grid_idle_scratch();
    long budget = 512 * 1024;                       /* per-frame cap keeps the bar/cancel responsive */
    while (budget > 0) {
        size_t n = fread(buf, 1, BROWSER_COPY_CHUNK, fcopy_in);
        if (n == 0) break;
        if (fwrite(buf, 1, n, fcopy_out) != n) {    /* write error (e.g. card full) */
            fcopy_cleanup(false);
            menu_show_error(menu, UI("Copy failed (write).", "Error al escribir la copia."));
            if (reload_directory(menu)) { menu->browser.valid = false; }
            return;
        }
        fcopy_done += (long)n; budget -= (long)n;
    }
    if (ferror(fcopy_in)) { fcopy_cleanup(false); menu_show_error(menu, UI("Copy failed (read).", "Error al leer el original.")); return; }
    if (feof(fcopy_in) || fcopy_done >= fcopy_total) {
        fcopy_cleanup(true);                        /* keep the finished copy */
        view_grid_files_changed(menu);
        if (reload_directory(menu)) { menu->browser.valid = false; }
        sound_play_effect(SFX_ENTER);
    }
}

/* Set on first B press at root; second B press navigates to grid */
static bool root_b_primed = false;

/* B-hold state — module-level so view_browser_init can reset them on entry */
static int  b_hold = 0;

/* Ignore the first B release after entering the browser (or after a context menu
   closes) so B held in another mode/context doesn't ghost-pop the directory. */
static bool b_skip_release = false;

/* Mark (add=true) or unmark every ROM entry in the inclusive index range as a
   favorite. Used by hold-B multi-select so C-button fast-scroll, which jumps the
   selection several rows per frame, still catches every entry it skips over. */
static void mark_range_favorite(menu_t *menu, int lo, int hi, bool add) {
    if (lo > hi) { int t = lo; lo = hi; hi = t; }
    if (lo < 0) lo = 0;
    if (hi >= menu->browser.entries) hi = menu->browser.entries - 1;
    for (int i = lo; i <= hi; i++) {
        if (!entry_is_favoritable(menu->browser.list[i].type)) continue;
        bool is_disk = (menu->browser.list[i].type == ENTRY_TYPE_DISK);
        path_t *p = path_clone_push(menu->browser.directory, menu->browser.list[i].name);
        int fi = -1;
        for (int k = 0; k < FAVORITES_COUNT; k++) {
            bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
            if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && path_are_match(p, f->primary_path)) { fi = k; break; }
        }
        if (add && fi < 0) {
            bookkeeping_favorite_add_nosave(&menu->bookkeeping, p, NULL,
                is_disk ? BOOKKEEPING_TYPE_DISK : BOOKKEEPING_TYPE_ROM);
            fav_unsaved = true;
        } else if (!add && fi >= 0) {
            bookkeeping_favorite_remove_nosave(&menu->bookkeeping, fi);
            fav_unsaved = true;
        }
        path_free(p);
    }
}

/* Boot the selected ROM straight away, bypassing the Game settings view. */
static void launch_game(menu_t *menu, void *arg) {
    if (!menu->browser.entry || menu->browser.entry->type != ENTRY_TYPE_ROM) {
        return;
    }
    menu->load.load_history_id = -1;
    menu->load.load_favorite_id = -1;
    menu->load_pending.launch_rom = true;
    menu->next_mode = MENU_MODE_LOAD_ROM;
}

/* Launch the selected 64DD disk. An UNLINKED expansion disk (E-prefix code -- it needs a base
   cartridge, e.g. the F-Zero X Expansion Kit) can't boot standalone, so OFFER TO LINK it (arm the
   link-pick: browse anywhere for the base) instead of black-screening -- mirrors the grid's
   launch_favorite. A disk already linked via a disclink override OR a combined favorite boots
   normally (load_disk resolves the base). */
static void launch_disk(menu_t *menu) {
    if (!menu->browser.entry || menu->browser.entry->type != ENTRY_TYPE_DISK) return;
    /* Disk game code from a "NUD-CCCC-..." filename (real .ndd carry it verbatim). */
    char code[5] = "";
    const char *nud = strstr(menu->browser.entry->name, "NUD-");
    if (nud && strlen(nud) >= 8) { memcpy(code, nud + 4, 4); code[4] = '\0'; }
    if (code[0] == 'E') {                       /* expansion disk -> needs a base cartridge */
        path_t *dp = path_clone_push(menu->browser.directory, menu->browser.entry->name);
        bool linked = disclink_has(menu->storage_prefix, code);
        for (int k = 0; !linked && k < FAVORITES_COUNT; k++) {
            bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
            if (f->bookkeeping_type == BOOKKEEPING_TYPE_DISK && f->primary_path &&
                path_are_match(dp, f->primary_path) && path_has_value(f->secondary_path)) linked = true;
        }
        path_free(dp);
        if (!linked) {                          /* not linked -> offer to link it */
            start_link_pick(menu, NULL);
            sound_play_effect(SFX_ENTER);
            return;
        }
    }
    menu->next_mode = MENU_MODE_LOAD_DISK;
    sound_play_effect(SFX_ENTER);
}

/* Context-menu wrapper: launch the selected 64DD disk (handles the expansion-disc link-pick). */
static void disk_launch_action(menu_t *menu, void *arg) { (void)arg; launch_disk(menu); }

/* Open the Game settings view (the former load-ROM screen) for the selected ROM. */
static void open_game_settings(menu_t *menu, void *arg) {
    if (!menu->browser.entry || menu->browser.entry->type != ENTRY_TYPE_ROM) {
        return;
    }
    menu->load.load_history_id = -1;
    menu->load.load_favorite_id = -1;
    reopen_pending = true;
    menu->next_mode = MENU_MODE_LOAD_ROM;
}

static void toggle_file_size(menu_t *menu, void *arg) {
    menu->settings.show_file_size = !menu->settings.show_file_size;
    settings_save(&menu->settings);

}

/* Clear all 64DD disc->base links (deletes the disclink files). The expansion-disc picker
   re-links on the next launch, so this is the "start fresh" reset for disc linking. */
static void clear_disc_links (menu_t *menu, void *arg) {
    (void)arg;
    disclink_clear_all(menu->storage_prefix);
    sound_play_effect(SFX_SETTING);
}

/* ---- Fav / Unfav every ROM inside the selected folder ----
   Runs incrementally across frames so the "Working" popup can show a real
   progress bar: frame 1 shows the box, frame 2 enumerates the folder, then a
   few ROMs are (un)favourited per frame until done. */
static int      folder_fav_pending = 0;    /* +1 = fav, -1 = unfav, 0 = idle (set by action) */
static bool     folder_fav_working = false;/* operation in progress (drives the popup) */
static bool     folder_fav_scanned = false;/* enumeration complete */
static bool     folder_fav_add     = false;/* direction, latched at scan time */
static path_t  *folder_fav_path    = NULL;
static path_t **folder_fav_roms    = NULL; /* enumerated ROM paths */
static int      folder_fav_total   = 0;
static int      folder_fav_done    = 0;

static void folder_fav_begin(menu_t *menu, int dir) {
    if (folder_fav_path) path_free(folder_fav_path);
    if (menu->browser.entry && menu->browser.entry->type == ENTRY_TYPE_DIR) {
        /* A subfolder is selected: favorite the ROMs inside THAT folder. */
        folder_fav_path = path_clone_push(menu->browser.directory, menu->browser.entry->name);
    } else {
        /* No folder selected (you're browsing inside one): favorite the CURRENT folder's ROMs. */
        folder_fav_path = path_clone(menu->browser.directory);
    }
    folder_fav_pending = dir;
    folder_fav_working = false;
    folder_fav_scanned = false;
    folder_fav_total   = 0;
    folder_fav_done    = 0;
    debugf("[FOLDERFAV] queued %s of '%s'\n", dir > 0 ? "FAV" : "UNFAV",
           folder_fav_path ? path_get(folder_fav_path) : "(null)");
}
static void fav_inside_folder(menu_t *menu, void *arg)   { (void)arg; folder_fav_begin(menu,  1); }
static void unfav_inside_folder(menu_t *menu, void *arg) { (void)arg; folder_fav_begin(menu, -1); }

/* Phase 1 (one frame): collect every non-hidden ROM path WITHOUT writing the SD.
   Writing favorites.ini mid-enumeration corrupts the FatFs iterator (re-yields
   entries → duplicates), so all paths are gathered first. */
static void folder_fav_scan(void) {
    folder_fav_add = (folder_fav_pending > 0);
    folder_fav_roms = NULL; folder_fav_total = 0; folder_fav_done = 0;
    if (!folder_fav_path) { folder_fav_scanned = true; return; }

    int cap = 0;
    dir_t info;
    int r = dir_findfirst(path_get(folder_fav_path), &info);
    while (r == 0) {
        if (info.d_type != DT_DIR &&
            (file_has_extensions(info.d_name, n64_rom_extensions) ||
             file_has_extensions(info.d_name, disk_extensions))) {     /* include .ndd 64DD disks */
            path_t *rom = path_try_child(folder_fav_path, info.d_name);
            if (!rom) break;
            /* Skip the entries the browser hides — esp. macOS "._<name>.z64"
               AppleDouble sidecars that share the ROM extension. */
            if (path_is_hidden(rom)) {
                path_free(rom);
            } else {
                if (folder_fav_total >= cap) {
                    int nc = cap ? cap * 2 : 32;
                    path_t **g = realloc(folder_fav_roms, nc * sizeof(path_t *));
                    if (g) { folder_fav_roms = g; cap = nc; }
                }
                if (folder_fav_total < cap) folder_fav_roms[folder_fav_total++] = rom;
                else                         path_free(rom);
            }
        }
        r = dir_findnext(path_get(folder_fav_path), &info);
    }
    folder_fav_scanned = true;
    debugf("[FOLDERFAV] scan of '%s' found %d ROM(s)\n", path_get(folder_fav_path), folder_fav_total);
}

/* Phase 2: (un)favourite up to `chunk` enumerated ROMs (advances folder_fav_done). */
static void folder_fav_step(menu_t *menu, int chunk) {
    int end = folder_fav_done + chunk;
    if (end > folder_fav_total) end = folder_fav_total;
    for (; folder_fav_done < end; folder_fav_done++) {
        path_t *rom = folder_fav_roms[folder_fav_done];
        int fi = -1;
        for (int k = 0; k < FAVORITES_COUNT; k++) {
            bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
            if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && f->primary_path &&
                path_are_match(rom, f->primary_path)) { fi = k; break; }
        }
        /* No-save: folder_fav_finish() persists once at the end. Per-item saving here
           would rewrite the whole favorites.ini each time → O(N^2) for a big folder. */
        if (folder_fav_add && fi < 0) {
            /* Pre-cache the ROM code (behind the progress bar) ONLY when A-Z sorting is on:
               that mode reads every game name up front on boot, so caching here avoids the
               bulk header read next boot (a big folder-fav with no codes is what made the
               first A-Z boot after take ~30 s). With A-Z off the grid resolves names lazily
               while scrolling, so skip it and keep folder-fav fast. insert_top -> index 0. */
            char code[5] = "";
            bool is_disk = file_has_extensions(path_last_get(rom), disk_extensions);
            if (!is_disk && menu->settings.always_sort_az) {   /* disks resolve lazily in the grid */
                rom_info_t qi;
                if (rom_info_load_quick(rom, &qi) == ROM_OK) {
                    memcpy(code, qi.game_code, 4); code[4] = '\0';
                    rom_info_free_meta(&qi);
                }
            }
            if (!bookkeeping_favorite_add_nosave(&menu->bookkeeping, rom, NULL,
                is_disk ? BOOKKEEPING_TYPE_DISK : BOOKKEEPING_TYPE_ROM)) continue;
            if (code[0]) {
                memcpy(menu->bookkeeping.favorite_items[0].game_code, code, 4);
                menu->bookkeeping.favorite_items[0].game_code[4] = '\0';
            }
        } else if (!folder_fav_add && fi >= 0) {
            bookkeeping_favorite_remove_nosave(&menu->bookkeeping, fi);
        }
    }
}

/* Phase 3: free the path list, persist, and reset state. */
static void folder_fav_finish(menu_t *menu) {
    for (int j = 0; j < folder_fav_total; j++) path_free(folder_fav_roms[j]);
    free(folder_fav_roms); folder_fav_roms = NULL;
    bookkeeping_save(&menu->bookkeeping);
    if (folder_fav_path) { path_free(folder_fav_path); folder_fav_path = NULL; }
    debugf("[FOLDERFAV] done (%d processed)\n", folder_fav_done);
    folder_fav_total = folder_fav_done = 0;
    folder_fav_pending = 0;
    folder_fav_working = false;
    folder_fav_scanned = false;
    }

/* Abort (B during the operation): discard the in-RAM partial and reset. step() uses the
   _nosave add/remove, so the SD still holds the pre-operation favorites -- re-reading them
   drops every partial change (full undo, nothing committed). clear_list is now free-safe so
   this reload doesn't leak the current list. */
static void folder_fav_cancel(menu_t *menu) {
    for (int j = 0; j < folder_fav_total; j++) path_free(folder_fav_roms[j]);
    free(folder_fav_roms); folder_fav_roms = NULL;
    bookkeeping_load(&menu->bookkeeping);
    if (folder_fav_path) { path_free(folder_fav_path); folder_fav_path = NULL; }
    folder_fav_total = folder_fav_done = 0;
    folder_fav_pending = 0;
    folder_fav_working = false;
    folder_fav_scanned = false;
    }

/* Draw the progress popup: a tight "Working" box with the title near the top and
   a slim progress bar below it. Hand-laid out (rather than via messagebox) so the
   title and bar sit with even padding instead of the text floating low. */
static void folder_fav_popup_draw(void) {
    float prog = folder_fav_total > 0 ? (float)folder_fav_done / (float)folder_fav_total : 0.0f;
    char *title = folder_fav_add ? UI("Favoriting folder\nB: Cancel", "Añadiendo a favoritos\nB: Cancelar") : UI("Unfavoriting folder\nB: Cancel", "Quitando de favoritos\nB: Cancelar");
    int nbytes = (int)strlen(title);

    rdpq_paragraph_t *p = rdpq_paragraph_build(&(rdpq_textparms_t) {
        .width        = MESSAGEBOX_MAX_WIDTH,
        .height       = VISIBLE_AREA_HEIGHT,
        .align        = ALIGN_CENTER,
        .valign       = VALIGN_TOP,
        .wrap         = WRAP_WORD,
        .line_spacing = TEXT_LINE_SPACING_ADJUST,
    }, FNT_DEFAULT, title, &nbytes);

    int txt_h = p->bbox.y1 - p->bbox.y0;
    int box_w = p->bbox.x1 - p->bbox.x0 + MESSAGEBOX_MARGIN;
    if (box_w < 220) box_w = 220;       /* keep room for the bar */

    const int pad = 14, gap = 12, bar_h = 12;
    int box_h   = pad + txt_h + gap + bar_h + pad;
    int box_top = DISPLAY_CENTER_Y - box_h / 2;

    ui_components_dialog_draw(box_w, box_h);
    rdpq_paragraph_render(p, DISPLAY_CENTER_X - MESSAGEBOX_MAX_WIDTH / 2, box_top + pad);
    rdpq_paragraph_free(p);

    int bw = box_w - 40;
    int x0 = DISPLAY_CENTER_X - bw / 2;
    int x1 = DISPLAY_CENTER_X + bw / 2;
    int y0 = box_top + pad + txt_h + gap;
    int y1 = y0 + bar_h;
    ui_components_border_draw(x0 - 1, y0 - 1, x1 + 1, y1 + 1);
    ui_components_progressbar_draw_rainbow(x0, y0, x1, y1, prog);
}

/* Progress popup for the incremental file copy (mirrors the folder-fav popup). */
static void fcopy_popup_draw(void) {
    float prog = fcopy_total > 0 ? (float)fcopy_done / (float)fcopy_total : 0.0f;
    char title[300];
    snprintf(title, sizeof(title), UI("Copying %s\nB: Cancel", "Copiando %s\nB: Cancelar"), fop_name);
    int nbytes = (int)strlen(title);

    rdpq_paragraph_t *p = rdpq_paragraph_build(&(rdpq_textparms_t) {
        .width        = MESSAGEBOX_MAX_WIDTH,
        .height       = VISIBLE_AREA_HEIGHT,
        .align        = ALIGN_CENTER,
        .valign       = VALIGN_TOP,
        .wrap         = WRAP_WORD,
        .line_spacing = TEXT_LINE_SPACING_ADJUST,
    }, FNT_DEFAULT, title, &nbytes);

    int txt_h = p->bbox.y1 - p->bbox.y0;
    int box_w = p->bbox.x1 - p->bbox.x0 + MESSAGEBOX_MARGIN;
    if (box_w < 220) box_w = 220;

    const int pad = 14, gap = 12, bar_h = 12;
    int box_h   = pad + txt_h + gap + bar_h + pad;
    int box_top = DISPLAY_CENTER_Y - box_h / 2;

    ui_components_dialog_draw(box_w, box_h);
    rdpq_paragraph_render(p, DISPLAY_CENTER_X - MESSAGEBOX_MAX_WIDTH / 2, box_top + pad);
    rdpq_paragraph_free(p);

    int bw = box_w - 40;
    int x0 = DISPLAY_CENTER_X - bw / 2;
    int x1 = DISPLAY_CENTER_X + bw / 2;
    int y0 = box_top + pad + txt_h + gap;
    int y1 = y0 + bar_h;
    ui_components_border_draw(x0 - 1, y0 - 1, x1 + 1, y1 + 1);
    ui_components_progressbar_draw_rainbow(x0, y0, x1, y1, prog);
}

/* True when we're "not in a folder" — i.e. a B press would not navigate any
   further up. Tests the raw buffer string (independent of path->root and
   path_is_root, which were unreliable here): after stripping the "xx:/" storage
   prefix only a leading "/" (or nothing) remains at the top level. */
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC pop_options
#endif
static bool browser_at_root(menu_t *menu) {
    char *rest = strip_fs_prefix(path_get(menu->browser.directory));
    while (rest && (*rest == '/')) {
        rest++;
    }
    return (rest == NULL) || (*rest == '\0');
}

#include "folder_navigation.inc"

/* Files uses its own full-height page, even on an empty card. */
#define POPUP_MAX_VIS 11

/* Is this entry a ROM currently in the favorites (grid) list? */
static bool popup_entry_is_fav(menu_t *menu, entry_t *e) {
    if (!e || !entry_is_favoritable(e->type)) return false;   /* ROM or .ndd disk */
    path_t *p = path_clone_push(menu->browser.directory, e->name);
    bool f = false;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *fi = &menu->bookkeeping.favorite_items[k];
        if (fi->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && path_are_match(p, fi->primary_path)) {
            f = true; break;
        }
    }
    path_free(p);
    return f;
}

/* Compact file size for the popup's left gutter (e.g. "12M", "640K", "512B"). */
static void fmt_size_compact(int64_t b, char *out, size_t n) {
    if      (b >= 1024LL*1024*1024) snprintf(out, n, "%lldG", (long long)(b / (1024LL*1024*1024)));
    else if (b >= 1024*1024)        snprintf(out, n, "%lldM", (long long)(b / (1024*1024)));
    else if (b >= 1024)             snprintf(out, n, "%lldK", (long long)(b / 1024));
    else                            snprintf(out, n, "%lldB", (long long)b);
}

/* Visible preview state. The cache and speculative reader follow below. */
static struct {
    int index,step,variant;
    int mode;
    uint32_t since;
    char code[5],title[21];
    surface_t image;
    file_image_type_t type;
} preview;
static bool art_zoom;
static struct { int key; bool marked; } file_marks[POPUP_MAX_VIS];
/* A-Z within the selected file type. A folder, a save and a ROM may
   all have the same initial without stealing each other's targets. */
static az_index_t files_az;
static entry_type_t files_kind;
static char files_letter;
static int files_target;
static uint32_t files_tick;
static void files_jump(menu_t *m,int dir) {
    entry_t *e=m->browser.entry;
    if(!e)return;
    if(!files_az.ready || files_kind!=e->type) {
        files_az=(az_index_t){0};
        files_kind=e->type;
        for(int i=0;i<m->browser.entries;i++) {
            entry_t *it=&m->browser.list[i];
            if(it->type==files_kind)az_record(&files_az,first_initial(it->name),i);
            if((i&255)==255)sound_checkpoint();
        }
        files_az.ready=true;
    }
    int t=az_target(&files_az,first_initial(e->name),m->browser.selected,dir);
    if(t==m->browser.selected)return;
    m->browser.selected=files_target=t;
    m->browser.entry=&m->browser.list[t];
    files_letter=first_initial(m->browser.entry->name);
    files_tick=get_ticks_ms();
    sound_play_effect(SFX_CURSOR);
}
#ifdef __mips__
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#include "../es_window.h"
#ifdef __mips__
#pragma GCC pop_options
#endif
static void preview_reset(void) {
    art_zoom=false;
    files_az.ready=false; files_letter=0;
    es_cancel();
    es_catalog_pause();
    window_drop();
    if(preview.image.buffer) rspq_wait();
    memset(&preview,0,sizeof(preview));
    preview.index=-1;
    memset(file_marks,0,sizeof(file_marks));
}
static bool file_star(menu_t *m,int index) {
    entry_t *e=&m->browser.list[index];
    if(!entry_is_favoritable(e->type)) return false;
    if(pop_multi && index>=pop_multi_lo && index<=pop_multi_hi) return pop_multi_add;
    int i=index%POPUP_MAX_VIS;
    if(file_marks[i].key!=index+1) {
        file_marks[i].marked=popup_entry_is_fav(m,e);
        file_marks[i].key=index+1;
    }
    return file_marks[i].marked;
}
static void preview_step(menu_t *m) {
    entry_t *e=m->browser.entry;
    if(preview.index!=m->browser.selected) {
        window_move(m->browser.selected,e && e->type==ENTRY_TYPE_EMULATOR &&
                    preview.mode==m->settings.emu_art);
        preview.index=m->browser.selected;
        preview.step=preview.variant=0;
        preview.since=get_ticks_ms();
        preview.code[0]=preview.code[3]=preview.title[0]=0;
        preview.image=(surface_t){0};
        /* Folders, saves, XML and other plain rows borrow neither lane.
         * Do not release the same-directory window on cursor movement. */
        if(!e || preview.mode!=m->settings.emu_art)window_drop();
    }
    if(e && e->type==ENTRY_TYPE_LNRA) {
        /* Standalone image, including while inside media or outside a ROM
         * directory. Opening it explicitly bypasses the idle timer only. */
        if(preview.step<0 || b_hold || pop_multi) return;
        if(!preview.step) {
            if((!art_zoom && (uint32_t)(get_ticks_ms()-preview.since)<500u) || !sound_before_art())return;
            window_drop(); /* Direct viewer takes both shared lanes. */
            es_native_begin(path_get(m->browser.directory),e->name,view_grid_preview_work());
            preview.step=1;
        }
        const es_view_t *v=es_step();
        if(!v || !v->busy) {
            if(v)preview.image=v->art;
            preview.step=-1;
        }
        return;
    }
    if(e && e->type==ENTRY_TYPE_EMULATOR) {window_view(m,e);return;}
    /* The default selection can be the saves folder. Use a quiet dwell
     * there too, without starting a preview or changing the window. */
    if(e && e->type==ENTRY_TYPE_DIR && !window.idle && !b_hold && !pop_multi &&
       !actions_direction_held() && (uint32_t)(get_ticks_ms()-preview.since)>=500u &&
       sound_allow_prefetch() && sound_before_art())
        window.idle=es_catalog_idle(path_get(m->browser.directory));
    if(!e || e->type!=ENTRY_TYPE_ROM || preview.step<0 || b_hold || pop_multi ||
       az_wait(files_letter,files_target,preview.index,get_ticks_ms(),files_tick) ||
       (uint32_t)(get_ticks_ms()-preview.since)<500u || !sound_before_art()) return;
    if(!preview.step) {
        window_drop(); /* N64 preview owns the focus lane from here. */
        path_t *p=path_clone_push(m->browser.directory,e->name);
        rom_info_t info={0};
        preview.step=-1;
        if(p && rom_info_load_quick(p,&info)==ROM_OK) {
            memcpy(preview.code,info.game_code,4);
            preview.title[20]=0;
            memcpy(preview.title,info.title,20);
            for(int i=0;i<20;i++) {
                unsigned char c=preview.title[i];
                if(c<32 || c>126 || c=='$' || c=='^') preview.title[i]=' ';
            }
            preview.step=1;
            for(int i=0;i<4;i++) {
                char c=preview.code[i];
                if(!(c>='0'&&c<='9') && !(c>='A'&&c<='Z')) preview.step=-1;
            }
        }
        rom_info_free_meta(&info);
        if(p) path_free(p);
    } else if(preview.step==1) {
        path_t *p=path_clone_push(m->browser.directory,e->name);
        int8_t views[3]={-1,-1,-1},region=0;
        if(p) { rom_config_get_art(p,views,&region); path_free(p); }
        int v=grid_image_valid(views[0])?views[0]:m->settings.image_view_grid;
        preview.type=ui_components_boxart_view_to_type(v);
        int r=region?region:m->settings.image_region_default;
        preview.variant=(v==GRID_IMAGE_BOX_FRONT && r>0 && r<=3) ? " EPJ"[r] : preview.code[3];
        preview.step++;
    } else {
        const char order[]={preview.variant,preview.code[3],'E','P','J','U','A'};
        int i=preview.step-2;
        while(i<(int)sizeof(order) && memchr(order,order[i],i)) i++;
        if(i==(int)sizeof(order)) { preview.step=-1; return; }
        char code[5]; memcpy(code,preview.code,5); code[3]=order[i];
        rspq_wait();
        ui_components_boxart_forget_focus();
        surface_t image={0};
        if(ui_components_boxart_load_baked(code,preview.type,&view_grid_preview_work()->focus,&image)) {
            preview.image=image;
            preview.step=-1;
        } else preview.step=i+3;
    }
    sound_checkpoint();
}
static int file_glyph(entry_type_t type) {
    switch(type) {
        case ENTRY_TYPE_DIR:return GL_FOLDER;
        case ENTRY_TYPE_ROM:return GL_GAME;
        case ENTRY_TYPE_EMULATOR:return GL_HANDHELD;
        case ENTRY_TYPE_SAVE:case ENTRY_TYPE_DISK:return GL_DISK;
        case ENTRY_TYPE_ARCHIVE:case ENTRY_TYPE_ARCHIVED:return GL_ARCHIVE;
        case ENTRY_TYPE_MUSIC:return GL_NOTE;
        case ENTRY_TYPE_LNRA:case ENTRY_TYPE_IMAGE:return GL_PHOTO;
        default:return GL_DOC;
    }
}
static const char *file_kind(entry_t *e) {
    switch(e->type) {
        case ENTRY_TYPE_DIR:return UI("Folder","Carpeta");
        case ENTRY_TYPE_ROM:return "Nintendo 64";
        case ENTRY_TYPE_DISK:return "64DD";
        case ENTRY_TYPE_MUSIC:return "Audio";
        case ENTRY_TYPE_ARCHIVE:return "ZIP";
        case ENTRY_TYPE_SAVE:return UI("Save data","Partida");
        case ENTRY_TYPE_LNRA:return "LNRA";
        case ENTRY_TYPE_IMAGE:return UI("Image","Imagen");
        case ENTRY_TYPE_EMULATOR: {
            char *ext=strrchr(e->name,'.');
            if(ext) {
                if(!strcasecmp(ext,".nes")) return "NES";
                if(!strcasecmp(ext,".gb")) return "Game Boy";
                if(!strcasecmp(ext,".gbc")) return "Game Boy Color";
                if(!strcasecmp(ext,".sfc")||!strcasecmp(ext,".smc")) return "Super Nintendo";
                if(!strcasecmp(ext,".sms")) return "Master System";
                if(!strcasecmp(ext,".gg")) return "Game Gear";
                if(!strcasecmp(ext,".sg")) return "SG-1000";
                if(!strcasecmp(ext,".chf")) return "Channel F";
                if(!strcasecmp(ext,".rzx")) return "ZX Spectrum";
                if(!strcasecmp(ext,".mx1") || !strcasecmp(ext,".mx2")) return "MSX";
                if(!strcasecmp(ext,".emu")) return UI("Development","Desarrollo");
            }
            return UI("Emulator","Emulador");
        }
        default:return UI("File","Archivo");
    }
}
static void preview_draw(menu_t *m,int x,int y,int w,int h) {
    entry_t *e=m->browser.entry;
    if(!e) return;
    bool fav=file_star(m,m->browser.selected);
    /* The list carries the size, the footer carries name and region.
       Keep the cartridge's internal title when available. */
    shelf_label(x,y+17,w,ALIGN_CENTER,STL_BLUE,preview.title[0]?preview.title:file_kind(e));
    if(preview.image.buffer && preview.index==m->browser.selected) {
        es_art_draw(&preview.image,x+7,y+30,w-14,h-74);
    } else shelf_icon(file_glyph(e->type),x+w/2-8,y+h/2-15,shelf->accent);
    ui_components_box_draw(x+12,y+h-37,x+w-12,y+h-36,shelf->edge);
    if(e->type==ENTRY_TYPE_LNRA)
        shelf_label(x,y+h-18,w,ALIGN_CENTER,STL_BLUE,UI("A   Enlarge","A   Ampliar"));
    else if(e->type==ENTRY_TYPE_EMULATOR)
        shelf_label(x,y+h-18,w,ALIGN_CENTER,STL_BLUE,UI("A   Emulator","A   Emulador"));
    else if(fav) {
        shelf_icon(GL_STAR,x+20,y+h-27,RGBA32(255,215,58,255));
        shelf_label(x+44,y+h-18,w-46,ALIGN_LEFT,STL_DEFAULT,UI("Favorite","Favorito"));
    } else if(entry_is_favoritable(e->type)) {
        shelf_label(x,y+h-18,w,ALIGN_CENTER,STL_GRAY,UI("Hold B to add","Mantén B para añadir"));
    }
}
static void draw_file_popup(menu_t *menu) {
    int n=menu->browser.entries,sel=menu->browser.selected;
    if(sel!=popup_hscroll_sel) { popup_hscroll=0; popup_hscroll_sel=sel; }
    if(popup_scroll>sel) popup_scroll=sel;
    if(popup_scroll<sel-POPUP_MAX_VIS+1) popup_scroll=sel-POPUP_MAX_VIS+1;
    if(popup_scroll>n-POPUP_MAX_VIS) popup_scroll=n-POPUP_MAX_VIS;
    if(popup_scroll<0) popup_scroll=0;

    int tab=folder_tab_index(&menu->settings.folders,library_count(),menu->browser.folder_slot);
    shelf_header(menu,tab<0?files_tab(&menu->settings.folders,library_count()):tab);
    int l=VISIBLE_AREA_X0,r=VISIBLE_AREA_X1,top=SHELF_TOP,bottom=SHELF_BOTTOM-3;
    int split=r-196,t=top+33,ht=bottom-t;
    ui_components_box_draw(l,top,r,bottom,shelf->panel);
    ui_components_box_draw(l,top,r,t-3,shelf->tab);
    shelf_icon(GL_FOLDER,l+9,top+7,shelf->accent);
    char name[272],label[100];
    if(link_pick_active) {
        hub_literal(name,49,link_pick_name);
        snprintf(label,sizeof(label),UI("LINK %.48s / pick %s","VINCULAR %.48s / elige %s"),name,
                 link_pick_src_is_disc?UI("base ROM","ROM base"):UI("disc","disco"));
        shelf_label(l+33,top+15,r-l-40,ALIGN_LEFT,STL_YELLOW,label);
    } else {
        char *rest=strip_fs_prefix(path_get(menu->browser.directory));
        size_t len=rest?strlen(rest):0;
        const char *tail=len>37?rest+len-37:len?rest:"/";
        while(((unsigned char)*tail&0xc0)==0x80) ++tail;
        hub_literal(name,sizeof(name),tail);
        snprintf(label,sizeof(label),"SD:%s%.80s",len>37?"...":"",name);
        shelf_label(l+33,top+15,r-l-202,ALIGN_LEFT,STL_DEFAULT,label);
        if(files_target!=sel || (uint32_t)(get_ticks_ms()-files_tick)>=1000u)files_letter=0;
        if(files_letter)snprintf(label,sizeof(label),"%c  ·  %d/%d",files_letter,sel+1,n);
        else snprintf(label,sizeof(label),UI("%d items","%d elementos"),n);
        shelf_label(r-161,top+15,153,ALIGN_RIGHT,files_letter?STL_YELLOW:STL_GRAY,label);
    }
    ui_components_box_draw(split,t,split+1,bottom,shelf->edge);
    if(!n) {
        shelf_label(l+10,t+28,split-l-26,ALIGN_LEFT,STL_GRAY,menu->browser.folder_missing?
            UI("Folder unavailable","Carpeta no disponible"):UI("Empty directory","Carpeta vacía"));
        if(menu->browser.folder_missing)
            shelf_label(l+10,t+60,split-l-26,ALIGN_LEFT,STL_BLUE,UI("Z  Unpin folder","Z  Desfijar carpeta"));
    }
    for(int i=0;i<POPUP_MAX_VIS && popup_scroll+i<n;i++) {
        int ei=popup_scroll+i;
        entry_t *e=menu->browser.list+ei;
        int y=t+i*ht/POPUP_MAX_VIS,b=t+(i+1)*ht/POPUP_MAX_VIS,cy=(b+y)/2;
        bool active=ei==sel,dir=e->type==ENTRY_TYPE_DIR,fav=file_star(menu,ei);
        if(active || !(i&1)) ui_components_box_draw(l+3,y,split-12,b,active?shelf->active:shelf->tab);
        if(active) ui_components_box_draw(l+3,y,l+7,b,shelf->accent);
        shelf_icon(file_glyph(e->type),l+12,cy-8,dir?shelf->accent:shelf->focus);
        if(fav) shelf_icon(GL_STAR,split-33,cy-8,RGBA32(255,215,58,255));
        bool size=menu->settings.show_file_size && !dir;
        int nx=l+36,end=split-37-(size?61:0);
        hub_literal(name,sizeof(name),e->name);
        int st=active||dir?STL_YELLOW:STL_DEFAULT;
        if(active && popup_hscroll) {
            int max=(int)strlen(name)*10-(end-nx);
            if(popup_hscroll>max) popup_hscroll=max>0?max:0;
            rdpq_set_scissor(nx,y,end,b);
            rdpq_text_print(&(rdpq_textparms_t){.style_id=st},FNT_DEFAULT,nx-popup_hscroll,cy+5,name);
            rdpq_set_scissor(0,0,DISPLAY_WIDTH,DISPLAY_HEIGHT);
        } else shelf_label(nx,cy,end-nx,ALIGN_LEFT,st,name);
        if(size) {
            fmt_size_compact(e->size,label,sizeof(label));
            shelf_label(end+2,cy,59,ALIGN_RIGHT,active?STL_YELLOW:STL_GRAY,label);
        }
    }
    if(n>POPUP_MAX_VIS) {
        int thumb=ht*POPUP_MAX_VIS/n;
        if(thumb<8) thumb=8;
        int y=t+(int64_t)(ht-thumb)*popup_scroll/(n-POPUP_MAX_VIS);
        ui_components_box_draw(split-9,t,split-5,bottom,shelf->edge);
        ui_components_box_draw(split-9,y,split-5,y+thumb,shelf->focus);
    }
    preview_draw(menu,split+2,t,r-split-4,ht);
    hub_literal(name,sizeof(name),menu->browser.entry?menu->browser.entry->name:"");
    shelf_footer(name,shelf_region(preview.code[3]),n?sel+1:0,n);
    entry_type_t et=menu->browser.entry?menu->browser.entry->type:ENTRY_TYPE_OTHER;
    if(link_pick_active) {
        const char *a=NULL;
        if(et==ENTRY_TYPE_DIR || et==ENTRY_TYPE_ARCHIVE) a=UI("A: Open","A: Abrir");
        else if(link_pick_src_is_disc?et==ENTRY_TYPE_ROM:et==ENTRY_TYPE_DISK) a=UI("A: Link","A: Vincular");
        ui_components_actions_bar_buttons_draw(a,UI("B: Up","B: Subir"),NULL,UI("C: Page","C: Pág."),UI("Z: Cancel","Z: Cancelar"));
    } else {
        ui_components_actions_bar_buttons_draw(n?UI("A: Open","A: Abrir"):NULL,UI("B: Back","B: Volver"),UI("S: Grid","S: Galería"),n?UI("C: ▲▼ Page ◀▶ A/Z","C: ▲▼ Pág. ◀▶ A/Z"):NULL,UI("Z: Menu","Z: Menú"));
    }
}
/* Keep infrequent SD operations small on a 4 MiB console. */
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
/* Build the SD tab from the current entry. Nothing points into a previous
 * listing when a directory is reloaded or a sub-view returns. */
typedef void (*sd_fn_t)(menu_t *,void *);
typedef struct { hub_context_t ctx; sd_fn_t fn[HUB_MAX_ACTIONS]; } sd_actions_t;
static void sd_add(sd_actions_t *a,const char *label,const char *hint,hub_cmd_t cmd,bool more,sd_fn_t fn) {
    if(a->ctx.count>=HUB_MAX_ACTIONS) return;
    int i=a->ctx.count++;
    a->ctx.entries[i]=(hub_action_t){label,hint,cmd,more};
    a->fn[i]=fn;
}
static void sd_folder(menu_t *menu,void *arg) {
    (void)arg;
    if(!menu->browser.entry) return;
    if(push_directory(menu,menu->browser.entry->name,false)){
        menu->browser.valid=false;
        menu_show_error(menu,UI("Could not open folder","No se pudo abrir la carpeta."));
    } else popup_scroll=0;
}
static void sd_manage(menu_t *menu,void *arg) { (void)menu;(void)arg;sd_hub.page=H_MANAGE; }
static void sd_folder_tools(menu_t *menu,void *arg) { (void)menu;(void)arg;sd_hub.page=H_FOLDER; }
static void sd_tools(menu_t *menu,void *arg) { (void)menu;(void)arg;sd_hub.page=H_TOOLS; }
static void sd_actions(menu_t *m,sd_actions_t *a) {
    entry_t *e=m->browser.entry;
    bool dir=!e || e->type==ENTRY_TYPE_DIR;
    bool rom=e && e->type==ENTRY_TYPE_ROM;
    bool game=e && entry_is_favoritable(e->type);
    bool arc=!!m->browser.archive;
    *a=(sd_actions_t){0};
    a->ctx.title=dir?UI("Folder","Carpeta"):game?UI("Game","Juego"):UI("File","Archivo");
#define DO(label,hint,f) sd_add(a,label,hint,HC_BROWSER_ROW,false,f)
#define NEXT(label,hint,f) sd_add(a,label,hint,HC_BROWSER_ROW,true,f)
    sd_hub.direct_files=!dir && !game;
    if(m->browser.folder_missing) {
        sd_add(a,UI("Rename tab","Renombrar pestaña"),sd_hub.library,HC_RENAME_TAB,true,NULL);
        DO(UI("Unpin folder","Desfijar carpeta"),sd_hub.library,unpin_active_tab);
        return;
    }
    if(sd_hub.page==H_SYSTEM) {
        if(rom) sd_add(a,SX_LABEL,SX_HINT,HC_SESSION,true,NULL);
        return;
    }
    if(sd_hub.page==H_MANAGE || (sd_hub.page==H_GAME && sd_hub.direct_files)) {
        if(e) NEXT(UI("Properties","Ver propiedades"),UI("Size, date and path.","Tamaño, fecha y ruta."),show_properties);
        if(arc) {
            if(e) DO(UI("Extract","Extraer"),sd_hub.title,extract_entry);
        } else {
            if(e && !dir) {
                DO(UI("Copy","Copiar"),sd_hub.title,file_op_copy);
                DO(UI("Move","Mover"),sd_hub.title,file_op_move);
            }
            if(e) DO(UI("Rename","Cambiar nombre"),sd_hub.title,rename_entry);
            DO(UI("New folder","Crear carpeta"),NULL,create_folder);
            if(fop_pending) DO(fop_pending==1?UI("Copy here","Copiar aquí"):UI("Move here","Mover aquí"),fm_paste_label,file_op_paste);
        }
        NEXT(UI("Folder and boot","Carpeta e inicio"),fm_dir_label,sd_tools);
        if(!arc && e) sd_add(a,UI("Delete from SD","Eliminar de la SD"),sd_hub.title,HC_DELETE,false,delete_entry);
    } else if(sd_hub.page==H_TOOLS) {
        DO(m->settings.show_file_size?UI("Hide file sizes","Ocultar tamaños"):UI("Show file sizes","Mostrar tamaños"),NULL,toggle_file_size);
        DO(UI("Start in this folder","Usar como carpeta inicial"),fm_dir_label,set_default_directory);
        if(m->settings.rom_boot_filename && *m->settings.rom_boot_filename) {
            DO(fm_rb_toggle_label,NULL,toggle_rom_boot);
            if(m->settings.rom_boot_enabled) DO(fm_rb_countdown_label,NULL,cycle_rom_boot_countdown);
        }
        sd_add(a,UI("Clear all disc links","Borrar enlaces de disco"),"64DD  /  F-Zero X",HC_LINKS,false,clear_disc_links);
    } else if(sd_hub.page==H_GAME) {
        if(game) {
            sd_add(a,UI("Play","Jugar"),sd_hub.title,HC_PLAY,false,rom?launch_game:disk_launch_action);
            sd_add(a,fav_toggle_label,NULL,HC_FAV,false,toggle_favorite);
            if(rom) {
                sd_add(a,SX_LABEL,SX_HINT,HC_SESSION,true,NULL);
                sd_add(a,UI("Artwork for this game","Carátulas de este juego"),UI("Only this game will change.","Solo afecta a este juego."),HC_LOOK,true,NULL);
                NEXT(UI("Game settings","Ajustes del juego"),sd_hub.title,open_game_settings);
            }
        } else if(dir && e) DO(UI("Open folder","Abrir carpeta"),sd_hub.title,sd_folder);
        if(!arc && game) {
            if(rom) DO(fm_rb_set_label,UI("Start this game at power-on.","Inicia este juego al encender la consola."),set_rom_boot);
            NEXT(UI("This folder","Esta carpeta"),UI("N64 gallery, Files tab or favorites.","Galería N64, pestaña de Archivos o favoritos."),sd_folder_tools);
        }
    }
    if(!arc && ((sd_hub.page==H_GAME && dir) || (sd_hub.page==H_FOLDER && game))) {
        if(can_pin_directory && (!target_folder_slot || target_folder_slot!=m->browser.folder_slot)) {
            if(target_folder_slot)
                DO(UI("Unpin folder","Desfijar carpeta"),
                   UI("Remove the tab and keep the files.","Quita la pestaña y conserva los archivos."),toggle_folder_tab);
            else
                DO(UI("Pin in Files","Fijar en Archivos"),
                   UI("Open this folder in its own Files tab.","Abre esta carpeta en su propia pestaña."),toggle_folder_tab);
        }
        if(target_library_pinned)
            DO(UI("Unpin library","Desfijar biblioteca"),
               UI("Remove the gallery and keep the games.","Quita la galería y conserva los juegos."),toggle_pin_folder);
        else
            DO(UI("Create N64 gallery","Crear galería N64"),
               UI("Show all N64 covers found in this folder.","Muestra todas las carátulas de N64 detectadas."),toggle_pin_folder);
        DO(UI("Add games to Favorites","Añadir juegos a Favoritos"),
           UI("Add this folder's N64 games to Favorites.","Añade a Favoritos los juegos N64 de esta carpeta."),fav_inside_folder);
        sd_add(a,UI("Remove games from Favorites","Quitar juegos de Favoritos"),
            UI("Remove its games from Favorites. Keep the ROMs.","Quita sus juegos de Favoritos y conserva las ROMs."),
            HC_FOLDER_CLEAR,false,unfav_inside_folder);
    }
    if(sd_hub.page==H_GAME && !sd_hub.direct_files) {
        NEXT(UI("Manage files","Gestionar archivos"),
             UI("Properties, new folders, rename and delete.","Propiedades, crear carpetas, renombrar y borrar."),sd_manage);
    }
    if(sd_hub.page==H_GAME && m->browser.folder_slot) {
        sd_add(a,UI("Rename tab","Renombrar pestaña"),
               UI("Only the title changes. L clears it.","Solo cambia el título. L lo vacía."),HC_RENAME_TAB,true,NULL);
        DO(UI("Unpin this tab","Desfijar esta pestaña"),sd_hub.library,unpin_active_tab);
    }
#undef NEXT
#undef DO
}
static void sd_begin(menu_t *m) {
    entry_t *e=m->browser.entry;
    hub_begin(&sd_hub,true,e?e->name:path_get(m->browser.directory),NULL,NULL);
    sd_hub.emulator=e && e->type==ENTRY_TYPE_EMULATOR;
    sd_open=true;
    update_dynamic_labels(m);
}
static void sd_close(menu_t *m) {
    hub_leave(&sd_hub,m);
    sd_open=false;
    b_hold=0; pop_multi=false; b_skip_release=true;
}
static void shortcut(menu_t *m,bool edit) {
    int row=sd_hub.row[H_QUICK];
    int i=row?sd_hub.quick_map[row]:0;
    char **list=m->settings.shortcuts;
    if(edit) {
        char *new_path=NULL;
        if(!row) {
            if(m->browser.archive) goto error;
            path_t *dir=pin_target_folder(m);
            if(!dir) goto error;
            const char *path=dir->root;
            for(i=0;i<6;i++) if(list[i] && !strcasecmp(list[i],path)) break;
            if(i<6) {
                path_free(dir);
                strcpy(sd_hub.error,UI("Already saved","La carpeta ya tiene un acceso"));
                return;
            }
            for(i=0;i<6 && list[i];i++) {}
            if(i<6 && *path && strlen(path)<256 && !strstr(path,"..") && !strchr(path,':')) new_path=strdup(path);
            path_free(dir);
            if(!new_path) goto error;
        }
        char *old=list[i];
        list[i]=new_path;
        settings_save(&m->settings);
        if(settings_write_failed()) { list[i]=old; free(new_path); goto error; }
        free(old);
        sd_hub.row[H_QUICK]=0;
        sound_play_effect(SFX_SETTING);
        return;
    }
    if(!row || i>=6 || !list[i]) goto error;
    char *dir=list[i]; while(*dir=='/') dir++;
    path_t *p=path_init(m->storage_prefix,dir);
    if(!p || !directory_exists(path_get(p))) { path_free(p); goto error; }
    sd_close(m);
    leave_folder(m);
    path_t *old=m->browser.directory;
    m->browser.directory=p;
    if(load_directory(m)) {
        m->browser.directory=old;
        path_free(p);
        m->browser.valid=!load_directory(m);
        menu_show_error(m,UI("Cannot open folder","No se pudo abrir la carpeta"));
        return;
    }
    path_free(old);
    m->browser.valid=true;
    m->browser.reload=false;
    popup_scroll=popup_hscroll=0;
    sound_play_effect(SFX_ENTER);
    return;
error:
    strcpy(sd_hub.error,UI("Check path, free slots and SD","Revisa ruta, accesos libres y SD"));
    sound_play_effect(SFX_ERROR);
}
static void sd_process(menu_t *m) {
    sd_actions_t a;
    sd_actions(m,&a);
    entry_t *e=m->browser.entry;
    path_t *target=NULL;
    int page=sd_hub.page;
    if(e && e->type==ENTRY_TYPE_ROM &&
       ((page==H_GAME && m->actions.enter) || (page==H_LOCAL &&
        (m->actions.enter || m->actions.go_left || m->actions.go_right))))
        target=path_clone_push(m->browser.directory,e->name);
    hub_cmd_t cmd=hub_input(&sd_hub,m,&a.ctx,target);
    if((sd_hub.page==H_LOCAL || sd_hub.page==H_ART) && page!=sd_hub.page &&
       e && e->type==ENTRY_TYPE_ROM && !sd_hub.code[0]) {
        if(!target) target=path_clone_push(m->browser.directory,e->name);
        rom_info_t info={0};
        if(target && rom_info_load_quick(target,&info)==ROM_OK) memcpy(sd_hub.code,info.game_code,4);
        rom_info_free_meta(&info);
    }
    if(cmd==HC_LOCAL && target) {
        e->presents_region="\0UEJ"[sd_hub.region];
        for(int i=0;i<FAVORITES_COUNT;i++) {
            bookkeeping_item_t *f=&m->bookkeeping.favorite_items[i];
            if(f->bookkeeping_type!=BOOKKEEPING_TYPE_EMPTY && f->primary_path && path_are_match(f->primary_path,target)){
                if(f->presents_as!=sd_hub.region) { f->presents_as=sd_hub.region; fav_unsaved=true; }
                break;
            }
        }
        view_grid_invalidate_settings();
    }
    if(target) path_free(target);
    switch(cmd) {
    case HC_SESSION:
        if(e && e->type==ENTRY_TYPE_ROM) {
            sd_close(m);
            m->load.load_return_mode=MENU_MODE_BROWSER;
            view_load_rom_option(HC_SESSION);
            open_game_settings(m,NULL);
            sound_play_effect(SFX_SETTING);
        }
        break;
    case HC_RENAME_TAB: {
        int i=m->browser.folder_slot-1;
        if((unsigned)i<m->settings.folders.count) {
            sd_close(m);
            kb_open_tab(KB_FOLDER_TAB,i,folder_title(&m->settings.folders,i));
        }
        break;
    }
    case HC_QUICK: case HC_MARK: shortcut(m,cmd==HC_MARK); break;
    case HC_EXTERNAL:
        sd_close(m);
        m->load.load_return_mode=MENU_MODE_BROWSER;
        set_menu_next_mode(m,(void*)(intptr_t)sd_hub.mode);
        break;
    case HC_HISTORY: case HC_FAVORITES: case HC_LIBRARY: case HC_SORT: case HC_AUTO: case HC_SCAN: case HC_REFRESH:
        sd_close(m);
        view_grid_from_browser(cmd);
        m->next_mode=MENU_MODE_GAMES_GRID;
        break;
    case HC_BROWSER: case HC_CLOSE:
        sd_close(m);
        if(cmd==HC_BROWSER) change_file_tab(m,0);
        ensure_folder_visible(m);
        if(m->browser.folder_missing) m->browser.reload=false;
        if(m->browser.reload) {
            m->browser.reload=false;
            if(reload_directory(m)) {
                m->browser.valid=false;
                menu_show_error(m,UI("Could not reload folder","No se pudo volver a leer la carpeta."));
            }
        }
        break;
    case HC_CLEAR:
        fav_unsaved=false;
        view_grid_invalidate_settings();
        view_grid_from_browser(HC_FAVORITES);
        update_dynamic_labels(m);
        break;
    case HC_LAYOUT: view_grid_invalidate_settings(); break;
    case HC_UI: update_dynamic_labels(m); break;
    case HC_FAV: case HC_PLAY: case HC_BROWSER_ROW: case HC_FOLDER_CLEAR: case HC_DELETE: case HC_LINKS: {
        int i=sd_hub.browser_index;
        if(i>=a.ctx.count || a.ctx.entries[i].command!=cmd || !a.fn[i]) break;
        sd_fn_t f=a.fn[i];
        if(f==sd_manage || f==sd_tools || f==sd_folder_tools) { f(m,NULL); sound_play_effect(SFX_ENTER); break; }
        bool pin=f==toggle_folder_tab || f==unpin_active_tab;
        bool stay=page==H_TOOLS || f==set_rom_boot || f==toggle_pin_folder || f==toggle_favorite || pin;
        if(!stay) sd_close(m);
        if(f==open_game_settings) m->load.load_return_mode=MENU_MODE_BROWSER;
        if(f==toggle_pin_folder) view_grid_invalidate_settings();
        f(m,NULL);
        if(stay && sd_open) update_dynamic_labels(m);
        if(stay && sd_hub.error[0]) sound_play_effect(SFX_ERROR);
        else if(f==launch_game) sound_play_effect(SFX_LAUNCH);
        else if(!pin && f!=disk_launch_action && f!=toggle_pin_folder) sound_play_effect(SFX_SETTING);
        break;
    }
    default: break;
    }
}
static void sd_draw(menu_t *m,surface_t *display) {
    sd_actions_t a;
    sd_actions(m,&a);
    hub_prepare(&sd_hub,m);
    rdpq_attach(display,NULL);
    hub_draw(&sd_hub,m,&a.ctx,NULL);
    rdpq_detach_show();
}

bool view_browser_paging(void) {
    return !art_zoom && !kb_mode && !sd_open && !fcopy_phase && !folder_fav_working &&
           !b_hold && !pop_multi && !link_pick_active;
}
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC pop_options
#endif
static void process (menu_t *menu) {
    if(art_zoom) {
        if(menu->actions.back || menu->actions.enter) {
            art_zoom=false;
            b_skip_release=true;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }
    /* On-screen keyboard (Rename / Create folder): when open it owns all input. */
    if (kb_mode) { kb_process(menu); return; }

    /* Deferred file copy: drive it here (not in the menu action) so the blocking copy never
       runs alongside a mid-action display_get(). Holds all input until it finishes. */
    if (fcopy_phase) { file_copy_step(menu); return; }

    /* Folder-wide favourite: incremental so the popup can animate a progress bar.
       Frame 1: show the box. Frame 2: enumerate. Then a few ROMs per frame. */
    if (folder_fav_pending != 0) {
        if (!folder_fav_working) { folder_fav_working = true; return; }
        if (!folder_fav_scanned) { folder_fav_scan(); return; }   /* draw 0% before mutating */
        if (menu->actions.back) { folder_fav_cancel(menu); return; }   /* B = abort (full undo) */
        folder_fav_step(menu, 4);
        if (folder_fav_done >= folder_fav_total) folder_fav_finish(menu);
        return;
    }
    if(sd_open) { sd_process(menu); return; }
    /* Do not let a tab transition interrupt a range selection or a link. */
    if (!link_pick_active && !b_hold && !pop_multi &&
        (menu->actions.settings || menu->actions.tab_prev || menu->actions.tab_next)) {
        if(menu->actions.tab_prev || menu->actions.tab_next)
            view_tab_begin(folder_tab_index(&menu->settings.folders,library_count(),menu->browser.folder_slot));
        else {
            view_grid_from_browser(HC_NONE);
            menu->next_mode=MENU_MODE_GAMES_GRID;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    /* Up/Down (C-buttons fast-scroll via go_fast). */
    if (menu->browser.entries > 1) {
        int speed = menu->actions.go_fast ? POPUP_MAX_VIS : 1;
        bool can_wrap = (b_hold == 0 && !pop_multi);   /* not mid hold-B multi-select */
        if (menu->actions.go_up) {
            if (can_wrap && menu->browser.selected == 0)
                menu->browser.selected = menu->browser.entries - 1;
            else { menu->browser.selected -= speed; if (menu->browser.selected < 0) menu->browser.selected = 0; }
            sound_play_effect(SFX_CURSOR);
        } else if (menu->actions.go_down) {
            if (can_wrap && menu->browser.selected == menu->browser.entries - 1)
                menu->browser.selected = 0;
            else { menu->browser.selected += speed; if (menu->browser.selected >= menu->browser.entries) menu->browser.selected = menu->browser.entries - 1; }
            sound_play_effect(SFX_CURSOR);
        }
        menu->browser.entry = &menu->browser.list[menu->browser.selected];
    }

    /* The D-pad and stick keep manual filename scrolling. A range
       selection or a disk link must never jump across unvisited entries. */
    if(menu->actions.go_fast && (menu->actions.go_left || menu->actions.go_right) &&
       !menu->actions.go_up && !menu->actions.go_down && !b_hold && !pop_multi && !link_pick_active) {
        files_jump(menu,menu->actions.go_right?1:-1);
        return;
    }
    if(menu->actions.go_up || menu->actions.go_down || menu->actions.enter || menu->actions.options)
        files_letter=0;
    if (menu->actions.go_left)  { popup_hscroll -= 24; if (popup_hscroll < 0) popup_hscroll = 0; }
    if (menu->actions.go_right) { popup_hscroll += 24; }

    /* Link-pick (64DD): navigate freely (handled above); A enters a folder or, on the
       complementary-type file, links + boots; B goes up a directory; R cancels the link.
       Swallows the normal A/S/B/R handlers below for the duration. */
    if (link_pick_active) {
        if (menu->actions.options) { cancel_link_pick(); sound_play_effect(SFX_EXIT); return; }
        if (menu->actions.back) {
            if (!browser_at_root(menu)) {
                if (pop_directory(menu)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open last directory", "No se pudo volver a la carpeta anterior.")); }
                else popup_scroll = 0;
                sound_play_effect(SFX_EXIT);
            }
            return;
        }
        if (menu->actions.enter && menu->browser.entry) {
            int t = menu->browser.entry->type;
            if (t == ENTRY_TYPE_DIR) {
                if (push_directory(menu, menu->browser.entry->name, false)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open next directory", "No se pudo abrir la carpeta.")); }
                else popup_scroll = 0;
                sound_play_effect(SFX_ENTER);
            } else if (t == ENTRY_TYPE_ARCHIVE) {
                if (push_directory(menu, menu->browser.entry->name, true)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open file archive", "No se pudo abrir el archivo comprimido.")); }
                sound_play_effect(SFX_ENTER);
            } else if (link_pick_src_is_disc ? (t == ENTRY_TYPE_ROM) : (t == ENTRY_TYPE_DISK)) {
                finish_link_pick(menu);
            } else {
                sound_play_effect(SFX_ERROR);   /* not the type we're linking to */
            }
        }
        return;
    }
    if (menu->actions.options) {
        sd_begin(menu);

        sound_play_effect(SFX_SETTING);
        return;
    }

    if (!browser_at_root(menu)) root_b_primed = false;

    /* B: hold on a ROM toggles favorite; hold + sweep marks a whole range
       (committed on release so it never stutters); a short tap goes up a
       directory (double-tap at root → grid). Acting on release keeps a hold
       from also popping the directory. */
    {
        bool can_fav = menu->browser.entry && entry_is_favoritable(menu->browser.entry->type);
        joypad_buttons_t bh = {0};
        JOYPAD_PORT_FOREACH(port) { bh = joypad_get_buttons_held(port); if (bh.raw) break; }
        if (bh.b) {
            if(b_skip_release && !b_hold)return; /* B cancelled the pending tab. */
            if (b_hold == 0) {   /* first frame of the hold — remember the start */
                pop_start_fav = can_fav && popup_entry_is_fav(menu, menu->browser.entry);
            }
            b_hold++;
            /* Sweep with the D-pad / C-buttons → mark a range, visually only. */
            if (can_fav && b_hold >= 2 && (menu->actions.go_up || menu->actions.go_down)) {
                if (!pop_multi) {
                    pop_multi     = true;
                    pop_multi_add = !pop_start_fav;
                    pop_multi_lo  = pop_multi_hi = menu->browser.selected;
                }
                if (menu->browser.selected < pop_multi_lo) pop_multi_lo = menu->browser.selected;
                if (menu->browser.selected > pop_multi_hi) pop_multi_hi = menu->browser.selected;
            }
            /* Single toggle on a plain hold (no sweep). */
            if (can_fav && b_hold == 20 && !pop_multi) {
                toggle_favorite(menu, NULL);
                memset(file_marks,0,sizeof(file_marks));
                bookkeeping_save(&menu->bookkeeping);
                sound_play_effect(SFX_ENTER);
            }
            return;
        }
        if (pop_multi) {
            /* Commit the swept range to bookkeeping once, on release. This
               must take priority over b_skip_release, otherwise the very
               first sweep after opening the popup would be discarded. */
            mark_range_favorite(menu, pop_multi_lo, pop_multi_hi, pop_multi_add);
            memset(file_marks,0,sizeof(file_marks));
            rumble_favorite();
            bookkeeping_save(&menu->bookkeeping);
            sound_play_effect(SFX_ENTER);
            pop_multi = false;
            b_hold = 0;
            b_skip_release = false;
            return;
        }
        if (b_skip_release) {
            b_skip_release = false;
        } else if (b_hold > 0 && b_hold < 20) {
            if(folder_at_anchor(menu)) {
                change_file_tab(menu,0);
                sound_play_effect(SFX_EXIT);
            } else if (browser_at_root(menu)) {
                if (root_b_primed) {
                    root_b_primed = false; popup_scroll = 0;
                    menu->next_mode = MENU_MODE_GAMES_GRID;
                    sound_play_effect(SFX_CURSOR);
                } else {
                    root_b_primed = true;
                }
            } else {
                root_b_primed = false;
                if (pop_directory(menu)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open last directory", "No se pudo volver a la carpeta anterior.")); }
                sound_play_effect(SFX_EXIT);
            }
            b_hold = 0;
            return;
        }
        b_hold = 0;
    }

    /* A: launch/open whatever the cursor is on. */
    if (menu->actions.enter && menu->browser.entry) {
        entry_t *e = menu->browser.entry;
        switch (e->type) {
            case ENTRY_TYPE_DIR:
                if (push_directory(menu, e->name, false)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open next directory", "No se pudo abrir la carpeta.")); }
                else popup_scroll = 0;
                sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_ARCHIVE:
                if (push_directory(menu, e->name, true)) { menu->browser.valid = false; menu_show_error(menu, UI("Couldn't open file archive", "No se pudo abrir el archivo comprimido.")); }
                sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_ROM:      launch_game(menu, NULL); sound_play_effect(SFX_LAUNCH); break;
            case ENTRY_TYPE_DISK:     launch_disk(menu); break;
            case ENTRY_TYPE_EMULATOR: menu->next_mode = MENU_MODE_LOAD_EMULATOR; sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_LNRA:
                art_zoom=true;
                sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_IMAGE:    menu->next_mode = MENU_MODE_IMAGE_VIEWER;  sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_MUSIC:    menu->next_mode = MENU_MODE_MUSIC_PLAYER;  sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_TEXT:     menu->next_mode = MENU_MODE_TEXT_VIEWER;   sound_play_effect(SFX_ENTER); break;
            case ENTRY_TYPE_ARCHIVED: menu->next_mode = MENU_MODE_EXTRACT_FILE;  sound_play_effect(SFX_ENTER); break;
            default:                  menu->next_mode = MENU_MODE_FILE_INFO;     sound_play_effect(SFX_ENTER); break;
        }
    }

}

static void art_zoom_draw(void) {
    int l=VISIBLE_AREA_X0,t=VISIBLE_AREA_Y0,w=VISIBLE_AREA_WIDTH,h=VISIBLE_AREA_HEIGHT;
    const surface_t *s=&preview.image;
    if(s->buffer) {
        char label[48];
        snprintf(label,sizeof(label),"LNRA   /   %s   /   %d x %d",
                 surface_get_format(s)==FMT_CI8?"CI8":"RGBA16",s->width,s->height);
        shelf_label(l,t+18,w,ALIGN_CENTER,STL_BLUE,label);
        es_art_draw(s,l+4,t+28,w-8,h-67);
    } else shelf_label(l,t+h/2,w,ALIGN_CENTER,STL_YELLOW,preview.step<0?
        UI("Cannot read LNRA. Check the file.","No se pudo leer la carátula LNRA."):
        UI("Loading image...","Cargando imagen..."));
    ui_components_actions_bar_buttons_draw(NULL,UI("B: Back","B: Volver"),NULL,NULL,NULL);
}

static void draw (menu_t *menu, surface_t *d) {
    if(sd_open) { sd_draw(menu,d); return; }
    if(kb_mode) { view_library_editor_draw(menu,d); return; }
    rdpq_attach(d,NULL);

    ui_components_box_draw(0,0,640,480,RGBA32(0,0,0,255));
    if(art_zoom)art_zoom_draw();
    else draw_file_popup(menu);

    if (folder_fav_working) folder_fav_popup_draw();
    if(fcopy_phase) fcopy_popup_draw();
    rdpq_detach_show();

}

void view_browser_history_return(menu_t *menu, bool reopen) {
    reopen_pending=reopen;
    menu->next_mode=MENU_MODE_BROWSER;
}
void view_browser_open_tab(menu_t *menu) { view_browser_open_folder_tab(menu,0); }
void view_browser_open_folder_tab(menu_t *menu,int slot) {
    requested_folder=slot;
    root_b_primed=false;
    menu->next_mode=MENU_MODE_BROWSER;
}
void view_browser_release_art(void) {window_drop();}
void view_browser_init (menu_t *menu) {
    if(window.parked && menu->browser.valid && !menu->browser.reload &&
       requested_folder<0 && !menu->browser.select_file && preview.mode==menu->settings.emu_art)
        window.parked=false;
    else preview_reset();
    if(menu->browser.select_file || lp_pending) leave_folder(menu);
    else if(requested_folder>=0) change_file_tab(menu,requested_folder);
    else ensure_folder_visible(menu);
    requested_folder=-1;
    if(menu->browser.folder_missing) menu->browser.reload=false;
    cancel_link_pick();   /* never carry a stale link-pick across a browser (re)entry */
    if (lp_pending) {     /* grid hand-off: arm a disclink-mode link-pick for an expansion disc */
        link_pick_active      = true;
        link_pick_src_is_disc = true;     /* source is the disc; we pick its base ROM */
        link_pick_src         = NULL;     /* disclink mode boots by favorite id, not a stored path */
        strncpy(link_pick_name, lp_pending_name, sizeof link_pick_name - 1);
        link_pick_name[sizeof link_pick_name - 1] = '\0';
        link_pick_disclink    = true;
        strncpy(link_pick_disc_code, lp_pending_code, sizeof link_pick_disc_code - 1);
        link_pick_disc_code[sizeof link_pick_disc_code - 1] = '\0';
        link_pick_disc_fav    = lp_pending_fav;
        lp_pending = false;

    }

    sd_open=false;

    root_b_primed = false;
    b_hold = 0;
    pop_multi = false;

    b_skip_release = true;     /* ignore B held from whatever mode we came from */

    if (!menu->browser.valid) {

        if (load_directory(menu)) {
            /* The saved/last directory failed to open (deleted, renamed, a stale default, or
               a momentary SD read hiccup after another view touched the card). Fall back to
               the SD root and RETRY before surfacing an error, so the user lands on a working
               file list instead of being stranded on the error box (e.g. backing out of Menu
               Information). Only error if even the root won't open. */
            path_free(menu->browser.directory);
            menu->browser.directory = path_init(menu->storage_prefix, "");
            if (load_directory(menu)) {
                menu_show_error(menu, UI("Error while opening initial directory", "No se pudo abrir la carpeta inicial."));
            } else {
                menu->browser.valid = true;
            }
        } else {
            menu->browser.valid = true;
        }
    }

    if (menu->browser.select_file) {
        if (select_file(menu, menu->browser.select_file)) {
            menu->browser.valid = false;
            menu_show_error(menu, UI("Error while navigating to file", "No se pudo acceder al archivo."));
        }
        path_free(menu->browser.select_file);
        menu->browser.select_file = NULL;
    }

    if (menu->browser.reload) {
        menu->browser.reload = false;
        if (reload_directory(menu)) {
            menu_show_error(menu, UI("Error while reloading current directory", "No se pudo volver a leer la carpeta."));
            menu->browser.valid = false;
        }
    }

    if(reopen_pending) {
        reopen_pending=false;
        sd_open=true;
        hub_resume(&sd_hub);
        sd_hub.emulator=menu->browser.entry && menu->browser.entry->type==ENTRY_TYPE_EMULATOR;
        update_dynamic_labels(menu);
    }
    if(fm_requested) {
        fm_requested=false;
        sd_begin(menu);
        entry_t *e=menu->browser.entry;
        if(!e || e->type==ENTRY_TYPE_DIR || entry_is_favoritable(e->type)) sd_hub.page=H_MANAGE;
    }

}

void view_browser_open_path(menu_t *menu,path_t *folder) {
    leave_folder(menu);
    browser_list_free(menu);
    path_free(menu->browser.directory);
    menu->browser.directory=folder;
    menu->browser.valid=false;
    menu->browser.reload=false;
    view_browser_open_tab(menu);
}

void view_browser_open_popup(menu_t *menu) {

    popup_scroll    = 0;
    root_b_primed   = false;
    /* Open at the configured default folder, not wherever we last browsed. */
    const char *dd = menu->settings.default_directory;
    while (dd[0] == '/') dd++;
    path_t *d = path_init(menu->storage_prefix, (char *)dd);
    if (!directory_exists(path_get(d))) { path_free(d); d = path_init(menu->storage_prefix, ""); }
    view_browser_open_path(menu,d);
}

void view_browser_open_file_management(menu_t *menu, path_t *rom_path) {
    if (menu->browser.select_file) path_free(menu->browser.select_file);
    menu->browser.select_file = path_clone(rom_path);

    fm_requested    = true;
    popup_scroll    = 0;
    root_b_primed   = false;
    menu->next_mode = MENU_MODE_BROWSER;
}

void view_browser_display (menu_t *menu, surface_t *display) {
    if(!view_tab_pending())process(menu);
    if(view_tab_pending()) {
        int tab=view_tab_tick(menu,display);
        if(tab==TAB_WAIT)return;
        if(tab!=TAB_KEEP)browse_to_tab(menu,tab);
        else if(menu->actions.back)b_skip_release=true;
    }

    /* Flush pending favorite toggles ONCE on the way out of the browser (any next_mode change),
       instead of rewriting the whole favorites.ini on every toggle. Covers R-to-grid, launch,
       link, etc. -- the only loss case is cutting power while still inside the browser. */
    if (menu->next_mode != MENU_MODE_BROWSER && fav_unsaved) {
        bookkeeping_save_favorites(&menu->bookkeeping);
        fav_unsaved = false;
    }

    if(menu->next_mode==MENU_MODE_LOAD_EMULATOR && menu->browser.entry &&
       preview.mode==menu->settings.emu_art) {
        es_tile_t *s=window_find(menu->browser.selected);
        if(s && s->kind==2) {
            surface_t copy=es_reuse_ci8(menu->browser.entry->name,s->image,view_grid_preview_work());
            if(copy.buffer)window_park(s,copy);
        }
    }
    if(window.parked) {
        es_cancel();es_catalog_pause();
        preview.index=-1;preview.image=(surface_t){0};
    } else if(sd_open || kb_mode || fcopy_phase || folder_fav_pending || menu->next_mode!=MENU_MODE_BROWSER) preview_reset();
    else preview_step(menu);
    if(es_options&ES_PENDING) {
        if(menu->next_mode!=MENU_MODE_BROWSER) es_reset_sources(media_dir);
        else if(sd_open && (sd_hub.emulator || sd_hub.page==H_FILES))
            es_discover(path_get(menu->browser.directory));
    }
    draw(menu, display);
}
