/* The tunes of the original in a Z80 core, and ours: the registers of each frame. usage: host MUSIC TUNE FRAMES */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "tune.h"
static uint8_t m[65536], reg[16], chosen;
static uint8_t rd(void *u, uint16_t a) { (void)u; return m[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; m[a] = v; }
static uint8_t in(z80 *z, uint8_t p) { (void)z; (void)p; return 255; }
static void out(z80 *z, uint8_t p, uint8_t v) { (void)p; if (z->b == 0xFF) chosen = v & 15; else if (z->b == 0xBF) reg[chosen] = v; }
int main(int c, char **v)
{
    static z80 z;
    int tune = atoi(v[2]), frames = atoi(v[3]), starts = 0, bad = 0;
    FILE *f = fopen(v[1], "rb");
    (void)c;
    if (!f || fread(m + MUSIC_FIRST, 1, MUSIC_LENGTH, f) != MUSIC_LENGTH) return 2;
    memcpy(music, m + MUSIC_FIRST, MUSIC_LENGTH);
    z80_init(&z); z.read_byte = rd; z.write_byte = wr; z.port_in = in; z.port_out = out;
#define CALL(a) do { z.sp = 0x8000; m[0x8000] = 0; m[0x8001] = 0x10; z.pc = a; while (z.pc != 0x1000) z80_step(&z); } while (0)
    z.a = tune; CALL(0xC241);
    tune_start(tune);
    for (int n = 0; n < frames; n++) {
        CALL(0xC261); tune_step();
        for (int i = 0; i < 11; i++) {
            if (i == 6 && (reg[7] & 0x38) == 0x38) continue;
            if (i < 6 && (reg[7] >> (i >> 1) & 1)) continue;    /* nobody hears it */
            int mask = i == 6 ? 31 : i == 7 ? 63 : i < 6 && i & 1 ? 15 : 255;
            if ((reg[i] ^ ay[i]) & mask && !bad++) { printf("tune %d frame %d register %d: %02x, original %02x\n", tune, n, i, ay[i], reg[i]); return 1; }
        }
        starts += tune_on;
    }
    printf("tune %d: %d frames equal\n", tune, frames);
    return 0;
}
