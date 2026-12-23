/* One browser, no new gallery arrays. Files keeps its path and cursor only.
   Re-entering a folder tab starts at its root. Returning from a ROM card is
   not a tab selection and therefore leaves the current directory intact. */
static int requested_folder=-1;
static bool folder_at_anchor(menu_t *m) {
    int slot=m->browser.folder_slot;
    return slot && (m->browser.folder_missing ||
        !strcasecmp(m->settings.folders.path[slot-1],m->browser.directory->root));
}
static void leave_folder(menu_t *m) {
    if(!m->browser.folder_slot) return;
    browser_list_free(m);
    path_free(m->browser.directory);
    m->browser.directory=m->browser.files_path;
    m->browser.files_path=NULL;
    m->browser.folder_slot=0;
    m->browser.folder_missing=false;
    m->browser.valid=false;
    m->browser.reload=false;
}
static void change_file_tab(menu_t *m,int slot) {
    folder_tabs_t *t=&m->settings.folders;
    if(slot && folder_tab_index(t,0,slot)<0) slot=0;
    if(!slot && !m->browser.folder_slot) return;
    popup_scroll=popup_hscroll=0;
    popup_hscroll_sel=-1;
    root_b_primed=false;
    if(slot) {
        path_t *next=path_init(m->storage_prefix,t->path[slot-1]);
        if(!m->browser.folder_slot) {
            m->browser.files_path=m->browser.directory;
            m->browser.files_cursor=m->browser.selected;
            m->browser.files_archive=m->browser.archive;
        }
        browser_list_free(m);
        if(m->browser.folder_slot) path_free(m->browser.directory);
        m->browser.directory=next;
        m->browser.folder_slot=slot;
        m->browser.reload=false;
        sound_checkpoint();
        /* A renamed or removed folder must remain removable by Z. */
        m->browser.folder_missing=!directory_exists(path_get(next)) || load_directory(m);
        m->browser.valid=true;
        return;
    }
    leave_folder(m);
    bool error=m->browser.files_archive ? load_archive(m) : load_directory(m);
    if(error) {
        path_free(m->browser.directory);
        m->browser.directory=path_init(m->storage_prefix,"");
        m->browser.files_cursor=0;
        if(load_directory(m)) {
            menu_show_error(m,UI("Cannot open Files","No se pudo abrir Archivos"));
            return;
        }
    }
    m->browser.valid=true;
    int pos=m->browser.files_cursor;
    if(pos>=0 && pos<m->browser.entries) {
        m->browser.selected=pos;
        m->browser.entry=m->browser.list+pos;
    }
}
static void ensure_folder_visible(menu_t *m) {
    if(m->browser.folder_slot &&
       folder_tab_index(&m->settings.folders,0,m->browser.folder_slot)<0)
        change_file_tab(m,0);
}
static void browse_adjacent_tab(menu_t *m,int dir) {
    int libs=library_count();
    folder_tabs_t *t=&m->settings.folders;
    int current=folder_tab_index(t,libs,m->browser.folder_slot);
    int dest=tab_destination(current,dir,libs,t);
    if(dest>=folder_first(libs)) {
        change_file_tab(m,folder_tab_slot(t,libs,dest));
        sound_play_effect(SFX_CURSOR);
    } else {
        view_grid_from_browser(dest?HC_ADD_TAB:HC_FAVORITES);
        m->next_mode=MENU_MODE_GAMES_GRID;
        sound_play_effect(SFX_EXIT);
    }
}

/* Two different Z actions. One operates on the highlighted folder. The
   other removes the active pin even when a file or subfolder has focus. */
static void edit_folder_tab(menu_t *m,bool current) {
    folder_tabs_t *t=&m->settings.folders;
    folder_tabs_t before=*t;
    char *added=NULL,*removed=NULL;
    path_t *target=current?NULL:pin_target_folder(m);
    int slot=current?m->browser.folder_slot:target?folder_find(t,target->root):0;
    if(slot) {
        removed=t->path[slot-1];
        memmove(t->path+slot-1,t->path+slot,(t->count-slot)*sizeof(*t->path));
        memmove(t->alias+slot-1,t->alias+slot,(t->count-slot)*sizeof(*t->alias));
        t->path[--t->count]=NULL;
        t->alias[t->count][0]=0;
    } else {
        if(!target || !folder_path_valid(target->root) || t->count>=FOLDER_TABS_MAX ||
           !(added=strdup(target->root))) {
            const char *why=t->count>=FOLDER_TABS_MAX ?
                UI("Maximum of 8 pinned folders","Máximo de 8 carpetas fijadas"):
                UI("Choose a folder with a shorter path","Elige una carpeta con una ruta más corta");
            hub_literal(sd_hub.error,sizeof(sd_hub.error),why);
            path_free(target);
            sound_play_effect(SFX_ERROR);
            return;
        }
        t->path[t->count++]=added;
    }
    path_free(target);
    folder_tabs_refresh(t,m->settings.show_protected_entries);
    settings_save(&m->settings);
    if(settings_write_failed()) {
        *t=before;
        free(added);
        hub_literal(sd_hub.error,sizeof(sd_hub.error),UI("Cannot save folder tabs","No se pudieron guardar las pestañas"));
        sound_play_effect(SFX_ERROR);
        return;
    }
    if(slot==m->browser.folder_slot && slot) {
        change_file_tab(m,0);
        sd_open=false;
        hub_leave(&sd_hub,m);
        b_skip_release=true;
    } else if(slot && m->browser.folder_slot>slot) --m->browser.folder_slot;
    free(removed);
    sound_play_effect(slot?SFX_EXIT:SFX_SETTING);
}
static void toggle_folder_tab(menu_t *m,void *arg) { (void)arg; edit_folder_tab(m,false); }
static void unpin_active_tab(menu_t *m,void *arg) { (void)arg; edit_folder_tab(m,true); }
