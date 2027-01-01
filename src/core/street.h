/* What makes the road alive, included by game.c: indicators and brakes of the traffic, horns, the toll gate, the road blocks and
 * the rams of the police. Signals only change where a vehicle is while it is far away: when the player gets there it stands where
 * its row wants it, so the way through (tests/test_ways.c) is the same as without them. */

/* ---- indicators and brakes ---------------------------------------------------------- */
#define SIGNAL_CLEAR 0.95f    /* seconds before the player gets there when all is over */
#define WAITING 1e9f          /* turn_at, brake_at: planned, starts when the player comes near enough to see it */
static float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
float obstacle_lead(const Obstacle *o, float time) { return o->brake_at > 0 && o->fly <= 0 ? BRAKE_LEAD * (1 - smooth((time - o->brake_at) / BRAKE_TIME)) : 0; }
int obstacle_signal(const Obstacle *o, float time) {
    if (!o->signals || o->fly > 0 || time < o->turn_at - SIGNAL_LEAD || time > o->turn_at + SIGNAL_TURN) return 0;
    return o->to_x < o->from_x ? -1 : 1;
}
bool obstacle_brakes(const Game *g, const Obstacle *o) {
    if (o->fly > 0) return false;
    if (o->brake_at > 0 && g->time > o->brake_at - 0.15f && g->time < o->brake_at + BRAKE_TIME) return true;
    for (int i = 0; i < MAX_SITE; i++) /* something closes the road ahead of it */
        if (g->site[i].on && g->site[i].s > o->s && g->site[i].s - o->s < 90) return true;
    return false;
}
static bool lane_clear(const Game *g, const Obstacle *me, float x, float ahead) {
    float hl = obstacle_shape(me)->hl;
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *q = &g->ob[i];
        if (!q->type || q == me) continue;
        float d = q->s - me->s, room = hl + obstacle_shape(q)->hl + 4;
        if (d > room + ahead || d < -room) continue;
        if (q->kind == K_LOG || q->kind == K_TAXI || q->kind == K_BOSO || q->kind == K_CRATE) return false; /* these move, or lie across */
        if (fabsf(q->x - x) < 2 || (q->signals && (fabsf(q->from_x - x) < 2 || fabsf(q->to_x - x) < 2))) return false;
    }
    return true;
}
/* Each new vehicle once. Nothing here draws from g->rng: a run is the same with or without signals. */
static void plan_signals(Game *g) {
    float fast = g->speed * TURBO_SPEED - TRAFFIC_SPEED;
    for (int i = 0; i < MAX_OB; i++) {
        Obstacle *o = &g->ob[i];
        if (!o->type || o->planned) continue;
        o->planned = true;
        if (o->type == OB_RAMP || (o->kind && o->kind != K_POUET && o->kind != K_ESTATE && o->kind != K_LAND && o->kind != K_DEKO && o->kind != K_CARGO)) continue;
        u32 h = hash_u32(g->route ^ (u32)(int)(o->s * 8) * 2654435761u);
        float left = (o->s - g->t) / fast - SIGNAL_CLEAR;
        if (h % 100 < 30) {
            if (left < SIGNAL_TURN + 0.5f) continue; /* too fast to see it */
            int lane = lane_at(o->x), from = lane + (h >> 16 & 1 ? 1 : -1);
            for (int k = 0; k < 2; k++, from = 2 * lane - from) {
                if (from < 0 || from >= LANES || !lane_clear(g, o, lane_x(from), 0)) continue;
                o->signals = true; o->from_x = lane_x(from); o->to_x = o->x; o->turn_at = WAITING; o->x = o->from_x;
                break;
            }
        } else if (h % 100 < 48 && left > BRAKE_TIME + 0.3f && lane_clear(g, o, o->x, BRAKE_LEAD)) o->brake_at = WAITING;
    }
}
static void start_signals(Game *g) {
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12);
    for (int i = 0; i < MAX_OB; i++) {
        Obstacle *o = &g->ob[i];
        if (!o->type || (o->brake_at < WAITING && (!o->signals || o->turn_at < WAITING))) continue;
        float left = (o->s - g->t) / rel - SIGNAL_CLEAR - 0.05f * (float)(o->color % 8); /* never the same moment */
        if (o->signals && left < SIGNAL_TURN + SIGNAL_LEAD) o->turn_at = g->time + fmaxf(0, fminf(SIGNAL_LEAD, left - SIGNAL_TURN));
        if (o->brake_at >= WAITING && left < BRAKE_TIME) o->brake_at = g->time;
    }
}

