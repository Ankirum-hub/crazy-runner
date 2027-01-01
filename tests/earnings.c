/* What a run earns after some time, to set the prices of the garage, and what the combo, the fever and the coin rain add to it.
 * The bot hardly ever crashes, so the length of the run is given. Usage: earnings [best score to beat]   On Linux:
 * gcc -std=gnu11 -O2 -fopenmp tests/earnings.c src/core/{game,road,exits,bot,cars,places}.c -o build/earnings -lm */
#include "../src/core/game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Game g;
#pragma omp threadprivate(g)
int main(int argc, char **argv) {
    static const int AT[6] = { 60, 120, 180, 300, 600, 20 };
    const int best = argc > 1 ? atoi(argv[1]) : 0;
    double sum[6] = { 0 }, points[6] = { 0 }, driven = 0, fever = 0, rain = 0, paid = 0;
    int runs[6] = { 0 }, lines = 0, lost = 0, fevers = 0, duels = 0, wins = 0, passes = 0;
#pragma omp parallel for schedule(dynamic) reduction(+ : sum[:6], points[:6], runs[:6], driven, fever, rain, paid, lines, lost, fevers, duels, wins, passes)
    for (u32 s = 1; s <= 160; s++) {
        memset(&g, 0, sizeof g);
        g.best = best;
        game_start(&g, s * 7919u, false);
        for (int i = 1; i <= 60 * 600 && g.state == ST_PLAY; i++) {
            Input in;
            bot_drive(&g, &in);
            game_step(&g, &in);
            if (g.show.kind == SH_RIVAL && g.show.gone == STEP) { duels++; wins += g.show.won; }
#ifdef CR_PASS_KEY
            passes += g.pass_wait > 0 && in.pass && g.pass > 0;
#endif
            driven += STEP; fever += g.fever > 0 ? STEP : 0; rain += g.bank > 0 ? STEP : 0;
            fevers += (g.events & EV_FEVER) != 0; lost += (g.events & EV_COMBO_LOST) != 0;
            if (g.events & EV_COMBO) { lines++; paid += g.combo_paid; }
            for (int k = 0; k < 6; k++) if (i == 60 * AT[k]) { sum[k] += g.coins; points[k] += g.score; runs[k]++; }
        }
    }
    for (int k = 0; k < 6; k++) if (runs[k]) printf("after %3d s: %4.0f coins, %6.0f points (%d runs)\n", AT[k], sum[k] / runs[k], points[k] / runs[k], runs[k]);
    printf("rival: %d duels, %d won, %d bursts with Y\n", duels, wins, passes);
    const double min = driven / 60;
    printf("per minute: %.1f whole lines paying %.1f coins, %.1f combos lost, %.2f fevers (%.0f%% of the time), %.1f s of coin rain\n", lines / min, paid / min, lost / min, fevers / min, 100 * fever / driven, rain / min);
    return 0;
}
