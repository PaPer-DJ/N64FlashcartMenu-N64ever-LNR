#include <assert.h>
#include <stdio.h>
#include "screensaver_controls.h"

enum { L = 1, R = 2, A = 4, B = 8, LR = L | R };

static ss_input_t sample(uint32_t held, uint32_t pressed, bool direction) {
    ss_input_t in = ss_input_empty();
    ss_input_add(&in, 0, held, pressed, direction, LR);
    return in;
}

int main(void) {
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
    ss_chord_t chord = { .port = -1 };
    assert(!ss_chord_step(&chord, 0, 0));
    assert(!ss_chord_step(&chord, 0, 1499));
    assert(ss_chord_step(&chord, 0, 1500));

    in = sample(LR | A, 0, false);
    assert(ss_exact_chord(&in) == -1);
    assert(!ss_chord_step(&chord, ss_exact_chord(&in), 1501));
    in = sample(LR, B, false);
    assert(ss_exact_chord(&in) == -1);
    in = sample(LR, 0, true);
    assert(ss_exact_chord(&in) == -1);
    in = sample(LR, 0, false);
    ss_input_add(&in, 1, L, 0, false, LR);
    assert(ss_exact_chord(&in) == -1);
    assert(!ss_chord_step(&chord, 0, 2000));
    assert(!ss_chord_step(&chord, 1, 3499));
    assert(!ss_chord_step(&chord, 1, 4998));
    assert(ss_chord_step(&chord, 1, 4999));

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
