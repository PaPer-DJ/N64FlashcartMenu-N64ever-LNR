/* Host model using the actual loader, exact ROM path, scheduler, draw and
   release functions. Mock only hardware, file redirection and heap limits. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "cover_cache.h"
#define DISPLAY_WIDTH 640
#define DISPLAY_HEIGHT 480
#define FAVORITES_COUNT 2048
#define BOOKKEEPING_TYPE_EMPTY 0
#define DFS_BOXART_DIRECTORY "rom:/boxart"
#define debugf(...) ((void)0)
typedef struct { int bookkeeping_type; char game_code[5]; } bookkeeping_item_t;
typedef struct {
    struct { bool screensaver_favorites_only; } settings;
    struct { bookkeeping_item_t favorite_items[FAVORITES_COUNT]; } bookkeeping;
} menu_t;
typedef struct { void *buffer; int width, height; char type; } surface_t;
typedef surface_t sprite_t;
typedef enum { IMAGE_BOXART_3D=2, IMAGE_GAMEPAK_3D=9 } file_image_type_t;
typedef struct { float scale_x,scale_y; } rdpq_blitparms_t;
enum { FMT_RGBA16=2, FILTER_BILINEAR=1 };
static menu_t menu;
static struct { cover_work_t draw; } grid_work;
static bool compact, refuse_guard, fail_read, fail_index;
static int capacity, live, loads, total_loads, waits, focus_invalid, renders[3], alloc_attempts;
static uint64_t now_ms, ss_next_load_ms;
static uint32_t ss_rng=1;
static bool ss_active, favorites_cache_parked;
static int ss_timer, ss_manual_port=-1, ss_saved_sel=-1, ss_saved_scroll;
static int sel_fav, scroll_row, total_rows=120, fav_count=100;
static int fav_indices[FAVORITES_COUNT], row_of[FAVORITES_COUNT];
static struct {uint32_t art_last_visible;bool art_attempted;} fav_entry_cache[FAVORITES_COUNT];
typedef struct { bool loading; int image; } component_boxart_t;
static component_boxart_t *boxart_cache[FAVORITES_COUNT];
static const char *test_data;
static int entries;
static cover_work_t *grid_decoder(void) { return compact ? &grid_work.draw : NULL; }
static void rspq_wait(void) { ++waits; }
static void ui_components_boxart_forget_focus(void) { ++focus_invalid; }
static int get_ticks(void) { return 1441; }
static uint64_t get_ticks_ms(void) { return now_ms; }
static void ss_timer_reset(int *p) { *p=0; }
static void gm_free_inspect_boxart(void) {}
static int visible_last_row(void) { return scroll_row+2; }
static bool art_can_fit(void) { return true; }
static void ensure_visible(void) {}
static void ui_components_boxart_free(component_boxart_t *p) { free(p); }
static void view_grid_release_boxart(void) {
    for(int i=0;i<FAVORITES_COUNT;i++) {free(boxart_cache[i]);boxart_cache[i]=NULL;}
}
static FILE *open_rom(const char *p,const char *mode) {
    assert(!strcmp(p,"rom:/screensaver.idx") && !strcmp(mode,"rb"));
    if(test_data) return fmemopen((void*)test_data,strlen(test_data),"rb");
    return fopen("filesystem/screensaver.idx","rb");
}
static void *limit_malloc(size_t n) {
    if(n==48*1024 || n==128*1024) {if(refuse_guard) return NULL;}
    else if(fail_index) return NULL;
    return malloc(n);
}
static void *limit_memalign(unsigned a,size_t n) {
    assert(a==64 && n==sizeof(cover_scratch_t));
    ++alloc_attempts;
    if(live>=capacity) return NULL;
    ++live;
    return aligned_alloc(a,n);
}
static unsigned char *owned[18];
static void *watch_memalign(unsigned a,size_t n) {
    void *p=limit_memalign(a,n);
    if(p){assert(entries<18);owned[entries++]=p;}
    return p;
}
static void watch_free(void *p) {
    if(p)for(int i=0;i<entries;i++)if(p==owned[i]) {--live; owned[i]=NULL;break;}
    free(p);
}
static const char *dfs_type_name(file_image_type_t t) {
    assert(t==IMAGE_BOXART_3D || t==IMAGE_GAMEPAK_3D);
    return t==IMAGE_BOXART_3D?"box3d":"cart3d";
}
static sprite_t *ui_components_try_sprite_into(const char *path,void *buf,int bytes) {
    static sprite_t sprite;
    assert(++loads==1 && bytes==COVER_WORK_BYTES);
    ++total_loads;
    if(fail_read) {fail_read=false; return NULL;}
    assert(!strncmp(path,"rom:/boxart/",12));
    const char *name=path+16;
    bool cart=!strcmp(name,"/cart3d.sprite");
    assert(cart || !strcmp(name,"/box3d.sprite"));
    assert(strlen(path)>=24);
    if(!test_data) {
        char file[128]; snprintf(file,sizeof(file),"filesystem/%s",path+5);
        assert(access(file,R_OK)==0);
    }
    assert(((uintptr_t)buf&63)==0);
    memset(buf,cart?'4':'2',bytes);
    sprite=(sprite_t){buf,cart?140:158,cart?112:130,cart?'4':'2'};
    return &sprite;
}
static surface_t sprite_get_pixels(sprite_t *s) { return *s; }
static int surface_get_format(surface_t *s) { (void)s; return FMT_RGBA16; }
static void rdpq_set_scissor(int x,int y,int w,int h) { assert(!x && w==640 && ((y==4 && h==476) || (!y && h==480))); }
static void rdpq_mode_push(void) {}
static void rdpq_set_mode_standard(void) {}
static void rdpq_mode_filter(int mode) { assert(mode==FILTER_BILINEAR); }
static void rdpq_mode_alphacompare(int a) { assert(a==128); }
static void rdpq_mode_pop(void) {}
static unsigned fractional;
static void rdpq_tex_blit(const surface_t *src,float x,int y,rdpq_blitparms_t *p) {
    if((float)(int)x!=x) fractional++;
    assert(x<640 && x>-148 && y>=0 && y<480);
    assert(p->scale_x==p->scale_y && p->scale_x>0);
    int row=y/160;
    assert(src->type==(row==1?'4':'2') && *(char*)src->buffer==src->type);
    ++renders[row];
}
#include "baked.inc"
#define malloc limit_malloc
#define memalign watch_memalign
#define fopen open_rom
#define free watch_free
#include "marquee.inc"
#undef free
#undef malloc
#undef memalign
#undef fopen

static int frames;
static void frame(int expect) {
    ++frames;
    now_ms+=17;
    loads=0; memset(renders,0,sizeof(renders));
    ss_step(&menu);
    draw_screensaver(&menu);
    if(expect<0) return;
    for(int r=0;r<3;r++) {
        bool visible=(expect & (1<<r))!=0;
        assert(visible ? renders[r]>=4 && renders[r]<=6 : !renders[r]);
        for(int c=0;c<SS_COLS;c++) {
            ss_picture_t *pic=ss_cells[r][c];
            if(!visible){assert(!pic); continue;}
            assert(pic && pic->art && pic->art->type==(r==1?SS_CART:SS_BOX));
            assert(pic->image.buffer==pic->storage->bytes);
        }
    }
}
static void close_saver(void) {
    ss_deactivate(); ss_free_resources();
    assert(!ss_active && !live && !ss_pool_count && !ss_index && ss_manual_port==-1);
    assert(!ss_next_load_ms && !ss_timer);
    entries=0;
}
int main(void) {
    for(int i=0;i<fav_count;i++){fav_indices[i]=i;row_of[i]=i/5;}
    for(int m=0;m<2;m++)for(int cap=0;cap<=16;cap++) {
        compact=m; capacity=cap; alloc_attempts=0;
        sel_fav=17; scroll_row=2; favorites_cache_parked=cap%2;
        for(int i=0;i<48;i++) {
            boxart_cache[i]=calloc(1,sizeof(component_boxart_t));
            boxart_cache[i]->image=1; fav_entry_cache[i].art_last_visible=7;
        }
        assert(ss_activate(&menu,1) && ss_active && ss_manual_port==1);
        assert(ss_activate(&menu,3) && ss_manual_port==1);
        assert(ss_index_count==1151 && ss_box_count==722 && ss_pool_count==2+cap);
        int retained=0;
        for(int i=0;i<48;i++) retained+=!!boxart_cache[i];
        assert(compact ? retained==0 : retained+ss_pool_count<=48);
        if(!cap){
            /* 5 s at three frame rates, including a 32-bit tick rollover. */
            for(int hz=30;hz<=60;hz+=hz==30?20:10){
                const uint64_t base=UINT32_MAX-500u;
                ss_last_ms=(uint32_t)base;
                ss_off[0]=0;
                for(int f=1;f<=hz*5;f++){
                    now_ms=base+(uint64_t)f*1000u/hz;
                    loads=0;ss_step(&menu);
                }
                assert(ss_off[0]>89.98f && ss_off[0]<90.02f);
            }
            now_ms+=2000;loads=0;ss_step(&menu);
            assert(ss_off[0]>91.77f && ss_off[0]<91.83f);
            puts("Marquee: 90 px in 5 s at 30, 50 and 60 fps, wrap and stall clamp OK.");
            for(int i=0;i<SS_ROWS;i++)ss_off[i]=(float)i*SS_CELL_W/SS_ROWS;
        }
        int attempts=alloc_attempts;
        for(int t=0;t<SS_MAX_TILES;t++) frame(-1);
        for(int i=0;i<ss_pool_count;i++)for(int j=0;j<i;j++)
            assert(ss_pool[i].art!=ss_pool[j].art && ss_pool[i].storage!=ss_pool[j].storage);
        int before=total_loads;
        for(int t=0;t<6000;t++) frame(7);
        if(cap>=7)assert(total_loads>before);
        if(cap==16)assert(total_loads-before>=33);
        assert(alloc_attempts==attempts && attempts<=16);
        sel_fav=0; scroll_row=0;
        close_saver(); assert(sel_fav==17 && scroll_row==2);
        view_grid_release_boxart();
    }
    test_data="SS01ABCE0ABCE1ABCE2ABCE3ABCE4ABCE5XYZJ2XYZJ4";
    assert(fractional==0); /* beta.7 rasterization: integral x at every blit */
    menu.settings.screensaver_favorites_only=true;
    menu.bookkeeping.favorite_items[2047]=(bookkeeping_item_t){1,"abcP"};
    assert(ss_activate(&menu,-1) && ss_box_count==1 && ss_index_count==2 && ss_pool_count==2);
    frame(-1);frame(7);
    for(int i=0;i<2;i++)assert(!memcmp(ss_pool[i].art->code,"ABCE",4));
    for(int t=0;t<2200;t++){frame(7);assert(!loads);}
    close_saver();
    test_data="SS01ABCE2ABCE1XYZJ4";
    assert(ss_activate(&menu,-1));frame(5);close_saver();
    test_data="SS01ABCE4ABCE0XYZJ2";
    assert(ss_activate(&menu,-1));frame(2);close_saver();
    test_data="SS01ABCE1ABCE0ABCE5ABCE3XYZJ4";
    assert(!ss_activate(&menu,-1));assert(!ss_active && !ss_index);
    memset(&menu,0,sizeof(menu));
    test_data=NULL; refuse_guard=true;
    assert(ss_activate(&menu,-1) && ss_pool_count==2);
    fail_read=true;frame(-1);assert(ss_next_load_ms>now_ms);
    for(int i=0;i<40;i++){frame(-1);assert(!loads);}
    for(int i=0;i<10;i++)frame(-1);
    frame(7);close_saver();
    refuse_guard=false; fail_index=true;
    assert(!ss_activate(&menu,-1));fail_index=false;
    const char *bad[]={"SS01","SS02ABCE2","SS01ABCDEABCD5","SS01ABCE","SS01ABC/2"};
    for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++){
        ss_index_unavailable=false;test_data=bad[i];assert(!ss_activate(&menu,-1));
        assert(!ss_active && !ss_pool_count && !ss_index);
    }
    assert(focus_invalid && waits);
    printf("3D rows: 722 boxes, 429 cartridges, %d model frames, 4/8 MiB, 2..18 buffers, favorites, invalid indices, allocation and I/O failure, wake and cleanup.\n",frames);
}
