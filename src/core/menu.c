#include "menu.h"
#include "daily.h"
#include "stamps.h"

Menu menu;

MenuPage menu_page(const Game *g) {
    if (g->state == ST_PAUSE) return menu.page ? menu.page : MP_PAUSE; /* the game has just been paused */
    return g->state == ST_TITLE ? menu.page : MP_NONE;
}
static void go(MenuPage page, int row) { menu = (Menu){ page, row, false }; }

/* The run is given up: its score, coins and letters count all the same. */
static int leave(Game *g, bool again) {
    game_record(g);
    garage_bank(g);
    garage_daily(g);
    go(MP_NONE, 0);
    game_start(g, rng_next(&g->rng), !again);
    return GR_SAVE;
}
static int pause_act(Game *g, int a) {
    if (a >= MA_ROW && a < MA_ROW + PR_COUNT) {
        if (menu.row != a - MA_ROW) menu.sure = false;
        menu.row = a - MA_ROW;
        a = MA_OK;
    }
    switch (a) {
    case MA_UP: case MA_DOWN:
        menu.row = (menu.row + (a == MA_DOWN ? 1 : PR_COUNT - 1)) % PR_COUNT;
        menu.sure = false;
        g->ui_events |= EV_FLAT;
        return 0;
    case MA_BACK:
        if (menu.sure) { menu.sure = false; return 0; }
        /* fall through */
    case MA_START: go(MP_NONE, 0); game_resume(g); return 0;
    case MA_OK:
        if (menu.row == PR_RESUME) { go(MP_NONE, 0); game_resume(g); return 0; }
        if (menu.row == PR_OPTIONS) { go(MP_OPTIONS, 0); g->ui_events |= EV_FLAT; return 0; }
        if (!menu.sure) { menu.sure = true; g->ui_events |= EV_FLAT; return 0; }
        return leave(g, menu.row == PR_RESTART);
    default: return 0;
    }
}
static int options_act(Game *g, int a) {
    if (a >= MA_LEVEL && a < MA_LEVEL + 10 * VOL_COUNT) {
        int row = (a - MA_LEVEL) / 10, level = (a - MA_LEVEL) % 10;
        menu.row = row;
        garage.volume[row] = (u8)(level == garage.volume[row] ? level - 1 : level); /* the last lit block goes out: down to silence */
        g->ui_events |= EV_COIN;
        return GR_SAVE;
    }
    if (a == MA_ROW + OR_CREDITS) { menu.row = OR_CREDITS; a = MA_OK; }
    switch (a) {
    case MA_UP: case MA_DOWN:
        menu.row = (menu.row + (a == MA_DOWN ? 1 : OR_COUNT - 1)) % OR_COUNT;
        g->ui_events |= EV_FLAT;
        return 0;
    case MA_LEFT: case MA_RIGHT: {
        if (menu.row >= VOL_COUNT) return 0;
        int v = garage.volume[menu.row] + (a == MA_RIGHT ? 1 : -1);
        if (v < 0 || v > VOL_MAX) return 0;
        garage.volume[menu.row] = (u8)v;
        g->ui_events |= EV_COIN; /* heard at the new volume */
        return GR_SAVE;
    }
    case MA_OK:
        if (menu.row == OR_CREDITS) { go(MP_CREDITS, 0); g->ui_events |= EV_FLAT; }
        return 0;
    case MA_BACK: case MA_START:
        if (g->state == ST_PAUSE) go(MP_PAUSE, PR_OPTIONS); else go(MP_NONE, 0);
        g->ui_events |= EV_FLAT;
        return 0;
    default: return 0;
    }
}
static int credits_act(Game *g, int a) {
    if (a == MA_NONE) return 0;
    if (a == MA_BACK || a == MA_START) go(MP_OPTIONS, OR_CREDITS);
    else menu.row = (menu.row + (a == MA_LEFT || a == MA_UP ? CREDIT_PAGES - 1 : 1)) % CREDIT_PAGES;
    g->ui_events |= EV_FLAT;
    return 0;
}
static void turn_page(int a) { /* TODAY, MISSIONS, STAMP BOOK, and round again; the key of the challenge closes the last one */
    static const u8 ROUND[3] = { MP_DAILY, MP_MISSIONS, MP_STAMPS };
    int at = menu.page == MP_DAILY ? 0 : menu.page == MP_MISSIONS ? 1 : 2;
    if (a == MA_DAILY && at == 2) { go(MP_NONE, 0); return; }
    at = (at + (a == MA_LEFT ? 2 : 1)) % 3;
    if (at == 0 && !daily.day) at = a == MA_LEFT ? 2 : 1; /* no calendar, no challenge */
    go((MenuPage)ROUND[at], 0);
}
static int daily_act(Game *g, int a) { /* the challenge and the missions; the stamp book has its own cursor */
    if (a == MA_NEXT || a == MA_DAILY || a == MA_LEFT || a == MA_RIGHT) { turn_page(a); g->ui_events |= EV_FLAT; }
    else if (a == MA_BACK || a == MA_MISSIONS || a == MA_STAMPS) { go(MP_NONE, 0); g->ui_events |= EV_FLAT; }
    else if (a == MA_OK || a == MA_START) { go(MP_NONE, 0); game_start(g, rng_next(&g->rng), false); }
    return 0;
}
static int stamps_act(Game *g, int a) {
    int row = menu.row;
    if (a == MA_NEXT || a == MA_DAILY || (a == MA_LEFT && row == 0)) { turn_page(a); g->ui_events |= EV_FLAT; return 0; }
    if (a == MA_BACK || a == MA_MISSIONS || a == MA_STAMPS) { go(MP_NONE, 0); g->ui_events |= EV_FLAT; return 0; }
    if (a == MA_OK || a == MA_START) { go(MP_NONE, 0); game_start(g, rng_next(&g->rng), false); return 0; }
    if (a >= MA_ROW && a < MA_ROW + PL_COUNT) row = a - MA_ROW;
    else if (a == MA_LEFT || a == MA_RIGHT) row += a == MA_RIGHT ? 1 : PL_COUNT - 1;
    else if (a == MA_UP || a == MA_DOWN) row += a == MA_DOWN ? MB_BOOK_COLS : PL_COUNT - MB_BOOK_COLS;
    if (row != menu.row) { menu.row = row % PL_COUNT; g->ui_events |= EV_FLAT; }
    return 0;
}
int menu_act(Game *g, int a, bool *used) {
    MenuPage page = menu_page(g);
    *used = page != MP_NONE;
    if (!page) {
        go(MP_NONE, 0);
        if (a != MA_BACK && !((a == MA_MISSIONS || a == MA_STAMPS || (a == MA_DAILY && daily.day)) && g->state == ST_TITLE)) return 0;
        if (g->state == ST_TITLE) go(a == MA_DAILY ? MP_DAILY : a == MA_MISSIONS ? MP_MISSIONS : a == MA_STAMPS ? MP_STAMPS : MP_OPTIONS, 0);
        else if (g->state == ST_DEAD && g->state_time > 1) { garage_bank(g); game_start(g, rng_next(&g->rng), true); *used = true; return GR_SAVE; }
        else return 0;
        g->ui_events |= EV_FLAT;
        *used = true;
        return 0;
    }
    menu.page = page;
    return page == MP_PAUSE ? pause_act(g, a) : page == MP_OPTIONS ? options_act(g, a) : page == MP_DAILY || page == MP_MISSIONS ? daily_act(g, a) : page == MP_STAMPS ? stamps_act(g, a) : credits_act(g, a);
}

