#include "tune.h"

/* The player of the original's music. A tune is an order list for each of the
 * three voices. An order list has patterns, with how often and how much higher
 * they play. A pattern has notes and lengths, and says which instrument and
 * which chord they have. */

#define M(a) (music[(uint16_t)((a) - MUSIC_FIRST)])
#define M16(a) (M(a) | (uint16_t)M((a) + 1) << 8)

#define TUNES 0xC821            /* three order lists for each */
#define PATTERNS 0xC7DB         /* the low bytes of their places, then the high ones */
#define INSTRUMENTS 0xC907
#define NOTES 0xCA3A            /* the period of each note */
#define CHORDS 0xC9BD           /* 8 bytes each */

#define BUZZ 4                  /* in an instrument: the chip's own envelope */

uint8_t music[MUSIC_LENGTH];
uint8_t tune_on, tune_fade, tune_volume;
uint8_t ay[14];

typedef struct {
    /* the order list and the pattern */
    uint16_t order, start, at, sound;
    uint8_t times, higher, end, left, note, chord, playing;
    /* the chord */
    uint16_t step;
    uint8_t step_left, steps_left, chord_flags;
    uint8_t slots[8];           /* the instruments that the order list has chosen */
    /* the note */
    uint16_t tone, slide, slide_step, instrument;
    uint8_t volume, hold, wait, swing, kind, stage;
} voice_t;

static voice_t voices[3];
static uint8_t mixer;           /* register 7 of the next frame */

#define ATTACK 0
#define DECAY 1
#define SUSTAIN 2
#define RELEASE 3

static void note_start(voice_t *v, uint8_t i, uint8_t length)
{
    uint16_t s = v->sound;

    v->instrument = s;
    v->hold = length;
    v->volume = 0;
    v->wait = M(s + 5);
    v->swing = (M(s + 6) & 127) >> 1;
    if (!v->swing)
        v->swing = 1;
    v->slide_step = M16(s + 7);
    v->slide = 0;
    v->kind = M(s + 9);
    v->stage = ATTACK;
    mixer |= 9 << i;
    if (v->kind & 1)
        mixer &= ~(1 << i);
    if (v->kind & 2)
        mixer &= ~(8 << i);
    if (v->kind & BUZZ)
        v->volume = 255;
}

static void slide(voice_t *v)
{
    uint8_t a;

    if (v->wait) {
        if (v->wait == 255 || --v->wait)
            return;
    }
    v->slide += v->slide_step;
    if (--v->swing)
        return;
    a = M(v->instrument + 6);
    if (a & 128)
        v->wait = 255;
    else if (a) {
        v->swing = a;
        v->slide_step = -v->slide_step;
    }
}

/* One frame of a note: its slide and its volume. */
static void note_step(voice_t *v, uint8_t i)
{
    uint16_t s = v->instrument;
    uint8_t a;

    if ((mixer & 9 << i) == 9 << i)
        return;
    if (v->hold && v->hold != 255)
        --v->hold;
    slide(v);
    if (M(s + 9) & BUZZ) {
        if (v->hold)
            return;
        a = 128;
    } else
        switch (v->stage) {
        case ATTACK:
            a = v->volume + M(s);
            if (a >= M(s + 4)) {
                a = M(s + 4);
                v->stage = DECAY;
            }
            break;
        case DECAY:
            a = v->volume + M(s + 1);
            if (a & 128 || a < M(s + 2)) {
                a = M(s + 2);
                v->stage = SUSTAIN;
            }
            v->volume = a;
            return;
        case SUSTAIN:
            if (!v->hold)
                v->stage = RELEASE;
            return;
        default:
            a = v->volume + M(s + 3);
        }
    if (a & 128 && v->stage != ATTACK) {
        v->volume = 0;
        mixer |= 9 << i;
    } else
        v->volume = a;
}

static void chip(void)
{
    static uint8_t i, a;
    uint16_t t;
    voice_t *v = voices;

    if ((mixer & 63) == 63)
        return;
    for (i = 0; i != 3; ++i, ++v)
        note_step(v, i);
    ay[7] = mixer;
    for (i = 0, v = voices; i != 3; ++i, ++v) {
        t = v->tone + v->slide;
        ay[2 * i] = (uint8_t)t;
        ay[2 * i + 1] = t >> 8;
        if (v->kind & 2)
            ay[6] = (uint8_t)((uint8_t)t >> 3);
        a = v->volume < tune_volume ? v->volume : tune_volume;
        ay[8 + i] = a >> 3;
    }
}

