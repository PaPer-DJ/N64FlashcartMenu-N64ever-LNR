/* Compile the cartridge's view selectors, fallback chain and Inspect
   lifetime management with instrumented storage and allocator hooks. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "settings.h"
#include "cover_cache.h"
#include "media.inc"
static void sound_checkpoint(void) {}
typedef struct { settings_t settings; const char *storage_prefix; } menu_t;
typedef struct { void *image; file_image_type_t type; bool loading; } component_boxart_t;
static struct {char game_code[5];char destination_code;} fav_entry_cache[2]={{"NSME",'P'},{"NCZJ",'J'}};
static struct {const char *primary_path;} grid_items[2]={{"a"},{"b"}};
static component_boxart_t tile, detail, *boxart_cache[2];
static bool enough, deny_guard, deny_asset, reserve;
static unsigned probes, reads, released, trims, waits;
static int override=-1;
static int rom_config_get_image_view(const char *p,int slot) {
    assert(p && slot==1);probes++;return override;
}
static void rspq_wait(void) { ++waits; }
static void gm_trim_prefetch(void) { ++trims; }
static bool art_can_fit(void) { return enough; }
static void *guard_alloc(size_t bytes) {
    assert(!reserve && !enough && bytes==40960);
    if(deny_guard) return NULL;
    reserve=true;return &tile;
}
static void guard_free(void *p) {
    assert((!p && !reserve) || (p==&tile && reserve));
    reserve=false;
}
static void ui_components_boxart_free(component_boxart_t *b) {
    assert(b==&detail); ++released;
}
#define grid_title(e) "test"
#define path_get(p) (p)
#define malloc guard_alloc
#define free guard_free
static component_boxart_t *ui_components_boxart_init_grid(const char *storage,const char *code,
        const char *title,const char *path,file_image_type_t type,bool custom,cover_request_t *req) {
    assert(storage && title && path && req->allow_png==enough && reserve==!enough);
    assert(!strcmp(code,type==IMAGE_BOXART_FRONT?"NSMP":"NSME"));
    (void)custom;
    ++reads;detail.type=type;
    return deny_asset?NULL:&detail;
}
#include "detail.inc"
int main(void) {
    int ids[]={2,0,3,4,5};
    file_image_type_t types[]={IMAGE_BOXART_3D,IMAGE_BOXART_FRONT,IMAGE_GAMEPAK_FRONT,
                               IMAGE_GAMEPAK_3D,IMAGE_LOGO};
    for (int i=0;i<5;i++){
        int n=0;
        file_image_type_t t=ui_components_boxart_view_to_type(ids[i]);
        const file_image_type_t *chain=fallback_chain(t,&n);
        assert(t==types[i] && n==5 && chain[0]==t);
        if(i==0)assert(chain[1]==IMAGE_BOXART_FRONT);
        for(int j=0;j<n;j++) {
            assert(strcmp(dfs_type_name(chain[j]),"back"));
            for(int k=0;k<j;k++)assert(chain[j]!=chain[k]);
        }
    }
    menu_t m={.settings={.image_view_grid=GRID_IMAGE_BOX_3D,.image_view_inspect=GRID_IMAGE_BOX_FRONT,
                          .image_view_load=GRID_IMAGE_CART_FRONT},.storage_prefix="sd:"};
    tile.type=IMAGE_BOXART_3D;tile.image=&tile;boxart_cache[0]=&tile;
    for(int test=0;test<4;test++) {
        enough=test==0;deny_guard=test==3;deny_asset=test==2;
        unsigned r=reads,p=probes;
        for(int i=0;i<300;i++)gm_load_inspect_boxart(&m,0);
        assert(probes==p+1 && reads==r+!deny_guard && !reserve);
        if(test<2)assert(insp_boxart==&detail && detail.type==IMAGE_BOXART_FRONT);
        else assert(!insp_boxart);
        gm_free_inspect_boxart();
    }
    assert(released==2 && waits==2 && trims==4);
    enough=true;deny_guard=false;deny_asset=false;
    override=2;
    gm_load_inspect_boxart(&m,0);
    assert(!insp_boxart && trims==4); /* reuses grid image */
    gm_free_inspect_boxart();
    override=4;
    gm_load_inspect_boxart(&m,0);
    assert(insp_boxart==&detail && detail.type==IMAGE_GAMEPAK_3D);
    gm_free_inspect_boxart();
    puts("Grid/Inspect/Load: 5 media types, fallback order, front region, overrides, reuse, 1200 frames under heap/asset failures and cleanup OK.");
}
