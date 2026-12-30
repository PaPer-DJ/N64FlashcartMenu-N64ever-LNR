/* One selected ROM, one bounded decoder. Buffers belong exclusively to Files
 * or to the launch dialog. Neither decoder owns the gallery's work lanes. */
#include <libdragon.h>
#include <malloc.h>
#include <fatfs/ff.h>
#include <libspng/spng/spng.h>
#include "sound.h"
#include "es_media.h"
#include "es_jpeg.h"
#include "views/hub.h"
#ifdef __mips__
#pragma GCC optimize ("Os")
#endif
/* Keep metadata parsing compact. The JPEG hot loops above retain -O2. */
#include "es_xml.h"
_Static_assert(ES_ART_BYTES<=sizeof(cover_work_t),"card texture budget");
_Static_assert(152*168*2<=COVER_WORK_BYTES,"thumbnail texture budget");
/* A CI8 surface owns the aligned 256-entry RGBA16 TLUT immediately before
 * its pixels. The two preview lanes keep independent palettes. The launch
 * card starts at the same offset as before, below the text workspace. */
enum { CI_BYTES=512, CI_WIDTH=200, CI_HEIGHT=240 };
_Static_assert(CI_BYTES+((CI_WIDTH+7)&~7)*CI_HEIGHT<=COVER_WORK_BYTES,"CI8 preview budget");
_Static_assert(CI_BYTES+((CI_WIDTH+7)&~7)*CI_HEIGHT<=ES_ART_BYTES,"CI8 launch budget");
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
    uint8_t order[12],count; /* six aliases, direct, front and two XML hints */
    uint16_t src_x[200];
    int row_y,source_y,bpp;
    uint8_t *target;
    bool card,done,second,native,direct,lookup,indexed,speculative;
} reader_t;
static reader_t *active;
static struct { surface_t image;const char *name; } handoff;
void es_set_stream(uint8_t *destination,bool speculative) {
    if(active) {
        active->target=destination;
        active->speculative=speculative;
    }
}
/* Card and preview use the identical native CI8 pixels. Preserve them in
 * the first shared lane before borrowing the second lane for text. Never retain a
 * decoder pointer or a downsampled PNG as a full-size card. */
surface_t es_reuse_ci8(const char *rom,surface_t image,cover_work_t *work) {
    uint8_t *base=work->next.bytes,*source=(uint8_t*)image.buffer-CI_BYTES;
    unsigned n=CI_BYTES+image.stride*image.height;
    if(n>COVER_WORK_BYTES)return (surface_t){0};
    rspq_wait();
    if(source!=base) {
        memcpy(base,source,n);
        data_cache_hit_writeback_invalidate(base,n);
    }
    image.buffer=base+CI_BYTES;
    handoff.name=rom;handoff.image=image;
    return image;
}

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
/* The browser list owns the index. Its archive member number is unused for
 * emulator files, so tracking one XML offset costs no extra RAM per ROM.
 * The file is never edited. XML paths are identifiers, not files to open. */
enum { REF_AMBIG=1u<<27, REF_MASK=REF_AMBIG-1 };
static struct {
    entry_t *row;
    int count;
#ifdef FF_DEFINED
    FIL *fp;
    uint32_t key,stamp,length,folder;
#else
    FILE *fp;
#endif
    es_xml_t *parse;
    uint8_t *block;
    bool complete,recovered,bypass;
} catalog;
void es_catalog_pause(void) {
#ifdef FF_DEFINED
    if(catalog.fp) { f_close(catalog.fp);free(catalog.fp); }
#else
    if(catalog.fp)fclose(catalog.fp);
#endif
    catalog.fp=NULL;
    free(catalog.block);catalog.block=NULL;
}
void es_catalog_bind(entry_t *list,int entries) {
    es_catalog_pause();
    free(catalog.parse); catalog.parse=NULL;
    handoff.name=NULL;
    catalog.row=NULL;catalog.count=0;catalog.complete=false;
    catalog.bypass=catalog.recovered=false;
    for(int i=0;i<entries;i++) if(list[i].type==ENTRY_TYPE_EMULATOR) {
        if(!catalog.row)catalog.row=list+i;
        list[i].index=0;
        catalog.count++;
    }
}
/* ROMs are already consecutive and sorted by strcasecmp. Look up a
 * prefix including the last dot, then compare the entire stem. */
