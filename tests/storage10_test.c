#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <assert.h>
#include "boot/hook_blob.h"
#include "boot/hook/slot_request.h"
#include "menu/session.h"
#include "menu/resume.h"
#define COVER_DEFER 6
#define FAVORITES_COUNT 2048
#include "title.inc"
typedef struct { const char *storage_prefix; struct {
    struct {uint64_t check_code; struct {unsigned session;} settings;} rom_info;
    resume_request_t resume;
} load; } menu_t;
typedef char path_t;
typedef struct {int d_type;char d_name[256]; int64_t d_size;} dir_t;
typedef unsigned DWORD,UINT;
typedef FILE *FIL;
typedef struct {unsigned csize;} FATFS;
static FATFS fs={64};
static unsigned clusters=8192,allocations;
static bool fail_space,fail_alloc;
static DIR *walk;
static int64_t file_get_size(const char *p){struct stat s; return stat(p,&s)?-1:s.st_size;}
static int dir_findnext(const char *p,dir_t *f){
    (void)p;
    struct dirent *e=readdir(walk);
    if(!e){closedir(walk);return 1;}
    f->d_type=e->d_type; strcpy(f->d_name,e->d_name);
    f->d_size=file_get_size(f->d_name);
    return 0;
}
static int dir_findfirst(const char *p,dir_t *f){walk=opendir(".");assert(walk);return dir_findnext(p,f);}
static char *path_clone(const char *p){(void)p;return calloc(1,100);}
#define path_init(a,b) path_clone(b)
#define path_get(p) (p)
#define path_free(p) free(p)
#define path_push(p,name) strcpy(p,name)
#define directory_exists(p) (true)
#define directory_create(p) ((void)0)
#define file_exists(p) (!access(p,F_OK))
#define file_presence(p) (!access(p,F_OK))
#define FILE_PRESENCE_ABSENT 0
#define strip_fs_prefix(p) (p)
#define FR_OK 0
static int f_getfree(char *p,DWORD *n,FATFS **out){assert(p);*n=clusters;*out=&fs;return fail_space;}
static unsigned fail_at;
static int file_allocate(char *p,uint32_t bytes){
    assert(access(p,F_OK));
    FILE *f=fopen(p,"wb"); assert(f);allocations++;
    assert(!ftruncate(fileno(f),fail_alloc?32:bytes));assert(!fclose(f));
    if(fail_alloc || allocations==fail_at)return 1;
    unsigned unit=512*fs.csize, used=(bytes+unit-1)/unit;
    assert(clusters>=used);clusters-=used;return 0;
}
#define debugf(...) ((void)0)
#define f_open(f,p,flags) (!(*(f)=fopen(p,"rb")))
#define f_read(f,h,n,br) ((*(br)=fread(h,1,n,*(f))),0)
#define f_close(f) fclose(*(f))
#define fatfs_fix_file_size(f) ((void)0)
static bool sc64ss_fil_runs(FIL *f,uint32_t *t,uint32_t *sz,unsigned sectors){
    assert(f);t[1]=1;t[2]=*sz=sectors;t[3]=45;t[4]=0;t[5]=sectors;return true;
}
#define sc64ss_file_runs(p,t,s,n) sc64ss_fil_runs(&(FIL){0},t,s,n)
static uint8_t *sc64ss_cd_stage;
#define data_cache_hit_writeback_invalidate(...) ((void)0)
#define data_cache_hit_writeback(...) ((void)0)
#define dma_read(d,a,n) memset(d,0,n)
static uint32_t saved_index[1024],saved_maps[SC64SS_SLOT_MAPS_LEN/4];
static void dma_write(uint32_t *buf,unsigned addr,unsigned len){
    if(addr==SC64SS_SLOT_INDEX_PI) {assert(len==sizeof(saved_index));memcpy(saved_index,buf,len);}
    else {assert(addr==SC64SS_SLOT_MAPS_PI && len==sizeof(saved_maps));memcpy(saved_maps,buf,len);}
}
#define lnr_game_dir(m,pak) path_clone("")
#include "store.inc"
static menu_t m={.storage_prefix="sd:/",.load.rom_info.check_code=0x3e5055b62e92da52ull};
static uint32_t cfg[64];
static void start(unsigned count){
    memset(cfg,0,sizeof(cfg));cfg[1]=7;
    for(int i=0;i<7;i++)cfg[2+i]=0x10000000+(i<<24);
    sc64ss_prepare_state_files(&m,cfg,7,false,NULL);
    assert(cfg[45]==count);
    if(count){
        assert(saved_maps[1]==count && saved_index[1]==count);
        assert(cfg[1]==saved_index[2] && cfg[1]==(count<7?count:7));
        for(unsigned i=0;i<7;i++) assert(!!cfg[2+i]==(i<count));
        for(unsigned i=0;i<count;i++)assert(saved_maps[2+i]);
    }
}
#define NAME "3E5055B62E92DA52.st"
static void mock_state(unsigned slot){
    char p[64];snprintf(p,sizeof(p),NAME "%u",slot);
    uint32_t h[1024]={[0]=SC64SS_STATE_MAGIC,[1]=2,[2]=1,[3]=0x800000,[4]=0x80000000,
        [5]=0x3E5055B6,[6]=0x2E92DA52,[7]=0x261223,[17]=0x123456,[24]=4096,[25]=0x4000,[31]=slot+1};
    h[28]=resume_sum(h);
    FILE *f=fopen(p,"r+b");assert(f && fwrite(h,1,sizeof(h),f)==sizeof(h) && !fclose(f));
    if(!slot)m.load.resume=(resume_request_t){h[5],h[6],h[7],h[17],h[28],h[3],1,0};
}
/* Compare the complete state, including the preview and the last RSP
   sector, across reserve reduction, repeated boots and failed scans. */
