#ifndef LNR_MUSIC_STREAM_H
#define LNR_MUSIC_STREAM_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
typedef enum { STREAM_OK, STREAM_BAD, STREAM_NO_RAM } stream_result_t;
stream_result_t music_stream_open(const char *path, int channel, bool repeat);
void music_stream_idle(void);
bool music_stream_failed(void);
void music_stream_close(void);
#endif
