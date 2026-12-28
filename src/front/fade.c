#include <arch/zxn.h>
#include "palette/palette.h"
#include "../game.h"
#include "front.h"

/* The text of the first pages comes and goes through the colours of the
 * Spectrum, as in the original. It has 24 colours of its own for that, from
 * index 0 on: three inks of 8 rows. The road uses them later. */

#define COLOURS 24
#define STEP 3                  /* frames */

static uint8_t kept[2 * COLOURS];
static const uint8_t inks[COLOURS] = {
    0xFF, 0xFF, 0xFF, 0xDB, 0xDB, 0xB7, 0xB7, 0x92, 0xFD, 0xFD, 0xFD, 0xF4, 0xF4, 0xF4, 0xAC, 0xAC,
    0x9B, 0x9B, 0x9B, 0x33, 0x33, 0x33, 0x0A, 0x0A };
/* Black, blue, red, magenta, green, cyan, yellow. White is the last step. */
static const uint8_t steps[7] = { 0x00, 0x03, 0xE0, 0xE7, 0x1C, 0x1F, 0xFC };

static void show(uint8_t step)
{
    static uint8_t i;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (i = 0; i != COLOURS; ++i)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, step == 7 ? inks[i] : steps[step]);
}

void *fade(void *arg)
{
    static uint8_t step, i, last;
    uint8_t what = (uint8_t)(uint16_t)arg;

    if (what == FADE_START) {
        sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_0, 0, kept, COLOURS);
        show(0);
        return 0;
    }
    if (what == FADE_END) {
        ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
        ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
        for (i = 0; i != 2 * COLOURS; ++i)
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, kept[i]);
        return 0;
    }
    for (step = 0; step != 8; ++step) {
        show(what == FADE_IN ? step : 7 - step);
        for (i = 0; i != STEP; ++i) {
            last = frames;
            while (frames == last)
                ;
        }
    }
    return 0;
}
