#include "rules.h"

/* One pass of the race: the clock, the score, the traffic, the car. */

#define PASSES 5                /* in a second */

static uint8_t last_keys;        /* the abort key is read in the pass before */

void lap_start(void)
{
    drive_start();
    race.start = 0x10;
    race.gate_note = 0;
    race.lap[0] = race.lap[1] = race.lap[2] = 0;
}

/* The three arrows at the junction stand there in the challenge only. */
static void arrows(uint8_t high)
{
    P8(0xAAD3) = high;
    P8(0xAADB) = high;
    P8(0xAAE3) = high;
}

void race_start(void)
{
    lap_start();
    arrows(0x64);
    race.ticks = 0;
    race.seconds = 0;
    race.minutes = 2;
    race.score[0] = race.score[1] = race.score[2] = 0;
    race.crash = 0;
    race.won = 0;
    race.late = 0x14;
    race.mode = MODE_RACE;
    traffic_start();
}

static uint8_t in_reach(int16_t v, int16_t reach)
{
    uint8_t c = carry;

    if (v < -reach - c || v >= reach - c)
        return 0;
    carry = v >= 0;
    return 1;
}

static int16_t against(int16_t v)
{
    int16_t r = -v - carry;

    carry = v || carry;
    return r;
}

/* The car hits another one. */
static void meet(void)
{
    int16_t dx, dy, dz, x, y, z;
    uint8_t tilted = drive.at.pitch | drive.at.roll;
    const thing_t *t;

    if (race.mode != MODE_RACE)
        return;
    for (t = things; t->type; ++t) {
        dx = t->at.x - drive.at.x - (t->at.x >= 0);
        if (dx > 600 || dx < -600)
            continue;
        dz = t->at.z - drive.at.z - (dx < 0);
        if (dz > 600 || dz < -600)
            continue;
        dy = t->at.y - drive.at.y - (dz < 0);
        if (dy > 600 || dy < -600)
            continue;
        x = mul(look[0], dx);
        z = mul(look[2], dx);
        y = dy;
        if (tilted) {
            x = add_mul(x, look[3], dy);
            y = mul(look[1], dx);
            y = add_mul(y, look[4], dy);
            y = add_mul(y, look[7], dz);
            z = add_mul(z, look[5], dy);
        }
        x = add_mul(x, look[6], dz);
        z = add_mul(z, look[8], dz);
        if (race.crash)
            return;
        carry = 0;
        if (!in_reach(x, 100) || !in_reach(y, 100) || !in_reach(z, 300))
            continue;
        crash();
        drive.vx = against(drive.vx);
        drive.vy = against(drive.vy);
        drive.vz = against(drive.vz);
    }
}

/* Counts down by two in a pass. An even note goes to 0, an odd one below it. */
static void note_count(uint8_t *note)
{
    *note -= 2;
    if (*note & 0x80)
        *note = 0;
}

static void notes(void)
{
    if (race.start && !race.ticks)
        race.start = bcd_sub(race.start, 1);
    if (drive.rpm)
        race.start = 0;
    if (race.mode == MODE_CHALLENGE) {
        if (race.gate_note && !(race.gate_note & 1)) {
            race.gate_note -= 2;
            race.champion = 1;
        }
        return;
    }
    if (race.off_note)
        note_count(&race.off_note);
    else if (race.gate_note)
        note_count(&race.gate_note);
}

/* 0: the time is over. */
static uint8_t clock(void)
{
    if (++race.ticks != PASSES)
        return 1;
    race.ticks = 0;
    if (race.start)
        return 1;
    if (race.seconds)
        race.seconds = bcd_sub(race.seconds, 1);
    else {
        race.seconds = 0x59;
        if (!race.minutes) {
            race.minutes = 0x99;
            did |= DID_TIME_OUT;
            return 0;
        }
        --race.minutes;
    }
    race.off_time = bcd_sub(race.off_time, 1);
    if (race.off_time & 0x80)
        drive_again();
    return 1;
}

static void off_road(void)
{
    if (!drive.off_road) {
        race.off_time = 0x10;
        return;
    }
    if (race.crash || race.mode == MODE_CHALLENGE || !(last_keys & KEY_ABORT))
        return;
    race.off_note = 0x11;
    drive_again();
}

/* A byte as the DAA of the Z80 leaves it. */
static uint8_t decimal(uint8_t a, uint8_t c, uint8_t h)
{
    uint8_t up = 0;

    if (h || (a & 15) > 9)
        up = 6;
    if (a > 0x99 || c) {
        up |= 0x60;
        carry = 1;
    } else
        carry = 0;
    return a + up;
}

static void count(void)
{
    uint8_t low, high;

    if (!race.start) {
        race.lap[0] = bcd_add(race.lap[0], 0x20);
        race.lap[1] = bcd_add(race.lap[1], carry);
        if (race.lap[1] >= 0x60) {
            race.lap[1] -= 0x60;
            ++race.lap[2];
        }
    }
    if (race.mode == MODE_CHALLENGE || drive.off_road)
        return;
    low = decimal((uint8_t)drive.speed, 0, 0);
    high = (uint16_t)drive.speed >> 8;
    high = decimal(high + carry, high == 255 && carry, (high & 15) == 15 && carry);
    race.score[0] = bcd_add(race.score[0], low);
    low = carry;
    race.score[1] = bcd_add(race.score[1], high);
    high = carry;
    race.score[1] = bcd_add(race.score[1], low);
    race.score[2] = bcd_add(race.score[2], high | carry);
}

void rules_pass(void)
{
    static uint8_t i;

    did = 0;
    if (race.crash) {
        if (--race.crash < 0xF7) {
            race.crash = 0;
            did |= DID_REPLAY;
            drive_again();
        }
    }
    drive.off_road = 0xFF;
    ground_start();
    traffic_pass();
    ground_loop();
    turn_matrix(look, drive.at.pitch, drive.at.yaw, drive.at.roll);
    meet();
    ground_find();
    if (!drive.loop)
        off_road();
    if (!clock())
        return;
    notes();
    count();
    last_keys = keys;
    drive_pass();
    if (fence_hit())
        crash();
    if (!race.start && race.late && !--race.late)
        for (i = CARS - 4; i != CARS; ++i)
            cars[i].speed = 0x80;
}

/* One lap of the stunt track against the champion. */
void challenge_start(void)
{
    lap_start();
    arrows(0xFD);
    race.mode = MODE_CHALLENGE;
    race.minutes = 9;
    race.champion = 0;
    champion_car.node = CHAMPION_PATH;
    champion_car.phase = 0;
    PATHS_IN();
    drive.at.x = -path_nodes(CHAMPION_PATH)->x;
    TRACK_IN();
}

/* The tour of the track: the eye is above the first car of the traffic. */
void tour_pass(void)
{
    const pose_t *p = &things[0].at;

    race.start = 0;
    traffic_pass();
    turn_matrix(look, p->pitch, p->yaw, p->roll);
    drive.at = *p;
    drive.at.x -= (look[1] >> 1) + 1;
    drive.at.y -= (look[4] >> 1) + 1;
    drive.at.z -= (look[7] >> 1) + 1;
}
