/* The turbo launched with Y (CR_TURBO_KEY, turbo.h). Build with -DCR_DEV. */
#include "../src/core/garage.h"
#include "../src/core/career.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#define DIR "build/turbo_save"
static int bad;
static Game g;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static u32 run(int steps, bool y) { /* an empty road */
    u32 e = 0;
    for (int i = 0; i < steps; i++) {
        Input in = { .turbo = y && !i };
        g.next_row = g.next_works = g.next_toll = g.next_power = g.next_letter = g.exit.next = g.show.next = 1e9f;
        game_step(&g, &in); e |= g.events;
    }
    return e;
}
static void begin(void) { game_start(&g, 5, false); run(30, false); }
static void wall(float s) { g.ob[0] = (Obstacle){ .type = OB_TRUCK, .s = g.t + s, .x = g.x }; }
int main(void) {
    mkdir("build", 0777); mkdir(DIR, 0777);
    garage_forget(DIR); garage_load(DIR, 0);
    game_init(&g, 1, 0);

    begin(); run(5, true); CHECK(g.turbo <= 0 && !g.launched, "Y without a reserve does nothing");
    g.power[0] = (Power){ PW_TURBO, g.t + 10, g.x, 1.1f };
    u32 e = run(60, false);
    CHECK(e & EV_POWER && g.stock && g.turbo <= 0 && !g.life && g.boost == 1 && game_coin_rate(&g) == 1, "picked up: kept, nothing starts");
    run(60 * 90, false); CHECK(g.stock && g.turbo <= 0, "it waits as long as the player wants");
    float rate = game_rate(&g) / g.speed;
    e = run(1, true);
    CHECK(e & EV_POWER && g.popup_type == PW_TURBO && !g.stock && g.life == 1 && fabsf(g.turbo - TURBO_TIME) < 0.02f, "Y launches it");
    CHECK(game_coin_rate(&g) == 2 && fabsf(game_rate(&g) / g.speed / rate - 3) < 0.01f, "coins x2, score x3");
    run(60, false); CHECK(fabsf(g.boost - TURBO_SPEED) < 0.001f, "1.4 times as fast");
    run(60 * 5, false); CHECK(g.turbo <= 0 && !g.life, "six seconds, and the life ends with it");

    begin(); game_bonus(&g, PW_TURBO); int coins = g.coins; game_bonus(&g, PW_TURBO);
    CHECK(g.stock && g.coins == coins + SPARE_COINS && g.popup_type == PW_SPARE && g.turbos == 2, "one too many gives coins");
    run(1, true); game_bonus(&g, PW_TURBO); CHECK(g.stock && g.turbo > 5, "another one is kept while it runs");
    run(60, true); CHECK(g.stock && g.turbo < 5.1f, "Y never wastes it on a turbo that runs");
    while (g.turbo > 0.1f) run(1, false);
    run(12, true); CHECK(!g.stock && g.turbo > 5.5f, "pressed just before the end: the next one follows");

    begin(); g.fuel = true; run(1, false); CHECK(g.stock && !g.fuel && g.turbo <= 0, "a full tank fills the reserve");
    g.fuel = true; run(30, false); CHECK(g.stock && g.fuel, "or waits for its turn");
    run(1, true); run(1, false); CHECK(g.turbo > 0 && g.stock && !g.fuel, "then takes the free place");

    begin(); game_bonus(&g, PW_TURBO); run(1, true); wall(25); run(60, false); CHECK(g.state == ST_PLAY && !g.life && g.turbo <= 0, "survives one crash");
    begin(); game_bonus(&g, PW_TURBO); wall(20); run(90, false); CHECK(g.state == ST_DEAD && g.stock, "in reserve it protects nobody");
    run(20, true); CHECK(g.state == ST_DEAD && !garage_repair(&g), "a late Y pays for no repair");
    game_repair(&g); CHECK(g.state == ST_PLAY && g.stock, "a repaired car keeps it");
    game_start(&g, 6, false); CHECK(!g.stock && !g.launched, "a new run starts without");
    game_bonus(&g, PW_TURBO); g.state = ST_PAUSE; run(1, true); CHECK(g.state == ST_PAUSE && g.stock, "nothing in the pause");

    begin(); garage_bank(&g); CHECK(!garage.turbo_known, "not explained yet");
    game_bonus(&g, PW_TURBO); run(1, true); CHECK(garage_bank(&g) && garage.turbo_known, "used once: explained");
    CHECK(garage_save(DIR), "save"); garage.turbo_known = false; garage_load(DIR, 0); CHECK(garage.turbo_known, "the save keeps it");
    garage_forget(DIR); garage_load(DIR, 0); CHECK(!garage.turbo_known, "a new save explains again");

    game_start(&g, 5, false); g.time = STEP; career_step(&g); /* the mission counts what is picked up, once */
    for (int i = 0; i < MISSIONS; i++) career.m[i] = (Mission){ .kind = MK_POLICE, .level = 2 };
    career.m[0] = (Mission){ .kind = MK_BONUS, .level = 2 };
    game_bonus(&g, PW_TURBO); g.time += STEP; career_step(&g); CHECK(mission_done(&career.m[0], true) == 1, "one bonus");
    g.stock = false; g.turbo = 5; g.time += STEP; career_step(&g); CHECK(mission_done(&career.m[0], true) == 1, "launching it is not another one");

    game_start(&g, 3, false); g.time = 60; g.exit.next = 1e9f; g.show.next = 0; g.show.force = SH_RIVAL; /* the advice of the duel */
    for (int i = 0; i < 60 && !g.show.kind; i++) { Input in = { 0 }; g.invuln = 1; game_step(&g, &in); }
    CHECK(g.show.kind == SH_RIVAL, "no duel");
    bool said = false;
    for (int i = 0; i < 60 * 70; i++) {
        Input in = { 0 }; g.next_row = g.next_power = g.next_works = g.next_toll = 1e9f; for (int k = 0; k < MAX_OB; k++) g.ob[k].type = OB_NONE;
        g.stock = true; game_step(&g, &in); said |= g.show.tip == TIP_TURBO;
        CHECK(g.show.tip != TIP_TURBO || g.show.gap > -1, "no need of it in front");
    }
    CHECK(said, "PRESS Y is never said");

    int launched = 0, kept = 0, demo = 0; /* the bot, and the demo of the title screen */
    for (u32 s = 1; s <= 30; s++) {
        game_start(&g, s * 7919u, false);
        for (int i = 0; i < 60 * 120 && g.state == ST_PLAY; i++) { Input in; bot_drive(&g, &in); g.life = 1; game_step(&g, &in); }
        launched += g.launched; kept += g.turbos;
        game_start(&g, s * 7919u, true);
        for (int i = 0; i < 60 * 60; i++) { Input in = { 0 }; int n = g.launched; game_step(&g, &in); demo += g.launched > n; }
    }
    printf("the bot in 30 runs of 2 minutes: %d turbos picked up, %d launched; %d in the demo\n", kept, launched, demo);
    CHECK(launched > 30 && demo > 5, "the bot must use it");
    printf(bad ? "%d FAILED\n" : "TURBO ON Y OK\n", bad);
    return bad != 0;
}