static int lower_name(const char *name,int len) {
    int a=0,b=catalog.count;
    while(a<b) {
        int mid=(a+b)/2;
        if(strncasecmp(catalog.row[mid].name,name,len)<0)a=mid+1; else b=mid;
    }
    return a;
}
static void catalog_record(es_xml_t *p) {
    const char *path=p->game.path;
    if(path[0]=='.' && (path[1]=='/' || path[1]=='\\'))path+=2;
    const char *base=path;
    for(const char *s=path;*s;s++)if(*s=='/' || *s=='\\')base=s+1;
    const char *dot=strrchr(base,'.');
    if(!dot || dot==base)return;
    bool archive=!strcasecmp(dot,".zip") || !strcasecmp(dot,".7z");
    int n=archive?(int)(dot-base+1):(int)strlen(base)+1;
    entry_t *hit=NULL;
    for(int i=lower_name(base,n);i<catalog.count;i++) {
        entry_t *e=catalog.row+i;
        if(strncasecmp(e->name,base,n))break;
        if(archive && strchr(e->name+n,'.'))continue;
        if(hit)return; /* Two native ROMs share an archive stem. */
        hit=e;
    }
    if(!hit)return;
    unsigned rank=(archive?1u:3u)+(base==path);
    unsigned old=(unsigned)hit->index>>28;
    if(rank>old)hit->index=(rank<<28)|p->game_at;
    else if(rank==old)hit->index|=REF_AMBIG;
}
static bool xml_path(const char *dir,char path[840]) {
    if(!dir || !*dir)return false;
    int n=snprintf(path,840,"%s%sgamelist.xml",dir,dir[strlen(dir)-1]=='/'?"":"/");
    return n>0 && n<840;
}
static FILE *open_xml(const char *dir,uint32_t pos) {
    char path[840];
    if(!xml_path(dir,path))return NULL;
    FILE *fp=fopen(path,"rb");
    if(fp && pos && fseek(fp,pos,SEEK_SET)) { fclose(fp);fp=NULL; }
    return fp;
}

#ifdef FF_DEFINED
/* Keep offsets only, never pointers into a discarded directory and never
 * XML text. The record's own path is checked again after every seek. */
typedef struct {
    uint32_t key,stamp,length;
    int count;
    int32_t ref[];
} catalog_copy_t;
/* One resident slot per recent collection. The last two words of the
 * on-card record are a version and checksum. Only menu-owned, disposable
 * indexes are replaced. No paths or text are taken from the cache. */
enum { RECENT_MAX=12, INDEX_V1=0x4C4E4901 };
#define INDEX_ROOT "/menu/cache/gamelists"
static catalog_copy_t *recent_xml[RECENT_MAX];

void es_catalog_clear(void) {
    for(int i=0;i<RECENT_MAX;i++){ free(recent_xml[i]);recent_xml[i]=NULL; }
}
static uint32_t name_mix(uint32_t key,const char *s) {
    do key=(key^(uint8_t)*s)*16777619u;while(*s++);
    return key;
}
static unsigned copy_bytes(void) {return sizeof(catalog_copy_t)+catalog.count*4u;}
static uint32_t index_sum(const catalog_copy_t *c) {
    uint32_t h=INDEX_V1;
    const unsigned char *p=(const unsigned char*)c;
    for(unsigned i=0;i<copy_bytes();i++)h=(h^p[i])*16777619u;
    return h;
}
static bool same_catalog(const catalog_copy_t *c) {
    return c->key==catalog.key && c->count==catalog.count &&
           c->length==catalog.length && c->stamp==catalog.stamp;
}
static bool index_file(catalog_copy_t *c,bool save) {
    /* Use the live list size, never a count from the card. Shared file
     * scratch stays off the stack. Write, close and only then promote. */
    char path[64],tmp[64];
    snprintf(path,sizeof path,INDEX_ROOT "/%08X.lni",(unsigned)catalog.folder);
    FIL *f=malloc(sizeof *f);
    if(!f)return false;
    unsigned bytes=copy_bytes()+8;
    uint32_t *tail=(uint32_t*)(c->ref+catalog.count);
    FRESULT err;
    if(save) {
        tail[0]=INDEX_V1;tail[1]=index_sum(c);
        snprintf(tmp,sizeof tmp,INDEX_ROOT "/%08X.tmp",(unsigned)catalog.folder);
        err=f_open(f,tmp,FA_WRITE|FA_CREATE_ALWAYS);
        if(err==FR_NO_PATH && f_mkdir(INDEX_ROOT)==FR_OK)
            err=f_open(f,tmp,FA_WRITE|FA_CREATE_ALWAYS);
    } else err=f_open(f,path,FA_READ);
    sound_checkpoint();
    if(err!=FR_OK) {free(f);return false;}
    bool ok=save || f_size(f)==bytes;
    for(unsigned off=0;ok && off<bytes;) {
        UINT n=bytes-off>4096?4096:bytes-off,done=0;
        uint8_t *p=(uint8_t*)c+off;
        err=save?f_write(f,p,n,&done):f_read(f,p,n,&done);
        ok=err==FR_OK && done==n;
        off+=n;sound_checkpoint();
    }
    if(f_close(f)!=FR_OK)ok=false;
    sound_checkpoint();free(f);
    if(!save)return ok && same_catalog(c) && tail[0]==INDEX_V1 && tail[1]==index_sum(c);
    if(ok) {
        err=f_unlink(path);sound_checkpoint();
        ok=(err==FR_NO_FILE || err==FR_OK) && f_rename(tmp,path)==FR_OK;
    }
    if(!ok)f_unlink(tmp);
    return ok;
}
static void remember_xml(catalog_copy_t *c) {
    bool big=get_memory_size()>=(8<<20);
    unsigned limit=big?65536:32768,used=copy_bytes()+8;
    if(used>limit){free(c);return;}
    /* Remove an older edition of this collection and pack the LRU.
     * Budget includes the eight trailing bytes in each allocation. */
    int n=1;
    for(int j=0;j<RECENT_MAX;j++) {
        catalog_copy_t *old=recent_xml[j];
        if(!old)break;
        unsigned size=sizeof(*old)+old->count*4u+8;
        if(old->key==c->key || n>=(big?RECENT_MAX:6) || used+size>limit)free(old);
        else {recent_xml[n-1]=old;n++;used+=size;}
    }
    for(int j=n-1;j>0;j--)recent_xml[j]=recent_xml[j-1];
    recent_xml[0]=c;
    for(int j=n;j<RECENT_MAX;j++)recent_xml[j]=NULL;
}
static catalog_copy_t *copy_space(void) {
    void *guard=malloc(65536);
    catalog_copy_t *c=guard?malloc(copy_bytes()+8):NULL;
    free(guard);
    return c;
}
static bool recover_xml(const char *path,const char *dir) {
    FILINFO f;
    catalog.length=0;
    if(f_stat(path,&f)!=FR_OK || !f.fsize || f.fsize>REF_MASK)return false;
    catalog.folder=name_mix(2166136261u,dir);
    uint32_t k=catalog.folder;
    for(int i=0;i<catalog.count;i++) {
        k=name_mix(k,catalog.row[i].name);
        if((i&255)==255)sound_checkpoint();
    }
    catalog.key=k;catalog.stamp=((uint32_t)f.fdate<<16)|f.ftime;
    catalog.length=(uint32_t)f.fsize;
    if(catalog.bypass)return false;
    for(int j=0;j<RECENT_MAX;j++) {
        catalog_copy_t *c=recent_xml[j];
        if(!c)break;
        if(!same_catalog(c))continue;
        for(int i=0;i<c->count;i++)catalog.row[i].index=c->ref[i];
        for(;j;j--)recent_xml[j]=recent_xml[j-1];
        recent_xml[0]=c;
        return true;
    }
    catalog_copy_t *c=copy_space();
    if(!c)return false;
    if(!index_file(c,false)) {free(c);return false;}
    for(int i=0;i<catalog.count;i++)catalog.row[i].index=c->ref[i];
    remember_xml(c);
    return true;
}
static void store_xml(void) {
    catalog_copy_t *c=copy_space();
    if(!c)return;
    c->key=catalog.key;c->stamp=catalog.stamp;c->length=catalog.length;
    c->count=catalog.count;
    for(int i=0;i<c->count;i++)c->ref[i]=catalog.row[i].index;
    index_file(c,true);
    remember_xml(c);
}

