/* The opening of the console and its title screen: two pictures of Hinata by the road, drawn in planes one behind the other.
 * While the game loads, the wide one with a bar; then the view comes closer until the near one takes over, and the logo drops
 * in. Included by view.c; when things happen: intro_step in menu.c; the pictures: tools/paint_intro.py. */
#include "../gen/intro.h"
#define PIC_W 1536.0f
#define PIC_H 1024.0f
#define PIC_SEEN 1488.0f    /* width in sight: a little is left at the edges for the distance between the eyes */
#define NEAR_SCALE 0.715f   /* a point x, y of the near picture is at 0.715 x + 253.4, 0.715 y + 256 in the wide one */
typedef struct { float cx, cy, w; } InSight; /* what is in sight, in pixels of the picture */
static struct Shot *shot;
static Vtx *shot_room(int tex, bool add, int n) {
    int at = out->painted ? 0 : LAYER_AT[L_GLOW] + out->n[L_GLOW]; /* over the road: behind its last layer */
    if (out->n_shot) at = out->shot[out->n_shot - 1].from + out->shot[out->n_shot - 1].n;
    if (at + n > MAX_DYN) return NULL;
    if (!out->n_shot || shot->tex != tex || shot->add != add) {
        if (out->n_shot == MAX_SHOT) return NULL;
        shot = &out->shot[out->n_shot++];
        *shot = (struct Shot){ tex, at, 0, add };
    }
    shot->n += n;
    return out->dyn + at;
}
/* x, y in pixels of the screen, from the top left; near: 1 = in its plane, less = behind it, more = before it */
static void screen_point(float x, float y, float near, float *o) {
    const float z = out->focus * 0.868f /* as in album_camera */ / near, k = tanf(FOV_Y / 2) * z / (TOP_H / 2);
    o[0] = (x - TOP_W / 2) * k; o[1] = (TOP_H / 2 - y) * k; o[2] = z;
}
static void shot_quad(int tex, bool add, float x0, float y0, float x1, float y1, const float near[4] /* top left, top right, foot left, foot right */, const float uv[4], Rgb c, float a0, float a1) {
    Vtx *o = shot_room(tex, add, 6);
    float p[4][3];
    if (!o) return;
    screen_point(x0, y0, near[0], p[0]); screen_point(x1, y0, near[1], p[1]); screen_point(x0, y1, near[2], p[2]); screen_point(x1, y1, near[3], p[3]);
    const int l = (int)(255 * a0), r = (int)(255 * a1), u0 = (int)uv[0], v0 = (int)uv[1], u1 = (int)uv[2], v1 = (int)uv[3];
    o[0] = o[3] = vtx(p[2], c, l, u0, v1); o[1] = vtx(p[3], c, r, u1, v1);
    o[2] = o[4] = vtx(p[1], c, r, u1, v0); o[5] = vtx(p[0], c, l, u0, v0);
}
static float look_x(const InSight *k, float x) { return (x - k->cx) * TOP_W / k->w + TOP_W / 2; }
static float look_y(const InSight *k, float y) { return (y - k->cy) * TOP_W / k->w + TOP_H / 2; }
static void glow_at(const InSight *k, float x, float y, float rx, float ry, float near, Rgb c, float a) {
    static const float UVS[4] = { 264 * 4, 130 * 8, 328 * 4, 194 * 8 };
    shot_quad(TEX_INTRO, true, look_x(k, x - rx), look_y(k, y - ry), look_x(k, x + rx), look_y(k, y + ry), (float[4]){ near, near, near, near }, UVS, c, a, a);
}
typedef struct { float x0, y0, x1, y1, near; } Piece; /* of the picture of the two: the car, and her */
/* alpha of the scenery, and of the two in front of it: they take over first, so that nothing shines through them */
static void paint_shot(int which, const InSight *k, float alpha, float front, float clock) {
    static const Piece PIECE[2][2] = { { { 285, 540, 850, 885, 0.66f }, { 915, 385, 1275, 975, 0.90f } }, { { 40, 395, 822, 870, 0.68f }, { 885, 190, 1375, 995, 0.90f } } };
    static const float HORIZON[2] = { 590, 480 };
    static const struct { float x[4], y, r; float mirror[2], my; } LAMP[2] = { { { 488, 529, 743, 783 }, 707, 62, { 508, 745 }, 935 }, { { 325, 384, 682, 740 }, 629, 84, { 335, 690 }, 935 } };
    const int far = which ? TEX_INTRO_NEAR : TEX_INTRO_WIDE, top = far + 1;
    const Rgb W = { 255, 255, 255 }, MIST = { 205, 212, 245 }, RED_LAMP = { 255, 84, 54 };
    for (int y = 0; y < INTRO_GRID_H; y++) for (int x = 0; x < INTRO_GRID_W; x++) {
        const u8 *n = INTRO_NEAR[which] + y * (INTRO_GRID_W + 1) + x;
        const float cw = 1.0f / INTRO_GRID_W, ch = 1.0f / INTRO_GRID_H;
        shot_quad(far, false, look_x(k, PIC_W * cw * (float)x), look_y(k, PIC_H * ch * (float)y), look_x(k, PIC_W * cw * (float)(x + 1)), look_y(k, PIC_H * ch * (float)(y + 1)),
            (float[4]){ n[0] / 255.0f, n[1] / 255.0f, n[INTRO_GRID_W + 1] / 255.0f, n[INTRO_GRID_W + 2] / 255.0f },
            (float[4]){ 2048 * cw * (float)x, INTRO_V * ch * (float)y, 2048 * cw * (float)(x + 1), INTRO_V * ch * (float)(y + 1) }, W, alpha, alpha);
    }
    /* two banks of mist over the far end of the road, each at its pace */
    for (int b = 0; b < 2; b++) for (int i = 0; i < 8; i++) {
        static const float SHOWN[2][9] = { { 0, 0.55f, 0.9f, 1, 1, 1, 0.8f, 0.3f, 0 }, { 0, 0.5f, 0.9f, 1, 0.75f, 0.25f, 0, 0, 0 } /* the guard rail stays clear */ };
        const float x0 = PIC_W * (float)i / 8, x1 = PIC_W * (float)(i + 1) / 8, mid = HORIZON[which] + (b ? 30 : -75), tall = b ? 95 : 130;
        const float u = fmodf(clock * (b ? 0.022f : -0.013f) + 8, 1) * 2048 + (b ? 900 : 0), s = b ? 0.55f : 0.40f;
        const float n = b ? 0.26f : 0.14f;
        shot_quad(TEX_INTRO, false, look_x(k, x0), look_y(k, mid - tall), look_x(k, x1), look_y(k, mid + tall), (float[4]){ n, n, n, n },
            (float[4]){ u + 256 * (float)i, 8, u + 256 * (float)(i + 1), 127 * 8 }, MIST, SHOWN[b][i] * s * alpha, SHOWN[b][i + 1] * s * alpha);
    }
    const float beat = (0.62f + 0.22f * sinf(clock * 2.1f) + 0.07f * sinf(clock * 7.3f));
    for (int i = 0; i < 2; i++) glow_at(k, LAMP[which].mirror[i], LAMP[which].my, 105, 130, 0.72f, RED_LAMP, 0.55f * beat * alpha); /* on the wet road */
    for (int i = 0; i < 2; i++) {
        const Piece *p = &PIECE[which][i];
        shot_quad(top, false, look_x(k, p->x0), look_y(k, p->y0), look_x(k, p->x1), look_y(k, p->y1), (float[4]){ p->near, p->near, p->near, p->near },
            (float[4]){ p->x0 * 2048 / PIC_W, p->y0 * INTRO_V / PIC_H, p->x1 * 2048 / PIC_W, p->y1 * INTRO_V / PIC_H }, W, front, front);
        if (!i) for (int j = 0; j < 4; j++) glow_at(k, LAMP[which].x[j], LAMP[which].y, LAMP[which].r, LAMP[which].r, 0.70f, RED_LAMP, 0.60f * beat * front);
    }
}
static float ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static void paint_logo(float x, float y, float w) { /* a little before the screen */
    static const float N[4] = { 1.14f, 1.14f, 1.14f, 1.14f }, UVS[4] = { 2 * 4, 132 * 8, 254 * 4, 245 * 8 };
    shot_quad(TEX_INTRO, false, x, y, x + w, y + w * 113 / 252, N, UVS, (Rgb){ 255, 255, 255 }, 1, 1);
#ifdef CR_DEV /* "DEV" over its lower right corner: gfx_dev/intro_fx.png, made by tools/dev_art.py */
    static const float D[4] = { 1.18f, 1.18f, 1.18f, 1.18f }, UVD[4] = { 340 * 4, 132 * 8, 508 * 4, 252 * 8 };
    shot_quad(TEX_INTRO, false, x + w * 0.77f, y + w * 0.31f, x + w * 1.15f, y + w * (0.31f + 0.38f * 120 / 168), D, UVD, (Rgb){ 255, 255, 255 }, 1, 1);
#endif
}
static bool intro_shown(const Game *g) { return intro.on && g->state == ST_TITLE && !intro.road; }
static void paint_stage(void) {
    out->view = (Mat34){ { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
    out->focus = 2.3f;
    out->deep = 0.75f;             /* with the 3D slider at its end, what is endlessly far is 12 pixels apart */
    out->hidden = 0;
    out->clear = (Rgb){ 14, 12, 30 };
    out->painted = true;
}
static void build_intro(void) {
    const float e = ease((intro.t - INTRO_MOVE) / (INTRO_LOGO - INTRO_MOVE)), f = ease((e - 0.86f) / 0.14f);
    const InSight wide = { 768 + (768 * NEAR_SCALE + 253.4f - 768) * e, 512 + (525 * NEAR_SCALE + 256 - 512) * e, PIC_SEEN * (1 + (NEAR_SCALE - 1) * e) }, near = { 768, 525, PIC_SEEN };
    paint_stage();
    if (f < 1 && intro.wide) paint_shot(0, &wide, 1, 1, intro.clock);
    if (f > 0 || !intro.wide) paint_shot(1, &near, intro.wide ? fmaxf(0, 2 * f - 1) : 1, intro.wide ? fminf(1, 2 * f) : 1, intro.clock);
    const float drop = 1 - ease((intro.t - INTRO_LOGO) / 0.4f);
    if (intro.t > INTRO_LOGO) paint_logo(112, 7 - 90 * drop * drop, 150);
}
static void intro_curtain(void) { /* from the picture to the road and back */
    const float a = intro.road || intro.idle < 1 ? 1 - intro.since / INTRO_FADE : (intro.idle - INTRO_IDLE) / INTRO_FADE + 1;
    if (a <= 0) return;
    rect(0, 0, TOP_W, TOP_H, INK, a > 1 ? 255 : (int)(255 * a));
    out->words_top.a = a > 1 ? 0 : (u8)(out->words_top.a * (1 - a)); /* these letters come after the panel */
}
CONSOLE static void build_title(const Game *g, const char *label) {
    char s[96];
    const bool blink = (int)(intro.clock * 2.5f) & 1;
    panel = out->top; panel_n = &out->n_top;
    if (intro.road) { /* the car drives by itself, as on the machines of an arcade */
        build_radio_popup(148);
        if (intro.since >= INTRO_FADE * 0.5f) paint_logo(112, 7, 150);
        if (!blink) text("PRESS ANY BUTTON", TOP_W / 2, 200, 2, CENTER, false, WHITE);
        intro_curtain();
        return;
    }
    if (intro.load < 1 || intro.t < INTRO_MOVE) { /* on the wet road */
        text("LOADING", TOP_W / 2, 203, 1, CENTER, false, WHITE);
        rounded(TOP_W / 2 - 80, 214, 160, 9, 4, INK, 230);
        rounded(TOP_W / 2 - 78, 216, 5 + (int)(151 * intro.load), 5, 2, (Rgb){ 255, 180, 70 }, 255);
        return;
    }
    if (intro.t < INTRO_END) return;
    build_radio_popup(158); /* under the logo, above PRESS START */
    snprintf(s, sizeof s, "PRESS %s TO DRIVE", label);
    if (!blink) text(s, 150, 204, 2, CENTER, false, WHITE);
    if (g->best > 0) { snprintf(s, sizeof s, "BEST SCORE %d", g->best); text(s, 150, 223, 1, CENTER, false, CYAN); }
    snprintf(s, sizeof s, "COINS %d", garage.coins); text(s, TOP_W - 8, 6, 1, RIGHT, false, YELLOW);
    if (garage.wrenches > 0) { snprintf(s, sizeof s, "WRENCHES %d", garage.wrenches); text(s, TOP_W - 8, 17, 1, RIGHT, false, WHITE); }
    snprintf(s, sizeof s, "RANK %d", career.rank + 1); text(s, 8, 6, 1, LEFT, false, WHITE); text(RANK[career.rank].name, 8, 17, 1, LEFT, false, YELLOW);
    text("A GAME BY ANKI", TOP_W - 8, 226, 1, RIGHT, false, YELLOW);
    intro_curtain();
}
void view_build_loading(RenderList *rl) {
    out = rl;
    memset(rl->n, 0, sizeof rl->n);
    rl->n_item = rl->n_top = rl->n_bottom = rl->n_small = rl->n_shot = 0;
    rl->card = false; rl->words_top.a = rl->words_low.a = 0; rl->fog_near = 45; rl->fog_far = 236;
    build_intro();
    build_title(NULL, "");
}
