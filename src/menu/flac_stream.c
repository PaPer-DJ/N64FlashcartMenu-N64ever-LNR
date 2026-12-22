#include "flac_stream.h"
/* Always use the same decoder in the host harness and in the cartridge.
 * On the N64 keep dr_flac on the cartridge until an audio file needs it. */
#ifdef N64
#include <dlfcn.h>
#include <malloc.h>
#include <stdlib.h>
static void *module;
static bool (*open_codec)(FILE *,int *,int *,float *);
static void (*close_codec)(void);
static int (*read_codec)(short *,int);
static bool (*move_codec)(int,int,bool);
static float (*percent_codec)(int);
bool flac_active(void) { return module!=NULL; }
void flac_end(void) {
    if(module) {
        close_codec();
        dlclose(module);
        module=NULL;
    }
}
bool flac_begin(FILE *f,int *hz,int *channels,float *seconds) {
    if(module) return false;
    /* libdragon asset_load asserts on OOM. This uncompressed, fixed-size
       ROM module and its import table must fit before calling dlopen. */
    void *volatile guard=memalign(16,192*1024);
    if(!guard) return false;
    free(guard);
    void *m=dlopen("rom:/lnr_flac.dso",RTLD_NOW|RTLD_LOCAL);
    if(!m) return false;
    open_codec=dlsym(m,"flac_begin");
    close_codec=dlsym(m,"flac_end");
    read_codec=dlsym(m,"flac_pcm");
    move_codec=dlsym(m,"flac_move");
    percent_codec=dlsym(m,"flac_fraction");
    if(!open_codec || !close_codec || !read_codec || !move_codec || !percent_codec ||
       !open_codec(f,hz,channels,seconds)) {
        dlclose(m);
        return false;
    }
    module=m;
    return true;
}
int flac_pcm(short *out,int frames) { return read_codec(out,frames); }
bool flac_move(int s,int pending,bool restart) { return move_codec(s,pending,restart); }
float flac_fraction(int pending) { return percent_codec(pending); }
#else
#include "flac_codec.c"
#endif
