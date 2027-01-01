/* 3DS sound: two threads on the New 3DS's spare core, so the picture keeps the main core to itself.
 * The songs are read from the RomFS packed into the .3dsx and .cia. */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "sound.h"
#include "../../core/voice.h"

#define FRAMES 512 /* 16 ms */
#define BUFFERS 3
static ndspWaveBuf buf[BUFFERS];
static s16 *samples;
static LightEvent need;
static volatile bool stop;
static Thread mixer, radio;
static bool romfs, dsp, ready;
static char save[64];
static volatile u64 busy_mix, busy_radio;

#ifdef CR_SELFTEST
#define TAPE (AUDIO_RATE * 10)
static s16 *tape;
static u32 taped;
#endif
static void on_frame(void *unused) { (void)unused; LightEvent_Signal(&need); }
static void mixer_main(void *unused) {
    (void)unused;
    while (!stop) {
        LightEvent_Wait(&need);
        for (int i = 0; i < BUFFERS && !stop; i++) {
            if (buf[i].status != NDSP_WBUF_DONE && buf[i].status != NDSP_WBUF_FREE) continue;
            u64 t = svcGetSystemTick();
            audio_mix(buf[i].data_pcm16, FRAMES);
#ifdef CR_SELFTEST
            if (!tape) tape = malloc(TAPE * 4);
            if (tape && taped + FRAMES <= TAPE) { memcpy(tape + taped * 2, buf[i].data_pcm16, FRAMES * 4); taped += FRAMES; }
#endif
            DSP_FlushDataCache(buf[i].data_pcm16, FRAMES * 4);
            ndspChnWaveBufAdd(0, &buf[i]);
            busy_mix += svcGetSystemTick() - t;
        }
    }
}
static void radio_main(void *unused) {
    (void)unused;
    int saved = audio_station(), calm = 0;
    while (!stop) {
        u64 t = svcGetSystemTick();
        int st = audio_station();
        bool more = audio_decode();
        busy_radio += svcGetSystemTick() - t;
        if (more) continue;
        svcSleepThread(15 * 1000 * 1000LL);
        calm = st == audio_station() ? calm + 1 : 0;
        if (st != saved && calm > 60) { /* remember the station once the player has settled on one */
            FILE *f = fopen(save, "w");
            if (f) { fprintf(f, "%d\n", st); fclose(f); }
            saved = st;
        }
    }
}

void sound_init(const char *save_dir) {
    int station = 0;
    mkdir("sdmc:/3ds", 0777);
    mkdir(save_dir, 0777);
    char music[64];
#ifdef CR_DEV
    snprintf(music, sizeof music, "sdmc:/3ds/CrazyRunner/music"); /* the songs of the game itself, only read */
#else
    snprintf(music, sizeof music, "%s/music", save_dir); /* made here so that the player finds it */
    mkdir(music, 0777);
#endif
    snprintf(save, sizeof save, "%s/radio.txt", save_dir);
    FILE *f = fopen(save, "r");
    if (f) { if (fscanf(f, "%d", &station) != 1) station = 0; fclose(f); }
    romfs = R_SUCCEEDED(romfsInit());
    dsp = R_SUCCEEDED(ndspInit()); /* fails when the console has no sdmc:/3ds/dspfirm.cdc */
    if (!dsp || !audio_init("romfs:/radio", "romfs:/voice", music, station, (u32)svcGetSystemTick())) return;
    samples = linearAlloc(FRAMES * 4 * BUFFERS);
    if (!samples) return;
    memset(samples, 0, FRAMES * 4 * BUFFERS);
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_POLYPHASE);
    ndspChnSetRate(0, AUDIO_RATE);
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    float mix[12] = { 1, 1 };
    ndspChnSetMix(0, mix);
    for (int i = 0; i < BUFFERS; i++) {
        buf[i].data_pcm16 = samples + i * FRAMES * 2;
        buf[i].nsamples = FRAMES;
    }
    LightEvent_Init(&need, RESET_ONESHOT);
    ndspSetCallback(on_frame, NULL);
    /* core 2 exists on the New 3DS only; elsewhere the radio decodes while the game waits for the screen */
    mixer = threadCreate(mixer_main, NULL, 16 * 1024, 0x18, 2, false);
    radio = mixer ? threadCreate(radio_main, NULL, 256 * 1024, 0x20, 2, false) : NULL;
    if (!mixer) mixer = threadCreate(mixer_main, NULL, 16 * 1024, 0x18, 0, false);
    if (!radio) radio = threadCreate(radio_main, NULL, 256 * 1024, 0x31, 0, false);
    ready = mixer != NULL;
}
void sound_exit(void) {
    stop = true;
    LightEvent_Signal(&need);
    if (radio) { threadJoin(radio, U64_MAX); threadFree(radio); }
    if (mixer) { threadJoin(mixer, U64_MAX); threadFree(mixer); }
    if (dsp) { ndspChnWaveBufClear(0); ndspExit(); }
    if (samples) linearFree(samples);
    if (ready) audio_exit();
    if (romfs) romfsExit();
}
void sound_step(const Game *g) { if (ready) audio_step(g); }
void sound_keys(u32 down, u32 held) {
    if (!ready || ((held & KEY_L) && (held & KEY_R))) return; /* both together quit from the title screen */
    if (down & KEY_L) audio_tune(-1);
    if (down & KEY_R) audio_tune(1);
}
void sound_show(void) { if (ready) audio_show(); }
void sound_hud(RadioHud *hud, float dt) {
    if (ready) { audio_hud(hud, dt); return; }
    memset(hud, 0, sizeof *hud);
    snprintf(hud->station, sizeof hud->station, "NO SOUND");
    snprintf(hud->line, sizeof hud->line, dsp ? "NOT ENOUGH MEMORY" : "DUMP DSP FIRMWARE IN ROSALINA MENU");
}
float sound_load(void) {
    static u64 last, last_busy;
    static float load;
    u64 now = svcGetSystemTick(), busy = busy_mix + busy_radio;
    if (now - last > SYSCLOCK_ARM11) { load = (float)(busy - last_busy) / (float)(now - last); last = now; last_busy = busy; }
    return load;
}
#ifdef CR_SELFTEST
void sound_report(FILE *f, const char *raw) {
    RadioHud h;
    sound_hud(&h, 0);
    fprintf(f, "sound romfs %d dsp %d mixer %d radio %d taped %.1f s played %lu load %.3f [%s] [%s] [%s]\n", romfs, dsp, mixer != NULL, radio != NULL,
            (float)taped / AUDIO_RATE, (unsigned long)ndspChnGetSamplePos(0), sound_load(), h.station, h.line, voice_caption());
    FILE *o = fopen(raw, "wb");
    if (o && tape) for (u32 i = 0; i < taped; i += 256) { s16 b[512]; memcpy(b, tape + i * 2, sizeof b); fwrite(b, 1, sizeof b, o); }
    if (o) fclose(o);
}
#endif
