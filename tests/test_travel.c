/* The journey and the stamp book: every place once a round whatever the player chooses, passages, stamps, save, menu. */
#include "../src/core/menu.h"
#include "../src/core/daily.h"
#include "../src/core/stamps.h"
#include <stdio.h>
#include <string.h>
static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    static Game g;
    garage_load("build/no_such_dir", 0);
    int forks = 0;
    for (u32 seed = 1; seed <= 400; seed++) {
        game_init(&g, seed, 0); game_start(&g, seed, false);
        for (int leg = 0; leg < 3 * PL_COUNT; leg++) {
            CHECK(passage_of(seed, leg) != passage_of(seed, leg + 1), "seed %u leg %d: the same passage twice", seed, leg);
            for (int k = 0; k < 2; k++) {
                int before = travel_stop(&g, leg).place, next = travel_stop(&g, leg + 1).place, to = travel_offer(&g, leg);
                if (!to) continue;
                forks++;
                CHECK(to != before && to != next && to != PL_TOKYO, "seed %u leg %d: offers %d beside %d", seed, leg, to, next);
                if ((seed + (u32)leg) % 3 == 0) continue; /* the exit is missed */
                travel_take(&g, leg, to);
                CHECK(travel_stop(&g, leg).place == before && travel_stop(&g, leg + 1).place == to, "seed %u leg %d: did not lead to %d", seed, leg, to);
            }
            if (leg % PL_COUNT == PL_COUNT - 1) {
                u32 seen = 0;
                for (int k = 0; k < PL_COUNT; k++) seen |= 1u << travel_stop(&g, leg - k).place;
                CHECK(seen == (1u << PL_COUNT) - 1, "seed %u: a place is missing from round %d", seed, leg / PL_COUNT);
                CHECK(travel_stop(&g, leg - PL_COUNT + 1).place == PL_TOKYO, "a round begins in Tokyo");
            }
            if (leg) CHECK(travel_stop(&g, leg).time == TM_NIGHT || travel_stop(&g, leg).time != travel_stop(&g, leg - 1).time, "seed %u leg %d: the same hour twice", seed, leg);
        }
    }
    CHECK(forks > 5000, "only %d forks", forks);

    /* real runs, enough of them for chance not to count: the bot drives and cannot crash; an exit that shows a place leads there */
    int taken = 0, stamps = 0;
    for (u32 seed = 11; seed < 35; seed++) {
        stamps_reset();
        game_start(&g, seed, false);
        int want = -1, leg_of = 0, last = 0;
        for (int i = 0; i < 60 * 420; i++) {
            Input in = { 0 }; bot_drive(&g, &in); g.invuln = 1; g.police = 0;
            int state = g.exit.state;
            game_step(&g, &in);
            if (g.state != ST_PLAY) break;
            if (state == EX_AHEAD && g.exit.state == EX_ON && g.exit.to) { want = g.exit.to; leg_of = g.exit.leg + 1; taken++; }
            int leg = route_leg((int)(g.dist / SEG_LEN) - g.exit.shift);
            if (want >= 0 && g.exit.state != EX_ON && leg == leg_of) { CHECK(travel_stop(&g, leg).place == want, "seed %u: arrived in %d, not %d", seed, travel_stop(&g, leg).place, want); want = -1; }
            if (g.events & EV_STAMP) { stamps++; CHECK(stamps_has(g.travel.stamp), "stamp"); }
            last = leg;
        }
        CHECK(stamps_count() >= last - 1 && g.travel.stamps == stamps_count(), "seed %u: %d stamps after %d places", seed, stamps_count(), last + 1);
    }
    CHECK(taken >= 24, "only %d forks taken", taken);
    printf("%d forks offered, %d taken while driving, %d stamps\n", forks, taken, stamps);

    /* a demo asks and stamps nothing */
    stamps_reset(); game_start(&g, 5, true);
    for (int i = 0; i < 3000; i++) { Input in = { 0 }; game_step(&g, &in); CHECK(!g.exit.to, "the demo has a fork"); }
    CHECK(!stamps_count(), "the demo gives stamps");

    /* the book: kept once, saved, read again */
    CHECK(stamps_give(PL_ITO) && !stamps_give(PL_ITO) && stamps_give(PL_HAMAMATSU) && stamps_count() == 2 && !stamps_full(), "two stamps");
    CHECK(!stamps_give(-1) && !stamps_give(PL_COUNT) && !stamps_has(99), "no such place");
    game_start(&g, 5, false);
    CHECK(garage_bank(&g) && !garage_bank(&g), "new stamps are saved, once");
    CHECK(garage_save("build"), "saved");
    stamps_reset(); garage_load("build", 0);
    CHECK(stamps_count() == 2 && stamps_has(PL_ITO) && stamps_has(PL_HAMAMATSU) && !garage_bank(&g), "read again");
    remove("build/garage.txt");
    for (int i = 0; i < PL_COUNT; i++) { stamps_give(i); for (int k = 0; k < i; k++) CHECK(strcmp(place_key(i), place_key(k)) && !strchr(place_key(i), ' '), "key %d", i); }
    CHECK(stamps_full() && stamps_count() == PL_COUNT, "full");
    stamps_reset(); game_start(&g, 5, false);
    for (int i = 1; i < PL_COUNT; i++) stamps_give(i);
    garage_bank(&g); CHECK(!(garage.owned >> CAR_CAPY & 1), "23 stamps: no van");
    stamps_give(0); garage_bank(&g); CHECK(garage.owned >> CAR_CAPY & 1 && garage_fresh() == CAR_CAPY, "24 stamps win the CAPYBARA VAN");

    /* the page */
    bool used;
    game_start(&g, 5, true); daily.day = 20261231;
    menu_act(&g, menu_touch(&g, MB_STAMPS_X + 40, MB_OPTIONS_Y + 5), &used); CHECK(used && menu_page(&g) == MP_STAMPS, "touching STAMPS opens the book");
    menu_act(&g, menu_touch(&g, MB_BOOK_X + 2 * MB_BOOK_STEP + 9, MB_BOOK_Y + 3 * MB_BOOK_ROW + 9), &used); CHECK(menu.row == 20, "a stamp is touched: %d", menu.row);
    menu_act(&g, MA_DOWN, &used); CHECK(menu.row == 2, "down from the last row: %d", menu.row);
    menu_act(&g, MA_UP, &used); menu_act(&g, MA_RIGHT, &used); CHECK(menu.row == 21, "up, right: %d", menu.row);
    menu_act(&g, MA_BACK, &used); CHECK(menu_page(&g) == MP_NONE, "closed");
    for (int i = 0; i < 3; i++) menu_act(&g, MA_DAILY, &used);
    CHECK(menu_page(&g) == MP_STAMPS, "from the challenge to the book");
    menu_act(&g, menu_touch(&g, GB_OK_X + 5, GB_BUTTON_Y + 5), &used); CHECK(used && g.state == ST_PLAY && !g.demo, "DRIVE");
    menu_act(&g, MA_STAMPS, &used); CHECK(!used, "only on the title screen");
    printf(bad ? "%d FAILED\n" : "travel OK\n", bad);
    return bad != 0;
}
