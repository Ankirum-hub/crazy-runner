/* Part of scenery.h: Fuji, Hokkaido, the inland sea, Ito and Kyoto in four quarters each, the blocks of the two cities,
 * and the one thing to see in each place, once per leg. Models: tools/place_models_rich2.py. */
static bool is_rich2(int place) { return place == PL_FUJI || place == PL_HOKKAIDO || place == PL_SEA || place == PL_ITO || place == PL_KYOTO; }
#define MOMENT_AT 140 /* segment of the leg where it stands */
#define TRACK_FROM 84 /* the railway beside the road in Tokyo and in the countryside */
#define TRACK_TO 172
#define TRACK_WIDE 9.0f
static const Rgb LIT_WARM = { 255, 206, 130 }, LIT_PALE = { 226, 238, 255 };

static bool along_track(int k) { return hand > 0 && now_leg >= 0 && k >= TRACK_FROM && k < TRACK_TO; }
/* deck or ballast, and a train that overtakes the player: its place depends only on the distance driven */
static void railway(int i, float s, int k, float y, int mesh, bool high) {
    static const Rgb SIDE = { 92, 90, 120 }, TOP = { 66, 64, 92 }, RAIL = { 168, 170, 196 }, GRAVEL = { 104, 98, 104 };
    float a = hand * (edge + 2.6f), b = hand * (edge + 7.0f), mid = hand * (edge + 4.8f);
    Layer was = layer;
    layer = L_WORLD;
    if (reach == 1 || !(k & 1)) {
        strip(i, a, y, b, y, high ? TOP : GRAVEL);
        if (high) strip(i, a, y - 1.3f, a, y + 0.5f, SIDE);
        if (s < 110) for (int r = -1; r <= 1; r += 2) strip(i, mid + (float)r * 0.75f - 0.08f, y + 0.12f, mid + (float)r * 0.75f + 0.08f, y + 0.12f, RAIL);
    }
    if (high && !(k % 4) && s > 0) { /* a pillar */
        float p[4][3];
        at(&node[i], mid - 0.8f, y - 9, p[0]); at(&node[i], mid + 0.8f, y - 9, p[1]); at(&node[i], mid + 0.8f, y, p[2]); at(&node[i], mid - 0.8f, y, p[3]);
        quad(p[0], p[1], p[2], p[3], tint(SIDE, glow_tint[i]));
    }
    layer = was;
    float me = (float)(k * SEG_LEN) - s;
    for (int c = 0; c < (high ? 4 : 1); c++) {
        float rel = -30 + (me - TRACK_FROM * SEG_LEN - 20) * 0.7f - (float)c * 19.6f, at_m = me + rel;
        if ((int)floorf(at_m / SEG_LEN) != k || rel < -12 || at_m < TRACK_FROM * SEG_LEN + 10 || at_m > TRACK_TO * SEG_LEN - 10) continue;
        add(mesh, rel, mid, y, PLAIN);
        if (rel > 2 && rel < 170) { float e[3]; at(&node[i], mid, y + 2.8f, e); glow(e, 7, LIT_WARM, 60); layer = was; }
    }
}
/* what stands every third segment in the two cities */
static int city_block(bool osaka, int id, int side) {
    static const s16 OX[4][4] = { { SC(OX_CRAB), SC(OX_STACK), SC(OS_BLOCK), SC(OX_GAMES) }, { SC(OX_OFFICE), SC(OX_OFFICE), SC(OS_BLOCK) + 1, SC(OX_MANSION) },
                                  { SC(OX_MANSION), SC(OX_STACK), SC(OX_MANSION), SC(OS_BLOCK) + 2 }, { SC(OX_GAMES), SC(OS_BLOCK) + 3, SC(OX_STACK), SC(OS_BLOCK) + 4 } };
    static const s16 TK[4][4] = { { SC(TK_STEPS), SC(TK_TWINS), M_TOWER_A, M_TOWER_A + 3 }, { SC(TK_ALLEY), SC(TK_FLATS), SC(TK_ALLEY), M_TOWER_A + 1 },
                                  { SC(TK_HALL), M_TOWER_A + 2, SC(TK_ALLEY), M_TOWER_A + 4 }, { SC(TK_FLATS), M_TOWER_A + 5, SC(TK_TWINS), SC(TK_HALL) } };
    u32 zone = hash_u32((u32)(id / ZONE_LEN) * 2 + (side > 0) + 77) & 3;
    u32 pick = (u32)id / 3 & 3; /* never twice the same in a row */
    return osaka ? OX[zone][pick] : TK[zone][pick];
}

