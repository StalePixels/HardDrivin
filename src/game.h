#ifndef GAME_H
#define GAME_H

#include <stdint.h>

/* The pages of the game. main.c and banks.mk have those of the code: 32 to 41. */
#define RULES_BANK 16
#define VIEW_BANK 17
#define FRONT_BANK 18
#define SOUND_BANK 19
#define SOUND_BANK_LOW 38
#define SOUND_BANK_HIGH 39
#define PICTURES 3              /* one shows, one waits for the next frame, one is drawn */
#define PAGE_PICTURE_1 18       /* 6 pages each */
#define PAGE_PICTURE_2 48
#define PAGE_PICTURE_3 78
/* The original from 0x4000 on, each page as it was: 0x4000 is in PAGE_ORIG, 0x6000 in the next one. */
#define PAGE_ORIG 54
#define PAGE_ORIG_6 55          /* the paths */
#define PAGE_ORIG_8 56
#define PAGE_ORIG_A 57
#define PAGE_ORIG_C 58
#define PAGE_ORIG_E 59
#define PAGE_MODELS 60          /* its models, from the start of the page */
#define PAGE_HILLS 61           /* the mountains, 256 x 32 */

#define PAGE_PANEL 68           /* the dashboard, 2 pages, and the wheel */
#define PAGE_PANEL_2 69
#define PAGE_PANEL_WHEEL 70
#define PAGE_MAP 71             /* the track map, 3 pages */
#define PAGE_REPLAY 74          /* the last passes */
#define PAGE_HILLS_TURNED 76    /* the mountains by columns */
#define PAGE_RECORD 75          /* the path of the challenge lap */

#define PASS_UNITS 60           /* a pass is a fifth of a second, a frame is 6 units at 50 Hz and 5 at 60 Hz */

extern volatile uint8_t frames; /* counts the frames */
extern uint8_t frame_units;
extern uint8_t back;            /* the first page of the picture that is drawn */
extern uint8_t back_number;     /* 0 to 2 */
extern const uint8_t picture_pages[PICTURES];

extern uint8_t passes;          /* counts the passes */
extern int16_t engine_speed;    /* what the engine sounds like */
extern uint8_t engine_on;

#endif
