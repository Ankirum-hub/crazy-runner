/* Seasons, storms and fireworks: the dates, how often things come, and that lightning never flickers. */
#include "../src/core/places.h"
#include <stdio.h>
static int bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); bad = 1; } } while (0)
int main(void) {
    CHECK(season_of(0) == SEASON_PLAIN && season_of(20260101) == SEASON_PLAIN);
    CHECK(season_of(20260319) == SEASON_PLAIN && season_of(20260320) == SEASON_BLOSSOM && season_of(20260510) == SEASON_BLOSSOM && season_of(20260511) == SEASON_PLAIN);
    CHECK(season_of(20260630) == SEASON_PLAIN && season_of(20260701) == SEASON_FIREWORKS && season_of(20260831) == SEASON_FIREWORKS && season_of(20260901) == SEASON_PLAIN);
    int drawn[3] = { 0 };
    for (unsigned seed = 1; seed <= 4000; seed++) {
        drawn[route_season(seed, 20260115)]++;
        CHECK(route_season(seed, 20260401) == SEASON_BLOSSOM && route_season(seed, 20260801) == SEASON_FIREWORKS && route_season(seed, 0) == SEASON_PLAIN);
    }
    CHECK(drawn[SEASON_BLOSSOM] > 400 && drawn[SEASON_BLOSSOM] < 600 && drawn[SEASON_FIREWORKS] > 400 && drawn[SEASON_FIREWORKS] < 600);
    float closest = 1e6f; int strikes = 0;
    for (unsigned seed = 1; seed <= 200; seed++) {
        float last = -1e6f, before = 0;
        for (int i = 0; i < 60 * 600; i++) {
            float t = (float)i / 60, f = 0;
            Strike s;
            if (storm_strike(seed, t, &s)) {
                f = storm_flash(&s);
                CHECK(s.age >= 0 && s.delay > 0 && f >= 0 && f <= 1 && s.side >= -1 && s.side <= 1.01f);
                if (t - s.age > last + 0.1f) { if (t - s.age - last < closest) closest = t - s.age - last; last = t - s.age; strikes++; CHECK(before < 0.01f); }
            }
            before = f;
        }
    }
    CHECK(closest > 2.5f);
    int storm = 0, mist = 0, fire = 0, legs = 0;
    for (unsigned seed = 1; seed <= 500; seed++) {
        CHECK(route_air(seed, 0, route_stop(seed, 0)) == AIR_PLAIN && route_fireworks(seed, 0, route_stop(seed, 0), SEASON_FIREWORKS) && !route_fireworks(seed, 0, route_stop(seed, 0), SEASON_PLAIN));
        for (int leg = 0; leg < 20; leg++, legs++) {
            Stop s = route_stop(seed, leg);
            Air a = route_air(seed, leg, s);
            storm += a == AIR_THUNDER; mist += a == AIR_MIST; fire += route_fireworks(seed, leg, s, SEASON_FIREWORKS);
            CHECK(a != AIR_THUNDER || (s.time == TM_STORM && !place_snowy(s.place)));
            CHECK(a != AIR_MIST || s.time != TM_STORM);
        }
    }
    CHECK(storm > 0 && mist > 0 && fire > 0);
    printf("sky: lightning every %.1f s, never closer than %.1f s; of 100 places: %d thunderstorms, %d in the mist, %d with fireworks in summer%s\n",
           200 * 600.0 / strikes, closest, storm * 100 / legs, mist * 100 / legs, fire * 100 / legs, bad ? "" : ": OK");
    return bad;
}
