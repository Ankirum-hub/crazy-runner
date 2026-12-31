#include "song.h"
#include "audio.h"
#include "pack.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"
#define DR_MP3_NO_WCHAR
#include "../third_party/dr_mp3.h"
#define DR_FLAC_NO_WCHAR
#define DR_FLAC_NO_OGG
#include "../third_party/dr_flac.h"

#define TAPS 16
#define PHASES 64
#define CHUNK 1024
enum { OGG = 1, MP3, FLAC };
struct Song {
    int kind, channels;
    stb_vorbis *ogg;
    drflac *flac;
    drmp3 mp3;
    /* change of rate: a short low-pass filter, precomputed for 64 positions between two samples */
    bool same_rate, level, end;
    double step, pos;
    s16 in[CHUNK + TAPS][2];
    int have;
    float filter[PHASES][TAPS];
    /* loudness */
    float gain, energy, heard;
};

static int kind_of(const char *file) {
    const char *dot = strrchr(file, '.');
    char e[6] = "";
    if (!dot || strlen(dot + 1) > 4) return 0;
    for (int i = 0; dot[1 + i]; i++) e[i] = (char)(dot[1 + i] | 32);
    return !strcmp(e, "ogg") ? OGG : !strcmp(e, "mp3") ? MP3 : !strcmp(e, "flac") ? FLAC : 0;
}
bool song_supported(const char *file) { return kind_of(file) != 0; }

static int decode(Song *s, s16 (*out)[2], int n) {
    if (s->kind == OGG) return stb_vorbis_get_samples_short_interleaved(s->ogg, 2, out[0], n * 2);
    s16 raw[256 * 8];
    int done = 0;
    while (done < n) {
        int want = n - done < 256 ? n - done : 256, c = s->channels;
        int got = (int)(s->kind == MP3 ? drmp3_read_pcm_frames_s16(&s->mp3, (drmp3_uint64)want, raw)
                                       : drflac_read_pcm_frames_s16(s->flac, (drflac_uint64)want, raw));
        for (int i = 0; i < got; i++) { out[done + i][0] = raw[i * c]; out[done + i][1] = raw[i * c + (c > 1)]; }
        done += got;
        if (got < want) break;
    }
    return done;
}

Song *song_open(const char *path, bool level) {
    Song *s = calloc(1, sizeof *s);
    u32 rate = 0;
    if (!s) return NULL;
    s->kind = kind_of(path);
    if (s->kind == OGG) {
#ifdef CR_PC
        int size = 0;
        const u8 *data = pack_find(path, &size);
        s->ogg = data ? stb_vorbis_open_memory(data, size, NULL, NULL) : stb_vorbis_open_filename(path, NULL, NULL);
#else
        s->ogg = stb_vorbis_open_filename(path, NULL, NULL);
#endif
        if (s->ogg) rate = stb_vorbis_get_info(s->ogg).sample_rate;
    } else if (s->kind == MP3) {
        if (drmp3_init_file(&s->mp3, path, NULL)) { rate = s->mp3.sampleRate; s->channels = (int)s->mp3.channels; }
        else s->kind = 0;
    } else if (s->kind == FLAC) {
        s->flac = drflac_open_file(path, NULL);
        if (s->flac) { rate = s->flac->sampleRate; s->channels = s->flac->channels; }
    }
    if (rate < 8000 || rate > 192000) { song_close(s); return NULL; }
    s->same_rate = rate == AUDIO_RATE;
    s->level = level;
    s->gain = 0.55f; /* most records are louder than the game */
    s->step = (double)rate / AUDIO_RATE;
    s->have = TAPS / 2 - 1; /* silence before the first sample */
    if (s->same_rate) return s;
    float cut = rate > AUDIO_RATE ? 0.92f * AUDIO_RATE / (float)rate : 0.96f;
    for (int p = 0; p < PHASES; p++) {
        float sum = 0;
        for (int k = 0; k < TAPS; k++) {
            float x = (float)(k - (TAPS / 2 - 1)) - (float)p / PHASES, a = 3.1415927f * x;
            float w = 0.5f + 0.5f * cosf(a / (TAPS / 2));
            s->filter[p][k] = (fabsf(x) < 1e-5f ? cut : sinf(a * cut) / a) * w;
            sum += s->filter[p][k];
        }
        for (int k = 0; k < TAPS; k++) s->filter[p][k] /= sum;
    }
    return s;
}

static int resampled(Song *s, s16 (*out)[2], int n) {
    int done = 0;
    while (done < n) {
        int i = (int)s->pos;
        if (i + TAPS > s->have) { /* keep the tail, decode more */
            int drop = i < s->have ? i : s->have;
            memmove(s->in, s->in + drop, (size_t)(s->have - drop) * sizeof *s->in);
            s->have -= drop; s->pos -= drop;
            int got = s->end ? 0 : decode(s, s->in + s->have, CHUNK + TAPS - s->have);
            if (got <= 0) { s->end = true; break; }
            s->have += got;
            continue;
        }
        const float *f = s->filter[(int)((s->pos - i) * PHASES)];
        float l = 0, r = 0;
        for (int k = 0; k < TAPS; k++) { l += f[k] * s->in[i + k][0]; r += f[k] * s->in[i + k][1]; }
        out[done][0] = (s16)(l < -32767 ? -32767 : l > 32767 ? 32767 : l);
        out[done][1] = (s16)(r < -32767 ? -32767 : r > 32767 ? 32767 : r);
        done++;
        s->pos += s->step;
    }
    return done;
}

int song_read(Song *s, s16 (*out)[2], int n) {
    n = s->same_rate ? decode(s, out, n) : resampled(s, out, n);
    if (n <= 0 || !s->level) return n;
    /* loudness of everything heard so far, quiet passages left out; the gain settles in a few seconds */
    float e = 0;
    for (int i = 0; i < n; i++) e += (float)out[i][0] * out[i][0] + (float)out[i][1] * out[i][1];
    if (e / (float)(2 * n) > 600.0f * 600.0f) { s->energy += e / 2; s->heard += (float)n; }
    float want = s->heard > AUDIO_RATE ? 4900.0f / sqrtf(s->energy / s->heard) : s->gain;
    want = want < 0.25f ? 0.25f : want > 1.4f ? 1.4f : want;
    float d = (want - s->gain) * 0.03f / (float)n;
    for (int i = 0; i < n; i++) {
        s->gain += d;
        for (int c = 0; c < 2; c++) {
            float v = out[i][c] * s->gain;
            out[i][c] = (s16)(v < -32767 ? -32767 : v > 32767 ? 32767 : v);
        }
    }
    return n;
}

void song_close(Song *s) {
    if (!s) return;
    if (s->ogg) stb_vorbis_close(s->ogg);
    if (s->flac) drflac_close(s->flac);
    if (s->kind == MP3) drmp3_uninit(&s->mp3);
    free(s);
}
