#ifndef LNR_ES_SOURCES_H
#define LNR_ES_SOURCES_H
#include <stdint.h>
/* Stable config-lnr.ini IDs. Direct images in media/ have their own
 * setting, so a loose file cannot mask a folder explicitly selected. */
enum { EMU_ART_OFF, EMU_ART_FRONT, EMU_ART_MIX, EMU_ART_WHEEL,
       EMU_ART_IMAGES, EMU_ART_MIX1, EMU_ART_3D, EMU_ART_SHOT,
       EMU_ART_MARQUEE, EMU_ART_DIRECT, EMU_ART_COUNT };
enum { ES_MEDIA=16, ES_ROMS=32 };
enum { ES_IMAGES=(1u<<EMU_ART_COUNT)-2, ES_VIDEO=1u<<14, ES_PENDING=1u<<15 };
extern uint16_t es_options;
/* Retain the saved preference on a different system. Only an explicit
 * change by the user should write a new preference. Off always wins. */
static inline unsigned es_choice(unsigned preferred) {
    if(preferred<EMU_ART_COUNT && (!preferred || (es_options & (1u<<preferred)))) return preferred;
    for(unsigned i=1;i<EMU_ART_COUNT;i++) if(es_options & (1u<<i)) return i;
    return EMU_ART_OFF;
}
#endif