static const char *fat_xml_path(char path[840],const char *dir) {
    if(!xml_path(dir,path))return NULL;
    const char *root=strstr(path,":/");
    return root?root+1:path;
}
#endif
/* Use aligned multi-sector transfers on the actual cart. Only seek on
 * resume. Standalone host fixtures have stdio rather than a FatFs volume. */
static void catalog_scan(const char *dir,int blocks) {
    if(!catalog.row || catalog.complete)return;
    bool idle=blocks==1,ok=false;
    uint32_t t=get_ticks_ms();
#ifdef FF_DEFINED
    char path[840];
    if(!catalog.fp) {
        const char *rel=fat_xml_path(path,dir);
        if(!rel)goto finish;
        if(!catalog.parse) {
            if(recover_xml(rel,dir)) {catalog.recovered=catalog.complete=true;return;}
            if(!catalog.length)goto finish;
        }
        catalog.fp=malloc(sizeof *catalog.fp);
        if(!catalog.fp)return;
        if(f_open(catalog.fp,rel,FA_READ)!=FR_OK) {
            free(catalog.fp);catalog.fp=NULL;goto finish;
        }
        if(f_size(catalog.fp)!=catalog.length ||
           (catalog.parse && f_lseek(catalog.fp,catalog.parse->cursor)!=FR_OK))goto finish;
    }
#else
    if(!catalog.fp)catalog.fp=open_xml(dir,catalog.parse?catalog.parse->cursor:0);
    if(!catalog.fp)goto finish;
#endif
    if(!catalog.parse)catalog.parse=calloc(1,sizeof *catalog.parse);
    es_xml_t *p=catalog.parse;
    if(!p) {es_catalog_pause();return;}
    p->paths_only=true;
#ifdef __mips__
    if(!catalog.block)catalog.block=memalign(16,16384);
#else
    if(!catalog.block)catalog.block=malloc(16384);
#endif
    unsigned request=catalog.block?(idle?8192:16384):2048;
    while(blocks--) {
        unsigned char small[2048],*buf=catalog.block?catalog.block:small;
#ifdef FF_DEFINED
        UINT n=0;
        if(f_read(catalog.fp,buf,request,&n)!=FR_OK)break;
#else
        size_t n=fread(buf,1,request,catalog.fp);
        if(ferror(catalog.fp))break;
#endif
        if(p->cursor>REF_MASK-n)break;
        for(size_t used=0;used<n;) {
            used+=es_feed(p,buf+used,n-used,NULL);
            if(p->found) {catalog_record(p);p->found=false;}
        }
        sound_checkpoint();
        if(n<request) {
#ifdef FF_DEFINED
            ok=p->cursor==catalog.length;
#else
            ok=true;
#endif
            break;
        }
        if(!blocks || !sound_before_art() || (uint32_t)(get_ticks_ms()-t)>=7u)return;
    }
finish:
    es_catalog_pause();free(catalog.parse);catalog.parse=NULL;catalog.complete=true;
    if(!ok) {
        for(int i=0;i<catalog.count;i++)catalog.row[i].index=0;
    }
#ifdef FF_DEFINED
    else store_xml();
#endif
}
bool es_catalog_idle(const char *dir) {
    catalog_scan(dir,1);
    return catalog.complete || !catalog.row;
}
static void read_xml(reader_t *r) {
    unsigned char chunk[2048];
    size_t n=fread(chunk,1,sizeof(chunk),r->xml);
    es_xml_t *p=&r->parser;
    es_feed(p,chunk,n,r->indexed?NULL:r->rom);
    if(p->found && (!r->indexed || (p->game_at==0 && es_matches(p->game.path,r->rom)))) {
#define CLEAN(field,member) do { hub_literal(p->game.field,sizeof(p->game.field),p->game.field); r->view.member=p->game.field; } while(0)
        CLEAN(name,name); CLEAN(desc,description); CLEAN(year,date);
        CLEAN(genre,genre); CLEAN(players,players);
        if(*p->game.studio) CLEAN(studio,developer); else CLEAN(publisher,developer);
#undef CLEAN
    }
    if(!n || p->found) {
        fclose(r->xml);r->xml=NULL;
        if(r->indexed && !r->view.name) {
            /* FAT timestamps are coarse. A replaced file can keep both
             * length and stamp. Never follow artwork from the wrong game.
             * Retry once from the source rather than keeping stale offsets. */
            memset(p,0,sizeof *p);
            if(catalog.recovered) {
                catalog.complete=catalog.recovered=r->indexed=false;
                catalog.bypass=r->lookup=true;
                for(int i=0;i<catalog.count;i++)catalog.row[i].index=0;
            }
        }
    }
}
static void lookup_card(reader_t *r) {
    if(!catalog.complete) {
        catalog_scan(r->dir,6);
        if(!catalog.complete && catalog.parse)return;
    }
    r->lookup=false;
    if(!catalog.complete) {r->xml=open_xml(r->dir,0);return;}
    int i=lower_name(r->rom,strlen(r->rom)+1);
    if(i==catalog.count || strcasecmp(r->rom,catalog.row[i].name))return;
    unsigned ref=catalog.row[i].index;
    if(!ref || (ref&REF_AMBIG))return;
    r->indexed=true;
    r->xml=open_xml(r->dir,ref&REF_MASK);
}


