#include "career.h"
#include "garage.h"
#include "daily.h"
#include "places.h"
#include "stamps.h"
#include <math.h>
#include <string.h>

Career career;

/* The bot earns 480 coins and drives 5.8 km in two minutes. more: what is still missing, at the end of a run. */
static const struct { const char *key; int goal[3]; bool one_run; const char *text, *more; } KIND[MK_COUNT] = {
    [MK_JUMP]   = { "jump",   { 5, 12, 25 },         false, "JUMP OVER %d CARS",           "%d MORE CAR%s TO JUMP OVER" },
    [MK_UNDER]  = { "under",  { 4, 10, 20 },         false, "PASS UNDER %d VEHICLES",      "%d MORE VEHICLE%s TO PASS UNDER" },
    [MK_BOUNCE] = { "bounce", { 2, 5, 10 },          false, "BOUNCE ON CARS %d TIMES",     "%d MORE BOUNCE%s ON A CAR" },
    [MK_RAMPS]  = { "ramps",  { 3, 8, 15 },          false, "TAKE %d RAMPS",               "%d MORE RAMP%s" },
    [MK_ROOFS]  = { "roofs",  { 300, 800, 2000 },    false, "DRIVE %d M ON ROOFS",         "%d M MORE ON ROOFS" },
    [MK_COINS]  = { "coins",  { 100, 250, 500 },     true,  "%d COINS IN ONE RUN",         "%d MORE COIN%s IN ONE RUN" },
    [MK_SCORE]  = { "score",  { 5000, 15000, 40000 }, true, "%d POINTS IN ONE RUN",        "%d MORE POINT%s IN ONE RUN" },
    [MK_DIST]   = { "dist",   { 2000, 5000, 9000 },  true,  "DRIVE %d KM IN ONE RUN",      "%d M MORE IN ONE RUN" },
    [MK_CLEAN]  = { "clean",  { 1000, 3000, 5000 },  true,  "%d KM WITHOUT A SCRAPE",      "%d M MORE WITHOUT A SCRAPE" },
    [MK_SPEED]  = { "speed",  { 180, 240, 300 },     true,  "REACH %d KM/H",               "ONLY %d KM/H MISSING" },
    [MK_BONUS]  = { "bonus",  { 2, 5, 10 },          false, "GET %d MAGNETS OR TURBOS",    "%d MORE MAGNET%s OR TURBO" },
    [MK_POLICE] = { "police", { 1, 2, 4 },           false, "ESCAPE THE POLICE: %d",       "%d MORE ESCAPE%s FROM THE POLICE" },
    [MK_REACH]  = { "reach",  { 1, 1, 1 },           true,  "REACH %s",                    "%s WAS %d M AWAY" },
    [MK_TAXI]   = { "taxi",   { 3, 6, 12 },          false, "JUMP OVER %d TAXIS",          "%d MORE TAXI%s TO JUMP OVER" },
    [MK_EXIT]   = { "exit",   { 1, 3, 6 },           false, "TAKE %d EXITS",               "%d MORE EXIT%s TO TAKE" } };
/* the names written on missions; a place without a name is never asked for. Every run starts in Tokyo */
static const char *const PLACE[PL_COUNT] = { [PL_COUNTRY] = "THE COUNTRYSIDE", [PL_FUJI] = "MOUNT FUJI", [PL_TOWN] = "THE SMALL TOWN", [PL_HOKKAIDO] = "HOKKAIDO", [PL_OSAKA] = "OSAKA",
    [PL_SEA] = "THE INLAND SEA", [PL_ITO] = "ITO", [PL_KYOTO] = "KYOTO",
    [PL_HIMEJI] = "HIMEJI", [PL_NAGOYA] = "NAGOYA", [PL_MORIOKA] = "MORIOKA", [PL_HAKODATE] = "HAKODATE", [PL_AOMORI] = "AOMORI", [PL_SHIRAKAWA] = "SHIRAKAWA-GO", [PL_HARUNA] = "MOUNT HARUNA",
    [PL_SHIKOKU] = "SHIKOKU", [PL_FUKUOKA] = "FUKUOKA", [PL_NAGASAKI] = "NAGASAKI", [PL_KAGOSHIMA] = "KAGOSHIMA", [PL_OKINAWA] = "OKINAWA", [PL_YOKOHAMA] = "YOKOHAMA", [PL_WANGAN] = "THE WANGAN", [PL_HAMAMATSU] = "HAMAMATSU" };

