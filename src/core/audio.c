#include "audio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "song.h"
#include "voice.h"
#include "menu.h"
#include "engine.h"
#include "daily.h"
#include "places.h"
#include "pack.h"

#define TAU 6.2831853f
#define MAX_STATION 8
#define MAX_CLIP 24           /* songs, and host lines, per station */
#define RING 32768            /* one second of radio, power of two */
#define BLOCK 1024
#define barrier() __sync_synchronize()

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- stations --------------------------------------------------------------------- */
typedef struct { char file[32], title[60], artist[28]; } Clip;
typedef struct { char file[32], feat[8]; float free_at; } React; /* free_at: not said again before this time */
#define MAX_REACT 12
typedef struct { char name[24], freq[8]; Clip song[MAX_CLIP], host[MAX_CLIP]; React react[MAX_REACT]; int songs, hosts, reacts; } Station;
static Station *stations;
static int n_station;
static char dir[64];

static void field(char *out, size_t n, char **p) { /* next "|" separated field */
    size_t len = strcspn(*p, "|\r\n"), use = len < n ? len : n - 1;
    memcpy(out, *p, use);
    out[use] = 0;
    *p += len;
    if (**p == '|') ++*p;
}
static void load_stations(void) {
    char path[96], line[200], kind[12];
    snprintf(path, sizeof path, "%s/stations.txt", dir);
    FILE *f = pack_text(path);
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        field(kind, sizeof kind, &p);
        if (!strcmp(kind, "station")) {
            if (n_station == MAX_STATION) break;
            Station *s = &stations[n_station++];
            field(s->name, sizeof s->name, &p); field(s->freq, sizeof s->freq, &p);
        } else if (n_station) {
            Station *s = &stations[n_station - 1];
            if (!strcmp(kind, "react") && s->reacts < MAX_REACT) {
                React *r = &s->react[s->reacts++];
                field(r->file, sizeof r->file, &p); field(r->feat, sizeof r->feat, &p);
            }
            bool song = !strcmp(kind, "track");
            int *n = song ? &s->songs : &s->hosts;
            if ((!song && strcmp(kind, "host")) || *n == MAX_CLIP) continue;
            Clip *c = song ? &s->song[(*n)++] : &s->host[(*n)++];
            field(c->file, sizeof c->file, &p); field(c->title, sizeof c->title, &p); field(c->artist, sizeof c->artist, &p);
        }
    }
    fclose(f);
}

/* ---- "my music": the player's own files, in a folder and its sub-folders ---------------- */
#define MAX_MINE 1000
static char **mine;            /* paths below my_dir */
static int n_mine, mine_at, my_station = -1; /* mine_at: next one of the shuffled list */
#ifdef CR_PC
#define MY_MUSIC_HELP "PUT MP3 FILES IN MUSIC / CRAZY RUNNER"
static char my_dir[280];
#else
#define MY_MUSIC_HELP "COPY MP3 FILES TO /3DS/CRAZYRUNNER/MUSIC"
static char my_dir[64];
#endif
static Clip my_clip[2];        /* two, so that the one on screen is never the one being written */
static char my_title[2][TITLE_MAX]; /* beside them: RadioHud.title */
static u32 radio_rng = 1;

