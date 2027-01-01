/* Radio stations, engine, siren and sound effects. No platform code: the platform supplies
 * threads and a place to send the samples (see src/platform/n3ds/sound.c).
 *
 *   game thread    audio_step after each game_step, audio_tune, audio_hud
 *   radio thread   audio_decode in a loop: reads and decodes the songs ahead of time
 *   mixer thread   audio_mix whenever the sound chip needs samples; never reads a file */
#ifndef CR_AUDIO_H
#define CR_AUDIO_H
#include "game.h"

#define AUDIO_RATE 32000
#define TITLE_MAX 256
/* popup: seconds left to show it big. title: the name of the song as it is written, in UTF-8, when it has letters that the game's
 * font does not have (Japanese, for instance), otherwise empty; title_t: seconds since it shows. line: never empty then, for a
 * platform that cannot write it */
typedef struct { char station[40], line[96], title[TITLE_MAX]; float popup, title_t; } RadioHud;

/* voice_dir: Hinata's lines (see voice.h), may be NULL
 * music_dir: the player's own songs, played by a last station "MY MUSIC"; may be NULL */
bool audio_init(const char *radio_dir, const char *voice_dir, const char *music_dir, int station, u32 seed); /* false: not enough memory */
void audio_exit(void);                  /* once both threads have stopped */
void audio_step(const Game *g);
void audio_tune(int step);              /* -1 or +1; "off" sits between the last station and the first */
const char *audio_reaction(void);       /* the file a host is saying about the driving, "" when none; for the tests */
void audio_show(void);                 /* the station on the screen for a few seconds, as after audio_tune */
int audio_station(void);                /* to save: -1 = off */
bool audio_decode(void);                /* false: enough is ready, wait a little */
void audio_mix(s16 *stereo, int frames);
void audio_hud(RadioHud *hud, float dt);
#endif
