/* The turbo in reserve (turbo.h): a tile among what is running, and a strip that explains it until Y has been used once. */
static int build_reserve(const Game *g, int y) {
    if (!g->stock) return y;
    const Rgb hue = POWER_RGB[PW_TURBO];
    const bool wait = g->turbo > 0; /* one is running: the next has to wait */
    const float beat = 0.5f + 0.5f * sinf(g->state_time * 6);
    rounded(-8, y, 120, 26, 8, wait ? INK : hue, wait ? 165 : 150 + (int)(105 * beat));
    rounded(-8, y + 2, 118, 22, 7, INK, wait ? 0 : 225);
    cap(4, 4, y + 13, 20, 20);
    icon(UI_BOLT12, 29, y + 7, hue);
    text("TURBO", 44, y + 6, 2, LEFT, false, wait ? (Rgb){ 150, 146, 170 } : WHITE);
    return y + 28;
}
#define RESERVE_HELP 5.0f /* seconds */
static void build_reserve_help(const Game *g) {
    const float t = g->time - g->stock_at, out_at = t - (RESERVE_HELP - 0.25f);
    if (!g->stock || g->turbo > 0 || garage.turbo_known || g->launched || g->time <= HELP_TIME || t > RESERVE_HELP) return;
    static const char *const BIG = "LAUNCH YOUR TURBO", *const SMALL = "FASTER, COINS X2, SCORE X3, 1 EXTRA LIFE";
    const int a = text_w(BIG, 2), b = text_w(SMALL, 1), x = (TOP_W - 40 - (a > b ? a : b)) / 2, y = TOP_H - 42 + (out_at > 0 ? (int)(out_at * 170) : 0);
    rect(0, y - 1, TOP_W, 2, POWER_RGB[PW_TURBO], 255); rect(0, y + 1, TOP_W, TOP_H - y, INK, 215);
    cap(4, x, y + 22, 30, 30);
    text(BIG, x + 40, y + 7, 2, LEFT, false, YELLOW);
    text(SMALL, x + 40, y + 27, 1, LEFT, false, WHITE);
}
