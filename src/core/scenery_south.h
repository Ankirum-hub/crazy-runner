/* Part of scenery.h: the roadside of the places of the south. Everything beside the road is placed from `edge`, where the
 * ground starts, so a wider road only moves it outwards. Models that cross over the road are wide enough for four lanes. */
static bool in_south(int place) { return place >= PL_SHIKOKU && place <= PL_OKINAWA; }
/* models larger than the usual 18 metres, for the test that leaves out what is not in sight */
static float south_radius(int mesh) {
    return mesh == SC(SK_VINE) ? 48 : mesh == SC(NG_LAMPS) ? 34 : mesh == SC(FK_TOWER) ? 60 : mesh == SC(FK_BLOCK3) ? 36 : mesh == SC(SK_PAGODA) || mesh == SC(OK_WHALE) || mesh == SC(SK_WHIRL) ? 32
         : mesh == SC(FK_DOME) || mesh == SC(FK_MALL) || mesh == SC(FK_SHOPS) || mesh == SC(NG_CRANE) || mesh == SC(NG_STEPS) ? 26 : 0;
}
/* The run through a place is cut in four districts, always in this order. What stands in them is placed by k, the segment of the leg. */
#define DISTRICT(k) ((k) < 62 ? 0 : (k) < 122 ? 1 : (k) < 182 ? 2 : 3)
static void bushes(int i, float off, float gy, float h, Uv t) { /* wild plants at the foot of the rail */
    if (i < 20) backdrop(i, 2, hand * (edge + off), gy + 0.3f, gy + 0.3f + h, t);
}
static void homes(float s, int k, int leg, int a, int b, float off, float gy) { /* two families of houses, in an order that changes */
    stand((k / 3 + leg) & 1 ? a : b, s, off, gy);
}
#define LANTERNS(k) (((k) >= 62 && (k) < 110) || ((k) >= 178 && (k) < 214)) /* streets of Nagasaki decked with lanterns */

