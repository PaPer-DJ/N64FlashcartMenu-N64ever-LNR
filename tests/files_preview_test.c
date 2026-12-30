#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "../src/menu/az_nav.h"
typedef int entry_type_t;
#define sound_play_effect(x) ((void)0)
enum { ROM_OK, ENTRY_TYPE_ROM, GRID_IMAGE_BOX_FRONT, GRID_IMAGE_BOX_3D, ENTRY_TYPE_EMULATOR, ENTRY_TYPE_LNRA, ENTRY_TYPE_DIR, ENTRY_TYPE_TEXT };
typedef struct { int type; char *name; } entry_t;
typedef struct { char *buffer; } surface_t;
typedef struct { char game_code[5], title[21]; } rom_info_t;
typedef struct {struct {entry_t *entry;int selected;char *directory;entry_t *list;int entries;} browser;struct {int image_view_grid,image_region_default,emu_art;} settings;}menu_t;
typedef char path_t;
static struct { int index,step,variant,keys[2],last,lane,mode; surface_t recent[2]; uint32_t since; char code[5],title[21];surface_t image;int type;} preview={.index=-1};
#include "../src/menu/es_sources.h"
uint16_t es_options;
static bool art_zoom;
static int direct_starts;
#define es_native_begin(d,n,w) ((void)(written=0,++direct_starts))
typedef struct { surface_t art; bool busy; unsigned kind; } es_view_t;
#include <malloc.h>
#include <stdlib.h>
#define COVER_WORK_BYTES 51200
#define get_memory_size() (4u<<20)
#define rspq_wait() ((void)0)
#define es_set_stream(p,b) ((void)(p),(void)(b))
#define sound_allow_prefetch() ready
#define actions_direction_held() false
#define path_get(d) (d)
#define es_catalog_idle(d) ((void)(d),true)
static int media_starts;
static bool ongoing;
static int cancels;
static void es_cancel(void) { if(ongoing){cancels++; ongoing=false;} }
static int written;
static char lanes[2][4];
#define es_preview_begin(d,n,a,w,lane_id) ((void)(d),(void)(n),(void)(written=(lane_id),++media_starts))
static const es_view_t *es_step(void) { static es_view_t v; v.busy=ongoing; v.art.buffer=ongoing?NULL:lanes[written]; return &v; }
static bool b_hold,pop_multi,ready=true,failure;
static int headers,settings,decodes,checkpoints;
static uint32_t now;
static struct {int focus;} work;
static char code[5]="NGEE";
#define get_ticks_ms() now
#define sound_before_art() ready
#define path_clone_push(dir,n) (n)
#define rom_info_free_meta(i) ((void)0)
#define path_free(p) ((void)0)
#define grid_image_valid(v) ((v)>=0)
#define ui_components_boxart_view_to_type(v) (v)
#define rspq_wait() ((void)0)
#define ui_components_boxart_forget_focus() ((void)0)
#define view_grid_preview_work() (&work)
#define sound_checkpoint() (++checkpoints)
static int rom_info_load_quick(char *name,rom_info_t *info) {
    headers++; assert(name);
    strcpy(info->game_code,code);strcpy(info->title,"Test ^ $");
    return ROM_OK;
}
static void rom_config_get_art(char *name,int8_t *views,int8_t *region) {
    assert(name && views[0]==-1 && !*region);
    settings++;
}
static bool ui_components_boxart_load_baked(char *id,int type,int *focus,surface_t *image) {
    decodes++;
    assert(type==GRID_IMAGE_BOX_FRONT && focus==&work.focus);
    if(failure||strcmp(id,"NGEE")) return false;
    image->buffer=code;
    return true;
}
#include "previewstep.inc"
int main(void) {
    entry_t entry={ENTRY_TYPE_ROM,"Test.z64"};
    menu_t m={.browser={&entry,0,"/",0,0},.settings={GRID_IMAGE_BOX_FRONT,3}};
    for(int i=0;i<80;i++){m.browser.selected=i;now+=150;preview_step(&m);}
    assert(!headers&&!decodes);
    now=UINT32_MAX-100;m.browser.selected++;preview_step(&m);
    now+=499;preview_step(&m);assert(!headers);
    now++;ready=false;preview_step(&m);ready=true;b_hold=true;preview_step(&m);
    b_hold=false;pop_multi=true;preview_step(&m);assert(!headers);
    pop_multi=false;preview_step(&m);assert(headers==1&&!settings&&!decodes);
    assert(!strpbrk(preview.title,"$^"));
    preview_step(&m);assert(settings==1&&!decodes);
    preview_step(&m);assert(!preview.image.buffer && decodes==1);
    preview_step(&m);assert(preview.image.buffer && decodes==2 && checkpoints==4);
    for(int i=0;i<300;i++)preview_step(&m);
    assert(headers==1 && decodes==2);
    m.browser.selected++;entry.type=0;preview_step(&m);now+=500;preview_step(&m);
    assert(!preview.image.buffer && !preview.title[0] && headers==1);
    entry.type=ENTRY_TYPE_ROM;failure=true;m.browser.selected++;preview_step(&m);now+=500;
    for(int i=0;i<300;i++)preview_step(&m);
    assert(!preview.image.buffer && decodes==7 && settings==2 && headers==2);
    strcpy(code,"NG$E");m.browser.selected++;preview_step(&m);now+=500;
    for(int i=0;i<300;i++)preview_step(&m);
    assert(decodes==7 && headers==3 && settings==2);
    entry.type=ENTRY_TYPE_EMULATOR; m.browser.selected++;
    es_options=ES_PENDING; m.settings.emu_art=1;
    for(int i=0;i<80;i++){
        m.browser.selected++;preview_step(&m); now+=499;preview_step(&m);
        assert(!media_starts && headers==3 && !preview.image.buffer);
    }
    assert(!media_starts); now++; preview_step(&m); assert(media_starts==1);
    char *prior=preview.image.buffer;
    assert(prior);
    int origin=m.browser.selected;
    for(int row=0;row<2;row++) {
        entry.type=row?ENTRY_TYPE_TEXT:ENTRY_TYPE_DIR;
        m.browser.selected=0;
        preview_step(&m);now+=2000;preview_step(&m);
        assert(!preview.image.buffer && media_starts==1);
        entry.type=ENTRY_TYPE_EMULATOR;m.browser.selected=origin;
        preview_step(&m);
        assert(preview.image.buffer==prior && media_starts==1);
    }
    puts("Files: cursor on saves and gamelist.xml, warm return without an open or timer OK.");
    m.browser.selected++;preview_step(&m); now+=500;ready=false;preview_step(&m);
    assert(media_starts==1);ready=true;preview_step(&m);
    assert(media_starts==2 && preview.image.buffer!=prior);
    m.browser.selected--;preview_step(&m);
    assert(media_starts==2 && preview.image.buffer==prior);
    m.settings.emu_art=0; m.browser.selected++; preview_step(&m); now+=500;preview_step(&m);
    assert(media_starts==2 && !preview.image.buffer);
    entry_t list[]={{0,"Directory"},{ENTRY_TYPE_ROM,"B.z64"},{ENTRY_TYPE_ROM,"Mario.v64"},
                    {ENTRY_TYPE_ROM,"Mega.z64"},{ENTRY_TYPE_ROM,"Z.z64"},
                    {ENTRY_TYPE_EMULATOR,"Don.nes"},{ENTRY_TYPE_EMULATOR,"Excite.nes"}};
    m.browser.list=list; m.browser.entries=7; m.browser.selected=1; m.browser.entry=list+1;
    m.settings.emu_art=1;now=UINT32_MAX-50;
    files_jump(&m,1);assert(m.browser.selected==2 && files_letter=='M');
    preview_step(&m);now+=480;preview_step(&m);assert(headers==3);
    files_jump(&m,1);assert(m.browser.selected==4 && files_letter=='Z');
    preview_step(&m);now+=499;preview_step(&m);assert(headers==3);
    now++;preview_step(&m);assert(headers==4);
    files_jump(&m,-1);assert(m.browser.selected==2 && m.browser.entry==list+2);
    files_jump(&m,-1);assert(m.browser.selected==1);
    files_jump(&m,-1);assert(m.browser.selected==1);
    m.browser.entry=list+5;m.browser.selected=5;
    files_jump(&m,1);assert(m.browser.selected==6 && files_letter=='E');
    preview_step(&m);now+=499;preview_step(&m);assert(media_starts==2);
    now++;preview_step(&m);assert(media_starts==3);
    m.browser.selected=19;preview_step(&m);now+=500;ongoing=true;preview_step(&m);
    assert(media_starts==4 && !preview.image.buffer);
    m.browser.selected++;preview_step(&m);now+=499;preview_step(&m);
    assert(cancels==1 && !ongoing && media_starts==4 && !preview.image.buffer);
    puts("Files: 80 emulator moves at 499 ms, zero cover starts. In-flight preview canceled when leaving.");
    entry.type=ENTRY_TYPE_LNRA;m.browser.entry=&entry;m.browser.selected++;
    es_options=0;m.settings.emu_art=0;preview_step(&m);now+=499;preview_step(&m);
    assert(!direct_starts && !preview.image.buffer);
    now++;preview_step(&m);assert(direct_starts==1 && preview.image.buffer);
    art_zoom=true;preview_step(&m);assert(direct_starts==1);
    m.browser.selected++;ready=false;preview_step(&m);assert(direct_starts==1);
    ready=true;preview_step(&m);assert(direct_starts==2 && preview.image.buffer);
    assert(media_starts==4);
    puts("Native files: 499/500 ms, A without waiting, no second read on zoom, independent of media and automatic covers.");
    puts("Files A/Z: type boundaries, duplicate initials, 499/500 ms, timer restart and wrap OK.");
    puts("Files preview OK. 80 fast moves, 500 ms debounce and two-lane cache, unsigned wrap, audio deferral, B/range, header, override, Japan fallback, folder, bad code and no repeated lookup for missing artwork.");
}
