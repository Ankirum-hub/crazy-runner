#include "garage.h"
#include "daily.h"
#include "stamps.h"
#include "career.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define SHAKEN_MAX 99999
Garage garage = { .owned = 1, .clothes = 1, .parts = { 1, 1, 1, 1 }, .volume = { VOL_MAX, VOL_MAX, VOL_MAX } };
#define TOTAL_MAX 2000000000

/* ---- save file: one word and its values per line; unknown lines are skipped. It is written under another name
 * first, so that a flat battery cannot lose the cars. ---- */
static int car_of(const char *key) {
    for (int i = 0; i < CAR_COUNT; i++) if (!strcmp(CARS[i].key, key)) return i;
    return -1;
}
static int outfit_of(const char *key) {
    for (int i = 0; i < OUTFIT_COUNT; i++) if (!strcmp(OUTFITS[i].key, key)) return i;
    return -1;
}
#ifdef CR_DEV
/* The version for testing starts with coins for everything that is sold (cars, outfits), plenty of wrenches, and with everything that
 * is won by playing: the challenge cars, the stamps, the tuning, capsules; the secret card and its outfit: garage_has_outfit. */
static void start_dev(void) {
    garage.coins = COINS_DEV;
    garage.wrenches = WRENCHES_DEV;
    garage.capsules = CAPSULES_DEV;
    for (int i = 0; i < CAR_COUNT; i++) if (CARS[i].win) garage.owned |= 1u << i;
    for (int k = 0; k < PART_KINDS; k++) garage.parts[k] = (u8)((1 << part_count(k)) - 1);
    for (int i = 0; i < PL_COUNT; i++) stamps_give(i);
    garage.shaken = 50;
    garage.rival_places = 1u << RIVAL_HOME;
}
void garage_forget(const char *dir) {
    static const char *const NAME[] = { "garage.txt", "garage.new", "best.txt" };
    char p[300];
    for (int i = 0; i < 3; i++) { snprintf(p, sizeof p, "%s/%s", dir, NAME[i]); remove(p); }
}
#endif
static void reset(void) {
    memset(&garage, 0, sizeof garage);
    daily_reset();
    stamps_reset();
    career_reset();
    garage.owned = garage.clothes = 1;
    for (int k = 0; k < PART_KINDS; k++) garage.parts[k] = 1;
    for (int i = 0; i < VOL_COUNT; i++) garage.volume[i] = VOL_MAX;
    for (int i = 0; i < CAR_COUNT; i++) garage.paint[i] = CARS[i].paint;
#ifdef CR_DEV
    start_dev();
#endif
}
static bool read_file(const char *path) {
    char line[96], key[32], part[3][16];
    bool complete = false;
    int a, b, c;
    unsigned places;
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
            garage.paint[i] = (u8)paint_of(i, b);
            if (c >= 0 && c < LIVERY_COUNT) garage.livery[i] = (u8)c;
        } else if (sscanf(line, "wear %31s", key) == 1) { if ((a = outfit_of(key)) >= 0) garage.outfit = a; }
        else if (sscanf(line, "outfit %31s", key) == 1) { if ((a = outfit_of(key)) >= 0 && a < OUTFITS_SOLD) garage.clothes |= 1u << a; }
        else if (sscanf(line, "part %31s %15s", key, part[0]) == 2) {
            for (int k = 0; k < PART_KINDS; k++) if (!strcmp(key, PART_KIND_NAME[k]) && (a = part_find(k, part[0])) >= 0) garage.parts[k] |= (u8)(1 << a);
        } else if (sscanf(line, "fit %31s %15s %15s %15s", key, part[0], part[1], part[2]) == 4) {
            int i = car_of(key);
            for (int k = 0; k < PART_CHARM && i >= 0; k++) if ((a = part_find(k, part[k])) >= 0) garage.fit[i][k] = (u8)a;
        } else if (sscanf(line, "charm %31s", key) == 1) { if ((a = part_find(PART_CHARM, key)) >= 0) garage.charm = (u8)a; }
        else if (sscanf(line, "wrenches %d", &a) == 1) garage.wrenches = a < 0 ? 0 : a > WRENCH_MAX ? WRENCH_MAX : a;
        else if (sscanf(line, "letters %d", &a) == 1) garage.letters = a < 0 || a >= LETTERS_LEN ? 0 : a;
        else if (sscanf(line, "word %d", &a) == 1) garage.word_day = a;
        else if (sscanf(line, "shaken %d", &a) == 1) garage.shaken = a < 0 ? 0 : a > SHAKEN_MAX ? SHAKEN_MAX : a;
        else if (sscanf(line, "total %d", &a) == 1) garage.total = a < 0 ? 0 : a > TOTAL_MAX ? TOTAL_MAX : a;
        else if (sscanf(line, "volume %d %d %d", &a, &b, &c) == 3) {
            int v[VOL_COUNT] = { a, b, c };
            for (int i = 0; i < VOL_COUNT; i++) if (v[i] >= 0 && v[i] <= VOL_MAX) garage.volume[i] = (u8)v[i];
        }
        else if (sscanf(line, "rivals %d %d %u", &a, &b, &places) == 3) { garage.rivals = a < 0 ? 0 : a; garage.bosses = b < 0 ? 0 : b; garage.rival_places = places; }
        else if (sscanf(line, "capsules %d %d %d", &a, &b, &c) == 3) {
            garage.capsules = a < 0 ? 0 : a > CAPSULE_MAX ? CAPSULE_MAX : a;
            garage.capsules_won = b < 0 ? 0 : b;
            garage.capsule_coins = c < 0 ? 0 : c > COINS_MAX ? COINS_MAX : c;
        }
