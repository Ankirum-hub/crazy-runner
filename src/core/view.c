#include "view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ---- meshes ------------------------------------------------------------------------ */
static const struct { u8 src; Rgb paint; } INST[M_COUNT] = {
    [M_HORIZON] = { SRC_HORIZON, { 30, 110, 240 } }, [M_POLICE] = { SRC_POLICE, { 255, 255, 255 } },
    [M_SEDAN0] = { SRC_SEDAN, { 255, 200, 40 } },    [M_SEDAN1] = { SRC_SEDAN, { 240, 240, 236 } },
    [M_SEDAN2] = { SRC_SEDAN, { 232, 70, 110 } },    [M_TRUCK0] = { SRC_TRUCK, { 30, 170, 160 } },
    [M_TRUCK1] = { SRC_TRUCK, { 240, 96, 60 } },     [M_TRUCK2] = { SRC_TRUCK, { 120, 90, 210 } },
    [M_RAMP] = { SRC_RAMP, { 255, 255, 255 } },      [M_PICKUP0] = { SRC_PICKUP, { 230, 60, 60 } },
    [M_PICKUP1] = { SRC_PICKUP, { 70, 190, 90 } },   [M_PICKUP2] = { SRC_PICKUP, { 40, 180, 230 } },
    [M_COIN] = { SRC_COIN, { 0, 0, 0 } },            [M_TOWER_A] = { SRC_TOWER_A, { 0, 0, 0 } },
    [M_TOWER_B] = { SRC_TOWER_B, { 0, 0, 0 } },      [M_TOWER_C] = { SRC_TOWER_C, { 0, 0, 0 } },
    [M_LAMP] = { SRC_LAMP, { 0, 0, 0 } },            [M_SIGN] = { SRC_SIGN, { 0, 0, 0 } },
    [M_SAKURA] = { SRC_SAKURA, { 0, 0, 0 } },
};
const Mesh *view_mesh(int id) { return &g_src_meshes[INST[id].src]; }

/* Same formula as tone() in tools/build_models.py. */
static Rgb tone_color(Rgb c, int t) {
    if (t == 2) return c;
    float k = t == 1 ? 0.80f : 0.56f;
    int r = (int)(c.r * k) + (t == 1 ? 6 : 10), g = (int)(c.g * k), b = (int)(c.b * k) + (t == 1 ? 16 : 30);
    return (Rgb){ (u8)(r > 255 ? 255 : r), (u8)g, (u8)(b > 255 ? 255 : b) };
}
void view_mesh_vertices(int id, Vtx *out) {
    const Mesh *m = view_mesh(id);
    for (int i = 0; i < m->nv; i++) {
        out[i] = m->v[i];
        if (out[i].a >= 250 && out[i].a < 255) {
            Rgb c = tone_color(INST[id].paint, out[i].a - 250);
            out[i].r = c.r; out[i].g = c.g; out[i].b = c.b;
        }
        out[i].a = 255;
    }
}

/* ---- the look of one place; other biomes will be other rows of this kind ------------ */
typedef struct {
    Rgb sky[6], ground, fog, sun, far_city, mountain, snow;
    Rgb road_a, road_b, joint, line, wall, wall_top, stripe, shadow;
} Biome;
static const Biome TOKYO_SUNSET = {
    .sky = { { 255, 206, 128 }, { 255, 160, 116 }, { 246, 112, 134 }, { 196, 84, 160 }, { 124, 70, 168 }, { 66, 58, 146 } },
    .ground = { 150, 84, 142 }, .fog = { 250, 146, 128 }, .sun = { 255, 244, 190 },
    .far_city = { 206, 100, 146 }, .mountain = { 158, 84, 156 }, .snow = { 255, 226, 214 },
    .road_a = { 98, 88, 122 }, .road_b = { 92, 82, 116 }, .joint = { 66, 58, 90 }, .line = { 255, 250, 236 },
    .wall = { 236, 208, 200 }, .wall_top = { 255, 238, 220 }, .stripe = { 236, 60, 72 }, .shadow = { 48, 40, 70 },
};

/* ---- helpers --------------------------------------------------------------------------- */
#define BACK 4
#define AHEAD 41
#define NODES (BACK + AHEAD + 1)
typedef struct { float x, y, z, h, p; } Node;
static Node node[NODES];
static float node0; /* distance from the player to node[0] */
static RenderList *out;

static void put(float x, float y, float z, Rgb c) {
    out->dyn[out->n_dyn++] = (Vtx){ x, y, z, c.r, c.g, c.b, 255 };
}
static void tri(const float *a, const float *b, const float *c, Rgb k) {
    if (out->n_dyn + 3 > MAX_DYN) return;
    put(a[0], a[1], a[2], k); put(b[0], b[1], b[2], k); put(c[0], c[1], c[2], k);
}
static void quad(const float *a, const float *b, const float *c, const float *d, Rgb k) { tri(a, b, c, k); tri(a, c, d, k); }

