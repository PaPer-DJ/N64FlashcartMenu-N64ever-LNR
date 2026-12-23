/* Host filesystem for favorites, bounded directory walk and actual UI state. */
#include "nav_base.inc"
typedef struct { int step; } DIR;
typedef struct { int fattrib; char fname[64]; } FILINFO;
enum { AM_DIR=16, AM_SYS=4, PICK_FIND=1, PICK_REPORT=2 };
static int f_opendir(DIR *d,const char *path) { d->step=0; return strcmp(path,"relocated/"); }
static int f_closedir(DIR *d) { return 0; }
static int f_readdir(DIR *d,FILINFO *f) {
    *f=(FILINFO){0};
    if(!d->step++) strcpy(f->fname,"A.z64");
    return 0;
}
static bool surprise,temp_order,art_idle;
static int page_slot,jump_letter,picker;
static const char *report;
static uint32_t time_now;
#define get_ticks_ms() (time_now++)
#define UI(a,b) (b)
#define rspq_wait() ((void)0)
#define ui_components_boxart_forget_focus() ((void)0)
#define gm_invalidate_one_art(f,i) ((void)0)
#define current_flow() ((void)0)
#define grid_favorites_signature(m) last_grid_sig
typedef struct { uint16_t idx:15, empty:1; char key[48]; } gm_sort_ent_t;
static struct { gm_sort_ent_t sort[FAVORITES_COUNT]; } grid_work;
static void grid_display_title(int i,char *out,int n) { snprintf(out,n,"%s",path_last_get(grid_items[i].primary_path)); }
#include "picker.inc"
static void reset(int n) {
    grid_items=m.bookkeeping.favorite_items;
    grid_items_cap=FAVORITES_COUNT;fav_count=n;
    for(int i=0;i<n;i++) {fav_indices[i]=i;row_of[i]=i/5;}
    total_rows=(n+4)/5;scroll_row=sel_fav=0;
}
int main(void) {
    bookkeeping_init(fav,hist,NULL);fixture(fav,"favorite",2048);
    bookkeeping_load(&m.bookkeeping);
    reset(2048);
    picker=PICK_FIND;
    strcpy(search.text,"2047");
    while(search.checked<fav_count) find_step(&m);
    assert(search.matches==1 && match_slot(0)==2047 && match_slot(1)<0);
    m.actions.settings=true;find_step(&m);
    assert(sel_fav==2047 && !picker);
    m.actions=(keys_t){0};
    for(int n=1;n<=2048;n+=n<8?1:13) {
        reset(n);
        for(int i=0;i<200;i++) {
            int before=sel_fav;
            roll_game();
            assert(surprise && sel_fav>=0 && sel_fav<n && (n==1 || before!=sel_fav));
        }
    }
    reset(2048);
    for(int i=0;i<2048;i++) fav_indices[i]=2047-i;
    saved_sel=125;saved_scroll=24;
    sort_view(&m);assert(temp_order && sel_fav==0);
    for(int i=0;i<2048;i++) assert(fav_indices[i]==i);
    normal_order(&m);assert(sel_fav==125 && scroll_row==24 && !temp_order);
    put(fav,"[favorite]\n0_primary_path = lost/A.z64\n0_type = 1\n1_primary_path = B.z64\n1_type = 1\n");
    put("B.z64","dummy"); mkdir("relocated",0700);put("relocated/A.z64","dummy");m.storage_prefix="relocated/";
    bookkeeping_load(&m.bookkeeping);reset(2);
    move_origin=0;preview_move(1);assert(place_move(&m) && last_move.valid);
    assert(!strcmp(path_get(grid_items[1].primary_path),"lost/A.z64"));
    fail_rename=2;undo_move(&m);assert(last_move.valid && !strcmp(path_get(grid_items[1].primary_path),"lost/A.z64"));
    undo_move(&m);assert(!last_move.valid && !strcmp(path_get(grid_items[0].primary_path),"lost/A.z64"));
    audit_step(&m);assert(audit.missing && audit.absent==1);
    m.actions.enter=true;audit_step(&m);m.actions.enter=false;
    audit_step(&m);assert(audit.candidate && !strcmp(path_get(audit.candidate),"relocated/A.z64"));
    m.actions.back=true;audit_step(&m);m.actions.back=false;
    assert(!audit.top && !audit.candidate && !strcmp(path_get(grid_items[0].primary_path),"lost/A.z64"));
    audit_step(&m);m.actions.enter=true;audit_step(&m);m.actions.enter=false;audit_step(&m);
    m.actions.enter=true;fail_rename=2;audit_step(&m);
    assert(!audit.fixed && !strcmp(path_get(grid_items[0].primary_path),"lost/A.z64"));
    audit_step(&m);assert(audit.fixed==1);m.actions.enter=false;audit_step(&m);
    assert(!audit_path());audit_clear();
    bookkeeping_load(&m.bookkeeping);
    assert(!strcmp(path_get(grid_items[0].primary_path),"relocated/A.z64"));
    puts("Search through slot 2048, random bounds and repeat suppression, temporary order, undo, missing file search, cancellation, rename failure and verified relocation passed.");
}