/* ---- horns -------------------------------------------------------------------------- */
int obstacle_horn(const Obstacle *o) {
    switch (o->kind) {
    case K_POUET: case K_SWEET: return HN_TINY;
    case K_BOSO: case K_BIKE: return HN_TUNE;
    case K_DEKO: case K_BOSS_BOX: case K_BOSS_CAB: case K_BOSS_RAMP: return HN_SHOW;
    default: return o->type == OB_SEDAN ? HN_CAR : HN_TRUCK;
    }
}
static void honk(Game *g, Obstacle *o) {
    if (o->honked || g->horn_wait > 0 || obstacle_still(o) || o->kind == K_CRATE || o->kind == K_LOG || obstacle_shape(o)->base > 0) return;
    o->honked = true;
    g->horn = (u8)obstacle_horn(o);
    g->horn_wait = 0.9f;
    g->events |= EV_HONK;
}
static void step_horns(Game *g, float dt) {
    g->horn_wait -= dt;
    if (g->y > 1 || g->exit.state == EX_ON) return;
    for (int i = 0; i < MAX_OB; i++) {
        Obstacle *o = &g->ob[i];
        if (!o->type || o->fly > 0 || o->honked) continue;
        float dz = o->s + obstacle_shape(o)->hl - g->t, dx = o->x - g->x;
        if (dz > -PLAYER_HL || dz < -9) continue;
        if (fabsf(dx) < 1.5f && dx * g->vx > 3) honk(g, o);                 /* the car cuts in front of it */
        else if (dz > -PLAYER_HL - 1.5f && fabsf(dx) < obstacle_shape(o)->hw + PLAYER_HW + 0.28f && o->color % 2) honk(g, o); /* or shaves it */
    }
}

/* ---- toll gate and road block: they stand still, like the road works ------------------------ */
/* where on the highway something at s stands, and whether it has room there: no tunnel, no great bridge */
static bool open_road(const Game *g, float s, int around) {
    int seg = (int)((g->dist + s - g->t) / SEG_LEN) - g->exit.shift, at = route_at(seg);
    if (at < around || at > LEG_LEN - TUNNEL_LEN - around) return false;
    return travel_stop(g, route_leg(seg)).place != PL_SEA || at + around < SEA_BRIDGE_FROM || at > SEA_BRIDGE_TO + around;
}
static bool sites_free(const Game *g) { for (int i = 0; i < MAX_SITE; i++) if (g->site[i].on) return false; return true; }
/* as in spawn_works: where the still thing starts so that the player meets it at `at` */
static float still_start(const Game *g, float at) { return at + TRAFFIC_SPEED * (at - g->t) / (g->speed - TRAFFIC_SPEED); }
static float still_length(const Game *g, float s, float first, float at, float rel, float after) {
    float seen = first - TRAFFIC_SPEED * fmaxf(first - g->t - WORKS_SEEN, 0) / (g->speed * TURBO_SPEED * 1.05f) + 10;
    return fmaxf(seen + rel * 0.6f, at + rel * after * breath(rel)) - s;
}
/* Four lanes: the express lane gives a turbo, another is open with coins in it, two are shut by a bar. A bar costs what a crate
 * costs (nobody has paid: the police come), and can be jumped, or passed flat. */
static float spawn_toll(Game *g, float s, float rel) {
    float at = s + rel * 0.6f * breath(rel), first = still_start(g, at);
    int shut[LANES], n = 0, open = g->last_open, fast;
    if (!open_road(g, first, 8)) return 0;
    do fast = rng_int(&g->rng, LANES); while (fast == open);
    if (chance(g, 0.5f)) { /* the free lane is not always straight ahead */
        int to = open + (chance(g, 0.5f) ? 1 : -1);
        if (to >= 0 && to < LANES && to != fast) open = to;
    }
    for (int l = 0; l < LANES; l++) if (l != fast && l != open) shut[n++] = l;
    for (int k = 0; k < n; k++) add_kind(g, OB_SEDAN, K_BAR, first - 1.0f, lane_x(shut[k]));
    for (int k = 0; k < 8; k++) still_coin(g, first - 12 + 3.4f * (float)k, lane_x(open), 0.6f, 1);
    for (int i = 0; i < MAX_SITE; i++) if (!g->site[i].on) { g->site[i] = (Site){ .on = true, .free = (u8)(1 << open), .s = first, .what = SITE_TOLL, .fast = (u8)fast }; break; }
    g->last_open = open;
    g->next_toll = g->time + 42 + 22 * rng_float(&g->rng);
    if (g->next_works < g->time + 9) g->next_works = g->time + 9;
    return still_length(g, s, first, at, rel, 1.7f); /* time to come back from the express lane, faster */
}
/* Patrol cars across the lanes and riot buses; one lane or two stay open, or can be jumped. */
static float spawn_block(Game *g, float s, float rel, float hard) {
    float v = g->speed, at = s + rel * 0.6f * breath(rel), first = still_start(g, at), seen_for = WORKS_SEEN / (v * TURBO_SPEED);
    int reach = lanes_in(g, seen_for), near = lanes_in(g, fminf(seen_for, 1.5f)), mark = -1;
    if (!open_road(g, first, 3)) return 0;
    works_line(g, first, false, v, (1 << LANES) - 1, reach, near, hard > 0.7f && chance(g, 0.4f) ? 1 : chance(g, 0.4f) ? 3 : 0);
    for (int i = 0; i < MAX_SITE; i++) if (g->site[i].on && g->site[i].s == first) { g->site[i].what = SITE_BLOCK; mark = i; }
    if (mark < 0) return 0;
    for (int i = 0; i < MAX_OB; i++) {
        Obstacle *o = &g->ob[i];
        if (!o->type || o->s != first) continue;
        if (o->kind == K_TRENCH) o->kind = K_BLOCK_CAR;
        else if (o->kind == K_WORKS) { bool car = chance(g, 0.45f); o->type = car ? OB_SEDAN : OB_TRUCK; o->kind = car ? K_BLOCK_CAR : K_BLOCK_BUS; }
    }
    g->block = 2;
    if (g->next_works < g->time + 9) g->next_works = g->time + 9;
    return still_length(g, s, first, at, rel, 1.15f);
}

