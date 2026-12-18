/* N64ever-LNR. The stock MP3 viewer and the background share a channel,
 * but never a decoder, SD file or live sample buffer. */
#include <libdragon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "bgm.h"
#include "music_stream.h"
#include <sys/stat.h>
#include "sound.h"
#include "mp3_player.h"

#define MUSIC_CH SOUND_MP3_PLAYER_CHANNEL
#define BUILTIN_MIX_BYTES 6144
#define NAME_BYTES 256
#define MAX_SKIPS 4
_Static_assert(BUILTIN_MIX_BYTES >= (22050/25+128)*4, "WAV64 stereo read margin");

static bool permitted;
static enum { STOPPED, ORBIT, NEON, EXTERNAL, EXTERNAL_WAV } active;
static music_status_t status;
static unsigned heap_bytes;
static wav64_t builtin; /* One shared streaming decoder for the two ROM loops. */
static char *current; /* one basename in playlist mode, never the whole directory */
static unsigned random_state;

const char *bgm_playing(void) {
    return active == NEON ? "Andén de neón" : active == ORBIT ? "Órbita 64" : current;
}
music_status_t bgm_status(void) { return status; }
unsigned bgm_heap_bytes(void) { return heap_bytes; }

static bool valid_song(const char *s) {
    if (!s || s[0]=='.' || s[0]==' ' || strpbrk(s,"/:\\\r\n")) return false;
    size_t n = strlen(s);
    return n<NAME_BYTES && ((n>4 && !strcasecmp(s+n-4,".mp3")) ||
        (n>6 && !strcasecmp(s+n-6,".wav64")));
}

static unsigned roll(void) {
    if (!random_state) random_state = (unsigned)get_ticks() | 1;
    unsigned x = random_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return random_state = x;
}

/* Search both locations on selection only, so a saved beta 2 track remains
 * playable after installing the demo. Identical names resolve to music/. */
static int root_len(const char *prefix) {
    int len=strlen(prefix);
    return len && prefix[len-1]=='/' ? len-1 : len;
}
static const char *const paths[]={BGM_FOLDER,BGM_LEGACY_FOLDER};

/* A bounded-space pass per selection / end of song.
 * Strict ordering is case-insensitive. Shuffle excludes the current song.
 * No cursor is left open and no scan runs on steady-state frames. */
static bool pick(const char *prefix, const char *after, int dir, bool wrap, bool prefer_mp3, char *out) {
    char folder[64], candidate[NAME_BYTES] = "", edge[NAME_BYTES] = "";
    if (!prefix) return false;

    unsigned seen = 0;
    dir_t ent;
    for (unsigned location=0; location<2; ++location) {
      int n=snprintf(folder,sizeof(folder),"%.*s%s",root_len(prefix),prefix,paths[location]);
      if (n<0 || (size_t)n>=sizeof(folder)) continue;
      for (int r = dir_findfirst(folder,&ent); r == 0; r = dir_findnext(folder,&ent)) {
        const char *s = ent.d_name;
        if (ent.d_type == DT_DIR || !valid_song(s)) continue;
        int cmp = after && *after ? strcasecmp(s,after) : dir;
        if (!dir) {
            if (after && *after && cmp == 0) strcpy(edge,s);
            else if (roll() % ++seen == 0) strcpy(candidate,s);
            continue;
        }
        /* At SD entry prefer the first MP3 in music/, even with the beta 3
           WAV64 demo on the card. Reuse the wrap slot during this first scan. */
        if (prefer_mp3) {
            if (!location && !strcasecmp(strrchr(s,'.'),".mp3") &&
                (!*edge || strcasecmp(s,edge)<0)) strcpy(edge,s);
        } else if (wrap && (!*edge || strcasecmp(s,edge)*dir < 0)) strcpy(edge,s);
        if (cmp*dir > 0 && (!*candidate || strcasecmp(s,candidate)*dir < 0)) strcpy(candidate,s);
      }
    }
    const char *winner = prefer_mp3 && *edge ? edge : *candidate ? candidate : edge;
    if (!*winner) return false;
    strcpy(out,winner);
    return true;
}

