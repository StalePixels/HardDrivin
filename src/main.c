/* Start-up, then the game: the pages, the tour, the race and the challenge. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "game.h"
#include "mem_slots.h"
#include "rules/rules.h"
#include "view/view.h"
#include "ui/ui.h"
#include "front/front.h"
#include "tunes/tune.h"

#define VECTORS 0xBFE0          /* 32 bytes, above the stack */
#define SECOND 50               /* waits, in fiftieths */

volatile uint8_t frames;
uint8_t frame_units, back, back_number;
const uint8_t picture_pages[PICTURES] = { PAGE_PICTURE_1, PAGE_PICTURE_2, PAGE_PICTURE_3 };
static volatile uint8_t waiting;        /* the picture for the next frame, 1 to 3, or 0 */
static volatile uint8_t showing;        /* 0 to 2 */
int16_t engine_speed;
uint8_t engine_on;
uint16_t pictures;              /* made since the start */
uint8_t passes;
uint8_t control;                /* 1 to 5, as on the page of the options */

/* The pieces of HARD.DAT in the file, from address 0x5DC0 on. */
static const uint16_t piece_at[] = { 7552, 10240, 15104, 19968, 24832, 29696, 34560, 39424, 44288, 49152 };
static const uint16_t piece_long[] = { 2432, 4608, 4608, 4608, 4608, 4608, 4608, 4608, 4608, 2104 };
#define MUSIC_AT 54144          /* MUSIC.DAT, in two pieces */
#define MUSIC_PIECE 4480
#define MUSIC_REST 58880

static void tick(void)
{
    uint8_t six = ZXN_READ_REG(REG_MMU6), seven = ZXN_READ_REG(REG_MMU7);

    ++frames;
    if (waiting) {
        showing = waiting - 1;
        waiting = 0;
        ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, picture_pages[showing] >> 1);
    }
    ZXN_NEXTREG(REG_MMU6, SOUND_BANK_LOW);
    ZXN_NEXTREG(REG_MMU7, SOUND_BANK_HIGH);
    sound_tick();
    ZXN_NEXTREGA(REG_MMU6, six);
    ZXN_NEXTREGA(REG_MMU7, seven);
}

static void sound(uint8_t n)
{
    intrinsic_di();
    sp_far16_ptr(sound_start, (void *)(uint16_t)n, SP_BANK16(SOUND_BANK));
    intrinsic_ei();
}

/* --- the original ----------------------------------------------------------*/

static orig_read_t want;

static uint8_t orig_get(uint16_t at, uint16_t length, uint8_t page, uint16_t to)
{
    want.file = 0;
    want.pos = at;
    want.len = length;
    want.page = page;
    want.off = to;
    return (uint8_t)(uint16_t)sp_far8_ptr(orig_read, &want, SPO_PAGE_DISK);
}

/* Slot 2 has the page of `to`, slot 3 gets that of `from`. */
static void copy_high(uint16_t from, uint16_t to, uint8_t n)
{
    slot3_set(PAGE_ORIG + (uint8_t)((from - 0x4000) >> 13));
    memcpy((void *)(to - 0x4000), (const void *)(0x6000 | (from & 0x1FFF)), n);
}

static uint8_t original_load(void)
{
    static uint8_t i;
    uint16_t to = 0x5DC0;

    for (i = 0; i != sizeof piece_at / 2; ++i) {
        if (orig_get(piece_at[i], piece_long[i], PAGE_ORIG + (uint8_t)((to - 0x4000) >> 13), to & 0x1FFF))
            return 1;
        to += piece_long[i];
    }
    if (orig_get(MUSIC_AT, MUSIC_PIECE, PAGE_REPLAY, 0) || orig_get(MUSIC_REST, MUSIC_LENGTH - MUSIC_PIECE, PAGE_REPLAY, MUSIC_PIECE))
        return 1;
    /* The models get a page of their own, then the tables above 0xBFFF go where the rules can see them. */
    slot2_set(PAGE_MODELS);
    slot3_set(PAGE_ORIG_A);
    memcpy((void *)0x4000, (const void *)(MODELS - 0x4000), 0xC000 - MODELS);
    slot3_set(PAGE_ORIG_C);
    memcpy((void *)(0x4000 + 0xC000 - MODELS), (const void *)0x6000, MODELS + MODELS_LENGTH - 0xC000);
    slot2_set(PAGE_ORIG_8);
    copy_high(0xC46F, HALF_LENGTH, 0x90);
    copy_high(0xE27C, FIRST_NODES, 0x1A);
    copy_high(0xE986, FENCES, 0x4A);
    copy_high(0xEA13, BACK_GATE, 4 * BACK_GATES);
    copy_high(0xEAF8, GATES + 0xF8, 0x32);
    copy_high(0xEFA8, SLOPE_LEAN, 0x9C);
    copy_high(0xFEB5, TURN, 0x18);
    memcpy(race.best, (const void *)(0x964B - 0x4000), 3);
    memcpy(race.champion_time, (const void *)(0x961B - 0x4000), 3);
    slot3_set(PAGE_ORIG_C);
    memcpy(font_small, (const void *)(0x6000 | (0xDF58 & 0x1FFF)), 0xE000 - 0xDF58);
    slot3_set(PAGE_ORIG_E);
    memcpy(font_small + (0xE000 - 0xDF58), (const void *)0x6000, 0x30);
    memcpy(font_big, (const void *)0x6030, sizeof font_big);
    memcpy(cracks, (const void *)(0x6000 | (0xE872 & 0x1FFF)), sizeof cracks);
    slot2_set(10);
    slot3_set(11);
    return 0;
}

