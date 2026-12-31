/* Windows only: what the pages of view_pc.h and the platform tell each other. */
#ifndef CR_VIEW_PC_API_H
#define CR_VIEW_PC_API_H
#include "types.h"

/* ---- the keyboard: what can be given another key. The rules are in src/platform/win32/keys.c ---- */
enum { PK_LEFT, PK_RIGHT, PK_JUMP, PK_FLAT, PK_PAUSE, PK_RADIO_PREV, PK_RADIO_NEXT, PK_GARAGE, PK_LIVERY, PK_REPAIR, PK_MORE /* title screen: the challenge of the day; garage: COMPARE */, PK_COUNT };
#define PK_SLOTS 3
extern char view_key[PK_COUNT][PK_SLOTS][8]; /* names of the keys, "" = none; the hints show the first one */

/* ---- the mouse: every page notes what can be clicked while it draws, in the units of its canvas ---- */
enum { Z_NONE, Z_CAP /* the button of the texts: K_A and so on */, Z_MENU /* MenuAction */, Z_GARAGE /* GarageAction */, Z_TAB /* page of the garage */,
       Z_ROW /* row of the options */, Z_KEY /* 10 * action + slot */, Z_PRESET, Z_REMOVE, Z_PAGE /* a page of the console: ask menu_touch */ };
typedef struct { s16 x, y, w, h; u8 kind; s16 value; } Zone;
#define MAX_ZONE 96
extern Zone view_zone[MAX_ZONE];
extern int view_n_zone;
extern float view_mouse_x, view_mouse_y; /* what lies under it is framed; x < 0: no mouse */
const Zone *view_zone_at(float x, float y); /* the last one drawn there, NULL = nothing */

/* ---- pages the console does not have ---- */
enum { OPT_CONTROLS = 10, OPT_RUMBLE, OPT_MUSIC, OPT_RES, OPT_GFX }; /* rows of the options besides those of menu.h, in menu.row */
#define OPT_ROWS 9
enum { RES_AUTO /* as the window */, RES_720, RES_1080, RES_1440, RES_2160, RES_COUNT };
enum { GFX_FAST, GFX_HIGH }; /* without or with the effects of effects.h */
extern const u8 OPT_ORDER[OPT_ROWS];               /* from top to bottom */
typedef enum { PN_NONE, PN_KEPT, PN_LAST, PN_FOLDER } PcNote;
typedef struct {
    bool controls;            /* the page CONTROLS lies over the options */
    int row, slot;            /* its cursor: a PK_ and one of its keys; row PK_COUNT: the two ready-made sets */
    bool wait;                /* the next key pressed takes this place */
    PcNote note;
    float note_left;          /* seconds */
    u8 resolution, graphics;  /* RES_, GFX_ */
    int scene_w, scene_h;     /* what the scene has now, set by the platform */
    bool rumble;              /* the pad shakes */
    char letters[5];          /* the keys where a QWERTY keyboard has W, A, S, D */
} PcMenu;
extern PcMenu pc_page;
#endif
