/* What a run earns after some time, to set the prices of the garage. The bot hardly ever crashes, so the length
 * of the run is given. Usage: build\earnings.exe */
#include "../src/core/game.h"
#include <stdio.h>
#include <string.h>
static Game g;
int main(void) {
    static const int AT[5] = { 20, 40, 60, 90, 120 };
    double sum[5] = { 0 }, points[5] = { 0 }, word[5] = { 0 };
    int runs[5] = { 0 };
    for (u32 s = 1; s <= 40; s++) {
        memset(&g, 0, sizeof g);
        game_start(&g, s * 7919u, false);
        for (int i = 1; i <= 60 * 120 && g.state == ST_PLAY; i++) {
            Input in;
            bot_drive(&g, &in);
            game_step(&g, &in);
            for (int k = 0; k < 5; k++) if (i == 60 * AT[k]) { sum[k] += g.coins; points[k] += g.score; word[k] += g.letters + g.won * LETTERS_LEN; runs[k]++; }
        }
    }
    for (int k = 0; k < 5; k++) printf("after %3d s: %4.0f coins, %6.0f points, %.1f letters (%d runs)\n", AT[k], sum[k] / (runs[k] ? runs[k] : 1), points[k] / (runs[k] ? runs[k] : 1), word[k] / (runs[k] ? runs[k] : 1), runs[k]);
    return 0;
}
