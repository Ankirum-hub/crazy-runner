/* The version for testing (CR_DEV, build.sh dev): what is there from the start, what is still to buy, its save. */
#include "../src/core/garage.h"
#include "../src/core/stamps.h"
#include "../src/core/menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define DIR "build/dev_save"
#define CHECK(ok, ...) do { if (!(ok)) { printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)
static Game g;
static void buy(void) { garage_act(&g, GA_OK); CHECK(garage_note(&g) == NOTE_SURE, "asks first"); garage_act(&g, GA_OK); }
static void start(void) {
    CHECK(garage.coins == 10000000 && garage.wrenches == 1000 && garage.capsules == CAPSULES_DEV, "coins, wrenches, capsules");
    for (int c = 0; c < CAR_COUNT; c++) CHECK(garage_owns(c) == (!c || CARS[c].win), "car %d", c);
    CHECK(stamps_full() && garage_fresh() < 0, "stamps, and nothing to announce");
    for (int k = 0; k < PART_KINDS; k++) for (int i = 0; i < part_count(k); i++) CHECK(garage_has_part(k, i), "part %d %d", k, i);
    for (int o = 0; o < OUTFIT_COUNT; o++) CHECK(garage_has_outfit(o) == (!o || o == OUT_CAPYBARA) && garage_has_card(o) == garage_has_outfit(o), "outfit %d", o);
    CHECK(!garage_hidden(OUT_CAPYBARA) && garage_cards() == 1, "the secret ones are known");
}
int main(void) {
    mkdir("build", 0777); mkdir(DIR, 0777);
    garage_forget(DIR); garage_load(DIR, 0); garage_has_pictures = true;
    game_init(&g, 7, 0); g.state = ST_TITLE;
    start();
    /* the capsules: nothing is left to win */
    for (int i = 0; i < CAPSULES_DEV; i++) { garage_open(&g); garage.gacha = true; garage_act(&g, GA_OK); CHECK(garage.prize == -1 && garage.coins == COINS_DEV + 1500 * (i + 1), "a capsule gives coins"); g.state = ST_TITLE; }
    /* every car */
    garage_open(&g);
    for (int c = 0; c < CAR_COUNT; c++) if (!garage_owns(c)) { garage.shown = c; garage.note = NOTE_NONE; buy(); CHECK(garage_owns(c), "car %d bought", c); }
    CHECK(garage_cars() == CAR_COUNT && garage_level() == GARAGE_LEVELS, "the garage has grown");
    /* every outfit: each shows its card; the secret one comes after the last, as in the game */
    garage_act(&g, GA_SWAP); CHECK(garage.wardrobe, "wardrobe");
    for (int o = 1; o < OUTFITS_SOLD; o++) {
        garage_act(&g, GA_OUTFIT + o); buy();
        CHECK(garage.reveal == 1 && garage.card == o && garage_has_card(o), "the card of %d", o);
        g.state_time += 3; garage_act(&g, GA_NONE); CHECK(garage.turned, "turned"); garage_act(&g, GA_OK);
        if (o < OUTFITS_SOLD - 1) CHECK(!garage.reveal && !garage.album && !(garage.card_new >> CARD_SECRET & 1), "then back to the wardrobe");
    }
    CHECK(garage.reveal == 2 && garage.card == CARD_SECRET, "the secret card after the tenth");
    g.state_time += 3; garage_act(&g, GA_NONE); garage_act(&g, GA_OK); CHECK(!garage.reveal && !garage.album, "and that is all");
    garage_act(&g, GA_OUTFIT + OUT_CAPYBARA); garage_act(&g, GA_OK); CHECK(garage.outfit == OUT_CAPYBARA, "worn");
    /* the save keeps it, with more than seven figures; holding Y starts again */
    garage.coins = 12345678; garage.wrenches = 1234; CHECK(garage_save(DIR), "saved");
    garage_load(DIR, 0);
    CHECK(garage.coins == 12345678 && garage.wrenches == 1234 && garage_cars() == CAR_COUNT && garage_cards() == OUTFITS_SOLD && garage.outfit == OUT_CAPYBARA, "save");
    garage.coins = 0; garage.wrenches = 0; garage.capsules = 0; garage_save(DIR); garage_load(DIR, 0);
    CHECK(!garage.coins && !garage.wrenches && !garage.capsules, "what is spent stays spent");
    garage_forget(DIR); garage_load(DIR, 0); start();
    printf("DEV version: %d coins, %d wrenches, everything can be bought, OK\n", garage.coins, garage.wrenches);
    return 0;
}
