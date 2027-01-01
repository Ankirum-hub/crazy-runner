/* Crazy Runner - rules and simulation. No platform code, no drawing.
 *
 * All traffic drives at TRAFFIC_SPEED, so obstacles and coins live in one "traffic frame":
 * an entity's distance to the player is entity.s - game.t. Rows can never collide.
 * Road works stand still, so in that frame they come backwards at TRAFFIC_SPEED (stand_still in game.c). They are placed
 * so that no vehicle reaches them while they can be seen: see spawn_works. */
#ifndef CR_GAME_H
#define CR_GAME_H
#include <math.h>
#include "types.h"
#include "road.h"
#include "cars.h"
#include "exits.h"
#include "places.h"
#include "travel.h"

#define STEP (1.0f / 60.0f)
#define LANE_W 3.6f
#ifdef CR_LANES               /* a trial of the version for testing: -DCR_LANES=3, see build.sh dev. The game itself has four */
#define LANES CR_LANES
#else
#define LANES 4             /* lane 0 is the slow one, on the left */
#endif
#if LANES == 4
#define ROAD_HALF 7.3f        /* where the player's centre stops against the rail: no room to slip past a truck there */
#define GANG_SWING LANE_W     /* how far the bikers go on each side: over three lanes */
#elif LANES == 3
#define ROAD_HALF 5.5f
#define GANG_SWING (0.5f * LANE_W) /* over two */
#else
#error "three lanes or four"
#endif
#if defined CR_DEV && !defined CR_PASS_KEY && !defined CR_NO_PASS
#define CR_PASS_KEY           /* a trial of the version for testing: Y passes the rival, see pass.h */
#endif
#define TRAFFIC_SPEED 10.0f
#define SPEED_START 28.0f
#define SPEED_RISE 40.0f      /* what the first minutes add, quickly then slowly: see game_speed */
#define SPEED_CLIMB 0.045f    /* and what every second adds for ever (10 km/h a minute): no top speed */
#define SPEED_TAMED 68.0f     /* from here on the road gets straighter, and bends push no harder */
#define GRAVITY 24.0f
#define JUMP_V 10.4f
#define RAMP_LAUNCH_V 9.2f
#define TRUCK_H 3.2f
#define RAMP_H 3.0f
#define SEDAN_H 1.25f
#define PICKUP_CLEAR 1.13f /* the warning strip under the model: raised() in tools/traffic_models.py */
#define PICKUP_H 2.45f
#define PLAYER_HW 0.80f
#define PLAYER_HL 1.9f
#define PLAYER_H 1.2f
#define PLAYER_FLAT_H 0.55f
#define POLICE_TIME 7.0f      /* a second scrape within this time = busted */
#define SPAWN_AHEAD 235.0f
#define MAGNET_TIME 10.0f     /* bonuses, in seconds */
#define TURBO_TIME 6.0f
#define TURBO_SPEED 1.4f       /* times the normal speed */
#define LOG_CLEAR 0.98f       /* a fallen trunk lies on the walls of the road: free height under it */
#define LOG_R 0.32f
#define SIGNAL_TURN 1.1f      /* seconds a vehicle with an indicator takes to change lane */
#define SIGNAL_LEAD 1.2f      /* and how long the lamp blinks before */
#define BRAKE_TIME 1.3f
#define BRAKE_LEAD 9.0f       /* metres a vehicle that brakes was ahead of its place */
#define BAR_CLEAR 0.95f       /* free height under the bar of a toll gate */
#define TOLL_HL 6.0f          /* half length of its islands */
#define TOLL_FREE 0.62f       /* how far from the middle of the lane the car can be between them */
#define RAM_GAP 2.7f          /* a patrol car beside the player */
#define RAM_COME 0.75f
#define RAM_WAIT 0.6f
#define TAXI_TURN 0.6f        /* seconds a taxi takes to change lane */
#define STOMP_TIME 0.8f
#define BOSS_DECK_H 5.4f      /* roof of its second floor */
#define RIVAL_TIME 60.0f      /* seconds of a duel */
#define RIVAL_LAST 5.0f       /* the last seconds are counted down */
#define RIVAL_PAY 150         /* coins; the quality of the car does not count */
#define BOSS_PAY 100
#define GANG_PAY 40
#define COMBO_FEVER 15         /* whole lines of coins in a row that start the fever: see streak.h */
#define COMBO_SHOW 1.2f        /* seconds the gain of a line is shown */
#define FEVER_TIME 7.0f
#define COMBO_LOST_SHOW 2.0f  /* seconds */
#define FEVER_TEACH 3         /* runs that explain it, unless one is had before */
#define FEVER_GAP 0.20f        /* seconds between two rows of its coins */
#define BANK_TIME 10.0f        /* the coin rain: see streak.h */
#define BANK_GAP 0.20f         /* seconds between two coins that fall */
#define BANK_ODDS 5            /* one bonus in so many */
#define BEST_SEEN 236.0f       /* metres from which the panel of the best score is drawn, and from which it stands still */
#define BEST_FIXED 70.0f
#define BEST_COINS 1.3f          /* what a metre brings, coins included, next to the metre alone */
#define BEST_LEAST 1000        /* no panel for a smaller score: it would stand at the start */
#define LETTERS "REPAIR"         /* letters found on the road, in this order; the whole word gives a wrench */
#define LETTERS_LEN 6

