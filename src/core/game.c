#include "game.h"
#include "places.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float approach(float v, float to, float d) { return v < to ? fminf(v + d, to) : fmaxf(v - d, to); }
int lane_at(float x) { return (int)clampf(roundf(x / LANE_W + (LANES - 1) * 0.5f), 0, LANES - 1); }

const Shape *obstacle_shape(const Obstacle *o) {
    static const Shape PLAIN[5] = { [OB_SEDAN] = { 2.0f, 0.80f, SEDAN_H }, [OB_TRUCK] = { 6.0f, 1.2f, TRUCK_H }, [OB_RAMP] = { 6.0f, 1.2f, RAMP_H }, [OB_PICKUP] = { 2.45f, 1.2f, PICKUP_H } };
    static const Shape KIND[K_COUNT] = {
        [K_POUET] = { 1.65f, 0.75f, 1.30f }, [K_ESTATE] = { 1.95f, 0.80f, 1.65f }, [K_BOSO] = { 2.2f, 0.80f, 1.40f }, [K_CRATE] = { 0.45f, 0.45f, 0.85f },
        [K_DEKO] = { 6.0f, 1.2f, TRUCK_H }, [K_CARGO] = { 6.0f, 1.2f, TRUCK_H }, [K_COACH] = { 7.5f, 1.2f, TRUCK_H }, [K_TANKER] = { 6.0f, 1.2f, TRUCK_H },
        [K_SWEET] = { 1.8f, 0.78f, 2.0f }, [K_RESCUE] = { 3.2f, 1.0f, 1.60f }, [K_LAND] = { 2.35f, 1.2f, 2.75f },
        [K_TAXI] = { 2.0f, 0.80f, SEDAN_H }, [K_FARM] = { 2.1f, 1.2f, 2.9f }, [K_LOGS] = { 6.0f, 1.2f, TRUCK_H }, [K_LOG] = { LOG_R, 20.0f, LOG_CLEAR + 2 * LOG_R },
        [K_WORKS] = { 2.95f, 1.2f, 3.0f }, [K_TRENCH] = { 2.3f, 1.2f, 0.80f }, [K_PIPE] = { 0.9f, 1.2f, 2.68f },
        [K_BIKE] = { 1.1f, 0.42f, 1.30f }, [K_LANTERN] = { 0.5f, 1.35f, TRUCK_H + 1.0f, TRUCK_H }, [K_BOSS_BOX] = { 8.0f, 2.9f, TRUCK_H }, [K_BOSS_CAB] = { 8.0f, 2.9f, TRUCK_H },
        [K_BOSS_DECK] = { 8.0f, 1.3f, BOSS_DECK_H, TRUCK_H }, [K_BOSS_RAMP] = { 7.0f, 2.9f, RAMP_H }, [K_BOSS_STEP] = { 5.0f, 1.3f, BOSS_DECK_H - 0.2f, TRUCK_H },
        [K_BLOCK_CAR] = { 0.85f, 1.6f, 1.30f }, [K_BLOCK_BUS] = { 3.2f, 1.2f, 3.0f }, [K_BAR] = { 0.15f, 1.45f, 1.10f } };
    return o->kind ? &KIND[o->kind] : &PLAIN[o->type];
}
/* the ramp reaches its full height one metre past the middle of the truck */
float ramp_height(const Shape *k, float local) { return k->base + 0.14f + (k->top - k->base - 0.14f) * clampf((local + k->hl) / (k->hl + 1), 0, 1); }
float obstacle_x(const Obstacle *o, float time) {
    if (o->signals && o->fly <= 0) {
        float t = clampf((time - o->turn_at) / SIGNAL_TURN, 0, 1);
        return o->from_x + (o->to_x - o->from_x) * t * t * (3 - 2 * t);
    }
    if (o->kind == K_TAXI && o->fly <= 0 && o->turn_at > 0) {
        float t = clampf((time - o->turn_at) / TAXI_TURN, 0, 1);
        return o->from_x + (o->to_x - o->from_x) * t * t * (3 - 2 * t);
    }
    if (o->kind == K_BIKE && o->fly <= 0) return o->from_x + GANG_SWING * sinf(time * 1.9f - o->from_s);
    return o->kind == K_BOSO && o->fly <= 0 ? o->from_x + 0.5f * LANE_W * sinf(time * 1.9f + (float)o->color) : o->x;
}

static int line_begin(Game *g);
/* ---- spawning ------------------------------------------------------------------ */
static Obstacle *add_kind(Game *g, int type, int kind, float s, float x) {
    static Obstacle none;
    for (int i = 0; i < MAX_OB; i++)
        if (!g->ob[i].type) {
            g->ob[i] = (Obstacle){ (u8)type, (u8)rng_int(&g->rng, 252), 0, s, x, 0, (u8)kind, 0, 0, 0, 0, .brake_at = 0 };
            return &g->ob[i];
        }
    return &none;
}
/* With three lanes the rows have one vehicle less: what would stand in the fourth is given the lane -1, and is not there. */
#if LANES < 4
#define ONLY_IF_LANE(l) if ((l) < 0) return
#else
#define ONLY_IF_LANE(l)
#endif
/* any vehicle of the type that takes the place of the plain one: never longer, never harder to pass */
static void add_ob(Game *g, int type, float s, int lane) {
    ONLY_IF_LANE(lane);
    static const u8 CARS_[10] = { K_POUET, K_POUET, K_ESTATE, K_ESTATE, K_TAXI, K_TAXI }, TRUCKS[10] = { K_DEKO, K_DEKO, K_CARGO, K_TANKER };
    static const u8 HIGH[10] = { K_LAND, K_LAND, K_LAND, K_LAND, K_FARM, K_FARM, K_FARM, K_FARM };
    int r = rng_int(&g->rng, 10);
    add_kind(g, type, type == OB_SEDAN ? CARS_[r] : type == OB_TRUCK ? TRUCKS[r] : type == OB_PICKUP ? HIGH[r] : K_PLAIN, s, lane_x(lane));
    if (type == OB_PICKUP && !g->first_high) g->first_high = s;
}
static void add_coin(Game *g, float s, float x, float y, int value) {
    for (int i = 0; i < MAX_COIN; i++)
        if (!g->coin[i].on) {
            g->coin[i] = (Coin){ true, (u8)value, s, x, y, false, false, 0, false };
            if (g->line_open) { g->coin[i].line = (u8)g->line_open; if (!g->line[g->line_open].coins++) g->line[g->line_open].from = s; }
            return;
        }
}
float coin_x(const Game *g, const Coin *c) {
    if (g->exit.state == EX_ON) return c->side ? c->x : 1e3f;
    return !c->side ? c->x : g->exit.state == EX_AHEAD ? c->x - EXIT_GAP : 1e3f;
}
static void coin_line(Game *g, float s, int n, float step, int lane, float y, int value) {
    ONLY_IF_LANE(lane);
    if (n >= 3) g->line_open = line_begin(g);
    for (int k = 0; k < n; k++) add_coin(g, s + step * (float)k, lane_x(lane), y, value);
    g->line_open = 0;
}
/* The path of a well-timed jump over something centred on s. */
static void coin_arc(Game *g, float s, int lane, float rel) {
    float v = JUMP_V, half = v / GRAVITY;
    g->line[g->line_open = line_begin(g)].jump = true;
    for (int k = -2; k <= 2; k++) {
        float t = (float)k * half * 0.42f;
        add_coin(g, s + t * rel, lane_x(lane), 0.6f + v * v / (2 * GRAVITY) - 0.5f * GRAVITY * t * t, 1);
    }
    g->line_open = 0;
}

