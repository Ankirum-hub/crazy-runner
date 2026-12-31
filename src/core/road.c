#include "road.h"

u32 rng_next(u32 *s) {
    u32 x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
float rng_float(u32 *s) { return (float)(rng_next(s) >> 8) / 16777216.0f; }
int rng_int(u32 *s, int n) { return (int)((rng_next(s) >> 8) % (u32)n); }
u32 hash_u32(u32 x) {
    x ^= x >> 16; x *= 0x45D9F3Bu; x ^= x >> 16; x *= 0x45D9F3Bu; x ^= x >> 16;
    return x;
}

void road_init(Road *r, u32 seed) {
    r->rng = seed ^ 0xA5A5F00Du;
    r->next = -8;
    r->curve = r->grade = r->target_curve = r->target_grade = 0;
    r->stretch = 1;
    r->left = 28; /* straight and flat start */
    r->calm_from = r->calm_to = 0;
}
void road_calm(Road *r, int from, int to) { r->calm_from = from; r->calm_to = to; }

void road_ensure(Road *r, int upto) {
    while (r->next <= upto) {
        bool calm = r->next >= r->calm_from && r->next < r->calm_to;
        float slow = calm ? 1 : r->stretch;
        if (calm) { r->left = 0; r->target_curve = r->target_grade = 0; }
        else if (r->left-- <= 0) {
            float c = rng_float(&r->rng), g = rng_float(&r->rng);
            r->left = (int)((float)(18 + rng_int(&r->rng, 26)) * r->stretch);
            r->target_curve = c < 0.28f ? 0 : (0.0015f + 0.0033f * rng_float(&r->rng)) * (c < 0.64f ? 1 : -1) / r->stretch;
            r->target_grade = g < 0.35f ? 0 : (0.02f + 0.05f * rng_float(&r->rng)) * (g < 0.68f ? 1 : -1);
        }
        r->curve += (r->target_curve - r->curve) * 0.16f / slow;
        r->grade += (r->target_grade - r->grade) * 0.13f / slow;
        Seg *s = &r->seg[r->next & (ROAD_RING - 1)];
        s->curve = r->curve;
        s->grade = r->grade;
        r->next++;
    }
}
