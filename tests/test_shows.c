/* The meetings of shows.h: the duel is won or lost and kept in the save, the giant lorry can be climbed from end to end at
 * every speed, the free lane beside the bikers is really free. */
#include "../src/core/garage.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int fails;
static Game g;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

/* an empty road at that time of a run, with that meeting next */
static void begin(u32 seed, float time, int kind) {
    game_start(&g, seed, false);
    g.time = time; g.speed = game_speed(time);
    g.exit.next = g.next_works = g.next_toll = g.next_power = 1e9f;
    g.show.next = 0; g.show.force = (u8)kind;
    g.next_row = 2.5f * g.speed;
    for (int i = 0; i < 60 && !g.show.kind; i++) { Input in = { 0 }; g.invuln = 1; game_step(&g, &in); }
    g.invuln = 0;
    g.show.next = 1e9f; g.next_row = 1e9f; /* nothing else after it */
    CHECK(g.show.kind == kind, "seed %u: the meeting %d does not come", seed, kind);
}
static void clear_others(void) { for (int i = 0; i < MAX_OB; i++) if (g.ob[i].type && g.ob[i].kind < K_BIKE) g.ob[i].type = OB_NONE; }
static void steer(Input *in, float x) { in->steer = fmaxf(-1, fminf(1, (x - g.x) * 0.6f)); }

static void duel(int place, bool win) {
    begin(3, 60, SH_RIVAL);
    g.show.place = (u8)place;
    int coins = 0, wins = g.rivals;
    for (int i = 0; i < 60 * 70 && g.show.kind == SH_RIVAL; i++) {
        Input in = { 0 };
        for (int j = 0; j < MAX_OB; j++) g.ob[j].type = OB_NONE;
        for (int j = 0; j < MAX_COIN; j++) g.coin[j].on = false;
        if (g.show.left > 0 && g.show.left < 0.5f) g.show.gap = win ? -4.0f : 8.0f;
        game_step(&g, &in);
        CHECK(isfinite(g.show.gap) && fabsf(g.show.x) < ROAD_HALF, "the rival leaves the road");
        if (!coins && g.show.left <= 0) coins = g.show.pay;
    }
    CHECK(!g.show.kind, "the duel never ends");
    CHECK(g.rivals == wins + win && coins == (win ? RIVAL_PAY : 0), "duel %d: %d won, %d coins", win, g.rivals, coins);
    CHECK(((g.rival_places >> place) & 1) == (u32)win, "duel %d: the place is not kept", win);
}

/* the advice: never two at once nor over the message, nothing in the last seconds, each a few times at most; and it changes nothing in the duel */
static void tips(void) {
    int given[TIP_COUNT] = { 0 };
    for (u32 seed = 1; seed <= 12; seed++) {
        begin(seed, 60, SH_RIVAL);
        g.next_row = 2.5f * g.speed;
        int was = TIP_NONE, all = 0;
        while (g.show.kind == SH_RIVAL && g.show.left > 0) {
            Input in;
            bot_drive(&g, &in); g.life = 1; g.police = 0; /* never the end of the run */
            game_step(&g, &in);
            CHECK(!g.show.tip || (g.show.say_time <= 0 && g.show.left > RIVAL_LAST), "seed %u: advice at the wrong time", seed);
            if (g.show.tip && g.show.tip != was) { given[g.show.tip]++; all++; }
            was = g.show.tip;
        }
        CHECK(all >= 2 && all <= 7, "seed %u: %d pieces of advice", seed, all);
    }
    CHECK(given[TIP_WAKE] && given[TIP_COINS] && given[TIP_LEAD], "advice never given: %d %d %d", given[TIP_WAKE], given[TIP_COINS], given[TIP_LEAD]);
    printf("advice in 12 duels: wake %d, coins %d, turbo %d, in front %d, scrape %d\n", given[1], given[2], given[3], given[4], given[5]);
}

