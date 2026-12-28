/* What src/view/points.asm does, in C for the Mac. */
#ifdef HOST
#include <stdlib.h>
#include "view.h"

int16_t thing_m[9], thing_x, thing_y, thing_z;
const uint8_t *part_at, *part_paint, *part_side;
uint8_t part_yaw, part_colour, part_front, part_flat, part_deep, corners[256];
deep_t deep[64];
static int count;

int16_t scale(int16_t a, int16_t b)
{
    int s = a * b < 0 ? -1 : 1;
    return (int16_t)(s * ((s * a * b + 8192) >> 14));
}

int16_t scale_part(int16_t a, int16_t b)
{
    return (int16_t)(16384L * a / b);
}

int16_t sine16(uint16_t a)
{
    int from = sine_table[a >> 8], d = sine_table[(a >> 8) + 1] - from;
    return (int16_t)(from + d * (a & 255) / 256);
}

void matrix_down(uint8_t n)
{
    for (int i = 0; i < 9; i++) thing_m[i] >>= n;
}

int8_t rough_s, rough_c, rough_x, rough_z, rough_size;

uint8_t outside_view(void)
{
    int deep = (rough_s * rough_x + rough_c * rough_z) >> 7, side = (rough_c * rough_x - rough_s * rough_z) >> 7;
    return deep + rough_size < 0 || (deep >> 1) - (abs(side) - rough_size) < 0;
}

static int divide(int v, int z)
{
    int k = -1, m = z << 1;
    while (m > 511) m >>= 1, k++;
    long over = 65536L * 256 / m, r = labs((long)v) * (over > 65535 ? 65535 : over);
    r = k < 0 ? r >> 15 : (r + (1L << (15 + k))) >> (16 + k);
    if (r > 16383) r = 16383;
    return v < 0 ? -r : r;
}

static void point(int x, int y, int z)
{
    uint8_t *c = corners + 5 * count;
    deep[count++] = (deep_t){ x, y, z };
    c[0] = 128;
    if (z < NEAR_Z) return;
    int sx = 128 + divide(x, z), sy = 64 + divide(y, z);
    c[1] = sx; c[2] = sx >> 8; c[3] = sy; c[4] = sy >> 8;
    c[0] = (sx < 0 ? 1 : sx > 255 ? 2 : 0) | (sy < 0 ? 4 : sy > 127 ? 8 : 0);
}

void points_make(void)
{
    static const uint8_t bits[8] = { 1, 2, 8, 4, 64, 128, 32, 16 }, signs[8] = { 0, 1, 3, 2, 6, 7, 5, 4 };
    count = 0;
    for (; *part_at; part_at += 4) {
        int c[3], p[3][3];
        for (int i = 0; i < 3; i++) c[i] = (int8_t)part_at[1 + i];
        for (int i = 0; i < 9; i++) p[i / 3][i % 3] = thing_m[i] * c[i % 3] / 256;
        for (int i = 0; i < 8; i++) if (*part_at & bits[i]) {
            int v[3];
            for (int k = 0; k < 3; k++) { v[k] = 0; for (int j = 0; j < 3; j++) v[k] += signs[i] >> j & 1 ? -p[k][j] : p[k][j]; }
            point(thing_x + v[0], thing_y + v[1], thing_z + v[2]);
        }
    }
    part_at++;
}

uint16_t part_turn;
uint8_t part_shift, part_same;

void points_level(void)
{
    int s = sine16(part_turn) >> (5 - part_shift), c = sine16(part_turn + 16384) >> (5 - part_shift);
    int16_t t[9] = { c, 0, s, 0, 16384 >> (5 - part_shift), 0, -s, 0, c };
    for (int i = 0; i < 9; i++) thing_m[i] = t[i];
    points_make();
}

static int at(int i, int k) { return (int16_t)(corners[i + k] | corners[i + k + 1] << 8); }

static void put(int n, int colour, const uint8_t *c)
{
    *list_end++ = n; *list_end++ = colour;
    for (n &= 15; n--; c++) for (int k = 1; k < 5; k++) *list_end++ = corners[*c + k];
}

void parts_make(void)
{
    static const uint8_t by_yaw[16] = { 5, 6, 6, 6, 5, 4, 3, 2, 1, 1, 1, 1, 2, 3, 4, 5 };
    part_front = 0;
    for (; *part_at; part_at += 1 + (*part_at & 15), part_paint++, part_side++) {
        int h = *part_at, n = h & 15, all = 143, any = 0, s = *part_side;
        const uint8_t *c = part_at + 1;
        if (h & 128 && h & 64 && !part_front) continue;
        if (!(h & 128)) part_front = 0;
        for (int i = 0; i < n; i++) all &= corners[c[i]], any |= corners[c[i]];
        if (all) continue;
        if (h & 128) { if (!(any & 128)) put(n | 128, *part_paint << 3 | 7, c); continue; }
        part_colour = *part_paint << 3 | (s == 255 ? 5 : s == 254 ? 1 : by_yaw[(uint8_t)(2 * s + part_yaw - 0x88) >> 4]);
        if (any & 128) { face_cut(c, n); continue; }
        int j = n > 4 ? 2 : 1;
        long a = (long)(at(c[j], 1) - at(c[0], 1)) * (at(c[2 * j], 3) - at(c[j], 3)) - (long)(at(c[j], 3) - at(c[0], 3)) * (at(c[2 * j], 1) - at(c[j], 1));
        if (a <= 0 && !part_flat) continue;
        part_front = 1;
        put(n, part_colour, c);
    }
}
#endif
