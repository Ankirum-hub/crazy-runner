/* Part of view.c: what stands along the road outside Tokyo, the tunnels between places, the weather. */

/* ---- the places other than the two cities ------------------------------------------------------------ */
#define ZONE_LEN 20 /* segments of one kind of roadside */
typedef struct {
    Uv rail;
    int sign;                 /* green board near the start of the leg */
    float gy;                 /* height of the ground beside the road */
    Rgb verge, far;           /* grass at the edge, ground beyond the fields */
} Land;
static const Land LAND[PL_COUNT] = {
    [PL_COUNTRY] = { { UV_COUNTRY_RAIL }, SC(CO_SIGN), -1.8f, { 78, 98, 84 }, { 74, 96, 92 } },
    [PL_FUJI] = { { UV_FUJI_RAIL }, SC(FU_SIGN), -1.8f, { 104, 108, 92 }, { 96, 98, 88 } },
    [PL_TOWN] = { { UV_TOWN_RAIL }, SC(TO_SIGN), -2.6f, { 84, 104, 92 }, { 86, 88, 116 } },
    [PL_HOKKAIDO] = { { UV_HOKKAIDO_RAIL }, SC(HO_SIGN), -1.0f, { 236, 243, 255 }, { 214, 226, 246 } },
    [PL_SEA] = { { UV_SEA_RAIL }, SC(SE_SIGN), -2.2f, { 92, 108, 88 }, { 84, 104, 92 } },
    [PL_ITO] = { { UV_ITO_RAIL }, SC(IT_SIGN), -2.0f, { 104, 120, 90 }, { 72, 100, 88 } },
    [PL_KYOTO] = { { UV_KYOTO_RAIL }, SC(KY_SIGN), -1.6f, { 88, 106, 78 }, { 92, 82, 88 } },
    /* south */
    [PL_SHIKOKU] = { { UV_SHIKOKU_RAIL }, SC(SK_SIGN), -1.6f, { 72, 104, 78 }, { 52, 88, 80 } },
    [PL_FUKUOKA] = { { UV_FUKUOKA_RAIL }, SC(FK_SIGN), -0.9f, { 116, 110, 134 }, { 70, 64, 96 } },
    [PL_NAGASAKI] = { { UV_NAGASAKI_RAIL }, SC(NG_SIGN), -1.0f, { 100, 112, 100 }, { 62, 78, 92 } },
    [PL_KAGOSHIMA] = { { UV_KAGOSHIMA_RAIL }, SC(KG_SIGN), -1.5f, { 106, 104, 108 }, { 88, 90, 96 } },
    [PL_OKINAWA] = { { UV_OKINAWA_RAIL }, SC(OK_SIGN), -1.2f, { 122, 146, 98 }, { 88, 124, 92 } },
    /* Pacific coast */
    [PL_YOKOHAMA] = { { UV_YOKOHAMA_RAIL }, SC(YK_SIGN), -0.8f, { 128, 92, 92 }, { 70, 66, 98 } },
    [PL_WANGAN] = { { UV_WANGAN_RAIL }, SC(WG_SIGN), -0.7f, { 92, 92, 108 }, { 58, 60, 84 } },
    [PL_HAMAMATSU] = { { UV_HAMAMATSU_RAIL }, SC(HM_SIGN), -1.4f, { 112, 134, 88 }, { 82, 108, 84 } },
};
/* a picture on the ground along `reach` segments, from x0 (height y0) to x1 (height y1) */
static int field_id; /* number of the segment being built */
static void field(int i, float x0, float y0, float x1, float y1, Uv t) {
    float a[3], b[3], c[3], d[3];
    at(&node[i], x0, y0, a); at(&node[i], x1, y1, b); at(&node[i + reach], x1, y1, c); at(&node[i + reach], x0, y0, d);
    Vtx *o = room(6);
    if (!o) return;
    Rgb k0 = glow_tint[i], k1 = glow_tint[i + reach];
    int half = (t.v0 - t.v1) / 2, v1 = t.v1 + (field_id & 1) * half, vm = v1 + reach * half; /* the picture is two segments long */
    o[0] = o[3] = vtx(a, k0, 255, t.u0, v1); o[1] = vtx(b, k0, 255, t.u1, v1);
    o[2] = o[4] = vtx(c, k1, 255, t.u1, vm); o[5] = vtx(d, k1, 255, t.u0, vm);
}
/* upright picture `len` segments long */
static void backdrop(int i, int len, float x, float y0, float y1, Uv t) {
    int k = field_id % len;
    Uv q = { (s16)(t.u0 + (t.u1 - t.u0) * k / len), t.v0, (s16)(t.u0 + (t.u1 - t.u0) * (k + reach) / len), t.v1 };
    panel_strip(i, x, y0, y1, q);
}
/* snow pushed against the rail, ragged towards the lanes */
static void snow_edge(int i, float x0, float x1, Uv t) {
    float a[3], b[3], c[3], d[3];
    at(&node[i], x0, 0.12f, a); at(&node[i], x1, 0.03f, b); at(&node[i + reach], x1, 0.03f, c); at(&node[i + reach], x0, 0.12f, d);
    pic(b, c, d, a, t, glow_tint[i], glow_tint[i + reach], 255);
}
static float edge; /* where the ground starts on the side being built, always positive */
static float hand; /* -1 left, 1 right */
static void stand(int mesh, float s, float off, float y) { add(mesh, s, hand * (edge + off), y, PLAIN); }

