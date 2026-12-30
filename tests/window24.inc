/* Real scheduler, card hand-off and filesystem. Only controller, RDP,
 * audio readiness, RAM and clock are simulated here. */
#include <malloc.h>
#include "az_nav.h"
typedef struct {
    struct {entry_t *list;int entries;char *directory;} browser;
    struct {int emu_art;} settings;
} menu_t;
static struct {int mode,index,step;uint32_t since;surface_t image;} preview;
static int files_target;
static bool held, pop_multi,b_hold, permit,fail_alloc;
static char files_letter;
static uint32_t files_tick;
#define actions_direction_held() held
#define sound_allow_prefetch() permit
#define view_grid_preview_work() (&workspace)
#define path_get(d) (d)
#define memalign(a,n) (fail_alloc?NULL:memalign(a,n))
#include "es_window.h"
#undef memalign
static void move_to24(int pos) {
    window_move(pos,true);
    preview.index=pos;preview.step=0;preview.since=clock_ms;
    preview.image=(surface_t){0};
}
static void frames24(menu_t *m,int count){
    while(count--){
        flushes=0;
        window_view(m,&m->browser.list[preview.index]);
        clock_ms+=32;
    }
}
static void trace24(const unsigned char *src,int n,int fmt,int kind){
    enum { NUM=26 };
    char names[NUM][24],filename[192];
    entry_t list[NUM];
    menu_t m={.browser={list,NUM,"sd:/Sessions"},.settings={EMU_ART_FRONT}};
    assert(f_mkdir("/Sessions")==FR_OK && f_mkdir("/Sessions/media")==FR_OK &&
           f_mkdir("/Sessions/media/boxes")==FR_OK);
    char xml[12288]={0};
    for(int i=0;i<NUM;i++){
        snprintf(names[i],sizeof names[i],"Folder.%02d.nes",i);
        list[i]=(entry_t){.name=names[i],.type=ENTRY_TYPE_EMULATOR};
        snprintf(filename,sizeof filename,"/Sessions/media/boxes/Folder.%02d.%s",i,kind?"lnra":"png");
        unsigned char *replica=malloc(n);assert(replica);memcpy(replica,src,n);
        if(kind==2)replica[520]=i;
        put(filename,replica,n);free(replica);
        snprintf(xml+strlen(xml),sizeof(xml)-strlen(xml),
           "<game id='4'><path>./Folder.%02d.%s</path><name>Game %02d</name><desc>XML %02d, read the correct record from a different offset.</desc></game>\n",i,i%2?"7z":"zip",i,i);
    }
    put("/Sessions/gamelist.xml",(const unsigned char*)xml,strlen(xml));
    assert(scan(m.browser.directory,ES_ROMS|ES_MEDIA)==(1<<EMU_ART_FRONT));
    for(int pass=0;pass<3;pass++){
        ram=pass==1?4:8;fail_alloc=pass==2;
        es_catalog_bind(list,NUM);preview.index=-1;clock_ms=UINT32_MAX-31;
        permit=true; file_calls=0;ready=true;
        move_to24(0);held=true;frames24(&m,20);held=false;assert(!file_calls);
        frames24(&m,700);
        assert(preview.step<0 && preview.image.buffer);
        if(kind==2)assert(*(uint8_t*)preview.image.buffer==0);
        if(!pass && kind==2) {
            for(int i=1;i<=4;i++)assert(window_find(i));
            unsigned opens=file_calls;
            for(int i=1;i<=4;i++) {
                move_to24(i);frames24(&m,1);
                assert(preview.image.buffer && *(uint8_t*)preview.image.buffer==i);
            }
            assert(file_calls==opens);
            permit=false;frames24(&m,32);assert(file_calls==opens);permit=true;
            ready=false;frames24(&m,32);assert(file_calls==opens);ready=true;
            frames24(&m,1);assert(window.pending);
            move_to24(3);assert(!handles);frames24(&m,1);assert(*(uint8_t*)preview.image.buffer==3);
        }
        for(int i=1;i<=15;i++){
            move_to24(i);frames24(&m,700);assert(preview.image.buffer && !window.pending);
            if(kind==2)assert(*(uint8_t*)preview.image.buffer==i);
        }
        int cap=fail_alloc?2:(ram==4?2+kind:kind==2?16:kind==1?8:6);
        assert(window.allocated==cap);
        assert(catalog.complete && !catalog.fp && !handles);
        if(kind==2 && !pass) {
            unsigned before=file_calls;
            for(int i=14;i>=4;i--) {
                move_to24(i);frames24(&m,1);
                assert(preview.image.buffer && *(uint8_t*)preview.image.buffer==i);
            }
            assert(before==file_calls);
            frames24(&m,700);assert(window_find(3));
        }
        int focus=preview.index;
        bool reuse=kind==2;
        flushes=0;
        if(reuse)es_reuse_ci8(names[focus],preview.image,&workspace);
        window_drop();es_cancel();assert(!handles);
        unsigned before=file_calls;
        flushes=0;
        es_begin(m.browser.directory,names[focus],1,true,&workspace);
        const es_view_t *card;
        for(int t=0;;t++) {
            assert(t<1000);
            card=es_step();assert(card);
            if(!card->busy)break;
        }
        assert(card->description && card->art.buffer && atoi(card->description+4)==focus);
        if(reuse)assert(*(uint8_t*)card->art.buffer==focus);
        assert(file_calls==before+(reuse?1:2));
        draw(card->art);
        es_cancel();es_catalog_bind(NULL,0);
        assert(!handles && !live_dirs);
        if(kind==2 && !fail_alloc) {
            /* Traverse a long enough run to exhaust the initial look-ahead.
             * The simulated clock advances 32 ms per frame plus one per
             * timer sample. This is a scheduler test, not a hardware FPS. */
            es_catalog_bind(list,NUM);preview.index=-1;
            move_to24(0);frames24(&m,700);
            unsigned shown=0,instant=0,opens=file_calls;
            for(int i=1;i<=16;i++) {
                move_to24(i);frames24(&m,1);
                instant+=!!preview.image.buffer;
                frames24(&m,7);
                if(preview.image.buffer){
                    assert(*(uint8_t*)preview.image.buffer==i);
                    shown++;
                }
            }
            assert(shown==16 && instant==16);
            printf("CI8 %d MiB, 16 steps of 8 frames: %u visible, %u first frame, %u additional opens.\n",
                    ram,shown,instant,file_calls-opens);
            window_drop();es_cancel();es_catalog_bind(NULL,0);
            /* Catch the decoder with a partial speculative read and
             * promote it. Check the SD handle and first pixel throughout. */
            es_catalog_bind(list,NUM);preview.index=-1;
            move_to24(8);
            for(int t=0;!window.pending || preview.step>=0;t++){
                assert(t<200);frames24(&m,1);
            }
            int target=window.pending-1;
            assert(active && active->speculative && target!=8);
            unsigned before_move=file_calls;
            move_to24(target);assert(window.pending==target+1 && active);
            held=true;unsigned prior_reads=reads;
            frames24(&m,2);held=false;assert(reads==prior_reads);
            for(int t=0;!preview.image.buffer;t++) {assert(t<5);frames24(&m,1);}
            assert(*(uint8_t*)preview.image.buffer==target && file_calls==before_move);
            /* Both shared lanes and private tiles can be the selection.
             * The card touches the text lane even if CI8 was handed off. */
            frames24(&m,130);
            assert(window_find(target-1) && window_find(target+1));
            es_tile_t *s=window_find(target);
            assert(s && s->kind==2);flushes=0;
            surface_t copy=es_reuse_ci8(names[target],s->image,&workspace);
            window_park(s,copy);
            es_cancel();es_catalog_pause();preview.index=-1;
            assert(window.parked && !window.pending && !handles);
            es_begin(m.browser.directory,names[target],1,true,&workspace);
            const es_view_t *v;
            do {v=es_step();assert(v);}while(v->busy);
            assert(*(uint8_t*)v->art.buffer==target && v->description && atoi(v->description+4)==target);
            memset(workspace.focus.bytes,0xCC,COVER_WORK_BYTES);
            es_cancel();window.parked=false;
            before_move=file_calls;move_to24(target);frames24(&m,1);
            assert(*(uint8_t*)preview.image.buffer==target && before_move==file_calls);
            int kept=0;
            for(int i=2;i<window.allocated;i++)if(window.tile[i].key) {
                int k=window.tile[i].key-1;
                move_to24(k);frames24(&m,1);kept++;
                assert(*(uint8_t*)preview.image.buffer==k && file_calls==before_move);
            }
            assert(kept>0);
            puts("Catch prefetch without reopening, hold, reverse, warm B from CI8 card and retained private tiles OK.");
            window_drop();es_cancel();es_catalog_bind(NULL,0);
        }


    }
    printf("%s browser kind %d: 8/4 MiB, low memory fallback, matching thumbnails, XML offsets on FAT and card OK.\n",
            fmt==FM_FAT32?"FAT32":"exFAT",kind);
    if(kind==2)puts("CI8 warm cache: 4 look-ahead hits, reverse 11/11 with zero file opens, held, cancellation, audio and card reuse OK.");
}
