/* Does every picture fit in the room that view.h gives it? Looks at all places, on the highway and in its exits, at usual
 * and at very high speed, and compares what the exits cost with the plain highway. Usage: test_room [K N]  share K of the places */
#include "../src/core/view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static RenderList rl;
static Vtx dyn[MAX_DYN];
static Game g;
typedef struct { int layer[L_COUNT], items, worst; double vertices; int n; } Room;

int main(int argc, char **argv) {
    static const char *LN[L_COUNT] = { "sky", "road", "place", "world", "shadow", "beam", "smoke", "glow" };
    static const float SPEED[3] = { 0, 90, 220 };
    int share = argc > 2 ? atoi(argv[1]) : 0, shares = argc > 2 ? atoi(argv[2]) : 1, bad = 0;
    rl.dyn = dyn;
    garage_load("build/none", 0);
    for (route_place = share; route_place < PL_COUNT; route_place += shares) {
        Room r[3]; memset(r, 0, sizeof r);
        for (int k = 0; k < 6; k++) {
            route_time = k & 1 ? TM_STORM : TM_NIGHT;
            memset(&g, 0, sizeof g);
            game_init(&g, (u32)k + 1, 0); game_start(&g, (u32)k + 1, false);
            for (int i = 0; i < 60 * 100; i++) {
                Input in = { 0 };
                bot_drive(&g, &in);
                if (g.exit.state == EX_NONE && g.exit.next > g.time + 8) g.exit.next = g.time + 8;
                if (g.exit.state == EX_NONE && !(i / 1800 & 1)) g.next_rest = 0; /* every other half minute: a rest area */
                if (SPEED[k / 2] > 0) g.speed_mul = SPEED[k / 2] / g.speed;
                g.invuln = 1; g.life = 1;
                game_step(&g, &in);
                if (g.state != ST_PLAY) { game_start(&g, (u32)(i + k), false); continue; }
                if (i % 5) continue;
                view_build(&g, &rl, "START");
                Room *o = &r[g.exit.state == EX_NONE ? 0 : g.exit.kind == EX_KIND_REST ? 2 : 1];
                int v = 0;
                for (int l = 0; l < L_COUNT; l++) { if (rl.n[l] > o->layer[l]) o->layer[l] = rl.n[l]; v += rl.n[l]; }
                for (int m = 0; m < rl.n_item; m++) { const Mesh *q = view_mesh(rl.item[m].mesh); v += q->nv; }
                if (rl.n_item > o->items) o->items = rl.n_item;
                if (v > o->worst) o->worst = v;
                o->vertices += v; o->n++;
            }
        }
        for (int e = 0; e < 3; e++) {
            printf("place %2d %-7s vertices %6.0f, at most %6d; items %d/%d;", route_place, e == 2 ? "rests" : e ? "exits" : "highway", r[e].vertices / r[e].n, r[e].worst, r[e].items, MAX_ITEM);
            for (int l = 0; l < L_COUNT; l++) {
                int size = LAYER_AT[l + 1] - LAYER_AT[l];
                bool full = r[e].layer[l] + 6 > size;
                printf(" %s %d/%d%s", LN[l], r[e].layer[l], size, full ? " FULL" : "");
                bad += full;
            }
            printf("\n");
            if (r[e].items >= MAX_ITEM) { printf("FULL\n"); bad++; }
        }
    }
    return bad != 0;
}
