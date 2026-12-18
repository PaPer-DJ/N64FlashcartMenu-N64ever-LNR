/**
 * @file sound.c
 * @brief Sound component implementation
 * @ingroup ui_components
 */

#include <stdbool.h>
#include <stdio.h>
#include <libdragon.h>
#include "mp3_player.h"
#include "sound.h"
#include "rumble.h"
#include "utils/fs.h"

#define SOUNDS_SD_DIRECTORY "menu/n64ever/audio"

#define DEFAULT_FREQUENCY   (44100)
#define NUM_BUFFERS         (4)
#define NUM_CHANNELS        (16)

static wav64_t sfx_cursor, sfx_error, sfx_enter, sfx_exit, sfx_setting;
static wav64_t sfx_grid_move, sfx_grid_enter, sfx_grid_back, sfx_launch;

static bool sound_initialized = false;
static bool sfx_enabled       = false;
static bool sfx_open          = false;
static bool sfx_grid_loaded   = false;
static bool grid_sfx_active   = false;

/**
 * @brief Reconfigure the sound system with the specified frequency.
 * 
 * @param frequency The audio frequency.
 */
static void sound_reconfigure (int frequency) {
    if ((frequency > 0) && (audio_get_frequency() != frequency)) {
        
        sound_deinit();

        audio_init(frequency, NUM_BUFFERS);
        mixer_init(NUM_CHANNELS);

        // Attempt to initialize wav64 compression level 1
        wav64_init_compression(1);

        // Initialize MP3 player mixer
        mp3player_mixer_init();
        sound_initialized = true;

        if (sfx_enabled) {
            sound_init_sfx();
        }
    }
}

/**
 * @brief Initialize the default sound system.
 */
void sound_init_default (void) {
    sound_reconfigure(DEFAULT_FREQUENCY);
}

/**
 * @brief Initialize the sound effects.
 */
void sound_init_sfx (void) {
    // Ensure SFX channel can play standard 44.1 kHz effects even if the
    // global mixer/sample rate was reconfigured to a lower value for MP3.
    mixer_ch_set_limits(SOUND_SFX_CHANNEL, 16, DEFAULT_FREQUENCY, 0);
    mixer_ch_set_vol(SOUND_SFX_CHANNEL, 0.5f, 0.5f);
    wav64_open(&sfx_cursor,  "rom:/cursorsound.wav64");
    wav64_open(&sfx_exit,    "rom:/back.wav64");
    wav64_open(&sfx_setting, "rom:/settings.wav64");
    wav64_open(&sfx_enter,   "rom:/enter.wav64");
    wav64_open(&sfx_error,   "rom:/error.wav64");
    sfx_open = true;
    sfx_enabled = true;
}

/**
 * @brief Load grid SFX from ROM; if the user placed files at sd:/menu/n64ever/audio/ those override.
 */
void sound_init_grid_sfx(const char *storage_prefix) {
    wav64_open(&sfx_grid_move,  "rom:/grid_move.wav64");
    wav64_open(&sfx_grid_enter, "rom:/grid_enter.wav64");
    wav64_open(&sfx_grid_back,  "rom:/grid_back.wav64");
    wav64_open(&sfx_launch,     "rom:/launch.wav64");

    /* SD overrides: if user placed their own files, prefer those */
    char p[128];
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_move.wav64",  storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_move);  wav64_open(&sfx_grid_move,  p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_enter.wav64", storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_enter); wav64_open(&sfx_grid_enter, p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_back.wav64",  storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_back);  wav64_open(&sfx_grid_back,  p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/launch.wav64",     storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_launch);     wav64_open(&sfx_launch,     p); }

    sfx_grid_loaded = true;
}

void sound_set_grid_sfx_enabled(bool enabled) {
    grid_sfx_active = enabled;
}

static void sound_deinit_grid_sfx(void) {
    if (sfx_grid_loaded) {
        wav64_close(&sfx_grid_move);
        wav64_close(&sfx_grid_enter);
        wav64_close(&sfx_grid_back);
        wav64_close(&sfx_launch);
        sfx_grid_loaded = false;
    }
}