static Node sample(float s) {
    float f = (s - node0) / SEG_LEN;
    int i = (int)f;
    if (i < 0) i = 0;
    if (i > NODES - 2) i = NODES - 2;
    f -= (float)i;
    const Node *a = &node[i], *b = &node[i + 1];
    return (Node){ a->x + (b->x - a->x) * f, a->y + (b->y - a->y) * f, a->z + (b->z - a->z) * f,
                   a->h + (b->h - a->h) * f, a->p + (b->p - a->p) * f };
}
static void at(const Node *n, float x, float y, float *p) {
    p[0] = n->x + cosf(n->h) * x; p[1] = n->y + y; p[2] = n->z - sinf(n->h) * x;
}
static void strip(int i, float x0, float y0, float x1, float y1, Rgb c) {
    float a[3], b[3], d[3], e[3];
    at(&node[i], x0, y0, a); at(&node[i], x1, y1, b); at(&node[i + 1], x1, y1, d); at(&node[i + 1], x0, y0, e);
    quad(a, b, d, e, c);
}

typedef struct { float yaw, pitch, roll, sx, sy, sz; } Pose;
static const Pose PLAIN = { 0, 0, 0, 1, 1, 1 };
static void add(int mesh, float s, float x, float y, Pose p) {
    if (out->n_item >= MAX_ITEM) return;
    Node n = sample(s);
    float h = n.h + p.yaw, t = atanf(n.p) + p.pitch;
    float ch = cosf(h), sh = sinf(h), ct = cosf(t), st = sinf(t), cr = cosf(p.roll), sr = sinf(p.roll), o[3];
    at(&n, x, y, o);
    float F[3] = { sh * ct, st, ch * ct }, R0[3] = { ch, 0, -sh };
    float U0[3] = { F[1] * R0[2] - F[2] * R0[1], F[2] * R0[0] - F[0] * R0[2], F[0] * R0[1] - F[1] * R0[0] };
    Item *it = &out->item[out->n_item++];
    it->mesh = mesh;
    for (int k = 0; k < 3; k++) {
        it->m.m[k][0] = (R0[k] * cr - U0[k] * sr) * p.sx;
        it->m.m[k][1] = (U0[k] * cr + R0[k] * sr) * p.sy;
        it->m.m[k][2] = F[k] * p.sz;
        it->m.m[k][3] = o[k];
    }
}
static void shadow(float s, float x, float y, float hw, float hl, Rgb c) {
    Node a = sample(s - hl), b = sample(s + hl);
    float p[4][3];
    at(&a, x - hw, y, p[0]); at(&a, x + hw, y, p[1]); at(&b, x + hw, y, p[2]); at(&b, x - hw, y, p[3]);
    quad(p[0], p[1], p[2], p[3], c);
}

/* ---- text and panels ---------------------------------------------------------------------- */
static const u8 FONT[59][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},
    {0x36,0x49,0x56,0x20,0x50},{0,8,7,3,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},
    {8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
    {0x3E,0x41,0x41,0x41,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},
    {0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},{0x3E,0x41,0x5D,0x59,0x4E},
    {0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},
    {0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},
};
char view_debug[64];
RadioHud view_radio;
static Rect *panel;
static int *panel_n;
static void rect(int x, int y, int w, int h, Rgb c, int a) {
    if (*panel_n < MAX_RECT) panel[(*panel_n)++] = (Rect){ (s16)x, (s16)y, (s16)w, (s16)h, c.r, c.g, c.b, (u8)a };
}
static int text_w(const char *s, int k) { return (int)strlen(s) * 6 * k - k; }
static void glyphs(const char *s, int x, int y, int k, bool slant, Rgb c) {
    for (; *s; s++, x += 6 * k) {
        if (*s < 32 || *s > 90) continue;
        const u8 *f = FONT[*s - 32];
        for (int r = 0; r < 7; r++)
            for (int a = 0; a < 5; a++) {
                if (!(f[a] >> r & 1)) continue;
                int b = a;
                while (b < 5 && (f[b] >> r & 1)) b++;
                int h = slant && k > 3 ? 2 : k; /* large slanted text: finer steps */
                for (int q = 0; q < k; q += h) {
                    int hh = q + h > k ? k - q : h;
                    rect(x + a * k + (slant ? (7 * k - r * k - q) / 3 : 0), y + r * k + q, (b - a) * k, hh, c, 255);
                }
                a = b;
            }
    }
}
static const Rgb INK = { 22, 16, 34 }, WHITE = { 255, 252, 240 }, YELLOW = { 255, 212, 48 }, RED = { 240, 48, 60 },
                 CYAN = { 60, 226, 232 }, PINK = { 255, 90, 170 };
enum { LEFT, CENTER, RIGHT };
static void text(const char *s, int x, int y, int k, int align, bool slant, Rgb c) {
    if (align) x -= align == CENTER ? text_w(s, k) / 2 : text_w(s, k);
    int o = k > 2 ? k / 2 : 1;
    glyphs(s, x + o, y + o, k, slant, INK);
    glyphs(s, x, y, k, slant, c);
}

