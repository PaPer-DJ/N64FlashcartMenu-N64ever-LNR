/* Manual refresh exclusively owns gallery input until the final summary.
   This adds no file probes to ordinary gallery navigation. */
enum { RF_IDLE, RF_LIBRARIES, RF_CHECK, RF_ASK, RF_VERIFY, RF_DONE };
static struct {
    unsigned char phase,first,scanned,partial,failed;
    unsigned short games,pos,listed[2],missing[2],removed;
    bool uncertain;
    unsigned char skip[(FAVORITES_COUNT+HISTORY_COUNT+7)/8];
} rf;
_Static_assert(FAVORITES_COUNT%8==0,"history mask starts on a byte boundary");

static void refresh_begin(menu_t *menu) {
    gm_close();
    show_inspect=false;
    inspect_cancel(&inspect_intro);
    gm_free_inspect_boxart();
    grid_flush_caches();
    view_grid_files_changed(menu);
    grid_items=NULL;
    grid_items_cap=fav_count=total_rows=0;
    inspect_fav_i_cached=inspect_logo_fav=-1;
    favorites_position_valid=last_move.valid=gm_fav_dirty=false;
    splash_active=false;
    splash_shown=true;
    lib_scan_working=true;
    lib_scan_tab=-1;
    memset(&rf,0,sizeof(rf));
    rf.uncertain=!bookkeeping_lists_available();
    if(menu->browser.valid && !menu->browser.archive && !menu->browser.folder_missing)
        menu->browser.reload=true;
    /* Release stale snapshots before rebuilding. Give the active library
       first claim on the available RAM, especially on a Jumper Pak. */
    rf.first=grid_tab>0 && grid_tab<=library_count()?grid_tab-1:0;
    for(int i=0;i<library_count();++i) {
        library_free_items(library_get(i));
        sound_checkpoint();
    }
    rf.phase=library_count()?RF_LIBRARIES:RF_CHECK;
}

static void refresh_finish(menu_t *menu) {
    if(rf.phase==RF_LIBRARIES) {
        library_free_items(library_get((rf.first+rf.scanned)%library_count()));
        /* Unvisited tabs will scan normally the next time they are opened. */
        library_t *active=grid_tab>0?library_get(grid_tab-1):NULL;
        if(active && !active->scanned) grid_tab=0;
    }
    rf.phase=RF_IDLE;
    lib_scan_working=false;
    scroll_row=0;
    refresh_grid(menu);
    grid_note_signature(menu);
    badge_begin(menu);
    sound_play_effect(SFX_GRID_BACK);
}

static void refresh_step(menu_t *menu) {
    ss_timer_reset(&ss_timer);
    if(menu->actions.back || (rf.phase==RF_DONE && menu->actions.enter)) {
        refresh_finish(menu);
        return;
    }
    if(rf.phase==RF_DONE) return;
    if(rf.phase==RF_ASK) {
        if(menu->actions.enter) {
            rf.phase=RF_VERIFY;
            rf.pos=0;
        }
        return;
    }
    sound_checkpoint();
    if(rf.phase==RF_LIBRARIES) {
        library_t *lib=library_get((rf.first+rf.scanned)%library_count());
        if(!library_scan_step(lib)) return;
        rf.games+=lib->count;
        if(lib->partial) ++rf.partial;
        if(lib->partial==LIB_SCAN_IO) rf.uncertain=true;
        if(++rf.scanned==library_count()) rf.phase=RF_CHECK;
        return;
    }

    /* Consult primary paths directly. A partial library, an unpinned folder
       or a missing optional base cartridge cannot establish absence. */
    const bool verify=rf.phase==RF_VERIFY;
    unsigned start=get_ticks_ms(),probes=0;
    while(rf.pos<FAVORITES_COUNT+HISTORY_COUNT) {
        unsigned i=rf.pos++;
        int history=i>=FAVORITES_COUNT;
        unsigned char *flags=&rf.skip[i>>3],bit=1u<<(i&7);
        if(verify && !(*flags&bit)) continue;
        bookkeeping_item_t *it=history?&menu->bookkeeping.history_items[i-FAVORITES_COUNT]:
                                        &menu->bookkeeping.favorite_items[i];
        if(!verify) {
            if(it->bookkeeping_type==BOOKKEEPING_TYPE_EMPTY) continue;
            ++rf.listed[history];
        }
        file_presence_t state=path_has_value(it->primary_path)?
            file_presence(path_get(it->primary_path)):FILE_PRESENCE_UNKNOWN;
        if(state==FILE_PRESENCE_UNKNOWN) rf.uncertain=true;
        if(!verify && state==FILE_PRESENCE_ABSENT) {
            *flags|=bit;
            ++rf.missing[history];
        } else if(verify && state!=FILE_PRESENCE_ABSENT) {
            *flags&=~bit;
            --rf.missing[history];
        }
        if(++probes>=8 || (unsigned)get_ticks_ms()-start>=4u) return;
    }
    rf.phase=RF_DONE;
    if(rf.uncertain || !(rf.missing[0]+rf.missing[1])) return;
    if(!verify) { rf.phase=RF_ASK; return; }
    /* Only the references approved on the previous screen can be removed.
       Staged writes keep each list unchanged on failure. */
    for(int h=0;h<2;++h) if(rf.missing[h]) {
        sound_checkpoint();
        if(bookkeeping_prune(&menu->bookkeeping,h,rf.skip+(h?FAVORITES_COUNT/8:0))) {
            rf.removed+=rf.missing[h];
            rf.listed[h]-=rf.missing[h];
            if(!h) fav_meta_dirty=false;
        } else rf.failed|=1u<<h;
    }
}

