/* Headless checks: rules one by one, then the bot over many seeds.
 * test_core            everything, about a minute
 * test_core K N        share K (0 to N-1) of the long runs; the rules with share 0. Start them side by side: tests/test_core.sh */
#include "../src/core/menu.h"
#include "../src/core/stamps.h"
#include "../src/core/places.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static Game g;
/* an empty road with one obstacle ahead */
static void scene(int type, float x, float ahead) {
    memset(&g, 0, sizeof g);
    game_start(&g, 7, false);
    g.x = 0; /* between two lanes: what the scenes below are built around */
    g.next_row = 1e9f;
    g.show.next = 1e9f; g.show.seen = ~0u; /* no meeting: tests/test_shows.c */
    g.time = 60;
    if (type) g.ob[0] = (Obstacle){ (u8)type, 0, 0, ahead, x, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
}
static u32 run(float steer, int jump_at, bool duck, int steps) {
    u32 ev = 0;
    for (int i = 0; i < steps && g.state == ST_PLAY; i++) {
        Input in = { .steer = steer, .jump = i == jump_at, .duck = duck };
        game_step(&g, &in);
        ev |= g.events;
    }
    return ev;
}

int main(int argc, char **argv) {
    const int share = argc > 2 ? atoi(argv[1]) : 0, shares = argc > 2 ? atoi(argv[2]) : 1;
    u32 e;
    if (!share) {
    /* the opening and the title screen of the console */
    { const float dt = 1 / 60.0f;
      memset(&g, 0, sizeof g); g.state = ST_TITLE; menu.page = MP_NONE;
      CHECK(!intro_step(&g, 20, IN_BUTTON) && !intro.road, "no pictures: every button is for the title");
      intro = (Intro){ .on = true, .load = 1 };
      for (int i = 0; i < 300; i++) intro_step(&g, dt, IN_NONE);
      CHECK(intro.t == INTRO_END && !intro.road, "the opening ends by itself");
      intro = (Intro){ .on = true, .load = 1 };
      CHECK(!intro_step(&g, dt, IN_RADIO) && intro.t < INTRO_END, "the radio does not end it");
      CHECK(intro_step(&g, dt, IN_BUTTON) && intro.t == INTRO_END, "a button ends it, and does nothing else");
      CHECK(!intro_step(&g, dt, IN_BUTTON), "the next one is for the title");
      for (int i = 0; i < 14 * 60; i++) intro_step(&g, dt, IN_NONE);
      intro_step(&g, dt, IN_RADIO);
      for (int i = 0; i < 14 * 60; i++) intro_step(&g, dt, IN_NONE);
      CHECK(!intro.road, "the radio tells that somebody is there");
      menu.page = MP_OPTIONS; for (int i = 0; i < 40 * 60; i++) intro_step(&g, dt, IN_NONE);
      CHECK(!intro.road, "no road while a page is open");
      menu.page = MP_NONE; for (int i = 0; i < 16 * 60; i++) intro_step(&g, dt, IN_NONE);
      CHECK(intro.road, "nobody for 15 seconds: the car drives");
      CHECK(!intro_step(&g, dt, IN_RADIO) && intro.road, "the radio changes on the road");
      CHECK(intro_step(&g, dt, IN_BUTTON) && !intro.road, "a button brings the title back, and does nothing else");
      for (int i = 0; i < 16 * 60; i++) intro_step(&g, dt, IN_NONE);
      g.state = ST_PLAY; CHECK(!intro_step(&g, dt, IN_BUTTON) && !intro.road, "during a run every button is for the run");
      g.state = ST_TITLE; intro_step(&g, dt, IN_NONE); CHECK(intro.t == INTRO_END && !intro.road, "back from a run: the title, without the opening");
      intro = (Intro){ 0 }; }
    scene(OB_TRUCK, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD && g.end == END_CRASH, "truck head-on must crash");
    scene(OB_SEDAN, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD && g.end == END_CRASH, "sedan head-on must crash");
    scene(OB_PICKUP, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD, "pickup without flattening must crash");
    scene(OB_PICKUP, 0.8f, 30); run(0, -1, true, 200);
    CHECK(g.state == ST_PLAY, "flattened car passes under the pickup");

    scene(OB_PICKUP, 0, 30); g.ob[0].kind = K_LAND; run(0, -1, true, 200);
    CHECK(g.state == ST_PLAY, "and under the 4x4");
    scene(OB_PICKUP, 0, 30); g.ob[0].kind = K_LAND; run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD, "4x4 without flattening must crash");

    int ok = 0;
    for (int j = 0; j < 90; j++) { scene(OB_SEDAN, 0, 40); run(0, j, false, 150); ok += g.state == ST_PLAY; }
    CHECK(ok >= 8, "jump window over a sedan is only %d steps", ok);
    printf("sedan jump window: %d steps\n", ok);

    scene(OB_RAMP, 0, 40); e = run(0, -1, false, 60);
    float top = 0;
    scene(OB_RAMP, 0, 40);
    for (int i = 0; i < 200; i++) { run(0, -1, false, 1); top = fmaxf(top, g.y); }
    CHECK(top > TRUCK_H + 0.8f && g.state == ST_PLAY, "ramp apex %.2f", top);
    printf("ramp apex: %.2f m\n", top);

    /* ramp then a truck placed like spawn_row does: land on its roof */
    scene(OB_RAMP, 0, 40);
    float rel = 0; { Input z = { 0 }; game_step(&g, &z); rel = g.speed - TRAFFIC_SPEED; }
    g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.55f + 6, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.55f + 18.6f, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    bool roof = false;
    for (int i = 0; i < 200 && g.state == ST_PLAY; i++) { run(0, -1, false, 1); roof |= g.grounded && fabsf(g.y - TRUCK_H) < 0.01f; }
    CHECK(roof, "must land on the truck roof");

    /* from one roof to the truck beside it, driving sideways or jumping */
    for (int j = 0; j < 2; j++) {
        scene(OB_TRUCK, 0, 0);
        g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, 12, 3.6f, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, 24.6f, 3.6f, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
        g.y = g.support = TRUCK_H;
        float low = 9;
        for (int i = 0; i < 40; i++) { run(g.x < 3.4f ? 1 : 0, j && i == 2 ? 0 : -1, false, 1); low = fminf(low, g.y); }
        CHECK(g.state == ST_PLAY && low > TRUCK_H - 0.01f && g.x > 3, "roof to roof sideways (%d): x %.2f, lowest %.2f", j, g.x, low);
    }

    /* the score follows the speed, and the speed has no end */
    for (int j = 0; j < 4; j++) {
        scene(0, 0, 0); g.next_power = 1e9f; g.time = (float)j * 900; run(0, -1, false, 1);
        double was = g.points; float from = g.dist, v = g.speed;
        run(0, -1, false, 60);
        CHECK(fabs((g.points - was) / (g.dist - from) - v / SPEED_START) < 0.02, "a metre at %.0f km/h gives %.2f points", v * 3.6f, (g.points - was) / (g.dist - from));
        CHECK(game_speed((float)(j + 1) * 900) > game_speed((float)j * 900) + 35, "still faster after %d minutes", (j + 1) * 15);
    }
    for (int type = OB_SEDAN; type <= OB_PICKUP; type++) /* nothing is jumped over between two pictures, however fast */
        for (int j = 0; j < 40; j++) {
            scene(type, 0, 0); g.next_power = 1e9f; g.time = 7200; if (type == OB_SEDAN) g.ob[0].kind = K_POUET;
            if (type == OB_RAMP) continue;
            g.ob[0].s = 60 + 0.4f * (float)j; run(0, -1, false, 60);
            CHECK(g.state == ST_DEAD, "went through a vehicle (%d) at %.0f km/h", type, g.speed * 3.6f);
        }
    { scene(OB_RAMP, 0, 100); g.next_power = 1e9f; g.time = 7200; u32 ev = run(0, -1, false, 30); CHECK((ev & EV_LAUNCH) && g.state == ST_PLAY, "a ramp still throws the car at %.0f km/h", g.speed * 3.6f); }
    /* no way along the rail beside a truck */
    scene(OB_TRUCK, lane_x(LANES - 1), 30); g.x = ROAD_HALF; g.next_power = 1e9f; e = run(1, -1, false, 120);
    CHECK((e & EV_SCRAPE) || g.state == ST_DEAD, "slipped past a truck along the rail");

    /* side scrapes: forgiven once, busted if repeated in time, forgiven again later */
    scene(OB_TRUCK, 3.6f, 0); e = 0;
    for (int i = 0; i < 40 && !(e & EV_SCRAPE); i++) { g.ob[0].s = g.t; e |= run(1, -1, false, 1); }
    CHECK((e & EV_SCRAPE) && g.state == ST_PLAY && g.police > 0, "first scrape is forgiven");
    for (int i = 0; i < 70; i++) { g.ob[0].s = g.t; g.x = 0; g.vx = 0; run(0, -1, false, 1); }
    for (int i = 0; i < 40; i++) { g.ob[0].s = g.t; run(1, -1, false, 1); }
    CHECK(g.state == ST_DEAD && g.end == END_BUSTED, "second scrape too soon is busted");
    scene(OB_TRUCK, 3.6f, 0);
    for (int i = 0; i < 40 && g.police <= 0; i++) { g.ob[0].s = g.t; run(1, -1, false, 1); }
    CHECK(g.police > 0, "scraped again");
    g.ob[0].type = 0; run(0, -1, false, 60 * 8);
    CHECK(g.police <= 0, "police gives up");

    /* what is said after a crash, for everything that can stop the car */
    static const struct { u8 type, kind; const char *say; } TIP[] = { { OB_TRUCK, K_PLAIN, "CHANGE LANE" }, { OB_SEDAN, K_PLAIN, "JUMP" }, { OB_PICKUP, K_LAND, "FLATTEN" }, { OB_SEDAN, K_BOSO, "ARROW" } };
    for (int k = 0; k < 4; k++) {
        scene(TIP[k].type, 0, 30); g.ob[0].kind = TIP[k].kind; if (TIP[k].kind == K_BOSO) g.x = obstacle_x(&g.ob[0], g.time + 1); g.next_power = 1e9f; run(0, -1, false, 200);
        CHECK(g.state == ST_DEAD && strstr(game_tip(&g), TIP[k].say), "tip %d: %s", k, game_tip(&g));
    }
    CHECK(g.top_speed > SPEED_START, "top speed of the run");
    scene(OB_SEDAN, 0, 40); g.next_power = 1e9f; g.y = 3; g.grounded = false; g.ob[0].s = 8; e = 0;
    for (int i = 0; i < 90 && !(e & EV_STOMP); i++) { g.ob[0].s = g.t; e |= run(0, -1, false, 1); }
    CHECK((e & EV_STOMP) && g.stomp >= 50 && g.stomp_time > 0, "the points of a bounce are shown, %d", g.stomp);
    /* short presses: one picture is enough */
    scene(OB_PICKUP, 0, 30); g.next_power = 1e9f; { int at = 0; Game from = g; for (int j = 0; j < 90; j++) { g = from; run(0, -1, false, j); if (g.state == ST_PLAY) run(0, -1, true, 1); run(0, -1, false, 100); at += g.state == ST_PLAY; } CHECK(at >= 8, "one short press passes under a 4x4, %d good moments", at); }

    /* bonuses */
    #define GIVE(kind) g.power[0] = (Power){ kind, g.t + 10, 0, 1.1f }
    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_TURBO); e = run(0, -1, false, 60);
    float v0 = g.speed * g.speed_mul, d0 = g.dist; double s0 = g.points;
    CHECK((e & EV_POWER) && g.turbo > 0 && g.life == 1 && fabsf(game_velocity(&g) - TURBO_SPEED * v0) < 0.1f, "turbo speed");
    run(0, -1, false, 60);
    CHECK(fabs((g.points - s0) / (g.dist - d0) / (v0 / SPEED_START) - 3) < 0.05, "turbo triples the score, got x%.2f", (g.points - s0) / (g.dist - d0) / (v0 / SPEED_START));
    g.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 30, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 43, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    e = run(0, -1, false, 120);
    CHECK(g.state == ST_PLAY && (e & EV_SMASH) && !g.life && g.turbo <= 0, "extra life survives a crash");
    run(0, -1, false, 60); g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 40, g.x, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; run(0, -1, false, 100);
    CHECK(g.state == ST_DEAD, "only once");

    { int got[2];
      for (int k = 0; k < 2; k++) { scene(0, 0, 0); g.next_power = 1e9f; if (k) { g.turbo = 5; g.life = 1; } for (int i = 0; i < 10; i++) g.coin[i] = (Coin){ true, 1, g.t + 8 + 2 * (float)i, 0, 0.6f, false, false, 0, false }; run(0, -1, false, 90); got[k] = g.coins; }
      CHECK(got[0] == 10 && got[1] == 20, "the turbo doubles the coins, got %d and %d", got[0], got[1]); }
    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_TURBO); run(0, -1, false, 60);
    g.ob[0] = (Obstacle){ OB_RAMP, 0, 0, g.t + 60, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; e = run(0, -1, false, 100);
    CHECK((e & EV_LAUNCH) && g.life == 1 && g.turbo > 0, "a ramp still works at turbo speed");
    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_TURBO); run(0, -1, false, 60 * 8);
    CHECK(g.turbo <= 0 && !g.life, "the extra life ends with the turbo");
    g.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 40, g.x, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; run(0, -1, false, 100);
    CHECK(g.state == ST_DEAD, "and a crash after it is a crash");

    /* the letters of the word, one after the other, over two runs */
    scene(0, 0, 0); g.next_power = 1e9f;
    for (int k = 0; k < LETTERS_LEN; k++) {
        CHECK(g.letters == k && g.won == 0, "letter %d: %d, %d wrenches", k, g.letters, g.won);
        if (k == 3) { game_start(&g, 9, false); g.next_row = 1e9f; g.next_power = 1e9f; g.x = 0; CHECK(g.letters == 3, "the letters stay for the next run"); }
        GIVE(PW_LETTER); run(0, -1, false, 60);
    }
    CHECK(g.letters == 0 && g.won == 1 && g.popup_type == PW_WRENCH, "the whole word gives one wrench");
    for (int again = 0; again < 2; again++) { /* no more letters in that run, new ones in the next */
        int letters = 0;
        game_start(&g, 9, false); g.won = !again;
        for (int i = 0; i < 60 * 60 && g.state == ST_PLAY; i++) { Input in; bot_drive(&g, &in); game_step(&g, &in); for (int k = 0; k < MAX_POWER; k++) letters += g.power[k].type == PW_LETTER; }
        CHECK(again ? letters > 0 : letters == 0, "letters on the road (%d): %d", again, letters);
    }


    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_MAGNET); e = run(0, -1, false, 40);
    for (int k = 0; k < 10; k++) g.coin[k] = (Coin){ true, 1, g.t + 40 + 3 * (float)k, k & 1 ? 3.6f : -3.6f, 0.6f, false, false, 0, false };
    g.coins = 0; run(0, -1, false, 180);
    CHECK((e & EV_POWER) && g.coins == 10, "magnet brings every coin, got %d", g.coins);

    /* exits of the highway: in every place where one fits, from slow to absurdly fast */
    {
        static const float SPEED[6] = { 28, 45, 68, 95, 150, 240 };
        int none = 0;
        for (int k = 0; k < PL_COUNT * 6 * 2 && !share; k++) {
            int in = k & 1, fast = k / 2 % 6; /* in: takes it; otherwise stays in the lane beside it */
            route_place = k / 12;
            scene(0, 0, 0); g.next_power = 1e9f; g.next_letter = 1e9f; g.exit.next = 0; /* rest areas: test_rest.c */
            float signs = -1, seen_x = 0, jump = 0; int coins = 0, got = 0; ExitState was = EX_NONE; bool back = false;
            for (int i = 0; i < 60 * 200 && !(was != EX_NONE && g.exit.state == EX_NONE); i++) {
                was = g.exit.state;
                g.time = 60; /* keeps the speed steady */
                g.next_row = 1e9f; g.exit.rows = true;
                Input a = { 0 }; bool j = false; float x = lane_x(0); int state = g.exit.state;
                if (in && state != EX_NONE) { if (!exit_bot(&g, &x, &j)) x = g.exit.from * SEG_LEN - g.dist < g.exit.lane * SEG_LEN * 0.8f ? -EXIT_GAP : lane_x(0); }
                a.steer = fmaxf(-1, fminf(1, x - g.x)); a.jump = j;
                float had = g.x; int n = g.picked;
                g.speed_mul = SPEED[fast] / game_speed(60);
                game_step(&g, &a);
                if (signs < 0 && g.exit.state == EX_AHEAD) { signs = (g.exit.from * SEG_LEN - g.dist) / SPEED[fast]; }
                if (g.exit.state == EX_ON && !coins) for (int c = 0; c < MAX_COIN; c++) coins += g.coin[c].on && g.coin[c].side;
                if (g.exit.state == EX_ON) { got += g.picked > n; seen_x = fmaxf(seen_x, fabsf(g.x)); }
                float gap = (g.exit.state == EX_ON && state == EX_AHEAD) ? -EXIT_GAP : g.exit.state == EX_BACK && state == EX_ON ? EXIT_GAP : 0;
                if (fabsf(g.x + gap - had) > jump) jump = fabsf(g.x + gap - had);
                back |= g.exit.state == EX_BACK;
                CHECK((g.exit.state != EX_AHEAD && g.exit.state != EX_ON) || (!route_tunnel(exit_highway(&g.exit, g.exit.from)) && !route_tunnel(exit_highway(&g.exit, g.exit.from + g.exit.len) + g.exit.merge)), "exit in a tunnel");
            }
            if (signs < 0) { none++; printf("no exit fits: place %d at %.0f m/s\n", k / 12, SPEED[fast]); continue; }
            CHECK(g.state == ST_PLAY, "nobody crashes in an exit");
            CHECK(signs >= EXIT_NOTICE, "place %d, %.0f m/s: announced only %.1f s before", k / 12, SPEED[fast], signs);
            CHECK(back == (bool)in, "place %d, %.0f m/s: %s", k / 12, SPEED[fast], in ? "must be taken and lead back" : "must not take whoever stays in the left lane");
            CHECK(jump < 0.4f, "the car moves aside by %.2f m at once", jump);
            if (in) CHECK(seen_x <= SIDE_X + 0.01f && got > coins * 3 / 4, "place %d, %.0f m/s: %d coins of %d", k / 12, SPEED[fast], got, coins);
            if (in && k / 12 == 1) printf("exit at %.0f m/s: %d m, %.1f s, %d of %d coins, signposted %.1f s before\n", SPEED[fast], g.exit.len * 6, g.exit.len * 6 / SPEED[fast], got, coins, signs);
        }
        route_place = -1;
        CHECK(none <= 6, "too many places without exits: %d", none);
        /* whole runs: the way back is never into something */
        int taken = 0, hurt = 0, late = 0;
        for (int s = 1 + share; s <= 120; s += shares) {
            memset(&g, 0, sizeof g); game_start(&g, (u32)s * 104729u, false);
            float since = 99, clear = 0; /* clear: half a second beyond the junction; the first row comes at a second, its nearest vehicle a little before */
            for (int i = 0; i < 60 * 150 && g.state == ST_PLAY; i++) {
                Input a; int state = g.exit.state; bot_drive(&g, &a); game_step(&g, &a);
                since += STEP;
                if (state == EX_ON && g.exit.state == EX_BACK) { since = 0; taken++; clear = (float)(exit_end(&g.exit) + g.exit.merge) * SEG_LEN + game_velocity(&g) * 0.5f; }
                if (g.state == ST_DEAD && since < 5) { if (g.dist < clear) hurt++; else late += since < 2.2f; }
            }
        }
        printf("exits taken: %d, crashes on the way back: %d, in the first traffic after it: %d\n", taken, hurt, late);
        CHECK(taken > 150 / shares && hurt == 0, "the way back must be free: %d of %d", hurt, taken);
    }

    /* the unusual vehicles */
    #define ONE(type_, kind_, ahead) do { scene(type_, 0, ahead); g.next_power = 1e9f; g.ob[0].kind = kind_; } while (0)
    ONE(OB_SEDAN, K_CRATE, 30); e = run(0, -1, false, 100);
    CHECK(g.state == ST_PLAY && (e & EV_SCRAPE) && (e & EV_SMASH) && g.police > 0, "a crate costs speed, not the car");
    ONE(OB_RAMP, K_RESCUE, 40); { Input z = { 0 }; game_step(&g, &z); rel = g.speed - TRAFFIC_SPEED; }
    g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.38f + 6, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.38f + 18.6f, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    roof = false;
    for (int i = 0; i < 160 && g.state == ST_PLAY; i++) { run(0, -1, false, 1); roof |= g.grounded && fabsf(g.y - TRUCK_H) < 0.01f; }
    CHECK(roof && g.state == ST_PLAY, "the tow truck throws the car onto the next roof");
    for (int j = 0; j < 2; j++) { /* the tanker's roof slides away under a careless driver, a careful one stays */
        ONE(OB_TRUCK, K_TANKER, 0); g.y = g.support = TRUCK_H; g.x = 0.3f;
        for (int i = 0; i < 45; i++) { g.ob[0].s = g.t; run(j ? (g.x > 0 ? -0.6f : 0.6f) : 0, -1, false, 1); }
        CHECK(j ? fabsf(g.x) < 0.8f && g.y > 3 : g.x > 0.8f, "tanker roof (%d): x %.2f y %.2f", j, g.x, g.y);
    }
    /* a trunk across the road: under it flat, over it with a jump, through it with the police behind */
    for (int l = 0; l < LANES; l++) {
        ONE(OB_SEDAN, K_LOG, 40); g.x = lane_x(l); e = run(0, -1, true, 120);
        CHECK(g.state == ST_PLAY && !(e & (EV_SCRAPE | EV_SMASH)) && g.t > 45, "flat under the trunk, lane %d", l);
        ONE(OB_SEDAN, K_LOG, 40); g.x = lane_x(l); e = run(0, -1, false, 100);
        CHECK(g.state == ST_PLAY && (e & EV_SCRAPE) && (e & EV_SMASH) && g.police > 0 && fabsf(g.x - lane_x(l)) < 0.5f, "a trunk brings the police, lane %d", l);
    }
    g.ob[1] = (Obstacle){ .type = OB_SEDAN, .kind = K_LOG, .s = g.t + 50 }; run(0, -1, false, 120);
    CHECK(g.state == ST_DEAD && g.end == END_BUSTED, "a second one too soon is an arrest, like the crates");
    /* taxis: they take a free lane, and stand still in it long before the player gets there */
    int swerved = 0;
    for (int k = 0; k < 60; k++) {
        ONE(OB_SEDAN, K_TAXI, 150 + (float)k); g.time = (float)(k * 5); g.ob[0].color = (u8)(k * 7); g.ob[0].x = lane_x(k % LANES); g.x = lane_x((k + 2) % LANES);
        float from = g.ob[0].x, still = 0;
        for (int i = 0; i < 900 && g.ob[0].type && g.ob[0].s > g.t; i++) {
            float was = g.ob[0].x; run(0, -1, false, 1);
            if (fabsf(g.ob[0].x - was) > 1e-4f) still = (g.ob[0].s - g.t) / (game_velocity(&g) - TRAFFIC_SPEED);
        }
        swerved += fabsf(g.ob[0].x - from) > LANE_W - 0.01f;
        CHECK(still > 1.0f && fabsf(g.ob[0].x) < ROAD_HALF && fabsf(g.ob[0].x - lane_x(lane_at(g.ob[0].x))) < 0.01f, "taxi %d still moves %.2f s before", k, still);
    }
    CHECK(swerved == 60, "taxis that change lane: %d", swerved);
    for (int side = 0; side < 2; side++) { /* never into a truck, nor where a jump over it would end in one */
        ONE(OB_SEDAN, K_TAXI, 150); g.ob[0].x = lane_x(1);
        g.ob[1] = (Obstacle){ .type = OB_TRUCK, .s = 150 + (side ? 25 : 0), .x = lane_x(0) }; g.ob[2] = (Obstacle){ .type = OB_TRUCK, .s = 150 + (side ? 30 : -8), .x = lane_x(2) };
        g.x = lane_x(3); run(0, -1, false, 150);
        CHECK(fabsf(g.ob[0].x - lane_x(1)) < 0.01f, "taxi stays between two trucks (%d)", side);
    }

    ONE(OB_TRUCK, K_SWEET, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD, "the van must be avoided");
    for (int k = 0; k < 40; k++) { /* crates are on the road at least 0.8 s before the player */
        scene(0, 0, 0); g.time = (float)k * 5; run(0, -1, false, 1);
        g.ob[0] = (Obstacle){ OB_SEDAN, 0, 0, g.t + 0.8f * (game_velocity(&g) - TRAFFIC_SPEED), 0, 0, K_CRATE, 0, 0, 0, 0, .brake_at = 0 };
        CHECK(crate_fall(&g, &g.ob[0]) >= 1, "crate still falling");
    }

    }

    /* qualities of the cars */
    CHECK(car_turn(CAR_HORIZON31) == 1 && car_score(CAR_HORIZON31) == 1 && car_coins(CAR_HORIZON31) == 1, "the first car is the reference");
    float first_high = 0;
    for (int c = share; c < CAR_COUNT; c += shares) {
        float high = 0, wide;
        int over = 0;
        #define CAR_SCENE(type, ahead) scene(type, 0, ahead); g.car = c
        CAR_SCENE(0, 0); g.next_power = 1e9f; run(1, -1, false, 15); wide = g.x;
        CAR_SCENE(0, 0); g.next_power = 1e9f;
        for (int i = 0; i < 60; i++) { run(0, i ? -1 : 0, false, 1); high = fmaxf(high, g.y); }
        for (int j = 0; j < 90; j++) { CAR_SCENE(OB_SEDAN, 40); run(0, j, false, 150); over += g.state == ST_PLAY; }
        CHECK(over >= 8, "%s must be able to jump a sedan, window %d steps", CARS[c].model, over);
        int high_over = 0; /* the estate with its loaded roof is the tallest */
        for (int j = 0; j < 90; j++) { CAR_SCENE(OB_SEDAN, 40); g.ob[0].kind = K_ESTATE; run(0, j, false, 150); high_over += g.state == ST_PLAY; }
        CHECK(high_over >= 8, "%s must be able to jump the estate, window %d steps", CARS[c].model, high_over);
        int log_over = 0;
        for (int j = 0; j < 90; j++) { CAR_SCENE(OB_SEDAN, 40); g.ob[0].kind = K_LOG; g.ob[0].color = 0; log_over += !(run(0, j, false, 150) & EV_SCRAPE); }
        CHECK(log_over >= 8, "%s must be able to jump a trunk, window %d steps", CARS[c].model, log_over);
        CAR_SCENE(0, 0); g.next_power = 1e9f;
        for (int k = 0; k < 100; k++) g.coin[k] = (Coin){ true, 1, g.t + 20 + (float)k, 0, 0.6f, false, false, 0, false };
        run(0, -1, false, 400);
        CHECK(g.picked == 100 && abs(g.coins - (int)lroundf(100 * car_coins(c))) <= 1, "%s coins %d of %d", CARS[c].model, g.coins, g.picked);
        double points = g.points; /* the same drive with the first car, whose score quality is 1: speed and coins counted, the factor once */
        CHECK(g.score == (int)points, "%s score %d", CARS[c].model, g.score);
        { double was = g.points; game_earn(&g, 1000); CHECK(fabs((g.points - was) / (1000 * g.speed * g.speed_mul / SPEED_START) - car_score(c)) < 0.001, "%s score x%.3f", CARS[c].model, (g.points - was) / 1000); }
        scene(0, 0, 0); g.car = CAR_HORIZON31; g.next_power = 1e9f;
        for (int k = 0; k < 100; k++) g.coin[k] = (Coin){ true, 1, g.t + 20 + (float)k, 0, 0.6f, false, false, 0, false };
        run(0, -1, false, 400);
        CHECK(g.points > 1000 && fabs(points / g.points - car_score(c)) < 0.001, "%s scores x%.3f", CARS[c].model, points / g.points);
        if (c == share) first_high = high;
        CHECK(high == first_high, "every car jumps like the first one, %s %.2f m", CARS[c].model, high);
        float alive = 0;
        for (int s = 1; s <= 30; s++) {
            memset(&g, 0, sizeof g); g.car = c; game_start(&g, (u32)s * 7919u, false);
            CHECK(g.car == c, "a new run keeps the car");
            for (int i = 0; i < 60 * 120 && g.state == ST_PLAY; i++) { Input in; bot_drive(&g, &in); game_step(&g, &in); }
            alive += g.time / 30;
        }
        printf("%-7s %-10s %d/%d/%d: %.2f m aside in 0.25 s, jumps %.2f m, sedan window %d, 1000 points give %d, 100 coins give %d, bot lasts %.0f/120 s\n", CARS[c].brand, CARS[c].model,
               CARS[c].turn, CARS[c].score, CARS[c].coins, wide, high, over, (int)lroundf(1000 * car_score(c)), (int)lroundf(100 * car_coins(c)), alive);
        CHECK(alive > 60, "%s is too hard to drive", CARS[c].model);
    }

    if (!share) {
    /* garage: savings, purchase, save file */
    remove("build/garage.txt"); remove("build/garage.new");
    garage_load("build", 5);
    CHECK(garage.owned == 1 && garage.coins == 0 && garage.paint[0] == 5 && garage.paint[CAR_R12] == 3, "first start keeps the paint of the older version");
    memset(&g, 0, sizeof g); game_init(&g, 3, 777); g.coins = 50;
    CHECK(!garage_bank(&g), "the demo of the title screen earns nothing");
    game_start(&g, 3, false); g.coins = 620;
    CHECK(garage_bank(&g) && !garage_bank(&g) && garage.coins == 620, "a run is paid once");
    CHECK(!garage_open(&g), "not while driving");

    /* wrenches: from the word, from the points of all runs, used to go on after a crash */
    garage.wrenches = garage.total = 0;
    scene(OB_TRUCK, 0, 30); g.next_power = 1e9f; g.won = 1; g.letters = 2; run(0, -1, false, 200);
    int had = garage.coins;
    g.coins = 10;
    CHECK(g.state == ST_DEAD && garage_bank(&g) && g.can_repair && garage.wrenches == 1 && garage.letters == 2 && garage.total == g.score, "the word is paid at the end of the run");
    CHECK(!garage_repair(&g) && garage.wrenches == 1, "not before the crash has been seen");
    { Input a = { 0 }; for (int i = 0; i < 90; i++) game_step(&g, &a); a.jump = true; game_step(&g, &a); }
    CHECK(g.state == ST_DEAD, "a late jump does not throw the run away");
    int score = g.score;
    g.ob[3] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 12, g.x, 0, 0, 0, 0, 0, 0, .brake_at = 0 };
    CHECK(garage_repair(&g) && garage.wrenches == 0 && g.state == ST_PLAY, "repaired");
    run(0, -1, false, 120);
    CHECK(g.state == ST_PLAY && g.score >= score && g.grounded && g.spin == 0, "goes on through what stood in the way");
    g.coins += 5; run(0, -1, false, 120); g.ob[4] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 40, g.x, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD && garage_bank(&g) && !garage_bank(&g) && garage.coins == had + 15 && garage.total == g.score, "coins and points are counted once each");
    CHECK(!g.can_repair && !garage_repair(&g), "no wrench left");
    garage.coins = WRENCH_PRICE + 7; garage_bank(&g); g.state_time = 1; /* no wrench, but the coins for one */
    CHECK(g.can_repair && !garage_repair(&g) && g.buy_sure && garage.coins == WRENCH_PRICE + 7 && g.state == ST_DEAD, "asks before taking 3000 coins");
    CHECK(garage_repair(&g) && garage.coins == 7 && garage.wrenches == 0 && g.state == ST_PLAY && !g.buy_sure, "bought and used at once");
    { Game keep = g; Garage had2 = garage; /* the next one costs twice as much in the same run, 3000 again in the next run and in the shop */
      for (int k = 1; k < 4; k++) {
          g.state = ST_DEAD; g.end = END_CRASH; g.state_time = 1; garage.coins = (WRENCH_PRICE << k) - 1; garage_bank(&g);
          CHECK(!g.can_repair && !garage_repair(&g), "wrench %d is dearer", k + 1);
          garage.coins = WRENCH_PRICE << k; garage_bank(&g); garage_repair(&g);
          CHECK(garage_repair(&g) && garage.coins == 0 && g.state == ST_PLAY, "wrench %d costs %d", k + 1, WRENCH_PRICE << k);
      }
      game_start(&g, 3, false); CHECK(garage_crash_price(&g) == WRENCH_PRICE, "a new run starts at 3000 again");
      g = keep; garage = had2; }
    run(0, -1, false, 120); g.ob[5] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 40, g.x, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; g.safe = 0; run(0, -1, false, 200);
    garage_bank(&g); g.state_time = 1; CHECK(g.state == ST_DEAD && !g.can_repair && !garage_repair(&g) && garage.coins < WRENCH_PRICE, "not enough coins for another");
    garage.coins = WRENCH_PRICE; garage.wrenches = 1; garage_bank(&g); g.state_time = 1;
    CHECK(garage_repair(&g) && garage.coins == WRENCH_PRICE && garage.wrenches == 0, "a wrench in stock goes first");
    g.state = ST_DEAD; garage.wrenches = 2; g.end = END_BUSTED; garage_bank(&g);
    CHECK(!g.can_repair, "a wrench does not help against the police");
    garage.wrenches = 0; garage.total = garage_milestone(0) - 1; game_start(&g, 3, false); g.score = garage_milestone(1); garage_bank(&g);
    CHECK(garage.wrenches == 2 && g.milestones == 2 && garage.total == garage_milestone(0) - 1 + garage_milestone(1), "two milestones in one run: %d", garage.wrenches);
    garage.wrenches = WRENCH_MAX; CHECK(!garage_add_wrench(1) && garage.wrenches == WRENCH_MAX, "the box is full");
    /* the word once a day */
    garage.word_day = 0; garage.wrenches = 0; garage_test_day = 20251231; g.word_done = false;
    garage_daily(&g); CHECK(!g.word_done, "letters today");
    game_start(&g, 9, false); g.won = 1; garage_test_day = 20260101; /* past midnight */ garage_bank(&g);
    CHECK(garage.wrenches == 1 && garage.word_day == 20251231, "counts for the day the run started");
    garage_daily(&g); CHECK(!g.word_done, "new letters the next day");
    game_start(&g, 9, false); g.won = 1; garage_bank(&g); garage_daily(&g); CHECK(g.word_done && garage.word_day == 20260101, "once a day");
    game_start(&g, 9, false); CHECK(g.word_done && !g.won, "the next run of the same day knows");
    { int letters = 0; for (int i = 0; i < 60 * 60 && g.state == ST_PLAY; i++) { Input in; bot_drive(&g, &in); game_step(&g, &in); for (int k = 0; k < MAX_POWER; k++) letters += g.power[k].type == PW_LETTER; }
      CHECK(!letters, "no letters until tomorrow"); }
    garage_save("build"); garage.word_day = 0; garage_load("build", 0); garage_daily(&g); CHECK(g.word_done, "still known after the console was switched off");
    garage_test_day = 20260102; garage_daily(&g); CHECK(!g.word_done, "back at midnight");
    garage_test_day = 0; garage_daily(&g); CHECK(garage.run_day > 20250000 && garage.run_day < 21000000, "the clock: %d", garage.run_day);
    garage.wrenches = 7; garage.letters = 4; garage.total = 123456; garage_save("build"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
    CHECK(garage.wrenches == 7 && garage.letters == 4 && garage.total == 123456, "wrenches, letters and points are saved");
    garage.coins = 620;
    game_init(&g, 3, 777);
    g.state = ST_TITLE;
    CHECK(garage_open(&g) && garage_act(&g, GA_LEFT) == 0 && garage.shown == CAR_COP, "goes round to the challenge cars");
    { Garage keep = garage; /* they are won, never sold */
      garage.coins = 9999; garage.owned = 1; stamps_reset(); /* the runs above have filled some of the book */
      for (int c = CAR_T86; c <= CAR_COP; c++) {
          int need, win = CARS[c].win, paint = garage.paint[c], livery = garage.livery[c];
          char s[48]; garage_feat_text(win, s, sizeof s);
          garage.shown = c; garage.note = NOTE_NONE;
          CHECK(win && garage_mystery(c) && garage_feat(win, &need) == 0 && need > 0 && s[0], "a feat to do: %s", s);
          for (int k = 0; k < 3; k++) garage_act(&g, GA_OK);
          CHECK(!garage_owns(c) && garage.coins == 9999 && garage_note(&g) == NOTE_LOCKED, "not for sale");
          garage_act(&g, GA_DRIVE); garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_LIVERY); garage_act(&g, GA_COMPARE);
          CHECK(g.state == ST_GARAGE && !garage.compare && garage.paint[c] == paint && garage.livery[c] == livery, "nothing else to do with it");
          garage_test_feat[win] = need - 1; g.state = ST_TITLE; garage_open(&g); CHECK(!need || !garage_owns(c), "not yet");
          garage_test_feat[win] = need; g.state = ST_TITLE; garage_open(&g);
          CHECK(garage_owns(c) && garage.shown == c && garage_fresh() < 0 && garage.car == CAR_HORIZON31 && garage.coins == 9999, "won, and shown first");
          CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.car == c, "and driven"); garage.car = 0;
          garage_test_feat[win] = 0; g.state = ST_TITLE; garage_open(&g); CHECK(garage_owns(c), "for good");
      }
      garage.owned = 1; garage.shaken = 48; game_start(&g, 3, false); g.shaken = 1; garage_bank(&g); CHECK(!garage_owns(CAR_COP), "49 patrols");
      g.shaken = 2; CHECK(garage_bank(&g) && garage_owns(CAR_COP) && garage_fresh() == CAR_COP, "the 50th wins the patrol car at the end of the run");
      g.state = ST_TITLE; garage_open(&g); CHECK(garage.shown == CAR_COP && garage_fresh() < 0 && garage_note(&g) == NOTE_BOUGHT, "and the garage opens on it");
      garage.owned = 1; garage.coins = 0; for (int c = 0; c < CAR_COUNT; c++) if (!CARS[c].win) garage.owned |= 1u << c;
      CHECK(garage_goal() == -1, "no coins to save for them");
      garage = keep; g.car = garage.car; g.state = ST_GARAGE; for (int k = 0; k < 3; k++) garage_act(&g, GA_LEFT);
      CHECK(garage.shown == CAR_HORIZON33, "then the dearest"); }
    { u32 seen = 0; int c = CAR_COP, last = -1;
      for (int i = 0; i < CAR_COUNT; i++) { c = car_step(c, 1); CHECK((CARS[c].win ? i >= CAR_COUNT - 3 : CARS[c].price >= last) && car_place(c) == i && car_step(car_step(c, 1), -1) == c, "by price: %s", CARS[c].key); last = CARS[c].price; seen |= 1u << c; }
      CHECK(seen == (1u << CAR_COUNT) - 1, "every car once"); }
    { Garage keep = garage; /* the arrows of the title screen: the cars that were bought, by price as well */
      garage.owned = 1u << CAR_HORIZON31 | 1u << CAR_HORIZON33 | 1u << CAR_HORIZON34 | 1u << CAR_LADY | 1u << CAR_XNS; garage.car = CAR_HORIZON31; g.state = ST_TITLE;
      static const int WANT[5] = { CAR_LADY, CAR_HORIZON34, CAR_XNS, CAR_HORIZON33, CAR_HORIZON31 };
      for (int i = 0; i < 5; i++) { garage_act(&g, GA_RIGHT); CHECK(garage.car == WANT[i], "title screen by price: %s", CARS[garage.car].key); }
      for (int i = 3; i >= 0; i--) { garage_act(&g, GA_LEFT); CHECK(garage.car == WANT[i], "and back: %s", CARS[garage.car].key); }
      garage = keep; g.car = garage.car; g.state = ST_GARAGE; }
    garage_act(&g, GA_OK);
    CHECK(garage.owned == 1 && garage_note(&g) == NOTE_POOR, "not enough coins");
    garage_act(&g, GA_DRIVE);
    CHECK(g.state == ST_GARAGE && garage_note(&g) == NOTE_LOCKED, "cannot drive what is not bought");
    for (int k = 0; k < 5; k++) garage_act(&g, GA_RIGHT); /* past the challenge cars and the first one */
    garage_act(&g, GA_OK);
    CHECK(garage.coins == 620 && garage_note(&g) == NOTE_SURE, "asks before buying");
    garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_OK);
    CHECK(garage.coins == 620, "doing something else cancels the purchase");
    CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.coins == 120 && garage_owns(CAR_MINIMO) && garage.car == CAR_MINIMO, "bought");
    garage_act(&g, GA_OK);
    CHECK(garage.coins == 120, "never paid twice");
    garage.livery[CAR_MINIMO] = 4;
    CHECK(garage_act(&g, GA_DRIVE) == GR_SAVE && g.state == ST_PLAY && g.car == CAR_MINIMO && g.best == 777, "drives the new car, the record stays");
    CHECK(garage_save("build") && garage_save("build"), "saves over an older file");
    Garage was = garage;
    memset(&garage, 0, sizeof garage); garage_load("build", 0);
    CHECK(garage.coins == 120 && garage.owned == was.owned && garage.car == CAR_MINIMO && !memcmp(garage.paint, was.paint, CAR_COUNT) && garage.livery[CAR_MINIMO] == 4, "save file");
    rename("build/garage.txt", "build/garage.new"); garage_load("build", 0);
    CHECK(garage.coins == 120, "power lost while saving");
    CHECK(garage_touch(5, 50) == GA_LEFT && garage_touch(315, 50) == GA_RIGHT && garage_touch(GB_PAINT_X + 3 * GB_PAINT_STEP + 5, GB_PAINT_Y + 5) == GA_PAINT + PAINT_LIST[3] &&
          garage_touch(200, 215) == GA_OK && garage_touch(50, 215) == GA_BACK && garage_touch(160, 120) == GA_NONE, "touch");
    garage.shown = CAR_R12; g.state = ST_GARAGE;
    CHECK(garage_touch(160, GB_LIVERY_Y + 5) == GA_LIVERY && garage_act(&g, GA_LIVERY) == GR_REPAINT && garage.livery[CAR_R12] == 1, "livery by touch");
    for (int i = 1; i < LIVERY_COUNT; i++) garage_act(&g, GA_LIVERY);
    CHECK(garage.livery[CAR_R12] == 0 && garage.livery[CAR_MINIMO] == 4, "liveries go round, one per car");
    { Garage keep = garage; /* the comparison */
      garage.owned = 1u << CAR_HORIZON31 | 1u << CAR_MINIMO; garage.car = garage.shown = CAR_HORIZON31; g.state = ST_GARAGE; garage.coins = 800;
      CHECK(garage_touch(GB_CMP_X + 5, GB_CMP_Y + 5) == GA_NONE && !garage_act(&g, GA_COMPARE) && !garage.compare, "a car is not compared with itself");
      for (int k = 0; k < 4; k++) garage_act(&g, GA_LEFT); /* past the challenge cars */
      CHECK(garage_touch(GB_CMP_X + 5, GB_CMP_Y + 5) == GA_COMPARE && !garage_act(&g, GA_COMPARE) && garage.compare, "opens");
      garage_act(&g, GA_RIGHT); CHECK(garage.shown == CAR_MINIMO, "the player's own car is passed over");
      garage_act(&g, GA_LEFT); CHECK(garage.shown == CAR_HORIZON33 && garage.compare, "both ways");
      CHECK(garage_touch(10, 50) == GA_LEFT && garage_touch(150, 50) == GA_RIGHT && garage_touch(200, 215) == GA_OK && garage_touch(50, 215) == GA_BACK && garage_touch(160, GB_LIVERY_Y + 5) == GA_NONE && garage_touch(180, 5) == GA_NONE, "touch");
      int paint = garage.paint[CAR_HORIZON33], livery = garage.livery[CAR_HORIZON33];
      garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_LIVERY); CHECK(garage.paint[CAR_HORIZON33] == paint && garage.livery[CAR_HORIZON33] == livery, "no colours there");
      CHECK(!garage_act(&g, GA_DRIVE) && garage.compare && garage_note(&g) == NOTE_LOCKED, "not without buying it");
      garage_act(&g, GA_RIGHT); garage_act(&g, GA_RIGHT); CHECK(garage.shown == CAR_R12 && !garage_act(&g, GA_OK) && garage.compare && garage_note(&g) == NOTE_SURE, "asks first");
      CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.car == CAR_R12 && garage.coins == 0 && !garage.compare, "bought, and back to the garage");
      garage_act(&g, GA_LEFT); garage_act(&g, GA_COMPARE); CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.car == CAR_MINIMO && !garage.compare, "selected");
      garage_act(&g, GA_RIGHT); garage_act(&g, GA_COMPARE); garage_act(&g, GA_BACK); CHECK(!garage.compare && g.state == ST_GARAGE, "back to the garage, not to the title");
      garage_act(&g, GA_COMPARE); garage_act(&g, GA_SWAP); CHECK(!garage.compare && garage.wardrobe, "next page"); garage_act(&g, GA_BACK);
      garage_act(&g, GA_COMPARE); CHECK(garage_act(&g, GA_DRIVE) == GR_SAVE && !garage.compare && g.state == ST_PLAY, "drives it");
      garage = keep; g.car = garage.car; g.state = ST_GARAGE; }
    garage.livery[CAR_BITE] = 200; garage_save("build"); garage_load("build", 0);
    CHECK(garage.livery[CAR_BITE] == 0, "a livery this version does not know is left out");

    { Garage keep = garage; int n = garage_prize_count(), seen = 0; /* the capsules */
      memset(&garage, 0, sizeof garage); garage.owned = garage.clothes = 1;
      CHECK(garage_capsule_price() == 500, "the first one is near");
      game_init(&g, 3, 777); game_start(&g, 3, false); g.coins = 499; garage_bank(&g); CHECK(!garage.capsules && garage.capsule_coins == 499, "almost");
      g.coins = 500; garage_bank(&g); garage_bank(&g); CHECK(garage.capsules == 1 && garage.capsule_coins == 0 && garage_capsule_price() == 750 && garage.coins == 500, "won, and the coins stay");
      g.coins += 750 + 1000 + 5; garage_bank(&g); CHECK(garage.capsules == 3 && garage.capsule_coins == 5, "several in one run");
      g.demo = true; g.coins += 9999; garage_bank(&g); CHECK(garage.capsules == 3, "not in the demo"); g.demo = false; g.coins = g.banked;
      g.state = ST_TITLE; garage_open(&g); for (int k = 0; k < 4; k++) garage_act(&g, GA_SWAP);
      CHECK(garage.gacha && !garage.tools && !garage.wardrobe && !garage.compare, "the last page");
      garage.capsules = n + 2;
      for (int k = 0; k < n; k++) {
          int coins = garage.coins; bool had[32]; for (int i = 0; i < n; i++) had[i] = garage_prize_owned(i);
          g.ui_events = 0;
          CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.prize >= 0 && !had[garage.prize] && garage_prize_owned(garage.prize) && garage.coins == coins, "never twice the same");
          seen |= 1 << garage.prize;
          int left = garage.capsules; garage_act(&g, GA_NONE); CHECK(!(g.ui_events & EV_POWER), "no sound before it opens");
          if (k & 1) garage_act(&g, GA_OK); else g.state_time += CAPSULE_SHOW + 0.01f;
          CHECK(garage.capsules == left && garage_opening(&g) >= CAPSULE_SHOW, "the show ends, or is cut short");
          garage_act(&g, GA_NONE); CHECK(g.ui_events & EV_POWER, "then the sound"); g.ui_events = 0; garage_act(&g, GA_NONE); CHECK(!g.ui_events, "once");
      }
      CHECK(seen == (1 << n) - 1 && garage_prizes_owned() == n, "everything can be won");
      { int coins = garage.coins; garage_act(&g, GA_OK); CHECK(garage.prize == -1 && garage.coins == coins + CAPSULE_COINS && garage.capsules == 1, "then coins"); }
      garage.capsule_coins = 77; garage_save("build"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
      CHECK(garage.capsules == 1 && garage.capsule_coins == 77 && garage.capsules_won == 3 && garage_prizes_owned() == n, "saved: %d %d %d %d", garage.capsules, garage.capsule_coins, garage.capsules_won, garage_prizes_owned());
      g.state = ST_TITLE; garage_open(&g); for (int k = 0; k < 4; k++) garage_act(&g, GA_SWAP);
      garage.capsules = 0; CHECK(!garage_act(&g, GA_OK) && !garage.opened, "nothing to open");
      CHECK(!garage_act(&g, GA_SWAP) && !garage.gacha && !garage.wardrobe, "round to the cars"); for (int k = 0; k < 4; k++) garage_act(&g, GA_SWAP);
      garage_act(&g, GA_BACK); CHECK(!garage.gacha && g.state == ST_GARAGE, "back"); for (int k = 0; k < 4; k++) garage_act(&g, GA_SWAP);
      CHECK(garage_act(&g, GA_DRIVE) == GR_SAVE && !garage.gacha && g.state == ST_PLAY, "drives from there");
      garage.capsules = 0; garage.capsules_won = 0; garage.capsule_coins = 0; g.coins = 0; g.banked = 0; g.coins = 9000000; garage_bank(&g);
      CHECK(garage.capsules == CAPSULE_MAX && garage_capsule_price() == 3250 && garage.capsule_coins <= 3250, "the box can be full");
      garage = keep; g.car = garage.car; g.state = ST_GARAGE; }
    { /* a save of the version published on 26 December 2026, where the second quality was the jump: everything stays */
        enum { PUBLISHED = 22 };
        static const char *const KEYS[PUBLISHED] = { "horizon31", "minimo", "r12", "p520", "bite", "matata", "horizon32", "horizon33", "horizon34", "raven", "lady",
            "pesto", "b112", "dorito", "space", "gto", "b119", "gt45", "coach", "b53", "soul", "xns" };
        FILE *f = fopen("build/garage.txt", "w");
        fputs("coins 4321\ndrive space\n", f);
        for (int i = 0; i < PUBLISHED; i++) fprintf(f, "car %s %d %d %d\n", KEYS[i], i % 3 != 1, (i * 4 + 1) % 15, i % LIVERY_COUNT);
        fputs("wear uniform\noutfit uniform\nwrenches 3\nletters 2\nword 20261226\ntotal 98765\nvolume 5 4 3\nend\n", f); fclose(f);
        remove("build/garage.new"); memset(&garage, 0, sizeof garage);
        for (int again = 0; again < 2; again++) { /* read, then written by this version and read again */
            garage_load("build", 0);
            CHECK(garage.coins == 4321 && garage.car == CAR_SPACE && garage.wrenches == 3 && garage.total == 98765, "published save");
            for (int i = 0; i < PUBLISHED; i++) CHECK(garage_owns(i) == (i % 3 != 1) && garage.paint[i] == paint_of(i, (i * 4 + 1) % 15) && garage.livery[i] == i % LIVERY_COUNT, "published save: %s", KEYS[i]);
            CHECK(garage_save("build"), "saved again");
        }
    }

    /* wardrobe */
    FILE *old = fopen("build/garage.txt", "w"); /* as written by the version before it */
    fputs("coins 2600\ndrive bite\ncar horizon31 1 2 1\ncar bite 1 9 3\ncar r12 0 4 0\nend\n", old); fclose(old);
    remove("build/garage.new");
    garage_load("build", 0);
    CHECK(garage.coins == 2600 && garage.owned == (1u << CAR_HORIZON31 | 1u << CAR_BITE) && garage.car == CAR_BITE && garage.paint[CAR_HORIZON31] == 2 &&
          garage.livery[CAR_BITE] == 3 && garage.clothes == 1 && garage.outfit == OUT_UNIFORM, "an older save keeps cars, colours and coins");
    game_init(&g, 3, 777); garage_open(&g);
    garage_act(&g, GA_SWAP);
    CHECK(garage.wardrobe && garage_outfit() == OUT_UNIFORM, "opens on what she wears");
    garage_act(&g, GA_LEFT); garage_act(&g, GA_LEFT); garage_act(&g, GA_OK); /* past the mystery outfit */
    CHECK(garage_outfit() == OUTFITS_SOLD - 1 && garage_note(&g) == NOTE_POOR && garage.clothes == 1, "the last outfit is too dear");
    for (int o = 0; o < OUTFIT_COUNT; o++) { /* up and down stay in the column and come back, also with a half empty last row */
        int n = 0;
        garage_act(&g, GA_OUTFIT + o);
        do { garage_act(&g, GA_PAINT_NEXT); n++; } while (garage.tried != o && garage.tried % 2 == o % 2 && n < 20);
        CHECK(garage.tried == o && n == (OUTFIT_COUNT + 1 - o % 2) / 2, "down goes round the column");
        garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_PAINT_PREV);
        CHECK(garage.tried == o, "up undoes down");
    }
    garage_act(&g, GA_OUTFIT + OUT_MAID); garage_act(&g, GA_OK);
    CHECK(garage.coins == 2600 && garage_note(&g) == NOTE_SURE, "asks before buying clothes");
    garage_act(&g, GA_LIVERY); garage_act(&g, GA_OK);
    CHECK(garage.coins == 2600 && garage.livery[CAR_BITE] == 3, "another button cancels, and does not touch the car");
    CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.coins == 600 && garage.outfit == OUT_MAID, "outfit bought and worn");
    garage_act(&g, GA_OUTFIT + OUT_IDOL); garage_act(&g, GA_BACK);
    CHECK(g.state == ST_GARAGE && !garage.wardrobe && garage_outfit() == OUT_MAID, "trying on is not wearing");
    garage_act(&g, GA_RIGHT); garage_act(&g, GA_SWAP); garage_act(&g, GA_OUTFIT + OUT_UNIFORM); garage_act(&g, GA_DRIVE);
    CHECK(g.state == ST_PLAY && g.car == CAR_BITE && garage_outfit() == OUT_UNIFORM, "drives off in the owned outfit and car");
    garage.outfit = OUT_MAID; garage_save("build"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
    CHECK(garage.coins == 600 && garage.clothes == (1u << OUT_UNIFORM | 1u << OUT_MAID) && garage.outfit == OUT_MAID && garage_owns(CAR_BITE) && garage.livery[CAR_BITE] == 3, "clothes are saved with the cars");
    garage.clothes |= 1u << OUT_KIMONO | 1u << OUT_RABBIT; garage.outfit = OUT_RABBIT; garage_save("build"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
    CHECK(garage.clothes == (1u << OUT_UNIFORM | 1u << OUT_MAID | 1u << OUT_KIMONO | 1u << OUT_RABBIT) && garage.outfit == OUT_RABBIT, "kimono and bunny girl are saved");
    garage.clothes &= ~(1u << OUT_KIMONO | 1u << OUT_RABBIT); garage.outfit = OUT_MAID;
    CHECK(garage_touch(GB_SWAP_X + 5, 10) == GA_SWAP && garage_touch(160, GB_LIVERY_Y + 5) == GA_LIVERY, "touch, cars");
    garage.wardrobe = true;
    CHECK(garage_touch(20, 45) == GA_OUTFIT && garage_touch(300, 120) == GA_OUTFIT + OUT_PRINCESS && garage_touch(20, 150) == GA_OUTFIT + OUT_KIMONO && garage_touch(300, 150) == GA_OUTFIT + OUT_RABBIT && garage_touch(20, 180) == GA_OUTFIT + OUT_CAPYBARA && garage_touch(300, 180) == GA_OUTFIT + OUT_CAPYBARA && garage_touch(200, 215) == GA_OK, "touch, clothes");
    garage.wardrobe = false;

    /* the album behind the wardrobe: an outfit bought gives its card, all of them the secret one */
    { u32 clothes = garage.clothes; int outfit = garage.outfit, coins = garage.coins;
      garage.clothes = 1; garage.outfit = 0; garage.coins = 1000000; garage.card_new = 0;
      game_init(&g, 3, 777); garage_open(&g); garage_act(&g, GA_ALBUM); CHECK(!garage.album, "the album opens from the wardrobe only");
      garage_act(&g, GA_SWAP); garage_act(&g, GA_ALBUM);
      CHECK(garage.album && garage.card == garage.tried && garage_cards() == 1 && garage_has_card(0) && !garage_has_card(1) && !garage_has_card(CARD_SECRET), "the first card only");
      garage_act(&g, GA_RIGHT); CHECK(garage.card == 1 && garage.tried == 0, "the card turns, not the outfit");
      garage_act(&g, GA_OK); CHECK(!garage.album && !garage.album_big && garage.wardrobe && garage.tried == 1, "a locked card leads to its outfit");
      garage_act(&g, GA_OUTFIT + OUT_CAPYBARA); CHECK(garage.tried == OUT_CAPYBARA && garage_hidden(OUT_CAPYBARA), "the mystery outfit is there from the start");
      garage_act(&g, GA_OK); CHECK(!garage_act(&g, GA_OK) && garage.coins == 1000000 && garage.outfit == 0 && garage.clothes == 1, "but it is not for sale");
      for (int o = 1; o < OUTFITS_SOLD; o++) {
          CHECK(!garage_has_card(CARD_SECRET) && garage_hidden(OUT_CAPYBARA), "the secret card waits for all the others");
          garage_act(&g, GA_OUTFIT + o); garage_act(&g, GA_OK); garage_act(&g, GA_OK);
          CHECK(garage_has_card(o) && (garage.card_new >> o & 1), "a new card with the outfit");
      }
      CHECK(garage_has_card(CARD_SECRET) && garage_cards() == OUTFITS_SOLD && !garage_hidden(OUT_CAPYBARA) && (garage.card_new >> CARD_SECRET & 1), "all the cards give the secret one");
      { int had = garage.coins; garage_act(&g, GA_OUTFIT + OUT_CAPYBARA);
        CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.outfit == OUT_CAPYBARA && garage.coins == had, "the capybara comes with the secret card, for nothing");
        Garage kept = garage; u32 all = garage.clothes;
        CHECK(garage_save("build"), "saved"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
        CHECK(garage.clothes == all && all == CLOTHES_SOLD && garage.outfit == OUT_CAPYBARA && garage_has_card(CARD_SECRET), "and is still worn the next day");
        garage.clothes &= ~(1u << OUT_IDOL); garage_save("build"); garage_load("build", 0);
        CHECK(garage.outfit == OUT_UNIFORM && garage_hidden(OUT_CAPYBARA), "a save without all the outfits does not give it");
        FILE *old = fopen("build/garage.txt", "w"); fputs("coins 5\nwear kimono\n", old); for (int o = 0; o < OUTFITS_SOLD; o++) fprintf(old, "outfit %s\n", OUTFITS[o].key); fputs("end\n", old); fclose(old);
        garage_load("build", 0); CHECK(garage.coins == 5 && garage.outfit == OUT_KIMONO && garage_has_outfit(OUT_CAPYBARA), "a save of the version before, complete: it is there at once");
        garage = kept; }
      garage_act(&g, GA_ALBUM);
      for (int i = 0; i < CARD_COUNT; i++) garage_act(&g, GA_RIGHT);
      CHECK(!garage.card_new, "every card was looked at");
      for (int i = 0; i < OUTFITS_SOLD; i++) { garage_act(&g, GA_CARD + i); garage_act(&g, GA_PAINT_NEXT); CHECK(garage.card != i && garage.card < OUTFITS_SOLD, "the other row"); garage_act(&g, GA_PAINT_NEXT); CHECK(garage.card == i, "and back"); }
      CHECK(garage_touch(GB_ALB_SECRET_X + 5, GB_ALB_SECRET_Y + 5) == GA_CARD + CARD_SECRET && garage_touch(GB_ALB_X + GB_ALB_STEP_X + 3, GB_ALB_Y + GB_ALB_STEP_Y + 3) == GA_CARD + GB_ALB_COLS + 1, "touch, cards");
      CHECK(garage_act(&g, GA_SAVE_CARD) == GR_CARD, "the last card, won, can be saved"); garage_card_saved(&g, 2); CHECK(garage.saved == 2 && garage.saved_until > g.state_time, "and the player is told");
      CHECK(garage_touch(GB_ALBUM_X + 9, GB_BUTTON_Y + 5) == GA_SAVE_CARD && garage_touch(GB_WEAR_OK_X + 9, GB_BUTTON_Y + 5) == GA_OK, "touch, save and large");
      garage_act(&g, GA_CARD + CARD_SECRET); garage.clothes &= ~2u; CHECK(!garage_act(&g, GA_SAVE_CARD), "the secret card only once it is won");
      garage_act(&g, GA_CARD + 1); CHECK(!garage_act(&g, GA_SAVE_CARD) && garage_touch(GB_ALBUM_X + 9, GB_BUTTON_Y + 5) != GA_SAVE_CARD, "nor a locked one"); garage.clothes |= 2;
      garage_act(&g, GA_CARD + 2); garage_act(&g, GA_OK); CHECK(garage.album_big && garage_touch(5, 5) == GA_BACK, "large");
      garage.clothes = 1 | 4; garage_act(&g, GA_RIGHT); CHECK(garage.card == 0 && garage.album_big, "large: only the cards that are won");
      garage_act(&g, GA_BACK); CHECK(garage.album && !garage.album_big, "small again");
      garage_act(&g, GA_BACK); CHECK(!garage.album && garage.wardrobe, "back to the wardrobe"); garage_act(&g, GA_ALBUM);
      garage_act(&g, GA_DRIVE); CHECK(g.state == ST_PLAY && !garage.album && !garage.wardrobe, "to the road from the album");
      /* a card just won turns over in large, where the platform can draw it */
      garage_has_pictures = true; garage.clothes = ((1u << OUTFIT_COUNT) - 1) & ~6u; garage.coins = 1000000; garage.card_new = 0;
      game_init(&g, 3, 777); garage_open(&g); garage_act(&g, GA_SWAP);
#define WAIT(s) for (float end = g.state_time + (s); g.state_time < end;) { game_step(&g, &(Input){ 0 }); garage_act(&g, GA_NONE); }
      for (int o = 1; o < 3; o++) {
          garage_act(&g, GA_OUTFIT + o); garage_act(&g, GA_OK); CHECK(!garage.reveal, "not before it is paid");
          CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.reveal == 1 && garage.card == o && !garage.turned && garage_has_card(o) && garage.outfit == o, "the card is won at once, its back comes first");
          garage_act(&g, GA_OK); CHECK(garage.reveal == 1, "one press too many does not pass the show");
          if (o == 2) { WAIT(1.0f); CHECK(!garage.turned, "not yet"); WAIT(0.4f); CHECK(garage.turned && !(garage.card_new >> o & 1), "it shows its face"); }
          else WAIT(0.5f);
          CHECK(garage_touch(160, 100) == GA_BACK, "a touch passes it");
          if (o == 1) { garage_act(&g, GA_DRIVE); CHECK(!garage.reveal && !garage.album && garage.wardrobe && g.state == ST_GARAGE && garage.card_new == 2, "passed: back to the wardrobe, the card waits in the album"); }
      }
      garage_act(&g, GA_LEFT); CHECK(garage.reveal == 2 && garage.card == CARD_SECRET && !garage.turned, "the last outfit brings the secret card");
      WAIT(2.5f); CHECK(garage.turned && garage.reveal == 2, "which turns over too");
      garage_act(&g, GA_SWAP); CHECK(!garage.reveal && !garage.turned && !garage.album && garage.wardrobe && garage_outfit() == 2, "then the wardrobe");
      garage_has_pictures = false;
#undef WAIT
      garage.clothes = clothes; garage.outfit = outfit; garage.coins = coins; garage.card_new = 0; }

    /* the best score is beaten: her face takes the place of the ordinary result, and never holds the player back */
    { int end[2] = { END_CRASH, END_BUSTED };
      for (int k = 0; k < 4; k++) {
          int old = k < 2 ? 5000 : k == 2 ? BEST_LEAST - 1 : 50000;
          game_init(&g, 3, old); game_start(&g, 5, false);
          g.state = ST_DEAD; g.end = (u8)end[k & 1]; g.state_time = 0; g.score = 9000; game_record(&g);
          CHECK(game_record_beaten(&g) == (k < 2), "her face: only for a score that beats a real one");
          Input go = { .start = true }, none = { 0 };
          int n = 0; while (g.state == ST_DEAD && n < 200) { game_step(&g, g.state_time > 1 ? &go : &none); n++; }
          CHECK(n <= 63 && g.state == ST_PLAY && !game_record_beaten(&g), "a new run one second after the accident, as before");
      } }

    /* wrenches for sale: the third page */
    game_init(&g, 3, 777); garage_open(&g);
    garage.coins = 2 * WRENCH_PRICE + 7; garage.wrenches = 0; int owned = (int)garage.owned;
    garage_act(&g, GA_SWAP); garage_act(&g, GA_SWAP);
    CHECK(garage.tools && !garage.wardrobe && garage_touch(160, 120) == GA_NONE && garage_touch(200, 215) == GA_OK, "third page");
    garage_act(&g, GA_LEFT); garage_act(&g, GA_LIVERY); garage_act(&g, GA_PAINT + 1);
    CHECK(garage_act(&g, GA_OK) == 0 && garage.wrenches == 0, "asks before selling a wrench");
    CHECK(garage_act(&g, GA_OK) == GR_SAVE && garage.wrenches == 1 && garage.coins == WRENCH_PRICE + 7, "a wrench bought");
    garage_act(&g, GA_OK); garage_act(&g, GA_OK); garage_act(&g, GA_OK); garage_act(&g, GA_OK);
    CHECK(garage.wrenches == 2 && garage.coins == 7 && garage_note(&g) == NOTE_POOR && (int)garage.owned == owned, "they stack, until the coins run out");
    garage.wrenches = WRENCH_MAX; garage.coins = 9 * WRENCH_PRICE; garage_act(&g, GA_OK); garage_act(&g, GA_OK);
    CHECK(garage.wrenches == WRENCH_MAX && garage.coins == 9 * WRENCH_PRICE, "a full box costs nothing");
    CHECK(garage_act(&g, GA_SWAP) == GR_REPAINT && garage.tuning && !garage.tools && !garage.wardrobe, "fourth page");
    CHECK(garage_act(&g, GA_SWAP) == GR_REPAINT && garage.gacha && !garage.tuning, "then the capsules");
    garage_act(&g, GA_SWAP);
    CHECK(g.state == ST_GARAGE && !garage.tuning && !garage.tools && !garage.gacha && !garage.wardrobe, "back to the cars");
    garage.wrenches = 0;

    /* tuning: the fourth page */
    garage.owned = 1u << CAR_HORIZON31 | 1u << CAR_BITE; garage.car = g.car = CAR_BITE; garage.shown = CAR_XNS; garage.coins = 5000;
    for (int i = 0; i < 3; i++) garage_act(&g, GA_SWAP);
    CHECK(garage.tuning && garage.shown == CAR_BITE && garage_touch(20, GB_PART_Y + 5) == GA_PART && garage_touch(100, GB_PART_Y + GB_PART_STEP + 5) == GA_PART + 4 &&
          garage_touch(305, GB_PART_Y + 3 * GB_PART_STEP + 5) == GA_PART + 11 && garage_touch(200, 215) == GA_OK, "it shows the player's own car; touch");
    garage_act(&g, GA_LEFT); CHECK(garage.trying[PART_RIMS] == RIMS_COUNT - 1 && garage_part(PART_RIMS, CAR_BITE) == RIMS_COUNT - 1 && garage_part(PART_RIMS, CAR_HORIZON31) == 0, "rims tried on, round and round");
    garage_act(&g, GA_PAINT_NEXT); CHECK(garage.row == PART_WING && garage_part(PART_RIMS, CAR_BITE) == 0, "what is not bought comes off");
    CHECK(garage_act(&g, GA_PART + 3 * PART_WING + 2) == GR_REPAINT && garage.trying[PART_WING] == WING_DUCK, "by touch");
    CHECK(garage_act(&g, GA_OK) == 0 && garage.coins == 5000 && garage_note(&g) == NOTE_SURE, "asks first");
    CHECK(garage_act(&g, GA_OK) == (GR_REPAINT | GR_SAVE) && garage.coins == 5000 - PARTS[PART_WING][WING_DUCK].price && garage.fit[CAR_BITE][PART_WING] == WING_DUCK && garage.fit[CAR_HORIZON31][PART_WING] == 0, "bought, and fitted to this car alone");
    CHECK(garage_act(&g, GA_OK) == 0 && garage.coins == 4200, "never paid twice");
    garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_PART + 3 * PART_CHARM + 2); garage_act(&g, GA_OK); garage_act(&g, GA_OK);
    CHECK(garage.charm == CHARM_SAFETY && g.charm == CHARM_SAFETY && garage.coins == 2200, "a charm");
    garage_act(&g, GA_RIGHT); garage_act(&g, GA_OK); garage_act(&g, GA_OK);
    CHECK(garage.charm == CHARM_SAFETY && garage.coins == 2200 && garage_note(&g) == NOTE_POOR, "too dear");
    CHECK(garage_act(&g, GA_DRIVE) == (GR_REPAINT | GR_SAVE) && !garage.tuning && g.state == ST_PLAY && g.charm == CHARM_SAFETY && garage_part(PART_CHARM, 0) == CHARM_SAFETY, "drives off with it");
    game_init(&g, 3, 777); garage_open(&g); garage.car = garage.shown = CAR_HORIZON31;
    for (int i = 0; i < 3; i++) garage_act(&g, GA_SWAP);
    garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_RIGHT);
    CHECK(garage_act(&g, GA_OK) == (GR_REPAINT | GR_SAVE) && garage.coins == 2200 && garage.fit[CAR_HORIZON31][PART_WING] == WING_DUCK, "bought once for all the cars");
    garage_act(&g, GA_LEFT); garage_act(&g, GA_OK); CHECK(garage.fit[CAR_HORIZON31][PART_WING] == 0 && garage.fit[CAR_BITE][PART_WING] == WING_DUCK, "back to the factory wing");
    garage_act(&g, GA_BACK); CHECK(!garage.tuning && g.state == ST_GARAGE, "back to the cars");
    garage_save("build"); memset(&garage, 0, sizeof garage); garage_load("build", 0);
    CHECK(garage.charm == CHARM_SAFETY && garage.fit[CAR_BITE][PART_WING] == WING_DUCK && garage_has_part(PART_WING, WING_DUCK) && !garage_has_part(PART_WING, WING_GT) && garage_has_part(PART_CHARM, CHARM_SAFETY) && garage_has_part(PART_NEON, 0), "parts are saved");
    garage.fit[CAR_BITE][PART_RIMS] = 3; garage_save("build"); garage_load("build", 0); CHECK(garage.fit[CAR_BITE][PART_RIMS] == 0, "a part that is not owned is not fitted");
    { int had = garage.coins, n = garage_prize_count();
      CHECK(n == RIMS_COUNT + CHARM_COUNT - 2 && garage_prize_owned(RIMS_COUNT - 1), "capsules");
      for (int i = 0; i < n; i++) { CHECK(garage_prize_owned(i) == (i == RIMS_COUNT - 1) && garage_prize_name(i)[0] && garage_prize_kind(i)[0], "prize %d", i); }
      for (int i = 0; i < n; i++) garage_prize_give(i);
      for (int i = 0; i < n; i++) CHECK(garage_prize_owned(i), "given %d", i);
      CHECK(garage.coins == had && garage.parts[PART_RIMS] == (1 << RIMS_COUNT) - 1 && garage.parts[PART_CHARM] == (1 << CHARM_COUNT) - 1 && garage.charm == CHARM_SAFETY, "free, and nothing else"); }
    /* what each charm does, and only that one */
    { Game a = g; const float P = 7, M = 10, T = 6;
      for (int c = 0; c < CHARM_COUNT; c++) {
          a.charm = CHARM_NONE; const float rate = game_rate(&a); a.charm = c;
          CHECK(game_police_time(&a) == (c == CHARM_SAFETY ? 5 : P) && game_magnet_time(&a) == (c == CHARM_BONDS ? 13 : M) && game_turbo_time(&a) == (c == CHARM_WIND ? 7.5f : T) && fabsf(game_rate(&a) / rate - (c == CHARM_VICTORY ? 1.05f : 1)) < 1e-4f, "charm %d", c);
          scene(0, 0, 0); g.charm = c; g.next_power = 1e9f; g.car = CAR_HORIZON31;
          for (int k = 0; k < 20; k++) { for (int i = 0; i < 10; i++) g.coin[i] = (Coin){ .on = true, .value = 1, .s = g.t + 8 + 2 * (float)i, .y = 0.6f }; run(0, -1, false, 90); }
          CHECK(g.picked >= 80 && abs(g.coins - (int)lroundf((float)g.picked * (c == CHARM_FORTUNE ? 1.05f : 1))) <= 1, "charm %d: %d coins of %d", c, g.coins, g.picked);
          game_start(&g, 4, false); CHECK(g.charm == c, "a charm stays from one run to the next");
      }
      g.charm = 0; }
    /* the garage grows */
    { const u32 owned_then = garage.owned; int at = 0;
      for (int n = 1; n <= CAR_COUNT; n++) { garage.owned = (1u << n) - 1; int l = garage_level(); CHECK(garage_cars() == n && l >= at && l <= at + 1 && l <= GARAGE_LEVELS && n >= GARAGE_AT[l - 1], "level %d with %d cars", l, n); at = l; }
      CHECK(at == GARAGE_LEVELS, "complete with all the cars"); garage.owned = owned_then; }
    /* one shade of each colour */
    CHECK(paint_of(CAR_DORITO, 11) == 9 && paint_of(CAR_HORIZON33, 11) == PAINT_VIOLET && paint_of(CAR_HORIZON33, 9) == 9 && paint_of(0, 8) == 10 && paint_of(0, 14) == 4 && CARS[CAR_HORIZON33].paint == PAINT_VIOLET, "doubles give way to one");
    for (int c = 0; c < CAR_COUNT; c++) { int p = CARS[c].paint, n = 0; for (int k = 0; k < PAINT_SHOWN; k++) n += PAINT_LIST[k] == p; CHECK(n == 1 && paint_of(c, p) == p && PAINTS[p].name, "%s wears a colour of the list", CARS[c].model); }
    { int p = 0; for (int k = 0; k < PAINT_SHOWN; k++) { CHECK(paint_step(paint_step(p, 1), -1) == p, "colours"); p = paint_step(p, 1); } CHECK(p == 0, "all of them, round and round"); }
    game_init(&g, 3, 777);

    /* title screen: the chosen car on the bottom screen */
    remove("build/garage.txt"); remove("build/garage.new");
    garage_load("build", 0); garage.owned = 1u << CAR_HORIZON31 | 1u << CAR_R12; garage.coins = 900;
    memset(&g, 0, sizeof g); game_init(&g, 3, 777);
    CHECK(garage_act(&g, GA_RIGHT) == GR_SAVE && garage.car == CAR_R12 && g.car == CAR_R12 && g.state == ST_TITLE, "title: next car already bought");
    garage_act(&g, GA_RIGHT);
    CHECK(garage.car == CAR_HORIZON31, "title: goes round");
    garage_act(&g, GA_LEFT);
    CHECK(garage.car == CAR_R12 && garage.coins == 900, "title: the other way");
    CHECK(garage_act(&g, GA_PAINT + 6) == (GR_REPAINT | GR_SAVE) && garage.paint[CAR_R12] == 6 && garage_act(&g, GA_LIVERY) == (GR_REPAINT | GR_SAVE) && garage.livery[CAR_R12] == 1, "title: colour and livery");
    garage.livery[CAR_R12] = LIVERY_COUNT - 1;
    CHECK(garage_act(&g, GA_PAINT_NEXT) == 0 && garage.paint[CAR_R12] == 6, "title: a team keeps its colours");
    garage.livery[CAR_R12] = 0;
    CHECK(garage_touch_title(10, 90) == GA_LEFT && garage_touch_title(310, 90) == GA_RIGHT && garage_touch_title(GB_PAINT_X + 2 * GB_PAINT_STEP + 5, GB_HOME_PAINT_Y + 5) == GA_PAINT + PAINT_LIST[2] &&
          garage_touch_title(20, 220) == GA_LIVERY && garage_touch_title(120, 220) == GA_OPEN && garage_touch_title(200, 220) == GA_SWAP &&
          garage_touch_title(300, 220) == GA_DRIVE && garage_touch_title(160, 100) == GA_NONE, "title: touch");
    CHECK(garage_act(&g, GA_SWAP) == GR_SAVE && g.state == ST_GARAGE && garage.wardrobe && garage.shown == CAR_R12, "title: straight to the wardrobe");
    game_start(&g, 3, true);
    CHECK(garage_act(&g, GA_OPEN) == GR_SAVE && g.state == ST_GARAGE && !garage.wardrobe, "title: garage");
    game_start(&g, 3, true); garage_act(&g, GA_DRIVE);
    CHECK(g.state == ST_PLAY && g.car == CAR_R12, "title: drive");
    garage.owned = 1; garage.car = g.car = 0; game_start(&g, 3, true); garage_act(&g, GA_RIGHT);
    CHECK(g.state == ST_GARAGE && garage.shown == 1 && garage.car == 0, "title: with one car the arrows show those for sale");

    /* pause, options and credits: menu.c */
    bool used;
    game_init(&g, 3, 500); menu = (Menu){ 0 };
    menu_act(&g, MA_OK, &used);
    CHECK(!used && g.state == ST_TITLE, "title: A is for the game");
    menu_act(&g, menu_touch(&g, 20, 158), &used);
    CHECK(used && menu_page(&g) == MP_OPTIONS && g.state == ST_TITLE, "options over the title");
    CHECK(garage.volume[VOL_RADIO] == VOL_MAX && menu_act(&g, MA_LEFT, &used) == GR_SAVE && garage.volume[VOL_RADIO] == VOL_MAX - 1, "radio lower");
    CHECK(menu_act(&g, menu_touch(&g, MB_LEVEL_X + 5, MB_ROW_Y + 2 * MB_ROW_STEP + 5), &used) == GR_SAVE && garage.volume[VOL_VOICE] == 1, "voice by touch");
    menu_act(&g, menu_touch(&g, MB_LEVEL_X + 5, MB_ROW_Y + 2 * MB_ROW_STEP + 5), &used);
    CHECK(garage.volume[VOL_VOICE] == 0 && menu_act(&g, MA_LEFT, &used) == 0 && garage.volume[VOL_VOICE] == 0, "down to silence");
    garage_save("build"); garage.volume[0] = garage.volume[2] = 5; garage_load("build", 0);
    CHECK(garage.volume[VOL_RADIO] == VOL_MAX - 1 && garage.volume[VOL_FX] == VOL_MAX && garage.volume[VOL_VOICE] == 0, "volumes are saved");
    menu_act(&g, menu_touch(&g, 160, MB_ROW_Y + OR_CREDITS * MB_ROW_STEP + 5), &used);
    CHECK(menu_page(&g) == MP_CREDITS, "credits");
    menu_act(&g, MA_RIGHT, &used); menu_act(&g, MA_BACK, &used); menu_act(&g, MA_BACK, &used);
    CHECK(menu_page(&g) == MP_NONE && g.state == ST_TITLE, "and back to the title");
    game_start(&g, 3, false); garage.coins = 100; g.coins = 40; g.score = 900; g.time = 12; g.state = ST_PAUSE;
    menu_act(&g, MA_NONE, &used);
    CHECK(used && menu_page(&g) == MP_PAUSE && menu.row == PR_RESUME, "the pause opens on RESUME");
    menu_act(&g, MA_UP, &used); menu_act(&g, MA_OK, &used);
    CHECK(g.state == ST_PAUSE && menu.sure, "asks before leaving");
    menu_act(&g, MA_BACK, &used);
    CHECK(g.state == ST_PAUSE && !menu.sure, "B cancels");
    menu_act(&g, MA_BACK, &used);
    CHECK(g.state == ST_PLAY && g.score == 900 && menu_page(&g) == MP_NONE, "B resumes");
    { /* 3, 2, 1: the road stands still, a press does nothing, START pauses again */
      Game keep = g; g.ui_events = 0; Input a = { .steer = 1, .jump = true, .duck = true }; float at = g.dist, x = g.x; int n = 0, ticks = 0;
      while (g.hold > 0 && n < 1000) { game_step(&g, &a); ticks += (g.events & EV_FLAT) != 0; n++; }
      CHECK(abs(n - (int)(3 * RESUME_BEAT * 60)) <= 1 && ticks == 3 && g.dist == at && g.x == x && g.time == 12, "frozen for %d steps, %d ticks", n, ticks);
      a.jump = a.duck = false; game_step(&g, &a); CHECK(g.dist > at, "and off it goes");
      g.state = ST_PAUSE; menu_act(&g, MA_BACK, &used); a.start = true; game_step(&g, &a); CHECK(g.state == ST_PAUSE, "paused during the figures");
      int paint = garage.paint[garage.car]; CHECK(!menu_act(&g, MA_RIGHT, &used) && garage.paint[garage.car] == paint, "no colours in the pause");
      g = keep; g.hold = 0; }
    g.state = ST_PAUSE; menu_act(&g, MA_ROW + PR_QUIT, &used);
    CHECK(menu_act(&g, MA_ROW + PR_QUIT, &used) == GR_SAVE && g.state == ST_TITLE && g.demo && g.best == 900 && garage.coins == 140, "quitting keeps the score and the coins");
    game_start(&g, 3, false); g.coins = 5; g.score = 10; g.state = ST_PAUSE;
    menu_act(&g, MA_ROW + PR_RESTART, &used); menu_act(&g, MA_ROW + PR_RESTART, &used);
    CHECK(g.state == ST_PLAY && g.time == 0 && g.best == 900 && garage.coins == 145, "a new run, the better score stays");
    { Garage keep = garage; int paint;
      garage.owned = 1; garage.coins = 0; CHECK(garage_goal() == CAR_MINIMO, "next goal");
      garage.coins = 900; CHECK(garage_goal() == CAR_P520, "the first one out of reach"); garage.owned = ~0u; CHECK(garage_goal() == -1, "nothing left to buy");
      garage.wardrobe = garage.tools = garage.tuning = false; g.state = ST_GARAGE; garage.shown = 0;
      for (int l = 0; l < LIVERY_COUNT; l++) { garage.livery[0] = (u8)l; paint = garage.paint[0]; garage_act(&g, GA_PAINT_NEXT); garage_act(&g, GA_PAINT + 7); CHECK((garage.paint[0] == paint) == livery_is_team(l), "colours locked under team livery %d", l); garage.paint[0] = 0; }
      garage = keep; }
    g.state = ST_DEAD; g.state_time = 0.5f; menu_act(&g, MA_BACK, &used);
    CHECK(!used && g.state == ST_DEAD, "not in the first second");
    g.state_time = 1.5f; menu_act(&g, menu_touch(&g, 50, GB_OPEN_Y + 5), &used);
    CHECK(used && g.state == ST_TITLE && g.best == 900, "from the end of a run to the title");
    garage_load("no such folder", 0);
    }

    /* bot over many seeds */
    double total = 0; float best = 0; int crash = 0, bust = 0, long_runs = 0;
    u32 seen = 0;
    int max_ob = 0, max_coin = 0;
    const int N = 300;
    for (int s = 1 + share; s <= N; s += shares) {
        memset(&g, 0, sizeof g);
        game_start(&g, (u32)s * 7919u, false);
        for (int i = 0; i < 60 * 180 && g.state == ST_PLAY; i++) {
            Input in; bot_drive(&g, &in); game_step(&g, &in); seen |= g.events;
            int no = 0, nc = 0;
            for (int k = 0; k < MAX_OB; k++) no += g.ob[k].type != 0;
            for (int k = 0; k < MAX_COIN; k++) nc += g.coin[k].on;
            if (no > max_ob) max_ob = no;
            if (nc > max_coin) max_coin = nc;
            if (!isfinite(g.x) || !isfinite(g.y) || !isfinite(g.flat)) { CHECK(0, "not finite, seed %d", s); break; }
        }
        total += g.time; if (g.time > best) best = g.time;
        if (g.time > 60) long_runs++;
        crash += g.end == END_CRASH; bust += g.end == END_BUSTED;
    }
    printf("bot: %d runs, mean %.1f s, best %.1f s, >60 s: %d, crash %d, busted %d, max obstacles %d/%d, coins %d/%d, events 0x%x\n",
           (N - share + shares - 1) / shares, total / ((N - share + shares - 1) / shares), best, long_runs, crash, bust, max_ob, MAX_OB, max_coin, MAX_COIN, seen);
    CHECK(max_ob < MAX_OB && max_coin < MAX_COIN, "entity pools overflow");
    CHECK(best > 100, "some bot should last 100 s");
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails != 0;
}