/* water from the foot of a bank to its other side: height, colour of the bank, how far the picture reaches */
static void bank(int i, float down, Rgb verge, Rgb stone, float y) {
    float e = hand * edge;
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * down, -0.4f, verge);
    strip(i, e + hand * down, -0.4f, e + hand * (down + 1.4f), y, stone);
}
static void south_ground(int i, int place, int k, u32 zone) {
    static const Rgb ROCK = { 100, 104, 120 }, SEA_FAR = { 84, 104, 152 }, QUAY = { 122, 116, 138 }, LAGOON_FAR = { 40, 112, 156 }, SAND = { 232, 216, 190 }, STRAIT = { 34, 104, 116 };
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    bool left = hand < 0;
    int d = DISTRICT(k);
    (void)zone;
    if (left) switch (place) {
    case PL_SHIKOKU: /* the river at the foot of the road, the other side of the gorge; the strait at the end */
        if (d == 3) {
            bank(i, 1.8f, l->verge, ROCK, -9);
            layer = L_WORLD;
            strip(i, e + hand * 52, -9, hand * 190, -9, STRAIT);
            layer = L_PLACE;
            field(i, e + hand * 3, -9, e + hand * 27, -9, UV(SHIKOKU_RIVER));
            field(i, e + hand * 27, -9, e + hand * 52, -9, UV(SHIKOKU_RIVER));
            return;
        }
        bank(i, 1.8f, l->verge, ROCK, -9);
        layer = L_PLACE;
        field(i, e + hand * 3, -9, e + hand * 27, -9, UV(SHIKOKU_RIVER));
        backdrop(i, 4, e + hand * 27, -9.2f, -2, UV(SHIKOKU_ROCK));
        backdrop(i, 4, e + hand * 27.3f, -2.4f, 11, UV(SHIKOKU_TREES));
        backdrop(i, 4, e + hand * 37, 4, 21, UV(SHIKOKU_TREES));
        return;
    case PL_FUKUOKA: /* quay with its stalls, the river, the lights on the other side */
        layer = L_WORLD;
        strip(i, e, -0.1f, e + hand * 7.4f, -0.3f, QUAY);
        strip(i, e + hand * 7.4f, -0.3f, e + hand * 7.5f, -4, ROCK);
        layer = L_PLACE;
        field(i, e + hand * 7.4f, -4, e + hand * 33, -4, UV(FUKUOKA_WATER));
        backdrop(i, 6, e + hand * 33, -4, 15, UV(FUKUOKA_BANK));
        return;
    case PL_NAGASAKI:
        bank(i, 1.4f, QUAY, ROCK, -5);
        layer = L_PLACE;
        field(i, e + hand * 2.6f, -5, e + hand * 40, -5, UV(NAGASAKI_WATER));
        backdrop(i, 8, e + hand * 40, -5.2f, 20, UV(NAGASAKI_SLOPE));
        return;
    case PL_KAGOSHIMA:
        bank(i, 2.4f, l->verge, ROCK, -6);
        layer = L_WORLD;
        strip(i, e + hand * 44, -6, hand * 190, -6, SEA_FAR);
        layer = L_PLACE;
        field(i, e + hand * 3.6f, -6, e + hand * 44, -6, UV(KAGOSHIMA_WAVES));
        return;
    case PL_OKINAWA: /* white beach and lagoon */
        layer = L_WORLD;
        strip(i, e, -0.1f, e + hand * 9, -2.2f, SAND);
        strip(i, e + hand * 44, -2.4f, hand * 190, -2.4f, LAGOON_FAR);
        layer = L_PLACE;
        field(i, e + hand * 7, -2.0f, e + hand * 44, -2.4f, UV(OKINAWA_LAGOON));
        return;
    }
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 2.6f, gy, l->verge);
    strip(i, e + hand * 27, gy, hand * 185, gy, l->far);
    layer = L_PLACE;
    switch (place) {
    case PL_SHIKOKU:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(SHIKOKU_TERRACE));
        backdrop(i, 4, e + hand * (d == 1 ? 25.0f : 34.0f), gy, gy + (d == 3 ? 13.0f : 19.0f), UV(SHIKOKU_TREES));
        bushes(i, 1.7f, gy, 2.4f, UV(SHIKOKU_SHRUB));
        break;
    case PL_FUKUOKA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(FUKUOKA_PLAZA));
        backdrop(i, 6, e + hand * (d == 3 ? 46.0f : 36.0f), gy, gy + 17, UV(FUKUOKA_BANK));
        if (d & 1) bushes(i, 1.7f, gy, 2.2f, UV(FUKUOKA_SHRUB));
        break;
    case PL_NAGASAKI:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(NAGASAKI_STONES));
        backdrop(i, 8, e + hand * (d == 3 ? 34.0f : 29.0f), gy, gy + (d == 3 ? 29.0f : 24.0f), UV(NAGASAKI_SLOPE));
        if (d != 1) bushes(i, 1.7f, gy, 2.2f, UV(NAGASAKI_SHRUB));
        break;
    case PL_KAGOSHIMA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, d == 0 ? UV(KAGOSHIMA_JARS) : d == 2 ? UV(KAGOSHIMA_DAIKON) : UV(KAGOSHIMA_ASH));
        backdrop(i, 4, e + hand * 34, gy, gy + 12, UV(KAGOSHIMA_TREES));
        if (d != 1) bushes(i, 1.7f, gy, 2.3f, UV(KAGOSHIMA_SHRUB));
        break;
    case PL_OKINAWA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, d == 1 ? UV(OKINAWA_SAND) : UV(OKINAWA_YARD));
        if (d != 2) backdrop(i, 2, e + hand * (d == 3 ? 17.0f : 30.0f), gy, gy + 6, UV(OKINAWA_CANE));
        bushes(i, 1.7f, gy, 2.0f, UV(OKINAWA_SHRUB));
        break;
    }
}
static void lamp_glow(int i, float s, float x, float y, float r, Rgb c, int alpha) { /* light round a sign or a lantern */
    float e[3];
    if (s < 3 || s > 130 || fabsf(x) > edge + widest) return;
    at(&node[i], x, y, e);
    glow(e, r, c, alpha);
}
/* ---- the moment of each place: something seen nowhere else. Those that must not be missed follow s, the distance left to them ---- */
static void whirlpool(float s, float off, float size, float speed) {
    Pose p = PLAIN;
    p.yaw = clock_now * speed; p.sx = p.sz = size;
    add(SC(SK_WHIRL), s, hand * (edge + off), -8.86f, p);
    for (int j = 0; j < 4 && s > 3 && s < 170; j++) { /* spray torn off its edge */
        float a = clock_now * speed * 1.4f + 1.57f * (float)j, e[3];
        Node n = sample(s + 6 * size * sinf(a));
        at(&n, hand * (edge + off) + 6 * size * cosf(a), -8.3f, e);
        layer = L_SMOKE;
        sprite(e, 1.5f * size, 0.7f * size, a, UV(PUFF), (Rgb){ 214, 244, 240 }, 120);
    }
}
static void festival_float(int i, float s, float gy) { /* runs beside the road, slower than the car */
    static const Rgb GOLD = { 255, 206, 130 };
    float at_s = s + fmaxf(0, 170 - s) * 0.22f, beat = clock_now * 9;
    if (s < -4 || s > 200) return;
    Pose p = PLAIN;
    p.roll = 0.05f * sinf(beat * 0.5f);
    add(SC(FK_YAMA), at_s, hand * (edge + 6.2f), gy + 0.25f * fabsf(sinf(beat * 0.5f)), p);
    stand(SC(FK_RUN), at_s, 6.2f, gy + 0.18f * fabsf(sinf(beat)));
    shine(i, s, 6.2f, 6, 8, GOLD, 80);
}
static void water_lanterns(int i, float s, u32 q) { /* paper lanterns drifting down the harbour */
    static const Rgb FLAME = { 255, 186, 100 };
    if (s > 170) return;
    float t = clock_now * 0.5f + (float)(q & 15), off = 5.5f + (float)(q >> 5 & 15) * 1.5f + sinf(t) * 0.6f, y = -4.9f + 0.12f * sinf(t * 1.7f);
    stand(SC(NG_FLOAT), s, off, y);
    if (s < 120) shine(i, s, off, y + 0.7f, 3.4f, FLAME, 120);
}
static void lava_bombs(int i, float s, u32 q) { /* burning stones that fall in the bay */
    static const Rgb FIRE = { 255, 130, 50 }, FOAM = { 200, 206, 226 };
    float t = fmodf(clock_now * 0.42f + (float)(q & 255) / 256, 1), to = 24 + (float)(q >> 8 & 31), e[3];
    if (s < 6 || s > 190) return;
    if (t < 0.8f) {
        float f = t / 0.8f, x = to + 34 * (1 - f), y = -6 + 46 * (1 - f * f);
        Pose p = PLAIN;
        p.roll = t * 14;
        add(SC(KG_BOMB), s, hand * (edge + x), y, p);
        for (int j = 0; j < 4; j++) {
            float g = fmaxf(0, f - 0.045f * (float)j);
            at(&node[i], hand * (edge + to + 34 * (1 - g)), -6 + 46 * (1 - g * g), e);
            glow(e, 2.6f - 0.45f * (float)j, FIRE, 220 - 50 * j);
        }
    } else {
        float f = (t - 0.8f) * 5;
        at(&node[i], hand * (edge + to), -5.4f + 4 * f, e);
        layer = L_SMOKE;
        sprite(e, 1.4f + 2.4f * f, 2.2f + 3 * f, f, UV(PUFF), FOAM, (int)(230 * (1 - f)));
    }
}
static void whale(int i, float s) { /* leaps out of the lagoon, far off, while the car comes by */
    static const Rgb FOAM = { 214, 240, 250 };
    float f = (185 - s) / 120, e[3];
    if (f < 0 || f > 1.25f) return;
    if (f < 1) {
        Pose p = PLAIN;
        p.sx = p.sy = p.sz = 1.9f; p.roll = 0.55f - 1.75f * f;
        add(SC(OK_WHALE), s, hand * (edge + 50 - 14 * f), -20 + 30 * sinf(f * 3.1416f), p);
    }
    for (int j = 0; j < 6; j++) { /* spray where it leaves the water and where it falls */
        float g = j < 3 ? f * 2.6f : (f - 0.78f) * 2.4f;
        if (g < 0 || g > 1) continue;
        at(&node[i], hand * (edge + (j < 3 ? 49.0f : 36.0f) + (float)(j % 3 - 1) * 5 * (0.5f + g)), -2 + 7 * sinf(g * 3.1416f) * (j % 3 == 1 ? 1.4f : 1), e);
        layer = L_SMOKE;
        sprite(e, 3 + 3 * g, 3 + 3 * g, (float)j + g, UV(PUFF), FOAM, (int)(235 * (1 - g)));
    }
}
static void south_roadside(int i, int id, float s, int place, int k, u32 zone, u32 q) {
    static const Rgb PAPER = { 255, 120, 70 }, GOLD = { 255, 206, 130 };
    float gy = LAND[place].gy, more = (float)(q >> 4 & 7);
    int d = DISTRICT(k), leg = (id - k) / LEG_LEN;
    bool left = hand < 0, near = s < 130;
    (void)zone;
    switch (place) {
    case PL_SHIKOKU:
        if (!left && (k == 70 || k == 168)) add(SC(SK_VINE), s, 0, 0, PLAIN);
        if (k % 98 >= 66 && k % 98 <= 74) break; /* nothing in front of the great cedars */
        if (left && d == 3) { /* the strait and its whirlpools */
            if (k == 194) whirlpool(s, 24, 2.0f, -1.5f);
            else if (k == 204) whirlpool(s, 38, 3.2f, -1.0f);
            else if (k == 213) whirlpool(s, 21, 1.7f, -1.9f);
            else if (k == 224) whirlpool(s, 34, 2.8f, -1.2f);
            else if (k == 199 || k == 219) stand(SC(SE_BOAT), s, 42, -9);
            else if (k % 9 == 4) stand_as(SC(SK_PINES), s, 2.4f, -0.8f, 0.8f * grown(q), 0);
        } else if (left) {
            if (k % 24 == 11) stand(SC(SK_HENRO), s, 2.2f, -0.2f);
            else if (k % 9 == 0) stand(SC(SK_CEDARS), s, 31, -2);
        } else if (d == 0) { /* farms on their terraces */
            if (k % 8 == 5) homes(s, k, leg, SC(SK_HOME), SC(SK_HOME2), 13 + more * 0.4f, gy);
            else if (k % 16 == 9) stand(SC(SK_WALL), s, 4.8f, gy), stand(SC(SK_WALL), s + 12, 4.8f, gy);
            else if (k % 16 == 1) stand_as(SC(SK_OAKS), s, 6.5f, gy, grown(q), 0);
            else if (k % 16 == 15) stand(SC(SK_HENRO), s, 3.4f, gy + 1);
            if (k % 11 == 7 && near) stand(SC(SK_FARM), s, 27, gy);
        } else if (d == 1) { /* temple in its forest */
            if (k == 84) { stand(SC(SK_GATE), s, 14, gy); shine(i, s, 14, gy + 2.6f, 5, GOLD, 90); }
            else if (k == 94) stand(SC(SK_PAGODA), s, 18, gy);
            else if (k > 77 && k < 106 && k % 5 == 2) { stand(SC(SK_TORO), s, 5, gy); shine(i, s, 5, gy + 2.2f, 2.4f, GOLD, 120); }
            else if (k == 89 || k == 100 || k == 112) stand(SC(SK_FLAGS), s, 3.8f, gy);
            else if ((k < 78 || k > 100) && k % 3 == 0) stand_as(k % 9 == 0 ? SC(SK_OAKS) : SC(SK_CEDARS), s, 9.5f + more * 0.4f, gy, k % 9 ? 1 : grown(q), 0);
            else if (k == 106) stand(SC(SK_HENRO), s, 3.4f, gy + 1);
        } else if (d == 2) { /* town of the old baths */
            if (k == 126 || k == 131 || k == 156) stand(SC(SK_SHOPS), s, 10, gy), shine(i, s, 5.5f, gy + 2, 6, GOLD, 60);
            else if (k == 138 || k == 162 || k == 177) stand(SC(SK_INN), s, 15, gy), shine(i, s, 11, gy + 2.4f, 6, GOLD, 70);
            else if (k == 148) { stand(SC(SK_BATH), s, 15, gy); lamp_glow(i, s, edge + 15, gy + 13.6f, 3.2f, (Rgb){ 255, 90, 70 }, 170); if (s > 3 && near) steam(i, edge + 10, gy + 7), steam(i, edge + 19, gy + 8); }
            else if (k == 143 || k == 152) stand(SC(SK_FLAGS), s, 3.8f, gy);
            else if (k == 134 || k == 158) parked(s, 5.5f, gy, q, 0);
        } else { /* noodle houses by the sea */
            if (k == 188 || k == 214) stand(SC(SK_UDON), s, 11, gy), shine(i, s, 11, gy + 3, 7, GOLD, 70);
            else if (k == 185 || k == 192 || k == 211 || k == 218) stand(SC(SK_FLAGS), s, 3.6f, gy);
            else if (k % 7 == 1) homes(s, k, leg, SC(SK_HOME2), SC(SK_HOME), 13 + more * 0.4f, gy);
            else if (k % 7 == 5) stand_as(SC(SK_PINES), s, 6 + more * 0.3f, gy, grown(q), 0);
            else if (k == 190 || k == 191 || k == 215) parked(s, 6, gy, q, 1.5f);
        }
        break;
    case PL_FUKUOKA:
        if (left) {
            if (d == 1) { /* willows of the quay, pleasure boats */
                if (k % 7 == 2) stand_as(SC(FK_WILLOW), s, 4.4f, -0.3f, grown(q), 0);
                else if (k % 7 == 5) stand(SC(FK_QUAY), s, 6.8f, -0.3f), lamp_glow(i, s, -edge - 6.8f, 4, 1.8f, GOLD, 150);
            } else if (k % 14 == 6) stand(SC(FK_QUAY), s, 6.8f, -0.3f), lamp_glow(i, s, -edge - 6.8f, 4, 1.8f, GOLD, 150);
            else if (k % 14 < 12 && k % 2 == 0 && (d == 0 ? k > 14 : d == 2)) {
                stand(SC(FK_STALL), s, 4.3f, -0.3f);
                lamp_glow(i, s, -edge - 0.8f, 3.1f, 1.7f, PAPER, 150);
                if (s < 80 && k % 4 == 0 && s > 3) steam(i, -edge - 4.3f, 4.8f);
            } else if (d == 3 && k % 6 == 1) stand_as(SC(FK_WILLOW), s, 4, -0.3f, 0.9f * grown(q), 0);
            if (d & 1 && k % 17 == 8) { float off = 15 + more; stand(SC(FK_BOAT), s, off, -4); shine(i, s, off, -2, 7, GOLD, 90); }
        } else if (d == 0) { /* the bright streets */
            if (k % 40 == 20) { stand(SC(FK_YAMA), s, 7.6f, gy); lamp_glow(i, s, edge + 7.6f, 6, 7, GOLD, 70); }
            else if (k % 40 > 17 && k % 40 < 24) break;
            else if (k % 5 == 2) stand(SC(FK_SHOPS), s, 9.6f, gy), shine(i, s, 5, gy + 2, 7, GOLD, 70);
            if (k % 10 == 7) stand(k % 20 == 7 ? SC(FK_BLOCK3) : SC(FK_BLOCK), s, 25, gy);
        } else if (d == 1) { /* the merchants' town; its float is out tonight */
            if (k == 94) festival_float(i, s, gy);
            else if (k == 74) stand(SC(FK_SHRINE), s, 17, gy), shine(i, s, 14, gy + 3, 7, GOLD, 80);
            else if (k == 67 || k == 86 || k == 104 || k == 116) stand(SC(FK_SHOPS2), s, 17, gy), shine(i, s, 12, gy + 2, 6, GOLD, 60);
            else if (k % 5 == 1 && (k < 67 || k > 78)) homes(s, k, leg, SC(FK_HOME), SC(FK_HOME2), 18, gy);
        } else if (d == 2) { /* the new centre, round its canal */
            if (k == 132 || k == 162) stand(SC(FK_MALL), s, 17, gy), shine(i, s, 13, gy + 6, 13, (Rgb){ 255, 190, 150 }, 60);
            else if (k == 142 || k == 172) stand(SC(FK_BLOCK), s, 12, gy);
            else if (k == 147 || k == 152 || k == 177) stand(SC(FK_BLOCK2), s, 11, gy);
            else if (k == 157 || k == 125) stand(SC(FK_BLOCK3), s, 19, gy);
            else if (k % 6 == 3) stand_as(SC(FK_WILLOW), s, 4.6f, gy, 0.9f, 0);
        } else { /* the sea front */
            if (k == 194) stand(SC(FK_DOME), s, 25, gy), lamp_glow(i, s, edge + 25, gy + 8, 20, (Rgb){ 150, 220, 255 }, 60);
            else if (k == 216) stand(SC(FK_TOWER), s, 25, gy);
            else if (k == 206 || k == 228) stand(SC(FK_HOME2), s, 15, gy);
            else if (k % 5 == 3) stand_as(SC(FK_WILLOW), s, 5 + more * 0.3f, gy, grown(q), 0);
            else if (k % 20 == 0 || k % 20 == 1 || k % 20 == 11) parked(s, 7, gy, q, 1.5f);
        }
        break;
    case PL_NAGASAKI:
        if (!left && LANTERNS(k) && !(k % 4)) {
            add(SC(NG_LAMPS), s, 6, 0, PLAIN);
            for (int j = -2; j <= 2 && s < 90; j++) lamp_glow(i, s, (float)j * 6 + 3, 13.4f + 0.14f * (float)(j * j), 3.2f, PAPER, 70);
        }
        if (left) {
            if (k == 40) stand(SC(NG_BRIDGE), s, 15, -5.4f);
            else if (k == 54 || k == 124 || k == 226) stand(SC(NG_SHIP), s, 24, -5);
            else if (k == 140 || k == 166) stand(SC(NG_CRANE), s, 27, -5), lamp_glow(i, s, -edge - 27, 19, 5, (Rgb){ 255, 90, 70 }, 90);
            else if (LANTERNS(k)) { if (!(k % 2)) water_lanterns(i, s, q); }
            else if (k % 11 == 3) stand(SC(SE_BOAT), s, 12 + more, -5);
        } else if (d == 0) { /* houses of the foreign merchants */
            if (k == 32) { stand(SC(NG_CHURCH), s, 16, gy); lamp_glow(i, s, edge + 16, 9, 9, GOLD, 60); }
            else if (k % 9 == 7) stand((k / 9 + leg) & 1 ? SC(NG_VILLA) : SC(NG_VILLA2), s, 15 + more * 0.3f, gy), shine(i, s, 11, gy + 3, 6, GOLD, 50);
            else if (k % 9 == 2) stand_as(SC(NG_TREES), s, 7, gy, grown(q), 0);
            else if (k == 21 || k == 48) stand(SC(NG_TRAM), s, 4.6f, gy);
        } else if (d == 1) { /* the Chinese quarter */
            if (k == 66 || k == 112) stand(SC(NG_GATE), s, 9, gy);
            else if (k % 5 == 2) stand(SC(NG_SHOPS), s, 10.5f, gy), shine(i, s, 6, gy + 2.4f, 7, PAPER, 70);
            else if (k == 90) stand(SC(NG_TRAM), s, 4.0f, gy);
            if (k % 10 == 4 && near) stand(SC(NG_HOME), s, 24, gy + 1);
        } else if (d == 2) { /* the shipyard */
            if (k == 130 || k == 152 || k == 174) stand(SC(NG_SLIP), s, 15, gy), shine(i, s, 10, gy + 3, 9, GOLD, 70);
            else if (k == 142 || k == 163) stand(SC(NG_VILLA2), s, 13, gy);
            else if (k == 136 || k == 158) stand(SC(NG_TRAM), s, 4.6f, gy);
            else if (k % 8 == 3) stand_as(SC(NG_TREES), s, 7, gy, 0.9f * grown(q), 0);
        } else { /* stairs and terraces */
            if (k % 8 == 1) stand(SC(NG_STEPS), s, 14, gy);
            else if (k % 16 == 5) homes(s, k, leg, SC(NG_HOME), SC(NG_HOME2), 12, gy);
            else if (k % 16 == 13) stand_as(SC(NG_TREES), s, 6.5f, gy, grown(q), 0);
        }
        break;
    case PL_KAGOSHIMA:
        if (left) {
            if (k == 60 || k == 170) stand(SC(KG_FERRY), s, 24, -6);
            else if (k % 12 == 8) stand(SC(KG_WARN), s, 1.0f, -0.3f);
            else if (k % 12 == 2) stand(SC(KG_PALM), s, 1.6f, -0.4f);
            else if (k % 5 == 0) stand(SC(KG_LAVA), s, 5.4f + more * 0.6f, -6.2f + 1.6f);
            else if (k % 10 == 7 && now.time != TM_STORM) lava_bombs(i, s, q);
        } else if (d == 0) { /* vinegar jars and the distillery */
            if (k == 26 || k == 54) stand(SC(KG_BREW), s, 17, gy), shine(i, s, 12, gy + 2, 6, GOLD, 60);
            else if (k % 3 == 0) stand(SC(KG_JARS), s, 7.6f, gy);
            else if (k % 9 == 4) stand(SC(KG_HOUSE), s, 23, gy);
            else if (k % 9 == 7) stand_as(SC(KG_TREES), s, 15, gy, grown(q), 0);
        } else if (d == 1) { /* walls of the warriors' quarter */
            if (k == 72 || k == 90 || k == 108) stand(SC(KG_GATE), s, 13, gy);
            else if (k % 2 == 0) stand(SC(KG_WALL), s, 4.4f, gy);
            else if (k % 6 == 3) stand_as(SC(KG_TREES), s, 9 + more * 0.4f, gy, grown(q), 0);
            else if (k % 6 == 1 && k % 18 != 1) stand(SC(KG_HOUSE2), s, 18, gy);
        } else if (d == 2) { /* fields under the ash */
            if (k == 130 || k == 160) stand(SC(KG_BURIED), s, 9, gy);
            else if (k == 140 || k == 172) stand(SC(KG_SHELTER), s, 8, gy);
            else if (k == 150) { stand(SC(KG_IMO), s, 6, gy); lamp_glow(i, s, edge + 6, gy + 2, 3, GOLD, 120); steam(i, edge + 6, gy + 3); }
            else if (k % 7 == 5) homes(s, k, leg, SC(KG_HOME), SC(KG_HOME2), 15 + more * 0.4f, gy);
            else if (k % 7 == 1) stand_as(SC(KG_TREES), s, 7 + more * 0.5f, gy, 0.85f * grown(q), 0);
        } else { /* town of the hot sand */
            if (k == 190 || k == 218) { stand(SC(KG_SPA), s, 14, gy); shine(i, s, 9, gy + 2, 8, GOLD, 70); if (s > 3 && near) steam(i, edge + 9, gy + 5), steam(i, edge + 18, gy + 6); }
            else if (k == 184 || k == 198 || k == 203 || k == 211) stand(SC(KG_SHOPS), s, 10, gy), shine(i, s, 5.5f, gy + 2, 6, GOLD, 60);
            else if (k == 226) homes(s, k, leg, SC(KG_HOME), SC(KG_HOME2), 14, gy);
            else if (k % 4 == 3) stand(SC(KG_PALMS), s, 4.4f, gy);
        }
        break;
    case PL_OKINAWA:
        if (left) {
            if (k == 100 || k == 206) whale(i, s);
            else if (k % 26 == 9) stand(SC(OK_BOAT), s, 20 + more * 2, -2.3f);
            else if (k % 26 == 20) stand(SC(OK_SOBA), s, 5.8f, -0.45f), shine(i, s, 4, 1.6f, 4, GOLD, 90);
            else if (k % 23 == 14) stand_as(SC(OK_REEF), s, 26 + more, -2.4f, grown(q) * 1.2f, 0);
            else if (k % 6 == 0) stand(q & 1 ? SC(OK_COCOS) : SC(OK_COCO), s, 3.2f + more * 0.2f, -0.6f);
        } else if (d == 0) { /* village of red roofs */
            if (k == 8 || k == 56) stand(SC(OK_LIONS), s, 5.4f, gy);
            else if (k % 5 == 3) stand((k / 5 + leg) & 1 ? SC(OK_HOUSE) : SC(OK_HOUSE2), s, 12.5f, gy), shine(i, s, 9, gy + 1.8f, 4, GOLD, 60);
            else if (k % 15 == 0) stand_as(SC(OK_BANYAN), s, 8, gy, grown(q), 0);
            else if (k % 5 == 1) stand(SC(OK_COCO), s, 4.8f + more * 0.3f, gy);
        } else if (d == 1) { /* the kingdom: ramparts, gate, hall */
            if (k == 90) { stand(SC(OK_CASTLE), s, 19, gy); lamp_glow(i, s, edge + 19, 5, 11, GOLD, 60); }
            else if (k == 80) stand(SC(OK_GATE), s, 9.5f, gy);
            else if (k == 70 || k == 102 || k == 114) stand(SC(OK_GUSUKU), s, 16, gy);
            else if (k == 96 || k == 64) stand(SC(OK_LIONS), s, 5.4f, gy);
            else if (k == 75 || k == 108 || k == 119) stand_as(SC(OK_BANYAN), s, 8, gy, grown(q), 0);
            else if (k == 86) stand(SC(OK_COCOS), s, 5, gy);
        } else if (d == 2) { /* the street that never sleeps */
            if (k == 138 || k == 164) stand(SC(OK_DINER), s, 12, gy), lamp_glow(i, s, edge + 7.6f, gy + 9.6f, 4, (Rgb){ 255, 90, 90 }, 120);
            else if (k % 5 == 1 && k % 26 != 9) stand(SC(OK_SHOPS), s, 10, gy), shine(i, s, 5.5f, gy + 2, 7, k % 2 ? (Rgb){ 255, 120, 170 } : (Rgb){ 120, 220, 255 }, 70);
            else if (k % 5 == 3) stand(SC(OK_COCO), s, 4, gy);
            if (k % 10 == 5 && near) stand(SC(OK_CUBE), s, 25, gy);
        } else { /* sugar cane and concrete houses */
            if (k % 9 == 4) stand(SC(OK_CUBE), s, 12, gy);
            else if (k % 18 == 8) stand_as(SC(OK_BANYAN), s, 8.5f, gy, 1.1f * grown(q), 0);
            else if (k % 18 == 17) stand(SC(OK_LIONS), s, 5.4f, gy);
            else if (k % 9 == 0) stand(SC(OK_COCOS), s, 5.5f, gy);
            else if (k % 9 == 6) parked(s, 6.5f, gy, q, 0.2f);
        }
        break;
    }
}
/* ash that falls from the volcano, over the dry hours too */
static void build_ash(const Game *g) {
    if (now.place != PL_KAGOSHIMA || now.time == TM_STORM) return;
    float t = g->state_time;
    for (int k = 0; k < 34; k++) {
        u32 q = hash_u32((u32)k + 7100);
        float s = fmodf((float)(q >> 3 & 1023) * 0.0332f + 34 * 9000 - g->dist, 34) + 1;
        float y = 8 - fmodf((float)(q >> 13 & 255) * 0.0314f + t * (0.7f + 0.1f * (float)(q & 3)), 8), x = ((float)(q >> 21 & 1023) / 1023 - 0.5f) * (10 + s * 1.3f) + g->x * 0.7f + sinf(t + (float)k) * 0.6f, e[3];
        if (in_tube(s)) continue;
        Node n = sample(s);
        at(&n, x, y, e);
        layer = L_SMOKE;
        float r = 0.045f + 0.012f * (float)(q & 3) + s * 0.0016f;
        sprite(e, r, r * 0.7f, (float)k + t, UV(PUFF), (Rgb){ 176, 170, 184 }, 200);
    }
}
