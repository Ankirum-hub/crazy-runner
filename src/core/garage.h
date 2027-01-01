/* The player's cars and coins: rules of the garage screen, and the save file. Drawing is in view.c. */
#ifndef CR_GARAGE_H
#define CR_GARAGE_H
#include "game.h"
#include "outfits.h"
#include <stddef.h>

typedef enum { NOTE_NONE, NOTE_POOR, NOTE_SURE, NOTE_BOUGHT, NOTE_LOCKED } GarageNote;
enum { VOL_RADIO, VOL_FX, VOL_VOICE, VOL_COUNT }; /* the options: see menu.h */
#define VOL_MAX 5
typedef struct {
    int coins;                /* savings */
    u32 owned;                /* one bit per car */
    int car;                  /* the one that is driven */
    u8 paint[CAR_MAX];
    u8 livery[CAR_MAX];       /* 0 = plain paint; drawing on the bodywork, see LIVERIES */
    u32 clothes;              /* outfits owned, one bit each */
    int outfit;               /* the one Hinata wears */
    int wrenches;             /* each one repairs the car once after a crash: see garage_add_wrench, garage_repair */
    int letters;              /* letters of LETTERS found so far, copied to Game.letters at the start */
    int word_day;             /* day the word was last completed, 20251231 = 31 December 2025; 0 = never */
    int run_day;              /* day the current run started, not saved */
    int shaken;               /* patrol cars shaken off in all the runs: 50 give the patrol car (chosen by Sacha) */
    int total;                /* points of all the runs together, for the milestones */
    int rivals, bosses;       /* rivals beaten and dekotora climbed in all runs */
    u32 rival_places;         /* one bit per PlaceId: where a rival was beaten. RIVAL_HOME gives the secret car */
    u8 volume[VOL_COUNT];     /* 0 = silent, VOL_MAX = as mixed */
    int capsules, capsules_won, capsule_coins; /* to open; how many so far; coins of the road put aside for the next one */
    u8 parts[PART_KINDS];     /* tuning parts owned, one bit each; bit 0 always */
    u8 fit[CAR_MAX][PART_CHARM]; /* rims, wing and neon of each car */
    u8 charm;                 /* the one that hangs from the mirror */
    /* the garage screen */
    bool tuning;              /* the page of the rims, wings, neons and charms; never together with the others. It shows the player's own car */
    int row;                  /* PartKind chosen there */
    u8 trying[PART_KINDS];    /* what is shown there, owned or not */
    bool grew;                /* the car just bought made the garage grow */
    bool wardrobe;            /* her clothes instead of the cars */
    bool tools;               /* the page that sells wrenches; never together with wardrobe */
    bool gacha;               /* the page of the capsule machine; never together with the others */
    bool opened, cheered;     /* there: a capsule was opened, its prize was announced */
    int prize;                /* what was in it, -1 = coins */
    float opened_at;
    bool compare;             /* the page that puts the car shown next to the player's own; never together with these two */
    bool album;               /* the page of the cards, behind the wardrobe; only together with it */
    bool album_big;           /* there: the card fills the top screen */
    int card;                 /* the one looked at: an OutfitId, or CARD_SECRET */
    float card_at;            /* since when, on the clock Game.state_time */
    int saved;                /* there, until saved_until: what the platform could write of the card, 0 nothing, 1 the picture, 2 also the one in 3D */
    float saved_until;
    u32 card_new;             /* won since the game was started and not looked at yet, one bit each */
    int reveal;               /* the show of a card just won: 0 = none, 1 = the one of an outfit, 2 = the secret one; only with album */
    bool turned;              /* there: the card shows its face */
    int tried;                /* the outfit she tries on there, owned or not */
    int shown;                /* the car on the turntable, owned or not */
    float shown_at, note_until; /* on the clock Game.state_time */
    GarageNote note;          /* see garage_note */
#ifdef CR_TURBO_KEY
    bool turbo_known;         /* Y has launched a turbo: no more explanation */
#endif
    u32 fresh;                /* challenge cars just won, not looked at yet: one bit each */
} Garage;
extern Garage garage;

