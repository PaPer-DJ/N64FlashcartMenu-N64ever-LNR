#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "ui_components/constants.h"
#include "game_metadata.h"
#include "game_metadata_db.h"
#include "game_special.h"
#include "matches.inc"
#define attach_details(m,r) ((void)0)

int ui_margin_x=16,ui_margin_y=12,ui_offset_x,ui_offset_y;
#define LIBRARY_ITEMS_MAX 1024
#define FAVORITES_COUNT 2048
static int scroll_row, fav_count, total_rows, grid_tab, sel_fav, orientation;
static int row_of[2048],xof[2048],wof[2048],hof[2048],row_first[2048],row_h[2048],fav_indices[2048];
static bool temp_order,grid_sq,grid_large,grid_caption_favs,library_az,az_letter_ready;
static int grid_items_cap=2048, page_slot=-1,page_offset,page_center,page_top,jump_selection;
static char jump_letter;
static uint32_t jump_tick,fake_ms;
static int caption_box_h(int n){return n*18+2;}
static bool fav_is_portrait(int i){return orientation==1 || (orientation==2 && (i+grid_tab)%3==0);}
typedef struct { path_t *primary_path; char game_code[5],sort_initial; } bookkeeping_item_t;
static bookkeeping_item_t grid_items[2048];
typedef struct { bool info_loaded; int special; char game_code[5]; } grid_entry_t;
static grid_entry_t fav_entry_cache[2048];
typedef struct {
    int mode;
    struct { bool always_sort_az; } settings;
    struct { bool go_fast,go_left,go_right,go_up,go_down; } actions;
} menu_t;
#include "az_nav.h"
static az_index_t grid_az;
#define sound_checkpoint() ((void)0)
#define MENU_MODE_BROWSER 6
#define view_browser_paging() 1
enum { MENU_MODE_GAMES_GRID=5,JOYPAD_2D_DPAD=1,JOYPAD_2D_STICK=2,JOYPAD_2D_C=4 };
typedef enum { JOYPAD_8WAY_NONE,JOYPAD_8WAY_RIGHT,JOYPAD_8WAY_UP_RIGHT,JOYPAD_8WAY_UP,
    JOYPAD_8WAY_UP_LEFT,JOYPAD_8WAY_LEFT,JOYPAD_8WAY_DOWN_LEFT,JOYPAD_8WAY_DOWN,JOYPAD_8WAY_DOWN_RIGHT } joypad_8way_t;
static joypad_8way_t dir;
#define JOYPAD_PORT_FOREACH(i) for(int i=0;i<4;i++)
#define joypad_get_direction(i,t) ((t)==JOYPAD_2D_C?dir:JOYPAD_8WAY_NONE)
#define view_grid_paging() 1
#define get_ticks_ms() fake_ms
#define rumble_input(i) ((void)0)
#include "market.h"
#include "page.inc"