typedef enum { OB_NONE, OB_SEDAN, OB_TRUCK, OB_RAMP, OB_PICKUP } ObType;
/* What a vehicle looks like and how it behaves, within its type. K_PLAIN: the ordinary one of the type. */
typedef enum { K_PLAIN, K_POUET, K_ESTATE, K_BOSO /* weaves */, K_CRATE /* fallen from a truck */, /* OB_SEDAN: jump over */
               K_DEKO, K_CARGO, K_COACH /* long */, K_TANKER /* slippery roof */, K_SWEET /* low, drops coins */, /* OB_TRUCK */
               K_RESCUE /* small ramp */, /* OB_RAMP */ K_LAND /* tall 4x4 */, /* OB_PICKUP: pass under */
               K_TAXI /* OB_SEDAN, changes lane without warning */, K_FARM /* OB_PICKUP, crop sprayer on tall wheels */,
               K_LOGS /* OB_TRUCK, loses its load: */, K_LOG /* OB_SEDAN, a trunk across the whole road: jump, or flatten under it */,
               K_WORKS /* closed lane, OB_TRUCK */, K_TRENCH /* jump, OB_SEDAN */, K_PIPE /* pass under, OB_PICKUP */, /* road works: they stand still */
               K_BLOCK_CAR /* road block: patrol car across its lane, OB_SEDAN */, K_BLOCK_BUS /* OB_TRUCK */, K_BAR /* of a toll gate, OB_SEDAN */, /* they stand still too */
               K_BIKE /* OB_SEDAN of the gang, winds */, K_LANTERN /* OB_SEDAN on the roof of the boss */,
               K_BOSS_BOX, K_BOSS_CAB, K_BOSS_DECK /* second floor */, /* OB_TRUCK */ K_BOSS_RAMP, K_BOSS_STEP /* from the first roof to the second */, /* OB_RAMP */ K_COUNT } Kind;
typedef struct { float hl, hw, top, base; } Shape; /* half length, half width, height of the roof; base: what it stands on, 0 = the road */
typedef struct {
    u8 type, color, bumped;
    float s, x, fly;          /* fly: seconds since it was knocked away, 0 = driving */
    u8 kind;
    float from_s, from_x;     /* K_CRATE, K_LOG: where it falls from; K_BOSO, K_BIKE: from_x = middle of its path, from_s = place in the wave; K_TAXI: from_x = lane it leaves; K_WORKS: where its arrow points, -1 left, 1 right, 0 both */
    float to_x, turn_at;      /* K_TAXI: the lane it takes, and Game.time when it starts; 0 = not decided yet, -1 = stays */
    float brake_at;           /* Game.time when it brakes, 0 = never */
    bool signals, planned, honked; /* signals: changes lane with its indicator, from from_x to to_x at turn_at; see street.h */
} Obstacle;
typedef enum { HN_NONE, HN_TINY, HN_CAR, HN_TRUCK, HN_SHOW, HN_TUNE } Horn;
typedef enum { PW_NONE, PW_MAGNET, PW_TURBO, PW_SAVED /* only a message: the extra life was used */,
               PW_LETTER /* the next letter of LETTERS */, PW_WRENCH, PW_REPAIRED, PW_DETOUR /* messages */,
               PW_FEVER, PW_BEST /* messages: see streak.h */, PW_BANK /* the coin rain */,
               PW_LOST, PW_DODGED, PW_BLOCK /* messages: see street.h */,
               PW_PARKING, PW_REST /* + RestId: what a rest area gave; messages too */, PW_REST_LAST = PW_REST + RS_COUNT - 1, PW_COUNT } PowerType;
