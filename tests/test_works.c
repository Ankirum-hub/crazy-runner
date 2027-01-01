/* Road works: the rules of each kind, nobody drives through them, and a way through at any speed for a driver with human
 * reactions. Usage: tests/test_works.sh */
#include "../src/core/game.h"
static float test_speed = 40; /* the speed of the whole run, instead of the one that grows with time */
#undef SPEED_START
#undef SPEED_RISE
#undef SPEED_CLIMB
#define SPEED_START test_speed
#define SPEED_RISE 0
#define SPEED_CLIMB 0
#include "../src/core/game.c"
#include <stdio.h>

static Game g;
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void one(int type, int kind) { /* an empty straight road with one piece of works in the lane of the car */
    memset(&g, 0, sizeof g);
    game_start(&g, 1, false);
    memset(g.ob, 0, sizeof g.ob); memset(g.coin, 0, sizeof g.coin); memset(g.site, 0, sizeof g.site);
    g.next_row = 1e9f; g.x = lane_x(1);
    add_kind(&g, type, kind, g.t + 60, lane_x(1));
}
static void straight(void) { for (int i = 0; i < ROAD_RING; i++) g.road.seg[i].curve = 0; }
static u32 go(int jump_at, bool duck, int steps) {
    u32 e = 0;
    for (int i = 0; i < steps && g.state == ST_PLAY; i++) { Input in = { .jump = i == jump_at, .duck = duck }; straight(); game_step(&g, &in); e |= g.events; }
    return e;
}
static bool passable(const Obstacle *o) { return o->kind == K_TRENCH || o->kind == K_PIPE; }

