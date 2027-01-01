/* Part of view.c, Windows only: the whole game on one wide screen. The canvas is VIEW_H = 360 high and view_w wide, so a
 * letter of size 1 is 32 pixels high at 2560 x 1440. The dashboard, the menus and the prices are those of the console. */
static const Rgb PC_PANEL = { 36, 28, 58 }, PC_HEAD = { 58, 42, 92 }, PC_OFF = { 62, 52, 88 };

/* ---- the mouse: see view_pc_api.h ---- */
Zone view_zone[MAX_ZONE];
int view_n_zone;
float view_mouse_x = -1, view_mouse_y;
PcMenu pc_page;
const u8 OPT_ORDER[OPT_ROWS] = { VOL_RADIO, VOL_FX, VOL_VOICE, OPT_CONTROLS, OPT_RUMBLE, OPT_MUSIC, OR_CREDITS };
static void zone(int x, int y, int w, int h, int kind, int value) {
    if (view_n_zone < MAX_ZONE) view_zone[view_n_zone++] = (Zone){ (s16)(x + origin_x), (s16)(y + origin_y), (s16)w, (s16)h, (u8)kind, (s16)value };
}
const Zone *view_zone_at(float x, float y) {
    for (int i = view_n_zone - 1; i >= 0; i--) {
        const Zone *z = &view_zone[i];
        if (x >= z->x && x < z->x + z->w && y >= z->y && y < z->y + z->h) return z;
    }
    return NULL;
}
static void pc_frame(int x, int y, int w, int h, Rgb c) { rect(x, y, w, 1, c, 255); rect(x, y + h - 1, w, 1, c, 255); rect(x, y + 1, 1, h - 2, c, 255); rect(x + w - 1, y + 1, 1, h - 2, c, 255); }
static void pc_hover(void) { /* last of all */
    const Zone *z = view_mouse_x < 0 ? NULL : view_zone_at(view_mouse_x, view_mouse_y);
    if (z && z->kind != Z_PAGE && z->kind != Z_ROW) pc_frame(z->x - 1, z->y - 1, z->w + 2, z->h + 2, WHITE);
}

static void pc_begin(void) { panel = out->top; panel_n = &out->n_top; origin_x = origin_y = 0; key_b = "ESC"; key_select = "ESC"; view_shift = 0; view_logo.a = 0; view_n_zone = 0; }
static void pc_glass(int x, int y, int w, int h) { rounded(x, y, w, h, 8, INK, 170); }
/* a text that begins with a button: the button and its words can be clicked; "1 2 RADIO" has two buttons, each for itself */
static void pc_click_text(const char *s, int x, int y, int k) {
    if (!(*s > 0 && *s < CAPS)) return;
    const int up = k > 1 ? 4 : 5, h = k > 1 ? 22 : 17;
    if (s[1] > 0 && s[1] < CAPS) {
        int first = cap_w(s[0], k) + 1;
        zone(x - 2, y - up, first + 1, h, Z_CAP, s[0]); zone(x + first, y - up, text_w(s, k) - first + 2, h, Z_CAP, s[1]);
    } else zone(x - 2, y - up, text_w(s, k) + 4, h, Z_CAP, *s);
}
/* hints along the foot of the picture, spread evenly; two lines when the window is too narrow for one, y is the last */
#define PC_HINT_STEP 15
static int pc_hint_split(const char *const *s, int n) { /* how many go on the first of two lines, 0 = one line is enough */
    int all = 0, best = 0, least = 1 << 20;
    for (int k = 0; k < n; k++) all += text_w(s[k], 1);
    if (all + 10 * (n - 1) <= view_w - 24) return 0;
    for (int k = 0, sum = 0; k < n - 1; k++) {
        sum += text_w(s[k], 1);
        int wide = sum + 10 * k > all - sum + 10 * (n - k - 2) ? sum + 10 * k : all - sum + 10 * (n - k - 2);
        if (wide < least) { least = wide; best = k + 1; }
    }
    return best;
}
static void pc_hint_line(const char *const *s, int n, int y) {
    int all = 0;
    for (int k = 0; k < n; k++) all += text_w(s[k], 1);
    int gap = (view_w - 24 - all) / (n + 1);
    if (gap > 26) gap = 26;
    int x = (view_w - all - gap * (n - 1)) / 2;
    for (int k = 0; k < n; k++) { glyphs(s[k], x, y, 1, false, WHITE); pc_click_text(s[k], x, y, 1); x += text_w(s[k], 1) + gap; }
}
static void pc_hints(const char *const *all, int of, int y) {
    const char *s[8];
    int n = 0;
    for (int k = 0; k < of; k++) if (*all[k]) s[n++] = all[k];
    int first = pc_hint_split(s, n);
    if (first) pc_hint_line(s, first, y - PC_HINT_STEP);
    pc_hint_line(s + first, n - first, y);
}
static void pc_ask_quit(void) {
    if (!view_quit) return;
    view_n_zone = 0; /* nothing else can be clicked */
    rect(0, 0, view_w, VIEW_H, INK, 150);
    int x = view_w / 2 - 150;
    rounded(x, 128, 300, 96, 10, INK, 255); rounded(x + 2, 130, 296, 92, 9, PC_PANEL, 255);
    text("LEAVE THE GAME?", view_w / 2, 146, 3, CENTER, true, YELLOW);
    const char *const A = K_A " YES, LEAVE", *const B = K_B " STAY";
    int w = text_w(A, 2) + 24 + text_w(B, 2);
    glyphs(A, view_w / 2 - w / 2, 188, 2, false, WHITE); glyphs(B, view_w / 2 - w / 2 + text_w(A, 2) + 24, 188, 2, false, WHITE);
    pc_click_text(A, view_w / 2 - w / 2, 188, 2); pc_click_text(B, view_w / 2 - w / 2 + text_w(A, 2) + 24, 188, 2);
}
static void pc_radio(int y, bool always) {
    const RadioHud *r = &view_radio;
    bool fresh = r->popup > 0;
    if (!r->station[0] || (!fresh && !always)) return;
    char s[160];
    snprintf(s, sizeof s, K_L " %s " K_R, r->station);
    int w = text_w(s, 1), w2 = text_w(r->line, 1), tall = r->line[0] ? 34 : 21;
    if (w2 > w) w = w2;
    rounded(-8, y - tall, w + 30, tall, 8, INK, fresh ? 235 : 150);
    if (fresh) rect(0, y - tall, 4, tall, PINK, 255);
    glyphs(s, 12, y - tall + 7, 1, false, fresh ? YELLOW : CYAN);
    if (r->line[0]) glyphs(r->line, 12, y - 13, 1, false, WHITE);
    int first = cap_w(K_L[0], 1) + 2, last = cap_w(K_R[0], 1) + 2, end = 12 + text_w(s, 1);
    zone(10, y - tall + 2, first + 2, 17, Z_CAP, K_L[0]); zone(end - last, y - tall + 2, last + 2, 17, Z_CAP, K_R[0]);
}

