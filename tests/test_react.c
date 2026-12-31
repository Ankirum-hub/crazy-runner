/* The radio host reacts to the driving: at the right time, rarely, never over a warning.
 * Usage: test_react radio_dir voice_dir [out.wav: real drives by the bot, to listen to] */
#include "../src/core/audio.h"
#include "../src/core/voice.h"
#include "../src/core/garage.h"
#include "../src/core/song.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad, count;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static Game g;
static FILE *out;
static long total;
static char last[40];
static double level;
static void sound(void) {
    s16 b[1066];
    audio_step(&g);
    while (audio_decode()) {}
    if (strcmp(last, audio_reaction())) { snprintf(last, sizeof last, "%s", audio_reaction()); if (last[0]) { count++; if (out) printf("%6.1f s  %s\n", (double)total / AUDIO_RATE, last); } }
    audio_mix(b, 533);
    level = 0;
    for (int i = 0; i < 1066; i++) level += (double)b[i] * b[i];
    level = sqrt(level / 1066);
    if (out) fwrite(b, 4, 533, out);
    total += 533;
}
/* pictures of a drive, without the rules of the game */
static void roll(float s) { for (int i = 0; i < (int)(s * 60 + 0.5f); i++) { g.time += STEP; sound(); g.events = 0; } }
static void under(void) { g.under = true; roll(0.2f); g.under = false; roll(0.1f); }
static void fly(float s) { g.grounded = false; roll(s); g.grounded = true; roll(0.1f); }
static bool says(const char *feat) { return strstr(audio_reaction(), feat) != NULL; }
static void quiet(float s) { roll(s); check(!voice_guest_on(), "silent in the end"); count = 0; }
static void song_on(void) { /* the start of a song, so that it does not end in the middle of a check */
    RadioHud h;
    bool host = false;
    for (int i = 0; i < 60 * 300; i++) {
        roll(STEP); audio_hud(&h, STEP);
        if (!strstr(h.line, " - ")) host = true;
        else if (host) { roll(1.2f); return; }
    }
    check(false, "no song");
}
static void drive(void) { memset(&g, 0, sizeof g); g.state = ST_PLAY; g.grounded = true; g.speed = 40; g.speed_mul = g.boost = 1; g.time = 1; roll(12); song_on(); count = 0; }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    garage_load("no such folder", 0);
    check(audio_init(argv[1], argv[2], NULL, 0, 5), "init");
    static const char *const FEAT[3] = { "_under_", "_jump_", "_roof_" };
    char path[200], s[200];
    snprintf(path, sizeof path, "%s/stations.txt", argv[1]);
    FILE *f = fopen(path, "r");
    int stations = 0, n[8][3] = { { 0 } };
    while (f && fgets(s, sizeof s, f)) { /* the files */
        if (!strncmp(s, "station|", 8)) stations++;
        if (strncmp(s, "react|", 6)) continue;
        static s16 b[1024][2];
        *strchr(s + 6, '|') = 0;
        for (int k = 0; k < 3; k++) if (strstr(s, FEAT[k])) n[stations - 1][k]++;
        snprintf(path, sizeof path, "%s/%s", argv[1], s + 6);
        Song *o = song_open(path, false);
        int len = 0, k;
        while (o && (k = song_read(o, b, 1024)) > 0) len += k;
        song_close(o);
        if (!o || len < AUDIO_RATE || len > 5 * AUDIO_RATE) { printf("FAIL file %s\n", s + 6); bad++; }
    }
    if (f) fclose(f);
    for (int i = 0; i < stations; i++) for (int k = 0; k < 3; k++) check(n[i][k] >= 2, "two lines for each feat on each station");

    drive(); under(); roll(1); check(!count, "one pass is nothing"); under(); check(!count, "not at once"); roll(1); check(says("under"), "two passes in a row");
    char first[40]; snprintf(first, sizeof first, "%s", audio_reaction());
    quiet(6); under(); under(); fly(1.3f); roll(2); check(!count, "a pause between two remarks");
    roll(60); song_on(); under(); under(); roll(1); check(says("under") && strcmp(first, audio_reaction()), "other words");
    quiet(6); roll(60); song_on(); under(); under(); roll(1); check(!count, "never the same words soon");
    fly(0.87f); roll(1); check(!count, "a plain jump is nothing");
    fly(1.2f); roll(1); check(says("jump"), "a long jump");
    /* what stops it */
    quiet(6); roll(300); song_on(); fly(1.2f); g.events = EV_SCRAPE; g.police = 7; roll(1); check(!count, "a bump after the landing");
    g.police = 0; roll(20); song_on(); fly(1.2f); roll(1); check(says("jump"), "again"); g.events = EV_SCRAPE; g.police = 7; roll(STEP); check(!voice_guest_on(), "he stops for the police");
    roll(1); check(strstr(voice_caption(), "POLICE") || strstr(voice_caption(), "CATCH US"), "and Hinata warns"); g.police = 0;
    quiet(300); song_on(); fly(1.2f); roll(1); check(says("jump"), "before a crash"); g.state = ST_DEAD; g.end = END_CRASH; g.time -= STEP; roll(STEP); check(!voice_guest_on(), "he stops at a crash");
    drive(); roll(300); song_on(); g.safe = 1; fly(1.2f); g.safe = 0; roll(1); check(!count, "nothing while protected");
    fly(1.2f); roll(1); check(says("jump"), "before a pause"); g.state = ST_PAUSE; roll(STEP); check(!voice_guest_on() && strstr(voice_caption(), "PAUSE"), "he stops for the pause"); g.state = ST_PLAY;
    drive(); roll(300); song_on(); voice_say("bought_2"); roll(0.1f); fly(1.0f); roll(0.6f); check(!count && voice_caption()[0], "not over Hinata");
    /* the roofs */
    roll(5); song_on(); g.ob[0] = (Obstacle){ .type = OB_TRUCK, .s = g.t }; g.y = g.support = 3.2f; roll(0.5f);
    g.grounded = false; roll(0.5f); g.ob[1] = g.ob[0]; g.ob[0].type = OB_NONE; g.grounded = true; roll(1); check(says("roof"), "from roof to roof");
    /* the host of each station, the radio off and silent */
    for (int st = 1; st <= stations + 1; st++) {
        audio_tune(1);
        g.y = 0; memset(g.ob, 0, sizeof g.ob); roll(300); count = 0;
        if (st == stations) { fly(1.2f); under(); under(); roll(2); check(audio_station() == -1 && !count, "radio off"); check(level < 6000, "engine only"); continue; }
        song_on(); garage.volume[VOL_RADIO] = 0; count = 0; fly(1.2f); roll(1); check(!count, "radio volume at zero"); garage.volume[VOL_RADIO] = VOL_MAX;
        fly(1.2f); roll(1); check(says("jump"), "each host"); printf("%s\n", audio_reaction());
        roll(6);
    }
    /* how often, with the bot at the wheel */
    if (argc > 3) out = fopen(argv[3], "wb");
    u8 head[44] = { 0 };
    if (out) fwrite(head, 1, 44, out);
    total = 0; count = 0;
    for (int k = 0; k < 12; k++) {
        game_init(&g, 100 + (u32)k, 0); game_start(&g, 100 + (u32)k, false);
        for (int i = 0; i < 60 * 180 && g.state == ST_PLAY; i++) { Input in = { 0 }; bot_drive(&g, &in); game_step(&g, &in); sound(); }
        audio_tune(1); if (audio_station() < 0) audio_tune(1);
    }
    double minutes = (double)total / AUDIO_RATE / 60;
    printf("bot: %d remarks in %.1f minutes\n", count, minutes);
    check(count > 0 && count < minutes, "now and then");
    if (out) {
        u32 data = (u32)total * 4, riff = data + 36, fmt = 16, rate = AUDIO_RATE, bps = AUDIO_RATE * 4;
        u16 pcm = 1, ch = 2, al = 4, bits = 16;
        memcpy(head, "RIFF", 4); memcpy(head + 4, &riff, 4); memcpy(head + 8, "WAVEfmt ", 8); memcpy(head + 16, &fmt, 4);
        memcpy(head + 20, &pcm, 2); memcpy(head + 22, &ch, 2); memcpy(head + 24, &rate, 4); memcpy(head + 28, &bps, 4);
        memcpy(head + 32, &al, 2); memcpy(head + 34, &bits, 2); memcpy(head + 36, "data", 4); memcpy(head + 40, &data, 4);
        rewind(out); fwrite(head, 1, 44, out); fclose(out);
    }
    audio_exit();
    puts(bad ? "REACTION TESTS FAILED" : "reaction tests OK");
    return bad != 0;
}
