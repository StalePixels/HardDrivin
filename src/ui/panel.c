#include <string.h>
#include "../game.h"
#include "../mem_slots.h"
#include "../view/view.h"
#include "ui.h"

/* The dashboard. Its rows of the hidden picture are at 0x0000 and its own
 * picture is at 0x4000, so a pixel is cleaned by a copy from 0x4000 on. What
 * changes is drawn again only when it differs from what that picture shows. */

#define CLEAN 0x4000
#define RPM_X 100
#define SPEED_X 156
#define DIAL_Y 32
#define NEEDLE 17
#define MARK 238

typedef struct {
    uint8_t rpm, speed;         /* the angles of the needles */
    uint8_t score[6], lap[7];   /* their letters */
    uint8_t steer, gear, pass;
} shown_t;

static shown_t shown[PICTURES];

static const uint8_t *const cleaned = (const uint8_t *)CLEAN;

/* 256 * sine for a quarter of a turn, by 4 units of an angle. */
static const uint8_t quarter[17] = { 0, 25, 50, 74, 98, 121, 142, 162, 181, 198, 213, 226, 237, 245, 251, 255, 255 };

static int16_t way(uint8_t angle)
{
    uint8_t a = angle & 127, i, r;
    int16_t s;

    if (a > 64)
        a = 128 - a;
    i = a >> 2;
    r = a & 3;
    s = quarter[i];
    if (r)
        s += (quarter[i + 1] - quarter[i]) * r >> 2;
    return angle & 128 ? -s : s;
}

/* Two pixels wide, from the middle out. ink 0 cleans. */
static void needle(uint8_t x, uint8_t angle, uint8_t ink)
{
    static uint8_t i;
    int16_t c = way(angle + 64), s = way(angle);
    int16_t px = ((int16_t)x << 8) + 128, py = (DIAL_Y << 8) + 128;
    uint8_t *p;
    uint8_t flat = (c < 0 ? -c : c) > (s < 0 ? -s : s);

    for (i = 0; i != NEEDLE; ++i) {
        p = (uint8_t *)(((uint16_t)py & 0xFF00) | (uint8_t)((uint16_t)px >> 8));
        *p = ink ? ink : *(p + CLEAN);
        p += flat ? 256 : 1;
        *p = ink ? ink - 1 : *(p + CLEAN);
        px += c;
        py += s;
    }
}

static void clear(uint8_t x, uint8_t y, uint8_t w)
{
    static uint8_t i;
    uint8_t *p = (uint8_t *)AT(x, y);

    for (i = 0; i != 8; ++i, p += 256)
        memset(p, 216, w);
}

static uint8_t text[14];

/* Draws the letters that differ from those that show. */
static void letters_put(uint8_t *old, uint8_t n, uint8_t x, uint8_t y)
{
    static uint8_t one[1];
    const uint8_t *t = text;

    for (; n; --n, ++old, ++t, x += 4)
        if (*old != *t) {
            *old = *t;
            clear(x, y, 4);
            one[0] = *t | LAST;
            text_at = AT(x, y);
            text_small(one);
        }
}

static void score_text(void)
{
    static uint8_t i, n, d;

    n = 0;
    for (i = 0; i != 6; ++i) {
        d = race.score[2 - (i >> 1)];
        d = i & 1 ? d & 15 : d >> 4;
        text[i] = d || n || i == 5 ? d : SPACE;
        n |= d;
    }
}

/* The gears are two letters each: 0 and 2 above, 1 and 3 below. */
static void gear_put(uint8_t gear, uint8_t on)
{
    uint8_t x = gear & 2 ? 248 : 232, y = gear & 1 ? 48 : 24;

    clear(x, y, 8);
    ink_set(on ? PEN_YELLOW : PEN_GREEN);
    memcpy(text, panel_text[gear & 1 ? TEXT_GEAR_LOW : TEXT_GEAR_TOP] + (gear & 2 ? 4 : 0), 2);
    text[1] |= LAST;
    text_at = AT(x, y);
    text_small(text);
}

/* The marker of the wheel: two pixels that go from the middle. */
static void steer_put(uint8_t to)
{
    static uint8_t i;
    int8_t n = to & 8 ? (int8_t)(to | 0xF0) : (int8_t)to;
    uint8_t *p = (uint8_t *)AT(120, 9);

    for (i = 0; i != 2; ++i, p += 256) {
        memcpy(p, p + CLEAN, 16);
        p[n < -7 ? 0 : 7 + n] = MARK;
        p[n < -7 ? 1 : 8 + n] = MARK;
    }
}

static void small(uint8_t n, uint8_t x, uint8_t y)
{
    text_at = AT(x, y);
    text_small(panel_text[n]);
}

void *panel_draw(void)
{
    static uint8_t side, angle;
    shown_t *s;
    int16_t v;

    side = back_number;
    s = &shown[side];
    ZXN_NEXTREGA(REG_MMU0, back + 4);
    ZXN_NEXTREGA(REG_MMU1, back + 5);
    ZXN_NEXTREG(REG_MMU2, PAGE_PANEL);
    ZXN_NEXTREG(REG_MMU3, PAGE_PANEL_2);
    text_shade = 0;
    if (panel_all[side]) {
        panel_all[side] = 0;
        memcpy(0, cleaned, 0x4000);
        memset(s, 0xEE, sizeof *s);
        s->pass = passes - 1;
        ink_set(PEN_SKY);
        small(TEXT_SCORE, 8, 8);
        small(TEXT_LAP, 8, 24);
        ink_set(PEN_WHITE);
        small(TEXT_WORD, 232, 8);
        small(TEXT_WORD_2, 232, 16);
        s->rpm = s->speed = 0;
        panel_lines[side] = 1;
    }
    if (panel_lines[side]) {
        panel_lines[side] = 0;
        clear(0, 40, 48);
        clear(0, 48, 48);
        ink_set(PEN_YELLOW);
        small(TEXT_BEAT, 0, 40);
        small(TEXT_CHALLENGE, 0, 48);
    }
    v = rpm_was + (int16_t)((int32_t)(rpm_is - rpm_was) * part >> 8);
    angle = (uint8_t)((uint16_t)v >> 5) + 0x50;
    if (angle != s->rpm) {
        needle(RPM_X, s->rpm, 0);
        needle(RPM_X, angle, 235);
        s->rpm = angle;
    }
    v = speed_was + (int16_t)((int32_t)(speed_is - speed_was) * part >> 8);
    angle = (uint8_t)(v >> 1) + 0x60;
    if (angle != s->speed) {
        needle(SPEED_X, s->speed, 0);
        needle(SPEED_X, angle, 235);
        s->speed = angle;
    }
    if (s->pass != passes) {
        s->pass = passes;
        ink_set(PEN_WHITE);
        score_text();
        letters_put(s->score, 6, 12, 16);
        time_text(text, race.lap);
        text[6] &= ~LAST;
        letters_put(s->lap, 7, 12, 32);
    }
    if (s->steer != (uint8_t)(drive.steer >> 4)) {
        s->steer = (uint8_t)(drive.steer >> 4);
        steer_put(s->steer);
    }
    if (s->gear != drive.gear) {
        for (angle = 0; angle != 4; ++angle)
            gear_put(angle, angle == drive.gear);
        s->gear = drive.gear;
    }
    ZXN_NEXTREG(REG_MMU0, 255);
    ZXN_NEXTREG(REG_MMU1, 255);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
    return 0;
}
