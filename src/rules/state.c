#include "rules.h"
#include "../view/view.h"

/* What the banks share. It is in main memory. */

drive_t drive;
race_t race;
uint8_t did, keys;
int8_t look[9];
car_t cars[CARS];
car_t ride_car = { 0, 0, 0x40, 0xB8, 0 };
car_t champion_car = { CHAMPION_PATH, 0, 0x40, 0xBC, 0 };
thing_t things[THINGS + 1];

place_t places[MOST_THINGS];
uint8_t place_count;
pose_t car_was, car_is;
uint8_t yaw_part_was, yaw_part_is;
thing_t things_was[THINGS + 1];
uint8_t part;
uint8_t list[LIST_BYTES];
#ifdef HOST
model_t models[KINDS];
uint8_t face_side[MOST_PARTS];
#endif

uint8_t carry;

uint8_t bcd_add(uint8_t a, uint8_t b)
{
    uint8_t low = (a & 15) + (b & 15), high = (a >> 4) + (b >> 4);

    if (low > 9) {
        low -= 10;
        ++high;
    }
    carry = high > 9;
    return (uint8_t)((carry ? high - 10 : high) << 4 | low);
}

uint8_t bcd_sub(uint8_t a, uint8_t b)
{
    int8_t low = (int8_t)((a & 15) - (b & 15)), high = (int8_t)((a >> 4) - (b >> 4));

    if (low < 0) {
        low += 10;
        --high;
    }
    carry = high < 0;
    return (uint8_t)((carry ? high + 10 : high) << 4 | low);
}
