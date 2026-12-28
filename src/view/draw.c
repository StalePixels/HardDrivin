/* The fill of src/view/fill.asm in C, for the Mac. */
#ifdef HOST
#include "view.h"

static void edge(int16_t *left, int16_t *right, int x0, int y0, int x1, int y1)
{
    int16_t *side = right;
    if (y0 == y1) return;
    if (y0 > y1) { int t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; side = left; }
    int32_t step = ((int32_t)(x1 - x0) * 256) / (y1 - y0), x = (int32_t)x0 * 256 + 128;
    int y = y0;
    if (y < 0) { x += step * (0 - y); y = 0; }
    for (; y <= y1 && y < VIEW_H; y++, x += step) side[y] = (int16_t)(x >> 8);
}

static void line(uint8_t *s, int x0, int y0, int x1, int y1, uint8_t c)
{
    int dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    if (n > 3000) return;
    for (int i = 0; i <= n; i++) {
        int x = x0 + (n ? dx * i / n : 0), y = y0 + (n ? dy * i / n : 0);
        if (x >= 0 && x < 256 && y >= 0 && y < VIEW_H) s[y * 256 + x] = c;
    }
}

#define P(i) (int16_t)(p[2 * (i)] | p[2 * (i) + 1] << 8)
void list_draw(uint8_t *s)
{
    for (const uint8_t *p = list; *p;) {
        int n = *p & 127, lines = *p >> 7; uint8_t c = p[1];
        p += 2;
        if (lines) for (int i = 0; i + 1 < n; i++) line(s, P(2 * i), P(2 * i + 1), P(2 * i + 2), P(2 * i + 3), c);
        else {
            int16_t l[VIEW_H], r[VIEW_H]; int top = 9999, low = -9999;
            for (int i = 0; i < n; i++) { int y = P(2 * i + 1); if (y < top) top = y; if (y > low) low = y; }
            for (int i = 0; i < n; i++) { int j = (i + 1) % n; edge(l, r, P(2 * i), P(2 * i + 1), P(2 * j), P(2 * j + 1)); }
            for (int y = top < 0 ? 0 : top; y <= low && y < VIEW_H && top != low; y++)
                for (int x = l[y] < 0 ? 0 : l[y]; x <= r[y] && x < 256; x++) s[y * 256 + x] = c;
        }
        p += 4 * n;
    }
}
#endif
