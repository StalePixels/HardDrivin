; Texts on Layer 2, in main memory.
;
; The 8K pages of the picture are in MMU slots 0 to 3, so a pixel is at
; row * 256 + column. A text is in the codes of the original: 0 to 9, 10 to 35
; for the letters, 36 a space, and bit 7 is set in the last one.
;
; void text_big(const uint8_t *text) __z88dk_fastcall;    8 pixels for a letter
; void text_small(const uint8_t *text) __z88dk_fastcall;  4 pixels for a letter
; _text_at: where the text starts. It is after the text when they return.
; _text_ink: 8 colours, one for each row of a letter.
; text_big gives each letter a shadow in colour 216 when _text_shade is not 0.
; Both keep IX and IY.

SECTION code_user

PUBLIC _text_big
PUBLIC _text_small
PUBLIC _text_at
PUBLIC _text_ink
PUBLIC _text_shade
PUBLIC _font_big
PUBLIC _font_small

defc BLACK = 216

_text_big:
    ld a,(hl)
    push hl
    and 0x7F
    ld e,a
    ld d,8
    mul d,e
    ld hl,_font_big
    add hl,de
    ld a,(_text_shade)
    or a
    jr z,big_ink
    push hl
    ld de,(_text_at)
    inc d
    inc e
    ld b,8
shade_row:
    ld c,(hl)
    inc hl
    push de
shade_bit:
    sla c
    jr nc,shade_none
    ld a,BLACK
    ld (de),a
shade_none:
    inc e
    ld a,c
    or a
    jr nz,shade_bit
    pop de
    inc d
    djnz shade_row
    pop hl
big_ink:
    ld de,(_text_at)
    exx
    ld hl,_text_ink
    ld b,8
big_row:
    ld a,(hl)
    inc hl
    exx
    ld b,a
    ld c,(hl)
    inc hl
    push de
big_bit:
    sla c
    jr nc,big_none
    ld a,b
    ld (de),a
big_none:
    inc e
    ld a,c
    or a
    jr nz,big_bit
    pop de
    inc d
    exx
    djnz big_row
    exx
    ld a,(_text_at)
    add a,8
    ld (_text_at),a
    pop hl
    ld a,(hl)
    inc hl
    rla
    jr nc,_text_big
    ret

_text_small:
    ld a,(hl)
    push hl
    and 0x7F
    ld e,a
    ld d,4
    mul d,e
    ld hl,_font_small
    add hl,de
    ld de,(_text_at)
    exx
    ld hl,_text_ink
    ld b,4
small_pair:                     ; a byte has two rows, the upper one in its low half
    ld a,(hl)
    inc hl
    exx
    ld b,a
    ld a,(hl)
    swapnib
    and 0xF0
    ld c,a
    call small_row
    exx
    ld a,(hl)
    inc hl
    exx
    ld b,a
    ld a,(hl)
    inc hl
    and 0xF0
    ld c,a
    call small_row
    exx
    djnz small_pair
    exx
    ld a,(_text_at)
    add a,4
    ld (_text_at),a
    pop hl
    ld a,(hl)
    inc hl
    rla
    jr nc,_text_small
    ret
small_row:
    push de
small_bit:
    sla c
    jr nc,small_none
    ld a,b
    ld (de),a
small_none:
    inc e
    ld a,c
    or a
    jr nz,small_bit
    pop de
    inc d
    ret

SECTION bss_user

_text_at:       defs 2
_text_ink:      defs 8
_text_shade:    defs 1
_font_big:      defs 456
_font_small:    defs 216
