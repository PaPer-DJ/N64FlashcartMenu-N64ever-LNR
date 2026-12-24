/* Compile the actual incremental FatFs scanner with a deterministic SD fixture. */
#include <assert.h>
#include "../src/menu/library.c"
#include "ext.inc"
static unsigned reads, opens, closes, slices, audio, ticks, cost;
static int size, fail_at;
unsigned get_ticks_ms(void) { return ticks; }
void sound_checkpoint(void) { audio++; }
int f_opendir(DIR *d,const char *path) {
    d->n=0;
    assert(!strcmp(path,"/") || !strcmp(path,"/sub"));
    d->depth=strlen(path)>1;
    opens++;
    return FR_OK;
}
int f_closedir(DIR *d) { (void)d; closes++; return 0; }
int f_readdir(DIR *d,FILINFO *info) {
    ticks+=cost; reads++;
    int n=d->n++;
    if (n==fail_at && d->depth) return 1;
    *info=(FILINFO){0};
    if (!d->depth) {
        const char *names[]={".","..","menu","._ignore.z64","skip.mp3","sc64menu.n64","sub","end.rom"};
        if (n<8) strcpy(info->fname,names[n]);
        if (n<=2 || n==6) info->fattrib=AM_DIR;
    } else if(n<size) {
        const char *ext[]={"NDD","n64","v64","z64"};
        snprintf(info->fname,sizeof(info->fname),"game-%d.%s",n,ext[n%4]);
    }
    return FR_OK;
}
static void run(int size_,int error,unsigned delay,int expected) {
    library_t l={.path=path_try_compact("sd:/")};
    size=size_; fail_at=error; cost=delay; ticks=UINT32_MAX-3;
    unsigned start=reads;
    for(;;) {
        unsigned before=reads, serviced=audio;
        bool done=library_scan_step(&l);
        ++slices;
        assert(audio>serviced && reads-before<=64);
        if(delay) assert((reads-before)*delay<4+delay);
        if (done) break;
        assert(!l.scanned && reads>before && reads-start<2200);
    }
    assert(l.scanned && l.count==expected && opens==closes);
    assert(l.partial==(error>=0?LIB_SCAN_IO:size_>=1024?LIB_SCAN_LIMIT:LIB_SCAN_COMPLETE));
    assert(scan.owner==NULL && !scan.top && !scan.reserve);
    if(expected>1) {
        assert(l.items[0].bookkeeping_type==BOOKKEEPING_TYPE_DISK);
        assert(!strcmp(path_get(l.items[0].primary_path),"sd:/sub/game-0.NDD"));
    }
    if(expected<LIBRARY_ITEMS_MAX) assert(!strcmp(path_get(l.items[expected-1].primary_path),"sd:/end.rom"));
    unsigned end=reads;
    assert(library_scan_step(&l) && reads==end);
    library_free_items(&l);
    assert(!l.count && !l.items && !l.scanned && !l.partial);
    path_free(l.path);
}
#include <unistd.h>
#include <sys/stat.h>
bool file_exists(char *s) { return !access(s,F_OK); }
static void test_pin_storage(void) {
    const char *path="libraries.ini";
    library_init(path);
    for(int i=0;i<3;i++) {
        char label[32];snprintf(label,sizeof(label),"sd:/Games %d",i);
        path_t *folder=path_try_compact(label);
        assert(folder && library_add(NULL,folder));
        path_free(folder);
    }
    assert(!mkdir("libraries.tmp",0700));
    assert(!library_remove(1) && library_count()==3 && !strcmp(library_get(1)->name,"Games 1"));
    assert(!rmdir("libraries.tmp"));
    assert(library_remove(1) && !library_remove(2));
    library_load();
    assert(library_count()==2 && !strcmp(path_get(library_get(1)->path),"sd:/Games 2"));
    assert(!rename(path,"libraries.bak"));
    library_load();assert(library_count()==2);
    assert(library_remove(0) && library_remove(0));
    library_load();assert(!library_count());
    library_deinit();
    puts("Pins: failed write, index compaction, interrupted rename and unpinning the last tab OK.");
}
int main(void) {
    test_pin_storage();
    library_init("libraries.ini");
    const char *real="sd:/01 - Nintendo 64";
    path_t *folder=path_try_compact(real);
    assert(folder && library_add(NULL,folder)); path_free(folder);
    library_load();
    assert(!strcmp(library_title(library_get(0)),"Nintendo 64"));
    assert(library_rename_tab(0,"01 - Nintendo 64"));
    library_load();
    assert(!strcmp(library_title(library_get(0)),"01 - Nintendo 64"));
    assert(library_rename_tab(0,"Juegos"));
    assert(!mkdir("libraries.tmp",0700));
    assert(!library_rename_tab(0,"Cambiado"));
    assert(!strcmp(library_title(library_get(0)),"Juegos"));
    assert(!rmdir("libraries.tmp"));
    library_load();
    assert(!strcmp(library_title(library_get(0)),"Juegos"));
    assert(!strcmp(path_get(library_get(0)->path),real));
    assert(!library_rename_tab(-1,"x") && !library_rename_tab(1,"x"));
    assert(!library_rename_tab(0,"01234567890123456789012345678901"));
    assert(library_rename_tab(0,""));
    library_load();
    assert(!strcmp(library_title(library_get(0)),"Nintendo 64"));
    assert(!strcmp(path_get(library_get(0)->path),real));
    assert(library_remove(0));
    library_deinit();
    puts("Library titles: legacy defaults, literal override, reset, invalid inputs and write failure OK.");
    run(0,-1,0,1); run(24,-1,1,25); run(1023,-1,0,1024); run(1024,-1,0,1024); run(1800,-1,0,1024);
    run(1100,-1,3,1024); run(1800,275,2,276);
    library_t l={.path=path_try_compact("sd:/")};
    assert(!library_scan_step(&l)); library_free_items(&l);
    assert(!scan.owner && !scan.top && !scan.reserve && opens==closes);
    path_free(l.path);
    printf("SD scanner OK: %u slices, %u reads, %u sound checkpoints, %u closed dirs. Cancel, tick wrap, error, second visit, limit OK.\n",slices,reads,audio,closes);
}