/* legacy_paint: paint of the only car in versions without a garage, used when there is no save yet */
void garage_load(const char *dir, int legacy_paint);
bool garage_save(const char *dir);
#ifdef CR_DEV
void garage_forget(const char *dir); /* deletes the save: the next garage_load starts again */
#endif
static inline int garage_shaken(void) { return garage.shaken; }
static inline bool garage_owns(int car) { return garage.owned >> car & 1; }
#define CLOTHES_SOLD ((1u << OUTFITS_SOLD) - 1)
static inline bool garage_all_clothes(void) { return (garage.clothes & CLOTHES_SOLD) == CLOTHES_SOLD; }
#ifdef CR_DEV /* the version for testing (build.sh dev): see start_dev in garage.c */
#define GARAGE_DEV true
#else
#define GARAGE_DEV false
#endif
/* The album: every outfit bought gives its card, all of them give the secret one and the mystery outfit. Nothing more to save. */
static inline bool garage_has_outfit(int o) { return o == OUT_CAPYBARA ? GARAGE_DEV || garage_all_clothes() : garage.clothes >> o & 1; }
static inline bool garage_hidden(int o) { return o == OUT_CAPYBARA && !garage_has_outfit(o); } /* the mystery outfit: a dark shape, no name */
#define CARD_SECRET OUT_CAPYBARA
#define CARD_COUNT OUTFIT_COUNT
int garage_cards(void);       /* how many of the outfits' cards are won */
static inline bool garage_has_card(int i) { return garage_has_outfit(i); }
extern bool garage_has_pictures; /* set by a platform that can draw the cards: without them a purchase brings no show */
#define REVEAL_PASS 0.4f      /* seconds before a button passes the show: the purchase is two presses of the same one */
static inline float garage_reveal_turn(void) { return garage.reveal == 2 ? 2.4f : 1.3f; } /* seconds from garage.card_at until the card turns over */
int garage_outfit(void);      /* what to draw her in: tried on in the wardrobe, worn elsewhere */

int garage_part(int kind, int car); /* what to draw: tried on in the TUNING page, fitted elsewhere */
static inline bool garage_has_part(int kind, int n) { return garage.parts[kind] >> n & 1; }
/* The garage itself grows with the collection. */
#define GARAGE_LEVELS 6
extern const u8 GARAGE_AT[GARAGE_LEVELS]; /* cars needed for level 1, 2 ... */
int garage_cars(void);        /* how many are owned */
int garage_level(void);       /* 1 .. GARAGE_LEVELS */
/* What a capsule can hold: the rims and the charms. Giving one is like buying it without paying; save afterwards. */
int garage_prize_count(void);
bool garage_prize_owned(int i);
void garage_prize_give(int i);
const char *garage_prize_name(int i);
const char *garage_prize_kind(int i);

bool garage_bank(Game *g);    /* puts what the run earned since the last call in the savings; true if there is something to save */
void garage_daily(Game *g);   /* to call while no run is going on: are there letters today? */
extern int garage_test_day;   /* tests: the day to believe in, 0 = the clock */
#define WRENCH_PRICE 3000 /* chosen by Sacha */
#ifdef CR_DEV
#define COINS_MAX 99999999
#define COINS_DEV 10000000    /* to start with, chosen by Sacha */
#define WRENCH_MAX 9999
#define WRENCHES_DEV 1000
#define CAPSULES_DEV 10
#else
#define COINS_MAX 9999999
#define WRENCH_MAX 99
#endif
bool garage_add_wrench(int n); /* false when the box is full; save afterwards */
int garage_crash_price(const Game *g); /* of a wrench bought after a crash: doubles each time within a run */
int garage_goal(void);        /* the cheapest car the savings do not reach yet, -1 = none */
/* The challenge cars (Car.win) are won by a feat and never sold; until then the garage shows a dark shape and the feat. */
static inline bool garage_mystery(int car) { return CARS[car].win && !garage_owns(car); }
int garage_feat(int win, int *need); /* CarWin: how far the player is, up to need */
void garage_feat_text(int win, char *s, size_t n); /* "SHAKE OFF 50 PATROLS" */
/* the capsules: see capsules.h */
#define CAPSULE_COINS 1500    /* in a capsule once nothing is left to win */
#define CAPSULE_MAX 99
#define CAPSULE_SHOW 2.3f     /* seconds from the button to the open capsule */
int garage_capsule_price(void); /* coins to pick up on the road for the next one */
int garage_prizes_owned(void);
float garage_opening(const Game *g); /* seconds since a capsule was opened, -1 = none */
int garage_fresh(void);       /* a car just won, to announce; -1 = none */
extern int garage_test_feat[4]; /* tests: how far, instead of the real count; 0 = the real one */
bool garage_repair(Game *g);  /* after a crash: uses a wrench, or buys one at the second press, and the run goes on; true = save */
int garage_milestone(int k);  /* points of all runs together that give wrench number k (0 = the first) */
int garage_next_milestone(void);
bool garage_touch_repair(const Game *g, int x, int y);

