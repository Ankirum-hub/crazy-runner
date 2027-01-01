#include "game.h"
#include "places.h"
#include "travel.h"
#include <math.h>

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static int maxi(int a, int b) { return a > b ? a : b; }
static int mini(int a, int b) { return a < b ? a : b; }
static int here(const Game *g) { return (int)floorf(g->dist / SEG_LEN); }

/* ---- shape ------------------------------------------------------------------------------- */
static float window(int u, int n) { /* 0 to 1 and back over n segments, flat in the middle */
    float a = ((float)mini(u, n - 1 - u) + 0.5f) / 3;
    return u < 0 || u >= n ? 0 : a < 1 ? a : 1;
}
static int slope_len(const Exit *e) { return maxi(4, mini(e->turn + 6, e->len / 2 - e->flat - 1)); }
Seg exit_seg(const Exit *e, int u) {
    Seg s = { -e->bend * (window(u, e->turn) + window(u - (e->len - e->turn), e->turn)), 0 };
    int mid = e->len - 2 * e->turn, v = u - e->turn, n = slope_len(e);
    if (v >= 0 && v < mid && e->kind != EX_KIND_REST) {
        float f = ((float)v + 0.5f) / (float)mid;
        s.curve += e->sway * sinf(f * (float)e->waves * 3.1415927f);
        s.grade += 0.035f * sinf(f * 4 * 3.1415927f) * window(v, mid);
    }
    int down = u - e->flat, up = e->len - 1 - e->flat - u;
    if (down >= 0 && down < n) s.grade -= e->drop * (1 - cosf(((float)down + 0.5f) / (float)n * 6.2831853f)) / ((float)n * SEG_LEN);
    if (up >= 0 && up < n) s.grade += e->drop * (1 - cosf(((float)up + 0.5f) / (float)n * 6.2831853f)) / ((float)n * SEG_LEN);
    return s;
}
float exit_sunk(const Exit *e, float u) {
    float n = (float)slope_len(e), a = fminf(u, (float)e->len - u) - (float)e->flat, f = clampf(a / n, 0, 1);
    return e->drop * (f - sinf(f * 6.2831853f) / 6.2831853f);
}
int exit_highway(const Exit *e, int seg) {
    if (e->state != EX_ON) return seg - e->shift;
    int u = seg - e->from, left = exit_end(e) - seg;
    if (u < 0 || (u < e->len / 2 && u <= e->seen)) return seg - e->shift;
    if (left <= 0 || (u >= e->len / 2 && left <= e->seen)) return seg - e->shift - e->len + e->skip;
    return EXIT_NO;
}
float exit_wide(const Exit *e, int seg) {
    if (e->state == EX_NONE) return 0;
    int before = e->from - seg, after = seg - exit_end(e);
    if (before >= 0) return smooth((float)(e->lane - before) / ((float)e->lane * 0.40f));
    if (e->state < EX_ON || after < -6) return 0; /* the last segments before the end: only looked at from beyond it */
    return e->state == EX_ON && after < 0 ? 0 : smooth((float)(e->merge - after) / ((float)e->merge * 0.70f));
}
Seg path_seg(const Game *g, int seg) {
    const Exit *e = &g->exit;
    if (e->state == EX_ON && seg >= e->from) {
        if (seg < exit_end(e)) return exit_seg(e, seg - e->from);
        return *road_seg(&g->road, seg - e->shift - e->len + e->skip);
    }
    return *road_seg(&g->road, seg - e->shift);
}
int exit_reach(const Game *g) {
    const Exit *e = &g->exit;
    int seg = here(g), u = seg - e->from, to = seg - e->shift + 60;
    if (e->state != EX_ON) return to;
    to = e->from - e->shift + mini(u + 60, e->len / 2);
    return u + 60 > e->len / 2 ? maxi(to, seg + 60 - e->shift - e->len + e->skip) : to;
}

/* ---- where one fits ---------------------------------------------------------------------------- */
/* An exit at segment `at` of a leg, back on the highway at `back`: all of it must stand in the open, clear of the hills of
 * the tunnels and of the great bridge. */