static void scan(const char *sub, int depth) {
    char path[600];
    snprintf(path, sizeof path, "%s%s%s", my_dir, *sub ? "/" : "", sub);
    DIR *d = opendir(path);
    if (!d) return;
    for (struct dirent *e; n_mine < MAX_MINE && (e = readdir(d));) {
        if (e->d_name[0] == '.' || strlen(sub) + strlen(e->d_name) > 300) continue; /* also skips the "._" files of a Mac */
        snprintf(path, sizeof path, "%s%s%s", sub, *sub ? "/" : "", e->d_name);
        if (song_supported(e->d_name)) {
            if ((mine[n_mine] = malloc(strlen(path) + 1))) strcpy(mine[n_mine++], path);
        } else if (depth < 3 && !strchr(e->d_name, '.')) scan(path, depth + 1);
        else if (depth < 3) { /* a folder may have a dot in its name */
            char full[sizeof my_dir + 600];
            snprintf(full, sizeof full, "%s/%s", my_dir, path);
            DIR *t = opendir(full);
            if (t) { closedir(t); scan(path, depth + 1); }
        }
    }
    closedir(d);
}
static void shuffle_mine(void) {
    const char *last = n_mine ? mine[n_mine - 1] : NULL;
    for (int i = n_mine - 1; i > 0; i--) {
        int k = rng_int(&radio_rng, i + 1);
        char *t = mine[i]; mine[i] = mine[k]; mine[k] = t;
    }
    if (n_mine > 1 && mine[0] == last) { char *t = mine[0]; mine[0] = mine[n_mine - 1]; mine[n_mine - 1] = t; }
    mine_at = 0;
}
static const char *title_start(const char *path, const char **stop) { /* without the folders, the number of the track and the extension */
    const char *s = strrchr(path, '/'), *end = strrchr(path, '.');
    s = s ? s + 1 : path;
    const char *t = s;
    while (*t >= '0' && *t <= '9') t++;
    const char *sep = t + strspn(t, " "); /* a track number: "07 Song", "12. Song", "3 - Song", but not "99 Luftballons" */
    if (t > s && t - s < 4 && (*sep == '.' || *sep == '-' || *sep == '_' || (*s == '0' && sep > t))) {
        while (*t == ' ' || *t == '.' || *t == '-' || *t == '_') t++;
        if (t < end) s = t;
    }
    *stop = end;
    return s;
}
static char long_vowel(u8 a, u8 b) { /* "Tokyo" with its two long o */
    b &= 0xFE;
    return a == 0xC4 ? b == 0x80 ? 'A' : b == 0x92 ? 'E' : b == 0xAA ? 'I' : 0 : b == 0x8C ? 'O' : b == 0xAA ? 'U' : 0;
}
/* "03 - Beyonce - Halo.mp3" becomes "BEYONCE - HALO": the game's font only has capitals. */
static void file_title(char *out, size_t size, const char *path, int number) {
    static const char LATIN[65] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY";
    const char *end, *s = title_start(path, &end);
    size_t n = 0;
    char to;
    int letters = 0, lost = 0;
    for (; s < end && n + 1 < size; s++) {
        u8 c = (u8)*s;
        if (c == 0xC3 && ((u8)s[1] & 0xC0) == 0x80) c = (u8)LATIN[(u8)*++s & 63];
        else if (c == 0xCC || c == 0xCD) { s++; continue; } /* accent written on its own */
        else if ((c == 0xC4 || c == 0xC5) && (to = long_vowel(c, (u8)s[1]))) { s++; c = (u8)to; }
        else if (c >= 0x80) { if (c >= 0xC0) lost++; continue; }
        if (c >= 'a' && c <= 'z') c = (u8)(c - 32);
        if (c == '_') c = ' ';
        if (c < 32 || c > 90) c = c == '[' || c == '{' ? '(' : c == ']' || c == '}' ? ')' : ' ';
        letters += c > ' ';
        out[n++] = (char)c;
    }
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
    if (letters < 2 || lost > letters) snprintf(out, size, "SONG %d", number); /* Japanese titles, for instance */
}
/* one letter of UTF-8, 0 if it is broken; *s goes after it */
static u32 utf8_next(const char **s, const char *end) {
    const u8 *p = (const u8 *)*s;
    int more = *p < 0x80 ? 0 : *p >= 0xC2 && *p < 0xE0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : *p >= 0xF0 && *p < 0xF5 ? 3 : -1;
    u32 c = more <= 0 ? *p : *p & (0x3Fu >> more);
    if (more < 0 || more >= end - *s) { ++*s; return 0; }
    for (int i = 1; i <= more; i++) { if ((p[i] & 0xC0) != 0x80) { ++*s; return 0; } c = c << 6 | (p[i] & 0x3F); }
    *s += more + 1;
    return c;
}
/* A Mac may write the marks of kana on their own: "ka" then the mark for "ga". 0: these two do not go together. */
static u32 voiced(u32 kana, u32 mark) {
    const u32 row = kana >= 0x30A0 ? 0x60 : 0, k = kana - row;
    if (k >= 0x306F && k <= 0x307B && (k - 0x306F) % 3 == 0) return kana + (mark == 0x3099 ? 1 : 2);
    if (mark != 0x3099) return 0;
    if (k == 0x3046) return 0x3094 + row;
    return (k >= 0x304B && k <= 0x3061 && (k & 1)) || k == 0x3064 || k == 0x3066 || k == 0x3068 ? kana + 1 : 0;
}
/* The same name as it is written, for a font that has everything; empty when file_title is enough. */
static void own_title(char *out, size_t size, const char *path) {
    const char *end, *s = title_start(path, &end);
    size_t n = 0, before = 0; /* before: where the last letter starts */
    u32 last = 0;
    bool needed = false;
    while (s < end) {
        u32 c = utf8_next(&s, end);
        if ((c == 0x3099 || c == 0x309A) && voiced(last, c)) { c = voiced(last, c); n = before; }
        if (c == '_') c = ' ';
        if (c < 32 || c > 0xFFFF || (c >= 0xD800 && c < 0xE000) || (c >= 0x200B && c < 0x2010) || (c >= 0xFE00 && c < 0xFE10) || c == 0xFEFF) continue; /* not drawn */
        if (n + 4 > size) break;
        needed |= c >= 0x370 && !(c >= 0x1E00 && c < 0x2070); /* not for a quotation mark, nor a letter with an accent */
        before = n; last = c;
        if (c < 0x80) out[n++] = (char)c;
        else {
            if (c < 0x800) out[n++] = (char)(0xC0 | c >> 6);
            else { out[n++] = (char)(0xE0 | c >> 12); out[n++] = (char)(0x80 | (c >> 6 & 63)); }
            out[n++] = (char)(0x80 | (c & 63));
        }
    }
    while (n && out[n - 1] == ' ') n--;
    out[needed ? n : 0] = 0;
}

/* ---- radio: one thread writes the ring, another reads it --------------------------- */
static s16 (*ring)[2];
static volatile u32 ring_w, ring_r, ring_skip; /* sample counters; everything before ring_skip is dropped */
static volatile int wanted = -1;               /* station asked for by the game thread */
static int playing = -2;                       /* station the radio thread is on */
static Song *song;
static bool host_next;
static int last_song = -1, last_host = -1, failures;
/* what is on air, for the screen: the clip whose first sample is at now_at */
static const Clip *volatile now_clip;
static volatile bool now_host;
static volatile u32 now_at, now_id;

