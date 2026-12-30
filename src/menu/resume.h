#ifndef LNR_RESUME_H
#define LNR_RESUME_H
#include <stdint.h>
#include <stdbool.h>
#include "../boot/hook/slot_request.h"
#include "../boot/hook/thumb.h"
/* Native N64 word order. Never cast untrusted image offsets to pointers. */
enum { RESUME_BYTES=0x806000, RESUME_HEADER=4096, RESUME_PREVIEW=80*60*2, RESUME_LIMIT=256 };
typedef struct {
    uint32_t hi,lo,day,time,sum,len;
    uint16_t slot;  /* one based, zero = ordinary launch */
    uint16_t expand_from; /* optional one-launch request, never read from a state */
} resume_request_t;

/* The first sector has to be the exact empty marker written by the
 * loader. A short read, an unrelated file or an invalid ST64 is not free. */
static inline bool resume_empty(const uint32_t *head,uint32_t a,uint32_t b,uint32_t n) {
    if(head[0]!=0x53544652u || head[1]!=a || head[2]!=b || head[3]!=n) return false;
    for(unsigned i=4;i<128;i++) if(head[i]) return false;
    return true;
}

/* The scanner stores real files, ordered by slot, including reserved ones.
 * Missing numbers or a partial directory scan must never imply free space. */
static inline unsigned resume_rows(const resume_request_t *r,unsigned total,bool complete) {
    return complete && total && r[total-1].slot==total ? slot_rows(total) : total;
}

static inline bool resume_shape(const uint32_t *h, unsigned slot, uint32_t hi, uint32_t lo) {
    return slot && slot<=RESUME_LIMIT && h[0]==0x53543634u && h[1]>=2 && (h[2]&1) &&
           (h[3]==0x7c0000 || h[3]==0x800000) && h[4]==0x80000000u &&
           h[5]==hi && h[6]==lo && (hi||lo) && h[24]==RESUME_HEADER && h[25]==0x4000 &&
           (!(h[2]&2) || (h[26]==RESUME_HEADER && (h[27]==RESUME_PREVIEW || thumb_index(h[27])))) && (!h[31]||h[31]==slot);
}
static inline uint32_t resume_sum(const uint32_t *h) {
    uint32_t s=0x53543634u;
    for(int i=0;i<RESUME_HEADER/4;i++) s=((s<<1)|(s>>31))^(i==28?0:h[i]);
    return s?s:1;
}
static inline bool resume_header(const uint32_t *h, unsigned slot, uint64_t id) {
    return resume_shape(h,slot,id>>32,(uint32_t)id) && (!h[28]||resume_sum(h)==h[28]);
}
/* The loader already has the first sector. Match it with the selection made
   immediately before the hand-off. A different slot can never be substituted. */
static inline bool resume_match(const resume_request_t *r,unsigned slot,const uint32_t *h) {
    return r->slot==slot && resume_shape(h,slot,r->hi,r->lo) && h[3]==r->len &&
           h[7]==r->day && h[17]==r->time && h[28]==r->sum;
}
#endif
