/* The engine of the player's car: each family has its own firing order, exhaust and rev range. All of it is computed,
 * no recording. Used through audio.c:
 *
 *   start-up       engine_init
 *   game thread    engine_step after each game_step
 *   mixer thread   engine_mix */
#ifndef CR_ENGINE_H
#define CR_ENGINE_H
#include "game.h"

typedef enum { EN_SIX /* ANKI and the TOTOCAT GT */, EN_FOUR, EN_KEI /* three small cylinders */, EN_ROTARY, EN_BOXER, EN_VSIX,
    EN_VEIGHT, EN_TWELVE, EN_VINTAGE /* eight in line, the twenties */, EN_LIMO /* large and quiet V8 */, EN_COUNT } EngineId;

void engine_init(void);
EngineId engine_of(int car);
bool engine_turbo(int car);        /* it whistles, and blows off between two gears */
bool engine_step(const Game *g);   /* true: a gear up, to be heard */
void engine_mix(float *out, int frames); /* adds the engine */
#endif