static void pages(void) {
    unsigned checks=0;
    for(int count=1;count<2049;count+=count<48?1:97)
    for(int style=0;style<8;style++)
    for(orientation=0;orientation<3;orientation++)
    for(int m=0;m<3;m++) {
        ui_margin_x=(int[]){8,16,32}[m];ui_margin_y=(int[]){6,12,24}[m];
        grid_large=style&4; grid_sq=style&2;grid_caption_favs=style&1;
        fav_count=count;
        compute_flow();
        for(int start=0;start<15 && start<count;start++){
            scroll_row=0;sel_fav=start;page_slot=-1;ensure_visible();
            for(int d=1;d>=-1;d-=2) {
                for(int k=0;k<total_rows+2;k++){
                    int old=sel_fav,last=visible_last_row(),top=scroll_row;
                    page_jump(d);
                    assert(sel_fav>=0 && sel_fav<fav_count);
                    int row=row_of[sel_fav];
                    assert(row>=scroll_row && row<=visible_last_row());
                    assert(d>0?sel_fav>=old:sel_fav<=old);
                    if(!grid_large && d>0 && last+1<total_rows && old+15<count && old/5+3<(count/5)){
                        assert(scroll_row==top+3 && sel_fav==old+15);
                    }
                    ++checks;
                    if(old==sel_fav) break;
                }
                assert(row_of[sel_fav]==(d>0?total_rows-1:0));
            }
        }
    }
    grid_large=grid_sq=grid_caption_favs=false;
    fav_count=31;sel_fav=6;scroll_row=0;page_slot=-1;compute_flow();
    page_jump(1); assert(sel_fav==21 && scroll_row==3);
    page_jump(1); assert(sel_fav==30 && scroll_row==6);
    page_jump(1); assert(sel_fav==30);
    page_jump(-1);assert(sel_fav==21 && scroll_row==3);
    page_jump(-1);assert(sel_fav==6 && !scroll_row);
    menu_t m={0};
    grid_tab=1; library_az=false; jump_group(&m,1);assert(sel_fav==30 && scroll_row==4);
    jump_group(&m,-1);assert(!sel_fav && !scroll_row);
    printf("%u C page steps: mixed, JP, 3 CRT margins, normal/large, short last page and both ends OK.\n",checks);
}
static void titles(void) {
    char *files[]={"007.z64","Banjo.z64","Blast Corps.z64","Mario (USA).z64","Mario [Hack].z64","Yoshi.z64"};
    menu_t m={0};
    grid_tab=1;fav_count=6;sel_fav=scroll_row=0;compute_flow();
    for(int i=0;i<6;i++) {fav_indices[i]=i;grid_items[i].primary_path=path_init("sd:/",files[i]);}
    library_az=library_letters();
    assert(library_az && letter_mode(&m));
    jump_group(&m,1); assert(sel_fav==1 && jump_letter=='B');
    jump_group(&m,1); assert(sel_fav==3 && jump_letter=='M');
    sel_fav=4;jump_group(&m,-1);assert(sel_fav==1 && jump_letter=='B');
    jump_group(&m,-1);jump_group(&m,-1);assert(sel_fav==0);
    fav_indices[1]=5;fav_indices[5]=1;assert(library_letters());
    assert(fav_indices[0]==0 && fav_indices[1]==2 && fav_indices[2]==1 && fav_indices[5]==5);
    fav_indices[2]=2;
    fav_indices[1]=1;fav_indices[5]=5;
    grid_tab=0; m.settings.always_sort_az=true;
    for(int i=0;i<3;i++) jump_group(&m,1);
    assert(sel_fav==5 && jump_selection==5 && jump_letter=='Y');
    m.settings.always_sort_az=false;az_letter_ready=true;assert(letter_mode(&m));
    az_letter_ready=false;assert(letter_mode(&m));
    jump_group(&m,1); assert(sel_fav==5);
    char out[128];
    strcpy(grid_items[3].game_code,"NSME");
    grid_display_title(3,out,sizeof(out));assert(!strcmp(out,"Super Mario 64"));
    assert(!strcmp(path_last_get(grid_items[3].primary_path),files[3]));
    grid_items[3].sort_initial=0;
    assert(az_initial(&m,3)=='S');
    strcpy(grid_items[3].game_code,"XYZE");
    grid_display_title(3,out,sizeof(out));assert(!strcmp(out,"Mario"));
    grid_display_title(4,out,sizeof(out));assert(!strcmp(out,"Mario [Hack]"));
    fav_entry_cache[3].info_loaded=true;
    fav_entry_cache[3].special=game_special_match("Master Quest.z64");
    grid_display_title(3,out,sizeof(out));assert(strstr(out,"Master Quest"));
    for(int i=0;i<6;i++)path_free(grid_items[i].primary_path);
    puts("Group jumps, sparse letters, mixed-order libraries, manual favorites, official, fallback, edition and raw names OK.");
}
static void library_romset(void) {
    menu_t m={0};grid_tab=2;fav_count=LIBRARY_ITEMS_MAX;sel_fav=scroll_row=0;
    memset(grid_items,0,sizeof(grid_items));
    char filename[80],letters[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ#";
    for(int i=0;i<fav_count;i++){
        fav_indices[i]=i;
        char c=letters[(i*29+19)%37];
        snprintf(filename,sizeof(filename),"/pack/%d/%c game %04d.z64",i%8,c,i);
        if(c=='#')strcpy(filename,"/pack/sub/---");
        grid_items[i].primary_path=path_init("sd:/",filename);
    }
    grid_az.ready=false;
    assert((library_az=library_letters()) && letter_mode(&m));
    bool seen[LIBRARY_ITEMS_MAX]={0};
    int last=-1,previous=-1,first[37];
    for(int i=0;i<fav_count;i++) {
        int id=fav_indices[i];assert(id>=0 && id<fav_count && !seen[id]);seen[id]=true;
        int n=(id*29+19)%37;
        assert(n>=last && (n!=last || id>previous));
        if(n!=last)first[n]=i;
        last=n;previous=id;
        assert(grid_items[id].sort_initial==letters[n]);
    }
    assert(library_letters());
    for(int i=0;i<fav_count;i++){
        sel_fav=i;int n=az_order(az_initial(&m,i));
        assert(az_jump(&m,1)==(n==36?i:first[n+1]));
        assert(az_jump(&m,-1)==(n==0?i:first[n-1]));
    }
    for(int view=-1;view<=0;view++){
        grid_tab=view;library_az=library_letters();grid_az.ready=false;
        assert(!library_az && letter_mode(&m));
        /* Preserve manual and chronological order while jumping to the
           first occurrence of the adjacent letter in the alphabet. */
        for(int i=0;i<fav_count;i++){
            fav_indices[i]=i;
            grid_items[i].sort_initial=0;
        }
        for(int i=0;i<fav_count;i++){
            sel_fav=i;int n=(i*29+19)%37;
            for(int d=-1;d<=1;d+=2){
                int t=az_jump(&m,d);
                if(n+d<0 || n+d==37)assert(t==i);
                else assert(t<37 && (t*29+19)%37==n+d);
            }
            assert(fav_indices[i]==i);
        }
    }
    puts("A/Z manual favorites and chronological history: 4096 jumps, order preserved.");
    uint32_t t0=UINT32_MAX-200;
    assert(az_wait('A',1,1,t0+499,t0));
    assert(!az_wait('A',1,1,t0+500,t0) && !az_wait(0,1,1,t0,t0) && !az_wait('C',1,2,t0,t0));
    for(int i=0;i<fav_count;i++)path_free(grid_items[i].primary_path);
    puts("A/Z: 1024 mixed slots, 8 subfolders, all 37 groups, stable order, 2048 library jumps OK.");
}
static void repeat(void) {
    menu_t m={.mode=MENU_MODE_GAMES_GRID};
    fake_ms=UINT32_MAX-200;dir=JOYPAD_8WAY_DOWN;
    int hits=0;
    for(int k=0;k<=2400;k++,fake_ms++) {
        memset(&m.actions,0,sizeof m.actions); actions_update_direction(&m);
        if(m.actions.go_down) {
            assert(k==(hits==0?0:hits<6?370+190*(hits-1):hits<13?1255+125*(hits-6):2095+90*(hits-13)));
            hits++;
        }
    }
    assert(hits==17);
    memset(&m.actions,0,sizeof m.actions);dir=JOYPAD_8WAY_UP;
    actions_update_direction(&m);assert(m.actions.go_up);
    puts("C tap, accelerated hold, direction reversal and tick wrap OK.");
}
static void paks(void) {
    rom_info_t g=header_info("NGEE",0,0);
    assert(g.features.known && g.features.rumble_pak && !g.features.controller_pak);
    assert(header_info("NDOE",0,0).features.expansion_pak==EXPANSION_PAK_REQUIRED);
    assert(header_info("NZSE",0,0).features.expansion_pak==EXPANSION_PAK_REQUIRED);
    assert(header_info("NPDE",0,0).features.expansion_pak==EXPANSION_PAK_RECOMMENDED);
    assert(header_info("NPDJ",0,0).features.expansion_pak==EXPANSION_PAK_REQUIRED);
    assert(header_info("NPDE",0,0).features.controller_pak);
    assert(!header_info("NSMJ",0,0).features.rumble_pak && header_info("NSMJ",3,0).features.rumble_pak);
    assert(!header_info("XYZE",0,0).features.known && !header_info("NEDE",0,0).features.known);
    assert(header_info("XYZE",0,0x0DD4ABABB5A2A91EULL).features.expansion_pak==EXPANSION_PAK_REQUIRED);
    printf("%zu ROM records: supported/unsupported, ID, version, region, header check, unknown and homebrew OK.\n",sizeof database/sizeof *database-1);
}
int main(void) {
    pages(); titles(); library_romset(); repeat(); paks(); return 0;
}
