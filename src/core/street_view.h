/* Indicators, the toll gate, the road block, the chase and the accidents; included by view.c after works_view.h. Rules: street.h, crash.h. */
#define AMBER_RGB (Rgb){ 255, 150, 30 }
#define EXPRESS_RGB (Rgb){ 186, 110, 255 }
static void at_side(const Node *n, float x, float y, float r, Rgb c, int alpha) { float e[3]; at(n, x, y, e); glow(e, r, c, alpha); }

/* what the lamps of a vehicle say: it turns, it brakes. hl, lx, ly: its half length and tail lamps */
static void vehicle_lamps(const Game *g, const Obstacle *o, float s, float hl, float lx, float ly) {
    int turn = obstacle_signal(o, g->time);
    bool upset = o->bumped && o->honked && o->type == OB_SEDAN; /* somebody has jumped on its roof: all four */
    float far = s * 0.008f;
    if ((turn || upset) && fmodf(g->time * 1.7f + 0.2f, 1) < 0.55f)
        for (int d = -1; d <= 1; d += 2) {
            if (!upset && d != turn) continue;
            Node rear = sample(s - hl - 0.16f);
            at_side(&rear, o->x + (float)d * (lx + 0.12f), ly + 0.02f, 1.15f + far, AMBER_RGB, 255);
            at_side(&rear, o->x + (float)d * (lx + 0.12f), ly + 0.02f, 0.30f + far * 0.5f, (Rgb){ 255, 236, 170 }, 255);
            if (s < 90) { layer = L_BEAM; lay(s - hl - 2.0f, s - hl + 1.6f, o->x + (float)d * (lx + 0.9f) - 1.1f, o->x + (float)d * (lx + 0.9f) + 1.1f, 0.045f, UV(POOL), AMBER_RGB, 120, 1); }
        }
    if (obstacle_brakes(g, o)) {
        Node rear = sample(s - hl - 0.14f);
        for (int d = -1; d <= 1; d += 2) { at_side(&rear, o->x + (float)d * lx, ly, 0.95f + far, (Rgb){ 255, 40, 30 }, 255); at_side(&rear, o->x + (float)d * lx, ly, 0.34f + far * 0.5f, (Rgb){ 255, 190, 170 }, 255); }
        if (s < 100) { layer = L_BEAM; lay(s - hl - 5, s - hl + 0.4f, o->x - 1.9f, o->x + 1.9f, 0.045f, UV(POOL), (Rgb){ 255, 40, 36 }, 110, 1); }
    }
}
static void build_toll(const Game *g, const Site *w) {
    float s = w->s - g->t;
    if (s > WORKS_SEEN || s < -14) return;
    static const Rgb LAMP_ = { 255, 236, 190 }, RED_ = { 255, 60, 50 }, GREEN_ = { 70, 255, 150 };
    int fade = s < 170 ? 255 : (int)(255 * (WORKS_SEEN - s) / 60);
    road_arrows(g, s - 2, lane_x(w->fast), EXPRESS_RGB);
    add(M_TOLL, s, 0, 0, PLAIN);
    Node n = sample(s - 4.0f);
    for (int l = 0; l < LANES; l++) {
        bool open = w->free >> l & 1, fast = l == w->fast;
        float x = lane_x(l);
        add(fast ? M_TOLL_FAST : open ? M_TOLL_OPEN : M_TOLL_SHUT, s, x, 0, PLAIN);
        if (s > 5) at_side(&n, x, 4.75f, 1.9f + s * 0.006f, fast ? EXPRESS_RGB : open ? GREEN_ : RED_, fade * 80 / 255);
        if (s > 0) { layer = L_BEAM; lay(s - 5, s + 5, x - 1.7f, x + 1.7f, 0.04f, UV(POOL), fast ? EXPRESS_RGB : LAMP_, fade * 110 / 255, 3); }
        if (!open && !fast) continue; /* its bar is an obstacle */
        Pose p = PLAIN; /* the other bars go up in time */
        float up = (70 - s) / 30;
        p.roll = 1.45f * (up < 0 ? 0 : up > 1 ? 1 : up);
        add(M_TOLL_BAR, s - 1.0f, x - 1.45f, 1.02f, p);
    }
}
static void build_block(const Game *g, const Site *w) { /* flares on the road before the patrol cars */
    float s = w->s - g->t;
    if (s > WORKS_SEEN || s < -8) return;
    for (int k = 0; k < 7; k++) {
        float x = -EDGE + 1.0f + (2 * EDGE - 2) / 6 * (float)k, z = s - 5 - 1.6f * (float)(k & 1);
        int l = lane_at(x);
        if (z < 0 || (w->free >> l & 1 && fabsf(x - lane_x(l)) < 1.5f)) continue;
        Node n = sample(z);
        at_side(&n, x, 0.15f, 0.7f + s * 0.006f + 0.12f * sinf(g->state_time * 13 + (float)k * 2), (Rgb){ 255, 60, 80 }, 220);
        add(M_CONE, z + 0.6f, x, 0, PLAIN);
    }
}
static void block_lamps(const Game *g, const Obstacle *o, float s) { /* no vehicle flashes more than three times a second */
    bool left = ((int)(g->state_time * 5) + o->color) & 1, bus = o->kind == K_BLOCK_BUS;
    Node n = sample(s + (bus ? -2.4f : 0));
    float far = s * 0.012f, w = bus ? 0.62f : 0.30f;
    at_side(&n, o->x + (left ? -w : w), bus ? 3.12f : 1.42f, 1.3f + far, (Rgb){ 255, 40, 36 }, 255);
    if (s < 120) { layer = L_BEAM; lay(s - 9, s + 1, o->x - 2.4f, o->x + 2.4f, 0.045f, UV(POOL), (Rgb){ 255, 40, 36 }, left ? 110 : 60, 2); }
}
/* The patrol cars: one behind, a second one from the second chase on; the first comes forward to ram. */
static void patrol_car(const Game *g, float s, float x, float yaw, bool left) {
    static const Rgb SHADE = { 12, 10, 28 };
    Pose q = PLAIN;
    q.yaw = yaw;
    shadow(s, x, 0.04f, 0.95f, 2.2f, SHADE);
    add(M_POLICE, s, x, 0, q);
    Node m = sample(s - 0.55f);
    at_side(&m, x + (left ? -0.28f : 0.28f), 1.38f, 1.15f, (Rgb){ 255, 40, 36 }, 255); at_side(&m, x + (left ? -0.28f : 0.28f), 1.38f, 0.42f, (Rgb){ 255, 200, 180 }, 255);
    layer = L_BEAM;
    lay(s - 4, s + 9, x + (left ? -5 : -1), x + (left ? 1 : 5), 0.05f, UV(POOL), (Rgb){ 255, 40, 36 }, 90, 2);
    (void)g;
}
static void build_police(const Game *g) {
    if (g->police_near <= 0.01f) return;
    bool left = (int)(g->state_time * 5) & 1; /* less than three flashes a second. Turning red lamps, as on Japanese patrol cars */
    float s = -20 + 14.4f * g->police_near, x = g->x * 0.8f + sinf(g->state_time * 2.3f) * 0.5f, yaw = cosf(g->state_time * 2.3f) * 0.05f + g->yaw * 0.5f;
    if (g->ram && g->state == ST_PLAY) {
        float d = g->ram_side, out = 1.3f - g->ram_t;
        patrol_car(g, g->ram_s, g->ram_x, g->ram == RAM_LUNGE ? -d * 0.32f : g->ram == RAM_OUT ? -d * (0.3f + out * 5) : g->ram == RAM_WAITS ? d * 0.06f : 0, left);
        if (g->ram == RAM_WAITS) { /* the lane it is after, on the road: arrows from its side */
            layer = L_WORLD;
            for (int k = 0; k < 3; k++) {
                float at_x = g->ram_x - d * (1.3f + 0.75f * (float)k), z = 6.5f, p[4][3];
                if ((int)(g->state_time * 8) % 3 != k) continue;
                Node a = sample(z), b = sample(z + 1.2f), c = sample(z + 2.4f);
                at(&a, at_x, 0.06f, p[0]); at(&b, at_x - d * 0.8f, 0.06f, p[1]); at(&c, at_x, 0.06f, p[2]); at(&b, at_x - d * 0.25f, 0.06f, p[3]);
                quad(p[0], p[1], p[2], p[3], RED);
            }
        }
    } else patrol_car(g, s, x, yaw, left);
    if (g->chase > 1) { float side = g->ram ? g->ram_side : g->x > 0 ? 1.0f : -1.0f; patrol_car(g, s - 1.7f - 0.4f * sinf(g->state_time * 1.7f), fmaxf(-ROAD_HALF, fminf(ROAD_HALF, g->x * 0.8f - side * 2.5f)), yaw, !left); }
}

