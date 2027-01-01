/* Simple driver for the title screen demo and the automated tests: it imagines a few ways to go
 * (stay or change lane, now or a little later) over the next seconds and picks the cheapest. */
#include "game.h"
#include <math.h>
#include <string.h>

#define PLAN_DT 0.05f
#define PLAN_STEPS 46

typedef struct { float s, x, hl, hw, top; int type; const Obstacle *o; float rel; /* closing speed */ } Near;

static float plan_cost(const Game *g, const Near *near, int n, float target, float delay) {
    float turn = car_turn(g->car), start = lane_x(lane_at(g->x)), x = g->x, vx = g->vx, cost = 0, air = 0;
    bool roof = g->y > TRUCK_H - 0.6f, attic = g->y > BOSS_DECK_H - 0.6f;
    for (int k = 1; k <= PLAN_STEPS; k++) {
        float t = (float)k * PLAN_DT, d = (t <= delay ? start : target) - x;
        float steer = d > 1 ? 1 : d < -1 ? -1 : d;
        vx += (steer * 10.5f * turn - vx) * 11.0f * turn * PLAN_DT * 0.75f;
        x += vx * PLAN_DT;
        bool carried = false, solid = false, busy = false;
        for (int i = 0; i < n; i++) {
            const Near *o = &near[i];
            float dz = o->s - o->rel * t, dx = fabsf(obstacle_x(o->o, g->time + t) - x);
            if (dx > o->hw + PLAYER_HW + 0.12f || fabsf(dz) > o->hl + PLAYER_HL + 0.8f) continue;
            const float base = obstacle_shape(o->o)->base;
            if (base > 0) { /* on the roof of the boss: seen only from up there */
                if (!roof || attic) carried |= attic && o->type == OB_TRUCK;
                else if (o->type == OB_RAMP && dx < 1 && dz > o->hl - 2) cost -= 0.1f;
                else if (o->type == OB_SEDAN) busy = true;
                else solid = true;
                continue;
            }
            if (o->type == OB_TRUCK) { if (!roof) solid = true; else if (o->top > TRUCK_H - 0.1f) carried = true; }
            else if (o->type == OB_RAMP) {
                if (!roof && dx < 0.9f && dz > o->hl - 2) return cost - 2; /* take off */
                solid |= !roof;
            }
            else if (!roof || t > 1.2f) { if (dx > 1.0f && fabsf(vx) > 1.5f && o->o->kind != K_LOG) solid = true; else busy = true; }
        }
        if (solid) return cost + 100 - 25 * t;
        if (busy) cost += 0.25f;
        if (roof && !carried) {
            if (t < 1.3f) cost += 0.6f;
            air += PLAN_DT;
            if (air > 0.8f) roof = false; /* back on the ground by then */
        } else air = 0;
    }
    return cost;
}

