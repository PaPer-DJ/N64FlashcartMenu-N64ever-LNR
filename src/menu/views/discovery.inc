/* Included by games_grid.c. Temporary views only remap indices. Keep the
 * collection and the slot-indexed cover/metadata caches in their original order. */
#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
enum { PICK_NONE, PICK_FIND, PICK_REPORT, PICK_AUDIT, PICK_STATS };
static const char *report;
static int saved_sel,saved_scroll;
static struct {
    char text[25];
    int key,row,checked,matches;
    bool results,all;
    int total,groups;
    struct {
        const bookkeeping_item_t *items;
        int tab,start;
    } group[LIBRARIES_MAX+2];
    uint8_t hit[(FAVORITES_COUNT+HISTORY_COUNT+LIBRARIES_MAX*LIBRARY_ITEMS_MAX+7)/8];
} search;
static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -.~";
static void picker_note(const char *msg) {
    picker=PICK_REPORT; report=msg;
}
static void pick_slot(int slot) {
    sel_fav=slot;
    page_slot=-1; jump_letter=0;
    art_idle=false;
    ensure_visible();
}
static void roll_game(void) {
    static uint32_t seed;
    static int recent[4]={-1,-1,-1,-1};
    seed^=(uint32_t)get_ticks_ms()+0x9e3779b9u;
    int slot=0;
    for(int k=0;k<32;k++) {
        seed=seed*1664525u+1013904223u;
        slot=(int)(((uint64_t)seed*fav_count)>>32);
        if(slot==sel_fav && fav_count>1) continue;
        bool repeat=false;
        for(int i=0;i<4 && i<fav_count-1;i++) if(slot==recent[i]) repeat=true;
        if(!repeat || k>=20) break;
    }
    if(fav_count>1 && slot==sel_fav) slot=(slot+1)%fav_count;
    memmove(recent+1,recent,sizeof(int)*3); recent[0]=slot;
    surprise=true; pick_slot(slot);
    sound_play_effect(SFX_GRID_MOVE);
}
static bool contains_title(const char *s,const char *q) {
    if(!s) return false;
    for(;*s;s++) {
        int i=0;
        while(q[i] && s[i] && gm_lc(s[i])==gm_lc(q[i])) ++i;
        if(!q[i]) return true;
    }
    return false;
}
/* Search only immutable, resident lists. Group 0 follows the visible order.
   Other tabs use native indices, translated only when the user confirms. */
