#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "boot/hook_blob.h"
#include "menu/lnr_paths.h"
#define MiB 1048576u
#define SPOOL "lnr-screenshots/pending.bin"
#define FOLDER "lnr-screenshots/MARIOKART64 [3E5055B62E92DA52]"
typedef char path_t;
typedef struct {const char *storage_prefix;struct {unsigned shot_mib;} settings;
    struct {struct {uint64_t check_code;char title[20];} rom_info;} load;} menu_t;
static menu_t m={.storage_prefix="sd:/",.load.rom_info={0x3e5055b62e92da52ull,"MARIOKART64"}};
typedef unsigned DWORD;
typedef struct {unsigned csize;} FATFS;
static FATFS fs={64};
static unsigned space=300,fail_space,fail_alloc,fail_runs,allocations;
static int f_getfree(char *p,DWORD *n,FATFS **out){
    assert(p);*n=space*MiB/(512*fs.csize);*out=&fs;return fail_space;
}
static char *path_clone(const char *s){char *p=calloc(1,768);assert(p);strcpy(p,s);return p;}
static char *path_init(const char *prefix,const char *s){assert(!strcmp(prefix,"sd:/")&&s[0]=='/');return path_clone(s+1);}
#define path_get(p) (p)
#define path_free(p) free(p)
#define path_push(p,name) (strcat(strcat(p,"/"),name))
#define path_pop(p) (*strrchr(p,'/')=0)
#define directory_exists(p) (!access(p,F_OK))
#define directory_create(p) mkdir(p,0700)
#define file_exists(p) (!access(p,F_OK))
#define file_presence(p) (!access(p,F_OK))
#define FILE_PRESENCE_ABSENT 0
#define strip_fs_prefix(p) (p)
#define FR_OK 0
#define f_rename(a,b) rename((a)+1,(b)+1)
#define lnr_dir_status(p) (!access((p)+1,F_OK))
#define debugf(...) ((void)0)
static int64_t file_get_size(const char *p){struct stat s;return stat(p,&s)?-1:s.st_size;}
static int file_allocate(char *p,uint32_t bytes){
    assert(!file_exists(p));allocations++;
    FILE *f=fopen(p,"wb");assert(f);assert(!ftruncate(fileno(f),bytes));assert(!fclose(f));
    return fail_alloc;
}
static bool sc64ss_file_runs(char *p,uint32_t *t,uint32_t *sz,unsigned sectors){
    assert(file_get_size(p)==sectors*512);t[1]=1;*sz=sectors;
    if(fail_runs){--fail_runs;return false;}return true;
}
static uint8_t stage[12288],*sc64ss_cd_stage;
#define SC64SS_CD_OFF(p) ((p)-SC64SS_CD_SHOT_TABLE_PI)
#define data_cache_hit_writeback(...) ((void)0)
#define dma_write(p,a,n) assert((p)[0] || (p)[1])
enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK, JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK, JOYPAD_STYLE_N64 };
#define joypad_is_connected(i) ((i)!=3)
#define joypad_get_accessory_type(i) (i)
#define joypad_get_style(i) JOYPAD_STYLE_N64
void sc64ss_shots_finish(const char *);
#include "spool15.inc"
static uint32_t cfg[64],head[1024];
static void prepare(unsigned setting,unsigned expect){
    m.settings.shot_mib=setting;
    assert(sc64ss_prepare_shot_file(&m,cfg)==expect*2048u);
    if(!expect)return;
    assert(file_get_size(SPOOL)==expect*MiB && cfg[43]==8 && cfg[44]==0);
    assert(sc64ss_card_head(SPOOL,head,sizeof(head)));
    assert(head[4]==expect*2048 && head[0]==SC64SS_SD_MAGIC_SHOT && !head[3] && head[5]==8);
    assert(!strcmp((char *)head+2048,FOLDER+sizeof("lnr-screenshots")));
}
static const unsigned char png[]={137,80,78,71,13,10,26,10,0,0,0,0,73,69,78,68,174,66,96,130};
static void stage_shots(unsigned n,bool corrupt){
    assert(!n || n<=508);
    FILE *f=fopen(SPOOL,"r+b");assert(f);
    head[3]=n;head[5]=8+n;
    for(unsigned i=0;i<n;i++){
        head[8+2*i]=8+i;head[9+2*i]=sizeof(png);
        assert(!fseek(f,(8+i)*512,SEEK_SET));assert(fwrite(png,1,sizeof(png),f)==sizeof(png));
    }
    if(corrupt)head[9]=UINT32_MAX;
    rewind(f);assert(fwrite(head,1,sizeof(head),f)==sizeof(head));assert(!fclose(f));
}
static uint32_t sd_state,vpak_dirty,vpak_dirty_mask,vpak_sd_pending,vpak_flushing,mock_dirty,borrow,pak_ctl_ok=1,write_ok=1,read_ok=1;
static struct {unsigned spare;}hook_cfg;
#define PAK_CTL_KSEG1 0u
#define borrowed_mode() borrow
#define pio_read(p,w) ((void)(p),*(w)=mock_dirty,read_ok)
#define pak_live_store() write_ok
#include "pak15.inc"
#define STATE_HDR_LEN 4096
#include "view15.inc"
#define zero(v,s) memset(v,0,s)
static void camera(void){
    struct ff_view *v=&ffv;
#include "switch15.inc"
    assert(v->vi_control==23 && v->vi_origin==98 && v->vi_width==640 && v->vi_scale==512 && v->saved_sp==71);
    assert(!v->yaw && !v->pos[2] && !v->task[0] && !v->map.n_persp);
}
int main(void){
    assert(SC64SS_SHOT_ENTRIES_MAX==252);
    prepare(0,8);prepare(8,8);assert(allocations==1);
    sc64ss_cd_stage=stage;
    prepare(64,64);assert(!memcmp(stage+SC64SS_CD_OFF(SC64SS_CD_SHOT_HDR_PI),head,4096));
    sc64ss_cd_stage=NULL;
    stage_shots(1,true);prepare(8,0);assert(file_get_size(SPOOL)==64*MiB);
    uint32_t before[1024];assert(sc64ss_card_head(SPOOL,before,sizeof(before))&&!memcmp(head,before,sizeof(head)));
    stage_shots(1,false);
    assert(!rmdir(FOLDER));FILE *block=fopen(FOLDER,"wb");assert(block);fclose(block);
    prepare(8,0);assert(file_get_size(SPOOL)==64*MiB);remove(FOLDER);
    prepare(8,8);
    assert(file_get_size(FOLDER "/MARIOKART64 [3E5055B62E92DA52] 0001.png")==sizeof(png));
    prepare(16,16);prepare(32,32);prepare(4,4);prepare(11,8);
    stage_shots(253,false);prepare(8,8);
    assert(file_get_size("lnr-screenshots/3E5055B62E92DA52/3E5055B62E92DA52 0253.png")==sizeof(png));
    fail_space=1;prepare(16,0);assert(file_get_size(SPOOL)==8*MiB);fail_space=0;
    space=27;prepare(64,4);space=5;prepare(8,0);assert(file_get_size(SPOOL)==4*MiB);
    space=300;fail_runs=1;prepare(32,16);
    fail_alloc=1;prepare(8,0);assert(!file_exists(SPOOL));fail_alloc=0;
    prepare(8,8);assert(!truncate(SPOOL,0));prepare(16,0);assert(!file_get_size(SPOOL));
    puts("PNG: default, all capacities, resize, 253 legacy, export failure, corrupt input, full/fragmented media, reuse and direct stage OK.");
    assert(vpak_allowed(1)&&vpak_allowed(2)&&!vpak_allowed(3)&&!vpak_allowed(4));
    hook_cfg.spare=4|(1u<<27)|(1u<<29);pak_live_from_cfg();
    assert(pak_try_move(0)&&vpak_in&&vpak_ch==2);
    assert(pak_try_move(0)&&!vpak_in);assert(pak_try_move(1)&&vpak_ch==2);
    unsigned old=pak_live_word();uint32_t *busy[]={&sd_state,&vpak_dirty,&vpak_dirty_mask,&vpak_sd_pending,&vpak_flushing};
    for(unsigned i=0;i<5;i++){*busy[i]=1;assert(!pak_try_move(1)&&old==pak_live_word());*busy[i]=0;}
    borrow=1;mock_dirty=1;assert(!pak_try_move(0));mock_dirty=0;read_ok=0;assert(!pak_try_move(0));read_ok=1;
    write_ok=0;assert(!pak_try_move(0)&&old==pak_live_word());write_ok=1;
    assert(pak_try_move(1)&&vpak_in&&vpak_ch==0);
    puts("Pak: absent/physical, P1/P3/OFF, both directions, borrow/resident, dirty and failed store rollback OK.");
    memset(&st_hdr,0xa5,sizeof(st_hdr));st_hdr.vi[0]=23;st_hdr.vi[1]=98;st_hdr.vi[2]=640;st_hdr.vi[12]=512;st_hdr.reraise_sp=71;
    struct state_hdr saved=st_hdr;camera();memcpy(&st_hdr,&saved,4096);
    assert(!memcmp(&st_hdr,&saved,4096));
    puts("Camera: header handoff and reload OK.");
}
