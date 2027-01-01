/* Part of game.c: what makes a player want one more run. The combo of coins, the fever it leads to, and the panel that
 * stands where the best score of the earlier runs will be beaten. Drawing is in streak_view.h. */

/* ---- the combo: whole lines of coins, one after the other --------------------------------------------------
 * Every line of three coins or more counts. Taken whole: the combo goes up by one and pays. Begun at its first coin and not
 * finished: the combo is lost. A line that is left alone, or only crossed on the way, changes nothing: there are often
 * several of them side by side. */
static int line_begin(Game *g) {
    g->line_last = g->line_last % (MAX_COIN_LINE - 1) + 1; /* 0 = a coin on its own */
    g->line[g->line_last] = (CoinLine){ 0, 0, 0, false, false, false };
    return g->line_last;
}
static void gain_coins(Game *g, int value) { /* the only way to earn coins on the road */
    g->coin_part += (float)(value * game_coin_rate(g)) * car_coins(g->car) * (g->charm == CHARM_FORTUNE ? 1.05f : 1.0f) + 0.0001f;
    g->coins += (int)g->coin_part;
    g->coin_part -= (float)(int)g->coin_part;
}
/* What the player is told about the fever: how to start it, on the first runs; that it is near; why the count is back to 0;
 * what it brought. One at a time, none during a duel or an exit, which have their own. */
static void fever_say(Game *g, int tip) {
    if (g->demo || g->fever_told >> tip & 1 || g->show.kind == SH_RIVAL || g->show.say_time > 0 || g->exit.state != EX_NONE) return;
    if (tip != FT_OVER) g->fever_told |= (u8)(1 << tip); /* once in a run */
    g->fever_tip = (u8)tip; g->fever_tip_time = tip == FT_HOW ? 4.0f : 2.6f;
}
static void step_fever_tip(Game *g, float dt) {
    if (g->fever_tip_time > 0) g->fever_tip_time -= dt;
    if (g->show.kind == SH_RIVAL || g->show.say_time > 0 || g->exit.state == EX_ON) g->fever_tip_time = 0;
    if (g->fever_tip_time <= 0) g->fever_tip = FT_NONE;
    if (g->fever_known || g->fever_runs >= FEVER_TEACH || g->time < 5.5f || g->popup > 0 || g->fever > 0 || g->fever_tip || g->fever_told >> FT_HOW & 1) return;
    fever_say(g, FT_HOW);
    if (g->fever_tip == FT_HOW) g->fever_runs++;
}
static void combo_lost(Game *g) {
    if (g->combo >= 2) { fever_say(g, FT_LOST); g->combo_lost = COMBO_LOST_SHOW; g->events |= EV_COMBO_LOST; }
    g->combo = 0;
    g->combo_show = 0;
}
static void coin_taken(Game *g, Coin *c) {
    if (!c->line || g->demo) return;
    CoinLine *l = &g->line[c->line];
    if (c->s == l->from) l->begun = true;
    if (++l->taken < l->coins || l->spoiled || g->fever > 0) return;
    g->combo++;
    g->combo_paid = 0;
    g->combo_show = COMBO_SHOW;
    g->combo_lost = 0;
    if (g->combo > 1) {
        int before = g->coins;
        gain_coins(g, game_combo_pay(g->combo));
        g->combo_paid = g->coins - before;
    }
    g->events |= EV_COMBO;
    if (g->combo == COMBO_FEVER - 2) fever_say(g, FT_NEAR);
    if (g->combo < COMBO_FEVER) return;
    g->combo = 0;
    g->fever = FEVER_TIME;
    g->fever_row = 0;
    g->fever_won = g->coins; g->fever_known = true; g->fever_tip = FT_NONE; g->fever_tip_time = 0;
    g->popup = 2.6f; g->popup_type = PW_FEVER;
    g->events |= EV_FEVER;
}
static void coin_missed(Game *g, Coin *c) { /* it is behind the car, out of reach even for the magnet */
    CoinLine *l = &g->line[c->line];
    c->line = 0;
    if (l->begun && !l->spoiled && !l->jump && !g->demo && g->fever <= 0) combo_lost(g); /* the arc over a car is hard: no punishment */
    l->spoiled = true;
}

