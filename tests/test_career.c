/* Missions, rank, the nearest goals, and their lines in the save file. A few seconds. */
#include "../src/core/garage.h"
#include "../src/core/daily.h"
#include "../src/core/career.h"
#include "../src/core/places.h"
#include "../src/core/stamps.h"
#include "../src/core/menu.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static Game g;
static void fresh(void) { garage_load("no such folder", 0); garage_test_day = 20270101; game_init(&g, 3, 0); garage_daily(&g); career_step(&g); }
static void start(void) { game_start(&g, 5, false); g.time = STEP; career_step(&g); }
static void tick(u32 events) { g.time += STEP; g.events = events; career_step(&g); g.events = 0; }
static void only(int kind, int level) { for (int i = 0; i < MISSIONS; i++) career.m[i] = (Mission){ .kind = MK_POLICE, .level = 2 }; career.m[0] = (Mission){ .kind = (u8)kind, .level = (u8)level }; }
static bool distinct(void) { return career.m[0].kind != career.m[1].kind && career.m[0].kind != career.m[2].kind && career.m[1].kind != career.m[2].kind; }

int main(void) {
    /* the texts of every mission, and what they need */
    for (int k = 0; k < MK_COUNT; k++) for (int l = 0; l < 3; l++) {
        Mission m = { (u8)k, (u8)l, PL_COUNTRY, 0, 0, 0 };
        char s[48], n[24];
        mission_text(&m, s, sizeof s); mission_count(&m, false, n, sizeof n);
        CHECK(strlen(s) > 4 && strlen(s) < 30 && (l == 0 || k == MK_REACH || mission_goal(&m) > mission_goal(&(Mission){ (u8)k, (u8)(l - 1), 0, 0, 0, 0 })), "%s", s);
        printf("%-30s %-12s +%d\n", s, n, mission_coins(l));
    }
    for (int r = 1; r < RANKS; r++) CHECK(RANK[r].stars > RANK[r - 1].stars && (RANK[r].coins > 0) != (RANK[r].wrenches > 0), "rank %d", r);

    /* a mission over several runs, paid at once, replaced at once */
    fresh();
    CHECK(career.m[0].kind == MK_JUMP && career.m[1].kind == MK_DIST && career.m[2].kind == MK_RAMPS && career.rank == 0, "the first three");
    start(); tick(EV_LAUNCH); tick(EV_LAUNCH);
    CHECK(mission_done(&career.m[2], true) == 2 && garage.coins == 0, "two ramps");
    { u32 e = EV_LAUNCH; g.events = e; g.state = ST_PAUSE; career_step(&g); CHECK(mission_done(&career.m[2], true) == 2, "the pause: the same step again"); g.state = ST_PLAY; }
    start();
    CHECK(mission_done(&career.m[2], true) == 2, "they add up over the runs");
    tick(EV_LAUNCH);
    CHECK(garage.coins == 100 && career.stars == 1 && career.done == 1 && career.run_done == 1 && career.run_coins == 100 && career_news() && !career_news()->rank, "paid: %d", garage.coins);
    CHECK(career.m[2].kind != MK_RAMPS && distinct(), "another one, never one of the two others");
    CHECK(garage_bank(&g) && !garage_bank(&g), "to be saved, once");
    for (int i = 0; i < 200; i++) tick(0);
    CHECK(!career_news(), "the message goes away");

    /* in one run: the best one is kept, they do not add up; a new one in the middle of a run counts from there */
    fresh(); start(); only(MK_DIST, 0);
    g.dist = 1500; tick(0); CHECK(mission_done(&career.m[0], true) == 1500, "1.5 km");
    start(); CHECK(mission_done(&career.m[0], true) == 0 && mission_done(&career.m[0], false) == 1500, "again from the start");
    g.dist = 1000; tick(0); CHECK(career.done == 0, "1.5 and 1 km are not 2");
    g.dist = 2000; tick(0); CHECK(career.done == 1, "2 km");
    fresh(); start(); g.dist = 30000; g.score = 90000; g.coins = 900; tick(0); int before = career.done;
    CHECK(before == 1, "one mission for 30 km, not a chain of them: %d", before);
    for (int i = 0; i < 40; i++) tick(0);
    CHECK(career.done == before, "nothing is finished by standing still: %d", career.done);

    /* without a scrape */
    fresh(); start(); only(MK_CLEAN, 0);
    g.dist = 900; tick(0); g.dist = 950; tick(EV_SCRAPE); CHECK(mission_done(&career.m[0], true) == 0, "a scrape: %d", mission_done(&career.m[0], true));
    g.dist = 1900; tick(0); CHECK(career.done == 0, "950 m since"); g.dist = 1960; tick(0); CHECK(career.done == 1, "1 km since the scrape");
    /* the police, the bonuses, what passes above and below */
    fresh(); start(); only(MK_BONUS, 0); career.m[1] = (Mission){ .kind = MK_POLICE }; career.m[2] = (Mission){ .kind = MK_UNDER };
    g.police = 5; tick(0); g.police = 0; tick(0); CHECK(career.done == 1, "escaped");
    g.magnet = 10; tick(0); g.magnet = 9.9f; tick(0); CHECK(mission_done(&career.m[0], true) == 1, "one magnet"); g.turbo = 6; tick(0); CHECK(career.done == 2, "and a turbo");
    g.under = true; tick(0); tick(0); CHECK(mission_done(&career.m[2], true) == 1, "one vehicle");
    fresh(); start(); only(MK_JUMP, 0);
    memset(g.ob, 0, sizeof g.ob); g.t = 100; tick(0);
    g.ob[0] = (Obstacle){ .type = OB_SEDAN, .s = 101, .x = g.x }; g.ob[1] = (Obstacle){ .type = OB_SEDAN, .s = 101, .x = g.x + 3.6f }; g.ob[2] = (Obstacle){ .type = OB_SEDAN, .kind = K_CRATE, .s = 101, .x = g.x };
    g.y = 2; g.t = 102; tick(0); CHECK(mission_done(&career.m[0], true) == 1, "one car, not the one beside it nor the crate: %d", mission_done(&career.m[0], true));

    /* a place: it comes on the leg that goes with the level, and does not change during the run */
    for (int l = 0; l < 3; l++) for (int p = 1; p < PL_COUNT; p++) {
        fresh(); start(); career.m[0] = (Mission){ .kind = MK_REACH, .level = (u8)l, .place = (u8)p }; career.m[1] = (Mission){ .kind = MK_POLICE, .level = 2 }; career.m[2] = (Mission){ .kind = MK_BOUNCE, .level = 2 };
        tick(0); start();
        CHECK(route_stop(g.route, l + 1).place == p, "place %d on leg %d", p, l + 1);
        int seen = 0; for (int k = 0; k < PL_COUNT; k++) seen |= 1 << route_stop(g.route, k).place;
        CHECK(seen == (1 << PL_COUNT) - 1, "still every place once");
        for (int k = 0; k < l + 1; k++) { g.dist = ((float)k * LEG_LEN + 100) * SEG_LEN; tick(0); CHECK(career.done == 0, "too early"); }
        Goal q[8]; int n = career_goals(&g, q, 8); CHECK(n > 0, "goals");
        g.dist = ((float)(l + 1) * LEG_LEN + 1) * SEG_LEN; tick(0); CHECK(career.done == 1, "arrived at %d", p);
    }
    fresh(); start(); CHECK(route_wish_leg == 0, "no wish without such a mission");

    /* the ranks: every reward once */
    fresh(); garage.wrenches = 0; start();
    for (int i = 0; career.rank < RANKS - 1 && i < 3000; i++) { only(MK_RAMPS, 0); career.m[0].kept = 2; tick(EV_LAUNCH); }
    CHECK(career.rank == RANKS - 1 && career.stars == 150 && garage.wrenches == 11 && garage.coins == 15000 + 17100, "legend: %d stars, %d coins, %d wrenches", career.stars, garage.coins, garage.wrenches);
    only(MK_RAMPS, 0); career.m[0].kept = 2; tick(EV_LAUNCH);
    CHECK(career.rank == RANKS - 1 && garage.coins == 32200, "missions go on after the last rank");

    /* the save */
    career.m[1] = (Mission){ MK_REACH, 1, PL_KYOTO, 0, 0, 0 }; career.m[2] = (Mission){ MK_ROOFS, 2, 0, 1234.5f, 0, 0 };
    Career was = career;
    garage_save("build"); garage_load("no such folder", 0); CHECK(career.stars == 0 && career.rank == 0, "forgotten"); garage_load("build", 0);
    CHECK(career.stars == was.stars && career.rank == was.rank && career.done == was.done && career.m[1].kind == MK_REACH && career.m[1].place == PL_KYOTO && career.m[2].kept == 1234 && career.m[0].kind == was.m[0].kind, "read again");
    { FILE *f = fopen("build/garage.txt", "w"); fprintf(f, "coins 4321\ndrive horizon31\ntotal 777\nend\n"); fclose(f); }
    garage_load("build", 0); CHECK(garage.coins == 4321 && career.ready && career.m[0].kind == MK_JUMP && career.stars == 0, "a save from before the missions");
    { FILE *f = fopen("build/garage.txt", "w"); fprintf(f, "coins 5\npilot -4 99 -1 7\nmission 0 nothing 0 0 0\nmission 9 jump 0 0 0\nmission 1 jump 7 0 0\nmission 2 reach 0 0 999\nmission 1 ramps 0 5000 0\nend\n"); fclose(f); }
    garage_load("build", 0); CHECK(career.stars == 0 && career.rank == RANKS - 1 && mission_done(&career.m[1], false) == 2, "a damaged one does no harm");
    remove("build/garage.txt");

    /* what is nearest */
    fresh(); start(); g.best = 10000; g.score = 9900; g.state = ST_DEAD;
    Goal q[12]; int n = career_goals(&g, q, 12);
    CHECK(n >= 5 && strstr(q[0].text, "100 POINTS TO YOUR BEST") && q[0].part > 0.98f, "%s", q[0].text);
    for (int i = 0; i < n; i++) { CHECK(!i || q[i].part <= q[i - 1].part, "in order"); CHECK(strlen(q[i].text) < 62, "%s", q[i].text); printf("%3.0f%% %s\n", (double)q[i].part * 100, q[i].text); }
    Goal two[2]; CHECK(career_goals(&g, two, 2) == 2 && !strcmp(two[1].text, q[1].text), "the first two");
    g.best = 9900; g.new_best = true; career_goals(&g, q, 12); CHECK(!strstr(q[0].text, "BEST"), "a new best score is not missed");
    for (int i = 1; i < PL_COUNT; i++) stamps_give(i);
    career_goals(&g, q, 1); CHECK(strstr(q[0].text, "1 STAMP TO"), "%s", q[0].text); stamps_reset();

    /* an exit to choose moves the place that a mission waits for: the distance follows */
    for (int seed = 1; seed <= 40; seed++) {
        fresh(); only(MK_REACH, 1); career.m[0].place = PL_KYOTO; game_start(&g, (u32)seed, false); g.time = 0;
        tick(0); tick(0);
        float before = mission_part(&career.m[0], true);
        int l = 0; while (travel_stop(&g, l).place != PL_KYOTO) l++;
        CHECK(l == 2 && career.reach == 2, "asked for on the second leg: %d, %d", l, career.reach);
        travel_take(&g, 1, travel_stop(&g, 5).place); g.exit.taken++; tick(0);
        CHECK(travel_stop(&g, 5).place == PL_KYOTO && career.reach == 5 && mission_part(&career.m[0], true) <= before, "now on the fifth: %d", career.reach);
    }

    /* the page */
    { bool used; fresh();
      menu_act(&g, menu_touch(&g, 300, MB_OPTIONS_Y + 5), &used); CHECK(menu_page(&g) == MP_MISSIONS && used, "MISSIONS on the title screen");
      menu_act(&g, menu_touch(&g, 300, 10), &used); CHECK(menu_page(&g) == MP_STAMPS, "the next page");
      menu_act(&g, menu_touch(&g, 300, 10), &used); CHECK(menu_page(&g) == MP_DAILY, "round again"); menu_act(&g, MA_RIGHT, &used); CHECK(menu_page(&g) == MP_MISSIONS, "and back");
      menu_act(&g, MA_BACK, &used); CHECK(menu_page(&g) == MP_NONE && g.state == ST_TITLE, "closed");
      menu_act(&g, menu_touch(&g, 20, MB_OPTIONS_Y + 5), &used); CHECK(menu_page(&g) == MP_OPTIONS, "the options"); menu_act(&g, MA_BACK, &used);
      menu_act(&g, MA_MISSIONS, &used); menu_act(&g, menu_touch(&g, GB_OK_X + 5, GB_BUTTON_Y + 5), &used); CHECK(g.state == ST_PLAY, "DRIVE"); }

    /* the bot, runs of a minute and a half at most: how fast it goes */
    fresh();
    int runs = 0, at[RANKS] = { 0 }, driven = 0; double seconds = 0;
    while (runs < 60 && career.rank < RANKS - 1) {
        int old = career.rank;
        game_start(&g, (u32)(++runs * 7919), false);
        const float limit = 30 + (float)(runs * 37 % 60);
        while (g.state == ST_PLAY && g.time < limit) { Input in; bot_drive(&g, &in); game_step(&g, &in); career_step(&g); CHECK(distinct(), "three different ones"); }
        seconds += g.time; driven += g.coins;
        for (int r = old + 1; r <= career.rank; r++) at[r] = runs;
        garage_bank(&g);
    }
    for (int i = 0; i < MISSIONS; i++) { char t[48], c[24]; mission_text(&career.m[i], t, sizeof t); mission_count(&career.m[i], false, c, sizeof c); printf("  left: %s, %s\n", t, c); }
    printf("bot: %d runs, %.0f min, %d missions, %d stars, %s; %d coins driven, %d in all\n", runs, seconds / 60, career.done, career.stars, RANK[career.rank].name, driven, garage.coins);
    for (int r = 1; r < RANKS; r++) if (at[r]) printf("  %s after %d runs\n", RANK[r].name, at[r]);
    CHECK(at[1] > 0 && at[1] <= 8, "the second rank comes soon");
    garage_test_day = 0;
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails != 0;
}