void es_begin(const char *dir,const char *rom,int mode,bool card,cover_work_t *work) {
    es_cancel();
    bool reuse=card && mode && rom && handoff.name==rom;
    handoff.name=NULL;
    if((unsigned)mode>=EMU_ART_COUNT) mode=EMU_ART_FRONT;
    if((!card && !mode) || !dir || !rom || !work) return;
    reader_t *r=active=calloc(1,sizeof(reader_t));
    if(!r) return;
    r->dir=dir; r->rom=rom; r->mode=mode; r->card=card; r->work=work;
    if(card && catalog.row) r->lookup=true;
    else if(card) r->xml=open_relative(r,"gamelist.xml");
    if(reuse) {r->view.art=handoff.image;r->view.kind=2;r->done=true;}
    else if(!mode) r->done=true;
    else {
        rspq_wait();
        ui_components_boxart_forget_focus();
    }
}
void es_preview_begin(const char *dir,const char *rom,int mode,cover_work_t *work,int lane) {
    es_begin(dir,rom,mode,false,work);
    if(active) active->second=lane==1;
}
void es_native_begin(const char *dir,const char *name,cover_work_t *work) {
    es_begin(dir,name,EMU_ART_FRONT,false,work);
    if(active) active->direct=true;
}
/* PNG8: keep the indices until downsampling. Only the palette and the
 * selected pixels need conversion. The output is still RGBA5551, so it
 * uses the same sampler, transparency threshold and cache as older PNGs. */
static bool __attribute__((noinline)) png_palette(spng_ctx *p,uint16_t *out) {
    struct spng_plte pal;
    struct spng_trns alpha;
    if(spng_get_plte(p,&pal) || !pal.n_entries || pal.n_entries>256) return false;
    int err=spng_get_trns(p,&alpha);
    if(err && err!=SPNG_ECHUNKAVAIL) return false;
    unsigned n=err ? 0 : alpha.n_type3_entries;
    memset(out,0,CI_BYTES);
    for(unsigned i=0;i<pal.n_entries;i++) {
        struct spng_plte_entry c=pal.entries[i];
        out[i]=((c.red>>3)<<11)|((c.green>>3)<<6)|((c.blue>>3)<<1)|
               (i>=n || alpha.type3_alpha[i]>=96);
    }
    return true;
}

