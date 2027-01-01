/* How an accident goes on, included by game.c: each vehicle has its own. Only for the eye: the run is over, or goes on with a
 * wrench (game_repair puts the car straight again). What flies about is drawn by street_view.h from the same clock. */
static int crash_kind(const Obstacle *o, bool from_behind) {
    switch (o->kind) {
    case K_POUET: case K_TAXI: return CR_TOP;
    case K_BOSO: case K_TANKER: return CR_SLIDE;
    case K_TRENCH: return CR_HOLE;
    case K_WORKS: return CR_HOP;
    case K_BOSS_DECK: case K_BOSS_STEP: return CR_FLIP; /* up on its roof */
    case K_BOSS_RAMP: return CR_SLIDE;
    default: break;
    }
    if (o->type == OB_PICKUP) return o->kind == K_PIPE ? CR_HOP : CR_PANCAKE;
    if (o->type == OB_SEDAN) return CR_FLIP;
    if (o->type == OB_RAMP) return CR_TOW;
    return from_behind ? CR_STUCK : CR_SLIDE;
}
static void start_crash(Game *g, Obstacle *o) { /* after finish() */
    g->hit_ob = (int)(o - g->ob);
    g->crash = (u8)crash_kind(o, o->s - g->t > obstacle_shape(o)->hl - 1.5f);
    g->crash_x = g->x;
    if (g->crash == CR_FLIP) g->vy = 10.5f;
    else if (g->crash != CR_HOP) { g->vy = 0; g->grounded = true; }
    if (o->kind == K_POUET) { o->fly = STEP; o->bumped = o->x < g->x ? 1 : 2; } /* off like a pinball */
    o->honked = false; g->horn_wait = 0;
}
static float ease(float *v, float to, float k) { return *v += (to - *v) * k; }
/* One step. Returns false for the plain hop, which game_step does itself. Speeds are set so that the car stays with what it has hit. */
static bool step_crash(Game *g) {
    Obstacle *o = &g->ob[g->hit_ob];
    const Shape *k = obstacle_shape(o);
    float t = g->state_time, with = obstacle_still(o) ? 0 : TRAFFIC_SPEED / g->speed;
    bool there = o->type && o->fly <= 0;
    if (t > 0.45f && t < 0.45f + STEP * 1.5f && there) honk(g, o);
    switch (g->crash) {
    case CR_STUCK: /* flattened on its back doors like a fly, then it peels off */
        if (there && t < 2.6f) {
            g->speed_mul = with; g->boost = 1;
            ease(&g->squash, t < 2.2f ? 0.72f + 0.05f * sinf(t * 30) * expf(-t * 3) : 0.55f, 0.35f);
            ease(&g->t, o->s - k->hl - PLAYER_HL * (1 - g->squash), 0.3f);
            ease(&g->x, clampf(g->x, o->x - 0.5f, o->x + 0.5f), 0.2f);
            g->y = 0.75f - 0.12f * t; g->vy = 0;
            ease(&g->tumble, 0.25f, 0.1f);
            return true;
        }
        break;
    case CR_TOW: /* lifted by the nose and driven away: for ever */
        if (there) {
            g->speed_mul = with; g->boost = 1;
            float in = smooth(t / 0.9f);
            ease(&g->t, o->s - k->hl - PLAYER_HL - 0.35f, 0.02f + 0.2f * in);
            ease(&g->x, o->x, 0.02f + 0.1f * in);
            g->tumble = 0.40f * in + 0.03f * sinf(t * 7) * in; g->y = 0.62f * in; g->vy = 0;
            return true;
        }
        break;
    case CR_PANCAKE: /* the vehicle drives on over it; the car pops back into shape */
        g->speed_mul = approach(g->speed_mul, 0, STEP * 4);
        if (t < 1.9f) { ease(&g->flat, 1.12f, 0.3f); g->flat_v = 0; }
        else if (t < 1.9f + STEP * 1.5f) { g->vy = 5; g->grounded = false; g->events |= EV_STOMP; }
        break;
    case CR_FLIP: /* a somersault over the roof, onto its wheels */
        g->speed_mul = approach(g->speed_mul, 0, STEP * 0.7f);
        g->tumble = g->grounded ? 0 : -6.2831853f * smooth(t / (2 * 10.5f / (GRAVITY * 0.7f)));
        break;
    case CR_TOP: /* round and round on the spot, and so does the taxi */
        g->speed_mul = approach(g->speed_mul, with, STEP * 2.5f);
        g->spin += 17 * expf(-t * 0.9f) * STEP;
        break;
    case CR_SLIDE:
        g->speed_mul = approach(g->speed_mul, with, STEP * 1.4f);
        g->spin += 9 * expf(-t * 0.6f) * STEP;
        g->x = clampf(g->crash_x + 1.1f * sinf(t * 3.4f) * expf(-t * 0.5f), -ROAD_HALF, ROAD_HALF);
        break;
    case CR_HOLE: /* nose first, the wheels in the air */
        g->speed_mul = 0; g->boost = 1;
        ease(&g->t, o->s - 0.9f, 0.25f); ease(&g->x, o->x, 0.2f);
        ease(&g->tumble, -0.95f + 0.05f * sinf(t * 16) * expf(-t), 0.18f);
        g->y = -0.25f * smooth(t * 3); g->vy = 0;
        return true;
    default: /* the plain hop, on the spot in front of what stands still */
        if (o->type && obstacle_still(o)) { g->speed_mul = 0; g->boost = 1; ease(&g->t, o->s - k->hl - PLAYER_HL, 0.3f); }
        return false;
    }
    if (g->crash == CR_STUCK || g->crash == CR_TOW) { ease(&g->squash, 0, 0.12f); ease(&g->tumble, 0, 0.12f); g->grounded = g->y <= 0; g->speed_mul = approach(g->speed_mul, 0, STEP); }
    if (!g->grounded) {
        g->vy -= GRAVITY * 0.7f * STEP;
        g->y += g->vy * STEP;
        if (g->y <= k->base) { g->y = k->base; g->grounded = true; g->flat_v += 12; g->events |= EV_LAND; } /* base: on the roof of the giant lorry */
    }
    return true;
}
const char *crash_title(const Game *g) {
    static const char *const KIND[K_COUNT] = {
        [K_POUET] = "PINBALL!", [K_BOSO] = "WRONG GANG!", [K_DEKO] = "SHORT CIRCUIT!", [K_CARGO] = "SPECIAL DELIVERY!", [K_COACH] = "SAY CHEESE!",
        [K_TANKER] = "SLIPPERY!", [K_SWEET] = "HOT POTATO!", [K_RESCUE] = "TOWED AWAY!", [K_FARM] = "FRESH CROPS!", [K_TAXI] = "TAXI!",
        [K_LOGS] = "TIMBER!", [K_WORKS] = "MEN AT WORK!", [K_TRENCH] = "MIND THE HOLE!", [K_PIPE] = "WRONG PIPE!", [K_BLOCK_CAR] = "ROAD CLOSED!", [K_BLOCK_BUS] = "ROAD CLOSED!",
        [K_BIKE] = "BAD CATS!", [K_LANTERN] = "LIGHTS OUT!", [K_BOSS_BOX] = "TOO BIG FOR YOU!", [K_BOSS_CAB] = "TOO BIG FOR YOU!", [K_BOSS_RAMP] = "TOO BIG FOR YOU!", [K_BOSS_DECK] = "TOO BIG FOR YOU!", [K_BOSS_STEP] = "TOO BIG FOR YOU!" };
    static const char *const TYPE[] = { "CRASHED!", "SOMERSAULT!", "SQUASHED!", "TOWED AWAY!", "PANCAKE!" };
    if (g->end != END_CRASH) return "BUSTED!";
    return KIND[g->hit_kind] ? KIND[g->hit_kind] : TYPE[g->hit_type];
}