static void find_reset(menu_t *m) {
    search.results=false;
    search.row=search.checked=search.matches=0;
    memset(search.hit,0,sizeof(search.hit));
    search.groups=1;
    search.group[0].tab=grid_tab;
    search.group[0].items=grid_items;
    search.total=fav_count;
    if(!search.all) return;
    if(grid_tab!=0) {
        search.group[1].tab=0;
        search.group[1].items=m->bookkeeping.favorite_items;
        search.group[1].start=search.total;
        search.total+=FAVORITES_COUNT;
        ++search.groups;
    }
    for(int i=0;i<library_count() && i<LIBRARIES_MAX;i++) {
        library_t *lib=library_get(i);
        if(i+1==grid_tab || !lib || !lib->scanned || !lib->items ||
           lib->count<=0 || lib->count>LIBRARY_ITEMS_MAX) continue;
        int j=search.groups++;
        search.group[j].tab=i+1;
        search.group[j].items=lib->items;
        search.group[j].start=search.total;
        search.total+=lib->count;
    }
}
static int find_group(int slot) {
    int k=search.groups-1;
    while(k>0 && slot<search.group[k].start) --k;
    return k;
}
static const char *find_title(int gi,char *out,int size) {
    int k=find_group(gi);
    int fi=k?gi-search.group[k].start:fav_indices[gi];
    const bookkeeping_item_t *item=&search.group[k].items[fi];
    if(item->bookkeeping_type==BOOKKEEPING_TYPE_EMPTY || !item->primary_path) return NULL;
    const char *name=path_last_get(item->primary_path);
    if(!name) return NULL;
    if(!k) grid_display_title(fi,out,size);
    else {
        game_meta_t meta;
        const char *title=item->game_code[0] && game_metadata_db_lookup(item->game_code,&meta) &&
            meta.title && *meta.title ? meta.title : name;
        hub_literal(out,size,title);
    }
    return name;
}
static int match_slot(int n) {
    if(n<0 || n>=search.matches) return -1;
    for(int i=0;i<search.checked;i+=8) {
        unsigned bits=search.hit[i>>3];
        for(int j=0;bits;j++,bits>>=1) if((bits&1) && n--==0) return i+j;
    }
    return -1;
}
static void find_step(menu_t *m) {
    if(m->actions.back) { picker=0; sound_play_effect(SFX_EXIT); return; }
    if(!search.groups) find_reset(m);
    if(m->actions.tab_next) {
        search.all=!search.all;
        find_reset(m);
        sound_play_effect(SFX_SETTING);
    }
    int dx=m->actions.go_right-m->actions.go_left,dy=m->actions.go_down-m->actions.go_up;
    if(m->actions.options) search.results=!search.results && search.matches;
    else if(search.results && search.matches && (dy || dx)) {
        int n=search.matches;
        search.row=(search.row+dy+4*dx+5*n)%n;
    } else if(!search.results && (dx || dy)) {
        search.key=((search.key/10+dy+4)%4)*10+(search.key%10+dx+10)%10;
    }
    if(m->actions.settings || (search.results && m->actions.enter)) {
        int slot=match_slot(search.row);
        if(slot>=0) {
            int k=find_group(slot);
            if(k) {
                int index=slot-search.group[k].start;
                grid_switch_to(m,search.group[k].tab);
                slot=0;
                while(slot<fav_count && fav_indices[slot]!=index) ++slot;
                if(slot==fav_count) { picker_note(UI("List changed","La lista ha cambiado")); return; }
            }
            picker=0; pick_slot(slot); sound_play_effect(SFX_ENTER);
        }
        else sound_play_effect(SFX_ERROR);
        return;
    }
    if((m->actions.enter || m->actions.tab_prev) && !search.results) {
        size_t n=strlen(search.text);
        char ch=alphabet[search.key];
        if(m->actions.tab_prev || ch=='~') { if(n) search.text[n-1]=0; }
        else if(n+1<sizeof(search.text)) { search.text[n]=ch; search.text[n+1]=0; }
        find_reset(m);
        sound_play_effect(SFX_SETTING);
    } else if(dx || dy) sound_play_effect(SFX_CURSOR);
    if(!search.text[0]) return;
    /* Check names in RAM in bounded batches. Never resolve a ROM header here. */
    uint32_t tick=get_ticks_ms();
    for(int n=0;n<64 && search.checked<search.total;n++) {
        int gi=search.checked++;
        char title[160];
        const char *name=find_title(gi,title,sizeof(title));
        if(name && (contains_title(title,search.text) || contains_title(name,search.text))) {
            search.hit[gi>>3]|=1u<<(gi&7);
            search.matches++;
        }
        if((n&7)==7 && (uint32_t)(get_ticks_ms()-tick)>=3) break;
    }
}
static void sort_view(menu_t *m) {
    rspq_wait();
    ui_components_boxart_forget_focus();
    for(int i=0;i<fav_count;i++) {
        gm_sort_ent_t *slot=&grid_work.sort[i];
        slot->idx=fav_indices[i]; slot->empty=false;
        grid_display_title(slot->idx,slot->key,sizeof(slot->key));
        if((i&31)==31) sound_checkpoint();
    }
    qsort(grid_work.sort,fav_count,sizeof(gm_sort_ent_t),gm_sort_cmp);
    for(int i=0;i<fav_count;i++) fav_indices[i]=grid_work.sort[i].idx;
    temp_order=true; az_letter_ready=true; grid_az.ready=false;
    flow_dirty=true; current_flow(); pick_slot(0);
    (void)m;
}
static void normal_order(menu_t *m) {
    temp_order=false; surprise=false;
    sel_fav=saved_sel; scroll_row=saved_scroll;
    refresh_grid(m);
}
static void undo_move(menu_t *m) {
    if(!last_move.valid || m->settings.always_sort_az || last_move.from>=fav_count ||
       last_move.to>=fav_count || grid_favorites_signature(m)!=last_move.signature) {
        picker_note(UI("No move available to undo","No hay un movimiento para deshacer")); return;
    }
    int old=sel_fav;
    sel_fav=last_move.to; move_to(m,last_move.from);
    if(!bookkeeping_save_favorites(&m->bookkeeping)) {
        move_to(m,last_move.to); sel_fav=old;
        picker_note(UI("Save failed. Order restored.","Fallo de escritura. Se recuperó el orden."));
    } else { last_move.valid=false; grid_note_signature(m); }
    refresh_grid(m);
}

