/* Run the actual panel state machine. Only the cartridge, fonts, mode and
 * save callbacks are replaced. minimp3 is exercised separately. */
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "bgm.h"
#include "sound.h"
bool ui_spanish;
uint16_t es_options;
typedef struct {int type; char *name;} entry_t;
enum { ENTRY_TYPE_DIR,ENTRY_TYPE_ROM,ENTRY_TYPE_DISK,ENTRY_TYPE_TEXT };
typedef struct { bool back,go_fast,go_down,go_up,go_left,go_right,enter,settings,options,tab_prev,tab_next; } buttons_t;
enum { MENU_MODE_CONTROLLER_PAKFS, MENU_MODE_RTC, MENU_MODE_FLASHCART, MENU_MODE_SYSTEM_INFO, MENU_MODE_CREDITS };
typedef int menu_mode_t, component_boxart_t, cover_work_t, rom_info_t, rom_presents_as_t;
typedef struct { int8_t art[3],region; } path_t;
enum { ROM_OK, TV_PAL, FAVORITES_COUNT=2048, HISTORY_COUNT=64, BOOKKEEPING_TYPE_EMPTY=0 };
typedef struct {
    settings_t settings;
    buttons_t actions;
    char *storage_prefix;
    struct { bool reload,archive,valid;entry_t *entry; int folder_slot; bool folder_missing; } browser;
    struct { struct { int bookkeeping_type; } history_items[HISTORY_COUNT],favorite_items[FAVORITES_COUNT]; } bookkeeping;
} menu_t;
static bool classic,available,pal60,save_failure;
static unsigned saved, scans, changed, level, trims, erased, ticks;
void settings_save(settings_t *s) { (void)s; saved++; }
void settings_toggle_language(settings_t *s){ui_spanish=!ui_spanish;settings_save(s);}
static void view_grid_make_music_room(void) { trims++; }
void sound_play_effect(sound_effect_t sfx) { (void)sfx; }
bool bgm_choose_track(const char *prefix, settings_t *cfg, int direction) {
    (void)prefix; scans++; if(!available) return false;
    strcpy(cfg->bgm_track,direction>0?"música^$.mp3":"B.mp3"); cfg->bgm_source=BGM_SINGLE;return true;
}
void bgm_apply(const char *prefix, const settings_t *cfg) { (void)prefix; (void)cfg; changed++; }
void bgm_set_level(const settings_t *cfg) { level=cfg->bgm_volume; }
unsigned bgm_heap_bytes(void) { return 7408; }
static bool fonts_is_custom(void){return false;}
static bool fonts_is_classic(void){return classic;}
static bool fonts_select(bool v){classic=v;return true;}
static int ram_mib=8;
static int get_memory_size(void){return ram_mib<<20;}
static int library_count(void){return 1;}
unsigned sound_art_waits(void){return 9;}
unsigned sound_max_gap(void){return 15;}
void sound_reset_stats(void){}
void sound_use_sfx(bool v){(void)v;}
static void rumble_set_mode(int v){(void)v;}
#include "host/video_mock.h"
static unsigned get_ticks_ms(void){return ticks;}
static void rspq_wait(void){}
static void settings_erase(void){erased++;}
bool settings_reset_to_defaults(void){settings_erase();return true;}
bool settings_write_failed(void){return save_failure;}
#define bookkeeping_favorites_unavailable() false
#define bookkeeping_save_favorites(p) true
#define snapshot_export(prefix) true
#define snapshot_request(prefix) true
#define bookkeeping_favorite_clear_all(p) settings_erase()
#define bookkeeping_history_clear_all(p) settings_erase()
#define menu_show_error(m,s) ((void)(s))
static int rom_config_override_image_view(path_t *p,int i,int v){assert(i>=0&&i<3);p->art[i]=v;return ROM_OK;}
static int rom_config_override_presents_as(path_t *p,rom_info_t *info,int v){(void)info;p->region=v;return ROM_OK;}
static void rom_config_get_art(path_t *p,int8_t *art,int8_t *region){memcpy(art,p->art,3);*region=p->region;}
struct {bool fav,empty_library,missing_folder,disk; char library[64];} grid_hub;
#include "sharp_labels.h"
static int fake_mode=SHARP_INHERIT,fake_slot=8;
static int rom_sharp_save(path_t *p,int slot,int mode) {
    assert(p && slot==fake_slot && ram_mib==8);
    if(save_failure) return -1;
    fake_mode=mode; return ROM_OK;
}
static int rom_sharp_read(path_t *p,int8_t *mode) {
    assert(p); *mode=fake_mode;
    return ram_mib==4?SHARP_4M:fake_slot;
}
#include "panel.inc"

