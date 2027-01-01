#include "view.h"
#include "stamps.h"
#include "../gen/atlas_uv.h"
#include "../gen/places_uv.h"
#include "../gen/ui_uv.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ---- meshes ------------------------------------------------------------------------ */
static const struct { u16 src; Rgb paint; } INST[M_FAR] = {
    [M_POLICE] = { SRC_PATROL, { 255, 255, 255 } },
    /* saloons, by how often they are seen */
    [M_SEDAN0] = { SRC_ROYAL, { 240, 240, 244 } },       [M_SEDAN0 + 1] = { SRC_SENTINEL, { 40, 62, 122 } },
    [M_SEDAN0 + 2] = { SRC_ARROW, { 46, 46, 58 } },      [M_SEDAN0 + 3] = { SRC_SENTINEL, { 170, 176, 188 } },
    [M_SEDAN0 + 4] = { SRC_ROYAL_TAXI, { 238, 160, 44 } }, [M_SEDAN0 + 5] = { SRC_ARROW, { 236, 234, 230 } },
    [M_SEDAN0 + 6] = { SRC_SENTINEL, { 150, 44, 52 } },
    [M_TRUCK0] = { SRC_TRUCK_A, { 44, 90, 190 } },
    [M_TRUCK1] = { SRC_TRUCK_B, { 40, 136, 146 } },  [M_TRUCK2] = { SRC_TRUCK_C, { 118, 66, 142 } },
    [M_RAMP] = { SRC_RAMP, { 255, 255, 255 } },      [M_PICKUP] = { SRC_PICKUP, { 40, 40, 52 } },
    [M_POUET0] = { SRC_POUET, { 244, 168, 190 } },   [M_POUET1] = { SRC_POUET, { 150, 214, 190 } },
    [M_POUET2] = { SRC_POUET, { 150, 192, 232 } },   [M_ESTATE0] = { SRC_ESTATE, { 116, 132, 96 } },
    [M_ESTATE1] = { SRC_ESTATE, { 176, 128, 78 } },  [M_BOSO0] = { SRC_BOSO, { 122, 52, 168 } },
    [M_BOSO1] = { SRC_BOSO, { 230, 84, 140 } },      [M_DEKO] = { SRC_DEKO, { 96, 30, 130 } },
    [M_CARGO] = { SRC_CARGO, { 232, 126, 44 } },     [M_COACH] = { SRC_COACH, { 0, 0, 0 } },
    [M_TANKER] = { SRC_TANKER, { 40, 84, 176 } },    [M_RESCUE] = { SRC_RESCUE, { 0, 0, 0 } },
    [M_ITASHA0] = { SRC_ITASHA_1, { 240, 240, 244 } }, [M_ITASHA1] = { SRC_ITASHA_2, { 240, 240, 244 } },
    [M_SWEET] = { SRC_SWEET, { 0, 0, 0 } },          [M_CRATE] = { SRC_CRATE, { 0, 0, 0 } },
    [M_LAND0] = { SRC_LAND, { 206, 178, 126 } },     [M_LAND1] = { SRC_LAND, { 62, 104, 84 } },   [M_LAND2] = { SRC_LAND, { 176, 52, 46 } },
    [M_TAXI] = { SRC_TAXI, { 40, 150, 92 } },        [M_FARM0] = { SRC_FARM, { 214, 74, 40 } },    [M_FARM1] = { SRC_FARM, { 48, 104, 172 } },
    [M_BIKE0] = { SRC_BIKE, { 122, 52, 168 } },      [M_BIKE1] = { SRC_BIKE, { 226, 60, 110 } },    [M_BIKE_CHIEF] = { SRC_BIKE_FLAG, { 246, 190, 52 } },
    [M_BOSS_A] = { SRC_BOSS_A, { 0, 0, 0 } },        [M_BOSS_B] = { SRC_BOSS_B, { 0, 0, 0 } },      [M_BOSS_CAB] = { SRC_BOSS_CAB, { 0, 0, 0 } },
    [M_BOSS_RAMP] = { SRC_BOSS_RAMP, { 0, 0, 0 } },  [M_BOSS_STEP] = { SRC_BOSS_STEP, { 0, 0, 0 } }, [M_BOSS_DECK] = { SRC_BOSS_DECK, { 0, 0, 0 } },
    [M_LANTERN] = { SRC_LANTERN, { 0, 0, 0 } },
    [M_LOGS] = { SRC_LOGS, { 46, 112, 92 } },        [M_LOG] = { SRC_LOG, { 0, 0, 0 } },
    [M_WORKS0] = { SRC_WORKS_DIG, { 0, 0, 0 } },     [M_WORKS1] = { SRC_WORKS_LAMP, { 0, 0, 0 } }, [M_TRENCH] = { SRC_WORKS_DITCH, { 0, 0, 0 } },
    [M_PIPE] = { SRC_WORKS_PIPE, { 0, 0, 0 } },      [M_WORKS_SIGN] = { SRC_WORKS_SIGN, { 0, 0, 0 } },
    [M_WORKS_MAN] = { SRC_WORKS_MAN, { 0, 0, 0 } },  [M_WORKS_ARM] = { SRC_WORKS_ARM, { 0, 0, 0 } },
    [M_GACHA] = { SRC_GACHA, { 0, 0, 0 } },          [M_GACHA_KNOB] = { SRC_GACHA_KNOB, { 0, 0, 0 } },
    [M_CAPSULE_TOP] = { SRC_CAPSULE_TOP, { 0, 0, 0 } }, [M_CAPSULE_FOOT] = { SRC_CAPSULE_FOOT, { 0, 0, 0 } },
    [M_TOLL] = { SRC_TOLL_GATE, { 0, 0, 0 } }, [M_TOLL_OPEN] = { SRC_TOLL_OPEN, { 0, 0, 0 } }, [M_TOLL_FAST] = { SRC_TOLL_FAST, { 0, 0, 0 } },
    [M_TOLL_SHUT] = { SRC_TOLL_SHUT, { 0, 0, 0 } }, [M_TOLL_BAR] = { SRC_TOLL_BAR, { 0, 0, 0 } }, [M_RIOT] = { SRC_RIOT_BUS, { 0, 0, 0 } }, [M_CONE] = { SRC_CONE, { 0, 0, 0 } }, [M_POTATO] = { SRC_POTATO, { 0, 0, 0 } },
    [M_RIM] = { SRC_RIM_SIX, { 0 } }, [M_RIM + 1] = { SRC_RIM_MESH, { 0 } }, [M_RIM + 2] = { SRC_RIM_DEEP, { 0 } }, [M_RIM + 3] = { SRC_RIM_FAN, { 0 } }, [M_RIM + 4] = { SRC_RIM_SAKURA, { 0 } },
    [M_WING] = { SRC_WING_DUCK, { 0 } }, [M_WING + 1] = { SRC_WING_GT, { 0 } }, [M_WING + 2] = { SRC_WING_TWIN, { 0 } }, [M_WING + 3] = { SRC_WING_SKY, { 0 } },
    [M_CHARM] = { SRC_CHARM_SAFETY, { 0 } }, [M_CHARM + 1] = { SRC_CHARM_FORTUNE, { 0 } }, [M_CHARM + 2] = { SRC_CHARM_VICTORY, { 0 } },
    [M_CHARM + 3] = { SRC_CHARM_BONDS, { 0 } }, [M_CHARM + 4] = { SRC_CHARM_WIND, { 0 } }, [M_CHARM + 5] = { SRC_CHARM_LUCK, { 0 } }, [M_MIRROR] = { SRC_MIRROR, { 0 } },
    [M_DECOR] = { SRC_DECOR_2, { 0 } }, [M_DECOR + 1] = { SRC_DECOR_3, { 0 } }, [M_DECOR + 2] = { SRC_DECOR_4, { 0 } }, [M_DECOR + 3] = { SRC_DECOR_5, { 0 } }, [M_DECOR + 4] = { SRC_DECOR_6, { 0 } },
    [M_PAW] = { SRC_DECOR_PAW, { 0 } },
    [M_COIN] = { SRC_COIN, { 0, 0, 0 } },            [M_TOWER_A] = { SRC_TOWER_A, { 0, 0, 0 } },
    [M_TOWER_B] = { SRC_TOWER_B, { 0, 0, 0 } },      [M_TOWER_C] = { SRC_TOWER_C, { 0, 0, 0 } },
    [M_TOWER_D] = { SRC_TOWER_D, { 0, 0, 0 } },      [M_TOWER_E] = { SRC_TOWER_E, { 0, 0, 0 } },
    [M_TOWER_F] = { SRC_TOWER_F, { 0, 0, 0 } },      [M_LAMP] = { SRC_LAMP, { 0, 0, 0 } },
    [M_SIGN] = { SRC_SIGN, { 0, 0, 0 } },            [M_SIGN2] = { SRC_SIGN2, { 0, 0, 0 } },
    [M_EXIT_SIGN] = { SRC_EXIT_SIGN, { 0, 0, 0 } },  [M_EXIT_GORE] = { SRC_EXIT_GORE, { 0, 0, 0 } },
    [M_REST_SIGN] = { SRC_REST_SIGN, { 0, 0, 0 } }, [M_REST_GORE] = { SRC_REST_GORE, { 0, 0, 0 } }, [M_REST_VEND] = { SRC_REST_VEND, { 0, 0, 0 } }, [M_REST_SHOP] = { SRC_REST_SHOP, { 0, 0, 0 } },
    [M_REST_COFFEE] = { SRC_REST_COFFEE, { 0, 0, 0 } }, [M_REST_RAMEN] = { SRC_REST_RAMEN, { 0, 0, 0 } }, [M_REST_FUEL] = { SRC_REST_FUEL, { 0, 0, 0 } },
    [M_REST_CAT] = { SRC_REST_CAT, { 0, 0, 0 } }, [M_REST_PAW] = { SRC_REST_PAW, { 0, 0, 0 } },
    [M_OVERPASS] = { SRC_OVERPASS, { 0, 0, 0 } },    [M_SAKURA] = { SRC_SAKURA, { 0, 0, 0 } },
    [M_GIRL] = { SRC_GIRL, { 0, 0, 0 } },            [M_GIRL_HEAD] = { SRC_GIRL_HEAD, { 0, 0, 0 } },
    [M_GIRL_ARM] = { SRC_GIRL_ARM, { 0, 0, 0 } },    [M_GIRL_LIDS] = { SRC_GIRL_LIDS, { 0, 0, 0 } },
    [M_GIRL_SEAT] = { SRC_GIRL_SEAT, { 0, 0, 0 } },  [M_GIRL_SEAT_HEAD] = { SRC_GIRL_SEAT_HEAD, { 0, 0, 0 } },
    [M_GIRL_OFFICE] = { SRC_GIRL_OFFICE, { 0, 0, 0 } }, [M_GIRL_OFFICE_ARM] = { SRC_GIRL_OFFICE_ARM, { 0, 0, 0 } },
    [M_GIRL_OFFICE_SEAT] = { SRC_GIRL_OFFICE_SEAT, { 0, 0, 0 } }, [M_GIRL_RACER] = { SRC_GIRL_RACER, { 0, 0, 0 } },
    [M_GIRL_RACER_ARM] = { SRC_GIRL_RACER_ARM, { 0, 0, 0 } }, [M_GIRL_RACER_SEAT] = { SRC_GIRL_RACER_SEAT, { 0, 0, 0 } },
    [M_GIRL_MAID] = { SRC_GIRL_MAID, { 0, 0, 0 } },
    [M_GIRL_MAID_ARM] = { SRC_GIRL_MAID_ARM, { 0, 0, 0 } },
    [M_GIRL_MAID_SEAT] = { SRC_GIRL_MAID_SEAT, { 0, 0, 0 } },
    [M_GIRL_MAID_HAT] = { SRC_GIRL_MAID_HAT, { 0, 0, 0 } },
    [M_GIRL_HAKAMA] = { SRC_GIRL_HAKAMA, { 0, 0, 0 } },
    [M_GIRL_HAKAMA_ARM] = { SRC_GIRL_HAKAMA_ARM, { 0, 0, 0 } },
    [M_GIRL_HAKAMA_SEAT] = { SRC_GIRL_HAKAMA_SEAT, { 0, 0, 0 } },
    [M_GIRL_HAKAMA_HAT] = { SRC_GIRL_HAKAMA_HAT, { 0, 0, 0 } },
    [M_GIRL_IDOL] = { SRC_GIRL_IDOL, { 0, 0, 0 } },
    [M_GIRL_IDOL_ARM] = { SRC_GIRL_IDOL_ARM, { 0, 0, 0 } },
    [M_GIRL_IDOL_SEAT] = { SRC_GIRL_IDOL_SEAT, { 0, 0, 0 } },
    [M_GIRL_IDOL_HAT] = { SRC_GIRL_IDOL_HAT, { 0, 0, 0 } },
    [M_GIRL_DESIGNER] = { SRC_GIRL_DESIGNER, { 0, 0, 0 } },
    [M_GIRL_DESIGNER_ARM] = { SRC_GIRL_DESIGNER_ARM, { 0, 0, 0 } },
    [M_GIRL_DESIGNER_SEAT] = { SRC_GIRL_DESIGNER_SEAT, { 0, 0, 0 } },
    [M_GIRL_DESIGNER_HAT] = { SRC_GIRL_DESIGNER_HAT, { 0, 0, 0 } },
    [M_GIRL_PRINCESS] = { SRC_GIRL_PRINCESS, { 0, 0, 0 } },
    [M_GIRL_PRINCESS_ARM] = { SRC_GIRL_PRINCESS_ARM, { 0, 0, 0 } },
    [M_GIRL_PRINCESS_SEAT] = { SRC_GIRL_PRINCESS_SEAT, { 0, 0, 0 } },
    [M_GIRL_PRINCESS_HAT] = { SRC_GIRL_PRINCESS_HAT, { 0, 0, 0 } },
    [M_GIRL_KIMONO] = { SRC_GIRL_KIMONO, { 0, 0, 0 } },
    [M_GIRL_KIMONO_ARM] = { SRC_GIRL_KIMONO_ARM, { 0, 0, 0 } },
    [M_GIRL_KIMONO_SEAT] = { SRC_GIRL_KIMONO_SEAT, { 0, 0, 0 } },
    [M_GIRL_KIMONO_HAT] = { SRC_GIRL_KIMONO_HAT, { 0, 0, 0 } },
    [M_GIRL_RABBIT] = { SRC_GIRL_RABBIT, { 0, 0, 0 } },
    [M_GIRL_RABBIT_ARM] = { SRC_GIRL_RABBIT_ARM, { 0, 0, 0 } },
    [M_GIRL_RABBIT_SEAT] = { SRC_GIRL_RABBIT_SEAT, { 0, 0, 0 } },
    [M_GIRL_RABBIT_HAT] = { SRC_GIRL_RABBIT_HAT, { 0, 0, 0 } },
    [M_GIRL_CAPYBARA] = { SRC_GIRL_CAPYBARA, { 0, 0, 0 } },
    [M_GIRL_CAPYBARA_ARM] = { SRC_GIRL_CAPYBARA_ARM, { 0, 0, 0 } },
    [M_GIRL_CAPYBARA_SEAT] = { SRC_GIRL_CAPYBARA_SEAT, { 0, 0, 0 } },
    [M_GIRL_CAPYBARA_HEAD] = { SRC_GIRL_CAPYBARA_HEAD, { 0, 0, 0 } },
    [M_GIRL_CAPYBARA_SEAT_HEAD] = { SRC_GIRL_CAPYBARA_SEAT_HEAD, { 0, 0, 0 } },
};
/* The model of each car of cars.h. Lengths in metres. */
typedef struct {
    u16 src, wheel, art;      /* SRC_ ids of the body, of one wheel and of the livery */
    float wx, wy, zf, zr;     /* wheels: half track, height of the axle (= radius), front and rear axle */
    float wxr;                /* half track of the rear wheels where it differs, else 0 */
    float ws;                 /* size of the wheel model: 1 = as modelled */
    float lx[2], ly, lz;      /* tail lamps: inner and outer distance from the middle, height, rear end */
    float hw, hl, rear;       /* half width and half length of the shadow; where the car ends behind */
    float top, mz;            /* height of the roof (or roll bar) and place along the car where the magnet is bolted */
    float seat[3];            /* hip point of the driver in an open car, all 0 = closed car */
} CarLook;
static const CarLook CAR_LOOK[CAR_COUNT] = { /* measured on the models of tools/player_cars.py */
    [CAR_HORIZON31] = { .src = SRC_HORIZON, .wheel = SRC_WHEEL, .art = SRC_HORIZON_ART, .wx = 0.76f, .wy = 0.31f, .zf = 1.32f, .zr = -1.30f, .ws = 1,
                        .lx = { 0.45f, 0.63f }, .ly = 0.717f, .lz = -2.30f, .hw = 0.95f, .hl = 2.2f, .rear = -2.37f, .top = 1.285f, .mz = -0.32f },
    [CAR_MINIMO] = { .src = SRC_CAR_MINIMO, .wheel = SRC_WHEEL_MINIMO, .art = SRC_CAR_MINIMO_ART, .wx = 0.70f, .wy = 0.28f, .zf = 0.98f, .zr = -1.02f, .ws = 1,
                     .lx = { 0.55f, 0.64f }, .ly = 0.508f, .lz = -1.855f, .hw = 0.84f, .hl = 1.75f, .rear = -1.80f, .top = 1.745f, .mz = 0.70f },
    [CAR_R12] = { .src = SRC_CAR_R12, .wheel = SRC_WHEEL_R12, .art = SRC_CAR_R12_ART, .wx = 0.775f, .wy = 0.315f, .zf = 1.33f, .zr = -1.28f, .ws = 1,
                  .lx = { 0.35f, 0.60f }, .ly = 0.71f, .lz = -2.28f, .hw = 0.96f, .hl = 2.2f, .rear = -2.38f, .top = 1.38f, .mz = -0.40f },
    [CAR_P520] = { .src = SRC_CAR_P520, .wheel = SRC_WHEEL_P520, .art = SRC_CAR_P520_ART, .wx = 0.745f, .wy = 0.30f, .zf = 1.22f, .zr = -1.20f, .ws = 1,
                   .lx = { 0.57f, 0.60f }, .ly = 0.727f, .lz = -1.90f, .hw = 0.92f, .hl = 1.85f, .rear = -1.95f, .top = 1.375f, .mz = -0.65f },
    [CAR_BITE] = { .src = SRC_CAR_BITE, .wheel = SRC_WHEEL_BITE, .art = SRC_CAR_BITE_ART, .wx = 0.685f, .wy = 0.275f, .zf = 1.13f, .zr = -1.14f, .ws = 1,
                   .lx = { 0.41f, 0.52f }, .ly = 0.665f, .lz = -1.83f, .hw = 0.85f, .hl = 1.72f, .rear = -1.80f, .top = 1.20f, .mz = -0.28f },
    [CAR_MATATA] = { .src = SRC_CAR_MATATA, .wheel = SRC_WHEEL_MATATA, .art = SRC_CAR_MATATA_ART, .wx = 0.765f, .wy = 0.30f, .zf = 1.15f, .zr = -1.13f, .ws = 1,
                     .lx = { 0.40f, 0.55f }, .ly = 0.635f, .lz = -2.06f, .hw = 0.93f, .hl = 1.95f, .rear = -2.04f, .top = 1.335f, .mz = -0.88f, .seat = { 0.34f, 0.54f, -0.35f } },
    [CAR_HORIZON32] = { .src = SRC_CAR_H32, .wheel = SRC_WHEEL_H32, .art = SRC_CAR_H32_ART, .wx = 0.80f, .wy = 0.325f, .zf = 1.31f, .zr = -1.30f, .ws = 1,
                        .lx = { 0.41f, 0.63f }, .ly = 0.745f, .lz = -2.30f, .hw = 0.98f, .hl = 2.2f, .rear = -2.38f, .top = 1.33f, .mz = -0.38f },
    [CAR_HORIZON33] = { .src = SRC_CAR_H33, .wheel = SRC_WHEEL_H33, .art = SRC_CAR_H33_ART, .wx = 0.815f, .wy = 0.335f, .zf = 1.36f, .zr = -1.36f, .ws = 1,
                        .lx = { 0.42f, 0.63f }, .ly = 0.745f, .lz = -2.36f, .hw = 1.0f, .hl = 2.28f, .rear = -2.44f, .top = 1.34f, .mz = -0.36f },
    [CAR_HORIZON34] = { .src = SRC_CAR_H34, .wheel = SRC_WHEEL_H34, .art = SRC_CAR_H34_ART, .wx = 0.815f, .wy = 0.335f, .zf = 1.33f, .zr = -1.33f, .ws = 1,
        .lx = { 0.375f, 0.615f }, .ly = 0.76f, .lz = -2.32f, .hw = 1.0f, .hl = 2.28f, .rear = -2.42f, .top = 1.36f, .mz = -0.42f },
    [CAR_RAVEN] = { .src = SRC_CAR_RAVEN, .wheel = SRC_WHEEL_RAVEN, .art = SRC_CAR_RAVEN_ART, .wx = 0.765f, .wxr = 0.83f, .wy = 0.32f, .zf = 1.13f, .zr = -1.13f, .ws = 1,
        .lx = { 0.39f, 0.62f }, .ly = 0.64f, .lz = -2.1f, .hw = 0.98f, .hl = 2.05f, .rear = -2.18f, .top = 1.325f, .mz = -0.18f },
    [CAR_LADY] = { .src = SRC_CAR_LADY, .wheel = SRC_WHEEL_LADY, .art = SRC_CAR_LADY_ART, .wx = 0.745f, .wy = 0.315f, .zf = 1.15f, .zr = -1.17f, .ws = 1,
        .lx = { 0.42f, 0.58f }, .ly = 0.7f, .lz = -2.06f, .hw = 0.9f, .hl = 2.02f, .rear = -2.12f, .top = 1.285f, .mz = -0.3f },
    [CAR_PESTO] = { .src = SRC_CAR_PESTO, .wheel = SRC_WHEEL_PESTO, .art = SRC_CAR_PESTO_ART, .wx = 0.82f, .wxr = 0.89f, .wy = 0.325f, .zf = 1.29f, .zr = -1.27f, .ws = 1,
        .lx = { 0.54f, 0.74f }, .ly = 0.69f, .lz = -2.22f, .hw = 1.04f, .hl = 2.2f, .rear = -2.28f, .top = 1.165f, .mz = -0.18f },
    [CAR_E112] = { .src = SRC_CAR_E112, .wheel = SRC_WHEEL_E112, .art = SRC_CAR_E112_ART, .wx = 0.835f, .wxr = 0.87f, .wy = 0.335f, .zf = 1.28f, .zr = -1.27f, .ws = 1,
        .lx = { 0.52f, 0.68f }, .ly = 0.665f, .lz = -2.18f, .hw = 1.04f, .hl = 2.2f, .rear = -2.27f, .top = 1.18f, .mz = -0.18f },
    [CAR_DORITO] = { .src = SRC_CAR_DORITO, .wheel = SRC_WHEEL_DORITO, .art = SRC_CAR_DORITO_ART, .wx = 0.8f, .wy = 0.325f, .zf = 1.22f, .zr = -1.21f, .ws = 1,
        .lx = { 0.52f, 0.71f }, .ly = 0.705f, .lz = -2.20f, .hw = 0.97f, .hl = 2.1f, .rear = -2.25f, .top = 1.222f, .mz = -0.36f },
    [CAR_SPACE] = { .src = SRC_CAR_SPACE, .wheel = SRC_WHEEL_SPACE, .art = SRC_CAR_SPACE_ART, .wx = 0.73f, .wy = 0.31f, .zf = 1.14f, .zr = -1.05f, .ws = 1,
        .lx = { 0.42f, 0.52f }, .ly = 0.67f, .lz = -2.15f, .hw = 0.88f, .hl = 2.05f, .rear = -2.18f, .top = 1.2f, .mz = -0.22f },
    [CAR_GTO] = { .src = SRC_CAR_GTO, .wheel = SRC_WHEEL_GTO, .art = SRC_CAR_GTO_ART, .wx = 0.74f, .wy = 0.315f, .zf = 1.17f, .zr = -1.16f, .ws = 1,
        .lx = { 0.375f, 0.51f }, .ly = 0.505f, .lz = -2.18f, .hw = 0.9f, .hl = 2.05f, .rear = -2.22f, .top = 1.2f, .mz = -0.28f },
    [CAR_B119] = { .src = SRC_CAR_B119, .wheel = SRC_WHEEL_B119, .art = SRC_CAR_B119_ART, .wx = 0.765f, .wxr = 0.775f, .wy = 0.32f, .zf = 1.13f, .zr = -1.13f, .ws = 1,
        .lx = { 0.42f, 0.62f }, .ly = 0.675f, .lz = -2.1f, .hw = 0.96f, .hl = 2.05f, .rear = -2.16f, .top = 1.325f, .mz = -0.18f },
    [CAR_GT45] = { .src = SRC_CAR_GT45, .wheel = SRC_WHEEL_GT45, .art = SRC_CAR_GT45_ART, .wx = 0.86f, .wxr = 0.9f, .wy = 0.335f, .zf = 1.23f, .zr = -1.22f, .ws = 1,
        .lx = { 0.55f, 0.765f }, .ly = 0.742f, .lz = -2.2f, .hw = 1.06f, .hl = 2.25f, .rear = -2.24f, .top = 1.175f, .mz = -0.18f },
    [CAR_COACH] = { .src = SRC_CAR_COACH, .wheel = SRC_WHEEL_COACH, .art = SRC_CAR_COACH_ART, .wx = 0.8f, .wxr = 0.86f, .wy = 0.335f, .zf = 1.25f, .zr = -1.2f, .ws = 1,
        .lx = { 0.37f, 0.58f }, .ly = 0.735f, .lz = -2.12f, .hw = 1.06f, .hl = 2.2f, .rear = -2.18f, .top = 1.115f, .mz = -0.24f },
    [CAR_B53] = { .src = SRC_CAR_B53, .wheel = SRC_WHEEL_B53, .art = SRC_CAR_B53_ART, .wx = 0.61f, .wy = 0.36f, .zf = 1.26f, .zr = -1.18f, .ws = 1,
        .lx = { 0.33f, 0.33f }, .ly = 0.62f, .lz = -1.72f, .hw = 0.74f, .hl = 1.85f, .rear = -1.98f, .top = 1.0f, .mz = -1.05f, .seat = { 0.17f, 0.54f, -0.42f } },
    [CAR_SOUL] = { .src = SRC_CAR_SOUL, .wheel = SRC_WHEEL_SOUL, .art = SRC_CAR_SOUL_ART, .wx = 0.835f, .wy = 0.335f, .zf = 1.44f, .zr = -1.42f, .ws = 1,
        .lx = { 0.41f, 0.66f }, .ly = 0.7f, .lz = -2.52f, .hw = 1.02f, .hl = 2.5f, .rear = -2.6f, .top = 1.47f, .mz = -0.42f },
    [CAR_XNS] = { .src = SRC_CAR_XNS, .wheel = SRC_WHEEL_XNS, .art = SRC_CAR_XNS_ART, .wx = 0.8f, .wxr = 0.815f, .wy = 0.325f, .zf = 1.23f, .zr = -1.3f, .ws = 1,
        .lx = { 0.52f, 0.72f }, .ly = 0.705f, .lz = -2.28f, .hw = 1.0f, .hl = 2.18f, .rear = -2.34f, .top = 1.18f, .mz = -0.18f },
    [CAR_T86] = { .src = SRC_CAR_T86, .wheel = SRC_WHEEL_T86, .art = SRC_CAR_T86_ART, .wx = 0.745f, .wy = 0.305f, .zf = 1.19f, .zr = -1.18f, .ws = 1,
        .lx = { 0.42f, 0.62f }, .ly = 0.70f, .lz = -2.14f, .hw = 0.93f, .hl = 2.1f, .rear = -2.28f, .top = 1.295f, .mz = -0.42f },
    [CAR_CAPY] = { .src = SRC_CAR_CAPY, .wheel = SRC_WHEEL_CAPY, .art = SRC_CAR_CAPY_ART, .wx = 0.655f, .wy = 0.265f, .zf = 0.96f, .zr = -0.94f, .ws = 1,
        .lx = { 0.58f, 0.59f }, .ly = 0.71f, .lz = -1.60f, .hw = 0.82f, .hl = 1.6f, .rear = -1.68f, .top = 1.50f, .mz = 0.45f },
    [CAR_COP] = { .src = SRC_CAR_COP, .wheel = SRC_WHEEL_COP, .art = SRC_CAR_COP_ART, .wx = 0.75f, .wy = 0.30f, .zf = 1.26f, .zr = -1.24f, .ws = 1,
        .lx = { 0.40f, 0.66f }, .ly = 0.675f, .lz = -2.15f, .hw = 0.95f, .hl = 2.15f, .rear = -2.27f, .top = 1.24f, .mz = -0.05f },
};
/* Where a wing bought in the garage stands: height and place along the car of the rear end of the boot, width (1 = the HORIZON 31).
 * A car without a row here would get it at the height of the road: add one with each new car. */
