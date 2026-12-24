#ifndef LNR_PATHS_H
#define LNR_PATHS_H
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define LNR_STATES "/lnr-savestates"
#define LNR_PAKS   "/lnr-paks"
#define LNR_SHOTS  "/lnr-screenshots"
#define OLD_STATES "/savestates-lnr"
#define OLD_PAKS   OLD_STATES "/paks"
#define OLD_SHOTS  "/screenshots-lnr"
enum { LNR_NAME_CAP=40, LNR_DIR_CAP=64 };

/* Keep a stable path when the ROM file or its enclosing library is renamed.
 * The internal title is a fixed-width field, not a C string. Never allow
 * FAT separators, control bytes, dot components or nonportable code pages. */
static inline void lnr_folder(char *out,const char *title,uint64_t id) {
    unsigned n=0;
    for(unsigned i=0;i<20 && title[i];i++) {
        unsigned c=(unsigned char)title[i];
        if(c<=32 || c>126 || strchr(".\\/:*?\"<>|",c)) {
            if(n && out[n-1]!=' ')out[n++]=' ';
        } else out[n++]=(char)c;
    }
    if(n && out[n-1]==' ')n--;
    if(!n) { memcpy(out,"N64",3); n=3; }
    snprintf(out+n,LNR_NAME_CAP-n," [%08lX%08lX]",(unsigned long)(id>>32),(unsigned long)(uint32_t)id);
}

static inline void lnr_path(char *out,const char *root,const char *title,uint64_t id) {
    size_t n=strlen(root);
    memcpy(out,root,n);
    out[n]='/';
    lnr_folder(out+n+1,title,id);
}
#endif
