/* Host fixture. Only the VI, SI, storage and game are synthetic. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "ss_font.h"
#include "slot_request.h"
#include "screen.inc"
typedef volatile uint32_t vu32;
typedef volatile uint16_t vu16;
#include "thumb.h"
#define THUMB_LIVE_PI 0x13F96000u
#define SLX_NONE UINT32_MAX
#define SLX_RESIDENT 0x10000u
#define SLOT_SCRATCH_PI 0x13F92000u
#define STATE_THUMB_OFF 4096
#define SPEED_STEP 255u
#define ES 0x01000000u
static struct ov_screen screen;
static uint32_t mem[640*480+2];
static struct { uint32_t spare,slots[8],slots_n,shot_sectors,cur_slot,combo_save,card_flags; } hook_cfg;
static uint32_t speed_sel,speed_div,slow_sound,vpak_in,vpak_ch,thumb_ready,thumb_buf[THUMB_SECTOR_BYTES/4];
static uint32_t states[256],locked,reads,fail_index;
static unsigned count=8;
static int borrowed_mode(void){return locked;}
static uint8_t test_switch;
static volatile uint8_t *digital_switch(void){return &test_switch;}
static unsigned card_info(unsigned k,uint32_t *st,uint32_t *d,uint32_t *t){
    assert(k<count); *st=states[k];
    if(d)*d=k==3?0:0x00261222;
    if(t)*t=0x00162300 + k*0x100;
    return 1;
}
static void vi_frz_service(void){}
static unsigned cd_thumb_slot;
static int sd_read_head(unsigned k){assert(k<256);reads++;cd_thumb_slot=k;return 1;}
static void dcache_writeback_all(void){}
static uint8_t saved[THUMB_SECTOR_BYTES];
static uint32_t st_flags;
#define st_hdr (*(struct test_head *)&st_flags)
struct test_head{uint32_t flags;};
#if SC64SS_CARD_DIRECT
static uint32_t bounce_buf[8192/4],transfers;
static int cd_begin(unsigned slot,int write){assert(slot==cd_thumb_slot&&!write);transfers=0;return 1;}
static int cd_xfer(unsigned sector,uint32_t addr,unsigned len,int write){
    assert((uintptr_t)bounce_buf==addr&&!write&&len*512u<=sizeof(bounce_buf));
    unsigned off=sector*512u-STATE_THUMB_OFF;
    assert(off<sizeof(thumb_buf) && (len-1)*512u<sizeof(thumb_buf)-off);
    assert(off==transfers++*sizeof(bounce_buf));
    memset(bounce_buf,0,sizeof(bounce_buf));
    unsigned size=sizeof(thumb_buf)-off;
    memcpy(bounce_buf,saved+off,size>sizeof(bounce_buf)?sizeof(bounce_buf):size);
    return 1;
}
#else
static uint32_t bounce_buf[4096/4],fault;
static int pi_dma(uint32_t addr,uint32_t cart,uint32_t len,int write){
    assert((uintptr_t)bounce_buf==addr && !(len&15u) && len<=sizeof(bounce_buf));
    if(fault)return 0;
    int live=cart>=THUMB_LIVE_PI;
    unsigned off=cart-(live?THUMB_LIVE_PI:SLOT_SCRATCH_PI+STATE_THUMB_OFF);
    assert(off<THUMB_BYTES && off+len<=THUMB_BYTES);
    uint8_t *p=(live?(uint8_t *)thumb_buf:saved)+off;
    if(write)memcpy(p,bounce_buf,len);else memcpy(bounce_buf,p,len);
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
#undef st_hdr
#define MENU_CAM_ROW 1u
#define MENU_MAX_ROWS 8u
#define SLX_CARD 0u
#define ST_OK 0
static uint32_t menu_opens,menu_saves,menu_loads,stash_len=1,st_suspend,st_slot,st_card,st_dma_ticks,st_view,sd_pending_slot,sd_state,pif_stick_x,pif_stick_y,step_prev;
static unsigned exits,deletes,bound,fail_save;
#define card_count() count
#define crumb(...) ((void)0)
static int slx_rd(unsigned i,uint32_t *st){
    assert(i/12<count);
    *st=states[i/12];return !fail_index;
}
#define frame_stash() ((void)0)
#define pak_live_from_cfg() ((void)0)
#define pak_try_move(x) ((void)(x),1)
#define sd_service() ((void)0)
static uint32_t c0_count(void){static uint32_t ticks;return ticks+=1000000u;}
#define c0_set_compare(x) ((void)(x))
#define slot_patch_clean_frame(b) ((void)(b))
#define rom_write_set(x) ((void)0)
#define card_bind(a,b,c) (assert((a)<count),bound=(a)+1u)
#define card_delete(n) (deletes++,states[n]=0,1)
#define state_do_save(cause,mi) save(cause,mi)
#define menu_exit() (exits++,0)
static unsigned mirror_failure;
#define sd_write_card2(...) (!mirror_failure)
static uint32_t st_pair;static unsigned tagged;
static unsigned st_view_live;
static struct stamp {unsigned flags;} header;
static unsigned save(unsigned cause,unsigned mi){
    (void)cause;(void)mi;tagged=st_pair;
    struct stamp *h=&header;
#include "stamp.inc"
    assert((h->flags&1u) && (!!(h->flags&4u))==!!st_suspend);
    if(tagged)assert(tagged==count && slot_pair_matches(h->flags,count));
    else assert(!(h->flags&8u));
    return fail_save;
}
#define card_set(k,...) (states[k]=3|(tagged?8u:0u))
static const unsigned *in;static size_t remaining;
static int pad_dma_poll(uint32_t *b){assert(remaining);--remaining;*b=*in++;return 1;}
#define STATE_OP_EXIT 10u
#define STATE_OP_SAVE 1u
static uint32_t st_pending;
#include "input.inc"
static const char *feedback;
static void feedback_show(const char *s){ feedback=s; }
#include "feed.inc"
#define state_done(result) do{assert((result)==fail_save);st_pair=0;}while(0)
static void quick_save(unsigned slot) {
    unsigned cause=0,mi=0;
    st_card=slot;st_slot=1;feedback=NULL;
#include "fast.inc"
}

/* Stress the actual capture loop with a changing frame. Every 256 cells
 * cover the entire RGB332 space. Unselected pixels contain unrelated noise. */