static int pick(int n, int last) {
    int k = rng_int(&radio_rng, n);
    return n > 1 && k == last ? (k + 1) % n : k;
}
static void on_air(const Clip *c, bool host) {
    failures = song ? 0 : failures + 1;
    if (!song) return;
    now_clip = c; now_host = host; now_at = ring_w;
    barrier();
    now_id++;
}
static void next_mine(void) {
    static int slot;
    char path[700];
    if (!n_mine) return;
    if (mine_at >= n_mine) shuffle_mine();
    const char *file = mine[mine_at++];
    snprintf(path, sizeof path, "%s/%s", my_dir, file);
    song = song_open(path, true);
    if (song) {
        file_title(my_clip[slot ^= 1].title, sizeof my_clip[0].title, file, mine_at);
        own_title(my_title[slot], sizeof my_title[0], file);
    }
    on_air(&my_clip[slot], false);
}
static void next_clip(const Station *s) {
    bool host = (host_next && s->hosts && !voice_busy()) || !s->songs; /* not over his own words, nor hers */
    int *last = host ? &last_host : &last_song;
    if (host && !s->hosts) return;
    int k = *last = pick(host ? s->hosts : s->songs, *last);
    const Clip *c = host ? &s->host[k] : &s->song[k];
    char path[112];
    snprintf(path, sizeof path, "%s/%s", dir, c->file);
    song = song_open(path, false);
    host_next = !host;
    on_air(c, host);
}
bool audio_decode(void) {
    if (voice_decode()) return true; /* first: it answers a button */
    int st = wanted;
    if (st != playing) {
        song_close(song);
        song = NULL;
        playing = st;
        host_next = true; /* a station greets whoever tunes in */
        last_song = last_host = -1;
        failures = 0;
        now_clip = NULL;
        ring_skip = ring_w;
        barrier();
    }
    if (st < 0 || failures >= (st == my_station ? n_mine : 8)) return false;
    if (!song) {
        if (st == my_station) next_mine(); else next_clip(&stations[st]);
        return song != NULL;
    }
    if (RING - (ring_w - ring_r) < BLOCK) return false;
    u32 at = ring_w & (RING - 1), room = RING - at;
    int n = song_read(song, ring + at, (int)(room < BLOCK ? room : BLOCK));
    if (n <= 0) { song_close(song); song = NULL; return true; }
    barrier();
    ring_w += (u32)n;
    return true;
}

/* ---- sound effects: drawn once at start-up, then only copied -------------------------- */
enum { S_COIN, S_JUMP, S_FLAT, S_LAND, S_LAUNCH, S_STOMP, S_SCRAPE, S_CRASH, S_BUSTED, S_POWER, S_SMASH, S_POWER_END,
       S_SHIFT, S_GEAR, S_TUNE, S_LINE, S_LOST, S_FEVER, S_BEST, S_THUNDER, S_SHELL,
       S_HORN /* one for each Horn */, S_GATE = S_HORN + 5, S_LUNGE, S_COUNT };
#include "horns.h"
static const float SECONDS[S_COUNT] = { 0.28f, 0.22f, 0.24f, 0.20f, 0.50f, 0.30f, 0.45f, 1.50f, 1.20f, 0.60f, 0.70f, 0.45f, 0.22f, 0.26f, 0.45f, 0.45f, 0.30f, 1.10f, 1.00f, 3.40f, 1.60f,
    HORN_SECONDS };
static s16 *fx[S_COUNT];
static int fx_len[S_COUNT];