static bool open_image(reader_t *r,FILE *file,bool native_only) {
    r->img=file;
    if(!r->img) return false;
    int magic=fgetc(r->img);
    if(magic!='L' && (native_only || fseek(r->img,0,SEEK_SET))) return false;
    bool full=r->card || r->direct;
    uint8_t *out=full?(uint8_t*)r->work:r->target?r->target:
                 r->second?r->work->next.bytes:r->work->focus.bytes;
    r->next_y=r->row_y=r->source_y=0;
    if(magic=='L') {
        /* Read forward from the byte already consumed. Do not seek around
         * a FAT cluster chain. Bound writes before touching scratch space,
         * and require exact EOF before publishing any part of the image. */
        uint8_t header[8]={'L'};
        if(fread(header+1,1,7,r->img)!=7 || memcmp(header,"LNR",3) ||
           (header[3]!='1' && header[3]!='2')) return false;
        bool ci=header[3]=='2';
        r->sw=(header[4]<<8)|header[5]; r->sh=(header[6]<<8)|header[7];
        r->bpp=ci?1:2;
        if(r->sw<1 || r->sw>(ci?CI_WIDTH:200) || r->sh<1 || r->sh>(ci?CI_HEIGHT:184)) return false;
        r->native=true;
        if(ci) {
            if(fread(out,1,CI_BYTES,r->img)!=CI_BYTES) return false;
            r->dst=surface_make(out+CI_BYTES,FMT_CI8,r->sw,r->sh,(r->sw+7)&~7);
            return true;
        }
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
        bool indexed=h.color_type==SPNG_COLOR_TYPE_INDEXED && h.bit_depth==8;
        r->bpp=indexed?1:rgb?3:4;
        /* Leave plain RGB/RGBA scanlines in their source format. Only
         * convert the selected texels, keeping transparency and CRC checks. */
        bool raw=indexed || rgb || (h.color_type==SPNG_COLOR_TYPE_TRUECOLOR_ALPHA && h.bit_depth==8);
        if(spng_decode_image(p,NULL,0,raw?SPNG_FMT_PNG:SPNG_FMT_RGBA8,
             SPNG_DECODE_PROGRESSIVE|(raw?0:SPNG_DECODE_TRNS))) return false;
        r->sw=h.width; r->sh=h.height;
        r->row=malloc(r->sw*r->bpp+(indexed?CI_BYTES:0));
        if(!r->row || (indexed && !png_palette(p,(uint16_t*)r->row))) return false;
    } else return false;
    int w=full?200:152,h=full?184:168;
    if(r->sw*h>r->sh*w) h=(r->sh*w+r->sw-1)/r->sw;
    else w=(r->sw*h+r->sh-1)/r->sh;
    if(w>r->sw) w=r->sw;
    if(h>r->sh) h=r->sh;
    r->dst=surface_make(out,FMT_RGBA16,w,h,cover_stride(w));
    if(r->png || r->native) for(int x=0;x<w;x++) r->src_x[x]=(x*r->sw/w)*r->bpp;
    return true;
}
/* CI8 needs no temporary row. Transfer up to 6400 bytes per strip,
 * retaining the eight-row allocation for RGBA16 and servicing audio. */
static int native_rows(reader_t *r) {
    int w=r->dst.width,h=r->dst.height,rows=r->sh-r->row_y;
    int strip=r->bpp==1?32:8;
    if(rows>strip) rows=strip;
    if(r->bpp==1) {
        /* No decoder, heap scanline or RGBA expansion. Read a strip once.
         * Align odd widths for the RDP in place, last row first. */
        int stride=r->dst.stride;
        uint8_t *p=(uint8_t*)r->dst.buffer+r->row_y*stride;
        if(fread(p,w,rows,r->img)!=(size_t)rows) return -1;
        if(stride!=w) for(int i=rows-1;i>0;i--)
            memmove(p+i*stride,p+i*w,w);
        r->row_y+=rows;
        return r->row_y==h;
    }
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
    bool indexed=r->bpp==1;
    uint8_t *row=r->row+(indexed?CI_BYTES:0);
    int code=spng_decode_row(r->png,row,r->bpp*r->sw);
    if(code!=SPNG_OK && code!=SPNG_EOI) return -1;
    int w=r->dst.width,h=r->dst.height;
    /* Non-interlaced input only. Decode scanlines serially for PNG filters. */
    if(r->row_y++==r->source_y && r->next_y<h) {
        uint16_t *d=(uint16_t*)((uint8_t*)r->dst.buffer+r->next_y*r->dst.stride);
        if(indexed) {
            const uint16_t *lut=(uint16_t*)r->row;
            for(int i=0;i<w;i++) d[i]=lut[row[r->src_x[i]]];
        } else for(int i=0;i<w;i++) {
            const uint8_t *p=row+r->src_x[i];
            d[i]=((p[0]>>3)<<11)|((p[1]>>3)<<6)|((p[2]>>3)<<1)|(r->bpp==3 || p[3]>=96);
        }
        r->source_y=(++r->next_y*r->sh)/h;
    }
    return code==SPNG_EOI ? (r->next_y==h?1:-1) : 0;
}
/* One small index belongs to the active Files listing, never to a ROM.
 * The numbered Libretro sources are groups of four in the following
 * locations: media/, beside the ROM, and the two common SD roots. */
