/**
 * @file mp3_player.c
 * @brief MP3 Player component implementation
 * @ingroup ui_components
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <libdragon.h>

#include "mp3_player.h"
#include "flac_stream.h"
#include <strings.h>
#include "sound.h"

#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include <minimp3/minimp3_ex.h>
#include <minimp3/minimp3.h>

#define SEEK_PREDECODE_FRAMES   (5)
#define INPUT_PAGE 4096
#define PCM_CAP 1152
/* 25 AI buffers/s, fixed 44.1 kHz output, <=48 kHz input. The read
   callback writes exactly the requested count, including alignment. */
#define MP3_MIX_BYTES (9*1024)
_Static_assert(MP3_MIX_BYTES >= (48000/25+64)*4, "MP3 output headroom");

/** @brief MP3 File Information Structure. */
typedef struct {
    bool loaded; /**< Indicates if the MP3 file is loaded */

    FILE *f; /**< File pointer */
    size_t file_size; /**< Size of the file */
    size_t data_start; /**< Start position of the data */
    uint8_t buffer[2 * INPUT_PAGE]; /**< Buffer for reading data */
    uint8_t *buffer_ptr; /**< Pointer to the current position in the buffer */
    size_t buffer_left; /**< Amount of data left in the buffer */

    short pcm[2][PCM_CAP*2]; /* cached staging, also safe for changes in source channels */
    int count[2], head, queued, pos;
    bool eof, bad;
    int allocated_channels;
    mp3dec_t dec; /**< MP3 decoder */
    mp3dec_frame_info_t info; /**< MP3 frame information */

    int seek_predecode_frames; /**< Number of frames to pre-decode when seeking */
    float duration; /**< Duration of the MP3 file */
    float bitrate; /**< Bitrate of the MP3 file */

    waveform_t wave; /**< Waveform structure for playback */
} mp3player_t;

static mp3player_t *p = NULL;

/**
 * @brief Reset the MP3 decoder.
 */
static void mp3player_reset_decoder (void) {
    p->head = p->queued = p->pos = 0;
    p->eof = p->bad = false;
    mp3dec_init(&p->dec);
    p->seek_predecode_frames = 0;
    p->buffer_ptr = p->buffer;
    p->buffer_left = 0;
}

/**
 * @brief Fill the buffer with data from the MP3 file.
 */
static void mp3player_fill_buffer (void) {
    if (p->buffer_left >= INPUT_PAGE || feof(p->f) || ferror(p->f)) return;
    if (p->buffer_left && p->buffer_ptr != p->buffer)
        memmove(p->buffer, p->buffer_ptr, p->buffer_left);
    /* Also reset on exact page boundaries, where buffer_left == 0. */
    p->buffer_ptr = p->buffer;
    p->buffer_left += fread(p->buffer + p->buffer_left, 1, INPUT_PAGE, p->f);
}

/* Decode once per frame. Never pass an uncached mixer pointer to the
   decoder or use untrusted channel counts to size a write to that buffer. */
static void decode_one(void) {
    if (p->eof || p->queued == 2) return;
    int slot = (p->head + p->queued) & 1;
    if(flac_active()) {
        int n=flac_pcm(p->pcm[slot],PCM_CAP);
        if(n<=0) { p->eof=true; p->bad=n<0; return; }
        p->count[slot]=n;
        ++p->queued;
        return;
    }
    for (int attempts = 0; attempts < 8; ++attempts) {
        mp3player_fill_buffer();
        if (ferror(p->f) || p->buffer_left < 4) {
            p->eof = true;
            return;
        }
        mp3dec_frame_info_t info = {0};
        int samples = mp3dec_decode_frame(&p->dec, p->buffer_ptr, p->buffer_left, p->pcm[slot], &info);
        if (info.frame_bytes <= 0 || (size_t)info.frame_bytes > p->buffer_left) {
            p->eof = true;
            return;
        }
        p->buffer_ptr += info.frame_bytes;
        p->buffer_left -= info.frame_bytes;
        if (!samples) continue; /* tags, lost sync or reservoir priming */
        if (samples > PCM_CAP || info.channels != p->wave.channels || info.hz != p->info.hz ||
            info.layer != 3) break;
        if (p->seek_predecode_frames) {
            --p->seek_predecode_frames;
            memset(p->pcm[slot], 0, samples * p->wave.channels * sizeof(short));
        }
        p->count[slot] = samples;
        ++p->queued;
        return;
    }
    p->bad = p->eof = true;
}

