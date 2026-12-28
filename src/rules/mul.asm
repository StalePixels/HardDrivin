; int16_t mul(int8_t a, int16_t n) __z88dk_callee;
; a * n / 128, cut towards zero. carry is 1 when the result is below zero. It is
; the C function in maths.c. Keeps IX and IY.

SECTION BANK_16

PUBLIC _mul
EXTERN _carry

_mul:
    pop hl
    dec sp
    pop af                      ; a
    pop de                      ; n
    push hl
    ld h,a
    xor d
    ld b,a                      ; bit 7: the sign
    ld a,h
    or a
    jp p,mul_a
    neg
mul_a:
    and 0x7F                    ; -128 is 0
    ld c,a
    bit 7,d
    jr z,mul_n
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
mul_n:
    ld l,e
    ld e,c
    mul d,e
    ex de,hl                    ; HL = a * the high byte, E the low byte
    ld d,c
    mul d,e
    ld a,d
    add hl,a                    ; HL and E are the 24 bits
    sla e
    adc hl,hl
    xor a
    bit 7,b
    jr z,mul_put
    ld a,h
    or l
    jr z,mul_put
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ld a,1
mul_put:
    ld (_carry),a
    ret
