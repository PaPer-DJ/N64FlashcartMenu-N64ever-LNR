#include <assert.h>
#include "inspect_card.h"
bool ui_spanish;
int main(void) {
    inspect_intro_t t={.slot=-1};
    assert(sizeof(t)<=8);
    const uint32_t hz=46875000u;
    const uint32_t base=UINT32_MAX-9000000u;
    for (int fps=5;fps<=60;fps+=5) {
        inspect_begin(&t,2047);
        for (int i=0;i<fps*3;i++) {
            uint32_t now=base+(uint64_t)i*hz/fps;
            assert(inspect_use_grid(&t,2047,true,i>0,now,hz/2)==(2*i<fps));
        }
        assert(!inspect_use_grid(&t,2047,true,true,base,hz/2));
    }
    inspect_begin(&t,6);
    assert(inspect_use_grid(&t,6,true,true,0,hz/2));
    assert(inspect_use_grid(&t,6,true,true,hz/2-1,hz/2));
    assert(!inspect_use_grid(&t,6,true,true,hz/2,hz/2));
    inspect_begin(&t,8);
    assert(inspect_use_grid(&t,8,true,false,0,hz/2));
    assert(inspect_use_grid(&t,8,true,false,hz,hz/2));
    assert(!inspect_use_grid(&t,8,true,true,hz+1,hz/2));
    inspect_begin(&t,0);
    assert(!inspect_use_grid(&t,0,false,true,0,hz/2));
    assert(!inspect_use_grid(&t,0,true,true,1,hz/2));
    inspect_begin(&t,2);
    assert(!inspect_use_grid(&t,3,true,true,1,hz/2));
    assert(!inspect_use_grid(&t,2,true,true,2,hz/2));
    inspect_begin(&t,9); inspect_cancel(&t);
    assert(!inspect_use_grid(&t,9,true,true,0,hz/2));
    assert(inspect_use_grid(&t,9,true,false,0,hz/2));
    game_meta_t m={.release_jp="1997-08-23",.release_us="1997-08-25",.release_eu="1997-11-07"};
    char buf[24];
    inspect_size(12<<20,buf); assert(!strcmp(buf,"12 MiB"));
    inspect_size(512<<10,buf); assert(!strcmp(buf,"512 KiB"));
    inspect_size(0,buf); assert(!*buf);
    assert(inspect_region('J',&m).date==m.release_jp);
    assert(inspect_region('P',&m).date==m.release_eu);
    assert(inspect_region('?',&m).date==NULL);
    assert(!strcmp(inspect_date(inspect_region('E',&m).date,buf),"1997-08-25"));
    ui_spanish=true;
    assert(!strcmp(inspect_date(inspect_region('E',&m).date,buf),"25/08/1997"));
    assert(!strcmp(inspect_date("1997",buf),"1997"));
    assert(!strcmp(inspect_date("personal",buf),"personal"));
    assert(!inspect_date(NULL,buf));
    puts("Inspect: first draw, 500 ms at 5..60 fps, CPU tick wrap, late/missing covers, switch, close, sizes and region dates OK.");
}