enum { SEA_BRIDGE_FROM = 96, SEA_BRIDGE_TO = 200, SEA_PYLON_1 = 112, SEA_PYLON_2 = 180 };
#define PYLON_TOP 44.0f
static bool on_bridge(int place, int k) { return place == PL_SEA && k >= SEA_BRIDGE_FROM && k < SEA_BRIDGE_TO; }
static float cable_y(float k) { /* height of the main cables along the bridge, k in segments */
    float a = SEA_PYLON_1, b = SEA_PYLON_2, m = (a + b) / 2, h = (b - a) / 2;
    if (k >= a && k <= b) return 4 + (PYLON_TOP - 4) * (k - m) * (k - m) / (h * h);
    float d = k < a ? (a - k) / (a - SEA_BRIDGE_FROM) : (k - b) / (SEA_BRIDGE_TO - b);
    return PYLON_TOP + (0.5f - PYLON_TOP) * d;
}
/* a thin upright ribbon between two places of the road */
static void ribbon(int i, int j, float x0, float y0, float x1, float y1, float thick, Rgb c) {
    float p[4][3];
    at(&node[i], x0, y0, p[0]); at(&node[j], x1, y1, p[1]); at(&node[j], x1, y1 + thick, p[2]); at(&node[i], x0, y0 + thick, p[3]);
    quad(p[0], p[1], p[2], p[3], tint(c, glow_tint[i]));
}
static void wires(int i, int k, float x, float y) { /* between two poles, 5 segments apart */
    if (i + 5 >= NODES || k + 5 >= LEG_LEN - TUNNEL_LEN) return;
    static const Rgb WIRE = { 40, 38, 62 };
    for (int w = 0; w < 2; w++) {
        float a = x + (w ? 0.9f : -0.9f), h = y + 9.0f;
        ribbon(i, i + 2, a, h, a, h - 0.55f, 0.05f, WIRE); ribbon(i + 2, i + 3, a, h - 0.55f, a, h - 0.55f, 0.05f, WIRE); ribbon(i + 3, i + 5, a, h - 0.55f, a, h, 0.05f, WIRE);
    }
}
static float clock_now; /* seconds, for what moves */
static void steam(int i, float x, float y);
#include "scenery_south.h"
#include "scenery_bay.h"
/* ground on one side; id is even or reach is 1 */
static void build_ground(int i, int place, int k, u32 zone) {
    if (in_south(place)) { south_ground(i, place, k, zone); return; }
    if (in_bay(place)) { bay_ground(i, place, k, zone); return; }
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    bool left = hand < 0;
    static const Rgb SEA_FAR = { 84, 108, 160 }, LAKE_FAR = { 104, 120, 170 }, DECK = { 150, 156, 182 }, STONE = { 132, 128, 142 };
    if ((place == PL_ITO && left) || (place == PL_SEA && (left || on_bridge(place, k)))) { /* the sea */
        bool deck = on_bridge(place, k);
        layer = L_WORLD;
        strip(i, e, deck ? -0.1f : -0.3f, e + hand * (deck ? 1.2f : 1.6f), deck ? -0.1f : -0.5f, deck ? DECK : l->verge);
        if (!deck) strip(i, e + hand * 1.6f, -0.5f, e + hand * 4, -9, STONE);
        strip(i, hand * 46, -9, hand * 190, -9, SEA_FAR);
        layer = L_PLACE;
        field(i, hand * (deck ? 6 : 10), -9, hand * 46, -9, place == PL_ITO ? UV(ITO_WAVES) : UV(SEA_WAVES));
        return;
    }
    bool lake = place == PL_FUJI && zone == 2 && !left;
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 2.6f, gy, l->verge);
    strip(i, e + hand * 27, gy, hand * 185, gy, lake ? LAKE_FAR : l->far);
    layer = L_PLACE;
    Uv g = place == PL_COUNTRY ? zone == 1 || zone == 2 ? UV(COUNTRY_RICE) : UV(COUNTRY_PADDY) : place == PL_FUJI ? lake ? UV(FUJI_LAKE) : zone == 0 ? UV(FUJI_TEA) : UV(FUJI_GRASS) :
           place == PL_TOWN ? UV(TOWN_YARD) : place == PL_HOKKAIDO ? UV(HOKKAIDO_SNOW) :
           place == PL_ITO ? UV(ITO_TERRACE) : place == PL_KYOTO ? zone == 0 ? UV(KYOTO_GRAVEL) : zone == 1 ? UV(KYOTO_PAVING) : UV(KYOTO_MOSS) : UV(SEA_GROVE);
    field(i, e + hand * 2.6f, gy, e + hand * 27, gy, g);
    /* edge of a forest, or the town behind */
    {
        if (place == PL_COUNTRY && zone == 1) backdrop(i, 4, e + hand * 12, gy, gy + 14, UV(COUNTRY_TREES));
        if (place == PL_COUNTRY && zone != 1) backdrop(i, 4, e + hand * 62, gy, gy + 13, UV(COUNTRY_TREES));
        if (place == PL_FUJI && zone == 1) backdrop(i, 4, e + hand * 13, gy, gy + 9, UV(FUJI_TREES));
        if (place == PL_TOWN) backdrop(i, 4, e + hand * 34, gy, gy + 11, UV(TOWN_ROOFS));
        if (place == PL_HOKKAIDO && zone == 1) backdrop(i, 4, e + hand * 13, gy, gy + 12, UV(HOKKAIDO_TREES));
        if (place == PL_HOKKAIDO && zone != 1) backdrop(i, 4, e + hand * 70, gy, gy + 11, UV(HOKKAIDO_TREES));
        if (place == PL_SEA) backdrop(i, 4, e + hand * 30, gy, gy + 14, UV(SEA_TREES));
        if (place == PL_ITO) backdrop(i, 4, e + hand * 32, gy, gy + 17, UV(ITO_TREES));
        if (place == PL_KYOTO) backdrop(i, 4, e + hand * 36, gy, gy + 13, UV(KYOTO_TREES));
    }
    if (place == PL_FUJI && !lake && zone != 1 && i < 22) backdrop(i, 2, e + hand * 1.4f, -0.9f, 1.5f, UV(FUJI_SUSUKI));
}
static void steam(int i, float x, float y) { /* over hot water */
    for (int k = 0; k < 3; k++) {
        float t = fmodf(clock_now * 0.22f + (float)k / 3, 1), e[3];
        at(&node[i], x + sinf(clock_now * 0.6f + (float)k * 2) * 0.5f, y + 3.4f * t, e);
        layer = L_SMOKE;
        sprite(e, 0.7f + 1.3f * t, 0.6f + 1.1f * t, (float)k, UV(PUFF), bio->fog, (int)(150 * (1 - t)));
    }
}
/* models on one side; q: dice of this segment */
static void build_roadside(int i, int id, float s, int place, int k, u32 zone, u32 q) {
    float gy = LAND[place].gy, more = (float)(q >> 4 & 7);
    int n = id + (hand > 0 ? 3 : 0);
    bool left = hand < 0;
    if (k < 4 || k > LEG_LEN - TUNNEL_LEN - 6) return; /* the hill of the tunnel stands there */
    if (in_south(place)) { south_roadside(i, id, s, place, k, zone, q); return; }
    if (in_bay(place)) { bay_roadside(i, id, s, place, k, zone, q); return; }
    switch (place) {
    case PL_COUNTRY:
        if (left && !(k % 5)) { stand(SC(POLE), s, 3.6f, gy); if (s < 90) { layer = L_WORLD; wires(i, k, hand * (edge + 3.6f), gy); } }
        if (zone == 1) { if (!(n % 3)) stand(SC(CO_CEDARS), s, 7.0f + more * 0.3f, gy); }
        else if (zone == 2) { if (!(n % 3)) stand(SC(CO_BAMBOO), s, 8.0f + more * 0.5f, gy); }
        else if (n % 20 == 9) stand(zone == 3 ? SC(CO_SHRINE) : SC(CO_KURA), s, 11, gy);
        else if (!(n % 7)) stand(q & 1 ? SC(CO_FARM) : SC(CO_FARM2), s, 18 + more, gy);
        else if (n % 20 == 4 && left) {
            float e[3];
            stand(SC(CO_VENDING), s, 5.4f, gy);
            at(&node[i], hand * (edge + 5.4f), gy + 1.2f, e);
            if (s > 2 && s < 150) glow(e, 2.6f, (Rgb){ 220, 226, 255 }, 120);
        }
        break;
    case PL_FUJI:
        if (zone == 1) { if (!(n % 3)) stand(SC(FU_PINES), s, 8.0f + more * 0.4f, gy); }
        else if (zone == 2 && !left) { if (n % 20 == 10) stand(SC(FU_TORII), s, 15, gy); }
        else if (n % 20 == 12) stand(SC(FU_RYOKAN), s, 17, gy);
        else if (zone == 0 && !(n % 5)) stand(SC(FU_FAN), s, 7 + more * 1.8f, gy);
        else if (n % 10 == 7) stand(q & 1 ? SC(FU_HUT) : SC(FU_PINE), s, 13 + more, gy);
        break;
    case PL_TOWN:
        if (left && !(k % 5)) { stand(SC(POLE), s, 3.2f, gy); if (s < 90) { layer = L_WORLD; wires(i, k, hand * (edge + 3.2f), gy); } }
        if (n % 4) break;
        if (n / 4 % 5 == 1) { stand(zone == 0 ? SC(TO_KONBINI) : zone == 1 ? SC(TO_SENTO) : zone == 2 ? SC(TO_PACHINKO) : SC(TO_TANK), s, zone == 3 ? 9 : 14, gy); break; }
        if (zone == 0 && !(n / 4 % 5)) stand(SC(TO_ARCH), s, 9, gy);
        stand(zone & 1 ? q & 1 ? SC(TO_HOME) : SC(TO_HOME2) : SC(TO_SHOPS), s, 13 + (zone & 1 ? more * 0.8f : 0), gy);
        break;
    case PL_HOKKAIDO:
        if (!(id % 6)) stand(SC(HO_ARROW), s, left ? 1.2f : 1.0f, -0.3f);
        if (zone == 1) { if (!(n % 3)) stand(SC(HO_FIRS), s, 8.0f + more * 0.4f, gy); }
        else if (zone == 2) { if (!(n % 3)) stand(SC(HO_BIRCHES), s, 8.0f + more * 0.8f, gy); }
        else if (n % 20 == 9) stand(SC(HO_BARN), s, 18, gy);
        else if (n % 10 == 3) stand(q & 1 ? SC(HO_HOUSE) : SC(HO_FIRS), s, 15 + more * 1.4f, gy);
        if (left && k % 90 == 60) stand(SC(HO_DEER), s, 1.6f, 0);
        break;
    case PL_SEA:
        if (on_bridge(place, k)) {
            if (n % 24 == 5) stand(SC(SE_BOAT), s, 34 + more * 5, -9);
            break;
        }
        if (left) {
            if (k == 60) stand(SC(SE_TORII), s, 34, -9.6f);
            else if (k == 84 || k == 214) stand(SC(SE_LIGHT), s, 26, -9);
            else if (n % 14 == 3) stand(SC(SE_BOAT), s, 22 + more * 4, -9);
            else if (n % 14 == 10) stand(SC(SE_RAFT), s, 20 + more * 2, -9);
            else if (n % 9 == 6) stand(SC(SE_PINE), s, 1.4f, -1.2f);
        } else if (!(n % 5)) stand(q & 1 ? SC(SE_HOUSES) : SC(SE_HOUSE), s, 11 + more * 0.8f, gy);
        else if (n % 10 == 3) stand(SC(SE_PINE), s, 5, gy);
        break;
    case PL_ITO:
        if (left) {
            if (n % 60 == 35) { /* yuzu bath of the capybaras, on a quay */
                float e[3];
                stand(SC(IT_CAPY), s, 7.4f, -0.1f);
                at(&node[i], -edge - 7.4f, 2.4f, e);
                if (s > 2 && s < 160) glow(e, 7, (Rgb){ 255, 206, 130 }, 90);
                if (s > 2 && s < 150) { steam(i, -edge - 5, 1.6f); steam(i, -edge - 10, 1.6f); }
            } else if (n % 60 >= 30 && n % 60 <= 36) break; /* nothing in front of it */
            else if (!(n % 6)) stand(SC(IT_PALM), s, 1.0f, -0.4f);
            else if (k == 84 || k == 190) stand(SC(SE_LIGHT), s, 26, -9);
            else if (n % 17 == 3) stand(SC(SE_BOAT), s, 24 + more * 4, -9);
            else if (n % 20 == 11) stand(SC(IT_FISH), s, 2.6f, -0.5f);
        } else if (n % 20 == 10) stand(zone & 1 ? SC(IT_HOTEL) : SC(IT_RYOKAN), s, 18, gy);
        else if (n % 20 == 1) stand(SC(IT_HOTEL2), s, 19, gy);
        else if (n % 20 == 15) {
            stand(SC(IT_BATH), s, 9, gy + 1.7f);
            if (s > 2 && s < 130) steam(i, edge + 9, gy + 2.6f);
        } else if (n % 20 == 5) stand(SC(SE_HOUSES), s, 11, gy);
        else if (n % 4 == 3) stand(SC(IT_PALMS), s, 4.6f, gy);
        break;
    case PL_KYOTO:
        if (zone == 1) { /* old streets */
            if (n % 20 == 0) stand(SC(KY_PAGODA), s, 26, gy);
            if (!(n % 3)) stand(q & 1 ? SC(KY_MACHIYA) : SC(KY_MACHIYA2), s, 9.5f, gy);
        } else if (zone == 2) { /* maples, a path under the gates */
            if (n % 20 == 10 || n % 20 == 13 || n % 20 == 16) stand(SC(KY_TORII), s, 6.5f, gy);
            else if (!(n % 4)) stand(SC(KY_MAPLES), s, 8 + more * 0.4f, gy);
        } else if (zone == 3) {
            if (n % 20 == 10) stand(SC(KY_PAGODA), s, 17, gy);
            else if (!(n % 5)) stand(q & 1 ? SC(KY_GINKGO) : SC(KY_MAPLE), s, 9 + more, gy);
            else if (n % 5 == 2) stand(SC(KY_LANTERN), s, 4, gy);
        } else if (n % 20 == 10) stand(SC(KY_TEMPLE), s, 17, gy);
        else if (n % 10 == 5) stand(SC(KY_MAPLE), s, 8 + more, gy);
        else if (n % 10 == 2) stand(SC(KY_LANTERN), s, 4, gy);
        break;
    }
}
/* everything along one segment outside the cities, apart from the road itself */
static void build_country(int i, int id, float s, int place, int k, float curve, const Biome *b) {
    const Land *l = &LAND[place];
    bool pair = i - (id & 1) >= BACK + 8; /* pieces of two segments start nearer than in the city: less to draw */
    u32 dice = hash_u32((u32)id * 2654435761u);
    field_id = id;
    reach = pair && i + 2 < NODES ? 2 : 1;
    if (!pair || !(id & 1)) {
        for (int side = -1; side <= 1; side += 2) {
            float f = (float)side;
            layer = L_WORLD;
            strip(i, f * 5.5f, 0.02f, f * 5.68f, 0.02f, b->line);
            if (!(id & 1)) strip(i, f * 1.8f - 0.08f, 0.02f, f * 1.8f + 0.08f, 0.02f, b->line);
            bool bend = fabsf(curve) > 0.0012f && curve * f < 0;
            if (bend && !(id & 1)) panel_strip(i, f * 7.3f, 0.95f, 1.7f, UV(WALL_BEND));
            if (place == PL_HOKKAIDO) { layer = L_PLACE; Uv t = UV(HOKKAIDO_DRIFT); snow_edge(i, f * 7.25f, f * 5.75f, t); }
            layer = L_PLACE;
            panel_strip(i, f * 7.25f, 0, 0.98f, l->rail);
            if (side > 0) panel_strip(i, 16.1f, 0, 0.98f, l->rail);
        }
        layer = L_WORLD;
        strip(i, 7.2f, 0.0f, 16.2f, 0.0f, (Rgb){ 56, 56, 86 });
        strip(i, 11.55f, 0.02f, 11.7f, 0.02f, (id & 1) ? (Rgb){ 56, 56, 86 } : b->line);
        for (hand = -1; hand <= 1; hand += 2) {
            edge = hand < 0 ? 7.2f : 16.2f;
            build_ground(i, place, k, hash_u32((u32)(id / ZONE_LEN) * 2 + (hand > 0) + 77) & 3);
        }
        if (on_bridge(place, k)) { /* main cables and what hangs from them */
            static const Rgb STEEL = { 196, 204, 224 };
            layer = L_WORLD;
            for (int c = 0; c < 2; c++) {
                float x = c ? 17.8f : -9.6f, y0 = cable_y((float)k), y1 = cable_y((float)(k + reach));
                ribbon(i, i + reach, x, y0, x, y1, 0.55f, STEEL);
                if (!(id & 1) && y0 > 2 && s < 170) {
                    float p[4][3];
                    at(&node[i], x - 0.05f, 0, p[0]); at(&node[i], x + 0.05f, 0, p[1]); at(&node[i], x + 0.05f, y0, p[2]); at(&node[i], x - 0.05f, y0, p[3]);
                    quad(p[0], p[1], p[2], p[3], tint(STEEL, glow_tint[i]));
                }
            }
        }
    }
    reach = 1;
    if (s < -10) return;
    for (hand = -1; hand <= 1; hand += 2) {
        edge = hand < 0 ? 7.2f : 16.2f;
        build_roadside(i, id, s, place, k, hash_u32((u32)(id / ZONE_LEN) * 2 + (hand > 0) + 77) & 3, hand < 0 ? dice : dice >> 12);
    }
    if (k == 24) add(l->sign, s, -10.6f, 0, PLAIN);
    if (place == PL_SEA && (k == SEA_PYLON_1 || k == SEA_PYLON_2)) add(SC(SE_PYLON), s, 0, 0, PLAIN);
}