static void tone_set(voice_t *v, uint8_t note)
{
    uint16_t a = NOTES + (uint8_t)(note << 1);

    v->tone = M16(a);
}

static void chord_step(voice_t *v)
{
    uint8_t a;

    if (!(v->chord_flags & 128))
        return;
    if (!(v->chord_flags & 63)) {
        v->chord_flags &= 127;
        return;
    }
    if (!(v->chord_flags & 64)) {
        if (--v->step_left)
            return;
        if (--v->steps_left) {
            ++v->step;
            a = M(v->step);
            v->step_left = a & 7;
            tone_set(v, (a >> 3) + v->note);
            return;
        }
    }
    v->step = CHORDS + (uint8_t)(v->chord_flags << 3);
    a = M(v->step);
    if (!(a & 128) && !(v->chord_flags & 64)) {
        v->steps_left = 1;
        return;
    }
    v->chord_flags &= ~64;
    v->step_left = a >> 3 & 7;
    v->steps_left = (a & 7) + 1;
    tone_set(v, v->note);
}

/* What is in a pattern between the notes. */
static void pattern_word(voice_t *v)
{
    uint8_t a = M(v->at);

    if (a < 0x88)
        v->sound = INSTRUMENTS + v->slots[a & 7];
    else if (a == 0xFF) {
        v->end = 1;
        return;
    } else if (a < 0xC0)
        v->chord = a & 15;
    else if (a != 0xC2)
        v->at += 3;
    ++v->at;
}

/* The next pattern of the order list. Returns 0 at its end. */
static uint8_t order_next(voice_t *v)
{
    uint8_t a;

    v->end = 0;
    if (--v->times) {
        v->at = v->start;
        return 1;
    }
    v->times = 1;
    for (;;) {
        a = M(v->order);
        if (a == 0xFF) {
            v->playing = 0;
            v->end = 1;
            return 0;
        }
        ++v->order;
        if (a < 0x80)
            break;
        if (a == 0xFE)
            v->higher = M(v->order++);
        else if (a < 0xC0)
            v->times = a & 31;
        else
            v->slots[a & 7] = M(v->order++);
    }
    v->start = v->at = M(PATTERNS + a) | (uint16_t)M(PATTERNS + 35 + a) << 8;
    return 1;
}

static void voice_step(voice_t *v, uint8_t i)
{
    uint8_t a;

    chord_step(v);
    if (v->end && !order_next(v))
        return;
    if (--v->left) {
        if (M(v->at) & 128)
            pattern_word(v);
        return;
    }
    while ((a = M(v->at)) & 128) {
        pattern_word(v);
        if (v->end && !order_next(v))
            return;
    }
    ++v->at;
    if (a == 0x7F) {            /* a rest */
        v->left = M(v->at++);
        return;
    }
    if (a == 0x7E) {            /* a period as it is */
        v->tone = M16(v->at);
        v->at += 2;
    } else {
        v->note = a + v->higher + 12;
        tone_set(v, v->note);
    }
    v->chord_flags = v->chord | 0xC0;
    v->left = M(v->at++);
    note_start(v, i, v->left);
}

void tune_start(uint8_t n)
{
    static uint8_t i, k;
    uint16_t a = TUNES + (uint8_t)(n * 6);
    voice_t *v = voices;

    ay[7] = mixer = 0xBF;
    ay[8] = ay[9] = ay[10] = 0;
    for (i = 0; i != 3; ++i, ++v, a += 2) {
        v->order = M16(a);
        v->higher = v->chord = v->kind = 0;
        v->times = v->left = v->end = v->playing = 1;
        v->sound = INSTRUMENTS;
        for (k = 0; k != 8; ++k)
            v->slots[k] = k * 10;
    }
    tune_on = n + 1;
    tune_volume = 127;
    tune_fade = 0;
}

void tune_step(void)
{
    static uint8_t i;

    if (tune_fade && tune_volume)
        --tune_volume;
    chip();
    if (!(voices[0].playing | voices[1].playing | voices[2].playing)) {
        if ((mixer & 63) == 63) {
            i = tune_volume;
            tune_start(tune_on - 1);
            tune_volume = i;
        }
        return;
    }
    for (i = 0; i != 3; ++i)
        voice_step(&voices[i], i);
}
