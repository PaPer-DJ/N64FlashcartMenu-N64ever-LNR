#include <libdragon.h>
#include "rumble.h"

/* Joybus motor writes are asynchronous. A blanking callback enforces real
   time limits during SD reads and long game loads, independently of frames
   drawn. Compare CP0 tick differences only over these short intervals. */
typedef struct {
    uint32_t start;
    joypad_port_t port;
    uint32_t duration_ticks;
    uint8_t pulses, priority;
    bool on;
} pulse_t;
static volatile pulse_t motor;
static volatile uint32_t last_move;
static volatile bool cooling;
static int source = -1;
static rumble_mode_t mode;
static bool installed;

enum { MOVE = 1, ACTION, FAVORITE, LAUNCH, ERROR_CUE };

static bool supported(joypad_port_t port) {
    return joypad_is_connected(port) && joypad_get_rumble_supported(port);
}

/* Caller holds the interrupt lock. Do not send commands to a replacement Pak. */
static void silence(void) {
    if (motor.on && supported(motor.port)) joypad_set_rumble_active(motor.port, false);
    motor.on = false;
    motor.pulses = 0;
}

static void rumble_vblank(void *arg) {
    (void)arg;
    if (!motor.pulses && !cooling) return;
    uint32_t now = TICKS_READ();
    if (cooling && now - last_move >= (uint32_t)TICKS_FROM_MS(150)) cooling = false;
    if (!motor.pulses) return;
    if (!supported(motor.port) || exception_reset_time() > 0) {
        motor.pulses = 0;
        motor.on = false;
        return;
    }
    uint32_t interval = motor.on ? motor.duration_ticks : (uint32_t)TICKS_FROM_MS(60);
    if (now - motor.start < interval) return;
    if (motor.on) --motor.pulses;
    motor.start = now;
    motor.on = !motor.on;
    joypad_set_rumble_active(motor.port, motor.on);
}

void rumble_init(void) {
    if (installed) return;
    source = -1;
    mode = RUMBLE_OFF;
    cooling = false;
    vi_install_vblank_handler(rumble_vblank, NULL);
    installed = true;
}

void rumble_shutdown(void) {
    if (!installed) return;
    vi_uninstall_vblank_handler(rumble_vblank, NULL);
    installed = false;
    joypad_port_t last_port = motor.port;
    silence();
    /* Drain pending asynchronous N64 writes before joypad_close/reboot.
       A GC-compatible receiver picks up its stop in the next pad read. */
    if (motor.priority && supported(last_port) && exception_reset_time() == 0) {
        if (joypad_get_style(last_port) == JOYPAD_STYLE_GCN) vi_wait_vblank();
        joybus_detect_now();
    }
    motor.priority = 0;
    source = -1;
}

void rumble_set_mode(rumble_mode_t value) {
    value = rumble_checked(value);
    if (mode == value) return;
    disable_interrupts();
    silence();
    cooling = false;
    mode = value;
    enable_interrupts();
}

void rumble_input(int port) {
    if ((unsigned)port < JOYPAD_PORT_COUNT) source = port;
}

static void pulse(int priority, int duration, int count) {
    if (!installed || source < 0 || !mode || exception_reset_time() > 0) return;
    if (mode == RUMBLE_SUBTLE && priority < FAVORITE) return;
    if (priority == MOVE && mode != RUMBLE_FULL) return;
    joypad_port_t port = (joypad_port_t)source;
    /* Extend only the on-time by one video field. Sub-field increments can
       disappear completely when the motor is sampled at VBlank. Read the
       live video mode (including PAL60) outside the interrupt handler. */
    float hz = vi_get_refresh_rate();
    if (!(hz >= 45.0f && hz <= 65.0f)) hz = 60.0f;
    uint32_t extra = (uint32_t)(TICKS_PER_SECOND / hz + 0.5f);
    disable_interrupts();
    /* A generic Enter cue can follow a more specific action in the same
       poll. Never let it mask a favorite, launch or error. */
    if (!supported(port) || (priority == MOVE && cooling) ||
        (motor.pulses && priority <= motor.priority && motor.port == port)) {
        enable_interrupts();
        return;
    }
    if (motor.port != port) silence();
    motor.port = port;
    motor.start = TICKS_READ();
    motor.duration_ticks = (uint32_t)TICKS_FROM_MS(duration) + extra;
    motor.priority = priority;
    motor.pulses = count;
    if (priority == MOVE) {
        last_move = motor.start;
        cooling = true;
    }
    if (!motor.on) {
        motor.on = true;
        joypad_set_rumble_active(port, true);
    }
    enable_interrupts();
}

void rumble_favorite(void) { pulse(FAVORITE, 55, 2); }
void rumble_launch(void)   { pulse(LAUNCH, 200, 1); }

void rumble_cue(sound_effect_t effect) {
    switch (effect) {
        case SFX_CURSOR: case SFX_GRID_MOVE: pulse(MOVE, 25, 1); break;
        case SFX_GRID_ENTER: pulse(ACTION, 80, 1); break;
        case SFX_ENTER: pulse(ACTION, 60, 1); break;
        case SFX_SETTING: pulse(ACTION, 50, 1); break;
        case SFX_EXIT: case SFX_GRID_BACK: pulse(ACTION, 40, 1); break;
        case SFX_ERROR: pulse(ERROR_CUE, 55, 3); break;
        case SFX_LAUNCH: break; /* Actual loaders share rumble_launch(). */
    }
}
