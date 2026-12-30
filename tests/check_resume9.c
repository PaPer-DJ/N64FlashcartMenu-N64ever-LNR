#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include "menu/resume.h"
#include "menu/session.h"
enum {MENU_MODE_GAMES_GRID=3,MENU_MODE_LOAD_ROM=4,CART_SC=1,SC64SS_STATE_IMAGE_LEN_B=0x800000};
typedef char path_t;
typedef struct { path_t *primary_path; } bookkeeping_item_t;
typedef struct { uint64_t check_code; struct {unsigned session;} settings; } rom_info_t;
typedef struct {
    struct { int load_history_id,load_favorite_id,load_return_mode; bool from_grid;
        path_t *library_rom_path,*rom_path;rom_info_t rom_info;resume_request_t resume; } load;
    struct {bool launch_rom,rom_file; resume_request_t resume;} load_pending;
    struct {bool back,options,enter,settings,go_fast,go_up,go_down,go_left,go_right;} actions;
    int next_mode,error_return_mode;
} menu_t;
static int grid_tab,cart_type=CART_SC;
static bool expanded=true,show_inspect;
static bookkeeping_item_t grid_items[]={{"demo.z64"}};
static int sel_fav,inspect_fav_i_cached,fav_indices[]={0},fav_count=1;
static struct {resume_request_t slots[1];unsigned count,row,total,queued;bool error,open,activate,incomplete,scanning,preview,zooming,confirm,armed;} card,*cards=&card;
#define file_exists(p) ((p)!=NULL)
#define path_get(p) (p)
#define path_clone(p) (p)
#define path_free(p) ((void)(p))
#define ss_timer_reset(t) ((void)0)
#define sound_play_effect(s) ((void)0)
#define inspect_cancel(p) ((void)0)
#define launch_origin_mode(m) MENU_MODE_GAMES_GRID
#define menu_show_error(m,e) ((m)->next_mode=-1)
#define is_memory_expanded() expanded
#define JOYPAD_PORT_FOREACH(port) for(int port=0;port<1;port++)
typedef struct {bool c_left,a,b,z,start;} joypad_buttons_t;
#define joypad_get_buttons(port) ((joypad_buttons_t){0})
static void card_clear(void){assert(0);}
static bool card_delete_selected(void){assert(0);return false;}
static void badge_selected(bookkeeping_item_t *it){(void)it;assert(0);}
static bool card_read(unsigned n,resume_request_t *r,bool preview){return n==r->slot&&!preview;}
static void card_preview(void){assert(0);}
#define grid_game_exists(m,p) file_exists(p)
#include "launch.inc"
static void from_picker(menu_t *menu){
#include "picker.inc"
}
static void take(menu_t *menu){
#include "take.inc"
}
static void display(menu_t *menu){
#include "dispatch.inc"
}
static void check(unsigned tab,unsigned n,bool start,unsigned len,bool mismatch) {
    grid_tab=tab;
    menu_t m={.actions={.enter=!start,.settings=start}},*menu=&m;
    show_inspect=true;
    card.open=true;card.count=card.total=1;
    card.slots[0]=(resume_request_t){1,2,0x261223,0x180000,25,len,n,0};
    from_picker(menu);
    if(start){
        assert(card.confirm && !card.armed && show_inspect && !m.load_pending.resume.slot);
        m.actions.settings=false;m.actions.back=true;from_picker(menu);
        assert(!card.confirm && !m.load_pending.resume.slot && show_inspect);
        m.actions.back=false;m.actions.enter=true;from_picker(menu);
    }
    assert(!show_inspect && m.next_mode==MENU_MODE_LOAD_ROM && m.load_pending.resume.slot==n);
    assert(m.load.load_favorite_id==(tab?-1:0) && (!tab||m.load.library_rom_path==grid_items[0].primary_path));
    m.load.rom_path=grid_items[0].primary_path;
    m.load.rom_info.check_code=mismatch?3:UINT64_C(0x100000002);
    take(menu);
    assert(m.load.resume.slot==n && !m.load_pending.resume.slot);
    display(menu);
    if(mismatch || !expanded || cart_type!=CART_SC){
        assert(m.next_mode==-1&&!m.load_pending.rom_file&&!m.load_pending.launch_rom);return;
    }
    assert(m.load_pending.rom_file && !m.load_pending.launch_rom);
    assert(m.load.rom_info.settings.session==(unsigned)(SX_STATES|(len==0x7c0000?SX_SLOW:0)));
    bool borrowed=!(m.load.rom_info.settings.session&SX_SLOW);
    uint32_t cfg[48]={0},resume=0,N=256,flags=0;
    for(int i=0;i<256;i++){
        uint32_t head[128]={0x53543634u,2,i?1u:5u,(unsigned)i+1==n?len:0x800000u,0x80000000u,
            1,2,0x261223,[17]=0x180000,[24]=4096,[25]=0x4000,[28]=25,[31]=i+1};
#include "select.inc"
    }
#include "commit.inc"
    assert(cfg[46]==n && (cfg[27]&0x100) && !!(cfg[27]&0x02000000)==(n!=1));
    m.load_pending.rom_file=false;
    launch_favorite(menu,0,true); take(menu); display(menu);
    assert(!m.load.resume.slot && m.load_pending.rom_file);
    m.load_pending.rom_file=false;
    launch_favorite(menu,0,false); take(menu); display(menu);
    assert(!m.load.resume.slot && !m.load_pending.rom_file && !m.load_pending.launch_rom);
}
int main(void){
    for(int tab=0;tab<3;tab++)for(int s=0;s<2;s++) {
        check(tab,4,s,0x800000,false); check(tab,256,s,0x7c0000,false);
        check(tab,1,s,0x800000,false); check(tab,4,s,0x800000,true);
        expanded=false; check(tab,4,s,0x800000,false); expanded=true;
        cart_type=0;check(tab,4,s,0x800000,false); cart_type=CART_SC;
    }
    puts("ROM handoff OK: picker -> favorite/library -> loader -> session cfg. A to load, START/B cancel, slots 1/4/256, 4 MB, incompatible cart, wrong ROM, replay and normal boots.");
}