void mp3player_prefetch(void) {
    if (p && p->loaded && p->queued < 2 && !p->eof && mp3player_is_playing()) decode_one();
}

static void mp3player_wave_read (void *ctx, samplebuffer_t *sbuf, int wpos, int wlen, bool seeking) {
    (void)ctx; (void)wpos; (void)seeking;
    int nc = p->wave.channels;
    short *out = samplebuffer_append(sbuf, wlen);
    while (wlen > 0) {
        if (!p->queued) decode_one();
        if (!p->queued) {
            memset(out, 0, wlen * nc * sizeof(short));
            return;
        }
        int chunk = p->count[p->head] - p->pos;
        if (chunk > wlen) chunk = wlen;
        memcpy(out, &p->pcm[p->head][p->pos*nc], chunk * nc * sizeof(short));
        out += chunk * nc;
        wlen -= chunk;
        p->pos += chunk;
        if (p->pos == p->count[p->head]) {
            p->pos = 0;
            --p->queued;
            p->head ^= 1;
        }
    }
}

/**
 * @brief Calculate the duration of the MP3 file.
 * 
 * @param samples Number of samples.
 */
static void mp3player_calculate_duration (int samples) {
    uint32_t frames;
    int delay, padding;

    long data_size = (p->file_size - p->data_start);
    if (mp3dec_check_vbrtag((const uint8_t *) (p->buffer_ptr), p->info.frame_bytes - p->info.frame_offset, &frames, &delay, &padding) > 0 && frames) {
        p->duration = ((float)frames * samples) / (float) (p->info.hz);
        p->bitrate = (data_size * 8.0f) / p->duration;
    } else {
        p->bitrate = p->info.bitrate_kbps * 1000;
        p->duration = data_size / (p->bitrate / 8);
    }
}

/**
 * @brief Initialize the MP3 player mixer.
 */
void mp3player_mixer_init (void) {
    mixer_ch_set_limits(SOUND_MP3_PLAYER_CHANNEL, 16, 48000, MP3_MIX_BYTES);
}

/**
 * @brief Initialize the MP3 player.
 * 
 * @return mp3player_err_t Error code.
 */
mp3player_err_t mp3player_init (void) {
    if (p) return MP3PLAYER_ERR_IO;
    p = calloc(1, sizeof(mp3player_t));

    if (p == NULL) {
        return MP3PLAYER_ERR_OUT_OF_MEM;
    }

    mp3player_reset_decoder();

    p->loaded = false;

    p->wave = (waveform_t) {
        .name = "mp3player",
        .bits = 16,
        .channels = 2,
        .frequency = 44100,
        .len = WAVEFORM_MAX_LEN - 1,
        .loop_len = WAVEFORM_MAX_LEN - 1,
        .read = mp3player_wave_read,
        .ctx = p,
    };

    return MP3PLAYER_OK;
}

/**
 * @brief Deinitialize the MP3 player.
 */
void mp3player_deinit (void) {
    if (!p) return;
    mp3player_unload();
    /* ch_stop retains its allocation. Setting the limits releases it. */
    mp3player_mixer_init();
    free(p);
    p = NULL;
}

/**
 * @brief Load an MP3 file.
 * 
 * @param path Path to the MP3 file.
 * @return mp3player_err_t Error code.
 */
