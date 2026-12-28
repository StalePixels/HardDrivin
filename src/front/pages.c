#include <string.h>
#include "../game.h"
#include "../mem_slots.h"
#include "../rules/rules.h"
#include "../ui/ui.h"
#include "front.h"

typedef struct {
    uint16_t text;              /* its address in the original */
    uint8_t x, y;
    uint8_t look;               /* the ink, and 128 for the large letters */
} line_t;

#define BIG 128

static const line_t credits[] = {
    { 0x5EFD, 80, 16, BIG | PEN_YELLOW }, { 0x5F09, 80, 48, PEN_WHITE }, { 0x5F20, 24, 56, PEN_WHITE }, { 0x5F52, 72, 64, PEN_WHITE },
    { 0x5F6C, 88, 72, PEN_WHITE }, { 0x5F7F, 8, 80, PEN_SKY }, { 0x5FB9, 80, 88, PEN_WHITE }, { 0, 0, 0, 0 } };
static const line_t options[] = {
    { 0x5EFD, 80, 16, BIG | PEN_YELLOW }, { 0xFEEE, 32, 32, PEN_SKY }, { 0x5FD1, 32, 48, PEN_WHITE }, { 0x5FDC, 32, 56, PEN_WHITE },
    { 0x5FF0, 32, 64, PEN_WHITE }, { 0x6002, 32, 72, PEN_WHITE }, { 0xFF2F, 32, 80, PEN_WHITE }, { 0xFEF7, 72, 96, PEN_SKY },
    { 0xFF12, 72, 104, PEN_SKY }, { 0, 0, 0, 0 } };
static const line_t side[] = {
    { 0x5EFD, 80, 16, BIG | PEN_YELLOW }, { 0xFEEE, 32, 32, PEN_SKY }, { 0xFECD, 32, 48, PEN_WHITE }, { 0xFEDD, 32, 56, PEN_WHITE },
    { 0, 0, 0, 0 } };
static const line_t gears[] = {
    { 0xF23D, 32, 0, BIG | PEN_YELLOW }, { 0x952B, 56, 9, BIG | PEN_YELLOW }, { 0x953C, 24, 27, BIG | PEN_WHITE }, { 0x9573, 192, 27, BIG | PEN_WHITE },
    { 0x956B, 24, 40, PEN_SKY }, { 0xF255, 176, 40, PEN_SKY }, { 0, 0, 0, 0 } };
static const line_t over[] = { { 0xA41A, 96, 24, BIG | PEN_RED }, { 0, 0, 0, 0 } };
static const line_t rules[] = {
    { 0x7F45, 64, 24, BIG | PEN_YELLOW }, { 0x7F51, 136, 24, BIG | PEN_YELLOW }, { 0xE2CA, 80, 56, PEN_SKY }, { 0x7F5D, 64, 72, PEN_WHITE },
    { 0x7F6D, 64, 80, PEN_WHITE }, { 0x7F78, 64, 88, PEN_WHITE }, { 0x7F8F, 64, 96, PEN_WHITE }, { 0x7FA1, 64, 104, PEN_WHITE }, { 0, 0, 0, 0 } };
static const line_t lost[] = {
    { 0x7FB5, 64, 48, BIG | PEN_RED }, { 0x7FC5, 56, 59, BIG | PEN_WHITE }, { 0xE2AE, 72, 70, BIG | PEN_WHITE }, { 0, 0, 0, 0 } };
static const line_t won[] = {
    { 0x7FD7, 64, 48, BIG | PEN_YELLOW }, { 0xE2BB, 64, 59, BIG | PEN_WHITE }, { 0x7FE6, 40, 70, BIG | PEN_YELLOW }, { 0, 0, 0, 0 } };
static const line_t out[] = { { 0xEB36, 24, 48, BIG | PEN_RED }, { 0, 0, 0, 0 } };
static const line_t *const pages[] = { credits, options, side, 0, gears, over, rules, lost, won, out };

static uint8_t line[60];
static uint16_t letter_at;               /* the text under the map */
static uint8_t letter_text, letter_x, letter_y;

static void view_open(uint8_t first)
{
    ZXN_NEXTREGA(REG_MMU0, first);
    ZXN_NEXTREGA(REG_MMU1, first + 1);
    ZXN_NEXTREGA(REG_MMU2, first + 2);
    ZXN_NEXTREGA(REG_MMU3, first + 3);
}

static void view_close(void)
{
    ZXN_NEXTREG(REG_MMU0, 255);
    ZXN_NEXTREG(REG_MMU1, 255);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
}

