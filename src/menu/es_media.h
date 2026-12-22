#ifndef LNR_ES_MEDIA_H
#define LNR_ES_MEDIA_H
#include "cover_cache.h"
#include "settings.h"
#include <surface.h>
enum { ES_ART_BYTES=200*184*2 };
typedef struct {
    surface_t art; /* Exactly one result for the selected mode. */
    const char *name,*description,*genre,*developer,*players,*date;
    bool busy;
} es_view_t;
void es_begin(const char *directory,const char *rom,int mode,bool card,cover_work_t *work);
/* Only while Files owns both idle gallery lanes. Never used by a launch card. */
void es_preview_begin(const char *directory,const char *rom,int mode,cover_work_t *work,int lane);
const es_view_t *es_step(void);
void es_cancel(void);
#endif
