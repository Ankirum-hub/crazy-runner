/* Hinata's clothes: names and prices. The models are in GIRL_LOOK (view.c). To add one: an id before OUT_CAPYBARA, a row in outfits.c. */
#ifndef CR_OUTFITS_H
#define CR_OUTFITS_H
#include "types.h"

typedef enum { OUT_UNIFORM, OUT_OFFICE, OUT_RACER, OUT_MAID, OUT_HAKAMA, OUT_IDOL, OUT_DESIGNER, OUT_PRINCESS, OUT_KIMONO, OUT_RABBIT, OUT_CAPYBARA, OUTFIT_COUNT } OutfitId;
#define OUTFITS_SOLD OUT_CAPYBARA /* those before it are sold, each with a card of the album; it is won with all their cards, never sold nor saved */
#define OUTFIT_MAX 32         /* one bit each in Garage.clothes */
typedef struct {
    const char *key;          /* name in the save file: never change it */
    const char *name;
    int price;                /* coins, 0 = owned from the start */
} Outfit;
extern const Outfit OUTFITS[OUTFIT_COUNT];
#endif
