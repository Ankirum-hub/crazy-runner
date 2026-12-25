/* Runs a bot game through the audio code: checks it and writes build/audio_test.wav to listen to.
 * Usage: test_audio radio_dir out.wav */
#include "../src/core/audio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int bad;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static FILE *out;
static long total;
static double level(s16 *b, int n) { double s = 0; for (int i = 0; i < n; i++) s += (double)b[i] * b[i]; return sqrt(s / n); }
static Game g;
static double t_mix, t_dec;
static int blank; /* frames without a song name: a host speaks, or the radio is off */
static double run(float seconds, bool bot, int *clipped) { /* returns the average level */
    s16 b[534 * 2];
    double sum = 0;
    int n = (int)(seconds * 60);
    for (int i = 0; i < n; i++) {
        Input in = { 0 };
        if (bot) bot_drive(&g, &in);
        if (bot || g.state == ST_DEAD) game_step(&g, &in); else g.events = 0;
        audio_step(&g);
        clock_t a = clock();
        while (audio_decode()) {}
        clock_t c = clock();
        audio_mix(b, 533);
        RadioHud h;
        audio_hud(&h, STEP);
        if (!h.line[0]) blank++;
        else if (strcmp(h.line, "TUNING...") && !strstr(h.line, " - ")) check(false, h.line);
        t_mix += (double)(clock() - c) / CLOCKS_PER_SEC; t_dec += (double)(c - a) / CLOCKS_PER_SEC;
        for (int k = 0; k < 1066; k++) if (abs(b[k]) >= 32767) ++*clipped;
        sum += level(b, 1066);
        if (out) fwrite(b, 4, 533, out);
        total += 533;
    }
    return sum / n;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    check(audio_init(argv[1], NULL, NULL, 0, 5), "init");
    out = fopen(argv[2], "wb");
    u8 head[44] = { 0 };
    if (out) fwrite(head, 1, 44, out);
    RadioHud h;
    int clip = 0;
    game_init(&g, 3, 0);
    game_start(&g, 3, false);
    char first[96] = "";
    for (int s = 0; s < 7; s++) { /* six stations, then off */
        double v = run(14, true, &clip);
        audio_hud(&h, 0.1f);
        printf("%-24s | %-60s | level %.0f\n", h.station, h.line, v);
        check(v > (s == 6 ? 300 : 1500) && v < 12000, "level");
        check(audio_station() == (s == 6 ? -1 : s), "station order");
        check(strcmp(first, h.station) != 0, "station name changes");
        snprintf(first, sizeof first, "%s", h.station);
        audio_tune(1);
        if (g.state != ST_PLAY) game_start(&g, 4, false);
    }
    printf("frames without a song name: %d\n", blank);
    check(blank > 14 * 60, "no subtitles while a host speaks");
    check(audio_station() == 0, "back to the first station");
    audio_tune(-1);
    check(audio_station() == -1, "off");
    run(1, false, &clip);
    /* each effect alone, radio off */
    memset(&g, 0, sizeof g);
    g.state = ST_PAUSE;
    run(1, false, &clip);
    for (int k = 0; k < 12; k++) {
        s16 b[1066];
        double peak = 0;
        g.events = 1u << k;
        audio_step(&g);
        g.events = 0;
        for (int i = 0; i < 100; i++) {
            audio_mix(b, 533);
            if (out) fwrite(b, 4, 533, out);
            total += 533;
            double v = level(b, 1066);
            if (v > peak) peak = v;
            audio_step(&g);
        }
        printf("event %4d peak level %.0f, after %.0f\n", 1 << k, peak, level(b, 1066));
        check(peak > 1000, "effect is audible");
        check(level(b, 1066) < 30, "effect ends");
    }
    printf("clipped samples: %d of %ld; per second of sound: decode %.2f ms, mix %.2f ms\n", clip, total * 2,
           t_dec * 1000 / ((double)total / AUDIO_RATE), t_mix * 1000 / ((double)total / AUDIO_RATE));
    check(clip < total / 500, "clipping");
    if (out) {
        u32 data = (u32)total * 4, riff = data + 36, fmt = 16, rate = AUDIO_RATE, bps = AUDIO_RATE * 4;
        u16 pcm = 1, ch = 2, al = 4, bits = 16;
        memcpy(head, "RIFF", 4); memcpy(head + 4, &riff, 4); memcpy(head + 8, "WAVEfmt ", 8); memcpy(head + 16, &fmt, 4);
        memcpy(head + 20, &pcm, 2); memcpy(head + 22, &ch, 2); memcpy(head + 24, &rate, 4); memcpy(head + 28, &bps, 4);
        memcpy(head + 32, &al, 2); memcpy(head + 34, &bits, 2); memcpy(head + 36, "data", 4); memcpy(head + 40, &data, 4);
        rewind(out); fwrite(head, 1, 44, out); fclose(out);
    }
    audio_exit();
    puts(bad ? "AUDIO TESTS FAILED" : "audio tests OK");
    return bad != 0;
}
