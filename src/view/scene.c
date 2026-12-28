#include "view.h"

/* Which things are in view, in what order, and their polygons on the screen. */

/* Half units: below it a thing is its near version. Signs have many corners in
 * their letters, so they wait until somebody can read them. */
#define NEAR_VERSION 0x1600
#define NEAR_SIGN 3000
#define NEAR_LARGE_SIGN 4400
#define SIGNS 0x78              /* types of the road signs, up to the fences */
#define SIGNS_END 0x9C
#define LARGE_SIGN 0xA0

eye_t eye;
int16_t eye_m[9];
uint8_t *list_end;

/* A thing in view, in a list from the farthest to the nearest. */
typedef struct seen {
    struct seen *next;
    const place_t *place;
    uint8_t type, flat;
    int16_t x, y, z;            /* of its middle, from the eye */
    int16_t dy;                 /* the height difference in the world */
} seen_t;

static seen_t seen[MOST_THINGS];
static seen_t *seen_first, *seen_end;

/* The turn of the camera or of a car, as the original's but finer. */
static void turn16(int16_t *t, uint16_t pitch, uint16_t yaw, uint16_t roll)
{
    int16_t sp, cp, sy = sine16(yaw), cy = sine16(yaw + 16384), sr, cr, a, b;

    if (!(pitch | roll)) {
        t[0] = t[8] = cy;
        t[2] = sy;
        t[6] = -sy;
        t[4] = 16384;
        t[1] = t[3] = t[5] = t[7] = 0;
        return;
    }
    sp = sine16(pitch);
    cp = sine16(pitch + 16384);
    sr = sine16(roll);
    cr = sine16(roll + 16384);
    t[0] = scale(cr, cy);
    t[1] = -sr;
    t[2] = scale(sy, cr);
    a = scale(cy, sr);
    b = scale(sy, sr);
    t[3] = scale(a, cp) + scale(sy, sp);
    t[4] = scale(cr, cp);
    t[5] = scale(b, cp) - scale(cy, sp);
    t[6] = scale(a, sp) - scale(sy, cp);
    t[7] = scale(cr, sp);
    t[8] = scale(b, sp) + scale(cy, cp);
}

void scene_turn(void)
{
    turn16(eye_m, eye.pitch, eye.yaw, eye.roll);
}

static uint8_t tilted;           /* the car leans */

/* The turn of the thing seen from the eye, times the size of its model. */
static void thing_matrix(const place_t *p, uint8_t shift)
{
    static int16_t t[9];
    static uint8_t i;
    const int16_t *e = eye_m;
    int16_t *to = thing_m;
    int16_t s, c;

    if (p->pitch | p->roll) {
        turn16(t, p->pitch, p->yaw, p->roll);
        for (i = 0; i != 3; ++i, ++e) {
            *to++ = scale(e[0], t[0]) + scale(e[3], t[3]) + scale(e[6], t[6]);
            *to++ = scale(e[0], t[1]) + scale(e[3], t[4]) + scale(e[6], t[7]);
            *to++ = scale(e[0], t[2]) + scale(e[3], t[5]) + scale(e[6], t[8]);
        }
    } else if (!tilted) {
        s = sine16(p->yaw - eye.yaw);
        c = sine16(p->yaw - eye.yaw + 16384);
        to[0] = to[8] = c;
        to[2] = s;
        to[6] = -s;
        to[4] = 16384;
        to[1] = to[3] = to[5] = to[7] = 0;
    } else {
        s = sine16(p->yaw);
        c = sine16(p->yaw + 16384);
        for (i = 0; i != 3; ++i, ++e) {
            *to++ = scale(e[0], c) - scale(e[6], s);
            *to++ = e[3];
            *to++ = scale(e[0], s) + scale(e[6], c);
        }
    }
    matrix_down(5 - shift);
}

/* Puts a thing at its place in the order: far before near, and low before high
 * when one of the two is flat. */
static void order(seen_t *s)
{
    seen_t *at = seen_first, *before = 0;

    while (at) {
        if (s->flat | at->flat) {
            if ((int16_t)(at->dy - s->dy) < 0)
                break;
        } else if ((int16_t)(at->z - s->z) < 0)
            break;
        before = at;
        at = at->next;
    }
    s->next = at;
    if (before)
        before->next = s;
    else
        seen_first = s;
}

/* A first test with the high bytes only, wide enough for all that they leave
 * out: is the thing behind the eye, or beside the view? */
#define SLACK 6

static uint8_t rough;           /* the car leans too little to matter */