/* At very high speed what stands SPAWN_AHEAD metres ahead is reached in less than 2.5 s. The rows then come less often,
 * so that there is still time to read one after the other. 1 below 370 km/h. */
static float breath(float rel) { return clampf(1 + (2.5f - SPAWN_AHEAD / rel) * 0.3f, 1, 1.6f); }
static float rel_speed(const Game *g) { return fmaxf(g->speed - TRAFFIC_SPEED, 12.0f); }

/* the lanes other than `open`, shuffled; the last of three does not exist on a road of three lanes */
static void other_lanes(Game *g, int open, int *o) {
    int n = 0;
    for (int l = 0; l < LANES; l++) if (l != open) o[n++] = l;
    for (int i = n - 1; i > 0; i--) { int j = rng_int(&g->rng, i + 1), t = o[i]; o[i] = o[j]; o[j] = t; }
#if LANES < 4
    o[LANES - 1] = -1;
#endif
}
static bool chance(Game *g, float p) { return rng_float(&g->rng) < p; }
/* something to jump over or to pass under, with the coins that show how */
static void add_low(Game *g, float s, int lane, float rel, int value) {
    ONLY_IF_LANE(lane);
    if (rng_int(&g->rng, 2)) { add_ob(g, OB_SEDAN, s, lane); coin_arc(g, s, lane, rel); }
    else { add_ob(g, OB_PICKUP, s, lane); coin_line(g, s - 5, 4, 3.0f, lane, 0.35f, value); }
}

#define CONVOY_MAX 36 /* trucks */
/* A ramp, then a road made of truck roofs. The runs alternate between the lane at one edge and the one beside it, and
 * overlap: change roof sideways, or jump the gap when the next run is straight ahead. The two other lanes never get a
 * truck of the convoy: the ground stays open, with a choice between them. With three lanes there is one, and fewer runs. */
static float spawn_convoy(Game *g, float s, float rel, float hard, int open) {
    int side = LANES - 1 - open, near = side ? side - 1 : 1, inner = LANES < 4 ? -1 : LANES - 1 - near, lane = side; /* starting next to the edge would trap cars there */
    int runs = LANES + rng_int(&g->rng, LANES - 1), per = (int)ceilf(rel * 0.95f / 12.6f);
    float end[LANES] = { 0 }, busy = s;
    if (per < 2) per = 2;
    if (runs * per > CONVOY_MAX) runs = CONVOY_MAX / per; /* the faster, the longer each run */
    add_ob(g, OB_RAMP, s + 6, lane);
    coin_line(g, s - 9, 3, 3.0f, lane, 0.6f, 1);
    end[lane] = s + 12;
    float rear = fmaxf(s + 7 + rel * 0.55f, s + 13); /* reached 0.55 s after take-off */
    for (int k = 0; k < runs; k++) {
        rear = fmaxf(rear, end[lane] + 1);
        float front = rear;
        for (int n = 0; n < per; n++) {
            bool coach = rng_int(&g->rng, 6) == 0;
            float hl = coach ? 7.5f : 6.0f, c = front + (n ? 0.6f : 0) + hl;
            if (coach) add_kind(g, OB_TRUCK, K_COACH, c, lane_x(lane)); else add_ob(g, OB_TRUCK, c, lane);
            coin_line(g, c - 2, 2, 4.0f, lane, TRUCK_H + 0.6f, 2);
            front = c + hl;
        }
        end[lane] = front;
        /* something to do on the ground lanes as well */
        float mid = (rear + front) * 0.5f;
        if (mid - busy > rel * 1.5f && chance(g, 0.6f + 0.35f * hard)) { /* time to land and get ready again */
            int way = rng_int(&g->rng, 2) || LANES < 4 ? open : inner, beside = way == open ? inner : open;
            add_low(g, mid, way, rel, 1);
            if (chance(g, 0.2f + 0.4f * hard)) add_ob(g, OB_TRUCK, mid + 3, beside);
            else if (chance(g, 0.5f)) coin_line(g, mid - 6, 5, 3.0f, beside, 0.6f, 1);
            g->last_open = way;
            busy = mid;
        }
        if (chance(g, 0.28f)) rear = front + rel * 0.46f;
        else {
            int to = lane == near ? side : near;
            rear = front - rel * 0.36f;
            for (int c = 1; c <= 2 && k + 1 < runs; c++) /* coins show the way across */
                add_coin(g, rear + 2 + rel * 0.09f * (float)c, lane_x(lane) + (lane_x(to) - lane_x(lane)) * (float)c / 3, TRUCK_H + 0.6f, 2);
            lane = to;
        }
    }
    return fmaxf(fmaxf(end[near], end[side]), busy + 6) + rel * 0.9f - s; /* room to land after the last roof */
}

/* A crate waits in the truck (nothing is drawn) and lands well before the player gets there. */
float crate_fall(const Game *g, const Obstacle *o) {
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12);
    float left = (o->s - g->t) / rel; /* seconds */
    return o->kind == K_LOG ? clampf((2.6f - left) / 1.1f, 0, 1) : clampf((1.9f - left) / 0.6f, 0, 1);
}

/* A taxi swerves into the next lane about two seconds ahead of the player, whatever the speed, and is settled again more than
 * a second before. It only takes a lane where it can be jumped: nothing just before it, nothing where the car lands. */
static bool taxi_room(const Game *g, const Obstacle *taxi, float to, float rel) {
    if (fabsf(to) > ROAD_HALF) return false;
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        if (!o->type || o == taxi || o->fly > 0) continue;
        const Shape *k = obstacle_shape(o);
        float ds = o->s - taxi->s, reach = k->hl + 2.0f, side = k->hw + 0.80f + 0.3f;
        if (ds < -reach - rel * 0.8f || ds > reach + rel * 1.05f) continue;
        if (o->kind == K_BOSO) side += 0.5f * LANE_W;
        float x = o->kind == K_BOSO ? o->from_x : o->x;
        if (fabsf(x - to) < side || (o->turn_at > 0 && fabsf(o->to_x - to) < side)) return false;
    }
    return true;
}
static void taxi_drive(Game *g, Obstacle *o) {
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12), left = (o->s - g->t) / rel;
    if (o->turn_at != 0 || left > 1.75f + 0.07f * (float)(o->color % 9)) return; /* never the same moment */
    o->turn_at = -1;
    if (left < 1.5f) return; /* the player has just become faster: too late */
    for (int k = 0; k < 2; k++) {
        float to = o->x + ((o->color >> 1 ^ k) & 1 ? LANE_W : -LANE_W);
        if (!taxi_room(g, o, to, rel)) continue;
        o->from_x = o->x; o->to_x = to; o->turn_at = g->time;
        return;
    }
}

