/* Part of view.c, Windows only: the whole game on one wide screen. The canvas is VIEW_H = 360 high and view_w wide, so a
 * letter of size 1 is 32 pixels high at 2560 x 1440. The dashboard, the menus and the prices are those of the console. */
static const Rgb PC_PANEL = { 36, 28, 58 }, PC_HEAD = { 58, 42, 92 }, PC_OFF = { 62, 52, 88 };

static void pc_begin(void) { panel = out->top; panel_n = &out->n_top; origin_x = origin_y = 0; key_b = "ESC"; view_shift = 0; view_logo.a = 0; }
static void pc_glass(int x, int y, int w, int h) { rounded(x, y, w, h, 8, INK, 170); }
/* hints along the foot of the picture, spread evenly */
static void pc_hints(const char *const *s, int n, int y) {
    int all = 0;
    for (int k = 0; k < n; k++) all += text_w(s[k], 1);
    int gap = (view_w - 24 - all) / (n + 1);
    if (gap > 26) gap = 26;
    int x = (view_w - all - gap * (n - 1)) / 2;
    for (int k = 0; k < n; k++) { glyphs(s[k], x, y, 1, false, WHITE); x += text_w(s[k], 1) + gap; }
}
static void pc_ask_quit(void) {
    if (!view_quit) return;
    rect(0, 0, view_w, VIEW_H, INK, 150);
    int x = view_w / 2 - 150;
    rounded(x, 128, 300, 96, 10, INK, 255); rounded(x + 2, 130, 296, 92, 9, PC_PANEL, 255);
    text("LEAVE THE GAME?", view_w / 2, 146, 3, CENTER, true, YELLOW);
    const char *const A = K_A " YES, LEAVE", *const B = K_B " STAY";
    int w = text_w(A, 2) + 24 + text_w(B, 2);
    glyphs(A, view_w / 2 - w / 2, 188, 2, false, WHITE); glyphs(B, view_w / 2 - w / 2 + text_w(A, 2) + 24, 188, 2, false, WHITE);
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
}

