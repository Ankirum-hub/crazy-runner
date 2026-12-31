/* Windows sound: waveOut, one thread that mixes and one that decodes, as on the console. The songs and Hinata's lines are
 * inside the program (build\sounds.pack, made by build.ps1); the player's own songs are in the folder Music\Crazy Runner. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <shlobj.h>
#include <shellapi.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "sound.h"
#include "../../core/pack.h"

/* ---- the pack: count, then { name[56], offset, size }, then the files ---- */
__asm__(".section .rdata,\"dr\"\n.balign 16\n.globl sound_pack\nsound_pack:\n.incbin \"build/sounds.pack\"\n.text\n");
extern const u8 sound_pack[];
typedef struct { char name[56]; u32 at, size; } PackFile;
const u8 *pack_find(const char *path, int *size) {
    u32 n;
    memcpy(&n, sound_pack, 4);
    const PackFile *f = (const PackFile *)(sound_pack + 4);
    for (u32 i = 0; i < n; i++) if (!strcmp(f[i].name, path)) { *size = (int)f[i].size; return sound_pack + f[i].at; }
    return NULL;
}
FILE *pack_text(const char *path) { /* the two lists are a few kB: they fit in a pipe */
    int size = 0, end[2];
    const u8 *data = pack_find(path, &size);
    if (!data || _pipe(end, (unsigned)size + 4096, _O_BINARY)) return NULL;
    _write(end[1], data, (unsigned)size);
    _close(end[1]);
    return _fdopen(end[0], "r");
}

#define FRAMES 480 /* 15 ms */
#define BUFFERS 5
static WAVEHDR head[BUFFERS];
static s16 samples[BUFFERS][FRAMES * 2];
static HWAVEOUT out;
static HANDLE need, mixer, radio;
static volatile bool stop, playing;
static bool ready;

static void close_device(void) {
    if (!out) return;
    waveOutReset(out);
    for (int i = 0; i < BUFFERS; i++) waveOutUnprepareHeader(out, &head[i], sizeof head[i]);
    waveOutClose(out);
    out = NULL;
}
static bool open_device(void) {
    WAVEFORMATEX f = { .wFormatTag = WAVE_FORMAT_PCM, .nChannels = 2, .nSamplesPerSec = AUDIO_RATE, .nAvgBytesPerSec = AUDIO_RATE * 4, .nBlockAlign = 4, .wBitsPerSample = 16 };
    if (waveOutOpen(&out, WAVE_MAPPER, &f, (DWORD_PTR)need, 0, CALLBACK_EVENT)) { out = NULL; return false; }
    memset(head, 0, sizeof head);
    for (int i = 0; i < BUFFERS; i++) {
        head[i].lpData = (char *)samples[i];
        head[i].dwBufferLength = sizeof samples[i];
        if (waveOutPrepareHeader(out, &head[i], sizeof head[i])) { close_device(); return false; }
        head[i].dwFlags |= WHDR_DONE;
    }
    return true;
}
static DWORD WINAPI mixer_main(void *unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    while (!stop) {
        if (!out && !open_device()) { /* no loudspeaker yet, or it was unplugged: the radio goes on, unheard */
            static s16 lost[FRAMES * 2];
            playing = false;
            for (int i = 0; i < 66 && !stop; i++) { audio_mix(lost, FRAMES); Sleep(15); }
            continue;
        }
        playing = true;
        for (int i = 0; i < BUFFERS && !stop; i++) {
            if (!(head[i].dwFlags & WHDR_DONE)) continue;
            head[i].dwFlags &= ~(DWORD)WHDR_DONE;
            audio_mix(samples[i], FRAMES);
            if (waveOutWrite(out, &head[i], sizeof head[i])) { close_device(); break; }
        }
        if (out && WaitForSingleObject(need, 500) == WAIT_TIMEOUT) close_device(); /* the device went silent */
    }
    close_device();
    return 0;
}
static DWORD WINAPI radio_main(void *unused) {
    (void)unused;
    int saved = audio_station(), calm = 0;
    while (!stop) {
        int st = audio_station();
        if (audio_decode()) continue;
        Sleep(10);
        calm = st == audio_station() ? calm + 1 : 0;
        if (st != saved && calm > 60) {
            FILE *f = fopen("radio.txt", "w");
            if (f) { fprintf(f, "%d\n", st); fclose(f); }
            saved = st;
        }
    }
    return 0;
}
static char folder[MAX_PATH + 20]; /* the player's own songs */
static bool begin(const char *music, int station, u32 seed) { return ready = audio_init("radio", "voice", music, station, seed); }
void sound_init(void) {
    int station = 0;
    char *music = folder;
    FILE *f = fopen("radio.txt", "r");
    if (f) { if (fscanf(f, "%d", &station) != 1) station = 0; fclose(f); }
    if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_MYMUSIC, NULL, 0, music))) {
        strcat(music, "\\Crazy Runner");
        CreateDirectoryA(music, NULL); /* made here so that the player finds it */
    }
    if (!begin(music[0] ? music : NULL, station, (u32)GetTickCount())) return;
    need = CreateEventA(NULL, FALSE, FALSE, NULL);
    mixer = CreateThread(NULL, 0, mixer_main, NULL, 0, NULL);
    radio = CreateThread(NULL, 0, radio_main, NULL, 0, NULL);
}
bool sound_open_folder(void) {
    if (!folder[0]) return false;
    CreateDirectoryA(folder, NULL); /* again, if it was deleted */
    char quoted[sizeof folder + 2];
    snprintf(quoted, sizeof quoted, "\"%s\"", folder); /* there are spaces in it */
    return (INT_PTR)ShellExecuteA(NULL, "open", "explorer.exe", quoted, NULL, SW_SHOWNORMAL) > 32;
}
void sound_exit(void) {
    if (!ready) return;
    stop = true;
    SetEvent(need);
    if (radio) WaitForSingleObject(radio, 2000);
    if (mixer) WaitForSingleObject(mixer, 2000);
}
void sound_step(const Game *g) { if (ready) audio_step(g); }
void sound_tune(int step) { if (ready) audio_tune(step); }
void sound_hud(RadioHud *hud, float dt) {
    if (ready) { audio_hud(hud, dt); return; }
    memset(hud, 0, sizeof *hud);
}
bool sound_record(const char *wav, int seconds, void (*each)(int frame)) {
    static s16 b[534 * 2];
    int rate = AUDIO_RATE, n = 0;
    if (!begin(NULL, 0, 5)) return false;
    FILE *f = fopen(wav, "wb");
    if (!f) return false;
    const u32 size = (u32)(seconds * 60 * 533 * 4), h[11] = { 0x46464952, 36 + size, 0x45564157, 0x20746D66, 16, 0x00020001, (u32)rate, (u32)rate * 4, 0x00100004, 0x61746164, size };
    fwrite(h, 4, 11, f);
    for (int i = 0; i < seconds * 60; i++) {
        while (audio_decode()) {}
        each(i);
        audio_mix(b, 533);
        fwrite(b, 4, 533, f);
        for (int k = 0; k < 533 * 2; k++) n += abs(b[k]) > 1000;
    }
    fclose(f);
    return n > 0;
}
