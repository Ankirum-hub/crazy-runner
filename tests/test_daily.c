/* The challenge of the day: the calendar, the counting, one reward a day, and the save file. A few seconds. */
#include "../src/core/garage.h"
#include "../src/core/daily.h"
#include "../src/core/menu.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static Game g;

static int next_day(int day) { /* the plain way, to check the short one of daily.c */
    static const int LONG[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int y = day / 10000, m = day / 100 % 100, d = day % 100, n = LONG[m - 1] + (m == 2 && (y % 4 == 0) && (y % 100 != 0 || y % 400 == 0));
    if (++d > n) { d = 1; if (++m > 12) { m = 1; y++; } }
    return y * 10000 + m * 100 + d;
}
static int day_of(int kind, int level) { /* the first day from 2027 on with that challenge */
    for (int d = 20270101;; d = next_day(d)) { Challenge c = daily_challenge(d); if (c.kind == kind && c.level == level) return d; }
}
static void title(int day) { garage_test_day = day; game_init(&g, 3, 0); garage_daily(&g); }
/* a run without the road: time passes, the rest is set by hand */
static void start(void) { game_start(&g, 5, false); g.time = STEP; daily_step(&g); }
static void tick(u32 events) { g.time += STEP; g.events = events; daily_step(&g); }
static bool end(void) { g.state = ST_DEAD; g.end = END_CRASH; g.events = 0; daily_step(&g); bool save = garage_bank(&g); garage_daily(&g); return save; }

int main(void) {
    /* the calendar */
    CHECK(daily_weekday(20261231) == 3 && daily_weekday(20270101) == 4 && daily_weekday(20240229) == 3 && daily_weekday(20000101) == 5, "days of the week");
    int seen = 0, before = -1, level[3] = { 0 }, wd = 0;
    for (int d = 20240101, i = 0; i < 7 * 1500; i++, d = next_day(d), wd = (wd + 1) % 7) {
        Challenge c = daily_challenge(d), again = daily_challenge(d);
        char s[40];
        daily_text(&c, s, sizeof s);
        CHECK(daily_weekday(d) == wd, "%d is day %d", d, wd);
        CHECK(!memcmp(&c, &again, sizeof c) && c.kind < DC_COUNT && c.goal > 0 && (c.coins > 0) != (c.wrenches > 0) && strlen(s) < 30, "%d: %s", d, s);
        CHECK(c.kind != before, "%d: the same goal two days running", d);
        CHECK((wd >= 5) == (c.wrenches > 0), "%d: wrenches at the weekend", d);
        before = c.kind; level[c.level]++;
        if (!wd) seen = 0;
        seen |= 1 << c.kind;
        if (wd == 6) CHECK(seen == (1 << DC_COUNT) - 1, "%d: every goal once a week", d);
    }
    CHECK(level[0] == 4500 && level[1] == 3000 && level[2] == 3000, "levels");
    { Challenge c = daily_challenge(1); CHECK(c.goal > 0, "a clock that does not work"); }
    for (int d = 20261228, i = 0; i < 7; i++, d = next_day(d)) { Challenge c = daily_challenge(d); char s[40]; daily_text(&c, s, sizeof s); printf("%d %-28s %4d coins %d wrench\n", d, s, c.coins, c.wrenches); }

    /* a goal in several runs: the ramps of a day with 800 coins */
    garage_load("no such folder", 0); garage.coins = 100;
    int day = day_of(DC_RAMPS, 1);
    title(day); start();
    for (int i = 0; i < 7; i++) tick(EV_LAUNCH);
    tick(0); g.state = ST_PAUSE; g.events = EV_LAUNCH; daily_step(&g); /* the pause: the same step seen again */
    CHECK(daily_progress() == 7 && !daily.reached, "seven ramps: %d", daily_progress());
    CHECK(end() && !garage_bank(&g) && garage.coins == 100 && daily.kept == 7, "kept, no reward yet");
    start(); tick(EV_LAUNCH);
    CHECK(daily_progress() == 8, "adds up over the runs: %d", daily_progress());
    for (int i = 0; i < 4; i++) tick(EV_LAUNCH);
    CHECK(daily.reached && garage.coins == 100 && daily_progress() == 12, "reached, paid at the end of the run");
    garage_test_day = next_day(day); /* past midnight, and a wrench repairs the car */
    CHECK(end() && garage.coins == 900 && daily.given && daily.day == day, "800 coins for the day the run started: %d", garage.coins);
    g.state = ST_PLAY; tick(EV_LAUNCH); tick(EV_LAUNCH);
    CHECK(!end() && garage.coins == 900 && daily.day == day, "a repaired car goes on, nothing more to win");
    start();
    CHECK(daily.day == next_day(day) && !daily.given && daily.kept == 0 && !daily.reached, "a new challenge with the next run");

    /* one reward a day, also after switching off */
    garage_load("no such folder", 0);
    title(day); start(); for (int i = 0; i < 12; i++) tick(EV_LAUNCH);
    end(); CHECK(garage.coins == 800, "paid: %d", garage.coins);
    start(); for (int i = 0; i < 20; i++) tick(EV_LAUNCH);
    CHECK(!daily.reached, "says it once"); end(); CHECK(garage.coins == 800 && daily_progress() == 12, "paid once");
    garage_save("build"); garage_load("no such folder", 0); CHECK(!daily.day, "forgotten"); garage_load("build", 0);
    title(day); CHECK(daily.given && daily.day == day && garage.coins == 800, "still known after the console was switched off");
    start(); for (int i = 0; i < 20; i++) tick(EV_LAUNCH);
    end(); CHECK(garage.coins == 800, "and not paid again");
    title(next_day(day)); CHECK(!daily.given && daily.kept == 0, "a new one the next morning");

    /* a goal for a single run: the best one is shown, they do not add up */
    garage_load("no such folder", 0);
    day = day_of(DC_DIST, 2); /* 10 km, a wrench */
    title(day); start(); g.dist = 6000; tick(0); end();
    start(); g.dist = 5000; tick(0); CHECK(daily_progress() == 6000 && !daily.reached, "6 km, then 5: %d", daily_progress());
    end(); g.dist = 90000; g.state_time = 2; daily_step(&g); garage_bank(&g); CHECK(garage.wrenches == 0 && daily.kept == 6000, "the wreck sliding on does not count");
    start(); g.dist = 10001; tick(0); CHECK(daily.reached, "10 km in one run"); end();
    CHECK(garage.wrenches == 1 && garage.coins == 0, "a wrench");
    garage_load("no such folder", 0); garage.wrenches = WRENCH_MAX;
    title(day); start(); g.dist = 10001; tick(0); end();
    CHECK(garage.wrenches == WRENCH_MAX && garage.coins == WRENCH_PRICE, "the box is full: the price of a wrench");
    garage_load("no such folder", 0); garage.coins = COINS_MAX - 5;
    title(day_of(DC_COINS, 0)); start(); g.coins = 200; tick(0); end(); CHECK(garage.coins == COINS_MAX, "never above the maximum");

    /* roofs, and what passes over the car */
    garage_load("no such folder", 0);
    title(day_of(DC_ROOFS, 0)); start(); g.grounded = true; g.y = TRUCK_H; g.dist = 100; tick(0); g.y = 0; g.dist = 300; tick(0);
    CHECK(daily_progress() == 100, "metres on roofs: %d", daily_progress());
    garage_load("no such folder", 0);
    title(day_of(DC_UNDER, 0)); start(); g.under = true; tick(0); tick(0); g.under = false; tick(0); g.under = true; tick(0);
    CHECK(daily_progress() == 2, "two vehicles: %d", daily_progress());

    /* leaving a run in the pause keeps it; the demo does not count */
    garage_bank(&g); game_start(&g, 4, true); for (int i = 0; i < 600; i++) { Input in = { 0 }; game_step(&g, &in); daily_step(&g); }
    CHECK(daily_progress() == 2, "the demo: %d", daily_progress());

    /* a save file from before the challenge keeps everything */
    FILE *f = fopen("build/garage.txt", "w");
    fprintf(f, "coins 4321\ndrive matata\ncar horizon31 1 2 0\nwrenches 3\nletters 2\nword 20261230\ntotal 777\nvolume 1 2 3\nend\n"); fclose(f);
    garage_load("build", 0); title(20261231);
    CHECK(garage.coins == 4321 && garage.wrenches == 3 && garage.letters == 2 && garage.total == 777 && garage.word_day == 20261230 && daily.day == 20261231 && !daily.given, "an older save file");
    CHECK(!daily_read("coins 5") && daily_read("daily -4 x") == false, "other lines are left alone");

    /* its page, from the title screen */
    { bool used;
      menu_act(&g, menu_touch(&g, 160, MB_DAILY_Y + 10), &used); CHECK(used && menu_page(&g) == MP_DAILY && g.state == ST_TITLE, "touching the band opens the page");
      CHECK(menu_touch(&g, 160, MB_DAILY_Y + 10) == MA_NONE && garage_touch_title(160, MB_DAILY_Y + 10) == GA_NONE, "nothing hidden under it");
      menu_act(&g, menu_touch(&g, GB_BACK_X + 5, GB_BUTTON_Y + 5), &used); CHECK(used && menu_page(&g) == MP_NONE && g.state == ST_TITLE, "back");
      menu_act(&g, menu_touch(&g, 20, MB_OPTIONS_Y + 5), &used); CHECK(menu_page(&g) == MP_OPTIONS, "the options are still there"); menu_act(&g, MA_BACK, &used);
      menu_act(&g, MA_DAILY, &used); menu_act(&g, menu_touch(&g, GB_OK_X + 5, GB_BUTTON_Y + 5), &used); CHECK(used && g.state == ST_PLAY && !g.demo && menu_page(&g) == MP_NONE, "DRIVE");
      menu_act(&g, MA_DAILY, &used); CHECK(!used && g.state == ST_PLAY, "only on the title screen");
      title(20261231); }

    /* real driving: the easy goals are within reach of a few runs of the bot, which never aims for car roofs */
    for (int k = 0; k < DC_COUNT; k++) {
        if (k == DC_BOUNCE) continue;
        garage_load("no such folder", 0);
        title(day_of(k, 0));
        int runs = 0;
        while (!daily.given && runs < 5) {
            game_start(&g, (u32)(++runs * 7919), false);
            while (g.state == ST_PLAY && g.time < 120) { Input in; bot_drive(&g, &in); game_step(&g, &in); daily_step(&g); }
            end();
        }
        CHECK(daily.given && garage.coins >= 300, "easy goal %d not reached in %d runs of two minutes", k, runs);
        printf("goal %d: %d run(s)\n", k, runs);
    }
    garage_test_day = 0;
    remove("build/garage.txt");
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails != 0;
}
