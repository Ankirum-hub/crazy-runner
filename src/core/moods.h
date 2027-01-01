/* Part of view.c: thunderstorms, mist, cherry blossom, fireworks, and what the eye sees beyond 300 km/h.
 * When and where: places.h. Everything is worked out from the clocks of the game, nothing to remember between frames. */
static Season season;
static Air air;
static bool shells;       /* fireworks over this leg */
static float flash;       /* light of the lightning, 0..1 */
static Strike strike;
static float rush;        /* 0 at 300 km/h, 1 at 400 */
static float zoom = 1;    /* < 1: a wider view, done by shrinking the first two rows of the camera */

#define FAR_AWAY 820.0f
static void far_point(float a, float y, float *p) { p[0] = sinf(a) * FAR_AWAY; p[1] = y; p[2] = cosf(a) * FAR_AWAY; }
/* a curtain across the horizon from height y0 to y1; colour and opacity of its foot and of its top */
static void curtain(Layer l, float y0, float y1, Rgb c, int a0, int a1) {
    enum { CUTS = 6 };
    layer = l;
    for (int k = 0; k < CUTS; k++) {
        float t0 = -1.25f + 2.5f * (float)k / CUTS, t1 = -1.25f + 2.5f * (float)(k + 1) / CUTS, p[4][3];
        far_point(t0, y0, p[0]); far_point(t1, y0, p[1]); far_point(t1, y1, p[2]); far_point(t0, y1, p[3]);
        Vtx *o = room(6);
        if (!o) return;
        int u = VIEW_WHITE[0], v = VIEW_WHITE[1];
        o[0] = o[3] = vtx(p[0], c, a0, u, v); o[1] = vtx(p[1], c, a0, u, v);
        o[2] = o[4] = vtx(p[2], c, a1, u, v); o[5] = vtx(p[3], c, a1, u, v);
    }
}

/* ---- before anything is drawn ---- */
static void choose_mood(const Game *g, bool stay, Biome *b) {
    season = SEASON_PLAIN; air = AIR_PLAIN; shells = false; flash = 0;
    rush = 0;
    if (stay) return;
    season = route_season(g->route, daily.day);
    air = route_air(g->route, now_leg, now);
    shells = route_fireworks(g->route, now_leg, now, season);
    rush = fminf(1.3f, fmaxf(0, (game_velocity(g) * 3.6f - 300) / 100));
    if (air == AIR_THUNDER && g->state == ST_PLAY && storm_strike(g->route, g->time, &strike)) flash = storm_flash(&strike);
    if (flash > 0) { /* the whole land lights up, cold */
        static const Rgb COLD = { 216, 224, 255 };
        b->shade = mix(b->shade, COLD, 0.75f * flash); b->lamp = mix(b->lamp, COLD, 0.5f * flash);
        for (int k = 0; k < 3; k++) b->amb[k] += (k == 2 ? 0.40f : 0.34f) * flash;
        b->fog = mix(b->fog, (Rgb){ 150, 158, 214 }, 0.45f * flash);
        out->clear = b->fog;
    }
    if (air == AIR_MIST) {
        b->fog = mix(b->fog, now.time == TM_NIGHT ? (Rgb){ 116, 126, 164 } : (Rgb){ 206, 200, 214 }, 0.55f);
        out->clear = b->fog;
    }
}
/* mist: the road stays readable for the two seconds that count, at any speed */
static void mood_fog(const Game *g, RenderList *rl) {
    if (air != AIR_MIST) return;
    float in = fminf(1, fmaxf(0, tube_from / 60)); /* it does not follow into the tunnel */
    if (tube_from < 0) in = fminf(1, fmaxf(0, (40 - tube_to) / 40));
    float end = fminf(236, fmaxf(125, 2.2f * game_velocity(g)));
    rl->fog_near += (4 - rl->fog_near) * in;
    rl->fog_far += (end - rl->fog_far) * in;
}