bool bgm_choose_track(const char *prefix, settings_t *cfg, int direction) {
    if (!pick(prefix, cfg->bgm_track, direction < 0 ? -1 : 1, true, false, cfg->bgm_track))
        return false;
    cfg->bgm_source = BGM_SINGLE;
    return true;
}

void bgm_cycle(const char *prefix, settings_t *cfg, int direction) {
    int pos = cfg->bgm_source;
    int d = direction < 0 ? -1 : 1;
    if (pos == BGM_ORBIT && d < 0) pos = BGM_NEON;
    else if (pos == BGM_NEON && d > 0) pos = BGM_ORBIT;
    else if (pos == BGM_SINGLE || (pos == BGM_SHUFFLE && d > 0) || (pos == BGM_NEON && d < 0)) {
        const char *start = pos == BGM_SINGLE ? cfg->bgm_track : "";
        if (pick(prefix,start,d,false,false,cfg->bgm_track)) {
            cfg->bgm_source = BGM_SINGLE;
            return;
        }
        pos = d > 0 ? BGM_NEON : BGM_SHUFFLE;
    } else pos += d;
    cfg->bgm_track[0] = 0;
    cfg->bgm_source = pos;
}

static void stop_decoder(void) {
    if (active == ORBIT || active == NEON || active == EXTERNAL_WAV) {
        mixer_ch_stop(MUSIC_CH);
        if (active!=EXTERNAL_WAV) wav64_close(&builtin);
        else music_stream_close();
        mp3player_mixer_init();
    } else if (active == EXTERNAL) mp3player_deinit();
    active=STOPPED;
}
static void stop(void) {
    stop_decoder();
    free(current);
    current = NULL;
    active = STOPPED;
    heap_bytes = 0;
}

void bgm_suspend(void) {
    if (permitted) stop();
    permitted = false;
}

void bgm_set_level(const settings_t *cfg) {
    if (!active) return;
    float gain = 0.1f * cfg->bgm_volume;
    mixer_ch_set_vol(MUSIC_CH, gain, gain);
}

/* The libdragon mixer asserts on allocation failure. Check a contiguous
 * block first, including space for the UI, file metadata and allocator.
 * Menu-thread only. The scratch check is released before opening audio. */
__attribute__((noinline)) static bool room(size_t size) {
    /* Keep this probe observable with GCC's malloc DCE + LTO. */
    void *volatile p = malloc(size + 40*1024);
    if (!p) return false;
    free(p);
    return true;
}

static void play_builtin(const settings_t *cfg, bool neon) {
    if (!room(12*1024)) { status = MUSIC_MEMORY; return; }
    heap_stats_t before, after;
    sys_get_heap_stats(&before);
    mixer_ch_set_limits(MUSIC_CH,16,22050,BUILTIN_MIX_BYTES);
    wav64_open(&builtin,neon ? "rom:/01-Anden-de-neon.wav64" : "rom:/bgm.wav64"); /* streamed from DFS */
    wav64_set_loop(&builtin,true);
    wav64_play(&builtin,MUSIC_CH);
    active = neon ? NEON : ORBIT;
    bgm_set_level(cfg);
    sys_get_heap_stats(&after);
    heap_bytes = after.used > before.used ? after.used - before.used : 0;
}

/* Only one decoder and one pool of compressed data are live at a time.
   Keep the same memory safety margin used for the built-in loop. */
