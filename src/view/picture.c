#include <string.h>
#ifndef HOST
#include <arch/zxn.h>
#endif
#include "view.h"
#include "../game.h"
#include "../ui/ui.h"

/* One picture: where the car and the others are now, the sky and the ground,
 * and the polygons. */

#define HILLS 32                        /* rows of the mountains */

extern uint8_t fill_top, bar_row, bars[24], hills_to, hills_rows, hills_x;
extern uint8_t *hills_from;
void bars_fill(void);
extern int16_t tilt_row, tilt_step;
extern uint8_t hills_top[256];
void hills_copy(void);
void hills_tilt(void);

static int16_t between(int16_t a, int16_t b)
{
    return a * 2 + along(b - a);
}

static uint16_t angle(int8_t a, int8_t b)
{
    return ((uint16_t)(uint8_t)a << 8) + (uint16_t)((int16_t)(int8_t)(b - a) * part);
}

static void move_all(void)
{
    static uint8_t i;
    const thing_t *a = things_was, *b = things;
    place_t *p = places;
    uint16_t from, to;

    eye.x = between(car_was.x, car_is.x);
    eye.y = between(car_was.y, car_is.y);
    eye.z = between(car_was.z, car_is.z);
    eye.pitch = angle(car_was.pitch, car_is.pitch);
    eye.roll = angle(car_was.roll, car_is.roll);
    from = (uint16_t)(uint8_t)car_was.yaw << 8 | yaw_part_was;
    to = (uint16_t)(uint8_t)car_is.yaw << 8 | yaw_part_is;
    eye.yaw = from + (int16_t)((int32_t)(int16_t)(to - from) * part >> 8);
    for (i = 0; i != TRACK_FIRST; ++i, ++a, ++b, ++p) {
        if (!p->type)
            continue;
        p->x = between(a->at.x, b->at.x);
        p->y = between(a->at.y, b->at.y);
        p->z = between(a->at.z, b->at.z);
        p->pitch = angle(a->at.pitch, b->at.pitch);
        p->yaw = angle(a->at.yaw, b->at.yaw);
        p->roll = angle(a->at.roll, b->at.roll);
    }
}

/* Ground on the side of the horizon where it is when the car leans: the screen
 * cut by the line a * x + b * y + c = 0. */
static void ground_cut(void)
{
    static const int16_t xs[4] = { -128, 128, 128, -128 }, ys[4] = { -64, -64, 64, 64 };
    static int32_t d[4];
    static uint8_t i, j, n;
    int16_t x, y, t;
    uint8_t *start = list_end;

    for (i = 0; i != 4; ++i)
        d[i] = ((int32_t)eye_m[3] * xs[i] + (int32_t)eye_m[4] * ys[i] + ((int32_t)eye_m[5] << 8)) >> 8;
    n = 0;
    list_end += 2;
    for (i = 0; i != 4; ++i) {
        j = (i + 1) & 3;
        if (d[i] > 0) {
            corner(xs[i] + 128, ys[i] + 64);
            ++n;
        }
        if ((d[i] > 0) != (d[j] > 0)) {
            t = (int16_t)((d[i] << 7) / (d[i] - d[j]));
            x = xs[i] + (int16_t)((int32_t)(xs[j] - xs[i]) * t >> 7);
            y = ys[i] + (int16_t)((int32_t)(ys[j] - ys[i]) * t >> 7);
            corner(x + 128, y + 64);
            ++n;
        }
    }
    if (n < 3) {
        list_end = start;
        return;
    }
    start[0] = n;
    start[1] = GROUND;
}

#define BAR_NONE 255                    /* fill.asm leaves these rows as they are */

static uint8_t *bar;
static uint8_t bar_left;

static void bar_put(uint8_t colour, int16_t rows)
{
    if (rows <= 0 || !bar_left)
        return;
    if (rows > bar_left)
        rows = bar_left;
    *bar++ = colour;
    *bar++ = (uint8_t)rows;
    bar_left -= (uint8_t)rows;
}

