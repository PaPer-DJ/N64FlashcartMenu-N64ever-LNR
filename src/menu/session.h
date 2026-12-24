#ifndef LNR_SESSION_H
#define LNR_SESSION_H
#include <stdint.h>
#include <stdbool.h>
/* Stored per game. Zero preserves the classic launch path. */
enum { SX_STATES=1, SX_PAK=14, SX_SHOT=16, SX_SLOW=32, SX_KEYS=64,
       SX_SPARE=384, SX_DIRECT=512, SX_MASK=1023 };
static inline int sx_port(unsigned a){return (a&SX_PAK)>>1;}
static inline unsigned sx_normalize(unsigned a){
    if((a&~SX_MASK)||sx_port(a)>4) return 0;
    return a;
}
static inline bool sx_active(unsigned a){return (a&(SX_STATES|SX_PAK|SX_SHOT))!=0;}
static inline int sx_spare(unsigned a){unsigned i=(a&SX_SPARE)>>7;return 2+2*i;}
static inline unsigned sx_cycle(unsigned a,int field){
    if(field==SX_PAK) return (a&~SX_PAK)|(((sx_port(a)+1)%5)<<1);
    if(field==SX_SPARE)return (a&~SX_SPARE)|((a+128)&SX_SPARE);
    return a^field;
}
#endif
