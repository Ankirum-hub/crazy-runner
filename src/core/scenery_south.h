/* Part of scenery.h: the roadside of the places of the south. Everything beside the road is placed from `edge`, where the
 * ground starts, so a wider road only moves it outwards. Models that cross over the road are wide enough for four lanes. */
static bool in_south(int place) { return place >= PL_SHIKOKU && place <= PL_OKINAWA; }
/* models larger than the usual 18 metres, for the test that leaves out what is not in sight */
static float south_radius(int mesh) {
    return mesh == SC(SK_VINE) ? 48 : mesh == SC(NG_LAMPS) ? 34 : mesh == SC(FK_TOWER) ? 60 : mesh == SC(FK_BLOCK3) ? 36 : 0;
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
    static const Rgb ROCK = { 100, 104, 120 }, SEA_FAR = { 84, 104, 152 }, QUAY = { 122, 116, 138 }, LAGOON_FAR = { 40, 112, 156 }, SAND = { 232, 216, 190 };
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    bool left = hand < 0;
    if (left) switch (place) {
    case PL_SHIKOKU: /* the river at the foot of the road, the other side of the gorge */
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
    (void)k;
    switch (place) {
    case PL_SHIKOKU:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(SHIKOKU_TERRACE));
        if (zone == 1) backdrop(i, 4, e + hand * 14, gy, gy + 17, UV(SHIKOKU_TREES));
        else backdrop(i, 4, e + hand * 29, gy, gy + 20, UV(SHIKOKU_TREES));
        break;
    case PL_FUKUOKA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(FUKUOKA_PLAZA));
        backdrop(i, 6, e + hand * 34, gy, gy + 17, UV(FUKUOKA_BANK));
        break;
    case PL_NAGASAKI:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, UV(NAGASAKI_STONES));
        backdrop(i, 8, e + hand * 28, gy, gy + 24, UV(NAGASAKI_SLOPE));
        break;
    case PL_KAGOSHIMA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, zone == 0 ? UV(KAGOSHIMA_JARS) : zone == 2 ? UV(KAGOSHIMA_DAIKON) : UV(KAGOSHIMA_ASH));
        backdrop(i, 4, e + hand * 34, gy, gy + 12, UV(KAGOSHIMA_TREES));
        break;
    case PL_OKINAWA:
        field(i, e + hand * 2.6f, gy, e + hand * 27, gy, zone == 1 ? UV(OKINAWA_SAND) : UV(OKINAWA_YARD));
        backdrop(i, 2, e + hand * (zone == 1 ? 11.0f : 30.0f), gy, gy + (zone == 1 ? 5.5f : 6.5f), UV(OKINAWA_CANE));
        break;
    }
}
static void lamp_glow(int i, float s, float x, float y, float r, Rgb c, int alpha) { /* light round a sign or a lantern */
    float e[3];
    if (s < 3 || s > 130) return;
    at(&node[i], x, y, e);
    glow(e, r, c, alpha);
}
static void south_roadside(int i, int id, float s, int place, int k, u32 zone, u32 q) {
    static const Rgb PAPER = { 255, 120, 70 }, GOLD = { 255, 206, 130 };
    float gy = LAND[place].gy, more = (float)(q >> 4 & 7);
    int n = id + (hand > 0 ? 3 : 0);
    bool left = hand < 0;
    switch (place) {
    case PL_SHIKOKU:
        if (!left && (k == 70 || k == 168)) add(SC(SK_VINE), s, 0, 0, PLAIN);
        if (k % 98 >= 66 && k % 98 <= 74) break; /* nothing in front of the great cedars */
        if (left) {
            if (n % 24 == 11) stand(SC(SK_HENRO), s, 2.2f, -0.2f);
            else if (!(n % 9)) stand(SC(SK_CEDARS), s, 31, -2);
        } else if (n % 20 == 10) {
            if (zone == 0 || zone == 1) { stand(SC(SK_GATE), s, 13, gy); lamp_glow(i, s, edge + 13, gy + 2.6f, 5, GOLD, 90); }
            else if (zone == 2) stand(SC(SK_UDON), s, 11, gy);
            else { stand(SC(SK_BATH), s, 14, gy); lamp_glow(i, s, edge + 14, gy + 13.6f, 3.2f, (Rgb){ 255, 90, 70 }, 170); }
        } else if (n % 20 == 4 || n % 20 == 16) stand(SC(SK_FLAGS), s, 3.6f, gy);
        else if (n % 20 == 1) stand(SC(SK_HENRO), s, 3.4f, gy + 1);
        else if (zone == 1 ? n % 20 > 13 && !(n % 3) : n % 20 == 14 && zone == 2) stand(zone == 1 ? SC(SK_CEDARS) : SC(SK_FARM), s, 13 + more * 0.4f, gy);
        break;
    case PL_FUKUOKA:
        if (left) {
            if (n % 14 == 6) stand(SC(FK_QUAY), s, 6.8f, -0.3f);
            else if (n % 14 < 12 && !(n % 2) && (n / 28 & 1 || n % 28 < 10)) {
                stand(SC(FK_STALL), s, 4.3f, -0.3f);
                lamp_glow(i, s, -edge - 0.8f, 3.1f, 1.7f, PAPER, 150);
                if (s < 80 && n % 4 == 0 && s > 3) steam(i, -edge - 4.3f, 4.8f);
            }
        } else if (k == 58 || k == 190) stand(SC(FK_TOWER), s, 27, gy);
        else if (k % 132 > 52 && k % 132 < 62) break;
        else if (n % 40 == 20) { stand(SC(FK_YAMA), s, 7.6f, gy); lamp_glow(i, s, edge + 7.6f, 6, 7, GOLD, 70); }
        else if (n % 40 >= 18 && n % 40 <= 22) break;
        else if (!(n % 4)) stand(n / 4 % 3 == 0 ? SC(FK_BLOCK2) : n / 4 % 3 == 1 ? SC(FK_BLOCK) : SC(FK_BLOCK3), s, n / 4 % 3 == 2 ? 19 : 12, gy);
        break;
    case PL_NAGASAKI:
        if (!left && LANTERNS(k) && !(k % 4)) {
            add(SC(NG_LAMPS), s, 6, 0, PLAIN);
            for (int j = -2; j <= 2 && s < 90; j++) lamp_glow(i, s, (float)j * 6 + 3, 13.4f + 0.14f * (float)(j * j), 3.2f, PAPER, 70);
        }
        if (left) {
            if (k == 40 || k == 140) stand(SC(NG_BRIDGE), s, 15, -5.4f);
            else if (k == 54 || k == 124 || k == 226) stand(SC(NG_SHIP), s, 24, -5);
            else if (n % 11 == 3 && k % 100 > 48) stand(SC(SE_BOAT), s, 12 + more, -5);
        } else if (n % 24 == 7) stand(SC(NG_TRAM), s, 4.4f, gy);
        else if (n % 24 == 15 && !LANTERNS(k)) { stand(SC(NG_CHURCH), s, 16, gy); lamp_glow(i, s, edge + 16, 9, 9, GOLD, 60); }
        else if (n % 24 == 15) stand(SC(NG_GATE), s, 10, gy);
        else if (n % 8 == 3) stand(q & 1 ? SC(NG_VILLA) : SC(NG_VILLA2), s, 16 + more * 0.3f, gy);
        break;
    case PL_KAGOSHIMA:
        if (left) {
            if (k == 60 || k == 170) stand(SC(KG_FERRY), s, 24, -6);
            else if (n % 12 == 8) stand(SC(KG_WARN), s, 1.0f, -0.3f);
            else if (n % 12 == 2) stand(SC(KG_PALM), s, 1.6f, -0.4f);
            else if (n % 5 == 0) stand(SC(KG_LAVA), s, 5.4f + more * 0.6f, -6.2f + 1.6f);
        } else if (n % 20 == 10) {
            if (zone == 1) stand(SC(KG_BREW), s, 15, gy);
            else if (zone == 3) stand(SC(KG_SHELTER), s, 8, gy);
            else stand(q & 1 ? SC(KG_HOUSE) : SC(KG_HOUSE2), s, 21, gy);
        } else if (n % 20 == 3 && zone != 0) { stand(SC(KG_IMO), s, 6, gy); lamp_glow(i, s, edge + 6, gy + 2, 3, GOLD, 120); }
        else if (zone == 0 && !(n % 3)) stand(SC(KG_JARS), s, 8.6f, gy);
        else if (n % 10 == 6) stand(SC(KG_PALMS), s, 5, gy);
        else if (n % 10 == 0 && zone & 1) stand(q & 1 ? SC(KG_HOUSE) : SC(KG_HOUSE2), s, 19 + more * 0.6f, gy);
        break;
    case PL_OKINAWA:
        if (left) {
            if (n % 26 == 9) stand(SC(OK_BOAT), s, 20 + more * 2, -2.3f);
            else if (n % 26 == 20) stand(SC(OK_SOBA), s, 5.8f, -0.45f);
            else if (!(n % 6)) stand(q & 1 ? SC(OK_COCOS) : SC(OK_COCO), s, 3.2f + more * 0.2f, -0.6f);
        } else if (n % 40 == 10) { stand(SC(OK_CASTLE), s, 19, gy); lamp_glow(i, s, edge + 19, 5, 11, GOLD, 60); }
        else if (n % 40 >= 4 && n % 40 <= 15) { if (n % 40 == 5) stand(SC(OK_GATE), s, 9.5f, gy); else if (n % 40 == 14) stand(SC(OK_COCOS), s, 5, gy); }
        else if (n % 20 == 1) stand(SC(OK_LIONS), s, 5.4f, gy);
        else if (zone != 1 && n % 5 == 3) stand(q & 1 ? SC(OK_HOUSE) : SC(OK_HOUSE2), s, 12.5f, gy);
        else if (n % 6 == 0) stand(SC(OK_COCO), s, 5 + more * 0.4f, gy);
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
