/* The journey of a run: the order of route_stop, changed by the player. Every second exit is a fork: its sign names the
 * place the highway leads to and another one of the same round; the exit swaps the two, so each place still comes once a
 * round. Also gives the stamp of a place on arrival (stamps.h). Only looks: nothing here changes how the car drives. */
#ifndef CR_TRAVEL_H
#define CR_TRAVEL_H
#include "places.h"

typedef struct {
    int round;                /* the round `order` belongs to, -1 = the player has chosen nothing yet */
    u8 order[PL_COUNT];
    u8 before;                /* the place before that round */
    int exits, asked;         /* exits planned so far; the leg after the last fork */
    int leg;                  /* the last one whose stamp was looked at, -1 = none */
    int stamp;                /* the place of the last new stamp, */
    float stamp_at;           /* and Game.time when it was given; negative: none in this run */
    int stamps;               /* new ones in this run */
} Travel;

struct Game;
void travel_begin(struct Game *g);
Stop travel_stop(const struct Game *g, int leg);   /* what route_stop says, once the player has chosen */
int travel_offer(struct Game *g, int leg);         /* an exit is planned in this leg: the other place its sign shows, 0 = a plain detour */
void travel_take(struct Game *g, int leg, int place); /* the exit of that leg was taken: place comes next */
void travel_step(struct Game *g);                  /* stamps */
#define STAMP_TIME 3.2f       /* seconds the new stamp is shown */
static inline bool travel_shows(const Travel *t, float time) { return t->stamp_at >= 0 && time < t->stamp_at + STAMP_TIME; }
#endif
