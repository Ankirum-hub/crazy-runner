/* Hinata's small talk: the places and the best score, at the right time, never over a host, a pursuit or herself.
 * Usage: test_talk radio_dir voice_dir [out.wav: a drive through some places, to listen to] */
#include "../src/core/audio.h"
#include "../src/core/voice.h"
#include "../src/core/garage.h"
#include "../src/core/places.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad, lines;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static Game g;
static FILE *out;
static long total;
static char said[8000], last[72];
static bool host_line; /* the last line began over a host */
static void frame(void) {
    s16 b[1066];
    RadioHud h;
    audio_step(&g);
    g.events = 0;
    while (audio_decode()) {}
    const char *v = voice_caption();
    if (strcmp(last, v)) {
        if (v[0]) {
            audio_hud(&h, STEP);
            host_line = audio_station() >= 0 && !strstr(h.line, " - ");
            strcat(said, v); strcat(said, "\n"); lines++;
            if (out) printf("%6.1f s  %s\n", (double)total / AUDIO_RATE, v);
        }
        snprintf(last, sizeof last, "%s", v);
    }
    audio_mix(b, 533);
    if (out) fwrite(b, 4, 533, out);
    total += 533;
}
static void roll(float s) { for (int i = 0; i < (int)(s * 60 + 0.5f); i++) { if (g.state == ST_PLAY) { g.time += STEP; g.dist += STEP * g.speed; } frame(); } }
static bool heard(const char *w) { bool y = strstr(said, w) != NULL; said[0] = 0; return y; }
static void drive(int best) {
    memset(&g, 0, sizeof g); g.state = ST_TITLE; roll(6);
    g.state = ST_PLAY; g.grounded = true; g.speed = best ? 0.1f : 40; g.speed_mul = g.boost = 1; g.best = best; g.route = 77; g.time = STEP;
    roll(5); said[0] = 0; lines = 0;
}
static void tunnel(int leg) { g.dist = (float)leg * LEG_LEN * SEG_LEN - 20; roll(0.2f); said[0] = 0; roll(5); } /* the last metres before a new place */
static void end(int score) { g.score = score; g.new_best = score > g.best; if (g.new_best) g.best = score; g.state = ST_DEAD; g.end = END_CRASH; roll(7); }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    garage_load("no such folder", 0);
    check(audio_init(argv[1], argv[2], NULL, 0, 5), "init");
    char id[40];
    for (int p = 0; p < PL_COUNT; p++) { snprintf(id, sizeof id, "place_%s", place_key(p)); if (!voice_has(id)) { printf("FAIL no line %s\n", id); bad++; } }
    static const char *const NEED[] = { "record", "near", "almost", "best", "best_big" };
    for (int i = 0; i < 5; i++) check(voice_has(NEED[i]), NEED[i]);
    audio_tune(-1); check(audio_station() < 0, "radio off");
    /* the places */
    drive(0); check(!lines, "nothing about the first place");
    route_place = PL_FUJI; g.time = 30; tunnel(1); check(heard("FUJI"), "Mount Fuji");
    route_place = PL_OSAKA; g.dist = 2 * LEG_LEN * SEG_LEN - 20; said[0] = 0; roll(5); check(!heard("OSAKA"), "not at every tunnel");
    roll(60); route_place = PL_KYOTO; tunnel(4); check(strstr(said, "KYOTO") != NULL, "Kyoto, later"); said[0] = 0;
    roll(60); route_place = PL_SEA; g.police = 5; tunnel(6); check(!heard("SEA"), "not while the police is there");
    g.police = 0; roll(1); check(heard("SEA"), "just after");
    roll(60); route_place = PL_FUJI; g.exit.state = EX_ON; g.exit.from = 8 * LEG_LEN - 40; tunnel(8); check(!heard("FUJI"), "still beside the last place, on the small road");
    g.exit.state = EX_NONE; g.exit.shift = 100; roll(3); check(!heard("FUJI"), "the detour does not count"); g.exit.shift = 0; roll(3); check(heard("FUJI"), "now it does");
    route_place = -1;
    /* the best score, on the spot: no tunnel comes by */
    drive(20000); g.score = 17000; roll(3); check(!lines, "far from the record");
    g.score = 18500; roll(3); check(heard("RECORD") && lines == 1, "close to the record"); roll(20); check(lines == 1, "once");
    g.score = 20100; roll(4); check(heard("RECORD") && lines == 2, "record beaten"); g.score = 25000; roll(20); check(lines == 2, "once too");
    end(26000); check(heard("RECORD"), "best score at the end");
    drive(20000); g.score = 16000; roll(1); end(19000); check(heard("ALMOST") || lines == 2, "so close");
    drive(20000); end(12000); check(lines == 1, "nothing to say about an ordinary score");
    drive(20000); end(40000); check(strstr(said, "INCREDIBLE") || strstr(said, "LEGEND"), "a great record");
    drive(3000); g.score = 3100; roll(5); check(!lines, "a small best score is beaten in silence"); end(9000); check(heard("NEW") || lines == 2, "but not at the end");
    /* a pause and a repair are not a new run */
    drive(20000); g.score = 20500; roll(4); check(lines == 1, "record"); g.state = ST_PAUSE; roll(3); g.state = ST_PLAY; roll(8); check(lines == 3, "not again after a pause");
    end(21000); g.state = ST_PLAY; g.repairs = 1; g.popup_type = PW_REPAIRED; g.new_best = false; lines = 0; roll(8); check(lines == 1, "nor after a repair");
    /* the hosts: over many tunnels, with the radio on */
    audio_tune(1);
    drive(0); int talked = 0;
    for (int i = 0; i < 40; i++) { roll(23); lines = 0; tunnel(i + 1); if (lines) { talked++; check(!host_line, "never over a host"); } }
    printf("%d places named in 40\n", talked); check(talked > 10 && talked <= 21, "now and then");
    if (argc > 3) { /* to listen to */
        static const int SHOW[] = { PL_FUJI, PL_OSAKA, PL_ITO, PL_KYOTO, PL_HOKKAIDO };
        g.car = CAR_PESTO; drive(20000); g.car = CAR_PESTO; g.speed = 52; roll(4);
        out = fopen(argv[3], "wb");
        u8 head[44] = { 0 };
        fwrite(head, 1, 44, out); total = 0;
        for (int i = 0; i < 5; i++) { route_place = SHOW[i]; g.time += 60; roll(1.5f); g.dist = (float)(i + 1) * LEG_LEN * SEG_LEN - 20; roll(7); }
        g.score = 18500; roll(6); g.score = 20500; roll(7); g.events = EV_CRASH; end(40000);
        u32 data = (u32)total * 4, riff = data + 36, fmt = 16, rate = AUDIO_RATE, bps = AUDIO_RATE * 4;
        u16 pcm = 1, ch = 2, al = 4, bits = 16;
        memcpy(head, "RIFF", 4); memcpy(head + 4, &riff, 4); memcpy(head + 8, "WAVEfmt ", 8); memcpy(head + 16, &fmt, 4);
        memcpy(head + 20, &pcm, 2); memcpy(head + 22, &ch, 2); memcpy(head + 24, &rate, 4); memcpy(head + 28, &bps, 4);
        memcpy(head + 32, &al, 2); memcpy(head + 34, &bits, 2); memcpy(head + 36, "data", 4); memcpy(head + 40, &data, 4);
        rewind(out); fwrite(head, 1, 44, out); fclose(out);
    }
    audio_exit();
    puts(bad ? "TALK TESTS FAILED" : "talk tests OK");
    return bad != 0;
}
