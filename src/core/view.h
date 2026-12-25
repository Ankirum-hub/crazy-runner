/* Turns the game state into a flat list of things to draw. Platforms only draw the list.
 * Space: x right, y up, z forward, origin on the road under the player. */
#ifndef CR_VIEW_H
#define CR_VIEW_H
#include "game.h"
#include "audio.h"
#include "../gen/meshes.h"

typedef enum {
    M_HORIZON, M_POLICE, M_SEDAN0, M_SEDAN1, M_SEDAN2, M_TRUCK0, M_TRUCK1, M_TRUCK2, M_RAMP,
    M_PICKUP0, M_PICKUP1, M_PICKUP2, M_COIN, M_TOWER_A, M_TOWER_B, M_TOWER_C, M_LAMP, M_SIGN,
    M_SAKURA, M_COUNT
} MeshId;

const Mesh *view_mesh(int id);
void view_mesh_vertices(int id, Vtx *out); /* copy with the instance's paint applied */

typedef struct { int mesh; Mat34 m; } Item;
typedef struct { s16 x, y, w, h; u8 r, g, b, a; } Rect;

#define MAX_ITEM 320
#define MAX_RECT 2600
#define MAX_DYN 6000
#define NEAR_Z 0.6f
#define FAR_Z 1200.0f
#define FOV_Y 0.96f       /* radians */
#define TOP_W 400
#define TOP_H 240
#define BOT_W 320
#define BOT_H 240

typedef struct {
    Mat34 view;               /* world to camera, z forward */
    Rgb fog;
    float fog_near, fog_far;
    Vtx *dyn;                 /* MAX_DYN vertices, supplied by the platform; triangles, no culling */
    int n_sky, n_dyn;         /* [0, n_sky) without fog, [n_sky, n_dyn) with fog */
    Item item[MAX_ITEM];
    int n_item;
    Rect top[MAX_RECT], bottom[MAX_RECT];
    int n_top, n_bottom;
} RenderList;

extern char view_debug[64]; /* shown on the bottom screen when not empty */
extern RadioHud view_radio;   /* filled by the platform; nothing is shown while station is empty */

/* start_label: what to press, e.g. "START" on 3DS, "ENTER" on Windows */
void view_build(const Game *g, RenderList *rl, const char *start_label);
#endif