/* ---- the chase ----------------------------------------------------------------------- */
static void say(Game *g, int what, float sec) { g->popup = sec; g->popup_type = what; }
static void lost_them(Game *g, int what) {
    g->shaken += g->chase > 1 ? 2 : 1; /* two patrol cars from the second chase on */
    g->police = 0; g->block = 0;
    if (g->ram) { g->ram = 0; g->ram_t = 0; }
    say(g, what, 1.6f);
}
/* A scrape starts a chase. The first is short. In the next ones, and in a long run, the police ram, then close the road. */
static void start_chase(Game *g) {
    g->chase++;
    int level = g->chase + (g->time > 75) + (g->time > 200);
    g->police = g->chase_len = game_police_time(g) + (level < 2 ? 0 : level == 2 ? 4 : 7);
    g->block = level >= 3 && g->exit.state == EX_NONE ? 1 : 0;
    g->ram = 0; g->ram_t = level >= 2 ? 1.6f : 1e9f;
}
static bool zone_clear(const Game *g, float x, float wide, float from, float to) {
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        if (!o->type || o->fly > 0) continue;
        float dz = o->s - g->t, hl = obstacle_shape(o)->hl;
        if (dz + hl > from && dz - hl < to && fabsf(o->x - x) < wide + obstacle_shape(o)->hw) return false;
    }
    return true;
}
/* A patrol car comes up beside the player (1), hangs there with its lamps on that side (2), then throws itself across (3). It only
 * dares where the road is free, so a hit pushes the car one lane away and never into something it could not avoid. Whoever has
 * moved away, or jumps, sees it hit the rail (4). It falls back as soon as traffic comes (5). */
