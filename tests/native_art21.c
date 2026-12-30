/* Actual bundled FatFs over an in-memory device. Host stdio on top of
 * f_open/f_read, with simulated clock, sound queue, TLUT and RDP. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "ff.h"
#include "diskio.h"
enum { SECTORS=131072 };
static unsigned char *disk;
static unsigned handles,reads,seeks,dir_calls,file_calls,live_dirs;
static char last_art[840];
static unsigned disk_writes,cache_failure;
DSTATUS disk_initialize(BYTE d){return d?STA_NOINIT:0;}
DSTATUS disk_status(BYTE d){return d?STA_NOINIT:cache_failure==2?STA_PROTECT:0;}
DRESULT disk_read(BYTE d,BYTE *dst,LBA_t sector,UINT n){
    assert(!d && sector<SECTORS && n<=SECTORS-sector);
    ++reads; memcpy(dst,disk+512*sector,512*n);return RES_OK;
}
DRESULT disk_write(BYTE d,const BYTE *src,LBA_t sector,UINT n){
    assert(!d && sector<SECTORS && n<=SECTORS-sector);
    disk_writes++;memcpy(disk+512*sector,src,512*n);return RES_OK;
}
DRESULT disk_ioctl(BYTE d,BYTE cmd,void *arg){
    assert(!d);
    switch(cmd){
    case GET_SECTOR_COUNT: *(LBA_t*)arg=SECTORS; break;
    case GET_BLOCK_SIZE: *(DWORD*)arg=1;break;
    case GET_SECTOR_SIZE: *(WORD*)arg=512;break;
    case CTRL_SYNC: break;
    default:return RES_PARERR;
    }
    return RES_OK;
}
DWORD get_fattime(void){ return (46u<<25)|(12u<<21)|(28u<<16); }
static ssize_t pull(void *f,char *dst,size_t n){
    UINT got=0;
    return f_read(f,dst,n,&got)==FR_OK?(ssize_t)got:-1;
}
static int finish(void *f){
    assert(handles && f_close(f)==FR_OK);free(f);--handles;return 0;
}
static int noseek(void *f,off64_t *pos,int whence){
    (void)f;(void)pos;(void)whence;++seeks;return -1;
}
static int xml_seek(void *f,off64_t *pos,int whence){
    if(whence!=SEEK_SET || *pos<0 || (uint64_t)*pos>f_size((FIL*)f))return -1;
    return f_lseek((FIL*)f,*pos)==FR_OK?0:-1;
}
static FILE *card_open(const char *path,const char *mode){
    assert(!strcmp(mode,"rb") && !strncmp(path,"sd:/",4));
    file_calls++;
    if(!strstr(path,"gamelist.xml"))snprintf(last_art,sizeof last_art,"%s",path);
    FIL *f=calloc(1,sizeof *f);
    assert(f);
    if(f_open(f,path+3,FA_READ)!=FR_OK){free(f);return NULL;}
    ++handles;
    cookie_io_functions_t ops={.read=pull,.close=finish,.seek=(strstr(path,"gamelist.xml") || strstr(path,".png"))?xml_seek:noseek};
    FILE *p=fopencookie(f,"r",ops);
    assert(p); return p;
}
static FRESULT traced_dir(DIR *p,const char *name){
    FRESULT x=f_opendir(p,name);if(x==FR_OK)live_dirs++;return x;
}
#define f_opendir traced_dir
#define f_closedir(x) (assert(live_dirs),--live_dirs,f_closedir(x))
#define f_readdir(x,y) (dir_calls++,f_readdir(x,y))
/* Only the XML scanner calls the raw bulk reader. Metadata seek and
 * the ordinary stdio artwork tests have independent read accounting. */
static size_t index_bytes,index_reads,cache_bytes;
static int reading_index(FIL *f);
static FRESULT trace_xml_read(FIL *f,void *dst,UINT bytes,UINT *got) {
    FRESULT r=f_read(f,dst,bytes,got);
    if(reading_index(f))cache_bytes+=*got;
    else {index_bytes+=*got;index_reads++;}
    return r;
}
static FRESULT trace_cache_write(FIL *f,const void *p,UINT n,UINT *done){
    return f_write(f,p,cache_failure==1?n/2:n,done);
}
#define f_write trace_cache_write
#define f_read trace_xml_read
#define fopen card_open
#define get_memory_size() (ram<<20)
static int ram;
#define main ci8_reference
#include "ci8_19.c"
#undef main
#undef fopen
#undef f_read
#undef f_write
static int reading_index(FIL *f) {return f!=catalog.fp;}
#undef f_opendir
#undef f_closedir
#undef f_readdir

