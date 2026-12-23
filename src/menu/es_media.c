/* One selected ROM, one bounded decoder. Buffers belong exclusively to Files
 * or to the launch dialog. Neither decoder owns the gallery's work lanes. */
#include <libdragon.h>
#include <libspng/spng/spng.h>
#include "sound.h"
#include "es_media.h"
#include "es_xml.h"
#include "es_jpeg.h"
#include "views/hub.h"
#ifdef __mips__
#pragma GCC optimize ("Os")
#endif
_Static_assert(ES_ART_BYTES<=sizeof(cover_work_t),"card texture budget");
_Static_assert(152*168*2<=COVER_WORK_BYTES,"thumbnail texture budget");
typedef struct {
    FILE *xml,*img;
    spng_ctx *png;
    es_jpg_t *jpg;
    uint8_t *row;
    const char *rom,*dir;
    cover_work_t *work;
    es_xml_t parser;
    es_view_t view;
    surface_t dst;
    int mode,attempt,sw,sh,next_y;
    uint16_t src_x[200];
    int row_y,source_y,bpp;
    bool card,done,second,native;
} reader_t;
static reader_t *active;

static void close_image(reader_t *r) {
    if(r->png) spng_ctx_free(r->png);
    if(r->img) fclose(r->img);
    free(r->jpg); free(r->row);
    r->native=false; r->png=NULL; r->row=NULL; r->img=NULL; r->jpg=NULL;
}
void es_cancel(void) {
    if(!active) return;
    if(active->xml) fclose(active->xml);
    close_image(active);
    if(active->view.art.buffer) rspq_wait();
    free(active); active=NULL;
}
static FILE *open_relative(reader_t *r,const char *name) {
    char path[840];
    if(!name || !*r->dir) return NULL;
    int n=snprintf(path,sizeof(path),"%s%s%s",r->dir,r->dir[strlen(r->dir)-1]=='/'?"":"/",name);
    return n>0 && n<(int)sizeof(path)?fopen(path,"rb"):NULL;
}
void es_begin(const char *dir,const char *rom,int mode,bool card,cover_work_t *work) {
    es_cancel();
    if((unsigned)mode>=EMU_ART_COUNT) mode=EMU_ART_FRONT;
    if((!card && !mode) || !dir || !rom || !work) return;
    reader_t *r=active=calloc(1,sizeof(reader_t));
    if(!r) return;
    r->dir=dir; r->rom=rom; r->mode=mode; r->card=card; r->work=work;
    if(card) r->xml=open_relative(r,"gamelist.xml");
    if(!mode) r->done=true;
    else {
        rspq_wait();
        ui_components_boxart_forget_focus();
    }
}
void es_preview_begin(const char *dir,const char *rom,int mode,cover_work_t *work,int lane) {
    es_begin(dir,rom,mode,false,work);
    if(active) active->second=lane==1;
}
static void read_xml(reader_t *r) {
    unsigned char chunk[2048];
    size_t n=fread(chunk,1,sizeof(chunk),r->xml);
    es_xml_t *p=&r->parser;
    es_feed(p,chunk,n,r->rom);
    if(p->found) {
#define CLEAN(field,member) do { hub_literal(p->game.field,sizeof(p->game.field),p->game.field); r->view.member=p->game.field; } while(0)
        CLEAN(name,name); CLEAN(desc,description); CLEAN(year,date);
        CLEAN(genre,genre); CLEAN(players,players);
        if(*p->game.studio) CLEAN(studio,developer); else CLEAN(publisher,developer);
#undef CLEAN
    }
    if(!n || p->found) { fclose(r->xml); r->xml=NULL; }
}

