#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#include "menu/resume.h"
#include "menu/lnr_paths.h"
#include "menu/sharpness.h"
#include "menu/session.h"
#include "boot/hook_blob.h"
enum { CART_SC=1,FR_OK=0,FR_NO_PATH=5,FR_NO_FILE=4,AM_DIR=16,SFX_LAUNCH,SFX_CURSOR,SFX_ERROR,SFX_GRID_BACK,SFX_ENTER,SFX_SETTING,ROM_OK=0 };
typedef struct {int i,level;} DIR;
typedef struct {char fname[64];unsigned fsize,fattrib;} FILINFO;
typedef char path_t;
enum { BOOKKEEPING_TYPE_ROM=1,FAVORITES_COUNT=2048,HISTORY_COUNT=64 };
typedef struct { path_t *primary_path;int bookkeeping_type;unsigned short save_mark; } bookkeeping_item_t;
typedef struct {bookkeeping_item_t *items;int count;} library_t;
static bookkeeping_item_t test_games[40]={{"demo.z64",1,0}},*grid_items=test_games;
static library_t mock_library={test_games,40};
static int library_count(void){return 1;}
static library_t *library_get(int i){assert(!i);return &mock_library;}
static bool allow=true,ready=true,art_idle;
static bool sound_allow_prefetch(void){return allow;}
static bool sound_before_art(void){return ready;}
static unsigned dir_reads,dir_probes,header_reads,fallback_reads;
static bool no_dir,fail_dir;
static uint64_t fallback;
static unsigned edit_opens,marker_writes,write_fault;
static FILE *counted_open(const char *n,const char *mode) {
    if(!strcmp(mode,"r+b")) {
        ++edit_opens;
        if(write_fault==1)return NULL;
    } else {assert(!strcmp(mode,"rb")); header_reads++;}
    return fopen(n,mode);
}
static size_t counted_write(const void *p,size_t size,size_t count,FILE *f) {
    const uint32_t *h=p;
    assert(size*count==512 && ftell(f)==0);
    assert(resume_empty(h,0x01234567u,0x89abcdefu,h[3]));
    if(write_fault==2)return 0;
    ++marker_writes;
    return fwrite(p,size,count,f);
}
typedef struct { char title[20]; uint64_t check_code; bool libdragon; struct {int sharpness;unsigned session;bool patches_enabled;} settings;
    struct {bool disk_conversion,combo_rom_disk_game;} features;} rom_info_t;
