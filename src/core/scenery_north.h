/* Part of view.c, included by scenery.h: the roadside of Himeji, Nagoya, Morioka and Hakodate. Everything is placed from
 * `edge`, the border of the road on the side being built, so the number of lanes does not matter here. */
static bool is_north(int place) { return place >= PL_HIMEJI && place <= PL_HAKODATE; }
static bool north_snow(int place) { return place == PL_MORIOKA || place == PL_HAKODATE; } /* what falls in TM_STORM */

#define HARBOUR_Y -5.0f /* height of the water in Hakodate */
/* ground on one side; id is even or reach is 1 */
static void north_ground(int i, int place, int k, u32 zone) {
    static const Rgb STONE = { 150, 146, 160 }, SHORE = { 116, 112, 132 }, BAY = { 58, 74, 124 };
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    (void)k;
    if (place == PL_HAKODATE && hand < 0) { /* the harbour */
        layer = L_WORLD;
        strip(i, e, -0.1f, e - 3.4f, -0.2f, SHORE);
        strip(i, e - 3.4f, -0.2f, e - 3.6f, HARBOUR_Y, STONE);
        strip(i, e - 40, HARBOUR_Y, e - 185, HARBOUR_Y, BAY);
        layer = L_PLACE;
        field(i, e - 3.6f, HARBOUR_Y, e - 40, HARBOUR_Y, UV(HAKODATE_HARBOUR));
        return;
    }
    bool moat = place == PL_HIMEJI && zone == 0;
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 2.6f, moat ? gy + 0.4f : gy, moat ? STONE : l->verge);
    strip(i, e + hand * 27, gy, hand * 185, gy, l->far);
    layer = L_PLACE;
    float y = moat ? gy - 0.8f : gy;
    Uv g = place == PL_HIMEJI ? moat ? UV(HIMEJI_MOAT) : zone == 2 ? UV(HIMEJI_STREET) : UV(HIMEJI_LAWN) :
           place == PL_NAGOYA ? zone == 2 ? UV(NAGOYA_LOT) : UV(NAGOYA_AVENUE) :
           place == PL_MORIOKA ? zone == 0 ? UV(MORIOKA_ORCHARD) : zone == 3 ? UV(MORIOKA_STONES) : UV(MORIOKA_MEADOW) : UV(HAKODATE_QUAY);
    field(i, e + hand * 2.6f, y, e + hand * 27, y, g);
    if (place == PL_HIMEJI) {
        if (moat) backdrop(i, 4, e + hand * 24, y - 0.2f, y + 7.4f, UV(HIMEJI_WALL));
        if (zone == 2) backdrop(i, 6, e + hand * 27, gy, gy + 7.5f, UV(HIMEJI_CASTLETOWN));
        else backdrop(i, 4, e + hand * (moat ? 27.5f : 34), moat ? gy + 4 : gy, moat ? gy + 12.5f : gy + 10, UV(HIMEJI_TREES));
        if (zone == 1 && i < 20) backdrop(i, 2, e + hand * 1.7f, gy + 0.3f, gy + 2.8f, UV(HIMEJI_SHRUB));
    }
    if (place == PL_NAGOYA) {
        backdrop(i, 10, e + hand * 52, gy, gy + 22, UV(NAGOYA_CITY));
        if (zone == 2) backdrop(i, 4, e + hand * 9, gy, gy + 3.8f, UV(NAGOYA_NEWCARS));
    }
    if (place == PL_MORIOKA) {
        bool wood = zone == 1;
        if (wood && i < 20) backdrop(i, 2, e + hand * 1.7f, gy + 0.3f, gy + 3.0f, UV(MORIOKA_SHRUB));
        backdrop(i, 4, e + hand * (wood ? 13 : 56), gy, gy + (wood ? 12 : 10), UV(MORIOKA_TREES));
        if (zone == 2) backdrop(i, 1, e + hand * 4.4f, gy, gy + 1.7f, UV(MORIOKA_FENCE));
    }
    if (place == PL_HAKODATE) backdrop(i, 10, e + hand * 36, gy, gy + 18, UV(HAKODATE_SLOPE));
    if (place == PL_HAKODATE && zone == 3 && i < 20) backdrop(i, 2, e + hand * 1.7f, gy, gy + 2.6f, UV(HAKODATE_SHRUB));
}
static void north_glow(int i, float s, float off, float y, float r, Rgb c, int alpha) { /* light of a thing `off` metres from the road */
    float e[3];
    if (s < 2 || s > 200) return;
    if (now.time == TM_DAWN || now.time == TM_DUSK) alpha = alpha * 2 / 5; /* lamps are pale before the night */
    at(&node[i], hand * (edge + off), y, e);
    glow(e, r, c, s < 130 ? alpha : (int)((float)alpha * (200 - s) / 70));
}
/* ---- one sight of its own for each place. `s` is a fixed point of the road: what moves follows the car's approach to it, */
/* so it is always seen at its best, at any speed, and a pause freezes it */
static float approach(float s) { float t = (225 - s) / 225; return t < 0 ? 0 : t > 1 ? 1 : t; }
static void across(int mesh, float s, float x, float y, float size, float roll) { /* x: from the middle of the road */
    Pose p = PLAIN;
    p.sx = p.sy = p.sz = size; p.roll = roll;
    add(mesh, s, x, y, p);
}
static void herons(float s) { /* the white birds whose name the castle bears cross the road */
    float t = approach(s);
    static const s8 V[7][2] = { { 0, 0 }, { -4, 2 }, { -5, -2 }, { -9, 4 }, { -10, -3 }, { -14, 5 }, { -16, -4 } };
    for (int k = 0; k < 7; k++) {
        bool up = fmodf(clock_now * 2.6f + (float)k * 0.37f, 1) < 0.5f;
        across(up ? SC(HX_FLY) : SC(HX_FLY2), s + (float)V[k][1] * 1.6f, -44 + 84 * t + (float)V[k][0], 11.5f + 5 * t + sinf(clock_now * 1.7f + (float)k) * 0.5f + (float)(k % 3), 1.25f, 0);
    }
}
static void airship(int i, float s) { /* it wishes the town good night */
    float t = approach(s), x = 26 - 40 * t, y = 27 - 8 * t, e[3];
    across(SC(NX_BLIMP), s, x, y + sinf(clock_now * 0.6f) * 0.5f, 1.05f, 0.05f);
    if (s < 2 || s > 220) return;
    at(&node[i], x, y, e);
    glow(e, 17, (Rgb){ 150, 190, 255 }, 60);
}
static void star_train(int i, float s) { /* the night train of an old tale of this country, on its way through the stars */
    float t = approach(s);
    for (int k = 0; k < 6; k++) {
        float x = -78 + 150 * t - (float)k * 12.2f, u = x / 60, y = 25 + 7 * sinf(u * 1.3f), e[3];
        across(k ? SC(MX_CARRIAGE) : SC(MX_LOCO), s, x, y, 1.15f, -0.152f * cosf(u * 1.3f));
        if (s < 2 || s > 215) continue;
        at(&node[i], x, y - 1, e);
        glow(e, 9, (Rgb){ 255, 214, 140 }, 46);
        if (k == 0) { at(&node[i], x + 6.4f, y + 1.4f, e); glow(e, 6, (Rgb){ 255, 246, 206 }, 190); }
        for (int j = 0; j < 3; j++) { /* star dust left on the way */
            float d = fmodf(clock_now * 0.5f + (float)(k * 3 + j) * 0.37f, 1);
            at(&node[i], x - 5 - 4 * d + (float)j * 3, y - 2.2f - 5 * d, e);
            glow(e, 0.9f, (Rgb){ 190, 220, 255 }, (int)(220 * (1 - d)));
        }
    }
}
static void ropeway(int i, float s) { /* over the road, from the harbour to the top of the mountain */
    static const Rgb WIRE = { 40, 38, 62 };
    float t = approach(s), y0 = 13.5f, y1 = 20.2f, x0 = -70, x1 = edge + 15;
    for (int k = 0; k < 4; k++) { /* it sags between its masts */
        float a = (float)k / 4, b = (float)(k + 1) / 4;
        ribbon(i, i, x0 + (x1 - x0) * a, y0 + (y1 - y0) * a - 9 * a * (1 - a), x0 + (x1 - x0) * b, y0 + (y1 - y0) * b - 9 * b * (1 - b), 0.2f, WIRE);
    }
    for (int k = 0; k < 2; k++) {
        float a = k ? 0.95f - 0.62f * t : 0.12f + 0.66f * t, x = x0 + (x1 - x0) * a, y = y0 + (y1 - y0) * a - 9 * a * (1 - a) - 3.1f, e[3];
        across(SC(KX_CABIN), s + (k ? 1.6f : -1.6f), x, y, 1.05f, 0);
        if (s < 2 || s > 200) continue;
        at(&node[i], x, y, e);
        glow(e, 5, (Rgb){ 255, 214, 140 }, 70);
    }
}
/* models on one side; n: segment, not the same on both sides; k: segment in the leg; more: 0 to 7 by chance */
static void north_roadside(int i, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    static const Rgb WARM = { 255, 206, 130 }, SQUID = { 176, 226, 255 }, PINK = { 255, 120, 170 };
    float gy = LAND[place].gy;
    bool left = hand < 0, clear = left && k > 13 && k < 26; /* the road sign stands there */
    int m = n % ZONE_LEN; /* place in the zone, more or less */
    u32 here = hash_u32((u32)(n / ZONE_LEN) + 11);
    switch (place) {
    case PL_HIMEJI: {
        static const s16 SHOPS[4] = { SC(HX_SHOP), SC(HX_SHOP2), SC(HX_SAKE), SC(HX_SHOP) };
        if (!left && (k == 84 || k == 190)) herons(s);
        if (k == (left ? 62 : 150)) { stand(SC(HI_KEEP), s, 46, gy + 5); break; }
        if (zone == 0) { /* moat */
            if (m == 6) stand(SC(HI_TURRET), s, 24, gy - 1);
            else if (m == 15) stand(SC(HI_GATE), s, 23.5f, gy);
            else if (m == 11) stand(SC(HI_HERONS), s, 6 + more * 0.5f, gy - 0.9f);
            else if (!(n % 4) && !clear) stand_as(n % 8 ? SC(HX_WEEP) : SC(HI_SAKURA), s, 2.4f, gy + 0.4f, grown(q), 0);
        } else if (zone == 1) { /* an evening under the trees */
            if (m == 4 || m == 14) { stand(SC(HX_PICNIC), s, 8, gy); north_glow(i, s, 8, gy + 3, 6, WARM, 80); }
            else if (m % 3 == 0 && m != 3 && m != 15) stand_as(SC(HX_GROVE), s, 11 + more * 0.6f, gy, grown(q), 0);
            else if (m % 6 == 1 && !clear) { stand(SC(HX_STONE), s, 4.2f, gy); north_glow(i, s, 4.2f, gy + 2.6f, 2, WARM, 120); }
        } else if (zone == 2) { /* merchants */
            if (m % 3 == 0) stand(SHOPS[(here + (u32)m / 3) & 3], s, 11, gy), north_glow(i, s, 7, gy + 1.8f, 6, WARM, 46);
            else if (m % 6 == 1) { stand(SC(HI_LAMPS), s, 4.4f, gy); north_glow(i, s, 4.4f, gy + 3.6f, 4, WARM, 70); }
            else if (m == 11) stand_as(SC(HI_SAKURA), s, 5, gy, 0.8f, 0);
        } else { /* gardens of the samurai */
            if (m == 10) stand(SC(HX_TEA), s, 14, gy + 0.2f), north_glow(i, s, 14, gy + 2.4f, 8, WARM, 60);
            else if (m == 4) stand(SC(HX_PAGODA), s, 17, gy);
            else if (m == 8 || m == 12) { stand(SC(HX_STONE), s, 3.6f, gy); north_glow(i, s, 3.6f, gy + 2.6f, 2, WARM, 120); }
            else if (m % 2 == 0) stand(SC(HX_GWALL), s, 4.8f, gy);
            else if (m != 9 && m != 11 && m != 5 && m != 3) stand_as(m % 4 == 1 ? SC(HX_PINE) : SC(HI_SAKURA), s, 9 + more * 0.6f, gy, grown(q), 0);
        }
        break;
    }
    case PL_NAGOYA:
        if (!left && k == 120) airship(i, s);
        if (k == (left ? 176 : 56)) { stand(SC(NA_TOWER), s, 27, gy); break; }
        if (k > (left ? 172 : 52) && k < (left ? 180 : 60)) break; /* nothing against its legs */
        if (zone == 0) { /* avenue */
            if (m == 10) { stand(SC(NA_UFO), s, 17, gy); north_glow(i, s, 17, gy + 7.6f, 15, SQUID, 80); }
            else if (m == 16) { stand(SC(NA_SHACHI), s, 11, gy); north_glow(i, s, 11, gy + 6, 11, WARM, 80); }
            else if (m == 5 || m == 13) stand(SC(NX_GLASS), s, 27, gy);
            else if (m == 1) stand(SC(NA_OFFICE), s, 24, gy);
            else if (m == 3 || m == 7) stand_as(SC(NA_TREE), s, 4.6f, gy, grown(q), 0);
            else if ((m == 0 || m == 8 || m == 12 || m == 19) && !clear) { stand(SC(NX_BED), s, 3.8f, gy); north_glow(i, s, 3.8f, gy + 4.9f, 2.4f, WARM, 130); }
        } else if (zone == 1) { /* every floor a restaurant */
            if (m % 4 == 0) stand(((u32)m / 4 + here) % 3 == 0 ? SC(NX_PRAWN) : ((u32)m / 4 + here) % 3 == 1 ? SC(NX_BARS) : SC(NA_FOOD), s, 13, gy), north_glow(i, s, 9, gy + 3, 8, m & 4 ? PINK : WARM, 50);
            else if (m % 8 == 2) stand_as(SC(NA_TREE), s, 3.8f, gy, 0.86f, 0);
            else if (m % 8 == 6) parked(s, 5, gy, q, 0);
            else if (m % 8 == 3 && s < 150) stand(SC(NA_OFFICE2), s, 33, gy);
        } else if (zone == 2) { /* the works */
            if (m == 10) stand(SC(NA_WORKS), s, 26, gy);
            else if (m == 3) stand(SC(NA_CHIMNEYS), s, 30, gy);
            else if (m == 16) stand(SC(NX_CRANE), s, 19, gy);
            else if (m == 6 || m == 13) parked(s, 5, gy, q, 1.2f);
        } else { /* the covered shopping street and its cat */
            if (m == 2) stand(SC(NX_ARCADE), s, 9.5f, gy), north_glow(i, s, 8, gy + 4, 10, WARM, 80);
            else if (m == 7 || m == 11) stand(SC(NX_ROW), s, 8.4f, gy), north_glow(i, s, 5, gy + 1.6f, 6, m == 7 ? PINK : WARM, 60);
            else if (m == 15) { stand(SC(NX_CAT), s, 8, gy); north_glow(i, s, 8, gy + 6, 10, WARM, 80); }
            else if (m == 19) stand(SC(NX_BARS), s, 13, gy);
            else if ((m == 5 || m == 13) && s < 150) stand(SC(NA_OFFICE2), s, 30, gy);
        }
        break;
    case PL_MORIOKA:
        if (!left && k == 110) star_train(i, s);
        if (zone == 0) { /* orchard at harvest */
            if (m == 10) { stand(SC(MO_STALL), s, 5.6f, gy); north_glow(i, s, 5.6f, gy + 2.4f, 4.5f, WARM, 90); }
            else if (m == 4 || m == 15) stand(SC(MX_PICK), s, 6.4f, gy);
            else if (m % 3 == 0) stand_as(SC(MO_APPLES), s, 10 + (float)(m / 3 & 1) * 6, gy, grown(q), 0);
            else if (m == 7 || m == 13) parked(s, 6, gy, 2, 1.4f);
        } else if (zone == 1) { /* golden larches, a hut */
            if (m == 9) { stand(SC(MX_CABIN), s, 9.5f, gy); north_glow(i, s, 9.5f, gy + 1.6f, 5, WARM, 70); if (s > 2 && s < 140) steam(i, hand * (edge + 9.5f) + 2.2f, gy + 6.4f); }
            else if (m % 2 == 0 && m != 8 && m != 10) stand_as(SC(MX_LARCHES), s, 7.5f + more * 0.4f, gy, grown(q), 0);
        } else if (zone == 2) { /* ranch at the foot of the volcano */
            if (m == 5) stand(SC(MX_BARN), s, 17, gy), north_glow(i, s, 17, gy + 3, 8, WARM, 60);
            else if (m == 1 || m == 13) stand(SC(MO_HORSES), s, 8 + more * 0.3f, gy);
            else if (m == 9 || m == 17) stand(SC(MX_HAY), s, 8 + more * 0.6f, gy);
            else if (m == 15 || m == 11) stand_as(SC(MX_LARCHES), s, 27, gy, grown(q), 0);
        } else { /* the old town */
            if (m == 3 || m == 17) stand(SC(MX_ROW), s, 8.6f, gy), north_glow(i, s, 5, gy + 1.8f, 6, WARM, 56);
            else if (m == 10) stand(SC(MO_BANK), s, 15, gy);
            else if (m == 7 && !clear) { stand(SC(MO_KETTLE), s, 6.6f, gy); if (s > 2 && s < 140) steam(i, hand * (edge + 6.6f) + 4.2f, gy + 5.6f); }
            else if (m == 13) stand(SC(MX_CASTLE), s, 11, gy);
            else if ((m == 5 || m == 15) && s < 150) stand(SC(MO_SOBA), s, 27, gy);
        }
        break;
    case PL_HAKODATE:
        if (!left && k == 128) { stand(SC(KX_PYLON), s, 15, gy); ropeway(i, s); break; }
        if (left) {
            if (n % 80 == 50) { stand(SC(KX_LIGHT), s, 17, HARBOUR_Y + 3); north_glow(i, s, 17, HARBOUR_Y + 14.8f, 14, WARM, 170); }
            else if (n % 40 == 12) stand(SC(KX_PIER), s, 3.4f, -0.2f);
            else if (n % 16 == 6) { stand(SC(HK_SQUIDBOAT), s, 15 + more * 1.6f, HARBOUR_Y); north_glow(i, s, 15 + more * 1.6f, HARBOUR_Y + 5, 11, SQUID, 150); }
            else if (n % 16 == 14) { stand(SC(HK_SQUIDBOAT), s, 42 + more * 4, HARBOUR_Y); north_glow(i, s, 42 + more * 4, HARBOUR_Y + 5, 13, SQUID, 120); }
            else if (!(n % 6)) { stand(SC(HK_LAMP), s, 2.4f, -0.2f); north_glow(i, s, 2.4f, 3.6f, 1.7f, WARM, 150); }
            break;
        }
        if (zone == 0) { /* warehouses */
            if (m % 5 == 0) stand(SC(HK_BRICKS), s, 17, gy);
            else if (m % 5 == 3) { stand(SC(HK_LAMP), s, 2.6f, gy); north_glow(i, s, 2.6f, gy + 3.8f, 1.7f, WARM, 150); }
            else if (m == 2 || m == 12) stand_as(SC(KX_ROWAN), s, 5, gy, grown(q), 0);
            else if (m == 6 || m == 7 || m == 16) parked(s, 5.4f, gy, q, 1.3f);
        } else if (zone == 1) { /* houses of the open port */
            static const s16 HOMES[4] = { SC(KX_HOME), SC(KX_CAFE), SC(KX_CANDY), SC(KX_HOME) };
            if (m % 3 == 0) stand(HOMES[(here + (u32)m / 3) & 3], s, 11 + more * 0.3f, gy), north_glow(i, s, 7, gy + 1.8f, 5, WARM, 50);
            else if (m == 10) stand(SC(HK_TRAM), s, 3.6f, gy);
            else if (m == 5 || m == 16) stand_as(SC(KX_ROWAN), s, 4.6f, gy, 0.8f, 0);
            else if (m % 6 == 1 && s < 130) stand(HOMES[(here + (u32)m / 6 + 1) & 3], s, 27, gy + 3);
        } else if (zone == 2) { /* market */
            if (m == 4 || m == 14) stand(SC(KX_CRAB), s, 12, gy), north_glow(i, s, 8, gy + 2.4f, 8, WARM, 70);
            else if (m == 9) stand(SC(HK_MARKET), s, 12, gy);
            else if (m == 7 || m == 11 || m == 17) stand(SC(KX_DRY), s, 5.4f, gy);
            else if (m == 1 || m == 19) stand(SC(HK_BRICKS), s, 24, gy);
        } else { /* churches on the hill */
            if (m == 6) stand(SC(HK_CHURCH), s, 14, gy), north_glow(i, s, 14, gy + 5, 13, WARM, 46);
            else if (m == 14) stand(SC(HK_HALL), s, 16, gy);
            else if (m == 1 || m == 10 || m == 18) stand(m == 10 ? SC(KX_CAFE) : SC(KX_HOME), s, 14, gy);
            else if (m % 4 == 0) stand_as(SC(KX_ROWANS), s, 9 + more * 0.5f, gy, grown(q), 0);
            else if (m % 5 == 2) { stand(SC(HK_LAMP), s, 3.4f, gy); north_glow(i, s, 3.4f, gy + 3.8f, 1.7f, WARM, 150); }
        }
        break;
    }
}
