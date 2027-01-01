#include "places.h"
#include "road.h"

int route_place = -1, route_time = -1, route_passage = -1, route_air_only = -1;
int route_wish_place, route_wish_leg;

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
    if (leg < PL_COUNT && route_wish_leg > 0 && route_wish_leg < PL_COUNT)
        for (int i = 1; i < PL_COUNT; i++) if (order[i] == route_wish_place) { order[i] = order[route_wish_leg]; order[route_wish_leg] = (u8)route_wish_place; break; }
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

/* ---- seasons, storms, mist: a new place only needs its line here */
enum { T_HILLS = 1 /* mist */, T_SNOW = 2, T_SEA_LEFT = 4 };
static const u8 TRAIT[PL_COUNT] = {
    [PL_COUNTRY] = T_HILLS, [PL_FUJI] = T_HILLS, [PL_HOKKAIDO] = T_SNOW, [PL_SEA] = T_SEA_LEFT, [PL_ITO] = T_SEA_LEFT, [PL_KYOTO] = T_HILLS,
    [PL_MORIOKA] = T_HILLS | T_SNOW, [PL_HAKODATE] = T_SNOW | T_SEA_LEFT, [PL_SHIRAKAWA] = T_HILLS | T_SNOW, [PL_HARUNA] = T_HILLS,
    [PL_SHIKOKU] = T_HILLS | T_SEA_LEFT, [PL_FUKUOKA] = T_SEA_LEFT, [PL_NAGASAKI] = T_SEA_LEFT, [PL_KAGOSHIMA] = T_SEA_LEFT, [PL_OKINAWA] = T_SEA_LEFT,
    [PL_YOKOHAMA] = T_SEA_LEFT, [PL_HAMAMATSU] = T_SEA_LEFT,
};
bool place_snowy(int place) { return TRAIT[place] & T_SNOW; }
bool place_sea_left(int place) { return TRAIT[place] & T_SEA_LEFT; }

Season season_of(int day) {
    int d = day % 10000;
    return d >= 320 && d <= 510 ? SEASON_BLOSSOM : d >= 701 && d <= 831 ? SEASON_FIREWORKS : SEASON_PLAIN;
}
Season route_season(u32 seed, int day) {
    Season s = season_of(day);
    u32 dice = hash_u32(seed * 41u + 977u);
    return s == SEASON_PLAIN && day > 0 && dice % 4 == 0 ? (dice >> 8 & 1 ? SEASON_BLOSSOM : SEASON_FIREWORKS) : s;
}
Air route_air(u32 seed, int leg, Stop s) {
    if (route_air_only >= 0) return (Air)route_air_only;
    u32 dice = hash_u32(seed * 17u + (u32)leg * 6151u);
    if (s.time == TM_STORM) return !place_snowy(s.place) && dice % 5 < 3 ? AIR_THUNDER : AIR_PLAIN;
    return leg > 0 && (TRAIT[s.place] & T_HILLS) && dice % 5 < 2 ? AIR_MIST : AIR_PLAIN;
}
bool route_fireworks(u32 seed, int leg, Stop s, Season season) { /* the first leg always has them */
    return season == SEASON_FIREWORKS && (s.time == TM_NIGHT || s.time == TM_DUSK) && route_air(seed, leg, s) == AIR_PLAIN &&
           hash_u32(seed * 13u + (u32)leg * 3571u) % 3 * (u32)(leg > 0) < 2;
}
bool storm_strike(u32 seed, float time, Strike *s) {
    enum { GAP = 6 }; /* one chance in each period */
    int n = (int)(time / GAP);
    for (int k = 0; k < 2 && n >= 0; k++, n--) {
        u32 q = hash_u32(seed * 29u + (u32)n * 4957u);
        float at = (float)n * GAP + 0.3f + 3.2f * (float)(q >> 4 & 255) / 255;
        if (q % 4 == 0 || at > time) continue;
        *s = (Strike){ time - at, (float)(q >> 12 & 255) / 127.5f - 1, 0.7f + 1.9f * (float)(q >> 20 & 63) / 63, q };
        return s->age < 6;
    }
    return false;
}
float storm_flash(const Strike *s) {
    if (s->age < 0.05f) return s->age / 0.05f;
    float f = 1 - (s->age - 0.05f) / 0.75f;
    return f > 0 ? f * f : 0;
}
Firework firework_shell(u32 seed, float time, int back) {
    int n = (int)(time / SHELL_GAP) - back;
    u32 q = hash_u32(seed * 37u + (u32)n * 7307u);
    if (n < 0) return (Firework){ 1e6f, 0, 0, 0 };
    return (Firework){ time - (float)n * SHELL_GAP - 0.5f * (float)(q & 63) / 63, (float)(q >> 6 & 255) / 127.5f - 1, (float)(q >> 14 & 127) / 127, q };
}
