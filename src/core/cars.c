#include "cars.h"
#include <string.h>

const Car CARS[CAR_COUNT] = {
    /*                 key          brand      model           turn score coins price paint */
    [CAR_HORIZON31] = { "horizon31", "ANKI",    "HORIZON 31",   3, 3, 3,    0, 0 },
    [CAR_MINIMO]    = { "minimo",    "TANAKA",  "MINIMO",       2, 3, 4,  500, 1 },
    [CAR_R12]       = { "r12",       "REN~",    "12 TURBO",     2, 4, 3,  800, 3 },
    [CAR_P520]      = { "p520",      "PAULO",   "520 GTX",      4, 3, 2, 1000, 10 },
    [CAR_BITE]      = { "bite",      "TANAKA",  "BITE",         5, 2, 2, 1500, 9 },
    [CAR_MATATA]    = { "matata",    "NATSUMI", "MATATA",       5, 3, 2, 2000, 5 },
    [CAR_HORIZON32] = { "horizon32", "ANKI",    "HORIZON 32",   4, 3, 3, 3000, 10 },
    [CAR_HORIZON33] = { "horizon33", "ANKI",    "HORIZON 33 500L", 5, 5, 5, 80000, PAINT_VIOLET },
    [CAR_HORIZON34] = { "horizon34", "ANKI",    "HORIZON 34",   4, 4, 3, 8000, 4 },
    [CAR_RAVEN]     = { "raven",     "BORSCHT", "DARK RAVEN",   5, 4, 2, 14500, 2 },
    [CAR_LADY]      = { "lady",      "ANKI",    "PRETTYLADY 30", 3, 3, 4, 5000, 3 },
    [CAR_PESTO]     = { "pesto",     "FIORINNA", "PESTOROSSO",  4, 4, 4, 20000, 5 },
    [CAR_E112]      = { "b112",      "BURITTO", "112",          5, 4, 3, 32000, 4 },
    [CAR_DORITO]    = { "dorito",    "NATSUMI", "DORITO",       4, 4, 2, 4000, 9 },
    [CAR_SPACE]     = { "space",     "NATSUMI", "SPACE",        3, 4, 3, 6500, 1 },
    [CAR_GTO]       = { "gto",       "TOTOCAT", "1000 GTO",     3, 3, 5, 12000, 1 },
    [CAR_B119]      = { "b119",      "BORSCHT", "119",          5, 2, 4, 6000, 12 },
    [CAR_GT45]      = { "gt45",      "FIORINNA", "GT45",        5, 5, 2, 40000, 5 },
    [CAR_COACH]     = { "coach",     "TORINO",  "COACH",        3, 5, 4, 24000, 1 },
    [CAR_B53]       = { "b53",       "BURITTO", "53",           2, 5, 5, 60000, 4 },
    [CAR_SOUL]      = { "soul",      "ROLI-POLI", "GOLD SOUL",  2, 4, 5, 16000, 13 },
    [CAR_XNS]       = { "xns",       "TANAKA",  "XNS",          5, 3, 3, 9500, 5 },
    /* the challenge cars: won, never sold */
    [CAR_T86]       = { "t86",       "TOTOCAT", "86",           5, 4, 3,    0, 1, WIN_RIVAL },
    [CAR_CAPY]      = { "capyvan",   "TANAKA",  "CAPYBARA VAN", 3, 4, 5,    0, 12, WIN_STAMPS },
    [CAR_COP]       = { "cop",       "TOTOCAT", "ARROW PATROL", 4, 5, 3,    0, 1, WIN_POLICE },
};
_Static_assert(CAR_COUNT <= CAR_MAX, "Garage.owned is too small");

static int rank(int car) { return CARS[car].win ? 1 << 30 : CARS[car].price; }
int car_place(int car) {
    int n = 0;
    for (int i = 0; i < CAR_COUNT; i++) n += rank(i) < rank(car) || (rank(i) == rank(car) && i < car);
    return n;
}
int car_step(int car, int dir) {
    int want = (car_place(car) + dir + CAR_COUNT) % CAR_COUNT;
    for (int i = 0; i < CAR_COUNT; i++) if (car_place(i) == want) return i;
    return car;
}

static float level(const float *k, int v) { return k[v < 1 ? 0 : v > 5 ? 4 : v - 1]; }
float car_turn(int car) { return level((const float[5]){ 0.78f, 0.89f, 1, 1.11f, 1.22f }, CARS[car].turn); }
static const float GAIN[5] = { 0.60f, 0.80f, 1, 1.25f, 1.50f }; /* the same scale for points and coins */
float car_score(int car) { return level(GAIN, CARS[car].score); }
float car_coins(int car) { return level(GAIN, CARS[car].coins); }

