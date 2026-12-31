/* Hinata's clothes: names and prices. The models are in GIRL_LOOK (view.c). To add one: an id at the end, a row in outfits.c. */
#ifndef CR_OUTFITS_H
#define CR_OUTFITS_H
#include "types.h"

typedef enum { OUT_UNIFORM, OUT_OFFICE, OUT_RACER, OUT_MAID, OUT_HAKAMA, OUT_IDOL, OUT_DESIGNER, OUT_PRINCESS, OUT_KIMONO, OUT_RABBIT, OUTFIT_COUNT } OutfitId;
#define OUTFIT_MAX 32         /* one bit each in Garage.clothes */
typedef struct {
    const char *key;          /* name in the save file: never change it */
    const char *name;
    int price;                /* coins, 0 = owned from the start */
} Outfit;
extern const Outfit OUTFITS[OUTFIT_COUNT];
#endif
