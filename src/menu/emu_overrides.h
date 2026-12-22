#ifndef LNR_EMU_OVERRIDES_H
#define LNR_EMU_OVERRIDES_H
#include "ini_parser.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Optional settings are consumed only on launch. Reject bad numbers rather
 * than interpreting a typo as save_type=0 or overwriting the emulator IPL3. */
static inline bool emu_number(const char *s,uint32_t *dst,uint32_t max) {
    if(!s) return true;
    unsigned base=10,n=0;
    if(s[0]=='0' && (s[1]=='x'||s[1]=='X')) { s+=2; base=16; }
    if(!*s) return false;
    for(;*s;s++) {
        unsigned d=*s>='0'&&*s<='9'?*s-'0':*s>='a'&&*s<='f'?*s-'a'+10:
            *s>='A'&&*s<='F'?*s-'A'+10:99;
        if(d>=base || d>max || n>(max-d)/base) return false;
        n=n*base+d;
    }
    *dst=n;
    return true;
}
static inline bool emu_override(ini_t *cfg,const char *system,const char **name,
                                uint32_t *save,uint32_t *offset,unsigned count) {
    const char *rom=ini_get_string(cfg,system,"rom",*name);
    if(!rom || !*rom || strlen(rom)>160 || !strcmp(rom,".") || !strcmp(rom,"..")
        || strpbrk(rom,"/\\:*?\"<>|") || !count) return false;
    if(!emu_number(ini_get_string(cfg,system,"save_type",NULL),save,count-1)
       || !emu_number(ini_get_string(cfg,system,"rom_offset",NULL),offset,0x3ffffff)
       || *offset<0x1000 || (*offset&1)) return false;
    *name=rom;
    return true;
}
#endif