static void check_whole_slot(bool populate){
    static unsigned char expected[RESUME_BYTES];
    FILE *f=fopen(NAME "0",populate?"r+b":"rb");
    assert(f);
    if(populate){
        assert(fread(expected,1,RESUME_HEADER,f)==RESUME_HEADER);
        for(unsigned i=RESUME_HEADER;i<RESUME_BYTES;i++)
            expected[i]=(unsigned char)(i*13u+(i>>12)+(i>>17));
        assert(!fseek(f,RESUME_HEADER,SEEK_SET));
        assert(fwrite(expected+RESUME_HEADER,1,RESUME_BYTES-RESUME_HEADER,f)==RESUME_BYTES-RESUME_HEADER);
    }else{
        unsigned char block[4096];
        for(unsigned i=0;i<RESUME_BYTES;i+=sizeof(block)){
            assert(fread(block,1,sizeof(block),f)==sizeof(block));
            assert(!memcmp(expected+i,block,sizeof(block)));
        }
        assert(fgetc(f)==EOF && !ferror(f));
    }
    assert(!fclose(f));
}
static void grant(unsigned i,unsigned n,bool bad){
    mock_state(i);
    char path[64];snprintf(path,sizeof(path),NAME "%u",i);
    uint32_t h[1024];assert(sc64ss_card_head(path,h,sizeof(h)));
    h[2]|=slot_pair_record(n);
    h[28]=resume_sum(h)^bad;
    FILE *f=fopen(path,"r+b");assert(f && fwrite(h,1,sizeof(h),f)==sizeof(h) && !fclose(f));
}
int main(void){
    for(unsigned n=2;n<=254;++n)for(unsigned cur=1;cur<=256;++cur){
        uint32_t flags=7|slot_pair_record(n);
        assert(slot_pair_matches(flags,cur)==(n==cur));
        assert(slot_pair_matches(flags&~4u,cur)==(n==cur));
        assert(!slot_pair_matches(7,cur));
    }
    for(int i=0;i<150000;i++){
        char title[21]={0};snprintf(title,21,"test%06d",i);
        grid_entry_t *e=fav_entry_cache+i%2048;
        e->art_status=i%7; e->info_loaded=true; e->grid_view_override=-1;
        grid_set_title(e,title);
        assert(e->art_status==i%7 && e->grid_view_override==-1 && e->info_loaded);
        assert(!strcmp(grid_title(e),title));
        if(i>=64)assert(!*grid_title(fav_entry_cache+(i-64)%2048));
        if(i>=63){snprintf(title,21,"test%06d",i-63);assert(!strcmp(grid_title(fav_entry_cache+(i-63)%2048),title));}
    }
    puts("Grid: 150000 header updates, 64 live titles across two counter wraps, packed flags OK.");
    assert(SC64SS_STATE_FILE_SIZE_B==RESUME_BYTES);
    for(int i=0;i<4;i++)assert(sx_spare(i<<7)==2+2*i);
    assert(sc64ss_slot_goal(255,6)==256 && sc64ss_slot_goal(-1,1)==2);
    fail_space=true;start(0);assert(!allocations);fail_space=false;
    clusters=512+257;start(0);assert(!allocations && (cfg[47]&1));
    fail_alloc=true;clusters=4096;start(0);assert(!file_exists(NAME "0"));fail_alloc=false;
    clusters=512+258;start(1);assert(!file_exists(NAME "1") && clusters>=512);
    clusters=4096;start(2);mock_state(0);check_whole_slot(true);
    uint32_t h[1024],copy[1024];
    assert(sc64ss_card_head(NAME "0",copy,sizeof(copy)));
    m.load.rom_info.settings.session=384; start(8);assert(!remove(NAME "7"));assert(cfg[46]==1 && file_exists(NAME "6"));
    m.load.rom_info.settings.session=0;unsigned before=allocations;start(2);
    assert(cfg[46]==1 && (cfg[27]&0x100) && allocations==before && !file_exists(NAME "2") && !file_exists(NAME "6"));
    assert(sc64ss_card_head(NAME "0",h,sizeof(h)) && !memcmp(h,copy,sizeof(h)));
    start(2);assert(allocations==before);check_whole_slot(false);
    puts("Mario Kart fixture: 7 -> 2, ST64 unchanged, explicit resume retained, no growth on repeat.");
    mock_state(1);start(2);start(2);assert(!file_exists(NAME "2"));
    /* Old saves with no automatic request can opt in via a selected state.
     * An unrelated launch, a stale capacity or a mismatched selection cannot. */
    m.load.resume.expand_from=4;start(2);
    m.load.resume.expand_from=2;
    m.load.resume.sum++;start(2);m.load.resume.sum--;
    clusters=512+515;start(2);assert(cfg[47]&1);
    clusters=4096;start(4);start(4);check_whole_slot(false);
    assert(!remove(NAME "2")&&!remove(NAME "3"));
    m.load.resume.expand_from=0;start(2);
    puts("Saves: explicit activation checked against launch, space, exact pair and identity.");
    grant(1,2,true);start(2);assert(!file_exists(NAME "2"));
    grant(1,2,false);clusters=512+515;start(2);assert(cfg[47]&1);
    assert(!file_exists(NAME "2")&&!file_exists(NAME "3"));
    clusters=4096;fail_at=allocations+2;start(2);assert(cfg[47]&1);
    assert(!file_exists(NAME "2")&&!file_exists(NAME "3"));fail_at=0;
    start(4);assert(cfg[46]==1 && !(saved_index[35]&8));start(4);
    mock_state(3);start(4);mock_state(2);start(4);assert(!file_exists(NAME "4"));
    grant(2,4,false);start(6);start(6);assert(file_exists(NAME "5")&&!file_exists(NAME "6"));
    check_whole_slot(false);
    puts("Pairs: decline, stale or damaged grant, exact cluster cost, second-file rollback, 2 -> 4 -> 6, repeat and out-of-order OK.");
    clusters=8192;
    m.load.rom_info.settings.session=384;start(8);
    mock_state(4); m.load.rom_info.settings.session=0;start(5);
    assert(file_exists(NAME "4") && !file_exists(NAME "5") && !file_exists(NAME "6"));
    fail_space=true;start(5);assert(cfg[46]==1);fail_space=false;
    assert(!file_allocate(NAME "5",RESUME_BYTES));
    start(0);assert(file_exists(NAME "5"));
    assert(sc64ss_state_file_mark(NAME "5",0x3e5055b6,0x2e92da52,5));
    FILE *f=fopen(NAME "5","r+b");assert(f && !fseek(f,100,SEEK_SET) && fputc(42,f)==42 && !fclose(f));
    start(0);assert(file_exists(NAME "5"));
    assert(!truncate(NAME "5",24)); start(0);assert(file_get_size(NAME "5")==24);
    assert(sc64ss_card_head(NAME "0",h,sizeof(h)) && !memcmp(h,copy,sizeof(h)));
    check_whole_slot(false);
    puts("Low space, query and allocation failures, high slot, unknown, damaged and truncated files protected.");
}
