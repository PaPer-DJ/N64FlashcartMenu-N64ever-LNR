#ifndef LNR_SLOT_REQUEST_H
#define LNR_SLOT_REQUEST_H
#include <stdint.h>
/* ST64 header word 2. Bits 0..2 keep their existing meanings. The
 * request is part of the header checksum and names the exact capacity
 * before expansion. It grants no permission to edit an existing save. */
static inline uint32_t slot_pair_record(unsigned n) {
    return 0x4C4E0008u | (n<<8);
}
static inline int slot_pair_matches(uint32_t flags,unsigned n) {
    return n>=2 && n<=254 && (flags&0xFFFFFFF8u)==slot_pair_record(n);
}
/* Only the next pair can unlock. Pad the very first page to six.
 * These rows have no backing file, sector map or position in the index. */
static inline unsigned slot_rows(unsigned n) {
    if(n<2 || n>254) return n;
    return n==2 ? 6 : n+2;
}
#endif
