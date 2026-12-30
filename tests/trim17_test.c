/* Exercise the exact trim and history rules against private, sparse files.
   POSIX backs only the FatFs directory listing and error injection. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include "menu/lnr_paths.h"
#include "menu/resume.h"
enum { FR_OK=0, AM_DIR=16 };
typedef struct { char fname[256]; off_t fsize; int fattrib; } FILINFO;
typedef struct { DIR *dir;char path[80]; } fake_dir;
static unsigned opened,inspected,write_attempt,rom_reads;
static bool read_err,close_err,deny,wrong_rom;
static int f_opendir(fake_dir *d,const char *name) {
    ++opened;
    snprintf(d->path,sizeof(d->path),"sd:%s",name);
    d->dir=opendir(d->path);
    return d->dir?0:1;
}
static int f_readdir(fake_dir *d,FILINFO *e) {
    if(read_err)return 1;
    struct dirent *p=readdir(d->dir);
    if(!p){e->fname[0]=0;return FR_OK;}
    strcpy(e->fname,p->d_name);
    struct stat s;
    assert(!fstatat(dirfd(d->dir),p->d_name,&s,0));
    e->fsize=s.st_size;
    e->fattrib=S_ISDIR(s.st_mode)?AM_DIR:0;
    return FR_OK;
}
static int f_closedir(fake_dir *d) {assert(!closedir(d->dir));return close_err;}
static const uint64_t id=0x0123456789abcdefull;
static const char title[20]="STAR CART";
static char folder[64],name[120];
static const char *path(unsigned n) {
    snprintf(name,sizeof(name),"sd:%s/0123456789ABCDEF.st%u",folder,n);
    return name;
}
static int safe_remove(const char *n) {
    ++write_attempt;
    assert(strcmp(n,path(0)) && strcmp(n,path(1)));
    return deny?-1:remove(n);
}
static unsigned change_at;
static void make(unsigned i,int type) {
    uint32_t h[1024]={0x53544652u,0x01234567u,0x89abcdefu,i};
    if(type==1) {
        h[0]=0x53543634;h[1]=2;h[2]=3;h[3]=0x800000;
        h[4]=0x80000000;h[5]=id>>32;h[6]=(uint32_t)id;
        h[24]=h[26]=4096;h[25]=0x4000;h[27]=THUMB_BYTES;h[31]=i+1;
        h[28]=resume_sum(h);
    }
    if(type==2)h[127]=1;
    if(type==3)h[2]++;
    if(type==4)h[3]++;
    FILE *f=fopen(path(i),"wb");
    assert(f && fwrite(h,sizeof(h),1,f)==1 && !fflush(f));
    if(type!=5)assert(!ftruncate(fileno(f),RESUME_BYTES));
    assert(!fclose(f));
}
static FILE *safe_open(const char *n,const char *m) {
    assert(!strcmp(m,"rb"));
    if(++inspected==change_at)make(5,1);
    return fopen(n,m);
}
#define DIR fake_dir
#define remove safe_remove
#define fopen safe_open
#include "menu/slot_trim.h"
#undef fopen
#undef remove
#undef DIR

typedef struct { int bookkeeping_type; char *primary_path; } bookkeeping_item_t;
typedef struct { char *storage_prefix; struct { bookkeeping_item_t history_items[1]; } bookkeeping; } menu_t;
enum { BOOKKEEPING_TYPE_ROM=1,CART_SC=4,ROM_OK=0 };
typedef struct { uint64_t check_code; char title[20]; } rom_info_t;
static int cart_type=CART_SC;
static int rom_info_load_quick(char *rom,rom_info_t *info) {
    ++rom_reads;
    if(strcmp(rom,"cart.z64"))return 1;
    memcpy(info->title,title,20);
    info->check_code=wrong_rom?id-1:id;
    return ROM_OK;
}
#define state_content_id(p,b) 0
#include "last_game.inc"
static void check(unsigned n) {
    for(unsigned i=0;i<256;++i)assert((access(path(i),F_OK)==0)==(i<n));
}
static void fill(unsigned n) {for(unsigned i=0;i<n;++i)make(i,0);}
int main(void) {
    lnr_path(folder,LNR_STATES,title,id);
    char root[90];snprintf(root,sizeof(root),"sd:%s",folder);
    assert(!mkdir("sd:",0700) && !mkdir("sd:" LNR_STATES,0700) && !mkdir(root,0700));
    menu_t m={.storage_prefix="sd:/"};
    bookkeeping_item_t *item=m.bookkeeping.history_items;
    lnr_trim_last_game(&m);
    *item=(bookkeeping_item_t){BOOKKEEPING_TYPE_ROM,"cart.z64"};
    cart_type=0;lnr_trim_last_game(&m);cart_type=CART_SC;
    m.storage_prefix="rom:/";lnr_trim_last_game(&m);m.storage_prefix="sd:/";
    assert(!rom_reads && !opened);
    fill(6);
    item->primary_path="removed";lnr_trim_last_game(&m);
    item->primary_path="cart.z64";wrong_rom=true;lnr_trim_last_game(&m);wrong_rom=false;
    assert(!inspected && !write_attempt);check(6);
    read_err=true;lnr_trim_last_game(&m);read_err=false;
    close_err=true;lnr_trim_last_game(&m);close_err=false;
    assert(!inspected && !write_attempt);
    for(int t=2;t<=5;++t) {
        make(3,t);lnr_trim_last_game(&m);check(6);
        assert(!write_attempt);
    }
    assert(!remove(path(3)));lnr_trim_last_game(&m);assert(!write_attempt);
    make(3,0);
    deny=true;lnr_trim_last_game(&m);deny=false;check(6);assert(write_attempt==1);
    change_at=inspected+6;lnr_trim_last_game(&m);check(6);assert(write_attempt==1);
    lnr_trim_last_game(&m);check(6);assert(write_attempt==1);
    make(5,0);make(0,1);make(1,1);lnr_trim_last_game(&m);check(4);
    lnr_trim_last_game(&m);check(4);
    make(2,1);lnr_trim_last_game(&m);check(4);
    make(0,0);make(1,0);lnr_trim_last_game(&m);check(4);
    make(2,0);lnr_trim_last_game(&m);check(2);
    unsigned before=inspected;lnr_trim_last_game(&m);check(2);assert(before==inspected);
    fill(8);make(6,1);assert(!trim_reserves(title,id));check(8);
    make(6,0);assert(trim_reserves(title,id)==6);check(2);
    fill(256);make(255,1);assert(!trim_reserves(title,id));check(256);
    make(255,0);assert(trim_reserves(title,id)==254);check(2);
    printf("Last game: 6->2, 8->2, 256->2, spare pair, higher saves, I/O failure, foreign, truncated, gapped and replaced files OK.\n");
}