static const float WING_AT[CAR_COUNT][3] = {
    [CAR_HORIZON31] = { 0.88f, -2.20f, 1 }, [CAR_MINIMO] = { 0.94f, -1.62f, 0.92f }, [CAR_R12] = { 0.96f, -2.18f, 1 }, [CAR_P520] = { 1.34f, -1.36f, 0.86f },
    [CAR_BITE] = { 0.85f, -1.64f, 0.88f }, [CAR_MATATA] = { 0.85f, -1.86f, 0.96f }, [CAR_HORIZON32] = { 0.94f, -2.22f, 1.02f }, [CAR_HORIZON33] = { 0.93f, -2.28f, 1.03f },
    [CAR_HORIZON34] = { 0.97f, -2.16f, 1.03f }, [CAR_RAVEN] = { 0.87f, -1.88f, 0.96f }, [CAR_LADY] = { 0.90f, -1.86f, 0.94f }, [CAR_PESTO] = { 0.94f, -2.08f, 1.06f },
    [CAR_E112] = { 0.92f, -2.06f, 1.06f }, [CAR_DORITO] = { 0.89f, -2.06f, 1 }, [CAR_SPACE] = { 0.79f, -1.95f, 0.9f }, [CAR_GTO] = { 0.84f, -1.98f, 0.92f },
    [CAR_B119] = { 0.87f, -1.88f, 0.96f }, [CAR_GT45] = { 0.975f, -2.04f, 1.08f }, [CAR_COACH] = { 0.96f, -1.98f, 1.04f }, [CAR_B53] = { 0.70f, -1.70f, 0.66f },
    [CAR_SOUL] = { 0.94f, -2.38f, 1.06f }, [CAR_XNS] = { 0.93f, -2.16f, 1.02f },
    [CAR_T86] = { 0.885f, -2.03f, 0.94f }, [CAR_CAPY] = { 1.47f, -1.42f, 0.82f }, [CAR_COP] = { 0.90f, -2.05f, 0.95f },
};
static float track(const CarLook *c, int front) { return front || !c->wxr ? c->wx : c->wxr; }
int view_livery_loaded;
int view_card_loaded;
int view_card(const Game *g) {
    if (game_record_beaten(g)) return CARD_COUNT + 3; /* her face: see record_view.h */
    if (g->state == ST_GARAGE && garage.album && garage.reveal && !garage.turned) return CARD_COUNT + garage.reveal; /* its back, or the question mark */
    return g->state != ST_GARAGE || !garage.album ? 0 : garage_has_card(garage.card) ? garage.card + 1 : garage.card == CARD_SECRET ? CARD_COUNT + 2 : CARD_COUNT + 1;
}
int view_livery(const Game *g) { return garage.livery[g->state == ST_GARAGE ? garage.shown : g->car]; }
static bool is_car(int id) { return id >= M_CAR && id <= M_CAR_LAST; }
static int source(int id) { /* SRC_ id of a mesh, near version */
    id %= M_FAR;
    if (id >= M_ART && id <= M_ART_LAST) return CAR_LOOK[id - M_ART].art;
    if (id >= M_SECRET && id <= M_SECRET_LAST) return CAR_LOOK[CAR_T86 + id - M_SECRET].src;
    if (id >= M_SCENE && id <= M_SCENE_LAST) return SRC_SCENE_FIRST + id - M_SCENE;
    return is_car(id) ? CAR_LOOK[id - M_CAR].src : id >= M_WHEEL && id <= M_WHEEL_LAST ? CAR_LOOK[id - M_WHEEL].wheel : INST[id].src;
}
static const u16 FAR_SRC[SRC_COUNT] = { /* 0 = none */
    [SRC_ROYAL] = SRC_ROYAL_FAR, [SRC_ROYAL_TAXI] = SRC_ROYAL_TAXI_FAR, [SRC_ARROW] = SRC_ARROW_FAR, [SRC_SENTINEL] = SRC_SENTINEL_FAR, [SRC_TRUCK_A] = SRC_TRUCK_A_FAR,
    [SRC_TRUCK_B] = SRC_TRUCK_B_FAR, [SRC_TRUCK_C] = SRC_TRUCK_C_FAR, [SRC_RAMP] = SRC_RAMP_FAR, [SRC_PICKUP] = SRC_PICKUP_FAR, [SRC_LAND] = SRC_LAND_FAR,
    [SRC_POUET] = SRC_POUET_FAR, [SRC_ESTATE] = SRC_ESTATE_FAR, [SRC_BOSO] = SRC_BOSO_FAR, [SRC_DEKO] = SRC_DEKO_FAR, [SRC_CARGO] = SRC_CARGO_FAR,
    [SRC_ITASHA_1] = SRC_ITASHA_1_FAR, [SRC_ITASHA_2] = SRC_ITASHA_2_FAR,
    [SRC_COACH] = SRC_COACH_FAR, [SRC_TANKER] = SRC_TANKER_FAR, [SRC_RESCUE] = SRC_RESCUE_FAR, [SRC_SWEET] = SRC_SWEET_FAR,
    [SRC_TAXI] = SRC_TAXI_FAR, [SRC_FARM] = SRC_FARM_FAR, [SRC_LOGS] = SRC_LOGS_FAR, [SRC_LOG] = SRC_LOG_FAR,
    [SRC_WORKS_DIG] = SRC_WORKS_DIG_FAR, [SRC_WORKS_LAMP] = SRC_WORKS_LAMP_FAR, [SRC_WORKS_DITCH] = SRC_WORKS_DITCH_FAR, [SRC_WORKS_PIPE] = SRC_WORKS_PIPE_FAR,
    [SRC_BIKE] = SRC_BIKE_FAR, [SRC_BIKE_FLAG] = SRC_BIKE_FLAG_FAR, [SRC_BOSS_A] = SRC_BOSS_A_FAR, [SRC_BOSS_B] = SRC_BOSS_B_FAR, [SRC_BOSS_CAB] = SRC_BOSS_CAB_FAR,
    [SRC_BOSS_RAMP] = SRC_BOSS_RAMP_FAR, [SRC_BOSS_STEP] = SRC_BOSS_STEP_FAR, [SRC_BOSS_DECK] = SRC_BOSS_DECK_FAR, [SRC_LANTERN] = SRC_LANTERN_FAR,
    [SRC_TOLL_GATE] = SRC_TOLL_GATE_FAR, [SRC_RIOT_BUS] = SRC_RIOT_BUS_FAR,
    [SRC_REST_SIGN] = SRC_REST_SIGN_FAR, [SRC_REST_GORE] = SRC_REST_GORE_FAR, [SRC_REST_VEND] = SRC_REST_VEND_FAR, [SRC_REST_SHOP] = SRC_REST_SHOP_FAR, [SRC_REST_COFFEE] = SRC_REST_COFFEE_FAR,
    [SRC_REST_RAMEN] = SRC_REST_RAMEN_FAR, [SRC_REST_FUEL] = SRC_REST_FUEL_FAR, [SRC_REST_CAT] = SRC_REST_CAT_FAR, [SRC_REST_PAW] = SRC_REST_PAW_FAR,
    [SRC_COIN] = SRC_COIN_FAR, [SRC_LAMP] = SRC_LAMP_FAR, [SRC_SAKURA] = SRC_SAKURA_FAR,
#define X(name) [SRC_##name] = SRC_##name##_FAR,
    SRC_SCENE_FAR(X)
#undef X
};
float view_detail = 1;
#ifdef CR_PC
int view_w = 640, view_keys;
float view_shift;
bool view_quit;
Rect view_logo;
#define CONSOLE __attribute__((unused)) /* pages this build does not show */
#define VIEW_SIDE (0.53f * (float)view_w / VIEW_H + fabsf(view_shift)) /* what a wide window shows */
#define VIEW_ONE 1 /* one screen: the workshop stays behind the options */
#define VIEW_LINE 0.55f /* finer ink: a large screen needs less */
#else
#define CONSOLE
#define VIEW_SIDE 0.92f
#define VIEW_ONE 0
#define VIEW_LINE 1.0f
#endif
const Mesh *view_mesh(int id) {
    int near = source(id);
    return &g_src_meshes[id >= M_FAR && FAR_SRC[near] ? FAR_SRC[near] : near];
}

/* Same formula as tone() in tools/build_models.py. */
static Rgb tone_color(Rgb c, int t) {
    if (t == 2) return c;
    float k = t == 1 ? 0.80f : 0.56f;
    int r = (int)(c.r * k) + (t == 1 ? 6 : 10), g = (int)(c.g * k), b = (int)(c.b * k) + (t == 1 ? 16 : 30);
    return (Rgb){ (u8)(r > 255 ? 255 : r), (u8)g, (u8)(b > 255 ? 255 : b) };
}
static Rgb car_paint(int car) { /* a racing livery brings the colour of its team */
    int l = garage.livery[car];
    return livery_is_team(l) ? LIVERIES[l].team : PAINTS[garage.paint[car]].c;
}
#include "narrow.h"
void view_mesh_vertices(int id, Vtx *out) {
    const Mesh *m = view_mesh(id);
    const int wing = is_car(id) && garage_part(PART_WING, id - M_CAR) ? g_wing_from[source(id)] : 0; /* another wing: that of the factory shrinks to nothing */
    for (int i = 0; i < m->nv; i++) {
        out[i] = m->v[i];
        if (wing && i >= wing) { out[i].x = 0; out[i].y = 0.5f; out[i].z = 0; }
        if (out[i].a >= 250 && out[i].a < 255) {
            Rgb c = tone_color(is_car(id) ? car_paint(id - M_CAR) : INST[id % M_FAR].paint, out[i].a - 250);
            out[i].r = c.r; out[i].g = c.g; out[i].b = c.b;
        }
        out[i].a = 255;
        if (id >= M_SECRET && id <= M_SECRET_LAST) { out[i].r = 14; out[i].g = 11; out[i].b = 32; if (out[i].nw < 3) out[i].nw = 3; } /* a dark shape, lamps and words too; M_CAR + id keeps its looks for the rival */
    }
    if (LANES < 4) narrow_model(source(id), out, m->nv);
}

/* ---- the light of one place at one hour ------------ */
typedef struct {
    Rgb sky_top, ground, park, fog, line, wall_top;
    Rgb shade, lamp;          /* tint of things between two street lamps, and right under one */
    float amb[3], warm[3];    /* same for the vehicles: between lamps, and what a lamp adds */
} Biome;
static const Biome TOKYO_NIGHT = {
    .sky_top = { 9, 11, 36 }, .ground = { 30, 28, 62 }, .park = { 36, 44, 70 }, .fog = { 66, 54, 104 },
    .line = { 236, 232, 236 }, .wall_top = { 206, 202, 220 }, .shade = { 150, 154, 204 }, .lamp = { 255, 220, 176 },
    .amb = { 0.70f, 0.74f, 0.96f }, .warm = { 0.42f, 0.26f, -0.06f },
};
static const Biome HOUR[TM_COUNT] = { /* everywhere else; the fog is the foot of the sky */
    [TM_NIGHT] = { .ground = { 30, 28, 62 }, .line = { 236, 232, 236 }, .wall_top = { 206, 202, 220 }, .shade = { 150, 154, 204 }, .lamp = { 255, 220, 176 },
                   .amb = { 0.70f, 0.74f, 0.96f }, .warm = { 0.42f, 0.26f, -0.06f } },
    [TM_DAWN] = { .ground = { 104, 106, 138 }, .line = { 244, 240, 240 }, .wall_top = { 224, 218, 228 }, .shade = { 212, 212, 236 }, .lamp = { 255, 236, 214 },
                  .amb = { 0.92f, 0.90f, 1.0f }, .warm = { 0.12f, 0.08f, 0 } },
    [TM_DUSK] = { .ground = { 84, 54, 92 }, .line = { 244, 232, 230 }, .wall_top = { 220, 202, 214 }, .shade = { 214, 164, 178 }, .lamp = { 255, 206, 160 },
                  .amb = { 0.96f, 0.76f, 0.82f }, .warm = { 0.22f, 0.16f, -0.02f } },
    [TM_STORM] = { .ground = { 34, 36, 58 }, .line = { 224, 224, 232 }, .wall_top = { 186, 188, 206 }, .shade = { 144, 150, 186 }, .lamp = { 250, 214, 174 },
                   .amb = { 0.68f, 0.72f, 0.90f }, .warm = { 0.38f, 0.24f, -0.04f } },
};
static const Rgb FOOT[PL_COUNT][TM_COUNT] = PLACE_FOOT;

/* ---- helpers --------------------------------------------------------------------------- */
/* the road across, in metres from its middle */
#define EDGE (LANES * LANE_W / 2 + 1.4f) /* the rail on both sides */
#define LINE (EDGE - 1.3f)               /* the white line along the shoulder */
#define OTHER (EDGE + 8.6f)              /* far rail of the other carriageway, on the right because Japan drives on the left */
#define BACK 4
#define AHEAD 41
#define NODES (BACK + AHEAD + 1)
typedef struct { float x, y, z, h, p; } Node;
static float cam_eye[3];
static float zoom;  /* see moods.h: < 1 while the view is widened */
static int in_season(int mesh);
static Node *node; /* the road being built: see exit_view.h */
static float node0; /* distance from the player to node[0] */
static RenderList *out;

const u8 CARD_ORDER[CARD_LAYERS] = { L_WORLD, L_SHADOW, L_BEAM, L_SKY, L_PLACE, L_SMOKE, L_GLOW };
const int LAYER_AT[L_COUNT + 1] = { 0, 240, 960, 3860, 11460, 12760, 13960, 15360, MAX_DYN };
const s16 VIEW_WHITE[2] = { (UV_WHITE_U0 + UV_WHITE_U1) / 2, (UV_WHITE_V0 + UV_WHITE_V1) / 2 };
typedef struct { s16 u0, v0, u1, v1; } Uv;
#define UV(name) ((Uv){ UV_##name })
static Layer layer;

static Vtx *room(int n) { /* space for n vertices in the current layer */
    int at = LAYER_AT[layer] + out->n[layer];
    if (at + n > LAYER_AT[layer + 1]) return NULL;
    out->n[layer] += n;
    return out->dyn + at;
}
static Vtx vtx(const float *p, Rgb c, int a, int u, int v) {
    return (Vtx){ p[0], p[1], p[2], 0, 0, 0, 3, c.r, c.g, c.b, (u8)a, (s16)u, (s16)v };
}
static void tri(const float *a, const float *b, const float *c, Rgb k) {
    Vtx *o = room(3);
    if (!o) return;
    o[0] = vtx(a, k, 255, VIEW_WHITE[0], VIEW_WHITE[1]);
    o[1] = vtx(b, k, 255, VIEW_WHITE[0], VIEW_WHITE[1]);
    o[2] = vtx(c, k, 255, VIEW_WHITE[0], VIEW_WHITE[1]);
}
/* plain colour from edge ab (colour k) to edge dc (colour k2) */
static void quad2(const float *a, const float *b, const float *c, const float *d, Rgb k, Rgb k2) {
    Vtx *o = room(6);
    if (!o) return;
    int u = VIEW_WHITE[0], v = VIEW_WHITE[1];
    o[0] = o[3] = vtx(a, k, 255, u, v); o[1] = vtx(b, k, 255, u, v);
    o[2] = o[4] = vtx(c, k2, 255, u, v); o[5] = vtx(d, k2, 255, u, v);
}
static void quad(const float *a, const float *b, const float *c, const float *d, Rgb k) { quad2(a, b, c, d, k, k); }
/* a piece of the picture: a bottom left, b bottom right, c top right, d top left; ka, kb: left and right colours */
static void pic(const float *a, const float *b, const float *c, const float *d, Uv t, Rgb ka, Rgb kb, int alpha) {
    Vtx *o = room(6);
    if (!o) return;
    o[0] = o[3] = vtx(a, ka, alpha, t.u0, t.v1); o[1] = vtx(b, kb, alpha, t.u1, t.v1);
    o[2] = o[4] = vtx(c, kb, alpha, t.u1, t.v0); o[5] = vtx(d, ka, alpha, t.u0, t.v0);
}
/* flat picture facing the camera, turned by `rot` */
static void sprite(const float *p, float rx, float ry, float rot, Uv t, Rgb c, int alpha) {
    float co = cosf(rot), si = sinf(rot), q[4][3];
    const float *R = out->view.m[0], *U = out->view.m[1];
    static const s8 S[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
    for (int k = 0; k < 4; k++) {
        float x = (float)S[k][0] * rx / zoom, y = (float)S[k][1] * ry / zoom, X = x * co - y * si, Y = x * si + y * co;
        for (int j = 0; j < 3; j++) q[k][j] = p[j] + R[j] * X + U[j] * Y;
    }
    pic(q[0], q[1], q[2], q[3], t, c, c, alpha);
}
static Rgb mix(Rgb a, Rgb b, float t) {
    return (Rgb){ (u8)(a.r + (b.r - a.r) * t), (u8)(a.g + (b.g - a.g) * t), (u8)(a.b + (b.b - a.b) * t) };
}
static Rgb tint(Rgb a, Rgb b) { return (Rgb){ (u8)(a.r * b.r / 255), (u8)(a.g * b.g / 255), (u8)(a.b * b.b / 255) }; }

static Stop now;           /* place and hour in sight */
static int now_leg;        /* -1: a road that stays in Tokyo at night, under the garage */
static bool city(void) { return now.place == PL_TOKYO || now.place == PL_OSAKA; }
#define LAMP_GAP (city() ? 36.0f : 72.0f) /* metres between street lamps */
static float tube_from, tube_to; /* distance to the mouth and to the end of the next tunnel */
static bool in_tube(float s) { return s >= tube_from && s < tube_to; }
static const float *tube_light; /* on the vehicles inside */
static float drive_dist, oncoming; /* metres driven; distance that moves the other carriageway */
static const Biome *bio;
static float lamp_at(float s) { /* 1 under a lamp, 0 between two */
    float d = fmodf(drive_dist + s + 1000 * LAMP_GAP, LAMP_GAP);
    if (d > LAMP_GAP / 2) d = LAMP_GAP - d;
    return expf(-d * d / 62);
}

static Node sample(float s) {
    float f = (s - node0) / SEG_LEN;
    int i = (int)f;
    if (i < 0) i = 0;
    if (i > NODES - 2) i = NODES - 2;
    f -= (float)i;
    const Node *a = &node[i], *b = &node[i + 1];
    return (Node){ a->x + (b->x - a->x) * f, a->y + (b->y - a->y) * f, a->z + (b->z - a->z) * f,
                   a->h + (b->h - a->h) * f, a->p + (b->p - a->p) * f };
}
static float mirror = 1; /* -1: what is made for the right side stands on the left, see exit_view.h */
static void at(const Node *n, float x, float y, float *p) {
    x *= mirror;
    p[0] = n->x + cosf(n->h) * x; p[1] = n->y + y; p[2] = n->z - sinf(n->h) * x;
}
static Rgb glow_tint[NODES]; /* light of the street lamps along the road */
static int reach = 1; /* how many segments strip() and panel_strip() span */
static void strip(int i, float x0, float y0, float x1, float y1, Rgb c) {
    float a[3], b[3], d[3], e[3];
    at(&node[i], x0, y0, a); at(&node[i], x1, y1, b); at(&node[i + reach], x1, y1, d); at(&node[i + reach], x0, y0, e);
    quad2(a, b, d, e, tint(c, glow_tint[i]), tint(c, glow_tint[i + reach]));
}
/* upright picture along one segment */
static void panel_strip(int i, float x, float y0, float y1, Uv t) {
    float a[3], b[3], c[3], d[3];
    at(&node[i], x, y0, a); at(&node[i + reach], x, y0, b); at(&node[i + reach], x, y1, c); at(&node[i], x, y1, d);
    pic(a, b, c, d, t, glow_tint[i], glow_tint[i + reach], 255);
}

#define SC(name) (M_SCENE + SRC_##name - SRC_SCENE_FIRST)
static float south_radius(int mesh); /* scenery_south.h */
static float bay_radius(int mesh); /* scenery_bay.h */
typedef struct { float yaw, pitch, roll, sx, sy, sz; } Pose;
static const Pose PLAIN = { 0, 0, 0, 1, 1, 1 };
static bool light_models; /* what stands beside the way, not on it: the simple version from nearer */
static Item *place(int mesh, const Mat34 *m, float s, float radius) {
    if (out->n_item >= MAX_ITEM) return NULL;
    const float *R = out->view.m[0], *U = out->view.m[1], *F = out->view.m[2];
    float x = m->m[0][3], y = m->m[1][3], z = m->m[2][3];
    float depth = F[0] * x + F[1] * y + F[2] * z + F[3], side = R[0] * x + R[1] * y + R[2] * z + R[3];
    if (depth < -radius || fabsf(side) > (depth > 0 ? depth : 0) * VIEW_SIDE + radius * 1.4f) return NULL; /* out of sight */
    Item *it = &out->item[out->n_item++];
    it->mesh = mesh;
    it->m = *m;
    for (int c = 0; c < 3; c++) {
        float len = sqrtf(m->m[0][c] * m->m[0][c] + m->m[1][c] * m->m[1][c] + m->m[2][c] * m->m[2][c]) * zoom;
        it->nx[c] = (R[0] * m->m[0][c] + R[1] * m->m[1][c] + R[2] * m->m[2][c]) / len;
        it->ny[c] = (U[0] * m->m[0][c] + U[1] * m->m[1][c] + U[2] * m->m[2][c]) / len;
    }
    float l = lamp_at(s);
    bool tube = in_tube(s) && mesh != SC(PORTAL) && mesh != SC(PS_GROVE) && mesh != SC(PS_SHRINE);
    for (int c = 0; c < 3; c++) it->light[c] = tube ? tube_light[c] : bio->amb[c] + bio->warm[c] * l;
    float fine = mesh == M_COIN ? 0.05f : 0.2f; /* about one pixel on the console, less on small things */
    if (depth > (mesh == M_COIN ? 22 : 34) * (light_models ? 0.4f : 1) * view_detail && FAR_SRC[source(mesh)]) it->mesh = mesh + M_FAR;
    it->outline = depth > (mesh == M_COIN ? 30 : 70) * view_detail ? 0 : (depth < 5 ? 0.022f : fminf(0.0044f * depth, fine)) * VIEW_LINE;
    if (it->mesh >= M_FAR && (mesh == SC(TK_FLATS) || mesh == SC(TK_ALLEY) || mesh == SC(TK_HALL))) it->outline = 0; /* dark on the night sky, like the other towers of Tokyo; the line cost as much as the walls */
    return it;
}
static float edge, widest; /* scenery.h */
static float land_slope; /* between the two roads of an exit the land rises by this much per metre from the edge */
static Item *add(int mesh, float s, float x, float y, Pose p) {
    if (widest < 1000) {
        if (fabsf(x) > edge + widest) return NULL;
        y += land_slope * (fabsf(x) - edge);
    }
    mesh = in_season(mesh);
    Node n = sample(s);
    float h = n.h + p.yaw * mirror, t = atanf(n.p) + p.pitch;
    float ch = cosf(h), sh = sinf(h), ct = cosf(t), st = sinf(t), cr = cosf(p.roll), sr = sinf(p.roll), o[3];
    at(&n, x, y, o);
    float F[3] = { sh * ct, st, ch * ct }, R0[3] = { ch, 0, -sh };
    float U0[3] = { F[1] * R0[2] - F[2] * R0[1], F[2] * R0[0] - F[0] * R0[2], F[0] * R0[1] - F[1] * R0[0] };
    Mat34 m;
    for (int k = 0; k < 3; k++) {
        m.m[k][0] = (R0[k] * cr - U0[k] * sr) * p.sx;
        m.m[k][1] = (U0[k] * cr + R0[k] * sr) * p.sy;
        m.m[k][2] = F[k] * p.sz;
        m.m[k][3] = o[k];
    }
    if (south_radius(mesh) > 0) return place(mesh, &m, s, south_radius(mesh));
    if (bay_radius(mesh) > 0) return place(mesh, &m, s, bay_radius(mesh));
    return place(mesh, &m, s, mesh == SC(PORTAL) || mesh == SC(PS_GROVE) || mesh == SC(PS_SHRINE) ? 120 : mesh == SC(TK_RED) ? 90 : mesh == SC(SX_FERRY) ? 30 : mesh == SC(PS_TOWER) ? 47 : mesh == M_OVERPASS || mesh == SC(SE_PYLON) || mesh == SC(HI_KEEP) || mesh == SC(AO_DELTA) || mesh == SC(SG_BRIDGE) || mesh == SC(NA_TOWER) ? 47 : mesh > M_SCENE && mesh <= M_SCENE_LAST ? 18 : mesh == M_SIGN || mesh == M_SIGN2 || mesh == M_EXIT_SIGN || mesh == M_REST_SIGN || mesh == M_REST_SHOP || (mesh >= M_BOSS_A && mesh <= M_BOSS_DECK) ? 14 : 9);
}
static void on_model(const Mat34 *m, float x, float y, float z, float *p) {
    for (int k = 0; k < 3; k++) p[k] = m->m[k][0] * x + m->m[k][1] * y + m->m[k][2] * z + m->m[k][3];
}
/* one of the player's wheels: follows the body, steers, turns */
static void add_wheel(int id, const Mat34 *car, float x, float y, float z, float steer, float turn) {
    float h = steer + (x < 0 ? 3.1415927f : 0), t = x < 0 ? -turn : turn;
    x += (x < 0 ? -0.24f : 0.24f) * fabsf(steer); /* a turned wheel comes out of its arch instead of cutting the body */
    float ch = cosf(h), sh = sinf(h), ct = cosf(t), st = sinf(t);
    const int rim = garage_part(PART_RIMS, id); /* modelled in the size of the HORIZON 31 */
    float w = rim ? CAR_LOOK[id].wy / 0.31f : CAR_LOOK[id].ws;
    float L[3][4] = { { ch * w, sh * st * w, sh * ct * w, x }, { 0, ct * w, -st * w, y }, { -sh * w, ch * st * w, ch * ct * w, z } };
    Mat34 m;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            m.m[r][c] = car->m[r][0] * L[0][c] + car->m[r][1] * L[1][c] + car->m[r][2] * L[2][c] + (c == 3 ? car->m[r][3] : 0);
    place(rim ? M_RIM + rim - 1 : M_WHEEL + id, &m, 0, 9);
}
/* the livery, right after the body it covers */
static Item *add_livery(int id, const Mat34 *car) {
    if (!garage.livery[id] || garage.livery[id] != view_livery_loaded) return NULL;
    Item *it = place(M_ART + id, car, 0, 9);
    if (it) it->outline = 0;
    return it;
}
/* the wing chosen in the garage; its model is white and takes the paint through the light */
static void add_wing(int id, const Mat34 *car) {
    const int wing = garage_part(PART_WING, id);
    if (!wing) return;
    const float *k = WING_AT[id];
    Mat34 m = *car;
    for (int r = 0; r < 3; r++) { m.m[r][3] += car->m[r][1] * k[0] + car->m[r][2] * k[1]; m.m[r][0] *= k[2]; }
    Item *it = place(M_WING + wing - 1, &m, 0, 9);
    if (!it) return;
    const Rgb c = car_paint(id);
    it->light[0] *= (float)c.r / 255; it->light[1] *= (float)c.g / 255; it->light[2] *= (float)c.b / 255;
}
/* one of the player's cars on its four wheels; steer and turn: angles of the front wheels and of all of them */
static Item *add_car(int id, float s, float x, float y, Pose p, float steer, float turn) {
    const CarLook *k = &CAR_LOOK[id];
    Item *it = add(M_CAR + id, s, x, y, p);
    if (!it) return NULL;
    Mat34 m = it->m;
    add_livery(id, &m);
    add_wing(id, &m);
    for (int i = 0; i < 4; i++) add_wheel(id, &m, (i & 1 ? 1.0f : -1.0f) * track(k, i & 2), k->wy, i & 2 ? k->zf : k->zr, i & 2 ? steer : 0, turn);
    return it;
}
/* a picture lying on the road from s0 to s1, following bends and slopes; v0 end is the far one */
static void lay(float s0, float s1, float x0, float x1, float y, Uv t, Rgb c, int alpha, int parts) {
    float p[4][3];
    for (int k = 0; k < parts; k++) {
        float f0 = (float)k / (float)parts, f1 = (float)(k + 1) / (float)parts;
        Node a = sample(s0 + (s1 - s0) * f0), b = sample(s0 + (s1 - s0) * f1);
        at(&a, x0, y, p[0]); at(&a, x1, y, p[1]); at(&b, x1, y, p[2]); at(&b, x0, y, p[3]);
        Uv q = { t.u0, (s16)(t.v1 + (t.v0 - t.v1) * f1), t.u1, (s16)(t.v1 + (t.v0 - t.v1) * f0) };
        pic(p[0], p[1], p[2], p[3], q, c, c, alpha);
    }
}
static const float HEADLAMP[CAR_COUNT][3] = { /* of each player's car: distance from the middle, height, place along the car; measured on the models */
    [CAR_HORIZON31] = { 0.505f, 0.59f, 2.23f }, [CAR_MINIMO] = { 0.515f, 0.85f, 1.71f }, [CAR_R12] = { 0.44f, 0.67f, 2.16f }, [CAR_P520] = { 0.52f, 0.65f, 1.77f },
    [CAR_BITE] = { 0.44f, 0.51f, 1.72f }, [CAR_MATATA] = { 0.49f, 0.81f, 1.62f }, [CAR_HORIZON32] = { 0.455f, 0.65f, 2.15f }, [CAR_HORIZON33] = { 0.52f, 0.63f, 2.25f },
    [CAR_HORIZON34] = { 0.54f, 0.66f, 2.21f }, [CAR_RAVEN] = { 0.615f, 0.7f, 1.90f }, [CAR_LADY] = { 0.56f, 0.66f, 2.02f }, [CAR_PESTO] = { 0.58f, 0.7f, 1.99f },
    [CAR_E112] = { 0.47f, 0.66f, 1.90f }, [CAR_DORITO] = { 0.51f, 0.72f, 1.94f }, [CAR_SPACE] = { 0.55f, 0.63f, 1.99f }, [CAR_GTO] = { 0.505f, 0.71f, 1.91f },
    [CAR_B119] = { 0.615f, 0.71f, 1.90f }, [CAR_GT45] = { 0.64f, 0.78f, 1.59f }, [CAR_COACH] = { 0.58f, 0.69f, 1.71f }, [CAR_B53] = { 0.34f, 0.7f, 1.27f },
    [CAR_SOUL] = { 0.52f, 0.68f, 2.25f }, [CAR_XNS] = { 0.49f, 0.665f, 1.94f }, [CAR_T86] = { 0.48f, 0.8f, 1.85f }, [CAR_CAPY] = { 0.47f, 0.73f, 1.57f },
    [CAR_COP] = { 0.47f, 0.52f, 2.05f },
};
/* The light of one headlamp of the player's car (side -1 or 1). It leaves the glass, comes down to the road little by little, so that its edges stay straight, and widens; it turns with the car
 * and follows bends and slopes. y: height of the car, ground: of what is under it. */
static void headlight(int id, int side, float x, float y, float ground, const Pose *p, Rgb tone) {
    enum { ROWS = 6 };
    static const float AHEAD_OF[ROWS + 1] = { 0, 2, 4.5f, 8, 13, 20, 28 };
    const float *k = HEADLAMP[id];
    const Uv t = UV(STREAK);
    float c = cosf(p->yaw), n = sinf(p->yaw), cp = cosf(p->pitch), sp = sinf(p->pitch), d = (float)side, lx = d * k[0] * p->sx, q[ROWS + 1][2][3];
    float high = k[1] * p->sy, lz = k[2] * p->sz, z0 = lz * cp - high * sp, up = y + high * cp + lz * sp - lx * sinf(p->roll);
    for (int r = 0; r <= ROWS; r++) {
        float far = AHEAD_OF[r], down = fminf(1, far / 20), half = 0.11f + 0.075f * far, mid = lx + d * 0.02f * far, z = z0 + far;
        for (int e = 0; e < 2; e++) {
            float w = mid + (e ? half : -half);
            Node a = sample(z * c - w * n);
            at(&a, x + z * n + w * c, up + (ground + 0.05f - up) * down, q[r][e]);
        }
    }
    for (int r = 0; r < ROWS; r++) {
        float v0 = AHEAD_OF[r] / AHEAD_OF[ROWS], v1 = AHEAD_OF[r + 1] / AHEAD_OF[ROWS];
        Uv u = { t.u0, (s16)(t.v0 + (t.v1 - t.v0) * v1), t.u1, (s16)(t.v0 + (t.v1 - t.v0) * v0) };
        layer = L_BEAM;
        pic(q[r][0], q[r][1], q[r + 1][1], q[r + 1][0], u, tone, tone, 150);
    }
    float e[3];
    Node a = sample((z0 + 0.06f) * c - lx * n);
    at(&a, x + (z0 + 0.06f) * n + lx * c, up, e);
    layer = L_GLOW;
    sprite(e, 0.34f, 0.34f, 0, UV(GLOW), tone, 190);
}
static void shadow(float s, float x, float y, float hw, float hl, Rgb c) {
    Layer was = layer;
    layer = L_SHADOW;
    lay(s - hl - 0.2f, s + hl + 0.2f, x - hw - 0.25f, x + hw + 0.25f, y, UV(SHADOW), c, 215, 1);
    layer = was;
}
/* The light of the neon tubes under the car, on the road: x, s its middle, yaw its direction. far: height over the road, it fades. */
static bool neon_light(int id, float clock, Rgb *c) {
    const int n = garage_part(PART_NEON, id);
    if (!n) return false;
    *c = PARTS[PART_NEON][n].c;
    if (n == NEON_RAINBOW) {
        const float h = fmodf(clock * 0.35f, 1) * 6, f = h - floorf(h);
        const u8 up = (u8)(60 + 195 * f), down = (u8)(255 - 195 * f);
        const Rgb wheel[6] = { { 255, up, 60 }, { down, 255, 60 }, { 60, 255, up }, { 60, down, 255 }, { up, 60, 255 }, { 255, 60, down } };
        *c = wheel[(int)h % 6];
    }
    return true;
}
static void neon(int id, float s, float x, float y, float yaw, float clock, float far) {
    Rgb c;
    if (!neon_light(id, clock, &c)) return;
    const CarLook *k = &CAR_LOOK[id];
    const float ch = cosf(yaw), sh = sinf(yaw), W = k->hw + 0.95f, L = k->hl + 0.75f, a = fmaxf(0, 1 - far * 0.35f);
    Node n = sample(s);
    float q[4][3];
    for (int i = 0; i < 4; i++) {
        const float u = i == 0 || i == 3 ? -W : W, v = i < 2 ? -L : L;
        at(&n, x + ch * u + sh * v, y, q[i]);
        const float ahead = ch * v - sh * u;
        q[i][0] += sinf(n.h) * ahead; q[i][1] += n.p * ahead; q[i][2] += cosf(n.h) * ahead;
    }
    layer = L_BEAM;
    for (int i = 0; i < 2; i++) pic(q[0], q[1], q[2], q[3], UV(POOL), c, c, (int)((i ? 110 : 255) * a));
}
static void glow(const float *p, float r, Rgb c, int alpha) { layer = L_GLOW; sprite(p, r, r, 0, UV(GLOW), c, alpha); }

/* ---- text and panels ---------------------------------------------------------------------- */
static const u8 FONT[59][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},
    {0x36,0x49,0x56,0x20,0x50},{0,8,7,3,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},
    {8,8,0x3E,8,8},{0,0x80,0x70,0x30,0},{8,8,8,8,8},{0,0,0x60,0x60,0},{0x20,0x10,8,4,2},
    {0x3E,0x41,0x41,0x41,0x3E},{0,0x42,0x7F,0x40,0},{0x72,0x49,0x49,0x49,0x46},{0x21,0x41,0x49,0x4D,0x33},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x31},{0x41,0x21,0x11,9,7},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x29,0x1E},
    {0,0,0x14,0,0},{0,0x40,0x34,0,0},{0,8,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x59,9,6},{0x3E,0x41,0x5D,0x59,0x4E},
    {0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x41,0x3E},{0x7F,0x49,0x49,0x49,0x41},
    {0x7F,9,9,9,1},{0x3E,0x41,0x41,0x51,0x73},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x1C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,9,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{3,1,0x7F,1,3},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x59,0x49,0x4D,0x43},
};
char view_debug[64];
RadioHud view_radio;
int view_words;
static Rect *panel;
static int *panel_n;
#ifdef CR_PC
static int origin_x, origin_y, fine_x; /* fine_x: quarters, see RECT_UNIT */
#define UNIT RECT_UNIT /* a page of the console's lower screen, placed in the picture */
#define CAPS 9 /* codes below this one are buttons */
#else
enum { origin_x, origin_y = 0, fine_x = 0, UNIT = 1 };
#define CAPS 8
#endif
#define UT(texel) ((s16)((texel) * 2048 / UI_SIZE))
#define UTX(texel) ((s16)((texel) * 2048 / UI_WIDE)) /* the picture is twice as wide as high */
static void piece(int x, int y, int w, int h, int u0, int v0, int u1, int v1, Rgb c, int a) { /* part of ui.png, in texels; u1 < u0 mirrors it */
    if (*panel_n < MAX_RECT) panel[(*panel_n)++] = (Rect){ (s16)((x + origin_x) * UNIT + fine_x), (s16)((y + origin_y) * UNIT), (s16)(w * UNIT), (s16)(h * UNIT), UTX(u0), UT(v0), UTX(u1), UT(v1), c.r, c.g, c.b, (u8)a };
}
static void rect(int x, int y, int w, int h, Rgb c, int a) { piece(x, y, w, h, 1, 1, 1, 1, c, a); }
static const Rgb INK = { 22, 16, 34 }, WHITE = { 255, 252, 240 }, YELLOW = { 255, 212, 48 }, RED = { 240, 48, 60 },
                 CYAN = { 60, 226, 232 }, PINK = { 255, 90, 170 };