mp3player_err_t mp3player_load (char *path) {
    if (!p) return MP3PLAYER_ERR_NO_FILE;
    mp3player_unload();
    if (!(p->f = fopen(path, "rb"))) return MP3PLAYER_ERR_IO;
    setbuf(p->f, NULL);
    struct stat st;
    if (fstat(fileno(p->f), &st) || st.st_size <= 0 || st.st_size > 0x7fffffff) goto invalid;
    p->file_size = st.st_size;
    mp3player_reset_decoder();
    const char *ext=strrchr(path,'.');
    if(ext && !strcasecmp(ext,".flac")) {
        if(!flac_begin(p->f,&p->info.hz,&p->info.channels,&p->duration)) goto invalid;
        p->data_start=0;
        p->wave.channels=p->info.channels;
        p->wave.frequency=p->info.hz;
        p->bitrate=p->file_size*8.0f/p->duration;
        p->loaded=true;
        decode_one();
        if(p->queued) return MP3PLAYER_OK;
        goto invalid;
    }
    /* Bounded search. Large ID3 cover art is skipped with a seek. */
    for (int probe = 0; probe < 6; ++probe) {
        mp3player_fill_buffer();
        if (ferror(p->f) || p->buffer_left < 4) goto invalid;
        size_t skip = mp3dec_skip_id3v2(p->buffer_ptr, p->buffer_left);
        if (skip) {
            long base = ftell(p->f) - (long)p->buffer_left;
            if (base < 0 || (size_t)base >= p->file_size || skip >= p->file_size-(size_t)base ||
                fseek(p->f, base+(long)skip, SEEK_SET)) goto invalid;
            mp3player_reset_decoder();
            continue;
        }
        int samples = mp3dec_decode_frame(&p->dec, p->buffer_ptr, p->buffer_left, NULL, &p->info);
        if (p->info.frame_bytes <= 0 || (size_t)p->info.frame_bytes > p->buffer_left) goto invalid;
        if (samples > 0) {
            if (p->info.layer != 3 || p->info.bitrate_kbps <= 0 ||
                p->info.hz < 8000 || p->info.hz > 48000 ||
                (p->info.channels != 1 && p->info.channels != 2)) goto invalid;
            p->data_start = ftell(p->f) - p->buffer_left + p->info.frame_offset;
            p->buffer_ptr += p->info.frame_offset;
            p->buffer_left -= p->info.frame_offset;
            p->wave.channels = p->info.channels;
            p->wave.frequency = p->info.hz;
            mp3player_calculate_duration(samples);
            p->loaded = true;
            decode_one();
            if (p->queued) return MP3PLAYER_OK;
            goto invalid;
        }
        p->buffer_ptr += p->info.frame_bytes;
        p->buffer_left -= p->info.frame_bytes;
    }
invalid:
    mp3player_unload();
    return MP3PLAYER_ERR_INVALID_FILE;
}

/**
 * @brief Unload the MP3 file.
 */
void mp3player_unload (void) {
    if (!p) return;
    mp3player_stop();
    p->loaded = false;
    flac_end();
    if (p->f) fclose(p->f);
    p->f = NULL;
}

/**
 * @brief Process the MP3 player.
 * 
 * @return mp3player_err_t Error code.
 */
mp3player_err_t mp3player_process (void) {
    if (!p || !p->loaded) return MP3PLAYER_ERR_NO_FILE;
    if (p->bad || ferror(p->f)) {
        mp3player_unload();
        return MP3PLAYER_ERR_IO;
    }

    if (mp3player_is_finished()) {
        mp3player_stop();
    }

    return MP3PLAYER_OK;
}

/**
 * @brief Check if the MP3 player is playing.
 * 
 * @return true if playing, false otherwise.
 */
bool mp3player_is_playing (void) {
    return mixer_ch_playing(SOUND_MP3_PLAYER_CHANNEL);
}

/**
 * @brief Check if the MP3 player has finished playing.
 * 
 * @return true if finished, false otherwise.
 */
bool mp3player_is_finished (void) {
    return p && p->loaded && p->eof && !p->queued;
}

/**
 * @brief Play the MP3 file.
 * 
 * @return mp3player_err_t Error code.
 */
mp3player_err_t mp3player_play (void) {
    if (!p || !p->loaded) {
        return MP3PLAYER_ERR_NO_FILE;
    }
    if (!mp3player_is_playing()) {
        if (mp3player_is_finished()) {
            if (flac_active() ? !flac_move(0,0,true) : fseek(p->f, p->data_start, SEEK_SET)) {
                return MP3PLAYER_ERR_IO;
            }
            mp3player_reset_decoder();
        }
        /* Stereo after mono may also force a new mixer allocation. */
        if (p->wave.channels > p->allocated_channels) {
            /* Do not let LTO elide the allocator probe. */
            void *volatile probe = malloc(MP3_MIX_BYTES + 1024);
            if (!probe) return MP3PLAYER_ERR_OUT_OF_MEM;
            free(probe);
            p->allocated_channels = p->wave.channels;
        }
        /* Don't reuse old PCM after changing file, resuming, or looping. */
        p->wave.__uuid = 0;
        mixer_ch_play(SOUND_MP3_PLAYER_CHANNEL, &p->wave);
    }
    return MP3PLAYER_OK;
}

