/* Is there always a way through the traffic? For runs of every length, and so of every speed, this goes through all the
 * ways to drive at once (where across the road, on the ground or at some height of a jump, flat or not) and keeps those
 * that touch nothing. The car is a slow one of the garage and never needs a ramp, a roof, a bonus or a scrape.
 * Usage: test_ways [K N]   share K (0 to N-1) of the runs */
#include "../src/core/game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SECONDS 60
#define TICK 2                          /* game steps in one step of the search */
#define TICKS (SECONDS * 60 / TICK)
#define DT (STEP * TICK)
#define CELL 0.15f
#define CELLS (LANES == 4 ? 93 : 69)     /* -6.9 .. 6.9 (three lanes: -5.1 .. 5.1): no slipping past along the rail */
#define SIDE_V (10.5f * 0.89f * 0.93f)  /* sideways speed of a car with 2 bars out of 5, a little less for starting to turn */
#define HOP (JUMP_V * 0.95f)
#define AIR 25                          /* steps of a jump */
#define MODES (AIR + 1)                 /* 0 on the ground */

static Game g;
typedef struct { Obstacle o; } Seen;
static Seen seen[20000];
static int n_seen;
static Seen works[4000]; /* road works, which stand still: s is where they were at the time from_s */
static int n_works;
static float at_t[TICKS], at_time[TICKS], push[TICKS];
static u8 full[TICKS][MODES][CELLS];

static int along(const void *a, const void *b) { float d = ((const Seen *)a)->o.s - ((const Seen *)b)->o.s; return d < 0 ? -1 : d > 0; }
static bool hit(const Obstacle *o, float time, float t, float x, int mode) {
    const Shape *k = obstacle_shape(o);
    if (fabsf(o->s - t) >= k->hl + PLAYER_HL + 0.3f) return false;
    float dx = fabsf(x - obstacle_x(o, time)), a = (float)mode * DT, y = mode ? HOP * a - GRAVITY / 2 * a * a : 0;
    if (dx >= k->hw + PLAYER_HW + 0.05f) return false;
    if (o->type == OB_PICKUP) return mode || dx > 1.35f;          /* flat, between its wheels */
    if (o->kind == K_LOG && y + PLAYER_FLAT_H <= LOG_CLEAR) return false; /* flat under the trunk */
    if (o->type == OB_SEDAN) return y < k->top - 0.35f;
    return true;
}
/* the ground covered by one run from `start` seconds on; returns how long a way exists, and the lanes open on average */
static float search(u32 seed, float start, bool wall, float *lanes, float *kmh) {
    memset(&g, 0, sizeof g);
    game_start(&g, seed, false);
    g.time = start; g.next_letter = 1e9f; g.next_power = 1e9f;
    g.show.next = start + 5; g.show.last = seed & 1 ? SH_RIVAL : SH_NONE; /* the boss or the gang early in the run: see shows.h */
    n_seen = n_works = 0;
    static Obstacle was[MAX_OB];
    static int at[MAX_OB];
    memset(was, 0, sizeof was);
    for (int i = 0; i < TICKS; i++) {
        push[i] = 0;
        for (int k = 0; k < TICK; k++) { /* flies above it all, so that nothing is touched */
            Input in = { 0 };
            if (seed % 3 == 0) { if (!g.block) g.block = 1; g.police = g.chase_len = 9; } /* one run in three: one road block after another */
            g.exit.next = 1e9f; g.y = 40; g.vy = 1; g.x = 0; g.grounded = false; /* the exits: see test_core.c */
            game_step(&g, &in);
            const Seg *sg = road_seg(&g.road, (int)(g.dist / SEG_LEN));
            float v = fminf(g.speed, SPEED_TAMED);
            push[i] += -sg->curve * v * v * 0.16f / TICK;
        }
        at_t[i] = g.t; at_time[i] = g.time;
        for (int k = 0; k < MAX_OB; k++) {
            if (g.ob[k].type && obstacle_still(&g.ob[k])) {
                if ((!obstacle_still(&was[k]) || !was[k].type || fabsf(was[k].s - g.ob[k].s) > 5 || was[k].x != g.ob[k].x) && n_works < 4000) {
                    works[n_works].o = g.ob[k];
                    works[n_works++].o.from_s = g.time;
                }
                was[k] = g.ob[k];
                continue;
            }
            if (g.ob[k].type && (was[k].type != g.ob[k].type || was[k].s != g.ob[k].s) && n_seen < 20000) seen[at[k] = n_seen++].o = g.ob[k];
            else if (g.ob[k].type && (g.ob[k].kind == K_TAXI || g.ob[k].signals)) seen[at[k]].o = g.ob[k]; /* the lane it takes, or when it starts, is known later */
            was[k] = g.ob[k];
        }
    }
    *kmh = g.speed * 3.6f;
    for (int l = 0; wall && l < LANES; l++) seen[n_seen++].o = (Obstacle){ .type = OB_TRUCK, .s = at_t[TICKS / 2], .x = lane_x(l) };
    qsort(seen, (size_t)n_seen, sizeof *seen, along);
    memset(full, 0, sizeof full);
    memset(full[0][0], 1, CELLS);
    int first = 0, last = TICKS - 1;
    for (int i = 0; i < TICKS; i++) {
        if (i) {
            int r = (int)((SIDE_V + push[i]) * DT / CELL + 0.5f), l = (int)((SIDE_V - push[i]) * DT / CELL + 0.5f); /* 0.15 m cells: 2 a step */
            if (r < 0) r = 0;
            if (l < 0) l = 0;
            for (int m = 0; m < MODES; m++)
                for (int c = 0; c < CELLS; c++) {
                    if (!full[i - 1][m][c]) continue;
                    int to = m == 0 ? 0 : m == AIR ? 0 : m + 1;
                    for (int d = -l; d <= r; d++) {
                        if (c + d < 0 || c + d >= CELLS) continue;
                        full[i][to][c + d] = 1;
                        if (!m) full[i][1][c + d] = 1; /* takes off */
                    }
                }
        }
        while (first < n_seen && seen[first].o.s < at_t[i] - 60) first++;
        for (int k = first; k < n_seen; k++) {
            const Obstacle *o = &seen[k].o;
            if (fabsf(o->s - at_t[i]) > 12) continue;
            for (int m = 0; m < MODES; m++) for (int c = 0; c < CELLS; c++)
                if (full[i][m][c] && hit(o, at_time[i], at_t[i], ((float)c - CELLS / 2) * CELL, m)) full[i][m][c] = 0;
        }
        for (int k = 0; k < n_works; k++) {
            Obstacle o = works[k].o;
            o.s -= TRAFFIC_SPEED * (at_time[i] - o.from_s);
            if (at_time[i] < o.from_s || fabsf(o.s - at_t[i]) > 12) continue;
            for (int m = 0; m < MODES; m++) for (int c = 0; c < CELLS; c++)
                if (full[i][m][c] && hit(&o, at_time[i], at_t[i], ((float)c - CELLS / 2) * CELL, m)) full[i][m][c] = 0;
        }
        bool any = false;
        for (int m = 0; m < MODES && !any; m++) any = memchr(full[i][m], 1, CELLS) != NULL;
        if (!any) { last = i; break; }
    }
    /* lanes that can be reached, on average (without asking whether they lead somewhere) */
    double sum = 0;
    for (int i = 0; i < last; i++)
        for (int l = 0; l < LANES; l++) {
            int c = (int)lroundf(lane_x(l) / CELL) + CELLS / 2;
            bool ok = false;
            for (int m = 0; m < MODES; m++) ok |= full[i][m][c];
            sum += ok;
        }
    *lanes = last ? (float)(sum / last) : 0;
    return last == TICKS - 1 ? SECONDS : (float)last * DT;
}