static void icon(UiIcon i, int x, int y, Rgb c) { piece(x, y, i.size, i.size, i.u, i.v, i.u + i.size, i.v + i.size, c, 255); }
static void icon_shadow(UiIcon i, int x, int y, Rgb c) { icon(i, x + 1, y + 1, INK); icon(i, x, y, c); }
/* round corners; r: one of the radii of UI_CORNER. The pieces never overlap, so it may be see-through. */
static void rounded(int x, int y, int w, int h, int r, Rgb c, int a) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    while (r > 1 && !UI_CORNER[r].size) r--;
    if (r < 2) { rect(x, y, w, h, c, a); return; }
    const int u = UI_CORNER[r].u, v = UI_CORNER[r].v;
    for (int k = 0; k < 4; k++) {
        bool right = k & 1, low = k & 2;
        piece(right ? x + w - r : x, low ? y + h - r : y, r, r, right ? u + r : u, low ? v + r : v, right ? u : u + r, low ? v : v + r, c, a);
    }
    if (w > 2 * r) { rect(x + r, y, w - 2 * r, r, c, a); rect(x + r, y + h - r, w - 2 * r, r, c, a); }
    if (h > 2 * r) rect(x, y + r, w, h - 2 * r, c, a);
}
static Rgb shade(Rgb c, float k) { /* k < 1 darker, > 1 lighter */
    const float v[3] = { c.r * k, c.g * k, c.b * k };
    return (Rgb){ (u8)fminf(v[0], 255), (u8)fminf(v[1], 255), (u8)fminf(v[2], 255) };
}

/* Buttons of the console inside a text: "\1 JUMP" shows a red A. */
#define K_A "\1"
#define K_B "\2"
#define K_X "\3"
#define K_Y "\4"
#define K_L "\5"
#define K_R "\6"
#define K_START "\7" /* the word in start_word on a light cap */
static const char *start_word = "START";
static int text_w(const char *s, int k);
static void letters(const char *s, int x, int y, int font, Rgb c);
static int font_of(int k, bool slant) { return k <= 1 ? UF_1 : k == 2 ? slant ? UF_2S : UF_2 : k == 3 ? slant ? UF_3S : UF_3 : k == 4 ? UF_4S : k == 5 ? UF_5S : UF_7S; }
#ifdef CR_PC
#include "view_pc_keys.h"
#else
static int cap_w(char ch, int k) { return ch == 7 ? text_w(start_word, 1) + 10 : (k > 1 ? 18 : 13) + (ch >= 5 ? 3 : 0); }
/* one button, its middle at height cy */
static void cap(char ch, int x, int cy, int d, int w) {
    static const Rgb COLOR[8] = { { 0 }, { 222, 52, 64 }, { 255, 206, 48 }, { 64, 118, 240 }, { 48, 176, 92 }, { 196, 196, 214 }, { 196, 196, 214 }, { 236, 234, 244 } };
    static const char NAME[] = " ABXYLR";
    const char s[2] = { ch < 7 ? NAME[(int)ch] : ' ', 0 };
    int y = cy - d / 2, r = ch == 7 ? 6 : ch >= 5 ? 4 : d / 2;
    Rgb c = COLOR[(int)ch], on = ch == 2 || ch >= 5 ? INK : WHITE;
    rounded(x, y, w, d, r, INK, 255);
    rounded(x + 1, y + 1, w - 2, d - 2, r - 1, c, 255);
    if (ch == 7) { letters(start_word, x + 5, cy + 4, UF_1, on); return; }
    int font = d >= 24 ? UF_2 : d >= 17 ? UF_KEY : UF_1, high = d >= 24 ? 14 : d >= 17 ? 11 : 8;
    const UiGlyph *g = &UI_GLYPH[font][s[0] - 33];
    letters(s, x + (w - g->w + 1) / 2 - g->x, cy + (high + 1) / 2, font, on);
}
static int width(const char *s, int k, bool slant) {
    int font = font_of(k, slant), w = 0;
    for (; *s; s++) {
        if (*s > 0 && *s < CAPS) w += cap_w(*s, k) + (s[1] ? 1 : 0);
        else if (*s > 32 && *s <= 90) w += UI_GLYPH[font][*s - 33].adv;
        else if (*s == '~') w += UI_GLYPH[font][58].adv;
        else w += k <= 1 ? 3 : k * 5 / 2;
    }
    return w;
}
static int text_w(const char *s, int k) { return width(s, k, false); }
static void letters(const char *s, int x, int y, int font, Rgb c) { /* y: the line they stand on */
    for (; *s; s++) {
        if (*s != '~' && (*s < 33 || *s > 90)) continue;
        const UiGlyph *g = &UI_GLYPH[font][*s == '~' ? 58 : *s - 33];
        if (g->w) piece(x + g->x, y + g->y, g->w, g->h, g->u, g->v, g->u + g->w, g->v + g->h, c, 255);
        x += g->adv;
    }
}
/* k: 1 = 8 pixels high, above 7 per step; y is the top of a line 7k high */
static void glyphs(const char *s, int x, int y, int k, bool slant, Rgb c) {
    for (; *s; s++) {
        const char one[2] = { *s, 0 };
        if (*s > 0 && *s < CAPS) { int w = cap_w(*s, k); cap(*s, x, y + 7 * k / 2, k > 1 ? 18 : 13, w); }
        else letters(one, x, y + 7 * k, font_of(k, slant), c);
        x += width(one, k, slant) + (*s > 0 && *s < CAPS ? 1 : 0);
    }
}
#endif
/* the logo keeps its large pixels */
static void pixels(const char *s, int x, int y, int k, Rgb c) {
    x -= ((int)strlen(s) * 6 * k - k) / 2;
    for (int pass = 0; pass < 2; pass++) {
        int px = x + (pass ? 0 : k / 2), py = y + (pass ? 0 : k / 2);
        for (const char *p = s; *p; p++, px += 6 * k)
            for (int r = 0; r < 7; r++)
                for (int a = 0; a < 5; a++) {
                    const u8 *f = FONT[*p - 32];
                    if (!(f[a] >> r & 1)) continue;
                    int b = a;
                    while (b < 5 && (f[b] >> r & 1)) b++;
                    for (int q = 0; q < k; q += 2) rect(px + a * k + (7 * k - r * k - q) / 3, py + r * k + q, (b - a) * k, q + 2 > k ? k - q : 2, pass ? c : INK, 255);
                    a = b;
                }
    }
}
enum { LEFT, CENTER, RIGHT };
static void text(const char *s, int x, int y, int k, int align, bool slant, Rgb c) {
    if (align) x -= align == CENTER ? width(s, k, slant) / 2 : width(s, k, slant);
    int o = k > 4 ? 3 : k > 2 ? 2 : 1;
    if (!(*s > 0 && *s < CAPS)) glyphs(s, x + o, y + o, k, slant, INK); /* a text with buttons stands on a dark band already */
    glyphs(s, x, y, k, slant, c);
}

/* prices out of reach: a red that can be read on violet, and a padlock (9 x 11) */
static const Rgb LESS = { 150, 140, 180 }; /* the figure that loses */
static const Rgb DEAR = { 255, 138, 138 };
static bool garage_news(char *s, size_t n) { /* after a run: something waits in the garage */
    int won = garage_fresh();
    if (won >= 0) snprintf(s, n, "YOU WON THE %s %s!", CARS[won].brand, CARS[won].model);
    else if (garage.capsules > 0) snprintf(s, n, garage.capsules > 1 ? "%d CAPSULES TO OPEN IN THE GARAGE!" : "A CAPSULE TO OPEN IN THE GARAGE!", garage.capsules);
    else return false;
    return true;
}
static void padlock(int x, int y, Rgb c) {
    rect(x + 2, y, 5, 1, c, 255); rect(x + 1, y + 1, 2, 4, c, 255); rect(x + 6, y + 1, 2, 4, c, 255);
    rect(x, y + 5, 9, 6, c, 255); rect(x + 4, y + 7, 1, 2, INK, 255);
}
static void coin_icon(int x, int y) { icon_shadow(UI_COIN14, x, y, YELLOW); }

static void button(int x, int y, int w, int h, const char *s, Rgb c, Rgb ink) { /* a key: light edge above, dark edge below */
    rounded(x, y, w, h, 6, INK, 255);
    rounded(x + 2, y + 2, w - 4, h - 4, 4, shade(c, 0.70f), 255);
    rounded(x + 2, y + 2, w - 4, h - 6, 4, c, 255);
    rect(x + 6, y + 3, w - 12, 1, WHITE, 110);
    glyphs(s, x + (w - text_w(s, 2)) / 2, y + (h - 15) / 2, 2, false, ink);
}

/* ---- world -------------------------------------------------------------------------------- */
static Node path[]; static void build_exit(const Game *g, int first);
static void build_nodes(const Game *g) {
    int base = (int)floorf(g->dist / SEG_LEN);
    float frac = g->dist - (float)base * SEG_LEN;
    node0 = -(float)BACK * SEG_LEN - frac;
    /* walk from node 0, then move the player's point to the origin with heading 0 */
    float x = 0, y = 0, z = 0, h = 0;
    node = path;
    for (int i = 0; i < NODES; i++) {
        const Seg seg = path_seg(g, base - BACK + i), *s = &seg;
        node[i] = (Node){ x, y, z, h, s->grade };
        float hm = h + s->curve * SEG_LEN * 0.5f;
        x += sinf(hm) * SEG_LEN; z += cosf(hm) * SEG_LEN; y += s->grade * SEG_LEN;
        h += s->curve * SEG_LEN;
    }
    Node o = sample(0);
    float c = cosf(o.h), s = sinf(o.h);
    for (int i = 0; i < NODES; i++) {
        float dx = node[i].x - o.x, dz = node[i].z - o.z;
        node[i].x = dx * c - dz * s; node[i].z = dx * s + dz * c;
        node[i].y -= o.y; node[i].h -= o.h;
    }
    build_exit(g, base - BACK);
}

static bool is_north(int place);
static bool is_peaks(int place);
#define SKY_TURN 1.99f /* angle covered by the sky picture before it repeats */
/* nothing is drawn under the horizon: the screen is cleared with the colour of the last row of the picture */
static void build_sky(const Game *g) {
    enum { CUTS = 10 };
    float base = fmodf(g->heading * 0.25f, SKY_TURN) + SKY_TURN * 2; /* far things turn slowly, arcade style */
    if (now.place == PL_FUJI) base = 0.95f + 0.28f * sinf(g->heading * 0.5f); /* the mountain stays in sight */
    if (is_north(now.place) || is_peaks(now.place) || now.place == PL_KAGOSHIMA) base = 0.98f + 0.28f * sinf(g->heading * 0.5f); /* so do the castle, the tower, the volcano and the night view */
    const float R = 900, Y0 = -26, Y1 = 459, TOP = 1500; /* the picture spans -1.6 to 27 degrees */
    layer = L_SKY;
    int top = now.time * 512; /* its quarter of the sheet */
    for (int k = 0; k < CUTS; k++) {
        float a0 = -1.25f + 2.5f * (float)k / CUTS, a1 = -1.25f + 2.5f * (float)(k + 1) / CUTS;
        float p[6][3] = { { sinf(a0) * R, Y0, cosf(a0) * R }, { sinf(a1) * R, Y0, cosf(a1) * R }, { sinf(a1) * R, Y1, cosf(a1) * R },
                          { sinf(a0) * R, Y1, cosf(a0) * R }, { sinf(a1) * R, TOP, cosf(a1) * R }, { sinf(a0) * R, TOP, cosf(a0) * R } };
        static const Rgb W = { 255, 255, 255 };
        int u0 = (int)((a0 + base) / SKY_TURN * 2048), u1 = (int)((a1 + base) / SKY_TURN * 2048);
        pic(p[0], p[1], p[2], p[3], (Uv){ (s16)u0, (s16)(top + 2), (s16)u1, (s16)(top + 510) }, W, W, 255);
        pic(p[3], p[2], p[4], p[5], (Uv){ 40, (s16)(top + 2), 40, (s16)(top + 2) }, W, W, 255); /* plain top colour */
    }
}

static bool lane_here(int i);
static bool side_of_highway(int i, int side);
static bool left_side(int i);
static bool clear_of_exit(int i);
static bool alike(int i);
/* paint on the road: the two edges, and dashes between the lanes. Far away `reach` is 2 and only even segments come here */
static void lane_lines(int i, int id, Rgb c) {
    if (!lane_here(i)) strip(i, -LINE - 0.18f, 0.02f, -LINE, 0.02f, c);
    else if (!(id & 1)) strip(i, -LINE - 0.30f, 0.02f, -LINE, 0.02f, c); /* broad dashes: an exit */
    strip(i, LINE, 0.02f, LINE + 0.18f, 0.02f, c);
    for (int l = 1; l < LANES && !(id & 1); l++) { float x = lane_x(l) - LANE_W / 2; strip(i, x - 0.08f, 0.02f, x + 0.08f, 0.02f, c); }
}
static bool is_park(int id) { return (hash_u32((u32)(id / 22)) & 3) == 0; } /* stretches lined with cherry trees */

#include "scenery.h" /* the rest of the country, tunnels, weather */
#include "exit_view.h" /* the small roads of the exits */
#include "passages.h" /* what replaces some of the tunnels */
#include "streak_view.h" /* the combo, the fever, the panel of the best score */
#include "moods.h" /* seasons, storms, mist, high speed */

static void build_road(const Game *g, const Biome *b) {
    bool closed = !open_air() && tube_to > TUBE_SIGHT && tube_from < TUBE_SIGHT; /* the far end of the tunnel is dark */
    static const Rgb W = { 255, 255, 255 };
    int base = (int)floorf(g->dist / SEG_LEN) - BACK;
    for (int i = 0; i < NODES; i++) {
        float s = node0 + (float)i * SEG_LEN;
        glow_tint[i] = now_leg >= 0 && highway_at[i] != EXIT_NO && route_tunnel(highway_at[i]) ? PASS[pass_kind].tint : mix(b->shade, b->lamp, lamp_at(s));
    }
    fever_road(g);
    for (int i = NODES - 2; i >= 0; i--) {
        int id = highway_at[i];
        float s = node0 + (float)i * SEG_LEN;
        if (small_at[i] >= 0 && !(closed && s > TUBE_SIGHT)) build_small_road(g, i, base + i, s, b);
        if (id == EXIT_NO) continue;
        node = highway;
        float curve = road_seg(&g->road, id)->curve;
        bool osaka = now.place == PL_OSAKA, near = i < 26, park = !osaka && (is_park(id) || in_bloom(id)), tunnel = now_leg >= 0 && route_tunnel(id);
        if (closed && s > TUBE_SIGHT) continue;
        int k = now_leg >= 0 ? route_at(id) : 0;
        float p[4][3];
        layer = L_ROAD; /* the picture covers four segments */
        at(&node[i], -EDGE, 0, p[0]); at(&node[i], EDGE, 0, p[1]); at(&node[i + 1], EDGE, 0, p[2]); at(&node[i + 1], -EDGE, 0, p[3]);
        Vtx *o = room(6);
        if (o) {
            int v1 = (4 - (id & 3)) * 512, v0 = v1 - 512;
            Rgb k0 = glow_tint[i], k1 = glow_tint[i + 1];
            const int U = (int)((9.0f - EDGE) / 18 * 2048); /* the picture is 18 m wide */
            const int L = U + ROAD_WORN, R = 2048 - U + ROAD_WORN;
            o[0] = o[3] = vtx(p[0], k0, 255, L, v1); o[1] = vtx(p[1], k0, 255, R, v1);
            o[2] = o[4] = vtx(p[2], k1, 255, R, v0); o[5] = vtx(p[3], k1, 255, L, v0);
        }
        if (lane_here(i) && small_at[i] < 0) { build_exit_lane(i, id, b); node = highway; }
        if (tunnel) {
            if (pass_kind) build_passage(i, id, k - (LEG_LEN - TUNNEL_LEN), s); else build_tube(i, id, s);
            if (k == LEG_LEN - TUNNEL_LEN) { if (pass_kind) build_front(s); else build_mouth(s); }
            continue;
        }
        if (now_leg >= 0 && route_leg(id) != now_leg) continue; /* behind, before the tunnel */
        if (!city()) {
            build_country(i, id, s, now.place, k, curve, b);
            if (s > -10) plant(i, id, s, now.place, k);
            if (s > -10 && !(id % 12)) street_lamps(i, s, 1.0f, EDGE + 0.2f, b);
            continue;
        }
        layer = L_WORLD;
        /* far away, one piece of wall and ground covers two segments: the even one draws, the odd one has nothing to do */
        bool pair = i - (id & 1) >= BACK + 16 && alike(i - (id & 1));
        reach = pair && i + 2 < NODES ? 2 : 1;
        if (!pair || !(id & 1)) {
        lane_lines(i, id, b->line);
        for (int side = -1; side <= 1; side += 2) {
            float f = (float)side;
            if (!side_of_highway(i, side) && between[i] < 0.6f) continue;
            bool bend = fabsf(curve) > 0.0012f && curve * f < 0; /* outside of a bend: arrows */
            panel_strip(i, f * EDGE, 0, 0.98f, bend && !(id & 1) ? UV(WALL_BEND) : UV(WALL));
            strip(i, f * EDGE, 0.98f, f * (EDGE + 0.4f), 0.98f, b->wall_top);
            if (near) strip(i, f * (EDGE - 0.02f), 0.93f, f * (EDGE - 0.02f), 1.0f, INK);
        }
        bool left = left_side(i);
        if (left && !park && (hash_u32((u32)(id / 16) + 99) & 1)) panel_strip(i, -EDGE - 0.25f, 0.98f, 2.5f, UV(FENCE));
        float gy = park ? -0.7f : -7;
        if (osaka) canal(i, id, left);
        if (left) strip(i, osaka ? -EDGE - 22.8f : -EDGE - 0.4f, gy, -170, gy, park ? b->park : b->ground);
        node = highway;
        strip(i, EDGE + 0.4f, 0.0f, OTHER, 0.0f, (Rgb){ 56, 56, 86 }); /* the other carriageway */
        if (!(id & 1)) strip(i, EDGE + 4.35f, 0.02f, EDGE + 4.5f, 0.02f, b->line);
        panel_strip(i, OTHER, 0, 0.98f, UV(WALL));
        strip(i, OTHER, 0.98f, OTHER + 0.4f, 0.98f, b->wall_top);
        strip(i, osaka ? OTHER + 22.2f : OTHER + 0.4f, gy, 180, gy, park ? b->park : b->ground);
        }
        reach = 1;

        if (s < -10) continue;
        /* roadside */
        u32 q = hash_u32((u32)id * 2654435761u);
        if (!(id % 6)) street_lamps(i, s, 0.9f, EDGE + 0.2f, b);
        if (now_leg >= 0 && k > LEG_LEN - TUNNEL_LEN - 6) continue; /* the hill of the tunnel */
        if (osaka && k == 24 && clear_of_exit(i)) add(SC(OS_SIGN), s, -EDGE - 2.8f, 0, PLAIN);
        if (id % 47 == 20 && clear_of_exit(i)) add(id % 94 == 20 ? M_SIGN : M_SIGN2, s, 0, 0, PLAIN);
        if (id % 83 == 60 && clear_of_exit(i)) add(M_OVERPASS, s, 0, 0, PLAIN);
        for (int side = -1; side <= 1; side += 2) {
            u32 k = side < 0 ? q : q >> 12; /* dice */
            if (!side_of_highway(i, side)) continue;
            float off = side > 0 ? OTHER + 0.4f : EDGE;
            int kk = route_at(id);
            hand = (float)side; edge = off;
            if (osaka && now_leg >= 0 && side > 0 && abs(kk - MOMENT_AT) < 12) { /* the canal, with its festival boats */
                if (!((kk - MOMENT_AT) % 5)) { add(SC(OX_BOAT), s + 3 * sinf(clock_now * 0.2f), off + 8.5f + (float)(kk % 2) * 3, -6.9f, PLAIN); shine(i, s, 9, 3, 9, LIT_WARM, 100); layer = L_WORLD; }
                continue;
            }
            if (!osaka && along_track(kk)) { railway(i, s, kk, 3.2f, SC(TRAIN), true); off += TRACK_WIDE; if (park) continue; }
            if (!osaka && now_leg >= 0 && side < 0 && kk == 60) { Pose t = PLAIN; t.sx = t.sy = t.sz = 0.6f; add(SC(TK_RED), s, -off - 46, -4, t); }
            if (park) {
                Pose t = PLAIN;
                t.yaw = (float)(k & 15) * 0.4f; t.sx = t.sy = t.sz = 0.9f + 0.05f * (float)(k >> 4 & 7);
                if (is_park(id) ? (id + (side > 0)) & 1 : (id + (side > 0 ? 2 : 0)) % 4 == 0) add(M_SAKURA, s, (float)side * (3.4f + off + (float)(k & 3)), -0.6f, t);
            } else if ((id + (side > 0 ? 2 : 0)) % 3 == 0) {
                add(city_block(osaka, id, side), s, (float)side * (9.8f + off + (float)(k >> 3 & 7) * 1.3f), 0, PLAIN);
            }
        }
    }
    /* oncoming cars; their place depends only on the distance driven, so a pause freezes them (see view_build) */
    static const Rgb BEAM = { 255, 240, 206 };
    for (int k = 0; k < 6; k++) {
        float gap = 42, s = fmodf((float)k * gap + 6 * gap * 4000 + (float)(k * k % 5) * 6 - oncoming, 6 * gap) - 14;
        if (s > 215 || (in_tube(s) && !open_air()) || (closed && s > tube_from)) continue;
        Pose p = PLAIN;
        p.yaw = 3.1415927f;
        float x = EDGE + (k & 1 ? 2.5f : 6.5f), e[3];
        if (!stands_on(g, s, false, &x)) continue;
        static const u16 OTHER_WAY[6] = { M_SEDAN0, M_POUET1, M_SEDAN0 + 2, M_DEKO, M_SEDAN0 + 4, M_ESTATE0 };
        int mesh = OTHER_WAY[k];
        float hl = k == 3 ? 6.1f : 2.1f;
        add(mesh, s, x, 0, p);
        shadow(s, x, 0.03f, k == 3 ? 1.3f : 0.9f, hl, (Rgb){ 12, 10, 28 });
        Node n = sample(s - hl);
        for (int d = -1; d <= 1; d += 2) {
            at(&n, x + (float)d * (k == 3 ? 0.85f : 0.55f), k == 3 ? 0.8f : 0.52f, e);
            if (s > hl) glow(e, 0.75f + s * 0.006f, BEAM, s < 150 ? 230 : (int)(230 * (215 - s) / 65));
        }
    }
    (void)W;
    build_exit_signs(&g->exit, base);
    node = highway_at[NODES - 2] != EXIT_NO ? highway : path;
    build_tube_end();
    node = path;
}

/* small things drawn by hand on top of the models */
static float cam_eye[3];
static const Rgb POWER_RGB[PW_COUNT] = { { 0, 0, 0 }, { 240, 50, 90 }, { 255, 140, 20 }, { 90, 220, 120 }, { 255, 212, 48 }, { 90, 220, 120 }, { 90, 220, 120 }, { 255, 212, 48 }, { 255, 90, 200 }, { 255, 90, 170 }, { 30, 130, 96 }, { 90, 220, 120 }, { 255, 212, 48 }, { 255, 70, 60 },
                                             { 60, 140, 255 }, { 255, 176, 88 }, { 255, 84, 72 }, { 96, 226, 120 }, { 255, 208, 56 } /* rest areas */,
#ifdef CR_TURBO_KEY
                                             { 255, 140, 20 }, { 255, 212, 48 },
#endif
                                           };
