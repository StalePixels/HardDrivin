#include "rules.h"

/* The car: engine, gears, steering, and how it moves. */

#define GEARS 0xA698            /* the top speed of each */
#define RPM_STEP 500
#define RPM_MOST 8000
#define STEER_STEP 30
#define BRAKE 20
#define FALL 12
#define SLIDE_TURN 5            /* from this much turn in a pass the car slides */
#define RIDE_FIRST 0x7C12       /* the loop's nodes on the paths */

void crash(void)
{
    if (!race.crash)
        did |= DID_CRASH;
    --race.crash;
}

void drive_stop(void)
{
    drive.vx = drive.vy = drive.vz = 0;
    drive.turn_pitch = drive.turn_yaw = drive.turn_roll = 0;
    drive.turn_part = 0;
    drive.steer = 0;
    drive.loop = 0;
    drive.rpm = 0;
}

void drive_start(void)
{
    drive.at.x = race.left_side ? -40 : 40;
    drive.at.y = -80;
    drive.at.z = 0;
    drive.at.pitch = drive.at.yaw = drive.at.roll = 0;
    race.off_note = 0;
    race.gate = 0xFC;
    drive_stop();
}

void drive_again(void)
{
    static uint8_t i;
    uint16_t p = B16(gate_at(race.gate) - 2);

    drive.at.x = B16(p);
    drive.at.y = B16(p + 2) - 200;
    drive.at.z = B16(p + 4);
    drive.at.pitch = drive.at.roll = 0;
    drive.at.yaw = (int8_t)B8(p + 7);
    for (i = 0; i != BACK_GATES; ++i)
        if (B8(BACK_GATE + 4 * i) == race.gate)
            drive.at.yaw += 128;
    lane_shift((int8_t)B8(0x9233), &drive.at);
    drive_stop();
    track_near();
    did |= DID_RESTART;
}

static void gears(void)
{
    if (keys & KEY_UP && drive.gear != 3)
        ++drive.gear;
    if (keys & KEY_DOWN && drive.gear)
        --drive.gear;
    drive.top = B16(GEARS + 2 * drive.gear);
}

static void controls(void)
{
    int16_t n;
    uint8_t t;

    if (keys & KEY_GAS) {
        n = drive.rpm + RPM_STEP;
        if (n < RPM_MOST)
            drive.rpm = n;
    }
    t = (uint16_t)drive.rpm >> 8;
    n = drive.speed - drive.top;
    if (!drive.manual || drive.gear & 2) {
        n -= t & 1;
        t >>= 1;
    }
    drive.power = n < 0 ? t : 0;
    drive.brake = 0;
    if (keys & KEY_BRAKE) {
        n = drive.rpm - RPM_STEP;
        if (n >= 0)
            drive.rpm = n;
        if (drive.speed > 0)
            drive.brake = BRAKE;
    }
    if (keys & KEY_LEFT && drive.steer >= -128 + STEER_STEP)
        drive.steer -= STEER_STEP;
    if (keys & KEY_CENTRE)
        drive.steer = 0;
    if (keys & KEY_RIGHT && drive.steer <= 127 - STEER_STEP)
        drive.steer += STEER_STEP;
    if (drive.manual)
        gears();
}

/* Puts the car on the ground, or in the air above it. */
static void stand(void)
{
    int16_t h = best_height - 110;
    uint16_t sum;
    int16_t v;

    h -= drive.at.y + ((uint16_t)best_height >= 110);
    if (h >= 0) {
        drive.grip = 2;
        drive.off_road = 0;
        return;
    }
    drive.at.y = best_height - 80;
    if ((int16_t)(drive.vy - 0x77 - ((uint16_t)best_height >= 80)) >= 0)
        crash();
    drive.vy = 0;
    if (drive.grip != 1) {
        drive.grip = (int8_t)(drive.turn_yaw - SLIDE_TURN) >= 0 || (int8_t)(drive.turn_yaw + 4) < 0;
        return;
    }
    if (drive.speed < 0)
        return;
    if (drive.speed) {
        v = drive.vx >> 2;
        sum = (uint16_t)v * (uint16_t)v;
        v = drive.vy >> 2;
        sum += (uint16_t)v * (uint16_t)v;
        v = drive.vz >> 2;
        sum += (uint16_t)v * (uint16_t)v;
        v = mul(125, (uint16_t)root(sum) << 2);
        if ((int16_t)(v - drive.speed) >= 0)
            return;
    }
    drive.grip = 0;
}

