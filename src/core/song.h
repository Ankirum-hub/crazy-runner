/* One song file, of any supported format and rate, read as 32 kHz stereo. */
#ifndef CR_SONG_H
#define CR_SONG_H
#include "types.h"
typedef struct Song Song;
bool song_supported(const char *file);            /* by extension: ogg, mp3, flac */
Song *song_open(const char *path, bool level);    /* level: bring it to the loudness of the game's own songs */
int song_read(Song *s, s16 (*out)[2], int frames); /* 0 at the end */
void song_close(Song *s);
#endif
