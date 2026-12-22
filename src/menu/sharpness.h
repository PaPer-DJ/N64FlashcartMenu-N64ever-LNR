#ifndef LNR_SHARPNESS_H
#define LNR_SHARPNESS_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { SHARP_MANUAL=-4, SHARP_MISSING=-3, SHARP_4M=-2, SHARP_INHERIT=-1,
       SHARP_ORIGINAL=0, SHARP_ENHANCED=1, SHARP_MAXIMUM=2, SHARP_MODES=3 };
enum { SHARP_WORDS=18, SHARP_KEY_SIZE=40 };
int sharp_profile(const char id[4],uint8_t rev,uint64_t crc);
bool sharp_key(int profile,char key[SHARP_KEY_SIZE]);
size_t sharp_build(uint32_t *out,size_t cap,int profile,int local,int global,bool expanded,bool manual);

static inline int sharp_global(int value) {
    return (unsigned)value<SHARP_MODES ? value : SHARP_ORIGINAL;
}
static inline int sharp_local(int value) {
    return value>=SHARP_INHERIT && value<SHARP_MODES ? value : SHARP_ORIGINAL;
}
static inline int sharp_cycle(int value,int direction,bool local) {
    int count=SHARP_MODES+local;
    return (value+local+count+(direction<0?-1:1))%count-local;
}
#endif
