#include "cars.h"

const Car CARS[CAR_COUNT] = {
    /*                 key          brand      model           turn jump coins price paint */
    [CAR_HORIZON31] = { "horizon31", "ANKI",    "HORIZON 31",   3, 3, 3,    0, 0 },
    [CAR_MINIMO]    = { "minimo",    "TANAKA",  "MINIMO",       2, 3, 4,  500, 1 },
    [CAR_R12]       = { "r12",       "REN~",    "12 TURBO",     2, 4, 3,  800, 3 },
    [CAR_P520]      = { "p520",      "PAULO",   "520 GTX",      4, 3, 2, 1000, 8 },
    [CAR_BITE]      = { "bite",      "TANAKA",  "BITE",         5, 2, 2, 1500, 9 },
    [CAR_MATATA]    = { "matata",    "NATSUMI", "MATATA",       5, 3, 2, 2000, 5 },
    [CAR_HORIZON32] = { "horizon32", "ANKI",    "HORIZON 32",   4, 3, 3, 3000, 10 },
    [CAR_HORIZON33] = { "horizon33", "ANKI",    "HORIZON 33 500L", 5, 5, 5, 100000, 11 },
};
_Static_assert(CAR_COUNT <= CAR_MAX, "Garage.owned is too small");

static float level(const float *k, int v) { return k[v < 1 ? 0 : v > 5 ? 4 : v - 1]; }
float car_turn(int car) { return level((const float[5]){ 0.78f, 0.89f, 1, 1.11f, 1.22f }, CARS[car].turn); }
float car_jump(int car) { return level((const float[5]){ 0.90f, 0.95f, 1, 1.07f, 1.14f }, CARS[car].jump); }
float car_coins(int car) { return level((const float[5]){ 0.60f, 0.80f, 1, 1.25f, 1.50f }, CARS[car].coins); }

const Paint PAINTS[PAINT_COUNT] = { /* invented names */
    { "SHUTTER GREY", { 124, 122, 119 } }, { "PAPER WHITE", { 232, 232, 236 } }, { "ASPHALT BLACK", { 44, 44, 56 } },
    { "MIDNIGHT BLUE", { 34, 48, 118 } }, { "BAY BLUE", { 40, 108, 196 } }, { "SIGNAL RED", { 190, 34, 44 } },
    { "TOUGE GREEN", { 34, 104, 78 } }, { "SODIUM GOLD", { 206, 156, 66 } }, { "ANTHRACITE", { 62, 70, 82 } },
    { "CANARY YELLOW", { 246, 200, 30 } }, { "GUN GREY", { 84, 86, 94 } }, { "SUNRISE YELLOW", { 250, 184, 24 } },
};

const Livery LIVERIES[LIVERY_COUNT] = { /* invented characters and brands, drawn by tools/liveries */
    { "", "NO LIVERY", "", { 0 } }, { "kurumi", "KURUMI", "TWIN TURBO", { 0 } }, { "koharu", "KOHARU", "SIDE DRIFT", { 0 } },
    { "shiori", "SHIORI", "COLD START", { 0 } }, { "lune", "LUNE", "NIGHT WITCH", { 0 } }, { "momoka", "MOMOKA", "FULL SERVICE", { 0 } },
    { "karusamui", "KARUSAMUI", "COOL AIR", { 12, 92, 196 } }, { "ramenboro", "RAMENBORO", "RAMEN", { 216, 32, 44 } },
};
bool livery_is_team(int livery) { Rgb c = LIVERIES[livery].team; return c.r || c.g || c.b; }
