/* Hinata's lines: every file is there, the right one is said at the right time, the radio goes down.
 * Writes the scene to a file to listen to. Usage: test_voice radio_dir voice_dir out.wav */
#include "../src/core/audio.h"
#include "../src/core/voice.h"
#include "../src/core/garage.h"
#include "../src/core/song.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static Game g;
static FILE *out;
static long total;
static char said[4000];
static double radio_sum; static int clipped;
static void frame(bool bot) {
    static char last[72];
    s16 b[1066];
    Input in = { 0 };
    const char *v;
    if (bot) bot_drive(&g, &in);
    game_step(&g, &in);
    if (g.state == ST_GARAGE) garage_act(&g, GA_NONE);
    audio_step(&g);
    while (audio_decode()) {}
    v = voice_caption();
    if (strcmp(last, v)) { if (v[0]) { strcat(said, v); strcat(said, "\n"); printf("%6.1f s  %s\n", (double)total / AUDIO_RATE, v); } snprintf(last, sizeof last, "%s", v); }
    audio_mix(b, 533);
    for (int k = 0; k < 1066; k++) { radio_sum += (double)b[k] * b[k]; clipped += abs(b[k]) >= 32767; }
    if (out) fwrite(b, 4, 533, out);
    total += 533;
}
static void run(float seconds) { for (int i = 0; i < (int)(seconds * 60); i++) frame(false); }
static void heard(const char *id, const char *a, const char *b) { check(strstr(said, a) || (b && strstr(said, b)), id); said[0] = 0; }
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    /* the files */
    char path[200], s[160];
    snprintf(path, sizeof path, "%s/voice.txt", argv[2]);
    FILE *f = fopen(path, "r");
    check(f != NULL, "voice.txt");
    int n = 0;
    float all = 0;
    while (f && fgets(s, sizeof s, f)) {
        static s16 b[1024][2];
        *strchr(s, '|') = 0;
        snprintf(path, sizeof path, "%s/%s.ogg", argv[2], s);
        Song *o = song_open(path, false);
        int len = 0, k;
        double e = 0;
        while (o && (k = song_read(o, b, 1024)) > 0) { len += k; for (int i = 0; i < k; i++) e += (double)b[i][0] * b[i][0]; }
        song_close(o);
        float sec = (float)len / AUDIO_RATE;
        if (!o || sec < 0.3f || sec > 5 || sqrt(e / len) < 2500) { printf("FAIL line %s: %.1f s\n", s, (double)sec); bad++; }
        n++; all += sec;
    }
    if (f) fclose(f);
    printf("%d lines, %.0f s\n", n, (double)all);
    /* the scene */
    check(audio_init(argv[1], argv[2], NULL, 0, 5), "init");
    static const char *const NEED[] = { "title", "garage", "pause", "options", "resume", "go", "sure", "bought", "poor", "locked", "choose", "exit", "rest", "rest_coffee", "rest_ramen", "rest_fuel", "rest_cat", "magnet", "turbo", "saved", "police", "crash", "busted", "best", "wardrobe", "dressed", "card", "card_secret", "letter_last", "wrench", "repaired" };
    for (size_t i = 0; i < sizeof NEED / sizeof *NEED; i++) check(voice_has(NEED[i]), NEED[i]);
    for (int i = 0; i < CAR_COUNT; i++) { snprintf(s, sizeof s, "car_%s", CARS[i].key); if (!voice_has(s)) printf("NOTE no line \"%s\": Hinata does not say this name, see tools/voice/lines.txt\n", s); }
    for (int i = 1; i < LIVERY_COUNT; i++) { snprintf(s, sizeof s, "livery_%s", LIVERIES[i].file); if (!voice_has(s)) printf("NOTE no line \"%s\"\n", s); }
    for (int i = 0; i < OUTFIT_COUNT; i++) { snprintf(s, sizeof s, "outfit_%s", OUTFITS[i].key); if (!voice_has(s)) printf("NOTE no line \"%s\"\n", s); }
    out = fopen(argv[3], "wb");
    u8 head[44] = { 0 };
    if (out) fwrite(head, 1, 44, out);
    game_init(&g, 3, 0);
    garage_load("no such folder", 0);
    garage.coins = 600;
    run(6); heard("title", "CRAZY RUNNER!", "THE");
    garage_open(&g); run(3); heard("garage", "GARAGE", NULL);
    garage_act(&g, GA_RIGHT); run(0.1f); garage_act(&g, GA_RIGHT); run(0.1f); garage_act(&g, GA_RIGHT); run(4);
    check(!strstr(said, "MINIMO"), "names flicked through are not said"); heard("third car", "PAULO", NULL);
    garage_act(&g, GA_OK); run(3); heard("poor", "COINS", "SAVE UP");
    garage_act(&g, GA_LEFT); garage_act(&g, GA_LEFT); run(2); heard("minimo", "MINIMO", NULL);
    garage_act(&g, GA_LIVERY); run(1.5f); heard("livery", "KURUMI", NULL);
    garage_act(&g, GA_OK); run(1); heard("sure", "BUY", NULL);
    garage_act(&g, GA_OK); run(4); heard("bought", "NEW CAR", "OURS"); check(garage_owns(CAR_MINIMO), "car is owned");
    garage_act(&g, GA_OK); run(2); heard("choose", "THIS ONE", NULL);
    garage.coins = 600;
    garage_act(&g, GA_SWAP); run(2.5f); heard("wardrobe", "CHANGE CLOTHES", "WEAR TODAY");
    garage_act(&g, GA_RIGHT); run(1.5f); heard("outfit", "OFFICE LADY", NULL);
    garage_act(&g, GA_OK); run(2); heard("sure for an outfit", "BUY", NULL);
    garage_act(&g, GA_OK); run(3); heard("dressed", "SO CUTE", "SUIT ME"); check(garage_has_outfit(OUT_OFFICE), "outfit is owned");
    garage_has_pictures = true; garage.coins = OUTFITS[garage.tried + 1].price;
    garage_act(&g, GA_RIGHT); run(2); said[0] = 0; garage_act(&g, GA_OK); run(2); said[0] = 0; garage_act(&g, GA_OK); run(1); check(garage.reveal == 1 && !said[0], "silence before the card turns");
    run(2); heard("card", "CARD", NULL); garage_act(&g, GA_OK); run(1); check(!garage.reveal && !said[0], "no more words"); garage_has_pictures = false;
    garage_act(&g, GA_RIGHT); garage_act(&g, GA_OK); run(3); heard("poor for an outfit", "COINS", "SAVE UP");
    garage_act(&g, GA_SWAP); run(1); check(!said[0], "back to the cars in silence");
    garage_act(&g, GA_DRIVE); run(1.0f); check(said[0] != 0, "go"); said[0] = 0;
    g.state = ST_PAUSE; run(3); heard("pause", "PAUSE", NULL);
    g.state = ST_PLAY; run(0.5f); heard("resume", "BACK", NULL);
    /* the last letters, a wrench, a crash and its repair */
    g.safe = 100; run(5); said[0] = 0;
    g.letters = 3; g.power[0] = (Power){ PW_LETTER, g.t + 1, g.x, g.y + 0.6f }; run(1); check(g.letters == 4 && !said[0], "ordinary letters are silent");
    g.power[0] = (Power){ PW_LETTER, g.t + 1, g.x, g.y + 0.6f }; run(1); heard("last letter", "ONE LETTER", NULL);
    g.power[0] = (Power){ PW_LETTER, g.t + 1, g.x, g.y + 0.6f }; run(3); check(g.won == 1, "wrench won"); heard("wrench", "WRENCH", NULL);
    garage.wrenches = 1; g.safe = g.y = g.support = 0; g.life = 0; g.grounded = true;
    memset(g.ob, 0, sizeof g.ob); g.ob[0] = (Obstacle){ .type = OB_TRUCK, .s = g.t + 20, .x = g.x };
    run(3); check(g.state == ST_DEAD && g.end == END_CRASH, "crash"); said[0] = 0;
    garage_bank(&g); check(garage_repair(&g), "repair"); run(1); heard("repair", "REPAIRED", "FIXED"); check(g.state == ST_PLAY, "the run goes on");
    for (int i = 0; i < 60 * 45 && g.state == ST_PLAY; i++) frame(true);
    said[0] = 0;
    if (g.state == ST_PLAY) { while (g.state == ST_PLAY) frame(false); }
    run(6); check(strstr(said, "WE CRASHED") || strstr(said, "OW,") || strstr(said, "OFFICER"), "end of the run"); heard("record", "RECORD", NULL);
    /* the radio under the end of her line, then alone half a second later: ten times, so that a quiet or a loud passage of
     * the song does not decide, and without the engine and the wind */
    int fx = garage.volume[VOL_FX]; garage.volume[VOL_FX] = 0;
    double low = 0, back = 0;
    for (int k = 0; k < 10; k++) {
        run(3); voice_say("bought_2"); run(0.5f);
        s16 v[533];
        while (audio_decode()) {}
        check(voice_mix(v, 533) == 533, "voice flows");
        while (voice_caption()[0]) { while (audio_decode()) {} s16 b[1066]; audio_mix(b, 533); }
        radio_sum = 0; run(0.15f); low += radio_sum / 90;
        run(0.35f); radio_sum = 0; run(0.15f); back += radio_sum / 90;
    }
    garage.volume[VOL_FX] = fx;
    printf("radio under her voice: level %.0f, alone: %.0f\n", sqrt(low / 1066), sqrt(back / 1066));
    check(low < back * 0.4, "the radio goes down"); check(clipped < total / 500, "clipping");
    check(!voice_say("nothing like this"), "unknown line");
    if (out) {
        u32 data = (u32)total * 4, riff = data + 36, fmt = 16, rate = AUDIO_RATE, bps = AUDIO_RATE * 4;
        u16 pcm = 1, ch = 2, al = 4, bits = 16;
        memcpy(head, "RIFF", 4); memcpy(head + 4, &riff, 4); memcpy(head + 8, "WAVEfmt ", 8); memcpy(head + 16, &fmt, 4);
        memcpy(head + 20, &pcm, 2); memcpy(head + 22, &ch, 2); memcpy(head + 24, &rate, 4); memcpy(head + 28, &bps, 4);
        memcpy(head + 32, &al, 2); memcpy(head + 34, &bits, 2); memcpy(head + 36, "data", 4); memcpy(head + 40, &data, 4);
        rewind(out); fwrite(head, 1, 44, out); fclose(out);
    }
    audio_exit();
    puts(bad ? "VOICE TESTS FAILED" : "voice tests OK");
    return bad != 0;
}
