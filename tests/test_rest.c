/* The rest areas (exits.h): in every place and at any speed one is announced in time, both gates can be reached, what they give
 * works and ends, and the way back is free. Usage: test_rest */
#include "../src/core/game.h"
#include "../src/core/places.h"
#include <stdio.h>
#include <string.h>
static Game g;
static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* drives into the next rest area and through the gate on `side`, 0 or 1; -1: stays on the highway. Speed in m/s, 0 = as it comes */
typedef struct { float notice, choice, after, total, jump, widest; int coins, offer[2]; bool taken, back; } Visit;
static Visit visit(int side, float mps, int offer) {
    Visit v = { 0 };
    v.notice = -1;
    g.next_rest = 0; g.exit.next = 0; g.travel.exits = 1; /* no fork to another place first: see plan() */
    float in = 0, gate = 0;
    for (int i = 0; i < 60 * 260; i++) {
        Exit *e = &g.exit;
        int was = e->state;
        float to = (float)e->from * SEG_LEN - g.dist, x = lane_x(0), had = g.x;
        if (side >= 0 && was == EX_AHEAD && to < (float)e->lane * SEG_LEN * 0.8f) x = -EXIT_GAP;
        if (was == EX_ON) x = e->chosen < 0 ? side ? REST_GATE_X : -REST_GATE_X : 0;
        Input a = { .steer = fmaxf(-1, fminf(1, x - g.x)) };
        g.next_row = 1e9f; e->rows = true; g.next_works = 1e9f; g.next_power = g.next_letter = 1e9f;
        if (mps > 0) g.speed_mul = mps / g.speed;
        int picked = g.picked;
        game_step(&g, &a);
        if (v.notice < 0 && e->state == EX_AHEAD) { v.notice = (e->from * SEG_LEN - g.dist) / game_velocity(&g); if (offer >= 0) e->offer[side > 0] = (u8)offer; v.offer[0] = e->offer[0]; v.offer[1] = e->offer[1]; }
        if (was == EX_AHEAD && e->state == EX_ON) { in = g.time; v.taken = true; CHECK(e->kind == EX_KIND_REST, "not a rest area"); }
        if (e->state == EX_ON) { v.widest = fmaxf(v.widest, fabsf(g.x)); v.coins += g.picked - picked; if (was == EX_ON) v.jump = fmaxf(v.jump, fabsf(g.x - had)); }
        if (!gate && was == EX_ON && e->chosen >= 0) { gate = g.time; v.choice = gate - in; CHECK(e->chosen == side, "the gate of the other side"); }
        if (was == EX_ON && e->state == EX_BACK) { v.after = g.time - gate; v.total = g.time - in; v.back = true; return v; }
        if (was == EX_MISSED && e->state == EX_NONE) return v;
        if (g.state != ST_PLAY) return v;
    }
    return v;
}
static void run(float seconds) { for (int i = 0; i < (int)(seconds * 60); i++) { Input a = { 0 }; g.next_row = g.next_works = g.next_power = g.next_letter = g.exit.next = 1e9f; game_step(&g, &a); } }
static void begin(u32 seed) { memset(&g, 0, sizeof g); game_start(&g, seed, false); }