/* ---- world -------------------------------------------------------------------------------- */
static void build_nodes(const Game *g) {
    int base = (int)floorf(g->dist / SEG_LEN);
    float frac = g->dist - (float)base * SEG_LEN;
    node0 = -(float)BACK * SEG_LEN - frac;
    /* walk from node 0, then move the player's point to the origin with heading 0 */
    float x = 0, y = 0, z = 0, h = 0;
    for (int i = 0; i < NODES; i++) {
        const Seg *s = road_seg(&g->road, base - BACK + i);
        node[i] = (Node){ x, y, z, h, s->grade };
        float hm = h + s->curve * SEG_LEN * 0.5f;
        x += sinf(hm) * SEG_LEN; z += cosf(hm) * SEG_LEN; y += s->grade * SEG_LEN;
        h += s->curve * SEG_LEN;
    }
    Node o = sample(0);
    float c = cosf(o.h), s = sinf(o.h);
    for (int i = 0; i < NODES; i++) {
        float dx = node[i].x - o.x, dz = node[i].z - o.z;
        node[i].x = dx * c - dz * s; node[i].z = dx * s + dz * c;
        node[i].y -= o.y; node[i].h -= o.h;
    }
}

static void sky_quad(float cx, float w0, float w1, float y0, float y1, float z, Rgb c) {
    float a[3] = { cx - w0, y0, z }, b[3] = { cx + w0, y0, z }, d[3] = { cx + w1, y1, z }, e[3] = { cx - w1, y1, z };
    quad(a, b, d, e, c);
}
static float wrap_angle(float a) {
    a = fmodf(a, 6.2831853f);
    return a > 3.1415927f ? a - 6.2831853f : a < -3.1415927f ? a + 6.2831853f : a;
}

static void build_sky(const Game *g, const Biome *b) {
    static const float H[7] = { 0, 44, 100, 175, 280, 420, 1100 };
    sky_quad(0, 2600, 2600, -900, 0, 1100, b->ground);
    for (int k = 0; k < 6; k++) sky_quad(0, 2600, 2600, H[k], H[k + 1], 1100, b->sky[k]);
    float a = wrap_angle(0.28f - g->heading * 0.25f); /* far things turn slowly, arcade style */
    if (fabsf(a) < 1.2f) {
        float cx = tanf(a) * 1080, r = 120, cy = 96;
        for (int k = 0; k < 12; k++) { /* banded retro sun */
            float y0 = -r + 2 * r * (float)k / 12, y1 = y0 + 2 * r / 12;
            if (k < 6) y1 -= (float)(6 - k) * 1.7f;
            sky_quad(cx, sqrtf(fmaxf(r * r - y0 * y0, 0)), sqrtf(fmaxf(r * r - y1 * y1, 0)), cy + y0, cy + y1, 1080, b->sun);
        }
    }
    a = wrap_angle(-0.38f - g->heading * 0.25f);
    if (fabsf(a) < 1.2f) { /* Mount Fuji with its jagged snow cap */
        float cx = tanf(a) * 1060;
        sky_quad(cx, 420, 210, -20, 90, 1060, b->mountain);
        sky_quad(cx, 210, 46, 90, 205, 1060, b->mountain);
        sky_quad(cx, 98, 46, 168, 205, 1058, b->snow);
        for (int k = -2; k <= 2; k++) {
            float p[3] = { cx + (float)k * 39 - 20, 168.5f, 1058 }, q[3] = { p[0] + 40, 168.5f, 1058 };
            float t[3] = { p[0] + 20 + (float)k * 4, 168.0f - (float)(20 + (k & 1) * 16), 1058 };
            tri(p, q, t, b->snow);
        }
    }
    for (int k = 0; k < 40; k++) { /* distant skyline */
        u32 q = hash_u32((u32)k + 77);
        a = wrap_angle((float)k * 0.157f - g->heading * 0.4f);
        if (fabsf(a) > 1.1f) continue;
        float cx = tanf(a) * 1000, w = 22 + (float)(q % 38), h = 16 + (float)((q >> 8) % 62);
        sky_quad(cx, w, w, -40, h, 1000, b->far_city);
    }
}

