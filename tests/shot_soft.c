/* Pictures of the game without a graphics card: the same sums as src/platform/win32/main.c, done by the processor. For
 * Linux machines; see tests/shots.sh, which prepares the textures. Usage: shot_soft out.ppm steps seed ["place hour" [segment]]
 * In the environment: CR_OUTFIT=n Hinata's clothes, CR_CAR=n, CR_MODEL="mesh angle height" one model alone, CR_WARDROBE="coins car outfit steps"
 * the wardrobe, CR_CLOTHES=n she owns the first n outfits, CR_ALBUM="cards card big seconds [saved]" the album with so many cards, CR_REVEAL=1|2 there the show of a card just won, CR_RECORD="score old seconds wrenches" the best
 * score is beaten, CR_INTRO="load t since clock [road]" the opening and the title of the console (see Intro in menu.h), CR_LOW=1 only the lower screen, large.
 * CR_RADIO="popup|station|line|title": seconds left of the radio on the top screen; the title needs CR_FONT=file.bcfnt, see font_soft.h.
 * segment: how far into the leg of the road (0 to LEG_LEN) the car is put after the bot has driven `steps`. */
#include "../src/core/view.h"
#include "../src/core/stamps.h"
#include "../src/gen/cards.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font_soft.h"
#include "../src/platform/n3ds/words.h"
#define W 1280
#define H 720
#define SS 2
#define PW (W * SS)
#define PH (H * SS)
typedef struct { int w, h; u8 *px[10]; int n; } Tex;
#define TEX_WORDS TEX_COUNT
static Tex tex[TEX_COUNT + 1];
static float zb[PH][PW], fb[PH][PW][3];
static RenderList rl;
static Vtx dyn[MAX_DYN], *mv[M_COUNT];
static Game g;