enum { DIRECT, FRONT, MIX, WHEEL, BOXES, WHEELS, IMAGES, MIX1, BOX3D,
       SHOT, SHOTS, MARQUEE, MARQUEES, NAMED, N_IMG=NAMED+4, VIDEO=N_IMG,
       N_SRC=VIDEO+3, N_PATH=NAMED+16, IMAGE_HINT=N_PATH, LOGO_HINT };
static const char *const source_name[N_SRC]={
    "", "box2dfront","mix2","wheel","boxes","wheels","images","mix1","box3d",
    "screenshot","screenshots","marquee","marquees",
    "Named_Boxarts","Named_Snaps","Named_Titles","Named_Logos",
    "video","videos","videonormalized"
};
/* Libretro titles and logos share the existing marquee and wheel choices.
 * Earlier entries win for a given ROM, then we try its Libretro aliases. */
static const uint8_t source_mode[N_IMG]={
    EMU_ART_DIRECT,EMU_ART_FRONT,EMU_ART_MIX,EMU_ART_WHEEL,EMU_ART_FRONT,
    EMU_ART_WHEEL,EMU_ART_IMAGES,EMU_ART_MIX1,EMU_ART_3D,EMU_ART_SHOT,
    EMU_ART_SHOT,EMU_ART_MARQUEE,EMU_ART_MARQUEE,EMU_ART_FRONT,EMU_ART_SHOT,
    EMU_ART_MARQUEE,EMU_ART_WHEEL
};
static const char *const extensions[]={"lnra","png","jpg","jpeg","lnrs"};
enum { EXT_COUNT=sizeof(extensions)/sizeof(*extensions) };
uint16_t es_options;
static struct {
    uint32_t present;
    uint8_t first[N_PATH],flags;
    bool bound;
} media_index;
_Static_assert(N_PATH<=32,"source mask");
static unsigned kind(unsigned src) { return src<NAMED?src:NAMED+(src-NAMED)%4; }
static unsigned location(unsigned src) { return src<NAMED?0:(src-NAMED)/4; }
static int media_path(char *buf,int size,const char *dir,unsigned loc,const char *sub) {
    size_t n=strlen(dir);
    if(!n)return -1;
    if(loc<2)return snprintf(buf,size,"%s%s%s%s%s",dir,dir[n-1]=='/'?"":"/",
            loc?"":"media",!loc && *sub?"/":"",sub);
    const char *slash=strrchr(dir,'/'), *base=strstr(dir,":/");
    if(!slash || !slash[1])return -1;
    return snprintf(buf,size,"%.*s/%sthumbnails/%s%s%s",base?(int)(base-dir+1):0,dir,
                    loc==2?"":"RetroArch/",slash+1,*sub?"/":"",sub);
}

#ifdef FF_DEFINED
typedef struct { DIR root,sub; uint8_t child,loc,local; bool root_open; } es_walk_t;
static es_walk_t *walk;
static void end_scan(void) {
    if(walk) {
        if(walk->child) f_closedir(&walk->sub);
        if(walk->root_open)f_closedir(&walk->root);
        free(walk);walk=NULL;
    }
    es_options &= ~ES_PENDING;
}
unsigned es_sibling(const char *name) {
    for(int i=0;i<4;i++)if(!strcasecmp(name,source_name[NAMED+i]))return 1u<<i;
    return 0;
}
void es_reset_sources(int flags) {
    end_scan();
    if(flags<0)flags=media_index.flags;
    memset(&media_index,0,sizeof media_index);
    media_index.bound=true;
    media_index.flags=flags;
    es_options=flags?ES_PENDING:0;
}
static bool open_source(DIR *target,const char *dir,unsigned loc,unsigned src) {
    char p[840];
    int n=media_path(p,sizeof p,dir,loc,source_name[src]);
    if(n<=0 || n>=(int)sizeof p)return false;
    char *prefix=strstr(p,":/");
    return f_opendir(target,prefix?prefix+1:p)==FR_OK;
}
/* Read names and lengths only. Subdirectories stop at the first usable
 * extension. Slice even the top level, which can contain thousands of
 * loose covers. The caller advances this after the dwell or on Z / A. */
