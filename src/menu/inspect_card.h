#ifndef LNR_INSPECT_CARD_H
#define LNR_INSPECT_CARD_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ui_language.h"
#include "game_metadata.h"

/* Identifies the selected slot, never retains a pointer into the cover cache. */
typedef struct {
    uint32_t first_tick;
    int16_t slot;
    bool started;
} inspect_intro_t;

static inline void inspect_begin(inspect_intro_t *t, int slot) {
    *t = (inspect_intro_t){.slot=slot};
}
static inline void inspect_cancel(inspect_intro_t *t) {
    t->slot = -1;
}

/* Return true for the gallery cover. Arm on the first frame showing that cover.
   Keep the source while an optional PNG finishes. Unsigned subtraction tolerates
   CPU count rollover. Expiration is sticky, even after another full rollover. */
static inline bool inspect_use_grid(inspect_intro_t *t, int slot, bool grid_ready,
                                    bool detail_ready, uint32_t now, uint32_t half_second) {
    if (t->slot!=slot || !grid_ready) inspect_cancel(t);
    if (t->slot>=0) {
        if (!t->started) {
            t->first_tick = now;
            t->started = true;
        }
        if ((uint32_t)(now - t->first_tick) >= half_second) inspect_cancel(t);
    }
    return grid_ready && (t->slot>=0 || !detail_ready);
}

/* Read the header market, never the region the user chose just for artwork. */
typedef struct {
    const char *market, *video, *date;
} inspect_region_t;

static inline inspect_region_t inspect_region(char c, const game_meta_t *m) {
    const char *jp=m->release_jp, *us=m->release_us, *eu=m->release_eu;
    switch(c) {
        case 'J': return (inspect_region_t){UI("Japan","Japón"),"NTSC-J",jp};
        case 'E': return (inspect_region_t){UI("North America","Norteamérica"),"NTSC",us};
        case 'N': return (inspect_region_t){UI("Canada","Canadá"),"NTSC",us};
        case 'P': case 'Y': return (inspect_region_t){UI("Europe","Europa"),"PAL",eu};
        case 'D': return (inspect_region_t){UI("Germany","Alemania"),"PAL",eu};
        case 'F': return (inspect_region_t){UI("France","Francia"),"PAL",eu};
        case 'I': return (inspect_region_t){UI("Italy","Italia"),"PAL",eu};
        case 'H': return (inspect_region_t){UI("Netherlands","Países Bajos"),"PAL",eu};
        case 'S': return (inspect_region_t){UI("Spain","España"),"PAL",eu};
        case 'W': return (inspect_region_t){UI("Scandinavia","Escandinavia"),"PAL",eu};
        case 'U': return (inspect_region_t){"Australia","PAL",NULL};
        case 'B': return (inspect_region_t){UI("Brazil","Brasil"),"PAL-M",NULL};
        case 'C': return (inspect_region_t){"China",NULL,NULL};
        case 'K': return (inspect_region_t){UI("Korea","Corea"),"NTSC",NULL};
        case 'G': return (inspect_region_t){"Gateway 64","NTSC",NULL};
        case 'L': return (inspect_region_t){"Gateway 64","PAL",NULL};
        case 'A': return (inspect_region_t){UI("Multi-region","Multirregión"),"NTSC",NULL};
        case 'X': return (inspect_region_t){NULL,"PAL",NULL};
        default:  return (inspect_region_t){0};
    }
}

/* Preserve partial dates, years and user text verbatim. */
static inline const char *inspect_date(const char *raw, char buf[11]) {
    if (!raw || !ui_spanish || strlen(raw)!=10 || raw[4]!='-' || raw[7]!='-') return raw;
    for (int i=0;i<10;i++)
        if (i!=4 && i!=7 && (raw[i]<'0' || raw[i]>'9')) return raw;
    memcpy(buf,raw+8,2); buf[2]='/';
    memcpy(buf+3,raw+5,2); buf[5]='/';
    memcpy(buf+6,raw,4); buf[10]=0;
    return buf;
}

static inline void inspect_size(unsigned size, char buf[24]) {
    if (!size) buf[0]=0;
    else if (size%1048576u==0) snprintf(buf,24,"%u MiB",size>>20);
    else if (size%1024u==0) snprintf(buf,24,"%u KiB",size>>10);
    else snprintf(buf,24,"%u B",size);
}
#endif