const Rank RANK[RANKS] = {
    { "ROOKIE", 0, 0, 0 }, { "SUNDAY DRIVER", 3, 300, 0 }, { "COMMUTER", 8, 0, 1 }, { "CITY CRUISER", 15, 800, 0 }, { "NIGHT OWL", 25, 0, 2 },
    { "HIGHWAY RUNNER", 40, 2000, 0 }, { "DRIFT ACE", 60, 0, 3 }, { "MIDNIGHT RACER", 85, 4000, 0 }, { "TOUGE MASTER", 115, 0, 5 }, { "LEGEND OF THE PASS", 150, 10000, 0 } };
static const u8 LEVEL[RANKS][MISSIONS] = { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 1 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 }, { 1, 1, 2 }, { 1, 2, 2 } }; /* how hard the three are */
static const int PAY[3] = { 100, 200, 400 };

static bool exists(int kind) { /* some come from other parts of the game: they appear here with them */
#ifndef TAXI_TURN
    if (kind == MK_TAXI) return false;
#endif
#ifndef CR_EXITS_H
    if (kind == MK_EXIT) return false;
#endif
    return kind < MK_COUNT;
}
int mission_goal(const Mission *m) { return KIND[m->kind].goal[m->level]; }
bool mission_one_run(const Mission *m) { return KIND[m->kind].one_run; }
int mission_coins(int level) { return PAY[level]; }
int mission_done(const Mission *m, bool run) {
    int goal = mission_goal(m);
    float v = run && KIND[m->kind].one_run ? m->run : m->kept;
    return v >= (float)goal ? goal : v < 0 ? 0 : (int)v;
}
static const char *s_of(int n) { return n == 1 ? "" : "S"; }
void mission_text(const Mission *m, char *s, size_t n) {
    int goal = mission_goal(m);
    if (m->kind == MK_REACH) snprintf(s, n, KIND[m->kind].text, PLACE[m->place]);
    else if (m->kind == MK_EXIT && goal == 1) snprintf(s, n, "TAKE AN EXIT");
    else if (m->kind == MK_POLICE) { if (goal == 1) snprintf(s, n, "ESCAPE THE POLICE"); else snprintf(s, n, "ESCAPE THE POLICE %d TIMES", goal); }
    else snprintf(s, n, KIND[m->kind].text, m->kind == MK_DIST || m->kind == MK_CLEAN ? goal / 1000 : goal);
}
static float reach_way(const Mission *m) { /* metres from the start of the run to that place, 0 = nobody knows */
    return route_wish_leg > 0 && route_wish_place == m->place ? (float)((career.reach ? career.reach : route_wish_leg) * LEG_LEN) * SEG_LEN : 0;
}
float mission_part(const Mission *m, bool run) {
    if (m->kind != MK_REACH) return (float)mission_done(m, run) / (float)mission_goal(m);
    float way = run ? reach_way(m) : 0;
    return way <= 0 ? 0 : career.way >= way ? 1 : career.way / way;
}
void mission_count(const Mission *m, bool run, char *s, size_t n) {
    int d = mission_done(m, run), goal = mission_goal(m);
    if (m->kind == MK_REACH) {
        int left = run ? (int)(reach_way(m) - career.way) + 99 : 0;
        s[0] = 0;
        if (left >= 100) snprintf(s, n, "%d.%d KM LEFT", left / 1000, left / 100 % 10);
    }
    else if (m->kind == MK_DIST || m->kind == MK_CLEAN) snprintf(s, n, "%d.%d / %d", d / 1000, d / 100 % 10, goal / 1000);
    else snprintf(s, n, "%d / %d", d, goal);
}

