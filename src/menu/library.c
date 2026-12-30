/**
 * @file library.c
 * @brief Pinned library galleries (folders pinned from the browser as extra grid tabs).
 * @ingroup menu
 */

#include <libdragon.h>
#include <fatfs/ff.h>
#include "sound.h"
#include <stdlib.h>
#include <string.h>

#include "fs_filter.h"
#include "ini_parser.h"
#include "lnr_store.h"
#include "library.h"
#include "folder_tabs.h"
#include "utils/fs.h"

#define LIBRARIES_INI_SECTION "libraries"

static char      *libraries_ini_path          = NULL;
static library_t  libraries[LIBRARIES_MAX];
static int        libraries_count             = 0;

void library_init (const char *ini_path) {
    free(libraries_ini_path);
    libraries_ini_path = ini_path ? strdup(ini_path) : NULL;
}

static void cancel_scan(library_t *lib);

void library_free_items (library_t *lib) {
    if (!lib) return;
    cancel_scan(lib);
    if (lib->items) {
        for (int i = 0; i < lib->count; i++) {
            path_free(lib->items[i].primary_path);
            path_free(lib->items[i].secondary_path);
        }
        free(lib->items);
        lib->items = NULL;
    }
    lib->count   = 0;
    lib->partial = LIB_SCAN_COMPLETE;
    lib->scanned = false;
}

void library_deinit (void) {
    for (int i = 0; i < libraries_count; i++) {
        library_free_items(&libraries[i]);
        path_free(libraries[i].path);
        libraries[i].path = NULL;
    }
    libraries_count = 0;
    free(libraries_ini_path);
    libraries_ini_path = NULL;
}

void library_load (void) {
    for (int i = 0; i < libraries_count; i++) {
        library_free_items(&libraries[i]);
        path_free(libraries[i].path);
    }
    memset(libraries, 0, sizeof(libraries));
    libraries_count = 0;

    char bak[STORE_LIMIT];
    if (libraries_ini_path && store_check(libraries_ini_path)==FILE_PRESENCE_ABSENT &&
        store_side(bak,libraries_ini_path,".bak") && store_check(bak)==FILE_PRESENCE_PRESENT)
        store_move(bak,libraries_ini_path);
    if (!libraries_ini_path || !file_exists(libraries_ini_path)) {
        return;
    }

    ini_t *ini = ini_try_load(libraries_ini_path);
    if (!ini) return;

    char key[24];
    for (int i = 0; i < LIBRARIES_MAX; i++) {
        snprintf(key, sizeof(key), "%d_path", i);
        const char *path_str = ini_get_string(ini, LIBRARIES_INI_SECTION, key, "");
        if (!path_str[0]) break;   /* indices are contiguous by construction */

        snprintf(key, sizeof(key), "%d_name", i);
        const char *name_str = ini_get_string(ini, LIBRARIES_INI_SECTION, key, "");

        library_t *lib = &libraries[libraries_count];
        strncpy(lib->name, name_str, sizeof(lib->name) - 1);
        lib->name[sizeof(lib->name) - 1] = '\0';
        snprintf(key,sizeof(key),"%d_literal",i);
        lib->literal=ini_get_bool(ini,LIBRARIES_INI_SECTION,key,false);
        lib->path    = path_create(path_str);
        lib->items   = NULL;
        lib->count   = 0;
        lib->scanned = false;
        libraries_count++;
    }

    ini_free(ini);
}

/* Persist compacted indices first. A failed SD write leaves the live list intact. */
static bool library_write_except(int skip) {
    if(!libraries_ini_path) return false;
    ini_t *ini=ini_create();
    if(!ini) return false;
    bool ok=true;
    int dst=0;
    for(int i=0;i<libraries_count && ok;i++) {
        if(i==skip) continue;
        char key[24];
        const char *path=path_get(libraries[i].path);
        snprintf(key,sizeof(key),"%d_name",dst);
        ini_set_string(ini,LIBRARIES_INI_SECTION,key,libraries[i].name);
        ok=!strcmp(ini_get_string(ini,LIBRARIES_INI_SECTION,key,""),libraries[i].name);
        if(libraries[i].literal) {
            snprintf(key,sizeof(key),"%d_literal",dst);
            ini_set_bool(ini,LIBRARIES_INI_SECTION,key,true);
        }
        snprintf(key,sizeof(key),"%d_path",dst++);
        ini_set_string(ini,LIBRARIES_INI_SECTION,key,path);
        ok=ok && !strcmp(ini_get_string(ini,LIBRARIES_INI_SECTION,key,""),path);
    }
    ok=ok && store_commit(ini,libraries_ini_path,false,false);
    ini_free(ini);
    return ok;
}

