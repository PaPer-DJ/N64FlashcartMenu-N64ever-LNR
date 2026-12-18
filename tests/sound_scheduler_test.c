/* Synthetic AI clock, 4x40 ms output queue. No timing claims for hardware. */
#include <assert.h>
#include <stdio.h>
#include "sound.h"
static bool sound_initialized,playing,reenter;
static unsigned clock_ms,need,mixed,other;
static short buffer[2];
static bool mixer_ch_playing(int ch){assert(ch==SOUND_MP3_PLAYER_CHANNEL);return playing;}
static unsigned get_ticks_ms(void){return clock_ms;}
static bool audio_can_write(void){return need!=0;}
static short *audio_write_begin(void){assert(need);return buffer;}
static int audio_get_buffer_length(void){return 1;}
static void mixer_poll(short *p,int n){
    assert(p==buffer && n==1); mixed++;
    if(reenter) sound_checkpoint();
}
static void audio_write_end(void){assert(need);need--;}
static void mixer_try_play(void){other++;}

#include "pump.inc"

int main(void) {
    need=4; clock_ms=1;
    assert(sound_before_art()); sound_poll();assert(!mixed && !other);
    sound_initialized=true;
    sound_poll();assert(sound_before_art() && other==1 && need==4);
    playing=true; reenter=true;
    assert(!sound_before_art() && need==2 && sound_art_waits()==1);
    assert(!sound_allow_prefetch());
    clock_ms+=41;
    assert(sound_before_art() && need==0 && mixed==4 && sound_max_gap()==41);
    assert(sound_before_art() && !need && sound_art_waits()==1);
    need=1;sound_checkpoint();assert(!need && mixed==5);
    sound_reset_stats();assert(!sound_max_gap()&&!sound_art_waits());
    clock_ms=~0u-8; sound_checkpoint();clock_ms+=20;sound_checkpoint();
    assert(sound_max_gap()==20 && sound_allow_prefetch());
    clock_ms+=80; sound_checkpoint();assert(!sound_allow_prefetch());
    clock_ms+=119;assert(!sound_allow_prefetch());
    clock_ms++;assert(sound_allow_prefetch());
    for(int i=0;i<10000;i++){
        unsigned misses=i%5; need=misses;
        unsigned prev=mixed;
        assert(sound_before_art()==(misses<=2));
        assert(mixed-prev==(misses>=2?2:misses));
        assert(need==(misses>=2?misses-2:0));
        sound_poll();assert(!need);
        assert(mixed-prev==misses);
    }
    puts("AI model: 10,000 queue states, no re-entry, bounded catch-up, no speculative decode before visible covers, inactive music and millisecond wrap OK.");
}
