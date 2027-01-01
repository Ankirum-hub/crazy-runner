#include "outfits.h"

const Outfit OUTFITS[OUTFIT_COUNT] = {
    [OUT_UNIFORM]  = { "school",   "SCHOOL UNIFORM",     0 },
    [OUT_OFFICE]   = { "office",   "OFFICE LADY",      500 },
    [OUT_RACER]    = { "racer",    "STREET RACER",    1000 },
    [OUT_MAID]     = { "maid",     "MAID",            2000 },
    [OUT_HAKAMA]   = { "hakama",   "HAKAMA",          3500 },
    [OUT_IDOL]     = { "idol",     "IDOL",            6000 },
    [OUT_DESIGNER] = { "designer", "DESIGNER",       10000 },
    [OUT_PRINCESS] = { "princess", "PRINCESS",       20000 },
    [OUT_KIMONO]   = { "kimono",   "KIMONO",         15000 },
    [OUT_RABBIT]   = { "rabbit",   "BUNNY GIRL",     25000 },
    [OUT_CAPYBARA]  = { "capybara", "CAPYBARA",           0 }, /* not for sale: see garage_has_outfit */
};
_Static_assert(OUTFIT_COUNT <= OUTFIT_MAX, "Garage.clothes is too small");
