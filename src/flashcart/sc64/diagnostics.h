#ifndef LNR_DIAGNOSTICS_H
#define LNR_DIAGNOSTICS_H
#include "sc64.h"
/* Command % / 0 is not a voltage reading on earlier firmware. In
 * particular 2.18.0 is NOT sufficient. Only issue on a real SC64. */
static inline bool sc64_sensors_supported(flashcart_firmware_version_t v) {
    return v.major==2 && (v.minor>18 || (v.minor==18 && v.revision>=1));
}
bool sc64_sensors(flashcart_firmware_version_t v, uint16_t *mv, int16_t *tc);
int sc64_button_state(void);
static inline bool sc64_low_supply(flashcart_firmware_version_t v) {
    uint16_t mv;
    int16_t tc;
    return sc64_sensors(v,&mv,&tc) && mv<3000 &&
           sc64_sensors(v,&mv,&tc) && mv<3000;
}
#endif
