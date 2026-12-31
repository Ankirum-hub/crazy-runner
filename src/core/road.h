/* Endless procedural road: a chain of short segments with curvature and grade. */
#ifndef CR_ROAD_H
#define CR_ROAD_H
#include "types.h"

#define SEG_LEN 6.0f
#define ROAD_RING 256 /* power of two, larger than the visible range and the longest detour of exits.c */

typedef struct { float curve, grade; } Seg; /* rad per metre, metres per metre */

typedef struct {
    Seg seg[ROAD_RING];
    int next;       /* index of the next segment to generate */
    u32 rng;
    float curve, grade, target_curve, target_grade;
    int left;       /* segments left in the current section */
    float stretch;  /* 1, more at very high speed: longer and softer bends and slopes. Set by the game */
    int calm_from, calm_to; /* made straight and flat: see road_calm */
} Road;

void road_init(Road *r, u32 seed);
void road_ensure(Road *r, int upto);
void road_calm(Road *r, int from, int to); /* no bend and no slope there; to be asked before that part exists */
static inline const Seg *road_seg(const Road *r, int i) { return &r->seg[i & (ROAD_RING - 1)]; }

u32 rng_next(u32 *s);
float rng_float(u32 *s);            /* 0..1 */
int rng_int(u32 *s, int n);         /* 0..n-1 */
u32 hash_u32(u32 x);
#endif