/**
 * @brief Stop the MP3 player.
 */
void mp3player_stop (void) {
    if (mp3player_is_playing()) {
        mixer_ch_stop(SOUND_MP3_PLAYER_CHANNEL);
    }
}

/**
 * @brief Toggle the MP3 player between play and stop.
 * 
 * @return mp3player_err_t Error code.
 */
mp3player_err_t mp3player_toggle (void) {
    if (mp3player_is_playing()) {
        mp3player_stop();
    } else {
        return mp3player_play();
    }
    return MP3PLAYER_OK;
}

/**
 * @brief Mute or unmute the MP3 player.
 * 
 * @param mute True to mute, false to unmute.
 */
void mp3player_mute (bool mute) {
    float volume = mute ? 0.0f : 1.0f;
    mixer_ch_set_vol(SOUND_MP3_PLAYER_CHANNEL, volume, volume);
}

/**
 * @brief Seek to a specific position in the MP3 file.
 * 
 * @param seconds Number of seconds to seek.
 * @return mp3player_err_t Error code.
 */
static int pending_pcm(void) {
    int n=-p->pos;
    for(int i=0;i<p->queued;i++) n+=p->count[(p->head+i)&1];
    return n;
}
mp3player_err_t mp3player_seek (int seconds) {
    // NOTE: Rough approximation using average bitrate to calculate number of bytes to be skipped.
    //       Good enough but not very accurate for variable bitrate files.

    if (!p || !p->loaded) {
        return MP3PLAYER_ERR_NO_FILE;
    }

    if(flac_active()) {
        if(!flac_move(seconds,pending_pcm(),false)) return MP3PLAYER_ERR_IO;
        mp3player_reset_decoder();
        return MP3PLAYER_OK;
    }
    long bytes_to_move = (long) ((p->bitrate * seconds) / 8);
    if (bytes_to_move == 0) {
        return MP3PLAYER_OK;
    }

    long position = ftell(p->f) - (long)p->buffer_left + bytes_to_move;
    if (position < (long) (p->data_start)) {
        position = p->data_start;
    }

    if (position >= (long)p->file_size) position = p->file_size - 1;
    if (fseek(p->f, position, SEEK_SET)) {
        return MP3PLAYER_ERR_IO;
    }

    mp3player_reset_decoder();
    mp3player_fill_buffer();

    if (ferror(p->f)) {
        return MP3PLAYER_ERR_IO;
    }

    p->seek_predecode_frames = (position == p->data_start) ? 0 : SEEK_PREDECODE_FRAMES;

    return MP3PLAYER_OK;
}

/**
 * @brief Get the duration of the MP3 file.
 * 
 * @return float Duration in seconds.
 */
float mp3player_get_duration (void) {
    if (!p || !p->loaded) {
        return 0.0f;
    }

    return p->duration;
}

/**
 * @brief Get the bitrate of the MP3 file.
 * 
 * @return float Bitrate in kbps.
 */
float mp3player_get_bitrate (void) {
    if (!p || !p->loaded) {
        return 0.0f;
    }

    return p->bitrate;
}

/**
 * @brief Get the sample rate of the MP3 file.
 * 
 * @return int Sample rate in Hz.
 */
int mp3player_get_samplerate (void) {
    if (!p || !p->loaded) {
        return 0;
    }

    return p->info.hz;
}

/**
 * @brief Get the progress of the MP3 file playback.
 * 
 * @return float Progress as a percentage.
 */
float mp3player_get_progress (void) {
    // NOTE: Rough approximation using file pointer instead of processed samples.
    //       Good enough but not very accurate for variable bitrate files.

    if (!p || !p->loaded) {
        return 0.0f;
    }

    if(flac_active()) return flac_fraction(pending_pcm());
    long data_size = p->file_size - p->data_start;
    long data_consumed = ftell(p->f) - p->buffer_left;
    long data_position = (data_consumed > p->data_start) ? (data_consumed - p->data_start) : 0;

    return data_position / (float) (data_size);
}
