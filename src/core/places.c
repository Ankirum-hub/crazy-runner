#include "places.h"
#include "road.h"

int route_place = -1, route_time = -1, route_passage = -1;

static const struct { const char *key, *name; } PLACE[PL_COUNT] = {
    [PL_TOKYO] = { "tokyo", "TOKYO" }, [PL_COUNTRY] = { "country", "COUNTRYSIDE" }, [PL_FUJI] = { "fuji", "MOUNT FUJI" }, [PL_TOWN] = { "town", "SMALL TOWN" },
    [PL_HOKKAIDO] = { "hokkaido", "HOKKAIDO" }, [PL_OSAKA] = { "osaka", "OSAKA" }, [PL_SEA] = { "sea", "INLAND SEA" }, [PL_ITO] = { "ito", "ITO" }, [PL_KYOTO] = { "kyoto", "KYOTO" },
    [PL_HIMEJI] = { "himeji", "HIMEJI" }, [PL_NAGOYA] = { "nagoya", "NAGOYA" }, [PL_MORIOKA] = { "morioka", "MORIOKA" }, [PL_HAKODATE] = { "hakodate", "HAKODATE" },
    [PL_AOMORI] = { "aomori", "AOMORI" }, [PL_SHIRAKAWA] = { "shirakawa", "SHIRAKAWA-GO" }, [PL_HARUNA] = { "haruna", "MOUNT HARUNA" },
    [PL_SHIKOKU] = { "shikoku", "SHIKOKU" }, [PL_FUKUOKA] = { "fukuoka", "FUKUOKA" }, [PL_NAGASAKI] = { "nagasaki", "NAGASAKI" }, [PL_KAGOSHIMA] = { "kagoshima", "KAGOSHIMA" },
    [PL_OKINAWA] = { "okinawa", "OKINAWA" }, [PL_YOKOHAMA] = { "yokohama", "YOKOHAMA" }, [PL_WANGAN] = { "wangan", "WANGAN" }, [PL_HAMAMATSU] = { "hamamatsu", "HAMAMATSU" } };
const char *place_name(int place) { return PLACE[place].name; }
const char *place_key(int place) { return PLACE[place].key; }

static int hour(u32 seed, int leg, int place) {
    /* mostly night: the game keeps its nocturnal look. No hour but the night comes twice in a row. */
    static const u8 DRAW[10] = { TM_NIGHT, TM_NIGHT, TM_NIGHT, TM_NIGHT, TM_STORM, TM_STORM, TM_DUSK, TM_DUSK, TM_DAWN, TM_DAWN };
    int h = DRAW[hash_u32(seed * 31u + (u32)leg * 7919u) % 10];
    if ((place == PL_FUJI || place == PL_KAGOSHIMA) && h == TM_STORM) h = TM_DUSK; /* clouds would hide the mountain */
    return h;
}
int route_hour(u32 seed, int leg, int place, int before) {
    int h = hour(seed, leg, place);
    return leg > 1 && h == hour(seed, leg - 1, before) ? TM_NIGHT : h;
}
static int place_of(u32 seed, int leg) { /* Tokyo, then a shuffle of the others for each round */
    u8 order[PL_COUNT];
    u32 rng = hash_u32(seed + (u32)(leg / PL_COUNT) * 104729u) | 1;
    for (int i = 0; i < PL_COUNT; i++) order[i] = (u8)i;
    for (int i = PL_COUNT - 1; i > 1; i--) { int j = 1 + rng_int(&rng, i); u8 t = order[i]; order[i] = order[j]; order[j] = t; }
    return order[leg % PL_COUNT];
}
Stop route_stop(u32 seed, int leg) {
    Stop s = { PL_TOKYO, TM_NIGHT };
    if (leg > 0) {
        s.place = (u8)place_of(seed, leg);
        s.time = (u8)route_hour(seed, leg, s.place, place_of(seed, leg - 1));
    }
    if (route_place >= 0) s.place = (u8)route_place;
    if (route_time >= 0) s.time = (u8)route_time;
    return s;
}
int passage_of(u32 seed, int leg) { /* each round of five shows them all once; two rounds never meet on the same one */
    if (route_passage >= 0) return route_passage;
    int order[2][PS_COUNT], round = leg / PS_COUNT;
    for (int r = 0; r < 2; r++) {
        int which = round - 1 + r;
        u32 rng = hash_u32(seed + (u32)(which + 1) * 60493u) | 1;
        for (int i = 0; i < PS_COUNT; i++) order[r][i] = i;
        for (int i = PS_COUNT - 1; i > 0; i--) { int j = rng_int(&rng, i + 1), t = order[r][i]; order[r][i] = order[r][j]; order[r][j] = t; }
    }
    /* the last place of a round is never touched, so the round before does not depend on the one before it */
    if (round > 0 && order[1][0] == order[0][PS_COUNT - 1]) { int t = order[1][0]; order[1][0] = order[1][1]; order[1][1] = t; }
    return order[1][leg % PS_COUNT];
}