/* A timber truck: each trunk it drops takes the whole road, to jump (coins above) or to pass under flat (coins below). */
static float row_timber(Game *g, float s, float rel, float hard, int truck) {
    int n = 1 + chance(g, 0.35f + 0.5f * hard) + chance(g, 0.5f * hard);
    float step = rel * 1.35f, rear = s + step * (float)n + 2; /* time to land and get ready again */
    for (int k = 0; k < n; k++) {
        float at = s + step * (float)k;
        Obstacle *o = add_kind(g, OB_SEDAN, K_LOG, at, 0);
        o->from_s = rear; o->from_x = lane_x(truck);
        int up = rng_int(&g->rng, LANES);
        coin_arc(g, at, up, rel);
        coin_line(g, at - 6, 5, 3.0f, (up + 1 + rng_int(&g->rng, LANES - 1)) % LANES, 0.35f, 1);
    }
    add_kind(g, OB_TRUCK, K_LOGS, rear + 6, lane_x(truck));
    return rear + 12 - s;
}
/* A rank of taxis, each one in a hurry. */
static float row_taxis(Game *g, float s, float rel, float hard, int open) {
    int n = 2 + chance(g, 0.3f + 0.6f * hard), lane = rng_int(&g->rng, LANES);
    for (int k = 0; k < n; k++) {
        add_kind(g, OB_SEDAN, K_TAXI, s + rel * 1.25f * (float)k, lane_x(lane));
        lane = (lane + 1 + rng_int(&g->rng, LANES - 1)) % LANES;
        coin_line(g, s + rel * (0.35f + 1.25f * (float)k), 5, 3.0f, k ? rng_int(&g->rng, LANES) : open, 0.6f, 1);
    }
    return 4 + rel * 1.25f * (float)(n - 1);
}
/* High vehicles nose to tail: stay flat all the way, the coins under them pay double. */
static float row_high(Game *g, float s, float rel, float hard, int open, int a, int b, int c) {
    int n = 3 + rng_int(&g->rng, 2);
    for (int k = 0; k < n; k++) {
        add_ob(g, OB_PICKUP, s + 6.4f * (float)k, a);
        coin_line(g, s - 1.5f + 6.4f * (float)k, 2, 3.0f, a, 0.35f, 2);
    }
    if (chance(g, 0.5f + 0.4f * hard)) add_ob(g, OB_TRUCK, s + 6, b);
    if (chance(g, 0.4f)) add_ob(g, OB_PICKUP, s + 12, c);
    if (chance(g, 0.6f * hard)) add_low(g, s + 4, open, rel, 1);
    else coin_line(g, s, 5, 3.2f, open, 0.6f, 1);
    return 6.4f * (float)n;
}

/* Rows built around one unusual vehicle. Same promise as spawn_row; returns the length. */
static float spawn_special(Game *g, float s, float rel, float hard, int open) {
    int o[LANES], a, b, c;
    other_lanes(g, open, o); a = o[0]; b = o[1]; c = o[2];
#if LANES < 4
    const int was = g->last_special;
#endif
    g->last_special = (g->last_special + rng_int(&g->rng, 6)) % 7 + 1; /* never the same twice in a row */
#if LANES < 4
    if (g->last_special == 1 && open == 1) g->last_special = was == 3 ? 6 : 3; /* no two lanes side by side for the ARROW */
#endif
    switch (g->last_special) {
    case 1: { /* a biker's ARROW swings between two lanes: jump it, or take one of the two others */
        int left = LANES < 4 ? (open == 0) : open == 0 ? 1 + rng_int(&g->rng, 2) : open == 1 ? 2 : open == 2 ? 0 : rng_int(&g->rng, 2), n = 1 + chance(g, 0.6f * hard);
        int free = LANES < 4 ? -1 : 6 - left - (left + 1) - open; /* the fourth lane */
        for (int k = 0; k < n; k++) {
            Obstacle *q = add_kind(g, OB_SEDAN, K_BOSO, s + rel * 1.1f * (float)k, 0);
            q->from_x = (lane_x(left) + lane_x(left + 1)) * 0.5f;
        }
        coin_line(g, s - 6, 5, 3.0f, open, 0.6f, 1);
        if (chance(g, 0.35f + 0.35f * hard)) add_low(g, s + 2, free, rel, 1);
        return 4 + rel * 1.1f * (float)(n - 1);
    }
    case 2: { /* tow truck: a springboard onto the roof of the truck ahead */
        float rear = s + 3.2f + 1.0f + rel * 0.38f;
        add_kind(g, OB_RAMP, K_RESCUE, s + 3.2f, lane_x(a));
        coin_line(g, s - 8, 3, 3.0f, a, 0.6f, 1);
        for (int k = 0; k < 2; k++) {
            add_ob(g, OB_TRUCK, rear + 6 + 12.6f * (float)k, a);
            coin_line(g, rear + 4 + 12.6f * (float)k, 2, 4.0f, a, TRUCK_H + 0.6f, 2);
        }
        if (chance(g, 0.3f + 0.4f * hard)) add_ob(g, OB_TRUCK, s + 6, b);
        if (chance(g, 0.4f + 0.3f * hard)) add_low(g, rear + 6, c, rel, 1);
        if (chance(g, 0.5f * hard)) add_ob(g, OB_SEDAN, rear + 12, open);
        else coin_line(g, rear, 5, 3.0f, open, 0.6f, 1);
        return rear + 24.6f + rel * 0.9f - s; /* room to land after the last roof */
    }
    case 3: /* sweet potato van: the coins it loses lead round it */
        a = open == 0 ? 1 : open == LANES - 1 ? open - 1 : open + (rng_int(&g->rng, 2) ? 1 : -1);
        do b = rng_int(&g->rng, LANES); while (b == a || b == open);
        add_kind(g, OB_TRUCK, K_SWEET, s + 2, lane_x(a));
        g->line_open = line_begin(g);
        for (int k = 0; k < 9; k++) {
            float t = clampf((float)(k - 2) / 5, 0, 1);
            add_coin(g, s - 26 + 3.2f * (float)k, lane_x(a) + (lane_x(open) - lane_x(a)) * t, 0.6f, 1 + (k & 1));
        }
        g->line_open = 0;
        if (chance(g, 0.6f)) add_ob(g, OB_TRUCK, s + 6, b);
        if (chance(g, 0.4f + 0.3f * hard)) add_low(g, s + 4, LANES < 4 ? -1 : 6 - a - b - open, rel, 1);
        return 12;
    case 5: return row_timber(g, s, rel, hard, a);
    case 6: return row_taxis(g, s, rel, hard, open);
    case 7: return row_high(g, s, rel, hard, open, a, b, c);
    default: { /* removal truck losing its load, one crate at a time */
        int n = 2 + rng_int(&g->rng, 2) + (hard > 0.6f);
        float step = rel * 0.8f, rear = s + step * (float)n + 2;
        for (int k = 0; k < n; k++) {
            Obstacle *q = add_kind(g, OB_SEDAN, K_CRATE, s + step * (float)k, lane_x(rng_int(&g->rng, LANES)));
            q->from_s = rear; q->from_x = lane_x(a);
        }
        add_kind(g, OB_TRUCK, K_CARGO, rear + 6, lane_x(a));
        if (chance(g, 0.3f + 0.4f * hard)) add_ob(g, OB_TRUCK, rear + 8, b);
        coin_line(g, rear, 5, 3.0f, open, 0.6f, 1);
        return rear + 12 - s;
    }
    }
}

