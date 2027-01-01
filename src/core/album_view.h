/* The album of cards: the page behind the wardrobe (rules in garage.c). Included by view.c. The card is a picture in the
 * 3D scene, so that it turns in depth; it hangs in the dark, in the light of its own colour. */
#include "../gen/cards.h"
static const Rgb CARD_RGB[] = { CARD_COLOURS };
_Static_assert(sizeof CARD_RGB / sizeof *CARD_RGB == CARD_COUNT, "run tools/paint_cards.py after a change of the outfits");
_Static_assert(OUTFIT_COUNT <= 10, "the album has room for two rows of five cards");
#define ALBUM_Y 1.0f        /* height of the middle of the card, which is 1 wide and 1.5 high */
#define ALBUM_X -0.74f      /* beside the words */
static float album_distance(void) { return garage.album_big ? 0.86f : 1.70f; } /* from the camera to the card */
static void album_camera(void) {
    const float d = album_distance(), eye[3] = { 0, ALBUM_Y - (garage.album_big ? 0 : 0.045f), -d }, to[3] = { 0, eye[1], 0 };
    out->focus = d / 0.868f; /* Mtx_PerspStereo of citro3d puts the plane of the screen at focus x tan(FOV_Y / 2) x width / height: on the frame */
    look_at(eye, to);
}
/* The card is a box with a window: the frame in the plane of the screen, then Hinata, who stands out in the middle, then the
 * scenery. Seen from straight ahead the planes cover each other exactly, as in the drawing; a turn of the card or the
 * distance between the eyes moves them apart. Depths in widths of the card. */
