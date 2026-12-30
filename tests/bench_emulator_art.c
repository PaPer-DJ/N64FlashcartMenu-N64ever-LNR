/* Host-only fixture. Time the identical C decoder (CPU time, no artificial frame wait).
   A frozen clock isolates the hard work cap. Advancing clocks test audio and yield points. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#include <time.h>
#include <libspng/spng/spng.h>
#include "settings.h"
#include "cover_cache.h"
#include "es_xml.h"
#include "es_jpeg.h"
typedef struct {void *buffer; int width,height,stride;} surface_t;
#define surface_make(p,f,w,h,s) ((surface_t){p,w,h,s})
#define rspq_wait() ((void)0)
static bool ready=true;
#define sound_before_art() ready
#define ui_components_boxart_forget_focus() ((void)0)
#define data_cache_hit_writeback_invalidate(p,n) ((void)0)
static uint32_t now,tick;
static uint32_t get_ticks_ms(void){now+=tick;return now;}
static unsigned pumps;
static void sound_checkpoint(void){pumps++;}
typedef struct { char *name; int type,index; } entry_t;
enum { ENTRY_TYPE_EMULATOR=5 };
#include "reader.inc"
static cover_work_t workspace;
static unsigned read_one(const char *rom,int card,unsigned lane,FILE *out) {
    unsigned frames=0;
    memset(&workspace,0x82,sizeof(workspace));
#ifdef NEW_READER
    if(!card) es_preview_begin("sim",rom,1,&workspace,lane);
    else
#endif
    es_begin("sim",rom,1,card,&workspace);
    const es_view_t *v;
    do {v=es_step(); assert(++frames<3000);} while(v && v->busy);
    assert(v);
    if(strstr(rom,"Bad")){
        assert(!v->art.buffer); es_cancel();return frames;
    }
    assert(v->art.buffer);
#ifdef NEW_READER
    if(!card) {
        assert(v->art.buffer==(lane?workspace.next.bytes:workspace.focus.bytes));
        uint8_t *u=lane?workspace.focus.bytes:workspace.next.bytes;
        if(out) for(int i=0;i<COVER_WORK_BYTES;i++)assert(u[i]==0x82);
    }
#endif
    if(out) {
        fprintf(out,"%dx%d\n",v->art.width,v->art.height);
        for(int y=0;y<v->art.height;y++) fwrite((char*)v->art.buffer+y*v->art.stride,2,v->art.width,out);
    }
    es_cancel();return frames;
}
#ifdef NEW_READER
static void timed(const char *rom) {
    tick=1;now=UINT32_MAX-5;
    es_preview_begin("sim",rom,1,&workspace,0);
    ready=false;
    const es_view_t *v=es_step();
    assert(v && v->busy && !v->art.buffer && !active->img);
    ready=true;
    unsigned frames=0;
    do{
        uint32_t before=now,checkpoints=pumps;
        v=es_step();
        assert(v && ++frames<2000 && (now-before)<=13 && pumps>checkpoints);
        if(frames==5) {
            unsigned pos=active->jpg?(unsigned)active->jpg->mcus:(unsigned)active->row_y;
            ready=false;
            assert(es_step()->busy);
            assert(pos==(active->jpg?(unsigned)active->jpg->mcus:(unsigned)active->row_y));
            ready=true;
        }
    }while(v->busy);
    /* Small native covers need about twenty 8-row reads, so they may
       finish before the fifth simulated audio yield. */
    assert(v->art.buffer && (frames>5 || active->bpp==2));
    es_cancel();tick=0;
}
#endif
int main(int argc,char **argv){
    assert(argc>=3);
    FILE *f=fopen(argv[1],"wb");assert(f);
    for(int k=2;k<argc;k++) {
        unsigned n=read_one(argv[k],0,0,f);
        read_one(argv[k],0,1,f);
        read_one(argv[k],1,1,f);
        if(k>3)continue;
        int runs=10;
        clock_t t=clock();
        for(int i=0;i<runs;i++)read_one(argv[k],0,i%2,NULL);
        double micros=(double)(clock()-t)*1e6/(runs*CLOCKS_PER_SEC);
        printf("%s %u %.1f\n",argv[k],n,micros);
    }
#ifdef NEW_READER
    timed(argv[2]);timed(argv[3]);
#endif
    assert(!fclose(f));
    return 0;
}
