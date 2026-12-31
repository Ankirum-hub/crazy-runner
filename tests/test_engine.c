/* The engines: every family sounds, none like another, no click, no saturation, and how long one second takes to compute.
 * Usage: test_engine [out.wav: each family climbs through its gears, 9 seconds each, in the order of EngineId] */
#include "../src/core/engine.h"
#include "../src/core/audio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int bad;
static void check(bool ok, const char *what, int k) { if (!ok) { printf("FAIL %s (%d)\n", what, k); bad++; } }
#define FRAME 533
#define SECONDS 9
#define N (SECONDS * 60 * FRAME)
#define BANDS 24
int main(int argc, char **argv) {
    static float b[N];
    static double band[EN_COUNT][BANDS];
    static Game g;
    int count[EN_COUNT] = { 0 }, car_of[EN_COUNT];
    FILE *out = argc > 1 ? fopen(argv[1], "wb") : NULL;
    u8 head[44] = { 0 };
    if (out) fwrite(head, 1, 44, out);
    clock_t c = clock();
    engine_init();
    printf("start-up: %.1f ms\n", (double)(clock() - c) * 1000 / CLOCKS_PER_SEC);
    for (int i = CAR_COUNT - 1; i >= 0; i--) { count[engine_of(i)]++; car_of[engine_of(i)] = i; }
    for (int e = 0; e < EN_COUNT; e++) {
        check(count[e] > 0, "a family without a car", e);
        if (!count[e]) continue;
        memset(&g, 0, sizeof g); memset(b, 0, sizeof b);
        g.speed_mul = g.boost = 1; g.grounded = true; g.car = car_of[e];
        int ups = 0;
        double spent = 0;
        for (int i = 0; i < SECONDS * 60; i++) {
            g.state = i < (SECONDS - 1) * 60 ? ST_PLAY : ST_PAUSE; /* silence at the end */
            g.speed = 20 + 80 * (float)i / (SECONDS * 60);
            ups += engine_step(&g);
            c = clock();
            engine_mix(b + i * FRAME, FRAME);
            spent += (double)(clock() - c) / CLOCKS_PER_SEC;
        }
        check(ups >= 5, "gears", e);
        double sum = 0, peak = 0, jump = 0, tail = 0;
        for (int i = 0; i < N; i++) {
            check(isfinite(b[i]), "not a number", e);
            if (i < N - AUDIO_RATE) sum += b[i] * b[i];
            if (fabs(b[i]) > peak) peak = fabs(b[i]);
            if (i && fabs(b[i] - b[i - 1]) > jump) jump = fabs(b[i] - b[i - 1]);
            if (i > N - AUDIO_RATE / 4) tail = fmax(tail, fabs(b[i]));
        }
        double rms = sqrt(sum / (N - AUDIO_RATE));
        check(rms > 600 && rms < 2600, "level", e); check(peak < 9000, "peak", e); check(tail < 1, "silence", e);
        /* how loud it is in each band, 60 Hz to 12 kHz: the same measure for all */
        double all = 0;
        for (int k = 0; k < BANDS; k++) {
            float f = 2 * sinf(3.14159f * 60 * powf(200, (float)k / BANDS) / AUDIO_RATE), l = 0, h = 0;
            for (int i = 0; i < N - AUDIO_RATE; i++) { l += f * h; h += f * (b[i] - l - 0.25f * h); band[e][k] += h * h; }
            band[e][k] = log(band[e][k] + 1); all += band[e][k];
        }
        for (int k = 0; k < BANDS; k++) band[e][k] -= all / BANDS;
        double close = 1e9;
        int who = 0;
        for (int o = 0; o < e; o++) {
            double d = 0;
            for (int k = 0; k < BANDS; k++) d += (band[e][k] - band[o][k]) * (band[e][k] - band[o][k]);
            d = sqrt(d / BANDS) * 4.34; if (d < close) { close = d; who = o; }
        }
        printf("%d %-9s %-14s level %5.0f peak %5.0f step %5.0f, %2d gears, %.2f ms a second", e, CARS[car_of[e]].brand, CARS[car_of[e]].model, rms, peak, jump, ups, spent * 1000 / SECONDS);
        if (e) { printf(", closest: %d at %.1f dB\n", who, close); check(close > 1.5, "too close to another", e); } else puts("");
        if (out) for (int i = 0; i < N; i++) { s16 v = (s16)(b[i] * 3); fwrite(&v, 2, 1, out); }
    }
    if (out) {
        u32 data = (u32)(ftell(out) - 44), riff = data + 36, fmt = 16, rate = AUDIO_RATE, bps = AUDIO_RATE * 2;
        u16 pcm = 1, ch = 1, al = 2, bits = 16;
        memcpy(head, "RIFF", 4); memcpy(head + 4, &riff, 4); memcpy(head + 8, "WAVEfmt ", 8); memcpy(head + 16, &fmt, 4);
        memcpy(head + 20, &pcm, 2); memcpy(head + 22, &ch, 2); memcpy(head + 24, &rate, 4); memcpy(head + 28, &bps, 4);
        memcpy(head + 32, &al, 2); memcpy(head + 34, &bits, 2); memcpy(head + 36, "data", 4); memcpy(head + 40, &data, 4);
        rewind(out); fwrite(head, 1, 44, out); fclose(out);
    }
    puts(bad ? "ENGINE TESTS FAILED" : "engine tests OK");
    return bad != 0;
}
