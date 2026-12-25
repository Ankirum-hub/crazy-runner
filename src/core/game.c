#include "game.h"
#include <math.h>
#include <string.h>

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float approach(float v, float to, float d) { return v < to ? fminf(v + d, to) : fmaxf(v - d, to); }
static float lane_x(int l) { return (float)(l - 1) * LANE_W; }

float obstacle_half_len(int type) {
    return type == OB_SEDAN ? 2.0f : type == OB_PICKUP ? 2.45f : 6.0f;
}
static float obstacle_half_w(int type) { return type == OB_SEDAN ? 0.80f : 1.2f; }
float ramp_height(float local) { return 0.14f + (RAMP_H - 0.14f) * clampf((local + 6.0f) / 7.0f, 0, 1); }

/* ---- spawning ------------------------------------------------------------------ */
static void add_ob(Game *g, int type, float s, int lane) {
    for (int i = 0; i < MAX_OB; i++)
        if (!g->ob[i].type) {
            g->ob[i] = (Obstacle){ (u8)type, (u8)rng_int(&g->rng, 3), 0, s, lane_x(lane) };
            return;
        }
}
static void add_coin(Game *g, float s, float x, float y, int value) {
    for (int i = 0; i < MAX_COIN; i++)
        if (!g->coin[i].on) {
            g->coin[i] = (Coin){ true, (u8)value, s, x, y };
            return;
        }
}
static void coin_line(Game *g, float s, int n, float step, int lane, float y, int value) {
    for (int k = 0; k < n; k++) add_coin(g, s + step * (float)k, lane_x(lane), y, value);
}
/* The path of a well-timed jump over something centred on s. */
static void coin_arc(Game *g, float s, int lane, float rel) {
    float half = JUMP_V / GRAVITY;
    for (int k = -2; k <= 2; k++) {
        float t = (float)k * half * 0.42f;
        add_coin(g, s + t * rel, lane_x(lane), 0.6f + JUMP_V * JUMP_V / (2 * GRAVITY) - 0.5f * GRAVITY * t * t, 1);
    }
}

static float rel_speed(const Game *g) { return fmaxf(g->speed - TRAFFIC_SPEED, 12.0f); }

/* Every row leaves at least one lane without a truck, so it can always be cleared. */
static void spawn_row(Game *g) {
    float rel = rel_speed(g), s = g->next_row;
    float hard = clampf(g->time / 90.0f, 0, 1), len = 0;
    int open = rng_int(&g->rng, 3), a = (open + 1) % 3, b = (open + 2) % 3;
    float p = rng_float(&g->rng);

    if (g->time < 4 && !g->demo) p = p * 0.3f; /* gentle first rows */
    if (p < 0.18f) { /* one car to jump */
        add_ob(g, OB_SEDAN, s, open);
        coin_arc(g, s, open, rel);
        if (rng_float(&g->rng) < 0.3f + 0.5f * hard) add_ob(g, OB_SEDAN, s, a);
    } else if (p < 0.34f) { /* one truck, coins beside it */
        add_ob(g, OB_TRUCK, s + 6, a);
        coin_line(g, s, 6, 3.2f, open, 0.6f, 1);
        len = 12;
    } else if (p < 0.52f) { /* pickup tunnel */
        add_ob(g, OB_PICKUP, s, open);
        coin_line(g, s - 6, 5, 3.0f, open, 0.35f, 1);
        if (rng_float(&g->rng) < 0.35f + 0.5f * hard) add_ob(g, OB_TRUCK, s + 6, b);
        len = 6;
    } else if (p < 0.76f) { /* wall: two trucks and a way through */
        add_ob(g, OB_TRUCK, s + 6, a);
        if (rng_float(&g->rng) < 0.45f + 0.5f * hard) add_ob(g, OB_TRUCK, s + 6 + 5 * rng_float(&g->rng), b);
        float q = rng_float(&g->rng);
        if (q < 0.30f * hard + 0.15f) { add_ob(g, OB_SEDAN, s + 6, open); coin_arc(g, s + 6, open, rel); }
        else if (q < 0.60f * hard + 0.25f) { add_ob(g, OB_PICKUP, s + 6, open); coin_line(g, s, 4, 3.0f, open, 0.35f, 1); }
        else coin_line(g, s, 5, 3.2f, open, 0.6f, 1);
        len = 16;
    } else { /* ramp truck, then roof-to-roof groups: risky, pays double */
        int lane = a, groups = 2 + rng_int(&g->rng, 2);
        int per = (int)ceilf(rel * 0.75f / 12.6f);
        add_ob(g, OB_RAMP, s + 6, lane);
        coin_line(g, s - 9, 3, 3.0f, lane, 0.6f, 1);
        float rear = s + 7 + rel * 0.55f; /* reached 0.55 s after take-off */
        if (rear < s + 13) rear = s + 13;
        for (int k = 0; k < groups; k++) {
            for (int n = 0; n < per; n++) {
                float c = rear + 6 + 12.6f * (float)n;
                add_ob(g, OB_TRUCK, c, lane);
                coin_line(g, c - 3, 3, 3.0f, lane, TRUCK_H + 0.6f, 2);
            }
            /* something to do on the ground lane as well */
            float mid = rear + 6.3f * (float)per;
            if (rng_float(&g->rng) < 0.4f + 0.4f * hard)
                add_ob(g, rng_int(&g->rng, 2) ? OB_SEDAN : OB_PICKUP, mid, k & 1 ? open : b);
            rear += 12.6f * (float)per + rel * 0.48f;
        }
        len = rear - s;
    }
    g->last_open = open;
    g->next_row = s + len + rel * (1.55f - 0.50f * hard);
}