/* The music goes in the bank of its player. */
static void *music_put(void)
{
    slot3_set(PAGE_REPLAY);
    memcpy(music, (const void *)0x6000, MUSIC_LENGTH);
    slot3_set(11);
    return 0;
}

/* --- bank rules ------------------------------------------------------------*/

#define RULE_MODELS 0
#define RULE_READ 1
#define RULE_RACE 2
#define RULE_CHALLENGE 3
#define RULE_PASS 4
#define RULE_TOUR 5
#define RULE_TOUR_START 6
#define RULE_TRACK 7            /* only the pieces round drive.at */

static void *rule(void *arg)
{
    slot2_set(PAGE_ORIG_8);
    slot3_set(PAGE_ORIG_A);
    switch ((uint8_t)(uint16_t)arg) {
    case RULE_MODELS:
        slot2_set(PAGE_MODELS);
        slot3_set(PAGE_ORIG_8);
        models_read();
        break;
    case RULE_READ:
        traffic_read();
        break;
    case RULE_RACE:
        race_start();
        track_near();
        break;
    case RULE_CHALLENGE:
        challenge_start();
        track_near();
        break;
    case RULE_TOUR_START:
        traffic_start();
        break;
    case RULE_TOUR:
        tour_pass();
        track_near();
        break;
    case RULE_TRACK:
        track_near();
        break;
    default:
        rules_pass();
        track_near();
    }
    slot2_set(10);
    slot3_set(11);
    return 0;
}

static void rules_do(uint8_t n)
{
    sp_far16_ptr(rule, (void *)(uint16_t)n, SP_BANK16(RULES_BANK));
}

/* --- pictures --------------------------------------------------------------*/

/* Gives the picture to the next frame, and takes one that is free. */
static void flip(void)
{
    while (waiting)
        ;
    intrinsic_di();
    waiting = back_number + 1;
    do
        if (++back_number == PICTURES)
            back_number = 0;
    while (back_number == waiting - 1 || back_number == showing);
    intrinsic_ei();
    back = picture_pages[back_number];
    ++pictures;
}

static void page_show(uint8_t n)
{
    sp_far16_ptr(page_draw, (void *)(uint16_t)n, SP_BANK16(FRONT_BANK));
    sp_far16(sky_forget, SP_BANK16(VIEW_BANK));
    sp_far16(panel_draw, SP_BANK16(FRONT_BANK));
    flip();
}

/* The same page on all three, to draw more on it while it shows. */
static void page_show_all(uint8_t n)
{
    page_show(n);
    page_show(n);
    page_show(n);
}

static uint8_t any_key(void)
{
    return (~z80_inp(0x00FE) & 31) != 0;
}

static void keys_free(void)
{
    while (any_key())
        ;
}

/* Waits n fiftieths, or until a key when stop is not 0. Returns 1 for a key. */
static uint8_t wait(uint16_t n, uint8_t stop)
{
    uint8_t last = frames;

    while (n) {
        if (stop && any_key())
            return 1;
        if (frames != last) {
            ++last;
            --n;
        }
    }
    return 0;
}

static void moment_same(void)
{
    car_was = car_is;
    yaw_part_was = yaw_part_is;
    memcpy(things_was, things, sizeof things);
}

