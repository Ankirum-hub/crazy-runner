/* What one eye of one picture costs the 3DS graphics chip: vertices, triangles, pixels. No emulator reproduces
 * the console's real speed, so this counts the work instead. Usage: build\gpu_cost.exe [details]
 * In the environment: CR_PLACE="place hour" only that one (see places.h), CR_AIR=1 thunder, 2 mist, CR_DAY=20260401 the season, CR_TIME=600 the speed after so many seconds, CR_LIVERY=1 the car wears a livery, CR_CAR and CR_OUTFIT choose the car and Hinata's clothes,
 * CR_TITLE=1 counts the title screen instead of a run, CR_TITLE=2 its bottom screen, which is drawn once in two pictures,
 * CR_TITLE=3 the garage. CR_CARS=n: the first n cars are owned, the garage grows with them; CR_FIT="rims wing neon charm" on the car. */
#include "../src/core/view.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static RenderList rl;
static Vtx dyn[MAX_DYN], *mv[M_COUNT];
static Game g;
static float zb[240][400];
static int wide = 400;
static bool title_low;
typedef struct { double vert, miss, tri, pix, shown, draw; } Cost;
static Cost by_layer[L_COUNT], by_mesh[M_COUNT], by_ink[M_COUNT];

static void project(const Mat34 *m, const float *p, float *o) {
    for (int r = 0; r < 3; r++) o[r] = m->m[r][0] * p[0] + m->m[r][1] * p[1] + m->m[r][2] * p[2] + m->m[r][3];
}
/* one triangle in camera space: cut at the near plane, then count its pixels */
static void raster(float p[3][3], bool cull, bool write, Cost *c) {
    float q[4][3]; int n = 0;
    for (int i = 0; i < 3; i++) {
        const float *a = p[i], *b = p[(i + 1) % 3];
        bool ia = a[2] > NEAR_Z, ib = b[2] > NEAR_Z;
        if (ia) memcpy(q[n++], a, 12);
        if (ia != ib) { float t = (NEAR_Z - a[2]) / (b[2] - a[2]); for (int k = 0; k < 3; k++) q[n][k] = a[k] + (b[k] - a[k]) * t; n++; }
    }
    float f = 120 / tanf(FOV_Y / 2), s[4][3];
    for (int i = 0; i < n; i++) { s[i][0] = (float)wide / 2 + q[i][0] / q[i][2] * f; s[i][1] = 120 - q[i][1] / q[i][2] * f; s[i][2] = 1 / q[i][2]; }
    for (int i = 1; i + 1 < n; i++) {
        float *A = s[0], *B = s[i], *C = s[i + 1], area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
        if (area == 0 || (cull && area > 0)) continue;
        int x0 = (int)fmaxf(0, floorf(fminf(A[0], fminf(B[0], C[0])))), x1 = (int)fminf((float)wide - 1, ceilf(fmaxf(A[0], fmaxf(B[0], C[0]))));
        int y0 = (int)fmaxf(0, floorf(fminf(A[1], fminf(B[1], C[1])))), y1 = (int)fminf(239 - (float)(title_low ? rl.hidden : 0), ceilf(fmaxf(A[1], fmaxf(B[1], C[1]))));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float X = (float)x + .5f, Y = (float)y + .5f;
            float w0 = ((B[0] - X) * (C[1] - Y) - (B[1] - Y) * (C[0] - X)) / area, w1 = ((C[0] - X) * (A[1] - Y) - (C[1] - Y) * (A[0] - X)) / area, w2 = 1 - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            c->pix++;
            float z = w0 * A[2] + w1 * B[2] + w2 * C[2];
            if (z >= zb[y][x]) { c->shown++; if (write) zb[y][x] = z; }
        }
    }
}
static void mesh_cost(const Item *it, const Vtx *v, const u16 *ix, int n, bool ink, Cost *c) {
    Mat34 m; u16 fifo[16]; int at = 0;
    memset(fifo, 255, sizeof fifo);
    for (int r = 0; r < 3; r++) for (int k = 0; k < 4; k++)
        m.m[r][k] = rl.view.m[r][0] * it->m.m[0][k] + rl.view.m[r][1] * it->m.m[1][k] + rl.view.m[r][2] * it->m.m[2][k] + (k == 3 ? rl.view.m[r][3] : 0);
    c->vert += n; c->tri += n / 3; c->draw++;
    for (int i = 0; i < n; i++) {
        bool hit = false;
        for (int k = 0; k < 16; k++) hit |= fifo[k] == ix[i];
        if (!hit) { fifo[at++ & 15] = ix[i]; c->miss++; }
    }
    for (int i = 0; i < n; i += 3) {
        float p[3][3];
        for (int k = 0; k < 3; k++) {
            const Vtx *a = &v[ix[i + k]]; float q[3] = { a->x, a->y, a->z }, w = ink ? it->outline * a->nw / (127 * 62.0f) : 0;
            q[0] += a->nx * w; q[1] += a->ny * w; q[2] += a->nz * w;
            project(&m, q, p[k]);
        }
        raster(p, true, true, c);
    }
}
static void layer_cost(int l) {
    Cost *c = &by_layer[l]; const Vtx *v = dyn + LAYER_AT[l];
    if (rl.n[l]) c->draw++;
    c->vert += rl.n[l]; c->miss += rl.n[l]; c->tri += rl.n[l] / 3;
    for (int i = 0; i < rl.n[l]; i += 3) {
        float p[3][3];
        for (int k = 0; k < 3; k++) project(&rl.view, &v[i + k].x, p[k]);
        raster(p, false, l <= L_WORLD, c);
    }
}
static void sum(Cost *s, const Cost *c) {
    s->draw += c->draw; s->vert += c->vert; s->miss += c->miss; s->tri += c->tri; s->pix += c->pix; s->shown += c->shown;
}
static void line(const char *n, const Cost *c, double k) {
    if (c->draw > 0) printf("%-10s draws %6.1f  vertices %7.0f (indices %7.0f)  triangles %6.0f  pixels %7.0f (in front when drawn %7.0f)\n",
                            n, c->draw / k, c->miss / k, c->vert / k, c->tri / k, c->pix / k, c->shown / k);
}
int main(int argc, char **argv) {
    (void)argv;
    if (getenv("CR_LIVERY")) garage.livery[0] = view_livery_loaded = atoi(getenv("CR_LIVERY"));
    int title = getenv("CR_TITLE") ? atoi(getenv("CR_TITLE")) : 0;
    if (title == 2) { wide = 320; title_low = true; }
    if (getenv("CR_PLACE")) sscanf(getenv("CR_PLACE"), "%d %d", &route_place, &route_time); /* -1: the whole journey */
    if (getenv("CR_AIR")) route_air_only = atoi(getenv("CR_AIR"));
    int frames = 0; double worst_v = 0, worst_p = 0;
    for (int i = 0; i < M_COUNT; i++) mv[i] = malloc(sizeof(Vtx) * (size_t)view_mesh(i)->nv), view_mesh_vertices(i, mv[i]);
    rl.dyn = dyn;
    for (u32 seed = 1; seed <= 4; seed++) {
        game_init(&g, seed, 0);
        if (getenv("CR_CAR")) g.car = atoi(getenv("CR_CAR")) % CAR_COUNT;
        if (getenv("CR_OUTFIT")) garage.outfit = atoi(getenv("CR_OUTFIT")) % OUTFIT_COUNT;
        garage.car = garage.shown = g.car;
        if (getenv("CR_CARS")) garage.owned |= (1u << atoi(getenv("CR_CARS"))) - 1;
        if (getenv("CR_FIT")) { int a[4] = { 0 }; sscanf(getenv("CR_FIT"), "%d %d %d %d", a, a + 1, a + 2, a + 3); for (int k = 0; k < PART_CHARM; k++) garage.fit[g.car][k] = (u8)a[k]; g.charm = garage.charm = (u8)a[3]; view_mesh_vertices(M_CAR + g.car, mv[M_CAR + g.car]); }
        game_start(&g, seed, title > 0);
        if (title == 3) garage_open(&g);
        if (getenv("CR_DAY")) daily.day = atoi(getenv("CR_DAY"));
        if (getenv("CR_TIME")) { g.time = (float)atof(getenv("CR_TIME")); g.speed = game_speed(g.time); g.next_row = 2 * g.speed; }
        for (int t = 0; t < 7200 && g.state == (title == 3 ? ST_GARAGE : title ? ST_TITLE : ST_PLAY); t++) {
            Input in = { 0 }; if (!title) bot_drive(&g, &in);
            game_step(&g, &in);
            if (title == 2) view_build_low(&g, &rl);
            if (getenv("CR_SHOW")) { g.show.force = (u8)atoi(getenv("CR_SHOW")); if (!g.show.kind) { g.show.next = 0; continue; } } /* only while that meeting of shows.h is on */
            if (t % 150) continue;
            if (title != 2) view_build(&g, &rl, "START");
            memset(zb, 0, sizeof zb);
            Cost before = { 0 }, after = { 0 };
            for (int l = 0; l < L_COUNT; l++) before.miss += by_layer[l].miss, before.pix += by_layer[l].pix;
            for (int m = 0; m < M_COUNT; m++) before.miss += by_mesh[m].miss + by_ink[m].miss, before.pix += by_mesh[m].pix + by_ink[m].pix;
            for (int i = 0; i < rl.n_item; i++) {
                const Item *it = &rl.item[i]; const Mesh *m = view_mesh(it->mesh);
                mesh_cost(it, mv[it->mesh], m->i, m->ni, false, &by_mesh[it->mesh]);
                if (it->outline > 0 && m->no) mesh_cost(it, mv[it->mesh], m->i + m->ni, m->no, true, &by_ink[it->mesh]);
            }
            static const int ORDER[] = { L_WORLD, L_PLACE, L_ROAD, L_SKY, L_SHADOW, L_BEAM, L_SMOKE, L_GLOW }; /* as in draw_world() on the console */
            for (int l = 0; l < L_COUNT; l++) layer_cost(ORDER[l]);
            for (int l = 0; l < L_COUNT; l++) after.miss += by_layer[l].miss, after.pix += by_layer[l].pix;
            for (int m = 0; m < M_COUNT; m++) after.miss += by_mesh[m].miss + by_ink[m].miss, after.pix += by_mesh[m].pix + by_ink[m].pix;
            worst_v = fmax(worst_v, after.miss - before.miss); worst_p = fmax(worst_p, after.pix - before.pix);
            frames++;
        }
    }
    static const char *LN[L_COUNT] = { "sky", "road", "place", "world", "shadow", "beam", "smoke", "glow" };
    static const char *MN[M_FAR] = { [M_CAR] = "CAR", [M_WHEEL] = "WHEEL", [M_POLICE] = "POLICE", "SEDAN0", "SEDAN1", "SEDAN2", "TRUCK0", "TRUCK1", "TRUCK2", "RAMP", "PICKUP0", "PICKUP1", "PICKUP2", "COIN",
        "TOWER_A", "TOWER_B", "TOWER_C", "TOWER_D", "TOWER_E", "TOWER_F", "LAMP", "SIGN", "SIGN2", "OVERPASS", "SAKURA",
        [M_GIRL] = "GIRL", "GIRL_HEAD", "GIRL_ARM", "GIRL_LIDS", "GIRL_SEAT", "GIRL_SEAT_HEAD", [M_ART] = "LIVERY" };
    Cost loose = { 0 }, mesh = { 0 }, ink = { 0 }, all = { 0 };
    for (int l = 0; l < L_COUNT; l++) { if (argc > 1) line(LN[l], &by_layer[l], frames); sum(&loose, &by_layer[l]); }
    for (int m = 0; m < M_COUNT; m++) {
        if (argc > 1) { printf(m >= M_FAR && by_mesh[m].draw ? "far " : ""); line(MN[m % M_FAR], &by_mesh[m], frames); line("  outline", &by_ink[m], frames); }
        sum(&mesh, &by_mesh[m]); sum(&ink, &by_ink[m]);
    }
    sum(&all, &loose); sum(&all, &mesh); sum(&all, &ink);
    line("LOOSE", &loose, frames); line("MODELS", &mesh, frames); line("OUTLINES", &ink, frames); line("ONE EYE", &all, frames);
    printf("worst picture: %.0f vertices, %.0f pixels (screen: 96000)\n", worst_v, worst_p);
    return 0;
}
