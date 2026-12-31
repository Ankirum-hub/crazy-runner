/* Gamepads: Xbox (XInput), Nintendo Switch Pro, PlayStation 4 and 5 (read directly). A thread of its own looks for them. */
#ifndef CR_PAD_H
#define CR_PAD_H
#include "../../core/types.h"
enum { PB_A = 1, PB_B = 2, PB_X = 4, PB_Y = 8, PB_L = 16, PB_R = 32, PB_START = 64, PB_SELECT = 128, PB_UP = 256, PB_DOWN = 512, PB_LEFT = 1024, PB_RIGHT = 2048 };
typedef struct {
    int kind;                 /* 0 none, else PAD_ of view.h: the names of its buttons */
    u32 held, hit;            /* hit: pressed since the last call. A confirms, B goes back, whatever is written on them */
    float x, y;               /* left stick, -1..1, y up, dead zone taken off */
} Pad;
void pad_init(void);
void pad_read(Pad *p);
void pad_rumble(float low, float high, int ms); /* Xbox pads: the slow and the fast motor, 0..1. A weak shake does not cut a strong one; 0, 0, 0 stops */
void pad_exit(void);      /* the motors stop */
bool pad_parse(int vendor, int product, const u8 *r, int n, u32 *held, float *x, float *y); /* one report; for the tests too */
#endif
