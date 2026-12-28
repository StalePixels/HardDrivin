#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The rules of the game: one pass is a fifth of a second. They change the state
 * and draw nothing. docs/map.md has the formulas. */

/* A byte and a word of the original at its own address. */
#ifdef HOST
extern uint8_t orig[65536];
#define B8(a) (orig[(uint16_t)(a)])
#else
/* The original's 0x8000-0xBFFF is at 0x4000 while the rules run. */
#define B8(a) (*(const uint8_t *)((uint16_t)(a) - 0x4000))
#endif
#ifdef HOST
#define P8(a) (orig[(uint16_t)(a)])
#else
#define P8(a) (*(uint8_t *)((uint16_t)(a) - 0x4000))
#endif
#define B16(a) ((int16_t)(B8(a) | (uint16_t)B8((a) + 1) << 8))

/* Tables above 0xBFFF. On the Next they are copied to where the picture of the dashboard was. */
#ifdef HOST
#define HIGH(a, n) (a)
#else
#define HIGH(a, n) (n)
#endif
#define HALF_LENGTH HIGH(0xC46F, 0x8000)        /* 0x90 bytes, with the next two */
#define HALF_WIDTH HIGH(0xC499, 0x802A)
#define SLOPE HIGH(0xC4C3, 0x8054)              /* rise, 0, height in the middle (2) */
#define FIRST_NODES HIGH(0xE27C, 0x8090)        /* 0x1A */
#define FENCES HIGH(0xE986, 0x8100)             /* 0x4A */
#define GATES HIGH(0xEA00, 0x8200)              /* 0xF8 to 0x12A of it */
#define BACK_GATE (GATES + 0x13)                /* gates with a piece that lies the other way: every 4th byte */
#define BACK_GATES 5
#define SLOPE_LEAN HIGH(0xEFA8, 0x8400)         /* 0x9C bytes with the next: pitch and roll, for each quarter turn */
#define TURN_LEAN HIGH(0xF010, 0x8468)          /* pitch by the way across, pitch, roll by the way across, roll */
#define TURN HIGH(0xFEB5, 0x8500)               /* 0x18: half the angle, 0, radius (2) */

#define MODE_RACE 0
#define MODE_CHALLENGE 1
#define MODE_REPLAY 2
#define MODE_DEMO 3

/* Keys held in this pass. */
#define KEY_GAS 0x01
#define KEY_BRAKE 0x02
#define KEY_LEFT 0x04
#define KEY_RIGHT 0x08
#define KEY_UP 0x10
#define KEY_DOWN 0x20
#define KEY_CENTRE 0x40
#define KEY_ABORT 0x80

typedef struct {
    int16_t x, y, z;                    /* y goes down */
    int8_t pitch, yaw, roll;            /* 256 is a full turn */
} pose_t;

/* A node of a path, 9 bytes. */
typedef struct {
    int16_t x, y, z;
    int8_t pitch, yaw, roll;
}
#ifdef HOST
__attribute__((packed))
#endif
node_t;

typedef struct {
    pose_t at;
    uint8_t type;                       /* 0: the end of the list */
} thing_t;

typedef struct {
    uint16_t node;                      /* where it is on its path, an address of the original */
    uint8_t phase, speed, type;
    int8_t lane;
} car_t;

#define CARS 13
#define THINGS (CARS + 1)               /* the traffic, and the champion */

/* The car. */
typedef struct {
    pose_t at;
    uint8_t yaw_part;                   /* 1/256 of a yaw step */
    int16_t vx, vy, vz;
    int8_t turn_pitch, turn_yaw, turn_roll;
    uint8_t turn_part;
    int8_t steer;
    int16_t speed, rpm;
    uint16_t power, brake, top;         /* top: the speed where the gear stops pulling */
    uint8_t gear, manual;
    uint8_t grip;                       /* 0 on the road, 1 it slides, 2 in the air */
    uint8_t off_road;                   /* 0xFF when no road is under the car */
    uint8_t loop;                       /* it is in the loop */
    uint16_t loop_end;
    int16_t loop_shift;
} drive_t;

