/* Headless checks: rules one by one, then the bot over many seeds. */
#include "../src/core/game.h"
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
    g.next_row = 1e9f;
    g.time = 60;
    if (type) g.ob[0] = (Obstacle){ (u8)type, 0, 0, ahead, x, 0 };
}
static u32 run(float steer, int jump_at, bool duck, int steps) {
    u32 ev = 0;
    for (int i = 0; i < steps && g.state == ST_PLAY; i++) {
        Input in = { steer, i == jump_at, duck, false };
        game_step(&g, &in);
        ev |= g.events;
    }
    return ev;
}

int main(void) {
    u32 e;
    scene(OB_TRUCK, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD && g.end == END_CRASH, "truck head-on must crash");
    scene(OB_SEDAN, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD && g.end == END_CRASH, "sedan head-on must crash");
    scene(OB_PICKUP, 0, 30); run(0, -1, false, 200);
    CHECK(g.state == ST_DEAD, "pickup without flattening must crash");
    scene(OB_PICKUP, 0.8f, 30); run(0, -1, true, 200);
    CHECK(g.state == ST_PLAY, "flattened car passes under the pickup");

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
    g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.55f + 6, 0, 0 };
    g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, 41 + rel * 0.55f + 18.6f, 0, 0 };
    bool roof = false;
    for (int i = 0; i < 200 && g.state == ST_PLAY; i++) { run(0, -1, false, 1); roof |= g.grounded && fabsf(g.y - TRUCK_H) < 0.01f; }
    CHECK(roof, "must land on the truck roof");

    /* from one roof to the truck beside it, driving sideways or jumping */
    for (int j = 0; j < 2; j++) {
        scene(OB_TRUCK, 0, 0);
        g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, 12, 3.6f, 0 }; g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, 24.6f, 3.6f, 0 };
        g.y = g.support = TRUCK_H;
        float low = 9;
        for (int i = 0; i < 40; i++) { run(g.x < 3.4f ? 1 : 0, j && i == 2 ? 0 : -1, false, 1); low = fminf(low, g.y); }
        CHECK(g.state == ST_PLAY && low > TRUCK_H - 0.01f && g.x > 3, "roof to roof sideways (%d): x %.2f, lowest %.2f", j, g.x, low);
    }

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

    /* bonuses */
    #define GIVE(kind) g.power[0] = (Power){ kind, g.t + 10, 0, 1.1f }
    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_TURBO); e = run(0, -1, false, 60);
    float v0 = g.speed * g.speed_mul, s0 = (float)g.score, d0 = g.dist;
    CHECK((e & EV_POWER) && g.turbo > 0 && g.life == 1 && fabsf(game_velocity(&g) - TURBO_SPEED * v0) < 0.1f, "turbo speed");
    run(0, -1, false, 60);
    CHECK(fabsf(((float)g.score - s0) / (g.dist - d0) - 3) < 0.05f, "turbo triples the score, got x%.2f", ((float)g.score - s0) / (g.dist - d0));
    g.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 30, 0, 0 }; g.ob[1] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 43, 0, 0 };
    e = run(0, -1, false, 120);
    CHECK(g.state == ST_PLAY && (e & EV_SMASH) && !g.life && g.turbo <= 0, "extra life survives a crash");
    run(0, -1, false, 60); g.ob[2] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 40, g.x, 0 }; run(0, -1, false, 100);
    CHECK(g.state == ST_DEAD, "only once");

    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_TURBO); run(0, -1, false, 60);
    g.ob[0] = (Obstacle){ OB_RAMP, 0, 0, g.t + 60, 0, 0 }; e = run(0, -1, false, 100);
    CHECK((e & EV_LAUNCH) && g.life == 1 && g.turbo > 0, "a ramp still works at turbo speed");

    scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_MAGNET); e = run(0, -1, false, 40);
    for (int k = 0; k < 10; k++) g.coin[k] = (Coin){ true, 1, g.t + 40 + 3 * (float)k, k & 1 ? 3.6f : -3.6f, 0.6f };
    g.coins = 0; run(0, -1, false, 180);
    CHECK((e & EV_POWER) && g.coins == 10, "magnet brings every coin, got %d", g.coins);

    int landed = 0;
    for (int k = 0; k < 40; k++) { /* flies over a road full of trucks and always lands alive */
        scene(0, 0, 0); g.next_power = 1e9f; GIVE(PW_JET);
        for (int n = 0; n < 40; n++) g.ob[n] = (Obstacle){ (u8)(1 + (n + k) % 4), 0, 0, 34 + (float)k + 16.0f * (float)n, (float)((n + k) % 3 - 1) * 3.6f, 0 };
        float high = 0;
        for (int i = 0; i < 60 * 12 && !(high > 7 && g.grounded); i++) { run(0, -1, false, 1); high = fmaxf(high, g.y); if (g.state != ST_PLAY) break; }
        landed += g.state == ST_PLAY && high > 7 && g.grounded;
    }
    CHECK(landed == 40, "safe landings after the jet: %d/40", landed);

    /* bot over many seeds */
    double total = 0; float best = 0; int crash = 0, bust = 0, long_runs = 0;
    u32 seen = 0;
    int max_ob = 0, max_coin = 0;
    const int N = 300;
    for (int s = 1; s <= N; s++) {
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
           N, total / N, best, long_runs, crash, bust, max_ob, MAX_OB, max_coin, MAX_COIN, seen);
    CHECK(max_ob < MAX_OB && max_coin < MAX_COIN, "entity pools overflow");
    CHECK(best > 100, "some bot should last 100 s");
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails != 0;
}
