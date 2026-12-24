#include "folder_tabs.h"
#define main run_bookkeeping_legacy
#include "bookkeeping_test.c"
#undef main
typedef struct { bool back,enter,settings,go_right,go_left,go_up,go_down; } keys_t;
typedef struct { bookkeeping_t bookkeeping; keys_t actions; struct { bool always_sort_az; } settings; } menu_t;
typedef struct {int special;bool art_attempted;} grid_entry_t;
typedef struct {int unused;} component_boxart_t;
typedef union { int raw; struct { unsigned r:1; }; } joypad_buttons_t;
static joypad_buttons_t held;
#define JOYPAD_PORT_FOREACH(port) for(int port=0;port<1;port++)
#define joypad_get_buttons_held(port) held
#define UNFAV_HOLD_FRAMES 20
#define LIBRARY_ITEMS_MAX 1024
static uint8_t library_mark[LIBRARY_ITEMS_MAX/4];
static grid_entry_t fav_entry_cache[FAVORITES_COUNT];
static component_boxart_t *boxart_cache[FAVORITES_COUNT];
static int grid_tab,sel_fav,prev_sel_fav,move_tick,move_r_held,fav_count,errors,pulses,signatures;
static int xof[FAVORITES_COUNT],wof[FAVORITES_COUNT],row_of[FAVORITES_COUNT];
static int16_t fav_indices[FAVORITES_COUNT];
static float sel_enter_t;
#include "az_nav.h"
static az_index_t grid_az;
static bool move_mode, fav_meta_dirty, az_letter_ready;
static int inspect_fav_i_cached, inspect_logo_fav;
static int move_origin, move_scroll, scroll_row, total_rows, grid_items_cap;
static component_boxart_t covers[FAVORITES_COUNT];
static int visible_last_row(void) {return scroll_row+2;}
static void refresh_grid(menu_t *menu);
static bookkeeping_item_t *grid_items;
#define ui_components_boxart_free(box) ((void)(box))
#define sound_play_effect(s) ((void)0)
#define sound_checkpoint() ((void)0)
#define rumble_favorite() (++pulses)
static struct { int from,to; uint32_t signature; bool valid; } last_move;
static bool flow_dirty;
static uint32_t last_grid_sig;
#define grid_note_signature(m) (++signatures)
#define compute_flow() ((void)0)
#define menu_show_error(m,s) (++errors)
static int nearest_in_row(int r,int x){int i=r*5+x;return i>=0 && i<fav_count?i:-1;}
#include "nav.inc"
static void refresh_grid(menu_t *menu) {
    rebuild_fav_list(menu);
    total_rows=(fav_count+4)/5;
    ensure_visible();
}
static void check_slot(int slot,int id) {
    char name[32];
    snprintf(name,sizeof(name),"game %04d",id);
    assert(strstr(path_get(grid_items[slot].primary_path),name));
    assert(fav_entry_cache[slot].special==id && boxart_cache[slot]==&covers[id]);
    assert(fav_entry_cache[slot].art_attempted==(id%2!=0));
}
static menu_t m;
static bookkeeping_item_t lib[LIBRARY_ITEMS_MAX];
#define KEY(k) do { m.actions=(keys_t){.k=true}; process_navigation(&m); m.actions=(keys_t){0}; } while(0)
int main(void) {
    for(int n=0;n<=8;n++) for(int f=0;f<=FOLDER_TABS_MAX;f++) {
        folder_tabs_t tabs={.count=f,.visible=f};
        for(int i=0;i<f;i++) tabs.order[i]=i+1;
        int files=(n?n+1:2)+f;
        assert(tab_destination(0,-1,n,&tabs)==files && tab_destination(files-1,1,n,&tabs)==files);
        for(int i=0;i<=files;i++){
            int next=tab_destination(i,1,n,&tabs);
            assert(next==(i+1)%(files+1) && tab_destination(next,-1,n,&tabs)==i);
            if(i>=folder_first(n)) {
                int slot=folder_tab_slot(&tabs,n,i);
                assert(slot==(i==files?0:i-folder_first(n)+1));
                assert(folder_tab_index(&tabs,n,slot)==i);
            }
        }
    }
    bookkeeping_init(fav,hist,NULL);
    fixture(fav,"favorite",27);
    bookkeeping_load(&m.bookkeeping);
    grid_items=m.bookkeeping.favorite_items;
    grid_items_cap=FAVORITES_COUNT;
    refresh_grid(&m);
    for(int i=0;i<fav_count;i++){
        xof[i]=i%5; row_of[i]=i/5;
        fav_entry_cache[i].special=i;
        boxart_cache[i]=&covers[i];
        fav_entry_cache[i].art_attempted=i%2;
    }
    /* Leave a failing rename armed to catch even a redundant write. */
    fail_rename=1;
    KEY(back);assert(move_mode && sel_enter_t==1 && !sel_fav);
    for(int i=0;i<55;i++) process_navigation(&m);
    assert(move_mode && signatures==0);
    KEY(back);assert(!move_mode && !sel_fav);
    KEY(back);KEY(enter);KEY(back);KEY(settings);
    assert(!move_mode && !errors && fail_rename==1 && !signatures);

    /* Move across pages in both directions. The original slot order and
       cached identities stay untouched throughout the preview. */
    sel_fav=11;scroll_row=1;
    KEY(back);KEY(go_up);KEY(go_up);KEY(go_right);
    assert(!scroll_row && sel_fav==2 && fav_indices[2]==11);
    KEY(go_down);KEY(go_down);KEY(go_down);KEY(go_down);KEY(go_left);
    assert(scroll_row==2 && sel_fav==21 && fav_indices[21]==11);
    for(int i=0;i<fav_count;i++) check_slot(i,i);
    KEY(back);
    assert(!move_mode && sel_fav==11 && prev_sel_fav==11 && scroll_row==1);
    assert(!signatures && fail_rename==1 && !errors);
    fail_rename=0;
    bookkeeping_load(&m.bookkeeping);
    for(int i=0;i<fav_count;i++) { assert(fav_indices[i]==i); check_slot(i,i); }

    sel_fav=scroll_row=0;
    KEY(back);KEY(go_right);KEY(go_down);assert(sel_fav==6);
    inspect_fav_i_cached=inspect_logo_fav=6;
    az_letter_ready=true;
    KEY(enter);assert(!move_mode && signatures==1 && sel_fav==6);
    assert(inspect_fav_i_cached==-1 && inspect_logo_fav==-1 && !az_letter_ready);
    bookkeeping_load(&m.bookkeeping);
    for(int i=0;i<fav_count;i++) {
        assert(fav_indices[i]==i);
        check_slot(i,i==6 ? 0 : i<6 ? i+1 : i);
    }
    KEY(back);KEY(go_up);KEY(go_left);KEY(settings);
    assert(!move_mode && !sel_fav && signatures==2);
    bookkeeping_load(&m.bookkeeping);
    for(int i=0;i<fav_count;i++) check_slot(i,i);

    /* Cancel an unsuccessful write, then retry a second failure. */
    KEY(back);KEY(go_right);fail_rename=2;KEY(settings);
    assert(move_mode && errors==1 && signatures==2 && fav_indices[1]==0);
    check_slot(0,0);check_slot(1,1);
    KEY(back);assert(!move_mode && !sel_fav && signatures==2);
    bookkeeping_load(&m.bookkeeping);
    check_slot(0,0);check_slot(1,1);
    KEY(back);KEY(go_right);fail_rename=1;KEY(enter);
    assert(move_mode && errors==2 && signatures==2);
    KEY(settings);assert(!move_mode && signatures==3);
    errors=0;
    m.settings.always_sort_az=true;KEY(back);assert(!move_mode);
    m.settings.always_sort_az=false;
    KEY(back);KEY(go_down);held.r=1;
    for(int i=0;i<UNFAV_HOLD_FRAMES+4;i++)process_navigation(&m);
    assert(fav_count==26 && pulses==1 && sel_fav==6);
    held.r=0;KEY(go_down);KEY(back);
    assert(!move_mode && sel_fav==6 && signatures==4);
    bookkeeping_load(&m.bookkeeping);
    for(int i=0;i<fav_count;i++) check_slot(i,i+1);
    grid_items=lib;grid_tab=1;sel_fav=0;fav_count=1;fav_indices[0]=1023;
    bookkeeping_item_t *item=lib+1023;
    item->primary_path=path_create("sd:/Juegos/Prueba $^ Japón.ndd");
    item->secondary_path=path_create("sd:/Juegos/Prueba.z64");
    item->bookkeeping_type=BOOKKEEPING_TYPE_DISK;
    assert(!library_star(&m,1023) && !library_star(&m,-1) && !library_star(&m,1024));
    fail_rename=2;KEY(back);assert(!library_star(&m,1023) && errors==1 && pulses==1);
    assert(favorite_slot(&m,item->primary_path)<0);
    KEY(back);assert(library_star(&m,1023) && pulses==2);
    for(int i=0;i<55;i++) process_navigation(&m);
    assert(library_star(&m,1023) && pulses==2);
    bookkeeping_load(&m.bookkeeping);
    assert(favorite_slot(&m,item->primary_path)==0);
    assert(path_are_match(item->secondary_path,m.bookkeeping.favorite_items[0].secondary_path));
    /* Only the label changes when an item is moved between tabs. The
       RAM reference can travel in either direction and is never in the INI. */
    assert(!m.bookkeeping.favorite_items[0].save_mark);
    m.bookkeeping.favorite_items[0].save_mark=27;
    memset(library_mark,0,sizeof(library_mark));
    assert(library_star(&m,1023) && item->save_mark==27);
    m.bookkeeping.favorite_items[0].save_mark=0;
    memset(library_mark,0,sizeof(library_mark));
    assert(library_star(&m,1023) && m.bookkeeping.favorite_items[0].save_mark==27);
    item->save_mark=m.bookkeeping.favorite_items[0].save_mark=0;
    fail_rename=1;KEY(back);assert(errors==2 && library_star(&m,1023) && favorite_slot(&m,item->primary_path)==0 && pulses==2);
    KEY(back);assert(!library_star(&m,1023) && pulses==3);
    bookkeeping_load(&m.bookkeeping);
    assert(favorite_slot(&m,item->primary_path)<0);
    fail_after=0;KEY(back);fail_after=-1;
    assert(errors==3 && !library_star(&m,1023));
    fixture(fav,"favorite",FAVORITES_COUNT);
    bookkeeping_load(&m.bookkeeping);
    KEY(back);assert(errors==4 && !library_star(&m,1023));
    assert(strstr(path_get(m.bookkeeping.favorite_items[FAVORITES_COUNT-1].primary_path),"game 2047"));
    favorites_write_blocked=true;
    KEY(back);assert(errors==5 && pulses==3);
    path_free(item->primary_path);path_free(item->secondary_path);
    puts("Navigation OK. 0..8 pinned libraries, wrap, B tap and held, B cancel, viewport and caches, A/START place, rollback and retry, A-Z lock, R hold, saved order, disk pairs, add/remove, allocation, full list, protected list and failed SD rename.");
    return 0;
}