/* The sky by bands down to the mountains at the row of the horizon. Then below
 * the ground, or for a car that leans more sky, which the ground is drawn on. */
static void bars_make(int16_t row, uint8_t below)
{
    static uint8_t i;
    int16_t top = row - HILLS - 6 * 14;

    bar = bars;
    bar_left = VIEW_H;
    bar_row = 0;
    if (top > 0)
        bar_put(SKY, top);
    for (i = 1; i != 7; ++i) {
        top += 14;
        if (top > 0)
            bar_put(SKY + i, top < 14 ? top : 14);
    }
    if (row > 0 && below == GROUND)
        bar_put(BAR_NONE, row < HILLS ? row : HILLS);   /* the mountains fill these */
    bar_put(below, bar_left);
    bar[0] = bar[1] = 0;            /* the end */
}

static uint8_t level;           /* the horizon is along a row */
static uint8_t leans;           /* it is not, but the mountains can follow it */
static int16_t horizon;

static void horizon_find(void)
{
    int16_t low;

    level = eye_m[4] > 8000 && eye_m[3] < 80 && eye_m[3] > -80;
    leans = 0;
    horizon = VIEW_H;
    if (eye_m[4] < 8000)
        return;
    horizon = 64 - (int16_t)(((int32_t)eye_m[5] << 8) / eye_m[4]);
    if (level)
        return;
    if (eye_m[3] > 6000 || eye_m[3] < -6000 || eye_m[5] > 4000 || eye_m[5] < -4000)
        return;
    tilt_step = -(int16_t)(((int32_t)eye_m[3] << 8) / eye_m[4]);
    tilt_row = ((uint16_t)(horizon - HILLS) << 8) - (tilt_step << 7);
    low = horizon + ((tilt_step < 0 ? -tilt_step : tilt_step) >> 1);
    leans = low <= 96 && low - tilt_step - HILLS > -90;
}

/* The windscreen breaks. */
static void cracks_put(void)
{
    const uint8_t *c = cracks;

    for (; *c; c += 4) {
        *list_end++ = 2 | 128;
        *list_end++ = 226;
        corner(c[0], c[1]);
        corner(c[2], c[3]);
    }
    *list_end = 0;
}

#ifndef HOST
static void pages_set(uint8_t first)
{
    ZXN_NEXTREGA(REG_MMU0, first);
    ZXN_NEXTREGA(REG_MMU1, first + 1);
    ZXN_NEXTREGA(REG_MMU2, first + 2);
    ZXN_NEXTREGA(REG_MMU3, first + 3);
}

static void hills_draw(void)
{
    int16_t top = horizon - HILLS, rows = HILLS, skip = 0;
    uint8_t slot3;

    if (top < 0) {
        skip = -top;
        rows -= skip;
        top = 0;
    }
    if (top + rows > VIEW_H)
        rows = VIEW_H - top;
    if (rows <= 0)
        return;
    hills_to = (uint8_t)top;
    hills_rows = (uint8_t)rows;
    hills_x = (uint8_t)(eye.yaw >> 5);
    /* They touch two pages of the view, so one at an end is free for their picture. */
    slot3 = top + rows <= 96;
    if (slot3) {
        hills_from = (uint8_t *)(0x6000 + ((uint16_t)skip << 8));
        ZXN_NEXTREG(REG_MMU3, PAGE_HILLS);
        hills_copy();
        ZXN_NEXTREGA(REG_MMU3, back + 3);
    } else {
        hills_from = (uint8_t *)((uint16_t)skip << 8);
        ZXN_NEXTREG(REG_MMU0, PAGE_HILLS);
        hills_copy();
        ZXN_NEXTREGA(REG_MMU0, back);
    }
}

#define NO_ROW 0x7FFF

