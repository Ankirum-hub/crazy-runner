/* The places the endless road goes through. A leg of the road crosses one place and ends in a tunnel, which hides the
 * change of scenery, hour and weather. Only looks: nothing here changes how the car drives. */
#ifndef CR_PLACES_H
#define CR_PLACES_H
#include "types.h"

typedef enum { PL_TOKYO, PL_COUNTRY, PL_FUJI, PL_TOWN, PL_HOKKAIDO, PL_OSAKA, PL_SEA, PL_ITO, PL_KYOTO,
    PL_HIMEJI, PL_NAGOYA, PL_MORIOKA, PL_HAKODATE, /* north */
    PL_AOMORI, PL_SHIRAKAWA, PL_HARUNA, /* peaks */
    PL_SHIKOKU, PL_FUKUOKA, PL_NAGASAKI, PL_KAGOSHIMA, PL_OKINAWA, /* south */
    PL_YOKOHAMA, PL_WANGAN, PL_HAMAMATSU, /* Pacific coast */
    PL_COUNT } PlaceId; /* order of PLACES in tools/paint_places.py */
typedef enum { TM_NIGHT, TM_DAWN, TM_DUSK, TM_STORM /* rain at night, snow in the north */, TM_COUNT } TimeId;
typedef struct { u8 place, time; } Stop;
const char *place_name(int place); /* in capitals, for the screens */
const char *place_key(int place);  /* one word, for the save file: never to be changed */
/* what the road goes through between two places; drawn by passages.h */
typedef enum { PS_TUNNEL, PS_SAKURA, PS_TORII, PS_MIST /* a bridge */, PS_SEA /* a glass tunnel */, PS_COUNT } PassageId;

#define RIVAL_HOME PL_HARUNA /* where the rival always comes: see shows.h */
#define LEG_LEN 280      /* segments of road in a leg, tunnel included; even */
enum { SEA_BRIDGE_FROM = 96, SEA_BRIDGE_TO = 200, SEA_PYLON_1 = 112, SEA_PYLON_2 = 180 }; /* the great bridge of PL_SEA, in segments of its leg */
#define TUNNEL_LEN 40    /* the last ones; longer than the eye can see inside */

/* The name of a place in the files of Hinata's voice, "place_<key>_1". */
const char *place_key(int place);

/* The first leg is always Tokyo at night. Then the other places come in an order drawn for this run, Tokyo again, and so on. */
Stop route_stop(u32 seed, int leg); /* before the player's choices: the game asks travel_stop */
int route_hour(u32 seed, int leg, int place, int before); /* a TimeId; before: the place of the leg before it */
int passage_of(u32 seed, int leg); /* a PassageId: the end of this leg. Never the same twice in a row */
extern int route_passage;               /* tests: -1, or the only one */
/* a place to show early, on that leg of the first round, 1 or more; leg 0: no wish. Set when a run starts: see career.c */
extern int route_wish_place, route_wish_leg;

/* The season follows the calendar of the console: cherry trees in flower from 20 March to 10 May, fireworks in July and August. */
typedef enum { SEASON_PLAIN, SEASON_BLOSSOM, SEASON_FIREWORKS } Season;
Season season_of(int day); /* day: 20260401 = 1 April 2026, 0 = not known */
Season route_season(u32 seed, int day); /* of a run: the date decides; outside both seasons, one run in four draws one of them */
/* What the air does on a leg, besides its hour: some rainy legs are thunderstorms, some legs in the mountains are misty. */
typedef enum { AIR_PLAIN, AIR_THUNDER, AIR_MIST } Air;
Air route_air(u32 seed, int leg, Stop s); /* s: where that leg is, travel_stop */
bool route_fireworks(u32 seed, int leg, Stop s, Season season);
bool place_snowy(int place);      /* its storms are snow, and no cherry tree flowers there */
bool place_sea_left(int place);   /* water or a quay beside the road on the left: no tree there */
/* Lightning and shells depend only on the run and its clock, so that the picture and the sound agree without talking. */
typedef struct {
    float age;                /* seconds since it struck */
    float side;               /* -1..1: where on the horizon */
    float delay;              /* seconds until the thunder */
    u32 shape;
} Strike;
bool storm_strike(u32 seed, float time, Strike *s); /* the last one, if it is less than 6 s old. Never two within 2.5 s */
float storm_flash(const Strike *s);                 /* its light, 0..1: one soft pulse, never a flicker */
#define SHELL_GAP 0.9f        /* seconds from one shell to the next */
#define SHELL_RISE 1.1f       /* seconds it climbs */
#define SHELL_LIFE 3.4f       /* seconds until its last spark is out */
typedef struct { float age, side, high; u32 shape; } Firework;
Firework firework_shell(u32 seed, float time, int back); /* back: 0 = the last one fired, 1 = the one before... */
extern int route_place, route_air_only; /* tests: -1, or the only air to show */
extern int route_time; /* tests: -1, or the only hour to show; route_place likewise */
static inline int route_leg(int seg) { return seg < 0 ? 0 : seg / LEG_LEN; }
static inline int route_at(int seg) { return seg < 0 ? 0 : seg % LEG_LEN; } /* place of a segment in its leg */
static inline bool route_tunnel(int seg) { return route_at(seg) >= LEG_LEN - TUNNEL_LEN; }
#endif