static hub_t sd_hub;
static bool can_pin_directory=true;
static bool target_library_pinned;
static int target_folder_slot;
static int fop_pending,popup_scroll;
static const char *fm_dir_label="/", *fm_paste_label="A", *fm_rb_set_label="Set",
    *fm_rb_toggle_label="Boot", *fm_rb_countdown_label="Timer", *fav_toggle_label="Favorite";
static int entry_is_favoritable(int t){return t==ENTRY_TYPE_ROM||t==ENTRY_TYPE_DISK;}
static int push_directory(menu_t *menu,char *name,bool ark){(void)menu;(void)name;(void)ark;return 0;}
#define FN(name) static void name(menu_t *menu,void *arg) {(void)menu;(void)arg;}
FN(show_properties) FN(extract_entry) FN(file_op_copy) FN(file_op_move) FN(rename_entry)
FN(create_folder) FN(file_op_paste) FN(delete_entry) FN(toggle_file_size) FN(set_default_directory)
FN(set_rom_boot) FN(toggle_rom_boot) FN(cycle_rom_boot_countdown) FN(clear_disc_links)
FN(launch_game) FN(disk_launch_action) FN(toggle_favorite) FN(open_game_settings)
FN(toggle_folder_tab) FN(unpin_active_tab)
FN(toggle_pin_folder) FN(fav_inside_folder) FN(unfav_inside_folder)
#include "sd.inc"
static menu_t m;
static hub_t h;
static path_t path={{-1,-1,-1},0};
static rows_t rows;
static int count(void) {
    hub_context_t ctx=grid_actions();
    rows_build(&rows,&h,&m,&ctx);
    assert(rows.count>0 && rows.count<=HUB_MAX_ACTIONS);
    for(int i=0;i<rows.count;i++) assert(rows.items[i].name && *rows.items[i].name);
    return rows.count;
}
static int press(buttons_t b) {
    m.actions=b;
    hub_context_t ctx=grid_actions();
    int cmd=hub_input(&h,&m,&ctx,&path);
    m.actions=(buttons_t){0};
    if(h.page!=H_CRT) count();
    return cmd;
}
#define CKEY(which) press((buttons_t){.go_fast=true,.which=true})
#define HIT(which) press((buttons_t){.which=true})
int main(void) {
    assert(sizeof previews==3);
    m.settings.bgm_volume=5;
    m.settings.image_view_grid=GRID_IMAGE_BOX_3D;
    hub_begin(&h,false,"A^$£\nB",NULL,"NGEE");
    assert(!strpbrk(h.title,"^$\n") && count()==5 && HIT(settings)==HC_PLAY);
    for(int mib=4;mib<=8;mib+=4){
        ram_mib=mib;
        h.row[H_GAME]=2;
        assert(count()==5 && rows.items[0].cmd==HC_PLAY && rows.items[1].cmd==HC_FAV && rows.items[2].cmd==HC_SESSION);
        for(int i=0;i<rows.count;i++) assert(rows.items[i].cmd!=HC_INSPECT);
        assert(!strcmp(rows.items[2].name,SX_LABEL));
        assert((!strcmp(rows.items[2].help,SX_LOCKED))==(mib==4));
        assert(HIT(enter)==HC_SESSION);
        h.page=H_SYSTEM;
        assert(count()==6 && rows.items[1].key==K_FAST && rows.items[1].icon==16);
        assert(rows.items[3].cmd==HC_SESSION && rows.items[3].icon==15);
        h.row[H_SYSTEM]=3;assert(HIT(enter)==HC_SESSION);h.row[H_SYSTEM]=0;
        h.page=H_GAME;
    }
    assert(lnr_shot_mib(0)==8 && lnr_shot_mib(6)==8 && lnr_shot_mib(128)==8);
    h.page=H_SYSTEM;
    for(int dir=-1;dir<=1;dir+=2){
        unsigned want=8;
        for(int i=0;i<5;i++){
            assert(count()==6 && rows.items[4].key==K_SHOT_MB);
            adjust(&h,&m,K_SHOT_MB,dir,&path);
            want=dir>0?(want==64?4:want*2):(want==4?64:want/2);
            assert(m.settings.shot_mib==want);
        }
    }
    assert(saved==10);saved=0;
    m.settings.rom_boot_enabled=true;
    h.page=H_START;
    adjust(&h,&m,K_DIRECT,1,&path);assert(m.settings.direct_game==1 && !m.settings.rom_boot_enabled);
    adjust(&h,&m,K_DIRECT,1,&path);assert(m.settings.direct_game==2);
    adjust(&h,&m,K_DIRECT,1,&path);assert(!m.settings.direct_game);
    assert(saved==3);saved=0;
    m.settings.rom_boot_filename="Kart.z64";
    adjust(&h,&m,K_DIRECT,-1,&path);
    assert(!m.settings.direct_game && m.settings.rom_boot_enabled);
    assert(count()>=3 && rows.items[1].key==K_DIRECT && !strcmp(rows.items[1].help,"Kart.z64"));
    save_failure=true;adjust(&h,&m,K_DIRECT,1,&path);
    assert(h.error[0] && m.settings.rom_boot_enabled);
    save_failure=false;adjust(&h,&m,K_DIRECT,1,&path);
    assert(!m.settings.rom_boot_enabled && !m.settings.direct_game);
    m.settings.rom_boot_filename=NULL; saved=0; /* keep later audio write counters independent */
    h.page=H_SYSTEM;grid_hub.disk=true;
    assert(count()==6 && rows.items[3].cmd==HC_NONE);
    h.page=H_GAME;assert(count()==4);
    for(int i=0;i<rows.count;i++)assert(rows.items[i].cmd!=HC_SESSION);
    grid_hub.disk=false;h.row[H_GAME]=0;
    HIT(go_up);HIT(enter);
    assert(h.page==H_OPTIONS && h.sharpness==SHARP_INHERIT && h.sharp_profile==8);
    h.row[H_OPTIONS]=4; HIT(go_right); assert(fake_mode==SHARP_ORIGINAL);
    HIT(go_right); assert(fake_mode==SHARP_ENHANCED);
    HIT(enter); assert(fake_mode==SHARP_MAXIMUM);
    save_failure=true; HIT(enter);assert(h.sharpness==SHARP_MAXIMUM && h.error[0]);
    save_failure=false;HIT(enter);assert(fake_mode==SHARP_INHERIT);
    HIT(back);fake_slot=SHARP_MISSING;HIT(enter);HIT(go_right);
    assert(h.page==H_OPTIONS && fake_mode==SHARP_INHERIT && rows.items[4].cmd==HC_ROM);
    HIT(back);ram_mib=4;HIT(enter);assert(h.sharp_profile==SHARP_4M && !rows.items[3].key);
    HIT(back);ram_mib=8;fake_slot=8;h.row[H_GAME]=0;
    puts("Game settings: profile, manual override, inherited defaults, failed write, unknown ROM and 4 MiB OK.");
    HIT(go_down);assert(HIT(enter)==HC_FAV);
    HIT(tab_next);assert(h.page==H_COLLECTION && count()==8);
    HIT(tab_next);assert(h.page==H_SETTINGS && count()==7);
    const int order[]={H_DISPLAY,H_AUDIO,H_START,H_ART,H_LANG,H_FILES,H_SYSTEM};
    for(int i=0;i<7;i++) assert(rows.items[i].page==order[i]);
    HIT(go_down);HIT(enter);
    assert(h.page==H_AUDIO && count()==3);
    for(int i=0;i<2;i++) {
        ui_spanish=i;
        HIT(enter);assert(m.settings.bgm_enabled && count()==4 && !scans);
        assert(m.settings.bgm_source==BGM_NEON && !strcmp(rows.items[0].value,"Andén de neón"));
        HIT(enter);assert(m.settings.bgm_source==BGM_ORBIT && count()==4 && !scans);
        HIT(enter);assert(m.settings.bgm_source==BGM_ORDER && count()==5);
        HIT(enter);assert(!m.settings.bgm_enabled && count()==3);
        HIT(go_left);assert(m.settings.bgm_enabled && m.settings.bgm_source==BGM_ORDER);
        HIT(go_left);assert(m.settings.bgm_source==BGM_ORBIT);
        HIT(go_left);assert(m.settings.bgm_source==BGM_NEON);
        HIT(go_left);assert(!m.settings.bgm_enabled);
    }
    ui_spanish=false;
    HIT(go_right);assert(m.settings.bgm_source==BGM_NEON && count()==4 && !scans);
    HIT(go_right);assert(m.settings.bgm_source==BGM_ORBIT && count()==4 && !scans);
    HIT(go_right);assert(m.settings.bgm_source==BGM_ORDER && count()==5);
    HIT(go_down);HIT(go_right);HIT(go_right);
    assert(h.error[0] && m.settings.bgm_source==BGM_SHUFFLE);
    available=true;HIT(go_right);
    assert(m.settings.bgm_source==BGM_SINGLE && count()==6 && !strcmp(rows.items[2].value,"música__.mp3"));
    HIT(go_down);HIT(go_left);assert(!strcmp(m.settings.bgm_track,"B.mp3"));
    HIT(go_down);unsigned before=changed, before_trims=trims;assert(trims+4==changed);
    for(int i=0;i<30;i++) HIT(go_right);
    assert(level==10 && !saved && changed==before && trims==before_trims);
    for(int i=0;i<30;i++) HIT(go_left);
    assert(level==1);
    save_failure=true;HIT(back);
    assert(h.page==H_AUDIO && h.error[0] && h.music_dirty && h.music_failed && saved==1);
    save_failure=false;
    HIT(back);assert(h.page==H_SETTINGS && h.row[H_SETTINGS]==1 && saved==2 && !h.music_dirty);
    HIT(go_down);HIT(go_down);HIT(enter);assert(h.page==H_ART);
    assert(HIT(go_right)==HC_LAYOUT && m.settings.image_view_grid==GRID_IMAGE_CART_FRONT && path.art[0]==-1);
    HIT(back);HIT(go_right);assert(h.page==H_GAME && h.row[H_GAME]==1);
    HIT(go_down);HIT(go_down);HIT(enter);assert(h.page==H_LOCAL);
    assert(HIT(go_right)==HC_LOCAL && path.art[0]==0 && m.settings.image_view_grid==GRID_IMAGE_CART_FRONT);
    HIT(go_up);HIT(enter);assert(path.art[0]==-1);
    HIT(back);assert(h.row[H_GAME]==3);
    HIT(go_left);HIT(go_down);HIT(enter);assert(h.page==H_LANG);
    HIT(enter);assert(ui_spanish);
    HIT(go_down);HIT(enter);assert(classic);
    HIT(back);h.row[H_SETTINGS]=0;HIT(enter);assert(h.page==H_DISPLAY && count()==8);
    h.row[H_DISPLAY]=7;
    HIT(go_right); assert(m.settings.game_sharpness==SHARP_ENHANCED);
    HIT(enter); assert(m.settings.game_sharpness==SHARP_MAXIMUM);
    ram_mib=4;
    HIT(enter);assert(m.settings.game_sharpness==SHARP_MAXIMUM && !rows.items[7].key);
    ram_mib=8;
    HIT(go_right);assert(!m.settings.game_sharpness);
    h.row[H_DISPLAY]=0;
    m.settings.margin_x=16; m.settings.margin_y=12;
    for(int i=1;i<=4;i++) { HIT(go_right); assert(m.settings.theme==i%4); }
    HIT(go_left);assert(m.settings.theme==THEME_RETROWAVE);
    HIT(go_down);HIT(enter);assert(m.settings.show_hardware);
    HIT(go_down);HIT(enter);assert(m.settings.show_audio);
    HIT(go_down);HIT(enter);assert(m.settings.show_clock && !m.settings.show_fps);
    HIT(go_right);assert(!m.settings.show_clock && m.settings.show_fps);
    HIT(enter);assert(!m.settings.show_clock && !m.settings.show_fps);
    HIT(go_left);assert(!m.settings.show_clock && m.settings.show_fps);
    HIT(go_left);assert(m.settings.show_clock && !m.settings.show_fps);
    HIT(go_left);assert(!m.settings.show_clock && !m.settings.show_fps);
    HIT(go_down);HIT(enter);assert(h.page==H_CRT);
    before=saved;
    for(int i=0;i<64;i++){ CKEY(go_right); CKEY(go_down); }
    assert(h.crt_x==8 && h.crt_y==24);
    for(int i=0;i<64;i++){ HIT(go_left); HIT(go_down); }
    assert(h.crt_dx==-8 && h.crt_dy==24);
    CKEY(go_up);assert(h.crt_y==24);
    HIT(back);assert(m.settings.margin_x==16 && m.settings.margin_y==12 && saved==before && !m.settings.offset_x);
    HIT(enter);
    for(int i=0;i<64;i++){ CKEY(go_left); CKEY(go_up); }
    assert(h.crt_x==32 && h.crt_y==6);
    for(int i=0;i<64;i++){ HIT(go_right); HIT(go_up); }
    assert(h.crt_dx==32 && h.crt_dy==-6);
    HIT(settings);assert(h.crt_x==16 && h.crt_y==12 && !h.crt_dx && !h.crt_dy);
    CKEY(go_left);CKEY(go_down);HIT(go_right);HIT(go_up);HIT(enter);
    assert(saved==before+1 && m.settings.margin_x==17 && m.settings.margin_y==13);
    assert(m.settings.offset_x==1 && m.settings.offset_y==-1);
    puts("Theme wrapping, indicators, CRT bounds, accept / cancel / reset OK.");
    HIT(go_down);HIT(enter);assert(h.page==H_VIDEO && count()==4);
    int allocations=vi_alloc;
    for(int tv=0;tv<3;tv++) {
        region=tv;
        vi_writes=0;
        for(int hz=0;hz<=(tv==TV_PAL);hz++) for(int mode=0;mode<VIDEO_MODES;mode++) {
            video_store(&m.settings,(video_output_t){mode,hz});
            phase=0x800;
            video_init(&m.settings);
            assert(vi_alloc==++allocations && !vi_depth && vi_height==480);
            assert(vi_scan==(mode!=VIDEO_PROGRESSIVE));
            assert(vi_filters==(mode?FILTERS_RESAMPLE:FILTERS_DISABLED));
            assert(vi_mode==(mode?VI_AA_MODE_RESAMPLE:VI_AA_MODE_NONE));
            assert(phase==(mode?0x02000800:0x800));
            assert(count()==3+(tv==TV_PAL));
            bool pal50=tv==TV_PAL && !hz;
            char summary[64];video_summary(summary,sizeof(summary),video_saved(&m.settings));
            assert(strstr(summary,pal50?"50 Hz":"60 Hz"));
            assert(strstr(rows.items[mode].value,mode==VIDEO_PROGRESSIVE?
                    (pal50?"288p":"240p"):(pal50?"576i":"480i")));
            assert(strstr(rows.items[mode].value,"En uso"));
            before=saved;
            h.row[H_VIDEO]=mode;
            HIT(enter);assert(!h.confirm && saved==before);
            h.row[H_VIDEO]=(mode+1)%3;
            ticks=UINT32_MAX-400;
            HIT(enter);assert(h.confirm==HC_VIDEO);
            assert(video_saved(&m.settings).mode==mode);
            ticks+=4999;HIT(enter);assert(h.confirm && video_remaining(&h)==1);
            ticks++;HIT(settings);assert(!h.confirm && saved==before);
            assert(vi_scan==(mode!=VIDEO_PROGRESSIVE) && phase==(mode?0x02000800:0x800));
            HIT(enter);HIT(back);assert(!h.confirm && saved==before);
            HIT(enter);HIT(options);assert(!h.confirm && saved==before);
            HIT(enter);hub_leave(&h,&m);assert(!h.confirm && saved==before);
            save_failure=true;HIT(enter);HIT(settings);save_failure=false;
            assert(h.error[0] && !h.confirm && video_saved(&m.settings).mode==mode);
            assert(vi_scan==(mode!=VIDEO_PROGRESSIVE) && phase==(mode?0x02000800:0x800));
            before=saved;HIT(enter);ticks+=4999;HIT(settings);
            assert(!h.confirm && saved==before+1 && video_saved(&m.settings).mode==(mode+1)%3);
            assert(!h.error[0] && vi_alloc==allocations);
        }
        assert((vi_writes>0)==(tv==TV_PAL));
    }
    region=TV_PAL;
    video_store(&m.settings,(video_output_t){VIDEO_PROGRESSIVE,false});
    video_apply(video_saved(&m.settings));
    h.row[H_VIDEO]=3;
    before=saved;
    HIT(enter);assert(h.confirm==HC_VIDEO && pal60 && !m.settings.pal60_enabled);
    assert(!strcmp(video_signal(h.trial),"240p"));
    ticks+=5000;press((buttons_t){0});assert(!h.confirm && !pal60 && saved==before);
    HIT(enter);HIT(settings);assert(pal60 && m.settings.pal60_enabled && saved==before+1);
    HIT(enter);HIT(back);assert(pal60 && m.settings.pal60_enabled && !vi_scan);
    HIT(enter);HIT(settings);assert(!pal60 && !m.settings.pal60_enabled);
    HIT(back);assert(h.page==H_DISPLAY);
    region=TV_NTSC;
    m.settings.smooth_interlaced=true;m.settings.force_progressive_scan=false;
    m.settings.offset_x=-7;m.settings.offset_y=4;
    assert(count()==8);
    for(int k=0;k<rows.count;k++) assert(rows.items[k].icon);
    assert(strstr(rows.items[5].value,"480i Suavizado"));
    h.row[H_DISPLAY]=6;HIT(enter);assert(h.page==H_PROFILES);
    HIT(settings);assert(h.confirm==HC_STORE);HIT(go_down);HIT(enter);
    assert(preset_read(m.settings.video_presets[0],NULL));
    m.settings.offset_x=2;m.settings.offset_y=-1;m.settings.smooth_interlaced=false;
    HIT(enter);assert(h.confirm==HC_VIDEO);
    ticks+=5000;press((buttons_t){0});assert(!h.confirm && m.settings.offset_x==2 && !m.settings.smooth_interlaced);
    HIT(enter);HIT(settings);assert(m.settings.offset_x==-7 && m.settings.offset_y==4 && m.settings.smooth_interlaced);
    assert(!preset_read(0,NULL) && !preset_read(0xffffffffu,NULL));
    HIT(back);assert(h.page==H_DISPLAY);
    puts("Video: 12 region/mode cases, VI phase, START at 4999 ms, 5000 ms rollback, rollover, B/Z, exit, write failure, PAL60 OK.");
    HIT(back);HIT(go_up);HIT(enter);assert(h.page==H_SYSTEM);
    HIT(go_up);HIT(enter);assert(h.page==H_MAINT);
    assert(count()==5 && rows.items[0].cmd==HC_REFRESH && rows.items[0].icon==18);
    assert(HIT(enter)==HC_REFRESH && !erased);
    HIT(go_down);HIT(go_down);
    for(int i=0;i<3;i++) {
        HIT(enter);assert(h.confirm && !h.choice);HIT(enter);assert(!erased);
        HIT(enter);HIT(go_down);HIT(options);assert(!erased);
        HIT(go_down);
    }
    HIT(go_down);HIT(go_down);HIT(enter);HIT(go_down);assert(HIT(enter)==HC_CLEAR && erased==1);
    assert(HIT(options)==HC_CLOSE);
    hub_leave(&h,&m);
    assert(parent(H_TOOLS)==H_MANAGE && parent(H_MANAGE)==H_GAME);
    for(int n=0;n<2;n++) {
        ui_spanish=n;
        for(int p=H_GAME;p<=H_OPTIONS;p++) {
            h.page=p;
            for(int i=0;i<128;i++) {
                m.settings.bgm_enabled=i&1;
                m.settings.bgm_source=(i>>1)&3;
                m.settings.splash_enabled=(i>>3)&1;
                m.settings.screensaver_mode=(i>>4)&1;
                m.settings.use_saves_folder=(i>>5)&1;
                m.settings.always_sort_az=(i>>6)&1;
                count();
            }
        }
    }
    for(int empty=0;empty<2;empty++) {
        hub_begin(&h,false,"N64",NULL,NULL);
        strcpy(h.library,"N64");h.empty_library=empty;
        grid_hub.empty_library=empty;strcpy(grid_hub.library,h.library);
        assert(count()==(empty?4:7));
        if(empty) {
            assert(HIT(settings)==HC_NONE && grid_actions().entries[0].command==HC_OPEN_LIB);
            grid_hub.missing_folder=true;
            assert(HIT(enter)==HC_NONE && grid_actions().entries[0].command==HC_NONE);
        }
        HIT(go_up); HIT(go_up); assert(HIT(enter)==HC_RENAME_TAB && !h.confirm);
        HIT(go_down);HIT(enter);assert(h.confirm==HC_UNPIN && h.choice==0);
        assert(HIT(enter)==HC_NONE && !h.confirm);
        HIT(enter);HIT(go_down);assert(HIT(enter)==HC_UNPIN);
    }
    hub_begin(&sd_hub,true,"TEST",NULL,NULL);
    m.settings.rom_boot_filename="Start.z64";m.settings.rom_boot_enabled=true;
    for(int file=-1;file<=ENTRY_TYPE_TEXT;file++) for(int archive=0;archive<2;archive++)
    for(int pending=0;pending<=2;pending++) for(int lang=0;lang<2;lang++) {
        ui_spanish=lang;
        entry_t entry={file,"A"};
        m.browser.entry=file<0?NULL:&entry;m.browser.archive=archive;fop_pending=pending;
        sd_hub.page=H_MAINT;
        sd_actions_t maint;sd_actions(&m,&maint);
        m.actions=(buttons_t){.enter=true};
        assert(hub_input(&sd_hub,&m,&maint.ctx,NULL)==HC_REFRESH);
        sd_hub.page=H_SYSTEM;
        sd_actions_t sys;sd_actions(&m,&sys);
        rows_t system;rows_build(&system,&sd_hub,&m,&sys.ctx);
        assert(system.count==6 && (system.items[3].cmd==HC_SESSION)==(file==ENTRY_TYPE_ROM));
        if(file==ENTRY_TYPE_ROM) {
            sd_hub.row[H_SYSTEM]=3; m.actions=(buttons_t){.enter=true};
            assert(hub_input(&sd_hub,&m,&sys.ctx,NULL)==HC_SESSION);
        }
        int pages[]={H_GAME,H_MANAGE,H_TOOLS};
        for(int p=0;p<3;p++){
            sd_hub.page=pages[p];
            sd_actions_t a;
            sd_actions(&m,&a);
            assert(a.ctx.count && a.ctx.count<=9);
            rows_t list;
            rows_build(&list,&sd_hub,&m,&a.ctx);
            assert(list.count==a.ctx.count);
            bool deletion=false;
            for(int i=0;i<list.count;i++) {
                int cmd=a.ctx.entries[i].command;
                assert(cmd==HC_LOOK || cmd==HC_SESSION || a.fn[i]);
                assert((cmd==HC_SESSION)==(p==0 && file==ENTRY_TYPE_ROM && i==2));
                if(cmd==HC_SESSION) {
                    sd_hub.row[H_GAME]=i;m.actions=(buttons_t){.enter=true};
                    assert(hub_input(&sd_hub,&m,&a.ctx,&path)==HC_SESSION);
                }
                if(cmd==HC_DELETE || cmd==HC_FOLDER_CLEAR || cmd==HC_LINKS){
                    if(cmd==HC_DELETE) deletion=true;
                    sd_hub.row[sd_hub.page]=i;m.actions=(buttons_t){.enter=true};
                    assert(hub_input(&sd_hub,&m,&a.ctx,NULL)==HC_NONE && sd_hub.confirm==cmd);
                    assert(!sd_hub.choice && sd_hub.browser_index==i);
                    assert(hub_input(&sd_hub,&m,&a.ctx,NULL)==HC_NONE && !sd_hub.confirm);
                }
            }
            assert(deletion==(!archive && file>=0 && (pages[p]==H_MANAGE || (file==ENTRY_TYPE_TEXT && pages[p]==H_GAME))));
            if(file==ENTRY_TYPE_TEXT && pages[p]==H_GAME) {
                assert(a.fn[0]==show_properties);
                assert(list.count==(archive?3:7+!!pending));
                sd_hub.page=H_TOOLS;m.actions=(buttons_t){.back=true};
                assert(hub_input(&sd_hub,&m,&a.ctx,NULL)==HC_NONE && sd_hub.page==H_GAME);
            }
        }
    }
    ui_spanish=true;
    for(int active=0;active<=1;active++) for(int pinned=0;pinned<=1;pinned++)
    for(int library=0;library<2;library++) {
        target_library_pinned=library;
        entry_t dir={ENTRY_TYPE_DIR,"ROMS"};
        m.browser.entry=&dir; m.browser.archive=false; m.browser.folder_slot=active;
        target_folder_slot=pinned?2:0;
        hub_begin(&sd_hub,true,"ROMS",NULL,NULL);
        sd_actions_t a;
        sd_actions(&m,&a);
        assert(a.fn[0]==sd_folder && a.fn[1]==toggle_folder_tab && a.fn[2]==toggle_pin_folder);
        assert(!strcmp(a.ctx.entries[1].label,pinned?"Desfijar carpeta":"Fijar en Archivos"));
        assert(!strcmp(a.ctx.entries[2].label,library?"Desfijar biblioteca":"Crear galería N64"));
        assert(!strcmp(a.ctx.entries[3].label,"Añadir juegos a Favoritos"));
        assert(!strcmp(a.ctx.entries[4].label,"Quitar juegos de Favoritos"));
        assert(!strcmp(a.ctx.entries[5].label,"Gestionar archivos"));
        for(int i=1;i<=5;i++) assert(a.ctx.entries[i].hint && strlen(a.ctx.entries[i].hint)>20);
        assert(a.fn[3]==fav_inside_folder && a.fn[4]==unfav_inside_folder && a.fn[5]==sd_manage);
        assert(a.ctx.entries[4].command==HC_FOLDER_CLEAR);
        if(!library) assert(strstr(a.ctx.entries[2].hint,"carátulas de N64"));
        assert(strstr(a.ctx.entries[4].hint,"conserva las ROMs"));
        if(active) {
            assert(a.fn[a.ctx.count-1]==unpin_active_tab);
            assert(a.ctx.entries[a.ctx.count-2].command==HC_RENAME_TAB);
        }
    }
    target_library_pinned=false;
    m.browser.entry=NULL; m.browser.folder_missing=true;
    sd_actions_t unavailable;
    sd_actions(&m,&unavailable);
    assert(unavailable.ctx.count==2 && unavailable.fn[1]==unpin_active_tab);
    assert(unavailable.ctx.entries[0].command==HC_RENAME_TAB);
    m.browser.folder_slot=1; m.browser.folder_missing=false; m.browser.archive=false;
    entry_t extra={ENTRY_TYPE_TEXT,"Demo.nes"};m.browser.entry=&extra;fop_pending=1;
    hub_begin(&sd_hub,true,"Demo.nes",NULL,NULL);sd_hub.emulator=true;
    sd_actions_t maximum;sd_actions(&m,&maximum);
    rows_t rows;rows_build(&rows,&sd_hub,&m,&maximum.ctx);
    assert(maximum.ctx.count==10 && rows.count==11);
    assert(maximum.ctx.entries[8].command==HC_RENAME_TAB && maximum.fn[9]==unpin_active_tab);
    sd_hub.row[H_GAME]=9;m.actions=(buttons_t){.enter=true};
    assert(hub_input(&sd_hub,&m,&maximum.ctx,NULL)==HC_RENAME_TAB && sd_hub.browser_index==8);
    extra=(entry_t){ENTRY_TYPE_ROM,"Example.z64"};
    hub_begin(&sd_hub,true,"Example.z64",NULL,NULL);
    sd_actions(&m,&maximum);
    rows_build(&rows,&sd_hub,&m,&maximum.ctx);
    assert(maximum.ctx.count==10 && rows.count==10);
    assert(maximum.ctx.entries[2].command==HC_SESSION && maximum.fn[9]==unpin_active_tab);
    assert(maximum.ctx.entries[8].command==HC_RENAME_TAB);
    assert(maximum.fn[5]==set_rom_boot && maximum.fn[6]==sd_folder_tools);
    maximum.fn[6](&m,NULL);
    sd_actions_t folder; sd_actions(&m,&folder);
    assert(sd_hub.page==H_FOLDER && parent(H_FOLDER)==H_GAME);
    assert(folder.ctx.count>=3 && folder.ctx.entries[folder.ctx.count-1].command==HC_FOLDER_CLEAR);
    sd_hub.page=H_GAME;
    sd_hub.row[H_GAME]=2;
    assert(hub_input(&sd_hub,&m,&maximum.ctx,NULL)==HC_SESSION && sd_hub.browser_index==2);
    fop_pending=0;
    m.browser.folder_slot=0; m.browser.folder_missing=false; target_folder_slot=0;
    m.browser.entry=NULL;
    puts("Folder tabs: pin and unpin actions, missing folder and independent library commands OK.");
    puts("SD: 180 combinations with empty folders, folders, ROMs, 64DD, files, archive, clipboard and destructive action cancellation OK.");
    hub_begin(&h,true,"Demo.nes",NULL,NULL);
    h.emulator=true;h.direct_files=true;
    es_options=(1<<EMU_ART_FRONT)|(1<<EMU_ART_MIX)|(1<<EMU_ART_WHEEL);
    m.settings.emu_art=0;
    for(int k=1;k<=4;k++) {
        HIT(enter); assert(m.settings.emu_art==k%4 && h.page==H_GAME);
    }
    h.page=H_FILES; h.row[H_FILES]=0;
    HIT(go_left);assert(m.settings.emu_art==EMU_ART_WHEEL);
    HIT(go_right);assert(m.settings.emu_art==EMU_ART_OFF);
    h.page=H_GAME;h.row[H_GAME]=0;
    for(int es=0;es<2;es++){
        ui_spanish=es;
        es_options=ES_VIDEO|(1<<EMU_ART_FRONT)|(1<<EMU_ART_WHEEL)|(1<<EMU_ART_IMAGES);
        m.settings.emu_art=EMU_ART_MIX;
        rows_build(&rows,&h,&m,NULL);assert(rows.items[0].key==K_EMU && !strcmp(rows.items[0].value,es?"Portada":"Front") && m.settings.emu_art==EMU_ART_MIX);
        HIT(enter);assert(m.settings.emu_art==EMU_ART_WHEEL);
        HIT(enter);assert(m.settings.emu_art==EMU_ART_IMAGES);
        HIT(enter);assert(m.settings.emu_art==EMU_ART_OFF);
        es_options=(1<<EMU_ART_MARQUEE)|(1<<EMU_ART_WHEEL);
        HIT(enter);assert(m.settings.emu_art==EMU_ART_WHEEL);
        rows_build(&rows,&h,&m,NULL);assert(!strcmp(rows.items[0].value,"Wheel"));
        HIT(enter);assert(m.settings.emu_art==EMU_ART_MARQUEE);
        rows_build(&rows,&h,&m,NULL);assert(!strcmp(rows.items[0].value,es?"Marquesina":"Marquee"));
        HIT(enter);assert(m.settings.emu_art==EMU_ART_OFF);
        /* At the top level, Left changes tabs. In Files it cycles the field. */
        HIT(go_left);assert(h.page!=H_GAME && m.settings.emu_art==EMU_ART_OFF);
        h.page=H_FILES;h.row[H_FILES]=0;
        HIT(go_left);assert(m.settings.emu_art==EMU_ART_MARQUEE);
        HIT(go_left);assert(m.settings.emu_art==EMU_ART_WHEEL);
        HIT(go_right);assert(m.settings.emu_art==EMU_ART_MARQUEE);
        h.page=H_GAME;h.row[H_GAME]=0;
        es_options=ES_PENDING;unsigned old=saved; HIT(enter);
        es_options=ES_VIDEO; HIT(enter); es_options=0; HIT(enter);
        assert(m.settings.emu_art==EMU_ART_MARQUEE && saved==old);
        es_options=ES_IMAGES; m.settings.emu_art=0;
        for(int i=1;i<=EMU_ART_COUNT;i++) { HIT(enter);assert(m.settings.emu_art==i%EMU_ART_COUNT); }
    }
    puts("Media selector: two languages, detected-only, unavailable preference, No, empty and video-only, 9 image modes, Wheel/Marquee aliased OK.");
    h.page=H_QUICK; m.settings.shortcuts[5]="/roms/nes";
    assert(count()==2 && h.quick_map[1]==5);
    HIT(go_down);assert(HIT(enter)==HC_QUICK);
    HIT(settings);assert(h.confirm==HC_MARK);HIT(back);assert(!h.confirm);
    puts("Hub: 3840 page/state/locale combinations, shortcuts, tabs, B/Z, row memory, MP3, volume, bilingual UI, local/global art, PAL timeout/wrap, canceled erases OK.");
}
