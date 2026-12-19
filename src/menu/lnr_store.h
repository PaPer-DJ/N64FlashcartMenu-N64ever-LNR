/* Small INI files only. A complete staged file is checked before any rename.
 * FatFs paths for f_rename/f_unlink do not include the libdragon prefix. */
#ifndef LNR_STORE_H
#define LNR_STORE_H
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "ini_parser.h"
#include "utils/fs.h"
#ifdef __mips__
#include <fatfs/ff.h>
static inline bool store_move(char *a,char *b) {
    return f_rename(strip_fs_prefix(a),strip_fs_prefix(b)) == FR_OK;
}
static inline bool store_drop(char *a) { return f_unlink(strip_fs_prefix(a)) == FR_OK; }
static inline file_presence_t store_check(char *p) { return file_presence(p); }
#else
#include <errno.h>
#include <sys/stat.h>
static inline bool store_move(char *a,char *b) { return rename(a,b)==0; }
static inline bool store_drop(char *a) { return remove(a)==0; }
static inline file_presence_t store_check(char *p) {
    struct stat s;
    if (stat(p,&s)==0) return S_ISREG(s.st_mode)?FILE_PRESENCE_PRESENT:FILE_PRESENCE_UNKNOWN;
    return errno==ENOENT?FILE_PRESENCE_ABSENT:FILE_PRESENCE_UNKNOWN;
}
#endif
enum { STORE_LIMIT=128 };
static inline bool store_side(char *dest,const char *path,const char *ext) {
    if (!path || strlen(path)+strlen(ext)>=STORE_LIMIT) return false;
    strcpy(dest,path);
    char *dot=strrchr(dest,'.');
    if (!dot || strcasecmp(dot,".ini")) dot=dest+strlen(dest);
    strcpy(dot,ext);
    return true;
}
static inline bool store_commit(ini_t *ini,char *path,bool keep_backup,bool recovering) {
    char tmp[STORE_LIMIT],bak[STORE_LIMIT];
    if(!store_side(tmp,path,".tmp") || !store_side(bak,path,".bak")) return false;
    file_presence_t current=store_check(path), previous=store_check(bak);
    if(current==FILE_PRESENCE_UNKNOWN || previous==FILE_PRESENCE_UNKNOWN) return false;
    if(!ini_save(ini,tmp) || !ini_verify(ini,tmp)) return false;
    bool rotate=current==FILE_PRESENCE_PRESENT && !recovering;
    if(rotate) {
        if(previous==FILE_PRESENCE_PRESENT && !store_drop(bak)) return false;
        if(!store_move(path,bak)) return false;
    } else if(current==FILE_PRESENCE_PRESENT) {
        /* Recovering from a good backup. Never replace that backup with a bad primary. */
        if(previous!=FILE_PRESENCE_PRESENT || !store_drop(path)) return false;
    }
    if(!store_move(tmp,path)) {
        if(rotate) store_move(bak,path);
        return false;
    }
    if(!keep_backup && rotate) store_drop(bak);
    return true;
}
#endif
