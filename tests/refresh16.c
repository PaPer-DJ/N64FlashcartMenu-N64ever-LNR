/* Host model. No real ROMs needed. The simulated directory iterator and
   the actual stat() checks see the same files in an isolated temporary SD. */
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdarg.h>
#include "../src/menu/library.c"
#include "ext.inc"
static int fault,renames,reads,opened,closed,checkpoints;
static unsigned ticks=UINT32_MAX-12;
static bool fail_read,too_many,english;
int get_memory_size(void){return 4<<20;}
int f_rename(const char *a,const char *b){
    ++renames;
    if(fault && !--fault)return -1;
    return access(b,F_OK)==0?-1:rename(a,b);
}
int f_unlink(const char *s){return unlink(s);}
unsigned get_ticks_ms(void){return ticks;}
void sound_checkpoint(void){++checkpoints;}
int f_opendir(DIR *d,const char *s){
    assert(!strcmp(s,"/A") || !strcmp(s,"/B"));
    *d=(DIR){.depth=s[1]=='B'};
    ++opened;return FR_OK;
}
int f_closedir(DIR *d){(void)d;++closed;return FR_OK;}
int f_readdir(DIR *d,FILINFO *f){
    ++reads;++ticks;
    *f=(FILINFO){0};
    if(fail_read && d->depth)return 1;
    if(too_many && d->depth && d->n<1050) {
        snprintf(f->fname,sizeof(f->fname),"game%u.z64",(unsigned)d->n++);
        return FR_OK;
    }
    while(d->n<8){
        char t[40];int n=d->n++;
        snprintf(t,sizeof(t),"sd:/%c/%d.%s",d->depth?'B':'A',n,d->depth?"ndd":"z64");
        if(!access(t,F_OK)){strcpy(f->fname,t+6);break;}
    }
    return FR_OK;
}
#include "../src/menu/bookkeeping.c"
typedef struct {
    bookkeeping_t bookkeeping;
    struct {bool back,enter;} actions;
    struct {bool valid,archive,folder_missing,reload;} browser;
    int error_return_mode;
} menu_t;
static menu_t m;
static int grid_tab=2,grid_items_cap,fav_count,total_rows,inspect_fav_i_cached,inspect_logo_fav,
           lib_scan_tab,scroll_row,refreshes;
static bool show_inspect,lib_scan_working,favorites_position_valid,gm_fav_dirty,
            splash_active,splash_shown,fav_meta_dirty;
static struct {bool valid;} last_move;
static bookkeeping_item_t *grid_items;
static char message[512];
static void refresh_grid(menu_t *menu){
    assert(menu==&m && !lib_scan_working && !scan.owner && opened==closed);
    if(grid_tab>0)assert(library_get(grid_tab-1)->scanned);
    ++refreshes;
}
static void ui_components_messagebox_draw(const char *fmt,...){
    va_list ap;va_start(ap,fmt);
    int n=vsnprintf(message,sizeof(message),fmt,ap);va_end(ap);
    assert(n>0 && n<(int)sizeof(message));
}
#define UI(en,es) (english?(en):(es))
#define ui_components_actions_bar_buttons_draw(...) ((void)0)
#define gm_close() ((void)0)
#define inspect_cancel(p) ((void)0)
#define gm_free_inspect_boxart() ((void)0)
#define grid_flush_caches() ((void)0)
#define view_grid_files_changed(p) ((void)(p))
#define ss_timer_reset(t) ((void)0)
#define sound_play_effect(s) ((void)0)
#define grid_note_signature(m) ((void)0)
#define badge_begin(m) ((void)0)
#define MENU_MODE_GAMES_GRID 8
#define menu_show_error(m,e) ui_components_messagebox_draw("%s",(e))
#include "absent.inc"
#include "../src/menu/views/refresh.inc"

