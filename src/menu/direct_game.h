#ifndef LNR_DIRECT_GAME_H
#define LNR_DIRECT_GAME_H
/* Work exclusively from the lists already loaded by menu_init. No directory
   walks, metadata or artwork. A removed card entry can never pick the menu. */
static bool direct_rom(bookkeeping_item_t *it) {
    if(it->bookkeeping_type!=BOOKKEEPING_TYPE_ROM || !it->primary_path) return false;
    const char *name=path_last_get(it->primary_path);
    if(!name || !strncasecmp(name,"sc64menu",8)) return false;
    const char *ext=strrchr(name,'.');
    return ext && (!strcasecmp(ext,".z64") || !strcasecmp(ext,".v64") || !strcasecmp(ext,".n64") || !strcasecmp(ext,".rom"));
}
static path_t *direct_list(bookkeeping_item_t *items,int n,bool random,uint32_t seed) {
    int start=0;
    if(random) {
        unsigned count=0;
        for(int i=0;i<n;i++) if(direct_rom(items+i)) {
            seed=seed*1664525u+1013904223u;
            if((uint32_t)(((uint64_t)seed * ++count)>>32)==0) start=i;
        }
        if(!count) return NULL;
    }
    for(int i=0;i<n;i++) {
        bookkeeping_item_t *it=items+(start+i)%n;
        if(!direct_rom(it)) continue;
        if(file_exists(path_get(it->primary_path))) return path_clone(it->primary_path);
        if(!random) break; /* don't substitute a different game for a missing last ROM */
    }
    return NULL;
}
static path_t *direct_pick(bookkeeping_t *book,unsigned mode,uint32_t seed) {
    if(mode==2) {
        path_t *fav=direct_list(book->favorite_items,FAVORITES_COUNT,true,seed);
        if(fav) return fav;
    }
    return direct_list(book->history_items,HISTORY_COUNT,mode==2,seed);
}
#endif
