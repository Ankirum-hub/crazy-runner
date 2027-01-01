/* The best score is beaten: instead of the ordinary result, Hinata's face fills the right half of the top screen and the new score
 * the left one. Included by view.c. Only a picture: the buttons, and the moment from which they answer, are those of every result.
 * The road is not drawn meanwhile. Until the picture is in memory the ordinary result shows. */
#define RECORD_Z 1.72f        /* she stands in the plane of the screen, like the words; the rays and the sparks lie behind it */
#define RECORD_TOP 226.0f     /* where the slanted edge beside her meets the top and the foot of the screen, in its pixels */
#define RECORD_FOOT 178.0f
static float record_edge(float y) { return RECORD_TOP + (RECORD_FOOT - RECORD_TOP) * y / TOP_H; }
static bool record_shown(const Game *g) { return game_record_beaten(g) && g->state_time > result_at(g) && view_card_loaded == view_card(g); }
/* a pixel of the screen, at the distance z */
static void record_at(float x, float y, float z, float *o) {
    const float k = z * tanf(FOV_Y / 2) / (TOP_H / 2);
    o[0] = (x - TOP_W / 2) * k; o[1] = (TOP_H / 2 - y) * k; o[2] = z;
}
static void record_band(float from, float to, float push, float z, Rgb c) { /* along the edge, so many pixels to its right */
    float p[4][3];
    record_at(record_edge(TOP_H + 4) + from + push, TOP_H + 4, z, p[0]); record_at(record_edge(TOP_H + 4) + to + push, TOP_H + 4, z, p[1]);
    record_at(record_edge(-4) + to + push, -4, z, p[2]); record_at(record_edge(-4) + from + push, -4, z, p[3]);
    quad(p[0], p[1], p[2], p[3], c);
}
CONSOLE static void build_record(const Game *g) {
    static const Rgb NIGHT = { 30, 20, 56 }, RAY = { 52, 34, 92 }, LILAC = { 196, 150, 255 };
    const float eye[3] = { 0, 0, 0 }, to[3] = { 0, 0, 1 }, t = g->state_time - result_at(g), push = 250 * expf(-9 * t); /* she comes in from the right */
    out->focus = RECORD_Z / 0.868f; /* see album_camera */
    out->deep = 2.5f;               /* with the 3D slider at its end the rays are 14 pixels apart */
    look_at(eye, to);
    layer = L_WORLD;
    float p[4][3];
    record_at(-60, -40, 2.7f, p[0]); record_at(460, -40, 2.7f, p[1]); record_at(460, 280, 2.7f, p[2]); record_at(-60, 280, 2.7f, p[3]);
    quad(p[0], p[1], p[2], p[3], NIGHT);
    for (int i = 0; i < 16; i++) { /* rays that turn slowly behind her */
        const float a = 6.2831853f * ((float)i + 0.12f * t) / 16, b = a + 0.19f;
        record_at(300, 120, 2.6f, p[0]); record_at(300 + 420 * cosf(a), 120 + 420 * sinf(a), 2.6f, p[1]); record_at(300 + 420 * cosf(b), 120 + 420 * sinf(b), 2.6f, p[2]);
        tri(p[0], p[1], p[2], RAY);
    }
    record_band(-13, -8, push, RECORD_Z, PINK);
    record_band(-6, 1, push, RECORD_Z, YELLOW);
    /* her face: 259 pixels wide and high, more than what shows, for the 3D and for a slow drift */
    const float side = 259, x0 = 164 + push, y0 = -11 + 3.5f * sinf(0.5f * t);
    const float c[4][2] = { { record_edge(TOP_H + 3) + push, TOP_H + 3 }, { x0 + side, TOP_H + 3 }, { x0 + side, -3 }, { record_edge(-3) + push, -3 } };
    static const u8 CORNER[6] = { 0, 1, 2, 0, 2, 3 };
    layer = L_PLACE;
    out->card = true;
    Vtx *o = room(6);
    for (int i = 0; o && i < 6; i++) {
        const float *q = c[CORNER[i]];
        record_at(q[0], q[1], RECORD_Z, p[0]);
        o[i] = vtx(p[0], (Rgb){ 255, 255, 255 }, 255, (int)((q[0] - x0) / side * 2048), (int)((q[1] - y0) / side * 2048));
    }
    for (int i = 0; i < 14; i++) { /* sparks that rise on the side of the score */
        const float s = (float)i * 0.618f, u = fmodf(t * (0.10f + 0.05f * (float)(i % 3)) + s, 1), r = (0.010f + 0.006f * (float)(i % 4)) * sinf(3.1416f * u);
        record_at(210 * fmodf(s * 7.3f, 1), 250 - 260 * u, 2.2f, p[0]);
        layer = L_GLOW;
        sprite(p[0], r, r, t + s, UV(STAR), i % 3 ? LILAC : YELLOW, 170);
    }
    if (t < 0.25f) { record_at(300, 120, 1.6f, p[0]); glow(p[0], 1.2f, WHITE, (int)(220 * (1 - t / 0.25f))); }
}
/* one line of the left half, in two if it is too long; false = no room left */
static int record_y;
static void record_line(const char *s, int foot, Rgb c) {
    char a[96];
    while (*s && record_y + 8 <= foot) {
        const int w = (int)record_edge((float)record_y + 8) - 14 - 12;
        snprintf(a, sizeof a, "%s", s);
        while (text_w(a, 1) > w && strrchr(a, ' ')) *strrchr(a, ' ') = 0;
        text(a, 12, record_y, 1, LEFT, false, c);
        record_y += 12;
        s += strlen(a);
        while (*s == ' ') s++;
    }
}
CONSOLE static void build_record_top(const Game *g, const char *label) {
    char s[96];
    const int foot = 162;
    panel = out->top; panel_n = &out->n_top;
    text(crash_title(g), 12, 9, 1, LEFT, false, WHITE);
    text("NEW RECORD!", 12, 21, 3, LEFT, true, PINK);
    snprintf(s, sizeof s, "%d", g->score);
    const int k = width(s, 7, true) > 190 ? 4 : 7;
    text(s, 10, k == 7 ? 47 : 56, k, LEFT, true, YELLOW);
    record_y = 104;
    snprintf(s, sizeof s, "OLD BEST %d   +%d", g->mark, g->score - g->mark); record_line(s, foot, CYAN);
    snprintf(s, sizeof s, "%.1f KM   %d:%02d   %d KM/H", g->dist / 1000, (int)g->time / 60, (int)g->time % 60, (int)(g->top_speed * 3.6f)); record_line(s, foot, WHITE);
    snprintf(s, sizeof s, "+%d COIN%s", g->coins, g->coins == 1 ? "" : "S");
    if (career.run_done) { const size_t n = strlen(s); snprintf(s + n, sizeof s - n, "   MISSION%s +%d", career.run_done == 1 ? "" : "S", career.run_coins); }
    record_line(s, foot, YELLOW);
    /* then what matters most, as long as there is room */
    const int wrenches = g->won + g->milestones;
    if (career.run_rank) { snprintf(s, sizeof s, "NEW RANK: %s!", RANK[career.run_rank].name); record_line(s, foot, YELLOW); }
    if (daily.reached) { const Challenge c = daily_challenge(daily.day); snprintf(s, sizeof s, "CHALLENGE DONE: +%d %s", c.wrenches ? c.wrenches : c.coins, c.wrenches ? "WRENCH" : "COINS"); record_line(s, foot, YELLOW); }
    if (wrenches) { snprintf(s, sizeof s, "+%d WRENCH%s THIS RUN!", wrenches, wrenches > 1 ? "ES" : ""); record_line(s, foot, POWER_RGB[PW_WRENCH]); }
    if (garage_news(s, sizeof s)) record_line(s, foot, PINK);
    Goal goal[1];
    if (career_goals(g, goal, 1) > 0) record_line(goal[0].text, foot, goal[0].part >= GOAL_NEAR ? YELLOW : WHITE);
    if (g->state_time > 1) button(10, 167, 164, 23, K_START " DRIVE AGAIN", YELLOW, INK);
    if (!g->can_repair) return;
    snprintf(s, sizeof s, "%s %s", label[0] == 'E' ? "R" : K_Y, garage.wrenches <= 0 && g->buy_sure ? "SURE? PAY" : "REPAIR");
    rounded(10, 195, 158, 38, 8, INK, 200);
    wrench_icon(15, 200, 2, POWER_RGB[PW_WRENCH]);
    text(s, 50, 199, 2, LEFT, false, WHITE);
    if (garage.wrenches > 0) snprintf(s, sizeof s, "%d WRENCH%s LEFT", garage.wrenches, garage.wrenches > 1 ? "ES" : "");
    else snprintf(s, sizeof s, "FOR %d COINS", garage_crash_price(g));
    text(s, 52, 219, 1, LEFT, false, YELLOW);
}
