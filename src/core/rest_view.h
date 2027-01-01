/* Part of view.c: the rest areas (see exits.h): the car park beside the small road, its machines, the two gates, the panels. */

static const Rgb REST_BLUE = { 60, 140, 255 }, REST_RGB[RS_COUNT] = { { 255, 176, 88 }, { 255, 84, 72 }, { 96, 226, 120 }, { 255, 208, 56 } };
#define AISLE 5.9f            /* half width of what is driven on */
#define BAYS 11.2f            /* where the cars stop */

/* what lies on the ground at node i, segment u; right: how far the ground goes on that side */
static void park_ground(int i, int u, float s, float right, const Biome *b) {
    static const Rgb LOT = { 66, 64, 96 }, PAVEMENT = { 112, 110, 146 }, KERB = { 160, 158, 186 };
    float p[4][3];
    layer = L_WORLD;
    for (int side = -1; side <= 1; side += 2) {
        float f = (float)side, end = side > 0 ? right : REST_HALF, bays = fminf(BAYS, end);
        if (end <= AISLE) continue;
        strip(i, f * AISLE, 0, f * bays, 0, LOT);
        strip(i, f * (AISLE - 0.10f), 0.02f, f * (AISLE + 0.04f), 0.02f, b->line);
        if (end < REST_HALF) continue;
        strip(i, f * BAYS, 0, f * BAYS, 0.14f, KERB); strip(i, f * BAYS, 0.14f, f * REST_HALF, 0.14f, PAVEMENT);
        if (s < 100) for (int k = 0; k < 2 * reach; k++) { /* a line between two cars */
            float at_ = s + 3 * (float)k;
            Node m = sample(at_), n = sample(at_ + 0.14f);
            at(&m, f * AISLE, 0.02f, p[0]); at(&m, f * (BAYS - 0.2f), 0.02f, p[1]); at(&n, f * (BAYS - 0.2f), 0.02f, p[2]); at(&n, f * AISLE, 0.02f, p[3]);
            quad(p[0], p[1], p[2], p[3], tint(b->line, glow_tint[i]));
        }
    }
    (void)u;
}
/* the end of the car park towards the player: the ground beside the road may lie lower */
static void park_front(int i, float right) {
    static const Rgb SIDE = { 84, 82, 116 };
    for (int side = -1; side <= 1; side += 2) {
        float f = (float)side, end = side > 0 ? right : REST_HALF, p[4][3];
        at(&node[i], f * (SIDE_WIDE - 0.1f), -3, p[0]); at(&node[i], f * end, -3, p[1]); at(&node[i], f * end, 0.02f, p[2]); at(&node[i], f * (SIDE_WIDE - 0.1f), 0.02f, p[3]);
        layer = L_WORLD;
        quad(p[0], p[1], p[2], p[3], tint(SIDE, glow_tint[i]));
    }
}
/* cars side by side, machines, lamps, the restaurant: one segment of it */
static void park_things(const Exit *e, int i, int u, float s, bool right, const Biome *b) {
    static const u16 PARKED[12] = { M_SEDAN0, M_BOSO0, M_SEDAN0 + 3, M_POUET0, M_ITASHA0, M_ESTATE1, M_SEDAN0 + 5, M_BOSO1, M_SEDAN0 + 1, M_ITASHA1, M_POUET2, M_ESTATE0 };
    static const Rgb SHADE = { 12, 10, 28 }, NEON[3] = { { 255, 70, 170 }, { 70, 200, 255 }, { 170, 110, 255 } }, COLD = { 210, 230, 255 };
    if (s < -10) return;
    for (int side = -1; side <= 1; side += 2) {
        float f = (float)side, q[3];
        if (side > 0 && !right) continue;
        u32 dice = hash_u32((u32)(e->from + u) * 2654435761u + (u32)(side + 7));
        int k = u - e->gate;
        if (!(u % 6)) street_lamp(i, s, 0.14f, REST_HALF - 0.5f, side, b);
        if (side < 0 && u == e->park + 4) {
            Pose p = PLAIN;
            p.yaw = -1.5707963f;
            add(M_REST_SHOP, s, -REST_HALF - 4.2f, 0.1f, p);
            Node n = sample(s);
            at(&n, -REST_HALF, 2.2f, q); glow(q, 5.5f, (Rgb){ 255, 190, 110 }, s < 150 ? 120 : 0);
        } else if (k % 9 == (side < 0 ? 4 : 0) && k && s < 180) { /* machines against the pavement, facing the road */
            Pose p = PLAIN;
            p.yaw = f * 1.5707963f; p.sx = p.sy = p.sz = 1.25f;
            add(M_REST_VEND, s + 3, f * (BAYS + 0.9f), 0.14f, p);
            Node n = sample(s + 3);
            at(&n, f * (BAYS - 0.2f), 1.5f, q); glow(q, 2.6f, COLD, s < 140 ? 100 : 0);
            continue;
        }
        if (k > -2 && k < 2) continue; /* clear view of the gates */
        for (int c = 0; c < 2; c++) {
            u32 d = dice >> (c * 9);
            if ((d & 7) < 6 || s > 90) continue;
            Pose p = PLAIN;
            p.yaw = (d >> 3 & 1 ? 1.0f : -1.0f) * 1.5707963f + 0.05f * (float)((int)(d >> 4 & 3) - 1);
            float z = s + 1.5f + 3 * (float)c, x = f * (8.7f + 0.15f * (float)(d >> 6 & 3));
            int mesh = PARKED[(d >> 7 & 63) % 12];
            light_models = true;
            add(mesh, z, x, 0, p);
            light_models = false;
            if (s < 90) lay(z - 1.0f, z + 1.0f, x - 2.3f, x + 2.3f, 0.03f, UV(WHITE), tint(SHADE, WHITE), 255, 1);
            if (s < 90 && (d >> 7 & 3) == 0) { /* light under the car: they meet here at night to show it */
                layer = L_BEAM;
                lay(z - 2.0f, z + 2.0f, x - 3.2f, x + 3.2f, 0.05f, UV(POOL), NEON[(d >> 5) % 3], 200, 1);
            }
        }
    }
}

