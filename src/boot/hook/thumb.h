#ifndef LNR_IGR_THUMB_H
#define LNR_IGR_THUMB_H
#include <stdint.h>
/* ST64 header word 27 disambiguates the formats. No palette in RAM or
 * on disk. Neither the payload offset nor the CPU and SP images move. */
#define THUMB_W 128u
#define THUMB_H 96u
#define THUMB_V15_BYTES (120u * 90u)
#define THUMB_BYTES (THUMB_W * THUMB_H)
#define THUMB_SECTOR_BYTES ((THUMB_BYTES + 511u) & ~511u)
#define THUMB_OLD_BYTES (80u * 60u * 2u)
#define SLX_RGB332 16u /* volatile SLX index only, never persisted in flags */
#define SLX_V15 32u  /* 120x90 RGB332 from beta.15/16 */
static inline unsigned thumb_index(unsigned bytes) {
    return bytes==THUMB_BYTES ? SLX_RGB332 : bytes==THUMB_V15_BYTES ? SLX_V15 : 0u;
}
static inline uint16_t thumb_5551(unsigned c) {
    unsigned r=c>>5,g=(c>>2)&7,b=c&3;
    r=(r<<2)|(r>>1);g=(g<<2)|(g>>1);b=(b<<3)|(b<<1)|(b>>1);
    return (uint16_t)((r<<11)|(g<<6)|(b<<1)|1u);
}
static inline uint8_t thumb_pack16(unsigned v) {
    return ((v>>8)&0xe0u)|((v>>6)&0x1cu)|((v>>4)&3u);
}
static inline uint8_t thumb_pack32(unsigned v) {
    return ((v>>24)&0xe0u)|((v>>19)&0x1cu)|((v>>14)&3u);
}
#endif
