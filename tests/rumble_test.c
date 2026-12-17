/* Compile the same motor scheduler and sound event dispatch. Model the
   controller transport, the reset flag and the VI clock, never game code. */
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define JOYPAD_PORT_COUNT 4
#define JOYPAD_STYLE_GCN 2
typedef int joypad_port_t;
static unsigned time_tick, locks, writes, starts, drains, reset, audio;
static bool connected[4], capable[4], running[4];
static void (*callback)(void *);
#define TICKS_READ() time_tick
#define TICKS_PER_SECOND 46875000u
static float refresh=50.0f;
static float vi_get_refresh_rate(void) {return refresh;}
#define TICKS_FROM_MS(ms) ((ms)*46875u)
static void disable_interrupts(void){++locks;}
static void enable_interrupts(void){assert(locks);--locks;}
static int exception_reset_time(void){return reset;}
static bool joypad_is_connected(int port){return connected[port];}
static bool joypad_get_rumble_supported(int port){return capable[port];}
static int joypad_get_style(int port){(void)port;return 1;}
static void vi_wait_vblank(void){assert(0);}
static void joybus_detect_now(void){++drains;}
static void vi_install_vblank_handler(void (*fn)(void*),void *arg){
    assert(!callback && !arg);callback=fn;
}
static void vi_uninstall_vblank_handler(void (*fn)(void*),void *arg){
    assert(callback==fn && !arg);callback=NULL;
}
static void joypad_set_rumble_active(int port,bool on){
    assert(!reset && connected[port] && capable[port]);
    assert(running[port]!=on);running[port]=on;
    ++writes;if(on)++starts;
}
#include "rumble.c"
static bool sfx_enabled,sfx_grid_loaded,grid_sfx_active;
#define wav64_play(wav,ch) ((void)++audio)
#include "mixer.inc"
static void step(unsigned ms) {
    assert(!locks && callback);
    time_tick+=TICKS_FROM_MS(ms);
    callback(NULL);
}
static void pulse_for(sound_effect_t effect,unsigned duration){
    unsigned before=writes;
    sound_play_effect(effect);
    assert(running[2]);
    step(duration-1);assert(running[2]);
    step(1);assert(!running[2]);
    assert(writes==before+2);
}
int main(void){
    connected[0]=connected[2]=connected[3]=capable[2]=capable[3]=true;
    rumble_init();
    rumble_set_mode(RUMBLE_NORMAL);
    rumble_launch(); assert(!writes);
    rumble_input(0); rumble_launch(); assert(!writes);
    rumble_input(2);
    rumble_set_mode(RUMBLE_OFF);rumble_launch();rumble_favorite();
    sound_play_effect(SFX_ERROR);assert(!writes);
    rumble_set_mode(RUMBLE_SUBTLE);
    sound_play_effect(SFX_GRID_ENTER);sound_play_effect(SFX_CURSOR);assert(!writes);
    time_tick=UINT32_MAX-TICKS_FROM_MS(100);
    rumble_launch();step(219);assert(running[2]);step(1);assert(!running[2]);
    rumble_favorite();sound_play_effect(SFX_ENTER);step(75);assert(!running[2]);
    step(60);assert(running[2]);step(75);assert(!running[2] && starts==3);
    rumble_set_mode(RUMBLE_NORMAL);
    pulse_for(SFX_ENTER,80);pulse_for(SFX_GRID_ENTER,100);
    pulse_for(SFX_GRID_BACK,60);pulse_for(SFX_SETTING,70);
    sound_play_effect(SFX_GRID_MOVE);assert(!running[2] && !audio);
    unsigned n=starts;
    sound_play_effect(SFX_ERROR);sound_play_effect(SFX_ENTER);
    for(int i=0;i<30;i++)step(16);
    assert(starts==n+3 && !running[2]);
    /* Compare the exact switch-off field with the previous beta across
       different press phases. Pauses between motor pulses stay at 60 ms. */
    rumble_set_mode(RUMBLE_FULL);
    for(int rate=50;rate<=60;rate+=10) {
        refresh=(float)rate;
        const unsigned field=TICKS_PER_SECOND/rate;
        const int base_ms[]={25,40,50,55,60,80,200};
        for(int i=0;i<7;i++)for(unsigned phase=0;phase<field;phase+=field/8) {
            step(160);
            switch(i) {
            case 0: sound_play_effect(SFX_CURSOR);break;
            case 1: sound_play_effect(SFX_GRID_BACK);break;
            case 2: sound_play_effect(SFX_SETTING);break;
            case 3: rumble_favorite();break;
            case 4: sound_play_effect(SFX_ENTER);break;
            case 5: sound_play_effect(SFX_GRID_ENTER);break;
            default:rumble_launch();break;
            }
            assert(running[2]);
            unsigned elapsed=phase;
            time_tick+=phase;
            while (elapsed<TICKS_FROM_MS(base_ms[i])) {
                callback(NULL);assert(running[2]);
                time_tick+=field;elapsed+=field;
            }
            callback(NULL);assert(running[2]);
            time_tick+=field;callback(NULL);assert(!running[2]);
            if(i==3) {
                step(59);assert(!running[2]);step(1);assert(running[2]);
                step(76);assert(!running[2]);
            }
        }
    }
    puts("Seven rumble timings at 50/60 Hz: +1 field vs beta.2, 60 ms pauses unchanged.");
    sfx_enabled=true;
    rumble_set_mode(RUMBLE_FULL);
    for(int interval=16;interval<=20;interval+=4) {
        n=starts;
        for(int i=0;i<300;i++){
            sound_play_effect(SFX_CURSOR);
            step(interval);
        }
        step(160);
        assert(starts>n+20 && starts<=n+40 && !running[2]);
    }
    assert(audio==600);
    rumble_favorite();rumble_input(3);rumble_launch();
    assert(!running[2] && running[3]);
    rumble_set_mode(RUMBLE_OFF);assert(!running[3]);
    rumble_set_mode(RUMBLE_FULL);rumble_launch();
    capable[3]=running[3]=false; /* accessory removed, a Controller Pak replaces it */
    n=writes;step(250);rumble_launch();assert(n==writes);
    rumble_input(2);reset=1;rumble_launch();step(500);assert(n==writes);
    reset=0;rumble_launch();assert(running[2]);rumble_shutdown();rumble_shutdown();
    assert(!callback && !running[2] && !locks && drains==1);
    puts("Rumble: 4 modes, muted mixer, pulses, held D-pad, clock wrap, port change, absent Pak, reset and boot shutdown OK (simulated Joybus).");
}