int main(void) {
    /* rules */
    one(OB_TRUCK, K_WORKS); go(-1, false, 200); CHECK(g.end == END_CRASH, "a closed lane stops the car");
    one(OB_SEDAN, K_TRENCH); go(-1, false, 200); CHECK(g.end == END_CRASH, "a trench must be jumped");
    one(OB_PICKUP, K_PIPE); go(-1, false, 200); CHECK(g.end == END_CRASH, "a pipe must be passed flat");
    one(OB_PICKUP, K_PIPE); go(-1, true, 200); CHECK(g.state == ST_PLAY && g.x == lane_x(1), "flat under the pipe");
    int ok = 0;
    for (int j = 0; j < 120; j++) { one(OB_SEDAN, K_TRENCH); go(j, false, 200); ok += g.state == ST_PLAY; }
    CHECK(ok >= 25, "jump window over the trench: %d steps", ok);
    printf("trench jump window: %d steps\n", ok);
    one(OB_TRUCK, K_WORKS);
    { float at = g.dist + 60, worst = 0; g.x = lane_x(3);
      for (int i = 0; i < 80; i++) { go(-1, false, 1); worst = fmaxf(worst, fabsf(g.dist + g.ob[0].s - g.t - at)); }
      CHECK(worst < 0.05f, "works stand still on the road: moved %.3f m", worst); }

    /* whole runs of the bot: no vehicle inside or stopped before works while the run goes on */
    int through = 0, sites = 0, held = 0, clash = 0, exits = 0, lines[4] = { 0 };
    for (int s = 1; s <= 40; s++) {
        static const float V[5] = { 28, 36, 48, 60, 68 };
        test_speed = V[s % 5];
        memset(&g, 0, sizeof g); game_start(&g, (u32)s * 104729u, false);
        u8 seen[MAX_SITE] = { 0 };
        for (int i = 0; i < 60 * 100 && g.state == ST_PLAY; i++) {
            Input in; bot_drive(&g, &in); game_step(&g, &in);
            for (int k = 0; k < MAX_SITE; k++) {
                if (!g.site[k].on) { seen[k] = 0; continue; }
                float d = g.site[k].s - g.t;
                if (d > 0 && (g.exit.state == EX_ON || (g.exit.state == EX_AHEAD && g.dist + d > (float)(g.exit.from - g.exit.lane) * SEG_LEN))) clash++;
                if (!seen[k]) { seen[k] = 1; sites++;
                    bool t = false, p = false;
                    for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && g.ob[j].s == g.site[k].s) { t |= g.ob[j].kind == K_TRENCH; p |= g.ob[j].kind == K_PIPE; }
                    lines[t && p ? 3 : t ? 1 : p ? 2 : 0]++; }
                if (d > 226 || d < 0) continue;
                for (int j = 0; j < MAX_OB; j++) {
                    const Obstacle *o = &g.ob[j];
                    if (o->type && o->fly <= 0 && !obstacle_still(o) && fabsf(o->s - g.site[k].s) < obstacle_shape(o)->hl + 3) { if (!through++) printf("seed %d t %.1f: works %.1f m ahead, vehicle type %d kind %d at %.1f\n", s, g.time, d, o->type, o->kind, o->s - g.t); }
                }
            }
        }
        held += g.held; exits += g.exit.taken;
    }
    printf("%d lines of works (free %d, jump %d, under %d, both %d), %d steps with a vehicle in them, %d stopped before them\n", sites, lines[0], lines[1], lines[2], lines[3], through, held);
    printf("%d exits taken in these runs, %d steps with works on or beyond the way out\n", exits, clash);
    CHECK(exits > 20 && !clash, "works and exits meet");
    CHECK(sites > 100 && !through && !held, "vehicles and works meet");

    /* after a crash: the traffic queues up, and a repaired car finds the way clear */
    int waits = 0, inside = 0;
    test_speed = 40;
    for (int s = 1; s <= 30; s++) {
        memset(&g, 0, sizeof g); game_start(&g, (u32)s, false); g.next_works = 5; g.can_repair = true;
        for (int i = 0, near = 0; i < 60 * 30 && !near && g.state == ST_PLAY; i++) { /* the crash comes when works are in sight */
            Input in; bot_drive(&g, &in); game_step(&g, &in);
            for (int k = 0; k < MAX_SITE; k++) near |= g.site[k].on && g.site[k].s - g.t < 60 + 5 * (float)s;
        }
        if (g.state != ST_DEAD) finish(&g, END_CRASH);
        g.end = END_CRASH;
        for (int i = 0; i < 60 * 60; i++) {
            Input in = { 0 }; game_step(&g, &in);
            for (int k = 0; k < MAX_SITE; k++) for (int j = 0; j < MAX_OB && g.site[k].on; j++) {
                const Obstacle *o = &g.ob[j];
                float d = g.site[k].s - g.t;
                if (d > 0 && d < 226 && o->type && o->fly <= 0 && !obstacle_still(o) && fabsf(o->s - g.site[k].s) < obstacle_shape(o)->hl + 0.5f) inside++;
            }
        }
        waits += g.held;
        game_repair(&g);
        for (int k = 0; k < MAX_SITE; k++) for (int j = 0; j < MAX_OB && g.site[k].on; j++)
            CHECK(!g.ob[j].type || obstacle_still(&g.ob[j]) || g.ob[j].s < g.t || g.ob[j].s > g.site[k].s, "a vehicle left before the works, seed %d", s);
    }
    printf("after a crash: %d steps of waiting, %d inside the works\n", waits, inside);
    CHECK(waits > 0 && !inside, "the traffic must queue up");

    /* a driver who sees a line at 226 m at most, understands it in 0.35 s, and changes lane, jumps or goes flat; only works on the road */
    static const float V[] = { 28, 45, 68, 90, 120, 160, 190, 220 };
    static const int CARS_[] = { CAR_HORIZON31, CAR_MINIMO, CAR_HORIZON33 };
    for (int c = 0; c < 3; c++) for (int turbo = 0; turbo < 2; turbo++) for (int v = 0; v < 8; v++) {
        int done = 0, crash = 0, scrape_n = 0, walls = 0;
        test_speed = V[v];
        for (u32 seed = 1; seed <= 6; seed++) {
            memset(&g, 0, sizeof g); g.car = CARS_[c]; game_start(&g, seed * 31, false); g.time = 100; g.exit.next = g.next_toll = 1e9f;
            float aware = 0; int lane = -1, passed = 0; u32 dice = seed;
            for (int i = 0; i < 60 * 40 && g.state == ST_PLAY; i++) {
                bool any = false;
                for (int q = 0; q < MAX_SITE; q++) any |= g.site[q].on;
                g.next_works = any ? 1e9f : 0; g.next_power = g.next_letter = 1e9f; g.turbo = turbo ? 5 : 0; g.life = 0;
                float d = 1e9f, vel = game_velocity(&g);
                int k = -1;
                for (int q = 0; q < MAX_SITE; q++) if (g.site[q].on && g.site[q].s - g.t > -7 && g.site[q].s - g.t < d) { d = g.site[q].s - g.t; k = q; }
                Input in = { 0 };
                if (k >= 0 && d < 226) {
                    aware += STEP;
                    const Obstacle *in_lane[LANES] = { 0 };
                    for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && fabsf(g.ob[j].s - g.site[k].s) < 0.5f) in_lane[lane_at(g.ob[j].x)] = &g.ob[j];
                    if (aware > 0.35f && lane < 0) {
                        int at = lane_at(g.x), best = 99;
                        for (int l = 0; l < LANES; l++) if ((!in_lane[l] || passable(in_lane[l])) && abs(l - at) < best) { best = abs(l - at); lane = l; }
                    }
                    const Obstacle *o = in_lane[lane_at(g.x)];
                    float hit = o ? (d - obstacle_shape(o)->hl - PLAYER_HL) / vel : 9;
                    if (o && o->kind == K_TRENCH && hit < 0.22f && hit > 0) in.jump = true;
                    if (o && o->kind == K_PIPE && hit < 0.30f) in.duck = true;
                }
                float dx = lane >= 0 ? lane_x(lane) - g.x : 0;
                in.steer = clampf(dx * 1.6f, -1, 1);
                straight(); game_step(&g, &in);
                for (int j = 0; j < MAX_OB; j++) if (!obstacle_still(&g.ob[j])) g.ob[j].type = OB_NONE;
                if (g.state == ST_DEAD && !crash) printf("  first crash: seed %u t %.2f, x %.2f y %.2f flat %.2f, lane %d aware %.2f, line %.1f m ahead, on the ground %d\n", seed, (float)i * STEP, g.x, g.y, g.flat, lane, aware, d, g.grounded);
                if (g.events & EV_SCRAPE) scrape_n++;
                g.police = 0;
                float left = k >= 0 ? g.site[k].s - g.t : 9;
                if (k >= 0 && left < -5.5f && passed != 1) { /* behind: the next first line may find the car in any lane */
                    done++; passed = 1; aware = 0; lane = -1;
                    for (int j = 0; j < MAX_OB; j++) walls += g.ob[j].kind == K_WORKS && g.ob[j].type && fabsf(g.ob[j].s - g.site[k].s) < 0.5f;
                    bool second = false;
                    for (int q = 0; q < MAX_SITE; q++) second |= g.site[q].on && !g.site[q].first && g.site[q].s - g.t > 0 && g.site[q].s - g.t < vel * 1.9f;
                    if (!second && g.grounded) { g.x = lane_x(rng_int(&dice, LANES)); g.vx = 0; }
                    g.site[k].on = false;
                } else passed = 0;
            }
            crash += g.state == ST_DEAD;
        }
        printf("car %d%s at %3.0f m/s: %3d lines, %d closed lanes, %d scrapes, %d crashes\n", CARS_[c], turbo ? " + turbo" : "", V[v] * (turbo ? TURBO_SPEED : 1), done, walls, scrape_n, crash);
        CHECK(done > 20 && !crash && !scrape_n, "no way through at this speed");
    }
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails != 0;
}
