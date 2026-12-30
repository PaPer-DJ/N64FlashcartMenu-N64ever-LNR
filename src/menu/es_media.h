#ifndef LNR_ES_MEDIA_H
#define LNR_ES_MEDIA_H
#include "cover_cache.h"
#include "menu_state.h"
#include "settings.h"
#include <surface.h>
enum { ES_ART_BYTES=200*184*2 };
typedef struct {
    surface_t art; /* Exactly one result for the selected mode. */
    const char *name,*description,*genre,*developer,*players,*date;
    bool busy;
    uint8_t kind; /* 2 = CI8, 1 = RGBA16 LNRA, 0 = decoded PNG/JPEG */
} es_view_t;
void es_begin(const char *directory,const char *rom,int mode,bool card,cover_work_t *work);
/* Only while Files owns both idle gallery lanes. Never used by a launch card. */
void es_preview_begin(const char *directory,const char *rom,int mode,cover_work_t *work,int lane);
/* An explicit image selection owns the idle scratch area. It never follows
 * sibling images or XML and cannot enter the PNG splash writer. */
void es_native_begin(const char *directory,const char *name,cover_work_t *work);
const es_view_t *es_step(void);
void es_cancel(void);
void es_set_stream(uint8_t *destination,bool speculative);
surface_t es_reuse_ci8(const char *rom,surface_t image,cover_work_t *work);
void es_catalog_bind(entry_t *list,int entries);
void es_catalog_pause(void);
void es_catalog_clear(void);
bool es_catalog_idle(const char *dir);
unsigned es_sibling(const char *name);
void es_reset_sources(int flags);
void es_discover(const char *dir);
/* Both emulation surfaces and the file browser's RGBA16 preview. */
void es_art_draw(const surface_t *src,int x,int y,int w,int h);
#endif
