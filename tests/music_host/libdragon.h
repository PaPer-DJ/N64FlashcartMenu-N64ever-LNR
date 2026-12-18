#ifndef LNR_TEST_AUDIO
#define LNR_TEST_AUDIO
/* Host-only boundary. File IO, playlist logic, playback callbacks and the
 * scalar minimp3 decoder are real. No emulation of the RSP or AI clock. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <dirent.h>
typedef struct { int size; int16_t pcm[4608]; } samplebuffer_t;
typedef struct {
    const char *name;
    int bits, channels, len, loop_len;
    float frequency;
    void (*read)(void*,samplebuffer_t*,int,int,bool);
    void *ctx;
    unsigned __uuid;
} waveform_t;
typedef struct { bool open, loop; } wav64_t;
typedef struct { unsigned used; } heap_stats_t;
#define WAVEFORM_MAX_LEN 0x1fffffff
typedef struct dirent dir_t;
static waveform_t *stream;
static DIR *folder;
static unsigned scans, wav_plays, starts, bound, reads;
static bool running, internal;
static float gain;
static unsigned get_ticks(void) { return 45; }
static int dir_findnext(const char *s, dir_t *d) {
    (void)s;
    struct dirent *next = readdir(folder);
    if (!next) { closedir(folder); folder=NULL; return -1; }
    d->d_type = next->d_type;
    strcpy(d->d_name,next->d_name);
    return 0;
}
static int dir_findfirst(const char *s, dir_t *d) {
    ++scans; assert(!folder);
    folder=opendir(s);
    return folder ? dir_findnext(s,d) : -1;
}
static void mixer_ch_stop(int ch) {
    assert(ch==2); running=internal=false; stream=NULL;
}
static bool mixer_ch_playing(int ch) { assert(ch==2); return running; }
static void mixer_ch_set_limits(int ch, int bits, float hz, int maxsz) {
    assert(!running && ch==2 && bits==16);
    assert((hz==48000 && maxsz==9216) || (hz==22050 && maxsz==6144));
    bound=maxsz;
}
static void mixer_ch_set_vol(int ch,float l,float r) {
    assert(ch==2 && l==r && l>=0 && l<=1); gain=l;
}
static void mixer_ch_play(int ch,waveform_t *w) {
    assert(ch==2 && !running && w && !w->__uuid && bound==9216);
    w->__uuid=++starts; stream=w; running=true;
}
static void *samplebuffer_append(samplebuffer_t *s, int n) {
    assert(n>0 && n*stream->channels*2<=bound);
    s->size=n; ++reads; return s->pcm;
}
static const char *rom_track;
static void wav64_open(wav64_t *w, const char *s) {
    assert((!strcmp(s,"rom:/bgm.wav64") || !strcmp(s,"rom:/01-Anden-de-neon.wav64")) && !w->open);
    rom_track=s; w->open=true; w->loop=false;
}
static void wav64_set_loop(wav64_t *w,bool loop) { assert(w->open); w->loop=loop; }
static void wav64_play(wav64_t *w,int ch) {
    assert(ch==2 && w->open && bound==6144 && !running);
    internal=running=true; ++wav_plays; ++starts;
}
static void wav64_close(wav64_t *w) { assert(!running && w->open); w->open=false; }
static void sys_get_heap_stats(heap_stats_t *st) { st->used=running ? bound : 0; }
#endif
