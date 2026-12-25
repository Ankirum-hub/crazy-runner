/* The player's cars and coins: rules of the garage screen, and the save file. Drawing is in view.c. */
#ifndef CR_GARAGE_H
#define CR_GARAGE_H
#include "game.h"
#include "outfits.h"

typedef enum { NOTE_NONE, NOTE_POOR, NOTE_SURE, NOTE_BOUGHT, NOTE_LOCKED } GarageNote;
typedef struct {
    int coins;                /* savings */
    u32 owned;                /* one bit per car */
    int car;                  /* the one that is driven */
    u8 paint[CAR_MAX];
    u8 livery[CAR_MAX];       /* 0 = plain paint; drawing on the bodywork, see LIVERIES */
    u32 clothes;              /* outfits owned, one bit each */
    int outfit;               /* the one Hinata wears */
    /* the garage screen */
    bool wardrobe;            /* her clothes instead of the cars */
    int tried;                /* the outfit she tries on there, owned or not */
    int shown;                /* the car on the turntable, owned or not */
    float shown_at, note_until; /* on the clock Game.state_time */
    GarageNote note;          /* see garage_note */
} Garage;
extern Garage garage;

/* legacy_paint: paint of the only car in versions without a garage, used when there is no save yet */
void garage_load(const char *dir, int legacy_paint);
bool garage_save(const char *dir);
static inline bool garage_owns(int car) { return garage.owned >> car & 1; }
static inline bool garage_has_outfit(int o) { return garage.clothes >> o & 1; }
int garage_outfit(void);      /* what to draw her in: tried on in the wardrobe, worn elsewhere */

bool garage_bank(Game *g);    /* puts the coins of the run in the savings, once; true if there was something to save */

typedef enum { GA_NONE, GA_LEFT, GA_RIGHT, GA_PAINT_PREV, GA_PAINT_NEXT, GA_OK, GA_BACK, GA_DRIVE, GA_LIVERY, GA_SWAP /* cars or wardrobe */, GA_OPEN /* title: the garage */,
               GA_PAINT = 100, GA_OUTFIT = 200 } GarageAction; /* GA_PAINT + n: that paint, GA_OUTFIT + n: that outfit */
enum { GR_REPAINT = 1, GR_SAVE = 2 }; /* what the platform has to do: copy the shown car's vertices again, save */
bool garage_open(Game *g);    /* from the title or after a run */
int garage_act(Game *g, int action);  /* in the garage and on the title screen, where only cars already bought are offered */
GarageNote garage_note(const Game *g); /* what to tell the player now */
int garage_paint_step(const Game *g, int dir); /* in the pause */

/* the bottom screen of the garage, for drawing and for touching */
#define GB_ARROW_W 44
#define GB_ARROW_Y 32
#define GB_ARROW_H 58
#define GB_PAINT_X 6
#define GB_PAINT_Y 144
#define GB_PAINT_STEP 26
#define GB_PAINT_SIZE 20
#define GB_LIVERY_X 17
#define GB_LIVERY_Y 169
#define GB_LIVERY_W 286
#define GB_LIVERY_H 25
#define GB_SWAP_X 122         /* in the title bar: to the wardrobe and back */
#define GB_SWAP_W 124
#define GB_SWAP_H 26
#define GB_WEAR_X 8            /* the wardrobe: two columns of outfits */
#define GB_WEAR_Y 36
#define GB_WEAR_W 150
#define GB_WEAR_H 36
#define GB_WEAR_STEP_X 154
#define GB_WEAR_STEP_Y 40
#define GB_OK_X 104
#define GB_OK_W 206
#define GB_BACK_X 10
#define GB_BACK_W 84
#define GB_BUTTON_Y 200
#define GB_BUTTON_H 32
#define GB_HOME_Y 206         /* title screen: four buttons in a row, under the paints */
#define GB_HOME_W 78
#define GB_HOME_H 32
#define GB_HOME_PAINT_Y 178
#define GB_HOME_ARROW_Y 62
#define GB_OPEN_X 80          /* GARAGE button after a run */
#define GB_OPEN_Y 214
#define GB_OPEN_W 160
#define GB_OPEN_H 24
int garage_touch(int x, int y);           /* an action */
int garage_touch_title(int x, int y);     /* the same on the title screen */
bool garage_touch_open(const Game *g, int x, int y);
#endif
