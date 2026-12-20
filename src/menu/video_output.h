#ifndef LNR_VIDEO_OUTPUT_H
#define LNR_VIDEO_OUTPUT_H
#include "settings.h"

/* VI presets and register helpers come from libdragon (fakes in host tests).
 * PAL60 changes the timing family, independently of interlacing. */
enum { VIDEO_ORIGINAL, VIDEO_SMOOTH, VIDEO_PROGRESSIVE, VIDEO_MODES };
enum { VIDEO_TRIAL_MS=5000, VIDEO_WIDTH=640, VIDEO_HEIGHT=480 };
typedef struct {
    uint8_t mode;
    bool pal60;
} video_output_t;

static inline video_output_t video_saved(const settings_t *s) {
    return (video_output_t){
        s->force_progressive_scan ? VIDEO_PROGRESSIVE :
        s->smooth_interlaced ? VIDEO_SMOOTH : VIDEO_ORIGINAL,
        s->pal60_enabled
    };
}
static inline void video_store(settings_t *s, video_output_t v) {
    s->force_progressive_scan = v.mode == VIDEO_PROGRESSIVE;
    s->smooth_interlaced = v.mode == VIDEO_SMOOTH;
    s->pal60_enabled = v.pal60;
}
static inline bool video_50hz(video_output_t v) {
    return get_tv_type() == TV_PAL && !v.pal60;
}
static inline const char *video_signal(video_output_t v) {
    bool progressive = v.mode == VIDEO_PROGRESSIVE;
    if (video_50hz(v)) return progressive ? "288p" : "576i";
    return progressive ? "240p" : "480i";
}

/* Nonzero marker and bounds allow old or edited INI files to be read safely. */
static inline uint32_t preset_pack(const settings_t *s) {
    video_output_t v=video_saved(s);
    return (1u<<27) | v.mode | (v.pal60<<2) | (s->margin_x<<3) | (s->margin_y<<9)
        | ((s->offset_x+32)<<14) | ((s->offset_y+24)<<21);
}
static inline bool preset_read(uint32_t p,settings_t *s) {
    int x=(p>>3)&63,y=(p>>9)&31,dx=((p>>14)&127)-32,dy=((p>>21)&63)-24;
    if((p>>27)!=1 || (p&3)>=VIDEO_MODES || x<CRT_X_MIN || x>CRT_X_MAX ||
       y<CRT_Y_MIN || y>CRT_Y_MAX || dx < -x || dx>x || dy < -y || dy>y) return false;
    if(s) {
        video_store(s,(video_output_t){p&3,!!(p&4)});
        s->margin_x=x; s->margin_y=y; s->offset_x=dx; s->offset_y=dy;
    }
    return true;
}

/* Keep both RGBA16 surfaces and the 640x480 drawing coordinates live.
 * HALF and OFF both swap at every vblank in our pinned display driver.
 * The VI handler maintains the separate odd/even field offsets. vi_show()
 * updates only the low 12 bits of Y_SCALE, preserving this fractional phase.
 * Filtering with integral 2:1 sampling alone would skip alternate rows.
 * Start half a source row later to blend neighbours in hardware instead. */
static inline void video_apply(video_output_t v) {
    bool filtered = v.mode != VIDEO_ORIGINAL;
    vi_write_begin();
    if (get_tv_type() == TV_PAL)
        vi_set_timing_preset(v.pal60 ? &VI_TIMING_PAL60 : &VI_TIMING_PAL);
    vi_set_interlaced(v.mode != VIDEO_PROGRESSIVE);
    vi_set_aa_mode(filtered ? VI_AA_MODE_RESAMPLE : VI_AA_MODE_NONE);
    vi_set_yscale(VIDEO_HEIGHT);
    vi_write_masked(VI_Y_SCALE, 0x03FF0000u, filtered ? 0x02000000u : 0);
    vi_write_end();
}

static inline void video_init(const settings_t *s) {
    video_output_t v = video_saved(s);
    /* Reserve one zero-filled guard row on each surface for the last
     * bilinear tap. Switch to the logical height before the first draw.
     * The SDK reuses the allocation. This costs 2 x 1280 bytes once. */
    resolution_t res = {
        .width=VIDEO_WIDTH, .height=VIDEO_HEIGHT+1,
        .interlaced=v.mode == VIDEO_PROGRESSIVE ? INTERLACE_OFF : INTERLACE_HALF,
    };
    display_init(res, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    res.height=VIDEO_HEIGHT;
    display_change(res, DEPTH_16_BPP, 2, GAMMA_NONE,
                   v.mode == VIDEO_ORIGINAL ? FILTERS_DISABLED : FILTERS_RESAMPLE);
    video_apply(v);
}
#endif
