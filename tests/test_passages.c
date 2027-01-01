/* What stands in the passages between two places: nothing through the shell, nothing where the camera or a vehicle may be. */
#include "../src/core/view.c"
#include <stdlib.h>
#define CAM_X (LANES == 4 ? 6.0f : 4.5f) /* the camera stays within, see build_camera */
#define CAM_Y 10.1f
static float half_width(int wood, float y) { /* of the shell at that height */
    for (int k = 0; k < 6; k++) {
        const float *a = SHELL[wood][k], *b = SHELL[wood][k + 1];
        if (y <= b[1]) return a[0] + (b[0] - a[0]) * fmaxf(0, (y - a[1]) / (b[1] - a[1]));
    }
    return -1;
}
int main(void) {
    static const struct { const char *name; int mesh, wood; bool leaves; } M[] = { /* leaves: branches may go into the foliage of the shell */
        { "PS_CHERRY", SC(PS_CHERRY), 1, true }, { "PS_LANTERNS", SC(PS_LANTERNS), 1, false }, { "PS_GATE", SC(PS_GATE), 1, false }, { "PS_GATE_FAR", SC(PS_GATE_FAR), 1, false },
        { "PS_ROPE", SC(PS_ROPE), 1, false }, { "PS_TORO", SC(PS_TORO), 1, false }, { "PS_RIB", SC(PS_RIB), 0, false } };
    static Vtx v[20000];
    int bad = 0;
    for (size_t m = 0; m < sizeof M / sizeof *M; m++) {
        int n = view_mesh(M[m].mesh)->nv, out_ = 0, cam = 0, road = 0;
        float low = 99, most = -99;
        view_mesh_vertices(M[m].mesh, v);
        for (int i = 0; i < n; i++) {
            float x = fabsf(v[i].x), y = v[i].y, room_ = half_width(M[m].wood, y) - x;
            if (!M[m].leaves && room_ < -0.02f) out_++;
            if (-room_ > most) most = -room_;
            if (x < CAM_X) { if (y < low) low = y; cam += y < CAM_Y; }
            road += x < EDGE - 0.25f && y < 6;
        }
        printf("%-12s %4d vertices, %5.2f m out of the shell at most, lowest over the camera %5.2f m: %d through the shell, %d in the camera's way, %d over the road\n", M[m].name, n, most, low, out_, cam, road);
        bad += out_ + cam + road;
    }
    printf(bad ? "%d IN THE WAY\n" : "PASSAGES CLEAR\n", bad);
    return bad != 0;
}