#ifdef CR_TURBO_KEY
        else if (sscanf(line, "turbokey %d", &a) == 1) garage.turbo_known = a == 1;
#endif
        else if (daily_read(line) || stamps_read(line) || career_read(line)) continue;
        else if (!strncmp(line, "end", 3)) complete = true;
    }
    fclose(f);
    if (!garage_owns(garage.car)) garage.car = 0;
    garage.shown = garage.car;
    if (!garage_has_outfit(garage.outfit)) garage.outfit = 0;
    garage.tried = garage.outfit;
    for (int i = 0; i < CAR_COUNT; i++) for (int k = 0; k < PART_CHARM; k++) if (!garage_has_part(k, garage.fit[i][k])) garage.fit[i][k] = 0;
    if (!garage_has_part(PART_CHARM, garage.charm)) garage.charm = 0;
    return complete;
}
void garage_load(const char *dir, int legacy_paint) {
    char p[300];
    snprintf(p, sizeof p, "%s/garage.txt", dir);
    if (read_file(p)) return;
    snprintf(p, sizeof p, "%s/garage.new", dir);
    if (read_file(p)) return;
    reset();
    if (legacy_paint >= 0) garage.paint[0] = (u8)paint_of(0, legacy_paint);
}
bool garage_save(const char *dir) {
    char p[300], q[300];
    snprintf(p, sizeof p, "%s/garage.txt", dir);
    snprintf(q, sizeof q, "%s/garage.new", dir);
    FILE *f = fopen(q, "w");
    if (!f) return false;
    fprintf(f, "coins %d\ndrive %s\n", garage.coins, CARS[garage.car].key);
    for (int i = 0; i < CAR_COUNT; i++) fprintf(f, "car %s %d %d %d\n", CARS[i].key, garage_owns(i), garage.paint[i], garage.livery[i]);
    fprintf(f, "wear %s\n", OUTFITS[garage.outfit].key); /* versions without a wardrobe skip these lines */
    for (int i = 0; i < OUTFITS_SOLD; i++) if (garage_has_outfit(i)) fprintf(f, "outfit %s\n", OUTFITS[i].key);
    for (int k = 0; k < PART_KINDS; k++) for (int i = 1; i < part_count(k); i++) if (garage_has_part(k, i)) fprintf(f, "part %s %s\n", PART_KIND_NAME[k], PARTS[k][i].key);
    for (int i = 0; i < CAR_COUNT; i++) {
        const u8 *n = garage.fit[i];
        if (n[0] || n[1] || n[2]) fprintf(f, "fit %s %s %s %s\n", CARS[i].key, PARTS[PART_RIMS][n[0]].key, PARTS[PART_WING][n[1]].key, PARTS[PART_NEON][n[2]].key);
    }
    fprintf(f, "charm %s\n", PARTS[PART_CHARM][garage.charm].key);
    fprintf(f, "wrenches %d\nletters %d\nword %d\ntotal %d\n", garage.wrenches, garage.letters, garage.word_day, garage.total);
    fprintf(f, "shaken %d\n", garage.shaken);
    fprintf(f, "volume %d %d %d\n", garage.volume[VOL_RADIO], garage.volume[VOL_FX], garage.volume[VOL_VOICE]);
    fprintf(f, "rivals %d %d %u\n", garage.rivals, garage.bosses, (unsigned)garage.rival_places); /* PlaceId: new places go at the end */
    fprintf(f, "capsules %d %d %d\n", garage.capsules, garage.capsules_won, garage.capsule_coins);
#ifdef CR_TURBO_KEY
    if (garage.turbo_known) fprintf(f, "turbokey 1\n");
#endif
    daily_write(f);
    stamps_write(f);
    career_write(f);
    fprintf(f, "end\n");
    bool ok = !ferror(f);
    ok = !fclose(f) && ok;
    if (!ok) return false;
    remove(p); /* the SD card does not rename over an existing file */
    return !rename(q, p);
}