/* ---- things in the sky ------------------------------------------------------------------ */
static void firework(int i, float s, float x, float y, int n) { /* bursts one after the other above the lake */
    static const Rgb COL[4] = { { 255, 120, 120 }, { 255, 214, 120 }, { 130, 200, 255 }, { 214, 140, 255 } };
    float t = clock_now * 0.55f + (float)n * 0.37f, f = t - floorf(t), e[3], r = 18 * (1 - (1 - f) * (1 - f) * (1 - f));
    u32 q = hash_u32((u32)floorf(t) * 7 + (u32)n);
    if (s < 10 || s > 230) return;
    x += (float)(q & 15) - 8; y += (float)(q >> 4 & 7);
    int alpha = f < 0.5f ? 235 : (int)(470 * (1 - f));
    for (int k = 0; k < 14; k++) { /* sparks, each with its trail */
        float a = 6.2832f * ((float)k + 0.3f * (float)n) / 14, d = r * (k & 1 ? 0.62f : 1), cx = cosf(a), cy = sinf(a), in = d * (0.25f + 0.6f * f), w = 0.42f, p[4][3], fall = 5 * f * f;
        Rgb c = COL[(q >> (8 + (k & 1) * 2)) & 3];
        at(&node[i], x + cx * in + cy * 0.1f, y + cy * in - cx * 0.1f - fall * 0.5f, p[0]); at(&node[i], x + cx * d + cy * w, y + cy * d - cx * w - fall, p[1]);
        at(&node[i], x + cx * d - cy * w, y + cy * d + cx * w - fall, p[2]); at(&node[i], x + cx * in - cy * 0.1f, y + cy * in + cx * 0.1f - fall * 0.5f, p[3]);
        layer = L_GLOW;
        Vtx *o = room(6);
        if (!o) return;
        int u = VIEW_WHITE[0], v = VIEW_WHITE[1];
        o[0] = o[3] = vtx(p[0], c, alpha / 4, u, v); o[1] = vtx(p[1], c, alpha, u, v); o[2] = o[4] = vtx(p[2], c, alpha, u, v); o[5] = vtx(p[3], c, alpha / 4, u, v);
        if (k & 1) continue;
        at(&node[i], x + cx * d, y + cy * d - fall, e); glow(e, 2.2f, c, alpha);
    }
    if (f < 0.25f) { at(&node[i], x, y, e); glow(e, 9, (Rgb){ 255, 240, 220 }, (int)(600 * (0.25f - f))); }
}
static void aurora(void) { /* two curtains of light far ahead */
    static const Rgb LOW = { 60, 236, 170 }, HIGH = { 110, 70, 210 };
    if (now.time == TM_STORM || now.time == TM_DAWN || in_tube(150)) return;
    Node n = sample(165);
    layer = L_GLOW;
    for (int c = 0; c < 2; c++) for (int k = 0; k < 11; k++) {
        float x[2], y[2], a[2];
        for (int j = 0; j < 2; j++) {
            float u = (float)(k + j);
            x[j] = -150 + u * 27 + (float)c * 24; y[j] = 37 + (float)c * 13 + 6 * sinf(u * 0.8f + clock_now * 0.35f + (float)c * 2);
            a[j] = (0.6f + 0.4f * sinf(u * 1.7f - clock_now * 0.6f + (float)c)) * sinf(3.1416f * u / 11) * 175;
        }
        for (int part = 0; part < 2; part++) { /* a short fade below, a long one above */
            float p[4][3], lo = part ? 0 : -7, hi = part ? 27 : 0;
            at(&n, x[0], y[0] + lo, p[0]); at(&n, x[1], y[1] + lo, p[1]); at(&n, x[1] + hi * 0.2f, y[1] + hi, p[2]); at(&n, x[0] + hi * 0.2f, y[0] + hi, p[3]);
            Vtx *o = room(6);
            if (!o) return;
            int u = VIEW_WHITE[0], v = VIEW_WHITE[1], l0 = part ? (int)a[0] : 0, l1 = part ? (int)a[1] : 0, h0 = part ? 0 : (int)a[0], h1 = part ? 0 : (int)a[1];
            Rgb top = part ? HIGH : LOW;
            o[0] = o[3] = vtx(p[0], LOW, l0, u, v); o[1] = vtx(p[1], LOW, l1, u, v);
            o[2] = o[4] = vtx(p[2], top, h1, u, v); o[5] = vtx(p[3], top, h0, u, v);
        }
    }
}
/* the thing to see; true where nothing else may stand */
static bool moment(int i, float s, int place, int k) {
    float gy = LAND[place].gy;
    int d = k - MOMENT_AT;
    if (now_leg < 0 || k < MOMENT_AT - 60 || node != highway) return false;
    switch (place) {
    case PL_FUJI:
        if (hand > 0 && now.time != TM_STORM && k >= 110 && k <= 190 && k % 16 == 14) firework(i, s, 46, 30, k / 16);
        return false;
    case PL_TOWN:
        if (hand < 0 || abs(d) > 3) return false;
        if (!d) { stand(SC(TX_FESTIVAL), s, 14, gy); shine(i, s, 14, gy + 5, 13, LIT_WARM, 90); }
        return true;
    case PL_SEA:
        if (hand > 0 || k != 40 + MOMENT_AT) return false;
        add(SC(SX_FERRY), s + 14 * sinf(clock_now * 0.12f), -edge - 30, -9.4f, PLAIN); shine(i, s, 30, -4, 17, LIT_WARM, 80);
        return true;
    case PL_ITO:
        if (hand > 0 || abs(d) > 2) return false;
        if (!d) { stand(SC(IX_FAMILY), s, 4.2f, 0.1f); shine(i, s, 4.2f, 2.6f, 6, LIT_WARM, 90); }
        return true;
    case PL_KYOTO:
        if (hand < 0 || d < -5 || d > 3) return false;
        if (!d) { stand(SC(KX_GOLD), s, 17, gy + 0.55f); shine(i, s, 17, gy + 6, 15, (Rgb){ 255, 196, 90 }, 105); }
        return true;
    }
    return false;
}

