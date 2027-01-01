/* The font functions of libctru on a computer, for src/platform/n3ds/words.h, over a .bcfnt file: for instance the free font that
 * the Azahar emulator puts in the place of the console's (externals/open_source_archives, LZ11 inside). None is kept here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define GPU_A4 11
typedef struct { s8 left; u8 glyphWidth, charWidth; } charWidthInfo_s;
typedef struct { u8 cellWidth, cellHeight; u32 sheetSize; u16 sheetFmt, nRows, nLines, sheetWidth, sheetHeight; const u8 *sheetData; } TGLP_s;
typedef struct { u16 alterCharIndex; charWidthInfo_s defaultWidth; } FINF_s;
typedef struct { FINF_s finf; TGLP_s tglp; const u8 *file; u32 cwdh, cmap; } CFNT_s;
static u32 f16(const u8 *p) { return p[0] | (u32)p[1] << 8; }
static u32 f32(const u8 *p) { return f16(p) | f16(p + 2) << 16; }
static const TGLP_s *fontGetGlyphInfo(CFNT_s *f) { return &f->tglp; }
static const FINF_s *fontGetInfo(CFNT_s *f) { return &f->finf; }
static int fontGlyphIndexFromCodePoint(CFNT_s *f, u32 c) {
    u32 r = 0xFFFF;
    for (u32 at = f->cmap; at && r == 0xFFFF; at = f32(f->file + at + 8)) {
        const u8 *m = f->file + at;
        if (c < f16(m) || c > f16(m + 2)) continue;
        if (f16(m + 4) == 0) r = f16(m + 12) + c - f16(m);
        else if (f16(m + 4) == 1) r = f16(m + 12 + 2 * (c - f16(m)));
        else for (u32 i = 0; i < f16(m + 12); i++) if (f16(m + 14 + 4 * i) == c) r = f16(m + 16 + 4 * i);
    }
    return r == 0xFFFF ? f->finf.alterCharIndex : (int)r;
}
static const charWidthInfo_s *fontGetCharWidthInfo(CFNT_s *f, int g) {
    for (u32 at = f->cwdh; at; at = f32(f->file + at + 4)) {
        const u8 *w = f->file + at;
        if ((u32)g >= f16(w) && (u32)g <= f16(w + 2)) return (const charWidthInfo_s *)(w + 8 + 3 * ((u32)g - f16(w)));
    }
    return &f->finf.defaultWidth;
}
static CFNT_s *font_open(const char *path) {
    static CFNT_s f;
    FILE *in = fopen(path, "rb");
    if (!in) return NULL;
    fseek(in, 0, SEEK_END);
    const size_t n = (size_t)ftell(in);
    u8 *d = malloc(n);
    rewind(in);
    if (fread(d, 1, n, in) != n) exit(1);
    fclose(in);
    const u8 *i = d + f16(d + 6), *t = d + f32(i + 16); /* FINF; the pointers inside are counted from the start of the file */
    f.file = d; f.cwdh = f32(i + 20); f.cmap = f32(i + 24);
    f.finf = (FINF_s){ (u16)f16(i + 10), { (s8)i[12], i[13], i[14] } };
    f.tglp = (TGLP_s){ t[0], t[1], f32(t + 4), (u16)f16(t + 10), (u16)f16(t + 12), (u16)f16(t + 14), (u16)f16(t + 16), (u16)f16(t + 18), d + f32(t + 20) };
    return &f;
}