/* ---- tunnel between two places -------------------------------------------------------------------------- */
#define TUBE_SIGHT 205.0f /* nothing is seen farther than this inside */
static const Rgb TUBE_FOG = { 74, 48, 44 };
static void build_tube(int i, int id, float s) {
    static const float SHAPE[8][2] = { { 7.75f, 4.4f }, { 7.75f, 6.6f }, { 7.16f, 9.33f }, { 5.48f, 11.64f }, { 2.97f, 13.19f }, { 0, 13.73f }, { 0, 0 }, { 0, 0 } };
    static const Rgb BAND[5] = { { 128, 118, 128 }, { 112, 102, 116 }, { 92, 84, 104 }, { 76, 70, 94 }, { 66, 62, 86 } }, SODIUM = { 255, 178, 92 }, LAMP = { 255, 226, 160 };
    bool pair = i - (id & 1) >= BACK + 4;
    reach = pair && i + 2 < NODES ? 2 : 1;
    layer = L_WORLD;
    if (!pair || !(id & 1)) for (int side = -1; side <= 1; side += 2) {
        float f = (float)side;
        strip(i, f * 5.5f, 0.02f, f * 5.68f, 0.02f, bio->line);
        if (!(id & 1)) strip(i, f * 1.8f - 0.08f, 0.02f, f * 1.8f + 0.08f, 0.02f, bio->line);
        panel_strip(i, f * 7.2f, 0, 0.98f, UV(WALL));
        strip(i, f * 7.2f, 0.98f, f * 7.75f, 0.98f, bio->wall_top);
        panel_strip(i, f * 7.75f, 0.98f, 4.4f, UV(TUBE));
        for (int k = 0; k < 5; k++) strip(i, f * SHAPE[k][0], SHAPE[k][1], f * SHAPE[k + 1][0], SHAPE[k + 1][1], BAND[k]);
    }
    reach = 1;
    if (!(id & 1) && s > -6) for (int side = -1; side <= 1; side += 2) { /* two rows of orange lamps */
        float f = (float)side, p[4][3], e[3];
        Node a = sample(s), c = sample(s + 2.2f);
        at(&a, f * 6.9f, 8.6f, p[0]); at(&a, f * 6.6f, 9.1f, p[1]); at(&c, f * 6.6f, 9.1f, p[2]); at(&c, f * 6.9f, 8.6f, p[3]);
        layer = L_WORLD;
        quad(p[0], p[1], p[2], p[3], LAMP);
        if (s > 3 && s < 110) { at(&a, f * 6.6f, 8.8f, e); glow(e, 1.3f, SODIUM, 130); }
    }
}
/* its front, with the hill; the other opening is dark */
static void build_mouth(float s) {
    static const Rgb BLACK = { 34, 28, 46 };
    if (s < -4) return;
    add(SC(PORTAL), s, 0, 0, PLAIN);
    Node n = sample(s + 1.5f);
    float p[4][3];
    at(&n, 7.9f, -1, p[0]); at(&n, 17.5f, -1, p[1]); at(&n, 17.5f, 11.5f, p[2]); at(&n, 7.9f, 11.5f, p[3]);
    layer = L_WORLD;
    quad(p[0], p[1], p[2], p[3], BLACK);
}
/* water between the buildings of Osaka */
static void canal(int i, int id) {
    field_id = id;
    layer = L_PLACE;
    field(i, -7.6f, -6.9f, -30, -6.9f, UV(OSAKA_CANAL));
    field(i, 16.2f, -6.9f, 38, -6.9f, UV(OSAKA_CANAL));
    layer = L_WORLD;
}
static void street_lamps(int i, float s, float y, float x0, const Biome *b) {
    static const Rgb SODIUM = { 255, 178, 92 };
    float lit = b->warm[0] < 0.2f ? 0.45f : 1; /* pale in the morning */
    Pose flip = PLAIN;
    flip.yaw = 3.1415927f;
    add(M_LAMP, s, x0, y, PLAIN); add(M_LAMP, s, -x0, y, flip);
    for (int side = -1; side <= 1; side += 2) {
        float e[3], x = (float)side * (x0 - 2.2f), fade = s < 150 ? 1 : (236 - s) / 86;
        at(&node[i], x, y + 7.2f, e);
        if (fade <= 0) continue;
        if (s > 1) glow(e, 1.5f, SODIUM, (int)(210 * fade * lit));
        layer = L_BEAM;
        if (s < 110) lay(s - 8, s + 8, x - 3.4f, x + 3.4f, 0.03f, UV(POOL), SODIUM, (int)(64 * lit * (s < 60 ? 1 : (110 - s) / 50)), 2);
    }
}
/* the darkness at the end of what can be seen, and the outside coming out of it near the exit */
static void build_tube_end(void) {
    if (tube_to <= tube_from || tube_to < 8) return;
    bool closed = tube_to > TUBE_SIGHT;
    if (closed && tube_from >= TUBE_SIGHT) return;
    float a = closed ? 1 : (tube_to - 50) / (TUBE_SIGHT - 50), p[4][3];
    if (a <= 0) return;
    Node n = sample(closed ? TUBE_SIGHT : tube_to);
    at(&n, -9, -1, p[0]); at(&n, 9, -1, p[1]); at(&n, 9, 15, p[2]); at(&n, -9, 15, p[3]);
    layer = closed ? L_WORLD : L_SHADOW;
    Rgb f = out->fog;
    if (closed) quad(p[0], p[1], p[2], p[3], f);
    else {
        Vtx *o = room(6);
        if (o) {
            int u = VIEW_WHITE[0], v = VIEW_WHITE[1], k = (int)(255 * a);
            o[0] = o[3] = vtx(p[0], f, k, u, v); o[1] = vtx(p[1], f, k, u, v); o[2] = o[4] = vtx(p[2], f, k, u, v); o[5] = vtx(p[3], f, k, u, v);
        }
    }
}

