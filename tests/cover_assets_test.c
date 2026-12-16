/* Build against the pinned PC implementation in the same way as assetcomp.
   asset_read_header computes the actual *N64* in-place requirement including
   alignment and Shrinkler margin. Host decoding alone would underestimate it. */
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include "cover_cache.h"
#include "../libdragon/src/asset.c"
#include "../libdragon/src/utils.c"
#include "../libdragon/src/compress/aplib_dec.c"
#include "../libdragon/src/compress/shrinkler_dec.c"
#include "../libdragon/src/compress/lz4_dec.c"
#include "../libdragon/src/compress/ringbuf.c"

static cover_scratch_t scratch;
static cover_tile_t tile;
static uint16_t pixels[sizeof(scratch)/2];

int main(int argc, char **argv) {
    asset_init_compression(3);
    int peak = 0, visible = 0, fronts = 0;
    for (int i=1; i<argc; ++i) {
        FILE *f = fopen(argv[i], "rb");
        assert(f);
        setbuf(f, NULL);
        int sz = cover_file_size(f);
        assert(sz > 0);
        asset_parsed_header_t header;
        int need = asset_read_header(fileno(f), &header, &sz);
        if (need > peak) peak = need;
        if (need <= 0 || need > (int)sizeof(scratch)) {
            fprintf(stderr, "Oversized %s: %d bytes\n", argv[i], need);
            return 1;
        }
        fclose(f);
        f = fopen(argv[i], "rb");
        assert(f);
        setbuf(f, NULL);
        int capacity = sizeof(scratch);
        sz = cover_file_size(f);
        assert(asset_loadf_into(f, &sz, scratch.bytes, &capacity));
        fclose(f);
        uint8_t *p = scratch.bytes;
        assert(sz >= 8 && (p[5] & 31) == 2 && !(p[5] & 0x40));
        unsigned w = (p[0] << 8) | p[1], h = (p[2] << 8) | p[3];
        assert(w > 0 && h > 0 && (size_t)w*h*2+8 <= (size_t)sz);
        for (unsigned k=0; k<w*h; ++k)
            pixels[k] = (uint16_t)((p[8+2*k] << 8) | p[9+2*k]);
        assert(cover_resize(&tile, pixels, w, h, w));
        bool nonempty = false;
        for (int j=0; j<tile.width*tile.height; ++j) nonempty |= (tile.pixels[j] & 1);
        if (nonempty) ++visible;
        if (strstr(argv[i], "/front.sprite")) {
            assert(nonempty);
            ++fronts;
        }
    }
    printf("Decoded and resized %d sprites, %d visible, %d fronts, maximum N64 scratch %d/%zu bytes\n",
           argc-1, visible, fronts, peak, sizeof(scratch));
    assert(argc-1 == 3160 && fronts > 0);
}