static float square(float ph) { ph -= floorf(ph); return ph < 0.5f ? 1.0f : -1.0f; }
static void make_fx(int id) {
    u32 r = 77u + (u32)id;
    float ph = 0, ph2 = 0, low = 0, low2 = 0, len = SECONDS[id];
    for (int i = 0; i < fx_len[id]; i++) {
        float t = (float)i / AUDIO_RATE, u = t / len, v = 0, f = 0;
        float white = rng_float(&r) * 2 - 1;
        switch (id) {
        case S_COIN: f = t < 0.06f ? 987.8f : 1318.5f; ph += f / AUDIO_RATE;
            v = (square(ph) * 0.35f + sinf(ph * TAU) * 0.65f) * expf(-t * 11) * 0.55f; break;
        case S_JUMP: f = 220 + 520 * u; ph += f / AUDIO_RATE; low += (white - low) * 0.25f;
            v = (sinf(ph * TAU) * 0.55f + low * 0.5f) * (1 - u); break;
        case S_FLAT: f = 520 * expf(-t * 9) + 90; ph += f / AUDIO_RATE; ph2 += 27.0f / AUDIO_RATE;
            v = sinf(ph * TAU) * (0.7f + 0.3f * sinf(ph2 * TAU)) * (1 - u) * 0.8f; break;
        case S_LAND: f = 150 * expf(-t * 14) + 45; ph += f / AUDIO_RATE; low += (white - low) * 0.12f;
            v = (sinf(ph * TAU) * 0.9f + low * 0.9f) * expf(-t * 18); break;
        case S_LAUNCH: low += (white - low) * (0.03f + 0.35f * u); ph += (180 + 700 * u * u) / AUDIO_RATE;
            v = (low * 1.1f + sinf(ph * TAU) * 0.25f) * sinf(u * TAU / 2); break;
        case S_STOMP: f = 190 + 420 * sinf(clampf(u * 1.4f, 0, 1) * TAU / 4); ph += f / AUDIO_RATE;
            v = (sinf(ph * TAU) + 0.3f * sinf(ph * TAU * 3)) * expf(-t * 9) * 0.7f; break;
        case S_SCRAPE: low += (white - low) * 0.55f; low2 += (low - low2) * 0.10f; ph += 2350.0f / AUDIO_RATE; ph2 += 3170.0f / AUDIO_RATE;
            v = ((low - low2) * 0.9f + (sinf(ph * TAU) + sinf(ph2 * TAU)) * 0.13f * (0.5f + 0.5f * white)) * (1 - u) * (1 - u); break;
        case S_CRASH: case S_SMASH: low += (white - low) * (0.05f + 0.6f * expf(-t * 7)); f = 95 * expf(-t * 5) + 32; ph += f / AUDIO_RATE;
            v = low * 1.3f * expf(-t * 4) + sinf(ph * TAU) * 0.8f * expf(-t * 5);
            if (rng_int(&r, 2600) == 0) low2 = 1; /* falling glass */
            low2 *= 0.9985f; ph2 += (3100 + 900 * low2) / AUDIO_RATE;
            v += sinf(ph2 * TAU) * low2 * 0.16f * (1 - u); break;
        case S_BUSTED: f = 392 - 60 * floorf(t / 0.24f); if (f < 212) f = 212; ph += (f + 5 * sinf(t * 38)) / AUDIO_RATE;
            v = (square(ph) * 0.25f + sinf(ph * TAU) * 0.4f) * (1 - u); break;
        case S_POWER: { static const float N[6] = { 523.3f, 659.3f, 784, 1046.5f, 1318.5f, 1568 };
            int k = (int)(t / 0.065f); f = N[k > 5 ? 5 : k]; ph += f / AUDIO_RATE;
            v = (square(ph) * 0.22f + sinf(ph * TAU) * 0.4f) * (1 - u); break; }
        case S_LINE: { static const float N[3] = { 784, 987.8f, 1174.7f }; /* a whole line of coins: higher with every one, see audio_step */
            int k = (int)(t / 0.055f); f = N[k > 2 ? 2 : k]; ph += f / AUDIO_RATE;
            v = (sinf(ph * TAU) * 0.6f + sinf(ph * TAU * 2) * 0.2f + square(ph) * 0.10f) * expf(-fmaxf(0, t - 0.11f) * 9) * 0.8f; break; }
        case S_LOST: f = t < 0.11f ? 392 : 311.1f; ph += f / AUDIO_RATE; v = (sinf(ph * TAU) * 0.6f + square(ph) * 0.08f) * (1 - u); break;
        case S_FEVER: case S_BEST: { /* two fanfares */
            static const float N[2][8] = { { 523.3f, 622.3f, 784, 932.3f, 1046.5f, 1244.5f, 1568, 1568 }, { 784, 784, 784, 1046.5f, 1046.5f, 1318.5f, 1568, 1568 } };
            int k = (int)(t / 0.075f); f = N[id == S_BEST][k > 7 ? 7 : k]; ph += f / AUDIO_RATE; ph2 += f * 1.006f / AUDIO_RATE;
            v = (square(ph) * 0.16f + square(ph2) * 0.16f + sinf(ph * TAU) * 0.35f) * (t < 0.52f ? 1 : expf(-(t - 0.52f) * 5)); break; }
        case S_POWER_END: f = 900 - 620 * u; ph += f / AUDIO_RATE; v = (square(ph) * 0.2f + sinf(ph * TAU) * 0.35f) * (1 - u); break;
        case S_SHIFT: low += (white - low) * 0.6f; low2 += (low - low2) * 0.2f; /* turbo blow-off */
            v = (low - low2) * sinf(clampf(u * 6, 0, 1) * TAU / 4) * (1 - u) * (0.75f + 0.25f * sinf(t * 310)); break;
        case S_GEAR: low += (white - low) * 0.22f; low2 = floorf(t / 0.055f); f = t - low2 * 0.055f; ph += 88.0f / AUDIO_RATE; /* no turbo: the exhaust pops */
            v = (low * 1.5f + sinf(ph * TAU) * 0.5f) * clampf(f * 900, 0, 1) * expf(-f * 95) * (low2 < 3 ? 1 - 0.28f * low2 : 0); break;
        case S_TUNE: low += (white - low) * 0.5f; f = 600 + 900 * sinf(t * 23) * sinf(t * 7); ph += f / AUDIO_RATE; /* between two stations */
            v = low * 0.45f + sinf(ph * TAU) * 0.10f; v *= clampf((1 - u) * 5, 0, 1); break;
        case S_THUNDER: low += (white - low) * (0.012f + 0.10f * expf(-t * 3)); low2 += (low - low2) * 0.02f; /* a crack, then it rolls */
            v = (low * 3.2f * (0.55f + 0.45f * sinf(t * 9 + 2 * sinf(t * 3.1f))) - low2 * 0.8f) * expf(-t * 0.9f) * clampf(t * 30, 0, 1) * clampf((1 - u) * 3, 0, 1); break;
        case S_SHELL: low += (white - low) * 0.03f; f = 40 + 70 * expf(-t * 12); ph += f / AUDIO_RATE; /* a far thump, then crackling */
            v = sinf(ph * TAU) * expf(-t * 7) * 0.8f + low * 2.0f * expf(-t * 4);
            if (t > 0.35f && rng_int(&r, 700) == 0) low2 = 1;
            low2 *= 0.985f; v += white * low2 * 0.35f * (1 - u); break;
        default: v = horn_wave(id, t, white, &low); break;
        }
        if (i > fx_len[id] - 200) v *= (float)(fx_len[id] - i) / 200.0f;
        fx[id][i] = (s16)(clampf(v, -1, 1) * 32000);
    }
}