/* ---- sky ---- */
static void bolt(void) {
    if (strike.age > 0.30f) return;
    static const Rgb CORE = { 255, 252, 255 }, HALO = { 120, 140, 255 };
    float a = strike.side * 0.42f, y = 400, k = strike.age < 0.12f ? 1 : (0.30f - strike.age) / 0.18f;
    u32 q = strike.shape;
    float e[3];
    far_point(a, 250, e);
    layer = L_GLOW;
    sprite(e, 330, 240, 0, UV(GLOW), HALO, (int)(150 * k));
    for (int i = 0, fork = 3 + (int)(q >> 28 & 3); i < 9; i++) {
        q = hash_u32(q);
        float a1 = a + ((float)(q & 255) / 255 - 0.5f) * 0.11f, y1 = y - 34 - (float)(q >> 8 & 15), p[4][3];
        for (int pass = 0; pass < 2; pass++) {
            float w = pass ? 0.0030f - 0.0001f * (float)i : 0.011f;
            far_point(a - w, y, p[0]); far_point(a + w, y, p[1]); far_point(a1 + w, y1, p[2]); far_point(a1 - w, y1, p[3]);
            Rgb c = pass ? CORE : HALO;
            if (pass) quad(p[0], p[1], p[2], p[3], tint(c, (Rgb){ (u8)(255 * k), (u8)(255 * k), (u8)(255 * k) }));
            else pic(p[0], p[1], p[2], p[3], UV(STREAK), c, c, (int)(150 * k));
        }
        if (i == fork) for (int j = 0; j < 3; j++) { /* a branch, thinner */
            float s = q & 256 ? 1.0f : -1.0f, b0 = a1 + s * 0.035f * (float)j, b1 = b0 + s * 0.035f, h = y1 - 26 * (float)j;
            far_point(b0 - 0.0016f, h, p[0]); far_point(b0 + 0.0016f, h, p[1]); far_point(b1 + 0.0012f, h - 26, p[2]); far_point(b1 - 0.0012f, h - 26, p[3]);
            quad(p[0], p[1], p[2], p[3], tint(CORE, (Rgb){ (u8)(200 * k), (u8)(200 * k), (u8)(220 * k) }));
        }
        a = a1; y = y1;
    }
}
static void one_shell(const Firework *h, float turn) {
    static const Rgb COLOUR[6] = { { 255, 92, 84 }, { 96, 176, 255 }, { 120, 255, 150 }, { 255, 214, 96 }, { 236, 120, 255 }, { 255, 168, 72 } };
    static const Rgb GOLD = { 255, 206, 120 }, WHITE_HOT = { 255, 246, 226 };
    if (h->age < 0 || h->age > SHELL_LIFE) return;
    float a = h->side * 0.40f - turn, top = 78 + 46 * h->high, e[3];
    if (fabsf(a) > 0.9f) return;
    layer = L_GLOW;
    if (h->age < SHELL_RISE) { /* the climbing spark and its tail */
        float t = h->age / SHELL_RISE, y = top * (1 - (1 - t) * (1 - t));
        far_point(a, y - 14, e); sprite(e, 2.4f, 18, 0, UV(STREAK), GOLD, (int)(230 * (1 - 0.6f * t)));
        return;
    }
    float t = (h->age - SHELL_RISE) / (SHELL_LIFE - SHELL_RISE), open = 1 - expf(-5.0f * t), dim = t < 0.35f ? 1 : (1 - t) / 0.65f;
    int kind = (int)(h->shape >> 21 & 3);      /* two rings of two colours, one ring, a golden willow */
    bool willow = kind == 3;
    Rgb c1 = COLOUR[(h->shape >> 23) % 6], c2 = COLOUR[((h->shape >> 23) + 1 + (h->shape >> 26) % 5) % 6];
    float R = (willow ? 64.0f : 54.0f) + 16 * h->high, fall = (willow ? 52.0f : 18.0f) * t * t;
    far_point(a, top, e);
    if (t < 0.22f) sprite(e, R * 1.6f, R * 1.6f, 0, UV(GLOW), mix(WHITE_HOT, c1, 0.5f), (int)(220 * (1 - t / 0.22f)));
    sprite(e, R * 2.0f, R * 2.0f, 0, UV(GLOW), willow ? GOLD : c1, (int)(80 * dim));
    int rings = kind == 2 ? 1 : 2;
    for (int r = 0; r < rings; r++) {
        int n = r ? 10 : 18;
        for (int k = 0; k < n; k++) {
            float w = 6.2832f * ((float)k + 0.5f * (float)r) / (float)n + (float)(h->shape & 7), far = R * open * (r ? 0.55f : 1), len = R * (willow ? 0.34f : 0.24f) * (0.45f + 0.55f * (1 - t));
            float dx = sinf(w), dy = cosf(w), p[3], bend = willow ? 1.5f * t : 0.35f * t; /* sparks hang down as they fall */
            far_point(a + dx * far / FAR_AWAY, top + dy * far - fall, p);
            float vx = dx, vy = dy - bend;
            int alpha = (int)(255 * dim * (t > 0.5f && (k + (int)(h->age * 11)) % 3 == 0 ? 0.35f : 1)); /* it twinkles at the end */
            sprite(p, 4.6f, len, atan2f(-vx, vy), UV(STREAK), willow ? GOLD : r ? c2 : c1, alpha);
            if (!r) { float q[3]; far_point(a + (dx * far + vx * len * 0.7f) / FAR_AWAY, top + dy * far - fall + vy * len * 0.7f, q); sprite(q, 5.5f, 5.5f, 0, UV(GLOW), WHITE_HOT, alpha); }
        }
    }
}
static void build_mood_sky(const Game *g) {
    if (air == AIR_MIST) { curtain(L_SHADOW, -40, 0, bio->fog, 255, 255); curtain(L_SHADOW, 0, 165, bio->fog, 255, 0); }
    if (flash > 0.02f) {
        curtain(L_GLOW, -27, 430, (Rgb){ 96, 108, 176 }, (int)(90 * flash), (int)(200 * flash));
        bolt();
    }
    if (shells && g->state != ST_GARAGE) {
        float turn = 0.22f * sinf(g->heading * 0.5f); /* they stay in sight in the bends */
        for (int k = 0; k < 5; k++) { Firework h = firework_shell(g->route, g->time, k); one_shell(&h, turn); }
    }
}