int library_count (void) {
    return libraries_count;
}

library_t *library_get (int i) {
    if (i < 0 || i >= libraries_count) return NULL;
    return &libraries[i];
}

int library_find_by_path (path_t *folder) {
    if (!folder) return -1;
    for (int i = 0; i < libraries_count; i++) {
        if (path_are_match(libraries[i].path, folder)) return i;
    }
    return -1;
}

bool library_add (const char *name, path_t *folder) {
    if (!folder || libraries_count >= LIBRARIES_MAX) return false;
    if (library_find_by_path(folder) >= 0) return false;

    library_t *lib = &libraries[libraries_count];
    const char *label = (name && name[0]) ? name : path_last_get(folder);
    strncpy(lib->name, label, sizeof(lib->name) - 1);
    lib->name[sizeof(lib->name) - 1] = '\0';
    lib->literal=name && *name;
    lib->path    = path_clone(folder);
    if (!lib->path) return false;
    lib->items   = NULL;
    lib->count   = 0;
    lib->partial = LIB_SCAN_COMPLETE;
    lib->scanned = false;
    libraries_count++;

    if (!library_write_except(-1)) {
        libraries_count--;
        path_free(lib->path);
        memset(lib,0,sizeof(*lib));
        return false;
    }
    return true;
}

const char *library_title(const library_t *lib) {
    const char *leaf=path_last_get(lib->path);
    /* Legacy pins stored the first 31 bytes of the actual folder name.
       Preserve hand-edited INI names, even if they start with digits. */
    if(*lib->name && (lib->literal || strncmp(lib->name,leaf,sizeof(lib->name)-1)))
        return lib->name;
    return tab_auto_title(leaf);
}

bool library_rename_tab(int index,const char *label) {
    library_t *lib=library_get(index);
    if(!lib || strlen(label)>=sizeof(lib->name)) return false;
    char old[sizeof(lib->name)];
    memcpy(old,lib->name,sizeof(old));
    bool literal=lib->literal;
    lib->literal=!!*label;
    snprintf(lib->name,sizeof(lib->name),"%s",*label?label:path_last_get(lib->path));
    if(library_write_except(-1)) return true;
    memcpy(lib->name,old,sizeof(old));
    lib->literal=literal;
    return false;
}

bool library_remove (int i) {
    if (i < 0 || i >= libraries_count || !library_write_except(i)) return false;

    library_free_items(&libraries[i]);
    path_free(libraries[i].path);

    for (int j = i; j < libraries_count - 1; j++) {
        libraries[j] = libraries[j + 1];
    }
    memset(&libraries[libraries_count - 1], 0, sizeof(library_t));
    libraries_count--;

    return true;
}

/* A single depth-first iterator is shared across tabs. FatFs lets us
   explicitly close directories on cancel, on error or at the ROM limit.
   No menu, music or artwork pointers survive in the traversal. */
typedef struct scan_dir {
    struct scan_dir *parent;
    path_t *folder;
    DIR dir;
} scan_dir_t;

static struct {
    library_t *owner;
    scan_dir_t *top;
    unsigned capacity;
    void *reserve;
} scan;

static void pop_dir(void) {
    scan_dir_t *node=scan.top;
    scan.top=node->parent;
    f_closedir(&node->dir);
    path_free(node->folder);
    free(node);
}
static void cancel_scan(library_t *lib) {
    if (scan.owner!=lib) return;
    while (scan.top) pop_dir();
    free(scan.reserve);
    memset(&scan,0,sizeof(scan));
}

static bool push_dir(path_t *folder) {
    if (!folder) { scan.owner->partial=LIB_SCAN_MEMORY; return false; }
    scan_dir_t *node=calloc(1,sizeof(*node));
    if (!node || f_opendir(&node->dir,strip_fs_prefix(path_get(folder)))!=FR_OK) {
        scan.owner->partial=node?LIB_SCAN_IO:LIB_SCAN_MEMORY;
        path_free(folder);
        free(node);
        return false;
    }
    node->folder=folder;
    node->parent=scan.top;
    scan.top=node;
    return true;
}