/* The note of the siren and of the sweet potato van; the engines are in engine.c */
#define WAVE 1024
static s16 siren_wave[WAVE + 1];
static void make_waves(void) {
    engine_init();
    for (int i = 0; i <= WAVE; i++) {
        float a = (float)i / WAVE * TAU;
        siren_wave[i] = (s16)((sinf(a) * 0.72f + sinf(a * 2) * 0.16f + sinf(a * 3) * 0.20f) * 15000);
    }
}

/* ---- shared with the mixer --------------------------------------------------------- */
typedef struct { const s16 *s; int len; float pos, rate, vol; } Voice;
#define MAX_VOICE 10
static Voice voice[MAX_VOICE];
#define QUEUE 32
static struct { u8 id; float rate, vol; } queue[QUEUE];
static volatile u32 queue_w, queue_r;
static volatile float to_siren_vol, to_wind_vol, to_song_vol, to_radio_vol = 0.8f, to_fx_gain = 1, to_voice_gain = 1;

static void play(int id, float rate, float vol) {
    if (queue_w - queue_r >= QUEUE) return;
    queue[queue_w % QUEUE].id = (u8)id;
    queue[queue_w % QUEUE].rate = rate;
    queue[queue_w % QUEUE].vol = vol;
    barrier();
    queue_w++;
}

/* loud moments (her voice over a crash) are rounded off instead of cut */
static float soft(float v) {
    float a = fabsf(v) - 24000;
    if (a <= 0) return v;
    a = 24000 + a / (1 + a / 8700);
    return v < 0 ? -a : a;
}
#define MIX_MAX 1024
void audio_mix(s16 *stereo, int frames) {
    static s16 hinata[MIX_MAX];
    static float motor[MIX_MAX];
    static int hush; /* samples during which the radio stays low: it does not come back between two words */
    if (frames > MIX_MAX) { audio_mix(stereo, MIX_MAX); audio_mix(stereo + MIX_MAX * 2, frames - MIX_MAX); return; }
    int said = voice_mix(hinata, frames);
    memset(motor, 0, (size_t)frames * sizeof *motor);
    engine_mix(motor, frames);
    float fx_gain = to_fx_gain, voice_gain = to_voice_gain * 1.25f;
    hush = said && voice_gain > 0 ? AUDIO_RATE / 4 : hush > frames ? hush - frames : 0;
    static float sir_ph, sir_vol, sir_t, wind, wind_vol, radio_vol, song_ph, song_t, song_vol;
    static u32 r = 9;
    while (queue_r != queue_w) {
        barrier();
        int slot = 0; /* a free voice, or else the one closest to its end */
        for (int i = 0; i < MAX_VOICE; i++) {
            if (!voice[i].s) { slot = i; break; }
            if ((float)voice[i].len - voice[i].pos < (float)voice[slot].len - voice[slot].pos) slot = i;
        }
        int id = queue[queue_r % QUEUE].id;
        voice[slot] = (Voice){ fx[id], fx_len[id], 0, queue[queue_r % QUEUE].rate, queue[queue_r % QUEUE].vol };
        barrier();
        queue_r++;
    }
    u32 skip = ring_skip, w = ring_w, rd = ring_r;
    barrier();
    if ((int32_t)(skip - rd) > 0) rd = skip;
    float sv1 = to_siren_vol, wv1 = to_wind_vol, rv1 = to_radio_vol * (hush ? 0.35f : 1.0f), gv1 = to_song_vol;
    /* Japanese patrol cars sweep slowly between about 430 and 870 Hz */
    float sweep = 0.5f - 0.5f * cosf(sir_t * TAU / 4.0f), sir_inc = (430 + 440 * sweep) * WAVE / AUDIO_RATE;
    sir_t += (float)frames / AUDIO_RATE;
    if (sir_t > 4) sir_t -= 4;
    float ease = 1.0f - expf(-(float)frames / (AUDIO_RATE * 0.05f)), k = ease / (float)frames;
    float d_sv = (sv1 - sir_vol) * k,
          d_wv = (wv1 - wind_vol) * k, d_rv = (rv1 - radio_vol) * k, d_gv = (gv1 - song_vol) * k;
    /* the sweet potato van: a slow tune of our own on a tinny loudspeaker, one note every 0.42 s (0 = hold) */
    static const float SONG[16] = { 440, 0, 523.3f, 587.3f, 523.3f, 0, 440, 392, 440, 0, 0, 329.6f, 392, 440, 0, 0 };
    if (song_vol < 0.001f && gv1 <= 0) song_t = 0; /* each van starts its tune at the beginning */
    int beat = (int)(song_t / 0.42f) & 15, held = beat;
    while (SONG[held] == 0) held--;
    float since = song_t - floorf(song_t / (16 * 0.42f)) * 16 * 0.42f - (float)held * 0.42f;
    float song_inc = SONG[held] * (1 + 0.012f * sinf(song_t * 34)) * WAVE / AUDIO_RATE, song_env = 0.25f + 0.75f * expf(-since * 1.6f);
    song_t += (float)frames / AUDIO_RATE;
    for (int i = 0; i < frames; i++) {
        float m = motor[i], l = 0, rr = 0;
        sir_vol += d_sv; wind_vol += d_wv; radio_vol += d_rv; song_vol += d_gv;
        if (rd != w) {
            l = ring[rd & (RING - 1)][0] * radio_vol; rr = ring[rd & (RING - 1)][1] * radio_vol;
            rd++;
        }
        if (sir_vol > 0.001f) {
            sir_ph += sir_inc;
            while (sir_ph >= WAVE) sir_ph -= WAVE;
            m += siren_wave[(int)sir_ph] * sir_vol;
        }
        if (song_vol > 0.001f) {
            song_ph += song_inc;
            while (song_ph >= WAVE) song_ph -= WAVE;
            m += siren_wave[(int)song_ph] * song_vol * song_env;
        }
        if (wind_vol > 0.001f) {
            r = r * 1664525u + 1013904223u;
            wind += ((float)(s16)(r >> 16) - wind) * 0.06f;
            m += wind * wind_vol;
        }
        for (int j = 0; j < MAX_VOICE; j++) {
            Voice *v = &voice[j];
            if (!v->s) continue;
            m += v->s[(int)v->pos] * v->vol;
            v->pos += v->rate;
            if (v->pos >= (float)v->len) v->s = NULL;
        }
        m *= fx_gain;
        if (i < said) m += hinata[i] * voice_gain;
        stereo[i * 2] = (s16)soft(l + m);
        stereo[i * 2 + 1] = (s16)soft(rr + m);
    }
    barrier();
    ring_r = rd;
}

