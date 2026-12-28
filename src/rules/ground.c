#include "rules.h"

/* What is under the car: each piece of the track near it gives a height and a
 * slope, and the car takes the highest that it can stand on. */

#define TYPES 0x9700

#define NEAR 0x0B               /* below this z / 256 a piece is its near version */
#define REACH 0x18
#define STAND 20                /* the car climbs this much */
#define STUNT_LINE 0xFEC0
#define NO_GROUND 0x270F

typedef struct {
    int16_t height;
    int8_t pitch, roll;
} floor_t;

#define FLOORS 16

static floor_t floors[FLOORS];
static uint8_t floor_count;
int16_t best_height;
int8_t best_pitch, best_roll;

static int16_t dx, dy, dz;      /* from the car to the piece */
static int16_t piece_y;
static uint8_t type;
static int8_t piece_yaw;
static uint16_t piece;

/* The original keeps the low byte of a pointer to 0xEAFA-0xEB28. */
uint16_t gate_at(uint8_t gate)
{
    return GATES + gate + (gate < 0x80 ? 0x100 : 0);
}

void ground_start(void)
{
    floor_count = 0;
}

/* Leaves a borrow that the choice of the highest piece takes in. */
static uint8_t too_high(int16_t height)
{
    uint16_t h = (uint16_t)height + STAND, y = drive.at.y;
    uint8_t c = h < STAND;

    carry = h < y || (c && h == y);
    return (int16_t)(h - y - c) < 0;
}

static void lap_done(void)
{
    static uint8_t i;

    did |= DID_LAP;
    if (race.mode == MODE_CHALLENGE)
        return;
    for (i = 2; i != 255; --i)
        if (race.lap[i] != race.best[i]) {
            if (race.lap[i] < race.best[i]) {
                if (!race.won++)
                    did |= DID_BEST;
            }
            break;
        }
    for (i = 0; i != 3; ++i) {
        race.last[i] = race.lap[i];
        race.lap[i] = 0;
    }
}

/* The original loses the minute when the sum is 100 or more. */
static void more_time(uint8_t seconds)
{
    race.seconds = bcd_add(race.seconds, seconds);
    if (race.seconds < 0x60)
        return;
    race.seconds -= 0x60;
    race.minutes = bcd_add(race.minutes, 1);
}

static void ground_put(int16_t height, int8_t pitch, int8_t roll)
{
    uint16_t gate;
    uint8_t low;

    if (floor_count < FLOORS) {
        floors[floor_count].height = height;
        floors[floor_count].pitch = pitch;
        floors[floor_count].roll = roll;
        ++floor_count;
    }
    gate = gate_at(race.gate);
    if (piece < (uint16_t)B16(gate) || piece >= (uint16_t)B16(gate + 2))
        return;
    low = race.gate + 2;
    if (low == 0x12 || low == 0x28)
        low = 0xFA;
    race.gate = low;
    if (low == 0xFC) {
        race.gate_note = 0x10;
        more_time(0x50);
        lap_done();
    } else if (low == 0x0C || low == 0x20) {
        race.gate_note = 0x11;
        more_time(0x40);
        did |= DID_GATE;
    }
}

static uint8_t outside(int16_t way, uint16_t table)
{
    int16_t half = B16(table + ((type & 0xFC) >> 1));

    if ((int16_t)(way - half) >= 0)
        return 1;
    carry = way >= 0;
    return (int16_t)(way + half + carry) < 0;
}

static void flat(int16_t height)
{
    if (!too_high(height))
        drive.off_road = 0;
    ground_put(height, 0, 0);
}

