/* Real cartridge reader and renderer, mock clock/audio/RDP, actual browser ZIPs.
 * All assets in the working directory are disposable test data. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#include <libspng/spng/spng.h>
#include "settings.h"
#include "cover_cache.h"
#include "es_xml.h"
#include "es_jpeg.h"
typedef struct {void *buffer; int fmt,width,height,stride;} surface_t;
enum { FMT_RGBA16=2, FMT_CI8=9, TLUT_RGBA16=2, FILTER_BILINEAR=2 };
typedef struct {float scale_x,scale_y; bool filtering;} rdpq_blitparms_t;
#define surface_make(p,f,w,h,s) ((surface_t){p,f,w,h,s})
#define surface_get_format(p) ((p)->fmt)
#define rspq_wait() ((void)0)
#define ui_components_boxart_forget_focus() ((void)0)
static bool ready=true;
static unsigned pumps,draws,uploads,depth,flushes;
static uint32_t clock_ms=UINT32_MAX-20;
static const void *dirty[2];
static unsigned dirty_size[2];
static int mode;
static unsigned char palette[512];
static cover_work_t workspace;
static void data_cache_hit_writeback_invalidate(void *p,unsigned n) {
    assert(flushes<2);
    dirty[flushes]=p; dirty_size[flushes++]=n;
}
static uint32_t get_ticks_ms(void){return clock_ms++;}
static bool sound_before_art(void){return ready;}
static void sound_checkpoint(void){pumps++;}
static void rdpq_mode_push(void){assert(!depth && mode==-1); depth++;}
static void rdpq_set_mode_standard(void){assert(depth==1);mode=0;}
static void rdpq_mode_filter(int f){assert(f==FILTER_BILINEAR);}
static void rdpq_mode_alphacompare(int a){assert(a==1);}
static void rdpq_mode_tlut(int tlut){assert(!mode && tlut==TLUT_RGBA16);mode=tlut;}
static void rdpq_tex_upload_tlut(uint16_t *p,int first,int count){
    assert(mode==TLUT_RGBA16 && !first && count==256 && !((uintptr_t)p&7));
    memcpy(palette,p,512); uploads++;
}
static void rdpq_tex_blit(const surface_t *s,int x,int y,const rdpq_blitparms_t *args) {
    bool ci=s->fmt==FMT_CI8;
    assert(depth==1 && mode==(ci?TLUT_RGBA16:0) && ci==args->filtering);
    assert(args->scale_x==args->scale_y && args->scale_x>0 && x>=0 && y>=0);
    if(ci)assert(!memcmp(palette,(uint8_t*)s->buffer-512,512));
    draws++;
}
static void rdpq_mode_pop(void){assert(depth==1);--depth;mode=-1;}
#define ES_DRAW_TEST 1
typedef struct { char *name; int type,index; } entry_t;
enum { ENTRY_TYPE_EMULATOR=5 };
#include "reader.inc"

static void draw(surface_t s){
    unsigned a=draws,b=uploads;
    mode=-1;
    es_art_draw(&s,5,4,178,170);
    assert(!depth && mode==-1 && draws==a+1 && uploads==b+(s.fmt==FMT_CI8));
}
static surface_t load(const char *dir,const char *name,int lane) {
    bool card=lane==2;
    flushes=0;
    if(card)es_begin(dir,name,1,true,&workspace);
    else es_preview_begin(dir,name,1,&workspace,lane);
    assert(active);
    if(!card){
        ready=false;
        assert(es_step()->busy && !active->img && !active->view.art.buffer);
        ready=true;
    }
    const es_view_t *v;
    unsigned frames=0;
    do{
        unsigned before=pumps;
        uint32_t start=clock_ms;
        v=es_step(); assert(++frames<300 && v);
        if(!active->done) assert(!v->art.buffer);
        if(active->img && active->native && active->bpp==1){
            assert(!active->jpg && !active->png && !active->row);
            assert(pumps>before && (uint32_t)(clock_ms-start)<=13);
            if(!card){
                int pos=active->row_y;
                ready=false;
                assert(es_step()->busy && active->row_y==pos);
                ready=true;
            }
        }
    }while(v->busy);
    surface_t out=v->art;
    if(out.buffer) draw(out);
    es_cancel();
    return out;
}
static surface_t check(const char *dir,const char *stem,int lane){
    char file[512],rom[128];
    snprintf(file,sizeof file,"%s/media/%s.lnra",dir,stem);
    snprintf(rom,sizeof rom,"%s.nes",stem);
    FILE *f=fopen(file,"rb");assert(f);
    unsigned char b[520+200*240];size_t n=fread(b,1,sizeof b,f);assert(fgetc(f)==EOF);fclose(f);
    assert(!memcmp(b,"LNR2",4));
    int w=b[4]*256+b[5],h=b[6]*256+b[7];
    assert(n==520+w*h);
    uint8_t *base=lane?workspace.next.bytes:workspace.focus.bytes;
    memset(base,0x82,COVER_WORK_BYTES);
    surface_t s=load(dir,rom,lane);
    assert(s.buffer==base+512 && s.fmt==FMT_CI8 && s.width==w && s.height==h && s.stride==((w+7)&~7));
    assert(flushes==2 && dirty[0]==base && dirty_size[0]==512);
    assert(dirty[1]==s.buffer && dirty_size[1]==s.stride*h);
    assert(!memcmp(b+8,base,512));
    for(int y=0;y<h;y++) assert(!memcmp(b+520+w*y,base+512+s.stride*y,w));
    for(unsigned i=512+s.stride*h;i<COVER_WORK_BYTES;i++)assert(base[i]==0x82);
    return s;
}
static void emit(const void *p,size_t n){
    FILE *f=fopen("sim/media/Test.lnra","wb");assert(f);
    assert(fwrite(p,1,n,f)==n);assert(!fclose(f));
}
int main(void){
    static unsigned char snapshot[COVER_WORK_BYTES];
    surface_t a=check("ci8","PruebaJPG",0);
    memcpy(snapshot,workspace.focus.bytes,sizeof snapshot);
    surface_t b=check("tall","PruebaPNG",1);
    assert(memcmp(workspace.next.bytes,workspace.focus.bytes,512));
    assert(!memcmp(snapshot,workspace.focus.bytes,sizeof snapshot));
    for(int i=0;i<32;i++){draw(a);draw(b);}
    draw(a);
    for(int lane=0;lane<3;lane++){
        const char *names[]={"Max","Small","Wide","High","Empty"};
        for(unsigned j=0;j<5;j++)check("bounds",names[j],lane);
        check("ci8","PruebaPNG",lane);check("tall","PruebaJPG",lane);
        check("alpha","Árbol",lane);
        for(int w=1;w<=200;w++){
            unsigned char buf[520+200*240]="LNR2";
            int h=w==200?240:9+w%24;
            buf[5]=w;buf[7]=h;
            for(int i=8;i<520+w*h;i++)buf[i]=(i*73+w*37+i/199)&255;
            emit(buf,520+w*h);
            check("sim","Test",lane);
        }
        surface_t old=load("compare/RGBA16","PruebaJPG.nes",lane);
        assert(old.fmt==FMT_RGBA16 && old.buffer && flushes==1);
        surface_t png=load("compare/PNG","PruebaJPG.nes",lane);
        assert(png.fmt==FMT_RGBA16 && png.buffer && flushes==1);
    }
    unsigned char invalid[520+202*241]="LNR2";
    invalid[5]=8;invalid[7]=1;
    size_t sizes[]={0,1,3,7,8,11,519,520,527,529};
    for(size_t j=0;j<sizeof sizes/sizeof *sizes;j++){
        emit(invalid,sizes[j]);assert(!load("sim","Test.nes",0).buffer && !flushes);
    }
    for(int j=0;j<4;j++){
        int w=j==0?201:j==1?0:4,h=j==2?241:j==3?0:1;
        invalid[5]=w;invalid[7]=h;
        emit(invalid,520+w*h); assert(!load("sim","Test.nes",1).buffer && !flushes);
    }
    invalid[5]=8;invalid[7]=1;invalid[3]='3';
    emit(invalid,528);assert(!load("sim","Test.nes",2).buffer && !flushes);
    /* Correctly sized palette but incomplete rows -> try PNG. */
    invalid[3]='2';emit(invalid,524);
    assert(!rename("fallback.png","sim/media/Test.png"));
    for(int i=0;i<3;i++){
        surface_t t=load("sim","Test.nes",i);assert(t.buffer && t.fmt==FMT_RGBA16);
    }
    /* A visible image was published only after both spans were flushed. */
    assert(uploads>600 && pumps>0);
    printf("CI8: 200 widths x 3 destinations, all ZIP palettes/pixels, cache alternation, legacy fallback, malformed data, audio gates and wrap OK (%u draws, %u TLUT binds).\n",draws,uploads);
    return 0;
}
