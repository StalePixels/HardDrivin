#include <string.h>
#include "view.h"

/* Reads the models of the original into a form that is quick to use. */

static int8_t shape[MOST_POINTS][3];

/* Where a face looks, from a line that stands on it and points outwards. */
static uint8_t side_of(int16_t x, int16_t y, int16_t z)
{
    int16_t ax = x < 0 ? -x : x, az = z < 0 ? -z : z, ay = y < 0 ? -y : y;
    uint8_t a;

    if (ay > ax && ay > az)
        return y < 0 ? 255 : 254;
    /* The yaw by eighths of a turn, and between them by the ratio. */
    if (ax < az)
        a = (uint8_t)((int32_t)ax * 32 / (az ? az : 1));
    else
        a = 64 - (uint8_t)((int32_t)az * 32 / (ax ? ax : 1));
    if (z < 0)
        a = 128 - a;
    if (x < 0)
        a = (uint8_t)-a;
    return a >> 1;
}

void models_read(void)
{
    static uint8_t kind, flags, i, h, n, count;
    static uint16_t paint;
    static const uint8_t order[8] = { 1, 2, 8, 4, 64, 128, 32, 16 };
    static const uint8_t signs[8] = { 0, 1, 3, 2, 6, 7, 5, 4 };
    uint16_t a;
    const int8_t *p, *q, *r;
    int16_t ux, uy, uz, vx, vy, vz;
    model_t *k = models;

    paint = 0;
#ifndef HOST
    memcpy(face_paint, paint_table, MOST_PARTS);
#endif
    for (kind = 0; kind != KINDS; ++kind, ++k) {
        a = TYPE_AT(2 * kind);
        k->flat = M8(a + 1) >> 7;
        k->shift = (M8(a + 1) & 127) - 1;
        k->radius = (uint16_t)M8(a) << (k->shift + 1);
        k->groups = &M8(a + 2);
        for (i = 0; i != kind; ++i)
            if (models[i].groups == k->groups)
                break;
        if (i != kind) {
            k->paint = models[i].paint;
            continue;
        }
        k->paint = paint;
        count = 0;
        for (a += 2; (flags = M8(a)) != 0; a += 4)
            for (i = 0; i != 8; ++i)
                if (flags & order[i]) {
                    shape[count][0] = signs[i] & 1 ? -(int8_t)M8(a + 1) : (int8_t)M8(a + 1);
                    shape[count][1] = signs[i] & 2 ? -(int8_t)M8(a + 2) : (int8_t)M8(a + 2);
                    shape[count][2] = signs[i] & 4 ? -(int8_t)M8(a + 3) : (int8_t)M8(a + 3);
                    ++count;
                }
        for (++a; (h = M8(a)) != 0; a += n + 1) {
            n = h & 15;
            if (!(h & 128)) {
                i = n > 4 ? 2 : 1;
                p = shape[M8(a + 1) / 5];
                q = shape[M8(a + 1 + i) / 5];
                r = shape[M8(a + 1 + 2 * i) / 5];
                ux = q[0] - p[0]; uy = q[1] - p[1]; uz = q[2] - p[2];
                vx = r[0] - q[0]; vy = r[1] - q[1]; vz = r[2] - q[2];
                face_side[paint] = side_of(((int32_t)uz * vy - (int32_t)uy * vz) >> 3,
                    ((int32_t)ux * vz - (int32_t)uz * vx) >> 3, ((int32_t)uy * vx - (int32_t)ux * vy) >> 3);
            }
            ++paint;
        }
    }
}
