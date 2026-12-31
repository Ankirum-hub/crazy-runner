#include "keys.h"
#include <stdio.h>
#include <string.h>

enum { BACK = 8, TAB = 9, ENTER = 13, SHIFT = 16, CTRL = 17, ALT = 18, ESC = 27, SPACE = 32, LEFT = 37, UP, RIGHT, DOWN, DEL = 46, NUM0 = 96, F1 = 112, F3 = 114, F11 = 122 };
static const char *const WORD[PK_COUNT] = { "left", "right", "jump", "flatten", "pause", "radio-", "radio+", "garage", "livery", "repair", "more" };
static int key[PK_COUNT][PK_SLOTS], wasd[4] = { 'W', 'A', 'S', 'D' };
static int (*writes)(int);

static void name(int vk, char *out) {
    static const struct { int vk; const char *s; } N[] = { { 0, "" }, { TAB, "TAB" }, { SHIFT, "SHIFT" }, { CTRL, "CTRL" }, { 20, "CAPS" }, { SPACE, "SPACE" }, { 33, "PGUP" }, { 34, "PGDN" }, { 35, "END" },
        { 36, "HOME" }, { LEFT, "<" }, { UP, "UP" }, { RIGHT, ">" }, { DOWN, "DOWN" }, { 45, "INS" }, { DEL, "DEL" }, { 106, "NUM*" }, { 107, "NUM+" }, { 109, "NUM-" }, { 110, "NUM." }, { 111, "NUM/" } };
    for (unsigned i = 0; i < sizeof N / sizeof *N; i++) if (N[i].vk == vk) { strcpy(out, N[i].s); return; }
    int c = (vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z') ? vk : 0;
    if (vk >= NUM0 && vk < NUM0 + 10) snprintf(out, 8, "NUM%d", vk - NUM0);
    else if (vk >= F1 && vk < F1 + 24) snprintf(out, 8, "F%d", vk - F1 + 1);
    else {
        if (!c && writes) c = writes(vk);
        if (c > 32 && c <= 90) snprintf(out, 8, "%c", c); /* the letters of the game stop at Z */
        else snprintf(out, 8, "K%d", vk & 255);
    }
}
static void tidy(void) { /* no gap before a key, and the names */
    for (int a = 0; a < PK_COUNT; a++) {
        int n = 0, k[PK_SLOTS] = { 0 };
        for (int i = 0; i < PK_SLOTS; i++) if (key[a][i]) k[n++] = key[a][i];
        memcpy(key[a], k, sizeof k);
        for (int i = 0; i < PK_SLOTS; i++) name(key[a][i], view_key[a][i]);
    }
}
void keys_preset(bool letters) {
    const int w = wasd[0], a = wasd[1], s = wasd[2], d = wasd[3];
    const int set[PK_COUNT][PK_SLOTS] = { { letters ? a : LEFT, letters ? LEFT : a }, { letters ? d : RIGHT, letters ? RIGHT : d }, { SPACE, letters ? w : UP, letters ? UP : w }, { letters ? s : DOWN, letters ? DOWN : s, CTRL },
        { 'P' }, { '1', NUM0 + 1 }, { '2', NUM0 + 2 }, { TAB, 'G' }, { 'L' }, { 'R' }, { 'C' } };
    memcpy(key, set, sizeof key);
    tidy();
}
void keys_init(int up, int left, int down, int right, int (*letter)(int)) {
    const int k[4] = { up, left, down, right };
    bool ok = true; /* a layout may have no plain letter there, or one that has another job */
    for (int i = 0; i < 4; i++) ok = ok && k[i] >= 'A' && k[i] <= 'Z' && !strchr("PGLRC", k[i]);
    for (int i = 0; i < 4; i++) for (int j = 0; j < i; j++) ok = ok && k[i] != k[j];
    for (int i = 0; ok && i < 4; i++) wasd[i] = k[i];
    for (int i = 0; i < 4; i++) pc_page.letters[i] = (char)wasd[i];
    writes = letter;
    pc_page.rumble = true;
    keys_preset(false);
}
int keys_get(int a, int slot) { return key[a][slot]; }
bool keys_any(const bool set[256], int a) {
    for (int i = 0; i < PK_SLOTS; i++) if (key[a][i] && set[key[a][i]]) return true;
    return false;
}

/* ---- another key ---- */
static bool allowed(int a, int vk) {
    if (vk <= 7 || vk > 255 || vk == BACK || vk == ENTER || vk == ESC || vk == ALT || vk == F3 || vk == F1 + 9 || vk == F11 || vk == 91 || vk == 92 || vk == 93) return false;
    /* these also work in the menus, where some keys have a job already */
    return a < PK_PAUSE || !(vk == SPACE || (vk >= LEFT && vk <= DOWN) || vk == 'O' || vk == 'D');
}
static int count(int a) {
    int n = 0;
    for (int i = 0; i < PK_SLOTS; i++) n += key[a][i] != 0;
    return n;
}
PcNote keys_bind(int a, int slot, int vk) {
    if (!allowed(a, vk)) return PN_KEPT;
    int old = key[a][slot];
    for (int b = 0; b < PK_COUNT; b++) for (int i = 0; i < PK_SLOTS; i++) {
        if (key[b][i] != vk) continue;
        int back = old && allowed(b, old) ? old : 0;
        if (b != a && !back && count(b) == 1) return PN_LAST;
        key[b][i] = b == a ? old : back;
    }
    key[a][slot] = vk;
    tidy();
    return PN_NONE;
}
PcNote keys_remove(int a, int slot) {
    if (key[a][slot] && count(a) == 1) return PN_LAST;
    key[a][slot] = 0;
    tidy();
    return PN_NONE;
}

/* ---- the file: one word and its values per line; a line that makes no sense is skipped ---- */
void keys_load(const char *path) {
    char line[96], word[16];
    int k[PK_SLOTS], v;
    FILE *f = fopen(path, "r");
    if (!f) return;
    int read[PK_COUNT][PK_SLOTS];
    memcpy(read, key, sizeof key);
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "rumble %d", &v) == 1) { pc_page.rumble = v != 0; continue; }
        if (sscanf(line, "key %15s %d %d %d", word, &k[0], &k[1], &k[2]) != 4) continue;
        for (int a = 0; a < PK_COUNT; a++) if (!strcmp(word, WORD[a])) for (int i = 0; i < PK_SLOTS; i++) read[a][i] = allowed(a, k[i]) ? k[i] : 0;
    }
    fclose(f);
    bool used[256] = { false }, whole = true; /* all or nothing: every action has a key, and no key has two jobs */
    for (int a = 0; a < PK_COUNT; a++) {
        int n = 0;
        for (int i = 0; i < PK_SLOTS; i++) if (read[a][i]) { whole = whole && !used[read[a][i]]; used[read[a][i]] = true; n++; }
        whole = whole && n;
    }
    if (whole) memcpy(key, read, sizeof key);
    tidy();
}
bool keys_save(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "rumble %d\n", pc_page.rumble);
    for (int a = 0; a < PK_COUNT; a++) fprintf(f, "key %s %d %d %d\n", WORD[a], key[a][0], key[a][1], key[a][2]);
    return !fclose(f);
}

