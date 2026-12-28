#include "../view/view.h"

/* What is near the car: found once after each pass, for the ground in the next
 * one and for the pictures until then. */

#define TRACK 0xAA38
#define REACH 6900
#define MOST_NEAR 80

#define MOVE 1000               /* the car moves less than this in a pass */
#define SIZE 2100               /* no thing is larger, but the two below */
#define SIZE_WIDE 4100
#define WIDE 0x4C
#define WIDE_END 0x54
#define UPRIGHT 16              /* the car leans less than this */

uint8_t near_count;
uint16_t near_pieces[MOST_NEAR];

static int8_t s, c;
static uint8_t cut;

/* Can it come into view before the next pass? */
static uint8_t ahead(int16_t dx, int16_t dz, int16_t size)
{
    int16_t x, z;

    if (!cut)
        return 1;
    z = mul(s, dx) + mul(c, dz) + size;
    if (z < 0)
        return 0;
    x = mul(c, dx) - mul(s, dz);
    if (x < 0)
        x = -x;
    return x - size < (z >> 1) + (z >> 3);
}

static uint8_t far_off(int16_t d)
{
    return d > REACH || d < -REACH;
}

#ifdef HOST
static void near_scan(void)
{
    uint16_t a;

    near_count = 0;
    for (a = TRACK; B8(a + 1) != 0x80; a += 8)
        if (!far_off(B16(a) - drive.at.x) && !far_off(B16(a + 4) - drive.at.z) && near_count != MOST_NEAR)
            near_pieces[near_count++] = a;
}
#else
void near_scan(void);           /* near.asm */
#endif

void track_near(void)
{
    static uint8_t n, i, k;
    uint16_t a;
    int16_t x, z;
    const thing_t *t = things;
    place_t *p = places;

    s = sine(drive.at.yaw);
    c = cosine(drive.at.yaw);
    cut = drive.at.pitch < UPRIGHT && drive.at.pitch > -UPRIGHT && drive.at.roll < UPRIGHT && drive.at.roll > -UPRIGHT;
    n = 1;
    for (i = 0; i != TRACK_FIRST; ++i, ++p) {
        p->type = 0;
        if (!n || !t->type) {
            n = 0;
            continue;
        }
        x = t->at.x - drive.at.x;
        z = t->at.z - drive.at.z;
        if (!far_off(x) && !far_off(z) && ahead(x, z, SIZE))
            p->type = t->type;
        ++t;
    }
    near_scan();
    n = TRACK_FIRST;
    for (k = 0; k != near_count; ++k) {
        a = near_pieces[k];
        x = B16(a) - drive.at.x;
        z = B16(a + 4) - drive.at.z;
        i = B8(a + 6);
        if (n == MOST_THINGS || !ahead(x, z, i >= WIDE && i < WIDE_END ? SIZE_WIDE + MOVE : SIZE + MOVE))
            continue;
        p->x = B16(a) * 2;
        p->y = B16(a + 2) * 2;
        p->z = B16(a + 4) * 2;
        p->type = i;
        p->yaw = (uint16_t)B8(a + 7) << 8;
        p->pitch = p->roll = 0;
        ++p;
        ++n;
    }
    place_count = n;
}