/* ---- rain and snow: a few things close to the camera, worked out from the clock ------------------------------ */
static void build_weather(const Game *g) {
    if (now.time != TM_STORM || in_tube(1)) return;
    bool snow = now.place == PL_HOKKAIDO;
    float v = game_velocity(g), t = g->state_time;
    if (g->state != ST_PLAY) v = 0;
    for (int k = 0; k < (snow ? 90 : 70); k++) {
        u32 q = hash_u32((u32)k + 3000);
        float speed = snow ? 1.6f + 0.1f * (float)(q & 7) : 19, H = snow ? 9 : 11, deep = 34;
        float s = fmodf((float)(q >> 3 & 1023) * 0.0332f + deep * 9000 - g->dist, deep) + 1;
        float y = H - fmodf((float)(q >> 13 & 255) * 0.043f + t * speed, H), x = ((float)(q >> 21 & 1023) / 1023 - 0.5f) * (10 + s * 1.3f) + g->x * 0.7f;
        if (in_tube(s)) continue;
        Node n = sample(s);
        float e[3];
        if (snow) {
            x += sinf(t * 1.3f + (float)k) * 0.7f;
            at(&n, x, y, e);
            layer = L_SMOKE;
            float r = 0.05f + 0.012f * (float)(q & 3) + s * 0.002f;
            sprite(e, r, r, (float)k, UV(PUFF), (Rgb){ 255, 255, 255 }, 240);
        } else {
            Node m = sample(s + 0.018f * v + 0.05f);
            float p[4][3], w = 0.014f + s * 0.0014f;
            at(&n, x - w, y, p[0]); at(&n, x + w, y, p[1]); at(&m, x + w, y + 0.9f, p[2]); at(&m, x - w, y + 0.9f, p[3]);
            layer = L_GLOW;
            pic(p[0], p[1], p[2], p[3], UV(STREAK), (Rgb){ 168, 186, 226 }, (Rgb){ 168, 186, 226 }, 185);
        }
    }
}
