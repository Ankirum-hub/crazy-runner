#include "places.h"
#include "road.h"

int route_place = -1, route_time = -1;
int route_wish_place, route_wish_leg;

const char *place_key(int place) {
    static const char *const KEY[PL_COUNT] = {
        [PL_TOKYO] = "tokyo", [PL_COUNTRY] = "country", [PL_FUJI] = "fuji", [PL_TOWN] = "town",
        [PL_HOKKAIDO] = "hokkaido", [PL_OSAKA] = "osaka", [PL_SEA] = "sea", [PL_ITO] = "ito",
        [PL_KYOTO] = "kyoto", [PL_HIMEJI] = "himeji", [PL_NAGOYA] = "nagoya", [PL_MORIOKA] = "morioka",
        [PL_HAKODATE] = "hakodate", [PL_AOMORI] = "aomori", [PL_SHIRAKAWA] = "shirakawa", [PL_HARUNA] = "haruna",
        [PL_SHIKOKU] = "shikoku", [PL_FUKUOKA] = "fukuoka", [PL_NAGASAKI] = "nagasaki", [PL_KAGOSHIMA] = "kagoshima",
        [PL_OKINAWA] = "okinawa", [PL_YOKOHAMA] = "yokohama", [PL_WANGAN] = "wangan", [PL_HAMAMATSU] = "hamamatsu",
    };
    return KEY[place] ? KEY[place] : ""; /* a new place without its line passes in silence */
}
static int hour(u32 seed, int leg, int place) {
    /* mostly night: the game keeps its nocturnal look. No hour but the night comes twice in a row. */
    static const u8 DRAW[10] = { TM_NIGHT, TM_NIGHT, TM_NIGHT, TM_NIGHT, TM_STORM, TM_STORM, TM_DUSK, TM_DUSK, TM_DAWN, TM_DAWN };
    int h = DRAW[hash_u32(seed * 31u + (u32)leg * 7919u) % 10];
    if ((place == PL_FUJI || place == PL_KAGOSHIMA) && h == TM_STORM) h = TM_DUSK; /* clouds would hide the mountain */
    return h;
}
static int place_of(u32 seed, int leg) { /* Tokyo, then a shuffle of the others for each round */
    u8 order[PL_COUNT];
    u32 rng = hash_u32(seed + (u32)(leg / PL_COUNT) * 104729u) | 1;
    for (int i = 0; i < PL_COUNT; i++) order[i] = (u8)i;
    for (int i = PL_COUNT - 1; i > 1; i--) { int j = 1 + rng_int(&rng, i); u8 t = order[i]; order[i] = order[j]; order[j] = t; }
    if (leg < PL_COUNT && route_wish_leg > 0 && route_wish_leg < PL_COUNT)
        for (int i = 1; i < PL_COUNT; i++) if (order[i] == route_wish_place) { order[i] = order[route_wish_leg]; order[route_wish_leg] = (u8)route_wish_place; break; }
    return order[leg % PL_COUNT];
}
Stop route_stop(u32 seed, int leg) {
    Stop s = { PL_TOKYO, TM_NIGHT };
    if (leg > 0) {
        s.place = (u8)place_of(seed, leg);
        s.time = (u8)hour(seed, leg, s.place);
        if (leg > 1 && s.time == hour(seed, leg - 1, place_of(seed, leg - 1))) s.time = TM_NIGHT;
    }
    if (route_place >= 0) s.place = (u8)route_place;
    if (route_time >= 0) s.time = (u8)route_time;
    return s;
}
