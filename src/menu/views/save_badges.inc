/* One directory traversal per SD snapshot. The IGR writes sectors directly,
 * so size and FAT timestamps cannot distinguish a reservation from a save.
 * Rebuild in RAM after a boot or a file operation, never write an index.
 *
 * The list records outlive the cover cache. Their marks are 0 (unresolved),
 * 1 (absent), 2 (confirmed by the card), or an index + 3. A ROM whose header
 * arrives during the scan can subscribe to its bit before the save is found.
 * No pointers to item arrays survive sorting, deletion or a library rescan. */
typedef struct {
    uint64_t id[32];
    uint32_t hits,filter;
} badge_group_t;
enum { BADGE_MISS=1, BADGE_VALID=2, BADGE_BASE=3, BADGE_CONTENT=65535 };
static struct {
    badge_group_t *groups;
    DIR *dir;
    unsigned count;
    bool started,any,turn,legacy,child;
    char folder[LNR_DIR_CAP];
    int row;
    uint32_t flow;
} badges;

static bool badge_saved(unsigned mark) {
    if(mark<BADGE_BASE)return mark==BADGE_VALID;
    unsigned i=mark-BADGE_BASE;
    return i<badges.count && (badges.groups[i/32].hits & (1u<<(i%32)));
}

/* Resolving a new header is off the draw path. Compare the full identity,
 * not the four-letter box-art code, which is shared by different revisions.
 * Only actual saves and the first, overlapping metadata pass need storage. */
static unsigned badge_find(uint64_t id,bool add) {
    /* Skip whole groups with no possible match. This filter consumes
       otherwise unused alignment padding. Only an exact ID can match. */
    unsigned bit=1u<<((unsigned)(id^(id>>32))&31);
    unsigned i=badges.count;
    for(unsigned base=0;base<i;base+=32) {
        badge_group_t *g=&badges.groups[base/32];
        if(!(g->filter&bit))continue;
        for(unsigned j=0;j<32 && base+j<i;j++)
            if(g->id[j]==id)return base+j+BADGE_BASE;
    }
    if(!add || i>=FAVORITES_COUNT)return BADGE_MISS;
    if(!(i%32)) {
        badge_group_t *p=realloc(badges.groups,(1+i/32)*sizeof(*p));
        if(!p)return BADGE_MISS;
        badges.groups=p;
        p[i/32].hits=p[i/32].filter=0;
    }
    badges.groups[i/32].filter|=bit;
    badges.groups[i/32].id[i%32]=id;
    badges.count++;
    return i+BADGE_BASE;
}

/* All aliases in Favorites, History and pinned galleries share this bit.
 * Never walk the SD or invalidate the other games after a single edit. */
static void badge_selected(bookkeeping_item_t *it) {
    unsigned mark=badge_find(card_id,cards->count!=0);
    if(mark>=BADGE_BASE) {
        unsigned i=mark-BADGE_BASE;
        uint32_t *hits=&badges.groups[i/32].hits,bit=1u<<(i%32);
        if(cards->count) { *hits|=bit;badges.any=true; }
        else *hits&=~bit;
    } else if(cards->count)mark=BADGE_VALID;
    it->save_mark=mark;
}

static void badge_capture(bookkeeping_item_t *it,uint64_t id) {
    if(!badges.started || it->bookkeeping_type!=BOOKKEEPING_TYPE_ROM)return;
    /* A zero CRC needs the existing content-based fallback, off the hot path. */
    if(!id) {
        if(!it->save_mark)it->save_mark=BADGE_CONTENT;
        return;
    }
    it->save_mark=badge_find(id,badges.dir!=NULL);
}

static void badge_close(void) {
    if(badges.dir) {
        if(badges.child)f_closedir(badges.dir+1);
        f_closedir(badges.dir);
        free(badges.dir);
        badges.dir=NULL;
    }
}

static void badge_forget(bookkeeping_item_t *list,int n) {
    for(int i=0;i<n;i++)list[i].save_mark=0;
}

void view_grid_files_changed(menu_t *menu) {
    if(!badges.started)return;
    badge_close();
    free(badges.groups);
    badges=(typeof(badges)){0};
    badge_forget(menu->bookkeeping.favorite_items,FAVORITES_COUNT);
    badge_forget(menu->bookkeeping.history_items,HISTORY_COUNT);
    for(int i=0;i<library_count();i++) {
        library_t *lib=library_get(i);
        if(lib && lib->items)badge_forget(lib->items,lib->count);
    }
}

/* The new root contains one level of game directories. Only accept our
 * bracketed keys. No recursion. Keep both iterators off the draw path. */
static void badge_legacy(void) {
    if(!badges.legacy && f_opendir(badges.dir,OLD_STATES)==FR_OK) {
        badges.legacy=true;
        strcpy(badges.folder,OLD_STATES);
    } else {
        free(badges.dir);
        badges.dir=NULL;
    }
}

