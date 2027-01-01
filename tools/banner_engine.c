/* The engine of the ANKI Horizon 31 starting up, for the HOME menu (tools/banner_sound.py): raw 16-bit mono at AUDIO_RATE. */
#include <stdio.h>
#include "../src/core/engine.c"
/* seconds, waves a second, load, turbo whistle, volume: joined by straight lines */
static const float KEY[][5] = {
    { 0.00f, 9, 0.0f, 0, 0 }, { 0.42f, 9, 0.0f, 0, 0 }, { 0.48f, 20, 0.7f, 0, 0.9f }, { 0.62f, 24, 0.5f, 0, 0.8f }, { 0.78f, 19, 0.2f, 0, 0.7f },
    { 1.18f, 58, 1.0f, 0.75f, 1.0f }, { 1.30f, 60, 1.0f, 0.8f, 1.0f }, { 1.36f, 54, 0.1f, 0, 0.7f }, { 1.95f, 18, 0.05f, 0, 0.55f }, { 3.00f, 14, 0.05f, 0, 0.5f } };
int main(void) {
    enum { BLOCK = 160 };
    engine_init();
    to_family = EN_SIX;
    for (int n = 0, k = 0; n < 3 * AUDIO_RATE; n += BLOCK) {
        float t = (float)n / AUDIO_RATE, out[BLOCK] = { 0 }, v[5];
        s16 pcm[BLOCK];
        while (k < (int)(sizeof KEY / sizeof *KEY) - 2 && t >= KEY[k + 1][0]) k++;
        float u = (t - KEY[k][0]) / (KEY[k + 1][0] - KEY[k][0]);
        for (int i = 1; i < 5; i++) v[i] = KEY[k][i] + (KEY[k + 1][i] - KEY[k][i]) * u;
        to_hz = v[1]; to_load = v[2]; to_whistle = v[3]; to_vol = v[4];
        engine_mix(out, BLOCK);
        for (int i = 0; i < BLOCK; i++) pcm[i] = (s16)clampf(out[i], -32767, 32767);
        fwrite(pcm, sizeof pcm, 1, stdout);
    }
    return 0;
}
