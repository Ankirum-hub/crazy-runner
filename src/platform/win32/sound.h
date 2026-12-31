#ifndef CR_WIN_SOUND_H
#define CR_WIN_SOUND_H
#include <stdio.h>
#include "../../core/audio.h"
void sound_init(void);               /* radio.txt is read and written in the current folder */
void sound_exit(void);
bool sound_open_folder(void); /* the player's own songs, in the Explorer */
void sound_step(const Game *g);
void sound_tune(int step);
void sound_hud(RadioHud *hud, float dt);
bool sound_record(const char *wav, int seconds, void (*each)(int frame)); /* tests: mixes without a sound card */
#endif