static void color_stress(void) {
    _Static_assert(THUMB_BYTES==12288 && sizeof(thumb_buf)==THUMB_BYTES,"fixed RGB332 size");
    uint32_t seed=0x5EED;
    for(unsigned b=2;b<=4;b+=2)for(unsigned pass=0;pass<32;pass++) {
        unsigned w=(pass&1)?320:640,h=w*3/4;
        screen=(struct ov_screen){.fb=(uintptr_t)(mem+1),.width=w,.vis=w,.height=h,.bpp=b,.scale=w/320};
        for(unsigned i=0;i<w*h*b/4;i++)mem[i+1]=(seed=1664525u*seed+1013904223u);
        for(unsigned y=0;y<THUMB_H;y++)for(unsigned x=0;x<THUMB_W;x++) {
            unsigned k=((2*y+1)*h/(2*THUMB_H))*w+(2*x+1)*w/(2*THUMB_W);
            unsigned c=(y*THUMB_W+x+pass*37u)&255;
            if(b==2)((volatile uint16_t*)(mem+1))[k]=thumb_5551(c);
            else mem[k+1]=((c&224u)<<24)|((c&28u)<<19)|((c&3u)<<14)|255u;
        }
        thumb_capture();
        assert(thumb_ready);
        for(unsigned i=0;i<THUMB_BYTES;i++)
            assert(((uint8_t*)thumb_buf)[i]==((i+pass*37u)&255));
#if !SC64SS_CARD_DIRECT
        thumb_store(SLOT_SCRATCH_PI);
        assert(!memcmp(saved,thumb_buf,THUMB_BYTES));
#endif
    }
    puts("RGB332: 64 noisy frames, 16/32-bit, 320/640, all 256 codes, 12288 bytes per image OK.");
}
static void init(unsigned w,unsigned vis,unsigned h,unsigned bpp) {
    memset(mem,0xBB,sizeof(mem));
    screen=(struct ov_screen){.fb=(uintptr_t)(mem+1),.width=w,.vis=vis,.height=h,.bpp=bpp,.scale=vis>=512?2:1};
    thumb_capture();
    assert(thumb_ready);
    /* Uniform gray in both framebuffer depths, including last pixel. */
    unsigned color=bpp==4?thumb_pack32(0xbbbbbbbb):thumb_pack16(0xbbbb);
    for(unsigned i=0;i<THUMB_BYTES;i++)assert(((uint8_t*)thumb_buf)[i]==color);
    st_flags=3;
    thumb_store(SLOT_SCRATCH_PI);
#if SC64SS_CARD_DIRECT
    for(unsigned i=THUMB_BYTES;i<THUMB_SECTOR_BYTES;i++)assert(!((uint8_t*)thumb_buf)[i]);
#else
    assert(!memcmp(saved,thumb_buf,THUMB_BYTES));
    fault=1;thumb_store(SLOT_SCRATCH_PI);assert(st_flags==1);
    thumb_capture();assert(!thumb_ready);fault=0;thumb_capture();
#endif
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
        saved[i*2]=col>>8;saved[i*2+1]=col;
        for(int yy=y*8/5;yy<(y+1)*8/5;yy++)
            for(int xx=x*8/5;xx<(x+1)*8/5;xx++)
                ((uint8_t *)thumb_buf)[yy*THUMB_W+xx]=thumb_pack16(col);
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
    hook_cfg.combo_save=lang?0x0034:0x0830;hook_cfg.spare=lang|4;hook_cfg.shot_sectors=1;vpak_in=1;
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
    if(preview)dump("legacy");
    for(unsigned j=0;j<THUMB_V15_BYTES;j++)saved[j]=(unsigned char)(j&255);
    states[0]=3|SLX_V15;
    ui.shown=SLX_NONE;
    ig_action(&ui,0,0,5,0,8,0,7,vr,0,states[0],&head,0);
    memcpy(saved,thumb_buf,THUMB_BYTES);
    states[0]=3|SLX_RGB332;
    ui.shown=SLX_NONE;
    ig_action(&ui,0,0,5,0,8,0,7,vr,0,states[0],&head,0);
    if(preview){
        dump("estados");
        unsigned bottom=1+(ui.y+ui.h-16)*w+ui.x;
        assert(mem[bottom+10]==ui.colors[IG_A] && mem[bottom+ui.w-72]==ui.colors[IG_B]);
        assert(mem[bottom+10+ui.w/3]==ui.colors[IG_DIM]);
        ig_action(&ui,0,0,5,0,8,0,7,vr,5,states[0],&head,0);
        dump("borrar-directo");
    }
    for(unsigned c=1;c<=6;c++)ig_action(&ui,0,0,5,0,8,0,7,vr,c,states[0],&head,0);
    assert(reads==1);
    count=2;
    ig_action(&ui,0,0,5,0,2,0,7,6,0,states[0],&head,0);
    if(preview)dump("slots");
    unsigned zoom=ui.w>=260&&ui.h>=196?256:ui.w>=244 && ui.h>=184?240:ui.h>=154?200:176;
    ig_preview(&ui,0,states[0],0,&head,zoom,1);
    if(preview)dump("zoom");
    ig_begin(&ui,&screen);
    states[0]=0;
    ig_action(&ui,0,0,5,1,2,0,7,6,0,0,&head,0);
    if(preview)dump("inicial");
    states[0]=3;
    ig_action(&ui,0,0,5,2,2,0,7,6,0,0,&head,0);
    if(preview)dump("inactivo");
    assert(ui.gap==1);
    ig_action(&ui,0,0,5,5,2,0,7,6,0,0,&head,0);
    assert(ui.gap==SLX_NONE);
    states[1]=11;
    ig_action(&ui,0,0,5,1,2,0,7,6,0,11,&head,IG("Saved. +2 on restart if space allows.","Guardado. +2 al reiniciar si hay espacio."));
    if(preview)dump("guardado");
    ig_action(&ui,0,0,5,2,2,0,7,6,0,0,&head,0);
    if(preview)dump("activar");
    ig_action(&ui,0,0,5,2,2,0,7,6,7,0,&head,0);
    if(preview)dump("ampliar");
    assert(ui.gap==3);
    states[1]=0;count=8;
    for(unsigned g=0;g<8;g++){
        ig_action(&ui,1,g,5,0,8,0,8,vr,0,states[0],&head,0);
        if(preview&&g==4)dump("memory");
        if(preview&&g==7)dump("juego");
        if(preview&&g==5)dump("velocidad");
    }
    test_switch=1;
    ig_action(&ui,1,3,4,0,8,0,5,vr,0,states[0],&head,0);
    if(preview){
        /* The two-slot modal draws across the separator. Its orange
           warning must not survive between the controls and thumbnail. */
        for(unsigned y=24;y<ui.h-39;y++)for(unsigned x=ui.w-97;x<ui.w-92;x++)
            assert(mem[1+(ui.y+y)*screen.width+ui.x+x]==ui.colors[IG_BG]);
        dump("cruceta");
    }
    test_switch=0;
    ig_action(&ui,1,2,5,0,8,0,6,vr,5,states[0],&head,0);
    if(preview)dump("borrado");
    ig_action(&ui,1,0,5,0,8,0,6,vr,2,states[0],&head,0);
    if(preview){
        assert(mem[1+(ui.y+ui.h-16)*w+ui.x+36]==ui.colors[IG_RED]);
        dump("salida");
    }
    ig_action(&ui,1,0,4,0,8,0,5,vr,0,states[0],&head,0);
    if(preview){
        unsigned reds=0;
        for(unsigned j=ui.y+23;j<ui.y+46;j++)for(unsigned i=ui.x+112;i<ui.x+136;i++)
            reds+=mem[1+j*w+i]==ui.colors[IG_RED];
        assert(reds>20);
        dump("opciones");
    }
    ig_action(&ui,0,0,5,1,8,0,7,vr,0,0,&head,0);
    count=256;
    ig_action(&ui,0,0,5,255,256,256-vr,7,vr,0,states[255],&head,0);
    ig_action(&ui,0,0,5,0,0,0,7,vr,0,0,&head,0);
    count=8;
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
    color_stress();
    for(unsigned i=0;i<256;i++)assert(thumb_pack16(thumb_5551(i))==i);
    for(unsigned i=0;i<65536;i+=2){
        unsigned rgb=((i&0xf800u)<<16)|((i&0x7c0u)<<13)|((i&0x3eu)<<10);
        assert(thumb_pack16(i)==thumb_pack32(rgb));
    }
    states[0]=3;states[2]=3|SLX_RESIDENT;states[3]=1;states[255]=3;
    for(unsigned b=2;b<=4;b+=2)for(unsigned l=0;l<=ES;l+=ES){
        render(256,256,160,b,l);render(320,320,240,b,l);render(640,490,440,b,l);
        render(512,512,320,b,l);render(640,640,240,b,l);render(640,640,480,b,l);
    }
    init(320,320,240,2);hook_cfg.spare=ES;
    assert(!RUN(0,2,2,2|A,2|Z,0,B)&&!menu_saves&&!menu_loads);
    assert(!RUN(A,0,B));assert(!RUN(0,D|Z,B));assert(!RUN(0,CD|A,B));
    assert(!RUN(0,U|A,B));assert(!RUN(0,Z,B,0,B));assert(!menu_saves&&!menu_loads);
    assert(RUN(0,A,0)==1&&bound==1&&!st_view);
    assert(!RUN(0,CR,B,0,B)&&!bound&&!deletes&&!st_view);
    assert(!RUN(0,D,CR,B)&&!bound&&!deletes); /* empty */
    assert(!RUN(0,CR|Z,B)&&!menu_saves&&!deletes);
    assert(!RUN(0,CR|A,B)&&!bound&&!deletes);
    assert(!RUN(0,CR,CR|A,0,A|B,0,B)&&!deletes);
    assert(!RUN(0,D|CR,B)&&!deletes);
    assert(!RUN(0,CR,0,A,0,B)&&!bound&&!st_view&&deletes==1&&!states[0]);
    states[0]=3;deletes=0;
    puts("C-right: confirm, cancel, empty, chord, movement and zoom guards OK.");
    assert(!RUN(0,Z,A,B)&&menu_saves==1&&bound==1);
    assert(!RUN(0,D,Z,B)&&menu_saves==2&&bound==2);
    assert(RUN(0,R,U,A)==3);
    assert(!RUN(0,L,D,0,D,A,B,0,B)&&!deletes);
    assert(!RUN(0,L,D,0,D,A,0,A,B)&&deletes==1&&!states[0]);
    /* Both layouts open at EXIT. Re-entering Options resets the cursor,
       including after a cancelled delete or toggling the D-pad. */
    for(unsigned pak=0;pak<=4;pak+=4)for(locked=0;locked<=1;locked++){
        hook_cfg.spare=ES|pak;
        assert(!RUN(0,R,A,B,0,B)&&!exits&&!speed_sel);
        assert(!RUN(0,L,D,0,D,0,D,A,B)&&test_switch);
        assert(!RUN(0,R,D,0,D,0,D,0x0100,B)&&!test_switch);
        assert(!RUN(0,R,D,L,R,A,B,0,B)&&!exits);
        assert(RUN(0,L,U,A)==3);
    }
    locked=0;hook_cfg.spare=ES|0x04000000u;
    assert(!RUN(0,R,U,0,U,0,U,A,START)&&speed_sel==1);
    assert(!RUN(0,R,U,0,U,A,START)&&slow_sound==1);
    hook_cfg.spare=ES;
    puts("Options: Exit first, Save and exit, Delete, D-pad on/off, optional Pak, conditional speed and sound, free camera OK.");
    locked=1;
    assert(!RUN(0,D,0,D,A,B,0,B)&&!bound);
    assert(!RUN(0,R,A,B,0,B)&&!exits);
    assert(!RUN(0,R,A,0,A,B)&&exits==1);
    assert(!RUN(0,R,D,A,0,A,B)&&exits==2&&menu_saves==3&&!st_suspend);
    assert(RUN(0,L,U,A)==3);
    st_pending=STATE_OP_EXIT;
    assert(!RUN(0x3004,0x3004,START,0,B,0,B)&&exits==2);
    assert(!RUN(0x3004,0,A|B,0,B)&&exits==2);
    assert(!RUN(0x3004,0,B,0,B)&&exits==2);
    assert(!RUN(0x3004,0,START,0,B)&&exits==3);
    assert(!RUN(0x3004,0,A,0,B)&&exits==4);
    st_pending=0;
    count=2;states[0]=1;states[1]=0;
    assert(slot_rows(0)==0 && slot_rows(1)==1 && slot_rows(2)==6 && slot_rows(4)==6 && slot_rows(6)==8);
    for(unsigned n=2;n<=254;++n) {
        assert(slot_rows(n)<=256 && slot_rows(n)>=n+2 && !((slot_rows(n)-n)&1));
        for(unsigned j=0;j<n;++j) {
            count=n;memset(states,1,n*sizeof(states[0]));states[j]=0;
            assert(pair_offer(n,j));
            assert(card_gap(n,SLX_NONE)==j);
            states[(j+1)%n]=0;
            assert(!pair_offer(n,j));
        }
    }
    memset(states,0,sizeof(states));count=2;states[0]=1;
    assert(slot_rows(254)==256 && slot_rows(255)==255 && slot_rows(256)==256);
    assert(pair_offer(count,1) && !pair_offer(count,0));
    unsigned before_menu=menu_opens;
    fail_save=1;quick_save(1);assert(!states[1] && !st_pair && !strcmp(feedback,"SAVE FAILED"));
    fail_save=0;quick_save(1);assert(states[1]==11 && !st_pair && strstr(feedback,"+2"));
    states[1]=0;mirror_failure=1;quick_save(1);assert(!strcmp(feedback,"CHECK SD"));
    states[0]=states[1]=mirror_failure=0;quick_save(0);assert(states[0]==3 && !strstr(feedback,"+2"));
    assert(before_menu==menu_opens && !st_pair);
    puts("Quick save: ordinary, automatic last, exact header, save and SD mirror failures OK.");
    fail_index=1;assert(!pair_offer(count,1));fail_index=0;
    hook_cfg.card_flags=2;assert(!pair_offer(count,1));hook_cfg.card_flags=0;
    unsigned loads0=menu_loads,saves0=menu_saves,del0=deletes;
    assert(!RUN(0,D,0,D,Z,CR,B) && !bound);
    assert(!RUN(0,D,0,D,Z|A,CR,B) && !bound);
    assert(!RUN(0,U,A,Z,B) && !bound);
    assert(!RUN(0,D,0,D,R,D,A,0,A,B) && !bound);
    assert(!RUN(0,D,0,D,R,D,0,D,A,B) && deletes==del0);
    assert(!RUN(0,CD,Z,CR,A,B) && !bound);
    assert(menu_saves==saves0 && menu_loads==loads0 && !states[1]);
    assert(!RUN(0,D,0,D,A,Z,B) && states[1]==11 && tagged==2 && !st_pair && bound==2);
    assert(!RUN(0,D,Z,A,B) && states[1]==11 && tagged==2);
    assert(!RUN(0,D,0,D,A,0,B,0,B) && exits==4 && !bound);
    assert(!RUN(0,D,0,D,A,0,A,B,0,B) && exits==4 && !bound);
    assert(!RUN(0,D,0,D,A,0,A,0,A,B) && exits==5 && !bound);
    states[1]=0;
    assert(!RUN(0,D,R,D,A,0,B,0,B) && !states[1] && !st_suspend && exits==5);
    assert(!RUN(0,D,R,D,A,0,A,B) && states[1]==11 && !st_suspend && exits==6);
    fail_save=1;states[1]=0;
    assert(!RUN(0,D,Z,B) && !st_pair && !states[1]);
    fail_save=0;mirror_failure=1;
    assert(!RUN(0,D,R,D,A,0,A,B) && exits==6 && !st_suspend && !st_pair);
    states[1]=0;mirror_failure=0;count=4;states[2]=states[3]=3;
    assert(!RUN(0,D,Z,B) && states[1]==11 && tagged==4);
    count=6;states[4]=states[5]=0;
    assert(!RUN(0,CD,A,Z,B) && bound==5 && !tagged);
    assert(!RUN(0,CD,A,Z,B) && bound==6 && tagged==6);
    count=256;states[1]=0;
    assert(!pair_offer(count,1) && !pair_offer(255,1) && !pair_offer(1,0));
    puts("IGR: 6 rows, jump to free, inactive guards, paired restart, exit confirmation, suspend, failure, upper bound OK.");
    count=0;assert(!RUN(0,Z,A,R,D,A,B)&&!bound);
    assert(RUN(0,R,U,A)==3);
    printf("IGR path %s. ",SC64SS_CARD_DIRECT?"card-direct":"regular");
    puts("IGR OK. 24 display cases including overscan, 16/32-bit, ES/EN, saved/live images, SD cache, simultaneous input, save, load, cancel, delete, suspend, exit and camera.");
    return 0;
}
