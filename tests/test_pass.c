/* Y in the duel against the rival (CR_PASS_KEY, pass.h): only from close behind, only speed. Build with -DCR_DEV. */
#include "../src/core/garage.h"
#include <math.h>
#include <stdio.h>
static int bad;
static Game g;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static void step(bool y) { /* an empty road */
    Input in = { .pass = y };
    g.next_row = g.next_works = g.next_toll = g.next_power = g.next_letter = g.exit.next = 1e9f;
    for (int k = 0; k < MAX_OB; k++) g.ob[k].type = OB_NONE;
    for (int k = 0; k < MAX_COIN; k++) g.coin[k].on = false;
    game_step(&g, &in);
}
static void duel(u32 seed) {
    game_start(&g, seed, false);
    g.time = 60; g.exit.next = 1e9f; g.show.next = 0; g.show.force = SH_RIVAL;
    for (int i = 0; i < 60 && !g.show.kind; i++) { Input in = { 0 }; g.invuln = 1; game_step(&g, &in); }
    CHECK(g.show.kind == SH_RIVAL, "no duel");
    g.invuln = 0;
    while (g.show.left > RIVAL_TIME - 9) step(false);
    g.x = -ROAD_HALF; /* outside its wake */
}
int main(void) {
    game_init(&g, 1, 0);
    game_start(&g, 5, false); for (int i = 0; i < 120; i++) step(true);
    CHECK(!g.passes && g.boost == 1, "nothing without a rival");
    game_bonus(&g, PW_TURBO); CHECK(g.turbo > 0 && g.life == 1, "the turbo of the road starts by itself");

    duel(3); g.show.gap = PASS_NEAR + 5; step(true); CHECK(!g.passes, "too far");
    g.show.gap = -4; step(true); CHECK(!g.passes, "already in front");
    g.show.gap = 12; g.turbo = 3; step(true); CHECK(!g.passes, "a turbo is running"); g.turbo = 0; g.boost = 1;
    g.show.gap = 12; CHECK(game_can_pass(&g), "near enough");
    float rate = game_rate(&g) / g.speed, coin = game_coin_rate(&g);
    step(true);
    CHECK(g.passes == 1 && g.pass > 2 && !g.life && g.turbo <= 0 && game_coin_rate(&g) == coin && fabsf(game_rate(&g) / g.speed - rate) < 1e-4f, "speed and nothing else");
    CHECK((g.events & EV_PASS) && !(g.events & EV_LAUNCH), "heard, but not a ramp for the missions");
    for (int i = 0; i < 30; i++) step(true);
    CHECK(fabsf(g.boost - TURBO_SPEED) < 0.01f && g.passes == 1, "faster, once");
    for (int i = 0; i < 130; i++) step(false);
    CHECK(g.pass <= 0 && g.show.gap < 0, "past it: gap %.1f", g.show.gap);
    g.show.gap = 12; step(true); CHECK(g.passes == 1, "not again at once");
    while (g.pass_wait > 0) { g.show.gap = 12; step(false); }
    g.show.gap = 12; step(true); CHECK(g.passes == 2, "again after the wait");

    int all = 0, past = 0; /* from everywhere in reach, over the whole duel */
    for (u32 s = 1; s <= 8; s++) for (float gap = 3; gap < PASS_NEAR; gap += 2.5f) {
        duel(s); g.show.gap = gap; g.show.speed = 1.7f; step(true); all++;
        for (int i = 0; i < 160; i++) step(false);
        past += g.show.gap < 0;
    }
    printf("passed the rival %d times out of %d\n", past, all);
    CHECK(past == all, "the button must do what it says");
    duel(3); g.show.gap = 12; step(true); while (g.show.kind == SH_RIVAL && g.show.left > 0) step(false);
    step(false); CHECK(g.pass <= 0 && g.pass_wait <= 0, "over with the duel");
    printf(bad ? "%d FAILED\n" : "Y IN THE DUEL OK\n", bad);
    return bad != 0;
}