/* one of the two things to choose, its middle at (s, x, y) */
static void rest_item(int what, float s, float x, float y, float size, float yaw, float t) {
    static const u16 MESH[RS_COUNT] = { M_REST_COFFEE, M_REST_RAMEN, M_REST_FUEL, M_REST_CAT };
    Pose p = { yaw, what == RS_RAMEN ? 0.55f : 0.06f, 0, size, size, size };
    Item *it = add(MESH[what], s, x, y, p);
    if (!it) return;
    for (int c = 0; c < 3; c++) it->light[c] = 1.05f; /* in full light at any hour */
    it->outline *= 0.6f;
    if (what != RS_CAT) return;
    Mat34 m = it->m, h = hinge(&m, 0.46f, -0.10f, -0.04f, 0, -0.15f - 0.45f * (0.5f + 0.5f * sinf(t * 5)));
    float light[3] = { it->light[0], it->light[1], it->light[2] };
    it = place(M_REST_PAW, &h, s, 2);
    if (it) { memcpy(it->light, light, sizeof light); it->outline *= 0.6f; }
}
static void build_gates(const Game *g) {
    const Exit *e = &g->exit;
    if (e->state != EX_ON || e->kind != EX_KIND_REST) return;
    float s = (float)(e->from + e->gate) * SEG_LEN - g->dist, t = g->state_time, p[4][3];
    if (s < -8 || s > 225) return;
    node = path;
    Node n = sample(s);
    const float HW = 2.32f, TOP = 4.9f, w = 0.17f + s * 0.0012f; /* the frame stays readable from afar */
    for (int side = 0; side < 2; side++) {
        int what = e->offer[side];
        float x = side ? REST_GATE_X : -REST_GATE_X, beat = 0.5f + 0.5f * sinf(t * 6 + (float)side * 3);
        bool mine = e->chosen < 0 && (g->x > 0) == side;
        Rgb c = REST_RGB[what];
        layer = L_WORLD;
        for (int k = 0; k < 9; k++) { /* arrows on the ground lead in */
            float z = s - 5 - 9 * ((float)k + 1 - fmodf(t * 1.6f, 1));
            if (z < 4) break;
            Node a = sample(z), b = sample(z + 1.8f), d = sample(z + 4.0f), f = sample(z + 2.2f);
            for (int q = -1; q <= 1; q += 2) {
                at(&a, x + (float)q * 1.2f, 0.035f, p[0]); at(&f, x, 0.035f, p[1]); at(&d, x, 0.035f, p[2]); at(&b, x + (float)q * 1.2f, 0.035f, p[3]);
                quad(p[0], p[1], p[2], p[3], mix(c, (Rgb){ 40, 36, 60 }, mine ? 0 : 0.35f));
            }
        }
        if (e->chosen >= 0) continue;
        for (int ink = 1; ink >= 0; ink--) /* dark edge, then the light */
            for (int k = 0; k < 3; k++) {
                float o = ink ? 0.10f : 0, x0 = k == 0 ? -HW : k == 1 ? HW - w : -HW, x1 = k == 0 ? -HW + w : HW, y0 = k == 2 ? TOP - w : 0, y1 = TOP;
                Node m = sample(s + 0.1f * (float)ink);
                at(&m, x + x0 - o, y0 - o, p[0]); at(&m, x + x1 + o, y0 - o, p[1]); at(&m, x + x1 + o, y1 + o, p[2]); at(&m, x + x0 - o, y1 + o, p[3]);
                quad(p[0], p[1], p[2], p[3], ink ? INK : mix(c, WHITE, 0.25f + 0.45f * beat));
            }
        layer = L_GLOW;
        at(&n, x - HW, 0.05f, p[0]); at(&n, x + HW, 0.05f, p[1]); at(&n, x + HW, TOP, p[2]); at(&n, x - HW, TOP, p[3]);
        pic(p[0], p[1], p[2], p[3], UV(WHITE), c, c, mine ? 74 : 34);
        float y = 2.75f + 0.12f * sinf(t * 3 + (float)side);
        at(&n, x, y, p[0]); glow(p[0], 2.6f + s * 0.006f, c, 150);
        rest_item(what, s + 0.3f, x, y, 1.62f + s * 0.002f, 0.45f * sinf(t * 1.8f + (float)side), t);
    }
    /* machines at both ends of the gates, their front to the player */
    for (int q = -1; q <= 1; q += 2) {
        Pose m = PLAIN;
        m.sx = m.sy = m.sz = 1.45f; m.yaw = -(float)q * 0.25f;
        add(M_REST_VEND, s + 0.8f, (float)q * 7.9f, 0, m);
        at(&n, (float)q * 7.6f, 2.0f, p[0]); glow(p[0], 3.0f, (Rgb){ 210, 230, 255 }, s < 160 ? 120 : 0);
    }
}
/* the lucky cat rides along while it works: on the roof, on the side away from the arm of the magnet, on the empty seat of an open car */
static void draw_cat(const Game *g, const Mat34 *m) {
    if (g->cat <= 0) return;
    const CarLook *look = &CAR_LOOK[g->car];
    bool open = look->seat[1] > 0;
    float k = fmaxf(0, fminf(1, fminf((REST_TIME - g->cat) / 0.3f, g->cat / 0.5f))) * 0.44f, t = g->state_time;
    Mat34 c = hinge(m, open ? -look->seat[0] : 0.38f, (open ? look->seat[1] + 0.30f : look->top) + 0.76f * k, open ? look->seat[2] : look->mz + 0.10f, 0.12f * sinf(t * 2), 0);
    for (int r = 0; r < 3; r++) for (int q = 0; q < 3; q++) c.m[r][q] *= k;
    Item *it = place(M_REST_CAT, &c, 0, 2);
    Mat34 h = hinge(&c, 0.46f, -0.10f, -0.04f, 0, -0.15f - 0.45f * (0.5f + 0.5f * sinf(t * 7)));
    it = it ? place(M_REST_PAW, &h, 0, 2) : NULL;
}