/**
 * @brief Enable or disable sound effects.
 *
 * @param state True to enable, false to disable.
 */
void sound_use_sfx(bool state) {
    sfx_enabled = state;
    sound_set_grid_sfx_enabled(state);
}

/**
 * @brief Play a sound effect.
 * 
 * @param sfx The sound effect to play.
 */
void sound_play_effect(sound_effect_t sfx) {
    rumble_cue(sfx);   /* Dispatch even when the audio mixer is muted. */
    if(sfx_enabled) {
        switch (sfx) {
            case SFX_CURSOR:
                wav64_play(&sfx_cursor, SOUND_SFX_CHANNEL);
                break;
            case SFX_EXIT:
                wav64_play(&sfx_exit, SOUND_SFX_CHANNEL);
                break;
            case SFX_SETTING:
                wav64_play(&sfx_setting, SOUND_SFX_CHANNEL);
                break;
            case SFX_ENTER:
                wav64_play(&sfx_enter, SOUND_SFX_CHANNEL);
                break;
            case SFX_ERROR:
                wav64_play(&sfx_error, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_MOVE:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_move, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_ENTER:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_enter, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_BACK:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_back, SOUND_SFX_CHANNEL);
                break;
            case SFX_LAUNCH:
                if (sfx_grid_loaded) wav64_play(&sfx_launch, SOUND_SFX_CHANNEL);
                break;
            default:
                break;
        } 
    }
}

/**
 * @brief Deinitialize the sound system.
 */
void sound_deinit (void) {
    if (sound_initialized) {
        sound_deinit_grid_sfx();
        if (sfx_open) {
            sfx_open = false;
            wav64_close(&sfx_cursor);
            wav64_close(&sfx_exit);
            wav64_close(&sfx_setting);
            wav64_close(&sfx_enter);
            wav64_close(&sfx_error);
        }
        mixer_close();
        audio_close();
        sound_initialized = false;
    }
}

/* Cooperative audio scheduling. Only on the main thread and never inside
 * a mixer callback. The AI fetches a block every ~40 ms. A late frame must
 * be able to catch up faster than one block per display. Do not mix in a
 * tight loop if SD throughput or CPU cannot keep up. */
static bool servicing;
static unsigned worst_ms, waits, last_service, last_pressure;
static bool recovering;
/* If two output periods went by, leave the bus to the current view and
 * the mixer for about three periods. Visible tiles are still eligible. */
bool sound_allow_prefetch(void) {
    if(!recovering) return true;
    if((unsigned)get_ticks_ms()-last_pressure>=120u) recovering=false;
    return !recovering;
}
void sound_reset_stats(void) { last_service = worst_ms = waits = 0; recovering=false; }
unsigned sound_max_gap(void) { return worst_ms; }
unsigned sound_art_waits(void) { return waits; }

static bool pump(unsigned limit) {
    if (!sound_initialized || servicing || !mixer_ch_playing(SOUND_MP3_PLAYER_CHANNEL))
        return true;
    servicing = true;
    unsigned now = (unsigned)get_ticks_ms();
    if (last_service && now-last_service > worst_ms) worst_ms = now-last_service;
    if(last_service && now-last_service>=80u) {
        last_pressure=now;
        recovering=true;
    }
    last_service = now;
    while (limit-- && audio_can_write()) {
        short *out = audio_write_begin();
        mixer_poll(out, audio_get_buffer_length());
        audio_write_end();
    }
    /* Never decode speculative MP3 frames between servicing AI and
       checking the visible artwork budget. Idle time belongs to bgm_tick. */
    bool ready = !audio_can_write();
    servicing = false;
    return ready;
}

void sound_checkpoint(void) { pump(1); }

bool sound_before_art(void) {
    if (pump(2)) return true;
    ++waits;
    last_pressure=(unsigned)get_ticks_ms();
    recovering=true;
    return false;
}

void sound_poll(void) {
    if (!sound_initialized) return;
    if (mixer_ch_playing(SOUND_MP3_PLAYER_CHANNEL)) pump(2);
    else {
        last_service = 0;
        recovering=false;
        mixer_try_play();
    }
}
