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
    bool moat = place == PL_HIMEJI && (zone == 0 || zone == 3);
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 2.6f, moat ? gy + 0.4f : gy, moat ? STONE : l->verge);
    strip(i, e + hand * 27, gy, hand * 185, gy, l->far);
    layer = L_PLACE;
    float y = moat ? gy - 0.8f : gy;
    Uv g = place == PL_HIMEJI ? moat ? UV(HIMEJI_MOAT) : zone == 1 ? UV(HIMEJI_LAWN) : UV(HIMEJI_STREET) :
           place == PL_NAGOYA ? zone == 2 ? UV(NAGOYA_LOT) : UV(NAGOYA_AVENUE) :
           place == PL_MORIOKA ? zone == 0 || zone == 3 ? UV(MORIOKA_ORCHARD) : UV(MORIOKA_MEADOW) : UV(HAKODATE_QUAY);
    field(i, e + hand * 2.6f, y, e + hand * 27, y, g);
    if (place == PL_HIMEJI) {
        if (moat) backdrop(i, 4, e + hand * 24, y - 0.2f, y + 7.4f, UV(HIMEJI_WALL));
        backdrop(i, 4, e + hand * (moat ? 27.5f : 34), moat ? gy + 4 : gy, moat ? gy + 12.5f : gy + 10, UV(HIMEJI_TREES));
    }
    if (place == PL_NAGOYA) {
        backdrop(i, 10, e + hand * 52, gy, gy + 22, UV(NAGOYA_CITY));
        if (zone == 2) backdrop(i, 4, e + hand * 9, gy, gy + 3.8f, UV(NAGOYA_NEWCARS));
    }
    if (place == PL_MORIOKA) {
        bool wood = zone == 1;
        backdrop(i, 4, e + hand * (wood ? 13 : 56), gy, gy + (wood ? 12 : 10), UV(MORIOKA_TREES));
        if (zone == 2) backdrop(i, 1, e + hand * 4.4f, gy, gy + 1.7f, UV(MORIOKA_FENCE));
    }
    if (place == PL_HAKODATE) backdrop(i, 10, e + hand * 36, gy, gy + 18, UV(HAKODATE_SLOPE));
}
static void north_glow(int i, float s, float off, float y, float r, Rgb c, int alpha) { /* light of a thing `off` metres from the road */
    float e[3];
    if (s < 2 || s > 200) return;
    if (now.time == TM_DAWN || now.time == TM_DUSK) alpha = alpha * 2 / 5; /* lamps are pale before the night */
    at(&node[i], hand * (edge + off), y, e);
    glow(e, r, c, s < 130 ? alpha : (int)((float)alpha * (200 - s) / 70));
}
/* models on one side; n: segment, not the same on both sides; k: segment in the leg; more: 0 to 7 by chance */
static void north_roadside(int i, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    static const Rgb WARM = { 255, 206, 130 }, SQUID = { 176, 226, 255 };
    float gy = LAND[place].gy;
    bool left = hand < 0;
    int m = n % 20; /* place in the zone, more or less */
    switch (place) {
    case PL_HIMEJI:
        if (k == (left ? 62 : 150)) { stand(SC(HI_KEEP), s, 46, gy + 5); break; }
        if (zone == 0 || zone == 3) { /* moat */
            if (m == 6) stand(SC(HI_TURRET), s, 24, gy - 1);
            else if (m == 15 && zone) stand(SC(HI_GATE), s, 23.5f, gy);
            else if (m == 11) stand(SC(HI_HERONS), s, 6 + more * 0.5f, gy - 0.9f);
            else if (!(n % 4) && !(left && k > 13 && k < 26)) stand(SC(HI_SAKURA), s, 2.2f, gy + 0.4f);
        } else if (zone == 1) {
            if (m == 10) stand(SC(HI_LAMPS), s, 5, gy);
            else if (!(n % 3) && !(left && k > 13 && k < 26)) stand(SC(HI_SAKURAS), s, 7.5f + more * 0.9f, gy);
        } else {
            if (!(n % 3)) stand(q & 1 ? SC(HI_SHOP) : SC(HI_SHOP2), s, 11, gy);
            else if (n % 6 == 1) { stand(SC(HI_LAMPS), s, 4.4f, gy); north_glow(i, s, 4.4f, gy + 3.6f, 4, WARM, 70); }
        }
        break;
    case PL_NAGOYA:
        if (k == (left ? 176 : 56)) { stand(SC(NA_TOWER), s, 27, gy); break; }
        if (k > (left ? 172 : 52) && k < (left ? 180 : 60)) break; /* nothing against its legs */
        if (zone == 0) { /* avenue */
            if (m == 10) { stand(SC(NA_UFO), s, 17, gy); north_glow(i, s, 17, gy + 7.6f, 15, SQUID, 80); }
            else if (n % 4 == 3 && m != 7 && m != 11) stand(SC(NA_TREE), s, 4.4f, gy);
            else if (m == 2 || m == 18) stand(SC(NA_OFFICE), s, 24, gy);
        } else if (zone == 1) {
            if (!(n % 4)) stand(q & 1 ? SC(NA_FOOD) : SC(NA_OFFICE2), s, 14, gy);
            else if (n % 4 == 2) stand(SC(NA_TREE), s, 3.8f, gy);
        } else if (zone == 2) {
            if (m == 10) stand(SC(NA_WORKS), s, 26, gy);
            else if (m == 3) stand(SC(NA_CHIMNEYS), s, 30, gy);
        } else {
            if (m == 10) { stand(SC(NA_SHACHI), s, 11, gy); north_glow(i, s, 11, gy + 6, 11, WARM, 80); }
            else if (n % 5 == 4) stand(q & 1 ? SC(NA_OFFICE) : SC(NA_OFFICE2), s, 28, gy);
            else if (m == 2 || m == 17) stand(SC(NA_TREE), s, 4.4f, gy);
        }
        break;
    case PL_MORIOKA:
        if (zone == 0) { /* orchard */
            if (m == 10) { stand(SC(MO_STALL), s, 5.6f, gy); north_glow(i, s, 5.6f, gy + 2.4f, 4.5f, WARM, 90); }
            else if (!(n % 3) && m != 9 && m != 11) stand(SC(MO_APPLES), s, 9 + (float)(n / 3 & 1) * 7, gy);
            else if (n % 3 == 1 && m != 9 && m != 11) stand(SC(MO_APPLE), s, 5.4f, gy);
        } else if (zone == 1) { if (!(n % 3)) stand(SC(MO_LARCHES), s, 7.5f + more * 0.4f, gy); }
        else if (zone == 2) { /* pasture */
            if (n % 10 == 4) stand(SC(MO_HORSES), s, 7.5f + more * 0.3f, gy);
            else if (m == 11) stand(SC(MO_FARM), s, 21, gy);
            else if (m == 18) stand(SC(MO_LARCHES), s, 18, gy);
        } else {
            if (m == 10) stand(SC(MO_BANK), s, 15, gy);
            else if (m == 4 && !(left && k > 13 && k < 30)) { stand(SC(MO_KETTLE), s, 7, gy); if (s > 2 && s < 140) steam(i, hand * (edge + 7) + 4.2f, gy + 5.6f); }
            else if (m == 16) stand(SC(MO_SOBA), s, 13, gy);
            else if (n % 4 == 1) stand(SC(MO_APPLE), s, 9 + more, gy);
        }
        break;
    case PL_HAKODATE:
        if (left) {
            if (n % 16 == 6) { stand(SC(HK_SQUIDBOAT), s, 13 + more * 1.6f, HARBOUR_Y); north_glow(i, s, 13 + more * 1.6f, HARBOUR_Y + 5, 11, SQUID, 150); }
            else if (n % 16 == 14) { stand(SC(HK_SQUIDBOAT), s, 42 + more * 4, HARBOUR_Y); north_glow(i, s, 42 + more * 4, HARBOUR_Y + 5, 13, SQUID, 120); }
            else if (!(n % 6)) { stand(SC(HK_LAMP), s, 2.4f, -0.2f); north_glow(i, s, 2.4f, 3.6f, 1.7f, WARM, 150); }
            break;
        }
        if (zone == 0) { /* warehouses */
            if (!(n % 5)) stand(SC(HK_BRICKS), s, 17, gy);
            else if (n % 5 == 3) { stand(SC(HK_LAMP), s, 2.6f, gy); north_glow(i, s, 2.6f, gy + 3.8f, 1.7f, WARM, 150); }
        } else if (zone == 1) {
            if (!(n % 4)) stand(q & 1 ? SC(HK_HOUSES) : SC(HK_HOUSE), s, 11 + more * 0.6f, gy);
            else if (m == 11) stand(SC(HK_TRAM), s, 3.6f, gy);
        } else if (zone == 2) {
            if (!(n % 5)) stand(m == 10 ? SC(HK_BRICKS) : SC(HK_MARKET), s, m == 10 ? 20 : 12, gy);
            else if (m == 13) stand(SC(HK_TRAM), s, 3.6f, gy);
        } else {
            if (m == 6) stand(SC(HK_CHURCH), s, 14, gy);
            else if (m == 14) stand(SC(HK_HALL), s, 16, gy);
            else if (n % 5 == 0) stand(SC(HK_HOUSE), s, 14, gy);
            else if (n % 5 == 2) { stand(SC(HK_LAMP), s, 2.6f, gy); north_glow(i, s, 2.6f, gy + 3.8f, 1.7f, WARM, 150); }
        }
        break;
    }
}