/* ---- the fever: coins on every lane for a few seconds ---------------------------------------------------------
 * They are laid row after row just before they come near, once the traffic there is known: on the ground, on the roofs, under
 * the 4x4s, never where they would lead into something. They belong to no line. */
static bool fever_height(const Game *g, float s, float x, float rel, float *y) {
    *y = 0.6f;
    if (g->show.kind == SH_BOSS) for (int i = 0; i < MAX_OB; i++) { /* the second floor hides the first */
        const Obstacle *o = &g->ob[i];
        if (o->type && o->kind == K_BOSS_DECK && fabsf(o->x - x) < LANE_W / 2 && fabsf(s - o->s) < obstacle_shape(o)->hl) { *y = BOSS_DECK_H + 0.6f; return true; }
    }
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        if (!o->type || o->fly > 0) continue;
        const Shape *k = obstacle_shape(o);
        float dz = s - o->s, dx = fabsf(o->x - x), wide = o->kind == K_TAXI ? LANE_W + 1 : fmaxf(1.8f, k->hw + 0.8f); /* a taxi may turn into the lane beside it */
        if (o->signals && g->time < o->turn_at + SIGNAL_TURN) dx = fminf(fabsf(o->from_x - x), fabsf(o->to_x - x)); /* about to change lane: both of them */
        if (o->kind == K_BOSO ? fabsf(o->from_x - x) > LANE_W : dx > wide) continue;
        if (obstacle_still(o)) { if (fabsf(dz) < k->hl + 22) return false; continue; } /* works come nearer meanwhile */
        if (dz > k->hl + 2 || dz < -k->hl - rel * 0.40f) continue; /* leave time to see what comes */
        if (o->type == OB_PICKUP) { *y = 0.35f; continue; }
        if (o->type == OB_TRUCK && k->top > TRUCK_H - 0.1f && fabsf(dz) < k->hl) { *y = TRUCK_H + 0.6f; return true; }
        return false;
    }
    return true;
}
static void step_fever(Game *g, float rel, float dt) {
    if (g->fever <= 0 || g->exit.state == EX_ON) return; /* the small road has its own coins: the fever waits */
    g->fever -= dt;
    if (g->fever <= 0) { g->fever = 0; g->events |= EV_POWER_END; g->fever_won = g->coins - g->fever_won; fever_say(g, FT_OVER); return; }
    float far = g->t + fminf(rel * 1.7f, spawn_ahead(g) - rel * 0.85f), last = g->t + rel * g->fever; /* none is left over at the end */
    if (g->fever_row < g->t + rel * 0.55f) g->fever_row = g->t + rel * 0.55f;
    for (; g->fever_row < far && g->fever_row < last; g->fever_row += rel * FEVER_GAP)
        for (int l = 0; l < LANES; l++) {
            float y, x = lane_x(l);
            bool there = false;
            for (int i = 0; i < MAX_COIN && !there; i++) there = g->coin[i].on && fabsf(g->coin[i].x - x) < 1.4f && fabsf(g->coin[i].s - g->fever_row) < rel * FEVER_GAP * 0.6f;
            if (!there && fever_height(g, g->fever_row, x, rel, &y)) add_coin(g, g->fever_row, x, y, 1);
        }
}

/* ---- the best score, planted on the road ------------------------------------------------------------------------
 * A panel over the road where the score passes the best one of the earlier runs. Far away its place follows what the player
 * earns; from BEST_FIXED metres on it stands still. */