static const char *const PLACE_FILE[] = { "tokyo", "country", "fuji", "town", "hokkaido", "osaka", "sea", "ito", "kyoto", PLACE_FILES };
static void load(int id, const char *name, bool mips) {
    char path[200];
    snprintf(path, sizeof path, "build/tex/%s.raw", name);
    FILE *f = fopen(path, "rb");
    Tex *t = &tex[id];
    if (!f || fread(&t->w, 4, 1, f) != 1 || fread(&t->h, 4, 1, f) != 1) { fprintf(stderr, "no picture %s\n", path); exit(1); }
    size_t n = (size_t)(t->w * t->h * 4);
    t->px[0] = malloc(n);
    if (fread(t->px[0], 1, n, f) != n) exit(1);
    fclose(f);
    t->n = 1;
    for (int l = 1; mips && l < (id == TEX_ROAD ? 9 : 4); l++) {
        int w = t->w >> l, h = t->h >> l;
        t->px[l] = malloc((size_t)(w * h * 4));
        const u8 *s = t->px[l - 1];
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int c = 0; c < 4; c++)
            t->px[l][(y * w + x) * 4 + c] = (u8)((s[(y * 2 * w * 2 + x * 2) * 4 + c] + s[(y * 2 * w * 2 + x * 2 + 1) * 4 + c] + s[((y * 2 + 1) * w * 2 + x * 2) * 4 + c] + s[((y * 2 + 1) * w * 2 + x * 2 + 1) * 4 + c]) / 4);
        t->n = l + 1;
    }
}
static void texel(const Tex *t, int l, float u, float v, bool ru, bool rv, float *o) {
    int w = t->w >> l, h = t->h >> l;
    float x = u * (float)w - .5f, y = v * (float)h - .5f, fx = x - floorf(x), fy = y - floorf(y);
    int x0 = (int)floorf(x), y0 = (int)floorf(y), X[2], Y[2];
    for (int k = 0; k < 2; k++) {
        X[k] = ru ? ((x0 + k) % w + w) % w : x0 + k < 0 ? 0 : x0 + k >= w ? w - 1 : x0 + k;
        Y[k] = rv ? ((y0 + k) % h + h) % h : y0 + k < 0 ? 0 : y0 + k >= h ? h - 1 : y0 + k;
    }
    const u8 *p = t->px[l];
    for (int c = 0; c < 4; c++)
        o[c] = ((float)p[(Y[0] * w + X[0]) * 4 + c] * (1 - fx) * (1 - fy) + (float)p[(Y[0] * w + X[1]) * 4 + c] * fx * (1 - fy) + (float)p[(Y[1] * w + X[0]) * 4 + c] * (1 - fx) * fy + (float)p[(Y[1] * w + X[1]) * 4 + c] * fx * fy) / 255;
}
typedef struct { float p[3], a[9]; } V; /* camera space; colour rgb, fog/alpha, u, v, matcap s, t */
typedef struct { int tex; bool solid, add, cull, sky, hole; } Mode;
static void triangle(const V *in, const Mode *m) {
    V q[4]; int n = 0;
    for (int i = 0; i < 3; i++) {
        const V *a = &in[i], *b = &in[(i + 1) % 3];
        bool ia = a->p[2] > NEAR_Z, ib = b->p[2] > NEAR_Z;
        if (ia) q[n++] = *a;
        if (ia != ib) {
            float t = (NEAR_Z - a->p[2]) / (b->p[2] - a->p[2]);
            for (int k = 0; k < 3; k++) q[n].p[k] = a->p[k] + (b->p[k] - a->p[k]) * t;
            for (int k = 0; k < 8; k++) q[n].a[k] = a->a[k] + (b->a[k] - a->a[k]) * t;
            n++;
        }
    }
    float f = (float)PH / 2 / tanf(FOV_Y / 2), s[4][3];
    for (int i = 0; i < n; i++) { s[i][2] = 1 / q[i].p[2]; s[i][0] = PW / 2 + q[i].p[0] * s[i][2] * f; s[i][1] = PH / 2 - q[i].p[1] * s[i][2] * f; }
    const Tex *t = &tex[m->tex];
    const Tex *cap = &tex[TEX_MATCAP];
    bool ru = m->tex == TEX_SKY + rl.place || m->tex == TEX_ROAD || m->tex == TEX_INTRO, rv = m->tex == TEX_ROAD;
    for (int i = 1; i + 1 < n; i++) {
        const float *A = s[0], *B = s[i], *C = s[i + 1];
        float area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
        if (area == 0 || (m->cull && area > 0)) continue;
        int x0 = (int)fmaxf(0, floorf(fminf(A[0], fminf(B[0], C[0])))), x1 = (int)fminf(PW - 1, ceilf(fmaxf(A[0], fmaxf(B[0], C[0]))));
        int y0 = (int)fmaxf(0, floorf(fminf(A[1], fminf(B[1], C[1])))), y1 = (int)fminf(PH - 1, ceilf(fmaxf(A[1], fmaxf(B[1], C[1]))));
        const V *P[3] = { &q[0], &q[i], &q[i + 1] };
        const float *S[3] = { A, B, C };
        float dx[3] = { (B[1] - C[1]) / area, (C[1] - A[1]) / area, (A[1] - B[1]) / area }, dy[3] = { (C[0] - B[0]) / area, (A[0] - C[0]) / area, (B[0] - A[0]) / area };
        float zx = 0, zy = 0, ux = 0, uy = 0, vx = 0, vy = 0;
        for (int k = 0; k < 3; k++) { float z = S[k][2]; zx += dx[k] * z; zy += dy[k] * z; ux += dx[k] * z * P[k]->a[4]; uy += dy[k] * z * P[k]->a[4]; vx += dx[k] * z * P[k]->a[5]; vy += dy[k] * z * P[k]->a[5]; }
#pragma omp parallel for schedule(static) if ((y1 - y0) * (x1 - x0) > 20000)
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float X = (float)x + .5f, Y = (float)y + .5f, w[3];
            w[0] = ((B[0] - X) * (C[1] - Y) - (B[1] - Y) * (C[0] - X)) / area; w[1] = ((C[0] - X) * (A[1] - Y) - (C[1] - Y) * (A[0] - X)) / area; w[2] = 1 - w[0] - w[1];
            if (w[0] < 0 || w[1] < 0 || w[2] < 0) continue;
            float z = w[0] * A[2] + w[1] * B[2] + w[2] * C[2];
            if (z < zb[y][x] * .999999f) continue;
            float a[8];
            for (int k = 0; k < 8; k++) a[k] = (w[0] * A[2] * P[0]->a[k] + w[1] * B[2] * P[1]->a[k] + w[2] * C[2] * P[2]->a[k]) / z;
            float gx[2] = { (ux - a[4] * zx) / z * (float)t->w, (vx - a[5] * zx) / z * (float)t->h }, gy[2] = { (uy - a[4] * zy) / z * (float)t->w, (vy - a[5] * zy) / z * (float)t->h };
            float lx = hypotf(gx[0], gx[1]), ly = hypotf(gy[0], gy[1]), hi = fmaxf(lx, ly), lo = fmaxf(fminf(lx, ly), .5f);
            int taps = hi > lo * 1.5f && hi > 1 ? (int)fminf(8, ceilf(hi / fmaxf(lo, 1))) : 1;
            int lod = (int)floorf(log2f(fmaxf(hi / (float)taps, 1)) + .5f);
            if (lod >= t->n) lod = t->n - 1;
            const float *gg = lx > ly ? gx : gy;
            float c[4] = { 0 }, e[4];
            for (int k = 0; k < taps; k++) {
                float o = ((float)k + .5f) / (float)taps - .5f;
                texel(t, lod, a[4] + gg[0] * o / (float)t->w, a[5] + gg[1] * o / (float)t->h, ru, rv, e);
                for (int j = 0; j < 4; j++) c[j] += e[j] / (float)taps;
            }
            if (m->hole) { zb[y][x] = z; continue; } /* only the depth */
            float *d = fb[y][x];
            if (m->solid) {
                if (c[3] < .5f) continue;
                texel(cap, 0, a[6], a[7], false, false, e);
                float fog = fminf(fmaxf(a[3], 0), 1);
                const float F[3] = { rl.fog.r / 255.f, rl.fog.g / 255.f, rl.fog.b / 255.f };
                for (int k = 0; k < 3; k++) d[k] = fminf(c[k] * a[k] * e[k] * 2 + e[3], 1) * (1 - fog) + F[k] * fog;
                zb[y][x] = z;
            } else {
                float al = c[3] * a[3];
                for (int k = 0; k < 3; k++) d[k] = m->add ? fminf(1, d[k] + c[k] * a[k] * al) : d[k] * (1 - al) + c[k] * a[k] * al;
            }
        }
    }
}
static float eye; /* the distance from the middle to an eye of the console, less than 0: the left one */
static void camera(const float *p, float *o) { for (int r = 0; r < 3; r++) o[r] = rl.view.m[r][0] * p[0] + rl.view.m[r][1] * p[1] + rl.view.m[r][2] * p[2] + rl.view.m[r][3]; o[0] -= eye * (0.868f - o[2] / rl.focus); } /* as Mtx_PerspStereo of citro3d */
static float fog_at(float z) { return fminf(fmaxf((z - rl.fog_near) / (rl.fog_far - rl.fog_near), 0), 1); }
static void draw_layer(int l) {
    Mode m = { l == L_SKY ? TEX_SKY + rl.place : l == L_ROAD ? TEX_ROAD : rl.card && l != L_WORLD ? l == L_PLACE ? TEX_CARD : l == L_SMOKE ? TEX_FRONT : TEX_ATLAS : l == L_PLACE ? TEX_PLACE + rl.place : TEX_ATLAS, l <= L_WORLD, l == L_BEAM || l == L_GLOW, false, l == L_SKY && !rl.card, rl.card && l == L_SKY };
    for (int i = 0; i + 2 < rl.n[l]; i += 3) {
        V t[3];
        for (int k = 0; k < 3; k++) {
            const Vtx *v = &dyn[LAYER_AT[l] + i + k];
            camera(&v->x, t[k].p);
            float *a = t[k].a;
            a[0] = v->r / 255.f; a[1] = v->g / 255.f; a[2] = v->b / 255.f; a[4] = v->u / 2048.f; a[5] = v->v / 2048.f;
            a[3] = m.solid ? l == L_SKY ? 0 : fog_at(t[k].p[2]) : v->a / 255.f;
            a[6] = v->nw * .25f + .125f; a[7] = .5f;
        }
        triangle(t, &m);
    }
}
static void draw_item(const Item *it) {
    const Mesh *me = view_mesh(it->mesh);
    const Vtx *vs = mv[it->mesh];
    const float N = .47f / 4 / 127, Q = .47f / 127;
    Mode m = { view_page(me), true, false, true, false, false };
    for (int i = 0; i < me->ni + (it->outline > 0 ? me->no : 0); i += 3) {
        bool ink = i >= me->ni;
        V t[3];
        for (int k = 0; k < 3; k++) {
            const Vtx *v = &vs[me->i[i + k]];
            float w = ink ? it->outline * v->nw / (127 * 62.f) : 0, p[3] = { v->x + v->nx * w, v->y + v->ny * w, v->z + v->nz * w }, o[3], *a = t[k].a;
            for (int r = 0; r < 3; r++) o[r] = it->m.m[r][0] * p[0] + it->m.m[r][1] * p[1] + it->m.m[r][2] * p[2] + it->m.m[r][3];
            camera(o, t[k].p);
            bool unlit = v->nw >= 3;
            a[0] = v->r / 255.f * (unlit ? 1 : it->light[0]); a[1] = v->g / 255.f * (unlit ? 1 : it->light[1]); a[2] = v->b / 255.f * (unlit ? 1 : it->light[2]);
            a[3] = fog_at(t[k].p[2]); a[4] = v->u / 2048.f; a[5] = v->v / 2048.f;
            a[6] = ink ? .875f : (it->nx[0] * v->nx + it->nx[1] * v->ny + it->nx[2] * v->nz) * N + v->nw * .25f + .125f;
            a[7] = ink ? .5f : .5f - (it->ny[0] * v->nx + it->ny[1] * v->ny + it->ny[2] * v->nz) * Q;
        }
        triangle(t, &m);
    }
}
static void draw_shots(void) { /* the pieces in front of the camera */
    memset(zb, 0, sizeof zb);
    const Mat34 kept = rl.view;
    rl.view = (Mat34){ { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
    for (int i = 0; i < rl.n_shot; i++) for (int j = 0; j < rl.shot[i].n; j += 3) {
        Mode m = { rl.shot[i].tex, false, rl.shot[i].add, false, false, false };
        V t[3];
        for (int k = 0; k < 3; k++) {
            const Vtx *v = &dyn[rl.shot[i].from + j + k];
            camera(&v->x, t[k].p);
            float *a = t[k].a;
            a[0] = v->r / 255.f; a[1] = v->g / 255.f; a[2] = v->b / 255.f; a[3] = v->a / 255.f; a[4] = v->u / 2048.f; a[5] = v->v / 2048.f; a[6] = a[7] = 0;
        }
        triangle(t, &m);
    }
    rl.view = kept;
}
static void rects_of(int picture, const Rect *r, int n, float ox, float oy, float k) {
    const Tex *t = &tex[picture];
    for (int i = 0; i < n; i++, r++) {
        float x0 = (ox + r->x * k) * SS, y0 = (oy + r->y * k) * SS, x1 = x0 + r->w * k * SS, y1 = y0 + r->h * k * SS;
        for (int y = (int)fmaxf(0, ceilf(y0 - .5f)); y < PH && (float)y + .5f < y1; y++) for (int x = (int)fmaxf(0, ceilf(x0 - .5f)); x < PW && (float)x + .5f < x1; x++) {
            float c[4], u = ((float)x + .5f - x0) / (x1 - x0), v = ((float)y + .5f - y0) / (y1 - y0);
            texel(t, 0, (r->u0 + (r->u1 - r->u0) * u) / 2048, (r->v0 + (r->v1 - r->v0) * v) / 2048, false, false, c);
            float al = c[3] * r->a / 255.f, k3[3] = { r->r / 255.f, r->g / 255.f, r->b / 255.f };
            for (int j = 0; j < 3; j++) fb[y][x][j] = fb[y][x][j] * (1 - al) + c[j] * k3[j] * al;
        }
    }
}
static void words(const Rect *r, float ox, float oy, float k) { if (r->a) rects_of(TEX_WORDS, r, 1, ox, oy, k); }
static void radio(const char *what) {
    float show = 0;
    sscanf(what, "%f|%39[^|]|%95[^|]|%255[^\n]", &show, view_radio.station, view_radio.line, view_radio.title);
    view_radio.popup = show;
    CFNT_s *font = view_radio.title[0] && getenv("CR_FONT") ? font_open(getenv("CR_FONT")) : NULL;
    static u8 in[WORDS_W * WORDS_H], px[WORDS_W * WORDS_H * 4];
    if (font) view_words = words_paint(font, view_radio.title, in);
    for (int y = 0; y < WORDS_H; y++) for (int x = 0; x < WORDS_W; x++) {
        const int i = ((y & ~7) * WORDS_W + (x & ~7) * 8) + ((x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3);
        u8 *o = px + (y * WORDS_W + x) * 4;
        o[0] = o[1] = o[2] = (u8)((in[i] >> 4) * 17); o[3] = (u8)((in[i] & 15) * 17);
    }
    tex[TEX_WORDS] = (Tex){ WORDS_W, WORDS_H, { px }, 1 };
}
static void rects(const Rect *r, int n, float ox, float oy, float k) { rects_of(TEX_UI, r, n, ox, oy, k); }
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    int steps = atoi(argv[2]);
    u32 seed = (u32)atoi(argv[3]);
    if (argc > 4) sscanf(argv[4], "%d %d", &route_place, &route_time);
    if (getenv("CR_PASSAGE")) route_passage = atoi(getenv("CR_PASSAGE"));
    if (getenv("CR_AIR")) route_air_only = atoi(getenv("CR_AIR")); /* 0 plain, 1 thunder, 2 mist */
    view_detail = 3;
    garage_load("build/none", 0);
    for (int i = 0; i < M_COUNT; i++) { mv[i] = malloc(sizeof(Vtx) * (size_t)view_mesh(i)->nv); view_mesh_vertices(i, mv[i]); }
    rl.dyn = dyn;
    game_init(&g, seed, 12345);
    game_start(&g, seed, false);
    if (getenv("CR_TIME")) { g.time = (float)atof(getenv("CR_TIME")); g.speed = game_speed(g.time); g.next_row = 2 * g.speed; } /* as after so many seconds of driving */
    for (int i = 0; i < steps; i++) { Input in = { 0 }; bot_drive(&g, &in); game_step(&g, &in); }
    if (getenv("CR_CLOTHES")) garage.clothes = (1u << atoi(getenv("CR_CLOTHES"))) - 1;
    if (getenv("CR_OUTFIT")) garage.outfit = garage.tried = atoi(getenv("CR_OUTFIT")) % OUTFIT_COUNT;
    if (getenv("CR_CAR")) g.car = garage.car = atoi(getenv("CR_CAR")) % CAR_COUNT;
    if (argc > 5) { /* moves the car along its leg; the road itself has no memory of where it starts */
        int seg = (int)floorf(g.dist / SEG_LEN), want = seg - route_at(seg) + atoi(argv[5]);
        while (want < seg) want += LEG_LEN;
        while (g.dist < (float)want * SEG_LEN) { Input in = { 0 }; bot_drive(&g, &in); g.invuln = 1; game_step(&g, &in); if (g.state != ST_PLAY) { fprintf(stderr, "crashed on the way\n"); return 1; } }
        g.invuln = 0;
    }
    if (getenv("CR_SHOW")) { /* "KIND SECONDS": a meeting of shows.h (1 rival, 2 boss, 3 gang), so long after it begins (the rival) or is met; below 0: metres before */
        int k = 0; float t = 0, met = 0;
        sscanf(getenv("CR_SHOW"), "%d %f", &k, &t);
        g.exit.next = g.next_works = g.next_toll = g.show.next = 1e9f;
        for (int i = 0; i < 4000; i++) { Input in = { 0 }; bot_drive(&g, &in); g.invuln = 1; g.police = 0; game_step(&g, &in); if (!g.show.kind && g.exit.state == EX_NONE) { g.show.next = 0; g.show.force = (u8)k; } if (g.show.kind == k) break; }
        for (int i = 0; i < 20000 && (t < 0 ? g.show.from - g.t > -t : met < t); i++) {
            Input in = { 0 };
            bot_drive(&g, &in); g.invuln = 1; g.police = 0;
            if (k == 2 && getenv("CR_CLIMB") && g.show.from - g.t < 32) for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && g.ob[j].kind >= K_BOSS_BOX) { /* up the ramp, on lane -1 or 1 of the roof */
                in.steer = fmaxf(-1, fminf(1, (lane_x(lane_at(g.ob[j].x + 1.7f * (float)atoi(getenv("CR_CLIMB")))) - g.x) * 0.6f)); if (g.ob[j].kind == K_BOSS_RAMP || g.ob[j].kind == K_BOSS_BOX) break;
            }
            game_step(&g, &in);
            if (g.state != ST_PLAY) { fprintf(stderr, "crashed on the way\n"); for (int j = 0; j < MAX_OB; j++) if (g.ob[j].type && fabsf(g.ob[j].s - g.t) < 25) fprintf(stderr, "kind %d s %.1f x %.1f (car x %.1f y %.1f)\n", g.ob[j].kind, g.ob[j].s - g.t, g.ob[j].x, g.x, g.y); return 1; }
            if (k == 1 || g.t > g.show.from) met += 1.0f / 60;
        }
        g.invuln = 0;
        if (getenv("CR_GAP")) { /* the rival, posed there on a road without traffic nearby */
            float left = g.show.left; /* "gap x [seconds left]"; below 0: since the end. CR_TIP=n: that advice (DuelTip) */
            sscanf(getenv("CR_GAP"), "%f %f %f", &g.show.gap, &g.show.x, &left); g.show.left = left + 1; g.show.y = g.popup = g.turbo = g.show.say_time = 0;
            for (int i = 0; i < MAX_OB; i++) if (fabsf(g.ob[i].s - g.t) < 70) g.ob[i].type = OB_NONE;
            for (int i = 0; i < 60; i++) { Input in = { 0 }; in.steer = fmaxf(-1, fminf(1, -1.8f - g.x)); g.invuln = 1; float gap = g.show.gap, x = g.show.x; game_step(&g, &in); g.show.gap = gap; g.show.x = x; g.show.vx = 0; }
            g.invuln = 0;
            if (getenv("CR_TIP")) { g.show.tip = (u8)atoi(getenv("CR_TIP")); g.show.tip_time = 2; }
        }
        fprintf(stderr, "show %d, gap %.1f, place %d, height %.1f\n", g.show.kind, g.show.gap, g.show.place, g.y);
    }
    if (getenv("CR_BANK")) { /* the coin rain, after so many seconds */
        g.bank = BANK_TIME; g.bank_lane = lane_at(g.x) < LANES / 2 ? lane_at(g.x) + 1 : lane_at(g.x) - 1; g.bank_x = lane_x(g.bank_lane); g.popup = 1.4f; g.popup_type = PW_BANK;
        for (int i = 0; i < (int)(atof(getenv("CR_BANK")) * 60); i++) { Input in = { 0 }; bot_drive(&g, &in); g.life = 1; game_step(&g, &in); }
        g.life = 0;
    }
    if (getenv("CR_STREAK")) { /* "combo fever best": whole lines in a row, seconds of fever driven, metres to the panel of the best score (0 = none) */
        int combo = 0, best = 0; float fever = 0; sscanf(getenv("CR_STREAK"), "%d%*[ ,]%f%*[ ,]%d", &combo, &fever, &best);
        if (fever > 0) { g.fever = FEVER_TIME; g.fever_row = 0; g.popup = 1.4f; g.popup_type = PW_FEVER; }
        for (int i = 0; i < (int)(fever * 60); i++) { Input in = { 0 }; bot_drive(&g, &in); g.life = 1; game_step(&g, &in); }
        if (fever > 0) g.life = 0;
        g.combo = combo; if (combo) { g.combo_show = 1; g.combo_paid = game_combo_pay(combo); } else if (fever <= 0 && !best) g.combo_lost = 1;
        if (best) { g.mark = (int)g.points + best * 2; g.mark_at = g.dist + (float)best; } else g.mark = 0;
    }
    if (getenv("CR_FTIP")) { /* "advice coins": what is said about the fever (FeverTip) */
        int tip = 0; sscanf(getenv("CR_FTIP"), "%d %d", &tip, &g.fever_won);
        g.fever_tip = (u8)tip; g.fever_tip_time = 2; g.popup = 0;
    }
    if (getenv("CR_COINS")) { garage.coins = atoi(getenv("CR_COINS")); garage.total = 63500; garage.letters = g.letters = 3; }
    if (getenv("CR_STATE")) { g.state = (State)atoi(getenv("CR_STATE")); garage.shown = garage.car; } /* 2 the pause, 4 the garage */
    if (getenv("CR_STREET")) { /* "toll METRES", "block METRES", "ram RAM_", "turn METRES", "brake METRES", "crash OB_ K_ SECONDS": see street.h and crash.h */
        char what[16] = ""; float v[3] = { 0 };
        sscanf(getenv("CR_STREET"), "%15s %f %f %f", what, v, v + 1, v + 2);
        bool found = false;
        if (!strcmp(what, "crash")) {
            memset(g.ob, 0, sizeof g.ob); memset(g.coin, 0, sizeof g.coin); memset(g.site, 0, sizeof g.site); memset(g.power, 0, sizeof g.power);
            g.next_row = g.t + 300; g.x = lane_x(1); g.y = g.vx = g.vy = 0; g.grounded = true; g.exit.next = 1e9f; g.turbo = 0; g.life = 0; g.police = 0;
            g.ob[0] = (Obstacle){ .type = (u8)v[0], .kind = (u8)v[1], .s = g.t + 25, .x = lane_x(1), .from_x = v[1] == K_BOSO ? lane_x(1) : 0, .planned = true };
            g.ob[1] = (Obstacle){ .type = OB_TRUCK, .s = g.t + 50, .x = lane_x(3), .planned = true };
            Input in = { 0 };
            if (v[0] == OB_RAMP) g.ob[0].s = g.t; /* taken from the side */
            for (int i = 0; i < 300 && g.state == ST_PLAY; i++) { if (v[0] == OB_RAMP) g.x = lane_x(1) + 0.7f; else g.x = lane_x(1); game_step(&g, &in); }
            for (int i = 0; i < (int)(v[2] * 60); i++) game_step(&g, &in);
            found = g.state == ST_DEAD;
        } else for (int i = 0; i < 60 * 400 && !found; i++) {
            Input in; bot_drive(&g, &in); g.invuln = 1; if (!strcmp(what, "turn") || !strcmp(what, "brake")) { g.life = 1; g.police = 0; }
            if (!strcmp(what, "toll")) g.police = 0;
            if (!strcmp(what, "block")) { g.next_toll = g.next_works = g.time + 20; if (!g.block) { g.block = 1; g.chase = 2; } g.police = g.chase_len = 12; g.police_near = 1; }
            if (!strcmp(what, "ram")) { g.next_toll = g.next_works = g.time + 20; if (g.police < 2) { g.chase = 2; g.police = g.chase_len = 12; g.block = 0; g.ram_t = 0; } g.police_near = 1; }
            game_step(&g, &in);
            if (g.state != ST_PLAY) { fprintf(stderr, "crashed on the way\n"); return 1; }
            for (int k = 0; k < MAX_SITE; k++) found |= g.site[k].on && g.site[k].what == (!strcmp(what, "toll") ? SITE_TOLL : !strcmp(what, "block") ? SITE_BLOCK : 99) && g.site[k].s - g.t < v[0];
            if (!strcmp(what, "ram")) found = g.ram == (int)v[0] && (v[1] <= 0 || g.ram_t < v[1]);
            for (int k = 0; k < MAX_OB; k++) {
                const Obstacle *o = &g.ob[k]; float d = o->s - g.t;
                if (!o->type || d > v[0] || d < v[0] * 0.6f) continue;
                if (!strcmp(what, "turn")) found |= obstacle_signal(o, g.time) && g.time > o->turn_at + 0.2f && fmodf(g.time * 1.7f + 0.2f, 1) < 0.5f;
                if (!strcmp(what, "brake")) found |= o->brake_at > 0 && g.time > o->brake_at && g.time < o->brake_at + 1;
            }
        }
        g.invuln = 0;
        if (!found) { fprintf(stderr, "never seen: %s\n", what); return 1; }
    }
    if (getenv("CR_EXIT")) { /* "METRES [MPS]": beside an exit that is taken: metres from where it leaves, or from where it is over if it begins with e; its speed */
        const char *at = getenv("CR_EXIT");
        bool past = *at == 'e';
        float m = 0, mps = 0, to = -1e9f;
        sscanf(at + past, "%f %f", &m, &mps);
        g.exit.next = 0;
        int offer[2] = { 0, 3 }; /* CR_REST="LEFT RIGHT": a rest area with these two gates (RestId), and METRES counted from them. CR_GOT: what the last one gave */
        bool rest = getenv("CR_REST") != NULL;
        if (rest) sscanf(getenv("CR_REST"), "%d %d", offer, offer + 1);
        g.next_rest = rest ? 0 : 1e9f;
        while (to < m) {
            Input in = { 0 }; bool jump;
            float x = lane_x(1);
            bot_drive(&g, &in);
            if (g.exit.state != EX_NONE && !getenv("CR_STAY") && !exit_bot(&g, &x, &jump) && (float)g.exit.from * SEG_LEN - g.dist < (float)g.exit.lane * SEG_LEN * 0.75f) x = -EXIT_GAP;
            if (g.exit.state == EX_AHEAD && (float)g.exit.from * SEG_LEN - g.dist < (float)g.exit.lane * SEG_LEN) { in.steer = (x - g.x) * 0.6f; if (in.steer < -1) in.steer = -1; }
            if (mps > 0) g.speed_mul = mps / g.speed;
            g.invuln = 1; g.police = 0;
            if (getenv("CR_STAY")) { for (int i = 0; i < MAX_OB; i++) g.ob[i].type = OB_NONE; } /* whoever stays on the highway drives past it alone */
            game_step(&g, &in);
            if (g.state != ST_PLAY) { fprintf(stderr, "crashed on the way\n"); return 1; }
            if (rest && g.exit.state == EX_AHEAD) { g.exit.offer[0] = (u8)offer[0]; g.exit.offer[1] = (u8)offer[1]; }
            if (rest && g.exit.state != EX_NONE && !past) to = g.dist - (float)(g.exit.from + g.exit.gate) * SEG_LEN;
            else if (g.exit.state != EX_NONE) to = g.dist - (float)(past ? exit_end(&g.exit) : g.exit.from) * SEG_LEN;
        }
        g.invuln = 0;
    }
    int a[4]; float at[2];
    if (getenv("CR_GOT")) { int k = atoi(getenv("CR_GOT")); if (k & 1) g.coffee = true; if (k & 2) g.ramen = 42; if (k & 4) g.fuel = true; if (k & 8) g.cat = 50; if (k & 16) g.magnet = 9; if (k & 32) g.turbo = 4; g.next_rest = g.time + 200; }
    if (getenv("CR_WARDROBE") && sscanf(getenv("CR_WARDROBE"), "%d %d %d %d", a, a + 1, a + 2, a + 3) == 4) {
        Input none = { 0 };
        garage.coins = a[0]; g.state = ST_TITLE;
        garage_open(&g); garage.shown = a[1] % CAR_COUNT;
        garage_act(&g, GA_SWAP); garage_act(&g, GA_OUTFIT + a[2]);
        for (int i = 0; i < a[3]; i++) game_step(&g, &none);
    }
    if (g.state == ST_DEAD && g.end == END_NONE) { g.end = END_CRASH; g.hit_type = OB_TRUCK; g.state_time = 1.5f; g.score = 41250; garage_bank(&g); }
    if (getenv("CR_ALBUM")) {
        static const char *const FILE_OF[] = {
#define CARD(n) #n,
            CARD_FILES(CARD)
        };
        int n = 0, c = 0, big = 0, saved = -1; float t = 3; sscanf(getenv("CR_ALBUM"), "%d %d %d %f %d", &n, &c, &big, &t, &saved);
        g.state = ST_TITLE; garage_open(&g); garage_act(&g, GA_SWAP); garage_act(&g, GA_ALBUM);
        if (getenv("CR_REVEAL")) { garage.reveal = atoi(getenv("CR_REVEAL")); garage.turned = t >= garage_reveal_turn(); }
        garage.clothes = (1u << n) - 1; garage.card = c; garage.album_big = big; garage.card_at = 0; g.state_time = t; if (saved >= 0) garage_card_saved(&g, saved);
        char card[40]; snprintf(card, sizeof card, "card_%s", FILE_OF[view_card(&g) - 1]); load(TEX_CARD, card, true); snprintf(card, sizeof card, "front_%s", FILE_OF[view_card(&g) - 1]); load(TEX_FRONT, card, true); load(TEX_SMALL, "cards", false);
        view_card_loaded = view_card(&g);
    }
    if (getenv("CR_RECORD")) { /* seconds: since the result shows; wrenches -1: nothing to repair with */
        int score = 0, old = 0, n = 0; float t = 2; sscanf(getenv("CR_RECORD"), "%d %d %f %d", &score, &old, &t, &n);
        if (g.end == END_NONE) { g.end = END_CRASH; g.hit_type = OB_TRUCK; }
        g.state = ST_DEAD; g.score = g.best = score; g.mark = old; g.new_best = true; g.state_time = result_at(&g) + t;
        garage.wrenches = n < 0 ? 0 : n; garage.coins = n < 0 ? 0 : 4210; g.can_repair = n >= 0;
        load(TEX_CARD, "record_face", true); view_card_loaded = view_card(&g);
    }
    if (getenv("CR_INTRO")) {
        int road = 0;
        sscanf(getenv("CR_INTRO"), "%f %f %f %f %d", &intro.load, &intro.t, &intro.since, &intro.clock, &road);
        intro.on = intro.wide = true; intro.road = road; g.state = ST_TITLE; garage.coins = 6876;
#ifdef CR_DEV
        load(TEX_INTRO, "intro_fx_dev", false); garage.coins = COINS_DEV; garage.wrenches = WRENCHES_DEV;
#else
        load(TEX_INTRO, "intro_fx", false);
#endif
        load(TEX_INTRO_WIDE, "intro_wide", false); load(TEX_INTRO_WIDE_TOP, "intro_wide_top", false); load(TEX_INTRO_NEAR, "intro_near", false); load(TEX_INTRO_NEAR_TOP, "intro_near_top", false);
    }
    if (getenv("CR_CAR")) garage.shown = atoi(getenv("CR_CAR"));
    if (getenv("CR_OWN")) { garage.car = g.car = atoi(getenv("CR_OWN")); garage.owned |= 1u << garage.car; }
    garage.compare = getenv("CR_COMPARE") != NULL;
    if (getenv("CR_LIVERY")) garage.livery[garage.shown] = (u8)atoi(getenv("CR_LIVERY"));
    if (getenv("CR_FIT") && sscanf(getenv("CR_FIT"), "%d %d %d %d", a, a + 1, a + 2, a + 3) == 4) { /* rims, wing, neon and charm on board */
        int c = g.state == ST_GARAGE ? garage.shown : g.car;
        for (int k = 0; k < PART_CHARM; k++) garage.fit[c][k] = (u8)a[k];
        g.charm = garage.charm = (u8)a[3];
    }
    if (getenv("CR_CARS")) garage.owned |= (1u << atoi(getenv("CR_CARS"))) - 1; /* the first n cars: the garage grows with them */
    if (getenv("CR_TUNING")) { /* "row number": the page that sells parts */
        int row = 0, n = 0; sscanf(getenv("CR_TUNING"), "%d %d", &row, &n);
        garage.car = g.car = garage.shown; garage.owned |= 1u << garage.car;
        garage_act(&g, GA_SWAP); garage_act(&g, GA_SWAP); garage_act(&g, GA_SWAP);
        garage_act(&g, GA_PART + 3 * row); for (int i = garage.trying[row]; i != n; i = (i + 1) % part_count(row)) garage_act(&g, GA_RIGHT);
    }
    if (getenv("CR_PAGE")) { int p = atoi(getenv("CR_PAGE")); garage.wardrobe = p == 1; garage.tools = p == 2; menu.sure = p == 3; menu.row = p == 3 ? PR_QUIT : 0; g.hold = p == 4 ? 1 : 0; if (p == 5) { g.turbo = 4; g.life = 1; } if (p == 6) { g.stomp = 140; g.stomp_time = 0.7f; } }
#ifdef CR_TURBO_KEY
    if (getenv("CR_STOCK")) { /* a turbo in reserve; 2: picked up for the first time, 3: while another one runs */
        int k = atoi(getenv("CR_STOCK"));
        g.stock = true; g.stock_at = g.time - 2; garage.turbo_known = k != 2; g.popup = 0;
        if (k == 3) { g.turbo = 4; g.life = 1; g.boost = TURBO_SPEED; }
    }
#endif
    if (getenv("CR_STAMPS")) { /* "count [page [place]]": so many stamps; page 1: the book, 2: one has just been given */
        int n = 0, p = 0, at = 0; sscanf(getenv("CR_STAMPS"), "%d %d %d", &n, &p, &at);
        for (int i = 0; i < n; i++) stamps_give(i * 7 % PL_COUNT);
        if (p == 1) { menu.page = MP_STAMPS; menu.row = at; }
        if (p == 2) { stamps_give(at); g.travel.stamp = at; g.travel.stamp_at = g.time - 1; }
    }
    if (getenv("CR_FEAT")) sscanf(getenv("CR_FEAT"), "%d %d %d", &garage_test_feat[1], &garage_test_feat[2], &garage_test_feat[3]);
    if (getenv("CR_GACHA")) { /* "capsules coins prizes [seconds prize]": the capsule machine; seconds since a capsule was opened */
        int n = 0, c = 0, p = 0, k = 0; float t = -1;
        sscanf(getenv("CR_GACHA"), "%d %d %d %f %d", &n, &c, &p, &t, &k);
        garage.capsules = n; garage.capsules_won = n; garage.capsule_coins = c; for (int i = 0; i < garage_prize_count(); i++) if (p >> i & 1) garage_prize_give(i);
        garage.gacha = g.state == ST_GARAGE;
        if (t >= 0) { garage.opened = true; garage.opened_at = g.state_time - t; garage.prize = k; if (k >= 0) garage_prize_give(k); }
    }
    if (getenv("CR_DAILY")) { /* "day done [page]": the challenge of that day, how far it is; page 1: its own page, 2: just reached */
        int day = 0, n = 0, p = 0; sscanf(getenv("CR_DAILY"), "%d %d %d", &day, &n, &p);
        daily_reset(); daily.day = day; daily.kept = n; menu.page = p == 1 ? MP_DAILY : MP_NONE;
        daily.given = n >= daily_challenge(day).goal && p != 2; daily.reached = p == 2; daily.reached_at = g.time;
    }
    if (getenv("CR_CAREER")) { /* "stars rank done page news": page 1 the missions, 2 a mission just finished, 3 a new rank, 4 nearly at the best score */
        int st = 0, rk = 0, n = 0, p = 0;
        sscanf(getenv("CR_CAREER"), "%d %d %d %d", &st, &rk, &n, &p);
        career.stars = st; career.rank = rk; career.done = n;
        career.m[0] = (Mission){ MK_JUMP, 0, 0, 3, 3, 0 }; career.m[1] = (Mission){ MK_CLEAN, 1, 0, 2300, 2300, 0 }; career.m[2] = (Mission){ MK_REACH, 2, PL_KYOTO, 0, 0, 0 };
        route_wish_place = PL_KYOTO; route_wish_leg = 3; career.way = 3900;
        if (p == 1) menu.page = MP_MISSIONS;
        if (p == 2 || p == 3) { career.news[0] = (CareerNews){ p == 3, { MK_RAMPS, 0, 0, 0, 0, 0 }, rk }; career.n_news = 1; }
        if (p == 4) g.best = g.score + 1200;
        if (p == 5) { career.run_done = 2; career.run_coins = 300; career.run_rank = rk; }
    }
    if (getenv("CR_DAY")) daily.day = atoi(getenv("CR_DAY")); /* 20260401: the season */
    if (getenv("CR_CLOCK")) g.time = (float)atof(getenv("CR_CLOCK")); /* for lightning and fireworks */
    if (getenv("CR_BOOST")) g.boost = (float)atof(getenv("CR_BOOST"));
    for (int i = M_CAR; i <= M_CAR_LAST; i++) view_mesh_vertices(i, mv[i]); /* with the paint and the wing chosen above */
    if (getenv("CR_RADIO")) radio(getenv("CR_RADIO"));
    if (getenv("CR_SLIDE")) view_radio.title_t = (float)atof(getenv("CR_SLIDE")); /* seconds since the title shows: a long one moves */
    const bool console = getenv("CR_CONSOLE") != NULL; /* the two screens of the 3DS side by side */
    if (getenv("CR_MODEL") && sscanf(getenv("CR_MODEL"), "%d %f %f", a, at, at + 1) == 3) { view_build(&g, &rl, "ENTER"); view_model(&rl, a[0], at[0], at[1]); } /* the first call sets the lens */
    else view_build(&g, &rl, console ? "START" : "ENTER");
    load(TEX_ATLAS, "atlas", true); load(TEX_ROAD, "road", true); load(TEX_MATCAP, "matcap", false); load(TEX_CARS, "cars", true); load(TEX_CARS2, "cars2", true); load(TEX_UI, "ui", false);
    char name[64];
    for (int i = 0; i <= rl.n_item; i++) { /* a place may use the models of another */
        int p = i < rl.n_item ? view_page(view_mesh(rl.item[i].mesh)) - TEX_PLACE : rl.place;
        if (p < 1 || p >= PL_COUNT || tex[TEX_PLACE + p].w) continue;
        snprintf(name, sizeof name, "place_%s", PLACE_FILE[p]); load(TEX_PLACE + p, name, true);
    }
    snprintf(name, sizeof name, "sky_%s", PLACE_FILE[rl.place]); load(TEX_SKY + rl.place, name, false);
    for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) { fb[y][x][0] = rl.clear.r / 255.f; fb[y][x][1] = rl.clear.g / 255.f; fb[y][x][2] = rl.clear.b / 255.f; }
    if (getenv("CR_EYE")) eye = (float)atof(getenv("CR_EYE")) * 0.55f / 2 * rl.deep * rl.focus / FOCUS; /* -1 or 1: as that eye sees it with the 3D slider at its end */
    if (rl.card) for (int k = 0; k < CARD_LAYERS; k++) draw_layer(CARD_ORDER[k]);
    else {
    for (int l = L_SKY; l <= L_BEAM; l++) draw_layer(l);
    for (int i = 0; i < rl.n_item; i++) draw_item(&rl.item[i]);
    draw_layer(L_SMOKE); draw_layer(L_GLOW);
    }
    draw_shots();
    eye = 0;
    if (!getenv("CR_NOHUD")) {
        float k = 3, q = H * .27f / BOT_H, pad = H * .02f;
        if (getenv("CR_LOW")) { q = (float)H / BOT_H; pad = 0; } else
        { rects(rl.top, rl.n_top, (W - TOP_W * k) / 2, 0, k); words(&rl.words_top, (W - TOP_W * k) / 2, 0, k); }
        if (!console) { rects(rl.bottom, rl.n_bottom, pad, H - BOT_H * q - pad, q); words(&rl.words_low, pad, H - BOT_H * q - pad, q); rects_of(TEX_SMALL, rl.small, rl.n_small, pad, H - BOT_H * q - pad, q); }
    }
    if (console) { /* top: 760 x 456 on the left; bottom: 460 x 345 on the right */
        static float top[PH][PW][3];
        memcpy(top, fb, sizeof fb); memset(fb, 0, sizeof fb);
        static RenderList home;
        home = rl;
        view_build_low(&g, &rl); /* the car and Hinata behind the title screen's buttons */
        if (rl.n_item) {
            memset(zb, 0, sizeof zb);
            snprintf(name, sizeof name, "sky_%s", PLACE_FILE[rl.place]); load(TEX_SKY + rl.place, name, false);
            for (int l = L_SKY; l <= L_BEAM; l++) draw_layer(l);
            for (int i = 0; i < rl.n_item; i++) draw_item(&rl.item[i]);
            draw_layer(L_SMOKE); draw_layer(L_GLOW);
        }
        rects(home.bottom, home.n_bottom, (W - BOT_W * 3) / 2, 0, 3);
        rects_of(TEX_SMALL, home.small, home.n_small, (W - BOT_W * 3) / 2, 0, 3);
        words(&home.words_low, (W - BOT_W * 3) / 2, 0, 3);
        static float low[PH][PW][3];
        memcpy(low, fb, sizeof fb);
        for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) {
            const int X = x / SS, Y = y / SS, bx = X - 790, by = Y - 135, ty = Y - 100;
            const float *p = NULL;
            if (X < 780 && ty >= 0 && ty < 468) p = top[(int)((float)ty * 720 / 468) * SS + y % SS][40 * SS + (int)((float)X * 1200 / 780) * SS + x % SS];
            else if (bx >= 0 && by >= 0 && bx < 480 && by < 360) p = low[by * 2 * SS + y % SS][(W - BOT_W * 3) / 2 * SS + bx * 2 * SS + x % SS];
            for (int c = 0; c < 3; c++) fb[y][x][c] = p ? p[c] : 0.09f;
        }
    }
    FILE *f = fopen(argv[1], "wb");
    if (!f) return 1;
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 3; c++) {
        float s = 0;
        for (int k = 0; k < SS * SS; k++) s += fb[y * SS + k / SS][x * SS + k % SS][c];
        fputc((int)(s / (SS * SS) * 255 + .5f), f);
    }
    fclose(f);
    printf("%s: place %d, %d items, layers", argv[1], rl.place, rl.n_item);
    for (int l = 0; l < L_COUNT; l++) printf(" %d/%d", rl.n[l], LAYER_AT[l + 1] - LAYER_AT[l]);
    printf("\n");
    return 0;
}
