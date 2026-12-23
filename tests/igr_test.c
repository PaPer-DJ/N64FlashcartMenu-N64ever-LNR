/* Host fixture. Only the VI, SI, storage and game are synthetic. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "ss_font.h"
#include "screen.inc"
typedef volatile uint32_t vu32;
typedef volatile uint16_t vu16;
#define THUMB_BYTES (THUMB_W*THUMB_H*2u)
#define THUMB_W 80u
#define THUMB_H 60u
#define SLX_NONE UINT32_MAX
#define SLX_RESIDENT 0x10000u
#define SLOT_SCRATCH_PI 0x13F92000u
#define STATE_THUMB_OFF 4096
#define SPEED_STEP 255u
#define ES 0x01000000u
static struct ov_screen screen;
static uint32_t mem[640*480+2];
static struct { uint32_t spare,slots[8],slots_n,shot_sectors,cur_slot,combo_save,card_flags; } hook_cfg;
static uint32_t speed_sel,speed_div,slow_sound,vpak_in,vpak_ch,thumb_ready,thumb_buf[2400];
static uint32_t states[256],locked,reads;
static int borrowed_mode(void){return locked;}
static void card_info(unsigned k,uint32_t *st,uint32_t *d,uint32_t *t){
    assert(k<256); *st=states[k];
    if(d)*d=k==3?0:0x00261222;
    if(t)*t=0x00162300 + k*0x100;
}
static void vi_frz_service(void){}
static unsigned cd_thumb_slot;
static int sd_read_head(unsigned k){assert(k<256);reads++;cd_thumb_slot=k;return 1;}
#if SC64SS_CARD_DIRECT
static uint32_t bounce_buf[8192/4],transfers;
static int cd_begin(unsigned slot,int write){assert(slot==cd_thumb_slot&&!write);transfers=0;return 1;}
static void dcache_writeback_all(void){}
static int cd_xfer(unsigned sector,uint32_t addr,unsigned len,int write){
    assert((uintptr_t)bounce_buf==addr&&!write&&len*512u<=sizeof(bounce_buf));
    unsigned off=sector*512u-STATE_THUMB_OFF;
    assert(off<sizeof(thumb_buf) && (len-1)*512u<sizeof(thumb_buf)-off);
    assert(off==transfers++*sizeof(bounce_buf));
    memset(bounce_buf,0,sizeof(bounce_buf));
    unsigned size=sizeof(thumb_buf)-off;
    memcpy(bounce_buf,((uint8_t*)thumb_buf)+off,size>sizeof(bounce_buf)?sizeof(bounce_buf):size);
    return 1;
}
#endif
static int pio_read(uint32_t addr,uint32_t *w){
    if(addr>=0xB0000020u && addr<0xB0000034u){
        const unsigned char title[]="N64EVER LNR         ";
        unsigned i=addr-0xB0000020u;
        *w=(title[i]<<24)|(title[i+1]<<16)|(title[i+2]<<8)|title[i+3];
    } else {
        unsigned i=(addr-(0xA0000000u|(SLOT_SCRATCH_PI+STATE_THUMB_OFF)))/4u;
        assert(i<2400);
        *w=thumb_buf[i];
    }
    return 1;
}
#define ov_screen_read(p) (*(p)=screen)
#define ov_screen_ok(p) ((p)->height>=160)
#include "gui.inc"
#define MENU_CAM_ROW 1u
#define MENU_MAX_ROWS 8u
#define MENU_VIEW_KEY 1u
#define SLX_CARD 0u
#define ST_OK 0
static uint32_t menu_opens,menu_saves,menu_loads,stash_len=1,st_suspend,st_slot,st_card,st_dma_ticks,st_view,sd_pending_slot,sd_state,pif_stick_x,pif_stick_y,step_prev;
static unsigned count=8,exits,deletes,bound,fail_save;
#define card_count() count
#define crumb(...) ((void)0)
#define slx_rd(i,st) (*(st)=states[(i)/12])
#define frame_stash() ((void)0)
#define pak_live_from_cfg() ((void)0)
#define pak_live_change(x) ((void)(x))
#define pak_live_store() 1
#define sd_service() ((void)0)
static uint32_t c0_count(void){static uint32_t ticks;return ticks+=1000000u;}
#define c0_set_compare(x) ((void)(x))
#define slot_patch_clean_frame(b) ((void)(b))
#define rom_write_set(x) ((void)0)
#define card_bind(a,b,c) (bound=(a)+1u)
#define card_delete(n) (deletes++,states[n]=0,1)
#define state_do_save(cause,mi) ((void)(cause),(void)(mi),fail_save)
#define menu_exit() (exits++,0)
#define sd_write_card2(...) 1
#define card_set(k,...) (states[k]=3)
static const unsigned *in;static size_t remaining;
static int pad_dma_poll(uint32_t *b){assert(remaining);--remaining;*b=*in++;return 1;}
#include "input.inc"

static void init(unsigned w,unsigned vis,unsigned h,unsigned bpp) {
    memset(mem,0xBB,sizeof(mem));
    screen=(struct ov_screen){.fb=(uintptr_t)(mem+1),.width=w,.vis=vis,.height=h,.bpp=bpp,.scale=vis>=512?2:1};
    thumb_capture();
    assert(thumb_ready);
    /* Synthetic sunset to see framing, color order and aspect ratio. */
    for(int y=0;y<60;y++)for(int x=0;x<80;x++){
        int dx=x-46,dy=y-22;
        int r=67+5*y,g=66+3*y,b=178-y;
        if(dx*dx+dy*dy<80)r=255,g=232,b=117;
        if(y>=33)r=51,g=132-y,b=212-y;
        if(y>=33 && abs(dx)<9-(y-33)/4 && (x+y*3)%5)r=244,g=147,b=114;
        if(y>21+abs(x-10)/2 || y>19+abs(x-76)*2/3)r=66,g=54,b=116;
        if(y>26+abs(x-4)/2 || y>25+abs(x-72)*2/3)r=23,g=42,b=78;
        if(y>46+abs(x-12)/4 || y>41+abs(x-77)/3)r=10,g=24,b=41;
        int i=y*80+x;
        uint32_t col=((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|1;
        if(!(i&1))thumb_buf[i/2]=col<<16;else thumb_buf[i/2]|=col;
    }
}
static void dump(const char *name){
    const char *path=getenv("IGR_OUT");
    if(!path)return;
    char file[512];
    snprintf(file,sizeof(file),"%s/%s.ppm",path,name);
    FILE *f=fopen(file,"wb");assert(f);
    fprintf(f,"P6\n%u %u\n255\n",screen.vis,screen.height);
    for(unsigned y=0;y<screen.height;y++)for(unsigned x=0;x<screen.vis;x++){
        uint32_t c=mem[1+y*screen.width+x];
        fputc(c>>24,f);fputc(c>>16,f);fputc(c>>8,f);
    }
    assert(!fclose(f));
}
static void render(unsigned w,unsigned vis,unsigned h,unsigned bpp,unsigned lang){
    init(w,vis,h,bpp);
    hook_cfg.combo_save=lang?0x0038:0x0830;hook_cfg.spare=lang|4;hook_cfg.shot_sectors=1;vpak_in=1;
    ov_dim(&screen);ig_panel_t ui;ig_begin(&ui,&screen);
    unsigned vr=(ui.h-59)/12;if(vr>8)vr=8;
    assert(vr>=7);
    uint32_t head=SLX_NONE;
    reads=0;
    int preview=lang&&bpp==4&&vis==320&&h==240;
    ig_action(&ui,0,0,5,0,8,0,7,vr,0,states[0],&head,0);
#if SC64SS_CARD_DIRECT
    assert(transfers==2);
#endif
    if(preview)dump("estados");
    for(unsigned c=1;c<=6;c++)ig_action(&ui,0,0,5,0,8,0,7,vr,c,states[0],&head,0);
    assert(reads==1);
    for(unsigned g=0;g<7;g++){
        ig_action(&ui,1,g,5,0,8,0,7,vr,0,states[0],&head,0);
        if(preview&&g==6)dump("juego");
    }
    ig_action(&ui,1,5,5,0,8,0,7,vr,5,states[0],&head,0);
    if(preview)dump("borrado");
    ig_action(&ui,0,0,5,1,8,0,7,vr,0,0,&head,0);
    ig_action(&ui,0,0,5,255,256,256-vr,7,vr,0,states[255],&head,0);
    ig_action(&ui,0,0,5,0,0,0,7,vr,0,0,&head,0);
    assert(mem[0]==0xbbbbbbbb && mem[1+w*h*bpp/4]==0xbbbbbbbb);
    for(unsigned y=0;y<h;y++)for(unsigned x=vis*bpp;x<w*bpp;x++)
        assert(((unsigned char*)(mem+1))[y*w*bpp+x]==0xbb);
}
static unsigned run(const unsigned *keys,unsigned size) {
    in=keys;remaining=size;bound=0;st_view=0;hook_cfg.cur_slot=0;
    unsigned result=menu_run(0,0);
    assert(!remaining);
    return result;
}
#define RUN(...) run((unsigned[]){__VA_ARGS__},sizeof((unsigned[]){__VA_ARGS__})/sizeof(unsigned))
enum {A=0x8000,B=0x4000,Z=0x2000,START=0x1000,U=0x800,D=0x400,R=0x10,L=0x20,CR=1,CD=4};
int main(void){
    states[0]=3;states[2]=3|SLX_RESIDENT;states[3]=1;states[255]=3;
    for(unsigned b=2;b<=4;b+=2)for(unsigned l=0;l<=ES;l+=ES){
        render(256,256,160,b,l);render(320,320,240,b,l);render(640,490,440,b,l);
        render(512,512,320,b,l);render(640,640,240,b,l);render(640,640,480,b,l);
    }
    init(320,320,240,2);hook_cfg.spare=ES;
    assert(!RUN(A,0,B));assert(!RUN(0,D|Z,B));assert(!RUN(0,CD|A,B));
    assert(!RUN(0,U|A,B));assert(!RUN(0,Z,B,0,B));assert(!menu_saves&&!menu_loads);
    assert(RUN(0,A,0)==1&&bound==1&&!st_view);
    assert(RUN(0,CR,0)==1&&bound==1&&st_view);
    assert(!RUN(0,Z,A,B)&&menu_saves==1&&bound==1);
    assert(!RUN(0,D,Z,B)&&menu_saves==2&&bound==2);
    assert(RUN(0,R,U,A)==3);
    assert(!RUN(0,L,U,0,U,A,B,0,B)&&!deletes);
    assert(!RUN(0,L,U,0,U,A,0,A,B)&&deletes==1&&!states[0]);
    assert(!RUN(0,R,A,START)&&speed_sel==1);
    locked=1;
    assert(!RUN(0,D,0,D,A,B,0,B)&&!bound);
    assert(!RUN(0,R,A,B,0,B)&&!exits);
    assert(!RUN(0,R,A,0,A,B)&&exits==1);
    assert(!RUN(0,R,D,A,0,A,B)&&exits==2&&menu_saves==3&&!st_suspend);
    assert(RUN(0,L,U,A)==3);
    count=0;assert(!RUN(0,Z,A,R,D,A,B)&&!bound);
    assert(RUN(0,R,U,A)==3);
    printf("IGR path %s. ",SC64SS_CARD_DIRECT?"card-direct":"regular");
    puts("IGR OK. 24 display cases including overscan, 16/32-bit, ES/EN, saved/live images, SD cache, simultaneous input, save, load, cancel, delete, suspend, exit and camera.");
}
