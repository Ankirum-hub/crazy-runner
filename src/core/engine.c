#include "engine.h"
#include <math.h>
#include "audio.h"

#define TAU 6.2831853f
#define barrier() __sync_synchronize()
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- the families -------------------------------------------------------------------
 * A wave is two turns of the crank: every cylinder fires once in it. Unequal cylinders and banks bring the low, uneven
 * notes (the burble of the V8, the flat six); equal ones the pure howl of the twelve. */
#define WAVE 1024
#define HARM 96
typedef struct {
    u8 cylinders;
    const char *order;       /* one letter for each firing: which exhaust pipe, A or B */
    float bank, uneven;      /* how much weaker pipe B is; and how much the cylinders differ */
    float soft, sharp;       /* harmonics of the firing note before the sound fades, at low and high load */
    float idle, top;         /* waves a second: 120 rpm each */
    float body, throat;      /* Hz: resonances of the exhaust and of the intake */
    float ring, breath;      /* how much of them; noise that follows the firing */
    float shake;             /* unsteadiness at low load */
    float vol;
} Family;
static const Family FAMILY[EN_COUNT] = {
    /*               cyl order           bank  unev  soft  sharp idle top  body throat ring breath shake vol */
    [EN_SIX]     = {  6, "ABABAB",       0.00f, 0, 0, 0,         14,  60,  180, 1400,  0.0f,  0.00f, 0.00f, 1.00f }, /* its waves are LOW and HIGH below */
    [EN_FOUR]    = {  4, "AAAA",         0.00f, 0.16f, 1.6f, 4.2f, 15, 62,  240,  950,  0.7f,  0.10f, 0.06f, 0.76f },
    [EN_KEI]     = {  3, "AAA",          0.00f, 0.10f, 2.0f, 5.0f, 18, 76,  420, 1900,  0.8f,  0.08f, 0.05f, 0.68f },
    [EN_ROTARY]  = {  4, "ABAB",         0.22f, 0.05f, 3.2f, 7.5f, 16, 80, 310, 2300,  0.6f,  0.14f, 0.22f, 0.62f },
    [EN_BOXER]   = {  6, "ABABAB",       0.42f, 0.14f, 1.2f, 3.2f, 14, 60,  150, 1150,  0.8f,  0.20f, 0.08f, 0.73f },
    [EN_VSIX]    = {  6, "ABABAB",       0.18f, 0.06f, 1.2f, 4.0f, 15, 70,  330, 1700,  0.8f,  0.10f, 0.03f, 0.65f },
    [EN_VEIGHT]  = {  8, "ABABABAB",     0.26f, 0.08f, 1.0f, 3.4f, 15, 66,  210, 1300,  0.7f,  0.12f, 0.04f, 0.68f },
    [EN_TWELVE]  = { 12, "ABABABABABAB", 0.10f, 0.04f, 0.9f, 2.0f, 14, 66,  270, 2100,  0.8f,  0.09f, 0.02f, 0.79f },
    [EN_VINTAGE] = {  8, "AAAAAAAA",     0.00f, 0.42f, 1.4f, 2.6f, 11, 44,  130,  800,  0.9f,  0.24f, 0.16f, 0.80f },
    [EN_LIMO]    = {  8, "ABBABAAB",     0.50f, 0.06f, 0.6f, 1.3f, 9,  38,   95,  480,  0.7f,  0.05f, 0.05f, 1.05f },
};
static const struct { u8 family; bool turbo; } CAR_ENGINE[CAR_COUNT] = { /* a new car: one line; EN_SIX otherwise */
    [CAR_HORIZON31] = { EN_SIX, true }, [CAR_HORIZON32] = { EN_SIX, true }, [CAR_HORIZON33] = { EN_SIX, true },
    [CAR_HORIZON34] = { EN_SIX, true }, [CAR_LADY] = { EN_SIX, true }, [CAR_GTO] = { EN_SIX, false },
    [CAR_R12] = { EN_FOUR, true }, [CAR_P520] = { EN_FOUR, false }, [CAR_MATATA] = { EN_FOUR, false },
    [CAR_MINIMO] = { EN_KEI, false }, [CAR_BITE] = { EN_KEI, false },
    [CAR_DORITO] = { EN_ROTARY, true }, [CAR_SPACE] = { EN_ROTARY, false },
    [CAR_RAVEN] = { EN_BOXER, true }, [CAR_B119] = { EN_BOXER, false },
    [CAR_XNS] = { EN_VSIX, false }, [CAR_GT45] = { EN_VEIGHT, true },
    [CAR_PESTO] = { EN_TWELVE, false }, [CAR_COACH] = { EN_TWELVE, false }, [CAR_E112] = { EN_TWELVE, true },
    [CAR_B53] = { EN_VINTAGE, false }, [CAR_SOUL] = { EN_LIMO, false },
    [CAR_T86] = { EN_FOUR, false }, [CAR_CAPY] = { EN_KEI, false }, [CAR_COP] = { EN_SIX, true },
};
EngineId engine_of(int car) { return (EngineId)CAR_ENGINE[car].family; }
bool engine_turbo(int car) { return CAR_ENGINE[car].turbo; }

