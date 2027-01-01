/* Exits of the highway: a lane opens on the left, a small road full of coins leaves from it, winds a little and joins the
 * highway again further on. The player takes one by driving in that lane; whoever stays on the highway loses nothing.
 *
 * Everything is counted in segments along the path that is driven (g->dist). While the small road is taken the car's x is
 * measured from the middle of that road; `shift` turns a segment of the path into a segment of the highway, whose places
 * and tunnels therefore do not notice the detour. Lengths follow the speed, so there is always the same time to react. */
#ifndef CR_EXITS_H
#define CR_EXITS_H
#include "road.h"

#define SIDE_WIDE 3.6f        /* half width of the small road, to the grass */
#define SIDE_X 2.2f           /* where the player's centre stops on it */
#define EXIT_GAP (LANES * LANE_W / 2 + 3.0f)         /* from the middle of the highway to the middle of the small road, where they part and meet */
#define EXIT_TAKE (LANES * LANE_W / 2 + 1.2f)        /* farther left than this at the parting: the exit is taken */
#define EXIT_NOTICE 6.0f      /* seconds before it when the sign lights up on the screen */
#define EXIT_NO 0x7fffffff    /* no such segment */

/* Now and then the exit leads to a rest area (a "parking area" of the Japanese motorways) instead: the same small road, driven at
 * the same speed, opens into a wide car park. Two gates stand side by side there, each with the snack or the charm of one bonus:
 * the player gets the one on the side the car drives through. */
typedef enum { EX_KIND_COINS, EX_KIND_REST } ExitKind;
typedef enum { RS_COFFEE /* every magnet lasts twice as long, until the next rest area */, RS_RAMEN /* coins x1.5 */,
               RS_FUEL /* a turbo when the car is back on the highway */, RS_CAT /* a maneki-neko: score x1.5 */, RS_COUNT } RestId;
#define REST_FIRST 110.0f     /* seconds of a run before the first one, or up to 30 more */
#define REST_EVERY 240.0f     /* and between two, or up to 60 more */
#define REST_TIME 60.0f       /* how long the ramen and the cat last */
#define REST_X 5.0f           /* where the player's centre stops in the car park */
#define REST_GATE_X 2.55f     /* middle of a gate */
#define REST_HALF 12.6f       /* half width of the car park */

typedef enum { EX_NONE, EX_AHEAD, EX_MISSED /* still in sight on the left */, EX_ON, EX_BACK /* the lane that joins the highway */ } ExitState;
typedef struct {
    u8 state, kind;
    u8 offer[2];              /* EX_KIND_REST: RestId of the left gate and of the right one */
    s8 chosen;                /* -1, then the side the car went through */
    int park, park_end, gate; /* segments of the small road: the car park, its gates */
    bool coins;               /* they are on the road */
    bool rows;                /* traffic is back beyond the junction */
    int from, len;            /* the small road: its first segment, how many */
    int lane, merge;          /* segments of the lane before it, and after it */
    int turn;                 /* segments of the bend that leaves the highway, and of the one that comes back */
    int seen;                 /* segments of highway drawn beside it at each end */
    int skip;                 /* segments of highway passed meanwhile */
    int shift;                /* path - shift = highway, up to `from` */
    int flat;                 /* segments before it goes down: the two roads still touch */
    float bend, sway, drop;   /* curvature of these bends and of those between, metres down to the ground of a city */
    int waves;                /* half turns between the bends */
    float next;               /* time of the run from which another may come */
    float edge;               /* where the car stops on the left, eased */
    float camera;             /* metres the camera still has to catch up after a change of road */
    int taken;
    int to;                   /* the place it leads to, 0 = back to the same way: see travel.h */
    int leg;                  /* the leg of the highway it leaves */
    u8 rested;                /* what the last rest area gave: RestId + 1, 0 = nothing yet */
} Exit;

struct Game;
void exit_begin(struct Game *g);
void exit_step(struct Game *g, float dt);        /* once the car has moved: signs, coins, passing from one road to the other */
void exit_edges(struct Game *g, float *left, float *right, float dt);
bool exit_row(struct Game *g);                   /* true: next_row was in the way of an exit and has been moved */
float exit_room(const struct Game *g, float s);  /* metres of traffic that fit between s and the exit */
bool exit_near(const struct Game *g, float metres); /* no room for anything that stands still on the next metres of road */
bool exit_bot(const struct Game *g, float *x, bool *jump);
int exit_reach(const struct Game *g);            /* the highway must exist up to this segment */

Seg exit_seg(const Exit *e, int u);              /* bend and slope of segment u of the small road */
float exit_sunk(const Exit *e, float u);         /* metres it has gone down */
int exit_highway(const Exit *e, int seg);        /* segment of the highway beside or under this one of the path, or EXIT_NO */
static inline bool exit_park(const Exit *e, int u) { return e->kind == EX_KIND_REST && u >= e->park && u < e->park_end; }
float exit_wide(const Exit *e, int seg);         /* 0..1: how open the extra lane is at the start of this segment */
Seg path_seg(const struct Game *g, int seg);     /* what the car drives on */
static inline int exit_end(const Exit *e) { return e->from + e->len; }
#endif
