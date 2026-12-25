/* The "MY MUSIC" station: finds files in folders, reads each format at the right pitch and level, survives a broken
 * file and an empty folder, makes titles the font can draw. Usage: test_music tests/music radio_dir */
#include "../src/core/audio.c"
static int bad;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static void title(const char *file, const char *want) {
    char t[60];
    file_title(t, sizeof t, file, 7);
    if (strcmp(t, want)) { printf("FAIL title %s: [%s]\n", file, t); bad++; }
}
static void tone(const char *path) { /* 440 Hz for 3 s */
    Song *s = song_open(path, true);
    if (!s) { printf("FAIL open %s\n", path); bad++; return; }
    static s16 b[AUDIO_RATE * 5][2];
    int n = 0, k, up = 0;
    while (n + 700 < AUDIO_RATE * 5 && (k = song_read(s, b + n, 700)) > 0) n += k;
    double e = 0;
    for (int i = AUDIO_RATE; i < AUDIO_RATE * 2; i++) { up += b[i][0] < 0 && b[i + 1][0] >= 0; e += (double)b[i][1] * b[i][1]; }
    printf("%-42s %.2f s, %d Hz, level %.0f\n", path, (double)n / AUDIO_RATE, up, sqrt(e / AUDIO_RATE));
    check(abs(up - 440) <= 1, "pitch"); check(n > AUDIO_RATE * 2.95 && n < AUDIO_RATE * 3.15, "length");
    check(sqrt(e / AUDIO_RATE) > 3500 && sqrt(e / AUDIO_RATE) < 12000, "level");
    song_close(s);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    title("03 - Beyonc\xC3\xA9 - Halo.mp3", "BEYONCE - HALO");
    title("a/b/1979.mp3", "1979");
    title("99 Luftballons.flac", "99 LUFTBALLONS");
    title("07 Song.mp3", "SONG");
    title("12. Night Ride.mp3", "NIGHT RIDE");
    title("Mika_Song [Live].ogg", "MIKA SONG (LIVE)");
    title("\xE7\x9C\x9F\xE5\xA4\x9C\xE4\xB8\xAD.mp3", "SONG 7");
    char p[300];
    static const char *F[3] = { "01 - tone_mp3.mp3", "album.one/tone flac.flac", "album.one/Tone.Ogg" };
    for (int i = 0; i < 3; i++) { snprintf(p, sizeof p, "%s/%s", argv[1], F[i]); tone(p); }

    RadioHud h;
    check(audio_init(argv[2], NULL, argv[1], -1, 3), "init");
    check(n_mine == 4, "files found");
    audio_tune(-1); /* from off, back to the last station */
    static s16 out[533 * 2];
    int seen = 0;
    char last[96] = "";
    for (int i = 0; i < 60 * 24; i++) {
        while (audio_decode()) {}
        audio_mix(out, 533);
        audio_hud(&h, STEP);
        if (strcmp(last, h.line)) { printf("%s | %s\n", h.station, h.line); snprintf(last, sizeof last, "%s", h.line); seen++; }
    }
    check(!strcmp(h.station, "MY MUSIC"), "station name");
    check(seen >= 7, "songs follow one another");
    audio_exit();
    n_station = n_mine = 0;
    snprintf(p, sizeof p, "%s/nothing", argv[1]);
    check(audio_init(argv[2], NULL, p, 6, 3), "init without songs");
    for (int i = 0; i < 100; i++) { audio_decode(); audio_mix(out, 533); }
    audio_hud(&h, STEP);
    printf("%s | %s\n", h.station, h.line);
    check(!strncmp(h.line, "COPY MP3", 8), "help when empty");
    puts(bad ? "MY MUSIC TESTS FAILED" : "my music tests OK");
    return bad != 0;
}