typedef struct { const char *storage_prefix; struct {int game_sharpness;} settings;
    struct {bookkeeping_item_t favorite_items[FAVORITES_COUNT],history_items[HISTORY_COUNT];} bookkeeping;
    struct {resume_request_t resume;} load_pending;
    struct {bool back,options,enter,settings,go_fast,go_up,go_down,go_left,go_right;} actions;
} menu_t;
static uint32_t buf[32768/4],ms;
static int opened,closed,writes,launched,cart_type=CART_SC,mib=8,profile=5;
static int get_memory_size(void){return mib<<20;}
static int rom_inspect_options(path_t *p,rom_info_t *r){assert(p&&r);return profile;}
static uint32_t get_ticks_ms(void){return ms;}
static void *view_grid_idle_scratch(void){return buf;}
static uint64_t state_content_id(path_t *p,void *b){assert(p && b);fallback_reads++;return fallback;}
static void rspq_wait(void){}
static void data_cache_hit_writeback(void *p,unsigned n){assert(p && (n==9600 || n==21600 || n==24576));}
static bool nested;
#define TEST_GAME "KART [0123456789ABCDEF]"
#define TEST_SAVE LNR_STATES "/" TEST_GAME
static int f_opendir(DIR *d,const char *path){
    *d=(DIR){0};
    if(!strcmp(path,LNR_STATES)){
        if(!nested)return FR_NO_PATH;
        d->level=1;
    } else if(!strcmp(path,TEST_SAVE)){
        if(!nested)return FR_NO_PATH;
        d->level=2;
    } else if(!strcmp(path,OLD_STATES)){
        dir_probes++;
        if(no_dir)return 1;
    } else {assert(!nested);return FR_NO_PATH;}
    opened++;return FR_OK;
}
static int f_closedir(DIR *d){assert(d);closed++;return FR_OK;}
static unsigned normal_slots,reverse,nested_slots;
static int f_readdir(DIR *d,FILINFO *f){
    dir_reads++;
    if(fail_dir)return 1;
    int i=d->i++;
    *f=(FILINFO){.fsize=RESUME_BYTES};
    if(d->level==1){
        f->fattrib=AM_DIR;
        if(!i)strcpy(f->fname,"~0123456789ABCDEF.tmp");
        if(i==1)strcpy(f->fname,TEST_GAME);
        return 0;
    }
    if(d->level==2 && nested_slots) {
        if((unsigned)i<nested_slots)snprintf(f->fname,64,"0123456789ABCDEF.st%u",(unsigned)i);
        return 0;
    }
    if(d->level==2){
        if(!i)strcpy(f->fname,"0123456789ABCDEF.st0");
        if(i==1)strcpy(f->fname,"FFFFFFFFFFFFFFFF.st1");
        return 0;
    }
    if(normal_slots){
        if((unsigned)i>=normal_slots)return 0;
        snprintf(f->fname,64,"0123456789ABCDEF.st%u",reverse?normal_slots-1-i:(unsigned)i);
        return 0;
    }
    if(i==320)return 0;
    snprintf(f->fname,64,"0123456789ABCDEF.st%d",i);
    if(i==35)f->fattrib=AM_DIR;
    if(i>4 && i<254)f->fname[0]='A';
    return 0;
}
#include "menu/slot_trim.h"
unsigned lnr_trim_current(const char *title,uint64_t id){
    unsigned freed=trim_reserves(title,id);
    assert(freed<=nested_slots);
    nested_slots-=freed;
    return freed;
}
#define fopen counted_open
#define fwrite counted_write
#include "card.inc"
#undef fwrite
#undef fopen
static void sound_play_effect(int code){(void)code;}
static bool show_inspect,inspect_intro;
static int fav_count=1,fav_indices[40]={0},sel_fav,inspect_fav_i_cached,desc_scroll,inspect_desc_last=3;
typedef struct { bool info_loaded; } grid_entry_t;
static grid_entry_t fav_entry_cache[40];
static unsigned flow_passes,rom_reads;
static int scroll_row,total_rows=1,row_first[]={0,15};
static int visible_last_row(void){return scroll_row;}
static int rom_info_load_quick(path_t *p,rom_info_t *info) {
    rom_reads++;
    info->check_code=!strcmp(p,"demo.z64")?0x0123456789abcdefull:0x0123456799abcdefull;
    if(!strcmp(p,"homebrew.z64"))info->check_code=0;
    return ROM_OK;
}
static void rom_info_free_meta(rom_info_t *p){(void)p;}
#include "menu/views/save_badges.inc"
static bool lib_scan_working,splash_active,plain=true;
static float sel_enter_t=1.f;
static unsigned art_cost,art_steps;
static struct {unsigned moving;} art_window;
static bool ss_plain_grid(void){return plain;}
static void maybe_background_load(menu_t *menu){assert(menu);ms+=art_cost;++art_steps;}
static void scheduled(menu_t *menu){
#include "badge_schedule.inc"
}
static bool file_exists(path_t *p){return !!p;}
#define path_get(p) (p)
#define ss_timer_reset(t) ((void)0)
static void inspect_cancel(bool *i){*i=false;}
#define grid_game_exists(m,p) file_exists(p)
static void launch_favorite(menu_t *m,int fi,bool play){assert(m->load_pending.resume.slot && !fi && play);launched++;}
typedef struct {bool c_left,c_right,c_down,c_up,a,b,z,start;} joypad_buttons_t;
static joypad_buttons_t button;
#define JOYPAD_PORT_FOREACH(port) for(int port=0;port<1;port++)
#define joypad_get_buttons_pressed(port) button
static joypad_buttons_t held_buttons;
#define joypad_get_buttons(port) held_buttons
static void card_input(menu_t *menu){
#include "card_input.inc"
}
static bool fail;
static int rom_sharp_save(path_t *p,int pr,int next){
    assert(p && pr==5 && (unsigned)next<3);writes++;return fail;
}
static void card_keys(joypad_buttons_t input){
    button=input;
#include "card_keys.inc"
}
#define KEY(k) card_keys((joypad_buttons_t){.k=1})
#define HIT(k) do { m.actions.k=1;card_input(&m);m.actions.k=0;} while(0)
static void makefile(unsigned n,int type) {
    char name[96];
    snprintf(name,sizeof(name),"sd:/savestates-lnr/0123456789ABCDEF.st%u",n-1);
    FILE *f=fopen(name,"wb");assert(f);
    uint32_t h[1024]={[0]=0x53543634,[1]=2,[2]=type==5?1:3,[3]=type==5?0x7c0000:0x800000,
        [4]=0x80000000,[5]=0x01234567,[6]=0x89abcdef,[7]=0x261223,[17]=0x185400,
        [24]=4096,[25]=0x4000,[26]=4096,[27]=9600,[31]=n};
    if(type==11)h[27]=THUMB_BYTES;
    if(type==13)h[27]=THUMB_V15_BYTES;
    if(type==12)h[27]=THUMB_BYTES+1;
    if(type==1)h[0]=0x53544652;
    if(type==2)h[6]++;
    if(type==6)h[7]++;
    if(type==7)h[26]=0xFFFFFF00;
    if(type==9)h[2]|=slot_pair_record(2);
    h[28]=resume_sum(h);
    if(type==14 || type==15) {h[28]=0;h[100]=type;}
    if(type==8 || type==10) {
        memset(h,0,512);
        h[0]=0x53544652;h[1]=0x01234567;h[2]=0x89abcdef;h[3]=n-1;
        if(type==10)h[120]=1;
    }
    if(type==3)h[400]++;
    assert(fwrite(h,1,sizeof(h),f)==4096);
    uint16_t thumb[4800]={0xabcd};
    if(type==11 || type==13){
        uint8_t ci[THUMB_BYTES]={0xe0};ci[h[27]-1]=3;
        assert(fwrite(ci,1,h[27],f)==h[27]);
    }else assert(fwrite(thumb,1,sizeof(thumb),f)==9600);
    assert(!fflush(f));
    if(type!=4)assert(!ftruncate(fileno(f),RESUME_BYTES));
    assert(!fclose(f));
}
int main(void){
    menu_t m={.storage_prefix="sd:/"};
    rom_info_t r={.check_code=0x0123456789abcdefull,.settings={.sharpness=-1}};
    path_t *p=grid_items[0].primary_path;
    for(int i=1;i<=4;i++)makefile(i,i);
    makefile(5,7);
    for(int mode=0;mode<4;mode++){
        cart_type=mode==1?0:CART_SC;mib=mode==0?4:8;r.settings.patches_enabled=mode==2;
        card_setup(&m,p,&r,(mode==3?64:8)<<20);
        assert(!card_wait&&!cards);
    }
    card_setup(&m,p,&r,8<<20);
    assert(card_wait && !card_step(p));
    ms=119;assert(!card_step(p));ms=120;
    for(int i=0;i<60;i++)card_step(p);
    assert(!cards && !card_wait && opened==1 && closed==1);
    KEY(c_up);assert(!cards&&!desc_scroll);
    KEY(c_right);assert(card_mode==1);
    card_keys((joypad_buttons_t){0});assert(writes==1);
    KEY(c_right);assert(card_mode==2);KEY(c_right);assert(!card_mode);
    KEY(c_left);assert(card_mode==2);
    fail=true;KEY(c_right);assert(card_mode==2 && writes==5);fail=false;
    card_profile=SHARP_4M;KEY(c_left);assert(writes==5);
    KEY(c_down);assert(desc_scroll==1);KEY(c_down);KEY(c_down);KEY(c_down);assert(!desc_scroll);
    makefile(4,0);makefile(256,5);
    card_setup(&m,p,&r,8<<20);ms+=120;show_inspect=true;
    for(int i=0;i<60;i++)card_step(p);
    assert(cards && cards->dir.i==4 && cards->count==1 && cards->slots[0].slot==4 && !cards->thumb);
    inspect_desc_last=0;KEY(c_down);assert(!cards->open&&!desc_scroll);
    KEY(c_up);assert(cards->open && cards->preview && cards->thumb[0]==0xabcd);
    unsigned before_zoom=header_reads;
    assert(cards->thumb_w==80);
    held_buttons.c_left=true;
    HIT(enter);HIT(go_down);HIT(back);HIT(settings);
    assert(cards->zooming && cards->open && !cards->row && !launched);
    held_buttons.c_left=false;HIT(enter);
    assert(!cards->zooming && !launched && before_zoom==header_reads);
    resume_request_t check={0};
    makefile(4,11);assert(card_read(4,&check,true) && cards->thumb_w==128 && cards->thumb[0]==0xf801 && cards->thumb[THUMB_BYTES-1]==0x003f);
    check=(resume_request_t){0};
    makefile(4,13);assert(card_read(4,&check,true) && cards->thumb_w==120 && cards->thumb[0]==0xf801 && cards->thumb[THUMB_V15_BYTES-1]==0x003f);
    check=(resume_request_t){0};
    cards->small=true;
    makefile(4,11);assert(card_read(4,&check,true) && cards->thumb_w==80 && cards->thumb[0]==0xf801);
    cards->small=false;
    check=(resume_request_t){0};
    makefile(4,12);assert(!card_read(4,&check,true));
    makefile(4,0);
    for(int i=0;i<40;i++)card_step(p);
    assert(cards->count==2 && cards->slots[1].slot==256);
    HIT(go_down);assert(cards->row==1 && !cards->preview && !cards->error);
    HIT(back);assert(show_inspect && !cards->open && !launched);
    KEY(c_up);HIT(go_up);makefile(4,6);
    HIT(enter);assert(cards->error && !launched && !m.load_pending.resume.slot);
    HIT(go_down);HIT(enter);
    assert(!show_inspect && launched==1 && m.load_pending.resume.slot==256 && m.load_pending.resume.len==0x7c0000);
    card_clear();assert(opened==closed && !cards && !card_id);
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);
    assert(cards && cards->scanning);card_clear();assert(opened==closed);
    fav_count=30;total_rows=2;
    for(int i=0;i<30;i++) {
        fav_indices[i]=i;
        test_games[i].bookkeeping_type=i==3?2:1;
        test_games[i].primary_path=i%2?"other.z64":"demo.z64";
    }
    assert(!state_filename_slot("0123456789ABCDEF.st01","0123456789ABCDEF.st"));
    assert(!state_filename_slot("0123456789ABCDEF.st256","0123456789ABCDEF.st"));
    assert(!state_filename_slot("0123456789ABCDEF.stx","0123456789ABCDEF.st"));
    /* The exact end-of-frame policy still gives art its normal turn.
       Slow cover, motion, audio pressure and modal views must not add I/O. */
    unsigned old_steps=art_steps,initial_reads=dir_reads;
    allow=false;badge_begin(&m);scheduled(&m);allow=true;
    art_cost=3;scheduled(&m);art_cost=0;
    art_window.moving=3;scheduled(&m);art_window.moving=0;
    sel_enter_t=0.3f;scheduled(&m);sel_enter_t=1;
    show_inspect=true;scheduled(&m);show_inspect=false;
    lib_scan_working=true;scheduled(&m);lib_scan_working=false;
    plain=false;scheduled(&m);
    assert(initial_reads==dir_reads && art_steps==old_steps+7);
    splash_active=true;scheduled(&m);
    assert(dir_reads==initial_reads+1 && art_steps==old_steps+8);
    splash_active=false;plain=true;view_grid_files_changed(&m);
    /* The real directory cursor survives navigation, even while > 300 names
       are incoming. Count actual file calls, not elapsed time on the host. */
    unsigned old_opens=opened;
    cart_type=0;badge_begin(&m);assert(!badges.started);cart_type=CART_SC;
    m.storage_prefix="rom:/";badge_begin(&m);assert(!badges.started);m.storage_prefix="sd:/";
    for(int i=0;i<30;i++)fav_entry_cache[i].info_loaded=true;
    allow=false;
    unsigned reads=dir_reads;
    badge_begin(&m);
    assert(badges.dir && reads==dir_reads && !badges.any);
    allow=true;
    for(int i=0;i<30;i++)
        badge_capture(test_games+i,r.check_code+(i%2?0x10000000:0));
    assert(!test_games[3].save_mark && !badge_saved(test_games[0].save_mark));
    for(int i=0;i<400;i++){
        scroll_row=i%2;flow_passes++;
        unsigned a=dir_reads,b=header_reads;
        scheduled(&m);
        assert(dir_reads-a<=16 && header_reads-b<=1);
        if(i==3)assert(badges.dir && badge_saved(test_games[0].save_mark));
    }
    assert(!badges.dir && opened==closed && (unsigned)opened==old_opens+1 && !rom_reads);
    for(int i=0;i<30;i++)assert(badge_saved(test_games[i].save_mark)==(i%2==0));
    unsigned reads2=dir_reads,headers=header_reads;
    for(int i=0;i<2000;i++){
        if(!(i%50)) { badge_begin(&m);scroll_row^=1;flow_passes++; }
        scheduled(&m);
    }
    assert(opened==closed && (unsigned)opened==old_opens+1 && !rom_reads &&
           reads2==dir_reads && headers==header_reads);
    printf("Badge cold: 30 tiles, 1 directory pass (%u reads with EOF), 0 extra ROM reads. "
           "40 returns / 2000 steps: 0 directory, state or ROM reads.\n",dir_reads-reads);
    /* A cached favorite has no complete ID on first use. Learn once, leading
       with the selection, and remember negatives as well as positives. */
    scroll_row=0;sel_fav=10;flow_passes++;
    for(int i=0;i<15;i++)test_games[i].save_mark=0;
    badge_step();
    assert(rom_reads==1 && badge_saved(test_games[10].save_mark));
    for(int i=0;i<600;i++){
        if(i%20==0)flow_passes++;
        unsigned before=rom_reads;badge_step();assert(rom_reads-before<=1);
    }
    assert(rom_reads==14 && dir_reads==reads2 && header_reads==headers);
    puts("Cold INI: 14 ROMs + 1 disk, selection first, 14 identity reads in 600 steps, no directory or slot rereads.");
    for(int i=0;i<15;i++)assert(badge_saved(test_games[i].save_mark)==(i%2==0));
    test_games[0].primary_path="homebrew.z64";test_games[0].save_mark=0;
    fallback=r.check_code;flow_passes++;badge_step();badge_step();
    assert(!fallback_reads && test_games[0].save_mark==BADGE_CONTENT);
    art_idle=true;badge_step();
    assert(badge_saved(test_games[0].save_mark) && fallback_reads==1);
    test_games[0].primary_path=p;sel_fav=0;
    /* Growth, bit 31 and adversarial filter collisions never alias revisions. */
    unsigned first=badges.count;
    for(unsigned i=0;i<128;i++) {
        uint64_t id=0xFF12345678123456ull+32*i;
        unsigned mark=badge_find(id,true);
        assert(mark==first+i+BADGE_BASE && !badge_saved(mark));
        if((i%3)==1)badges.groups[(mark-BADGE_BASE)/32].hits|=1u<<((mark-BADGE_BASE)%32);
    }
    for(unsigned i=0;i<128;i++) {
        unsigned mark=badge_find(0xFF12345678123456ull+32*i,false);
        assert(mark==first+i+BADGE_BASE && badge_saved(mark)==((i%3)==1));
    }
    m.bookkeeping.favorite_items[99].save_mark=m.bookkeeping.history_items[40].save_mark=3;
    view_grid_files_changed(&m);
    assert(!m.bookkeeping.favorite_items[99].save_mark && !m.bookkeeping.history_items[40].save_mark);
    for(int i=0;i<30;i++)assert(!test_games[i].save_mark);
    /* File mutations close a pending cursor, but ordinary tab changes keep it. */
    makefile(4,1);makefile(256,3);
    ready=false;badge_begin(&m);assert(badges.dir);ready=true;
    view_grid_files_changed(&m);assert(!badges.dir && opened==closed);
    badge_begin(&m);
    for(int i=0;i<400;i++)badge_step();
    assert(!badges.any && !badges.dir && opened==closed);
    makefile(256,0);
    view_grid_files_changed(&m);badge_begin(&m);
    for(int i=0;i<400;i++)badge_step();
    assert(!badges.dir && badges.any && opened==closed && badge_saved(test_games[0].save_mark));
    view_grid_files_changed(&m);
    /* No directory and errors do not become a per-frame retry. */
    unsigned probes=dir_probes;
    no_dir=true;
    for(int i=0;i<300;i++){ badge_begin(&m);badge_step(); }
    assert(dir_probes==probes+1 && !badges.dir && !badges.any);
    no_dir=false;view_grid_files_changed(&m);fail_dir=true;badge_begin(&m);
    assert(!badges.dir && !badges.any && opened==closed);
    fail_dir=false;view_grid_files_changed(&m);

    /* Valid STFRs provide positions, never access to Saves or a badge. */
    normal_slots=2;makefile(1,8);makefile(2,8);
    unsigned before_rom=rom_reads;
    badge_begin(&m);
    for(int i=0;i<100;i++)badge_step();
    assert(!badges.any && !badges.dir && rom_reads==before_rom);
    view_grid_files_changed(&m);
    makefile(1,0);makefile(2,0);
    headers=header_reads;mib=4;
    badge_begin(&m);badge_capture(&test_games[0],r.check_code);
    assert(badge_saved(test_games[0].save_mark) && header_reads-headers==1 && !badges.dir);
    view_grid_files_changed(&m);mib=8;makefile(1,8);makefile(2,8);
    card_setup(&m,p,&r,8<<20);ms+=120;show_inspect=true;
    for(int i=0;i<6;i++)card_step(p);
    assert(!cards && !state_read_header(OLD_STATES,"0123456789ABCDEF.st",r.check_code,1,NULL,false));
    makefile(1,0);reverse=1;
    card_setup(&m,p,&r,8<<20);ms+=120;
    for(int i=0;i<6;i++)card_step(p);
    assert(cards && cards->count==1 && cards->total==2 && !cards->row);
    KEY(c_up);assert(cards->preview);
    card_step(p);assert(!cards->scanning && !cards->incomplete);
    assert(resume_rows(cards->slots,cards->total,true)==6);
    assert(!resume_rows(cards->slots,0,true));
    HIT(go_down);assert(cards->row==1 && !cards->preview && !cards->error);
    HIT(enter);HIT(settings);assert(launched==1 && cards->row==1);
    HIT(go_down);HIT(settings);assert(cards->row==2 && !cards->activate);
    HIT(enter);assert(cards->row==1 && !cards->activate && !cards->error);
    HIT(go_up);HIT(go_up);assert(cards->row==5);
    HIT(enter);HIT(settings);assert(cards->row==5 && launched==1 && !cards->activate);
    HIT(back);assert(!cards->open && !cards->row);card_clear();

    /* An insertion before the focused state keeps its date and preview.
       Completing the scan exposes only one activatable pair. */
    makefile(2,0);
    card_setup(&m,p,&r,8<<20);ms+=120;
    card_step(p);card_step(p);KEY(c_up);assert(cards->slots[0].slot==2 && cards->preview);
    card_step(p);assert(cards->row==1 && cards->slots[1].slot==2 && cards->preview);
    card_step(p);assert(cards->total==2 && cards->count==2 && !cards->queued);
    HIT(go_down);HIT(enter);assert(cards->activate && !cards->row && launched==1);
    HIT(back);assert(!cards->activate);KEY(c_up);
    HIT(go_down);HIT(go_down);HIT(enter);HIT(go_down);HIT(enter);
    assert(launched==2 && m.load_pending.resume.expand_from==2 && m.load_pending.resume.slot==2);
    card_clear();show_inspect=true;
    makefile(2,9);reverse=0;
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);KEY(c_up);
    card_step(p);card_step(p);
    assert(cards->queued==2 && cards->count==2 && !cards->incomplete);
    HIT(go_down);HIT(go_down);HIT(enter);assert(!cards->row && !cards->activate);
    HIT(enter);assert(launched==3 && !m.load_pending.resume.expand_from);card_clear();

    normal_slots=8;show_inspect=true;
    for(int i=3;i<=8;i++)makefile(i,8);
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);KEY(c_up);
    for(int i=0;i<10;i++)card_step(p);
    assert(cards->count==2 && cards->total==8 && cards->queued!=cards->total);
    HIT(go_right);assert(cards->row==6);HIT(go_right);assert(cards->row==9);
    HIT(enter);assert(cards->row==2 && !cards->activate);
    HIT(go_left);assert(!cards->row && cards->preview);card_clear();
    normal_slots=2;makefile(2,10);
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);KEY(c_up);
    card_step(p);card_step(p);assert(cards->total==1 && cards->incomplete);
    HIT(go_down);assert(!cards->row);card_clear();
    assert(opened==closed);
    /* Mixed snapshots: one subdirectory plus the old layout. The card
       must launch from the same folder as the badge, no stale cache. */
    view_grid_files_changed(&m);
    nested=true;reverse=0;normal_slots=1;
    strcpy(r.title,"KART");
    makefile(1,0);
    assert(!mkdir("sd:" LNR_STATES,0700) && !mkdir("sd:" TEST_SAVE,0700));
    assert(!rename("sd:" OLD_STATES "/0123456789ABCDEF.st0","sd:" TEST_SAVE "/0123456789ABCDEF.st0"));
    makefile(1,8);
    headers=header_reads;
    badge_begin(&m);badge_capture(&test_games[0],r.check_code);
    for(int i=0;i<20;i++)badge_step();
    assert(badges.any && !badges.dir && opened==closed && badge_saved(test_games[0].save_mark));
    assert(header_reads==headers+1);
    reads=dir_reads;
    for(int i=0;i<2000;i++){badge_begin(&m);badge_step();}
    assert(dir_reads==reads && header_reads==headers+1);
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);
    assert(cards && cards->count==1 && !strcmp(cards->folder,TEST_SAVE));
    KEY(c_up);assert(cards->preview);card_clear();
    view_grid_files_changed(&m);ready=false;badge_begin(&m);badge_scan();
    assert(badges.child);view_grid_files_changed(&m);assert(opened==closed);
    /* Confirm and cancel on a stable preview. After a successful delete
       the marker must be on the selected file alone. */
    ready=true;show_inspect=true;nested=false;normal_slots=2;sel_fav=inspect_fav_i_cached=0;
    m.load_pending.resume=(resume_request_t){0};
    makefile(1,11);makefile(2,13);
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);KEY(c_up);
    assert(cards && cards->open && cards->scanning);
    HIT(settings);assert(!cards->confirm);
    card_step(p);card_step(p);assert(!cards->scanning);
    held_buttons.start=1;
    HIT(settings);assert(cards->confirm && !cards->armed);
    for(int k=0;k<60;k++)card_input(&m);
    HIT(settings);HIT(enter);HIT(go_down);
    assert(cards->confirm && !cards->armed && !edit_opens && !cards->row);
    held_buttons.start=0;card_input(&m);assert(cards->armed);
    held_buttons.b=1;HIT(enter);held_buttons.b=0;
    assert(!cards->confirm && !edit_opens && cards->count==2);
    HIT(settings);card_input(&m);HIT(back);
    assert(!cards->confirm && cards->open && !edit_opens);
    HIT(settings);card_input(&m);HIT(go_down);assert(cards->row==0);
    makefile(1,6);HIT(enter);
    assert(cards->error && cards->count==2 && !marker_writes && edit_opens==1);
    makefile(1,11);card_preview();assert(!cards->error);
    for(write_fault=1;write_fault<=2;write_fault++){
        HIT(settings);card_input(&m);HIT(settings);
        assert(cards->error && !marker_writes && cards->count==2);
        card_preview();assert(!cards->error);
    }
    write_fault=0;
    makefile(1,14);card_clear();
    card_setup(&m,p,&r,8<<20);ms+=120;card_step(p);card_step(p);KEY(c_up);card_step(p);card_step(p);
    HIT(settings);card_input(&m);makefile(1,15);HIT(settings);
    assert(cards->error && cards->count==2 && !marker_writes);
    makefile(1,14);card_preview();
    HIT(settings);card_input(&m);HIT(enter);
    assert(!cards->error && !cards->confirm && cards->count==1 && cards->total==2 &&
           !cards->slots[0].len && !cards->preview && marker_writes==1 && !m.load_pending.resume.slot);
    HIT(settings);assert(!cards->confirm);
    HIT(go_down);assert(cards->thumb_w==120 && cards->preview);
    HIT(settings);card_input(&m);HIT(settings);
    assert(!cards && !badge_saved(test_games[0].save_mark) && marker_writes==2 && launched==3);
    /* Real cleanup and the shared badge across aliases. Only the high
       state remains after deleting the middle one. The last delete frees
       the excess tail without touching either original low slot. */
    view_grid_files_changed(&m);nested=true;nested_slots=6;
    for(unsigned j=1;j<=6;j++){
        makefile(j,j==3?11:j==6?5:8);
        char src[100],dst[100];
        snprintf(src,sizeof(src),"sd:" OLD_STATES "/0123456789ABCDEF.st%u",j-1);
        snprintf(dst,sizeof(dst),"sd:" TEST_SAVE "/0123456789ABCDEF.st%u",j-1);
        assert(!rename(src,dst));
    }
    badge_begin(&m);for(int i=0;i<32;i++)badge_step();
    badge_capture(&test_games[0],r.check_code);badge_capture(&test_games[2],r.check_code);
    assert(badge_saved(test_games[2].save_mark));
    card_setup(&m,p,&r,8<<20);ms+=120;for(int i=0;i<6;i++)card_step(p);KEY(c_up);
    for(int i=0;i<8;i++)card_step(p);
    assert(cards && cards->preview && cards->row==2 && cards->count==2);
    HIT(settings);card_input(&m);HIT(enter);
    assert(cards->count==1 && cards->total==6 && badge_saved(test_games[2].save_mark));
    HIT(go_down);HIT(go_down);HIT(go_down);
    assert(cards->row==5 && !cards->preview && cards->slots[5].len);
    HIT(settings);card_input(&m);HIT(settings);
    assert(!cards && nested_slots==2 && marker_writes==4 && launched==3);
    assert(!badge_saved(test_games[0].save_mark) && !badge_saved(test_games[2].save_mark));
    assert(!access("sd:" TEST_SAVE "/0123456789ABCDEF.st0",F_OK) &&
           !access("sd:" TEST_SAVE "/0123456789ABCDEF.st1",F_OK) &&
            access("sd:" TEST_SAVE "/0123456789ABCDEF.st2",F_OK) &&
            access("sd:" TEST_SAVE "/0123456789ABCDEF.st5",F_OK));
    assert(opened==closed);view_grid_files_changed(&m);
    puts("External Saves: START, release barrier, A/START confirm, B cancels, legacy change, SD errors, STFR, 6->2, aliases OK.");
    puts("Nested game folder, mixed layout, staging exclusion, preview, both handles and warm index OK.");
    puts("Rows: 2+4, STFR vs junk, stale request, partial scan, focus, manual activation and cancel, pending, page, non-loadable guard OK.");
    puts("Save badge: shared read, slot 256, exact version, duplicates, STFR, corrupt headers, directory closure and 2000 idle frames OK.");
    puts("Game card OK. 4/8 MB, 64 MB gating, delayed scan, 320 entries, slots 4/256, empty/wrong/truncated/bad offset/header, thumb, replacement, B/START, de-blur cycle and write errors.");
}