static void refresh_draw(void) {
    if(rf.phase==RF_LIBRARIES) {
        ui_components_messagebox_draw(UI("Refreshing games\nLibrary %u of %d",
                                         "Refrescando juegos\nBiblioteca %u de %d"),
                                      (unsigned)rf.scanned+1,library_count());
    } else if(rf.phase==RF_CHECK || rf.phase==RF_VERIFY) {
        ui_components_messagebox_draw(UI("Checking favorites and history...",
                                         "Revisando favoritos e historial..."));
    } else if(rf.phase==RF_ASK) {
        ui_components_messagebox_draw(UI("Game files not found\nFavorites: %d    History: %d\n\nRemove these shortcuts?\nIf you moved games, choose Keep.\nSaved games will be kept.",
                                         "Juegos no encontrados\nFavoritos: %d    Historial: %d\n\n¿Quitar estos accesos?\nSi moviste juegos, elige Conservar.\nSe mantienen las partidas."),
                                      rf.missing[0],rf.missing[1]);
        ui_components_actions_bar_buttons_draw(UI("A: Remove shortcuts","A: Quitar accesos"),
                                                UI("B: Keep","B: Conservar"),NULL,NULL,NULL);
        return;
    } else {
        const char *status=rf.failed==1?UI("Favorites could not be saved.","No se guardaron los favoritos."):
            rf.failed==2?UI("History could not be saved.","No se guardó el historial."):
            rf.failed?UI("Lists could not be saved.","No se guardaron las listas."):
            rf.uncertain?UI("Read error. Lists kept.","Fallo de lectura. Listas intactas."):
            rf.partial?UI("Some libraries are incomplete.","Hay bibliotecas incompletas."):
            UI("Refresh complete","Actualización completada");
        ui_components_messagebox_draw(UI("%s\n\nLibraries: %d    Incomplete: %d\nGames in libraries: %d\nFavorites: %d    History: %d\nShortcuts removed: %d",
                                         "%s\n\nBibliotecas: %d    Incompletas: %d\nJuegos en bibliotecas: %d\nFavoritos: %d    Historial: %d\nAccesos retirados: %d"),
                                      status,rf.scanned,rf.partial,rf.games,rf.listed[0],rf.listed[1],rf.removed);
        ui_components_actions_bar_buttons_draw(UI("A: OK","A: Aceptar"),UI("B: Back","B: Volver"),NULL,NULL,NULL);
        return;
    }
    ui_components_actions_bar_buttons_draw(NULL,UI("B: Cancel","B: Cancelar"),NULL,NULL,NULL);
}
