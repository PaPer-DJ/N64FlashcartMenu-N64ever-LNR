/* Only the SDK I/O is mocked. Check the phase, scan mode and allocation
 * requested by the same video_output.h code as the MIPS build. */
enum { TV_NTSC=0, TV_MPAL=2, VI_AA_MODE_RESAMPLE=2, VI_AA_MODE_NONE=3,
       INTERLACE_HALF=1,INTERLACE_OFF=0, DEPTH_16_BPP=2, GAMMA_NONE=0,
       FILTERS_DISABLED=0,FILTERS_RESAMPLE=1 };
typedef struct { int width,height,interlaced; } resolution_t;
static int region=TV_PAL,vi_depth,vi_writes,vi_alloc,vi_filters,vi_scan,vi_mode,vi_height;
static unsigned phase;
static int get_tv_type(void){return region;}
static const bool VI_TIMING_PAL60=true, VI_TIMING_PAL=false;
static void vi_set_timing_preset(const bool *p){assert(region==TV_PAL && vi_depth);pal60=*p;vi_writes++;}
static void vi_write_begin(void){assert(!vi_depth);++vi_depth;}
static void vi_write_end(void){assert(vi_depth==1);--vi_depth;}
static void vi_set_interlaced(bool i){assert(vi_depth);vi_scan=i;}
static void vi_set_aa_mode(int aa){assert(vi_depth);vi_mode=aa;}
static void vi_set_yscale(int h){assert(vi_depth);vi_height=h;}
#define VI_Y_SCALE (&phase)
static void vi_write_masked(unsigned *r,unsigned mask,unsigned value){
    assert(vi_depth && r==&phase && mask==0x03FF0000 && !(value&~mask));
    *r=(*r&~mask)|value;
}
static void display_init(resolution_t r,int b,int n,int g,int f){
    assert(r.width==640 && r.height==481 && b==2 && n==2 && !g && f==FILTERS_DISABLED);
    vi_alloc++;
}
static void display_change(resolution_t r,int b,int n,int g,int f){
    assert(r.width==640 && r.height==480 && b==2 && n==2 && !g);
    vi_filters=f;
}
#include "video_output.h"
