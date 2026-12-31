/* The keys of the Windows version: ready-made sets, other keys, the file, short presses, the page CONTROLS. */
#include <stdio.h>
#include <string.h>
#include "../src/platform/win32/keys.h"
char view_key[PK_COUNT][PK_SLOTS][8]; /* these two live in view.c */
PcMenu pc_page;
static int bad;
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); bad++; } } while (0)
static int letter(int vk) { return vk == 0xBA ? '$' : 0; }
static bool sound(void) { /* no key has two jobs, no action is without a key */
    for (int a = 0; a < PK_COUNT; a++) {
        if (!keys_get(a, 0)) return false;
        for (int i = 0; i < PK_SLOTS; i++) for (int b = 0; b < PK_COUNT; b++) for (int j = 0; j < PK_SLOTS; j++)
            if (keys_get(a, i) && (a != b || i != j) && keys_get(a, i) == keys_get(b, j)) return false;
    }
    return true;
}
int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "build/controls_test.txt";
    enum { LEFT = 37, UP, RIGHT, DOWN, DEL = 46 };
    keys_init('Z', 'Q', 'S', 'D', letter); /* a French keyboard */
    CHECK(sound()); CHECK(!strcmp(pc_page.letters, "ZQSD"));
    CHECK(!strcmp(view_key[PK_LEFT][0], "<") && !strcmp(view_key[PK_LEFT][1], "Q") && !strcmp(view_key[PK_JUMP][0], "SPACE") && !strcmp(view_key[PK_RADIO_PREV][1], "NUM1"));
    keys_preset(true); CHECK(sound()); CHECK(!strcmp(view_key[PK_LEFT][0], "Q") && !strcmp(view_key[PK_FLAT][0], "S"));
    /* every preset key still works in both sets */
    for (int set = 0; set < 2; set++) { bool d[256] = { 0 }; keys_preset(set); d['Z'] = true; CHECK(keys_any(d, PK_JUMP)); d['Z'] = false; CHECK(!keys_any(d, PK_JUMP)); d[UP] = true; CHECK(keys_any(d, PK_JUMP)); }
    keys_preset(false);
    CHECK(keys_bind(PK_JUMP, 0, 'X') == PN_NONE && keys_get(PK_JUMP, 0) == 'X'); CHECK(sound());
    CHECK(keys_bind(PK_JUMP, 0, DOWN) == PN_NONE && keys_get(PK_FLAT, 0) == 'X'); CHECK(sound()); /* they change places */
    CHECK(keys_bind(PK_PAUSE, 0, 13) == PN_KEPT && keys_bind(PK_JUMP, 0, 27) == PN_KEPT && keys_bind(PK_PAUSE, 0, 32) == PN_KEPT && keys_bind(PK_RADIO_NEXT, 0, 'O') == PN_KEPT);
    CHECK(keys_bind(PK_JUMP, 0, 'P') == PN_LAST); CHECK(sound());                  /* an arrow cannot become the pause, which would have no key */
    CHECK(keys_bind(PK_JUMP, 2, 0xBA) == PN_NONE && !strcmp(view_key[PK_JUMP][2], "$"));
    CHECK(keys_remove(PK_PAUSE, 0) == PN_LAST && keys_remove(PK_JUMP, 0) == PN_NONE && keys_get(PK_JUMP, 2) == 0); CHECK(sound());
    /* any key anywhere, never a broken table */
    u32 r = 7;
    for (int i = 0; i < 200000; i++) {
        r = r * 1664525u + 1013904223u;
        int a = (int)(r >> 8) % PK_COUNT, s = (int)(r >> 16) % PK_SLOTS;
        if (r >> 28 == 0) keys_remove(a, s); else keys_bind(a, s, (int)(r >> 20) & 255);
        if (!sound()) { CHECK(!"broken table"); break; }
    }
    int want[PK_COUNT][PK_SLOTS];
    for (int a = 0; a < PK_COUNT; a++) for (int i = 0; i < PK_SLOTS; i++) want[a][i] = keys_get(a, i);
    pc_page.rumble = false;
    CHECK(keys_save(path)); keys_init('W', 'A', 'S', 'D', letter); CHECK(pc_page.rumble); keys_load(path); CHECK(!pc_page.rumble);
    for (int a = 0; a < PK_COUNT; a++) for (int i = 0; i < PK_SLOTS; i++) CHECK(want[a][i] == keys_get(a, i));
    /* a damaged file leaves the usual keys */
    keys_init('W', 'A', 'S', 'D', letter);
    FILE *f = fopen(path, "w"); fprintf(f, "key jump 37 0 0\nkey pause 0 0 0\nnonsense\nkey left 99999 -4 13\n"); fclose(f);
    keys_load(path); CHECK(sound()); CHECK(keys_get(PK_JUMP, 0) == 32);
    /* a press shorter than a picture still counts */
    bool hit[256] = { 0 }; Taps t = { 0 };
    hit[LEFT] = hit[DOWN] = hit[32] = true; keys_tap(&t, hit); memset(hit, 0, sizeof hit); keys_tap(&t, hit);
    CHECK(t.jump && t.flat && t.steer == -1 && !t.start);
    /* the page */
    pc_page = (PcMenu){ .controls = true };
    CHECK(!keys_page(KA_UP) && pc_page.row == PK_COUNT); keys_page(KA_LEFT); CHECK(pc_page.slot == 1);
    CHECK(keys_page(KA_OK) && keys_get(PK_LEFT, 0) == 'A');
    keys_page(KA_DOWN); CHECK(pc_page.row == 0); keys_page(KA_LEFT); CHECK(pc_page.slot == 0);
    CHECK(!keys_page(KA_OK) && pc_page.wait); CHECK(!keys_page_key(27) && !pc_page.wait && keys_get(0, 0) == 'A');
    keys_page(KA_OK); CHECK(keys_page_key('J') && keys_get(0, 0) == 'J'); keys_page(KA_OK); CHECK(!keys_page_key(13) && pc_page.note == PN_KEPT);
    keys_page(KA_BACK); CHECK(!pc_page.controls);
    remove(path);
    printf(bad ? "key tests: %d WRONG\n" : "key tests OK\n", bad);
    return bad != 0;
}