/* For each of the three pictures: the row of its horizon, and the highest row
 * that has more than sky. Above that the sky can stay when the row is the same. */
static int16_t sky_row[PICTURES] = { NO_ROW, NO_ROW, NO_ROW };
static uint8_t sky_top[PICTURES];

/* Leaves out the bars, or parts of them, that are there already. */
static void bars_cut(void)
{
    static uint8_t rows;
    uint8_t *b = bars;

    if (sky_row[back_number] != horizon)
        return;
    rows = sky_top[back_number];
    bar_row = rows;
    for (; b[1] <= rows; b += 2)
        rows -= b[1];
    b[1] -= rows;
    if (b != bars)
        memmove(bars, b, (uint8_t)(bars + sizeof bars - b));
}

/* The pages of text draw over the pictures. */
void *sky_forget(void)
{
    sky_row[0] = sky_row[1] = sky_row[2] = NO_ROW;
    return 0;
}

void *picture_make(void)
{
    static uint8_t i;

    move_all();
    scene_turn();
    horizon_find();
    list_end = list;
    if (!level)
        ground_cut();
    ZXN_NEXTREG(REG_MMU2, PAGE_MODELS);
    scene_build();
    if (race.crash)
        cracks_put();
    pages_set(back);
    if (level) {
        bars_make(horizon, GROUND);
        bars_cut();
        bars_fill();
        hills_draw();
        sky_row[back_number] = horizon;
    } else {
        bars_make(horizon, SKY_LOW);
        bars_fill();
        if (leans) {
            hills_x = (uint8_t)(eye.yaw >> 5);
            hills_from = (uint8_t *)0x6000;
            ZXN_NEXTREG(REG_MMU3, PAGE_HILLS_TURNED);
            hills_tilt();
            ZXN_NEXTREGA(REG_MMU3, back + 3);
        }
        sky_row[back_number] = NO_ROW;
    }
    fill_top = VIEW_H - 1;
    list_fill();
    text_shade = 1;
    for (i = 0; i != note_count; ++i) {
        ink_set(notes[i].ink);
        text_at = notes[i].at;
        text_big(notes[i].text);
        if (notes[i].at >> 8 < fill_top)
            fill_top = notes[i].at >> 8;
    }
    sky_top[back_number] = fill_top;
    ZXN_NEXTREG(REG_MMU0, 255);
    ZXN_NEXTREG(REG_MMU1, 255);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
    return 0;
}
/* The tables at the top of the bank: 65536 / n, and 65536 * 256 / n from 256 on. */
static void tables_make(void)
{
    static uint16_t n;
    uint16_t v;
    uint8_t *low = (uint8_t *)0xFA00;

    low[0] = low[256] = low[1] = low[257] = 255;
    for (n = 2; n != 256; ++n) {
        v = (uint16_t)(65536UL / n);
        low[n] = (uint8_t)v;
        low[n + 256] = v >> 8;
    }
    low = (uint8_t *)0xF800;
    low[0] = low[256] = 255;
    for (n = 1; n != 256; ++n) {
        v = (uint16_t)(16777216UL / (n + 256));
        low[n] = (uint8_t)v;
        low[n + 256] = v >> 8;
    }
}

/* Once, when the program starts: the tables, and the mountains by columns. */
void *view_start(void)
{
    static uint8_t x, y, top;
    const uint8_t *from;
    uint8_t *to = (uint8_t *)0x6000;

    tables_make();
    ZXN_NEXTREG(REG_MMU2, PAGE_HILLS);
    ZXN_NEXTREG(REG_MMU3, PAGE_HILLS_TURNED);
    x = 0;
    do {
        from = (const uint8_t *)0x4000 + x;
        top = 32;
        for (y = 0; y != 32; ++y, from += 256) {
            *to++ = *from;
            if (top == 32 && *from != SKY_LOW)
                top = y;
        }
        hills_top[x] = top;
    } while (++x);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
    return 0;
}
#endif
