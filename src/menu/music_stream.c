/* Private buffered descriptor for the pinned libdragon WV64 v6 VADPCM
   decoder. SD IO and all mixer requests run on the menu thread. */
#include <libdragon.h>
#include <system.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include "music_stream.h"

#define PAGE_BYTES 4096u
#define WAV_HEADER_MAX 380u
#define WAV_CHANNEL_BYTES 6144
#define STREAM_PREFIX "lnrmusic:/"
typedef struct {
    int fd;
    uint32_t length, base, pos, end, cap;
    bool bad;
    uint8_t bytes[] __attribute__((aligned(16)));
} music_reader_t;
static music_reader_t *reader;
static wav64_t *wave;
static int proxy = -1;
static bool mounted;

static uint32_t be32(const uint8_t *b) {
    return ((uint32_t)b[0]<<24) | ((uint32_t)b[1]<<16) | ((uint32_t)b[2]<<8) | b[3];
}

/* Never give untrusted offsets, state sizes, Huffman/seek tables or
   pointers to the SDK's assertion-based asset loader. The only supported
   external profile is the one written by the LNR converter. */
static bool profile(music_reader_t *r) {
    const uint8_t *b = r->bytes;
    if (r->end < WAV_HEADER_MAX || memcmp(b,"WV64",4) ||
        b[4]!=6 || b[5]!=1 || (b[6]!=1 && b[6]!=2) || b[7]!=16 ||
        be32(b+8)!=22050 || be32(b+24)!=48 || b[28]!=4 || b[29]!=2) return false;
    const uint32_t samples = be32(b+12);
    if (samples < 4096 || samples >= WAVEFORM_MAX_LEN ||
        (be32(b+16) && be32(b+16)!=samples)) return false;
    /* Zero flags, no seek points and no caller-provided pointer values. */
    for (unsigned i=30;i<48;i++) if (b[i]) return false;
    r->base = 124u+128u*b[6];
    uint32_t frames = ((samples+31u)/32u)*2u;
    return be32(b+20)==r->base && r->length==r->base+frames*9u*b[6];
}

/* On disk, read aligned pages sequentially. In RAM, pos..end is a
   continuous window across wrap. A seek to the current offset is free. */
static void fill_page(music_reader_t *r) {
    if (r->bad || r->end>=r->length || r->cap-(r->end-r->pos)<PAGE_BYTES) return;
    uint32_t at = r->end % r->cap;
    uint32_t n = r->length-r->end;
    if (n>PAGE_BYTES) n=PAGE_BYTES;
    if (n>r->cap-at) n=r->cap-at;
    int got=read(r->fd, r->bytes+at, n);
    if (got!=(int)n) { r->bad=true; return; }
    r->end+=n;
}
static int virtual_seek(void *ctx,int offset,int origin) {
    music_reader_t *r=ctx;
    int64_t next=(int64_t)offset+(origin==SEEK_CUR?r->pos:origin==SEEK_END?r->length:0);
    if (next<0 || next>r->length) { r->bad=true; return -1; }
    if (next != r->pos) {
        /* Only the SDK's seek to the beginning of a loop can move back.
           Never re-read the validated header from the card. */
        if (next!=r->base && !(next>=r->pos && next<=r->end)) {
            r->bad=true; return -1;
        }
        if (next<r->pos || next>r->end) {
            uint32_t page=(uint32_t)next & ~(PAGE_BYTES-1u);
            if (lseek(r->fd,page,SEEK_SET)!=(off_t)page) { r->bad=true; return -1; }
            r->pos=r->end=page;
            fill_page(r);
            if (r->bad) return -1;
        }
        r->pos=(uint32_t)next;
    }
    return r->pos;
}

