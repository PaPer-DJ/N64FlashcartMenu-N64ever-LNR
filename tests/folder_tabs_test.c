#include <assert.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "settings.h"
#include "path.h"
#include "fs_filter.h"

#define SAVE_DIRECTORY_NAME "saves"
typedef enum {
#include "entry.inc"
typedef int mz_zip_archive;
typedef struct { char m_filename[64]; int m_uncomp_size; } mz_zip_archive_file_stat;
typedef struct {
    const char *storage_prefix;
    settings_t settings;
    int next_mode;
    struct {
#include "browserstate.inc"
} menu_t;
bool ui_spanish=true;
typedef struct { char d_name[256]; int d_type,d_size; } dir_t;
static DIR *folder;
static int visits,closes;
static int dir_findnext(char *name,dir_t *entry) {
    (void)name;
    struct dirent *e=readdir(folder);
    if(!e) { closedir(folder); folder=NULL;closes++; return -1; }
    strcpy(entry->d_name,e->d_name);entry->d_type=e->d_type;entry->d_size=16;
    return 0;
}
static int dir_findfirst(char *name,dir_t *entry) {
    assert(!folder);
    folder=opendir(name);
    if(!folder) return -2;
    visits++;
    return dir_findnext(name,entry);
}
#define sound_checkpoint() ((void)0)
static void preview_reset(void) {}
static const char *const zin[]={".BAK/a.nes","Folder/.test","Main.nes","game.v2.nes","Folder/.BAK/b"};
#define mz_zip_reader_end(z) (*(z)=0)
#define mz_zip_zero_struct(z) (*(z)=0)
#define mz_zip_reader_init_file(z,p,f) (*(z)=1)
#define mz_zip_reader_get_num_files(z) (sizeof(zin)/sizeof(*zin))
static bool mz_zip_reader_file_stat(int *z,int i,mz_zip_archive_file_stat *s) {
    assert(*z); strcpy(s->m_filename,zin[i]);s->m_uncomp_size=42;return true;
}
#include "directories.inc"
static int popup_scroll,popup_hscroll,popup_hscroll_sel;
static bool root_b_primed,sd_open,b_skip_release,fail;
static int libs,grid_dest;
static struct {char error[80];} sd_hub;
enum { HC_ADD_TAB=1,HC_FAVORITES,MENU_MODE_GAMES_GRID };
#define view_grid_from_browser(cmd) (grid_dest=(cmd))
#define library_count() libs
#define sound_play_effect(s) ((void)0)
#define menu_show_error(m,s) assert(!s)
#define hub_literal(dst,n,src) snprintf(dst,n,"%s",src)
#define hub_leave(h,m) ((void)0)
void settings_save(settings_t *s) { (void)s; }
bool settings_write_failed(void) {return fail;}
#include "views/folder_navigation.inc"
static void touch(const char *p) { FILE *f=fopen(p,"wb"); assert(f && !fclose(f)); }
static int find(menu_t *m,const char *s) {
    for(int i=0;i<m->browser.entries;i++) if(!strcmp(m->browser.list[i].name,s)) return i;
    return -1;
}
static void select_entry(menu_t *m,const char *s) {
    m->browser.selected=find(m,s); assert(m->browser.selected>=0);
    m->browser.entry=m->browser.list+m->browser.selected;
}
int main(void) {
    assert(requested_folder==-1);
    assert(!folder_path_valid("/../bad") && !folder_path_valid("/x/./y") &&
        !folder_path_valid("/x/..") && !folder_path_valid("/") &&
        !folder_path_valid("sd:/x") && folder_path_valid("/.BAK") &&
        folder_path_valid("/SNES..2") && !folder_path_valid("/short/"));
    const char *dirs[]={"sd:","sd:/ROMS","sd:/ROMS/nes","sd:/ROMS/nes/.BAK",
        "sd:/ROMS/nes/media","sd:/.BAK","sd:/SEGA","sd:/menu","sd:/Tools"};
    for(unsigned i=0;i<sizeof(dirs)/sizeof(*dirs);i++) assert(!mkdir(dirs[i],0700));
    touch("sd:/.test"); touch("sd:/ROMS/nes/.game.nes"); touch("sd:/ROMS/nes/Demo.v2.nes");
    touch("sd:/ROMS/nes/Thumbs.db"); touch("sd:/Pack.zip");
    menu_t m={.storage_prefix="sd:/"};m.browser.directory=path_init(m.storage_prefix,"");
    folder_tabs_t *t=&m.settings.folders;
    assert(!load_directory(&m));
    assert(!folder && find(&m,".BAK")<0 && find(&m,".test")<0 && find(&m,"menu")<0);
    assert(!push_directory(&m,"ROMS",false) && !push_directory(&m,"nes",false));
    assert(media_dir && find(&m,".BAK")<0 && find(&m,".game.nes")<0 && find(&m,"Thumbs.db")<0);
    assert(find(&m,"Demo.v2.nes")>=0);
    m.settings.show_protected_entries=true;
    assert(!reload_directory(&m) && find(&m,".BAK")>=0 && find(&m,".game.nes")>=0);
    assert(!pop_directory(&m) && !pop_directory(&m) && find(&m,".test")>=0);
    assert(find(&m,".")<0 && find(&m,"..")<0);
    select_entry(&m,"ROMS"); int reads=visits;
    fail=true; toggle_folder_tab(&m,NULL); assert(!t->count && sd_hub.error[0]);
    fail=false; toggle_folder_tab(&m,NULL);
    select_entry(&m,".BAK"); toggle_folder_tab(&m,NULL);
    select_entry(&m,"SEGA"); toggle_folder_tab(&m,NULL);
    assert(visits==reads && t->count==3 && t->visible==3 && !strcmp(t->path[0],"/ROMS"));
    libs=0; browse_adjacent_tab(&m,-1);assert(m.browser.folder_slot==3);
    browse_adjacent_tab(&m,-1);assert(m.browser.folder_slot==2 && !m.browser.entries);
    m.settings.show_protected_entries=false;folder_tabs_refresh(t,false);ensure_folder_visible(&m);
    assert(!m.browser.folder_slot && t->visible==2 && !strcmp(m.browser.directory->root,"/"));
    select_entry(&m,"ROMS");
    int pos=m.browser.selected;
    for(libs=0;libs<=8;libs++) {
        for(int repeat=0;repeat<18;repeat++) {
            browse_adjacent_tab(&m,-1); assert(m.browser.folder_slot==3 && folder_at_anchor(&m));
            browse_adjacent_tab(&m,-1); assert(m.browser.folder_slot==1 && folder_at_anchor(&m));
            assert(!strcmp(path_get(m.browser.directory),"sd:/ROMS") && find(&m,"nes")>=0);
            assert(!push_directory(&m,"nes",false) && !folder_at_anchor(&m));
            assert(!pop_directory(&m) && folder_at_anchor(&m));
            grid_dest=0; browse_adjacent_tab(&m,-1); assert(grid_dest==HC_ADD_TAB);
            change_file_tab(&m,1); browse_adjacent_tab(&m,1);assert(m.browser.folder_slot==3);
            browse_adjacent_tab(&m,1);assert(!m.browser.folder_slot && m.browser.selected==pos);
            assert(m.browser.entry && !strcmp(m.browser.entry->name,"ROMS"));
            grid_dest=0; browse_adjacent_tab(&m,1); assert(grid_dest==HC_FAVORITES);
        }
    }
    assert(!rmdir("sd:/SEGA")); change_file_tab(&m,3);
    assert(m.browser.folder_missing && folder_at_anchor(&m) && !m.browser.entries);
    fail=true; unpin_active_tab(&m,NULL);assert(t->count==3 && m.browser.folder_slot==3);
    fail=false; unpin_active_tab(&m,NULL);assert(t->count==2 && !m.browser.folder_slot);
    select_entry(&m,"ROMS"); toggle_folder_tab(&m,NULL);
    assert(t->count==1 && !t->visible && directory_exists("sd:/ROMS"));
    assert(!push_directory(&m,"Pack.zip",true));
    assert(m.browser.entries==2 && m.browser.list[find(&m,"Main.nes")].index==2);
    m.settings.show_protected_entries=true;folder_tabs_refresh(t,true);
    assert(!reload_directory(&m) && m.browser.entries==5);
    change_file_tab(&m,1); assert(m.browser.folder_slot==1 && !m.browser.archive);
    change_file_tab(&m,0); assert(m.browser.archive && m.browser.entries==5);
    browser_list_free(&m);path_free(m.browser.directory);folder_tabs_clear(t);
    assert(visits==closes);
    printf("Files tabs: %d closed directory reads, dot filters in root/subdirectory/ZIP, pin without scanning, L/R at 0..8 libraries, saved cursor, hidden and missing pins and SD rollback passed.\n",visits);
}
