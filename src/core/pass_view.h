/* Y in the duel (pass.h): it shows only while it can be used, in the place of the advice. True when it is there. */
static bool build_pass(const Game *g, int cx, int y) {
    if (!game_can_pass(g)) return false;
    const Rgb hue = POWER_RGB[PW_TURBO];
    const int w = 28 + 8 + text_w("PASS IT!", 3), x = cx - w / 2;
    const bool lit = (int)(g->state_time * 6) & 1;
    rounded(x - 12, y - 4, w + 24, 38, 8, lit ? hue : INK, 255); rounded(x - 10, y - 2, w + 20, 34, 7, INK, 255);
    cap(4, x, y + 15, 28, 28);
    text("PASS IT!", x + 36, y + 5, 3, LEFT, false, YELLOW);
    return true;
}