/* ---- life cycle ----------------------------------------------------------------- */
void game_start(Game *g, u32 seed, bool demo) {
    int best = g->best;
    memset(g, 0, sizeof *g);
    g->best = best;
    g->rng = seed ? seed : 1;
    g->state = demo ? ST_TITLE : ST_PLAY;
    g->demo = demo;
    g->speed = SPEED_START;
    g->speed_mul = 1;
    g->grounded = true;
    g->next_row = 70;
    g->last_open = 1;
    road_init(&g->road, seed);
    road_ensure(&g->road, 60);
}
void game_init(Game *g, u32 seed, int best) {
    memset(g, 0, sizeof *g);
    g->best = best;
    game_start(g, seed, true);
}

static void sparks(Game *g, float x, float y, float z, int n, Rgb c) {
    for (int k = 0; k < n; k++) {
        Spark *p = &g->spark[g->spark_next++ % MAX_SPARK];
        *p = (Spark){ x, y, z, (rng_float(&g->rng) - 0.5f) * 7, 1.5f + rng_float(&g->rng) * 5,
                      -rng_float(&g->rng) * 9, 0.35f + rng_float(&g->rng) * 0.35f, c };
    }
}

static void finish(Game *g, EndReason why) {
    g->state = ST_DEAD;
    g->state_time = 0;
    g->end = why;
    g->shake = 1;
    g->events |= why == END_CRASH ? EV_CRASH : EV_BUSTED;
    if (why == END_CRASH) {
        g->vy = 8; g->grounded = false;
        sparks(g, g->x, g->y + 0.6f, 2, 20, (Rgb){ 255, 212, 48 });
    }
    if (!g->demo && g->score > g->best) { g->best = g->score; g->new_best = true; }
}

static void scrape(Game *g, float side) {
    g->vx = -side * 4.5f;
    if (g->invuln > 0) return;
    sparks(g, g->x + side * 0.9f, g->y + 0.5f, 0.5f, 14, (Rgb){ 255, 170, 40 });
    g->events |= EV_SCRAPE;
    g->shake = 0.6f;
    if (g->police > 0) { finish(g, END_BUSTED); return; }
    g->police = POLICE_TIME;
    g->invuln = 0.9f;
    g->speed_mul = 0.84f;
}

