#ifndef LNR_FLAC_STREAM_H
#define LNR_FLAC_STREAM_H
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
/* Only the dedicated file player can create a FLAC stream. */
bool flac_begin(FILE *f, int *hz, int *channels, float *seconds);
void flac_end(void);
bool flac_active(void);
int flac_pcm(short *out, int frames);
bool flac_move(int seconds, int pending, bool rewind);
float flac_fraction(int pending);
#endif
