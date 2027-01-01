/* Turns the game state into a flat list of things to draw. Platforms only draw the list.
 * Space: x right, y up, z forward, origin on the road under the player. */
#ifndef CR_VIEW_H
#define CR_VIEW_H
#include "game.h"
#include "garage.h"
#include "menu.h"
#include "daily.h"
#include "career.h"
#include "audio.h"
#include "places.h"
#include "../gen/meshes.h"

typedef enum {
    M_CAR, M_CAR_LAST = M_CAR + CAR_COUNT - 1, /* M_CAR + CarId: the player's cars, each with its own paint */
    M_WHEEL,  M_WHEEL_LAST = M_WHEEL + CAR_COUNT - 1, /* M_WHEEL + CarId */
    M_POLICE, M_SEDAN0, M_SEDAN_LAST = M_SEDAN0 + 6, M_TRUCK0, M_TRUCK1, M_TRUCK2, M_RAMP,
    M_PICKUP, M_POUET0, M_POUET1, M_POUET2, M_ESTATE0, M_ESTATE1, M_BOSO0, M_BOSO1, M_DEKO, M_CARGO, M_COACH, M_TANKER, M_RESCUE, M_SWEET, M_CRATE, M_LAND0, M_LAND1, M_LAND2, M_ITASHA0, M_ITASHA1,
    M_BIKE0, M_BIKE1, M_BIKE_CHIEF, M_BOSS_A, M_BOSS_B, M_BOSS_CAB, M_BOSS_RAMP, M_BOSS_STEP, M_BOSS_DECK, M_LANTERN, /* the meetings of shows.h */
    M_TAXI, M_FARM0, M_FARM1, M_LOGS, M_LOG,
    M_RIM, M_RIM_LAST = M_RIM + RIMS_COUNT - 2, M_WING, M_WING_LAST = M_WING + WING_COUNT - 2, /* number 1 and up of PARTS */
    M_CHARM, M_CHARM_LAST = M_CHARM + CHARM_COUNT - 2, M_MIRROR, M_DECOR, M_DECOR_LAST = M_DECOR + GARAGE_LEVELS - 2, M_PAW, /* furniture of garage levels 2 and up */
    M_COIN, M_TOWER_A, M_TOWER_B, M_TOWER_C, M_TOWER_D, M_TOWER_E, M_TOWER_F,
    M_LAMP, M_SIGN, M_SIGN2, M_OVERPASS, M_EXIT_SIGN, M_EXIT_GORE,
    M_REST_SIGN, M_REST_GORE, M_REST_VEND, M_REST_SHOP, M_REST_COFFEE, M_REST_RAMEN, M_REST_FUEL, M_REST_CAT, M_REST_PAW, /* rest areas, see rest_view.h */
    M_SAKURA,
    M_GIRL, M_GIRL_HEAD, M_GIRL_ARM, M_GIRL_LIDS, /* the driver standing: see add_girl in view.c */
    M_GIRL_SEAT, M_GIRL_SEAT_HEAD,               /* the driver at the wheel of an open car, very light */
    M_GIRL_OFFICE, M_GIRL_OFFICE_ARM, M_GIRL_OFFICE_SEAT, M_GIRL_RACER, M_GIRL_RACER_ARM, M_GIRL_RACER_SEAT,
    M_GIRL_MAID, M_GIRL_MAID_ARM, M_GIRL_MAID_SEAT, M_GIRL_MAID_HAT,
    M_GIRL_HAKAMA, M_GIRL_HAKAMA_ARM, M_GIRL_HAKAMA_SEAT, M_GIRL_HAKAMA_HAT, /* her other clothes: see GIRL_LOOK in view.c */
    M_GIRL_IDOL, M_GIRL_IDOL_ARM, M_GIRL_IDOL_SEAT, M_GIRL_IDOL_HAT,
    M_GIRL_DESIGNER, M_GIRL_DESIGNER_ARM, M_GIRL_DESIGNER_SEAT, M_GIRL_DESIGNER_HAT,
    M_GIRL_PRINCESS, M_GIRL_PRINCESS_ARM, M_GIRL_PRINCESS_SEAT, M_GIRL_PRINCESS_HAT,
    M_GIRL_KIMONO, M_GIRL_KIMONO_ARM, M_GIRL_KIMONO_SEAT, M_GIRL_KIMONO_HAT,
    M_GIRL_RABBIT, M_GIRL_RABBIT_ARM, M_GIRL_RABBIT_SEAT, M_GIRL_RABBIT_HAT,
    M_GIRL_CAPYBARA, M_GIRL_CAPYBARA_ARM, M_GIRL_CAPYBARA_SEAT, M_GIRL_CAPYBARA_HEAD, M_GIRL_CAPYBARA_SEAT_HEAD,
    M_SCENE, M_SCENE_LAST = M_SCENE + SRC_SCENE_LAST - SRC_SCENE_FIRST, /* the roadside outside Tokyo, in the order of SRC_SCENE_FIRST */
    M_WORKS0, M_WORKS1, M_TRENCH, M_PIPE, M_WORKS_SIGN, M_WORKS_MAN, M_WORKS_ARM, /* road works */
    M_GACHA, M_GACHA_KNOB, M_CAPSULE_TOP, M_CAPSULE_FOOT, /* the capsule machine of the garage */
    M_SECRET, M_SECRET_LAST = M_SECRET + CAR_COUNT - 1 - CAR_T86, /* the challenge cars from CAR_T86 on, as dark shapes for the garage */
    M_TOLL, M_TOLL_OPEN, M_TOLL_FAST, M_TOLL_SHUT, M_TOLL_BAR, M_RIOT, M_CONE, M_POTATO, /* toll gate, road block, accidents */
    M_ART, M_ART_LAST = M_ART + CAR_COUNT - 1, /* M_ART + CarId: the livery over the bodywork, with the TEX_LIVERY picture */
    M_FAR,                    /* id + M_FAR: the simpler version drawn far away; the same mesh if there is none */
    M_COUNT = M_FAR * 2
} MeshId;
#define M_HORIZON M_CAR