#include "works.h"
static void sparks(Game *g, float x, float y, float z, int n, Rgb c);
#include "street.h"
#include "crash.h"
#ifdef CR_PASS_KEY
#include "pass.h"
#endif
#include "shows.h"

/* What happens in the free space before a row. The lanes between the way out of the last row and the way into this one
 * stay empty, so whoever comes from there can always reach it; the others may hold one or two more vehicles. */
static void spawn_between(Game *g, float s, float rel, float hard, int from, int to) {
    int lo = from < to ? from : to, hi = from < to ? to : from;
    if (from != to && chance(g, 0.5f)) { /* a trail of coins shows the way across */
        g->line_open = line_begin(g);
        for (int k = 0; k < 5; k++) add_coin(g, s - rel * (0.80f - 0.13f * (float)k), lane_x(from) + (lane_x(to) - lane_x(from)) * (float)k / 4, 0.6f, 1);
        g->line_open = 0;
    }
    int room = LANES - 1 - (hi - lo), n = chance(g, 0.60f + 0.30f * hard) + chance(g, 0.10f + 0.35f * hard), last = -1;
    if (g->time < 4) return;
    for (int k = 0; k < n && k < room; k++) {
        int lane;
        do lane = rng_int(&g->rng, LANES); while ((lane >= lo && lane <= hi) || lane == last);
        last = lane;
        float c = s - rel * 0.55f;
        bool bonus = false; /* never on one */
        for (int i = 0; i < MAX_POWER; i++) bonus |= g->power[i].type && fabsf(g->power[i].s - c) < 14 && fabsf(g->power[i].x - lane_x(lane)) < 1;
        if (!bonus) add_ob(g, rng_int(&g->rng, 3) ? OB_SEDAN : OB_PICKUP, c, lane);
    }
}

/* Every row leaves at least one lane without a truck, at most two lanes away from the way out of the last row, so it can
 * always be cleared. Most rows leave two or three ways through: a free one, and one to earn with a jump or a flat car. */
