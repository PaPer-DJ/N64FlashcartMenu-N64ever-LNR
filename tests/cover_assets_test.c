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

/* libdragon's 176-byte LZ4 streaming state is sized for a 32-bit pointer.
   On 64-bit hosts the ring starts after sizeof(lz4dec_state_t). Only the
   host stream decoder uses this allocation. N64 uses in-place decoding. */
static void init_host_assets(void) {
    asset_init_compression(3);
    algos_stream[0].state_size=sizeof(lz4dec_state_t);
}

static cover_scratch_t scratch;
static cover_scratch_t focus;

int main(int argc, char **argv) {
    init_host_assets();
    /* The A-Z workspace is available before the display is attached. */
    static uint8_t cart[104*1024] __attribute__((aligned(64)));
    const char *cart_file = "filesystem/placeholder-cart.sprite";
    FILE *ph = fopen(cart_file,"rb");
    assert(ph);
    setbuf(ph,NULL);
    int size = cover_file_size(ph), full_size = 0;
    asset_parsed_header_t cart_header;
    int need_cart = asset_read_header(fileno(ph), &cart_header, &size);
    assert(need_cart > 0 && need_cart <= (int)sizeof(cart));
    fclose(ph);
    ph = fopen(cart_file,"rb");
    assert(ph);
    setbuf(ph,NULL);
    int avail = sizeof(cart);
    size = cover_file_size(ph);
    assert(asset_loadf_into(ph, &size, cart, &avail));
    fclose(ph);
    void *ref = asset_load(cart_file, &full_size);
    assert(ref && size == full_size && !memcmp(ref, cart, size));
    free(ref);
    printf("Original cartridge photo verified. %ux%u, %d/%zu scratch bytes\n",
        (cart[0]<<8) | cart[1],(cart[2]<<8) | cart[3],need_cart,sizeof(cart));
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
        int ref_size = 0;
        void *original = asset_load(argv[i], &ref_size);
        assert(original && ref_size == sz && !memcmp(original, p, sz));
        free(original);
        f = fopen(argv[i], "rb");
        assert(f);
        setbuf(f, NULL);
        int focus_size = cover_file_size(f), focus_capacity = sizeof(focus);
        assert(asset_loadf_into(f, &focus_size, focus.bytes, &focus_capacity));
        fclose(f);
        assert(focus_size == sz && !memcmp(focus.bytes, p, sz));
        bool nonempty = false;
        for (unsigned k=0; k<w*h; ++k) nonempty |= (p[9 + 2*k] & 1);
        if (nonempty) ++visible;
        if (strstr(argv[i], "/front.sprite")) {
            assert(nonempty);
            ++fronts;
        }
    }
    printf("Verified identical native pixels for %d sprites in both lanes, %d visible, %d fronts, maximum N64 scratch %d/%zu bytes\n",
           argc-1, visible, fronts, peak, sizeof(scratch));
    assert(argc-1 == 2759 && visible == argc-1 && fronts == 765);
}