extern float view_detail;     /* how far detailed models and outlines go: 1 on the console, more on a large screen */
const Mesh *view_mesh(int id);
void view_mesh_vertices(int id, Vtx *out); /* copy with the instance's paint applied */

/* The upper body of each player's car takes the colour PAINTS[garage.paint[car]]. After a change the platform copies the
 * vertices of M_CAR + car again. */

/* Before each view_build the platform compares view_livery with view_livery_loaded; if they differ it loads the picture
 * livery_<file> as TEX_LIVERY and sets view_livery_loaded. The car wears its livery only while the two agree. */
int view_livery(const Game *g); /* the one to show now, 0 = none */
extern int view_livery_loaded;
/* The same for the card of the album on the top screen: picture number n of CARD_FILES (gen/cards.h) from 1, 0 = none, as TEX_CARD
 * and TEX_FRONT. After them comes record_face.png, when the best score is beaten: TEX_CARD alone. */
int view_card(const Game *g);
extern int view_card_loaded;

typedef struct {
    int mesh;
    Mat34 m;
    float nx[3], ny[3];       /* model normal to screen right and up, for the shading picture */
    float light[3];           /* colour of the light where it stands */
    float outline;            /* line thickness in metres, 0 = none */
} Item;

/* Loose triangles, in drawing order. Items come between L_BEAM and L_SMOKE. */
typedef enum {
    L_SKY,                    /* sky picture, no fog */
    L_ROAD,                   /* road picture, fog */
    L_PLACE,                  /* picture of the place (RenderList.place) with cut-outs, fog; in the album the card */
    L_WORLD,                  /* atlas with cut-outs, fog */
    L_SHADOW,                 /* atlas, see-through */
    L_BEAM,                   /* atlas, added light on the ground */
    L_SMOKE,                  /* atlas, see-through */
    L_GLOW,                   /* atlas, added light */
    L_COUNT
} Layer;
/* TEX_PLACE + PlaceId: place_*.png, none for Tokyo; TEX_SKY + PlaceId: sky_*.png, four hours one below the other */
typedef enum { TEX_ATLAS, TEX_ROAD, TEX_MATCAP, TEX_CARS, TEX_CARS2, TEX_UI /* white letters and shapes, 1 texel = 1 pixel of the console */, TEX_LIVERY, TEX_CARD /* the card of the album: what is behind her */, TEX_FRONT /* herself and the frame */, TEX_SMALL /* cards.png, all the cards in small */,
    TEX_INTRO /* intro_fx.png */, TEX_INTRO_WIDE, TEX_INTRO_WIDE_TOP, TEX_INTRO_NEAR, TEX_INTRO_NEAR_TOP, /* see intro_view.h; the console only */ TEX_PLACE, TEX_SKY = TEX_PLACE + PL_COUNT, TEX_COUNT = TEX_SKY + PL_COUNT } TexId;
static inline int view_page(const Mesh *m) { return m->page == 0 ? TEX_ATLAS : m->page == 1 ? TEX_CARS : m->page == 2 ? TEX_CARS2 : TEX_PLACE + m->page - 2; }
typedef struct { s16 x, y, w, h, u0, v0, u1, v1; u8 r, g, b, a; } Rect; /* a piece of TEX_UI; u, v in the units of Vtx */