#define F m.bookkeeping.favorite_items
#define H m.bookkeeping.history_items
static void create(const char *p){FILE *f=fopen(p,"wb");assert(f && fputs("fixture",f)>0 && !fclose(f));}
static void set(bookkeeping_item_t *it,char *p){
    assert(!it->primary_path);
    it->primary_path=path_try_compact(p);assert(it->primary_path);
    it->bookkeeping_type=BOOKKEEPING_TYPE_ROM;
}
static void button(bool back){
    m.actions.enter=!back;m.actions.back=back;refresh_step(&m);
    m.actions.enter=m.actions.back=false;
}
static void wait_for(int target){
    for(int i=0;i<2000 && rf.phase!=target;++i){
        assert(lib_scan_working && rf.phase!=RF_IDLE && rf.phase!=RF_ASK && rf.phase!=RF_DONE);
        int before=reads,served=checkpoints;refresh_draw();refresh_step(&m);
        assert(reads-before<=4 && checkpoints>served);
    }
    assert(rf.phase==target);refresh_draw();
}
int main(void){
    assert(!mkdir("sd:",0700) && !mkdir("sd:/A",0700) && !mkdir("sd:/B",0700));
    create("sd:/save.st1");create("sd:/B/1.ndd");
    bookkeeping_init("fav.ini","hist.ini",NULL);bookkeeping_load(&m.bookkeeping);
    for(int i=0;i<6;i++) {
        char p[32];snprintf(p,sizeof(p),"sd:/A/%d.z64",i);
        create(p);set(&F[i],p);
    }
    set(&H[0],"sd:/A/1.z64");set(&H[1],"sd:/A/5.z64");
    F[5].secondary_path=path_try_compact("sd:/unlinked.z64");
    strcpy(F[5].game_code,"OK00");F[5].save_mark=11;
    bookkeeping_save(&m.bookkeeping);
    libraries_count=2;
    libraries[0].path=path_try_compact("sd:/A");
    libraries[1].path=path_try_compact("sd:/B");
    m.browser.valid=true;
    refresh_begin(&m);wait_for(RF_DONE);assert(rf.games==7 && !rf.partial && m.browser.reload);
    assert(rf.listed[0]==6 && rf.listed[1]==2);
    button(false);assert(refreshes==1 && grid_tab==2);
    int unchanged=renames;
    for(int i=1;i<=4;i++)assert(!unlink(path_get(F[i].primary_path)));
    create("sd:/B/2.ndd");
    assert(libraries[0].count==6 && libraries[1].count==1);
    assert(!grid_game_exists(&m,F[2].primary_path) && strstr(message,"Mantenimiento > Refrescar juegos"));
    assert(m.error_return_mode==MENU_MODE_GAMES_GRID && grid_game_exists(&m,F[0].primary_path));
    english=true;
    assert(!grid_game_exists(&m,F[2].primary_path) && strstr(message,"Maintenance > Refresh games"));
    english=false;refresh_begin(&m);wait_for(RF_ASK);
    assert(rf.missing[0]==4 && rf.missing[1]==1 && strstr(message,"Favoritos: 4"));
    assert(libraries[0].count==2 && libraries[1].count==2 && rf.games==4);
    assert(!strcmp(path_get(libraries[0].items[1].primary_path),"sd:/A/5.z64"));
    assert(!strcmp(path_get(libraries[1].items[1].primary_path),"sd:/B/2.ndd"));
    button(true);assert(renames==unchanged && F[5].primary_path && H[1].primary_path);
    refresh_begin(&m);refresh_step(&m);button(true);assert(!scan.owner && grid_tab==2 && !lib_scan_working);
    refresh_begin(&m);button(true);assert(!scan.owner && grid_tab==0 && !lib_scan_working);
    assert(renames==unchanged && opened==closed);
    /* Any unreadable route suppresses cleanup. A directory is not an absent ROM. */
    fail_read=true;refresh_begin(&m);wait_for(RF_DONE);
    assert(rf.uncertain && rf.partial && renames==unchanged);button(true);fail_read=false;
    assert(!mkdir("sd:/A/2.z64",0700));
    assert(!grid_game_exists(&m,F[2].primary_path) && !strstr(message,"Refrescar"));
    refresh_begin(&m);wait_for(RF_DONE);assert(rf.uncertain && renames==unchanged);
    button(true);assert(!rmdir("sd:/A/2.z64"));
    /* Do not offer cleanup if either INI failed validation on boot. */
    history_write_blocked=true;
    refresh_begin(&m);wait_for(RF_DONE);assert(rf.uncertain && renames==unchanged);
    button(true);history_write_blocked=false;
    /* Fail the second rename. The old file survives. */
    refresh_begin(&m);wait_for(RF_ASK);fault=2;button(false);wait_for(RF_DONE);
    assert(rf.failed==1 && rf.removed==1 && F[5].primary_path && !H[1].primary_path);
    assert(rf.listed[0]==6 && rf.listed[1]==1 && strstr(message,"No se guardaron los favoritos."));
    button(false);bookkeeping_load(&m.bookkeeping);
    assert(F[5].primary_path && !strcmp(path_get(H[0].primary_path),"sd:/A/5.z64"));
    /* A game that reappears between review and confirmation must survive. */
    refresh_begin(&m);wait_for(RF_ASK);create("sd:/A/2.z64");button(false);wait_for(RF_DONE);
    assert(!rf.failed && rf.removed==3 && !F[3].primary_path);
    assert(rf.listed[0]==3 && rf.listed[1]==1);button(false);
    bookkeeping_load(&m.bookkeeping);
    assert(!strcmp(path_get(F[1].primary_path),"sd:/A/2.z64"));
    assert(!strcmp(path_get(F[2].primary_path),"sd:/A/5.z64") && F[2].secondary_path && !strcmp(F[2].game_code,"OK00"));
    assert(!F[3].primary_path && !H[1].primary_path && !access("sd:/save.st1",F_OK));
    too_many=true;refresh_begin(&m);wait_for(RF_DONE);
    assert(!rf.uncertain && rf.partial==1 && libraries[1].count==LIBRARY_ITEMS_MAX);
    button(false);too_many=false;library_deinit();
    assert(!library_count());grid_tab=0;refresh_begin(&m);wait_for(RF_DONE);
    assert(!rf.games && !rf.scanned);button(false);
    /* Last bit of both maps, maximum collection, cancel on verification. */
    for(int i=3;i<FAVORITES_COUNT;i++)set(&F[i],"sd:/not-there.z64");
    set(&H[HISTORY_COUNT-1],"sd:/gone.ndd");
    refresh_begin(&m);wait_for(RF_ASK);
    assert(rf.missing[0]==FAVORITES_COUNT-3 && rf.missing[1]==1);
    button(false);refresh_step(&m);button(true);
    assert(F[FAVORITES_COUNT-1].primary_path && H[HISTORY_COUNT-1].primary_path);
    refresh_begin(&m);wait_for(RF_ASK);button(false);wait_for(RF_DONE);
    assert(!rf.failed && rf.removed==FAVORITES_COUNT-2);button(false);
    assert(!F[3].primary_path && !H[1].primary_path && opened==closed);
    clear_list(F,FAVORITES_COUNT);clear_list(H,HISTORY_COUNT);
    bookkeeping_init(NULL,NULL,NULL);
    puts("Refresh: four deletions, new disk, ES/EN hints, two libraries, limits, cancellation, recovery, staged writes, recheck, 2048/64 slots OK.");
}
