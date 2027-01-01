/* The pause menu, the options and the credits: rules and touch areas. Drawing is in view.c.
 * They fill the bottom screen over a paused run, or over the title screen for the options. */
#ifndef CR_MENU_H
#define CR_MENU_H
#include "garage.h"

typedef enum { MP_NONE, MP_PAUSE, MP_OPTIONS, MP_CREDITS, MP_DAILY /* the challenge of the day, from the title screen */, MP_MISSIONS, MP_STAMPS /* the stamp book: the two pages after it */ } MenuPage;
enum { PR_RESUME, PR_RESTART, PR_OPTIONS, PR_QUIT, PR_COUNT }; /* rows of the pause */
enum { OR_CREDITS = VOL_COUNT, OR_COUNT };                    /* rows of the options: the volumes first */
#define CREDIT_PAGES 3
typedef struct {
    MenuPage page;   /* MP_NONE while closed; see menu_page */
    int row;         /* the row under the cursor; in the credits, the page */
    bool sure;       /* asked once whether to leave the run */
} Menu;
extern Menu menu;

typedef enum { MA_NONE, MA_UP, MA_DOWN, MA_LEFT, MA_RIGHT, MA_OK, MA_BACK, MA_START, MA_DAILY /* title screen: the challenge of the day; there, the next page */, MA_MISSIONS /* title screen: missions and rank */,
               MA_STAMPS /* title screen: the stamp book */, MA_NEXT /* the tab at the top of these three pages */,
               MA_ROW = 100 /* + row: touched */, MA_LEVEL = 200 /* + 10 * row + level: touched */ } MenuAction;
MenuPage menu_page(const Game *g);        /* what the bottom screen shows now */
/* Every frame, before the game reads the buttons. *used: the press was for a menu. Returns GR_ flags. */
int menu_act(Game *g, int action, bool *used);
int menu_touch(const Game *g, int x, int y); /* an action */

/* The opening of the console and its title screen (drawn in intro_view.h). The platform sets `on` once the pictures are in
 * memory, and `load` while the rest of the game loads; then it calls intro_step every frame, before the game reads the buttons. */
typedef struct {
    bool on;         /* false: no pictures (Windows, or no memory left), the title stands over the road */
    bool wide;       /* the wide picture is in memory: until the view has come closer */
    float load;      /* 0..1 */
    float clock;     /* seconds since the start: mist, lights */
    float t;         /* since everything is loaded; stays at INTRO_END */
    float idle;      /* since the last button on the title screen */
    bool road;       /* nobody is there: the car drives by itself */
    float since;     /* since road has changed */
} Intro;
extern Intro intro;
#define INTRO_MOVE 0.3f      /* the bar stays full that long, then the view comes closer */
#define INTRO_LOGO 2.9f      /* there it stops, the logo drops in */
#define INTRO_END 3.4f       /* PRESS START */
#define INTRO_IDLE 15.0f
#define INTRO_FADE 0.35f     /* each half of the change between the picture and the road */
enum { IN_NONE, IN_RADIO /* somebody is there, but the title does not need it */, IN_BUTTON };
bool intro_step(const Game *g, float dt, int press); /* true: the press was for the opening, or to come back from the road */

#define MB_ROW_X 40           /* pause: four wide buttons */
#define MB_ROW_Y 36
#define MB_ROW_W 240
#define MB_ROW_H 32
#define MB_ROW_STEP 37
#define MB_LEVEL_X 150        /* options: VOL_MAX blocks per volume */
#define MB_LEVEL_STEP 31
#define MB_LEVEL_W 27
#define MB_OPTIONS_X 0        /* title screen: the small OPTIONS button in the corner of the picture */
#define MB_OPTIONS_Y 150
#define MB_OPTIONS_W 74
#define MB_OPTIONS_H 18
#define MB_STAMPS_X 107       /* title screen: the stamp book, between OPTIONS and MISSIONS */
#define MB_STAMPS_W 94
#define MB_BOOK_X 6           /* the stamp book: six columns, four rows; the one under the cursor is shown larger beside them */
#define MB_BOOK_Y 32
#define MB_BOOK_STEP 38
#define MB_BOOK_ROW 41
#define MB_BOOK_COLS 6
#define MB_DAILY_Y 30          /* title screen: the challenge of the day under the name of the car, touched for its page */
#define MB_DAILY_H 26
#define MB_MISSIONS_W 86       /* title screen: the small MISSIONS button in the other corner, as high as OPTIONS */
#define MB_TAB_X 196           /* challenge, missions, stamp book: the name of the next one, in the title bar */
#define MB_MENU_X 10          /* after a run: MENU beside GARAGE */
#define MB_MENU_W 146
#endif
