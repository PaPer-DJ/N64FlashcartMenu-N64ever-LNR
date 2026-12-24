/* Exercise the production intro, pad sampling, release barrier and empty grid
   on the host. GPU, SD and controller interfaces are test doubles. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "settings.h"
#include "screensaver_controls.h"
#include "welcome.h"
enum { MENU_MODE_STARTUP, MENU_MODE_ROM_BOOT, MENU_MODE_GAMES_GRID,
       SFX_SETTING, SFX_CURSOR, SFX_ENTER, FNT_DEFAULT, ALIGN_CENTER, WRAP_ELLIPSES,
       DISPLAY_CENTER_X=320, DISPLAY_CENTER_Y=240 };
typedef int path_t;
enum {BOOKKEEPING_TYPE_ROM=1,FAVORITES_COUNT=8,HISTORY_COUNT=4};
typedef struct { path_t *primary_path; int bookkeeping_type; } bookkeeping_item_t;
typedef struct { bookkeeping_item_t favorite_items[FAVORITES_COUNT],history_items[HISTORY_COUNT]; } bookkeeping_t;
static bool sc64_igr_returned;
static unsigned get_ticks(void){return 128;}

typedef int surface_t;
typedef struct { int width,align,wrap; } rdpq_textparms_t;
typedef struct {
    settings_t settings;
    bookkeeping_t bookkeeping;
    int next_mode,error_return_mode;
    const char *storage_prefix;
    struct {path_t *rom_path;} load;
    struct {bool enter, settings, options;} actions;
    bool intro_wait_release;
} menu_t;

static bool logo,missing,locked;
static int launches,opens,settings_writes,frames;
static int grid_tab,gs_done,gs_total;
static bool gs_pending,gs_working,gs_can_scan,gs_scanned;
static ss_timer_t ss_timer;
typedef union {
    unsigned short raw;
    struct { unsigned short start:1,l:1,r:1,b:1,rest:12; };
} joypad_buttons_t;
static joypad_buttons_t buttons[4],edges[4];
static bool stick[4];
#define JOYPAD_PORT_FOREACH(i) for(int i=0;i<4;i++)
#define JOYPAD_2D_ANY 0
#define JOYPAD_8WAY_NONE 0
static bool joypad_is_connected(int port){return port>=0;}
static void joypad_poll(void){}
static joypad_buttons_t joypad_get_buttons(int i){return buttons[i];}

static joypad_buttons_t joypad_get_buttons_pressed(int i){return edges[i];}
static int joypad_get_direction(int i,int mask){(void)mask;return stick[i];}
static path_t tmp;
static path_t *path_init(const char *p,char *d){(void)p;(void)d;return &tmp;}
static path_t *path_clone_push(path_t *p,char *d){(void)d;return p;}
static void path_free(path_t *p){(void)p;}
static const char *path_get(path_t *p){(void)p;return "demo.z64";}
static bool file_exists(const char *p){(void)p;return !missing;}
void settings_save(settings_t *s){(void)s;settings_writes++;}
void settings_toggle_language(settings_t *s){ui_spanish=!ui_spanish;settings_save(s);}
bool ui_spanish;

typedef struct { path_t *path;char name[32]; } library_t;
static library_t lib={.path=&tmp,.name="Nintendo 64"};
static bool grid_more_active,config_error;
enum {H_GAME};
static struct {char library[64];bool empty_library,missing_folder;int row[1];} grid_hub;
static library_t *library_get(int index){return index==1?&lib:NULL;}
static bool directory_exists(const char *p){return file_exists(p);}
static void gm_close(void){grid_more_active=false;}
#define library_title(p) ((p)->name)
#define hub_begin(...) memset(&grid_hub,0,sizeof(grid_hub))
#define hub_literal(dst,n,src) snprintf(dst,n,"%s",src)
bool settings_write_failed(void){return config_error;}
static void menu_show_error(menu_t *m,const char *s){assert(strstr(s,"config-lnr.ini"));m->next_mode=-1;}
static bool grid_is_placeholder(void){return grid_tab==1;}
static void view_browser_open_tab(menu_t *m){(void)m;++opens;}
static bool bookkeeping_favorites_unavailable(void){return locked;}
static void gs_scan(menu_t *m){(void)m;gs_scanned=true;gs_total=10;gs_done=0;}
static void gs_step(menu_t *m,int chunk){(void)m;gs_done+=chunk;}
static void gs_finish(menu_t *m){(void)m;gs_pending=gs_working=gs_scanned=false;}
static void sound_play_effect(int cue){(void)cue;}
static int *ui_components_background_boot_logo(void){return logo?&tmp:NULL;}
static void view_grid_screensaver_begin(menu_t *m){(void)m;launches++;}
static void view_grid_screensaver_frame(menu_t *m){(void)m;frames++;}
static void rdpq_attach(surface_t *d,void *z){assert(d && !z);}
static void ui_components_background_draw(void){}
static void ui_components_dialog_draw(int w,int h){assert(w>=242 && h>=78);}
static void ui_components_draw_logo(int *sprite,int y){assert(sprite && y>=160 && y+78<=320);}
static void rdpq_text_print(const rdpq_textparms_t *p,int f,int x,int y,const char *s){
    assert(p->width==336 && f==FNT_DEFAULT && x==152 && y==289);
    assert(strstr(s,"Pulsa") && strstr(s,"Press"));
}
static void rdpq_detach_show(void){}
enum { CART_SC=1 };
static int cart_type;
static int flashcart_get_firmware_version(void) { return 217; }
static bool sc64_low_supply(int version) { assert(version==217); return false; }
static const char *path_last_get(path_t *p){return *p==99?"sc64menu.n64":*p==98?"image.jpg":"test.N64";}
static path_t *path_clone(path_t *p){return p;}
#include "direct_game.h"
#include "startup.inc"
int main(void) {
    menu_t m={0};
    config_error=true;view_startup_init(&m);
    assert(m.next_mode==-1 && m.error_return_mode==MENU_MODE_GAMES_GRID);
    config_error=false;grid_tab=2;
    for(int i=0;i<2;++i) {
        missing=i;m.actions.options=true;process_empty_grid(&m);
        assert(grid_more_active && grid_hub.empty_library && grid_hub.missing_folder==i);
        assert(!strcmp(grid_hub.library,lib.name) && grid_hub.row[H_GAME]==i && !opens);
    }
    missing=grid_more_active=false;grid_tab=0;
    for(int splash=0;splash<2;splash++)for(int has_logo=0;has_logo<2;has_logo++)
    for(int first=0;first<2;first++){
        m=(menu_t){.settings={.splash_enabled=splash,.first_run=first}};
        settings_writes=launches=0;logo=has_logo;view_startup_init(&m);
        assert(!m.settings.first_run && settings_writes==first);
        assert(launches==(splash && has_logo));
        assert(m.next_mode==((splash && has_logo)?MENU_MODE_STARTUP:MENU_MODE_GAMES_GRID));
    }
    logo=true;
    for(int port=0;port<4;port++)for(int key=0;key<17;key++){
        m=(menu_t){.settings={.splash_enabled=true}};
        view_startup_init(&m);
        frames=0;
        for(int i=0;i<4500;i++)view_startup_display(&m,&tmp);
        assert(m.next_mode==MENU_MODE_STARTUP && frames==4500);
        if(key<16)edges[port].raw=1u<<key;else stick[port]=true;
        view_startup_display(&m,&tmp);
        assert(m.next_mode==MENU_MODE_GAMES_GRID && m.intro_wait_release);
        buttons[port]=edges[port]; edges[port].raw=0;
        for(int i=0;i<125;i++)assert(consume_intro_input(&m));
        buttons[port].raw=0;stick[port]=false;
        assert(consume_intro_input(&m) && !consume_intro_input(&m));
        assert(!gs_pending && !opens && !ui_spanish && !ss_timer.tracking);
    }
    for(int tab=0;tab<2;tab++)for(int scan=0;scan<2;scan++)
    for(int error=0;error<2;error++){
        grid_tab=tab;gs_can_scan=scan;locked=error;
        opens=settings_writes=0;ui_spanish=false;
        m=(menu_t){.actions.enter=true};
        process_empty_grid(&m);
        assert(settings_writes==(!tab&&!error) && ui_spanish==(!tab&&!error));
        m.actions.enter=false;m.actions.options=true;
        process_empty_grid(&m);
        assert(opens==1+tab && !gs_pending);
        m.actions.options=false;m.actions.settings=true;
        process_empty_grid(&m);
        assert(gs_pending==(!error&&!tab&&scan));
        m.actions.settings=false;
        for(int i=0;i<5;i++)process_empty_grid(&m);
        assert(!gs_pending && !gs_working);
    }
    m=(menu_t){.settings={.rom_boot_enabled=true,.rom_boot_filename="demo.z64",.splash_enabled=true}};
    view_startup_init(&m);
    assert(m.next_mode==MENU_MODE_ROM_BOOT && m.load.rom_path);
    m.next_mode=MENU_MODE_STARTUP;missing=true;
    view_startup_init(&m);assert(m.next_mode==MENU_MODE_STARTUP);
    buttons[1].start=true;missing=false;
    view_startup_init(&m);assert(!m.settings.rom_boot_enabled && m.next_mode==MENU_MODE_STARTUP);
    memset(buttons,0,sizeof(buttons));
    m=(menu_t){.settings={.direct_game=1}};
    view_startup_init(&m);assert(m.next_mode==MENU_MODE_GAMES_GRID);
    path_t a=33,b=2,c=99,d=98;
    m.bookkeeping.history_items[1]=(bookkeeping_item_t){&a,1};
    view_startup_init(&m);assert(m.next_mode==MENU_MODE_ROM_BOOT && m.load.rom_path==&a);
    m.settings.direct_game=2;
    m.bookkeeping.favorite_items[1]=(bookkeeping_item_t){&c,1};
    m.bookkeeping.favorite_items[2]=(bookkeeping_item_t){&d,1};
    m.bookkeeping.favorite_items[3]=(bookkeeping_item_t){&b,2};
    assert(direct_pick(&m.bookkeeping,2,43)==&a);
    m.bookkeeping.favorite_items[5]=(bookkeeping_item_t){&b,1};
    assert(direct_pick(&m.bookkeeping,2,43)==&b);
    m.bookkeeping.favorite_items[6]=(bookkeeping_item_t){&a,1};
    int hits=0;
    for(unsigned n=0;n<100;n++) hits+=direct_pick(&m.bookkeeping,2,n)==&b;
    assert(hits>20 && hits<80);
    missing=true; assert(!direct_pick(&m.bookkeeping,2,331));missing=false;
    sc64_igr_returned=true;
    view_startup_init(&m); assert(m.next_mode==MENU_MODE_GAMES_GRID && m.settings.direct_game==2);
    sc64_igr_returned=false;buttons[0].b=true;
    view_startup_init(&m); assert(m.next_mode==MENU_MODE_GAMES_GRID && m.settings.direct_game==2);
    buttons[0].b=false;buttons[2].start=true;
    view_startup_init(&m); assert(m.next_mode==MENU_MODE_GAMES_GRID && !m.settings.direct_game);
    puts("Direct start: last, random, exclusions, empty lists, missing files, IGR exit, B and START OK.");
    puts("Startup: first/return, off/custom/logo, ROM boot, START bypass, 4 ports x 17 inputs, 4500 waiting frames each, long holds, language, Z browse, START import and read protection OK.");
}
