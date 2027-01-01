/* The road of three lanes (CR_LANES=3, a trial of the version for testing), included by view.c. What stands beside the road
 * follows its edge by itself; the models that reach over it were made for four lanes, and are fitted here when they are loaded. */
#define ROAD_LESS ((4 - LANES) * LANE_W / 2)           /* metres by which each edge is nearer */
#define ROAD_K (LANES < 4 ? 0.85f : 1.0f)              /* width of the tunnels and of the passages, next to that of four lanes */
#define ROAD_WORN (LANES < 4 ? (int)(LANE_W / 2 / 18 * 2048) : 0) /* the worn tracks of the picture of the road, half a lane aside */
static void narrow_model(int src, Vtx *v, int n) {
    for (int i = 0; i < n; i++) {
        float *x = &v[i].x, far = fabsf(*x), in = *x > 0 ? -ROAD_LESS : ROAD_LESS;
        switch (src) {
        case SRC_PORTAL: case SRC_PS_GROVE: case SRC_PS_SHRINE: /* the front of a tunnel; its hill keeps its ends */
            if (far < 30) *x *= ROAD_K;
            break;
        case SRC_PS_CHERRY: case SRC_PS_LANTERNS: case SRC_PS_GATE: case SRC_PS_GATE_FAR: case SRC_PS_ROPE: case SRC_PS_TORO: case SRC_PS_RIB:
            *x *= ROAD_K;
            break;
        case SRC_PS_TOWER: case SRC_SE_PYLON: case SRC_WG_PYLON: /* the legs of the great bridges */
            *x += in;
            break;
        case SRC_SIGN: case SRC_SIGN2: /* the gantry, not its boards */
            if (v[i].z > -0.19f) *x *= (9.75f - ROAD_LESS) / 9.75f;
            break;
        case SRC_TOLL_GATE: case SRC_TOLL_GATE_FAR:
            if (far > 8) *x += in;                     /* the roof and its posts */
            else if (v[i].y > 5.7f) break;             /* the name */
            else if (far > 2.5f) *x += in;             /* two islands stay, one on each side of the middle lane */
            else { v[i].x = v[i].z = 0; v[i].y = -3; } /* the third is not there */
            break;
        default: return;
        }
    }
}
