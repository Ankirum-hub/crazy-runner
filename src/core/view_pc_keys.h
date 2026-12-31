/* Part of view.c, Windows only: the buttons inside a text, as they look on the keyboard or on the pad in use. */
#include "../gen/ui_pc_uv.h"
#include "view_pc_api.h"
char view_key[PK_COUNT][PK_SLOTS][8] = { { "<" }, { ">" }, { "SPACE" }, { "DOWN" }, { "P" }, { "1" }, { "2" }, { "TAB" }, { "L" }, { "R" }, { "C" } };
#define K_SELECT "\10"
static const char *key_b = "ESC", *key_y = "L", *key_start = "ENTER", *key_select = "ESC"; /* these keys depend on the page */
static const char *cap_name(char ch) {
    static const char *const NAME[4][9] = { { "", "ENTER", "ESC", view_key[PK_GARAGE][0], "", view_key[PK_RADIO_PREV][0], view_key[PK_RADIO_NEXT][0], "", "ESC" }, { "", "A", "B", "X", "Y", "LB", "RB", "START", "VIEW" },
        { "", "A", "B", "X", "Y", "L", "R", "+", "-" }, { "", "", "", "", "", "L1", "R1", "OPTIONS", "SHARE" } };
    if (!view_keys && ch == 8) return key_select;
    if (!view_keys && (ch == 2 || ch == 4 || ch == 7)) return ch == 2 ? key_b : ch == 4 ? key_y : key_start;
    return NAME[view_keys][(int)ch];
}
static void letter_at(char ch, int x4, int y, int font, Rgb c) { /* x4: in quarters */
    const int i = ch == '~' ? 58 : ch - 33;
    const UiGlyph *g = &UI_GLYPH[font][i];
    x4 += UI_FINE[font][i][0];
    fine_x = x4 & 3;
    if (g->w) piece(x4 >> 2, y + g->y, g->w, g->h, g->u, g->v, g->u + g->w, g->v + g->h, c, 255);
    fine_x = 0;
}
static void letters(const char *s, int x, int y, int font, Rgb c) { /* y: the line they stand on */
    for (int x4 = x * 4; *s; s++) if (*s == '~' || (*s > 32 && *s <= 90)) {
        letter_at(*s, x4, y, font, c);
        x4 += UI_FINE[font][*s == '~' ? 58 : *s - 33][1];
    }
}
static bool cap_round(char ch) { return view_keys && ch <= 4; }
static int cap_letters(const char *s, int font) {
    int w = 0;
    for (; *s; s++) if (*s > 32 && *s <= 90) w += UI_FINE[font][*s - 33][1];
    return (w + 2) / 4;
}
static int cap_w(char ch, int k) {
    int d = k > 1 ? 18 : 13, w = cap_letters(cap_name(ch), k > 1 ? UF_KEY : UF_1) + (k > 1 ? 12 : 8);
    return cap_round(ch) || w < d ? d : w;
}
static void key_cap(const char *s, int x, int cy, int d, int w) { /* a key, or a long button of a pad */
    static const Rgb FACE = { 236, 234, 244 }, RIM = { 150, 146, 172 };
    int y = cy - d / 2, font = d > 13 ? UF_KEY : UF_1, high = d > 13 ? 11 : 8;
    rounded(x, y, w, d, 4, INK, 255);
    rounded(x + 1, y + 1, w - 2, d - 2, 3, RIM, 255);
    rounded(x + 1, y + 1, w - 2, d - 3, 3, FACE, 255);
    letters(s, x + (w - cap_letters(s, font) + 1) / 2, cy + high / 2, font, INK);
}
static void cap(char ch, int x, int cy, int d, int w) {
    static const Rgb XB[5] = { { 0, 0, 0 }, { 72, 170, 72 }, { 214, 54, 58 }, { 52, 112, 226 }, { 246, 190, 40 } }, DARK = { 62, 58, 84 },
                     PS[5] = { { 0, 0, 0 }, { 128, 170, 246 }, { 246, 98, 98 }, { 240, 140, 206 }, { 86, 214, 176 } };
    if (!cap_round(ch)) { key_cap(cap_name(ch), x, cy, d, w); return; }
    int y = cy - d / 2;
    rounded(x, y, d, d, d / 2, INK, 255);
    rounded(x + 1, y + 1, d - 2, d - 2, d / 2 - 1, view_keys == PAD_XBOX ? XB[(int)ch] : DARK, 255);
    if (view_keys == PAD_PLAYSTATION) {
        const UiIcon small[5] = { { 0, 0, 0 }, UI_CROSS12, UI_CIRCLE12, UI_SQUARE12, UI_TRIANGLE12 };
        UiIcon i = small[(int)ch];
        int s = d > 13 ? 12 : 9; /* the picture is fine enough to be made smaller */
        piece(x + (d - s) / 2, y + (d - s) / 2, s, s, i.u, i.v, i.u + i.size, i.v + i.size, PS[(int)ch], 255);
        return;
    }
    const char *s = cap_name(ch);
    int font = d > 13 ? UF_KEY : UF_1, high = d > 13 ? 11 : 8;
    const UiGlyph *g = &UI_GLYPH[font][*s - 33];
    letters(s, x + (d - g->w + 1) / 2 - g->x, cy + (high + 1) / 2 - (d > 13 ? 0 : 1), font, view_keys == PAD_XBOX && ch == 4 ? INK : WHITE);
}
/* k: 1 = 8 pixels high, above 7 per step */
static int advance(const char *s, int k, int font) { /* of one letter or button, in quarters */
    if (*s > 0 && *s < CAPS) return 4 * cap_w(*s, k) + (s[1] ? 4 : 0);
    if (*s == '~' || (*s > 32 && *s <= 90)) return UI_FINE[font][*s == '~' ? 58 : *s - 33][1];
    return 4 * (k <= 1 ? 3 : k * 5 / 2);
}
static int width(const char *s, int k, bool slant) {
    int w = 0;
    for (; *s; s++) w += advance(s, k, font_of(k, slant));
    return (w + 2) / 4;
}
static int text_w(const char *s, int k) { return width(s, k, false); }
static void glyphs(const char *s, int x, int y, int k, bool slant, Rgb c) { /* y is the top of a line 7k high */
    const int font = font_of(k, slant);
    for (int x4 = x * 4; *s; x4 += advance(s, k, font), s++) {
        if (*s > 0 && *s < CAPS) cap(*s, (x4 + 2) / 4, y + 7 * k / 2, k > 1 ? 18 : 13, cap_w(*s, k));
        else if (*s == '~' || (*s > 32 && *s <= 90)) letter_at(*s, x4, y + 7 * k, font, c);
    }
}
