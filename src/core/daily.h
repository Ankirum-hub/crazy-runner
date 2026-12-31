/* The challenge of the day: one goal for everybody, chosen by the date alone, and one reward a day. Drawing is in view.c.
 * The days of the week always pay the same: 300 coins on Monday, Tuesday and Thursday, 800 on Wednesday and Friday, a wrench
 * on Saturday and Sunday. Every goal comes once a week. */
#ifndef CR_DAILY_H
#define CR_DAILY_H
#include "game.h"
#include <stdio.h>

typedef enum { DC_COINS, DC_SCORE, DC_DIST, DC_RAMPS, DC_UNDER, DC_ROOFS, DC_BOUNCE, DC_COUNT } DailyKind;
typedef struct {
    u8 kind, level;           /* DailyKind; 0 easy, 1 medium, 2 hard */
    bool one_run;             /* to be done in a single run; otherwise all the runs of the day add up */
    int goal;                 /* coins, points, metres, or how many times */
    int coins, wrenches;      /* the reward: one or the other */
} Challenge;
Challenge daily_challenge(int day); /* day: 20251231 = 31 December 2025 */
int daily_weekday(int day);   /* 0 = Monday */
int daily_coins(int weekday); /* what that day of the week pays; 0 = a wrench */
void daily_text(const Challenge *c, char *s, size_t n); /* "TAKE 12 RAMPS" */

typedef struct {
    int day, kept;            /* saved: the day being played; what the finished runs of that day have done */
    bool given;               /* saved: today's reward is in the garage */
    int next_day;             /* taken over when no run is going on */
    int run, banked;          /* what the current run has done, and how much of it is already in kept */
    float time, dist, metres; /* of the game at the last step; metres on roofs */
    bool under;
    bool reached;             /* the goal was reached in this run */
    float reached_at;         /* Game.time then, for the message */
} Daily;
extern Daily daily;

int daily_progress(void);     /* up to the goal; stays there once the reward is given */
void daily_step(Game *g);     /* after every game_step */

/* called by garage.c */
void daily_open(const Game *g, int day); /* the date; a run that goes on past midnight still counts for the day it started */
bool daily_bank(Game *g);     /* keeps what the run did and gives the reward, once; true = save */
void daily_reset(void);
bool daily_read(const char *line);
void daily_write(FILE *f);
#endif
