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

/* One uninterrupted interval for either neutral input or an exclusive L+R
   hold. Sample the CPU counter locally so a discontinuity in a shared wall
   clock cannot instantly expire either timer. A normal counter wrap is safe
   because samples are subtracted in uint32_t before adding to uint64_t. */
typedef struct {
    uint32_t previous;
    uint64_t elapsed;
    int port;               /* -1 for idle, otherwise the L+R controller */
    bool tracking;
} ss_timer_t;

static inline void ss_timer_reset(ss_timer_t *timer) {
    *timer = (ss_timer_t){ .port = -1 };
}

static inline bool ss_timer_step(ss_timer_t *timer, const ss_input_t *input,
                                 bool eligible, uint32_t now,
                                 uint32_t ticks_per_ms, uint32_t timeout_ms) {
    int port = ss_exact_chord(input);
    if (!eligible || (input->any && port < 0)) {
        ss_timer_reset(timer);
        return false;
    }

    uint32_t delta = now - timer->previous;
    timer->previous = now;
    /* Start at the first neutral sample after release. A gap over one
       second is unsampled time, not evidence that the pad stayed idle. */
    if (!timer->tracking || timer->port != port || delta > 1000u * ticks_per_ms) {
        timer->tracking = true;
        timer->port = port;
        timer->elapsed = 0;
        return false;
    }
    timer->elapsed += delta;
    uint32_t target_ms = port < 0 ? timeout_ms : SS_LR_MS;
    if (timer->elapsed < (uint64_t)target_ms * ticks_per_ms) return false;
    ss_timer_reset(timer);  /* back off even if entering fails */
    return true;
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
