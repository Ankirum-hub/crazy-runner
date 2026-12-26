/* The reports of the pads that Windows does not translate: Switch Pro over USB and Bluetooth, PlayStation 4 and 5. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../src/platform/win32/pad.h"
static int bad;
static void try(const char *name, int vendor, int product, const u8 *r, int n, bool ok, u32 want, float wx, float wy) {
    u32 held = 0;
    float x = 0, y = 0;
    bool got = pad_parse(vendor, product, r, n, &held, &x, &y);
    bool fine = got == ok && (!ok || (held == want && fabsf(x - wx) < 0.1f && fabsf(y - wy) < 0.1f));
    printf("%-34s %s\n", name, fine ? "ok" : "WRONG");
    if (!fine) { printf("   buttons %x, expected %x; stick %.2f %.2f\n", held, want, x, y); bad++; }
}
int main(void) {
    enum { NIN = 0x057E, PRO = 0x2009, SONY = 0x054C, DS4 = 0x09CC, DS5 = 0x0CE6 };
    { u8 r[64] = { 0x30, 0, 0, 0, 0, 0, 0x00, 0x08, 0x80 }; try("Switch Pro, at rest", NIN, PRO, r, 64, true, 0, 0, 0);
      r[3] = 8; try("Switch Pro, A", NIN, PRO, r, 64, true, PB_A, 0, 0);
      r[3] = 4; r[4] = 2; r[5] = 8; try("Switch Pro, B + left", NIN, PRO, r, 64, true, PB_B | PB_START | PB_LEFT, 0, 0);
      r[3] = r[4] = r[5] = 0; r[6] = 0xAA; r[7] = 0x0D; try("Switch Pro, stick right", NIN, PRO, r, 64, true, 0, 1, 0);
      r[6] = 0; r[7] = 0x08; r[8] = 0xDA; try("Switch Pro, stick up", NIN, PRO, r, 64, true, 0, 0, 1); }
    { u8 r[12] = { 0x3F, 2, 0, 8, 0, 0x80, 0, 0x80 }; try("Switch Pro, simple, A", NIN, PRO, r, 12, true, PB_A, 0, 0); }
    { u8 r[2] = { 0x81, 1 }; try("Switch Pro, answer to a greeting", NIN, PRO, r, 2, false, 0, 0, 0); }
    { u8 r[64] = { 0x01, 128, 128, 128, 128, 0x28 }; try("PS4, cross", SONY, DS4, r, 64, true, PB_A, 0, 0);
      r[5] = 0x46; r[6] = 0x20; r[1] = 0; try("PS4, circle + options + left", SONY, DS4, r, 64, true, PB_B | PB_LEFT | PB_START, -1, 0); }
    { u8 r[78] = { 0x11, 0xC0, 0, 128, 0, 128, 128, 0x88 }; try("PS4, Bluetooth, triangle, stick up", SONY, DS4, r, 78, true, PB_Y, 0, 1); }
    { u8 r[64] = { 0x01, 128, 128, 128, 128, 0, 0, 0, 0x18, 0x01 }; try("PS5, square + L1", SONY, DS5, r, 64, true, PB_X | PB_L, 0, 0); }
    { u8 r[78] = { 0x31, 1, 255, 128, 128, 128, 0, 0, 0, 0x20 }; try("PS5, Bluetooth, cross + up, right", SONY, DS5, r, 78, true, PB_A | PB_UP, 1, 0); }
    { u8 r[10] = { 0x01, 128, 128, 128, 128, 0x24 }; try("PS5, Bluetooth, simple, down", SONY, DS5, r, 10, true, PB_A | PB_DOWN, 0, 0); }
    printf(bad ? "pad tests: %d WRONG\n" : "pad tests OK\n", bad);
    return bad != 0;
}