static bool fits(int place, const Exit *e, int at, int back) {
    const int LAST = LEG_LEN - TUNNEL_LEN - 7;
    if (at - e->lane < 5 || at + e->seen > LAST || back - e->seen < 5 || back + e->merge + 2 > LAST) return false;
    if (place != PL_SEA) return true;
    return at + e->seen <= SEA_BRIDGE_FROM && (back + e->merge + 2 <= SEA_BRIDGE_FROM || back >= SEA_BRIDGE_TO + 7);
}
/* A rest area: straight and level between its two bends, the car park where the highway is out of the way. */
static void plan_rest(Exit *e, float v, int skip) {
    float side = EXIT_GAP, turned = 0;
    int u = 0, end = e->flat + e->turn + 8, park = (int)ceilf(v * 4.4f / SEG_LEN);
    for (; u < 90 && (u < e->turn + 2 || side < LANES * LANE_W / 2 + 1.4f + REST_HALF + 3); u++) {
        turned += e->bend * window(u, e->turn) * SEG_LEN;
        side += sinf(turned) * SEG_LEN;
    }
    if (e->drop > 0 && u < end) u = end; /* down in the street */
    e->len = skip + (maxi(2 * u + park, 60) - skip + 11 + 1200) / 12 * 12 - 1200;
    e->park = u; e->park_end = e->len - u;
    e->gate = u + (int)ceilf(v * 2.5f / SEG_LEN);
}
/* two different ones, and not what the last rest area gave */
static void offer(Game *g, Exit *e) {
    int left[RS_COUNT], n = 0;
    for (int k = 0; k < RS_COUNT; k++) if (e->rested != k + 1) left[n++] = k;
    int a = rng_int(&g->rng, n), b = rng_int(&g->rng, n - 1);
    e->offer[0] = (u8)left[a]; e->offer[1] = (u8)left[b + (b >= a)];
    e->chosen = -1;
}
/* how much of the highway it jumps over and how long it is, so that it suits the place; false: no room here */
static bool shape(Exit *e, int place, float v, int want, int at) {
    static const int SKIP[2] = { 36, 24 };
    for (int k = 0; k < 3; k++) {
        if (k == 2 && place != PL_SEA) break;
        e->skip = k < 2 ? SKIP[k] : SEA_BRIDGE_TO + 7 - at; /* or beyond the bridge */
        e->len = e->skip + (want - e->skip + 11 + 1200) / 12 * 12 - 1200; /* keeps the street lamps in step: see lamp_at in view.c */
        if (e->kind == EX_KIND_REST) plan_rest(e, v, e->skip);
        e->seen = mini(e->turn + (place == PL_SEA ? 14 : 25), e->len / 2 - 1);
        if (fits(place, e, at, at + e->skip)) return true;
    }
    return false;
}
static bool plan(Game *g) {
    if (g->show.kind) return false; /* a meeting of shows.h stays on the highway */
    Exit e = g->exit;
    float v = game_velocity(g), base = g->speed * fmaxf(g->speed_mul, 1);
    e.lane = (int)ceilf(fmaxf(v * 1.9f, 96) / SEG_LEN);
    e.merge = (int)ceilf(fmaxf(v * 1.4f, 84) / SEG_LEN);
    e.bend = fminf(18 / (base * base), 0.008f);
    e.sway = fminf(13 / (base * base), 0.010f);
    e.turn = mini((int)ceilf(0.5f / e.bend / SEG_LEN), 40);
    e.flat = (int)ceilf(sqrtf(7 / e.bend) / SEG_LEN);
    int want = maxi(60, 2 * e.turn + (int)(v * 6.2f / SEG_LEN));
    /* far enough to be signposted in time, and on a piece of highway that does not exist yet, so that it can be made straight */
    int from = maxi(here(g) + (int)ceilf(v * (EXIT_NOTICE + 0.7f) / SEG_LEN), g->road.next + e.shift + 18);
    int hw = from - e.shift, at = route_at(hw), leg = route_leg(hw), place = travel_stop(g, leg).place;
    if (place == PL_SEA) { /* little room before the bridge and after it: shorter lanes at great speed */
        e.lane = mini(e.lane, 44); e.merge = mini(e.merge, 24); e.turn = mini(e.turn, 28);
    }
    for (int i = 0; i < MAX_SITE; i++) /* the road works in sight, and the coins behind them, come first */
        if (g->site[i].on && (float)(from - e.lane) * SEG_LEN - g->dist < g->site[i].s - g->t + v * 1.2f + 70) return false;
    e.drop = place == PL_TOKYO || place == PL_OSAKA ? 6.7f : 0;
    e.kind = EX_KIND_COINS;
    if (!shape(&e, place, v, want, at)) return false;
    e.leg = leg;
    e.to = travel_offer(g, leg);
    if (!e.to && g->time >= g->next_rest) { /* a fork comes first: the rest area waits for the next exit */
        Exit r = e;
        r.kind = EX_KIND_REST;
        if (shape(&r, place, v, want, at)) e = r;
    }
    e.from = from;
    float mid = (float)(e.len - 2 * e.turn) * SEG_LEN;
    e.waves = maxi(2, (int)lroundf(mid / (v * 1.35f)));
    if (e.kind == EX_KIND_REST) { offer(g, &e); g->next_rest = g->time + REST_EVERY + 60 * rng_float(&g->rng); }
    e.state = EX_AHEAD;
    e.coins = e.rows = false;
    g->exit = e;
    road_calm(&g->road, hw - 14, e.kind == EX_KIND_REST ? hw + maxi(e.turn + 12, e.skip) : hw + e.turn + 8);
    return true;
}

