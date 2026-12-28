#include "rules.h"

/* a * n / 128, cut towards zero. A carry is left when the result is below zero,
 * and the sums of the original take it in. -128 counts as 0. The Next has mul.asm. */
#ifdef HOST
int16_t mul(int8_t a, int16_t n)
{
    uint8_t down = (uint8_t)a >> 7 ^ (uint8_t)((uint16_t)n >> 15);
    uint8_t b = (a < 0 ? -a : a) & 127;
    uint16_t m = n < 0 ? -(uint16_t)n : (uint16_t)n;
    uint16_t r = (uint16_t)((uint32_t)b * m >> 7);

    carry = down && r;
    return down ? (int16_t)-r : (int16_t)r;
}
#endif

int16_t add_mul(int16_t s, int8_t a, int16_t n)
{
    int16_t r = mul(a, n);

    return s + r + carry;
}

/* The product of two signed bytes by quarter squares, as the original rounds it. */
int8_t mul8(int8_t a, int8_t b)
{
    uint8_t d = (uint8_t)((a >> 1) - (b >> 1));

    return (int8_t)(B8(0x9200 | (uint8_t)(d + b)) - B8(0x9200 | d));
}

int8_t sine(uint8_t a)
{
    return (int8_t)B8(0x9300 | a);
}

int8_t cosine(uint8_t a)
{
    return (int8_t)B8(0x9300 | (uint8_t)(a + 64));
}

/* A sum out of range changes its sign in the original. */
static int8_t sum(int8_t a, int8_t b)
{
    int16_t s = a + b;
    int8_t c = (int8_t)s;

    if (s == c)
        return c;
    return c == -128 ? 127 : (int8_t)-c;
}

static int8_t less(int8_t a, int8_t b)
{
    int16_t s = a - b;
    int8_t c = (int8_t)s;

    if (s == c)
        return c;
    return c == -128 ? 127 : (int8_t)-c;
}

void turn_matrix(int8_t *m, int8_t pitch, int8_t yaw, int8_t roll)
{
    int8_t sp = sine(pitch), cp = cosine(pitch), sy = sine(yaw), cy = cosine(yaw), sr = sine(roll), cr = cosine(roll);

    if (!(pitch | roll)) {
        m[0] = cy; m[1] = 0; m[2] = sy;
        m[3] = 0; m[4] = 127; m[5] = 0;
        m[6] = -sy; m[7] = 0; m[8] = cy;
        return;
    }
    m[0] = mul8(cr, cy);
    m[1] = -sr;
    m[2] = mul8(sy, cr);
    m[3] = sum(mul8(mul8(cy, cp), sr), mul8(sy, sp));
    m[4] = mul8(cr, cp);
    m[5] = less(mul8(mul8(sy, cp), sr), mul8(cy, sp));
    m[6] = less(mul8(mul8(cy, sp), sr), mul8(sy, cp));
    m[7] = mul8(cr, sp);
    m[8] = sum(mul8(mul8(sy, sp), sr), mul8(cy, cp));
}

/* The square root of a sum of squares, from the original's table. */
uint8_t root(uint16_t n)
{
    uint8_t h = n >> 8, t;

    if (!h) {
        t = B8(0x9400 | (uint8_t)n);
        return (uint8_t)((t >> 4) + (t >> 3 & 1)) & 15;
    }
    if (h < 4) {
        t = B8(0x9400 | (uint8_t)(n >> 2));
        return (uint8_t)((t >> 3) + (t >> 2 & 1)) & 31;
    }
    if (h < 16) {
        t = B8(0x9400 | (uint8_t)(n >> 4));
        return (t >> 2) + (t >> 1 & 1);
    }
    if (h < 64) {
        t = B8(0x9400 | (uint8_t)(n >> 6));
        return (t >> 1) + (t & 1);
    }
    return B8(0x9400 | h);
}
