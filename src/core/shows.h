/* The three meetings of the road, one at a time, a minute or so apart:
 *   the rival   a black ghost that duels for a minute; it drives through everything, so it never closes the road
 *   the boss    a decorated lorry two lanes wide, to climb by its ramps and to follow along its roof
 *   the gang    bikers in single file, winding over three lanes
 * On a road of three lanes the boss leaves one free and the gang winds over two.
 * Part of game.c, after its spawning helpers; drawn by show_view.h. The boss and the gang are rows like the others: they
 * leave the lane `open` free from end to end, and test_ways looks for the way past them. */

#define BOSS_LANES_X(side) ((side) ? LANE_W * (LANES - 2) / 2 : -LANE_W * (LANES - 2) / 2) /* middle of the two lanes it takes */

static void show_say(Game *g, int what, int pay) {
    Show *w = &g->show;
    w->say = what; w->say_time = pay ? 2.6f : 2.2f; w->pay = pay;
    g->coins += pay;
    if (pay) g->events |= EV_POWER;
}
static void show_over(Game *g) { g->show.next = g->time + 30 + 14 * rng_float(&g->rng); }

/* ---- the gang ---- */
#if LANES == 4
#define GANG_X(lane) lane_x(lane)
#else
#define GANG_X(lane) (((float)(lane) - 1.5f) * LANE_W) /* between two lanes */
#endif
static float spawn_gang(Game *g, float s, float rel, float hard, int open) {
    int n = 6 + (int)(3 * hard), middle = open ? 1 : 2; /* the lane they wind around; `open` is the one at the other edge */
    float step = fmaxf(rel * 0.27f, 5.5f);
    for (int k = 0; k < n; k++) {
        Obstacle *o = add_kind(g, OB_SEDAN, K_BIKE, s + step * (float)k, GANG_X(middle));
        o->from_x = GANG_X(middle);
        o->from_s = 0.62f * (float)k; /* where it is in the wave */
        o->color = (u8)(k == n - 1 ? 2 : k & 1); /* the chief rides in front with the flag */
    }
    for (int k = 0; k + 1 < n; k++) add_coin(g, s + step * ((float)k + 0.5f), GANG_X(middle), 0.6f, 2); /* for the bold */
    coin_line(g, s, 6, 3.2f, open, 0.6f, 1);
    g->show.kind = SH_GANG;
    g->show.from = s - 4; g->show.to = s + step * (float)(n - 1) + 4;
    g->show.clean = true;
    return step * (float)(n - 1) + rel * 0.5f;
}

/* ---- the boss ----
 * A ramp two lanes wide, then boxes end to end: one long roof with lanterns to jump over, and on one of its lanes a second
 * ramp up to a higher deck. The other half of the road stays open all along. */