void keys_tap(Taps *t, const bool hit[256]) {
    t->jump |= keys_any(hit, PK_JUMP);
    t->flat |= keys_any(hit, PK_FLAT);
    t->start |= hit[ENTER] || hit[ESC] || keys_any(hit, PK_PAUSE);
    if (keys_any(hit, PK_LEFT)) t->steer = -1;
    if (keys_any(hit, PK_RIGHT)) t->steer = 1;
}

/* ---- the page ---- */
static void say(PcNote n) { pc_page.note = n; pc_page.note_left = n ? 3 : 0; }
bool keys_page(int act) {
    PcMenu *p = &pc_page;
    const int slots = p->row == PK_COUNT ? 2 : PK_SLOTS;
    PcNote n;
    if (act == KA_NONE) return false;
    say(PN_NONE);
    switch (act) {
    case KA_UP: case KA_DOWN:
        p->row = (p->row + (act == KA_DOWN ? 1 : PK_COUNT)) % (PK_COUNT + 1);
        if (p->row == PK_COUNT && p->slot > 1) p->slot = 1;
        return false;
    case KA_LEFT: p->slot = (p->slot + slots - 1) % slots; return false;
    case KA_RIGHT: p->slot = (p->slot + 1) % slots; return false;
    case KA_OK:
        if (p->row < PK_COUNT) { p->wait = true; return false; }
        keys_preset(p->slot == 1);
        return true;
    case KA_REMOVE:
        if (p->row == PK_COUNT) return false;
        n = keys_remove(p->row, p->slot);
        say(n);
        return !n;
    default: p->controls = false; return false;
    }
}
bool keys_page_key(int vk) {
    pc_page.wait = false;
    if (vk == ESC) return false;
    PcNote n = keys_bind(pc_page.row, pc_page.slot, vk);
    say(n);
    if (n) return false;
    for (int i = 0; i < PK_SLOTS; i++) if (key[pc_page.row][i] == vk) pc_page.slot = i;
    return true;
}
