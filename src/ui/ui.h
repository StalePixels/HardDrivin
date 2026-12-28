#ifndef UI_H
#define UI_H

#include <stdint.h>
#include "../game.h"

/* Texts and the dashboard. text.asm and the note functions are in main memory,
 * panel.c and the pages are in bank front. */

extern uint16_t text_at;                /* row * 256 + column */
extern uint8_t text_ink[8], text_shade;
extern uint8_t font_big[456], font_small[216];
void text_big(const uint8_t *text) __z88dk_fastcall;
void text_small(const uint8_t *text) __z88dk_fastcall;

#define AT(x, y) ((uint16_t)((y) << 8 | (x)))
#define PEN_WHITE 0
#define PEN_YELLOW 1
#define PEN_RED 2
#define PEN_SKY 3
#define PEN_GREEN 4
void ink_set(uint8_t n);
uint8_t number(uint8_t *to, uint8_t bcd);       /* two digits, a space for a 0 in front */
#define SPACE 36
#define COLON 38
#define LAST 128                        /* on the last letter of a text */

/* A text of the original, by its address. Changes MMU3 and puts it back. */
void note_copy(uint8_t *to, uint16_t from);

/* What the race says over the picture of the road, at most 4 texts. The codes
 * are copied when a pass has changed them. */
typedef struct {
    uint16_t at;
    uint8_t ink;
    uint8_t text[28];
} note_t;
#define NOTES 5
extern note_t notes[NOTES];
extern uint8_t note_count;
void notes_make(void);                  /* after each pass */
void notes_crash(void);

/* The dashboard, on the third part of the hidden picture. */
void *panel_draw(void);                 /* bank front */
extern int16_t rpm_was, rpm_is, speed_was, speed_is;
extern uint8_t panel_all[PICTURES];            /* set: draw all of it on that picture */
extern uint8_t panel_lines[PICTURES];          /* set: draw its two lines of text again */
#define TEXT_SCORE 0
#define TEXT_LAP 1
#define TEXT_WORD 2
#define TEXT_WORD_2 3
#define TEXT_GEAR_TOP 4
#define TEXT_GEAR_LOW 5
#define TEXT_BEAT 6
#define TEXT_CHALLENGE 7
extern uint8_t panel_text[8][14];
void panel_texts(void);                 /* at the start of a race */
void panel_lap(void);                   /* after a lap */
void time_text(uint8_t *to, const uint8_t *time);       /* 7 letters */
extern uint8_t cracks[69];              /* the lines of the broken windscreen */

#endif
