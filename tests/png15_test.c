#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef volatile uint32_t vu32;
struct ov_screen{uint32_t fb,width,vis,height,height_all,bpp;};
enum {BORROW_LO=0x7d0000,BORROW_HI=0x7f0000,STASH_PI=0x13fc0000,FRAME_STASH_PI=0x13e20000,
    CD_WIN_PI=0x14000000,CD_WIN_SECTORS=32,ST_OK=0,ST_DMA_FAIL,ST_SD_FAIL,ST_BAD_ARGS,ST_NO_ROOM,ST_NO_ROM_WRITE};
static uint32_t bounce[(SC64SS_CARD_DIRECT?8192:4096)/4],shot_len,step;
static uint8_t ram[0x800000],stored[BORROW_HI-BORROW_LO],out[1200000];
static uint32_t origin(void){return sizeof(ram)-640u*480u*step-152;}
#define bounce_buf bounce
#define borrowed_mode() 1
#define ov_screen_read(p) (*(p)=(struct ov_screen){origin(),640,640,240,480,step})
#define ov_screen_ok(p) 1
#define ov_stamp_now(a,b) ((void)0)
static int rom_write_set(unsigned on){return on==1;}
#define ov_stamp_text(t,...) ((t)[0]=0)
#define dcache_writeback_all() ((void)0)
#if SC64SS_CARD_DIRECT
static unsigned cd_next_sec,cd_stash_sec=40,sector;
static struct {unsigned shot_sectors,shot_fill;}hook_cfg={4096,8};
#define shot_room() 1
#define sd_ensure_init() 1
#define sd_load_runs_at(p) 1
#define sd_verify_shot() 1
#define SC64_CMD_SD_SECTOR_SET 1u
#define SC64_CMD_SD_READ 2u
static int command(unsigned cmd,unsigned arg){
    if(cmd==1)sector=arg-cd_stash_sec;
    return 1;
}
#define sc64_command_long(cmd,a,b,c) command(cmd,a)
static int cd_xfer(unsigned n,unsigned address,unsigned count,int wr){
    assert(wr && address==(uintptr_t)bounce && n>=8 && 512u*count<=sizeof(bounce));
    memcpy(out+(n-8u)*512u,bounce,512u*count);return 1;
}
#endif
static int pi_dma(unsigned addr,unsigned cart,unsigned n,unsigned wr){
    assert(addr>=(uintptr_t)bounce && addr+n<=(uintptr_t)bounce+sizeof(bounce));
    if(wr){memcpy(out+cart-FRAME_STASH_PI,(void *)(uintptr_t)addr,n);return 1;}
#if SC64SS_CARD_DIRECT
    unsigned offset=cart-CD_WIN_PI+512u*sector;
#else
    unsigned offset=cart-STASH_PI;
#endif
    assert(offset+n<=sizeof(stored));memcpy((void *)(uintptr_t)addr,stored+offset,n);return 1;
}
#include "png.inc"
int main(void){
    for(step=2;step<=4;step+=2){
        for(unsigned y=0;y<480;y++)for(unsigned x=0;x<640*step;x+=4){
            uint32_t w=step==4?(y<<24)|(37u<<16)|(98u<<8)|255u:0xf801f801u;
            memcpy(ram+origin()+640*y*step+x,&w,4);
        }
        memcpy(stored,ram+BORROW_LO,sizeof(stored));memset(ram+BORROW_LO,0xad,sizeof(stored));
        assert(shot_capture()==ST_OK);
        FILE *f=fopen(step==2?"2.png":"4.png","wb");assert(f);
        assert(fwrite(out,1,shot_len,f)==shot_len);assert(!fclose(f));
    }
}
