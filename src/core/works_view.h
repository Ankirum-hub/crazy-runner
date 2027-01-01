/* The lights of the road works, the sign and the dummy guard before them; included by view.c. */
/* chevrons on the road, one after the other lit, that lead into a lane; s: where the works stand */
static void road_arrows(const Game *g, float s, float x, Rgb c) {
    layer = L_WORLD;
    for (int k = 0; k < 7; k++) {
        float z = s - 10 - 8.5f * (float)k, p[6][3];
        if (z < 2 || z > 170) continue;
        Node a = sample(z), b = sample(z + 1.8f), d = sample(z + 4.2f);
        Rgb q = mix(c, (Rgb){ 40, 36, 60 }, ((int)(g->state_time * 12) + k) % 4 ? 0.45f : 0);
        at(&a, x - 1.1f, 0.03f, p[0]); at(&b, x - 1.1f, 0.03f, p[1]); at(&b, x, 0.03f, p[2]); at(&d, x, 0.03f, p[3]); at(&a, x + 1.1f, 0.03f, p[4]); at(&b, x + 1.1f, 0.03f, p[5]);
        quad(p[0], p[2], p[3], p[1], q); quad(p[2], p[4], p[5], p[3], q);
    }
}
#define JUMP_RGB (Rgb){ 255, 168, 40 }
#define UNDER_RGB (Rgb){ 70, 255, 150 }
#define FREE_RGB (Rgb){ 236, 236, 255 }
/* What the lamps of road works say from afar: moving arrows = go round, a row of amber lamps low down = jump,
 * two green lamps on each side of the pipe = pass between them. The arrows on the road have the same colours. */
static void works_lights(const Game *g, const Obstacle *o, float s, const Mat34 *m) {
    static const Rgb AMBER = { 255, 168, 40 }, UNLIT_AMBER = { 170, 84, 22 }, GREEN = { 70, 255, 150 }, LAMP = { 255, 236, 190 }, RED_LAMP = { 255, 50, 40 };
    float t = g->state_time, grow = s * 0.011f, e[3];
    int fade = s < 160 ? 255 : s < WORKS_SEEN ? (int)(255 * (WORKS_SEEN - s) / 70) : 0;
    if (o->kind == K_WORKS) {
        bool both = o->from_x == 0;
        float first = both ? 0.08f : -0.92f, step = both ? 0.32f : 0.58f, w = both ? 0.14f : 0.26f, tip = both ? 0.20f : 0.34f;
        layer = L_WORLD;
        for (int k = 0; k < 3; k++) { /* the light runs along the arrow, whose other chevrons stay readable */
            Rgb c = (int)(t * 6) % 4 == k ? AMBER : UNLIT_AMBER;
            for (int side = -1; side <= 1; side += 2) {
                if (!both && o->from_x != (float)side) continue;
                float d = (float)side, x = d * (first + step * (float)k), z = -2.90f, p[6][3];
                local(m, x, 1.84f, z, p[0]); local(m, x + d * w, 1.84f, z, p[1]); local(m, x + d * (tip + w), 1.52f, z, p[2]);
                local(m, x + d * tip, 1.52f, z, p[3]); local(m, x + d * w, 1.20f, z, p[4]); local(m, x, 1.20f, z, p[5]);
                quad(p[0], p[1], p[2], p[3], c); quad(p[3], p[2], p[4], p[5], c);
            }
        }
        local(m, 0, 1.52f, -3.0f, e); glow(e, 1.5f + grow, AMBER, fade * 90 / 255);
        for (int k = -1; k <= 1; k += 2) { local(m, 1.50f * (float)k, 1.02f, -3.0f, e); glow(e, 0.50f + grow, RED_LAMP, (int)(t * 3 + (float)k) & 1 ? fade * 230 / 255 : fade * 90 / 255); }
        if (o->color % 2) { local(m, 0.72f, 3.62f, -1.0f, e); glow(e, 2.6f, LAMP, fade * 190 / 255); }
    } else if (o->kind == K_TRENCH) {
        road_arrows(g, s, o->x, JUMP_RGB);
        for (int k = -1; k <= 1; k++) {
            local(m, 1.2f * (float)k, 0.74f, -2.4f, e);
            glow(e, 0.55f + grow, AMBER, (int)((float)fade * (0.60f + 0.40f * sinf(t * 9 - (float)k * 1.6f))));
        }
    } else {
        road_arrows(g, s, o->x, UNDER_RGB);
        for (int k = -1; k <= 1; k += 2)
            for (int j = 0; j < 2; j++) { local(m, 1.45f * (float)k, 0.35f + 0.62f * (float)j, -0.95f, e); glow(e, 0.50f + grow, GREEN, fade * 200 / 255); }
    }
}
static void build_block(const Game *g, const Site *w); /* street_view.h */
static void build_toll(const Game *g, const Site *w);
static void build_sites(const Game *g) { /* the sign and the guard stand on the wall, on the left */
    static const Rgb RED_LAMP = { 255, 60, 50 }, SIGN_LAMP = { 255, 190, 110 };
    for (int i = 0; i < MAX_SITE; i++) {
        if (!g->site[i].on) continue;
        if (g->site[i].what == SITE_BLOCK) build_block(g, &g->site[i]);
        if (g->site[i].what == SITE_TOLL) build_toll(g, &g->site[i]);
        float s = g->site[i].s - g->t - 70, e[3];
        for (int l = 0; l < LANES; l++) if (g->site[i].free >> l & 1 && s < WORKS_SEEN - 70) road_arrows(g, s + 70, lane_x(l), FREE_RGB);
        if (!g->site[i].first) continue;
        if (s > -4 && s < 200) {
            add(M_WORKS_SIGN, s, -(EDGE + 0.2f), 0.98f, PLAIN);
            Node n = sample(s - 0.2f);
            at(&n, -(EDGE + 0.2f), 2.6f, e); glow(e, 1.5f + s * 0.005f, SIGN_LAMP, 110);
        }
        s += 62;
        if (s < -4 || s > 200) continue;
        Item *man = add(M_WORKS_MAN, s, -(EDGE + 0.2f), 0.98f, PLAIN);
        if (!man) continue;
        float a = 1.5707963f + 0.75f * sinf(g->state_time * 5); /* the lamp goes up and down beside him */
        Mat34 body = man->m, arm = body;
        float ca = cosf(a), sa = sinf(a);
        for (int k = 0; k < 3; k++) { /* turned round the axis of the road, at the right shoulder */
            float x = body.m[k][0], y = body.m[k][1];
            arm.m[k][0] = x * ca + y * sa; arm.m[k][1] = y * ca - x * sa;
        }
        local(&body, 0.27f, 1.34f, 0, e);
        for (int k = 0; k < 3; k++) arm.m[k][3] = e[k];
        place(M_WORKS_ARM, &arm, s, 9);
        local(&arm, 0, -0.70f, -0.1f, e);
        glow(e, 0.8f + s * 0.004f, RED_LAMP, 190);
    }
}