/* ---- accidents --------------------------------------------------------------------------- */
static float chaos(int k, int j) { return (float)(hash_u32((u32)(k * 31 + j * 977 + 5)) >> 8 & 1023) / 1023; }
/* piece k thrown up at time 0 from the place of the accident: where it is now. It bounces once and lies still. */
static float thrown(int k, float t, float *s, float *x, float *y) {
    float vy = 5 + 5 * chaos(k, 1), land = (vy + sqrtf(vy * vy + 2 * 15 * 0.9f)) / 15, u = t < land ? t : land + (t - land) * 0.35f;
    if (u > land + 0.35f) u = land + 0.35f;
    *s += (chaos(k, 2) - 0.62f) * 5 * u; *x += (chaos(k, 3) - 0.5f) * 6.5f * u;
    float f = (t - land) / 0.45f;
    *y = t < land ? 0.9f + vy * t - 7.5f * t * t : f < 1 ? 1.3f * f * (1 - f) : 0;
    return u;
}
static void build_crash(const Game *g, const Mat34 *car) {
    if (g->state != ST_DEAD || g->end != END_CRASH) return;
    const float t = g->state_time;
    const Obstacle *o = &g->ob[g->hit_ob];
    float e[3];
    int mesh = 0, n = 0;
    float size = 1;
    switch (g->hit_kind) {
    case K_CARGO: mesh = M_CRATE; n = 9; size = 0.8f; break;
    case K_SWEET: mesh = M_POTATO; n = 12; size = 1.7f; break;
    case K_WORKS: case K_BLOCK_BUS: case K_BLOCK_CAR: case K_TRENCH: mesh = M_CONE; n = 6; break;
    case K_LOGS: mesh = M_LOG; n = 5; break;
    default: break;
    }
    for (int k = 0; k < n; k++) {
        float s = 1.8f, x = g->x, y, u = thrown(k, t - 0.03f * (float)k < 0 ? 0 : t - 0.03f * (float)k, &s, &x, &y);
        Pose p = { chaos(k, 4) * 6 + u * 5, y > 0 ? u * (4 + 6 * chaos(k, 5)) : 0, 0, size, size, size };
        if (mesh == M_LOG) { p.sx = 0.17f; p.sy = p.sz = 0.85f; y += 0.28f; }
        if (mesh == M_POTATO) y += 0.2f;
        add(mesh, s, x, y, p);
    }
    layer = L_GLOW;
    if (g->hit_kind == K_DEKO) for (int k = 0; k < 16; k++) { /* its neon tubes burst */
        static const Rgb NEON[4] = { { 255, 80, 180 }, { 80, 220, 255 }, { 255, 226, 80 }, { 150, 110, 255 } };
        float s = 1.8f, x = g->x, y, again = fmodf(t + 0.13f * (float)(k % 5), 1.3f);
        thrown(k + 20 * (int)(t / 1.3f), again, &s, &x, &y);
        Node m = sample(s);
        at(&m, x, y + 1.2f, e); sprite(e, 0.55f * (1.3f - again), 0.55f * (1.3f - again), t * 5 + (float)k, UV(STAR), NEON[k & 3], 255);
    }
    if (g->hit_kind == K_COACH && o->type) for (int k = 0; k < 2; k++) { /* everybody takes a photograph */
        int shot = (int)(t * 2.4f + 0.5f * (float)k);
        float since = t * 2.4f + 0.5f * (float)k - (float)shot;
        if (since > 0.25f) continue;
        Node m = sample(o->s - g->t - 7.6f);
        at(&m, o->x + (chaos(shot, k) - 0.5f) * 1.9f, 2.1f + 0.5f * chaos(shot, 7), e);
        glow(e, 0.9f, (Rgb){ 235, 240, 255 }, 230); sprite(e, 0.7f, 0.7f, 0, UV(STAR), WHITE, 255);
    }
    layer = L_SMOKE;
    if (g->hit_kind == K_TANKER || g->hit_kind == K_FARM) for (int k = 0; k < 12; k++) { /* foam from the tank, or what the sprayer carried */
        float a = (float)k * 2.4f, u = fminf(1, t * 1.6f - 0.04f * (float)k);
        if (u <= 0) continue;
        Node m = sample(0.4f + sinf(a) * 2.6f * u);
        at(&m, g->x + cosf(a) * 2.2f * u, 0.35f + 0.5f * chaos(k, 1) + 0.12f * sinf(t * 3 + a), e);
        sprite(e, (0.5f + 0.5f * chaos(k, 2)) * u, (0.45f + 0.4f * chaos(k, 2)) * u, a, UV(PUFF), g->hit_kind == K_FARM ? (Rgb){ 130, 214, 96 } : (Rgb){ 226, 240, 255 }, 225);
    }
    if (t > 0.5f && car) { /* stars turn over the roof, and a cone may have found a place there */
        float up = fminf(1, (t - 0.5f) * 4), c[3];
        on_model(car, 0, 1.75f, -0.1f, c);
        layer = L_GLOW;
        for (int k = 0; k < 4; k++) {
            float a = t * 4.2f + (float)k * 1.5708f;
            float q[3] = { c[0] + cosf(a) * 0.95f * up, c[1] + 0.12f * sinf(a * 2), c[2] + sinf(a) * 0.5f * up };
            sprite(q, 0.30f * up, 0.30f * up, t * 3 + (float)k, UV(STAR), YELLOW, 255);
        }
        if (mesh == M_CONE && g->crash != CR_HOLE) { Mat34 m = hinge(car, 0.12f, 1.24f, -0.25f, 0, 0.12f); place(M_CONE, &m, 0, 1); }
    }
}