int main(void) {
    const char *dir = "build";
    remove("build/garage.txt"); remove("build/garage.new");
    garage_load(dir, 0);
    game_init(&g, 1, 0);
    tips();
    duel(RIVAL_HOME, false);
    garage_bank(&g);
    CHECK(!garage_beat_rival(RIVAL_HOME), "lost, and yet beaten");
    duel(RIVAL_HOME, true);
    garage_bank(&g); garage_bank(&g);
    CHECK(garage_owns(CAR_T86) && garage.fresh >> CAR_T86 & 1, "the car of the rival is not won");
    CHECK(garage_save("build"), "no save");
    CHECK(garage.rivals == 1 && garage_beat_rival(RIVAL_HOME), "banked once: %d", garage.rivals);
    memset(&garage, 0, sizeof garage);
    garage_load(dir, 0);
    CHECK(garage.rivals == 1 && garage_beat_rival(RIVAL_HOME) && !garage_beat_rival(PL_SEA), "the save forgets the rival: %d, %x", garage.rivals, (unsigned)garage.rival_places);

    remove("build/garage.txt"); /* test_core starts with an empty one */

    int visits = 0; /* the rival waits at its home by itself */
    for (u32 seed = 1; seed <= 400 && visits < 5; seed++) {
        game_start(&g, seed, false);
        int leg = 0;
        while (leg < 8 && travel_stop(&g, leg).place != RIVAL_HOME) leg++;
        if (leg == 8) continue;
        visits++;
        g.time = 60; g.show.next = g.exit.next = 1e9f; g.dist = ((float)leg + 0.2f) * LEG_LEN * SEG_LEN;
        Input in = { 0 };
        g.invuln = 1; game_step(&g, &in); game_step(&g, &in);
        CHECK(g.show.kind == SH_RIVAL && g.show.place == RIVAL_HOME, "seed %u: no rival at its home", seed);
    }
    CHECK(visits == 5, "its home is never on the road");

    int climbed = 0, tried = 0;
    for (int t = 0; t < 6; t++) for (u32 seed = 1; seed <= 40; seed++) { /* 40 s to 10 min of driving */
        static const float TIME[] = { 20, 60, 120, 240, 400, 600 };
        begin(seed, TIME[t], SH_BOSS);
        tried++;
        int won = g.bosses;
        for (int i = 0; i < 60 * 40 && g.state == ST_PLAY && g.show.kind; i++) {
            Input in = { 0 };
            float x = 0, rel = game_velocity(&g) - TRAFFIC_SPEED, near = 1e9f;
            clear_others();
            for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && g.ob[j].kind >= K_BOSS_BOX && g.ob[j].kind != K_BOSS_DECK && g.ob[j].kind != K_BOSS_STEP) x = g.ob[j].x;
            x += x > 0 ? LANE_W / 2 : -LANE_W / 2; /* the outer lane all along: over the lanterns, up to the deck if it is there */
            steer(&in, x);
            for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && g.ob[j].kind == K_LANTERN && fabsf(g.ob[j].x - g.x) < 2.6f && g.ob[j].s > g.t) near = fminf(near, g.ob[j].s - g.t);
            in.jump = near < rel * 0.2f + 3 && g.y < BOSS_DECK_H - 0.5f;
            game_step(&g, &in);
        }
        CHECK(g.state == ST_PLAY, "seed %u at %.0f s: crashed on the lorry", seed, TIME[t]);
        climbed += g.bosses > won;
    }
    CHECK(climbed > tried * 9 / 10, "the lorry is climbed %d times out of %d", climbed, tried);

    int passed = 0; tried = 0;
    for (int t = 0; t < 6; t++) for (u32 seed = 1; seed <= 40; seed++) {
        begin(seed, 20 + 110.0f * (float)t, SH_GANG);
        tried++;
        u32 ev = 0;
        int open = 0; /* the edge they do not wind to */
        for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && g.ob[j].kind == K_BIKE) open = g.ob[j].from_x < 0 ? LANES - 1 : 0;
        for (int i = 0; i < 60 * 40 && g.state == ST_PLAY && g.show.kind; i++) {
            Input in = { 0 };
            clear_others();
            steer(&in, lane_x(open));
            game_step(&g, &in);
            ev |= g.events;
        }
        CHECK(g.state == ST_PLAY && !(ev & (EV_SCRAPE | EV_SMASH)), "seed %u: hurt on the free lane", seed);
        passed += g.show.clean;
    }
    CHECK(passed == tried, "the gang is passed %d times out of %d", passed, tried);
    printf("lorry climbed %d/%d, rival at home %d/5\n", climbed, tried, visits);
    puts(fails ? "SHOWS FAILED" : "SHOWS OK");
    return fails != 0;
}