int main(int argc, char **argv) {
    static const float START[] = { 0, 60, 180, 600, 1200, 1800, 3600 };
    const int share = argc > 2 ? atoi(argv[1]) : 0, shares = argc > 2 ? atoi(argv[2]) : 1, RUNS = 24;
    int fails = 0;
    { float l, v, t = search(5, 60, true, &l, &v); if (fabsf(t - SECONDS / 2) > 1) { fails++; printf("FAIL a wall of trucks must stop the search, %.1f s\n", t); } }
    for (int k = 0; k < (int)(sizeof START / sizeof *START); k++) {
        float open = 0, kmh = 0;
        int n = 0, shut = 0;
        for (int s = 1 + share; s <= RUNS; s += shares, n++) {
            float l, t = search((u32)s * 7919u + (u32)k, START[k], false, &l, &kmh);
            open += l;
            if (t < SECONDS) {
                shut++; printf("FAIL seed %d, from %.0f s: no way after %.1f s, special %d\n", s, START[k], t, g.last_special);
                int i = (int)(t / DT);
                for (int q = 0; getenv("WAYS") && q < n_seen; q++) if (fabsf(seen[q].o.s - at_t[i]) < (g.speed - 10) * 1.6f)
                    printf("   %+.2f s  lane %.1f  type %d kind %d\n", (seen[q].o.s - at_t[i]) / (g.speed - 10), obstacle_x(&seen[q].o, at_time[i]) / LANE_W + (LANES - 1) * 0.5f, seen[q].o.type, seen[q].o.kind);
                for (int q = 0; getenv("WAYS") && q < n_works; q++) { float z = works[q].o.s - TRAFFIC_SPEED * (at_time[i] - works[q].o.from_s) - at_t[i]; if (fabsf(z) < g.speed * 1.6f) printf("   works %+.2f s  lane %.1f  kind %d\n", z / g.speed, works[q].o.x / LANE_W + (LANES - 1) * 0.5f, works[q].o.kind); }
            }
        }
        printf("after %4.0f s of driving, %3.0f km/h: %d runs of %d s, %d without a way, %.1f lanes of %d within reach\n", START[k], kmh, n, SECONDS, shut, open / (float)n, LANES);
        fails += shut;
    }
    printf(fails ? "%d FAILED\n" : "ALWAYS A WAY\n", fails);
    return fails != 0;
}
