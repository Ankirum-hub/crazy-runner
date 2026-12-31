/* Part of view.c: what stands between two places instead of a tunnel. All of them do the tunnel's work: the scenery, the sky
 * and the hour change while none of them can be seen, 210 m before the end (choose_place). Same length and same width. */
typedef struct {
    Rgb fog, tint;            /* the dark at the end; light on the road */
    float light[3];           /* and on the vehicles */
    Rgb wall, band[5];        /* the lower wall, then the vault up to its top */
} Passage;
static const Passage PASS[PS_COUNT] = {
    [PS_TUNNEL] = { { 74, 48, 44 }, { 236, 198, 176 }, { 1.02f, 0.84f, 0.76f }, { 128, 118, 128 }, { { 128, 118, 128 }, { 112, 102, 116 }, { 92, 84, 104 }, { 76, 70, 94 }, { 66, 62, 86 } } },
    [PS_SAKURA] = { { 92, 54, 88 }, { 246, 218, 234 }, { 1.0f, 0.90f, 0.98f }, { 62, 42, 74 }, { { 176, 150, 206 }, { 206, 182, 226 }, { 232, 210, 240 }, { 248, 228, 250 }, { 255, 240, 255 } } },
    [PS_TORII] = { { 46, 30, 52 }, { 228, 184, 178 }, { 1.0f, 0.82f, 0.78f }, { 40, 42, 62 }, { { 36, 40, 62 }, { 32, 36, 60 }, { 28, 32, 56 }, { 24, 28, 52 }, { 22, 24, 48 } } },
    [PS_MIST] = { { 124, 128, 166 }, { 196, 200, 232 }, { 0.90f, 0.92f, 1.06f }, { 0 }, { { 0 } } },
    [PS_SEA] = { { 24, 66, 112 }, { 164, 206, 234 }, { 0.76f, 0.94f, 1.08f }, { 34, 92, 140 }, { { 32, 88, 140 }, { 38, 104, 156 }, { 50, 124, 174 }, { 66, 148, 194 }, { 84, 170, 210 } } },
};
static int pass_kind; /* of the next one, or of the one the car is in */
static bool open_air(void) { return pass_kind == PS_MIST; } /* no walls: the mist hides the rest */
static float mist; /* 0..1: how thick it is now */

