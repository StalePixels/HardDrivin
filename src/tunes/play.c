#include <z80.h>
#include "../game.h"
#include "tune.h"

/* What the interrupt plays. The tunes run 50 times a second at 50 and 60 Hz. */

#define ENGINE_LOW 0x14E6       /* the period of the engine when the car stands */

static uint8_t engine, sum;

static void chip_write(void)
{
    static uint8_t i;

    for (i = 0; i != 11; ++i) {
        z80_outp(0xFFFD, i);
        z80_outp(0xBFFD, ay[i]);
    }
}

void *sound_start(void *arg)
{
    uint8_t n = (uint8_t)(uint16_t)arg;

    if (n == SOUND_FADE) {
        tune_fade = 1;
        return 0;
    }
    tune_on = 0;
    engine = n == SOUND_ENGINE;
    ay[7] = engine ? 0x38 : 0xBF;
    ay[8] = ay[9] = ay[10] = 0;
    if (n < SOUND_ENGINE)
        tune_start(n);
    chip_write();
    return 0;
}

static void tone(uint8_t i, uint16_t period)
{
    ay[i] = (uint8_t)period;
    ay[i + 1] = period >> 8;
}

void *sound_tick(void)
{
    uint16_t p;

    if (engine) {
        p = ENGINE_LOW - 2 * (uint16_t)engine_speed;
        tone(0, p);
        tone(2, p + 0x5A);
        tone(4, p + 0x5A + 0x32);
        ay[8] = ay[9] = ay[10] = engine_on ? 15 : 0;
        chip_write();
        return 0;
    }
    if (!tune_on)
        return 0;
    sum += frame_units;
    if (sum < 6)
        return 0;
    sum -= 6;
    tune_step();
    chip_write();
    if (tune_fade && !tune_volume)
        tune_on = 0;
    return 0;
}