static s16 wave[EN_COUNT][2][WAVE + 1]; /* low and high load */
static void draw(s16 *out, const float *re, const float *im, float drive, float level) {
    static float s[WAVE], v[WAVE];
    float sum = 0;
    for (int i = 0; i < WAVE; i++) { s[i] = sinf((float)i / WAVE * TAU); v[i] = 0; }
    for (int k = 1; k <= HARM; k++) if (re[k] != 0 || im[k] != 0)
        for (int i = 0; i < WAVE; i++) { int p = i * k; v[i] += im[k] * s[p & (WAVE - 1)] + re[k] * s[(p + WAVE / 4) & (WAVE - 1)]; }
    for (int i = 0; i < WAVE; i++) sum += v[i] * v[i];
    float gain = drive / sqrtf(sum / WAVE);
    sum = 0;
    for (int i = 0; i < WAVE; i++) { v[i] = tanhf(v[i] * gain); sum += v[i] * v[i]; }
    gain = level / sqrtf(sum / WAVE);
    for (int i = 0; i <= WAVE; i++) out[i] = (s16)clampf(v[i & (WAVE - 1)] * gain, -32000, 32000);
}
void engine_init(void) {
    static const float LOW[13] = { 0, .10f, .16f, .34f, .12f, .10f, .55f, .06f, .06f, .20f, .03f, .03f, .16f };
    static const float HIGH[13] = { 0, .05f, .10f, .28f, .08f, .10f, .50f, .10f, .10f, .34f, .08f, .08f, .32f };
    static float re[HARM + 1], im[HARM + 1];
    for (int e = 0; e < EN_COUNT; e++) for (int load = 0; load < 2; load++) {
        const Family *f = &FAMILY[e];
        for (int k = 1; k <= HARM; k++) {
            re[k] = im[k] = 0;
            if (e == EN_SIX) { /* the straight six the game started with; odd phases keep it from sounding like an organ */
                if (k > 12) continue;
                float a = (float)(k * k) * (load ? 0.9f : 1.7f), g = load ? HIGH[k] : LOW[k];
                re[k] = g * sinf(a); im[k] = g * cosf(a);
                continue;
            }
            for (int c = 0; c < f->cylinders; c++) {
                float g = (f->order[c] == 'B' ? 1 - f->bank : 1) * (1 + f->uneven * sinf((float)(c * c) * 2.3f + 0.7f)), a = (float)(k * c) / f->cylinders * TAU;
                re[k] += g * cosf(a); im[k] += g * sinf(a);
            }
            float x = (float)k / ((load ? f->sharp : f->soft) * f->cylinders), fade = 1 / (1 + x * x), a = (float)(k * k) * 0.021f;
            float r = re[k], cs = cosf(a) * fade, sn = sinf(a) * fade;
            re[k] = r * cs - im[k] * sn; im[k] = r * sn + im[k] * cs;
        }
        draw(wave[e][load], re, im, load ? 1.2f : 0.8f, 7000);
    }
}