static void vault(int i, bool blossom) { /* the shell; `blossom`: covered with flowers */
    static const float SHAPE[6][2] = { { TUBE_HW, 4.4f }, { TUBE_HW, 6.6f }, { TUBE_HW * 0.924f, 9.33f }, { TUBE_HW * 0.707f, 11.64f }, { TUBE_HW * 0.383f, 13.19f }, { 0, 13.73f } };
    const Passage *q = &PASS[pass_kind];
    for (int side = -1; side <= 1; side += 2) {
        float f = (float)side;
        strip(i, f * TUBE_HW, 0.98f, f * TUBE_HW, 4.4f, q->wall);
        for (int k = 0; k < 5; k++) {
            if (!blossom) { strip(i, f * SHAPE[k][0], SHAPE[k][1], f * SHAPE[k + 1][0], SHAPE[k + 1][1], q->band[k]); continue; }
            float a[3], b[3], c[3], d[3];
            Uv t = UV(BLOSSOM);
            if (k & 1) { s16 u = t.u0; t.u0 = t.u1; t.u1 = u; }
            at(&node[i], f * SHAPE[k][0], SHAPE[k][1], a); at(&node[i + reach], f * SHAPE[k][0], SHAPE[k][1], b);
            at(&node[i + reach], f * SHAPE[k + 1][0], SHAPE[k + 1][1], c); at(&node[i], f * SHAPE[k + 1][0], SHAPE[k + 1][1], d);
            pic(a, b, c, d, t, tint(q->band[k], glow_tint[i]), tint(q->band[k], glow_tint[i + reach]), 255);
        }
    }
}
#define TOWER_1 12 /* segments of the passage where the two towers of the bridge stand */
#define TOWER_2 28
static float hang(float k) { /* height of its great cables */
    const float m = (TOWER_1 + TOWER_2) / 2.0f, h = (TOWER_2 - TOWER_1) / 2.0f, d = k < TOWER_1 ? k / TOWER_1 : (TUNNEL_LEN - k) / (TUNNEL_LEN - TOWER_2);
    return k >= TOWER_1 && k <= TOWER_2 ? 5 + 34 * (k - m) * (k - m) / (h * h) : 0.5f + 38.5f * d * d;
}
static void bridge(int i, int id, int k, float s, bool draw) {
    static const Rgb RED_STEEL = { 206, 62, 58 }, DECK = { 96, 98, 134 }, ROPE = { 224, 142, 138 }, LAMP = { 255, 226, 170 };
    if (draw) {
        lane_lines(i, id, bio->line);
        for (int side = -1; side <= 1; side += 2) { panel_strip(i, (float)side * EDGE, 0, 0.98f, UV(WALL)); strip(i, (float)side * EDGE, 0.98f, (float)side * (EDGE + 0.4f), 0.98f, bio->wall_top); }
        strip(i, EDGE + 0.4f, 0, OTHER, 0, (Rgb){ 56, 56, 86 }); /* the other carriageway */
        panel_strip(i, OTHER, 0, 0.98f, UV(WALL));
        strip(i, OTHER, 0.98f, OTHER + 0.4f, 0.98f, bio->wall_top);
        strip(i, -EDGE - 0.4f, 0, -EDGE - 2.4f, 0, DECK); strip(i, OTHER + 0.4f, 0, OTHER + 2.4f, 0, DECK);
        for (int c = 0; c < 2; c++) {
            float x = c ? OTHER + 2.4f : -EDGE - 2.8f, y0 = hang((float)k), y1 = hang((float)(k + reach)), p[4][3];
            ribbon(i, i + reach, x, y0, x, y1, 0.6f, RED_STEEL);
            if (y0 < 2 || s > 170) continue;
            at(&node[i], x - 0.05f, 0, p[0]); at(&node[i], x + 0.05f, 0, p[1]); at(&node[i], x + 0.05f, y0, p[2]); at(&node[i], x - 0.05f, y0, p[3]);
            quad(p[0], p[1], p[2], p[3], tint(ROPE, glow_tint[i]));
        }
    }
    if (k == TOWER_1 || k == TOWER_2) add(SC(PS_TOWER), s, 0, 0, PLAIN);
    if (!(id & 3) && s > 2 && s < 180) for (int side = 0; side < 2; side++) { /* lamps along the rails */
        float e[3];
        at(&node[i], side ? OTHER + 0.2f : -EDGE - 0.2f, 1.25f, e);
        glow(e, 1.1f, LAMP, 200);
    }
}
static void sea_life(int id, float s) { /* flat silhouettes gliding along the glass */
    if (s < -4 || s > 190) return;
    u32 q = hash_u32((u32)id * 7331u);
    int side = q & 16 ? 1 : -1;
    int mesh = id % 14 == 4 ? SC(PS_WHALE) : id % 9 == 2 ? SC(PS_RAY) : q & 1 ? SC(PS_FISH) : 0;
    if (!mesh) return;
    for (int k = 0; k < (mesh == SC(PS_FISH) ? 3 : 1); k++) {
        float y = mesh == SC(PS_FISH) ? 4.1f + 0.75f * (float)((q >> (5 + k * 3)) & 3) : 5.2f, x = TUBE_HW - (mesh == SC(PS_FISH) ? 0.25f : 0.45f);
        Pose p = PLAIN;
        p.yaw = q & 32 ? 0 : 3.1415927f;
        if (mesh == SC(PS_RAY)) { /* overhead, seen from below */
            p.roll = 1.5707963f + 0.12f * sinf(clock_now * 0.9f + (float)(q & 7)); p.sx = p.sy = p.sz = 1.25f;
            add(mesh, s + 3 * sinf(clock_now * 0.3f + (float)(q & 7)), (float)side * 2.8f, 12.0f, p);
            return;
        }
        p.roll = 0.10f * sinf(clock_now * 1.7f + (float)k);
        if (mesh == SC(PS_FISH)) p.sx = p.sy = p.sz = 0.8f + 0.25f * (float)k;
        add(mesh, s + (float)k * 1.9f + (q & 32 ? 1.0f : -1.0f) * 2.2f * sinf(clock_now * 0.35f + (float)(q & 7)), (float)side * x, y + 0.25f * sinf(clock_now * 0.8f + (float)(q & 15)), p);
    }
}
static void build_passage(int i, int id, int k, float s) { /* k: segment of the passage, from 0 */
    static const Rgb LAMP = { 255, 190, 110 }, BLUE = { 150, 226, 255 };
    bool pair = i - (id & 1) >= BACK + 4 && alike(i - (id & 1)), draw = !pair || !(id & 1);
    reach = pair && i + 2 < NODES ? 2 : 1;
    layer = L_WORLD;
    if (open_air()) { bridge(i, id, k, s, draw); reach = 1; return; }
    if (draw) {
        lane_lines(i, id, bio->line);
        for (int side = -1; side <= 1; side += 2) { panel_strip(i, (float)side * EDGE, 0, 0.98f, UV(WALL)); strip(i, (float)side * EDGE, 0.98f, (float)side * TUBE_HW, 0.98f, bio->wall_top); }
        vault(i, pass_kind == PS_SAKURA);
    }
    reach = 1;
    if (s < -8) return;
    float e[3];
    switch (pass_kind) {
    case PS_SAKURA:
        if (!(id & 1) && (s < 100 || !(id & 2))) add(SC(PS_CHERRY), s, 0, 0, PLAIN); /* far away the flowers of the vault are enough */
        if (id % 4 == 1) {
            add(SC(PS_LANTERNS), s, 0, 0, PLAIN);
            if (s > 3 && s < 120) for (int d = -1; d <= 1; d++) { at(&node[i], (float)d * 4.6f, 7.9f, e); glow(e, 1.5f, LAMP, 120); }
        }
        break;
    case PS_TORII:
        if (k > 0) add(SC(PS_GATE), s, 0, 0, PLAIN);
        if (!(id & 1) && s > 3 && s < 130) for (int d = -1; d <= 1; d += 2) { at(&node[i], (float)d * (TUBE_HW - 0.5f), 1.5f, e); glow(e, 1.4f, LAMP, 170); } /* small lamps at their feet */
        break;
    case PS_SEA:
        if (!(id & 1)) add(SC(PS_RIB), s, 0, 0, PLAIN);
        if (!(id & 1) && s > 3 && s < 130) for (int d = -1; d <= 1; d += 2) { at(&node[i], (float)d * (TUBE_HW - 0.3f), 1.15f, e); glow(e, 1.0f, BLUE, 150); }
        sea_life(id, s);
        break;
    default: break;
    }
}
static void build_front(float s) { /* the way in: instead of build_mouth */
    if (s < -4 || open_air()) return;
    add(pass_kind == PS_SAKURA ? SC(PS_GROVE) : pass_kind == PS_TORII ? SC(PS_SHRINE) : SC(PORTAL), s, 0, 0, PLAIN);
    Node n = sample(s + 1.5f);
    float p[4][3];
    at(&n, TUBE_HW + 0.15f, -1, p[0]); at(&n, OTHER + 1.7f, -1, p[1]); at(&n, OTHER + 1.7f, 11.5f, p[2]); at(&n, TUBE_HW + 0.15f, 11.5f, p[3]);
    layer = L_WORLD;
    quad(p[0], p[1], p[2], p[3], (Rgb){ 34, 28, 46 });
}
/* the mist hides the sky and whatever is far; near the bridge it is all there is */
static void build_mist(void) {
    if (mist <= 0) return;
    const float R = 228;
    Rgb c = PASS[PS_MIST].fog;
    layer = L_SHADOW;
    for (int k = 0; k < 6; k++) {
        float a0 = -1.32f + 0.44f * (float)k, a1 = a0 + 0.44f, p[4][3];
        const float Y[3] = { -60, 70, 420 };
        for (int j = 0; j < 2 && mist < 1; j++) {
            float x0 = sinf(a0) * R, z0 = cosf(a0) * R, x1 = sinf(a1) * R, z1 = cosf(a1) * R;
            float q[4][3] = { { x0, Y[j], z0 }, { x1, Y[j], z1 }, { x1, Y[j + 1], z1 }, { x0, Y[j + 1], z0 } };
            memcpy(p, q, sizeof p);
            Vtx *o = room(6);
            if (!o) return;
            int u = VIEW_WHITE[0], v = VIEW_WHITE[1], al = (int)(255 * mist);
            o[0] = o[3] = vtx(p[0], c, al, u, v); o[1] = vtx(p[1], c, al, u, v); o[2] = o[4] = vtx(p[2], c, al, u, v); o[5] = vtx(p[3], c, al, u, v);
        }
    }
    layer = L_SMOKE; /* wisps across the deck and beside it */
    for (int k = 0; k < 14; k++) {
        u32 q = hash_u32((u32)k + 7100);
        float s = fmodf((float)(q % 1700) * 0.1f + 170 * 5000 - drive_dist * 0.93f, 170) + 6, x = (k & 1 ? 1.0f : -1.0f) * (11 + (float)(q >> 11 & 15) * 1.4f) + (k & 1 ? 9 : 0), e[3];
        if (!in_tube(s)) continue;
        float fade = fminf(1, (s - 6) / 20) * fminf(1, (176 - s) / 40);
        Node n = sample(s);
        at(&n, x + 2 * sinf(clock_now * 0.3f + (float)k), -0.5f + (float)(q >> 16 & 7) * 0.7f, e);
        sprite(e, 6 + (float)(q >> 20 & 3) * 1.5f, 2.6f, 0, UV(PUFF), (Rgb){ 176, 182, 214 }, (int)(120 * fade * mist));
    }
}
static void build_petals(const Game *g) { /* falling between the cherry trees */
    if (pass_kind != PS_SAKURA) return;
    for (int k = 0; k < 26; k++) {
        u32 q = hash_u32((u32)k + 500);
        float s = fmodf((float)(q % 400) * 0.1f + 40 * 4000 - g->dist, 40) - 4, a = clock_now * (1.5f + (float)(k & 3) * 0.5f) + (float)k, e[3];
        if (!in_tube(s)) continue;
        Node n = sample(s);
        at(&n, (float)(q >> 9 & 127) * 0.14f - 8.9f + sinf(a) * 0.5f, 0.6f + fmodf((float)(q >> 17 & 63) * 0.11f + 7 * 900 - clock_now * 0.9f, 7), e);
        layer = L_SMOKE;
        sprite(e, 0.11f, 0.11f * (0.4f + 0.6f * fabsf(cosf(a))), a, UV(PETAL), (Rgb){ 255, 236, 244 }, 255);
    }
}