/* ---- the host sees the player drive ---------------------------------------------------
 * After a fine piece of driving the host says a few words over the song. Rarely, never the same words twice in a few
 * minutes, and never over Hinata, a pursuit or his own announcements. Radio off and MY MUSIC have no host. */
#define REACT_GAP 60.0f    /* seconds between two remarks */
#define REACT_AGAIN 300.0f /* before the same words come back */
#define REACT_ROW 8.0f     /* two passes within this time are "in a row" */
#define REACT_JUMP 1.0f    /* seconds in the air: a plain jump on the road takes less */
static float react_clock, react_next;
static const char *reacting = "";
static bool react_free(const Station *s) { /* a song is on, and the listener has reached it */
    return s->reacts && now_clip && !now_host && (int32_t)(ring_r - now_at) >= 0;
}
static void react_say(const char *feat) {
    Station *s = &stations[wanted];
    int found[MAX_REACT], n = 0;
    for (int i = 0; i < s->reacts; i++) if (!strcmp(s->react[i].feat, feat) && s->react[i].free_at <= react_clock) found[n++] = i;
    if (!n) return;
    static u32 r = 1;
    r += radio_rng; /* the generator itself belongs to the radio thread */
    React *c = &s->react[found[rng_int(&r, n)]];
    char path[112];
    snprintf(path, sizeof path, "%s/%s", dir, c->file);
    if (!voice_guest(path)) return;
    reacting = c->file;
    c->free_at = react_clock + REACT_AGAIN;
    react_next = react_clock + REACT_GAP;
}
static void react_step(const Game *g) {
    static const char *feat;           /* seen, and said a moment later if nothing went wrong */
    static float wait, air, under_at = -99, run_time;
    static bool under, roof;           /* roof: the last ground touched was a truck */
    static int on = -1, station = -1;
    react_clock += STEP;
    if (g->state != ST_PLAY || g->police > 0 || wanted != station || garage.volume[VOL_RADIO] == 0) voice_guest_stop();
    station = wanted;
    if (!voice_guest_on()) reacting = "";
    if (g->state == ST_PAUSE) return;
    if (g->state != ST_PLAY || g->time < run_time || g->police > 0 || g->safe > 0 || g->events & (EV_SCRAPE | EV_SMASH)) {
        /* nothing to praise while the car is protected, or after a bump */
        feat = NULL; air = 0; under_at = -99; under = roof = false; on = -1;
        run_time = g->state == ST_PLAY ? g->time : 0;
        return;
    }
    run_time = g->time;
    if (under && !g->under) {
        if (react_clock - under_at < REACT_ROW) { feat = "under"; wait = 0.5f; under_at = -99; }
        else under_at = react_clock;
    }
    under = g->under;
    if (!g->grounded) air += STEP;
    else {
        int below = -1; /* the truck under the wheels */
        for (int i = 0; i < MAX_OB && g->y > 2; i++) {
            const Obstacle *o = &g->ob[i];
            if (o->type != OB_TRUCK || o->fly > 0) continue;
            const Shape *k = obstacle_shape(o);
            if (fabsf(o->s - g->t) < k->hl + PLAYER_HL && fabsf(o->x - g->x) < k->hw + PLAYER_HW) below = i;
        }
        if (roof && below >= 0 && below != on) { feat = "roof"; wait = 0.5f; }
        else if (air >= REACT_JUMP) { feat = "jump"; wait = 0.5f; }
        roof = g->y > 2 && (roof || below >= 0);
        if (below >= 0) on = below;
        air = 0;
    }
    if (feat && (wait -= STEP) <= 0) {
        if (g->time > 10 && react_clock >= react_next && wanted >= 0 && garage.volume[VOL_RADIO] > 0 && react_free(&stations[wanted])) react_say(feat);
        feat = NULL; /* old news otherwise */
    }
}
const char *audio_reaction(void) { return reacting; }