int main(void) {
    static const float SPEED[7] = { 28, 45, 60, 75, 95, 140, 240 };
    int none = 0;
    for (route_place = 0; route_place < PL_COUNT; route_place++)
        for (int k = 0; k < 21; k++) {
            float mps = SPEED[k / 3];
            begin((u32)(route_place * 21 + k + 1));
            Visit v = visit(k % 3 - 1, mps, -1);
            if (v.notice < 0) { none++; printf("no rest area fits: place %d at %.0f m/s\n", route_place, mps); continue; }
            CHECK(g.state == ST_PLAY, "nobody crashes in a rest area");
            CHECK(v.notice >= EXIT_NOTICE, "place %d, %.0f m/s: announced only %.1f s before", route_place, mps, v.notice);
            CHECK(v.offer[0] != v.offer[1] && v.offer[0] < RS_COUNT && v.offer[1] < RS_COUNT, "twice the same: %d %d", v.offer[0], v.offer[1]);
            if (k % 3 == 0) { CHECK(!v.taken && !g.coffee && !g.fuel && g.ramen <= 0 && g.cat <= 0, "whoever stays on the highway gets nothing"); continue; }
            CHECK(v.taken && v.back, "place %d, %.0f m/s: must be taken and lead back", route_place, mps);
            CHECK(v.choice >= 3.0f && v.after >= 1.5f && v.total < 17, "place %d, %.0f m/s: %.1f s to choose, %.1f s after, %.1f s in all", route_place, mps, v.choice, v.after, v.total);
            CHECK(v.widest <= REST_X + 0.01f && v.jump < 0.4f, "the car moves aside: %.1f m, %.2f m at once", v.widest, v.jump);
            CHECK(fabsf(g.x + EXIT_GAP) <= SIDE_X + 0.01f, "the way back begins on the small road: x %.1f", g.x);
            if (k % 3 == 1 && route_place == 1) printf("rest area at %.0f m/s: announced %.1f s before, %.1f s to choose, %.1f s in all, %d coins\n", mps, v.notice, v.choice, v.total, v.coins);
        }
    route_place = -1;
    CHECK(none == 0, "places without a rest area: %d", none);

    for (int what = 0; what < RS_COUNT; what++) /* what they give */
        for (int side = 0; side < 2; side++) {
            begin(5);
            float rate = game_rate(&g) / g.speed / g.speed_mul, coin = game_coin_rate(&g);
            visit(side, 0, what);
            float now = game_rate(&g) / g.speed / g.speed_mul;
            if (what == RS_COFFEE) { game_bonus(&g, PW_MAGNET); CHECK(g.magnet == 2 * MAGNET_TIME, "coffee: a magnet of %.0f s", g.magnet); }
            if (what == RS_RAMEN) { CHECK(game_coin_rate(&g) == coin * 1.5f, "ramen"); g.turbo = TURBO_TIME; g.life = 1; CHECK(game_coin_rate(&g) == 3, "with the turbo"); }
            if (what == RS_CAT) CHECK(fabsf(now / rate - 1.5f) < 0.01f, "cat: %.2f", now / rate);
#ifdef CR_TURBO_KEY
            if (what == RS_FUEL) CHECK(g.stock && g.turbo <= 0 && !g.fuel, "a turbo in reserve");
#else
            if (what == RS_FUEL) CHECK(g.turbo > TURBO_TIME - 0.1f && g.life && !g.fuel, "a turbo on the way back");
#endif
            run(REST_TIME + 1);
            CHECK(g.state == ST_PLAY && g.ramen <= 0 && g.cat <= 0 && g.turbo <= 0 && game_coin_rate(&g) == 1, "%d must end", what);
            CHECK(g.coffee == (what == RS_COFFEE), "the coffee lasts until the next rest area");
            g.exit.state = EX_NONE;
            Visit v = visit(0, 0, -1);
            CHECK(v.offer[0] != what && v.offer[1] != what, "not the same twice in a row");
            CHECK(!g.coffee || v.offer[0] == RS_COFFEE, "a new choice ends the coffee");
        }

    int rests = 0, sides[2] = { 0, 0 }, hurt = 0; /* whole runs with the bot */
    float first = 1e9f, gap = 1e9f;
    for (int s = 1; s <= 24; s++) {
        begin((u32)s * 104729u);
        float last = 0, since = 99;
        for (int i = 0; i < 60 * 600 && g.state == ST_PLAY; i++) {
            Input a; int was = g.exit.state; bool rest = g.exit.kind == EX_KIND_REST;
            bot_drive(&g, &a);
            g.life = 1;
            game_step(&g, &a);
            since += STEP;
            if (was == EX_NONE && g.exit.state == EX_AHEAD && g.exit.kind == EX_KIND_REST) { if (last > 0) gap = fminf(gap, g.time - last); else first = fminf(first, g.time); last = g.time; }
            if (rest && was == EX_ON && g.exit.state == EX_BACK) { rests++; sides[(int)g.exit.chosen]++; since = 0; g.life = 0; }
            if (since < 2.2f && g.state == ST_DEAD) hurt++;
        }
    }
    printf("rest areas taken in 24 runs: %d (left %d, right %d), the first after %.0f s, then %.0f s apart at least; crashes on the way back: %d\n", rests, sides[0], sides[1], first, gap, hurt);
    CHECK(rests > 20 && sides[0] && sides[1] && hurt == 0 && first >= REST_FIRST && gap >= REST_EVERY, "in whole runs");
    printf(bad ? "%d FAILED\n" : "REST AREAS OK\n", bad);
    return bad != 0;
}
