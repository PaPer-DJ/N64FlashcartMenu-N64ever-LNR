#ifndef MENU_COVER_CACHE_H
#define MENU_COVER_CACHE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/* Background loading workspace, independent of the number of favorites. The largest
   original in this build needs 50,080 bytes, including in-place margin.
   CI checks that both lanes can hold every original at its native size. */
#define COVER_SLOT_COUNT 24 /* original marquee budget */
/* Upper bounds, never a reservation at boot. Compact tiles can cover
   four landscape rows plus two each way. Native sprites can look three
   rows each way, with extra slots for mixed Japanese/landscape layouts. */
#define COVER_GRID_LIMIT 40
#define COVER_NATIVE_LIMIT 56
#define COVER_COMPACT_DEPTH 2
#define COVER_NATIVE_DEPTH 3
typedef struct { void *pixels; unsigned size; } cover_reuse_t;
#define COVER_WORK_BYTES (50 * 1024)
typedef struct {
    uint8_t bytes[COVER_WORK_BYTES] __attribute__((aligned(64)));
} cover_scratch_t;

typedef struct {
    cover_scratch_t next;    /* prepare the next static cell, never used as a live texture */
    cover_scratch_t focus;   /* native source for selection and zoom */
} cover_work_t;

typedef enum {
    COVER_OK, COVER_MISSING, COVER_RAM, COVER_READ, COVER_CODE, COVER_FORMAT, COVER_DEFER
} cover_result_t;

typedef struct {
    cover_scratch_t *scratch;
    cover_reuse_t *reuse;    /* one outgoing tile, valid only during the call */
    bool prefetch;
    bool allow_png;
    bool selected;          /* first load can also prime the native focus */
    cover_result_t result;
    int cell_w, cell_h;     /* actual screen pixels, excluding captions */
} cover_request_t;

/* Same geometry as the original single-pass RDP draw, including truncation
   and centering. Never enlarge a cached image when the destination changes. */
typedef struct {
    float scale;
    int x, y;
} cover_fit_t;

static inline cover_fit_t cover_fit(int sw, int sh, int w, int h) {
    float sx = (float)w / sw, sy = (float)h / sh;
    float scale = sx < sy ? sx : sy;
    return (cover_fit_t){scale, (w - (int)(sw * scale)) / 2, (h - (int)(sh * scale)) / 2};
}

static inline bool cover_can_copy(int w, int h, int dst_w, int dst_h, bool zoom) {
    return !zoom && w == dst_w && h == dst_h;
}

/* Omit only matching pairs of black border pixels from the static copy.
   The original scale and sample origin never change. */
typedef struct { int w, h; } cover_rect_t;

static inline cover_rect_t cover_rect(int sw, int sh, int w, int h) {
    cover_fit_t fit = cover_fit(sw, sh, w, h);
    /* Leave a guard pixel at each edge for fractional RDP coverage. */
    int cw = fit.x > 1 ? w - 2*(fit.x - 1) : w;
    int ch = fit.y > 1 ? h - 2*(fit.y - 1) : h;
    return (cover_rect_t){cw, ch};
}

/* A display copy may have a padded stride, never fewer pixels than the
   actual on-screen rectangle. Round allocation up to full cache lines. */
static inline unsigned cover_stride(unsigned w) { return ((w + 3u) & ~3u) * 2u; }
static inline unsigned cover_bytes(unsigned w, unsigned h) {
    return (cover_stride(w) * h + 63u) & ~63u;
}

/* Same size source as libdragon's asset_load(). No SEEK_END or stdio
   read-ahead before the asset API takes over the descriptor. */
static inline int cover_file_size(FILE *f) {
    struct stat st;
    return fstat(fileno(f), &st) == 0 && st.st_size > 0 && st.st_size <= 64 * 1024 * 1024
        ? (int)st.st_size : 0;
}

#endif