typedef enum { GA_NONE, GA_LEFT, GA_RIGHT, GA_PAINT_PREV, GA_PAINT_NEXT, GA_OK, GA_BACK, GA_DRIVE, GA_LIVERY, GA_SWAP /* next page: cars, wardrobe, tools, tuning, capsules */, GA_OPEN /* title: the garage */, GA_COMPARE /* opens and closes the comparison */, GA_ALBUM /* wardrobe: opens and closes the cards */, GA_SAVE_CARD /* album: the card as a file for the player */,
               GA_PAINT = 100, GA_OUTFIT = 200, GA_PART = 300, GA_CARD = 400 } GarageAction; /* GA_PAINT + n: that paint, GA_OUTFIT + n: that outfit, GA_PART + 3 * row + 0, 1 or 2: that row of TUNING, the one before, the next; GA_CARD + n: that card */
enum { GR_REPAINT = 1, GR_SAVE = 2, GR_CARD = 4 }; /* what the platform has to do: copy the shown car's vertices again, save, write the pictures of garage.card then call garage_card_saved */
void garage_card_saved(const Game *g, int what);
bool garage_open(Game *g);    /* from the title or after a run */
int garage_act(Game *g, int action);  /* in the garage and on the title screen, where only cars already bought are offered */
GarageNote garage_note(const Game *g); /* what to tell the player now */

/* the bottom screen of the garage, for drawing and for touching */
#define GB_ARROW_W 44
#define GB_ARROW_Y 32
#define GB_ARROW_H 58
#define GB_PAINT_X 5
#define GB_PAINT_Y 143
#define GB_PAINT_STEP 24
#define GB_PAINT_SIZE 20
#define GB_LIVERY_X 17
#define GB_LIVERY_Y 169
#define GB_LIVERY_W 286
#define GB_LIVERY_H 25
#define GB_CMP_X 5             /* COMPARE, under the left arrow */
#define GB_CMP_Y 95
#define GB_CMP_W 66
#define GB_CMP_H 34
#define GB_CARD_X 4            /* the comparison: the car shown, an arrow at each end */
#define GB_CARD_Y 33
#define GB_CARD_W 153
#define GB_CARD_H 50
#define GB_SWAP_X 122         /* in the title bar: to the next page */
#define GB_SWAP_W 124
#define GB_SWAP_H 26
#define GB_WEAR_X 8            /* the wardrobe: two columns of outfits */
#define GB_WEAR_Y 31
#define GB_WEAR_W 150
#define GB_WEAR_H 26           /* room for six rows; the last outfit has one for itself */
#define GB_WEAR_STEP_X 154
#define GB_WEAR_STEP_Y 28
#define GB_ALBUM_X 98          /* the wardrobe: the button of the album, between BACK and the one that buys */
#define GB_ALBUM_W 92
#define GB_WEAR_OK_X 194
#define GB_WEAR_OK_W 116
#define GB_WEAR_WIDTH(i) ((i) == OUTFIT_COUNT - 1 && OUTFIT_COUNT % 2 ? GB_WEAR_STEP_X + GB_WEAR_W : GB_WEAR_W)
#define GB_ALB_COLS ((OUTFITS_SOLD + 1) / 2) /* the album: two rows of cards, the secret one beside them */
#define GB_ALB_X 4
#define GB_ALB_Y 32
#define GB_ALB_W 46
#define GB_ALB_H 67
#define GB_ALB_STEP_X 52
#define GB_ALB_STEP_Y 71
#define GB_ALB_SECRET_X 268
#define GB_ALB_SECRET_Y 67
#define GB_PART_X 6            /* TUNING: a row for each PartKind, an arrow at each end */
#define GB_PART_Y 33
#define GB_PART_W 308
#define GB_PART_H 32
#define GB_PART_STEP 35
#define GB_PART_NAME 74        /* the first arrow, after the word */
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
#define GB_OPEN_X 164         /* GARAGE button after a run */
#define GB_OPEN_Y 214
#define GB_OPEN_W 146
#define GB_OPEN_H 24
#define GB_FIX_X 50           /* REPAIR button after a crash */
#define GB_FIX_Y 54
#define GB_FIX_W 220
#define GB_FIX_H 40
/* a rival was beaten at that place (PlaceId), in this run once banked or in any before; RIVAL_HOME: the secret car is won */
static inline bool garage_beat_rival(int place) { return garage.rival_places >> place & 1; }
int garage_touch(int x, int y);           /* an action */
int garage_touch_title(int x, int y);     /* the same on the title screen */
bool garage_touch_open(const Game *g, int x, int y);
#endif