const Paint PAINTS[PAINT_COUNT] = { /* invented names */
    [0] = { "SHUTTER GREY", { 124, 122, 119 } }, [1] = { "PAPER WHITE", { 232, 232, 236 } }, [2] = { "ASPHALT BLACK", { 44, 44, 56 } },
    [3] = { "MIDNIGHT BLUE", { 34, 48, 118 } }, [4] = { "BAY BLUE", { 40, 108, 196 } }, [5] = { "SIGNAL RED", { 190, 34, 44 } },
    [6] = { "TOUGE GREEN", { 34, 104, 78 } }, [7] = { "SODIUM GOLD", { 206, 156, 66 } }, [9] = { "CANARY YELLOW", { 246, 200, 30 } },
    [10] = { "GUN GREY", { 84, 86, 94 } }, [12] = { "GULF BREEZE", { 126, 186, 214 } }, [13] = { "STERLING SILVER", { 156, 160, 170 } },
    [PAINT_VIOLET] = { "NIGHT VIOLET", { 84, 52, 148 } },
}; /* 8 was a second dark grey, 11 a second yellow, 14 a second blue */
const u8 PAINT_LIST[PAINT_SHOWN] = { 1, 13, 0, 10, 2, 3, 4, 12, 6, 9, 7, 5, PAINT_VIOLET };
int paint_of(int car, int saved) {
    if (saved == 11) return car == CAR_HORIZON33 ? PAINT_VIOLET : 9;
    return saved == 8 ? 10 : saved == 14 ? 4 : saved < 0 || saved >= PAINT_COUNT ? CARS[car].paint : saved;
}
int paint_step(int paint, int dir) {
    int k = 0;
    while (k < PAINT_SHOWN - 1 && PAINT_LIST[k] != paint) k++;
    return PAINT_LIST[(k + dir + PAINT_SHOWN) % PAINT_SHOWN];
}

const Livery LIVERIES[LIVERY_COUNT] = { /* invented characters and brands, drawn by tools/liveries */
    { "", "NO LIVERY", "", { 0 } }, { "kurumi", "KURUMI", "TWIN TURBO", { 0 } }, { "koharu", "KOHARU", "SIDE DRIFT", { 0 } },
    { "shiori", "SHIORI", "COLD START", { 0 } }, { "lune", "LUNE", "NIGHT WITCH", { 0 } }, { "momoka", "MOMOKA", "FULL SERVICE", { 0 } },
    { "karusamui", "KARUSAMUI", "COOL AIR", { 12, 92, 196 } }, { "ramenboro", "RAMENBORO", "RAMEN", { 216, 32, 44 } },
};
bool livery_is_team(int livery) { Rgb c = LIVERIES[livery].team; return c.r || c.g || c.b; }

const char *const PART_KIND_NAME[PART_KINDS] = { "RIMS", "WING", "NEON", "CHARM" };
const Part PARTS[PART_KINDS][PART_MAX] = {
    [PART_RIMS] = { { "stock", "FACTORY", "", 0, { 0 } }, { "six", "TOUGE SIX", "", 600, { 0 } }, { "mesh", "GOLD MESH", "", 1200, { 0 } },
                    { "deep", "DEEP DISH", "", 1800, { 0 } }, { "fan", "TURBO FAN", "", 2500, { 0 } }, { "sakura", "SAKURA", "", 3500, { 0 } } },
    [PART_WING] = { { "stock", "FACTORY", "", 0, { 0 } }, { "duck", "DUCKTAIL", "", 800, { 0 } }, { "gt", "GT WING", "", 1800, { 0 } },
                    { "twin", "TWIN DECK", "", 3000, { 0 } }, { "sky", "SKY WING", "", 5000, { 0 } } },
    [PART_NEON] = { { "none", "NO NEON", "", 0, { 0 } }, { "pink", "PINK", "", 1500, { 255, 70, 170 } }, { "cyan", "CYAN", "", 1500, { 60, 210, 255 } },
                    { "green", "GREEN", "", 1500, { 80, 255, 120 } }, { "violet", "VIOLET", "", 1500, { 160, 90, 255 } }, { "rainbow", "RAINBOW", "", 6000, { 255, 255, 255 } } },
    [PART_CHARM] = { { "none", "NO CHARM", "", 0, { 0 } },
                     { "safety", "SAFETY", "THE POLICE GIVES UP 2 S SOONER", 2000, { 36, 74, 170 } },
                     { "fortune", "FORTUNE", "5% MORE COINS", 2500, { 214, 158, 30 } },
                     { "victory", "VICTORY", "5% MORE POINTS", 2500, { 196, 30, 44 } },
                     { "bonds", "BONDS", "THE MAGNET LASTS 3 S LONGER", 1500, { 232, 92, 150 } },
                     { "wind", "WIND", "THE TURBO LASTS 1.5 S LONGER", 2000, { 34, 150, 160 } },
                     { "luck", "LUCK", "A BONUS COMES 15% SOONER", 2000, { 52, 140, 74 } } },
};
_Static_assert(CHARM_COUNT <= PART_MAX && RIMS_COUNT <= PART_MAX && WING_COUNT <= PART_MAX && NEON_COUNT <= PART_MAX, "PART_MAX is too small");
int part_count(int kind) { return (const int[PART_KINDS]){ RIMS_COUNT, WING_COUNT, NEON_COUNT, CHARM_COUNT }[kind]; }
int part_find(int kind, const char *key) {
    for (int i = 0; i < part_count(kind); i++) if (!strcmp(PARTS[kind][i].key, key)) return i;
    return -1;
}