static music_status_t start_file(const char *path, bool repeat) {
    if (!strcasecmp(strrchr(path,'.'), ".wav64")) {
        if (!room(28*1024)) return MUSIC_MEMORY;
        stream_result_t result=music_stream_open(path,MUSIC_CH,repeat);
        if (result==STREAM_NO_RAM) return MUSIC_MEMORY;
        if (result!=STREAM_OK) return MUSIC_FILE;
        active=EXTERNAL_WAV;
    } else {
        if (!room(40*1024) || mp3player_init()!=MP3PLAYER_OK) return MUSIC_MEMORY;
        active=EXTERNAL;
        mp3player_err_t res=mp3player_load((char*)path);
        if (res==MP3PLAYER_OK) res=mp3player_play();
        if (res!=MP3PLAYER_OK) {
            stop_decoder();
            return res==MP3PLAYER_ERR_OUT_OF_MEM?MUSIC_MEMORY:MUSIC_FILE;
        }
    }
    return MUSIC_OK;
}

static bool load_track(const char *prefix, const settings_t *cfg, bool advance) {
    stop_decoder();
    status=MUSIC_FILE;
    heap_stats_t before,after;
    sys_get_heap_stats(&before);
    if (!prefix) return false;
    const bool single = cfg->bgm_source == BGM_SINGLE;
    if (single) {
        if (!valid_song(cfg->bgm_track)) return false;
        strcpy(current,cfg->bgm_track);
    }
    char first_bad[NAME_BYTES] = "";
    for (int attempt = 0; attempt < MAX_SKIPS; ++attempt) {
        int dir = cfg->bgm_source == BGM_SHUFFLE && !attempt ? 0 : 1;
        if (!single && !pick(prefix, advance || attempt ? current : "", dir, true,
                            !advance && !attempt && dir==1, current)) break;
        if (*first_bad && !strcasecmp(current,first_bad)) break;
        char path[NAME_BYTES + 64];
        for (unsigned l=0;l<2;l++) {
            int n=snprintf(path,sizeof(path),"%.*s%s/%s",root_len(prefix),prefix,paths[l],current);
            if (n<=0 || (size_t)n>=sizeof(path)) break;
            struct stat st;
            if (stat(path,&st) || !S_ISREG(st.st_mode)) continue;
            status=start_file(path,single);
            if (status==MUSIC_OK) {
                bgm_set_level(cfg);
                sys_get_heap_stats(&after);
                heap_bytes=NAME_BYTES+(after.used>before.used?after.used-before.used:0);
                return true;
            }
            if (status==MUSIC_MEMORY) return false;
            break;
        }
        if (single) break;
        if (!attempt) strcpy(first_bad,current);
    }
    return false;
}

void bgm_apply(const char *prefix, const settings_t *cfg) {
    if (!permitted) return;
    stop();
    sound_reset_stats();
    status = MUSIC_OK;
    if (!cfg->bgm_enabled) return;
    if (bgm_is_sd(cfg->bgm_source)) {
        status=MUSIC_MEMORY;
        current=calloc(NAME_BYTES,1);
        if (current && load_track(prefix,cfg,false)) return;
        stop();
    }
    play_builtin(cfg,cfg->bgm_source==BGM_NEON);
}

void bgm_resume(const char *prefix, const settings_t *cfg) {
    if (permitted) return;
    permitted = true;
    bgm_apply(prefix,cfg);
}

void bgm_tick(const char *prefix, const settings_t *cfg, bool idle) {
    if (active==EXTERNAL_WAV) {
        if (!music_stream_failed()) {
            if (mixer_ch_playing(MUSIC_CH)) {
                music_stream_idle();
                return;
            }
            if (load_track(prefix,cfg,true)) return;
        }
    } else if (active!=EXTERNAL) return;
    else if (mp3player_process() == MP3PLAYER_OK) {
        if (!mp3player_is_finished()) {
            if (idle) mp3player_prefetch();
            return;
        }
        if (cfg->bgm_source == BGM_SINGLE) {
            if (mp3player_play() == MP3PLAYER_OK) return;
        } else if (load_track(prefix,cfg,true)) return;
    }
    /* A bad or removed track must not make us rescan the SD on every frame. */
    stop();
    if (status == MUSIC_OK) status = MUSIC_FILE;
    play_builtin(cfg,false);
}
