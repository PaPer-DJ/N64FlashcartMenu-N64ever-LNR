#ifndef LNR_SCREENSAVER_CONTROLS_H
#define LNR_SCREENSAVER_CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

#define SS_LR_MS 1500u

/* Independent of menu auto-repeat. The caller supplies the current and newly
   pressed buttons plus a deadzone-filtered directional state for each port. */
typedef struct {
    bool any;
    bool other;
    uint32_t active_ports;
    uint32_t lr_ports;
    int chord_port;
} ss_input_t;

static inline ss_input_t ss_input_empty(void) {
    return (ss_input_t){ .chord_port = -1 };
}

static inline void ss_input_add(ss_input_t *in, int port, uint32_t current,
                               uint32_t pressed, bool directional, uint32_t lr_mask) {
    uint32_t buttons = current | pressed;
    if (!buttons && !directional) return;
    uint32_t bit = 1u << port;
    in->any = true;
    in->active_ports |= bit;
    if (buttons & lr_mask) in->lr_ports |= bit;
    if ((buttons & ~lr_mask) || directional) in->other = true;
    if (current == lr_mask && !(pressed & ~lr_mask) && !directional)
        in->chord_port = port;
}

static inline int ss_exact_chord(const ss_input_t *in) {
    return in->chord_port >= 0 && !in->other &&
           in->active_ports == (1u << in->chord_port) ? in->chord_port : -1;
}

typedef struct {
    int port;
    uint64_t started_ms;
} ss_chord_t;

static inline void ss_chord_reset(ss_chord_t *chord) {
    chord->port = -1;
    chord->started_ms = 0;
}

static inline bool ss_chord_step(ss_chord_t *chord, int port, uint64_t now) {
    if (port < 0) { ss_chord_reset(chord); return false; }
    if (port != chord->port) {
        chord->port = port;
        chord->started_ms = now;
        return false;
    }
    return now - chord->started_ms >= SS_LR_MS;
}

/* On manual entry, ignore ONLY the triggering port's remaining L/R buttons
   until both are released. Other input always wakes immediately. */
static inline bool ss_should_wake(const ss_input_t *in, int *manual_port) {
    if (*manual_port < 0) return in->any;
    uint32_t bit = 1u << *manual_port;
    if (in->other || (in->active_ports & ~bit)) {
        *manual_port = -1;
        return true;
    }
    if (!(in->lr_ports & bit)) *manual_port = -1;
    return false;
}

#endif