/* ---- coins --------------------------------------------------------------------------------------- */
/* Coins drift with the traffic: this is the one the car meets at `x` metres of its path. */
static float meet(const Game *g, float x) {
    float v = game_velocity(g);
    return g->t + (x - g->dist) * (v - TRAFFIC_SPEED) / v;
}
static float met(const Game *g, float s) {
    float v = game_velocity(g);
    return g->dist + (s - g->t) * v / fmaxf(v - TRAFFIC_SPEED, 1);
}
static void side_coin(Game *g, float at, float x, float y, int value) {
    for (int i = 0; i < MAX_COIN; i++)
        if (!g->coin[i].on) { g->coin[i] = (Coin){ true, (u8)value, meet(g, at), x, y, false, true, 0, false }; return; }
}
/* one line up to where the car park opens, one through each gate, then one again */
static void rest_coins(Game *g) {
    const Exit *e = &g->exit;
    float v = game_velocity(g), step = fmaxf(v * 0.15f, 5), a = (float)e->from * SEG_LEN, p = a + (float)e->park * SEG_LEN;
    float gate = a + (float)e->gate * SEG_LEN, end = a + (float)e->park_end * SEG_LEN, b = a + (float)e->len * SEG_LEN - v * 0.9f;
    for (float d = a - (float)e->lane * SEG_LEN * 0.55f; d < p; d += step * 1.3f) side_coin(g, d, 0, 0.6f, 1);
    for (float d = gate - v * 1.3f; d < gate + v * 0.5f; d += step)
        for (int side = -1; side <= 1; side += 2) side_coin(g, d, (float)side * REST_GATE_X, 0.6f, 1);
    for (float d = gate + v * 1.0f; d < b; d += step) side_coin(g, d, d < end - v * 0.5f ? 2.6f * sinf((d - gate) / v * 4.5f) : 0, 0.6f, 1);
}
static void lay_coins(Game *g) {
    const Exit *e = &g->exit;
    float v = game_velocity(g), step = fmaxf(v * 0.135f, 4.6f), a = (float)e->from * SEG_LEN, b = (float)exit_end(e) * SEG_LEN - v * 0.9f;
    for (float d = a - (float)e->lane * SEG_LEN * 0.55f; d < a; d += step * 1.3f) side_coin(g, d, 0, 0.6f, 1); /* the way in */
    float jump = JUMP_V, high = 0.6f + jump * jump / (2 * GRAVITY), side = rng_int(&g->rng, 2) ? 1.0f : -1.0f;
    int figure = 0;
    for (float d = a + v * 0.35f; d < b; figure++) {
        if (figure % 3 == 2 && d + v * 1.0f < b) { /* a jump: the coins of the arc count double */
            float top = d + v * jump / GRAVITY;
            for (int k = -2; k <= 2; k++) {
                float t = (float)k * jump / GRAVITY * 0.42f;
                side_coin(g, top + t * v, 0, high - 0.5f * GRAVITY * t * t, 2);
            }
            d = top + v * jump / GRAVITY + step;
        } else { /* from one side of the road to the other and back */
            int n = 11;
            for (int k = 0; k < n && d < b; k++, d += step) side_coin(g, d, side * 1.6f * sinf((float)k / (float)(n - 1) * 6.2831853f), 0.6f, 1);
            side = -side;
        }
    }
}

