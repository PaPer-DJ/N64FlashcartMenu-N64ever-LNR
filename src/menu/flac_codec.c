#include "flac_stream.h"
#include <stdlib.h>
#include <string.h>
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#define DR_FLAC_NO_SIMD
#define DRFLAC_API static
#define DR_FLAC_IMPLEMENTATION
#include <dr_flac.h>
static drflac *stream;
static size_t read_cb(void *f,void *dst,size_t bytes) { return fread(dst,1,bytes,f); }
static drflac_bool32 seek_cb(void *f,int offset,drflac_seek_origin origin) {
    return fseek(f,offset,origin==DRFLAC_SEEK_SET ? SEEK_SET : origin==DRFLAC_SEEK_CUR ? SEEK_CUR : SEEK_END)==0;
}
static drflac_bool32 tell_cb(void *f,drflac_int64 *pos) { *pos=ftell(f); return *pos>=0; }
static void *bounded(size_t n,void *unused) {
    (void)unused;
    if(n>128*1024) return NULL;
    void *volatile guard=malloc(n+16*1024);
    if(!guard) return NULL;
    free(guard);
    return malloc(n);
}
static void release(void *p,void *unused) { (void)unused; free(p); }

void flac_end(void) {
    if(stream) drflac_close(stream);
    stream=NULL;
}
bool flac_active(void) { return stream!=NULL; }
bool flac_begin(FILE *f,int *hz,int *channels,float *seconds) {
    /* Native FLAC, STREAMINFO first; bound work space before opening the decoder. */
    unsigned char h[26];
    if(stream || fread(h,1,sizeof(h),f)!=sizeof(h) || memcmp(h,"fLaC",4) ||
       (h[4]&127) || h[5] || h[6] || h[7]!=34 || ((h[10]<<8)|h[11])>8192 ||
       ((h[20]>>1)&7)>1 || fseek(f,0,SEEK_SET)) return false;
    const drflac_allocation_callbacks cb={NULL,bounded,NULL,release};
    stream=drflac_open(read_cb,seek_cb,tell_cb,f,&cb);
    if(!stream) return false;
    if(!stream->totalPCMFrameCount || stream->channels<1 || stream->channels>2 ||
       stream->sampleRate<8000 || stream->sampleRate>48000 || stream->bitsPerSample>24) {
        flac_end();
        return false;
    }
    *hz=(int)stream->sampleRate;
    *channels=(int)stream->channels;
    *seconds=(float)stream->totalPCMFrameCount / *hz;
    return true;
}
int flac_pcm(short *out,int frames) {
    int got=(int)drflac_read_pcm_frames_s16(stream,frames,out);
    if(!got && stream->currentPCMFrame<stream->totalPCMFrameCount) return -1;
    return got;
}
bool flac_move(int seconds,int pending,bool rewind) {
    int64_t frame=rewind ? 0 : (int64_t)stream->currentPCMFrame - pending + (int64_t)seconds*stream->sampleRate;
    if(frame<0) frame=0;
    if(frame>=(int64_t)stream->totalPCMFrameCount) frame=stream->totalPCMFrameCount-1;
    return drflac_seek_to_pcm_frame(stream,frame);
}
float flac_fraction(int pending) {
    return (float)(stream->currentPCMFrame-pending)/stream->totalPCMFrameCount;
}