static float spawn_boss(Game *g, float s, float rel, float hard, int open) {
    const float R = 7, B = 8, x = BOSS_LANES_X(open == 0);
    int n = (int)(rel * 6.2f / (2 * B));
    n = n < 7 ? 7 : n > 20 ? 20 : n;
    int up = 2 + n / 4, high = n / 3; /* first box with the small ramp on it, boxes with a second deck */
    int inner = open == 0 ? LANES - 2 : 1, outer = open == 0 ? LANES - 1 : 0, free = LANES < 4 ? open : open == 0 ? 1 : 2;
    int deck = rng_int(&g->rng, 2) ? inner : outer, low = deck == inner ? outer : inner;
    add_kind(g, OB_RAMP, K_BOSS_RAMP, s + R, x);
    for (int l = 0; l < 2; l++) coin_line(g, s - 9, 3, 3.0f, l ? inner : outer, 0.6f, 1);
    float at = s + 2 * R + B, busy = s - rel;
    for (int k = 0; k < n; k++, at += 2 * B) {
        Obstacle *o = add_kind(g, OB_TRUCK, k == n - 1 ? K_BOSS_CAB : K_BOSS_BOX, at, x);
        o->color = (u8)k;
        if (k == up) {
            add_kind(g, OB_RAMP, K_BOSS_STEP, at + 3, lane_x(deck));
            coin_line(g, at - 5, 2, 3.0f, deck, TRUCK_H + 0.6f, 2);
            coin_line(g, at - 5, 5, 3.2f, low, TRUCK_H + 0.6f, 1);
        } else if (k > up && k <= up + high) {
            add_kind(g, OB_TRUCK, K_BOSS_DECK, at, lane_x(deck));
            coin_line(g, at - 5, 3, 5.0f, deck, BOSS_DECK_H + 0.6f, 3);
            if (k == up + high / 2 + 1) add_kind(g, OB_SEDAN, K_LANTERN, at, lane_x(low));
            else coin_line(g, at - 4, 2, 5.0f, low, TRUCK_H + 0.6f, 1);
        } else if (k >= 2 && k < n - 1 && (float)(k % (rel > 32 ? 3 : 2)) == 0) {
            int l = k / 2 & 1 ? inner : outer;
            add_kind(g, OB_SEDAN, K_LANTERN, at, lane_x(l));
            coin_line(g, at - 4, 3, 4.0f, l == inner ? outer : inner, TRUCK_H + 0.6f, 2);
        } else if (k) coin_line(g, at - 4, 3, 4.0f, k & 1 ? inner : outer, TRUCK_H + 0.6f, 2);
        /* down on the road, something to do from time to time, on one lane at a time */
        if (k < n - 1 && at - busy > rel * (LANES < 4 ? 2.2f : 1.7f) && chance(g, 0.55f + 0.3f * hard)) {
            int way = rng_int(&g->rng, 2) ? open : free;
            add_low(g, at, way, rel, 1);
            busy = at;
        } else if (!(k % 3)) coin_line(g, at - 5, 4, 3.0f, k & 1 ? open : free, 0.6f, 1);
    }
    g->show.kind = SH_BOSS;
    g->show.from = s + R; g->show.to = at - B;
    g->show.ride = 0;
    show_say(g, SAY_BOSS, 0);
    return at - B + rel * 1.35f - s; /* from its roof it takes longer to come down */
}

