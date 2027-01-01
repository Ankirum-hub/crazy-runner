/* The cars a player can own, and the paints. To add a car: one id at the end of CarId, one row in cars.c,
 * one row in CAR_LOOK (view.c) for its model. The garage shows them from the cheapest to the dearest (car_place). */
#ifndef CR_CARS_H
#define CR_CARS_H
#include "types.h"

typedef enum { CAR_HORIZON31, CAR_MINIMO, CAR_R12, CAR_P520, CAR_BITE, CAR_MATATA, CAR_HORIZON32, CAR_HORIZON33,
    CAR_HORIZON34, CAR_RAVEN, CAR_LADY, CAR_PESTO, CAR_E112, CAR_DORITO, CAR_SPACE, CAR_GTO, CAR_B119, CAR_GT45, CAR_COACH, CAR_B53, CAR_SOUL, CAR_XNS, CAR_T86, CAR_CAPY, CAR_COP, CAR_COUNT } CarId;
#define CAR_MAX 32 /* one bit each in Garage.owned */

typedef enum { WIN_BUY, WIN_RIVAL, WIN_STAMPS, WIN_POLICE } CarWin; /* how a car is won; the last three are never for sale: see garage_win */
typedef struct {
    const char *key;          /* name in the save file: never change it */
    const char *brand, *model; /* capitals only; "~" is drawn as E with an acute accent */
    u8 turn, score, coins;    /* 1..5; 3 is the Horizon 31, the reference */
    int price;                /* coins, 0 = owned from the start */
    u8 paint;                 /* factory paint */
    u8 win;                   /* CarWin */
} Car;
extern const Car CARS[CAR_COUNT];

int car_place(int car);       /* 0 = the cheapest; same price: the order of CarId; the challenge cars come last */
int car_step(int car, int dir); /* the next one in the garage (dir 1) or the one before (-1), round and round */

/* what the qualities do; exactly 1 at 3 */
float car_turn(int car);      /* times the sideways speed */
float car_score(int car);     /* times the points of the run */
float car_coins(int car);     /* times the value of a coin */

/* Drawings over the bodywork (itasha, racing teams): 0 = none. Saved by number: add new ones at the end. "file" names src/gen/livery_<file>.png */
#define LIVERY_COUNT 8
typedef struct { const char *file, *name, *tag; Rgb team; } Livery; /* team: paints the whole car in this colour; black = the player's own paint */
extern const Livery LIVERIES[LIVERY_COUNT];

#define PAINT_COUNT 15
typedef struct { const char *name; Rgb c; } Paint;
extern const Paint PAINTS[PAINT_COUNT]; /* saved by number: add new ones at the end */
bool livery_is_team(int livery);
#endif