/* ---- cherry trees in flower, outside Tokyo's own parks ---- */
static bool in_bloom(int id) { return season == SEASON_BLOSSOM && now_leg >= 0 && !place_snowy(now.place) && (now.place == PL_KYOTO || hash_u32((u32)(id / 18) + 4111) % 5 < 3); }
static int in_season(int mesh) { return season == SEASON_BLOSSOM && (mesh == SC(KY_MAPLE) || mesh == SC(KY_MAPLES) || mesh == SC(KY_GINKGO)) ? M_SAKURA : mesh; }
static void plant(int i, int id, float s, int place, int k) {
    if (!in_bloom(id) || s > 170 || k < 4 || k > LEG_LEN - TUNNEL_LEN - 6 || on_bridge(place, k) || place == PL_WANGAN || place == PL_HIMEJI /* has its own */) return;
    for (int side = -1; side <= 1; side += 2) {
        hand = (float)side;
        u32 zone = hash_u32((u32)(id / ZONE_LEN) * 2 + (side > 0) + 77) & 3; /* as in build_country */
        if (peaks_water(place, zone) || (place == PL_HARUNA && zone == 0 && side < 0) || (side < 0 && !clear_of_exit(i))) continue;
        if ((side < 0 && place_sea_left(place)) || (id + (side > 0 ? 2 : 0)) % 4) continue;
        u32 q = hash_u32((u32)id * 2654435761u + (u32)side);
        Pose t = PLAIN;
        t.yaw = (float)(q & 15) * 0.4f; t.sx = t.sy = t.sz = 0.78f + 0.05f * (float)(q >> 4 & 3);
        add(M_SAKURA, s, (float)side * ((side < 0 ? EDGE : OTHER + 0.4f) + 4.4f + 0.4f * (float)(q >> 6 & 3)), city() ? 0 : LAND[place].gy + 0.1f, t);
    }
}
static void petals(const Game *g, int here, bool park, bool street) { /* they fall, and lie along the rail */
    if (in_tube(8)) return;
    bool bloom = (here != EXIT_NO && in_bloom(here)) || (park && season == SEASON_BLOSSOM);
    if (!bloom && !park) return;
    layer = L_SMOKE;
    for (int k = 0; k < (bloom ? 34 : 18); k++) {
        u32 q = hash_u32((u32)k + 500);
        float s = fmodf((float)(q % 400) * 0.1f + 40 * 4000 - g->dist, 40) - 4, a = g->state_time * (1.5f + (float)(k & 3) * 0.5f) + (float)k;
        Node n = sample(s);
        float e[3];
        at(&n, (float)(q >> 9 & 127) * 0.15f - 9.4f + sinf(a) * 0.5f, 0.6f + (float)(q >> 17 & 63) * 0.09f + cosf(a * 0.7f) * 0.3f, e);
        sprite(e, 0.10f, 0.10f * (0.4f + 0.6f * fabsf(cosf(a))), a, UV(PETAL), (Rgb){ 255, 236, 244 }, 255);
    }
    if (!bloom || street) return;
    layer = L_SHADOW;
    for (int k = 0; k < 40; k++) {
        u32 q = hash_u32((u32)k + 7100);
        float s = fmodf((float)(q % 600) * 0.1f + 60 * 4000 - g->dist, 60) - 3, r = 0.10f + 0.03f * (float)(q >> 10 & 3);
        float off = (float)(q >> 12 & 63) / 63, x = (k & 1 ? 1.0f : -1.0f) * (EDGE - 0.2f - 2.4f * off * off);
        if (in_tube(s)) continue;
        lay(s - r * 1.6f, s + r * 1.6f, x - r, x + r, 0.035f, UV(PETAL), tint((Rgb){ 255, 214, 230 }, bio->shade), 255, 1);
    }
}

