/* The combo of coins, the fever, the coin rain and the panel of the best score: src/core/streak.h. Exit code 0 = all right. */
#include "../src/core/game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static Game g;
static float lane; /* where the car is held, whatever the bends do */
static void empty(int best) { /* a road without traffic */
    bool known = g.fever_known; u8 runs = g.fever_runs; /* they last from run to run */
    memset(&g, 0, sizeof g); g.fever_known = known; g.fever_runs = runs; g.best = best; game_start(&g, 7, false);
    g.next_row = g.next_power = g.next_letter = g.next_works = g.exit.next = 1e9f; g.x = 0;
}
static u32 go(int steps) { u32 e = 0; Input in = { 0 }; for (int i = 0; i < steps; i++) { g.x = lane; g.vx = 0; game_step(&g, &in); e |= g.events; } return e; }
/* five coins ahead; those from `off` on lie out of reach */
static void line(int id, int from, int off, bool jump) {
    g.line[id] = (CoinLine){ g.t + 12, 5, 0, false, false, jump };
    for (int k = 0; k < 5; k++) g.coin[k] = (Coin){ true, 1, g.t + 12 + 3 * (float)k, k >= from && k < off ? 0 : 6, 0.6f, false, false, (u8)id, false };
}
int main(void) {
    empty(0); line(1, 0, 5, false); u32 e = go(100);
    CHECK((e & EV_COMBO) && g.combo == 1 && g.coins == 5, "a whole line: combo %d, %d coins", g.combo, g.coins);
    line(2, 0, 5, false); go(100); CHECK(g.combo == 2 && g.coins == 10 + game_combo_pay(2) && g.picked == 10, "the second one pays: %d coins", g.coins);
    line(3, 9, 9, false); go(100); CHECK(g.combo == 2, "a line left alone changes nothing");
    line(4, 2, 5, false); go(100); CHECK(g.combo == 2, "nor does one taken on the way, from the middle");
    line(5, 0, 3, true); go(100); CHECK(g.combo == 2, "nor an arc that was not finished");
    line(6, 0, 3, false); e = go(100); CHECK(g.combo == 0 && (e & EV_COMBO_LOST), "a line begun and not finished: lost");
    empty(0); int fever_at = 0;
    for (int k = 1; k <= COMBO_FEVER && !fever_at; k++) { line(k, 0, 5, false); for (int i = 0; i < 100; i++) if (go(1) & EV_FEVER) { fever_at = k; break; } }
    CHECK(fever_at == COMBO_FEVER && g.combo == 0 && g.fever > 0, "the fever comes with line %d", fever_at);
    int had = g.coins; lane = lane_x(1); go((int)(FEVER_TIME * 60) + 60);
    CHECK(g.fever == 0 && g.coins - had > 15 && g.coins - had < 45, "one lane of fever is worth %d coins", g.coins - had);
    go(300); int left = 0; for (int i = 0; i < MAX_COIN; i++) left += g.coin[i].on; CHECK(left == 0, "%d coins left behind by the fever", left);

    /* what is said about it */
    lane = 0; empty(0); CHECK(g.fever_known, "the fever is known from now on"); go(900); CHECK(!g.fever_tip && !g.fever_told, "no need to explain it again");
    g.fever_known = false; g.fever_runs = 0;
    for (int r = 1; r <= FEVER_TEACH + 1; r++) {
        empty(0); int seen = 0; for (int i = 0; i < 900; i++) { go(1); seen += g.fever_tip == FT_HOW; }
        CHECK(r <= FEVER_TEACH ? seen > 180 && seen < 300 : !seen, "run %d: explained for %d steps", r, seen);
    }
    empty(0); int near_at = 0;
    for (int k = 1; k <= COMBO_FEVER; k++) { line(k, 0, 5, false); for (int i = 0; i < 100; i++) { go(1); if (g.fever_tip == FT_NEAR && !near_at) near_at = k; if (g.fever > 0) break; } }
    CHECK(near_at == COMBO_FEVER - 2, "nearly there, said at line %d", near_at);
    had = g.coins; while (g.fever > 0) go(1);
    CHECK(g.fever_tip == FT_OVER && g.fever_won >= g.coins - had && g.fever_won < g.coins - had + 6, "it brought %d, not %d", g.coins - had, g.fever_won);
    go(300); line(1, 0, 5, false); go(100); line(2, 0, 5, false); go(100); line(3, 0, 2, false); go(100); CHECK(g.fever_tip == FT_LOST, "a line not finished is explained");

    lane = 0; empty(0); go(300); g.power[0] = (Power){ PW_BANK, g.t + 5, 0, 1.1f }; go(20); CHECK(g.bank > 0, "coin rain");
    had = g.coins; go(700); CHECK(g.bank == 0, "it ends"); printf("coin rain, going straight on: %d coins\n", g.coins - had);

    /* the panel: beaten where it stands, once, and never moved from close by */
    double worst = 0; int passed = 0;
    for (u32 s = 1; s <= 12; s++) {
        memset(&g, 0, sizeof g); g.best = 5000 + 900 * (int)s; game_start(&g, s * 7919u, false);
        int mark = g.mark, times = 0; float stood = 0; double at = 0;
        for (int i = 0; i < 60 * 150 && g.state == ST_PLAY; i++) {
            Input in; bot_drive(&g, &in); double before = g.points; game_step(&g, &in);
            if (g.mark_at > 0 && !g.mark_passed && g.mark_at - g.dist < BEST_FIXED - 5) { if (stood > 0) CHECK(g.mark_at == stood, "it moves while it is close"); stood = g.mark_at; }
            if (before <= mark && g.points > mark) at = g.dist;
            if (g.events & EV_BEST) { times++; CHECK(g.points > mark && g.dist >= g.mark_at, "said too early"); worst = fmax(worst, fabs(g.dist - at) / game_velocity(&g)); }
        }
        if (g.state == ST_PLAY) CHECK(times == 1, "beaten once, not %d times", times);
        passed += times;
    }
    printf("best score: beaten in %d of 12 runs, at most %.1f s after the figure\n", passed, worst);
    CHECK(passed >= 8 && worst < 1.6, "the panel stands in the right place");
    empty(BEST_LEAST - 1); go(4000); CHECK(!g.mark_passed && g.mark_at == 0, "no panel for a small score");
    empty(0); g.fever = 3; g.combo = 5; g.bank = 5; g.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, g.t + 20, 0, 0, 0, 0, 0, 0, 0, .brake_at = 0 }; go(100);
    CHECK(g.state == ST_DEAD && !g.fever && !g.combo && !g.bank, "all of it ends with the run");
    puts(bad ? "streak: FAILED" : "streak: ok");
    return bad != 0;
}