/* ---- on the screen: the lanes of the toll gate, seen before the gate can be read -------------------- */
static bool toll_ahead(const Game *g) { for (int i = 0; i < MAX_SITE; i++) if (g->site[i].on && g->site[i].what == SITE_TOLL && g->site[i].told && !g->site[i].passed) return true; return false; }
static void build_toll_panel(const Game *g, int cx, int y) {
    for (int i = 0; i < MAX_SITE; i++) {
        const Site *w = &g->site[i];
        if (!w->on || w->what != SITE_TOLL || !w->told || w->passed) continue;
        const int CW = 26, x0 = cx - LANES * CW / 2;
        rounded(x0 - 5, y, LANES * CW + 10, 37, 6, INK, 200);
        text("TOLL GATE", cx, y + 3, 1, CENTER, false, WHITE);
        for (int l = 0; l < LANES; l++) {
            bool open = w->free >> l & 1, fast = l == w->fast, here = lane_at(g->x) == l;
            Rgb c = fast ? EXPRESS_RGB : open ? (Rgb){ 60, 200, 120 } : (Rgb){ 130, 40, 60 };
            int x = x0 + l * CW;
            if (here) rounded(x, y + 12, CW, 23, 5, WHITE, 255);
            rounded(x + 2, y + 14, CW - 4, 19, 4, c, 255);
            if (fast) icon(UI_BOLT12, x + 7, y + 17, YELLOW);
            else text(open ? "O" : "X", x0 + l * CW + CW / 2, y + 17, 2, CENTER, false, open ? WHITE : (Rgb){ 255, 150, 140 });
        }
        return;
    }
}
