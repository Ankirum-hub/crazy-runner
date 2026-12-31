/* Decodes every file named by the station list to its end. Usage: test_songs radio_dir */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_VORBIS_HEADER_ONLY
#include "../src/third_party/stb_vorbis.c"
int main(int argc, char **argv) {
    char path[300], line[300];
    int bad = 0, files = 0;
    double seconds = 0;
    if (argc < 2) return 2;
    snprintf(path, sizeof path, "%s/stations.txt", argv[1]);
    FILE *f = fopen(path, "r");
    if (!f) { puts("FAIL no station list"); return 1; }
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "station|", 8)) continue;
        char *p = strchr(line, '|') + 1;
        size_t n = strcspn(p, "|");
        if (strncmp(line, "react|", 6)) /* what follows a remark is never drawn */
        for (char *c = p + n; *c; c++) if (*c < 32 || *c > 90) if (*c != '|') { printf("FAIL %s: the game cannot draw '%c'\n", p, *c); bad++; break; }
        if (strlen(p + n) > 66) { printf("FAIL text too long: %s\n", p); bad++; }
        p[n] = 0;
        snprintf(path, sizeof path, "%s/%s", argv[1], p);
        stb_vorbis *v = stb_vorbis_open_filename(path, NULL, NULL);
        short b[4096];
        long got = 0;
        int k;
        if (!v || n > 31 || stb_vorbis_get_info(v).sample_rate != 32000) { printf("FAIL %s\n", path); bad++; if (v) stb_vorbis_close(v); continue; }
        unsigned want = stb_vorbis_stream_length_in_samples(v);
        while ((k = stb_vorbis_get_samples_short_interleaved(v, 2, b, 4096)) > 0) got += k;
        if (got + 4096 < (long)want || stb_vorbis_get_error(v)) { printf("FAIL %s stops early\n", path); bad++; }
        stb_vorbis_close(v);
        files++; seconds += got / 32000.0;
    }
    fclose(f);
    printf("%d files, %.0f s: %s\n", files, seconds, bad ? "RADIO TESTS FAILED" : "radio tests OK");
    return bad != 0;
}
