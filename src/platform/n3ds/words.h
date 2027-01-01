/* Writes one line of UTF-8 with the font of the console, which has the Japanese letters, so that the game need not carry them.
 * Uses the names of libctru's font.h: tests/font_soft.h gives them to a computer. */
#ifndef CR_WORDS_H
#define CR_WORDS_H
#define WORDS_CELL (WORDS_H * 2) /* the letters of the console are 30 high and are drawn at half their size */

/* one point of a sheet of letters: 4 bits, in squares of 8 x 8, each in the order of the graphics chip */
static int words_ink(const TGLP_s *t, const u8 *sheet, int x, int y) {
    if (x >= t->sheetWidth || y >= t->sheetHeight) return 0;
    const int i = ((y & ~7) * t->sheetWidth + (x & ~7) * 8) |
        (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
    return sheet[i >> 1] >> (i & 1) * 4 & 15;
}
/* out: WORDS_W x WORDS_H points of white, 4 bits of light and 4 of alpha, in the order of the chip. Returns the width of the line,
 * which ends with "..." if it is too long; 0 if nothing could be written. */
static int words_paint(CFNT_s *font, const char *s, u8 *out) {
    const TGLP_s *t = font ? fontGetGlyphInfo(font) : NULL;
    if (!t || t->sheetFmt != GPU_A4 || t->cellHeight > WORDS_CELL || !t->nRows || !t->nLines) return 0;
    memset(out, 0xF0, WORDS_W * WORDS_H);
    const int dots = fontGetCharWidthInfo(font, fontGlyphIndexFromCodePoint(font, '.'))->charWidth;
    const int none = fontGetInfo(font)->alterCharIndex, lift = (WORDS_CELL - t->cellHeight) / 4 * 2;
    int pen = 0, end = 0; /* in points of the large letters */
    for (int after = 0; *s || after;) {
        u32 c = '.';
        if (after) after--;
        else {
            const u8 b = (u8)*s++; /* own_title in audio.c gives good UTF-8 of 1 to 3 bytes */
            c = b < 0x80 ? b : b < 0xE0 ? b & 31 : b & 15;
            for (int more = b < 0x80 ? 0 : b < 0xE0 ? 1 : 2; more && *s; more--) c = c << 6 | ((u8)*s++ & 63);
        }
        int g = fontGlyphIndexFromCodePoint(font, c);
        if (c == 0x301C || c == 0xFF5E) { /* two codes for the wave of a Japanese title, not in every font */
            static const u16 WAVE[] = { 0xFF5E, 0x301C, '~', '-' };
            for (int i = 0; i < 4 && g == none; i++) g = fontGlyphIndexFromCodePoint(font, WAVE[i]);
        }
        if (g < 0) continue;
        const charWidthInfo_s *w = fontGetCharWidthInfo(font, g);
        if (!after && c != '.' && pen + w->charWidth + 3 * dots + 4 > WORDS_W * 2) { after = 3; s = ""; continue; }
        if (pen + w->charWidth + 2 > WORDS_W * 2) break;
        const int per = t->nRows * t->nLines, k = g % per;
        const u8 *sheet = t->sheetData + (size_t)(g / per) * t->sheetSize;
        const int u = k % t->nRows * (t->cellWidth + 1) + 1, v = k / t->nRows * (t->cellHeight + 1) + 1;
        const int left = pen + w->left < 0 ? 0 : pen + w->left;
        for (int y = 0; y < t->cellHeight; y += 2) for (int x = left & ~1; x < left + w->glyphWidth && x < WORDS_W * 2; x += 2) {
            int sum = 0;
            for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
                const int gx = x + i - left;
                if (gx >= 0 && gx < w->glyphWidth && y + j < t->cellHeight) sum += words_ink(t, sheet, u + gx, v + y + j);
            }
            const int px = x / 2, py = (y + lift) / 2;
            u8 *o = out + ((py & ~7) * WORDS_W + (px & ~7) * 8 + ((px & 1) | (py & 1) << 1 | (px & 2) << 1 | (py & 2) << 2 | (px & 4) << 2 | (py & 4) << 3));
            sum = (sum * 5 + 8) / 16 + (*o & 15); /* a little stronger than the plain average: thin lines stay easy to read */
            *o = (u8)(0xF0 | (sum > 15 ? 15 : sum));
        }
        pen += w->charWidth;
        end = pen > left + w->glyphWidth ? pen : left + w->glyphWidth;
    }
    end = (end + 1) / 2;
    return end > WORDS_W ? WORDS_W : end;
}
#endif
