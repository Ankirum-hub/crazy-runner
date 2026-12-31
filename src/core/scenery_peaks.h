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
    if (place == PL_HARUNA) backdrop(i, 4, e + hand * (zone == 2 ? 34 : 15), gy, gy + 11, UV(HARUNA_TREES));
}
/* models on one side; the arguments are those of north_roadside */
static void peaks_roadside(int i, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    static const Rgb WARM = { 255, 206, 130 }, FIRE = { 255, 150, 90 };
    float gy = LAND[place].gy;
    bool left = hand < 0, clear = left && k > 13 && k < 26; /* the road sign stands there */
    int m = n % 20; /* place in the zone, more or less */
    switch (place) {
    case PL_AOMORI:
        if (zone == 1) { /* the port */
            if (left) {
                if (m == 10) stand(SC(AO_FERRY), s, 12, BAY_Y + 0.6f);
                break;
            }
            if (m == 10) { stand(SC(AO_DELTA), s, 24, gy); break; }
            if (m == 3 || m == 17) stand(SC(AO_SHOP), s, 13, gy);
            else if (n % 4 == 1) { stand(SC(AO_LAMPS), s, 4.6f, gy); north_glow(i, s, 4.6f, gy + 3.4f, 4, WARM, 70); }
            break;
        }
        if (m == 5 || m == 14) { /* the floats */
            stand((n / 10 & 1) ^ (m == 14) ^ left ? SC(AO_HERO) : SC(AO_DEMON), s, 9.6f, gy);
            north_glow(i, s, 9.6f, gy + 6, 12, FIRE, 110);
        } else if ((m == 2 || m == 11) && !clear) stand(SC(AO_DANCERS), s, 6.4f, gy);
        else if ((m == 8 || m == 18) && !clear) { stand(SC(AO_GOLDFISH), s, 4.6f, gy); north_glow(i, s, 4.6f, gy + 4.2f, 4, FIRE, 70); }
        else if (!(n % 4)) stand(q & 1 ? SC(AO_SHOP) : SC(AO_SHOP2), s, 23, gy);
        break;
    case PL_SHIRAKAWA:
        if (zone == 0 || zone == 3) { /* the village */
            if (m == 3) stand(SC(SG_HOUSES), s, left ? 22 : 12, gy) /* its small house is on the right */;
            else if (m == 9) stand(SC(SG_HOUSE2), s, 16, gy);
            else if (m == 15) stand(SC(SG_HOUSE), s, 12, gy);
            else if ((m == 6 || m == 12 || m == 18) && !clear) { stand(SC(SG_LAMPS), s, 4.4f, gy); north_glow(i, s, 4.4f, gy + 0.8f, 2.6f, WARM, 110); }
            else if (m == 0 && zone) stand(SC(SG_MILL), s, 8.5f, gy);
        } else if (zone == 1) { /* fields */
            if (m == 10) stand(SC(SG_TEA), s, 9, gy);
            else if (m == 4) stand(SC(SG_HOUSE), s, 27, gy);
            else if (m == 16) stand(SC(SG_CEDARS), s, 15 + more, gy);
        } else if (left) { /* river */
            if (m == 10) { Pose p = PLAIN; p.yaw = -1.5707963f; add(SC(SG_BRIDGE), s, hand * (edge + 2.8f), gy + 0.8f, p); }
        } else if (!(n % 3)) stand(SC(SG_CEDARS), s, 9 + more * 0.6f, gy);
        else if (n % 9 == 4) stand(SC(SG_CEDAR), s, 5.4f, gy);
        break;
    case PL_HARUNA:
        if (peaks_water(place, zone)) {
            if (m == 6 || m == 15) stand(SC(HR_SWANS), s, 10 + more, LAKE_Y);
            else if (m == 1 || m == 11) stand(SC(HR_MAPLE), s, 1.9f, -0.2f);
            break;
        }
        if (zone == 0 && left) { /* against the wall */
            if (n % 5 == 2 && !clear) stand(SC(HR_CHEVRON), s, 1.6f, gy + 0.8f);
            break;
        }
        if (zone == 2) { /* hot-spring town */
            if (m == 10) { stand(SC(HR_STEPS), s, 15, gy); north_glow(i, s, 15, gy + 6, 9, WARM, 80); }
            else if (m == 3) { stand(SC(HR_TOFU), s, 10, gy); north_glow(i, s, 10, gy + 2, 6, WARM, 60); }
            else if (m == 17 || m == 6 || m == 14) stand(SC(HR_INN), s, m == 17 ? 11 : 27, gy);
            else if (m == 0) stand(SC(HR_MAPLE), s, 5.4f, gy);
            break;
        }
        if (m == 10) stand(SC(HR_FANS), s, 6, gy);
        else if (m == 4 && !clear) stand(SC(HR_HAIRPIN), s, 2.6f, gy + 1);
        else if (n % 3 == 0) stand(q & 1 ? SC(HR_MAPLES) : SC(HR_CEDARS), s, 9 + more * 0.5f, gy);
        else if (n % 6 == 5 && !clear) stand(SC(HR_MAPLE), s, 5.6f, gy);
        break;
    }
}
