/* Compile both real card_delete functions. Only emulate the address
 * window, status registers, card traffic and index access. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "menu/resume.h"
static uint32_t bounce[128],saved_on_card,updates,fail,unmapped;
#define crumb(a,b,c) ((void)0)
static int card_info(unsigned n,uint32_t *st,int d,int t) {
    assert(!d && !t && n==5);
    *st=0x103;
    return 1;
}
static void pio_read(unsigned addr,uint32_t *v) {
    assert(addr==0xb0000010 || addr==0xb0000014);
    *v=(addr&4)?0x89abcdef:0x01234567;
}
static void slx_wr(unsigned off,unsigned val) {
    assert(saved_on_card && !val);
    assert(off==SLX_CART || off==SLX_CARD+60 || off==SLX_CARD+64 || off==SLX_CARD+68);
    ++updates;
}
static unsigned commit(void) {
    assert(!updates && resume_empty(bounce,0x01234567,0x89abcdef,5));
    return saved_on_card=!fail;
}
#if SC64SS_CARD_DIRECT
#define dcache_writeback_all() ((void)0)
#define cd_begin(n,f) (!unmapped)
static int cd_xfer(unsigned sector,unsigned src,unsigned count,unsigned wr) {
    assert(!sector && src==(uint32_t)(uintptr_t)bounce && count==1 && wr);
    return commit();
}
#else
static unsigned sd_state,sd_seg_n,sd_seg_i,sd_seg_off,sd_slot,sd_inflight,sd_gap,enabled,erased;
static struct {unsigned file_sector,count,src;} sd_segs[1];
static const struct {unsigned slots_n,slots[1];} hook_cfg={1,{0x11100000}};
#define card_map_pi(n) 0x1000u
#define sd_ensure_init() 1
#define sd_load_runs_at(map) ((map)==0x1000u)
#define sd_verify_card(n) (!unmapped)
#define sd_fail() (sd_state=2)
#define exit_wait_ms(ms) ((void)0)
#define c0_count() 0u
static unsigned slx_wren(void) {assert(!enabled);enabled=1;return 0;}
static void slx_wrdone(unsigned state) {assert(enabled && !state);enabled=0;}
static void pio_write(unsigned addr,unsigned v) {
    assert(enabled);
    if(addr==(0xA0000000u|hook_cfg.slots[0])) {
        assert(saved_on_card && !v);++erased;return;
    }
    unsigned off=addr-(0xA0000000u|SLOT_SCRATCH_PI);
    assert(off<512 && !(off&3));
    bounce[off/4]=v;
}
static void sd_issue_chunk(void) {
    assert(sd_state==1 && !enabled && !erased && !updates);
    assert(sd_seg_n==1 && !sd_seg_i && !sd_seg_off && !sd_slot && !sd_inflight && !sd_gap);
    assert(!sd_segs[0].file_sector && sd_segs[0].count==1 && sd_segs[0].src==SLOT_SCRATCH_PI);
}
static void sd_service(void) {sd_state=commit()?0:2;}
#endif
#include "delete.inc"
int main(void) {
    unmapped=1;assert(!card_delete(5) && !updates);
    unmapped=0;
#if !SC64SS_CARD_DIRECT
    sd_state=1;assert(!card_delete(5) && !updates);
    sd_state=0;
#endif
    memset(bounce,0xAA,sizeof(bounce));
    fail=1;assert(!card_delete(5) && !saved_on_card && !updates);
    fail=0;assert(card_delete(5) && saved_on_card);
    assert(updates==(SC64SS_CARD_DIRECT?3:4));
#if !SC64SS_CARD_DIRECT
    assert(!enabled && erased==1);
#endif
    printf("Delete (direct=%u): one STFR sector, consistent index and write failure OK.\n",SC64SS_CARD_DIRECT);
}
