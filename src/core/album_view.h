/* The album of cards: the page behind the wardrobe (rules in garage.c). Included by view.c. The card is a picture in the
 * 3D scene, so that it turns in depth; it hangs in the dark, in the light of its own colour. */
#include "../gen/cards.h"
static const Rgb CARD_RGB[] = { CARD_COLOURS };
_Static_assert(sizeof CARD_RGB / sizeof *CARD_RGB == CARD_COUNT, "run tools/paint_cards.py after a change of the outfits");
_Static_assert(OUTFITS_SOLD <= 10, "the album has room for two rows of five cards");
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
/* A card just won: it rises, trembles, turns over in a burst of light. s = seconds since it shows its face, below 0 before. */
#define GOLD_CARD (Rgb){ 255, 206, 84 }
static float reveal_time(const Game *g) { return garage.turned ? g->state_time - garage.card_at - garage_reveal_turn() : fminf(g->state_time - garage.card_at - garage_reveal_turn(), -0.001f); }
static void reveal_pose(float s, float t, CardPose *p) {
    const float in = expf(-7 * t), u = fmaxf(0, 1 + s / garage_reveal_turn()), last = fmaxf(0, 1 + s / 0.24f);
    const float yaw = s < 0 ? 0.35f * in + 0.07f * u * u * sinf(t * 34) + 1.5f * last * last : -1.5f * expf(-5.5f * s) * cosf(4.5f * s) + 0.12f * sinf(s * 0.9f);
    p->cx = 0;
    p->cy = ALBUM_Y + 0.05f - 1.9f * in + (s < 0 ? 0 : 0.10f * expf(-4 * s) * sinf(fminf(s * 9, 3.1416f)));
    p->c = cosf(yaw); p->s = sinf(yaw);
}
static void reveal_light(float s, float t, Rgb k, bool gold) {
    const float u = s < 0 ? fmaxf(0, 1 + s / garage_reveal_turn()) : 1, open = s < 0 ? 0.8f * u : 1 + 0.5f * expf(-3 * s), at[3] = { 0, ALBUM_Y + 0.05f, 0.45f };
    layer = L_BEAM;
    sprite(at, 1.3f * open + 0.5f, 1.3f * open + 0.5f, 0, UV(GLOW), k, (int)(s < 0 ? 60 + 160 * u * u : 190));
    const int rays = gold ? 18 : 12;
    for (int i = 0; i < rays; i++) { /* rays that turn slowly behind it */
        const float a = 6.2832f * (float)i / (float)rays + t * 0.22f, l = (i & 1 ? 1.5f : 1.15f) * open, c = cosf(a), sn = sinf(a), w = i & 1 ? 0.10f : 0.16f;
        const float q[4][3] = { { at[0] - 0.02f * sn, at[1] + 0.02f * c, 0.44f }, { at[0] + 0.02f * sn, at[1] - 0.02f * c, 0.44f },
            { at[0] + l * c + w * l * sn, at[1] + l * sn - w * l * c, 0.44f }, { at[0] + l * c - w * l * sn, at[1] + l * sn + w * l * c, 0.44f } };
        const Uv g = UV(GLOW); /* from the bright middle of the glow to its edge */
        const s16 um = (s16)((g.u0 + g.u1) / 2), vm = (s16)((g.v0 + g.v1) / 2);
        pic(q[0], q[1], q[2], q[3], (Uv){ um, g.v0, um, vm }, i % 3 ? k : (Rgb){ 255, 244, 214 }, i % 3 ? k : (Rgb){ 255, 244, 214 }, s < 0 ? (int)(110 * u) : 120);
    }
    if (s < 0) return;
    layer = L_GLOW; /* in front of the card, outside of its picture soon enough */
    const float f = expf(-6 * s), near[3] = { 0, ALBUM_Y + 0.05f, -0.10f };
    if (f > 0.02f) sprite(near, 0.9f + 0.8f * (1 - f), 1.2f + 0.8f * (1 - f), 0, UV(GLOW), (Rgb){ 255, 250, 236 }, (int)(255 * f));
    const int stars = gold ? 40 : 24;
    for (int i = 0; i < stars; i++) { /* they fly out, slow down and fade; the secret card throws them again and again */
        const float h = (float)i * 0.618f, life = 1.3f + 0.7f * fmodf(h * 5, 1), v = gold ? fmodf(s + (i & 1 ? 0 : life * 0.5f) * (s > 1), life) : s;
        if (v >= life) continue;
        const float a = 6.2832f * fmodf(h * 3.7f, 1), far = 0.74f + (0.45f + 0.55f * fmodf(h * 9, 1)) * (1 - expf(-3.2f * v)), r = (0.030f + 0.022f * (float)(i % 3)) * (1 - v / life);
        const float e[3] = { far * 1.15f * cosf(a), ALBUM_Y + 0.05f + far * sinf(a) - 0.16f * v * v, -0.06f - 0.04f * (float)(i % 4) };
        sprite(e, r, r, s * 2 + h * 6, UV(STAR), i % 3 ? k : (Rgb){ 255, 250, 230 }, 255);
    }
}
CONSOLE static void build_album(const Game *g) {
    const float t = g->state_time - garage.card_at, clock = g->state_time;
    const bool big = garage.album_big, won = garage_has_card(garage.card);
    const float shown = reveal_time(g);
    const Rgb k = garage.reveal == 2 ? GOLD_CARD : won || garage.card == CARD_SECRET ? CARD_RGB[garage.card] : (Rgb){ 110, 96, 160 }, top = mix((Rgb){ 14, 10, 28 }, k, 0.10f), foot = mix((Rgb){ 14, 10, 28 }, k, 0.42f);
    const float hop = expf(-6 * t);
    /* large: no wider than the screen, it slides slowly from her face to her feet and back */
    const float yaw = (big ? 0.07f : 0.15f) * sinf(clock * 0.9f) - 1.45f * hop;
    CardPose p = { big ? 0 : ALBUM_X, ALBUM_Y + (big ? -0.30f * cosf(0.45f * fmaxf(0, t - 1)) : 0.012f * sinf(clock * 1.3f)), album_distance(), cam_eye[1], cosf(yaw), sinf(yaw) };
    if (garage.reveal) reveal_pose(shown, t, &p);
    out->card = true;
    out->deep = big ? 5.1f : 6.4f; /* with the 3D slider at its end the scenery is 9 pixels apart, 13 in large */
    layer = L_WORLD;
    const float w[4][3] = { { -3, -1, 0.5f }, { 3, -1, 0.5f }, { 3, 3, 0.5f }, { -3, 3, 0.5f } };
    quad2(w[0], w[1], w[2], w[3], foot, top);
    if (garage.reveal) reveal_light(shown, t, k, garage.reveal == 2);
    const float halo[3] = { p.cx * 1.25f, ALBUM_Y, 0.42f };
    layer = L_BEAM;
    if (!garage.reveal) sprite(halo, 1.5f, 1.5f, 0, UV(GLOW), k, won ? 150 : 70);
    for (int i = 0; i < 18 && won && !garage.reveal; i++) { /* sparks that rise behind it */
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
    if (secret) snprintf(s, sizeof s, "THE LAST ONE"); else snprintf(s, sizeof s, "CARD %d OF %d", i + 1, OUTFITS_SOLD);
    text(s, x, 92, 1, LEFT, false, WHITE);
    if (won) text(secret ? "SECRET CARD!" : "IN YOUR ALBUM", x, 110, 2, LEFT, false, secret ? YELLOW : CYAN);
    else {
        padlock(x, 111, DEAR);
        text("LOCKED", x + 18, 110, 2, LEFT, false, DEAR);
        if (secret) snprintf(s, sizeof s, "COLLECT ALL %d CARDS TO WIN IT", OUTFITS_SOLD); else snprintf(s, sizeof s, "BUY THE OUTFIT: %d COINS", OUTFITS[i].price);
        glyphs(s, x, 134, 1, false, WHITE);
    }
    if (won && g->state_time < garage.saved_until) {
        glyphs(garage.saved ? "SAVED ON THE SD CARD:" : "THE SD CARD DID NOT TAKE IT", x, 134, 1, false, garage.saved ? YELLOW : DEAR);
        if (garage.saved) { glyphs("3DS/CRAZYRUNNER/CARDS", x, 147, 1, false, WHITE); if (garage.saved > 1) glyphs("AND IN 3D: DCIM/300CRAZY", x, 159, 1, false, WHITE); }
    }
    snprintf(s, sizeof s, "%d / %d CARDS", n, OUTFITS_SOLD);
    text(s, x, 172, 1, LEFT, false, n == OUTFITS_SOLD ? YELLOW : WHITE);
    rounded(x, 186, 196, 10, 4, INK, 255);
    if (n) rounded(x + 2, 188, 192 * n / OUTFITS_SOLD, 6, 3, n == OUTFITS_SOLD ? YELLOW : CYAN, 255);
    rect(0, TOP_H - 17, TOP_W, 17, INK, 190);
    snprintf(s, sizeof s, "< > CARD    %s    " K_X " OUTFITS    " K_START " DRIVE", won ? K_A " LARGE    " K_Y " SAVE" : secret ? K_B " BACK" : K_A " TRY IT ON");
    glyphs(s, (TOP_W - text_w(s, 1)) / 2, TOP_H - 12, 1, false, WHITE);
    build_radio_popup(4);
}
static void reveal_word(const char *s, int x, float t, Rgb c) { /* it comes in large from the side and stops with a knock */
    if (t <= 0) return;
    const float in = expf(-11 * t), side = x < TOP_W / 2 ? -1 : 1;
    text(s, x + (int)(side * 150 * in), 98, 3, CENTER, true, c);
}
CONSOLE static void build_reveal_top(const Game *g) {
    const float s = reveal_time(g);
    const bool secret = garage.reveal == 2;
    panel = out->top; panel_n = &out->n_top;
    if (s < 0) {
        if (secret) { text("ALL", 58, 98, 3, CENTER, true, CYAN); text("CARDS!", 342, 98, 3, CENTER, true, CYAN); }
        return;
    }
    if (s < 0.22f) rect(0, 0, TOP_W, TOP_H, WHITE, (int)(210 * (1 - s / 0.22f))); /* one flash */
    reveal_word(secret ? "SECRET" : "NEW", 58, s - 0.12f, YELLOW);
    reveal_word("CARD!", 342, s - 0.26f, YELLOW);
    if (s > 1.6f) text(K_A " OK", 342, TOP_H - 20, 1, CENTER, false, WHITE);
}
CONSOLE static void build_reveal_bottom(void) {
    static const Rgb PANEL = { 36, 28, 58 };
    char s[64];
    const int n = garage_cards(), i = garage.card;
    const bool secret = garage.reveal == 2;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    text(secret ? "THE LAST ONE" : "HINATA'S ALBUM", BOT_W / 2, 40, 1, CENTER, false, CYAN);
    const char *name = !garage.turned ? "? ? ?" : secret ? CARD_SECRET_NAME : OUTFITS[i].name;
    text(name, BOT_W / 2, 62, text_w(name, 3) > BOT_W - 20 ? 2 : 3, CENTER, true, garage.turned ? YELLOW : WHITE);
    rect(60, 92, 200, 3, garage.turned ? CARD_RGB[i] : CARD_RGB[CARD_SECRET], 255);
    if (secret) snprintf(s, sizeof s, "ALL %d CARDS COLLECTED!", OUTFITS_SOLD); else snprintf(s, sizeof s, "%d / %d CARDS", n, OUTFITS_SOLD);
    text(s, BOT_W / 2, 118, 1, CENTER, false, n == OUTFITS_SOLD ? YELLOW : WHITE);
    rounded(60, 138, 200, 12, 5, INK, 255);
    rounded(62, 140, 196 * n / OUTFITS_SOLD, 8, 4, n == OUTFITS_SOLD ? YELLOW : CYAN, 255);
    if (secret && garage.turned) { snprintf(s, sizeof s, "NEW OUTFIT: %s", OUTFITS[OUT_CAPYBARA].name); text(s, BOT_W / 2, 166, 2, CENTER, false, CYAN); }
    button((BOT_W - GB_OK_W) / 2, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, garage.turned ? K_A " OK" : K_A " PASS", YELLOW, INK);
}
CONSOLE static void build_album_bottom(void) {
    static const Rgb PANEL = { 36, 28, 58 }, OFF = { 62, 52, 88 }, SHUT = { 50, 38, 80 };
    char s[64];
    const int at = garage.card;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("ALBUM", K_X " OUTFITS", garage_cards(), OUTFITS_SOLD);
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
    if (!won && secret) snprintf(s, sizeof s, "%d MORE TO FIND", OUTFITS_SOLD - garage_cards()); else snprintf(s, sizeof s, K_A " SEE THE OUTFIT");
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, secret ? OFF : YELLOW, secret ? WHITE : INK);
}