/* ---- game side --------------------------------------------------------------------- */
/* thunder after the lightning, fireworks: worked out like the picture, see places.h */
static void sky_sounds(const Game *g) {
    static int leg = -1, day; static u32 route; static Air air; static bool shells;
    if (g->state != ST_PLAY) return;
    const Exit *e = &g->exit;
    int seg = e->state == EX_ON ? e->from - e->shift : (int)(g->dist / SEG_LEN) - e->shift, l = route_leg(seg); /* along the highway: see choose_place */
    if (l != leg || route != g->route || day != daily.day) {
        leg = l; route = g->route; day = daily.day;
        Stop at = travel_stop(g, leg);
        air = route_air(route, leg, at); shells = route_fireworks(route, leg, at, route_season(route, day));
    }
    float muffled = route_tunnel(seg) ? 0.35f : 1;
    Strike s;
    if (air == AIR_THUNDER && storm_strike(route, g->time, &s) && s.age >= s.delay && s.age - STEP < s.delay)
        play(S_THUNDER, 0.85f + 0.1f * (float)(s.shape >> 8 & 3), (1.15f - 0.16f * s.delay) * muffled);
    if (shells) for (int k = 0; k < 4; k++) {
        Firework h = firework_shell(route, g->time, k);
        const float at = SHELL_RISE + 0.35f;
        if (h.age >= at && h.age - STEP < at) play(S_SHELL, 0.85f + 0.1f * (float)(h.shape >> 8 & 3), 0.28f * muffled);
    }
}
void audio_step(const Game *g) {
    static int combo;
    static float since_coin;
    /* a host announces a song, or will within the second already decoded, or has not finished */
    voice_hold(now_clip && garage.volume[VOL_RADIO] > 0 && (now_host || (int32_t)(ring_r - now_at) < 0));
    voice_step(g);
    react_step(g);
    u32 e = g->events;
    if (e & EV_COIN) { /* quick runs of coins climb the scale */
        static const float SCALE[8] = { 1, 1.122f, 1.26f, 1.335f, 1.498f, 1.682f, 1.888f, 2 };
        combo = since_coin < 0.6f ? combo + 1 : 0;
        since_coin = 0;
        play(S_COIN, SCALE[combo > 7 ? 7 : combo] * powf(2, (float)g->combo / 24), 0.30f); /* and start higher with every whole line */
    } else since_coin += STEP;
    if (e & EV_COMBO) play(S_LINE, powf(2, (float)((g->fever > 0 ? COMBO_FEVER : g->combo) - 1) / 12), 0.38f); /* a semitone each */
    if (e & EV_COMBO_LOST) play(S_LOST, 1, 0.32f);
    if (e & EV_FEVER) play(S_FEVER, 1, 0.50f);
    if (e & EV_BEST) play(S_BEST, 1, 0.55f);
    if (e & EV_JUMP) play(S_JUMP, 1, 0.32f);
    if (e & EV_FLAT) play(S_FLAT, 1, 0.42f);
    if (e & EV_LAND) play(S_LAND, 1, 0.60f);
    if (e & (EV_LAUNCH | EV_PASS)) play(S_LAUNCH, 1, 0.55f);
    if (e & EV_STOMP) play(S_STOMP, 1, 0.50f);
    if (e & EV_SCRAPE) play(S_SCRAPE, 1, 0.55f);
    if (e & EV_CRASH) play(S_CRASH, 1, 0.80f);
    if (e & EV_BUSTED) play(S_BUSTED, 1, 0.55f);
    if (e & EV_POWER) play(S_POWER, 1, 0.45f);
    if (e & EV_STAMP) { play(S_STOMP, 0.8f, 0.60f); play(S_POWER, 1.25f, 0.30f); } /* pressed on the paper */
    if (e & EV_SMASH) play(S_SMASH, 1.2f, 0.65f);
    if (e & EV_POWER_END) play(S_POWER_END, 1, 0.40f);
    if (e & EV_HONK && g->horn) { /* no two of a kind sound quite the same */
        static u32 r = 5;
        play(S_HORN + g->horn - HN_TINY, 0.94f + 0.12f * rng_float(&r), g->horn == HN_TINY ? 0.26f : 0.32f);
    }
    if (e & EV_TOLL) play(S_GATE, 1, 0.45f);
    if (e & EV_RAIL) play(S_SCRAPE, 0.9f, 0.40f);
    if (e & EV_LUNGE) play(S_LUNGE, 1, 0.40f);

    sky_sounds(g);

    bool drive = g->state == ST_PLAY, dead = g->state == ST_DEAD, title = g->state == ST_TITLE;
    float v = game_velocity(g);
    if (engine_step(g)) { if (engine_turbo(g->car)) play(S_SHIFT, 1, 0.22f); else play(S_GEAR, 1, 0.26f); }
    to_wind_vol = drive ? clampf((v - 25) / 60, 0, 1) * 0.35f : 0;
    to_siren_vol = drive || dead ? g->police_near * 0.17f : 0;
    float song = 0;
    for (int i = 0; i < MAX_OB && drive; i++) {
        float d = g->ob[i].s - g->t;
        if (g->ob[i].type && g->ob[i].kind == K_SWEET && g->ob[i].fly <= 0) song = fmaxf(song, clampf(1 - fabsf(d - 5) / 130, 0, 1));
    }
    to_song_vol = song * song * 0.30f;
    /* the options; squared, because the ear hears steps of the level and not of the wave */
    float gain[VOL_COUNT];
    for (int i = 0; i < VOL_COUNT; i++) { gain[i] = (float)garage.volume[i] / VOL_MAX; gain[i] *= gain[i]; }
    to_fx_gain = gain[VOL_FX]; to_voice_gain = gain[voice_guest_on() ? VOL_RADIO : VOL_VOICE]; /* a host follows the volume of the radio */
    to_radio_vol = (g->state == ST_PAUSE ? menu_page(g) == MP_OPTIONS ? 0.72f : 0.35f : dead ? 0.55f : title ? 0.80f : g->fever > 0 ? 1.0f : 0.72f) * gain[VOL_RADIO];
}