void es_discover(const char *dir) {
    if(!(es_options&ES_PENDING) || !sound_before_art())return;
    uint32_t start=get_ticks_ms();
    if(!walk) {
        walk=calloc(1,sizeof *walk);
        if(!walk) { end_scan();return; }
        if(!(media_index.flags&ES_MEDIA))walk->loc=1;
    }
    for(unsigned i=0;i<64;i++) {
        FILINFO f;
        unsigned loc=walk->loc,src=walk->child;
        if(!src && loc==1) {
            /* The ROM directory has already been enumerated by Files. */
            if(walk->local==4)walk->loc++;
            else {
                int j=walk->local++;
                if((media_index.flags&(1<<j)) && open_source(&walk->sub,dir,loc,NAMED+j))
                    walk->child=NAMED+4+j;
            }
        } else if(!src && !walk->root_open) {
            if(loc>=4) { end_scan();return; }
            walk->root_open=open_source(&walk->root,dir,loc,DIRECT);
            if(!walk->root_open)walk->loc++;
        } else if(f_readdir(src?&walk->sub:&walk->root,&f)!=FR_OK || !f.fname[0]) {
            if(src) { f_closedir(&walk->sub);walk->child=0; }
            else { f_closedir(&walk->root);walk->root_open=false;walk->loc++; }
        } else if(f.fattrib&AM_DIR) {
            if(!src) for(unsigned j=loc?NAMED:1;j<(loc?N_IMG:N_SRC);j++) {
                if(strcasecmp(f.fname,source_name[j]))continue;
                if(j>=N_IMG) es_options|=ES_VIDEO;
                else if(open_source(&walk->sub,dir,loc,j)) walk->child=j+4*loc;
                break;
            }
        } else if((src || !loc) && f.fsize && f.fname[0]!='.') {
            const char *dot=strrchr(f.fname,'.');
            if(dot && dot>f.fname) for(unsigned j=0;j<EXT_COUNT;j++) {
                if(strcasecmp(dot+1,extensions[j]))continue;
                if(!(media_index.present&(1u<<src)) || j<media_index.first[src])
                    media_index.first[src]=j;
                media_index.present|=1u<<src;
                es_options|=1u<<source_mode[kind(src)];
                if(src) { f_closedir(&walk->sub);walk->child=0; }
                break;
            }
        }
        if((i&7)==7 || (uint32_t)(get_ticks_ms()-start)>=2u) {
            sound_checkpoint();
            if(!sound_before_art() || (uint32_t)(get_ticks_ms()-start)>=2u)return;
        }
    }
}
#endif


static void next_file(reader_t *r) {
    if(r->direct) {
        /* Only the file selected by the user. On failure don't loop or
         * substitute a nearby PNG for a broken native cover. */
        if(r->attempt++ || !open_image(r,open_relative(r,r->rom),true)) {
            close_image(r); r->done=true;
        }
        return;
    }
    if(!r->attempt) {
        /* Build the search order only once. Prefer the selected category.
         * Old flat packs retain a loose-image/cover fallback, without
         * probing every unrelated media type for an incomplete set. */
        int n=0;
        /* Legacy callers without a bound Files listing. */
        if(!media_index.bound) {
            if(r->mode==EMU_ART_WHEEL) {
                r->order[n++]=WHEEL;
                if(r->card)r->order[n++]=LOGO_HINT;
            }
            r->order[n++]=DIRECT;
            r->order[n++]=r->mode==EMU_ART_MIX?MIX:FRONT;
            r->order[n++]=r->mode==EMU_ART_MIX?FRONT:MIX;
            if(r->card)r->order[n++]=IMAGE_HINT;
            if(r->mode!=EMU_ART_WHEEL) {
                r->order[n++]=WHEEL;
                if(r->card)r->order[n++]=LOGO_HINT;
            }
        } else {
            unsigned mode=es_choice(r->mode);
            for(unsigned src=0;src<N_PATH;src++) if((media_index.present&(1u<<src)) &&
                    source_mode[kind(src)]==mode) r->order[n++]=src;
            bool logo=mode==EMU_ART_WHEEL || mode==EMU_ART_MARQUEE;
            if(r->card && logo) r->order[n++]=LOGO_HINT;
            if(mode!=EMU_ART_DIRECT && (media_index.present&1))r->order[n++]=DIRECT;
            if(mode!=EMU_ART_FRONT && mode!=EMU_ART_DIRECT) {
                if(media_index.present&(1u<<FRONT)) r->order[n++]=FRONT;
                else if(media_index.present&(1u<<BOXES)) r->order[n++]=BOXES;
            }
            if(r->card) {
                r->order[n++]=IMAGE_HINT;
                if(!logo)r->order[n++]=LOGO_HINT;
            }
        }
        r->count=n;
    }
    while(r->attempt<r->count*EXT_COUNT) {
        unsigned src=r->order[r->attempt/EXT_COUNT];
        if(src>=N_PATH) {
            if(r->lookup || r->xml)return;
            r->attempt+=EXT_COUNT;
            if(!r->parser.found)continue;
            const char *p=es_relative(src==LOGO_HINT?r->parser.game.wheel:r->parser.game.image);
            if(!p)continue;
            if(!open_image(r,open_relative(r,p),false)) close_image(r);
            return;
        }
        const char *end=strrchr(r->rom,'.');
        if(!end || end-r->rom>255)break;
        unsigned pos=r->attempt++%EXT_COUNT;
        unsigned first=media_index.first[src];
        unsigned ext=!pos?first:pos<=first?pos-1:pos;
        char buf[840];
        int n=media_path(buf,sizeof buf,r->dir,location(src),source_name[kind(src)]);
        if(n<=0 || n>=(int)sizeof(buf))continue;
        int len=snprintf(buf+n,sizeof(buf)-n,"/%.*s.%s",(int)(end-r->rom),r->rom,extensions[ext]);
        if(len<=0 || len>=(int)sizeof(buf)-n)continue;
        /* The Libretro database escapes these title characters. The
         * ordinary media layout keeps the original stem verbatim. */
        char *stem=buf+n+1;
        if(src>=NAMED) {
            for(int j=0;j<end-r->rom;j++) if(strchr("&*/:`<>?\\|",stem[j]))stem[j]='_';
        }
        FILE *file=fopen(buf,"rb");
        if(!file && src>=NAMED && memcmp(stem,r->rom,end-r->rom)) {
            memcpy(stem,r->rom,end-r->rom);
            file=fopen(buf,"rb");
        }
        if(!open_image(r,file,ext==0 || ext==EXT_COUNT-1))close_image(r);
        return;
    }
    r->done=true;
}