static bool in(int x, int y, int x0, int y0, int w, int h) { return x >= x0 && x < x0 + w && y >= y0 && y < y0 + h; }
int menu_touch(const Game *g, int x, int y) {
    MenuPage page = menu_page(g);
    if (!page) {
        if (g->state == ST_TITLE && in(x, y, 0, MB_DAILY_Y - 2, 320, MB_DAILY_H + 4)) return MA_DAILY;
        if (g->state == ST_TITLE && in(x, y, MB_STAMPS_X, MB_OPTIONS_Y - 6, MB_STAMPS_W, MB_OPTIONS_H + 10)) return MA_STAMPS;
        if (g->state == ST_TITLE && in(x, y, 320 - MB_MISSIONS_W, MB_OPTIONS_Y - 6, MB_MISSIONS_W, MB_OPTIONS_H + 10)) return MA_MISSIONS;
        if (g->state == ST_TITLE) return in(x, y, MB_OPTIONS_X, MB_OPTIONS_Y - 6, MB_OPTIONS_W, MB_OPTIONS_H + 10) ? MA_BACK : MA_NONE;
        return g->state == ST_DEAD && in(x, y, MB_MENU_X, GB_OPEN_Y, MB_MENU_W, GB_OPEN_H) ? MA_BACK : MA_NONE;
    }
    if (page != MP_PAUSE && in(x, y, GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H)) return MA_BACK;
    if (page == MP_DAILY || page == MP_MISSIONS || page == MP_STAMPS) {
        int col = (x - MB_BOOK_X) / MB_BOOK_STEP, line = (y - MB_BOOK_Y) / MB_BOOK_ROW;
        if (in(x, y, MB_TAB_X, 0, 320 - MB_TAB_X, 28)) return MA_NEXT;
        if (in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H)) return MA_OK;
        return page == MP_STAMPS && x >= MB_BOOK_X && y >= MB_BOOK_Y && col < MB_BOOK_COLS && line < PL_COUNT / MB_BOOK_COLS ? MA_ROW + line * MB_BOOK_COLS + col : MA_NONE;
    }
    if (page == MP_CREDITS) return in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H) ? MA_RIGHT : MA_NONE;
    int row = (y - MB_ROW_Y) / MB_ROW_STEP;
    if (y < MB_ROW_Y || row > 3 || (y - MB_ROW_Y) % MB_ROW_STEP >= MB_ROW_H) return MA_NONE;
    if (page == MP_OPTIONS && row < VOL_COUNT) {
        int level = (x - MB_LEVEL_X) / MB_LEVEL_STEP;
        return x >= MB_LEVEL_X && level < VOL_MAX ? MA_LEVEL + 10 * row + level + 1 : MA_NONE;
    }
    return x >= MB_ROW_X && x < MB_ROW_X + MB_ROW_W ? MA_ROW + row : MA_NONE;
}

Intro intro;
bool intro_step(const Game *g, float dt, int press) {
    if (!intro.on) return false;
    intro.clock += dt;
    if (intro.since < 10) intro.since += dt;
    if (g->state != ST_TITLE) { /* the opening is for the start of the game only */
        intro.t = INTRO_END; intro.idle = 0; intro.road = false; intro.since = 10;
        return false;
    }
    if (intro.t < INTRO_END) {
        intro.t = press == IN_BUTTON ? INTRO_END : fminf(INTRO_END, intro.t + dt);
        intro.idle = 0; intro.since = 10;
        return press == IN_BUTTON;
    }
    if (intro.road) {
        if (press != IN_BUTTON) return false;
        intro.road = false; intro.since = intro.idle = 0;
        return true;
    }
    intro.idle = press || menu_page(g) ? 0 : intro.idle + dt;
    if (intro.idle >= INTRO_IDLE) { intro.road = true; intro.since = 0; }
    return false;
}
