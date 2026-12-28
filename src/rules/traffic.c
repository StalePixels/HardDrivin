#include "rules.h"

/* The other cars, on their paths. */

#define FIRST_CARS 0x900A
#define TRAFFIC_FIRST 0x7282
#define TRAFFIC_LAST 0x7F3C
#define RISE 0x916A             /* how high each kind of car is above the road */
#define NODE 9

static int16_t between(int16_t a, int16_t b, uint8_t part)
{
    if (part == 1)
        return (a >> 1) + (a >> 2) + (b >> 2);
    if (part == 2)
        return (a >> 1) + (b >> 1);
    return (a >> 2) + (b >> 1) + (b >> 2);
}

static int8_t turned(int8_t a, int8_t b, uint8_t part)
{
    if (part == 1)
        return a + ((int8_t)(b - a) >> 2);
    if (part == 2)
        return b + ((int8_t)(a - b) >> 1);
    return b + ((int8_t)(a - b) >> 2);
}

static void between_nodes(const node_t *n, uint8_t part, pose_t *p)
{
    if (!part) {
        p->x = n->x;
        p->y = n->y;
        p->z = n->z;
        p->pitch = n->pitch;
        p->yaw = n->yaw;
        p->roll = n->roll;
        return;
    }
    p->x = between(n->x, n[1].x, part);
    p->y = between(n->y, n[1].y, part);
    p->z = between(n->z, n[1].z, part);
    p->pitch = turned(n->pitch, n[1].pitch, part);
    p->yaw = turned(n->yaw, n[1].yaw, part);
    p->roll = turned(n->roll, n[1].roll, part);
}

void path_at(car_t *c, pose_t *p)
{
    between_nodes(path_nodes(c->node), c->phase >> 6, p);
    p->y += (int16_t)(B8(RISE + ((uint8_t)(c->type - 0xA8) >> 2)) | 0xFF00);
}

void lane_shift(int8_t lane, pose_t *p)
{
    int16_t d = (race.left_side ? -lane : lane) * 2;

    p->x += mul(cosine(p->yaw), d);
    d = mul(sine(p->yaw), d);
    p->z -= d + carry;
}

static void traffic_go(car_t *c, pose_t *p, uint16_t first, uint16_t last)
{
    path_at(c, p);
    lane_shift(c->lane, p);
    if (race.start)
        return;
    c->phase += c->speed;
    if (c->speed == 0xC0) {     /* it comes the other way */
        if (c->phase >= 0xC0) {
            if (c->node == first)
                c->node = last;
            c->node -= NODE;
        }
        p->yaw += 128;
        return;
    }
    if (c->phase < c->speed) {
        c->node += NODE;
        if (c->node == last)
            c->node = first;
    }
}

/* The last four cars wait at half speed for the start. */
void traffic_start(void)
{
    static uint8_t i;
    car_t *c = cars;

    for (i = 0; i != CARS; ++i, ++c)
        c->node = B16(FIRST_NODES + 2 * i);
    for (i = CARS - 4; i != CARS; ++i)
        cars[i].speed = 0x40;
}

/* The kinds, lanes and first phases, once when the program starts. */
void traffic_read(void)
{
    static uint8_t i;
    uint16_t p = FIRST_CARS;
    car_t *c = cars;

    for (i = 0; i != CARS; ++i, ++c, p += 16) {
        c->phase = B8(p + 2);
        c->speed = B8(p + 3);
        c->type = B8(p + 4);
        c->lane = (int8_t)B8(p + 5);
    }
}

void traffic_pass(void)
{
    static uint8_t i;
    thing_t *t = things;

    PATHS_IN();
    if (race.mode == MODE_CHALLENGE) {
        t->type = champion_car.type;
        traffic_go(&champion_car, &t->at, CHAMPION_PATH, 0);
        ++t;
    } else
        for (i = 0; i != CARS; ++i, ++t) {
            t->type = cars[i].type;
            traffic_go(&cars[i], &t->at, TRAFFIC_FIRST, TRAFFIC_LAST);
        }
    t->type = 0;
    TRACK_IN();
}
