/* CPU proxy only: same host, flags, and synthetic framebuffer.
 * No VI, real cartridge, SD timing or measured claims about hardware. */
#define main run_fixture
#include "igr_test.c"
#undef main
#include <time.h>
static volatile uint16_t old_preview[80*60];
static void old_capture(void) {
    struct ov_screen s;
    ov_screen_read(&s);
    for(unsigned y=0;y<60;y++){
        vi_frz_service();
        for(unsigned x=0;x<80;x++){
            unsigned px=(x*s.vis+s.vis/2u)/80,py=(y*s.height+s.height/2u)/60;
            unsigned pos=py*s.width+px;
            if(s.bpp==2)old_preview[y*80+x]=((vu16 *)s.fb)[pos];
            else{
                unsigned v=((vu32 *)s.fb)[pos];
                old_preview[y*80+x]=(((v>>27)&31)<<11)|(((v>>19)&31)<<6)|(((v>>11)&31)<<1)|1;
            }
        }
    }
}
static double measure(void (*fn)(void)) {
    double times[9];
    for(unsigned n=0;n<9;n++){
        clock_t start=clock();
        for(unsigned i=0;i<200;i++)fn();
        double v=(clock()-start)*1e6/(200.0*CLOCKS_PER_SEC);
        unsigned j=n;while(j && times[j-1]>v){times[j]=times[j-1];j--;}times[j]=v;
    }
    return times[4];
}
int main(void){
    for(unsigned w=320;w<=640;w*=2)for(unsigned b=2;b<=4;b+=2){
        unsigned h=w*3/4;
        init(w,w,h,b);
        for(unsigned i=0;i<w*h;i++)mem[i+1]=i*1234789u;
        old_capture();thumb_capture();
        for(unsigned y=0;y<THUMB_H;y++)for(unsigned x=0;x<THUMB_W;x++){
            unsigned offset=((y*h+h/2)/THUMB_H)*w+(x*w+w/2)/THUMB_W;
            uint8_t c=b==2?thumb_pack16(((vu16*)screen.fb)[offset]):thumb_pack32(((vu32*)screen.fb)[offset]);
            assert(((uint8_t*)thumb_buf)[y*THUMB_W+x]==c);
        }
        double t14=measure(old_capture),t15=measure(thumb_capture);
        printf("CPU host only %ux%u %u bpp: beta14 %.2f us, beta17 %.2f us. Median 9 x 200, PI simulated.\n",w,h,b*8,t14,t15);
    }
    return 0;
}