typedef struct { u8 type; float s, x, y; } Power;
typedef struct { bool on; u8 value; float s, x, y; bool still, side; u8 line; bool rain; } Coin; /* line: see streak.h, 0 = on its own; rain: fell from the truck of the bank; still: belongs to road works; side: on the small road of an exit, x from the middle of that road */
enum { SITE_WORKS, SITE_TOLL, SITE_BLOCK };
enum { CR_HOP, CR_STUCK, CR_TOW, CR_PANCAKE, CR_FLIP, CR_TOP, CR_SLIDE, CR_HOLE }; /* accidents: see crash.h */
enum { RAM_NONE, RAM_COMES, RAM_WAITS, RAM_LUNGE, RAM_OUT, RAM_BACK };
typedef struct { bool on, first; u8 free; float s; u8 what, fast /* the express lane */; bool told, passed; } Site; /* one line of road works. first: with the sign and the guard before it; free: bit l = nothing in lane l */
typedef struct { float from; u8 coins, taken; bool begun /* by its first coin, at `from` */, spoiled /* one of its coins is gone */, jump; } CoinLine;
typedef struct { float x, y, z, vx, vy, vz, life; Rgb c; } Spark; /* player-relative */

#ifdef CR_PASS_KEY
typedef struct { float steer; bool jump, duck, start, pass; } Input; /* jump, start, pass: pressed this step */
#else
typedef struct { float steer; bool jump, duck, start; } Input; /* jump, start: pressed this step */
#endif
typedef enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_DEAD, ST_GARAGE } State;
typedef enum { END_NONE, END_CRASH, END_BUSTED } EndReason;
enum { EV_JUMP = 1, EV_COIN = 2, EV_SCRAPE = 4, EV_CRASH = 8, EV_BUSTED = 16, EV_LAND = 32,
       EV_LAUNCH = 64, EV_STOMP = 128, EV_FLAT = 256,
       EV_POWER = 512 /* bonus picked up */, EV_SMASH = 1024 /* vehicle knocked away */, EV_POWER_END = 2048, EV_HONK = 4096 /* Game.horn */, EV_LUNGE = 8192 /* a patrol car */, EV_TOLL = 16384, EV_RAIL = 32768 /* a patrol car hits the rail */, EV_STAMP = 65536 /* a new place in the stamp book */,
       EV_COMBO = 1 << 24 /* a whole line of coins */, EV_COMBO_LOST = 1 << 25, EV_FEVER = 1 << 26, EV_BEST = 1 << 27,
       EV_PASS = 1 << 28 /* Y in the duel: sounds like a ramp, but is not one for the missions */ }; /* hooks for sound */

