#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>

/* The pages of text. Each one is drawn on the hidden picture by page_draw. */
#define PAGE_CREDITS 0
#define PAGE_OPTIONS 1
#define PAGE_SIDE 2
#define PAGE_TRACK 3            /* the map, and the text letter by letter */
#define PAGE_GEARS 4
#define PAGE_OVER 5
#define PAGE_RULES 6
#define PAGE_LOST 7
#define PAGE_WON 8
#define PAGE_OUT 9              /* disqualified */

void *page_draw(void *n);
#define FADE_START 0            /* the text of the first pages is black from now on */
#define FADE_IN 1
#define FADE_OUT 2
#define FADE_END 3
void *fade(void *what);
/* One more letter of text n, 0 to 2, on both pictures. Returns 0 at its end. */
void *letter_next(void *n);
void *gears_draw(void);         /* the frame round the choice, and the seconds */
extern uint8_t gears_left;      /* BCD */

#endif