static void build_road(const Game *g, const Biome *b) {
    int base = (int)floorf(g->dist / SEG_LEN) - BACK;
    for (int i = NODES - 2; i >= 0; i--) {
        int id = base + i;
        float curve = road_seg(&g->road, id)->curve;
        bool near = i < 26;
        strip(i, -7.2f, 0, 7.2f, 0, (id >> 1) & 1 ? b->road_a : b->road_b);
        if (!(id & 3) && near) { /* expansion joint: gives a sense of speed */
            Node m = node[i], n = sample(node0 + (float)i * SEG_LEN + 0.35f);
            float p[4][3];
            at(&m, -7.2f, 0.01f, p[0]); at(&m, 7.2f, 0.01f, p[1]); at(&n, 7.2f, 0.01f, p[2]); at(&n, -7.2f, 0.01f, p[3]);
            quad(p[0], p[1], p[2], p[3], b->joint);
        }
        for (int s = -1; s <= 1; s += 2) {
            float f = (float)s;
            strip(i, f * 5.5f, 0.02f, f * 5.68f, 0.02f, b->line);
            if (!(id & 1)) strip(i, f * 1.8f - 0.08f, 0.02f, f * 1.8f + 0.08f, 0.02f, b->line);
            strip(i, f * 7.2f, 0, f * 7.2f, 0.95f, b->wall);
            strip(i, f * 7.2f, 0.95f, f * 7.6f, 0.95f, b->wall_top);
            /* outside of a bend: red and white chevron blocks */
            bool bend = fabsf(curve) > 0.0012f && curve * f < 0;
            if (!bend || (id & 1)) strip(i, f * 7.17f, bend ? 0.12f : 0.52f, f * 7.17f, bend ? 0.83f : 0.70f, b->stripe);
            if (near) {
                strip(i, f * 7.16f, 0, f * 7.16f, 0.06f, INK);
                strip(i, f * 7.16f, 0.90f, f * 7.16f, 0.97f, INK);
            }
        }
        /* roadside */
        float s = node0 + (float)i * SEG_LEN;
        if (s < -8) continue;
        u32 q = hash_u32((u32)id * 2654435761u);
        Pose flip = PLAIN;
        flip.yaw = 3.1415927f;
        if (!(id % 6)) { add(M_LAMP, s, 7.4f, 0.9f, PLAIN); add(M_LAMP, s, -7.4f, 0.9f, flip); }
        if (id % 47 == 20) { Pose tall = PLAIN; tall.sy = 2.07f; add(M_SIGN, s, 0, 0, tall); } /* keeps the road visible from a roof */
        bool park = (hash_u32((u32)(id / 22)) & 3) == 0; /* stretches lined with cherry trees */
        for (int side = -1; side <= 1; side += 2) {
            u32 k = side < 0 ? q : q >> 12;
            if (park) {
                if ((id + (side > 0)) & 1) add(M_SAKURA, s, (float)side * (10.8f + (float)(k & 3)), -0.6f, PLAIN);
            } else if ((id + (side > 0 ? 2 : 0)) % 4 == 0) {
                add(M_TOWER_A + (int)(k % 3), s, (float)side * (17.5f + (float)(k >> 3 & 7) * 1.4f), -1, PLAIN);
            }
        }
    }
}

