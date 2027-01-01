/* Part of view.c: the neon light of the fever and the panel of the best score on the road, and what the screen says about the
 * combo. The rules are in streak.h. */

/* 0..1: comes up quickly, goes away over the last second */
static float fever_light(const Game *g) {
    float a = g->state == ST_DEAD ? 0 : fminf(g->fever, (FEVER_TIME - g->fever) * 2.5f);
    return a < 0 ? 0 : a > 1 ? 1 : a;
}
/* Pink, violet, blue and back, sliding slowly along the road. Its brightness hardly changes and a point of the picture sees
 * less than one turn a second at any speed: nothing flashes. */
static Rgb neon_at(const Game *g, float s) {
    static const Rgb C[4] = { { 255, 70, 180 }, { 176, 96, 255 }, { 60, 190, 255 }, { 176, 96, 255 } };
    float t = s / 66 + 8 - g->time * 0.6f;
    t = (t - floorf(t)) * 4;
    int k = (int)t & 3;
    return mix(C[k], C[(k + 1) & 3], t - floorf(t));
}
static void fever_road(const Game *g) { /* called once glow_tint is known: the whole road takes the colours, at no cost */
    float a = fever_light(g);
    for (int i = 0; i < NODES && a > 0; i++) glow_tint[i] = mix(glow_tint[i], neon_at(g, node0 + (float)i * SEG_LEN), 0.62f * a);
}
static void fever_glow(const Game *g) { /* two tubes of light along the rails, and light under the car */
    float a = fever_light(g);
    if (a <= 0) return;
    const Uv t = { (s16)((UV(GLOW).u0 + UV(GLOW).u1) / 2), UV(GLOW).v0, (s16)((UV(GLOW).u0 + UV(GLOW).u1) / 2), UV(GLOW).v1 };
    layer = L_GLOW;
    if (g->exit.state != EX_ON) for (int i = BACK - 1; i + 2 < NODES; i += 2) {
        float s = node0 + (float)i * SEG_LEN, h = 0.34f + s * 0.004f, p[4][3];
        Rgb c0 = neon_at(g, s), c1 = neon_at(g, s + 2 * SEG_LEN);
        for (int side = -1; side <= 1; side += 2) {
            float x = (float)side * (EDGE - 0.05f);
            at(&node[i], x, 1.0f - h, p[0]); at(&node[i + 2], x, 1.0f - h, p[1]); at(&node[i + 2], x, 1.0f + h, p[2]); at(&node[i], x, 1.0f + h, p[3]);
            pic(p[0], p[1], p[2], p[3], t, c0, c1, (int)(235 * a));
        }
    }
    layer = L_BEAM;
    lay(-3.6f, 3.6f, g->x - 2.4f, g->x + 2.4f, g->support + 0.05f, UV(POOL), neon_at(g, 0), (int)(210 * a), 1);
}

/* capitals and figures standing over the road, in the strokes of the HUD font; w, h: size of one of its points */
static void road_text(const char *t, const Node *n, float top, float w, float h, Rgb c) {
    float x0 = -(float)(strlen(t) * 6 - 1) * w / 2, p[4][3];
    for (; *t; t++, x0 += 6 * w) {
        const u8 *f = FONT[*t - 32];
        for (int a = 0; a < 5; a++)
            for (int r = 0; r < 7; r++) {
                if (!(f[a] >> r & 1)) continue;
                int e = r;
                while (e < 7 && (f[a] >> e & 1)) e++;
                float x = x0 + (float)a * w, y1 = top - (float)r * h, y0 = top - (float)e * h;
                at(n, x, y0, p[0]); at(n, x + w, y0, p[1]); at(n, x + w, y1, p[2]); at(n, x, y1, p[3]);
                quad(p[0], p[1], p[2], p[3], c);
                r = e;
            }
    }
}
static void board(const Node *n, float x0, float y0, float x1, float y1, Rgb c) {
    float p[4][3];
    at(n, x0, y0, p[0]); at(n, x1, y0, p[1]); at(n, x1, y1, p[2]); at(n, x0, y1, p[3]);
    quad(p[0], p[1], p[2], p[3], c);
}
static void build_best(const Game *g) { /* the panel, and a chequered line under it */
    float s = g->mark_at - g->dist;
    if (g->demo || g->mark < BEST_LEAST || g->mark_at <= 0 || s > BEST_SEEN - 6 || s < -5) return;
    if (s > tube_to || (s > TUBE_SIGHT && tube_to > TUBE_SIGHT && tube_from < TUBE_SIGHT)) return; /* behind the end of the tunnel */
    const bool small = g->exit.state == EX_ON && (int)(g->mark_at / SEG_LEN) < exit_end(&g->exit); /* on the small road of an exit */
    static const Rgb NIGHT = { 40, 26, 74 };
    const float POST = small ? SIDE_WIDE + 0.5f : EDGE + 0.05f, W = small ? 3.6f : 5.6f, wide = small ? SIDE_X : LINE, k0 = small ? 0.64f : 1;
    char t[16];
    layer = L_WORLD;
    for (int r = 0; r < 2; r++)
        for (int k = 0; k < 16; k++) {
            float x0 = -wide + 2 * wide * (float)k / 16, x1 = x0 + wide / 8, p[4][3];
            Node a = sample(s + (float)r * 0.9f), b = sample(s + (float)r * 0.9f + 0.9f);
            at(&a, x0, 0.03f, p[0]); at(&a, x1, 0.03f, p[1]); at(&b, x1, 0.03f, p[2]); at(&b, x0, 0.03f, p[3]);
            quad(p[0], p[1], p[2], p[3], (k + r) & 1 ? WHITE : INK);
        }
    if (s < 1) return; /* already over the camera */
    Node n[4];
    for (int k = 0; k < 4; k++) n[k] = sample(s - 0.12f * (float)k);
    for (int side = -1; side <= 1; side += 2) {
        float x = (float)side * POST;
        board(&n[0], x - 0.24f, 0, x + 0.24f, 9.0f, INK); board(&n[1], x - 0.16f, 0, x + 0.16f, 8.9f, YELLOW);
    }
    board(&n[0], -POST, 8.35f, POST, 8.95f, INK); board(&n[1], -POST, 8.45f, POST, 8.85f, YELLOW);
    board(&n[1], -W - 0.3f, 5.85f, W + 0.3f, 9.75f, INK); board(&n[2], -W - 0.15f, 6.0f, W + 0.15f, 9.6f, PINK); board(&n[2], -W, 6.15f, W, 9.45f, NIGHT);
    road_text("BEST", &n[3], 9.2f, 0.36f * k0, 0.225f, YELLOW);
    snprintf(t, sizeof t, "%d", g->mark);
    road_text(t, &n[3], 7.4f, 0.2f * k0, 0.145f, WHITE);
    float e[3];
    for (int side = -1; side <= 1; side += 2) { at(&n[3], (float)side * W, 7.8f, e); glow(e, 3.2f, PINK, 110); }
}

