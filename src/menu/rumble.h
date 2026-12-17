#ifndef LNR_RUMBLE_H
#define LNR_RUMBLE_H

#include <stdbool.h>
#include "settings.h"
#include "sound.h"

/* UI feedback is routed to the last pad that actually drove the menu. */
void rumble_init(void);
void rumble_shutdown(void);
void rumble_set_mode(rumble_mode_t mode);
void rumble_input(int port);
void rumble_cue(sound_effect_t effect);
void rumble_favorite(void);
void rumble_launch(void);

#endif
