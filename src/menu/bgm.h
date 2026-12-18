#ifndef LNR_BGM_H
#define LNR_BGM_H

#include <stdbool.h>
#include "settings.h"

#define BGM_FOLDER "/menu/n64ever/music"
#define BGM_LEGACY_FOLDER "/menu/n64ever/bgm"
typedef enum { MUSIC_OK, MUSIC_FILE, MUSIC_MEMORY } music_status_t;

void bgm_suspend(void);
void bgm_resume(const char *prefix, const settings_t *cfg);
void bgm_apply(const char *prefix, const settings_t *cfg);
void bgm_tick(const char *prefix, const settings_t *cfg, bool idle);
void bgm_set_level(const settings_t *cfg);
bool bgm_choose_track(const char *prefix, settings_t *cfg, int direction);
void bgm_cycle(const char *prefix, settings_t *cfg, int direction);
const char *bgm_playing(void);
music_status_t bgm_status(void);
unsigned bgm_heap_bytes(void);

#endif