static void local(const Mat34 *m, float x, float y, float z, float *p) {
    for (int k = 0; k < 3; k++) p[k] = m->m[k][0] * x + m->m[k][1] * y + m->m[k][2] * z + m->m[k][3];
}
/* An inked box: faces turned away from the camera are drawn larger and black, like the outlines of the models. */
static void ink_box(const Mat34 *m, const float *lo, const float *hi, float ink, Rgb c) {
    static const u8 F[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
    float p[8][3], q[8][3], mid[3];
    local(m, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, mid);
    for (int k = 0; k < 8; k++) {
        local(m, k & 1 ? hi[0] : lo[0], k & 2 ? hi[1] : lo[1], k & 4 ? hi[2] : lo[2], p[k]);
        local(m, k & 1 ? hi[0] + ink : lo[0] - ink, k & 2 ? hi[1] + ink : lo[1] - ink, k & 4 ? hi[2] + ink : lo[2] - ink, q[k]);
    }
    for (int f = 0; f < 6; f++) {
        float d = 0;
        for (int k = 0; k < 3; k++) {
            float fc = (p[F[f][0]][k] + p[F[f][2]][k]) / 2;
            d += (fc - mid[k]) * (cam_eye[k] - fc);
        }
        if (d > 0) quad(p[F[f][0]], p[F[f][1]], p[F[f][2]], p[F[f][3]], tone_color(c, f == 3 || f == 0 ? 2 : 1));
        else quad(q[F[f][0]], q[F[f][1]], q[F[f][2]], q[F[f][3]], INK);
    }
}
/* flat drawing facing the camera: (u, v) in metres around c, d metres towards the camera */
static void flat_point(const float *c, float u, float v, float d, float *p) {
    for (int k = 0; k < 3; k++) p[k] = c[k] + (out->view.m[0][k] * u + out->view.m[1][k] * v) / zoom - out->view.m[2][k] * d;
}
static void flat_quad(const float *c, float d, const float *uv, Rgb k) {
    float p[4][3];
    for (int i = 0; i < 4; i++) flat_point(c, uv[i * 2], uv[i * 2 + 1], d, p[i]);
    quad(p[0], p[1], p[2], p[3], k);
}
static void flat_disc(const float *c, float r, float d, Rgb k) {
    float a[3], b[3];
    flat_point(c, r, 0, d, a);
    for (int i = 1; i <= 12; i++) {
        flat_point(c, r * cosf((float)i * 0.5236f), r * sinf((float)i * 0.5236f), d, b);
        tri(c, a, b, k); /* the centre is the same for every layer: only the rim comes forward */
        memcpy(a, b, sizeof a);
    }
}
static void draw_power(const Game *g, const Power *p) {
    static const float UP1[8] = { -0.55f, -0.40f, 0, 0.10f, 0, 0.42f, -0.55f, -0.08f }, UP2[8] = { 0.55f, -0.40f, 0, 0.10f, 0, 0.42f, 0.55f, -0.08f };
    static const float LEG[8] = { -0.55f, -0.05f, -0.20f, -0.05f, -0.20f, 0.30f, -0.55f, 0.30f }, TIP[8] = { -0.55f, 0.30f, -0.20f, 0.30f, -0.20f, 0.55f, -0.55f, 0.55f };
    static const float BOW[8] = { -0.55f, -0.05f, -0.32f, -0.52f, 0.32f, -0.52f, 0.55f, -0.05f }, HOLE[8] = { -0.20f, 0.0f, -0.12f, -0.17f, 0.12f, -0.17f, 0.20f, 0.0f };
    float s = p->s - g->t, c[3], uv[8];
    layer = L_WORLD;
    Node n = sample(s);
    at(&n, p->x, p->y + 0.15f * sinf(g->state_time * 4), c);
    float r = 0.92f + 0.05f * sinf(g->state_time * 9);
    glow(c, 2.1f, POWER_RGB[p->type], 190);
    layer = L_WORLD;
    flat_disc(c, r + 0.24f, 0, INK);
    flat_disc(c, r + 0.15f, 0.04f, WHITE);
    flat_disc(c, r, 0.08f, POWER_RGB[p->type]);
    float d = 0.16f;
    if (p->type == PW_TURBO)
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < 8; i++) uv[i] = UP1[i] + (i & 1 ? (float)k * 0.42f - 0.20f : 0);
            flat_quad(c, d, uv, WHITE);
            for (int i = 0; i < 8; i++) uv[i] = UP2[i] + (i & 1 ? (float)k * 0.42f - 0.20f : 0);
            flat_quad(c, d, uv, WHITE);
        }
    if (p->type == PW_MAGNET) {
        flat_quad(c, d, BOW, WHITE);
        flat_quad(c, d + 0.03f, HOLE, POWER_RGB[PW_MAGNET]);
        for (int f = -1; f <= 1; f += 2) {
            for (int i = 0; i < 8; i++) uv[i] = LEG[i] * (i & 1 ? 1 : (float)f);
            flat_quad(c, d, uv, WHITE);
            for (int i = 0; i < 8; i++) uv[i] = TIP[i] * (i & 1 ? 1 : (float)f);
            flat_quad(c, d, uv, INK);
        }
    }
    if (p->type == PW_LETTER) { /* the letter in the strokes of the HUD font */
        const u8 *f = FONT[LETTERS[g->letters] - 32];
        const float k = 0.185f;
        for (int a = 0; a < 5; a++)
            for (int r = 0; r < 7; r++) {
                if (!(f[a] >> r & 1)) continue;
                int e = r;
                while (e < 7 && (f[a] >> e & 1)) e++;
                float x0 = ((float)a - 2.5f) * k, y1 = (3.5f - (float)r) * k, y0 = (3.5f - (float)e) * k;
                float q[8] = { x0, y0, x0 + k, y0, x0 + k, y1, x0, y1 };
                flat_quad(c, d, q, INK);
                r = e;
            }
    }
    if (p->type == PW_BANK) { /* a coin */
        static const float SLOT[8] = { -0.07f, -0.28f, 0.07f, -0.28f, 0.07f, 0.28f, -0.07f, 0.28f };
        flat_disc(c, 0.62f, d, INK); flat_disc(c, 0.54f, d + 0.03f, YELLOW); flat_quad(c, d + 0.06f, SLOT, INK);
    }
}
static void flame(const Mat34 *m, float x, float y, float z, float w, float len, Rgb outer, Rgb inner) {
    layer = L_WORLD;
    float a[3], b[3], c[3], d[3], e[3];
    for (int k = 0; k < 2; k++, w *= 0.55f, len *= 0.6f, z -= 0.02f) {
        local(m, x - w, y, z, a); local(m, x + w, y, z, b); local(m, x, y, z - len, c); local(m, x, y - w, z, d); local(m, x, y + w, z, e);
        tri(a, b, c, k ? inner : outer); tri(d, e, c, k ? inner : outer);
    }
}
/* a part hinged at (x, y, z) of its parent: turned by yaw, then leaning forward by pitch */
static Mat34 hinge(const Mat34 *m, float x, float y, float z, float yaw, float pitch) {
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    const float A[3][3] = { { cy, 0, -sy }, { sy * sp, cp, cy * sp }, { sy * cp, -sp, cy * cp } }; /* right, up, forward */
    Mat34 r;
    float p[3];
    local(m, x, y, z, p);
    for (int k = 0; k < 3; k++) {
        for (int c = 0; c < 3; c++) r.m[k][c] = m->m[k][0] * A[c][0] + m->m[k][1] * A[c][1] + m->m[k][2] * A[c][2];
        r.m[k][3] = p[k];
    }
    return r;
}
/* the magnet at the end of a jointed arm bolted to the roof; it unfolds, sweeps the lanes and folds away */
static void draw_magnet_arm(const Game *g, const Mat34 *m) {
    static const Rgb STEEL = { 196, 202, 220 }, DARK = { 74, 78, 104 };
    static const float PLATE[6] = { -0.30f, 1.24f, -0.62f, 0.30f, 1.36f, -0.06f }, LOW[6] = { -0.08f, 0, -0.08f, 0.08f, 0.56f, 0.08f };
    static const float KNEE[6] = { -0.13f, -0.12f, -0.12f, 0.13f, 0.12f, 0.12f }, HIGH[6] = { -0.065f, 0.08f, -0.065f, 0.065f, 0.84f, 0.065f };
    static const float U[5][6] = { { -0.35f, -0.10f, -0.12f, 0.35f, 0.11f, 0.12f }, { -0.35f, 0.11f, -0.12f, -0.13f, 0.30f, 0.12f }, { 0.13f, 0.11f, -0.12f, 0.35f, 0.30f, 0.12f },
                                   { -0.35f, 0.30f, -0.12f, -0.13f, 0.46f, 0.12f }, { 0.13f, 0.30f, -0.12f, 0.35f, 0.46f, 0.12f } };
    float k = fmaxf(0, fminf(1, fminf((game_magnet_time(g) - g->magnet) / 0.35f, g->magnet / 0.7f))), t = g->state_time;
    k = k * k * (3 - 2 * k);
    const float SIDE = 1.5707963f; /* the arm bends across the car, so that its elbow shows from behind */
    float a = 1.50f - 0.70f * k + 0.22f * k * sinf(t * 2.3f), b = -1.50f + 0.16f * k + 0.18f * k * sinf(t * 2.3f + 0.9f); /* from upright, left then right */
    Mat34 low = hinge(m, -0.14f, 1.36f, -0.32f, -SIDE, a), high = hinge(&low, 0, 0.56f, 0, 0, b - a);
    Mat34 wrist = hinge(&high, 0, 0.84f, 0, 0, -b), hand = hinge(&wrist, 0, 0.06f, 0, SIDE + 0.25f * k * sinf(t * 2.3f + 0.8f), 0.40f);
    ink_box(m, PLATE, PLATE + 3, 0.04f, DARK);
    ink_box(&low, LOW, LOW + 3, 0.035f, YELLOW);
    ink_box(&high, HIGH, HIGH + 3, 0.035f, YELLOW);
    ink_box(&high, KNEE, KNEE + 3, 0.035f, DARK);
    for (int i = 0; i < 5; i++) ink_box(&hand, U[i], U[i] + 3, 0.045f, i < 3 ? RED : STEEL);
}
/* what the bonuses add to the car */
static void draw_gear(const Game *g, const Mat34 *m) {
    const CarLook *look = &CAR_LOOK[g->car];
    layer = L_WORLD;
    float t = g->state_time, flick = 0.8f + 0.25f * sinf(t * 47);
    if (g->magnet > 0) { /* the arm was drawn for the roof of the Horizon 31 */
        Mat34 roof = hinge(m, 0, look->top - 1.285f, look->mz + 0.32f, 0, 0);
        draw_magnet_arm(g, &roof);
    }
    if (g->boost > 1.05f)
        for (int s = -1; s <= 1; s += 2) flame(m, (float)s * 0.52f, 0.28f, look->rear + 0.07f, 0.24f, 2.6f * flick * (g->boost - 1) / (TURBO_SPEED - 1), (Rgb){ 255, 110, 20 }, YELLOW);
}
/* ---- Hinata, the driver ----------------------------------------------------------------------------- */
#define GIRL_INK 0.45f /* her outline is finer than that of the cars: she is small and her face must stay clear */
/* her clothes: body and raised arm when she stands, body at the wheel; an empty row = the school uniform */
typedef struct { u16 body, arm, seat, hat, head, seat_head; } GirlLook; /* hat: worn on the head, 0 = none; heads: in place of hers, with a hood over the hair, 0 = hers */
static const GirlLook GIRL_LOOK[OUTFIT_COUNT] = { /* in the order of OutfitId */
    { M_GIRL, M_GIRL_ARM, M_GIRL_SEAT, 0, 0, 0 }, { M_GIRL_OFFICE, M_GIRL_OFFICE_ARM, M_GIRL_OFFICE_SEAT, 0, 0, 0 },
    { M_GIRL_RACER, M_GIRL_RACER_ARM, M_GIRL_RACER_SEAT, 0, 0, 0 },
    { M_GIRL_MAID, M_GIRL_MAID_ARM, M_GIRL_MAID_SEAT, M_GIRL_MAID_HAT, 0, 0 }, { M_GIRL_HAKAMA, M_GIRL_HAKAMA_ARM, M_GIRL_HAKAMA_SEAT, M_GIRL_HAKAMA_HAT, 0, 0 },
    { M_GIRL_IDOL, M_GIRL_IDOL_ARM, M_GIRL_IDOL_SEAT, M_GIRL_IDOL_HAT, 0, 0 },
    { M_GIRL_DESIGNER, M_GIRL_DESIGNER_ARM, M_GIRL_DESIGNER_SEAT, M_GIRL_DESIGNER_HAT, 0, 0 },
    { M_GIRL_PRINCESS, M_GIRL_PRINCESS_ARM, M_GIRL_PRINCESS_SEAT, M_GIRL_PRINCESS_HAT, 0, 0 },
    { M_GIRL_KIMONO, M_GIRL_KIMONO_ARM, M_GIRL_KIMONO_SEAT, M_GIRL_KIMONO_HAT, 0, 0 },
    { M_GIRL_RABBIT, M_GIRL_RABBIT_ARM, M_GIRL_RABBIT_SEAT, M_GIRL_RABBIT_HAT, 0, 0 },
    { M_GIRL_CAPYBARA, M_GIRL_CAPYBARA_ARM, M_GIRL_CAPYBARA_SEAT, 0, M_GIRL_CAPYBARA_HEAD, M_GIRL_CAPYBARA_SEAT_HEAD },
};
static const GirlLook *girl_look(void) { return &GIRL_LOOK[garage_outfit()]; }
/* a part of her hung at (x, y, z) of its parent, turned by yaw, pitch and roll */
static void add_limb(int mesh, const Mat34 *m, float s, float x, float y, float z, float yaw, float pitch, float roll) {
    Mat34 h = hinge(m, x, y, z, yaw, pitch), r = h;
    float c = cosf(roll), n = sinf(roll);
    for (int k = 0; k < 3; k++) { r.m[k][0] = h.m[k][0] * c + h.m[k][1] * n; r.m[k][1] = h.m[k][1] * c - h.m[k][0] * n; }
    Item *it = place(mesh, &r, s, 2);
    if (it) it->outline *= GIRL_INK;
}
/* standing, feet at (s, x, y); yaw 0 = her back to the camera, pi = facing it; t: a running clock. For menus only. */
static void add_girl(float s, float x, float y, float yaw, float t) {
    float breath = sinf(t * 2.1f), turn = 0.10f * sinf(t * 0.7f), tilt = 0.05f * sinf(t * 1.1f), w = fmodf(t, 7);
    const GirlLook *look = girl_look();
    Pose p = PLAIN;
    p.yaw = yaw; p.sy = 1 + 0.004f * breath;
    Item *it = add(look->body, s, x, y, p);
    if (!it) return;
    it->outline *= GIRL_INK;
    Mat34 m = it->m;
    float wave = w < 2.4f ? sinf(w / 2.4f * 3.1415927f) * sinf(w * 9) * 0.16f : 0;
    add_limb(look->head ? look->head : M_GIRL_HEAD, &m, s, 0, 1.36f, 0, turn, 0, tilt);
    if (look->hat) add_limb(look->hat, &m, s, 0, 1.36f, 0, turn, 0, tilt);
    if (fmodf(t, 3.7f) > 3.58f) add_limb(M_GIRL_LIDS, &m, s, 0, 1.36f, 0, turn, 0, tilt);
    add_limb(look->arm, &m, s, 0.154f, 1.257f, 0, 0, 0, wave + 0.02f * breath);
}
/* at the wheel: seat = place of the cushion on the car; steer turns her head, wind moves her hair */
#define SEAT_SIZE 1.22f /* a little larger than life: she is seen from far behind and must show over the roll bar */
static void add_driver(const Mat34 *car, const float *seat, float steer, float t) {
    Mat34 m = hinge(car, seat[0], seat[1], seat[2], 0, 0);
    for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) m.m[k][c] *= SEAT_SIZE;
    const GirlLook *look = girl_look();
    float yaw = steer * 0.8f + 0.03f * sinf(t * 7), pitch = 0.03f * sinf(t * 9.3f), roll = -steer * 0.25f;
    add_limb(look->seat, &m, 0, 0, 0, 0, 0, 0, 0);
    add_limb(look->seat_head ? look->seat_head : M_GIRL_SEAT_HEAD, &m, 0, 0, 0.56f, 0, yaw, pitch, roll);
    if (look->hat) add_limb(look->hat, &m, 0, 0, 0.56f, 0, yaw, pitch, roll);
}
/* OB_ type, then 4 + K_ kind: first mesh, number of versions, tail lamps (distance from the middle, height; 0 = none) */
typedef struct { u16 mesh; u8 n; float lx, ly; } Look;
static const Look LOOK[4 + K_COUNT] = {
    [OB_SEDAN] = { M_SEDAN0, M_SEDAN_LAST - M_SEDAN0 + 1, 0.55f, 0.60f }, [OB_TRUCK] = { M_TRUCK0, 3, 0.98f, 0.66f },
    [OB_RAMP] = { M_RAMP, 1, 1.12f, 0.41f }, [OB_PICKUP] = { M_PICKUP, 1, 1.03f, 1.67f },
    [4 + K_POUET] = { M_POUET0, 3, 0.46f, 0.64f }, [4 + K_ESTATE] = { M_ESTATE0, 2, 0.62f, 0.62f }, [4 + K_BOSO] = { M_BOSO0, 2, 0.55f, 0.60f },
    [4 + K_CRATE] = { M_CRATE, 1, 0, 0 }, [4 + K_DEKO] = { M_DEKO, 1, 0.98f, 0.66f }, [4 + K_CARGO] = { M_CARGO, 1, 0.98f, 0.66f },
    [4 + K_COACH] = { M_COACH, 1, 0.96f, 1.18f }, [4 + K_TANKER] = { M_TANKER, 1, 0.98f, 0.66f }, [4 + K_SWEET] = { M_SWEET, 1, 0.55f, 0.66f },
    [4 + K_RESCUE] = { M_RESCUE, 1, 0.93f, 0.38f }, [4 + K_LAND] = { M_LAND0, 3, 0.97f, 1.72f },
    [4 + K_TAXI] = { M_TAXI, 1, 0.55f, 0.64f }, [4 + K_FARM] = { M_FARM0, 2, 0.96f, 1.51f }, [4 + K_LOGS] = { M_LOGS, 1, 0.98f, 0.66f }, [4 + K_LOG] = { M_LOG, 1, 0, 0 },
    [4 + K_WORKS] = { M_WORKS0, 2, 0, 0 }, [4 + K_TRENCH] = { M_TRENCH, 1, 0, 0 }, [4 + K_PIPE] = { M_PIPE, 1, 0, 0 }, /* lights: works_lights */
    [4 + K_BLOCK_CAR] = { M_POLICE, 1, 0, 0 }, [4 + K_BLOCK_BUS] = { M_RIOT, 1, 0, 0 }, [4 + K_BAR] = { M_TOLL_BAR, 1, 0, 0 }, /* street_view.h */
    [4 + K_BIKE] = { M_BIKE0, 3, 0.03f, 0.68f }, [4 + K_LANTERN] = { M_LANTERN, 1, 0, 0 }, [4 + K_BOSS_BOX] = { M_BOSS_A, 2, 0, 0 }, [4 + K_BOSS_CAB] = { M_BOSS_CAB, 1, 0, 0 },
    [4 + K_BOSS_DECK] = { M_BOSS_DECK, 1, 0, 0 }, [4 + K_BOSS_RAMP] = { M_BOSS_RAMP, 1, 0, 0 }, [4 + K_BOSS_STEP] = { M_BOSS_STEP, 1, 0, 0 }, /* lights: boss_lights */
};
#include "works_view.h"
static const Rgb SIGN_GREEN = { 40, 196, 140 };
static void glyphs(const char *s, int x, int y, int k, bool slant, Rgb c);
#include "street_view.h"
#define LAMP_RATE 5 /* changes a second of everything that flashes: always less than three flashes */
#include "show_view.h"
#include "rest_view.h"
/* The first vehicle of the run that can be passed under: arrows run on the road into the gap between its wheels, and the gap shines. */
static const Obstacle *first_high(const Game *g) {
    if (g->state != ST_PLAY || !g->first_high) return NULL;
    for (int i = 0; i < MAX_OB; i++)
        if (g->ob[i].type == OB_PICKUP && g->ob[i].s == g->first_high && g->ob[i].fly <= 0) return &g->ob[i];
    return NULL;
}
static void build_gap(const Game *g) {
    const Obstacle *o = first_high(g);
    if (!o) return;
    float s = o->s - g->t, hl = obstacle_shape(o)->hl, rear = s - hl - 0.25f, p[4][3];
    if (s > 130 || rear < -1) return;
    float beat = 0.5f + 0.5f * sinf(g->state_time * 9);
    const float HW = 1.02f, TOP = PICKUP_CLEAR - 0.02f;
    Node n = sample(rear), m = sample(s + hl);
    layer = L_GLOW; /* light in the gap, from one end to the other */
    at(&n, o->x - HW, 0.05f, p[0]); at(&n, o->x + HW, 0.05f, p[1]); at(&n, o->x + HW, TOP, p[2]); at(&n, o->x - HW, TOP, p[3]);
    pic(p[0], p[1], p[2], p[3], UV(WHITE), CYAN, CYAN, (int)(60 + 70 * beat));
    layer = L_WORLD;
    for (int k = 0; k < 4; k++) { /* its frame */
        const float w = 0.09f, X0[4] = { -HW, HW - w, -HW, -HW }, X1[4] = { -HW + w, HW, HW, HW }, Y0[4] = { 0.05f, 0.05f, TOP - w, 0.05f }, Y1[4] = { TOP, TOP, TOP, 0.05f + w };
        at(&n, o->x + X0[k], Y0[k], p[0]); at(&n, o->x + X1[k], Y0[k], p[1]); at(&n, o->x + X1[k], Y1[k], p[2]); at(&n, o->x + X0[k], Y1[k], p[3]);
        quad(p[0], p[1], p[2], p[3], mix(CYAN, WHITE, beat));
    }
    at(&n, o->x - HW, 0.05f, p[0]); at(&n, o->x + HW, 0.05f, p[1]); at(&m, o->x + HW, 0.05f, p[2]); at(&m, o->x - HW, 0.05f, p[3]);
    quad(p[0], p[1], p[2], p[3], mix((Rgb){ 20, 90, 120 }, CYAN, 0.4f * beat));
    for (int k = 0; k < 6; k++) { /* arrows on the road */
        float z = rear - 1.2f - 3.6f * ((float)k + 1 - fmodf(g->state_time * 2.2f, 1));
        if (z < 3) continue; /* not under the car */
        Rgb c = k & 1 ? YELLOW : CYAN;
        for (int e = 0; e < 2; e++) { /* dark edge, then colour */
            float w = e ? 0.95f : 1.15f, t = e ? 0.75f : 1.0f, up = e ? 0.06f : 0.045f, back = e ? 0 : 0.14f;
            Node a = sample(z - back), b = sample(z + 1.3f - back), a2 = sample(z + t - back), b2 = sample(z + 1.3f + t - back);
            for (int side = -1; side <= 1; side += 2) {
                at(&a, o->x + (float)side * w, up, p[0]); at(&b, o->x, up, p[1]); at(&b2, o->x, up, p[2]); at(&a2, o->x + (float)side * w, up, p[3]);
                quad(p[0], p[1], p[2], p[3], e ? c : INK);
            }
        }
    }
}
/* and above the road, what to press */
static bool gap_sign_on(const Game *g) {
    const Obstacle *o = g->popup > 0 ? NULL : first_high(g);
    float left = o ? (o->s - g->t) / fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12) : -1;
    return left >= 0 && left <= 3.2f;
}
static void build_gap_sign(const Game *g, bool pc) {
    if (!gap_sign_on(g)) return;
    const char *say = "FLATTEN", *key = "DOWN";
    int kw = pc ? text_w(key, 2) + 14 : 28, w = kw + 8 + text_w(say, 3) + 8 + 14, x = (TOP_W - w) / 2, y = 36;
    bool lit = (int)(g->state_time * 6) & 1;
    rounded(x - 12, y - 6, w + 24, 40, 8, lit ? CYAN : INK, 255); rounded(x - 10, y - 4, w + 20, 36, 8, INK, 255);
    if (pc) { rounded(x, y + 2, kw, 24, 4, WHITE, 255); glyphs(key, x + 7, y + 7, 2, false, INK); }
    else cap(2, x, y + 14, 28, 28);
    text(say, x + kw + 8, y + 4, 3, LEFT, false, WHITE);
    icon(UI_DOWN14, x + w - 14, y + 8 + (lit ? 2 : 0), YELLOW);
}
#include "bank_view.h" /* the coin rain */
static void build_actors(const Game *g, const Biome *b) {
    static const Rgb SHADE = { 12, 10, 28 }, TAIL = { 255, 44, 40 }, HEAD = { 255, 236, 190 }, W = { 255, 255, 255 };
    (void)b;
    light_models = g->exit.state == EX_ON; /* the traffic of the highway, seen from the small road */
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        float s = o->s - g->t + obstacle_lead(o, g->time);
        float x = o->x;
        if (!o->type || s > 226 || s < -16 || !stands_on(g, s, false, &x)) continue;
        const Shape *shape = obstacle_shape(o);
        const Look *look = &LOOK[o->kind ? o->kind + 4 : o->type];
        float hl = shape->hl;
        Pose p = PLAIN;
        if (!obstacle_still(o)) p.sy = 1 + 0.015f * sinf(g->state_time * 17 + (float)i * 2); /* the engine shakes it */
        float up = 0;
        if (o->fly > 0) { /* knocked away: tumbles off to the side */
            float f = o->fly, dir = o->bumped == 1 ? -1.0f : 1.0f;
            up = 13 * f - 11 * f * f; x += dir * 9 * f;
            p.yaw = dir * f * 5; p.roll = dir * f * 7; p.pitch = f * 3;
        }
        if (o->kind == K_BOSO && o->fly <= 0) p.yaw = 0.22f * cosf(g->time * 1.9f + (float)o->color);
        if (o->kind == K_BIKE && o->fly <= 0) { float c = cosf(g->time * 1.9f - o->from_s); p.yaw = 0.20f * c; p.roll = -0.34f * c; } /* leans into the wave */
        if (o->kind >= K_LANTERN) { p.sy = 1; up += shape->base; }
        if (o->kind == K_BLOCK_CAR && o->fly <= 0) p.yaw = o->color & 2 ? 1.75f : -1.42f; /* across its lane */
        if (o->kind == K_BAR) { up += 1.02f; if (o->fly <= 0) { x -= 1.45f; p.sy = 1; } }
        if ((o->kind == K_TAXI || o->signals) && o->fly <= 0) { /* leans into its new lane */
            float side = (obstacle_x(o, g->time + 0.05f) - obstacle_x(o, g->time - 0.05f)) * 10;
            p.yaw = side * 0.05f; p.roll = side * 0.012f;
        }
        if (o->kind == K_LOG) { /* slides off the truck, turns across the road, bounces on the two walls and rolls along them */
            float f = o->fly > 0 ? 1 : crate_fall(g, o), h = f * f * (3 - 2 * f);
            if (f <= 0) continue;
            if (o->fly > 0) { p.yaw *= 0.12f; p.roll *= 0.08f; x = 0; up += 0.4f; }
            else { s += (o->from_s - o->s - 3) * (1 - f); x += o->from_x * (1 - h); p.yaw = 1.45f * (1 - fminf(1, h * 1.35f)); p.roll = 0.35f * sinf(f * 9) * (1 - f); }
            up += LOG_CLEAR + LOG_R + 1.5f * (1 - f) + fabsf(sinf(f * 9.4248f)) * 1.1f * (1 - f);
            p.pitch = -5 * g->state_time; p.sy = 1;
            p.sx = (EDGE + 0.30f) / 7.5f; /* the model is 15 m long */
            Item *it = add(M_LOG, s, x, up, p);
            if (it) for (int k = 0; k < 3; k++) it->light[k] = fmaxf(it->light[k], 1.0f - 0.08f * (float)k); /* in the headlights: it must be seen from afar */
            if (o->fly > 0) continue;
            if (s < 150) shadow(s, x, 0.035f, p.yaw > 0.3f ? 1.5f : EDGE - 0.4f, p.yaw > 0.3f ? 5 : 0.35f, SHADE);
            float left = (o->s - g->t) / fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12), dust = (1.5f - left) / 0.5f, e[3];
            if (dust > 0 && dust < 1) { /* dust where it hits the walls */
                Node n = sample(s);
                layer = L_SMOKE;
                for (int k = 0; k < 4; k++) {
                    at(&n, (k & 1 ? 1.0f : -1.0f) * (EDGE - 0.5f - 0.9f * dust - 0.6f * (float)(k >> 1)), 1.0f + 0.7f * dust + 0.3f * (float)(k >> 1), e);
                    sprite(e, 0.4f + 0.9f * dust, 0.35f + 0.8f * dust, (float)k, UV(PUFF), (Rgb){ 224, 204, 190 }, (int)(210 * (1 - dust)));
                }
            }
            continue;
        }
        if (o->kind == K_CRATE && o->fly <= 0) { /* tumbles out of the truck */
            float f = crate_fall(g, o);
            if (f <= 0) continue;
            s += (o->from_s - o->s) * (1 - f); x += (o->from_x - x) * (1 - f);
            up = 1.0f * (1 - f) + fabsf(sinf(f * 7.854f)) * 1.3f * (1 - f);
            p.pitch = (1 - f) * 6; p.yaw = 0.3f + (1 - f) * 4;
        }
        int mesh = look->mesh + o->color % look->n;
        if (mesh == M_SEDAN0 && o->color >= 210) mesh = M_ITASHA0 + (o->color / 7 & 1); /* one saloon in 42 */
        const Item *it = add(mesh, s, x, up, p);
        if (o->fly > 0) continue;
        if (o->kind == K_BAR) continue;
        if (o->kind == K_BLOCK_CAR || o->kind == K_BLOCK_BUS) block_lamps(g, o, s);
        else if (obstacle_still(o) && it) works_lights(g, o, s, &it->m);
        if (o->kind >= K_LANTERN) boss_lights(g, o, s);
        if (s < 150 && o->kind != K_TRENCH && shape->base <= 0) shadow(s, x, 0.035f, shape->hw + (o->kind == K_BLOCK_CAR ? 0.45f : 0.15f), hl + 0.15f, SHADE);
        if (s - hl < 1 || !look->lx) continue;
        /* tail lamps: the way to read the traffic at night */
        float lx = look->lx, ly = look->ly;
        float r = (o->type == OB_SEDAN ? 0.50f : 0.62f) + s * 0.006f, e[3];
        int alpha = s < 160 ? 150 : (int)(150 * (226 - s) / 66);
        Node n = sample(s - hl - 0.12f);
        for (int d = -1; d <= 1; d += 2) { at(&n, o->x + (float)d * lx, ly, e); glow(e, r, TAIL, alpha); }
        vehicle_lamps(g, o, s, hl, lx, ly);
        if (s < 90 && (o->kind == K_DEKO || o->kind == K_SWEET)) { /* neon, lanterns */
            bool deko = o->kind == K_DEKO;
            for (int d = -1; d <= 1; d += 2) {
                at(&n, o->x + (float)d * (deko ? 1.15f : 0.80f), deko ? 2.9f : 1.5f, e);
                glow(e, deko ? 0.9f : 0.6f, deko ? d < 0 ? (Rgb){ 255, 80, 180 } : (Rgb){ 80, 220, 255 } : (Rgb){ 255, 110, 50 }, 130);
            }
        }
        if (s < 120 && (o->kind == K_TAXI || (o->kind == K_FARM && fmodf(g->state_time + (float)i * 0.3f, 0.8f) < 0.4f))) { /* lantern, beacon */
            bool taxi = o->kind == K_TAXI;
            Node t = sample(s + (taxi ? -0.5f : -0.95f));
            at(&t, o->x + (taxi ? 0 : 0.62f), taxi ? 1.40f : 3.0f, e);
            glow(e, taxi ? 0.62f : 0.8f, taxi ? (Rgb){ 255, 226, 150 } : (Rgb){ 255, 150, 40 }, taxi ? 150 : 220);
        }
        if (s < 70) { layer = L_BEAM; lay(s - hl - 3.6f, s - hl + 0.4f, o->x - 1.3f, o->x + 1.3f, 0.04f, UV(POOL), TAIL, 46, 1); }
    }
    light_models = false;
    build_gap(g);
    build_sites(g);
    build_gates(g);
    node = path;
    for (int i = 0; i < MAX_COIN; i++) {
        const Coin *c = &g->coin[i];
        float s = c->s - g->t;
        float x = c->x;
        if (!c->on || s > 140 || s < -5 || !stands_on(g, s, c->side, &x)) continue;
        Pose p = PLAIN;
        p.yaw = g->state_time * 4 + c->s * 0.35f;
        if (c->value > 1) p.sx = p.sy = p.sz = 1.3f;
        add(M_COIN, s, x, c->y + rain_height(g, c), p);
        float w = sinf(g->state_time * 5 + c->s * 0.9f); /* a glint runs along the line */
        if (s < 70 && w > 0.75f) {
            Node n = sample(s - 0.2f);
            float e[3], r = (w - 0.75f) * 2.6f;
            at(&n, x + 0.18f, c->y + 0.2f, e);
            layer = L_GLOW;
            sprite(e, r, r, g->state_time, UV(STAR), (Rgb){ 255, 246, 200 }, 255);
        }
    }
    for (int i = 0; i < MAX_POWER; i++) {
        float s = g->power[i].s - g->t;
        float x = 0;
        if (g->power[i].type && s < 190 && s > -4 && stands_on(g, s, false, &x)) draw_power(g, &g->power[i]);
    }
    draw_bank(g);
    node = path;
    draw_rival(g);
    /* the player */
    float f = g->flat < -0.35f ? -0.35f : g->flat > 1.15f ? 1.15f : g->flat;
    Pose p = { g->yaw + g->spin, g->pitch + g->tumble, g->roll + (g->crash == CR_HOP ? g->spin * 0.6f : 0),
               (1 + 0.30f * f) * (1 + 0.18f * g->squash), (1 - 0.62f * f) * (1 + 0.22f * g->squash), (1 + 0.12f * f) * (1 - g->squash) };
    bool blink = g->invuln > 0 && g->state == ST_PLAY && ((int)(g->invuln * 20) & 1);
    const CarLook *look = &CAR_LOOK[g->car];
    shadow(0, g->x, g->support + 0.045f, look->hw * p.sx, look->hl, SHADE);
    if (!blink) neon(g->car, 0, g->x, g->support + 0.048f, g->yaw, g->state_time, g->y - g->support);
    layer = L_BEAM; /* headlights on the road */
    if (g->state != ST_DEAD) for (int d = -1; d <= 1; d += 2) headlight(g->car, d, g->x, g->y, g->support, &p, HEAD);
    float turn = fmodf(g->dist / (look->wy * look->ws), 6.2831853f), steer = g->state == ST_DEAD ? 0 : g->yaw * 0.9f;
    Item *car = blink ? NULL : add_car(g->car, 0, g->x, g->y, p, steer, turn);
    if (car) {
        Mat34 m = car->m;
        draw_gear(g, &m);
        draw_cat(g, &m);
        if (look->seat[1] > 0) add_driver(&m, look->seat, steer, g->state_time);
        float fast = (game_velocity(g) - 26) / 40;
        fast = fast < 0 ? 0 : fast > 1 ? 1 : fast;
        for (int k = 0; k < 4; k++) {
            float lx = look->lx[k == 0 || k == 3] * (k < 2 ? -1.0f : 1.0f);
            float e[3], q[4][3], back = 1.0f + 2.6f * fast + 0.8f * fminf(1, rush), sway = -g->vx * 0.05f;
            on_model(&m, lx, look->ly, look->lz - 0.08f, e);
            glow(e, 0.36f, TAIL, 170);
            if (((k == 1 || k == 2) && rush < 0.1f) || g->state == ST_DEAD) continue;
            layer = L_GLOW; /* light trails */
            on_model(&m, lx - 0.10f, look->ly, look->lz, q[0]); on_model(&m, lx + 0.10f, look->ly, look->lz, q[1]);
            on_model(&m, lx + 0.05f + sway, look->ly - 0.057f, look->lz - back, q[2]); on_model(&m, lx - 0.05f + sway, look->ly - 0.057f, look->lz - back, q[3]);
            Uv t = UV(STREAK), up = { t.u0, t.v1, t.u1, t.v0 };
            pic(q[0], q[1], q[2], q[3], up, TAIL, TAIL, (int)(60 + 150 * fast));
        }
    }
    build_police(g);
    build_crash(g, car ? &car->m : NULL);
    layer = L_GLOW;
    for (int i = 0; i < MAX_SPARK; i++) {
        const Spark *k = &g->spark[i];
        if (k->life <= 0) continue;
        float r = 0.06f + k->life * 0.22f, e[3] = { k->x, k->y, k->z };
        sprite(e, r * 0.8f, r * 1.5f, k->life * 9, UV(STAR), k->c, 255);
        sprite(e, r * 0.4f, r * 0.7f, k->life * 9, UV(STAR), W, 255);
    }
}

