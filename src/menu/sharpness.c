/* Image options for a checked subset of retail game revisions. The menu
 * never scans or patches ROMs on disk. Only the normal Datel path is used. */
#include "sharpness.h"
#include <stdio.h>
#include <string.h>

typedef struct { char id[4]; uint32_t first,second,rev_base; } vi_profile_t;
static const vi_profile_t catalog[]={
#include "sharp_profiles.inc"
};
#define PROFILES (sizeof(catalog)/sizeof(*catalog))
int sharp_profile(const char id[4],uint8_t rev,uint64_t crc) {
    if(!id || !crc) return SHARP_MISSING;
    for(unsigned i=0;i<PROFILES;i++) {
        const vi_profile_t *p=&catalog[i];
        if(p->first==(uint32_t)(crc>>32) && p->second==(uint32_t)crc &&
           rev==p->rev_base>>24 && !memcmp(id,p->id,4)) return (int)i;
    }
    return SHARP_MISSING;
}
bool sharp_key(int profile,char key[SHARP_KEY_SIZE]) {
    if(!key || (unsigned)profile>=PROFILES) return false;
    const vi_profile_t *p=&catalog[profile];
    /* The gameconfigs directory is keyed by basename, which can collide. */
    int n=snprintf(key,SHARP_KEY_SIZE,"vi_%.4s_%02x_%08x%08x",p->id,
                   (unsigned)(p->rev_base>>24),(unsigned)p->first,(unsigned)p->second);
    return n>0 && n<SHARP_KEY_SIZE;
}
size_t sharp_build(uint32_t *out,size_t cap,int profile,int local,int global,bool expanded,bool manual) {
    if(!out || !expanded || manual || (unsigned)profile>=PROFILES) return 0;
    int mode=local==SHARP_INHERIT ? sharp_global(global):sharp_global(local);
    if(!mode || cap<(size_t)(mode==SHARP_MAXIMUM?18:10)) return 0;
    unsigned n=0;
    /* The two VI descriptors are 0x30 bytes apart. Gate each byte write
     * on AA mode 0 (0x30). Preserve gamma, pixel depth, interlace, etc.
     * For Maximum, remove the dither filter before changing the AA byte.
     * D0 guards the next 80 write only. Never touch the live VI directly. */
    for(unsigned i=0;i<2;i++) {
        uint32_t base=(catalog[profile].rev_base&0xffffff)+i*0x30;
        if(mode==SHARP_MAXIMUM) {
            out[n++]=0xd0000000U|(base+2); out[n++]=0x30;
            out[n++]=0x80000000U|(base+1); out[n++]=0;
        }
        out[n++]=0xd0000000U|(base+2); out[n++]=0x30;
        out[n++]=0x80000000U|(base+2); out[n++]=0x32;
    }
    out[n++]=0; out[n++]=0;
    return n;
}
