#include "garage.h"
#include <stdio.h>
#include <string.h>

Garage garage = { .owned = 1 };
#define COINS_MAX 9999999

/* ---- save file: one word and its values per line; unknown lines are skipped. It is written under another name
 * first, so that a flat battery cannot lose the cars. ---- */
static int car_of(const char *key) {
    for (int i = 0; i < CAR_COUNT; i++) if (!strcmp(CARS[i].key, key)) return i;
    return -1;
}
static void reset(void) {
    memset(&garage, 0, sizeof garage);
    garage.owned = 1;
    for (int i = 0; i < CAR_COUNT; i++) garage.paint[i] = CARS[i].paint;
}
static bool read_file(const char *path) {
    char line[96], key[32];
    bool complete = false;
    int a, b, c;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    reset();
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "coins %d", &a) == 1) garage.coins = a < 0 ? 0 : a > COINS_MAX ? COINS_MAX : a;
        else if (sscanf(line, "drive %31s", key) == 1) { if ((a = car_of(key)) >= 0) garage.car = a; }
        else if (sscanf(line, "car %31s %d %d %d", key, &a, &b, &c) == 4) {
            int i = car_of(key);
            if (i < 0) continue;
            if (a) garage.owned |= 1u << i;
            if (b >= 0 && b < PAINT_COUNT) garage.paint[i] = (u8)b;
            if (c >= 0 && c < LIVERY_COUNT) garage.livery[i] = (u8)c;
        } else if (!strncmp(line, "end", 3)) complete = true;
    }
    fclose(f);
    if (!garage_owns(garage.car)) garage.car = 0;
    garage.shown = garage.car;
    return complete;
}
void garage_load(const char *dir, int legacy_paint) {
    char p[300];
    snprintf(p, sizeof p, "%s/garage.txt", dir);
    if (read_file(p)) return;
    snprintf(p, sizeof p, "%s/garage.new", dir);
    if (read_file(p)) return;
    reset();
    if (legacy_paint >= 0 && legacy_paint < PAINT_COUNT) garage.paint[0] = (u8)legacy_paint;
}
bool garage_save(const char *dir) {
    char p[300], q[300];
    snprintf(p, sizeof p, "%s/garage.txt", dir);
    snprintf(q, sizeof q, "%s/garage.new", dir);
    FILE *f = fopen(q, "w");
    if (!f) return false;
    fprintf(f, "coins %d\ndrive %s\n", garage.coins, CARS[garage.car].key);
    for (int i = 0; i < CAR_COUNT; i++) fprintf(f, "car %s %d %d %d\n", CARS[i].key, garage_owns(i), garage.paint[i], garage.livery[i]);
    fprintf(f, "end\n");
    bool ok = !ferror(f);
    ok = !fclose(f) && ok;
    if (!ok) return false;
    remove(p); /* the SD card does not rename over an existing file */
    return !rename(q, p);
}

/* ---- rules ---- */
bool garage_bank(Game *g) {
    if (g->demo || g->banked) return false;
    g->banked = true;
    garage.coins += g->coins;
    if (garage.coins > COINS_MAX) garage.coins = COINS_MAX;
    return g->coins > 0;
}
static void note(const Game *g, GarageNote n, float seconds) { garage.note = n; garage.note_until = g->state_time + seconds; }
GarageNote garage_note(const Game *g) { return g->state_time < garage.note_until ? garage.note : NOTE_NONE; }
static void show(const Game *g, int car) { garage.shown = car; garage.shown_at = g->state_time; garage.note = NOTE_NONE; }

