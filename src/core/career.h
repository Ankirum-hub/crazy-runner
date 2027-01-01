/* What brings the player back: three missions at a time, the rank of the driver, and the goals that are nearly reached,
 * told at the end of a run. Drawing is in view.c and view_pc.h.
 * A finished mission pays at once, gives stars, and another takes its place. The stars make the rank. Nothing ever runs
 * out or is taken back: days without playing cost nothing. */
#ifndef CR_CAREER_H
#define CR_CAREER_H
#include "game.h"
#include <stdio.h>

typedef enum { MK_JUMP, MK_UNDER, MK_BOUNCE, MK_RAMPS, MK_ROOFS, MK_COINS, MK_SCORE, MK_DIST, MK_CLEAN, MK_SPEED, MK_BONUS, MK_POLICE, MK_REACH,
               MK_TAXI, MK_EXIT /* these two only exist once their vehicles and roads do, see career.c */, MK_COUNT } MissionKind;
#define MISSIONS 3
typedef struct {
    u8 kind, level, place;    /* level: 0 easy, 1 medium, 2 hard; place: PlaceId, MK_REACH only */
    float kept;               /* saved: what has been done; for a goal in one run, the best run so far */
    float run, base;          /* a goal in one run: what this run has done, counted from `base`, where the mission appeared */
} Mission;
int mission_goal(const Mission *m);
bool mission_one_run(const Mission *m);
int mission_done(const Mission *m, bool run); /* up to the goal; run: of the run on the road (or just ended), otherwise the best so far */
float mission_part(const Mission *m, bool run); /* 0..1 */
int mission_coins(int level);
static inline int mission_stars(int level) { return level + 1; }
void mission_text(const Mission *m, char *s, size_t n);              /* "JUMP OVER 5 CARS" */
void mission_count(const Mission *m, bool run, char *s, size_t n);   /* "3 / 5", "1.2 KM LEFT" */

#define RANKS 10
typedef struct { const char *name; int stars; int coins, wrenches; } Rank; /* stars of all missions together that give it; what it pays, once */
extern const Rank RANK[RANKS];

typedef struct { bool rank; Mission m; int at; } CareerNews; /* a mission done, or a new rank: RANK[at] */
#define NEWS_MAX 8
#define NEWS_TIME 2.4f
typedef struct {
    Mission m[MISSIONS];      /* saved */
    int stars, rank, done;    /* saved: rank 0 = the first; missions finished */
    bool ready;               /* the missions are drawn */
    bool dirty;               /* something to save */
    u32 rng;
    /* of the run */
    int run_done, run_coins, run_rank; /* missions finished, what they paid; the new rank, 0 = none */
    CareerNews news[NEWS_MAX]; /* messages waiting; the first one is on the screen */
    int n_news;
    float news_left;
    /* the game at the last step */
    float time, dist, t, police, magnet, turbo, clean;
#ifdef CR_TURBO_KEY
    int turbos;
#endif
    bool under;
    int leg, exits;
    int reach;                /* the leg of the place that a mission asked for, 0 = not looked up yet */
    float way;                /* metres of highway driven, without the detours: what is left to the place of a mission */
} Career;
extern Career career;

void career_step(Game *g);    /* after every game_step, after daily_step */
const CareerNews *career_news(void); /* the message to show now, or NULL */
/* The line at the foot of the dashboard takes turns: -1 the challenge of the day, else the mission to show */
int career_turn(const Game *g);

/* What is nearest, for the end of a run: the best score, a mission, the next rank, a car, a wrench, a stamp... nearest first. */
typedef struct { char text[72]; float part; } Goal; /* part: how much of the way is done, 0..1 */
#define GOAL_NEAR 0.8f        /* from here on it was close */
int career_goals(const Game *g, Goal *out, int max); /* returns how many */

/* called by garage.c */
bool career_bank(void);       /* true = save */
void career_reset(void);
bool career_read(const char *line);
void career_write(FILE *f);
#endif