/* ---- mist drifting beside the road, never over the lanes ---- */
static void build_mist(const Game *g) {
    if (air != AIR_MIST) return;
    layer = L_SMOKE;
    for (int k = 0; k < 8; k++) {
        u32 q = hash_u32((u32)k + 8200);
        float s = fmodf((float)(q & 1023) * 0.147f + 150 * 4000 - g->dist, 150) + 6, side = k & 1 ? 1.0f : -1.0f;
        if (in_tube(s)) continue;
        Node n = sample(s);
        float e[3], r = 5.0f + (float)(q >> 10 & 3), fade = fminf(1, fminf((s - 6) / 24, (156 - s) / 40));
        at(&n, side * ((side < 0 ? EDGE : OTHER) + 5.0f + r + (float)(q >> 12 & 7)) + sinf(g->state_time * 0.12f + (float)k) * 2, 1.4f, e);
        sprite(e, r * 2.0f, r * 0.55f, 0, UV(GLOW), mix(bio->fog, WHITE, 0.25f), (int)(120 * fade));
    }
}

/* ---- beyond 300 km/h ---- */
static float out_aspect(void) { /* of the picture */
#ifdef CR_PC
    return (float)view_w / VIEW_H;
#else
    return (float)TOP_W / TOP_H;
#endif
}
static void build_rush(const Game *g) {
    if (rush <= 0 || (g->state != ST_PLAY && g->state != ST_PAUSE)) return;
    float k1 = fminf(1, rush * (2 - fminf(1, rush))); /* quick at first */
    static const Rgb COOL = { 196, 216, 255 }, HOT = { 255, 214, 170 };
    layer = L_GLOW;
    /* streaks all around the view, in a tunnel of air: none in the middle, where the traffic is read */
    for (int k = 0; k < 14 + (int)(20 * k1); k++) {
        u32 q = hash_u32((u32)k + 1700);
        float a = (float)(q & 1023) / 1023 * 3.5f - 0.18f, r = 5.4f + (float)(q >> 10 & 15) * 0.16f;
        float s = fmodf((float)(q >> 14 & 1023) * 0.0586f + 60 * 9000 - g->dist * 1.7f, 60) - 6, len = 5 + 11 * k1, w = 0.030f + 0.0030f * fmaxf(0, s), p[4][3];
        float x = g->x * 0.84f + cosf(a) * r * 1.25f, y = g->high + 1.2f + sinf(a) * r;
        if (y < 0.3f) y = 0.3f;
        Node n = sample(s), m = sample(s + len);
        float nx = -sinf(a) * w, ny = cosf(a) * w;
        at(&n, x - nx, y - ny, p[0]); at(&n, x + nx, y + ny, p[1]); at(&m, x + nx, y + ny, p[2]); at(&m, x - nx, y - ny, p[3]);
        Rgb c = q & 0x1000000 ? COOL : mix(COOL, HOT, k1);
        pic(p[0], p[1], p[2], p[3], UV(STREAK), c, c, (int)(250 * k1));
    }
    /* the street lamps draw out along the road */
    if (!in_tube(4) && small_road != path) {
        float gap = city() ? 36.0f : 72.0f, first = gap - fmodf(drive_dist, gap), y = city() ? 8.1f : 8.2f;
        for (float s = first; s < 120; s += gap) for (int side = -1; side <= 1; side += 2) {
            if (in_tube(s)) continue;
            Node n = sample(s), m = sample(s + 4 + 9 * k1);
            float x = (float)side * (EDGE - 2.0f), p[4][3];
            at(&n, x, y - 0.12f, p[0]); at(&n, x, y + 0.12f, p[1]); at(&m, x, y + 0.12f, p[2]); at(&m, x, y - 0.12f, p[3]);
            pic(p[0], p[1], p[2], p[3], UV(STREAK), (Rgb){ 255, 190, 110 }, (Rgb){ 255, 190, 110 }, (int)(220 * k1));
        }
    }
    /* lines of concentration, as in a manga: they come in from the border of the picture and never reach the middle */
    const float D = FOCUS * 0.8f, hh = D * tanf(FOV_Y / 2) / zoom, hw = hh * out_aspect();
    const float *R = out->view.m[0], *U = out->view.m[1], *F = out->view.m[2];
    for (int k = 0; k < 30; k++) {
        u32 q = hash_u32((u32)k + 2600);
        float a = 6.2832f * ((float)k + (float)(q & 255) / 255) / 30, beat = 0.5f + 0.5f * sinf(g->state_time * (7 + (float)(q >> 8 & 7)) + (float)k * 2.4f);
        float co = cosf(a), si = sinf(a), tip = 0.98f - (0.12f + 0.30f * beat) * k1, w = 0.010f + 0.012f * (float)(q >> 12 & 3) / 3, u[3], v[3];
        for (int c = 0; c < 3; c++) { u[c] = R[c] / zoom * hw; v[c] = U[c] / zoom * hh; }
        float p[3][3];
        for (int c = 0; c < 3; c++) {
            float o = cam_eye[c] + F[c] * D;
            p[0][c] = o + (u[c] * co + v[c] * si) * tip;
            p[1][c] = o + (u[c] * (co - si * w) + v[c] * (si + co * w)) * 1.45f;
            p[2][c] = o + (u[c] * (co + si * w) + v[c] * (si - co * w)) * 1.45f;
        }
        Vtx *o = room(3);
        if (!o) return;
        int wu = VIEW_WHITE[0], wv = VIEW_WHITE[1], on = (int)(230 * k1);
        o[0] = vtx(p[0], COOL, 0, wu, wv); o[1] = vtx(p[1], COOL, on, wu, wv); o[2] = vtx(p[2], COOL, on, wu, wv);
    }
}
/* the view widens and trembles; the camera comes nearer, so the car keeps its size */
static void rush_camera(const Game *g, float *back, float *jx, float *jy) {
    float k = rush * (2 - fminf(1, rush)) ; /* quick at first */
    if (k > 1.2f) k = 1.2f;
    zoom = 1 - 0.15f * k;
    *back -= 1.0f * k;
    if (g->state != ST_PLAY) return;
    *jx += sinf(g->state_time * 47) * 0.012f * k; *jy += sinf(g->state_time * 61 + 1) * 0.016f * k;
}
static void widen(void) {
    for (int r = 0; r < 2; r++) for (int c = 0; c < 4; c++) out->view.m[r][c] *= zoom;
}
