/* Where the songs and Hinata's lines come from. On the console: files of the RomFS. On Windows (CR_PC) they are inside
 * the program, see src/platform/win32/sound.c; the player's own songs are ordinary files everywhere. */
#ifndef CR_PACK_H
#define CR_PACK_H
#include <stdio.h>
#include "types.h"
#ifdef CR_PC
const u8 *pack_find(const char *path, int *size); /* NULL: not in the program */
FILE *pack_text(const char *path);                /* a small text file, to be read once */
#else
static inline FILE *pack_text(const char *path) { return fopen(path, "r"); }
#endif
#endif