static void look_at(const place_t *p)
{
    const model_t *k = &models[p->type >> 1];
    seen_t *s = seen_end;
    int16_t dx = p->x - eye.x, dy = p->y - eye.y, dz = p->z - eye.z, x, y, z, r;

    if (k->flat && dy < 0)
        return;
    r = k->radius;
    if (rough) {
        rough_x = dx >> 8;
        rough_z = dz >> 8;
        rough_size = (uint8_t)(r >> 8) + SLACK;
        if (outside_view())
            return;
    }
    z = scale(dx, eye_m[2]) + scale(dz, eye_m[8]);
    if (tilted)
        z += scale(dy, eye_m[5]);
    if (z < NEAR_Z - r)
        return;
    x = scale(dx, eye_m[0]) + scale(dz, eye_m[6]);
    if (tilted)
        x += scale(dy, eye_m[3]);
    if ((x < 0 ? -x : x) - r - (r >> 3) > z >> 1)
        return;
    y = tilted ? scale(dx, eye_m[1]) + scale(dy, eye_m[4]) + scale(dz, eye_m[7]) : dy;
    if ((y < 0 ? -y : y) - r > z >> 2)
        return;
    s->place = p;
    s->type = p->type;
    if (z < NEAR_VERSION && !(p->type & 2)) {
        if (p->type >= SIGNS && p->type < SIGNS_END) {
            if (z < NEAR_SIGN)
                s->type += 2;
        } else if (p->type != LARGE_SIGN || z < NEAR_LARGE_SIGN)
            s->type += 2;
    }
    s->flat = k->flat;
    s->x = x;
    s->y = y;
    s->z = z;
    s->dy = dy;
    order(s);
    ++seen_end;
}

void scene_build(void)
{
    static uint8_t i, last_shift;
    static uint16_t last_yaw;
    const place_t *p = places;
    const seen_t *s;
    const model_t *k;

    tilted = (eye.pitch | eye.roll) != 0;
    rough = eye_m[4] > 15000;
    rough_s = (int8_t)((eye_m[2] - (eye_m[2] >> 6)) >> 7);
    rough_c = (int8_t)((eye_m[8] - (eye_m[8] >> 6)) >> 7);
    last_shift = 255;
    seen_first = 0;
    seen_end = seen;
    for (i = 0; i != place_count; ++i, ++p)
        if (i >= TRACK_FIRST || p->type)
            look_at(p);
    for (s = seen_first; s; s = s->next) {
        k = &models[s->type >> 1];
        if (list_end > list + LIST_BYTES - 700)
            break;
        thing_x = s->x;
        thing_y = s->y;
        thing_z = s->z;
        part_flat = s->flat;
        part_deep = s->z < (int16_t)(k->radius + NEAR_Z);
        part_at = k->groups;
        part_same = s->place->yaw == last_yaw && k->shift == last_shift;
        last_yaw = s->place->yaw;
        last_shift = k->shift;
        if (s->place->pitch | s->place->roll) {
            thing_matrix(s->place, k->shift);
            points_make();
            last_shift = 255;
        } else if (tilted) {
            if (!part_same)     /* the pieces of a straight road have the same turn */
                thing_matrix(s->place, k->shift);
            points_make();
        } else {
            part_turn = s->place->yaw - eye.yaw;
            part_shift = k->shift;
            points_level();
        }
        part_paint = face_paint + k->paint;
        part_side = face_side + k->paint;
        part_yaw = s->place->yaw >> 8;
        parts_make();
    }
    *list_end = 0;
}

void corner(int16_t x, int16_t y)
{
    *list_end++ = (uint8_t)x;
    *list_end++ = (uint8_t)((uint16_t)x >> 8);
    *list_end++ = (uint8_t)y;
    *list_end++ = (uint8_t)((uint16_t)y >> 8);
}

/* 256 * v / z at the near plane. */
static int16_t at_near(int16_t v)
{
    return v > 8191 ? 16383 : v < -8191 ? -16383 : v * 2;
}

/* Where the side from a to b goes through the near plane. */
static void near_corner(const deep_t *a, const deep_t *b)
{
    int16_t t = scale_part(NEAR_Z - a->z, b->z - a->z);

    corner(128 + at_near(a->x + scale(b->x - a->x, t)), 64 + at_near(a->y + scale(b->y - a->y, t)));
}

static int16_t word(const uint8_t *p)
{
    return (int16_t)(p[0] | (uint16_t)p[1] << 8);
}

/* A face with corners behind the near plane. Its colour is in part_colour. */
void face_cut(const uint8_t *at, uint8_t n)
{
    static uint8_t i, count, from, to;
    static uint8_t *start;
    const uint8_t *p, *q, *r;
    int32_t a;

    start = list_end;
    list_end += 2;
    count = 0;
    from = at[n - 1];
    for (i = 0; i != n; ++i) {
        to = at[i];
        if ((corners[from] ^ corners[to]) & 0x80) {
            near_corner(&deep[from / 5], &deep[to / 5]);
            ++count;
        }
        if (!(corners[to] & 0x80)) {
            corner(word(corners + to + 1), word(corners + to + 3));
            ++count;
        }
        from = to;
    }
    if (count >= 3) {
        a = 1;
        if (!part_flat) {       /* the two ways across it, or two of its three sides */
            p = start + 2;
            q = p + 4;
            r = p + 8;
            if (count > 3)
                a = (int32_t)(word(r) - word(p)) * (word(r + 6) - word(q + 2)) - (int32_t)(word(r + 2) - word(p + 2)) * (word(r + 4) - word(q));
            else
                a = (int32_t)(word(q) - word(p)) * (word(r + 2) - word(q + 2)) - (int32_t)(word(q + 2) - word(p + 2)) * (word(r) - word(q));
        }
        if (a > 0) {
            part_front = 1;
            start[0] = count;
            start[1] = part_colour;
            return;
        }
    }
    list_end = start;
}
