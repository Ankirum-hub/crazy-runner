/* Part of game.c, in the version for testing only (CR_PASS_KEY, see game.h): Y during the duel. A short burst of speed to pass
 * the rival, and nothing else: no coins x2, no score x3, no extra life. It works only from close behind the black car. */
#define PASS_TIME 2.5f        /* seconds */
#define PASS_WAIT 25.0f       /* from one to the next */
#define PASS_PULL 9.0f        /* m/s gained on the rival, see rival_step */

static void pass_step(Game *g, const Input *in, float dt) {
    if (g->show.kind != SH_RIVAL || g->show.left <= 0) { g->pass = g->pass_wait = 0; return; }
    if (g->pass > 0) g->pass = fmaxf(g->pass - dt, 0);
    if (g->pass_wait > 0) g->pass_wait -= dt;
    if (!in->pass || !game_can_pass(g)) return;
    g->pass = PASS_TIME;
    g->pass_wait = PASS_WAIT;
    g->passes++;
    g->events |= EV_LAUNCH;
    sparks(g, g->x, g->y + 0.5f, -1.5f, 20, (Rgb){ 255, 140, 20 });
}