/* smoke, petals, speed: worked out from the clock, nothing to remember between frames */
static void build_effects(const Game *g) {
    float drift = fabsf(g->yaw) * 3.2f - 0.35f;
    bool ground = g->grounded && g->state != ST_TITLE;
    if (g->state == ST_DEAD) drift = g->state_time < 1.2f ? 1 : 0;
    drift = drift < 0 || !ground ? 0 : drift > 1 ? 1 : drift;
    layer = L_SMOKE;
    if (drift > 0) for (int k = 0; k < 8; k++) { /* brushed tyre smoke */
        float t = fmodf(g->state_time * 2.2f + (float)k * 0.125f, 1), r = (0.16f + 0.62f * t) * (0.5f + 0.5f * drift);
        float side = k & 1 ? 0.72f : -0.72f;
        Node n = sample(-1.6f - 3.2f * t);
        float e[3];
        at(&n, g->x + side * (1 + 0.6f * t) - g->yaw * 2, g->y + 0.18f + r * 0.7f, e);
        sprite(e, k & 2 ? r : -r, r * 0.86f, (float)k * 0.7f, UV(PUFF), (Rgb){ 214, 214, 240 }, (int)(230 * drift * (1 - t * t)));
    }
    int here = exit_highway(&g->exit, (int)floorf(g->dist / SEG_LEN) + 3), street = small_road == path ? small_at[BACK + 3] : -1;
    petals(g, here, now.place == PL_TOKYO && (street >= 0 ? exit_sunk(&g->exit, (float)street) > 4 : here != EXIT_NO && is_park(here)), street >= 0);
    float fast = (game_velocity(g) - 40) / 26;
    if (fast > 0 && g->state == ST_PLAY) for (int k = 0; k < 16; k++) { /* thin lines at the edges of the view */
        u32 q = hash_u32((u32)k + 900);
        float s = fmodf((float)(q % 600) * 0.1f + 60 * 6000 - g->dist * 1.4f, 60) - 6, len = 3 + 6 * fast;
        float x = (k & 1 ? 1.0f : -1.0f) * ((small_road == path ? SIDE_WIDE + 0.6f : EDGE - 1.0f) + (float)(q >> 8 & 15) * 0.12f), y = g->high + 1.4f + (float)(q >> 13 & 31) * 0.16f, p[4][3];
        Node a = sample(s), b = sample(s + len);
        at(&a, x, y, p[0]); at(&a, x, y + 0.05f, p[1]); at(&b, x, y + 0.05f, p[2]); at(&b, x, y, p[3]);
        layer = L_GLOW;
        pic(p[0], p[1], p[2], p[3], UV(STREAK), (Rgb){ 200, 214, 255 }, (Rgb){ 200, 214, 255 }, (int)(110 * (fast > 1 ? 1 : fast)));
    }
}

static void look_at(const float *eye, const float *to) {
    float f[3], len = 0;
    memcpy(cam_eye, eye, sizeof cam_eye);
    zoom = 1;
    for (int k = 0; k < 3; k++) { f[k] = to[k] - eye[k]; len += f[k] * f[k]; }
    len = sqrtf(len);
    for (int k = 0; k < 3; k++) f[k] /= len;
    float rl = sqrtf(f[0] * f[0] + f[2] * f[2]);
    float r[3] = { f[2] / rl, 0, -f[0] / rl };
    float u[3] = { f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0] };
    const float *row[3] = { r, u, f };
    for (int k = 0; k < 3; k++) {
        for (int c = 0; c < 3; c++) out->view.m[k][c] = row[k][c];
        out->view.m[k][3] = -(row[k][0] * eye[0] + row[k][1] * eye[1] + row[k][2] * eye[2]);
    }
}
static void build_camera(const Game *g) {
    float back = 7.3f + 5.0f * g->police_near + 1.5f * g->crowd + 1.4f * (g->boost - 1) / (TURBO_SPEED - 1), hop = g->high + (g->y - g->high) * 0.45f, up = 3.5f + 1.7f * g->crowd;
    Node n = sample(-back), m = sample(7.5f);
    float j = g->shake * 0.22f, jx = sinf(g->state_time * 71) * j, jy = cosf(g->state_time * 83) * j;
    float eye[3], look[3], wide;
    rush_camera(g, &back, &jx, &jy);
    n = sample(-back);
    at(&n, g->x * 0.80f + g->exit.camera * 0.20f + jx, up + 0.9f * g->police_near + hop + jy, eye);
    at(&m, g->x * 0.88f + g->exit.camera * 0.12f, 0.9f + hop, look);
    wide = zoom;
    look_at(eye, look);
    zoom = wide;
    widen();
}

