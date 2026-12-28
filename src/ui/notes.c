#include <string.h>
#include "../game.h"
#include "../mem_slots.h"
#include "ui.h"
#include "../rules/rules.h"

uint8_t note_count;

/* Main memory writes these, so they are here and not in a bank. */
uint8_t panel_all[PICTURES], panel_lines[PICTURES];
int16_t rpm_was, rpm_is, speed_was, speed_is;
uint8_t gears_left;
note_t notes[NOTES];

static const uint8_t inks[5][8] = {
    { 226, 226, 226, 225, 225, 224, 224, 223 }, { 231, 231, 231, 230, 230, 230, 229, 229 },
    { 235, 235, 234, 234, 234, 233, 233, 233 }, { 243, 243, 243, 242, 242, 242, 241, 241 },
    { 239, 239, 238, 238, 238, 237, 237, 237 },
};

void ink_set(uint8_t n)
{
    memcpy(text_ink, inks[n], 8);
}

void note_copy(uint8_t *to, uint16_t from)
{
    const uint8_t *p = (const uint8_t *)(0x6000 | (from & 0x1FFF));
    uint8_t page = PAGE_ORIG + (uint8_t)((from - 0x4000) >> 13), old = slot3_get(), c;

    slot3_set(page);
    do {
        c = *p++;
        *to++ = c;
        if (p == (const uint8_t *)0x8000) {     /* a text can go on in the next page */
            p = (const uint8_t *)0x6000;
            slot3_set(page + 1);
        }
    } while (!(c & LAST));
    slot3_set(old);
}

uint8_t number(uint8_t *to, uint8_t bcd)
{
    to[0] = bcd >> 4 ? bcd >> 4 : SPACE;
    to[1] = bcd & 15;
    return 2;
}

static note_t *put(uint16_t at, uint8_t ink, uint16_t from)
{
    note_t *n = &notes[note_count];

    if (note_count == NOTES)
        return n - 1;
    ++note_count;
    n->at = at;
    n->ink = ink;
    if (from)
        note_copy(n->text, from);
    return n;
}

void notes_make(void)
{
    note_t *n;

    note_count = 0;
    if (race.mode == MODE_REPLAY) {
        put(AT(72, 8), PEN_YELLOW, 0x9632);
        return;
    }
    if (race.mode == MODE_DEMO) {
        put(AT(64, 117), PEN_YELLOW, 0x966B);
        return;
    }
    if (drive.off_road && !drive.loop && race.off_time < 0x10) {
        put(AT(80, 8), PEN_RED, 0x9578);
        n = put(AT(152, 8), PEN_RED, 0);
        number(n->text, race.off_time);
        n->text[1] |= LAST;
    }
    if (race.mode == MODE_RACE) {
        n = put(AT(104, 118), race.minutes || race.seconds >= 0x20 ? PEN_WHITE : PEN_RED, 0);
        number(n->text, race.minutes);
        n->text[2] = COLON;
        n->text[3] = race.seconds >> 4;
        n->text[4] = (race.seconds & 15) | LAST;
    }
    if (race.start) {
        put(AT(64, 21), PEN_WHITE, 0x952B);
        n = put(AT(120, 30), PEN_WHITE, 0);
        number(n->text, race.start);
        n->text[1] |= LAST;
    }
    if (race.mode == MODE_CHALLENGE) {
        if (race.champion)
            put(AT(104, 19), PEN_YELLOW, 0xFE14);
        return;
    }
    if (race.off_note)
        put(race.off_note & 1 ? AT(72, 3) : AT(40, 3), PEN_SKY, race.off_note & 1 ? 0xE2CF : 0xE2DD);
    else if (race.gate_note & 1)
        put(AT(88, 19), PEN_YELLOW, 0xE2F3);
    else if (race.gate_note) {
        put(AT(80, 19), PEN_YELLOW, 0x97C8);
        if (race.won)
            put(race.won == 1 ? AT(24, 29) : AT(64, 29), PEN_YELLOW, race.won == 1 ? 0x97E6 : 0x97D5);
    }
}

/* The picture of the crash in the replay: four letters. */
void notes_crash(void)
{
    static const uint8_t codes[2][2] = { { 0x34, 0x35 | LAST }, { 0x36, 0x37 | LAST } };

    memcpy(put(AT(120, 82), PEN_YELLOW, 0)->text, codes[0], 2);
    memcpy(put(AT(120, 90), PEN_RED, 0)->text, codes[1], 2);
}

uint8_t cracks[69];
uint8_t panel_text[8][14];

void time_text(uint8_t *to, const uint8_t *t)
{
    to[0] = t[2] & 15;
    to[1] = COLON;
    to[2] = t[1] >> 4;
    to[3] = t[1] & 15;
    to[4] = COLON;
    to[5] = t[0] >> 4;
    to[6] = (t[0] & 15) | LAST;
}

void panel_texts(void)
{
    static const uint16_t from[2][6] = {
        { 0x894B, 0x8951, 0xF278, 0xF27E, 0xF266, 0xF266 }, { 0x894B, 0x8951, 0xF284, 0xF28A, 0xF26C, 0xF272 } };
    uint8_t i;

    for (i = 0; i != 6; ++i)
        note_copy(panel_text[i], from[drive.manual ? 1 : 0][i]);
    if (race.mode == MODE_CHALLENGE) {
        note_copy(panel_text[TEXT_BEAT], 0x7F45);
        note_copy(panel_text[TEXT_CHALLENGE], 0x7F51);
    } else {
        note_copy(panel_text[TEXT_BEAT], 0xFE1D);
        panel_text[TEXT_BEAT][4] = SPACE;
        time_text(panel_text[TEXT_BEAT] + 5, race.best);
        note_copy(panel_text[TEXT_CHALLENGE], 0xFE08);
    }
    memset(panel_all, 1, PICTURES);
}

void panel_lap(void)
{
    if (did & DID_BEST)
        note_copy(panel_text[TEXT_BEAT], 0xEB2A);
    note_copy(panel_text[TEXT_CHALLENGE], 0x959B);
    panel_text[TEXT_CHALLENGE][4] = SPACE;
    time_text(panel_text[TEXT_CHALLENGE] + 5, race.last);
    memset(panel_lines, 1, PICTURES);
}
