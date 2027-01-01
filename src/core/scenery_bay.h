/* Part of scenery.h: the roadside of the places of the Pacific coast, Yokohama, the Wangan and Hamamatsu. As in scenery_south.h,
 * everything beside the road is placed from `edge`; the pylons of the bay bridge leave room for two carriageways of four lanes. */
static bool in_bay(int place) { return place >= PL_YOKOHAMA && place <= PL_HAMAMATSU; }
static float bay_radius(int mesh) {
    return mesh == SC(WG_PYLON) ? 64 : mesh == SC(HM_HALL) ? 48 : mesh == SC(YK_WHEEL) || mesh == SC(WG_CRANE) ? 39
         : mesh == SC(YK_BLOCK) || mesh == SC(WG_CARGO) || mesh == SC(WG_LOOP) ? 28 : mesh == SC(YK_SHIP) || mesh == SC(HM_HOTEL) ? 25
         : mesh == SC(YK_SAIL) || mesh == SC(WG_CONTROL) || mesh == SC(HM_MILL) ? 38 : mesh == SC(WG_STACK) ? 46 : mesh == SC(WG_PLANE) || mesh == SC(WG_CASTLE) || mesh == SC(WG_RACK) ? 26 : 0;
}
/* the Wangan: Daikoku and the container port, then the bay bridge, then the refineries */
enum { BAY_FROM = 100, BAY_TO = 170, BAY_PYLON_1 = 119, BAY_PYLON_2 = 151, PARK_FROM = 48, RUNWAY_TO = 208 };
enum { ROPE_FROM = 66, ROPE_TO = 126 }; /* cable cars of Yokohama */
#define BAY_LEFT (-12.6f + ROAD_LESS) /* legs of WG_PYLON */
#define BAY_RIGHT (23.6f - ROAD_LESS)