/* ---- on the road ---- */
static void pc_dash(const Game *g) { /* the bar and the figures of the console's dashboard */
    const int w = 132, h = 66, x = view_w - w - 12, y = VIEW_H - h - 12;
    static const Rgb BLUE = { 40, 90, 240 };
    char s[16];
    pc_glass(x, y, w, h);
    if (g->police > 0) { /* the lights of the police behind */
        bool odd = (int)(g->state_time * LAMP_RATE) & 1;
        rounded(x + (odd ? 8 : w / 2), y - 7, w / 2 - 8, 5, 2, odd ? RED : BLUE, 255);
    }
    float kmh = g->state == ST_PLAY || g->state == ST_DEAD ? game_velocity(g) * 3.6f : 0;
    int lit = (int)(kmh / 300 * 24);
    for (int k = 0; k < 24; k++) {
        int tall = 5 + k * 3 / 4;
        rounded(x + 9 + k * 5 - k / 5, y + 28 - tall, 3, tall, 1, k >= lit ? PC_OFF : k < 14 ? CYAN : k < 20 ? YELLOW : RED, 255);
    }
    snprintf(s, sizeof s, "%d", (int)kmh);
    text(s, x + 78, y + 32, 4, RIGHT, true, WHITE);
    text("KM/H", x + 85, y + 46, 2, LEFT, true, CYAN);
    if (g->charm) charm_icon(g->charm, x - 20, y + h - 20); /* the lucky charm on board */
    build_cat(g, x + w - 44, y - (g->police > 0 ? 52 : 44));
}
static bool pc_help(const Game *g) { /* the first seconds of a run: at the foot, clear of the car */
    if (g->time > HELP_TIME || g->state != ST_PLAY) return false;
    static const char *const WHAT[3] = { "STEER", "JUMP", "FLATTEN" };
    const char *const KEY[3] = { view_key[PK_LEFT][0], view_key[PK_JUMP][0], view_key[PK_FLAT][0] }, *const other = view_key[PK_RIGHT][0];
    float late = g->time - (HELP_TIME - 0.25f);
    int w[3], kw[3], more = cap_letters(other, UF_1) + 9, all = 2 * 16, y = VIEW_H - 23;
    if (more < 13) more = 13;
    for (int k = 0; k < 3; k++) {
        kw[k] = view_keys ? k ? cap_w((char)k, 1) : 26 : cap_letters(KEY[k], UF_1) + 9;
        if (kw[k] < 13) kw[k] = 13;
        all += w[k] = kw[k] + 5 + text_w(WHAT[k], 1) + (k ? 17 : view_keys ? 0 : more + 2);
    }
    const int room = view_w - 132 - 12 - 8; /* up to the speed, see pc_dash */
    int x = view_w / 2 - all / 2;
    if (x + all + 12 > room) x = room - all - 12;
    if (x < 20) { x = view_w / 2 - all / 2; y -= 78; } /* long names of keys in a narrow window: above the speed */
    if (late > 0) y += (int)(late * 400);
    pc_glass(x - 12, y - 13, all + 24, 26);
    for (int k = 0; k < 3; x += w[k++] + 16) {
        int tx = x + kw[k] + 5;
        if (!view_keys) {
            key_cap(KEY[k], x, y, 13, kw[k]);
            if (!k) { key_cap(other, x + kw[k] + 2, y, 13, more); tx += more + 2; }
        } else if (k) cap((char)k, x, y, 13, kw[k]);
        else icon(UI_STICK26, x, y - 13, WHITE);
        text(WHAT[k], tx, y - 4, 1, LEFT, false, WHITE);
        if (k) icon(k == 1 ? UI_UP14 : UI_DOWN14, tx + 2 + text_w(WHAT[k], 1), y - 7, k == 1 ? CYAN : YELLOW);
    }
    return true;
}
/* ---- the challenge of the day, see daily.h ---- */
static int pc_daily_line(void) { /* during a run, under the score; returns where the next line goes */
    Challenge c = daily_challenge(daily.day);
    char s[40], n[24];
    bool done = daily.given || daily.reached;
    if (done) snprintf(s, sizeof s, "TODAY'S CHALLENGE: DONE!"); else daily_text(&c, s, sizeof s);
    daily_count(&c, n, sizeof n);
    int w = text_w(s, 1), all = done ? w : w + 10 + text_w(n, 1);
    pc_glass(-8, 72, all + 30, 18);
    glyphs(s, 12, 77, 1, false, done ? POWER_RGB[PW_SAVED] : WHITE);
    if (!done) glyphs(n, 22 + w, 77, 1, false, CYAN);
    return 94;
}
static int pc_task_line(const Game *g) { /* the challenge and the missions in turn */
    int turn = career_turn(g);
    if (turn < 0) return pc_daily_line();
    char s[48], n[24];
    mission_text(&career.m[turn], s, sizeof s); mission_count(&career.m[turn], true, n, sizeof n);
    int w = text_w(s, 1) + 10 + text_w(n, 1);
    pc_glass(-8, 72, w + 30, 18);
    mission_line(&career.m[turn], true, 12, 77, w);
    return 94;
}
static void pc_rank_band(int y) { /* title screen, under the challenge; opens the page of the missions */
    char s[16];
    const char *const name = RANK[career.rank].name;
    snprintf(s, sizeof s, "RANK %d", career.rank + 1);
    int w = text_w(s, 1) + 6 + text_w(name, 1), wide = w > text_w("MISSIONS >", 1) ? w : text_w("MISSIONS >", 1);
    const int x = view_w - wide - 24;
    pc_glass(x, y, view_w - x + 8, 34);
    zone(x, y, view_w - x, 34, Z_MENU, MA_MISSIONS);
    glyphs(s, view_w - 14 - w, y + 7, 1, false, WHITE); glyphs(name, view_w - 14 - text_w(name, 1), y + 7, 1, false, YELLOW);
    glyphs("MISSIONS >", view_w - 14 - text_w("MISSIONS >", 1), y + 21, 1, false, CYAN);
}
static void pc_daily_band(int y) { /* title screen, under the purse; opens the page */
    const Rgb green = POWER_RGB[PW_SAVED];
    Challenge c = daily_challenge(daily.day);
    char s[40];
    daily_text(&c, s, sizeof s);
    int wide = text_w(s, 1) + 24, least = view_w > 560 ? 160 : 142; /* a narrow window has Hinata close by */
    const int x = view_w - (wide > least ? wide : least);
    int at = x + 10;
    pc_glass(x, y, view_w - x + 8, 52);
    zone(x, y, view_w - x, 52, Z_MENU, MA_DAILY);
    if (!view_keys) { int w = cap_letters(view_key[PK_MORE][0], UF_1) + 9; if (w < 13) w = 13; key_cap(view_key[PK_MORE][0], at, y + 13, 13, w); at += w + 5; }
    glyphs("TODAY", at, y + 9, 1, false, daily.given ? green : PINK);
    if (daily.given) text("DONE!", view_w - 14, y + 6, 2, RIGHT, true, green); else daily_reward(&c, view_w - 14, y + 6);
    glyphs(s, x + 10, y + 25, 1, false, WHITE);
    daily_count(&c, s, sizeof s);
    int w = text_w(s, 1);
    daily_bar(x + 10, y + 38, view_w - 14 - x - 10 - w - 6, 8, (float)daily_progress() / (float)c.goal, daily.given ? green : CYAN);
    glyphs(s, view_w - 14 - w, y + 38, 1, false, CYAN);
}
static void pc_stamps_band(int y) { /* title screen, under the challenge */
    char s[24];
    snprintf(s, sizeof s, "STAMPS %d / %d", stamps_count(), PL_COUNT);
    int w = text_w(s, 1) + 50, x = view_w - w;
    pc_glass(x, y, w + 8, 26);
    zone(x, y, w, 26, Z_MENU, MA_STAMPS);
    rounded(x + 8, y + 5, 22, 16, 3, PAPER, 255);
    rounded(x + 13, y + 7, 12, 12, 6, stamp_ink(PL_TOKYO), 255); rounded(x + 15, y + 9, 8, 8, 4, PAPER, 255); rounded(x + 17, y + 11, 4, 4, 2, stamp_ink(PL_TOKYO), 255);
    glyphs(s, x + 36, y + 9, 1, false, stamps_full() ? POWER_RGB[PW_SAVED] : YELLOW);
}
static void pc_status(const Game *g) {
    char s[48];
    const int W = view_w;
    pc_glass(-8, 10, 176, 58);
    snprintf(s, sizeof s, "%07d", g->score); text(s, 12, 16, 3, LEFT, true, score_color(g));
    int rate = (int)(game_rate(g) * 10 + 0.5f); /* what a metre is worth */
    if (rate > 0) { snprintf(s, sizeof s, "X%d.%d", rate / 10, rate % 10); text(s, 160, 25, 1, RIGHT, false, g->turbo > 0 ? POWER_RGB[PW_TURBO] : CYAN); } /* a wreck earns nothing: no X0.0 */
    word_tiles(12, 46, 1, g->won || g->word_done ? LETTERS_LEN : g->letters, false);
    wrench_icon(98, 45, 1, POWER_RGB[PW_WRENCH]);
    snprintf(s, sizeof s, "X%d", garage.wrenches + g->won - g->banked_won); text(s, 115, 48, 1, LEFT, false, WHITE);
    pc_glass(W - 122, 10, 130, 58);
    int rw = coin_rate(g, s, sizeof s);
    if (rw) { pc_glass(W - 126 - rw, 10, rw, 24); text(s, W - 126 - rw / 2, 15, 2, CENTER, false, POWER_RGB[PW_TURBO]); }
    snprintf(s, sizeof s, "%d", g->coins); text(s, W - 14, 16, 3, RIGHT, true, YELLOW);
    coin_icon(W - 14 - width(s, 3, true) - 20, 20);
    snprintf(s, sizeof s, "BEST %d", g->best); text(s, W - 14, 48, 1, RIGHT, false, PINK);
    if (g->state == ST_DEAD) return;
    const Exit *e = &g->exit;
    Running run[RUNNING];
    running(g, run);
    int y = pc_task_line(g);
    if (e->state == EX_AHEAD && g->state == ST_PLAY) y = build_exit_sign(g, y);
    if (best_close(g)) { pc_glass(-8, y, 148, 18); snprintf(s, sizeof s, "%d TO BEST", g->mark + 1 - g->score); text(s, 12, y + 5, 1, LEFT, false, PINK); y += 22; }
    if (g->fever > 0) {
        pc_glass(-8, y, 148, 23); icon(UI_BOLT12, 12, y + 6, PINK); text("COIN FEVER", 30, y + 4, 1, LEFT, false, WHITE);
        rounded(30, y + 15, 98, 4, 2, INK, 255); rounded(30, y + 15, (int)(98 * g->fever / FEVER_TIME), 4, 2, PINK, 255);
        y += 27;
    }
    if (g->bank > 0) {
        pc_glass(-8, y, 148, 23); icon(UI_COIN14, 11, y + 5, YELLOW); text("COIN RAIN", 30, y + 4, 1, LEFT, false, YELLOW);
        rounded(30, y + 15, 98, 4, 2, INK, 255); rounded(30, y + 15, (int)(98 * g->bank / BANK_TIME), 4, 2, YELLOW, 255);
        y += 27;
    }
    build_combo(g, W - 4, g->life ? 96 : 74);
    for (int k = 0; k < RUNNING; k++) {
        const Rgb hue = run[k].hue;
        if (run[k].left <= 0) continue;
        pc_glass(-8, y, 148, 23);
        icon(run[k].what, 12, y + 6, hue);
        text(run[k].name, 30, y + 4, 1, LEFT, false, WHITE);
        rounded(30, y + 15, 98, 4, 2, INK, 255); rounded(30, y + 15, (int)(98 * run[k].left), 4, 2, hue, 255);
        y += 27;
    }
    if (g->life) { pc_glass(W - 122, 74, 130, 18); text("EXTRA LIFE", W - 14, 79, 1, RIGHT, false, POWER_RGB[PW_SAVED]); }
}
static void pc_result(const Game *g) {
    const int W = view_w, w = 372, h = (g->can_repair ? 266 : 232) + 46, x = (W - w) / 2, y = (VIEW_H - h) / 2 - 8;
    bool crash = g->end == END_CRASH;
    int wrenches = g->won + g->milestones, goals;
    Goal goal[2];
    char s[96];
    goals = career_goals(g, goal, 2);
    rounded(x, y, w, h, 10, INK, 225);
    const char *what = crash_title(g);
    int big = what[strspn(what, "ABCDEGHOPRSTU!")] ? 3 : 5; /* see view.c */
    text(what, W / 2, y + (big == 5 ? 9 : 20), big, CENTER, true, crash ? YELLOW : RED);
    if (!new_rank_line(W / 2, y + 52)) text(game_tip(g), W / 2, y + 52, 1, CENTER, false, CYAN);
    snprintf(s, sizeof s, "SCORE %d", g->score); text(s, W / 2, y + 66, 3, CENTER, false, WHITE);
    if (g->new_best) text("NEW BEST!", W / 2, y + 93, 2, CENTER, true, PINK);
    else { snprintf(s, sizeof s, "BEST %d", g->best); text(s, W / 2, y + 93, 2, CENTER, false, CYAN); }
    snprintf(s, sizeof s, "%.1f KM     %d:%02d     TOP SPEED %d KM/H", g->dist / 1000, (int)g->time / 60, (int)g->time % 60, (int)(g->top_speed * 3.6f));
    text(s, W / 2, y + 115, 1, CENTER, false, WHITE);
    earned_line(g, s, sizeof s); text(s, W / 2, y + 128, 1, CENTER, false, YELLOW);
    if (garage_news(s, sizeof s)) text(s, W / 2, y + 141, 1, CENTER, false, PINK);
    else if (goals > 0) goal_line(&goal[0], W / 2, y + 141, w - 16); /* what is nearest comes first */
    if (wrenches) snprintf(s, sizeof s, "+%d WRENCH%s THIS RUN!", wrenches, wrenches > 1 ? "ES" : "");
    else snprintf(s, sizeof s, "%s", goals > 1 ? goal[1].text : "");
    if (daily.reached) { /* what the challenge of the day paid, beside the wrenches or in place of the next one */
        Challenge c = daily_challenge(daily.day);
        char won[48];
        snprintf(won, sizeof won, "CHALLENGE DONE: +%d %s", c.wrenches ? c.wrenches : c.coins, c.wrenches ? "WRENCH" : "COINS");
        int all = text_w(won, 1) + (wrenches ? 15 + text_w(s, 1) : 0);
        glyphs(won, W / 2 - all / 2, y + 160, 1, false, POWER_RGB[PW_SAVED]);
        if (wrenches) glyphs(s, W / 2 - all / 2 + all - text_w(s, 1), y + 160, 1, false, POWER_RGB[PW_WRENCH]);
    } else text(s, W / 2, y + 160, 1, CENTER, false, wrenches ? POWER_RGB[PW_WRENCH] : CYAN);
    for (int i = 0; i < MISSIONS; i++) { mission_line(&career.m[i], true, x + 40, y + 177 + i * 14, w - 80); rect(x + 40, y + 187 + i * 14, w - 80, 1, PC_OFF, 255); rect(x + 40, y + 187 + i * 14, (int)((float)(w - 80) * mission_part(&career.m[i], true)), 1, CYAN, 255); }
    int at = y + 223;
    if (g->can_repair) {
        bool buy = garage.wrenches <= 0; /* a wrench may be bought on the spot, asked twice */
        if (!buy) snprintf(s, sizeof s, K_Y " REPAIR (%d WRENCH%s LEFT)", garage.wrenches, garage.wrenches > 1 ? "ES" : "");
        else snprintf(s, sizeof s, g->buy_sure ? K_Y " YES, PAY %d COINS" : K_Y " REPAIR FOR %d COINS", garage_crash_price(g));
        button(x + 40, at, w - 80, 30, s, g->buy_sure ? PINK : POWER_RGB[PW_WRENCH], INK);
        zone(x + 40, at, w - 80, 30, Z_CAP, K_Y[0]);
        at += 34;
    }
    if (g->state_time <= 1) return;
    button(x + 40, at, w - 80, 30, K_START " DRIVE AGAIN", YELLOW, INK); /* always there, never blinking */
    zone(x + 40, at, w - 80, 30, Z_CAP, K_START[0]);
    const char *const more[2] = { K_X " GARAGE", K_B " MENU" };
    int mx = (W - text_w(more[0], 1) - 15 - text_w(more[1], 1)) / 2;
    for (int k = 0; k < 2; mx += text_w(more[k++], 1) + 15) { glyphs(more[k], mx, at + 38, 1, false, WHITE); pc_click_text(more[k], mx, at + 38, 1); }
}
/* ESC BACK, as wide as its words; returns where it ends */
static int pc_back(int x, int y) {
    const char *const s = K_B " BACK";
    int w = text_w(s, 2) + 20;
    button(x, y, w, GB_BUTTON_H, s, PC_OFF, WHITE);
    zone(x, y, w, GB_BUTTON_H, Z_CAP, K_B[0]);
    return x + w;
}
static void pc_sheet(int x, int y, int w, int h, const char *title) {
    rounded(x - 4, y - 4, w + 8, h + 8, 6, INK, 255);
    rect(x, y, w, h, PC_PANEL, 255); rect(x, y, w, 26, PC_HEAD, 255); rect(x, y + 26, w, 2, PINK, 255);
    text(title, x + 10, y + 6, 2, LEFT, true, WHITE);
}
static void pc_options(void) { /* the volumes and the credits of the console, and what only this version has */
    static const char *const WHAT[OPT_ROWS] = { "RADIO", "EFFECTS", "HINATA", "CONTROLS", "VIBRATION", "MY MUSIC", "CREDITS" };
    const int w = 340, x = (view_w - w) / 2, y = 14;
    const char *hint = "< > VOLUME";
    pc_sheet(x, y, w, 292, "OPTIONS");
    for (int k = 0; k < OPT_ROWS; k++) {
        int id = OPT_ORDER[k], at = y + 33 + k * 31;
        bool on = id == menu.row;
        const Rgb c = on ? YELLOW : WHITE;
        if (on) rounded(x + 6, at, w - 12, 30, 8, PC_HEAD, 255);
        zone(x + 6, at, w - 12, 30, Z_ROW, id);
        text(WHAT[k], x + 16, at + 8, 2, LEFT, false, c);
        if (id < VOL_COUNT) {
            for (int i = 0; i < VOL_MAX; i++) {
                int h = 9 + i * 4, bx = x + 172 + i * 31;
                rounded(bx, at + 28 - h, 27, h, 4, INK, 255);
                rounded(bx + 1, at + 29 - h, 25, h - 2, 3, i >= garage.volume[id] ? PC_OFF : on ? YELLOW : CYAN, 255);
                zone(bx, at + 1, 27, 28, Z_MENU, MA_LEVEL + 10 * id + i + 1);
            }
            continue;
        }
        text(id == OPT_RUMBLE ? pc_page.rumble ? "ON" : "OFF" : id == OPT_MUSIC ? "OPEN FOLDER >" : ">", x + w - 16, at + 8, 2, RIGHT, false, on ? YELLOW : id == OPT_RUMBLE && !pc_page.rumble ? WHITE : CYAN);
    }
    if (menu.row == OPT_CONTROLS) hint = "SEE AND CHANGE THE KEYS";
    else if (menu.row == OPT_RUMBLE) hint = "FOR XBOX PADS";
    else if (menu.row == OPT_MUSIC) hint = pc_page.note == PN_FOLDER ? "THE FOLDER DID NOT OPEN" : "NEW SONGS PLAY AFTER A RESTART";
    else if (menu.row == OR_CREDITS) hint = "";
    int end = pc_back(x + 10, y + 255);
    glyphs(hint, end + 14, y + 268, 1, false, CYAN);
}
static void pc_key_list(int x, int y, const char *key, const char *what) {
    int w = cap_letters(key, UF_1) + 9;
    key_cap(key, x, y, 13, w < 13 ? 13 : w);
    glyphs(what, x + 44, y - 4, 1, false, WHITE);
}
static void pc_controls(void) {
    static const char *const WHAT[PK_COUNT] = { "STEER LEFT", "STEER RIGHT", "JUMP", "FLATTEN", "PAUSE", "RADIO, PREVIOUS", "RADIO, NEXT", "GARAGE, NEXT PAGE", "LIVERY", "REPAIR", "CHALLENGE, COMPARE" };
    static const char PAD[PK_COUNT] = { 0, 0, K_A[0], K_B[0], K_START[0], K_L[0], K_R[0], K_X[0], K_Y[0], K_Y[0], 0 };
    const PcMenu *p = &pc_page;
    const int w = 480, x = (view_w - w) / 2, y = 8, col = x + 150, step = 70;
    char s[48];
    pc_sheet(x, y, w, 344, "CONTROLS");
    glyphs("KEYBOARD", col, y + 33, 1, false, CYAN); glyphs("PAD", x + 384, y + 33, 1, false, CYAN);
    for (int a = 0; a < PK_COUNT; a++) {
        int at = y + 44 + a * 17, mid = at + 8;
        if (a == p->row) rounded(x + 6, at, w - 12, 17, 4, PC_HEAD, 255);
        glyphs(WHAT[a], x + 16, mid - 4, 1, false, a == p->row ? YELLOW : WHITE);
        for (int i = 0; i < PK_SLOTS; i++) {
            const char *k = view_key[a][i];
            int kx = col + i * step, kw = cap_letters(k, UF_1) + 13;
            bool on = a == p->row && i == p->slot;
            if (on) rounded(kx - 2, at + 1, step - 6, 15, 4, p->wait ? PINK : YELLOW, 255);
            else rounded(kx - 2, at + 1, step - 6, 15, 4, INK, 90);
            if (on && p->wait) glyphs("...", kx + 25, mid - 5, 1, false, INK);
            else if (*k) key_cap(k, kx + (step - 10 - kw) / 2, mid, 13, kw);
            zone(kx - 2, at + 1, step - 6, 15, Z_KEY, 10 * a + i);
        }
        if (!PAD[a]) { if (a <= PK_RIGHT) glyphs("STICK", x + 384, mid - 4, 1, false, WHITE); continue; }
        int kind = view_keys;
        if (!kind) view_keys = PAD_XBOX; /* no pad in hand: the usual one */
        cap(PAD[a], x + 384, mid, 13, cap_w(PAD[a], 1));
        view_keys = kind;
    }
    int at = y + 239;
    glyphs("READY-MADE", x + 16, at + 7, 1, false, p->row == PK_COUNT ? YELLOW : WHITE);
    for (int i = 0; i < 2; i++) {
        bool on = p->row == PK_COUNT && i == p->slot;
        int bx = col - 2 + i * 158;
        if (i) snprintf(s, sizeof s, "%s  FIRST", p->letters); else snprintf(s, sizeof s, "ARROWS FIRST  (NORMAL)");
        rounded(bx, at, 150, 21, 5, INK, 255); rounded(bx + 1, at + 1, 148, 19, 4, on ? YELLOW : PC_OFF, 255);
        glyphs(s, bx + (150 - text_w(s, 1)) / 2, at + 7, 1, false, on ? INK : WHITE);
        zone(bx, at, 150, 21, Z_PRESET, i);
    }
    static const char *const LIST[6][2] = { { "ENTER", "START, CHOOSE" }, { "F11", "FULL SCREEN OR WINDOW" }, { "ESC", "PAUSE, GO BACK" }, { "F3", "PICTURES PER SECOND" }, { "O", "OPTIONS, ON THE TITLE SCREEN" }, { "D", "DRIVE, FROM THE GARAGE" } };
    for (int k = 0; k < 6; k++) pc_key_list(x + 16 + k % 2 * 236, y + 273 + k / 2 * 15, LIST[k][0], LIST[k][1]);
    const char *say = p->wait ? "PRESS THE NEW KEY     ESC TO KEEP THE OLD ONE" : p->note == PN_KEPT ? "THAT KEY ALREADY HAS A JOB IN THE MENUS" : p->note == PN_LAST ? "EVERY ACTION NEEDS AT LEAST ONE KEY" : NULL;
    int foot = y + 327;
    if (say) { glyphs(say, x + (w - text_w(say, 1)) / 2, foot, 1, false, p->wait ? YELLOW : PINK); return; }
    const char *const HINT[2] = { K_A " CHANGE", K_B " BACK" };
    int hx = x + 16;
    for (int k = 0; k < 2; k++) {
        glyphs(HINT[k], hx, foot, 1, false, WHITE); pc_click_text(HINT[k], hx, foot, 1);
        hx += text_w(HINT[k], 1) + 20;
        if (k) continue;
        int kw = cap_letters("DEL", UF_1) + 9;
        key_cap("DEL", hx, foot + 4, 13, kw); glyphs("REMOVE", hx + kw + 4, foot, 1, false, WHITE);
        zone(hx - 2, foot - 5, kw + 8 + text_w("REMOVE", 1), 17, Z_REMOVE, 0);
        hx += kw + 4 + text_w("REMOVE", 1) + 20;
    }
    glyphs("THE MOUSE WORKS IN EVERY MENU", x + w - 16 - text_w("THE MOUSE WORKS IN EVERY MENU", 1), foot, 1, false, CYAN);
}
static void pc_menu(const Game *g, MenuPage page) { /* the page of the console's lower screen, in the middle */
    if (page == MP_OPTIONS) { if (pc_page.controls) pc_controls(); else pc_options(); return; }
    origin_x = view_w / 2 - BOT_W / 2; origin_y = 60;
    rounded(-4, -4, BOT_W + 8, BOT_H + 8, 6, INK, 255);
    zone(0, 0, BOT_W, BOT_H, Z_PAGE, 0);
    build_menu(g, page, "START");
    if (page == MP_DAILY || page == MP_MISSIONS || page == MP_STAMPS) {
        rect(0, GB_BUTTON_Y, BOT_W, GB_BUTTON_H, PC_PANEL, 255);
        int x = pc_back(GB_BACK_X, GB_BUTTON_Y) + 10;
        key_start = "ENTER";
        button(x, GB_BUTTON_Y, BOT_W - 10 - x, GB_BUTTON_H, K_START " DRIVE", YELLOW, INK);
        zone(x, GB_BUTTON_Y, BOT_W - 10 - x, GB_BUTTON_H, Z_CAP, K_START[0]);
    }
    if (page == MP_CREDITS) { /* its row of buttons again, wide enough for the names of the keys */
        rect(0, GB_BUTTON_Y, BOT_W, GB_BUTTON_H, PC_PANEL, 255);
        int x = pc_back(GB_BACK_X, GB_BUTTON_Y) + 10;
        button(x, GB_BUTTON_Y, BOT_W - 10 - x, GB_BUTTON_H, "NEXT >", CYAN, INK);
        zone(x, GB_BUTTON_Y, BOT_W - 10 - x, GB_BUTTON_H, Z_MENU, MA_RIGHT);
    }
    origin_x = origin_y = 0;
}
static void pc_hud(const Game *g) {
    static const char *const SAY[PW_COUNT] = { "", "MAGNET!", "TURBO!", "SAVED!", "", "+1 WRENCH!", "REPAIRED!", "DETOUR!", "COIN FEVER!", "NEW BEST!", "COIN RAIN!", "LOST THEM!", "DODGED!", "ROAD BLOCK!",
                "" /* the choice is shown instead */, "COFFEE!", "RAMEN!", "FULL TANK!", "LUCKY CAT!",
#ifdef CR_TURBO_KEY
                "TURBO READY!", "+10 COINS!",
#endif
            };
    pc_begin();
    const int W = view_w;
    MenuPage page = menu_page(g);
    key_y = view_key[PK_REPAIR][0]; key_start = g->state == ST_DEAD ? "ENTER" : view_key[PK_PAUSE][0];
    if (page) {
        rect(0, 0, W, VIEW_H, INK, 140);
        if (page == MP_PAUSE) {
            pc_glass(W / 2 - 164, 8, 328, 46);
            for (int i = 0; i < MISSIONS; i++) mission_line(&career.m[i], true, W / 2 - 152, 14 + i * 13, 304);
        }
        pc_menu(g, page);
        if (!pc_page.controls) pc_radio(VIEW_H - 12, true);
        pc_hover();
        return;
    }
    pc_status(g);
    if (g->state != ST_DEAD) pc_dash(g);
    pc_radio(VIEW_H - (pc_help(g) ? 44 : 12), true);
    if (g->state == ST_PLAY) {
        const bool choice = build_rest_choice(g, W / 2, 44); /* in the place of the messages */
        const int low = choice ? 84 : g->popup > 0 ? 74 : 44;
        show_panel(g, W, below_combo(g, 74, 22));
        show_message(g, W / 2, below_news(g, low));
        show_duel(g, W / 2, below_news(g, low));
        if (!choice) fever_lines(g, W / 2, below_news(g, low));
        if (!choice && g->popup > 0) {
            if (g->popup_type == PW_LETTER) word_tiles(W / 2 - 59, 44, 2, g->letters, g->popup > 1.4f && ((int)(g->popup * 5) & 1));
            else if (g->popup_type == PW_DETOUR && g->exit.to) { char s[32]; snprintf(s, sizeof s, "TO %s!", place_name(g->exit.to)); text(s, W / 2, 44, 3, CENTER, true, POWER_RGB[PW_DETOUR]); }
            else text(SAY[g->popup_type], W / 2, 44, 3, CENTER, true, g->popup_type == PW_BANK ? YELLOW : POWER_RGB[g->popup_type]);
        }
        if (travel_shows(&g->travel, g->time) && g->exit.state != EX_ON && !toll_ahead(g)) build_new_stamp(g, W / 2, daily.reached && g->time < daily.reached_at + 3 ? 120 : g->popup > 0 ? 74 : 44);
        if (daily.reached && g->time < daily.reached_at + 3) { /* the goal of the day, and what it pays */
            Challenge c = daily_challenge(daily.day);
            int at = low;
            pc_glass(W / 2 - 92, at - 4, 184, 42);
            text("CHALLENGE DONE!", W / 2, at + 1, 2, CENTER, true, POWER_RGB[PW_SAVED]);
            daily_reward(&c, W / 2 + (c.wrenches ? 22 : 30), at + 20);
        } else if (!travel_shows(&g->travel, g->time) && (g->popup > 0 || !toll_ahead(g))) career_message(W / 2, low);
        if (g->popup <= 0) build_toll_panel(g, W / 2, 44);
        if (g->police > 0) {
            if ((int)(g->state_time * LAMP_RATE) & 1) text("POLICE!", W / 2, 12, 2, CENTER, true, RED);
            rounded(W / 2 - 61, 31, 122, 6, 3, INK, 255); rounded(W / 2 - 60, 32, (int)(120 * g->police / fmaxf(g->chase_len, 1)), 4, 2, RED, 255);
        } else if (g->hold <= 0 && g->time < 1.2f) text("GO!", W / 2, 44, 3, CENTER, true, YELLOW); /* high and small: the first cars stay in sight */
        if (g->hold > 0) { char s[8]; snprintf(s, sizeof s, "%d", (int)ceilf(g->hold / RESUME_BEAT) & 7); text(s, W / 2, 90, 7, CENTER, true, YELLOW); }
        else if (g->stomp_time > 0) { char s[16]; snprintf(s, sizeof s, "+%d", g->stomp); text(s, W / 2 + 90, 180 - (int)((STOMP_TIME - g->stomp_time) * 60), 2, LEFT, true, YELLOW); } /* beside the car */
    } else if (g->state == ST_DEAD && g->state_time > result_at(g)) { pc_result(g); pc_hover(); }
    if (view_debug[0]) text(view_debug, W / 2, 2, 1, CENTER, false, YELLOW);
}