/* small things drawn by hand on top of the models */
static float cam_eye[3];
static const Rgb POWER_RGB[5] = { { 0, 0, 0 }, { 40, 170, 250 }, { 240, 50, 90 }, { 255, 140, 20 }, { 90, 220, 120 } };
static void local(const Mat34 *m, float x, float y, float z, float *p) {
    for (int k = 0; k < 3; k++) p[k] = m->m[k][0] * x + m->m[k][1] * y + m->m[k][2] * z + m->m[k][3];
}
/* An inked box: faces turned away from the camera are drawn larger and black, like the outlines of the models. */
static void ink_box(const Mat34 *m, const float *lo, const float *hi, float ink, Rgb c) {
    static const u8 F[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
    float p[8][3], q[8][3], mid[3];
    local(m, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, mid);
    for (int k = 0; k < 8; k++) {
        local(m, k & 1 ? hi[0] : lo[0], k & 2 ? hi[1] : lo[1], k & 4 ? hi[2] : lo[2], p[k]);
        local(m, k & 1 ? hi[0] + ink : lo[0] - ink, k & 2 ? hi[1] + ink : lo[1] - ink, k & 4 ? hi[2] + ink : lo[2] - ink, q[k]);
    }
    for (int f = 0; f < 6; f++) {
        float d = 0;
        for (int k = 0; k < 3; k++) {
            float fc = (p[F[f][0]][k] + p[F[f][2]][k]) / 2;
            d += (fc - mid[k]) * (cam_eye[k] - fc);
        }
        if (d > 0) quad(p[F[f][0]], p[F[f][1]], p[F[f][2]], p[F[f][3]], tone_color(c, f == 3 || f == 0 ? 2 : 1));
        else quad(q[F[f][0]], q[F[f][1]], q[F[f][2]], q[F[f][3]], INK);
    }
}
/* flat drawing facing the camera: (u, v) in metres around c, d metres towards the camera */
static void flat_point(const float *c, float u, float v, float d, float *p) {
    for (int k = 0; k < 3; k++) p[k] = c[k] + out->view.m[0][k] * u + out->view.m[1][k] * v - out->view.m[2][k] * d;
}
static void flat_quad(const float *c, float d, const float *uv, Rgb k) {
    float p[4][3];
    for (int i = 0; i < 4; i++) flat_point(c, uv[i * 2], uv[i * 2 + 1], d, p[i]);
    quad(p[0], p[1], p[2], p[3], k);
}
static void flat_disc(const float *c, float r, float d, Rgb k) {
    float a[3], b[3];
    flat_point(c, r, 0, d, a);
    for (int i = 1; i <= 12; i++) {
        flat_point(c, r * cosf((float)i * 0.5236f), r * sinf((float)i * 0.5236f), d, b);
        tri(c, a, b, k); /* the centre is the same for every layer: only the rim comes forward */
        memcpy(a, b, sizeof a);
    }
}
static void draw_power(const Game *g, const Power *p) {
    static const float UP1[8] = { -0.55f, -0.40f, 0, 0.10f, 0, 0.42f, -0.55f, -0.08f }, UP2[8] = { 0.55f, -0.40f, 0, 0.10f, 0, 0.42f, 0.55f, -0.08f };
    static const float LEG[8] = { -0.55f, -0.05f, -0.20f, -0.05f, -0.20f, 0.30f, -0.55f, 0.30f }, TIP[8] = { -0.55f, 0.30f, -0.20f, 0.30f, -0.20f, 0.55f, -0.55f, 0.55f };
    static const float BOW[8] = { -0.55f, -0.05f, -0.32f, -0.52f, 0.32f, -0.52f, 0.55f, -0.05f }, HOLE[8] = { -0.20f, 0.0f, -0.12f, -0.17f, 0.12f, -0.17f, 0.20f, 0.0f };
    static const float BODY[8] = { -0.17f, -0.30f, 0.17f, -0.30f, 0.17f, 0.25f, -0.17f, 0.25f }, NOSE[8] = { -0.17f, 0.25f, 0.17f, 0.25f, 0, 0.62f, 0, 0.62f };
    static const float WING[8] = { -0.60f, -0.28f, 0.60f, -0.28f, 0.10f, 0.18f, -0.10f, 0.18f }, FIRE[8] = { -0.14f, -0.34f, 0.14f, -0.34f, 0, -0.68f, 0, -0.68f };
    float s = p->s - g->t, c[3], uv[8];
    Node n = sample(s);
    at(&n, p->x, p->y + 0.15f * sinf(g->state_time * 4), c);
    float r = 0.92f + 0.05f * sinf(g->state_time * 9);
    flat_disc(c, r + 0.24f, 0, INK);
    flat_disc(c, r + 0.15f, 0.04f, WHITE);
    flat_disc(c, r, 0.08f, POWER_RGB[p->type]);
    float d = 0.16f;
    if (p->type == PW_TURBO)
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < 8; i++) uv[i] = UP1[i] + (i & 1 ? (float)k * 0.42f - 0.20f : 0);
            flat_quad(c, d, uv, WHITE);
            for (int i = 0; i < 8; i++) uv[i] = UP2[i] + (i & 1 ? (float)k * 0.42f - 0.20f : 0);
            flat_quad(c, d, uv, WHITE);
        }
    if (p->type == PW_MAGNET) {
        flat_quad(c, d, BOW, WHITE);
        flat_quad(c, d + 0.03f, HOLE, POWER_RGB[PW_MAGNET]);
        for (int f = -1; f <= 1; f += 2) {
            for (int i = 0; i < 8; i++) uv[i] = LEG[i] * (i & 1 ? 1 : (float)f);
            flat_quad(c, d, uv, WHITE);
            for (int i = 0; i < 8; i++) uv[i] = TIP[i] * (i & 1 ? 1 : (float)f);
            flat_quad(c, d, uv, INK);
        }
    }
    if (p->type == PW_JET) {
        flat_quad(c, d, WING, WHITE); flat_quad(c, d + 0.02f, BODY, WHITE); flat_quad(c, d + 0.02f, NOSE, INK);
        flat_quad(c, d, FIRE, YELLOW);
    }
}
static void flame(const Mat34 *m, float x, float y, float z, float w, float len, Rgb outer, Rgb inner) {
    float a[3], b[3], c[3], d[3], e[3];
    for (int k = 0; k < 2; k++, w *= 0.55f, len *= 0.6f, z -= 0.02f) {
        local(m, x - w, y, z, a); local(m, x + w, y, z, b); local(m, x, y, z - len, c); local(m, x, y - w, z, d); local(m, x, y + w, z, e);
        tri(a, b, c, k ? inner : outer); tri(d, e, c, k ? inner : outer);
    }
}
/* what the bonuses add to the car */
static void draw_gear(const Game *g, const Mat34 *m) {
    float t = g->state_time, flick = 0.8f + 0.25f * sinf(t * 47);
    if (g->magnet > 0 && (g->magnet > 2 || ((int)(g->magnet * 8) & 1))) {
        static const float B[5][6] = { { -0.50f, 0.86f, 1.25f, 0.50f, 1.16f, 1.55f }, { -0.50f, 1.16f, 1.25f, -0.20f, 1.52f, 1.55f }, { 0.20f, 1.16f, 1.25f, 0.50f, 1.52f, 1.55f },
                                       { -0.50f, 1.52f, 1.25f, -0.20f, 1.76f, 1.55f }, { 0.20f, 1.52f, 1.25f, 0.50f, 1.76f, 1.55f } };
        for (int k = 0; k < 5; k++) ink_box(m, B[k], B[k] + 3, 0.05f, k < 3 ? RED : WHITE);
    }
    if (g->jet > 0 || g->glide) { /* glowing discs under the four wheels, and two jets */
        for (int k = 0; k < 4; k++) {
            float x = k & 1 ? 0.86f : -0.86f, z = k & 2 ? 1.32f : -1.30f;
            for (int ring = 0; ring < 3; ring++) {
                float r = ring == 0 ? 0.52f : ring == 1 ? 0.45f : 0.24f * flick, c[3], a[3], b[3];
                float y = -0.04f + 0.03f * (float)ring;
                local(m, x, y, z, c); local(m, x + r, y, z, a);
                for (int i = 1; i <= 8; i++) {
                    local(m, x + r * cosf((float)i * 0.7854f), y, z + r * sinf((float)i * 0.7854f), b);
                    tri(c, a, b, ring == 0 ? INK : ring == 1 ? CYAN : WHITE);
                    memcpy(a, b, sizeof a);
                }
            }
        }
        if (g->jet > 0) for (int s = -1; s <= 1; s += 2) flame(m, (float)s * 0.45f, 0.45f, -2.25f, 0.20f, 1.9f * flick, CYAN, WHITE);
    }
    if (g->boost > 1.05f)
        for (int s = -1; s <= 1; s += 2) flame(m, (float)s * 0.52f, 0.28f, -2.3f, 0.24f, 2.6f * flick * (g->boost - 1), (Rgb){ 255, 110, 20 }, YELLOW);
}
static void speed_lines(const Game *g) {
    if (g->boost < 1.1f) return;
    for (int k = 0; k < 16; k++) {
        u32 q = hash_u32((u32)k * 977 + 5);
        float z = 70 - fmodf(g->t * 0.9f + (float)(q % 80), 80), side = k & 1 ? 1.0f : -1.0f;
        float x = side * (4.5f + (float)(q >> 8 & 7) * 0.4f), y = g->high + 1.0f + (float)(q >> 12 & 15) * 0.35f, w = 0.05f * (g->boost - 1);
        Node a = sample(z), b = sample(z + 9);
        float p[4][3];
        at(&a, x, y - w, p[0]); at(&a, x, y + w, p[1]); at(&b, x, y + w, p[2]); at(&b, x, y - w, p[3]);
        quad(p[0], p[1], p[2], p[3], WHITE);
    }
}

