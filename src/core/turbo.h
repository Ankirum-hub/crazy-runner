/* Part of game.c, in the version for testing only (CR_TURBO_KEY, see game.h): the turbo is kept and the player launches it with Y.
 * Nothing changes in what it does. One at a time in reserve: another one picked up before it is used gives SPARE_COINS. The
 * full tank of a rest area waits for its turn instead. Drawing is in turbo_view.h. */
#define TURBO_BUFFER 0.25f    /* seconds: a press at the very end of a turbo launches the next one */

static void turbo_ready(Game *g) { g->stock = true; g->stock_at = g->time; g->turbos++; }
static int turbo_keep(Game *g) { /* what to say */
    if (!g->stock) { turbo_ready(g); return PW_STOCK; }
    g->turbos++;
    g->coins += SPARE_COINS;
    return PW_SPARE;
}
static void turbo_step(Game *g, const Input *in, float dt) {
    if (g->fuel && !g->stock) { g->fuel = false; turbo_ready(g); }
    g->turbo_buffer = in->turbo ? TURBO_BUFFER : g->turbo_buffer - dt;
    if (g->turbo_buffer <= 0 || !g->stock || g->turbo > 0) return; /* never wasted on a turbo that is running */
    g->stock = false;
    g->turbo_buffer = 0;
    g->launched++;
    g->turbo = game_turbo_time(g); g->life = 1;
    g->events |= EV_POWER;
    g->popup = 1.4f; g->popup_type = PW_TURBO;
    sparks(g, g->x, g->y + 0.5f, -1.5f, 20, (Rgb){ 255, 140, 20 });
}