typedef struct {
    uint8_t mode, left_side;
    uint8_t crash;                      /* counts down from 0xFF after a crash */
    uint8_t ticks;                      /* passes of this second */
    uint8_t seconds, minutes;           /* BCD: the time that is left */
    uint8_t off_time;                   /* BCD: the time that is left off the road */
    uint8_t start;                      /* BCD: seconds to turn the key, 0 when the car runs */
    uint8_t late;                       /* passes until the last cars go at full speed */
    uint8_t gate;                       /* the low byte of the original's pointer to the next gate */
    uint8_t score[3];                   /* BCD, low first */
    uint8_t lap[3];                     /* BCD: hundredths, seconds, minutes */
    uint8_t best[3];
    uint8_t champion_time[3];
    uint8_t last[3];                    /* the lap that has just ended */
    uint8_t won;                        /* laps that beat the best time */
    uint8_t off_note, gate_note;        /* passes that a message stays on: 0x10 and 0x11 at first */
    uint8_t champion;                   /* the champion is at the line, or the lap ends */
} race_t;

/* What happened in a pass. */
#define DID_CRASH 0x01                  /* the count of a crash has started */
#define DID_REPLAY 0x02                 /* the crash is over: show the replay */
#define DID_RESTART 0x04                /* the car is back at the last gate */
#define DID_TIME_OUT 0x08
#define DID_GATE 0x10
#define DID_LAP 0x20
#define DID_BEST 0x40                   /* the first lap below the best time */

extern drive_t drive;
extern race_t race;
extern car_t cars[CARS];
extern thing_t things[THINGS + 1];
extern uint8_t did, keys;
extern int8_t look[9];                   /* the car's rotation */
extern uint8_t carry;

/* A node by its address in the original, 0x6D60 to 0x7F3B. */
#ifdef HOST
#define path_nodes(a) ((node_t *)&orig[a])
#else
#define path_nodes(a) ((node_t *)(a))
#endif
#define CHAMPION_PATH 0x6D60
#define CHAMPION_NODES 146

extern car_t ride_car, champion_car;

/* The paths and the track are both at 0x6000 on the Next, one at a time. The
 * track is there but between these two. */
#ifdef HOST
#define PATHS_IN()
#define TRACK_IN()
#else
#include <arch/zxn.h>
#define PATHS_IN() ZXN_NEXTREG(REG_MMU3, 55)
#define TRACK_IN() ZXN_NEXTREG(REG_MMU3, 57)
#endif

#ifdef HOST
int16_t mul(int8_t a, int16_t n);
#else
int16_t mul(int8_t a, int16_t n) __z88dk_callee;        /* mul.asm */
#endif
int16_t add_mul(int16_t s, int8_t a, int16_t n);  /* with the carry of the product */
int8_t mul8(int8_t a, int8_t b);
int8_t sine(uint8_t a);
int8_t cosine(uint8_t a);
void turn_matrix(int8_t *m, int8_t pitch, int8_t yaw, int8_t roll);
uint8_t root(uint16_t n);
uint8_t bcd_add(uint8_t a, uint8_t b);
uint8_t bcd_sub(uint8_t a, uint8_t b);

/* The pieces of the track near the car: track_near makes the list after each pass. */
extern uint8_t near_count;
extern uint16_t near_pieces[];
void track_near(void);

uint16_t gate_at(uint8_t gate);
void ground_start(void);
void ground_find(void);                 /* all pieces of the track near the car */
uint8_t ground_choose(void);           /* 0 when the car hit a piece above it */
void ground_loop(void);
extern int16_t best_height;
extern int8_t best_pitch, best_roll;
uint8_t fence_hit(void);
void crash(void);

void drive_stop(void);
void drive_start(void);                 /* at the first line */
void drive_again(void);                 /* at the last gate */
void drive_pass(void);

void path_at(car_t *c, pose_t *p);
void traffic_read(void);
void traffic_start(void);
void traffic_pass(void);
void lane_shift(int8_t lane, pose_t *p);

void race_start(void);
void lap_start(void);                   /* the car at the line, the clock at 0 */
void challenge_start(void);
void tour_pass(void);
void rules_pass(void);

#endif