/* ---- on the screens ---- */
static const char *const REST_NAME[RS_COUNT] = { "COFFEE", "RAMEN", "FULL TANK", "LUCKY CAT" }, *const REST_WHAT[RS_COUNT] = { "MAGNETS X2", "COINS +50%", "A TURBO", "SCORE +50%" };
static UiIcon rest_icon(int what, bool large) {
    const UiIcon I[2][RS_COUNT] = { { UI_COFFEE12, UI_RAMEN12, UI_FUEL12, UI_CAT12 }, { UI_COFFEE24, UI_RAMEN24, UI_FUEL24, UI_CAT24 } };
    return I[large][what];
}
/* the two things to choose from, side by side above the road, from the way in up to the gates; false: nothing to show */
static bool build_rest_choice(const Game *g, int mid, int y) {
    const Exit *e = &g->exit;
    if (g->state != ST_PLAY || e->state != EX_ON || e->kind != EX_KIND_REST || e->chosen >= 0) return false;
    for (int side = 0; side < 2; side++) {
        const int w = 102, x = side ? mid + 2 : mid - 2 - w, what = e->offer[side];
        bool mine = (g->x > 0) == side;
        Rgb c = REST_RGB[what];
        rounded(x, y, w, 34, 6, mine ? c : INK, 255); rounded(x + 2, y + 2, w - 4, 30, 6, INK, mine ? 255 : 200);
        icon(rest_icon(what, true), x + 5, y + 5, c);
        glyphs(REST_NAME[what], x + 33, y + 7, 1, false, WHITE);
        glyphs(REST_WHAT[what], x + 33, y + 19, 1, false, c);
    }
    return true;
}
/* what is running: up to RUNNING rows, with the part that is left */
enum { RUNNING = 7 };
typedef struct { const char *name; float left; UiIcon what; Rgb hue; } Running;
static void running(const Game *g, Running *r) {
    const Exit *e = &g->exit;
    bool rest = e->kind == EX_KIND_REST;
    r[0] = (Running){ rest ? "REST AREA" : "SIDE ROAD", e->state == EX_ON ? 1 - (g->dist / SEG_LEN - (float)e->from) / (float)e->len : 0, rest ? UI_PARKING12 : UI_EXIT12, rest ? REST_BLUE : SIGN_GREEN };
    r[1] = (Running){ "MAGNET", fminf(1, g->magnet / game_magnet_time(g)), UI_MAGNET12, POWER_RGB[PW_MAGNET] };
    r[2] = (Running){ "TURBO", g->turbo / game_turbo_time(g), UI_BOLT12, POWER_RGB[PW_TURBO] };
    r[3] = (Running){ "FULL TANK", g->fuel ? 1 : 0, UI_FUEL12, REST_RGB[RS_FUEL] };
    r[4] = (Running){ "RAMEN", g->ramen / REST_TIME, UI_RAMEN12, REST_RGB[RS_RAMEN] };
    r[5] = (Running){ "LUCKY CAT", g->cat / REST_TIME, UI_CAT12, REST_RGB[RS_CAT] };
    r[6] = (Running){ "COFFEE", g->coffee ? fmaxf(0.04f, fminf(1, (g->next_rest - g->time) / REST_EVERY)) : 0, UI_COFFEE12, REST_RGB[RS_COFFEE] };
}
/* what a coin is worth beside their number, when it is not 1; x: right end */
static int coin_rate(const Game *g, char *s, size_t n) {
    int rate = (int)(game_coin_rate(g) * 10 + 0.5f);
    if (rate <= 10 || g->state == ST_DEAD) return 0;
    if (rate % 10) snprintf(s, n, "X%d.%d", rate / 10, rate % 10); else snprintf(s, n, "X%d", rate / 10);
    return text_w(s, 2) + 8;
}
/* the cat of the dashboard, 40 pixels square: it waves its paw while it works */
static void build_cat(const Game *g, int x, int y) {
    if (g->cat <= 0 || (g->cat < 5 && ((int)(g->cat * 4) & 1))) return;
    int up = (int)lroundf(1.5f + 1.5f * sinf(g->state_time * 7));
    icon(UI_CATPAW40, x + 1, y + up + 1, INK); icon(UI_CATBODY40, x + 1, y + 1, INK);
    icon(UI_CATPAW40, x, y + up, WHITE); icon(UI_CATBODY40, x, y, WHITE); icon(UI_CATINK40, x, y, INK);
    rounded(x + 6, y + 23, 21, 4, 2, RED, 255); rounded(x + 14, y + 25, 6, 6, 3, YELLOW, 255);
}
