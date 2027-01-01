/* Part of view.c: the coin rain. The rules are in streak.h. */
static float rain_height(const Game *g, const Coin *c) { /* a coin that has just left the truck still falls and bounces */
    if (!c->rain || g->bank <= 0) return 0;
    float t = (bank_ahead(g) - 5 - (c->s - g->t)) / fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12);
    if (t < 0) t = 0;
    return t < 0.30f ? 2.2f * (1 - t * t / 0.09f) : t < 0.62f ? 1.1f * sinf((t - 0.30f) * 9.8f) : 0;
}
static void draw_bank(const Game *g) { /* the open lorry, a gold sign over its load, and a heap of coins that sinks */
    if (g->bank <= 0 || g->exit.state == EX_ON) return;
    float s = bank_ahead(g), left = g->bank / BANK_TIME;
    Pose p = PLAIN;
    p.pitch = g->bank_vy * 0.02f; p.roll = 0.05f * sinf(g->time * 9); p.yaw = (lane_x(g->bank_lane) - g->bank_x) * 0.05f;
    if (s > 222 || s < -14) return;
    shadow(s, g->bank_x, 0.04f, 1.35f, 6.1f, (Rgb){ 12, 10, 28 });
    Item *it = add(M_CARGO, s, g->bank_x, g->bank_y, p);
    if (!it) return;
    static const Rgb GOLD = { 255, 200, 40 }, DEEP = { 24, 92, 70 };
    const Mat34 m = it->m;
    float a[4][3];
    layer = L_WORLD;
    static const float SIGN[2][3] = { { -1.35f, 3.15f, -6.15f }, { 1.35f, 4.15f, -5.85f } };
    ink_box(&m, SIGN[0], SIGN[1], 0.06f, DEEP);
    const float w = 0.092f, x0 = -11.5f * w;
    const char *t = "BANK";
    for (int k = 0; k < 4; k++)
        for (int c = 0; c < 5; c++)
            for (int r = 0; r < 7; r++) {
                const u8 f = FONT[t[k] - 32][c];
                if (!(f >> r & 1)) continue;
                int e = r;
                while (e < 7 && (f >> e & 1)) e++;
                float x = x0 + (float)(k * 6 + c) * w, y1 = 3.98f - (float)r * w, y0 = 3.98f - (float)e * w;
                local(&m, x, y0, -6.2f, a[0]); local(&m, x + w, y0, -6.2f, a[1]); local(&m, x + w, y1, -6.2f, a[2]); local(&m, x, y1, -6.2f, a[3]);
                quad(a[0], a[1], a[2], a[3], GOLD);
                r = e;
            }
    for (int k = 0; k < 3; k++) { /* the heap */
        float high = 1.15f + (1.5f - 0.45f * (float)k) * left, side = 1.02f - 0.26f * (float)k;
        const float lo[3] = { -side, 1.1f, -6.12f - 0.02f * (float)k }, hi[3] = { side, high - (k ? 0 : 0.35f), -5.9f };
        ink_box(&m, lo, hi, 0.03f, k & 1 ? YELLOW : GOLD);
    }
    float e[3];
    on_model(&m, 0, 2.0f, -6.4f, e); glow(e, 2.6f, GOLD, 120);
    for (int k = 0; k < 6; k++) { /* coins in the air behind it */
        float f = fmodf(g->time * 1.9f + (float)k / 6, 1);
        u32 q = hash_u32((u32)k + 70);
        Pose c = PLAIN;
        c.yaw = g->time * 9 + (float)k; c.pitch = g->time * 5;
        if (g->bank > 0.8f) add(M_COIN, s - 6.2f - 5.5f * f, g->bank_x + ((float)(q & 15) / 7.5f - 1) * (0.6f + 1.6f * f), g->bank_y + 2.0f + 2.6f * f - 4.4f * f * f, c);
    }
}