/* ---- on the road ---- */
static void pc_dash(const Game *g) { /* the bar and the figures of the console's dashboard */
    const int w = 132, h = 66, x = view_w - w - 12, y = VIEW_H - h - 12;
    static const Rgb BLUE = { 40, 90, 240 };
    char s[16];
    pc_glass(x, y, w, h);
    if (g->police > 0) { /* the lights of the police behind */
        bool odd = (int)(g->state_time * 6) & 1;
        rounded(x + (odd ? 8 : w / 2), y - 7, w / 2 - 8, 5, 2, odd ? RED : BLUE, 255);
    }
    float kmh = g->state == ST_PLAY || g->state == ST_DEAD ? game_velocity(g) * 3.6f : 0;
    int lit = (int)(kmh / 250 * 24);
    for (int k = 0; k < 24; k++) {
        int tall = 5 + k * 3 / 4;
        rounded(x + 9 + k * 5 - k / 5, y + 28 - tall, 3, tall, 1, k >= lit ? PC_OFF : k < 14 ? CYAN : k < 20 ? YELLOW : RED, 255);
    }
    snprintf(s, sizeof s, "%d", (int)kmh);
    text(s, x + 78, y + 32, 4, RIGHT, true, WHITE);
    text("KM/H", x + 85, y + 46, 2, LEFT, true, CYAN);
}
static bool pc_help(const Game *g) { /* the first seconds of a run: at the foot, clear of the car */
    if (g->time > HELP_TIME || g->state != ST_PLAY) return false;
    static const char *const WHAT[3] = { "STEER", "JUMP", "FLATTEN" }, *const KEY[3] = { "< >", "SPACE", "DOWN" };
    float late = g->time - (HELP_TIME - 0.25f);
    int w[3], kw[3], all = 2 * 16, y = VIEW_H - 23 + (late > 0 ? (int)(late * 160) : 0);
    for (int k = 0; k < 3; k++) {
        kw[k] = view_keys ? k ? cap_w((char)k, 1) : 26 : cap_letters(KEY[k], UF_1) + 9;
        all += w[k] = kw[k] + 5 + text_w(WHAT[k], 1) + (k ? 17 : 0);
    }
    int x = view_w / 2 - all / 2;
    pc_glass(x - 12, y - 13, all + 24, 26);
    for (int k = 0; k < 3; x += w[k++] + 16) {
        if (!view_keys) key_cap(KEY[k], x, y, 13, kw[k]);
        else if (k) cap((char)k, x, y, 13, kw[k]);
        else icon(UI_STICK26, x, y - 13, WHITE);
        text(WHAT[k], x + kw[k] + 5, y - 4, 1, LEFT, false, WHITE);
        if (k) icon(k == 1 ? UI_UP14 : UI_DOWN14, x + kw[k] + 7 + text_w(WHAT[k], 1), y - 7, k == 1 ? CYAN : YELLOW);
    }
    return true;
}
static void pc_status(const Game *g) {
    static const char *const NAME[4] = { "", "JET", "MAGNET", "TURBO X3" };
    char s[48];
    const int W = view_w;
    pc_glass(-8, 10, 148, 58);
    snprintf(s, sizeof s, "%07d", g->score); text(s, 12, 16, 3, LEFT, true, WHITE);
    word_tiles(12, 46, 1, g->won || g->word_done ? LETTERS_LEN : g->letters, false);
    wrench_icon(98, 45, 1, POWER_RGB[PW_WRENCH]);
    snprintf(s, sizeof s, "X%d", garage.wrenches + g->won - g->banked_won); text(s, 115, 48, 1, LEFT, false, WHITE);
    pc_glass(W - 122, 10, 130, 58);
    snprintf(s, sizeof s, "%d", g->coins); text(s, W - 14, 16, 3, RIGHT, true, YELLOW);
    coin_icon(W - 14 - width(s, 3, true) - 20, 20);
    snprintf(s, sizeof s, "BEST %d", g->best); text(s, W - 14, 48, 1, RIGHT, false, PINK);
    if (g->state == ST_DEAD) return;
    float left[4] = { 0, g->jet / JET_TIME, g->magnet / MAGNET_TIME, g->turbo / TURBO_TIME };
    int y = 74;
    for (int k = 1; k < 4; k++) {
        if (left[k] <= 0) continue;
        pc_glass(-8, y, 148, 23);
        icon(k == 1 ? UI_JET12 : k == 2 ? UI_MAGNET12 : UI_BOLT12, 12, y + 6, POWER_RGB[k]);
        text(NAME[k], 30, y + 4, 1, LEFT, false, WHITE);
        rounded(30, y + 15, 98, 4, 2, INK, 255); rounded(30, y + 15, (int)(98 * left[k]), 4, 2, POWER_RGB[k], 255);
        y += 27;
    }
    if (g->life) { pc_glass(W - 122, 74, 130, 18); text("EXTRA LIFE", W - 14, 79, 1, RIGHT, false, POWER_RGB[PW_SAVED]); }
}
static void pc_result(const Game *g) {
    const int W = view_w, w = 360, x = (W - w) / 2, y = 62;
    bool crash = g->end == END_CRASH, blink = (int)(g->state_time * 2.5f) & 1;
    int wrenches = g->won + g->milestones, h = g->can_repair ? 238 : 202;
    char s[64];
    rounded(x, y, w, h, 10, INK, 225);
    text(crash ? "CRASHED!" : "BUSTED!", W / 2, y + 16, 5, CENTER, true, crash ? YELLOW : RED);
    snprintf(s, sizeof s, "SCORE %d", g->score); text(s, W / 2, y + 66, 3, CENTER, false, WHITE);
    if (g->new_best) text("NEW BEST!", W / 2, y + 95, 2, CENTER, true, PINK);
    else { snprintf(s, sizeof s, "BEST %d", g->best); text(s, W / 2, y + 95, 2, CENTER, false, CYAN); }
    snprintf(s, sizeof s, "+%d COINS   TOTAL %d", g->coins, garage.coins); text(s, W / 2, y + 120, 1, CENTER, false, YELLOW);
    if (wrenches) snprintf(s, sizeof s, "+%d WRENCH%s THIS RUN!", wrenches, wrenches > 1 ? "ES" : "");
    else snprintf(s, sizeof s, "NEXT WRENCH: %d POINTS", garage_next_milestone() - garage.total);
    text(s, W / 2, y + 136, 1, CENTER, false, wrenches ? POWER_RGB[PW_WRENCH] : CYAN);
    int at = y + 156;
    if (g->can_repair) {
        bool buy = garage.wrenches <= 0; /* a wrench may be bought on the spot, asked twice */
        if (!buy) snprintf(s, sizeof s, K_Y " REPAIR AND GO ON (%d)", garage.wrenches);
        else snprintf(s, sizeof s, g->buy_sure ? K_Y " YES, PAY %d COINS" : K_Y " BUY A WRENCH: %d", WRENCH_PRICE);
        button(x + 40, at, w - 80, 30, s, buy ? g->buy_sure ? PINK : YELLOW : POWER_RGB[PW_WRENCH], INK);
        at += 38;
    }
    if (g->state_time <= 1) return;
    if (!blink) { const char *const again = K_START " DRIVE AGAIN"; glyphs(again, (W - text_w(again, 2)) / 2, at + 2, 2, false, WHITE); }
    const char *const more = K_X " GARAGE     " K_B " MENU";
    glyphs(more, (W - text_w(more, 1)) / 2, at + 28, 1, false, WHITE);
}
static void pc_menu(const Game *g, MenuPage page) { /* the page of the console's lower screen, in the middle */
    origin_x = view_w / 2 - BOT_W / 2; origin_y = page == MP_PAUSE ? 44 : 60;
    rounded(-4, -4, BOT_W + 8, BOT_H + 8, 6, INK, 255);
    build_menu(g, page, "START");
    if (page == MP_PAUSE) { origin_x = view_w / 2 - TOP_W / 2; origin_y = 0; build_paints(306); }
    origin_x = origin_y = 0;
}
static void pc_hud(const Game *g) {
    static const char *const SAY[PW_COUNT] = { "", "JET!", "MAGNET!", "TURBO!", "SAVED!", "", "+1 WRENCH!", "REPAIRED!" };
    pc_begin();
    const int W = view_w;
    MenuPage page = menu_page(g);
    key_y = "R"; key_start = g->state == ST_DEAD ? "ENTER" : "P";
    if (page) {
        rect(0, 0, W, VIEW_H, INK, 140);
        pc_menu(g, page);
        pc_radio(VIEW_H - 12, true);
        return;
    }
    pc_status(g);
    if (g->state != ST_DEAD) pc_dash(g);
    pc_radio(VIEW_H - (pc_help(g) ? 44 : 12), true);
    if (g->state == ST_PLAY) {
        if (g->popup > 0) {
            if (g->popup_type == PW_LETTER) word_tiles(W / 2 - 59, 44, 2, g->letters, g->popup > 1.4f && ((int)(g->popup * 10) & 1));
            else text(SAY[g->popup_type], W / 2, 44, 3, CENTER, true, POWER_RGB[g->popup_type]);
        }
        if (g->police > 0) {
            if ((int)(g->state_time * 6) & 1) text("POLICE!", W / 2, 12, 2, CENTER, true, RED);
            rounded(W / 2 - 61, 31, 122, 6, 3, INK, 255); rounded(W / 2 - 60, 32, (int)(120 * g->police / POLICE_TIME), 4, 2, RED, 255);
        } else if (g->time < 1.6f) text("GO!", W / 2, 90, 5, CENTER, true, YELLOW);
    } else if (g->state == ST_DEAD && g->state_time > 0.7f) pc_result(g);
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
    key_y = "L"; key_start = "ENTER"; key_b = page ? "ESC" : "O";
    if (page) {
        rect(0, 0, W, VIEW_H, INK, 150);
        key_start = "ESC";
        pc_menu(g, page);
        pc_radio(VIEW_H - 12, true);
        return true;
    }
    view_logo = (Rect){ 14, 8, 210, 105, 0, 0, 2048, 2048, 255, 255, 255, 255 };
    pc_glass(W - 142, 10, 150, garage.wrenches > 0 ? 56 : 42);
    snprintf(s, sizeof s, "%d", garage.coins); text(s, W - 14, 17, 2, RIGHT, true, YELLOW); coin_icon(W - 14 - width(s, 2, true) - 18, 17);
    snprintf(s, sizeof s, "BEST SCORE %d", g->best); text(s, W - 14, 38, 1, RIGHT, false, CYAN);
    if (garage.wrenches > 0) { snprintf(s, sizeof s, "WRENCHES %d", garage.wrenches); text(s, W - 14, 52, 1, RIGHT, false, WHITE); }
    icon(UI_SIGN_BY, W - 83, 199, INK); icon(UI_SIGN_BY, W - 84, 198, YELLOW);
    icon(UI_SIGN_ANKI, W - 82, 200, INK); icon(UI_SIGN_ANKI, W - 84, 198, PINK);
    pc_radio(262, false);
    /* the car, its colour, and what the buttons do */
    rect(0, 274, W, 2, PINK, 255); rect(0, 276, W, VIEW_H - 276, INK, 215);
    snprintf(s, sizeof s, "%s %s", c->brand, c->model);
    text(s, 40, 284, 3, LEFT, true, YELLOW);
    text("<", 16, 284, 3, LEFT, false, CYAN); text(">", 52 + width(s, 3, true), 284, 3, LEFT, false, CYAN);
    int l = garage.livery[garage.car];
    if (livery_is_team(l)) glyphs("TEAM COLOURS", 40, 315, 1, false, CYAN);
    else for (int k = 0; k < PAINT_COUNT; k++) {
        int x = 40 + k * 17;
        if (k == garage.paint[garage.car]) rect(x - 2, 311, 17, 17, WHITE, 255);
        rect(x, 313, 13, 13, INK, 255); rect(x + 1, 314, 11, 11, PAINTS[k].c, 255);
    }
    const char *const go = K_START " DRIVE";
    int w = text_w(go, 2) + 44, bx = W - w - 14;
    button(bx, 287, w, 36, "", YELLOW, INK);
    glyphs(go, bx + 22, 298, 2, false, INK);
    const char *const HINT[] = { "< > CAR", "UP DOWN COLOUR", K_Y " LIVERY", K_X " GARAGE AND HINATA", K_B " OPTIONS", K_SELECT " LEAVE", K_L K_R " RADIO" };
    pc_hints(HINT, 7, 342);
    key_b = "ESC";
    pc_ask_quit();
    return true;
}

