/* Simple driver for the title screen demo and the automated tests. */
#include "game.h"
#include <math.h>
#include <string.h>

void bot_drive(const Game *g, Input *in) {
    memset(in, 0, sizeof *in);
    float rel = fmaxf(g->speed * g->speed_mul - TRAFFIC_SPEED, 8);
    float cost[3] = { 0, 0, 0 };
    for (int l = 0; l < 3; l++) {
        float lx = (float)(l - 1) * LANE_W;
        cost[l] = fabsf(lx - g->x) * 1.2f + (l == 1 ? 0 : 0.6f);
        for (int i = 0; i < MAX_OB; i++) {
            const Obstacle *o = &g->ob[i];
            if (!o->type || fabsf(o->x - lx) > 1.5f) continue;
            float hl = obstacle_half_len(o->type), dz = o->s - g->t;
            float rear = dz - hl, front = dz + hl;
            if (front < -3) continue;
            float t = rear / rel; /* seconds until contact */
            if (t > 2.6f) continue;
            if (o->type == OB_TRUCK && g->y < TRUCK_H - 0.5f && !(g->vy > -4 && g->y > 2.4f)) cost[l] += 60 - 12 * fmaxf(t, 0);
            else if (o->type == OB_RAMP) cost[l] += rear < 3 && !g->on_ramp && fabsf(g->x - lx) > 1.2f ? 80 : -4;
            else if (o->type == OB_SEDAN || o->type == OB_PICKUP)
                cost[l] += rear < 4 && fabsf(g->x - lx) > 1.4f ? 50 : 5;
        }
        for (int i = 0; i < MAX_COIN; i++) {
            const Coin *c = &g->coin[i];
            float dz = c->s - g->t;
            if (c->on && fabsf(c->x - lx) < 1 && dz > 0 && dz < rel * 1.6f && c->y < 3) cost[l] -= 0.5f;
        }
        /* a vehicle alongside in between blocks the way */
        for (int i = 0; i < MAX_OB; i++) {
            const Obstacle *o = &g->ob[i];
            float dz = o->s - g->t;
            if (!o->type || o->type == OB_RAMP || g->y > 2.6f) continue;
            if (fabsf(dz) < obstacle_half_len(o->type) + 2.5f && fabsf(o->x - g->x) > 1.3f &&
                (o->x - g->x) * (lx - g->x) > 0 && fabsf(lx - g->x) > 1.2f) cost[l] += 70;
        }
    }
    int best = 0;
    for (int l = 1; l < 3; l++) if (cost[l] < cost[best]) best = l;
    float dx = (float)(best - 1) * LANE_W - g->x;
    in->steer = dx > 1 ? 1 : dx < -1 ? -1 : dx;
    float support_end = -1;
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        if (!o->type || fabsf(o->x - g->x) > 1.9f) continue;
        float rear = o->s - g->t - obstacle_half_len(o->type) - PLAYER_HL;
        float front = o->s - g->t + obstacle_half_len(o->type);
        if (o->type == OB_SEDAN && rear > -1 && rear < rel * 0.14f + 0.6f && g->y < 1) in->jump = true;
        if (o->type == OB_PICKUP && rear < rel * 0.30f && front > -3) in->duck = true;
        if (o->type == OB_TRUCK && g->y >= TRUCK_H - 0.1f && front > 0 && rear < 1.5f) support_end = fmaxf(support_end, front);
    }
    if (g->grounded && support_end > 0 && support_end < rel * 0.06f + 1.0f) in->jump = true;
}