/* The meetings of the road: see shows.h */
typedef enum { SH_NONE, SH_RIVAL, SH_BOSS, SH_GANG } ShowKind;
typedef enum { SAY_NONE, SAY_RIVAL, SAY_WON, SAY_LOST, SAY_BOSS, SAY_CLIMBED, SAY_GANG, SAY_PASSED, SAY_COUNT } ShowSay;
typedef enum { FT_NONE, FT_HOW, FT_NEAR, FT_LOST, FT_OVER, FT_COUNT } FeverTip; /* what is said about the fever, see streak.h */
typedef enum { TIP_NONE, TIP_WAKE, TIP_COINS, TIP_TURBO, TIP_LEAD, TIP_HIT, TIP_COUNT } DuelTip; /* advice during a duel, when it is of use */
typedef struct {
    u8 kind, last;            /* ShowKind: the one going on, and the one before */
    u8 force;                 /* ShowKind: only this one, for the tests and the pictures */
    u8 say, place;            /* ShowSay: message on the screen; place: where the duel began */
    bool told, clean, won;    /* gang: announced, passed without a scratch; rival: beaten */
    int pay, taken;           /* coins of the message; coins picked up that already counted in the duel */
    float next, say_time;     /* Game.time of the next one; seconds left of the message */
    float from, to, ride;     /* boss, gang: where they are in the traffic frame; metres done on the roof */
    /* the rival */
    float left, gone;         /* seconds left of the duel; since it ended */
    float gap, speed, kick;   /* metres ahead of the player (negative: beaten so far), how fast that changes */
    float wake;               /* 0..1, the player drives in its wake */
    float x, vx, y, vy, flat;
    int lane;
    float margin;             /* the gap when the time ran out */
    u8 tip, told_tip[TIP_COUNT]; /* DuelTip on the screen; how often each was given in this duel */
    float tip_time;           /* seconds left of it; below 0: since it went away */
    bool led, chased;         /* the player was in front the last time it was looked at; the rival has gone by */
    u32 seen;                 /* the visit to its home where it already showed up */
} Show;

#define MAX_OB 96
#define MAX_COIN 256
#define MAX_COIN_LINE 128
#define MAX_SPARK 32
#define MAX_POWER 4
#define MAX_SITE 6
#define WORKS_SEEN 230.0f      /* how far road works can be seen: nothing drives through them within that distance */

