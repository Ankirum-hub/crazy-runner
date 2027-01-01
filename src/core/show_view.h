/* The meetings of shows.h on the screen, included by view.c: the black car of the rival, the lights of the boss, the messages. */

/* The rival drives a car of the garage, all black: another one in each place. */
static const u8 RIVAL_CAR[PL_COUNT] = {
    [PL_TOKYO] = CAR_HORIZON34, [PL_COUNTRY] = CAR_HORIZON31, [PL_FUJI] = CAR_DORITO, [PL_TOWN] = CAR_R12, [PL_HOKKAIDO] = CAR_P520, [PL_OSAKA] = CAR_SOUL,
    [PL_SEA] = CAR_SPACE, [PL_ITO] = CAR_GTO, [PL_KYOTO] = CAR_LADY,
    [PL_HIMEJI] = CAR_XNS, [PL_NAGOYA] = CAR_GTO, [PL_MORIOKA] = CAR_HORIZON32, [PL_HAKODATE] = CAR_B119, [PL_AOMORI] = CAR_P520, [PL_SHIRAKAWA] = CAR_SPACE,
    [PL_HARUNA] = CAR_T86, /* the car that is won by beating it */
    [PL_SHIKOKU] = CAR_BITE, [PL_NAGASAKI] = CAR_LADY, [PL_OKINAWA] = CAR_E112, [PL_FUKUOKA] = CAR_HORIZON33, [PL_KAGOSHIMA] = CAR_PESTO,
    [PL_YOKOHAMA] = CAR_COACH, [PL_WANGAN] = CAR_RAVEN, [PL_HAMAMATSU] = CAR_XNS,
};
/* a red arrow over the black car: that one, and no other */
static void rival_mark(const Game *g, float s, float x, float y) {
    if (g->show.left <= 0 || s < 5 || s > 170) return;
    const float far = 1 + s * 0.022f, up = y + 0.12f * far * (1 + sinf(g->state_time * 5));
    Node n = sample(s);
    float p[3][3];
    layer = L_WORLD;
    for (int e = 0; e < 2; e++) { /* dark edge, then colour; the edge a little behind */
        const float w = (e ? 0.42f : 0.60f) * far, h = (e ? 0.55f : 0.79f) * far, y0 = up - (e ? 0 : 0.15f * far);
        if (!e) n = sample(s + 0.05f); else n = sample(s);
        at(&n, x, y0, p[0]); at(&n, x + w, y0 + h, p[1]); at(&n, x - w, y0 + h, p[2]);
        tri(p[0], p[1], p[2], e ? RED : INK);
    }
}
/* the wake: arrows that run along the road to the black car, as far back as it pulls (see rival_step) */
static void rival_wake(const Game *g) {
    const Show *w = &g->show;
    if (w->kind != SH_RIVAL || w->left <= 0 || w->gap < 6 || w->gap > 110) return;
    const float STEP_ = 6.5f, run = fmodf(g->state_time * (1.6f + 1.4f * w->wake), 1);
    layer = L_SHADOW;
    for (int k = 0; k < 9; k++) {
        float z = w->gap - 5 - STEP_ * ((float)k + 1 - run), p[4][3];
        if (z < 3.2f) break; /* not under the car */
        float fade = k == 0 ? 1 - run : k == 8 ? run : 1; /* they come up and go out softly */
        const float up = 0.05f + z * 0.002f;
        int alpha = (int)((125 + 110 * w->wake) * fade);
        Node a = sample(z), b = sample(z + 1.5f), a2 = sample(z + 0.9f), b2 = sample(z + 2.4f);
        for (int side = -1; side <= 1; side += 2) {
            at(&a, w->x + (float)side * 1.05f, up, p[0]); at(&b, w->x, up, p[1]); at(&b2, w->x, up, p[2]); at(&a2, w->x + (float)side * 1.05f, up, p[3]);
            pic(p[0], p[1], p[2], p[3], UV(WHITE), CYAN, CYAN, alpha);
        }
    }
}
/* the finish of the duel: a chequered line under a chequered banner, which reach the player when the time is over */
static void rival_finish(const Game *g) {
    const Show *w = &g->show;
    if (w->kind != SH_RIVAL || w->left > RIVAL_LAST || w->gone > 1) return;
    const float v = game_velocity(g), s = w->left > 0 ? w->left * v : -w->gone * v, CELL = 1.5f;
    if (s > 200 || s < -12) return;
    const int N = (int)(2 * ROAD_HALF / CELL);
    const float half = (float)N * CELL / 2, up = 0.05f + (s > 0 ? s * 0.004f : 0); /* clear of the road, which is coarser far away */
    layer = L_SHADOW;
    lay(s, s + 2 * CELL, -half, half, up, UV(WHITE), WHITE, 235, 1);
    for (int k = 0; k < N; k++) { float x = -half + (float)k * CELL, z = s + (k & 1 ? CELL : 0); lay(z, z + CELL, x, x + CELL, up + 0.004f + up * 0.05f, UV(WHITE), INK, 255, 1); }
    if (s < 0.5f) return;
    const float LOW_ = 6.3f, B = 0.8f, edge = half + 0.5f; /* above every lorry */
    Node n = sample(s + CELL), m = sample(s + CELL - 0.06f);
    float p[4][3];
    layer = L_WORLD;
    for (int d = -1; d <= 1; d += 2) { /* its two posts */
        at(&n, (float)d * edge - 0.14f, 0, p[0]); at(&n, (float)d * edge + 0.14f, 0, p[1]); at(&n, (float)d * edge + 0.14f, LOW_, p[2]); at(&n, (float)d * edge - 0.14f, LOW_, p[3]);
        quad(p[0], p[1], p[2], p[3], INK);
    }
    at(&n, -edge - 0.25f, LOW_ - 0.15f, p[0]); at(&n, edge + 0.25f, LOW_ - 0.15f, p[1]); at(&n, edge + 0.25f, LOW_ + 2 * B + 0.15f, p[2]); at(&n, -edge - 0.25f, LOW_ + 2 * B + 0.15f, p[3]);
    quad(p[0], p[1], p[2], p[3], INK);
    const int C = 16;
    for (int k = 0; k < C; k++) {
        float w = 2 * edge / (float)C, x = -edge + (float)k * w, y = LOW_ + (k & 1 ? B : 0);
        at(&m, x, y, p[0]); at(&m, x + w, y, p[1]); at(&m, x + w, y + B, p[2]); at(&m, x, y + B, p[3]);
        quad(p[0], p[1], p[2], p[3], WHITE);
    }
}
static void draw_rival(const Game *g) {
    const Show *w = &g->show;
    rival_finish(g);
    rival_wake(g);
    static const Rgb RED_ = { 255, 40, 44 }, AURA = { 110, 50, 220 };
    float s = w->gap;
    if (w->kind != SH_RIVAL || s < -14 || s > 215) return;
    const CarLook *k = &CAR_LOOK[RIVAL_CAR[w->place]];
    float side = w->vx / 9, f = w->flat, sway = w->vx / fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12), e[3], p[4][3];
    Pose q = { side * 0.30f, w->y > 0 ? w->vy * 0.03f : 0, -side * 0.08f, 1 + 0.30f * f, 1 - 0.62f * f, 1 + 0.12f * f };
    int first = out->n_item;
    Item *it = add(M_CAR + RIVAL_CAR[w->place], s, w->x, w->y, q);
    if (it) { Mat34 m = it->m; add_wing(RIVAL_CAR[w->place], &m); } /* the model hides the wing of the factory when the player bought another for this car */
    if (it && s < 70) {
        Mat34 m = it->m;
        float turn = fmodf(g->dist / (k->wy * k->ws), 6.2831853f);
        for (int i = 0; i < 4; i++) add_wheel(RIVAL_CAR[w->place], &m, (i & 1 ? 1.0f : -1.0f) * track(k, i & 2), k->wy, i & 2 ? k->zf : k->zr, i & 2 ? side * 0.2f : 0, turn);
    }
    for (int i = first; i < out->n_item; i++) { /* black whatever its paint and its glass; only the lamps shine */
        out->item[i].light[0] = 0.085f; out->item[i].light[1] = 0.075f; out->item[i].light[2] = 0.13f;
    }
    if (it && s > 34) for (int i = first; i < out->n_item; i++) out->item[i].outline = 0; /* black on black at that distance */
    shadow(s, w->x, 0.036f, k->hw, k->hl, (Rgb){ 12, 10, 28 });
    layer = L_BEAM;
    lay(s - 4.2f, s + 3.6f, w->x - 2.6f, w->x + 2.6f, 0.045f, UV(POOL), AURA, 120, 1);
    if (!it) return;
    rival_mark(g, s, w->x, w->y + 2.15f);
    /* two red ribbons hang in the air along the way it came: the wake to follow */
    float back = 9 + 9 * w->wake, bright = 0.62f + 0.38f * w->wake;
    for (int d = -1; d <= 1; d += 2) {
        float lx = (float)d * (k->lx[0] + k->lx[1]) * 0.5f, y = w->y + k->ly * (1 - 0.6f * f), z = s + k->lz;
        Node n = sample(z - 0.05f);
        at(&n, w->x + lx, y, e);
        glow(e, 0.55f + s * 0.006f, RED_, 230);
        layer = L_GLOW;
        for (int c = 0; c < 3; c++) {
            float a = back * (float)c / 3, b = back * (float)(c + 1) / 3, h0 = 0.10f * (1 - (float)c / 3.4f), h1 = 0.10f * (1 - (float)(c + 1) / 3.4f);
            Node na = sample(z - a), nb = sample(z - b);
            float xa = w->x + lx - sway * a, xb = w->x + lx - sway * b;
            at(&na, xa - 0.6f * h0, y - h0, p[0]); at(&na, xa + 0.6f * h0, y + h0, p[1]); at(&nb, xb + 0.6f * h1, y + h1, p[2]); at(&nb, xb - 0.6f * h1, y - h1, p[3]);
            Uv t = UV(GLOW), mid = { (s16)((t.u0 + t.u1) / 2 - 2), (s16)((t.v0 + t.v1) / 2 - 2), (s16)((t.u0 + t.u1) / 2 + 2), (s16)((t.v0 + t.v1) / 2 + 2) };
            pic(p[0], p[1], p[2], p[3], mid, RED_, RED_, (int)(210 * bright * (1 - (float)c / 3)));
        }
    }
}
/* the lamps of the giant lorry; s: its middle */
static void boss_lights(const Game *g, const Obstacle *o, float s) {
    static const Rgb HUE[3] = { { 255, 80, 180 }, { 80, 220, 255 }, { 255, 206, 84 } };
    const Shape *k = obstacle_shape(o);
    float e[3];
    int beat = (int)(g->state_time * 2);
    if (o->kind == K_BOSS_RAMP) {
        Node n = sample(s - 1.45f), m = sample(s + 5.2f);
        for (int d = -1; d <= 1; d += 2) {
            at(&n, o->x + (float)d * 3, 0.95f, e); glow(e, 0.9f + s * 0.006f, (Rgb){ 255, 44, 40 }, s < 160 ? 190 : (int)(190 * (226 - s) / 66));
            if (s < 150) { at(&m, o->x + (float)d * 2.96f, 5.4f, e); glow(e, 1.7f, HUE[2], 90); }
        }
        if (s < 170) for (int c = 0; c < 3; c++) { at(&m, o->x + (float)(c - 1) * 2.4f, 8.15f, e); glow(e, 2.0f, HUE[(c + beat) % 3], 110); }
        layer = L_BEAM;
        if (s < 110) lay(s - k->hl - 7, s - k->hl + 1.5f, o->x - 3.6f, o->x + 3.6f, 0.04f, UV(POOL), HUE[0], 110, 1);
    } else if (o->kind == K_BOSS_BOX || o->kind == K_BOSS_CAB) {
        float inner = o->x < 0 ? 1.0f : -1.0f;
        layer = L_BEAM; /* the neon tubes colour the road beside it */
        if (s < 80) lay(s - 8, s + 8, o->x + inner * 1.6f, o->x + inner * 5.6f, 0.04f, UV(POOL), HUE[o->color % 2], 100, 2);
        if (o->kind == K_BOSS_CAB && s < 150) { Node m = sample(s + 1.2f); for (int c = 0; c < 3; c++) { at(&m, o->x + (float)(c - 1) * 2.4f, 8.15f, e); glow(e, 2.0f, HUE[(c + beat) % 3], 100); } }
    } else if (o->kind == K_LANTERN && s < 110) {
        Node m = sample(s - 0.1f);
        at(&m, o->x, TRUCK_H + 0.55f, e); glow(e, 1.7f, (Rgb){ 255, 110, 50 }, 120);
    }
}
/* below the extra life and the combo, which stand in the same corner; `life`: the height of the first */
static int below_combo(const Game *g, int y, int life) { return y + (g->life ? life : 0) + (g->combo || g->combo_lost > 0 ? 26 : 0); }
static int below_news(const Game *g, int y) {
    if (travel_shows(&g->travel, g->time) || toll_ahead(g)) return y + 65; /* a new stamp, or the lanes of the toll gate */
    return y + (career_news() || (daily.reached && g->time < daily.reached_at + 3) ? 40 : 0);
}
/* the state of the duel, a small panel whose right edge is `right`: who is in front, for how long still, by how much */
static void show_panel(const Game *g, int right, int y) {
    const Show *w = &g->show;
    if (w->kind != SH_RIVAL || w->left <= 0) return;
    char s[24];
    const int W = 118, x = right - W, bar = W - 18, mid = x + 8 + bar / 2;
    const bool lead = w->gap < 0;
    const Rgb hue = lead ? POWER_RGB[PW_SAVED] : RED;
    int m = (int)(fabsf(w->gap) + 0.5f), off = m > 60 ? bar / 2 : m * (bar / 2) / 60;
    rounded(x, y, W + 8, 47, 6, INK, 200);
    text(lead ? "1ST" : "2ND", x + 8, y + 5, 2, LEFT, true, hue);
    int left = (int)ceilf(w->left);
    snprintf(s, sizeof s, "%d:%02d", left / 60 % 10, left % 60);
    text(s, right - 10, y + 5, 2, RIGHT, false, w->left < 10 && ((int)(g->state_time * LAMP_RATE) & 1) ? RED : YELLOW);
    rounded(x + 8, y + 25, bar, 6, 3, (Rgb){ 72, 66, 100 }, 255); /* who pulls ahead: red to the left, green to the right */
    if (off > 1) rect(lead ? mid : mid - off, y + 25, off, 6, hue, 255);
    rect(mid - 1, y + 23, 2, 10, WHITE, 255);
    if (w->wake > 0.5f && !lead) snprintf(s, sizeof s, "WAKE! %d M TO GO", m % 1000);
    else snprintf(s, sizeof s, lead ? "YOU LEAD BY %d M" : "%d M TO CATCH UP", m % 1000);
    text(s, x + 8 + bar / 2, y + 35, 1, CENTER, false, w->wake > 0.5f && !lead ? CYAN : WHITE);
}
/* two lines on a dark ground, the same for advice and for the last seconds */
static void duel_lines(const char *big, const char *small, int cx, int y, Rgb c) {
    int a = text_w(big, 2), b = text_w(small, 1), n = (a > b ? a : b) + 20;
    rounded(cx - n / 2, y - 3, n, 35, 7, INK, 190);
    text(big, cx, y + 1, 2, CENTER, false, c);
    text(small, cx, y + 20, 1, CENTER, false, WHITE);
}
static void show_duel(const Game *g, int cx, int y) { /* in the place of the messages */
    static const struct { const char *big, *small; } TIP[TIP_COUNT] = {
        [TIP_WAKE] = { "FOLLOW THE ARROWS!", "BEHIND THE BLACK CAR YOU GO FASTER" }, [TIP_COINS] = { "GRAB COINS!", "EACH ONE BRINGS YOU CLOSER" },
#ifdef CR_TURBO_KEY
        [TIP_TURBO] = { "PRESS " K_Y ": TURBO!", "NOW IS THE TIME TO PASS IT" },
#else
        [TIP_TURBO] = { "TURBO: PASS IT NOW!", "YOU ARE MUCH FASTER THAN IT" },
#endif
        [TIP_LEAD] = { "YOU ARE IN FRONT!", "STAY THERE UNTIL 0:00" },
        [TIP_HIT] = { "YOU LOST GROUND!", "DO NOT TOUCH THE OTHER CARS" } };
    const Show *w = &g->show;
    if (w->kind != SH_RIVAL || w->left <= 0 || w->say_time > 0) return;
    const bool lead = w->gap < 0;
    if (w->left <= RIVAL_LAST) {
        char s[4];
        snprintf(s, sizeof s, "%d", (int)ceilf(w->left) % 10);
        const char *what = lead ? "STAY IN FRONT!" : "PASS IT!";
        int a = text_w(what, 2), n = a + 46;
        rounded(cx - n / 2, y - 3, n, 36, 7, INK, 190);
        text(s, cx - n / 2 + 20, y + 1, 4, CENTER, true, YELLOW);
        text(what, cx - n / 2 + 37, y + 9, 2, LEFT, false, lead ? POWER_RGB[PW_SAVED] : RED);
    } else if (w->tip && w->tip_time > 0) duel_lines(TIP[w->tip].big, TIP[w->tip].small, cx, y, w->tip == TIP_HIT ? RED : w->tip == TIP_LEAD ? POWER_RGB[PW_SAVED] : w->tip == TIP_WAKE ? CYAN : YELLOW);
}
/* what begins or what was won, in the middle of the screen, `y` = its top */
static void show_message(const Game *g, int cx, int y) {
    static const struct { const char *big, *small; } SAY[SAY_COUNT] = {
        [SAY_RIVAL] = { "RIVAL DUEL!", "BE IN FRONT OF THE BLACK CAR WHEN TIME RUNS OUT" }, [SAY_WON] = { "RIVAL BEATEN!", "" }, [SAY_LOST] = { "RIVAL WINS!", "" /* by how much, see below */ },
        [SAY_BOSS] = { "GIANT DEKOTORA!", "UP ITS RAMP, THEN ALONG ITS ROOF" }, [SAY_CLIMBED] = { "DEKOTORA CLIMBED!", "" },
        [SAY_GANG] = { "MOON CATS!", "KEEP TO THE FREE EDGE, OR JUMP" }, [SAY_PASSED] = { "GANG PASSED!", "" } };
    const Show *w = &g->show;
    if (w->say_time <= 0 || !w->say) return;
    const char *small = SAY[w->say].small;
    char by[48];
    if (w->say == SAY_LOST) { int m = (int)ceilf(w->margin); snprintf(by, sizeof by, "IT FINISHED %d M IN FRONT. IT WILL BE BACK!", m < 1 ? 1 : m % 1000); small = by; }
    text(SAY[w->say].big, cx, y, 3, CENTER, true, w->pay ? POWER_RGB[PW_SAVED] : w->say == SAY_LOST ? RED : PINK);
    if (w->pay) {
        char s[12];
        snprintf(s, sizeof s, "+%d", w->pay % 1000);
        int n = text_w(s, 2) + 18;
        coin_icon(cx - n / 2, y + 26); text(s, cx - n / 2 + 18, y + 26, 2, LEFT, false, YELLOW);
    } else {
        int n = text_w(small, 1) + 16;
        rounded(cx - n / 2, y + 25, n, 13, 5, INK, 185);
        text(small, cx, y + 28, 1, CENTER, false, WHITE);
    }
}