/* ---- game side ------------------------------------------------------------------------ */
static volatile float to_hz = 14, to_vol, to_load, to_whistle;
static volatile int to_family;
bool engine_step(const Game *g) {
    static int gear;
    static float rpm = 0.4f, spool;
    bool drive = g->state == ST_PLAY, up = false;
    const Family *f = &FAMILY[engine_of(g->car)];
    float v = game_velocity(g);
    /* ten gears spread over the speeds of the game; past the last one the engine just screams */
    static const float TOP[10] = { 24, 32, 41, 50, 60, 78, 100, 128, 164, 210 };
    if (gear < 9 && v > TOP[gear]) { gear++; up = drive && v > 20; }
    else if (gear > 0 && v < TOP[gear - 1] * 0.86f) gear--;
    float want = clampf(v / TOP[gear], 0.18f, 1.6f);
    if (drive && !g->grounded) want += 0.12f; /* wheels spin freely */
    rpm += (want - rpm) * 0.16f;
    if (up) spool = 0;
    spool += ((drive ? clampf(rpm, 0, 1.2f) : 0) - spool) * 0.02f;
    to_family = engine_of(g->car);
    to_hz = f->idle + (f->top - f->idle) * rpm;
    to_load = drive ? clampf(rpm * 1.1f, 0, 1) : 0.1f;
    to_whistle = drive && engine_turbo(g->car) ? spool : 0;
    to_vol = (drive ? (0.15f + 0.05f * rpm) * (g->fever > 0 ? 0.6f : 1) : g->state == ST_DEAD && g->end == END_BUSTED ? 0.10f : 0) * f->vol;
    return up;
}

/* ---- mixer side ----------------------------------------------------------------------- */
void engine_mix(float *out, int frames) {
    static float ph, hz = 14, vol, load, whistle, wph, b1, b2, t1, t2, lope = 1, noise;
    static int family;
    static u32 r = 5;
    float ease = 1.0f - expf(-(float)frames / (AUDIO_RATE * 0.05f)), k = ease / (float)frames;
    float vol1 = to_vol, hz1 = to_hz, load1 = to_load, wh1 = to_whistle;
    if (family != to_family) { family = to_family; hz = hz1; }
    if (vol < 0.001f && vol1 < 0.001f) { vol = vol1; hz = hz1; load = load1; whistle = wh1; b1 = b2 = t1 = t2 = 0; return; }
    const Family *f = &FAMILY[family];
    const s16 *lo = wave[family][0], *hi = wave[family][1];
    float d_hz = (hz1 - hz) * k, d_vol = (vol1 - vol) * k, d_load = (load1 - load) * k, d_wh = (wh1 - whistle) * k;
    /* two resonances that stay where they are while the notes climb through them: what makes a pipe of it */
    float fb = 2 * sinf(TAU / 2 * f->body / AUDIO_RATE), ft = 2 * sinf(TAU / 2 * f->throat / AUDIO_RATE);
    float ring = f->ring, dry = 1 - 0.35f * ring, breath = f->breath, rough = f->shake * (1 - 0.8f * load);
    for (int i = 0; i < frames; i++) {
        hz += d_hz; vol += d_vol; load += d_load; whistle += d_wh;
        ph += hz * (float)WAVE / AUDIO_RATE;
        if (ph >= WAVE) { ph -= WAVE; r = r * 1664525u + 1013904223u; lope = 1 + rough * (float)(s16)(r >> 16) / 32768; } /* no two turns alike */
        int p = (int)ph;
        float u = ph - (float)p;
        float a = lo[p] + (lo[p + 1] - lo[p]) * u, b = hi[p] + (hi[p + 1] - hi[p]) * u;
        float s = (a + (b - a) * load) * lope;
        if (ring > 0) {
            r = r * 1664525u + 1013904223u;
            noise += ((float)(s16)(r >> 16) * fabsf(s) * (1.0f / 9000) - noise) * 0.5f;
            s += noise * breath * (0.4f + 0.6f * load);
            b2 += fb * b1; b1 += fb * (s - b2 - 0.5f * b1);
            t2 += ft * t1; t1 += ft * (s - t2 - 0.7f * t1);
            s = s * dry + (b1 * 0.5f + t1 * 0.6f * load) * ring;
        }
        if (whistle > 0.05f) {
            wph += (1500 + 3300 * whistle) / AUDIO_RATE;
            if (wph >= 1) wph -= 1;
            float w = wph * 4 - 2; /* close to a sine, without computing one */
            s += w * (2 - fabsf(w)) * whistle * whistle * 420;
        }
        out[i] += s * vol;
    }
}