/* ---- HUD ------------------------------------------------------------------------------------ */
/* The name of the song from the platform's picture, at most `most` wide: a longer one slides along. */
static int words_w(int most) { return view_words < most ? view_words : most; }
static Rect words(int x, int y, int most) {
    const int w = words_w(most), over = view_words - w;
    const float slide = (float)over / 30, t = fmodf(view_radio.title_t, slide + 3) - 1.5f; /* it stands for 1.5 seconds at each end */
    const int from = over <= 0 || t < 0 ? 0 : t > slide ? over : (int)(t * 30), unit = 2048 / WORDS_W;
    return (Rect){ (s16)x, (s16)y, (s16)w, WORDS_H, (s16)(from * unit), 0, (s16)((from + w) * unit), 2048, WHITE.r, WHITE.g, WHITE.b, 255 };
}
static void build_radio_popup(int y) { /* a new station: a few seconds on the top screen, whatever the player is doing */
    const RadioHud *r = &view_radio;
    if (r->popup <= 0 || !r->station[0]) return;
    int w = view_words ? words_w(330) : text_w(r->line, 1), tall = view_words ? 39 : r->line[0] ? 34 : 24; /* no line while a host speaks */
    if (y > TOP_H - tall) y = TOP_H - tall;
    if (w < text_w(r->station, 2)) w = text_w(r->station, 2);
    w += 22;
    int x = r->popup < 0.25f ? (int)(-w * (1 - r->popup * 4)) : 0; /* leaves to the left */
    rounded(x - 8, y, w + 8, tall, 8, INK, 235); rect(x, y, 5, tall, PINK, 255);
    text(r->station, x + 14, y + 5, 2, LEFT, false, CYAN);
    if (view_words) out->words_top = words(x + 14, y + 21, 330);
    else text(r->line, x + 14, y + 23, 1, LEFT, false, WHITE);
}
static void wrench_icon(int x, int y, int k, Rgb c) { icon_shadow(k > 1 ? UI_WRENCH28 : UI_WRENCH14, x, y, c); }
/* the word to complete: one tile per letter, bright when found, an outline before; `size` = 1 or 2 */
static void charm_icon(int n, int x, int y) { /* a small omamori, 12 by 18, in few rectangles */
    const Rgb c = PARTS[PART_CHARM][n].c;
    rect(x + 5, y, 2, 4, WHITE, 255);
    rounded(x, y + 3, 12, 15, 3, INK, 255); rounded(x + 1, y + 4, 10, 13, 2, c, 255);
    rect(x + 4, y + 7, 4, 8, (Rgb){ 252, 244, 226 }, 255); rect(x + 5, y + 8, 2, 6, shade(c, 0.7f), 255);
}
static void word_tiles(int x, int y, int size, int found, bool flash) {
    static const Rgb EDGE_OFF = { 150, 140, 184 }; /* still to find: an empty outline */
    char s[2] = { 0, 0 };
    int w = size > 1 ? 18 : 11;
    for (int k = 0; k < LETTERS_LEN; k++, x += w + 2) {
        bool on = k < found && !(flash && k == found - 1);
        rounded(x, y, w, 7 * size + 6, 3, on ? INK : EDGE_OFF, 255);
        rounded(x + 1, y + 1, w - 2, 7 * size + 4, 2, on ? YELLOW : INK, 255);
        s[0] = LETTERS[k];
        glyphs(s, x + (w - text_w(s, size) + 1) / 2, y + 3, size, false, on ? INK : EDGE_OFF);
    }
}
#define HELP_TIME 5.0f /* seconds at the start of every run */
/* what the thumbs do, large: the button as it looks on the console, then the word and which way the car goes */
static void build_help(const Game *g, bool pc) {
    if (g->state != ST_PLAY || g->time > HELP_TIME) return;
    static const char *const WHAT[3] = { "STEER", "JUMP", "FLATTEN" }, *const KEY[3] = { "< >", "SPACE", "DOWN" };
    static const int D = 28;
    float out_at = g->time - (HELP_TIME - 0.25f);
    int y = TOP_H - 38 + (out_at > 0 ? (int)(out_at * 160) : 0), w[3], all = 0; /* leaves downwards */
    for (int k = 0; k < 3; k++) all += w[k] = (pc ? text_w(KEY[k], 1) + 12 : D) + 6 + text_w(WHAT[k], 2) + (k ? 18 : 0);
    int gap = (TOP_W - 16 - all) / 3, x = 8 + gap / 2;
    if (pc) x += 40, gap -= 26; /* on Windows the dashboard covers the corner */
    rect(0, y - 1, TOP_W, 2, PINK, 255); rect(0, y + 1, TOP_W, TOP_H - y, INK, 215);
    for (int k = 0; k < 3; x += w[k++] + gap) {
        int kw = pc ? text_w(KEY[k], 1) + 12 : D, tx = x + kw + 6;
        if (pc) { rounded(x, y + 9, kw, 20, 4, INK, 255); rounded(x + 1, y + 10, kw - 2, 18, 3, WHITE, 255); glyphs(KEY[k], x + 6, y + 15, 1, false, INK); }
        else if (k) cap((char)k, x, y + 20, D, D);
        else { rounded(x, y + 6, D, D, 14, WHITE, 255); rounded(x + 1, y + 7, D - 2, D - 2, 13, (Rgb){ 70, 66, 92 }, 255); icon(UI_STICK26, x + 1, y + 7, WHITE); }
        text(WHAT[k], tx, y + 13, 2, LEFT, false, WHITE);
        if (k) icon(k == 1 ? UI_UP14 : UI_DOWN14, tx + text_w(WHAT[k], 2) + 5, y + 13, k == 1 ? CYAN : YELLOW);
    }
}
#ifdef CR_TURBO_KEY
#include "turbo_view.h"
#endif
static void daily_bar(int x, int y, int w, int h, float part, Rgb c);
/* ---- the stamp book, see stamps.h ---- */
static const Rgb PAPER = { 250, 240, 218 }, FAINT = { 222, 206, 178 }, SOFT = { 142, 112, 104 };
static Rgb stamp_ink(int place) {
    static const Rgb PAD[5] = { { 212, 44, 48 }, { 40, 72, 168 }, { 20, 122, 92 }, { 150, 44, 132 }, { 214, 92, 20 } };
    return PAD[place * 3 % 5];
}
static void build_new_stamp(const Game *g, int cx, int y) { /* during a run, on arrival: it falls on the paper, then stays */
    const Travel *t = &g->travel;
    float age = g->time - t->stamp_at;
    char s[32];
    bool full = stamps_full();
    rounded(cx - 97, y, 194, 50, 7, INK, 255); rounded(cx - 95, y + 2, 190, 46, 6, PAPER, 255);
    if (age > 0.10f) icon(UI_STAMP[0][t->stamp], cx - 87, y + 7, stamp_ink(t->stamp));
    glyphs(full ? "BOOK COMPLETE!" : "NEW STAMP!", cx - 42, y + 7, 1, false, full ? (Rgb){ 212, 44, 48 } : SOFT);
    glyphs(place_name(t->stamp), cx - 42, y + 18, 2 - (text_w(place_name(t->stamp), 2) > 130), false, INK);
    snprintf(s, sizeof s, full ? "CAPYBARA VAN IS YOURS" : "%d / %d", stamps_count(), PL_COUNT);
    glyphs(s, cx - 42, y + 37, 1, false, stamp_ink(t->stamp));
}
static void build_stamps_page(void) { /* menu.h: MP_STAMPS */
    char s[32];
    int at = menu.row % PL_COUNT, x0 = MB_BOOK_X + MB_BOOK_COLS * MB_BOOK_STEP + 4, mid = (x0 + BOT_W - 4) / 2;
    bool has = stamps_has(at);
    rounded(2, 30, x0 - 5, 167, 6, INK, 255); rounded(4, 32, x0 - 9, 163, 5, PAPER, 255);
    for (int k = 0; k < PL_COUNT; k++) {
        int x = MB_BOOK_X + k % MB_BOOK_COLS * MB_BOOK_STEP, y = MB_BOOK_Y + k / MB_BOOK_COLS * MB_BOOK_ROW;
        if (k == at) rounded(x, y + 1, MB_BOOK_STEP, 38, 4, YELLOW, 255);
        icon(UI_STAMP[0][k], x + 1, y + 2, stamps_has(k) ? stamp_ink(k) : k == at ? shade(YELLOW, 0.84f) : FAINT);
    }
    rounded(x0, 30, BOT_W - 2 - x0, 100, 6, INK, 255); rounded(x0 + 2, 32, BOT_W - 6 - x0, 96, 5, PAPER, 255);
    icon(UI_STAMP[1][at], mid - 36, 35, has ? stamp_ink(at) : FAINT);
    glyphs(place_name(at), mid - text_w(place_name(at), 1) / 2, 114, 1, false, has ? INK : SOFT);
    snprintf(s, sizeof s, "%d / %d", stamps_count(), PL_COUNT);
    text(s, mid, 136, 2, CENTER, false, YELLOW);
    daily_bar(x0 + 2, 154, BOT_W - 6 - x0, 8, (float)stamps_count() / PL_COUNT, stamps_full() ? POWER_RGB[PW_SAVED] : CYAN);
    text(stamps_full() ? "COMPLETE!" : "FILL IT, WIN", mid, 168, 1, CENTER, false, stamps_full() ? POWER_RGB[PW_SAVED] : WHITE);
    text("CAPYBARA VAN", mid, 181, 1, CENTER, false, PINK);
}
/* ---- the challenge of the day, see daily.h ---- */
static void daily_bar(int x, int y, int w, int h, float part, Rgb c) {
    rounded(x, y, w, h, h / 2, INK, 255);
    int in_w = (int)((float)(w - 4) * part);
    if (in_w >= h - 4) rounded(x + 2, y + 2, in_w, h - 4, h / 2 - 2, c, 255);
}
static void daily_count(const Challenge *c, char *s, size_t n) { /* how far today's runs have come */
    int p = daily_progress();
    if (c->kind == DC_DIST) snprintf(s, n, "%d.%d / %d KM", p / 1000, p / 100 % 10, c->goal / 1000);
    else snprintf(s, n, "%d / %d", p, c->goal);
}
static void daily_reward(const Challenge *c, int right, int y) { /* small: the icon and the figure, ending at `right` */
    char s[16];
    snprintf(s, sizeof s, "+%d", c->wrenches ? c->wrenches : c->coins);
    text(s, right, y, 2, RIGHT, false, c->wrenches ? POWER_RGB[PW_WRENCH] : YELLOW);
    int x = right - text_w(s, 2) - 18;
    if (c->wrenches) wrench_icon(x, y, 1, POWER_RGB[PW_WRENCH]); else coin_icon(x, y);
}
static void build_daily_band(void) { /* title screen */
    Challenge c = daily_challenge(daily.day);
    char s[40], n[24];
    rounded(4, MB_DAILY_Y, BOT_W - 8, MB_DAILY_H, 6, INK, 200);
    glyphs("TODAY", 12, MB_DAILY_Y + 4, 1, false, daily.given ? POWER_RGB[PW_SAVED] : PINK);
    daily_text(&c, s, sizeof s); glyphs(s, 52, MB_DAILY_Y + 4, 1, false, WHITE);
    daily_bar(12, MB_DAILY_Y + 15, 150, 8, (float)daily_progress() / (float)c.goal, daily.given ? POWER_RGB[PW_SAVED] : CYAN);
    daily_count(&c, n, sizeof n); glyphs(n, 168, MB_DAILY_Y + 15, 1, false, CYAN);
    if (daily.given) text("DONE!", BOT_W - 12, MB_DAILY_Y + 6, 2, RIGHT, true, POWER_RGB[PW_SAVED]);
    else daily_reward(&c, BOT_W - 12, MB_DAILY_Y + 6);
}
static void build_daily_page(void) { /* menu.h: MP_DAILY */
    static const Rgb HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 };
    static const char *const DAY[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    const Rgb GREEN = POWER_RGB[PW_SAVED];
    Challenge c = daily_challenge(daily.day);
    char s[40];
    int today = daily_weekday(daily.day);
    rounded(8, 34, BOT_W - 16, 102, 8, INK, 255); rounded(10, 36, BOT_W - 20, 98, 6, HEAD, 255);
    daily_text(&c, s, sizeof s); text(s, BOT_W / 2, 45, 2, CENTER, false, YELLOW);
    glyphs(c.one_run ? "IN A SINGLE RUN" : "IN ALL YOUR RUNS OF TODAY", (BOT_W - text_w(c.one_run ? "IN A SINGLE RUN" : "IN ALL YOUR RUNS OF TODAY", 1)) / 2, 65, 1, false, CYAN);
    daily_bar(22, 79, BOT_W - 44, 14, (float)daily_progress() / (float)c.goal, daily.given ? GREEN : CYAN);
    daily_count(&c, s, sizeof s); text(s, 22, 98, 1, LEFT, false, WHITE);
    if (daily.given) text("DONE! SEE YOU TOMORROW", BOT_W / 2, 113, 2, CENTER, false, GREEN);
    else {
        text("REWARD", 22, 113, 2, LEFT, false, WHITE);
        if (c.wrenches) snprintf(s, sizeof s, "%d WRENCH", c.wrenches); else snprintf(s, sizeof s, "%d COINS", c.coins);
        text(s, BOT_W - 22, 113, 2, RIGHT, false, c.wrenches ? GREEN : YELLOW);
        int x = BOT_W - 22 - text_w(s, 2) - 20;
        if (c.wrenches) wrench_icon(x, 113, 1, GREEN); else coin_icon(x, 113);
    }
    for (int k = 0; k < 7; k++) { /* the week always pays the same */
        int x = 8 + k * 44, y = 144;
        bool on = k == today;
        rounded(x, y, 40, 46, 5, on ? WHITE : INK, 255); rounded(x + 2, y + 2, 36, 42, 4, on ? HEAD : OFF, 255);
        glyphs(DAY[k], x + (40 - text_w(DAY[k], 1)) / 2, y + 6, 1, false, on ? YELLOW : WHITE);
        int pays = daily_coins(k);
        if (pays) { icon(UI_COIN14, x + 13, y + 16, YELLOW); snprintf(s, sizeof s, "%d", pays); glyphs(s, x + (40 - text_w(s, 1)) / 2, y + 33, 1, false, YELLOW); }
        else icon(UI_WRENCH28, x + 6, y + 15, GREEN);
    }
}
CONSOLE static void build_daily_line(void) { /* one line of the dashboard, during a run, where the lights of the police flash */
    Challenge c = daily_challenge(daily.day);
    char s[40], n[24];
    if (daily.given || daily.reached) { glyphs("TODAY'S CHALLENGE: DONE!", (BOT_W - text_w("TODAY'S CHALLENGE: DONE!", 1)) / 2, 223, 1, false, POWER_RGB[PW_SAVED]); return; }
    daily_text(&c, s, sizeof s); glyphs(s, 12, 223, 1, false, WHITE);
    daily_count(&c, n, sizeof n); glyphs(n, BOT_W - 12 - text_w(n, 1), 223, 1, false, CYAN);
}
/* the green sign of the next exit with the metres that are left, whatever can be seen of the road; returns the row below it */
static int build_exit_sign(const Game *g, int y) {
    const bool rest = g->exit.kind == EX_KIND_REST;
    const Rgb BOARD = rest ? (Rgb){ 24, 74, 168 } : (Rgb){ 12, 104, 84 };
    float to = (float)g->exit.from * SEG_LEN - g->dist, t = to / game_velocity(g);
    char s[24];
    if (t > EXIT_NOTICE || to < 0) return y;
    bool now_ = to < (float)g->exit.lane * SEG_LEN * 0.8f, blink = now_ && ((int)(g->state_time * 6) & 1);
    if (g->exit.to) { /* a fork: where each way leads, and whether its stamp is still missing */
        const int to_[2] = { g->exit.to, travel_stop(g, g->exit.leg + 1).place };
        const Rgb SEEN = { 150, 206, 190 };
        rounded(4, y, 148, 55, 5, INK, 255); rounded(5, y + 1, 146, 53, 4, WHITE, 255); rounded(7, y + 3, 142, 49, 3, BOARD, 255);
        icon(UI_EXIT12, 11, y + 7, blink ? YELLOW : WHITE);
        icon(UI_UP14, 10, y + 21, SEEN);
        for (int k = 0; k < 2; k++) {
            bool fresh = !stamps_has(to_[k]);
            text(place_name(to_[k]), 28, y + 9 + k * 15, 1, LEFT, false, k ? SEEN : blink ? YELLOW : WHITE);
            if (fresh) { rounded(117, y + 7 + k * 15, 30, 12, 3, YELLOW, 255); glyphs("NEW", 132 - text_w("NEW", 1) / 2, y + 9 + k * 15, 1, false, INK); }
        }
        snprintf(s, sizeof s, "EXIT IN %dM", ((int)to + 9) / 10 * 10);
        text(s, 11, y + 40, 1, LEFT, false, YELLOW);
        return y + 58;
    }
    rounded(4, y, 108, 36, 5, INK, 255); rounded(5, y + 1, 106, 34, 4, WHITE, 255); rounded(7, y + 3, 102, 30, 3, BOARD, 255);
    if (rest) { icon(UI_PARKING24, 37, y + 6, WHITE); icon(UI_EXIT24, 9, y + 6, blink ? YELLOW : WHITE); }
    else { icon(UI_DEGUCHI36, 36, y + 3, WHITE); icon(UI_EXIT24, 9, y + 6, blink ? YELLOW : WHITE); }
    text(rest ? "REST" : "EXIT", 105, y + 8, 1, RIGHT, false, WHITE);
    snprintf(s, sizeof s, "%dM", ((int)to + 9) / 10 * 10);
    text(s, 105, y + 20, 1, RIGHT, false, YELLOW);
    return y + 39;
}
/* ---- missions, rank and the nearest goals, see career.h ---- */
static void mission_line(const Mission *m, bool run, int x, int y, int w) { /* one line: what to do, how far it is */
    char s[48], n[24];
    mission_text(m, s, sizeof s); glyphs(s, x, y, 1, false, WHITE);
    mission_count(m, run, n, sizeof n); glyphs(n, x + w - text_w(n, 1), y, 1, false, CYAN);
}
static void rank_gift(const Rank *r, char *s, size_t n) {
    if (r->wrenches) snprintf(s, n, "+%d WRENCH%s", r->wrenches, r->wrenches > 1 ? "ES" : ""); else snprintf(s, n, "+%d COINS", r->coins);
}
static void build_missions_page(void) { /* menu.h: MP_MISSIONS */
    static const Rgb HEAD = { 58, 42, 92 };
    static const Rgb HARD[3] = { { 120, 226, 150 }, { 255, 212, 48 }, { 255, 92, 150 } };
    char s[64];
    const Rank *r = &RANK[career.rank], *next = career.rank + 1 < RANKS ? r + 1 : NULL;
    rounded(8, 33, BOT_W - 16, 56, 8, INK, 255); rounded(10, 35, BOT_W - 20, 52, 6, HEAD, 255);
    snprintf(s, sizeof s, "RANK %d", career.rank + 1); glyphs(s, 20, 44, 1, false, PINK);
    text(r->name, 28 + text_w(s, 1), 40, 2, LEFT, true, YELLOW);
    if (next) {
        daily_bar(20, 58, BOT_W - 40, 10, (float)(career.stars - r->stars) / (float)(next->stars - r->stars), YELLOW);
        snprintf(s, sizeof s, "%d STAR%s TO %s", next->stars - career.stars, next->stars - career.stars == 1 ? "" : "S", next->name); glyphs(s, 20, 73, 1, false, WHITE);
        rank_gift(next, s, sizeof s); glyphs(s, BOT_W - 20 - text_w(s, 1), 73, 1, false, next->wrenches ? POWER_RGB[PW_WRENCH] : YELLOW);
    } else { snprintf(s, sizeof s, "THE HIGHEST RANK! %d MISSIONS DONE", career.done); glyphs(s, 20, 66, 1, false, CYAN); }
    for (int i = 0; i < MISSIONS; i++) {
        const Mission *m = &career.m[i];
        const int y = 93 + i * 35;
        rounded(8, y, BOT_W - 16, 32, 6, INK, 255); rounded(8, y, 5, 32, 2, HARD[m->level], 255);
        mission_text(m, s, sizeof s); glyphs(s, 20, y + 6, 1, false, WHITE);
        snprintf(s, sizeof s, "+%d", mission_coins(m->level)); text(s, BOT_W - 16, y + 3, 2, RIGHT, false, YELLOW); coin_icon(BOT_W - 34 - text_w(s, 2), y + 3);
        daily_bar(20, y + 19, 150, 8, mission_part(m, false), CYAN);
        mission_count(m, false, s, sizeof s); glyphs(s, 176, y + 19, 1, false, CYAN);
        snprintf(s, sizeof s, "+%d STAR%s", mission_stars(m->level), m->level ? "S" : ""); glyphs(s, BOT_W - 16 - text_w(s, 1), y + 21, 1, false, HARD[m->level]);
    }
}
static void career_message(int cx, int y) { /* on the road: small and high */
    const CareerNews *n = career_news();
    char s[48];
    if (!n) return;
    rounded(cx - 100, y - 2, 200, 38, 8, INK, 190);
    if (n->rank) {
        text(RANK[n->at].name, cx, y + 2, 2, CENTER, true, YELLOW);
        char gift[24]; rank_gift(&RANK[n->at], gift, sizeof gift);
        snprintf(s, sizeof s, "NEW RANK!   %s", gift);
        glyphs(s, cx - text_w(s, 1) / 2, y + 22, 1, false, WHITE);
        return;
    }
    snprintf(s, sizeof s, "MISSION DONE! +%d", mission_coins(n->m.level));
    text(s, cx, y + 2, 2, CENTER, true, CYAN);
    mission_text(&n->m, s, sizeof s); glyphs(s, cx - text_w(s, 1) / 2, y + 22, 1, false, WHITE);
}
static void goal_line(const Goal *q, int cx, int y, int w) { /* the nearest one, large when it was close */
    char s[88];
    bool near = q->part >= GOAL_NEAR;
    snprintf(s, sizeof s, near ? "SO CLOSE! %s" : "%s", q->text);
    if (near && text_w(s, 2) > w) snprintf(s, sizeof s, "%s", q->text); /* the colour says it */
    int k = text_w(s, 2) > w ? 1 : 2;
    text(s, cx, k > 1 ? y : y + 4, k, CENTER, false, near ? YELLOW : WHITE);
}
static bool new_rank_line(int cx, int y) { /* after a run, in place of the advice */
    char s[72], gift[24];
    if (!career.run_rank) return false;
    rank_gift(&RANK[career.run_rank], gift, sizeof gift);
    snprintf(s, sizeof s, "NEW RANK: %s!  %s", RANK[career.run_rank].name, gift);
    text(s, cx, y, 1, CENTER, false, YELLOW);
    return true;
}
static void earned_line(const Game *g, char *s, size_t n) {
    char more[32] = "";
    if (career.run_done) snprintf(more, sizeof more, "     MISSION%s +%d", career.run_done == 1 ? "" : "S", career.run_coins);
    snprintf(s, n, "+%d COIN%s%s     TOTAL %d", g->coins, g->coins == 1 ? "" : "S", more, garage.coins);
}
CONSOLE static void build_top(const Game *g, const char *label) {
    char s[96];
    panel = out->top; panel_n = &out->n_top;
    bool blink = (int)(g->state_time * 2.5f) & 1;
    if (g->state == ST_TITLE) {
        build_radio_popup(148);
        pixels("CRAZY", TOP_W / 2 - 34, 26, 7, YELLOW);
        pixels("RUNNER", TOP_W / 2 + 14, 82, 7, PINK);
        snprintf(s, sizeof s, "PRESS %s TO DRIVE", label); /* DRIVE: the word on the button of the bottom screen */
        if (!blink) text(s, TOP_W / 2, 186, 2, CENTER, false, WHITE);
        snprintf(s, sizeof s, "COINS %d", garage.coins); text(s, TOP_W - 10, 18, 1, RIGHT, false, YELLOW);
        if (garage.wrenches > 0) { snprintf(s, sizeof s, "WRENCHES %d", garage.wrenches); text(s, TOP_W - 10, 28, 1, RIGHT, false, WHITE); }
        snprintf(s, sizeof s, "RANK %d", career.rank + 1); text(s, 10, 5, 1, LEFT, false, WHITE); text(RANK[career.rank].name, 10, 15, 1, LEFT, false, YELLOW);
        if (g->best > 0) { snprintf(s, sizeof s, "BEST SCORE %d", g->best); text(s, TOP_W / 2, 212, 2, CENTER, false, CYAN); }
        icon(UI_SIGN_BY, TOP_W - 75, 173, INK); icon(UI_SIGN_BY, TOP_W - 76, 172, YELLOW); /* A GAME BY ANKI, in the colours of the logo */
        icon(UI_SIGN_ANKI, TOP_W - 74, 174, INK); icon(UI_SIGN_ANKI, TOP_W - 76, 172, PINK);
        return;
    }
    rounded(-8, 3, 146, 24, 8, INK, 165); rounded(TOP_W - 82, 3, 90, 24, 8, INK, 165);
    snprintf(s, sizeof s, "%07d", g->score);
    text(s, 8, 8, 2, LEFT, true, score_color(g));
    int rate = (int)(game_rate(g) * 10 + 0.5f); /* what a metre is worth: it climbs with the speed */
    snprintf(s, sizeof s, "X%d.%d", rate / 10, rate % 10);
    text(s, 133, 12, 1, RIGHT, false, g->turbo > 0 ? POWER_RGB[PW_TURBO] : CYAN);
    snprintf(s, sizeof s, "%d", g->coins);
    text(s, TOP_W - 10, 8, 2, RIGHT, true, YELLOW);
    int cx = TOP_W - 10 - text_w(s, 2) - 16;
    coin_icon(cx, 8);
    int rw = coin_rate(g, s, sizeof s);
    if (rw) { rounded(TOP_W - 85 - rw, 5, rw, 20, 6, INK, 165); text(s, TOP_W - 85 - rw / 2, 8, 2, CENTER, false, POWER_RGB[PW_TURBO]); }
    int radio_y = g->state == ST_PAUSE ? 206 : g->state == ST_DEAD ? 192 : 31; /* clear of the panels, high on the road */
    if (g->state != ST_DEAD) { /* what is running, and for how long */
        const Exit *e = &g->exit;
        Running run[RUNNING];
        running(g, run);
        int y = 31;
        if (e->state == EX_AHEAD && g->state == ST_PLAY) y = build_exit_sign(g, y);
#ifdef CR_TURBO_KEY
        y = build_reserve(g, y);
#endif
        if (best_close(g)) { rounded(-8, y, 112, 13, 6, INK, 165); snprintf(s, sizeof s, "%d TO BEST", g->mark + 1 - g->score); text(s, 5, y + 3, 1, LEFT, false, PINK); y += 15; }
        if (g->fever > 0) {
            rounded(-8, y, 112, 19, 6, INK, 165);
            icon(UI_BOLT12, 5, y + 3, PINK); text("COIN FEVER", 21, y + 3, 1, LEFT, false, WHITE);
            rounded(21, y + 12, 77, 4, 2, INK, 255); rounded(21, y + 12, (int)(77 * g->fever / FEVER_TIME), 4, 2, PINK, 255);
            y += 21;
        }
        if (g->bank > 0) {
            rounded(-8, y, 112, 19, 6, INK, 165);
            icon(UI_COIN14, 4, y + 2, YELLOW); text("COIN RAIN", 21, y + 3, 1, LEFT, false, YELLOW);
            rounded(21, y + 12, 77, 4, 2, INK, 255); rounded(21, y + 12, (int)(77 * g->bank / BANK_TIME), 4, 2, YELLOW, 255);
            y += 21;
        }
        for (int k = 0; k < RUNNING; k++) {
            if (run[k].left <= 0) continue;
            const Rgb hue = run[k].hue;
            rounded(-8, y, 112, 19, 6, INK, 165);
            icon(run[k].what, 5, y + 3, hue);
            text(run[k].name, 21, y + 3, 1, LEFT, false, WHITE);
            rounded(21, y + 12, 77, 4, 2, INK, 255);
            rounded(21, y + 12, (int)(77 * run[k].left), 4, 2, hue, 255);
            y += 21;
        }
        if (g->state == ST_PLAY) radio_y = g->popup > 0 && y < 58 ? 58 : y;
        if (g->life) { rounded(TOP_W - 82, 31, 90, 13, 6, INK, 165); text("EXTRA LIFE", TOP_W - 10, 34, 1, RIGHT, false, POWER_RGB[PW_SAVED]); }
        build_combo(g, TOP_W, g->life ? 46 : 31);
    }
    build_radio_popup(radio_y);
    if (g->state == ST_PLAY) {
        const bool choice = build_rest_choice(g, TOP_W / 2 + 10 /* clear of what is running */, 33); /* in the place of the messages */
        const int low = choice ? 72 : g->popup > 0 ? 58 : 33;
        const int news = below_news(g, low), panel = below_combo(g, 31, 15), say_x = g->show.kind == SH_RIVAL && news > 33 ? TOP_W / 2 - 60 : TOP_W / 2; /* lower down it would reach the panel of the duel */
        show_panel(g, TOP_W, panel < 72 ? 72 : panel);
        show_message(g, say_x, news);
        show_duel(g, say_x, news);
        if (!choice) fever_lines(g, TOP_W / 2, news);
        if (!choice && g->popup > 0) {
            static const char *const SAY[PW_COUNT] = { "", "MAGNET!", "TURBO!", "SAVED!", "", "+1 WRENCH!", "REPAIRED!", "DETOUR!", "COIN FEVER!", "NEW BEST!", "COIN RAIN!", "LOST THEM!", "DODGED!", "ROAD BLOCK!",
                "" /* the choice is shown instead */, "COFFEE!", "RAMEN!", "FULL TANK!", "LUCKY CAT!",
#ifdef CR_TURBO_KEY
                "TURBO READY!", "+10 COINS!", /* SPARE_COINS */
#endif
            };
            if (g->popup_type == PW_LETTER) word_tiles(TOP_W / 2 - 53, 33, 2, g->letters, g->popup > 1.4f && ((int)(g->popup * 5) & 1));
            else if (g->popup_type == PW_DETOUR && g->exit.to) { snprintf(s, sizeof s, "TO %s!", place_name(g->exit.to)); text(s, TOP_W / 2, 33, text_w(s, 3) > 176 ? 2 : 3, CENTER, true, POWER_RGB[PW_DETOUR]); }
            else text(SAY[g->popup_type], TOP_W / 2, 33, 3, CENTER, true, g->popup_type == PW_BANK ? YELLOW : POWER_RGB[g->popup_type]); /* small and high: the road stays visible */
        }
        if (travel_shows(&g->travel, g->time) && g->exit.state != EX_ON && !toll_ahead(g)) build_new_stamp(g, TOP_W / 2, daily.reached && g->time < daily.reached_at + 3 ? 98 : gap_sign_on(g) ? 78 : g->popup > 0 ? 58 : 33);
        if (daily.reached && g->time < daily.reached_at + 3) { /* the goal of the day: what it pays */
            Challenge c = daily_challenge(daily.day);
            int y = toll_ahead(g) && g->popup <= 0 ? 74 : low;
            rounded(TOP_W / 2 - 92, y - 2, 184, 38, 8, INK, 190);
            text("CHALLENGE DONE!", TOP_W / 2, y + 2, 2, CENTER, true, POWER_RGB[PW_SAVED]);
            daily_reward(&c, TOP_W / 2 + (c.wrenches ? 22 : 30), y + 19);
        } else if (!travel_shows(&g->travel, g->time) && (g->popup > 0 || !toll_ahead(g))) career_message(TOP_W / 2, low);
        if (g->police > 0) {
            if ((int)(g->state_time * LAMP_RATE) & 1) text("POLICE!", TOP_W / 2, 8, 2, CENTER, true, RED);
            rounded(TOP_W / 2 - 51, 25, 102, 6, 3, INK, 255);
            rounded(TOP_W / 2 - 50, 26, (int)(100 * g->police / fmaxf(g->chase_len, 1)), 4, 2, RED, 255);
        } else if (g->hold <= 0 && g->time < 1.2f) text("GO!", TOP_W / 2, 32, 3, CENTER, true, YELLOW); /* high and small: the first cars stay in sight */
        if (g->hold > 0) { snprintf(s, sizeof s, "%d", (int)ceilf(g->hold / RESUME_BEAT)); text(s, TOP_W / 2, 60, 7, CENTER, true, YELLOW); }
        else if (g->stomp_time > 0) { snprintf(s, sizeof s, "+%d", g->stomp); text(s, TOP_W / 2 + 62, 118 - (int)((STOMP_TIME - g->stomp_time) * 40), 2, LEFT, true, YELLOW); } /* beside the car */
        if (g->popup <= 0) build_toll_panel(g, TOP_W / 2, 33);
        build_help(g, label[0] == 'E');
#ifdef CR_TURBO_KEY
        build_reserve_help(g);
#endif
        build_gap_sign(g, label[0] == 'E');
    } else if (g->state == ST_PAUSE) {
        rect(0, 74, TOP_W, 56, INK, 170);
        text("PAUSED", TOP_W / 2, 84, 5, CENTER, true, WHITE);
        rect(0, 132, TOP_W, 70, INK, 170);
        for (int i = 0; i < MISSIONS; i++) { mission_line(&career.m[i], true, 70, 138 + i * 21, TOP_W - 140); daily_bar(70, 148 + i * 21, TOP_W - 140, 7, mission_part(&career.m[i], true), CYAN); }
    } else if (g->state_time > result_at(g)) {
        bool crash = g->end == END_CRASH;
        rect(0, 30, TOP_W, 158, INK, 180);
        const char *what = crash_title(g);
        int big = what[strspn(what, "ABCDEGHOPRSTU!")] ? 3 : 5; /* the largest letters: only these are drawn, see tools/paint_ui.py */
        text(what, TOP_W / 2, big == 5 ? 30 : 41, big, CENTER, true, crash ? YELLOW : RED);
        if (!new_rank_line(TOP_W / 2, 71)) text(game_tip(g), TOP_W / 2, 71, 1, CENTER, false, CYAN);
        snprintf(s, sizeof s, "SCORE %d", g->score);
        text(s, TOP_W / 2, 83, 3, CENTER, false, WHITE);
        if (g->new_best) text("NEW BEST!", TOP_W / 2, 106, 2, CENTER, true, PINK);
        else { snprintf(s, sizeof s, "BEST %d", g->best); text(s, TOP_W / 2, 110, 1, CENTER, false, CYAN); }
        snprintf(s, sizeof s, "%.1f KM     %d:%02d     TOP SPEED %d KM/H", g->dist / 1000, (int)g->time / 60, (int)g->time % 60, (int)(g->top_speed * 3.6f));
        text(s, TOP_W / 2, 125, 1, CENTER, false, WHITE);
        earned_line(g, s, sizeof s);
        text(s, TOP_W / 2, 135, 1, CENTER, false, YELLOW);
        Goal goal[2];
        int goals = career_goals(g, goal, 2);
        if (garage_news(s, sizeof s)) text(s, TOP_W / 2, 144, 1, CENTER, false, PINK);
        else if (goals > 0) goal_line(&goal[0], TOP_W / 2, 144, TOP_W - 12); /* what is nearest comes first */
        if (g->state_time > 1) button(TOP_W / 2 - 100, 163, 200, 23, K_START " DRIVE AGAIN", YELLOW, INK); /* always there, never blinking */
        int wrenches = g->won + g->milestones;
        rect(0, 190, TOP_W, g->can_repair ? 46 : 16, INK, 180);
        if (wrenches) snprintf(s, sizeof s, "+%d WRENCH%s THIS RUN!", wrenches, wrenches > 1 ? "ES" : "");
        else snprintf(s, sizeof s, "%.70s", goals > 1 ? goal[1].text : "");
        if (daily.reached) {
            Challenge c = daily_challenge(daily.day);
            char won[96];
            snprintf(won, sizeof won, "%s", s);
            snprintf(s, sizeof s, "CHALLENGE DONE: +%d %s", c.wrenches ? c.wrenches : c.coins, c.wrenches ? "WRENCH" : "COINS");
            if (wrenches) { text(s, TOP_W / 2 - 10, 194, 1, RIGHT, false, YELLOW); text(won, TOP_W / 2 + 10, 194, 1, LEFT, false, POWER_RGB[PW_WRENCH]); }
            else text(s, TOP_W / 2, 194, 1, CENTER, false, YELLOW);
        } else text(s, TOP_W / 2, 194, 1, CENTER, false, wrenches ? POWER_RGB[PW_WRENCH] : CYAN);
        if (g->can_repair) {
            const char *key = label[0] == 'E' ? "R" : K_Y;
            if (garage.wrenches > 0) snprintf(s, sizeof s, "%s REPAIR (%d WRENCH%s LEFT)", key, garage.wrenches, garage.wrenches > 1 ? "ES" : "");
            else snprintf(s, sizeof s, g->buy_sure ? "%s SURE? PAY %d COINS" : "%s REPAIR FOR %d COINS", key, garage_crash_price(g));
            int w = text_w(s, 2), x = (TOP_W - w - 34) / 2;
            wrench_icon(x, 207, 2, POWER_RGB[PW_WRENCH]);
            text(s, x + 34, 214, 2, LEFT, false, WHITE);
        }
    }
}
/* over the picture of view_build_low: change the car, its colour and its livery, or go to the garage */
#define HOME_FOOT (GB_HOME_PAINT_Y - 6) /* from this row down the panel hides the picture */
static void build_home(void) {
    static const Rgb OFF = { 82, 66, 120 }, FOOT = { 36, 28, 58 };
    static const char *const WHAT[4] = { "LIVERY", "GARAGE", "HINATA", "DRIVE" };
    const char *const KEY[4] = { K_Y, K_X, "", K_START };
    const Car *c = &CARS[garage.car];
    char s[64];
    rect(0, 0, BOT_W, 26, INK, 170);
    snprintf(s, sizeof s, "%s %s", c->brand, c->model);
    text(s, BOT_W / 2, 8, 2, CENTER, true, YELLOW);
    for (int k = 0; k < 2; k++) {
        int x = k ? BOT_W - GB_ARROW_W + 6 : 0;
        rounded(k ? x : x - 8, GB_HOME_ARROW_Y, GB_ARROW_W + 2, GB_ARROW_H, 8, INK, 130);
        text(k ? ">" : "<", x + (GB_ARROW_W - 6) / 2, GB_HOME_ARROW_Y + 18, 3, CENTER, false, CYAN);
    }
    rect(0, HOME_FOOT, BOT_W, BOT_H - HOME_FOOT, FOOT, 255);
    bool team = livery_is_team(garage.livery[garage.car]);
    if (team) glyphs("TEAM COLOURS", (BOT_W - text_w("TEAM COLOURS", 2)) / 2, GB_HOME_PAINT_Y + 3, 2, false, CYAN);
    for (int k = 0; k < PAINT_SHOWN && !team; k++) {
        int x = GB_PAINT_X + k * GB_PAINT_STEP;
        if (PAINT_LIST[k] == garage.paint[garage.car]) rect(x - 2, GB_HOME_PAINT_Y - 2, GB_PAINT_SIZE + 4, GB_PAINT_SIZE + 4, WHITE, 255);
        rect(x, GB_HOME_PAINT_Y, GB_PAINT_SIZE, GB_PAINT_SIZE, INK, 255);
        rect(x + 1, GB_HOME_PAINT_Y + 1, GB_PAINT_SIZE - 2, GB_PAINT_SIZE - 2, PAINTS[PAINT_LIST[k]].c, 255);
    }
    for (int k = 0; k < 4; k++) {
        int x = k * 80 + 1;
        Rgb col = k == 3 ? YELLOW : k == 0 && garage.livery[garage.car] ? PINK : k ? CYAN : OFF, ink = k || garage.livery[garage.car] ? INK : WHITE;
        button(x, GB_HOME_Y, GB_HOME_W, GB_HOME_H, "", col, ink);
        glyphs(KEY[k], x + (GB_HOME_W - text_w(KEY[k], 1)) / 2, GB_HOME_Y + 4, 1, false, ink);
        int w = 0; /* the button above, the word below */
        for (const char *p = WHAT[k]; *p; p++) w += UI_GLYPH[UF_KEY][*p - 33].adv;
        letters(WHAT[k], x + (GB_HOME_W - w) / 2, GB_HOME_Y + (k == 2 ? 21 : 27), UF_KEY, ink);
    }
    rounded(MB_OPTIONS_X - 8, MB_OPTIONS_Y, MB_OPTIONS_W + 8, MB_OPTIONS_H, 8, INK, 170);
    glyphs(K_B " OPTIONS", MB_OPTIONS_X + 6, MB_OPTIONS_Y + 6, 1, false, CYAN);
    rounded(MB_STAMPS_X, MB_OPTIONS_Y, MB_STAMPS_W, MB_OPTIONS_H, 8, INK, 170);
    snprintf(s, sizeof s, "STAMPS %d/%d", stamps_count(), PL_COUNT);
    glyphs(s, MB_STAMPS_X + (MB_STAMPS_W - text_w(s, 1)) / 2, MB_OPTIONS_Y + 6, 1, false, stamps_full() ? POWER_RGB[PW_SAVED] : YELLOW);
    if (daily.day) build_daily_band();
    rounded(BOT_W - MB_MISSIONS_W, MB_OPTIONS_Y, MB_MISSIONS_W + 8, MB_OPTIONS_H, 8, INK, 170);
    glyphs("MISSIONS >", BOT_W - 8 - text_w("MISSIONS >", 1), MB_OPTIONS_Y + 6, 1, false, YELLOW);
    if (view_debug[0]) text(view_debug, 10, 60, 1, LEFT, false, YELLOW);
}
/* the pause, the options and the credits, see menu.h */
static void menu_row(int k, const char *s, bool on, Rgb c, Rgb ink) {
    int y = MB_ROW_Y + k * MB_ROW_STEP;
    if (on) rounded(MB_ROW_X - 3, y - 3, MB_ROW_W + 6, MB_ROW_H + 6, 9, WHITE, 255);
    button(MB_ROW_X, y, MB_ROW_W, MB_ROW_H, s, c, ink);
}
static void build_totals(const Game *g, int y) { /* score, coins and best score of the dashboard and of the pause */
    static const char *const WHAT[3] = { "SCORE", "COINS", "BEST" };
    static const int AT[3] = { 12, 136, 216 };
    const Rgb c[3] = { CYAN, YELLOW, PINK };
    const int v[3] = { g->score, g->coins, g->best };
    for (int k = 0; k < 3; k++) {
        char s[16];
        icon_shadow(k == 0 ? UI_FLAG12 : k == 1 ? UI_COIN14 : UI_CUP12, AT[k], y + (k != 1), c[k]);
        text(WHAT[k], AT[k] + 17, y + 4, 1, LEFT, false, c[k]);
        snprintf(s, sizeof s, "%d", v[k]); text(s, AT[k], y + 18, 2, LEFT, false, WHITE);
    }
}
static void build_menu(const Game *g, MenuPage page, const char *label) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 }, RULE = { 82, 66, 120 };
    static const char *const TITLE[] = { "", "PAUSED", "OPTIONS", "CREDITS", "DAILY CHALLENGE", "MISSIONS", "STAMP BOOK" };
    char s[48];
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    rect(0, 0, BOT_W, 26, HEAD, 255); rect(0, 26, BOT_W, 2, PINK, 255);
    text(TITLE[page], 10, 6, 2, LEFT, true, WHITE);
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    if (page == MP_PAUSE) {
        static const char *const WHAT[PR_COUNT] = { "RESUME", "RESTART", "OPTIONS", "QUIT TO MENU" };
        text(label[0] == 'E' ? "P: RESUME" : K_START " RESUME", BOT_W - 8, 9, 1, RIGHT, false, CYAN);
        for (int k = 0; k < PR_COUNT; k++) {
            bool on = k == menu.row, sure = on && menu.sure;
            menu_row(k, sure ? k == PR_RESTART ? "SURE? RESTART" : "SURE? QUIT" : WHAT[k], on, sure ? PINK : on ? YELLOW : OFF, on ? INK : WHITE);
        }
        if (menu.sure) glyphs("YOUR COINS AND YOUR SCORE ARE KEPT", (BOT_W - text_w("YOUR COINS AND YOUR SCORE ARE KEPT", 1)) / 2, 185, 1, false, YELLOW);
        else rect(10, 189, 300, 2, RULE, 255);
        build_totals(g, 196);
        return;
    }
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (page == MP_DAILY || page == MP_MISSIONS || page == MP_STAMPS) {
        const char *const other = page == MP_DAILY ? "MISSIONS >" : page == MP_MISSIONS ? "STAMPS >" : daily.day ? "TODAY >" : "MISSIONS >";
        rounded(MB_TAB_X + 4, 3, BOT_W - MB_TAB_X - 10, 20, 5, CYAN, 255); glyphs(other, (MB_TAB_X + 4 + BOT_W - 6 - text_w(other, 1)) / 2, 9, 1, false, INK);
        if (page == MP_DAILY) build_daily_page(); else if (page == MP_MISSIONS) build_missions_page(); else build_stamps_page();
        button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, K_START " DRIVE", YELLOW, INK);
        return;
    }
    if (page == MP_OPTIONS) {
        static const char *const WHAT[VOL_COUNT] = { "RADIO", "EFFECTS", "HINATA" };
        for (int k = 0; k < VOL_COUNT; k++) {
            int y = MB_ROW_Y + k * MB_ROW_STEP;
            bool on = k == menu.row;
            if (on) rounded(6, y - 2, BOT_W - 12, MB_ROW_H + 4, 8, HEAD, 255);
            text(WHAT[k], 16, y + 9, 2, LEFT, false, on ? YELLOW : WHITE);
            for (int i = 0; i < VOL_MAX; i++) {
                int h = 12 + i * 4, x = MB_LEVEL_X + i * MB_LEVEL_STEP;
                rounded(x, y + MB_ROW_H - 2 - h, MB_LEVEL_W, h, 4, INK, 255);
                rounded(x + 1, y + MB_ROW_H - 1 - h, MB_LEVEL_W - 2, h - 2, 3, i >= garage.volume[k] ? OFF : on ? YELLOW : CYAN, 255);
            }
        }
        menu_row(OR_CREDITS, "CREDITS", menu.row == OR_CREDITS, menu.row == OR_CREDITS ? YELLOW : OFF, menu.row == OR_CREDITS ? INK : WHITE);
        glyphs("< > VOLUME", GB_BACK_X + GB_BACK_W + 20, GB_BUTTON_Y + 13, 1, false, CYAN);
        return;
    }
    /* the full list with the licences is CREDITS.md. Few letters per page: MAX_RECT */
    static const char *const LINES[CREDIT_PAGES][12] = {
        { "+A GAME BY ANKI", "", "+VOICES: VOICEVOX", "HINATA: SAYO", "MIKA: SHIKOKU METAN", "RYO, SHO: AOYAMA RYUSEI", "KEN: KURONO TAKEHIRO", "REIKO: MEIMEI HIMARI", "HARU: KASUKABE TSUMUGI" },
        { "+MUSIC, CC BY", "FREEVIBEVAULT", "JOHN BARTMANN", "KEVIN MACLEOD (INCOMPETECH.COM)", "KETSA, SYNCOPIKA, COSMAC", "SPRING SPRING, SNABISCH", "CONGUSBONGUS, AMIGA DELUXE", "OF FAR DIFFERENT NATURE" },
        { "+MUSIC, CC0 AND PUBLIC DOMAIN", "MINTODOG, FUPI, TRICKS & TRAPS", "ISAIAH658, CYNICMUSIC, GICHCO", "ZANE LITTLE, MUSOPEN", "KIMIKO ISHIZAKA, HYDROGENE", "SUPERRICHMIMI, CLEYTON KAUFFMAN", "+LETTERS: INTER (SIL OPEN FONT LICENSE)", "+LICENCES AND LINKS", "GITHUB.COM/ANKIRUM-HUB/CRAZY-RUNNER" } };
    int at = menu.row % CREDIT_PAGES;
    for (int k = 0; k < 12 && LINES[at][k]; k++) {
        const char *t = LINES[at][k];
        bool head = t[0] == '+';
        glyphs(t + head, 20, 40 + k * 17, 1, false, head ? PINK : WHITE);
    }
    snprintf(s, sizeof s, "%d/%d", at + 1, CREDIT_PAGES); text(s, BOT_W - 10, 6, 2, RIGHT, false, CYAN);
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, "NEXT >", CYAN, INK);
}
CONSOLE static void build_bottom(const Game *g, const char *label) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 }, RULE = { 82, 66, 120 }, BLUE = { 40, 90, 240 };
    char s[64];
    panel = out->bottom; panel_n = &out->n_bottom;
    MenuPage page = menu_page(g);
    if (page) { build_menu(g, page, label); return; }
    if (g->state == ST_TITLE) { build_home(); return; }
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    rect(0, 0, BOT_W, 26, HEAD, 255);
    rect(0, 26, BOT_W, 2, PINK, 255);
    snprintf(s, sizeof s, "%s %s", CARS[g->car].brand, CARS[g->car].model);
    text(s, 10, 9, 1, LEFT, false, WHITE);
    if (g->state != ST_DEAD || g->can_repair) text(g->state == ST_DEAD ? K_START " DRIVE AGAIN" : K_START " PAUSE", BOT_W - 8, 9, 1, RIGHT, false, CYAN);
    if (view_radio.station[0]) {
        snprintf(s, sizeof s, K_L " %s " K_R, view_radio.station);
        glyphs(s, 8, view_words ? 33 : 35, 1, false, YELLOW);
        if (view_words) out->words_low = words(10, 43, 160); /* clear of the bars that rise on the right */
        else text(view_radio.line, 10, 47, 1, LEFT, false, WHITE);
    }
    float kmh = g->state == ST_PAUSE ? 0 : game_velocity(g) * 3.6f;
    int lit = (int)(kmh / 300 * 24); /* full at 300 km/h; only the number goes on */
    for (int k = 0; k < 24; k++) { /* rev bar */
        int h = 16 + k * 2;
        Rgb c = k >= lit ? OFF : k < 14 ? CYAN : k < 20 ? YELLOW : RED;
        rounded(16 + k * 12, 100 - h, 9, h, 3, c, 255);
        if (k < lit) rect(18 + k * 12, 103 - h, 2, h - 6, WHITE, 120); /* a shine along the side */
    }
    if (g->state == ST_DEAD && g->state_time > 0.7f) /* the car stands still: the missions instead of its speed */
        for (int i = 0; i < MISSIONS; i++) { mission_line(&career.m[i], true, 12, 111 + i * 20, 212); daily_bar(12, 121 + i * 20, 212, 7, mission_part(&career.m[i], true), CYAN); }
    else {
        snprintf(s, sizeof s, "%3d", (int)kmh);
        text(s, 196, 112, 7, RIGHT, true, WHITE);
        text("KM/H", 208, 147, 2, LEFT, true, CYAN);
    }
    build_cat(g, 268, 128);
    word_tiles(BOT_W - 85, 108, 1, g->won || g->word_done ? LETTERS_LEN : g->letters, false); /* the word, and the wrenches in stock */
    wrench_icon(BOT_W - 85, 126, 1, POWER_RGB[PW_WRENCH]);
    snprintf(s, sizeof s, "X%d", garage.wrenches + g->won - g->banked_won); text(s, BOT_W - 68, 130, 1, LEFT, false, WHITE);
    if (g->charm) charm_icon(g->charm, g->cat > 0 ? BOT_W - 64 : BOT_W - 26, g->cat > 0 ? 146 : 124); /* the lucky charm on board */
    if (g->state == ST_DEAD && g->can_repair && g->state_time > 0.7f) {
        bool buy = garage.wrenches <= 0;
        if (!buy) snprintf(s, sizeof s, "%s REPAIR: %d LEFT", label[0] == 'E' ? "R" : K_Y, garage.wrenches);
        else snprintf(s, sizeof s, g->buy_sure ? "%s YES, PAY %d" : "%s REPAIR: %d COINS", label[0] == 'E' ? "R" : K_Y, garage_crash_price(g));
        button(GB_FIX_X, GB_FIX_Y, GB_FIX_W, GB_FIX_H, s, buy ? g->buy_sure ? PINK : YELLOW : POWER_RGB[PW_WRENCH], INK);
        if (buy) { snprintf(s, sizeof s, "YOU HAVE %d COINS", garage.coins); text(s, BOT_W / 2, GB_FIX_Y + GB_FIX_H + 3, 1, CENTER, false, YELLOW); }
    } else if (g->state == ST_DEAD && g->state_time > 1) button(GB_FIX_X, GB_FIX_Y, GB_FIX_W, GB_FIX_H, K_START " DRIVE AGAIN", YELLOW, INK); /* a touch anywhere does it */
    rect(10, 172, 300, 2, RULE, 255);
    build_totals(g, 180);
    if (g->state == ST_PLAY && g->police <= 0) { /* the challenge of the day and the missions in turn */
        int turn = career_turn(g);
        if (turn < 0) build_daily_line(); else mission_line(&career.m[turn], true, 12, 223, BOT_W - 24);
    }
    if (view_debug[0]) text(view_debug, 12, 160, 1, LEFT, false, YELLOW);
    if (g->police > 0) {
        bool odd = (int)(g->state_time * LAMP_RATE) & 1;
        rect(odd ? 0 : 160, 224, 160, 16, odd ? RED : BLUE, 255);
    }
    if (g->state == ST_DEAD && g->state_time > 1) {
        button(MB_MENU_X, GB_OPEN_Y, MB_MENU_W, GB_OPEN_H, K_B " MENU", CYAN, INK);
        button(GB_OPEN_X, GB_OPEN_Y, GB_OPEN_W, GB_OPEN_H, label[0] == 'E' ? "G GARAGE" : K_X " GARAGE", YELLOW, INK);
    }
}

