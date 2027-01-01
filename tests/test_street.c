/* Toll gates, the police, horns, indicators and how each accident goes on. Usage: tests/test_street.sh */
#include "../src/core/game.c"
#include "../src/core/garage.h"
#include <stdio.h>

static Game g;
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void empty(void) {
    memset(&g, 0, sizeof g); game_start(&g, 1, false);
    memset(g.ob, 0, sizeof g.ob); memset(g.coin, 0, sizeof g.coin); memset(g.site, 0, sizeof g.site); memset(g.power, 0, sizeof g.power);
    g.next_row = g.exit.next = g.next_power = g.next_letter = 1e9f;
}
static u32 go(Input in, int steps, bool rails) {
    u32 e = 0; float x = g.x;
    for (int i = 0; i < steps && g.state == ST_PLAY; i++) { if (rails) g.x = x; for (int k = 0; k < ROAD_RING; k++) g.road.seg[k].curve = 0; game_step(&g, &in); e |= g.events; }
    return e;
}
/* 0: straight through, 1: flat, 2: at the height of a jump */
static u32 gate(int lane, int how, int *open, int *fast) {
    empty();
    g.last_open = 1;
    for (int k = 0; k < 4000 && !g.site[0].on; k++) { spawn_toll(&g, g.t + 100, g.speed - TRAFFIC_SPEED); if (!g.site[0].on) { Input in = { 0 }; game_step(&g, &in); } }
    CHECK(g.site[0].on, "a toll gate finds a place");
    for (*open = 0; !(g.site[0].free >> *open & 1); ++*open) {}
    *fast = g.site[0].fast; g.next_works = 1e9f; g.police = 0;
    if (lane == -1) lane = *open;
    if (lane == -2) lane = *fast;
    if (lane == -3) for (lane = 0; lane == *open || lane == *fast; lane++) {}
    g.x = lane_x(lane); g.vx = 0;
    u32 e = 0; bool up = false;
    for (int i = 0; i < 900 && g.site[0].on && !g.site[0].passed && g.state == ST_PLAY; i++) {
        float d = (g.site[0].s - g.t) / game_velocity(&g);
        Input in = { .jump = how == 2 && !up && d < 0.33f, .duck = how == 1 }; up |= in.jump; g.x = lane_x(lane);
        game_step(&g, &in); e |= g.events;
    }
    CHECK(g.site[0].passed && g.state == ST_PLAY, "nobody is stopped by a toll gate: lane %d, how %d", lane, how);
    return e;
}
int main(void) {
    int open, fast; u32 e;
    e = gate(-1, 0, &open, &fast); CHECK(e & EV_TOLL && g.turbo <= 0 && g.police <= 0, "the open lane");
    e = gate(-2, 0, &open, &fast); CHECK(open != fast && g.turbo > 0 && g.life == 1, "the express lane gives the turbo");
    e = gate(-3, 0, &open, &fast); CHECK(e & EV_SCRAPE && g.police > 0, "breaking a bar brings the police");
    e = gate(-3, 1, &open, &fast); CHECK(!(e & EV_SCRAPE) && g.police <= 0, "flat under the bar");
    e = gate(-3, 2, &open, &fast); CHECK(!(e & EV_SCRAPE) && g.police <= 0, "over the bar");

    /* the chase: each one is harder, and patrol cars shaken off are counted */
    Input none = { 0 };
    empty(); g.next_works = g.next_toll = 1e9f; g.x = lane_x(1);
    start_chase(&g); CHECK(g.police == POLICE_TIME && !g.block, "the first chase is as before");
    go(none, 60 * 8, true); CHECK(g.police <= 0 && g.shaken == 1, "one shaken off, not %d", g.shaken);
    start_chase(&g); CHECK(g.police == 11 && !g.block, "the second is longer");
    g.x = lane_x(1); u32 rams = 0; int hits = 0;
    for (int i = 0; i < 60 * 40; i++) { g.police = 5; rams |= go(none, 1, false); if (g.events & EV_SMASH) hits++; CHECK(g.state == ST_PLAY, "a ram alone never ends the run"); if (g.state != ST_PLAY) break; }
    CHECK(rams & EV_LUNGE && hits, "patrol cars ram");
    start_chase(&g); CHECK(g.block == 1, "the third closes the road");
    int was = garage.shaken; g.shaken = 7; g.banked_shaken = 0;
    garage_bank(&g); garage_bank(&g); CHECK(garage_shaken() == was + 7, "counted once in the garage");

    /* every accident: nothing goes mad, the car stands straight again after a repair */
    int styles = 0;
    for (int kind = 0; kind < K_COUNT; kind++) for (int type = OB_SEDAN; type <= OB_PICKUP; type++) for (int side = 0; side < 2; side++) {
        static const u8 TYPE[K_COUNT] = { [K_POUET] = 1, [K_ESTATE] = 1, [K_BOSO] = 1, [K_DEKO] = 2, [K_CARGO] = 2, [K_COACH] = 2, [K_TANKER] = 2, [K_SWEET] = 2, [K_RESCUE] = 3, [K_LAND] = 4,
            [K_TAXI] = 1, [K_FARM] = 4, [K_LOGS] = 2, [K_WORKS] = 2, [K_TRENCH] = 1, [K_PIPE] = 4, [K_BLOCK_CAR] = 1, [K_BLOCK_BUS] = 2 };
        if (kind ? TYPE[kind] != type : false) continue;
        empty(); g.next_works = g.next_toll = 1e9f; g.x = lane_x(1);
        g.ob[0] = (Obstacle){ .type = (u8)type, .kind = (u8)kind, .s = g.t + (side ? 0 : 7.6f), .x = lane_x(1), .from_x = lane_x(1), .planned = true };
        g.ob[1] = (Obstacle){ .type = OB_TRUCK, .s = g.t + 40, .x = lane_x(1), .planned = true };
        head_on(&g, &g.ob[0]);
        CHECK(g.state == ST_DEAD, "type %d kind %d is an accident", type, kind);
        styles |= 1 << g.crash;
        for (int i = 0; i < 60 * 8; i++) {
            game_step(&g, &none);
            if (!(fabsf(g.x) < 9 && g.y > -1 && g.y < 9 && fabsf(g.tumble) < 8 && g.flat < 2 && fabsf(g.squash) < 1 && fabsf(g.t - g.ob[1].s) < 400)) { CHECK(0, "type %d kind %d side %d after %d steps: x %.1f y %.1f tumble %.1f flat %.1f squash %.1f", type, kind, side, i, g.x, g.y, g.tumble, g.flat, g.squash); break; }
        }
        g.can_repair = true; garage.wrenches = 1; garage.coins = 0;
        game_repair(&g);
        go(none, 120, true);
        CHECK(g.squash == 0 && g.tumble == 0 && g.state == ST_PLAY, "type %d kind %d side %d: straight after the repair, state %d", type, kind, side, g.state);
    }
    printf("accidents: styles %x\n", styles);

    /* in traffic: signals start and end in front of the player, horns are heard */
    int turns = 0, brakes = 0, honks = 0, late = 0, sites = 0; bool on[MAX_OB] = { 0 };
    for (int s = 1; s <= 12; s++) {
        memset(&g, 0, sizeof g); game_start(&g, (u32)s * 7717u, false);
        for (int i = 0; i < 60 * 120 && g.state == ST_PLAY; i++) {
            Input in; bot_drive(&g, &in); g.invuln = 1; g.life = 1; game_step(&g, &in);
            if (g.events & EV_HONK) honks++;
            for (int k = 0; k < MAX_SITE; k++) sites += g.site[k].on && g.site[k].what == SITE_TOLL && g.site[k].passed && g.site[k].s - g.t > -1;
            for (int k = 0; k < MAX_OB; k++) {
                const Obstacle *o = &g.ob[k]; bool now = o->type && obstacle_signal(o, g.time);
                if (now && !on[k]) turns++;
                on[k] = now;
                if (o->type && o->kind == K_TAXI) CHECK(!now, "green taxis give no signal");
                if (o->type && o->brake_at == g.time) brakes++;
                if (now && g.time > o->turn_at && g.time < o->turn_at + SIGNAL_TURN * 0.8f && fabsf(o->s - g.t) < 9 && g.boost < 1.05f) late++;
            }
        }
    }
    printf("24 min of traffic: %d signals, %d braking, %d horns, %d late steps, %d toll steps\n", turns, brakes, honks, late, sites);
    CHECK(turns > 100 && brakes > 50 && honks > 20, "the traffic is alive");
    CHECK(late == 0, "nobody turns in front of the bumper");
    printf(fails ? "%d FAILED\n" : "STREET OK\n", fails);
    return fails != 0;
}
