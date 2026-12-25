/* Crazy Runner - rules and simulation. No platform code, no drawing.
 *
 * All traffic drives at TRAFFIC_SPEED, so obstacles and coins live in one "traffic frame":
 * an entity's distance to the player is entity.s - game.t. Rows can never collide. */
#ifndef CR_GAME_H
#define CR_GAME_H
#include "types.h"
#include "road.h"

#define STEP (1.0f / 60.0f)
#define LANE_W 3.6f
#define ROAD_HALF 5.9f        /* where the player's centre stops against the rail */
#define TRAFFIC_SPEED 10.0f
#define SPEED_START 28.0f
#define SPEED_MAX 68.0f
#define GRAVITY 24.0f
#define JUMP_V 10.4f
#define RAMP_LAUNCH_V 9.2f
#define TRUCK_H 3.2f
#define RAMP_H 3.0f
#define SEDAN_H 1.25f
#define PICKUP_CLEAR 0.88f
#define PICKUP_H 2.2f
#define PLAYER_HW 0.80f
#define PLAYER_HL 1.9f
#define PLAYER_H 1.2f
#define PLAYER_FLAT_H 0.55f
#define POLICE_TIME 7.0f      /* a second scrape within this time = busted */
#define SPAWN_AHEAD 235.0f

typedef enum { OB_NONE, OB_SEDAN, OB_TRUCK, OB_RAMP, OB_PICKUP } ObType;
typedef struct { u8 type, color, bumped; float s, x; } Obstacle;
typedef struct { bool on; u8 value; float s, x, y; } Coin;
typedef struct { float x, y, z, vx, vy, vz, life; Rgb c; } Spark; /* player-relative */

typedef struct { float steer; bool jump, duck, start; } Input; /* jump, start: pressed this step */
typedef enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_DEAD } State;
typedef enum { END_NONE, END_CRASH, END_BUSTED } EndReason;
enum { EV_JUMP = 1, EV_COIN = 2, EV_SCRAPE = 4, EV_CRASH = 8, EV_BUSTED = 16, EV_LAND = 32,
       EV_LAUNCH = 64, EV_STOMP = 128, EV_FLAT = 256 }; /* hooks for sound */

#define MAX_OB 96
#define MAX_COIN 256
#define MAX_SPARK 32

typedef struct Game {
    State state;
    EndReason end;
    Road road;
    u32 rng;
    float time, state_time;
    float dist;               /* metres driven along the road */
    float t;                  /* position in the traffic frame */
    float speed, speed_mul;
    float heading;            /* compass direction, scrolls the horizon */
    /* player */
    float x, vx, y, vy, support;
    bool grounded, on_ramp, under;
    float flat, flat_v;       /* 0 = normal, 1 = pancake; springy */
    float duck_time, jump_buffer, invuln;
    float yaw, roll, pitch, spin;
    float high, crowd;        /* for the camera: height of the ground under the car, trucks blocking the view (0..1) */
    /* pursuit */
    float police, police_near; /* seconds left; 0..1 eased, for drawing */
    /* world */
    Obstacle ob[MAX_OB];
    Coin coin[MAX_COIN];
    Spark spark[MAX_SPARK];
    int spark_next;
    float next_row;
    int last_open;
    /* result */
    int coins, score, best, bonus;
    bool new_best;
    float shake;
    u32 events;
    bool demo;                /* the bot drives, on the title screen */
} Game;

void game_init(Game *g, u32 seed, int best);
void game_start(Game *g, u32 seed, bool demo);
void game_step(Game *g, const Input *in);
float obstacle_half_len(int type);
float ramp_height(float local); /* local z from the truck's centre */
void bot_drive(const Game *g, Input *in);
#endif
