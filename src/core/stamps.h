/* The stamp book: one stamp for each place of places.h the player has driven through. It is kept in garage.txt, a line
 * per stamp. All of them win the CAPYBARA VAN: whoever gives the car reads stamps_full(). */
#ifndef CR_STAMPS_H
#define CR_STAMPS_H
#include "places.h"
#include <stdio.h>

int stamps_count(void);
bool stamps_has(int place);
bool stamps_full(void);       /* the book is complete */
bool stamps_give(int place);  /* false if it was there already */

/* called by garage.c */
bool stamps_bank(void);       /* true: there are new ones to save */
void stamps_reset(void);
bool stamps_read(const char *line);
void stamps_write(FILE *f);
#endif