static int virtual_read(void *ctx,uint8_t *out,int n) {
    music_reader_t *r=ctx;
    if (n<=0) return 0;
    uint32_t start=r->pos;
    if ((uint32_t)n>r->length-start) r->bad=true;
    int left=n;
    while (left && !r->bad) {
        if (r->pos==r->end) fill_page(r);
        uint32_t i=r->pos%r->cap, avail=r->end-r->pos;
        if (!avail) { r->bad=true; break; }
        if (avail>r->cap-i) avail=r->cap-i;
        if (avail>(unsigned)left) avail=left;
        memcpy(out+n-left,r->bytes+i,avail);
        r->pos+=avail;
        left-=avail;
    }
    /* Reject predictor indexes outside the four-entry codebook. */
    if (!r->bad && start>=r->base) {
        for (int i=0;i<n;i+=9) if ((out[i]&15)>3) { r->bad=true; break; }
    }
    /* A short read would assert inside libdragon. Conceal this block and
       let bgm_tick tear down the stream outside the mixer callback. */
    if (r->bad) memset(out,0,n);
#ifdef N64
    /* The decoder supplies CachedAddr() over a mixer buffer shared with
       the RSP. These bytes were CPU-copied, so publish them before the
       coprocessor reads the frame and replaces it with PCM. The SDK
       handles the header/codebook separately. */
    if (start>=r->base) data_cache_hit_writeback_invalidate(out,n);
#endif
    return n;
}
static void *virtual_open(char *path,int flags) {
    (void)path; (void)flags;
    return proxy<0 ? reader : NULL;
}
static int virtual_close(void *ctx) { (void)ctx; return 0; }
static int virtual_stat(void *ctx,struct stat *st) {
    memset(st,0,sizeof(*st));
    st->st_mode=S_IFREG|0444;
    st->st_size=((music_reader_t*)ctx)->length;
    return 0;
}
static filesystem_t ring_fs={
    .open=virtual_open,.read=virtual_read,.lseek=virtual_seek,
    .close=virtual_close,.fstat=virtual_stat
};

/* Internal libdragon API, pinned with the format and the toolchain.
   The caller retains the file descriptor. */
extern wav64_t *wav64_loadfd(int fd,const char *name,wav64_loadparms_t *parms);

void music_stream_close(void) {
    if (wave) { wav64_close(wave); wave=NULL; }
    if (proxy>=0) { close(proxy); proxy=-1; }
    if (reader) {
        if (reader->fd>=0) close(reader->fd);
        free(reader); reader=NULL;
    }
}
stream_result_t music_stream_open(const char *path,int channel,bool repeat) {
    if (reader) return STREAM_BAD;
    if (!mounted) {
        if (attach_filesystem(STREAM_PREFIX,&ring_fs)) return STREAM_NO_RAM;
        mounted=true;
    }
    uint32_t cap=is_memory_expanded()?4*PAGE_BYTES:2*PAGE_BYTES;
    reader=calloc(1,sizeof(*reader)+cap);
    if (!reader) return STREAM_NO_RAM;
    reader->cap=cap;
    reader->fd=open(path,O_RDONLY);
    struct stat st;
    if (reader->fd<0 || fstat(reader->fd,&st) || st.st_size<380 || st.st_size>0x3fffffff) goto fail;
    reader->length=st.st_size;
    fill_page(reader);
    if (!profile(reader)) goto fail;
    while (!reader->bad && reader->end<reader->length && reader->end<cap) fill_page(reader);
    if (reader->bad) goto fail;
    proxy=open(STREAM_PREFIX "song.wav64",O_RDONLY);
    if (proxy<0) goto fail;
    wave=wav64_loadfd(proxy,"SD WAV64",NULL);
    if (!wave || reader->bad) goto fail;
    mixer_ch_set_limits(channel,16,22050,WAV_CHANNEL_BYTES);
    wav64_set_loop(wave,repeat);
    wav64_play(wave,channel);
    return STREAM_OK;
fail:
    music_stream_close();
    return STREAM_BAD;
}
bool music_stream_failed(void) { return reader && reader->bad; }
void music_stream_idle(void) { if (reader) fill_page(reader); }