/* Check one stored path at a time. Search SD by exact basename only on
 * request. Never silently relocate a missing ROM or delete a favorite. */
typedef struct audit_dir {
    struct audit_dir *parent;
    path_t *path;
    DIR dir;
} audit_dir_t;
static struct {
    int pos,absent,uncertain,fixed;
    bool missing,searching,end,partial;
    path_t *candidate;
    audit_dir_t *top;
} audit;
static void audit_pop(void) {
    audit_dir_t *node=audit.top;
    audit.top=node->parent;
    f_closedir(&node->dir);
    path_free(node->path); free(node);
}
static void audit_clear(void) {
    while(audit.top) audit_pop();
    path_free(audit.candidate);
    memset(&audit,0,sizeof(audit));
}
static void audit_push(path_t *path) {
    audit_dir_t *d=calloc(1,sizeof(*d));
    if(!path || !d || strlen(path_get(path))>=512 ||
       f_opendir(&d->dir,strip_fs_prefix(path_get(path)))!=FR_OK) {
        audit.partial=true; free(d); path_free(path); return;
    }
    d->path=path; d->parent=audit.top; audit.top=d;
}
static path_t **audit_path(void) {
    if(audit.pos>=fav_count*2) return NULL;
    bookkeeping_item_t *it=&grid_items[fav_indices[audit.pos/2]];
    return audit.pos&1?&it->secondary_path:&it->primary_path;
}
static void audit_search(const char *name) {
    for(int n=0;n<16 && audit.top;n++) {
        FILINFO f;
        if(f_readdir(&audit.top->dir,&f)!=FR_OK) { audit.partial=true; audit_pop(); continue; }
        if(!*f.fname) { audit_pop(); continue; }
        if(f.fname[0]=='.' || (f.fattrib&AM_SYS)) continue;
        if(f.fattrib&AM_DIR) audit_push(path_try_child(audit.top->path,f.fname));
        else if(!strcasecmp(name,f.fname)) {
            audit.candidate=path_try_child(audit.top->path,f.fname);
            if(audit.candidate) return;
            audit.partial=true;
        }
    }
    if(!audit.top) audit.end=true;
    sound_checkpoint();
}
static void audit_step(menu_t *m) {
    path_t **slot=audit_path();
    if(m->actions.back || (!slot && m->actions.enter)) {
        audit_clear(); picker=0; return;
    }
    if(!slot) return;
    if(!audit.missing) {
        for(int n=0;n<8 && (slot=audit_path());n++,audit.pos++) {
            if(!*slot) continue;
            file_presence_t exists=file_presence(path_get(*slot));
            if(exists==FILE_PRESENCE_UNKNOWN) audit.uncertain++;
            if(exists==FILE_PRESENCE_ABSENT) { audit.absent++; audit.missing=true; break; }
        }
        sound_checkpoint();
        return;
    }
    if(m->actions.options) {
        while(audit.top) audit_pop();
        path_free(audit.candidate); audit.candidate=NULL;
        audit.missing=audit.searching=audit.end=false; audit.pos++;
    } else if(audit.candidate) {
        if(m->actions.tab_next) { path_free(audit.candidate); audit.candidate=NULL; }
        else if(m->actions.enter) {
            path_t *old=*slot;
            int fi=fav_indices[audit.pos/2];
            if(file_presence(path_get(audit.candidate))!=FILE_PRESENCE_PRESENT ||
               (!(audit.pos&1) && favorite_slot(m,audit.candidate)>=0)) {
                sound_play_effect(SFX_ERROR); return;
            }
            bookkeeping_item_t prior=grid_items[fi];
            *slot=audit.candidate;
            if(!(audit.pos&1)) {
                grid_items[fi].game_code[0]=grid_items[fi].sort_name[0]=grid_items[fi].sort_initial=0;
            }
            if(!bookkeeping_save_favorites(&m->bookkeeping)) {
                grid_items[fi]=prior; sound_play_effect(SFX_ERROR); return;
            }
            path_free(old); audit.candidate=NULL; audit.fixed++;
            gm_invalidate_one_art(fi,false); grid_note_signature(m);
            while(audit.top) audit_pop();
            audit.missing=audit.searching=audit.end=false; audit.pos++;
            sound_play_effect(SFX_ENTER);
        }
    } else if(audit.searching && !audit.end) audit_search(path_last_get(*slot));
    else if(m->actions.enter && !audit.end) {
        audit.searching=true;
        audit_push(path_try_compact(m->storage_prefix));
    }
}
static void picker_begin(menu_t *m,int cmd) {
    hub_leave(&grid_hub,m); gm_close(); show_inspect=false;
    if(cmd==HC_STATS) { picker=PICK_STATS; return; }
    if((cmd==HC_TEMP || cmd==HC_UNDO || cmd==HC_AUDIT) && grid_tab) grid_switch_to(m,0);
    if((!fav_count && cmd!=HC_FIND) || lib_scan_working) { picker_note(UI("This list is empty","Esta lista está vacía")); return; }
    saved_sel=sel_fav; saved_scroll=scroll_row;
    switch(cmd) {
        case HC_FIND: picker=PICK_FIND; memset(&search,0,sizeof(search)); find_reset(m); break;
        case HC_DICE: roll_game(); break;
        case HC_TEMP: sort_view(m); break;
        case HC_UNDO: undo_move(m); break;
        case HC_AUDIT: picker=PICK_AUDIT; audit_clear(); break;
    }
}
static void picker_process(menu_t *m) {
    if(picker==PICK_FIND) find_step(m);
    else if(picker==PICK_AUDIT) audit_step(m);
    else if(picker==PICK_STATS && m->actions.settings) {
        sample_heap=true;
        frame_total=frame_last=frame_slow=frame_samples=min_free=0;
        flow_passes=art_passes=slept=0; sound_play_effect(SFX_SETTING);
    } else if(m->actions.back || m->actions.enter || m->actions.options) picker=0;
}
static void pick_text(int y,int style,const char *s) {
    shelf_label(65+ui_offset_x,y+ui_offset_y,510,ALIGN_CENTER,style,s);
}
static void find_draw(void) {
    char line[160];
    int x0=62+ui_offset_x,y0=120+ui_offset_y;
    snprintf(line,sizeof(line),"%s_    /    %d%s",search.text,search.matches,
        search.text[0] && search.checked<search.total?" ...":"");
    pick_text(90,STL_YELLOW,line);
    for(int i=0;i<40;i++) {
        int x=x0+(i%10)*52,y=y0+i/10*33;
        bool focus=!search.results && i==search.key;
        ui_components_box_draw(x,y,x+48,y+29,focus?shelf->active:shelf->tab);
        char ch[2]={alphabet[i],0};
        shelf_label(x,y+14,48,ALIGN_CENTER,focus?STL_YELLOW:STL_DEFAULT,
            *ch==' '?UI("SP","Esp"):*ch=='~'?"<-":ch);
    }
    int top=search.row/4*4;
    for(int n=top;n<top+4;n++) {
        int gi=match_slot(n);
        if(gi<0) break;
        int k=find_group(gi);
        int tab=search.group[k].tab;
        int offset=0;
        if(search.all) {
            const char *src=tab==0?UI("Favorites","Favoritos"):tab==HISTORY_TAB_ID?
                UI("History","Historial"):library_title(library_get(tab-1));
            hub_literal(line,28,src);
            offset=strlen(line);
            memcpy(line+offset," / ",3); offset+=3;
        }
        if(!find_title(gi,line+offset,sizeof(line)-offset)) continue;
        int y=267+(n-top)*28;
        if(n==search.row) ui_components_box_draw(x0,y+ui_offset_y-13,x0+516,y+ui_offset_y+13,shelf->active);
        pick_text(y,n==search.row?STL_YELLOW:STL_DEFAULT,line);
    }
    if(!search.matches) pick_text(300,STL_GRAY,!search.text[0]?UI("Type a title or a filename","Escribe un título o archivo"):
        search.checked<search.total?UI("Searching...","Buscando..."):UI("No matches","Sin coincidencias"));
    pick_text(380,STL_BLUE,search.all?
        UI("L Delete    R This tab    START Go","L Borrar    R Solo esta pestaña    START Ir"):
        UI("L Delete    R Open galleries    START Go","L Borrar    R Galerías abiertas    START Ir"));
    ui_components_actions_bar_buttons_draw(search.results?UI("A: Go","A: Ir"):UI("A: Type","A: Escribir"),
        UI("B: Cancel","B: Cancelar"),NULL,NULL,search.results?UI("Z: Keys","Z: Teclado"):UI("Z: Results","Z: Resultados"));
}
static void picker_draw(void) {
    char line[160];
    ui_components_box_draw(0,0,640,480,RGBA32(0,0,0,255));
    ui_components_box_draw(45+ui_offset_x,37+ui_offset_y,595+ui_offset_x,404+ui_offset_y,shelf->panel);
    ui_components_box_draw(45+ui_offset_x,37+ui_offset_y,595+ui_offset_x,73+ui_offset_y,shelf->active);
    pick_text(55,STL_YELLOW,picker==PICK_FIND?
        (search.all?UI("Find game   /   Open galleries","Buscar juego   /   Galerías abiertas"):
                    UI("Find game   /   This tab","Buscar juego   /   Esta pestaña")):
        picker==PICK_STATS?UI("Gallery diagnostics","Diagnóstico de galería"):
        picker==PICK_REPORT?UI("Collection","Colección"):UI("Favorites","Favoritos"));
    if(picker==PICK_FIND) { find_draw(); return; }
    if(picker==PICK_AUDIT) {
        path_t **slot=audit_path();
        snprintf(line,sizeof(line),"%d / %d",slot?audit.pos/2+1:fav_count,fav_count);
        pick_text(110,STL_BLUE,line);
        snprintf(line,sizeof(line),UI("Missing %d   /   Fixed %d   /   Unknown %d","Ausentes %d   /   Reparadas %d   /   Dudosas %d"),audit.absent,audit.fixed,audit.uncertain);
        pick_text(146,STL_DEFAULT,line);
        if(audit.missing && slot && *slot) {
            hub_literal(line,sizeof(line),path_get(*slot)); pick_text(204,STL_ORANGE,line);
            if(audit.candidate) {
                hub_literal(line,sizeof(line),path_get(audit.candidate)); pick_text(254,STL_GREEN,line);
                pick_text(310,STL_YELLOW,UI("A  Use this path     R  Next match","A  Usar esta ruta     R  Otra coincidencia"));
            } else pick_text(260,STL_YELLOW,audit.end?UI("No more matches","Sin más coincidencias"):
                audit.searching?UI("Searching SD...","Buscando en la SD..."):UI("A  Find file by name","A  Buscar archivo por nombre"));
            pick_text(362,STL_BLUE,UI("Z  Skip","Z  Saltar"));
        } else pick_text(246,STL_YELLOW,slot?UI("Checking...","Comprobando..."):UI("Finished","Comprobación finalizada"));
        if(audit.partial) pick_text(331,STL_ORANGE,UI("Incomplete scan","Exploración parcial"));
    } else if(picker==PICK_STATS) {
        heap_stats_t hs; sys_get_heap_stats(&hs);
        snprintf(line,sizeof(line),UI("Frames   %u      Average   %u ms","Fotogramas   %u      Media   %u ms"),
            (unsigned)frame_samples,(unsigned)(frame_samples?frame_total/frame_samples:0)); pick_text(116,STL_BLUE,line);
        snprintf(line,sizeof(line),UI("Slowest   %u ms      Mixer gap   %u ms","Máximo   %u ms      Entre mezclas   %u ms"),
            (unsigned)frame_slow,(unsigned)sound_max_gap()); pick_text(157,STL_DEFAULT,line);
        if(min_free) snprintf(line,sizeof(line),UI("Free heap   %u KiB      Low   %u KiB","Memoria libre   %u KiB      Mínimo   %u KiB"),
            (unsigned)((hs.total-hs.used)/1024),(unsigned)(min_free/1024));
        else snprintf(line,sizeof(line),UI("Free heap   %u KiB","Memoria libre   %u KiB"),(unsigned)((hs.total-hs.used)/1024));
        pick_text(198,STL_DEFAULT,line);
        snprintf(line,sizeof(line),UI("Layouts   %u      Art scans   %u","Distribuciones   %u      Barridos   %u"),
            (unsigned)flow_passes,(unsigned)art_passes); pick_text(239,STL_DEFAULT,line);
        snprintf(line,sizeof(line),UI("Idle scans avoided   %u","Barridos evitados en reposo   %u"),(unsigned)slept); pick_text(280,STL_GREEN,line);
        pick_text(353,STL_BLUE,UI("START  Reset and sample memory","START  Reiniciar y medir memoria"));
    } else pick_text(215,STL_DEFAULT,report);
    ui_components_actions_bar_buttons_draw(NULL,UI("B: Back","B: Volver"),NULL,NULL,NULL);
}
#if defined(__mips__)
#pragma GCC pop_options
#endif