static void build_actors(const Game *g, const Biome *b) {
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        float s = o->s - g->t;
        if (!o->type || s > 226 || s < -16) continue;
        float hl = obstacle_half_len(o->type);
        Pose p = PLAIN;
        p.sy = 1 + 0.015f * sinf(g->state_time * 17 + (float)i * 2);
        float up = 0, x = o->x;
        if (o->fly > 0) { /* knocked away: tumbles off to the side */
            float f = o->fly, dir = o->bumped == 1 ? -1.0f : 1.0f;
            up = 13 * f - 11 * f * f; x += dir * 9 * f;
            p.yaw = dir * f * 5; p.roll = dir * f * 7; p.pitch = f * 3;
        }
        int base = o->type == OB_SEDAN ? M_SEDAN0 : o->type == OB_TRUCK ? M_TRUCK0 : M_PICKUP0;
        add(o->type == OB_RAMP ? M_RAMP : base + o->color % 3, s, x, up, p);
        if (s < 150 && o->fly <= 0) shadow(s, o->x, 0.035f, o->type == OB_SEDAN ? 0.95f : 1.35f, hl + 0.15f, b->shadow);
    }
    for (int i = 0; i < MAX_COIN; i++) {
        const Coin *c = &g->coin[i];
        float s = c->s - g->t;
        if (!c->on || s > 140 || s < -5) continue;
        Pose p = PLAIN;
        p.yaw = g->state_time * 4 + c->s * 0.35f;
        if (c->value > 1) p.sx = p.sy = p.sz = 1.3f;
        add(M_COIN, s, c->x, c->y, p);
    }
    for (int i = 0; i < MAX_POWER; i++) {
        float s = g->power[i].s - g->t;
        if (g->power[i].type && s < 190 && s > -4) draw_power(g, &g->power[i]);
    }
    speed_lines(g);
    /* the player */
    float f = g->flat < -0.35f ? -0.35f : g->flat > 1.15f ? 1.15f : g->flat;
    Pose p = { g->yaw + g->spin, g->pitch, g->roll + g->spin * 0.6f, 1 + 0.30f * f, 1 - 0.62f * f, 1 + 0.12f * f };
    bool blink = g->invuln > 0 && g->state == ST_PLAY && ((int)(g->invuln * 20) & 1);
    shadow(0, g->x, g->support + 0.045f, 0.95f * p.sx, 2.2f, b->shadow);
    if (!blink) {
        int was = out->n_item;
        add(M_HORIZON, 0, g->x, g->y, p);
        if (out->n_item > was) draw_gear(g, &out->item[was].m);
    }
    if (g->police_near > 0.01f) {
        float s = -20 + 14.4f * g->police_near;
        float x = g->x * 0.8f + sinf(g->state_time * 2.3f) * 0.5f;
        Pose q = PLAIN;
        q.yaw = cosf(g->state_time * 2.3f) * 0.05f + g->yaw * 0.5f;
        shadow(s, x, 0.04f, 0.95f, 2.2f, b->shadow);
        add(M_POLICE, s, x, 0, q);
        float side = ((int)(g->state_time * 9) & 1) ? 0.28f : -0.28f; /* flashing roof light */
        Node m = sample(s - 0.45f);
        float c[3];
        at(&m, x + side, 1.50f, c);
        for (int k = 0; k < 4; k++) {
            float a0 = (float)k * 0.785f + g->state_time * 3, u = cosf(a0), w = sinf(a0);
            float e0[3] = { c[0] + u * 0.55f, c[1] + w * 0.55f, c[2] }, e1[3] = { c[0] - u * 0.55f, c[1] - w * 0.55f, c[2] };
            float e2[3] = { c[0] - w * 0.10f, c[1] + u * 0.10f, c[2] }, e3[3] = { c[0] + w * 0.10f, c[1] - u * 0.10f, c[2] };
            quad(e0, e2, e1, e3, RED);
        }
    }
    for (int i = 0; i < MAX_SPARK; i++) {
        const Spark *k = &g->spark[i];
        if (k->life <= 0) continue;
        float r = 0.05f + k->life * 0.14f;
        float a[3] = { k->x - r, k->y, k->z }, c[3] = { k->x + r, k->y, k->z };
        float d[3] = { k->x, k->y + r * 1.6f, k->z }, e[3] = { k->x, k->y - r * 1.6f, k->z };
        quad(a, d, c, e, k->c);
    }
}