static void move(void)
{
    drive.at.x += drive.vx;
    drive.at.y += drive.vy;
    drive.at.z += drive.vz;
}

static void swing(void)
{
    uint16_t part;

    drive.at.pitch += drive.turn_pitch;
    drive.at.roll += drive.turn_roll;
    drive.at.yaw += drive.turn_yaw;
    part = (uint16_t)drive.yaw_part + drive.turn_part;
    drive.yaw_part = part;
    if (part >> 8)
        ++drive.at.yaw;
}

/* The car goes where it points. */
static void follow(void)
{
    int16_t n;
    uint16_t t;

    drive.vx = mul(look[2], drive.speed);
    drive.vy = mul(look[5], drive.speed);
    drive.vz = mul(look[8], drive.speed);
    n = drive.speed < 30 ? drive.speed : 30;
    t = (uint16_t)mul(drive.steer, n);
    drive.turn_part = (uint8_t)(t << 5);
    drive.turn_yaw = (int8_t)((int8_t)t >> 3);
}

static int8_t half(int8_t to, int8_t from)
{
    int8_t d = to - from, h = d >> 1;

    return h < 0 ? h : h + (d & 1);
}

static void run(void)
{
    int16_t a, s;

    move();
    if (drive.grip == 2) {
        swing();
        drive.vy += FALL;
        return;
    }
    a = mul(look[5], 12) << 1;
    a = (uint16_t)a + drive.power - drive.brake - (drive.power > (uint16_t)~(uint16_t)a);
    if (drive.off_road) {
        drive.vx = mul(121, drive.vx);
        drive.vy = mul(121, drive.vy);
        drive.vz = mul(121, drive.vz);
    }
    drive.vx += mul(look[2], a);
    drive.vy += mul(look[5], a);
    drive.vz += mul(look[8], a);
    s = mul(look[2], drive.vx);
    s += mul(look[5], drive.vy);
    s += mul(look[8], drive.vz);
    drive.speed = s;
    drive.turn_pitch = half(best_pitch, drive.at.pitch);
    drive.turn_roll = half(best_roll, drive.at.roll);
    swing();
    if (drive.grip != 1)
        follow();
}

/* The loop: the car follows the path. */
static void ride(void)
{
    PATHS_IN();
    path_at(&ride_car, &drive.at);
    TRACK_IN();
    if (!race.start) {
        ride_car.phase += ride_car.speed;
        if (ride_car.phase < ride_car.speed)
            ride_car.node += 9;
    }
    lane_shift(ride_car.lane, &drive.at);
    drive.at.x += drive.loop_shift;
    if (ride_car.node != drive.loop_end)
        return;
    drive.loop = 0;
    follow();
    drive.vy = -40;
    drive.turn_pitch = -5;
}

static uint8_t at_loop(void)
{
    int16_t d = drive.at.x - 0x589C;

    if (d < 0 || (int16_t)(d - 0x0317) >= 0)
        return 0;
    d = drive.at.z - 0x08EC - 1;
    if (d < 0 || (int16_t)(d - 0x016A) >= 0)
        return 0;
    if (drive.at.pitch | drive.at.roll)
        return 0;
    if ((uint8_t)drive.at.yaw >= 0x9C || (uint8_t)drive.at.yaw < 0x88)
        return 0;
    return drive.speed >= 0x50;
}

void drive_pass(void)
{
    if (!drive.loop) {
        if (!at_loop()) {
            if (!ground_choose())
                return;
            stand();
            controls();
            run();
            return;
        }
        drive.loop = 1;
        ride_car.node = RIDE_FIRST;
        drive.loop_shift = drive.at.x - 0x59FC;
        drive.loop_end = drive.speed < 0xD3 ? 0x7C2D : 0x7C51;
    }
    ride();
}
