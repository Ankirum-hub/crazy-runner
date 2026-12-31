/* The pause menu, the options and the credits: rules and touch areas. Drawing is in view.c.
 * They fill the bottom screen over a paused run, or over the title screen for the options. */
#ifndef CR_MENU_H
#define CR_MENU_H
#include "garage.h"

typedef enum { MP_NONE, MP_PAUSE, MP_OPTIONS, MP_CREDITS, MP_DAILY /* the challenge of the day, from the title screen */, MP_STAMPS /* the stamp book, from there too */ } MenuPage;
enum { PR_RESUME, PR_RESTART, PR_OPTIONS, PR_QUIT, PR_COUNT }; /* rows of the pause */
enum { OR_CREDITS = VOL_COUNT, OR_COUNT };                    /* rows of the options: the volumes first */
#define CREDIT_PAGES 3
typedef struct {
    MenuPage page;   /* MP_NONE while closed; see menu_page */
    int row;         /* the row under the cursor; in the credits, the page */
    bool sure;       /* asked once whether to leave the run */
} Menu;
extern Menu menu;

typedef enum { MA_NONE, MA_UP, MA_DOWN, MA_LEFT, MA_RIGHT, MA_OK, MA_BACK, MA_START, MA_DAILY /* title screen: the challenge of the day; there, the stamp book */, MA_STAMPS /* title screen: the stamp book */,
               MA_ROW = 100 /* + row: touched */, MA_LEVEL = 200 /* + 10 * row + level: touched */ } MenuAction;
MenuPage menu_page(const Game *g);        /* what the bottom screen shows now */
/* Every frame, before the game reads the buttons. *used: the press was for a menu. Returns GR_ flags. */
int menu_act(Game *g, int action, bool *used);
int menu_touch(const Game *g, int x, int y); /* an action */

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
#define MB_STAMPS_X 238       /* title screen: the stamp book, in the other corner */
#define MB_STAMPS_W 82
#define MB_BOOK_X 6           /* the stamp book: six columns, four rows; the one under the cursor is shown larger beside them */
#define MB_BOOK_Y 32
#define MB_BOOK_STEP 38
#define MB_BOOK_ROW 41
#define MB_BOOK_COLS 6
#define MB_DAILY_Y 30          /* title screen: the challenge of the day under the name of the car, touched for its page */
#define MB_DAILY_H 26
#define MB_MENU_X 10          /* after a run: MENU beside GARAGE */
#define MB_MENU_W 146
#endif