static float popup;
void audio_show(void) { popup = 3.5f; }
void audio_tune(int step) {
    if (!n_station) return;
    int n = n_station + 1; /* 0 = off */
    wanted = (wanted + 1 + step + n) % n - 1;
    audio_show();
    play(S_TUNE, 1, 0.35f);
}
int audio_station(void) { return wanted; }

void audio_hud(RadioHud *h, float dt) {
    static u32 shown;
    static const Clip *clip;
    static bool host;
    static float since;
    int st = wanted;
    memset(h, 0, sizeof *h);
    if (!n_station) return;
    if (popup > 0) popup -= dt;
    since += dt;
    if (!now_clip) clip = NULL;
    if (now_id != shown && (int32_t)(ring_r - now_at) >= 0) { /* the listener has reached it */
        barrier();
        shown = now_id; clip = now_clip; host = now_host; since = 0;
    }
    if (st < 0) { snprintf(h->station, sizeof h->station, "RADIO OFF"); h->popup = popup; return; }
    snprintf(h->station, sizeof h->station, "%s%s%s", stations[st].name, stations[st].freq[0] ? " " : "", stations[st].freq);
    const Clip *c = clip;
    if (c && (c == &my_clip[0] || c == &my_clip[1]) != (st == my_station)) c = NULL; /* still the song of the station before: its title is not in my_title */
    if (st == my_station) {
        if (n_mine && c) { snprintf(h->title, sizeof h->title, "%s", my_title[c - my_clip]); h->title_t = since; }
        if (!n_mine) snprintf(h->line, sizeof h->line, MY_MUSIC_HELP);
        else snprintf(h->line, sizeof h->line, "%s", c ? c->title : failures >= n_mine ? "NO SONG COULD BE READ" : "TUNING...");
    } else if (!c) snprintf(h->line, sizeof h->line, "TUNING...");
    else if (!host) /* no subtitles for the hosts */
        snprintf(h->line, sizeof h->line, "%s - %s", c->title, c->artist);
    h->popup = popup;
}

/* ---- life cycle ---------------------------------------------------------------------- */
bool audio_init(const char *radio_dir, const char *voice_dir, const char *music_dir, int station, u32 seed) {
    radio_rng = seed ? seed : 1;
    snprintf(dir, sizeof dir, "%s", radio_dir);
    stations = calloc(MAX_STATION, sizeof *stations);
    ring = calloc(RING, sizeof *ring);
    if (!stations || !ring) return false;
    for (int i = 0; i < S_COUNT; i++) {
        fx_len[i] = (int)(SECONDS[i] * AUDIO_RATE);
        if (!(fx[i] = malloc((size_t)fx_len[i] * 2))) return false;
        make_fx(i);
    }
    make_waves();
    load_stations();
    voice_init(voice_dir, seed);
    if (music_dir && n_station < MAX_STATION && (mine = calloc(MAX_MINE, sizeof *mine))) {
        snprintf(my_dir, sizeof my_dir, "%s", music_dir);
        scan("", 0);
        shuffle_mine();
        my_station = n_station++;
        snprintf(stations[my_station].name, sizeof stations[0].name, "MY MUSIC");
    }
    wanted = station >= n_station ? 0 : station;
    if (!n_station) wanted = -1;
    audio_show();
    return true;
}
void audio_exit(void) {
    voice_exit();
    song_close(song);
    song = NULL;
    for (int i = 0; i < n_mine; i++) free(mine[i]);
    free(mine);
    for (int i = 0; i < S_COUNT; i++) free(fx[i]);
    free(ring); free(stations);
}