static void straight(void)
{
    int16_t a, b, height;
    uint8_t t, i;

    if (type < 0x4C) {
        a = mul(sine(piece_yaw), dz);
        b = mul(cosine(piece_yaw), dx);
        if (outside(b - a - carry, HALF_WIDTH))
            return;
    }
    a = mul(sine(piece_yaw), dx);
    b = mul(cosine(piece_yaw), dz);
    b += a + carry;
    if (outside(b, HALF_LENGTH))
        return;
    if (type < 0x20) {
        flat(type < 8 ? piece_y : type < 0x10 ? (int16_t)STUNT_LINE : type < 0x1C ? (int16_t)0xD8F1 : (int16_t)0xD8F0);
        return;
    }
    b += b >= 0;
    t = (type & 0xFC) - 0x20;
    height = mul((int8_t)B8(SLOPE + t), b) + B16(SLOPE + 2 + t) + piece_y;
    i = (t | (uint8_t)piece_yaw >> 6) << 1;
    if (type >= 0x4C) {         /* where the two tracks part */
        if (type >= 0x50)
            race.gate = 0x16;
        else if ((uint8_t)piece_yaw == 0x80)
            race.gate = 0x00;
    } else if (!too_high(height))
        drive.off_road = 0;
    ground_put(height, (int8_t)B8(SLOPE_LEAN + i), (int8_t)B8(SLOPE_LEAN + 1 + i));
}

static void turn(void)
{
    uint8_t t = (type & 0xFC) - 0x54, a, across;
    uint16_t radius;
    int16_t p, q, way, height;
    int32_t from;
    int8_t pitch, roll;

    a = B8(TURN + t);
    radius = B16(TURN + 2 + t);
    across = a + (uint8_t)piece_yaw;
    p = mul(sine(across), dx);
    p += mul(cosine(across), dz);
    height = mul(sine(a), radius) + 40;
    q = height + p;
    if (q < 0)
        return;
    across = (uint8_t)piece_yaw - a;
    p = mul(sine(across), dx);
    p += mul(cosine(across), dz);
    way = height - p;
    if (way < 0)
        return;
    way = way - q - ((uint16_t)height < (uint16_t)p);

    p = mul(cosine(piece_yaw), radius) + dx;
    from = (int32_t)p * p;
    p = mul(sine(piece_yaw), radius);
    p = p - dz - carry;
    from += (int32_t)p * p;
    p = radius + 240;
    from -= (int32_t)p * p;
    if (from >= 0)
        return;
    /* 1024 radii less 64, but the original uses the high byte of 4 radii twice. */
    from += (int32_t)(uint16_t)(radius * 4 >> 8) * 0x10100 - (int32_t)radius * 64;
    if (from < 0)
        return;
    drive.off_road = 0;
    if (type < 0x60) {
        ground_put(piece_y, 0, 0);
        return;
    }
    height = -(int16_t)(from >> 13);
    if (type != 0x62) {
        p = way;
        if (type != 0x6A)
            p = -p - (type < 0x6A);
        p += 0x0625;
        height = mul((int8_t)((uint16_t)(p * 10) >> 8), height);
    }
    t = ((uint8_t)((uint8_t)piece_yaw - 0x6F) >> 2) & 0x1C;
    pitch = (int8_t)((uint16_t)(mul((int8_t)B8(TURN_LEAN + t), way) << 1) >> 8) + (int8_t)B8(TURN_LEAN + 1 + t);
    roll = (int8_t)((uint16_t)(mul((int8_t)B8(TURN_LEAN + 2 + t), way) << 1) >> 8) + (int8_t)B8(TURN_LEAN + 3 + t);
    ground_put(height, pitch, roll);
}

static uint8_t far_off(int16_t d)
{
    int8_t h = d >> 8;

    return h > 0x19 || h < -REACH;
}