typedef struct Game {
    State state;
    EndReason end;
    Road road;
    u32 rng;
    u32 route;                /* draws the places of this run: see places.h. Only looks */
    float time, state_time;
    float dist;               /* metres driven along the road */
    float t;                  /* position in the traffic frame */
    float speed, speed_mul;
    float heading;            /* compass direction, scrolls the horizon */
    /* player */
    float x, vx, y, vy, support;
    bool grounded, on_ramp, under;
    float slip;               /* on a round roof: how far from its middle */
    float flat, flat_v;       /* 0 = normal, 1 = pancake; springy */
    float duck_time, jump_buffer, invuln;
    float yaw, roll, pitch, spin;
    float high, crowd;        /* for the camera: height of the ground under the car, trucks blocking the view (0..1) */
    /* bonuses: seconds left */
    float magnet, turbo;
    float ramen, cat;         /* of a rest area, see exits.h: seconds left */
    bool coffee, fuel;        /* fuel: a turbo waits for the way back to the highway */
    float next_rest;          /* time of the run from which an exit leads to a rest area */
#ifdef CR_PASS_KEY
    float pass, pass_wait;    /* see pass.h: seconds left of the burst, and until the next one */
    int passes;               /* in this run */
#endif
    float boost;              /* 1, up to TURBO_SPEED with the turbo */
    float safe;               /* while positive, vehicles in the way are knocked aside */
    int life;                 /* extra life of the turbo: survives one crash, ends with it */
    Power power[MAX_POWER];
    float next_power, popup;  /* time of the next bonus; seconds left of the message */
    int last_power, popup_type;
    float next_letter;
    int letters;              /* how many letters of LETTERS are found; stays from one run to the next */
    int won;                  /* wrenches won with the word in this run */
    bool word_done;           /* the word was already completed today: no letters. See garage_daily */
    int repairs;              /* wrenches used in this run */
    int milestones;           /* wrenches won with the points of all runs, counted when the run ends */
    bool can_repair;          /* crashed with a wrench in stock, or the coins to buy one: set by garage_bank */
    int bought;               /* wrenches bought after a crash in this run: each one is dearer, see garage_crash_price */
    bool buy_sure;            /* no wrench: asked once whether to pay for one */
    Exit exit;                /* the way out of the highway, ahead or taken: see exits.h */
    Travel travel;            /* the places to come, and the last stamp: see travel.h */
    u8 hit_type, hit_kind;    /* the obstacle that ended the run: see game_tip */
    float hold;               /* seconds until the road moves again after a pause */
    float top_speed;          /* m/s, for the end of the run */
    int stomp; float stomp_time; /* points of the last bounce on a roof, and how long they are still shown */
    /* pursuit */
    float police, police_near; /* seconds left; 0..1 eased, for drawing */
    float chase_len;          /* seconds this chase lasts */
    int chase;                /* how many in this run: each is harder, see start_chase */
    int shaken, banked_shaken; /* patrol cars shaken off in this run, for garage.shaken */
    u8 block;                 /* road block: 1 = to come, 2 = on the road */
    u8 ram; float ram_t, ram_side, ram_x, ram_s; /* the patrol car that rams: RAM_, seconds left, side of the player it is on, place */
    u8 horn; float horn_wait; /* who honks: HN_ */
    float next_toll;          /* a time */
    u8 crash; int hit_ob; float crash_x, squash, tumble; /* how the accident goes on: see crash.h. squash: 0..1 along the car; tumble: radians, over its nose */
    /* world */
    Obstacle ob[MAX_OB];
    Coin coin[MAX_COIN];
    Spark spark[MAX_SPARK];
    int spark_next;
    float next_row;
    int last_open;            /* the lane that leads out of the last row: the next one can be reached from it */
    int last_special;
    Show show;
    int rivals, bosses;       /* rivals beaten and bosses climbed in this run; garage_bank adds them up */
    u32 rival_places;         /* one bit per PlaceId: where a rival was beaten in this run */
    double points;            /* the score before it is rounded: see game_earn */
    float first_high;         /* place (Obstacle.s) of the first vehicle of the run to pass under, 0 = none yet: view.c shows how */
    Site site[MAX_SITE];      /* road works: see works.h */
    float next_works;         /* a time */
    int last_works;
    int held;                 /* for the tests: steps of vehicles stopped before road works */
    /* result */
    int car;                  /* CarId; stays from one run to the next */
    int charm;                /* CHARM_ id of the lucky charm, stays too: see game_police_time and the others */
    int coins, picked, score, best; /* coins: what the run earns; picked: before the car's coin quality, for the score */
    float coin_part;          /* fraction of a coin still owed */
    /* the combo, the fever and the panel of the best score: see streak.h */
    CoinLine line[MAX_COIN_LINE];
    int line_last, line_open; /* line_open: the coins laid now belong to this line */
    int combo, combo_paid;    /* whole lines in a row; coins the last one paid */
    float combo_show, combo_lost; /* seconds left of what is said about them */
    float fever, fever_row;   /* seconds left; where its next row of coins goes */
    u8 fever_tip, fever_told; /* FeverTip on the screen; one bit for each one given in this run */
    float fever_tip_time;     /* seconds left of it */
    int fever_won;            /* coins earned during the last fever */
    u8 fever_runs; bool fever_known; /* since the game was switched on: runs that explained the fever, and whether one was had */
    float bank, bank_next;    /* coin rain: seconds left, and until the next coin falls */
    float bank_x, bank_y, bank_vy;
    int bank_lane;
    int mark;                 /* the best score when the run started */
    float mark_at;            /* metres of road (dist) where it is beaten */
    bool mark_passed;
    int banked, banked_score, banked_won, banked_rivals, banked_bosses; /* what garage_bank has already counted: a repaired car goes on earning */
    bool new_best;
    float shake;
    u32 events, ui_events;    /* ui_events: from the garage, heard at the next step */
    bool demo;                /* the bot drives, on the title screen */
} Game;

void game_init(Game *g, u32 seed, int best);
void game_start(Game *g, u32 seed, bool demo);
void game_step(Game *g, const Input *in);
void game_resume(Game *g); /* leaves the pause: 3, 2, 1, then the road moves again */
#define RESUME_BEAT 0.6f      /* seconds each figure stays */
const char *game_tip(const Game *g); /* after a crash or an arrest: what would have saved the run */
void game_record(Game *g); /* the score becomes the best one if it is higher; also for a run given up in the pause */
void game_repair(Game *g); /* after a crash: the run goes on (garage_repair pays for it) */
static inline float game_velocity(const Game *g) { return g->speed * g->speed_mul * g->boost; }
float game_speed(float time);  /* m/s after so many seconds of driving */
/* The score follows the speed: a metre, a coin or a jump is worth what the speedometer says, 1 at the start of a run,
 * 2 at twice that speed, times the score quality of the car. The turbo triples the score and doubles the coins (chosen by Sacha). */