/* ---- the rival ---- */
static int show_leg(const Game *g) { return route_leg((int)(g->dist / SEG_LEN) - g->exit.shift); }
static int show_place(const Game *g) { return travel_stop(g, show_leg(g)).place; }
static void rival_start(Game *g) {
    Show *w = &g->show;
    w->kind = SH_RIVAL;
    w->left = RIVAL_TIME;
    w->place = (u8)show_place(g);
    w->gap = -30; w->speed = 42; /* it comes from behind and overtakes, then the duel is on */
    w->kick = w->wake = 0;
    w->lane = g->x < 0 ? lane_at(g->x) + 1 : lane_at(g->x) - 1; /* beside the player */
    w->x = lane_x(w->lane);
    w->y = w->vy = w->vx = w->flat = 0;
    w->taken = g->picked;
    w->tip = TIP_NONE; w->tip_time = 0; w->led = w->chased = false;
    memset(w->told_tip, 0, sizeof w->told_tip);
    show_say(g, SAY_RIVAL, 0);
    w->say_time = 4; /* what the duel is about */
}
/* Which lane suits it: no truck for the next second and a half, few turns, and never right through the player's car. */
static void rival_drive(Game *g, float dt) {
    Show *w = &g->show;
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12), s = g->t + w->gap, best = 1e9f, ahead = 9;
    bool duck = false;
    int aim = w->lane;
    for (int l = 0; l < LANES; l++) {
        float c = fabsf(lane_x(l) - w->x) * 0.5f + (l == w->lane ? 0 : 0.8f);
        if (fabsf(w->gap) < 9 && fabsf(lane_x(l) - g->x) < 2.6f) c += 6;
        for (int i = 0; i < MAX_OB; i++) {
            const Obstacle *o = &g->ob[i];
            const Shape *k = obstacle_shape(o);
            float dz = o->s - s;
            if (!o->type || o->fly > 0 || k->base > 0 || dz < -k->hl - 3 || dz > rel * 1.5f + k->hl) continue;
            if (fabsf(o->x - lane_x(l)) > k->hw + 1.0f) continue;
            c += o->type == OB_TRUCK || o->type == OB_RAMP ? 12 - 5 * dz / (rel * 1.5f + k->hl) : 0.7f;
        }
        if (c < best) { best = c; aim = l; }
    }
    w->lane = aim;
    w->vx += (clampf((lane_x(aim) - w->x) * 4, -9, 9) - w->vx) * clampf(9 * dt, 0, 1);
    w->x += w->vx * dt;
    for (int i = 0; i < MAX_OB; i++) { /* the same tricks as the player */
        const Obstacle *o = &g->ob[i];
        const Shape *k = obstacle_shape(o);
        float dz = o->s - s;
        if (!o->type || o->fly > 0 || k->base > 0 || fabsf(o->x - w->x) > k->hw + 0.8f || dz < -k->hl - 2) continue;
        if (o->type == OB_SEDAN && dz > 0) ahead = fminf(ahead, (dz - k->hl - 2) / rel);
        if (o->type == OB_PICKUP && dz - k->hl - 2 < rel * 0.2f) duck = true;
    }
    if (w->y <= 0 && ahead < 0.13f && !duck) w->vy = JUMP_V;
    w->y += w->vy * dt; w->vy -= GRAVITY * dt;
    if (w->y <= 0) w->y = w->vy = 0;
    w->flat = approach(w->flat, duck ? 1 : 0, dt * 9);
}
/* One piece of advice at a time, when it is of use, with a pause between two. Nothing in the last seconds. */
static void rival_tips(Game *g, float dt) {
    static const u8 TIMES[TIP_COUNT] = { [TIP_WAKE] = 2, [TIP_COINS] = 1, [TIP_TURBO] = 1, [TIP_LEAD] = 2, [TIP_HIT] = 1 };
    Show *w = &g->show;
    int tip = TIP_NONE;
    bool behind = w->gap > 3, passed = false;
    if (w->tip_time > -9) w->tip_time -= dt;
    if (w->tip_time <= 0) w->tip = TIP_NONE;
    if (behind) w->led = false, w->chased = true;
    else if (w->chased && !w->led && w->gap < -1) w->led = passed = true;
    if (w->left < RIVAL_LAST + 1) { w->tip = TIP_NONE; return; }
    if (w->say_time > 0 || !w->chased) return;
    if (g->events & EV_SCRAPE) tip = TIP_HIT; /* these two do not wait */
    else if (passed) tip = TIP_LEAD;
    else if (w->tip_time > -3) return;
#ifdef CR_TURBO_KEY
    else if (behind && g->stock && g->turbo <= 0 && !w->told_tip[TIP_TURBO] && w->gap < (w->left < 20 ? 60 : 30)) tip = TIP_TURBO; /* it brings the car about 20 m nearer */
#else
    else if (behind && g->turbo > 1) tip = TIP_TURBO;
#endif
    else if (behind && w->gap < 75 && w->wake < 0.1f && w->told_tip[TIP_WAKE] <= w->told_tip[TIP_COINS]) tip = TIP_WAKE;
    else if (behind && w->wake < 0.1f) tip = TIP_COINS;
    if (!tip || w->told_tip[tip] >= TIMES[tip]) return;
    w->told_tip[tip]++;
    w->tip = (u8)tip; w->tip_time = 3.2f;
}
static void rival_step(Game *g, float dt) {
    Show *w = &g->show;
    if (w->left > 0) {
        bool wake = w->gap > 3 && w->gap < 75 && fabsf(g->x - w->x) < 1.5f && g->y < 2.6f;
        w->wake = approach(w->wake, wake ? 1 : 0, dt * 4);
        /* It drives a little faster. What brings the player back: its wake, the coins, the turbo. A scrape costs dear. */
        float away = w->gap > 60 ? 0.8f : w->gap > 0 ? 1.7f : 2.3f;
        away -= 6.5f * w->wake;
        if (g->turbo > 0) away -= 5;
        if (g->events & EV_SCRAPE) w->kick = 16;
        away += w->kick * 1.5f;
        w->kick -= w->kick * 1.5f * dt;
        w->speed += (away - w->speed) * clampf((w->speed > 8 && w->kick < 1 ? 0.55f : 3.0f) * dt, 0, 1);
        w->gap += w->speed * dt - 0.22f * (float)(g->picked - w->taken);
        w->taken = g->picked;
        w->gap = clampf(w->gap, -40, 170);
        w->left -= dt;
        rival_tips(g, dt);
        if (w->left <= 0) {
            w->left = 0; w->gone = STEP;
            w->won = w->gap < 0; w->margin = w->gap;
            if (w->won) {
                g->rivals++;
                g->rival_places |= 1u << w->place | 1u << show_place(g);
                show_say(g, SAY_WON, RIVAL_PAY);
            } else { show_say(g, SAY_LOST, 0); g->events |= EV_POWER_END; }
            w->say_time = 3.4f;
        }
    } else { /* the end: it vanishes behind, or into the distance */
        w->gone += dt;
        w->wake = approach(w->wake, 0, dt * 4);
        w->speed += ((w->won ? -14.0f : 42.0f) - w->speed) * clampf(1.6f * dt, 0, 1);
        w->gap += w->speed * dt;
        if (w->gone > 4) { w->kind = SH_NONE; w->gone = 0; show_over(g); return; }
    }
    rival_drive(g, dt);
}