/* At most 16 names and one 4 KiB header in a slice. Ignore duplicate slots
 * only after a real ST64 has passed the same checks as the Saves screen. */
static void badge_scan(void) {
    for(int k=0;k<16;k++) {
        FILINFO f;
        DIR *dir=badges.dir+badges.child;
        if(f_readdir(dir,&f)!=FR_OK || !f.fname[0]) {
            f_closedir(dir);
            if(badges.child)badges.child=false;
            else badge_legacy();
            return;
        }
        if(!badges.legacy && !badges.child) {
            size_t len=strlen(f.fname);
            if(!(f.fattrib&AM_DIR) || len<20 || len>=LNR_NAME_CAP ||
               f.fname[len-1]!=']' || f.fname[len-18]!='[' ||
               strpbrk(f.fname,"/\\:"))continue;
            strcpy(badges.folder,LNR_STATES "/");
            memcpy(badges.folder+sizeof(LNR_STATES),f.fname,len+1);
            badges.child=f_opendir(badges.dir+1,badges.folder)==FR_OK;
            return;
        }
        if(f.fsize!=RESUME_BYTES || (f.fattrib&AM_DIR) || strlen(f.fname)<20 ||
           strncasecmp(f.fname+16,".st",3) ||
           (badges.child && strncasecmp(f.fname,badges.folder+strlen(badges.folder)-17,16)))continue;
        uint64_t id=0;
        for(int j=0;j<16;j++) {
            unsigned c=(unsigned char)f.fname[j];
            unsigned v=c-'0';
            if(v>9) {
                v=(c|32u)-'a';
                if(v>5) { id=0; break; }
                v+=10;
            }
            id=id*16+v;
        }
        if(!id || badge_saved(badge_find(id,false)))continue;
        unsigned n=state_slot_number(f.fname+19);
        if(!n)continue;
        f.fname[19]=0;
        if(state_read_header(badges.folder,f.fname,id,n,NULL,false)) {
            unsigned mark=badge_find(id,true);
            if(mark>=BADGE_BASE) {
                unsigned i=mark-BADGE_BASE;
                badges.groups[i/32].hits|=1u<<(i%32);
                badges.any=true;
            }
        }
        return;
    }
}

static void badge_begin(menu_t *menu) {
    badges.row=-1;
    if(badges.started || cart_type!=CART_SC || strcmp(menu->storage_prefix,"sd:/"))return;
    badges.started=true;
    badges.dir=calloc(2,sizeof(DIR));
    if(!badges.dir)return;
    if(f_opendir(badges.dir,LNR_STATES)!=FR_OK)badge_legacy();
    /* Prime the first few slots before the first page. A large directory
       continues incrementally and never gates entry into the gallery. */
    unsigned start=get_ticks_ms();
    for(int i=0;i<4 && badges.dir && (unsigned)get_ticks_ms()-start<5u;i++) {
        if(!sound_allow_prefetch() || !sound_before_art())break;
        badge_scan();
    }
}

/* Favorites restored from INI may have just an art code. Resolve at most
 * one missing identity per spare frame, selected item first. A normal new
 * library entry already subscribed during load_rom_info_into. */
static void badge_step(void) {
    bool pending=badges.any && grid_items && scroll_row>=0 && scroll_row<total_rows &&
                 (badges.row!=scroll_row || badges.flow!=flow_passes);
    /* Interleave cached favorites with the rest of a long scan. */
    if(badges.dir && (!pending || badges.turn)) {
        badges.turn=false;
        badge_scan();
        return;
    }
    if(!pending)return;
    badges.turn=true;
    int last=visible_last_row(),first=row_first[scroll_row];
    int stop=last+1<total_rows ? row_first[last+1] : fav_count;
    bool waiting=false;
    for(int i=first-1;i<stop;i++) {
        int gi=i<first ? sel_fav : i;
        if(gi<first || gi>=stop)continue;
        int fi=fav_indices[gi];
        bookkeeping_item_t *it=grid_items+fi;
        if(!it->primary_path || it->bookkeeping_type!=BOOKKEEPING_TYPE_ROM ||
           !fav_entry_cache[fi].info_loaded)continue;
        if(it->save_mark==BADGE_CONTENT) {
            /* Some homebrew has no CRC. Read its content only at rest,
               and never reopen the header we have already seen. */
            if(!art_idle || badges.dir) { waiting=true; continue; }
            uint64_t id=state_content_id(it->primary_path,view_grid_idle_scratch());
            it->save_mark=id ? badge_find(id,false) : BADGE_MISS;
        } else {
            if(it->save_mark)continue;
            rom_info_t info={0};
            if(rom_info_load_quick(it->primary_path,&info)==ROM_OK) {
                badge_capture(it,(uint64_t)info.check_code);
                rom_info_free_meta(&info);
            } else it->save_mark=BADGE_MISS;
        }
        return;
    }
    if(!waiting) {
        badges.row=scroll_row;
        badges.flow=flow_passes;
    }
    if(badges.dir)badge_scan();
}