static void build_camera(const Game *g) {
    float back = 7.3f + 5.0f * g->police_near + 1.5f * g->crowd + 1.4f * (g->boost - 1), hop = g->high + (g->y - g->high) * 0.45f, up = 3.5f + 1.7f * g->crowd;
    Node n = sample(-back), m = sample(7.5f);
    float j = g->shake * 0.22f, jx = sinf(g->state_time * 71) * j, jy = cosf(g->state_time * 83) * j;
    float eye[3], look[3], f[3], len = 0;
    at(&n, g->x * 0.74f + jx, up + 0.9f * g->police_near + hop + jy, eye);
    at(&m, g->x * 0.84f, 0.9f + hop, look);
    memcpy(cam_eye, eye, sizeof cam_eye);
    for (int k = 0; k < 3; k++) { f[k] = look[k] - eye[k]; len += f[k] * f[k]; }
    len = sqrtf(len);
    for (int k = 0; k < 3; k++) f[k] /= len;
    float rl = sqrtf(f[0] * f[0] + f[2] * f[2]);
    float r[3] = { f[2] / rl, 0, -f[0] / rl };
    float u[3] = { f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0] };
    const float *row[3] = { r, u, f };
    for (int k = 0; k < 3; k++) {
        for (int c = 0; c < 3; c++) out->view.m[k][c] = row[k][c];
        out->view.m[k][3] = -(row[k][0] * eye[0] + row[k][1] * eye[1] + row[k][2] * eye[2]);
    }
}