/* The state before a pass becomes the start of the movement that is shown. */
static void moment_next(void)
{
    car_was = car_is;
    yaw_part_was = yaw_part_is;
    rpm_was = rpm_is;
    speed_was = speed_is;
    memcpy(things_was, things, sizeof things);
}

static void moment_now(void)
{
    car_is = drive.at;
    yaw_part_is = drive.yaw_part;
}

static uint8_t units, last_frame;

static void clock_start(void)
{
    units = 0;
    last_frame = frames;
}

/* Shows pictures until the next pass is due. */
static void show_pass(void)
{
    static uint8_t now;

    for (;;) {
        now = frames;
        units += (uint8_t)(now - last_frame) * frame_units;
        last_frame = now;
        if (units >= PASS_UNITS) {
            units -= PASS_UNITS;
            if (units >= PASS_UNITS)
                units = 0;
            return;
        }
        part = (uint8_t)(((uint16_t)units << 8) / PASS_UNITS);
        engine_speed = speed_was + (int16_t)((int32_t)(speed_is - speed_was) * part >> 8);
        sp_far16(picture_make, SP_BANK16(VIEW_BANK));
        sp_far16(panel_draw, SP_BANK16(FRONT_BANK));
        flip();
    }
}

/* --- controls --------------------------------------------------------------*/

#define JOY_RIGHT 1
#define JOY_LEFT 2
#define JOY_DOWN 4
#define JOY_UP 8
#define JOY_FIRE 16

static uint8_t joystick(void)
{
    uint8_t v, k = 0;

    switch (control) {
    case 2:
        return z80_inp(0x001F) & 31;
    case 3:
        v = ~z80_inp(0x007F);
        if (v & 1) k |= JOY_UP;
        if (v & 2) k |= JOY_DOWN;
        if (v & 4) k |= JOY_LEFT;
        if (v & 8) k |= JOY_RIGHT;
        if (v & 128) k |= JOY_FIRE;
        return k;
    case 4:
        v = ~z80_inp(0xEFFE);
        if (v & 16) k |= JOY_LEFT;
        if (v & 8) k |= JOY_RIGHT;
        if (v & 4) k |= JOY_DOWN;
        if (v & 2) k |= JOY_UP;
        if (v & 1) k |= JOY_FIRE;
        return k;
    case 5:
        if (~z80_inp(0xF7FE) & 16) k |= JOY_LEFT;
        v = ~z80_inp(0xEFFE);
        if (v & 16) k |= JOY_DOWN;
        if (v & 8) k |= JOY_UP;
        if (v & 4) k |= JOY_RIGHT;
        if (v & 1) k |= JOY_FIRE;
        return k;
    }
    return 0;
}

static void keys_read(void)
{
    uint8_t k = 0, v = ~z80_inp(0xFBFE);

    if (v & 1) k |= KEY_GAS;
    if (v & 2) k |= KEY_UP;
    v = ~z80_inp(0xFDFE);
    if (v & 1) k |= KEY_BRAKE;
    if (v & 2) k |= KEY_DOWN;
    v = ~z80_inp(0xDFFE);
    if (v & 1) k |= KEY_RIGHT;
    if (v & 2) k |= KEY_LEFT;
    if (~z80_inp(0x7FFE) & 1) k |= KEY_CENTRE;
    if (~z80_inp(0xEFFE) & 1) k |= KEY_ABORT;
    v = joystick();
    if (v & JOY_LEFT) k |= KEY_LEFT;
    if (v & JOY_RIGHT) k |= KEY_RIGHT;
    if (v & JOY_UP) k |= v & JOY_FIRE ? KEY_UP : KEY_GAS;
    if (v & JOY_DOWN) k |= v & JOY_FIRE ? KEY_DOWN : KEY_BRAKE;
    keys = k;
}

/* --- the replay ------------------------------------------------------------*/

#define KEPT 48                 /* passes */
typedef struct {
    pose_t car;
    thing_t cars[CARS];
} kept_t;                       /* 48 of them fit in the page */
#define KEPT_AT ((kept_t *)0x6000)
#define OWN_CAR 0xB8
#define ASIDE ((void *)0x7C00)  /* in the same page: the traffic, during a replay */

static uint8_t kept_next, kept_count;

static void replay_keep(void)
{
    slot3_set(PAGE_REPLAY);
    KEPT_AT[kept_next].car = drive.at;
    memcpy(KEPT_AT[kept_next].cars, things, sizeof(thing_t) * CARS);
    slot3_set(11);
    if (++kept_next == KEPT)
        kept_next = 0;
    if (kept_count != KEPT)
        ++kept_count;
}