static inline float game_rate(const Game *g) { return g->speed * g->speed_mul / SPEED_START * car_score(g->car) * (g->charm == CHARM_VICTORY ? 1.05f : 1.0f) * (g->turbo > 0 ? 3.0f : 1.0f) * (g->cat > 0 ? 1.5f : 1.0f); }
static inline float game_coin_rate(const Game *g) { return (g->turbo > 0 ? 2.0f : 1.0f) * (g->ramen > 0 ? 1.5f : 1.0f); }
/* seconds, with what the lucky charm adds */
static inline float game_police_time(const Game *g) { return g->charm == CHARM_SAFETY ? 5.0f : POLICE_TIME; }
static inline float game_magnet_time(const Game *g) { return (MAGNET_TIME + (g->charm == CHARM_BONDS ? 3.0f : 0)) * (g->coffee ? 2.0f : 1.0f); }
static inline float game_turbo_time(const Game *g) { return TURBO_TIME + (g->charm == CHARM_WIND ? 1.5f : 0); }
#ifdef CR_PASS_KEY
#define PASS_NEAR 14.0f       /* metres behind the rival from which the burst takes the car past it */
static inline bool game_can_pass(const Game *g) { /* the turbo from the road does it by itself */
    const Show *w = &g->show;
    return g->state == ST_PLAY && w->kind == SH_RIVAL && w->left > 0 && w->left < RIVAL_TIME - 5 && w->say_time <= 0 && w->gap > 2 && w->gap < PASS_NEAR && g->pass <= 0 && g->pass_wait <= 0 && g->turbo <= 0;
}
#endif
void game_bonus(Game *g, int type); /* PowerType: as if the car had picked it up */
static inline int game_combo_pay(int combo) { return combo < 2 ? 0 : combo < 5 ? 1 : combo < 8 ? 2 : 3; } /* coins, for the line that brings the combo there */
void game_earn(Game *g, float points); /* the only way to score */
static inline float lane_x(int l) { return ((float)l - (LANES - 1) * 0.5f) * LANE_W; }
float bank_ahead(const Game *g); /* coin rain: where the truck is */
int lane_at(float x);         /* the lane nearest to x */
static inline bool obstacle_still(const Obstacle *o) { return (o->kind >= K_WORKS && o->kind <= K_PIPE) || (o->kind >= K_BLOCK_CAR && o->kind <= K_BAR); }
const Shape *obstacle_shape(const Obstacle *o);
float obstacle_x(const Obstacle *o, float time); /* where it is, or will be */
float obstacle_lead(const Obstacle *o, float time); /* metres it is still ahead of its place, before it has braked. Only looks: see street.h */
int obstacle_signal(const Obstacle *o, float time); /* its indicator: -1 left, 1 right, 0 off */
bool obstacle_brakes(const Game *g, const Obstacle *o);
int obstacle_horn(const Obstacle *o);
const char *crash_title(const Game *g);
#define CRASH_SHOW 1.6f       /* seconds of accident before the result covers it */
static inline float result_at(const Game *g) { return g->end == END_CRASH ? CRASH_SHOW : 0.7f; }
static inline bool game_record_beaten(const Game *g) { return g->state == ST_DEAD && g->new_best && g->mark >= BEST_LEAST; } /* there was a score worth beating */
float crate_fall(const Game *g, const Obstacle *o); /* K_CRATE, K_LOG: 0 = still in the truck, 1 = on the road */
float coin_x(const Game *g, const Coin *c); /* across the road the car is on; far away if the coin is on another one */
/* enough road ahead for the crates, trunks and taxis at any speed */
static inline float spawn_ahead(const Game *g) { return fmaxf(SPAWN_AHEAD, (game_velocity(g) - TRAFFIC_SPEED) * 3.6f); }
float ramp_height(const Shape *k, float local); /* local z from the truck's centre */
void bot_drive(const Game *g, Input *in);
#endif