/* ---- title: the workshop fills the screen ---- */
static bool pc_title(const Game *g, RenderList *rl) {
    if (g->state != ST_TITLE) return false;
    view_build_low(g, rl);
    pc_begin();
    const int W = view_w;
    const Car *c = &CARS[garage.car];
    MenuPage page = menu_page(g);
    char s[64];
    key_y = view_key[PK_LIVERY][0]; key_start = "ENTER"; key_b = page ? "ESC" : "O";
    if (page) {
        rect(0, 0, W, VIEW_H, INK, 150);
        key_start = "ESC";
        pc_menu(g, page);
        if (!pc_page.controls) pc_radio(VIEW_H - 12, true);
        pc_hover();
        return true;
    }
    view_logo = (Rect){ 14, 8, 210, 105, 0, 0, 2048, 2048, 255, 255, 255, 255 };
    pc_glass(W - 142, 10, 150, garage.wrenches > 0 ? 56 : 42);
    snprintf(s, sizeof s, "%d", garage.coins); text(s, W - 14, 17, 2, RIGHT, true, YELLOW); coin_icon(W - 14 - width(s, 2, true) - 18, 17);
    snprintf(s, sizeof s, "BEST SCORE %d", g->best); text(s, W - 14, 38, 1, RIGHT, false, CYAN);
    if (garage.wrenches > 0) { snprintf(s, sizeof s, "WRENCHES %d", garage.wrenches); text(s, W - 14, 52, 1, RIGHT, false, WHITE); }
    int band = garage.wrenches > 0 ? 70 : 56;
    if (daily.day) { pc_daily_band(band); band += 56; }
    pc_rank_band(band); pc_stamps_band(band + 38);
    icon(UI_SIGN_BY, W - 83, 199, INK); icon(UI_SIGN_BY, W - 84, 198, YELLOW);
    icon(UI_SIGN_ANKI, W - 82, 200, INK); icon(UI_SIGN_ANKI, W - 84, 198, PINK);
    const bool team = livery_is_team(garage.livery[garage.car]); /* no colour to choose then */
    const char *const HINT[] = { "< > CAR", team ? "" : "UP DOWN COLOUR", K_Y " LIVERY", K_X " GARAGE AND HINATA", K_B " OPTIONS", K_SELECT " LEAVE", K_L K_R " RADIO" };
    const int top = pc_hint_split(HINT, 7) ? 276 - PC_HINT_STEP : 276; /* the strip is higher when its hints take two lines */
    pc_radio(top - 14, false);
    /* the car, its colour, and what the buttons do */
    rect(0, top - 2, W, 2, PINK, 255); rect(0, top, W, VIEW_H - top + 60, INK, 215); /* below the canvas too: a 4:3 window shows a little more */
    snprintf(s, sizeof s, "%s %s", c->brand, c->model);
    const char *const go = K_START " DRIVE";
    const int w = text_w(go, 2) + 44, bx = W - w - 14, big = 60 + width(s, 3, true) + 12 > bx ? 2 : 3, ny = top + (big == 3 ? 8 : 12), nx = 52 + width(s, big, true);
    text(s, 40, ny, big, LEFT, true, YELLOW);
    text("<", 16, top + 8, 3, LEFT, false, CYAN); text(">", nx, top + 8, 3, LEFT, false, CYAN);
    zone(10, top + 5, 24, 27, Z_GARAGE, GA_LEFT); zone(nx - 6, top + 5, 24, 27, Z_GARAGE, GA_RIGHT);
    int l = garage.livery[garage.car];
    if (livery_is_team(l)) glyphs("TEAM COLOURS", 40, top + 39, 1, false, CYAN);
    else for (int k = 0; k < PAINT_SHOWN; k++) {
        int x = 40 + k * 17;
        if (PAINT_LIST[k] == garage.paint[garage.car]) rect(x - 2, top + 35, 17, 17, WHITE, 255);
        rect(x, top + 37, 13, 13, INK, 255); rect(x + 1, top + 38, 11, 11, PAINTS[PAINT_LIST[k]].c, 255);
        zone(x - 2, top + 35, 17, 17, Z_GARAGE, GA_PAINT + PAINT_LIST[k]);
    }
    button(bx, top + 11, w, 36, "", YELLOW, INK);
    glyphs(go, bx + 22, top + 22, 2, false, INK);
    zone(bx, top + 11, w, 36, Z_CAP, K_START[0]);
    pc_hints(HINT, 7, 342);
    key_b = "ESC";
    pc_ask_quit();
    pc_hover();
    return true;
}

