/* Part of scenery.h: the roadside of the countryside and of the small town, in three rows: low things behind the rail,
 * houses, and something behind them. Models: tools/place_models_rich.py. */
static bool is_rich(int place) { return place == PL_COUNTRY || place == PL_TOWN; }
static float grown(u32 q) { return 0.9f + 0.03f * (float)(q >> 7 & 7); } /* no two trees of the same height */
static void stand_as(int mesh, float s, float off, float y, float size, float yaw) {
    Pose p = PLAIN;
    if (off >= widest) return;
    p.sx = p.sy = p.sz = size; p.yaw = yaw;
    add(mesh, s, hand * (edge + off), y, p);
}
static void shine(int i, float s, float off, float y, float r, Rgb c, int alpha) { /* a lit place seen from afar */
    float e[3];
    if (s < 2 || s > 170 || off > widest) return;
    at(&node[i], hand * (edge + off), y, e);
    glow(e, r, c, s < 120 ? alpha : (int)((float)alpha * (170 - s) / 50));
}
static void parked(float s, float off, float y, u32 q, float yaw) { /* one of the cars of the traffic, asleep */
    static const u16 CARS[8] = { M_SEDAN0, M_POUET0, M_ESTATE0, M_SEDAN0 + 2, M_POUET2, M_ESTATE1, M_SEDAN0 + 1, M_POUET1 };
    Pose p = PLAIN;
    p.yaw = yaw;
    Item *it = s > 4 && s < 130 ? add(CARS[q & 7], s, hand * (edge + off), y, p) : NULL;
    if (it && it->mesh < M_FAR) it->mesh += M_FAR; /* the simple version is enough behind the rail */
}
static void fireflies(int i, float s, u32 q) {
    if (now.time != TM_NIGHT || s < 4 || s > 90) return;
    for (int k = 0; k < 3; k++) {
        float t = clock_now * 0.7f + (float)(q >> (k * 3) & 63), e[3], on = sinf(t * 1.9f + (float)k * 2);
        if (on < 0) continue;
        at(&node[i], hand * (edge + 5 + (float)(q >> (k * 4) & 15)) + sinf(t) * 1.2f, LAND[PL_COUNTRY].gy + 1.2f + sinf(t * 0.8f + 1) * 0.7f, e);
        glow(e, 0.34f + s * 0.004f, (Rgb){ 206, 255, 130 }, (int)(230 * on));
    }
}
/* the wild plants at the foot of the rail; id is even or reach is 1 */
static void rich_ground(int i, int place, u32 zone) {
    if (i >= 20 || (place == PL_TOWN && (zone == 0 || zone == 2))) return;
    float gy = LAND[place].gy, e = hand * edge;
    backdrop(i, 2, e + hand * 1.7f, gy + 0.35f, gy + 3.0f, place == PL_COUNTRY ? UV(COUNTRY_SHRUB) : UV(TOWN_SHRUB));
}
static void rich_country(int i, float s, int n, u32 zone, u32 q, float gy, float more) {
    static const Rgb WARM = { 255, 206, 130 }, PALE = { 226, 238, 214 };
    int m = n % ZONE_LEN;
    if (zone == 1) { /* cedars; a clearing with an old shrine */
        if (m == 10) { stand(SC(CX_SHRINE), s, 9.5f, gy); return; }
        if (m % 2 == 0) stand_as(m % 6 == 4 ? SC(CX_WOOD) : SC(CX_CEDARS), s, 7.5f + more * 0.35f, gy, grown(q), 0);
    } else if (zone == 2) { /* bamboo, tea houses hidden in it */
        if (m == 6) stand(SC(CX_JIZO), s, 4.6f, gy + 0.3f), shine(i, s, 4.6f, gy + 1.4f, 2.0f, WARM, 110);
        else if (m == 14) stand(SC(CX_KURA), s, 11, gy);
        else if (m % 3 == 0) stand_as(m % 9 == 3 ? SC(CX_WOOD) : SC(CX_BAMBOO), s, 8.5f + more * 0.3f, gy, grown(q), 0);
    } else if (zone == 3) { /* open fields */
        if (m == 3 || m == 6) stand(SC(CX_VINYL), s, 13, gy), shine(i, s, 13, gy + 2, 9, PALE, 58);
        else if (m == 10) stand(SC(CX_SCARE), s, 8, gy);
        else if (m == 13) stand(SC(CX_SHRINE), s, 15, gy);
        else if (m == 16 || m == 18) stand(SC(CX_RACK), s, 9 + more * 0.4f, gy);
        if (m & 1) fireflies(i, s, q);
    } else { /* a village: a street front of walls, farmhouses behind */
        static const s16 HOUSES[4] = { SC(CX_MINKA), SC(CX_FARM), SC(CX_KURA), SC(CX_STORE) };
        if (m == 1 || m == 7 || m == 13) {
            int kind = (int)((hash_u32((u32)(n / ZONE_LEN)) + (u32)m / 6) & 3);
            bool shop = kind == 3;
            stand(HOUSES[kind], s, shop ? 9 : 15 + more * 0.5f, gy);
            if (shop) shine(i, s, 9, gy + 1.8f, 6.5f, WARM, 80);
        }
        else if (m == 4) parked(s, 6.5f, gy, q, 0.2f);
        else if (m == 10) stand(SC(CX_CARP), s, 8, gy);
        else if (m == 16 || m == 18) stand(SC(CX_WALL), s, 5.2f, gy);
        else if (m == 5 || m == 11) stand_as(SC(CX_WOOD), s, 30, gy, 1.15f, 0);
    }
}
static void rich_town(int i, float s, int n, u32 zone, u32 q, float gy, float more) {
    static const Rgb WARM = { 255, 206, 130 }, PINK = { 255, 120, 170 }, PALE = { 220, 240, 255 };
    static const s16 HOMES[4] = { SC(TX_HOME1), SC(TX_HOME2), SC(TX_HOME3), SC(TX_HOME4) };
    int m = n % ZONE_LEN;
    u32 here = hash_u32((u32)(n / ZONE_LEN) + 7);
    if (zone == 0) { /* shopping street */
        if (m == 2) stand(SC(TO_ARCH), s, 6, gy);
        else if (m == 5 || m == 13) stand((m == 5) == (here & 1) ? SC(TX_SHOPS) : SC(TX_SHOPS2), s, 9.5f, gy), shine(i, s, 5, gy + 1.8f, 6, WARM, 60);
        else if (m == 9) stand(SC(TX_RAMEN), s, 9.5f, gy), shine(i, s, 9.5f, gy + 2.4f, 6, (Rgb){ 255, 120, 80 }, 80);
        else if (m == 17) stand(SC(TO_SENTO), s, 13, gy);
        else if ((m == 7 || m == 15) && s < 130) stand_as(HOMES[q & 3], s, 27, gy, 1, 0);
    } else if (zone == 1) { /* streets of houses */
        if (m % 3 == 1) stand(HOMES[(here + (u32)m / 3) & 3], s, 12 + more * 0.4f, gy);
        else if (m == 2 || m == 11) parked(s, 7, gy, q, 0);
        else if (m == 5 || m == 14) stand_as(SC(TX_TREES), s, 7, gy, grown(q), 0);
        else if (m == 8 || m == 17) stand(SC(TX_WALL), s, 5, gy);
        if (m % 6 == 0 && s < 130) stand_as(HOMES[(here + (u32)m / 6 + 2) & 3], s, 27, gy, 1, 0);
    } else if (zone == 2) { /* along the main road: everything has its car park */
        if (m == 3) stand(SC(TX_GAS), s, 11, gy), shine(i, s, 11, gy + 4, 11, PALE, 80);
        else if (m == 9) stand(SC(TX_DINER), s, 13, gy), shine(i, s, 13, gy + 4, 8, WARM, 70);
        else if (m == 16) stand(here & 1 ? SC(TO_PACHINKO) : SC(TO_KONBINI), s, 14, gy), shine(i, s, 14, gy + 4, 10, here & 1 ? PINK : PALE, 80);
        else if (m == 6 || m == 13) stand(SC(TX_FLAGS), s, 3.4f, gy);
        if (m == 6 || m == 7 || m == 12 || m == 13) parked(s, 8.5f, gy, q, 1.5f);
    } else { /* blocks of flats, water tower */
        if (m == 3 || m == 10) stand(SC(TX_FLATS), s, 17, gy);
        else if (m == 16) stand(SC(TO_TANK), s, 12, gy);
        else if (m % 7 == 6) stand(SC(TX_PINE), s, 6, gy), parked(s, 9, gy, q, 1.5f);
        else if (m % 7 == 1) stand_as(SC(TX_TREES), s, 7 + more * 0.3f, gy, grown(q), 0);
        else if (m == 19) stand(HOMES[here & 3], s, 13, gy);
        if (m == 7 && s < 170) stand(SC(TX_FLATS), s, 38, gy);
    }
}
static void rich_roadside(int i, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    float gy = LAND[place].gy;
    if (hand < 0 && !(k % 5)) { stand(SC(POLE), s, 3.4f, gy); if (s < 90) { layer = L_WORLD; wires(i, k, hand * (edge + 3.4f), gy); } }
    if (k < 6) return;
    if (place == PL_COUNTRY) rich_country(i, s, n, zone, q, gy, more); else rich_town(i, s, n, zone, q, gy, more);
}
