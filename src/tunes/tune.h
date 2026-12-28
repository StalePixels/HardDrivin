#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

/* The two tunes of the original, played from its own data, and the engine. */

#define MUSIC_FIRST 0xC0C0
#define MUSIC_LENGTH 4500
extern uint8_t music[MUSIC_LENGTH];     /* MUSIC.DAT, in the bank of the player */

#define TUNE_CHALLENGE 0
#define TUNE_TITLE 1
void tune_start(uint8_t n);
void tune_step(void);                   /* 50 times a second */
extern uint8_t tune_on, tune_fade, tune_volume;
extern uint8_t ay[14];                  /* the registers, as the chip has them */

void *sound_start(void *n);             /* a tune, or SOUND_ENGINE or SOUND_OFF */
void *sound_tick(void);                 /* each frame, from the interrupt */
#define SOUND_ENGINE 8
#define SOUND_OFF 9
#define SOUND_FADE 10           /* the tune gets quieter and ends */

#endif
