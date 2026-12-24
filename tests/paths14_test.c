#include <stdbool.h>
#include <assert.h>
#include <stdlib.h>
#include <strings.h>
#include "ff.h"
#include "diskio.h"
#include "menu/lnr_paths.h"

enum { SECTORS=196608 };
static unsigned char *disk;
DSTATUS disk_initialize(BYTE p){assert(!p);return 0;}
DSTATUS disk_status(BYTE p){assert(!p);return 0;}
DRESULT disk_read(BYTE p,BYTE *b,LBA_t s,UINT n){
    assert(!p && s+n<=SECTORS); memcpy(b,disk+s*512,n*512);return RES_OK;
}
DRESULT disk_write(BYTE p,const BYTE *b,LBA_t s,UINT n){
    assert(!p && s+n<=SECTORS); memcpy(disk+s*512,b,n*512);return RES_OK;
}
DRESULT disk_ioctl(BYTE p,BYTE cmd,void *b) {
    assert(!p);
    if(cmd==GET_SECTOR_COUNT)*(LBA_t*)b=SECTORS;
    else if(cmd==GET_BLOCK_SIZE)*(DWORD*)b=1;
    else if(cmd!=CTRL_SYNC)return RES_PARERR;
    return RES_OK;
}
DWORD get_fattime(void){return 0x5D970000;}
typedef struct {
    const char *storage_prefix;
    struct { struct { uint64_t check_code; char title[20]; } rom_info; } load;
} menu_t;
typedef char path_t;
static char *path_init(const char *prefix,const char *path){assert(!strcmp(prefix,"sd:/"));return strdup(path);}
static unsigned moves,interrupt_at;
static FRESULT move(const char *from,const char *to){
    if(++moves==interrupt_at)return FR_DISK_ERR;
    return f_rename(from,to);
}
#define f_rename move
#include "menu/views/lnr_migrate.inc"
static void lnr_unpack_shots(const char *prefix,const char *root){
    assert(!strcmp(prefix,"sd:/") && (!strcmp(root,OLD_SHOTS)||!strcmp(root,LNR_SHOTS)));
}
#include "spool.inc"
#undef f_rename

static void put(const char *p,const char *data){
    FIL f;UINT n;
    assert(f_open(&f,p,FA_WRITE|FA_CREATE_NEW)==FR_OK);
    assert(f_write(&f,data,strlen(data),&n)==FR_OK && n==strlen(data));
    assert(f_close(&f)==FR_OK);
}
static void expect(const char *p,const char *data){
    FIL f;UINT n;char b[64]={0};
    assert(f_open(&f,p,FA_READ)==FR_OK);
    assert(f_read(&f,b,sizeof(b),&n)==FR_OK && n==strlen(data) && !strcmp(b,data));
    assert(f_close(&f)==FR_OK);
}
#define KEY "3E5055B62E92DA52"
#define GAME "/MARIOKART64 [" KEY "]"
#define NEW LNR_STATES GAME "/" KEY
#define PAK LNR_PAKS GAME "/" KEY
#define OLD OLD_STATES "/" KEY
static void run(int format) {
    unsigned char work[4096];
    FATFS fs;
    MKFS_PARM opts={.fmt=format|FM_SFD};
    disk=calloc(SECTORS,512);
    assert(disk && f_mkfs("",&opts,work,sizeof(work))==FR_OK);
    assert(f_mount(&fs,"",1)==FR_OK);
    moves=0;
    menu_t m={.storage_prefix="sd:/",.load.rom_info={0x3e5055b62e92da52ull,"MARIOKART64        "}};
    assert(f_mkdir(OLD_STATES)==FR_OK && f_mkdir(OLD_PAKS)==FR_OK);
    put(OLD ".st0","state A");put(OLD ".st1","empty B");put(OLD ".st255","last");
    put(OLD ".stash","stash");put(OLD ".stx","scratch");
    put(OLD ".st256","too high");put(OLD ".st01","unknown");
    put(OLD ".st0.bak","backup");put(OLD_STATES "/AABBCCDD11223344.st0","other");
    put(OLD_PAKS "/" KEY ".pak","virtual");put(OLD_PAKS "/" KEY ".txt","label");
    interrupt_at=2;
    assert(!lnr_game_dir(&m,false));
    assert(!lnr_dir_status(LNR_STATES GAME));
    expect(OLD ".st1","empty B");expect(LNR_STATES "/~" KEY ".tmp/" KEY ".st0","state A");
    assert(f_mount(NULL,"",0)==FR_OK && f_mount(&fs,"",1)==FR_OK);
    char *d=lnr_game_dir(&m,false);assert(d && !strcmp(d,LNR_STATES GAME));free(d);
    expect(NEW ".st0","state A");expect(NEW ".st1","empty B");expect(NEW ".st255","last");
    expect(NEW ".stx","scratch");expect(NEW ".stash","stash");expect(OLD ".st0.bak","backup");
    expect(OLD ".st256","too high");expect(OLD ".st01","unknown");expect(OLD_STATES "/AABBCCDD11223344.st0","other");
    unsigned before=moves;
    d=lnr_game_dir(&m,false);assert(d && moves==before);free(d);
    d=lnr_game_dir(&m,true);assert(d && !strcmp(d,LNR_PAKS GAME));free(d);
    expect(PAK ".pak","virtual");expect(PAK ".txt","label");
    put(OLD ".st0","conflict");assert(!lnr_game_dir(&m,false));
    expect(OLD ".st0","conflict");expect(NEW ".st0","state A");
    m.load.rom_info.check_code++;
    d=lnr_game_dir(&m,false);assert(d && strcmp(d,LNR_STATES GAME));free(d);
    assert(f_mkdir(OLD_SHOTS)==FR_OK);
    put(OLD_SHOTS "/pending.bin","old spool");put(OLD_SHOTS "/keep.png","image");
    sc64ss_shots_finish("sd:/");
    expect(LNR_SHOTS "/pending.bin","old spool");expect(LNR_SHOTS "/keep.png","image");
    assert(f_mkdir(OLD_SHOTS)==FR_OK);
    put(OLD_SHOTS "/pending.bin","other spool");sc64ss_shots_finish("sd:/");
    expect(OLD_SHOTS "/pending.bin","other spool");expect(LNR_SHOTS "/pending.bin","old spool");
    assert(f_mount(NULL,"",0)==FR_OK);
    free(disk);
    printf("%s: launch migration, remount after interrupted move, collisions, slot 256, Pak, shared spool and foreign files OK.\n",
           format==FM_EXFAT?"exFAT":"FAT32");
}
int main(void){
    char b[LNR_NAME_CAP];
    lnr_folder(b,".//X: Y?! \xff",1);assert(!strcmp(b,"X Y ! [0000000000000001]"));
    lnr_folder(b,"../",2);assert(!strcmp(b,"N64 [0000000000000002]"));
    char full[20];memset(full,'Z',20);lnr_folder(b,full,3);assert(strlen(b)==39);
    run(FM_FAT32);run(FM_EXFAT);
}
