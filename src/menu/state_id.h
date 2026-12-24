#ifndef LNR_STATE_ID_H
#define LNR_STATE_ID_H
static inline uint64_t state_content_id(path_t *path,uint8_t *buf) {
    FILE *f = fopen(path_get(path), "rb");
    if (f == NULL) {
        return 0;
    }
    setbuf(f, NULL);
    mz_ulong crc = mz_crc32(0, NULL, 0);
    size_t total = 0;
    if (fseek(f, 0x1000, SEEK_SET) == 0) {
        while (total < 0x10000) {
            size_t n = fread(buf, 1, 4096, f);
            if (n == 0) {
                break;
            }
            crc = mz_crc32(crc, buf, n);
            total += n;
        }
    }
    long size = (fseek(f, 0, SEEK_END) == 0) ? ftell(f) : 0;
    fclose(f);
    if (total == 0) {
        return 0;
    }
    return (((uint64_t) (uint32_t) (crc)) << 32) | ((uint64_t) (uint32_t) (size));
}

#endif
