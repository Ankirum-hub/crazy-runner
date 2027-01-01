/* Hinata, the driver, speaks: names of menus and cars, purchases, a few words during a run.
 * The lines are in tools/voice/lines.txt. A missing line is simply not said. Used through audio.c:
 *
 *   game thread    voice_step after each game_step, voice_say, voice_caption
 *   radio thread   voice_decode
 *   mixer thread   voice_mix */
#ifndef CR_VOICE_H
#define CR_VOICE_H
#include "game.h"
bool voice_init(const char *dir, u32 seed); /* false: no lines, she stays silent */
void voice_exit(void);
void voice_step(const Game *g);
bool voice_say(const char *id);   /* now, cutting what she was saying; "bought" picks one of bought_1, bought_2... */
bool voice_has(const char *id);
const char *voice_caption(void);  /* what she is saying in English, "" when silent; for the tests, the screen shows nothing */
bool voice_decode(void);          /* true: worked, call again */
/* A guest speaks with the same voice channel: a radio host, see react_step in audio.c. Hinata always comes first. */
bool voice_guest(const char *path); /* false: she is speaking, or about to */
bool voice_guest_on(void);
void voice_guest_stop(void);
bool voice_busy(void);            /* Hinata or a guest */
void voice_hold(bool on);         /* a host announces a song: her small talk waits for the end */
int voice_mix(s16 *mono, int frames); /* samples written; the radio goes down while it is not 0 */
#endif