/* ---- rules ---- */
bool garage_add_wrench(int n) {
    if (garage.wrenches + n > WRENCH_MAX) return false;
    garage.wrenches += n;
    return true;
}
#define MILESTONE 300000 /* points of all runs together for one wrench, chosen by Sacha: the score now grows with the speed */
int garage_milestone(int k) { return k < TOTAL_MAX / MILESTONE ? (k + 1) * MILESTONE : TOTAL_MAX; }
int garage_next_milestone(void) {
    int k = 0;
    while (k < 40000 && garage_milestone(k) <= garage.total) k++;
    return garage_milestone(k);
}
int garage_test_day;
static int today(void) {
    if (garage_test_day) return garage_test_day;
    time_t now = time(NULL);
    const struct tm *t = localtime(&now);
    return t ? (t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday : 1;
}
void garage_daily(Game *g) {
    garage.run_day = today();
    g->charm = garage.charm;
    daily_open(g, garage.run_day);
    g->word_done = garage.word_day == garage.run_day; /* another day, even an earlier one if the clock was wrong: letters again */
}
/* ---- challenge cars ---- */
int garage_test_feat[4];
int garage_feat(int win, int *need) {
    static const int NEED[4] = { 0, 1, 24, 50 };
    int have = win == WIN_RIVAL ? garage_beat_rival(RIVAL_HOME) : win == WIN_POLICE ? garage_shaken() : win == WIN_STAMPS ? stamps_count() : 0;
    if (garage_test_feat[win]) have = garage_test_feat[win];
    *need = NEED[win];
    return have < 0 ? 0 : have > NEED[win] ? NEED[win] : have;
}
void garage_feat_text(int win, char *s, size_t n) {
    static const char *const TEXT[4] = { "", "BEAT THE HARUNA RIVAL", "COLLECT ALL 24 STAMPS", "SHAKE OFF 50 PATROLS" };
    snprintf(s, n, "%s", TEXT[win]);
}
int garage_fresh(void) {
    for (int c = 0; c < CAR_COUNT; c++) if (garage.fresh >> c & 1) return c;
    return -1;
}
static bool win_cars(void) { /* true = one more, save */
    bool more = false;
    for (int c = 0; c < CAR_COUNT; c++) {
        int need;
        if (!garage_mystery(c) || garage_feat(CARS[c].win, &need) < need) continue;
        garage.owned |= 1u << c;
        garage.fresh |= 1u << c;
        more = true;
    }
    return more;
}
static void earn_capsules(int coins);
bool garage_bank(Game *g) {
    if (g->demo) return false;
    int coins = g->coins - g->banked, points = g->score - g->banked_score, won = g->won - g->banked_won;
    int rivals = g->rivals - g->banked_rivals, bosses = g->bosses - g->banked_bosses;
    bool more = coins > 0 || points > 0 || won > 0 || rivals > 0 || bosses > 0 || g->shaken > g->banked_shaken || garage.letters != g->letters;
    if (more) {
        g->banked = g->coins; g->banked_score = g->score; g->banked_won = g->won;
        g->banked_rivals = g->rivals; g->banked_bosses = g->bosses;
        garage.rivals += rivals; garage.bosses += bosses; garage.rival_places |= g->rival_places;
        garage.coins += coins;
        if (garage.coins > COINS_MAX) garage.coins = COINS_MAX;
        earn_capsules(coins);
        garage.shaken += g->shaken - g->banked_shaken; g->banked_shaken = g->shaken;
        if (garage.shaken > SHAKEN_MAX) garage.shaken = SHAKEN_MAX;
        garage.letters = g->letters;
        garage_add_wrench(won);
        if (won > 0) garage.word_day = garage.run_day ? garage.run_day : today(); /* a run past midnight counts for the day it started */
        while (points > 0) { /* a long run can pass several milestones */
            int next = garage_next_milestone(), step = next - garage.total;
            if (step <= 0 || step > points) { garage.total = garage.total > TOTAL_MAX - points ? TOTAL_MAX : garage.total + points; break; }
            garage.total = next;
            points -= step;
            if (garage_add_wrench(1)) g->milestones++;
        }
    }
#ifdef CR_TURBO_KEY
    if (g->launched && !garage.turbo_known) more = garage.turbo_known = true;
#endif
    more |= daily_bank(g);
    more |= stamps_bank();
    more |= career_bank();
    more |= win_cars();
    g->can_repair = g->state == ST_DEAD && g->end == END_CRASH && (garage.wrenches > 0 || garage.coins >= garage_crash_price(g));
    return more;
}
int garage_crash_price(const Game *g) { return WRENCH_PRICE << (g->bought < 8 ? g->bought : 8); }
int garage_goal(void) {
    int best = -1;
    for (int c = 0; c < CAR_COUNT; c++)
        if (!garage_owns(c) && CARS[c].price > garage.coins && (best < 0 || car_place(c) < car_place(best))) best = c;
    return best;
}
bool garage_repair(Game *g) {
    if (!g->can_repair || g->state != ST_DEAD || g->state_time < 0.7f) return false;
    if (garage.wrenches > 0) garage.wrenches--;
    else { /* buys one and uses it at once; asked twice, as in the shop */
        int price = garage_crash_price(g);
        if (garage.coins < price) return false;
        if (!g->buy_sure) { g->buy_sure = true; g->ui_events |= EV_FLAT; return false; }
        garage.coins -= price;
        g->bought++;
    }
    game_repair(g);
    return true;
}
int garage_part(int kind, int car) {
    if (garage.tuning && (kind == PART_CHARM || car == garage.car)) return garage.trying[kind];
    return kind == PART_CHARM ? garage.charm : garage.fit[car][kind];
}
const u8 GARAGE_AT[GARAGE_LEVELS] = { 1, 3, 6, 10, 15, 20 };
int garage_cars(void) { int n = 0; for (int i = 0; i < CAR_COUNT; i++) n += garage_owns(i); return n; }
int garage_level(void) {
    int n = garage_cars(), l = 1;
    while (l < GARAGE_LEVELS && n >= GARAGE_AT[l]) l++;
    return l;
}
#define PRIZE(i) const int kind = (i) < RIMS_COUNT - 1 ? PART_RIMS : PART_CHARM, n = (i) < RIMS_COUNT - 1 ? (i) + 1 : (i) - RIMS_COUNT + 2
int garage_prize_count(void) { return RIMS_COUNT - 1 + CHARM_COUNT - 1; }
bool garage_prize_owned(int i) { PRIZE(i); return garage_has_part(kind, n); }
void garage_prize_give(int i) { PRIZE(i); garage.parts[kind] |= (u8)(1 << n); }
const char *garage_prize_name(int i) { PRIZE(i); return PARTS[kind][n].name; }
const char *garage_prize_kind(int i) { PRIZE(i); (void)n; return PART_KIND_NAME[kind]; }

static void note(const Game *g, GarageNote n, float seconds) { garage.grew = false; garage.note = n; garage.note_until = g->state_time + seconds; }
GarageNote garage_note(const Game *g) { return g->state_time < garage.note_until ? garage.note : NOTE_NONE; }
static void show(const Game *g, int car) { garage.shown = car; garage.fresh &= ~(1u << car); garage.shown_at = g->state_time; garage.note = NOTE_NONE; }

static void try_on(const Game *g, int o) { garage.tried = o; garage.shown_at = g->state_time; garage.note = NOTE_NONE; }
int garage_outfit(void) { return garage.wardrobe ? garage.tried : garage.outfit; }
/* Asks once, then pays. True when the thing now belongs to the player. */
static bool buy(Game *g, int price) {
    if (garage.coins < price) { note(g, NOTE_POOR, 2.5f); g->ui_events |= EV_POWER_END; return false; }
    if (garage_note(g) != NOTE_SURE) { note(g, NOTE_SURE, 6); g->ui_events |= EV_FLAT; return false; }
    garage.coins -= price;
    note(g, NOTE_BOUGHT, 2.5f);
    g->ui_events |= EV_POWER;
    return true;
}

static bool may_open(const Game *g) { return g->state == ST_TITLE || (g->state == ST_DEAD && g->state_time > 1); }
bool garage_open(Game *g) {
    if (!may_open(g)) return false;
    garage_bank(g);
    g->state = ST_GARAGE;
    g->state_time = 0;
    garage.wardrobe = garage.album = garage.album_big = garage.tools = garage.compare = garage.tuning = garage.gacha = garage.opened = false;
    garage.reveal = 0;
    win_cars(); /* the bank is closed on the title screen */
    int won = garage_fresh();
    show(g, won >= 0 ? won : garage.car); /* a car just won comes first */
    if (won >= 0) { note(g, NOTE_BOUGHT, 4); g->ui_events |= EV_POWER; }
    return true;
}
int garage_cards(void) { int n = 0; for (int i = 0; i < OUTFITS_SOLD; i++) n += garage_has_outfit(i); return n; }
static void look_at_card(Game *g, int i) { garage.card = i; garage.card_at = g->state_time; garage.saved_until = 0; garage.card_new &= ~(1u << i); g->ui_events |= EV_FLAT; }
void garage_card_saved(const Game *g, int what) { garage.saved = what; garage.saved_until = g->state_time + 6; }
/* A card just won turns over in large. It already belongs to the player; any button passes the show, but not the secret card's. */
bool garage_has_pictures;
static void reveal(Game *g, int kind) {
    garage.album = true;
    garage.album_big = garage.turned = false;
    garage.reveal = kind;
    garage.card = kind == 2 ? CARD_SECRET : garage.tried;
    garage.card_at = g->state_time;
}
static int reveal_act(Game *g, int action) {
    const float t = g->state_time - garage.card_at;
    if (action == GA_NONE) { /* asked at every step */
        if (garage.turned || t < garage_reveal_turn()) return 0;
        garage.turned = true;
        garage.card_new &= ~(1u << garage.card);
        g->ui_events |= garage.reveal == 2 ? EV_BEST : EV_STAMP;
        return 0;
    }
    if (t < REVEAL_PASS) return 0;
    g->ui_events |= EV_FLAT;
    if (garage.reveal == 1 && garage_all_clothes()) { reveal(g, 2); return 0; } /* this outfit was the last one */
    garage.album = garage.turned = false;
    garage.reveal = 0;
    garage.shown_at = g->state_time;
    return 0;
}
static int album_act(Game *g, int action) {
    int i = garage.card;
    if (garage.album_big) { /* any button puts the card down, the arrows go on to the next one that is won */
        int dir = action == GA_LEFT ? -1 : action == GA_RIGHT ? 1 : 0;
        if (action == GA_NONE) return 0;
        if (!dir) { garage.album_big = false; look_at_card(g, i); return 0; }
        do i = (i + CARD_COUNT + dir) % CARD_COUNT; while (!garage_has_card(i));
        if (i != garage.card) look_at_card(g, i);
        return 0;
    }
    switch (action) {
    case GA_LEFT: look_at_card(g, (i + CARD_COUNT - 1) % CARD_COUNT); return 0;
    case GA_RIGHT: look_at_card(g, (i + 1) % CARD_COUNT); return 0;
    case GA_PAINT_PREV: case GA_PAINT_NEXT: /* the other row; the secret card stands beside both */
        if (i == CARD_SECRET) return 0;
        i += i < GB_ALB_COLS ? GB_ALB_COLS : -GB_ALB_COLS;
        look_at_card(g, i < OUTFITS_SOLD ? i : OUTFITS_SOLD - 1);
        return 0;
    case GA_OK:
        if (garage_has_card(i)) { garage.album_big = true; look_at_card(g, i); return 0; }
        if (i == CARD_SECRET) { g->ui_events |= EV_POWER_END; return 0; }
        garage.album = false; /* to the outfit that gives it */
        try_on(g, i);
        g->ui_events |= EV_FLAT;
        return 0;
    case GA_SAVE_CARD: /* only what is won */
        g->ui_events |= garage_has_card(i) ? EV_POWER : EV_POWER_END;
        return garage_has_card(i) ? GR_CARD : 0;
    case GA_BACK: case GA_SWAP: case GA_ALBUM: garage.album = false; garage.shown_at = g->state_time; g->ui_events |= EV_FLAT; return 0;
    default:
        if (action >= GA_CARD && action < GA_CARD + CARD_COUNT) {
            if (action - GA_CARD == i) return garage_has_card(i) ? album_act(g, GA_OK) : 0; /* a second touch */
            look_at_card(g, action - GA_CARD);
        }
        return 0;
    }
}
static int wardrobe_act(Game *g, int action) {
    int o = garage.tried, cells = (OUTFIT_COUNT + 1) / 2 * 2;
    if (garage.album) return album_act(g, action);
    switch (action) {
    case GA_ALBUM: garage.album = true; garage.album_big = false; look_at_card(g, o); return 0;
    case GA_LEFT: try_on(g, (o + OUTFIT_COUNT - 1) % OUTFIT_COUNT); g->ui_events |= EV_FLAT; return 0;
    case GA_RIGHT: try_on(g, (o + 1) % OUTFIT_COUNT); g->ui_events |= EV_FLAT; return 0;
    case GA_PAINT_PREV: case GA_PAINT_NEXT: /* up and down: the other row of the same column */
        do o = (o + (action == GA_PAINT_NEXT ? 2 : cells - 2)) % cells; while (o >= OUTFIT_COUNT); /* the last row may be half empty */
        try_on(g, o); g->ui_events |= EV_FLAT; return 0;
    case GA_OK:
        if (garage_hidden(o)) { g->ui_events |= EV_POWER_END; return 0; }
        if (garage_has_outfit(o)) g->ui_events |= EV_COIN;
        else if (buy(g, OUTFITS[o].price)) {
            garage.clothes |= 1u << o;
            garage.card_new |= 1u << o;
            if (garage_all_clothes()) garage.card_new |= 1u << CARD_SECRET;
            if (garage_has_pictures) reveal(g, 1);
        } else return 0;
        garage.outfit = o;
        return GR_SAVE;
    case GA_BACK: case GA_SWAP:
        garage.wardrobe = false;
        garage.tools = action == GA_SWAP;
        show(g, garage.shown);
        return 0;
    default:
        if (action >= GA_OUTFIT && action < GA_OUTFIT + OUTFIT_COUNT && action - GA_OUTFIT != o) { try_on(g, action - GA_OUTFIT); g->ui_events |= EV_FLAT; }
        return 0;
    }
}
static int fitted(int kind) { return kind == PART_CHARM ? garage.charm : garage.fit[garage.car][kind]; }
static void tuning_open(Game *g) {
    show(g, garage.car);
    for (int k = 0; k < PART_KINDS; k++) garage.trying[k] = (u8)fitted(k);
    garage.row = 0;
    garage.tuning = true;
    g->ui_events |= EV_FLAT;
}
static int tools_act(Game *g, int action) {
    switch (action) {
    case GA_OK:
        if (garage.wrenches >= WRENCH_MAX) { g->ui_events |= EV_POWER_END; return 0; }
        if (!buy(g, WRENCH_PRICE)) return 0;
        garage_add_wrench(1);
        return GR_SAVE;
    case GA_BACK: case GA_SWAP:
        garage.tools = false;
        if (action == GA_SWAP) { tuning_open(g); return GR_REPAINT; }
        show(g, garage.shown);
        g->ui_events |= EV_FLAT;
        return 0;
    default: return 0;
    }
}
/* A row for each kind; what is shown but not fitted goes away when another row is chosen. GR_REPAINT: the wing of the factory
 * is hidden in the vertices of the car. */
static int tuning_act(Game *g, int action) {
    int k = garage.row, row = k, dir = action == GA_LEFT ? -1 : action == GA_RIGHT ? 1 : 0, n = garage.trying[k];
    if (action >= GA_PART && action < GA_PART + 3 * PART_KINDS) { row = (action - GA_PART) / 3; dir = (action - GA_PART) % 3; dir = dir == 1 ? -1 : dir == 2 ? 1 : 0; }
    else if (action == GA_PAINT_PREV) row = (k + PART_KINDS - 1) % PART_KINDS;
    else if (action == GA_PAINT_NEXT) row = (k + 1) % PART_KINDS;
    if (row != k || dir) {
        if (row != k) garage.trying[k] = (u8)fitted(k);
        garage.row = k = row;
        garage.trying[k] = (u8)((garage.trying[k] + dir + part_count(k)) % part_count(k));
        garage.note = NOTE_NONE;
        g->ui_events |= EV_FLAT;
        return GR_REPAINT;
    }
    switch (action) {
    case GA_OK:
        if (garage_has_part(k, n)) { if (n == fitted(k)) return 0; g->ui_events |= EV_COIN; }
        else if (buy(g, PARTS[k][n].price)) garage.parts[k] |= (u8)(1 << n);
        else return 0;
        if (k == PART_CHARM) g->charm = garage.charm = (u8)n; else garage.fit[garage.car][k] = (u8)n;
        return GR_REPAINT | GR_SAVE;
    case GA_BACK: case GA_SWAP:
        garage.tuning = false;
        garage.gacha = action == GA_SWAP;
        show(g, garage.car);
        g->ui_events |= EV_FLAT;
        return GR_REPAINT;
    default: return 0;
    }
}
#include "capsules.h"
/* The title screen shows the chosen car on the bottom screen: what belongs to the player changes there at once. */
static int title_act(Game *g, int action) {
    int c = garage.car, n = c, dir = action == GA_LEFT ? -1 : 1;
    bool colour = action == GA_PAINT_PREV || action == GA_PAINT_NEXT || (action >= GA_PAINT && action < GA_PAINT + PAINT_COUNT);
    if (colour && livery_is_team(garage.livery[c])) return 0; /* the squares are hidden then */
    switch (action) {
    case GA_NONE: return 0;
    case GA_LEFT: case GA_RIGHT:
        do n = car_step(n, dir); while (!garage_owns(n));
        if (n == c) { garage_open(g); garage_act(g, action); return GR_SAVE; } /* only one car: the garage shows the others */
        show(g, n);
        garage.car = g->car = n;
        g->ui_events |= EV_FLAT;
        return GR_SAVE;
    case GA_LIVERY: garage.livery[c] = (u8)((garage.livery[c] + 1) % LIVERY_COUNT); g->ui_events |= EV_FLAT; return GR_REPAINT | GR_SAVE;
    case GA_OPEN: garage_open(g); return GR_SAVE;
    case GA_SWAP: garage_open(g); garage_act(g, GA_SWAP); return GR_SAVE;
    case GA_DRIVE: game_start(g, rng_next(&g->rng), false); return 0;
    case GA_PAINT_PREV: garage.paint[c] = (u8)paint_step(garage.paint[c], -1); return GR_REPAINT | GR_SAVE;
    case GA_PAINT_NEXT: garage.paint[c] = (u8)paint_step(garage.paint[c], 1); return GR_REPAINT | GR_SAVE;
    default:
        if (action < GA_PAINT || action >= GA_PAINT + PAINT_COUNT) return 0;
        garage.paint[c] = (u8)paint_of(c, action - GA_PAINT);
        return GR_REPAINT | GR_SAVE;
    }
}
/* The car shown next to the player's own: the arrows change the first one and pass over the second. */
static int compare_act(Game *g, int action) {
    int n = garage.shown;
    switch (action) {
    case GA_LEFT: case GA_RIGHT:
        do n = car_step(n, action == GA_LEFT ? -1 : 1); while (n == garage.car || garage_mystery(n));
        show(g, n);
        g->ui_events |= EV_FLAT;
        return 0;
    case GA_BACK: case GA_COMPARE: garage.compare = false; g->ui_events |= EV_FLAT; return 0;
    default: return 0; /* its colours are not in sight */
    }
}
int garage_act(Game *g, int action) {
    int c = garage.shown;
    if (g->state == ST_TITLE) return title_act(g, action);
    if (g->state != ST_GARAGE) return 0;
    if (garage.reveal) return reveal_act(g, action);
    if (action != GA_NONE && action != GA_OK && garage.note == NOTE_SURE) garage.note = NOTE_NONE; /* no accidental purchase */
    if (garage.wardrobe && action != GA_DRIVE) return wardrobe_act(g, action);
    if (garage.tools && action != GA_DRIVE) return tools_act(g, action);
    if (garage.tuning && action != GA_DRIVE) return tuning_act(g, action);
    if (garage.gacha && action != GA_DRIVE) return gacha_act(g, action);
    bool colour = action == GA_PAINT_PREV || action == GA_PAINT_NEXT || (action >= GA_PAINT && action < GA_PAINT + PAINT_COUNT);
    if (colour && livery_is_team(garage.livery[c])) return 0; /* the squares are hidden, as on the title screen */
    if (garage_mystery(c) && (colour || action == GA_LIVERY || action == GA_COMPARE)) return 0; /* nothing to see yet */
    if (garage.compare && action != GA_OK && action != GA_DRIVE && action != GA_SWAP) return compare_act(g, action);
    switch (action) {
    case GA_NONE: return 0;
    case GA_COMPARE:
        if (c == garage.car) return 0;
        garage.compare = true;
        g->ui_events |= EV_FLAT;
        return 0;
    case GA_SWAP: garage.compare = false; garage.wardrobe = true; try_on(g, garage.outfit); g->ui_events |= EV_FLAT; return 0;
    case GA_LEFT: show(g, car_step(c, -1)); g->ui_events |= EV_FLAT; return 0;
    case GA_RIGHT: show(g, car_step(c, 1)); g->ui_events |= EV_FLAT; return 0;
    case GA_PAINT_PREV: garage.paint[c] = (u8)paint_step(garage.paint[c], -1); return GR_REPAINT;
    case GA_PAINT_NEXT: garage.paint[c] = (u8)paint_step(garage.paint[c], 1); return GR_REPAINT;
    case GA_LIVERY: garage.livery[c] = (u8)((garage.livery[c] + 1) % LIVERY_COUNT); g->ui_events |= EV_FLAT; return GR_REPAINT;
    case GA_OK:
        if (garage_owns(c)) {
            garage.car = g->car = c;
            garage.compare = false;
            g->ui_events |= EV_COIN;
            return GR_SAVE;
        }
        if (CARS[c].win) { note(g, NOTE_LOCKED, 2.5f); g->ui_events |= EV_POWER_END; return 0; }
        int level = garage_level();
        if (!buy(g, CARS[c].price)) return 0;
        garage.owned |= 1u << c;
        garage.grew = garage_level() > level;
        garage.car = g->car = c;
        garage.compare = false; /* nothing left to compare it with */
        return GR_SAVE;
    case GA_DRIVE: /* she keeps what she wore if the outfit tried on is not bought */
        if ((garage.wardrobe || garage.tools || garage.tuning || garage.gacha) && !garage_owns(c)) c = garage.car;
        if (!garage_owns(c)) { note(g, NOTE_LOCKED, 2.5f); g->ui_events |= EV_POWER_END; return 0; }
        garage.car = g->car = c;
        if (garage.wardrobe && garage_has_outfit(garage.tried)) garage.outfit = garage.tried;
        bool tuned = garage.tuning;
        garage.wardrobe = garage.album = garage.album_big = garage.tools = garage.tuning = garage.compare = garage.gacha = garage.opened = false;
        game_start(g, rng_next(&g->rng), false);
        return tuned ? GR_REPAINT | GR_SAVE : GR_SAVE; /* the wing tried on may not be the one that is fitted */
    case GA_BACK:
        g->car = garage.car;
        game_start(g, rng_next(&g->rng), true);
        return GR_SAVE;
    default:
        if (action >= GA_PAINT && action < GA_PAINT + PAINT_COUNT) { garage.paint[c] = (u8)paint_of(c, action - GA_PAINT); return GR_REPAINT; }
        return 0;
    }
}

static bool in(int x, int y, int x0, int y0, int w, int h) { return x >= x0 && x < x0 + w && y >= y0 && y < y0 + h; }
static int touch_album(int x, int y) {
    if (garage.album_big || garage.reveal) return GA_BACK;
    for (int i = 0; i < OUTFITS_SOLD; i++)
        if (in(x, y, GB_ALB_X + i % GB_ALB_COLS * GB_ALB_STEP_X, GB_ALB_Y + i / GB_ALB_COLS * GB_ALB_STEP_Y, GB_ALB_W, GB_ALB_H)) return GA_CARD + i;
    if (in(x, y, GB_ALB_SECRET_X, GB_ALB_SECRET_Y, GB_ALB_W, GB_ALB_H)) return GA_CARD + CARD_SECRET;
    if (garage_has_card(garage.card) && y >= GB_BUTTON_Y && x >= GB_ALBUM_X && x < GB_WEAR_OK_X) return in(x, y, GB_ALBUM_X, GB_BUTTON_Y, GB_ALBUM_W, GB_BUTTON_H) ? GA_SAVE_CARD : GA_NONE;
    return in(x, y, GB_SWAP_X, 0, GB_SWAP_W, GB_SWAP_H) ? GA_SWAP : in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H) ? GA_OK : in(x, y, GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H) ? GA_BACK : GA_NONE;
}
int garage_touch(int x, int y) {
    if (garage.wardrobe && garage.album) return touch_album(x, y);
    if (garage.compare) {
        if (in(x, y, GB_CARD_X, GB_CARD_Y, GB_CARD_W, GB_CARD_H)) return x < GB_CARD_X + GB_CARD_W / 2 ? GA_LEFT : GA_RIGHT;
        return in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H) ? GA_OK : in(x, y, GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H) ? GA_BACK : GA_NONE;
    }
    if (in(x, y, GB_SWAP_X, 0, GB_SWAP_W, GB_SWAP_H)) return GA_SWAP;
    if (garage.wardrobe) {
        for (int i = 0; i < OUTFIT_COUNT; i++)
            if (in(x, y, GB_WEAR_X + i % 2 * GB_WEAR_STEP_X, GB_WEAR_Y + i / 2 * GB_WEAR_STEP_Y, GB_WEAR_WIDTH(i), GB_WEAR_H)) return GA_OUTFIT + i;
        if (in(x, y, GB_ALBUM_X, GB_BUTTON_Y, GB_ALBUM_W, GB_BUTTON_H)) return GA_ALBUM;
        if (in(x, y, GB_ALBUM_X + GB_ALBUM_W, GB_BUTTON_Y, GB_WEAR_OK_X - GB_ALBUM_X - GB_ALBUM_W, GB_BUTTON_H)) return GA_NONE; /* between the two buttons */
    } else if (garage.tuning) {
        for (int k = 0; k < PART_KINDS; k++)
            if (in(x, y, GB_PART_X, GB_PART_Y + k * GB_PART_STEP, GB_PART_W, GB_PART_H)) return GA_PART + 3 * k + (x < GB_PART_X + GB_PART_NAME ? 0 : x < GB_PART_X + (GB_PART_NAME + GB_PART_W) / 2 ? 1 : 2);
    } else if (!garage.tools && !garage.gacha) {
    if (in(x, y, 0, GB_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_LEFT;
    if (in(x, y, 320 - GB_ARROW_W, GB_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_RIGHT;
    if (in(x, y, GB_PAINT_X, GB_PAINT_Y - 3, GB_PAINT_STEP * PAINT_SHOWN, GB_PAINT_SIZE + 6)) return GA_PAINT + PAINT_LIST[(x - GB_PAINT_X) / GB_PAINT_STEP];
    if (garage.shown != garage.car && !garage_mystery(garage.shown) && in(x, y, GB_CMP_X, GB_CMP_Y, GB_CMP_W, GB_CMP_H)) return GA_COMPARE;
    if (in(x, y, GB_LIVERY_X, GB_LIVERY_Y, GB_LIVERY_W, GB_LIVERY_H)) return GA_LIVERY;
    }
    if (in(x, y, GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H)) return GA_OK;
    if (in(x, y, GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H)) return GA_BACK;
    return GA_NONE;
}
int garage_touch_title(int x, int y) {
    static const int HOME[4] = { GA_LIVERY, GA_OPEN, GA_SWAP, GA_DRIVE };
    if (in(x, y, 0, GB_HOME_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_LEFT;
    if (in(x, y, 320 - GB_ARROW_W, GB_HOME_ARROW_Y, GB_ARROW_W, GB_ARROW_H)) return GA_RIGHT;
    if (in(x, y, GB_PAINT_X, GB_HOME_PAINT_Y - 4, GB_PAINT_STEP * PAINT_SHOWN, GB_PAINT_SIZE + 8)) return GA_PAINT + PAINT_LIST[(x - GB_PAINT_X) / GB_PAINT_STEP];
    if (in(x, y, 0, GB_HOME_Y, 320, 240 - GB_HOME_Y)) return HOME[x / 80];
    return GA_NONE;
}
bool garage_touch_open(const Game *g, int x, int y) { return g->state == ST_DEAD && may_open(g) && in(x, y, GB_OPEN_X, GB_OPEN_Y, GB_OPEN_W, GB_OPEN_H); }
bool garage_touch_repair(const Game *g, int x, int y) { return g->state == ST_DEAD && g->can_repair && in(x, y, GB_FIX_X, GB_FIX_Y, GB_FIX_W, GB_FIX_H); }
