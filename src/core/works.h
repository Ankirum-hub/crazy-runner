/* Road works, included by game.c: they block the lanes and stand still, unlike everything else on the road. */
static void still_coin(Game *g, float s, float x, float y, int value) {
    add_coin(g, s, x, y, value);
    for (int i = 0; i < MAX_COIN; i++) if (g->coin[i].on && g->coin[i].s == s && g->coin[i].x == x) g->coin[i].still = true;
}
/* How many lanes a driver has time to cross: `sec` seconds, less the time to understand and to straighten up. */
static int lanes_in(const Game *g, float sec) {
    float one = 0.16f + LANE_W / (10.5f * car_turn(g->car));
    return (int)clampf((sec - 0.75f) / one, 0, LANES - 1);
}
/* One line of works across the whole road. Bit l of `from`: the driver may come from lane l. The way through (one lane or
 * two side by side) is never more than `reach` lanes away from any of them, nor `near` lanes from g->last_open; without
 * the time to change lane, every lane has its way through. how: 0 a free lane, 1 jump, 2 pass under, 3 one of each.
 * Returns the lanes of the way through; g->last_open becomes one of them. */
static int works_line(Game *g, float s, bool first, float v, int from, int reach, int near, int how) {
    int way = 0, free = 0;
    for (int tries = 0; tries < 40 && !way; tries++) {
        int wide = how == 3 || rng_int(&g->rng, 3) == 0 ? 2 : 1, l = rng_int(&g->rng, LANES + 1 - wide), far = 0;
        for (int k = 0; k < LANES; k++)
            if (from >> k & 1) {
                int d = k < l ? l - k : k >= l + wide ? k - (l + wide - 1) : 0;
                if (k == g->last_open) d += reach - near;
                if (d > far) far = d;
            }
        if (far <= reach) way = ((1 << wide) - 1) << l;
    }
    if (!way) { way = (1 << LANES) - 1; if (!how) how = 3; }
    int turn = rng_int(&g->rng, 2);
    for (int l = 0; l < LANES; l++) {
        float x = lane_x(l);
        if (!(way >> l & 1)) {
            Obstacle *o = add_kind(g, OB_TRUCK, K_WORKS, s, x);
            int left = LANES, right = LANES;
            for (int k = 0; k < LANES; k++) if (way >> k & 1) { if (k < l) left = l - k; else if (k - l < right) right = k - l; }
            o->from_x = left < right ? -1 : right < left ? 1 : 0;
            continue;
        }
        int what = how == 3 ? 1 + ((l + turn) & 1) : how;
        if (what == 1) {
            float up = JUMP_V, half = up / GRAVITY;
            add_kind(g, OB_SEDAN, K_TRENCH, s, x);
            for (int k = -2; k <= 2; k++) {
                float t = (float)k * half * 0.42f;
                still_coin(g, s + t * v, x, 0.6f + up * up / (2 * GRAVITY) - 0.5f * GRAVITY * t * t, 1);
            }
        } else {
            if (what == 2) add_kind(g, OB_PICKUP, K_PIPE, s, x);
            else free |= 1 << l;
            for (int k = -2; k <= 2; k++) still_coin(g, s + 3.0f * (float)k, x, what == 2 ? 0.35f : 0.6f, 1);
        }
    }
    for (int i = 0; i < MAX_SITE; i++) if (!g->site[i].on) { g->site[i] = (Site){ .on = true, .first = first, .free = (u8)free, .s = s }; break; }
    while (!(way >> g->last_open & 1)) g->last_open = rng_int(&g->rng, LANES);
    return way;
}
/* Is an exit too close to the place where works of this row would stand, with their second line and the coins behind them? */
static bool works_blocked(const Game *g, float s, float rel) {
    float v = game_velocity(g), at = s + rel * 0.45f * 1.3f;
    return exit_near(g, v * ((at - g->t) / fmaxf(rel, 1) + 3.2f) + 70);
}
/* Road works come towards the traffic. The player gets there at `at` (traffic frame), after `t` seconds, so they start
 * 10 * t metres further. The vehicles before them are overtaken by then; those after them start beyond the place where the
 * works come into view, even with the turbo: nobody is ever seen driving through. Returns the length of the row. */