/* ---- collisions ------------------------------------------------------------------ */
static void collide(Game *g, float moved) {
    float support = 0;
    bool on_ramp = false, under = false;
    for (int i = 0; i < MAX_OB && g->state != ST_DEAD; i++) {
        Obstacle *o = &g->ob[i];
        if (!o->type) continue;
        float dz = o->s - g->t, reach = obstacle_half_len(o->type) + PLAYER_HL;
        if (fabsf(dz) >= reach) continue;
        float dx = g->x - o->x, wide = obstacle_half_w(o->type) + PLAYER_HW;
        if (fabsf(dx) >= wide) continue;
        bool entered = fabsf(dz + moved) >= reach; /* was still ahead one step ago */
        float height = g->flat > 0.6f ? PLAYER_FLAT_H : PLAYER_H;

        if (o->type == OB_PICKUP) {
            if (g->y + height <= PICKUP_CLEAR && fabsf(dx) < 1.45f) {
                under = true;
                g->x += (o->x - g->x) * 0.25f; /* funnel between the wheels */
                continue;
            }
            if (g->y >= PICKUP_H - 0.4f) { support = fmaxf(support, PICKUP_H); continue; }
        } else {
            float top = o->type == OB_SEDAN ? SEDAN_H : o->type == OB_TRUCK ? TRUCK_H : ramp_height(-dz + 1.2f);
            float slack = o->type == OB_RAMP ? 0.75f : 0.40f;
            if (g->y >= top - slack) {
                if (o->type == OB_SEDAN) {
                    if (g->vy <= 0 && g->y <= top + 0.05f) { /* bounce off the roof */
                        g->vy = 8.2f; g->y = top; g->grounded = false;
                        if (!o->bumped) { g->bonus += 50; o->bumped = 1; }
                        g->events |= EV_STOMP;
                    }
                } else {
                    support = fmaxf(support, top);
                    if (o->type == OB_RAMP) on_ramp = true;
                }
                continue;
            }
        }
        if (g->invuln > 0 && !entered) { /* still leaning on the same vehicle */
            g->x = o->x + (dx < 0 ? -wide : wide);
            continue;
        }
        float overlap = wide - fabsf(dx);
        if (overlap < (entered ? 0.50f : 0.90f)) {
            g->x = o->x + (dx < 0 ? -wide : wide);
            scrape(g, dx < 0 ? 1.0f : -1.0f);
        } else {
            finish(g, END_CRASH);
        }
    }
    g->support = support;
    g->under = under;
    if (g->on_ramp && !on_ramp && g->grounded) { /* off the top: launch */
        g->vy = RAMP_LAUNCH_V;
        g->grounded = false;
        g->events |= EV_LAUNCH;
    }
    g->on_ramp = on_ramp && g->grounded;
    /* the launch happens at the lip, not at the end of the flat deck */
    if (g->on_ramp && support >= RAMP_H - 0.001f) {
        g->y = RAMP_H;
        g->vy = RAMP_LAUNCH_V;
        g->grounded = g->on_ramp = false;
        g->events |= EV_LAUNCH;
    }
}

static void step_play(Game *g, const Input *in) {
    float dt = STEP;
    g->time += dt;
    g->speed = SPEED_START + (SPEED_MAX - SPEED_START) * (1 - expf(-g->time / 110.0f));
    g->speed_mul = approach(g->speed_mul, 1, dt * 0.12f);
    float v = g->speed * g->speed_mul, moved = (v - TRAFFIC_SPEED) * dt;
    g->dist += v * dt;
    g->t += moved;
    road_ensure(&g->road, (int)(g->dist / SEG_LEN) + 60);

    /* steering: free, with a push towards the outside of bends */
    const Seg *sg = road_seg(&g->road, (int)(g->dist / SEG_LEN));
    float grip = g->grounded ? 1.0f : 0.55f, target = in->steer * 10.5f;
    g->vx += (target - g->vx) * clampf(11.0f * grip * dt, 0, 1);
    g->heading += sg->curve * v * dt;
    float push = g->grounded ? -sg->curve * v * v * 0.16f : 0;
    g->x += (g->vx + push) * dt;
    if (fabsf(g->x) > ROAD_HALF) {
        if (fabsf(g->vx) > 5 && g->grounded) sparks(g, g->x, g->y + 0.4f, 0, 2, (Rgb){ 255, 220, 120 });
        g->x = clampf(g->x, -ROAD_HALF, ROAD_HALF);
        g->vx = 0;
    }

    /* flatten: spring, so it squashes and wobbles back */
    if (in->duck) g->duck_time = fmaxf(g->duck_time, 0.30f);
    else g->duck_time -= dt;
    bool want_flat = in->duck || g->duck_time > 0 || g->under;
    if (want_flat && g->flat < 0.05f) g->events |= EV_FLAT;
    float k = want_flat ? 900.0f : 420.0f, damp = want_flat ? 46.0f : 15.0f;
    g->flat_v += ((want_flat ? 1.0f : 0.0f) - g->flat) * k * dt - g->flat_v * damp * dt;
    g->flat += g->flat_v * dt;

    /* jump and gravity */
    g->jump_buffer = in->jump ? 0.12f : g->jump_buffer - dt;
    if (g->jump_buffer > 0 && g->grounded && !g->under) {
        g->vy = JUMP_V; g->grounded = g->on_ramp = false; g->jump_buffer = 0; g->duck_time = 0;
        g->events |= EV_JUMP;
    }
    if (!g->grounded) {
        g->vy -= (in->duck ? GRAVITY * 2.6f : GRAVITY) * dt;
        g->y += g->vy * dt;
    }
    if (g->invuln > 0) g->invuln -= dt;
    collide(g, moved);
    if (g->state == ST_DEAD) return;
    if (g->grounded) {
        if (g->support < g->y - 0.35f) { g->grounded = false; g->vy = 0; } /* drove off a roof */
        else g->y = g->support;
    } else if (g->vy <= 0 && g->y <= g->support) {
        if (g->vy < -7) { g->flat_v += 7; g->events |= EV_LAND; }
        g->y = g->support; g->vy = 0; g->grounded = true;
    }

    /* coins */
    float mid = g->y + (g->flat > 0.6f ? 0.3f : 0.6f);
    for (int i = 0; i < MAX_COIN; i++) {
        Coin *c = &g->coin[i];
        if (!c->on) continue;
        float dz = c->s - g->t;
        if (dz < -12) c->on = false;
        else if (fabsf(dz) < 2.3f && fabsf(c->x - g->x) < 1.35f && fabsf(c->y - mid) < 1.15f) {
            c->on = false;
            g->coins += c->value;
            g->events |= EV_COIN;
            sparks(g, c->x, c->y, 1.5f, 2, (Rgb){ 255, 230, 90 });
        }
    }
    for (int i = 0; i < MAX_OB; i++)
        if (g->ob[i].type && g->ob[i].s - g->t < -22) g->ob[i].type = OB_NONE;
    while (g->next_row - g->t < SPAWN_AHEAD) spawn_row(g);

    if (g->police > 0) g->police -= dt;
    g->score = (int)g->dist + g->coins * 10 + g->bonus;
}