/* ---- all of them ---- */
/* A row of the show whose turn it is; 0: an ordinary row. Never while the last one is still in sight. */
static float spawn_show(Game *g, float s, float rel, float hard, int from) {
    Show *w = &g->show;
    if (g->demo || w->kind || g->time < w->next || rel > 95 || g->exit.state != EX_NONE) return 0; /* above 380 km/h there is no time left to read them */
    int open = from < LANES / 2 ? 0 : LANES - 1; /* the half of the road the player comes from stays free */
    int what = w->last ? (w->last - 1 + 1 + rng_int(&g->rng, 2)) % 3 + 1 : SH_GANG; /* never the same twice in a row */
    if (w->force) what = w->force;
    w->last = what;
    if (what == SH_RIVAL) { rival_start(g); return 0; }
    g->last_open = open;
    return what == SH_BOSS ? spawn_boss(g, s, rel, hard, open) : spawn_gang(g, s, rel, hard, open);
}
static void show_step(Game *g, float dt) {
    Show *w = &g->show;
    if (w->say_time > 0) w->say_time -= dt;
    if (g->demo) return;
    if (!w->kind && show_place(g) == RIVAL_HOME && g->exit.state == EX_NONE && !(w->seen & 1u << show_leg(g) % 32) && g->time > 20) { /* the pass is its home */
        w->seen = 1u << show_leg(g) % 32;
        w->last = SH_RIVAL;
        rival_start(g);
    }
    switch (w->kind) {
    case SH_RIVAL: rival_step(g, dt); break;
    case SH_GANG:
        if (g->events & (EV_SCRAPE | EV_SMASH) && g->t > w->from - 6) w->clean = false;
        if (!w->told && w->from - g->t < 120) { w->told = true; show_say(g, SAY_GANG, 0); }
        if (g->t > w->to) { if (w->clean) show_say(g, SAY_PASSED, GANG_PAY); w->kind = SH_NONE; w->told = false; show_over(g); }
        break;
    case SH_BOSS:
        if (g->t > w->from && g->y > 2.4f) w->ride += (game_velocity(g) - TRAFFIC_SPEED) * dt;
        if (g->t > w->to) {
            if (g->y > 2.4f && w->ride > 0.7f * (w->to - w->from)) { g->bosses++; show_say(g, SAY_CLIMBED, BOSS_PAY); }
            w->kind = SH_NONE;
            show_over(g);
        }
        break;
    default: break;
    }
}
