/* Part of view.c, included by scenery.h: the roadside of Aomori, Shirakawa-go and Mount Haruna. Everything is placed
 * from `edge`, as in scenery_north.h. */
static bool is_peaks(int place) { return place >= PL_AOMORI && place <= PL_HARUNA; }

#define BAY_Y -4.0f /* water in the port of Aomori */
#define LAKE_Y -2.6f
static void shore(int i, float y, Rgb wall, Rgb far, Uv water) { /* water from the road to the horizon */
    float e = hand * edge;
    layer = L_WORLD;
    strip(i, e, -0.1f, e + hand * 3.4f, -0.2f, wall);
    strip(i, e + hand * 3.4f, -0.2f, e + hand * 3.6f, y, wall);
    strip(i, e + hand * 40, y, e + hand * 185, y, far);
    layer = L_PLACE;
    field(i, e + hand * 3.6f, y, e + hand * 40, y, water);
}
/* the kind of roadside at a place of the leg: in these places every four zones show the four kinds, */
/* and the festival, the water cannons and the duel find the kind they need */
#define OLD_ROAD 4
static u32 zone_at(int id, int place, int k) {
    u32 b = (u32)(id / ZONE_LEN), side = hand > 0, z = hash_u32(b * 2 + side + 77) & 3;
    if (!is_north(place) && !is_peaks(place)) return z;
    int part = k / ZONE_LEN;
    if (place == PL_AOMORI && part == 5) return 0;
    if (place == PL_SHIRAKAWA && (part == 4 || part == 5)) return 0;
    if (place == PL_HARUNA && part > 2 && part < 6 && !side) return OLD_ROAD;
    u32 turn = hash_u32((b >> 2) * 2 + side + 501);
    return ((turn >> 3) + (turn & 1 ? b : 3 * b)) & 3;
}
static bool peaks_water(int place, u32 zone) { return hand < 0 && ((place == PL_AOMORI && zone == 1) || (place == PL_HARUNA && zone == 3)); }
/* ground on one side; id is even or reach is 1 */
static void peaks_ground(int i, int place, u32 zone) {
    static const Rgb QUAY = { 116, 114, 136 }, BAY = { 56, 70, 120 }, LAKE = { 52, 68, 118 }, STONE = { 206, 214, 236 };
    const Land *l = &LAND[place];
    float gy = l->gy, e = hand * edge;
    if (peaks_water(place, zone)) { place == PL_AOMORI ? shore(i, BAY_Y, QUAY, BAY, UV(AOMORI_BAY)) : shore(i, LAKE_Y, l->verge, LAKE, UV(HARUNA_LAKE)); return; }
    layer = L_WORLD;
    if (place == PL_SHIRAKAWA && zone == 2 && hand < 0) { /* the river along the road */
        strip(i, e, -0.1f, e - 2.6f, gy, STONE);
        strip(i, e - 29, gy, e - 185, gy, l->far);
        layer = L_PLACE;
        field(i, e - 2.6f, gy - 1.6f, e - 25, gy - 1.6f, UV(SHIRAKAWA_RIVER));
        backdrop(i, 4, e - 25, gy - 1.8f, gy + 1.0f, UV(SHIRAKAWA_BANK));
        field(i, e - 25, gy + 0.4f, e - 34, gy + 0.4f, UV(SHIRAKAWA_SNOW));
        backdrop(i, 4, e - 34, gy, gy + 13, UV(SHIRAKAWA_TREES));
        return;
    }
    if (place == PL_AOMORI && zone == 3) { /* the clearing of the ancient village */
        static const Rgb GRASS = { 84, 112, 88 }, WOOD = { 44, 66, 74 };
        strip(i, e, -0.1f, e + hand * 2.6f, gy, GRASS); strip(i, e + hand * 2.6f, gy, e + hand * 30, gy, GRASS); strip(i, e + hand * 30, gy, hand * 185, gy, WOOD);
        layer = L_PLACE;
        if (i < 20) backdrop(i, 2, e + hand * 1.7f, gy, gy + 2.6f, UV(AOMORI_SHRUB));
        return;
    }
    strip(i, e, -0.1f, e + hand * 2.6f, gy, l->verge);
    strip(i, e + hand * 27, gy, hand * 185, gy, l->far);
    layer = L_PLACE;
    if (place == PL_HARUNA && zone == 0 && hand < 0) { /* the hillside cut for the road */
        backdrop(i, 2, e - 3.0f, gy, gy + 7.5f, UV(HARUNA_SLOPE));
        backdrop(i, 4, e - 4.2f, gy + 6.6f, gy + 16, UV(HARUNA_TREES));
        return;
    }
    field(i, e + hand * 2.6f, gy, e + hand * 27, gy, place == PL_AOMORI ? UV(AOMORI_STREET) : place == PL_SHIRAKAWA ? zone == 1 ? UV(SHIRAKAWA_FIELD) : UV(SHIRAKAWA_SNOW) : zone == 2 ? UV(HARUNA_STEPS) : UV(HARUNA_GRASS));
    if (place == PL_AOMORI) backdrop(i, 10, e + hand * 36, gy, gy + 17, UV(AOMORI_CITY));
    if (place == PL_SHIRAKAWA) backdrop(i, 4, e + hand * (zone == 1 ? 60 : 38), gy, gy + 13, UV(SHIRAKAWA_TREES));
    if (place == PL_HARUNA) backdrop(i, 4, e + hand * (zone == 2 ? 34 : 24), gy, gy + 12, UV(HARUNA_TREES));
    if (zone == OLD_ROAD) { /* the first road of the pass, along this one */
        static const Rgb TAR = { 66, 66, 98 }, PAINT = { 196, 196, 222 };
        layer = L_WORLD;
        strip(i, e - 2.0f, gy + 1.0f, e - 10.0f, gy + 1.0f, TAR);
        strip(i, e - 2.4f, gy + 1.04f, e - 2.6f, gy + 1.04f, PAINT); strip(i, e - 9.4f, gy + 1.04f, e - 9.6f, gy + 1.04f, PAINT);
        return;
    }
    if (i < 20 && place == PL_HARUNA && zone != 2) backdrop(i, 2, e + hand * 1.7f, gy + 0.1f, gy + 2.7f, UV(HARUNA_SHRUB));
    if (i < 20 && place == PL_SHIRAKAWA && zone < 2) backdrop(i, 2, e + hand * 1.7f, gy + 0.2f, gy + 2.6f, UV(SHIRAKAWA_SHRUB));
}
/* ---- the sights of these places, see approach() in scenery_north.h */
static void dancer(float s, float off, float y, int k) { /* each hops in its own time */
    Pose p = PLAIN;
    float t = clock_now * 5.2f + (float)k * 1.9f;
    p.roll = sinf(t * 0.5f) * 0.16f; p.sx = sinf(t * 0.5f) > 0 ? 1 : -1;
    add(SC(AX_DANCER), s, hand * (edge + off), y + fabsf(sinf(t)) * 0.8f, p);
}
static void lantern_float(int mesh, float s, float off, float y, int k) { /* its bearers turn it towards the crowd */
    Pose p = PLAIN;
    p.yaw = sinf(clock_now * 0.9f + (float)k) * 0.30f; p.roll = sinf(clock_now * 1.8f + (float)k) * 0.025f;
    add(mesh, s, hand * (edge + off), y + 0.12f * fabsf(sinf(clock_now * 1.8f + (float)k)), p);
}
static void water_cannons(int i, float s, float gy) { /* once a year all the water cannons of the village are tried together */
    static const Rgb JET = { 222, 238, 255 };
    if (s < 4 || s > 215) return;
    for (int c = 0; c < 4; c++) {
        float off = 5.0f + (float)c * 7.5f, lean = c & 1 ? -9.0f : 9.0f, top = 12.5f + (float)(c & 1) * 2 + sinf(clock_now * 1.3f + (float)c) * 0.6f, px = 0, py = 0, e[3];
        for (int k = 0; k <= 9; k++) {
            float t = (float)k / 9, x = hand * (edge + off) + lean * t, y = gy + 0.8f + top * 4 * t * (0.92f - t * 0.80f) * 0.95f;
            if (k) ribbon(i, i, px, py, x, y, 0.16f + 0.5f * t + (k + (int)(clock_now * 14)) % 3 * 0.07f, JET);
            px = x; py = y;
            if (k < 5) continue;
            at(&node[i], x, y - 0.6f * t, e);
            glow(e, 0.8f + 2.6f * t, (Rgb){ 170, 206, 255 }, 84); /* spray */
        }
    }
}
static void duel(float s, float gy) { /* two cars slide down the old road side by side with this one, and draw away */
    float t = approach(s), y = gy + 1.05f;
    for (int k = 0; k < 2; k++) {
        float w = t * 15 - (float)k * 0.7f, d = 14 + 26 * t + 44 * t * t * t + (float)k * (7.5f + sinf(t * 9) * 1.5f), off = 6.0f + sinf(w) * 1.7f, e[3];
        Pose p = PLAIN;
        p.yaw = -cosf(w) * 0.62f; p.roll = sinf(w) * 0.03f;
        add(k ? M_POUET1 : M_SEDAN0, d, hand * (edge + off), y, p);
        for (int j = 0; j < 6; j++) { /* smoke of the tyres */
            float u = fmodf(clock_now * 1.8f + (float)j / 6, 1);
            Node b = sample(d - 1.6f - 4.5f * u);
            at(&b, hand * (edge + off + (float)(j & 1) * 1.4f - 0.7f), y + 0.3f + 0.9f * u, e);
            layer = L_SMOKE;
            sprite(e, 0.4f + 1.2f * u, 0.35f + 0.8f * u, (float)j, UV(PUFF), (Rgb){ 214, 214, 234 }, (int)(200 * (1 - u)));
        }
        Node n = sample(d - 2), f = sample(d + 7);
        at(&n, hand * (edge + off), y + 0.7f, e);
        glow(e, 1.4f + d * 0.01f, (Rgb){ 255, 70, 60 }, 110);
        at(&f, hand * (edge + off) + sinf(p.yaw) * 6, y + 0.5f, e);
        glow(e, 4.2f, (Rgb){ 255, 240, 206 }, 80);
    }
}
/* models on one side; the arguments are those of north_roadside */
static void peaks_roadside(int i, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    static const Rgb WARM = { 255, 206, 130 }, FIRE = { 255, 150, 90 };
    float gy = LAND[place].gy;
    bool left = hand < 0, clear = left && k > 13 && k < 26; /* the road sign stands there */
    int m = n % ZONE_LEN; /* place in the zone, more or less */
    u32 here = hash_u32((u32)(n / ZONE_LEN) + 13);
    switch (place) {
    case PL_AOMORI:
        if (zone == 1) { /* the port */
            if (left) {
                if (m == 10) stand(SC(AO_FERRY), s, 12, BAY_Y + 0.6f);
                break;
            }
            if (m == 10) { stand(SC(AO_DELTA), s, 24, gy); break; }
            if (m == 4) { stand(SC(AX_APPLE), s, 7, gy); north_glow(i, s, 7, gy + 3, 7, FIRE, 70); }
            else if (m == 1 || m == 17) stand(SC(AO_SHOP), s, 13, gy);
            else if (m == 14) stand(SC(AX_BLOCK), s, 14, gy);
            else if (m == 7 || m == 8) parked(s, 5.6f, gy, q, 1.3f);
            else if (n % 4 == 1) { stand(SC(AO_LAMPS), s, 4.6f, gy); north_glow(i, s, 4.6f, gy + 3.4f, 4, WARM, 70); }
            break;
        }
        if (zone == 0) { /* the great night of the floats */
            if (m == 5 || m == 14) {
                lantern_float((n / 10 & 1) ^ (m == 14) ^ left ? SC(AO_HERO) : SC(AO_DEMON), s, 10, gy, m);
                north_glow(i, s, 10, gy + 6, 12, FIRE, 110);
            } else if ((m == 1 || m == 2 || m == 3 || m == 10 || m == 11 || m == 12) && !clear) {
                for (int j = 0; j < 3; j++) dancer(s + (float)j * 1.9f, 4.4f + (float)((j * 2 + m) % 3) * 2.1f, gy, m * 3 + j);
            } else if ((m == 7 || m == 17) && !clear) { stand(SC(AO_GOLDFISH), s, 4.8f, gy); north_glow(i, s, 4.8f, gy + 4.2f, 4, FIRE, 70); }
            if (!(m & 3)) stand((here + (u32)m / 4) % 3 == 0 ? SC(AX_BLOCK) : (here + (u32)m / 4) % 3 == 1 ? SC(AO_SHOP) : SC(AO_SHOP2), s, 24, gy);
        } else if (zone == 2) { /* night market */
            if (m == 3 || m == 8 || m == 13) stand(SC(AX_BOOTHS), s, 6.2f, gy), north_glow(i, s, 3, gy + 2, 7, WARM, 90);
            else if (m == 17) { stand(SC(AX_GATE), s, 5.4f, gy); north_glow(i, s, 5.4f, gy + 5.4f, 6, FIRE, 80); }
            else if (m % 4 == 2) stand_as(SC(AX_OAKS), s, 15 + more * 0.4f, gy, grown(q), 0);
            else if (m % 8 == 0 && s < 160) stand(m == 8 ? SC(AO_SHOP2) : SC(AX_BLOCK), s, 26, gy);
        } else { /* the village of five thousand years ago */
            if (m == 10) stand(SC(AX_TOWER), s, 15, gy);
            else if (m == 4 || m == 16) stand(SC(AX_PIT), s, 11, gy), north_glow(i, s, 8, gy + 1.2f, 5, FIRE, 70);
            else if (m == 7) stand(SC(AX_STORE), s, 11, gy);
            else if (m == 13) { stand(SC(AX_FIRE), s, 6, gy); north_glow(i, s, 6, gy + 1.6f, 8 + sinf(clock_now * 9) * 0.6f, FIRE, 150); if (s > 2 && s < 140) steam(i, hand * (edge + 6), gy + 2.4f); }
            else if (m % 2 == 1) stand_as(SC(AX_HIBA), s, 24 + more * 0.6f, gy, grown(q), 0);
            else if (m == 0) stand_as(SC(AX_HIBA), s, 9, gy, grown(q), 0);
        }
        break;
    case PL_SHIRAKAWA:
        if (k == (left ? 104 : 96)) water_cannons(i, s, gy);
        if (zone == 0) { /* the village */
            if (m == 3) stand(SC(SG_HOUSES), s, left ? 22 : 12, gy) /* its small house is on the right */;
            else if (m == 9) stand(SC(SG_HOUSE2), s, 16, gy);
            else if (m == 15) stand(SC(SG_HOUSE), s, 12, gy);
            else if ((m == 6 || m == 18) && !clear) { stand(SC(SG_LAMPS), s, 4.4f, gy); north_glow(i, s, 4.4f, gy + 0.8f, 2.6f, WARM, 110); }
            else if (m == 12 && !clear) stand(SC(SX_MAN), s, 5, gy);
            else if (m == 0) stand(SC(SG_MILL), s, 8.5f, gy);
            else if (m == 7) stand(SC(SX_CANNON), s, 5.4f, gy);
            else if (m == 5 || m == 17) stand_as(SC(SX_KAKI), s, 7.5f, gy, grown(q), 0);
        } else if (zone == 1) { /* fields */
            if (m == 10) stand(SC(SG_TEA), s, 9, gy);
            else if (m == 4) stand(SC(SX_KURA), s, 15, gy);
            else if (m == 14) stand(SC(SG_HOUSE), s, 27, gy);
            else if (m == 7 || m == 17) stand_as(SC(SX_KAKI), s, 6 + more * 0.5f, gy, grown(q), 0);
            else if (m == 1 || m == 19) stand_as(SC(SX_CEDARS), s, 18 + more, gy, grown(q), 0);
            else if (m == 13 && !clear) stand(SC(SX_MAN), s, 5, gy);
        } else if (zone == 2) { /* river; hot spring in the woods */
            if (left) { if (m == 10) { Pose p = PLAIN; p.yaw = -1.5707963f; add(SC(SG_BRIDGE), s, hand * (edge + 2.8f), gy + 0.8f, p); } break; }
            if (m == 10) { stand(SC(SX_BATH), s, 9, gy); north_glow(i, s, 9, gy + 2, 8, WARM, 60); if (s > 2 && s < 150) { steam(i, hand * (edge + 8), gy + 0.6f); steam(i, hand * (edge + 11), gy + 0.8f); } }
            else if (m % 2 == 0) stand_as(SC(SX_CEDARS), s, (m == 8 || m == 12 ? 15 : 8.5f) + more * 0.5f, gy, grown(q), 0);
            else if (m % 6 == 1) stand_as(SC(SG_CEDAR), s, 5.4f, gy, 0.7f, 0);
        } else { /* the shrine at the edge of the forest */
            if (m == 10) stand(SC(SX_SHRINE), s, 12, gy), north_glow(i, s, 12, gy + 2.6f, 7, WARM, 80);
            else if (m == 3 || m == 17) stand(SC(SX_KURA), s, 13, gy);
            else if ((m == 7 || m == 13) && !clear) { stand(SC(SG_LAMPS), s, 3.6f, gy); north_glow(i, s, 3.6f, gy + 0.8f, 2.6f, WARM, 110); }
            else if (m & 1) stand_as(SC(SX_CEDARS), s, 20 + more * 0.5f, gy, grown(q), 0);
            else if (m != 8 && m != 12) stand(SC(SX_WALL), s, 3.8f, gy);
        }
        break;
    case PL_HARUNA: {
        if (peaks_water(place, zone)) { /* the lake */
            if (m == 10) { stand(SC(RX_BOATS), s, 10, LAKE_Y + 0.7f); north_glow(i, s, 10, LAKE_Y + 3, 7, WARM, 70); }
            else if (m == 5 || m == 16) stand(SC(HR_SWANS), s, 10 + more, LAKE_Y);
            else if (m == 1 || m == 13) stand_as(m == 1 ? SC(HR_MAPLE) : SC(RX_GOLD), s, 1.9f, -0.2f, 0.9f, 0);
            break;
        }
        if (zone == 0 && left) { /* against the wall */
            if (n % 5 == 2 && !clear) stand(SC(HR_CHEVRON), s, 1.6f, gy + 0.8f);
            else if (n % 20 == 9) stand(SC(RX_MIRROR), s, 1.5f, gy + 1);
            break;
        }
        if (zone == OLD_ROAD) {
            if (k == 100) duel(s, gy);
            if (n % 6 == 2) stand(SC(HR_CHEVRON), s, 10.8f, gy + 1.0f);
            else if (!(n & 1)) stand_as(n % 6 ? SC(RX_CEDARS) : SC(RX_MAPLES), s, 16 + more * 0.5f, gy, grown(q), 0);
            break;
        }
        if (zone == 0) { /* the pass */
            if (m == 10) stand(SC(HR_FANS), s, 6, gy);
            else if (m == 4 && !clear) stand(SC(HR_HAIRPIN), s, 2.6f, gy + 1);
            else if (m == 15) stand(SC(RX_MIRROR), s, 2, gy + 1);
            else if (m % 2 == 0) stand_as(m % 6 == 0 ? SC(RX_CEDARS) : SC(RX_MAPLES), s, 15 + more * 0.5f, gy, grown(q), 0);
        } else if (zone == 1) { /* forest of the shrine */
            if (m == 10) { stand(SC(RX_SHRINE), s, 13, gy); north_glow(i, s, 13, gy + 3, 9, WARM, 80); }
            else if (m == 4) stand(SC(RX_FALL), s, 11, gy);
            else if (m == 15) stand(SC(RX_BRIDGE), s, 10, gy);
            else if (m % 2 == 0 && m != 14 && m != 16) stand_as(SC(RX_CEDARS), s, (m == 8 || m == 12 ? 14 : 8) + more * 0.5f, gy, grown(q), 0);
            else if (m % 6 == 1) stand_as(SC(HR_MAPLE), s, 5.8f, gy, 0.85f, 0);
        } else if (zone == 2) { /* hot-spring town */
            if (m == 10) { stand(SC(HR_STEPS), s, 15, gy); north_glow(i, s, 15, gy + 6, 9, WARM, 80); }
            else if (m == 3) { stand(SC(HR_TOFU), s, 10, gy); north_glow(i, s, 10, gy + 2, 6, WARM, 60); }
            else if (m == 17 || m == 6 || m == 14) { stand((here + (u32)m) & 1 ? SC(RX_INN) : SC(RX_INN2), s, m == 14 ? 28 : 12, gy); if (m == 17 && s > 2 && s < 140) steam(i, hand * (edge + 5), gy + 0.4f); }
            else if (m == 0) stand(SC(RX_BRIDGE), s, 9, gy);
            else if (m == 12 || m == 8) stand_as(SC(HR_MAPLE), s, 4.8f, gy, 0.8f, 0);
        } else { /* the shore, on the side of the hills */
            if (m == 9) { stand(SC(RX_VEND), s, 4.6f, gy); north_glow(i, s, 4.6f, gy + 1.4f, 4, (Rgb){ 226, 240, 255 }, 110); }
            else if (m == 6 || m == 7 || m == 11 || m == 12) parked(s, 6, gy, q, 1.35f);
            else if (m % 2 == 0) stand_as(m % 4 ? SC(RX_MAPLES) : SC(RX_GOLD), s, 13 + more * 0.6f, gy, grown(q), 0);
            else if (m == 1 || m == 17) stand_as(SC(RX_CEDARS), s, 10, gy, grown(q), 0);
        }
        break;
    }
    }
}