const es_view_t *es_step(void) {
    reader_t *r=active;
    if(!r) return NULL;
#ifdef FF_DEFINED
    if(!r->direct && !r->done && r->mode && !r->attempt && (es_options&ES_PENDING)) {
        /* A flat collection need not finish enumerating every loose
         * cover before the first preview. Z completes any pending scan. */
        if(!(media_index.present&1)) {
            es_discover(r->dir);
            /* Never spend the scan and decoder budgets in the same frame. */
            r->view.busy=true; return &r->view;
        }
    }
#endif
    if(r->lookup)lookup_card(r);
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
        unsigned budget=r->speculative?2u:r->card?10u:12u;
        for(int i=0;i<384 && !r->done;i++) {
            bool opened=!r->img;
            if(opened) {
                if(probes++>=(r->speculative?1:3)) break;
                int before=r->attempt;
                next_file(r);
                if(!r->img && before==r->attempt) break; /* Waiting on XML. */
            } else {
                int result=r->native ? native_rows(r) : r->jpg?ej_step(r->jpg,r->dst.buffer,r->dst.width,r->dst.height,r->dst.stride/2):png_row(r);
                if(result) {
                    if(result>0 && r->native && (fgetc(r->img)!=EOF || !feof(r->img) || ferror(r->img)))
                        result=-1;
                    if(result>0) {
                        if(r->native && r->bpp==1)
                            data_cache_hit_writeback_invalidate((uint8_t*)r->dst.buffer-CI_BYTES,CI_BYTES);
                        data_cache_hit_writeback_invalidate(r->dst.buffer,r->dst.stride*r->dst.height);
                        r->view.kind=r->native?(r->bpp==1?2:1):0;
                        r->view.art=r->dst;
                        r->done=true;
                    }
                    close_image(r);
                    if(r->done) break;
                }
            }
            uint32_t now=get_ticks_ms();
            if(r->speculative && r->native)budget=5u;
            if((uint32_t)(now-start)>=budget) break;
            if(opened || (uint32_t)(now-service)>=2u) {
                sound_checkpoint();
                if(!sound_before_art()) break;
                service=get_ticks_ms();
                if((uint32_t)(service-start)>=budget) break;
            }
        }
        sound_checkpoint();
    }
    r->view.busy=r->lookup || r->xml || !r->done;
    return &r->view;
}

#if defined(__mips__) || defined(ES_DRAW_TEST)
#ifdef __mips__
/* Match the SDK inline wrappers and fold the constant TLUT mode. */
#pragma GCC reset_options
#endif
void es_art_draw(const surface_t *src,int x,int y,int w,int h) {
    cover_fit_t fit=cover_fit(src->width,src->height,w,h);
    bool ci=surface_get_format(src)==FMT_CI8;
    rdpq_mode_push();
    rdpq_set_mode_standard();
    rdpq_mode_filter(FILTER_BILINEAR);
    rdpq_mode_alphacompare(1);
    if(ci) {
        /* A previous draw may have replaced the TLUT. Bind this lane's
         * palette even on a cache hit, then restore the caller's mode. */
        rdpq_mode_tlut(TLUT_RGBA16);
        rdpq_tex_upload_tlut((uint16_t*)((uint8_t*)src->buffer-CI_BYTES),0,256);
    }
    rdpq_tex_blit(src,x+fit.x,y+fit.y,&(rdpq_blitparms_t){
        .scale_x=fit.scale,.scale_y=fit.scale,.filtering=ci});
    rdpq_mode_pop();
}
#endif
