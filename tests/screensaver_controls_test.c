#include <assert.h>
#include <stdio.h>
#include "screensaver_controls.h"

enum { L = 1, R = 2, A = 4, B = 8, LR = L | R };

static ss_input_t sample(uint32_t held, uint32_t pressed, bool direction) {
    ss_input_t in = ss_input_empty();
    ss_input_add(&in, 0, held, pressed, direction, LR);
    return in;
}

#define RATE 46875u
#define MINUTE 60000u

static bool step(ss_timer_t *timer, ss_input_t in, uint32_t ms) {
    return ss_timer_step(timer, &in, true, ms * RATE, RATE, MINUTE);
}

static void test_idle(void) {
    ss_timer_t timer = {0};
    ss_input_t idle = sample(0, 0, false);
    ss_input_t direction = sample(0, 0, true);
    for (uint32_t t = 0; t < MINUTE; t += 20) assert(!step(&timer, idle, t));
    assert(!step(&timer, idle, 59999));
    /* D-pad wins even on the deadline. Then hold for two minutes and
       navigate in short bursts for another two, across multiple wraps. */
    for (uint32_t t = MINUTE; t < 180000; t += 20) assert(!step(&timer, direction, t));
    for (uint32_t t = 180000; t < 300000; t += 20) {
        uint32_t dpad = (t % 500 == 0) ? (0x100u << ((t / 500) % 4)) : 0;
        assert(!step(&timer, sample(dpad, 0, false), t));
    }
    assert(!step(&timer, direction, 300000));
    for (uint32_t t = 300020; t < 360020; t += 20) assert(!step(&timer, idle, t));
    assert(!step(&timer, idle, 360019));
    assert(step(&timer, idle, 360020));

    /* Modals and interrupted polling invalidate almost-expired timers. */
    for (uint32_t t = 0; t < MINUTE; t += 500) assert(!step(&timer, idle, t));
    assert(!ss_timer_step(&timer, &idle, false, MINUTE * RATE, RATE, MINUTE));
    for (uint32_t t = 0; t < MINUTE; t += 500) assert(!step(&timer, idle, t));
    assert(!step(&timer, idle, 121000));
    assert(!step(&timer, idle, 120999));
    for (uint32_t i = 1; i < 60; ++i) assert(!step(&timer, idle, 120999 + i * 1000));
    assert(step(&timer, idle, 180999));

    /* Longest setting, 64-bit target and accumulated time. */
    for (uint32_t t = 0; t < 3600000; t += 1000)
        assert(!ss_timer_step(&timer, &idle, true, t * RATE, RATE, 3600000));
    assert(ss_timer_step(&timer, &idle, true, 3600000u * RATE, RATE, 3600000));
}

int main(void) {
    test_idle();
    ss_input_t in = sample(R, 0, false);
    assert(in.any && ss_exact_chord(&in) == -1);
    in = sample(0, 0, true);
    assert(in.any && ss_exact_chord(&in) == -1);
    in = sample(A, 0, false);
    assert(in.any && ss_exact_chord(&in) == -1);
    in = sample(0, A, false);
    assert(in.any);
    in = sample(LR, 0, false);
    assert(ss_exact_chord(&in) == 0);
    ss_timer_t timer = {0};
    assert(!step(&timer, in, 0));
    assert(!step(&timer, in, 750));
    assert(!step(&timer, in, 1499));
    assert(step(&timer, in, 1500));

    assert(!step(&timer, in, 1501));
    in = sample(LR | A, 0, false);
    assert(ss_exact_chord(&in) == -1);
    assert(!step(&timer, in, 2000));
    in = sample(LR, B, false);
    assert(ss_exact_chord(&in) == -1);
    in = sample(LR, 0, true);
    assert(ss_exact_chord(&in) == -1);
    in = sample(LR, 0, false);
    ss_input_add(&in, 1, L, 0, false, LR);
    assert(ss_exact_chord(&in) == -1);
    assert(!step(&timer, sample(LR, 0, false), 2000));
    assert(!step(&timer, sample(LR, 0, false), 3000));
    in = ss_input_empty();
    ss_input_add(&in, 1, LR, 0, false, LR);
    assert(!step(&timer, in, 3499));
    assert(!step(&timer, in, 4499));
    assert(!step(&timer, in, 4998));
    assert(step(&timer, in, 4999));

    int manual = 0;
    in = sample(LR, 0, false);
    assert(!ss_should_wake(&in, &manual) && manual == 0);
    in = sample(L, 0, false);
    assert(!ss_should_wake(&in, &manual) && manual == 0);
    in = sample(0, 0, false);
    assert(!ss_should_wake(&in, &manual) && manual == -1);
    in = sample(R, 0, false);
    assert(ss_should_wake(&in, &manual));
    manual = 0;
    in = sample(LR | B, 0, false);
    assert(ss_should_wake(&in, &manual) && manual == -1);
    manual = 0;
    in = sample(LR, 0, false);
    ss_input_add(&in, 2, R, 0, false, LR);
    assert(ss_should_wake(&in, &manual));
    manual = -1;
    in = sample(0, 0, true);
    assert(ss_should_wake(&in, &manual));
    puts("Screensaver control regression tests passed");
    return 0;
}
