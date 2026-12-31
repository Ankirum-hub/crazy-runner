/* The capsule machine of the garage: rules, included by garage.c. A capsule is won with the coins picked up on the road, never
 * bought; it holds something the player does not have yet, or coins once nothing is left to win. */
#define CAPSULE_FIRST 500    /* coins on the road for the first one */
#define CAPSULE_STEP 250     /* and so many more for each one after it */
#define CAPSULE_LAST 3250    /* never more than this */

/* MERGE: the prizes are the rims and lucky charms of the tuning branch, which owns the list and the save. Its garage_prize_*
 * functions replace the ones between these two marks, together with the "prizes" line of the save. */
static const char *const PRIZE[11][2] = { { "LUCKY CHARM", "MANEKI-NEKO" }, { "LUCKY CHARM", "DARUMA" }, { "LUCKY CHARM", "TRAFFIC SAFETY" }, { "LUCKY CHARM", "SAKURA" }, { "LUCKY CHARM", "KOI" },
    { "LUCKY CHARM", "TANUKI" }, { "RIMS", "GOLD MESH" }, { "RIMS", "WHITE FIVE" }, { "RIMS", "DEEP DISH" }, { "RIMS", "TURBINE" }, { "RIMS", "SAKURA" } };
int garage_prize_count(void) { return 11; }
bool garage_prize_owned(int i) { return garage.prizes >> i & 1; }
void garage_prize_give(int i) { garage.prizes |= 1u << i; }
const char *garage_prize_kind(int i) { return PRIZE[i][0]; }
const char *garage_prize_name(int i) { return PRIZE[i][1]; }
/* MERGE: end */

int garage_prizes_owned(void) {
    int n = 0;
    for (int i = 0; i < garage_prize_count(); i++) n += garage_prize_owned(i);
    return n;
}
int garage_capsule_price(void) {
    int p = garage.capsules_won < 100 ? CAPSULE_FIRST + CAPSULE_STEP * garage.capsules_won : CAPSULE_LAST;
    return p < CAPSULE_LAST ? p : CAPSULE_LAST;
}
static void earn_capsules(int coins) { /* a long run can bring several */
    garage.capsule_coins += coins;
    while (garage.capsule_coins >= garage_capsule_price() && garage.capsules < CAPSULE_MAX) {
        garage.capsule_coins -= garage_capsule_price();
        garage.capsules++;
        garage.capsules_won++;
    }
    if (garage.capsule_coins > garage_capsule_price()) garage.capsule_coins = garage_capsule_price(); /* the box is full */
}
float garage_opening(const Game *g) { return garage.opened ? g->state_time - garage.opened_at : -1; }
/* The prize belongs to the player at once, whatever happens during the show. */
static int open_capsule(Game *g) {
    if (garage.opened && garage_opening(g) < CAPSULE_SHOW) { garage.opened_at = g->state_time - CAPSULE_SHOW - 0.01f; return 0; } /* the show is cut short */
    if (garage.capsules <= 0) { g->ui_events |= EV_POWER_END; return 0; }
    int left = garage_prize_count() - garage_prizes_owned();
    garage.capsules--;
    garage.prize = -1;
    if (left > 0) {
        int n = (int)(rng_next(&g->rng) % (u32)left);
        for (int i = 0; i < garage_prize_count(); i++) if (!garage_prize_owned(i) && n-- == 0) { garage.prize = i; break; }
        garage_prize_give(garage.prize);
    } else garage.coins = garage.coins > COINS_MAX - CAPSULE_COINS ? COINS_MAX : garage.coins + CAPSULE_COINS;
    garage.opened = true;
    garage.cheered = false;
    garage.opened_at = g->state_time;
    g->ui_events |= EV_FLAT;
    return GR_SAVE;
}
static int gacha_act(Game *g, int action) {
    switch (action) {
    case GA_NONE: /* asked at every step: the sound of the prize, when the capsule opens */
        if (garage.opened && !garage.cheered && garage_opening(g) >= CAPSULE_SHOW) { garage.cheered = true; g->ui_events |= garage.prize < 0 ? EV_COIN : EV_POWER; }
        return 0;
    case GA_OK: return open_capsule(g);
    case GA_BACK: case GA_SWAP:
        garage.gacha = garage.opened = false;
        show(g, garage.shown);
        g->ui_events |= EV_FLAT;
        return 0;
    default: return 0;
    }
}