static float best_distance(const Game *g) { /* metres still to drive, with the coins usually found on the way */
    float left = (float)(g->mark + 1 - g->points), plain = game_rate(g) / (g->turbo > 0 ? 3.0f : 1.0f) / (g->cat > 0 ? 1.5f : 1.0f) * BEST_COINS; /* the lucky cat only makes it come sooner */
    if (left <= 0) return 0;
    if (g->turbo <= 0) return left / plain;
    float fast = g->turbo * game_velocity(g);
    return left <= 3 * plain * fast ? left / (3 * plain) : fast + (left - 3 * plain * fast) / plain;
}
static void step_best(Game *g) {
    if (g->demo || g->mark < BEST_LEAST || g->mark_passed) return;
    if (g->mark_at - g->dist > BEST_FIXED || g->mark_at <= 0) {
        float to = g->dist + best_distance(g);
        if (g->mark_at <= 0 || g->mark_at - g->dist > BEST_SEEN) g->mark_at = to; else g->mark_at += (to - g->mark_at) * 0.1f;
    }
    if (g->mark_at > g->dist || g->points <= g->mark) return; /* a few points short: the next metres bring them */
    g->mark_passed = true;
    g->popup = 2.0f; g->popup_type = PW_BEST;
    g->events |= EV_BEST;
    for (int k = 0; k < 2; k++) sparks(g, g->x + (k ? 1.2f : -1.2f), g->y + 1, 1.5f, 12, k ? (Rgb){ 255, 90, 170 } : (Rgb){ 255, 212, 48 });
}

/* ---- the coin rain, a rare bonus: the truck of a bank overtakes the player and loses its load ---------------------
 * It is not part of the traffic: it cannot be touched, picks the lane without trucks and hops over whatever is left there. Its
 * coins lie where they can be reached, so whoever follows it is on a good way. */
float bank_ahead(const Game *g) { /* metres from the player to the middle of the truck */
    float rel = fmaxf(game_velocity(g) - TRAFFIC_SPEED, 12), past = BANK_TIME - g->bank;
    float in = clampf(past / 1.4f, 0, 1), off = clampf(1 - g->bank / 1.3f, 0, 1);
    return -16 + (rel * 0.58f + 24) * in * (2 - in) + 210 * off * off;
}
static void step_bank(Game *g, float rel, float dt) {
    if (g->bank <= 0 || g->exit.state == EX_ON) return; /* it waits for the player at the end of the small road */
    g->bank -= dt;
    if (g->bank <= 0) { g->bank = 0; g->events |= EV_POWER_END; return; }
    float s = g->t + bank_ahead(g), floor = 0, want = lane_x(g->bank_lane), slide = 11 * dt;
    float near[LANES];
    for (int l = 0; l < LANES; l++) near[l] = 1e6f;
    for (int i = 0; i < MAX_OB; i++) {
        const Obstacle *o = &g->ob[i];
        if (!o->type || o->fly > 0) continue;
        const Shape *k = obstacle_shape(o);
        float dz = o->s - s;
        if (fabsf(o->x - g->bank_x) < k->hw + 1.2f && dz < k->hl + 7 + rel * 0.16f && dz > -k->hl - 7) floor = fmaxf(floor, k->top + 0.1f);
        if (k->top > 2.6f && dz > -k->hl - 8) near[lane_at(o->x)] = fminf(near[lane_at(o->x)], dz);
    }
    if (near[g->bank_lane] < rel * 1.1f)
        for (int l = 0; l < LANES; l++) if (near[l] > near[g->bank_lane] + rel * 0.5f) g->bank_lane = l;
    g->bank_x = approach(g->bank_x, want, slide);
    if (g->bank_y < floor) { g->bank_y = approach(g->bank_y, floor, 26 * dt); g->bank_vy = 3; }
    else if ((g->bank_y += (g->bank_vy -= GRAVITY * dt) * dt) < floor) { g->bank_y = floor; g->bank_vy = 0; }
    if (g->bank > BANK_TIME - 1.0f || g->bank < 1.2f || (g->bank_next -= dt) > 0) return;
    g->bank_next += BANK_GAP;
    u32 q = hash_u32((u32)(g->bank * 1000));
    for (int k = 0; k < 3; k++) { /* one behind it, and often one that rolls aside */
        if (k && (q >> k & 1)) continue;
        float y, x = clampf(g->bank_x + (k ? (k == 1 ? 2.3f : -2.3f) : 0), -ROAD_HALF, ROAD_HALF), at = s - 5 - (float)k * rel * 0.08f;
        if (!fever_height(g, at, x, rel, &y)) continue;
        for (int i = 0; i < MAX_COIN; i++) if (!g->coin[i].on) { g->coin[i] = (Coin){ .on = true, .value = 1, .s = at, .x = x, .y = y, .rain = true }; break; }
    }
}