/* ---- during the run ------------------------------------------------------------------------------- */
void exit_begin(Game *g) {
    g->exit = (Exit){ 0 };
    g->exit.next = g->demo ? 4 : 16;
    g->exit.edge = -ROAD_HALF;
    g->next_rest = g->demo ? 1e9f : REST_FIRST + (float)(hash_u32(g->route + 77) % 30);
}
static void through_gate(Game *g, Exit *e) {
    e->chosen = g->x > 0;
    int what = e->offer[(int)e->chosen];
    e->rested = (u8)(what + 1);
    g->coffee = what == RS_COFFEE;
    if (what == RS_COFFEE) g->magnet *= 2;
    if (what == RS_RAMEN) g->ramen = REST_TIME;
    if (what == RS_CAT) g->cat = REST_TIME;
    g->fuel = what == RS_FUEL;
    game_bonus(g, PW_REST + what);
    g->popup = 2.0f;
}
void exit_step(Game *g, float dt) {
    Exit *e = &g->exit;
    float to = (float)e->from * SEG_LEN - g->dist, end = to + (float)e->len * SEG_LEN;
    e->camera -= e->camera * 2.6f * dt;
    switch (e->state) {
    case EX_NONE:
        if (g->time >= e->next && g->state != ST_DEAD) plan(g);
        break;
    case EX_AHEAD:
        if (!e->coins && to < SPAWN_AHEAD + (float)e->lane * SEG_LEN * 0.55f) { e->coins = true; if (e->kind == EX_KIND_REST) rest_coins(g); else lay_coins(g); }
        if (to > 0) break;
        if (g->x > -EXIT_TAKE) { e->state = EX_MISSED; break; }
        e->state = EX_ON;
        e->taken++;
        e->camera = EXIT_GAP;
        g->x += EXIT_GAP;
        e->edge = -SIDE_X;
        for (int i = 0; i < MAX_POWER; i++) g->power[i].type = PW_NONE;
        for (int i = 0; i < MAX_COIN; i++) if (!g->coin[i].side) g->coin[i].on = false;
        if (g->state == ST_DEAD) break;
        g->events |= EV_POWER;
        g->popup = 1.4f; g->popup_type = e->kind == EX_KIND_REST ? PW_PARKING : PW_DETOUR;
        if (e->to) { travel_take(g, e->leg, e->to); g->popup = 2.2f; }
        break;
    case EX_ON:
        if (!e->rows && -to > (float)mini(e->turn + 12, e->len / 2 - 1) * SEG_LEN) /* the traffic of the highway is out of sight */
        {
            for (int i = 0; i < MAX_OB; i++) g->ob[i].type = OB_NONE;
            for (int i = 0; i < MAX_SITE; i++) g->site[i].on = false;
        }
        if (e->kind == EX_KIND_REST && e->chosen < 0 && -to >= (float)e->gate * SEG_LEN && g->state != ST_DEAD) through_gate(g, e);
        if (end > 0) break;
        e->state = EX_BACK;
#ifndef CR_TURBO_KEY /* there it goes to the reserve: turbo.h */
        if (g->fuel && g->state != ST_DEAD) { g->fuel = false; game_bonus(g, PW_TURBO); }
#endif
        e->camera = -EXIT_GAP;
        e->shift += e->len - e->skip;
        g->x -= EXIT_GAP;
        g->next_works = fmaxf(g->next_works, g->time + 4);
        g->last_open = 0; /* the first row leaves a way from the lane the car comes back in */
        e->edge = -EXIT_GAP - SIDE_X;
        for (int i = 0; i < MAX_COIN; i++) if (g->coin[i].side) g->coin[i].on = false;
        break;
    case EX_MISSED:
    case EX_BACK:
        if (e->state == EX_MISSED ? to < -46 * SEG_LEN : end < -(float)(e->merge + 1) * SEG_LEN) {
            if (e->state == EX_MISSED) for (int i = 0; i < MAX_COIN; i++) if (g->coin[i].side) g->coin[i].on = false;
            e->state = EX_NONE;
            e->next = g->time + 26 + 14 * rng_float(&g->rng);
        }
        break;
    }
}
void exit_edges(Game *g, float *left, float *right, float dt) {
    Exit *e = &g->exit;
    float s = g->dist / SEG_LEN, wide = 0, limit;
    int i = (int)floorf(s);
    if (e->state == EX_AHEAD || e->state == EX_BACK) { float a = exit_wide(e, i); wide = a + (exit_wide(e, i + 1) - a) * (s - (float)i); }
    float side = SIDE_X;
    if (e->state == EX_ON && e->kind == EX_KIND_REST) { /* the car park: opens at its beginning, closes in good time before its end */
        float u = s - (float)e->from, shut = fmaxf(game_velocity(g) * 1.0f / SEG_LEN, 4);
        side += (REST_X - SIDE_X) * fminf(smooth((u - (float)e->park) / 3), smooth(((float)e->park_end - 1 - u) / shut));
    }
    limit = e->state == EX_ON ? -side : -ROAD_HALF - wide * (EXIT_GAP + SIDE_X - ROAD_HALF);
    e->edge = limit < e->edge ? limit : fminf(limit, e->edge + 9 * dt); /* opens at once, closes gently */
    *left = e->edge;
    *right = e->state == EX_ON ? side : ROAD_HALF;
}
static bool end_near(const Exit *e, int seg) { return seg - e->from > e->len / 2; }
bool exit_row(Game *g) {
    Exit *e = &g->exit;
    float v = game_velocity(g), at = met(g, g->next_row), a = (float)e->from * SEG_LEN;
    if (e->state == EX_AHEAD) { /* nothing in the way of the lane, nor where the roads part */
        if (at < a - (float)e->lane * SEG_LEN - v * 0.4f || at > a + v) return false;
        g->next_row = meet(g, a + v) + 1;
        return true;
    }
    if (e->state != EX_ON || e->rows) return false;
    g->next_row = meet(g, (float)(exit_end(e) + e->merge) * SEG_LEN + v * 1.0f); /* time to look round after the junction */
    e->rows = g->next_row - g->t < spawn_ahead(g) && end_near(e, here(g));
    return !e->rows;
}
float exit_room(const Game *g, float s) {
    const Exit *e = &g->exit;
    if (e->state != EX_AHEAD || met(g, s) > (float)e->from * SEG_LEN) return 1e6f;
    return meet(g, (float)(e->from - e->lane) * SEG_LEN) - s;
}
bool exit_near(const Game *g, float metres) {
    const Exit *e = &g->exit;
    return e->state == EX_ON || (e->state == EX_AHEAD && (float)(e->from - e->lane) * SEG_LEN - g->dist < metres);
}
/* the driver of the demo and of the tests takes two exits out of three; returns true while it has to do with one */
bool exit_bot(const Game *g, float *x, bool *jump) {
    const Exit *e = &g->exit;
    float to = (float)e->from * SEG_LEN - g->dist, rel = game_velocity(g) - TRAFFIC_SPEED;
    *jump = false;
    if (e->state == EX_AHEAD && to < (float)e->lane * SEG_LEN * 0.8f && hash_u32(g->route + (u32)e->from) % 3) { *x = -EXIT_GAP; return true; }
    if (e->state == EX_BACK && g->dist < (float)(exit_end(e) + e->merge) * SEG_LEN) { *x = lane_x(0); return true; }
    if (e->state != EX_ON) return false;
    float near = 1e9f, lead = JUMP_V / GRAVITY;
    *x = 0;
    if (e->kind == EX_KIND_REST && e->chosen < 0 && -to > ((float)e->gate - 22) * SEG_LEN) { *x = hash_u32((u32)e->from) & 1 ? REST_GATE_X : -REST_GATE_X; return true; }
    for (int i = 0; i < MAX_COIN; i++) {
        const Coin *c = &g->coin[i];
        float t = (c->s - g->t) / rel;
        if (!c->on || !c->side || t < 0.05f) continue;
        if (c->value > 1 && c->y > 2.4f && fabsf(t - lead) < 0.03f) *jump = true;
        if (t < near) { near = t; *x = c->x; }
    }
    return true;
}