/* ---- drawing a mission ---- */
static int absolute(int kind, const Game *g) { /* what a goal in one run counts */
    return kind == MK_COINS ? g->coins : kind == MK_SCORE ? g->score : kind == MK_DIST ? (int)g->dist : kind == MK_CLEAN ? (int)career.clean : 0;
}
static bool taken(int kind, int slot) {
    for (int i = 0; i < MISSIONS; i++) if (career.m[i].kind == kind && (i == slot || career.ready)) return true;
    return false;
}
static int here(const Game *g) { /* the leg of the road the car is on */
    int seg = (int)(g->dist / SEG_LEN);
#ifdef CR_EXITS_H
    seg -= g->exit.shift; /* a detour does not bring the next place nearer */
#endif
    return route_leg(seg);
}
static int place_on(const Game *g, int leg) { return travel_stop(g, leg).place; }
/* running: in the middle of a run; it counts from there */
static void draw(int slot, const Game *g, bool running) {
    int level = LEVEL[career.rank][slot], kind;
    career.rng = hash_u32(career.rng + (g ? g->rng : 0) + (u32)career.done + 1) | 1;
    do kind = rng_int(&career.rng, MK_COUNT); while (!exists(kind) || taken(kind, slot) || (running && kind == MK_SPEED)); /* it may already be going that fast */
    Mission m = { (u8)kind, (u8)level, 0, 0, 0, running ? (float)absolute(kind, g) : 0 };
    if (kind == MK_REACH) {
        int now = running ? place_on(g, here(g)) : PL_TOKYO;
        do m.place = (u8)rng_int(&career.rng, PL_COUNT); while (!PLACE[m.place] || m.place == now);
    }
    career.m[slot] = m;
}
static void begin(void) { /* the first three are always the same, easy, and show three sides of the game */
    if (career.ready) return;
    career.m[0] = (Mission){ .kind = MK_JUMP };
    career.m[1] = (Mission){ .kind = MK_DIST };
    career.m[2] = (Mission){ .kind = MK_RAMPS };
    career.ready = true;
}

/* ---- a run ---- */
static void wish(void) { /* a place that a mission asks for comes early in the run */
    route_wish_leg = 0;
    for (int i = 0; i < MISSIONS; i++) if (career.m[i].kind == MK_REACH) { route_wish_place = career.m[i].place; route_wish_leg = career.m[i].level + 1; }
}
static void new_run(void) {
    begin();
    for (int i = 0; i < MISSIONS; i++) career.m[i].run = career.m[i].base = 0;
    career.run_done = career.run_coins = career.run_rank = career.n_news = 0;
    career.news_left = career.time = career.dist = career.t = career.police = career.magnet = career.turbo = career.clean = career.way = 0;
#ifdef CR_TURBO_KEY
    career.turbos = 0;
#endif
    career.under = false;
    career.leg = -1; career.exits = career.reach = 0;
    wish();
}
static void pay(int coins, int wrenches) {
    if (wrenches && !garage_add_wrench(wrenches)) coins += wrenches * WRENCH_PRICE; /* the box is full: what they cost */
    garage.coins = garage.coins > COINS_MAX - coins ? COINS_MAX : garage.coins + coins;
}
static void tell(CareerNews n) {
    if (career.n_news >= NEWS_MAX) return;
    if (!career.n_news) career.news_left = NEWS_TIME;
    career.news[career.n_news++] = n;
}
static void finish(int slot, Game *g) {
    Mission m = career.m[slot];
    int coins = mission_coins(m.level);
    pay(coins, 0);
    career.done++; career.run_done++;
    career.run_coins += coins;
    career.stars += mission_stars(m.level);
    tell((CareerNews){ false, m, 0 });
    while (career.rank + 1 < RANKS && career.stars >= RANK[career.rank + 1].stars) {
        const Rank *r = &RANK[++career.rank];
        pay(r->coins, r->wrenches);
        career.run_rank = career.rank;
        tell((CareerNews){ true, m, career.rank });
    }
    draw(slot, g, true);
    career.dirty = true;
    g->ui_events |= EV_POWER;
}
static bool blocked_news(const Game *g) { return (daily.reached && g->time < daily.reached_at + 3) || travel_shows(&g->travel, g->time); } /* the challenge of the day and a new stamp speak first */
const CareerNews *career_news(void) { return career.n_news ? &career.news[0] : NULL; }
int career_turn(const Game *g) {
    int k = (int)(g->time / 4) % (MISSIONS + 1) - 1;
    return k < 0 && !daily.day ? 0 : k;
}