static bool may_open(const Game *g) { return g->state == ST_TITLE || (g->state == ST_DEAD && g->state_time > 1); }
bool garage_open(Game *g) {
    if (!may_open(g)) return false;
    garage_bank(g);
    g->state = ST_GARAGE;
    g->state_time = 0;
    show(g, garage.car);
    return true;
}
int garage_act(Game *g, int action) {
    int c = garage.shown;
    if (g->state != ST_GARAGE) return 0;
    if (action != GA_NONE && action != GA_OK && garage.note == NOTE_SURE) garage.note = NOTE_NONE; /* no accidental purchase */
    switch (action) {
    case GA_NONE: return 0;
    case GA_LEFT: show(g, (c + CAR_COUNT - 1) % CAR_COUNT); g->ui_events |= EV_FLAT; return 0;
    case GA_RIGHT: show(g, (c + 1) % CAR_COUNT); g->ui_events |= EV_FLAT; return 0;
    case GA_PAINT_PREV: garage.paint[c] = (u8)((garage.paint[c] + PAINT_COUNT - 1) % PAINT_COUNT); return GR_REPAINT;
    case GA_PAINT_NEXT: garage.paint[c] = (u8)((garage.paint[c] + 1) % PAINT_COUNT); return GR_REPAINT;
    case GA_LIVERY: garage.livery[c] = (u8)((garage.livery[c] + 1) % LIVERY_COUNT); g->ui_events |= EV_FLAT; return 0; /* the platform sees it by itself */
    case GA_OK:
        if (garage_owns(c)) {
            garage.car = g->car = c;
            g->ui_events |= EV_COIN;
            return GR_SAVE;
        }
        if (garage.coins < CARS[c].price) { note(g, NOTE_POOR, 2.5f); g->ui_events |= EV_POWER_END; return 0; }
        if (garage_note(g) != NOTE_SURE) { note(g, NOTE_SURE, 6); g->ui_events |= EV_FLAT; return 0; }
        garage.coins -= CARS[c].price;
        garage.owned |= 1u << c;
        garage.car = g->car = c;
        note(g, NOTE_BOUGHT, 2.5f);
        g->ui_events |= EV_POWER;
        return GR_SAVE;
    case GA_DRIVE:
        if (!garage_owns(c)) { note(g, NOTE_LOCKED, 2.5f); g->ui_events |= EV_POWER_END; return 0; }
        garage.car = g->car = c;
        game_start(g, rng_next(&g->rng), false);
        return GR_SAVE;
    case GA_BACK:
        g->car = garage.car;
        game_start(g, rng_next(&g->rng), true);
        return GR_SAVE;
    default:
        if (action - GA_PAINT < PAINT_COUNT) { garage.paint[c] = (u8)(action - GA_PAINT); return GR_REPAINT; }
        return 0;
    }
}
int garage_paint_step(const Game *g, int dir) {
    if (g->state != ST_TITLE && g->state != ST_PAUSE) return 0;
    u8 *p = &garage.paint[garage.car];
    *p = (u8)((*p + (dir > 0 ? 1 : PAINT_COUNT - 1)) % PAINT_COUNT);
    return GR_REPAINT | GR_SAVE;
}

static bool in(int x, int y, int x0, int y0, int w, int h) { return x >= x0 && x < x0 + w && y >= y0 && y < y0 + h; }
int garage_touch(int x, int y) {
    if (in(x, y, 0, GB_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_LEFT;
    if (in(x, y, 320 - GB_ARROW_W, GB_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_RIGHT;
    if (in(x, y, GB_PAINT_X, GB_PAINT_Y - 3, GB_PAINT_STEP * PAINT_COUNT, GB_PAINT_SIZE + 6)) return GA_PAINT + (x - GB_PAINT_X) / GB_PAINT_STEP;
    if (in(x, y, GB_LIVERY_X, GB_LIVERY_Y, GB_LIVERY_W, GB_LIVERY_H)) return GA_LIVERY;
    if (in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H)) return GA_OK;
    if (in(x, y, GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H)) return GA_BACK;
    return GA_NONE;
}
bool garage_touch_open(const Game *g, int x, int y) { return may_open(g) && in(x, y, GB_OPEN_X, GB_OPEN_Y, GB_OPEN_W, GB_OPEN_H); }