/* ---- on the screen ------------------------------------------------------------------------------------------- */
#define BEST_CLOSE 1000.0f /* metres from which the points still missing are shown */
static bool best_close(const Game *g) { return g->state == ST_PLAY && g->mark >= BEST_LEAST && !g->mark_passed && g->mark_at > 0 && g->mark_at - g->dist < BEST_CLOSE && g->score <= g->mark; }
static Rgb score_color(const Game *g) { return g->mark_passed ? PINK : WHITE; } /* beyond the best one */
/* the combo under the coins: how long it is, how near the fever, and what the last line paid. right: its right side */
static void build_combo(const Game *g, int right, int y) {
    char s[24];
    const bool lost = g->combo_lost > 0 && !g->combo;
    if (g->state == ST_DEAD || (!g->combo && !lost)) return;
    rounded(right - 82, y, 90, 24, 6, INK, 165);
    if (lost) snprintf(s, sizeof s, "LINE MISSED"); /* and the row of points is empty again */
    else snprintf(s, sizeof s, "FEVER %d/%d", g->combo, COMBO_FEVER); /* whole lines, out of those it takes */
    text(s, right - 10, y + 4, 1, RIGHT, false, lost ? RED : g->combo_show > 0 ? WHITE : CYAN);
    for (int k = 0; k < COMBO_FEVER; k++) rect(right - 70 + k * 4, y + 15, 3, 5, k < g->combo ? PINK : INK, 255); /* 15 of them */
    if (g->combo_show > 0 && g->combo_paid) {
        snprintf(s, sizeof s, "+%d", g->combo_paid);
        text(s, right - 88, y + 5, 2, RIGHT, true, YELLOW);
    }
}
/* two lines on a dark ground: advice, in the place of the messages */
static void tip_lines(const char *big, const char *small, int cx, int y, Rgb c) {
    int a = text_w(big, 2), b = text_w(small, 1), n = (a > b ? a : b) + 20;
    rounded(cx - n / 2, y - 3, n, 35, 7, INK, 190);
    text(big, cx, y + 1, 2, CENTER, false, c);
    text(small, cx, y + 20, 1, CENTER, false, WHITE);
}
static void fever_lines(const Game *g, int cx, int y) { /* y: where the messages go */
    char s[48], again[48];
    if (g->popup > 0 && g->popup_type == PW_FEVER) { /* under the large letters: what it gives */
        int n = text_w("COINS ON EVERY LANE: TAKE THEM ALL!", 1) + 16;
        rounded(cx - n / 2, y - 1, n, 13, 5, INK, 185);
        text("COINS ON EVERY LANE: TAKE THEM ALL!", cx, y + 2, 1, CENTER, false, WHITE);
        return;
    }
    if (g->popup > 0) return;
    switch (g->fever_tip) {
    case FT_HOW: snprintf(s, sizeof s, "%d IN A ROW START THE COIN FEVER", COMBO_FEVER); tip_lines("GRAB WHOLE COIN LINES!", s, cx, y, YELLOW); break;
    case FT_NEAR: tip_lines("2 MORE LINES!", "THEN THE COIN FEVER STARTS", cx, y, PINK); break;
    case FT_LOST: tip_lines("LINE NOT FINISHED!", "THE FEVER COUNT IS BACK TO 0", cx, y, RED); break;
    case FT_OVER: snprintf(s, sizeof s, "FEVER OVER: +%d COINS", g->fever_won % 10000); snprintf(again, sizeof again, "%d WHOLE LINES START IT AGAIN", COMBO_FEVER); tip_lines(s, again, cx, y, PINK); break;
    default: break;
    }
}