static bool open_image(reader_t *r,const char *file) {
    r->img=open_relative(r,file);
    if(!r->img) return false;
    int magic=fgetc(r->img);
    if(fseek(r->img,0,SEEK_SET)) return false;
    if(magic=='L') {
        /* LNR1 = big-endian width, height, then unpadded RGBA5551 scanlines.
           Refuse malformed files and try the original art in the same folder. */
        uint8_t header[8];
        if(fread(header,1,8,r->img)!=8 || memcmp(header,"LNR1",4)) return false;
        r->sw=(header[4]<<8)|header[5]; r->sh=(header[6]<<8)|header[7];
        if(r->sw<1 || r->sw>200 || r->sh<1 || r->sh>184 ||
           fseek(r->img,0,SEEK_END) || ftell(r->img)!=8L+2*r->sw*r->sh ||
           fseek(r->img,8,SEEK_SET)) return false;
        r->native=true; r->bpp=2;
        r->row=malloc(r->sw*2*8);
        if(!r->row) return false;
    } else if(magic==0xff) {
        r->jpg=calloc(1,sizeof(*r->jpg));
        if(!r->jpg || !ej_open(r->jpg,r->img)) return false;
        r->sw=r->jpg->w; r->sh=r->jpg->h;
    } else if(magic==137) {
        spng_ctx *p=r->png=spng_ctx_new(0);
        struct spng_ihdr h;
        if(!p || spng_set_image_limits(p,2048,2048) ||
           spng_set_chunk_limits(p,64*1024,64*1024) ||
           spng_set_png_file(p,r->img) || spng_get_ihdr(p,&h) || h.interlace_method) return false;
        /* For plain RGB8 avoid expanding every pixel of a large image to
         * RGBA before selecting the few samples the texture can display. */
        struct spng_trns trns;
        bool rgb=h.color_type==SPNG_COLOR_TYPE_TRUECOLOR && h.bit_depth==8 &&
                 spng_get_trns(p,&trns)==SPNG_ECHUNKAVAIL;
        r->bpp=rgb?3:4;
        /* Leave plain RGB/RGBA scanlines in their source format. Only
         * convert the selected texels, keeping transparency and CRC checks. */
        bool raw=rgb || (h.color_type==SPNG_COLOR_TYPE_TRUECOLOR_ALPHA && h.bit_depth==8);
        if(spng_decode_image(p,NULL,0,raw?SPNG_FMT_PNG:SPNG_FMT_RGBA8,
             SPNG_DECODE_PROGRESSIVE|(raw?0:SPNG_DECODE_TRNS))) return false;
        r->sw=h.width; r->sh=h.height;
        r->row=malloc(r->sw*r->bpp);
        if(!r->row) return false;
    } else return false;
    int w=r->card?200:152,h=r->card?184:168;
    if(r->sw*h>r->sh*w) h=(r->sh*w+r->sw-1)/r->sw;
    else w=(r->sw*h+r->sh-1)/r->sh;
    if(w>r->sw) w=r->sw;
    if(h>r->sh) h=r->sh;
    uint8_t *out=r->card?(uint8_t*)r->work:
                 r->second?r->work->next.bytes:r->work->focus.bytes;
    r->dst=surface_make(out,FMT_RGBA16,w,h,cover_stride(w));
    r->next_y=r->row_y=r->source_y=0;
    if(r->png || r->native) for(int x=0;x<w;x++) r->src_x[x]=(x*r->sw/w)*r->bpp;
    return true;
}
/* Eight rows per step, so even a direct copy yields to streaming audio. */
static int native_rows(reader_t *r) {
    int w=r->dst.width,h=r->dst.height,rows=r->sh-r->row_y;
    if(rows>8) rows=8;
    size_t bytes=rows*r->sw*2;
    if(fread(r->row,1,bytes,r->img)!=bytes) return -1;
    for(int y=0;y<rows;y++,r->row_y++) {
        if(r->row_y!=r->source_y || r->next_y>=h) continue;
        const uint8_t *s=r->row+y*r->sw*2;
        uint16_t *d=(uint16_t*)((uint8_t*)r->dst.buffer+r->next_y*r->dst.stride);
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        if(w==r->sw) memcpy(d,s,w*2);
        else
#endif
        for(int x=0;x<w;x++) {
            const uint8_t *p=s+r->src_x[x];
            d[x]=(uint16_t)((p[0]<<8)|p[1]);
        }
        r->source_y=(++r->next_y*r->sh)/h;
    }
    return r->row_y==r->sh ? (r->next_y==h?1:-1) : 0;
}
static int png_row(reader_t *r) {
    int code=spng_decode_row(r->png,r->row,r->bpp*r->sw);
    if(code!=SPNG_OK && code!=SPNG_EOI) return -1;
    int w=r->dst.width,h=r->dst.height;
    /* Non-interlaced input only. Decode scanlines serially for PNG filters. */
    if(r->row_y++==r->source_y && r->next_y<h) {
        uint16_t *d=(uint16_t*)((uint8_t*)r->dst.buffer+r->next_y*r->dst.stride);
        for(int i=0;i<w;i++) {
            const uint8_t *p=r->row+r->src_x[i];
            d[i]=((p[0]>>3)<<11)|((p[1]>>3)<<6)|((p[2]>>3)<<1)|(r->bpp==3 || p[3]>=96);
        }
        r->source_y=(++r->next_y*r->sh)/h;
    }
    return code==SPNG_EOI ? (r->next_y==h?1:-1) : 0;
}
static void next_file(reader_t *r) {
    /* A direct name match retains priority for Front and Mix2. Explicit
       Wheel mode first tries the logo, even on a mixed collection. XML
       hints remain card-only and never require parsing XML while browsing. */
    enum { ROOT, FRONT, MIX, WHEEL, IMAGE_HINT, LOGO_HINT, SOURCES };
    static const char *const dirs[]={"","box2dfront/","mix2/","wheel/"};
    static const char *const extensions[]={"lnra","png","jpg","jpeg"};
    enum { EXT_COUNT=sizeof(extensions)/sizeof(extensions[0]) };
    static const uint8_t order[EMU_ART_COUNT][SOURCES]={
        [EMU_ART_FRONT]={ROOT,FRONT,MIX,IMAGE_HINT,WHEEL,LOGO_HINT},
        [EMU_ART_MIX]={ROOT,MIX,FRONT,IMAGE_HINT,WHEEL,LOGO_HINT},
        [EMU_ART_WHEEL]={WHEEL,LOGO_HINT,ROOT,FRONT,MIX,IMAGE_HINT}
    };
    while(r->attempt<SOURCES*EXT_COUNT) {
        int step=r->attempt,src=order[r->mode][step/EXT_COUNT];
        if(src==IMAGE_HINT || src==LOGO_HINT) {
            if(r->xml) return;
            r->attempt+=EXT_COUNT;
            if(!r->parser.found) continue;
            const char *p=es_relative(src==LOGO_HINT?r->parser.game.wheel:r->parser.game.image);
            if(!p) continue;
            if(!open_image(r,p)) close_image(r);
            return;
        }
        char buf[360];
        const char *end=strrchr(r->rom,'.');
        if(!end || end-r->rom>255) break;
        snprintf(buf,sizeof(buf),"media/%s%.*s.%s",dirs[src],(int)(end-r->rom),r->rom,extensions[step%EXT_COUNT]);
        r->attempt++;
        if(!open_image(r,buf)) close_image(r);
        return;
    }
    r->done=true;
}
const es_view_t *es_step(void) {
    reader_t *r=active;
    if(!r) return NULL;
    if(r->xml) {
        uint32_t t=get_ticks_ms();
        for(int i=0;i<16 && r->xml;i++) {
            read_xml(r); sound_checkpoint();
            if((uint32_t)(get_ticks_ms()-t)>=5u) break;
        }
    }
    if(!r->done && (r->card || sound_before_art())) {
        /* 3 ms/frame used to stretch a 250 ms decode over ~3 seconds.
         * Yield to audio every 2 ms and after every open, never busy-wait.
         * A slow single FAT read may itself exceed this soft budget. */
        uint32_t start=get_ticks_ms(),service=start;
        int probes=0;
        for(int i=0;i<384 && !r->done;i++) {
            bool opened=!r->img;
            if(opened) {
                if(probes++>=3) break;
                int before=r->attempt;
                next_file(r);
                if(!r->img && before==r->attempt) break; /* Waiting on XML. */
            } else {
                int result=r->native ? native_rows(r) : r->jpg?ej_step(r->jpg,r->dst.buffer,r->dst.width,r->dst.height,r->dst.stride/2):png_row(r);
                if(result) {
                    if(result>0) {
                        data_cache_hit_writeback_invalidate(r->dst.buffer,r->dst.stride*r->dst.height);
                        r->view.art=r->dst;
                        r->done=true;
                    }
                    close_image(r);
                    if(r->done) break;
                }
            }
            uint32_t now=get_ticks_ms();
            if((uint32_t)(now-start)>=(r->card?10u:12u)) break;
            if(opened || (uint32_t)(now-service)>=2u) {
                sound_checkpoint();
                if(!sound_before_art()) break;
                service=get_ticks_ms();
                if((uint32_t)(service-start)>=(r->card?10u:12u)) break;
            }
        }
        sound_checkpoint();
    }
    r->view.busy=r->xml || !r->done;
    return &r->view;
}
