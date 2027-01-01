#ifndef CR_SOUND_H
#define CR_SOUND_H
#include <stdio.h>
#include "../../core/audio.h"
void sound_init(const char *save_dir);  /* the game stays playable without sound if this fails */
void sound_exit(void);
void sound_step(const Game *g);         /* after each game_step */
void sound_keys(u32 down, u32 held);    /* L and R change station */
void sound_show(void);                  /* the name of the station for a few seconds */
void sound_hud(RadioHud *hud, float dt);
float sound_load(void);                 /* share of its processor core used, 0..1 */
void sound_report(FILE *f, const char *raw); /* self-test: state, and the first seconds mixed */
#endif