/* ---- HUD ------------------------------------------------------------------------------------ */
static void build_radio_popup(const Game *g) { /* a new station: a few seconds on the top screen */
    const RadioHud *r = &view_radio;
    if (r->popup <= 0 || !r->station[0] || g->state == ST_DEAD || g->state == ST_PAUSE) return;
    int w = text_w(r->line, 1), y = g->state == ST_TITLE ? 150 : 34;
    if (w < text_w(r->station, 2)) w = text_w(r->station, 2);
    rect(0, y, w + 18, 32, INK, 170); rect(0, y, 4, 32, PINK, 255);
    text(r->station, 10, y + 4, 2, LEFT, false, CYAN);
    text(r->line, 10, y + 21, 1, LEFT, false, WHITE);
}
static void build_top(const Game *g, const char *label) {
    char s[48];
    panel = out->top; panel_n = &out->n_top;
    bool blink = (int)(g->state_time * 2.5f) & 1;
    build_radio_popup(g);
    if (g->state == ST_TITLE) {
        text("CRAZY", TOP_W / 2 - 34, 26, 7, CENTER, true, YELLOW);
        text("RUNNER", TOP_W / 2 + 14, 82, 7, CENTER, true, PINK);
        snprintf(s, sizeof s, "PRESS %s TO START", label);
        if (!blink) text(s, TOP_W / 2, 196, 2, CENTER, false, WHITE);
        if (g->best > 0) { snprintf(s, sizeof s, "BEST %d", g->best); text(s, TOP_W / 2, 220, 1, CENTER, false, CYAN); }
        return;
    }
    rect(0, 3, 104, 24, INK, 150); rect(TOP_W - 82, 3, 82, 24, INK, 150);
    snprintf(s, sizeof s, "%07d", g->score);
    text(s, 8, 8, 2, LEFT, true, WHITE);
    snprintf(s, sizeof s, "%d", g->coins);
    text(s, TOP_W - 10, 8, 2, RIGHT, true, YELLOW);
    int cx = TOP_W - 10 - text_w(s, 2) - 16;
    rect(cx, 8, 11, 14, INK, 255); rect(cx + 1, 9, 9, 12, YELLOW, 255); rect(cx + 4, 12, 3, 6, INK, 255);
    if (g->state != ST_DEAD) { /* what is running, and for how long */
        static const char *const NAME[4] = { "", "JET", "MAGNET", "TURBO X3" };
        float left[4] = { 0, g->jet / JET_TIME, g->magnet / MAGNET_TIME, g->turbo / TURBO_TIME };
        int y = 31;
        for (int k = 1; k < 4; k++) {
            if (left[k] <= 0) continue;
            rect(0, y, 104, 15, INK, 150);
            text(NAME[k], 8, y + 2, 1, LEFT, false, WHITE);
            rect(8, y + 10, 90, 3, INK, 255);
            rect(8, y + 10, (int)(90 * left[k]), 3, POWER_RGB[k], 255);
            y += 17;
        }
        if (g->life) { rect(TOP_W - 82, 31, 82, 13, INK, 150); text("EXTRA LIFE", TOP_W - 10, 34, 1, RIGHT, false, POWER_RGB[PW_SAVED]); }
    }
    if (g->state == ST_PLAY) {
        if (g->popup > 0) {
            static const char *const SAY[5] = { "", "JET!", "MAGNET!", "TURBO!", "SAVED!" };
            text(SAY[g->popup_type], TOP_W / 2, 33, 3, CENTER, true, POWER_RGB[g->popup_type]); /* small and high: the road stays visible */
        }
        if (g->police > 0) {
            if ((int)(g->state_time * 6) & 1) text("POLICE!", TOP_W / 2, 8, 2, CENTER, true, RED);
            rect(TOP_W / 2 - 51, 25, 102, 6, INK, 255);
            rect(TOP_W / 2 - 50, 26, (int)(100 * g->police / POLICE_TIME), 4, RED, 255);
        } else if (g->time < 1.6f) text("GO!", TOP_W / 2, 60, 5, CENTER, true, YELLOW);
    } else if (g->state == ST_PAUSE) {
        rect(0, 84, TOP_W, 66, INK, 170);
        text("PAUSED", TOP_W / 2, 100, 5, CENTER, true, WHITE);
    } else if (g->state_time > 0.7f) {
        bool crash = g->end == END_CRASH;
        rect(0, 62, TOP_W, 124, INK, 180);
        text(crash ? "CRASHED!" : "BUSTED!", TOP_W / 2, 72, 5, CENTER, true, crash ? YELLOW : RED);
        snprintf(s, sizeof s, "SCORE %d", g->score);
        text(s, TOP_W / 2, 118, 3, CENTER, false, WHITE);
        if (g->new_best) text("NEW BEST!", TOP_W / 2, 144, 2, CENTER, true, PINK);
        else { snprintf(s, sizeof s, "BEST %d", g->best); text(s, TOP_W / 2, 146, 1, CENTER, false, CYAN); }
        snprintf(s, sizeof s, "%s: DRIVE AGAIN", label);
        if (g->state_time > 1 && !blink) text(s, TOP_W / 2, 168, 1, CENTER, false, WHITE);
    }
}
static void build_bottom(const Game *g, const char *label) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 }, RULE = { 82, 66, 120 }, BLUE = { 40, 90, 240 };
    char s[48];
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    rect(0, 0, BOT_W, 26, HEAD, 255);
    rect(0, 26, BOT_W, 2, PINK, 255);
    text("ANKI HORIZON 31", 10, 9, 1, LEFT, false, WHITE);
    snprintf(s, sizeof s, "%s: %s", label, g->state == ST_PAUSE ? "RESUME" : "PAUSE");
    text(s, BOT_W - 10, 9, 1, RIGHT, false, CYAN);
    if (view_radio.station[0]) {
        snprintf(s, sizeof s, "L< %s >R", view_radio.station);
        text(s, 10, 30, 1, LEFT, false, YELLOW);
        text(view_radio.line, 10, 39, 1, LEFT, false, WHITE);
    }
    float kmh = g->state == ST_PAUSE ? 0 : game_velocity(g) * 3.6f;
    int lit = (int)(kmh / 250 * 24);
    for (int k = 0; k < 24; k++) { /* rev bar */
        int h = 16 + k * 2;
        rect(16 + k * 12, 100 - h, 9, h, k >= lit ? OFF : k < 14 ? CYAN : k < 20 ? YELLOW : RED, 255);
    }
    snprintf(s, sizeof s, "%3d", (int)kmh);
    text(s, 196, 112, 7, RIGHT, true, WHITE);
    text("KM/H", 212, 145, 2, LEFT, true, CYAN);
    rect(10, 172, 300, 2, RULE, 255);
    text("SCORE", 14, 184, 1, LEFT, false, CYAN);
    snprintf(s, sizeof s, "%d", g->score); text(s, 14, 198, 2, LEFT, false, WHITE);
    text("COINS", 138, 184, 1, LEFT, false, YELLOW);
    snprintf(s, sizeof s, "%d", g->coins); text(s, 138, 198, 2, LEFT, false, WHITE);
    text("BEST", 218, 184, 1, LEFT, false, PINK);
    snprintf(s, sizeof s, "%d", g->best); text(s, 218, 198, 2, LEFT, false, WHITE);
    if (view_debug[0]) text(view_debug, 12, 160, 1, LEFT, false, YELLOW);
    if (view_debug[0]) text(view_debug, 12, 160, 1, LEFT, false, YELLOW);
    if (g->police > 0) {
        bool odd = (int)(g->state_time * 6) & 1;
        rect(odd ? 0 : 160, 224, 160, 16, odd ? RED : BLUE, 255);
    }
}

void view_build(const Game *g, RenderList *rl, const char *start_label) {
    const Biome *b = &TOKYO_SUNSET;
    out = rl;
    rl->n_dyn = rl->n_sky = rl->n_item = rl->n_top = rl->n_bottom = 0;
    rl->fog = b->fog; rl->fog_near = 70; rl->fog_far = 236;
    build_nodes(g);
    build_camera(g);
    build_sky(g, b);
    rl->n_sky = rl->n_dyn;
    build_road(g, b);
    build_actors(g, b);
    build_top(g, start_label);
    build_bottom(g, start_label);
}
