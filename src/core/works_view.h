/* The lights of the road works, the sign and the dummy guard before them; included by view.c. */
/* What the lamps of road works say from afar: moving arrows = go round, a row of amber lamps low down = jump,
 * two green lamps on each side of the pipe = pass between them. */
static void works_lights(const Game *g, const Obstacle *o, float s) {
    static const Rgb AMBER = { 255, 168, 40 }, GREEN = { 70, 255, 150 }, LAMP = { 255, 236, 190 };
    float t = g->state_time, grow = s * 0.006f, e[3];
    int fade = s < 160 ? 255 : (int)(255 * (WORKS_SEEN - s) / 70);
    if (o->kind == K_WORKS) {
        Node n = sample(s - 2.88f);
        layer = L_WORLD;
        for (int k = 0; k < 3; k++) { /* chevrons 0.62 m high */
            int lit = (int)(t * 5) % 4;
            if (k > lit || lit == 3) continue;
            for (int side = -1; side <= 1; side += 2) {
                if (o->from_x != 0 && o->from_x != (float)side) continue;
                float d = (float)side, x = o->x + d * (o->from_x != 0 ? -1.05f + 0.78f * (float)k : 0.10f + 0.40f * (float)k), w = o->from_x != 0 ? 0.30f : 0.17f, tip = o->from_x != 0 ? 0.42f : 0.26f;
                float p[6][3];
                at(&n, x, 2.17f, p[0]); at(&n, x + d * w, 2.17f, p[1]); at(&n, x + d * (tip + w), 1.76f, p[2]);
                at(&n, x + d * tip, 1.76f, p[3]); at(&n, x + d * w, 1.35f, p[4]); at(&n, x, 1.35f, p[5]);
                quad(p[0], p[1], p[2], p[3], AMBER); quad(p[3], p[2], p[4], p[5], AMBER);
            }
        }
        at(&n, o->x, 1.76f, e); glow(e, 1.7f + grow, AMBER, fade * 100 / 255);
        if (o->color % 2) { n = sample(s - 0.9f); at(&n, o->x + 0.72f, 3.62f, e); glow(e, 2.6f, LAMP, fade * 190 / 255); }
    } else if (o->kind == K_TRENCH) {
        Node n = sample(s - 2.4f);
        for (int k = -1; k <= 1; k++) {
            at(&n, o->x + 1.2f * (float)k, 0.74f, e);
            glow(e, 0.55f + grow, AMBER, (int)(fade * (0.55f + 0.40f * sinf(t * 9 - (float)k * 1.6f))));
        }
    } else {
        Node n = sample(s - 0.95f);
        for (int k = -1; k <= 1; k += 2)
            for (int j = 0; j < 2; j++) { at(&n, o->x + 1.45f * (float)k, 0.35f + 0.62f * (float)j, e); glow(e, 0.50f + grow, GREEN, fade * 200 / 255); }
    }
}
static void build_sites(const Game *g) { /* the sign and the guard stand on the wall, on the left */
    static const Rgb RED_LAMP = { 255, 60, 50 }, SIGN_LAMP = { 255, 190, 110 };
    for (int i = 0; i < MAX_SITE; i++) {
        if (!g->site[i].on) continue;
        float s = g->site[i].s - g->t - 70, e[3];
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
