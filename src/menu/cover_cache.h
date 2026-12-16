#ifndef MENU_COVER_CACHE_H
#define MENU_COVER_CACHE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/* Only the 4 MiB gallery and marquee need this pool. One tile holds at
   most 64 x 46 RGBA5551 pixels, or the same area in portrait orientation.
   The 104 KiB decoder is overlaid on the synchronous A-Z sort workspace. */
#define COVER_SLOT_COUNT 24
#define COVER_LONG 64
#define COVER_SHORT 46
#define COVER_PIXELS (COVER_LONG * COVER_SHORT)
typedef struct {
    uint8_t bytes[104 * 1024] __attribute__((aligned(32)));
} cover_scratch_t;

typedef struct {
    uint16_t pixels[COVER_PIXELS] __attribute__((aligned(32)));
    uint16_t width, height;
    bool used;
} cover_tile_t;

typedef enum {
    COVER_OK, COVER_MISSING, COVER_RAM, COVER_READ, COVER_CODE, COVER_FORMAT
} cover_result_t;

typedef struct {
    cover_scratch_t *scratch;  /* NULL for full resolution */
    bool allow_png;            /* SD decodes still need their own headroom */
    cover_result_t result;
} cover_request_t;

static inline cover_tile_t *cover_acquire(cover_tile_t *pool) {
    for (int i = 0; i < COVER_SLOT_COUNT; ++i) {
        if (!pool[i].used) {
            pool[i].used = true;
            return &pool[i];
        }
    }
    return NULL;
}

static inline void cover_release(cover_tile_t *tile) {
    if (tile) tile->used = false;
}

/* Same size source as libdragon's asset_load(). No SEEK_END or stdio
   read-ahead before the asset API takes over the descriptor. */
static inline int cover_file_size(FILE *f) {
    struct stat st;
    return fstat(fileno(f), &st) == 0 && st.st_size > 0 && st.st_size <= 64 * 1024 * 1024
        ? (int)st.st_size : 0;
}

/* Average four RGBA5551 samples. Ignore transparent RGB at cutout edges. */
static inline uint16_t cover_filter(uint16_t a, uint16_t b, uint16_t c, uint16_t d) {
    unsigned n = (a & 1) + (b & 1) + (c & 1) + (d & 1);
    if (n < 2) return 0;
    if (n < 4) {
        if (!(a & 1)) a = 0;
        if (!(b & 1)) b = 0;
        if (!(c & 1)) c = 0;
        if (!(d & 1)) d = 0;
    }
    unsigned r = (a >> 11) + (b >> 11) + (c >> 11) + (d >> 11);
    unsigned g = ((a >> 6) & 31) + ((b >> 6) & 31) + ((c >> 6) & 31) + ((d >> 6) & 31);
    unsigned bl = ((a >> 1) & 31) + ((b >> 1) & 31) + ((c >> 1) & 31) + ((d >> 1) & 31);
    return (uint16_t)((((r + n/2) / n) << 11) | (((g + n/2) / n) << 6) |
                      (((bl + n/2) / n) << 1) | 1);
}

/* No output alias to the decoder. Precompute x samples to avoid integer
   divisions for image coordinates in the inner loop on the R4300. */
static inline bool cover_resize(cover_tile_t *dst, const uint16_t *src,
                                unsigned w, unsigned h, unsigned stride) {
    if (!dst || !src || !w || !h || w > 4096 || h > 4096 || stride < w) return false;
    unsigned dw = w >= h ? COVER_LONG : COVER_SHORT;
    unsigned dh = w >= h ? COVER_SHORT : COVER_LONG;
    if (w <= dw && h <= dh) { dw = w; dh = h; }
    else if (w * dh > h * dw) dh = (h * dw + w / 2) / w;
    else dw = (w * dh + h / 2) / h;
    if (!dw) dw = 1;
    if (!dh) dh = 1;
    if (dw * dh > COVER_PIXELS) return false;
    dst->width = (uint16_t)dw;
    dst->height = (uint16_t)dh;
    uint16_t x0[COVER_LONG], x1[COVER_LONG];
    for (unsigned x = 0; x < dw; ++x) {
        x0[x] = ((4*x + 1) * w) / (4*dw);
        x1[x] = ((4*x + 3) * w) / (4*dw);
    }
    for (unsigned y = 0; y < dh; ++y) {
        const uint16_t *top = src + (((4*y + 1) * h) / (4*dh)) * stride;
        const uint16_t *bot = src + (((4*y + 3) * h) / (4*dh)) * stride;
        for (unsigned x = 0; x < dw; ++x) {
            dst->pixels[y*dw + x] = cover_filter(top[x0[x]], top[x1[x]], bot[x0[x]], bot[x1[x]]);
        }
    }
    return true;
}
#endif