void ground_find(void)
{
    uint16_t radius, model;
    int16_t x, z;
    uint8_t b;
    static uint8_t i;

    for (i = 0; i != near_count; ++i) {
        piece = near_pieces[i];
        x = B16(piece);
        dx = x - drive.at.x - (x >= 0);
        if (far_off(dx))
            continue;
        z = B16(piece + 4);
        dz = z - drive.at.z - (dx < 0);
        if (far_off(dz))
            continue;
        type = B8(piece + 6);
        if (type >= 0x6C)
            continue;
        piece_y = B16(piece + 2);
        dy = piece_y - drive.at.y - (dz < 0);
        if (far_off(dy))
            continue;
        model = B16(TYPES + type);
        if (B8(model + 1) & 0x80 && dy < 0)
            continue;
        piece_yaw = (int8_t)B8(piece + 7);
        /* The near version, as the original chooses it. */
        x = mul(look[2], dx);
        if (drive.at.pitch | drive.at.roll)
            x = add_mul(x, look[5], dy);
        x = add_mul(x, look[8], dz);
        if ((int8_t)((uint16_t)x >> 8) < NEAR)
            type += 2;
        model = B16(TYPES + type);
        radius = (uint16_t)B8(model) << ((B8(model + 1) & 127) - 1);
        x = dx < 0 ? radius + dx : radius - dx;
        if (x < 0)
            continue;
        b = dx < 0;
        x = dz < 0 ? radius + dz + b : radius - dz - b;
        if (x < 0)
            continue;
        if (type >= 0x54)
            turn();
        else
            straight();
    }
}

static int16_t back(int16_t v)
{
    return v > 0 ? -v - 1 : -v + 1;
}

static void hard(int16_t v)
{
    if (v < 0 ? v + 151 < 0 : v >= 151)
        crash();
}

/* A piece above the car: does the car hit it? */
static uint8_t wall(const floor_t *f)
{
    if (!(f->pitch | f->roll)) {
        if (f->height == (int16_t)STUNT_LINE)
            return 0;
        if (f->height == (int16_t)0xD8F0 && !((uint16_t)drive.at.y >> 15))
            return 0;
    }
    if ((f->pitch == 3 && f->roll == 7) || (f->pitch == -3 && f->roll == -7))
        return f->height >= (int16_t)0xFE02 && f->height < (int16_t)0xFE46;
    return 1;
}

/* Finds the ground. Returns 0 when the car hit something. */
uint8_t ground_choose(void)
{
    static uint8_t i;
    const floor_t *f = floors;

    best_height = NO_GROUND;
    for (i = floor_count; i; --i, ++f) {
        if (too_high(f->height)) {
            if (!wall(f))
                continue;
            drive.vx = back(drive.vx);
            hard(drive.vx);
            drive.vy = back(drive.vy);
            hard(drive.vy);
            drive.vz = back(drive.vz);
            hard(drive.vz);
            drive.at.x += drive.vx;
            drive.at.y += drive.vy;
            drive.at.z += drive.vz;
            return 0;
        }
        if ((int16_t)(f->height - best_height - carry) < 0) {
            best_height = f->height - carry;
            best_pitch = f->pitch;
            best_roll = f->roll;
        }
    }
    if (best_height == NO_GROUND)
        best_height = best_pitch = best_roll = 0;
    return 1;
}

/* The ground under the loop. */
void ground_loop(void)
{
    int16_t d = drive.at.x - (int16_t)0xFD62;

    if (d < 0 || (int16_t)(d - 0x1090) >= 0)
        return;
    d = drive.at.z - 0x2878;
    if (d < 0 || (int16_t)(d - 0x1310) >= 0)
        return;
    piece = 0;
    ground_put((int16_t)0xFE20, 0, 0);
}

/* The car hits what stands on the grass when it is on level ground. */
uint8_t fence_hit(void)
{
    uint16_t f;

    if (drive.at.pitch | drive.at.roll || drive.at.y != -80)
        return 0;
    for (f = FENCES; B8(f + 1) != 0x80; f += 8)
        if (B16(f + 2) > drive.at.x && drive.at.x >= B16(f) && B16(f + 6) > drive.at.z && drive.at.z >= B16(f + 4))
            return 1;
    return 0;
}
