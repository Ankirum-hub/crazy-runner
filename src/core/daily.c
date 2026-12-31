#include "daily.h"
#include "garage.h"
#include <string.h>

Daily daily;

static const struct { int goal[3]; bool one_run; const char *text; } KIND[DC_COUNT] = { /* the bot earns 480 coins and drives 5.8 km in two minutes */
    [DC_COINS]  = { { 200, 500, 1000 }, false, "COLLECT %d COINS" },
    [DC_SCORE]  = { { 10000, 25000, 50000 }, true, "SCORE %d POINTS" },
    [DC_DIST]   = { { 3000, 6000, 10000 }, true, "DRIVE %d KM" },
    [DC_RAMPS]  = { { 5, 12, 25 }, false, "TAKE %d RAMPS" },
    [DC_UNDER]  = { { 5, 15, 30 }, false, "PASS UNDER %d VEHICLES" },
    [DC_ROOFS]  = { { 500, 1500, 3000 }, false, "DRIVE %d M ON ROOFS" },
    [DC_BOUNCE] = { { 3, 8, 15 }, false, "BOUNCE ON CARS %d TIMES" } };
static const u8 WEEK[7] = { 0, 0, 1, 0, 1, 2, 2 };
static const struct { int coins, wrenches; } PAY[3] = { { 300, 0 }, { 800, 0 }, { 0, 1 } };

/* days since Monday 29 December 1969 */
static int day_number(int day) {
    int y = day / 10000, m = day / 100 % 100, d = day % 100;
    if (m < 3) { y--; m += 12; }
    int n = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 719469 + 3;
    return n < 0 ? 0 : n; /* a console that has lost its clock */
}
int daily_weekday(int day) { return day_number(day) % 7; }
int daily_coins(int weekday) { return PAY[WEEK[weekday]].coins; }
static void shuffle_week(int week, u8 *o) {
    u32 r = hash_u32((u32)week + 1993);
    for (int i = 0; i < DC_COUNT; i++) o[i] = (u8)i;
    for (int i = DC_COUNT - 1; i > 0; i--) {
        r = hash_u32(r + (u32)i);
        int j = (int)(r % (u32)(i + 1));
        u8 t = o[i]; o[i] = o[j]; o[j] = t;
    }
}
Challenge daily_challenge(int day) {
    int n = day_number(day), week = n / 7, at = n % 7;
    u8 now[DC_COUNT], last[DC_COUNT];
    shuffle_week(week, now);
    shuffle_week(week - 1, last); /* only its first two change below, never its Sunday */
    if (now[0] == last[6]) { u8 t = now[0]; now[0] = now[1]; now[1] = t; }
    int k = now[at], l = WEEK[at];
    return (Challenge){ (u8)k, (u8)l, KIND[k].one_run, KIND[k].goal[l], PAY[l].coins, PAY[l].wrenches };
}
void daily_text(const Challenge *c, char *s, size_t n) { snprintf(s, n, KIND[c->kind].text, c->kind == DC_DIST ? c->goal / 1000 : c->goal); }

static int done(const Challenge *c) { return c->one_run ? daily.run > daily.kept ? daily.run : daily.kept : daily.kept + daily.run - daily.banked; }
int daily_progress(void) {
    Challenge c = daily_challenge(daily.day);
    int n = done(&c);
    return daily.given || n > c.goal ? c.goal : n;
}
static void keep(void) {
    Challenge c = daily_challenge(daily.day);
    int n = done(&c);
    daily.kept = n > c.goal ? c.goal : n;
    daily.banked = daily.run;
}
static void new_run(void) {
    daily.run = daily.banked = 0;
    daily.time = daily.dist = daily.metres = daily.reached_at = 0;
    daily.under = daily.reached = false;
    if (daily.next_day && daily.next_day != daily.day) { daily.day = daily.next_day; daily.kept = 0; daily.given = false; } /* also an earlier day, if the clock was wrong */
}
void daily_open(const Game *g, int day) {
    daily.next_day = day;
    if (daily.day != day && (g->demo || g->state == ST_GARAGE || !daily.day)) new_run();
}
void daily_step(Game *g) {
    if (g->demo) return;
    if (g->time < daily.time) { keep(); new_run(); }
    if (!daily.day || g->time == daily.time) return; /* standing still: the pause, the end of the run */
    Challenge c = daily_challenge(daily.day);
    switch (c.kind) {
    case DC_COINS: daily.run = g->coins; break;
    case DC_SCORE: daily.run = g->score; break;
    case DC_DIST: daily.run = (int)g->dist; break;
    case DC_RAMPS: daily.run += (g->events & EV_LAUNCH) != 0; break;
    case DC_UNDER: daily.run += g->under && !daily.under; break;
    case DC_ROOFS: if (g->grounded && !g->on_ramp && g->y > 1.5f) daily.metres += g->dist - daily.dist; daily.run = (int)daily.metres; break;
    case DC_BOUNCE: daily.run += (g->events & EV_STOMP) != 0; break;
    }
    daily.time = g->time; daily.dist = g->dist; daily.under = g->under;
    if (!daily.given && !daily.reached && done(&c) >= c.goal) { daily.reached = true; daily.reached_at = g->time; g->ui_events |= EV_POWER; }
}
bool daily_bank(Game *g) {
    if (g->demo || !daily.day) return false;
    Challenge c = daily_challenge(daily.day);
    int before = daily.kept;
    keep();
    if (daily.given || daily.kept < c.goal) return daily.kept != before;
    daily.given = true;
    int coins = c.coins;
    if (c.wrenches && !garage_add_wrench(c.wrenches)) coins += c.wrenches * WRENCH_PRICE; /* the box is full: what they cost */
    garage.coins = garage.coins > COINS_MAX - coins ? COINS_MAX : garage.coins + coins;
    return true;
}

void daily_reset(void) { memset(&daily, 0, sizeof daily); }
bool daily_read(const char *line) {
    int day, kept, given;
    if (sscanf(line, "daily %d %d %d", &day, &kept, &given) != 3) return false;
    if (day > 0) { daily.day = day; daily.kept = kept < 0 ? 0 : kept; daily.given = given == 1; }
    return true;
}
void daily_write(FILE *f) { if (daily.day) fprintf(f, "daily %d %d %d\n", daily.day, daily.kept, daily.given); }