/* ---- garage ----------------------------------------------------------------------------------- */
/* The car turns in the workshop, which grows with the collection (garage_level). It stands on a road of its own, straight and
 * flat, always the same. GARAGE_CAM: distance of the camera for a car of ordinary length, height. */
static const float GARAGE_CAM[2] = { 5.4f, 1.55f }, GARAGE_CAR_X = -0.9f;
static Game stage;
static void open_stage(void) {
    if (stage.dist > 0) return;
    game_start(&stage, 11, false);
    for (int i = 0; i < ROAD_RING; i++) stage.road.seg[i] = (Seg){ 0, 0 };
    int k = 40;
    while (is_park(k * 6) || is_park(k * 6 + 22)) k++;
    stage.dist = (float)k * LAMP_GAP - 5; /* a street lamp 5 m ahead */
}
/* t: since this car is shown; clock: for Hinata */
static void build_garage(float t, float clock) {
    static const float GIRL_AT[2] = { -2.6f, 1.40f }; /* closer than the car, so that her face can be read */
    static const Rgb SHADE = { 12, 10, 28 }, TAIL = { 255, 44, 40 }, RING = { 90, 190, 255 };
    int id = garage.shown;
    const CarLook *k = &CAR_LOOK[id];
    float hop = expf(-5 * t);
    float yaw = 3.1415927f - 0.65f + 0.45f * t, squash = 0.22f * hop * cosf(15 * t); /* arrives with a bounce, seen from the front */
    Pose p = { yaw, 0, 0, 1 + 0.5f * squash, 1 - squash, 1 + 0.3f * squash };
    layer = L_BEAM;
    lay(-3.1f, 3.1f, GARAGE_CAR_X - 3.1f, GARAGE_CAR_X + 3.1f, 0.035f, UV(POOL), RING, 90, 2);
    /* the shadow turns with the car */
    float c = cosf(yaw), s = sinf(yaw), q[4][3];
    const float W = k->hw + 0.2f, L = k->hl + 0.2f;
    for (int i = 0; i < 4; i++) {
        float x = i == 0 || i == 3 ? -W : W, z = i < 2 ? -L : L;
        q[i][0] = GARAGE_CAR_X + c * x + s * z; q[i][1] = 0.05f; q[i][2] = -s * x + c * z;
    }
    layer = L_SHADOW;
    pic(q[0], q[1], q[2], q[3], UV(SHADOW), SHADE, SHADE, 215);
    bool secret = garage_mystery(id);
    int first = out->n_item;
    if (!secret) neon(id, 0, GARAGE_CAR_X, 0.052f, yaw, clock, 0);
    Item *car = add_car(id, 0, GARAGE_CAR_X, garage_level() >= 5 ? 0.036f : 0, p, -0.28f, 0);
    for (int i = first; i < out->n_item && secret; i++) { /* the body is dark by its vertices, the wheels by their light */
        for (int j = 0; j < 3; j++) out->item[i].light[j] = out->item[i].mesh >= M_WHEEL ? 0.03f : 1;
        if (out->item[i].mesh == M_CAR + id) out->item[i].mesh = M_SECRET + id - CAR_T86;
    }
    if (secret) { /* light from behind, so that the shape stands out */
        const float e[3] = { GARAGE_CAR_X, 0.85f, 2.6f }, f[3] = { GARAGE_CAR_X, 1.0f, 2.6f };
        glow(e, 3.6f, RING, 170); glow(f, 2.0f, (Rgb){ 255, 150, 220 }, 120);
    }
    if (id == CAR_COP && car && !secret) for (int i = 0; i < 2; i++) { /* its lamps turn */
        float e[3], a = clock * 7 + (float)i * 1.6f, f = 0.5f + 0.5f * sinf(a);
        on_model(&car->m, i ? 0.38f : -0.38f, 1.36f, -0.41f, e);
        glow(e, 0.22f + 0.34f * f, TAIL, (int)(70 + 150 * f));
    }
    if (id == CAR_CAPY && car && !secret) for (int i = 0; i < 5; i++) { /* steam of the bath */
        float u = fmodf(clock * 0.35f + (float)i * 0.2f, 1), r = 0.10f + 0.20f * u, e[3];
        on_model(&car->m, 0.22f * sinf((float)i * 2.4f + clock * 0.6f), 1.85f + 0.55f * u, -0.45f + 0.22f * cosf((float)i * 1.9f), e);
        layer = L_SMOKE;
        sprite(e, r, r * 0.8f, (float)i, UV(PUFF), (Rgb){ 236, 236, 250 }, (int)(120 * sinf(3.1416f * u)));
    }
    if (car && !secret && cosf(yaw) > 0) for (int i = 0; i < 4; i++) { /* tail lamps, when they face the camera */
        float e[3];
        on_model(&car->m, k->lx[i & 1] * (i < 2 ? -1.0f : 1.0f), k->ly, k->lz - 0.08f, e);
        glow(e, 0.30f, TAIL, (int)(150 * cosf(yaw)));
    }
    if (garage.tuning) return; /* she leaves the light to the car */
    shadow(GIRL_AT[0], GIRL_AT[1], 0.012f, 0.12f, 0.10f, SHADE);
    add_girl(GIRL_AT[0], GIRL_AT[1], 0, 3.1415927f + 0.30f, clock); /* the driver, facing the camera */
}
/* The wardrobe: Hinata alone under the lamp. She faces the camera, then turns round once to show the back. */
static void build_wardrobe(const Game *g) {
    static const Rgb SHADE = { 12, 10, 28 }, RING = { 255, 150, 200 };
    float t = g->state_time - garage.shown_at, k = (fmodf(t, 9) - 4) / 4; /* 4 s still, 4 s turning, 1 s still */
    k = k < 0 ? 0 : k > 1 ? 1 : k * k * (3 - 2 * k);
    const float back = garage.tried == OUT_CAPYBARA ? 0.75f : 0; /* further away: her mandarin stays clear of the title */
    layer = L_BEAM;
    lay(back - 1.1f, back + 1.1f, -1.1f, 1.1f, 0.012f, UV(POOL), RING, 100, 2); /* flat on the road: the 3DS draws it over her shoes otherwise */
    shadow(back, 0, 0.008f, 0.05f, 0.02f, SHADE);
    const int first = out->n_item;
    add_girl(back, 0, 0, 3.1415927f + 0.22f + 6.2831853f * k, g->state_time);
    if (!garage_hidden(garage.tried)) return;
    for (int i = first; i < out->n_item; i++) { out->item[i].outline = 0; for (int j = 0; j < 3; j++) out->item[i].light[j] = 0; }
    const float e[3] = { 0, 1.0f, back + 0.9f }, f[3] = { 0, 1.15f, back + 0.9f }; /* light from behind, so that the shape stands out */
    glow(e, 1.9f, (Rgb){ 90, 190, 255 }, 170); glow(f, 1.1f, RING, 120);
}
/* The workshop behind the car on the title screen. Few, large surfaces: the console draws it on top of the road of the
 * demo, which costs almost all it can do (see tests/gpu_cost.c, CR_TITLE). */
static void slab(float x0, float y0, float x1, float y1, float z, Rgb foot, Rgb top) {
    const float a[3] = { x0, y0, z }, b[3] = { x1, y0, z }, c[3] = { x1, y1, z }, d[3] = { x0, y1, z };
    quad2(a, b, c, d, foot, top);
}
static void poster(float x0, float y0, float x1, float y1, float z, Uv t, Rgb k) {
    const float a[3] = { x0, y0, z }, b[3] = { x1, y0, z }, c[3] = { x1, y1, z }, d[3] = { x0, y1, z };
    pic(a, b, c, d, t, k, k, 255);
}
static void build_workshop(void) {
    static const Rgb FLOOR0 = { 104, 98, 128 }, FLOOR1 = { 60, 54, 88 }, WALL0 = { 92, 82, 128 }, WALL1 = { 56, 48, 94 }, BASE0 = { 40, 58, 92 }, BASE1 = { 52, 76, 112 },
                     DARK = { 24, 20, 44 }, TUBE = { 226, 244, 255 }, CEIL = { 26, 22, 50 }, RED0 = { 150, 30, 48 }, RED1 = { 214, 52, 66 }, STEEL = { 170, 172, 196 },
                     W = { 235, 232, 245 }, MARK = { 226, 178, 52 }, BLUE = { 150, 200, 255 };
    const float X = 5.0f, Z = 3.4f, H = 3.7f, N = -5.8f; /* half width, back wall, ceiling, near end */
    layer = L_WORLD;
    const float f[4][3] = { { -X, 0, N }, { X, 0, N }, { X, 0, Z }, { -X, 0, Z } }, c[4][3] = { { -X, H, N }, { X, H, N }, { X, H, Z }, { -X, H, Z } };
    quad2(f[0], f[1], f[2], f[3], FLOOR0, FLOOR1);
    quad2(c[0], c[1], c[2], c[3], CEIL, CEIL);
    slab(-X, 0, X, 1.0f, Z, BASE0, BASE1);
    slab(-X, 1.0f, X, 1.08f, Z, W, W);
    slab(-X, 1.08f, X, H, Z, WALL0, WALL1);
    for (int k = -1; k < 2; k += 2) { /* side walls */
        const float x = X * (float)k, a[3] = { x, 0, N }, b[3] = { x, 0, Z }, d[3] = { x, 1.0f, N }, e[3] = { x, 1.0f, Z }, g[3] = { x, H, N }, h[3] = { x, H, Z };
        quad2(a, b, e, d, BASE0, BASE0); quad2(d, e, h, g, WALL1, WALL1);
    }
    poster(-2.9f, 0.02f, 1.3f, 2.75f, Z - 0.05f, UV(BOXROOF), (Rgb){ 176, 172, 214 }); /* the roller door behind the car */
    slab(-3.1f, 2.75f, 1.5f, 3.0f, Z - 0.06f, DARK, DARK);
    poster(1.9f, 1.55f, 3.9f, 2.55f, Z - 0.04f, UV(AD_B), W);
    poster(-4.75f, 1.5f, -3.35f, 2.2f, Z - 0.04f, UV(AD_A), W);
    /* tool cabinet with its drawers, boxes, spare wheels */
    slab(2.0f, 0.08f, 3.3f, 1.25f, Z - 0.5f, RED0, RED1);
    for (int k = 0; k < 4; k++) slab(2.12f, 0.30f + 0.25f * (float)k, 3.18f, 0.35f + 0.25f * (float)k, Z - 0.52f, STEEL, STEEL);
    slab(1.95f, 1.25f, 3.35f, 1.31f, Z - 0.52f, DARK, STEEL);
    poster(3.6f, 0, 4.4f, 0.8f, Z - 0.6f, UV(CRATE), W); poster(3.75f, 0.8f, 4.45f, 1.5f, Z - 0.6f, UV(CRATE), W);
    /* yellow lines round the place of the car */
    for (int k = 0; k < 2; k++) {
        const float x = k ? 1.0f : -3.0f, a[3] = { x, 0.012f, -3.4f }, b[3] = { x + 0.10f, 0.012f, -3.4f }, d[3] = { x + 0.10f, 0.012f, 2.6f }, e[3] = { x, 0.012f, 2.6f };
        quad(a, b, d, e, MARK);
    }
    for (int k = 0; k < 2; k++) { /* neon tubes */
        const float x = k ? 1.0f : -3.2f, a[3] = { x, H - 0.1f, 0.4f }, b[3] = { x + 1.9f, H - 0.1f, 0.4f }, d[3] = { x + 1.9f, H - 0.1f, 0.7f }, e[3] = { x, H - 0.1f, 0.7f };
        quad(a, b, d, e, TUBE);
        const float g[3] = { x + 0.95f, H - 0.15f, 0.5f };
        layer = L_GLOW; sprite(g, 1.6f, 0.5f, 0, UV(GLOW), BLUE, 120); layer = L_WORLD;
    }
}
/* The capsule machine beside Hinata. t: since the capsule was opened, -1 = none. The knob turns, a capsule rolls out, jumps
 * in front of the machine and opens. */
