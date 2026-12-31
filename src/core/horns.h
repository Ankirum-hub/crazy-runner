/* Horns, the gate of the express lane and the squeal of a patrol car, included by audio.c: drawn once at start-up like its other sounds. */
#define HORN_SECONDS 0.34f, 0.42f, 0.75f, 1.00f, 1.25f, 0.55f, 0.50f
static float reed(float hz, float t) { /* one trumpet: buzzing, with a little breath at the start */
    float a = hz * t * TAU, v = 0;
    static const float H[7] = { 1, 0.8f, 0.62f, 0.45f, 0.32f, 0.2f, 0.12f };
    for (int k = 0; k < 7; k++) { if (hz * (float)(k + 1) > AUDIO_RATE * 0.4f) break; v += H[k] * sinf(a * (float)(k + 1) + (float)(k * k)); }
    return v * 0.33f;
}
static float held(float t, float len) { return clampf(t * 70, 0, 1) * clampf((len - t) * 30, 0, 1); }
static float horn_wave(int id, float t, float white, float *low) {
    switch (id) {
    case S_HORN: return t < 0.12f ? reed(660, t) * held(t, 0.12f) : t < 0.17f ? 0 : reed(660, t) * held(t - 0.17f, 0.17f); /* meep meep */
    case S_HORN + 1: return (reed(415, t) + reed(523, t)) * 0.6f * held(t, 0.42f);
    case S_HORN + 2: { float dip = 1 - 0.05f * expf(-t * 18); return (reed(147 * dip, t) + reed(185 * dip, t) + reed(220 * dip, t)) * 0.5f * held(t, 0.75f); }
    case S_HORN + 3: { /* show truck: a chord that opens note by note */
        static const float N[4] = { 220, 277.2f, 329.6f, 440 };
        float v = 0;
        for (int k = 0; k < 4; k++) if (t > 0.13f * (float)k) v += reed(N[k], t) * held(t - 0.13f * (float)k, 1.0f - 0.13f * (float)k);
        return v * 0.42f;
    }
    case S_HORN + 4: { /* a tune of our own for the gangs */
        static const float N[8] = { 392, 392, 587.3f, 523.3f, 466.2f, 523.3f, 392, 0 }, D[8] = { .11f, .11f, .2f, .11f, .11f, .2f, .41f, 9 };
        int k = 0; float at = t;
        while (at > D[k]) at -= D[k++];
        return N[k] > 0 ? reed(N[k], t) * 0.85f * held(at, D[k] * 0.9f) : 0;
    }
    case S_GATE: { float f = t < 0.16f ? 1046.5f : 1568, u = t < 0.16f ? t : t - 0.16f; return (sinf(f * t * TAU) + 0.3f * sinf(f * 2 * t * TAU)) * 0.55f * expf(-u * 9) * clampf(u * 300, 0, 1); }
    default: /* S_LUNGE: tyres */
        *low += (white - *low) * 0.3f;
        return (sinf(TAU * (900 * t + 380 * t * t) + *low * 2.5f) * 0.5f + *low * 0.4f) * held(t, 0.5f) * (1 - t);
    }
}
