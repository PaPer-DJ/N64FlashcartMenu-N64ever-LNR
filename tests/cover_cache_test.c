#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cover_cache.h"

static cover_work_t work;

static void check_fit(int sw, int sh, int w, int h) {
    /* Independent reference: the grid's 8 MiB renderer before r5. */
    float sx = (float)w / sw;
    float sy = (float)h / sh;
    float scale = sx < sy ? sx : sy;
    cover_fit_t fit = cover_fit(sw, sh, w, h);
    cover_rect_t rect = cover_rect(sw, sh, w, h);
    assert(rect.w > 0 && rect.w <= w && rect.h > 0 && rect.h <= h);
    assert((w - rect.w) % 2 == 0 && (h - rect.h) % 2 == 0);
    assert((w - rect.w)/2 <= fit.x && (h - rect.h)/2 <= fit.y);
    assert(cover_bytes(rect.w,rect.h) <= cover_bytes(w,h));
    assert(fit.scale == scale);
    assert(fit.x == (w - (int)(sw * scale)) / 2);
    assert(fit.y == (h - (int)(sh * scale)) / 2);
}

int main(void) {
    assert(sizeof(work) <= 104 * 1024);
    assert(((uintptr_t)work.next.bytes & 63) == 0);
    assert(((uintptr_t)work.focus.bytes & 63) == 0);
    memset(&work.focus, 0x5a, sizeof(work.focus));
    for (int i=0; i<2048; ++i) memset(&work.next, i, sizeof(work.next));
    for (unsigned i=0; i<sizeof(work.focus.bytes); ++i) assert(work.focus.bytes[i] == 0x5a);

    const int cells[][2] = {{104,74}, {80,112}, {104,104}, {135,96},
                            {104,145}, {135,135}, {120,160}, {148,156}};
    for (unsigned i=0; i<sizeof(cells)/sizeof(*cells); ++i) {
        int w=cells[i][0], h=cells[i][1];
        assert(cover_stride(w) >= (unsigned)w*2 && !(cover_stride(w) & 7));
        assert(cover_bytes(w,h) >= cover_stride(w)*h && !(cover_bytes(w,h) & 63));
        assert(cover_can_copy(w,h,w,h,false));
        assert(!cover_can_copy(w,h,w,h,true));
        assert(!cover_can_copy(w,h,w+1,h,false));
        assert(!cover_can_copy(w,h,w,h+1,false));
        assert(!cover_can_copy(64,46,w,h,false));
        for (int extra=0; extra<=80; ++extra) {
            check_fit(158,112,w+extra,h+extra);
            check_fit(158,130,w+extra,h+extra);
            check_fit(82,158,w+extra,h+extra);
            check_fit(112,158,w+extra,h+extra);
            check_fit(158,158,w+extra,h+extra);
            check_fit(175,63,w+extra,h+extra);
            assert(!cover_can_copy(w,h,w+extra,h+extra,true));
        }
    }
    printf("Native cover geometry OK: 8 layouts, 81 hover sizes, 2048 independent lane reuses\n");
    cover_rect_t square = cover_rect(158,112,104,104);
    printf("20 landscape display copies: %u bytes, 15 square with landscape art: %u bytes\n",
           20*cover_bytes(104,74),15*cover_bytes(square.w,square.h));
}