#define GACHA_X -0.62f
static void build_gacha(float t, float clock) {
    static const Rgb SHADE = { 12, 10, 28 }, RING = { 255, 206, 120 }, SHINE = { 255, 226, 150 };
    const float turn = t < 0 || t > 0.9f ? 0 : t / 0.9f, shake = turn > 0 ? sinf(t * 46) * 0.012f * (1 - turn) : 0;
    layer = L_BEAM;
    lay(-1.1f, 1.1f, GACHA_X - 0.7f, 0.58f + 0.7f, 0.012f, UV(POOL), RING, 100, 2);
    shadow(0, GACHA_X, 0.008f, 0.22f, 0.14f, SHADE);
    shadow(0.05f, 0.58f, 0.008f, 0.05f, 0.02f, SHADE);
    add(M_GACHA, 0, GACHA_X + shake, 0, (Pose){ 0.16f, 0, shake * 2, 1, 1, 1 });
    add(M_GACHA_KNOB, -0.255f, GACHA_X - 0.04f + shake, 0.49f, (Pose){ 0.16f, 0, 6.2831853f * turn * turn * (3 - 2 * turn), 1, 1, 1 });
    add_girl(0.05f, 0.58f, 0, 3.1415927f + 0.25f, clock);
    if (t < 0.9f) return;
    float r = 0.075f, x = GACHA_X - 0.04f, y = 0.26f, z = -0.34f, open = 0, spin = 0;
    if (t < 1.25f) { float u = (t - 0.9f) / 0.35f; y = 0.26f + 0.05f * fabsf(cosf(u * 6)) * (1 - u); z = -0.26f - 0.08f * u; spin = u * 5; } /* out of the hatch */
    else { /* up, in front of the machine, and larger */
        float u = fminf(1, (t - 1.25f) / 0.6f), e = u * u * (3 - 2 * u);
        x += 0.10f * e; y = 0.26f + 0.72f * e + 0.16f * sinf(3.1416f * u); z = -0.34f - 0.46f * e; r = 0.075f + 0.115f * e; spin = 5 + 7.566f * e;
        if (t > 2.0f && t < CAPSULE_SHOW) spin += sinf(t * 60) * 0.10f; /* it trembles */
        open = t < CAPSULE_SHOW ? 0 : 1 - expf(-7 * (t - CAPSULE_SHOW));
        if (open > 0) y += 0.012f * sinf(clock * 2.4f);
    }
    Pose p = { 0, spin, 0, r, r, r }, q = p;
    p.roll = -0.35f * open; q.roll = 0.10f * open;
    add(M_CAPSULE_TOP, z, x - 0.10f * open, y + 0.21f * open, p);
    add(M_CAPSULE_FOOT, z, x, y - 0.13f * open, q);
    if (open <= 0) return;
    float e[3], s = t - CAPSULE_SHOW;
    Node n = sample(z + 0.25f); /* the light is behind the prize */
    at(&n, x, y + 0.05f, e);
    glow(e, 0.36f + 0.5f * expf(-5 * s), SHINE, 210);
    n = sample(z - 0.05f); at(&n, x, y + 0.03f, e); /* the stars are in front */
    layer = L_SMOKE;
    if (garage.prize < 0) sprite(e, 0.13f * open, 0.13f * open, clock * 0.8f, UV(STAR), YELLOW, 255); /* coins */
    else { /* the rim or the charm itself, in the order of garage_prize_name; a rim shows its outer side, a charm hangs from its cord */
        const bool rim = garage.prize < RIMS_COUNT - 1;
        const float k = (rim ? 0.60f : 0.62f) * open, sway = 0.35f * sinf(clock * 1.6f);
        Item *it = add(rim ? M_RIM + garage.prize : M_CHARM + garage.prize - (RIMS_COUNT - 1), z, x, y + (rim ? 0.06f : 0.06f + 0.31f * k),
                       (Pose){ (rim ? 1.5707963f : 0) + sway, 0, 0, k, k, k });
        if (it) { it->outline = 0.008f * VIEW_LINE; for (int c = 0; c < 3; c++) it->light[c] = fmaxf(it->light[c], 1); }
    }
    for (int k = 0; k < 14 && s < 1.6f; k++) { /* stars thrown all around */
        float a = (float)k * 0.449f, d = 0.75f * (1 - expf(-3 * s)) * (0.7f + 0.3f * (float)(k % 3)), f[3] = { e[0] + d * cosf(a), e[1] + d * sinf(a) * 0.8f - 0.18f * s * s, e[2] };
        float w = 0.05f * (1 - s / 1.6f);
        sprite(f, w, w, a + s * 5, UV(STAR), k % 3 == 0 ? PINK : k % 3 == 1 ? YELLOW : CYAN, 255);
    }
}
/* The furniture that came with the cars, the oldest first, and a key on the board for each car owned. */
static void build_decor(float clock, bool ink) { /* ink: with outlines */
    static const Mat34 HERE = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
    static const Rgb PINK_LIGHT = { 255, 90, 190 }, GOLD_LIGHT = { 255, 190, 60 }, HOOK = { 90, 74, 84 }, STEEL = { 226, 230, 244 };
    const int level = garage_level();
    for (int l = 2; l <= level; l++) {
        Item *it = place(M_DECOR + l - 2, &HERE, 0, 9);
        if (it) it->outline = ink ? 0.022f * VIEW_LINE : 0;
    }
    if (level >= 2) { /* two rows of keys, their tag in the colour of the car */
        layer = L_WORLD;
        int n = 0;
        const int row = (CAR_COUNT + 1) / 2;
        const float step = 1.46f / (float)row;
        for (int i = 0; i < CAR_COUNT; i++) {
            const int c = i; /* CarId: a key keeps its hook */
            const float x = -4.78f + step * ((float)(n % row) + 0.5f), y = n < row ? 2.16f : 1.80f, z = 3.26f;
            n++;
            slab(x - 0.012f, y - 0.02f, x + 0.012f, y + 0.02f, z, HOOK, HOOK);
            if (!garage_owns(c)) continue;
            const Rgb k = car_paint(c);
            slab(x - 0.010f, y - 0.22f, x + 0.010f, y - 0.13f, z, STEEL, STEEL);
            slab(x - 0.036f, y - 0.14f, x + 0.036f, y - 0.02f, z - 0.01f, shade(k, 0.8f), k);
        }
    }
    if (level >= 4) { const float p[3] = { -0.8f, 2.34f, 2.9f }; layer = L_GLOW; sprite(p, 2.3f, 0.75f, 0, UV(GLOW), PINK_LIGHT, 70 + (int)(14 * sinf(clock * 9) * sinf(clock * 2.3f))); }
    if (level >= 6) { /* the cat calls the next customer */
        Mat34 paw = hinge(&HERE, -2.86f + 0.30f, 1.10f, 2.26f, 0, 0.30f + 0.35f * sinf(clock * 3.2f));
        Item *it = place(M_PAW, &paw, 0, 9);
        if (it && !ink) it->outline = 0;
        const float p[3] = { -2.86f, 1.3f, 1.8f };
        glow(p, 1.3f, GOLD_LIGHT, 60);
    }
}
/* The mirror of the car with the charm that hangs from it, seen from the seats: the row CHARM of the page TUNING. */
#define MIRROR_Y 1.75f
static void build_mirror(float clock) {
    const int n = garage_part(PART_CHARM, garage.car);
    Mat34 m = { { { 1, 0, 0, 0 }, { 0, 1, 0, MIRROR_Y }, { 0, 0, 1, 0 } } };
    Item *it = place(M_MIRROR, &m, 0, 9);
    if (it) it->outline = 0.007f * VIEW_LINE;
    if (!n) return;
    const float hit = expf(-1.2f * (clock - garage.shown_at)); /* it swings when it is hung up, then hardly any more */
    m = hinge(&m, 0, 0.02f, 0, 0.30f * sinf(clock * 1.1f), 0);
    const float a = (0.05f + 0.30f * hit) * sinf(clock * 4.6f), c = cosf(a), s = sinf(a);
    Mat34 r = m;
    for (int k = 0; k < 3; k++) { r.m[k][0] = m.m[k][0] * c + m.m[k][1] * s; r.m[k][1] = m.m[k][1] * c - m.m[k][0] * s; }
    it = place(M_CHARM + n - 1, &r, 0, 9);
    if (it) it->outline = 0.007f * VIEW_LINE;
}
static bool mirror_page(void) { return garage.tuning && garage.row == PART_CHARM; }
static void album_camera(void);
static void garage_camera(void) {
    if (mirror_page()) {
        const float eye[3] = { 0, MIRROR_Y - 0.17f, -1.25f }, to[3] = { 0, MIRROR_Y - 0.15f, 0 };
        out->focus = 1.4f;
        look_at(eye, to);
        return;
    }
    if (garage.gacha) {
        const float eye[3] = { 0, 1.12f, -2.75f }, to[3] = { 0, 0.88f, 0 };
        out->focus = 2.3f;
        look_at(eye, to);
        return;
    }
    if (garage.tuning) { /* only the car, a little closer */
        const float eye[3] = { GARAGE_CAR_X, 1.60f, -4.9f - fmaxf(0, CAR_LOOK[garage.shown].hl - 2.2f) * 2.5f }, to[3] = { GARAGE_CAR_X, 0.55f, 0 };
        out->focus = 3.6f;
        look_at(eye, to);
        return;
    }
    if (garage.album) { album_camera(); return; }
    if (garage.wardrobe) {
        const float eye[3] = { 0, 1.15f, -2.6f }, to[3] = { 0, 0.93f, 0 }; /* a crown stays below the title */
        out->focus = 2.8f;
        look_at(eye, to);
        return;
    }
    out->focus = 3.6f; /* she stands close: the screen is moved nearer too, or the two eyes could not join her pictures */
    const float eye[3] = { 0.1f, GARAGE_CAM[1], -GARAGE_CAM[0] - fmaxf(0, CAR_LOOK[garage.shown].hl - 2.2f) * 2.5f } /* steps back for a long car */, to[3] = { 0.1f, 0.74f, 0 };
    look_at(eye, to);
}
static void prize_text(char *s, size_t n) { /* what the capsule held */
    if (garage.prize < 0) snprintf(s, n, "+%d COINS!", CAPSULE_COINS);
    else snprintf(s, n, "%s %s!", garage_prize_name(garage.prize), garage_prize_kind(garage.prize));
}
/* the top screen of the capsules, and of a car that is still a secret */
CONSOLE static void build_secret_top(const Game *g, bool secret) {
    char s[64];
    panel = out->top; panel_n = &out->n_top;
    rect(0, 0, TOP_W, 43, INK, 170);
    text(secret ? "MYSTERY CAR" : "CAPSULES", 8, 9, 3, LEFT, true, YELLOW);
    if (secret) garage_feat_text(CARS[garage.shown].win, s, sizeof s); else snprintf(s, sizeof s, "WON ON THE ROAD, NEVER THE SAME PRIZE TWICE");
    text(s, 8, 33, 1, LEFT, false, CYAN);
    snprintf(s, sizeof s, "%d", garage.coins);
    text(s, TOP_W - 8, 26, 2, RIGHT, true, YELLOW);
    coin_icon(TOP_W - 8 - text_w(s, 2) - 17, 26);
    rect(0, TOP_H - 17, TOP_W, 17, INK, 190);
    snprintf(s, sizeof s, secret ? "< > CAR          " K_X " HINATA          " K_B " BACK" : K_A " OPEN     " K_X " CARS     " K_B " BACK     " K_START " DRIVE");
    glyphs(s, (TOP_W - text_w(s, 1)) / 2, TOP_H - 12, 1, false, WHITE);
    build_radio_popup(50);
    bool open = !secret && garage_opening(g) >= CAPSULE_SHOW, locked = secret && garage_note(g) != NOTE_NONE;
    if (!open && !locked) return;
    if (open) prize_text(s, sizeof s); else snprintf(s, sizeof s, "NOT FOR SALE: WIN IT!");
    rect(0, 194, TOP_W, 28, INK, 200);
    text(s, TOP_W / 2, 201, 2, CENTER, open, open ? YELLOW : DEAR);
}
static void capsule_icon(int x, int y, int r, Rgb foot, Rgb top) { /* two halves; r: a radius of UI_CORNER */
    rounded(x - 1, y - 1, 2 * r + 2, 2 * r + 2, r + 1, INK, 255);
    rounded(x, y, 2 * r, 2 * r, r, top, 255);
    rounded(x, y + r - 1, 2 * r, r + 1, r, foot, 255);
    rect(x, y + r - 1, 2 * r, 2, INK, 255);
}
static const Rgb CAPSULE_RGB[4] = { { 255, 112, 160 }, { 90, 196, 240 }, { 255, 206, 70 }, { 140, 214, 130 } }, CAPSULE_LID = { 236, 248, 255 };
static void garage_growth(char *s, size_t n) { /* how far the workshop has come */
    const int l = garage_level();
    if (l < GARAGE_LEVELS) snprintf(s, n, "GARAGE LEVEL %d     CARS %d/%d", l, garage_cars(), GARAGE_AT[l]);
    else snprintf(s, n, "GARAGE LEVEL %d     COMPLETE", l);
}
CONSOLE static void build_garage_top(const Game *g) {
    char s[64];
    const Car *c = &CARS[garage.shown];
    const Outfit *w = garage.wardrobe ? &OUTFITS[garage.tried] : NULL;
    bool secret = !w && !garage.tools && garage_mystery(garage.shown);
    if (garage.gacha || secret) { build_secret_top(g, secret); return; }
    const int kind = garage.row, part = garage.trying[kind];
    const Part *tune = garage.tuning ? &PARTS[kind][part] : NULL;
    bool tools = garage.tools, mine = tune ? garage_has_part(kind, part) : tools ? false : w ? garage_has_outfit(garage.tried) : garage_owns(garage.shown);
    int price = tune ? tune->price : tools ? WRENCH_PRICE : w ? w->price : c->price;
    const bool hidden = w && garage_hidden(garage.tried);
    panel = out->top; panel_n = &out->n_top;
    rect(0, 0, TOP_W, 43, INK, 170);
    if (hidden) text("?", TOP_W / 2 - 1, 96, 3, CENTER, true, YELLOW); /* on the dark shape */
    if (tune) snprintf(s, sizeof s, "%s%s", tune->name, !part || kind == PART_NEON ? kind == PART_NEON && part ? " NEON" : kind == PART_RIMS ? " RIMS" : kind == PART_WING ? " LOOK" : "" : kind == PART_RIMS ? " RIMS" : kind == PART_CHARM ? " CHARM" : "");
    else if (w || tools) snprintf(s, sizeof s, "%s", tools ? "REPAIR WRENCH" : hidden ? "???" : w->name);
    else snprintf(s, sizeof s, "%s %s", c->brand, c->model);
    bool wide = text_w(s, 3) > 280; /* a long name would run into the coins */
    text(s, 8, wide ? 12 : 9, wide ? 2 : 3, LEFT, true, YELLOW);
    if (hidden) snprintf(s, sizeof s, "COLLECT ALL %d CARDS   %d/%d", OUTFITS_SOLD, garage_cards(), OUTFITS_SOLD);
    else if (!mine) snprintf(s, sizeof s, "PRICE %d COINS", price);
    else if (tune) snprintf(s, sizeof s, kind == PART_CHARM ? part == garage.charm ? "ON YOUR MIRROR" : "IN YOUR GARAGE" : part == garage.fit[garage.car][kind] ? "ON THIS CAR" : "IN YOUR GARAGE");
    else if (w) snprintf(s, sizeof s, garage.tried == garage.outfit ? "HINATA WEARS IT" : "IN HER WARDROBE");
    else snprintf(s, sizeof s, garage.shown == garage.car ? "YOUR CAR" : "IN YOUR GARAGE");
    text(s, 8, 33, 1, LEFT, false, mine ? CYAN : garage.coins >= price ? WHITE : DEAR);
    if (!mine && garage.coins < price) padlock(12 + text_w(s, 1), 31, DEAR);
    snprintf(s, sizeof s, "%d", garage.coins);
    text(s, TOP_W - 8, 26, 2, RIGHT, true, YELLOW);
    coin_icon(TOP_W - 8 - text_w(s, 2) - 17, 26);
    rect(0, TOP_H - 17, TOP_W, 17, INK, 190);
    snprintf(s, sizeof s, "%s", tune ? "< > CHOOSE    UP DOWN ROW    " K_A " FIT    " K_X " CAPSULES    " K_START " DRIVE" : tools ? K_A " BUY     " K_X " TUNING     " K_B " BACK     " K_START " DRIVE" : hidden ? "< > OUTFIT    " K_Y " ALBUM    " K_X " TOOLS    " K_START " DRIVE" : w ? "< > OUTFIT    " K_A " WEAR    " K_Y " ALBUM    " K_X " TOOLS    " K_START " DRIVE" : garage.compare ? "< > CAR          " K_B " BACK          " K_START " DRIVE" : livery_is_team(garage.livery[garage.shown]) ? "< > CAR    " K_Y " LIVERY    " K_X " HINATA    " K_START " DRIVE" : "< > CAR    UP DOWN COLOUR    " K_Y " LIVERY    " K_X " HINATA    " K_START " DRIVE");
    glyphs(s, (TOP_W - text_w(s, 1)) / 2, TOP_H - 12, 1, false, WHITE);
    if (tune) { if (tune->what[0]) { rect(0, 43, TOP_W, 17, INK, 170); glyphs(tune->what, (TOP_W - text_w(tune->what, 1)) / 2, 48, 1, false, CYAN); } }
    else if (!w && !tools && !garage.compare) { garage_growth(s, sizeof s); glyphs(s, 128, 33, 1, false, (Rgb){ 190, 180, 224 }); }
    build_radio_popup(64);
    GarageNote n = garage_note(g);
    if (n == NOTE_NONE) return;
    snprintf(s, sizeof s, n == NOTE_POOR ? "%d MORE COINS NEEDED" : n == NOTE_SURE ? "BUY IT FOR %d COINS?" : n == NOTE_BOUGHT ? w ? garage_all_clothes() ? "SECRET CARD AND OUTFIT WON!" : "NEW CARD IN THE ALBUM!" : garage.grew ? "YOUR GARAGE HAS GROWN!" : "IT IS YOURS!" : "BUY IT FIRST",
             n == NOTE_POOR ? price - garage.coins : price);
    rect(0, 196, TOP_W, 26, INK, 190);
    text(s, TOP_W / 2, 202, 2, CENTER, false, n == NOTE_BOUGHT ? CYAN : n == NOTE_SURE ? YELLOW : DEAR);
}
static void garage_title(const char *what, const char *other, int at, int of) { /* the title bar of both garage pages */
    static const Rgb HEAD = { 58, 42, 92 };
    char s[16];
    rect(0, 0, BOT_W, 26, HEAD, 255);
    rect(0, 26, BOT_W, 2, PINK, 255);
    text(what, 10, 6, 2, LEFT, true, WHITE);
    button(GB_SWAP_X, 2, GB_SWAP_W, GB_SWAP_H - 4, other, CYAN, INK);
    if (!of) return;
    snprintf(s, sizeof s, "%d/%d", at, of);
    text(s, BOT_W - 10, 6, 2, RIGHT, false, CYAN);
}
CONSOLE static void build_tools_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, OFF = { 62, 52, 88 }, EDGE_OFF = { 150, 140, 184 };
    char s[64];
    bool sure = garage_note(g) == NOTE_SURE, full = garage.wrenches >= WRENCH_MAX, dim = full || garage.coins < WRENCH_PRICE;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("TOOLS", K_X " TUNING", 0, 0);
    icon(UI_WRENCH80, 17, 41, INK); icon(UI_WRENCH80, 14, 38, (Rgb){ 206, 212, 232 });
    text("YOU HAVE", 116, 42, 2, LEFT, false, WHITE);
    snprintf(s, sizeof s, "%d", garage.wrenches); text(s, 226, 36, 4, LEFT, true, YELLOW);
    glyphs("AFTER A CRASH, A WRENCH REPAIRS", 116, 82, 1, false, CYAN); /* small texts without shadow: MAX_RECT */
    glyphs("YOUR CAR AND THE RUN GOES ON.", 116, 95, 1, false, CYAN);
    for (int k = 0; k < LETTERS_LEN; k++) { /* what the road has given so far */
        const char one[2] = { LETTERS[k], 0 };
        bool have = g->word_done || k < garage.letters;
        rounded(44 + k * 40, 130, 32, 28, 6, have ? INK : EDGE_OFF, 255); rounded(46 + k * 40, 132, 28, 24, 4, have ? YELLOW : PANEL, 255);
        glyphs(one, 44 + k * 40 + (33 - text_w(one, 3)) / 2, 134, 3, false, have ? INK : EDGE_OFF);
    }
    const char *const FIND = g->word_done ? "TODAY'S WORD IS DONE, MORE LETTERS TOMORROW" : "ONE FREE A DAY: FIND THE LETTERS ON THE ROAD";
    glyphs(FIND, (BOT_W - text_w(FIND, 1)) / 2, 165, 1, false, WHITE);
    int next = garage_next_milestone(), from = 0; /* the way to the one that all the runs together give */
    for (int k = 0; garage_milestone(k) < next; k++) from = garage_milestone(k);
    snprintf(s, sizeof s, "ANOTHER ONE IN %d POINTS", next - garage.total);
    glyphs(s, (BOT_W - text_w(s, 1)) / 2, 179, 1, false, WHITE);
    rounded(44, 190, 232, 7, 3, INK, 255); rounded(45, 191, 2 + (int)(228.0f * (float)(garage.total - from) / (float)(next - from)), 5, 2, CYAN, 255);
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    snprintf(s, sizeof s, full ? "BOX IS FULL" : sure ? K_A " YES, BUY IT" : K_A " BUY %d", WRENCH_PRICE);
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, dim ? OFF : sure ? PINK : YELLOW, dim ? WHITE : INK);
}
CONSOLE static void build_gacha_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, OFF = { 62, 52, 88 };
    char s[64];
    float t = garage_opening(g);
    int price = garage_capsule_price(), all = garage_prize_count(), have = garage_prizes_owned();
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("CAPSULES", K_X " CARS", 0, 0);
    capsule_icon(24, 38, 14, CAPSULE_RGB[0], CAPSULE_LID);
    text("TO OPEN", 66, 45, 2, LEFT, false, WHITE);
    snprintf(s, sizeof s, "%d", garage.capsules); text(s, 160, 39, 4, LEFT, true, garage.capsules ? YELLOW : LESS);
    snprintf(s, sizeof s, "NEXT CAPSULE: %d MORE COINS ON THE ROAD", price - garage.capsule_coins);
    glyphs(s, (BOT_W - text_w(s, 1)) / 2, 82, 1, false, WHITE); /* small texts without shadow: MAX_RECT */
    rounded(24, 95, 272, 9, 4, INK, 255); rounded(25, 96, 4 + (int)(266.0f * (float)garage.capsule_coins / (float)price), 7, 3, YELLOW, 255);
    snprintf(s, sizeof s, "PRIZES %d/%d", have, all); text(s, BOT_W / 2, 114, 2, CENTER, false, CYAN);
    for (int i = 0; i < all && i < 14; i++) { /* the prize being revealed shows only once the capsule is open */
        const int row = (all + 1) / 2, x = BOT_W / 2 - row * 21 + i % row * 42 + 11 + (i >= row && all % 2 ? 21 : 0), y = 134 + i / row * 27;
        bool mine = garage_prize_owned(i) && !(t >= 0 && t < CAPSULE_SHOW && i == garage.prize);
        if (t >= CAPSULE_SHOW && i == garage.prize) rounded(x - 4, y - 4, 28, 28, 14, YELLOW, 255);
        capsule_icon(x, y, 10, mine ? CAPSULE_RGB[i % 4] : OFF, mine ? CAPSULE_LID : LESS);
        if (!mine) glyphs("?", x + 7, y + 1, 1, false, INK);
    }
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, garage.capsules ? K_A " OPEN ONE" : "DRIVE TO WIN ONE", garage.capsules ? YELLOW : OFF, garage.capsules ? INK : WHITE);
}
static void part_mark(int kind, int n, int x, int y) { /* what cannot be told by its name: the colour of a neon, the cloth of a charm */
    if (!n) return;
    if (kind == PART_CHARM) charm_icon(n, x, y - 2);
    if (kind != PART_NEON) return;
    if (n != NEON_RAINBOW) { rounded(x, y, 14, 14, 5, INK, 255); rounded(x + 1, y + 1, 12, 12, 4, PARTS[kind][n].c, 255); return; }
    for (int k = 0; k < 4; k++) rect(x + 1 + k * 3, y + 1, 3, 12, PARTS[PART_NEON][k + 1].c, 255);
}
static int part_state(int kind, int n) { /* 0 to buy, 1 owned, 2 fitted */
    return n == (kind == PART_CHARM ? garage.charm : garage.fit[garage.car][kind]) ? 2 : garage_has_part(kind, n);
}
CONSOLE static void build_tuning_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 };
    char s[64];
    const bool sure = garage_note(g) == NOTE_SURE;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("TUNING", K_X " CAPSULES", 0, 0);
    for (int k = 0; k < PART_KINDS; k++) {
        const int n = garage.trying[k], y = GB_PART_Y + k * GB_PART_STEP, x = GB_PART_X + GB_PART_NAME, w = GB_PART_W - GB_PART_NAME, state = part_state(k, n);
        const bool on = k == garage.row;
        rounded(GB_PART_X, y, GB_PART_W, GB_PART_H, 6, on ? WHITE : INK, 255); rounded(GB_PART_X + 2, y + 2, GB_PART_W - 4, GB_PART_H - 4, 4, on ? HEAD : OFF, 255);
        glyphs(PART_KIND_NAME[k], GB_PART_X + 9, y + 10, 2, false, on ? YELLOW : WHITE);
        glyphs("<", x + 4, y + 10, 2, false, CYAN); glyphs(">", x + w - 17, y + 10, 2, false, CYAN);
        glyphs(PARTS[k][n].name, x + 24, y + 7, 1, false, WHITE);
        if (state) snprintf(s, sizeof s, state == 2 ? "FITTED" : "YOURS"); else snprintf(s, sizeof s, "%d COINS", PARTS[k][n].price);
        glyphs(s, x + 24, y + 18, 1, false, state ? CYAN : garage.coins >= PARTS[k][n].price ? YELLOW : DEAR);
        part_mark(k, n, x + w - 40, y + 9);
    }
    const int k = garage.row, n = garage.trying[k], state = part_state(k, n);
    const char *const FOR = k == PART_CHARM ? "HANGS FROM THE MIRROR OF ALL YOUR CARS" : "BOUGHT ONCE, FITS ALL YOUR CARS";
    glyphs(FOR, (BOT_W - text_w(FOR, 1)) / 2, 180, 1, false, WHITE);
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (!state && !sure) snprintf(s, sizeof s, K_A " BUY %d", PARTS[k][n].price);
    else snprintf(s, sizeof s, !state ? K_A " YES, BUY IT" : state == 2 ? "FITTED" : K_A " FIT IT");
    const bool dim = state ? state == 2 : garage.coins < PARTS[k][n].price;
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, dim ? OFF : sure ? PINK : YELLOW, dim ? WHITE : INK);
}
CONSOLE static void build_wardrobe_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 };
    char s[64];
    int o = garage.tried;
    bool mine = garage_has_outfit(o), sure = garage_note(g) == NOTE_SURE, rich = garage.coins >= OUTFITS[o].price;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("HINATA", K_X " TOOLS", o + 1, OUTFIT_COUNT);
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        int x = GB_WEAR_X + i % 2 * GB_WEAR_STEP_X, y = GB_WEAR_Y + i / 2 * GB_WEAR_STEP_Y;
        const int w = GB_WEAR_WIDTH(i);
        bool have = garage_has_outfit(i);
        rounded(x, y, w, GB_WEAR_H, 6, i == o ? WHITE : INK, 255);
        rounded(x + 2, y + 2, w - 4, GB_WEAR_H - 4, 4, i == garage.outfit ? OFF : HEAD, 255);
        if (garage_hidden(i)) { /* the mystery outfit: only the way to win it */
            snprintf(s, sizeof s, "COLLECT ALL %d CARDS", OUTFITS_SOLD);
            glyphs("?", x + 10, y + 6, 2, false, YELLOW);
            glyphs(s, x + 30, y + 10, 1, false, WHITE);
            snprintf(s, sizeof s, "%d/%d", garage_cards(), OUTFITS_SOLD);
            glyphs(s, x + w - 10 - text_w(s, 1), y + 10, 1, false, CYAN);
            continue;
        }
        glyphs(OUTFITS[i].name, x + 8, y + 4, 1, false, WHITE); /* no shadow: it would double the number of rectangles */
        if (have) snprintf(s, sizeof s, i == garage.outfit ? "WEARING IT" : "YOURS");
        else snprintf(s, sizeof s, "%d COINS", OUTFITS[i].price);
        glyphs(s, x + 8, y + 15, 1, false, have ? CYAN : garage.coins >= OUTFITS[i].price ? YELLOW : DEAR);
        if (!have && garage.coins < OUTFITS[i].price) padlock(x + GB_WEAR_W - 18, y + 11, DEAR);
    }
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (garage_hidden(o)) snprintf(s, sizeof s, "%d/%d CARDS", garage_cards(), OUTFITS_SOLD);
    else if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", OUTFITS[o].price);
    else snprintf(s, sizeof s, !mine ? K_A " YES, BUY" : o == garage.outfit ? "WEARING IT" : K_A " WEAR IT");
    bool dim = garage_hidden(o) || (mine ? o == garage.outfit : !rich);
    button(GB_ALBUM_X, GB_BUTTON_Y, GB_ALBUM_W, GB_BUTTON_H, garage.card_new ? K_Y " NEW!" : K_Y " ALBUM", garage.card_new ? POWER_RGB[PW_SAVED] : CYAN, INK);
    button(GB_WEAR_OK_X, GB_BUTTON_Y, GB_WEAR_OK_W, GB_BUTTON_H, s, dim ? OFF : sure ? PINK : YELLOW, dim ? WHITE : INK);
}
/* the comparison: the qualities of a car in figures, 100 = the first car */
static int quality(int car, int k) { return (int)lroundf((k == 0 ? car_turn(car) : k == 1 ? car_score(car) : car_coins(car)) * 100); }
static int quality_bars(int car, int k) { return k == 0 ? CARS[car].turn : k == 1 ? CARS[car].score : CARS[car].coins; }
static void text_fit(const char *s, int x, int y, int w, int k, bool slant, Rgb c) { /* in the middle of w, smaller if it is too long */
    while (k > 1 && width(s, k, slant) > w) k--;
    text(s, x + w / 2, k == 1 ? y + 3 : y, k, CENTER, slant, c);
}
CONSOLE static void build_compare_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 };
    static const char *const WHAT[3] = { "TURN", "SCORE", "COINS" };
    char s[64];
    const int id[2] = { garage.shown, garage.car };
    const Car *c = &CARS[id[0]], *own = &CARS[id[1]];
    bool mine = garage_owns(id[0]), sure = garage_note(g) == NOTE_SURE;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    rect(0, 0, BOT_W, 26, HEAD, 255); rect(0, 26, BOT_W, 2, PINK, 255);
    text("COMPARE", 10, 6, 2, LEFT, true, WHITE);
    snprintf(s, sizeof s, "%d/%d", car_place(id[0]) + 1, CAR_COUNT); text(s, BOT_W - 10, 6, 2, RIGHT, false, CYAN);
    rounded(GB_CARD_X, GB_CARD_Y, GB_CARD_W, GB_CARD_H, 7, YELLOW, 255); rounded(GB_CARD_X + 2, GB_CARD_Y + 2, GB_CARD_W - 4, GB_CARD_H - 4, 5, HEAD, 255);
    text("<", 16, 48, 3, CENTER, false, CYAN); text(">", 145, 48, 3, CENTER, false, CYAN);
    text_fit(c->brand, 27, 37, 108, 1, false, CYAN);
    text_fit(c->model, 27, 57, 108, 3, true, WHITE);
    rounded(163, GB_CARD_Y, GB_CARD_W, GB_CARD_H, 7, INK, 255);
    rounded(204, 35, 72, 13, 4, CYAN, 255); glyphs("YOUR CAR", 240 - text_w("YOUR CAR", 1) / 2, 38, 1, false, INK);
    text_fit(own->brand, 167, 48, 145, 1, false, CYAN);
    text_fit(own->model, 167, 62, 145, 2, true, WHITE);
    for (int k = 0; k < 3; k++) {
        const int y = 90 + k * 35, v[2] = { quality(id[0], k), quality(id[1], k) };
        const Rgb col = k == 2 ? YELLOW : k ? PINK : CYAN;
        for (int i = 0; i < 2; i++) {
            int x = i ? 199 : 4;
            bool best = v[i] > v[!i];
            rounded(x, y, 117, 31, 5, best ? col : INK, 255);
            if (best) rounded(x + 2, y + 2, 113, 27, 4, HEAD, 255);
            for (int b = 0; b < 5; b++) rounded(x + 7 + b * 11, y + 9, 9, 13, 3, b < quality_bars(id[i], k) ? col : OFF, 255);
            snprintf(s, sizeof s, "%d%%", v[i]);
            text(s, x + 112, y + 9, 2, RIGHT, false, v[i] < v[!i] ? LESS : WHITE);
        }
        text(WHAT[k], 160, y + 9, 2, CENTER, false, k == 2 ? YELLOW : WHITE);
    }
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", c->price);
    else snprintf(s, sizeof s, mine ? K_A " SELECT" : K_A " YES, BUY IT");
    bool dim = !mine && garage.coins < c->price;
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, dim ? OFF : sure ? PINK : YELLOW, dim ? WHITE : INK);
}
CONSOLE static void build_garage_bottom(const Game *g) {
    static const Rgb PANEL = { 36, 28, 58 }, HEAD = { 58, 42, 92 }, OFF = { 62, 52, 88 };
    static const char *const WHAT[3] = { "TURN", "SCORE", "COINS" };
    char s[64];
    int id = garage.shown;
    const Car *c = &CARS[id];
    const int level[3] = { c->turn, c->score, c->coins };
    const float gain[3] = { car_turn(id), car_score(id), car_coins(id) };
    bool mine = garage_owns(id), sure = garage_note(g) == NOTE_SURE;
    panel = out->bottom; panel_n = &out->n_bottom;
    rect(0, 0, BOT_W, BOT_H, PANEL, 255);
    garage_title("GARAGE", K_X " HINATA", car_place(id) + 1, CAR_COUNT);
    rounded(2, GB_ARROW_Y, GB_ARROW_W - 4, GB_ARROW_H, 8, HEAD, 255); rounded(BOT_W - GB_ARROW_W + 2, GB_ARROW_Y, GB_ARROW_W - 4, GB_ARROW_H, 8, HEAD, 255);
    text("<", GB_ARROW_W / 2, GB_ARROW_Y + 18, 3, CENTER, false, CYAN); text(">", BOT_W - GB_ARROW_W / 2, GB_ARROW_Y + 18, 3, CENTER, false, CYAN);
    if (garage_mystery(id)) { /* the feat, and how far it is */
        int need, done = garage_feat(c->win, &need);
        text("CHALLENGE", BOT_W / 2, 36, 2, CENTER, false, CYAN);
        text("? ? ?", BOT_W / 2, 58, 3, CENTER, true, WHITE);
        rounded(14, 100, 292, 88, 8, HEAD, 255);
        text("HOW TO WIN IT", BOT_W / 2, 108, 1, CENTER, false, CYAN);
        garage_feat_text(c->win, s, sizeof s); text(s, BOT_W / 2, 124, text_w(s, 2) > 280 ? 1 : 2, CENTER, false, YELLOW);
        rounded(34, 148, 252, 11, 5, INK, 255);
        if (done) rounded(35, 149, 8 + 242 * done / need, 9, 4, PINK, 255);
        snprintf(s, sizeof s, "%d/%d", done, need); text(s, BOT_W / 2, 166, 2, CENTER, false, WHITE);
        if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
        button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
        button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, "NOT FOR SALE", OFF, WHITE);
        return;
    }
    text(c->brand, BOT_W / 2, 36, 2, CENTER, false, CYAN);
    bool wide = text_w(c->model, 3) > BOT_W - 2 * GB_ARROW_W - 10;
    text(c->model, BOT_W / 2, wide ? 62 : 58, wide ? 2 : 3, CENTER, true, WHITE);
    for (int k = 0; k < 3; k++) {
        int y = 85 + k * 15;
        letters(WHAT[k], 80, y + 12, UF_KEY, k == 2 ? YELLOW : WHITE);
        for (int i = 0; i < 5; i++) rounded(150 + i * 20, y, 17, 13, 3, i < level[k] ? (k == 2 ? YELLOW : k ? PINK : CYAN) : OFF, 255);
        snprintf(s, sizeof s, "%+d%%", (int)lroundf((gain[k] - 1) * 100));
        if (level[k] != 3) glyphs(s, 253, y + 3, 1, false, k == 2 ? YELLOW : k ? PINK : CYAN); /* what the bars are worth */
    }
    if (id != garage.car) { /* its key is written out: K_START holds another word */
        const int mid = GB_CMP_X + GB_CMP_W / 2, w = text_w("SELECT", 1) + 10;
        rounded(GB_CMP_X, GB_CMP_Y, GB_CMP_W, GB_CMP_H, 6, INK, 255); rounded(GB_CMP_X + 1, GB_CMP_Y + 1, GB_CMP_W - 2, GB_CMP_H - 3, 5, CYAN, 255);
        rounded(mid - w / 2, GB_CMP_Y + 3, w, 13, 6, INK, 255); rounded(mid - w / 2 + 1, GB_CMP_Y + 4, w - 2, 11, 5, (Rgb){ 236, 234, 244 }, 255);
        glyphs("SELECT", mid - w / 2 + 5, GB_CMP_Y + 6, 1, false, INK);
        glyphs("COMPARE", mid - text_w("COMPARE", 1) / 2, GB_CMP_Y + 20, 1, false, INK);
    }
    bool team = livery_is_team(garage.livery[id]); /* its colours cannot be changed */
    if (team) glyphs("TEAM COLOURS", (BOT_W - text_w("TEAM COLOURS", 2)) / 2, GB_PAINT_Y - 2, 2, false, CYAN);
    else text(PAINTS[garage.paint[id]].name, BOT_W / 2, 132, 1, CENTER, false, WHITE);
    for (int k = 0; k < PAINT_SHOWN && !team; k++) {
        int x = GB_PAINT_X + k * GB_PAINT_STEP;
        if (PAINT_LIST[k] == garage.paint[id]) rect(x - 2, GB_PAINT_Y - 2, GB_PAINT_SIZE + 4, GB_PAINT_SIZE + 4, WHITE, 255);
        rect(x, GB_PAINT_Y, GB_PAINT_SIZE, GB_PAINT_SIZE, INK, 255);
        rect(x + 1, GB_PAINT_Y + 1, GB_PAINT_SIZE - 2, GB_PAINT_SIZE - 2, PAINTS[PAINT_LIST[k]].c, 255);
    }
    const Livery *l = &LIVERIES[garage.livery[id]];
    snprintf(s, sizeof s, l->tag[0] ? K_Y " %s  %s" : K_Y " %s", l->name, l->tag);
    button(GB_LIVERY_X, GB_LIVERY_Y, GB_LIVERY_W, GB_LIVERY_H, s, garage.livery[id] ? PINK : OFF, garage.livery[id] ? INK : WHITE);
    if (view_debug[0]) text(view_debug, 50, 28, 1, LEFT, false, YELLOW);
    button(GB_BACK_X, GB_BUTTON_Y, GB_BACK_W, GB_BUTTON_H, K_B " BACK", OFF, WHITE);
    if (!mine && !sure) snprintf(s, sizeof s, K_A " BUY %d", c->price);
    else snprintf(s, sizeof s, !mine ? K_A " YES, BUY IT" : id == garage.car ? "SELECTED" : K_A " SELECT");
    bool dim = mine ? id == garage.car : garage.coins < c->price;
    button(GB_OK_X, GB_BUTTON_Y, GB_OK_W, GB_BUTTON_H, s, dim ? OFF : sure ? PINK : YELLOW, dim ? WHITE : INK);
}

/* what is in sight at this point of the road, and the colour of the air */
static void choose_place(const Game *g, bool stay) {
    now = (Stop){ PL_TOKYO, TM_NIGHT };
    now_leg = -1;
    pass_kind = PS_TUNNEL;
    tube_from = tube_to = 1e6f;
    if (!stay) {
        const Exit *e = &g->exit;
        float dist = g->dist - (float)(e->shift + (e->state == EX_ON ? e->len - e->skip : 0)) * SEG_LEN; /* along the highway; from the small road, as if it had always led where it will */
        int seg = (int)floorf(dist / SEG_LEN), leg = route_leg(e->state == EX_ON ? e->from - e->shift : seg);
        float end = (float)((leg + 1) * LEG_LEN) * SEG_LEN - dist;
        tube_to = end; tube_from = end - TUNNEL_LEN * SEG_LEN;
        now_leg = leg + (e->state != EX_ON && route_at(seg) >= LEG_LEN - 35); /* the exit still lies beyond what can be seen */
        now = travel_stop(g, now_leg);
        pass_kind = passage_of(g->route, leg);
    }
    static Biome b;
    b = now.place == PL_TOKYO && now.time == TM_NIGHT ? TOKYO_NIGHT : HOUR[now.time];
    out->clear = (Rgb){ 91, 63, 91 };
    if (now.place || now.time) {
        b.fog = out->clear = FOOT[now.place][now.time];
        b.park = mix(b.ground, (Rgb){ 90, 120, 100 }, 0.3f);
    }
    choose_mood(g, stay, &b);
    bio = &b;
    out->place = now.place;
    /* the air turns brown on the way in, and clears towards the exit */
    float in = fminf(1, fmaxf(0, (24 - tube_from) / 30)), end = fminf(1, fmaxf(0, (tube_to - 40) / 110));
    out->fog = mix(b.fog, PASS[pass_kind].fog, in * end);
    tube_light = PASS[pass_kind].light;
    mist = 0;
    if (open_air()) { /* it gathers over the last 170 m, and clears once the next place can come out of it */
        mist = fminf(1, fmaxf(0, (170 - tube_from) / 150)) * fminf(1, fmaxf(0, (tube_to - 20) / 180));
        mist = mist * mist * (3 - 2 * mist);
        out->fog = mix(b.fog, PASS[PS_MIST].fog, mist);
    }
    if (open_air() ? mist >= 1 : tube_from < 0 && tube_to > TUBE_SIGHT) out->clear = out->fog;
}

#ifdef CR_PC
#include "view_pc.h"
#else
#include "intro_view.h"
#endif

#include "album_view.h"
#include "record_view.h"
static void indoors(RenderList *rl) { /* the workshop: even light of the neon tubes, a flat road for the places of the car and of Hinata */
    static const Biome INDOORS = { .amb = { 0.98f, 0.98f, 1.06f } };
    bio = &INDOORS;
    rl->fog = TOKYO_NIGHT.fog; rl->clear = (Rgb){ 24, 20, 44 }; rl->fog_near = 45; rl->fog_far = 236;
    open_stage();
    drive_dist = 0;
    build_nodes(&stage);
}
void view_build(const Game *g, RenderList *rl, const char *start_label) {
#ifdef CR_PC
    if (pc_title(g, rl)) return;
#endif
    start_word = start_label;
    out = rl;
    rl->focus = FOCUS;
    memset(rl->n, 0, sizeof rl->n);
    rl->n_item = rl->n_top = rl->n_bottom = rl->n_small = 0;
    rl->card = rl->painted = false; rl->n_shot = 0; rl->deep = 1;
    rl->words_top.a = rl->words_low.a = 0;
    choose_place(g, g->state == ST_GARAGE);
    clock_now = g->state_time;
    const Biome *b = bio;
    rl->fog_near = now.time == TM_STORM ? 25 : 45; rl->fog_far = 236;
    mood_fog(g, rl);
    rl->fog_near += (28 - rl->fog_near) * mist; rl->fog_far -= 34 * mist;
    if (g->state == ST_GARAGE) {
        indoors(rl);
        garage_camera();
        if (garage.album) { build_album(g); if (garage.reveal) { build_reveal_top(g); build_reveal_bottom(); } else { build_album_top(g); build_album_bottom(); } return; }
        build_workshop();
        build_decor(g->state_time, true);
        if (garage.wardrobe) build_wardrobe(g); else if (mirror_page()) build_mirror(g->state_time); else if (garage.gacha) build_gacha(garage_opening(g), g->state_time); else build_garage(g->state_time - garage.shown_at, g->state_time);
#ifdef CR_PC
        pc_garage(g);
#else
        build_garage_top(g);
        if (garage.wardrobe) build_wardrobe_bottom(g); else if (garage.tuning) build_tuning_bottom(g); else if (garage.tools) build_tools_bottom(g); else if (garage.gacha) build_gacha_bottom(g); else if (garage.compare) build_compare_bottom(g); else build_garage_bottom(g);
#endif
        return;
    }
#ifndef CR_PC
    if (intro_shown(g)) { build_intro(); build_title(g, start_label); build_bottom(g, start_label); return; }
    if (record_shown(g)) { build_record(g); build_record_top(g, start_label); build_bottom(g, start_label); return; }
#endif
    drive_dist = g->dist;
    oncoming = g->dist * 1.55f;
    build_nodes(g);
    build_camera(g);
    if (open_air() ? mist < 1 : tube_from > 0 || tube_to < TUBE_SIGHT) { build_sky(g); build_mood_sky(g); }
    build_road(g, b);
    build_best(g);
    build_actors(g, b);
    fever_glow(g);
    build_effects(g);
    build_weather(g);
    if (now.place == PL_HOKKAIDO) aurora();
    build_mist_bank();
    build_petals(g);
    build_ash(g);
    build_mist(g);
    build_rush(g);
#ifdef CR_PC
    pc_hud(g);
#else
    if (g->state == ST_TITLE && intro.on) build_title(g, start_label); else build_top(g, start_label);
    build_bottom(g, start_label);
#endif
}

void view_build_low(const Game *g, RenderList *rl) {
    static float clock, since, last;
    static int car = -1;
    float d = g->state_time - last; /* the clock of the game starts again with every demo, this one does not */
    last = g->state_time;
    memset(rl->n, 0, sizeof rl->n);
    rl->n_item = rl->n_top = rl->n_bottom = rl->n_small = 0;
    rl->card = rl->painted = false; rl->n_shot = 0; rl->deep = 1;
    if (g->state != ST_TITLE || (menu_page(g) && !VIEW_ONE)) { car = -1; return; }
    if (d > 0 && d < 0.5f) clock += d;
    if (car != garage.car) { car = garage.car; since = clock; }
    out = rl;
    rl->focus = FOCUS;
    rl->hidden = BOT_H - HOME_FOOT;
    indoors(rl);
    static const float EYE[3] = { 0.15f, 1.55f, -6.4f }, TO[3] = { 0.15f, 0.35f, 0 };
    look_at(EYE, TO);
    build_workshop();
    build_decor(clock, VIEW_ONE); /* the console also draws the road of the demo then: no outlines on its small screen */
    garage.shown = garage.car;
    build_garage(clock - since, clock);
}

void view_model(RenderList *rl, int mesh, float angle, float height) {
    static Game g;
    out = rl;
    choose_place(&g, true);
    int page = view_page(view_mesh(mesh));
    rl->place = page >= TEX_PLACE ? page - TEX_PLACE : 0;
    memset(rl->n, 0, sizeof rl->n);
    rl->n_item = rl->n_top = rl->n_bottom = rl->n_small = 0;
    rl->card = rl->painted = false; rl->n_shot = 0; rl->deep = 1;
    rl->fog = rl->clear = (Rgb){ 120, 124, 150 }; rl->fog_near = 100; rl->fog_far = 236;
    game_start(&g, 1, false);
    build_nodes(&g);
    drive_dist = 0;
    const Mesh *m = view_mesh(mesh);
    float size = 0, a = angle * 0.0174533f;
    for (int i = 0; i < m->nv; i++) size = fmaxf(size, fmaxf(fabsf(m->v[i].z), fmaxf(fabsf(m->v[i].x), m->v[i].y * 0.6f)));
    float d = size * 1.4f + 1.1f, eye[3] = { -sinf(a) * d, height, -cosf(a) * d }, y = size * 0.28f;
    const float to[3] = { 0, y, 0 };
    look_at(eye, to);
    if (mesh == M_GIRL) { /* whole, with her head and arm; angles from 360 on: close to her face */
        rl->view.m[1][3] -= angle >= 360 ? 1.42f : 0.80f;
        if (angle >= 360) rl->view.m[2][3] -= 1.15f;
        add_girl(0, 0, 0, 0, 0.9f);
        for (int k = 0; k < rl->n_item; k++) rl->item[k].light[0] = rl->item[k].light[1] = rl->item[k].light[2] = 1;
        return;
    }
    if (mesh == M_GIRL_SEAT) {
        static const float O[3] = { 0, 0, 0 };
        Mat34 one = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
        add_driver(&one, O, 0, 0);
        for (int k = 0; k < rl->n_item; k++) rl->item[k].light[0] = rl->item[k].light[1] = rl->item[k].light[2] = 1;
        return;
    }
    Item *it = add(mesh, 0, 0, 0, PLAIN);
    if (it) it->light[0] = it->light[1] = it->light[2] = 1; /* true colours */
    if (it && is_car(mesh)) {
        const CarLook *c = &CAR_LOOK[mesh - M_CAR];
        Mat34 mm = it->m;
        Item *art = add_livery(mesh - M_CAR, &mm);
        if (art) art->light[0] = art->light[1] = art->light[2] = 1;
        for (int k = 0; k < 4; k++) add_wheel(mesh - M_CAR, &mm, (k & 1 ? 1.0f : -1.0f) * track(c, k & 2), c->wy, k & 2 ? c->zf : c->zr, k & 2 ? -0.28f : 0, 0);
    }
}
