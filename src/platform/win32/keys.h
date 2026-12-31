/* The keys of the keyboard: who does what, the file that keeps it, and the page CONTROLS. No Windows call here, so that
 * tests/test_keys.c runs anywhere. Keys are the virtual key codes of Windows. */
#ifndef CR_KEYS_H
#define CR_KEYS_H
#include "../../core/types.h"
#include "../../core/view_pc_api.h"

void keys_init(int up, int left, int down, int right, int (*letter)(int vk)); /* the four letters in the place of W, A, S, D; letter: what a key writes, 0 = nothing */
void keys_preset(bool letters);         /* arrows first, or letters first; the others keep working */
void keys_load(const char *path);
bool keys_save(const char *path);
int keys_get(int action, int slot);     /* 0 = none */
PcNote keys_bind(int action, int slot, int vk); /* a key that already works elsewhere changes places */
PcNote keys_remove(int action, int slot);
bool keys_any(const bool set[256], int action); /* set: the keys held, or just pressed */

/* Presses wait here for the next step of the game: on a fast screen some pictures come without one, and a short press may
 * begin and end between two pictures. */
typedef struct { bool jump, flat, start; float steer; } Taps;
void keys_tap(Taps *t, const bool hit[256]);

/* one press of the buttons on the page CONTROLS; true: the keys changed, save them */
enum { KA_NONE, KA_UP, KA_DOWN, KA_LEFT, KA_RIGHT, KA_OK, KA_BACK, KA_REMOVE };
bool keys_page(int act);
bool keys_page_key(int vk);             /* the key it was waiting for */
#endif