static void bay_ground(int i, int place, int k, u32 zone) {
    static const Rgb STONE = { 104, 100, 118 }, STEEL = { 176, 184, 208 }, BAY = { 22, 38, 70 }, LAKE = { 92, 128, 146 }, PAVED = { 104, 98, 118 }, SAND = { 196, 178, 156 }, RUNWAY = { 78, 80, 104 };
    int d = DISTRICT(k);
    (void)zone;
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
        backdrop(i, 8, e + hand * (d == 3 ? 56.0f : 42.0f), gy, gy + 21, UV(YOKOHAMA_BANK));
        if (d != 2) bushes(i, 1.7f, gy, 2.1f, UV(YOKOHAMA_SHRUB));
        break;
    case PL_WANGAN:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, k < BAY_FROM && k >= PARK_FROM ? UV(WANGAN_PARK) : UV(WANGAN_YARD));
        if (k >= BAY_TO && k < RUNWAY_TO) { /* the airport: grass, a runway, the open sky */
            layer = L_WORLD;
            strip(i, e + hand * 34, gy + 0.05f, e + hand * 52, gy + 0.05f, RUNWAY);
            break;
        }
        backdrop(i, 8, e + hand * (k < BAY_FROM ? 46.0f : 30.0f), gy, gy + 21, UV(WANGAN_PLANT));
        break;
    case PL_HAMAMATSU: /* mandarins on the slope, or eel ponds */
        if (d == 0) {
            field(i, e + hand * 2.6f, gy, e + hand * 27, gy + 6.5f, UV(HAMAMATSU_MIKAN));
            backdrop(i, 4, e + hand * 27, gy + 6, gy + 14, UV(HAMAMATSU_TREES));
            bushes(i, 1.7f, gy, 2.2f, UV(HAMAMATSU_SHRUB));
            return;
        }
        if (d == 1) field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(HAMAMATSU_POND));
        else { layer = L_WORLD; strip(i, e + hand * 2.6f, gy, e + hand * 27, gy, d == 2 ? PAVED : SAND); }
        if (d == 3) { strip(i, e + hand * 27, gy, hand * 185, gy, SAND); layer = L_PLACE; bushes(i, 1.7f, gy, 2.2f, UV(HAMAMATSU_SHRUB)); return; }
        layer = L_PLACE;
        backdrop(i, 4, e + hand * 36, gy, gy + 9, UV(HAMAMATSU_TREES));
        if (d == 1) bushes(i, 1.7f, gy, 2.2f, UV(HAMAMATSU_SHRUB));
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
/* ---- moments, see scenery_south.h ---- */
static void cable_cars(int i, float s, int k) { /* over the quay, from one mast to the next */
    static const Rgb CABLE = { 200, 206, 230 }, GOLD = { 255, 214, 140 };
    float x = -edge - 9.5f, top = 15.2f;
    if (k % 12 == 6) stand(SC(YK_MAST), s, 9.5f, -0.3f);
    if (k + 1 < ROPE_TO && i + 1 < NODES && s < 220) for (int j = -1; j <= 1; j += 2) { layer = L_WORLD; ribbon(i, i + 1, x + 2.3f * (float)j, top, x + 2.3f * (float)j, top, 0.09f, CABLE); }
    if (k % 6 || k + 6 >= ROPE_TO) return;
    for (int j = -1; j <= 1; j += 2) { /* one line goes, the other comes back */
        float go = fmodf(clock_now * 3, 36), at_s = s + (j < 0 ? go : 36 - go), e[3];
        if (at_s < 1 || at_s > 230) continue;
        Pose p = PLAIN;
        p.roll = 0.04f * sinf(clock_now * 1.4f + (float)k);
        add(SC(YK_CABIN), at_s, x + 2.3f * (float)j, top, p);
        if (at_s > 110) continue;
        Node n = sample(at_s);
        at(&n, x + 2.3f * (float)j, top - 2.2f, e);
        glow(e, 3, GOLD, 70);
    }
}
static void landing(float s, float gy) { /* an airliner crosses the road, low, and touches down beside it */
    static const Rgb LAMP = { 255, 250, 226 };
    if (s < 4 || s > 250) return;
    Pose p = PLAIN;
    p.yaw = 3.1416f - 0.16f; p.pitch = -0.05f; p.sx = p.sy = p.sz = 1.15f;
    float d = s * 1.05f + 14, x = 34 - s * 0.24f, y = gy + 8 + s * 0.13f, e[3];
    add(SC(WG_PLANE), d, x, y, p);
    Node n = sample(d - 12);
    for (int j = -1; j <= 1; j++) { at(&n, x + (float)j * 2.7f, y - 1, e); glow(e, j ? 2.6f : 3.6f, LAMP, 190); }
}
static void lake_eel(float s) { /* the lord of the lake comes up to look at the traffic */
    float up = fminf(1, fmaxf(0, (200 - s) / 60)), t = clock_now * 1.8f;
    if (s < -4 || up <= 0) return;
    Pose p = PLAIN;
    p.yaw = 3.1416f; p.sx = p.sy = p.sz = 1.25f; p.roll = 0.08f * sinf(t);
    add(SC(HM_HEAD), s, -edge - 13, -4 - 8 * (1 - up) + 0.7f * sinf(t), p);
    for (int j = 0; j < 3; j++) {
        p.sx = p.sy = p.sz = 1.25f - 0.2f * (float)j; p.roll = 0;
        add(SC(HM_HUMP), s + 1.5f * (float)j, -edge - 23 - 11.5f * (float)j, -5 - 8 * (1 - up) + 1.1f * sinf(t - 1.1f * (float)(j + 1)), p);
    }
}
static void bay_roadside(int i, int id, float s, int place, int k, u32 zone, u32 q) {
    static const Rgb GOLD = { 255, 206, 130 }, SODIUM = { 255, 166, 80 }, CYAN = { 120, 226, 255 }, PAPER = { 255, 120, 70 }, UNDER[3] = { { 120, 110, 255 }, { 80, 230, 255 }, { 255, 90, 190 } };
    float gy = LAND[place].gy, more = (float)(q >> 4 & 7);
    int d = DISTRICT(k), leg = (id - k) / LEG_LEN;
    bool left = hand < 0, near = s < 130;
    (void)zone;
    switch (place) {
    case PL_YOKOHAMA:
        if (left) {
            if (k >= ROPE_FROM && k < ROPE_TO) cable_cars(i, s, k);
            if (k == 44 || k == 140 || k == 212) { stand(SC(YK_SHIP), s, 22, -3); lamp_glow(i, s, -edge - 22, 8, 12, GOLD, 50); }
            else if (k % 26 == 5) stand(SC(SE_BOAT), s, 18 + more, -3);
            else if (k % 7 == 3) { stand(SC(YK_GAS), s, 5.8f, -0.3f); lamp_glow(i, s, -edge - 5.8f, 4, 1.5f, GOLD, 150); }
            else if (d != 1 && k % 14 == 6) stand_as(SC(YK_GINKGO), s, 3.8f, -0.3f, 0.8f * grown(q), 0);
        } else if (d == 0) { /* the brick warehouses */
            if (k % 8 == 4) { stand(SC(YK_WARE), s, 13, gy); lamp_glow(i, s, edge + 8, 2, 6, GOLD, 60); }
            else if (k % 8 == 0) { stand(SC(YK_GAS), s, 3.4f, gy); lamp_glow(i, s, edge + 3.4f, gy + 4.3f, 1.5f, GOLD, 150); }
            else if (k % 16 == 9) stand_as(SC(YK_GINKGO), s, 5.5f, gy, 0.9f * grown(q), 0);
            else if (k % 16 == 1) parked(s, 6, gy, q, 0);
        } else if (d == 1) { /* the new town: big wheel, hotel like a sail */
            if (k == 82) {
                stand(SC(YK_WHEEL), s, 25, gy);
                float t = clock_now * 0.8f;
                lamp_glow(i, s, edge + 25, 19, 22, (Rgb){ (u8)(170 + 80 * sinf(t)), (u8)(160 + 60 * sinf(t + 2.1f)), (u8)(180 + 70 * sinf(t + 4.2f)) }, 70);
            } else if (k == 104) stand(SC(YK_SAIL), s, 18, gy);
            else if (k == 66 || k == 112 || k == 118) stand(k == 112 ? SC(YK_BLOCK2) : SC(YK_BLOCK), s, 15, gy);
            else if (k % 5 == 0) stand_as(SC(YK_GINKGO), s, 4.6f, gy, 0.9f * grown(q), 0);
        } else if (d == 2) { /* the Chinese quarter */
            if (k == 126 || k == 176) stand(SC(YK_GATE), s, 9, gy);
            else if (k == 140 || k == 158) { stand(SC(YK_BUN), s, 6, gy); lamp_glow(i, s, edge + 6, gy + 2.4f, 4, GOLD, 90); if (s < 90 && s > 3) steam(i, edge + 6, gy + 7); }
            else if (k % 6 == 0 || k == 171) stand(SC(YK_SHOPS), s, 10, gy), shine(i, s, 5.5f, gy + 2.4f, 7, PAPER, 70);
            if (k % 18 == 3) stand(SC(YK_BLOCK), s, 25, gy);
        } else { /* the bluff: western houses in their gardens */
            if (k % 8 == 2) stand(SC(YK_VILLA), s, 13 + more * 0.3f, gy), shine(i, s, 9, gy + 2, 5, GOLD, 50);
            else if (k % 8 == 6) stand_as(SC(YK_GINKGO), s, 6, gy, grown(q), 0);
            else if (k % 8 == 0) { stand(SC(YK_GAS), s, 3.4f, gy); lamp_glow(i, s, edge + 3.4f, gy + 4.3f, 1.5f, GOLD, 150); }
            if (k % 16 == 13 && near) stand(SC(YK_VILLA), s, 27, gy + 1);
        }
        break;
    case PL_WANGAN:
        if (k >= BAY_FROM - 4 && k < BAY_TO + 4) {
            if (left && (k == BAY_PYLON_1 || k == BAY_PYLON_2)) add(SC(WG_PYLON), s, 0, 0, PLAIN);
            else if (k == 134) stand(SC(WG_CARGO), s, 40, -14);
            if (k == BAY_PYLON_1 || k == BAY_PYLON_2) lamp_glow(i, s, left ? BAY_LEFT : BAY_RIGHT, 58.4f, 3, (Rgb){ 255, 70, 60 }, 170);
            bay_stay(i, k);
        } else if (left && k < BAY_FROM) { /* the container port */
            if (k % 20 == 10) { stand(SC(WG_CRANE), s, 25, gy); lamp_glow(i, s, -edge - 25, 21, 8, SODIUM, 60); }
            else if (k == 60) stand(SC(WG_CARGO), s, 48, -4);
            else if (k % 5 == 2) stand(q & 1 ? SC(WG_BOXES) : SC(WG_BOXES2), s, 11, gy);
        } else if (left) {
            if (k == 214) stand(SC(WG_CARGO), s, 30, -4);
            else if (k % 11 == 3) stand(SC(SE_BOAT), s, 14 + more, -4);
        } else if (k < PARK_FROM) { /* hauliers, and a castle that lets rooms */
            if (k == 38) stand(SC(WG_CASTLE), s, 15, gy), shine(i, s, 9, gy + 5, 11, UNDER[2], 80);
            else if (k == 14 || k == 27) stand(SC(WG_DEPOT), s, 19, gy), shine(i, s, 12, gy + 2, 9, GOLD, 60);
            else if (k == 8 || k == 20 || k == 32 || k == 45) stand(q & 1 ? SC(WG_BOXES) : SC(WG_BOXES2), s, 11, gy);
            else if (k == 23 || k == 34) { stand(SC(WG_MAST), s, 5, gy); lamp_glow(i, s, edge + 5, gy + 14.6f, 5, (Rgb){ 255, 236, 200 }, 130); }
        } else if (k < BAY_FROM) { /* the car park where the night runners meet */
            if (k == 56 || k == 90) stand(SC(WG_LOOP), s, 34, gy);
            else if (k == 73) { stand(SC(WG_PA), s, 22, gy); lamp_glow(i, s, edge + 22, 5, 11, CYAN, 70); }
            if (k % 10 == 5) { stand(SC(WG_MAST), s, 16, gy); lamp_glow(i, s, edge + 16, gy + 14.6f, 5, (Rgb){ 255, 236, 200 }, 130); }
            else if (!(k % 2)) {
                float off = k % 4 ? 7.0f : 9.0f;
                stand(s > 70 ? SC(WG_CARS_FAR) : k % 4 ? SC(WG_CARS) : SC(WG_CARS2), s, off, gy);
                lamp_glow(i, s, edge + off, gy + 0.3f, 2.6f, UNDER[(u32)k / 2 % 3], 110);
            }
        } else if (k < RUNWAY_TO) { /* the airport */
            if (k == 192) landing(s, gy);
            if (k == 178 || k == 200) stand(SC(WG_HANGAR), s, 20, gy), shine(i, s, 14, gy + 3, 12, GOLD, 70);
            else if (k == 189) stand(SC(WG_CONTROL), s, 18, gy), lamp_glow(i, s, edge + 18, gy + 25.7f, 7, CYAN, 110);
            else if (k % 3 == 0) lamp_glow(i, s, edge + 5, gy + 0.6f, 1.3f, k % 2 ? CYAN : SODIUM, 220);
        } else if (k == 212 || k == 226) stand(SC(WG_RACK), s, 13, gy), shine(i, s, 10, gy + 6, 10, SODIUM, 80);
        else if (k == 219) { stand(SC(WG_STACK), s, 17, gy); lamp_glow(i, s, edge + 17, gy + 43, 6 + 0.8f * sinf(clock_now * 11), SODIUM, 190); }
        else if (k == 215 || k == 230) stand(SC(WG_TANK), s, 13, gy);
        else if (k == 222) stand(SC(WG_BOXES), s, 11, gy);
        break;
    case PL_HAMAMATSU:
        if (now.time != TM_STORM && k % 14 == 6 && d != 2) kite(i, SC(HM_KITE1) + (int)(q % 3), s, left ? 13 + more : 15 + more, 15 + more * 0.9f, q >> 8);
        if (left) {
            if (k == 88 || k == 204) lake_eel(s);
            else if ((k > 80 && k < 90) || (k > 196 && k < 206)) break; /* nothing in front of it */
            else if (k == 58 || k == 170) stand(SC(HM_TORII), s, 23, -4.6f);
            else if (k % 13 == 4) { float off = 12 + more; stand(SC(HM_BOAT), s, off, -4); lamp_glow(i, s, -edge - off + 1.5f, 0.6f, 1.6f, GOLD, 150); }
            else if (k % 19 == 9) stand(SC(HM_FLAGS2), s, 1.8f, -0.2f);
            else if (k % 11 == 7) stand_as(SC(HM_PINES), s, 2.6f, -0.6f, 0.75f * grown(q), 0);
        } else if (d == 0) { /* mandarins on the slope */
            if (k % 9 == 4) homes(s, k, leg, SC(HM_HOME), SC(HM_HOME2), 13 + more * 0.4f, gy + 2.7f);
            else if (k % 9 == 0) stand_as(SC(HM_PINES), s, 6, gy + 0.8f, grown(q), 0);
            else if (k % 18 == 7 && near) stand(SC(HM_HOUSE), s, 24, gy + 5.6f);
        } else if (d == 1) { /* eel houses of the lake shore */
            if (k == 70 || k == 104) { stand(SC(HM_EEL), s, 13, gy); lamp_glow(i, s, edge + 13, gy + 3, 7, GOLD, 70); if (s < 110 && s > 3) steam(i, edge + 9, gy + 6); }
            else if (k == 84 || k == 116) stand(SC(HM_HOTEL), s, 18, gy), shine(i, s, 12, gy + 2, 10, GOLD, 60);
            else if (k % 34 == 32 || k % 34 == 6) stand(SC(HM_FLAGS), s, 3.6f, gy);
            else if (k % 9 == 4) stand(SC(HM_HOUSE), s, 14, gy);
            else if (k % 9 == 7) stand_as(SC(HM_PINES), s, 6, gy, grown(q), 0);
        } else if (d == 2) { /* the town of music */
            if (k == 134 || k == 168) stand(SC(HM_PIANO), s, 14, gy), shine(i, s, 9, gy + 2, 8, GOLD, 60);
            else if (k == 150) stand(SC(HM_HALL), s, 24, gy);
            else if (k == 125 || k == 142 || k == 157 || k == 162 || k == 176) stand(SC(HM_SHOPS), s, 10, gy), shine(i, s, 5.5f, gy + 2, 7, GOLD, 60);
            else if (k == 129 || k == 146 || k == 172) stand(SC(HM_FLAGS2), s, 3.6f, gy);
            else if (k == 138 || k == 152) parked(s, 6.5f, gy, q, 1.5f);
        } else { /* dunes and windmills */
            if (k == 192 || k == 210 || k == 228) {
                Pose p = PLAIN;
                p.roll = clock_now * 1.1f + (float)k;
                stand(SC(HM_MILL), s, 21, gy);
                add(SC(HM_BLADES), s - 1.9f, hand * (edge + 21), gy + 27.3f, p);
            } else if (k % 7 == 2) stand(SC(HM_DUNE), s, 12 + more * 0.4f, gy);
            else if (k % 7 == 5) stand_as(SC(HM_PINES), s, 6 + more * 0.3f, gy, grown(q), 0);
        }
        break;
    }
}