#define CARD_BACK_Z 0.16f
#define CARD_HER_Z 0.085f   /* her edges; the middle comes nearer by CARD_RELIEF_Z */
#define CARD_RELIEF_Z 0.065f
static const u8 CARD_LIFT[][(CARD_GRID_W + 1) * (CARD_GRID_H + 1)] = { CARD_RELIEF };
typedef struct { float cx, cy, d, eye_y, c, s; } CardPose;
static void card_point(const CardPose *p, float x, float y, float z, float grow, float *o) { /* x, y from the middle of the card */
    const float k = z / p->d, X = x * (1 + k) * grow;
    o[0] = p->cx * (1 + k) + p->c * X - p->s * z;
    o[1] = p->eye_y + (p->cy + y * grow - p->eye_y) * (1 + k);
    o[2] = p->s * X + p->c * z;
}
static void card_plane(const CardPose *p, float z, float grow, Uv t) {
    static const s8 S[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
    float q[4][3];
    for (int i = 0; i < 4; i++) card_point(p, 0.5f * (float)S[i][0], 0.75f * (float)S[i][1], z, grow, q[i]);
    pic(q[0], q[1], q[2], q[3], t, (Rgb){ 255, 255, 255 }, (Rgb){ 255, 255, 255 }, 255);
}
CONSOLE static void build_album(const Game *g) {
    const float t = g->state_time - garage.card_at, clock = g->state_time;
    const bool big = garage.album_big, won = garage_has_card(garage.card);
    const Rgb k = won || garage.card == CARD_SECRET ? CARD_RGB[garage.card] : (Rgb){ 110, 96, 160 }, top = mix((Rgb){ 14, 10, 28 }, k, 0.10f), foot = mix((Rgb){ 14, 10, 28 }, k, 0.42f);
    const float hop = expf(-6 * t);
    /* large: no wider than the screen, it slides slowly from her face to her feet and back */
    const float yaw = (big ? 0.07f : 0.15f) * sinf(clock * 0.9f) - 1.45f * hop;
    const CardPose p = { big ? 0 : ALBUM_X, ALBUM_Y + (big ? -0.30f * cosf(0.45f * fmaxf(0, t - 1)) : 0.012f * sinf(clock * 1.3f)), album_distance(), cam_eye[1], cosf(yaw), sinf(yaw) };
    out->card = true;
    out->deep = big ? 5.1f : 6.4f; /* with the 3D slider at its end the scenery is 9 pixels apart, 13 in large */
    layer = L_WORLD;
    const float w[4][3] = { { -3, -1, 0.5f }, { 3, -1, 0.5f }, { 3, 3, 0.5f }, { -3, 3, 0.5f } };
    quad2(w[0], w[1], w[2], w[3], foot, top);
    const float halo[3] = { p.cx * 1.25f, ALBUM_Y, 0.42f };
    layer = L_BEAM;
    sprite(halo, 1.5f, 1.5f, 0, UV(GLOW), k, won ? 150 : 70);
    for (int i = 0; i < 18 && won; i++) { /* sparks that rise behind it */
        const float s = (float)i * 0.618f, u = fmodf(clock * (0.05f + 0.03f * (float)(i % 3)) + s, 1), r = (0.018f + 0.012f * (float)(i % 4)) * sinf(3.1416f * u);
        const float e[3] = { -1.75f + 1.7f * fmodf(s * 7.3f, 1) + 0.06f * sinf(clock + s * 20), 0.1f + 1.8f * u, 0.22f + 0.06f * (float)(i % 4) };
        sprite(e, r, r, clock * 0.5f + s, UV(STAR), i % 3 ? k : (Rgb){ 255, 244, 214 }, 200);
    }
    const int n = view_card(g);
    if (view_card_loaded != n) return; /* not in memory yet */
    if (!big) { /* its shadow */
        float q[4][3];
        static const s8 S[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
        for (int i = 0; i < 4; i++) { card_point(&p, 0.62f * (float)S[i][0], 0.87f * (float)S[i][1], 0, 1, q[i]); q[i][0] += 0.05f; q[i][1] -= 0.07f; q[i][2] += 0.3f; }
        layer = L_SHADOW;
        pic(q[0], q[1], q[2], q[3], UV(SHADOW), (Rgb){ 6, 4, 14 }, (Rgb){ 6, 4, 14 }, 200);
    }
    layer = L_SKY; /* the sheet with the hole: its edge lies under the band of the frame */
    for (int i = 0; i < 4; i++) {
        static const s8 S[5][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 } };
        float q[4][3];
        for (int j = 0; j < 2; j++) {
            const float sx = (float)S[i + j][0], sy = (float)S[i + j][1];
            card_point(&p, 0.474f * sx, 0.724f * sy, 0.008f, 1, q[j]);
            card_point(&p, 1.5f * sx, 2.0f * sy, 0.008f, 1, q[3 - j]);
        }
        quad(q[0], q[1], q[2], q[3], WHITE);
    }
    layer = L_PLACE;
    card_plane(&p, CARD_BACK_Z, 1.07f, (Uv){ 0, 0, 2048, 2048 });
    layer = L_SMOKE;
    const u8 *lift = CARD_LIFT[n - 1];
    for (int y = 0; y < CARD_GRID_H; y++) for (int x = 0; x < CARD_GRID_W; x++) {
        static const u8 C[4][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } };
        float q[4][3];
        for (int j = 0; j < 4; j++) {
            const int X = x + C[j][0], Y = y + C[j][1];
            card_point(&p, (float)X / CARD_GRID_W - 0.5f, 0.75f - 1.5f * (float)Y / CARD_GRID_H, CARD_HER_Z - CARD_RELIEF_Z * (float)lift[Y * (CARD_GRID_W + 1) + X] / 255, 1.02f, q[j]);
        }
        const int u0 = 4 + 1016 * x / CARD_GRID_W, u1 = 4 + 1016 * (x + 1) / CARD_GRID_W, v0 = 2048 * y / CARD_GRID_H, v1 = 2048 * (y + 1) / CARD_GRID_H;
        pic(q[0], q[1], q[2], q[3], (Uv){ (s16)u0, (s16)v0, (s16)u1, (s16)v1 }, (Rgb){ 255, 255, 255 }, (Rgb){ 255, 255, 255 }, 255);
    }
    card_plane(&p, 0, 1, (Uv){ 1028, 0, 2044, 2048 });
}
static const char *card_name(int i) { return i == CARD_SECRET ? garage_has_card(i) ? CARD_SECRET_NAME : "SECRET CARD" : OUTFITS[i].name; }
CONSOLE static void build_album_top(const Game *g) {
    char s[64];
    const int i = garage.card, n = garage_cards(), x = 192;
    const bool won = garage_has_card(i), secret = i == CARD_SECRET;
    const Rgb k = CARD_RGB[i];
    panel = out->top; panel_n = &out->n_top;
    if (garage.album_big) {
        if (g->state_time - garage.card_at > 3) return; /* then nothing is left but the picture */
        rect(0, TOP_H - 17, TOP_W, 17, INK, 190);
        snprintf(s, sizeof s, "< > CARD          " K_B " BACK");
        glyphs(s, (TOP_W - text_w(s, 1)) / 2, TOP_H - 12, 1, false, WHITE);
        return;
    }
    text("HINATA'S ALBUM", x, 34, 1, LEFT, false, CYAN);
    text(card_name(i), x, 50, text_w(card_name(i), 3) > TOP_W - x - 8 ? 2 : 3, LEFT, true, YELLOW);
    rect(x, 79, 196, 3, k, 255);
    if (secret) snprintf(s, sizeof s, "THE LAST ONE"); else snprintf(s, sizeof s, "CARD %d OF %d", i + 1, OUTFIT_COUNT);
    text(s, x, 92, 1, LEFT, false, WHITE);
    if (won) text(secret ? "SECRET CARD!" : "IN YOUR ALBUM", x, 110, 2, LEFT, false, secret ? YELLOW : CYAN);
    else {
        padlock(x, 111, DEAR);
        text("LOCKED", x + 18, 110, 2, LEFT, false, DEAR);
        if (secret) snprintf(s, sizeof s, "COLLECT ALL %d CARDS TO WIN IT", OUTFIT_COUNT); else snprintf(s, sizeof s, "BUY THE OUTFIT: %d COINS", OUTFITS[i].price);
        glyphs(s, x, 134, 1, false, WHITE);
    }
    if (won && g->state_time < garage.saved_until) {
        glyphs(garage.saved ? "SAVED ON THE SD CARD:" : "THE SD CARD DID NOT TAKE IT", x, 134, 1, false, garage.saved ? YELLOW : DEAR);
        if (garage.saved) { glyphs("3DS/CRAZYRUNNER/CARDS", x, 147, 1, false, WHITE); if (garage.saved > 1) glyphs("AND IN 3D: DCIM/300CRAZY", x, 159, 1, false, WHITE); }
    }
    snprintf(s, sizeof s, "%d / %d CARDS", n, OUTFIT_COUNT);
    text(s, x, 172, 1, LEFT, false, n == OUTFIT_COUNT ? YELLOW : WHITE);
    rounded(x, 186, 196, 10, 4, INK, 255);
    if (n) rounded(x + 2, 188, 192 * n / OUTFIT_COUNT, 6, 3, n == OUTFIT_COUNT ? YELLOW : CYAN, 255);
    rect(0, TOP_H - 17, TOP_W, 17, INK, 190);
    snprintf(s, sizeof s, "< > CARD    %s    " K_X " OUTFITS    " K_START " DRIVE", won ? K_A " LARGE    " K_Y " SAVE" : secret ? K_B " BACK" : K_A " TRY IT ON");
    glyphs(s, (TOP_W - text_w(s, 1)) / 2, TOP_H - 12, 1, false, WHITE);
    build_radio_popup(4);
}
CONSOLE static void build_album_bottom(void) {
    static const Rgb PANEL = { 36, 28, 58 }, OFF = { 62, 52, 88 }, SHUT = { 50, 38, 80 };
    char s[64];
    const int at = garage.card;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("ALBUM", K_X " OUTFITS", garage_cards(), OUTFIT_COUNT);
    for (int i = 0; i < CARD_COUNT; i++) {
        const bool secret = i == CARD_SECRET, won = garage_has_card(i);
        const int x = secret ? GB_ALB_SECRET_X : GB_ALB_X + i % GB_ALB_COLS * GB_ALB_STEP_X, y = secret ? GB_ALB_SECRET_Y : GB_ALB_Y + i / GB_ALB_COLS * GB_ALB_STEP_Y;
        if (i == at) rounded(x - 2, y - 2, GB_ALB_W + 4, GB_ALB_H + 4, 4, YELLOW, 255);
        rect(x, y, GB_ALB_W, GB_ALB_H, i == at ? INK : won || secret ? CARD_RGB[i] : INK, 255);
        const int k = i + !won, u = CARD_SMALL_U(k), v = CARD_SMALL_V(k); /* after the secret card comes the one that hides it */
        if (won || secret) out->small[out->n_small++] = (Rect){ (s16)(x + 2), (s16)(y + 2), CARD_SMALL_W, CARD_SMALL_H, (s16)u, (s16)v, (s16)(u + CARD_SMALL_W * 8), (s16)(v + CARD_SMALL_H * 16),
            255, 255, 255, 255 };
        else {
            rect(x + 2, y + 2, GB_ALB_W - 4, GB_ALB_H - 4, SHUT, 255);
            padlock(x + GB_ALB_W / 2 - 5, y + 20, DEAR);
            snprintf(s, sizeof s, "%d", OUTFITS[i].price);
            glyphs(s, x + (GB_ALB_W - text_w(s, 1)) / 2, y + 44, 1, false, garage.coins >= OUTFITS[i].price ? YELLOW : DEAR);
        }
    }
    if (garage.card_new) for (int i = 0; i < CARD_COUNT; i++) if (garage.card_new >> i & 1) { /* above the small cards there is no panel: the sign stands on the frame's foot */
        const int x = i == CARD_SECRET ? GB_ALB_SECRET_X : GB_ALB_X + i % GB_ALB_COLS * GB_ALB_STEP_X, y = i == CARD_SECRET ? GB_ALB_SECRET_Y : GB_ALB_Y + i / GB_ALB_COLS * GB_ALB_STEP_Y;
        rect(x, y + GB_ALB_H, GB_ALB_W, 3, PINK, 255);
    }
    const bool won = garage_has_card(at), secret = at == CARD_SECRET;
    text(card_name(at), BOT_W / 2, 178, 2, CENTER, true, won ? YELLOW : WHITE);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (won) {
        button(GB_ALBUM_X, GB_BUTTON_Y, GB_ALBUM_W, GB_BUTTON_H, K_Y " SAVE", CYAN, INK);
        button(GB_WEAR_OK_X, GB_BUTTON_Y, GB_WEAR_OK_W, GB_BUTTON_H, K_A " LARGE", YELLOW, INK);
        return;
    }
    if (!won && secret) snprintf(s, sizeof s, "%d MORE TO FIND", OUTFIT_COUNT - garage_cards()); else snprintf(s, sizeof s, K_A " SEE THE OUTFIT");
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, secret ? OFF : YELLOW, secret ? WHITE : INK);
}