/* The last passes again, seen from a place beside the car. */
static void replay(void)
{
    static uint8_t i, n, mode, dead;
    static pose_t own;

    sound(SOUND_OFF);
    mode = race.mode;
    own = drive.at;
    slot3_set(PAGE_REPLAY);
    memcpy(ASIDE, things, sizeof things);
    slot3_set(11);
    race.mode = MODE_REPLAY;
    n = kept_next + KEPT - kept_count;
    if (n >= KEPT)
        n -= KEPT;
    clock_start();
    for (i = 0; i != kept_count; ++i) {
        moment_next();
        slot3_set(PAGE_REPLAY);
        memcpy(things, KEPT_AT[n].cars, sizeof(thing_t) * CARS);
        car_is = KEPT_AT[n].car;
        slot3_set(11);
        if (++n == KEPT)
            n = 0;
        things[CARS].type = OWN_CAR;
        things[CARS].at = car_is;
        things[CARS].at.y += 66;
        things[CARS + 1].type = 0;
        car_is.x += 400;
        car_is.y -= 150;
        car_is.z -= 1200;
        car_is.pitch = car_is.roll = 0;
        car_is.yaw = -13;
        yaw_part_is = 0;
        drive.at = car_is;
        rules_do(RULE_TRACK);
        if (!i)
            moment_same();
        dead = kept_count - i < 11;
        notes_make();
        if (dead)
            notes_crash();
        show_pass();
        keys_read();
        if (keys & KEY_ABORT) {
            race.off_note = 0x10;
            break;
        }
    }
    slot3_set(PAGE_REPLAY);
    memcpy(things, ASIDE, sizeof things);
    slot3_set(11);
    race.mode = mode;
    drive.at = own;
    rules_do(RULE_TRACK);
    kept_count = 0;
    sound(SOUND_ENGINE);
}

/* --- the race --------------------------------------------------------------*/

static uint16_t recorded;       /* bytes of the path of the challenge */

static void record(void)
{
    node_t *n = (node_t *)(0x6000 + recorded);

    if (recorded == CHAMPION_NODES * sizeof(node_t))
        return;
    slot3_set(PAGE_RECORD);
    n->x = drive.at.x;
    n->y = drive.at.y + 94;
    n->z = drive.at.z;
    n->pitch = drive.at.pitch;
    n->yaw = drive.at.yaw;
    n->roll = drive.at.roll;
    slot3_set(11);
    recorded += sizeof(node_t);
}

/* One pass, and the pictures on the way to it. */
static void pass(void)
{
    keys_read();
    moment_next();
    rules_do(RULE_PASS);
    ++passes;
    if (did & DID_TIME_OUT)
        return;
    if (did & DID_REPLAY) {
        replay();
    }
    rpm_is = drive.rpm;
    speed_is = drive.speed;
    engine_on = drive.rpm != 0;
    moment_now();
    if (did & DID_RESTART)
        moment_same();
    replay_keep();
    notes_make();
    if (did & DID_LAP && race.mode == MODE_RACE)
        panel_lap();
    show_pass();
}

static void race_begin(uint8_t which)
{
    rules_do(which);
    rpm_is = speed_is = 0;
    kept_count = recorded = 0;
    panel_texts();
    moment_now();
    keys = 0;
    rules_do(RULE_PASS);
    moment_now();
    moment_same();
    notes_make();
    sound(SOUND_ENGINE);
    clock_start();
}

static void challenge_run(void)
{
    static uint8_t i;

    sound(SOUND_OFF);
    page_show(PAGE_RULES);
    sound(TUNE_CHALLENGE);
    keys_free();
    wait(60 * SECOND, 1);
    race_begin(RULE_CHALLENGE);
    for (;;) {
        pass();
        if (!race.start && !champion_car.phase)
            record();
        if (did & DID_TIME_OUT)
            break;
        if (race.champion && race.gate_note <= 6) {
            sound(SOUND_OFF);
            page_show(PAGE_WON);
            slot2_set(PAGE_RECORD);
            slot3_set(PAGE_ORIG_6);
            memcpy((void *)CHAMPION_PATH, (const void *)0x4000, recorded);
            slot2_set(10);
            slot3_set(11);
            for (i = 0; i != 3; ++i)
                race.best[i] = race.champion_time[i] = race.lap[i];
            race.best[1] = bcd_add(race.best[1], 5);
            wait(5 * SECOND, 0);
            return;
        }
        if (!memcmp(race.lap, race.champion_time, 3) || did & DID_RESTART)
            break;
    }
    sound(SOUND_OFF);
    page_show(did & DID_RESTART ? PAGE_OUT : PAGE_LOST);
    /* The original gives a minute with each second here. */
    race.best[1] = bcd_add(race.best[1], 1);
    if (race.best[1] != 0x60)
        ++race.best[2];
    wait(5 * SECOND, 0);
}

