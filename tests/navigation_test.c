#define main run_bookkeeping_legacy
#include "bookkeeping_test.c"
#undef main
typedef struct { bool back,enter,settings,go_right,go_left,go_up,go_down; } keys_t;
typedef struct { bookkeeping_t bookkeeping; keys_t actions; struct { bool always_sort_az; } settings; } menu_t;
typedef struct {int special;} grid_entry_t;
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
static bool boxart_cache_attempted[FAVORITES_COUNT];
static int grid_tab,sel_fav,prev_sel_fav,move_tick,move_r_held,fav_count,errors,pulses,signatures;
static int xof[FAVORITES_COUNT],wof[FAVORITES_COUNT],row_of[FAVORITES_COUNT],fav_indices[FAVORITES_COUNT];
static float sel_enter_t;
static bool move_mode;
static bookkeeping_item_t *grid_items;
#define ui_components_boxart_free(box) ((void)(box))
#define sound_play_effect(s) ((void)0)
#define sound_checkpoint() ((void)0)
#define rumble_favorite() (++pulses)
#define refresh_grid(m) (--fav_count)
#define grid_note_signature(m) (++signatures)
#define compute_flow() ((void)0)
#define ensure_visible() ((void)0)
#define menu_show_error(m,s) (++errors)
static int nearest_in_row(int r,int x){int i=r*5+x;return i>=0 && i<fav_count?i:-1;}
#include "nav.inc"
static menu_t m;
static bookkeeping_item_t lib[LIBRARY_ITEMS_MAX];
#define KEY(k) do { m.actions=(keys_t){.k=true}; process_navigation(&m); m.actions=(keys_t){0}; } while(0)
int main(void) {
    for(int n=0;n<=8;n++){
        assert(tab_destination(0,-1,n)==n+2 && tab_destination(n+1,1,n)==n+2);
        for(int i=0;i<n+3;i++){
            int next=tab_destination(i,1,n);
            assert(next==(i+1)%(n+3) && tab_destination(next,-1,n)==i);
        }
    }
    bookkeeping_init(fav,hist,NULL);
    fixture(fav,"favorite",12);
    bookkeeping_load(&m.bookkeeping);
    grid_items=m.bookkeeping.favorite_items;
    fav_count=12;
    for(int i=0;i<fav_count;i++){
        fav_indices[i]=i; xof[i]=i%5; row_of[i]=i/5;
        fav_entry_cache[i].special=i;
    }
    KEY(back);assert(move_mode && sel_enter_t==1 && !sel_fav);
    for(int i=0;i<55;i++) process_navigation(&m);
    assert(move_mode && signatures==0);
    KEY(go_right);KEY(go_down);assert(sel_fav==6);
    KEY(back);assert(!move_mode && signatures==1 && !fav_entry_cache[6].special);
    bookkeeping_load(&m.bookkeeping);
    assert(strstr(path_get(grid_items[6].primary_path),"game 0000"));
    KEY(back);KEY(go_up);KEY(go_left);KEY(enter);assert(!move_mode && !sel_fav && signatures==2);
    KEY(back);KEY(go_right);fail_rename=2;KEY(settings);
    assert(move_mode && errors==1 && signatures==2);
    KEY(settings);assert(!move_mode && signatures==3);
    m.settings.always_sort_az=true;KEY(back);assert(!move_mode);
    m.settings.always_sort_az=false;
    KEY(back);held.r=1;
    for(int i=0;i<UNFAV_HOLD_FRAMES+4;i++)process_navigation(&m);
    assert(fav_count==11 && pulses==1);
    held.r=0;KEY(back);assert(!move_mode);
    grid_items=lib;grid_tab=1;sel_fav=0;fav_count=1;fav_indices[0]=1023;
    bookkeeping_item_t *item=lib+1023;
    item->primary_path=path_create("sd:/Juegos/Prueba $^ Japón.ndd");
    item->secondary_path=path_create("sd:/Juegos/Prueba.z64");
    item->bookkeeping_type=BOOKKEEPING_TYPE_DISK;
    assert(!library_star(&m,1023) && !library_star(&m,-1) && !library_star(&m,1024));
    fail_rename=2;KEY(back);assert(!library_star(&m,1023) && errors==2 && pulses==1);
    assert(favorite_slot(&m,item->primary_path)<0);
    KEY(back);assert(library_star(&m,1023) && pulses==2);
    for(int i=0;i<55;i++) process_navigation(&m);
    assert(library_star(&m,1023) && pulses==2);
    bookkeeping_load(&m.bookkeeping);
    assert(favorite_slot(&m,item->primary_path)==0);
    assert(path_are_match(item->secondary_path,m.bookkeeping.favorite_items[0].secondary_path));
    fail_rename=1;KEY(back);assert(errors==3 && library_star(&m,1023) && favorite_slot(&m,item->primary_path)==0 && pulses==2);
    KEY(back);assert(!library_star(&m,1023) && pulses==3);
    bookkeeping_load(&m.bookkeeping);
    assert(favorite_slot(&m,item->primary_path)<0);
    fail_after=0;KEY(back);fail_after=-1;
    assert(errors==4 && !library_star(&m,1023));
    fixture(fav,"favorite",FAVORITES_COUNT);
    bookkeeping_load(&m.bookkeeping);
    KEY(back);assert(errors==5 && !library_star(&m,1023));
    assert(strstr(path_get(m.bookkeeping.favorite_items[FAVORITES_COUNT-1].primary_path),"game 2047"));
    favorites_write_blocked=true;
    KEY(back);assert(errors==6 && pulses==3);
    path_free(item->primary_path);path_free(item->secondary_path);
    puts("Navigation OK. 0..8 pinned libraries, wrap, B tap and held, A/B/START place, A-Z lock, R hold, saved order, disk pairs, add/remove, allocation, full list, protected list and failed SD rename.");
    return 0;
}