void game_step(Game *g, const Input *in) {
    Input bot;
    g->events = 0;
    g->state_time += STEP;
    switch (g->state) {
    case ST_TITLE:
        if (in->start || in->jump) { game_start(g, rng_next(&g->rng), false); return; }
        bot_drive(g, &bot);
        step_play(g, &bot);
        if (g->state == ST_DEAD) game_start(g, rng_next(&g->rng), true);
        g->events = 0; /* silent */
        break;
    case ST_PLAY:
        if (in->start) { g->state = ST_PAUSE; return; }
        step_play(g, in);
        break;
    case ST_PAUSE:
        if (in->start || in->jump) g->state = ST_PLAY;
        return;
    case ST_DEAD:
        if (g->state_time > 1.0f && (in->start || in->jump)) { game_start(g, rng_next(&g->rng), false); return; }
        g->speed_mul = approach(g->speed_mul, 0, STEP * (g->end == END_CRASH ? 1.6f : 0.9f));
        g->dist += g->speed * g->speed_mul * STEP;
        g->t += (g->speed * g->speed_mul - TRAFFIC_SPEED) * STEP;
        road_ensure(&g->road, (int)(g->dist / SEG_LEN) + 60);
        if (g->end == END_CRASH && !g->grounded) {
            g->vy -= GRAVITY * 0.7f * STEP;
            g->y += g->vy * STEP;
            g->spin += 9.0f * STEP;
            if (g->y <= 0) { g->y = 0; g->grounded = true; g->flat_v += 12; }
        }
        g->flat_v += -g->flat * 300 * STEP - g->flat_v * 9 * STEP;
        g->flat += g->flat_v * STEP;
        break;
    }
    /* cosmetics */
    bool chase = g->police > 0 || (g->state == ST_DEAD && g->end == END_BUSTED) || (!g->demo && g->time < 2.2f);
    g->police_near = approach(g->police_near, chase ? 1.0f : 0.0f, STEP * (chase ? 2.2f : 0.7f));
    float ty = g->state == ST_DEAD ? 0 : clampf(g->vx / 10.5f, -1, 1);
    g->yaw += (ty * 0.34f - g->yaw) * 0.18f;
    g->roll += (-ty * 0.10f - g->roll) * 0.15f;
    float tp = g->on_ramp ? 0.39f : g->grounded ? 0 : clampf(g->vy * 0.035f, -0.25f, 0.35f);
    g->pitch += (tp - g->pitch) * 0.22f;
    g->shake = approach(g->shake, 0, STEP * 1.8f);
    for (int i = 0; i < MAX_SPARK; i++) {
        Spark *p = &g->spark[i];
        if (p->life <= 0) continue;
        p->life -= STEP; p->vy -= 14 * STEP;
        p->x += p->vx * STEP; p->y += p->vy * STEP; p->z += p->vz * STEP;
    }
}