static void step_ram(Game *g, float dt) {
    float rel = game_velocity(g) - TRAFFIC_SPEED;
    g->ram_t -= dt;
    switch (g->ram) {
    case RAM_NONE:
        if (g->police <= 0.5f || g->ram_t > 0 || !sites_free(g) || g->exit.state != EX_NONE || !g->grounded || g->y > 0.5f) return;
        for (int k = 0; k < 2; k++) {
            float side = (k ^ (g->x > 0)) ? 1.0f : -1.0f, x = g->x + side * RAM_GAP;
            if (fabsf(x) > ROAD_HALF || !zone_clear(g, x, 0.9f, -8, rel * (RAM_COME + RAM_WAIT + 0.2f))) continue;
            g->ram = RAM_COMES; g->ram_t = RAM_COME; g->ram_side = side; g->ram_x = g->x * 0.8f; g->ram_s = -5.6f;
            return;
        }
        g->ram_t = 0.2f;
        return;
    case RAM_COMES:
    case RAM_WAITS:
        g->ram_x += clampf(clampf(g->x + g->ram_side * RAM_GAP, -ROAD_HALF, ROAD_HALF) - g->ram_x, -5 * dt, 5 * dt);
        g->ram_s += (((g->ram_x - g->x) * g->ram_side > 1.9f ? 0.4f : -5.6f) - g->ram_s) * clampf(6 * dt, 0, 1); /* first aside, then forward */
        if (!zone_clear(g, g->ram_x, 0.9f, -3, rel * 0.35f) || g->exit.state != EX_NONE || g->police <= 0 || (g->ram == RAM_WAITS && (g->ram_x - g->x) * g->ram_side < 1.7f)) { g->ram = RAM_BACK; g->ram_t = 0.8f; return; }
        if (g->ram_t > 0) return;
        if (g->ram == RAM_COMES) { g->ram = RAM_WAITS; g->ram_t = RAM_WAIT; return; }
        if (!zone_clear(g, g->x - g->ram_side * 1.7f, 2.5f, -2, rel * 0.95f)) { /* waits for a better moment */
            if (g->ram_t < -1.6f) { g->ram = RAM_BACK; g->ram_t = 0.8f; }
            return;
        }
        g->ram = RAM_LUNGE; g->ram_t = 0.45f;
        g->events |= EV_LUNGE;
        return;
    case RAM_LUNGE:
        g->ram_x -= g->ram_side * 13 * dt;
        if (fabsf(g->ram_x - g->x) < 1.65f && g->y < 1.1f) {
            if (g->invuln <= 0) {
                g->vx = -g->ram_side * 11;
                g->shake = 0.6f; g->invuln = 0.7f; g->speed_mul *= 0.93f;
                sparks(g, g->x + g->ram_side * 0.9f, 0.5f, 0.3f, 14, (Rgb){ 255, 170, 40 });
                g->events |= EV_SMASH;
            }
            g->ram = RAM_BACK; g->ram_t = 1.0f;
        } else if (g->ram_t <= 0 || fabsf(g->ram_x) > ROAD_HALF) { /* missed */
            g->ram = RAM_OUT; g->ram_t = 1.3f;
            sparks(g, g->ram_x, 0.5f, g->ram_s, 16, (Rgb){ 255, 220, 120 });
            g->events |= EV_RAIL; /* not EV_SCRAPE: the player has touched nothing */
            game_earn(g, 100); g->shaken++;
            say(g, PW_DODGED, 1.4f);
        }
        return;
    case RAM_OUT: g->ram_s -= (6 + 22 * (1.3f - g->ram_t)) * dt; break;
    case RAM_BACK:
        g->ram_s += (-5.6f - g->ram_s) * clampf(5 * dt, 0, 1);
        g->ram_x += clampf((g->ram_s < -4.2f ? g->x * 0.8f : g->x + g->ram_side * 2.7f) - g->ram_x, -5 * dt, 5 * dt);
        break;
    }
    if (g->ram_t <= 0) {
        if (g->ram == RAM_OUT) g->police_near = 0; /* another one comes */
        g->ram = RAM_NONE; g->ram_t = 0.6f + 1.0f * rng_float(&g->rng);
    }
}
static void step_chase(Game *g, float dt) {
    step_ram(g, dt);
    if (g->police <= 0) return;
    if (g->exit.state == EX_ON) { lost_them(g, PW_LOST); return; } /* a side road is a good place to hide */
    g->police -= dt;
    bool ahead = false;
    for (int i = 0; i < MAX_SITE; i++) ahead |= g->site[i].on && g->site[i].what == SITE_BLOCK && !g->site[i].passed;
    if (ahead) g->police = fmaxf(g->police, 1); /* it ends at the road block */
    else if (g->block == 2) g->block = 0;
    if (g->police <= 0) lost_them(g, PW_LOST);
}

/* ---- passing the gates ------------------------------------------------------------------ */
static void take_power(Game *g, int type);
static void step_sites(Game *g) {
    for (int i = 0; i < MAX_SITE; i++) {
        Site *w = &g->site[i];
        if (!w->on || w->what == SITE_WORKS || g->exit.state == EX_ON) continue;
        float dz = w->s - g->t, v = game_velocity(g);
        if (!w->told && dz < fminf(v * 3.2f, 200)) { w->told = true; if (w->what == SITE_BLOCK) say(g, PW_BLOCK, 1.8f); }
        if (w->what == SITE_TOLL && fabsf(dz) < TOLL_HL && g->y < 2.3f) { /* the islands lead into the lanes, they never stop the car */
            float c = lane_x(lane_at(g->x)), d = g->x - c, most = TOLL_FREE;
            if (fabsf(d) > most) {
                float to = c + (d > 0 ? most : -most);
                if (fabsf(d) > most + 0.25f && g->invuln <= 0) sparks(g, g->x + (d > 0 ? 0.8f : -0.8f), 0.4f, 1, 2, (Rgb){ 255, 220, 120 });
                g->x += (to - g->x) * 0.4f;
                if (g->vx * d > 0) g->vx = 0;
            }
        }
        if (dz > 0 || w->passed) continue;
        w->passed = true;
        if (w->what == SITE_BLOCK) {
            if (g->police > 0) { game_earn(g, 300); lost_them(g, PW_LOST); g->events |= EV_POWER; }
        } else if (lane_at(g->x) == w->fast && g->y < 4) take_power(g, PW_TURBO);
        else if (w->free >> lane_at(g->x) & 1) g->events |= EV_TOLL;
    }
}