void career_step(Game *g) {
    if (g->demo) { begin(); return; }
    if (g->time < career.time || !career.ready) new_run();
    if (g->time == career.time) return; /* standing still: the pause, the end of the run */
    if (career.time == 0) wish();
    const float dt = g->time - career.time, ds = g->dist - career.dist;
    int add[MK_COUNT] = { 0 };
    float metres = g->grounded && !g->on_ramp && g->y > 1.5f ? ds : 0; /* on roofs */
    if (career.t > 0) for (int i = 0; i < MAX_OB; i++) { /* low vehicles that have just gone by below the car */
        const Obstacle *o = &g->ob[i];
        if (o->type != OB_SEDAN || o->fly > 0 || g->y < 0.6f || o->s <= career.t || o->s > g->t) continue;
        const Shape *k = obstacle_shape(o);
        if (k->hl < 1 || fabsf(o->x - g->x) >= k->hw + PLAYER_HW) continue; /* a crate is not a car */
        add[MK_JUMP]++;
#ifdef TAXI_TURN
        add[MK_TAXI] += o->kind == K_TAXI;
#endif
    }
    add[MK_UNDER] = g->under && !career.under;
    add[MK_BOUNCE] = (g->events & EV_STOMP) != 0;
    add[MK_RAMPS] = (g->events & EV_LAUNCH) != 0;
#ifdef CR_TURBO_KEY
    add[MK_BONUS] = (g->magnet > career.magnet) + (g->turbos > career.turbos); /* picked up, not launched */
    career.turbos = g->turbos;
#else
    add[MK_BONUS] = (g->magnet > career.magnet) + (g->turbo > career.turbo);
#endif
    add[MK_POLICE] = career.police > 0 && g->police <= 0 && g->state == ST_PLAY;
#ifdef CR_EXITS_H
    add[MK_EXIT] = g->exit.taken - career.exits;
    career.exits = g->exit.taken;
#endif
    career.clean = g->events & EV_SCRAPE ? 0 : career.clean + ds;
    if (g->events & EV_SCRAPE) for (int i = 0; i < MISSIONS; i++) if (career.m[i].kind == MK_CLEAN) career.m[i].base = 0;
    int leg = here(g), place = leg != career.leg ? place_on(g, leg) : -1; /* arriving somewhere */
    if (route_wish_leg > 0 && (place >= 0 || add[MK_EXIT] || !career.reach)) /* an exit to choose may have moved the place a mission waits for */
        for (int l = leg; l < PL_COUNT; l++) if (place_on(g, l) == route_wish_place) { career.reach = l; break; }
    career.leg = leg;
    career.way = g->dist;
#ifdef CR_EXITS_H
    career.way -= (float)g->exit.shift * SEG_LEN;
#endif
    if (career.n_news && !blocked_news(g) && (career.news_left -= dt) <= 0) {
        memmove(career.news, career.news + 1, sizeof career.news[0] * (size_t)--career.n_news);
        career.news_left = NEWS_TIME;
    }
    career.time = g->time; career.dist = g->dist; career.t = g->t; career.police = g->police; career.magnet = g->magnet; career.turbo = g->turbo; career.under = g->under;
    for (int i = 0; i < MISSIONS; i++) {
        Mission *m = &career.m[i];
        if (KIND[m->kind].one_run) {
            m->run = m->kind == MK_SPEED ? fmaxf(m->run, game_velocity(g) * 3.6f) : m->kind == MK_REACH ? (float)(place == m->place) : (float)absolute(m->kind, g) - m->base;
            if (m->run > m->kept) { m->kept = m->run; career.dirty = true; }
            if (m->run >= (float)mission_goal(m)) finish(i, g);
        } else {
            float more = m->kind == MK_ROOFS ? metres : (float)add[m->kind];
            if (more <= 0) continue;
            m->kept += more;
            career.dirty = true;
            if (m->kept >= (float)mission_goal(m)) finish(i, g);
        }
    }
}