#define MAX_ITEM 320
#define MAX_SHOT 20
#define MAX_RECT 3400
#define MAX_DYN 17960
#define NEAR_Z 0.6f
#define FAR_Z 1200.0f
#define FOV_Y 0.96f       /* radians */
#define FOCUS 8.0f        /* metres to what lies in the plane of the screen in 3D */
#define TOP_W 400
#define TOP_H 240
#define BOT_W 320
#define BOT_H 240

typedef struct {
    Mat34 view;               /* world to camera, z forward */
    Rgb fog;
    Rgb clear;                /* colour of the empty screen: the foot of the sky picture */
    float fog_near, fog_far;
    int place;                /* PlaceId in sight: chooses TEX_SKY + place and TEX_PLACE + place */
    float focus;              /* FOCUS while driving, nearer when the camera stands close to something */
    int hidden;               /* rows at the foot of the picture that need not be drawn, the panel covers them */
    Vtx *dyn;                 /* MAX_DYN vertices, supplied by the platform; triangles, no culling */
    int n[L_COUNT];           /* vertices used in each layer, from LAYER_AT[layer] */
    Item item[MAX_ITEM];
    int n_item;
    Rect top[MAX_RECT], bottom[MAX_RECT];
    int n_top, n_bottom;
    bool card;                /* the album, the face of record_view.h: the layers are drawn in the order of CARD_ORDER */
    float deep;               /* how much the two eyes move apart, 1 = as on the road */
    Rect small[CARD_COUNT];   /* pieces of TEX_SMALL, over the bottom panel */
    int n_small;
    Rect words_top, words_low; /* the name of the song, a piece of the platform's own picture over each panel; a = 0: nowhere */
    bool painted;             /* the opening and the title: nothing else is drawn on the screen */
    struct Shot { int tex, from, n; bool add; } shot[MAX_SHOT]; /* pieces of dyn in front of the camera (no view matrix), drawn last, in this order, without depth */
    int n_shot;
} RenderList;

extern const int LAYER_AT[L_COUNT + 1];
/* The album: L_SKY is a sheet with a hole that is not seen, it only writes its depth, so that the planes of the card show through
 * its window and nowhere else; L_PLACE wears TEX_CARD, L_SMOKE wears TEX_FRONT. */
#define CARD_LAYERS 7
extern const u8 CARD_ORDER[CARD_LAYERS];
extern const s16 VIEW_WHITE[2]; /* a plain white spot of the atlas */
extern char view_debug[64]; /* shown on the bottom screen when not empty */
extern RadioHud view_radio;   /* filled by the platform; nothing is shown while station is empty */
/* A platform that can write view_radio.title does so before view_build, in white in the top left corner of a picture of WORDS_W x
 * WORDS_H, and gives its width here. 0: view_radio.line is shown instead. */
#define WORDS_W 1024
#define WORDS_H 16
extern int view_words;

/* start_label: what to press, e.g. "START" on 3DS, "ENTER" on Windows */
void view_build(const Game *g, RenderList *rl, const char *start_label);
void view_build_loading(RenderList *rl); /* the opening while the game loads: needs TEX_INTRO, the wide pictures and TEX_UI, and intro.load */
/* the 3D picture under the bottom panel, 320 x 240: the chosen car and Hinata while the title screen shows, otherwise nothing
 * (n_item 0). rl needs its own dyn. The platform draws it for one eye. */
void view_build_low(const Game *g, RenderList *rl);
#ifdef CR_PC
/* Windows: everything on one screen, drawn in RenderList.top on a canvas VIEW_H high and view_w wide; bottom stays empty.
 * The drawing is in view_pc.h. The platform sets view_w and view_keys before view_build. */
#define VIEW_H 360
#define RECT_UNIT 4 /* its rectangles count in quarters, so that letters stand evenly on a fine screen */
extern int view_w;
enum { PAD_NONE /* keyboard */, PAD_XBOX, PAD_NINTENDO, PAD_PLAYSTATION };
extern int view_keys;         /* whose buttons the texts show */
extern float view_shift;      /* how far the 3D picture moves sideways, 1 = half the screen: room for a panel */
extern bool view_quit;        /* the question before leaving the program */
extern Rect view_logo;        /* where the title picture goes, a = 0: nowhere */
#endif
/* one model alone, for checking its shape; angle in degrees, 0 = from behind */
void view_model(RenderList *rl, int mesh, float angle, float height);
#endif
