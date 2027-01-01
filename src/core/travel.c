#include "game.h"
#include "stamps.h"
#include <string.h>

/* ---- the book ---- */
static u32 book, saved;
int stamps_count(void) { int n = 0; for (int i = 0; i < PL_COUNT; i++) n += (int)(book >> i & 1); return n; }
bool stamps_has(int place) { return place >= 0 && place < PL_COUNT && (book >> place & 1); }
bool stamps_full(void) { return stamps_count() == PL_COUNT; }
bool stamps_give(int place) {
    if (place < 0 || place >= PL_COUNT || stamps_has(place)) return false;
    book |= 1u << place;
    return true;
}
bool stamps_bank(void) { bool more = book != saved; saved = book; return more; }
void stamps_reset(void) { book = saved = 0; }
bool stamps_read(const char *line) {
    char key[32];
    if (sscanf(line, "stamp %31s", key) != 1) return false;
    for (int i = 0; i < PL_COUNT; i++) if (!strcmp(place_key(i), key)) saved = book |= 1u << i;
    return true;
}
void stamps_write(FILE *f) { for (int i = 0; i < PL_COUNT; i++) if (stamps_has(i)) fprintf(f, "stamp %s\n", place_key(i)); }

/* ---- the way ---- */
void travel_begin(Game *g) { g->travel = (Travel){ .round = -1, .asked = -1, .leg = -1, .stamp_at = -1 }; }
static int place_at(const Game *g, int leg) {
    const Travel *t = &g->travel;
    if (t->round >= 0 && leg / PL_COUNT == t->round) return t->order[leg % PL_COUNT];
    return t->round > 0 && leg == t->round * PL_COUNT - 1 ? t->before : route_stop(g->route, leg).place;
}
Stop travel_stop(const Game *g, int leg) {
    const Travel *t = &g->travel;
    Stop s = route_stop(g->route, leg);
    if (leg <= 0 || t->round < 0 || route_place >= 0) return s;
    s.place = (u8)place_at(g, leg);
    if (route_time < 0) s.time = (u8)route_hour(g->route, leg, s.place, place_at(g, leg - 1));
    return s;
}
int travel_offer(Game *g, int leg) {
    Travel *t = &g->travel;
    int at = leg % PL_COUNT, found[PL_COUNT], n = 0, fresh = 0;
    if (g->demo || t->exits++ % 2 || t->asked == leg + 1 || route_place >= 0) return 0;
    for (int k = at + 2; k < PL_COUNT; k++) { /* what is left of the round, places without a stamp first */
        int p = travel_stop(g, leg - at + k).place;
        if (stamps_has(p)) { if (!fresh) found[n++] = p; continue; }
        if (!fresh) { fresh = 1; n = 0; }
        found[n++] = p;
    }
    if (!n) { t->exits--; return 0; } /* Tokyo comes next, or a single place is left: the fork waits for the next exit */
    t->asked = leg + 1;
    return found[hash_u32(g->route + (u32)leg * 6151u) % (u32)n];
}
void travel_take(Game *g, int leg, int place) {
    Travel *t = &g->travel;
    int at = leg % PL_COUNT;
    if (t->round != leg / PL_COUNT) {
        u8 order[PL_COUNT], before = (u8)(leg > at ? place_at(g, leg - at - 1) : PL_TOKYO);
        for (int k = 0; k < PL_COUNT; k++) order[k] = (u8)place_at(g, leg - at + k);
        memcpy(t->order, order, sizeof order);
        t->before = before;
        t->round = leg / PL_COUNT;
    }
    for (int k = at + 2; k < PL_COUNT; k++)
        if (t->order[k] == place) { t->order[k] = t->order[at + 1]; t->order[at + 1] = (u8)place; return; }
}
void travel_step(Game *g) {
    Travel *t = &g->travel;
    if (g->demo || g->state != ST_PLAY || g->exit.state == EX_ON || g->time < 6) return; /* the run has to start first */
    int seg = (int)(g->dist / SEG_LEN) - g->exit.shift, leg = route_leg(seg);
    if (leg == t->leg || route_at(seg) < 8) return; /* once the car is out of the tunnel */
    for (int i = 0; i < MAX_SITE; i++) if (g->site[i].on && g->site[i].what == SITE_TOLL && !g->site[i].passed) return; /* the lanes of a toll gate first */
    t->leg = leg;
    int place = travel_stop(g, leg).place;
    if (!stamps_give(place)) return;
    t->stamp = place; t->stamp_at = g->time; t->stamps++;
    g->events |= EV_STAMP;
}