static float spawn_works(Game *g, float s, float rel, float hard) {
    float v = g->speed, at = s + rel * 0.45f * breath(rel), t = (at - g->t) / (v - TRAFFIC_SPEED), first = at + TRAFFIC_SPEED * t;
    float gap = v * 2.1f, last = first, end = at; /* gap: 1.5 s with the turbo */
    float seen_for = WORKS_SEEN / (v * TURBO_SPEED), clear_for = 1.45f + 0.4f * (1 - hard); /* seconds: in sight, and since the last vehicle */
    int reach = lanes_in(g, seen_for), near = lanes_in(g, fminf(seen_for, clear_for));
    g->last_works = (g->last_works + 1 + rng_int(&g->rng, hard > 0.4f ? 3 : 2)) % (hard > 0.4f ? 4 : 3); /* never the same twice in a row */
    int how = g->last_works, way = works_line(g, first, true, v, (1 << LANES) - 1, reach, near, how);
    if (rng_float(&g->rng) < 0.55f * hard) { /* a second line, one lane away at most */
        last += gap;
        end += gap * (v - TRAFFIC_SPEED) / v;
        works_line(g, last, false, v, way, 1, 1, (how + 1 + rng_int(&g->rng, 2)) % 3);
    }
    /* where the last line stands when it comes into view */
    float seen = last - TRAFFIC_SPEED * fmaxf(last - g->t - WORKS_SEEN, 0) / (v * TURBO_SPEED * 1.05f) + 10;
    /* the road is clear behind the works: coins from one side to the other */
    float phase = rng_float(&g->rng) * 6.28f;
    for (int k = 0; k < 14; k++)
        still_coin(g, last + v * 0.9f + 4.2f * (float)k, sinf(phase + (float)k * 0.32f) * lane_x(LANES - 1), 0.6f, 1);
    g->next_works = g->time + 17 + 9 * rng_float(&g->rng);
    return fmaxf(seen + rel * 0.6f, end + rel * 1.15f * breath(rel)) - s; /* the next row may put a vehicle 0.55 s before its start */
}
static void stand_still(Game *g, float dt) {
    float back = TRAFFIC_SPEED * dt;
    for (int i = 0; i < MAX_OB; i++) if (g->ob[i].type && obstacle_still(&g->ob[i])) g->ob[i].s -= back;
    for (int i = 0; i < MAX_COIN; i++) if (g->coin[i].on && g->coin[i].still) g->coin[i].s -= back;
    bool any = false;
    for (int i = 0; i < MAX_SITE; i++) {
        Site *w = &g->site[i];
        if (!w->on) continue;
        w->s -= back;
        any |= w->on = w->s - g->t > -30;
    }
    if (!any) return;
    /* After a crash the player no longer moves, but the traffic does: it queues up before the works. Out of sight, vehicles and
     * works still pass through each other: see spawn_works. */
    bool held[MAX_OB] = { false };
    for (bool more = true; more;) {
        more = false;
        for (int i = 0; i < MAX_OB; i++) {
            const Obstacle *o = &g->ob[i];
            if (!o->type || o->fly > 0 || held[i] || obstacle_still(o)) continue;
            float front = o->s + obstacle_shape(o)->hl;
            for (int k = 0; k < MAX_OB && !held[i]; k++) {
                const Obstacle *q = &g->ob[k];
                bool works = obstacle_still(q);
                if (!q->type || q->fly > 0 || q->s <= o->s || (works && q->s - g->t > WORKS_SEEN) || (!works && (!held[k] || fabsf(q->x - o->x) > 2))) continue;
                if (front > q->s - obstacle_shape(q)->hl - (works ? 4.0f : 2.0f)) more = held[i] = true;
            }
        }
    }
    for (int i = 0; i < MAX_OB; i++) if (held[i]) { g->ob[i].s -= back; g->held++; }
}