static void spawn_row(Game *g) {
    float rel = rel_speed(g), s = g->next_row;
    float hard = clampf(g->time / 90.0f, 0, 1), len = 0;
    int from = g->last_open, open = rng_int(&g->rng, LANES), o[LANES];
    int reach = SPAWN_AHEAD / rel < 1.7f ? 1 : 2; /* lanes to cross; fewer when there is little time to see it coming */
    if (abs(open - from) > reach) open = from + (open > from ? reach : -reach);
    float p = rng_float(&g->rng);

    if (g->block == 1 && g->police > 0 && sites_free(g) && !works_blocked(g, s, rel) && (len = spawn_block(g, s, rel, hard)) > 0) { g->next_row = s + len; return; }
    if (g->time >= g->next_toll && g->police <= 0 && sites_free(g) && !works_blocked(g, s, rel) && (len = spawn_toll(g, s, rel)) > 0) { g->next_row = s + len; return; }
    if (g->time >= g->next_works && !works_blocked(g, s, rel)) { g->next_row = s + spawn_works(g, s, rel, hard); return; }
    bool tight = exit_room(g, s) < rel * 5.5f; /* an exit comes: only what is soon behind */
    if ((len = spawn_show(g, s, rel, hard, from)) > 0) { g->next_row = s + len + rel * (1.42f - 0.42f * hard) * breath(rel); return; }
    if (g->time < 4 && !g->demo) p = p * 0.24f; /* gentle first rows */
    if (tight) p = p < 0.4f ? p * 0.32f : 0.42f + (p - 0.4f) * 0.6f;
    bool special = !tight && (g->time > 6 || g->demo) && chance(g, 0.34f);
    if (!special && p >= 0.79f && (rel * 0.95f / 12.6f > CONVOY_MAX / 3 || reach < 2)) p = 0.61f; /* too fast for a convoy: a wall */
    if (!special && p >= 0.79f) open = from < LANES / 2 ? 0 : LANES - 1; /* the convoy takes the other half of the road */
    other_lanes(g, open, o);
    spawn_between(g, s, rel, hard, from, open);
    g->last_open = open;
    if (special) len = spawn_special(g, s, rel, hard, open);
    else if (p < 0.13f) { /* one car to jump, sometimes a truck beside it */
        add_ob(g, OB_SEDAN, s, open);
        coin_arc(g, s, open, rel);
        if (chance(g, 0.5f + 0.4f * hard)) add_ob(g, OB_SEDAN, s, o[0]);
        if (chance(g, 0.65f)) { add_ob(g, OB_TRUCK, s + 4, o[1]); len = 10; }
        if (chance(g, 0.4f + 0.4f * hard)) add_ob(g, OB_PICKUP, s + 1, o[2]);
        else coin_line(g, s - 4, 4, 3.0f, o[2], 0.6f, 1);
    } else if (p < 0.24f) { /* two trucks one after the other, coins beside them */
        add_ob(g, OB_TRUCK, s + 6, o[0]);
        add_ob(g, OB_TRUCK, s + 18 + rel * 0.25f, rng_int(&g->rng, 2) ? o[0] : o[1]);
        coin_line(g, s, 7, 3.2f, open, 0.6f, 1);
        if (chance(g, 0.5f + 0.4f * hard)) add_low(g, s + 10, o[2], rel, 2);
        len = 24 + rel * 0.25f;
    } else if (p < 0.42f) { /* slalom between trucks: the way stays, or moves one lane at a time */
        int n = 3 + rng_int(&g->rng, 3), way = open;
        float step = 12 + rel * (0.46f - 0.14f * hard);
        for (int k = 0; k < n; k++) {
            float c = s + 6 + step * (float)k;
            int next = (int)clampf((float)(way + rng_int(&g->rng, 3) - 1), 0, LANES - 1), left[LANES], m = 0;
            for (int l = 0; l < LANES; l++) if (l != way && l != next) left[m++] = l;
            int first = rng_int(&g->rng, m);
            add_ob(g, OB_TRUCK, c, left[first]);
            if (chance(g, 0.4f + 0.45f * hard) && (LANES > 3 || m > 1)) add_ob(g, rng_int(&g->rng, 2) ? OB_TRUCK : OB_SEDAN, c, left[(first + 1) % m]);
            coin_line(g, c - 3, 3, 3.0f, next, 0.6f, 1);
            way = next;
        }
        g->last_open = way;
        len = step * (float)(n - 1) + 12;
    } else if (p < 0.60f) { /* pass under one or two high vehicles */
        add_ob(g, OB_PICKUP, s, open);
        coin_line(g, s - 6, 5, 3.0f, open, 0.35f, 1);
        if (chance(g, 0.65f + 0.35f * hard)) add_ob(g, OB_TRUCK, s + 6, o[0]);
        if (chance(g, 0.65f)) add_ob(g, OB_PICKUP, s + 2, o[1]);
        if (chance(g, 0.5f + 0.4f * hard)) { add_ob(g, OB_SEDAN, s + 3, o[2]); coin_arc(g, s + 3, o[2], rel); }
        len = 6;
    } else if (p < 0.79f) { /* wall: trucks and one or two ways through */
        add_ob(g, OB_TRUCK, s + 6, o[0]);
        if (chance(g, 0.6f + 0.4f * hard)) add_ob(g, OB_TRUCK, s + 6 + 5 * rng_float(&g->rng), o[1]);
        if (chance(g, 0.3f * hard)) add_ob(g, OB_TRUCK, s + 6 + 5 * rng_float(&g->rng), o[2]);
        else if (chance(g, 0.7f)) add_low(g, s + 6, o[2], rel, 2);
        float q = rng_float(&g->rng);
        if (q < 0.30f * hard + 0.15f) { add_ob(g, OB_SEDAN, s + 6, open); coin_arc(g, s + 6, open, rel); }
        else if (q < 0.55f * hard + 0.40f) { add_ob(g, OB_PICKUP, s + 6, open); coin_line(g, s, 4, 3.0f, open, 0.35f, 1); }
        else coin_line(g, s, 5, 3.2f, open, 0.6f, 1);
        len = 16;
    } else len = spawn_convoy(g, s, rel, hard, open); /* risky, pays double */
    g->next_row = s + len + rel * (1.38f - 0.42f * hard) * breath(rel);
    if (g->time >= g->next_letter && !g->demo && !g->won && !g->word_done) { /* one letter at a time, a missed one comes back later; one word per day */
        bool out = false;
        for (int i = 0; i < MAX_POWER; i++) out |= g->power[i].type == PW_LETTER;
        for (int i = 0; i < MAX_POWER && !out; i++)
            if (!g->power[i].type) {
                g->power[i] = (Power){ PW_LETTER, g->next_row - rel * 0.55f, lane_x(rng_int(&g->rng, LANES)), 1.1f };
                break;
            }
        g->next_letter = g->time + 18 + 10 * rng_float(&g->rng);
    } else if (g->time >= g->next_power) { /* a bonus in the space before the next row */
        for (int i = 0; i < MAX_POWER; i++)
            if (!g->power[i].type) {
                g->last_power = chance(g, 0.75f) ? PW_MAGNET + PW_TURBO - g->last_power : g->last_power; /* seldom the same twice in a row */
                bool rain = g->time > 20 && !g->demo && hash_u32(g->rng) % BANK_ODDS == 0;
                g->power[i] = (Power){ (u8)(rain ? PW_BANK : g->last_power), g->next_row - rel * 0.55f, lane_x(rng_int(&g->rng, LANES)), 1.1f };
                break;
            }
        g->next_power = g->time + (18 + 9 * rng_float(&g->rng)) * (g->charm == CHARM_LUCK ? 0.85f : 1.0f);
    }
}
/* ---- life cycle ----------------------------------------------------------------- */
void game_start(Game *g, u32 seed, bool demo) {
    int best = g->best, car = g->car, charm = g->charm, letters = g->letters;
    bool word_done = g->word_done, fever_known = g->fever_known;
    u8 fever_runs = g->fever_runs;
    memset(g, 0, sizeof *g);
    g->best = g->mark = best;
    g->car = car;
    g->charm = charm;
    g->letters = letters;
    g->word_done = word_done;
    g->fever_known = fever_known; g->fever_runs = fever_runs;
    g->rng = seed ? seed : 1;
    g->route = seed;
    g->state = demo ? ST_TITLE : ST_PLAY;
    g->demo = demo;
    g->speed = SPEED_START;
    g->speed_mul = g->boost = 1;
    g->next_power = 6;
    g->next_letter = 9;
    g->next_toll = 26;
    g->next_works = demo ? 7 : 12;
    g->show.next = 34 + 12 * rng_float(&g->rng);
    g->grounded = true;
    g->next_row = 70;
    g->last_open = 1;
    g->x = lane_x(1);
    g->last_power = PW_MAGNET + rng_int(&g->rng, 2);
    exit_begin(g);
    travel_begin(g);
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

#include "streak.h"

void game_record(Game *g) {
    if (!g->demo && g->score > g->best) { g->best = g->score; g->new_best = true; }
}
static void finish(Game *g, EndReason why) {
    g->state = ST_DEAD;
    g->state_time = 0;
    g->end = why;
    g->buy_sure = false;
    g->shake = 1;
    g->magnet = g->turbo = g->fever = g->bank = 0;
    g->combo = 0; g->combo_show = g->combo_lost = 0;
    g->events |= why == END_CRASH ? EV_CRASH : EV_BUSTED;
    if (why == END_CRASH) {
        g->vy = 8; g->grounded = false;
        sparks(g, g->x, g->y + 0.6f, 2, 20, (Rgb){ 255, 212, 48 });
    }
    game_record(g);
}

void game_repair(Game *g) {
    if (g->state != ST_DEAD || g->end != END_CRASH) return;
    g->state = ST_PLAY;
    g->state_time = 0;
    g->end = END_NONE;
    g->can_repair = g->buy_sure = g->new_best = false;
    g->repairs++;
    g->y = g->vy = g->vx = g->support = g->spin = g->yaw = g->roll = g->pitch = g->flat = g->flat_v = g->slip = 0;
    g->grounded = true;
    g->on_ramp = g->under = false;
    g->duck_time = g->jump_buffer = g->police = g->squash = g->tumble = 0;
    g->crash = g->ram = g->block = 0;
    g->speed_mul = 0.6f;                 /* picks up speed again */
    g->safe = g->invuln = 3.0f;          /* what stands in the way is knocked aside */
    g->popup = 1.4f; g->popup_type = PW_REPAIRED;
    g->ui_events |= EV_POWER;
    for (int k = 0; k < MAX_SITE; k++) /* the queue before the works is gone, the way through is clear again */
        for (int i = 0; i < MAX_OB && g->site[k].on; i++) {
            Obstacle *o = &g->ob[i];
            if (o->type && !obstacle_still(o) && o->s > g->t && o->s < g->site[k].s) o->type = OB_NONE;
        }
}

void game_resume(Game *g) {
    if (g->state != ST_PAUSE) return;
    g->state = ST_PLAY;
    g->hold = 3 * RESUME_BEAT - 0.001f;
}
const char *game_tip(const Game *g) {
    if (g->end == END_BUSTED) return g->hit_kind == K_LOG ? "FALLEN TRUNKS: JUMP OVER THEM OR FLATTEN UNDER THEM" : "AFTER A SCRAPE, KEEP CLEAR UNTIL THE POLICE GIVE UP";
    switch (g->hit_kind) {
    case K_BOSO: return "THE ARROW SWERVES: JUMP OVER IT OR KEEP AWAY";
    case K_TAXI: return "GREEN TAXIS SWERVE: JUMP OVER THEM OR KEEP AWAY";
    case K_FARM: return "FLATTEN TO PASS UNDER THE FARM MACHINE";
    case K_WORKS: return "ROAD WORKS: THE ARROWS SHOW THE WAY THROUGH";
    case K_TRENCH: return "ROAD WORKS: JUMP OVER THE TRENCH";
    case K_PIPE: return "ROAD WORKS: FLATTEN TO PASS UNDER THE PIPE";
    case K_BIKE: return "THE GANG WINDS: KEEP TO THE FREE EDGE, OR JUMP";
    case K_LANTERN: return "JUMP OVER THE LANTERNS ON THE ROOF";
    case K_BOSS_BOX: case K_BOSS_CAB: case K_BOSS_DECK: case K_BOSS_RAMP: case K_BOSS_STEP: return "CLIMB THE DEKOTORA BY ITS RAMP, OR PASS BESIDE IT";
    case K_BLOCK_CAR: return "ROAD BLOCK: JUMP OVER THE CARS OR TAKE THE GAP";
    case K_BLOCK_BUS: return "ROAD BLOCK: NEVER INTO THE BUS, TAKE THE GAP";
    default: break;
    }
    switch (g->hit_type) {
    case OB_SEDAN: return "JUMP OVER LOW CARS";
    case OB_PICKUP: return "FLATTEN TO PASS UNDER A 4X4";
    case OB_RAMP: return "TAKE A RAMP FROM BEHIND, IN THE MIDDLE";
    case OB_TRUCK: return "TOO TALL TO JUMP: CHANGE LANE, OR TAKE A RAMP";
    default: return "";
    }
}

static void scrape(Game *g, float side) {
    g->vx = -side * 4.5f;
    if (g->invuln > 0) return;
    sparks(g, g->x + side * 0.9f, g->y + 0.5f, 0.5f, 14, (Rgb){ 255, 170, 40 });
    g->events |= EV_SCRAPE;
    g->shake = 0.6f;
    g->hit_kind = 0;
    if (g->police > 0) { finish(g, END_BUSTED); return; }
    start_chase(g);
    g->invuln = 0.9f;
    g->speed_mul = 0.84f;
}

/* ---- bonuses --------------------------------------------------------------------- */
static void smash(Game *g, Obstacle *o) {
    o->fly = STEP;
    o->bumped = o->x < g->x || (o->x == g->x && g->x > 0) ? 1 : 2; /* which side it flies to */
    sparks(g, g->x, g->y + 0.6f, 2, 12, (Rgb){ 255, 212, 48 });
    g->shake = fmaxf(g->shake, 0.5f);
    g->events |= EV_SMASH;
}
/* A real crash, unless the car is protected or has its extra life. */
static void head_on(Game *g, Obstacle *o) {
    if (g->safe <= 0) {
        if (!g->life) { g->hit_type = o->type; g->hit_kind = o->kind; finish(g, END_CRASH); start_crash(g, o); return; }
        g->life = 0;
        if (g->turbo > 0) g->events |= EV_POWER_END;
        g->turbo = 0;
        g->boost = 1;
        g->speed_mul = 0.75f;
        g->safe = 1.8f;
        g->invuln = 1.8f;
        g->shake = 1;
        g->popup = 1.4f; g->popup_type = PW_SAVED;
    }
    smash(g, o);
}
void game_bonus(Game *g, int type) {
    g->events |= EV_POWER;
    g->popup = 1.4f; g->popup_type = type;
    if (type == PW_LETTER) {
        g->popup = 2.2f;
        if (++g->letters >= LETTERS_LEN) { g->letters = 0; g->won++; g->popup_type = PW_WRENCH; }
    }
    sparks(g, g->x, g->y + 1, 1.5f, 14, (Rgb){ 255, 255, 255 });
    if (type == PW_BANK) { /* it comes past on the side with more room */
        g->bank = BANK_TIME; g->bank_next = 0; g->bank_y = g->bank_vy = 0;
        g->bank_lane = lane_at(g->x) < LANES / 2 ? lane_at(g->x) + 1 : lane_at(g->x) - 1;
        g->bank_x = lane_x(g->bank_lane);
    }
    if (type == PW_MAGNET) g->magnet = game_magnet_time(g);
    if (type == PW_TURBO) { g->turbo = game_turbo_time(g); g->life = 1; }
}

/* ---- collisions ------------------------------------------------------------------ */
static void collide(Game *g, float moved, float dt) {
    float support = 0, lip = RAMP_H, slip = 0;
    bool on_ramp = false, under = false;
    for (int i = 0; i < MAX_OB && g->state != ST_DEAD && g->exit.state != EX_ON; i++) { /* the traffic stays on the highway */
        Obstacle *o = &g->ob[i];
        if (!o->type || o->fly > 0) continue;
        const Shape *shape = obstacle_shape(o);
        float dz = o->s - g->t, reach = shape->hl + PLAYER_HL;
        if (fabsf(dz) >= reach) continue;
        float dx = g->x - o->x, wide = shape->hw + PLAYER_HW;
        if (fabsf(dx) >= wide) continue;
        bool entered = fabsf(dz + moved + (obstacle_still(o) ? TRAFFIC_SPEED * dt : 0)) >= reach; /* was still ahead one step ago */
        float height = g->flat > 0.6f ? PLAYER_FLAT_H : PLAYER_H;

        if (g->y + height <= shape->base) continue; /* passes below */
        if (o->type == OB_PICKUP) {
            if (g->y + height <= PICKUP_CLEAR && fabsf(dx) < 1.45f) {
                under = true;
                g->x += (o->x - g->x) * 0.25f; /* funnel between the wheels */
                continue;
            }
            if (g->y >= shape->top - 0.4f) { support = fmaxf(support, shape->top); continue; }
        } else if ((o->kind == K_LOG && g->y + height <= LOG_CLEAR) || (o->kind == K_BAR && g->y + height <= BAR_CLEAR)) {
            under = true;
            continue;
        } else {
            float top = o->type == OB_RAMP ? ramp_height(shape, -dz + 1.2f) : shape->top;
            float slack = o->type == OB_RAMP ? fmaxf(0.75f, moved * 0.41f + 0.2f) : 0.40f; /* the turbo climbs fast */
            if (g->y >= top - slack) {
                if (o->kind == K_BAR) continue;
                if (o->type == OB_SEDAN) {
                    if (g->vy <= 0 && g->y <= top + 0.05f) { /* bounce off the roof */
                        g->vy = 8.2f; g->y = top; g->grounded = false;
                        if (!o->bumped) { game_earn(g, 50); o->bumped = 1; g->stomp = (int)(50 * game_rate(g) + 0.5f); g->stomp_time = STOMP_TIME; }
                        g->events |= EV_STOMP;
                        honk(g, o);
                    }
                } else {
                    support = fmaxf(support, top);
                    if (o->type == OB_RAMP) { on_ramp = true; lip = shape->top; }
                    if (o->kind == K_TANKER && g->y < top + 0.1f) slip = dx;
                }
                continue;
            }
        }
        if (g->safe > 0) { smash(g, o); continue; }
        if (o->kind == K_CRATE || o->kind == K_BAR) { /* only cardboard: it costs speed and brings the police, not the car */
            smash(g, o);
            scrape(g, dx < 0 ? 1.0f : -1.0f);
            continue;
        }
        if (o->kind == K_LOG) { /* same price as a crate; it comes from the front, so the car keeps its line */
            float vx = g->vx;
            smash(g, o);
            scrape(g, dx < 0 ? 1.0f : -1.0f);
            g->vx = vx;
            g->hit_kind = K_LOG; /* for game_tip, if this one ends the run */
            continue;
        }
        if (g->invuln > 0 && !entered) { /* still leaning on the same vehicle */
            g->x = o->x + (dx < 0 ? -wide : wide);
            continue;
        }
        float overlap = wide - fabsf(dx);
        if (overlap < (entered ? 0.50f : 0.90f)) {
            g->x = o->x + (dx < 0 ? -wide : wide);
            honk(g, o);
            scrape(g, dx < 0 ? 1.0f : -1.0f);
        } else {
            head_on(g, o);
        }
    }
    g->support = support;
    g->under = under;
    g->slip = slip;
    if (g->on_ramp && !on_ramp && g->grounded) { /* off the top: launch */
        g->vy = RAMP_LAUNCH_V;
        g->grounded = false;
        g->events |= EV_LAUNCH;
    }
    g->on_ramp = on_ramp && g->grounded;
    /* the launch happens at the lip, not at the end of the flat deck */
    if (g->on_ramp && support >= lip - 0.001f) {
        g->y = lip;
        g->vy = RAMP_LAUNCH_V;
        g->grounded = g->on_ramp = false;
        g->events |= EV_LAUNCH;
    }
}

float game_speed(float time) { return SPEED_START + SPEED_RISE * (1 - expf(-time / 105.0f)) + SPEED_CLIMB * time; }
void game_earn(Game *g, float points) { g->points += points * game_rate(g); }

static void step_play(Game *g, const Input *in, float dt) {
    g->time += dt;
    g->speed = game_speed(g->time);
    g->speed_mul = approach(g->speed_mul, 1, dt * 0.12f);
#ifdef CR_PASS_KEY
    pass_step(g, in, dt);
    const bool fast = g->turbo > 0 || g->pass > 0;
    g->boost = approach(g->boost, fast ? TURBO_SPEED : 1.0f, dt * (fast ? 1.2f : 0.5f));
#else
    g->boost = approach(g->boost, g->turbo > 0 ? TURBO_SPEED : 1.0f, dt * (g->turbo > 0 ? 1.2f : 0.5f));
#endif
    float base = fminf(g->speed * g->speed_mul, SPEED_TAMED), v = game_velocity(g), moved = (v - TRAFFIC_SPEED) * dt;
    g->dist += v * dt;
    g->t += moved;
    game_earn(g, v * dt);
    g->road.stretch = fmaxf(1, g->speed / SPEED_TAMED);
    stand_still(g, dt);
    exit_step(g, dt);
    travel_step(g);
    road_ensure(&g->road, exit_reach(g));

    /* steering: free, with a push towards the outside of bends */
    const Seg seg = path_seg(g, (int)(g->dist / SEG_LEN)), *sg = &seg;
    float grip = g->grounded ? (g->slip != 0 ? 0.5f : 1.0f) : 0.55f, turn = car_turn(g->car), target = in->steer * 10.5f * turn;
    g->vx += (target - g->vx) * clampf(11.0f * turn * grip * dt, 0, 1);
    g->heading += sg->curve * v * dt;
    if (g->grounded && g->slip != 0) g->vx += g->slip * 16.0f * dt; /* round and slippery: it carries the car to the side */
    float push = g->grounded ? -sg->curve * base * base * 0.16f : 0; /* the turbo does not make bends harder */
    g->x += (g->vx + push) * dt;
    float left, right;
    exit_edges(g, &left, &right, dt);
    if (g->x < left || g->x > right) {
        if (fabsf(g->vx) > 5 && g->grounded && g->exit.state != EX_ON) sparks(g, g->x, g->y + 0.4f, 0, 2, (Rgb){ 255, 220, 120 });
        g->x = clampf(g->x, left, right);
        g->vx = 0;
    }

    /* flatten: spring, so it squashes and wobbles back */
    bool duck = in->duck;
    if (duck) g->duck_time = fmaxf(g->duck_time, 0.30f);
    else g->duck_time -= dt;
    bool want_flat = duck || g->duck_time > 0 || g->under;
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
        g->vy -= (duck ? GRAVITY * 2.6f : GRAVITY) * dt;
        g->y += g->vy * dt;
    }
    if (g->invuln > 0) g->invuln -= dt;
    if (g->safe > 0) g->safe -= dt;
    collide(g, moved, dt);
    if (g->state == ST_DEAD) return;
    if (g->grounded) {
        if (g->support < g->y - 0.35f) { g->grounded = false; g->vy = 0; } /* drove off a roof */
        else g->y = g->support;
    } else if (g->vy <= 0 && g->y <= g->support) {
        if (g->vy < -7) { g->flat_v += 7; g->events |= EV_LAND; }
        g->y = g->support; g->vy = 0; g->grounded = true;
    }
    if (g->magnet > 0 && (g->magnet -= dt) <= 0) { g->magnet = 0; g->events |= EV_POWER_END; }
    if (g->turbo > 0 && (g->turbo -= dt) <= 0) { g->turbo = 0; g->life = 0; g->events |= EV_POWER_END; }
    if (g->ramen > 0 && (g->ramen -= dt) <= 0) { g->ramen = 0; g->events |= EV_POWER_END; }
    if (g->cat > 0 && (g->cat -= dt) <= 0) { g->cat = 0; g->events |= EV_POWER_END; }
    if (g->popup > 0) g->popup -= dt;
    if (g->stomp_time > 0) g->stomp_time -= dt;
    if (g->combo_show > 0) g->combo_show -= dt;
    if (g->combo_lost > 0) g->combo_lost -= dt;
    g->top_speed = fmaxf(g->top_speed, v);

    /* coins */
    float mid = g->y + (g->flat > 0.6f ? 0.3f : 0.6f), pull = fmaxf(1, (g->speed - TRAFFIC_SPEED) / (SPEED_TAMED - TRAFFIC_SPEED)) * g->boost; /* the magnet reaches as far in time */
    for (int i = 0; i < MAX_COIN; i++) {
        Coin *c = &g->coin[i];
        if (!c->on) continue;
        float dz = c->s - g->t;
        float cx = coin_x(g, c);
        if (g->magnet > 0 && dz > -4 && dz < 26 * pull && fabsf(cx) < 100) {
            float k = clampf((dz < 14 * pull ? 12.0f : 5.0f) * g->boost * dt, 0, 1);
            c->x += (g->x - cx) * k; cx += (g->x - cx) * k; c->y += (mid - c->y) * k;
        }
        if (c->line && dz < -4.5f) coin_missed(g, c);
        if (dz < -12) c->on = false;
        else if (fabsf(dz) < 2.3f && fabsf(cx - g->x) < 1.35f && fabsf(c->y - mid) < 1.15f) {
            c->on = false;
            g->picked += c->value;
            gain_coins(g, c->value);
            coin_taken(g, c);
            game_earn(g, 10.0f * c->value);
            g->events |= EV_COIN;
            sparks(g, cx, c->y, 1.5f, 2, (Rgb){ 255, 230, 90 });
        }
    }
    for (int i = 0; i < MAX_POWER; i++) {
        Power *p = &g->power[i];
        float dz = p->s - g->t;
        if (!p->type || g->exit.state == EX_ON) continue;
        if (dz < -12) p->type = PW_NONE;
        else if (fabsf(dz) < 2.6f && fabsf(p->x - g->x) < 1.7f && fabsf(p->y - mid) < 1.9f) {
            int type = p->type;
            p->type = PW_NONE;
            game_bonus(g, type);
        }
    }
    for (int i = 0; i < MAX_OB; i++) {
        Obstacle *o = &g->ob[i];
        if (o->type && o->kind == K_TAXI && o->fly <= 0) taxi_drive(g, o);
        o->x = obstacle_x(o, g->time);
        if (o->fly > 0) { o->fly += dt; o->s += moved * 0.8f + 12 * dt; } /* thrown ahead */
        if (o->type && (o->s - g->t < -22 || o->fly > 1.4f)) o->type = OB_NONE;
    }
    show_step(g, dt);
    while (!exit_row(g) && g->next_row - g->t < spawn_ahead(g)) spawn_row(g);
    plan_signals(g);
    start_signals(g);
    step_horns(g, dt);
    step_sites(g);
    step_fever(g, fmaxf(v - TRAFFIC_SPEED, 12), dt);
    step_fever_tip(g, dt);
    step_bank(g, fmaxf(v - TRAFFIC_SPEED, 12), dt);
    step_best(g);

    step_chase(g, dt);
    g->score = (int)g->points;
}