#ifdef CR_TURBO_KEY
/* when to launch the turbo: to pass the rival, where there are many coins, or before another one comes */
static bool bot_turbo(const Game *g) {
    if (!g->stock || g->turbo > 0) return false;
    const Show *w = &g->show;
    if (w->kind == SH_RIVAL && w->left > 0) return w->left < 15 || (w->gap > 0 && w->gap < 30);
    float reach = game_velocity(g) * TURBO_SPEED * 2.5f;
    int coins = 0;
    for (int i = 0; i < MAX_COIN; i++) coins += g->coin[i].on && !g->coin[i].side && g->coin[i].s > g->t && g->coin[i].s < g->t + reach;
    for (int i = 0; i < MAX_POWER; i++) if (g->power[i].type == PW_TURBO && g->power[i].s > g->t && g->power[i].s < g->t + reach) return true;
    return coins >= 12 || g->time - g->stock_at > 15;
}
#endif
void bot_drive(const Game *g, Input *in) {
    memset(in, 0, sizeof *in);
#ifdef CR_TURBO_KEY
    in->turbo = bot_turbo(g);
#endif
    float side;
    if (exit_bot(g, &side, &in->jump)) {
        in->steer = fmaxf(-1, fminf(1, side - g->x));
        return;
    }
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 8);
    Near near[MAX_OB];
    int n = 0;
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        float dz = o->s - g->t;
        if (!o->type || o->fly > 0 || dz < -12 || dz > fminf(rel * 2.6f + 12, SPAWN_AHEAD - 9)) continue; /* no farther than a player sees */
        const Shape *k = obstacle_shape(o);
        near[n++] = (Near){ dz, o->x, k->hl, k->hw, k->top, o->type, o, rel + (obstacle_still(o) ? TRAFFIC_SPEED : 0) };
    }
    float best = 1e9f, aim = 0;
    for (int l = 0; l < LANES; l++)
        for (int w = 0; w < 4; w++) {
            float lx = lane_x(l), c = plan_cost(g, near, n, lx, 0.2f * (float)w);
            c += fabsf(lx - g->x) * 0.25f + (l == 0 || l == LANES - 1 ? 0.3f : 0) + 0.05f * (float)w;
            for (int i = 0; i < MAX_COIN; i++) {
                const Coin *q = &g->coin[i];
                float dz = q->s - g->t;
                if (q->on && !q->side && dz > 0 && dz < rel * 1.6f && fabsf(q->x - lx) < 1 && fabsf(q->y - g->y) < 2) c -= 0.25f;
            }
            for (int i = 0; i < MAX_POWER; i++) {
                float dz = g->power[i].s - g->t;
                if (g->power[i].type && dz > 0 && dz < rel * 1.6f && fabsf(g->power[i].x - lx) < 1) c -= 4;
            }
            if (c < best) { best = c; aim = w ? lane_x(lane_at(g->x)) : lx; }
        }
    float dx = aim - g->x;
    in->steer = dx > 1 ? 1 : dx < -1 ? -1 : dx;
    float support_end = -1;
    for (int i = 0; i < n; i++) {
        const Near *o = &near[i];
        if (fabsf(o->x - g->x) > fmaxf(1.9f, o->hw + 0.7f) && o->o->kind != K_LOG) continue;
        float rear = o->s - o->hl - PLAYER_HL, front = o->s + o->hl;
        if (obstacle_shape(o->o)->base > 0) {
            if (o->type == OB_SEDAN && g->grounded && g->y > TRUCK_H - 0.2f && g->y < TRUCK_H + 0.3f && rear > -1 && rear < o->rel * 0.17f + 0.6f) in->jump = true;
            continue;
        }
        if (o->o->kind == K_LOG && o->o->color & 1) { /* one trunk in two from below */
            if (rear < o->rel * 0.30f && front > -3 && g->y < 1.5f) in->duck = true;
            continue;
        }
        if (o->type == OB_SEDAN && rear > -1 && rear < o->rel * (0.14f + (o->top - SEDAN_H) * 0.1f) + 0.6f && g->y < 1) in->jump = true;
        if (o->type == OB_PICKUP && rear < o->rel * 0.30f && front > -3 && g->y < 1.5f) in->duck = true;
        if (o->type == OB_TRUCK && g->y >= TRUCK_H - 0.1f && front > 0 && rear < 1.5f) support_end = fmaxf(support_end, front);
    }
    for (int k = 0; k < 3 && support_end > 0; k++) /* bumper to bumper trucks make one long roof */
        for (int i = 0; i < n; i++) {
            const Near *o = &near[i];
            if (o->type == OB_TRUCK && fabsf(o->x - g->x) < fmaxf(1.9f, o->hw + 0.7f) && o->s > support_end && o->s - o->hl < support_end + 2) support_end = o->s + o->hl;
        }
    if (g->grounded && support_end > 0 && support_end < rel * 0.06f + 1.0f) in->jump = true;
}
