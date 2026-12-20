#ifndef LNR_FOLDER_TABS_H
#define LNR_FOLDER_TABS_H
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* Slots are one-based. Zero is the ordinary Files tab. Directory lists and
   images are never cached here. Only the paths are persisted. */
#define FOLDER_TABS_MAX 8
typedef struct {
    char *path[FOLDER_TABS_MAX];
    uint8_t order[FOLDER_TABS_MAX];
    uint8_t count,visible;
} folder_tabs_t;

static inline bool folder_dot_path(const char *p) {
    return p && (p[0]=='.' || strstr(p,"/.") || strstr(p,"\\."));
}
static inline bool folder_path_valid(const char *p) {
    if(!p || *p!='/' || !p[1] || strlen(p)>=256 || p[strlen(p)-1]=='/' ||
       strpbrk(p,":\\\r\n") || strstr(p,"//")) return false;
    for(const char *s=p; s; s=strchr(s+1,'/')) {
        if(s[1]=='.' && (!s[2] || s[2]=='/' ||
           (s[2]=='.' && (!s[3] || s[3]=='/')))) return false;
    }
    return true;
}
static inline int folder_find(const folder_tabs_t *t,const char *path) {
    for(int i=0;i<t->count;i++) if(!strcasecmp(t->path[i],path)) return i+1;
    return 0;
}
static inline void folder_tabs_refresh(folder_tabs_t *t,bool show_hidden) {
    t->visible=0;
    for(int i=0;i<t->count;i++)
        if(show_hidden || !folder_dot_path(t->path[i])) t->order[t->visible++]=i+1;
}
static inline void folder_tabs_clear(folder_tabs_t *t) {
    for(int i=0;i<t->count;i++) free(t->path[i]);
    *t=(folder_tabs_t){0};
}
static inline int folder_first(int libs) { return libs ? libs+1 : 2; }
static inline int files_tab(const folder_tabs_t *t,int libs) {
    return folder_first(libs)+t->visible;
}
static inline int folder_tab_index(const folder_tabs_t *t,int libs,int slot) {
    if(!slot) return files_tab(t,libs);
    for(int i=0;i<t->visible;i++) if(t->order[i]==slot) return folder_first(libs)+i;
    return -1;
}
static inline int folder_tab_slot(const folder_tabs_t *t,int libs,int tab) {
    unsigned i=(unsigned)(tab-folder_first(libs));
    return i<t->visible ? t->order[i] : 0;
}
static inline int tab_destination(int current,int dir,int libs,const folder_tabs_t *t) {
    int count=files_tab(t,libs)+1;
    return (current+dir+count)%count;
}
#endif
