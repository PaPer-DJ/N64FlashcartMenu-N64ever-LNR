/* Host tests run the same preflight, layout and pak formatter as the overlay.
   The controller, filesystem attributes and ROM metadata are synthetic. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "boot/hook_blob.c"
#include "menu/session.h"
#include "menu/resume.h"
typedef struct {
    struct { unsigned session; bool patches_enabled; } settings;
    struct { bool disk_conversion,combo_rom_disk_game,known; } features;
    bool libdragon,libdragon_handoff,libdragon_old,check_code_from_content;
    uint64_t check_code;
    char game_code[4];
} rom_info_t;
typedef char path_t;
typedef struct { struct {rom_info_t rom_info;path_t *rom_path;resume_request_t resume;} load; } menu_t;
static int64_t mock_bytes;
static int port,unavailable;
#define vpak_allowed(p) ((p)!=unavailable)
static long pak_size;
static bool expanded;
#define UI(en,es) (en)
#define path_get(p) (p)
#define file_get_size(p) ((void)(p),mock_bytes)
#define vpak_port_holds_pak(p) ((p)==port)
#define sc64ss_pak_file_size(m,s,l) ((void)(s),pak_size)
#define get_ticks() 20261222
#define rom_content_check_code(path) 0x1234
#define is_memory_expanded() expanded
#define rom_libdragon_handoff(path) false
#define rom_old_libdragon_entry(path) false
#include "session.inc"
static unsigned be(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
int main(void){
    menu_t m={0};rom_info_t *r=&m.load.rom_info;
    r->settings.session=SX_STATES;r->features.known=true;
    mock_bytes=8<<20;assert(lnr_ss_check(&m,false));expanded=true;
    assert(!lnr_ss_check(&m,false)&&r->check_code==0x1234&&r->check_code_from_content);
    m.load.resume=(resume_request_t){.lo=0x4567,.slot=1};
    assert(lnr_ss_check(&m,false));
    m.load.resume.lo=0x1234; assert(!lnr_ss_check(&m,false));
    m.load.resume.slot=0;
    mock_bytes=56<<20;assert(lnr_ss_check(&m,false));
    mock_bytes=64<<20;assert(lnr_ss_check(&m,false));
    r->settings.session|=SX_DIRECT;assert(!lnr_ss_check(&m,false));
    r->settings.session|=2;assert(lnr_ss_check(&m,false));
    mock_bytes=8<<20;pak_size=32768;assert(!lnr_ss_check(&m,false));
    unavailable=sx_port(r->settings.session);assert(lnr_ss_check(&m,false));unavailable=0;
    for(int p=1;p<=4;p++){
        r->settings.session=SX_STATES|(p<<1);
        for(port=1;port<=4;port++)assert(!!lnr_ss_check(&m,false)==(p==port));
    }
    port=0;pak_size=8192;assert(lnr_ss_check(&m,false));
    pak_size=-1;assert(!lnr_ss_check(&m,false));
    memcpy(r->game_code,"NGEE",4);assert(lnr_ss_check(&m,false));
    memcpy(r->game_code,"NIJE",4);assert(lnr_ss_check(&m,false));
    memcpy(r->game_code,"NDOE",4);assert(lnr_ss_check(&m,true));
    r->settings.session=SX_STATES|SX_SLOW;assert(lnr_ss_check(&m,false));
    r->settings.session=SX_STATES;assert(!lnr_ss_check(&m,false));
    r->settings.patches_enabled=true;assert(lnr_ss_check(&m,false));
    r->settings.patches_enabled=false;r->features.disk_conversion=true;assert(lnr_ss_check(&m,false));
    r->features.disk_conversion=false;r->libdragon=true;assert(lnr_ss_check(&m,false));
    assert(sc64ss_hook_blob_size<=SC64SS_HOOK_STAGING_LEN && sizeof(sc64ss_hook_blob)==sc64ss_hook_blob_size);
    assert(sc64ss_hook64_blob_size<=SC64SS_HOOK_STAGING_LEN && sizeof(sc64ss_hook64_blob)==sc64ss_hook64_blob_size);
    assert(sc64ss_hook_blob[SC64SS_HOOK_CFG_OFFSET/4]==SC64SS_HOOK_CFG_MAGIC);
    assert(sc64ss_hook64_blob[SC64SS_HOOK64_CFG_OFFSET/4]==SC64SS_HOOK_CFG_MAGIC);
    uint32_t slots[SC64SS_SLOTS_MAX],len=SC64SS_STATE_SLOT_LEN_B;
    for(int d=0;d<2;d++) for(int size=1;size<=64;size++){
        unsigned n=sc64ss_slot_table(size<<20,slots,len,d);
        unsigned top=d?SC64SS_LIBDRAGON_SLOT_TOP:SC64SS_FRAME_STASH_PI;
        for(unsigned j=0;j<n;j++){
            assert(slots[j]>=0x10000000u+(size<<20));
            assert(slots[j]+len<=top&&(!j||slots[j-1]+len<=slots[j]));
        }
    }
    uint8_t pak[SC64SS_VPAK_LEN];sc64ss_pak_format(pak,0xface,123);
    assert(sizeof(pak)==32768);
    assert(!memcmp(pak+0x100,pak+0x200,256) && pak[0x101]==(123*3&255));
    const uint8_t *id=pak+0x20;unsigned sum=0;
    for(int i=0;i<28;i+=2)sum+=be(id+i);
    assert((sum&65535)==be(id+28) && ((0xfff2-sum)&65535)==be(id+30));
    assert(!memcmp(id,pak+0x60,32)&&!memcmp(id,pak+0x80,32)&&!memcmp(id,pak+0xc0,32));
    for(int i=5;i<128;i++)assert(be(pak+0x100+2*i)==3);
    puts("SC64SS mock: 4/8 MB, 1..64 MiB ROM layouts, pack conflicts, both hook configs, memory and patch guards, virtual Pak ID + FAT copies OK.");
}
