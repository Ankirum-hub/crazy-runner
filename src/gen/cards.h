/* Made by tools/paint_cards.py. Do not edit by hand. */
#ifndef CR_CARDS_GEN_H
#define CR_CARDS_GEN_H
#define CARD_FILES(X) X(school) X(office) X(racer) X(maid) X(hakama) X(idol) X(designer) X(princess) X(kimono) X(rabbit) X(secret) X(back) X(mystery) /* card_*.png: the outfits in their order, the secret one, the back of an outfit's card not won yet, the same for the secret one */
#define CARD_SECRET_NAME "SWIMMER"
#define CARD_SMALL_W 42
#define CARD_SMALL_H 63
#define CARD_SMALL_U(i) ((i) % 6 * 336)   /* in cards.png, in the units of Vtx */
#define CARD_SMALL_V(i) ((i) / 6 * 1008)
#define CARD_COLOURS { 232, 64, 84 }, { 70, 150, 214 }, { 52, 190, 178 }, { 186, 176, 222 }, { 236, 128, 168 }, { 255, 110, 196 }, { 222, 176, 84 }, { 70, 104, 232 }, { 40, 158, 138 }, { 150, 92, 206 }, { 255, 200, 66 }
#endif
