#ifndef VIEW_H_
#define VIEW_H_

#include <stdint.h>
#include "../rules/rules.h"

/* The picture of the road. A picture is made in two parts: scene_build turns
 * the things in view into a list of polygons on the screen, and list_draw fills
 * them. All lengths here are in half units of the world. */

#ifdef HOST
#define FASTCALL
#define CALLEE
#else
#define FASTCALL __z88dk_fastcall
#define CALLEE __z88dk_callee
#endif

#define VIEW_W 256
#define VIEW_H 128
#define NEAR_Z 128              /* half units. Nothing nearer is drawn */
#define MOST_POINTS 64
#define MOST_THINGS 64
#define LIST_BYTES 2048         /* in main memory */

/* A piece of the track or a car that can be in view. */
typedef struct {
    int16_t x, y, z;            /* in the world, half units */
    uint16_t yaw, pitch, roll;  /* 65536 is a full turn */
    uint8_t type;
} place_t;

/* The camera of this picture. */
typedef struct {
    int16_t x, y, z;
    uint16_t yaw, pitch, roll;
} eye_t;

/* A model, read from the original when the program starts. Parts are as in the
 * original; the colours are ours. */
typedef struct {
    const uint8_t *groups;      /* where they are while a scene is built */
    uint16_t radius;            /* half units */
    uint8_t flat, shift;
    uint16_t paint;             /* the first of its parts in face_paint and face_side */
} model_t;

/* In the list: count, colour, then x and y of each corner. Count 0 ends it.
 * Bit 7 of the count: a row of lines and no face. */

/* A byte of the original's models, 0xB232 to 0xC46E. On the Next they are at 0x4000 while a scene is built. */
#define MODELS 0xB232
#define MODELS_LENGTH 0x123D
#ifdef HOST
#define M8(a) (orig[(uint16_t)(a)])
#else
#define M8(a) (*(const uint8_t *)((uint16_t)(a) - MODELS + 0x4000))
#endif

/* The table of the types, while the models are read. */
#ifdef HOST
#define TYPE_AT(t) B16(0x9700 + (t))
#else
#define TYPE_AT(t) (*(const uint16_t *)(0x7700 + (t)))
#endif
#define KINDS 0x60              /* types / 2 */
#define MOST_PARTS 520

/* On the Next these tables are after the models in their page. */
#ifdef HOST
extern model_t models[KINDS];
#else
#define models ((model_t *)0x5400)
#endif
/* A material for each part of each model: paint.c. It is in bank rules, and models_read copies it. */
extern const uint8_t paint_table[MOST_PARTS];
#ifdef HOST
#define face_paint paint_table
#else
#define face_paint ((uint8_t *)0x5C00)
#endif
/* Where each face looks: 255 up, 254 down, else its yaw / 2. */
#ifdef HOST
extern uint8_t face_side[MOST_PARTS];
#else
#define face_side ((uint8_t *)0x5800)
#endif
extern const int16_t sine_table[257];
void models_read(void);          /* bank rules */

extern eye_t eye;
/* points.asm, or points.c on the Mac. */
typedef struct {
    int16_t x, y, z;
} deep_t;
extern int16_t thing_m[9], thing_x, thing_y, thing_z;
extern const uint8_t *part_at, *part_paint, *part_side;
extern uint8_t part_yaw, part_colour, part_front;
extern uint8_t part_flat;               /* seen from above: all its faces show */
extern uint8_t part_deep;               /* it can go through the near plane: fill deep */
extern uint8_t corners[256];
extern deep_t deep[];
void matrix_down(uint8_t n) FASTCALL;
void points_make(void);
void points_level(void);                /* for a level thing seen from a level car */
extern uint16_t part_turn;
extern uint8_t part_shift, part_same;   /* same: turn and size are those of the thing before */
void parts_make(void);
extern int8_t rough_s, rough_c, rough_x, rough_z, rough_size;
uint8_t outside_view(void);             /* by the high bytes: behind the eye, or beside the view */
void face_cut(const uint8_t *at, uint8_t n);
int16_t scale_part(int16_t a, int16_t b) CALLEE;        /* 16384 * a / b, for a between 0 and b */

extern int16_t eye_m[9];        /* 16384 is 1 */
extern place_t places[MOST_THINGS];     /* in main memory: the cars first, then the track from TRACK_FIRST on */
#define TRACK_FIRST THINGS
extern uint8_t place_count;

/* The car and the others before the pass that is shown, and after it. */
extern pose_t car_was, car_is;
extern uint8_t yaw_part_was, yaw_part_is;
extern thing_t things_was[THINGS + 1];
extern uint8_t part;                    /* how far between the two, of 256 */
void *view_start(void);                 /* bank view: once, when the mountains are in RAM */
void *sky_forget(void);                 /* bank view: something else has drawn on the pictures */
void *picture_make(void);               /* bank view: the whole picture on the hidden buffer */

extern uint8_t list[LIST_BYTES];
extern uint8_t *list_end;

int16_t sine16(uint16_t a) FASTCALL;
int16_t along(int16_t n) FASTCALL;              /* n * part / 128 */
int16_t scale(int16_t a, int16_t b) CALLEE;     /* a * b / 16384, b at most 16384 */
void scene_turn(void);                          /* eye_m from the angles of eye */
void scene_build(void);
void list_draw(uint8_t *screen);                /* on the Mac only */
void list_fill(void);                           /* fill.asm */
void corner(int16_t x, int16_t y);              /* one more in the list */

#define SKY 192                 /* 8 colours, the last one at the horizon */
#define SKY_LOW 199
#define GROUND 5

#endif
