#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cover_cache.h"

static cover_tile_t pool[COVER_SLOT_COUNT];
static cover_scratch_t scratch;
static uint16_t src[180 * 180];

int main(void) {
    assert(((uintptr_t)scratch.bytes & 31) == 0);
    assert(sizeof(scratch) == 104 * 1024);
    assert(sizeof(pool) <= 140 * 1024);
    assert(cover_filter(0xffff, 0xffff, 0xffff, 0xffff) == 0xffff);
    assert(cover_filter(0x0000, 0x0000, 0x0000, 0xffff) == 0);
    assert(cover_filter(0xffff, 0xffff, 0x0000, 0x0000) == 0xffff);
    for (unsigned i = 0; i < COVER_SLOT_COUNT; ++i) {
        cover_tile_t *tile = cover_acquire(pool);
        assert(tile == &pool[i] && ((uintptr_t)tile->pixels & 31) == 0);
        unsigned w = i%2 ? 112 : 158, h = i%2 ? 158 : 112;
        uint16_t color = (uint16_t)(i*2+1);
        for (unsigned j = 0; j < w*h; ++j) src[j] = color;
        assert(cover_resize(tile, src, w, h, w));
        assert((tile->width > tile->height) == (w > h));
        assert(tile->width * tile->height <= COVER_PIXELS);
        assert(tile->pixels[tile->width * tile->height - 1] == color);
        memset(src, 0, sizeof(src));
    }
    assert(!cover_acquire(pool));
    /* Recycle page and marquee slots while keeping the selected cover alive. */
    for (int i = 0; i < 2048; ++i) {
        cover_tile_t *victim = &pool[1 + i % (COVER_SLOT_COUNT - 1)];
        cover_release(victim);
        assert(cover_acquire(pool) == victim);
        assert(cover_resize(victim, src, 180, 90, 180));
        assert(!cover_acquire(pool));
        assert(pool[0].pixels[0] == 1);
    }
    for (int i=0; i<COVER_SLOT_COUNT; ++i) cover_release(&pool[i]);
    assert(!cover_resize(&pool[0], src, 0, 4, 4));
    assert(!cover_resize(&pool[0], src, 51, 40, 50));
    for (unsigned w=1; w<=180; w+=7) {
        for (unsigned h=1; h<=180; h+=5) {
            assert(cover_resize(&pool[0], src, w, h, 180));
            assert(pool[0].width && pool[0].height);
            assert(pool[0].width * pool[0].height <= COVER_PIXELS);
        }
    }
    printf("Cover cache OK: %zu bytes, %d slots, 2048 reuses, portrait/landscape/cutouts\n",
           sizeof(pool), COVER_SLOT_COUNT);
}