/* ---- garage, wardrobe and tools: the picture on the left, the panel on the right ---- */
#define PC_SIDE 236
static void pc_buy(const char *s, bool dim, bool sure, int x, int y, int w) { button(x, y, w, 32, s, dim ? PC_OFF : sure ? PINK : YELLOW, dim ? WHITE : INK); }
static void pc_garage(const Game *g) {
    pc_begin();
    const int W = view_w, w = PC_SIDE - 24, x = W - w - 12, y = 48;
    static const char *const TAB[3] = { "CARS", "HINATA", "TOOLS" };
    char s[64];
    int page = garage.wardrobe ? 1 : garage.tools ? 2 : 0;
    GarageNote n = garage_note(g);
    bool sure = n == NOTE_SURE;
    view_shift = -(float)PC_SIDE / (float)W;
    key_y = "L"; key_start = "D";
    rect(0, 0, W, 34, PC_HEAD, 235); rect(0, 34, W, 2, PINK, 255);
    int tx = 14;
    for (int k = 0; k < 3; k++) {
        int tw = text_w(TAB[k], 2) + 22;
        if (k == page) rounded(tx, 5, tw, 24, 6, YELLOW, 255);
        glyphs(TAB[k], tx + 11, 10, 2, false, k == page ? INK : WHITE);
        tx += tw + 6;
    }
    glyphs(K_X, tx + 4, 10, 2, false, WHITE);
    snprintf(s, sizeof s, "%d", garage.coins); text(s, W - 14, 10, 2, RIGHT, true, YELLOW); coin_icon(W - 14 - width(s, 2, true) - 18, 10);
    rounded(x, y, w, 278, 10, INK, 200);
    int price = 0;
    if (page == 0) {
        static const char *const WHAT[3] = { "TURN", "JUMP", "COINS" };
        int id = garage.shown, l = garage.livery[id];
        const Car *c = &CARS[id];
        const int level[3] = { c->turn, c->jump, c->coins };
        bool mine = garage_owns(id);
        price = c->price;
        snprintf(s, sizeof s, "%d/%d", id + 1, CAR_COUNT); text(s, x + w - 12, y + 14, 1, RIGHT, false, CYAN);
        text(c->brand, x + 14, y + 12, 2, LEFT, false, CYAN);
        text(c->model, x + 14, y + 33, width(c->model, 3, true) > w - 28 ? 2 : 3, LEFT, true, WHITE);
        for (int k = 0; k < 3; k++) {
            int at = y + 66 + k * 18;
            letters(WHAT[k], x + 14, at + 12, UF_KEY, k == 2 ? YELLOW : WHITE);
            for (int i = 0; i < 5; i++) rounded(x + 84 + i * 23, at, 20, 13, 3, i < level[k] ? (k == 2 ? YELLOW : k ? PINK : CYAN) : PC_OFF, 255);
        }
        glyphs(livery_is_team(l) ? "TEAM COLOURS" : PAINTS[garage.paint[id]].name, x + 14, y + 127, 1, false, WHITE);
        for (int k = 0; k < PAINT_COUNT; k++) {
            int px = x + 14 + k % 8 * 23, py = y + 142 + k / 8 * 23;
            if (k == garage.paint[id]) rect(px - 2, py - 2, 22, 22, WHITE, 255);
            rect(px, py, 18, 18, INK, 255); rect(px + 1, py + 1, 16, 16, PAINTS[k].c, 255);
        }
        snprintf(s, sizeof s, K_Y " %s", LIVERIES[l].name);
        button(x + 12, y + 192, w - 24, 28, s, l ? PINK : PC_OFF, l ? INK : WHITE);
        if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", price);
        else snprintf(s, sizeof s, !mine ? K_A " YES, BUY IT" : id == garage.car ? "YOUR CAR" : K_A " SELECT");
        pc_buy(s, mine ? id == garage.car : garage.coins < price, sure, x + 12, y + 234, w - 24);
    } else if (page == 1) {
        int o = garage.tried;
        bool mine = garage_has_outfit(o);
        price = OUTFITS[o].price;
        for (int i = 0; i < OUTFIT_COUNT; i++) {
            int at = y + 10 + i * 27;
            bool have = garage_has_outfit(i);
            if (i == o) rounded(x + 8, at, w - 16, 25, 6, WHITE, 255);
            rounded(x + 10, at + 2, w - 20, 21, 4, i == garage.outfit ? PC_OFF : PC_HEAD, 255);
            glyphs(OUTFITS[i].name, x + 18, at + 9, 1, false, WHITE);
            if (have) snprintf(s, sizeof s, i == garage.outfit ? "WEARING IT" : "YOURS"); else snprintf(s, sizeof s, "%d", OUTFITS[i].price);
            glyphs(s, x + w - 18 - text_w(s, 1), at + 9, 1, false, have ? CYAN : garage.coins >= OUTFITS[i].price ? YELLOW : RED);
        }
        if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", price);
        else snprintf(s, sizeof s, !mine ? K_A " YES, BUY IT" : o == garage.outfit ? "WEARING IT" : K_A " WEAR IT");
        pc_buy(s, mine ? o == garage.outfit : garage.coins < price, sure, x + 12, y + 234, w - 24);
    } else {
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
            rounded(at, y + 156, 30, 28, 6, INK, 255); rounded(at + 2, y + 158, 26, 24, 4, have ? YELLOW : PC_OFF, 255);
            glyphs(one, at + (31 - text_w(one, 3)) / 2, y + 160, 3, false, have ? INK : PC_PANEL);
        }
        const char *const FREE = g->word_done ? "WORD DONE, MORE TOMORROW" : "ONE FREE A DAY: FIND THE LETTERS";
        glyphs(FREE, x + (w - text_w(FREE, 1)) / 2, y + 194, 1, false, WHITE);
        snprintf(s, sizeof s, "OR %d POINTS IN ALL", garage_next_milestone()); glyphs(s, x + (w - text_w(s, 1)) / 2, y + 208, 1, false, WHITE);
        snprintf(s, sizeof s, full ? "BOX IS FULL" : sure ? K_A " YES, BUY IT" : K_A " BUY %d", price);
        pc_buy(s, full || garage.coins < price, sure, x + 12, y + 234, w - 24);
    }
    rect(0, VIEW_H - 26, W, 26, INK, 215);
    const char *const CARS_HINT[] = { "< > CAR", "UP DOWN COLOUR", K_Y " LIVERY", K_X " HINATA", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" },
               *const WEAR_HINT[] = { "UP DOWN OUTFIT", K_X " TOOLS", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" }, *const TOOL_HINT[] = { K_X " CARS", K_B " BACK", K_START " DRIVE", K_L K_R " RADIO" };
    pc_hints(page == 0 ? CARS_HINT : page == 1 ? WEAR_HINT : TOOL_HINT, page == 0 ? 7 : page == 1 ? 5 : 4, VIEW_H - 17);
    pc_radio(VIEW_H - 36, false);
    if (n == NOTE_NONE || sure) return;
    snprintf(s, sizeof s, n == NOTE_POOR ? "%d MORE COINS NEEDED" : n == NOTE_BOUGHT ? "IT IS YOURS!" : "BUY IT FIRST", price - garage.coins);
    int nw = text_w(s, 2) + 32, nx = (W - PC_SIDE - nw) / 2;
    rounded(nx, 48, nw, 28, 8, INK, 215);
    text(s, nx + 16, 55, 2, LEFT, false, n == NOTE_BOUGHT ? CYAN : RED);
}