static void put(const char *name,const unsigned char *src,int len){
    FIL f;
    assert(f_open(&f,name,FA_CREATE_ALWAYS|FA_WRITE)==FR_OK);
    UINT n;
    assert(f_write(&f,src,len,&n)==FR_OK && n==(unsigned)len);
    assert(f_close(&f)==FR_OK);
}
static surface_t direct(const char *name,int ok){
    flushes=0;
    es_native_begin("sd:/ROMS/NES/media",name,&workspace);
    ready=false; unsigned before=reads;
    assert(es_step()->busy && reads==before);
    ready=true;
    const es_view_t *v=NULL;
    for(int i=0;i<400;i++){
        v=es_step(); assert(v);
        if(!v->busy)break;
        assert(!v->art.buffer);
    }
    assert(!v->busy && !!v->art.buffer==ok);
    if(ok)draw(v->art);else assert(!flushes);
    surface_t s=v->art; es_cancel();assert(!handles);return s;
}
#include "sources22.inc"
#include "window24.inc"
#include "catalog25.inc"
static void run(int fmt,const char *path){
    es_reset_sources(ES_ROMS|ES_MEDIA);
    FATFS fs;
    disk=calloc(SECTORS,512);
    BYTE buf[8192];
    MKFS_PARM opts={.fmt=fmt|FM_SFD,.au_size=fmt==FM_FAT32?512:4096};
    assert(f_mkfs("0:",&opts,buf,sizeof buf)==FR_OK);
    assert(f_mount(&fs,"0:",1)==FR_OK);
    assert(fs.fs_type==(fmt==FM_FAT32?FS_FAT32:FS_EXFAT));
    assert(f_mkdir("/ROMS")==FR_OK && f_mkdir("/ROMS/NES")==FR_OK);
    assert(f_mkdir("/ROMS/NES/Media")==FR_OK);
    assert(f_chmod("/ROMS/NES/Media",AM_HID,AM_HID)==FR_OK);
    DIR d; FILINFO i;
    assert(f_opendir(&d,"/ROMS/NES")==FR_OK);
    assert(f_readdir(&d,&i)==FR_OK && !strcmp(i.fname,"Media"));
    assert((i.fattrib&(AM_DIR|AM_HID))==(AM_DIR|AM_HID));
    assert(f_closedir(&d)==FR_OK);
    unsigned char src[74000];
    const char *name="/ROMS/NES/media/Un juego.Árbol (USA).LNRA";
    FILE *f=fopen(path,"rb");assert(f);
    int n=fread(src,1,sizeof(src)-1,f);assert(feof(f));fclose(f);
    if(n>=8 && !memcmp(src,"\211PNG",4)) {
        trace24(src,n,fmt,0);
        assert(!handles && f_mount(NULL,"0:",0)==FR_OK);
        free(disk);return;
    }
    assert(n>=16 && !memcmp(src,"LNR",3));
    int ci=src[3]=='2',w=src[4]*256+src[5],h=src[6]*256+src[7];
    put(name,src,n);
    surface_t a=direct("Un juego.Árbol (USA).lnra",1);
    assert(a.width==w && a.height==h && a.fmt==(ci?FMT_CI8:FMT_RGBA16));
    if(ci)assert(!memcmp((unsigned char*)a.buffer-512,src+8,512));
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        unsigned char *p=(unsigned char*)a.buffer+y*a.stride;
        if(ci)assert(p[x]==src[520+y*w+x]);
        else {int j=8+2*(y*w+x);assert(((uint16_t*)p)[x]==(src[j]<<8|src[j+1]));}
    }
    for(int lane=0;lane<3;lane++){
        surface_t s=load("sd:/ROMS/NES","Un juego.Árbol (USA).nes",lane);
        assert(s.buffer && s.fmt==a.fmt && !handles);
    }
    /* Misnamed valid native data can still be read. An invalid direct
     * request never silently switches to the valid sibling. */
    const char *alias="/ROMS/NES/media/Un juego.Árbol (USA).lnrs";
    assert(f_rename(name,alias)==FR_OK);
    direct("Un juego.Árbol (USA).lnrs",1);
    assert(load("sd:/ROMS/NES","Un juego.Árbol (USA).nes",1).buffer);
    put(name,src,n-1); direct("Un juego.Árbol (USA).lnra",0);
    put(name,src,n+1); direct("Un juego.Árbol (USA).lnra",0);
    put(name,(unsigned char*)"\x89PNG\r\n\x1a\n",8);direct("Un juego.Árbol (USA).lnra",0);
    assert(f_unlink(alias)==FR_OK);
    assert(!load("sd:/ROMS/NES","Un juego.Árbol (USA).nes",0).buffer);
    sources22(src,n,fmt);
    trace24(src,n,fmt,ci?2:1);
    assert(!seeks && !handles && f_mount(NULL,"0:",0)==FR_OK);
    printf("%s LNR%d %dx%d: hidden Media, UTF-8, direct, both lanes, card, alias, truncation, surplus and false header OK. No seek.\n",
        fmt==FM_FAT32?"FAT32":"exFAT",ci+1,w,h);
    free(disk);
}
int main(int argc,char **argv){
    if(argc==4 && !strcmp(argv[1],"--catalog")) {
        catalog25(FM_FAT32,argv[2],argv[3]);catalog25(FM_EXFAT,argv[2],argv[3]);return 0;
    }
    assert(argc>=3);
    for(int i=1;i<argc;i++){run(FM_FAT32,argv[i]);run(FM_EXFAT,argv[i]);}
    return 0;
}