/* ---- the quarters ------------------------------------------------------------------------ */
static void rich2_ground(int i, int place, u32 zone) { /* wild plants at the foot of the rail */
    float gy = LAND[place].gy, e = hand * edge;
    if (i >= 18 || place == PL_HOKKAIDO || (place == PL_FUJI && zone != 1) || (hand < 0 && (place == PL_SEA || place == PL_ITO)) || (place == PL_KYOTO && zone == 1)) return;
    backdrop(i, 2, e + hand * 1.7f, gy + 0.35f, gy + 2.7f, place == PL_FUJI ? UV(FUJI_SHRUB) : place == PL_SEA ? UV(SEA_SHRUB) : place == PL_ITO ? UV(ITO_SHRUB) : UV(KYOTO_SHRUB));
}
static void rich_fuji(int i, float s, int n, u32 zone, u32 q, float gy, float more) {
    int m = n % ZONE_LEN;
    if (zone == 0) { /* tea fields */
        if (m == 3) stand(SC(FX_TEAHOUSE), s, 15, gy);
        else if (m == 11) stand(SC(FX_HOTO), s, 12, gy), shine(i, s, 9, gy + 2, 7, LIT_WARM, 75);
        else if (m == 7 || m == 16) stand(SC(FU_FAN), s, 7 + more, gy);
        else if (m % 5 == 0) stand_as(m == 5 ? SC(FX_PINES) : SC(FX_MAPLE), s, 17 + more, gy, grown(q), 0);
    } else if (zone == 1) { /* forest, tents */
        if (m == 9 || m == 13) stand(SC(FX_CAMP), s, 7.5f, gy), shine(i, s, 7.5f, gy + 1.4f, 6, (Rgb){ 255, 170, 90 }, 105);
        else if (m == 4) stand(SC(FU_HUT), s, 12, gy);
        else if (!(m & 1)) stand_as(SC(FX_PINES), s, (m >= 8 && m <= 14 ? 14 : 8) + more * 0.4f, gy, grown(q), 0);
    } else if (zone == 2) { /* the lake on the right, its shore on the left */
        if (hand > 0) {
            if (m == 3 || m == 16) stand(SC(FX_PIER), s, 13, gy + 0.2f), shine(i, s, 13, gy + 3.6f, 4, LIT_WARM, 100);
            else if (m == 9) stand(SC(FU_TORII), s, 17, gy);
            else if (m == 12 || m == 6) stand_as(SC(FX_MAPLE), s, 4.6f, gy, 0.8f * grown(q), 0);
        } else if (m == 5 || m == 14) stand(SC(FX_PENSION), s, 13, gy), shine(i, s, 9, gy + 2.5f, 6, LIT_WARM, 60);
        else if (m % 3 == 1) stand_as(m & 1 ? SC(FX_MAPLE) : SC(FX_PINES), s, 8 + more * 0.5f, gy, grown(q), 0);
    } else { /* inns of the hot springs */
        if (m == 4) stand(SC(FX_RYOKAN), s, 15, gy), shine(i, s, 10, gy + 3, 9, LIT_WARM, 70);
        else if (m == 12) stand(SC(FX_HOTO), s, 12, gy), shine(i, s, 9, gy + 2, 7, LIT_WARM, 70);
        else if (m == 17) stand(SC(FX_PENSION), s, 14, gy);
        else if (m == 8 || m == 14 || m == 0) stand_as(SC(FX_MAPLE), s, 6 + more * 0.3f, gy, grown(q), 0);
        else if (m == 10) parked(s, 6.5f, gy, q, 1.5f);
    }
}
static void rich_hokkaido(int i, float s, int n, u32 zone, u32 q, float gy, float more) {
    static const Rgb SNOWLIT = { 255, 190, 110 };
    int m = n % ZONE_LEN;
    if (zone == 0) { /* farms in the snow */
        if (m == 5) stand(SC(HX_FARM), s, 17, gy), shine(i, s, 11, gy + 2, 7, SNOWLIT, 70);
        else if (m == 9 || m == 11 || m == 13) stand(SC(HX_FENCE), s, 5, gy);
        else if (m == 15) stand(SC(HX_HAY), s, 9, gy);
        else if (m == 18) stand(SC(HX_HOME1), s, 15, gy);
        else if (m == 1) stand_as(SC(HX_FIRS), s, 16, gy, grown(q), 0);
    } else if (zone == 1) { /* fir forest */
        if (m == 10) stand(SC(HX_CHAPEL), s, 13, gy), shine(i, s, 9, gy + 3, 7, SNOWLIT, 80);
        else if (!(m & 1)) stand_as(m % 6 == 2 ? SC(HO_FIRS) : SC(HX_FIRS), s, (m > 6 && m < 14 ? 17 : 8) + more * 0.4f, gy, grown(q), 0);
    } else if (zone == 2) { /* festival of the snow huts among the birches */
        if (m == 5 || m == 8 || m == 12) stand(SC(HX_IGLOOS), s, 7, gy), shine(i, s, 7, gy + 0.8f, 5, SNOWLIT, 125);
        else if (m == 10) stand(SC(HX_FEAST), s, 11, gy), shine(i, s, 11, gy + 6, 8, SNOWLIT, 70);
        else if (m % 3 == 0) stand_as(SC(HO_BIRCHES), s, 13 + more * 0.6f, gy, grown(q), 0);
    } else { /* a village */
        if (m == 3) stand(SC(HX_HOME1), s, 13, gy), shine(i, s, 9, gy + 2, 6, SNOWLIT, 60);
        else if (m == 8) stand(SC(HX_RAMEN), s, 10, gy), shine(i, s, 7, gy + 2, 7, (Rgb){ 255, 130, 80 }, 90);
        else if (m == 13) stand(SC(HX_HOME2), s, 13, gy), shine(i, s, 9, gy + 2, 6, SNOWLIT, 60);
        else if (m == 18) stand(SC(HX_FEAST), s, 8, gy), shine(i, s, 8, gy + 6, 7, SNOWLIT, 65);
        else if (m == 5 || m == 11) parked(s, 6.4f, gy, q, 1.5f);
        else if (m == 15) stand_as(SC(HX_FIRS), s, 14, gy, grown(q), 0);
    }
}
static void rich_sea(int i, float s, int n, int k, u32 zone, u32 q, float gy, float more) {
    int m = n % ZONE_LEN;
    if (hand < 0) { /* the water */
        if (k == 60) stand(SC(SE_TORII), s, 34, -9.6f);
        else if (k == 84 || k == 214) stand(SC(SE_LIGHT), s, 26, -9);
        else if (n % 40 == 24) stand_as(SC(SX_ISLE), s, 40, -9, 1.7f, 0);
        else if (n % 14 == 3) stand(SC(SE_BOAT), s, 22 + more * 4, -9);
        else if (n % 14 == 10) stand(SC(SE_RAFT), s, 20 + more * 2, -9);
        else if (n % 9 == 6) stand(SC(SE_PINE), s, 1.4f, -1.2f);
        return;
    }
    if (zone == 0) { /* houses on their terraces */
        if (m == 3 || m == 13) stand(SC(SX_TERRACES), s, 12, gy);
        else if (m == 8) stand(SC(SX_HOME), s, 11, gy);
        else if (m == 18) stand(SC(SX_PINES), s, 7, gy);
        else if (m == 6 || m == 16) stand_as(SC(SX_GROVE), s, 24, gy + 1, 1.2f, 0);
    } else if (zone == 1) { /* orange groves */
        if (m == 10) stand(SC(SX_HOME), s, 13, gy);
        else if (!(m & 1)) stand_as(SC(SX_GROVE), s, (m & 2 ? 6 : 12) + more * 0.4f, gy, grown(q), 0);
    } else if (zone == 2) { /* small harbour */
        if (m == 4 || m == 13) stand(SC(SX_HARBOUR), s, 13, gy), shine(i, s, 9, gy + 2, 7, LIT_PALE, 60);
        else if (m == 9) stand(SC(SX_STORE), s, 10, gy), shine(i, s, 7, gy + 2, 7, LIT_WARM, 80);
        else if (m == 17) stand(SC(SE_HOUSES), s, 12, gy);
        else if (m == 7 || m == 11) parked(s, 6, gy, q, 1.5f);
    } else { /* fishermen's street */
        if (m == 2 || m == 12) stand(SC(SE_HOUSES), s, 11, gy);
        else if (m == 7) stand(SC(SX_STORE), s, 10, gy), shine(i, s, 7, gy + 2, 7, LIT_WARM, 80);
        else if (m == 16) stand(SC(SX_TERRACES), s, 12, gy);
        else if (m == 10 || m == 5 || m == 19) stand_as(SC(SX_PINES), s, 6, gy, grown(q), 0);
    }
}
static void rich_ito(int i, float s, int n, int k, u32 zone, u32 q, float gy, float more) {
    static const Rgb ROSE = { 255, 130, 160 };
    int m = n % ZONE_LEN;
    if (hand < 0) { /* the beach road */
        if (n % 60 == 35 && abs(k - MOMENT_AT) > 8) { /* yuzu bath of the capybaras, on a quay */
            stand(SC(IT_CAPY), s, 7.4f, -0.1f); shine(i, s, 7.4f, 2.4f, 7, LIT_WARM, 90);
            if (s > 2 && s < 150) { steam(i, -edge - 5, 1.6f); steam(i, -edge - 10, 1.6f); }
        } else if (n % 60 >= 30 && n % 60 <= 36) return; /* nothing in front of it */
        else if (k == 84 || k == 190) stand(SC(SE_LIGHT), s, 26, -9);
        else if (n % 17 == 3) stand(SC(SE_BOAT), s, 24 + more * 4, -9);
        else if (n % 20 == 11) stand(SC(IT_FISH), s, 2.6f, -0.5f);
        else if (!(n % 5)) stand_as(SC(IT_PALM), s, 1.0f, -0.4f, grown(q), 0);
        return;
    }
    if (zone == 0) { /* great hotels */
        if (m == 4) stand(SC(IX_HOTEL), s, 19, gy), shine(i, s, 9, gy + 3, 11, LIT_WARM, 70);
        else if (m == 13) stand(SC(IX_STEPS), s, 17, gy), shine(i, s, 12, gy + 8, 10, ROSE, 50);
        else if (m == 9 || m == 18) stand_as(SC(IX_PALMS), s, 6, gy, grown(q), 0);
        else if (m == 7) parked(s, 6, gy, q, 1.5f);
    } else if (zone == 1) { /* wooden inns and baths */
        if (m == 3) stand(SC(IX_RYOKAN), s, 14, gy), shine(i, s, 9, gy + 3, 8, LIT_WARM, 75);
        else if (m == 9) { stand(SC(IT_BATH), s, 9, gy + 1.7f); if (s > 2 && s < 130) steam(i, edge + 9, gy + 2.6f); }
        else if (m == 14) stand(SC(IT_RYOKAN), s, 18, gy);
        else if (m == 7 || m == 18) stand_as(SC(IT_PALMS), s, 5, gy, grown(q), 0);
    } else if (zone == 2) { /* shops of the station street */
        if (m == 3 || m == 13) stand(SC(IX_SHOPS), s, 9.5f, gy), shine(i, s, 5.5f, gy + 2, 8, LIT_WARM, 75);
        else if (m == 8) stand(SC(IX_RYOKAN), s, 14, gy);
        else if (m == 18) stand(SC(IX_PALMS), s, 6, gy);
        else if (m == 6 && s < 150) stand(SC(IT_HOTEL2), s, 34, gy);
    } else { /* park by the sea */
        if (m == 5 || m == 14) stand(SC(IX_PARASOLS), s, 7, gy), shine(i, s, 7, gy + 2, 5, LIT_WARM, 70);
        else if (m == 10) stand(SC(IX_STEPS), s, 19, gy), shine(i, s, 14, gy + 8, 10, ROSE, 50);
        else if (m % 4 == 0) stand_as(SC(IX_PALMS), s, 8 + more * 0.6f, gy, grown(q), 0);
    }
}
static void rich_kyoto(int i, float s, int n, u32 zone, u32 q, float gy, float more) {
    int m = n % ZONE_LEN;
    if (zone == 0) { /* temples behind their walls */
        if (m == 4) stand(SC(KX_GATE), s, 11, gy), shine(i, s, 11, gy + 3, 6, LIT_WARM, 70);
        else if (m == 11) stand(SC(KY_TEMPLE), s, 19, gy);
        else if (m == 8 || m == 10 || m == 12 || m == 14) stand(SC(KX_WALL), s, 5.4f, gy);
        else if (m == 17) stand(SC(KX_PINE), s, 7, gy);
        else if (m == 0) stand(SC(KY_LANTERN), s, 4, gy);
        else if (m == 7) stand_as(SC(KX_GROVE), s, 22, gy, 1.1f, 0);
    } else if (zone == 1) { /* old streets */
        if (m == 3 || m == 8 || m == 15) stand(SC(KX_MACHIYAS), s, 9.5f, gy), shine(i, s, 5.5f, gy + 2, 9, LIT_WARM, 60);
        else if (m == 11) stand(SC(KX_TEA), s, 10, gy);
        else if (m == 0) stand(SC(KY_PAGODA), s, 27, gy);
    } else if (zone == 2) { /* bamboo, a path under the gates */
        if (m == 9 || m == 12 || m == 15) stand(SC(KY_TORII), s, 6.5f, gy);
        else if (m == 4) stand(SC(KX_TEA), s, 9, gy), shine(i, s, 6, gy + 2, 6, LIT_WARM, 70);
        else if (m % 2 == 0) stand_as(SC(KX_BAMBOO), s, (m > 7 && m < 17 ? 15 : 9) + more * 0.4f, gy, grown(q), 0);
    } else { /* gardens under the maples */
        if (m == 5) stand(SC(KX_BRIDGE), s, 9, gy);
        else if (m == 13) stand(SC(KY_PAGODA), s, 17, gy);
        else if (m == 9 || m == 1) stand(SC(KY_LANTERN), s, 4, gy);
        else if (m % 3 == 2) stand_as(SC(KX_GROVE), s, 9 + more * 0.7f, gy, grown(q), 0);
        else if (m == 16) stand(SC(KX_PINE), s, 6, gy);
    }
}
static void rich2_roadside(int i, int id, float s, int place, int n, int k, u32 zone, u32 q, float more) {
    float gy = LAND[place].gy;
    if (on_bridge(place, k)) { if (n % 24 == 5) stand(SC(SE_BOAT), s, 34 + more * 5, -9); else if (n % 24 == 15) stand_as(SC(SX_ISLE), s, 52, -9, 2.2f, 0); return; }
    if (place == PL_HOKKAIDO) {
        if (!(id % 6)) stand(SC(HO_ARROW), s, hand < 0 ? 1.2f : 1.0f, -0.3f);
        if (hand < 0 && k % 90 == 60) stand(SC(HO_DEER), s, 1.6f, 0);
    }
    if (k < 6) return;
    switch (place) {
    case PL_FUJI: rich_fuji(i, s, n, zone, q, gy, more); break;
    case PL_HOKKAIDO: rich_hokkaido(i, s, n, zone, q, gy, more); break;
    case PL_SEA: rich_sea(i, s, n, k, zone, q, gy, more); break;
    case PL_ITO: rich_ito(i, s, n, k, zone, q, gy, more); break;
    default: rich_kyoto(i, s, n, zone, q, gy, more);
    }
}