static bool store_entry(library_t *lib,path_t *p,bool disk) {
    if (lib->count==(int)scan.capacity) {
        unsigned n=scan.capacity+64;
        if (n>LIBRARY_ITEMS_MAX) n=LIBRARY_ITEMS_MAX;
        bookkeeping_item_t *grown=realloc(lib->items,n*sizeof(*grown));
        if (!grown) { path_free(p); return false; }
        lib->items=grown;
        scan.capacity=n;
    }
    lib->items[lib->count++]=(bookkeeping_item_t){
        .primary_path=p, .bookkeeping_type=disk?BOOKKEEPING_TYPE_DISK:BOOKKEEPING_TYPE_ROM
    };
    return true;
}
/* PCE64 v0.1 pads its .z64 to 64 KiB. A 64-byte metadata block and a
 * HuCard (8 KiB..2.5 MiB) follow offset 0x110000. Filter on dir metadata
 * first. Never probe normal 4+ MiB N64 ROMs or use a directory-name guess.
 * On an I/O failure keep the entry rather than hiding a possible N64 ROM. */
static bool pce64_wrapper(path_t *p,const FILINFO *info) {
    if(info->fsize<0x120000 || info->fsize>0x3a0000 || (info->fsize&0xffff))return false;
    const char *ext=strrchr(info->fname,'.');
    if(!ext || strcasecmp(ext,".z64"))return false;
    FILE *f=fopen(path_get(p),"rb");
    if(!f)return false;
    setbuf(f,NULL);
    unsigned char h[38];
    bool yes=fread(h,1,sizeof(h),f)==sizeof(h) && !memcmp(h,"\x80\x37\x12\x40",4)
        && !memcmp(h+32,"PCE64 ",6) && !fseek(f,0x110000,SEEK_SET)
        && fread(h,1,8,f)==8 && !memcmp(h,"PCE64GM1",8);
    fclose(f);
    sound_checkpoint();
    return yes;
}
bool library_scan_step(library_t *lib) {
    if (!lib || !lib->path || lib->scanned) return true;
    if (scan.owner!=lib) {
        if (scan.owner) library_free_items(scan.owner);
        scan.owner=lib;
        lib->partial=LIB_SCAN_COMPLETE;
        /* Leave space for the UI, SD and the audio mixer even if
           importing all 1024 paths on a 4 MiB machine is impossible. */
        scan.reserve=malloc(64*1024);
        if (!scan.reserve) { lib->partial=LIB_SCAN_MEMORY; goto done; }
        if (!push_dir(path_try_compact(path_get(lib->path)))) goto done;
    }
    unsigned start=(unsigned)get_ticks_ms();
    for (unsigned i=0;scan.top && i<64;++i) {
        if ((i&7)==0) sound_checkpoint();
        if (i && (unsigned)get_ticks_ms()-start>=4u) break;
        FILINFO info;
        bool read_ok=f_readdir(&scan.top->dir,&info)==FR_OK;
        if (!read_ok || !info.fname[0]) {
            if(!read_ok) lib->partial=LIB_SCAN_IO;
            pop_dir();
            continue;
        }
        bool folder=info.fattrib&AM_DIR;
        if (folder && (info.fname[0]=='.' || !strcasecmp(info.fname,"media") ||
            !strcasecmp(info.fname,"media.png") || !strcasecmp(info.fname,"thumbnails") ||
            !strcasecmp(info.fname,"Named_Boxarts") || !strcasecmp(info.fname,"Named_Snaps") ||
            !strcasecmp(info.fname,"Named_Titles") || !strcasecmp(info.fname,"Named_Logos"))) continue;
        bool disk=!folder && file_has_extensions(info.fname,disk_extensions);
        if (!folder && !disk && !file_has_extensions(info.fname,n64_rom_extensions)) continue;
        path_t *p=path_try_child(scan.top->folder,info.fname);
        if (!p) { lib->partial=LIB_SCAN_MEMORY; goto done; }
        if (path_is_hidden(p)) { path_free(p); continue; }
        if (folder) {
            if(!push_dir(p) && lib->partial==LIB_SCAN_MEMORY) goto done;
            continue;
        }
        if(!disk && pce64_wrapper(p,&info)){path_free(p);continue;}
        /* Exactly 1024 is a complete gallery until another visible ROM exists. */
        if(lib->count==LIBRARY_ITEMS_MAX) {
            path_free(p);
            lib->partial=LIB_SCAN_LIMIT;
            goto done;
        }
        if(!store_entry(lib,p,disk)) { lib->partial=LIB_SCAN_MEMORY; goto done; }
    }
    if (scan.top) return false;
done:
    cancel_scan(lib);
    if (lib->items && lib->count>0) {
        bookkeeping_item_t *smaller=realloc(lib->items,lib->count*sizeof(*smaller));
        if (smaller) lib->items=smaller;
    }
    lib->scanned=true;
    return true;
}
