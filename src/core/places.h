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

#define LEG_LEN 280      /* segments of road in a leg, tunnel included; even */
enum { SEA_BRIDGE_FROM = 96, SEA_BRIDGE_TO = 200, SEA_PYLON_1 = 112, SEA_PYLON_2 = 180 }; /* the great bridge of PL_SEA, in segments of its leg */
#define TUNNEL_LEN 40    /* the last ones; longer than the eye can see inside */

/* The first leg is always Tokyo at night. Then the other places come in an order drawn for this run, Tokyo again, and so on. */
Stop route_stop(u32 seed, int leg); /* before the player's choices: the game asks travel_stop */
int route_hour(u32 seed, int leg, int place, int before); /* a TimeId; before: the place of the leg before it */
int passage_of(u32 seed, int leg); /* a PassageId: the end of this leg. Never the same twice in a row */
extern int route_passage;               /* tests: -1, or the only one */
extern int route_place, route_time; /* tests: -1, or the only place and hour to show */
static inline int route_leg(int seg) { return seg < 0 ? 0 : seg / LEG_LEN; }
static inline int route_at(int seg) { return seg < 0 ? 0 : seg % LEG_LEN; } /* place of a segment in its leg */
static inline bool route_tunnel(int seg) { return route_at(seg) >= LEG_LEN - TUNNEL_LEN; }
#endif
