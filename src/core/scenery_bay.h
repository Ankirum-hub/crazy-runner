/* Part of scenery.h: the roadside of the places of the Pacific coast, Yokohama, the Wangan and Hamamatsu. As in scenery_south.h,
 * everything beside the road is placed from `edge`; the pylons of the bay bridge leave room for two carriageways of four lanes. */
static bool in_bay(int place) { return place >= PL_YOKOHAMA && place <= PL_HAMAMATSU; }
static float bay_radius(int mesh) {
    return mesh == SC(WG_PYLON) ? 64 : mesh == SC(HM_HALL) ? 48 : mesh == SC(YK_WHEEL) || mesh == SC(WG_CRANE) ? 39
         : mesh == SC(YK_BLOCK) || mesh == SC(WG_CARGO) || mesh == SC(WG_LOOP) ? 28 : mesh == SC(YK_SHIP) ? 25 : 0;
}
/* the Wangan: Daikoku and the container port, then the bay bridge, then the refineries */
enum { BAY_FROM = 100, BAY_TO = 170, BAY_PYLON_1 = 119, BAY_PYLON_2 = 151 };
#define BAY_LEFT -12.6f /* legs of WG_PYLON */
#define BAY_RIGHT 23.6f

static void bay_ground(int i, int place, int k, u32 zone) {
    static const Rgb STONE = { 104, 100, 118 }, STEEL = { 176, 184, 208 }, BAY = { 22, 38, 70 }, LAKE = { 92, 128, 146 };
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    bool left = hand < 0;
    if (place == PL_WANGAN && k >= BAY_FROM && k < BAY_TO) { /* on the bridge: water far below on both sides */
        layer = L_WORLD;
        strip(i, e, 0.02f, e + hand * 1.2f, 0.02f, STEEL);
        strip(i, e + hand * 1.2f, 0.02f, e + hand * 1.21f, -2.6f, STONE);
        strip(i, e + hand * 50, -14, hand * 190, -14, BAY);
        layer = L_PLACE;
        field(i, e + hand * 1.2f, -14, e + hand * 50, -14, UV(WANGAN_WATER));
        return;
    }
    if (left) switch (place) {
    case PL_YOKOHAMA: /* brick quay, the harbour, the towers across the water */
        layer = L_WORLD;
        strip(i, e + hand * 7, -0.3f, e + hand * 7.1f, -3, STONE);
        layer = L_PLACE;
        field(i, e, -0.1f, e + hand * 7, -0.3f, UV(YOKOHAMA_PAVE));
        field(i, e + hand * 7, -3, e + hand * 40, -3, UV(YOKOHAMA_WATER));
        backdrop(i, 8, e + hand * 40, -3, 20, UV(YOKOHAMA_BANK));
        return;
    case PL_WANGAN:
        layer = L_WORLD;
        strip(i, e, -0.1f, e + hand * 2.6f, gy, l->verge);
        layer = L_PLACE;
        if (k < BAY_FROM) { /* quay of the container port */
            field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(WANGAN_YARD));
            field(i, e + hand * 27, -4, e + hand * 60, -4, UV(WANGAN_WATER));
        } else field(i, e + hand * 2.6f, -4, e + hand * 44, -4, UV(WANGAN_WATER));
        backdrop(i, 8, e + hand * (k < BAY_FROM ? 60.0f : 44.0f), -4, 19, UV(WANGAN_PLANT));
        return;
    case PL_HAMAMATSU:
        bank(i, 2.0f, l->verge, STONE, -4);
        layer = L_WORLD;
        strip(i, e + hand * 48, -4, hand * 190, -4, LAKE);
        layer = L_PLACE;
        field(i, e + hand * 3.2f, -4, e + hand * 48, -4, UV(HAMAMATSU_LAKE));
        return;
    }
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 2.6f, gy, l->verge);
    layer = L_PLACE;
    switch (place) {
    case PL_YOKOHAMA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(YOKOHAMA_PAVE));
        backdrop(i, 8, e + hand * 40, gy, gy + 21, UV(YOKOHAMA_BANK));
        break;
    case PL_WANGAN:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, k < BAY_FROM ? UV(WANGAN_PARK) : UV(WANGAN_YARD));
        backdrop(i, 8, e + hand * (k < BAY_FROM ? 46.0f : 26.0f), gy, gy + 21, UV(WANGAN_PLANT));
        break;
    case PL_HAMAMATSU: /* mandarins on the slope, or eel ponds */
        if (zone == 0 || zone == 3) {
            field(i, e + hand * 2.6f, gy, e + hand * 27, gy + 6.5f, UV(HAMAMATSU_MIKAN));
            backdrop(i, 4, e + hand * 27, gy + 6, gy + 14, UV(HAMAMATSU_TREES));
            return;
        }
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(HAMAMATSU_POND));
        backdrop(i, 4, e + hand * 36, gy, gy + 9, UV(HAMAMATSU_TREES));
        break;
    }
    layer = L_WORLD;
    strip(i, e + hand * 27, gy, hand * 185, gy, l->far);
}
/* a stay of the bay bridge: from the edge of the road, here, up to its pylon */
static void bay_stay(int i, int k) {
    static const Rgb CABLE = { 190, 204, 232 };
    int p = k < (BAY_PYLON_1 + BAY_PYLON_2) / 2 ? BAY_PYLON_1 : BAY_PYLON_2, d = k < p ? p - k : k - p, j = i + p - k;
    if (d < 2 || d > 15 || !(d & 1) || j < 0 || j >= NODES) return;
    float x0 = hand * (edge + 0.8f), x1 = hand < 0 ? BAY_LEFT : BAY_RIGHT, y1 = 26 + 2.1f * (float)d;
    layer = L_WORLD;
    ribbon(i, j, x0, 0.3f, x1, y1, 0.32f, CABLE);
}
static void kite(int i, int mesh, float s, float off, float y, u32 q) { /* flies over its line, tilting with the wind */
    static const Rgb STRING = { 236, 226, 206 };
    float t = clock_now * 0.9f + (float)(q & 15), x = hand * (edge + off) + sinf(t) * 1.1f;
    y += sinf(t * 1.3f) * 0.6f;
    Pose p = PLAIN;
    p.roll = 0.16f * sinf(t + 0.8f);
    add(mesh, s, x, y, p);
    if (i + 3 < NODES && s < 150) { layer = L_WORLD; ribbon(i, i + 3, x, y - 1, hand * (edge + off + 3), LAND[PL_HAMAMATSU].gy, 0.06f, STRING); }
}
static void bay_roadside(int i, int id, float s, int place, int k, u32 zone, u32 q) {
    static const Rgb GOLD = { 255, 206, 130 }, SODIUM = { 255, 166, 80 }, CYAN = { 120, 226, 255 }, UNDER[3] = { { 120, 110, 255 }, { 80, 230, 255 }, { 255, 90, 190 } };
    float gy = LAND[place].gy, more = (float)(q >> 4 & 7);
    int n = id + (hand > 0 ? 3 : 0);
    bool left = hand < 0;
    switch (place) {
    case PL_YOKOHAMA:
        if (left) {
            if (k == 44 || k == 128 || k == 212) { stand(SC(YK_SHIP), s, 22, -3); lamp_glow(i, s, -edge - 22, 8, 12, GOLD, 50); }
            else if (n % 26 == 5) stand(SC(SE_BOAT), s, 18 + more, -3);
            else if (n % 7 == 3) { stand(SC(YK_GAS), s, 5.8f, -0.3f); lamp_glow(i, s, -edge - 5.8f, 4, 1.5f, GOLD, 150); }
        } else if (k == 62 || k == 176) {
            stand(SC(YK_WHEEL), s, 25, gy);
            float t = clock_now * 0.8f;
            lamp_glow(i, s, edge + 25, 19, 22, (Rgb){ (u8)(170 + 80 * sinf(t)), (u8)(160 + 60 * sinf(t + 2.1f)), (u8)(180 + 70 * sinf(t + 4.2f)) }, 70);
        } else if (k % 114 > 46 && k % 114 < 64) { if (n % 5 == 0) stand(SC(YK_GINKGO), s, 4.6f, gy); }
        else if (zone < 2) {
            if (n % 8 == 4) { stand(SC(YK_WARE), s, 13, gy); lamp_glow(i, s, edge + 8, 2, 6, GOLD, 60); }
            else if (n % 8 == 0) { stand(SC(YK_GAS), s, 3.4f, gy); lamp_glow(i, s, edge + 3.4f, gy + 4.3f, 1.5f, GOLD, 150); }
        } else if (zone == 2) {
            if (n % 20 == 10) stand(SC(YK_GATE), s, 9, gy);
            else if (n % 5 == 2) { stand(SC(YK_BUN), s, 6, gy); lamp_glow(i, s, edge + 6, gy + 2.4f, 4, GOLD, 90); if (s < 90 && s > 3) steam(i, edge + 6, gy + 7); }
            else if (n % 5 == 0) stand(SC(YK_BLOCK2), s, 19, gy);
        } else if (n % 5 == 0) stand(q & 1 ? SC(YK_BLOCK) : SC(YK_BLOCK2), s, 15, gy);
        else if (n % 5 == 2) stand(SC(YK_GINKGO), s, 4.6f, gy);
        break;
    case PL_WANGAN:
        if (k >= BAY_FROM - 4 && k < BAY_TO + 4) {
            if (left && (k == BAY_PYLON_1 || k == BAY_PYLON_2)) add(SC(WG_PYLON), s, 0, 0, PLAIN);
            else if (k == 134) stand(SC(WG_CARGO), s, 40, -14);
            if (k == BAY_PYLON_1 || k == BAY_PYLON_2) lamp_glow(i, s, left ? BAY_LEFT : BAY_RIGHT, 58.4f, 3, (Rgb){ 255, 70, 60 }, 170);
            bay_stay(i, k);
        } else if (left && k < BAY_FROM) {
            if (n % 20 == 10) { stand(SC(WG_CRANE), s, 25, gy); lamp_glow(i, s, -edge - 25, 21, 8, SODIUM, 60); }
            else if (k == 60) stand(SC(WG_CARGO), s, 48, -4);
            else if (n % 5 == 2) stand(q & 1 ? SC(WG_BOXES) : SC(WG_BOXES2), s, 11, gy);
        } else if (left) {
            if (n % 30 == 9) stand(SC(WG_CARGO), s, 30, -4);
            else if (n % 11 == 3) stand(SC(SE_BOAT), s, 14 + more, -4);
        } else if (k < BAY_FROM) { /* the car park where the night runners meet */
            if (k == 40 || k == 86) stand(SC(WG_LOOP), s, 34, gy);
            else if (k == 26 || k == 66) { stand(SC(WG_PA), s, 22, gy); lamp_glow(i, s, edge + 22, 5, 11, CYAN, 70); }
            if (n % 10 == 5) { stand(SC(WG_MAST), s, 16, gy); lamp_glow(i, s, edge + 16, gy + 14.6f, 5, (Rgb){ 255, 236, 200 }, 130); }
            else if (!(n % 2)) {
                float off = n % 4 ? 7.0f : 9.0f;
                stand(s > 70 ? SC(WG_CARS_FAR) : n % 4 ? SC(WG_CARS) : SC(WG_CARS2), s, off, gy);
                lamp_glow(i, s, edge + off, gy + 0.3f, 2.6f, UNDER[(u32)n / 2 % 3], 110);
            }
        } else if (n % 8 == 4) stand(SC(WG_TANK), s, 13, gy);
        else if (n % 8 == 0) stand(q & 1 ? SC(WG_BOXES) : SC(WG_BOXES2), s, 11, gy);
        else if (n % 8 == 2) lamp_glow(i, s, edge + 24, gy + 12, 8, SODIUM, 70);
        break;
    case PL_HAMAMATSU:
        if (now.time != TM_STORM && n % 14 == 6) kite(i, SC(HM_KITE1) + (int)(q % 3), s, left ? 13 + more : 15 + more, 15 + more * 0.9f, q >> 8);
        if (left) {
            if (k == 58 || k == 170) stand(SC(HM_TORII), s, 23, -4.6f);
            else if (n % 13 == 4) { float off = 12 + more; stand(SC(HM_BOAT), s, off, -4); lamp_glow(i, s, -edge - off + 1.5f, 0.6f, 1.6f, GOLD, 150); }
            else if (n % 19 == 9) stand(SC(HM_FLAGS2), s, 1.8f, -0.2f);
        } else if (k == 104 || k == 206) stand(SC(HM_HALL), s, 24, gy);
        else if (zone == 0 || zone == 3) { if (n % 20 == 10) stand(SC(HM_HOUSE), s, 13, gy + 2.6f); }
        else if (n % 20 == 10) {
            if (zone == 1) { stand(SC(HM_EEL), s, 13, gy); lamp_glow(i, s, edge + 13, gy + 3, 7, GOLD, 70); if (s < 110 && s > 3) steam(i, edge + 9, gy + 6); }
            else stand(SC(HM_PIANO), s, 13, gy);
        } else if (n % 20 == 4 || n % 20 == 16) stand(zone == 1 ? SC(HM_FLAGS) : SC(HM_FLAGS2), s, 3.6f, gy);
        else if (n % 20 == 0) stand(SC(HM_HOUSE), s, 14, gy);
        break;
    }
}