/* ---- what is nearest ---- */
static void offer(Goal *out, int *n, int max, const Goal *q) {
    int at = *n;
    while (at > 0 && out[at - 1].part < q->part) at--;
    if (at >= max) return;
    if (*n < max) ++*n;
    memmove(out + at + 1, out + at, sizeof *out * (size_t)(*n - 1 - at));
    out[at] = *q;
}
static float part_of(float a, float b) { return b <= 0 || a <= 0 ? 0 : a >= b ? 1 : a / b; }
int career_goals(const Game *g, Goal *out, int max) {
    int n = 0;
    Goal q;
#define OFFER(p, ...) do { q.part = (p); snprintf(q.text, sizeof q.text, __VA_ARGS__); offer(out, &n, max, &q); } while (0)
    if (!g->new_best && g->best > g->score) { int k = g->best - g->score; OFFER(part_of((float)g->score, (float)g->best), "%d POINT%s TO YOUR BEST SCORE", k, s_of(k)); }
    for (int i = 0; i < MISSIONS && career.ready; i++) {
        const Mission *m = &career.m[i];
        const int goal = mission_goal(m), left = goal - mission_done(m, true);
        const char *more = KIND[m->kind].more;
        char s[56];
        float part = part_of((float)mission_done(m, true), (float)goal);
        if (m->kind == MK_REACH) {
            float way = reach_way(m), at = career.way;
            if (at >= way) continue; /* nobody knows how far it is */
            part = part_of(at, way);
            snprintf(s, sizeof s, more, PLACE[m->place], (int)(way - at) + 1);
        } else {
            if (m->kind == MK_SPEED) part = part_of(m->run - 100, (float)goal - 100); /* every run starts at 100 km/h */
            snprintf(s, sizeof s, more, left, s_of(left));
        }
        OFFER(part, "MISSION: %s", s);
    }
    if (career.rank + 1 < RANKS) {
        const Rank *r = &RANK[career.rank + 1];
        int k = r->stars - career.stars, from = RANK[career.rank].stars;
        OFFER(part_of((float)(career.stars - from), (float)(r->stars - from)), "%d STAR%s TO THE RANK %s", k, s_of(k), r->name);
    }
    int car = garage_goal();
    if (car >= 0) { int k = CARS[car].price - garage.coins; OFFER(part_of((float)garage.coins, (float)CARS[car].price), "%d MORE COIN%s FOR THE %s %s", k, s_of(k), CARS[car].brand, CARS[car].model); }
    int next = garage_next_milestone(), from = next - garage_milestone(0); /* they are evenly spaced */
    OFFER(part_of((float)(garage.total - from), (float)(next - from)), "NEXT WRENCH IN %d POINTS", next - garage.total);
    if (!g->word_done && !g->won && g->letters > 0) { int k = LETTERS_LEN - g->letters; OFFER(part_of((float)g->letters, LETTERS_LEN), "%d MORE LETTER%s FOR A WRENCH", k, s_of(k)); }
    if (daily.day && !daily.given && !daily.reached) {
        Challenge c = daily_challenge(daily.day);
        char s[40];
        daily_text(&c, s, sizeof s);
        OFFER(part_of((float)daily_progress(), (float)c.goal), "TODAY: %s, %d%% DONE", s, daily_progress() * 100 / c.goal);
    }
    if (!stamps_full()) { int k = PL_COUNT - stamps_count(); OFFER(part_of((float)stamps_count(), PL_COUNT), "%d STAMP%s TO THE CAPYBARA VAN", k, s_of(k)); }
#undef OFFER
    return n;
}

/* ---- the save ---- */
bool career_bank(void) { bool d = career.dirty; career.dirty = false; return d; }
void career_reset(void) { memset(&career, 0, sizeof career); career.rng = 1993; route_wish_leg = 0; begin(); }
bool career_read(const char *line) {
    char key[16];
    int slot, level, kept, place;
    unsigned rng;
    /* not "career": the lines of the cars begin with "car" */
    if (sscanf(line, "pilot %d %d %d %u", &slot, &level, &kept, &rng) == 4) {
        career.stars = slot < 0 ? 0 : slot; career.done = kept < 0 ? 0 : kept; career.rng = rng;
        career.rank = level < 0 ? 0 : level >= RANKS ? RANKS - 1 : level;
        return true;
    }
    if (sscanf(line, "mission %d %15s %d %d %d", &slot, key, &level, &kept, &place) != 5) return false;
    if (slot < 0 || slot >= MISSIONS || level < 0 || level > 2 || place < 0 || place >= PL_COUNT) return true;
    for (int k = 0; k < MK_COUNT; k++)
        if (!strcmp(key, KIND[k].key) && exists(k) && (k != MK_REACH || PLACE[place])) {
            Mission m = { (u8)k, (u8)level, (u8)place, (float)(kept < 0 ? 0 : kept), 0, 0 };
            if (m.kept >= (float)mission_goal(&m)) m.kept = (float)mission_goal(&m) - 1; /* a file written by hand */
            career.m[slot] = m;
        }
    return true;
}
void career_write(FILE *f) {
    fprintf(f, "pilot %d %d %d %u\n", career.stars, career.rank, career.done, (unsigned)career.rng);
    for (int i = 0; i < MISSIONS; i++) { const Mission *m = &career.m[i]; fprintf(f, "mission %d %s %d %d %d\n", i, KIND[m->kind].key, m->level, (int)m->kept, m->place); }
}