/* One picture of the game. A car that covers more than two metres in it goes there in several steps, or it would jump over
 * what it should touch. */
static void drive(Game *g, const Input *in) {
    int n = (int)ceilf(game_velocity(g) * STEP / 2);
    Input one = *in;
    for (int k = 0; k < n && g->state != ST_DEAD; k++) { step_play(g, &one, STEP / (float)n); one.jump = false; }
}

void game_step(Game *g, const Input *in) {
    Input bot;
    g->events = g->ui_events;
    g->ui_events = 0;
    g->state_time += STEP;
    switch (g->state) {
    case ST_TITLE:
        if (in->start || in->jump) { game_start(g, rng_next(&g->rng), false); return; }
        u32 ui = g->events;
        bot_drive(g, &bot);
        drive(g, &bot);
        if (g->state == ST_DEAD) game_start(g, rng_next(&g->rng), true);
        g->events = ui; /* the demo is silent, the menu is not */
        break;
    case ST_PLAY:
        if (in->start) { g->state = ST_PAUSE; return; }
        if (g->hold > 0) { /* the road stands still while the figures are shown */
            int before = (int)ceilf(g->hold / RESUME_BEAT);
            g->hold -= STEP;
            if ((int)ceilf(g->hold / RESUME_BEAT) < before) g->events |= EV_FLAT;
            return;
        }
        drive(g, in);
        break;
    case ST_GARAGE:
        return; /* see garage.c */
    case ST_PAUSE:
        if (in->start || in->jump) game_resume(g);
        return;
    case ST_DEAD:
        if (g->state_time > 1.0f && (in->start || (in->jump && !g->can_repair))) { /* a late jump must not throw the run away */ game_start(g, rng_next(&g->rng), false); return; }
        g->speed_mul = approach(g->speed_mul, 0, STEP * (g->end == END_CRASH ? 1.6f : 0.9f));
        g->boost = approach(g->boost, 1, STEP * 2);
        g->horn_wait -= STEP;
        bool own = g->end == END_CRASH && step_crash(g);
        g->dist += game_velocity(g) * STEP;
        g->t += (game_velocity(g) - TRAFFIC_SPEED) * STEP;
        stand_still(g, STEP);
        exit_step(g, STEP);
        road_ensure(&g->road, exit_reach(g));
        if (g->end == END_CRASH && !own && !g->grounded) {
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
    g->high += ((g->grounded ? g->y : clampf(g->high, g->y - 2.4f, g->y)) - g->high) * 0.10f;
    float block = 0; /* a truck ahead hides the road: the camera climbs to look over it */
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        float dz = o->s - g->t;
        if (o->type < OB_TRUCK || o->fly > 0 || g->high > 4.5f || dz < -2 || dz > 75) continue;
        block = fmaxf(block, clampf(1.6f - fabsf(o->x - g->x) / 4.5f, 0, 1) * clampf((75 - dz) / 25, 0, 1));
    }
    g->crowd += (block - g->crowd) * (block > g->crowd ? 0.06f : 0.02f);
    for (int i = 0; i < MAX_SPARK; i++) {
        Spark *p = &g->spark[i];
        if (p->life <= 0) continue;
        p->life -= STEP; p->vy -= 14 * STEP;
        p->x += p->vx * STEP; p->y += p->vy * STEP; p->z += p->vz * STEP;
    }
}