static void race_run(void)
{
    race_begin(RULE_RACE);
    do
        pass();
    while (!(did & DID_TIME_OUT));
    sound(SOUND_OFF);
    if (race.won) {
        challenge_run();
        return;
    }
    page_show(PAGE_OVER);
    wait(2 * SECOND, 0);
}

/* --- before the race -------------------------------------------------------*/

/* The map with its texts, and a tour of the track, until a key. */
static void attract(void)
{
    static uint8_t text, i;

    memset(panel_all, 1, PICTURES);
    keys_free();
    rules_do(RULE_TOUR_START);
    for (;;)
        for (text = 1; text != 4; ++text) {
            race.mode = MODE_DEMO;
            page_show_all(PAGE_TRACK);
            while (sp_far16_ptr(letter_next, (void *)(uint16_t)text, SP_BANK16(FRONT_BANK)))
                if (wait(3, 1))
                    return;
            if (wait(5 * SECOND, 1))
                return;
            clock_start();
            for (i = 0; i != 100; ++i) {
                moment_next();
                rules_do(RULE_TOUR);
                moment_now();
                if (!i)
                    moment_same();
                notes_make();
                show_pass();
                if (any_key())
                    return;
            }
        }
}

static void gears_choose(void)
{
    static uint8_t n;

    drive.manual = 0;
    drive.top = 0x1C0;
    gears_left = 0x16;
    page_show_all(PAGE_GEARS);
    keys_free();
    for (;;) {
        sp_far16(gears_draw, SP_BANK16(FRONT_BANK));
        for (n = 0; n != SECOND; ++n) {
            wait(1, 0);
            keys_read();
            if (keys & KEY_GAS)
                return;
            if (keys & KEY_LEFT && drive.manual) {
                drive.manual = 0;
                break;
            }
            if (keys & KEY_RIGHT && !drive.manual) {
                drive.manual = 1;
                break;
            }
        }
        if (n != SECOND)
            continue;
        if (!gears_left)
            return;
        gears_left = bcd_sub(gears_left, 1);
    }
}

static void fade_do(uint8_t what)
{
    sp_far16_ptr(fade, (void *)(uint16_t)what, SP_BANK16(FRONT_BANK));
}

static void options(void)
{
    static uint8_t v;

    fade_do(FADE_START);
    page_show(PAGE_CREDITS);
    fade_do(FADE_IN);
    sound(TUNE_TITLE);
    keys_free();
    while (!any_key())
        ;
    sound(SOUND_FADE);
    fade_do(FADE_OUT);
    wait(SECOND, 0);
    page_show(PAGE_OPTIONS);
    fade_do(FADE_IN);
    keys_free();
    do
        v = ~z80_inp(0xF7FE) & 31;
    while (!v);
    for (control = 1; !(v & 1); v >>= 1)
        ++control;
    fade_do(FADE_OUT);
    wait(SECOND, 0);
    page_show(PAGE_SIDE);
    fade_do(FADE_IN);
    keys_free();
    for (;;) {
        if (~z80_inp(0xBFFE) & 2) {
            race.left_side = 1;
            break;
        }
        if (~z80_inp(0xFBFE) & 8) {
            race.left_side = 0;
            break;
        }
    }
    fade_do(FADE_OUT);
    wait(SECOND, 0);
    fade_do(FADE_END);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    while (original_load() || load_group(GROUP_HILLS) || load_group(GROUP_PANEL) || load_group(GROUP_MAP) ||
           load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0))
        ;
    sp_far16(music_put, SP_BANK16(SOUND_BANK));
    sp_far16(view_start, SP_BANK16(VIEW_BANK));
    rules_do(RULE_MODELS);
    rules_do(RULE_READ);
    frame_units = ZXN_READ_REG(REG_PERIPHERAL_1) & 0x04 ? 5 : 6;
    back_number = 1;
    back = PAGE_PICTURE_2;
    sp_irq_im2_on((void *)VECTORS, tick);
    panel_texts();
    ZXN_NEXTREG(0x69, 0x80);         /* Layer 2 on, the ULA is off */
    options();
    for (;;) {
        attract();
        gears_choose();
        race_run();
    }
}
