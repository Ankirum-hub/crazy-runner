/* The "MY MUSIC" station: finds files in folders, reads each format at the right pitch and level, survives a broken
 * file and an empty folder, makes titles the font can draw. Usage: test_music tests/music radio_dir */
#include "../src/core/audio.c"
#include <sys/stat.h>
#ifdef _WIN32
#define mkdir(path, mode) mkdir(path)
#endif
static int bad;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); bad++; } }
static void title(const char *file, const char *want) {
    char t[60];
    file_title(t, sizeof t, file, 7);
    if (strcmp(t, want)) { printf("FAIL title %s: [%s]\n", file, t); bad++; }
}
static void own(const char *file, const char *want) { /* the title for the font of the console */
    char t[TITLE_MAX];
    own_title(t, sizeof t, file);
    if (strcmp(t, want)) { printf("FAIL own title %s: [%s]\n", file, t); bad++; }
}
static void copy(const char *from, const char *to) {
    FILE *a = fopen(from, "rb"), *b = fopen(to, "wb");
    for (int c; a && b && (c = fgetc(a)) != EOF;) fputc(c, b);
    check(a && b, "copy"); if (a) fclose(a); if (b) fclose(b);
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
    title("T\xC5\x8D" "ky\xC5\x8D.mp3", "TOKYO");
    own("03 - Beyonc\xC3\xA9 - Halo.mp3", ""); own("Don\xE2\x80\x99t Stop.mp3", ""); own("T\xC5\x8Dky\xC5\x8D.mp3", "");
    own("a/07. 夜の高速道路.mp3", "夜の高速道路"); own("星空ドライブ_Night Drive.mp3", "星空ドライブ Night Drive");
    own("キラ☆キラ ＦＭ〜ハート♪.ogg", "キラ☆キラ ＦＭ〜ハート♪");
    own("か\u3099き\u3099く\u3099 は\u309Aは\u3099 ト\u3099ホ\u309Aウ\u3099う\u3099 つ\u3099て\u3099.mp3", "がぎぐ ぱば ドポヴゔ づで"); /* as a Mac writes them */
    own("夜\xFF\xE3\x81.mp3", "夜"); own("夜\xF0\x9F\x8C\x99空.mp3", "夜空"); /* broken; a picture */
    char much[400] = "", all[TITLE_MAX];
    for (int i = 0; i < 100; i++) strcat(much, "夜");
    strcat(much, ".mp3");
    own_title(all, sizeof all, much);
    check(strlen(all) > TITLE_MAX - 5 && strlen(all) % 3 == 0, "a long title ends after a whole letter");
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
    check(!h.title[0], "no Japanese title for a plain name");
    audio_exit();
    n_station = n_mine = 0;
    mkdir("build/music_ja", 0777); mkdir("build/music_ja/邦楽", 0777); /* made here: some tools change such names on the way */
    snprintf(p, sizeof p, "%s/%s", argv[1], F[0]); copy(p, "build/music_ja/邦楽/01 - 真夜中のドライブ.mp3");
    check(audio_init(argv[2], NULL, "build/music_ja", 6, 3), "init with Japanese names");
    check(n_mine == 1, "a Japanese folder is read");
    for (int i = 0; i < 300; i++) { while (audio_decode()) {} audio_mix(out, 533); audio_hud(&h, STEP); }
    printf("%s | %s | %s | %.1f s\n", h.station, h.line, h.title, h.title_t);
    check(!strcmp(h.title, "真夜中のドライブ"), "Japanese title"); check(!strncmp(h.line, "SONG ", 5), "a line for who cannot write it");
    check(h.title_t > 0.5f && h.popup <= 0, "the time of the title, the end of the popup");
    audio_show(); audio_hud(&h, STEP); check(h.popup > 3, "shown again when asked");
    audio_tune(1); audio_hud(&h, STEP); check(!h.title[0], "no title when the radio is off");
    audio_tune(1); /* a station of the game, then back: for a moment its song is still the one on the air */
    int on_air = 0;
    for (int i = 0; i < 60 * 40 && on_air < 30; i++) { while (audio_decode()) {} audio_mix(out, 533); audio_hud(&h, STEP); on_air += h.line[0] && strcmp(h.line, "TUNING..."); }
    check(on_air == 30 && !h.title[0], "a song of the first station, without a title of ours");
    audio_tune(-1); audio_tune(-1); audio_hud(&h, STEP);
    check(!strcmp(h.station, "MY MUSIC") && !strcmp(h.line, "TUNING...") && !h.title[0], "nothing of the other station in MY MUSIC");
    for (int i = 0; i < 300; i++) { while (audio_decode()) {} audio_mix(out, 533); audio_hud(&h, STEP); }
    check(!strcmp(h.title, "真夜中のドライブ"), "then the song");
    audio_tune(1); audio_tune(1); audio_hud(&h, STEP);
    check(!strcmp(h.line, "TUNING...") && !h.title[0], "nor of MY MUSIC in the other station");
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