static void lines_draw(const line_t *l, uint8_t fades)
{
    static uint8_t i, n;

    text_shade = 0;
    for (; l->text; ++l) {
        note_copy(line, l->text);
        n = l->look & 127;
        ink_set(n);
        if (fades) {            /* the inks of fade.c: white, yellow, sky */
            n = n == PEN_SKY ? 16 : n << 3;
            for (i = 0; i != 8; ++i)
                text_ink[i] = n + i;
        }
        text_at = AT(l->x, l->y);
        if (l->look & BIG)
            text_big(line);
        else
            text_small(line);
    }
}

/* The sky, and the track map in rows 16 to 87. It is in the order of the original's memory: 8 rows of pixels of 6
 * rows of letters, then 8 of 3. Slot 3 has its page, slots 0 to 2 the view. */
static void map_draw(void)
{
    static uint8_t y, r;
    const uint8_t *from;

    memset(0, 197, 16 * 256);
    for (y = 0; y != 72; ++y) {
        r = y < 48 ? (y & 7) * 6 + (y >> 3) : 48 + (y & 7) * 3 + ((y - 48) >> 3);
        ZXN_NEXTREGA(REG_MMU3, PAGE_MAP + (r >> 5));
        from = (const uint8_t *)(0x6000 | (uint16_t)(r & 31) << 8);
        memcpy((void *)((uint16_t)(y + 16) << 8), from, 256);
    }
    ZXN_NEXTREGA(REG_MMU3, back + 3);
}

/* The wheel, in the middle below. Its page is in slot 1, which has rows 32 to 63. */
static void wheel_draw(void)
{
    static uint8_t y;
    uint8_t *to = (uint8_t *)AT(88, 88);

    ZXN_NEXTREG(REG_MMU1, PAGE_PANEL_WHEEL);
    for (y = 0; y != 32; ++y, to += 256)
        memcpy(to, (const uint8_t *)0x2000 + (uint16_t)y * 80, 80);
    ZXN_NEXTREGA(REG_MMU1, back + 1);
}

void *page_draw(void *arg)
{
    uint8_t n = (uint8_t)(uint16_t)arg;

    view_open(back);
    if (n != PAGE_OVER)
        memset(0, 216, 0x8000);
    if (n == PAGE_TRACK) {
        map_draw();
        letter_text = 0;        /* a key can have stopped it */
    } else {
        if (n == PAGE_GEARS)
            wheel_draw();
        lines_draw(pages[n], n <= PAGE_SIDE);
    }
    view_close();
    return 0;
}


/* The three texts under the map, 64 letters to a row, as the original has them. */
void *letter_next(void *arg)
{
    static const uint16_t texts[3] = { 0x6A83, 0x6B53, 0x6C52 };
    static uint8_t c[2], old, last, i;
    uint8_t n = (uint8_t)(uint16_t)arg;

    if (n != letter_text) {
        letter_text = n;
        letter_at = texts[n - 1];
        letter_x = letter_y = 0;
    }
    old = slot3_get();
    slot3_set(PAGE_ORIG_6);
    c[0] = *(const uint8_t *)letter_at++;
    slot3_set(old);
    last = c[0] & LAST;
    c[0] |= LAST;
    ink_set(PEN_WHITE);
    for (i = 0; i != PICTURES; ++i) {
        view_open(picture_pages[i]);
        text_at = AT(letter_x, 88 + letter_y);
        text_small(c);
    }
    view_close();
    letter_x += 4;
    if (!letter_x)
        letter_y += 8;
    if (!last)
        return (void *)1;
    letter_text = 0;
    return 0;
}

/* A frame round one of the two choices. */
static void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ink)
{
    uint8_t *p = (uint8_t *)AT(x, y);

    memset(p, ink, w);
    memset(p + ((uint16_t)(h - 1) << 8), ink, w);
    for (; h; --h, p += 256) {
        p[0] = ink;
        p[w - 1] = ink;
    }
}

void *gears_draw(void)
{
    static uint8_t i, y;

    for (i = 0; i != PICTURES; ++i) {
        view_open(picture_pages[i]);
        frame(8, 22, 72, 30, drive.manual ? 219 : 231);
        frame(168, 22, 80, 30, drive.manual ? 231 : 219);
        for (y = 52; y != 60; ++y)
            memset((void *)AT(120, y), 216, 16);
        ink_set(PEN_RED);
        number(line, gears_left);
        line[1] |= LAST;
        text_shade = 0;
        text_at = AT(120, 52);
        text_big(line);
    }
    view_close();
    return 0;
}