/* ---- garage, wardrobe and tools: the picture on the left, the panel on the right ---- */
#define PC_SIDE 236
static void pc_buy(const char *s, bool dim, bool sure, int x, int y, int w) { zone(x, y, w, 32, Z_GARAGE, GA_OK); button(x, y, w, 32, s, dim ? PC_OFF : sure ? PINK : YELLOW, dim ? WHITE : INK); }
static void pc_car(int x, int y, int w) { /* the car shown: its qualities, colours and livery */
    char s[64];
    static const char *const WHAT[3] = { "TURN", "SCORE", "COINS" };
    int id = garage.shown, l = garage.livery[id];
    const Car *c = &CARS[id];
    const int level[3] = { c->turn, c->score, c->coins };
    const float gain[3] = { car_turn(id), car_score(id), car_coins(id) };
    snprintf(s, sizeof s, "%d/%d", car_place(id) + 1, CAR_COUNT); text(s, x + w - 12, y + 14, 1, RIGHT, false, CYAN);
    if (garage_mystery(id)) { /* the feat, and how far it is */
        int need, done = garage_feat(c->win, &need);
        text("CHALLENGE", x + 14, y + 12, 2, LEFT, false, CYAN);
        text("? ? ?", x + w / 2, y + 52, 3, CENTER, true, WHITE);
        text("HOW TO WIN IT", x + w / 2, y + 104, 1, CENTER, false, CYAN);
        garage_feat_text(c->win, s, sizeof s); text(s, x + w / 2, y + 122, text_w(s, 2) > w - 20 ? 1 : 2, CENTER, false, YELLOW);
        rounded(x + 14, y + 148, w - 28, 11, 5, INK, 255);
        if (done) rounded(x + 15, y + 149, 8 + (w - 38) * done / need, 9, 4, PINK, 255);
        snprintf(s, sizeof s, "%d/%d", done, need); text(s, x + w / 2, y + 168, 2, CENTER, false, WHITE);
        return;
    }
    text(c->brand, x + 14, y + 12, 2, LEFT, false, CYAN);
    text(c->model, x + 14, y + 33, width(c->model, 3, true) > w - 28 ? 2 : 3, LEFT, true, WHITE);
    for (int k = 0; k < 3; k++) {
        int at = y + 66 + k * 18;
        letters(WHAT[k], x + 14, at + 12, UF_KEY, k == 2 ? YELLOW : WHITE);
        for (int i = 0; i < 5; i++) rounded(x + 82 + i * 17, at, 15, 13, 3, i < level[k] ? (k == 2 ? YELLOW : k ? PINK : CYAN) : PC_OFF, 255);
        snprintf(s, sizeof s, "%+d%%", (int)lroundf((gain[k] - 1) * 100));
        if (level[k] != 3) text(s, x + w - 10, at + 3, 1, RIGHT, false, k == 2 ? YELLOW : k ? PINK : CYAN); /* what the bars are worth */
    }
    const bool team = livery_is_team(l); /* its colours cannot be changed */
    if (team) glyphs("TEAM COLOURS", x + (w - text_w("TEAM COLOURS", 2)) / 2, y + 152, 2, false, CYAN);
    else glyphs(PAINTS[garage.paint[id]].name, x + 14, y + 127, 1, false, WHITE);
    for (int k = 0; k < PAINT_SHOWN && !team; k++) {
        int px = x + 14 + k % 8 * 23, py = y + 142 + k / 8 * 23;
        if (PAINT_LIST[k] == garage.paint[id]) rect(px - 2, py - 2, 22, 22, WHITE, 255);
        rect(px, py, 18, 18, INK, 255); rect(px + 1, py + 1, 16, 16, PAINTS[PAINT_LIST[k]].c, 255);
        zone(px - 2, py - 2, 22, 22, Z_GARAGE, GA_PAINT + PAINT_LIST[k]);
    }
    snprintf(s, sizeof s, K_Y " %s", LIVERIES[l].name);
    button(x + 12, y + 192, w - 24, 28, s, l ? PINK : PC_OFF, l ? INK : WHITE);
    zone(x + 12, y + 192, w - 24, 28, Z_GARAGE, GA_LIVERY);
}
static void pc_compare(int x, int y, int w) { /* the car shown next to the player's own, as on the console */
    static const char *const WHAT[3] = { "TURN", "SCORE", "COINS" };
    char s[64];
    const int id[2] = { garage.shown, garage.car }, half = (w - 28) / 2;
    text("COMPARE", x + 14, y + 11, 2, LEFT, true, YELLOW);
    snprintf(s, sizeof s, "%d/%d", car_place(id[0]) + 1, CAR_COUNT); text(s, x + w - 12, y + 14, 1, RIGHT, false, CYAN);
    for (int i = 0; i < 2; i++) {
        const int cx = x + 12 + i * (half + 4);
        const Car *c = &CARS[id[i]];
        rounded(cx, y + 32, half, 44, 6, i ? INK : YELLOW, 255);
        if (!i) {
            rounded(cx + 2, y + 34, half - 4, 40, 5, PC_HEAD, 255);
            text_fit(c->brand, cx + 3, y + 36, half - 6, 1, false, CYAN); text_fit(c->model, cx + 3, y + 53, half - 6, 2, true, WHITE);
        } else {
            rounded(cx + 18, y + 36, half - 36, 12, 4, CYAN, 255); glyphs("YOUR CAR", cx + (half - text_w("YOUR CAR", 1)) / 2, y + 38, 1, false, INK);
            text_fit(c->brand, cx + 3, y + 49, half - 6, 1, false, CYAN); text_fit(c->model, cx + 3, y + 60, half - 6, 1, false, WHITE);
        }
    }
    for (int k = 0; k < 3; k++) {
        const int at = y + 82 + k * 49, v[2] = { quality(id[0], k), quality(id[1], k) };
        const Rgb col = k == 2 ? YELLOW : k ? PINK : CYAN;
        glyphs(WHAT[k], x + (w - text_w(WHAT[k], 1)) / 2, at, 1, false, k == 2 ? YELLOW : WHITE);
        for (int i = 0; i < 2; i++) {
            const int cx = x + 12 + i * (half + 4);
            const bool best = v[i] > v[!i];
            rounded(cx, at + 11, half, 35, 5, best ? col : INK, 255);
            if (best) rounded(cx + 1, at + 12, half - 2, 33, 4, PC_HEAD, 255);
            snprintf(s, sizeof s, "%d%%", v[i]);
            text(s, cx + half / 2, at + 15, 2, CENTER, false, v[i] < v[!i] ? LESS : WHITE);
            for (int b = 0; b < 5; b++) rounded(cx + (half - 78) / 2 + b * 16, at + 34, 14, 7, 2, b < quality_bars(id[i], k) ? col : PC_OFF, 255);
        }
    }
}
static void pc_garage(const Game *g) {
    pc_begin();
    const int W = view_w, w = PC_SIDE - 24, x = W - w - 12, y = 48;
    static const char *const TAB[5] = { "CARS", "HINATA", "TOOLS", "TUNING", "CAPSULES" };
    char s[64];
    int page = garage.wardrobe ? 1 : garage.tools ? 2 : garage.tuning ? 3 : garage.gacha ? 4 : 0;
    GarageNote n = garage_note(g);
    bool sure = n == NOTE_SURE;
    view_shift = -(float)PC_SIDE / (float)W;
    key_y = view_key[PK_LIVERY][0]; key_start = "D"; key_select = view_key[PK_MORE][0];
    rect(0, 0, W, 34, PC_HEAD, 235); rect(0, 34, W, 2, PINK, 255);
    int tx = 14;
    for (int k = 0; k < 5; k++) {
        int tw = text_w(TAB[k], 2) + 22;
        if (k == page) rounded(tx, 5, tw, 24, 6, YELLOW, 255);
        glyphs(TAB[k], tx + 11, 10, 2, false, k == page ? INK : WHITE);
        zone(tx, 5, tw, 24, Z_TAB, k);
        tx += tw + 6;
    }
    glyphs(K_X, tx + 4, 10, 2, false, WHITE);
    snprintf(s, sizeof s, garage_level() < GARAGE_LEVELS ? "GARAGE LV %d  %d/%d" : "GARAGE LV %d", garage_level(), garage_cars(), GARAGE_AT[garage_level() % GARAGE_LEVELS]);
    if (tx + 52 + text_w(s, 1) < W - 88) glyphs(s, tx + 52, 14, 1, false, (Rgb){ 190, 180, 224 }); /* no room in a narrow window */
    snprintf(s, sizeof s, "%d", garage.coins); text(s, W - 14, 10, 2, RIGHT, true, YELLOW); coin_icon(W - 14 - width(s, 2, true) - 18, 10);
    rounded(x, y, w, 274, 10, INK, 200);
    int price = 0;
    if (page == 0) {
        int id = garage.shown;
        bool mine = garage_owns(id);
        price = CARS[id].price;
        if (garage.compare) pc_compare(x, y, w); else pc_car(x, y, w);
        const int side = W - PC_SIDE; /* the other cars; high, clear of Hinata */
        text("<", 16, 50, 3, LEFT, false, CYAN); text(">", side - 16, 50, 3, RIGHT, false, CYAN);
        zone(8, 44, 32, 32, Z_GARAGE, GA_LEFT); zone(side - 40, 44, 32, 32, Z_GARAGE, GA_RIGHT);
        if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", price);
        else snprintf(s, sizeof s, !mine ? K_A " YES, BUY IT" : id == garage.car ? "YOUR CAR" : K_A " SELECT");
        if (garage_mystery(id)) snprintf(s, sizeof s, "NOT FOR SALE");
        pc_buy(s, garage_mystery(id) || (mine ? id == garage.car : garage.coins < price), sure, x + 12, y + 234, w - 24);
    } else if (page == 1) {
        int o = garage.tried;
        bool mine = garage_has_outfit(o);
        price = OUTFITS[o].price;
        for (int i = 0; i < OUTFIT_COUNT; i++) {
            int at = y + 10 + i * 27;
            bool have = garage_has_outfit(i);
            zone(x + 8, at, w - 16, 25, Z_GARAGE, GA_OUTFIT + i);
            if (i == o) rounded(x + 8, at, w - 16, 25, 6, WHITE, 255);
            rounded(x + 10, at + 2, w - 20, 21, 4, i == garage.outfit ? PC_OFF : PC_HEAD, 255);
            glyphs(garage_hidden(i) ? "? COLLECT ALL CARDS" : OUTFITS[i].name, x + 18, at + 9, 1, false, WHITE);
            if (garage_hidden(i)) snprintf(s, sizeof s, "%d/%d", garage_cards(), OUTFITS_SOLD);
            else if (have) snprintf(s, sizeof s, i == garage.outfit ? "WEARING IT" : "YOURS"); else snprintf(s, sizeof s, "%d", OUTFITS[i].price);
            glyphs(s, x + w - 18 - text_w(s, 1), at + 9, 1, false, have ? CYAN : garage.coins >= OUTFITS[i].price ? YELLOW : DEAR);
            if (!have && garage.coins < OUTFITS[i].price) padlock(x + w - 32 - text_w(s, 1), at + 7, DEAR);
        }
        if (garage_hidden(o)) snprintf(s, sizeof s, "%d/%d CARDS", garage_cards(), OUTFITS_SOLD);
        else if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", price);
        else snprintf(s, sizeof s, !mine ? K_A " YES, BUY IT" : o == garage.outfit ? "WEARING IT" : K_A " WEAR IT");
        pc_buy(s, garage_hidden(o) || (mine ? o == garage.outfit : garage.coins < price), sure, x + 12, y + 234, w - 24);
    } else if (page == 3) {
        const int k = garage.row, o = garage.trying[k], state = part_state(k, o);
        price = PARTS[k][o].price;
        for (int i = 0; i < PART_KINDS; i++) {
            const int at = y + 10 + i * 45, t = garage.trying[i], st = part_state(i, t);
            const bool on = i == k;
            rounded(x + 8, at, w - 16, 41, 6, on ? WHITE : INK, 255); rounded(x + 10, at + 2, w - 20, 37, 4, on ? PC_HEAD : PC_OFF, 255);
            zone(x + 8, at, w - 16, 41, Z_GARAGE, GA_PART + 3 * i);
            zone(x + 10, at, 24, 41, Z_GARAGE, GA_PART + 3 * i + 1); zone(x + w - 34, at, 24, 41, Z_GARAGE, GA_PART + 3 * i + 2);
            glyphs("<", x + 17, at + 14, 2, false, CYAN); glyphs(">", x + w - 27, at + 14, 2, false, CYAN);
            glyphs(PART_KIND_NAME[i], x + 38, at + 6, 1, false, on ? YELLOW : WHITE);
            glyphs(PARTS[i][t].name, x + 38, at + 16, 1, false, WHITE);
            if (st) snprintf(s, sizeof s, st == 2 ? "FITTED" : "YOURS"); else snprintf(s, sizeof s, "%d COINS", PARTS[i][t].price);
            glyphs(s, x + 38, at + 27, 1, false, st ? CYAN : garage.coins >= PARTS[i][t].price ? YELLOW : DEAR);
            part_mark(i, t, x + w - 54, at + 14);
        }
        const char *const FOR = PARTS[k][o].what[0] ? PARTS[k][o].what : k == PART_CHARM ? "HANGS FROM THE MIRROR" : "BOUGHT ONCE FOR ALL YOUR CARS";
        glyphs(FOR, x + (w - text_w(FOR, 1)) / 2, y + 196, 1, false, WHITE);
        snprintf(s, sizeof s, !state && !sure ? K_A " BUY %d" : !state ? K_A " YES, BUY IT" : state == 2 ? "FITTED" : K_A " FIT IT", price);
        pc_buy(s, state ? state == 2 : garage.coins < price, sure, x + 12, y + 234, w - 24);
    } else if (page == 4) {
        const float t = garage_opening(g);
        const int need = garage_capsule_price(), all = garage_prize_count();
        text("CAPSULES", x + w / 2, y + 12, 2, CENTER, true, YELLOW);
        capsule_icon(x + 22, y + 42, 14, CAPSULE_RGB[0], CAPSULE_LID);
        text("TO OPEN", x + 62, y + 49, 2, LEFT, false, WHITE);
        snprintf(s, sizeof s, "%d", garage.capsules); text(s, x + 152, y + 43, 4, LEFT, true, garage.capsules ? YELLOW : LESS);
        snprintf(s, sizeof s, "NEXT ONE: %d MORE COINS", need - garage.capsule_coins); glyphs(s, x + (w - text_w(s, 1)) / 2, y + 86, 1, false, WHITE);
        rounded(x + 12, y + 100, w - 24, 9, 4, INK, 255); rounded(x + 13, y + 101, 4 + (int)((float)(w - 30) * (float)garage.capsule_coins / (float)need), 7, 3, YELLOW, 255);
        snprintf(s, sizeof s, "PRIZES %d/%d", garage_prizes_owned(), all); text(s, x + w / 2, y + 122, 2, CENTER, false, CYAN);
        for (int i = 0; i < all && i < 15; i++) {
            const int cx = x + w / 2 - 95 + i % 5 * 42, cy = y + 142 + i / 5 * 29;
            bool mine = garage_prize_owned(i) && !(t >= 0 && t < CAPSULE_SHOW && i == garage.prize);
            if (t >= CAPSULE_SHOW && i == garage.prize) rounded(cx - 3, cy - 3, 26, 26, 13, YELLOW, 255);
            capsule_icon(cx, cy, 10, mine ? CAPSULE_RGB[i % 4] : PC_OFF, mine ? CAPSULE_LID : LESS);
            if (!mine) glyphs("?", cx + 7, cy + 1, 1, false, INK);
        }
        if (t >= CAPSULE_SHOW) {
            prize_text(s, sizeof s);
            const int side = W - PC_SIDE, k = width(s, 3, true) > side - 40 ? 2 : 3, tw = width(s, k, true) + 28;
            rounded((side - tw) / 2, VIEW_H - 84, tw, 36, 8, INK, 215); text(s, side / 2, VIEW_H - 76 + (k == 2 ? 3 : 0), k, CENTER, true, YELLOW);
        }
        pc_buy(garage.capsules ? K_A " OPEN ONE" : "DRIVE TO WIN ONE", !garage.capsules, false, x + 12, y + 234, w - 24);
    } else {
        static const Rgb EDGE_OFF = { 150, 140, 184 };
        bool full = garage.wrenches >= WRENCH_MAX;
        price = WRENCH_PRICE;
        text("REPAIR WRENCH", x + w / 2, y + 12, 2, CENTER, true, YELLOW);
        icon(UI_WRENCH80, x + 21, y + 37, INK); icon(UI_WRENCH80, x + 18, y + 34, (Rgb){ 206, 212, 232 });
        text("YOU HAVE", x + 110, y + 46, 2, LEFT, false, WHITE);
        snprintf(s, sizeof s, "%d", garage.wrenches); text(s, x + 112, y + 70, 4, LEFT, true, YELLOW);
        static const char *const WHY[2] = { "AFTER A CRASH, A WRENCH REPAIRS", "YOUR CAR AND THE RUN GOES ON." };
        for (int k = 0; k < 2; k++) glyphs(WHY[k], x + (w - text_w(WHY[k], 1)) / 2, y + 124 + k * 13, 1, false, CYAN);
        for (int k = 0; k < LETTERS_LEN; k++) {
            const char one[2] = { LETTERS[k], 0 };
            bool have = g->word_done || k < garage.letters;
            int at = x + 11 + k * 32;
            rounded(at, y + 156, 30, 28, 6, have ? INK : EDGE_OFF, 255); rounded(at + 2, y + 158, 26, 24, 4, have ? YELLOW : PC_PANEL, 255);
            glyphs(one, at + (31 - text_w(one, 3)) / 2, y + 160, 3, false, have ? INK : EDGE_OFF);
        }
        const char *const FREE = g->word_done ? "WORD DONE, MORE TOMORROW" : "ONE FREE A DAY: FIND THE LETTERS";
        glyphs(FREE, x + (w - text_w(FREE, 1)) / 2, y + 194, 1, false, WHITE);
        int next = garage_next_milestone(), from = 0; /* the way to the one that all the runs together give */
        for (int k = 0; garage_milestone(k) < next; k++) from = garage_milestone(k);
        snprintf(s, sizeof s, "ANOTHER ONE IN %d POINTS", next - garage.total); glyphs(s, x + (w - text_w(s, 1)) / 2, y + 207, 1, false, WHITE);
        rounded(x + 12, y + 220, w - 24, 7, 3, INK, 255); rounded(x + 13, y + 221, 2 + (int)((float)(w - 28) * (float)(garage.total - from) / (float)(next - from)), 5, 2, CYAN, 255);
        snprintf(s, sizeof s, full ? "BOX IS FULL" : sure ? K_A " YES, BUY IT" : K_A " BUY %d", price);
        pc_buy(s, full || garage.coins < price, sure, x + 12, y + 234, w - 24);
    }
    const char *const CARS_HINT[] = { "< > CAR", livery_is_team(garage.livery[garage.shown]) ? "" : "UP DOWN COLOUR", K_Y " LIVERY", garage.shown == garage.car ? "" : K_SELECT " COMPARE", K_X " HINATA", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" },
               *const CMP_HINT[] = { "< > CAR", K_SELECT " CLOSE", K_START " DRIVE", K_L K_R " RADIO" },
               *const WEAR_HINT[] = { "UP DOWN OUTFIT", K_X " TOOLS", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" }, *const TUNE_HINT[] = { "< > CHOOSE", "UP DOWN ROW", K_X " CAPSULES", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" }, *const TOOL_HINT[] = { K_X " TUNING", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" }, *const GACHA_HINT[] = { K_X " CARS", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" }, *const SECRET_HINT[] = { "< > CAR", K_X " HINATA", K_B " BACK", K_L K_R " RADIO" };
    const bool secret = page == 0 && garage_mystery(garage.shown);
    const char *const *const hint = secret ? SECRET_HINT : page == 4 ? GACHA_HINT : page == 3 ? TUNE_HINT : garage.compare ? CMP_HINT : page == 0 ? CARS_HINT : page == 1 ? WEAR_HINT : TOOL_HINT;
    const int hints = garage.compare || secret ? 4 : page == 0 ? 8 : page == 1 ? 5 : page == 3 ? 6 : 4, high = pc_hint_split(hint, hints) ? 36 : 26;
    rect(0, VIEW_H - high, W, high + 60, INK, 215);
    pc_hints(hint, hints, high > 26 ? VIEW_H - 12 : VIEW_H - 17);
    pc_radio(VIEW_H - high - 10, false);
    pc_hover();
    if (n == NOTE_NONE || sure) return;
    snprintf(s, sizeof s, n == NOTE_POOR ? "%d MORE COINS NEEDED" : n == NOTE_BOUGHT ? garage.grew ? "YOUR GARAGE HAS GROWN!" : "IT IS YOURS!" : garage_mystery(garage.shown) ? "NOT FOR SALE: WIN IT!" : "BUY IT FIRST", price - garage.coins);
    int nw = text_w(s, 2) + 32, nx = (W - PC_SIDE - nw) / 2;
    rounded(nx, 48, nw, 28, 8, INK, 215);
    text(s, nx + 16, 55, 2, LEFT, false, n == NOTE_BOUGHT ? CYAN : DEAR);
}
